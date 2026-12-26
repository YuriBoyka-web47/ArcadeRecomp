// SPDX-License-Identifier: GPL-3.0-only
// Plays a game with a libretro core (ArcadeRecomp):
//   arcade-launcher.exe --ag-core core.dll game folder name [--machine nes] [--fullscreen] [--continue]
// A process of its own, as every game is. The core draws and sounds; the window, the controls, the menu (F1) and the
// saved games (F5, F9) are the launcher's. Folder: where it keeps the memory card, the saved games and the picture.
// Machine: a line of ag_machines.cpp, which says what is a cartridge and which key is which button; PlayStation without it.
#include "ag_core.h"
#include "ag_discs.h"
#include "ag_engines.h"
#include "ag_machines.h"
#include "ag_paths.h"
#include "arcade_look.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"
#include "libretro.h"
#include "neoui.h"
#include "platform.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif

namespace {
namespace fs = std::filesystem;
struct Core {
    void (*init)(), (*deinit)(), (*run)(), (*reset)(), (*unload)();
    void (*info)(retro_system_info *), (*av)(retro_system_av_info *);
    void (*port)(unsigned, unsigned);
    void (*environment)(retro_environment_t); void (*video)(retro_video_refresh_t); void (*audio)(retro_audio_sample_t);
    void (*audio_batch)(retro_audio_sample_batch_t); void (*poll)(retro_input_poll_t); void (*state)(retro_input_state_t);
    bool (*load)(const retro_game_info *), (*save)(void *, size_t), (*restore)(const void *, size_t);
    size_t (*save_size)(), (*memory_size)(unsigned);
    void *(*memory)(unsigned);
} core;
std::string dir, name, saves, heading;
retro_pixel_format format = RETRO_PIXEL_FORMAT_0RGB1555;
retro_system_av_info av;
SDL_Renderer *ren;
SDL_Texture *tex, *big;          // big: the picture in whole multiples, for the sharp look
SDL_AudioDeviceID sound;
int sound_rate;
std::vector<SDL_GameController *> pads;
std::vector<uint8_t> frame;     // the last picture as it came
int fw, fh, fpitch;
bool quit, paused, picture_new, full, wide, sharp;   // wide: over the whole window; sharp: square points
int slot = 1, count;            // count: the frames played
const ag::machines::Machine *machine;
bool playstation;               // (its engine keeps the choices it was tested with: none of its settings is asked for)
neoui::Menu menu;               // the menu over a game, as in the other games
std::string said;
Uint32 said_until;
void say(const std::string &s) { said = s; said_until = SDL_GetTicks() + 2500; }

// A disc is opened by its engine. A cartridge is read here, out of its ZIP too, and given to the engine whole.
std::vector<uint8_t> rom;       // (it stays as long as the game runs: some engines play from it)
std::string rom_name, rom_ending, rom_path, rom_copy;
retro_game_info_ext rom_info;
bool upright;                   // a WonderSwan game that is held upright
std::vector<std::pair<std::string, bool>> by_path;   // files with these endings the engine opens itself, or not
std::string systems;            // --system: where the player's BIOS files are kept
// The engine's settings: its own choice for each, except these
std::map<std::string, std::string> settings = {
    { "gearsystem_ym2413", "Disabled" },             // (that chip is not in it: scripts/cores/gearsystem)
    { "virtualjaguar_netlink", "disabled" },         // (the cable to another console over the network: nothing of ours goes online by itself)
};

void RETRO_CALLCONV core_log(retro_log_level level, const char *format_, ...)
{
    static const bool all = getenv("AG_CORE_TEST_LOG") != nullptr;   // tests: everything the engine says, not only what went wrong
    if (level < RETRO_LOG_WARN && !all) return;
    va_list a;
    va_start(a, format_);
    vprintf(format_, a);
    va_end(a);
    fflush(stdout);
}
bool RETRO_CALLCONV environment(unsigned what, void *data)
{
    switch (what) {
    case RETRO_ENVIRONMENT_GET_CAN_DUPE: *(bool *)data = true; return true;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: *(const char **)data = (systems.empty() ? dir : systems).c_str(); return true;   // (ag_bios.h)
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char **)data = saves.c_str(); return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((retro_log_callback *)data)->log = core_log; return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        format = *(const retro_pixel_format *)data;
        if (tex) { SDL_DestroyTexture(tex); tex = nullptr; }
        return true;
    case RETRO_ENVIRONMENT_SET_GEOMETRY: av.geometry = *(const retro_game_geometry *)data; return true;
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO: av = *(const retro_system_av_info *)data; return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool *)data = false; return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES:   // "What it is; its own choice|another|another"
        if (playstation) return false;
        for (auto *v = (const retro_variable *)data; v && v->key; v++) {
            const std::string t = v->value ? v->value : "";
            const size_t a = t.find(';') == t.npos ? t.npos : t.find_first_not_of(' ', t.find(';') + 1);
            if (a != t.npos) settings.emplace(v->key, t.substr(a, t.find('|', a) - a));
        }
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        auto *v = (retro_variable *)data;
        const auto it = playstation ? settings.end() : settings.find(v->key);
        v->value = it == settings.end() ? nullptr : it->second.c_str();
        return v->value != nullptr;
    }
    case RETRO_ENVIRONMENT_SET_CONTENT_INFO_OVERRIDE:
        for (auto *o = (const retro_system_content_info_override *)data; o && o->extensions; o++) by_path.emplace_back(std::string("|") + o->extensions + "|", o->need_fullpath);
        return true;
    case RETRO_ENVIRONMENT_GET_GAME_INFO_EXT: *(const retro_game_info_ext **)data = &rom_info; return !rom.empty();
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS: return true;
    case RETRO_ENVIRONMENT_SHUTDOWN: quit = true; return true;
    case RETRO_ENVIRONMENT_SET_MESSAGE: say(((const retro_message *)data)->msg); printf("%s\n", said.c_str()); return true;
    default: return false;
    }
}
int bytes() { return format == RETRO_PIXEL_FORMAT_XRGB8888 ? 4 : 2; }
Uint32 sdl_format() { return format == RETRO_PIXEL_FORMAT_XRGB8888 ? SDL_PIXELFORMAT_RGB888 : format == RETRO_PIXEL_FORMAT_RGB565 ? SDL_PIXELFORMAT_RGB565 : SDL_PIXELFORMAT_RGB555; }
void RETRO_CALLCONV video(const void *data, unsigned w, unsigned h, size_t pitch)
{
    if (!data || !w || !h) return;
    fw = (int)w; fh = (int)h; fpitch = fw * bytes();
    frame.resize((size_t)fpitch * h);
    for (unsigned y = 0; y < h; y++) memcpy(&frame[(size_t)y * fpitch], (const uint8_t *)data + y * pitch, (size_t)fpitch);
    picture_new = true;
}
struct Heard { bool on; size_t n; int loudest; } heard;   // for the test without a window
size_t RETRO_CALLCONV audio_batch(const int16_t *data, size_t n)
{
    // (what does not fit is dropped: a sound that is late is worse than one that is missing)
    if (sound && SDL_GetQueuedAudioSize(sound) < 4u * (Uint32)sound_rate / 6) SDL_QueueAudio(sound, data, (Uint32)n * 4);
    if (heard.on) { heard.n += n; for (size_t i = 0; i < 2 * n; i++) heard.loudest = std::max(heard.loudest, std::abs((int)data[i])); }
    return n;
}
const double SOUND_AHEAD = 0.06;   // seconds
void open_sound()   // again when the game changes its speed
{
    const int rate = (int)std::lround(av.timing.sample_rate);
    if (rate == sound_rate || rate < 1000) return;
    if (sound) SDL_CloseAudioDevice(sound);
    SDL_AudioSpec want{}, have{};
    want.freq = sound_rate = rate; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = rate > 64000 ? 4096 : 1024;
    sound = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (!sound) return;
    const std::vector<char> quiet((size_t)(rate * SOUND_AHEAD) * 4);
    SDL_QueueAudio(sound, quiet.data(), (Uint32)quiet.size());
    SDL_PauseAudioDevice(sound, 0);
}
// How long a picture stays: as the engine says, and up to 3 % more or less as the sound asks for it. (Some engines give a
// little more or less sound than they say. By the clock alone it would run out, or pile up until some of it is dropped.)
double picture_time()
{
    const double t = 1.0 / std::clamp(av.timing.fps, 10.0, 240.0);
    return sound ? t * (1 + std::clamp((SDL_GetQueuedAudioSize(sound) / (4.0 * sound_rate) - SOUND_AHEAD) / 2, -0.03, 0.03)) : t;
}
void RETRO_CALLCONV audio(int16_t l, int16_t r) { const int16_t s[2] = { l, r }; audio_batch(s, 1); }
void RETRO_CALLCONV poll() {}

