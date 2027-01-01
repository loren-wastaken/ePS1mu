/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#pragma once
#include <cstdint>
#include <vector>

struct Gpu {
    static constexpr int VRAM_WIDTH = 1024;
    static constexpr int VRAM_HEIGHT = 512;

    std::vector<uint16_t> vram = std::vector<uint16_t>(VRAM_WIDTH * VRAM_HEIGHT, 0);
    uint32_t gpustat = 0x14802000;

    // What the TV shows: a rectangle of VRAM chosen through GP1.
    struct Display { int x, y, width, height; bool enabled; };
    Display display() const;

    uint32_t read_gp0();                  // GPUREAD: pixels of a VRAM->CPU copy
    // VRAM, with the display area converted when the video mode is 24 bit.
    const std::vector<uint16_t>& tv_image();
    uint32_t read_stat() const { return gpustat | (1u << 26) | (1u << 27) | (1u << 28); }
    void write_gp0(uint32_t word);
    void write_gp1(uint32_t word);

private:
    struct Point { int x, y, r, g, b, u, v; };
    // How the current primitive is shaded.
    struct Style { bool textured, raw, semi; int clut_x, clut_y; bool dither = false; };
    uint32_t texpage = 0;             // E1, also set by textured polygons
    uint32_t tex_window = 0;          // E2
    uint32_t disp_start = 0;              // GP1(05)
    uint32_t disp_vrange = 0x10 | (0x100 << 10);  // GP1(07)
    uint32_t disp_mode = 0;               // GP1(08)
    std::vector<uint32_t> fifo;       // words of the command being collected
    uint32_t image_words = 0;         // pixel words left in a CPU->VRAM copy
    int img_x = 0, img_y = 0, img_w = 0, img_h = 0, img_i = 0;
    int off_x = 0, off_y = 0;         // drawing offset (E5)
    int clip_x0 = 0, clip_y0 = 0, clip_x1 = 1023, clip_y1 = 511;  // E3, E4

    std::vector<uint16_t> converted;      // 24 bit display, as 15 bit
    int read_x = 0, read_y = 0, read_w = 0, read_h = 0, read_i = 0;
    uint16_t mask_set = 0;                // E6
    bool mask_check = false;
    void line(Point a, Point b, const Style& s);
    void lines();
    void execute();
    void triangle(Point a, Point b, Point c, const Style& s);
    void rectangle();
    uint16_t texel(int u, int v, const Style& s) const;
    void shade(int x, int y, int r, int g, int b, int u, int v, const Style& s);
    void put(int x, int y, uint16_t color);
};