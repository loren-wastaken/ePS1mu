#include "gpu.hpp"
#include <algorithm>

static uint16_t rgb15(int r, int g, int b) {
    return static_cast<uint16_t>((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10));
}
static int sext11(uint32_t v) { return static_cast<int32_t>(v << 21) >> 21; }

// Words in each GP0 command, so unsupported ones don't desync the stream.
static size_t length(uint32_t cmd) {
    const bool gouraud = cmd & 0x10, textured = cmd & 0x04, quad = cmd & 0x08;
    switch (cmd >> 5) {
    case 1: { const size_t v = quad ? 4 : 3;
              return 1 + v + (textured ? v : 0) + (gouraud ? v - 1 : 0); }
    case 2: return gouraud ? 4 : 3;                              // lines
    case 3: return 2 + (textured ? 1 : 0) + ((cmd & 0x18) ? 0 : 1); // rectangles
    case 4: return 4;                                            // VRAM->VRAM
    case 5: case 6: return 3;                                    // CPU<->VRAM
    default: return cmd == 0x02 ? 3 : 1;
    }
}

void Gpu::put(int x, int y, uint16_t color) {
    if (x >= clip_x0 && x <= clip_x1 && y >= clip_y0 && y <= clip_y1)
        vram[(y & 511) * VRAM_WIDTH + (x & 1023)] = color;
}

void Gpu::write_gp0(uint32_t word) {
    if (image_words) {
        for (int half = 0; half < 2 && img_i < img_w * img_h; ++half, ++img_i) {
            const int x = (img_x + img_i % img_w) & 1023;
            const int y = (img_y + img_i / img_w) & 511;
            vram[y * VRAM_WIDTH + x] = static_cast<uint16_t>(word >> (16 * half));
        }
        --image_words;
        return;
    }
    fifo.push_back(word);
    const uint32_t cmd = fifo[0] >> 24;
    // Polylines end with a terminator instead of having a fixed length.
    if ((cmd >> 5) == 2 && (cmd & 0x08)) {
        if (fifo.size() > 2 && (word & 0xF000F000) == 0x50005000) fifo.clear();
        return;
    }
    if (fifo.size() < length(cmd)) return;
    execute();
    fifo.clear();
}

void Gpu::execute() {
    const uint32_t c = fifo[0], cmd = c >> 24;
    if (cmd == 0x02) {                       // fill rectangle (ignores clipping)
        const int x0 = fifo[1] & 0x3F0, y0 = (fifo[1] >> 16) & 511;
        const int w = ((fifo[2] & 0x3FF) + 15) & ~15, h = (fifo[2] >> 16) & 511;
        const uint16_t color = rgb15(c & 255, (c >> 8) & 255, (c >> 16) & 255);
        for (int y = y0; y < y0 + h; ++y)
            for (int x = x0; x < x0 + w; ++x)
                vram[(y & 511) * VRAM_WIDTH + (x & 1023)] = color;
    } else if ((cmd >> 5) == 1) {            // polygons (textures not sampled yet)
        const bool gouraud = cmd & 0x10, textured = cmd & 0x04;
        const int count = (cmd & 0x08) ? 4 : 3;
        Point p[4]{};
        size_t i = 1;
        uint32_t color = c;
        for (int v = 0; v < count; ++v) {
            if (gouraud && v > 0) color = fifo[i++];
            const uint32_t xy = fifo[i++];
            p[v] = { sext11(xy) + off_x, sext11(xy >> 16) + off_y,
                     int(color & 255), int((color >> 8) & 255), int((color >> 16) & 255) };
            if (textured) ++i;
        }
        triangle(p[0], p[1], p[2]);
        if (count == 4) triangle(p[1], p[2], p[3]);
    } else if ((cmd >> 5) == 5) {            // CPU->VRAM copy
        img_x = fifo[1] & 1023; img_y = (fifo[1] >> 16) & 511;
        img_w = ((fifo[2] - 1) & 1023) + 1; img_h = (((fifo[2] >> 16) - 1) & 511) + 1;
        img_i = 0;
        image_words = (img_w * img_h + 1) / 2;
    } else if (cmd == 0xE3) { clip_x0 = c & 1023; clip_y0 = (c >> 10) & 511;
    } else if (cmd == 0xE4) { clip_x1 = c & 1023; clip_y1 = (c >> 10) & 511;
    } else if (cmd == 0xE5) { off_x = sext11(c); off_y = sext11(c >> 11);
    }
}

void Gpu::triangle(Point a, Point b, Point c) {
    auto edge = [](const Point& p, const Point& q, int x, int y) {
        return (q.x - p.x) * (y - p.y) - (q.y - p.y) * (x - p.x);
    };
    int area = edge(a, b, c.x, c.y);
    if (area == 0) return;
    if (area < 0) { std::swap(b, c); area = -area; }
    const int x0 = std::max(std::min({a.x, b.x, c.x}), clip_x0);
    const int x1 = std::min(std::max({a.x, b.x, c.x}), clip_x1);
    const int y0 = std::max(std::min({a.y, b.y, c.y}), clip_y0);
    const int y1 = std::min(std::max({a.y, b.y, c.y}), clip_y1);
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            const int wa = edge(b, c, x, y), wb = edge(c, a, x, y), wc = edge(a, b, x, y);
            if (wa < 0 || wb < 0 || wc < 0) continue;
            auto mix = [&](int va, int vb, int vc) {
                return static_cast<int>((1LL * wa * va + 1LL * wb * vb + 1LL * wc * vc) / area);
            };
            put(x, y, rgb15(mix(a.r, b.r, c.r), mix(a.g, b.g, c.g), mix(a.b, b.b, c.b)));
        }
}

void Gpu::write_gp1(uint32_t word) {
    switch (word >> 24) {
    case 0x00: gpustat = 0x14802000; fifo.clear(); image_words = 0; break;
    case 0x01: fifo.clear(); image_words = 0; break;
    case 0x02: gpustat &= ~(1u << 24); break;
    case 0x03: gpustat = (gpustat & ~(1u << 23)) | ((word & 1) << 23); break;
    case 0x04: gpustat = (gpustat & ~(3u << 29)) | ((word & 3) << 29); break;
    default: break;
    }
}