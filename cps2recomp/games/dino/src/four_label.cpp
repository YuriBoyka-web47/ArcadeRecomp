// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Cadillacs and Dinosaurs' fourth player (four.cpp): the select screen's "4P", in green.
//
// At the opening's character select each player's cursor is an object (kind 110, 00B0A6) with its label on a banner:
// an entry of three tiles (575D-575F: the banner's start, the digit "1", and "P"; 577D on for "2P", 576D on for "3P")
// and one more (57A4, its end), in the player's colour (14, 16, 15). There is no "4P": the fourth's cursor is the
// first's, and its object is marked (+23, the colour the object's own animation's is put aside for: 1F, which nothing
// on that screen has). In the object list the board has taken, its banner is made to show new tiles: a copy of the
// first's start and "P" with a "4" in the labels' style between them, put after the graphics (the board's have 0x8000
// tiles: these from 8000, as an object's tile number takes; nothing of the game's is there); its colour stays 1F,
// which is made the first's in green while the screen is shown. (Not in the graphics' blank tiles: 7000-7003, one
// 32-pixel tile of the scroll screens', is the one the game fills its empty ones with, the story's and the screens
// between; the few others are parts of objects' pictures.)
//
// The labels stand one above another by the place (+C, the height: 88, 78, 68 from 00B07E's table; the fourth's 58,
// SelectLookFour): with four each is put 16 higher, so that the fourth's is not down by the boxes.
//
// Under the screen each player's box has a header ("1P" on a band, the text screen's 0FA6-0FAF over 0FB6-0FBF, the
// digit three of them: 0FA8-0FAA, 0FC6-0FC8, 0FC9-0FCB) in the player's colour (the text screen's palette 0, 1, 2).
// The fourth's (four_panels.cpp) is the third's, its digit a "4" of two of the text screen's tiles across and two down,
// made in a blank tile that nothing of the game's has, there or in its tables (5694, as two of the text screen's:
// AD28 over AD29, each an even column's and an odd's: a text tile's number reaches only the board's graphics), in
// palette 1E, made the third's in green.
#include "four.h"

#include <algorithm>
#include <vector>

namespace cps2recomp::dino::four {

namespace {
    constexpr size_t kTileBytes = 128;
    constexpr uint32_t kBanner = 0x575D, kBoardTiles = 0x8000, kDigit = 0x5694;
    uint32_t g_new = 0; // (the banner's new tiles, after the board's graphics)
    constexpr uint16_t kMark = 0x1F;
    // (the "4": pens as hex digits, '.' clear: the "1"'s rows, outline and the banner's gradient behind)
    const char *const kFour[16] = {
        "................", "EEEEEEEEEEEEEEEE", "556667EEEEEEEEEE", "566677EDDDEEDDDE",
        "6667EEECDDEECDDE", "6677ECDDEEECDDEE", "67EEECDDEEECDDEB", "77ECDDEEEECDDEEB",
        "EEECDDEEEECDDEEB", "ECDDDDDDDDDDDDEB", "EECDDDDDDDDDDDEB", "8EEEEEEECDDEEEEB",
        "9999AAAECDDEBBBA", "999AAAAEEEEEBBAA", "EEEEEEEEEEEEEEEE", "................",
    };
    // (the box's "4", as the header's "2" is drawn: fill 6, outline D, B its left edge, the band of 7 behind, 8 its
    // shadow on the band)
    const char *const kBoxFour[16] = {
        ".........DDDDDDD", "........DDB6666D", ".......DDB6666DD", "......DDB66666D.",
        "7777DDDB66DB66D8", "777DDB66DDB66DD8", "77DDB66DDDB66D88", "DDDB66DDDDB66D88",
        "DB66DDDDDB66DDD7", "B6666666666666D8", "DDB66666666666D8", ".DDDDDDDB66DDDD.",
        ".......DB66D....", ".......DB66D....", ".......DDDDD....", "................",
    };
    // The marker over a player as it comes back in (an object of kind 38, 093B44: "1P", "2P" or "3P" and an arrow, its
    // animation by the place, three frames; the 1P's: 57CA, 57CD, 57DD, each two across, the digit and the "P", in
    // palette 0). The fourth's a "4" in the same hand (outline 0 and E, the frame's fill: 8, 7, 5), from 8004: 8004-8005,
    // 8006-8007, 8008-8009, the "P" the first's.
    const char *const kMarkFour[16] = {
        "..000000.000000.", ".0EEEEE0.0EEEE0.", ".0EffffE0EffffE0", ".0EffffE0EffffE0",
        ".0EffffE0EffffE0", ".0EffffE0EffffE0", ".0EffffE0EffffE0", ".0EffffEEEffffE0",
        ".0EfffffffffffE0", ".0EfffffffffffE0", ".0EEEEEEEEffffE0", ".00000000EffffE0",
        "........0EffffE0", "........0EffffE0", "........0EEEEEE0", "........00000000",
    };
    constexpr uint32_t kMarkFrom[3] = {0x57CA, 0x57CD, 0x57DD}, kMarkArrow[3] = {0x57CC, 0x57CF, 0x57DF};
    constexpr char kMarkFill[3] = {'8', '7', '5'};
    constexpr uint32_t kMarkNew = 4; // (g_new + 4, + 6, + 8)
    bool g_label = false, g_digit = false, g_mark = false;

