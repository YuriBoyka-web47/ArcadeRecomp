// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// How much of a frame a 12 MHz CPS-1's 68000 gets, against a real board (make check-cps1-bus; docs/TIMING.md). No game
// data: the programs are put together here.
//
// The board's numbers are Coin-Op Collection's, published 2026-12-02 (their "SF2HF Bus Test", build 0.0.2, run on a
// CPS1 89626A-4 DASH board): how many times a loop runs in a frame, 600 frames averaged. Their test ROM was not out when
// this was written, so its loops are remade from the numbers: MAME (no waits, no DMA) and jtcps1 with Turbo on (the
// waits, no DMA) were measured too, and both their columns come out at whole clocks for every loop with one handler's
// time a frame, which only these loops do: sixteen of the instruction measured, addq.w #1,dn and bra.s
// (NOP: 78 clocks without waits and 97 with; a read or a write of a word 142 and 177; of a long word 206 and 257).
// The handler takes 4,796 clocks without waits and 5,970 with.
//
//   check_cps1_bus [--table] [--limit PERCENT]   (fails if a probe is further from the board than the limit)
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
    enum Loop { Sixteen, Sequence, Jump, Walk, Multiply, WorkRam } loop = Sixteen;
    int nops = 0; // after each of the sixteen
};

// The loops that are not sixteen of `op`, by the clocks and bus accesses that MAME's and jtcps1's columns give them:
//   Sequence  8,192 nops (16 KB of program), 4.42 laps a frame
//   Jump      20 clocks, all of them 5 fetches: a nop, addq.w #1,dn and a jmp to a long address, two places taking turns
//   Walk      166 clocks and 39 accesses: 16 reads going up through the ROM; how theirs brings the address round is not
//             known, only its time (24 clocks, 4 fetches: here the address set again, and two that do nothing)
//   Multiply  174 clocks and 43 accesses: 8 times 20 clocks of nothing but accesses (jtcps1's clock more for a write says 8
//             writes in MULT and in MULT WRITES, none in the others): `op` a write and a read, a write, a read or nops
//   WorkRam   sixteen of `op`, run from the work RAM

constexpr uint16_t kNop = 0x4E71, kReadW = 0x3010, kWriteW = 0x3080, kReadL = 0x2010, kWriteL = 0x2080;

