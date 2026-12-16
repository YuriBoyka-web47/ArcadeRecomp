// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
// The speedrun timer (port/run_timer.h): its two clocks, stopping and going on, and how the time is written.
#include "../port/run_timer.h"

#include <cstdio>
#include <cstdlib>

using port::RunTimer;

namespace {
int failures = 0;
void Expect(bool ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "run timer: %s\n", what);
        failures++;
    }
}
void Written(uint64_t hundredths, const char *want) {
    const std::string got = RunTimer::Text(hundredths);
    if (got != want) {
        fprintf(stderr, "run timer: %llu hundredths written %s, wanted %s\n", static_cast<unsigned long long>(hundredths), got.c_str(), want);
        failures++;
    }
}
} // namespace

int main() {
    using Clock = RunTimer::Clock;
    constexpr uint64_t kSecond = 1000000000;
    constexpr double kBoard = 8000000.0 / 512 / 262; // (Machine::kFramesPerSecond)

    Written(0, "0:00.00");
    Written(99, "0:00.99");
    Written(100, "0:01.00");
    Written(5999, "0:59.99");
    Written(6000, "1:00.00");
    Written(75456, "12:34.56");
    Written(359999, "59:59.99");
    Written(360000, "1:00:00.00");
    Written(372345, "1:02:03.45");

    RunTimer timer;
    Expect(timer.Clear() && !timer.Running(), "it starts clear and stopped");
    timer.Frame();
    Expect(timer.Clear() && timer.Hundredths(Clock::Game, 0, 60) == 0, "stopped, a frame is not counted");
    Expect(timer.Hundredths(Clock::Real, 50 * kSecond, 60) == 0, "stopped, the wall's clock is not counted");

    // (started when the wall's clock is at 10 s)
    timer.StartStop(10 * kSecond);
    Expect(timer.Running() && !timer.Clear(), "started");
    for (int n = 0; n < 90; n++) {
        timer.Frame();
    }
    Expect(timer.Hundredths(Clock::Game, 0, 60) == 150, "90 frames at 60 a second are 1.50 s of game time");
    Expect(timer.Hundredths(Clock::Real, 12 * kSecond + 345678901, 60) == 234, "real time is cut short, not rounded: 2.34 s");

    // (stopped at 13 s: both clocks keep what they have, whatever the wall's clock says after)
    timer.StartStop(13 * kSecond);
    timer.Frame();
    Expect(!timer.Running() && !timer.Clear(), "stopped with its time kept");
    Expect(timer.Hundredths(Clock::Real, 99 * kSecond, 60) == 300, "stopped at 3.00 s of real time");
    Expect(timer.Hundredths(Clock::Game, 0, 60) == 150, "stopped at 1.50 s of game time");

    // (started again at 100 s: it goes on from there)
    timer.StartStop(100 * kSecond);
    timer.Frame();
    Expect(timer.Hundredths(Clock::Real, 101 * kSecond, 60) == 400, "started again, real time goes on from 3.00 s");
    Expect(timer.Hundredths(Clock::Game, 0, 60) == 151, "started again, game time goes on from 90 frames");

    timer.Reset();
    Expect(timer.Clear() && timer.Hundredths(Clock::Real, 200 * kSecond, 60) == 0 && timer.Hundredths(Clock::Game, 0, 60) == 0,
           "reset: clear and stopped");

    // (the board's screen: 59.637 frames a second, so an hour of game time is 214,695 frames and not 216,000)
    timer.StartStop(0);
    for (int n = 0; n < 214695; n++) {
        timer.Frame();
    }
    Expect(RunTimer::Text(timer.Hundredths(Clock::Game, 0, kBoard)) == "1:00:00.00", "an hour of the board's frames");

    if (failures) {
        return 1;
    }
    printf("ok: the speedrun timer's clocks and its text\n");
    return 0;
}
