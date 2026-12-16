// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Armored Warriors: four players. The program has a fourth player of its own, never switched on by the board's
// settings (game.cpp sets the player count A5+D6 to 2): its record (A5+1ACA), its controls (A5+BB), joining on Start 4,
// its panel at the top. What it lacks is here.
//
// - The count of players in the game (A5+1DF, 0-4) picks entries of tables made for 0-3 all over: how many enemies,
//   how hard, which waves. With four in, each such read takes it as three (kCounts), as the board would with three.
// - Each frame the players are moved in two passes: 00D0A2 those whose +A8 is 0, all four, and 00D194 those whose +A8 is
//   set (riding, carried), only three. The fourth's is run after it (SecondPassFour).
// - Things that look at each of three players in turn with a routine of their own (is one near, in front, below?) look
//   at the fourth too, after the third (kChecks); the count of those in a part of the screen (086028) and the player
//   picked for having the least of +54 (0BADB2) the same.
// - The ending goes by the players' continues (+193, BCD): their sum against two for each player in (03D270), and
//   whether any continued (03DC70). The fourth's count too (EndingFour, EndingContinuedFour).
// - Loops over the records that count three (kLoops) count four.
// - Enemies that pick a player to go for at random (096444, 0AD632: the nth of those in, A5+1DE bits 0-2) pick among
//   all four (PickFour), with the game's own random numbers (00376A).
// - A section's bonus count with a column per player (037B5C: a layout for one, two, three): four_tally.cpp. The
//   mission's bonus (039868, 039978) has four's layout of its own: those two counts are not taken as three.
// - An enemy that goes for players by the count of them (0E3DE8): with three or four (0E4022) an attack at each, one
//   for the fourth too (AttackFour); with one or two (0E3E00, 0E3EB6) the first three only looked at, the fourth now in
//   the third's place when it is not in (OneTargetFour, TwoTargetsFour).
// - The health of those in, added up against marks for their count (03742A, by which 00DD14 or 00DD1C): the fourth's
//   too, with four's marks (HealthMarksFour).
// - The difficulty eased by the continues used (00DC4C): the fourth's continues too, with four's amounts
//   (ContinuesFour).
// - A scene's spots for the players to walk to (009FFC): four tables have none for four, and the fourth's are made
//   from three's (SpotFour).
// - The arrow over a player who comes back in (0E167A): the fourth's showed "1P"; the board's own "4P" (ArrowFour).
// - The button code held before a stage (003C5C: two buttons and a stick held for a second, 01ECFA sets its count to
//   0x3C) for the fourth too (CodeCountFour, CodeFour).
// - A coin chute each (the cabinet setting A5+E6 = 6, three chutes): 00118E already gives the fourth its own count
//   (A5+61), and the inputs its coin's record (A5+A6), but the coins are counted for three (001658), the service
//   button's credit given to three (001828), and the credits shown for three (00594E: its layouts 0-2; the program has
//   a fourth, four counts 12 columns apart, never chosen). With four: counted, given and shown for four (ChuteFour,
//   ServiceFour, CreditsFour).
#include "armwar.h"
#include "hook_calls.h"

#include <algorithm>
#include <iterator>

namespace cps2recomp {

namespace {
    using namespace armwar;

