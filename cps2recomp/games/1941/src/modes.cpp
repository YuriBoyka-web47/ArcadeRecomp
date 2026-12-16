// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 1941: Counter Attack: the menu's "Alternative modes" and training mode (the toolkit's shmup/shmup.h): what they need of
// the game.
//
// A mode gets into a game the way a player does: a credit and Start (there is no choice of plane), the mission's card,
// then the stage. The stage it begins at is put in where the game sets it (game.cpp).
#include "counter.h"
#include "shmup.h"
#include "state.h"

#include <algorithm>
#include <cstdio>

namespace cps2recomp {

namespace {
    using namespace counter;

    constexpr uint32_t kBootFrames = 120;

    // What is kept from one frame to the next (online play runs frames again from the state): whether the last song
    // started is a boss's
    struct Boss {
        uint8_t music = 0;
    } g_boss;

    // For drawing only: the boxes the game tested this frame
    std::vector<HudBox> g_bodies, g_shots;
    uint64_t g_frame = 0;

    bool Playing() {
        return Ram8(kGameOn) != 0 && Ram8(kPhase) == kPhasePlay;
    }

    bool InGame() {
        return Ram8(kGameOn) != 0;
    }

    bool PlayerIn(int n) {
        return Playing() && (Ram8(Ship(n)) & 1);
    }

    bool CanStart(const Machine &machine) {
        const uint16_t layers = Ram16(kLayerControl);
        return machine.frame > kBootFrames && layers != 0 && (layers >> 8) != 0x12;
    }

    bool ToPlay(Machine &, const shmup::Begin &, int32_t) {
        return Playing() && (Ram8(Ship(0)) & 1);
    }

    // A box in the ship's space (across the monitor on its end: along the board's raster lines; up and down the monitor:
    // along them) as the board's picture has it
    HudBox Box(int x, int y, int hx, int hy, uint8_t r, uint8_t g, uint8_t b, uint8_t fill) {
        const int x0 = y - hy, y0 = (x - hx) - kPictureAcross;
        return {x0, y0, 2 * hy, 2 * hx, r, g, b, fill};
    }

    void ShipBoxes(std::vector<HudBox> &boxes) {
        for (int n = 0; n < kPlayers2; n++) {
            if (!PlayerIn(n)) {
                continue;
            }
            const uint32_t ship = Ship(n);
            const int x = static_cast<int16_t>(Ram16(ship + 0x10)), y = static_cast<int16_t>(Ram16(ship + 0x14));
            const int hx = static_cast<int16_t>(Ram16(ship + 0x24)), hy = static_cast<int16_t>(Ram16(ship + 0x26));
            // (bright green in a black edge, to stand out from any plane)
            boxes.push_back(Box(x, y, hx + 1, hy + 1, 0, 0, 0, 255));
            boxes.push_back(Box(x, y, hx, hy, 0, 255, 0, 255));
        }
    }

    // The object's box as the collision test takes it (A0): its places, moved by the scroll for the objects that are
    // kept to the ground
    bool Tested(const M68K &c, int &x, int &y, int &hx, int &hy) {
        const uint32_t o = c.a[0] & 0xFFFFFF;
        if (o < 0xFF0000 || o > 0xFFFF00) {
            return false;
        }
        x = static_cast<int16_t>(Ram16(o + 0x10));
        y = static_cast<int16_t>(Ram16(o + 0x14));
        hx = static_cast<int16_t>(Ram16(o + 0x24));
        hy = static_cast<int16_t>(Ram16(o + 0x26));
        const uint8_t mode = Ram8(o + 0x28);
        if (mode == 1) {
            x -= static_cast<int16_t>(Ram16(kVars - 0x6DD4));
            y -= static_cast<int16_t>(Ram16(kVars - 0x6DD0));
        } else if (mode != 0) {
            x -= static_cast<int16_t>(Ram16(kVars - 0x6D54));
            y -= static_cast<int16_t>(Ram16(kVars - 0x6D50));
        }
        return true;
    }

    bool BodySeen(M68K &c) {
        int x, y, hx, hy;
        if (Tested(c, x, y, hx, hy) && g_bodies.size() < 256) {
            g_bodies.push_back(Box(x, y, hx, hy, 255, 140, 0, 40));
        }
        return false;
    }

    bool ShotSeen(M68K &c) {
        int x, y, hx, hy;
        if (!Tested(c, x, y, hx, hy)) {
            return false;
        }
        if (hx <= 3 && hy <= 3 && g_shots.size() < 512) {
            // (a shot: a bright dot in a black edge, as small as the box is)
            g_shots.push_back(Box(x, y, hx + 1, hy + 1, 0, 0, 0, 255));
            g_shots.push_back(Box(x, y, hx, hy, 255, 255, 0, 255));
        } else if (g_bodies.size() < 256) {
            g_bodies.push_back(Box(x, y, hx, hy, 255, 140, 0, 40));
        }
        return false;
    }