    bool Blank(const std::vector<uint8_t> &graphics, uint32_t from, uint32_t tiles) {
        for (size_t n = from * kTileBytes; n < (from + tiles) * kTileBytes; n++) {
            if (graphics[n] != 0xFF) {
                return false;
            }
        }
        return true;
    }
    // A tile's pixels: 16 rows of 8 bytes, the left half's four planes then the right's
    void Put(std::vector<uint8_t> &graphics, size_t tile, int x, int y, char ch) {
        const int value = ch == '.' ? 15 : (ch <= '9' ? ch - '0' : ch - 'A' + 10);
        uint8_t *row = &graphics[tile * kTileBytes + static_cast<size_t>(y) * 8 + static_cast<size_t>(x / 8) * 4];
        const uint8_t mask = static_cast<uint8_t>(1 << (7 - (x & 7)));
        for (int plane = 0; plane < 4; plane++) {
            row[plane] = static_cast<uint8_t>(((value >> plane) & 1) ? (row[plane] | mask) : (row[plane] & ~mask));
        }
    }

    void AddLabel(std::vector<uint8_t> &graphics) {
        if (!family::kFour || graphics.size() != kBoardTiles * kTileBytes) {
            return;
        }
        g_new = kBoardTiles;
        graphics.resize((g_new + 16) * kTileBytes, 0xFF); // (a row of 16, as a block of objects finds its tiles)
        std::copy_n(&graphics[kBanner * kTileBytes], kTileBytes, &graphics[g_new * kTileBytes]);
        std::copy_n(&graphics[(kBanner + 2) * kTileBytes], kTileBytes, &graphics[(g_new + 2) * kTileBytes]);
        for (int y = 0; y < 16; y++) {
            for (int x = 0; x < 16; x++) {
                Put(graphics, g_new + 1, x, y, kFour[y][x]);
            }
        }
        g_label = true;
        for (uint32_t f = 0; f < 3; f++) {
            const uint32_t to = g_new + kMarkNew + 2 * f;
            for (int y = 0; y < 16; y++) {
                for (int x = 0; x < 16; x++) {
                    const char ch = kMarkFour[y][x];
                    Put(graphics, to, x, y, ch == 'f' ? kMarkFill[f] : ch);
                }
            }
            std::copy_n(&graphics[(kMarkFrom[f] + 1) * kTileBytes], kTileBytes, &graphics[(to + 1) * kTileBytes]);
        }
        g_mark = true;
        if (Blank(graphics, kDigit, 1)) {
            // (its left cell is at an odd column, so in a tile's right half; its right cell in the left half)
            for (int y = 0; y < 16; y++) {
                for (int x = 0; x < 16; x++) {
                    Put(graphics, kDigit, x, y, kBoxFour[y][(x + 8) & 15]);
                }
            }
            g_digit = true;
        }
    }
    const bool kLabelAdded = SetGraphicsAdjust(AddLabel);

    // 00B0A6: the cursor's object made (A0), from the table at 00B07E by D5 (the place times 8; the fourth's,
    // SelectLookFour: the first's)
    bool CursorFour(M68K &c) { // 00B0C8, its fields set
        if (!FourthIn()) { // (the cursors' height moved for the fourth's only when it is in the game)
            return false;
        }
        SetRam16(c.a[0] + 0x0C, static_cast<uint16_t>(Ram16(c.a[0] + 0x0C) + 0x10));
        if ((c.d[5] & 0xFFFF) == 0x18) {
            SetRam32(kSelObj4, c.a[0] & 0xFFFFFF); // (its record its own: four.cpp, CursorRecordFour)
        }
        if (g_label && (c.d[5] & 0xFFFF) == 0x18) {
            SetRam8(c.a[0] + 0x23, static_cast<uint8_t>(0x80 | kMark));
        }
        return false;
    }

