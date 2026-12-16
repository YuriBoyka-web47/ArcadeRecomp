// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The places these sources name in the game's program are the European set's (msh, 951024). The last Japanese
// release (games/mshj, 951117) builds these sources too: the variables they name are where they were, and its routines and tables are a
// few bytes away. At() gives where the one named is in the game being built, from that game's own list (its family.h;
// tools/places.py makes it). For msh there is no list: a place is where it is said to be (runtime/places_in.h).
#pragma once

#include "family.h"
#include "places_in.h"

#include <cstdint>

namespace msh {

// A place in the ROM (code or a table), as msh has it
consteval uint32_t At(uint32_t place) {
    return cps2recomp::PlaceIn(family::kPlaces, place);
}

} // namespace msh
