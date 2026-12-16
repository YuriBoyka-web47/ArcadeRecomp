// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Armored Warriors: what the text screen shows of each player with four. The program puts the four panels 12 columns
// apart (00C914: the panel at +19C) where three have 16, but draws everything in them as for 16, each into the next:
// - the panel at the top: the "1P-" (008E20) over the score's seven digits (00560C), the life bar (0080E6, 008188:
//   eleven tiles from column 5), the name (008D86: from column 8, "BLODIA") over the next portrait, the low-health
//   flash (008284) and its colours put back (0082F0, 00832C) over 16 columns;
// - the line under it, what a player hit or took (00A248): a name of up to 12 letters from column 3 (00A2F0), and its
//   clearing over 16 columns (00A35C);
// - the weapon line at the bottom (008462): icon, name, ammo, and a "/" with the most in columns 12-14 (008494); its
//   clearing over 16 columns (0085EE), a notice of 11 tiles from column 2 (085D6);
// - a player out (game over, the name entry, "JOIN IN"): the panel cleared over 16 columns (01C9B0).
// With four each stays in its 12. The panel's four rows:
//   0  a small "1P" (columns 1-2)          the score, two rows high (columns 5-11)
//   1  the portrait, a row lower than the program has it (columns 0-3, rows 1-3; its art 28 pixels of the 32)
//   2                                      the name (columns 4-9)                 the lives' "x1" (10-11)
//   3                                      the life bar (columns 4-11: a rounded start of the port's own, six
//                                          tiles, the program's end; the health's 80 over 52 steps)
#include "armwar.h"
#include "hook_calls.h"

#include <cstring>
#include <vector>

namespace cps2recomp {

bool FourPlayers(); // four.cpp

namespace {
    using namespace armwar;

    constexpr uint32_t kPanel = 0x19C, kHealthShown = 0x54, kHealthTo = 0x52, kColour = 0x183;
    constexpr uint32_t kColumn = 0x80, kRow = 4; // (the text screen: a column of 32 rows of a word and its colour)
    constexpr uint32_t kPanelColumns = 12;
    constexpr uint16_t kBlank = 0x0020;                                  // (nothing: pen 15 all over)
    constexpr uint16_t kSmallDigit = 0x04A0, kSmallLetter = 0x04B0;       // (+1 for A)
    constexpr uint16_t kLetters = 0x0470;                                // (+ the character: the names' letters)
    constexpr uint32_t kBarColumn = 4, kNameColumn = 4, kLivesColumn = 10, kLabelColumn = 1;

    void Put(uint32_t at, uint16_t tile, uint16_t colour) {
        SetRam16(at, tile);
        SetRam16(at + 2, colour);
    }

    // A moveq of a count of columns less one (16 of them) given as 11, for the panel's 12
    void TwelveColumns(M68K &c, uint32_t &reg) {
        reg = kPanelColumns - 1;
        c.flagN = c.flagZ = c.flagV = c.flagC = false;
        c.pc += 2;
        c.cycles += 4;
    }

    // A name in the program, up to its "/", and the shorter one for it in a list (or itself)
    struct Shorter {
        const char *name, *shorter;
    };
    size_t ReadName(M68K &c, uint32_t at, char (&name)[32]) {
        size_t length = 0;
        while (length + 1 < sizeof name && c.bus.Read8(at + length) != '/') {
            name[length] = static_cast<char>(c.bus.Read8(at + length));
            length++;
        }
        name[length] = 0;
        return length;
    }
    template <size_t N> const char *Shortened(const Shorter (&list)[N], const char *name) {
        for (const Shorter &one : list) {
            if (std::strcmp(one.name, name) == 0) {
                return one.shorter;
            }
        }
        return name;
    }

    // ---- The panel at the top

