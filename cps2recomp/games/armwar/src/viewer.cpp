// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy and cps2recomp contributors. Part of cps2recomp.
//
// Armored Warriors: the stage viewer (the toolkit's beat/beat.h). A stage is a part of one of the seven (armwar.h,
// kStage: A5+1D0 the stage, 1D1 its part): the viewer begins a game at it, unseen, and then has the camera.
//
// The camera is a record at FF858A (kCamera): its place across at +14, up and down at +18. Each frame (015F2A, or
// 018D46) the part's own routine moves it (017A4C: after the players, kept between the limits across at +0E and +0A,
// 017872), then the scroll screens' new columns and rows are drawn from where it is (015F42). While viewing, the
// viewer's place is put in between the two (CameraSet), and the limits taken round it: the part's script moves them
// as its waves come and go. How far a part goes is where its limits begin, from a table by stage and part (FBD16, read
// at 003B78: left, top, right, bottom, then where the camera begins). A part whose right limit is 7FFF (it moves by
// itself) or not past its left (it goes up and down) is left to the game's camera.
//
// The game draws a scroll screen's columns and rows one at a time as its camera crosses them, and none on the left in
// a part it never scrolls back in (+25); its camera's height is its own, and can jump. While viewing, the screen is
// drawn whole each frame (015ED0, as a part begins). Some parts' maps end within the picture at the top or bottom,
// under the panels in play: black there.
//
// The players are not pushed along by the camera's edges (017602-017824: they would walk out at the part's end), and
// the part's end (00CE9A, its script's or its last wave's) does not move the game on. They are kept out of harm and
// the clock still; the viewer shows no objects, so nobody is seen. Stage 1's first part (0) is the landing, a scripted
// opening that always goes on to the town: not one of the viewer's.
//
// The model viewer: a mech by itself on one of those parts (or on white or black). The mech chosen is put in as the
// game begins (019AB6 copies the first player's from the select's cursor, A5+15DA, to its record's +D2). A player's animations are a table of word
// offsets (+DC: from 12B8B8 by the mech, +D2, and its arms and legs, +D3 and +D4: the viewer's are the ones a mech
// starts with, 0 and 0), one for each move the game asks for (+D0, against +D1 the one playing: 025F1A). A frame is
// 26 bytes, stepped at 005BD4 into the record: its picture (+A, to +48), what else goes with it (+0, +4, +8, +C,
// +10, +14) and its time (+18, to +4C: the low byte frames, the top bit: the next word is where it goes on, from
// there); the frame playing is +30. The record is drawn at 00E1F0 (its picture, from 233262 by +48), its objects
// written from A4 on.
#include "armwar.h"
#include "beat.h"
#include "hook_calls.h"

#include <set>
#include <utility>

namespace cps2recomp {

namespace {
    using namespace armwar;

    constexpr uint32_t kCamera = 0xFF858A, kCameraX = kCamera + 0x14, kNoBack = 0x25, kLeft = 0x0E, kRight = 0x0A;
    constexpr uint32_t kLimits = 0x0FBD16; // (a long for each stage: a long for each part, at its words)

    struct Part {
        const char *name;
        uint8_t stage, part;
    };
    constexpr Part kParts[] = {
        {"Stage 1 (1)", 0, 1}, {"Stage 1 (2)", 0, 2}, {"Stage 2 (1)", 1, 0}, {"Stage 2 (2)", 1, 1},
        {"Stage 2 (3)", 1, 2}, {"Stage 3 (1)", 2, 0}, {"Stage 3 (2)", 2, 1}, {"Stage 3 (3)", 2, 2}, {"Stage 4 (1)", 3, 0},
        {"Stage 4 (2)", 3, 1}, {"Stage 4 (3)", 3, 2}, {"Stage 5 (1)", 4, 0}, {"Stage 5 (2)", 4, 1}, {"Stage 6 (1)", 5, 0},
        {"Stage 6 (2)", 5, 1}, {"Stage 6 (3)", 5, 2}, {"Stage 6 (4)", 5, 3}, {"Stage 7", 6, 0},
    };
    constexpr int kBootFrames = 420;
    constexpr int kOwnWay = 1800;

