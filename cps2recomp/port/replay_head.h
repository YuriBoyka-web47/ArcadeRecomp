// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// A match replay's file (.c2r, match_replay.h) as far as its state: what it is of, when, how long, whom against. The
// game lists its own from it, and the launcher's Tools tab every game's. Header only, C++17 (the launcher's).
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace port {

constexpr char kReplayMagic[4] = {'C', '2', 'R', 'P'};
constexpr uint32_t kReplayFormat = 2; // (2: an online set's score; 1's are still listed)
constexpr const char *kReplayExtension = ".c2r";
constexpr size_t kReplayHeadMost = 65536; // (a head is never longer)

struct ReplayHead {
    std::string game, version, label;
    uint32_t stateVersion = 0;
    int64_t when = 0;
    uint32_t frames = 0, fought = 0;
    bool online = false;
    std::vector<std::pair<std::string, int>> features;
    std::set<uint32_t> rounds; // the frames rounds began at
    // Online, a fighting game's set (port/first_to.h) as the replay saw it: its first-to (0: Casual), the players'
    // names, the score as the replay began, and the matches won in it (the frame the set counted each, and whose)
    struct Set {
        bool known = false;
        int target = 0;
        std::string names[2];
        int from[2] = {0, 0};
        std::vector<std::pair<uint32_t, int>> wins;
        int Score(int side, uint32_t at) const { // (as it stood after `at` frames)
            int score = from[side];
            for (const auto &[frame, won] : wins) {
                score += frame <= at && won == side;
            }
            return score;
        }
        int Final(int side) const {
            return Score(side, UINT32_MAX);
        }
        std::string Format() const { // "FT5", or "Casual"
            return target ? "FT" + std::to_string(target) : "Casual";
        }
    } set;
};

struct ReplayIn {
    const std::vector<uint8_t> &bytes;
    size_t at = 0;
    bool ok = true;
    explicit ReplayIn(const std::vector<uint8_t> &from) : bytes(from) {
    }
    bool Raw(void *p, size_t size) {
        if (!ok || size > bytes.size() - at) {
            ok = false;
            return false;
        }
        if (size) {
            memcpy(p, bytes.data() + at, size);
        }
        at += size;
        return true;
    }
    uint32_t U32() {
        uint8_t b[4] = {};
        Raw(b, 4);
        return b[0] | (b[1] << 8) | (b[2] << 16) | (static_cast<uint32_t>(b[3]) << 24);
    }
    uint16_t U16() {
        uint8_t b[2] = {};
        Raw(b, 2);
        return static_cast<uint16_t>(b[0] | (b[1] << 8));
    }
    std::string Text() {
        const uint32_t size = U32();
        if (!ok || size > bytes.size() - at) {
            ok = false;
            return {};
        }
        std::string text(reinterpret_cast<const char *>(bytes.data() + at), size);
        at += size;
        return text;
    }
};

// (false, and why: not a replay, or cut short)
inline bool ReadReplayHead(ReplayIn &in, ReplayHead &head, std::string &error) {
    char magic[4] = {};
    in.Raw(magic, 4);
    const uint32_t format = in.ok && memcmp(magic, kReplayMagic, 4) == 0 ? in.U32() : 0;
    if (!in.ok || format < 1 || format > kReplayFormat) {
        error = "Not a replay this version reads.";
        return false;
    }
    head = {};
    head.game = in.Text();
    head.version = in.Text();
    head.stateVersion = in.U32();
    const uint64_t low = in.U32(), high = in.U32();
    head.when = static_cast<int64_t>(low | (high << 32));
    head.frames = in.U32();
    head.fought = in.U32();
    head.online = in.U32() != 0;
    head.label = in.Text();
    const uint32_t rounds = in.U32();
    for (uint32_t n = 0; n < rounds && in.ok && n < 1000; n++) {
        head.rounds.insert(in.U32());
    }
    const uint32_t features = in.U32();
    for (uint32_t n = 0; n < features && in.ok; n++) {
        std::string name = in.Text();
        head.features.push_back({std::move(name), static_cast<int>(in.U32())});
    }
    if (format >= 2 && in.U32() != 0) {
        ReplayHead::Set &set = head.set;
        set.known = true;
        set.target = static_cast<int>(in.U32());
        set.names[0] = in.Text();
        set.names[1] = in.Text();
        set.from[0] = static_cast<int>(in.U32());
        set.from[1] = static_cast<int>(in.U32());
        const uint32_t wins = in.U32();
        for (uint32_t n = 0; n < wins && in.ok && n < 1000; n++) {
            const uint32_t frame = in.U32();
            set.wins.push_back({frame, static_cast<int>(in.U32())});
        }
    }
    if (!in.ok) {
        error = "The replay's file is cut short.";
    }
    return in.ok;
}

inline std::string ReplayLength(uint32_t frames) { // "1:35"
    const uint32_t seconds = frames / 60;
    char text[24];
    snprintf(text, sizeof(text), "%u:%02u", seconds / 60, seconds % 60);
    return text;
}

// "Dec 03 21:40  1:35  Online vs Ann  FT5 5-3  14 rounds"
inline std::string ReplayTitle(const ReplayHead &head) {
    char stamp[32] = "";
    const std::time_t when = static_cast<std::time_t>(head.when);
    if (const std::tm *local = std::localtime(&when)) {
        std::strftime(stamp, sizeof(stamp), "%b %d %H:%M", local);
    }
    const size_t rounds = head.rounds.size();
    const std::string score = head.set.known ? "  " + head.set.Format() + " " + std::to_string(head.set.Final(0)) + "-" +
                                                    std::to_string(head.set.Final(1))
                                              : "";
    return std::string(stamp) + "  " + ReplayLength(head.frames) + (head.label.empty() ? "" : "  " + head.label) + score +
           (rounds ? "  " + std::to_string(rounds) + (rounds == 1 ? " round" : " rounds") : "");
}

} // namespace port
