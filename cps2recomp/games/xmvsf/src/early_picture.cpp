// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged (Super Turbo's is games/ssf2t/src/early_picture.cpp; how it is measured: docs/LATENCY.md).
//
// The game holds its picture back a frame. Its sprite pass (01DB70) fills the object bank the video is not showing
// and flips the word it keeps (FF7A9A: 0 or FFFF), but the bank is handed to the video (8040E0) by the next vertical
// blank's interrupt (000538), after the board has taken the list for the next picture. The interrupt keeps the rest a
// vertical blank behind to match: its frame work (0008D8) writes the layers' bases, the palette base and the scroll
// registers from values kept at the vertical blank before, and then works out the next ones from the cameras and the
// bases the game has set (the rest of the routine, one of three ways by the game's mode); the palette base of the
// layers (80410A) comes from a kept word too (000682).
//
// On: at the vertical blank the board (and the native video) take the list from the bank the game keeps, which is the
// one it has just finished once it has flipped (Machine::objectBankShown); and the interrupt's frame work first works
// out the kept values as it would at its end, from the cameras and bases as they are now, so its writes carry them.
// The same sums run again at its end with the same inputs, so the game's memory after the interrupt is the same as
// without the option. Nothing is charged of the 68000's time and no block of translated code starts anywhere new
// (watches: game.cfg's), so the game's logic, timing and slowdown are the board's.
//
// Marvel Super Heroes, the other Marvel games' sets built from these sources and the Japanese sets have the same
// code at other places (their family.h's kEarlyBases and kEarlyPalette, or 0 for none).
#include "xmvsf.h"

#include "../../../machine/machine.h"

namespace cps2recomp {

namespace {
    using namespace xmvsf;

    constexpr uint32_t A5 = 0xFF8000;
    constexpr uint32_t At5(int32_t offset) {
        return A5 + static_cast<uint32_t>(offset);
    }

    constexpr uint32_t kBank = At5(0x7A9A);        // the word the game hands over as the object bank (the flip's)
    constexpr uint32_t kBases = At5(-0x2BC0);      // the layers' three bases as the game sets them: 2BC0 2BBE 2BBC
    constexpr uint32_t kBasesKept = At5(-0x2BB8);  // ... as the interrupt writes them to the registers: 2BB8 2BB6 2BB4
    constexpr uint32_t kPaletteNext = At5(0x7BAC); // the palette base as the game sets it, and kept for the register (804108)
    constexpr uint32_t kPaletteKept = At5(0x7BAE);
    constexpr uint32_t kRowNext = At5(0x7BA8);     // two more words handed on the same way: to 804120, and the one beside
    constexpr uint32_t kRowKept = At5(0x7BAA);
    constexpr uint32_t kOther = At5(-0x2C14);
    constexpr uint32_t kOtherKept = At5(-0x2C10);
    constexpr uint32_t kMode = At5(0x7CF6);        // a byte the interrupt sets while a bit of the board's input is set (it takes the mode's way)
    constexpr uint32_t kModeFlag = At5(-0x2F00);   // a byte (bit 7), a long (80004) and a byte: which of its ways, in that mode
    constexpr uint32_t kModeLong = At5(-0x2EFC);
    constexpr uint32_t kModeIndex = At5(-0x2EED);
    constexpr uint32_t kScrollsKept = At5(-0x2C40); // the scroll registers' values, x (2C40 2C3C 2C38), y (2C3E 2C3A 2C36), and two more (2C30 2C2E)
    constexpr uint32_t kOffsets = At5(-0x2C28);    // added to them: 2C28 2C26 2C24 2C22 2C20 2C1E
    constexpr uint32_t kPaletteLayers = At5(-0x2BBA); // the layers' palette base register's: set, and kept for 80410A
    constexpr uint32_t kPaletteLayersKept = At5(-0x2BB2);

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
            const bool flagged = family::kEarlyModeFlag && (m.Read8(kModeFlag) & 0x80);
            const uint32_t value = (static_cast<uint32_t>(m.Read16(kModeLong)) << 16) | m.Read16(kModeLong + 2);
            if (!flagged && value == 0x80004) {
                index = m.Read8(kModeIndex);
            }
            way = index == 0 ? 1 : (index == 6 ? 2 : 0);
        }
        if (way == 0) {
            m.Write16(kRowKept, m.Read16(kRowNext));
            m.Write16(kOtherKept, m.Read16(kOther));
        } else {
            m.Write16(kRowKept, m.Read16(kOther));
            m.Write16(kOtherKept, m.Read16(kRowNext));
        }
        // The four cameras, x then y (2E34 2E30, 2DB4 2DB0, 2D34 2D30, 2CB4 2CB0), are the scroll values' in the
        // order the way says; the fourth goes to the two kept beside them (2C30, 2C2E). The usual way adds the
        // offsets (2C28 on); the third way adds none.
        static constexpr int32_t kCamera[4] = {-0x2E34, -0x2DB4, -0x2D34, -0x2CB4};
        static constexpr int kFrom[3][4] = {{0, 1, 2, 3}, {0, 1, 3, 2}, {0, 3, 2, 1}};
        const int *from = kFrom[way];
        for (uint32_t n = 0; n < 3; n++) {
            const int32_t camera = kCamera[from[n]];
            const uint32_t xAdd = way == 2 ? 0 : word(-0x2C28 + n * 2 * 2), yAdd = way == 2 ? 0 : word(-0x2C26 + n * 2 * 2);
            set(-0x2C40 + static_cast<int32_t>(n) * 4, word(camera) + xAdd);
            set(-0x2C3E + static_cast<int32_t>(n) * 4, word(camera + 4) + yAdd);
        }
        set(-0x2C30, word(kCamera[from[3]]));
        set(-0x2C2E, word(kCamera[from[3]] + 4));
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
    if (family::kEarlyBases == 0) {
        return;
    }
    Machine::objectBankShown = BankShown;
    AddWatch(family::kEarlyBases, "EarlyFrameWork", FrameWork);
    if (family::kEarlyPalette) {
        AddWatch(family::kEarlyPalette, "EarlyPalette", PaletteLayers);
    }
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
