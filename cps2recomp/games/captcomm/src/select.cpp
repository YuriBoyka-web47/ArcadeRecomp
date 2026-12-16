// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Captain Commando: "Choose any character" on the four-player cabinet. There the board gives each player the character
// of their place (1 Mack, 2 the Captain, 3 Ginzu, 4 Baby Head). Set for two or three players the same program has a
// player select before the first stage, and whoever comes in or continues chooses in their panel at the top: the
// option has four players use both. What the program lacks is the fourth player's part of the select, which is here: its
// cursor (the first's, in the palette the board has after the third's, its "4P" in the title's lettering).
//
// Nothing is kept here: what goes on is in the game's own memory (a panel's step, and kMark while the select is up).
#include "captcomm.h"
#include "game.h"
#include "hook_calls.h"
#include "lift.h"

#include <cstdint>

namespace cps2recomp {

bool ChoosingLeftOut(); // modes.cpp

namespace {
    using namespace captcomm;

    constexpr int kFourth = 3;

    // Work RAM for the select: the fourth player's thrown things, of which there are none yet
    constexpr uint32_t kMark = Thrown(kFourth);          // long: kMarked while the select is four players'
    constexpr uint32_t kOwnTiles = Thrown(kFourth) + 4;  // the fourth cursor's tiles
    constexpr uint32_t kMarked = 0x53454C34;

    // The first player's cursor (the script at 0100E4): its tiles, and those of the plate "1P" is written on
    constexpr uint32_t kFirstTiles = 0x0100F6;
    constexpr int kCursorTiles = 0x1C;
    constexpr uint16_t kPlateFirst = 0x05CA, kPlateLast = 0x05CC, kPlateLower = 0x10, kPlatePlain = 0x05C9;
    constexpr uint16_t kFourthColours = 3;
    constexpr uint16_t kAway = 0x100; // (up: off the picture)

    // The lettering's layer (scroll 1: 8 by 8 tiles, columns of 32, a tile and its attributes)
    constexpr uint32_t Letter(int column, int row) { return 0x900000 + static_cast<uint32_t>(column * 32 + row) * 4; }
    constexpr uint16_t kFour = 0xC788, kLetterP = 0xC7E4; // two by two: + 1 to the right, + 10 below
    constexpr uint16_t kLetterColours = 7;
    constexpr uint16_t kBlank = 0xC020;

    bool FourPlayers() {
        return Ram8(kRealGame) != 0 && Ram8(kCabinet) == kFourPlayers;
    }

    bool Wanted() {
        return FourPlayers() && FeatureOn("any_character") && !ChoosingLeftOut();
    }

    int Number(uint32_t player) {
        return static_cast<int>((player - Player(0)) / kPlayerSize);
    }

    // The characters the others have, put where the game's own choosing looks for them. The four-player game keeps no
    // such list, so it is made from the players each time.
    void ListTaken(uint32_t chooser) {
        SetRam32(kTaken, 0);
        SetRam32(kShown, 0);
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t player = Player(n), character = Ram8(player + kCharacter) % kCharacters;
            if (player == chooser) {
                continue;
            }
            const bool choosing = Ram16(player + kPanelStep) == kPanelChoosing;
            const bool playing = Ram8(player + kInPlay) != 0 && Ram16(player + kState) != kStateOut;
            if (playing && !choosing) {
                SetRam8(kTaken + character, 1);
            }
            if (playing || choosing) {
                SetRam8(kShown + character, 1);
            }
        }
    }

    void PutLetter(int column, int row, uint16_t tile, bool on) {
        for (int n = 0; n < 4; n++) {
            const uint32_t at = Letter(column + (n & 1), row + (n >> 1));
            SetRam16(at, on ? static_cast<uint16_t>(tile + (n & 1) + (n >> 1) * 0x10) : kBlank);
            SetRam16(at + 2, on ? kLetterColours : 0);
        }
    }

    // "4P" under the character whose place it is (none: -1)
    void PutLabel(int place) {
        for (int n = 0; n < kCharacters; n++) {
            PutLetter(n * 12 + 4, 19, kFour, n == place);
            PutLetter(n * 12 + 6, 19, kLetterP, n == place);
        }
    }

    // The program has the fourth cursor's script nowhere: the first's, with its own tiles and palette put in
    void DressFourth(uint32_t player) {
        for (int n = 0; n < kCursorTiles; n++) {
            uint16_t tile = static_cast<uint16_t>((Program(kFirstTiles)[n * 2] << 8) | Program(kFirstTiles)[n * 2 + 1]);
            const uint16_t lower = (tile & 0x10) ? kPlateLower : 0;
            if (const uint16_t upper = tile - lower; upper >= kPlateFirst && upper <= kPlateLast) {
                tile = kPlatePlain + lower;
            }
            SetRam16(kOwnTiles + static_cast<uint32_t>(n) * 2, tile);
        }
        SetRam32(player + kTiles, kOwnTiles);
        if (Ram16(player + kColours) == 0) {
            SetRam16(player + kColours, kFourthColours);
        }
    }

