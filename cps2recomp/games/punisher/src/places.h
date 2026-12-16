// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The places these sources name in the game's program are the USA release's (games/punisher). The Japanese one (games/punisherj)
// has the same program with its code moved, and builds these sources too: At() gives where the place named is in the
// game being built, from that game's own list (its family.h). For the first there is no list: a place is where it is said
// to be.
#pragma once

#include "family.h"
#include "places_in.h"

#include <cstdint>

namespace cps2recomp::punisher {

// A place in the ROM, as the USA release has it
consteval uint32_t At(uint32_t place) {
    return cps2recomp::PlaceIn(family::kPlaces, place);
}

} // namespace cps2recomp::punisher
