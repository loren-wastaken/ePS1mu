/* ePS1mu Project
 * Last updated: 31-12-2026 10-48-18
 * snowyNate
 */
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
    } else if ((cmd >> 5) == 1) {            // polygons
        const bool gouraud = cmd & 0x10;
        const int count = (cmd & 0x08) ? 4 : 3;
        Style style{ bool(cmd & 0x04), bool(cmd & 0x01), bool(cmd & 0x02), 0, 0 };
        Point p[4]{};
        size_t i = 1;
        uint32_t color = c;
        for (int v = 0; v < count; ++v) {
            if (gouraud && v > 0) color = fifo[i++];
            const uint32_t xy = fifo[i++];
            p[v] = { sext11(xy) + off_x, sext11(xy >> 16) + off_y,
                     int(color & 255), int((color >> 8) & 255), int((color >> 16) & 255), 0, 0 };
            if (style.textured) {
                const uint32_t uv = fifo[i++];
                p[v].u = uv & 255; p[v].v = (uv >> 8) & 255;
                if (v == 0) { style.clut_x = ((uv >> 16) & 63) * 16; style.clut_y = (uv >> 22) & 511; }
                if (v == 1) texpage = (texpage & ~0x1FFu) | ((uv >> 16) & 0x1FF);
            }
        }
        triangle(p[0], p[1], p[2], style);
        if (count == 4) triangle(p[1], p[2], p[3], style);
    } else if ((cmd >> 5) == 3) {
        rectangle();
    } else if ((cmd >> 5) == 5) {            // CPU->VRAM copy
        img_x = fifo[1] & 1023; img_y = (fifo[1] >> 16) & 511;
        img_w = ((fifo[2] - 1) & 1023) + 1; img_h = (((fifo[2] >> 16) - 1) & 511) + 1;
        img_i = 0;
        image_words = (img_w * img_h + 1) / 2;
    } else if (cmd == 0xE1) { texpage = c & 0x3FFF;
    } else if (cmd == 0xE2) { tex_window = c & 0xFFFFF;
    } else if (cmd == 0xE3) { clip_x0 = c & 1023; clip_y0 = (c >> 10) & 511;
    } else if (cmd == 0xE4) { clip_x1 = c & 1023; clip_y1 = (c >> 10) & 511;
    } else if (cmd == 0xE5) { off_x = sext11(c); off_y = sext11(c >> 11);
    }
}

void Gpu::rectangle() {
    const uint32_t c = fifo[0], cmd = c >> 24;
    Style style{ bool(cmd & 0x04), bool(cmd & 0x01), bool(cmd & 0x02), 0, 0 };
    size_t i = 1;
    const uint32_t xy = fifo[i++];
    int u0 = 0, v0 = 0;
    if (style.textured) {
        const uint32_t uv = fifo[i++];
        u0 = uv & 255; v0 = (uv >> 8) & 255;
        style.clut_x = ((uv >> 16) & 63) * 16; style.clut_y = (uv >> 22) & 511;
    }
    int w = 0, h = 0;
    switch ((cmd >> 3) & 3) {
    case 0: w = fifo[i] & 0x3FF; h = (fifo[i] >> 16) & 0x1FF; break;
    case 1: w = h = 1; break;
    case 2: w = h = 8; break;
    default: w = h = 16; break;
    }
    const int x0 = sext11(xy) + off_x, y0 = sext11(xy >> 16) + off_y;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            shade(x0 + x, y0 + y, c & 255, (c >> 8) & 255, (c >> 16) & 255,
                  (u0 + x) & 255, (v0 + y) & 255, style);
}

// Textures are 4 or 8 bit indices into a palette (CLUT), or direct 15 bit colors.
uint16_t Gpu::texel(int u, int v, const Style& s) const {
    const int mask_x = (tex_window & 31) * 8, mask_y = ((tex_window >> 5) & 31) * 8;
    u = (u & ~mask_x) | ((((tex_window >> 10) & 31) * 8) & mask_x);
    v = (v & ~mask_y) | ((((tex_window >> 15) & 31) * 8) & mask_y);
    const int base_x = (texpage & 15) * 64, base_y = ((texpage >> 4) & 1) * 256;
    const int depth = (texpage >> 7) & 3;
    auto at = [&](int x, int y) { return vram[(y & 511) * VRAM_WIDTH + (x & 1023)]; };
    if (depth == 0) {
        const int index = (at(base_x + u / 4, base_y + v) >> ((u & 3) * 4)) & 15;
        return at(s.clut_x + index, s.clut_y);
    }
    if (depth == 1) {
        const int index = (at(base_x + u / 2, base_y + v) >> ((u & 1) * 8)) & 255;
        return at(s.clut_x + index, s.clut_y);
    }
    return at(base_x + u, base_y + v);
}

