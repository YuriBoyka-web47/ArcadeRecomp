// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Hyper Fighting's and Champion Edition's one-frame background glitch, as the board has it, and an Advanced option that
// stops it.
//
// The stage's floor slides by a row scroll table (each line its own place across) that the game keeps four of, in video
// RAM at 920000, 921000, 922000 and 923000. Each frame it moves on to the next with two instructions:
//
//     addi.b #$10,$FF802F    ; 0x30 becomes 0x40 here,
//     andi.b #$30,$FF802F    ; and goes round to 0x00 here
//
// and the vertical blank's interrupt hands the word $FF802E to the board's row scroll base (800108) as it finds it. An
// interrupt taken between the two, after the fourth table, sets the base to 924000, past the tables, and the board draws
// that frame's floor from whatever is there: the whole background jumps for one frame. The interrupt can only come there
// when the frame's work is still running at the vertical blank, which is why players see it now and then, mostly in
// Hyper Fighting (World Warrior moves its table some other way and has no such step).
//
// The port takes interrupts only where a block of translated code starts, so a hook at the second instruction makes one
// start there: an interrupt asked for during the first is taken between them, as the board takes it (the default). The
// option has the interrupt find the byte as the second instruction will leave it (0x40 & 0x30), so the board gets the
// table the game was moving to; the game's own andi then writes the same value, and nothing of the game differs after.
// It is on in the Enhanced preset (nothing of the game's play changes, only that frame's picture) and off in Pure.
#include "ssf2t.h"

#include <cstdio>
#include <cstdlib>

namespace cps2recomp {

namespace {
    using namespace ssf2t;
    constexpr uint32_t kStep = family::kRowScrollStep;
    constexpr uint32_t kTableByte = 0xFF802F; // (the low byte of the word the interrupt hands to 800108)
    constexpr uint8_t kTables = 0x30;         // (the game's own mask: four tables, 0x10 apart)

    uint64_t g_frame = 0;

    // Only here so a block starts at the second instruction: the interrupt can then come between the two
    bool Step(M68K &) {
        return false;
    }

    bool Interrupt(M68K &c) {
        const uint8_t table = Ram8(kTableByte);
        if (!(table & ~kTables)) {
            return false;
        }
        // (the 68000 has just stacked the status register and the place it was interrupted at)
        const uint32_t from = (static_cast<uint32_t>(c.bus.Read16(c.a[7] + 2)) << 16) | c.bus.Read16(c.a[7] + 4);
        const bool fixed = FeatureOn("fix_row_scroll_glitch") && from == kStep;
        // (CPS2RECOMP_ROW_SCROLL_LOG=1: each time it is caught so, for the check, docs/ARCADE_ACCURACY.md)
        static const bool log = getenv("CPS2RECOMP_ROW_SCROLL_LOG") != nullptr;
        if (log) {
            fprintf(stderr, "row scroll: frame %llu, interrupt at %06X with the table byte %02X%s\n", static_cast<unsigned long long>(g_frame),
                    from, table, fixed ? " (fixed)" : "");
        }
        if (fixed) {
            SetRam8(kTableByte, table & kTables);
        }
        return false;
    }
} // namespace

void RowScrollFrame(Machine &machine) {
    g_frame = machine.frame;
}

void RegisterRowScroll() {
    if (kStep == kNoPlace) {
        return;
    }
    AddHook(HookAt(family::kRowScrollStep), "RowScrollStep", Step);
    AddHook(HookAt(family::kBlankInterrupt), "BlankInterrupt", Interrupt);
    TheGame().features.push_back({"fix_row_scroll_glitch", "Advanced", "Fix the one-frame background glitch",
                                  "Fixes the board's occasional one-frame glitch where the stage's background is drawn "
                                  "in the wrong place. Off: as the board does.",
                                  // (on in the Enhanced preset, off in Pure: the board's; online, the host's for both: the board's register differs for that frame; on each game's own page in
                                  // the collection's launcher, not set for all of them)
                                  kFeatureMatch | kFeatureOwn | kFeatureEnhanced});
}

} // namespace cps2recomp
