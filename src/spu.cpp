#include "spu.hpp"
#include <algorithm>

static int clamp16(int v) { return std::clamp(v, -32768, 32767); }
static int volume(uint16_t reg) { return static_cast<int16_t>(reg << 1); }

uint16_t Spu::read(uint32_t off) {
    if (off < 0x180 && (off & 15) == 12) return uint16_t(voices[off >> 4].level);
    if (off == 0x19C) return endx & 0xFFFF;
    if (off == 0x19E) return endx >> 16;
    if (off == 0x1AE) return regs[0x1AA / 2] & 0x3F;          // SPUSTAT mirrors SPUCNT
    return regs[(off & 0x3FF) / 2];
}

void Spu::write(uint32_t off, uint16_t value) {
    off &= 0x3FF;
    regs[off / 2] = value;
    if (off < 0x180 && (off & 15) == 14) voices[off >> 4].repeat = value * 8u;
    if (off == 0x1A6) transfer = value * 8u;
    if (off == 0x1A8) {                                       // manual upload
        ram[transfer] = value & 0xFF; ram[transfer + 1] = value >> 8;
        transfer = (transfer + 2) & 0x7FFFF;
    }
    const bool on = off == 0x188 || off == 0x18A, stop = off == 0x18C || off == 0x18E;
    if (!on && !stop) return;
    const int first = (off & 2) ? 16 : 0;
    for (int n = first; n < 24 && n < first + 16; ++n) {
        if (!(value & (1 << (n - first)))) continue;
        Voice& v = voices[n];
        if (stop) { if (v.phase != Off) { v.phase = Release; v.wait = 0; } continue; }
        v = Voice{};
        v.phase = Attack;
        v.addr = regs[n * 8 + 3] * 8u;
        v.repeat = v.addr;
        endx &= ~(1u << n);
        decode(n);
    }
}

void Spu::dma_write(uint32_t word) {
    for (int i = 0; i < 4; ++i, transfer = (transfer + 1) & 0x7FFFF)
        ram[transfer] = uint8_t(word >> (8 * i));
}

uint32_t Spu::dma_read() {
    uint32_t word = 0;
    for (int i = 0; i < 4; ++i, transfer = (transfer + 1) & 0x7FFFF)
        word |= uint32_t(ram[transfer]) << (8 * i);
    return word;
}

// One 16 byte block holds 28 samples.
void Spu::decode(int n) {
    static constexpr int f0[5] = {0, 60, 115, 98, 122}, f1[5] = {0, 0, -52, -55, -60};
    Voice& v = voices[n];
    const uint32_t a = v.addr & 0x7FFF0;
    int shift = ram[a] & 15;
    if (shift > 12) shift = 9;
    const int filter = std::min(ram[a] >> 4, 4);
    if (ram[a + 1] & 4) v.repeat = a;                         // loop start
    for (int i = 0; i < 28; ++i) {
        const int nibble = (ram[a + 2 + i / 2] >> ((i & 1) * 4)) & 15;
        const int raw = int16_t(nibble << 12) >> shift;
        const int s = clamp16(raw + (v.old * f0[filter] + v.older * f1[filter] + 32) / 64);
        v.older = v.old;
        v.old = v.block[i] = int16_t(s);
    }
}

void Spu::envelope(int n) {
    Voice& v = voices[n];
    if (v.wait) { --v.wait; return; }
    const uint16_t lo = regs[n * 8 + 4], hi = regs[n * 8 + 5];
    int shift = 0, step = 0;
    bool down = false, expo = false;
    switch (v.phase) {
    case Attack:  expo = lo & 0x8000; shift = (lo >> 10) & 31; step = 7 - ((lo >> 8) & 3); break;
    case Decay:   expo = down = true; shift = (lo >> 4) & 15; step = -8; break;
    case Sustain: expo = hi & 0x8000; down = hi & 0x4000; shift = (hi >> 8) & 31;
                  step = down ? -8 + ((hi >> 6) & 3) : 7 - ((hi >> 6) & 3); break;
    case Release: expo = hi & 0x20; down = true; shift = hi & 31; step = -8; break;
    default: return;
    }
    uint32_t wait = 1u << std::max(0, shift - 11);
    step *= 1 << std::max(0, 11 - shift);
    if (expo && !down && v.level > 0x6000) wait *= 4;
    if (expo && down) step = (step * v.level) >> 15;
    v.wait = wait - 1;
    v.level = std::clamp(v.level + step, 0, 0x7FFF);
    if (v.phase == Attack && v.level == 0x7FFF) v.phase = Decay;
    else if (v.phase == Decay && v.level <= ((lo & 15) + 1) * 0x800) v.phase = Sustain;
    else if (v.phase == Release && v.level == 0) v.phase = Off;
}

void Spu::sample() {
    int left = 0, right = 0;
    for (int n = 0; n < 24; ++n) {
        Voice& v = voices[n];
        if (v.phase == Off) continue;
        const uint32_t index = v.pitch_counter >> 12, frac = v.pitch_counter & 0xFFF;
        const int now = v.block[index];
        const int s = v.last + (((now - v.last) * int(frac)) >> 12);   // linear interpolation
        envelope(n);
        const int out = (s * v.level) >> 15;
        left += (out * volume(regs[n * 8])) >> 15;
        right += (out * volume(regs[n * 8 + 1])) >> 15;

        v.pitch_counter += std::min<uint32_t>(regs[n * 8 + 2], 0x3FFF);
        if ((v.pitch_counter >> 12) != index) v.last = int16_t(now);
        if ((v.pitch_counter >> 12) >= 28) {
            v.pitch_counter -= 28u << 12;
            const uint8_t flags = ram[(v.addr & 0x7FFF0) + 1];
            v.addr += 16;
            if (flags & 1) {                                  // end of sample
                endx |= 1u << n;
                v.addr = v.repeat;
                if (!(flags & 2)) { v.phase = Off; v.level = 0; continue; }
            }
            decode(n);
        }
    }
    const uint16_t ctrl = regs[0x1AA / 2];
    const bool audible = (ctrl & 0xC000) == 0xC000;           // enabled and not muted
    left = (clamp16(left) * volume(regs[0x180 / 2])) >> 15;
    right = (clamp16(right) * volume(regs[0x182 / 2])) >> 15;
    output.push_back(int16_t(audible ? clamp16(left) : 0));
    output.push_back(int16_t(audible ? clamp16(right) : 0));
}