/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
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
    if (x < clip_x0 || x > clip_x1 || y < clip_y0 || y > clip_y1) return;
    uint16_t& pixel = vram[(y & 511) * VRAM_WIDTH + (x & 1023)];
    if (!mask_check || !(pixel & 0x8000)) pixel = color | mask_set;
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
    // Polylines run until a terminator in the place of the next vertex or color.
    if ((cmd >> 5) == 2 && (cmd & 0x08)) {
        const bool shaded = cmd & 0x10;
        const size_t at = fifo.size() - 1;
        const bool end = (word & 0xF000F000) == 0x50005000 &&
                         (shaded ? at >= 4 && at % 2 == 0 : at >= 3);
        if (end || fifo.size() > 4096) {
            if (end) fifo.pop_back();
            lines();
            fifo.clear();
        }
        return;
    }
    if (fifo.size() < length(cmd)) return;
    execute();
    fifo.clear();
}

void Gpu::execute() {
    const uint32_t c = fifo[0], cmd = c >> 24;
    if ((cmd >> 5) == 2) {                   // single line
        lines();
    } else if ((cmd >> 5) == 4) {            // VRAM->VRAM copy
        const int sx = fifo[1] & 1023, sy = (fifo[1] >> 16) & 511;
        const int dx = fifo[2] & 1023, dy = (fifo[2] >> 16) & 511;
        const int w = ((fifo[3] - 1) & 1023) + 1, h = (((fifo[3] >> 16) - 1) & 511) + 1;
        for (int y = 0; y < h; ++y) {
            uint16_t row[VRAM_WIDTH];        // a row at a time, so overlaps work
            for (int x = 0; x < w; ++x) row[x] = vram[((sy + y) & 511) * VRAM_WIDTH + ((sx + x) & 1023)];
            for (int x = 0; x < w; ++x) {
                uint16_t& to = vram[((dy + y) & 511) * VRAM_WIDTH + ((dx + x) & 1023)];
                if (!mask_check || !(to & 0x8000)) to = row[x] | mask_set;
            }
        }
    } else if ((cmd >> 5) == 6) {            // VRAM->CPU copy
        read_x = fifo[1] & 1023; read_y = (fifo[1] >> 16) & 511;
        read_w = ((fifo[2] - 1) & 1023) + 1; read_h = (((fifo[2] >> 16) - 1) & 511) + 1;
        read_i = 0;
    } else if (cmd == 0xE6) {
        mask_set = (c & 1) ? 0x8000 : 0; mask_check = c & 2;
    } else if (cmd == 0x02) {                       // fill rectangle (ignores clipping)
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
        // Dithering applies to shaded or color-blended pixels.
        style.dither = (texpage & 0x200) && (style.textured ? !style.raw : gouraud);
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
    if (s.dither) {
        static constexpr int table[4][4] = {{-4, 0, -3, 1}, {2, -2, 3, -1},
                                            {-3, 1, -4, 0}, {3, -1, 2, -2}};
        const int d = table[y & 3][x & 3];
        r = std::clamp(r + d, 0, 255);
        g = std::clamp(g + d, 0, 255);
        b = std::clamp(b + d, 0, 255);
    }
    put(x, y, rgb15(r, g, b) | high);
}

void Gpu::triangle(Point a, Point b, Point c, const Style& s) {
    auto edge = [](const Point& p, const Point& q, int x, int y) {
        return (q.x - p.x) * (y - p.y) - (q.y - p.y) * (x - p.x);
    };
    // The hardware skips triangles that are too large.
    if (std::max({a.x, b.x, c.x}) - std::min({a.x, b.x, c.x}) > 1023 ||
        std::max({a.y, b.y, c.y}) - std::min({a.y, b.y, c.y}) > 511) return;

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
        mask_set = 0; mask_check = false; read_w = read_h = read_i = 0;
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
void Gpu::lines() {
    const uint32_t cmd = fifo[0] >> 24;
    const bool shaded = cmd & 0x10;
    Style style{ false, false, bool(cmd & 0x02), 0, 0 };
    style.dither = texpage & 0x200;
    Point last{};
    size_t i = 1;
    uint32_t color = fifo[0];
    for (int n = 0; i < fifo.size(); ++n) {
        if (shaded && n > 0) color = fifo[i++];
        if (i >= fifo.size()) break;
        const uint32_t xy = fifo[i++];
        const Point p{ sext11(xy) + off_x, sext11(xy >> 16) + off_y, int(color & 255),
                       int((color >> 8) & 255), int((color >> 16) & 255), 0, 0 };
        if (n > 0) line(last, p, style);
        last = p;
    }
}

void Gpu::line(Point a, Point b, const Style& s) {
    const int steps = std::max(std::abs(b.x - a.x), std::abs(b.y - a.y));
    if (std::abs(b.x - a.x) > 1023 || std::abs(b.y - a.y) > 511) return;  // hardware limit
    for (int i = 0; i <= steps; ++i) {
        auto mix = [&](int from, int to) { return steps ? from + (to - from) * i / steps : from; };
        shade(mix(a.x, b.x), mix(a.y, b.y), mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), 0, 0, s);
    }
}

uint32_t Gpu::read_gp0() {
    uint32_t word = 0;
    for (int half = 0; half < 2 && read_i < read_w * read_h; ++half, ++read_i) {
        const int x = (read_x + read_i % read_w) & 1023, y = (read_y + read_i / read_w) & 511;
        word |= uint32_t(vram[y * VRAM_WIDTH + x]) << (16 * half);
    }
    return word;
}

const std::vector<uint16_t>& Gpu::tv_image() {
    if (!(disp_mode & 0x10)) return vram;             // 15 bit: VRAM as it is
    const Display d = display();
    converted.assign(vram.size(), 0);
    auto byte = [&](int x, int y) {                   // x counts bytes within a line
        const uint16_t half = vram[(y & 511) * VRAM_WIDTH + ((x / 2) & 1023)];
        return (half >> ((x & 1) * 8)) & 0xFF;
    };
    for (int y = d.y; y < std::min(d.y + d.height, VRAM_HEIGHT); ++y)
        for (int x = 0; x < d.width && d.x + x < VRAM_WIDTH; ++x) {
            const int at = d.x * 2 + x * 3;
            converted[y * VRAM_WIDTH + d.x + x] = rgb15(byte(at, y), byte(at + 1, y), byte(at + 2, y));
        }
    return converted;
}