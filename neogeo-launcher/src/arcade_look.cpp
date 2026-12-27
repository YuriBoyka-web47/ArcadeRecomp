/* SPDX-License-Identifier: GPL-3.0-only
 * Arcade Launcher's look: see arcade_look.h */
#include "arcade_look.h"
#include "ag_machines.h"
#include "neoui.h"
#include "imgui_internal.h"   /* ShadeVertsLinearColorGradientKeepAlpha */

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <strings.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <wincodec.h>
#include <shobjidl.h>
#include <urlmon.h>
#include <SDL_syswm.h>
#endif

namespace arcade {

static ImFont *g_regular = nullptr, *g_semibold = nullptr;

static bool there(const std::string &p) { struct stat st; return stat(p.c_str(), &st) == 0; }

void load_fonts()
{
    ImGuiIO &io = ImGui::GetIO();
    std::string dir = "C:/Windows/Fonts";
    if (const char *w = getenv("WINDIR")) dir = std::string(w) + "/Fonts";
    const std::string reg = dir + "/segoeui.ttf", semi = dir + "/seguisb.ttf", bold = dir + "/segoeuib.ttf";
    if (there(reg)) g_regular = io.Fonts->AddFontFromFileTTF(reg.c_str(), 18.0f);
    if (there(semi)) g_semibold = io.Fonts->AddFontFromFileTTF(semi.c_str(), 18.0f);
    else if (there(bold)) g_semibold = io.Fonts->AddFontFromFileTTF(bold.c_str(), 18.0f);
    if (!g_regular) g_regular = neoui::font();
    if (!g_semibold) g_semibold = g_regular;
}
ImFont *regular() { return g_regular ? g_regular : neoui::font(); }
ImFont *semibold() { return g_semibold ? g_semibold : regular(); }

float scale(ImVec2 window, int text_size)
{
    static const float more[] = { 1.0f, 1.12f, 1.28f };   /* (a step bigger than at first: the user asked) */
    float s = std::min(window.x / 1180.0f, window.y / 700.0f);
    return std::clamp(s, 0.8f, 3.0f) * more[std::clamp(text_size, 0, 2)];
}

float text_w(ImFont *f, float size, const std::string &t)
{
    return f->CalcTextSizeA(size, FLT_MAX, 0.0f, t.c_str(), t.c_str() + t.size()).x;
}
float text_h(ImFont *f, float size) { return f->CalcTextSizeA(size, FLT_MAX, 0.0f, "Ag").y; }

std::string fit_end(ImFont *f, float size, const std::string &t, float max_w)
{
    if (max_w <= 0) return "";
    if (text_w(f, size, t) <= max_w) return t;
    std::string s = t;
    while (!s.empty()) {
        s.pop_back();
        while (!s.empty() && ((unsigned char)s.back() & 0xC0) == 0x80) s.pop_back();   /* whole UTF-8 characters */
        if (text_w(f, size, s + "...") <= max_w) return s + "...";
    }
    return "";
}
std::string fit_start(ImFont *f, float size, const std::string &t, float max_w)
{
    if (max_w <= 0) return "";
    if (text_w(f, size, t) <= max_w) return t;
    size_t i = 0;
    while (i < t.size()) {
        i++;
        while (i < t.size() && ((unsigned char)t[i] & 0xC0) == 0x80) i++;
        std::string s = "..." + t.substr(i);
        if (text_w(f, size, s) <= max_w) return s;
    }
    return "";
}

void text(ImDrawList *dl, ImFont *f, float size, float x, float y, ImU32 col, const std::string &t)
{
    dl->AddText(f, size, ImVec2(std::floor(x), std::floor(y)), col, t.c_str(), t.c_str() + t.size());
}

std::string nice(const std::string &label)
{
    bool has_lower = false, has_upper = false;
    for (unsigned char c : label) { has_lower |= islower(c) != 0; has_upper |= isupper(c) != 0; }
    if (has_lower || !has_upper) return label;
    if ((label.find('/') != std::string::npos && (label.find(':') != std::string::npos || label[0] == '/' || label[0] == '.')) || label.find('\\') != std::string::npos || label.find('_') != std::string::npos)
        return label;
    if (label.find(' ') == std::string::npos && label.find('-') != std::string::npos) return label;   /* a code */
    static const std::map<std::string, std::string> names = {
        { "CPS", "CPS" }, { "MSX", "MSX" }, { "OPENMSX", "openMSX" }, { "DOS", "DOS" }, { "PS1", "PS1" }, { "PS2", "PS2" }, { "PCSX2", "PCSX2" }, { "SNES", "SNES" }, { "GB", "GB" }, { "GBA", "GBA" }, { "32X", "32X" }, { "GW", "GW" }, { "MAME", "MAME" }, { "DOLPHIN", "Dolphin" }, { "WII", "Wii" }, { "GAMECUBE", "GameCube" }, { "PLAYSTATION", "PlayStation" }, { "PCSX", "PCSX" }, { "RMG", "RMG" }, { "MELONDS", "melonDS" }, { "DS", "DS" }, { "NES", "NES" }, { "SG", "SG" }, { "REARMED", "ReARMed" }, { "CD", "CD" }, { "MVS", "MVS" }, { "AES", "AES" }, { "USA", "USA" }, { "VRR", "VRR" },
        { "CRT", "CRT" }, { "UDP", "UDP" }, { "LAN", "LAN" }, { "ID", "ID" }, { "PC", "PC" }, { "ROM", "ROM" },
        { "ROMS", "ROMs" }, { "BIOS", "BIOS" }, { "DIP", "DIP" }, { "DIPS", "DIPs" }, { "HZ", "Hz" }, { "FPS", "FPS" },
        { "OK", "OK" }, { "NEO", "Neo" }, { "GEO", "Geo" }, { "CAPCOM", "Capcom" }, { "JAPAN", "Japan" },
        { "EUROPE", "Europe" }, { "UPNP", "UPnP" }, { "WINDOWS", "Windows" }, { "ESC", "Esc" }, { "ENTER", "Enter" },
        { "TAB", "Tab" }, { "LB", "LB" }, { "RB", "RB" }, { "LT", "LT" }, { "RT", "RT" }, { "SEL", "Select" },
        { "I", "I" }, { "II", "II" }, { "III", "III" }, { "IV", "IV" }, { "VI", "VI" }, { "P1", "P1" }, { "P2", "P2" }, { "X", "X" }, { "Y", "Y" },
        { "A", "A" }, { "B", "B" }, { "CPU", "CPU" }, { "ARH", "ARH" }, { "ARJ", "ARJ" }, { "F1", "F1" }, { "F2", "F2" }, { "VSYNC", "vsync" },
    };
    std::string out;
    bool sentence = true;
    size_t i = 0;
    while (i < label.size()) {
        unsigned char c = (unsigned char)label[i];
        if (!isalnum(c)) {
            out += (char)c;
            if (c == '.' || c == ':' || c == '?' || c == '!') sentence = true;
            i++;
            continue;
        }
        size_t j = i;
        while (j < label.size() && isalnum((unsigned char)label[j])) j++;
        std::string word = label.substr(i, j - i);
        if (j < label.size() && label[j] == '-' && word.size() == 3) {   /* a match code in a sentence (K7Q-M2X) stays as it is */
            size_t k = j + 1;
            while (k < label.size() && isalnum((unsigned char)label[k])) k++;
            const std::string both = word + label.substr(j + 1, k - j - 1);
            if (both.size() == 6 && both.find_first_of("0123456789") != std::string::npos) {
                out += label.substr(i, k - i);
                sentence = false;
                i = k;
                continue;
            }
        }
        auto it = names.find(word);
        bool single_letter_key = word.size() == 1 && ((j < label.size() && (label[j] == ':' || label[j] == '+')) || (i && label[i - 1] == '+'));   /* "A:OK", "A+B" */
        if (single_letter_key) out += word;
        else if (it != names.end() && (word.size() > 1 || word == "I")) out += it->second;
        else {
            for (auto &ch : word) ch = (char)tolower((unsigned char)ch);
            if (sentence) word[0] = (char)toupper((unsigned char)word[0]);
            out += word;
        }
        sentence = false;
        i = j;
    }
    return out;
}

std::string message(const std::string &text)
{
    int up = 0, low = 0;
    for (unsigned char ch : text) up += isupper(ch) != 0, low += islower(ch) != 0;
    return low > up ? text : nice(neoui::upper(text));
}

bool over(ImVec2 a, ImVec2 b)
{
    ImVec2 m = ImGui::GetIO().MousePos;
    return m.x >= a.x && m.x < b.x && m.y >= a.y && m.y < b.y;
}
bool clicked(ImVec2 a, ImVec2 b) { return ImGui::GetIO().MouseClicked[0] && over(a, b); }

ImU32 BG, BG_TOP, BAR, SURFACE, SURFACE_HI, TEXT, SECOND, THIRD, LINE, CONTROL, CONTROL_HOVER, CONTROL_ACTIVE,
      ACCENT, ACCENT_HOVER, ON_ACCENT, ACCENT_SOFT, HOT1, HOT2, DANGER, SUCCESS, WARN, ROW_LINE, FIELD, DISABLED;
static bool g_light = false;
bool light_theme() { return g_light; }
void set_theme(bool light)
{
    g_light = light;
    /* the library's jade and red (gui.cpp, draw_shell), so that what is drawn over a game looks like the launcher */
    if (!light) {
        BG = BG_TOP = IM_COL32(14, 23, 19, 255); BAR = SURFACE = IM_COL32(21, 34, 28, 255);
        SURFACE_HI = CONTROL_HOVER = CONTROL_ACTIVE = IM_COL32(42, 61, 52, 255);
        TEXT = IM_COL32(226, 235, 230, 255); SECOND = THIRD = IM_COL32(180, 198, 188, 255);
        LINE = ROW_LINE = IM_COL32(55, 74, 65, 255); CONTROL = FIELD = IM_COL32(8, 16, 12, 255);
        ACCENT = HOT1 = HOT2 = IM_COL32(243, 51, 64, 255); ACCENT_HOVER = IM_COL32(255, 96, 104, 255);
        ON_ACCENT = IM_COL32(0, 0, 0, 255); DISABLED = IM_COL32(21, 34, 28, 255);
        DANGER = IM_COL32(255, 107, 122, 255); SUCCESS = IM_COL32(110, 231, 160, 255); WARN = IM_COL32(255, 200, 87, 255);
    } else {
        BG = BG_TOP = IM_COL32(218, 228, 222, 255); BAR = SURFACE = IM_COL32(201, 216, 207, 255);
        SURFACE_HI = CONTROL_HOVER = CONTROL_ACTIVE = IM_COL32(184, 205, 193, 255);
        TEXT = IM_COL32(18, 34, 26, 255); SECOND = THIRD = IM_COL32(55, 78, 65, 255);
        LINE = ROW_LINE = IM_COL32(153, 175, 163, 255); CONTROL = FIELD = IM_COL32(235, 242, 238, 255);
        ACCENT = HOT1 = HOT2 = IM_COL32(174, 19, 40, 255); ACCENT_HOVER = IM_COL32(144, 12, 33, 255);
        ON_ACCENT = IM_COL32(255, 255, 255, 255); DISABLED = IM_COL32(201, 216, 207, 255);
        DANGER = IM_COL32(204, 44, 66, 255); SUCCESS = IM_COL32(20, 146, 88, 255); WARN = IM_COL32(184, 112, 0, 255);
    }
    ACCENT_SOFT = IM_COL32(243, 51, 64, 32);
}
static const bool g_theme_ready = (set_theme(false), true);

void title_bar(SDL_Window *win)
{
#ifdef _WIN32
    using Set = HRESULT (WINAPI *)(HWND, DWORD, LPCVOID, DWORD);
    static const Set set = []() {
        const HMODULE m = LoadLibraryExA("dwmapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return m ? reinterpret_cast<Set>(reinterpret_cast<void *>(GetProcAddress(m, "DwmSetWindowAttribute"))) : nullptr;
    }();
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    if (!win || !set || !SDL_GetWindowWMInfo(win, &info)) return;
    const HWND h = info.info.win.window;
    const BOOL dark = !g_light;
    const COLORREF back = BG & 0xffffff, words = TEXT & 0xffffff, edge = LINE & 0xffffff;   /* (ImU32 without its alpha is a COLORREF) */
    if (FAILED(set(h, 20, &dark, sizeof dark))) set(h, 19, &dark, sizeof dark);   /* DWMWA_USE_IMMERSIVE_DARK_MODE; 19 before Windows 10 2004 */
    set(h, 35, &back, sizeof back);          /* DWMWA_CAPTION_COLOR, _TEXT_COLOR, _BORDER_COLOR: Windows 11 */
    set(h, 36, &words, sizeof words);
    set(h, 34, &edge, sizeof edge);
#else
    (void)win;
#endif
}

void grad_rect(ImDrawList *dl, ImVec2 a, ImVec2 b, ImU32 c0, ImU32 c1, float rounding, ImDrawFlags corners, bool down)
{
    const int v0 = dl->VtxBuffer.Size;
    dl->AddRectFilled(a, b, c0, rounding, corners);
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, dl->VtxBuffer.Size, a, down ? ImVec2(a.x, b.y) : ImVec2(b.x, a.y), c0, c1);
}
void glow(ImDrawList *dl, ImVec2 a, ImVec2 b, ImU32 col, float rounding, float spread)
{
    const int alpha = (int)((col >> IM_COL32_A_SHIFT) & 0xFF);
    for (int i = 4; i >= 1; i--) {
        float d = spread * i / 4;
        ImU32 c = (col & ~IM_COL32_A_MASK) | ((ImU32)(alpha / (i * 2 + 1)) << IM_COL32_A_SHIFT);
        dl->AddRectFilled(ImVec2(a.x - d, a.y - d), ImVec2(b.x + d, b.y + d), c, rounding + d);
    }
}

bool button(ImDrawList *dl, ImVec2 a, ImVec2 b, const std::string &label, ButtonKind kind, float s, bool enabled)
{
    bool hot = enabled && over(a, b);
    float h = b.y - a.y, size = (h >= 44 * s ? 16.0f : 14.0f) * s, r = 4 * s;
    ImU32 fg = TEXT;
    if (!enabled) {
        if (kind != GHOST) { dl->AddRectFilled(a, b, DISABLED, r); dl->AddRect(a, b, LINE, r, 0, 1.0f); }
        fg = THIRD;
    } else if (kind == PRIMARY) {
        dl->AddRectFilled(a, b, hot ? ACCENT_HOVER : ACCENT, r);
        fg = ON_ACCENT;
    } else if (kind == SECONDARY) {
        grad_rect(dl, a, b, hot ? CONTROL_ACTIVE : CONTROL_HOVER, hot ? CONTROL_HOVER : CONTROL, r, 0, true);
        dl->AddRect(a, b, hot ? ACCENT : LINE, r, 0, 1.2f * s);
    } else {
        if (hot) dl->AddRectFilled(a, b, CONTROL, r);
        fg = hot ? TEXT : SECOND;
    }
    ImFont *f = semibold();
    std::string t = fit_end(f, size, label, b.x - a.x - 16 * s);
    text(dl, f, size, a.x + (b.x - a.x - text_w(f, size, t)) / 2, a.y + (h - text_h(f, size)) / 2, fg, t);
    return hot && ImGui::GetIO().MouseClicked[0];
}

bool pill(ImDrawList *dl, ImVec2 a, float h, const std::string &label, bool active, float s, float *w)
{
    ImFont *f = active ? semibold() : regular();
    float size = 13.5f * s, tw = text_w(f, size, label), pw = tw + 28 * s;
    ImVec2 b(a.x + pw, a.y + h);
    bool hot = over(a, b);
    if (active) grad_rect(dl, a, b, HOT1, HOT2, h / 2);
    else {
        if (hot) dl->AddRectFilled(a, b, CONTROL, h / 2);
        dl->AddRect(a, b, hot ? ACCENT : LINE, h / 2, 0, 1.2f * s);
    }
    text(dl, f, size, a.x + 14 * s, a.y + (h - text_h(f, size)) / 2, active ? ON_ACCENT : hot ? TEXT : SECOND, label);
    if (w) *w = pw;
    return hot && ImGui::GetIO().MouseClicked[0];
}

void star(ImDrawList *dl, ImVec2 c, float r, ImU32 col)
{
    ImVec2 p[10];
    for (int i = 0; i < 10; i++) {
        float ang = -1.5707963f + i * 0.6283185f, rr = i % 2 ? r * 0.42f : r;
        p[i] = ImVec2(c.x + std::cos(ang) * rr, c.y + std::sin(ang) * rr);
    }
    dl->AddConcavePolyFilled(p, 10, col);
}

#ifdef _WIN32
static std::wstring wide(const char *utf8)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, nullptr, 0);
    std::wstring w((size_t)std::max(n, 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, &w[0], n);
    return w;
}

