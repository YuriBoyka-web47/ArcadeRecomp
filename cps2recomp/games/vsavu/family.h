// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Vampire Savior's export release (USA, and Europe's, Asia's, Hispanic America's and Brazil's sets, which are the same
// program but for the region) as one of the games made from Vampire Savior's program, whose sources it builds
// (games/vampire_savior/src; places.h there): where the places those sources name are in this game, and what is its own.
#pragma once

#include "../dstlk/guest.h"
#include "../sfa2/guest.h"
#include "../sfa3/guest.h"
#include "../msh/guest.h"
#include "../mshvsf/guest.h"
#include "../mvsc/guest.h"
#include "../xmcota/guest.h"
#include "../xmvsf/guest.h"
#include "../nwarr/guest.h"
#include "../pocket_fighter/guest.h"
#include "../cybots/guest.h"
#include "../sf2/guest.h"
#include "../sf2ce/guest.h"
#include "../sf2hf/guest.h"
#include "../sfa/guest.h"
#include "../ssf2t/guest.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace vsav::family {

struct Place {
    uint32_t vsav, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x00116E, 0x00116E}, // an instruction, 19 on alike
    {0x001576, 0x001576}, // an instruction, 24 on alike
    {0x00214C, 0x00214C}, // an instruction, 24 on alike
    {0x002214, 0x002214}, // an instruction, 24 on alike
    {0x0036A4, 0x0036A4}, // an instruction, 6 on alike
    {0x008F56, 0x008F56}, // an instruction, 24 on alike
    {0x0097DC, 0x0097DC}, // an instruction, 7 on alike
    {0x009880, 0x009880}, // an instruction, 15 on alike
    {0x00995A, 0x00995A}, // an instruction, 13 on alike
    {0x0099A8, 0x0099A8}, // an instruction, 24 on alike
    {0x00A3B2, 0x00A3B2}, // an instruction, 8 on alike
    {0x00A3EA, 0x00A3EA}, // an instruction, 6 on alike
    {0x00A4BA, 0x00A4BA}, // an instruction, 24 on alike
    {0x00A60A, 0x00A60A}, // an instruction, 24 on alike
    {0x00AE7C, 0x00AE7C}, // an instruction, 10 on alike
    {0x00AF14, 0x00AF14}, // an instruction, 1 on alike
    {0x00D560, 0x00D560}, // an instruction, 24 on alike
    {0x014E8A, 0x014E8A}, // an instruction, 9 on alike
    {0x015030, 0x015030}, // an instruction, 10 on alike
    {0x015036, 0x015036}, // an instruction, 8 on alike
    {0x015084, 0x015084}, // an instruction, 7 on alike
    {0x01520A, 0x01520A}, // an instruction, 24 on alike
    {0x015466, 0x015466}, // an instruction, 9 on alike
    {0x01549A, 0x01549A}, // an instruction, 14 on alike
    {0x0154CC, 0x0154CC}, // an instruction, 10 on alike
    {0x0154FE, 0x0154FE}, // an instruction, 10 on alike
    {0x01551A, 0x01551A}, // an instruction, 19 on alike
    {0x015546, 0x015546}, // an instruction, 5 on alike
    {0x01555C, 0x01555C}, // the same entry of a jump table, 1 on alike
    {0x015572, 0x015572}, // an instruction, 14 on alike
    {0x01559E, 0x01559E}, // an instruction, 4 on alike
    {0x0155BA, 0x0155BA}, // the same entry of a jump table, 11 on alike
    {0x0155FC, 0x0155FC}, // the same entry of a jump table, 5 on alike
    {0x01560C, 0x01560C}, // the same entry of a jump table, 3 on alike
    {0x015696, 0x015696}, // an instruction, 4 on alike
    {0x015698, 0x015698}, // the same entry of a jump table, 3 on alike
    {0x016FD0, 0x016FD0}, // the same entry of a jump table, 7 on alike
    {0x016FFC, 0x016FFC}, // the same entry of a jump table, 7 on alike
    {0x0170A6, 0x0170A6}, // an instruction, 12 on alike
    {0x017F0C, 0x017F0C}, // an instruction, 6 on alike
    {0x017F22, 0x017F22}, // an instruction, 24 on alike
    {0x017FF4, 0x017FF4}, // an instruction, 20 on alike
    {0x018054, 0x018054}, // an instruction, 24 on alike
    {0x018230, 0x018230}, // an instruction, 12 on alike
    {0x01841C, 0x01841C}, // an instruction, 19 on alike
    {0x01884E, 0x01884E}, // an instruction, 11 on alike
    {0x0188BA, 0x0188BA}, // an instruction, 24 on alike
    {0x018952, 0x018952}, // an instruction, 7 on alike
    {0x018968, 0x018968}, // an instruction, 9 on alike
    {0x018980, 0x018980}, // an instruction, 16 on alike
    {0x0189BA, 0x0189BA}, // an instruction, 24 on alike
    {0x018AB0, 0x018AB0}, // an instruction, 24 on alike
    {0x018E8A, 0x018E8A}, // an instruction, 7 on alike
    {0x019030, 0x019030}, // an instruction, 8 on alike
    {0x01904E, 0x01904E}, // an instruction, 24 on alike
    {0x019172, 0x019172}, // an instruction, 24 on alike
    {0x01923C, 0x01923C}, // an instruction, 13 on alike
    {0x01926A, 0x01926A}, // an instruction, 24 on alike
    {0x0193B8, 0x0193B8}, // an instruction, 24 on alike
    {0x01A728, 0x01A728}, // an instruction, 24 on alike
    {0x01BBC2, 0x01BBC2}, // an instruction, 24 on alike
    {0x01BC3A, 0x01BC3A}, // an instruction, 24 on alike
    {0x01BC88, 0x01BC88}, // an instruction, 7 on alike
    {0x01C3A4, 0x01C3A4}, // an instruction, 17 on alike
    {0x01DE40, 0x01DE40}, // an instruction, 6 on alike
    {0x01DE56, 0x01DE56}, // an instruction, 8 on alike
    {0x01DE6E, 0x01DE6E}, // an instruction, 8 on alike
    {0x01DE86, 0x01DE86}, // an instruction, 8 on alike
    {0x01DE9E, 0x01DE9E}, // an instruction, 5 on alike
    {0x01DEB0, 0x01DEB0}, // an instruction, 8 on alike
    {0x01DECE, 0x01DECE}, // an instruction, 24 on alike
    {0x01DEEA, 0x01DEEA}, // an instruction, 18 on alike
    {0x01DF3A, 0x01DF3A}, // an instruction, 2 on alike
    {0x01DF40, 0x01DF40}, // an instruction, 5 on alike
    {0x01DF50, 0x01DF50}, // an instruction, 7 on alike
    {0x01DF64, 0x01DF64}, // an instruction, 21 on alike
    {0x01DF70, 0x01DF70}, // an instruction, 18 on alike
    {0x01DFC0, 0x01DFC0}, // an instruction, 12 on alike
    {0x01E36E, 0x01E36E}, // an instruction, 17 on alike
    {0x01E3F2, 0x01E3F2}, // an instruction, 10 on alike
    {0x01E450, 0x01E450}, // an instruction, 18 on alike
    {0x01E4A0, 0x01E4A0}, // an instruction, 18 on alike
    {0x01E4F0, 0x01E4F0}, // an instruction, 12 on alike
    {0x01E75E, 0x01E75E}, // an instruction, 9 on alike
    {0x01E77A, 0x01E77A}, // an instruction, 8 on alike
    {0x01E792, 0x01E792}, // an instruction, 8 on alike
    {0x01E7AA, 0x01E7AA}, // an instruction, 5 on alike
    {0x01E7BC, 0x01E7BC}, // an instruction, 8 on alike
    {0x01E7DA, 0x01E7DA}, // an instruction, 24 on alike
    {0x01E7F6, 0x01E7F6}, // an instruction, 18 on alike
    {0x01E846, 0x01E846}, // an instruction, 5 on alike
    {0x01E856, 0x01E856}, // an instruction, 7 on alike
    {0x01E86A, 0x01E86A}, // an instruction, 21 on alike
    {0x01E876, 0x01E876}, // an instruction, 18 on alike
    {0x01E8C6, 0x01E8C6}, // an instruction, 12 on alike
    {0x01E8F4, 0x01E8F4}, // an instruction, 11 on alike
    {0x01E962, 0x01E962}, // an instruction, 7 on alike
    {0x01EE22, 0x01EE22}, // an instruction, 19 on alike
    {0x01EE58, 0x01EE58}, // an instruction, 16 on alike
    {0x01EEFA, 0x01EEFA}, // an instruction, 4 on alike
    {0x01EF16, 0x01EF16}, // an instruction, 24 on alike
    {0x01EFA0, 0x01EFA0}, // an instruction, 24 on alike
    {0x01F280, 0x01F280}, // an instruction, 19 on alike
    {0x01F2B6, 0x01F2B6}, // an instruction, 17 on alike
    {0x01F31E, 0x01F31E}, // an instruction, 4 on alike
    {0x01F33A, 0x01F33A}, // an instruction, 24 on alike
    {0x01F3C4, 0x01F3C4}, // an instruction, 24 on alike
    {0x01F64E, 0x01F64E}, // an instruction, 18 on alike
    {0x01F682, 0x01F682}, // an instruction, 15 on alike
    {0x01F71C, 0x01F71C}, // an instruction, 4 on alike
    {0x01F73A, 0x01F73A}, // an instruction, 24 on alike
    {0x01F7C2, 0x01F7C2}, // an instruction, 24 on alike
    {0x01FDFE, 0x01FDFE}, // an instruction, 11 on alike
    {0x01FE88, 0x01FE88}, // a place the code names so (2/2)
    {0x01FEA0, 0x01FEA0}, // an instruction, 24 on alike
    {0x01FF1A, 0x01FF1A}, // an instruction, 24 on alike
    {0x01FF76, 0x01FF76}, // an instruction, 24 on alike
    {0x01FFCE, 0x01FFCE}, // an instruction, 24 on alike
    {0x02002E, 0x02002E}, // an instruction, 24 on alike
    {0x0200A2, 0x0200A2}, // an instruction, 24 on alike
    {0x020108, 0x020108}, // an instruction, 24 on alike
    {0x02016A, 0x02016A}, // an instruction, 24 on alike
    {0x0201CC, 0x0201CC}, // an instruction, 24 on alike
    {0x020236, 0x020236}, // an instruction, 24 on alike
    {0x020B38, 0x020B38}, // an instruction, 24 on alike
    {0x020C98, 0x020C98}, // an instruction, 11 on alike
    {0x022354, 0x022354}, // an instruction, 5 on alike
    {0x02244C, 0x02244C}, // an instruction, 4 on alike
    {0x0228B8, 0x0228B8}, // an instruction, 24 on alike
    {0x022966, 0x022966}, // an instruction, 5 on alike
    {0x02297A, 0x02297A}, // an instruction, 2 on alike
    {0x0229F2, 0x0229F2}, // an instruction, 5 on alike
    {0x022A06, 0x022A06}, // an instruction, 2 on alike
    {0x026058, 0x026058}, // an instruction, 21 on alike
    {0x027694, 0x027694}, // an instruction, 24 on alike
    {0x0276A6, 0x0276A6}, // an instruction, 24 on alike
    {0x027EC0, 0x027EC0}, // an instruction, 2 on alike
    {0x027EC8, 0x027EC8}, // an instruction, 24 on alike
    {0x027F70, 0x027F70}, // an instruction, 10 on alike
    {0x028192, 0x028192}, // an instruction, 24 on alike
    {0x02824C, 0x02824C}, // an instruction, 24 on alike
    {0x029406, 0x029406}, // an instruction, 24 on alike
    {0x02B7FA, 0x02B7FA}, // an instruction, 8 on alike
    {0x02C7C0, 0x02C7C0}, // an instruction, 3 on alike
    {0x02CE44, 0x02CE44}, // an instruction, 19 on alike
    {0x02CEB0, 0x02CEB0}, // an instruction, 9 on alike
    {0x02CF74, 0x02CF74}, // an instruction, 24 on alike
    {0x02D09A, 0x02D09A}, // an instruction, 3 on alike
    {0x02D278, 0x02D278}, // a place the code names so (1/1)
    {0x02D2B8, 0x02D2B8}, // a place the code names so (1/1)
    {0x02D2F8, 0x02D2F8}, // a place the code names so (1/1)
    {0x02D374, 0x02D374}, // an instruction, 14 on alike
    {0x02D3F2, 0x02D3F2}, // an instruction, 10 on alike
    {0x02D43C, 0x02D43C}, // an instruction, 24 on alike
    {0x02D50C, 0x02D50C}, // an instruction, 16 on alike
    {0x02D544, 0x02D544}, // an instruction, 10 on alike
    {0x02D568, 0x02D568}, // the same bytes, once only
    {0x02D5B2, 0x02D5B2}, // an instruction, 11 on alike
    {0x02D5E6, 0x02D5E6}, // an instruction, 8 on alike
    {0x02D62A, 0x02D62A}, // an instruction, 8 on alike
    {0x07D240, 0x07D240}, // an instruction, 11 on alike
    {0x07D354, 0x07D354}, // the same entry of a jump table, 3 on alike
    {0x07D372, 0x07D372}, // an instruction, 5 on alike
    {0x07D3A2, 0x07D3A2}, // the same entry of a jump table, 3 on alike
    {0x07D3F6, 0x07D3F6}, // the same entry of a jump table, 3 on alike
    {0x07D4BA, 0x07D4BA}, // the same entry of a jump table, 3 on alike
    {0x07D522, 0x07D522}, // a place the code names so (1/1)
    {0x07D534, 0x07D534}, // the same entry of a jump table, 3 on alike
    {0x07D59C, 0x07D59C}, // the same entry of a jump table, 3 on alike
    {0x07D5B0, 0x07D5B0}, // the same entry of a jump table, 13 on alike
    {0x07D600, 0x07D600}, // the same entry of a jump table, 5 on alike
    {0x07D61E, 0x07D61E}, // a place the code names so (2/2)
    {0x07D62A, 0x07D62A}, // an instruction, 10 on alike
    {0x07D656, 0x07D656}, // an instruction, 11 on alike
    {0x07D68A, 0x07D68A}, // an instruction, 13 on alike
    {0x07D6D4, 0x07D6D4}, // an instruction, 5 on alike
    {0x07D6E6, 0x07D6E6}, // an instruction, 6 on alike
    {0x07D6FE, 0x07D6FE}, // an instruction, 4 on alike
    {0x07D70A, 0x07D70A}, // the same entry of a jump table, 1 on alike
    {0x07D710, 0x07D710}, // the same entry of a jump table, 3 on alike
    {0x07D724, 0x07D724}, // the same entry of a jump table, 24 on alike
    {0x07D7C6, 0x07D7C6}, // the same entry of a jump table, 21 on alike
    {0x07D820, 0x07D820}, // the same entry of a jump table, 1 on alike
    {0x07D87C, 0x07D87C}, // a place the code names so (1/1)
    {0x07D8C4, 0x07D8C4}, // a place the code names so (1/1)
    {0x07D8D4, 0x07D8D4}, // a place the code names so (1/1)
    {0x07D8DC, 0x07D8DC}, // a place the code names so (1/1)
    {0x07DDD8, 0x07DDD8}, // the same entry of a jump table, 3 on alike
    {0x07DDEC, 0x07DDEC}, // the same entry of a jump table, 7 on alike
    {0x07DE0A, 0x07DE0A}, // the same entry of a jump table, 9 on alike
    {0x07DE2C, 0x07DE2C}, // the same entry of a jump table, 1 on alike
    {0x07DE32, 0x07DE32}, // the same entry of a jump table, 3 on alike
    {0x07DE46, 0x07DE46}, // the same entry of a jump table, 12 on alike
    {0x07DE78, 0x07DE78}, // the same entry of a jump table, 9 on alike
    {0x07DEC8, 0x07DEC8}, // the same entry of a jump table, 1 on alike
    {0x07DECE, 0x07DECE}, // the same entry of a jump table, 3 on alike
    {0x07DEE2, 0x07DEE2}, // the same entry of a jump table, 3 on alike
    {0x07DEEE, 0x07DEEE}, // the same entry of a jump table, 11 on alike
    {0x07DF18, 0x07DF18}, // the same entry of a jump table, 1 on alike
    {0x07DF1E, 0x07DF1E}, // the same entry of a jump table, 3 on alike
    {0x07DF32, 0x07DF32}, // the same entry of a jump table, 6 on alike
    {0x07DF4C, 0x07DF4C}, // the same entry of a jump table, 12 on alike
    {0x07DF96, 0x07DF96}, // the same entry of a jump table, 1 on alike
    {0x07DF9C, 0x07DF9C}, // the same entry of a jump table, 3 on alike
    {0x07DFB0, 0x07DFB0}, // the same entry of a jump table, 24 on alike
    {0x07E040, 0x07E040}, // the same entry of a jump table, 5 on alike
    {0x07E058, 0x07E058}, // a place the code names so (2/2)
    {0x07E05E, 0x07E05E}, // an instruction, 12 on alike
    {0x07E0A2, 0x07E0A2}, // an instruction, 5 on alike
    {0x07E0BA, 0x07E0BA}, // an instruction, 7 on alike
    {0x07E108, 0x07E108}, // the same entry of a jump table, 1 on alike
    {0x07E10E, 0x07E10E}, // the same entry of a jump table, 3 on alike
    {0x07E122, 0x07E122}, // the same entry of a jump table, 3 on alike
    {0x07E12E, 0x07E12E}, // the same entry of a jump table, 12 on alike
    {0x07E15C, 0x07E15C}, // the same entry of a jump table, 1 on alike
    {0x07E162, 0x07E162}, // the same entry of a jump table, 3 on alike
    {0x07E176, 0x07E176}, // the same entry of a jump table, 17 on alike
    {0x07E1D6, 0x07E1D6}, // the same entry of a jump table, 12 on alike
    {0x07E208, 0x07E208}, // the same entry of a jump table, 1 on alike
    {0x07E20E, 0x07E20E}, // the same entry of a jump table, 3 on alike
    {0x07E222, 0x07E222}, // the same entry of a jump table, 24 on alike
    {0x07E2A8, 0x07E2A8}, // the same entry of a jump table, 19 on alike
    {0x07E2F6, 0x07E2F6}, // the same entry of a jump table, 1 on alike
    {0x07E360, 0x07E360}, // a place the code names so (1/1)
    {0x07E3E0, 0x07E3E0}, // a place the code names so (1/1)
    {0x07E4E0, 0x07E4E0}, // a place the code names so (1/1)
    {0x07E5A8, 0x07E5A8}, // the same entry of a jump table, 3 on alike
    {0x07E5BC, 0x07E5BC}, // the same entry of a jump table, 7 on alike
    {0x07E5D6, 0x07E5D6}, // the same entry of a jump table, 12 on alike
    {0x07E604, 0x07E604}, // the same entry of a jump table, 1 on alike
    {0x07E62C, 0x07E62C}, // the same entry of a jump table, 3 on alike
    {0x07E640, 0x07E640}, // the same entry of a jump table, 10 on alike
    {0x07E672, 0x07E672}, // an instruction, 13 on alike
    {0x07E6A4, 0x07E6A4}, // the same entry of a jump table, 3 on alike
    {0x07E6BC, 0x07E6BC}, // a place the code names so (2/2)
    {0x07E6C0, 0x07E6C0}, // an instruction, 10 on alike
    {0x07E746, 0x07E746}, // an instruction, 14 on alike
    {0x07E778, 0x07E778}, // the same entry of a jump table, 1 on alike
    {0x07E77E, 0x07E77E}, // an instruction, 14 on alike
    {0x07E7B4, 0x07E7B4}, // the same bytes, once only
    {0x07E832, 0x07E832}, // the same bytes, once only
    {0x07E8B0, 0x07E8B0}, // the same bytes, once only
    {0x07E9A8, 0x07E9A8}, // the same bytes, once only
    {0x07EA82, 0x07EA82}, // the same entry of a jump table, 3 on alike
    {0x07EA96, 0x07EA96}, // the same entry of a jump table, 12 on alike
    {0x07EAD8, 0x07EAD8}, // the same entry of a jump table, 3 on alike
    {0x07EAF0, 0x07EAF0}, // a place the code names so (2/2)
    {0x07EAF6, 0x07EAF6}, // an instruction, 5 on alike
    {0x07EB0A, 0x07EB0A}, // an instruction, 9 on alike
    {0x07EB36, 0x07EB36}, // an instruction, 4 on alike
    {0x07EB42, 0x07EB42}, // the same entry of a jump table, 1 on alike
    {0x07EB48, 0x07EB48}, // the same bytes, once only
    {0x07EB88, 0x07EB88}, // the same bytes, once only
    {0x07EBAA, 0x07EBAA}, // the same bytes, once only
    {0x07EBEA, 0x07EBEA}, // the same entry of a jump table, 3 on alike
    {0x07EBFE, 0x07EBFE}, // the same entry of a jump table, 3 on alike
    {0x07EC0A, 0x07EC0A}, // the same entry of a jump table, 22 on alike
    {0x07EC6E, 0x07EC6E}, // the same entry of a jump table, 24 on alike
    {0x07ED14, 0x07ED14}, // a place the code names so (1/1)
    {0x07ED16, 0x07ED16}, // a place the code names so (1/1)
    {0x07ED2C, 0x07ED2C}, // the same entry of a jump table, 1 on alike
    {0x07ED32, 0x07ED32}, // the same bytes, once only
    {0x07ED42, 0x07ED42}, // a place the code names so (1/1)
    {0x07ED44, 0x07ED44}, // the same bytes, once only
    {0x07ED52, 0x07ED52}, // the same bytes, once only
    {0x07ED64, 0x07ED64}, // a table between two that moved alike (other bytes)
    {0x07ED72, 0x07ED72}, // the same entry of a jump table, 3 on alike
    {0x07ED86, 0x07ED86}, // the same entry of a jump table, 12 on alike
    {0x07EDBA, 0x07EDBA}, // the same entry of a jump table, 6 on alike
    {0x07EDD8, 0x07EDD8}, // the same entry of a jump table, 1 on alike
    {0x07EDDE, 0x07EDDE}, // the same entry of a jump table, 3 on alike
    {0x07EDF2, 0x07EDF2}, // the same entry of a jump table, 23 on alike
    {0x07EE54, 0x07EE54}, // a place the code names so (1/1)
    {0x07EE56, 0x07EE56}, // a place the code names so (1/1)
    {0x07EE64, 0x07EE64}, // the same entry of a jump table, 9 on alike
    {0x07EE8A, 0x07EE8A}, // the same entry of a jump table, 1 on alike
    {0x07EE90, 0x07EE90}, // the same entry of a jump table, 3 on alike
    {0x07EEA4, 0x07EEA4}, // the same entry of a jump table, 4 on alike
    {0x07EEB6, 0x07EEB6}, // the same entry of a jump table, 12 on alike
    {0x07EEE6, 0x07EEE6}, // the same entry of a jump table, 1 on alike
    {0x07EEEC, 0x07EEEC}, // the same entry of a jump table, 3 on alike
    {0x07EF00, 0x07EF00}, // the same entry of a jump table, 3 on alike
    {0x07EF0C, 0x07EF0C}, // the same entry of a jump table, 5 on alike
    {0x07EF22, 0x07EF22}, // the same entry of a jump table, 17 on alike
    {0x07EF76, 0x07EF76}, // the same entry of a jump table, 1 on alike
    {0x07EF7C, 0x07EF7C}, // the same entry of a jump table, 3 on alike
    {0x07EF90, 0x07EF90}, // the same entry of a jump table, 19 on alike
    {0x07EFE8, 0x07EFE8}, // a place the code names so (1/1)
    {0x07EFE9, 0x07EFE9}, // a place the code names so (1/1)
    {0x07EFF0, 0x07EFF0}, // a place the code names so (1/1)
    {0x07EFF2, 0x07EFF2}, // the same bytes, once only
    {0x07F030, 0x07F030}, // the same entry of a jump table, 6 on alike
    {0x07F04C, 0x07F04C}, // the same entry of a jump table, 1 on alike
    {0x07F052, 0x07F052}, // the same entry of a jump table, 3 on alike
    {0x07F066, 0x07F066}, // the same entry of a jump table, 6 on alike
    {0x07F07C, 0x07F07C}, // the same entry of a jump table, 5 on alike
    {0x07F09A, 0x07F09A}, // a place the code names so (2/2)
    {0x07F0A6, 0x07F0A6}, // an instruction, 24 on alike
    {0x07F126, 0x07F126}, // an instruction, 11 on alike
    {0x07F150, 0x07F150}, // an instruction, 6 on alike
    {0x07F168, 0x07F168}, // an instruction, 11 on alike
    {0x07F19E, 0x07F19E}, // the same entry of a jump table, 1 on alike
    {0x07F1A4, 0x07F1A4}, // the same entry of a jump table, 3 on alike
    {0x07F1B8, 0x07F1B8}, // the same entry of a jump table, 4 on alike
    {0x07F1C8, 0x07F1C8}, // the same entry of a jump table, 12 on alike
    {0x07F1FC, 0x07F1FC}, // the same entry of a jump table, 1 on alike
    {0x07F202, 0x07F202}, // the same entry of a jump table, 3 on alike
    {0x07F216, 0x07F216}, // the same entry of a jump table, 11 on alike
    {0x07F26A, 0x07F26A}, // the same entry of a jump table, 24 on alike
    {0x07F2EA, 0x07F2EA}, // the same entry of a jump table, 1 on alike
    {0x07F2F0, 0x07F2F0}, // the same entry of a jump table, 3 on alike
    {0x07F304, 0x07F304}, // the same entry of a jump table, 24 on alike
    {0x07F3A2, 0x07F3A2}, // the same entry of a jump table, 24 on alike
    {0x07F432, 0x07F432}, // the same entry of a jump table, 1 on alike
    {0x07F438, 0x07F438}, // the same entry of a jump table, 3 on alike
    {0x07F44C, 0x07F44C}, // the same entry of a jump table, 24 on alike
    {0x07F546, 0x07F546}, // the same entry of a jump table, 3 on alike
    {0x07F552, 0x07F552}, // a place the code names so (2/2)
    {0x07F55A, 0x07F55A}, // the same entry of a jump table, 5 on alike
    {0x07F56A, 0x07F56A}, // the same entry of a jump table, 15 on alike
    {0x07F5A8, 0x07F5A8}, // the same entry of a jump table, 11 on alike
    {0x07F5DA, 0x07F5DA}, // the same entry of a jump table, 20 on alike
    {0x07F634, 0x07F634}, // the same entry of a jump table, 1 on alike
    {0x07F63A, 0x07F63A}, // a place the code names so (4/4)
    {0x07F79E, 0x07F79E}, // the same entry of a jump table, 3 on alike
    {0x07F7B2, 0x07F7B2}, // the same entry of a jump table, 16 on alike
    {0x07F808, 0x07F808}, // the same entry of a jump table, 4 on alike
    {0x07F818, 0x07F818}, // a place the code names so (2/2)
    {0x07F81C, 0x07F81C}, // the same entry of a jump table, 4 on alike
    {0x07F828, 0x07F828}, // the same entry of a jump table, 12 on alike
    {0x07F86A, 0x07F86A}, // the same entry of a jump table, 1 on alike
    {0x07F870, 0x07F870}, // the same entry of a jump table, 3 on alike
    {0x07F884, 0x07F884}, // the same entry of a jump table, 4 on alike
    {0x07F896, 0x07F896}, // the same entry of a jump table, 7 on alike
    {0x07F8B8, 0x07F8B8}, // a place the code names so (2/2)
    {0x07F8BC, 0x07F8BC}, // an instruction, 11 on alike
    {0x07F8EA, 0x07F8EA}, // an instruction, 15 on alike
    {0x07F922, 0x07F922}, // the same entry of a jump table, 1 on alike
    {0x07F928, 0x07F928}, // the same entry of a jump table, 3 on alike
    {0x07F93C, 0x07F93C}, // the same entry of a jump table, 6 on alike
    {0x07F95C, 0x07F95C}, // the same entry of a jump table, 5 on alike
    {0x07F97A, 0x07F97A}, // a place the code names so (2/2)
    {0x07F97E, 0x07F97E}, // an instruction, 5 on alike
    {0x07F9B2, 0x07F9B2}, // an instruction, 11 on alike
    {0x07F9DE, 0x07F9DE}, // the same entry of a jump table, 1 on alike
    {0x07F9E4, 0x07F9E4}, // the same entry of a jump table, 3 on alike
    {0x07F9F8, 0x07F9F8}, // the same entry of a jump table, 9 on alike
    {0x07FA1C, 0x07FA1C}, // the same entry of a jump table, 9 on alike
    {0x07FA6A, 0x07FA6A}, // the same entry of a jump table, 4 on alike
    {0x07FA7C, 0x07FA7C}, // the same entry of a jump table, 1 on alike
    {0x07FA82, 0x07FA82}, // the same entry of a jump table, 3 on alike
    {0x07FA96, 0x07FA96}, // the same entry of a jump table, 13 on alike
    {0x07FADA, 0x07FADA}, // the same entry of a jump table, 9 on alike
    {0x07FAFC, 0x07FAFC}, // the same entry of a jump table, 1 on alike
    {0x07FB02, 0x07FB02}, // the same entry of a jump table, 3 on alike
    {0x07FB16, 0x07FB16}, // the same entry of a jump table, 3 on alike
    {0x07FB22, 0x07FB22}, // the same entry of a jump table, 13 on alike
    {0x07FB58, 0x07FB58}, // the same entry of a jump table, 1 on alike
    {0x07FB5E, 0x07FB5E}, // the same entry of a jump table, 3 on alike
    {0x07FB72, 0x07FB72}, // the same entry of a jump table, 4 on alike
    {0x07FB82, 0x07FB82}, // the same entry of a jump table, 10 on alike
    {0x07FBAC, 0x07FBAC}, // the same entry of a jump table, 4 on alike
    {0x07FBBE, 0x07FBBE}, // the same entry of a jump table, 1 on alike
    {0x07FBC4, 0x07FBC4}, // the same entry of a jump table, 3 on alike
    {0x07FBD8, 0x07FBD8}, // the same entry of a jump table, 4 on alike
    {0x07FBE8, 0x07FBE8}, // the same entry of a jump table, 7 on alike
    {0x07FC06, 0x07FC06}, // the same entry of a jump table, 1 on alike
    {0x07FC0C, 0x07FC0C}, // the same entry of a jump table, 3 on alike
    {0x07FC20, 0x07FC20}, // the same entry of a jump table, 12 on alike
    {0x07FC56, 0x07FC56}, // the same entry of a jump table, 24 on alike
    {0x07FC6E, 0x07FC6E}, // the same entry of a jump table, 18 on alike
    {0x07FCB6, 0x07FCB6}, // the same entry of a jump table, 1 on alike
    {0x07FCF0, 0x07FCF0}, // the same entry of a jump table, 3 on alike
    {0x07FD04, 0x07FD04}, // the same entry of a jump table, 15 on alike
    {0x07FD4A, 0x07FD4A}, // the same entry of a jump table, 10 on alike
    {0x07FE00, 0x07FE00}, // the same entry of a jump table, 1 on alike
    {0x07FE06, 0x07FE06}, // the same entry of a jump table, 3 on alike
    {0x07FE1A, 0x07FE1A}, // the same entry of a jump table, 3 on alike
    {0x07FE26, 0x07FE26}, // the same entry of a jump table, 11 on alike
    {0x07FE54, 0x07FE54}, // the same entry of a jump table, 1 on alike
    {0x07FE5A, 0x07FE5A}, // the same entry of a jump table, 3 on alike
    {0x07FE6E, 0x07FE6E}, // the same entry of a jump table, 5 on alike
    {0x07FE84, 0x07FE84}, // the same entry of a jump table, 5 on alike
    {0x07FEA6, 0x07FEA6}, // a place the code names so (2/2)
    {0x07FEAA, 0x07FEAA}, // an instruction, 8 on alike
    {0x07FECA, 0x07FECA}, // an instruction, 17 on alike
    {0x07FF1A, 0x07FF1A}, // the same entry of a jump table, 5 on alike
    {0x07FF30, 0x07FF30}, // the same entry of a jump table, 1 on alike
    {0x07FF76, 0x07FF76}, // the same entry of a jump table, 3 on alike
    {0x07FF8A, 0x07FF8A}, // the same entry of a jump table, 4 on alike
    {0x07FF9A, 0x07FF9A}, // the same entry of a jump table, 4 on alike
    {0x07FFAE, 0x07FFAE}, // the same entry of a jump table, 1 on alike
    {0x07FFB4, 0x07FFB4}, // the same bytes, once only
    {0x07FFDE, 0x07FFDE}, // the same entry of a jump table, 3 on alike
    {0x07FFF2, 0x07FFF2}, // the same entry of a jump table, 6 on alike
    {0x08000E, 0x08000E}, // the same entry of a jump table, 12 on alike
    {0x08003C, 0x08003C}, // the same entry of a jump table, 9 on alike
    {0x080060, 0x080060}, // the same entry of a jump table, 1 on alike
    {0x080094, 0x080094}, // the same entry of a jump table, 3 on alike
    {0x0800A8, 0x0800A8}, // the same entry of a jump table, 4 on alike
    {0x0800B8, 0x0800B8}, // the same entry of a jump table, 7 on alike
    {0x0800D4, 0x0800D4}, // the same entry of a jump table, 4 on alike
    {0x0800E6, 0x0800E6}, // the same entry of a jump table, 1 on alike
    {0x0800EC, 0x0800EC}, // the same entry of a jump table, 3 on alike
    {0x080100, 0x080100}, // the same entry of a jump table, 7 on alike
    {0x08011C, 0x08011C}, // the same entry of a jump table, 24 on alike
    {0x0801CE, 0x0801CE}, // the same entry of a jump table, 6 on alike
    {0x0801EC, 0x0801EC}, // the same entry of a jump table, 1 on alike
    {0x0801F2, 0x0801F2}, // a place the code names so (1/1)
    {0x080378, 0x080378}, // the same entry of a jump table, 3 on alike
    {0x08038C, 0x08038C}, // the same entry of a jump table, 5 on alike
    {0x0803A4, 0x0803A4}, // the same entry of a jump table, 16 on alike
    {0x0803E2, 0x0803E2}, // the same entry of a jump table, 1 on alike
    {0x0803E8, 0x0803E8}, // the same entry of a jump table, 3 on alike
    {0x0803FC, 0x0803FC}, // the same entry of a jump table, 5 on alike
    {0x080414, 0x080414}, // the same entry of a jump table, 21 on alike
    {0x08045C, 0x08045C}, // the same entry of a jump table, 1 on alike
    {0x080462, 0x080462}, // the same entry of a jump table, 3 on alike
    {0x080476, 0x080476}, // the same entry of a jump table, 5 on alike
    {0x08048E, 0x08048E}, // the same entry of a jump table, 18 on alike
    {0x0804D2, 0x0804D2}, // the same entry of a jump table, 1 on alike
    {0x0804D8, 0x0804D8}, // the same bytes, once only
    {0x0805A4, 0x0805A4}, // the same entry of a jump table, 3 on alike
    {0x0806FA, 0x0806FA}, // the same entry of a jump table, 3 on alike
    {0x08070E, 0x08070E}, // the same entry of a jump table, 20 on alike
    {0x080724, 0x080724}, // the same entry of a jump table, 15 on alike
    {0x080762, 0x080762}, // the same entry of a jump table, 1 on alike
    {0x080768, 0x080768}, // the same entry of a jump table, 3 on alike
    {0x08077C, 0x08077C}, // the same entry of a jump table, 10 on alike
    {0x080792, 0x080792}, // the same entry of a jump table, 5 on alike
    {0x0807A8, 0x0807A8}, // the same entry of a jump table, 4 on alike
    {0x0807BA, 0x0807BA}, // the same entry of a jump table, 1 on alike
    {0x0807C0, 0x0807C0}, // the same entry of a jump table, 3 on alike
    {0x0807D4, 0x0807D4}, // the same entry of a jump table, 21 on alike
    {0x0807F4, 0x0807F4}, // the same entry of a jump table, 14 on alike
    {0x080834, 0x080834}, // the same entry of a jump table, 1 on alike
    {0x08083A, 0x08083A}, // the same entry of a jump table, 4 on alike
    {0x08084A, 0x08084A}, // a place the code names so (2/2)
    {0x080852, 0x080852}, // the same entry of a jump table, 7 on alike
    {0x080864, 0x080864}, // the same entry of a jump table, 3 on alike
    {0x080876, 0x080876}, // the same entry of a jump table, 1 on alike
    {0x08087C, 0x08087C}, // the same entry of a jump table, 3 on alike
    {0x080890, 0x080890}, // the same entry of a jump table, 23 on alike
    {0x0808A6, 0x0808A6}, // the same entry of a jump table, 18 on alike
    {0x08096A, 0x08096A}, // the same entry of a jump table, 1 on alike
    {0x080970, 0x080970}, // the same entry of a jump table, 3 on alike
    {0x080984, 0x080984}, // the same entry of a jump table, 7 on alike
    {0x0809A6, 0x0809A6}, // the same entry of a jump table, 7 on alike
    {0x0809DE, 0x0809DE}, // the same entry of a jump table, 1 on alike
    {0x0809E4, 0x0809E4}, // the same entry of a jump table, 3 on alike
    {0x0809F8, 0x0809F8}, // the same entry of a jump table, 9 on alike
    {0x080A20, 0x080A20}, // the same entry of a jump table, 10 on alike
    {0x080A7A, 0x080A7A}, // the same entry of a jump table, 1 on alike
    {0x09190A, 0x09190A}, // an instruction, 10 on alike
    {0x09192A, 0x09192A}, // an instruction, 7 on alike
    {0x0B7640, 0x0B7640}, // a place the code names so (5/5)
    {0x0B7740, 0x0B7740}, // a place the code names so (1/1)
    {0x0B7940, 0x0B7940}, // a place the code names so (2/2)
    {0x0BB480, 0x0BB480}, // a place the code names so (1/1)
    {0x0BB500, 0x0BB500}, // a place the code names so (1/1)
    {0x0BB580, 0x0BB580}, // a place the code names so (4/4)
    {0x0BC680, 0x0BC680}, // a place the code names so (1/1)
    {0x0BC780, 0x0BC780}, // a place the code names so (1/1)
    {0x0BC880, 0x0BC880}, // a place the code names so (1/1)
    {0x0BCD20, 0x0BCD20}, // a place the code names so (4/4)
    {0x0BCE7A, 0x0BCE7A}, // a place the code names so (2/2)
    {0x0BCEFA, 0x0BCEFA}, // a place the code names so (1/1)
    {0x0BCF7A, 0x0BCF7A}, // a place the code names so (4/4)
    {0x0BF01A, 0x0BF01A}, // a place the code names so (1/1)
    {0x0BF09A, 0x0BF09A}, // a place the code names so (1/1)
    {0x0BF11A, 0x0BF11A}, // a place the code names so (1/1)
    {0x0BF19A, 0x0BF19A}, // a place the code names so (1/1)
    {0x0BF21A, 0x0BF21A}, // a place the code names so (1/1)
    {0x100000, 0x100000}, // a place the code names so (19/19)
    {0x2776B0, 0x2775BC}, // a place the code names so (2/2)
    {0x357CA4, 0x357BB0}, // a place the code names so (3/3)
    {0x35AD18, 0x35AC24}, // a place the code names so (2/2)
    {0x35C918, 0x35C824}, // a place the code names so (2/2)
    {0x38C198, 0x38C0A4}, // a place the code names so (8/8)
    {0x38C218, 0x38C124}, // a place the code names so (8/8)
    {0x38C298, 0x38C1A4}, // a place the code names so (4/4)
    {0x3A0B20, 0x3A0A2C}, // the same bytes, once only
    {0x3A1420, 0x3A132C}, // the same bytes, once only
    {0x3A1660, 0x3A156C}, // a table between two that moved alike (the same bytes)
    {0x3A1680, 0x3A158C}, // a table between two that moved alike (the same bytes)
    {0x3A16A0, 0x3A15AC}, // the same bytes, once only
    {0x3A2640, 0x3A254C}, // the same bytes, once only
    {0x3A2F40, 0x3A2E4C}, // the same bytes, once only
    {0x3A3180, 0x3A308C}, // a table between two that moved alike (the same bytes)
    {0x3A31A0, 0x3A30AC}, // a table between two that moved alike (the same bytes)
    {0x3A31C0, 0x3A30CC}, // the same bytes, once only
    {0xFF0D66, 0xFF0D66}, // a variable the code names so (6/6)
    {0xFF0D6C, 0xFF0D6C}, // a variable the code names so (6/6)
    {0xFF0D70, 0xFF0D70}, // a variable the code names so (6/6)
    {0xFF0E0E, 0xFF0E0E}, // a variable the code names so (3/3)
    {0xFF1E0E, 0xFF1E0E}, // a variable the code names so (4/4)
    {0xFF1E2A, 0xFF1E2A}, // a variable the code names so (5/5)
    {0xFF310E, 0xFF310E}, // a variable the code names so (2/2)
    {0xFF3436, 0xFF3436}, // a variable the code names so (3/3)
    {0xFF3438, 0xFF3438}, // a variable the code names so (3/3)
    {0xFF343A, 0xFF343A}, // a variable the code names so (20/20)
    {0xFF343C, 0xFF343C}, // a variable the code names so (7/7)
    {0xFF343E, 0xFF343E}, // a variable the code names so (2/2)
    {0xFF3442, 0xFF3442}, // a variable the code names so (5/5)
    {0xFF3444, 0xFF3444}, // a variable the code names so (5/5)
    {0xFF3448, 0xFF3448}, // a variable the code names so (2/2)
    {0xFF344A, 0xFF344A}, // a variable the code names so (8/8)
    {0xFF344C, 0xFF344C}, // a variable the code names so (8/8)
    {0xFF344E, 0xFF344E}, // a variable the code names so (12/12)
    {0xFF3450, 0xFF3450}, // a variable the code names so (12/12)
    {0xFF3452, 0xFF3452}, // a variable the code names so (3/3)
    {0xFF345A, 0xFF345A}, // a variable the code names so (3/3)
    {0xFF3462, 0xFF3462}, // a variable the code names so (3/3)
    {0xFF346A, 0xFF346A}, // a variable the code names so (5/5)
    {0xFF346C, 0xFF346C}, // a variable the code names so (6/6)
    {0xFF346E, 0xFF346E}, // a variable the code names so (5/5)
    {0xFF3470, 0xFF3470}, // a variable the code names so (5/5)
    {0xFF3471, 0xFF3471}, // a variable the code names so (6/6)
    {0xFF3476, 0xFF3476}, // a variable the code names so (2/2)
    {0xFF347E, 0xFF347E}, // a variable the code names so (1/1)
    {0xFF3480, 0xFF3480}, // a variable the code names so (1/1)
    {0xFF4302, 0xFF4302}, // a variable the code names so (5/5)
    {0xFF50B0, 0xFF50B0}, // a variable the code names so (5/5)
    {0xFF50B1, 0xFF50B1}, // a variable the code names so (3/3)
    {0xFF8004, 0xFF8004}, // a variable the code names so (61/61)
    {0xFF8008, 0xFF8008}, // a variable the code names so (180/180)
    {0xFF800C, 0xFF800C}, // a variable the code names so (133/133)
    {0xFF8010, 0xFF8010}, // a variable the code names so (279/279)
    {0xFF801A, 0xFF801A}, // a variable the code names so (13/13)
    {0xFF801E, 0xFF801E}, // a variable the code names so (11/11)
    {0xFF8022, 0xFF8022}, // a variable the code names so (71/71)
    {0xFF8024, 0xFF8024}, // a variable the code names so (80/80)
    {0xFF8026, 0xFF8026}, // a variable the code names so (91/91)
    {0xFF8028, 0xFF8028}, // a variable the code names so (102/102)
    {0xFF802A, 0xFF802A}, // a variable the code names so (76/76)
    {0xFF802C, 0xFF802C}, // a variable the code names so (97/97)
    {0xFF802E, 0xFF802E}, // a variable the code names so (6/6)
    {0xFF8058, 0xFF8058}, // a variable the code names so (20/20)
    {0xFF805A, 0xFF805A}, // a variable the code names so (8/8)
    {0xFF805C, 0xFF805C}, // a variable the code names so (11/11)
    {0xFF805E, 0xFF805E}, // a variable the code names so (6/6)
    {0xFF8060, 0xFF8060}, // a variable the code names so (16/16)
    {0xFF8064, 0xFF8064}, // a variable the code names so (7/7)
    {0xFF8072, 0xFF8072}, // the coin words the board's start sets (src/vsav.h) by hand
    {0xFF8076, 0xFF8076}, // a variable the code names so (7/7)
    {0xFF807A, 0xFF807A}, // the coin words the board's start sets (src/vsav.h) by hand
    {0xFF8085, 0xFF8085}, // a variable the code names so (5/5)
    {0xFF8087, 0xFF8087}, // a variable the code names so (6/6)
    {0xFF808A, 0xFF808A}, // a variable the code names so (38/38)
    {0xFF808C, 0xFF808C}, // a variable the code names so (11/11)
    {0xFF808D, 0xFF808D}, // a variable the code names so (16/16)
    {0xFF808F, 0xFF808F}, // a variable the code names so (42/42)
    {0xFF8090, 0xFF8090}, // a variable the code names so (114/114)
    {0xFF8097, 0xFF8097}, // the coin mode the board's start keeps (src/vsav.h) by hand
    {0xFF8098, 0xFF8098}, // a variable the code names so (19/19)
    {0xFF8099, 0xFF8099}, // a variable the code names so (9/9)
    {0xFF809C, 0xFF809C}, // the free play flag the board's start sets (src/vsav.h) by hand
    {0xFF80A0, 0xFF80A0}, // a variable the code names so (11/11)
    {0xFF80A1, 0xFF80A1}, // a variable the code names so (10/10)
    {0xFF80A2, 0xFF80A2}, // a variable the code names so (10/10)
    {0xFF80A3, 0xFF80A3}, // a variable the code names so (15/15)
    {0xFF80A4, 0xFF80A4}, // a variable the code names so (12/12)
    {0xFF80A5, 0xFF80A5}, // a variable the code names so (17/17)
    {0xFF80AC, 0xFF80AC}, // a variable the code names so (53/53)
    {0xFF80B4, 0xFF80B4}, // a variable the code names so (67/67)
    {0xFF80B5, 0xFF80B5}, // a variable the code names so (22/22)
    {0xFF80BB, 0xFF80BB}, // a variable the code names so (10/10)
    {0xFF80BD, 0xFF80BD}, // a variable the code names so (37/37)
    {0xFF80BE, 0xFF80BE}, // a variable the code names so (8/8)
    {0xFF80BF, 0xFF80BF}, // a variable the code names so (17/17)
    {0xFF80D0, 0xFF80D0}, // a variable the code names so (50/50)
    {0xFF80D4, 0xFF80D4}, // a variable the code names so (5/5)
    {0xFF8100, 0xFF8100}, // a variable the code names so (48/48)
    {0xFF8102, 0xFF8102}, // a variable the code names so (7/7)
    {0xFF8107, 0xFF8107}, // a variable the code names so (29/29)
    {0xFF8109, 0xFF8109}, // a variable the code names so (14/14)
    {0xFF810A, 0xFF810A}, // a variable the code names so (5/5)
    {0xFF810B, 0xFF810B}, // a variable the code names so (56/56)
    {0xFF810C, 0xFF810C}, // a variable the code names so (11/11)
    {0xFF810D, 0xFF810D}, // a variable the code names so (68/68)
    {0xFF810E, 0xFF810E}, // a variable the code names so (36/36)
    {0xFF8118, 0xFF8118}, // a variable the code names so (8/8)
    {0xFF8125, 0xFF8125}, // a variable the code names so (4/4)
    {0xFF812C, 0xFF812C}, // a variable the code names so (15/15)
    {0xFF812D, 0xFF812D}, // a variable the code names so (9/9)
    {0xFF8131, 0xFF8131}, // a variable the code names so (6/6)
    {0xFF8133, 0xFF8133}, // a variable the code names so (10/10)
    {0xFF8134, 0xFF8134}, // a variable the code names so (75/75)
    {0xFF8135, 0xFF8135}, // a variable the code names so (5/5)
    {0xFF8137, 0xFF8137}, // a variable the code names so (12/12)
    {0xFF813E, 0xFF813E}, // a variable the code names so (16/16)
    {0xFF8140, 0xFF8140}, // a variable the code names so (18/18)
    {0xFF814C, 0xFF814C}, // a variable the code names so (11/11)
    {0xFF815D, 0xFF815D}, // a variable the code names so (20/20)
    {0xFF8200, 0xFF8200}, // a variable the code names so (4/4)
    {0xFF8280, 0xFF8280}, // a variable the code names so (6/6)
    {0xFF8290, 0xFF8290}, // a variable the code names so (60/60)
    {0xFF8294, 0xFF8294}, // a variable the code names so (22/22)
    {0xFF82A0, 0xFF82A0}, // a variable the code names so (15/15)
    {0xFF82A8, 0xFF82A8}, // a variable the code names so (27/27)
    {0xFF8300, 0xFF8300}, // a variable the code names so (5/5)
    {0xFF8380, 0xFF8380}, // a variable the code names so (10/10)
    {0xFF8390, 0xFF8390}, // a variable between two that moved alike
    {0xFF8398, 0xFF8398}, // a variable the code names so (9/9)
    {0xFF83A0, 0xFF83A0}, // a variable the code names so (6/6)
    {0xFF8400, 0xFF8400}, // a variable the code names so (63/63)
    {0xFF8800, 0xFF8800}, // a variable the code names so (62/62)
    {0xFF9400, 0xFF9400}, // a variable the code names so (4/4)
    {0xFFB400, 0xFFB400}, // a variable the code names so (2/2)
    {0xFFB800, 0xFFB800}, // a variable the code names so (2/2)
    {0xFFC800, 0xFFC800}, // a variable the code names so (2/2)
    {0xFFD400, 0xFFD400}, // a variable the code names so (2/2)
    {0xFFE400, 0xFFE400}, // a variable the code names so (2/2)
    {0xFFE800, 0xFFE800}, // a variable the code names so (4/4)
    {0xFFF420, 0xFFF420}, // a variable the code names so (1/1)
    {0xFFF421, 0xFFF421}, // a variable the code names so (1/1)
    {0xFFF424, 0xFFF424}, // a variable the code names so (4/4)
    {0xFFF425, 0xFFF425}, // a variable the code names so (2/2)
    {0xFFF966, 0xFFF966}, // a variable the code names so (5/5)
    {0xFFF96A, 0xFFF96A}, // a variable the code names so (5/5)
    {0xFFF96E, 0xFFF96E}, // a variable the code names so (5/5)
    {0xFFF972, 0xFFF972}, // a variable the code names so (5/5)
    {0xFFF976, 0xFFF976}, // a variable the code names so (5/5)
    {0xFFF97A, 0xFFF97A}, // a variable the code names so (5/5)
    {0xFFF97E, 0xFFF97E}, // a variable the code names so (5/5)
    {0xFFF982, 0xFFF982}, // a variable the code names so (6/6)
    {0xFFF9BE, 0xFFF9BE}, // a variable the code names so (35/35)
    {0xFFF9BF, 0xFFF9BF}, // a variable the code names so (5/5)
    {0xFFF9C0, 0xFFF9C0}, // a variable the code names so (35/35)
    {0xFFF9C1, 0xFFF9C1}, // a variable the code names so (6/6)
    {0xFFF9C2, 0xFFF9C2}, // a variable the code names so (6/6)
    {0xFFF9C3, 0xFFF9C3}, // a variable the code names so (6/6)
    {0xFFF9C4, 0xFFF9C4}, // a variable the code names so (5/5)
    {0xFFF9C5, 0xFFF9C5}, // a variable the code names so (5/5)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// The characters a player chooses, by the number the game keeps for each (a player's record, +382), with
