// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter Zero 2 Alpha's Japanese release (sfz2alj, 960805) as one of the games made from Street Fighter Alpha 2's
// program, whose sources it builds (games/sfa2/src; places.h there): where the places those sources name are in this game.
// Each was found two ways, from Alpha 2's program and from the Asian release's (games/sfz2al) by tools/portmap.py.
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
    {0x001096, 0x001096}, // sfz2al's 001096 by hand
    {0x001162, 0x001162}, // One frame less: the interrupt's bases (src/early_picture.cpp) by hand
    {0x0013CE, 0x0013CE}, // sfz2al's 0013CE by hand
    {0x0014CC, 0x0014CC}, // sfz2al's 0014CC by hand
    {0x004B6C, 0x004EEA}, // sfz2al's 004EF4 by hand
    {0x005594, 0x005942}, // sfz2al's 005970 by hand
    {0x00559C, 0x00594A}, // sfz2al's 005978 by hand
    {0x005632, 0x0059E0}, // sfz2al's 005A0E by hand
    {0x005820, 0x005BDC}, // as in Alpha 2, the same bytes by hand
    {0x0058DE, 0x005C9E}, // the same code (tst.w 138(a5), the players' records) by hand
    {0x005A52, 0x005E84}, // sfz2al's 005EB2 by hand
    {0x0065C4, 0x006E28}, // as in Alpha 2, the same bytes by hand
    {0x0066B0, 0x006F56}, // sfz2al's 006F7E by hand
    {0x00735C, 0x007C44}, // as in Alpha 2, the same bytes by hand
    {0x007504, 0x007E46}, // sfz2al's 007F52 by hand
    {0x007684, 0x007F22}, // sfz2al's 00802E by hand
    {0x007914, 0x0081B4}, // sfz2al's 0082C0 by hand
    {0x00797C, 0x00821E}, // sfz2al's 00832A by hand
    {0x007AFA, 0x09CB9A}, // sfz2al's 09D17E by hand
    {0x00B444, 0x00C3C2}, // sfz2al's 00C4FE by hand
    {0x00B50C, 0x00C48A}, // sfz2al's 00C5C6 by hand
    {0x00ECCE, 0x00ECB0}, // sfz2al's 00EE14 by hand
    {0x00F89A, 0x00F77A}, // sfz2al's 00F8DE by hand
    {0x00FDA0, 0x00FB8A}, // sfz2al's 00FCEE by hand
    {0x010352, 0x010274}, // sfz2al's 0103D8 by hand
    {0x010370, 0x010292}, // sfz2al's 0103F6 by hand
    {0x0103AA, 0x0102CC}, // sfz2al's 010430 by hand
    {0x01054C, 0x010470}, // sfz2al's 0105D4 by hand
    {0x010564, 0x010490}, // sfz2al's 0105F4 by hand
    {0x010588, 0x0104B4}, // sfz2al's 010618 by hand
    {0x010682, 0x0105AE}, // sfz2al's 010712 by hand
    {0x0106F6, 0x010622}, // sfz2al's 010786 by hand
    {0x010708, 0x010634}, // sfz2al's 010798 by hand
    {0x0107B0, 0x0106DC}, // sfz2al's 010840 by hand
    {0x0107F0, 0x01071C}, // sfz2al's 010880 by hand
    {0x010834, 0x010760}, // sfz2al's 0108C4 by hand
    {0x010870, 0x01079C}, // sfz2al's 010900 by hand
    {0x0108A4, 0x0107D0}, // sfz2al's 010934 by hand
    {0x0108C6, 0x0107F2}, // sfz2al's 010956 by hand
    {0x0108E2, 0x01080E}, // sfz2al's 010972 by hand
    {0x010A02, 0x010932}, // sfz2al's 010A96 by hand
    {0x010A0E, 0x01093E}, // sfz2al's 010AA2 by hand
    {0x010AAE, 0x0109E2}, // sfz2al's 010B46 by hand
    {0x010AEE, 0x010A22}, // sfz2al's 010B86 by hand
    {0x010C58, 0x010B8C}, // sfz2al's 010CF0 by hand
    {0x010C76, 0x010BAA}, // sfz2al's 010D0E by hand
    {0x010CB6, 0x010BEA}, // sfz2al's 010D4E by hand
    {0x010D26, 0x010C5A}, // sfz2al's 010DBE by hand
    {0x010D94, 0x010CC8}, // sfz2al's 010E2C by hand
    {0x010DF0, 0x010D24}, // sfz2al's 010E88 by hand
    {0x010FD8, 0x010F2C}, // sfz2al's 011090 by hand
    {0x011092, 0x010FE6}, // sfz2al's 01114A by hand
    {0x0112CE, 0x011222}, // sfz2al's 011386 by hand
    {0x011324, 0x011278}, // sfz2al's 0113DC by hand
    {0x0113AA, 0x0112FE}, // sfz2al's 011462 by hand
    {0x011438, 0x01138C}, // sfz2al's 0114F0 by hand
    {0x011456, 0x0113AA}, // sfz2al's 01150E by hand
    {0x011494, 0x0113E8}, // sfz2al's 01154C by hand
    {0x011594, 0x0114E8}, // sfz2al's 01164C by hand
    {0x0127A4, 0x01262E}, // sfz2al's 012792 by hand
    {0x01462C, 0x01447C}, // sfz2al's 01463E by hand
    {0x01467A, 0x0144CA}, // sfz2al's 01468C by hand
    {0x01472E, 0x01457E}, // sfz2al's 014740 by hand
    {0x014874, 0x0146C4}, // sfz2al's 014886 by hand
    {0x0148C8, 0x014718}, // sfz2al's 0148DA by hand
    {0x014916, 0x014766}, // sfz2al's 014928 by hand
    {0x0149F4, 0x014844}, // sfz2al's 014A06 by hand
    {0x0157A4, 0x015636}, // sfz2al's 0157F8 by hand
    {0x018B80, 0x018A12}, // sfz2al's 018BD4 by hand
    {0x018B92, 0x018A24}, // sfz2al's 018BE6 by hand
    {0x018BB2, 0x018A44}, // sfz2al's 018C06 by hand
    {0x01906A, 0x018F02}, // sfz2al's 0190C4 by hand
    {0x019216, 0x0190B4}, // sfz2al's 019276 by hand
    {0x01963A, 0x0194E4}, // sfz2al's 0196A6 by hand
    {0x01975A, 0x019604}, // sfz2al's 0197C6 by hand
    {0x0197CC, 0x0196D4}, // sfz2al's 019896 by hand
    {0x01A7F6, 0x01AEF6}, // sfz2al's 01B1FE by hand
    {0x01B662, 0x01BD62}, // sfz2al's 01C06A by hand
    {0x01B6DA, 0x01BDDA}, // sfz2al's 01C0E2 by hand
    {0x01BFE0, 0x01C6E0}, // sfz2al's 01C9E8 by hand
    {0x01C1D0, 0x01C7EA}, // sfz2al's 01CAF2 by hand
    {0x01C9FE, 0x01CF78}, // sfz2al's 01D280 by hand
    {0x01CA34, 0x01CFAE}, // sfz2al's 01D2B6 by hand
    {0x01CA9C, 0x01D016}, // sfz2al's 01D31E by hand
    {0x01CAB8, 0x01D032}, // sfz2al's 01D33A by hand
    {0x01CB40, 0x01D0BA}, // sfz2al's 01D3C2 by hand
    {0x01DFCC, 0x01E686}, // sfz2al's 01E98E by hand
    {0x01E308, 0x01E9E2}, // sfz2al's 01ECEA by hand
    {0x01E582, 0x01EC64}, // sfz2al's 01EF70 by hand
    {0x01E640, 0x01ED22}, // sfz2al's 01F02E by hand
    {0x01E6AE, 0x01ED90}, // sfz2al's 01F09C by hand
    {0x01F738, 0x01FDF6}, // sfz2al's 020102 by hand
    {0x01F89E, 0x01FF68}, // sfz2al's 020274 by hand
    {0x01F93C, 0x020006}, // sfz2al's 020312 by hand
    {0x01F9A6, 0x020070}, // sfz2al's 02037C by hand
    {0x01FE5E, 0x020548}, // sfz2al's 020854 by hand
    {0x01FF0A, 0x0205EC}, // sfz2al's 0208F8 by hand
    {0x01FFF2, 0x0206D4}, // sfz2al's 0209E0 by hand
    {0x02109A, 0x0209AE}, // sfz2al's 020CBA by hand
    {0x021112, 0x020A26}, // sfz2al's 020D32 by hand
    {0x0211C8, 0x020A9E}, // sfz2al's 020DAA by hand
    {0x0212A8, 0x020B54}, // sfz2al's 020E60 by hand
    {0x021300, 0x020BAC}, // sfz2al's 020EB8 by hand
    {0x02140A, 0x020CB6}, // sfz2al's 020FC2 by hand
    {0x021430, 0x020CD6}, // sfz2al's 020FE2 by hand
    {0x02145E, 0x020D0A}, // sfz2al's 021016 by hand
    {0x02149A, 0x020D46}, // sfz2al's 021052 by hand
    {0x0214C0, 0x020D6C}, // sfz2al's 021078 by hand
    {0x0214E0, 0x020D8C}, // sfz2al's 021098 by hand
    {0x021614, 0x020ED6}, // sfz2al's 0211E2 by hand
    {0x021620, 0x020EE2}, // sfz2al's 0211EE by hand
    {0x02171E, 0x020FEE}, // sfz2al's 0212FA by hand
    {0x021732, 0x021002}, // sfz2al's 02130E by hand
    {0x021742, 0x021012}, // sfz2al's 02131E by hand
    {0x021880, 0x021158}, // sfz2al's 021464 by hand
    {0x021890, 0x021168}, // sfz2al's 021474 by hand
    {0x021990, 0x021268}, // sfz2al's 021574 by hand
    {0x0219A0, 0x021278}, // sfz2al's 021584 by hand
    {0x0219D4, 0x0212AC}, // sfz2al's 0215B8 by hand
    {0x021A64, 0x02133C}, // sfz2al's 021648 by hand
    {0x021A70, 0x021348}, // sfz2al's 021654 by hand
    {0x021C84, 0x02155C}, // sfz2al's 021868 by hand
    {0x021D22, 0x0215FA}, // sfz2al's 021906 by hand
    {0x021D32, 0x02160A}, // sfz2al's 021916 by hand
    {0x021E04, 0x0216DC}, // sfz2al's 0219E8 by hand
    {0x021E3C, 0x021714}, // sfz2al's 021A20 by hand
    {0x021E48, 0x021720}, // sfz2al's 021A2C by hand
    {0x021E54, 0x02172C}, // sfz2al's 021A38 by hand
    {0x021E64, 0x02173C}, // sfz2al's 021A48 by hand
    {0x022000, 0x0218D8}, // sfz2al's 021BE4 by hand
    {0x02200E, 0x0218E6}, // sfz2al's 021BF2 by hand
    {0x02201A, 0x0218F2}, // sfz2al's 021BFE by hand
    {0x022026, 0x0218FE}, // sfz2al's 021C0A by hand
    {0x022032, 0x02190A}, // sfz2al's 021C16 by hand
    {0x022094, 0x02196C}, // sfz2al's 021C78 by hand
    {0x0220A4, 0x02197C}, // sfz2al's 021C88 by hand
    {0x0220B8, 0x021990}, // sfz2al's 021C9C by hand
    {0x0220D4, 0x0219AC}, // sfz2al's 021CB8 by hand
    {0x022116, 0x0219EE}, // sfz2al's 021CFA by hand
    {0x02212A, 0x021A02}, // sfz2al's 021D0E by hand
    {0x022130, 0x021A08}, // sfz2al's 021D14 by hand
    {0x02213C, 0x021A14}, // sfz2al's 021D20 by hand
    {0x022140, 0x021A18}, // sfz2al's 021D24 by hand
    {0x022258, 0x021B38}, // sfz2al's 021E48 by hand
    {0x022544, 0x021E3A}, // sfz2al's 02214A by hand
    {0x0225E6, 0x021EDC}, // sfz2al's 0221EC by hand
    {0x0225F2, 0x021EE8}, // sfz2al's 0221F8 by hand
    {0x0225FE, 0x021EF4}, // sfz2al's 022204 by hand
    {0x02260A, 0x021F00}, // sfz2al's 022210 by hand
    {0x0226C0, 0x021FB6}, // sfz2al's 0222C6 by hand
    {0x0226C8, 0x021FBE}, // sfz2al's 0222CE by hand
    {0x0226E6, 0x021FDC}, // sfz2al's 0222EC by hand
    {0x0226F2, 0x021FE8}, // sfz2al's 0222F8 by hand
    {0x0227B8, 0x0220AE}, // sfz2al's 0223BE by hand
    {0x0227C4, 0x0220BA}, // sfz2al's 0223CA by hand
    {0x022A24, 0x022310}, // sfz2al's 022620 by hand
    {0x022A34, 0x022326}, // sfz2al's 022636 by hand
    {0x022AEA, 0x0223F6}, // sfz2al's 022706 by hand
    {0x022B52, 0x02245A}, // sfz2al's 02276A by hand
    {0x022B5E, 0x022466}, // sfz2al's 022776 by hand
    {0x022D20, 0x022628}, // sfz2al's 022938 by hand
    {0x022DAC, 0x0226B4}, // sfz2al's 0229C4 by hand
    {0x022DB2, 0x0226BA}, // sfz2al's 0229CA by hand
    {0x022DBE, 0x0226C6}, // sfz2al's 0229D6 by hand
    {0x022DD4, 0x0226DC}, // sfz2al's 0229EC by hand
    {0x022F1E, 0x022826}, // sfz2al's 022B36 by hand
    {0x022F24, 0x02282C}, // sfz2al's 022B3C by hand
    {0x023136, 0x022A5E}, // sfz2al's 022D6E by hand
    {0x02313E, 0x022A66}, // sfz2al's 022D76 by hand
    {0x02316A, 0x022A92}, // sfz2al's 022DA2 by hand
    {0x02319C, 0x022AC4}, // sfz2al's 022DD4 by hand
    {0x0231A4, 0x022ACC}, // sfz2al's 022DDC by hand
    {0x0231D4, 0x022AFC}, // sfz2al's 022E0C by hand
    {0x02322A, 0x022B52}, // sfz2al's 022E62 by hand
    {0x023242, 0x022B6A}, // sfz2al's 022E7A by hand
    {0x023294, 0x022BBC}, // sfz2al's 022ECC by hand
    {0x0232AA, 0x022BD2}, // sfz2al's 022EE2 by hand
    {0x0232BC, 0x022BE4}, // sfz2al's 022EF4 by hand
    {0x0232F6, 0x022C1E}, // sfz2al's 022F2E by hand
    {0x02331A, 0x022C42}, // sfz2al's 022F52 by hand
    {0x0233A8, 0x022CD0}, // sfz2al's 022FE0 by hand
    {0x0233B2, 0x022CDA}, // sfz2al's 022FEA by hand
    {0x0233C6, 0x022CEE}, // sfz2al's 022FFE by hand
    {0x0233FA, 0x022D22}, // sfz2al's 023032 by hand
    {0x023402, 0x022D2A}, // sfz2al's 02303A by hand
    {0x023414, 0x022D3C}, // sfz2al's 02304C by hand
    {0x02342A, 0x022D52}, // sfz2al's 023062 by hand
    {0x02343C, 0x022D64}, // sfz2al's 023074 by hand
    {0x023452, 0x022D7A}, // sfz2al's 02308A by hand
    {0x0235F6, 0x022EC8}, // sfz2al's 0231D8 by hand
    {0x023638, 0x022F0A}, // sfz2al's 02321A by hand
    {0x0236F0, 0x022FC2}, // sfz2al's 0232D2 by hand
    {0x0237BE, 0x023090}, // sfz2al's 0233A0 by hand
    {0x023930, 0x023202}, // sfz2al's 023512 by hand
    {0x02399A, 0x02326C}, // sfz2al's 02357C by hand
    {0x0239E6, 0x0232B8}, // sfz2al's 0235C8 by hand
    {0x023A1A, 0x0232EC}, // sfz2al's 0235FC by hand
    {0x023A2E, 0x023300}, // sfz2al's 023610 by hand
    {0x023A6E, 0x023340}, // sfz2al's 023650 by hand
    {0x023A9A, 0x02336C}, // sfz2al's 02367C by hand
    {0x023AC6, 0x023398}, // sfz2al's 0236A8 by hand
    {0x023B00, 0x0233D2}, // sfz2al's 0236E2 by hand
    {0x023B2E, 0x023400}, // sfz2al's 023710 by hand
    {0x023B6A, 0x02343E}, // sfz2al's 02374E by hand
    {0x023B74, 0x023448}, // sfz2al's 023758 by hand
    {0x023BEC, 0x0234C0}, // sfz2al's 0237D0 by hand
    {0x023C4E, 0x023522}, // sfz2al's 023832 by hand
    {0x023CD4, 0x0235A8}, // sfz2al's 0238B8 by hand
    {0x023D3C, 0x023618}, // sfz2al's 023928 by hand
    {0x023D5E, 0x02363A}, // sfz2al's 02394A by hand
    {0x023D6A, 0x023646}, // sfz2al's 023956 by hand
    {0x023E70, 0x02375C}, // sfz2al's 023A6C by hand
    {0x023E82, 0x023776}, // sfz2al's 023A86 by hand
    {0x023EB0, 0x0237A4}, // sfz2al's 023AB4 by hand
    {0x024004, 0x0238FA}, // sfz2al's 023C0A by hand
    {0x02402C, 0x023922}, // sfz2al's 023C32 by hand
    {0x024068, 0x02395E}, // sfz2al's 023C6E by hand
    {0x02515A, 0x024A98}, // sfz2al's 024DA8 by hand
    {0x025162, 0x024AA0}, // sfz2al's 024DB0 by hand
    {0x0260E8, 0x02597A}, // sfz2al's 025C8A by hand
    {0x026518, 0x025DC4}, // sfz2al's 0260D4 by hand
    {0x026C96, 0x0264D8}, // sfz2al's 0267E8 by hand
    {0x026DB0, 0x0265F2}, // sfz2al's 026902 by hand
    {0x026EBC, 0x0266F6}, // sfz2al's 026A06 by hand
    {0x027038, 0x026872}, // sfz2al's 026B82 by hand
    {0x027204, 0x026A3E}, // sfz2al's 026D4E by hand
    {0x02720E, 0x026A48}, // sfz2al's 026D58 by hand
    {0x0272EC, 0x026B22}, // sfz2al's 026E32 by hand
    {0x027320, 0x026B50}, // sfz2al's 026E60 by hand
    {0x027482, 0x026CB2}, // sfz2al's 026FC2 by hand
    {0x0277CA, 0x026E26}, // sfz2al's 027136 by hand
    {0x027E32, 0x0274CE}, // sfz2al's 0277DE by hand
    {0x027E94, 0x027530}, // sfz2al's 027840 by hand
    {0x027FE2, 0x027642}, // sfz2al's 027952 by hand
    {0x028034, 0x027694}, // sfz2al's 0279A4 by hand
    {0x028086, 0x0276E6}, // sfz2al's 0279F6 by hand
    {0x0280BA, 0x02771A}, // sfz2al's 027A2A by hand
    {0x0280D4, 0x027734}, // sfz2al's 027A44 by hand
    {0x028BCE, 0x02822E}, // sfz2al's 02853E by hand
    {0x028E84, 0x0284E4}, // sfz2al's 0287F4 by hand
    {0x0295EC, 0x028C4C}, // sfz2al's 028F5C by hand
    {0x029A58, 0x0290B8}, // sfz2al's 0293C8 by hand
    {0x029A90, 0x0290F0}, // sfz2al's 029400 by hand
    {0x029AEA, 0x02914A}, // sfz2al's 02945A by hand
    {0x029B50, 0x0291B0}, // sfz2al's 0294C0 by hand
    {0x029B9A, 0x029200}, // sfz2al's 029510 by hand
    {0x029BD8, 0x02923E}, // sfz2al's 02954E by hand
    {0x029CEA, 0x029350}, // sfz2al's 029660 by hand
    {0x029E38, 0x02949E}, // sfz2al's 0297AE by hand
    {0x029FD2, 0x029638}, // sfz2al's 029948 by hand
    {0x02A012, 0x029678}, // sfz2al's 029988 by hand
    {0x02A052, 0x0296B8}, // sfz2al's 0299C8 by hand
    {0x0322D6, 0x0319A8}, // sfz2al's 031CB8 by hand
    {0x0342E8, 0x03395A}, // sfz2al's 033C6A by hand
    {0x03CB92, 0x03C71A}, // sfz2al's 03CA2A by hand
    {0x04431E, 0x04448A}, // sfz2al's 04479A by hand
    {0x04433C, 0x0444A8}, // sfz2al's 0447B8 by hand
    {0x04FEE8, 0x053212}, // sfz2al's 053522 by hand
    {0x05CD62, 0x06093E}, // sfz2al's 060C4E by hand
    {0x05DA40, 0x0615E4}, // sfz2al's 0618F4 by hand
    {0x05DEBE, 0x061A8A}, // sfz2al's 061D9A by hand
    {0x05DF28, 0x061AF4}, // sfz2al's 061E04 by hand
    {0x05DF92, 0x061B5E}, // sfz2al's 061E6E by hand
    {0x0628D8, 0x06685C}, // the same code, a routine of its own as there by hand
    {0x08318E, 0x0881A4}, // sfz2al's 088670 by hand
    {0x09764C, 0x09D0AA}, // sfz2al's 09D68E by hand
    {0x097AEC, 0x09D65A}, // sfz2al's 09DC3E by hand
    {0x097B4C, 0x09D6DA}, // sfz2al's 09DCBE by hand
    {0x097BAC, 0x09D75A}, // sfz2al's 09DD3E by hand
    {0x097C0C, 0x09D7DA}, // sfz2al's 09DDBE by hand
    {0x097C6C, 0x09D85A}, // sfz2al's 09DE3E by hand
    {0x097CCC, 0x09D8DA}, // sfz2al's 09DEBE by hand
    {0x097D2C, 0x09D95A}, // sfz2al's 09DF3E by hand
    {0x09808C, 0x09DDDA}, // sfz2al's 09E3BE by hand
    {0x098090, 0x09DDDE}, // sfz2al's 09E3C2 by hand
    {0x09814C, 0x022344}, // sfz2al's 022654 by hand
    {0x0984AC, 0x09DF5A}, // sfz2al's 09E53E by hand
    {0x09862C, 0x09E15A}, // sfz2al's 09E73E by hand
    {0x09868C, 0x09E1DA}, // sfz2al's 09E7BE by hand
    {0x09874C, 0x09E2DA}, // sfz2al's 09E8BE by hand
    {0x0987AC, 0x09E35A}, // sfz2al's 09E93E by hand
    {0x09886C, 0x09E45A}, // sfz2al's 09EA3E by hand
    {0x09892C, 0x09E55A}, // sfz2al's 09EB3E by hand
    {0x09928C, 0x09F1DA}, // sfz2al's 09F7BE by hand
    {0x0992EC, 0x09F25A}, // sfz2al's 09F83E by hand
    {0x09934C, 0x09F2DA}, // sfz2al's 09F8BE by hand
    {0x0993AC, 0x09F35A}, // sfz2al's 09F93E by hand
    {0x09940C, 0x09F3DA}, // sfz2al's 09F9BE by hand
    {0x09AE84, 0x0A169A}, // sfz2al's 0A1C7E by hand
    {0x09AF44, 0x0A179A}, // sfz2al's 0A1D7E by hand
    {0x09AFC4, 0x0A181A}, // sfz2al's 0A1DFE by hand
    {0x09B044, 0x0A189A}, // sfz2al's 0A1E7E by hand
    {0x09BDC4, 0x0A2A1A}, // sfz2al's 0A2FFE by hand
    {0x09BE44, 0x0A2A9A}, // sfz2al's 0A307E by hand
    {0x09BFC4, 0x0A2C1A}, // sfz2al's 0A31FE by hand
    {0x09C044, 0x0A2C9A}, // sfz2al's 0A327E by hand
    {0x09C444, 0x0A309A}, // sfz2al's 0A367E by hand
    {0x09C844, 0x0A349A}, // sfz2al's 0A3A7E by hand
    {0x09CB44, 0x0A389A}, // sfz2al's 0A3E7E by hand
    {0x09CE44, 0x0A3C9A}, // sfz2al's 0A427E by hand
    {0x09D144, 0x0A409A}, // sfz2al's 0A467E by hand
    {0x09E1C4, 0x0A511A}, // sfz2al's 0A56FE by hand
    {0x09E1DC, 0x0A513A}, // sfz2al's 0A571E by hand
    {0x26D0E0, 0x262950}, // sfz2al's 260504 by hand
    {0x272AE0, 0x26A190}, // sfz2al's 267D44 by hand
    {0xFF0C68, 0xFF0C68}, // a variable the code names so (7/7)
    {0xFF21D6, 0xFF21DA}, // a variable the code names so (6/6)
    {0xFF21DC, 0xFF21E0}, // a variable the code names so (6/6)
    {0xFF21E0, 0xFF21E4}, // a variable the code names so (6/6)
    {0xFF27F8, 0xFFEE52}, // a variable the code names so (14/14)
    {0xFF27FA, 0xFFEE54}, // a variable the code names so (18/18)
    {0xFF27FC, 0xFFEE56}, // a variable the code names so (14/14)
    {0xFF27FE, 0xFFEE58}, // a variable the code names so (18/18)
    {0xFF2800, 0xFFEE5A}, // a variable the code names so (8/8)
    {0xFF2802, 0xFFEE5C}, // a variable the code names so (9/9)
    {0xFF2804, 0xFFEE5E}, // a variable the code names so (8/8)
    {0xFF2806, 0xFFEE60}, // a variable the code names so (4/4)
    {0xFF280E, 0xFFEE68}, // a variable the code names so (4/4)
    {0xFF2816, 0xFFEE70}, // a variable the code names so (4/4)
    {0xFF281E, 0xFFEE7C}, // a variable the code names so (5/5)
    {0xFF2822, 0xFFEE80}, // a variable the code names so (6/6)
    {0xFF2826, 0xFFEE84}, // a variable the code names so (2/2)
    {0xFF2828, 0xFFEE86}, // a variable the code names so (11/11)
    {0xFF2829, 0xFFEE87}, // a variable the code names so (4/4)
    {0xFF2B44, 0xFF2AE8}, // a variable the code names so (6/6)
    {0xFF8004, 0xFF8004}, // a variable the code names so (54/54)
    {0xFF8008, 0xFF8008}, // a variable the code names so (119/119)
    {0xFF800C, 0xFF800C}, // a variable the code names so (85/85)
    {0xFF8010, 0xFF8010}, // a variable the code names so (60/60)
    {0xFF8018, 0xFF8018}, // One frame less: the bases the game sets, by hand
    {0xFF8022, 0xFF8022}, // One frame less: the cameras, by hand
    {0xFF8026, 0xFF8026}, // a variable the code names so (38/38)
    {0xFF8030, 0xFF8030}, // a variable the code names so (2/2)
    {0xFF8032, 0xFF8032}, // a variable the code names so (37/37)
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
    {0xFF808A, 0xFF808A}, // a variable the code names so (17/17)
    {0xFF808F, 0xFF808F}, // a variable the code names so (19/19)
    {0xFF8090, 0xFF8090}, // a variable the code names so (102/102)
    {0xFF8094, 0xFF8094}, // One frame less: the object bank, by hand
    {0xFF8095, 0xFF8095}, // One frame less: the flip noted, by hand
    {0xFF8096, 0xFF8096}, // a variable the code names so (9/9)
    {0xFF8097, 0xFF8097}, // the coin mode and free play the board's start sets (src/sfa2.h) by hand
    {0xFF8098, 0xFF8098}, // a variable the code names so (17/17)
    {0xFF8099, 0xFF8099}, // a variable the code names so (9/9)
    {0xFF809C, 0xFF809C}, // the coin mode and free play the board's start sets (src/sfa2.h) by hand
    {0xFF80A0, 0xFF80A0}, // a variable the code names so (10/10)
    {0xFF80A1, 0xFF80A1}, // a variable the code names so (14/14)
    {0xFF80A2, 0xFF80A2}, // a variable the code names so (10/10)
    {0xFF80A3, 0xFF80A3}, // a variable the code names so (10/10)
    {0xFF80A4, 0xFF80A4}, // a variable the code names so (10/10)
    {0xFF80A5, 0xFF80A5}, // a variable the code names so (13/13)
    {0xFF80A8, 0xFF80A8}, // a variable the code names so (17/17)
    {0xFF80A9, 0xFF80A9}, // One frame less: the bases started again, by hand
    {0xFF80AC, 0xFF80AC}, // a variable the code names so (38/38)
    {0xFF80AE, 0xFF80AE}, // a variable the code names so (5/5)
    {0xFF80B4, 0xFF80B4}, // a variable the code names so (17/17)
    {0xFF80BB, 0xFF80BB}, // a variable the code names so (8/8)
    {0xFF80BD, 0xFF80BD}, // a variable the code names so (18/18)
    {0xFF80BE, 0xFF80BE}, // a variable the code names so (6/6)
    {0xFF80C3, 0xFF80C3}, // a variable between two that moved alike
    {0xFF80D1, 0xFF80D1}, // a variable the code names so (7/7)
    {0xFF8100, 0xFF8100}, // a variable the code names so (47/47)
    {0xFF8107, 0xFF8107}, // a variable the code names so (10/10)
    {0xFF8108, 0xFF8108}, // a variable the code names so (4/4)
    {0xFF8109, 0xFF8109}, // a variable the code names so (8/8)
    {0xFF810A, 0xFF810A}, // a variable the code names so (4/4)
    {0xFF810C, 0xFF810C}, // a variable the code names so (15/15)
    {0xFF810D, 0xFF810D}, // a variable the code names so (25/25)
    {0xFF810E, 0xFF810E}, // a variable the code names so (22/22)
    {0xFF810F, 0xFF810F}, // a variable the code names so (13/13)
    {0xFF811C, 0xFF811C}, // a variable the code names so (7/7)
    {0xFF811D, 0xFF811D}, // a variable the code names so (4/4)
    {0xFF811E, 0xFF811E}, // a variable the code names so (3/3)
    {0xFF8123, 0xFF8123}, // a variable the code names so (9/9)
    {0xFF8124, 0xFF8124}, // a variable the code names so (12/12)
    {0xFF8125, 0xFF8125}, // a variable the code names so (30/30)
    {0xFF812B, 0xFF812B}, // a variable the code names so (8/8)
    {0xFF812D, 0xFF812D}, // a variable the code names so (2/2)
    {0xFF8135, 0xFF8135}, // a variable the code names so (5/5)
    {0xFF8136, 0xFF8136}, // a variable between two that moved alike
    {0xFF8138, 0xFF8138}, // a variable the code names so (37/37)
    {0xFF814B, 0xFF814B}, // a variable the code names so (3/3)
    {0xFF815A, 0xFF815A}, // a variable the code names so (4/4)
    {0xFF815C, 0xFF815C}, // a variable the code names so (3/3)
    {0xFF8200, 0xFF8200}, // a variable the code names so (6/6)
    {0xFF8280, 0xFF8280}, // a variable the code names so (5/5)
    {0xFF8290, 0xFF8290}, // a variable the code names so (24/24)
    {0xFF8294, 0xFF8294}, // a variable the code names so (31/31)
    {0xFF82A0, 0xFF82A0}, // a variable the code names so (27/27)
    {0xFF82A8, 0xFF82A8}, // a variable between two that moved alike
    {0xFF8300, 0xFF8300}, // a variable the code names so (4/4)
    {0xFF8400, 0xFF8400}, // a variable the code names so (74/76)
    {0xFF8450, 0xFF8450}, // a variable the code names so (4/4)
    {0xFF8495, 0xFF8495}, // a variable the code names so (5/5)
    {0xFF853D, 0xFF853D}, // a variable the code names so (14/14)
    {0xFF865E, 0xFF865E}, // a variable the code names so (1/1)
    {0xFF8800, 0xFF8800}, // a variable the code names so (63/64)
    {0xFF8850, 0xFF8850}, // a variable the code names so (5/5)
    {0xFF893D, 0xFF893D}, // a variable the code names so (11/12)
    {0xFF8A5E, 0xFF8A5E}, // a variable the code names so (1/1)
    {0xFF8C00, 0xFF8C00}, // the helpers' records: where Alpha 2 has them (the votes were split) by hand
    {0xFF8C95, 0xFF8C95}, // a variable the code names so (2/2)
    {0xFF8D3D, 0xFF8D3D}, // a variable the code names so (7/11)
    {0xFF8E5E, 0xFF8E5E}, // a variable the code names so (1/1)
    {0xFF9000, 0xFF9000}, // (the second) by hand
    {0xFF913D, 0xFF913D}, // a variable the code names so (6/10)
    {0xFF925E, 0xFF925E}, // a variable the code names so (1/1)
    {0xFF9400, 0xFF9400}, // a variable the code names so (5/5)
    {0xFF9C00, 0xFF9C00}, // a variable the code names so (2/2)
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
    {0xFFE116, 0xFFE116}, // a variable the code names so (30/30)
    {0xFFE117, 0xFFE117}, // a variable the code names so (6/6)
    {0xFFE118, 0xFFE118}, // a variable the code names so (5/5)
    {0xFFE119, 0xFFE119}, // a variable the code names so (2/2)
    {0xFFE11A, 0xFFE11A}, // a variable the code names so (6/6)
    {0xFFE202, 0xFFE202}, // a variable the code names so (5/5)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// Who a player is (a player's byte +82), by number: seen on the name plates and in the fights with each number put
