// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The places these sources name in the game's program are the USA release's. The Japanese one (games/progearj) has the
// same program with some of its code moved, and builds these sources too: At() gives where the place named is in the
// game being built, from that game's own list (its family.h). For the USA release there is no list: a place is where it is
// said to be. The variables in work RAM are in the same places in both, and are named as they are.
#pragma once

#include "family.h"
#include "places_in.h"

#include <cstdint>

namespace cps2recomp::progear {

// A place in the ROM, as the USA release has it
consteval uint32_t At(uint32_t place) {
    return cps2recomp::PlaceIn(family::kPlaces, place);
}

} // namespace cps2recomp::progear
