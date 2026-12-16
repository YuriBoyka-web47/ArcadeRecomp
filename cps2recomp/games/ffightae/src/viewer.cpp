// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy and cps2recomp contributors. Part of cps2recomp.
//
// Final Fight Anniversary Edition: the stage viewer (beat/beat.h), Final Fight's (games/ffight/src/viewer.cpp): AE's
// stages, areas and camera are Final Fight's.
#include "beat.h"
#include "ffightae.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace ffightae;

    struct StageInfo {
        const char *name;
        uint8_t stage;
        uint8_t area;
        uint8_t progression;
        uint8_t bonus;
        std::vector<beat::Description::Place> way;
    };

    // Each area's way: the camera from its least to its most, as the game's own tables have them (06278E by stage, 8
    // bytes an area: the least X, A5+438, the most, A5+436, then the least and most Y, A5+43C and A5+43A; 062872 the
    // camera's start, the Y of 6-2 and 6-3's). The camera is the stage map's, not the area's: the areas after a stage's
    // first begin far along it (6-3 at 9984), and Final Fight's ways from 0 showed other parts of the map. 4-2 goes up
    // (its X stays at 3328); 3-2 and Bonus 1 are a screen each.
    const StageInfo kViewed[] = {
        {"1-1 Slum (Street)", 0, 0, 0, 0, {{96, 0}, {1008, 0}}},
        {"1-2 Slum (Subway Entrance)", 0, 1, 0, 0, {{1616, 0}, {1840, 0}}},
        {"1-3 Slum (Boss: Damnd)", 0, 2, 0, 0, {{2304, 0}, {2816, 0}}},
        {"2-1 Subway (Train)", 1, 0, 1, 0, {{0, 0}, {896, 0}}},
        {"2-2 Subway (Alley)", 1, 1, 1, 0, {{1280, 0}, {3296, 0}}},
        {"2-3 Subway (Park)", 1, 2, 1, 0, {{3840, 0}, {4224, 0}}},
        {"2-4 Subway (Boss: Sodom)", 1, 3, 1, 0, {{4608, 0}, {4992, 0}}},
        {"Bonus 1: Smash the Car", 6, 0, 2, 1, {{0, 0}}},
        {"3-1 West Side (Street)", 2, 0, 3, 0, {{0, 0}, {1872, 0}}},
        {"3-2 West Side (Bar)", 2, 1, 3, 0, {{3840, 0}}},
        {"3-3 West Side (Boss: Edi.E)", 2, 2, 3, 0, {{1792, 0}, {3456, 0}}},
        {"4-1 Industrial Area", 3, 0, 4, 0, {{0, 0}, {2880, 0}}},
        {"4-2 Industrial Area (Boss: Rolento)", 3, 1, 4, 0, {{3328, 0}, {3328, 2816}}},
        {"Bonus 2: Break the Glass", 7, 0, 5, 1, {{0, 0}, {640, 0}}},
        {"5-1 Bay Area (Boss: Abigail)", 4, 0, 6, 0, {{0, 0}, {8832, 0}}},
        {"6-1 Up Town (Hotel)", 5, 0, 7, 0, {{0, 0}, {1536, 0}}},
        {"6-2 Up Town (Elevator)", 5, 1, 7, 0, {{5120, 2048}, {9456, 2048}}},
        {"6-3 Up Town (Boss: Belger)", 5, 2, 7, 0, {{9984, 2048}, {12864, 2048}}},
    };

    int g_x = -1;
    int g_y = -1;
    int g_playing = 0;

    bool StandStill(M68K &c) {
        if (!beat::Viewing() || beat::Starting()) {
            return false;
        }
        Return(c);
        return true;
    }

    bool ToStage(Machine &machine, int stage, int32_t &frames) {
        const StageInfo &want = kViewed[stage];
        if (Ram16(kStep) == 0) {
            g_playing = 0;
            if (Ram16(kShow) >= kShowStory1 && Ram8(kCredits) == 0 && frames < 2000 && !(frames & 0x100)) {
                SetRam8(kCredits, 1);
            }
            machine.players[0] = (frames & 4) ? ((frames & 8) ? kStart : kPunch1) : 0;
            return false;
        }
        const uint16_t step = Ram16(kStep);
        if ((step != 6 && step != 0xE) || Ram8(kStage) != want.stage || Ram8(kArea) != want.area) {
            g_playing = 0;
            return false;
        }
        return ++g_playing > 60;
    }

    void View(Machine &, int, int x, int y) {
        g_x = x;
        g_y = y;
        if (beat::StageViewer() && g_x >= 0) {
            SetRam16(kCameraX, static_cast<uint16_t>(g_x));
            if (g_y >= 0) {
                SetRam16(kCameraY, static_cast<uint16_t>(g_y));
            }
        }
    }
} // namespace

bool ViewerGameBegins() {
    const StageInfo &want = kViewed[beat::ViewedStage()];
    SetRam8(kStage, want.stage);
    SetRam8(kArea, want.area);
    SetRam8(kProgression, want.progression);
    SetRam8(kBonusFlag, want.bonus);
    return false;
}

void DescribeViewer(beat::Description &d) {
    AddHook(kEnemyPool, "StandStillEnemies", StandStill);
    AddHook(kItemPool, "StandStillItems", StandStill);

    for (const StageInfo &s : kViewed) {
        d.stages.push_back(s.name);
    }
    d.toStage = ToStage;
    d.stagePath = [](int stage, std::vector<beat::Description::Place> &way) { way = kViewed[stage].way; };
    d.stageCamera = [](int &x, int &y) {
        x = static_cast<int16_t>(Ram16(kCameraX));
        y = static_cast<int16_t>(Ram16(kCameraY));
    };
    d.view = View;
    d.viewLayers = 0xD;
}

} // namespace cps2recomp