void Gpu::shade(int x, int y, int r, int g, int b, int u, int v, const Style& s) {
    if (x < clip_x0 || x > clip_x1 || y < clip_y0 || y > clip_y1) return;
    bool blend = s.semi;
    uint16_t high = 0;
    if (s.textured) {
        const uint16_t t = texel(u, v, s);
        if (t == 0) return;                       // fully transparent
        blend = s.semi && (t & 0x8000);
        high = t & 0x8000;
        int tr = (t & 31) << 3, tg = ((t >> 5) & 31) << 3, tb = ((t >> 10) & 31) << 3;
        if (!s.raw) {                             // 128 means "unchanged"
            tr = std::min(tr * r / 128, 255);
            tg = std::min(tg * g / 128, 255);
            tb = std::min(tb * b / 128, 255);
        }
        r = tr; g = tg; b = tb;
    }
    if (blend) {
        const uint16_t old = vram[(y & 511) * VRAM_WIDTH + (x & 1023)];
        const int mode = (texpage >> 5) & 3;
        auto mix = [&](int back, int front) {
            const int out = mode == 0 ? (back + front) / 2 : mode == 1 ? back + front
                          : mode == 2 ? back - front : back + front / 4;
            return std::clamp(out, 0, 255);
        };
        r = mix((old & 31) << 3, r);
        g = mix(((old >> 5) & 31) << 3, g);
        b = mix(((old >> 10) & 31) << 3, b);
    }
    put(x, y, rgb15(r, g, b) | high);
}

void Gpu::triangle(Point a, Point b, Point c, const Style& s) {
    auto edge = [](const Point& p, const Point& q, int x, int y) {
        return (q.x - p.x) * (y - p.y) - (q.y - p.y) * (x - p.x);
    };
    int area = edge(a, b, c.x, c.y);
    if (area == 0) return;
    if (area < 0) { std::swap(b, c); area = -area; }
    // Top-left rule: the two halves of a quad never draw the shared edge twice.
    auto bias = [](const Point& p, const Point& q) {
        return (q.y < p.y || (q.y == p.y && q.x > p.x)) ? 0 : -1;
    };
    const int ba = bias(b, c), bb = bias(c, a), bc = bias(a, b);
    const int x0 = std::max(std::min({a.x, b.x, c.x}), clip_x0);
    const int x1 = std::min(std::max({a.x, b.x, c.x}), clip_x1);
    const int y0 = std::max(std::min({a.y, b.y, c.y}), clip_y0);
    const int y1 = std::min(std::max({a.y, b.y, c.y}), clip_y1);
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            const int wa = edge(b, c, x, y), wb = edge(c, a, x, y), wc = edge(a, b, x, y);
            if (wa + ba < 0 || wb + bb < 0 || wc + bc < 0) continue;
            auto mix = [&](int va, int vb, int vc) {
                return static_cast<int>((1LL * wa * va + 1LL * wb * vb + 1LL * wc * vc) / area);
            };
            shade(x, y, mix(a.r, b.r, c.r), mix(a.g, b.g, c.g), mix(a.b, b.b, c.b),
                  mix(a.u, b.u, c.u), mix(a.v, b.v, c.v), s);
        }
}

void Gpu::write_gp1(uint32_t word) {
    switch (word >> 24) {
    case 0x00:
        gpustat = 0x14802000; fifo.clear(); image_words = 0;
        texpage = tex_window = 0;
        disp_start = 0; disp_vrange = 0x10 | (0x100 << 10); disp_mode = 0;
        break;
    case 0x01: fifo.clear(); image_words = 0; break;
    case 0x02: gpustat &= ~(1u << 24); break;
    case 0x03: gpustat = (gpustat & ~(1u << 23)) | ((word & 1) << 23); break;
    case 0x04: gpustat = (gpustat & ~(3u << 29)) | ((word & 3) << 29); break;
    case 0x05: disp_start = word; break;
    case 0x07: disp_vrange = word; break;
    case 0x08: disp_mode = word; break;
    default: break;
    }
}

Gpu::Display Gpu::display() const {
    static constexpr int widths[4] = {256, 320, 512, 640};
    const int width = (disp_mode & 0x40) ? 368 : widths[disp_mode & 3];
    int height = int((disp_vrange >> 10) & 0x3FF) - int(disp_vrange & 0x3FF);
    if ((disp_mode & 0x24) == 0x24) height *= 2;    // 480i / 576i
    height = std::clamp(height, 1, VRAM_HEIGHT);
    return { int(disp_start & 0x3FF), int((disp_start >> 10) & 0x1FF),
             width, height, !(gpustat & (1u << 23)) };
}