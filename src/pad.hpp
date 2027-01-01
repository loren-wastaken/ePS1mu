/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#pragma once
#include <cstdint>

// SIO0 with one pad in port 1, digital or analog. No memory cards yet.
struct Pad {
    uint16_t buttons = 0xFFFF;          // active low: a 0 bit means pressed
    bool analog = false;                // the DualShock's ANALOG button
    uint8_t sticks[4] = {0x80, 0x80, 0x80, 0x80};  // right X, Y, left X, Y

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
        case 1: if (value == 0x42) { sending_analog = analog; rx = analog ? 0x73 : 0x41; step = 2; ack = true; } else step = 9; break;
        case 2: rx = 0x5A; step = 3; ack = true; break;
        case 3: rx = buttons & 0xFF; step = 4; ack = true; break;
        case 4: rx = buttons >> 8; step = sending_analog ? 5 : 9; ack = sending_analog; break;
        case 5: case 6: case 7: rx = sticks[step - 5]; ++step; ack = true; break;
        case 8: rx = sticks[3]; step = 9; break;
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
    bool has_rx = false, irq = false, sending_analog = false;
    int step = 0, ack_wait = 0;
};