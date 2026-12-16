// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// One frame less (experimental): shows each frame's work a frame sooner than the board does, with the game itself
// unchanged.
//
// The game holds its picture back a frame. Its sprite pass fills the object bank the video is not showing and notes the
// flip (FF82C4 the bank to hand over, FF82C8 set), but leaves handing the bank to the video (8040E0) to the next vertical
// blank's interrupt, after the board has taken the list for the next picture; and that interrupt's frame service
// (001A6C) writes the scroll registers from values kept at the vertical blank before. So both the sprites and the stage
// are shown two vertical blanks after the frame that made them.
//
// On: at the vertical blank, while a flip is pending, the board (and the native video) take the list from the bank the
// game has just finished (Machine::objectBankShown); and the frame service takes the scroll values from the cameras as
// they are. Nothing is charged of the 68000's time and no block of translated code starts anywhere new (a watch:
// game.cfg's watches), so the game's logic, timing and slowdown are the board's; what differs in its memory is the kept
// scroll values.
//
// Hyper Fighting (and its CSL mods) on the CPS-1 does the same: its sprite pass flips the object base it keeps
// (FF8026) once a list is finished, and the vertical blank's interrupt (01D1E0) writes it to CPS-A's first register,
// after the board has taken the list, and the scroll registers from values kept the vertical blank before. On, the
// board takes the list from the kept base (family.h's kEarlyListBase), and the frame service is the same as above.
//
// At Turbo speed a frame can have two sprite passes, and Hyper Fighting's second (Champion Edition's too) does not flip: it
// writes over the list the first has finished, which the board does not show until it is done. With the option it is the
// list shown, so a second pass still at work at the vertical blank would be drawn half new and half old (a fighter cut in
// two). So each finished list is kept as its pass ends (family.h's kEarlyListEnd, a watch), with the cameras it was made
// with, and those are shown for that vertical blank. A CPS-2's game can only write the bank the board is not showing,
// so there the list taken is always the one the board shows next.
//
// The rest of the family (Super, Super Turbo's USA set, World Warrior and the Champion Edition sets) are each their own
// build of the program, with the same scheme at their own addresses and, in World Warrior, the variables four bytes on
// (family.h's kEarlyShift).
//
// What the game puts straight into the board's video memory or palette between vertical blanks (the floor's row
// scroll table, filled for the picture after; tile animations; the 2P flag) is shown when the board shows it, so for
// a frame it can be a frame apart from the sprites and the scrolling, which are the board's next picture. How it is
// measured and checked: docs/LATENCY.md (tools/latency).
//
// From ilitirit-za/ssf2t-decomp (BSD-3-Clause, its commit 9bd8af1, "Frame delay: Reduced"), whose names these are.
#include "ssf2t.h"

#include "../../../machine/machine.h"

#include <array>
#include <cstring>

namespace cps2recomp {

namespace {
    using namespace ssf2t;

    // Work RAM (A5 = FF8000), as Super Turbo has it: World Warrior's cameras and kept values sit 4 bytes above
    // (family.h's kEarlyShift)
    constexpr uint32_t kLayer1CamX = 0xFF8032 + family::kEarlyShift; // the three layers' cameras, x then y: 8032 to 803C
    constexpr uint32_t kStar1XBase = 0xFF803E + family::kEarlyShift; // the stars' places: 803E to 8044
    constexpr uint32_t kRowScrollCamY = 0xFF8046 + family::kEarlyShift;
    constexpr uint32_t kScroll1X = 0xFF805C + family::kEarlyShift; // the kept scroll values, x then y: 805C to 8066
    constexpr uint32_t kStar1X = 0xFF8068 + family::kEarlyShift; // the kept stars: 8068 to 806E
    constexpr uint32_t kRowScrollOffset = 0xFF8070 + family::kEarlyShift;
    constexpr uint32_t kBank = 0xFF82C4;         // the object bank the game will hand over next
    constexpr uint32_t kFlipPending = 0xFF82C8;  // its banks flipped and the bank not handed over yet

    // (Hyper Fighting's and Champion Edition's, the same place in each)
    constexpr uint32_t kBlankPassed = 0xFF833B; // a vertical blank has passed since the last flip
    // In a list: where the passes' own entries begin (those before, the bars' and others, are written at any time)
    constexpr uint32_t kPassPart = 0x200;

    bool On() {
        return FeatureOn("one_frame_less");
    }

    // The last list a sprite pass finished, and the cameras it was made with. Not in save states: NotFinished says
    // whether it is still the one to show, and without it the list is taken as it is
    struct {
        const Machine *machine = nullptr;
        uint64_t frame = 0, cycles = 0;
        uint16_t base = 0;
        bool shown = false; // in place of the one being written over, at the last vertical blank
        std::array<uint8_t, Machine::kCps1List> list;
        std::array<uint16_t, (kRowScrollCamY - kLayer1CamX) / 2 + 1> cameras;
    } g_kept;

    uint32_t ListAt(uint16_t base) {
        return (base * 256u) & 0x3F800;
    }

