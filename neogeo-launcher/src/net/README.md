# Online play for the Neo Geo Launcher (ArcadeRecomp)

`port/netplay.cpp`, `port/netplay.h`, `port/first_to.h`, `port/portmap.h` and `port/turn.h` are **unchanged
copies** from github.com/tmcleroy/cps2recomp, commit 9b61346, GPL-3.0-only (see `LICENSE` here), Copyright (C)
2026 Tommy McLeroy. Copy them again from a newer cps2recomp to update; do not edit them here.

Exceptions, each marked "ArcadeRecomp" in `port/netplay.cpp` (put them back after copying a newer file):

1. A joining side's own UDP port can be fixed with the environment variable `ARCADERECOMP_NET_LOCAL_PORT`, for
   the launcher's direct codes (`patches/cps2recomp_arcaderecomp.patch`).
2. The host's say (2026-12-15): two functions the program must provide, `arcaderecomp::Admit(name, from)` (asked
   in the host's hello handling before a new player gets a link: 0 not answered yet, 1 let in, -1 turned away with
   "The host did not let you in.", their place at the service freed) and `arcaderecomp::KickAsked()` (asked at the
   top of `Netplay::Ready`: the host ends the match with "The host removed you from the match."). `../ngl_net.cpp`
   has both. The CPS clone has the same change (`scripts/netplay_host_say_patch.py` makes it in either copy), answered
   there by `port/host_say.cpp`.

`recomp-common/launcher/src/winhttp_curl.h` is also an unchanged copy (the match service asked with WinHTTP).

A program built with these files is under GPL-3.0 as a whole.

Everything else in this folder is ours: small stand-ins for the cps2recomp headers that `netplay.cpp` includes,
so that it builds against the Neo Geo machine instead of the CPS one.

| File | Stands in for |
|---|---|
| `port/port.h` | cps2recomp's `Port`: the frame, the state kept and put back, the hash (`../ngl_net.cpp` has the code) |
| `port/game_info.h` | the game's name as the two sides compare it |
| `runtime/game.h` | `Machine`, `Game`, the features (the Neo Geo side has none that a match shares) |
| `fight/battle.h`, `fight/session.h` | the fighting games' round counting and training (none here yet) |
| `recomp-common/i18n.h` | translations (English only) |
| `recomp-common/launcher/src/online.h`, `run_program.h` | the match code service's helpers (turned off: direct address only) |
| `shim/SDL3/SDL.h`, `shim/zlib.h` | SDL3's process functions (not used on Windows) and zlib (miniz has the same functions) |

The service for match codes and the lobby is off (`settings.service = "off"`): a match is joined by the host's
address. With it off the code contacts nothing but the other player.
