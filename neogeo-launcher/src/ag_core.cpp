// SPDX-License-Identifier: GPL-3.0-only
// Plays a game with a libretro core (ArcadeRecomp): arcade-launcher.exe --ag-core core.dll game folder name
// A process of its own, as every game is. The core draws and sounds; the window, the controls, the menu (F1) and the
// saved games (F5, F9) are the launcher's. Folder: where it keeps the memory card, the saved games and the picture.
#include "ag_core.h"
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
#include <string>
#include <vector>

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
SDL_Texture *tex;
SDL_AudioDeviceID sound;
std::vector<SDL_GameController *> pads;
std::vector<uint8_t> frame;     // the last picture as it came
int fw, fh, fpitch;
bool quit, paused, picture_new, full, wide, sharp;   // wide: over the whole window; sharp: square points
int slot = 1;
neoui::Menu menu;               // the menu over a game, as in the other games
std::string said;
Uint32 said_until;
void say(const std::string &s) { said = s; said_until = SDL_GetTicks() + 2500; }

void RETRO_CALLCONV core_log(retro_log_level level, const char *format_, ...)
{
    if (level < RETRO_LOG_WARN) return;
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
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: *(const char **)data = dir.c_str(); return true;   // (a BIOS put there is used; none is needed)
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char **)data = saves.c_str(); return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((retro_log_callback *)data)->log = core_log; return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        format = *(const retro_pixel_format *)data;
        if (tex) { SDL_DestroyTexture(tex); tex = nullptr; }
        return true;
    case RETRO_ENVIRONMENT_SET_GEOMETRY: av.geometry = *(const retro_game_geometry *)data; return true;
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO: av = *(const retro_system_av_info *)data; return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool *)data = false; return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS: return true;
    case RETRO_ENVIRONMENT_SHUTDOWN: quit = true; return true;
    case RETRO_ENVIRONMENT_SET_MESSAGE: say(((const retro_message *)data)->msg); return true;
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
size_t RETRO_CALLCONV audio_batch(const int16_t *data, size_t n)
{
    // (what does not fit is dropped: a sound that is late is worse than one that is missing)
    if (sound && SDL_GetQueuedAudioSize(sound) < 4 * 48000 / 6) SDL_QueueAudio(sound, data, (Uint32)n * 4);
    return n;
}
void RETRO_CALLCONV audio(int16_t l, int16_t r) { const int16_t s[2] = { l, r }; audio_batch(s, 1); }
void RETRO_CALLCONV poll() {}