    // A sprite pass's end, A0 at the end of the list it filled (not always the one the bases say: a pass that began before
    // a vertical blank and ends after it has filled the list since handed over)
    bool ListEnd(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        g_kept.machine = &m;
        g_kept.frame = m.frame;
        g_kept.cycles = c.cycles;
        g_kept.base = static_cast<uint16_t>((c.a[0] >> 8) & 0xFFF8);
        g_kept.shown = false;
        memcpy(g_kept.list.data(), &m.videoRam[ListAt(g_kept.base)], g_kept.list.size());
        for (size_t n = 0; n < g_kept.cameras.size(); n++) {
            g_kept.cameras[n] = m.Read16(kLayer1CamX + static_cast<uint32_t>(n) * 2);
        }
        return false;
    }

    // At the vertical blank: whether the list the game names, `base`, is not the last one finished: another pass is writing
    // over it, or has yet to (the one finished is the list handed over, where its pass ran past the vertical blank before)
    bool NotFinished(Machine &m, uint16_t base) {
        // (kept since the last vertical blank, and before now: not by a frame since undone, by a rollback or a state put back)
        if (g_kept.machine != &m || m.frame - g_kept.frame > 1 || g_kept.cycles > m.cpu.cycles || m.Read8(kBlankPassed)) {
            return false;
        }
        if (g_kept.base != base) {
            return true;
        }
        const uint8_t *const now = &m.videoRam[ListAt(base)], *const kept = g_kept.list.data();
        return memcmp(now + kPassPart, kept + kPassPart, g_kept.list.size() - kPassPart) != 0;
    }

    // The vertical blank's list: the bank the game has just finished, while it has yet to hand it over
    // (a CPS-1's: the object base the game keeps, which names its finished list from the flip on)
    int BankShown(Machine &m) {
        g_kept.shown = false;
        if (!On()) {
            return -1;
        }
        if (family::kEarlyListBase) {
            const uint16_t base = m.Read16(family::kEarlyListBase);
            g_kept.shown = family::kEarlyListEnd != kNoPlace && NotFinished(m, base);
            return base;
        }
        if (!m.Read8(kFlipPending)) {
            return -1;
        }
        return m.Read16(kBank) & 1;
    }

    const uint8_t *ListShown(Machine &) {
        return g_kept.shown ? g_kept.list.data() : nullptr;
    }

    // The frame service's start: the values it writes to the scroll registers, from the cameras as they are
    bool FrameService(M68K &c) {
        if (!On()) {
            return false;
        }
        Machine &m = static_cast<Machine &>(c.bus);
        // (the cameras: those of the list shown, where it is the kept one)
        const bool kept = g_kept.shown && g_kept.machine == &m;
        const auto word = [&m, kept](uint32_t at) {
            return kept && at >= kLayer1CamX && at <= kRowScrollCamY ? g_kept.cameras[(at - kLayer1CamX) / 2] : m.Read16(at);
        };
        const auto set = [&m](uint32_t at, uint32_t value) { m.Write16(at, static_cast<uint16_t>(value)); };
        static constexpr uint16_t kTop[3] = {0x100, 0x300, 0x700};
        for (uint32_t n = 0; n < 3; n++) {
            set(kScroll1X + n * 4, word(kLayer1CamX + n * 4) - 0x40u);
            set(kScroll1X + n * 4 + 2, kTop[n] - word(kLayer1CamX + n * 4 + 2));
        }
        set(kRowScrollOffset, 0x300u - word(kRowScrollCamY));
        if (family::kEarlySplitShift) {
            set(family::kEarlySplitShift + 2, word(family::kEarlySplitShift));
        }
        const bool flipped = m.Read8(family::kEarlyFlipScreen) & 0x80;
        for (uint32_t n = 0; n < 2; n++) {
            const uint16_t x = word(kStar1XBase + n * 4), y = word(kStar1XBase + n * 4 + 2);
            set(kStar1X + n * 4, flipped ? ((x ^ 0x1E0u) + 0x20u) : x);
            set(kStar1X + n * 4 + 2, flipped ? (y ^ 0x100u) : y);
        }
        return false;
    }
} // namespace

void RegisterEarlyPicture() {
    if (family::kEarlyFrameService == kNoPlace) {
        return;
    }
    Machine::objectBankShown = BankShown;
    if (family::kEarlyListEnd != kNoPlace) {
        Machine::objectListShown = ListShown;
        AddWatch(family::kEarlyListEnd, "EarlyListEnd", ListEnd);
    }
    AddWatch(family::kEarlyFrameService, "EarlyFrameService", FrameService);
    // (each player's own, online and in match replays: what it changes of the game's memory, the values kept for the
    // video's registers, and the registers, are left out of the state two machines compare: Game::pictureOnlyRam)
    TheGame().pictureOnlyRegisters = true;
    TheGame().pictureOnlyRam.push_back({kScroll1X, kScroll1X + 0x21});
    if (family::kEarlySplitShift) { // (the split's copy)
        TheGame().pictureOnlyRam.push_back({family::kEarlySplitShift + 2, family::kEarlySplitShift + 3});
    }
    TheGame().features.push_back({"one_frame_less", kInputLatencyPage, "One frame less (experimental)",
                                  "The game holds each frame's picture back a frame before the board shows it. On, "
                                  "it is shown at once: a frame (16.8 ms) less input lag, and the game plays "
                                  "exactly the same. What the game draws straight into the board's video memory or "
                                  "palette (some stage animations, a floor, a glow) is shown when the board shows "
                                  "it, so it can be a frame apart from the rest. Online, each player's own.",
                                  kFeatureOwn});
}

} // namespace cps2recomp
