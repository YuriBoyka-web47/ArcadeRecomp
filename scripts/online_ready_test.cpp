// SPDX-License-Identifier: GPL-3.0-only
// Test only, never packaged: a game's part of the package run with any of its own options.
//   online_ready_test <runtime\ag-id-v1.dll> <entry> <options...>
#include <windows.h>
#include <cstdio>
int main(int count, char **words)
{
    if (count < 3) return 2;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
    const HMODULE module = LoadLibraryExA(words[1], nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module) { fprintf(stderr, "cannot load %s: error %lu\n", words[1], GetLastError()); return 90; }
    const auto run = reinterpret_cast<int (*)(int, char **)>(GetProcAddress(module, words[2]));
    if (!run) { fprintf(stderr, "no entry %s\n", words[2]); return 91; }
    words[2] = words[0];
    return run(count - 2, words + 2);
}
