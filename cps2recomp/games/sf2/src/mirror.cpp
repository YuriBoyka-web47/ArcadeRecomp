// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter II: The World Warrior: mirror matches (the Game page's "Mirror matches"). On the board the two players
// cannot have the same character: at the select a cursor goes past the one the other player is on (007BF6). With the
// feature it stops there.
//
// The game has one set of 16 colours a character, so the second of two alike is drawn in other ones. Object set n+1 is
// character n's, put on the board once, as it starts (001B44, from 08ACBA); player 2's fighter is drawn from the next
// character's set instead, as Champion Edition does it (its table at 09677A), since nobody in the match is that
// character. What is put there is made from the character's own colours as they are on the board: the clothes' shades
// in another colour, the rest alike (kClothes). The next character's own go back when the next stage's or the select's
// colours are put in. All of it is in the board's memory, so save states and online play hold it.
#include "ssf2t.h"

#include <algorithm>

namespace ssf2t::family {

namespace {
    using namespace cps2recomp;

    constexpr uint32_t kSetsInRom = 0x08ACBA, kSetsOnBoard = 0x900000, kSetSize = 0x20;
    constexpr int kToChoose = 8; // (the eight at the select; the four bosses are the computer's)
    constexpr int kColoursInSet = 16;
    constexpr uint32_t kLastCharacter = 0x2A3; // byte: who the player was, when continuing (0078C0)
    constexpr uint32_t kOwnerWord = 0x26; // word: the player's record, in what a player throws

    // Which of a character's 16 colours are its clothes (Blanka's: his skin), and the colour they are in for the second
    // player, red, green and blue in sixteenths of the shade's brightest part
    struct Clothes {
        uint16_t which;
        uint8_t red, green, blue;
    };
    constexpr uint16_t From(int first, int last) {
        return static_cast<uint16_t>((0xFFFF << first) & (0xFFFF >> (15 - last)));
    }
    constexpr Clothes kClothes[kToChoose] = {
        {From(8, 13), 9, 12, 16},  // Ryu
        {From(8, 13), 8, 16, 9},   // E. Honda
        {From(2, 7), 8, 11, 16},   // Blanka (colour 1, the palest, is in his hair too)
        {From(6, 9) | From(14, 14), 7, 10, 16}, // Guile
        {From(8, 13), 6, 9, 16},   // Ken
        {From(9, 13), 16, 7, 8},   // Chun-Li
        {From(7, 9), 6, 9, 16},    // Zangief
        {From(9, 14), 7, 12, 16},  // Dhalsim
    };

    uint32_t SetOnBoard(int character) {
        return kSetsOnBoard + static_cast<uint32_t>(character + 1) * kSetSize;
    }
    int Next(int character) {
        return (character + 1) % kToChoose;
    }

    // The character both players are, or -1
    int Both() {
        const int one = Ram8(Player(0) + kCharacter), two = Ram8(Player(1) + kCharacter);
        return one == two && one < kToChoose ? one : -1;
    }

    void PutOtherColours(int character) {
        const Clothes &clothes = kClothes[character];
        const uint32_t from = SetOnBoard(character), to = SetOnBoard(Next(character));
        for (int n = 0; n < kColoursInSet; n++) {
            uint16_t colour = Ram16(from + static_cast<uint32_t>(n) * 2);
            if ((clothes.which >> n) & 1) {
                const int shade = std::max({(colour >> 8) & 0xF, (colour >> 4) & 0xF, colour & 0xF});
                // (the top four bits are how bright the board shows it: kept)
                colour = static_cast<uint16_t>((colour & 0xF000) | (shade * clothes.red / 16) << 8 |
                                               (shade * clothes.green / 16) << 4 | (shade * clothes.blue / 16));
            }
            SetRam16(to + static_cast<uint32_t>(n) * 2, colour);
        }
    }

    // Each character's own colours in its set again, as bright as the board has them
    bool OwnColoursBack(M68K &) {
        if (!FeatureOn("mirror_match")) {
            return false;
        }
        for (uint32_t at = kSetSize; at < (kToChoose + 1) * kSetSize; at += 2) {
            const uint8_t *own = Program(kSetsInRom + at);
            const int colour = (own[0] << 8 | own[1]) & 0x0FFF;
            SetRam16(kSetsOnBoard + at, static_cast<uint16_t>((Ram16(kSetsOnBoard + at) & 0xF000) | colour));
        }
        return false;
    }

    // 007BF6: the cursor of the player at A4 has come to character D0, and is sent past it if the other player (A3) is on
    // it. 007C2A keeps D0.
    bool CursorMoved(M68K &c) {
        if (!FeatureOn("mirror_match")) {
            return false;
        }
        c.pc = 0x007C2A;
        Spend(c, 22); // (tst.b and beq, as with no other player there)
        return true;
    }

    // 007836 and 007B62: a player who has joined is about to be put on character D1 (a continuing one's last), or on the
    // next if the other is on it. 007842 and 007B6E put it on D1.
    template <uint32_t kPut> bool CursorStarts(M68K &c) {
        if (!FeatureOn("mirror_match")) {
            return false;
        }
        c.pc = kPut;
        Spend(c, 22); // (cmp.b and bne, as with the other player elsewhere)
        return true;
    }
    // 0078D6: both are continuing (a draw), each on its last character, but player 2 on the next if they were alike
    bool BothContinue(M68K &) {
        if (FeatureOn("mirror_match")) {
            SetRam8(Player(1) + kCharacter, Ram8(Player(1) + kLastCharacter));
        }
        return false;
    }

    // 07F222: a part of the object at A1 is about to be put in the list, D2 its attributes (the colour set in the low five
    // bits). Not those the game has given another set for a moment.
    bool PartDrawn(M68K &c) {
        const int character = FeatureOn("mirror_match") ? Both() : -1;
        if (character < 0 || static_cast<int>(c.d[2] & 0x1F) != character + 1) {
            return false;
        }
        const uint32_t object = c.a[1] & 0xFFFFFF, two = Player(1);
        if (object != two && Ram16(object + kOwnerWord) != (two & 0xFFFF)) {
            return false;
        }
        PutOtherColours(character);
        c.d[2] = (c.d[2] & ~0x1Fu) | static_cast<uint32_t>(Next(character) + 1);
        return false;
    }
} // namespace

void RegisterOwnSources() {
    AddHook(0x007BF6, "CursorMoved", CursorMoved);
    AddHook(0x007836, "CursorStarts", CursorStarts<0x007842>);
    AddHook(0x007B62, "CursorStartsLate", CursorStarts<0x007B6E>);
    AddHook(0x0078D6, "BothContinue", BothContinue);
    AddHook(0x07F222, "PartDrawn", PartDrawn);
    AddHook(0x001BB4, "SelectColours", OwnColoursBack);
    AddHook(0x001C08, "StageColours", OwnColoursBack);
    TheGame().features.push_back({"mirror_match", "Game", "Mirror matches",
                                  "Both players can choose the same character, as from Champion Edition on. Player 2's is in "
                                  "other colours."});
}

} // namespace ssf2t::family
