// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Early frame's reading of the controls (port/early_frame.h), with presses at the times fingers make them: the window's wait
// (frontend_sdl.cpp) played on a made-up clock, at every place of the presses in the board's frame, against the board's own
// read once a frame. Common moves' inputs, and made-up ones. The rules it had before are kept here, and must fail:
//   first    each frame has what was held as it started (a lariat's buttons apart)
//   buttons  ... and the buttons that come after it, not the directions (a fireball's punch without its forward)
//   now      port/early_frame.h's
// No game data: `make check-early-frame`. With --sequences it reads lines of "MODEL PHASE MS:HELD ..." (HELD in hex, PHASE ms of
// the first press after the board's read) and says each frame's controls where they change, "FRAME:HELD ...", for
// tools/check_early_moves.py, which plays them in a game.
#include "../machine/machine.h"
#include "../port/early_frame.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace cps2recomp;
static_assert(port::kEarlyButtons == (kPunch1 | kPunch2 | kPunch3 | kKick1 | kKick2 | kKick3));
static_assert(port::kEarlyDirections == (kRight | kLeft | kDown | kUp));
static_assert(Machine::kMaxPlayers <= 4);

namespace {

struct Press {
    double ms;
    uint16_t held; // (from then on)
};
using Frames = std::vector<uint16_t>; // (each frame's controls, as it was last run)

constexpr double kFrame = 1000 / 59.637405, kLook = 0.5, kWork = 2.5; // (ms: a frame, the wait's looks, running and showing one)

uint16_t HeldAt(const std::vector<Press> &presses, double ms) {
    uint16_t held = 0;
    for (const Press &p : presses) {
        if (p.ms <= ms) held = p.held;
    }
    return held;
}

Frames BoardReads(const std::vector<Press> &presses, int frames) {
    Frames out;
    for (int n = 0; n < frames; n++) {
        out.push_back(HeldAt(presses, n * kFrame));
    }
    return out;
}

constexpr uint16_t NothingAdded(uint16_t, uint16_t read, uint16_t) { return read; }
constexpr uint16_t ButtonsAdded(uint16_t before, uint16_t read, uint16_t held) {
    const uint16_t had = (before ^ read) & port::kEarlyButtons, since = (read ^ held) & port::kEarlyButtons;
    return had && since && !(had & since) ? static_cast<uint16_t>(read ^ since) : read;
}

// The window's loop: a frame run, then the wait for the next, looked through
template <uint16_t (*Rule)(uint16_t, uint16_t, uint16_t)>
Frames Early(const std::vector<Press> &presses, int frames) {
    Frames out{HeldAt(presses, 0)};
    uint16_t before = 0;
    double at = kWork;
    bool pending = false;
    for (int next = 1; next < frames;) {
        const double start = next * kFrame, earliest = start - kFrame;
        bool early = false, again = false;
        for (; at < start; at = std::min(at + kLook, start)) { // (the last look's wait is cut to the frame's time, as the window's is)
            const uint16_t held = HeldAt(presses, at);
            const bool due = at >= earliest;
            const port::EarlyStep step = port::EarlyLook<Rule>(before, out.back(), held, pending, due, true);
            pending = pending && !due;
            if (step == port::EarlyStep::Again) {
                again = true;
                out.back() = Rule(before, out.back(), held);
                break;
            }
            if (step == port::EarlyStep::Start) {
                early = true;
                break;
            }
        }
        if (!again) {
            at = early ? at : std::max(at, start);
            before = out.back();
            out.push_back(HeldAt(presses, at));
            pending = early;
            next++;
        }
        at += kWork;
    }
    return out;
}

Frames Play(const std::string &model, const std::vector<Press> &presses, int frames) {
    return model == "board" ? BoardReads(presses, frames) : model == "first" ? Early<NothingAdded>(presses, frames)
         : model == "buttons" ? Early<ButtonsAdded>(presses, frames) : Early<port::EarlyAmended>(presses, frames);
}

// The first frame, if any, that breaks what is promised: every frame has the buttons held at the board's read, and one where
// a button changes the directions too. What is held a little after the read is as good: the look that settles a frame comes
// after it, by as much as running a frame takes
int Wrong(const Frames &early, const std::vector<Press> &presses) {
    for (size_t n = 1; n < early.size(); n++) {
        const bool change = (early[n] ^ early[n - 1]) & port::kEarlyButtons;
        const uint16_t mask = port::kEarlyButtons | (change ? port::kEarlyDirections : 0);
        const double read = static_cast<double>(n) * kFrame;
        bool same = !((early[n] ^ HeldAt(presses, read)) & mask);
        for (const Press &p : presses) {
            same = same || (p.ms > read && p.ms <= read + kWork + kLook && !((early[n] ^ p.held) & mask));
        }
        if (!same) return static_cast<int>(n);
    }
    return -1;
}

int failed = 0;
void Check(bool ok, const std::string &what) {
    printf("%s: %s\n", ok ? "ok" : "FAIL", what.c_str());
    failed += !ok;
}

int Sequences() {
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string model, one;
        double phase = 0;
        in >> model >> phase;
        std::vector<Press> presses;
        while (in >> one) {
            const size_t colon = one.find(':');
            presses.push_back({std::stod(one) + 3 * kFrame + phase, static_cast<uint16_t>(std::stoul(one.substr(colon + 1), nullptr, 16))});
        }
        const Frames frames = Play(model, presses, static_cast<int>(presses.back().ms / kFrame) + 4);
        uint16_t last = 0;
        for (size_t n = 0; n < frames.size(); n++) {
            if (frames[n] != last) printf("%zu:%x ", n, frames[n]);
            last = frames[n];
        }
        printf("\n");
    }
    return 0;
}

} // namespace

