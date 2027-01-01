/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
// bus.hpp  
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "gpu.hpp"
#include "cdrom.hpp"
#include "pad.hpp"
#include "spu.hpp"

struct Bus {
    std::vector<uint8_t> ram = std::vector<uint8_t>(2 * 1024 * 1024);
    std::vector<uint8_t> bios = std::vector<uint8_t>(512 * 1024);

    mutable Gpu gpu;  // read32 is const, read_gp0 is not

    uint32_t dma[32]{};  // registers 1F801080..1F8010FF

    // Interrupt controller: bit 0 = VBlank, bit 3 = DMA.
    uint32_t irq_stat = 0, irq_mask = 0;
    uint32_t cycles = 0, frames = 0;

    // Root counters 0-2. Clock sources are approximated.
    struct Timer { uint32_t value = 0, mode = 0, target = 0, rest = 0; };
    mutable Timer timers[3];
    void tick_timers(uint32_t n) {
        for (int i = 0; i < 3; ++i) {
            Timer& t = timers[i];
            uint32_t divider = 1;
            if (i == 1 && (t.mode & 0x100)) divider = 2160;  // horizontal blanks
            if (i == 2 && (t.mode & 0x200)) divider = 8;
            t.rest += n;
            while (t.rest >= divider) {
                t.rest -= divider;
                ++t.value;
                bool irq = false;
                if (t.value == t.target) { t.mode |= 0x800; irq = t.mode & 0x10; }
                if (t.value > 0xFFFF) { t.value = 0; t.mode |= 0x1000; irq |= bool(t.mode & 0x20); }
                if ((t.mode & 0x08) && t.value > t.target) t.value = 0;
                if (irq) irq_stat |= 1u << (4 + i);
            }
        }
    }
    uint32_t read_timer(uint32_t p) const {
        Timer& t = timers[(p >> 4) & 3];
        if ((p & 0xF) == 0) return t.value;
        if ((p & 0xF) == 8) return t.target;
        const uint32_t mode = t.mode;
        t.mode &= ~0x1800u;                 // reading clears the "reached" bits
        return mode;
    }
    void write_timer(uint32_t p, uint32_t v) {
        Timer& t = timers[(p >> 4) & 3];
        if ((p & 0xF) == 0) t.value = v & 0xFFFF;
        else if ((p & 0xF) == 8) t.target = v & 0xFFFF;
        else { t.mode = v & 0x3FF; t.value = 0; }
    }

    // Called once per instruction, counting each as about 2 CPU cycles.
    void tick() {
        cycles += 2;
        tick_timers(2);
        spu.tick(2);
        if (pad.tick(2)) irq_stat |= 1u << 7;
        if (cdrom.tick(2)) irq_stat |= 1u << 2;
        if (!cdrom.audio.empty()) {
            if (spu.cd_in.size() < 88200)    // at most a second of backlog
                spu.cd_in.insert(spu.cd_in.end(), cdrom.audio.begin(), cdrom.audio.end());
            cdrom.audio.clear();
        }
        if (cycles >= 33868800 / 50) {   // one PAL frame
            cycles = 0;
            ++frames;
            gpu.gpustat ^= 1u << 31;     // odd/even field
            irq_stat |= 1u << 0;
        }
    }
    bool irq_pending() const { return (irq_stat & irq_mask) != 0; }

    mutable Cdrom cdrom;  // reading its response FIFO changes it

    mutable Pad pad;

    mutable Spu spu;

    uint8_t scratchpad[1024]{};  // 1 KB of fast RAM at 1F800000

    bool load_bios(const std::string& path);

    uint8_t read8(uint32_t addr) const;
    uint16_t read16(uint32_t addr) const;
    uint32_t read32(uint32_t addr) const;

    void write8(uint32_t addr, uint8_t value);
    void write16(uint32_t addr, uint16_t value);
    void write32(uint32_t addr, uint32_t value);
    void run_dma(int channel);
};