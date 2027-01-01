/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
// bus.cpp
#include "bus.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>

static int log_count = 0;
static uint32_t physical(uint32_t addr) {
    const uint32_t p = addr & 0x1FFFFFFF;
    return p < 0x800000 ? p & 0x1FFFFF : p;
}

bool Bus::load_bios(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file || file.tellg() != static_cast<std::streamoff>(bios.size())) return false;
    file.seekg(0);
    return static_cast<bool>(file.read(reinterpret_cast<char*>(bios.data()), bios.size()));
}

uint8_t Bus::read8(uint32_t addr) const {
    const uint32_t p = physical(addr);
    if (p >= 0x1F800000 && p <= 0x1F800400 - 1) {
        uint8_t v;
        std::memcpy(&v, &scratchpad[p - 0x1F800000], 1);
        return v;
    }
    if (p == 0x1F801044) return pad.read_stat();
    if (p == 0x1F80104A) return pad.read_ctrl();
    if (p == 0x1F801040) return pad.read_data();
    if (p >= 0x1F801800 && p <= 0x1F801803) return cdrom.read(p & 3);
    if (p < ram.size()) return ram[p];
    if (p >= 0x1FC00000 && p < 0x1FC00000 + bios.size()) return bios[p - 0x1FC00000];
    if (++log_count <= 40) std::printf("unhandled read8   %08X\n", addr);
    return 0;
}

uint16_t Bus::read16(uint32_t addr) const {
    const uint32_t p = physical(addr);
    if (p >= 0x1F800000 && p <= 0x1F800400 - 2) {
        uint16_t v;
        std::memcpy(&v, &scratchpad[p - 0x1F800000], 2);
        return v;
    }
    if (p >= 0x1F801C00 && p < 0x1F802000) return spu.read(p - 0x1F801C00);
    if (p >= 0x1F801100 && p < 0x1F801130) return read_timer(p);
    if (p == 0x1F801044) return pad.read_stat();
    if (p == 0x1F80104A) return pad.read_ctrl();
    if (p == 0x1F801040) return pad.read_data();
    if (p == 0x1F801070) return irq_stat;
    if (p == 0x1F801074) return irq_mask;
    uint16_t value = 0;
    if (p <= ram.size() - 2) std::memcpy(&value, &ram[p], 2);
    else if (p >= 0x1FC00000 && p <= 0x1FC00000 + bios.size() - 2)
        std::memcpy(&value, &bios[p - 0x1FC00000], 2);
    else if (++log_count <= 40) std::printf("unhandled read16  %08X\n", addr);
    return value;
}

uint32_t Bus::read32(uint32_t addr) const {
    const uint32_t p = physical(addr);
    if (p >= 0x1F800000 && p <= 0x1F800400 - 4) {
        uint32_t v;
        std::memcpy(&v, &scratchpad[p - 0x1F800000], 4);
        return v;
    }
    if (p >= 0x1F801C00 && p < 0x1F802000) return spu.read(p - 0x1F801C00) | (spu.read(p - 0x1F801BFE) << 16);
    if (p >= 0x1F801100 && p < 0x1F801130) return read_timer(p);
    if (p == 0x1F801044) return pad.read_stat();
    if (p == 0x1F80104A) return pad.read_ctrl();
    if (p == 0x1F801040) return pad.read_data();
    if (p == 0x1F801070) return irq_stat;
    if (p == 0x1F801074) return irq_mask;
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
    if (p >= 0x1F800000 && p <= 0x1F800400 - 1) {
        std::memcpy(&scratchpad[p - 0x1F800000], &value, 1);
        return;
    }
    if (p == 0x1F801040) { pad.write_data(value); return; }
    if (p >= 0x1F801800 && p <= 0x1F801803) { cdrom.write(p & 3, value); return; }
    if (p < ram.size()) ram[p] = value;
    else if (++log_count <= 40) std::printf("ignored write8    %08X = %02X\n", addr, value);
}

