// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// How much of a frame a CPS-2's 68000 gets, against a real board (make check-cps2-bus; docs/TIMING.md). No game data:
// the programs are put together here.
//
// The board's numbers are Coin-Op Collection's, published 2026-12-05 (their "SSF2XJ Bus Test", build 0.0.4, and
// "SSF2XJ Shared RAM Test", build 0.0.5, run on a 93646A-7 A-board and a 93646B-6 B-board, Super Street Fighter II X
// Japan 940311): how many times a loop runs in a frame, the mean of their two passes. Their test ROMs were not out when
// this was written, so the loops are remade from the numbers, as for the CPS-1 (tools/check_cps1_bus.cpp): MAME (11.8
// MHz, no waits, no DMA) was measured too, and its column comes out at whole clocks for every loop with one handler's
// time a frame (4,056 clocks) with the CPS-1 test's loops: sixteen of the instruction measured, addq.w #1,dn and bra.s.
//
//   check_cps2_bus [--table] [--limit PERCENT] [--sound-limit PERCENT] [--only NAME] [--off]
//   (--only: the probes whose names start so; --off: without the board's timing, each loop's clocks alone)
#include "archive.h"
#include "game.h"
#include "machine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace cps2recomp;

// (the machine alone is linked: no game, and no ROM set read)
namespace cps2recomp {
Game &TheGame() {
    static Game game;
    return game;
}
} // namespace cps2recomp
namespace recomp {
bool Archive::Open(const std::string &) { return false; }
bool Archive::Read(const Entry &, std::vector<uint8_t> &) const { return false; }
std::vector<std::string> ArchivePaths(const std::string &, const std::string &) { return {}; }
std::string WithoutArchiveEnding(const std::string &name) { return name; }
} // namespace recomp