// in (the versus movie, the byte held). Alpha 2's 24, then the EX forms of M. Bison, Sagat, Ken and Ryu (Champion
// Edition's moves) that this game adds; 21 and 22, Alpha 2's "other forms" of Zangief and Dhalsim, are their EX forms
// too. (The tables by character have 32 rows: 28 and 29 give a Chun-Li and a Sakura with other colours and attacks of
// their own that no code on the board was seen to choose; left out.)
inline constexpr int kCharacters = 28;
inline constexpr const char *kCharacterNames[kCharacters] = {
    "Ryu", "Ken", "Akuma", "Charlie", "Chun-Li", "Adon", "Sodom", "Guy", "Birdie", "Rose", "M. Bison", "Sagat", "Dan", "Sakura",
    "Rolento", "Dhalsim", "Zangief", "Gen", "Chun-Li (classic)", "Gen (another form)", "Shin Akuma", "Zangief (EX)",
    "Dhalsim (EX)", "Evil Ryu", "M. Bison (EX)", "Sagat (EX)", "Ken (EX)", "Ryu (EX)"};
// Whose other form each of those after the first eighteen is (src/livetag.cpp: its call as it tags out is its first
// form's)
inline constexpr uint8_t kFormOf[kCharacters - 18] = {0x04, 0x11, 0x02, 0x10, 0x0F, 0x00, 0x0A, 0x0B, 0x01, 0x00};