    // move.b 0x1DF(a5),dN: the instruction after it, and N (found from the listing: every such read)
    struct Count {
        uint32_t address;
        uint8_t reg;
    };
    constexpr Count kCounts[] = {
        {HookAt(0x00DB9C), 0}, {HookAt(0x00DCDA), 0}, {HookAt(0x00DCF2), 0}, {HookAt(0x0114D0), 0}, {HookAt(0x03360C), 0},
        {HookAt(0x0337A8), 0}, {HookAt(0x0339C8), 0}, {HookAt(0x033DB4), 0}, {HookAt(0x033F12), 0}, {HookAt(0x03401A), 0},
        {HookAt(0x034218), 0}, {HookAt(0x034470), 0}, {HookAt(0x0346C8), 0}, {HookAt(0x034AA6), 0}, {HookAt(0x034E02), 0},
        {HookAt(0x034FD8), 0}, {HookAt(0x035402), 0}, {HookAt(0x03560C), 0}, {HookAt(0x0359A4), 0}, {HookAt(0x035B38), 0},
        {HookAt(0x035C4C), 0}, {HookAt(0x035CFA), 0}, {HookAt(0x035E3C), 0}, {HookAt(0x035FB6), 0}, {HookAt(0x036148), 0},
        {HookAt(0x036160), 0}, {HookAt(0x03629E), 0}, {HookAt(0x036448), 0}, {HookAt(0x036460), 0}, {HookAt(0x0365D2), 1},
        {HookAt(0x03660C), 1}, {HookAt(0x036B2C), 0}, {HookAt(0x036DC2), 0}, {HookAt(0x037032), 0}, {HookAt(0x03716E), 0},
        {HookAt(0x037B62), 0}, {HookAt(0x038A3C), 0}, {HookAt(0x04B9B4), 0},
        {HookAt(0x052CF2), 0}, {HookAt(0x0577C4), 0}, {HookAt(0x07D6A2), 0}, {HookAt(0x07FF20), 1}, {HookAt(0x07FF82), 1},
        {HookAt(0x080492), 1}, {HookAt(0x0804D8), 1}, {HookAt(0x0805F4), 1}, {HookAt(0x080644), 1}, {HookAt(0x080694), 1},
        {HookAt(0x0806E6), 1}, {HookAt(0x08E224), 0}, {HookAt(0x08EB32), 0}, {HookAt(0x08F37C), 0}, {HookAt(0x092960), 0},
        {HookAt(0x092AD0), 0}, {HookAt(0x0951FA), 0}, {HookAt(0x0962E4), 1}, {HookAt(0x09633C), 1}, {HookAt(0x09644A), 1},
        {HookAt(0x096668), 1}, {HookAt(0x0966B0), 1}, {HookAt(0x0966F0), 1}, {HookAt(0x09675C), 1}, {HookAt(0x0967C0), 0},
        {HookAt(0x096C38), 2}, {HookAt(0x0984B0), 0}, {HookAt(0x0A2EC0), 0}, {HookAt(0x0A3896), 0}, {HookAt(0x0ABBCE), 0},
        {HookAt(0x0AD444), 1}, {HookAt(0x0AD486), 1}, {HookAt(0x0AD4C8), 1}, {HookAt(0x0AD508), 1}, {HookAt(0x0AD638), 1},
        {HookAt(0x0AD878), 1}, {HookAt(0x0AD8BE), 1}, {HookAt(0x0AD946), 1}, {HookAt(0x0AE6DE), 0}, {HookAt(0x0B1A50), 0},
        {HookAt(0x0CBB3E), 0}, {HookAt(0x0D8796), 2}, {HookAt(0x0D94E8), 1}, {HookAt(0x0D955A), 1}, {HookAt(0x0D9CC8), 0},
        {HookAt(0x0DA834), 1}, {HookAt(0x0E3D6C), 2}, {HookAt(0x0E3DEE), 2},
    };

    bool CountAsThree(M68K &c) {
        if (Ram8(kInGame) <= 3) {
            return false;
        }
        for (const Count &count : kCounts) {
            if (count.address == c.pc) {
                c.d[count.reg] = (c.d[count.reg] & ~0xFFu) | 3; // (the flags the move left: not zero, not negative, as for 4)
                break;
            }
        }
        return false;
    }
} // namespace

// The board set up for four (the Board page's Players: game.cpp, SettingsOut), whoever is in
bool FourPlayers() {
    return Ram8(armwar::kPlayerCount) == 2;
}

namespace {
    bool Four() {
        return FourPlayers();
    }
    bool FourthIn() {
        return Four() && (Ram8(Player(3) + kInPlay) & 1) != 0;
    }