namespace {

struct Program {
    std::vector<uint8_t> bytes = std::vector<uint8_t>(0x10000, 0);
    uint32_t at = 0x400;
    void Word(uint16_t w) {
        bytes[at++] = static_cast<uint8_t>(w >> 8);
        bytes[at++] = static_cast<uint8_t>(w);
    }
    void Long(uint32_t l) {
        Word(static_cast<uint16_t>(l >> 16));
        Word(static_cast<uint16_t>(l));
    }
    void Put(uint32_t address, uint32_t l) {
        const uint32_t kept = at;
        at = address;
        Long(l);
        at = kept;
    }
    void MoveWordTo(uint16_t value, uint32_t address) { // move.w #value,(address).l
        Word(0x33FC);
        Word(value);
        Long(address);
    }
};

struct Probe {
    const char *name;
    uint16_t op;         // the instruction measured, sixteen times ((a0) is `address`, d0 0)
    uint32_t address;
    uint16_t layers;     // the CPS-A's video control (800122)
    unsigned everyFrame; // the handler writes: 1 the palette's base, 2 the object table's, 3 the CPS-B's raster line
    double board;        // laps a frame, the board's
    double published;    // v2.0.0's, in percent of the board's, as Coin-Op Collection measured it
    enum Loop { Sixteen, Sequence, Jump, Walk } loop = Sixteen;
    int nops = 0; // after each of the sixteen
    int objects = -1; // the object list's length (-1: the test's own)
};

constexpr uint16_t kNop = 0x4E71, kReadW = 0x3010, kWriteW = 0x3080;
constexpr uint16_t kLayers = 0x02; // (what the test leaves the video control at but where it is named)

const Probe kProbes[] = {
    {"NOP ROM", kNop, 0, kLayers, 0, 2522.30, 2.69},
    {"NOP SEQ 16K", kNop, 0, kLayers, 0, 5.97, 2.63, Probe::Sequence},
    {"JUMP MISS", kNop, 0, kLayers, 0, 9784.90, 2.70, Probe::Jump},
    {"ROM READ", kReadW, 0x1000, kLayers, 0, 1383.64, 2.58},
    {"ROM WALK 64K", 0x3018, 0x1000, kLayers, 0, 1194.00, 2.64, Probe::Walk},
    {"WRAM READ", kReadW, 0xFF8000, kLayers, 0, 1383.64, 2.58},
    {"WRAM WRITE", kWriteW, 0xFF8000, kLayers, 0, 1383.64, 2.58},
    {"GFX READ", kReadW, 0x92F000, kLayers, 0, 1383.64, 2.58},
    {"GFX WRITE", kWriteW, 0x92F000, kLayers, 0, 1383.64, 2.58},
    {"OBJ READ", kReadW, 0x709000, kLayers, 0, 1413.67, 10.38},
    {"OBJ WRITE", kWriteW, 0x709000, kLayers, 0, 1413.67, 10.38},
    {"IO READ", kReadW, 0x804000, kLayers, 0, 1383.64, 2.58},
    {"CPSB READ", kReadW, 0x800150, kLayers, 0, 1383.64, 2.58},
    {"QSOUND READ", kReadW, 0x618000, kLayers, 0, 822.40, 89.75},
    {"RASTER IRQ", kNop, 0, kLayers, 3, 2520.30, 2.69},
    {"NOP VC0E", kNop, 0, 0x0E, 0, 2453.50, 2.27},
    {"NOP VC0F", kNop, 0, 0x0F, 0, 2442.50, 2.14},
    {"PAL DMA", kNop, 0, kLayers, 1, 2396.20, 2.79},
    {"OBJ DMA", kNop, 0, kLayers, 2, 2522.06, 2.69},
    {"GFX RD VC0F", kReadW, 0x92F000, 0x0F, 0, 1339.40, 2.08},
};

// The Shared RAM test: the object RAM's reads with n nops after each (OBJ RD +n), and the QSound's shared memory's
// (QS RD +n), so that they come at other places of what holds them up.
const Probe kSharedProbes[] = {
    {"NOP ROM", kNop, 0, kLayers, 0, 2522.30, 2.69},
    {"WRAM READ", kReadW, 0xFF8000, kLayers, 0, 1383.63, 2.59},
    {"OBJ RD +0", kReadW, 0x709000, kLayers, 0, 1413.66, 10.38},
    {"OBJ RD +1", kReadW, 0x709000, kLayers, 0, 947.00, 10.08, Probe::Sixteen, 1},
    {"OBJ RD +2", kReadW, 0x709000, kLayers, 0, 706.47, 10.79, Probe::Sixteen, 2},
    {"OBJ RD +3", kReadW, 0x709000, kLayers, 0, 579.00, 8.21, Probe::Sixteen, 3},
    {"OBJ RD +4", kReadW, 0x709000, kLayers, 0, 491.00, 6.38, Probe::Sixteen, 4},
    {"OBJ RD +5", kReadW, 0x709000, kLayers, 0, 418.00, 7.14, Probe::Sixteen, 5},
    {"OBJ RD +6", kReadW, 0x709000, kLayers, 0, 369.00, 6.22, Probe::Sixteen, 6},
    {"OBJ RD +7", kReadW, 0x709000, kLayers, 0, 320.00, 8.89, Probe::Sixteen, 7},
    {"OBJ EMPTY", kReadW, 0x709000, kLayers, 0, 1520.83, 2.61, Probe::Sixteen, 0, 0},
    {"OBJ FULL", kReadW, 0x709000, kLayers, 0, 1382.00, 12.91, Probe::Sixteen, 0, 1024},
    {"QS RD +0", kReadW, 0x618000, kLayers, 0, 822.52, 89.72},
    {"QS RD +1", kReadW, 0x618000, kLayers, 0, 612.96, 70.07, Probe::Sixteen, 1},
    {"QS RD +2", kReadW, 0x618000, kLayers, 0, 528.81, 48.01, Probe::Sixteen, 2},
    {"QS RD +3", kReadW, 0x618000, kLayers, 0, 458.42, 36.67, Probe::Sixteen, 3},
    {"QS RD +4", kReadW, 0x618000, kLayers, 0, 379.98, 37.46, Probe::Sixteen, 4},
    {"QS RD +5", kReadW, 0x618000, kLayers, 0, 332.64, 34.63, Probe::Sixteen, 5},
    {"QS RD +6", kReadW, 0x618000, kLayers, 0, 290.95, 34.71, Probe::Sixteen, 6},
    {"QS RD +7", kReadW, 0x618000, kLayers, 0, 277.73, 25.47, Probe::Sixteen, 7},
};

const char *g_only = nullptr;
// The test's own object list, which the probes but OBJ EMPTY and OBJ FULL read with: not published; 690 entries is what the
// board's numbers give, as the sprite engine's walk of it holds up the reads (M68K::ObjectWait)
constexpr int kObjects = 690;
// The handler: 4,056 clocks without waits, as MAME's column has it; its accesses (a wait each) by 2.0.0's published results
constexpr int kHandlerCount = 293, kHandlerNops = 260;

double Laps(const Probe &probe, bool timing) {
    RomSet roms;
    roms.board.cps1 = false;
    roms.board.qsound = true;
    roms.graphics.assign(0x10000, 0xFF);
    roms.soundProgram.assign(0x10000, 0);
    roms.soundProgram[0] = 0x18; // (the Z80: jr to itself)
    roms.soundProgram[1] = 0xFE;
    roms.samples.assign(0x40000, 0);

    Program p;
    p.MoveWordTo(probe.layers, 0x800122);
    p.MoveWordTo(0x003F, 0x800140 + roms.board.paletteControl); // (every palette page)
    p.Word(0x7000);                                             // moveq #0,d0
    p.Word(0x7E00);                                             // moveq #0,d7
    p.Word(0x41F9);                                             // lea address,a0
    p.Long(probe.address);
    p.Word(0x46FC); // move #$2000,sr
    p.Word(0x2000);
    if (probe.loop == Probe::Sequence || probe.loop == Probe::Jump) {
        p.Word(0x4EF9); // jmp
        p.Long(0x8000);
        p.at = 0x8000;
    }
    const uint32_t loop = p.at;
    auto again = [&] {
        p.Word(0x5247); // addq.w #1,d7
        const int32_t back = static_cast<int32_t>(loop) - static_cast<int32_t>(p.at + 2);
        p.Word(static_cast<uint16_t>(0x6000 | (back >= -128 ? back & 0xFF : 0)));
        if (back < -128) {
            p.Word(static_cast<uint16_t>(back));
        }
    };
    if (probe.loop == Probe::Jump) {
        for (const uint32_t to : {0xC000u, 0x8000u}) {
            p.Word(kNop);
            p.Word(0x5247);
            p.Word(0x4EF9);
            p.Long(to);
            p.at = 0xC000;
        }
    } else {
        for (int n = 0; n < (probe.loop == Probe::Sequence ? 8192 : 16); n++) {
            p.Word(probe.op);
            for (int nops = 0; nops < probe.nops; nops++) {
                p.Word(kNop);
            }
        }
        if (probe.loop == Probe::Walk) {
            p.Word(0x307C); // movea.w #1000,a0
            p.Word(0x1000);
            p.Word(kNop);
            p.Word(0xE648); // lsr.w #3,d0
        }
        again();
    }
    // The handler
    p.at = 0x2000;
    if (probe.everyFrame == 1) {
        p.MoveWordTo(0x9100, 0x80010A);
    } else if (probe.everyFrame == 2) {
        p.MoveWordTo(0x9200, 0x800100);
    } else if (probe.everyFrame == 3) {
        p.MoveWordTo(100, 0x800150); // (a raster interrupt at line 100)
    }
    const int taken = probe.everyFrame ? 5 : 0; // (the write is five nops' time)
    p.Word(0x3C3C);                             // move.w #n,d6
    p.Word(static_cast<uint16_t>(kHandlerCount));
    p.Word(0x51CE); // dbf d6,itself
    p.Word(0xFFFE);
    for (int n = 0; n < kHandlerNops - taken; n++) {
        p.Word(kNop);
    }
    p.Word(0x4E73); // rte
    p.Put(0, 0xFFFF00);
    p.Put(4, 0x400);
    for (uint32_t vector = 25; vector < 32; vector++) {
        p.Put(vector * 4, 0x2000);
    }
    // The raster interrupt's (level 4): 171 clocks without waits, by MAME's column, the interrupt and rte counted
    p.at = 0x3000;
    for (int n = 0; n < 27; n++) {
        p.Word(kNop);
    }
    p.Word(0x4E73); // rte
    p.Put(28 * 4, 0x3000);
    roms.program = roms.opcodes = p.bytes;

    Machine machine(roms);
    machine.SetBoardTiming(timing);
    machine.ownPicture = false;
    {   // (both banks: the list, and its end)
        const int objects = probe.objects >= 0 ? probe.objects : kObjects;
        for (int bank = 0; bank < 2; bank++) {
            for (int n = 0; n < 0x400; n++) {
                uint8_t *e = &machine.objectRam[bank * 0x2000 + n * 8];
                e[2] = n < objects ? 0x00 : 0x80;
                e[6] = n < objects ? 0x00 : 0xFF;
            }
        }
    }
    for (int n = 0; n < 10; n++) {
        machine.RunFrame();
        machine.audio.clear();
    }
    uint32_t laps = 0;
    constexpr int kFrames = 600;
    for (int n = 0; n < kFrames; n++) {
        const uint32_t before = machine.cpu.d[7];
        machine.RunFrame();
        laps += (machine.cpu.d[7] - before) & 0xFFFF;
        machine.audio.clear();
    }
    return static_cast<double>(laps) / kFrames;
}

} // namespace