// A character a patched set of the game adds (docs/TOOLKIT.md, "Patched sets"): the set, the number, the name, and the
// character it is another form of (-1: none)
struct PatchedCharacter {
    const char *set;
    int number;
    const char *name;
    int first;
};
inline constexpr std::array<PatchedCharacter, 2> kPatchedCharacters = {{{"sfa2g", 30, "Cammy", -1}, {"sfa2ex", 30, "Cammy", -1}}};

// The names under the health bars are in rows, a word a character: a row's bytes (src/livetag.cpp)
inline constexpr uint32_t kPanelRow = 0x40;

// Where a patched set that has moved the characters' colours has them (sfa2.h: kColourSets, kEffectColours)
struct PatchedColours {
    const char *set;
    uint32_t sets, effects;
};
inline constexpr std::array<PatchedColours, 0> kPatchedColours = {};

// The hidden characters the "Hidden characters" feature gives for one who chooses the first form (src/training.cpp),
// and what it says. Ryu gives Evil Ryu (his EX form is a training session's and the modes' choice).
struct HiddenForm {
    uint8_t first, other;
};
inline constexpr HiddenForm kHiddenForms[] = {{0, 23}, {1, 26}, {2, 20}, {4, 18}, {10, 24}, {11, 25}, {15, 22}, {16, 21}};
inline constexpr const char *kHiddenWords =
    "Choosing Ryu, Ken, Akuma, Chun-Li, M. Bison, Sagat, Dhalsim or Zangief gives their hidden form instead: Evil Ryu, "
    "Shin Akuma, the classic Chun-Li, and the EX forms of the others. For player 1, player 2 or both.";

