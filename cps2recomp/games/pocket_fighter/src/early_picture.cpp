// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged (Vampire Savior's is games/vampire_savior/src/early_picture.cpp, which this game's is made like; how it is
// measured: docs/LATENCY.md).
//
// The game holds its picture back a frame. Its sprite pass (01D36A; the loading screen's, 01A708) fills the object bank
// the video is not showing, flips the bank it keeps (FF8114) and notes it (FF8115), but the bank is handed to the video
// (8040E1) by the next vertical blank's interrupt (001148), after the board has taken the list for the next picture.
// The interrupt keeps the rest a vertical blank behind to match: the layers' bases go FF801C-FF8022 to FF8044-FF804A
// to the registers (00115E on), the palette's base FF8024 to FF804C (00122A), and the scroll registers (0014B4 on) get
// values it worked out from the cameras the vertical blank before (FF804E-FF805A).
//
// On: at the vertical blank, while a flip is noted, the board (and the native video) take the list from the bank the
// game has just finished (Machine::objectBankShown); and the interrupt writes the bases and the scroll values as they
// are now. Nothing is charged of the 68000's time and no block of translated code starts anywhere new (watches:
// game.cfg's), so the game's logic, timing and slowdown are the board's; what differs in its memory is the values kept
// for the next vertical blank.
#include "pocket.h"

#include "../../../machine/machine.h"

namespace cps2recomp {

namespace {
    // Work RAM (A5 = FF8000)
    constexpr uint32_t kBank = 0xFF8114;      // the object bank the interrupt hands over (bit 0)
    constexpr uint32_t kFlipNoted = 0xFF8115; // set by the sprite pass's flip, cleared by the interrupt
    constexpr uint32_t kBasesNext = 0xFF801C; // the layers' bases as the game sets them (801C to 8022), and the palette's (8024)
    constexpr uint32_t kBasesKept = 0xFF8044; // ... as the interrupt writes them to the registers: the layers' (8044 to 804A), the palette's (804C)
    constexpr uint32_t kBasesReset = 0xFF8129; // set: the interrupt starts the layers' bases again (the values below)
    constexpr uint16_t kBasesStart[4] = {0x9000, 0x9040, 0x9080, 0x90E0};
    constexpr uint32_t kCameras = 0xFF8026;   // the three layers' cameras, x then y (8026 to 8030), and the row scroll's y (8032)
    constexpr uint32_t kScrollsKept = 0xFF804E; // the scroll registers' values, x then y (804E to 8058), and the row scroll's (805A)

    // The interrupt's call of the routine that starts the bases again (00115A, before the writes at 00115E), and the
    // call of the scroll registers' writes (00140C)
    constexpr uint32_t kWriteBases = 0x00115A, kScrollService = 0x00140C;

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
        for (uint32_t n = 0; n < 4; n++) {
            m.Write16(kBasesKept + n * 2, reset ? kBasesStart[n] : m.Read16(kBasesNext + n * 2));
        }
        m.Write16(kBasesKept + 8, m.Read16(kBasesNext + 8));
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
