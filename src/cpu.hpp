// cpu.hpp
#pragma once
#include <cstdint>
#include "bus.hpp"

struct Cpu {
    uint32_t regs[32]{};            // regs[0] is always zero
    uint32_t hi = 0;
    uint32_t lo = 0;
    uint32_t pc = 0xBFC00000;       // BIOS entry point
    uint32_t next_pc = 0xBFC00004;  // branch delay slot

    uint32_t cop0[32]{};            // cop0[12] is status register

    bool step(Bus& bus);
};