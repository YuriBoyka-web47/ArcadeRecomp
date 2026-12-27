/* Neo Geo style menus shared by the library frontend (gui.cpp) and the in-game menu (present.cpp).
 *
 * Pages of rows, operated with a gamepad or the keyboard only and drawn with Dear ImGui's draw lists in
 * Press Start 2P (SIL OFL, third_party/fonts) at integer multiples of 8 px: white text with a shadow, red and
 * yellow accents, the selected row highlighted with a cursor triangle like the Neo Geo's system menus.
 *   Up/Down select   Left/Right change a value   A/Enter open, choose or change   B/Backspace/Esc back
 *   On rows without a value to change, Right opens a page and Left goes back.
 *   LB/RB, PageUp/PageDown jump a page   X/Tab, Y/F2, Start: page-specific (on_key)
 * Held directions repeat. Rows are rebuilt from the current state when drawn. */
#pragma once
#include "imgui.h"
#include <SDL.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace neoui {

enum Key { K_UP = 1, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_BACK, K_PGUP, K_PGDN, K_X, K_Y, K_START,
           K_SELECT, K_LT, K_RT };
enum RowKind { ROW_ACTION, ROW_CHOICE, ROW_NUMBER, ROW_PAGE, ROW_HEADER, ROW_INFO };

struct Row {
    RowKind kind = ROW_ACTION;
    std::string label, desc;
    std::function<std::string()> value;        /* shown value (choices, numbers, pages, info) */
    std::function<void(int)> change;           /* Left/Right (-1/+1); OK on a choice = +1; on a page row
                                                  Left/Right step its value and OK opens the page */
    std::function<void()> activate;            /* OK on actions and pages */
    bool enabled = true;
    ImU32 value_col = 0;                       /* 0 = default colour */
    std::shared_ptr<std::vector<std::string>> names;   /* a choice: all its values, and which it is now */
    std::function<int()> index;
};

struct Page {
    std::string title;
    std::function<std::vector<Row>()> build;
    std::function<bool(int key, int sel)> on_key;   /* page-specific keys; true = handled */
    std::string help;                               /* button help; empty = default */
    std::function<std::string()> subtitle;          /* right side of the title line */
    int sel = -1, top = 0, visible = 1;
    /* draw_page: how far the view is moved, the row it last followed, and the categories of a long page */
    float scroll = 0;
    bool drag = false;
    int seen = -2, tab = -1, tabs = 0, tab_step = 0, tab_first = 0, tab_end = 0;
};

const ImU32 COL_WHITE = IM_COL32(255, 255, 255, 255), COL_YELLOW = IM_COL32(255, 214, 0, 255),
            COL_RED = IM_COL32(228, 32, 32, 255), COL_DARKRED = IM_COL32(120, 0, 0, 255),
            COL_CYAN = IM_COL32(120, 210, 255, 255), COL_GREEN = IM_COL32(110, 230, 110, 255),
            COL_ORANGE = IM_COL32(255, 170, 60, 255), COL_GREY = IM_COL32(150, 150, 150, 255),
            COL_SHADOW = IM_COL32(0, 0, 0, 255);

struct Style {
    std::string brand = "NEO-GEO";             /* the first line's first word, in red */
    std::string heading;                       /* after it in the first line */
    std::string status;                        /* line above the button help (empty: none) */
    int background_alpha = 191;                /* black behind the menu (191 = 75 %) */
    bool fit_width = false;                    /* background only as wide as the text plus a margin */
    int max_cols = 44;                         /* text columns (8x8 characters) */
    int text_size = 2;                         /* 0 small, 1 medium, 2 large: lines that fit the height (450/360/270) */
    ImVec2 scale_ref = ImVec2(0, 0);           /* area the pixel scale is taken from (0 = the menu area): the
                                                  window, so a box inside it gets the library's text size */
    std::string help = "A:OK  B:BACK  <>:CHANGE  SEL+START:EXIT";   /* default button help */
    bool inside = false;                       /* draw_page: the right part of draw_game's card */
};

/* the menu over a game (draw_game): its categories at the left, each a first page, and the commands at its top */
struct Tab {
    std::string name;
    std::function<std::vector<Row>()> build;
};
struct Command {
    std::string label, desc;
    std::function<void(int)> run;              /* chosen: 0; a stepper: -1 and +1 */
    std::function<std::string()> value;        /* a stepper's: what it shows */
    bool primary = false, twice = false;       /* the filled one; asked a second time (what is played is lost) */
};

class Menu {
public:
    std::vector<Tab> tabs;                     /* set (with commands): the menu over a game */
    std::vector<Command> commands;
    void show_tab(int tab);                    /* its page in place of all that is open */
    std::vector<Page> pages;
    std::function<void()> on_close;            /* Back on the first page */