SDL_Surface *picture_load(const char *path)
{
    size_t n = strlen(path);
    if (n > 4 && !strcasecmp(path + n - 4, ".bmp")) return SDL_LoadBMP(path);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);   /* again on the same thread is fine */
    IWICImagingFactory *factory = nullptr;
    IWICBitmapDecoder *decoder = nullptr;
    IWICBitmapFrameDecode *frame = nullptr;
    IWICFormatConverter *conv = nullptr;
    SDL_Surface *out = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void **)&factory)) &&
        SUCCEEDED(factory->CreateDecoderFromFilename(wide(path).c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&conv)) &&
        SUCCEEDED(conv->Initialize(frame, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
        UINT w = 0, h = 0;
        conv->GetSize(&w, &h);
        if (w && h && w <= 8192 && h <= 8192 &&
            (out = SDL_CreateRGBSurfaceWithFormat(0, (int)w, (int)h, 32, SDL_PIXELFORMAT_ARGB8888)) &&
            FAILED(conv->CopyPixels(nullptr, (UINT)out->pitch, (UINT)out->pitch * h, (BYTE *)out->pixels))) {
            SDL_FreeSurface(out);
            out = nullptr;
        }
    }
    if (conv) conv->Release();
    if (frame) frame->Release();
    if (decoder) decoder->Release();
    if (factory) factory->Release();
    return out;
}

