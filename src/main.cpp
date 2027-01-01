/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdio>
#include "bus.hpp"
#include "cpu.hpp"
#include "corruptor.hpp"

static constexpr float STRIP = 58;              // two toolbar rows
static constexpr SDL_FRect BUTTON{6, 5, 110, 22};

// Second row: the corruptor. Each button does the same as its F key.
struct ToolButton { SDL_FRect rect; SDL_Scancode key; };
static constexpr ToolButton TOOLS[] = {
    {{6, 31, 120, 22}, SDL_SCANCODE_F2},     // on / off
    {{132, 31, 130, 22}, SDL_SCANCODE_F3},   // target
    {{268, 31, 30, 22}, SDL_SCANCODE_F4},    // weaker
    {{372, 31, 30, 22}, SDL_SCANCODE_F5},    // stronger
    {{408, 31, 70, 22}, SDL_SCANCODE_F6},    // blast
    {{484, 31, 80, 22}, SDL_SCANCODE_F8},    // restart
};

static SDL_Texture* make_texture(SDL_Renderer* renderer) {
    SDL_Texture* t = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XBGR1555,
        SDL_TEXTUREACCESS_STREAMING, Gpu::VRAM_WIDTH, Gpu::VRAM_HEIGHT);
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE);
    return t;
}

// Keyboard to pad. The number is the pad's button bit.
static uint16_t read_keyboard() {
    static constexpr struct { SDL_Scancode key; int bit; } map[] = {
        {SDL_SCANCODE_RSHIFT, 0}, {SDL_SCANCODE_RETURN, 3},   // Select, Start
        {SDL_SCANCODE_UP, 4}, {SDL_SCANCODE_RIGHT, 5},
        {SDL_SCANCODE_DOWN, 6}, {SDL_SCANCODE_LEFT, 7},
        {SDL_SCANCODE_1, 8}, {SDL_SCANCODE_3, 9},             // L2, R2
        {SDL_SCANCODE_Q, 10}, {SDL_SCANCODE_E, 11},           // L1, R1
        {SDL_SCANCODE_V, 12}, {SDL_SCANCODE_C, 13},           // Triangle, Circle
        {SDL_SCANCODE_X, 14}, {SDL_SCANCODE_Z, 15},           // Cross, Square
    };
    const bool* keys = SDL_GetKeyboardState(nullptr);
    uint16_t buttons = 0xFFFF;
    for (const auto& m : map)
        if (keys[m.key]) buttons &= ~(1u << m.bit);
    return buttons;
}

// Two keys make one stick axis: 0 = left/up, 0x80 = centre, 0xFF = right/down.
static uint8_t axis(SDL_Scancode low, SDL_Scancode high) {
    const bool* keys = SDL_GetKeyboardState(nullptr);
    if (keys[low] == keys[high]) return 0x80;
    return keys[low] ? 0x00 : 0xFF;
}

static void read_sticks(Pad& pad) {
    pad.sticks[0] = axis(SDL_SCANCODE_F, SDL_SCANCODE_H);  // right: TFGH
    pad.sticks[1] = axis(SDL_SCANCODE_T, SDL_SCANCODE_G);
    pad.sticks[2] = axis(SDL_SCANCODE_A, SDL_SCANCODE_D);  // left: WASD
    pad.sticks[3] = axis(SDL_SCANCODE_W, SDL_SCANCODE_S);
}