    // A routine run for each of three players with the player's record in an address register, which leaves Z clear
    // for one it found: `at` is where the game goes on when it found none (the third looked at), `hit` where it goes
    // for one found (0: `at` itself is the routine's rts, which hands the flags back, and runs only when none was found)
    struct Check {
        uint32_t at, routine, hit;
        uint8_t reg;
    };
    constexpr Check kChecks[] = {
        {HookAt(0x05871E), 0x058726, 0x058720, 2}, // (an object waiting for a player near it: 0586EE)
        {HookAt(0x058876), 0x058726, 0x058878, 2},
        {HookAt(0x0589FE), 0x058726, 0x058A00, 2},
        {HookAt(0x081546), 0x081764, 0x081A58, 2}, // (an enemy: 08150A, 0815A2, 08163E)
        {HookAt(0x0815DE), 0x081764, 0x081A58, 2},
        {HookAt(0x08167A), 0x081764, 0x081A58, 2},
        {HookAt(0x085AF6), 0x085AF8, 0, 3},        // (085AC2: a player within 0x8C across)
        {HookAt(0x0D19B0), 0x0D19B4, 0, 2},        // (0D1978, 0D19C4: a player past a place)
        {HookAt(0x0D19F6), 0x0D19B4, 0, 2},
    };

    bool CheckFour(M68K &c) {
        if (!FourthIn()) {
            return false;
        }
        for (const Check &check : kChecks) {
            if (check.at != c.pc) {
                continue;
            }
            if (!check.hit && !c.flagZ) {
                return false; // (the rts after one found)
            }
            const Kept kept(c);
            c.a[check.reg] = Player(3);
            Bsr(c, check.routine);
            if (c.flagZ) {
                kept.Put(c); // (none: as the game would go on)
                return false;
            }
            if (check.hit) {
                c.pc = check.hit;
                return true;
            }
            return false;
        }
        return false;
    }

    uint8_t AddBcd(uint8_t a, uint8_t b) {
        int lo = (a & 0xF) + (b & 0xF), carry = 0;
        if (lo > 9) {
            lo -= 10;
            carry = 1;
        }
        int hi = (a >> 4) + (b >> 4) + carry;
        if (hi > 9) {
            hi -= 10;
        }
        return static_cast<uint8_t>(hi << 4 | lo);
    }

    // 03D2CE: d0 the continues of those in (BCD), d5 two for each of them
    bool EndingFour(M68K &c) {
        if (FourthIn()) {
            SetLow8(c.d[5], static_cast<uint8_t>(c.d[5] + 2));
            SetLow8(c.d[0], AddBcd(static_cast<uint8_t>(c.d[0]), Ram8(Player(3) + 0x193)));
        }
        return false;
    }

    // 03DCA6: none of the three continued (else 03E22C)
    bool EndingContinuedFour(M68K &c) {
        if (FourthIn() && Ram8(Player(3) + 0x193) != 0) {
            c.pc = 0x03E22C;
            return true;
        }
        return false;
    }

    // 01ED16 (the rts after 01ECFA set the code's count for three): the fourth's
    bool CodeCountFour(M68K &) {
        if (FourthIn()) {
            SetRam8(Player(3) + 6, 0x3C);
        }
        return false;
    }

    // 01ED24 (003C5C done for three, unless A5-5541 is set: 01ED18): the fourth's, as 003C84 does the third's
    bool CodeFour(M68K &c) {
        if (FourthIn() && Ram8(kVars - 0x5541) == 0) {
            CallKeeping(c, 0x003C94, [&] {
                const uint8_t now = Ram8(kControls + 3), before = Ram8(kControls + 7);
                c.a[0] = Player(3);
                SetLow8(c.d[5], now);
                SetLow8(c.d[6], static_cast<uint8_t>(~before & now));
            });
        }
        return false;
    }

