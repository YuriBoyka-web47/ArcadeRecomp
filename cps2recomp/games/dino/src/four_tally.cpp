// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Cadillacs and Dinosaurs' fourth player (four.cpp): its column in the stage's end tally.
//
// The tally is a task (00B97E, A6 A5+735E) with a record of 0x20 for each player's column (A5+737E, 739E, 73BE: +0 its
// place in the text screen, +6 shown, +8 and +A where its counting objects go, +C its bonus, +18 how much of it goes to
// the score each frame, and a byte for each thing it was the best at: +4 health, +5 +10B, +7 +C0, +10 +10C, +17 the
// bonus; +16 still counting). A5+4E4 has a bit for each player in the stage (the fourth's bit 3, as 0071E4 sets it by
// the place); 00BA76 and 00BAD2 give the columns their places from tables of three by how many are up (A5+4EF), and
// each step (00BBFC's, by A6+1) does each shown column's part by name, the best of each thing found by comparing the
// three. The fourth's column is kPanel4: with four in the stage the four columns are 12 of the text screen's apart, else
// the fourth's is the next of the game's; its part is done after the third's, and the bests are found among the four.
#include "four.h"

namespace cps2recomp::dino::four {

namespace {
    uint32_t Column(int n) {
        return n < 3 ? kVars + 0x737E + static_cast<uint32_t>(n) * 0x20 : kPanel4;
    }
    bool InTally() {
        return g_four && (Ram8(kVars + 0x4E4) & 8) != 0;
    }
    bool Shown4() {
        return g_four && Ram8(kPanel4 + 6) != 0;
    }
    int InStage() {
        int k = 0;
        for (int n = 0; n < 4; n++) {
            k += (Ram8(kVars + 0x4E4) >> n) & 1;
        }
        return k;
    }
    constexpr int kColumns[4] = {1, 13, 25, 37}; // (the text screen's, with four: 10 used of each 12)

    bool TallyClearFour(M68K &c) { // 00B9BC, the rts of 00B9B0 (the three cleared)
        if (g_four) {
            for (uint32_t n = 0; n < 0x20; n++) {
                SetRam8(kPanel4 + n, 0);
            }
        }
        return false;
    }
    bool TallyBonusFour(M68K &c) { // 00BA54, after the three's +C cleared and +18 set
        if (g_four) {
            SetRam32(kPanel4 + 0x0C, 0);
            SetRam32(kPanel4 + 0x18, 0x100);
        }
        return false;
    }
    bool TallyInFour(M68K &c) { // 00BBFA, the rts of 00BBC0 (+6 for each in the stage and up)
        if (InTally() && Ram8(kFourth + 4) != 0) {
            SetRam8(kPanel4 + 6, 1);
        }
        return false;
    }
    // 00BA76: each column's place in the text screen; 00BAD2: where its objects go, from a table by the step
    bool TallyTextFour(M68K &c) { // 00BAAC, the rts
        if (!InTally()) {
            return false;
        }
        const bool four = InStage() == 4;
        const uint32_t row = 0x00BAAE + Ram8(kVars + 0x4EF) * 12u;
        for (int n = 0, j = 0; n < 4; n++) {
            if (Ram8(kVars + 0x4E4) & (1 << n)) {
                SetRam32(Column(n), four ? 0x90A018 + static_cast<uint32_t>(kColumns[j]) * 0x80 : c.Read(row + j * 4u, 2));
                j++;
            }
        }
        return false;
    }
    bool TallyPlacesFour(M68K &c) { // 00BB22, the rts
        if (!InTally()) {
            return false;
        }
        const bool four = InStage() == 4;
        const uint32_t table = 0x00BB24 + c.Read(0x00BB24 + Ram8(c.a[6] + 1), 1);
        const uint32_t row = table + Ram8(kVars + 0x4EF) * 12u;
        for (int n = 0, j = 0; n < 4; n++) {
            if (Ram8(kVars + 0x4E4) & (1 << n)) {
                const uint32_t col = Column(n);
                if (four) {
                    SetRam16(col + 8, static_cast<uint16_t>(0x90 + kColumns[j] * 8));
                    SetRam16(col + 0x0A, static_cast<uint16_t>(c.Read(table + 2 * 12 + 2, 1)));
                } else {
                    SetRam16(col + 8, static_cast<uint16_t>(c.Read(row + j * 4u, 1)));
                    SetRam16(col + 0x0A, static_cast<uint16_t>(c.Read(row + j * 4u + 2, 1)));
                }
                j++;
            }
        }
        return false;
    }