// The characters with Super Street Fighter II's ways (the EX forms, and two of the rows no code chooses): they never
// guard in the air, never rise quickly, and a throw of them ends their stun's count (src/guard.cpp, throws.cpp,
// player.cpp). This game keeps it in the player's byte +B1, set as a round begins from a table by character
// (09C9F8; 1 for 15, 16, 18-1B, 1D-1F), where Alpha 2 tests the numbers of its two. A player's record at `player`
inline bool Classic(uint32_t player) {
    return cps2recomp::Ram8(player + 0xB1) != 0;
}

// When the game's own mode of play (A5+138) is not the usual one (this game has one other: the table at 022D7A has
// two rows), the guard-range test looks at one record after the players' only (022DEC), not at both as Alpha 2
inline constexpr bool kGuardBothHelpers = false;

// A stun's length: by chance only, from one row in the code (022326; the character's own routine is called first, and
// its row not used), not by character as in Alpha 2 (src/player.cpp)
inline constexpr bool kStunByCharacter = false;

// A stunned player's every step clears the mark of a hit that knocks down (+134), src/player.cpp, Stunned
inline constexpr bool kStunClearsKnockDown = true;

// How much the super combo gauge of a player knocked down by a hit goes up, after a hit taken in the air (src/player.cpp,
// ReelDown) (0220F2: this game gives less gauge in many places, the knocked-down player's among them)
inline constexpr uint8_t kDownGauge = 2;

