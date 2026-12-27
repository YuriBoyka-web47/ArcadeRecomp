// SPDX-License-Identifier: GPL-3.0-only
// The launcher's own sound (ArcadeRecomp): see ag_sfx.h
#include "ag_sfx.h"
#include <SDL.h>
#include <algorithm>
#include <atomic>
#include <chrono>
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

struct Voice { size_t at; float loud; };
struct Player {
    std::mutex lock;                       // everything below
    std::condition_variable wake;
    std::thread thread;
    std::vector<float> wave;               // the click
    std::vector<float> asked;              // clicks to come: how loud each is
    std::vector<Voice> voices;             // what sounds now
    bool running = false, ending = false, leave = false, audio = false;
    Uint32 last = 0, no_audio = 0;         // when the last one was asked for; when SDL had no sound to give
    FILE *notes = nullptr;                 // test: when there was a click
};
Player &player() { static Player *const p = new Player; return *p; }   /* (never taken down: its thread may outlive main) */
std::atomic<bool> g_on{true};

/* SDL asks for the next piece of sound */
void SDLCALL more(void *, Uint8 *out, int bytes)
{
    float *to = (float *)out;
    const int frames = bytes / (int)(2 * sizeof(float));
    memset(out, 0, (size_t)bytes);
    Player &p = player();
    std::lock_guard<std::mutex> hold(p.lock);
    for (auto &v : p.voices)
        for (int i = 0; i < frames && v.at < p.wave.size(); i++, v.at++) {
            to[2 * i] += p.wave[v.at] * v.loud;
            to[2 * i + 1] += p.wave[v.at] * v.loud;
        }
    p.voices.erase(std::remove_if(p.voices.begin(), p.voices.end(), [&p](const Voice &v) { return v.at >= p.wave.size(); }), p.voices.end());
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
    p.wave = made();
    while (!p.ending) {
        if (p.asked.empty()) {
            if (dev) p.wake.wait_for(hold, std::chrono::milliseconds(200)); else p.wake.wait(hold);
        }
        if (p.ending) break;
        if (!p.asked.empty()) {
            const auto now = std::move(p.asked);
            p.asked.clear();
            if (!dev && (!failed || SDL_GetTicks() - failed > 5000)) {
                hold.unlock();             // (this takes a while: nobody waits for it)
                dev = loudspeaker();
                failed = dev ? 0 : std::max<Uint32>(SDL_GetTicks(), 1);
                hold.lock();
            }
            if (dev) for (const float loud : now) p.voices.push_back({ 0, loud });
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

/* As when a small thing of wood is tapped: a few tones that are gone at once, so no tune is heard in it */
std::vector<float> made()
{
    static const struct { double pitch, loud, gone; } tones[] = { { 940, 1, 4.2 }, { 1960, .32, 2.4 }, { 3270, .12, 1.2 } };   /* (Hz; of the whole; ms until little is left) */
    std::vector<float> wave(RATE * 32 / 1000);
    for (size_t i = 0; i < wave.size(); i++) {
        const double ms = (double)i * 1000 / RATE, in = std::min(1.0, ms / .8), out = std::min(1.0, (32 - ms) / 8);
        double x = 0;
        for (const auto &t : tones) x += t.loud * std::sin(6.283185307179586 * t.pitch * ms / 1000) * std::exp(-ms / t.gone);
        wave[i] = (float)(.115 * x * in * in * (3 - 2 * in) * out);
    }
    return wave;
}

void on(bool yes) { g_on = yes; }

void click(bool leave)
{
    if (!g_on) return;
    Player &p = player();
    const Uint32 now = SDL_GetTicks();
    if (!p.audio) {   /* the first one: on the launcher's own thread, as SDL asks */
        if (p.no_audio && now - p.no_audio < 10000) return;
        if (SDL_WasInit(SDL_INIT_AUDIO) == 0 && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) { p.no_audio = std::max<Uint32>(now, 1); return; }
        p.audio = true;
    }
    std::lock_guard<std::mutex> hold(p.lock);
    if (p.ending) return;
    const Uint32 since = p.last ? now - p.last : 1000;
    p.leave = leave;
    if (since < 60 && !leave) return;      /* a direction that is held down: not more than sixteen in a second, and softer */
    p.last = std::max<Uint32>(now, 1);
    if (static const char *const file = getenv("NGL_GUI_TEST_SOUNDS"); file) {   /* test: when there was a click */
        if (!p.notes) p.notes = fopen(file, "a");
        if (p.notes) { fprintf(p.notes, "%u\tclick\n", (unsigned)now); fflush(p.notes); }
    }
    p.asked.push_back(since < 140 ? .5f : 1.f);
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