    void push(const std::string &title, std::function<std::vector<Row>()> build,
              std::function<bool(int, int)> on_key = nullptr, const std::string &help = "",
              std::function<std::string()> subtitle = nullptr);
    void pop();
    void clear() { pages.clear(); }
    bool empty() const { return pages.empty(); }
    void input(int key);
    bool key_event(const SDL_Event *e);        /* keyboard -> input(); true if the key was a menu key.
                                                  While capturing, gamepad events must be passed here too. */
    void poll(const std::vector<SDL_GameController *> &pads);   /* gamepads, with repeat */
    void ignore_held();                        /* buttons held right now must not act */
    void say(const std::string &text, Uint32 ms = 4000);
    /* waits for the next key, gamepad button or trigger and hands every such event to f until it returns true
       (input assignment); ends without a result after ms. Menu keys do nothing meanwhile. */
    void capture(std::function<bool(const SDL_Event *)> f, Uint32 ms = 5000);
    bool capturing() const { return (bool)capture_; }
    int capture_seconds_left() const;
    void draw(ImDrawList *dl, ImVec2 pos, ImVec2 size, const Style &style, Uint32 *redraw_in_ms = nullptr);
    /* ArcadeRecomp: the same page in the Arcade Launcher look (arcade_look.h), with the mouse; s = the scale */
    void draw_modern(ImDrawList *dl, ImVec2 pos, ImVec2 size, const Style &style, float s, Uint32 *redraw_in_ms = nullptr);
    /* ... and as a page of the launcher itself, in the design of its Settings page */
    void draw_page(ImDrawList *dl, ImVec2 pos, ImVec2 size, const Style &style, float s, Uint32 *redraw_in_ms = nullptr);
    /* ... and as the menu over a game: the same layout as the CPS games' (cps2recomp/recomp-common/menu_page.inc),
       in which a change of a size or colour here belongs as well. pos, size: the window */
    void draw_game(ImDrawList *dl, ImVec2 pos, ImVec2 size, const Style &style, Uint32 *redraw_in_ms = nullptr);
    bool note(std::string *text) const;        /* the message of say(), while it is shown */
    Uint32 revision() const { return revision_; }
    /* ArcadeRecomp: what the player did, counted: menu keys (and clicks that count as one), rows chosen, values changed.
       The launcher's sounds go by it (gui.cpp, menu_sounds) */
    struct Did { Uint32 keys = 0, chosen = 0, changed = 0; };
    const Did &did() const { return did_; }
    int selected() const { return pages.empty() ? -1 : pages.back().sel; }

private:
    enum { ROWS, RAIL, BAR };                  /* where the keys are, in the menu over a game */
    int zone_ = ROWS, tab_ = 0, bar_at_ = 0, armed_ = -1;
    std::vector<int> tab_sel_;                 /* the row each category was left on */
    void run_command(int i, int d);
    struct PadState { bool up, down, left, right, a, b, x, y, lb, rb, start, select, lt, rt; };
    PadState prev_{};
    int rep_dir_ = 0;
    Uint32 rep_next_ = 0;
    std::function<bool(const SDL_Event *)> capture_;
    Uint32 capture_until_ = 0;
    std::string note_;
    Uint32 note_until_ = 0, note_since_ = 0;
    Uint32 revision_ = 0;
    Did did_;
    /* marquee: when the page or the selected row last changed */
    size_t seen_depth_ = 0;
    int seen_sel_ = -2;
    std::string seen_title_;
    Uint32 sel_since_ = 0;
};

/* integer pixel scale the menus use for a text size (0-2) in an area of size ref */
float pixel_scale(int text_size, ImVec2 ref);

/* fonts and helpers */
void load_font(const std::string &exe_dir);
ImFont *font();
void text(ImDrawList *dl, float x, float y, float size, ImU32 col, const std::string &t, float k);
std::string upper(std::string s);
std::string trim(const std::string &s);
std::string fit(const std::string &s, int chars);

Row action(const std::string &label, std::function<void()> f, const std::string &desc = "", bool enabled = true);
Row page_row(const std::string &label, std::function<void()> open, const std::string &desc = "", bool enabled = true,
             std::function<std::string()> value = nullptr);
Row choice(const std::string &label, std::vector<std::string> names, std::function<int()> get,
           std::function<void(int)> set, const std::string &desc = "");
Row number(const std::string &label, std::function<std::string()> value, std::function<void(int)> change,
           const std::string &desc = "");
Row header(const std::string &label);
Row info(const std::string &label, const std::string &value);

} // namespace neoui