const Probe kProbes[] = {
    {"NOP ROM", kNop, 0, 0x02, 0, 1866.56, 2.80},
    {"ROM READ", kReadW, 0x1000, 0x02, 0, 1023.00, 2.79},
    {"WRAM READ", kReadW, 0xFF8000, 0x02, 0, 1023.00, 2.79},
    {"WRAM WRITE", kWriteW, 0xFF8000, 0x02, 0, 1023.00, -5.73},
    {"WRAM READ.L", kReadL, 0xFF8000, 0x02, 0, 704.81, 2.75},
    {"WRAM WRITE.L", kWriteL, 0xFF8000, 0x02, 0, 704.81, -8.63},
    {"GFX READ", kReadW, 0x92F000, 0x02, 0, 1023.00, 2.79},
    {"GFX WRITE", kWriteW, 0x92F000, 0x02, 0, 1023.00, -5.73},
    {"CPSA WRITE", kWriteW, 0x800118, 0x02, 0, 1023.00, 2.79},
    {"CPSB READ", kReadW, 0x800150, 0x02, 0, 1023.00, 2.79},
    {"CPSB WRITE", kWriteW, 0x80014A, 0x02, 0, 1023.00, 2.79},
    {"IO READ", kReadW, 0x800000, 0x02, 0, 1023.00, 2.79},
    {"NOP VC0E", kNop, 0, 0x0E, 0, 1814.85, 2.39},
    {"NOP VC0F", kNop, 0, 0x0F, 0, 1806.68, 2.13},
    {"PAL DMA", kNop, 0, 0x02, 1, 1771.91, 2.91},
    {"OBJ DMA", kNop, 0, 0x02, 2, 1866.34, 0.69},
    {"GFX RD VC0F", kReadW, 0x92F000, 0x0F, 0, 991.05, 2.03},
    {"GFX RD VC03", kReadW, 0x92F000, 0x03, 0, 1019.49, 2.44},
    {"GFX RD VC06", kReadW, 0x92F000, 0x06, 0, 998.53, 2.81},
    {"GFX RD VC0A", kReadW, 0x92F000, 0x0A, 0, 1019.02, 2.38},
    {"GFX RD VC0E", kReadW, 0x92F000, 0x0E, 0, 994.56, 2.39},
    {"NOP VC03", kNop, 0, 0x03, 0, 1858.41, 2.54},
    {"NOP VC06", kNop, 0, 0x06, 0, 1822.23, 2.80},
    {"NOP VC0A", kNop, 0, 0x0A, 0, 1859.38, 2.38},
    {"NOP SEQ 16K", kNop, 0, 0x02, 0, 4.42, 2.79, Probe::Sequence},
    {"JUMP MISS", kNop, 0, 0x02, 0, 7237.85, 2.86, Probe::Jump},
    {"NOP WRAM", kNop, 0, 0x02, 0, 1866.56, 2.80, Probe::WorkRam},
    {"ROM WALK 64K", 0x3018, 0x1000, 0x02, 0, 882.89, 2.83, Probe::Walk},
    {"LATCH WRITE", kWriteW, 0x800180, 0x02, 0, 1023.00, 2.79},
    {"LATCH2 WRITE", kWriteW, 0x800188, 0x02, 0, 1023.00, 2.79},
    {"NOP VC3F", kNop, 0, 0x3F, 0, 1806.68, 2.13},
    {"RASTER IRQ", kNop, 0, 0x02, 3, 1866.28, 2.79},
    {"RASTER READ", kReadW, 0x800152, 0x02, 0, 1023.00, 2.79},
    {"MULT", 1, 0x800140, 0x02, 0, 834.32, 2.80, Probe::Multiply},
    {"MULT WRITES", 2, 0x800140, 0x02, 0, 834.31, 2.80, Probe::Multiply},
    {"MULT READS", 3, 0x800140, 0x02, 0, 834.32, 2.80, Probe::Multiply},
    {"MULT FETCHES", 4, 0x800140, 0x02, 0, 834.31, 2.80, Probe::Multiply},
};