int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "--sequences")) {
        return Sequences();
    }
    const uint16_t r = kRight, d = kDown, lp = kPunch1, mp = kPunch2, hp = kPunch3, lk = kKick1, mk = kKick2;
    struct Move {
        const char *name;
        std::vector<Press> presses;
        bool firstFails, buttonsFails; // (whether the rules before broke it)
    };
    const uint16_t dr = d | r;
    const std::vector<Move> moves = {
        {"one punch", {{0, lp}, {60, 0}}, false, false},
        {"three punches 3 ms apart (a lariat)", {{0, lp}, {3, uint16_t(lp | mp)}, {6, uint16_t(lp | mp | hp)}, {60, 0}}, true, false},
        {"a fireball, the punch 4 ms before the forward", {{0, d}, {50, dr}, {100, uint16_t(dr | hp)}, {104, uint16_t(r | hp)}, {160, 0}}, true, true},
        {"a fireball, the punch 4 ms after the forward", {{0, d}, {50, dr}, {100, r}, {104, uint16_t(r | hp)}, {160, 0}}, true, true},
        {"a dragon punch, the punch 4 ms before the last corner", {{0, r}, {50, d}, {100, uint16_t(d | hp)}, {104, uint16_t(dr | hp)}, {160, 0}}, true, true},
        {"a throw, the punch 4 ms before the forward", {{0, hp}, {4, uint16_t(r | hp)}, {60, 0}}, true, true},
        {"a low kick, down and the kick 4 ms apart", {{0, d}, {4, uint16_t(d | mk)}, {60, d}, {80, 0}}, true, true},
        {"a punch and a kick 5 ms apart", {{0, lp}, {5, uint16_t(lp | lk)}, {60, 0}}, true, false},
        {"a link: two low punches", {{0, d}, {50, uint16_t(d | lp)}, {90, d}, {250, uint16_t(d | lp)}, {290, d}, {320, 0}}, false, false},
    };
    for (const Move &m : moves) {
        int wrong[3] = {}, places = 0;
        for (double phase = 0; phase < kFrame; phase += 0.25, places++) {
            std::vector<Press> presses = m.presses;
            for (Press &p : presses) p.ms += 3 * kFrame + phase;
            const int frames = static_cast<int>(presses.back().ms / kFrame) + 4;
            const char *const models[] = {"first", "buttons", "now"};
            for (int i = 0; i < 3; i++) wrong[i] += Wrong(Play(models[i], presses, frames), presses) >= 0;
        }
        char text[200];
        snprintf(text, sizeof(text), "%s: apart from the board at %d of %d places in the frame (first %d, buttons %d)", m.name, wrong[2], places, wrong[0], wrong[1]);
        Check(wrong[2] == 0 && (wrong[0] > 0) == m.firstFails && (wrong[1] > 0) == m.buttonsFails, text);
    }
    // Made-up play: every button and direction held for 20 ms or more (two of the board's reads or one), any number at once
    std::mt19937 random(7);
    int wrong = 0, wrongButtons = 0;
    const int runs = 20000;
    for (int run = 0; run < runs; run++) {
        double next[10];
        for (double &n : next) n = 60 + random() % 3000 / 10.0;
        std::vector<Press> presses;
        uint16_t held = 0;
        for (int i = 0; i < 24; i++) {
            const int bit = static_cast<int>(std::min_element(next, next + 10) - next);
            held ^= static_cast<uint16_t>(1 << bit);
            presses.push_back({next[bit], held});
            next[bit] += 20 + random() % 2000 / 10.0;
        }
        const int frames = static_cast<int>(presses.back().ms / kFrame) + 3;
        wrong += Wrong(Play("now", presses, frames), presses) >= 0;
        wrongButtons += Wrong(Play("buttons", presses, frames), presses) >= 0;
    }
    Check(wrong == 0 && wrongButtons > 0, "made-up play: " + std::to_string(wrong) + " of " + std::to_string(runs) + " runs apart from the board (buttons " + std::to_string(wrongButtons) + ")");
    // The rule itself, where it adds nothing
    Check(port::EarlyAmended(0, d, r) == d, "a direction after a direction has its own frame");
    Check(port::EarlyAmended(0, lp, 0) == lp, "a button let go again is a tap");
    Check(port::EarlyAmended(0, lp, lp | kStart | kCoin) == lp, "Start and Coin are not added");
    return failed ? 1 : 0;
}
