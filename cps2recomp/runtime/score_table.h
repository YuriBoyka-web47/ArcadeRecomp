// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
// The ranking a game makes anew at every power on (a CPS-2's EEPROM holds the board's settings alone, a CPS-1 has no
// memory that lasts at all): kept in the saves folder (scores.bin) and put back once the game has made its own. Made
// from spelunkomp's runtime/score_table.h. game.cfg says where it is, in the 68000's addresses (hex, each range up to
// its end, not with it; work RAM, or video memory for a game that keeps its variables there):
//
//   score_table = FROM-TO [FROM-TO ...] CRC      the ranges, and the CRC-32 of them all as the game makes them
//   score_high = ADDRESS FIRST                   the high score shown in play (a BCD long), and the table's that it is
//
// The table is put in at a frame's start when what is there is exactly the game's own (the CRC): so never over a score
// made, and again after a reset. It is done before every frame the board runs, shown or not (run-ahead), from what does
// not change while the board runs, so a frame run twice is the same twice. Never in an online match, a match replay or
// a movie: there the game has its own table, and nothing of it is kept (Port::ScoresOn).
#pragma once

#include "game.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>
#include <zlib.h>

namespace cps2recomp {

class ScoreTable {
public:
    // False: the declaration cannot be read
    bool Declare(const std::string &table, const std::string &high) {
        m_ranges.clear();
        m_size = 0;
        std::istringstream in(table);
        std::string one, crc;
        while (in >> one) {
            const size_t dash = one.find('-');
            if (dash == std::string::npos) {
                crc = one;
                continue;
            }
            const uint32_t from = Hex(one.substr(0, dash)), to = Hex(one.substr(dash + 1));
            if (to <= from || to - from > 0x1000 || !Reachable(from) || !Reachable(to - 1)) {
                m_ranges.clear();
                return false;
            }
            m_ranges.push_back({from, to});
            m_size += to - from;
        }
        if (m_ranges.empty() || crc.empty()) {
            m_ranges.clear();
            return table.empty();
        }
        m_default = Hex(crc);
        std::istringstream h(high);
        std::string at, first;
        if (h >> at >> first) {
            m_high = Hex(at);
            m_first = Hex(first);
        }
        return true;
    }
    bool Any() const {
        return !m_ranges.empty();
    }
    // The saves folder's file: "C2SCORE1", the game's own table's CRC, the table, and the CRC of all before it
    bool Read(const std::vector<uint8_t> &file) {
        if (file.size() != 8 + 4 + m_size + 4 || std::memcmp(file.data(), "C2SCORE1", 8) != 0 || Get32(&file[8]) != m_default ||
            Get32(&file[file.size() - 4]) != Crc(file.data(), file.size() - 4)) {
            return false;
        }
        m_kept.assign(file.begin() + 12, file.end() - 4);
        return true;
    }
    std::vector<uint8_t> File() const {
        const char *mark = "C2SCORE1";
        std::vector<uint8_t> out(mark, mark + 8);
        Put32(out, m_default);
        out.insert(out.end(), m_kept.begin(), m_kept.end());
        Put32(out, Crc(out.data(), out.size()));
        return out;
    }
    // Before a frame: the kept table put in where the game has just made its own
    void BeforeFrame() {
        const std::vector<uint8_t> now = Table();
        if (IsDefault(now)) {
            m_made = true;
            m_spoiled = false;
            Put();
            m_fair = Table();
        } else if (Blank(now)) {
            m_made = false; // (the work RAM cleared: a reset, the game's table still to be made)
        }
    }
    // After a frame the player saw (not run-ahead's): `fair` false where a score may not be kept (a cheat on, a mode of
    // the port's). A table that changes in such a frame is not the board's own game's, nor is any made on top of it, so
    // nothing is kept until the board starts again (or the kept table is put back)
    void AfterFrame(bool fair) {
        if (!m_made || m_spoiled) {
            return;
        }
        std::vector<uint8_t> now = Table();
        if (fair) {
            m_fair = std::move(now);
        } else if (!m_fair.empty() && now != m_fair) {
            m_spoiled = true;
        }
    }
    // What the game holds now taken as what is kept; true where it is new (the file is to be written). In play the
    // table must look the same twice in a row (`settled` false: a look in passing, a table being written is not kept
    // half written); at the end it is taken as it is.
    bool Look(bool settled) {
        if (!m_made || m_spoiled) {
            return false;
        }
        std::vector<uint8_t> now = Table();
        if (now == m_kept || Blank(now) || IsDefault(now)) {
            m_seen = now;
            return false;
        }
        if (!settled && now != m_seen) {
            m_seen = std::move(now);
            return false;
        }
        m_kept = std::move(now);
        m_seen = m_kept;
        return true;
    }
    // After a save state, a rewind, or an online match or replay: the player's table is the one kept, not the one the
    // board was given (a board still starting up has none yet, and is left alone)
    void PutOver() {
        m_spoiled = false;
        if (Blank(Table())) {
            m_made = false;
            return;
        }
        m_made = true;
        Put();
        m_seen = m_fair = Table();
    }

private:
    struct Range {
        uint32_t from, to;
    };
    std::vector<Range> m_ranges;
    size_t m_size = 0;
    uint32_t m_default = 0, m_high = 0, m_first = 0;
    std::vector<uint8_t> m_kept; // (none: no score made yet)
    std::vector<uint8_t> m_seen; // (what the last look found)
    std::vector<uint8_t> m_fair; // (the table as the last fair frame left it)
    bool m_made = false;         // (the game has made its table since the board started)
    bool m_spoiled = false;      // (a score made with a cheat on or in a mode is in the table)

    static bool Reachable(uint32_t address) {
        return address >= 0xFF0000 || (address >= kVideoRamLow && address < kVideoRamHigh);
    }
    static uint32_t Hex(const std::string &s) {
        return static_cast<uint32_t>(strtoul(s.c_str(), nullptr, 16));
    }
    static uint32_t Crc(const uint8_t *p, size_t size) {
        return static_cast<uint32_t>(crc32(0, p, static_cast<uInt>(size)));
    }
    static uint32_t Get32(const uint8_t *p) { // (big-endian, as the 68000's)
        return static_cast<uint32_t>(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3];
    }
    static void Put32(std::vector<uint8_t> &out, uint32_t v) {
        for (int i = 3; i >= 0; i--) {
            out.push_back(static_cast<uint8_t>(v >> (8 * i)));
        }
    }
    // (all nothing: the work RAM as a reset leaves it, before the game has made its table)
    static bool Blank(const std::vector<uint8_t> &table) {
        for (uint8_t b : table) {
            if (b) {
                return false;
            }
        }
        return true;
    }
    bool IsDefault(const std::vector<uint8_t> &table) const {
        return Crc(table.data(), table.size()) == m_default;
    }
    std::vector<uint8_t> Table() const {
        std::vector<uint8_t> out;
        out.reserve(m_size);
        for (const Range &r : m_ranges) {
            for (uint32_t a = r.from; a < r.to; a++) {
                out.push_back(Ram8(a));
            }
        }
        return out;
    }
    void Put() const {
        if (m_kept.empty()) {
            return;
        }
        size_t at = 0;
        for (const Range &r : m_ranges) {
            for (uint32_t a = r.from; a < r.to; a++) {
                SetRam8(a, m_kept[at++]);
            }
        }
        // (the high score shown, where the table's is higher)
        if (m_high && Ram32(m_first) > Ram32(m_high)) {
            SetRam32(m_high, Ram32(m_first));
        }
    }
};

} // namespace cps2recomp
