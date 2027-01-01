/* ePS1mu Project
 * Last updated: 01-01-2027 11-53-11
 * snowyNate
 */
#include "cdrom.hpp"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <filesystem>
#include <sstream>

namespace fs = std::filesystem;

static uint8_t bcd_to_dec(uint8_t b) { return ((b >> 4) * 10) + (b & 0x0F); }
static uint8_t dec_to_bcd(uint8_t d) { return static_cast<uint8_t>(((d / 10) << 4) | (d % 10)); }

bool Cdrom::load(const std::string& path) {
    tracks.clear();
    active_file.close();
    active_path.clear();

    fs::path p(path);
    if (!fs::exists(p)) return false;

    std::string ext = p.extension().string();
    for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    if (ext != ".cue") {
        tracks.push_back({1, path, false, 0, 0});
        stat = 0x02;
        return true;
    }

    std::ifstream file(path);
    if (!file.is_open()) return false;

    fs::path base_dir = p.parent_path();
    std::string line, current_bin;
    Track cur{};
    bool in_track = false;

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string kw;
        if (!(iss >> kw) || kw == "REM") continue;

        if (kw == "FILE") {
            if (in_track) { tracks.push_back(cur); in_track = false; }
            size_t q1 = line.find('"'), q2 = line.rfind('"');
            std::string fn = (q1 != std::string::npos && q2 > q1)
                ? line.substr(q1 + 1, q2 - q1 - 1)
                : "";
            if (fn.empty()) iss >> fn;
            current_bin = (base_dir / fn).string();
        } else if (kw == "TRACK") {
            if (in_track) tracks.push_back(cur);
            int num = 1;
            std::string trk_mode;
            iss >> num >> trk_mode;
            cur = Track{num, current_bin, trk_mode == "AUDIO", 0, 0};
            in_track = true;
        } else if (kw == "INDEX" && in_track) {
            int idx = 0;
            std::string msf;
            iss >> idx >> msf;
            if (idx == 1) {
                int m = 0, s = 0, f = 0;
                char c1, c2;
                std::istringstream msf_iss(msf);
                msf_iss >> m >> c1 >> s >> c2 >> f;
                uint32_t frames = static_cast<uint32_t>((m * 60 + s) * 75 + f);

                if (tracks.empty()) {
                    cur.start_lba = 0;
                    cur.file_offset = static_cast<uint64_t>(frames) * 2352ULL;
                } else if (cur.bin_path == tracks.back().bin_path) {
                    cur.start_lba = frames;
                    cur.file_offset = static_cast<uint64_t>(frames) * 2352ULL;
                } else {
                    uint32_t prev_len = static_cast<uint32_t>(fs::file_size(tracks.back().bin_path) / 2352ULL);
                    cur.start_lba = tracks.back().start_lba + prev_len + frames;
                    cur.file_offset = static_cast<uint64_t>(frames) * 2352ULL;
                }
            }
        }
    }
    if (in_track) tracks.push_back(cur);

    if (!tracks.empty()) stat = 0x02;
    return !tracks.empty();
}

uint8_t Cdrom::read(uint32_t port) {
    if (port == 0) {
        return index
            | (params.empty() ? 0x08 : 0)
            | (params.size() < 16 ? 0x10 : 0)
            | (response.empty() ? 0 : 0x20)
            | (has_data() ? 0x40 : 0);
    }
    if (port == 1) {
        if (response.empty()) return 0;
        const uint8_t value = response.front();
        response.pop_front();
        return value;
    }
    if (port == 2) {
        if (!has_data()) return 0;
        return data[data_pos++];
    }
    if (port == 3) return 0xE0 | ((index & 1) ? flag : enable);
    return 0;
}

uint32_t Cdrom::read_data_word() {
    uint32_t word = 0;
    for (int i = 0; i < 4; ++i) {
        uint8_t b = has_data() ? data[data_pos++] : 0;
        word |= static_cast<uint32_t>(b) << (i * 8);
    }
    return word;
}

void Cdrom::write(uint32_t port, uint8_t value) {
    if (port == 0) index = value & 3;
    else if (port == 1 && index == 0) command(value);
    else if (port == 2 && index == 0) params.push_back(value);
    else if (port == 2 && index == 1) enable = value & 0x1F;
    else if (port == 3 && index == 0) {
        // Bit 7 (BFRD): 1 = move the sector into the data FIFO, 0 = empty the FIFO.
        if (!(value & 0x80)) { data.clear(); data_pos = 0; }
        else if (!has_data()) { data = sector; data_pos = 0; }
    }
    else if (port == 3 && index == 1) {
        flag &= ~(value & 0x1F);
        if (value & 0x40) params.clear();
    }
}

