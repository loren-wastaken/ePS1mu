#include "cpu.hpp"
#include <climits>
#include <cstdio>

bool Cpu::step(Bus& bus) {
    const uint32_t current = pc;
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

    auto trigger_exception = [&](uint32_t code, uint32_t exc_pc) {
        uint32_t sr = cop0[12];
        sr = (sr & ~0x3Fu) | ((sr << 2) & 0x3Fu);
        cop0[12] = sr;

        cop0[13] = (cop0[13] & ~0x7Cu) | ((code & 0x1Fu) << 2);
        cop0[14] = exc_pc;

        const uint32_t vector = (sr & (1u << 22)) ? 0xBFC00180u : 0x80000080u;
        pc = vector;
        next_pc = vector + 4;
    };

    bool known = true;
    switch (op) {
    case 0x00: // SPECIAL
        switch (funct) {
        case 0x00: regs[rd] = regs[rt] << shamt; break;                                   // SLL
        case 0x02: regs[rd] = regs[rt] >> shamt; break;                                   // SRL
        case 0x03: regs[rd] = static_cast<uint32_t>(static_cast<int32_t>(regs[rt]) >> shamt); break; // SRA
        case 0x04: regs[rd] = regs[rt] << (regs[rs] & 31); break;                          // SLLV
        case 0x06: regs[rd] = regs[rt] >> (regs[rs] & 31); break;                           // SRLV
        case 0x07: regs[rd] = static_cast<uint32_t>(static_cast<int32_t>(regs[rt]) >> (regs[rs] & 31)); break; // SRAV
        case 0x08: next_pc = regs[rs]; break;                                               // JR
        case 0x09: { const uint32_t ret = next_pc; next_pc = regs[rs]; regs[rd] = ret; break; } // JALR
        case 0x0C: trigger_exception(0x08, current); break;                               // SYSCALL
        case 0x0D: trigger_exception(0x09, current); break;                               // BREAK
        case 0x10: regs[rd] = hi; break;                                                    // MFHI
        case 0x11: hi = regs[rs]; break;                                                    // MTHI
        case 0x12: regs[rd] = lo; break;                                                    // MFLO
        case 0x13: lo = regs[rs]; break;                                                    // MTLO
        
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
        case 0x20: regs[rd] = regs[rs] + regs[rt]; break;                                   // ADD
        case 0x21: regs[rd] = regs[rs] + regs[rt]; break;                                   // ADDU
        case 0x23: regs[rd] = regs[rs] - regs[rt]; break;                                   // SUBU
        case 0x24: regs[rd] = regs[rs] & regs[rt]; break;                                   // AND
        case 0x25: regs[rd] = regs[rs] | regs[rt]; break;                                   // OR
        case 0x26: regs[rd] = regs[rs] ^ regs[rt]; break;                                   // XOR
        case 0x27: regs[rd] = ~(regs[rs] | regs[rt]); break;                                // NOR
        case 0x2A: regs[rd] = (static_cast<int32_t>(regs[rs]) < static_cast<int32_t>(regs[rt])) ? 1u : 0u; break; // SLT
        case 0x2B: regs[rd] = (regs[rs] < regs[rt]) ? 1u : 0u; break;                      // SLTU
        default: known = false; break;
        }
        break;

    case 0x01: { // REGIMM (BLTZ / BGEZ)
        const int32_t srs = static_cast<int32_t>(regs[rs]);
        const bool cond = (rt & 1) ? (srs >= 0) : (srs < 0);
        if (cond) next_pc = pc + (simm << 2);
        break;
    }
    case 0x02: next_pc = (pc & 0xF0000000) | ((instr & 0x03FFFFFF) << 2); break;             // J
    case 0x03: { const uint32_t ret = next_pc; next_pc = (pc & 0xF0000000) | ((instr & 0x03FFFFFF) << 2); regs[31] = ret; break; } // JAL
    case 0x04: if (regs[rs] == regs[rt]) next_pc = pc + (simm << 2); break;                 // BEQ
    case 0x05: if (regs[rs] != regs[rt]) next_pc = pc + (simm << 2); break;                 // BNE
    case 0x06: if (static_cast<int32_t>(regs[rs]) <= 0) next_pc = pc + (simm << 2); break; // BLEZ
    case 0x07: if (static_cast<int32_t>(regs[rs]) > 0) next_pc = pc + (simm << 2); break;  // BGTZ
    case 0x08: regs[rt] = regs[rs] + simm; break;                                           // ADDI
    case 0x09: regs[rt] = regs[rs] + simm; break;                                           // ADDIU
    case 0x0A: regs[rt] = (static_cast<int32_t>(regs[rs]) < static_cast<int16_t>(imm)) ? 1u : 0u; break; // SLTI
    case 0x0B: regs[rt] = (regs[rs] < static_cast<uint32_t>(static_cast<int16_t>(imm))) ? 1u : 0u; break; // SLTIU
    case 0x0C: regs[rt] = regs[rs] & imm; break;                                            // ANDI
    case 0x0D: regs[rt] = regs[rs] | imm; break;                                            // ORI
    case 0x0E: regs[rt] = regs[rs] ^ imm; break;                                            // XORI
    case 0x0F: regs[rt] = imm << 16; break;                                                 // LUI

    case 0x10: // COP0
        if (rs == 0x00) regs[rt] = cop0[rd];                                                // MFC0
        else if (rs == 0x04) cop0[rd] = regs[rt];                                           // MTC0
        else if (rs == 0x10 && funct == 0x10) {                                             // RFE
            const uint32_t sr = cop0[12];
            cop0[12] = (sr & ~0x0Fu) | ((sr >> 2) & 0x0Fu);
        }
        else known = false;
        break;

    case 0x20: if (!isolated) regs[rt] = static_cast<uint32_t>(static_cast<int8_t>(bus.read8(addr))); break;  // LB
    case 0x21: if (!isolated) regs[rt] = static_cast<uint32_t>(static_cast<int16_t>(bus.read16(addr))); break; // LH
    case 0x22: case 0x26: if (!isolated) {                  // LWL, LWR
        const uint32_t word = bus.read32(addr & ~3u), s = (addr & 3) * 8;
        if (op == 0x22) regs[rt] = (regs[rt] & (0x00FFFFFFu >> s)) | (word << (24 - s));
        else regs[rt] = (regs[rt] & ~(0xFFFFFFFFu >> s)) | (word >> s);
        break;
    } break;
    case 0x2A: case 0x2E: if (!isolated) {                  // SWL, SWR
        const uint32_t word = bus.read32(addr & ~3u), s = (addr & 3) * 8;
        if (op == 0x2A) bus.write32(addr & ~3u, (word & ~(0xFFFFFFFFu >> (24 - s))) | (regs[rt] >> (24 - s)));
        else bus.write32(addr & ~3u, (word & ~(0xFFFFFFFFu << s)) | (regs[rt] << s));
        break;
    } break;
    case 0x23: if (!isolated) regs[rt] = bus.read32(addr); break;                          // LW
    case 0x24: if (!isolated) regs[rt] = bus.read8(addr); break;                           // LBU
    case 0x25: if (!isolated) regs[rt] = bus.read16(addr); break;                          // LHU
    case 0x28: if (!isolated) bus.write8(addr, static_cast<uint8_t>(regs[rt])); break;     // SB
    case 0x29: if (!isolated) bus.write16(addr, static_cast<uint16_t>(regs[rt])); break;   // SH
    case 0x2B: if (!isolated) bus.write32(addr, regs[rt]); break;                          // SW

    default: known = false; break;
    }

    regs[0] = 0;
    if (!known) {
        std::printf("unimplemented %08X at %08X (op %02X, funct %02X, rs %02X)\n",
                    instr, current, op, funct, rs);
    }
    return known;
}