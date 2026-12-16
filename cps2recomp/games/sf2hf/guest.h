// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter II': Hyper Fighting (sf2hf) as a guest: its stages behind another game's fighters, each from its own stage code alone
// (fight/guest_stages.h), on a classic CPS-1 board of its own (runtime/guest.h: its game.cfg's board). Laid out as Super
// Turbo's (games/ssf2t/guest.h), which grew out of these programs. Hyper Fighting's own places (Champion Edition's moved: tools/portmap.py from it, each checked by its listing): A5 = FF8000, its memory laid out as Champion Edition's; credits FF82D9; who is in FF82E0; the stage a word at FF89BE; the camera's place across FF8BC4 and up FF8BC8, stepped across at 0A516A and up at 0A526E; its layer control 4E(A5), the scroll screens its bits 1-3; the
// objects in colour sets 1A-1F are the stage's pieces (family.h's IsStagePiece).
#pragma once

#include "guest_stages.h"
#include "../../runtime/lift.h"

#include <array>

namespace sf2hf_guest {

inline constexpr std::array<const char *, 12> kStageNames{
    "Hyper Fighting: Ryu's (the castle)",
    "Hyper Fighting: E. Honda's (the bathhouse)",
    "Hyper Fighting: Blanka's (the river)",
    "Hyper Fighting: Guile's (the air base)",
    "Hyper Fighting: Ken's (the harbour)",
    "Hyper Fighting: Chun-Li's (the market)",
    "Hyper Fighting: Zangief's (the factory)",
    "Hyper Fighting: Dhalsim's (the palace)",
    "Hyper Fighting: M. Bison's (the temple)",
    "Hyper Fighting: Sagat's (the Buddha)",
    "Hyper Fighting: Balrog's (Las Vegas)",
    "Hyper Fighting: Vega's (the cage)",
};

inline cps2recomp::guest_stages::Guest Description() {
    using namespace cps2recomp::guest_stages;
    Guest d;
    d.id = "sf2hf";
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
    d.across = 0x0A516A;
    d.up = 0x0A526E;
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
    // Its stage alone. Its main loop (the modes called at 0x0A37BC) is kept, and goes on at 0x0A37C0. A stage is
    // built as the match's steps before the round build it: 0x006394, 0x000444; its colours (0x0015AC, and the backdrop's,
    // 0x001A3C); its pieces (0x0A3A60); then the stage's frame, 0x0A5072, whose records' first steps build its scroll
    // screens. Each frame, as a round's: the object pool (0x01C73A), the breakable pieces' pool (0x07481C), the stage's
    // pieces (0x0A41AC), the camera and scroll screens (0x0A5072), then the objects' list (0x09C26A, 0x050586).
    d.mainLoop = 0x0A37BC;
    d.loopGoesOn = 0x0A37C0;
    d.build = {0x006394, 0x000444, 0x0015AC, 0x001A3C, 0x0A3A60, 0x0A5072};
    // (the scroll screens switched on in the layer control the frame interrupt gives the board, as a round's picture
    // fading in does; and the fade itself, at once: 0x00294C with D2 0x1000, fifteen times from nothing to full)
    d.afterBuild = [](cps2recomp::M68K &c) {
        c.bus.Write16(0xFF804E, static_cast<uint16_t>(c.bus.Read16(0xFF804E) | 0x0E));
        for (int step = 0; step < 15; step++) {
            c.d[2] = 0x1000;
            cps2recomp::Call(c, 0x00294C);
        }
    };
    d.frame = {0x01C73A, 0x07481C, 0x0A41AC, 0x0A5072, 0x09C26A, 0x050586};
    d.placing = 0x0A5072;
    // (its sound queue: a ring of 64 words, the next's place a word; a stage's tune its own table's, by stage)
    d.soundQueue = 0xFF819E;
    d.soundQueueEnd = 0xFF8022;
    d.soundQueueMask = 0x7E;
    d.soundEntry = 2;
    d.stageTunes = {0x01, 0x02, 0x03, 0x05, 0x04, 0x06, 0x07, 0x08, 0x0C, 0x0B, 0x09, 0x0A};
    return d;
}

} // namespace sf2hf_guest