    int32_t g_x = -1;    // where the viewer has the camera (-1: not viewing, or the game's own camera)
    bool g_viewing = false;
    int32_t g_there = 0; // frames the game has been at the wanted part with the camera still
    uint16_t g_lastX = 0;

    uint16_t Word(uint32_t address) {
        const uint8_t *p = Program(address);
        return static_cast<uint16_t>((p[0] << 8) | p[1]);
    }
    uint32_t Long(uint32_t address) {
        return (static_cast<uint32_t>(Word(address)) << 16) | Word(address + 2);
    }
    // The part's limits across
    void Limits(int n, int &left, int &right) {
        const uint32_t part = Long(Long(kLimits + kParts[n].stage * 4) + kParts[n].part * 4);
        left = Word(part);
        right = Word(part + 4);
    }
    bool OwnCamera(int n) {
        int left, right;
        Limits(n, left, right);
        return right == 0x7FFF || right <= left;
    }

    // 015F2E and 018D4A: the camera's frame, after its part's routine has moved it (017A4C) and before the scroll
    // screens' new columns and rows are drawn from where it is (015F42): put where the viewer has it. A part the game
    // never scrolls back in has +25 set, and its left columns are not drawn (015F7C): while viewing they are.
    bool CameraSet(M68K &c) {
        if (g_x < 0 || !beat::StageViewer() || (c.a[0] & 0xFFFFFF) != kCamera) {
            return false;
        }
        SetRam16(kCameraX, static_cast<uint16_t>(g_x));
        SetRam8(kCamera + kNoBack, 0);
        // (and its limits, which the part's script moves as its waves come and go, round it)
        if (static_cast<int16_t>(Ram16(kCamera + kLeft)) > g_x) {
            SetRam16(kCamera + kLeft, static_cast<uint16_t>(g_x));
        }
        if (static_cast<int16_t>(Ram16(kCamera + kRight)) < g_x) {
            SetRam16(kCamera + kRight, static_cast<uint16_t>(g_x));
        }
        CallKeeping(c, 0x015ED0);
        return false;
    }

    // 017602-017824: each player kept in the picture across (four, +14) and up and down (four, +1C), pushed by the
    // camera's edges. While viewing they are left where they are: pushed along, a player would walk out of the part
    // at its end, and the game would go on to the next.
    bool PlayerKept(M68K &c) {
        if (g_x < 0 || !beat::StageViewer()) {
            return false;
        }
        Return(c);
        return true;
    }

    // 00CE9A: the part is over (its script's end, or its last wave beaten): on to the next part (the game's mode 0E)
    // or stage (10). While viewing the part goes on: some end by themselves, after a while or when the camera gets to
    // their end.
    bool PartOver(M68K &c) {
        if (!g_viewing || !beat::Viewing()) {
            return false;
        }
        Return(c);
        return true;
    }

    // --- the model viewer ---
    constexpr const char *kMechs[] = {"Blodia", "Reptos", "Guldin", "Fordy"};
    constexpr uint32_t kTables = 0x12B8B8;  // (a long for each mech: a long for each arms, a long for each legs)
    constexpr uint32_t kPictures = 0x233262; // (a long for each two of +48)
    constexpr uint32_t kFrameBytes = 0x1A, kTimeAt = 0x18;
    constexpr uint32_t kFrame = 0x30, kPlaying = 0xD1, kX = 0x14, kCameraXAt = 0x59E;

    // The first table of a mech's (arms 0, legs 0), and how many it has (to the next, legs 1's)
    uint32_t Animations(int mech, uint32_t &count) {
        const uint32_t legs = Long(Long(kTables + 4 * static_cast<uint32_t>(mech)));
        const uint32_t table = Long(legs);
        count = (Long(legs + 4) - table) / 2;
        return table;
    }
    bool IsFrame(uint32_t frame) {
        if ((frame & 1) || frame < 0x100000 || frame >= 0x200000) {
            return false;
        }
        const uint32_t picture = Word(frame + 0x0A);
        if (picture & 1) {
            return false;
        }
        const uint32_t at = Long(kPictures + picture * 2);
        return picture * 2 < Long(kPictures) - kPictures && at >= 0x200000 && at < 0x400000 && !(at & 1);
    }
    uint32_t NextFrame(uint32_t frame) {
        const uint32_t after = frame + kFrameBytes;
        return Word(frame + kTimeAt) & 0x8000 ? after + static_cast<uint32_t>(static_cast<int16_t>(Word(after))) : after;
    }
    bool IsAnimation(uint32_t frame) {
        for (int n = 0; n < 64; n++) {
            if (!IsFrame(frame)) {
                return false;
            }
            const uint32_t next = NextFrame(frame);
            if (next == frame || (Word(frame + kTimeAt) & 0x8000)) {
                return true;
            }
            frame = next;
        }
        return true;
    }