    // moveq #2,dN for a loop over the records: 3 (and the flags moveq leaves)
    struct Loop {
        uint32_t address;
        uint8_t reg;
    };
    constexpr Loop kLoops[] = {
        {HookAt(0x068DAA), 6}, // (a player in a weapon's mode 5, 158 bit 0)
        {HookAt(0x0A44C0), 1}, // (+14C cleared)
    };

    bool LoopFour(M68K &c) {
        if (!FourthIn()) { // (the board's own loop while the fourth is not in: 0A44C0 clears +14C of each record it counts)
            return false;
        }
        for (const Loop &loop : kLoops) {
            if (loop.address == c.pc) {
                c.d[loop.reg] = 3;
                c.flagN = c.flagZ = c.flagV = c.flagC = false;
                c.pc += 2;
                c.cycles += 4;
                return true;
            }
        }
        return false;
    }

    // moveq #2,d2 of 09645C / 0AD64A: an enemy's choice of player, by its +22 (the record's low word), then rts
    bool PickFour(M68K &c) {
        if (!FourthIn()) {
            return false;
        }
        int in[kPlayers], count = 0;
        for (int n = 0; n < kPlayers; n++) {
            if (Ram8(kInMask) & (1 << n)) {
                in[count++] = n;
            }
        }
        if (count == 0) {
            return false;
        }
        Bsr(c, 0x00376A); // (a random byte in d0)
        const int chosen = in[(c.d[0] & 0xFF) % count];
        SetRam16(c.a[0] + 0x22, static_cast<uint16_t>(Player(chosen) & 0xFFFF));
        c.pc = c.pc == 0x09645C ? 0x09647A : 0x0AD668;
        return true;
    }

    bool ChutesEach() {
        return Four() && Ram8(kCabinet) == 6;
    }

