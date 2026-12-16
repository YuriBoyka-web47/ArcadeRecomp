// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 19XX: the menu's "Alternative modes" and training mode (the toolkit's shmup/shmup.h): what they need of the game.
//
// A mode gets into a game the way a player does: a credit, Start, the choice of machine (its number put in the player's
// record and the shot button pressed, or the player's own choice in the scored modes), the briefing, and the stage
// begins (scene 18). The stage it begins at is put in as the stage is set up (game.cpp).
#include "shmup.h"
#include "state.h"
#include "x19xx.h"

#include <cstdint>

namespace cps2recomp {

namespace {
    using namespace x19xx;

    Machine *g_machine = nullptr; // (drawing only: the boxes read the program's tables through it)
    int16_t Prog16(uint32_t at) {
        return g_machine ? static_cast<int16_t>(g_machine->Read16(at)) : 0;
    }

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    // A ship in play: its task is up (1 playing, 3 coming back) with its place made
    bool ShipThere(int n) {
        const uint8_t kind = Ram8(Player(n) + kKind);
        return ((Ram8(kPlayersIn) >> n) & 1) && (kind == kKindPlaying || kind == kKindComing);
    }

    bool InGame() {
        return !Ram8(kDemo) && (Ram8(kPlayersIn) & 3) != 0;
    }

    bool Playing() {
        return InGame() && Ram16(kScene) == kScenePlay && (ShipThere(0) || ShipThere(1));
    }

    bool ToPlay(Machine &machine, const shmup::Begin &begin, int32_t frames) {
        if (!InGame()) {
            return false;
        }
        if (Ram16(kScene) == kScenePlay && ShipThere(0)) {
            return true;
        }
        if (Ram8(kMusic) == kMusicChoose) {
            if (begin.fighter >= 0) {
                // (the machine put where the cursor holds it, and the shot button to take it: its number is the game's, and the
                // cursor's place is the order Right steps through them)
                static const uint8_t kPlace[] = {0, 2, 1};
                SetRam8(Player(0) + 3, static_cast<uint8_t>(begin.fighter));
                SetRam8(Player(0) + 5, kPlace[begin.fighter % 3]);
                machine.players[0] = (frames & 8) ? kPunch1 : 0;
            }
        } else if (Ram8(kMusic) == kMusicBriefing) {
            // (the shot button also gets through the briefing)
            machine.players[0] = (frames & 8) ? kPunch1 : 0;
        }
        return false;
    }

    // The game's places and the board's picture: the game's "across" (x) is the board's rows, less 398, and its "up" (y)
    // the board's columns, less 6 (the picture is turned: the board draws it lying on its side)
    constexpr int kAcrossOffset = 398, kUpOffset = 6;
    HudBox Box(int left, int right, int low, int high, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
        return {low - kUpOffset, left - kAcrossOffset, high - low, right - left, r, g, b, a};
    }

    // The boxes of a task: tables of four words in the program (from 200000): where it starts across and its width, up
    // and its height, from the task's place
    bool TaskBox(uint32_t task, uint32_t table, int &left, int &right, int &low, int &high) {
        const uint16_t offset = Ram16(task + table);
        if (!offset) {
            return false;
        }
        const uint32_t at = 0x200000 + offset;
        const int across = S16(task + x19xx::kAcross), up = S16(task + x19xx::kUp);
        left = across + Prog16(at);
        right = left + Prog16(at + 2);
        low = up + Prog16(at + 4);
        high = low + Prog16(at + 6);
        return right > left && high > low;
    }

    void ShipBoxes(std::vector<HudBox> &boxes) {
        for (int n = 0; n < kPlayers; n++) {
            if (!InGame() || Ram8(Player(n) + kKind) != kKindPlaying || !((Ram8(kPlayersIn) >> n) & 1)) {
                continue;
            }
            int left, right, low, high;
            if (TaskBox(Player(n), kBoxTable, left, right, low, high)) {
                // (bright green in a black edge, to stand out from any ship)
                boxes.push_back(Box(left - 1, right + 1, low - 1, high + 1, 0, 0, 0, 255));
                boxes.push_back(Box(left, right, low, high, 0, 255, 0, 255));
            }
        }
    }

