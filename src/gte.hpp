/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#pragma once
#include <cstdint>

// Geometry Transformation Engine (COP2), following psx-spx.
struct Gte {
    uint32_t data[32]{}, ctrl[32]{};

    uint32_t read_data(uint32_t r) const;
    void write_data(uint32_t r, uint32_t v);
    uint32_t read_ctrl(uint32_t r) const;
    void write_ctrl(uint32_t r, uint32_t v);
    void command(uint32_t instr);

private:
    int shift = 0;
    bool lm = false;

    void flag(int bit) { ctrl[31] |= 1u << bit; }
    int ir(int i) const { return int16_t(data[8 + i]); }               // IR0..IR3
    int element(int base, int k) const { return int16_t(ctrl[base + k / 2] >> ((k & 1) * 16)); }
    int64_t add44(int i, int64_t a, int64_t b);
    void set_mac_ir(int i, int64_t full);
    void set_ir(int i, int value, bool positive);
    int limit(int value, int lo, int hi, int bit);
    void set_mac0(int64_t v);
    void matrix(int m, const int v[3], const int64_t t[3]);
    void vec(int n, int v[3]) const;
    void push_color();
    void interpolate(const int64_t in[3]);
    void light(int n);
    void color_color(bool depth);
    void rtp(int n, bool depth_cue);
};