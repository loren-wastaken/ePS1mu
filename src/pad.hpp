/* ePS1mu Project
 * Last updated: 31-12-2026 10-48-18
 * snowyNate
 */
#pragma once
#include <cstdint>

// SIO0 with one digital pad in port 1. No memory cards yet.
struct Pad {
    uint16_t buttons = 0xFFFF;          // active low: a 0 bit means pressed

    uint8_t read_data() {
        const uint8_t value = has_rx ? rx : 0xFF;
        has_rx = false;
        return value;
    }
    uint16_t read_stat() const {        // TX ready/idle, RX waiting, ACK, IRQ
        return 0x05 | (has_rx ? 0x02 : 0) | (ack_wait ? 0x80 : 0) | (irq ? 0x200 : 0);
    }
    uint16_t read_ctrl() const { return ctrl; }

    void write_data(uint8_t value) {
        rx = 0xFF;                      // nobody answering
        has_rx = true;
        const bool port1 = (ctrl & 0x2002) == 0x0002;
        if (!port1) return;
        bool ack = false;               // "send me another byte"
        switch (step) {
        case 0: if (value == 0x01) { step = 1; ack = true; } else step = 9; break;
        case 1: if (value == 0x42) { rx = 0x41; step = 2; ack = true; } else step = 9; break;
        case 2: rx = 0x5A; step = 3; ack = true; break;
        case 3: rx = buttons & 0xFF; step = 4; ack = true; break;
        case 4: rx = buttons >> 8; step = 9; break;
        default: break;                 // ignored until deselected
        }
        if (ack) ack_wait = 500;        // cycles until the ACK pulse
    }
    void write_ctrl(uint16_t value) {
        ctrl = value;
        if (value & 0x10) irq = false;  // acknowledge
        if (value & 0x40) { ctrl = 0; irq = false; has_rx = false; ack_wait = 0; }
        if (!(ctrl & 0x02)) step = 0;   // deselected
    }
    bool tick(uint32_t cycles) {        // true = raise IRQ7
        if (!ack_wait) return false;
        ack_wait -= static_cast<int>(cycles);
        if (ack_wait > 0) return false;
        ack_wait = 0;
        if (!(ctrl & 0x1000)) return false;
        irq = true;
        return true;
    }

private:
    uint16_t ctrl = 0;
    uint8_t rx = 0xFF;
    bool has_rx = false, irq = false;
    int step = 0, ack_wait = 0;
};