// Cadillacs and Dinosaurs' test, on a board of it (World 930201: the same 12 MHz A-board with another PAL, and the QSound
// board, the 92636D): the A-board's loops again, and the QSound board's. QSOUND READ is the memory its Z80 shares; QS RD +n
// the same with n nops after each read, so that the reads come at other places of the Z80's machine cycles (published
// for v2.0.0, they come out at 161 + 80n clocks a lap with no wait for it at all); D-BOARD READ the players' controls.
const Probe kQSoundProbes[] = {
    {"NOP ROM", kNop, 0, 0x02, 0, 1866.55, 2.80},
    {"NOP SEQ 16K", kNop, 0, 0x02, 0, 4.42, 2.71, Probe::Sequence},
    {"JUMP MISS", kNop, 0, 0x02, 0, 7237.81, 2.86, Probe::Jump},
    {"NOP WRAM", kNop, 0, 0x02, 0, 1866.55, 2.80, Probe::WorkRam},
    {"ROM READ", kReadW, 0x1000, 0x02, 0, 1023.00, 2.79},
    {"ROM WALK 64K", 0x3018, 0x1000, 0x02, 0, 882.91, 2.83, Probe::Walk},
    {"WRAM READ", kReadW, 0xFF8000, 0x02, 0, 1023.00, 2.79},
    {"WRAM WRITE", kWriteW, 0xFF8000, 0x02, 0, 1023.00, -5.73},
    {"WRAM READ.L", kReadL, 0xFF8000, 0x02, 0, 704.80, 2.75},
    {"WRAM WRITE.L", kWriteL, 0xFF8000, 0x02, 0, 704.82, -8.63},
    {"GFX READ", kReadW, 0x92F000, 0x02, 0, 1023.00, 2.79},
    {"GFX WRITE", kWriteW, 0x92F000, 0x02, 0, 1023.00, -5.73},
    {"CPSA WRITE", kWriteW, 0x800118, 0x02, 0, 1023.00, 2.79},
    {"CPSB READ", kReadW, 0x800150, 0x02, 0, 1023.00, 2.79},
    {"CPSB WRITE", kWriteW, 0x80017A, 0x02, 0, 1023.00, 2.79},
    {"IO READ", kReadW, 0x800000, 0x02, 0, 1023.00, 2.79},
    {"LATCH WRITE", kWriteW, 0x800180, 0x02, 0, 1023.00, 2.79},
    {"LATCH2 WRITE", kWriteW, 0x800188, 0x02, 0, 1023.00, 2.79},
    {"NOP VC0E", kNop, 0, 0x0E, 0, 1814.86, 2.39},
    {"NOP VC0F", kNop, 0, 0x0F, 0, 1806.65, 2.13},
    {"NOP VC3F", kNop, 0, 0x3F, 0, 1806.66, 2.13},
    {"PAL DMA", kNop, 0, 0x02, 1, 1771.89, 2.91},
    {"OBJ DMA", kNop, 0, 0x02, 2, 1866.32, 0.69},
    {"GFX RD VC0F", kReadW, 0x92F000, 0x0F, 0, 991.05, 2.03},
    {"QSOUND READ", kReadW, 0xF18000, 0x02, 0, 629.11, 83.75},
    {"QS RD +1", kReadW, 0xF18000, 0x02, 0, 516.80, 49.43, Probe::Sixteen, 1},
    {"QS RD +2", kReadW, 0xF18000, 0x02, 0, 443.60, 30.71, Probe::Sixteen, 2},
    {"QS RD +3", kReadW, 0xF18000, 0x02, 0, 341.78, 35.80, Probe::Sixteen, 3},
    {"QS RD +4", kReadW, 0xF18000, 0x02, 0, 287.18, 34.74, Probe::Sixteen, 4},
    {"QS RD +5", kReadW, 0xF18000, 0x02, 0, 270.41, 22.69, Probe::Sixteen, 5},
    {"QS RD +6", kReadW, 0xF18000, 0x02, 0, 241.10, 20.43, Probe::Sixteen, 6},
    {"QS RD +7", kReadW, 0xF18000, 0x02, 0, 215.74, 19.66, Probe::Sixteen, 7},
    {"QSOUND WRITE", kWriteW, 0xF18000, 0x02, 0, 629.09, 83.76},
    {"D-BOARD READ", kReadW, 0xF1C000, 0x02, 0, 874.70, 32.16},
};