// Tests: keys pressed by the clock instead of by hand, "60:1 200-260:Right 300:A" (frames, key)
struct Press { int from, to; SDL_Scancode key; };
std::vector<Press> script;
void read_script()
{
    const char *t = getenv("AG_CORE_TEST_KEYS");
    for (char key[16]; t && *t;) {
        Press p{};
        int used = 0;
        if (sscanf(t, " %d-%d:%15s%n", &p.from, &p.to, key, &used) != 3) { if (sscanf(t, " %d:%15s%n", &p.from, key, &used) != 2) break; p.to = p.from + 5; }
        p.key = SDL_GetScancodeFromName(key);
        script.push_back(p);
        t += used;
    }
    // tests: a setting of the engine other than its own choice, "pokemini_lcdmode=2shades;other=value"
    const char *s = getenv("AG_CORE_TEST_SET");
    for (std::string all = s ? s : ""; !all.empty();) {
        const std::string one = all.substr(0, all.find(';'));
        all.erase(0, one.size() + 1);
        if (const size_t is = one.find('='); is != one.npos) settings[one.substr(0, is)] = one.substr(is + 1);
    }
}
bool held(SDL_Scancode k)
{
    for (const auto &p : script) if (p.key == k && count >= p.from && count <= p.to) return true;
    return script.empty() && SDL_GetKeyboardState(nullptr)[k];
}
// The keys of the launcher: arrows + A S D Z X C Q W for player 1, I J K L + F G H V B N R T for player 2, in the order
// of the machine's buttons
const SDL_Scancode ways[2][4] = { { SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT }, { SDL_SCANCODE_I, SDL_SCANCODE_K, SDL_SCANCODE_J, SDL_SCANCODE_L } },
    keys[2][8] = { { SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_C, SDL_SCANCODE_Q, SDL_SCANCODE_W },
                   { SDL_SCANCODE_F, SDL_SCANCODE_G, SDL_SCANCODE_H, SDL_SCANCODE_V, SDL_SCANCODE_B, SDL_SCANCODE_N, SDL_SCANCODE_R, SDL_SCANCODE_T } };