int main(int argc, char **argv) {
    double limit = 1e9, soundLimit = 1e9;
    bool table = false, off = false;

    for (int n = 1; n < argc; n++) {
        if (!strcmp(argv[n], "--limit") && n + 1 < argc) {
            limit = atof(argv[++n]);
        } else if (!strcmp(argv[n], "--sound-limit") && n + 1 < argc) {
            soundLimit = atof(argv[++n]);
        } else if (!strcmp(argv[n], "--only") && n + 1 < argc) {
            g_only = argv[++n];
        } else if (!strcmp(argv[n], "--table")) {
            table = true;
        } else if (!strcmp(argv[n], "--off")) { // (no board timing: each loop's clocks alone)
            off = true;
        }
    }
    bool failed = false;
    auto run = [&](const char *title, const Probe *probes, int count, double most) {
        printf(table ? "\n%s\n\n| Probe | Board | Port | Port against the board | v2.0.0, as published |\n| --- | ---: | ---: | ---: | ---: |\n"
                     : "\n%s\n",
               title);
        double sum = 0, worst = 0, apart = 0;
        int within1 = 0, within01 = 0;
        for (int n = 0; n < count; n++) {
            const Probe &probe = probes[n];
            if (g_only && strncmp(probe.name, g_only, strlen(g_only))) {
                continue;
            }
            const double laps = std::round(Laps(probe, !off) * 100) / 100;
            const double percent = (laps / probe.board - 1) * 100;
            printf(table ? "| %s | %.2f | %.2f | %+.2f%% | %+.2f%% |\n" : "%-14s board %9.2f  port %9.2f  %+8.3f%%  (v2.0.0 %+.2f%%)\n", probe.name,
                   probe.board, laps, percent, probe.published);
            sum += std::fabs(percent);
            worst = std::max(worst, std::fabs(percent));
            apart = std::max(apart, std::fabs(percent - probe.published));
            within1 += std::fabs(percent) <= 1;
            within01 += std::fabs(percent) <= 0.1;
        }
        printf("\n%d probes: %.3f%% from the board on average, %.3f%% at worst; %d within 1%%, %d within 0.1%%\n", count, sum / count, worst,
               within1, within01);
        printf("(largest difference from v2.0.0's published results: %.3f points)\n", apart);
        if (worst > most) {
            printf("FAILED: further from the board than %.2f%%\n", most);
            failed = true;
        }
    };
    constexpr int kShared = static_cast<int>(sizeof(kSharedProbes) / sizeof(kSharedProbes[0]));
    run("The Bus Test", kProbes, static_cast<int>(sizeof(kProbes) / sizeof(kProbes[0])), limit);
    run("The Shared RAM Test: the object RAM", kSharedProbes, 12, limit);
    run("... and the QSound's shared memory", kSharedProbes + 12, kShared - 12, soundLimit);
    return failed ? 1 : 0;
}
