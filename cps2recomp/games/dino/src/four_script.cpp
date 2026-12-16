// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Cadillacs and Dinosaurs' fourth player (four.cpp): the stages' scripted walks, the scenes' speed, and the cars.
//
// At some places a stage takes the players over (A5+4DD, a bit for each place, from those in the game, A5+4E4): each
// runs a script of its own (01DB5E: +D4 where it is, +D8 a time, +D2 the step, +D3 its state), walking to a place
// (+DC, +DE) or waiting for the others; while any is in one, the players may leave the screen (A5+506 set by the
// scripts: 018E90 keeps them on it otherwise). The fourth's bit is in A5+4DD with the others', and what a step does
// for each of three by name it does for the fourth here.
#include "four.h"

namespace cps2recomp::dino::four {

namespace {
    bool InScript4() {
        return (Ram8(kVars + 0x4DD) & 8) != 0;
    }

    // 01DF9A (and 01E38A): a player has walked to its place (bset into A5+4DF); when all in A5+4DD have, each one's
    // script goes on (+D8 1)
    bool AllThereFour(M68K &c) { // 01DFBE (the three's +D8 set), 01E3AC
        if (g_four) {
            SetRam16(kFourth + 0xD8, 1);
        }
        return false;
    }
    // 01E3BE: the place each walks to, the same for all
    bool PlaceFour(M68K &c) { // 01E3F2, the rts
        if (g_four) {
            SetRam16(kFourth + 0xDC, static_cast<uint16_t>(c.d[0]));
            SetRam16(kFourth + 0xDE, static_cast<uint16_t>(c.d[1]));
        }
        return false;
    }
    // A step's end: the three's +A0 (the controls the script gives), +A8 and +BC cleared (01DEA6), and +D0 too
    // (01E2BA)
    bool StepEndFour(M68K &c) { // 01DECA, the rts
        if (g_four) {
            SetRam8(kFourth + 0xA0, 0);
            SetRam8(kFourth + 0xA8, 0);
            SetRam8(kFourth + 0xBC, 0);
        }
        return false;
    }
    bool ScriptsEndFour(M68K &c) { // 01E2EC, the rts
        if (g_four) {
            SetRam8(kFourth + 0xD0, 0);
            SetRam8(kFourth + 0xA0, 0);
            SetRam8(kFourth + 0xA8, 0);
        }
        return false;
    }
    // The scripts begun (01D95E, 01DA10, 01DAC4): the three's +D0 cleared; 01DA56 their +C0
    bool ScriptsBegunFour(M68K &c) { // 01D96C, 01DA1E, 01DAD2 (move.b d0,0x4DD(a5))
        if (g_four) {
            SetRam8(kFourth + 0xD0, 0);
        }
        return false;
    }
    bool LeaderClearFour(M68K &c) { // 01DA62, the rts
        if (g_four) {
            SetRam8(kFourth + 0xC0, 0);
        }
        return false;
    }
    // 01E5F6: the one furthest on (+08) leads (+C0 set, the others' cleared)
    bool LeaderFour(M68K &c) { // 01E648 (move.b #$1,0xC0(a0))
        if (!g_four) {
            return false;
        }
        SetRam8(kFourth + 0xC0, 0);
        if (InPlay4() && static_cast<int16_t>(c.d[0]) <= static_cast<int16_t>(Ram16(kFourth + 0x08))) {
            SetLow16(c.d[0], Ram16(kFourth + 0x08));
            c.a[0] = kFourth;
        }
        return false;
    }
    // Steps that wait for the players in A5+4DD (D8: 1 on, FFFF wait): 01DC60, each one there, in step 4A, with
    // health, not held (+00 2), and one not in play let go; 01DDC8, none with +51 set (in the air: a jump sets it, its
    // landing clears it); 01DE02, none in play with it; 01E200, none with it and each with health
    bool WaitReadyFour(M68K &c) { // 01DCEA (the three ready)
        if (!g_four || !InScript4()) {
            return false;
        }
        if (!InPlay4()) {
            SetRam8(kVars + 0x4DD, static_cast<uint8_t>(Ram8(kVars + 0x4DD) & ~8));
            return false;
        }
        if (Ram8(kFourth + 0xD2) != 0x4A || Ram16(kFourth + 0x6C) == 0 || Ram8(kFourth) == 2) {
            c.pc = 0x01DCF4;
            c.cycles += 30;
            return true;
        }
        return false;
    }
    // (each of the three by name: the fourth's too)
    bool Busy(uint32_t p) {
        return Ram8(p + 0x51) != 0;
    }
    uint8_t BusyIn(uint8_t places) {
        uint8_t busy = 0;
        for (int n = 0; n < 4; n++) {
            if (places & (1 << n)) {
                busy |= Busy(Record(n)) ? 1 : 0;
            }
        }
        return busy;
    }
    bool WaitFlagFour(M68K &c) { // 01DDEC (tst.b d1: the +51 of those in A5+4DD)
        if (g_four) {
            SetByte(c, 1, BusyIn(Ram8(kVars + 0x4DD)));
        }
        return false;
    }
    bool WaitFlagAllFour(M68K &c) { // 01DE26 (or.b d2,d1: the +51 of those in play)
        if (g_four) {
            uint8_t places = 0;
            for (int n = 0; n < 4; n++) {
                places |= Ram8(Record(n)) != 0 ? static_cast<uint8_t>(1 << n) : 0;
            }
            c.d[0] &= 0xFFFFFF00u;
            c.d[1] &= 0xFFFFFF00u;
            SetLow8(c.d[2], BusyIn(places));
        }
        return false;
    }
    bool WaitHealthFour(M68K &c) { // 01E236 (tst.b d1: the +51 of those in A5+4DD)
        if (!g_four) {
            return false;
        }
        if (InScript4() && Ram16(kFourth + 0x6C) == 0) {
            c.pc = 0x01E258;
            c.cycles += 20;
            return true;
        }
        SetByte(c, 1, BusyIn(Ram8(kVars + 0x4DD)));
        return false;
    }
    // 01DB40: how many walk (A5+4EF, less one: the bits 0-2 of A5+4DD), which picks where each walks to (01E4F6: from a
    // table of three, by how many before it walk): the fourth counted, three at most, and with four its own place
    bool WalkersFour(M68K &c) { // 01DB58 (subq.b #1,0x4ef(a5))
        if (g_four && InScript4() && Ram8(kVars + 0x4EF) < 3) {
            SetRam8(kVars + 0x4EF, static_cast<uint8_t>(Ram8(kVars + 0x4EF) + 1));
        }
        return false;
    }
    bool WalkToFour(M68K &c) { // 01E516 (lsl.w #2,d1: how many before it)
        if (g_four && IsFourth(c.a[6]) && (c.d[1] & 0xFFFF) >= 3) {
            SetRam16(kFourth + 0xDC, 160); // (between the first's place and the third's)
            SetRam16(kFourth + 0xDE, 60);
            c.cycles += 20;
            Return(c);
            return true;
        }
        return false;
    }

