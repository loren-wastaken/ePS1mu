/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#include "gte.hpp"
#include <algorithm>
#include <bit>

uint32_t Gte::read_data(uint32_t r) const {
    switch (r) {
    case 1: case 3: case 5: case 8: case 9: case 10: case 11: return uint32_t(int16_t(data[r]));
    case 7: case 16: case 17: case 18: case 19: return data[r] & 0xFFFF;
    case 15: return data[14];
    case 28: case 29: {
        uint32_t out = 0;
        for (int i = 1; i <= 3; ++i) out |= uint32_t(std::clamp(ir(i) >> 7, 0, 31)) << (5 * (i - 1));
        return out;
    }
    default: return data[r];
    }
}

void Gte::write_data(uint32_t r, uint32_t v) {
    switch (r) {
    case 15: data[12] = data[13]; data[13] = data[14]; data[14] = v; break;
    case 28: for (int i = 0; i < 3; ++i) data[9 + i] = ((v >> (5 * i)) & 31) << 7; break;
    case 30:
        data[30] = v;
        data[31] = uint32_t(std::countl_zero(int32_t(v) < 0 ? ~v : v));
        break;
    case 29: case 31: break;                                         // read only
    default: data[r] = v; break;
    }
}

uint32_t Gte::read_ctrl(uint32_t r) const {
    switch (r) {
    case 4: case 12: case 20: case 26: case 27: case 29: case 30: return uint32_t(int16_t(ctrl[r]));
    default: return ctrl[r];
    }
}

void Gte::write_ctrl(uint32_t r, uint32_t v) {
    if (r == 31) { v &= 0x7FFFF000; if (v & 0x7F87E000) v |= 0x80000000; }
    ctrl[r] = v;
}

int Gte::limit(int value, int lo, int hi, int bit) {
    if (value < lo) { flag(bit); return lo; }
    if (value > hi) { flag(bit); return hi; }
    return value;
}

// MAC1..3 are 44 bits wide internally.
int64_t Gte::add44(int i, int64_t a, int64_t b) {
    const int64_t r = a + b;
    if (r > 0x7FFFFFFFFFFLL) flag(31 - i);
    if (r < -0x80000000000LL) flag(28 - i);
    return int64_t(uint64_t(r) << 20) >> 20;
}

void Gte::set_ir(int i, int value, bool positive) {
    data[8 + i] = uint32_t(limit(value, positive ? 0 : -0x8000, 0x7FFF, 25 - i));
}

void Gte::set_mac_ir(int i, int64_t full) {
    data[24 + i] = uint32_t(full >> shift);
    set_ir(i, int32_t(data[24 + i]), lm);
}

void Gte::set_mac0(int64_t v) {
    if (v > 0x7FFFFFFFLL) flag(16);
    if (v < -0x80000000LL) flag(15);
    data[24] = uint32_t(v);
}

void Gte::vec(int n, int v[3]) const {
    if (n == 3) { for (int i = 0; i < 3; ++i) v[i] = ir(i + 1); return; }
    v[0] = int16_t(data[n * 2]);
    v[1] = int16_t(data[n * 2] >> 16);
    v[2] = int16_t(data[n * 2 + 1]);
}

// MAC/IR = (t * 1000h + matrix * v) >> shift. m: 0 rotation, 1 light, 2 color.
void Gte::matrix(int m, const int v[3], const int64_t t[3]) {
    for (int i = 0; i < 3; ++i) {
        int64_t sum = t[i] << 12;
        for (int j = 0; j < 3; ++j) sum = add44(i + 1, sum, int64_t(element(m * 8, i * 3 + j)) * v[j]);
        set_mac_ir(i + 1, sum);
    }
}

void Gte::push_color() {
    uint32_t color = data[6] & 0xFF000000;
    for (int i = 0; i < 3; ++i)
        color |= uint32_t(limit(int32_t(data[25 + i]) >> 4, 0, 255, 21 - i)) << (8 * i);
    data[20] = data[21]; data[21] = data[22]; data[22] = color;
}

// Blend towards the far color by IR0.
void Gte::interpolate(const int64_t in[3]) {
    for (int i = 0; i < 3; ++i) {
        const int64_t diff = add44(i + 1, int64_t(int32_t(ctrl[21 + i])) << 12, -in[i]) >> shift;
        set_ir(i + 1, int32_t(diff), false);
        set_mac_ir(i + 1, add44(i + 1, int64_t(ir(i + 1)) * ir(0), in[i]));
    }
}

