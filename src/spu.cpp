/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#include "spu.hpp"
#include <algorithm>
#include "gauss.hpp"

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
    if (off == 0x1A2) reverb_pos = value * 8u;               // reverb work area start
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
    int left = 0, right = 0, wet_l = 0, wet_r = 0;
    const uint32_t echo = regs[0x198 / 2] | (uint32_t(regs[0x19A / 2]) << 16);
    for (int n = 0; n < 24; ++n) {
        Voice& v = voices[n];
        if (v.phase == Off) continue;
        const uint32_t index = v.pitch_counter >> 12, g = (v.pitch_counter >> 4) & 0xFF;
        const int now = v.block[index];
        const int s = ((GAUSS[0x0FF - g] * v.history[0]) >> 15) + ((GAUSS[0x1FF - g] * v.history[1]) >> 15)
                    + ((GAUSS[0x100 + g] * v.history[2]) >> 15) + ((GAUSS[g] * now) >> 15);
        envelope(n);
        const int out = (s * v.level) >> 15;
        const int l = (out * volume(regs[n * 8])) >> 15, r = (out * volume(regs[n * 8 + 1])) >> 15;
        left += l; right += r;
        if (echo & (1u << n)) { wet_l += l; wet_r += r; }

        v.pitch_counter += std::min<uint32_t>(regs[n * 8 + 2], 0x3FFF);
        for (uint32_t i = index; i < (v.pitch_counter >> 12) && i < 28; ++i) {
            v.history[0] = v.history[1]; v.history[1] = v.history[2]; v.history[2] = v.block[i];
        }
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
    // CD audio (CD-DA or XA), with its own volume. SPUCNT bit 0 enables it.
    if (cd_in.size() >= 2) {
        const uint16_t control = regs[0x1AA / 2];
        if (control & 1) {
            const int l = (cd_in[0] * int16_t(regs[0x1B0 / 2])) >> 15;
            const int r = (cd_in[1] * int16_t(regs[0x1B2 / 2])) >> 15;
            left += l; right += r;
            if (control & 4) { wet_l += l; wet_r += r; }
        }
        cd_in.pop_front(); cd_in.pop_front();
    }
    reverb(clamp16(wet_l), clamp16(wet_r));
    const uint16_t ctrl = regs[0x1AA / 2];
    const bool audible = (ctrl & 0xC000) == 0xC000;           // enabled and not muted
    left = (clamp16(left) * volume(regs[0x180 / 2])) >> 15;
    right = (clamp16(right) * volume(regs[0x182 / 2])) >> 15;
    left += (reverb_out[0] * int16_t(regs[0x184 / 2])) >> 15;
    right += (reverb_out[1] * int16_t(regs[0x186 / 2])) >> 15;
    output.push_back(int16_t(audible ? clamp16(left) : 0));
    output.push_back(int16_t(audible ? clamp16(right) : 0));
}

// The work area runs from its start register to the end of sound RAM, as a ring.
uint32_t Spu::rev_address(int offset) const {
    const int base = regs[0x1A2 / 2] * 8, size = 0x80000 - base;
    int rel = (int(reverb_pos) - base + offset) % size;
    if (rel < 0) rel += size;
    return uint32_t(base + rel) & 0x7FFFE;
}
int Spu::rev_read(uint32_t reg, int delta) const {
    const uint32_t a = rev_address(regs[reg / 2] * 8 + delta);
    return int16_t(ram[a] | (ram[a + 1] << 8));
}
void Spu::rev_write(uint32_t reg, int value) {
    if (!(regs[0x1AA / 2] & 0x80)) return;                    // reverb writes disabled
    const uint32_t a = rev_address(regs[reg / 2] * 8);
    value = clamp16(value);
    ram[a] = value & 0xFF; ram[a + 1] = (value >> 8) & 0xFF;
}

// Runs at 22050 Hz. Simple averaging stands in for the hardware resampling filter.
void Spu::reverb(int left, int right) {
    reverb_half = !reverb_half;
    if (reverb_half) { reverb_in[0] = left; reverb_in[1] = right; return; }
    auto vol = [&](uint32_t reg) { return int(int16_t(regs[reg / 2])); };
    auto mul = [](int a, int b) { return (a * b) >> 15; };
    const int in[2] = {mul((reverb_in[0] + left) / 2, vol(0x1FC)), mul((reverb_in[1] + right) / 2, vol(0x1FE))};

    for (int c = 0; c < 2; ++c) {                             // wall reflections
        const uint32_t same = 0x1D4 + 2 * c, diff = 0x1E4 + 2 * c;
        const uint32_t same_src = 0x1E0 + 2 * c, diff_src = 0x1F0 + 2 * (1 - c);
        for (auto [dst, src] : {std::pair{same, same_src}, std::pair{diff, diff_src}}) {
            const int old = rev_read(dst, -2);
            const int target = clamp16(in[c] + mul(rev_read(src), vol(0x1CE)));
            rev_write(dst, mul(clamp16(target - old), vol(0x1C4)) + old);
        }
    }
    for (int c = 0; c < 2; ++c) {
        int out = 0;                                          // four comb filters
        const uint32_t comb[4] = {0x1D8, 0x1DC, 0x1E8, 0x1EC};
        for (int i = 0; i < 4; ++i) out += mul(vol(0x1C6 + 2 * i), rev_read(comb[i] + 2 * c));
        out = clamp16(out);
        for (int stage = 0; stage < 2; ++stage) {             // two all pass filters
            const uint32_t m = 0x1F4 + 4 * stage + 2 * c;
            const int delayed = rev_read(m, -int(regs[(0x1C0 + 2 * stage) / 2]) * 8);
            const int v = vol(0x1D0 + 2 * stage);
            out = clamp16(out - mul(v, delayed));
            rev_write(m, out);
            out = clamp16(mul(out, v) + delayed);
        }
        reverb_out[c] = out;
    }
    reverb_pos = rev_address(2);
}