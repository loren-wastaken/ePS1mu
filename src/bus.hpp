// bus.hpp  
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "gpu.hpp"

struct Bus {
    std::vector<uint8_t> ram = std::vector<uint8_t>(2 * 1024 * 1024);
    std::vector<uint8_t> bios = std::vector<uint8_t>(512 * 1024);

    mutable Gpu gpu;  // read32 is const, read_gp0 is not

    uint32_t dma[32]{};  // registers 1F801080..1F8010FF

    bool load_bios(const std::string& path);

    uint8_t read8(uint32_t addr) const;
    uint16_t read16(uint32_t addr) const;
    uint32_t read32(uint32_t addr) const;

    void write8(uint32_t addr, uint8_t value);
    void write16(uint32_t addr, uint16_t value);
    void write32(uint32_t addr, uint32_t value);
    void run_dma(int channel);
};