void Gte::light(int n) {
    int v[3];
    const int64_t none[3] = {0, 0, 0};
    const int64_t bk[3] = {int32_t(ctrl[13]), int32_t(ctrl[14]), int32_t(ctrl[15])};
    vec(n, v);
    matrix(1, v, none);
    vec(3, v);
    matrix(2, v, bk);
}

void Gte::color_color(bool depth) {
    int64_t c[3];
    for (int i = 0; i < 3; ++i) c[i] = (int64_t((data[6] >> (8 * i)) & 0xFF) * ir(i + 1)) << 4;
    if (depth) interpolate(c);
    else for (int i = 0; i < 3; ++i) set_mac_ir(i + 1, c[i]);
    push_color();
}

// The hardware divides with a table and Newton-Raphson; games see its rounding.
static uint32_t divide(uint32_t h, uint32_t sz) {
    const int z = std::countl_zero(uint16_t(sz));
    uint32_t n = h << z, d = sz << z;
    const int index = int((d - 0x7FC0) >> 7);
    const int u = std::max(0, (0x40000 / (index + 0x100) + 1) / 2 - 0x101) + 0x101;
    d = (0x2000080 - d * u) >> 8;
    d = (0x0000080 + d * u) >> 8;
    return uint32_t(std::min<uint64_t>(0x1FFFF, (uint64_t(n) * d + 0x8000) >> 16));
}

void Gte::rtp(int n, bool depth_cue) {
    int v[3];
    vec(n, v);
    int64_t full[3];
    for (int i = 0; i < 3; ++i) {
        full[i] = int64_t(int32_t(ctrl[5 + i])) << 12;
        for (int j = 0; j < 3; ++j) full[i] = add44(i + 1, full[i], int64_t(element(0, i * 3 + j)) * v[j]);
        data[25 + i] = uint32_t(full[i] >> shift);
    }
    set_ir(1, int32_t(data[25]), lm);
    set_ir(2, int32_t(data[26]), lm);
    const int z = int32_t(full[2] >> 12), mac3 = int32_t(data[27]);
    if (z < -0x8000 || z > 0x7FFF) flag(22);       // IR3's flag looks at MAC3 >> 12
    data[11] = uint32_t(std::clamp(mac3, lm ? 0 : -0x8000, 0x7FFF));

    data[16] = data[17]; data[17] = data[18]; data[18] = data[19];
    data[19] = uint32_t(limit(z, 0, 0xFFFF, 18));

    const uint32_t h = ctrl[26] & 0xFFFF;
    uint32_t q = 0x1FFFF;
    if (h < data[19] * 2) q = divide(h, data[19]);
    else flag(17);

    const int64_t x = int64_t(q) * ir(1) + int32_t(ctrl[24]);
    const int64_t y = int64_t(q) * ir(2) + int32_t(ctrl[25]);
    set_mac0(x); set_mac0(y);
    const int sx = limit(int32_t(x >> 16), -0x400, 0x3FF, 14);
    const int sy = limit(int32_t(y >> 16), -0x400, 0x3FF, 13);
    data[12] = data[13]; data[13] = data[14];
    data[14] = (uint32_t(sx) & 0xFFFF) | (uint32_t(sy) << 16);

    if (!depth_cue) return;
    const int64_t p = int64_t(q) * int16_t(ctrl[27]) + int32_t(ctrl[28]);
    set_mac0(p);
    data[8] = uint32_t(limit(int32_t(p >> 12), 0, 0x1000, 12));
}

