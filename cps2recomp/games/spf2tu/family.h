// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The USA release as one of the games made from the European release's program, whose sources it builds
// (games/puzzle_fighter/src; places.h there): where the places those sources name are in this game.
#pragma once

#include <array>
#include <cstdint>

namespace spf2::family {

struct Place {
    uint32_t puzzle_fighter, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x001076, 0x001076}, // an instruction, 17 on alike
    {0x0013A0, 0x0013A0}, // an instruction, 1 on alike
    {0x0057A4, 0x0057A4}, // an instruction, 24 on alike
    {0x005AD2, 0x005AD2}, // an instruction, 22 on alike
    {0x006634, 0x006634}, // an instruction, 7 on alike
    {0x006650, 0x006650}, // an instruction, 24 on alike
    {0x0068B4, 0x0068B4}, // an instruction, 3 on alike
    {0x0069E0, 0x0069E0}, // an instruction, 3 on alike
    {0x0069F8, 0x0069F8}, // the same entry of a jump table, 3 on alike
    {0x006CD2, 0x006CD2}, // the same entry of a jump table, 3 on alike
    {0x006FBC, 0x006FBC}, // a place the code names so (1/1)
    {0x006FC4, 0x006FC4}, // a place the code names so (1/1)
    {0x006FCC, 0x006FCC}, // the same entry of a jump table, 3 on alike
    {0x00718A, 0x00718A}, // the same entry of a jump table, 3 on alike
    {0x007314, 0x007314}, // the same entry of a jump table, 3 on alike
    {0x007452, 0x007452}, // an instruction, 3 on alike
    {0x0077BE, 0x0077BE}, // an instruction, 9 on alike
    {0x0078FA, 0x0078FA}, // a place the code names so (1/1)
    {0x007906, 0x007906}, // a place the code names so (1/1)
    {0x007AC6, 0x007AC6}, // the same entry of a jump table, 3 on alike
    {0x007C7E, 0x007C7E}, // an instruction, 2 on alike
    {0x007D0C, 0x007D0C}, // an instruction, 24 on alike
    {0x007D94, 0x007D94}, // an instruction, 24 on alike
    {0x007DEA, 0x007DEA}, // a place the code names so (1/1)
    {0x007DF2, 0x007DF2}, // an instruction, 24 on alike
    {0x007F46, 0x007F46}, // an instruction, 2 on alike
    {0x008246, 0x008246}, // a place the code names so (2/2)
    {0x0082EA, 0x0082EA}, // an instruction, 6 on alike
    {0x008470, 0x008470}, // an instruction, 24 on alike
    {0x008602, 0x008602}, // a place the code names so (1/1)
    {0x00867A, 0x00867A}, // a place the code names so (2/2)
    {0x008682, 0x008682}, // a place the code names so (6/6)
    {0x0086A2, 0x0086A2}, // a place the code names so (1/1)
    {0x0086C2, 0x0086C2}, // a place the code names so (1/1)
    {0x00A046, 0x00A046}, // an instruction, 24 on alike
    {0x00A262, 0x00A262}, // the same entry of a jump table, 24 on alike
    {0x00A378, 0x00A378}, // an instruction, 11 on alike
    {0x00A3A2, 0x00A3A2}, // the same entry of a jump table, 3 on alike
    {0x00A658, 0x00A658}, // a place the code names so (2/2)
    {0x00A660, 0x00A660}, // the same entry of a jump table, 3 on alike
    {0x00A6CA, 0x00A6CA}, // an instruction, 3 on alike
    {0x00A6D6, 0x00A6D6}, // a place the code names so (2/2)
    {0x00A6DE, 0x00A6DE}, // the same entry of a jump table, 24 on alike
    {0x00A78C, 0x00A78C}, // the same entry of a jump table, 3 on alike
    {0x00A7CE, 0x00A7CE}, // the same entry of a jump table, 7 on alike
    {0x00A7EA, 0x00A7EA}, // the same entry of a jump table, 10 on alike
    {0x00A810, 0x00A810}, // an instruction, 5 on alike
    {0x00A8DA, 0x00A8DA}, // an instruction, 14 on alike
    {0x00A908, 0x00A908}, // an instruction, 6 on alike
    {0x00A920, 0x00A920}, // a place the code names so (2/2)
    {0x00A928, 0x00A928}, // the same entry of a jump table, 4 on alike
    {0x00A95C, 0x00A95C}, // the same entry of a jump table, 5 on alike
    {0x00A972, 0x00A972}, // the same entry of a jump table, 7 on alike
    {0x00A996, 0x00A996}, // the same entry of a jump table, 13 on alike
    {0x00A9E0, 0x00A9E0}, // an instruction, 3 on alike
    {0x00A9EC, 0x00A9EC}, // a place the code names so (2/2)
    {0x00A9F4, 0x00A9F4}, // the same entry of a jump table, 13 on alike
    {0x00AA2E, 0x00AA2E}, // the same entry of a jump table, 5 on alike
    {0x00AA40, 0x00AA40}, // the same entry of a jump table, 8 on alike
    {0x00AA60, 0x00AA60}, // the same entry of a jump table, 24 on alike
    {0x00AAF6, 0x00AAF6}, // an instruction, 24 on alike
    {0x00ABCC, 0x00ABCC}, // the same entry of a jump table, 3 on alike
    {0x00ADD2, 0x00ADD2}, // the same entry of a jump table, 3 on alike
    {0x00AE7A, 0x00AE7A}, // a place the code names so (1/1)
    {0x00AF50, 0x00AF50}, // the same entry of a jump table, 3 on alike
    {0x00B284, 0x00B284}, // an instruction, 9 on alike
    {0x00B2FC, 0x00B2FC}, // an instruction, 14 on alike
    {0x00B32A, 0x00B32A}, // an instruction, 17 on alike
    {0x00B352, 0x00B352}, // an instruction, 6 on alike
    {0x00B4B0, 0x00B4B0}, // a place the code names so (1/1)
    {0x00B576, 0x00B576}, // an instruction, 24 on alike
    {0x00B636, 0x00B636}, // an instruction, 3 on alike
    {0x00B846, 0x00B846}, // an instruction, 3 on alike
    {0x00B992, 0x00B992}, // an instruction, 10 on alike
    {0x00B9B2, 0x00B9B2}, // an instruction, 12 on alike
    {0x00B9D8, 0x00B9D8}, // an instruction, 12 on alike
    {0x00BA00, 0x00BA00}, // an instruction, 11 on alike
    {0x00BA22, 0x00BA22}, // an instruction, 11 on alike
    {0x00BA44, 0x00BA44}, // an instruction, 10 on alike
    {0x00BAB2, 0x00BAB2}, // an instruction, 18 on alike
    {0x00BB16, 0x00BB16}, // an instruction, 24 on alike
    {0x00BB8C, 0x00BB8C}, // an instruction, 20 on alike
    {0x00BBC8, 0x00BBC8}, // the same bytes, once only
    {0x00BBE8, 0x00BBE8}, // the same bytes, once only
    {0x00BC02, 0x00BC02}, // an instruction, 19 on alike
    {0x00BC44, 0x00BC44}, // a place the code names so (1/1)
    {0x00BC78, 0x00BC78}, // a place the code names so (1/1)
    {0x00BCF8, 0x00BCF8}, // a place the code names so (1/1)
    {0x00BD38, 0x00BD38}, // an instruction, 24 on alike
    {0x00BDAC, 0x00BDAC}, // an instruction, 12 on alike
    {0x00BEFA, 0x00BEFA}, // an instruction, 4 on alike
    {0x00BF48, 0x00BF48}, // an instruction, 15 on alike
    {0x00BF88, 0x00BF88}, // an instruction, 8 on alike
    {0x00BFAE, 0x00BFAE}, // an instruction, 9 on alike
    {0x00C034, 0x00C034}, // a place the code names so (2/2)
    {0x00C05E, 0x00C05E}, // an instruction, 24 on alike
    {0x00C106, 0x00C106}, // an instruction, 14 on alike
    {0x00C13E, 0x00C13E}, // an instruction, 15 on alike
    {0x00C176, 0x00C176}, // an instruction, 21 on alike
    {0x00C1E8, 0x00C1E8}, // an instruction, 2 on alike
    {0x00C1FA, 0x00C1FA}, // an instruction, 6 on alike
    {0x00C218, 0x00C218}, // an instruction, 6 on alike
    {0x00C236, 0x00C236}, // an instruction, 4 on alike
    {0x00C24C, 0x00C24C}, // an instruction, 4 on alike
    {0x00C262, 0x00C262}, // an instruction, 4 on alike
    {0x00C278, 0x00C278}, // an instruction, 4 on alike
    {0x00C28E, 0x00C28E}, // an instruction, 7 on alike
    {0x00C2B0, 0x00C2B0}, // an instruction, 5 on alike
    {0x00C2C6, 0x00C2C6}, // an instruction, 3 on alike
    {0x00C2D8, 0x00C2D8}, // an instruction, 16 on alike
    {0x00C31E, 0x00C31E}, // an instruction, 24 on alike
    {0x00C4EA, 0x00C4EA}, // an instruction, 1 on alike
    {0x00C4F0, 0x00C4F0}, // an instruction, 4 on alike
    {0x00C500, 0x00C500}, // an instruction, 2 on alike
    {0x00C50C, 0x00C50C}, // an instruction, 24 on alike
    {0x00C5E2, 0x00C5E2}, // an instruction, 9 on alike
    {0x00C60A, 0x00C60A}, // an instruction, 10 on alike
    {0x00C79E, 0x00C79E}, // an instruction, 14 on alike
    {0x00C7DE, 0x00C7DE}, // an instruction, 18 on alike
    {0x00C89E, 0x00C89E}, // an instruction, 6 on alike
    {0x00C8B8, 0x00C8B8}, // an instruction, 5 on alike
    {0x00C8CC, 0x00C8CC}, // an instruction, 5 on alike
    {0x00C8E0, 0x00C8E0}, // an instruction, 6 on alike
    {0x00C8F8, 0x00C8F8}, // an instruction, 11 on alike
    {0x00C948, 0x00C948}, // an instruction, 24 on alike
    {0x00C9BE, 0x00C9BE}, // an instruction, 24 on alike
    {0x00CC14, 0x00CC14}, // an instruction, 6 on alike
    {0x00CCC6, 0x00CCC6}, // an instruction, 24 on alike
    {0x00CEC4, 0x00CEC4}, // an instruction, 24 on alike
    {0x00D01C, 0x00D01C}, // an instruction, 15 on alike
    {0x00D058, 0x00D058}, // an instruction, 18 on alike
    {0x00D26A, 0x00D26A}, // an instruction, 24 on alike
    {0x00D3D6, 0x00D3D6}, // an instruction, 16 on alike
    {0x00D462, 0x00D462}, // an instruction, 18 on alike
    {0x00D6D6, 0x00D6D6}, // an instruction, 24 on alike
    {0x00D76E, 0x00D76E}, // an instruction, 14 on alike
    {0x00D824, 0x00D824}, // an instruction, 24 on alike
    {0x00D8BC, 0x00D8BC}, // an instruction, 23 on alike
    {0x00D9AE, 0x00D9AE}, // an instruction, 17 on alike
    {0x00DAFA, 0x00DAFA}, // an instruction, 24 on alike
    {0x00DCD6, 0x00DCD6}, // an instruction, 24 on alike
    {0x00E0EE, 0x00E0EE}, // an instruction, 24 on alike
    {0x00E8BC, 0x00E8BC}, // an instruction, 24 on alike
    {0x00ECAA, 0x00ECAA}, // an instruction, 17 on alike
    {0x00ECEC, 0x00ECEC}, // an instruction, 24 on alike
    {0x00EEB0, 0x00EEB0}, // an instruction, 24 on alike
    {0x00F060, 0x00F060}, // an instruction, 24 on alike
    {0x00F72A, 0x00F72A}, // an instruction, 24 on alike
    {0x00F8E0, 0x00F8E0}, // an instruction, 24 on alike
    {0x00FAB0, 0x00FAB0}, // an instruction, 24 on alike
    {0x00FCC6, 0x00FCC6}, // an instruction, 1 on alike
    {0x00FD64, 0x00FD64}, // an instruction, 1 on alike
    {0x00FEA8, 0x00FEA8}, // an instruction, 19 on alike
    {0x00FEE4, 0x00FEE4}, // an instruction, 17 on alike
    {0x00FF14, 0x00FF14}, // an instruction, 7 on alike
    {0x00FF3C, 0x00FF3C}, // an instruction, 24 on alike
    {0x00FF98, 0x00FF98}, // a place the code names so (1/1)
    {0x00FFD8, 0x00FFD8}, // a place the code names so (1/1)
    {0x00FFF8, 0x00FFF8}, // a place the code names so (1/1)
    {0x0100C8, 0x0100C8}, // a place the code names so (1/1)
    {0x010110, 0x010110}, // a place the code names so (1/1)
    {0x010130, 0x010130}, // a place the code names so (1/1)
    {0x010150, 0x010150}, // a place the code names so (1/1)
    {0x010160, 0x010160}, // a place the code names so (1/1)
    {0x010178, 0x010178}, // a place the code names so (1/1)
    {0x010188, 0x010188}, // a place the code names so (1/1)
    {0x011208, 0x011208}, // an instruction, 2 on alike
    {0x01120C, 0x01120C}, // an instruction, 13 on alike
    {0x01166C, 0x01166C}, // an instruction, 11 on alike
    {0x01182A, 0x01182A}, // an instruction, 24 on alike
    {0x011916, 0x011916}, // an instruction, 15 on alike
    {0x011948, 0x011948}, // an instruction, 14 on alike
    {0x011974, 0x011974}, // an instruction, 23 on alike
    {0x011A1A, 0x011A1A}, // an instruction, 24 on alike
    {0x011A26, 0x011A26}, // an instruction, 24 on alike
    {0x011AB8, 0x011AB8}, // an instruction, 24 on alike
    {0x011B3A, 0x011B3A}, // an instruction, 6 on alike
    {0x011BBE, 0x011BBE}, // an instruction, 24 on alike
    {0x011C80, 0x011C80}, // an instruction, 24 on alike
    {0x011D06, 0x011D06}, // an instruction, 24 on alike
    {0x011DB8, 0x011DB8}, // an instruction, 24 on alike
    {0x011E6A, 0x011E6A}, // an instruction, 24 on alike
    {0x011F34, 0x011F34}, // an instruction, 11 on alike
    {0x012082, 0x012082}, // an instruction, 15 on alike
    {0x0120F8, 0x0120F8}, // an instruction, 4 on alike
    {0x012108, 0x012108}, // an instruction, 13 on alike
    {0x0121FA, 0x0121FA}, // an instruction, 13 on alike
    {0x0122EC, 0x0122EC}, // an instruction, 14 on alike
    {0x012314, 0x012314}, // an instruction, 9 on alike
    {0x0123BE, 0x0123BE}, // an instruction, 15 on alike
    {0x012424, 0x012424}, // an instruction, 24 on alike
    {0x012498, 0x012498}, // a place the code names so (1/1)
    {0x0124B8, 0x0124B8}, // a place the code names so (1/1)
    {0x012578, 0x012578}, // a place the code names so (1/1)
    {0x012778, 0x012778}, // a place the code names so (1/1)
    {0x0127B8, 0x0127B8}, // a place the code names so (2/2)
    {0x012BC8, 0x012BC8}, // a place the code names so (1/1)
    {0x012BD8, 0x012BD8}, // a place the code names so (1/1)
    {0x012BF8, 0x012BF8}, // a place the code names so (1/1)
    {0x012C20, 0x012C20}, // a place the code names so (1/1)
    {0x012C70, 0x012C70}, // a place the code names so (1/1)
    {0x012CA0, 0x012CA0}, // a place the code names so (1/1)
    {0x012D00, 0x012D00}, // a place the code names so (1/1)
    {0x012DA0, 0x012DA0}, // a place the code names so (1/1)
    {0x012E20, 0x012E20}, // a place the code names so (1/1)
    {0x013220, 0x013220}, // a place the code names so (1/1)
    {0x013420, 0x013420}, // a place the code names so (1/1)
    {0x013620, 0x013620}, // an instruction, 7 on alike
    {0x01367E, 0x01367E}, // an instruction, 24 on alike
    {0x013846, 0x013846}, // an instruction, 9 on alike
    {0x013AA8, 0x013AA8}, // an instruction, 12 on alike
    {0x013AFC, 0x013AFC}, // an instruction, 9 on alike
    {0x013B3C, 0x013B3C}, // an instruction, 12 on alike
    {0x013C30, 0x013C30}, // a place the code names so (1/1)
    {0x013C60, 0x013C60}, // an instruction, 24 on alike
    {0x0140B8, 0x0140B8}, // an instruction, 16 on alike
    {0x0142D2, 0x0142D2}, // an instruction, 8 on alike
    {0x014314, 0x014314}, // an instruction, 24 on alike
    {0x014390, 0x014390}, // an instruction, 11 on alike
    {0x0143B2, 0x0143B2}, // an instruction, 21 on alike
    {0x0143F6, 0x0143F6}, // a place the code names so (2/2)
    {0x01495A, 0x01495A}, // an instruction, 24 on alike
    {0x0151F0, 0x0151F0}, // an instruction, 24 on alike
    {0x01565A, 0x01565A}, // an instruction, 9 on alike
    {0x015676, 0x015676}, // an instruction, 5 on alike
    {0x015690, 0x015690}, // an instruction, 4 on alike
    {0x01569C, 0x01569C}, // an instruction, 12 on alike
    {0x0156C8, 0x0156C8}, // an instruction, 4 on alike
    {0x015740, 0x015740}, // an instruction, 9 on alike
    {0x01575E, 0x01575E}, // an instruction, 11 on alike
    {0x015784, 0x015784}, // a place the code names so (1/1)
    {0x015794, 0x015794}, // an instruction, 5 on alike
    {0x015798, 0x015798}, // an instruction, 4 on alike
    {0x0157B4, 0x0157B4}, // an instruction, 17 on alike
    {0x0157F0, 0x0157F0}, // an instruction, 19 on alike
    {0x015834, 0x015834}, // a place the code names so (1/1)
    {0x015844, 0x015844}, // a place the code names so (1/1)
    {0x0158C4, 0x0158C4}, // a place the code names so (1/1)
    {0x0158D4, 0x0158D4}, // a place the code names so (1/1)
    {0x0158F4, 0x0158F4}, // a place the code names so (1/1)
    {0x015934, 0x015934}, // a place the code names so (1/1)
    {0x015944, 0x015944}, // a place the code names so (1/1)
    {0x015984, 0x015984}, // the same entry of a jump table, 24 on alike
    {0x015AAE, 0x015AAE}, // a place the code names so (2/2)
    {0x015AC2, 0x015AC2}, // a place the code names so (1/1)
    {0x015B2E, 0x015B2E}, // a place the code names so (1/1)
    {0x015B34, 0x015B34}, // a place the code names so (1/1)
    {0x015DA0, 0x015DA0}, // a place the code names so (1/1)
    {0x015DC2, 0x015DC2}, // a place the code names so (1/1)
    {0x015E34, 0x015E34}, // a place the code names so (1/1)
    {0x01604C, 0x01604C}, // a place the code names so (1/1)
    {0x0166C4, 0x0166C4}, // a place the code names so (1/1)
    {0x01674A, 0x01674A}, // an instruction, 17 on alike
    {0x01674E, 0x01674E}, // an instruction, 16 on alike
    {0x016A3A, 0x016A3A}, // an instruction, 12 on alike
    {0x016A68, 0x016A68}, // a place the code names so (1/1)
    {0x016B78, 0x016B78}, // an instruction, 12 on alike
    {0x016BA6, 0x016BA6}, // a place the code names so (1/1)
    {0x016BCA, 0x016BCA}, // an instruction, 12 on alike
    {0x016BF8, 0x016BF8}, // a place the code names so (1/1)
    {0x016C0C, 0x016C0C}, // an instruction, 24 on alike
    {0x016C98, 0x016C98}, // an instruction, 14 on alike
    {0x016D16, 0x016D16}, // an instruction, 20 on alike
    {0x01788C, 0x01788C}, // an instruction, 5 on alike
    {0x0178A8, 0x0178A8}, // an instruction, 22 on alike
    {0x0179E4, 0x0179E4}, // an instruction, 19 on alike
    {0x017BA8, 0x017BA8}, // an instruction, 12 on alike
    {0x01DE52, 0x01DEB6}, // an instruction, 15 on alike
    {0x01E33C, 0x01E3A0}, // an instruction, 2 on alike
    {0x01E62C, 0x01E690}, // an instruction, 24 on alike
    {0x01E6F4, 0x01E758}, // an instruction, 24 on alike
    {0x01F18C, 0x01F1F0}, // an instruction, 16 on alike
    {0x01F244, 0x01F2A8}, // an instruction, 24 on alike
    {0x01F2C2, 0x01F326}, // an instruction, 24 on alike
    {0x020D78, 0x020DE0}, // an instruction, 4 on alike
    {0x020D86, 0x020DEE}, // an instruction, 4 on alike
    {0x020DA6, 0x020E0E}, // an instruction, 16 on alike
    {0x020DAE, 0x020E16}, // an instruction, 14 on alike
    {0x020DE2, 0x020E4A}, // an instruction, 13 on alike
    {0x020E18, 0x020E80}, // an instruction, 16 on alike
    {0x020ECC, 0x020F34}, // an instruction, 6 on alike
    {0x020EFC, 0x020F64}, // an instruction, 6 on alike
    {0x020F2C, 0x020F94}, // an instruction, 17 on alike
    {0x021068, 0x0210D0}, // an instruction, 6 on alike
    {0x02107C, 0x0210E4}, // an instruction, 17 on alike
    {0x02107E, 0x0210E6}, // an instruction, 16 on alike
    {0x0210AC, 0x021114}, // the same bytes, once only
    {0x0210C0, 0x021128}, // an instruction, 3 on alike
    {0x0214A6, 0x02150E}, // an instruction, 5 on alike
    {0x02525C, 0x0252C4}, // an instruction, 24 on alike
    {0x025A48, 0x025AB0}, // an instruction, 19 on alike
    {0x029DDA, 0x029E42}, // an instruction, 7 on alike
    {0x02B202, 0x02B26A}, // an instruction, 7 on alike
    {0x02B216, 0x02B27E}, // an instruction, 7 on alike
    {0x02B22A, 0x02B292}, // an instruction, 5 on alike
    {0x02B29A, 0x02B302}, // an instruction, 4 on alike
    {0x02B334, 0x02B39C}, // an instruction, 2 on alike
    {0x02B572, 0x02B5DA}, // an instruction, 7 on alike
    {0x02B596, 0x02B5FE}, // an instruction, 7 on alike
    {0x02B5BA, 0x02B622}, // an instruction, 5 on alike
    {0x02B5D4, 0x02B63C}, // an instruction, 5 on alike
    {0x02B780, 0x02B7E8}, // an instruction, 5 on alike
    {0x02B79A, 0x02B802}, // an instruction, 5 on alike
    {0x02B7D2, 0x02B83A}, // an instruction, 5 on alike
    {0x02B7EC, 0x02B854}, // an instruction, 5 on alike
    {0x02B806, 0x02B86E}, // an instruction, 5 on alike
    {0x02B820, 0x02B888}, // an instruction, 5 on alike
    {0x02B83A, 0x02B8A2}, // an instruction, 9 on alike
    {0x02B866, 0x02B8CE}, // an instruction, 7 on alike
    {0x02B88C, 0x02B8F4}, // an instruction, 14 on alike
    {0x02B900, 0x02B968}, // an instruction, 5 on alike
    {0x02B9B0, 0x02BA18}, // an instruction, 9 on alike
    {0x02B9DE, 0x02BA46}, // an instruction, 9 on alike
    {0x02BA0C, 0x02BA74}, // an instruction, 9 on alike
    {0x02BA3A, 0x02BAA2}, // an instruction, 9 on alike
    {0x02BA68, 0x02BAD0}, // an instruction, 9 on alike
    {0x02BA96, 0x02BAFE}, // an instruction, 12 on alike
    {0x02BAD0, 0x02BB38}, // an instruction, 12 on alike
    {0x02BB0A, 0x02BB72}, // an instruction, 11 on alike
    {0x02BBF0, 0x02BC58}, // an instruction, 9 on alike
    {0x02BC88, 0x02BCF0}, // an instruction, 8 on alike
    {0x02BCA8, 0x02BD10}, // an instruction, 8 on alike
    {0x02BCC8, 0x02BD30}, // an instruction, 8 on alike
    {0x02BCE8, 0x02BD50}, // an instruction, 8 on alike
    {0x02BD28, 0x02BD90}, // an instruction, 8 on alike
    {0x02C74C, 0x02C7B4}, // an instruction, 7 on alike
    {0x02CF2E, 0x02CF96}, // an instruction, 4 on alike
    {0x02D0AE, 0x02D116}, // an instruction, 22 on alike
    {0x02D0F4, 0x02D15C}, // a place the code names so (1/1)
    {0x02D29C, 0x02D304}, // an instruction, 8 on alike
    {0x02D2B4, 0x02D31C}, // an instruction, 7 on alike
    {0x02D7CC, 0x02D834}, // an instruction, 3 on alike
    {0x02D8C8, 0x02D930}, // an instruction, 15 on alike
    {0x02DA46, 0x02DAAE}, // an instruction, 7 on alike
    {0x02DA5C, 0x02DAC4}, // an instruction, 13 on alike
    {0x02DA8A, 0x02DAF2}, // the same bytes, once only
    {0x02DAA0, 0x02DB08}, // the same bytes, once only
    {0x02DAC6, 0x02DB2E}, // an instruction, 7 on alike
    {0x02DADC, 0x02DB44}, // an instruction, 11 on alike
    {0x02DB02, 0x02DB6A}, // an instruction, 9 on alike
    {0x080000, 0x080000}, // a place the code names so (4/4)
    {0x084560, 0x084560}, // a place the code names so (10/10)
    {0x08DC3C, 0x08DC3C}, // a place the code names so (7/7)
    {0x0A0000, 0x0A0000}, // a place the code names so (8/8)
    {0x0A0B00, 0x0A0B00}, // a place the code names so (2/2)
    {0x0A0BE0, 0x0A0BE0}, // a place the code names so (3/3)
    {0x0A0C20, 0x0A0C20}, // a place the code names so (3/3)
    {0x0A1AC0, 0x0A1AC0}, // the second set of gem colours: 0xFC0 after the first, the same bytes by hand
    {0x0AB7E0, 0x0AB7E0}, // a place the code names so (1/1)
    {0x0AB880, 0x0AB880}, // a place the code names so (1/1)
    {0x0AB8A0, 0x0AB8A0}, // a place the code names so (1/1)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

} // namespace spf2::family