    void FourObjects(uint16_t *list, int &last) {
        if (!g_four) {
            return;
        }
        for (int i = 0; i <= last; i += 4) {
            if ((list[i + 3] & 0x1F) == kMark && list[i + 2] == kBanner) {
                list[i + 2] = static_cast<uint16_t>(g_new);
            }
        }
    }

    // A colour (4 bits each of brightness, red, green, blue) with two of its colours the other way round
    uint16_t Swap(uint16_t colour, int a, int b) {
        const uint16_t x = (colour >> (a * 4)) & 0xF, y = (colour >> (b * 4)) & 0xF;
        colour = static_cast<uint16_t>(colour & ~((0xF << (a * 4)) | (0xF << (b * 4))));
        return static_cast<uint16_t>(colour | (x << (b * 4)) | (y << (a * 4)));
    }
    // A colour made a deeper green, if it is one (not a grey): less red and blue, two thirds of its green
    uint16_t Deeper(uint16_t colour) {
        const int r = (colour >> 8) & 0xF, g = (colour >> 4) & 0xF, b = colour & 0xF;
        if (g - std::max(r, b) < 4) {
            return colour;
        }
        return static_cast<uint16_t>((colour & 0xF000) | ((r / 2) << 8) | ((g * 2 / 3) << 4) | (b / 2));
    }
    constexpr uint32_t kObjectPalettes = 0x914000, kTextPalettes = 0x914400; // (32 bytes each)