void Bus::write16(uint32_t addr, uint16_t value) {
    const uint32_t p = physical(addr);
    if (p >= 0x1F800000 && p <= 0x1F800400 - 2) {
        std::memcpy(&scratchpad[p - 0x1F800000], &value, 2);
        return;
    }
    if (p >= 0x1F801C00 && p < 0x1F802000) { spu.write(p - 0x1F801C00, value); return; }
    if (p == 0x1F801040) { pad.write_data(value & 0xFF); return; }
    if (p == 0x1F80104A) { pad.write_ctrl(value); return; }
    if (p >= 0x1F801100 && p < 0x1F801130) { write_timer(p, value); return; }
    if (p == 0x1F801070) { irq_stat &= value; return; }  // writing 0 acknowledges
    if (p == 0x1F801074) { irq_mask = value & 0x7FF; return; }
    if (p <= ram.size() - 2) std::memcpy(&ram[p], &value, 2);
    else if (++log_count <= 40) std::printf("ignored write16   %08X = %04X\n", addr, value);
}

void Bus::write32(uint32_t addr, uint32_t value) {
    const uint32_t p = physical(addr);
    if (p >= 0x1F800000 && p <= 0x1F800400 - 4) {
        std::memcpy(&scratchpad[p - 0x1F800000], &value, 4);
        return;
    }
    if (p >= 0x1F801C00 && p < 0x1F802000) { spu.write(p - 0x1F801C00, value & 0xFFFF); spu.write(p - 0x1F801BFE, value >> 16); return; }
    if (p >= 0x1F801100 && p < 0x1F801130) { write_timer(p, value); return; }
    if (p == 0x1F801070) { irq_stat &= value; return; }  // writing 0 acknowledges
    if (p == 0x1F801074) { irq_mask = value & 0x7FF; return; }
    if (p == 0x1F801810) { gpu.write_gp0(value); return; }
    if (p == 0x1F801814) { gpu.write_gp1(value); return; }
    if (p >= 0x1F801080 && p < 0x1F801100) {
        const uint32_t i = (p - 0x1F801080) / 4;
        if (i == 29) {  // DICR: bits 24-30 are flags, cleared by writing 1
            const uint32_t flags = dma[29] & ~value & 0x7F000000;
            dma[29] = (value & 0x00FF803F) | flags;
            if (flags && (value & 0x00800000)) dma[29] |= 0x80000000;
            return;
        }
        dma[i] = value;
        // CHCR: bit 24 starts a transfer (channel 6 also uses trigger bit 28).
        if (i < 28 && i % 4 == 2 && (value & 0x01000000)) run_dma(i / 4);
        return;
    }
    if (p <= ram.size() - 4) std::memcpy(&ram[p], &value, 4);
    else if (++log_count <= 40) std::printf("ignored write32   %08X = %08X\n", addr, value);
}
// Never more than all of RAM, even if the size register holds garbage.
static uint32_t dma_words(uint32_t bcr, uint32_t mode) {
    const uint64_t words = uint64_t(bcr & 0xFFFF) * (mode == 1 ? bcr >> 16 : 1);
    return uint32_t(words < 0x80000 ? words : 0x80000);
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
        const uint32_t count = dma_words(bcr, mode);
        for (uint32_t n = 0; n < count; ++n, addr = (addr + 4) & 0x1FFFFC)
            gpu.write_gp0(read32(addr));
    }
    if (channel == 2 && mode != 2 && !(chcr & 1)) {  // GPU -> RAM
        const uint32_t count = dma_words(bcr, mode);
        for (uint32_t n = 0; n < count; ++n, addr = (addr + 4) & 0x1FFFFC)
            write32(addr, gpu.read_gp0());
    }
    if (channel == 4) {                       // SPU sound RAM
        const uint32_t count = dma_words(bcr, mode);
        for (uint32_t n = 0; n < count; ++n, addr = (addr + 4) & 0x1FFFFC) {
            if (chcr & 1) spu.dma_write(read32(addr));
            else write32(addr, spu.dma_read());
        }
    }
    if (channel == 3) {                       // CD-ROM -> RAM
        const uint32_t count = (bcr & 0xFFFF) * (mode == 1 ? (bcr >> 16) : 1);
        for (uint32_t n = 0; n < count; ++n, addr = (addr + 4) & 0x1FFFFC) {
            write32(addr, cdrom.read_data_word());
        }
    }
    chcr &= ~0x11000000u;  // not busy any more

    uint32_t& dicr = dma[29];
    if (dicr & (1u << (16 + channel))) {
        dicr |= 1u << (24 + channel);
        if (dicr & 0x00800000) {
            if (!(dicr & 0x80000000)) irq_stat |= 1u << 3;
            dicr |= 0x80000000;
        }
    }
}