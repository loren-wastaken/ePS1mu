/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#pragma once
#include <cstdint>
#include <array>
#include <deque>
#include <fstream>
#include <string>
#include <vector>

struct Cdrom {
    std::vector<int16_t> audio;                  // 44100 Hz stereo for the SPU
    bool load(const std::string& path);         // obsługa .cue oraz .bin/.iso
    uint8_t read(uint32_t port);                // port 0..3
    void write(uint32_t port, uint8_t value);
    bool tick(uint32_t cycles);                 // true = raise IRQ2
    uint32_t read_data_word();                  // dla DMA kanału 3 (0x1F8010B0)

private:
    struct Track {
        int number = 1;
        std::string bin_path;
        bool is_audio = false;
        uint32_t start_lba = 0;
        uint64_t file_offset = 0;
    };

    struct Reply { int32_t delay; uint8_t irq; std::vector<uint8_t> bytes; };
    std::deque<Reply> pending;
    std::deque<uint8_t> params, response;
    std::vector<uint8_t> data;                  // bufor aktualnie przeczytanego sektora
    size_t data_pos = 0;
    std::vector<uint8_t> sector;                // last sector from disc, waiting for BFRD

    uint8_t index = 0, enable = 0, flag = 0;
    uint8_t mode = 0;                           // rejestr z SetMode (0x0E)
    uint8_t stat = 0x00;                        // bajt statusu napędu
    bool reading = false;
    int32_t read_timer = 0;
    uint32_t target_lba = 0;
    uint32_t current_lba = 0;
    std::array<uint8_t, 8> last_loc{};

    std::vector<Track> tracks;
    std::ifstream active_file;
    std::string active_path;

    bool playing = false, muted = false;        // CD-DA playback
    uint8_t filter_file = 0, filter_channel = 0;
    int xa_old[2]{}, xa_older[2]{};             // ADPCM history, left and right
    int16_t last_sample[2]{};                   // for resampling XA to 44100 Hz
    uint32_t resample = 0;

    const Track* track_at(uint32_t lba) const;
    bool read_raw(uint32_t lba, uint8_t* raw);
    bool play_sector();                         // true = raise IRQ2
    void decode_xa(const uint8_t* raw);
    void command(uint8_t cmd);
    bool read_sector_into_buffer(uint32_t lba);
    bool has_data() const { return data_pos < data.size(); }
};