    // A frame put on the first player as 005BEE puts one in, its time kept high so that the game's own stepping
    // (005BE4) never comes round; 0: back to the game's, which starts the move it wants again
    void ShowFrame(uint32_t frame) {
        const uint32_t p = Player(0);
        if (!frame) {
            SetRam8(p + kPlaying, 0xFF);
            SetRam8(p + 0x4D, 1);
            return;
        }
        SetRam32(p + 0x40, Long(frame));
        SetRam32(p + 0x44, Long(frame + 4));
        SetRam16(p + 0xA4, Word(frame + 8));
        SetRam16(p + 0x48, Word(frame + 0x0A));
        SetRam32(p + 0xB0, Long(frame + 0x0C));
        SetRam32(p + 0xB4, Long(frame + 0x10));
        SetRam32(p + 0xB8, Long(frame + 0x14));
        SetRam8(p + 0x4C, static_cast<uint8_t>((Word(frame + kTimeAt) >> 8) & 0x0F));
        SetRam8(p + 0x4D, 0x7F);
        SetRam32(p + kFrame, NextFrame(frame));
    }

    // The first player's objects, as 00E1F0 writes them (from A4 on, to where it is at 00ED16, after the picture):
    // of this frame and the two before (the list is shown a frame or two after it is written)
    std::set<std::pair<uint16_t, uint16_t>> g_drawn[3];
    uint32_t g_drawFrom = 0;
    bool DrawStart(M68K &c) {
        g_drawFrom = beat::ModelViewer() && (c.a[0] & 0xFFFFFF) == Player(0) ? c.a[4] : 0;
        return false;
    }
    bool DrawEnd(M68K &c) {
        if (g_drawFrom) {
            for (uint32_t at = g_drawFrom; at < c.a[4] && at < g_drawFrom + 0x200; at += 8) {
                g_drawn[0].insert({c.bus.Read16(at + 4), c.bus.Read16(at + 6)});
            }
        }
        g_drawFrom = 0;
        return false;
    }

    // 019AA6 (the mechs put in from the select): the first player's cursor on the model viewer's
    bool MechChosen(M68K &) {
        if (beat::ModelViewer()) {
            SetRam8(kVars + 0x15DA, static_cast<uint8_t>(beat::ViewedCharacter()));
        }
        return false;
    }

    bool ToStage(Machine &machine, int stage, int32_t &frames) {
        const Part &part = kParts[stage];
        if (Ram8(kGameOn) == 0) {
            g_there = 0;
            if (machine.frame > kBootFrames && Ram8(kCredits) == 0 && frames < 3000) {
                SetRam8(kCredits, 1);
            }
            machine.players[0] = (frames & 4) ? kStart : 0;
            return false;
        }
        if ((Ram8(Player(0) + kInPlay) & 1) == 0) {
            machine.players[0] = (frames & 4) ? kPunch1 : 0; // (the mech chosen: the first offered)
            return false;
        }
        machine.players[0] = 0;
        if (Ram8(kStage) != part.stage || Ram8(kStage + 1) != part.part) {
            g_there = 0;
            return false;
        }
        // (there once the part's opening is over: the camera still a while)
        const uint16_t x = Ram16(kCameraX);
        g_there = x == g_lastX ? g_there + 1 : 0;
        g_lastX = x;
        return g_there > 120;
    }

    void View(Machine &, int stage, int x, int) {
        g_x = beat::StageViewer() && OwnCamera(stage) ? -1 : x;
        g_viewing = true;
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t p = Player(n);
            if ((Ram8(p + kInPlay) & 1) != 0 && static_cast<int16_t>(Ram16(p + kHealth)) > 0) {
                SetRam16(p + kHealth, Ram16(p + kHealthMost));
            }
        }
        SetRam8(kClockFrames, 0);
    }
} // namespace