bool button(int player, unsigned id)
{
    if (!menu.empty() || paused) return false;
    if (upright && !count && !player && id == RETRO_DEVICE_ID_JOYPAD_SELECT) return true;   // (its engine turns the picture and the controls by this button)
    if (player < 2) {
        if (id >= RETRO_DEVICE_ID_JOYPAD_UP && id <= RETRO_DEVICE_ID_JOYPAD_RIGHT && held(ways[player][id - RETRO_DEVICE_ID_JOYPAD_UP])) return true;
        if (id == RETRO_DEVICE_ID_JOYPAD_START && held(player ? SDL_SCANCODE_2 : SDL_SCANCODE_1)) return true;
        if (id == RETRO_DEVICE_ID_JOYPAD_SELECT && held(player ? SDL_SCANCODE_6 : SDL_SCANCODE_5)) return true;
        for (size_t i = 0; i < machine->buttons.size(); i++) if (machine->buttons[i].id == (int)id && held(keys[player][i])) return true;
    }
    if (id == RETRO_DEVICE_ID_JOYPAD_START && !player && held(SDL_SCANCODE_RETURN) && !(SDL_GetModState() & KMOD_ALT)) return true;
    if (player >= (int)pads.size()) return false;
    static const SDL_GameControllerButton b[] = { SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START,
        SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_Y,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_INVALID, SDL_CONTROLLER_BUTTON_INVALID, SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK };
    SDL_GameController *p = pads[(size_t)player];
    if (id == RETRO_DEVICE_ID_JOYPAD_L2) return SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 12000;
    if (id == RETRO_DEVICE_ID_JOYPAD_R2) return SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000;
    if (id < 16 && b[id] != SDL_CONTROLLER_BUTTON_INVALID && SDL_GameControllerGetButton(p, b[id])) return true;
    // the left stick works as the directions too
    const int x = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTX), y = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTY);
    return (id == RETRO_DEVICE_ID_JOYPAD_LEFT && x < -16000) || (id == RETRO_DEVICE_ID_JOYPAD_RIGHT && x > 16000) || (id == RETRO_DEVICE_ID_JOYPAD_UP && y < -16000) || (id == RETRO_DEVICE_ID_JOYPAD_DOWN && y > 16000);
}
int16_t RETRO_CALLCONV state(unsigned player, unsigned device, unsigned index, unsigned id)
{
    if (player > 7) return 0;
    if ((device & RETRO_DEVICE_MASK) == RETRO_DEVICE_JOYPAD) {
        if (id != RETRO_DEVICE_ID_JOYPAD_MASK) return button((int)player, id);
        int16_t all = 0;
        for (unsigned i = 0; i < 16; i++) if (button((int)player, i)) all |= (int16_t)(1 << i);
        return all;
    }
    if ((device & RETRO_DEVICE_MASK) == RETRO_DEVICE_ANALOG && index < 2 && player < pads.size() && menu.empty() && !paused)
        return SDL_GameControllerGetAxis(pads[player], (SDL_GameControllerAxis)(index * 2 + (id == RETRO_DEVICE_ID_ANALOG_Y)));
    return 0;
}

void plug_in()   // a third player on a Super Nintendo needs the adapter that was sold for it
{
    core.port(0, RETRO_DEVICE_JOYPAD);
    core.port(1, !strcmp(machine->id, "snes") && pads.size() > 2 ? RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0) : RETRO_DEVICE_JOYPAD);
}

void switched_on()   // after the start and after a reset
{
    // A Master System starts with a program of its own, which leaves here what its slots are set to. Games go by that:
    // without it they would switch their own cartridge off.
    if (!strcmp(machine->id, "sms") && core.memory_size(RETRO_MEMORY_SYSTEM_RAM)) *(uint8_t *)core.memory(RETRO_MEMORY_SYSTEM_RAM) = 0xab;
}