// The keys of the launcher: arrows + A S D Z X C for player 1, I J K L + F G H V B N for player 2
bool button(int player, unsigned id)
{
    static const SDL_Scancode one[] = { SDL_SCANCODE_A, SDL_SCANCODE_Z, SDL_SCANCODE_5, SDL_SCANCODE_1, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT,
                                        SDL_SCANCODE_S, SDL_SCANCODE_X, SDL_SCANCODE_D, SDL_SCANCODE_C, SDL_SCANCODE_Q, SDL_SCANCODE_W },
                              two[] = { SDL_SCANCODE_F, SDL_SCANCODE_V, SDL_SCANCODE_6, SDL_SCANCODE_2, SDL_SCANCODE_I, SDL_SCANCODE_K, SDL_SCANCODE_J, SDL_SCANCODE_L,
                                        SDL_SCANCODE_G, SDL_SCANCODE_B, SDL_SCANCODE_H, SDL_SCANCODE_N, SDL_SCANCODE_R, SDL_SCANCODE_T };
    if (!menu.empty() || paused) return false;
    const Uint8 *k = SDL_GetKeyboardState(nullptr);
    if (id < 14 && player < 2 && k[(player ? two : one)[id]]) return true;
    if (id == RETRO_DEVICE_ID_JOYPAD_START && !player && k[SDL_SCANCODE_RETURN] && !(SDL_GetModState() & KMOD_ALT)) return true;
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
    if (player > 3) return 0;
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
void keep_card()   // the memory card, when the game wrote to it
{
    static std::vector<char> last;
    const auto *m = (const char *)core.memory(RETRO_MEMORY_SAVE_RAM);
    const size_t n = core.memory_size(RETRO_MEMORY_SAVE_RAM);
    if (!m || !n || (last.size() == n && !memcmp(last.data(), m, n))) return;
    if (!last.empty() || fs::exists(fs::u8path(saves + "/card.srm"))) put(saves + "/card.srm", m, n);
    last.assign(m, m + n);
}
std::string slot_file(int n) { return n == 1 ? "quick.state" : "slot" + std::to_string(n) + ".state"; }
void keep_settings()
{
    const std::string t = std::string(wide ? "wide\n" : "") + (sharp ? "sharp\n" : "");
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
        { "Reset", "Starts the game again from the beginning.", [](int) { core.reset(); menu.clear(); }, nullptr, false, true },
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
            return std::vector<neoui::Row>{
                neoui::header("PLAYER 1"), neoui::info("DIRECTIONS", "ARROWS"), neoui::info("CROSS, CIRCLE, SQUARE, TRIANGLE", "A, S, Z, X"),
                neoui::info("L1, R1, L2, R2", "D, C, Q, W"), neoui::info("START, SELECT", "1 OR ENTER, 5"),
                neoui::header("PLAYER 2"), neoui::info("DIRECTIONS", "I, K, J, L"), neoui::info("CROSS, CIRCLE, SQUARE, TRIANGLE", "F, G, V, B"),
                neoui::info("L1, R1, L2, R2", "H, N, R, T"), neoui::info("START, SELECT", "2, 6"),
                neoui::header("CONTROLLERS"), neoui::info("CONNECTED", std::to_string(pads.size())) };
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
bool open_core(const char *file)
{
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
    if (argc < 6) { printf("--ag-core core game folder name\n"); return 2; }
    const std::string game = argv[3];
    dir = argv[4]; name = argv[5]; saves = dir + "/" + name;
    const char *title = getenv("AG_GAME_TITLE");
    heading = title && *title ? title : name;
    bool go_on = false;
    int test_frames = 0;
    for (int i = 6; i < argc; i++) { full |= !strcmp(argv[i], "--fullscreen"); go_on |= !strcmp(argv[i], "--continue"); if (!strcmp(argv[i], "--frames") && i + 1 < argc) test_frames = atoi(argv[++i]); }
    std::error_code x;
    fs::create_directories(fs::u8path(saves), x);
    if (!open_core(argv[2])) { printf("The engine does not load.\n"); return 3; }
    core.environment(environment);
    core.video(video); core.audio(audio); core.audio_batch(audio_batch); core.poll(poll); core.state(state);
    core.init();
    retro_system_info info{};
    core.info(&info);
    retro_game_info g{};
    g.path = game.c_str();
    if (!info.need_fullpath) { printf("The engine wants the game in another way.\n"); return 3; }
    if (!core.load(&g)) { printf("The game does not load.\n"); return 4; }
    core.av(&av);
    for (unsigned i = 0; i < 2; i++) core.port(i, RETRO_DEVICE_JOYPAD);
    if (const auto card = get(saves + "/card.srm"); core.memory(RETRO_MEMORY_SAVE_RAM) && card.size() == core.memory_size(RETRO_MEMORY_SAVE_RAM))
        memcpy(core.memory(RETRO_MEMORY_SAVE_RAM), card.data(), card.size());

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER)) { printf("%s\n", SDL_GetError()); return 5; }
    { const auto t = get(dir + "/picture.txt"); const std::string l(t.begin(), t.end()); wide = l.find("wide") != l.npos; sharp = l.find("sharp") != l.npos; }
    SDL_Rect usable = { 0, 0, 1280, 960 };
    SDL_GetDisplayUsableBounds(0, &usable);
    const int wh = std::min(960, usable.h * 85 / 100);
    SDL_Window *win = SDL_CreateWindow(("Arcade Games - " + heading).c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, wh * 4 / 3, wh,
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
    SDL_AudioSpec want{}, have{};
    want.freq = (int)std::lround(av.timing.sample_rate); want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024;
    sound = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (sound) SDL_PauseAudioDevice(sound, 0);

    const char *test_menu = getenv("AG_CORE_TEST_MENU");   // test: "frame:keys:file.bmp" opens the menu, presses its keys (1-8) and keeps a picture
    int count = 0, slow = 0;
    bool started = !go_on;
    const double tick = 1.0 / (double)SDL_GetPerformanceFrequency();
    double next = (double)SDL_GetPerformanceCounter() * tick;
    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            ImGui_ImplSDL2_ProcessEvent(&e);
            if (e.type == SDL_QUIT) quit = true;
            else if (e.type == SDL_CONTROLLERDEVICEADDED) { if (auto *c = SDL_GameControllerOpen(e.cdevice.which)) pads.push_back(c); }
            else if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
                auto *c = SDL_GameControllerFromInstanceID(e.cdevice.which);
                pads.erase(std::remove(pads.begin(), pads.end(), c), pads.end());
                if (c) SDL_GameControllerClose(c);
            } else if (e.type == SDL_RENDER_DEVICE_RESET) { ImGui_ImplSDLRenderer2_DestroyDeviceObjects(); tex = nullptr; picture_new = true; }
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
        const double step = 1.0 / std::clamp(av.timing.fps, 10.0, 240.0);
        if (menu.empty() && !paused) {
            core.run();
            ++count;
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
        if (tex) SDL_SetTextureScaleMode(tex, sharp ? SDL_ScaleModeNearest : SDL_ScaleModeLinear);
        double shape = av.geometry.aspect_ratio > 0 ? av.geometry.aspect_ratio : 4.0 / 3.0;
        SDL_Rect to = { 0, 0, W, H };
        if (wide) {}
        else if ((double)W / H > shape) { to.w = (int)std::lround(H * shape); to.x = (W - to.w) / 2; } else { to.h = (int)std::lround(W / shape); to.y = (H - to.h) / 2; }
        if (tex) SDL_RenderCopy(ren, tex, nullptr, &to);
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
    if (test_frames) { printf("%d frames, %d x %d, %.2f a second, behind %d times\n", count, fw, fh, av.timing.fps, slow); }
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
