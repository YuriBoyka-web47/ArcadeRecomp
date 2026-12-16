# Plan: one CPS repository (cpsrecomp)

**Status: tentative (2026-12-13).** Nothing here is decided or started. It may change or be dropped.

The idea: rename this repository `cpsrecomp`, since it now has CPS-1 games as well as CPS-2 ones, and bring
[sf3comp](https://github.com/tmcleroy/sf3comp) (Street Fighter III on the CPS-3) into it. The remaining CPS-3 games, and
more CPS-1 and CPS-2 ones, could then be added in one place.

The figures are from both repositories' `main` on 2026-12-13 (cps2recomp 2.6.0, sf3comp 0.4.0-beta.1).

## Why

- **Less copying between the two.** 65 of sf3comp's 102 merged pull requests mention cps2recomp or recomp-common.
- **The code is already mostly the same.** Across source files with matching names, 59% of sf3comp's lines (16.6k of 28k)
  are identical to cps2recomp's. Side art, video recording, shading and training are 94-99%.
- **The design suits it.** Each game is its own program, so its board can be chosen when it is compiled. The CPS-1 games
  already work this way, through `board =` in `game.cfg`.
- **Few CPS-3 games are left:** Red Earth, JoJo's Venture and JoJo's Bizarre Adventure (asked for in sf3comp issue #44).

The gain comes from having one copy of the front end. Two toolkits side by side in one repository would gain little, so
the merge is best done before new CPS-3 games are added.

## Costs

**Larger downloads.** The updater downloads the whole archive, so a fix to one game is a full download for everyone.

| | CPS-2 Recomp | SF3comp | Together |
|---|---|---|---|
| Windows | 343 MB | 199 MB | about 540 MB |
| macOS | 755 MB | 421 MB | about 1.2 GB |
| Android | 333 MB | 194 MB | about 530 MB |

**Shared releases.** Online play needs the same version on both sides, so a release for one board's games makes every
online player update.

**Slower checks.** Recent successful CI runs took about 90 minutes here and 15-20 in sf3comp. CI would need to run only
what a change touches.

## What to watch

1. **GitHub's 2 GB limit on a release file.** Three more CPS-3 games and the rest of CPS-1 and CPS-2 could bring the macOS
   archive to about that size. Plan for separate CPS-1/2 and CPS-3 downloads under one launcher.
2. **Names that must stay:** the Android application ID, the launcher's program name, the settings folder and the online
   service's address. Changing them would break updates, settings or online play for existing players.
3. **The old repository name.** GitHub redirects it and the updater follows redirects, as long as no new repository takes
   the name `cps2recomp`.
4. **SF3comp's players.** They need a last SF3comp release that points to the new app. Desktop saves should carry over if
   the games' names stay the same, but ROM set paths need importing. On Android it is a different app, so saves need an
   export.
5. **SF3 is still a beta.** The launcher should say so beside those games.
6. **sf3comp's history on GitHub.** Issues can be transferred; pull requests and stars cannot. Archive the repository
   rather than delete it.
7. **Other ports may have copies of the same code** (not measured). Keep the shared part free of anything CPS-specific, so
   that it could move to recomp-common later.

## Steps

The estimates are rough: about 3-4 weeks before any new game, most of it step 3.

| Step | Work | Effort |
|---|---|---|
| 1. Rename | Land the open work, then rename the repository `cpsrecomp` and the app "CPS Recomp". Update the docs and tools. | 1 day |
| 2. Move in | Bring in sf3comp's public history: its toolkit under `cps3/`, its games under `games/`. Both build as before, and work in sf3comp stops. | 1-2 days |
| 3. One front end | Merge the shared code in small pull requests, the nearly identical files first; then the menu, scene export, display, online play and `port/main.cpp`, which are 51-71% the same. | 2-3 weeks |
| 4. One app | One launcher, a download for each board family, ROM set paths imported, one online service, and the last SF3comp release. | 3-5 days |
| 5. New games | Red Earth first, to try the CPS-3 toolkit on a game outside Street Fighter III; then the JoJo games. | Estimate after Red Earth |

SF3comp can keep its own releases until step 4, so the work can pause after any step.

### Rules for the work

- **Keep each board's own code separate.** The machine, native video and translator files are only 5-10% alike. CPS-3
  rewind also stays its own, as its save states are about 10 MB.
- **Nothing changes in how the games run.** Every pull request in step 3 must pass both boards' state-hash and rollback
  checks with the same results as before.
- **Leave the `cps2recomp` namespace alone for now.** It is in about 500 files; renaming it would conflict with open
  pull requests and give players nothing.

## Open questions

- Whether to do this at all, and when.
- The app's name: "CPS Recomp" is the working one.
- One download with everything, or one for each board family from the start.