    // The life bar's start: the program's left end (055A, its right one 0579 mirrored) is drawn in its tile's right
    // half, 8 pixels from the portrait. Two tiles of the port's own, in the two blank ones beside the bar's (057C,
    // 057F, which nothing draws), have the end in their left half and the bar after it: empty (0570's) and full (0578's).
    constexpr uint16_t kBarEmpty = 0x0570, kBarFull = 0x0578, kBarEnd = 0x0579, kBarColour = 0x0010;
    constexpr uint16_t kStartEmpty = 0x057C, kStartFull = 0x057F;
    constexpr int kBarTiles = 6, kBarHealthMost = 80;
    constexpr size_t kTextTiles = 0x800000, kStrip = 64; // (a text tile: 8 rows of a 16-pixel strip, video/video.cpp)
    int Pen(const std::vector<uint8_t> &g, uint32_t code, int x, int y) {
        const uint8_t *row = &g[kTextTiles + code * kStrip + static_cast<size_t>(y) * 8];
        int pen = 0;
        for (int plane = 0; plane < 4; plane++) {
            pen |= ((row[plane] >> (7 - x)) & 1) << plane;
        }
        return pen;
    }
    void SetPen(std::vector<uint8_t> &g, uint32_t code, int x, int y, int pen) {
        for (int half = 0; half < 2; half++) { // (both halves: for a tile at an even column or an odd)
            uint8_t *row = &g[kTextTiles + code * kStrip + static_cast<size_t>(y) * 8 + static_cast<size_t>(half) * 4];
            const uint8_t mask = static_cast<uint8_t>(1 << (7 - x));
            for (int plane = 0; plane < 4; plane++) {
                row[plane] = static_cast<uint8_t>(((pen >> plane) & 1) ? (row[plane] | mask) : (row[plane] & ~mask));
            }
        }
    }
    void BarStartTiles(std::vector<uint8_t> &g) {
        if (g.size() < kTextTiles + 0x10000 * kStrip) {
            return;
        }
        for (int y = 0; y < 8; y++) {
            for (int x = 0; x < 8; x++) { // (the end's 4 pixels mirrored, then the bar's last 4)
                SetPen(g, kStartEmpty, x, y, x < 4 ? Pen(g, kBarEnd, 3 - x, y) : Pen(g, kBarEmpty, x, y));
                SetPen(g, kStartFull, x, y, x < 4 ? Pen(g, kBarEnd, 3 - x, y) : Pen(g, kBarFull, x, y));
            }
        }
    }
    [[maybe_unused]] const bool kBarStartAdded = SetGraphicsAdjust(BarStartTiles);

    void DrawBar(uint32_t player) {
        const uint32_t at = Ram32(player + kPanel) + kBarColumn * kColumn + 3 * kRow; // (beside the portrait's last row)
        const int health = static_cast<int16_t>(Ram16(player + kHealthShown));
        constexpr int kSteps = 4 + kBarTiles * 8; // (the start's 4 pixels of bar, then six tiles of 8)
        int steps = health * kSteps / kBarHealthMost;
        steps = steps < 0 ? 0 : steps > kSteps ? kSteps : steps;
        if (health > 0 && steps == 0) {
            steps = 1; // (a little health left shows)
        }
        Put(at, steps >= 4 ? kStartFull : kStartEmpty, kBarColour);
        steps = steps >= 4 ? steps - 4 : 0;
        for (int n = 0; n < kBarTiles; n++) {
            const int here = steps - n * 8;
            Put(at + (n + 1) * kColumn, static_cast<uint16_t>(kBarEmpty + (here < 0 ? 0 : here > 8 ? 8 : here)), kBarColour);
        }
        Put(at + (kBarTiles + 1) * kColumn, kBarEnd, kBarColour);
    }

    // 0080E6 (a0 a player): the whole bar
    bool BarFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        DrawBar(c.a[0]);
        Return(c);
        return true;
    }

