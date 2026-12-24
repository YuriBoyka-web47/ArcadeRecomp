// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ag_paths.h"
#include "ag_cps_zip.h"

namespace ag::pilot {
inline constexpr Part dino[] = {
#include "ag_dino.inc"
};

inline std::string module()
{
    auto file = discovery::checked(paths::dino_module());
    std::error_code ec;
    return !file.empty() && std::filesystem::is_regular_file(std::filesystem::u8path(file), ec) ? file : "";
}

inline std::string need(Result result)
{
    switch (result) {
    case Result::ready: return module().empty() ? "Arcade Games runtime" : "";
    case Result::incomplete: return "complete World 930201 ZIP";
    case Result::unavailable: return "accessible dino.zip";
    default: return "undamaged dino.zip";
    }
}
}
