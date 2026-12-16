// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Cadillacs and Dinosaurs' Japanese release (dinoj) as one of the games made from its program, whose sources it builds
// (games/dino/src; places.h there): where the places those sources name are in this game. Its work RAM is the World
// release's, variable for variable, so only places in the ROM are listed.
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::dino::family {

struct Place {
    uint32_t dino, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x000572, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x000812, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00163E, 0x00163E}, // a place the code names so (3/3)
    {0x0049EC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x004BC0, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x004D18, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x004E3A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x004E4C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x004E54, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x006156, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x006164, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x006184, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x006366, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00637E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x006596, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00670C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x006C8A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x006CB8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x006FCE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007062, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007080, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007122, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0071CC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0071EE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00720E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00727A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0072A6, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0072D2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0072EC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007486, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00752A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007574, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00761A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007636, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007AEE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007BDA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007DA8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007EA8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007F06, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007FA2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x007FE6, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x008020, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x008182, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0081BC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x008222, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x008236, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0082B4, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x008308, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x009A92, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00A502, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00A8C6, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00A8FC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00A9F2, 0x00A9F2}, // an instruction, 24 on alike
    {0x00AA2C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00ACA4, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00AE6E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00AF94, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B028, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B03A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B0A8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B0C8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B140, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B186, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B1B4, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B204, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B23A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B248, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B270, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B85A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00B9BC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BA54, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BAAC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BB22, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BBFA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BC8A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BC96, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BDC8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BDD4, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BEF4, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BF30, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BFF0, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00BFFC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00C118, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00C1AA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00C1BA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00C38E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00C39A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00C494, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00DCEA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00E02C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00E07A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00E0E2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00EAF4, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00EE1C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00EFDA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00F4F6, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00FFA0, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x00FFE8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0100AC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x010162, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01024E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x010468, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0105EE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01114A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x011192, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x011218, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01123A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0114A4, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0114D0, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x011560, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01158C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x011652, 0x011584}, // the same entry of a jump table, 24 on alike
    {0x013FB0, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01405A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01405E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x014064, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x015964, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x015A52, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x015AC8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x015AE2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x015BDA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x015CA0, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x015CBC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x015CFA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0162B4, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0162E6, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x016324, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01662C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x016656, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0166AC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x016904, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x016950, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x016A6E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x016B40, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x016C22, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x016C98, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x016CCA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x017198, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0172A0, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x017834, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x017890, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x018462, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01884E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0188BE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x018930, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01897C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x018AAE, 0x018A30}, // the same bytes, once only
    {0x018B36, 0x018AB8}, // the same bytes, once only
    {0x01927A, 0x0191FC}, // an instruction, 5 on alike
    {0x0192B8, 0x01923A}, // an instruction, 24 on alike
    {0x01D96C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01DA1E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01DA62, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01DAD2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01DB58, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01DCEA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01DDEC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01DE26, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01DECA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01DFBE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01E14E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01E236, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01E2EC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01E3AC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01E3F2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01E516, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01E648, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x01E6CE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x02075E, 0x0206E0}, // an instruction, 19 on alike
    {0x02091C, 0x02089E}, // an instruction, 5 on alike
    {0x02099A, 0x02091C}, // an instruction, 24 on alike
    {0x020ABA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x020AD6, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x020B4A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x02120C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x02126E, 0x0211F0}, // an instruction, 6 on alike
    {0x021B2A, 0x021AAC}, // a place the code names so (1/1)
    {0x02262E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x02264A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0226BE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0233E2, 0x023364}, // an instruction, 5 on alike
    {0x023620, 0x0235A2}, // an instruction, 5 on alike
    {0x0238AE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x02AFAE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x02BAB6, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x032032, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x03239A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0323FE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x032458, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0324A2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x032636, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0328B8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x032BBE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x033BBC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x033C14, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x035570, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x039626, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x03A72C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x03A772, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x03AEFA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x03BA42, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x03BB4C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x042328, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x044458, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x04494A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x044E02, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x044E68, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x045980, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x045B9A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x047188, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x047F56, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x049158, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x049220, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0492BE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x04CD3E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x04F214, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x04F2DC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0508CA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x050D4A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x053A0E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x053A5C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x058C18, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x058D3E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x05B11E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x05C53C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x05C554, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x05C55C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x05C572, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x05D5E6, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x05F3D2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x060084, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x060D98, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x060DB2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x060DCC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x062E26, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x062E38, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x062E50, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x06308A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x06316E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x069FD4, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x06A002, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x07B4BE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x081BC2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08455A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x084974, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x087078, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x088932, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x088970, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x088B8A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08A3BA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08BEEE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08BF18, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08BF76, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08BF90, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08BFAE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08BFBC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08C014, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08C178, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08C1DC, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08C2A0, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08C2DA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08C640, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08C6DE, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08C738, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x08C7B0, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x093BB8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x093C82, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x09703A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x097054, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x097072, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x097096, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0970E0, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0970EA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x09712C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x097144, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x098330, 0x000000}, // none: one title by hand
    {0x0983D8, 0x097CD4}, // an instruction, 5 on alike
    {0x0988C0, 0x099760}, // the story's words (the show's loop, 0976B4, calls it after the demonstration) by hand
    {0x099E88, 0x09921A}, // an instruction, 10 on alike
    {0x09A3CE, 0x09779C}, // the title, called first in the show's loop (0976BC, 097734) by hand
    {0x09A7E6, 0x09A0C8}, // the four characters, called after the story (0976F8) by hand
    {0x09BF50, 0x09AB60}, // an instruction, 7 on alike
    {0x09D08C, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x09D208, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x09D258, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x09D3A2, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x09D504, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x09D6B4, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x09D8EA, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x09E3D8, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0A6A5E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0A6B74, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0AB20E, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x0AB21A, 0x000000}, // none: the fourth player is the World release's only (src/four.cpp) by hand
    {0x11D220, 0x11D220}, // a place the code names so (6/6)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// Whether the fourth player (games/dino/src/four.cpp) is offered: not in this release (its places are the World
// release's, listed above as none)
inline constexpr bool kFour = false;

// The count at FF8035 (src/dino.h, kShow) as the board's start is over: the title is drawn: it stays 40 through the title, and goes on from 00
inline constexpr uint8_t kShowTitle = 0x40;

} // namespace cps2recomp::dino::family