// A routine of this game's own that a round's end calls after the winner's count of rounds won (src/fight.cpp,
// RoundFighting, 005C40): 005D4A, which in this game's other modes of play (A5+138, the survival and the dramatic
// battle) sets the next round's ... from the player's +24D, and otherwise works out the winner's again
inline constexpr uint32_t kRoundWonToo = 0x005D4A;

// A byte of a player's record that, set in player 1's, has the pushing apart look at player 2 first, once, both cleared
// (src/collision.cpp, PushApart: 00ECC0)
inline constexpr uint32_t kPushOtherWay = 0x29D;

// Box numbers in a frame are read as unsigned bytes by the hit test (andi.w #FF: 010310), where Alpha 2 reads them
// signed (src/collision.cpp)
inline constexpr bool kBoxNumbersUnsigned = true;

// A helper's hit (the attacker's +3E set), which builds no stun, also marks the victim as a special's knock-down does
// (+258: no quick rise), src/damage.cpp: yes (010912)
inline constexpr bool kHelperHitMarks = true;

// The checks of the game's for M. Bison and for Chun-Li by number (src/player.cpp): Alpha 2's, with this game's own
// other forms too: M. Bison's EX form (021026, 021A18), and row 28's Chun-Li (020EF4)
inline bool Bison(uint8_t who) {
    return who == 0x0A || who == 0x18;
}
inline bool ChunLi(uint8_t who) {
    return who == 0x04 || who == 0x12 || who == 0x1C;
}

