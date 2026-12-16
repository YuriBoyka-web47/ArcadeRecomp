// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged (Super Turbo's is games/ssf2t/src/early_picture.cpp; how it is measured: docs/LATENCY.md).
//
// The game holds its picture back a frame. Its sprite pass (019B02) fills the object bank the video is not showing
// and flips the word it keeps (FF7866: 0 or FFFF), but the bank is handed to the video (8040E0) by the next vertical
// blank's interrupt (00053E), after the board has taken the list for the next picture. The interrupt keeps the rest a
// vertical blank behind to match: its frame work (000800) writes the layers' bases, the palette base and the scroll
// registers from values kept at the vertical blank before, and then works out the next ones from the cameras and the
// bases the game has set (the rest of the routine, one of two ways by the game's mode). This game's layers' palette
// base is a constant.
//
// On: at the vertical blank the board (and the native video) take the list from the bank the game keeps, which is the
// one it has just finished once it has flipped (Machine::objectBankShown); and the interrupt's frame work first works
// out the kept values as it would at its end, from the cameras and bases as they are now, so its writes carry them.
// The same sums run again at its end with the same inputs, so the game's memory after the interrupt is the same as
// without the option. Nothing is charged of the 68000's time and no block of translated code starts anywhere new
// (a watch: game.cfg's), so the game's logic, timing and slowdown are the board's. The code is that of the later
// Marvel games (games/xmvsf/src/early_picture.cpp), which have the same routine with a third way and more kept values.
#include "msh.h"

#include "../../../machine/machine.h"

namespace cps2recomp {

namespace {
    using namespace msh;

    constexpr uint32_t A5 = 0xFF8000;
    constexpr uint32_t At5(int32_t offset) {
        return A5 + static_cast<uint32_t>(offset);
    }

    constexpr uint32_t kBank = At5(0x7866);        // the word the game hands over as the object bank (the flip's)
    constexpr uint32_t kBases = At5(-0x3410);      // the layers' three bases as the game sets them: 3410 340E 340C
    constexpr uint32_t kBasesKept = At5(-0x3408);  // ... as the interrupt writes them to the registers: 3408 3406 3404
    constexpr uint32_t kPaletteNext = At5(0x7A1A); // the palette base as the game sets it, and kept for the register (804108)
    constexpr uint32_t kPaletteKept = At5(0x7A1C);
    constexpr uint32_t kRowNext = At5(0x7A16);     // two more words handed on the same way: to 804120, and the one beside
    constexpr uint32_t kRowKept = At5(0x7A18);
    constexpr uint32_t kOther = At5(-0x3462);
    constexpr uint32_t kOtherKept = At5(-0x345E);
    constexpr uint32_t kMode = At5(0x7B44);        // a byte the interrupt sets while a bit of the board's input is set (it takes the mode's way)
    constexpr uint32_t kModeIndex = At5(-0x376D);  // a byte: which way in that mode (6 the second)

    bool On() {
        return FeatureOn("one_frame_less");
    }

    // The vertical blank's list: the bank the game keeps, the one it has just finished once it has flipped
    int BankShown(Machine &m) {
        if (!On()) {
            return -1;
        }
        return m.Read16(kBank) & 1;
    }

    // The interrupt's frame work, from its start: the kept values as its end would make them
    bool FrameWork(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        const auto word = [&m](int32_t offset) { return m.Read16(At5(offset)); };
        const auto set = [&m](int32_t offset, uint32_t value) { m.Write16(At5(offset), static_cast<uint16_t>(value)); };
        for (uint32_t n = 0; n < 3; n++) {
            m.Write16(kBasesKept + n * 2, m.Read16(kBases + n * 2));
        }
        m.Write16(kPaletteKept, m.Read16(kPaletteNext));
        // (which of two ways it works the rest out: 0 the usual, 1 as the game's mode has the layers swapped)
        const int way = m.Read8(kMode) && m.Read8(kModeIndex) == 6 ? 1 : 0;
        if (way == 0) {
            m.Write16(kRowKept, m.Read16(kRowNext));
            m.Write16(kOtherKept, m.Read16(kOther));
        } else {
            m.Write16(kRowKept, m.Read16(kOther));
            m.Write16(kOtherKept, m.Read16(kRowNext));
        }
        // The four cameras, x then y (3674 3670, 35F4 35F0, 3574 3570, 34F4 34F0), are the scroll values' in the
        // order the way says (x 3480 347C 3478, y 347E 347A 3476); the fourth goes to the two kept beside them
        // (3470, 346E). No offsets are added in this game.
        static constexpr int32_t kCamera[4] = {-0x3674, -0x35F4, -0x3574, -0x34F4};
        static constexpr int kFrom[2][4] = {{0, 1, 2, 3}, {0, 3, 2, 1}};
        const int *from = kFrom[way];
        for (int32_t n = 0; n < 3; n++) {
            set(-0x3480 + n * 4, word(kCamera[from[n]]));
            set(-0x347E + n * 4, word(kCamera[from[n]] + 4));
        }
        set(-0x3470, word(kCamera[from[3]]));
        set(-0x346E, word(kCamera[from[3]] + 4));
        return false;
    }
} // namespace

void RegisterEarlyPicture() {
    if (family::kEarlyFrameWork == 0) {
        return;
    }
    Machine::objectBankShown = BankShown;
    AddWatch(family::kEarlyFrameWork, "EarlyFrameWork", FrameWork);
    // (each player's own, online and in match replays: the game's memory is the same at the end of the interrupt, and
    // the video's registers it sets sooner are left out of the state two machines compare: Game::pictureOnlyRegisters)
    TheGame().pictureOnlyRegisters = true;
    TheGame().features.push_back({"one_frame_less", kInputLatencyPage, "One frame less (experimental)",
                                  "The game holds each frame's picture back a frame before the board shows it. On, "
                                  "it is shown at once: a frame (16.8 ms) less input lag, and the game plays "
                                  "exactly the same. What the game draws straight into the board's video memory or "
                                  "palette (some stage animations, a floor, a glow) is shown when the board shows "
                                  "it, so it can be a frame apart from the rest. Online, each player's own.",
                                  kFeatureOwn});
}

} // namespace cps2recomp
