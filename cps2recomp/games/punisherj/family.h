// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The Punisher's Japanese release (punisherj) as one of the games made from its program, whose sources it builds
// (games/punisher/src; places.h there): where the places those sources name are in this game. Its work RAM is the USA
// release's, variable for variable, so only places in the ROM are listed.
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::punisher::family {

struct Place {
    uint32_t punisher, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x000FA8, 0x000FA8}, // an instruction, 6 on alike
    {0x000FEC, 0x000FEC}, // an instruction, 6 on alike
    {0x006848, 0x006848}, // an instruction, 24 on alike
    {0x006A4E, 0x006A4E}, // an instruction, 18 on alike
    {0x007B90, 0x007B90}, // the same entry of a jump table, 24 on alike
    {0x007C76, 0x007C76}, // an instruction, 2 on alike
    {0x008330, 0x008330}, // an instruction, 24 on alike
    {0x008464, 0x008464}, // an instruction, 24 on alike
    {0x008666, 0x008666}, // an instruction, 24 on alike
    {0x00A0D4, 0x00A0D4}, // an instruction, 24 on alike
    {0x00A22E, 0x00A22E}, // an instruction, 24 on alike
    {0x00A33E, 0x00A33E}, // an instruction, 24 on alike
    {0x00A4E4, 0x00A4E4}, // an instruction, 24 on alike
    {0x0150D0, 0x0150D0}, // an instruction, 18 on alike
    {0x0151BE, 0x0151BE}, // a table between two that moved alike (the same bytes)
    {0x0151EC, 0x0151EC}, // the same bytes, once only
    {0x015272, 0x015272}, // an instruction, 7 on alike
    {0x0152A6, 0x0152A6}, // an instruction, 7 on alike
    {0x015320, 0x015320}, // an instruction, 13 on alike
    {0x015328, 0x015328}, // an instruction, 11 on alike
    {0x015354, 0x015354}, // an instruction, 16 on alike
    {0x015362, 0x015362}, // an instruction, 12 on alike
    {0x0153E0, 0x0153E0}, // an instruction, 9 on alike
    {0x0153E8, 0x0153E8}, // an instruction, 7 on alike
    {0x015436, 0x015436}, // an instruction, 9 on alike
    {0x01543E, 0x01543E}, // an instruction, 7 on alike
    {0x0154C2, 0x0154C2}, // an instruction, 14 on alike
    {0x0154CA, 0x0154CA}, // an instruction, 12 on alike
    {0x015522, 0x015522}, // an instruction, 16 on alike
    {0x015530, 0x015530}, // an instruction, 12 on alike
    {0x015588, 0x015588}, // an instruction, 19 on alike
    {0x015600, 0x015600}, // an instruction, 19 on alike
    {0x0156AE, 0x0156AE}, // an instruction, 14 on alike
    {0x0156B6, 0x0156B6}, // an instruction, 12 on alike
    {0x015706, 0x015706}, // an instruction, 16 on alike
    {0x015714, 0x015714}, // an instruction, 12 on alike
    {0x01582C, 0x01582C}, // the same bytes, once only
    {0x015896, 0x015896}, // the same bytes, once only
    {0x015902, 0x015902}, // the same bytes, once only
    {0x015920, 0x015920}, // a table between two that moved alike (the same bytes)
    {0x01593A, 0x01593A}, // the same bytes, once only
    {0x01595C, 0x01595C}, // the same bytes, once only
    {0x01597A, 0x01597A}, // the same bytes, once only
    {0x015994, 0x015994}, // the same bytes, once only
    {0x015A24, 0x015A24}, // an instruction, 8 on alike
    {0x015A58, 0x015A58}, // an instruction, 8 on alike
    {0x015A8E, 0x015A8E}, // an instruction, 8 on alike
    {0x015AC2, 0x015AC2}, // an instruction, 8 on alike
    {0x015AF8, 0x015AF8}, // an instruction, 9 on alike
    {0x015B30, 0x015B30}, // an instruction, 9 on alike
    {0x016036, 0x016036}, // a table between two that moved alike (the same bytes)
    {0x016144, 0x016144}, // a table between two that moved alike (the same bytes)
    {0x016172, 0x016172}, // the same bytes, once only
    {0x0161BC, 0x0161BC}, // the same bytes, once only
    {0x0161EA, 0x0161EA}, // the same bytes, once only
    {0x016274, 0x016274}, // a table between two that moved alike (the same bytes)
    {0x0162A8, 0x0162A8}, // the same bytes, once only
    {0x0162F8, 0x0162F8}, // the same bytes, once only
    {0x01632C, 0x01632C}, // the same bytes, once only
    {0x0163AA, 0x0163AA}, // the same bytes, once only
    {0x0163B2, 0x0163B2}, // the same bytes, once only
    {0x0163DE, 0x0163DE}, // the same bytes, once only
    {0x0163EA, 0x0163EA}, // the same bytes, once only
    {0x016438, 0x016438}, // the same bytes, once only
    {0x01643E, 0x01643E}, // the same bytes, once only
    {0x016468, 0x016468}, // the same bytes, once only
    {0x016476, 0x016476}, // the same bytes, once only
    {0x0164F8, 0x0164F8}, // a table between two that moved alike (the same bytes)
    {0x016500, 0x016500}, // a table between two that moved alike (the same bytes)
    {0x01654E, 0x01654E}, // the same bytes, once only
    {0x016556, 0x016556}, // the same bytes, once only
    {0x0165AC, 0x0165AC}, // the same bytes, once only
    {0x0165B4, 0x0165B4}, // the same bytes, once only
    {0x016616, 0x016616}, // the same bytes, once only
    {0x01661E, 0x01661E}, // the same bytes, once only
    {0x0166A6, 0x0166A6}, // a table between two that moved alike (the same bytes)
    {0x0166AE, 0x0166AE}, // a table between two that moved alike (the same bytes)
    {0x016706, 0x016706}, // the same bytes, once only
    {0x016714, 0x016714}, // the same bytes, once only
    {0x016776, 0x016776}, // the same bytes, once only
    {0x01677E, 0x01677E}, // the same bytes, once only
    {0x0167DA, 0x0167DA}, // the same bytes, once only
    {0x0167E8, 0x0167E8}, // the same bytes, once only
    {0x01684E, 0x01684E}, // the same bytes, once only
    {0x0168D8, 0x0168D8}, // the same bytes, once only
    {0x01698E, 0x01698E}, // a table between two that moved alike (the same bytes)
    {0x016996, 0x016996}, // a table between two that moved alike (the same bytes)
    {0x0169E6, 0x0169E6}, // the same bytes, once only
    {0x0169F4, 0x0169F4}, // the same bytes, once only
    {0x016A6A, 0x016A6A}, // the same bytes, once only
    {0x016A72, 0x016A72}, // the same bytes, once only
    {0x016AC2, 0x016AC2}, // the same bytes, once only
    {0x016AD0, 0x016AD0}, // the same bytes, once only
    {0x016C3C, 0x016C3C}, // the same bytes, once only
    {0x016C5E, 0x016C5E}, // a table between two that moved alike (the same bytes)
    {0x016C78, 0x016C78}, // the same bytes, once only
    {0x016C9A, 0x016C9A}, // the same bytes, once only
    {0x016CBC, 0x016CBC}, // the same bytes, once only
    {0x016CD6, 0x016CD6}, // the same bytes, once only
    {0x016D12, 0x016D12}, // the same bytes, once only
    {0x016D34, 0x016D34}, // the same bytes, once only
    {0x016D4E, 0x016D4E}, // the same bytes, once only
    {0x016D70, 0x016D70}, // the same bytes, once only
    {0x016D92, 0x016D92}, // the same bytes, once only
    {0x016DAC, 0x016DAC}, // the same bytes, once only
    {0x02075E, 0x02075E}, // an instruction, 24 on alike
    {0x02077A, 0x02077A}, // an instruction, 24 on alike
    {0x0207A0, 0x0207A0}, // an instruction, 23 on alike
    {0x02652E, 0x02652E}, // the same bytes, once only
    {0x02654E, 0x02654E}, // the same bytes, once only
    {0x06FC76, 0x06FC76}, // the same bytes, once only
    {0x0A84CC, 0x0A84CC}, // an instruction, 4 on alike
    {0x0A8FAE, 0x0A8FAE}, // an instruction, 11 on alike
    {0x0A8FDA, 0x0A8FDA}, // an instruction, 11 on alike
    {0x0A9006, 0x0A9006}, // an instruction, 11 on alike
    {0x0A9032, 0x0A9032}, // an instruction, 11 on alike
    {0x108C30, 0x108C30}, // a place the code names so (1/1)
    {0x109C10, 0x109C10}, // a place the code names so (1/1)
    {0x111384, 0x111384}, // a place the code names so (1/1)
    {0x1123FA, 0x1123FA}, // a place the code names so (1/1)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

} // namespace cps2recomp::punisher::family
