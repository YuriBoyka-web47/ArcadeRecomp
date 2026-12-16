// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter II': Champion Edition (sf2ce) as a guest: its stages behind another game's fighters, each from its own stage code alone
// (fight/guest_stages.h), on a classic CPS-1 board of its own (runtime/guest.h: its game.cfg's board). Laid out as Super
// Turbo's (games/ssf2t/guest.h), which grew out of these programs. Champion Edition's own places (Super Turbo's, which grew out of this program, through tools/portmap.py, each checked by its listing; games/sf2ce/family.h has most): A5 = FF8000; credits FF82D9; who is in FF82E0; the stage a word at FF89BE; the camera's place across FF8BC4 and up FF8BC8, stepped across at 09C77C and up at 09C880; its layer control 4E(A5), the scroll screens its bits 1-3; the
// objects in colour sets 1A-1F are the stage's pieces (family.h's IsStagePiece).
#pragma once

#include "guest_stages.h"
#include "../../runtime/lift.h"

#include <array>

namespace sf2ce_guest {

inline constexpr std::array<const char *, 12> kStageNames{
    "Champion Edition: Ryu's (the castle)",
    "Champion Edition: E. Honda's (the bathhouse)",
    "Champion Edition: Blanka's (the river)",
    "Champion Edition: Guile's (the air base)",
    "Champion Edition: Ken's (the harbour)",
    "Champion Edition: Chun-Li's (the market)",
    "Champion Edition: Zangief's (the factory)",
    "Champion Edition: Dhalsim's (the palace)",
    "Champion Edition: M. Bison's (the temple)",
    "Champion Edition: Sagat's (the Buddha)",
    "Champion Edition: Balrog's (Las Vegas)",
    "Champion Edition: Vega's (the cage)",
};

inline cps2recomp::guest_stages::Guest Description() {
    using namespace cps2recomp::guest_stages;
    Guest d;
    d.id = "sf2ce";
    d.stageNames.assign(kStageNames.begin(), kStageNames.end());
    d.credits = 0xFF82D9;
    d.playersIn = 0xFF82E0;
    d.setStage = [](cps2recomp::M68K &c, int stage) { c.bus.Write16(0xFF89BE, static_cast<uint16_t>(stage)); };
    d.notTheStage = [](uint32_t, uint16_t attributes) { return (attributes & 0x1F) < 0x1A; };
    d.cameraLeft = 0x100;
    d.cameraRight = 0x280;
    d.cameraAtX = 0xFF8BC4;
    d.cameraAtY = 0xFF8BC8;
    d.camera = Guest::Camera::Steps;
    d.across = 0x09C77C;
    d.up = 0x09C880;
    d.placeX = 0x06;
    d.placeY = 0x0A;
    d.stepX = 0x30;
    d.stepY = 0x32;
    d.wayX = 0x24;
    d.wayY = 0x25;
    d.wayRight = 0x04;
    d.wayLeft = 0x0C;
    d.wayUp = 0x00;
    d.wayDown = 0x08;
    // Its stage alone. Its main loop (the modes called at 0x0063E8) is kept, and goes on at 0x0063EC. A stage is
    // built as the match's steps before the round build it: 0x0026D2, 0x002C38; its colours (0x001A96, and the backdrop's,
    // 0x001F26); its pieces (0x09B880); then the stage's frame, 0x09C686, whose records' first steps build its scroll
    // screens. Each frame, as a round's: the object pool (0x0145FC), the breakable pieces' pool (0x033920), the stage's
    // pieces (0x09BFCC), the camera and scroll screens (0x09C686), then the objects' list (0x094F1C, 0x0970BC).
    // (0026D2 itself not called but its parts: one frame in four it calls a routine the game writes into video RAM, at
    // 910900, which is not there on a board kept at its main loop; the rest of it goes on at 0026FC)
    d.mainLoop = 0x0063E8;
    d.loopGoesOn = 0x0063EC;
    d.build = {0x0028DA, 0x0028C2, 0x0028EC, 0x002910, 0x0028FE, 0x0026FC, 0x002C38, 0x001A96, 0x001F26, 0x09B880, 0x09C686};
    // (the scroll screens switched on in the layer control the frame interrupt gives the board, as a round's picture
    // fading in does; and the fade itself, at once: 0x00107C with D2 0x1000, fifteen times from nothing to full)
    d.afterBuild = [](cps2recomp::M68K &c) {
        c.bus.Write16(0xFF804E, static_cast<uint16_t>(c.bus.Read16(0xFF804E) | 0x0E));
        for (int step = 0; step < 15; step++) {
            c.d[2] = 0x1000;
            cps2recomp::Call(c, 0x00107C);
        }
    };
    d.frame = {0x0145FC, 0x033920, 0x09BFCC, 0x09C686, 0x094F1C, 0x0970BC};
    d.placing = 0x09C686;
    // (its sound queue: a ring of 64 words, the next's place a word; a stage's tune its own table's, by stage)
    d.soundQueue = 0xFF819E;
    d.soundQueueEnd = 0xFF8022;
    d.soundQueueMask = 0x7E;
    d.soundEntry = 2;
    d.stageTunes = {0x01, 0x02, 0x03, 0x05, 0x04, 0x06, 0x07, 0x08, 0x0C, 0x0B, 0x09, 0x0A};
    return d;
}

} // namespace sf2ce_guest