    // 001658 (the coins of three chutes): the fourth's first, as 001678 does the third's (its count of coins for the
    // test menu's bookkeeping with the first's: A5+214, there being no fourth's)
    bool ChuteFour(M68K &c) {
        if (ChutesEach()) {
            CallKeeping(c, 0x001688, [&] {
                c.a[0] = kVars + 0xA6;
                c.a[1] = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(Ram16(kVars + 0x6C))));
                c.a[6] = kVars + 0x214;
            });
        }
        return false;
    }

    // 001844 (the service button's credit, given the third's chute next): the fourth's too
    bool ServiceFour(M68K &) {
        if (ChutesEach() && Ram8(kCredits + 3) < 9) {
            SetRam8(kCredits + 3, static_cast<uint8_t>(Ram8(kCredits + 3) + 1));
        }
        return false;
    }

    // 005988 (d2 the credits' layout: 2 three chutes): 3, four
    bool CreditsFour(M68K &c) {
        if (ChutesEach() && (c.d[2] & 0xFF) == 2) {
            SetLow8(c.d[2], 3);
        }
        return false;
    }

    // 0E404C (the rts after 0E4022 sent one attack for each of three, by each one's health, 0E404E): one for the
    // fourth too, from where the first's starts (A0+7 picks where from, a table of three at 0E4150)
    bool AttackFour(M68K &c) {
        if (!FourthIn()) {
            return false;
        }
        const uint8_t which = Ram8(c.a[0] + 7);
        CallKeeping(c, 0x0E404E, [&] {
            c.a[2] = Player(3);
            SetRam8(c.a[0] + 7, 0);
        });
        SetRam8(c.a[0] + 7, which);
        return false;
    }

    // 03742A: the health (+52) of those in of the first three, added up, against a low and a high mark for their
    // number (037466: 08/48, 10/96, 18/D2): below the low 00DD14, above the high 00DD1C. With four the fourth's too, and
    // four's marks as the table goes on (20/10E).
    // (The game's own low and high ways out of 03742A are `jmp $DD14` and `jmp $DD1C` (03745A, 037460), with 03742A's
    // return address still on the stack for the rts that ends 00DD14's and 00DD1C's way on (bra 00DDE8 / 00DDD6, then
    // the caller's); only the middle one is an rts (037458). So c.pc = 00DD14 here is the game's jmp, not a leak.)
    bool HealthMarksFour(M68K &c) { // 037448 (subq.b #1,d0: d0 how many, d1 their health)
        if (!FourthIn()) {
            return false;
        }
        const int count = (c.d[0] & 0xFF) + 1;
        const uint16_t health = static_cast<uint16_t>((c.d[1] & 0xFFFF) + Ram16(Player(3) + kHealth));
        c.d[1] = (c.d[1] & 0xFFFF0000u) | health;
        if (count < 4) {
            SetLow8(c.d[0], static_cast<uint8_t>(count));
            return false;
        }
        const int16_t sum = static_cast<int16_t>(health);
        if (sum <= 0x20) {
            c.pc = 0x00DD14;
        } else if (sum >= 0x10E) {
            c.pc = 0x00DD1C;
        } else {
            Return(c);
        }
        return true;
    }

    // 00DC4C: the difficulty (A5+1EE) eased by the continues used (+193, BCD) by those in of the first three, added up
    // (99 at most): against a most for their number (00DC9E: 6, 11, 16), a level (00DC2C) picks an amount from a row
    // for their number (00DCA2: 2 at 2, 3, 4 continues; 4 at 4, 7, 10; 6 at 6, 11, 16), taken off at 00DC94. With four
    // the fourth's continues too, and four's row as the rows go on: 2 at 5, 4 at 13, 6 at 21, 21 at most.
    int FromBcd(uint8_t v) {
        return (v >> 4) * 10 + (v & 0xF);
    }
    bool ContinuesFour(M68K &c) { // 00DC7A (subq.b #1,d0: d0 how many, d1 their continues)
        if (!FourthIn()) {
            return false;
        }
        int continues = FromBcd(static_cast<uint8_t>(c.d[1])) + FromBcd(Ram8(Player(3) + 0x193));
        continues = continues > 99 ? 99 : continues;
        const int count = (c.d[0] & 0xFF) + 1;
        if (count < 4) { // (the fourth and two others or fewer: the rows the game has)
            SetLow8(c.d[0], static_cast<uint8_t>(count));
            SetLow8(c.d[1], static_cast<uint8_t>((continues / 10) << 4 | continues % 10));
            return false;
        }
        const int eased = continues >= 21 ? 6 : continues >= 13 ? 4 : continues >= 5 ? 2 : 0;
        if (eased == 0) {
            Return(c);
            return true;
        }
        // (00DC94 is sub.b d0,1EE(a5), wrapping as here, and 00DC98 bra 00DDE8: the floor at A5+1F0, signed, which
        // brings a wrapped 0xFE back up; the same as the game's own, which has no clamp of its own before it)
        SetRam8(kVars + 0x1EE, static_cast<uint8_t>(Ram8(kVars + 0x1EE) - eased));
        c.pc = 0x00DDE8; // (as 00DC98 goes on)
        return true;
    }

    // 0E3DE8, the same enemy with one or two players in (by A5+1DF): 0E3E00 goes for the first in of the first three,
    // 0E3EB6 for two of them (A0+7 which one, then the other); the fourth, one of those left in, was never gone for.
    // With four: where the third is not in, the fourth in its place.
    bool OneTargetFour(M68K &c) { // 0E3E22 (beq: the third not in, nobody to go for)
        if (c.flagZ && FourthIn()) {
            c.a[2] = Player(3);
            c.pc = 0x0E3E24;
            return true;
        }
        return false;
    }
    bool TwoTargetsFour(M68K &c) { // 0E3EF2 (beq: the third not in)
        if (c.flagZ && FourthIn()) {
            c.a[2] = Player(3);
            c.pc = 0x0E3EF4; // (as for the third: A0+7 1, its attack)
            return true;
        }
        return false;
    }

    // 086028: d0 counts the players in (0x10 each) and 0860FC marks which parts of the screen they are in (bits 0-2)
    bool CountFour(M68K &c) {
        if (FourthIn()) {
            SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] + 0x10));
            const uint32_t a2 = c.a[2];
            c.a[2] = Player(3);
            Bsr(c, 0x0860FC);
            c.a[2] = a2;
        }
        return false;
    }

    // 0BADB2: the player with the least of +54 (a1, and d1 its number from 1; d0 the least so far)
    bool LeastFour(M68K &c) {
        if (!FourthIn()) {
            return false;
        }
        const uint32_t p = Player(3);
        const uint16_t its = Ram16(p + 0x54);
        if ((c.d[1] & 0xFF) == 0 || its <= (c.d[0] & 0xFFFF)) {
            c.a[1] = p;
            SetLow8(c.d[1], 4);
            SetLow16(c.d[0], its);
        }
        return false;
    }

    // A scene's spots (009882 by the stage and its part, 009FFC): each player in (A5+7739 counting them) is given where
    // to walk to (+24, +2C) from a table of one player's spot, two's, three's and four's (at 2n(n-1) words: one's at
    // byte 0, two's at 4, three's at 12, four's at 24). Four of the 72 tables have three's and zeros for four (12BF30,
    // stage 1's transceiver; 12C908, 12C930, 12C958): all four walked to the corner of the stage, off the picture, and
    // the scene waited for them. With four and none there: the first three take three's spots, the fourth the next
    // lane below them, in the middle.
    // (00A034 is move.b 7739(a5),d0; lsl.w #2,d0; add.w d1,d0: the game picks the player from the counter too, so d0
    // here is 4 * the player + d1; it is taken from d0 as the game's own read of it. 00A03C-00A048 are the two moves
    // and the rts, so Return(c) skips nothing else.)
    bool SpotFour(M68K &c) { // 00A03C (a4 the table, d1 the count's offset, d0 + the player's)
        if (!Four() || (c.d[1] & 0xFFFF) != 24) {
            return false;
        }
        const uint32_t table = c.a[4];
        for (uint32_t at = 24; at < 40; at += 2) {
            if (c.bus.Read16(table + at) != 0) {
                return false;
            }
        }
        const uint32_t offset = (c.d[0] & 0xFFFF) - 24;
        if (offset >= 16) { // (a player past the fourth: the game's own read)
            return false;
        }
        const unsigned player = offset / 4;
        uint16_t x, y;
        if (player < 3) {
            x = c.bus.Read16(table + 12 + player * 4);
            y = c.bus.Read16(table + 14 + player * 4);
        } else {
            // (the next lane below the three, as far as theirs are apart, in the middle of them)
            int xSum = 0, ys[3];
            for (uint32_t n = 0; n < 3; n++) {
                xSum += static_cast<int16_t>(c.bus.Read16(table + 12 + n * 4));
                ys[n] = static_cast<int16_t>(c.bus.Read16(table + 14 + n * 4));
            }
            std::sort(ys, ys + 3);
            int lane = ys[1] - ys[0] < ys[2] - ys[1] ? ys[1] - ys[0] : ys[2] - ys[1];
            lane = lane < 0x10 ? 0x10 : lane;
            x = static_cast<uint16_t>(xSum / 3);
            y = static_cast<uint16_t>(ys[2] + lane);
        }
        SetRam16(c.a[0] + 0x24, x);
        SetRam16(c.a[0] + 0x2C, y);
        Return(c);
        return true;
    }

    // 0E167A: the arrow over a player who comes back in (an object made at 008D2A: +8 the player, +4A its record; shown
    // 0xF0 frames). Its frame comes from the list at 230D34 by +8 (005D10: a frame is 0000, the picture, how long):
    // 1P, 2P, 3P (pictures 546C, 546E, 5470). The fourth's offset is 0: the list itself taken as a frame, then the
    // first's ("1P") 22 frames on. The board has the fourth's picture, "4P" (5472), which nothing names: with four it
    // is put as 005D2A puts the others', held past the arrow's time.
    constexpr uint16_t kFourArrow = 0x5472;
    bool ArrowFour(M68K &c) { // 0E16DC (005D10 returned)
        if (!Four() || Ram8(c.a[0] + 8) != 3) {
            return false;
        }
        SetRam16(c.a[0] + 0x40, 0);
        SetRam16(c.a[0] + 0x48, kFourArrow);
        SetRam16(c.a[0] + 0x4C, 0x0FFF); // (longer than the arrow lasts: no frame read after it)
        return false;
    }

    // 00D194 returned (to 00D02C's next): the fourth's part of it, as 00D208-00D242 do the third's (its two objects
    // after it as 00D0A2's part for the fourth has them: 00D158-00D192)
    bool SecondPassFour(M68K &c) {
        if (!Four()) {
            return false;
        }
        const uint32_t p = Player(3);
        if (Ram8(p) != 0 && Ram16(p + 0xA8) != 0) {
            CallKeeping(c, 0x01F932, [&] {
                SetLow8(c.d[0], Ram8(kControls + 3));
                c.a[0] = p;
            });
            if (Ram8(kVars + 0x20EA) != 0) {
                CallKeeping(c, 0x02C5EE, [&] { c.a[0] = kVars + 0x20EA; });
            }
            if (Ram8(kVars + 0x246A) != 0) {
                CallKeeping(c, 0x02C820, [&] { c.a[0] = kVars + 0x246A; });
            }
        }
        return false;
    }
} // namespace

