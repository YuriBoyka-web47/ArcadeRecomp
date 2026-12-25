# Arcade Games development plan

Version 3 · Alpha 4 · Windows x64 · Revision 1.5 · 25 December 2026

## Start here: build once, play again

> The next developer should verify repeat play before adding another title. Yuri played Cadillacs and Dinosaurs from a ZIP and opened F1. The goal is to make that same experience work on a second Windows PC without installing developer tools.

### What players do

**First play.** If you already built the working pilot, keep the entire printed `Pilot-04A1-XXXXXX` folder. Open its `arcade-launcher.exe`. Choose **+ Add games** and select your complete `dino.zip` (World 930201). Leave it zipped. Select the one ready entry and click **Play**.

**Folder option.** Alternatively, put a copy in the pilot's `games/` folder before opening it, or use **Add folder** for a folder you select. A folder picker can hide ZIPs. Select the folder itself; use **+ Add games** to see individual files.

**Next play.** Exit the game, close the launcher, then reopen that same EXE and click **Play**. No terminal, rebuild, repack or separate `dino.exe`. If it asks for one, verify which launcher you opened and report it. Do not fix it by pointing at an old installation.

### What developers do

**Already have the pilot?** Start with the repeat-play checks below. For a fresh checkout, follow Developer setup once. Rebuild for source, build configuration or toolchain changes, never for another play session. Packaging-only retries can reuse trusted compiled files.