// A byte of the player's record that this game also clears as a hit lands (src/player.cpp, ReelBegins): none (the Asian
// 960826 clears +256 there, 021D86; here that instruction is not there, between 021A76 and 021A7A)
inline constexpr uint32_t kReelClearsToo = 0;
// A hit of kind 0B ends there in this game (its animation, the colours put back, +250-252 cleared: 021B8E)
inline constexpr bool kReelElevenEnds = true;
// How far the player's colour set goes on as auto guard takes a hit (src/player.cpp, ReelFrozen: 021ED2), one less
// than Alpha 2's
inline constexpr uint8_t kAutoGuardSets = 3;
// In the game's other modes of play, the byte of the other's record that a throw's reach takes for its box turned
// about (src/throws.cpp: 025A24), not its facing
inline constexpr uint32_t kThrowTurnedInModes = 0x131;

// The board's damage levels, as its test menu names them (src/board.cpp): the same four values as Alpha 2's, named
// otherwise, so the feature is this game's own in the collection
inline constexpr const char *kDamageLevels[4] = {"Low", "Normal", "High", "Maximum"};
inline constexpr bool kDamageLevelsOwn = true;
// One frame less (games/sfa2/src/early_picture.cpp, game.cfg\'s watches)
inline constexpr bool kOneFrameLess = true;

// The ROM file whose colours PalMod changes, and which set it is (src/colours.cpp)
inline constexpr const char *kColoursFile = "szaj.07a", *kColoursFileWhose = "the Japanese set's, 960805";

} // namespace sfa2::family