// The stage and part a game the viewer begins starts at (false: not the viewer's)
bool ViewerPart(uint8_t &stage, uint8_t &part) {
    if (!beat::Viewing()) {
        return false;
    }
    stage = kParts[beat::ViewedStage()].stage;
    part = kParts[beat::ViewedStage()].part;
    return true;
}

void ViewerFrame(Machine &) {
    if (!beat::Viewing() || beat::Starting()) {
        g_x = -1;
        g_viewing = false;
    }
    g_drawn[2] = std::move(g_drawn[1]);
    g_drawn[1] = std::move(g_drawn[0]);
    g_drawn[0].clear();
}

void DescribeViewer(beat::Description &d) {
    for (const Part &part : kParts) {
        d.stages.push_back(part.name);
    }
    d.toStage = ToStage;
    // (a part with the game's own camera: a way of kOwnWay pixels from where it begins, which the camera does not
    // follow, so that Infinite goes on from it as from the others, after about half a minute at medium speed)
    d.stagePath = [](int stage, std::vector<beat::Description::Place> &path) {
        int left, right;
        Limits(stage, left, right);
        path = OwnCamera(stage) ? std::vector<beat::Description::Place>{{left, -1}, {left + kOwnWay, -1}}
                                : std::vector<beat::Description::Place>{{left, -1}, {right, -1}};
    };
    d.stageCamera = [](int &x, int &y) {
        x = Ram16(kCameraX);
        y = -1;
    };
    d.view = View;
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
    for (const char *mech : kMechs) {
        d.characters.push_back(mech);
    }
    // (one list: each move's animation once, in the table's order)
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) {
        uint32_t count = 0;
        const uint32_t table = Animations(character, count);
        std::vector<uint32_t> list;
        std::set<uint32_t> seen;
        for (uint32_t n = 0; n < count; n++) {
            const uint32_t start = table + Word(table + 2 * n);
            if (seen.insert(start).second && IsAnimation(start)) {
                list.push_back(start);
            }
        }
        lists.push_back(std::move(list));
    };
    d.frameTime = [](uint32_t frame) { return std::max<int>(Word(frame + kTimeAt) & 0xFF, 1); };
    d.nextFrame = NextFrame;
    d.isFrame = IsFrame;
    d.showFrame = ShowFrame;
    d.characterObject = [](uint32_t tile, uint16_t attributes) {
        const std::pair<uint16_t, uint16_t> entry = {static_cast<uint16_t>(tile), attributes};
        return g_drawn[0].count(entry) + g_drawn[1].count(entry) + g_drawn[2].count(entry) > 0;
    };
    // (across: the record's place less the camera's, A5+59E; its feet found from its picture)
    d.standing = [](int &x, int &y) {
        x = static_cast<int16_t>(Ram16(Player(0) + kX) - Ram16(kVars + kCameraXAt));
        y = -1;
    };
    d.centre = [] {
        SetRam16(Player(0) + kX, static_cast<uint16_t>(Ram16(kVars + kCameraXAt) + Video::kWidth / 2));
    };
    AddHook(0x00E1F0, "DrawStart", DrawStart);
    AddHook(0x00ED16, "DrawEnd", DrawEnd);
    AddHook(0x019AA6, "MechChosen", MechChosen);
    AddHook(0x015F2E, "CameraSet", CameraSet);
    AddHook(0x018D4A, "CameraSetToo", CameraSet);
    AddHook(0x00CE9A, "PartOver", PartOver);
    // (each its own line: the build finds the hooks in the sources by their addresses)
    AddHook(0x017602, "PlayerKept", PlayerKept);
    AddHook(0x017650, "PlayerKept", PlayerKept);
    AddHook(0x01769E, "PlayerKept", PlayerKept);
    AddHook(0x0176EC, "PlayerKept", PlayerKept);
    AddHook(0x01773A, "PlayerKept", PlayerKept);
    AddHook(0x017788, "PlayerKept", PlayerKept);
    AddHook(0x0177D6, "PlayerKept", PlayerKept);
    AddHook(0x017824, "PlayerKept", PlayerKept);
}

} // namespace cps2recomp