void Gte::command(uint32_t instr) {
    shift = (instr & (1 << 19)) ? 12 : 0;
    lm = instr & (1 << 10);
    ctrl[31] = 0;
    auto sx = [&](int i) { return int64_t(int16_t(data[12 + i])); };
    auto sy = [&](int i) { return int64_t(int16_t(data[12 + i] >> 16)); };

    switch (instr & 0x3F) {
    case 0x01: rtp(0, true); break;                                   // RTPS
    case 0x30: rtp(0, false); rtp(1, false); rtp(2, true); break;      // RTPT
    case 0x06:                                                        // NCLIP
        set_mac0(sx(0) * (sy(1) - sy(2)) + sx(1) * (sy(2) - sy(0)) + sx(2) * (sy(0) - sy(1)));
        break;
    case 0x2D: case 0x2E: {                                           // AVSZ3, AVSZ4
        const bool four = (instr & 0x3F) == 0x2E;
        int64_t sum = 0;
        for (int i = four ? 16 : 17; i <= 19; ++i) sum += data[i] & 0xFFFF;
        const int64_t mac = sum * int16_t(ctrl[four ? 30 : 29]);
        set_mac0(mac);
        data[7] = uint32_t(limit(int32_t(std::clamp<int64_t>(mac >> 12, -1, 0x10000)), 0, 0xFFFF, 18));
        break;
    }
    case 0x0C: {                                                      // OP
        const int64_t d1 = element(0, 0), d2 = element(0, 4), d3 = int16_t(ctrl[4]);
        const int a = ir(1), b = ir(2), c = ir(3);
        set_mac_ir(1, c * d2 - b * d3);
        set_mac_ir(2, a * d3 - c * d1);
        set_mac_ir(3, b * d1 - a * d2);
        break;
    }
    case 0x12: {                                                      // MVMVA
        const int mx = (instr >> 17) & 3, sel = (instr >> 15) & 3, cv = (instr >> 13) & 3;
        int v[3];
        vec(sel, v);
        int m[9];
        if (mx == 3) {                                                // garbage matrix
            const int r = (data[6] & 0xFF) << 4;
            const int rt13 = element(0, 2), rt22 = element(0, 4);
            const int g[9] = {-r, r, ir(0), rt13, rt13, rt13, rt22, rt22, rt22};
            std::copy(g, g + 9, m);
        } else for (int k = 0; k < 9; ++k) m[k] = element(mx * 8, k);
        static constexpr int base[3] = {5, 13, 21};                   // TR, BK, FC
        for (int i = 0; i < 3; ++i) {
            int64_t sum = cv < 3 ? int64_t(int32_t(ctrl[base[cv] + i])) << 12 : 0;
            for (int j = 0; j < 3; ++j) {
                sum = add44(i + 1, sum, int64_t(m[i * 3 + j]) * v[j]);
                if (cv == 2 && j == 0) {                              // hardware bug with FC
                    set_ir(i + 1, int32_t(sum >> shift), false);
                    sum = 0;
                }
            }
            set_mac_ir(i + 1, sum);
        }
        break;
    }
    case 0x28:                                                        // SQR
        for (int i = 1; i <= 3; ++i) set_mac_ir(i, int64_t(ir(i)) * ir(i));
        break;
    case 0x3D: case 0x3E: {                                           // GPF, GPL
        for (int i = 1; i <= 3; ++i) {
            const int64_t start = (instr & 0x3F) == 0x3E ? int64_t(int32_t(data[24 + i])) << shift : 0;
            set_mac_ir(i, add44(i, start, int64_t(ir(i)) * ir(0)));
        }
        push_color();
        break;
    }
    case 0x1E: light(0); push_color(); break;                         // NCS
    case 0x20: for (int n = 0; n < 3; ++n) { light(n); push_color(); } break;   // NCT
    case 0x1B: light(0); color_color(false); break;                   // NCCS
    case 0x3F: for (int n = 0; n < 3; ++n) { light(n); color_color(false); } break; // NCCT
    case 0x13: light(0); color_color(true); break;                    // NCDS
    case 0x16: for (int n = 0; n < 3; ++n) { light(n); color_color(true); } break;  // NCDT
    case 0x1C: case 0x14: {                                           // CC, CDP
        int v[3];
        const int64_t bk[3] = {int32_t(ctrl[13]), int32_t(ctrl[14]), int32_t(ctrl[15])};
        vec(3, v);
        matrix(2, v, bk);
        color_color((instr & 0x3F) == 0x14);
        break;
    }
    case 0x29: color_color(true); break;                              // DCPL
    case 0x10: case 0x2A: {                                           // DPCS, DPCT
        const bool triple = (instr & 0x3F) == 0x2A;
        for (int n = 0; n < (triple ? 3 : 1); ++n) {
            const uint32_t rgb = data[triple ? 20 : 6];
            int64_t c[3];
            for (int i = 0; i < 3; ++i) c[i] = int64_t((rgb >> (8 * i)) & 0xFF) << 16;
            interpolate(c);
            push_color();
        }
        break;
    }
    case 0x11: {                                                      // INTPL
        const int64_t c[3] = {int64_t(ir(1)) << 12, int64_t(ir(2)) << 12, int64_t(ir(3)) << 12};
        interpolate(c);
        push_color();
        break;
    }
    default: break;
    }
    if (ctrl[31] & 0x7F87E000) ctrl[31] |= 0x80000000;
}