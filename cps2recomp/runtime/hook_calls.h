// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// For hooks (lift.h) that run the game's own routines and set its registers, as a game's fourth player of the port's
// own needs them (the beat-'em-ups' games/*/src/four*.cpp).
#pragma once

#include "game.h"
#include "lift.h"

#include <algorithm>
#include <iterator>

namespace cps2recomp {

// The registers and flags, kept to be put back
struct Kept {
    uint32_t d[8], a[8];
    bool n, z, v, c, x;
    explicit Kept(const M68K &m) : n(m.flagN), z(m.flagZ), v(m.flagV), c(m.flagC), x(m.flagX) {
        std::copy(std::begin(m.d), std::end(m.d), d);
        std::copy(std::begin(m.a), std::end(m.a), a);
    }
    void Put(M68K &m) const {
        std::copy(std::begin(d), std::end(d), m.d);
        std::copy(std::begin(a), std::end(a), m.a);
        m.flagN = n, m.flagZ = z, m.flagV = v, m.flagC = c, m.flagX = x;
    }
};

// The flags a routine leaves
struct Flags {
    bool n, z, v, c;
};

// A routine of the game's run from a hook with the registers set by `set` first, and everything put back as it was
// before them (the game's code after the hook has its registers as it left them); the flags the routine left. It takes
// none of the 68000's time, as the port's own code does not (runtime/recomp.cpp, RunHook): time taken could run past
// the end of the run, and a hook that lets the game's code go on would be asked again when the run comes back.
template <typename Set>
Flags CallKeeping(M68K &c, uint32_t address, Set &&set) {
    const Kept kept(c);
    const uint32_t pc = c.pc; // (Call leaves it at its own return place)
    const uint64_t cycles = c.cycles;
    set();
    Call(c, address);
    const Flags out{c.flagN, c.flagZ, c.flagV, c.flagC};
    c.pc = pc;
    c.cycles = cycles;
    kept.Put(c);
    return out;
}
inline Flags CallKeeping(M68K &c, uint32_t address) {
    return CallKeeping(c, address, [] {});
}

// A routine of the game's run from a hook as Call runs it (the registers as it leaves them), taking none of the
// 68000's time (as CallKeeping)
inline void CallFree(M68K &c, uint32_t address) {
    const uint64_t cycles = c.cycles;
    Call(c, address);
    c.cycles = cycles;
}

// A routine run as a bsr from here would run it, leaving the registers as it does (and, as CallKeeping, taking none
// of the 68000's time)
inline void Bsr(M68K &c, uint32_t routine) {
    const uint32_t pc = c.pc;
    const uint64_t cycles = c.cycles;
    Call(c, routine);
    c.pc = pc;
    c.cycles = cycles;
}

// The game's code run as a bsr would run it, back to the hook's place, where the hook then lets the game's own go on
// (for code that may wait for the next frame, which a task does on its own stack). The byte of work RAM `called` says
// it is back (kept in a save state, and in online play's frames run again): true while it has been sent.
inline bool RunAsBsr(M68K &c, uint32_t called, uint32_t routine) {
    if (Ram8(called) != 0) {
        SetRam8(called, 0);
        return false;
    }
    SetRam8(called, 1);
    c.Push32(c.pc);
    c.pc = routine;
    c.cycles += 18;
    return true;
}

// The low byte or word of a register
inline void SetLow8(uint32_t &reg, uint8_t v) {
    reg = (reg & 0xFFFFFF00u) | v;
}
inline void SetLow16(uint32_t &reg, uint16_t v) {
    reg = (reg & 0xFFFF0000u) | v;
}
// ... of a D register, with the flags a move would leave
inline void SetByte(M68K &c, int reg, uint8_t v) {
    SetLow8(c.d[reg], v);
    c.flagZ = v == 0;
    c.flagN = (v & 0x80) != 0;
    c.flagV = c.flagC = false;
}
inline void SetWord(M68K &c, int reg, uint16_t v) {
    SetLow16(c.d[reg], v);
    c.flagZ = v == 0;
    c.flagN = (v & 0x8000) != 0;
    c.flagV = c.flagC = false;
}

} // namespace cps2recomp
