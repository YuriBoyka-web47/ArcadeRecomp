// SPDX-License-Identifier: GPL-3.0-only
// A one-shot child of Arcade Games. No UI SDL2 initialization and no runner
// path or arbitrary port options from a game, ZIP, user setting or network peer.
#include "ag_cps_pilot.h"
#include "ag_cps_match.h"
#include <shellapi.h>
#include <cstdio>
#include <cstring>

extern "C" int ag_cps_worker(int argc, char **argv)
{
    namespace fs = std::filesystem;
    // check <game>, test <game> <zip>, play <game> <zip> [--fullscreen] [--continue, or the words of a match]; the game is one of the reviewed list
    if (argc < 4) return 2;
    const std::string mode = argv[2];
    const auto *title = ag::pilot::find(argv[3]);
    const bool probe = mode == "check" && argc == 4;
    const bool test = mode == "test" && argc == 5;
    bool play = mode == "play" && argc >= 5, full = false, go_on = false;
    std::vector<std::string> match;
    int more = 5;
    if (play && more < argc && !strcmp(argv[more], "--fullscreen")) { full = true; ++more; }
    if (play && more < argc && !strcmp(argv[more], "--continue")) { go_on = true; ++more; }
    if (play && more < argc && (go_on || !title || !title->online || !ag::pilot::match_words(argc - more, argv + more, match))) play = false;
    if (!title || (!probe && !test && !play)) return 2;
    auto fail = [play](int status, const char *message) {
        fprintf(stderr, "Arcade Games: %s\n", message);
        if (play) MessageBoxA(nullptr, message, "Arcade Games", MB_OK | MB_ICONERROR);
        return status;
    };
    // The launcher asks this in the background: a DLL that is missing is an answer, not a Windows message
    if (!play) SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
    std::string zip;
    if (!probe) {
        int count = 0;
        auto wide = CommandLineToArgvW(GetCommandLineW(), &count);
        if (!wide || count != argc) { if (wide) LocalFree(wide); return 2; }
        zip = ag::discovery::checked(fs::path(wide[4]).generic_u8string());
        LocalFree(wide);
        ag::pilot::Lacks why;
        if (const auto result = ag::pilot::validate(zip, *title, &why); result != ag::pilot::Result::ready)
            return fail(3, ("This game's file is not complete. It needs the " + ag::pilot::need(*title, result, why, zip) + ". Then choose Rescan.").c_str());
    }
    auto dll = ag::pilot::module(*title);
    if (dll.empty()) return fail(4, "Missing Arcade Games pilot runtime.");
    // Only allow linked dependencies beside the packaged module or in Windows.
    const auto native = fs::u8path(dll).make_preferred();
    auto module = LoadLibraryExW(native.c_str(), nullptr,
                                 LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module) {
        fprintf(stderr, "LoadLibraryExW error %lu\n", GetLastError());
        return fail(5, "Cannot load Arcade Games runtime. Check the runtime DLLs.");
    }
    using Run = int (*)(int, char **);
    auto run = reinterpret_cast<Run>(GetProcAddress(module, ag::pilot::entry(*title).c_str()));
    if (!run) return fail(6, "Wrong Arcade Games runtime version.");
    fprintf(stderr, "Arcade Games: interpreter module loaded (%s v%d)\n", title->id, title->version);
    if (probe) return 0;

    const std::string keep = ag::paths::cps_settings() + "/" + title->id;
    std::error_code ec;
    fs::create_directories(fs::u8path(keep), ec);
    if (ec) return fail(7, "Cannot create the Arcade Games settings folder.");
    const std::string prefix = keep + (test ? "/test-" : "/");
    std::vector<std::string> words = {plat_exe_path(), "--rom", zip, "--eeprom", prefix + "eeprom.bin",
                                      "--settings", prefix + "settings.ini"};
    if (title->second) words.insert(words.end(), {"--rom2", zip});
    if (test) words.insert(words.end(), {"--headless", "--frames", "600", "--mute", "--stats"});
    if (play && full) words.push_back("--fullscreen");
    words.insert(words.end(), match.begin(), match.end());
    if (play && go_on) words.insert(words.end(), {"--state-load", "0:" + prefix + "auto.bin", "--continue"});
    std::vector<char *> args;
    for (auto &w : words) args.push_back(w.data());
    args.push_back(nullptr);
    // Keep the DLL loaded through process exit: the port owns static objects and callbacks.
    return run(static_cast<int>(words.size()), args.data());
}
