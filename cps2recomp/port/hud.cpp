// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// The readout over the picture (hud.h).
#include "hud.h"

#include "../runtime/game.h"
#include "../recomp-common/i18n.h"
#include "../recomp-common/text.h"

#include <algorithm>
#include <cmath>

namespace port {

static constexpr uint32_t kPanelColour = 0xFF1E1614u;

std::pair<int, int> DrawSetStrip(uint32_t *px, int W, int H, const HudOpacity &opacity, int leftScore, int target,
                                 int rightScore, const std::string names[2], std::vector<SDL_Rect> *panels) {
    constexpr int kHeight = 7; // (the names' line: the small letters, clear of the life bars under it)
    const recomp::text::Canvas canvas{px, W, H};
    // Keep the score centred even when the players' names have different lengths.
    constexpr float size = 1;
    // Whole font dots stay sharp; the small letters keep the strip clear of the life bars.
    auto smallText = [&](float x, const std::string &text, recomp::text::Color colour) {
        colour.a = opacity.ink;
        canvas.SmallText(std::floor(x), 1, size, colour, text.c_str());
    };
    const std::string left = std::to_string(leftScore);
    const std::string format = target ? "FT" + std::to_string(target) : "-";
    const std::string right = std::to_string(rightScore);
    const float leftWidth = recomp::text::SmallTextWidth(left.c_str(), size);
    const float formatWidth = recomp::text::SmallTextWidth(format.c_str(), size);
    const float rightWidth = recomp::text::SmallTextWidth(right.c_str(), size);
    const float centre = (W - formatWidth) / 2.0f;
    const float leftAt = centre - 6 - leftWidth;
    const float rightAt = centre + formatWidth + 6;
    float stripLeft = leftAt, stripRight = rightAt + rightWidth;
    std::string shown[2];
    float nameX[2] = {};
    for (int side = 0; side < 2; ++side) {
        if (names[side].empty()) {
            continue;
        }
        shown[side] = names[side];
        const float space = side == 0 ? leftAt - 12 : W - rightAt - rightWidth - 12;
        shown[side].resize(recomp::text::Bytes(shown[side].data(), shown[side].size(),
                                               static_cast<size_t>(std::max(0.0f, space) / recomp::text::kSmallCharWidth)));
        const float width = recomp::text::SmallTextWidth(shown[side].c_str(), size);
        nameX[side] = side == 0 ? leftAt - 9 - width : rightAt + rightWidth + 9;
        stripLeft = std::min(stripLeft, nameX[side]);
        stripRight = std::max(stripRight, nameX[side] + width);
    }
    const int x0 = std::max(0, static_cast<int>(std::floor(stripLeft)) - 3);
    const int x1 = std::min(W, static_cast<int>(std::ceil(stripRight)) + 3);
    canvas.Fill(x0, 0, x1 - x0, kHeight, {20, 22, 30, opacity.panel});
    smallText(leftAt, left, {0, 220, 220, 255});
    smallText(centre, format, {255, 210, 80, 255});
    smallText(rightAt, right, {0, 220, 220, 255});
    for (int side = 0; side < 2; ++side) {
        if (!shown[side].empty()) smallText(nameX[side], shown[side], {255, 255, 255, 255});
    }
    if (panels) panels->push_back({x0, 0, x1 - x0, kHeight});
    return {x0, x1};
}

std::string SmallHudName(const std::string &name) {
    // U+00C0 to U+00FF, as the capital each is drawn as
    static constexpr char kPlain[] = "AAAAAAACEEEEIIIIDNOOOOOXOUUUUYPSAAAAAAACEEEEIIIIDNOOOOO/OUUUUYPY";
    static_assert(sizeof(kPlain) == 64 + 1);
    std::string plain;
    for (size_t at = 0, bytes = 0; at < name.size(); at += bytes) {
        const uint32_t c = recomp::text::Decode(name.data() + at, name.size() - at, bytes);
        if (c >= 0xC0 && c <= 0xFF) {
            plain += kPlain[c - 0xC0];
        } else {
            plain.append(name, at, bytes);
        }
    }
    return plain;
}

int FitHudNames(std::vector<std::pair<std::string, bool>> &labels, int streak, int pixels) {
    using namespace recomp::text;
    const int count = static_cast<int>(labels.size());
    if (!count) return 0;
    const int cells = std::max(0, pixels / kSmallCharWidth);
    const auto length = [&](int i) {
        const auto &s = labels[i].first;
        return static_cast<int>(Count(s.data(), s.size()));
    };
    int used = 2 * (count - 1);
    for (int i = 0; i < count; ++i) used += length(i);
    if (used <= cells) return 2 * kSmallCharWidth;

    const int names = count - (streak > 0);
    int left = cells - (count - 1); // one font cell between labels
    if (streak > 0) {
        // Keep the score visible beside at least the two-character owner labels on a narrow board.
        if (left - length(names) < 2 * names) labels.back().first = "W" + std::to_string(streak);
        if (left - length(names) < 2 * names) {
            labels.pop_back();
            ++left; // the gap before the streak is free too
        } else {
            left -= length(names);
        }
    }
    // At most two teammates. Give any space an already-short name leaves to its partner.
    const int cap = std::max(0, names == 2 ? std::max(left / 2, left - std::min(length(0), length(1))) : left);
    for (int i = 0; i < names; ++i) {
        auto &s = labels[i].first;
        s.resize(Bytes(s.data(), s.size(), static_cast<size_t>(cap)));
        if (!s.empty() && s.back() == ' ') s.pop_back();
    }
    return kSmallCharWidth;
}

std::vector<HudPanel> HudPanels(int width, int height) {
    using namespace recomp::text;
    std::vector<HudPanel> panels;
    // A font dot is a pixel of a 224-line picture (its shorter side: a picture turned upright is 224 across)
    const float d = static_cast<float>(std::max((std::min(width, height) + 112) / 224, 1));
    const int pad = static_cast<int>(3 * d);
    for (const cps2recomp::HudLine &line : cps2recomp::Hud()) {
        if (line.text.empty()) {
            continue;
        }
        // (a whole line in the player's language, where a table has it: port/i18n.h)
        const char *text = recomp::Tr(line.text.c_str());
        HudPanel panel;
        panel.pointMarker = line.pointMarker;
        panel.width = static_cast<int>(TextWidth(text, d)) + 2 * pad;
        panel.height = static_cast<int>(8 * d) + 2 * pad;
        const int at = static_cast<int>(line.x * static_cast<float>(width));
        panel.x = line.align < 0 ? at : line.align > 0 ? at - panel.width : at - panel.width / 2;
        panel.y = static_cast<int>(line.y * static_cast<float>(height));
        panel.x = std::clamp(panel.x, 0, std::max(width - panel.width, 0));
        panel.y = std::clamp(panel.y, 0, std::max(height - panel.height, 0));
        if (panel.width > width || panel.height > height) {
            continue;
        }
        panel.pixels.assign(static_cast<size_t>(panel.width) * panel.height, kPanelColour);
        const Canvas canvas{panel.pixels.data(), panel.width, panel.height};
        canvas.Text(static_cast<float>(pad), static_cast<float>(pad), d, 0, {line.r, line.g, line.b, 255}, text);
        panels.push_back(std::move(panel));
    }
    return panels;
}

void DrawHud(uint32_t *pixels, int width, int height, std::vector<SDL_Rect> *panels, unsigned parts, const HudOpacity *opacity) {
    // The boxes first, so that the text is over them
    const recomp::text::Canvas canvas{pixels, width, height};
    for (const cps2recomp::HudBox &box : parts & kHudBoxes ? cps2recomp::Boxes() : std::vector<cps2recomp::HudBox>{}) {
        if (!(parts & (box.kind == cps2recomp::kHudDrawn ? kHudDrawnBoxes : kHudHitBoxes))) {
            continue;
        }
        const float x = static_cast<float>(box.x), y = static_cast<float>(box.y);
        const float w = static_cast<float>(box.width), h = static_cast<float>(box.height);
        // (the overlay opacity: the ink's share of each box's own)
        const auto faded = [&](unsigned a) { return static_cast<uint8_t>(opacity ? a * opacity->ink / 255 : a); };
        if (box.x >= width || box.y >= height || box.x + box.width <= 0 || box.y + box.height <= 0) {
            continue;
        }
        if (box.round) {
            // (row by row, the ellipse's span on each)
            const float rx = w / 2, ry = h / 2, cx = x + rx;
            for (int row = 0; row < box.height; row++) {
                const float dy = (static_cast<float>(row) + 0.5f - ry) / ry;
                if (dy * dy >= 1.0f) {
                    continue;
                }
                const float half = rx * std::sqrt(1.0f - dy * dy);
                const float from = std::round(cx - half), to = std::round(cx + half);
                if (to > from) {
                    canvas.Fill(from, y + static_cast<float>(row), to - from, 1, {box.r, box.g, box.b, faded(box.fill)});
                }
            }
            continue;
        }
        canvas.Fill(x, y, w, h, {box.r, box.g, box.b, faded(box.fill)});
        if (box.fill == 255) {
            continue;
        }
        const recomp::text::Color line{box.r, box.g, box.b, faded(255)};
        canvas.Fill(x, y, w, 1, line);
        canvas.Fill(x, y + h - 1, w, 1, line);
        canvas.Fill(x, y, 1, h, line);
        canvas.Fill(x + w - 1, y, 1, h, line);
    }
    for (const HudPanel &panel : parts & kHudText ? HudPanels(width, height) : std::vector<HudPanel>{}) {
        if (panels) {
            panels->push_back({panel.x, panel.y, panel.width, panel.height});
        }
        if (opacity) {
            canvas.Fill(panel.x, panel.y, panel.width, panel.height, {20, 22, 30, opacity->panel});
            for (int y = 0; y < panel.height; ++y) {
                const uint32_t *glyph = panel.pixels.data() + static_cast<size_t>(y) * panel.width;
                uint32_t *row = pixels + static_cast<size_t>(panel.y + y) * width + panel.x;
                const unsigned alpha = opacity->ink;
                for (int x = 0; x < panel.width; ++x) {
                    if (glyph[x] == kPanelColour) continue;
                    const auto channel = [&](unsigned shift) {
                        return ((((row[x] >> shift) & 255) * (255 - alpha) + ((glyph[x] >> shift) & 255) * alpha) / 255) << shift;
                    };
                    row[x] = 0xff000000u | channel(0) | channel(8) | channel(16);
                }
            }
            continue;
        }
        for (int row = 0; row < panel.height; row++) {
            std::copy_n(&panel.pixels[static_cast<size_t>(row) * panel.width], panel.width,
                        pixels + static_cast<size_t>(panel.y + row) * width + panel.x);
        }
    }
}

} // namespace port
