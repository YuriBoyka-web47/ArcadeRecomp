// SPDX-License-Identifier: GPL-3.0-only
// A one-shot child of Arcade Games. No UI SDL2 initialization and no runner
// path or arbitrary port options from a game, ZIP, user setting or network peer.
#include "ag_cps_pilot.h"
#include <shellapi.h>
#include <cstdio>
#include <cstring>

extern "C" int ag_cps_worker(int argc, char **argv)
{
    namespace fs = std::filesystem;
    if (argc < 3) return 2;
    const std::string mode = argv[2];
    const bool probe = mode == "check" && argc == 3;
    const bool test = mode == "test" && argc == 4;
    const bool play = mode == "play" && (argc == 4 || (argc == 5 && !strcmp(argv[4], "--fullscreen")));
    if (!probe && !test && !play) return 2;
    auto fail = [play](int status, const char *message) {
        fprintf(stderr, "Arcade Games: %s\n", message);
        if (play) MessageBoxA(nullptr, message, "Arcade Games", MB_OK | MB_ICONERROR);
        return status;
    };
    std::string zip;
    if (!probe) {
        int count = 0;
        auto wide = CommandLineToArgvW(GetCommandLineW(), &count);
        if (!wide || count != argc) { if (wide) LocalFree(wide); return 2; }
        zip = ag::discovery::checked(fs::path(wide[3]).generic_u8string());
        LocalFree(wide);
        if (ag::pilot::validate(zip, ag::pilot::dino) != ag::pilot::Result::ready)
            return fail(3, "Select a complete, readable World 930201 ZIP and rescan.");
    }
    auto dll = ag::pilot::module();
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
    auto run = reinterpret_cast<Run>(GetProcAddress(module, "ag_dino_run_v1"));
    if (!run) return fail(6, "Wrong Arcade Games runtime version.");
    fprintf(stderr, "Arcade Games: interpreter module loaded (dino v1)\n");
    if (probe) return 0;

    const std::string keep = ag::paths::cps_settings() + "/dino";
    std::error_code ec;
    fs::create_directories(fs::u8path(keep), ec);
    if (ec) return fail(7, "Cannot create the Arcade Games settings folder.");
    const std::string prefix = keep + (test ? "/test-" : "/");
    std::vector<std::string> words = {plat_exe_path(), "--rom", zip, "--eeprom", prefix + "eeprom.bin",
                                      "--settings", prefix + "settings.ini"};
    if (test) words.insert(words.end(), {"--headless", "--frames", "600", "--mute", "--stats"});
    if (play && argc == 5) words.push_back("--fullscreen");
    std::vector<char *> args;
    for (auto &w : words) args.push_back(w.data());
    args.push_back(nullptr);
    // Keep the DLL loaded through process exit: the port owns static objects and callbacks.
    return run(static_cast<int>(words.size()), args.data());
}