// what this set calls them and, if another, what the Japanese one does
struct Character {
    uint8_t number;
    const char *name, *otherName;
};
inline constexpr Character kRoster[] = {
    {0x00, "BB Hood", "Bulleta"}, {0x01, "Demitri", nullptr},    {0x02, "Talbain", "Gallon"},     {0x03, "Victor", nullptr},
    {0x04, "Lord Raptor", "Zabel"}, {0x05, "Morrigan", nullptr}, {0x06, "Anakaris", nullptr},     {0x07, "Felicia", nullptr},
    {0x08, "Bishamon", nullptr},  {0x09, "Rikuo", "Aulbath"},   {0x0A, "Sasquatch", nullptr},    {0x0C, "Q-Bee", nullptr},
    {0x0D, "Hsien-Ko", "Lei-Lei"}, {0x0E, "Lilith", nullptr},   {0x0F, "Jedah", nullptr},
};
// The hidden ones (src/choosing.cpp): Gallon's and Bishamon's numbers with bit 4; and what the "Hidden characters"
// feature gives (its words for the menu). The feature works in the rewrites of the choosing code (no hooks: 0)
inline constexpr Character kHidden[] = {{0x12, "Dark Talbain", "Dark Gallon"}, {0x18, "Oboro Bishamon", nullptr}};
inline constexpr uint8_t kDarkGallon = 0x12, kOboroBishamon = 0x18;
inline constexpr uint32_t kHiddenAtColours = 0, kHiddenShadow = 0;
inline constexpr const char *kHiddenWords =
    "Talbain gives Dark Talbain and Bishamon gives Oboro Bishamon (punch or kick picks their colours); the \"?\" box "
    "gives Shadow. For either player, the modes' fighters too.";