int main(int argc, char** argv) {
    if (argc < 2) { std::printf("usage: %s <bios.bin> [program.exe | game.cue | game.bin]\n", argv[0]); return 1; }
    Bus bus;
    Cpu cpu;
    Corruptor corruptor;

    // Powers the console on. F8 runs this again after corruption breaks things.
    auto boot = [&]() -> bool {
        bus = Bus();
        cpu = Cpu();
        if (!bus.load_bios(argv[1])) { std::printf("could not load BIOS\n"); return false; }
        if (argc > 2) {
            std::string file = argv[2];
            std::string ext = file.size() >= 4 ? file.substr(file.size() - 4) : "";
            for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

            if (ext == ".cue" || ext == ".bin" || ext == ".iso") {
                if (!bus.cdrom.load(file)) { std::printf("could not load disc %s\n", argv[2]); return false; }
            } else {
                if (!cpu.load_exe(file.c_str())) { std::printf("could not open %s\n", argv[2]); return false; }
            }
        }
        return true;
    };
    if (!boot()) return 1;

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) ||
        !SDL_CreateWindowAndRenderer("ePS1mu", 800, 600 + int(STRIP),
                                     SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        std::printf("SDL error: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Texture* texture = make_texture(renderer);

    // The VRAM window only exists while it is shown.
    SDL_Window* vram_window = nullptr;
    SDL_Renderer* vram_renderer = nullptr;
    SDL_Texture* vram_texture = nullptr;
    auto close_vram = [&] {
        if (vram_texture) SDL_DestroyTexture(vram_texture);
        if (vram_renderer) SDL_DestroyRenderer(vram_renderer);
        if (vram_window) SDL_DestroyWindow(vram_window);
        vram_texture = nullptr; vram_renderer = nullptr; vram_window = nullptr;
    };
    auto toggle_vram = [&] {
        if (vram_window) { close_vram(); return; }
        if (SDL_CreateWindowAndRenderer("ePS1mu - VRAM", 1024, 512, 0,
                                        &vram_window, &vram_renderer))
            vram_texture = make_texture(vram_renderer);
        else std::printf("SDL error: %s\n", SDL_GetError());
    };

    const SDL_AudioSpec spec{SDL_AUDIO_S16, 2, 44100};
    SDL_AudioStream* audio = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (audio) SDL_ResumeAudioStreamDevice(audio);
    else std::printf("no audio: %s\n", SDL_GetError());

    uint64_t next_frame = SDL_GetTicks();
    bool running = true, cpu_ok = true;
    auto corrupt_action = [&](SDL_Scancode key) {
        switch (key) {
        case SDL_SCANCODE_F2: corruptor.enabled = !corruptor.enabled; break;
        case SDL_SCANCODE_F3: corruptor.next_target(); break;
        case SDL_SCANCODE_F4: corruptor.weaker(); break;
        case SDL_SCANCODE_F5: corruptor.stronger(); break;
        case SDL_SCANCODE_F6: corruptor.blast(bus, corruptor.strength * 100); break;
        case SDL_SCANCODE_F8:
            corruptor.enabled = false;
            if (boot()) cpu_ok = true; else running = false;
            break;
        default: break;
        }
    };
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_F9)
            bus.write32(cpu.pc, 0xFC000000);  // plant FUCK where the CPU is about to run
                        if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_F10) {
                SDL_SaveFile("ram.bin", bus.ram.data(), bus.ram.size());
                SDL_SaveFile("vram.bin", bus.gpu.vram.data(), bus.gpu.vram.size() * 2);
            }
            if (event.type == SDL_EVENT_QUIT) running = false;
            else if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_F1 &&
                     !event.key.repeat) bus.pad.analog = !bus.pad.analog;
            else if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat &&
                     event.key.scancode >= SDL_SCANCODE_F2 && event.key.scancode <= SDL_SCANCODE_F8) {
                corrupt_action(event.key.scancode);
            }
            else if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                if (event.window.windowID == SDL_GetWindowID(window)) running = false;
                else close_vram();
            } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                       event.button.button == SDL_BUTTON_LEFT &&
                       event.button.windowID == SDL_GetWindowID(window)) {
                const SDL_FPoint mouse{event.button.x, event.button.y};
                if (SDL_PointInRectFloat(&mouse, &BUTTON)) toggle_vram();
                for (const ToolButton& t : TOOLS)
                    if (SDL_PointInRectFloat(&mouse, &t.rect)) corrupt_action(t.key);
            }
        }

        bus.pad.buttons = read_keyboard();
        read_sticks(bus.pad);

        if (corruptor.enabled && cpu_ok) corruptor.blast(bus, corruptor.strength);

        // Run until the next VBlank. The window stays open if the CPU stops.
        const uint32_t frame = bus.frames;
        while (cpu_ok && bus.frames == frame) cpu_ok = cpu.step(bus);

        // Hand this frame's sound to SDL, keeping at most ~100 ms queued.
        auto& sound = bus.spu.output;
        if (audio && SDL_GetAudioStreamQueued(audio) < 44100 * 4 / 10)
            SDL_PutAudioStreamData(audio, sound.data(), int(sound.size() * sizeof(int16_t)));
        sound.clear();

        // TV window: the display area, letterboxed to 4:3 under the toolbar.
        int out_w = 0, out_h = 0;
        SDL_GetRenderOutputSize(renderer, &out_w, &out_h);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        const Gpu::Display d = bus.gpu.display();
        if (d.enabled) {
            SDL_UpdateTexture(texture, nullptr, bus.gpu.vram.data(), Gpu::VRAM_WIDTH * 2);
            const float area_h = std::max(out_h - STRIP, 1.0f);
            const float scale = std::min(out_w / 4.0f, area_h / 3.0f);
            const SDL_FRect src{float(d.x), float(d.y),
                float(std::min(d.width, Gpu::VRAM_WIDTH - d.x)),
                float(std::min(d.height, Gpu::VRAM_HEIGHT - d.y))};
            const SDL_FRect dst{(out_w - scale * 4) / 2, STRIP + (area_h - scale * 3) / 2,
                                scale * 4, scale * 3};
            SDL_RenderTexture(renderer, texture, &src, &dst);
        }

        const SDL_FRect strip{0, 0, float(out_w), STRIP};
        SDL_SetRenderDrawColor(renderer, 40, 40, 48, 255);
        SDL_RenderFillRect(renderer, &strip);
        SDL_SetRenderDrawColor(renderer, 80, 80, 96, 255);
        SDL_RenderFillRect(renderer, &BUTTON);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDebugText(renderer, BUTTON.x + 15, BUTTON.y + 7,
                            vram_window ? "Hide VRAM" : "Show VRAM");
        SDL_RenderDebugText(renderer, BUTTON.x + BUTTON.w + 14, BUTTON.y + 7,
                            bus.pad.analog ? "F1: ANALOG" : "F1: DIGITAL");
        const char* labels[] = {corruptor.enabled ? "Corrupt: ON" : "Corrupt: OFF",
                                corruptor.name(), "-", "+", "Blast", "Restart"};
        for (int i = 0; i < 6; ++i) {
            const SDL_FRect& r = TOOLS[i].rect;
            const bool lit = i == 0 && corruptor.enabled;        // red while corrupting
            SDL_SetRenderDrawColor(renderer, lit ? 160 : 80, lit ? 48 : 80, lit ? 48 : 96, 255);
            SDL_RenderFillRect(renderer, &r);
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderDebugText(renderer, r.x + (r.w - 8 * SDL_strlen(labels[i])) / 2, r.y + 7, labels[i]);
        }
        SDL_RenderDebugTextFormat(renderer, 318, 38, "x%d", corruptor.strength);
        if (!cpu_ok) SDL_RenderDebugText(renderer, 576, 38, "CRASHED!");
        SDL_RenderPresent(renderer);

        if (vram_window) {
            SDL_UpdateTexture(vram_texture, nullptr, bus.gpu.vram.data(), Gpu::VRAM_WIDTH * 2);
            SDL_RenderTexture(vram_renderer, vram_texture, nullptr, nullptr);
            SDL_RenderPresent(vram_renderer);
        }
        // PAL: one frame every 20 ms.
        next_frame += 20;
        const uint64_t now = SDL_GetTicks();
        if (now < next_frame) SDL_Delay(uint32_t(next_frame - now));
        else next_frame = now;
    }
    close_vram();
    SDL_Quit();
}