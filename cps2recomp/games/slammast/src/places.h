// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The places these sources name in the game's program and memory are Slam Masters'. Muscle Bomber Duo (games/mbombrd) was
// made from the same program and builds these sources too: At() gives where the place named is in the game being built,
// from that game's own list (its family.h). For Slam Masters there is no list: a place is where it is said to be.
#pragma once

#include "family.h"
#include "places_in.h"

#include <cstdint>

namespace cps2recomp::slammast {

// A place in the ROM or in work RAM, as Slam Masters has it
consteval uint32_t At(uint32_t place) {
    return cps2recomp::PlaceIn(family::kPlaces, place);
}

} // namespace cps2recomp::slammast