// Its Arrange (patched/: the PlayStation 2 collection's, as arcade sets), which this program plays: the sets, the characters
// it has besides, whether its fights have rules of their own and its stages' animations a table of their own, its own Dark
// Gallon if this game has none, and its own of what is further down (kFirstLineOnly, the faces in kPanelTiles)
inline constexpr const char *kArrangeSets = "vsavs01 vsavs02";
inline constexpr std::initializer_list<Character> kArrangeRoster = {{0x10, "Huitzil", nullptr}, {0x11, "Pyron", nullptr}, {0x13, "Donovan", nullptr}, {0x15, "Dee", nullptr}};
// One frame less (src/early_picture.cpp, game.cfg's watches): its program has the same code at the same places as Vampire Savior's
inline constexpr bool kOneFrameLess = true;
// Where the interrupt writes the layers' bases to the registers (move.w 0x40(a5),$804102) and the frame service begins: the
// same in each game made from this program (its work RAM variables are too: src/early_picture.cpp)
inline constexpr uint32_t kEarlyWriteBases = 0x001282, kEarlyFrameService = 0x00161A;
inline constexpr bool kArrangeHasRules = false, kOwnStageAnimations = true;
inline constexpr uint8_t kArrangeDarkGallon = 0;
inline constexpr uint32_t kArrangeFirstLineOnly = 0xEFBAEF96, kArrangeFaces[2] = {0x1FFA0, 0x1FFA8};