    // Each object drawn (0141F8, A0; its sprites put in the object list at A4 on, x, y, tile, attributes): the
    // fourth's marker (its player the fourth, 093B44's, not the "GO" of +26 2) made a "4P" in palette 12, made green
    // while it is shown (none of the game's sprites have that one in any stage; what was in it is put back when the
    // marker has gone).
    constexpr uint32_t kMarkPalette = 0x12;
    constexpr uint32_t kMarkWas = kOwn + 0x40;   // (what palette 12 had: 16 words; in the work RAM, as a save state keeps it)
    constexpr uint32_t kMarkSaved = kOwn + 0x60; // (a byte: 1 while it is kept there)
    // (a byte: 1 once the marker is drawn in this object list, which can be begun in one frame and done in the next;
    // in the work RAM, so that a frame run again after a rollback finds it as the first time)
    constexpr uint32_t kMarkDrawn = kOwn + 0x61;
    // (the object being drawn and the list's place when it began, between 01405A and 01405E: two longs in the work
    // RAM too, as the object list can span two frames and a save state or a rollback between them keeps them)
    constexpr uint32_t kMarkObject = kOwn + 0x70, kMarkList = kOwn + 0x74; // (0x68-0x6D: the car seat, four_script.cpp)
    bool MarkerOfFour(uint32_t o) {
        return Ram8(o) != 0 && Ram16(o + 0x20) == 0x38 && Ram16(o + 0x26) == 0 && Ram8(o + 2) == 3 &&
               Ram32(o + 0x40) == At(0x093C82) && Ram16(o + 0x58) == (kFourth & 0xFFFF);
    }
    bool ListBegunFour(M68K &c) { // 013FB0, the object list begun
        SetRam8(kMarkDrawn, 0);
        return false;
    }
    bool DrawBeforeFour(M68K &c) { // 01405A (bsr 0141F8; A0 the object)
        if (!g_four) {
            return false;
        }
        SetRam32(kMarkObject, 0);
        const uint32_t o = 0xFF0000u | (c.a[0] & 0xFFFF);
        if (g_mark && MarkerOfFour(o)) {
            SetRam32(kMarkObject, o);
            SetRam32(kMarkList, c.a[4] & 0xFFFFFF);
        }
        return false;
    }
    bool DrawnFour(M68K &c) { // 01405E, after it
        if (Ram32(kMarkObject) == 0) {
            return false;
        }
        SetRam32(kMarkObject, 0);
        bool any = false;
        for (uint32_t e = Ram32(kMarkList); e < (c.a[4] & 0xFFFFFF); e += 8) {
            const uint16_t tile = Ram16(e + 4);
            for (uint32_t f = 0; f < 3; f++) {
                if (tile == kMarkFrom[f] || tile == kMarkArrow[f]) {
                    if (tile == kMarkFrom[f]) {
                        SetRam16(e + 4, static_cast<uint16_t>(g_new + kMarkNew + 2 * f));
                    }
                    SetRam16(e + 6, static_cast<uint16_t>((Ram16(e + 6) & ~0x1F) | kMarkPalette));
                    any = true;
                }
            }
        }
        if (!any) { // (its first animation, the same for all)
            return false;
        }
        const uint32_t slot = kObjectPalettes + kMarkPalette * 0x20;
        if (Ram8(kMarkSaved) == 0) {
            for (uint32_t n = 0; n < 16; n++) {
                SetRam16(kMarkWas + n * 2, Ram16(slot + n * 2));
            }
            SetRam8(kMarkSaved, 1);
        }
        // (the first's with blue and green the other way round; its fills, pens 8, 7, 5 by the frame, the 2P's
        // (palette 7: its pens 7, 6, 5 by the frame) with red and green the other way round, a touch darker)
        for (uint32_t n = 0; n < 16; n++) {
            SetRam16(slot + n * 2, Swap(Ram16(kObjectPalettes + n * 2), 0, 1));
        }
        constexpr uint32_t kFillPens[3][2] = {{8, 7}, {7, 6}, {5, 5}};
        for (const auto &pens : kFillPens) {
            uint16_t colour = Swap(Ram16(kObjectPalettes + 7 * 0x20 + pens[1] * 2), 2, 1);
            // (each a touch darker, eleven twelfths of each part; the darkest five sixths of that)
            const int num = pens[0] == 5 ? 55 : 11, den = pens[0] == 5 ? 72 : 12;
            const int r = (colour >> 8) & 0xF, g = (colour >> 4) & 0xF, b = colour & 0xF;
            colour = static_cast<uint16_t>((colour & 0xF000) | ((r * num / den) << 8) | ((g * num / den) << 4) |
                                           (b * num / den));
            SetRam16(slot + pens[0] * 2, colour);
        }
        SetRam8(kMarkDrawn, 1);
        return false;
    }
    bool ListDoneFour(M68K &c) { // 014064, all drawn
        if (Ram8(kMarkSaved) != 0 && Ram8(kMarkDrawn) == 0) {
            for (uint32_t n = 0; n < 16; n++) {
                SetRam16(kObjectPalettes + kMarkPalette * 0x20 + n * 2, Ram16(kMarkWas + n * 2));
            }
            SetRam8(kMarkSaved, 0);
        }
        return false;
    }
} // namespace

// Each frame of the select (SelectFour): the 4P label's palette (objects' 1F) the first's (14) with its blue green, and
// the box's (the text screen's 1E) the third's (2) with its red green
void SelectPalettes() {
    for (uint32_t n = 0; n < 16; n++) {
        // (the label's letters, pens 12 and 13, and the box's colours, a deeper green: easier read than a bright one)
        const uint16_t label = Swap(Ram16(kObjectPalettes + 0x14 * 0x20 + n * 2), 0, 1);
        SetRam16(kObjectPalettes + 0x1F * 0x20 + n * 2, n == 12 || n == 13 ? Deeper(label) : label);
        const uint16_t box = Swap(Ram16(kTextPalettes + 2 * 0x20 + n * 2), 2, 1);
        SetRam16(kTextPalettes + kBoxPalette * 0x20 + n * 2, Deeper(box));
    }
}

bool BoxDigit() {
    return g_digit;
}
uint16_t BoxDigitCode() {
    return static_cast<uint16_t>(kDigit * 2);
}

void LabelFrame(Machine &machine) {
    if (g_four && g_label) {
        machine.video.objectsTaken = FourObjects;
    } else if (machine.video.objectsTaken == FourObjects) {
        machine.video.objectsTaken = nullptr;
    }
}

void RegisterLabel() {
    AddHook(At(0x00B0C8), "CursorFour", CursorFour);
    AddHook(At(0x013FB0), "ListBegunFour", ListBegunFour);
    AddHook(At(0x01405A), "DrawBeforeFour", DrawBeforeFour);
    AddHook(At(0x01405E), "DrawnFour", DrawnFour);
    AddHook(At(0x014064), "ListDoneFour", ListDoneFour);
}

} // namespace cps2recomp::dino::four
