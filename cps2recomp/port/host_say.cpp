// SPDX-License-Identifier: GPL-3.0-only
// ArcadeRecomp addition (not cps2recomp's): the host's say in who plays an online match. See host_say.h.
#include "host_say.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace arcaderecomp {
namespace {
struct Asker {
    std::string key, name; // (where their hello came from; the name it gave)
    int answer = 0;        // 0 not answered yet, 1 let in, -1 turned away
    uint64_t heard = 0, answered = 0, since = 0;
};
std::vector<Asker> g_askers;
int g_door = -1; // (-1: the environment not read yet; 0 ask, 1 open, 2 known, 3 only)
std::string g_knownFile;
bool g_canAsk = false, g_kick = false;
std::vector<int> g_testAnswers;
size_t g_testNext = 0;
uint64_t g_testAfter = 1500, g_testKickAt = 0;
constexpr uint64_t kAskerGone = 4000, kTurnedAwayFor = 60000;

uint64_t ClockMs() {
    using namespace std::chrono;
    return static_cast<uint64_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}
void Setup() {
    if (g_door >= 0) return;
    const char *door = std::getenv("ARCADERECOMP_NET_DOOR");
    g_door = !door ? 1 : !strcmp(door, "ask") ? 0 : !strcmp(door, "known") ? 2 : !strcmp(door, "only") ? 3 : 1;
    if (const char *known = std::getenv("ARCADERECOMP_NET_KNOWN")) g_knownFile = known;
    if (const char *answers = std::getenv("ARCADERECOMP_NET_TEST_ANSWERS")) {
        for (const char *c = answers; *c; c++) {
            if (*c == 'y' || *c == 'n') g_testAnswers.push_back(*c == 'y' ? 1 : -1);
        }
    }
    if (const char *ms = std::getenv("ARCADERECOMP_NET_TEST_ANSWER_MS")) g_testAfter = static_cast<uint64_t>(atoll(ms));
    if (const char *at = std::getenv("ARCADERECOMP_NET_TEST_KICK_AT")) g_testKickAt = static_cast<uint64_t>(atoll(at));
    g_canAsk = !g_testAnswers.empty();
    if (door) {
        static const char *const kSaid[] = {"the host is asked about each player", "anyone with the code comes in",
                                            "friends come straight in, the host is asked about the others", "only friends come in"};
        fprintf(stderr, "online: the room: %s%s\n", kSaid[g_door], g_testAnswers.empty() ? "" : " (test answers)");
    }
}
std::string Lower(std::string s) {
    for (char &c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return s;
}
// (the other player's own text: letters, digits and a few signs only, and not long)
std::string ShownName(const std::string &name) {
    std::string shown;
    for (char c : name) {
        if (shown.size() < 16 && (isalnum(static_cast<unsigned char>(c)) || c == ' ' || c == '-' || c == '_' || c == '.' || c == '#')) shown += c;
    }
    return shown;
}
bool Known(const std::string &name) {
    if (name.empty() || g_knownFile.empty()) return false;
    FILE *f = fopen(g_knownFile.c_str(), "r");
    if (!f) return false;
    char line[128];
    bool found = false;
    while (!found && fgets(line, sizeof line, f)) {
        std::string one(line);
        while (!one.empty() && (one.back() == '\n' || one.back() == '\r' || one.back() == ' ')) one.pop_back();
        found = !one.empty() && Lower(one) == Lower(name);
    }
    fclose(f);
    return found;
}
}

void DoorCanAsk(bool can) {
    Setup();
    g_canAsk = can || !g_testAnswers.empty();
}

const char *DoorAsking() {
    static std::string name;
    Setup();
    if (g_door == 1 || g_door == 3) return nullptr;
    const uint64_t now = ClockMs();
    std::erase_if(g_askers, [&](const Asker &a) { return a.answer == 0 && now - a.heard > kAskerGone; });
    for (const Asker &a : g_askers) {
        if (a.answer == 0) {
            name = a.name;
            return name.c_str();
        }
    }
    return nullptr;
}

void DoorAnswer(bool letIn) {
    for (Asker &a : g_askers) {
        if (a.answer == 0) {
            a.answer = letIn ? 1 : -1;
            a.answered = ClockMs();
            fprintf(stderr, "online: the host %s %s\n", letIn ? "let in" : "turned away", a.name.empty() ? "a player" : a.name.c_str());
            return;
        }
    }
}

void DoorKick() {
    g_kick = true;
    fprintf(stderr, "online: the host removes the other players\n");
}

void DoorRemember(const std::string &name) {
    Setup();
    const std::string shown = ShownName(name);
    // (only a name with its tag, "Ali#7K2Q": a bare name anyone could type)
    if (g_knownFile.empty() || shown.find('#') == std::string::npos || Known(shown)) return;
    if (FILE *f = fopen(g_knownFile.c_str(), "a")) {
        fprintf(f, "%s\n", shown.c_str());
        fclose(f);
        fprintf(stderr, "online: %s is now among the people you have played with\n", shown.c_str());
    }
}

void DoorTestFrame(uint64_t frame) {
    Setup();
    if (g_testKickAt && frame == g_testKickAt) DoorKick();
}

int Admit(const std::string &name, const std::string &from) {
    Setup();
    if (g_door == 1) return 1;
    const uint64_t now = ClockMs();
    const std::string shown = ShownName(name);
    if (g_door >= 2) {
        static std::string said;
        const bool known = Known(shown);
        if (said != from + (known ? "+" : "-")) {
            said = from + (known ? "+" : "-");
            if (known) fprintf(stderr, "online: %s has played with you before: let in\n", shown.c_str());
            else if (g_door == 3) fprintf(stderr, "online: %s has not played with you before: turned away\n", shown.empty() ? "a player" : shown.c_str());
        }
        if (known) return 1;
        if (g_door == 3) return -2;
    }
    if (!g_canAsk) return 1; // (no screen to ask on: as before)
    for (Asker &a : g_askers) {
        if (a.key != from) continue;
        a.heard = now;
        if (a.answer == 0 && g_testNext < g_testAnswers.size() && now - a.since >= g_testAfter) {
            a.answer = g_testAnswers[g_testNext++];
            a.answered = now;
            fprintf(stderr, "online: the host %s %s (test)\n", a.answer > 0 ? "let in" : "turned away", a.name.empty() ? "a player" : a.name.c_str());
        }
        if (a.answer < 0 && now - a.answered > kTurnedAwayFor) { // (they may ask again now)
            a.answer = 0;
            a.since = now;
            a.name = shown;
            fprintf(stderr, "online: %s asks to join again\n", shown.empty() ? "a player" : shown.c_str());
        }
        return a.answer;
    }
    if (g_askers.size() >= 16) return -1;
    Asker a;
    a.key = from;
    a.name = shown;
    a.heard = a.since = now;
    g_askers.push_back(a);
    fprintf(stderr, "online: %s asks to join\n", shown.empty() ? "a player" : shown.c_str());
    return 0;
}

bool KickAsked() {
    const bool asked = g_kick;
    g_kick = false;
    return asked;
}
}