// The stages, in the order of their numbers (the word at FF8100 is the number doubled)
inline constexpr const char *kStageNames[] = {
    "Feast of the Damned", "Concrete Cave", "Tower of Arrogance", "Red Thirst", "Deserted Chateau", "Abaraya",
    "Vanity Paradise", "War Agony", "Forever Torment", "Green Scream", "Iron Horse, Iron Terror", "Fetus of God",
};


// Other games' stages, shown after these (fight/guest_stages.h; src/stages.cpp: each run from its own stage code), in the
// lists a stage is chosen from by name (the menu's Stage page's, the stage viewer's): the first Darkstalkers' (each
// character's, in that game's order), then Street Fighter Alpha 2's (game.cfg's guests, in the same order)
template <size_t A, size_t B>
constexpr std::array<const char *, A + B> Joined(const std::array<const char *, A> &a, const std::array<const char *, B> &b) {
    std::array<const char *, A + B> out{};
    for (size_t i = 0; i < A; i++) {
        out[i] = a[i];
    }
    for (size_t i = 0; i < B; i++) {
        out[A + i] = b[i];
    }
    return out;
}
inline constexpr auto kMoreStageNames = Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(dstlk_guest::kStageNames, sfa2_guest::kStageNames), sfa3_guest::kStageNames), ssf2t_guest::kStageNames), sfa_guest::kStageNames), nwarr_guest::kStageNames), msh_guest::kStageNames), xmvsf_guest::kStageNames), mshvsf_guest::kStageNames), mvsc_guest::kStageNames), xmcota_guest::kStageNames), pocket_fighter_guest::kStageNames), cybots_guest::kStageNames), sf2_guest::kStageNames),
                                             sf2ce_guest::kStageNames), sf2hf_guest::kStageNames);

