// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Armored Warriors: the bonus count with a column per player after some sections, with four. The program has the
// count for one, two and three (037B5C, by the players in, A5+1DF; four.cpp takes four as three), and three's (0382CC)
// has each player's column 16 text columns on from the one before, written out for each with its own places: the
// label ("1P", 0382E4), the bonus's picture and its count (x1, 038308, 0384B8), the bonus (00005826's big digits,
// 038580).
//
// Three's count, a frame at a time (03844E): each player's step (+120: 0 begin, 2 count, 4 "PERFECT", 6 "WIN", 8
// wait), with a timer each (A5-4601, -4600, -45FF). Counting, every 3 frames after the first 60 a player's count goes
// down by one and 1000 goes into its bonus and its score (038994), with the count's tick (002606); one whose count is
// out sets its bit in A5-45FE, and with all three (7) they go on. "PERFECT" (20000 each, 0386C6) is the first's to
// decide, the others' to follow (A5-45FC); "WIN" (20000 more, with "WIN" under the column: the text 45, 42, 46 at
// 00507A) goes to those with the most (A5-45FB: a bit each, 1, 2, 4, worked out at 0382DE), as the first's timer
// runs out.
//
// With four:
// - the three columns are put 12 columns apart (kColumns: each place the count names moved by its column, 4k + 2 to
//   the left), so that a fourth fits on the right, and so is each "WIN" (WinTextFour);
// - the fourth's column is drawn as the third's is, 12 columns on, with the game's own routines (038946, 03896C,
//   0389E4, 005826) when the count begins (TallyFour);
// - the fourth counts as the others do, its step (+120 of its record) and timer (+127, a byte the program never
//   uses) run between the second's and the third's (StepFour, as the third's would be): the same ticks, the
//   "PERFECT" when the others have it, the "WIN" when it has the most (bit 8 of A5-45FB, WinFour); the others wait
//   for it as for each other (HoldFour).
#include "armwar.h"
#include "hook_calls.h"

namespace cps2recomp {

bool FourPlayers(); // four.cpp

namespace {
    using namespace armwar;

    constexpr uint32_t kColumn = 0x80, kVideo = 0x900000;
    // The count's big label digits (2 x 2 tiles, 038946): "1" 50C, "2" 50E, "3" 580 (0382F0, 03835C, 0383DC); "4" after it
    constexpr uint16_t kFourDigit = 0x0582;

    bool FourCount() {
        return FourPlayers() && Ram8(kInGame) == 4;
    }

    // Where three's count names a place in the text screen (lea $90xxxx,aN): the instruction after it, and N
    struct Place {
        uint32_t address;
        uint8_t reg;
    };
    constexpr Place kColumns[] = {
        {HookAt(0x0382EA), 4}, {HookAt(0x03830E), 4}, {HookAt(0x038322), 4}, {HookAt(0x038334), 4}, {HookAt(0x038356), 4},
        {HookAt(0x03837A), 4}, {HookAt(0x03838E), 4}, {HookAt(0x0383A0), 4}, {HookAt(0x0383D6), 4}, {HookAt(0x0383FA), 4},
        {HookAt(0x03840E), 4}, {HookAt(0x038420), 4}, {HookAt(0x0384BE), 4}, {HookAt(0x0384C8), 4}, {HookAt(0x0384EA), 4},
        {HookAt(0x0384F4), 4}, {HookAt(0x03850E), 4}, {HookAt(0x038518), 4}, {HookAt(0x03857C), 4}, {HookAt(0x038586), 1},
        {HookAt(0x0385E6), 4}, {HookAt(0x0385F0), 1}, {HookAt(0x038648), 4}, {HookAt(0x038652), 1}, {HookAt(0x0386D2), 1},
        {HookAt(0x038744), 1}, {HookAt(0x03876C), 1}, {HookAt(0x0387CC), 1}, {HookAt(0x038830), 1}, {HookAt(0x03888C), 1},
    };

    // The column a place of three's count goes to with four: player k's (k = its column / 16) 4k + 2 to the left
    uint32_t Moved(uint32_t at) {
        const uint32_t column = (at - kVideo) / kColumn;
        const uint32_t k = column / 16 > 2 ? 2 : column / 16;
        return at - (4 * k + 2) * kColumn;
    }
    // The fourth's place for one of the third's: 12 columns on from the third's with four
    uint32_t Fourth(uint32_t third) {
        return Moved(third) + 12 * kColumn;
    }

    bool ColumnFour(M68K &c) {
        if (!FourCount()) {
            return false;
        }
        for (const Place &place : kColumns) {
            if (place.address == c.pc) {
                c.a[place.reg] = Moved(c.a[place.reg]);
                break;
            }
        }
        return false;
    }

