// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
// The 68000 interpreter's self-test (machine/m68k.h) for what spelunkomp issue #198 found: a divide by zero counting its source's
// time, 4AFC (ILLEGAL) trapping instead of running as TAS, and the privileged instructions trapping in user mode.
// Each case runs one instruction at 0x400 with Step and looks at the time, the PC, SR and what was stacked. What is
// expected is from the MC68000 User's Manual (table 8-14, sections 6.3.6 and 6.3.7), not from running it.
//   make check-m68k      (tools/check_m68k.sh)
#include "archive.h"
#include "game.h"
#include "m68k.h"

#include <cstdio>
#include <vector>

using namespace cps2recomp;

// (the machine alone is linked, as tools/check_cps2_bus.cpp has it: no game, and no ROM set read)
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

// 64 KB of memory at 0, big-endian
struct Memory : M68KBus {
    std::vector<uint8_t> bytes = std::vector<uint8_t>(0x10000, 0);
    uint8_t Read8(uint32_t a) override {
        return bytes[a & 0xFFFF];
    }
    uint16_t Read16(uint32_t a) override {
        return static_cast<uint16_t>(bytes[a & 0xFFFF] << 8 | bytes[(a + 1) & 0xFFFF]);
    }
    void Write8(uint32_t a, uint8_t v) override {
        bytes[a & 0xFFFF] = v;
    }
    void Write16(uint32_t a, uint16_t v) override {
        bytes[a & 0xFFFF] = static_cast<uint8_t>(v >> 8);
        bytes[(a + 1) & 0xFFFF] = static_cast<uint8_t>(v);
    }
    uint16_t Fetch16(uint32_t a) override {
        return Read16(a);
    }
    void Put32(uint32_t a, uint32_t v) {
        Write16(a, static_cast<uint16_t>(v >> 16));
        Write16(a + 2, static_cast<uint16_t>(v));
    }
};

constexpr uint32_t kStart = 0x400, kHandler = 0x800, kStack = 0x2F00, kUserStack = 0x1F00;

struct Case {
    const char *name;
    std::vector<uint16_t> words; // at kStart
    uint16_t sr;                 // before
    uint32_t cycles;             // expected
    int vector;                  // the exception expected (-1: none)
    uint32_t stacked;            // the PC it stacks
};

const Case kCases[] = {
    // A divide by zero: 38 and the source's time (table 8-14: "38(4/3)+")
    {"DIVU.W D1,D0 by zero", {0x80C1}, 0x2000, 38, 5, 0x402},
    {"DIVU.W (A0),D0 by zero", {0x80D0}, 0x2000, 42, 5, 0x402},
    {"DIVU.W 4(A0),D0 by zero", {0x80E8, 0x0004}, 0x2000, 46, 5, 0x404},
    {"DIVU.W #0,D0", {0x80FC, 0x0000}, 0x2000, 42, 5, 0x404},
    {"DIVS.W (A0),D0 by zero", {0x81D0}, 0x2000, 42, 5, 0x402},
    // ILLEGAL (and the other TAS forms that are not data-alterable)
    {"ILLEGAL (4AFC)", {0x4AFC, 0x4E71}, 0x2000, 34, 4, 0x400},
    {"4AFA", {0x4AFA, 0x0000}, 0x2000, 34, 4, 0x400},
    {"TAS (A1) still runs", {0x4AD1}, 0x2000, 14, -1, 0},
    // The privileged instructions in user mode: the violation, the instruction's own address stacked
    {"MOVE.W D0,SR in user mode", {0x46C0}, 0x0000, 34, 8, 0x400},
    {"ORI #$700,SR in user mode", {0x007C, 0x0700}, 0x0000, 34, 8, 0x400},
    {"ANDI #$F8FF,SR in user mode", {0x027C, 0xF8FF}, 0x0000, 34, 8, 0x400},
    {"EORI #$0700,SR in user mode", {0x0A7C, 0x0700}, 0x0000, 34, 8, 0x400},
    {"MOVE USP,A0 in user mode", {0x4E68}, 0x0000, 34, 8, 0x400},
    {"RTE in user mode", {0x4E73}, 0x0000, 34, 8, 0x400},
    {"RESET in user mode", {0x4E70}, 0x0000, 34, 8, 0x400},
    {"STOP #$2000 in user mode", {0x4E72, 0x2000}, 0x0000, 34, 8, 0x400},
    // and what is not privileged on the 68000, or is run by the supervisor
    {"MOVE SR,D0 in user mode", {0x40C0}, 0x0000, 6, -1, 0},
    {"ORI #1,CCR in user mode", {0x003C, 0x0001}, 0x0000, 20, -1, 0},
    {"MOVE.W D0,SR as supervisor", {0x46C0}, 0x2000, 12, -1, 0},
    {"MOVE USP,A0 as supervisor", {0x4E68}, 0x2000, 4, -1, 0},
};

bool Run(const Case &c) {
    Memory memory;
    for (unsigned v = 2; v < 64; v++) {
        memory.Put32(v * 4, kHandler + v * 4); // each vector to its own place, to tell which was taken
    }
    for (size_t n = 0; n < c.words.size(); n++) {
        memory.Write16(kStart + 2 * static_cast<uint32_t>(n), c.words[n]);
    }
    memory.Write16(0x1100, 0x0080); // (for TAS (A1); (A0) is a zero divisor)
    M68K cpu(memory);
    cpu.supervisor = true;
    cpu.a[7] = kStack;
    cpu.otherSP = kUserStack;
    cpu.SetSR(c.sr); // (to user mode, where asked: the stacks change places)
    cpu.a[0] = 0x1000;
    cpu.a[1] = 0x1100;
    cpu.d[0] = c.sr & 0x2000 ? 0x2700 : 0x0000; // (what MOVE D0,SR puts: the same mode)
    cpu.d[1] = 0;
    cpu.pc = kStart;
    const uint32_t cycles = cpu.Step();
    bool ok = cycles == c.cycles;
    if (c.vector >= 0) {
        const uint32_t handler = kHandler + static_cast<uint32_t>(c.vector) * 4;
        const uint32_t stacked = memory.Read16(cpu.a[7] + 2) << 16 | memory.Read16(cpu.a[7] + 4);
        const uint16_t stackedSR = memory.Read16(cpu.a[7]);
        ok = ok && cpu.pc == handler && cpu.supervisor && cpu.a[7] == kStack - 6 && stacked == c.stacked &&
             stackedSR == c.sr;
        if (!ok) {
            printf("FAIL %s: %u cycles (%u), PC %06X (%06X), S %d, SP %06X (%06X), stacked %06X (%06X) SR %04X (%04X)\n",
                   c.name, cycles, c.cycles, cpu.pc, handler, cpu.supervisor, cpu.a[7], kStack - 6, stacked, c.stacked,
                   stackedSR, c.sr);
        }
    } else {
        ok = ok && cpu.pc == kStart + 2 * static_cast<uint32_t>(c.words.size());
        if (!ok) {
            printf("FAIL %s: %u cycles (%u), PC %06X (%06X)\n", c.name, cycles, c.cycles, cpu.pc,
                   kStart + 2 * static_cast<uint32_t>(c.words.size()));
        }
    }
    return ok;
}

} // namespace

int main() {
    unsigned failed = 0, count = 0;
    for (const Case &c : kCases) {
        count++;
        failed += !Run(c);
    }
    printf("check-m68k: %u of %u cases right\n", count - failed, count);
    return failed ? 1 : 0;
}