// The frame's lists of objects to draw that the objects of kind 12 have, one for each depth (src/picture.cpp)
inline constexpr int kTwelveLists = 7;

// Each stage's own tune (src/modes.cpp: the stage viewer's music)
inline constexpr uint16_t kStageTunes[] = {0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14};

// Its music, for a custom soundtrack (src/music.cpp): the sound program (driver 1.30) keeps a table of its songs (a
// word, how many; song 0's entry four bytes on), and each piece of music named. Found by playing: each stage, the
// arcade ladder to the end with every character (player 1's character byte held), a lost game and attract mode
// (CPS2RECOMP_SOUNDTRACK_LOG), and --music-test for the ones the board plays once (`true`: quiet before 90 s)
struct Song {
    uint16_t number;
    const char *name, *title;
    bool once = false;
};
inline constexpr uint32_t kSongTable = 0x9006, kSongCount = 0x6D8;
inline constexpr Song kSongs[] = {
    // Each stage's own (kStageTunes)
    {0x09, "feast_of_the_damned", "Feast of the Damned"},
    {0x0A, "concrete_cave", "Concrete Cave"},
    {0x0B, "tower_of_arrogance", "Tower of Arrogance"},
    {0x0C, "red_thirst", "Red Thirst"},
    {0x0D, "deserted_chateau", "Deserted Chateau"},
    {0x0E, "abaraya", "Abaraya"},
    {0x0F, "vanity_paradise", "Vanity Paradise"},
    {0x10, "war_agony", "War Agony"},
    {0x11, "forever_torment", "Forever Torment"},
    {0x12, "green_scream", "Green Scream"},
    {0x13, "iron_horse_iron_terror", "Iron Horse, Iron Terror"},
    {0x14, "fetus_of_god", "Fetus of God"},
    // Around the fights
    {0x55, "qsound", "The QSound logo", true},
    {0x57, "capcom", "The Capcom logo", true},
    {0x01, "opening", "The opening", true},
    {0x02, "character_select", "Character select"},
    {0x03, "next", "Between a win and the next versus screen"},
    {0x05, "versus", "Versus screen", true},
    {0x47, "rival", "Before the last fight (the rival)"},
    {0xE2, "jedah_appears", "Jedah appears", true},
    {0x06, "continue", "Continue?"},
    {0x07, "game_over", "Game over", true},
    {0x08, "ranking", "Score ranking", true},
    {0x45, "staff_roll", "Staff roll"},
    // The winner's, on the screen after a win
    {0x15, "bulleta_win", "BB Hood wins"},
    {0x16, "demitri_win", "Demitri wins"},
    {0x17, "gallon_win", "Talbain wins"},
    {0x18, "victor_win", "Victor wins"},
    {0x19, "zabel_win", "Lord Raptor wins"},
    {0x1A, "morrigan_win", "Morrigan wins"},
    {0x1B, "anakaris_win", "Anakaris wins"},
    {0x1C, "felicia_win", "Felicia wins"},
    {0x1D, "bishamon_win", "Bishamon wins"},
    {0x1E, "aulbath_win", "Rikuo wins"},
    {0x1F, "sasquatch_win", "Sasquatch wins"},
    {0x21, "qbee_win", "Q-Bee wins"},
    {0x22, "leilei_win", "Hsien-Ko wins"},
    {0x23, "lilith_win", "Lilith wins"},
    {0x24, "jedah_win", "Jedah wins"},
    // The endings (Q-Bee's and Lei-Lei's by the order of the others: not seen yet)
    {0x25, "bulleta_ending", "BB Hood's ending"},
    {0x26, "demitri_ending", "Demitri's ending", true},
    {0x27, "gallon_ending", "Talbain's ending", true},
    {0x28, "victor_ending", "Victor's ending"},
    {0x29, "zabel_ending", "Lord Raptor's ending"},
    {0x2A, "morrigan_ending", "Morrigan's ending"},
    {0x2B, "anakaris_ending", "Anakaris's ending"},
    {0x2C, "felicia_ending", "Felicia's ending"},
    {0x2D, "bishamon_ending", "Bishamon's ending"},
    {0x2E, "aulbath_ending", "Rikuo's ending"},
    {0x2F, "sasquatch_ending", "Sasquatch's ending"},
    {0x31, "qbee_ending", "Q-Bee's ending"},
    {0x32, "leilei_ending", "Hsien-Ko's ending"},
    {0x33, "lilith_ending", "Lilith's ending"},
    {0x34, "jedah_ending", "Jedah's ending"},
    // Music the game has whose place is not known yet
    {0x04, "music_04", "Where it plays is not known yet", true},
    {0x35, "music_35", "Where it plays is not known yet"},
    {0x36, "music_36", "Where it plays is not known yet"},
    {0x37, "music_37", "Where it plays is not known yet"},
    {0x38, "music_38", "Where it plays is not known yet"},
    {0x39, "music_39", "Where it plays is not known yet"},
    {0x3A, "music_3a", "Where it plays is not known yet"},
    {0x3B, "music_3b", "Where it plays is not known yet"},
    {0x3C, "music_3c", "Where it plays is not known yet"},
    {0x3D, "music_3d", "Where it plays is not known yet"},
    {0x3E, "music_3e", "Where it plays is not known yet"},
    {0x3F, "music_3f", "Where it plays is not known yet"},
    {0x42, "music_42", "Where it plays is not known yet"},
    {0x43, "music_43", "Where it plays is not known yet"},
    {0x44, "music_44", "Where it plays is not known yet"},
    {0x46, "music_46", "Where it plays is not known yet"},
    {0x4E, "music_4e", "Where it plays is not known yet"},
    {0x4F, "music_4f", "Where it plays is not known yet"},
    {0x50, "music_50", "Where it plays is not known yet"},
    {0x51, "music_51", "Where it plays is not known yet"},
    {0x52, "music_52", "Where it plays is not known yet"},
    {0x53, "music_53", "Where it plays is not known yet"},
    {0x54, "music_54", "Where it plays is not known yet", true},
    {0x478, "music_478", "Where it plays is not known yet", true},
};