    // A sum of BCD longs
    uint32_t BcdAdd(uint32_t a, uint32_t b) {
        uint32_t sum = 0, carry = 0;
        for (int digit = 0; digit < 8; digit++) {
            const uint32_t d = ((a >> (4 * digit)) & 0xF) + ((b >> (4 * digit)) & 0xF) + carry;
            carry = d > 9 ? 1 : 0;
            sum |= (d > 9 ? d - 10 : d) << (4 * digit);
        }
        return sum;
    }

    // The bonus shown in a column (+138, BCD) at the third's place for it (9011D0), in big digits (005826)
    void DrawBonus(M68K &c, uint32_t p) {
        CallKeeping(c, 0x005826, [&] {
            c.a[1] = Fourth(0x9011D0);
            c.d[0] = Ram32(p + 0x138);
            SetLow16(c.d[2], 3);
        });
    }
    // Its count (+109, "x1") at the third's place for it (9014C4: 0389E4)
    void DrawCount(M68K &c, uint32_t p) {
        CallKeeping(c, 0x0389E4, [&] {
            c.a[0] = p;
            c.a[4] = Fourth(0x9014C4);
        });
    }
    // An amount (BCD) into its score, as 038598-0385AC put 1000 in: +138 the amount for 00550E and 00551E, then
    // what it was
    void IntoScore(M68K &c, uint32_t p, uint32_t amount) {
        const uint32_t shown = Ram32(p + 0x138);
        SetRam32(p + 0x138, amount);
        CallKeeping(c, 0x00550E, [&] {
            c.a[0] = p;
            c.a[3] = p + 0x13C;
        });
        CallKeeping(c, 0x00551E, [&] { c.a[0] = p; });
        SetRam32(p + 0x138, shown);
    }
    // 20000 into its bonus and its score (the "PERFECT" and the "WIN", as 038744-038796 for the third)
    void Bonus20000(M68K &c, uint32_t p) {
        SetRam32(p + 0x138, BcdAdd(Ram32(p + 0x138), 0x20000));
        DrawBonus(c, p);
        IntoScore(c, p, 0x20000);
    }

    // "WIN" in big letters (2 x 2 tiles: 094A, 0100, 00C4, 00CE, colour 1; the text 45, 42, 46 at F67D6, F67AC,
    // F67E4) from a column, at row 11, as 00507A draws it
    void DrawWin(uint32_t column) {
        constexpr uint16_t kTiles[] = {0x094A, 0x0100, 0x00C4, 0x00CE};
        uint32_t at = kVideo + column * kColumn + 0x11 * 4;
        for (const uint16_t tile : kTiles) {
            SetRam16(at, tile);
            SetRam16(at + 2, 1);
            SetRam16(at + 0x80, static_cast<uint16_t>(tile + 1));
            SetRam16(at + 0x82, 1);
            SetRam16(at + 4, static_cast<uint16_t>(tile + 0x10));
            SetRam16(at + 6, 1);
            SetRam16(at + 0x84, static_cast<uint16_t>(tile + 0x11));
            SetRam16(at + 0x86, 1);
            at += 2 * kColumn;
        }
    }
    // Three's "WIN" columns (the texts' first: 3, 0x13, 0x24), and where each goes with four
    constexpr uint32_t kWinColumn[] = {0x03, 0x13, 0x24};
    uint32_t WinColumn(int player) {
        return (Moved(kVideo + kWinColumn[player] * kColumn) - kVideo) / kColumn;
    }

    // The fourth's step and timer in its record, the tally's own (A5-45FE, -45FC, -45FB, -4601) and the first's step
    constexpr uint32_t kStep = 0x120, kTimer = 0x127, kCount = 0x109;
    constexpr uint32_t kDone = kVars - 0x45FE, kPerfect = kVars - 0x45FC, kWins = kVars - 0x45FB,
                       kFirstTimer = kVars - 0x4601;

    // 0382DE (three's count begins): the fourth's column, as 0383CC-038420 draws the third's; its step to begin
    bool TallyFour(M68K &c) {
        if (!FourCount()) {
            return false;
        }
        const uint32_t p = Player(3);
        const uint16_t colour = Ram8(p + 0x183);
        const auto Draw2x2 = [&](uint32_t at, uint16_t tile, uint16_t tileColour) {
            CallKeeping(c, 0x038946, [&] {
                c.a[4] = at;
                SetLow16(c.d[0], tile);
                SetLow16(c.d[1], tileColour);
            });
        };
        Draw2x2(Fourth(0x9013B8) - kColumn, kFourDigit, colour); // ("4", where the third's "3" is but a column left:
        Draw2x2(Fourth(0x9013B8) + kColumn, 0x056A, colour);     //  the third's label is a column right of the others')
        const bool four = Ram8(kStage) == 4;
        CallKeeping(c, 0x03896C, [&] {
            c.a[4] = Fourth(0x901244);
            SetLow16(c.d[0], four ? 0x16C0 : 0x16E0);
            SetLow16(c.d[1], four ? 0x1A : 0x12);
        });
        SetRam16(Fourth(0x901448), 0x58);
        SetRam16(Fourth(0x901448) + 2, 0);
        SetRam8(p + kStep, 0);
        return false;
    }

