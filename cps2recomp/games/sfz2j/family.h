// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter Zero 2 (Japan 960430) as one of the games made from Street Fighter Alpha 2's program, whose sources it builds
// (games/sfa2/src; places.h there): where the places those sources name are in this game.
#pragma once

#include <array>
#include <cstdint>

#include "game.h"

namespace sfa2::family {

struct Place {
    uint32_t sfa2, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x001096, 0x00109A}, // an instruction, 6 on alike
    {0x001162, 0x001166}, // One frame less: the interrupt's bases (src/early_picture.cpp) by hand
    {0x0013CE, 0x0013D2}, // an instruction, 24 on alike
    {0x0014CC, 0x0014D0}, // an instruction, 24 on alike
    {0x004B6C, 0x004B7C}, // an instruction, 15 on alike
    {0x005594, 0x0055C2}, // the round's steps' table: the same code after it (0055CA on) by hand
    {0x00559C, 0x0055CA}, // the same code but the step's number, by the table above by hand
    {0x005632, 0x005660}, // an instruction, 3 on alike
    {0x005820, 0x005848}, // the same bytes, once only
    {0x0058DE, 0x005906}, // the same bytes, once only
    {0x005A52, 0x005A7A}, // an instruction, 6 on alike
    {0x0065C4, 0x0065F0}, // the same bytes, once only
    {0x0066B0, 0x0066E0}, // an instruction, 4 on alike
    {0x00735C, 0x0073E8}, // the same bytes, once only
    {0x007504, 0x007590}, // an instruction, 3 on alike
    {0x007684, 0x007710}, // an instruction, 8 on alike
    {0x007914, 0x0079A0}, // the same bytes, once only
    {0x00797C, 0x007A08}, // the stage's number doubled and kept, the same code by hand
    {0x007AFA, 0x007B90}, // an instruction, 1 on alike
    {0x00B444, 0x00B514}, // an instruction, 24 on alike
    {0x00B50C, 0x00B5DC}, // an instruction, 24 on alike
    {0x00ECCE, 0x00DDF0}, // an instruction, 24 on alike
    {0x00F89A, 0x00EBA4}, // an instruction, 9 on alike
    {0x00FDA0, 0x00F0A6}, // an instruction, 24 on alike
    {0x010352, 0x00F6CE}, // an instruction, 8 on alike
    {0x010370, 0x00F6EC}, // an instruction, 15 on alike
    {0x0103AA, 0x00F726}, // an instruction, 24 on alike
    {0x01054C, 0x00F8C8}, // a place the code names so (1/1)
    {0x010564, 0x00F8DE}, // an instruction, 24 on alike
    {0x010588, 0x00F902}, // an instruction, 24 on alike
    {0x010682, 0x00F9FC}, // a place the code names so (2/2)
    {0x0106F6, 0x00FA70}, // an instruction, 5 on alike
    {0x010708, 0x00FA82}, // an instruction, 24 on alike
    {0x0107B0, 0x00FB2A}, // an instruction, 7 on alike
    {0x0107F0, 0x00FB6A}, // a place the code names so (2/2)
    {0x010834, 0x00FBAE}, // a place the code names so (2/2)
    {0x010870, 0x00FBEA}, // the same entry of a jump table, 13 on alike
    {0x0108A4, 0x00FC1E}, // the same entry of a jump table, 5 on alike
    {0x0108C6, 0x00FC40}, // the same entry of a jump table, 6 on alike
    {0x0108E2, 0x00FC5C}, // an instruction, 24 on alike
    {0x010A02, 0x00FD7C}, // an instruction, 22 on alike
    {0x010A0E, 0x00FD88}, // an instruction, 19 on alike
    {0x010AAE, 0x00FE28}, // an instruction, 24 on alike
    {0x010AEE, 0x00FE68}, // an instruction, 24 on alike
    {0x010C58, 0x00FFD2}, // a place the code names so (2/2)
    {0x010C76, 0x00FFF0}, // an instruction, 8 on alike
    {0x010CB6, 0x010030}, // an instruction, 5 on alike
    {0x010D26, 0x0100A0}, // an instruction, 24 on alike
    {0x010D94, 0x01010E}, // an instruction, 7 on alike
    {0x010DF0, 0x01016A}, // an instruction, 7 on alike
    {0x010FD8, 0x010346}, // an instruction, 24 on alike
    {0x011092, 0x010400}, // an instruction, 24 on alike
    {0x0112CE, 0x01063C}, // an instruction, 21 on alike
    {0x011324, 0x010692}, // an instruction, 13 on alike
    {0x0113AA, 0x010718}, // an instruction, 24 on alike
    {0x011438, 0x0107A6}, // a place the code names so (1/1)
    {0x011456, 0x0107C4}, // a place the code names so (1/1)
    {0x011494, 0x010802}, // a place the code names so (1/1)
    {0x011594, 0x010902}, // a place the code names so (1/1)
    {0x0127A4, 0x011B0E}, // an instruction, 24 on alike
    {0x01462C, 0x0139F4}, // an instruction, 17 on alike
    {0x01467A, 0x013A42}, // an instruction, 17 on alike
    {0x01472E, 0x013AF6}, // an instruction, 17 on alike
    {0x014874, 0x013C3C}, // an instruction, 9 on alike
    {0x0148C8, 0x013C90}, // an instruction, 17 on alike
    {0x014916, 0x013CDE}, // an instruction, 17 on alike
    {0x0149F4, 0x013DBC}, // an instruction, 9 on alike
    {0x0157A4, 0x014B66}, // an instruction, 11 on alike
    {0x018B80, 0x017F42}, // an instruction, 15 on alike
    {0x018B92, 0x017F54}, // an instruction, 10 on alike
    {0x018BB2, 0x017F74}, // an instruction, 2 on alike
    {0x01906A, 0x01842C}, // an instruction, 21 on alike
    {0x019216, 0x0185D8}, // an instruction, 4 on alike
    {0x01963A, 0x0189FC}, // the same entry of a jump table, 7 on alike
    {0x01975A, 0x018B1C}, // an instruction, 9 on alike
    {0x0197CC, 0x018B8E}, // an instruction, 1 on alike
    {0x01A7F6, 0x019CBE}, // an instruction, 11 on alike
    {0x01B662, 0x01AB2A}, // an instruction, 15 on alike
    {0x01B6DA, 0x01ABA2}, // an instruction, 8 on alike
    {0x01BFE0, 0x01B4A8}, // an instruction, 3 on alike
    {0x01C1D0, 0x01B698}, // an instruction, 3 on alike
    {0x01C9FE, 0x01BEC6}, // an instruction, 19 on alike
    {0x01CA34, 0x01BEFC}, // an instruction, 17 on alike
    {0x01CA9C, 0x01BF64}, // an instruction, 4 on alike
    {0x01CAB8, 0x01BF80}, // an instruction, 23 on alike
    {0x01CB40, 0x01C008}, // an instruction, 24 on alike
    {0x01DFCC, 0x01D49A}, // an instruction, 12 on alike
    {0x01E308, 0x01D7D6}, // an instruction, 12 on alike
    {0x01E582, 0x01DA54}, // an instruction, 12 on alike
    {0x01E640, 0x01DB12}, // an instruction, 12 on alike
    {0x01E6AE, 0x01DB80}, // an instruction, 12 on alike
    {0x01F738, 0x01EC0A}, // an instruction, 7 on alike
    {0x01F89E, 0x01ED70}, // the same bytes, once only
    {0x01F93C, 0x01EE0E}, // an instruction, 6 on alike
    {0x01F9A6, 0x01EE78}, // an instruction, 15 on alike
    {0x01FE5E, 0x01F330}, // an instruction, 19 on alike
    {0x01FF0A, 0x01F3DC}, // an instruction, 3 on alike
    {0x01FFF2, 0x01F4C4}, // an instruction, 3 on alike
    {0x02109A, 0x02056C}, // an instruction, 24 on alike
    {0x021112, 0x0205E4}, // an instruction, 3 on alike
    {0x0211C8, 0x02069A}, // an instruction, 3 on alike
    {0x0212A8, 0x02077A}, // a place the code names so (2/2)
    {0x021300, 0x0207D2}, // a place the code names so (2/2)
    {0x02140A, 0x0208D6}, // an instruction, 11 on alike
    {0x021430, 0x0208FC}, // an instruction, 2 on alike
    {0x02145E, 0x02092A}, // an instruction, 1 on alike
    {0x02149A, 0x020966}, // an instruction, 6 on alike
    {0x0214C0, 0x02098C}, // an instruction, 4 on alike
    {0x0214E0, 0x0209AC}, // an instruction, 22 on alike
    {0x021614, 0x020AE0}, // an instruction, 4 on alike
    {0x021620, 0x020AEC}, // the same entry of a jump table, 12 on alike
    {0x02171E, 0x020BEA}, // a place the code names so (2/2)
    {0x021732, 0x020BFE}, // an instruction, 4 on alike
    {0x021742, 0x020C0E}, // a place the code names so (2/2)
    {0x021880, 0x020D4C}, // an instruction, 4 on alike
    {0x021890, 0x020D5C}, // a place the code names so (2/2)
    {0x021990, 0x020E5C}, // an instruction, 4 on alike
    {0x0219A0, 0x020E6C}, // a place the code names so (2/2)
    {0x0219D4, 0x020EA0}, // an instruction, 24 on alike
    {0x021A64, 0x020F30}, // an instruction, 3 on alike
    {0x021A70, 0x020F3C}, // a place the code names so (2/2)
    {0x021C84, 0x021150}, // an instruction, 14 on alike
    {0x021D22, 0x0211EE}, // an instruction, 4 on alike
    {0x021D32, 0x0211FE}, // a place the code names so (2/2)
    {0x021E04, 0x0212D0}, // an instruction, 23 on alike
    {0x021E3C, 0x021308}, // an instruction, 6 on alike
    {0x021E48, 0x021314}, // an instruction, 3 on alike
    {0x021E54, 0x021320}, // an instruction, 4 on alike
    {0x021E64, 0x021330}, // a place the code names so (2/2)
    {0x022000, 0x0214CC}, // an instruction, 10 on alike
    {0x02200E, 0x0214DA}, // an instruction, 6 on alike
    {0x02201A, 0x0214E6}, // an instruction, 3 on alike
    {0x022026, 0x0214F2}, // an instruction, 3 on alike
    {0x022032, 0x0214FE}, // a place the code names so (2/2)
    {0x022094, 0x02155C}, // an instruction, 5 on alike
    {0x0220A4, 0x02156C}, // an instruction, 6 on alike
    {0x0220B8, 0x021580}, // an instruction, 5 on alike
    {0x0220D4, 0x02159C}, // the same entry of a jump table, 14 on alike
    {0x022116, 0x0215DE}, // the same entry of a jump table, 4 on alike
    {0x02212A, 0x0215F2}, // a place the code names so (2/2)
    {0x022130, 0x0215F8}, // an instruction, 3 on alike
    {0x02213C, 0x021604}, // a place the code names so (2/2)
    {0x022140, 0x021608}, // the same entry of a jump table, 24 on alike
    {0x022258, 0x021720}, // an instruction, 21 on alike
    {0x022544, 0x021A0C}, // the same entry of a jump table, 16 on alike
    {0x0225E6, 0x021AAE}, // an instruction, 3 on alike
    {0x0225F2, 0x021ABA}, // a place the code names so (2/2)
    {0x0225FE, 0x021AC6}, // the same entry of a jump table, 3 on alike
    {0x02260A, 0x021AD2}, // a place the code names so (2/2)
    {0x0226C0, 0x021B88}, // an instruction, 2 on alike
    {0x0226C8, 0x021B90}, // an instruction, 8 on alike
    {0x0226E6, 0x021BAE}, // the same entry of a jump table, 3 on alike
    {0x0226F2, 0x021BBA}, // a place the code names so (2/2)
    {0x0227B8, 0x021C80}, // the same entry of a jump table, 3 on alike
    {0x0227C4, 0x021C8C}, // a place the code names so (2/2)
    {0x022A24, 0x021EEC}, // an instruction, 3 on alike
    {0x022A34, 0x021EFC}, // an instruction, 4 on alike
    {0x022AEA, 0x021FB2}, // an instruction, 2 on alike
    {0x022B52, 0x02200A}, // the same entry of a jump table, 3 on alike
    {0x022B5E, 0x022016}, // a place the code names so (2/2)
    {0x022D20, 0x0221D8}, // an instruction, 20 on alike
    {0x022DAC, 0x022264}, // the same entry of a jump table, 8 on alike
    {0x022DB2, 0x02226A}, // an instruction, 6 on alike
    {0x022DBE, 0x022276}, // an instruction, 3 on alike
    {0x022DD4, 0x02228C}, // the same entry of a jump table, 19 on alike
    {0x022F1E, 0x0223D6}, // the same entry of a jump table, 5 on alike
    {0x022F24, 0x0223DC}, // an instruction, 3 on alike
    {0x023136, 0x0225E2}, // an instruction, 12 on alike
    {0x02313E, 0x0225EA}, // an instruction, 9 on alike
    {0x02316A, 0x022616}, // an instruction, 12 on alike
    {0x02319C, 0x022648}, // an instruction, 15 on alike
    {0x0231A4, 0x022650}, // an instruction, 12 on alike
    {0x0231D4, 0x022680}, // an instruction, 2 on alike
    {0x02322A, 0x0226D6}, // an instruction, 7 on alike
    {0x023242, 0x0226EE}, // an instruction, 7 on alike
    {0x023294, 0x022740}, // an instruction, 7 on alike
    {0x0232AA, 0x022756}, // an instruction, 4 on alike
    {0x0232BC, 0x022768}, // an instruction, 13 on alike
    {0x0232F6, 0x0227A2}, // an instruction, 10 on alike
    {0x02331A, 0x0227C6}, // an instruction, 11 on alike
    {0x0233A8, 0x022854}, // an instruction, 3 on alike
    {0x0233B2, 0x02285E}, // an instruction, 5 on alike
    {0x0233C6, 0x022872}, // an instruction, 12 on alike
    {0x0233FA, 0x0228A6}, // an instruction, 2 on alike
    {0x023402, 0x0228AE}, // an instruction, 4 on alike
    {0x023414, 0x0228C0}, // an instruction, 4 on alike
    {0x02342A, 0x0228D6}, // an instruction, 4 on alike
    {0x02343C, 0x0228E8}, // an instruction, 4 on alike
    {0x023452, 0x0228FE}, // a place the code names so (2/2)
    {0x0235F6, 0x022A86}, // an instruction, 18 on alike
    {0x023638, 0x022AC8}, // an instruction, 24 on alike
    {0x0236F0, 0x022B80}, // an instruction, 24 on alike
    {0x0237BE, 0x022C4E}, // an instruction, 19 on alike
    {0x023930, 0x022DC0}, // an instruction, 18 on alike
    {0x02399A, 0x022E2A}, // an instruction, 24 on alike
    {0x0239E6, 0x022E76}, // an instruction, 12 on alike
    {0x023A1A, 0x022EAA}, // an instruction, 5 on alike
    {0x023A2E, 0x022EBE}, // an instruction, 11 on alike
    {0x023A6E, 0x022EFE}, // an instruction, 12 on alike
    {0x023A9A, 0x022F2A}, // an instruction, 12 on alike
    {0x023AC6, 0x022F56}, // an instruction, 10 on alike
    {0x023B00, 0x022F90}, // an instruction, 12 on alike
    {0x023B2E, 0x022FBE}, // an instruction, 15 on alike
    {0x023B6A, 0x022FFA}, // an instruction, 3 on alike
    {0x023B74, 0x023004}, // an instruction, 14 on alike
    {0x023BEC, 0x02307C}, // an instruction, 24 on alike
    {0x023C4E, 0x0230DE}, // an instruction, 24 on alike
    {0x023CD4, 0x023164}, // an instruction, 24 on alike
    {0x023D3C, 0x0231CC}, // an instruction, 9 on alike
    {0x023D5E, 0x0231EE}, // an instruction, 3 on alike
    {0x023D6A, 0x0231FA}, // an instruction, 15 on alike
    {0x023E70, 0x023300}, // an instruction, 6 on alike
    {0x023E82, 0x023312}, // an instruction, 12 on alike
    {0x023EB0, 0x023340}, // an instruction, 11 on alike
    {0x024004, 0x023494}, // an instruction, 12 on alike
    {0x02402C, 0x0234BC}, // a place the code names so (1/1)
    {0x024068, 0x0234F8}, // a place the code names so (1/1)
    {0x02515A, 0x0245EA}, // an instruction, 2 on alike
    {0x025162, 0x0245F2}, // an instruction, 2 on alike
    {0x0260E8, 0x025558}, // an instruction, 7 on alike
    {0x026518, 0x025974}, // an instruction, 10 on alike
    {0x026C96, 0x0260F2}, // an instruction, 16 on alike
    {0x026DB0, 0x02620C}, // an instruction, 24 on alike
    {0x026EBC, 0x026304}, // an instruction, 24 on alike
    {0x027038, 0x026480}, // an instruction, 14 on alike
    {0x027204, 0x02664C}, // an instruction, 3 on alike
    {0x02720E, 0x026656}, // an instruction, 11 on alike
    {0x0272EC, 0x026734}, // an instruction, 14 on alike
    {0x027320, 0x026768}, // an instruction, 5 on alike
    {0x027482, 0x0268CA}, // an instruction, 10 on alike
    {0x0277CA, 0x026C12}, // an instruction, 12 on alike
    {0x027E32, 0x02727A}, // an instruction, 5 on alike
    {0x027E94, 0x0272DC}, // an instruction, 3 on alike
    {0x027FE2, 0x02742A}, // an instruction, 14 on alike
    {0x028034, 0x02747C}, // an instruction, 20 on alike
    {0x028086, 0x0274CE}, // an instruction, 11 on alike
    {0x0280BA, 0x027502}, // an instruction, 8 on alike
    {0x0280D4, 0x02751C}, // an instruction, 8 on alike
    {0x028BCE, 0x028016}, // a place the code names so (4/4)
    {0x028E84, 0x0282CC}, // an instruction, 9 on alike
    {0x0295EC, 0x028A34}, // an instruction, 3 on alike
    {0x029A58, 0x028EA0}, // an instruction, 14 on alike
    {0x029A90, 0x028ED8}, // an instruction, 23 on alike
    {0x029AEA, 0x028F32}, // an instruction, 24 on alike
    {0x029B50, 0x028F98}, // an instruction, 16 on alike
    {0x029B9A, 0x028FE2}, // an instruction, 15 on alike
    {0x029BD8, 0x029020}, // an instruction, 3 on alike
    {0x029CEA, 0x029132}, // an instruction, 24 on alike
    {0x029E38, 0x029280}, // an instruction, 3 on alike
    {0x029FD2, 0x02941A}, // a place the code names so (1/1)
    {0x02A012, 0x02945A}, // a place the code names so (1/1)
    {0x02A052, 0x02949A}, // a place the code names so (1/1)
    {0x0322D6, 0x031702}, // an instruction, 13 on alike
    {0x0342E8, 0x033714}, // an instruction, 14 on alike
    {0x03CB92, 0x03BFC2}, // an instruction, 24 on alike
    {0x04431E, 0x04374E}, // an instruction, 8 on alike
    {0x04433C, 0x04376C}, // an instruction, 8 on alike
    {0x04FEE8, 0x04DA72}, // an instruction, 2 on alike
    {0x05CD62, 0x059F38}, // an instruction, 24 on alike
    {0x05DA40, 0x05AC16}, // an instruction, 24 on alike
    {0x05DEBE, 0x05B094}, // an instruction, 21 on alike
    {0x05DF28, 0x05B0FE}, // an instruction, 21 on alike
    {0x05DF92, 0x05B168}, // an instruction, 24 on alike
    {0x0628D8, 0x05F932}, // an instruction, 24 on alike
    {0x08318E, 0x0801A8}, // a place the code names so (1/1)
    {0x09764C, 0x0B23B2}, // an instruction, 7 on alike
    {0x097AEC, 0x0B27DA}, // a place the code names so (1/1)
    {0x097B4C, 0x0B282E}, // a place the code names so (1/1)
    {0x097BAC, 0x0B2882}, // a place the code names so (1/1)
    {0x097C0C, 0x0B28D6}, // a place the code names so (1/1)
    {0x097C6C, 0x0B292A}, // a place the code names so (1/1)
    {0x097CCC, 0x0B297E}, // a place the code names so (1/1)
    {0x097D2C, 0x0B29D2}, // a place the code names so (1/1)
    {0x09808C, 0x0B2CC6}, // a place the code names so (1/1)
    {0x098090, 0x0B2CCA}, // a place the code names so (1/1)
    {0x09814C, 0x0B2D6E}, // a place the code names so (1/1)
    {0x0984AC, 0x0B3062}, // a place the code names so (1/1)
    {0x09862C, 0x0B31B2}, // a place the code names so (1/1)
    {0x09868C, 0x0B3206}, // a place the code names so (2/2)
    {0x09874C, 0x0B32AE}, // a place the code names so (2/2)
    {0x0987AC, 0x0B3302}, // a place the code names so (1/1)
    {0x09886C, 0x0B33AA}, // a place the code names so (2/2)
    {0x09892C, 0x0B3452}, // a place the code names so (2/2)
    {0x09928C, 0x0B3C86}, // a place the code names so (1/1)
    {0x0992EC, 0x0B3CDA}, // a place the code names so (1/1)
    {0x09934C, 0x0B3D2E}, // a place the code names so (1/1)
    {0x0993AC, 0x0B3D82}, // a place the code names so (1/1)
    {0x09940C, 0x0B3DD6}, // a place the code names so (1/1)
    {0x09AE84, 0x0B54FC}, // a place the code names so (1/1)
    {0x09AF44, 0x0B55A4}, // a place the code names so (1/1)
    {0x09AFC4, 0x0B5624}, // a place the code names so (1/1)
    {0x09B044, 0x0B56A4}, // a place the code names so (2/2)
    {0x09BDC4, 0x0B62A4}, // a place the code names so (1/1)
    {0x09BE44, 0x0B6324}, // a place the code names so (1/1)
    {0x09BFC4, 0x0B64A4}, // a place the code names so (1/1)
    {0x09C044, 0x0B6524}, // a place the code names so (4/4)
    {0x09C444, 0x0B6924}, // a place the code names so (8/8)
    {0x09C844, 0x0B6D24}, // a place the code names so (2/2)
    {0x09CB44, 0x0B6FC4}, // a place the code names so (2/2)
    {0x09CE44, 0x0B7264}, // a place the code names so (2/2)
    {0x09D144, 0x0B7504}, // a place the code names so (2/2)
    {0x09E1C4, 0x0B8584}, // a place the code names so (3/3)
    {0x09E1DC, 0x0B859A}, // a place the code names so (3/3)
    {0x26D0E0, 0x26E2C0}, // a place the code names so (5/5)
    {0x272AE0, 0x272E60}, // a place the code names so (3/3)
    {0xFF0C68, 0xFF0C68}, // a variable the code names so (6/7)
    {0xFF21D6, 0xFF21D6}, // a variable the code names so (6/6)
    {0xFF21DC, 0xFF21DC}, // a variable the code names so (6/6)
    {0xFF21E0, 0xFF21E0}, // a variable the code names so (6/6)
    {0xFF27F8, 0xFF27FC}, // a variable the code names so (14/14)
    {0xFF27FA, 0xFF27FE}, // a variable the code names so (18/18)
    {0xFF27FC, 0xFF2800}, // a variable the code names so (14/14)
    {0xFF27FE, 0xFF2802}, // a variable the code names so (18/18)
    {0xFF2800, 0xFF2804}, // a variable the code names so (8/8)
    {0xFF2802, 0xFF2806}, // a variable the code names so (9/9)
    {0xFF2804, 0xFF2808}, // a variable the code names so (8/8)
    {0xFF2806, 0xFF280A}, // a variable the code names so (4/4)
    {0xFF280E, 0xFF2812}, // a variable the code names so (4/4)
    {0xFF2816, 0xFF281A}, // a variable the code names so (4/4)
    {0xFF281E, 0xFF2822}, // a variable the code names so (5/5)
    {0xFF2822, 0xFF2826}, // a variable the code names so (6/6)
    {0xFF2826, 0xFF282A}, // a variable the code names so (2/2)
    {0xFF2828, 0xFF282C}, // a variable the code names so (11/11)
    {0xFF2829, 0xFF282D}, // a variable the code names so (4/4)
    {0xFF2B44, 0xFF2B48}, // a variable the code names so (6/6)
    {0xFF8004, 0xFF8004}, // a variable the code names so (55/55)
    {0xFF8008, 0xFF8008}, // a variable the code names so (122/122)
    {0xFF800C, 0xFF800C}, // a variable the code names so (103/103)
    {0xFF8010, 0xFF8010}, // a variable the code names so (65/65)
    {0xFF8018, 0xFF8018}, // One frame less: the bases the game sets, by hand
    {0xFF8022, 0xFF8022}, // One frame less: the cameras, by hand
    {0xFF8026, 0xFF8026}, // a variable the code names so (39/39)
    {0xFF8030, 0xFF8030}, // a variable the code names so (2/2)
    {0xFF8032, 0xFF8032}, // a variable the code names so (39/39)
    {0xFF8040, 0xFF8040}, // One frame less: the bases kept, by hand
    {0xFF804A, 0xFF804A}, // One frame less: the scroll values kept, by hand
    {0xFF8058, 0xFF8058}, // a variable the code names so (13/13)
    {0xFF805A, 0xFF805A}, // a variable the code names so (4/4)
    {0xFF805C, 0xFF805C}, // a variable the code names so (6/6)
    {0xFF805E, 0xFF805E}, // a variable the code names so (3/3)
    {0xFF8060, 0xFF8060}, // a variable the code names so (12/12)
    {0xFF8064, 0xFF8064}, // a variable the code names so (7/7)
    {0xFF8068, 0xFF8068}, // a variable the code names so (3/3)
    {0xFF806A, 0xFF806A}, // a variable the code names so (3/3)
    {0xFF8071, 0xFF8071}, // a variable the code names so (3/3)
    {0xFF8072, 0xFF8072}, // the coin words the board's start sets (src/sfa2.h) by hand
    {0xFF8076, 0xFF8076}, // a variable the code names so (6/6)
    {0xFF807A, 0xFF807A}, // the coin words the board's start sets (src/sfa2.h) by hand
    {0xFF8080, 0xFF8080}, // a variable the code names so (10/10)
    {0xFF8085, 0xFF8085}, // a variable the code names so (4/4)
    {0xFF8087, 0xFF8087}, // a variable the code names so (6/6)
    {0xFF8088, 0xFF8088}, // a variable the code names so (3/3)
    {0xFF808A, 0xFF808A}, // a variable the code names so (19/19)
    {0xFF808F, 0xFF808F}, // a variable the code names so (25/25)
    {0xFF8090, 0xFF8090}, // a variable the code names so (102/102)
    {0xFF8094, 0xFF8094}, // One frame less: the object bank, by hand
    {0xFF8095, 0xFF8095}, // One frame less: the flip noted, by hand
    {0xFF8096, 0xFF8096}, // a variable the code names so (9/9)
    {0xFF8097, 0xFF8097}, // the coin mode and free play the board's start sets (src/sfa2.h) by hand
    {0xFF8098, 0xFF8098}, // a variable the code names so (17/17)
    {0xFF8099, 0xFF8099}, // a variable the code names so (9/9)
    {0xFF809C, 0xFF809C}, // the coin mode and free play the board's start sets (src/sfa2.h) by hand
    {0xFF80A0, 0xFF80A0}, // a variable the code names so (9/10)
    {0xFF80A1, 0xFF80A1}, // a variable the code names so (14/14)
    {0xFF80A2, 0xFF80A2}, // a variable the code names so (10/10)
    {0xFF80A3, 0xFF80A3}, // a variable the code names so (10/10)
    {0xFF80A4, 0xFF80A4}, // a variable the code names so (10/10)
    {0xFF80A5, 0xFF80A5}, // a variable the code names so (13/13)
    {0xFF80A8, 0xFF80A8}, // a variable the code names so (17/17)
    {0xFF80A9, 0xFF80A9}, // One frame less: the bases started again, by hand
    {0xFF80AC, 0xFF80AC}, // a variable the code names so (41/41)
    {0xFF80AE, 0xFF80AE}, // a variable the code names so (5/5)
    {0xFF80B4, 0xFF80B4}, // a variable the code names so (17/17)
    {0xFF80BB, 0xFF80BB}, // a variable the code names so (8/8)
    {0xFF80BD, 0xFF80BD}, // a variable the code names so (20/20)
    {0xFF80BE, 0xFF80BE}, // a variable the code names so (6/6)
    {0xFF80C3, 0xFF80C3}, // a variable between two that moved alike
    {0xFF80D1, 0xFF80D1}, // a variable the code names so (7/7)
    {0xFF8100, 0xFF8100}, // a variable the code names so (49/49)
    {0xFF8107, 0xFF8107}, // a variable the code names so (10/10)
    {0xFF8108, 0xFF8108}, // a variable the code names so (4/4)
    {0xFF8109, 0xFF8109}, // a variable the code names so (8/8)
    {0xFF810A, 0xFF810A}, // a variable the code names so (4/4)
    {0xFF810C, 0xFF810C}, // a variable the code names so (13/13)
    {0xFF810D, 0xFF810D}, // a variable the code names so (25/25)
    {0xFF810E, 0xFF810E}, // a variable the code names so (22/22)
    {0xFF810F, 0xFF810F}, // a variable the code names so (13/13)
    {0xFF811C, 0xFF811C}, // a variable the code names so (8/8)
    {0xFF811D, 0xFF811D}, // a variable the code names so (4/4)
    {0xFF811E, 0xFF811E}, // a variable the code names so (3/3)
    {0xFF8123, 0xFF8123}, // a variable the code names so (9/9)
    {0xFF8124, 0xFF8124}, // a variable the code names so (13/13)
    {0xFF8125, 0xFF8125}, // a variable the code names so (30/30)
    {0xFF812B, 0xFF812B}, // a variable the code names so (8/8)
    {0xFF812D, 0xFF812D}, // a variable the code names so (2/2)
    {0xFF8135, 0xFF8135}, // a variable the code names so (5/5)
    {0xFF8136, 0xFF8136}, // a variable the code names so (1/1)
    {0xFF8138, 0xFF8138}, // a variable the code names so (48/48)
    {0xFF814B, 0xFF814B}, // a variable the code names so (4/4)
    {0xFF815A, 0xFF815A}, // a variable the code names so (4/4)
    {0xFF815C, 0xFF815C}, // a variable the code names so (3/3)
    {0xFF8200, 0xFF8200}, // a variable the code names so (6/6)
    {0xFF8280, 0xFF8280}, // a variable the code names so (5/5)
    {0xFF8290, 0xFF8290}, // a variable the code names so (24/24)
    {0xFF8294, 0xFF8294}, // a variable the code names so (31/31)
    {0xFF82A0, 0xFF82A0}, // a variable the code names so (27/27)
    {0xFF82A8, 0xFF82A8}, // a variable between two that moved alike
    {0xFF8300, 0xFF8300}, // a variable the code names so (4/4)
    {0xFF8400, 0xFF8400}, // a variable the code names so (124/124)
    {0xFF8450, 0xFF8450}, // a variable the code names so (4/4)
    {0xFF8495, 0xFF8495}, // a variable the code names so (5/5)
    {0xFF853D, 0xFF853D}, // a variable the code names so (30/30)
    {0xFF865E, 0xFF865E}, // a variable the code names so (1/1)
    {0xFF8800, 0xFF8800}, // a variable the code names so (125/125)
    {0xFF8850, 0xFF8850}, // a variable the code names so (4/4)
    {0xFF893D, 0xFF893D}, // a variable the code names so (30/30)
    {0xFF8A5E, 0xFF8A5E}, // a variable the code names so (1/1)
    {0xFF8C00, 0xFF8C00}, // a variable the code names so (92/92)
    {0xFF8C95, 0xFF8C95}, // a variable the code names so (2/2)
    {0xFF8D3D, 0xFF8D3D}, // a variable the code names so (31/31)
    {0xFF8E5E, 0xFF8E5E}, // a variable the code names so (1/1)
    {0xFF9000, 0xFF9000}, // a variable the code names so (75/75)
    {0xFF913D, 0xFF913D}, // a variable the code names so (26/26)
    {0xFF925E, 0xFF925E}, // a variable the code names so (1/1)
    {0xFF9400, 0xFF9400}, // a variable the code names so (6/6)
    {0xFF9C00, 0xFF9C00}, // a variable the code names so (3/3)
    {0xFFA100, 0xFFA100}, // a variable the code names so (3/3)
    {0xFFB500, 0xFFB500}, // a variable the code names so (2/2)
    {0xFFB700, 0xFFB700}, // a variable the code names so (2/2)
    {0xFFBF00, 0xFFBF00}, // a variable the code names so (4/4)
    {0xFFCF60, 0xFFCF60}, // a variable the code names so (3/3)
    {0xFFDF60, 0xFFDF60}, // a variable the code names so (4/4)
    {0xFFDF64, 0xFFDF64}, // a variable the code names so (1/1)
    {0xFFDF65, 0xFFDF65}, // a variable the code names so (3/3)
    {0xFFDF68, 0xFFDF68}, // a variable the code names so (4/4)
    {0xFFDF69, 0xFFDF69}, // a variable the code names so (2/2)
    {0xFFE0F0, 0xFFE0F0}, // a variable the code names so (3/3)
    {0xFFE0F2, 0xFFE0F2}, // a variable the code names so (3/3)
    {0xFFE0F4, 0xFFE0F4}, // a variable the code names so (6/6)
    {0xFFE0F6, 0xFFE0F6}, // a variable the code names so (5/5)
    {0xFFE0F8, 0xFFE0F8}, // a variable the code names so (5/5)
    {0xFFE0FA, 0xFFE0FA}, // a variable the code names so (3/3)
    {0xFFE114, 0xFFE114}, // a variable the code names so (3/3)
    {0xFFE115, 0xFFE115}, // a variable the code names so (3/3)
    {0xFFE116, 0xFFE116}, // a variable the code names so (31/31)
    {0xFFE117, 0xFFE117}, // a variable the code names so (6/6)
    {0xFFE118, 0xFFE118}, // a variable the code names so (5/5)
    {0xFFE119, 0xFFE119}, // a variable the code names so (2/2)
    {0xFFE11A, 0xFFE11A}, // a variable the code names so (6/6)
    {0xFFE202, 0xFFE202}, // a variable the code names so (5/5)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// Who a player is (a player's byte +82), by number: seen on the name plates with each number put in. 18 to 20 are
// other forms of three of them, each with its first form's stage. Alpha 2's three more (Zangief's and Dhalsim's other
// forms and Evil Ryu) are not in this game: their numbers show no fighter.
inline constexpr int kCharacters = 21;
inline constexpr const char *kCharacterNames[kCharacters] = {
    "Ryu", "Ken", "Akuma", "Charlie", "Chun-Li", "Adon", "Sodom", "Guy", "Birdie", "Rose", "M. Bison", "Sagat", "Dan", "Sakura",
    "Rolento", "Dhalsim", "Zangief", "Gen", "Chun-Li (classic)", "Gen (another form)", "Shin Akuma"};
// Whose other form each of those after the first eighteen is (src/livetag.cpp: its call as it tags out is its first
// form's)
inline constexpr uint8_t kFormOf[kCharacters - 18] = {0x04, 0x11, 0x02};

// A character a patched set of the game adds (docs/TOOLKIT.md, "Patched sets"): the set, the number, the name, and the
// character it is another form of (-1: none)
struct PatchedCharacter {
    const char *set;
    int number;
    const char *name;
    int first;
};
// (The English Restoration puts Alpha 2's three more forms in, with their own numbers there)
inline constexpr std::array<PatchedCharacter, 9> kPatchedCharacters = {{
    {"sfa2ru", 21, "EX Zangief", 16}, {"sfa2ru", 22, "EX Dhalsim", 15}, {"sfa2ru", 23, "Evil Ryu", 0},
    {"sfz2ra", 21, "EX Zangief", 16}, {"sfz2ra", 22, "EX Dhalsim", 15}, {"sfz2ra", 23, "Evil Ryu", 0},
    {"sfz2rj", 21, "EX Zangief", 16}, {"sfz2rj", 22, "EX Dhalsim", 15}, {"sfz2rj", 23, "Evil Ryu", 0}}};

// The names under the health bars are in rows, a word a character: a row's bytes (src/livetag.cpp)
inline constexpr uint32_t kPanelRow = 0x2A;

// Where a patched set that has moved the characters' colours has them (sfa2.h: kColourSets, kEffectColours)
struct PatchedColours {
    const char *set;
    uint32_t sets, effects;
};
inline constexpr std::array<PatchedColours, 3> kPatchedColours = {{
    {"sfa2ru", 0x09C8A0, 0x0998A0}, {"sfz2ra", 0x09C8A0, 0x0998A0}, {"sfz2rj", 0x09C8A0, 0x0998A0}}};

// The hidden characters the "Hidden characters" feature gives for one who chooses the first form (src/training.cpp),
// and what it says. (Gen's other form is left out: it is the style he changes to in a fight.)
struct HiddenForm {
    uint8_t first, other;
};
inline constexpr HiddenForm kHiddenForms[] = {{2, 20}, {4, 18}};
inline constexpr const char *kHiddenWords =
    "Choosing Akuma or Chun-Li gives their hidden form instead: Shin Akuma or the classic Chun-Li. For player 1, player 2 or both.";

// The characters with Super Street Fighter II's ways (Zangief's and Dhalsim's other forms): not in this game, which has
// none of Alpha 2's tests of their numbers; the English Restoration has them, and the tests. A player's record at `player`
inline bool Classic(uint32_t player) {
    const uint8_t who = cps2recomp::Ram8(player + 0x82);
    return (who == 0x15 || who == 0x16) && !cps2recomp::PatchedSet().empty();
}

// When the game's own mode of play (A5+138) is not the usual one, the guard-range test looks at both other
// records after the players' (helpers) after the things thrown (src/guard.cpp, 0234CA)
inline constexpr bool kGuardBothHelpers = true;

// A stun's length: by chance and by character (a row of the table at 09814C for each, the row from the character's
// own routine, 09AE84), src/player.cpp (022A12)
inline constexpr bool kStunByCharacter = true;

// A stunned player's every step clears the mark of a hit that knocks down (+134), src/player.cpp, Stunned: not in this game (0214FE)
inline constexpr bool kStunClearsKnockDown = false;

// How much the super combo gauge of a player knocked down by a hit goes up, after a hit taken in the air (src/player.cpp,
// ReelDown) (0227F2)
inline constexpr uint8_t kDownGauge = 3;

// A routine of this game's own that a round's end calls after the winner's count of rounds won (src/fight.cpp,
// RoundFighting): none
inline constexpr uint32_t kRoundWonToo = 0;

// A byte of a player's record that, set in player 1's, has the pushing apart look at player 2 first, once (src/collision.cpp,
// PushApart): none
inline constexpr uint32_t kPushOtherWay = 0;

// Box numbers in a frame are read as signed bytes by the hit test (ext.w: 0103EE), src/collision.cpp
inline constexpr bool kBoxNumbersUnsigned = false;

// A helper's hit (the attacker's +3E set), which builds no stun, also marks the victim as a special's knock-down does
// (+258: no quick rise), src/damage.cpp: no
inline constexpr bool kHelperHitMarks = false;

// The checks of the game's for M. Bison and for Chun-Li by number (src/player.cpp: Bison's standing animation and his
// own as a hit lands, 021756, 022140; Chun-Li's every step frozen by a hit, 021632)
inline bool Bison(uint8_t who) {
    return who == 0x0A;
}
inline bool ChunLi(uint8_t who) {
    return who == 0x04 || who == 0x12;
}

// A byte of the player's record that this game also clears as a hit lands (src/player.cpp, ReelBegins): none
inline constexpr uint32_t kReelClearsToo = 0;
// A hit of kind 0B ends there in this game (its animation, the colours put back, +250-252 cleared): no
inline constexpr bool kReelElevenEnds = false;
// How far the player's colour set goes on as auto guard takes a hit (src/player.cpp, ReelFrozen: 0225DC)
inline constexpr uint8_t kAutoGuardSets = 4;
// In the game's other modes of play, the byte of the other's record that a throw's reach takes for its box turned
// about (src/throws.cpp): none (always its facing, +0B)
inline constexpr uint32_t kThrowTurnedInModes = 0;

// The board's damage levels, as its test menu names them (src/board.cpp)
inline constexpr const char *kDamageLevels[4] = {"Low", "Medium", "Normal", "High"};
inline constexpr bool kDamageLevelsOwn = false; // (Alpha 2's own names, which the collection's other games share)
// One frame less (games/sfa2/src/early_picture.cpp, game.cfg\'s watches)
inline constexpr bool kOneFrameLess = true;

// The ROM file whose colours PalMod changes, and which set it is (src/colours.cpp)
inline constexpr const char *kColoursFile = "sz2j.07b", *kColoursFileWhose = "the Japanese set's, 960430";

} // namespace sfa2::family
