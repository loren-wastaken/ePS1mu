/* ePS1mu Project
 * Last updated: 31-12-2026 10-48-18
 * snowyNate
 */
// cpu.hpp
#pragma once
#include <cstdint>
#include "bus.hpp"
#include "gte.hpp"

struct Cpu {
    uint32_t regs[32]{};            // regs[0] is always zero
    uint32_t hi = 0;
    uint32_t lo = 0;
    uint32_t pc = 0xBFC00000;       // BIOS entry point
    uint32_t next_pc = 0xBFC00004;  // branch delay slot

    uint32_t cop0[32]{};            // cop0[12] is status register

    Gte gte;
    uint32_t load_reg = 0, load_value = 0;  // load still in flight
    bool delay_slot = false;         // is the instruction at pc a delay slot?

    std::vector<uint8_t> exe;           // PS-X EXE waiting for the BIOS to finish setup

    bool load_exe(const char* path);
    bool step(Bus& bus);
};