// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter II: The World Warrior (sf2) as a guest: its stages behind another game's fighters, each from its own stage code alone
// (fight/guest_stages.h), on a classic CPS-1 board of its own (runtime/guest.h: its game.cfg's board). Laid out as Super
// Turbo's (games/ssf2t/guest.h), which grew out of these programs. World Warrior's own places (the Champion Edition's moved: tools/portmap.py from it, each checked by its listing): A5 = FF8000; credits FF82DD; who is in FF82E4; the stage a word at FF89CA; the camera's place across FF8BD8 and up FF8BDC, stepped across at 08365E and up at 083762; its layer control 52(A5), the scroll screens its bits 3-5; the
// objects in colour sets 1A-1F are the stage's pieces (family.h's IsStagePiece).
#pragma once

#include "guest_stages.h"
#include "../../runtime/lift.h"

#include <array>

namespace sf2_guest {

inline constexpr std::array<const char *, 12> kStageNames{
    "World Warrior: Ryu's (the castle)",
    "World Warrior: E. Honda's (the bathhouse)",
    "World Warrior: Blanka's (the river)",
    "World Warrior: Guile's (the air base)",
    "World Warrior: Ken's (the harbour)",
    "World Warrior: Chun-Li's (the market)",
    "World Warrior: Zangief's (the factory)",
    "World Warrior: Dhalsim's (the palace)",
    "World Warrior: M. Bison's (the temple)",
    "World Warrior: Sagat's (the Buddha)",
    "World Warrior: Balrog's (Las Vegas)",
    "World Warrior: Vega's (the cage)",
};

inline cps2recomp::guest_stages::Guest Description() {
    using namespace cps2recomp::guest_stages;
    Guest d;
    d.id = "sf2";
    d.stageNames.assign(kStageNames.begin(), kStageNames.end());
    d.credits = 0xFF82DD;
    d.playersIn = 0xFF82E4;
    d.setStage = [](cps2recomp::M68K &c, int stage) { c.bus.Write16(0xFF89CA, static_cast<uint16_t>(stage)); };
    d.notTheStage = [](uint32_t, uint16_t attributes) { return (attributes & 0x1F) < 0x1A; };
    d.cameraLeft = 0x100;
    d.cameraRight = 0x280;
    d.cameraAtX = 0xFF8BD8;
    d.cameraAtY = 0xFF8BDC;
    d.camera = Guest::Camera::Steps;
    d.across = 0x08365E;
    d.up = 0x083762;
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
    // Its stage alone. Its main loop (the modes called at 0x0063A2) is kept, and goes on at 0x0063A6. A stage is
    // built as the match's steps before the round build it: 0x0020AA, 0x003DF8; its colours (0x001C08, and the backdrop's,
    // 0x002052); its pieces (0x0826A4); then the stage's frame, 0x083564, whose records' first steps build its scroll
    // screens. Each frame, as a round's: the object pool (0x0101AE), the breakable pieces' pool (0x024B44), the stage's
    // pieces (0x082E2C), the camera and scroll screens (0x083564), then the objects' list (0x07D29A, 0x07E8C2).
    d.mainLoop = 0x0063A2;
    d.loopGoesOn = 0x0063A6;
    d.build = {0x0020AA, 0x003DF8, 0x001C08, 0x002052, 0x0826A4, 0x083564};
    // (the scroll screens switched on in the layer control the frame interrupt gives the board, as a round's picture
    // fading in does; and the fade itself, at once: 0x0011E8 with D2 0x1000, fifteen times from nothing to full)
    d.afterBuild = [](cps2recomp::M68K &c) {
        c.bus.Write16(0xFF8052, static_cast<uint16_t>(c.bus.Read16(0xFF8052) | 0x38));
        for (int step = 0; step < 15; step++) {
            c.d[2] = 0x1000;
            cps2recomp::Call(c, 0x0011E8);
        }
    };
    d.frame = {0x0101AE, 0x024B44, 0x082E2C, 0x083564, 0x07D29A, 0x07E8C2};
    d.placing = 0x083564;
    // (its sound queue: a ring of 64 words, the next's place a word; a stage's tune its own table's, by stage)
    d.soundQueue = 0xFF81A2;
    d.soundQueueEnd = 0xFF8022;
    d.soundQueueMask = 0x7E;
    d.soundEntry = 2;
    d.stageTunes = {0x01, 0x02, 0x03, 0x05, 0x04, 0x06, 0x07, 0x08, 0x0C, 0x0B, 0x09, 0x0A};
    return d;
}

} // namespace sf2_guest