    // 008188: the bar's health moved towards +52, two a frame up and one down (as 0081A2-0081D2), and drawn
    bool BarStepFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        const uint32_t p = c.a[0];
        const int16_t to = static_cast<int16_t>(Ram16(p + kHealthTo));
        int16_t shown = static_cast<int16_t>(Ram16(p + kHealthShown));
        if (to < shown) {
            shown--;
        } else {
            for (int n = 0; n < 2 && shown < to; n++) {
                shown++;
            }
        }
        SetRam16(p + kHealthShown, static_cast<uint16_t>(shown));
        DrawBar(p);
        Return(c);
        return true;
    }

    // 008E20 (a0 a player, d1 its colour): no "1P-" over the score; the score's columns blank but for its digits, and
    // a small "1P" above the portrait
    bool LabelFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        const uint32_t p = c.a[0], panel = Ram32(p + kPanel);
        const uint16_t colour = static_cast<uint16_t>(c.d[1]);
        // (the score's colour, as 00552A gives its columns: its digits are written without one)
        const uint16_t scoreColour = Ram16(panel + 11 * kColumn + 2);
        for (uint32_t column = 4; column < kPanelColumns; column++) {
            for (uint32_t row = 0; row < 2; row++) {
                Put(panel + column * kColumn + row * kRow, kBlank, scoreColour);
            }
        }
        Put(panel, kBlank, colour);
        Put(panel + kLabelColumn * kColumn, static_cast<uint16_t>(kSmallDigit + 1 + Ram8(p + 0xF)), colour);
        Put(panel + (kLabelColumn + 1) * kColumn, static_cast<uint16_t>(kSmallLetter + ('P' - 'A' + 1)), colour);
        CallKeeping(c, 0x00551E, [&] { c.a[0] = p; }); // (the score again: 00551E draws it at +194)
        Return(c);
        return true;
    }

    // 0080B8 (the portrait drawn from a1, the panel, four columns of three rows): a row lower, and the row above it
    // blank but for the small "1P" (columns 1-2)
    bool PortraitFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        const uint32_t panel = Ram32(c.a[0] + kPanel);
        for (const uint32_t column : {0u, 3u}) {
            SetRam16(panel + column * kColumn, kBlank);
        }
        c.a[1] = panel + kRow;
        return false;
    }

    // 008D98 (a1 where the name goes: column 8 of row 2): beside the portrait, column 4, its columns blank first (a name
    // shorter than the last)
    bool NameAtFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        const uint32_t row2 = Ram32(c.a[0] + kPanel) + 2 * kRow;
        for (uint32_t column = kNameColumn; column < kLivesColumn; column++) {
            SetRam16(row2 + column * kColumn, kBlank);
        }
        c.a[1] = row2 + kNameColumn * kColumn;
        return false;
    }

    // 008DB2 (the name's next letter at a1): up to the lives' columns, then the rest as after its end
    bool NameFour(M68K &c) {
        if (!FourPlayers() || c.a[1] < Ram32(c.a[0] + kPanel) + kLivesColumn * kColumn) {
            return false;
        }
        c.pc = 0x008DC4;
        return true;
    }

    // 00828A (moveq #0xF,d1: the low-health flash's columns, from the panel's): its 12
    bool FlashFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        TwelveColumns(c, c.d[1]);
        return true;
    }

    // 0082F0 (a0 a player; after 0082B0 gave the portrait's colour to columns 0-4 of all four rows): the name's colour
    // put back on the small "1P" and the name, the lives' (3, as 005546 gives them) on theirs, the bar's on its first
    // column (00832C does the rest)
    bool ColoursFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        const uint32_t panel = Ram32(c.a[0] + kPanel) + 2;
        const uint16_t colour = Ram8(c.a[0] + kColour);
        for (uint32_t column = kLabelColumn; column < kLabelColumn + 2; column++) {
            SetRam16(panel + column * kColumn, colour);
        }
        for (uint32_t column = kNameColumn; column < kLivesColumn; column++) {
            SetRam16(panel + 2 * kRow + column * kColumn, colour);
        }
        for (uint32_t column = kLivesColumn; column < kPanelColumns; column++) {
            SetRam16(panel + 2 * kRow + column * kColumn, 3);
        }
        SetRam16(panel + 3 * kRow + kBarColumn * kColumn, kBarColour);
        Return(c);
        return true;
    }

    // 00832C (the bar's colour on its eleven columns from column 5): its eight from column 4
    bool BarColoursFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        const uint32_t row3 = Ram32(c.a[0] + kPanel) + 3 * kRow + 2;
        for (uint32_t column = kBarColumn; column < kPanelColumns; column++) {
            SetRam16(row3 + column * kColumn, kBarColour);
        }
        Return(c);
        return true;
    }

    // 01C9BA (d3 the columns less one): a panel cleared for a player out, its 12
    bool PanelClearFour(M68K &c) {
        if (FourPlayers()) {
            SetLow8(c.d[3], kPanelColumns - 1);
        }
        return false;
    }

    // ---- The line under the panel: what a player hit or took

    // Its picture (00A1F8, columns 0-2) and its name (00A2F0: from column 3 to its "/"): nine columns for names of up to
    // 12. The ten longer are shortened as the game shortens its own ("S LASER"), and none goes past the panel.
    constexpr Shorter kHitNames[] = {
        {"IRON TOWER", "I TOWER"},   {"LASER CANNON", "L CANNON"}, {"FLOPPY DISK", "F DISK"},
        {"BINOCULARS", "BINOCULAR"}, {"EXTINGUISHER", "FIRE EXT"}, {"BULLETPROOF", "BULLETPRF"},
        {"DECORATION", "DECORATN"},  {"BATTERYWATER", "B WATER"},  {"COOL WATER", "C WATER"},
        {"SCREWDRIVER", "SCREWDRVR"},
    };
    constexpr uint32_t kHitNameRoom = 9; // (columns 3-11)

    // 00A2F0 (a3 the name's next character, a1 where it goes, d6 its colour; the loop's head)
    bool HitNameFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        const uint32_t start = Ram32(c.a[0] + kPanel) + 0x190, end = start + kHitNameRoom * kColumn;
        if (c.a[1] == start) { // (its first letter: the name whole, shortened if it has to be)
            char name[32];
            const size_t length = ReadName(c, c.a[3], name);
            if (length <= kHitNameRoom) {
                return false;
            }
            const char *shown = Shortened(kHitNames, name);
            uint32_t at = start;
            for (size_t n = 0; at < end && shown[n] != 0; n++, at += kColumn) {
                Put(at, static_cast<uint16_t>(kLetters + static_cast<uint8_t>(shown[n])), static_cast<uint16_t>(c.d[6]));
            }
            for (; at < end; at += kColumn) {
                Put(at, kBlank, static_cast<uint16_t>(c.d[6]));
            }
            c.a[3] += static_cast<uint32_t>(length + 1); // (past its "/", as the game leaves it)
            Return(c);
            return true;
        }
        if (c.a[1] >= end) { // (anything else past the panel's right: the rest left out)
            while (c.bus.Read8(c.a[3]) != '/') {
                c.a[3]++;
            }
            c.a[3]++;
            Return(c);
            return true;
        }
        return false;
    }

    // 00A35C (moveq #0xF,d0: the line cleared, two rows from column 0): its 12
    bool ClearLineFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        TwelveColumns(c, c.d[0]);
        return true;
    }

    // ---- The weapon line at the bottom

    // The icon (columns 0-2), the name (from column 3, 0084EC: up to 7, MISSILE), the ammo (10-11, 00850C) and a "/"
    // with the most (+126) in 12-14 (008494). With four the name is three letters and the ammo, "/" and most three
    // columns left: icon 0-2, name 3-5 (6 blank), ammo 7-8, "/" 9, most 10-11.
    constexpr Shorter kWeaponNames[] = {
        {"VULCAN", "VUL"}, {"GUIDED", "GUI"}, {"NAPALM", "NAP"}, {"LASER", "LSR"},
        {"FLAME", "FLM"},  {"BOMB", "BMB"},   {"MISSILE", "MSL"},
    };
    constexpr uint32_t kWeaponNameRoom = 4, kWeaponShift = 3 * kColumn;
    constexpr uint16_t kWeaponNameColour = 0x000C; // (as 0084E8 gives it)

    // 0084E4 (lea 0x4(a1),a1: a1 the name's place but a row up, a4 the name)
    bool WeaponNameFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        char name[32];
        ReadName(c, c.a[4], name);
        const char *shown = Shortened(kWeaponNames, name);
        const size_t length = std::strlen(shown);
        uint32_t at = c.a[1] + kRow;
        for (size_t n = 0; n < kWeaponNameRoom; n++, at += kColumn) {
            Put(at, n < length ? static_cast<uint16_t>(kLetters + static_cast<uint8_t>(shown[n])) : kBlank,
                kWeaponNameColour);
        }
        c.pc = 0x008504; // (the ammo next)
        return true;
    }
    // 0084A0 (a1 the "/"'s place, column 12) and 008514 (the ammo's, column 10): three columns left
    bool WeaponShiftFour(M68K &c) {
        if (FourPlayers()) {
            c.a[1] -= kWeaponShift;
        }
        return false;
    }

    // 008542 / 00858C: "BULLET" (085C6: a spare magazine held, +132) in the line's top row from column 3, over the name,
    // 7 tiles in the letters of 085C6 (04D1 + A's 1...), and erased (094A) after every redraw of the line. With four the
    // ammo, "/" and most are in its columns 7-9: "BLT", over the name's three letters.
    constexpr char kBullet[] = "BLT";
    constexpr uint16_t kBulletLetters = 0x04D0, kLineBlank = 0x094A;
    constexpr uint32_t kBulletTiles = sizeof kBullet - 1;
    bool BulletFour(M68K &c) { // 008554 (movea.l #$85C6,a4: a1 at column 3 of the line's top row)
        if (!FourPlayers()) {
            return false;
        }
        const uint16_t colour = Ram8(c.a[0] + kColour);
        for (uint32_t n = 0; n < kBulletTiles; n++) {
            Put(c.a[1] + n * kColumn, static_cast<uint16_t>(kBulletLetters + (kBullet[n] - 'A' + 1)), colour);
        }
        Return(c);
        return true;
    }
    bool BulletEraseFour(M68K &c) { // 00859E (as 008554, for the erasing)
        if (!FourPlayers()) {
            return false;
        }
        for (uint32_t n = 0; n < kBulletTiles; n++) {
            SetRam16(c.a[1] + n * kColumn, kLineBlank);
        }
        Return(c);
        return true;
    }

    // 00856C / 0085B0 (movea.l #$85D6,a4: a1 at column 2): a notice of 11 tiles and its clearing, to column 12, the next
    // panel's first. With four from column 1 (the icon's, which it is drawn over anyway).
    bool WeaponNoticeFour(M68K &c) {
        if (FourPlayers()) {
            c.a[1] -= kColumn;
        }
        return false;
    }

    // 0085FE (moveq #0xF,d2: the line cleared, two rows from column 0): its 12
    bool WeaponClearFour(M68K &c) {
        if (!FourPlayers()) {
            return false;
        }
        TwelveColumns(c, c.d[2]);
        return true;
    }
} // namespace

