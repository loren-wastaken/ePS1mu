/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#pragma once
#include <cstdint>
#include <deque>
#include <vector>

// 24 ADPCM voices with ADSR envelopes. No reverb, noise, pitch mod or sweeps yet.
struct Spu {
    std::vector<int16_t> output;            // interleaved stereo, 44100 Hz
    std::vector<uint8_t> ram = std::vector<uint8_t>(512 * 1024);  // sound RAM
    std::deque<int16_t> cd_in;              // CD audio waiting to be mixed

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
        int16_t block[28]{}, old = 0, older = 0;
        int16_t history[3]{};           // the three samples before the current one
    };
    Voice voices[24];
    uint16_t regs[0x200]{};
    uint32_t transfer = 0, counter = 0, endx = 0;

    uint32_t reverb_pos = 0;            // byte address in the work area
    int reverb_in[2]{}, reverb_out[2]{};
    bool reverb_half = false;

    void sample();
    void reverb(int left, int right);
    int rev_read(uint32_t reg, int delta = 0) const;
    void rev_write(uint32_t reg, int value);
    uint32_t rev_address(int offset) const;
    void decode(int n);
    void envelope(int n);
};