    // 038448 (three's "WIN" worked out): the fourth's, against the most of the three
    bool WinFour(M68K &c) {
        if (!FourCount()) {
            return false;
        }
        uint8_t most = 0;
        for (int n = 0; n < 3; n++) {
            most = Ram8(Player(n) + kCount) > most ? Ram8(Player(n) + kCount) : most;
        }
        const uint8_t count = Ram8(Player(3) + kCount);
        if (count > most) {
            SetRam8(kWins, 8);
        } else if (count == most && count != 0) {
            SetRam8(kWins, Ram8(kWins) | 8);
        }
        return false;
    }

    // 03847E (the second's step done, the third's to come): the fourth's, as 0384A0-0388B4 have the third's
    bool StepFour(M68K &c) {
        if (!FourCount()) {
            return false;
        }
        const uint32_t p = Player(3);
        switch (Ram8(p + kStep)) {
        case 0: // (0384A0: its bonus 0, its count drawn, 60 frames to the first tick)
            SetRam8(p + kStep, 2);
            SetRam32(p + 0x138, 0);
            DrawCount(c, p);
            CallKeeping(c, 0x038946, [&] {
                c.a[4] = Fourth(0x9015D0);
                SetLow16(c.d[0], 0x80);
                SetLow16(c.d[1], 3);
            });
            SetRam8(p + kTimer, 0x3C);
            break;
        case 2: // (03852C: on when every count is out)
            if (Ram8(kDone) == 7 && Ram8(p + kCount) == 0) {
                SetRam8(p + kStep, 4);
            } else if (Ram8(p + kCount) != 0) {
                SetRam8(p + kTimer, static_cast<uint8_t>(Ram8(p + kTimer) - 1));
                if (Ram8(p + kTimer) == 0) {
                    SetRam8(p + kTimer, 3);
                    CallKeeping(c, 0x038994, [&] { c.a[0] = p; }); // (one off its count, 1000 on its bonus)
                    DrawCount(c, p);
                    DrawBonus(c, p);
                    IntoScore(c, p, 0x1000);
                    // (the tick: the third's step makes it when the third counts too, at the same frames)
                    if (Ram8(Player(2) + kCount) == 0 || Ram8(Player(2) + kStep) != 2) {
                        CallKeeping(c, 0x002606);
                    }
                }
            }
            break;
        case 4: // (038728: the "PERFECT" when the first has given it, 1, or not, FF)
            if (Ram8(kPerfect) != 0) {
                if ((Ram8(kPerfect) & 0x80) == 0) {
                    Bonus20000(c, p);
                }
                SetRam8(p + kStep, 6);
            }
            break;
        case 6: // (0387FE: the "WIN" as the first's timer runs out, before the third sets it again)
            if (Ram8(kFirstTimer) == 0) {
                SetRam8(p + kStep, 8);
                if (Ram8(kWins) & 8) {
                    DrawWin(WinColumn(2) + 12);
                    Bonus20000(c, p);
                    CallKeeping(c, 0x002606);
                }
            }
            break;
        default:
            break;
        }
        return false;
    }

    // 038532 (cmpi.b #7,A5-45FE: every count out?): not while the fourth's is counting (on as for one not out, 038554)
    bool HoldFour(M68K &c) {
        if (FourCount() && Ram8(Player(3) + kStep) == 2 && Ram8(Player(3) + kCount) != 0) {
            c.pc = 0x038554;
            return true;
        }
        return false;
    }

    // 0387BC, 038820, 03887C (jsr 00507A: "WIN" under the first's, second's, third's column): with four, under the
    // column where it is
    bool WinText(M68K &c, int player, uint32_t next) {
        if (!FourCount()) {
            return false;
        }
        DrawWin(WinColumn(player));
        c.pc = next;
        return true;
    }
    bool WinTextFirst(M68K &c) {
        return WinText(c, 0, 0x0387C0);
    }
    bool WinTextSecond(M68K &c) {
        return WinText(c, 1, 0x038824);
    }
    bool WinTextThird(M68K &c) {
        return WinText(c, 2, 0x038880);
    }
} // namespace

void RegisterFourTally() {
    for (const Place &place : kColumns) {
        AddHook(place.address, "ColumnFour", ColumnFour);
    }
    AddHook(0x0382DE, "TallyFour", TallyFour);
    AddHook(0x038448, "WinFour", WinFour);
    AddHook(0x03847E, "StepFour", StepFour);
    AddHook(0x038532, "HoldFour", HoldFour);
    AddHook(0x0387BC, "WinTextFirst", WinTextFirst);
    AddHook(0x038820, "WinTextSecond", WinTextSecond);
    AddHook(0x03887C, "WinTextThird", WinTextThird);
}

} // namespace cps2recomp