void Cdrom::command(uint8_t cmd) {
    auto reply = [&](uint8_t irq, std::vector<uint8_t> bytes, int32_t delay = 30000) {
        pending.push_back({delay, irq, std::move(bytes)});
    };
    const bool has_disc = !tracks.empty();
    stat = has_disc ? (playing ? 0x82 : reading ? 0x22 : 0x02) : 0x00;
    response.clear();

    switch (cmd) {
    case 0x01: // GetStat
        reply(3, {stat});
        break;
    case 0x02: // SetLoc (MM, SS, FF w BCD)
        if (params.size() >= 3) {
            uint32_t m = bcd_to_dec(params[0]);
            uint32_t s = bcd_to_dec(params[1]);
            uint32_t f = bcd_to_dec(params[2]);
            uint32_t frames = (m * 60 + s) * 75 + f;
            target_lba = (frames >= 150) ? (frames - 150) : 0;
        }
        reply(3, {stat});
        break;
    case 0x06: // ReadN
    case 0x1B: // ReadS
        if (!has_disc) { reply(5, {0x11, 0x80}); break; }
        reading = true;
        playing = false;
        current_lba = target_lba;
        stat = 0x22;
        read_timer = (mode & 0x80) ? 225792 : 451584; // 2x vs 1x speed
        reply(3, {stat});
        break;
    case 0x07: // MotorOn
        stat = 0x02;
        reply(3, {stat});
        reply(2, {stat}, 50000);
        break;
    case 0x08: // Stop
    case 0x09: // Pause
        reading = playing = false;
        stat = has_disc ? 0x02 : 0x00;
        reply(3, {stat});
        reply(2, {stat}, 50000);
        break;
    case 0x0A: // Init
        reading = playing = false;
        mode = 0;
        stat = has_disc ? 0x02 : 0x00;
        reply(3, {stat});
        reply(2, {stat}, 50000);
        break;
    case 0x03: { // Play: CD-DA, from a track number or the last SetLoc
        if (!has_disc) { reply(5, {0x11, 0x80}); break; }
        current_lba = target_lba;
        if (!params.empty() && params[0])
            for (const auto& t : tracks)
                if (t.number == bcd_to_dec(params[0])) current_lba = t.start_lba;
        reading = false;
        playing = true;
        stat = 0x82;
        read_timer = 451584;
        reply(3, {stat});
        break;
    }
    case 0x0B: case 0x0C: // Mute, Demute
        muted = cmd == 0x0B;
        reply(3, {stat});
        break;
    case 0x0D: // Setfilter: which XA file and channel to play
        if (params.size() >= 2) { filter_file = params[0]; filter_channel = params[1]; }
        reply(3, {stat});
        break;
    case 0x0E: // SetMode
        if (!params.empty()) mode = params[0];
        reply(3, {stat});
        break;
    case 0x10: // GetlocL: header + subheader of most recently read sector
        reply(3, {last_loc[0], last_loc[1], last_loc[2], last_loc[3],
                  last_loc[4], last_loc[5], last_loc[6], last_loc[7]});
        break;
    case 0x11: { // GetlocP: current track/index and relative/absolute MSF
        if (!has_disc) { reply(5, {0x11, 0x80}); break; }
        const Track* t = &tracks.front();
        for (const auto& candidate : tracks) {
            if (candidate.start_lba <= current_lba) t = &candidate;
            else break;
        }
        const uint32_t abs_frames = current_lba + 150;
        const uint32_t rel_frames = current_lba >= t->start_lba
            ? current_lba - t->start_lba : 0;
        auto msf = [](uint32_t frames) {
            return std::array<uint8_t, 3>{
                dec_to_bcd(static_cast<uint8_t>(frames / (60 * 75))),
                dec_to_bcd(static_cast<uint8_t>((frames / 75) % 60)),
                dec_to_bcd(static_cast<uint8_t>(frames % 75))};
        };
        const auto rel = msf(rel_frames);
        const auto abs = msf(abs_frames);
        reply(3, {static_cast<uint8_t>(0x01), dec_to_bcd(static_cast<uint8_t>(t->number)),
                  rel[0], rel[1], rel[2], abs[0], abs[1], abs[2]});
        break;
    }
    case 0x12: // SetSession (single-session discs)
        if (!has_disc || (!params.empty() && bcd_to_dec(params[0]) != 1))
            reply(5, {0x11, 0x40});
        else
            reply(3, {stat});
        break;
    case 0x13: // GetTN (pierwsza i ostatnia ścieżka w BCD)
        if (!has_disc) { reply(5, {0x11, 0x80}); break; }
        reply(3, {stat, dec_to_bcd(1), dec_to_bcd(static_cast<uint8_t>(tracks.size()))});
        break;
    case 0x14: { // GetTD (start ścieżki w MM, SS BCD)
        if (!has_disc) { reply(5, {0x11, 0x80}); break; }
        int trk = params.empty() ? 1 : bcd_to_dec(params[0]);
        uint32_t frames = 150;
        for (const auto& t : tracks) {
            if (t.number == trk) { frames = t.start_lba + 150; break; }
        }
        uint8_t m = static_cast<uint8_t>(frames / (60 * 75));
        uint8_t s = static_cast<uint8_t>((frames / 75) % 60);
        reply(3, {stat, dec_to_bcd(m), dec_to_bcd(s)});
        break;
    }
    case 0x15: // SeekL
        if (!has_disc) { reply(5, {0x11, 0x80}); break; }
        reading = playing = false;
        current_lba = target_lba;
        stat = 0x02;
        reply(3, {stat});
        reply(2, {stat}, 50000);
        break;
    case 0x19: // Test 20h: controller date/version
        if (!params.empty() && params[0] == 0x20) reply(3, {0x95, 0x05, 0x16, 0xC1});
        else reply(5, {0x11, 0x10});
        break;
    case 0x1A: // GetID
        reply(3, {stat});
        if (!has_disc) {
            reply(5, {0x08, 0x40, 0, 0, 0, 0, 0, 0}, 80000);
        } else {
            // Standardowy nagłówek licensed disc (SCEE = PAL; VoXide/homebrew działa na dowolnym)
            reply(2, {0x02, 0x00, 0x20, 0x00, 'S', 'C', 'E', 'E'}, 80000);
        }
        break;
    default:
        std::printf("CD-ROM unhandled command %02X\n", cmd);
        reply(5, {0x11, 0x80});
        break;
    }
    params.clear();
}

