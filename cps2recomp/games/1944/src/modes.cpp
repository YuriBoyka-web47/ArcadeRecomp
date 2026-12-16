// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 1944: the menu's "Alternative modes" and training mode (the toolkit's shmup/shmup.h): what they need of the game.
//
// A mode gets into a game the way a player does: a credit, Start, and the stage begins. The stage it begins at is put in
// as the game begins (game.cpp).
#include "loopmaster.h"
#include "shmup.h"
#include "state.h"

namespace cps2recomp {

bool InGame() {
    using namespace loopmaster;
    return Ram8(kStep) == kStepGame && !(Ram16(kOut) & kDemo);
}

bool PlayerIn(int n) {
    using namespace loopmaster;
    return InGame() && Ram16(Player(n) + kPlayerIn) != 0;
}

namespace {
    using namespace loopmaster;

    bool Playing() {
        return PlayerIn(0) || PlayerIn(1);
    }

    bool ToPlay(Machine &, const shmup::Begin &, int32_t) {
        return Playing();
    }

    // The stage's own boss is on the field (loopmaster.h): from its coming to the stage's end
    bool BossOn() {
        return Playing() && (Ram8(kEvents) & (kEventBoss | kEventMiddle)) == kEventBoss;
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
// The cheats work in the board's own game and in training mode; the other modes leave them out (their scores are kept)
bool CheatsWork() {
    return !ChoicesLeftOut() || shmup::Practice();
}
// The plane is out of harm: the cheat, or a mode running the game unseen
bool InvincibleForced() {
    return (FeatureOn("invincible") && CheatsWork()) || shmup::Protected();
}


namespace {
    using namespace loopmaster;
    // --- the hit boxes ---
    // The game's places: across (X, word at +4 of an object) and up (Y, +A); the picture's: kAcross + X and kUp - Y.
    // The player is a point; each enemy shot and body is a box around its place (the words at +16 right, +18 left, +1A up,
    // +1C down), tested by the object's own task each frame (the routines at the hooks below), which is where they are read.
    constexpr int kAcross = 0, kUp = 224;
    int Signed(uint32_t address) {
        return static_cast<int16_t>(Ram16(address));
    }
    struct Seen {
        std::vector<HudBox> bodies, points, ships, shots;
        uint64_t frame = 0;
    } g_seen;
    uint64_t g_frame = 0;

    HudBox PictureBox(int left, int right, int low, int high, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
        return {kAcross + left, kUp - high, right - left, high - low, r, g, b, a};
    }

    void Gather(std::vector<HudBox> &into, uint32_t object, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
        const int x = Signed(object + 4), y = Signed(object + 0xA);
        into.push_back(PictureBox(x - Signed(object + 0x18), x + Signed(object + 0x16), y - Signed(object + 0x1C), y + Signed(object + 0x1A), r, g, b, a));
    }
    void NewFrame() {
        if (g_seen.frame != g_frame) {
            g_seen.frame = g_frame;
            g_seen.bodies.clear();
            g_seen.points.clear();
            g_seen.ships.clear();
            g_seen.shots.clear();
        }
    }
    // An enemy shot's or an enemy's own test of its box against the planes (904A, 90F8, 92CE): the box the plane is tested in
    bool ShotTest(M68K &c) {
        const uint32_t object = c.a[6] & 0xFFFFFF;
        if (Ram16(0x92C002) & 0xC) {
            return false;
        }
        NewFrame();
        Gather(g_seen.bodies, object, 0, 0, 0, 0);
        return false;
    }
    // A plane's test of its box against the enemy shots (9232)
    bool BodyTest(M68K &c) {
        NewFrame();
        Gather(g_seen.bodies, c.a[6] & 0xFFFFFF, 0, 0, 0, 0);
        return false;
    }
    // A big enemy's parts (E6CC walks the list at +30 of the enemy; each entry points at a record whose +4 is the part's object)
    bool PartTest(M68K &c) {
        const uint32_t record = Ram32(c.a[2] & 0xFFFFFF);
        const uint32_t part = Ram32((record & 0xFFFFFF) + 4) & 0xFFFFFF;
        NewFrame();
        Gather(g_seen.bodies, part, 0, 0, 0, 0);
        return false;
    }
    bool ShipTest(M68K &c) {
        const uint32_t object = c.a[6] & 0xFFFFFF;
        NewFrame();
        Gather(g_seen.ships, object, 0, 0, 0, 0);
        if (g_seen.shots.empty()) {
            // (the list of enemy shots the plane's box is tested against, as it is now)
            for (uint32_t entry = 0x92A3EE; entry < 0x92A3EE + 0x20 * 0x40; entry += 0x40) {
                if (Ram16(entry) & 0x8000) {
                    const int x = kAcross + Signed(entry + 4), y = kUp - Signed(entry + 0xA);
                    g_seen.shots.push_back({x - 2, y - 2, 5, 5, 0, 0, 0, 255});
                    g_seen.shots.push_back({x - 1, y - 1, 3, 3, 255, 255, 0, 255});
                }
            }
        }
        return false;
    }

    // The enemies a plane's shots are tested against (96F2): two lists of records of 0x80 bytes, as the table at 121994 gives
    // them for the stage's phase (the word at 92C002): in each record bit 15 of the first word is "in use", bit 12 leaves it out,
    // and bit 8 says it has a box of its own, in the game's places (words at +16 right, +18 left, +1A up, +1C down)
    void ListBoxes(std::vector<HudBox> &bodies, std::vector<HudBox> &points) {
        const uint8_t *table = Program(0x121994 + ((Ram16(0x92C002) & 0xC) << 2));
        if (!table) {
            return;
        }
        for (int pass = 0; pass < 2; pass++) {
            const uint8_t *e = table + pass * 8;
            const int count = static_cast<int16_t>((e[0] << 24 | e[1] << 16 | e[2] << 8 | e[3]) & 0xFFFF) + 1;
            const uint32_t base = (e[4] << 24 | e[5] << 16 | e[6] << 8 | e[7]) & 0xFFFFFF;
            for (int k = 0; k < count && k < 64; k++) {
                const uint32_t record = base + 0x80 * k;
                const uint16_t flags = Ram16(record);
                if (!(flags & 0x8000)) {
                    continue;
                }
                if (flags & 0x0100) {
                    bodies.push_back({kAcross + Signed(record + 0x18), kUp - Signed(record + 0x1A),
                                             Signed(record + 0x16) - Signed(record + 0x18), Signed(record + 0x1A) - Signed(record + 0x1C), 0, 0, 0, 0});
                } else if (!(flags & 0x1000)) {
                    points.push_back({kAcross + Signed(record + 4) - 2, kUp - Signed(record + 0xA) - 2, 5, 5, 0, 0, 0, 0});
                }
            }
        }
    }

    // The enemies that are hit at a point: each puts its place in the grids the planes' shots (boxes) are tested against, every
    // frame (8EFA, 8F9E)
    bool BodyPoint(M68K &c, bool on) {
        if (!on) {
            return false;
        }
        const uint32_t object = c.a[6] & 0xFFFFFF;
        const int x = Signed(object + 4), y = Signed(object + 0xA);
        if (x > 0 && y > 0) {
            NewFrame();
            g_seen.points.push_back({kAcross + x - 2, kUp - y - 2, 5, 5, 0, 0, 0, 0});
        }
        return false;
    }
    bool BodyPointA(M68K &c) { return BodyPoint(c, Ram8(0x92C003) & 4); }
    bool BodyPointB(M68K &c) { return BodyPoint(c, (Ram16(0x92C002) & 0xC) == 8); }

    void ShipBoxes(std::vector<HudBox> &boxes) {
        if (!InGame()) {
            return;
        }
        // (the box the enemy shots are tested in, bright green in a black edge; and the point enemies' bodies and pickups are
        // tested against, a white dot)
        if (g_seen.frame + 1 >= g_frame) {
            for (HudBox box : g_seen.ships) {
                boxes.push_back({box.x - 1, box.y - 1, box.width + 2, box.height + 2, 0, 0, 0, 255});
                boxes.push_back({box.x, box.y, box.width, box.height, 0, 255, 0, 255});
            }
        }
        for (int n = 0; n < 2; n++) {
            const uint32_t object = 0x92267E + 0x100 * n;
            if ((Ram16(object) & 0x8000) && !(Ram16(object) & 0x0800)) {
                boxes.push_back({kAcross + Signed(object + 4) - 1, kUp - Signed(object + 0xA) - 1, 3, 3, 255, 255, 255, 255});
            }
        }
    }
    void Shown(const std::vector<HudBox> &seen, uint8_t r, uint8_t g, uint8_t b, uint8_t a, std::vector<HudBox> &boxes) {
        if (g_seen.frame + 1 >= g_frame) {
            for (HudBox box : seen) {
                box.r = r;
                box.g = g;
                box.b = b;
                box.fill = a;
                boxes.push_back(box);
            }
        }
    }
    // The enemy shots: points, in the list at 92A3EE (32 of 0x40 bytes; bit 15 of an entry's first word: in use)
    void ShotBoxes(std::vector<HudBox> &boxes) {
        if (g_seen.frame + 1 >= g_frame) {
            boxes.insert(boxes.end(), g_seen.shots.begin(), g_seen.shots.end());
        }
    }
    void BodyBoxes(std::vector<HudBox> &boxes) {
        std::vector<HudBox> listBodies, listPoints;
        if (InGame()) {
            ListBoxes(listBodies, listPoints);
        }
        for (HudBox box : listBodies) {
            box.r = 255;
            box.g = 140;
            box.b = 0;
            box.fill = 40;
            boxes.push_back(box);
        }
        for (const HudBox &dot : listPoints) {
            boxes.push_back({dot.x - 1, dot.y - 1, 7, 7, 0, 0, 0, 255});
            boxes.push_back({dot.x, dot.y, 5, 5, 255, 140, 0, 255});
        }
        Shown(g_seen.bodies, 255, 140, 0, 40, boxes);
        // (the enemies hit at a point: a dot, in a black edge)
        if (g_seen.frame + 1 >= g_frame) {
            for (const HudBox &dot : g_seen.points) {
                boxes.push_back({dot.x - 1, dot.y - 1, 7, 7, 0, 0, 0, 255});
                boxes.push_back({dot.x, dot.y, 5, 5, 255, 140, 0, 255});
            }
        }
    }
} // namespace

void ModesBeforeFrame(Machine &machine) {
    g_frame++;
    shmup::BeforeFrame(machine);
}
void ModesFrame(Machine &machine) {
    shmup::Frame(machine);
}
void ModesState(Archive &ar) {
    shmup::State(ar);
}

void RegisterModes() {
    shmup::Description d;
    d.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7", "Stage 8",
                "Stage 9", "Stage 10", "Stage 11", "Stage 12", "Stage 13", "Stage 14", "Stage 15", "Stage 16"};
    d.canStart = [](const Machine &) { return Ram8(kStep) >= kStepShow && Ram8(kTestMenu) == 0; };
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.toPlay = ToPlay;
    d.inGame = InGame;
    d.playing = Playing;
    d.stage = [] { return static_cast<int>(Ram16(kStage)); };
    d.bossOn = BossOn;
    d.score = [](int player) {
        const uint32_t at = player == 0 ? kScore1 : kScore2;
        uint64_t value = 0;
        for (uint32_t k = 0; k < 4; k++) {
            const uint8_t b = Ram8(at + k);
            value = value * 100 + (b >> 4) * 10 + (b & 0xF);
        }
        return value;
    };
    d.setBombs = [](int player, int bombs) { SetRam16(Player(player) + kPlayerBombs, static_cast<uint16_t>(bombs)); };
    d.maxBombs = kMostBombs;
    d.bombs = [](int player) { return static_cast<int>(Ram16(Player(player) + kPlayerBombs)); };
    d.summaryWords = "When the boss comes and at a stage's end: how long the way to the boss took, and the boss, the points scored and the bombs used.";
    d.shows = {"The demonstrations only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the demonstrations of play, over and over.";
    d.showPart = [] { return (Ram16(kOut) & kDemo) ? 1 : 0; };
    d.showBegun = [](const Machine &) { return Ram8(kStep) >= kStepShow; };
    d.shipBoxes = ShipBoxes;
    d.bodyBoxes = BodyBoxes;
    d.shotBoxes = ShotBoxes;
    AddHook(HookAt(0x904A), "ShotTest1", ShotTest);
    AddHook(HookAt(0x90F8), "ShotTest2", ShotTest);
    AddHook(HookAt(0x92CE), "ShotTest3", ShotTest);
    AddHook(HookAt(0x9232), "ShipTest", ShipTest);
    AddHook(HookAt(0xE6CC), "PartTest", PartTest);
    AddHook(HookAt(0x939E), "BodyTest2", BodyTest);
    AddHook(HookAt(0x942A), "BodyTest3", BodyTest);
    AddHook(HookAt(0x98E0), "BodyTest4", BodyTest);
    AddHook(HookAt(0x9B4A), "BodyTest5", BodyTest);
    AddHook(HookAt(0x95FA), "BodyTest6", BodyTest);
    AddHook(HookAt(0x9644), "BodyTest7", BodyTest);
    AddHook(HookAt(0x8EFA), "BodyPoint1", BodyPointA);
    AddHook(HookAt(0x8F9E), "BodyPoint2", BodyPointB);
    d.viewLayers = kStageLayers;
    shmup::Register(d);
}

} // namespace cps2recomp
