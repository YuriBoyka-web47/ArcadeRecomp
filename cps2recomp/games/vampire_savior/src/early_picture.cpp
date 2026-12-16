// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged (Super Turbo's is games/ssf2t/src/early_picture.cpp; how it is measured: docs/LATENCY.md).
//
// The game holds its picture back a frame. Its sprite pass (01ABC8) fills the object bank the video is not showing,
// flips the bank it keeps (FF8094) and notes it (FF8095), but the bank is handed to the video (8040E1) by the next
// vertical blank's interrupt (00122C), after the board has taken the list for the next picture. The interrupt keeps
// the rest a vertical blank behind to match: the layers' and the palette's bases go FF8018-FF8020 to FF8040-FF8048 to
// the registers (00127C, 001762), and the frame service (00161A) writes the scroll registers from values it worked
// out from the cameras the vertical blank before (FF804A-FF8056).
//
// On: at the vertical blank, while a flip is noted, the board (and the native video) take the list from the bank the
// game has just finished (Machine::objectBankShown); and the interrupt hands over the bases and the scroll values as
// they are now. Nothing is charged of the 68000's time and no block of translated code starts anywhere new (watches:
// game.cfg's), so the game's logic, timing and slowdown are the board's; what differs in its memory is the values kept
// for the next vertical blank. Vampire Savior's program and the four games built from it (Definitive, Vampire Savior 2,
// Vampire Hunter 2 and the USA set) have the same code at these places, and the same variables; each game's family.h
// says whether it has the option (kOneFrameLess) and where the two watched instructions are.
#include "vsav.h"

#include "../../../machine/machine.h"

namespace cps2recomp {

namespace {
    using namespace vsav;

    // Work RAM (A5 = FF8000)
    constexpr uint32_t kBank = 0xFF8094;      // the object bank the interrupt hands over (bit 0)
    constexpr uint32_t kFlipNoted = 0xFF8095; // set by the sprite pass's flip, cleared by the interrupt's frame work
    constexpr uint32_t kBasesNext = 0xFF8018; // the layers' bases and the palette's, as the game sets them: 8018 to 8020
    constexpr uint32_t kBasesKept = 0xFF8040; // ... as the interrupt writes them to the registers: 8040 to 8048
    constexpr uint32_t kBasesReset = 0xFF80A9; // set: the bases go back to the game's first ones before the writes
    constexpr uint32_t kCameras = 0xFF8022;   // the three layers' cameras, x then y (8022 to 802C), and the row scroll's y (802E)
    constexpr uint32_t kScrollsKept = 0xFF804A; // the scroll registers' values, x then y (804A to 8054), and the row scroll's (8056)

    // Where the interrupt starts on the bases (the call just before move.w 0x40(a5),$804102: that instruction is the
    // video's own watch, and an address holds one) and where the frame service begins: each game's own, from its
    // family.h (the same in all five; the work RAM variables above are too: checked in each program's list)
    constexpr uint32_t kWriteBases = family::kEarlyWriteBases, kFrameService = family::kEarlyFrameService;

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

    // The interrupt's writes of the bases: from the values the game has set, not the ones kept from the vertical blank before
    bool WriteBases(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        // (the call before the writes, 00177A, puts the bases back to the game's first ones while FF80A9 says so)
        static constexpr uint16_t kFirstBases[5] = {0x9000, 0x9080, 0x9040, 0x90E0, 0x90C0};
        const bool reset = m.Read8(kBasesReset) != 0;
        for (uint32_t n = 0; n < 5; n++) {
            m.Write16(kBasesKept + n * 2, reset ? kFirstBases[n] : m.Read16(kBasesNext + n * 2));
        }
        return false;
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
    if (Chronicle()) { // (its own code writes the bases and runs the frame service: not these instructions)
        return;
    }
    Machine::objectBankShown = BankShown;
    AddWatch(kWriteBases, "EarlyBases", WriteBases);
    AddWatch(kFrameService, "EarlyFrameService", FrameService);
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
