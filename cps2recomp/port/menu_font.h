// The smooth font of the in-game menu (recomp-common/menu.h, MenuFont): Segoe UI from Windows' own fonts folder, as Arcade
// Launcher's screens have it, so that the menu over a game looks like the launcher. Nothing is packed: where the font is
// not there (Linux, macOS), Text() is nullptr and the menu keeps its dot font. Included by menu.cpp alone.
#pragma once

#include "../recomp-common/menu.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "../third_party/stb_truetype.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace port::menu_font {

class Smooth : public recomp::MenuFont {
public:
    static std::unique_ptr<Smooth> Load(const std::string &path) {
        std::ifstream in(path, std::ios::binary);
        auto font = std::make_unique<Smooth>();
        font->m_file.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        const auto *data = reinterpret_cast<const unsigned char *>(font->m_file.data());
        if (font->m_file.size() < 1024 || !stbtt_InitFont(&font->m_info, data, stbtt_GetFontOffsetForIndex(data, 0))) {
            return nullptr;
        }
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        stbtt_GetCodepointBox(&font->m_info, 'H', &x0, &y0, &x1, &y1);
        if (y1 <= 0) {
            return nullptr;
        }
        font->m_capital = static_cast<float>(y1);
        return font;
    }
    void SetBold(const MenuFont *bold) {
        m_bold = bold;
    }
    const MenuFont *Bold() const override {
        return m_bold ? m_bold : this;
    }
    float Width(const char *s, float size) const override {
        const float scale = size / m_capital;
        float x = 0;
        for (int c = Next(s); c; c = Next(s)) {
            x += Advance(c) * scale;
        }
        return x;
    }
    void Draw(uint32_t *pixels, int width, int height, float x, float y, float size, uint32_t color, const char *s) const override {
        const float scale = size / m_capital;
        const int base = static_cast<int>(std::lround(y + size));
        for (int c = Next(s); c; c = Next(s)) {
            const float whole = std::floor(x);
            const int quarter = static_cast<int>((x - whole) * 4); // (letters placed to a quarter of a pixel)
            const Glyph &glyph = At(c, scale, quarter);
            const int left = static_cast<int>(whole) + glyph.x, top = base + glyph.y;
            for (int gy = std::max(0, -top); gy < glyph.h && top + gy < height; gy++) {
                uint32_t *row = pixels + static_cast<size_t>(top + gy) * width;
                const unsigned char *from = &glyph.shade[static_cast<size_t>(gy) * glyph.w];
                for (int gx = std::max(0, -left); gx < glyph.w && left + gx < width; gx++) {
                    const uint32_t a = from[gx] * (color >> 24) / 255;
                    if (!a) {
                        continue;
                    }
                    uint32_t &under = row[left + gx];
                    const auto mix = [&](int shift) { return ((under >> shift & 0xFF) * (255 - a) + (color >> shift & 0xFF) * a) / 255 << shift; };
                    // (over a clear buffer the letter's own alpha is kept: menu_look.h, Composite)
                    under = (under >> 24 ? 0xFF000000u | mix(0) | mix(8) | mix(16) : a << 24 | (color & 0xFFFFFFu));
                }
            }
            x += Advance(c) * scale;
        }
    }

private:
    struct Glyph {
        std::vector<unsigned char> shade;
        int x = 0, y = 0, w = 0, h = 0;
    };
    // The next letter of a UTF-8 text (0: its end)
    static int Next(const char *&s) {
        const unsigned char c = static_cast<unsigned char>(*s);
        if (!c) {
            return 0;
        }
        s++;
        const int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        int code = more == 3 ? c & 7 : more == 2 ? c & 15 : more == 1 ? c & 31 : c;
        for (int i = 0; i < more && (static_cast<unsigned char>(*s) & 0xC0) == 0x80; i++) {
            code = code << 6 | (static_cast<unsigned char>(*s++) & 0x3F);
        }
        return code ? code : '?';
    }
    float Advance(int c) const {
        const auto [at, made] = m_advance.try_emplace(c, 0.0f);
        if (made) {
            int advance = 0, bearing = 0;
            stbtt_GetCodepointHMetrics(&m_info, c, &advance, &bearing);
            at->second = static_cast<float>(advance);
        }
        return at->second;
    }
    const Glyph &At(int c, float scale, int quarter) const {
        if (m_glyphs.size() > 4000) {
            m_glyphs.clear(); // (a window pulled through many sizes)
        }
        Glyph &glyph = m_glyphs[{c, scale, quarter}];
        if (glyph.shade.empty()) {
            int x1 = 0, y1 = 0;
            stbtt_GetCodepointBitmapBoxSubpixel(&m_info, c, scale, scale, quarter / 4.0f, 0, &glyph.x, &glyph.y, &x1, &y1);
            glyph.w = std::max(0, x1 - glyph.x);
            glyph.h = std::max(0, y1 - glyph.y);
            glyph.shade.assign(static_cast<size_t>(glyph.w) * glyph.h + 1, 0);
            if (glyph.w && glyph.h) {
                stbtt_MakeCodepointBitmapSubpixel(&m_info, glyph.shade.data(), glyph.w, glyph.h, glyph.w, scale, scale, quarter / 4.0f, 0, c);
            }
        }
        return glyph;
    }
    std::string m_file;
    stbtt_fontinfo m_info{};
    float m_capital = 1;
    const MenuFont *m_bold = nullptr;
    mutable std::map<int, float> m_advance;
    mutable std::map<std::tuple<int, float, int>, Glyph> m_glyphs;
};

// The menu's font, read once; nullptr: none here (or CPS2RECOMP_MENU_FONT=dots)
inline const recomp::MenuFont *Text() {
    static const std::unique_ptr<Smooth> regular = []() -> std::unique_ptr<Smooth> {
        const char *asked = std::getenv("CPS2RECOMP_MENU_FONT"), *windows = std::getenv("SYSTEMROOT");
        return (asked && std::string(asked) == "dots") || !windows ? nullptr : Smooth::Load(std::string(windows) + "/Fonts/segoeui.ttf");
    }();
    static const std::unique_ptr<Smooth> bold = regular ? Smooth::Load(std::string(std::getenv("SYSTEMROOT")) + "/Fonts/seguisb.ttf") : nullptr;
    if (regular && bold) {
        regular->SetBold(bold.get());
    }
    return regular.get();
}

} // namespace port::menu_font
