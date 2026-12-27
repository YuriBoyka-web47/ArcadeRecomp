// SPDX-License-Identifier: GPL-3.0-only
// The launcher's own sounds (ArcadeRecomp): see ag_sfx.h
#include "ag_sfx.h"
#include <SDL.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>

namespace ag::sfx {
namespace {
constexpr int RATE = 48000;

/* a note: when it begins and how long it rings (ms), its pitch at the start and at the end (Hz), how loud it is, and how
   it is coloured: round (nearly a pure tone), warm (as an old arcade board's, without its edge) or a small bell */
enum Colour { ROUND, WARM, BELL };
struct Note { float at, ms, from, to, loud; Colour colour; };
const std::vector<Note> &notes(Sound s)
{
    static const std::vector<Note> all[SOUNDS] = {
        /* MOVE    */ { { 0, 26, 1320, 1180, .11f, ROUND } },
        /* CHOOSE  */ { { 0, 60, 660, 660, .15f, WARM }, { 42, 120, 988, 988, .16f, WARM } },
        /* BACK    */ { { 0, 55, 784, 784, .13f, WARM }, { 40, 110, 523, 523, .14f, WARM } },
        /* CHANGE  */ { { 0, 40, 1047, 1175, .13f, WARM } },
        /* START   */ { { 0, 110, 523, 523, .14f, WARM }, { 70, 110, 659, 659, .14f, WARM }, { 140, 110, 784, 784, .15f, WARM }, { 210, 380, 1047, 1047, .17f, BELL } },
        /* DONE    */ { { 0, 220, 784, 784, .13f, BELL }, { 95, 420, 1175, 1175, .15f, BELL } },
        /* PROBLEM */ { { 0, 90, 247, 233, .20f, WARM }, { 120, 150, 208, 196, .21f, WARM } },
    };
    return all[s];
}

struct Voice { const std::vector<float> *wave; size_t at; float loud; };
struct Player {
    std::mutex lock;                       // everything below
    std::condition_variable wake;
    std::thread thread;
    std::vector<std::pair<Sound, float>> asked;
    std::vector<Voice> voices;             // what sounds now
    std::vector<float> waves[SOUNDS];
    bool running = false, ending = false, leave = false, audio = false;
    Uint32 last = 0, last_move = 0;        // when something was last asked for, and when the last MOVE
    Uint32 no_audio = 0;                   // when SDL had no sound to give
    FILE *notes = nullptr;                 // test: what was played, and when
};
Player &player() { static Player *const p = new Player; return *p; }   /* (never taken down: its thread may outlive main) */
std::atomic<bool> g_on{true};

/* SDL asks for the next piece of sound: all that sounds, added up */
void SDLCALL more(void *, Uint8 *out, int bytes)
{
    float *to = (float *)out;
    const int frames = bytes / (int)(2 * sizeof(float));
    memset(out, 0, (size_t)bytes);
    Player &p = player();
    std::lock_guard<std::mutex> hold(p.lock);
    for (auto &v : p.voices)
        for (int i = 0; i < frames && v.at < v.wave->size(); i++, v.at++) {
            const float x = (*v.wave)[v.at] * v.loud;
            to[2 * i] += x;
            to[2 * i + 1] += x;
        }
    p.voices.erase(std::remove_if(p.voices.begin(), p.voices.end(), [](const Voice &v) { return v.at >= v.wave->size(); }), p.voices.end());
    for (int i = 0; i < 2 * frames; i++) to[i] = std::clamp(to[i], -.9f, .9f);
}
SDL_AudioDeviceID loudspeaker()
{
    SDL_AudioSpec want = {}, have = {};
    want.freq = RATE;
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = 512;                    // (about 11 ms: what is pressed is heard at once)
    want.callback = more;
    const SDL_AudioDeviceID dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (dev) SDL_PauseAudioDevice(dev, 0);
    return dev;
}
void work()
{
    Player &p = player();
    SDL_AudioDeviceID dev = 0;
    Uint32 failed = 0;                     // when there was no loudspeaker to be had
    std::unique_lock<std::mutex> hold(p.lock);
    while (!p.ending) {
        if (p.asked.empty()) {
            if (dev) p.wake.wait_for(hold, std::chrono::milliseconds(200)); else p.wake.wait(hold);
        }
        if (p.ending) break;
        if (!p.asked.empty()) {
            const auto now = std::move(p.asked);
            p.asked.clear();
            hold.unlock();                 // (making a sound and getting the loudspeaker take a while: nobody waits for them)
            for (const auto &one : now) if (p.waves[one.first].empty()) p.waves[one.first] = made(one.first);   // (only this thread makes them)
            if (!dev && (!failed || SDL_GetTicks() - failed > 5000)) {
                dev = loudspeaker();
                failed = dev ? 0 : std::max<Uint32>(SDL_GetTicks(), 1);
            }
            hold.lock();
            if (dev) for (const auto &one : now) p.voices.push_back({ &p.waves[one.first], 0, one.second });
        } else if (dev && p.voices.empty() && (p.leave || SDL_GetTicks() - p.last > 15000)) {
            hold.unlock();
            SDL_Delay(60);                 // (what was handed over last is heard to its end)
            SDL_CloseAudioDevice(dev);
            dev = 0;
            hold.lock();
        }
    }
    p.voices.clear();
    hold.unlock();
    if (dev) SDL_CloseAudioDevice(dev);
}
}

const char *name(Sound s)
{
    static const char *const names[SOUNDS] = { "move", "choose", "back", "change", "start", "done", "problem" };
    return s >= 0 && s < SOUNDS ? names[s] : "?";
}

std::vector<float> made(Sound s)
{
    const auto &all = notes(s);
    float end = 0;
    for (const auto &n : all) end = std::max(end, n.at + n.ms);
    std::vector<float> wave((size_t)(end * RATE / 1000) + 1);
    const double two_pi = 6.283185307179586;
    for (const auto &n : all) {
        const size_t first = (size_t)(n.at * RATE / 1000), many = (size_t)(n.ms * RATE / 1000);
        double phase = 0;
        for (size_t i = 0; i < many && first + i < wave.size(); i++) {
            const double t = (double)i / RATE, part = (double)i / (double)many, ms = t * 1000;
            phase += two_pi * n.from * std::pow(n.to / n.from, part) / RATE;
            double x = 0, fade = std::exp(-part * 4.5);
            if (n.colour == ROUND) x = std::sin(phase) + .12 * std::sin(2 * phase);
            else if (n.colour == WARM) x = .86 * std::sin(phase) + .20 * std::sin(3 * phase) + .07 * std::sin(5 * phase) + .10 * std::sin(2 * phase);
            else x = .80 * std::sin(phase) + .30 * std::sin(2 * phase) * std::exp(-part * 4) + .22 * std::sin(2.76 * phase) * std::exp(-part * 9);
            /* it begins and ends at nothing, without a click */
            const double in = std::min(1.0, ms / 2.5), out = std::min(1.0, (n.ms - ms) / 6.0);
            wave[first + i] += (float)(n.loud * x * fade * (in * in * (3 - 2 * in)) * std::max(0.0, out));
        }
    }
    return wave;
}

void on(bool yes) { g_on = yes; }

void play(Sound s)
{
    if (!g_on || s < 0 || s >= SOUNDS) return;
    Player &p = player();
    const Uint32 now = SDL_GetTicks();
    if (!p.audio) {   /* the first one: on the launcher's own thread, as SDL asks */
        if (p.no_audio && now - p.no_audio < 10000) return;
        if (SDL_WasInit(SDL_INIT_AUDIO) == 0 && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) { p.no_audio = std::max<Uint32>(now, 1); return; }
        p.audio = true;
    }
    std::lock_guard<std::mutex> hold(p.lock);
    if (p.ending) return;
    float loud = 1;
    if (s == MOVE) {   /* a direction that is held down: not more than twenty in a second, and softer */
        if (p.last_move && now - p.last_move < 50) return;
        if (p.last_move && now - p.last_move < 140) loud = .6f;
        p.last_move = std::max<Uint32>(now, 1);
    }
    if (static const char *const file = getenv("NGL_GUI_TEST_SOUNDS"); file) {   /* test: what is played, and when */
        if (!p.notes) p.notes = fopen(file, "a");
        if (p.notes) { fprintf(p.notes, "%u\t%s\n", (unsigned)now, name(s)); fflush(p.notes); }
    }
    p.asked.emplace_back(s, loud);
    p.last = now;
    p.leave = s == START;                  /* (a game comes now: it has the loudspeaker for itself) */
    if (!p.running) { p.running = true; p.thread = std::thread(work); }
    p.wake.notify_one();
}

void end()
{
    Player &p = player();
    {
        std::lock_guard<std::mutex> hold(p.lock);
        p.ending = true;
        p.wake.notify_one();
    }
    if (p.thread.joinable()) p.thread.join();
    if (p.notes) { fclose(p.notes); p.notes = nullptr; }
}
}
