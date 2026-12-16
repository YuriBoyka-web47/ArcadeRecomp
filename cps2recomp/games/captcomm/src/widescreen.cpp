// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Captain Commando: widescreen, 64 columns more on each side. Only what is shown changes: the players, the enemies and
// the camera keep the board's bounds. The game itself keeps and draws its objects that far beyond the screen (003202,
// 003236, 00326E: from -40 to 1C0), and its scenery is there too, but for a stage's two ends, which are not painted
// further than the board shows: there the picture is moved over by the columns missing.
#include "captcomm.h"
#include "beat.h"
#include "game.h"
#include "machine.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace captcomm;

    constexpr int kSide = Video::kWideSide;
    int g_shift = 0; // worked out from the board before every frame, frames run again among them

    // A stage is on: a game's, or one of the attract show's fights (its other screens are painted for 4:3)
    bool StageShown() {
        return Ram8(kGameTask) != 0 && Ram16(kStep) >= 4 && Ram16(kStep) <= kStepPlay;
    }

    // Whether the ground (the scroll screen of 16-pixel tiles) has nothing painted in the column at this x
    bool Empty(const Machine &m, int x) {
        const unsigned base = (m.cpsA[2] << 8) & 0x3C000;
        const int column = (static_cast<uint16_t>(x + m.cpsA[8]) / 16) & 63;
        const int top = Video::kFirstLine + m.cpsA[9];
        for (int y = 0; y < Video::kHeight; y += 16) {
            const int row = (static_cast<uint16_t>(top + y) / 16) & 63;
            const uint8_t *at = &m.videoRam[base + 4 * ((row % 16) + column * 16 + (row / 16) * 1024)];
            const int code = at[0] << 8 | at[1];
            if (code != 0x7FC6 && code != 0x7FC8 && (code != 0x6800 || at[2] || at[3])) {
                return false;
            }
        }
        return true;
    }

    int EmptySide(const Machine &m, bool right) {
        int n = 0;
        while (n < kSide) {
            const int x = right ? Video::kFirstColumn + Video::kWidth + kSide - 1 - n : Video::kFirstColumn - kSide + n;
            if (!Empty(m, x)) {
                break;
            }
            const int in = (x + m.cpsA[8]) & 15; // (on to the next tile)
            n += right ? in + 1 : 16 - in;
        }
        return std::min(n, kSide);
    }
} // namespace

void WideFrame(Machine &machine) {
    auto &wide = machine.video.wide;
    wide.side = FeatureOn("widescreen") && StageShown() ? kSide : 0;
    g_shift = wide.side ? EmptySide(machine, false) - EmptySide(machine, true) : 0;
    wide.scroll[1] = wide.scroll[2] = -g_shift;
    wide.object = wide.side ? +[](uint32_t, uint16_t, int) { return g_shift; } : nullptr; // (+: a pointer, which GCC wants here)
    wide.signedCps1X = wide.side != 0;
}

void RegisterWide() {
    Game &g = TheGame();
    g.features.push_back({"widescreen", "Display", "Widescreen", "Stages are shown in 16:9, with more of the street on each side.",
                          kFeatureFirstPage});
    g.widestPicture = [] { return Video::kWidth + (FeatureOn("widescreen") ? 2 * kSide : 0); };
}

} // namespace cps2recomp