const Cdrom::Track* Cdrom::track_at(uint32_t lba) const {
    const Track* sel = &tracks[0];
    for (const auto& t : tracks) {
        if (lba >= t.start_lba) sel = &t;
        else break;
    }
    return sel;
}

bool Cdrom::read_raw(uint32_t lba, uint8_t* raw) {
    if (tracks.empty()) return false;
    const Track* sel = track_at(lba);

    if (active_path != sel->bin_path) {
        active_file.close();
        active_file.open(sel->bin_path, std::ios::binary);
        active_path = sel->bin_path;
    }
    if (!active_file.is_open()) return false;

    active_file.clear();                      // a read past the end must not stick
    uint64_t pos = sel->file_offset + static_cast<uint64_t>(lba - sel->start_lba) * 2352ULL;
    active_file.seekg(static_cast<std::streamoff>(pos), std::ios::beg);
    active_file.read(reinterpret_cast<char*>(raw), 2352);
    return active_file.gcount() == 2352;
}

bool Cdrom::read_sector_into_buffer(uint32_t lba) {
    uint8_t raw[2352]{};
    if (!read_raw(lba, raw)) return false;

    // Zachowaj nagłówek/subheader dla komendy GetlocL.
    std::copy(raw + 0x0C, raw + 0x14, last_loc.begin());

    // Bit 5 SetMode: 1 = 2340 bajtów od offsetu 0x0C, 0 = 2048 bajtów od offsetu 0x18.
    if (mode & 0x20) {
        sector.assign(raw + 0x0C, raw + 0x0C + 2340);
    } else {
        sector.assign(raw + 0x18, raw + 0x18 + 2048);
    }
    return true;
}

