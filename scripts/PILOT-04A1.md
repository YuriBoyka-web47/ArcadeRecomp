# Arcade Games • 04A.1-A • Windows developer pilot

**Not a release.** This is a ZIP-only offline test of one parent set (dino,
World 930201). Normal builds leave AG_CPS_PILOT off. No game data or
translated code is needed to compile. The launcher runs a second copy of
itself with a fixed, packaged interpreter DLL, not a game executable. The
module still contains game-specific support; this is not yet a single
universal runtime for all games.

## Test on Windows

From MSYS2 UCRT64, in the Version 3 Source checkout on yuri/alpha-4:

    bash scripts/pilot_04a1.sh "/absolute/path/to/dino.zip"

Use your own complete ZIP, without extracting it. Omit the argument to build
and test module loading without game data. Use the existing launcher build
tools plus CMake >= 3.28, SDL3 and zlib development packages. If missing:

    pacman -S --needed mingw-w64-ucrt-x86_64-sdl3 mingw-w64-ucrt-x86_64-zlib

CMake fetches the existing pinned FAAC and Switchres sources at build time.
A normal build makes fresh Build-04A1-* and Pilot-04A1-* folders beside Source.
To retry packaging without rebuilding, substitute the name of your own trusted
pilot folder in this command, keeping the ZIP path absolute in UCRT64 form:

    bash scripts/pilot_04a1.sh --repack Pilot-04A1-XXXXXX "/e/Project Nosgeo/games/dino.zip"

Only the two compiled pilot files are copied to a new test folder. The previous
pilot stays intact. Use a normal build after any C++ or CMake changes.
Both SDL libraries are staged beside the launcher because SDL2 compatibility
builds load SDL3 dynamically. PE imports are followed separately for the
launcher and the isolated module. Missing dependencies stop packaging.
The check must produce a module marker in check.log before the ZIP test runs.
No installation, existing launcher, saves, or game program is used.
Do not distribute the pilot folder: it is not the licensed release bundle.

1. Check the module load and, if a ZIP was supplied, the 600-frame result
   in smoke.log. The smoke test uses separate settings from interactive play.
2. Open the printed pilot launcher, choose **+ Add games** and select just
   the same ZIP. Alternatively put a copy in the pilot's games folder.
3. Confirm one ready entry and Play, with no EXE prompt. Test controls,
   sound, normal gameplay, exit, reopen the pilot and play again. Check
   user/config/neogeo-launcher/cps/dino/game.log for issues.
4. Test an incomplete ZIP in a separate clean pilot. Expect Missing, not
   Play. No room hosting or joining for this entry. Other games still use
   the old workflow and are not the subject of this build.
5. Keep the working launcher as-is. To stop testing simply close the pilot.

The scanner verifies required CRCs and lengths and the module's presence;
the worker checks the ZIP again and loads the module. The smoke test, not
the library count, confirms actual interpreter startup. There is no
persistent preparation cache in this pilot. Use bash scripts/test_cps_pilot.sh
on Linux for the synthetic ZIP tests (C++17, GCC, Python 3).

## 04A.1-B: test package and repeat play

A pilot now keeps `build.txt` (source commit, compiler and library versions)
and the source archives of the two libraries CMake downloads. From such a
pilot, make the internal test package:

    bash scripts/stage_pilot.sh Pilot-04A1-XXXXXX "/absolute/path/to/dino.zip"

Only the files named in `scripts/pilot_package_files.txt` go in, with the
notices and the source of that commit. It stops when the source changed since
the build, a listed file is missing, a needed DLL is not listed, or a private
path is in a file. The ZIP is unpacked and run again before it gets its name.
The same input gives the same ZIP. It is for testers only: never commit it.

Then unpack it and run the repeat-play and bad-input tests. They need only
Windows PowerShell, so they also run on the clean PC (about three minutes,
or `-Only play` and `-Only inputs` at the same time):

    powershell -ExecutionPolicy Bypass -File test\pilot_play_test.ps1 -Package . -Zip "C:\path\to\dino.zip" -Out "C:\new folder"

Everything runs on a hidden desktop, with only Windows on PATH. Results are in
`results.md`. The output folder holds game data and is never committed. What
it cannot check: speakers, a real controller, and what the screen shows with
Vulkan. A person has to look at those. Results so far: docs/TEST-04A1-B.md.

    bash scripts/test_pilot_stage.sh

tests the staging script with stand-ins (Linux or MSYS2, Bash, Git, Python 3).
