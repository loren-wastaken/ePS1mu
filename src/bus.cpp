// bus.cpp
#include "bus.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>

static int log_count = 0;
static uint32_t physical(uint32_t addr) { return addr & 0x1FFFFFFF; }

bool Bus::load_bios(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file || file.tellg() != static_cast<std::streamoff>(bios.size())) return false;
    file.seekg(0);
    return static_cast<bool>(file.read(reinterpret_cast<char*>(bios.data()), bios.size()));
}

uint8_t Bus::read8(uint32_t addr) const {
    const uint32_t p = physical(addr);
    if (p < ram.size()) return ram[p];
    if (p >= 0x1FC00000 && p < 0x1FC00000 + bios.size()) return bios[p - 0x1FC00000];
    if (++log_count <= 40) std::printf("unhandled read8   %08X\n", addr);
    return 0;
}

uint16_t Bus::read16(uint32_t addr) const {
    const uint32_t p = physical(addr);
    uint16_t value = 0;
    if (p <= ram.size() - 2) std::memcpy(&value, &ram[p], 2);
    else if (p >= 0x1FC00000 && p <= 0x1FC00000 + bios.size() - 2)
        std::memcpy(&value, &bios[p - 0x1FC00000], 2);
    else if (++log_count <= 40) std::printf("unhandled read16  %08X\n", addr);
    return value;
}

uint32_t Bus::read32(uint32_t addr) const {
    const uint32_t p = physical(addr);
    uint32_t value = 0;
    if (p == 0x1F801810) return gpu.read_gp0();   // GPUREAD
    if (p == 0x1F801814) return gpu.read_stat();  // GPUSTAT
    if (p >= 0x1F801080 && p < 0x1F801100) return dma[(p - 0x1F801080) / 4];
    if (p <= ram.size() - 4) std::memcpy(&value, &ram[p], 4);
    else if (p >= 0x1FC00000 && p <= 0x1FC00000 + bios.size() - 4)
        std::memcpy(&value, &bios[p - 0x1FC00000], 4);
    else if (++log_count <= 40) std::printf("unhandled read32  %08X\n", addr);
    return value;
}

void Bus::write8(uint32_t addr, uint8_t value) {
    const uint32_t p = physical(addr);
    if (p < ram.size()) ram[p] = value;
    else if (++log_count <= 40) std::printf("ignored write8    %08X = %02X\n", addr, value);
}

void Bus::write16(uint32_t addr, uint16_t value) {
    const uint32_t p = physical(addr);
    if (p <= ram.size() - 2) std::memcpy(&ram[p], &value, 2);
    else if (++log_count <= 40) std::printf("ignored write16   %08X = %04X\n", addr, value);
}

void Bus::write32(uint32_t addr, uint32_t value) {
    const uint32_t p = physical(addr);
    if (p == 0x1F801810) { gpu.write_gp0(value); return; }
    if (p == 0x1F801814) { gpu.write_gp1(value); return; }
    if (p >= 0x1F801080 && p < 0x1F801100) {
        const uint32_t i = (p - 0x1F801080) / 4;
        dma[i] = value;
        // CHCR: bit 24 starts a transfer (channel 6 also uses trigger bit 28).
        if (i < 28 && i % 4 == 2 && (value & 0x01000000)) run_dma(i / 4);
        return;
    }
    if (p <= ram.size() - 4) std::memcpy(&ram[p], &value, 4);
    else if (++log_count <= 40) std::printf("ignored write32   %08X = %08X\n", addr, value);
}
// Transfers finish instantly. Only GPU (2) and ordering table clear (6) so far.
void Bus::run_dma(int channel) {
    uint32_t& chcr = dma[channel * 4 + 2];
    uint32_t addr = dma[channel * 4] & 0x1FFFFC;
    const uint32_t bcr = dma[channel * 4 + 1];
    const uint32_t mode = (chcr >> 9) & 3;

    if (channel == 6) {
        const uint32_t count = (bcr & 0xFFFF) ? (bcr & 0xFFFF) : 0x10000;
        for (uint32_t n = 0; n < count; ++n, addr = (addr - 4) & 0x1FFFFC)
            write32(addr, n + 1 == count ? 0x00FFFFFF : (addr - 4) & 0x1FFFFC);
    } else if (channel == 2 && mode == 2) {   // linked list
        for (int guard = 0; guard < 0x10000; ++guard) {
            const uint32_t header = read32(addr);
            for (uint32_t n = 1; n <= (header >> 24); ++n)
                gpu.write_gp0(read32((addr + n * 4) & 0x1FFFFC));
            if (header & 0x800000) break;
            addr = header & 0x1FFFFC;
        }
    } else if (channel == 2 && (chcr & 1)) {  // RAM -> GPU blocks
        const uint32_t count = (bcr & 0xFFFF) * (mode == 1 ? bcr >> 16 : 1);
        for (uint32_t n = 0; n < count; ++n, addr = (addr + 4) & 0x1FFFFC)
            gpu.write_gp0(read32(addr));
    }
    chcr &= ~0x11000000u;  // not busy any more
}