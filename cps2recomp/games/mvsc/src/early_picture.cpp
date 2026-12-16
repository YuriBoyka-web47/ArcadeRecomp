// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged (Super Turbo's is games/ssf2t/src/early_picture.cpp; how it is measured: docs/LATENCY.md).
//
// The game holds its picture back a frame. Its sprite pass (024970) fills the object bank the video is not showing
// and flips the word it keeps (FF763E: 0 or FFFF), but the bank is handed to the video (8040E0) by the next vertical
// blank's interrupt (00054E), after the board has taken the list for the next picture. The interrupt keeps the rest a
// vertical blank behind to match: its frame work (0009F8) writes the layers' bases, the palette base and the scroll
// registers from values kept at the vertical blank before, and then works out the next ones from the cameras and the
// bases the game has set (the rest of the routine, one of three ways by the game's mode); the layers' palette base
// (80410A) comes from a kept word too (0006B0).
//
// On: at the vertical blank the board (and the native video) take the list from the bank the game keeps, which is the
// one it has just finished once it has flipped (Machine::objectBankShown); and the interrupt's frame work first works
// out the kept values as it would at its end, from the cameras and bases as they are now, so its writes carry them.
// The same sums run again at its end with the same inputs, so the game's memory after the interrupt is the same as
// without the option. Nothing is charged of the 68000's time and no block of translated code starts anywhere new
// (watches: game.cfg's), so the game's logic, timing and slowdown are the board's. The code is X-Men vs. Street
// Fighter's (games/xmvsf/src/early_picture.cpp) with this game's variables and the table that names its three ways.
#include "mvsc.h"

#include "../../../machine/machine.h"

namespace cps2recomp {

namespace {
    using namespace mvsc;

    constexpr uint32_t A5 = 0xFF8000;
    constexpr uint32_t At5(int32_t offset) {
        return A5 + static_cast<uint32_t>(offset);
    }

    constexpr uint32_t kBank = At5(0x763E);        // the word the game hands over as the object bank (the flip's)
    constexpr uint32_t kBases = At5(-0x3B88);      // the layers' three bases as the game sets them: 3B88 3B86 3B84
    constexpr uint32_t kBasesKept = At5(-0x3B80);  // ... as the interrupt writes them to the registers: 3B80 3B7E 3B7C
    constexpr uint32_t kPaletteNext = At5(0x7750); // the palette base as the game sets it, and kept for the register (804108)
    constexpr uint32_t kPaletteKept = At5(0x7752);
    constexpr uint32_t kRowNext = At5(0x774C);     // two more words handed on the same way: to 804120, and the one beside
    constexpr uint32_t kRowKept = At5(0x774E);
    constexpr uint32_t kOther = At5(-0x3BF4);
    constexpr uint32_t kOtherKept = At5(-0x3BF0);
    constexpr uint32_t kMode = At5(0x795A);        // a byte the interrupt sets while a bit of the board's input is set (it takes the mode's way)
    constexpr uint32_t kModeFlag = At5(-0x3F00);   // a byte (bit 7), a long (80004) and a byte: which of its ways, in that mode
    constexpr uint32_t kModeLong = At5(-0x3EFC);
    constexpr uint32_t kModeIndex = At5(-0x3EED);
    constexpr uint32_t kScrollsKept = At5(-0x3C20); // the scroll registers' values, x (3C20 3C1C 3C18), y (3C1E 3C1A 3C16), and two more (3C10 3C0E)
    constexpr uint32_t kOffsets = At5(-0x3C08);    // added to them: 3C08 3C06 3C04 3C02 3C00 3BFE
    constexpr uint32_t kPaletteLayers = At5(-0x3B82); // the layers' palette base register's: set, and kept for 80410A
    constexpr uint32_t kPaletteLayersKept = At5(-0x3B7A);

    // The values of the mode's index (kModeIndex) that take the second and the third way, from the jump table at 000ABA
    // (the others take the usual way), and that all three add the offsets
    constexpr uint32_t kWayB = 9, kWayC = 4;
    constexpr bool kWayCAdds = true;

    // Where the interrupt calls its frame work (bsr 0009F8), and the instruction before the layers' palette base is
    // written (080410A at 0006B0)
    constexpr uint32_t kFrameWork = 0x00064A, kPaletteWork = 0x000690;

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
        // (which of three ways it works the rest out: 0 the usual, 1 and 2 as the game's mode has the layers swapped)
        int way = 0;
        if (m.Read8(kMode)) {
            uint32_t index = 1;
            const bool flagged = m.Read8(kModeFlag) & 0x80;
            const uint32_t value = (static_cast<uint32_t>(m.Read16(kModeLong)) << 16) | m.Read16(kModeLong + 2);
            if (!flagged && value == 0x80004) {
                index = m.Read8(kModeIndex);
            }
            way = index == kWayB ? 1 : (index == kWayC ? 2 : 0);
        }
        if (way == 0) {
            m.Write16(kRowKept, m.Read16(kRowNext));
            m.Write16(kOtherKept, m.Read16(kOther));
        } else {
            m.Write16(kRowKept, m.Read16(kOther));
            m.Write16(kOtherKept, m.Read16(kRowNext));
        }
        // The four cameras, x then y (3E14 3E10, 3D94 3D90, 3D14 3D10, 3C94 3C90), are the scroll values' in the
        // order the way says; the fourth goes to the two kept beside them (3C10, 3C0E). Every way adds the offsets
        // (3C08 on).
        static constexpr int32_t kCamera[4] = {-0x3E14, -0x3D94, -0x3D14, -0x3C94};
        static constexpr int kFrom[3][4] = {{0, 1, 2, 3}, {0, 1, 3, 2}, {0, 3, 2, 1}};
        const int *from = kFrom[way];
        for (uint32_t n = 0; n < 3; n++) {
            const int32_t camera = kCamera[from[n]];
            const bool adds = way != 2 || kWayCAdds;
            const uint32_t xAdd = adds ? word(-0x3C08 + n * 2 * 2) : 0, yAdd = adds ? word(-0x3C06 + n * 2 * 2) : 0;
            set(-0x3C20 + static_cast<int32_t>(n) * 4, word(camera) + xAdd);
            set(-0x3C1E + static_cast<int32_t>(n) * 4, word(camera + 4) + yAdd);
        }
        set(-0x3C10, word(kCamera[from[3]]));
        set(-0x3C0E, word(kCamera[from[3]] + 4));
        return false;
    }

    // The layers' palette base register's value (080410A), kept a vertical blank: as the game has set it
    bool PaletteLayers(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        m.Write16(kPaletteLayersKept, m.Read16(kPaletteLayers));
        return false;
    }
} // namespace

void RegisterEarlyPicture() {
    Machine::objectBankShown = BankShown;
    AddWatch(kFrameWork, "EarlyFrameWork", FrameWork);
    AddWatch(kPaletteWork, "EarlyPalette", PaletteLayers);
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