    // The lists the ships are tested against (00E52C): the enemies' bodies in two, linked through +5C, each with two
    // boxes (+3A, +3C); their shots in two, linked through +32, with one (+3A)
    void Listed(uint32_t head, uint32_t next, bool second, std::vector<HudBox> &boxes, bool shots) {
        uint16_t node = Ram16(head);
        for (int guard = 0; (node & 0x8000) && guard < 256; guard++) {
            const uint32_t task = 0xFF0000 | node;
            int left, right, low, high;
            for (uint32_t table : {kBoxTable, static_cast<uint32_t>(0x3C)}) {
                if (table == 0x3C && !second) {
                    break;
                }
                if (TaskBox(task, table, left, right, low, high)) {
                    if (shots) {
                        boxes.push_back(Box(left - 1, right + 1, low - 1, high + 1, 0, 0, 0, 255));
                        boxes.push_back(Box(left, right, low, high, 255, 255, 0, 255));
                    } else {
                        boxes.push_back(Box(left, right, low, high, 255, 140, 0, 40));
                    }
                }
            }
            node = Ram16(task + next);
        }
    }

    void BodyBoxes(std::vector<HudBox> &boxes) {
        if (InGame()) {
            Listed(At(-0x71C), 0x5C, true, boxes, false);
            Listed(At(-0x718), 0x5C, true, boxes, false);
        }
    }
    void ShotBoxes(std::vector<HudBox> &boxes) {
        if (InGame()) {
            Listed(At(-0x728), 0x32, false, boxes, true);
            Listed(At(-0x726), 0x32, false, boxes, true);
        }
    }

    // The bosses' music (x19xx.h): a boss is being fought from its music to the stage's end
    bool BossOn() {
        const uint8_t music = Ram8(kMusic);
        return Playing() && music >= kMusicFirstBoss && music <= kMusicLastBoss;
    }

    uint64_t FromBcd(uint32_t bcd) {
        uint64_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 0xF);
        }
        return value;
    }
} // namespace

// Whether the player's own choices (free play, the cheats, where a game starts, the board's continue and demo sound)
// are left out now
bool ChoicesLeftOut() {
    return shmup::AnyMode();
}
bool AttractModeOn() {
    return shmup::AttractMode();
}
bool ScoreModeOn() {
    return shmup::NoContinue();
}
bool PlayingNow() {
    return Playing();
}
bool DemoNow() {
    return Ram8(x19xx::kDemo) != 0;
}

void ModesBeforeFrame(Machine &machine) {
    shmup::BeforeFrame(machine);
}
void ModesFrame(Machine &machine) {
    g_machine = &machine;
    shmup::Frame(machine);
}
void ModesState(Archive &ar) {
    shmup::State(ar);
}

void RegisterModes() {
    shmup::Description d;
    d.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7", "Stage 8"};
    // (the game's numbers)
    d.fighters = {"Lightning", "Shinden", "Mosquito"};
    d.canStart = [](const Machine &) { return Ram8(kMusic) != 0; };
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.toPlay = ToPlay;
    d.inGame = InGame;
    d.playing = Playing;
    d.stage = [] { return static_cast<int>(Ram8(kStage)); };
    d.bossOn = BossOn;
    d.score = [](int player) { return FromBcd(Ram32(Player(player) + kScore)); };
    // (the ships in stock besides the one in play)
    d.setShips = [](int player, int ships) { SetRam8(Player(player) + kShips, static_cast<uint8_t>(ships > 0 ? ships - 1 : 0)); };
    d.setBombs = [](int player, int bombs) { SetRam8(Player(player) + kBombs, static_cast<uint8_t>(bombs)); };
    d.maxShips = 6;
    d.maxBombs = kMostBombs;
    d.shipBoxes = ShipBoxes;
    d.bodyBoxes = BodyBoxes;
    d.shotBoxes = ShotBoxes;
    d.summaryWords = "When a boss comes and at a stage's end: how long the way to the boss took, and the boss, the points scored, the ships "
                     "lost and the bombs used.";
    d.ships = [](int player) { return static_cast<int>(Ram8(Player(player) + kShips)) + 1; };
    d.bombs = [](int player) { return static_cast<int>(Ram8(Player(player) + kBombs)); };
    d.shows = {"The demonstrations only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the demonstrations of play, over and over.";
    d.showPart = [] { return Ram8(kDemo) ? 1 : 0; };
    d.showBegun = [](const Machine &) { return Ram8(kMusic) != 0; };
    d.viewLayers = 0xC;
    shmup::Register(d);
}

} // namespace cps2recomp