// Where the hit test goes on to when an attack has hit (src/collision.cpp): HitLands (018230)
inline constexpr uint32_t kHitTestHit = 0x018230;

// How the fight's rules differ from game to game (src/fight.cpp, src/edges.cpp; 0: as in Vampire Savior):
// - a byte of the attacker's record that, set, has all of a hit's damage taken for good, and where (from A5) the game
//   keeps A0 while it looks
// - one more kind of attack that is an overhead
// - a byte of the victim's record that, set, lets it guard the attacks that cannot be guarded
// - how near (across) the other player has to be for a player to guard by being near
// - a byte of a player's record set (FF) when the player is kept in at the picture's edge
inline constexpr uint32_t kAllForGood = 0;
inline constexpr int32_t kAllForGoodKeep = 0;
inline constexpr uint8_t kOverheadToo = 0;
inline constexpr uint32_t kGuardsAnything = 0;
inline constexpr uint16_t kGuardNear = 0x80;
inline constexpr uint32_t kAtEdgeToo = 0;

// How the computer player differs from game to game (src/computer.cpp; as Vampire Savior's here):
// - the stocks a wait for a stock move (kind 22) needs, and a byte of the player's record that, set, keeps it from one
// - one more character whose jump's move waits while its +1BC is set (-1: none)
// - how near (across) the end of the other's attack has to be for it to be coming, and whether the numbers of its
//   attack's boxes are read unsigned
// - whether the guarding pose crouches for the other's low attacks too
inline constexpr uint8_t kStockMoveStocks = 1;
inline constexpr uint32_t kNoStockMove = 0x111;
inline constexpr int kJumpMoveWaitsToo = -1;
inline constexpr uint16_t kComingNear = 0x80;
inline constexpr bool kComingBoxesUnsigned = false;
inline constexpr bool kGuardsLowAttacks = false;

