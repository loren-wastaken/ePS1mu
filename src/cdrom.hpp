#pragma once
#include <cstdint>
#include <deque>
#include <vector>

// Minimal CD-ROM controller for a drive with no disc in it.
struct Cdrom {
    uint8_t read(uint32_t port);                // port 0..3
    void write(uint32_t port, uint8_t value);
    bool tick(uint32_t cycles);                 // true = raise the interrupt

private:
    struct Reply { int32_t delay; uint8_t irq; std::vector<uint8_t> bytes; };
    std::deque<Reply> pending;                  // answers not yet delivered
    std::deque<uint8_t> params, response;
    uint8_t index = 0, enable = 0, flag = 0;

    void command(uint8_t cmd);
};