#pragma once
#include <cstdint>
#include <vector>

struct Gpu {
    static constexpr int VRAM_WIDTH = 1024;
    static constexpr int VRAM_HEIGHT = 512;

    std::vector<uint16_t> vram = std::vector<uint16_t>(VRAM_WIDTH * VRAM_HEIGHT, 0);
    uint32_t gpustat = 0x14802000;

    uint32_t read_gp0() const { return 0; }
    uint32_t read_stat() const { return gpustat | (1u << 26) | (1u << 27) | (1u << 28); }
    void write_gp0(uint32_t word);
    void write_gp1(uint32_t word);

private:
    struct Point { int x, y, r, g, b; };
    std::vector<uint32_t> fifo;       // words of the command being collected
    uint32_t image_words = 0;         // pixel words left in a CPU->VRAM copy
    int img_x = 0, img_y = 0, img_w = 0, img_h = 0, img_i = 0;
    int off_x = 0, off_y = 0;         // drawing offset (E5)
    int clip_x0 = 0, clip_y0 = 0, clip_x1 = 1023, clip_y1 = 511;  // E3, E4

    void execute();
    void triangle(Point a, Point b, Point c);
    void put(int x, int y, uint16_t color);
};