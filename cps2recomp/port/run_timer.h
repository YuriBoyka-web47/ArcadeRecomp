// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The speedrun timer (the Display page's speedrun_timer): a stopwatch drawn over the picture, which the player
// starts, stops and sets back to nothing. It keeps two clocks at once, and the Display page chooses the one shown:
//
//   Real time   the clock on the wall, as someone watching would time a run: it goes on while the game is stopped,
//               slowed or in the menu
//   Game time   the frames the game has run, each a frame of the board's screen: the same for the same play on any
//               machine, and what a video the port records of the run lasts
//
// It only watches. Nothing of it is in the machine or the save state, so the game runs the same with it on, and a
// state loaded, a rewind or the practice point leave it counting (a frame run twice is two frames of the run).
#pragma once

#include <cstdint>
#include <cstdio>
#include <string>

namespace port {

class RunTimer {
public:
    enum class Clock { Real, Game };

    bool Running() const { return running; }
    // Nothing counted and not counting: as it starts, and after Reset
    bool Clear() const { return !running && !realNs && !frames; }

    // Started, or stopped with its time kept (started again, it goes on from there). `ns`: the clock on the wall now
    void StartStop(uint64_t ns) {
        if (running) {
            realNs += ns - since;
        }
        since = ns;
        running = !running;
    }
    void Reset() { *this = RunTimer(); }
    // A frame of the game ran
    void Frame() {
        if (running) {
            frames++;
        }
    }

    // The time so far in hundredths of a second, cut short and not rounded, as a stopwatch shows it
    uint64_t Hundredths(Clock clock, uint64_t ns, double framesPerSecond) const {
        if (clock == Clock::Game) {
            return static_cast<uint64_t>(static_cast<double>(frames) * 100.0 / framesPerSecond);
        }
        return (realNs + (running ? ns - since : 0)) / 10000000;
    }

    // "0:00.00", "12:34.56", and with the hours once there is one: "1:02:03.45"
    static std::string Text(uint64_t hundredths) {
        const unsigned long long seconds = hundredths / 100, minutes = seconds / 60, hours = minutes / 60;
        char text[40];
        if (hours) {
            snprintf(text, sizeof(text), "%llu:%02llu:%02llu.%02llu", hours, minutes % 60, seconds % 60,
                     static_cast<unsigned long long>(hundredths % 100));
        } else {
            snprintf(text, sizeof(text), "%llu:%02llu.%02llu", minutes, seconds % 60, static_cast<unsigned long long>(hundredths % 100));
        }
        return text;
    }

private:
    bool running = false;
    uint64_t since = 0;  // (the wall's clock when it was started last)
    uint64_t realNs = 0; // (counted before that)
    uint64_t frames = 0;
};

} // namespace port