void RegisterFourPanels() {
    // the panel at the top
    AddHook(0x0080E6, "BarFour", BarFour);
    AddHook(0x008188, "BarStepFour", BarStepFour);
    AddHook(0x008E20, "LabelFour", LabelFour);
    AddHook(0x0080B8, "PortraitFour", PortraitFour);
    AddHook(0x008D98, "NameAtFour", NameAtFour);
    AddHook(0x008DB2, "NameFour", NameFour);
    AddHook(0x00828A, "FlashFour", FlashFour);
    AddHook(0x0082F0, "ColoursFour", ColoursFour);
    AddHook(0x00832C, "BarColoursFour", BarColoursFour);
    AddHook(0x01C9BA, "PanelClearFour", PanelClearFour);
    // the line under it
    AddHook(0x00A2F0, "HitNameFour", HitNameFour);
    AddHook(0x00A35C, "ClearLineFour", ClearLineFour);
    // the weapon line
    AddHook(0x0084E4, "WeaponNameFour", WeaponNameFour);
    AddHook(0x0084A0, "WeaponShiftFour", WeaponShiftFour);
    AddHook(0x008514, "WeaponShiftFour", WeaponShiftFour);
    AddHook(0x008554, "BulletFour", BulletFour);
    AddHook(0x00859E, "BulletEraseFour", BulletEraseFour);
    AddHook(0x00856C, "WeaponNoticeFour", WeaponNoticeFour);
    AddHook(0x0085B0, "WeaponNoticeFour", WeaponNoticeFour);
    AddHook(0x0085FE, "WeaponClearFour", WeaponClearFour);
}

} // namespace cps2recomp