void RegisterFourPanels(); // four_panels.cpp
void RegisterFourTally(); // four_tally.cpp

void RegisterFour() {
    RegisterFourPanels();
    RegisterFourTally();
    for (const Count &count : kCounts) {
        AddHook(count.address, "CountAsThree", CountAsThree);
    }
    for (const Check &check : kChecks) {
        AddHook(check.at, "CheckFour", CheckFour);
    }
    for (const Loop &loop : kLoops) {
        AddHook(loop.address, "LoopFour", LoopFour);
    }
    AddHook(0x00D030, "SecondPassFour", SecondPassFour);
    AddHook(0x086066, "CountFour", CountFour);
    AddHook(0x0BADFE, "LeastFour", LeastFour);
    AddHook(0x00A03C, "SpotFour", SpotFour);
    AddHook(0x0E16DC, "ArrowFour", ArrowFour);
    AddHook(0x037448, "HealthMarksFour", HealthMarksFour);
    AddHook(0x00DC7A, "ContinuesFour", ContinuesFour);
    // enemies
    AddHook(0x09645C, "PickFour", PickFour);
    AddHook(0x0AD64A, "PickFour", PickFour);
    AddHook(0x0E404C, "AttackFour", AttackFour);
    AddHook(0x0E3E22, "OneTargetFour", OneTargetFour);
    AddHook(0x0E3EF2, "TwoTargetsFour", TwoTargetsFour);
    // the button code before a stage, the ending
    AddHook(0x01ED16, "CodeCountFour", CodeCountFour);
    AddHook(0x01ED24, "CodeFour", CodeFour);
    AddHook(0x03D2CE, "EndingFour", EndingFour);
    AddHook(0x03DCA6, "EndingContinuedFour", EndingContinuedFour);
    // a coin chute each
    AddHook(0x001658, "ChuteFour", ChuteFour);
    AddHook(0x001844, "ServiceFour", ServiceFour);
    AddHook(0x005988, "CreditsFour", CreditsFour);
}

} // namespace cps2recomp
