# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# The toolkit and its games. A game is a folder under games/ (game.cfg, its sources, movies, checks); its ROM
# set is the player's own, in rom/<id>/ unless ROM says where (never part of the repository).
#
# One game, as GAME=<id> (build.mk has the targets):
#   make GAME=<id>                  translate its code and build it (on macOS its launcher and app bundle too)
#   make GAME=<id> explore          find its code by made-up play (a fresh tree needs this once)
#   make GAME=<id> check | check-blocks | check-rewrites | check-release | check-widescreen | check-rollback | check-rewind | check-online
#
# Every game, and the collection (one launcher for all of them):
#   make games          build every game whose ROM set is in rom/<id>/
#   make collection     the collection's launcher, with the games built beside it (build/collection/)
#   make collection-app macOS app bundle of the collection (build/collection/<Name>.app)
#   make android        the Android app of the collection (build/release/CPS2Recomp-android.apk: tools/release/android.sh)
#
# The toolkit's own checks, none of which needs a game:
#   make audit      nothing from a game, no keys, no personal paths (tools/audit.sh)
#   make example    the program with no translated code and the launcher, for the stand-in game in example/
#   make smoke      start what make example built (tools/ci_smoke.sh)
#   make check      the audit, the copy of recomp-common, and the smoke test

GAMES := $(notdir $(patsubst %/game.cfg,%,$(wildcard games/*/game.cfg)))

ifdef GAME

CR := .
ROM ?= rom/$(GAME)
export ROM
include build.mk

# The build with no translated code (the interpreters; what CI builds) against the translated build
.PHONY: check-release
check-release: port
	@tools/check_release.sh $(FRAMES)

# The game's own check of its widescreen
.PHONY: check-widescreen
check-widescreen: port
	@games/$(GAME)/check_widescreen.sh

else

.PHONY: check audit example smoke check-common check-socd check-run-timer clean games collection collection-app android
check: audit check-common check-cps1-bus check-cps2-bus check-first-to check-rom-sets check-fighter-sets check-movie check-socd check-run-timer check-auto-ahead check-early-frame check-m68k smoke

.PHONY: check-first-to
check-first-to:
	@sh tools/check_first_to.sh

# Which region's set is read when several are there, on made-up sets: no game data
.PHONY: check-rom-sets
check-rom-sets:
	@sh tools/check_rom_sets.sh

# The 68000 interpreter on spelunkomp issue #198's cases (divide by zero, ILLEGAL, privilege): no game data
.PHONY: check-m68k
check-m68k:
	@tools/check_m68k.sh

# A CPS-1's bus timing against a real board's, as Coin-Op Collection measured it (docs/ARCADE_ACCURACY.md): no game data
.PHONY: check-cps1-bus
check-cps1-bus:
	@tools/check_cps1_bus.sh --limit 0.1 --sound-limit 1.1

# A CPS-2's bus timing against a real board's, as Coin-Op Collection measured it (docs/ARCADE_ACCURACY.md): no game data
.PHONY: check-cps2-bus
check-cps2-bus:
	@tools/check_cps2_bus.sh --limit 0.2 --sound-limit 0.5

.PHONY: check-fighter-sets
check-fighter-sets:
	@sh tools/check_fighter_sets.sh

audit:
	@tools/audit.sh

check-common:
	@tools/sync-common.sh --check

example:
	@$(MAKE) --no-print-directory -C example NO_APP=1
	@$(MAKE) --no-print-directory -C example launcher

smoke: example
	@tools/ci_smoke.sh

# (each game whose ROM set is here; the others are left out, and said so)
games:
	@for g in $(GAMES); do \
		if [ -e rom/$$g ]; then $(MAKE) --no-print-directory GAME=$$g NO_APP=1 port || exit 1; \
		else echo "$$g: no ROM set in rom/$$g, not built"; fi; \
	done

collection: games
	@tools/collection.sh

collection-app: collection
	@tools/make_app.sh --collection

android:
	@tools/release/android.sh

clean:
	rm -rf example/build example/work

endif

.PHONY: check-netplay check-online-service check-crossfever-reset
.PHONY: check-movie check-gamepad-slots check-auto-ahead check-early-frame
check-movie:
	@mkdir -p build/checks
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -Wall -Wextra -Werror -Wno-unused-parameter -Imachine -Ivideo -Isound \
		tools/check_movie.cpp port/movie.cpp -o build/checks/movie
	@build/checks/movie build/checks/movie-check.txt

check-socd:
	@mkdir -p build/checks
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -Wall -Wextra -Werror -Wno-unused-parameter tools/check_socd.cpp -o build/checks/socd
	@build/checks/socd

# The speedrun timer's two clocks and how its time is written: no game data
check-run-timer:
	@mkdir -p build/checks
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -Wall -Wextra -Werror tools/check_run_timer.cpp -o build/checks/run-timer
	@build/checks/run-timer

# Run-ahead's Auto, its cap at the game's own lag, and its setting kept by name: no game data
check-auto-ahead:
	@mkdir -p build/checks
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -Wall -Wextra -Werror tools/check_auto_ahead.cpp -o build/checks/auto-ahead
	@build/checks/auto-ahead
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -Wall -Wextra -Werror tools/check_ahead_cap.cpp -o build/checks/ahead-cap
	@build/checks/ahead-cap
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -Wall -Wextra -Werror tools/check_run_ahead_settings.cpp recomp-common/settings.cpp \
		-o build/checks/run-ahead-settings
	@build/checks/run-ahead-settings

# Early frame: common moves' presses read as the board reads them, at every place in its frame: no game data
check-early-frame:
	@mkdir -p build/checks
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -Wall -Wextra -Werror -Wno-unused-parameter tools/check_early_frame.cpp -o build/checks/early-frame
	@build/checks/early-frame

check-gamepad-slots:
	@mkdir -p build/checks
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -Wall -Wextra -Werror tools/check_gamepad_slots.cpp \
		$(shell pkg-config $(if $(filter 1,$(SDL_STATIC)),--static) --cflags --libs sdl3) -o build/checks/gamepad-slots
	@build/checks/gamepad-slots

check-netplay:
	@tools/check_netplay.sh

check-online-service:
	@node --test online/test/*.test.js

check-crossfever-reset:
	@mkdir -p build/checks
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -Wall -Wextra -Werror -Wno-unused-parameter \
		-Iruntime -Ifight -Imachine -Ivideo -Isound -Igames/mvsc/src \
		games/mvsc/check_crossfever_reset.cpp games/mvsc/src/crossfever.cpp games/mvsc/src/tag.cpp fight/tag.cpp recomp-common/settings.cpp \
		-o build/checks/crossfever-reset
	@build/checks/crossfever-reset