double Laps(const Probe &probe, bool timing, bool qsound) {
    RomSet roms;
    roms.board.cps1 = true;
    roms.board.qsound = qsound;
    roms.board.cpuClock = 12;
    roms.graphics.assign(0x10000, 0xFF);
    roms.soundProgram.assign(0x10000, 0);
    roms.soundProgram[0] = 0x18; // (the Z80: jr to itself)
    roms.soundProgram[1] = 0xFE;
    roms.samples.assign(0x40000, 0);

    Program p;
    p.MoveWordTo(probe.layers, 0x800122);
    p.MoveWordTo(0x003F, 0x800170); // (every palette page: the palette control's place on this board)
    p.Word(0x7000);                 // moveq #0,d0
    p.Word(0x7E00);                 // moveq #0,d7
    p.Word(0x41F9);                 // lea address,a0
    p.Long(probe.address);
    p.Word(0x46FC); // move #$2000,sr
    p.Word(0x2000);
    if (probe.loop == Probe::Sequence || probe.loop == Probe::Jump || probe.loop == Probe::WorkRam) {
        if (probe.loop == Probe::WorkRam) { // (the loop, 18 words, to the work RAM)
            p.Word(0x43F9); // lea 8000,a1
            p.Long(0x8000);
            p.Word(0x45F9); // lea FF8000,a2
            p.Long(0xFF8000);
            p.Word(0x7211); // moveq #17,d1
            p.Word(0x34D9); // move.w (a1)+,(a2)+
            p.Word(0x51C9); // dbf d1
            p.Word(0xFFFC);
        }
        p.Word(0x4EF9); // jmp
        p.Long(probe.loop == Probe::WorkRam ? 0xFF8000 : 0x8000);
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
    } else if (probe.loop == Probe::Multiply) {
        for (int n = 0; n < 8; n++) {
            if (probe.op == 1) {
                p.Word(0x3140); // move.w d0,4(a0)
                p.Word(4);
                p.Word(kReadW);
            } else if (probe.op == 4) {
                for (int nops = 0; nops < 5; nops++) {
                    p.Word(kNop);
                }
            } else {
                p.Word(probe.op == 2 ? 0x33C0 : 0x3039); // move.w d0,(address).l or the other way, and a nop
                p.Long(probe.address);
                p.Word(kNop);
            }
        }
        again();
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
    // The handler: 4,796 clocks and 1,174 bus accesses, the interrupt itself and rte counted
    p.at = 0x2000;
    if (probe.everyFrame == 1) {
        p.MoveWordTo(0x9100, 0x80010A);
    } else if (probe.everyFrame == 2) {
        p.MoveWordTo(0x9200, 0x800100);
    } else if (probe.everyFrame == 3) {
        p.MoveWordTo(0, 0x800150);
    }
    const int taken = probe.everyFrame ? 5 : 0; // (the write is five nops' time)
    p.Word(0x3C3C);                             // move.w #42,d6
    p.Word(42);
    p.Word(0x51CE); // dbf d6,itself
    p.Word(0xFFFE);
    for (int n = 0; n < 1070 - taken; n++) {
        p.Word(kNop);
    }
    p.Word(0x4E73); // rte
    p.Put(0, 0xFFFF00);
    p.Put(4, 0x400);
    for (uint32_t vector = 25; vector < 32; vector++) {
        p.Put(vector * 4, 0x2000);
    }
    roms.program = roms.opcodes = p.bytes;

    Machine machine(roms);
    machine.SetBoardTiming(timing);
    machine.ownPicture = false;
    for (int n = 0; n < 10; n++) {
        machine.RunFrame();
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

// A CPS-1's raster counters (a CPS-B-21 with no key) as a program reads them, against what Coin-Op Collection's netlist of
// the die reads at the same place (simulated 2026-12-02; docs/TIMING.md): a word at the start of a line from a machine
// run line by line. False with what differs.
bool Counters() {
    RomSet roms;
    roms.board.cps1 = true;
    roms.board.qsound = false;
    roms.graphics.assign(0x10000, 0xFF);
    roms.soundProgram.assign(0x10000, 0);
    roms.soundProgram[0] = 0x18;
    roms.soundProgram[1] = 0xFE;
    roms.samples.assign(0x40000, 0);
    // (the program keeps the two line counters at each vertical blank, and how far down they and the column's go between
    // two reads 1,000 nops and a bit apart)
    Program p;
    p.MoveWordTo(0x0064, 0x800150);
    p.MoveWordTo(0x80C8, 0x800152);
    p.MoveWordTo(0x0100, 0x80014E);
    p.Word(0x46FC); // move #$2000,sr
    p.Word(0x2000);
    p.Word(0x60FE); // bra itself
    p.at = 0x2000;
    for (uint32_t n = 0; n < 3; n++) {
        p.Word(0x33F9); // move.w (80014E + 2n).l,(FF0000 + 2n).l
        p.Long(0x80014E + n * 2);
        p.Long(0xFF0000 + n * 2);
    }
    p.Word(0x4E73);
    p.Put(0, 0xFFFF00);
    p.Put(4, 0x400);
    for (uint32_t vector = 25; vector < 32; vector++) {
        p.Put(vector * 4, 0x2000);
    }
    roms.program = roms.opcodes = p.bytes;
    Machine machine(roms);
    machine.SetBoardTiming(true);
    machine.ownPicture = false;
    for (int n = 0; n < 5; n++) {
        machine.RunFrame();
        machine.audio.clear();
    }
    auto word = [&](int n) { return machine.ram[n * 2] << 8 | machine.ram[n * 2 + 1]; };
    // (vertical blanking starts 244 lines after the chip's frame signal, where the counters are what was written)
    const int lines[2] = {(0x64 - 244) & 0x1FF, (0xC8 - 244) & 0x1FF};
    // (the column's: the interrupt and the first read are 60 to 110 of the 68000's clocks, and the DMA's none here)
    const int along = (0x100 - word(0)) & 0x1FF;
    const bool good = word(1) == lines[0] && word(2) == lines[1] && along >= 35 && along <= 75;
    printf("raster counters at vertical blanking: %03X and %03X (the chip's %03X and %03X), %d of 512 along the line%s\n", word(1), word(2),
           lines[0], lines[1], along, good ? "" : ": WRONG");
    return good;
}

} // namespace

int main(int argc, char **argv) {
    double limit = 1e9, soundLimit = 1e9; // (the second: for the QSound board's ten)
    bool table = false;
    for (int n = 1; n < argc; n++) {
        if (!strcmp(argv[n], "--limit") && n + 1 < argc) {
            limit = atof(argv[++n]);
        } else if (!strcmp(argv[n], "--sound-limit") && n + 1 < argc) {
            soundLimit = atof(argv[++n]);
        } else if (!strcmp(argv[n], "--table")) {
            table = true;
        }
    }
    bool failed = false;
    auto run = [&](const char *title, const Probe *probes, int count, bool qsound, double most) {
        printf(table ? "\n%s\n\n| Probe | Board | Port | Port against the board | v2.0.0, as published |\n| --- | ---: | ---: | ---: | ---: |\n"
                     : "\n%s\n",
               title);
        double sum = 0, worst = 0, off = 0;
        int within1 = 0, within01 = 0;
        for (int n = 0; n < count; n++) {
            const Probe &probe = probes[n];
            const double laps = std::round(Laps(probe, true, qsound) * 100) / 100; // (as theirs are given)
            const double percent = (laps / probe.board - 1) * 100;
            printf(table ? "| %s | %.2f | %.2f | %+.2f%% | %+.2f%% |\n" : "%-14s board %9.2f  port %9.2f  %+8.3f%%  (v2.0.0 %+.2f%%)\n", probe.name,
                   probe.board, laps, percent, probe.published);
            sum += std::fabs(percent);
            worst = std::max(worst, std::fabs(percent));
            off = std::max(off, std::fabs(percent - probe.published));
            within1 += std::fabs(percent) <= 1;
            within01 += std::fabs(percent) <= 0.1;
        }
        printf("\n%d probes: %.3f%% from the board on average, %.3f%% at worst; %d within 1%%, %d within 0.1%%\n", count, sum / count, worst,
               within1, within01);
        printf("(largest difference from v2.0.0's published results: %.3f points)\n", off);
        if (worst > most) {
            printf("FAILED: further from the board than %.2f%%\n", most);
            failed = true;
        }
    };
    constexpr int kSound = 10, kAll = static_cast<int>(sizeof(kQSoundProbes) / sizeof(kQSoundProbes[0]));
    run("A CPS-1 (Hyper Fighting's)", kProbes, static_cast<int>(sizeof(kProbes) / sizeof(kProbes[0])), false, limit);
    run("A CPS-1 with QSound (Cadillacs and Dinosaurs'), the A-board", kQSoundProbes, kAll - kSound, true, limit);
    run("... and its QSound board", kQSoundProbes + kAll - kSound, kSound, true, soundLimit);
    printf("\n");
    if (!Counters()) {
        failed = true;
    }
    return failed ? 1 : 0;
}