    void BodyBoxes(std::vector<HudBox> &boxes) {
        boxes.insert(boxes.end(), g_bodies.begin(), g_bodies.end());
    }
    void ShotBoxes(std::vector<HudBox> &boxes) {
        boxes.insert(boxes.end(), g_shots.begin(), g_shots.end());
    }

    // A song or effect handed to the sound program: a boss's song says a boss is being fought (the missions' songs and
    // the stage clear's end it). Found from the commands over a ladder run (the boss's song comes with its warning).
    bool SoundOut(M68K &) {
        const uint16_t from = Ram16(kVars - 0x72D4);
        if (!(Ram8(kVars - 0x72DD) & 1) || from == Ram16(kVars - 0x72D6)) {
            return false;
        }
        const uint8_t command = static_cast<uint8_t>(Ram16(kVars - 0x6F64 + from));
        switch (command) {
        case 0x42: case 0x48: case 0x49: case 0x4D: case 0x4E: case 0x50: case 0x52: case 0x53: case 0x58:
            g_boss.music = 1;
            break;
        case 0x40: case 0x41: case 0x44: case 0x45: case 0x46: case 0x47: case 0x4A:
            g_boss.music = 0;
            break;
        default:
            break;
        }
        return false;
    }

    void Readout(int player, std::vector<std::string> &lines) {
        lines.push_back("Vitality " + std::to_string(std::max(0, static_cast<int>(static_cast<int8_t>(Ram8(Vitality(player)))))) + "/" + std::to_string(Ram8(VitalityMost(player))));
        lines.push_back("Rank " + std::to_string(Ram8(kRank)));
    }

    uint64_t FromBcd(uint32_t bcd) {
        uint64_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 0xF);
        }
        return value;
    }
} // namespace

bool ChoicesLeftOut() {
    return shmup::AnyMode();
}
bool AttractModeOn() {
    return shmup::AttractMode();
}

void ModesBeforeFrame(Machine &machine) {
    g_frame++;
    g_bodies.clear();
    g_shots.clear();
    shmup::BeforeFrame(machine);
    // (the board's own switches, kept by the modes that need them: attract mode has its sound, a scored game no continue)
    if (shmup::AttractMode()) {
        machine.dip[2] &= ~0x20; // demo sound on
    }
    if (shmup::NoContinue()) {
        machine.dip[2] |= 0x40; // continue off
    }
}
void ModesFrame(Machine &machine) {
    shmup::Frame(machine);
    if (!InGame()) {
        g_boss.music = 0;
    }
}
void ModesState(Archive &ar) {
    shmup::State(ar);
    ar.Mark(0x424F5353); // BOSS
    ar.Pod(g_boss);
}

void RegisterModes() {
    shmup::Description d;
    d.stages = {"Sea Base", "Fortified Zone", "The Atlantic", "The City", "Air Battle", "The Final Battle"};
    d.fighters = {"P-38 Lightning"};
    d.canStart = CanStart;
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.toPlay = ToPlay;
    d.inGame = InGame;
    d.playing = Playing;
    d.stage = [] { return static_cast<int>(Ram8(kStagePlace)); };
    d.bossOn = [] { return g_boss.music != 0 && Playing(); };
    d.score = [](int player) { return FromBcd(Ram32(kScore1 + 4 * static_cast<uint32_t>(player))); };
    // (the vitality bars are the plane's stock: a hit takes one, and below none the plane is lost; no stock of Mega Crushes
    // to set: it costs a bar)
    d.setShips = [](int player, int ships) {
        const uint32_t n = static_cast<uint32_t>(player);
        const int most = Ram8(VitalityMost(player));
        SetRam8(kVitality + 2 * n, static_cast<uint8_t>(ships > most ? most : ships));
    };
    d.maxShips = 4;
    d.maxBombs = 0;
    d.readout = Readout;
    d.readoutWords = "At the left: the vitality bars and the rank, the difficulty that rises as time passes.";
    d.shipBoxes = ShipBoxes;
    d.bodyBoxes = BodyBoxes;
    d.shotBoxes = ShotBoxes;
    d.listLag = 0;
    d.summaryWords = "When a boss comes and at a stage's end: how long the way to the boss took, and the boss, the points scored and the "
                     "vitality lost.";
    d.ships = [](int player) { return static_cast<int>(Ram8(Vitality(player))); };
    d.bombs = [](int) { return 0; };
    d.shows = {"The demonstrations only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the demonstrations of play, over and over.";
    d.showPart = [] { return Ram8(kGameOn) != 0 ? 1 : 0; };
    d.showBegun = [](const Machine &machine) { return CanStart(machine); };
    d.viewLayers = 0xF;
    shmup::Register(d);
    AddHook(HookAt(kEnemyTest), "BodySeen", BodySeen);
    AddHook(HookAt(kEnemyTest2), "BodySeen2", BodySeen);
    AddHook(HookAt(kShipTest), "ShotSeen", ShotSeen);
    AddHook(HookAt(kShipTest2), "ShotSeen2", ShotSeen);
    AddHook(HookAt(kSoundOut), "SoundOut", SoundOut);
}

} // namespace cps2recomp