bool put(const std::string &file, const void *data, size_t n)   // whole or not at all
{
    const std::string part = file + ".part";
    { std::ofstream f(fs::u8path(part), std::ios::binary); if (!f.write((const char *)data, (std::streamsize)n)) return false; }
    return !plat_rename(part.c_str(), file.c_str());
}
std::vector<char> get(const std::string &file)
{
    std::ifstream f(fs::u8path(file), std::ios::binary);
    return { std::istreambuf_iterator<char>(f), {} };
}
bool save_state(const std::string &file)
{
    std::vector<uint8_t> b(core.save_size());
    return !b.empty() && core.save(b.data(), b.size()) && put(saves + "/" + file, b.data(), b.size());
}
bool load_state(const std::string &file) { const auto b = get(saves + "/" + file); return !b.empty() && core.restore(b.data(), b.size()); }
// What the game keeps itself: the memory card or the cartridge's battery, and the clock in some cartridges
const struct { unsigned what; const char *file; } kept[] = { { RETRO_MEMORY_SAVE_RAM, "card.srm" }, { RETRO_MEMORY_RTC, "clock.rtc" } };
void take_card()
{
    for (const auto &k : kept) {
        const auto card = get(saves + "/" + k.file);
        const size_t n = std::min(card.size(), core.memory_size(k.what));   // (its size may be known only later: the front part is the whole then)
        if (void *m = n ? core.memory(k.what) : nullptr) memcpy(m, card.data(), n);
    }
}
void keep_card()   // when the game wrote to it
{
    static std::vector<char> last[2];
    for (int i = 0; i < 2; i++) {
        const size_t n = core.memory_size(kept[i].what);
        const auto *m = n ? (const char *)core.memory(kept[i].what) : nullptr;
        const std::string file = saves + "/" + kept[i].file;
        if (!m || (last[i].size() == n && !memcmp(last[i].data(), m, n))) continue;
        if (!last[i].empty() || fs::exists(fs::u8path(file))) put(file, m, n);
        last[i].assign(m, m + n);
    }
}
std::string slot_file(int n) { return n == 1 ? "quick.state" : "slot" + std::to_string(n) + ".state"; }
void keep_settings()
{
    const std::string t = std::string(wide ? "wide\n" : "") + (sharp ? "sharp\n" : "smooth\n");
    put(dir + "/picture.txt", t.data(), t.size());
}
void save_slot() { menu.say(save_state(slot_file(slot)) ? "Saved in slot " + std::to_string(slot) + "." : "It could not be saved."); say("Saved in slot " + std::to_string(slot)); }
void load_slot()
{
    if (load_state(slot_file(slot))) { menu.clear(); say("Loaded"); }
    else { menu.say("Nothing is saved in slot " + std::to_string(slot) + "."); say("Nothing is saved in slot " + std::to_string(slot)); }
}
void full_screen(SDL_Window *win) { full = !full; SDL_SetWindowFullscreen(win, full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); }
void open_menu(SDL_Window *win)
{
    menu.clear();
    menu.on_close = []() { menu.clear(); };
    menu.commands = {
        { "Save", "Saves the game in the slot shown, over what is in it. F5 does the same.", [](int) { save_slot(); }, nullptr },
        { "Load", "Goes back to what is saved in the slot shown. F9 does the same.", [](int) { load_slot(); }, nullptr },
        { "Slot", "The slot that Save and Load use.", [](int d) { slot = (slot + 7 + d) % 8 + 1; }, []() { return "Slot " + std::to_string(slot); } },
        { "Reset", "Starts the game again from the beginning.", [](int) { core.reset(); switched_on(); menu.clear(); }, nullptr, false, true },
        { "Quit", "Closes the game and goes back to the library. You can go on from here the next time.", [](int) { quit = true; }, nullptr, false, true },
        { "Resume", "Back to the game.", [](int) { menu.clear(); }, nullptr, true },
    };
    menu.tabs = {
        { "Display", [win]() {
            return std::vector<neoui::Row>{
                neoui::choice("FULL SCREEN", { "OFF", "ON" }, []() { return full ? 1 : 0; }, [win](int) { full_screen(win); }, "F11 does the same."),
                neoui::choice("PICTURE SHAPE", { "ORIGINAL", "WHOLE WINDOW" }, []() { return wide ? 1 : 0; }, [](int v) { wide = v != 0; keep_settings(); }, "Whole window makes everything wider than it was drawn."),
                neoui::choice("LOOK", { "SMOOTH", "SHARP PIXELS" }, []() { return sharp ? 1 : 0; }, [](int v) { sharp = v != 0; keep_settings(); }) };
        } },
        { "Controls", []() {
            const bool two = machine->players > 1;
            auto both = [two](const std::string &what, const char *one, const char *other) { return neoui::info(what, two ? std::string(one) + "   |   " + other : one); };
            std::vector<neoui::Row> r = { neoui::header(two ? "KEYS: PLAYER 1   |   PLAYER 2" : "KEYS"), both("DIRECTIONS", "Arrows", "I, K, J, L") };
            for (size_t i = 0; i < machine->buttons.size(); i++)
                if (*machine->buttons[i].name) r.push_back(both(machine->buttons[i].name, SDL_GetScancodeName(keys[0][i]), SDL_GetScancodeName(keys[1][i])));
            r.push_back(both(machine->start, "1 or Enter", "2"));
            if (*machine->select) r.push_back(both(machine->select, "5", "6"));
            r.push_back(neoui::header("CONTROLLERS"));
            r.push_back(neoui::info("CONNECTED", std::to_string(pads.size())));
            return r;
        } },
    };
    menu.show_tab(0);
}
void picture()   // for the library
{
    if (frame.empty()) return;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(frame.data(), fw, fh, 0, fpitch, sdl_format());
    if (!s) return;
    SDL_SaveBMP(s, (saves + "/picture.bmp").c_str());
    SDL_FreeSurface(s);
}
double shape()   // of the picture: what the engine says, else its points as squares
{
    const auto &g = av.geometry;
    return g.aspect_ratio > 0 ? g.aspect_ratio : g.base_width && g.base_height ? (double)g.base_width / g.base_height : 4.0 / 3.0;
}
void draw(const SDL_Rect &to)
{
    if (!tex) return;
    SDL_Texture *t = tex;
    if (sharp && to.w > fw && to.h > fh) {
        // every point a whole number of times larger, then to its size: so none looks wider than the next one
        const int w = fw * std::min(16, (to.w + fw - 1) / fw), h = fh * std::min(16, (to.h + fh - 1) / fh);
        int bw = 0, bh = 0;
        if (big) SDL_QueryTexture(big, nullptr, nullptr, &bw, &bh);
        if (bw != w || bh != h) { if (big) SDL_DestroyTexture(big); big = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_TARGET, w, h); }
        if (big && !SDL_SetRenderTarget(ren, big)) {
            SDL_SetTextureScaleMode(tex, SDL_ScaleModeNearest);
            SDL_RenderCopy(ren, tex, nullptr, nullptr);
            SDL_SetRenderTarget(ren, nullptr);
            t = big;
        }
    }
    SDL_SetTextureScaleMode(t, sharp && t == tex ? SDL_ScaleModeNearest : SDL_ScaleModeLinear);
    SDL_RenderCopy(ren, t, nullptr, &to);
}
bool take_cartridge(const std::string &file)
{
    ag::machines::Cartridge c;
    if (!ag::machines::cartridge(file, c) || !ag::machines::read(file, c.entry, rom, rom_ending)) return false;
    const std::string mine = machine->endings;       // " md gen smd ": engines tell their machines apart by it, and .bin says nothing
    if (mine.find(" " + rom_ending + " ") == mine.npos) rom_ending = mine.substr(1, mine.find(' ', 1) - 1);
    // (a file that leaves out the empty end of its chip: Gearsystem takes whole ones only)
    if (!strcmp(machine->file, "gearsystem_libretro.dll") && rom.size() % 512) rom.resize((rom.size() + 0x3fff) & ~(size_t)0x3fff, 0xff);
    rom_name = c.stem.size() <= 64 ? c.stem : "game";
    rom_path = saves + "/" + rom_name + "." + rom_ending;   // (a name only: what an engine puts beside its game goes there, not to the player's files)
    static const std::string outer = file, inner = c.entry.empty() ? fs::u8path(file).filename().u8string() : c.entry;
    rom_info.archive_path = outer.c_str(); rom_info.archive_file = inner.c_str(); rom_info.file_in_archive = true;
    rom_info.dir = saves.c_str(); rom_info.name = rom_name.c_str(); rom_info.ext = rom_ending.c_str(); rom_info.meta = "";
    rom_info.data = rom.data(); rom_info.size = rom.size(); rom_info.persistent_data = true;
    upright = (!strcmp(machine->id, "ws") || !strcmp(machine->id, "wsc")) && rom.size() > 16 && rom[rom.size() - 4] & 1;
    return true;
}
// Tests: the game without a window and as fast as it goes. What it prints is what scripts/test_cores.sh reads.
uint64_t hash(const std::vector<uint8_t> &b, uint64_t h = 14695981039346656037ull) { for (const uint8_t c : b) h = (h ^ c) * 1099511628211ull; return h; }
void check(int frames, const char *picture_file, bool go_on)
{
    const double tick = 1.0 / (double)SDL_GetPerformanceFrequency();
    // (the first two pictures do not count: a state may be from the middle of drawing one. On the Vectrex five: its picture
    // is lines that glow on for a while, and those lines are not in a state: they are all there again two pictures later)
    const int settle = !strcmp(machine->id, "vectrex") ? 5 : 2;
    auto play = [settle](int n) { uint64_t h = 0; for (int i = 0; i < n; i++) { core.run(); ++count; if (i >= settle) h = hash(frame, h + 1); } return h; };
    std::set<uint64_t> pictures;
    double slowest = 0, all = 0;
    heard.on = true;
    if (go_on) {
        play(2);
        const bool there = load_state("auto.state");
        printf("continue: %s, next %016llx\n", there ? "yes" : "no", (unsigned long long)play(30));
    }
    for (int i = 0; i < frames && !quit; i++) {
        const Uint64 a = SDL_GetPerformanceCounter();
        core.run();
        const double t = (double)(SDL_GetPerformanceCounter() - a) * tick;
        ++count;
        all += t;
        if (i > 30) slowest = std::max(slowest, t);
        pictures.insert(hash(frame));
    }
    heard.on = false;
    const double seconds = count / av.timing.fps;
    printf("picture: %d x %d, shape %.3f, %.3f a second, %d different ones\n", fw, fh, shape(), av.timing.fps, (int)pictures.size());
    printf("speed: %.1f times, slowest frame %.1f ms\n", all > 0 ? frames / av.timing.fps / all : 0, slowest * 1000);
    printf("sound: %.0f Hz, %.1f%% of it came, loudest %d\n", av.timing.sample_rate, 100.0 * (double)heard.n / (seconds * av.timing.sample_rate), heard.loudest);
    std::vector<uint8_t> now(core.save_size()), one, two;
    const int at = count;
    bool back = !now.empty() && core.save(now.data(), now.size());
    std::vector<uint64_t> seen[2];          // the 90 pictures after the state, and after going back to it
    auto later = [&](std::vector<uint8_t> &s, std::vector<uint64_t> &pictures) {
        for (int i = 0; i < 90; i++) { core.run(); ++count; pictures.push_back(hash(frame)); }
        s.resize(core.save_size());
        return core.save(s.data(), s.size());
    };
    back = back && later(one, seen[0]) && core.restore(now.data(), now.size());
    count = at;
    back = back && later(two, seen[1]);
    int other = 0, first_other = 0;         // (the first ones do not count: play)
    for (size_t i = (size_t)settle; back && i < seen[0].size(); i++) if (seen[0][i] != seen[1][i]) { if (!other++) first_other = (int)i + 1; }
    std::string how = back && one != two ? " (its pictures; not every byte)" : "";
    if (other) { back = false; how = " (" + std::to_string(other) + " of 90 pictures are others, the first is picture " + std::to_string(first_other) + ")"; }
    printf("state: %d bytes, goes back: %s%s\n", (int)now.size(), back ? "yes" : "NO", how.c_str());
    if (back) {   /* for online play: when a key comes late, how many pictures can be done again before the next one is due? */
        const Uint64 a = SDL_GetPerformanceCounter();
        for (int i = 0; i < 20; i++) core.save(now.data(), now.size());
        const Uint64 b = SDL_GetPerformanceCounter();
        for (int i = 0; i < 20; i++) core.restore(now.data(), now.size());
        const double keep = (double)(b - a) * tick / 20, bring = (double)(SDL_GetPerformanceCounter() - b) * tick / 20, one_run = all / std::max(frames, 1);
        printf("again: %d pictures in the time of one, saved in %.2f ms, back in %.2f ms\n", std::max(0, (int)((1 / av.timing.fps - bring) / (one_run + keep)) - 1), keep * 1000, bring * 1000);
    }
    printf("card: %d bytes, clock: %d bytes\n", (int)core.memory_size(RETRO_MEMORY_SAVE_RAM), (int)core.memory_size(RETRO_MEMORY_RTC));
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS m{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &m, sizeof m)) printf("memory: %d MB at most\n", (int)(m.PeakWorkingSetSize >> 20));
#endif
    if (SDL_Surface *s = frame.empty() ? nullptr : SDL_CreateRGBSurfaceWithFormatFrom(frame.data(), fw, fh, 0, fpitch, sdl_format())) { SDL_SaveBMP(s, picture_file); SDL_FreeSurface(s); }
    picture();
    if (save_state("auto.state")) printf("kept: next %016llx\n", (unsigned long long)play(30));
}
#ifdef _WIN32
LONG WINAPI stopped(EXCEPTION_POINTERS *e)   // an engine that breaks off: where, for the log
{
    HMODULE m{};
    char file[MAX_PATH] = "";
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)e->ExceptionRecord->ExceptionAddress, &m);
    if (m) GetModuleFileNameA(m, file, sizeof file - 1);
    const char *n = strrchr(file, '\\');
    printf("The engine stopped by itself: error %08lx in %s at %llx, after %d pictures\n", (unsigned long)e->ExceptionRecord->ExceptionCode, n ? n + 1 : file,
           (unsigned long long)((char *)e->ExceptionRecord->ExceptionAddress - (char *)m), count);
    fflush(stdout);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif
bool open_core(const char *file)
{
#ifdef _WIN32
    SetUnhandledExceptionFilter(stopped);
#endif
    void *dll = SDL_LoadObject(file);
    if (!dll) { printf("%s\n", SDL_GetError()); return false; }
    bool all = true;
    auto sym = [&](auto &to, const char *n) { to = (std::decay_t<decltype(to)>)SDL_LoadFunction(dll, n); all &= to != nullptr; };
    unsigned (*version)();
    sym(version, "retro_api_version");
    sym(core.init, "retro_init"); sym(core.deinit, "retro_deinit"); sym(core.run, "retro_run"); sym(core.reset, "retro_reset"); sym(core.unload, "retro_unload_game");
    sym(core.info, "retro_get_system_info"); sym(core.av, "retro_get_system_av_info"); sym(core.port, "retro_set_controller_port_device");
    sym(core.environment, "retro_set_environment"); sym(core.video, "retro_set_video_refresh"); sym(core.audio, "retro_set_audio_sample"); sym(core.audio_batch, "retro_set_audio_sample_batch");
    sym(core.poll, "retro_set_input_poll"); sym(core.state, "retro_set_input_state"); sym(core.load, "retro_load_game");
    sym(core.save, "retro_serialize"); sym(core.restore, "retro_unserialize"); sym(core.save_size, "retro_serialize_size"); sym(core.memory_size, "retro_get_memory_size"); sym(core.memory, "retro_get_memory_data");
    return all && version() == RETRO_API_VERSION;
}
}

