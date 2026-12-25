// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ag_paths.h"
#include "ag_cps_zip.h"

namespace ag::pilot {
// One release of a game (a ROM set). Its first part is the program file no other game has.
struct Set {
    const char *name, *revision, *parent;
    const Part *parts;
    size_t count;
};
// A game that plays from its ZIP (scripts/pilot_titles.txt): its own set first, then the other releases it plays.
// Module and entry names are made from this list only, never from a ZIP, a setting or an argument.
struct Title {
    const char *id, *revision;
    int version;
    const Set *sets;
    size_t count;
    bool program = false;   // the player's own program of this game may be used in its place ("either")
};
#include "ag_cps_titles.inc"

inline const Title *find(const std::string &id)
{
    for (const auto &t : titles) if (id == t.id) return &t;
    return nullptr;
}
inline std::string stem(const std::string &path)
{
    const auto name = path.substr(path.find_last_of("/\\") + 1);
    return discovery::fold(name.substr(0, name.rfind('.')));
}
// The title a file is named after: a set's name first, then the game's own, then a set's parent (sfa2.zip, punisher.zip)
inline const Title *named(const std::string &path)
{
    const auto name = stem(path);
    for (const auto &t : titles) for (size_t i = 0; i < t.count; ++i) if (name == t.sets[i].name) return &t;
    if (const auto *t = find(name)) return t;
    if (!name.empty()) for (const auto &t : titles) for (size_t i = 0; i < t.count; ++i) if (name == t.sets[i].parent) return &t;
    return nullptr;
}

// The game's ZIP, then those beside it that may have the rest of its files: the same names the module looks for itself
inline std::vector<std::string> files(const std::string &path, const Title &t)
{
    std::vector<std::string> out{path};
    const auto folder = path.substr(0, path.find_last_of("/\\") + 1);
    auto add = [&](const std::string &name) {
        std::error_code ec;
        const auto file = folder + name + ".zip";
        if (!name.empty() && std::filesystem::is_regular_file(std::filesystem::u8path(file), ec)) discovery::append(out, file);
    };
    for (size_t i = 0; i < t.count; ++i) add(t.sets[i].name);
    for (size_t i = 0; i < t.count; ++i) add(t.sets[i].parent);
    return out;
}

// why: the release that comes nearest and the file it lacks
struct Lacks { const Set *set = nullptr; const Part *part = nullptr; bool parent_there = false; };
// beside: with the files in the ZIPs next to it
inline Result validate(const std::string &path, const Title &t, Lacks *why = nullptr, bool beside = true)
{
    Zips zips;
    const auto all = beside ? files(path, t) : std::vector<std::string>{path};
    const auto own = zips.add(path);
    if (own != Result::ready) return own;
    for (size_t i = 1; i < all.size(); ++i) zips.add(all[i]);   // (one that cannot be read has nothing for it)
    const auto name = stem(path);
    std::vector<const Set *> order;   // (the release the file is named after first)
    for (size_t i = 0; i < t.count; ++i) order.insert(name == t.sets[i].name ? order.begin() : order.end(), &t.sets[i]);
    auto lacks = [&](const Set *s, const Part *part) {
        if (!why) return;
        *why = {s, part, false};
        for (size_t n = 1; n < all.size(); ++n) why->parent_there |= stem(all[n]) == s->parent;
    };
    // A ZIP is of a release when it has that one's own program file itself
    Result best = Result::other;
    for (const auto *s : order) {
        if (!s->count || !zips.has(s->parts[0], true)) continue;
        const Part *missing = nullptr;
        const auto r = validate(zips, s->parts, s->count, &missing);
        if (r == Result::ready) return r;
        if (best == Result::other) { best = r; lacks(s, missing); }
    }
    if (best != Result::other) return best;
    // Without it: some release's shared files are not a game yet, and with none of them it is another release
    for (const auto *s : order)
        for (size_t n = 1; n < s->count; ++n)
            if (zips.has(s->parts[n], true) && name == s->name) { lacks(s, &s->parts[0]); return Result::incomplete; }
    return best;
}

inline std::string module(const Title &t)
{
    auto file = discovery::checked(paths::runtime() + "/ag-" + t.id + "-v" + std::to_string(t.version) + ".dll");
    std::error_code ec;
    return !file.empty() && std::filesystem::is_regular_file(std::filesystem::u8path(file), ec) ? file : "";
}
inline std::string entry(const Title &t) { return std::string("ag_") + t.id + "_run_v" + std::to_string(t.version); }

inline constexpr const char *no_runtime = "Arcade Games runtime";
// What is needed, as it stands after "It needs the ..."
inline std::string need(const Title &t, Result result, const Lacks &why = {}, const std::string &path = "")
{
    const auto &s = why.set ? *why.set : t.sets[0];
    const std::string zip = path.empty() ? std::string(t.sets[0].name) + ".zip" : path.substr(path.find_last_of("/\\") + 1);
    switch (result) {
    case Result::ready: return module(t).empty() ? no_runtime : "";
    case Result::incomplete:
        if (*s.parent && !why.parent_there && why.part) return std::string("ZIP ") + s.parent + ".zip beside " + zip;
        return std::string("complete ") + s.revision + " ZIP" + (why.part && *why.part->name ? std::string(" (") + why.part->name + " is not in it)" : "");
    case Result::other: {
        std::string text = "release this launcher plays: ";
        for (size_t i = 0; i < t.count && i < 3; ++i) text += std::string(i ? ", " : "") + t.sets[i].name + ".zip (" + t.sets[i].revision + ")";
        return text;
    }
    case Result::unavailable: return "accessible " + zip;
    default: return "undamaged " + zip;
    }
}
}