    // Each step's part for each shown column (A3 the column, A4 the player): the fourth's after the third's
    void PartFour(M68K &c, uint32_t routine) {
        CallKeeping(c, routine, [&] { c.a[3] = kPanel4, c.a[4] = kFourth; });
    }
    struct Part {
        uint32_t address, routine;
    };
    constexpr Part kParts[] = {
        {HookAt(At(0x00BDC8)), 0x00BE54}, // (+10B)
        {HookAt(At(0x00BEF4)), 0x00BF44}, // (+C0)
        {HookAt(At(0x00BFF0)), 0x00C07C}, // (+10C)
        {HookAt(At(0x00C118)), 0x00C128}, // (cleared)
        {HookAt(At(0x00C494)), 0x00C4A0}, // (cleared at the end)
    };
    bool PartsFour(M68K &c) {
        if (!Shown4()) {
            return false;
        }
        for (const Part &p : kParts) {
            if (p.address == c.pc) {
                PartFour(c, p.routine);
                break;
            }
        }
        return false;
    }
    bool HealthPartFour(M68K &c) { // 00BC8A (+14 set for each, shown or not)
        if (g_four) {
            SetRam16(kPanel4 + 0x14, 0x50);
            if (Shown4()) {
                PartFour(c, 0x00BD26);
            }
        }
        return false;
    }
    bool BonusPartFour(M68K &c) { // 00C1AA
        if (Shown4()) {
            SetRam8(kPanel4 + 0x16, 1);
            PartFour(c, 0x00C23A);
        }
        return false;
    }
    bool CountPartFour(M68K &c) { // 00C38E: the bonus counted into the score, while +16
        if (Shown4() && Ram8(kPanel4 + 0x16) != 0) {
            PartFour(c, 0x00C3EE);
            PartFour(c, 0x00C3A8);
        }
        return false;
    }
    bool TallyCountedFour(M68K &c) { // 00C39A (bne: any still counting)
        if (g_four) {
            const uint8_t v = static_cast<uint8_t>(c.d[0] | Ram8(kPanel4 + 0x16));
            SetByte(c, 0, v);
        }
        return false;
    }

    // The best of each thing among the shown (from 0, as the game's: one under it is not a best), each with as much
    // given the column's byte. (The game's way with three can miss one of two as good; with four, all of them.)
    enum class Of : uint8_t { kHealth, k10B, k10C, kBonus };
    int32_t Value(int n, Of of) {
        const uint32_t p = Record(n), col = Column(n);
        switch (of) {
        case Of::kHealth: return static_cast<int16_t>(Ram16(p + 0x6C));
        case Of::k10B: return Ram8(p + 0x10B);
        case Of::k10C: return static_cast<int16_t>(Ram16(p + 0x10C));
        case Of::kBonus: return static_cast<int32_t>(Ram32(col + 0x0C));
        }
        return 0;
    }
    void Best(Of of, uint32_t field) {
        int32_t best = 0;
        for (int n = 0; n < 4; n++) {
            if (Ram8(Column(n) + 6) != 0 && Value(n, of) > best) {
                best = Value(n, of);
            }
        }
        for (int n = 0; n < 4; n++) {
            if (Ram8(Column(n) + 6) != 0 && Value(n, of) == best) {
                SetRam8(Column(n) + field, 1);
            }
        }
    }
    struct Bests {
        uint32_t address;
        Of of;
        uint8_t field;
    };
    constexpr Bests kBests[] = {
        {HookAt(At(0x00BC96)), Of::kHealth, 0x04},
        {HookAt(At(0x00BDD4)), Of::k10B, 0x05},
        {HookAt(At(0x00BFFC)), Of::k10C, 0x10},
        {HookAt(At(0x00C1BA)), Of::kBonus, 0x17},
    };
    bool BestFour(M68K &c) {
        if (!Shown4()) {
            return false;
        }
        for (const Bests &b : kBests) {
            if (b.address != c.pc) {
                continue;
            }
            // (the first's health given to 00D860 as the game does, which may play a sound by chance)
            if (b.of == Of::kHealth && Ram8(Column(0) + 6) != 0 && Value(0, Of::kHealth) >= 0) {
                CallKeeping(c, 0x00D860, [&] { c.d[0] = static_cast<uint16_t>(Value(0, Of::kHealth)); });
            }
            Best(b.of, b.field);
            c.cycles += 200;
            Return(c);
            return true;
        }
        return false;
    }
    // 00BF00: the last shown with +C0 is given +7
    bool LastFour(M68K &c) { // 00BF30 (tst.w d1: the one found, times 4, or -1)
        if (Shown4() && Ram8(kFourth + 0xC0) != 0) {
            SetRam8(kPanel4 + 7, 1);
            c.cycles += 20;
            Return(c);
            return true;
        }
        return false;
    }
} // namespace

void RegisterTally() {
    AddHook(At(0x00B9BC), "TallyClearFour", TallyClearFour);
    AddHook(At(0x00BA54), "TallyBonusFour", TallyBonusFour);
    AddHook(At(0x00BBFA), "TallyInFour", TallyInFour);
    AddHook(At(0x00BAAC), "TallyTextFour", TallyTextFour);
    AddHook(At(0x00BB22), "TallyPlacesFour", TallyPlacesFour);
    for (const Part &p : kParts) {
        AddHook(p.address, "PartsFour", PartsFour);
    }
    AddHook(At(0x00BC8A), "HealthPartFour", HealthPartFour);
    AddHook(At(0x00C1AA), "BonusPartFour", BonusPartFour);
    AddHook(At(0x00C38E), "CountPartFour", CountPartFour);
    AddHook(At(0x00C39A), "TallyCountedFour", TallyCountedFour);
    for (const Bests &b : kBests) {
        AddHook(b.address, "BestFour", BestFour);
    }
    AddHook(At(0x00BF30), "LastFour", LastFour);
}

} // namespace cps2recomp::dino::four
