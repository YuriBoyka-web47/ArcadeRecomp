// SPDX-License-Identifier: GPL-3.0-only
// ArcadeRecomp's own look of the tabbed menu (Menu::DrawPage), included by menu.cpp: the launcher's Settings page, over the
// game. The game's name and the commands at the top, the tabs as categories at the left, the rows with their switches and
// choices, what the row chosen does under them. Neo Geo games have the same (neogeo-launcher/src/neoui.cpp, Menu::draw_game): a change of
// a size or colour here belongs there as well. For the window look with a smooth font; the CRT look and the dot font keep
// DrawTabbed's own.

void Menu::DrawPage(uint32_t *pixels, int width, int height) const {
    m_hits.clear();
    const Canvas canvas{pixels, width, height};
    const Look look = WindowLook(width, height);
    const float u = std::max(std::min(height / 720.0f, width / 860.0f), 0.5f);
    const Type type{canvas, m_font}, bold{canvas, m_font->Bold()};
    const auto dot = [u](float size) { return std::max(size * u * 0.88f, 9.5f) / 10; }; // (a font's size; a capital is 0.7 of it)
    const auto middle = [](float y, float h, float d) { return std::round(y + (h - 7 * d) / 2); };
    const float hair = std::max(1.0f, std::round(u)), title = dot(22), head = dot(18), body = dot(16), strong = dot(14), small = dot(13.5f);
    const Color rail = look.strip, active = look.focusFill, field{8, 16, 12, 255}, white{255, 255, 255, 255};

    // Docked at the left, from top to bottom, all edges straight; on a wide screen the game stays in sight beside it
    const float pw = std::round(std::min(static_cast<float>(width), 960 * u)), ph = static_cast<float>(height), px = 0, py = 0;
    canvas.Fill(0, 0, static_cast<float>(width), static_cast<float>(height), look.shade);
    canvas.Fill(px, py, pw, ph, look.panel);
    canvas.Fill(px + pw, py, hair, ph, look.line);

    // One of the page's buttons: label, plain or filled, with a ring when it is chosen
    const auto button = [&](int index, float x, float y, float w, float h, const std::string &label, bool primary) {
        const bool focused = m_zone == kZoneBar && m_barAt == index, armed = m_armed == index;
        const float ring = std::max(1.0f, std::round((focused ? 2 : 1) * u));
        canvas.Fill(x, y, w, h, focused ? (primary ? white : look.accent) : primary ? look.accent : look.line);
        canvas.Fill(x + ring, y + ring, w - 2 * ring, h - 2 * ring, armed ? look.dangerFill : primary ? look.accent : focused ? active : rail);
        bold.Draw(std::round(x + (w - bold.Width(label, strong)) / 2), middle(y, h, strong), strong, armed ? white : primary ? look.onAccent : look.textColor, label);
        m_hits.push_back({kHitBar, index, x, y, w, h});
    };

    // The top: the game's name, and under it the commands as one bar, without gaps
    const float barH = std::round(58 * u), itemH = std::round(44 * u), itemY = py + barH + hair, bottom = py + ph;
    const float railW = m_tabsShown.empty() ? 0 : std::round(180 * u), side = px + railW + (railW > 0 ? hair : 0);
    float parts_ = 0, reached = 0;
    for (size_t i = 1; i < m_bar.size(); i++) {
        parts_ += m_bar[i].kind == kRowSlot ? 1.4f : 1.0f;
    }
    for (int i = 1; i < static_cast<int>(m_bar.size()); i++) {
        const BarItem &item = m_bar[static_cast<size_t>(i)];
        std::string label;
        switch (item.kind) {
        case kRowResume: label = Tr("Resume"); break;
        case kRowSave: label = Tr("Save"); break;
        case kRowLoad: label = Tr("Load"); break;
        case kRowSlot: label = std::string(Tr("Slot")) + " " + std::to_string(m_slot); break;
        case kRowReset: label = Tr("Reset"); break;
        case kRowQuit: label = Tr("Quit"); break;
        case kRowMute: label = Tr(m_config.muted() ? "Sound off" : "Sound on"); break;
        case kRowSpeed: label = std::string(Tr("Speed")) + " " + Tr(m_config.speeds[static_cast<size_t>(m_speed)]); break;
        case kRowAction: label = Tr(m_first[item.index].title); break;
        default: break;
        }
        const bool slot = item.kind == kRowSlot, primary = item.kind == kRowResume, focused = m_zone == kZoneBar && m_barAt == i, armed = m_armed == i;
        const float x = side + std::round((px + pw - side) * reached / parts_);
        reached += slot ? 1.4f : 1.0f;
        const float w = side + std::round((px + pw - side) * reached / parts_) - x;
        canvas.Fill(x, itemY, w, itemH, armed ? look.dangerFill : primary ? look.accent : focused && (!slot || m_slotEdit) ? active : slot ? field : rail);
        if (i > 1) {
            canvas.Fill(x, itemY, hair, itemH, look.line);
        }
        if (focused) {
            canvas.Fill(x, itemY + itemH - std::round(3 * u), w, std::round(3 * u), primary || armed ? white : look.accent);
        }
        const std::string fit = bold.Fit(label, strong, w - (slot ? 44 : 12) * u);
        bold.Draw(std::round(x + (w - bold.Width(fit, strong)) / 2), middle(itemY, itemH, strong), strong, armed ? white : primary ? look.onAccent : look.textColor, fit);
        m_hits.push_back({kHitBar, i, x, itemY, w, itemH});
        if (slot) {
            const Color ink = focused && m_slotEdit ? look.accent : look.dim;
            bold.Draw(x + 14 * u, middle(itemY, itemH, strong), strong, ink, "<");
            bold.Draw(x + w - 14 * u - bold.Width(">", strong), middle(itemY, itemH, strong), strong, ink, ">");
            m_hits.push_back({kHitSlotPrev, i, x, itemY, 32 * u, itemH});
            m_hits.push_back({kHitSlotNext, i, x + w - 32 * u, itemY, 32 * u, itemH});
        }
    }
    canvas.Fill(side, itemY + itemH, px + pw - side, hair, look.line);
    bold.Draw(side + 20 * u, middle(py, barH, title), title, look.textColor, bold.Fit(m_config.title.empty() ? Tr("Menu") : m_config.title, title, px + pw - side - 40 * u));

    // The categories
    const float top = itemY + itemH + hair;
    canvas.Fill(px, py + barH, pw, hair, look.line);
    if (railW > 0) {
        canvas.Fill(px, py, railW, barH, rail);
        canvas.Fill(px, itemY, railW, bottom - itemY, rail);
        canvas.Fill(px + railW, py, hair, ph, look.line);
        canvas.Fill(px + std::round(18 * u), std::round(py + 20 * u), std::round(3 * u), barH - std::round(40 * u), look.accent);
        bold.Draw(px + 31 * u, middle(py, barH, body), body, look.textColor, Tr("Paused"));
        const float step = std::floor(std::min(45 * u, (bottom - itemY) / m_tabsShown.size())), h = step;
        for (size_t i = 0; i < m_tabsShown.size(); i++) {
            const MenuTab &tab = m_config.tabs[static_cast<size_t>(m_tabsShown[i])];
            const bool shown = static_cast<int>(i) == m_tab;
            const float x = px, y = itemY + i * step, w = railW;
            if (shown) {
                canvas.Fill(x, y, w, h, active);
            }
            canvas.Fill(x, y + h - hair, w, hair, look.line);
            if (shown) {
                canvas.Fill(x, y, std::round((m_zone == kZoneTabs ? 6 : 3) * u), h, look.accent);
            }
            int changes = 0;
            for (size_t f = 0; f < m_config.features.size(); f++) {
                const std::string &category = m_config.features[f].category;
                bool in = false;
                for (const std::string &page : tab.pages) {
                    in = in || category == page || Parent(category) == page || Parent(Parent(category)) == page;
                }
                changes += in && Changed(f);
            }
            float room = w - 30 * u;
            if (changes) {
                const std::string count = std::to_string(changes);
                const float cw = std::max(type.Width(count, small) + 12 * u, 22 * u), ch = 20 * u, cx = x + w - cw - 8 * u, cy = std::round(y + (h - ch) / 2);
                canvas.Fill(cx, cy, cw, ch, shown ? rail : active);
                type.Draw(std::round(cx + (cw - type.Width(count, small)) / 2), middle(cy, ch, small), small, look.textColor, count);
                room -= cw;
            }
            const Type &hand = shown ? bold : type;
            hand.Draw(x + 18 * u, middle(y, h, body), body, shown ? look.textColor : look.dim, hand.Fit(Tr(tab.name), body, room));
            m_hits.push_back({kHitTab, static_cast<int>(i), x, y, w, step});
        }
    }

    // What the thing chosen is
    const float cx = side + 20 * u, cw = px + pw - side - 48 * u;
    std::string chosenTitle, value, said;
    int valueKind = kValuePlain;
    const std::string tabName = m_tabsShown.empty() ? "" : Tr(m_config.tabs[static_cast<size_t>(Tab())].name);
    if (m_zone == kZoneBar && !m_bar.empty()) {
        const BarItem &item = m_bar[static_cast<size_t>(std::clamp(m_barAt, 0, static_cast<int>(m_bar.size()) - 1))];
        Describe({item.kind, item.index, ""}, chosenTitle, value, valueKind, said);
        if (item.kind == kRowSlot) {
            said = m_slotEdit ? Tr("Left/Right: the slot before or the next. Any other button: done.")
                              : i18n::TrFormat("The slot Save state and Load state use. {}, then Left/Right: another.", {Tr(m_config.confirmName)});
        } else if (item.kind == kRowBack) {
            said = Tr("Back to the page before.");
        }
    } else if (m_zone == kZoneRows && !m_rows.empty()) {
        const Row &row = m_rows[static_cast<size_t>(std::clamp(m_selected, 0, static_cast<int>(m_rows.size()) - 1))];
        Describe(row, chosenTitle, value, valueKind, said);
        if (row.kind == kRowFeature && !m_config.features[row.index].choices.empty() && Changed(row.index)) {
            const std::vector<std::string> &names = m_config.features[row.index].choices;
            const int first = FeatureDefault(row.index);
            if (first >= 0 && first < static_cast<int>(names.size())) {
                std::string word = Tr("default");
                word[0] = static_cast<char>(toupper(static_cast<unsigned char>(word[0])));
                said += (said.empty() ? "" : " ") + word + ": " + Tr(names[static_cast<size_t>(first)]) + ".";
            }
        }
    }
    const bool noted = !m_note.empty();
    if (noted) {
        said = Tr(m_note);
    }
    const std::vector<std::string> lines = type.Wrap(said, small, cw);
    const float lineH = 19 * u, hintY = std::round(bottom - 34 * u);
    const float footY = std::round(hintY - 12 * u - std::clamp<float>(static_cast<float>(lines.size()), 3, 6) * lineH);

    // The page's heading, and Back on a page under another
    std::string path = tabName;
    if (m_confirm) {
        path = Tr("Reset all options: are you sure?");
    } else if (!m_page.empty()) {
        path = Tr(m_page);
        for (std::string at = Parent(m_page); !at.empty() && !InTab(at); at = Parent(at)) {
            path = std::string(Tr(at)) + " / " + path;
        }
        path = tabName.empty() ? path : tabName + " / " + path;
    }
    const float headH = 56 * u;
    if (!m_page.empty() && !m_bar.empty() && m_bar.front().kind == kRowBack) {
        const std::string back = Tr("Back");
        const float w = std::round(bold.Width(back, strong) + 32 * u);
        button(0, cx + cw - w, std::round(top + 11 * u), w, std::round(34 * u), back, false);
    }
    bold.Draw(cx, middle(top, headH, head), head, m_confirm ? look.danger : look.textColor, bold.Fit(path, head, cw - 110 * u));

    // The rows, in a window of their own: moved by the wheel, or as far as the row chosen needs
    const float listTop = std::round(top + headH), listH = std::floor(footY - 6 * u - listTop), rowH = std::round(44 * u), groupH = std::round(42 * u);
    const int count = static_cast<int>(m_rows.size());
    const auto headed = [&](int i) {
        const std::string &heading = m_rows[static_cast<size_t>(i)].heading;
        return !heading.empty() && !(i == 0 && tabName == Tr(heading));
    };
    float total = 0, chosenTop = 0;
    for (int i = 0; i < count; i++) {
        const float from = total;
        total += (headed(i) ? groupH : 0) + rowH;
        if (i == m_selected) {
            chosenTop = i == 0 ? 0 : from;
        }
    }
    const std::string page = std::to_string(m_tab) + "|" + m_page + (m_confirm ? "?" : "");
    if (page != m_scrollKey) {
        m_scrollKey = page;
        m_scroll = 0;
        m_seenRow = -1;
    }
    if (m_seenRow != m_selected) {
        m_seenRow = m_selected;
        const float under = chosenTop + rowH + (m_selected >= 0 && m_selected < count && headed(m_selected) ? groupH : 0);
        m_scroll = std::min(m_scroll, chosenTop / u);
        m_scroll = std::max(m_scroll, (under - listH) / u);
    }
    m_scroll = std::clamp(m_scroll, 0.0f, std::max(0.0f, (total - listH) / u)); // (in units, so that it stays when the size changes)
    if (listH < rowH) {
        return;
    }
    const Canvas list{pixels + static_cast<size_t>(listTop) * width, width, static_cast<int>(listH)};
    const Type plain{list, m_font}, heavy{list, m_font->Bold()};
    const auto hit = [&](int what, int index, float x, float y, float w, float h) {
        const float from = std::max(y, 0.0f), to = std::min(y + h, listH);
        if (to > from) {
            m_hits.push_back({what, index, x, listTop + from, w, to - from});
        }
    };
    float y = -std::round(m_scroll * u);
    for (int i = 0; i < count; i++) {
        const Row &row = m_rows[static_cast<size_t>(i)];
        if (headed(i)) {
            if (y + groupH > 0 && y < listH) {
                list.Fill(cx, std::round(y + 15 * u), std::round(3 * u), std::round(16 * u), look.accent);
                heavy.Draw(cx + 12 * u, middle(y + 2 * u, groupH, strong), strong, look.textColor, Tr(row.heading));
            }
            y += groupH;
        }
        const float at = y;
        y += rowH;
        if (at + rowH <= 0 || at >= listH) {
            continue;
        }
        const bool selected = i == m_selected && m_zone == kZoneRows;
        if (selected) {
            list.Fill(cx, at, cw, rowH - hair, rail);
            list.Fill(cx, std::round(at + 5 * u), std::round(3 * u), rowH - std::round(10 * u) - hair, look.accent);
        }
        list.Fill(cx, at + rowH - hair, cw, hair, look.line);
        hit(kHitRow, i, cx, at, cw, rowH);
        std::string name, shown, unused;
        int kind = kValuePlain;
        Describe(row, name, shown, kind, unused);
        const bool feature = row.kind == kRowFeature, changed = feature && Changed(row.index);
        const std::vector<std::string> *names = feature ? &m_config.features[row.index].choices : nullptr;
        const int now = feature && m_config.value ? m_config.value(row.index) : 0;
        const float edge = cx + cw - 14 * u;
        float left = edge;
        if ((feature && names->empty()) || row.kind == kRowMute) {
            const bool on = feature ? now != 0 : m_config.muted();
            const float w = std::round(40 * u), h = std::round(20 * u), x = edge - w, sy = std::round(at + (rowH - h) / 2), knob = h - std::round(6 * u);
            list.Fill(x, sy, w, h, on ? look.accent : active);
            list.Fill(on ? x + w - knob - std::round(3 * u) : x + std::round(3 * u), sy + std::round(3 * u), knob, knob, on ? white : look.dim);
            const std::string word = Tr(on ? "On" : "Off");
            left = x - 10 * u - heavy.Width(word, small);
            heavy.Draw(left, middle(at, rowH, small), small, on ? look.textColor : look.dim, word);
            hit(kHitNext, i, left - 8 * u, at, edge - left + 14 * u, rowH);
        } else if (feature || row.kind == kRowSpeed || row.kind == kRowSlot || row.kind == kRowFavourites) {
            // (which choices there are to go to; none: a value only shown)
            int offers = feature ? 0 : 2;
            for (int c = 0; feature && c < static_cast<int>(names->size()); c++) {
                offers += c == now || !m_config.offered || m_config.offered(row.index, c);
            }
            const float boxH = std::round(30 * u), by = std::round(at + (rowH - hair - boxH) / 2);
            float parts = 0;
            const bool few = feature && !Favourites(row.index) && names->size() <= 3 && offers == static_cast<int>(names->size()) && offers > 1;
            for (size_t c = 0; few && c < names->size(); c++) {
                parts = std::max(parts, heavy.Width(Tr((*names)[c]), small) + 24 * u);
            }
            if (few && parts <= 100 * u) {
                parts = std::round(std::max(parts, 62 * u));
                left = edge - parts * names->size();
                list.Fill(left, by, parts * names->size(), boxH, field);
                for (int c = 0; c < static_cast<int>(names->size()); c++) {
                    const float x = left + c * parts;
                    const std::string word = Tr((*names)[static_cast<size_t>(c)]);
                    if (c == now) {
                        list.Fill(x + 2 * u, by + 2 * u, parts - 4 * u, boxH - 4 * u, look.accent);
                    }
                    heavy.Draw(std::round(x + (parts - heavy.Width(word, small)) / 2), middle(by, boxH, small), small, c == now ? look.onAccent : look.textColor, word);
                    hit(kHitSegment, i * 16 + c, x, at, parts, rowH);
                }
            } else if (offers < 2) {
                shown = plain.Fit(shown, small, cw * 0.5f);
                left = edge - plain.Width(shown, small);
                plain.Draw(left, middle(at, rowH, small), small, look.dim, shown);
            } else {
                const float w = std::round(std::clamp(heavy.Width(shown, small) + 72 * u, 214 * u, cw * 0.55f));
                left = edge - w;
                list.Fill(left, by, w, boxH, field);
                shown = heavy.Fit(shown, small, w - 60 * u);
                heavy.Draw(std::round(left + (w - heavy.Width(shown, small)) / 2), middle(by, boxH, small), small, look.textColor, shown);
                heavy.Draw(left + 12 * u, middle(by, boxH, small), small, selected ? look.accent : look.dim, "<");
                heavy.Draw(edge - 12 * u - heavy.Width(">", small), middle(by, boxH, small), small, selected ? look.accent : look.dim, ">");
                hit(kHitPrev, i, left, at, 34 * u, rowH);
                hit(kHitNext, i, edge - 34 * u, at, 34 * u, rowH);
            }
        } else if (row.kind == kRowPage) {
            const float arrow = plain.Width(">", body);
            plain.Draw(edge - arrow, middle(at, rowH, body), body, look.dim, ">");
            left = edge - arrow;
            if (const int changes = PageChanges(row.page)) {
                const std::string word = i18n::TrFormat("{} changed", {std::to_string(changes)});
                left -= 14 * u + plain.Width(word, small);
                plain.Draw(left, middle(at, rowH, small), small, look.dim, word);
            }
        } else if (!shown.empty()) {
            shown = plain.Fit(shown, small, cw * 0.5f);
            left = edge - plain.Width(shown, small);
            plain.Draw(left, middle(at, rowH, small), small, look.dim, shown);
        }
        if (const std::string key = feature && m_config.hotkey ? m_config.hotkey(row.index) : ""; !key.empty()) {
            const float w = plain.Width(key, small) + 14 * u, h = 22 * u, ky = std::round(at + (rowH - h) / 2);
            left -= 12 * u + w;
            list.Fill(left, ky, w, h, active);
            plain.Draw(left + 7 * u, middle(ky, h, small), small, look.dim, key);
        }
        const bool danger = row.kind == kRowResetOptions || row.kind == kRowQuit || row.kind == kRowYes || row.kind == kRowRestart || row.kind == kRowShutdown;
        const Type &hand = selected ? heavy : plain;
        const std::string fit = hand.Fit(name, body, left - cx - 36 * u);
        hand.Draw(cx + 14 * u, middle(at, rowH, body), body, danger ? look.danger : look.textColor, fit);
        if (changed) {
            list.Fill(std::round(cx + 22 * u + hand.Width(fit, body)), std::round(at + rowH / 2 - 3 * u), 6 * u, 6 * u, look.accent);
        }
    }
    if (total > listH) {
        const float x = cx + cw + 8 * u, w = std::round(5 * u), long_ = std::max(listH * listH / total, 30 * u);
        list.Fill(x, 0, w, listH, field);
        list.Fill(x, std::round((listH - long_) * m_scroll * u / (total - listH)), w, long_, look.dim);
        m_hits.push_back({kHitTrack, static_cast<int>((total - listH) / u), x - 6 * u, listTop, w + 14 * u, listH});
    }

    // Under them: what the row does, and the buttons
    canvas.Fill(cx, footY, cw, hair, look.line);
    for (size_t l = 0; l < lines.size() && l < 6; l++) {
        type.Draw(cx, std::round(footY + 13 * u + l * lineH), small, noted ? look.textColor : look.dim, lines[l]);
    }
    std::string hint = i18n::TrFormat("{}: category     {}: select     {}: back", {Tr(m_config.tabsName), Tr(m_config.confirmName), Tr(m_config.backName)});
    if (m_config.hotkey && m_zone == kZoneRows && m_selected >= 0 && m_selected < count && m_rows[static_cast<size_t>(m_selected)].kind == kRowFeature) {
        hint += "     " + i18n::TrFormat("{}: hotkey", {Tr(m_config.hotkeyName)});
    }
    const std::string legend = Tr("changed");
    const float legendW = type.Width(legend, small);
    type.Draw(cx, middle(hintY, 28 * u, small), small, look.dim, type.Fit(hint, small, cw - legendW - 30 * u));
    canvas.Fill(cx + cw - legendW - 13 * u, std::round(hintY + 11 * u), 6 * u, 6 * u, look.accent);
    type.Draw(cx + cw - legendW, middle(hintY, 28 * u, small), small, look.dim, legend);

    // Asking for a hotkey: a box over the rest
    if (m_listen >= 0 && static_cast<size_t>(m_listen) < m_config.features.size()) {
        canvas.Fill(px, py, pw, ph, Color{4, 8, 6, 200});
        const std::string asked = i18n::TrFormat("Press a key or button for {}", {Tr(m_config.features[static_cast<size_t>(m_listen)].title)});
        const std::string how = Tr("Esc: cancel   Backspace: no hotkey"), note = Tr(m_listenNote);
        const float bw = std::min(pw - 40 * u, std::max(bold.Width(asked, head), type.Width(how, small)) + 72 * u), bh = (note.empty() ? 108 : 134) * u;
        const float bx = std::round(px + (pw - bw) / 2);
        float by = std::round(py + (ph - bh) / 2);
        canvas.Fill(bx - hair, by - hair, bw + 2 * hair, bh + 2 * hair, look.line);
        canvas.Fill(bx, by, bw, bh, look.panel);
        canvas.Fill(bx, by + 10 * u, std::round(3 * u), bh - 20 * u, look.accent);
        const auto centred = [&](const Type &hand, float d, Color ink, const std::string &s) {
            const std::string fit = hand.Fit(s, d, bw - 40 * u);
            hand.Draw(std::round(bx + (bw - hand.Width(fit, d)) / 2), std::round(by), d, ink, fit);
        };
        by += 32 * u;
        centred(bold, head, look.textColor, asked);
        by += 34 * u;
        if (!note.empty()) {
            centred(type, small, look.danger, note);
            by += 26 * u;
        }
        centred(type, small, look.dim, how);
    }
}