// Tiles of the objects the port tells apart (src/machines.cpp, src/widescreen.cpp), from one to one less than the
// other: the shadows (colour set 22), the panel's faces beside the bars (drawn in the players' own colours), the red
// curtain between a match's screens (set 3)
inline constexpr uint32_t kShadowTiles[2] = {0xF8E0, 0xF920};
inline constexpr uint32_t kPanelTiles[2] = {0x13800, 0x14400};
inline constexpr uint32_t kCurtainTiles[2] = {0x2C600, 0x2FE00};

// The characters whose three other palettes go elsewhere when their effects need them, a bit by number (02ADB2)
inline constexpr uint32_t kFirstLineOnly = 0xEF92EF96;

// The ROM file whose colours PalMod changes, and which set it is
inline constexpr const char *kColoursFile = "vm3.10b", *kColoursFileWhose = "the export sets', 970519";

// What this game's own sources add (none: Vampire Savior's sources are all it has)
// Other games' stages (src/stages.cpp), as a game of these sources' own does last
void RegisterOtherStages();
inline void RegisterOwnSources() {
    RegisterOtherStages();
}

// What a character put in by a mode in place of the one chosen needs besides its number (src/training.cpp)
inline void CharacterPut(uint32_t, int) {}


} // namespace vsav::family