**No pilot yet?** The [Alpha 4 branch](https://github.com/YuriBoyka-web47/ArcadeRecomp/tree/yuri/alpha-4) contains source, not a playable download. The [Alpha 3 Windows release](https://github.com/YuriBoyka-web47/ArcadeRecomp/releases/tag/v0.6.1-alpha.3) uses the older CPS workflow. Do not distribute the raw pilot. The next deliverable is a reviewed portable test ZIP.

### Keep these boundaries

Work only in Version 3 on `yuri/alpha-4`. Leave Version 2, its branch, the working Launcher folder, Alpha 3 tags and `main` alone. Never commit game data, BIOS files, personal settings or test logs. No multiplayer claim for this pilot. PSP support is on hold.

### Handoff order

First reproduce the pilot and document repeat play. Then ship a clean test package to the tester, verify on a second PC and only then add more titles. Ask Yuri to review each change before widening the scope.

## What works today

> Evidence covers one offline CPS1 game and one Windows setup. The 600 frames were an automated interpreter check, not a frame-rate target, network test or compatibility claim for other games.

### Milestones already reached

**Alpha 1 and 2.** The jade and red Library, search, sorting, featured banner and grid/list views came first. Favorites, history, playtime, profile statistics, icons and experimental public hosting followed.

**Alpha 3 · 325038c.** Published Windows x64 testing ZIP at `v0.6.1-alpha.3`. The 72-step build and ZIP check passed. A separate UI run covered 628 frames at four window sizes with test data. That older UI test is not the game test below.

**Version 3 · 53537f9 and fafdf8b.** Centralized portable paths while preserving the previous storage layout. Task 04 audited runtime dependencies. Task 04A limited game discovery to launcher locations and explicit user inputs, excluding legacy workspaces. Previously, recognizing a CPS ZIP did not replace its external game program.

**04A.1-A · 18b17bf.** The opt-in pilot validates the complete World 930201 parent ZIP and runs a packaged interpreter module through the launcher. This removes the external game EXE for this set only. Ordinary builds still default to the old path.

**04A.1-A · 11b9b4f.** The packaging fix stages SDL2 and SDL3 together and resolves nested DLLs at both loading locations. The repackaged pilot loaded without an external game program and passed 600 offline frames in 0.57 seconds.

**Manual check · 25 December.** Yuri confirmed gameplay and opened F1. The window uses Arcade Games branding. The menu still uses the earlier design. Save/load behavior, controller mapping, audio, repeat launch and a clean second PC require explicit checks.

### How to report progress

Record **pass**, **fail** or **not tested** per build, game revision and mode. A successful earlier online match or a Ready badge does not count as a test of this runtime. Use [the packaging checkpoint](https://github.com/YuriBoyka-web47/ArcadeRecomp/commit/11b9b4f1dcf17ee1fa98dadb98a7aab6482b0b58) to compare regressions.

## Developer setup

> Developers only. Use MSYS2 UCRT64 Bash on Windows x64. The pilot script checks the shell, the exact branch and a checkout path ending in version 3/Source. Do not bypass these checks or start in Version 2.

### 1. Prepare a new checkout

Install Git in UCRT64, GCC with C++20, CMake 3.28 or newer, Ninja, Python 3, pkg-config, binutils (objdump), SDL2 or sdl2-compat, SDL3 and zlib development files. Check that Git works inside UCRT64, not only in PowerShell. The first build needs internet for FAAC and Switchres. Use a fresh directory and stop on any error.

```bash
mkdir -p "$HOME/ArcadeWork/version 3" && cd "$HOME/ArcadeWork/version 3"
git clone --single-branch --branch yuri/alpha-4 \
  https://github.com/YuriBoyka-web47/ArcadeRecomp.git Source
cd Source && git status -sb && git log -1 --oneline
```

For an existing checkout, skip cloning. Verify `git remote -v`, branch and clean status first. Only then use `git pull --ff-only origin yuri/alpha-4` if origin is Yuri's repository. Preserve local edits; never reset them to follow this guide.

### 2. Build and check the pilot once

Replace the example with your own absolute UCRT64 path. Omit the ZIP argument to check only module loading. The test reads the archive; it does not add it to the interactive library.

```bash
bash scripts/pilot_04a1.sh "/c/ArcadeInput/dino.zip"
```

Expect fresh sibling folders `Build-04A1-*` and `Pilot-04A1-*`. Check for both PASS lines when supplying a ZIP. Open the EXE inside the printed test folder, not the Build output. Keep its DLLs, fonts and runtime together. See [pilot notes](https://github.com/YuriBoyka-web47/ArcadeRecomp/blob/yuri/alpha-4/scripts/PILOT-04A1.md).

### 3. Repack only if packaging changed

Substitute the exact old pilot folder name, including its six-character suffix. Use only your own trusted build from this workspace. This creates a new folder; it does not carry over games or settings. Do not repack to play again.

```bash
bash scripts/pilot_04a1.sh --repack Pilot-04A1-XXXXXX "/c/ArcadeInput/dino.zip"
```

## First assignment: repeat play

> Task 04A.1-B is next. First submit a repeatable Windows test report and a clean packaging change. Do not add a second game, redesign the menu or enable online play in this first change.

### Test the existing pilot before editing

**01 / Baseline.** Note the source commit, Windows version and pilot folder. Confirm `check.log` shows module loading and `smoke.log` shows 600 interpreter frames. Launch from Explorer, not a developer shell. Do not select an external game program.

**02 / Play twice.** Import once, confirm one Ready entry, play a stage, test sound, keyboard, controller, F1, Resume and normal exit. Restart the same EXE twice. Confirm Play works without another import, compiler, shell or game EXE. Check history, favorites and settings. Test save/load separately with a disposable slot.

**03 / Bad inputs.** In an isolated test folder, try a missing ZIP, an incomplete copy, a wrong revision and a missing module. Expect no false Ready or crash. Restore the valid input and rescan. Test duplicate ZIPs and a path containing spaces. Do not change your original archive.

**04 / Clean machine.** Stage a clean internal test package from an explicit file list with required notices and source. On another Windows x64 PC without MSYS2, Git, compilers or installed Python, extract once into a writable folder. Repeat steps 02 and 03 with that tester's own ZIP. Keep this pending until actually run.

### If something fails

**Missing DLL.** Check launcher and runtime dependencies separately. Verify the SDL pair and transitive imports. Do not download individual DLLs or rely on a developer PATH. For a launch failure inspect `user/config/neogeo-launcher/cps/dino/game.log` if present.

**First pull request.** Submit the staging script, tests and a short result table to `YuriBoyka-web47/ArcadeRecomp:yuri/alpha-4`. Use a fork if necessary; keep the local pilot branch name unchanged. Include steps to reproduce failures. Push only the reviewed files to your own fork or topic branch, then open the PR. Never push the test package into Git.

```text
Commit | Windows | Game/revision | Mode | First play | Restart | Clean PC
Input/audio | Save/load | Result | Failure steps | Redacted log excerpt
```

## How ZIP-only play works

> Keep game data separate from executable code. The working pilot interprets the ZIP using a prebuilt, game-specific module. It does not compile the player's archive or turn every CPS title into a supported game.

### Where to read the current code

**Paths and discovery.** Start in `neogeo-launcher/src/`. Read `ag_paths.h`, `ag_discovery.h` and `gui.cpp` for portable roots, allowed scan locations, candidate selection and readiness. Retain explicit imports and keep stale paths from expanding the scan.

**Set verification.** `scripts/pilot_catalog.py` reads `cps2recomp/dat/cps2recomp.dat`. The pilot checks 16 required parts by length and CRC in `ag_cps_zip.h`. A matching filename alone is not proof. Inspect `ag_cps_pilot.h` for the pilot policy.

**Launch.** `main.c` handles `--ag-cps`. A child instance of the same launcher uses `ag_cps_worker.cpp` to load the fixed `runtime/ag-dino-v1.dll` and resolve `ag_dino_run_v1`. Keep validation at launch. Never load code named by the ZIP or taken from a game folder.

**Build and stage.** Inspect both CMakeLists files, `cps2recomp/port/main.cpp`, `port/frontend_sdl.cpp` under that same project, and `scripts/pilot_04a1.sh`. The script enables `AG_CPS_PILOT=ON`. SDL2 compatibility needs SDL3 beside the launcher. Resolve imports separately for the module, including libiconv and zlib where required.

### Regression checks for each change

Run from the repository root on Linux with Bash, Python 3 and a C++17 compiler. The packaging test uses stand-ins. These checks passed during handoff preparation; they do not replace real Windows gameplay.

```bash
bash scripts/test_cps_pilot.sh
bash scripts/test_pilot_packaging.sh
out=$(mktemp -d) && g++ -std=c++17 scripts/test_discovery.cpp -o "$out/test"
"$out/test"
```

**Before expanding.** Replace hard-coded title checks with a reviewed list of game IDs, set revisions, required parts, trusted packaged modules, interface versions and capabilities. Move the existing game first. Keep its identity stable and repeat the same tests before adding another.

## Next games and automatic setup

> Proposed order after 04A.1-B. Ship support in the application, not as instructions for the player to compile files. Until each row passes, describe that game as unverified on the new runtime.

### One title per change

**04A.1-C / Final Fight.** Start with `ffight.zip` as the second CPS1 title. Verify its exact parent set against the catalog. Prove the common launcher path works for two titles with no separate player-supplied EXE and no regression in Cadillacs.

**04A.1-D / Marvel vs. Capcom.** Test `mvsc.zip` as the first CPS2 target. Identify the supported revision and required data independently. Do not assume that the working CPS1 module covers CPS2.

**04A.1-E / Street Fighter Alpha 3.** Check `sfa3u.zip` against the catalog and the older `sfa3` program ID. Resolve parent and regional dependencies explicitly. Do not rename a ZIP or substitute a different revision to make it appear ready.

**Acceptance for each.** Add synthetic good, incomplete and wrong-set cases. Run a real offline frame test and manual play, exit, restart and controller checks. Record exact revisions. Keep the existing non-pilot route working while the new path is incomplete.

### Make import and replay predictable

**04A.1-F / Automatic preparation.** Share one queue across Add games, Add folder and startup discovery. Validate in the background, deduplicate by stable game and revision ID, then save an index locally. Recheck changed content, catalog or runtime versions. Never skip launch safety checks. The current pilot has no persistent preparation cache.

**04A.1-G / Player feedback.** Show Checking, Ready, Incomplete, Unsupported or Runtime missing. Explain the missing item and offer Rescan or Retry. Never prompt a player to build or locate a separate game EXE for a supported set. Keep favorites and history when paths change.

**04A.1-H / Online readiness.** Keep hosting and joining disabled for offline-only entries. Require compatible build, game revision, module and protocol. Verify deterministic replay, save/restore and rollback before running the live tests. Do not infer compatibility from offline success.

## Launcher and design backlog

> These are Alpha 4 work packages. The two-digit references in parentheses are the original Alpha 3 tracker IDs, not a new numbering scheme. Keep the existing jade and red design and real player data.

### 04B and 05 / Storage and identity (11)

**Storage.** Retain Source, Build, Launcher, Design, Backups and Releases as separate work areas. Map runtime files, disposable caches and personal data before moving paths. Back up identity, friends, saves, controls, favorites, history and custom art. Test migration and restore on copies. Never use Version 2 for migration tests.

**Branding.** Use Arcade Games on windows, executable resources, taskbar and icons. Keep Neo Geo, CPS1 and CPS2 as system labels, not separate product brands. Preserve upstream credits, licenses and technical identifiers needed for compatibility.

### 06 / Refine the launcher pages

**Library, Favorites and Recently Played (01, 02, 04).** Filters, hearts, grid/list, wide banners and Continue playing exist. History was verified earlier. Refine typography, icons, portrait and wide crops, long names and missing-art fallbacks. Retest one entry per game, newest first. The displayed playtime is cumulative, not the last session.

**Profile and Friends (03, 05).** Local avatars, banner framing/reset, ID copy, favorites, most played, activity and saved-player search/removal exist. Refine editing and privacy. Separate recently met from saved players. Only show real presence and invitations backed by service data and consent.

**Rooms, Settings and More (06, 07, 08, 10).** Retain host/join separation and public review. Refine layouts and controller focus. Retest autosave and search across General, Game Library, Display, Audio, Controls, Online, Gameplay and About. Check tools, shortcuts, updates, quit confirmation and credits.

### 08 / After online testing (09)

Redesign the CPS F1 menu shown in the pilot, then the Neo Geo menu. Align Resume, controls, display, sound, Save, Load and Quit. Preserve system-specific options. Disable actions that can desynchronize an online match. Test keyboard, controller, scaling and return to play.

## Multiplayer and release gates

> 07 / Online tests (08, 14). Run only after runtime compatibility checks. Use separate Windows PCs on different networks, matching builds and revisions, and the same service. Record outcomes per game, not per engine.

### Live test matrix

**Private.** Host Street Fighter Alpha 3. Join with one code, no return code. Confirm the room never appears publicly. Test approval, refusal, expiry, full rooms, cancellation and reversed hosts. Check the direct-connection IP disclosure.

**Public.** Verify discovery from another PC, review before joining, and join without typing a code. Close the room and check expiry. Never invent regions, seat counts, presence or ping. Test service outages, missing games, mismatches and disconnect recovery.

**Three seats and Neo Geo.** For Cadillacs, use one code for two guests and reject a fourth player. Repeat publicly. Check distinct inputs and synchronized progress. Separately test KOF ’97 versus and Metal Slug X co-op. Record `kof97pls` separately from other variants. Log duration and desyncs; redact codes, addresses and paths.

### 09 / Prepare one Windows download (12–14)

**Stability.** Measure startup, scan time, scrolling, memory and repeated exits. Investigate name truncation warnings in `main.c` and `cart.c`. Test clean install, update interruption and rollback with saved data. Block for data loss, missing DLLs, false readiness, privacy leaks or repeatable desyncs.

**Packaging.** Build once per approved revision in a controlled build job. Stage one portable Windows x64 ZIP with `ArcadeLauncher/arcade-launcher.exe`, trusted dependencies, required tools, approved assets, instructions, notices and corresponding source. Credit anskun7-alt, vornoff, tmcleroy and contributors. Exclude ROMs, BIOS, derived game code, caches, logs, credentials and personal data. Never zip a working folder.

### 10 / Publish only after Yuri approves (15)

Review the branch, merge into `main` after approval and retest the exact release commit. Tag a new prerelease, not Alpha 3. Publish the verified ZIP, SHA-256 checksum, matching source and limitations on GitHub Releases. Test the downloaded asset on a clean PC. Players extract the app once, keep their game ZIPs intact and click Play. No branch switching or developer setup.