int ag_core_main(int argc, char **argv)
{
    if (argc > 3 && !strcmp(argv[2], "what")) {   // --ag-core what file file: what each one is, for tests
        for (int i = 3; i < argc; i++) {
            ag::engines::Match m;
            // (a cartridge, or a disc of a machine whose engine is a library here)
            const bool is = ag::engines::console(argv[i], m, true) || (ag::engines::disc(argv[i], m) && ag::machines::find(m.engine));
            printf("%s\t%s\t%s\t%s\t%s\n", is ? m.engine.c_str() : "-", is ? ag::machines::find(m.engine)->file : "-", is ? m.set.c_str() : "-", is ? m.title.c_str() : "-", argv[i]);
        }
        return 0;
    }
    if (argc > 3 && !strcmp(argv[2], "disc")) {   // --ag-core disc file file: the machine each disc image is for, for tests
        for (int i = 3; i < argc; i++) {
            const std::string is = ag::discs::machine(argv[i]);
            printf("%s\t%s\t%s\n", is.empty() ? "-" : is.c_str(), ag::discs::part(argv[i]) ? "a track" : "whole", argv[i]);
        }
        return 0;
    }
    if (argc == 3 && !strcmp(argv[2], "engines")) {   // --ag-core engines: does each one of the table load from this package?
        int missing = 0;
        std::set<std::string> seen;
        for (const auto &m : ag::machines::all) {
            if (!seen.insert(m.file).second) continue;
            retro_system_info info{};
            const bool is = open_core((ag::paths::package() + "/cores/" + m.file).c_str());
            if (is) core.info(&info);
            missing += !is;
            printf("%s %s %s %s\n", is ? "OK" : "NO", m.file, is ? info.library_name : "does not load", is ? info.library_version : "");
        }
        return missing ? 1 : 0;
    }
    if (argc < 6) { printf("--ag-core core game folder name\n"); return 2; }
    machine = ag::machines::find("ps1");
    const std::string game = argv[3];
    dir = argv[4]; name = argv[5]; saves = dir + "/" + name;
    const char *title = getenv("AG_GAME_TITLE");
    heading = title && *title ? title : name;
    bool go_on = false;
    int test_frames = 0;
    const char *test_picture = nullptr;     // --check 600 last.bmp: the test without a window
    for (int i = 6; i < argc; i++) {
        full |= !strcmp(argv[i], "--fullscreen"); go_on |= !strcmp(argv[i], "--continue");
        if (!strcmp(argv[i], "--frames") && i + 1 < argc) test_frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--machine") && i + 1 < argc) machine = ag::machines::find(argv[++i]);
        else if (!strcmp(argv[i], "--system") && i + 1 < argc) systems = argv[++i];
        else if (!strcmp(argv[i], "--check") && i + 2 < argc) { test_frames = atoi(argv[++i]); test_picture = argv[++i]; }
    }
    if (!machine) { printf("No such machine.\n"); return 2; }
    playstation = !strcmp(machine->id, "ps1");
    read_script();
    std::error_code x;
    fs::create_directories(fs::u8path(saves), x);
    if (*machine->endings && !take_cartridge(game)) { printf("The game cannot be read from this file.\n"); return 4; }
    if (!open_core(argv[2])) { printf("The engine does not load.\n"); return 3; }
    core.environment(environment);
    core.init();                            // (before the rest: Mesen is there only then)
    core.video(video); core.audio(audio); core.audio_batch(audio_batch); core.poll(poll); core.state(state);
    retro_system_info info{};
    core.info(&info);
    retro_game_info g{};
    g.path = game.c_str();
    if (!rom.empty()) {
        bool path = info.need_fullpath;
        for (const auto &w : by_path) if (w.first.find("|" + rom_ending + "|") != w.first.npos) { path = w.second; break; }
        g.path = rom_path.c_str();
        if (path) {                         // it opens files only: it gets one of its own, which is taken away at the end
            rom_copy = rom_path;
            if (!put(rom_copy, rom.data(), rom.size())) { printf("The game could not be written to %s\n", saves.c_str()); return 4; }
            rom_info.full_path = rom_copy.c_str(); rom_info.data = nullptr; rom_info.file_in_archive = rom_info.persistent_data = false;
        } else { g.data = rom.data(); g.size = rom.size(); }
    } else if (!info.need_fullpath) { printf("The engine wants the game in another way.\n"); return 3; }
    const bool loaded = core.load(&g);
    if (!rom_copy.empty()) fs::remove(fs::u8path(rom_copy), x);
    if (!loaded) { printf("The game does not load.\n"); return 4; }
    switched_on();
    core.av(&av);
    plug_in();
    take_card();
    if (!rom.empty()) keep_card();          // (from here on every change counts)
    if (test_picture) { check(test_frames, test_picture, go_on); keep_card(); core.unload(); core.deinit(); fflush(stdout); return 0; }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER)) { printf("%s\n", SDL_GetError()); return 5; }
    { const auto t = get(dir + "/picture.txt"); const std::string l(t.begin(), t.end()); wide = l.find("wide") != l.npos; sharp = l.find("sharp") != l.npos || (!rom.empty() && l.find("smooth") == l.npos); }
    SDL_Rect usable = { 0, 0, 1280, 960 };
    SDL_GetDisplayUsableBounds(0, &usable);
    const double looks = rom.empty() ? 4.0 / 3.0 : upright ? 1 / shape() : shape();
    const int wh = std::min({ 960, usable.h * 85 / 100, (int)(usable.w * 0.95 / looks) });
    SDL_Window *win = SDL_CreateWindow(("Arcade Games - " + heading).c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, (int)(wh * looks), wh,
                                       SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED) : nullptr;
    if (win && !ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { printf("%s\n", SDL_GetError()); return 5; }
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    neoui::load_font(plat_exe_dir());
    arcade::load_fonts();
    arcade::set_theme(false);
    arcade::title_bar(win);
    ImGui_ImplSDL2_InitForSDLRenderer(win, ren);
    ImGui_ImplSDLRenderer2_Init(ren);
    open_sound();

    const char *test_menu = getenv("AG_CORE_TEST_MENU");   // test: "frame:keys:file.bmp" opens the menu, presses its keys (1-8) and keeps a picture
    int slow = 0, no_sound = 0;            // tests: how often it came too late
    bool started = !go_on;
    const double tick = 1.0 / (double)SDL_GetPerformanceFrequency();
    const double begun = (double)SDL_GetPerformanceCounter() * tick;
    double next = begun;
    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            ImGui_ImplSDL2_ProcessEvent(&e);
            if (e.type == SDL_QUIT) quit = true;
            else if (e.type == SDL_CONTROLLERDEVICEADDED) { if (auto *c = SDL_GameControllerOpen(e.cdevice.which)) { pads.push_back(c); plug_in(); } }
            else if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
                auto *c = SDL_GameControllerFromInstanceID(e.cdevice.which);
                pads.erase(std::remove(pads.begin(), pads.end(), c), pads.end());
                if (c) SDL_GameControllerClose(c);
            } else if (e.type == SDL_RENDER_DEVICE_RESET) { ImGui_ImplSDLRenderer2_DestroyDeviceObjects(); tex = big = nullptr; picture_new = true; }
            else if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                const int b = e.cbutton.button;
                auto *c = SDL_GameControllerFromInstanceID(e.cbutton.which);
                if (b == SDL_CONTROLLER_BUTTON_GUIDE || (c && SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_START) && SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_BACK))) {
                    if (menu.empty()) open_menu(win); else menu.clear();
                    menu.ignore_held();
                }
            } else if (e.type == SDL_KEYDOWN) {
                const auto k = e.key.keysym.scancode;
                const bool once = !e.key.repeat;
                if (k == SDL_SCANCODE_F1 || (k == SDL_SCANCODE_ESCAPE && menu.empty())) { if (once) { if (menu.empty()) open_menu(win); else menu.clear(); } }
                else if (k == SDL_SCANCODE_F5) { if (once) save_slot(); }
                else if (k == SDL_SCANCODE_F9) { if (once) load_slot(); }
                else if (k == SDL_SCANCODE_F11 || (k == SDL_SCANCODE_RETURN && (e.key.keysym.mod & KMOD_ALT))) { if (once) full_screen(win); }
                else if (!menu.empty()) menu.key_event(&e);
                else if (k == SDL_SCANCODE_P && once) paused = !paused;
            }
        }
        if (!menu.empty()) menu.poll(pads);
        const double step = menu.empty() && !paused ? picture_time() : 1.0 / 60;
        if (menu.empty() && !paused) {
            if (sound && count > 60 && !SDL_GetQueuedAudioSize(sound)) no_sound++;
            core.run();
            ++count;
            open_sound();
            if (!started && count == 2) { started = true; if (load_state("auto.state")) say("Going on where you left off"); }
            if (count % 300 == 0) keep_card();
        } else if (sound) SDL_ClearQueuedAudio(sound);
        if (test_frames && count >= test_frames) quit = true;
        if (test_menu && count == atoi(test_menu)) {
            open_menu(win);
            const char *k = strchr(test_menu, ':');
            for (k = k ? k + 1 : ""; *k && *k != ':'; k++) menu.input(*k - '0');
        }

        int W = 0, H = 0;
        SDL_GetRendererOutputSize(ren, &W, &H);
        if (picture_new) {
            int tw = 0, th = 0;
            Uint32 tf = 0;
            if (tex) SDL_QueryTexture(tex, &tf, nullptr, &tw, &th);
            if (!tex || tw != fw || th != fh || tf != sdl_format()) { if (tex) SDL_DestroyTexture(tex); tex = SDL_CreateTexture(ren, sdl_format(), SDL_TEXTUREACCESS_STREAMING, fw, fh); }
            if (tex) SDL_UpdateTexture(tex, nullptr, frame.data(), fpitch);
            picture_new = false;
        }
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        SDL_Rect to = { 0, 0, W, H };
        if (wide) {}
        else if ((double)W / H > shape()) { to.w = (int)std::lround(H * shape()); to.x = (W - to.w) / 2; } else { to.h = (int)std::lround(W / shape()); to.y = (H - to.h) / 2; }
        draw(to);
        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();
        ImDrawList *dl = ImGui::GetForegroundDrawList();
        const ImVec2 size = ImGui::GetIO().DisplaySize;
        const float s = std::max(0.75f, arcade::scale(size, 1));
        if (!menu.empty()) {
            neoui::Style st;
            st.heading = heading;
            st.text_size = 1;
            st.help = "Enter or A: select     Backspace or B: back";
            menu.draw_game(dl, ImVec2(0, 0), size, st);
        }
        const std::string note = paused ? "Paused. P goes on." : SDL_GetTicks() < said_until ? said : "";
        if (!note.empty() && menu.empty()) {
            const float f = 16 * s, w = arcade::text_w(arcade::regular(), f, note) + 32 * s;
            const ImVec2 a((size.x - w) / 2, size.y - 70 * s), b(a.x + w, a.y + 38 * s);
            dl->AddRectFilled(a, b, arcade::SURFACE_HI);
            dl->AddRectFilled(a, ImVec2(a.x + 3 * s, b.y), arcade::ACCENT);
            arcade::text(dl, arcade::regular(), f, a.x + 16 * s, a.y + 9 * s, arcade::TEXT, note);
        }
        ImGui::Render();
        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), ren);
        if (test_menu && !menu.empty()) {
            SDL_Surface *shot = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
            const std::string all = test_menu, file = all.substr(all.find(':', all.find(':') + 1) + 1);
            if (shot && !SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, shot->pixels, shot->pitch)) SDL_SaveBMP(shot, file.c_str());
            quit = true;
        }
        SDL_RenderPresent(ren);

        // the core's own speed, by the clock (the screen may be faster or slower)
        next += step;
        const double after = (double)SDL_GetPerformanceCounter() * tick;
        if (next > after) { if (next - after > 0.002) SDL_Delay((Uint32)((next - after) * 1000 - 1)); while ((double)SDL_GetPerformanceCounter() * tick < next) {} }
        else if (after - next > 0.25) { next = after; slow++; }
    }
    if (test_frames) printf("%d frames, %d x %d, %.2f a second (%.2f by the clock), behind %d times, sound ran out %d times\n", count, fw, fh, av.timing.fps, count / ((double)SDL_GetPerformanceCounter() * tick - begun), slow, no_sound);
    picture();
    save_state("auto.state");
    keep_card();
    core.unload();
    core.deinit();
    if (sound) SDL_CloseAudioDevice(sound);
    SDL_Quit();
    fflush(stdout);
    return 0;
}
