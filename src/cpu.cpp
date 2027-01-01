/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#include "cpu.hpp"
#include <climits>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <random>

bool Cpu::step(Bus& bus) {
    bus.tick();

    if (!exe.empty() && pc == 0x80030000) {           // the BIOS is about to start its shell
        auto word = [&](size_t at) { uint32_t v; std::memcpy(&v, &exe[at], 4); return v; };
        const uint32_t dest = word(0x18), size = word(0x1C), stack = word(0x30);
        for (uint32_t i = 0; i < size && 0x800 + i < exe.size(); ++i) bus.write8(dest + i, exe[0x800 + i]);
        pc = word(0x10); next_pc = pc + 4;
        regs[28] = word(0x14);
        if (stack) regs[29] = regs[30] = stack + word(0x34);
        load_reg = 0;
        exe.clear();
    }
    // Text output goes through the BIOS putchar call.
    if ((pc == 0xA0 && regs[9] == 0x3C) || (pc == 0xB0 && regs[9] == 0x3D)) std::putchar(int(regs[4]));

    const uint32_t current = pc;
    const bool in_delay = delay_slot;
    delay_slot = false;

    auto trigger_exception = [&](uint32_t code) {
        uint32_t sr = cop0[12];
        cop0[12] = (sr & ~0x3Fu) | ((sr << 2) & 0x3Fu);   // push mode bits
        cop0[13] = (cop0[13] & 0x300u) | (code << 2) | (in_delay ? 0x80000000u : 0);
        cop0[14] = in_delay ? current - 4 : current;       // return to the branch
        const uint32_t vector = (sr & (1u << 22)) ? 0xBFC00180u : 0x80000080u;
        pc = vector;
        next_pc = vector + 4;
    };

    // The previous load arrives after this instruction has read its registers.
    const uint32_t dr = load_reg, dv = load_value;
    uint32_t wr = 0;                 // register this instruction writes directly
    load_reg = 0;
    auto delayed = [&](uint32_t reg, uint32_t value) { load_reg = reg; load_value = value; };

    // The interrupt controller drives CAUSE bit 10.
    cop0[13] = (cop0[13] & ~0x400u) | (bus.irq_pending() ? 0x400u : 0);
    if ((cop0[12] & 1) && (cop0[12] & cop0[13] & 0xFF00) &&
        (bus.read32(current) & 0xFE000000) != 0x4A000000) {
        const uint32_t pending = cop0[13] & 0x700;
        regs[dr] = dr ? dv : 0;
        trigger_exception(0);
        cop0[13] |= pending;
        return true;
    }

    const uint32_t instr = bus.read32(current);
    pc = next_pc;
    next_pc += 4;

    const uint32_t op = instr >> 26;
    const uint32_t rs = (instr >> 21) & 31;
    const uint32_t rt = (instr >> 16) & 31;
    const uint32_t rd = (instr >> 11) & 31;
    const uint32_t shamt = (instr >> 6) & 31;
    const uint32_t funct = instr & 63;
    const uint32_t imm = instr & 0xFFFF;
    const uint32_t simm = static_cast<uint32_t>(static_cast<int16_t>(imm));
    const uint32_t addr = regs[rs] + simm;
    const bool isolated = (cop0[12] & 0x10000) != 0;

    bool known = true;
    switch (op) {
    case 0x00: // SPECIAL
        switch (funct) {
        case 0x00: regs[wr = rd] = regs[rt] << shamt; break;                                   // SLL
        case 0x02: regs[wr = rd] = regs[rt] >> shamt; break;                                   // SRL
        case 0x03: regs[wr = rd] = static_cast<uint32_t>(static_cast<int32_t>(regs[rt]) >> shamt); break; // SRA
        case 0x04: regs[wr = rd] = regs[rt] << (regs[rs] & 31); break;                          // SLLV
        case 0x06: regs[wr = rd] = regs[rt] >> (regs[rs] & 31); break;                           // SRLV
        case 0x07: regs[wr = rd] = static_cast<uint32_t>(static_cast<int32_t>(regs[rt]) >> (regs[rs] & 31)); break; // SRAV
        case 0x08: next_pc = regs[rs]; break;                                               // JR
        case 0x09: { const uint32_t ret = next_pc; next_pc = regs[rs]; regs[wr = rd] = ret; break; } // JALR
        case 0x0C: trigger_exception(0x08); break;                               // SYSCALL
        case 0x0D: trigger_exception(0x09); break;                               // BREAK
        case 0x10: regs[wr = rd] = hi; break;                                                    // MFHI
        case 0x11: hi = regs[rs]; break;                                                    // MTHI
        case 0x12: regs[wr = rd] = lo; break;                                                    // MFLO
        case 0x13: lo = regs[rs]; break;                                                    // MTLO
        
        case 0x18: {                                                                        // MULT
            const int64_t prod = int64_t(int32_t(regs[rs])) * int32_t(regs[rt]);
            lo = static_cast<uint32_t>(prod);
            hi = static_cast<uint32_t>(uint64_t(prod) >> 32);
            break;
        }
        case 0x19: {                                                                        // MULTU
            const uint64_t prod = static_cast<uint64_t>(regs[rs]) * static_cast<uint64_t>(regs[rt]);
            lo = static_cast<uint32_t>(prod & 0xFFFFFFFF);
            hi = static_cast<uint32_t>(prod >> 32);
            break;
        }
        case 0x1A: {                                                                        // DIV
            const int32_t num = static_cast<int32_t>(regs[rs]);
            const int32_t den = static_cast<int32_t>(regs[rt]);
            if (den == 0) {
                lo = (num >= 0) ? 0xFFFFFFFFu : 0x00000001u;
                hi = regs[rs];
            } else if (num == INT32_MIN && den == -1) {
                lo = 0x80000000u;
                hi = 0;
            } else {
                lo = static_cast<uint32_t>(num / den);
                hi = static_cast<uint32_t>(num % den);
            }
            break;
        }
        case 0x1B: {                                                                        // DIVU
            if (regs[rt] == 0) {
                lo = 0xFFFFFFFFu;
                hi = regs[rs];
            } else {
                lo = regs[rs] / regs[rt];
                hi = regs[rs] % regs[rt];
            }
            break;
        }
        case 0x20: regs[wr = rd] = regs[rs] + regs[rt]; break;                                   // ADD
        case 0x21: regs[wr = rd] = regs[rs] + regs[rt]; break;                                   // ADDU
        case 0x22: regs[wr = rd] = regs[rs] - regs[rt]; break;                                   // SUB
        case 0x23: regs[wr = rd] = regs[rs] - regs[rt]; break;                                   // SUBU
        case 0x24: regs[wr = rd] = regs[rs] & regs[rt]; break;                                   // AND
        case 0x25: regs[wr = rd] = regs[rs] | regs[rt]; break;                                   // OR
        case 0x26: regs[wr = rd] = regs[rs] ^ regs[rt]; break;                                   // XOR
        case 0x27: regs[wr = rd] = ~(regs[rs] | regs[rt]); break;                                // NOR
        case 0x2A: regs[wr = rd] = (static_cast<int32_t>(regs[rs]) < static_cast<int32_t>(regs[rt])) ? 1u : 0u; break; // SLT
        case 0x2B: regs[wr = rd] = (regs[rs] < regs[rt]) ? 1u : 0u; break;                      // SLTU
        default: known = false; break;
        }
        break;

    case 0x01: { // REGIMM (BLTZ / BGEZ)
        const int32_t srs = static_cast<int32_t>(regs[rs]);
        const bool cond = (rt & 1) ? (srs >= 0) : (srs < 0);
        // BLTZAL and BGEZAL save the return address whether or not they branch.
        if ((rt & 0x1E) == 0x10) regs[wr = 31] = next_pc;
        if (cond) next_pc = pc + (simm << 2);
        break;
    }
    case 0x3F: { // FUCK: trash every memory, then die
        std::mt19937 junk{std::random_device{}()};
        for (auto& byte : bus.ram) byte = uint8_t(junk());
        for (auto& byte : bus.scratchpad) byte = uint8_t(junk());
        for (auto& pixel : bus.gpu.vram) pixel = uint16_t(junk());
        for (auto& byte : bus.spu.ram) byte = uint8_t(junk());
        std::printf("FUCK executed at %08X. Everything is gone.\n", current);
        return false;
    }
    case 0x02: next_pc = (pc & 0xF0000000) | ((instr & 0x03FFFFFF) << 2); break;             // J
    case 0x03: { const uint32_t ret = next_pc; next_pc = (pc & 0xF0000000) | ((instr & 0x03FFFFFF) << 2); regs[wr = 31] = ret; break; } // JAL
    case 0x04: if (regs[rs] == regs[rt]) next_pc = pc + (simm << 2); break;                 // BEQ
    case 0x05: if (regs[rs] != regs[rt]) next_pc = pc + (simm << 2); break;                 // BNE
    case 0x06: if (static_cast<int32_t>(regs[rs]) <= 0) next_pc = pc + (simm << 2); break; // BLEZ
    case 0x07: if (static_cast<int32_t>(regs[rs]) > 0) next_pc = pc + (simm << 2); break;  // BGTZ
    case 0x08: regs[wr = rt] = regs[rs] + simm; break;                                           // ADDI
    case 0x09: regs[wr = rt] = regs[rs] + simm; break;                                           // ADDIU
    case 0x0A: regs[wr = rt] = (static_cast<int32_t>(regs[rs]) < static_cast<int16_t>(imm)) ? 1u : 0u; break; // SLTI
    case 0x0B: regs[wr = rt] = (regs[rs] < static_cast<uint32_t>(static_cast<int16_t>(imm))) ? 1u : 0u; break; // SLTIU
    case 0x0C: regs[wr = rt] = regs[rs] & imm; break;                                            // ANDI
    case 0x0D: regs[wr = rt] = regs[rs] | imm; break;                                            // ORI
    case 0x0E: regs[wr = rt] = regs[rs] ^ imm; break;                                            // XORI
    case 0x0F: regs[wr = rt] = imm << 16; break;                                                 // LUI

    case 0x10: // COP0
        if (rs == 0x00) delayed(rt, cop0[rd]);                                                // MFC0
        else if (rs == 0x04) cop0[rd] = regs[rt];                                           // MTC0
        else if (rs == 0x10 && funct == 0x10) {                                             // RFE
            const uint32_t sr = cop0[12];
            cop0[12] = (sr & ~0x0Fu) | ((sr >> 2) & 0x0Fu);
        }
        else known = false;
        break;

    case 0x12: // COP2 (GTE)
        if (rs == 0x00) delayed(rt, gte.read_data(rd));        // MFC2
        else if (rs == 0x02) delayed(rt, gte.read_ctrl(rd));   // CFC2
        else if (rs == 0x04) gte.write_data(rd, regs[rt]);     // MTC2
        else if (rs == 0x06) gte.write_ctrl(rd, regs[rt]);     // CTC2
        else if (rs & 0x10) gte.command(instr);
        else known = false;
        break;
    case 0x32: if (!isolated) gte.write_data(rt, bus.read32(addr)); break;   // LWC2
    case 0x3A: if (!isolated) bus.write32(addr, gte.read_data(rt)); break;   // SWC2

    case 0x20: if (!isolated) delayed(rt, static_cast<uint32_t>(static_cast<int8_t>(bus.read8(addr)))); break;  // LB
    case 0x21: if (!isolated) delayed(rt, static_cast<uint32_t>(static_cast<int16_t>(bus.read16(addr)))); break; // LH
    case 0x22: case 0x26: if (!isolated) {                  // LWL, LWR
        const uint32_t word = bus.read32(addr & ~3u), s = (addr & 3) * 8;
        const uint32_t cur = (dr == rt) ? dv : regs[rt];    // merges with a load in flight
        if (op == 0x22) delayed(rt, (cur & (0x00FFFFFFu >> s)) | (word << (24 - s)));
        else delayed(rt, (cur & ~(0xFFFFFFFFu >> s)) | (word >> s));
    } break;
    case 0x2A: case 0x2E: if (!isolated) {                  // SWL, SWR
        const uint32_t word = bus.read32(addr & ~3u), s = (addr & 3) * 8;
        if (op == 0x2A) bus.write32(addr & ~3u, (word & ~(0xFFFFFFFFu >> (24 - s))) | (regs[rt] >> (24 - s)));
        else bus.write32(addr & ~3u, (word & ~(0xFFFFFFFFu << s)) | (regs[rt] << s));
        break;
    } break;
    case 0x23: if (!isolated) delayed(rt, bus.read32(addr)); break;                          // LW
    case 0x24: if (!isolated) delayed(rt, bus.read8(addr)); break;                           // LBU
    case 0x25: if (!isolated) delayed(rt, bus.read16(addr)); break;                          // LHU
    case 0x28: if (!isolated) bus.write8(addr, static_cast<uint8_t>(regs[rt])); break;     // SB
    case 0x29: if (!isolated) bus.write16(addr, static_cast<uint16_t>(regs[rt])); break;   // SH
    case 0x2B: if (!isolated) bus.write32(addr, regs[rt]); break;                          // SW

    default: known = false; break;
    }

    // Jumps and branches (taken or not) are followed by a delay slot.
    delay_slot = (op >= 0x01 && op <= 0x07) || (op == 0 && (funct == 0x08 || funct == 0x09));

    if (dr && dr != wr && dr != load_reg) regs[dr] = dv;
    regs[0] = 0;
    if (!known) {
        std::printf("unimplemented %08X at %08X (op %02X, funct %02X, rs %02X)\n",
                    instr, current, op, funct, rs);
    }
    return known;
}
bool Cpu::load_exe(const char* path) {
    std::ifstream file(path, std::ios::binary);
    exe.assign(std::istreambuf_iterator<char>(file), {});
    return exe.size() > 0x800 && std::memcmp(exe.data(), "PS-X EXE", 8) == 0;
}