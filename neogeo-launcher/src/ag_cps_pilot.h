// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ag_paths.h"
#include "ag_cps_zip.h"

namespace ag::pilot {
// A reviewed game (scripts/pilot_titles.txt). Module and entry names are made from
// this list only, never from a ZIP, a setting or an argument.
struct Title {
    const char *id, *revision;
    int version;
    const Part *parts;
    size_t count;
};
#include "ag_cps_titles.inc"

inline const Title *find(const std::string &id)
{
    for (const auto &t : titles) if (id == t.id) return &t;
    return nullptr;
}

inline Result validate(const std::string &path, const Title &t) { return validate(path, t.parts, t.count); }

inline std::string module(const Title &t)
{
    auto file = discovery::checked(paths::runtime() + "/ag-" + t.id + "-v" + std::to_string(t.version) + ".dll");
    std::error_code ec;
    return !file.empty() && std::filesystem::is_regular_file(std::filesystem::u8path(file), ec) ? file : "";
}
inline std::string entry(const Title &t) { return std::string("ag_") + t.id + "_run_v" + std::to_string(t.version); }

inline constexpr const char *no_runtime = "Arcade Games runtime";
inline std::string need(const Title &t, Result result)
{
    const std::string zip = std::string(t.id) + ".zip";
    switch (result) {
    case Result::ready: return module(t).empty() ? no_runtime : "";
    case Result::incomplete: return std::string("complete ") + t.revision + " ZIP";
    case Result::unavailable: return "accessible " + zip;
    default: return "undamaged " + zip;
    }
}
}