    // 01E13A: the walk before a stage's boss: three places from a table by the stage (A5+4D9: 01F10A, x and y each,
    // 30 apart across), given to those in play from the one furthest across (01E170: the three by name, sorted by
    // x). With four the four sorted the same, and a fourth place between the second and the third, x and y: none further
    // back than the third's, as the boss's arrival waits for the camera to reach the places (stage 1's at 0426C0,
    // A5+744 1D0), and the camera stays 10 behind the one furthest back.
    bool BossPlacesFour(M68K &c) { // 01E14E, after 01E170 (A0 the stage's places)
        if (!g_four || !InPlay4()) {
            return false;
        }
        uint32_t who[4];
        int many = 0;
        for (int p = 0; p < 4; p++) {
            if (Ram8(Record(p)) != 0) {
                who[many++] = Record(p);
            }
        }
        std::stable_sort(who, who + many, [](uint32_t a, uint32_t b) {
            return static_cast<int16_t>(Ram16(a + 0x08)) > static_cast<int16_t>(Ram16(b + 0x08));
        });
        const uint32_t table = c.a[0] & 0xFFFFFF;
        auto place = [&](uint32_t n, uint32_t part) { return c.Read(table + 4 * n + 2 * part, 1); };
        // (the game's first two, the new one between its second and third, then its third)
        uint16_t places[4][2];
        for (uint32_t part = 0; part < 2; part++) {
            places[0][part] = static_cast<uint16_t>(place(0, part));
            places[1][part] = static_cast<uint16_t>(place(1, part));
            places[2][part] = static_cast<uint16_t>((place(1, part) + place(2, part)) / 2);
            places[3][part] = static_cast<uint16_t>(place(2, part));
        }
        for (int k = 0; k < many; k++) {
            const int at = many == 4 ? k : (k < 2 ? k : 3); // (fewer than four: the game's own places)
            SetRam16(who[k] + 0xDC, places[at][0]);
            SetRam16(who[k] + 0xDE, places[at][1]);
        }
        c.pc = 0x01E16E;
        c.cycles += 120;
        return true;
    }
    // 01E650: each in play's character marked (D5, A5-70A9) and something made for it (069E32, A1 the record); then
    // for each not marked, 069E66
    bool CharactersFour(M68K &c) { // 01E6CE, after the third's
        if (g_four && InPlay4()) {
            const uint8_t character = Ram8(kFourth + 3) & 7;
            c.d[5] |= 1u << character;
            SetRam8(kVars - 0x70A9, static_cast<uint8_t>(Ram8(kVars - 0x70A9) | (1 << character)));
            CallKeeping(c, 0x069E32, [&] { c.a[1] = kFourth, c.d[0] = character; });
        }
        return false;
    }
    // 09E38C, the stage's scenes' own frame (A5+4D8 bit 0): one in play holding attack or jump (0x30) has each task
    // waiting on its count of frames counted down once more (the scene run faster); the fourth as the third
    bool HurryFour(M68K &c) { // 09E3D8, the third's to look at
        if (g_four && Ram8(kFourth) != 0 && (Ram8(kIn4) & 0x30) != 0) {
            c.pc = 0x09E3EC;
            c.cycles += 30;
            return true;
        }
        return false;
    }
    // --- The car that brings the players in at the second stage's start (042100 on, A6): each frame each rider is
    // put in its seat (042308: three records in an order by A5+504, the driver first, and a place on the car for each
    // from 042374: x, z, y). The fourth (riding as the others: 018ACA) in a seat of its own, between the driver and the
    // two behind; the driver's if it rides alone.
    bool SeatFour(M68K &c) { // 042328, before the third seat's
        if (g_four && InPlay4()) {
            const uint32_t car = c.a[6] & 0xFFFFFF;
            const bool alone = Ram8(Player(0)) == 0 && Ram8(Player(1)) == 0 && Ram8(Player(2)) == 0;
            const int16_t dx = alone ? 0 : -45, dz = alone ? 33 : 36, dy = alone ? 0 : -1;
            SetRam16(kFourth + 0x08, static_cast<uint16_t>(Ram16(car + 0x08) + dx));
            SetRam16(kFourth + 0x0C, static_cast<uint16_t>(Ram16(car + 0x0C) + dz));
            SetRam16(kFourth + 0x10, static_cast<uint16_t>(Ram16(car + 0x10) + dy));
        }
        return false;
    }
    // --- The Cadillac the players ride in the second stage (the object of 08BE..08C8). Each of the three by name:
    // hidden in it while it drives in (+11A 1, 08BEE0; +119 and +FA 0) and let out (08C008), each made to walk out of
    // it (08C6C2) and walk to it at its end (08C71C), put where it is while riding (08C610), who rides (08C248: +04, the
    // car's A8 a bit by place, each one's +C0), their middle (08C2A2: each one's place on it, 08C346, added and
    // divided by how many), and +C0 cleared when it is done (08C16C, 08C1D4). The fourth's the same. (The car's seats
    // show three, its driver and two, A5-A7 by character, 08C642: the fourth rides in it unseen and gets out with the
    // others.)
    bool CarMadeFour(M68K &c) { // 08BEEE, after the three's +119, +FA, +11A
        if (g_four) {
            SetRam8(kFourth + 0x119, 0);
            SetRam16(kFourth + 0xFA, 0);
            SetRam8(kFourth + 0x11A, 1);
        }
        return false;
    }
    // Its driver as it comes (+A2, 08C784): the first character none of the three plays (A5+3277, 33F7, 3577 into D0's
    // bits), or 3. The fourth's character counted too; with all four played no one: the seat empty (FF, as the game
    // has an empty one), and the driver's getting out (08BF76: 0971D6) and words (08BF82, 08BFAE: 086D50) left out.
    bool CarDriverFour(M68K &c) { // 08C7B0, D0 the characters played
        if (!g_four || !InPlay4()) {
            return false;
        }
        c.d[0] |= 1u << (Ram8(kFourth + 3) & 3);
        if ((c.d[0] & 0xF) != 0xF) {
            return false;
        }
        SetRam8(c.a[6] + 0xA2, 0xFF);
        c.cycles += 20;
        Return(c);
        return true;
    }
    bool CarNoDriverFour(M68K &c) { // 08BF76 (its driver gets out and speaks), 08BFAE (speaks again): none
        if (!g_four || Ram8(c.a[6] + 0xB4) != 0xFF) {
            return false;
        }
        c.pc = c.pc == At(0x08BF76) ? At(0x08BF90) : At(0x08BFBC);
        c.cycles += 20;
        return true;
    }
    // The car's riders shown (096FD4: an object for each seat, +26 the seat, +58 the car; made at 08BEF8): each at its
    // place on the car (0970F6: x, z, y), the character in the car's +A2, +A3, +A4 (none if negative), the third on its
    // back (its pose the character's second, 097108). A fourth seat for the one rider none of the three shows, on the
    // back beside the third.
    constexpr uint32_t kSeatPlace4 = kOwn + 0x68; // (its x, z, y on the car: words)
    constexpr int16_t kSeat4[3] = {-50, 40, 4};
    bool IsSeat4(uint32_t seat) {
        return Ram16(seat + 0x26) == 3;
    }
    uint8_t Seat4Rider(uint32_t car) {
        const uint8_t shown[3] = {Ram8(car + 0xA2), Ram8(car + 0xA3), Ram8(car + 0xA4)};
        for (const uint8_t s : shown) {
            if (s & 0x80) {
                return 0xFF;
            }
        }
        for (int p = 0; p < 4; p++) {
            const uint32_t record = Record(p);
            const uint8_t character = Ram8(record + 3);
            if (Ram8(record) != 0 && character != shown[0] && character != shown[1] && character != shown[2]) {
                return character;
            }
        }
        return 0xFF;
    }
    uint32_t SeatCar(M68K &c) {
        return 0xFF0000u | Ram16(c.a[6] + 0x58);
    }
    bool SeatsMadeFour(M68K &c) { // 08BF18, after the three seats made (A6 the car)
        if (g_four) {
            CallKeeping(c, 0x096FD4, [&] { c.d[0] = 3; });
        }
        return false;
    }
    bool SeatBegunFour(M68K &c) { // 09703A (as the third's, 097034)
        if (g_four && IsSeat4(c.a[6])) {
            SetRam8(c.a[6] + 0x24, 1);
            SetRam8(c.a[6] + 0x5D, 0xFF);
        }
        return false;
    }
    bool SeatPlaceFour(M68K &c) { // 097054 (A1 the seat's place in 0970F6)
        if (g_four && IsSeat4(c.a[6])) {
            for (uint32_t n = 0; n < 3; n++) {
                SetRam16(kSeatPlace4 + 2 * n, static_cast<uint16_t>(kSeat4[n]));
            }
            c.a[1] = kSeatPlace4;
        }
        return false;
    }
    bool SeatChangedFour(M68K &c) { // 097072: the riders as last shown (+5A-5C) against the car's; the fourth seat's +5D
        if (!g_four || !IsSeat4(c.a[6])) {
            return false;
        }
        const uint8_t rider = Seat4Rider(SeatCar(c));
        if (Ram8(c.a[6] + 0x5D) == rider) {
            return false;
        }
        SetRam8(c.a[6] + 0x5D, rider);
        c.pc = At(0x097096); // (its look made again)
        c.cycles += 20;
        return true;
    }
    bool SeatShownFour(M68K &c) { // 0970E0 (the third's: shown if +A4 is a character)
        if (!g_four || !IsSeat4(c.a[6])) {
            return false;
        }
        if (Seat4Rider(SeatCar(c)) & 0x80) {
            c.cycles += 16;
            Return(c);
        } else {
            c.pc = At(0x0970EA);
            c.cycles += 16;
        }
        return true;
    }
    bool SeatLookFour(M68K &c) { // 09712C (the third's look: its character's second)
        if (!g_four || !IsSeat4(c.a[6])) {
            return false;
        }
        const uint8_t rider = Seat4Rider(SeatCar(c));
        if (rider & 0x80) {
            c.cycles += 16;
            Return(c);
            return true;
        }
        c.d[0] = static_cast<uint32_t>(rider) * 2 + 1;
        c.pc = At(0x097144);
        c.cycles += 24;
        return true;
    }
    bool CarOutFour(M68K &c) { // 08C014, after the three's +11A cleared
        if (g_four) {
            SetRam8(kFourth + 0x11A, 0);
        }
        return false;
    }
    bool CarWalkOutFour(M68K &c) { // 08C6DE, after the third's 08C6E2 (the car on the stack: 08C6C2 kept it, A1 for each)
        if (g_four) {
            const uint32_t car = Ram32(c.a[7] & 0xFFFFFF) & 0xFFFFFF;
            // (riding, the others are where their seats are; the fourth, with none, from the car's middle)
            if (InPlay4() && Ram8(kFourth + 0x11A) != 0 && Ram8(kFourth + 0xC0) != 0) {
                SetRam16(kFourth + 0x08, Ram16(car + 0x08));
                SetRam16(kFourth + 0x0C, Ram16(car + 0x0C));
                SetRam16(kFourth + 0x10, Ram16(car + 0x10));
            }
            CallKeeping(c, 0x08C6E2, [&] { c.a[6] = kFourth, c.a[1] = car; });
        }
        return false;
    }
    bool CarWalkInFour(M68K &c) { // 08C738, after the third's 08C73C
        if (g_four) {
            CallFor4(c, 0x08C73C);
        }
        return false;
    }
    bool CarPlaceFour(M68K &c) { // 08C640, the rts: D0-D2 the car's place
        if (g_four) {
            SetRam16(kFourth + 0x08, static_cast<uint16_t>(c.d[0]));
            SetRam16(kFourth + 0x0C, static_cast<uint16_t>(c.d[1]));
            SetRam16(kFourth + 0x10, static_cast<uint16_t>(c.d[2]));
        }
        return false;
    }
    bool CarRidersFour(M68K &c) { // 08C2A0, the rts of 08C248 (A6 the car)
        if (g_four && Ram8(kFourth) != 0 && Ram8(kFourth + 4) != 0) {
            SetRam8(c.a[6] + 0xA8, static_cast<uint8_t>(Ram8(c.a[6] + 0xA8) | 8));
            SetRam8(kFourth + 0xC0, 1);
        }
        return false;
    }
    bool CarMiddleFour(M68K &c) { // 08C2DA (tst.b d6: how many ride, after the third's)
        if (!g_four || !(Ram8(c.a[6] + 0xA8) & 8)) {
            return false;
        }
        const uint32_t a0 = c.a[0], a1 = c.a[1], d0 = c.d[0], pc = c.pc;
        c.a[0] = kFourth;
        CallFree(c, 0x08C346); // (D6 counted on)
        c.pc = pc;
        c.a[0] = a0, c.a[1] = a1, c.d[0] = d0;
        if ((c.d[6] & 0xFF) == 4) { // (the game divides for two and three)
            const uint32_t car = c.a[6] & 0xFFFFFF;
            SetRam16(car + 0xB0, static_cast<uint16_t>(static_cast<int16_t>(Ram16(car + 0xB0)) >> 2));
            SetRam16(car + 0xB2, static_cast<uint16_t>(static_cast<int16_t>(Ram16(car + 0xB2)) >> 2));
            c.pc = 0x08C344;
            c.cycles += 40;
            return true;
        }
        return false;
    }
    bool CarDoneFour(M68K &c) { // 08C178, 08C1DC (clr.b 0x3634(a5): the third's +C0)
        if (g_four) {
            SetRam8(kFourth + 0xC0, 0);
        }
        return false;
    }
} // namespace

void RegisterScript() {
    AddHook(At(0x01DFBE), "AllThereFour", AllThereFour);
    AddHook(At(0x01E3AC), "AllThereFour", AllThereFour);
    AddHook(At(0x01E3F2), "PlaceFour", PlaceFour);
    AddHook(At(0x01DECA), "StepEndFour", StepEndFour);
    AddHook(At(0x01E2EC), "ScriptsEndFour", ScriptsEndFour);
    AddHook(At(0x01D96C), "ScriptsBegunFour", ScriptsBegunFour);
    AddHook(At(0x01DA1E), "ScriptsBegunFour", ScriptsBegunFour);
    AddHook(At(0x01DAD2), "ScriptsBegunFour", ScriptsBegunFour);
    AddHook(At(0x01DA62), "LeaderClearFour", LeaderClearFour);
    AddHook(At(0x01E648), "LeaderFour", LeaderFour);
    AddHook(At(0x01DCEA), "WaitReadyFour", WaitReadyFour);
    AddHook(At(0x01DDEC), "WaitFlagFour", WaitFlagFour);
    AddHook(At(0x01DE26), "WaitFlagAllFour", WaitFlagAllFour);
    AddHook(At(0x01E236), "WaitHealthFour", WaitHealthFour);
    AddHook(At(0x01DB58), "WalkersFour", WalkersFour);
    AddHook(At(0x01E516), "WalkToFour", WalkToFour);
    AddHook(At(0x01E14E), "BossPlacesFour", BossPlacesFour);
    AddHook(At(0x01E6CE), "CharactersFour", CharactersFour);
    AddHook(At(0x09E3D8), "HurryFour", HurryFour);
    AddHook(At(0x042328), "SeatFour", SeatFour);
    AddHook(At(0x08BEEE), "CarMadeFour", CarMadeFour);
    AddHook(At(0x08C7B0), "CarDriverFour", CarDriverFour);
    AddHook(At(0x08BF76), "CarNoDriverFour", CarNoDriverFour);
    AddHook(At(0x08BFAE), "CarNoDriverFour", CarNoDriverFour);
    AddHook(At(0x08BF18), "SeatsMadeFour", SeatsMadeFour);
    AddHook(At(0x09703A), "SeatBegunFour", SeatBegunFour);
    AddHook(At(0x097054), "SeatPlaceFour", SeatPlaceFour);
    AddHook(At(0x097072), "SeatChangedFour", SeatChangedFour);
    AddHook(At(0x0970E0), "SeatShownFour", SeatShownFour);
    AddHook(At(0x09712C), "SeatLookFour", SeatLookFour);
    AddHook(At(0x08C014), "CarOutFour", CarOutFour);
    AddHook(At(0x08C6DE), "CarWalkOutFour", CarWalkOutFour);
    AddHook(At(0x08C738), "CarWalkInFour", CarWalkInFour);
    AddHook(At(0x08C640), "CarPlaceFour", CarPlaceFour);
    AddHook(At(0x08C2A0), "CarRidersFour", CarRidersFour);
    AddHook(At(0x08C2DA), "CarMiddleFour", CarMiddleFour);
    AddHook(At(0x08C178), "CarDoneFour", CarDoneFour);
    AddHook(At(0x08C1DC), "CarDoneFour", CarDoneFour);
}

} // namespace cps2recomp::dino::four
