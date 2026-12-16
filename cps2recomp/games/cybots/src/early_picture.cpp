// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged (Vampire Savior's is games/vampire_savior/src/early_picture.cpp, which this game's is made like; how it is
// measured: docs/LATENCY.md).
//
// The game holds its picture back a frame. Its sprite passes (the flip at 0013F2, called from 009772, 01128E, 092490
// and others) fill the object bank the video is not showing, flip the bank it keeps (FF8094) and note it (FF8098), but
// the bank is handed to the video (8040E0) by the next vertical blank's interrupt (000D8C), after the board has taken
// the list for the next picture. The scroll registers go the same way: the routine at 0010B6 writes them from values
// it worked out from the cameras the frame before (FF804C-FF8056), and works out the next ones. (The layers' and the
// palette's bases and the row scroll are written from the values the game has set, with no frame kept back.)
//
// On: at the vertical blank, while a flip is noted, the board (and the native video) take the list from the bank the
// game has just finished (Machine::objectBankShown); and the scroll registers get the values as they are now. Nothing
// is charged of the 68000's time and no block of translated code starts anywhere new (a watch: game.cfg's), so the
// game's logic, timing and slowdown are the board's; what differs in its memory is the values kept for the next
// frame.
#include "cybots.h"

#include "../../../machine/machine.h"

namespace cps2recomp {

namespace {
    // Work RAM (A5 = FF8000)
    constexpr uint32_t kBank = 0xFF8094;      // the object bank the interrupt hands over (a word, bit 0)
    constexpr uint32_t kFlipNoted = 0xFF8098; // set by the sprite pass's flip, cleared by the interrupt
    constexpr uint32_t kCameras = 0xFF802A;   // the three layers' cameras, x then y (802A to 8034)
    constexpr uint32_t kScrollsKept = 0xFF804C; // the scroll registers' values, x then y (804C to 8056)

    // The call of the scroll registers' routine (000FD6, before 0010B6 writes the kept values)
    constexpr uint32_t kScrollService = 0x000FD6;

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

    // The scroll registers' writes: the values it will write, from the cameras as they are (its own sums)
    bool ScrollService(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        const auto camera = [&m](uint32_t n) { return m.Read16(kCameras + n * 2); };
        const auto set = [&m](uint32_t at, uint32_t value) { m.Write16(at, static_cast<uint16_t>(value)); };
        set(kScrollsKept + 0, camera(0) - 0x40u);   // scroll 1 x
        set(kScrollsKept + 2, 0x100u - camera(1));  // scroll 1 y
        set(kScrollsKept + 4, camera(2) - 0x40u);   // scroll 2 x
        set(kScrollsKept + 6, 0x300u - camera(3));  // scroll 2 y
        set(kScrollsKept + 8, camera(4) - 0x40u);   // scroll 3 x
        set(kScrollsKept + 10, 0x700u - camera(5)); // scroll 3 y
        return false;
    }
} // namespace

void RegisterEarlyPicture() {
    Machine::objectBankShown = BankShown;
    AddWatch(kScrollService, "EarlyScroll", ScrollService);
    // (each player's own, online and in match replays: what it changes of the game's memory, the values kept for the
    // video's registers, and the registers, are left out of the state two machines compare: Game::pictureOnlyRam)
    TheGame().pictureOnlyRegisters = true;
    TheGame().pictureOnlyRam.push_back({kScrollsKept, kScrollsKept + 0x0B});
    TheGame().pictureOnlyRam.push_back({kScrollsKept + 0x0E, kScrollsKept + 0x19});
    TheGame().features.push_back({"one_frame_less", kInputLatencyPage, "One frame less (experimental)",
                                  "The game holds each frame's picture back a frame before the board shows it. On, "
                                  "it is shown at once: a frame (16.8 ms) less input lag, and the game plays "
                                  "exactly the same. What the game draws straight into the board's video memory or "
                                  "palette (some stage animations, a floor, a glow) is shown when the board shows "
                                  "it, so it can be a frame apart from the rest. Online, each player's own.",
                                  kFeatureOwn});
}

} // namespace cps2recomp
