// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Captain Commando: the stage viewer (beat/beat.h). A stage is in parts, each with a camera of its own start (the tables at
// 0057F2) and a script (01C068) that says the column it ends at. The viewer begins a game at the part, unseen, and then
// gives the camera its moves in place of the routine that follows the players (01CC7A); the game draws the columns that
// come into the picture, as it does in play. It stops short of the part's end, where the game would go on to the next.
#include "beat.h"
#include "captcomm.h"
#include "lift.h"
#include "machine.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace captcomm;

    constexpr int kMove = 4; // (pixels a frame at most: the game draws one column of 16 a frame)

    struct Part {
        const char *name;
        uint8_t stage, area;
        int16_t from, to; // the camera across (to 0: it goes by itself)
        int16_t slope = 0, top = 0, bottom = 0, shift = 0; // a slope's first column, the camera's heights at its ends, how steep
    };
    constexpr Part kParts[] = {
        {"Stage 1", 0, 0, 0x100, 0x7FC, 0x380, 0x100, 0x80, 2},
        {"Stage 2, part 1", 1, 0, 0x100, 0x47C},       {"Stage 2, part 2 (boss)", 1, 1, 0x800, 0x9FC},
        {"Stage 3, part 1", 2, 0, 0x100, 0x67C},       {"Stage 3, part 2", 2, 1, 0xA00, 0xDFC},
        {"Stage 3, part 3 (boss)", 2, 2, 0, 0},        {"Stage 4, part 1", 3, 0, 0x100, 0x17C},
        {"Stage 4, part 2", 3, 1, 0x500, 0x5EC},       {"Stage 4, part 3", 3, 2, 0x900, 0xA7C},
        {"Stage 4, part 4", 3, 3, 0xE00, 0xF4C},       {"Stage 5, part 1", 4, 0, 0, 0},
        {"Stage 5, part 2 (boss)", 4, 1, 0, 0},        {"Stage 6, part 1", 5, 0, 0x100, 0x37C},
        {"Stage 6, part 2 (boss)", 5, 1, 0x700, 0xB74}, {"Stage 7, part 1", 6, 0, 0x100, 0x77C, 0x4D0, 0x600, 0x500, 1},
        {"Stage 7, part 2", 6, 1, 0xB00, 0xF7C},       {"Stage 7, part 3", 6, 2, 0, 0},
        {"Stage 7, part 4 (boss)", 6, 3, 0x1100, 0x11FC}, {"Stage 8, part 1", 7, 0, 0x100, 0x77C},
        {"Stage 8, part 2 (boss)", 7, 1, 0xB00, 0xC7C}, {"Stage 9, part 1", 8, 0, 0x100, 0x73C},
        {"Stage 9, part 2 (boss)", 8, 1, 0xB00, 0xBBC},
    };

    // (kept with the state: online play and run-ahead run frames again from it)
    struct View {
        int32_t x = -1;      // where the viewer has the camera (-1: the game has it)
        int32_t playing = 0; // frames the part has been played
    } g_view;

    // 01CC7A: the camera's move of this frame, after the players. While viewing, towards the viewer's place.
    bool CameraFollows(M68K &c) {
        if (g_view.x < 0 || !beat::StageViewer() || beat::Starting()) {
            return false;
        }
        const int x = static_cast<int16_t>(Ram16(kCameraX));
        const int move = std::clamp(g_view.x - x, -kMove, kMove);
        SetRam16(kCameraX, static_cast<uint16_t>(x + move));
        SetRam32(kCameraMove, static_cast<uint32_t>(move * 0x10000));
        // (the game goes down a slope only as the camera goes right, and never up again: both ways here. On the slope
        // itself, step 4, it takes the move's part off after this: 01C210)
        const Part &part = kParts[beat::ViewedStage()];
        const uint16_t step = Ram16(kCameraScript);
        if (part.slope != 0 && step >= 4) {
            const int down = std::max(x + move - part.slope, 0) * 0x10000 >> part.shift;
            const int y = std::max(part.top * 0x10000 - down, part.bottom * 0x10000);
            if (step == 4) {
                SetRam32(kCameraY, static_cast<uint32_t>(y + (move * 0x10000 >> part.shift)));
            } else {
                // (the background's camera goes by the move: 01D7E0)
                SetRam32(kCameraRise, static_cast<uint32_t>(y) - Ram32(kCameraY));
                SetRam32(kCameraY, static_cast<uint32_t>(y));
            }
        }
        Return(c);
        return true;
    }

    bool ToStage(Machine &machine, int stage, int32_t &frames) {
        const Part &want = kParts[stage];
        g_view.x = -1;
        if (Ram8(kGameTask) == 0 || Ram8(kRealGame) == 0 || Ram16(kStep) < 2) {
            g_view.playing = 0;
            if (machine.frame > 600 && Ram8(kCredits) == 0 && !(frames & 0x100)) {
                SetRam8(kCredits, 1);
            }
            machine.players[0] = (frames & 0x10) ? ((frames & 0x20) ? kStart : kPunch1) : 0;
            return false;
        }
        if (Ram16(kStep) != kStepPlay || Ram8(kStage) != want.stage || Ram8(kArea) != want.area) {
            g_view.playing = 0;
            machine.players[0] = (frames & 0x10) ? kPunch1 : 0;
            return false;
        }
        // (the entrance over: some stages bring the players down to the street first)
        if (want.to != 0 && Ram8(kCameraMode) != 2) {
            return false;
        }
        return ++g_view.playing > 60;
    }

    void View(Machine &, int, int x, int) {
        g_view.x = x;
        for (int n = 0; n < kPlayers; n++) {
            if (Ram8(Player(n) + kInPlay) != 0) {
                SetRam16(Player(n) + kHealth, kFullHealth);
            }
        }
        SetRam16(kClockFrames, 0x3C);
        SetRam8(kWaveBeaten, 1); // (the camera doesn't wait for the enemies)
    }
} // namespace

// A game the viewer begins: at its part (the stage in D0 too, which its set-up goes by)
void ViewerGameBegins(M68K &c) {
    const Part &want = kParts[beat::ViewedStage()];
    SetRam8(kStage, want.stage);
    SetRam8(kArea, want.area);
    c.d[0] = want.stage;
}

void ViewerState(Archive &ar) {
    ar.Pod(g_view);
}

void DescribeViewer(beat::Description &d) {
    AddHook(kCameraFollows, "CameraFollows", CameraFollows);
    for (const Part &part : kParts) {
        d.stages.push_back(part.name);
    }
    d.toStage = ToStage;
    d.stagePath = [](int stage, std::vector<beat::Description::Place> &way) {
        const Part &part = kParts[stage];
        if (part.to != 0) {
            way = {{part.from, -1}, {part.to, -1}};
        }
    };
    d.stageCamera = [](int &x, int &y) {
        x = static_cast<int16_t>(Ram16(kCameraX));
        y = static_cast<int16_t>(Ram16(kCameraY));
    };
    d.view = View;
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
}

} // namespace cps2recomp
