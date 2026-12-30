#include <SDL3/SDL.h>
#include <cstdio>
#include "bus.hpp"
#include "cpu.hpp"

int main(int argc, char** argv) {
    if (argc != 2) { std::printf("usage: %s <bios.bin>\n", argv[0]); return 1; }
    Bus bus;
    if (!bus.load_bios(argv[1])) { std::printf("could not load BIOS\n"); return 1; }
    Cpu cpu;

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_CreateWindowAndRenderer("ps1emu - VRAM", 1024, 512, 0, &window, &renderer)) {
        std::printf("SDL error: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XBGR1555,
        SDL_TEXTUREACCESS_STREAMING, Gpu::VRAM_WIDTH, Gpu::VRAM_HEIGHT);
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE);

    bool running = true, cpu_ok = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event))
            if (event.type == SDL_EVENT_QUIT) running = false;

        // About one PAL frame of work. The window stays open if the CPU stops.
        for (int i = 0; cpu_ok && i < 300000; ++i) cpu_ok = cpu.step(bus);

        SDL_UpdateTexture(texture, nullptr, bus.gpu.vram.data(), Gpu::VRAM_WIDTH * 2);
        SDL_RenderTexture(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    SDL_Quit();
}