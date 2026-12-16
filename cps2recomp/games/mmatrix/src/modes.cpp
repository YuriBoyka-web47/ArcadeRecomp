// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 TimeLincoln. Part of cps2recomp.
//
// Mars Matrix: the menu's "Alternative modes" and training mode (the toolkit's shmup/shmup.h): what they need of the game.
//
// A mode gets into a game the way a player does: a credit, Start, Start again to skip the lesson, and the stage begins
// (the manager at 06). There is no choice of fighter: player 1 flies the Mosquito 01. The stage it begins at is put in
// where a game's start sets it (game.cpp).
#include "mmatrix.h"
#include "shmup.h"
#include "state.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <string>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace mmatrix;

    // The boss's clock was made this many frames ago (the boss's code calls 1603EA every frame or two while it is
    // fought; after its end, never): a watch counts it. (Kept with the state.)
    constexpr int32_t kBossGone = 8;
    struct Boss {
        int32_t since = kBossGone;
    } g_boss;

    bool BossClock(M68K &) {
        g_boss.since = 0;
        return false;
    }

    bool Playing() {
        return Ram16(kMode) == kModePlay;
    }

    bool BossOn() {
        return Playing() && g_boss.since < kBossGone;
    }

    bool ToPlay(Machine &machine, const shmup::Begin &, int32_t frames) {
        const uint16_t mode = Ram16(kMode);
        if (mode == kModePlay) {
            return true;
        }
        if (mode == kModeBegin) {
            machine.players[0] = (frames & 4) ? kStart : 0; // (Start skips the lesson)
        }
        return false;
    }

    void ShipBoxes(std::vector<HudBox> &boxes) {
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t ship = Ram32(Player(n) + kPlayerShip);
            if (ship < 0xFF0000) {
                continue;
            }
            // (the game counts heights up from the picture's foot, as Giga Wing does: the box's bottom is 4 below the
            // place, its top 4 above, and the picture's rows count down from its top)
            const int x = static_cast<int16_t>(Ram16(ship + kShipX)) - kShipBoxLeft,
                      y = Video::kHeight - (static_cast<int16_t>(Ram16(ship + kShipY)) - kShipBoxUp + kShipBoxHeight);
            // (bright green in a black edge, to stand out from any ship)
            boxes.push_back({x - 1, y - 1, kShipBoxWidth + 2, kShipBoxHeight + 2, 0, 0, 0, 255});
            boxes.push_back({x, y, kShipBoxWidth, kShipBoxHeight, 0, 255, 0, 255});
        }
    }

    void BodyBoxes(std::vector<HudBox> &boxes) {
        // The enemies' bodies. Those that hurt on touch are drawn as their box, which the ships' places are tested
        // against; those a ship flies through (most of them: the ground's, the big ships') as a point at the box's
        // middle. A box sits in each square it reaches: each is drawn once. The ships' own boxes are left out
        std::vector<uint16_t> seen;
        uint32_t ships[kPlayers];
        for (int n = 0; n < kPlayers; n++) {
            ships[n] = Ram32(Player(n) + kPlayerShip);
        }
        for (int square = 0; square < kGridSquares; square++) {
            int link = static_cast<int16_t>(Ram16(kGrid + 2 * static_cast<uint32_t>(square)));
            for (int n = 0; link >= 0 && n < 4096; n++) {
                const uint16_t at = Ram16(kGridLinks + static_cast<uint32_t>(link));
                link = static_cast<int16_t>(Ram16(kGridLinks + static_cast<uint32_t>(link) + 2));
                if (std::find(seen.begin(), seen.end(), at) != seen.end()) {
                    continue;
                }
                seen.push_back(at);
                const uint32_t box = kGridLinks + at, object = Ram32(box + kBoxObject);
                if (object < 0xFF0000 || std::find(std::begin(ships), std::end(ships), object) != std::end(ships)) {
                    continue;
                }
                const int x = static_cast<int16_t>(Ram16(box + kBoxX)), y = static_cast<int16_t>(Ram16(box + kBoxY)),
                          width = Ram16(box + kBoxWidth), height = Ram16(box + kBoxHeight);
                if ((Ram8(object + kObjectFlags) & kObjectHurts) == kObjectHurts) {
                    boxes.push_back({x, Video::kHeight - (y + height), width, height, 255, 140, 0, 40});
                } else {
                    // (a light blue dot in a black edge)
                    const int middleX = x + width / 2, middleY = Video::kHeight - 1 - (y + height / 2);
                    boxes.push_back({middleX - 2, middleY - 2, 5, 5, 0, 0, 0, 255});
                    boxes.push_back({middleX - 1, middleY - 1, 3, 3, 80, 200, 255, 255});
                }
            }
        }
    }

    void ShotBoxes(std::vector<HudBox> &boxes) {
        // The enemies' shots, each a point tested against the ships' boxes
        const uint32_t ring = Ram32(kShots);
        uint32_t shot = ring >= 0xFF0000 ? Ram32(ring) : ring;
        for (int n = 0; shot >= 0xFF0000 && shot != ring && n < 1024; n++) {
            const int x = static_cast<int16_t>(Ram16(shot + kShotX)),
                      y = Video::kHeight - 1 - static_cast<int16_t>(Ram16(shot + kShotY));
            // (a point: a bright dot in a black edge)
            boxes.push_back({x - 2, y - 2, 5, 5, 0, 0, 0, 255});
            boxes.push_back({x - 1, y - 1, 3, 3, 255, 255, 0, 255});
            shot = Ram32(shot);
        }
    }

    void Readout(int player, std::vector<std::string> &lines) {
        const uint16_t exp = Ram16(Player(player) + kPlayerExp);
        char text[16];
        std::snprintf(text, sizeof text, "%X", exp);
        lines.push_back(std::string("Experience ") + text);
        if (BossOn()) {
            std::snprintf(text, sizeof text, "%X", Ram16(kBossSeconds));
            lines.push_back(std::string("Boss ") + text + " s");
        }
    }
} // namespace

