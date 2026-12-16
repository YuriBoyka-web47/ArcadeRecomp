// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged (Super Turbo's is games/ssf2t/src/early_picture.cpp; how it is measured: docs/LATENCY.md).
//
// The game holds its picture back a frame. Its sprite pass (0136FA) fills the object bank the video is not showing
// and flips the word it keeps (FF6ADA: 0 or FFFF), but the bank is handed to the video (8040E0) by the next vertical
// blank's interrupt (000500), after the board has taken the list for the next picture. The interrupt keeps the scroll
// to match: its frame work (0007A4) writes the scroll registers, the palette base and the row scroll's word from
// values kept at the vertical blank before, and then works out the next ones from the cameras the game keeps.
//
// On: at the vertical blank the board (and the native video) take the list from the bank the game keeps, which is the
// one it has just finished once it has flipped (Machine::objectBankShown); and the interrupt's frame work first works
// out the kept values as it would at its end, from the cameras as they are now, so its writes carry them. The same
// sums run again at its end with the same inputs, so the game's memory after the interrupt is the same as without
// the option. Nothing is charged of the 68000's time and no block of translated code starts anywhere new (a watch:
// game.cfg's), so the game's logic, timing and slowdown are the board's. The code is that of the later Marvel games
// (games/msh/src/early_picture.cpp), whose frame work has a second way that this game's tables never take. This
// game's layers' bases are written as the game sets them, and its layers' palette base is a constant.
#include "xmcota.h"

#include "../../../machine/machine.h"

namespace cps2recomp {

namespace {
    using namespace xmcota;

    constexpr uint32_t A5 = 0xFF8000;
    constexpr uint32_t At5(int32_t offset) {
        return A5 + static_cast<uint32_t>(offset);
    }

    constexpr uint32_t kBank = At5(0x6ADA);        // the word the game hands over as the object bank (the flip's)
    constexpr uint32_t kPaletteNext = At5(0x6CCE); // the palette base as the game sets it, and kept for the register (804108)
    constexpr uint32_t kPaletteKept = At5(0x6CD0);
    constexpr uint32_t kRowNext = At5(0x6CCA);     // two more words handed on the same way: to 804120, and the one beside
    constexpr uint32_t kRowKept = At5(0x6CCC);
    constexpr uint32_t kOther = At5(-0x3464);
    constexpr uint32_t kOtherKept = At5(-0x3460);

    // Where the interrupt calls its frame work (bsr 0007A4)
    constexpr uint32_t kFrameWork = 0x0005BE;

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
        m.Write16(kPaletteKept, m.Read16(kPaletteNext));
        m.Write16(kRowKept, m.Read16(kRowNext));
        m.Write16(kOtherKept, m.Read16(kOther));
        // The four cameras, x then y (3674 3670, 35F4 35F0, 3574 3570, 34F4 34F0) are the scroll values' (x 3480 347C
        // 3478, y 347E 347A 3476); the fourth goes to the two kept beside them (3470, 346E). No offsets are added.
        static constexpr int32_t kCamera[4] = {-0x3674, -0x35F4, -0x3574, -0x34F4};
        for (int32_t n = 0; n < 3; n++) {
            m.Write16(At5(-0x3480 + n * 4), m.Read16(At5(kCamera[n])));
            m.Write16(At5(-0x347E + n * 4), m.Read16(At5(kCamera[n] + 4)));
        }
        m.Write16(At5(-0x3470), m.Read16(At5(kCamera[3])));
        m.Write16(At5(-0x346E), m.Read16(At5(kCamera[3] + 4)));
        return false;
    }
} // namespace

void RegisterEarlyPicture() {
    Machine::objectBankShown = BankShown;
    AddWatch(kFrameWork, "EarlyFrameWork", FrameWork);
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
