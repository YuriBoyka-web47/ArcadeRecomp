// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged (Super Turbo's is games/ssf2t/src/early_picture.cpp, Vampire Savior's games/vampire_savior/src; how it is
// measured: docs/LATENCY.md).
//
// The game holds its picture back a frame. Its sprite pass (002EB8) fills the object bank the video is not showing,
// flips the bank it keeps (FF82B4) and notes it (FF82B6), but the bank is handed to the video (8040E0) by the next
// vertical blank's interrupt (001CD4, 001D08), after the board has taken the list for the next picture; and that
// interrupt's frame service (001D2E) writes the scroll registers from values it worked out from the cameras the
// vertical blank before (FF8054-FF8060, by 00201E).
//
// On: at the vertical blank, while a flip is noted, the board (and the native video) take the list from the bank the
// game has just finished (Machine::objectBankShown); and the frame service takes the scroll values from the cameras as
// they are. Nothing is charged of the 68000's time and no block of translated code starts anywhere new (a watch:
// game.cfg's watches), so the game's logic, timing and slowdown are the board's; what differs in its memory is the kept
// scroll values (and the copies the game makes of them).
//
// What the game puts straight into the board's video memory or palette between vertical blanks is shown when the board
// shows it, so for a frame it can be a frame apart from the sprites and the scrolling, which are the board's next
// picture.
#include "hsf2.h"

#include "../../../machine/machine.h"

namespace cps2recomp {

namespace {
    // Work RAM (A5 = FF8000)
    constexpr uint32_t kBank = 0xFF82B4;        // the object bank the interrupt hands over (bit 0)
    constexpr uint32_t kFlipNoted = 0xFF82B6;   // set by the sprite pass's flip, cleared by the interrupt's handing over
    constexpr uint32_t kCameras = 0xFF8032;     // the three layers' cameras, x then y (8032 to 803C), and the row scroll's y (803E)
    constexpr uint32_t kScrollsKept = 0xFF8054; // the scroll registers' values, x then y (8054 to 805E), and the row scroll's (8060)

    // The frame service's start (the interrupt's bsr)
    constexpr uint32_t kFrameService = 0x001D2E;

    bool On() {
        return FeatureOn("one_frame_less");
    }

    // The vertical blank's list: the bank the game has just finished, while it has yet to hand it over
    int BankShown(Machine &m) {
        if (!On() || !m.Read8(kFlipNoted)) {
            return -1;
        }
        return m.Read16(kBank) & 1;
    }

    // The frame service's start: the values it writes to the scroll registers, from the cameras as they are (its own sums)
    bool FrameService(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        const auto camera = [&m](uint32_t n) { return m.Read16(kCameras + n * 2); };
        const auto set = [&m](uint32_t n, uint32_t value) { m.Write16(kScrollsKept + n * 2, static_cast<uint16_t>(value)); };
        set(0, camera(0) - 0x40u);   // scroll 1 x
        set(1, 0x100u - camera(1));  // scroll 1 y
        set(2, camera(2) - 0x40u);   // scroll 2 x
        set(3, 0x300u - camera(3));  // scroll 2 y
        set(4, camera(4) - 0x40u);   // scroll 3 x
        set(5, 0x700u - camera(5));  // scroll 3 y
        set(6, 0x300u - camera(6));  // the row scroll's
        return false;
    }
} // namespace

void RegisterEarlyPicture() {
    Machine::objectBankShown = BankShown;
    AddWatch(kFrameService, "EarlyFrameService", FrameService);
    // (each player's own, online and in match replays: what it changes of the game's memory, the values kept for the
    // video's registers, and the registers, are left out of the state two machines compare: Game::pictureOnlyRam)
    TheGame().pictureOnlyRegisters = true;
    TheGame().pictureOnlyRam.push_back({kScrollsKept, kScrollsKept + 0x19});
    TheGame().features.push_back({"one_frame_less", kInputLatencyPage, "One frame less (experimental)",
                                  "The game holds each frame's picture back a frame before the board shows it. On, "
                                  "it is shown at once: a frame (16.8 ms) less input lag, and the game plays "
                                  "exactly the same. What the game draws straight into the board's video memory or "
                                  "palette (some stage animations, a floor, a glow) is shown when the board shows "
                                  "it, so it can be a frame apart from the rest. Online, each player's own.",
                                  kFeatureOwn});
}

} // namespace cps2recomp