bool pick_folder_native(void *owner, std::string &folder)
{
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IFileOpenDialog *d = nullptr;
    bool ok = false;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog, (void **)&d))) return false;
    DWORD opt = 0;
    d->GetOptions(&opt);
    d->SetOptions(opt | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    d->SetTitle(L"Choose the folder your games are in");
    if (SUCCEEDED(d->Show((HWND)owner))) {
        IShellItem *item = nullptr;
        if (SUCCEEDED(d->GetResult(&item))) {
            PWSTR p = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) {
                int n = WideCharToMultiByte(CP_UTF8, 0, p, -1, nullptr, 0, nullptr, nullptr);
                std::string s((size_t)std::max(n, 1), '\0');
                WideCharToMultiByte(CP_UTF8, 0, p, -1, &s[0], n, nullptr, nullptr);
                s.resize(strlen(s.c_str()));
                for (auto &c : s) if (c == '\\') c = '/';
                while (s.size() > 3 && s.back() == '/') s.pop_back();
                folder = s;
                ok = !s.empty();
                CoTaskMemFree(p);
            }
            item->Release();
        }
    }
    d->Release();
    return ok;
}

static std::string path_of(IShellItem *item)
{
    PWSTR p = nullptr;
    if (FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &p)) || !p) return "";
    std::string s((size_t)std::max(WideCharToMultiByte(CP_UTF8, 0, p, -1, nullptr, 0, nullptr, nullptr), 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, p, -1, &s[0], (int)s.size(), nullptr, nullptr);
    CoTaskMemFree(p);
    s.resize(strlen(s.c_str()));
    for (auto &c : s) if (c == '\\') c = '/';
    while (s.size() > 3 && s.back() == '/') s.pop_back();
    return s;
}
/* "Add the whole folder" in the window for game files: the folders that are marked there, or else the one that is open */
struct FolderButton : IFileDialogEvents, IFileDialogControlEvents {
    std::vector<std::string> folders;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override
    {
        *out = id == IID_IFileDialogControlEvents ? (void *)static_cast<IFileDialogControlEvents *>(this)
             : id == IID_IFileDialogEvents || id == IID_IUnknown ? (void *)static_cast<IFileDialogEvents *>(this) : nullptr;
        return *out ? S_OK : E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }   /* (it lives on the stack, longer than the window) */
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE OnFileOk(IFileDialog *) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnFolderChanging(IFileDialog *, IShellItem *) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnFolderChange(IFileDialog *) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnSelectionChange(IFileDialog *) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnShareViolation(IFileDialog *, IShellItem *, FDE_SHAREVIOLATION_RESPONSE *) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnTypeChange(IFileDialog *) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnOverwrite(IFileDialog *, IShellItem *, FDE_OVERWRITE_RESPONSE *) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnItemSelected(IFileDialogCustomize *, DWORD, DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnCheckButtonToggled(IFileDialogCustomize *, DWORD, BOOL) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnControlActivating(IFileDialogCustomize *, DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnButtonClicked(IFileDialogCustomize *c, DWORD) override
    {
        IFileOpenDialog *d = nullptr;
        if (FAILED(c->QueryInterface(IID_IFileOpenDialog, (void **)&d))) return S_OK;
        auto take = [this](IShellItem *item) {
            SFGAOF is = 0;
            if (FAILED(item->GetAttributes(SFGAO_FOLDER | SFGAO_STREAM | SFGAO_FILESYSTEM, &is))) return;   /* (a ZIP is a folder with a stream) */
            if ((is & SFGAO_FOLDER) && (is & SFGAO_FILESYSTEM) && !(is & SFGAO_STREAM)) if (auto p = path_of(item); !p.empty()) folders.push_back(p);
        };
        IShellItemArray *marked = nullptr;
        if (SUCCEEDED(d->GetSelectedItems(&marked)) && marked) {
            DWORD n = 0;
            marked->GetCount(&n);
            for (DWORD i = 0; i < n; i++) { IShellItem *item = nullptr; if (SUCCEEDED(marked->GetItemAt(i, &item))) { take(item); item->Release(); } }
            marked->Release();
        }
        IShellItem *open = nullptr;
        if (folders.empty() && SUCCEEDED(d->GetFolder(&open)) && open) { take(open); open->Release(); }
        if (!folders.empty()) d->Close(S_OK);
        d->Release();
        return S_OK;
    }
};

bool pick_files_native(void *owner, const std::string &title, int which, std::vector<std::string> &files)
{
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IFileOpenDialog *d = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog, (void **)&d))) return false;
    DWORD opt = 0;
    d->GetOptions(&opt);
    d->SetOptions(opt | (which == 3 ? 0 : FOS_ALLOWMULTISELECT) | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST);
    std::wstring wt((size_t)MultiByteToWideChar(CP_UTF8, 0, title.c_str(), -1, nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, title.c_str(), -1, &wt[0], (int)wt.size());
    d->SetTitle(wt.c_str());
    static const std::wstring kinds = []() {
        std::wstring k = L"*.zip;*.neo;*.chd;*.cue;*.iso;*.exe;*.7z;*.rar;*.rvz;*.wbfs;*.gcm;*.wia;*.ciso;*.dol;*.pbp;*.z64;*.n64;*.v64;*.nds";
        for (const auto &m : ag::machines::all) for (const char *c = m.endings; *c; c++) if (*c != ' ') k += c[-1] == ' ' ? std::wstring(L";*.") + (wchar_t)*c : std::wstring(1, (wchar_t)*c);
        return k;
    }();
    static const COMDLG_FILTERSPEC games[] = { { L"Games", kinds.c_str() }, { L"All files", L"*.*" } },
                                   sets[] = { { L"ROM sets (.zip)", L"*.zip" }, { L"All files", L"*.*" } },
                                   programs[] = { { L"Game programs (.exe)", L"*.exe" }, { L"All files", L"*.*" } };
    static const COMDLG_FILTERSPEC images[] = { { L"Profile pictures (PNG, JPEG)", L"*.png;*.jpg;*.jpeg" } };
    if (which == 3) d->SetFileTypes(1, images);
    else d->SetFileTypes(2, which == 1 ? sets : which == 2 ? programs : games);
    FolderButton whole;
    DWORD told = 0;
    if (IFileDialogCustomize *more = nullptr; which == 0 && SUCCEEDED(d->QueryInterface(IID_IFileDialogCustomize, (void **)&more))) {
        more->AddPushButton(1, L"Add the whole folder");
        more->MakeProminent(1);
        more->Release();
        d->Advise(&whole, &told);
    }
    const HRESULT shown = d->Show((HWND)owner);
    if (told) d->Unadvise(told);
    if (!whole.folders.empty()) files = whole.folders;
    else if (SUCCEEDED(shown)) {
        IShellItemArray *items = nullptr;
        if (SUCCEEDED(d->GetResults(&items))) {
            DWORD n = 0;
            items->GetCount(&n);
            for (DWORD i = 0; i < n; i++) {
                IShellItem *item = nullptr;
                if (FAILED(items->GetItemAt(i, &item))) continue;
                if (auto s = path_of(item); !s.empty()) files.push_back(s);
                item->Release();
            }
            items->Release();
        }
    }
    d->Release();
    return !files.empty();
}
#else
SDL_Surface *picture_load(const char *path)
{
    size_t n = strlen(path);
    return n > 4 && !strcasecmp(path + n - 4, ".bmp") ? SDL_LoadBMP(path) : nullptr;
}
bool pick_folder_native(void *, std::string &) { return false; }
bool pick_files_native(void *, const std::string &, int, std::vector<std::string> &) { return false; }
#endif

int fetch_png(const char *url, const char *file)
{
#ifdef _WIN32
    const std::string part = std::string(file) + ".part";
    HRESULT hr = URLDownloadToFileA(nullptr, url, part.c_str(), 0, nullptr);
    if (FAILED(hr)) { remove(part.c_str()); return hr == (HRESULT)0x800C0006L ? 0 : -1; }
    unsigned char m[8] = {};
    if (FILE *f = fopen(part.c_str(), "rb")) { if (fread(m, 1, 8, f) != 8) m[0] = 0; fclose(f); }
    if (memcmp(m, "\x89PNG\r\n\x1a\n", 8)) { remove(part.c_str()); return 0; }
    remove(file);
    return rename(part.c_str(), file) == 0 ? 1 : -1;
#else
    (void)url; (void)file;
    return -1;
#endif
}

} // namespace arcade
