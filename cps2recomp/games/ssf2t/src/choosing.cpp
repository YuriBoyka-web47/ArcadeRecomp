// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Super Street Fighter II Turbo: the hidden characters with no code (the Game page's "Hidden characters"). The game
// has two: Akuma (a code on the stick, then the three punches at once: 00E942) and each character's old version, as it
// was in Super Street Fighter II (another code: 015788). With the feature, two buttons pressed at once as a character is
// chosen give its old version, and the three punches at once give Akuma.
//
// The choice is the game's own: a button newly pressed on the cursor's character chooses it and its colours (00E9FE on:
// light punch to heavy kick, sets 0 to 5; 00EA5C where they meet), and the choice is made final once that button is let
// go (00E93A; held a while it gives set 7). What was pressed is kept from the first, and the hidden character made at
// the second as the game's codes make it: Akuma's flag and Ryu's number with its own colours (0A, or 0B when the other
// player is Akuma in 0A), or the old version's flag with its own colours (8 from punches, 9 from kicks, the other one
// when the other player is the same old character in them).
//
// And "Both players pick again", in every game built from these sources: the winner of a match between two players chooses
// again too (SelectOpens).
#include "ssf2t.h"

#include "state.h"

namespace cps2recomp {

namespace {
    using namespace ssf2t;

    constexpr uint32_t kButtonsNow = family::kButtonsNow, kButtonsBefore = family::kButtonsBefore; // words: the buttons held this frame and the last
    constexpr uint16_t kPunches = 0x070, kKicks = 0x700;
    constexpr uint8_t kAkumaColours = 0x0A, kOldPunchColours = 0x08, kOldKickColours = 0x09;
    uint16_t g_pressed[2] = {0, 0}; // what chose each player's character (kept with the game's state)

    int PlayerOf(uint32_t record) {
        record &= 0xFFFFFF;
        return record == Player(0) ? 0 : record == Player(1) ? 1 : -1;
    }
    int Bits(uint16_t word) {
        int bits = 0;
        for (; word; word &= static_cast<uint16_t>(word - 1)) {
            bits++;
        }
        return bits;
    }

    // 00EA5C: a button has chosen the character of the player at A4
    bool Chose(M68K &c) {
        const uint32_t player = c.a[4] & 0xFFFFFF;
        const int n = PlayerOf(player);
        if (n >= 0) {
            g_pressed[n] = Ram16(player + kButtonsNow) & static_cast<uint16_t>(~Ram16(player + kButtonsBefore)) & (kPunches | kKicks);
        }
        return false;
    }

    // 00E93A: the choice is final
    bool Final(M68K &c) {
        const uint32_t player = c.a[4] & 0xFFFFFF;
        const int n = PlayerOf(player);
        if (n < 0 || !FeatureOn("hidden_characters")) {
            return false;
        }
        const uint16_t pressed = g_pressed[n];
        g_pressed[n] = 0;
        const uint32_t other = Player(1 - n);
        if ((pressed & kPunches) == kPunches) {
            SetRam8(player + kAkuma, 1);
            SetRam8(player + kCharacter, 0);
            SetRam8(player + kOld, 0);
            const bool otherAkuma = Ram8(other + kAkuma) && Ram8(other + kColourChoice) == kAkumaColours;
            SetRam8(player + kColourChoice, otherAkuma ? kAkumaColours + 1 : kAkumaColours);
        } else if (Bits(pressed) >= 2) {
            SetRam8(player + kOld, 1);
            uint8_t colours = (pressed & kPunches) ? kOldPunchColours : kOldKickColours;
            if (Ram8(other + kOld) && Ram8(other + kCharacter) == Ram8(player + kCharacter) && Ram8(other + kColourChoice) == colours) {
                colours = colours == kOldPunchColours ? kOldKickColours : kOldPunchColours;
            }
            SetRam8(player + kColourChoice, colours);
        }
        return false;
    }

    // 00E316: the select opens for whoever has joined or continued, and the other, kept from the match before, waits with
    // the character it has. With "Both players pick again" it is as if the one kept had not chosen yet: its cursor opens
    // on its character. kJoined is left as it is, as the stage goes by it (the joining player's character's).
    bool SelectOpens(M68K &) {
        const uint8_t joined = Ram8(kJoined);
        if (!FeatureOn("pick_again") || Ram8(kPlayersIn) != 3 || (joined != 1 && joined != 2)) {
            return false;
        }
        const uint32_t kept = Player(joined == 1 ? 1 : 0);
        SetRam8(kept + kPicked, 0);
        SetRam8(kept + kChosen, 0);
        if (family::kOtherColours) {
            SetRam8(kept + kColourChoice, 0); // (the button that chooses sets it again)
        }
        NotHidden(kept);
        return false;
    }
} // namespace

void ChoosingState(Archive &ar) {
    ar.Mark(0x43484F4F); // CHOO
    ar.Pod(g_pressed);
}

void RegisterChoosing() {
    // (not in EX or Ultra, whose character select is largely their own)
    if (!OwnSelect()) {
        AddHook(HookAt(kSelectOpens), "SelectOpens", SelectOpens);
        TheGame().features.push_back({"pick_again", "Game", "Both players pick again",
                                      "With two players, both choose a character at every character select. On the board the "
                                      "winner keeps theirs and only the other player chooses."});
    }
    if (!family::kTurbo) {
        return; // (Super Street Fighter II has no hidden characters)
    }
    if (OwnSelect()) {
        return; // (Akuma has a cell of his own there; in EX two buttons at once choose one of the colours it adds, and
                // Ultra has a colour select)
    }
    AddHook(HookAt(At(0x00EA5C)), "Chose", Chose);
    AddHook(HookAt(At(0x00E93A)), "ChoiceFinal", Final);
    TheGame().features.push_back({"hidden_characters", "Game", "Hidden characters",
                                  "No codes needed: press two buttons together as you choose a character for its old "
                                  "version, or all three punches for Akuma."});
}

} // namespace cps2recomp
