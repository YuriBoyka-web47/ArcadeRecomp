/* Runs a command on a desktop of its own, which nobody sees: the windows of a test do not come up over the person's
   work, take no focus and no keys. Sound is off too. What it prints comes out here; its exit code is passed on.
     gcc -O2 -municode -o work/bin/hidden_run.exe scripts/hidden_run.c
     work/bin/hidden_run.exe <command line> */
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
int wmain(void)
{
    wchar_t *line = GetCommandLineW();          /* (after our own name) */
    if (*line == L'"') { line = wcschr(line + 1, L'"'); line = line ? line + 1 : L""; } else while (*line && *line != L' ') line++;
    while (*line == L' ') line++;
    HDESK desk = CreateDesktopW(L"ArcadeTest", NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!desk || !*line) { fprintf(stderr, "hidden_run: no desktop, or no command\n"); return 2; }
    SetEnvironmentVariableW(L"SDL_AUDIODRIVER", L"dummy");
    STARTUPINFOW si = { .cb = sizeof si, .lpDesktop = L"ArcadeTest", .dwFlags = STARTF_USESTDHANDLES };
    if (_wgetenv(L"HIDDEN_RUN_MINIMIZED")) { si.dwFlags |= STARTF_USESHOWWINDOW; si.wShowWindow = SW_SHOWMINNOACTIVE; }   /* as when a player puts the window away */
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(NULL, line, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) { fprintf(stderr, "hidden_run: error %lu\n", GetLastError()); return 2; }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    return (int)code;
}