// One audio sector: 588 stereo samples, already at 44100 Hz.
bool Cdrom::play_sector() {
    uint8_t raw[2352];
    const Track* track = track_at(current_lba);
    const bool autopause = mode & 0x02;
    if (!read_raw(current_lba, raw)) {
        playing = false;
        stat = 0x02;
        flag = 4;                             // INT4: end of disc
        response = {stat};
        return flag & enable;
    }
    if (!muted && track->is_audio)
        for (int i = 0; i < 2352; i += 2)
            audio.push_back(int16_t(raw[i] | (raw[i + 1] << 8)));
    const uint32_t lba = current_lba++;
    if (autopause && track_at(current_lba) != track) {
        playing = false;
        stat = 0x02;
        flag = 4;
        response = {stat};
        return flag & enable;
    }
    if ((mode & 0x04) && lba % 10 == 0 && flag == 0) {   // position report
        const uint32_t at = lba + 150;
        flag = 1;
        response = {stat, dec_to_bcd(uint8_t(track->number)), 1, dec_to_bcd(uint8_t(at / 4500)),
                    dec_to_bcd(uint8_t(at / 75 % 60)), dec_to_bcd(uint8_t(at % 75)), 0, 0};
        return flag & enable;
    }
    return false;
}

// XA-ADPCM: 18 groups of 128 bytes, at 37800 or 18900 Hz.
void Cdrom::decode_xa(const uint8_t* raw) {
    static constexpr int f0[4] = {0, 60, 115, 98}, f1[4] = {0, 0, -52, -55};
    const uint8_t coding = raw[0x13];
    const bool stereo = coding & 1, eight = coding & 0x10;
    const int rate = (coding & 4) ? 18900 : 37800;
    const int units = eight ? 4 : 8;

    auto emit = [&](int16_t left, int16_t right) {   // linear resampling
        for (; resample < 44100; resample += rate) {
            const int t = int(resample);
            audio.push_back(int16_t(last_sample[0] + (left - last_sample[0]) * t / 44100));
            audio.push_back(int16_t(last_sample[1] + (right - last_sample[1]) * t / 44100));
        }
        resample -= 44100;
        last_sample[0] = left; last_sample[1] = right;
    };

    for (int g = 0; g < 18; ++g) {
        const uint8_t* group = raw + 0x18 + g * 128;
        int16_t out[8][28];
        for (int u = 0; u < units; ++u) {
            const uint8_t param = group[4 + u];
            int shift = param & 15;
            if (shift > 12) shift = 9;
            const int filter = (param >> 4) & 3, side = stereo ? (u & 1) : 0;
            for (int w = 0; w < 28; ++w) {
                const int bits = eight ? group[16 + w * 4 + u] << 8
                               : ((group[16 + w * 4 + u / 2] >> ((u & 1) * 4)) & 15) << 12;
                int v = (int16_t(bits) >> shift) +
                        (xa_old[side] * f0[filter] + xa_older[side] * f1[filter] + 32) / 64;
                v = std::clamp(v, -32768, 32767);
                xa_older[side] = xa_old[side];
                xa_old[side] = v;
                out[u][w] = int16_t(v);
            }
        }
        for (int u = 0; u < units; u += stereo ? 2 : 1)
            for (int w = 0; w < 28; ++w) emit(out[u][w], out[stereo ? u + 1 : u][w]);
    }
}

bool Cdrom::tick(uint32_t cycles) {
    bool irq_raised = false;

    // 1. Obsługa kolejek odpowiedzi (INT2 / INT3 / INT5)
    if (!pending.empty() && flag == 0) {
        Reply& next = pending.front();
        if ((next.delay -= static_cast<int32_t>(cycles)) <= 0) {
            flag = next.irq;
            response.assign(next.bytes.begin(), next.bytes.end());
            pending.pop_front();
            if (flag & enable) irq_raised = true;
        }
    }

    if (playing) {
        read_timer -= static_cast<int32_t>(cycles);
        if (read_timer <= 0) {
            read_timer += 451584;             // audio always plays at 1x
            irq_raised |= play_sector();
        }
    }

    // 2. Cykliczny odczyt sektorów podczas ReadN / ReadS (INT1)
    if (reading) {
        read_timer -= static_cast<int32_t>(cycles);
        if (read_timer <= 0) {
            read_timer += (mode & 0x80) ? 225792 : 451584;
            // XA audio sectors go to the speakers, not to the game.
            uint8_t raw[2352];
            const bool xa = (mode & 0x40) && read_raw(current_lba, raw) &&
                            raw[0x0F] == 2 && (raw[0x12] & 0x44) == 0x44;
            if (xa) {
                const bool wanted = !(mode & 0x08) ||
                                    (raw[0x10] == filter_file && raw[0x11] == filter_channel);
                if (wanted && !muted) decode_xa(raw);
                current_lba++;
            } else if (flag == 0 && read_sector_into_buffer(current_lba)) {
                current_lba++;
                flag = 1; // INT1: Data Ready
                response = {stat};
                if (flag & enable) irq_raised = true;
            }
        }
    }

    return irq_raised;
}