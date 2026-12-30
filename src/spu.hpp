#pragma once
#include <cstdint>
#include <vector>

// 24 ADPCM voices with ADSR envelopes. No reverb, noise, pitch mod or sweeps yet.
struct Spu {
    std::vector<int16_t> output;            // interleaved stereo, 44100 Hz

    uint16_t read(uint32_t offset);         // offset from 1F801C00
    void write(uint32_t offset, uint16_t value);
    void dma_write(uint32_t word);
    uint32_t dma_read();
    void tick(uint32_t cycles) {
        for (counter += cycles; counter >= 768; counter -= 768) sample();
    }

private:
    enum Phase { Off, Attack, Decay, Sustain, Release };
    struct Voice {
        Phase phase = Off;
        uint32_t addr = 0, repeat = 0, pitch_counter = 0, wait = 0;
        int level = 0;
        int16_t block[28]{}, old = 0, older = 0, last = 0;
    };
    Voice voices[24];
    std::vector<uint8_t> ram = std::vector<uint8_t>(512 * 1024);
    uint16_t regs[0x200]{};
    uint32_t transfer = 0, counter = 0, endx = 0;

    void sample();
    void decode(int n);
    void envelope(int n);
};