    // A player not in yet comes in while the others choose, as on the start screen this one stands in for (00FCBA)
    void ComeIn(int n) {
        const uint32_t player = Player(n);
        if (Ram8(player + kInPlay) != 0) {
            return;
        }
        const bool free = Ram8(kFreePlay) != 0, shared = Ram8(kSharedCredits) != 0;
        const bool start = ((Ram8(kStarts) & ~Ram8(kStartsBefore)) >> n) & 1;
        const uint32_t panel = static_cast<uint32_t>(n);
        const bool button = (Ram8(kPanels + panel) & ~Ram8(kPanelsBefore + panel) & 0x30) != 0;
        if (!start && (!button || (shared && !free))) {
            return;
        }
        const uint32_t credits = kCredits + (shared ? 0 : panel);
        const uint8_t cost = free ? 0 : static_cast<uint8_t>(Ram8(kCreditCoins) + 1);
        if (Ram8(credits) < cost) {
            return;
        }
        SetRam8(credits, static_cast<uint8_t>(Ram8(credits) - cost));
        for (const uint32_t who : {kPlaying, kStarted}) {
            SetRam8(who, static_cast<uint8_t>(Ram8(who) | (1 << n)));
        }
        SetRam8(player + kInPlay, 1);
        SetRam16(player + kState, 0);
        SetRam32(player + kScore, 0);
        SetRam8(player + kLives, static_cast<uint8_t>(Ram8(player + kLives) + Ram8(kFirstLives)));
    }

    // 00F5D0: the select in place of four players' start screen, from its first step to its last
    bool SelectRuns(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        if (Ram16(kSelectStep) == 0) {
            SetRam32(kMark, Wanted() ? kMarked : 0);
            if (Ram32(kMark) == kMarked) {
                SetRam8(kTwoCredits, 0);
            }
        }
        if (Ram32(kMark) != kMarked) {
            return false;
        }
        c.pc = 0x00F5EE;
        return true;
    }

    // 00F744: the cursors, the fourth player's with the three's
    bool SelectCursors(M68K &c) {
        if (!FourPlayers() || Ram32(kMark) != kMarked) {
            return false;
        }
        if (Ram16(kSelectStep) == kSelectChoosing && (Ram8(kSelectSeconds) & 0x80) == 0) {
            for (int n = 0; n < kPlayers; n++) {
                ComeIn(n);
            }
        }
        // (the last one is drawn over the others)
        for (int n = 0; n < kPlayers; n++) {
            CallKeeping(c, 0x00F770, [&] {
                c.a[0] = Player(n);
                c.d[0] = Ram8(kPanels + static_cast<uint32_t>(n));
                c.d[1] = Ram8(kPanelsBefore + static_cast<uint32_t>(n));
            });
        }
        Return(c);
        const uint32_t player = Player(kFourth), first = Player(0);
        if (Ram8(player + kInPlay) == 0) {
            return true;
        }
        DressFourth(player);
        // On the first player's character the two cursors, of one size, take turns
        const int place = Ram8(player + kCharacter) % kCharacters;
        const bool together = Ram8(first + kInPlay) != 0 && Ram8(first + kCharacter) == Ram8(player + kCharacter);
        const bool away = together && (Ram8(kFrames) & 8) != 0;
        SetRam16(player + kUp, away ? kAway : 0);
        PutLabel(away ? -1 : place);
        return true;
    }

    // 00F7DE, 00FAA2: the fourth player has no script of its own
    bool CursorScript(M68K &c) {
        if ((c.d[0] & 0xFF) == kFourth) {
            c.d[0] = 0;
        }
        return false;
    }

    // 00677C: a player comes in, or continues: first they choose (00611A, as on the smaller cabinets)
    bool ComesIn(M68K &c) {
        const uint32_t player = c.a[0];
        if (!Wanted()) {
            return false;
        }
        ListTaken(player);
        uint8_t character = Ram8(player + kCharacter) % kCharacters;
        while (Ram8(kShown + character) != 0) { // (three others at most)
            character = (character + 1) % kCharacters;
        }
        SetRam8(player + kCharacter, character); // (006BEC marks it shown)
        SetRam8(kComingIn, static_cast<uint8_t>(Ram8(kComingIn) | (1 << Number(player))));
        c.pc = 0x00611A;
        return true;
    }

    // 00671E, 0068E2: a panel's step on this cabinet, which has none for choosing
    bool PanelRuns(M68K &c) {
        const uint32_t player = c.a[0];
        if (!FourPlayers() || Ram16(player + kPanelStep) != kPanelChoosing) {
            return false;
        }
        ListTaken(player);
        SetRam8(kShown + Ram8(player + kCharacter) % kCharacters, 1);
        c.pc = 0x006160;
        return true;
    }

    // 00626C: chosen. Their lives are theirs already here (00676A, 006A5A), and the panel is this cabinet's
    bool HasChosen(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        CallKeeping(c, 0x006594); // (the picture chosen from goes)
        c.pc = 0x0067C4;
        return true;
    }
} // namespace

void RegisterSelect() {
    TheGame().features.push_back({"any_character", "Game", "Choose any character",
                                  "A player select before the first stage, for all four players. Coming in later or continuing, you "
                                  "choose in your panel at the top (left and right, then Attack).",
                                  0});
    AddHook(kSelectRuns, "SelectRuns", SelectRuns);
    AddHook(kSelectCursors, "SelectCursors", SelectCursors);
    AddHook(kCursorBegins, "CursorBegins", CursorScript);
    AddHook(kCursorChosen, "CursorChosen", CursorScript);
    AddHook(kPanelRuns, "PanelRuns", PanelRuns);
    AddHook(kPanelRunsFree, "PanelRunsFree", PanelRuns);
    AddHook(kComesIn, "ComesIn", ComesIn);
    AddHook(kHasChosen, "HasChosen", HasChosen);
}

} // namespace cps2recomp
