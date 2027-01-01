/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#pragma once
#include <cstdint>
#include <random>
#include "bus.hpp"

// Flips random bits in the emulated console's memory while it runs.
struct Corruptor {
    enum Target { Vram, Sound, Ram, Count };

    bool enabled = false;
    Target target = Vram;       // the mildest one to start with
    int strength = 1;           // bit flips per frame: 1, 4, 16 ... 1024

    const char* name() const {
        static constexpr const char* names[Count] = {"VRAM", "SOUND", "RAM"};
        return names[target];
    }
    void next_target() { target = Target((target + 1) % Count); }
    void stronger() { if (strength < 1024) strength *= 4; }
    void weaker() { if (strength > 1) strength /= 4; }

    void blast(Bus& bus, int flips) {
        for (int i = 0; i < flips; ++i) {
            const uint32_t bit = random();
            if (target == Vram)
                bus.gpu.vram[random() % bus.gpu.vram.size()] ^= 1u << (bit % 16);
            else if (target == Sound)
                bus.spu.ram[random() % bus.spu.ram.size()] ^= 1u << (bit % 8);
            else    // skip the first 64 KB, where the BIOS kernel lives
                bus.ram[0x10000 + random() % (bus.ram.size() - 0x10000)] ^= 1u << (bit % 8);
        }
    }

private:
    std::mt19937 random{std::random_device{}()};
};