#include "cdrom.hpp"
#include <cstdio>

uint8_t Cdrom::read(uint32_t port) {
    if (port == 0)  // status: parameter FIFO empty/ready, response available
        return index | (params.empty() ? 0x08 : 0) | 0x10 | (response.empty() ? 0 : 0x20);
    if (port == 1) {
        if (response.empty()) return 0;
        const uint8_t value = response.front();
        response.pop_front();
        return value;
    }
    if (port == 3) return 0xE0 | ((index & 1) ? flag : enable);
    return 0;
}

void Cdrom::write(uint32_t port, uint8_t value) {
    if (port == 0) index = value & 3;
    else if (port == 1 && index == 0) command(value);
    else if (port == 2 && index == 0) params.push_back(value);
    else if (port == 2 && index == 1) enable = value & 0x1F;
    else if (port == 3 && index == 1) {         // acknowledge
        flag &= ~(value & 0x1F);
        if (value & 0x40) params.clear();
    }
}

void Cdrom::command(uint8_t cmd) {
    const uint8_t stat = 0x00;                  // motor off, lid closed
    auto reply = [&](uint8_t irq, std::vector<uint8_t> bytes, int32_t delay = 50000) {
        pending.push_back({delay, irq, std::move(bytes)});
    };
    response.clear();
    switch (cmd) {
    case 0x01: case 0x02: case 0x0B: case 0x0C: case 0x0D: case 0x0E:
        reply(3, {stat}); break;                // GetStat, SetLoc, Mute, SetMode...
    case 0x07: case 0x08: case 0x09: case 0x0A: // MotorOn, Stop, Pause, Init
        reply(3, {stat}); reply(2, {stat}, 100000); break;
    case 0x19:                                  // Test 20h: controller date/version
        if (!params.empty() && params[0] == 0x20) reply(3, {0x95, 0x05, 0x16, 0xC1});
        else reply(5, {0x11, 0x10});
        break;
    case 0x1A:                                  // GetID: no disc
        reply(3, {stat}); reply(5, {0x08, 0x40, 0, 0, 0, 0, 0, 0}, 100000); break;
    default:                                    // anything that needs a disc
        std::printf("CD-ROM command %02X without disc\n", cmd);
        reply(5, {0x11, 0x80});
        break;
    }
    params.clear();
}

bool Cdrom::tick(uint32_t cycles) {
    // The next answer waits until the previous interrupt was acknowledged.
    if (pending.empty() || flag) return false;
    Reply& next = pending.front();
    if ((next.delay -= static_cast<int32_t>(cycles)) > 0) return false;
    flag = next.irq;
    response.assign(next.bytes.begin(), next.bytes.end());
    pending.pop_front();
    return (flag & enable) != 0;
}