// Whether the player's own choices (free play, the cheats, where a game starts, the board's continue) are left out now
bool ChoicesLeftOut() {
    return shmup::AnyMode();
}
bool ScoreModeOn() {
    return shmup::NoContinue();
}

void ModesBeforeFrame(Machine &machine) {
    shmup::BeforeFrame(machine);
}
void ModesFrame(Machine &machine) {
    if (g_boss.since < kBossGone) {
        g_boss.since++;
    }
    shmup::Frame(machine);
}
void ModesState(Archive &ar) {
    shmup::State(ar);
    ar.Pod(g_boss);
}

void RegisterModes() {
    shmup::Description d;
    d.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6"};
    d.fighters = {"Mosquito 01"};
    d.canStart = [](const Machine &) { return Ram16(kMode) == kModeShow; };
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.toPlay = ToPlay;
    d.inGame = [] {
        const uint16_t mode = Ram16(kMode);
        return mode == kModeBegin || mode == kModePlay || mode == kModeBetween;
    };
    d.playing = Playing;
    d.stage = [] { return static_cast<int>(Ram16(kStage)); };
    d.bossOn = BossOn;
    d.score = [](int player) { return Score(player); };
    d.setShips = [](int player, int ships) { SetRam16(Player(player) + kPlayerShips, static_cast<uint16_t>(ships)); };
    d.maxShips = 9;
    d.ships = [](int player) { return static_cast<int>(Ram16(Player(player) + kPlayerShips)); };
    d.shipBoxes = ShipBoxes;
    d.bodyBoxes = BodyBoxes;
    d.shotBoxes = ShotBoxes;
    d.readout = Readout;
    d.readoutWords = "Each player's experience (EXP: the shot's level follows it) and the boss's clock.";
    d.summaryWords = "the score gained";
    d.showBegun = [](const Machine &) { return Ram16(kMode) == kModeShow; };
    shmup::Register(d);
    AddWatch(kBossClockCall, "BossClock", BossClock);
}

} // namespace cps2recomp
