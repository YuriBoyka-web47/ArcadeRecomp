// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged (Vampire Savior's is games/vampire_savior/src/early_picture.cpp, which this game's is made like; how it is
// measured: docs/LATENCY.md).
//
// The game holds its picture back a frame. Its sprite passes (01B152 and 01B182, 020C5A and 020D08) fill the object
// bank the video is not showing, flip the bank it keeps (FF8094) and note it (FF8095), but the bank is handed to the
// video (8040E1) by the next vertical blank's interrupt (001198), after the board has taken the list for the next
// picture. The interrupt keeps the rest a vertical blank behind to match: the layers' and the palette's bases go
// FF8018-FF8020 to FF8040-FF8048 to the registers (0011AE on, 001294), and the scroll registers (001518 on) get values
// it worked out from the cameras the vertical blank before (FF804A-FF8056).
//
// On: at the vertical blank, while a flip is noted, the board (and the native video) take the list from the bank the
// game has just finished (Machine::objectBankShown); and the interrupt writes the bases and the scroll values as they
// are now. Nothing is charged of the 68000's time and no block of translated code starts anywhere new (watches:
// game.cfg's), so the game's logic, timing and slowdown are the board's; what differs in its memory is the values kept
// for the next vertical blank. The Japanese set built from these sources has the same code at other places (At()), and
// the same memory.
#include "sfa3.h"

#include "machine.h"

namespace cps2recomp {

namespace {
    using namespace sfa3;

    // Work RAM (A5 = FF8000)
    constexpr uint32_t kBank = 0xFF8094;      // the object bank the interrupt hands over (bit 0)
    constexpr uint32_t kFlipNoted = 0xFF8095; // set by the sprite pass's flip, cleared by the interrupt
    constexpr uint32_t kBasesNext = 0xFF8018; // the layers' bases and the palette's, as the game sets them: 8018 to 8020
    constexpr uint32_t kBasesKept = 0xFF8040; // ... as the interrupt writes them to the registers: 8040 to 8048
    constexpr uint32_t kCameras = 0xFF8022;   // the three layers' cameras, x then y (8022 to 802C), and the row scroll's y (802E)
    constexpr uint32_t kScrollsKept = 0xFF804A; // the scroll registers' values, x then y (804A to 8054), and the row scroll's (8056)
    constexpr uint32_t kBasesReset = 0xFF80A9;  // set: the interrupt starts the layers' bases again (the values below)
    // What it sets them to (the video's start of a picture), as its routine at 0012A4 does
    constexpr uint16_t kBasesStart[4] = {0x9000, 0x9040, 0x9080, 0x90E0};

    // The interrupt's call of the routine that starts the bases again (0011AA, before the writes at 0011AE), and the
    // scroll registers' writes (001516)
    constexpr uint32_t kWriteBases = At(0x0011AA), kScrollService = At(0x001516);

    bool On() {
        return FeatureOn("one_frame_less");
    }

    // The vertical blank's list: the bank the game has just finished, while it has yet to hand it over
    int BankShown(Machine &m) {
        if (!On() || !m.Read8(kFlipNoted)) {
            return -1;
        }
        return m.Read8(kBank) & 1;
    }

    // The interrupt's writes of the bases: from the values the game has set (the routine called here starts them
    // again first, when told to), not the ones kept from the vertical blank before
    bool WriteBases(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        const bool reset = m.Read8(kBasesReset) != 0;
        for (uint32_t n = 0; n < 5; n++) {
            m.Write16(kBasesKept + n * 2, (reset && n < 4) ? kBasesStart[n] : m.Read16(kBasesNext + n * 2));
        }
        return false;
    }

    // The scroll registers' writes: the values it will write, from the cameras as they are (its own sums)
    bool ScrollService(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        const auto camera = [&m](uint32_t n) { return m.Read16(kCameras + n * 2); };
        const auto set = [&m](uint32_t n, uint32_t value) { m.Write16(kScrollsKept + n * 2, static_cast<uint16_t>(value)); };
        set(0, camera(0) - 0x40u);   // scroll 1 x
        set(1, 0x100u - camera(1));  // scroll 1 y
        set(2, camera(2) - 0x100u);  // scroll 2 x
        set(3, 0x300u - camera(3));  // scroll 2 y
        set(4, camera(4) - 0x40u);   // scroll 3 x
        set(5, 0x700u - camera(5));  // scroll 3 y
        set(6, 0x300u - camera(6));  // the row scroll's
        return false;
    }
} // namespace

void RegisterEarlyPicture() {
    if constexpr (!family::kOneFrameLess) {
        return;
    }
    Machine::objectBankShown = BankShown;
    AddWatch(kWriteBases, "EarlyBases", WriteBases);
    AddWatch(kScrollService, "EarlyScroll", ScrollService);
    // (each player's own, online and in match replays: what it changes of the game's memory, the values kept for the
    // video's registers, and the registers, are left out of the state two machines compare: Game::pictureOnlyRam)
    TheGame().pictureOnlyRegisters = true;
    TheGame().pictureOnlyRam.push_back({kBasesKept, kScrollsKept + 0x0D});
    TheGame().features.push_back({"one_frame_less", kInputLatencyPage, "One frame less (experimental)",
                                  "The game holds each frame's picture back a frame before the board shows it. On, "
                                  "it is shown at once: a frame (16.8 ms) less input lag, and the game plays "
                                  "exactly the same. What the game draws straight into the board's video memory or "
                                  "palette (some stage animations, a floor, a glow) is shown when the board shows "
                                  "it, so it can be a frame apart from the rest. Online, each player's own.",
                                  kFeatureOwn});
}

} // namespace cps2recomp
