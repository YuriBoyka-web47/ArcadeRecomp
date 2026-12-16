// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged (Super Turbo's is games/ssf2t/src/early_picture.cpp; how it is measured: docs/LATENCY.md).
//
// The game holds its picture back a frame. Its sprite pass (001C46) fills the object bank the video is not showing,
// flips the bank it keeps (FF81DF) and counts itself in FFF532, but the bank is handed to the video (8040E1) by the
// next vertical blank's interrupt (000826, which also clears the count), after the board has taken the list for the
// next picture. The interrupt keeps the scroll to match: it writes the scroll registers (00086E on) from values the
// frame work (004B1A, inside the interrupt, after those writes) worked out from the cameras the vertical blank before
// (FF805A-FF806E), and the palette base (00084E) from the word it kept (FF8032).
//
// On: at the vertical blank, while the pass has counted itself, the board (and the native video) take the list from
// the bank the game has just finished (Machine::objectBankShown); and the interrupt writes the scroll values and the
// palette base as they are now. Nothing is charged of the 68000's time and no block of translated code starts
// anywhere new (watches: game.cfg's), so the game's logic, timing and slowdown are the board's; the game's memory
// after the interrupt is the same as without the option, because the frame work works out the same values again.
// Where the game has its program elsewhere (Darkstalkers), family.h says where, or that the option is not there.
#include "nwarr.h"

namespace cps2recomp {

namespace {
    using namespace nwarr;

    // Work RAM (A5 = FF8000)
    constexpr uint32_t kCameras = 0xFF8036;   // the three layers' cameras, x then y (8036 to 8040), the stars' (8042 to 8048), and the row scroll's y (804A)
    constexpr uint32_t kScrollsKept = 0xFF805A; // the scroll registers' values, x then y: 805A 805E 8062 / 805C 8060 8064, and the row scroll's (806E)
    constexpr uint32_t kStarsKept = 0xFF8066;  // the stars' values: 8066 806A (x), 8068 806C (y) (in the order the frame work writes them)
    constexpr uint32_t kPaletteBase = 0xFF8032; // the palette base's register value, from the long at FF81E2 (its top three bytes)
    constexpr uint32_t kPaletteFrom = 0xFF81E2;
    constexpr uint32_t kFlipScreen = 0xFF8099;  // bit 7: the picture is flipped (the stars' values are worked out from it)

    bool On() {
        return FeatureOn("one_frame_less");
    }

    // The vertical blank's list: the bank the game has just finished, while it has yet to hand it over
    int BankShown(Machine &m) {
        if (!On() || !m.Read8(family::kEarlyPending)) {
            return -1;
        }
        return m.Read8(family::kEarlyBank) & 1;
    }

    // The interrupt's writes of the scroll registers and the palette base: from the cameras as they are, the frame
    // work's own sums (004B1A)
    bool ScrollWrites(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        const auto camera = [&m](uint32_t n) { return m.Read16(kCameras + n * 2); };
        const auto set = [&m](uint32_t at, uint32_t value) { m.Write16(at, static_cast<uint16_t>(value)); };
        set(kScrollsKept + 0, camera(0) + 0xFFC0u);  // scroll 1 x
        set(kScrollsKept + 4, camera(2) + 0xFFC0u);  // scroll 2 x
        set(kScrollsKept + 8, camera(4) + 0xFFC0u);  // scroll 3 x
        set(kScrollsKept + 2, 0x100u - camera(1));   // scroll 1 y
        set(kScrollsKept + 6, 0x300u - camera(3));   // scroll 2 y
        set(kScrollsKept + 10, 0x700u - camera(5));  // scroll 3 y
        set(kScrollsKept + 20, 0x300u - camera(10)); // the row scroll's
        // (the long's top three bytes: its high word's low byte, then its low word's high byte)
        set(kPaletteBase, (m.Read16(kPaletteFrom) << 8) | (m.Read16(kPaletteFrom + 2) >> 8));
        return false;
    }

    // The frame work's start: the stars' values it writes to the registers, from the cameras as they are
    bool StarsWrites(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        const bool flipped = m.Read8(kFlipScreen) & 0x80;
        const auto x = [&](uint32_t n) {
            const uint32_t value = m.Read16(kCameras + 12 + n * 4);
            return flipped ? ((value ^ 0x1E0u) + 0x20u) : value;
        };
        const auto y = [&](uint32_t n) {
            const uint32_t value = m.Read16(kCameras + 14 + n * 4);
            return flipped ? (value ^ 0x100u) : value;
        };
        m.Write16(kStarsKept + 0, static_cast<uint16_t>(x(0)));
        m.Write16(kStarsKept + 4, static_cast<uint16_t>(x(1)));
        m.Write16(kStarsKept + 2, static_cast<uint16_t>(y(0)));
        m.Write16(kStarsKept + 6, static_cast<uint16_t>(y(1)));
        return false;
    }
} // namespace

void RegisterEarlyPicture() {
    if (family::kEarlyScrollWrites == kNoPlace) {
        return;
    }
    Machine::objectBankShown = BankShown;
    AddWatch(family::kEarlyScrollWrites, "EarlyScroll", ScrollWrites);
    AddWatch(family::kEarlyFrameService, "EarlyStars", StarsWrites);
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
