// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// The guests' boards (guest.h).
#include "guest.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <vector>

namespace cps2recomp {

namespace {
    // A guest: its set, its machine and spare, its hooks. (Never freed: a spare may run on a thread of the game's
    // sources' own until the program is gone.)
    struct One {
        RomSet roms;
        bool loaded = false;
        std::unique_ptr<Machine> machine;
        Machine *spare = nullptr;
        std::vector<uint8_t> hooked; // a byte a word of its ROM: a hook there
        std::map<uint32_t, bool (*)(M68K &c)> hooks;
        std::vector<uint8_t> watched; // a byte a word of its ROM: a watch there
        bool (*watch)(M68K &c) = nullptr;
        void *watchContext = nullptr;
    };
    void SetWatches(Machine &m, One &one) {
        m.cpu.ownWatched = one.watched.empty() ? nullptr : one.watched.data();
        m.cpu.ownWatchedSize = static_cast<uint32_t>(one.watched.size());
        m.cpu.ownWatch = one.watch;
        m.cpu.watchContext = one.watchContext;
    }
    std::map<std::string, One *> &Guests() {
        static auto &guests = *new std::map<std::string, One *>;
        return guests;
    }
    One &Named(const std::string &id) {
        One *&one = Guests()[id];
        if (!one) {
            one = new One;
        }
        return *one;
    }

    bool RunGuestHook(M68K &c, uint32_t address) {
        const One &one = *static_cast<const One *>(c.ownContext);
        const auto found = one.hooks.find(address);
        if (found == one.hooks.end()) {
            return false;
        }
        c.pc = address;
        return found->second(c);
    }

    std::unique_ptr<Machine> MakeMachine(One &one) {
        auto made = std::make_unique<Machine>(one.roms);
        Machine &m = *made;
        m.cpuMode = M68K::Mode::Interpreter;
        // (the sound program as ordinary code where there is one for it, as the port's own runs; else the Z80's own code)
        m.soundSide = m.soundDriver ? Machine::SoundSide::Driver : Machine::SoundSide::Z80;
        m.cpu.ownHooked = one.hooked.data();
        m.cpu.ownHookedSize = static_cast<uint32_t>(one.roms.program.size());
        m.cpu.ownHook = RunGuestHook;
        m.cpu.ownContext = &one;
        SetWatches(m, one);
        m.Reset();
        return made;
    }
} // namespace

bool LoadGuest(const GuestGame &game, const std::string &path, std::string &error) {
    One &one = Named(game.id);
    RomList list = ParseRomList(game.program, game.graphics, game.soundProgram, game.samples, game.key, game.set,
                                *game.parent ? game.parent : game.set, game.board, game.cpsB);
    // (its board's facts, read as the port reads the game's own: port/main.cpp, Port::Init)
    if (!ParseGfxMap(game.gfxMap, list.board)) {
        error = std::string(game.id) + "'s gfx_map cannot be read";
        return false;
    }
    if (*game.cpuClock) {
        list.board.cpuClock = std::atoi(game.cpuClock);
    }
    unsigned dip[3];
    if (*game.dip && std::sscanf(game.dip, "%x %x %x", &dip[0], &dip[1], &dip[2]) == 3) {
        for (int i = 0; i < 3; i++) {
            list.board.dip[i] = static_cast<uint8_t>(dip[i]);
        }
    }
    if (!LoadRomSet(path, list, one.roms, error)) {
        // (a path without its ending: PATH.zip or PATH.7z; else the first try's reason is the one to give)
        std::string archiveError;
        if (!LoadFromArchive(path, list, one.roms, archiveError)) {
            return false;
        }
        error.clear();
    }
    one.hooked.assign(one.roms.program.size() / 2 + 1, 0);
    for (const auto &[address, fn] : one.hooks) {
        if (address / 2 < one.hooked.size()) {
            one.hooked[address / 2] = 1;
        }
    }
    one.loaded = true;
    one.machine = MakeMachine(one);
    return true;
}

Machine *Guest(const std::string &id) {
    const auto found = Guests().find(id);
    return found != Guests().end() && found->second->loaded ? found->second->machine.get() : nullptr;
}

const RomSet *GuestRoms(const std::string &id) {
    const auto found = Guests().find(id);
    return found != Guests().end() && found->second->loaded ? &found->second->roms : nullptr;
}

Machine *GuestSpare(const std::string &id) {
    const auto found = Guests().find(id);
    if (found == Guests().end() || !found->second->loaded) {
        return nullptr;
    }
    One &one = *found->second;
    if (!one.spare) {
        one.spare = MakeMachine(one).release(); // (never freed: as above)
    }
    return one.spare;
}

void AddGuestWatches(const std::string &id, const std::vector<uint32_t> &addresses, bool (*fn)(M68K &c), void *context) {
    One &one = Named(id);
    one.watched.assign(one.roms.program.size() / 2 + 1, 0);
    for (uint32_t address : addresses) {
        if (address / 2 < one.watched.size()) {
            one.watched[address / 2] = 1;
        }
    }
    one.watch = fn;
    one.watchContext = context;
    if (one.machine) {
        SetWatches(*one.machine, one);
    }
    if (one.spare) {
        SetWatches(*one.spare, one);
    }
}

void AddGuestHook(const std::string &id, uint32_t address, bool (*fn)(M68K &c)) {
    One &one = Named(id);
    one.hooks[address] = fn;
    if (address / 2 < one.hooked.size()) {
        one.hooked[address / 2] = 1;
    }
}

} // namespace cps2recomp
