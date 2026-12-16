#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Builds and runs tools/check_cps2_bus.cpp: a CPS-2's bus timing against a real board's. No game data.
set -e
cd "$(dirname "$0")/.."
mkdir -p build/checks
${CXX:-c++} $CPPFLAGS ${CXXFLAGS:--O2} -std=c++20 -w -Imachine -Ivideo -Isound -Iruntime -Ithird_party -Irecomp-common \
	tools/check_cps2_bus.cpp \
	video/video.cpp video/native.cpp video/native_render.cpp \
	sound/z80.cpp sound/qsound.cpp sound/driver.cpp sound/okim6295.cpp third_party/ymfm_opm.cpp \
	machine/m68k.cpp machine/machine.cpp machine/cps1_sound.cpp machine/sound_board.cpp machine/soundtrack.cpp \
	machine/eeprom.cpp machine/romset.cpp machine/cps2crypt.cpp machine/kabuki.cpp \
	runtime/recomp.cpp runtime/recomp_z80.cpp runtime/no_blocks.cpp runtime/no_z80_blocks.cpp \
	-lz -o build/checks/cps2-bus
build/checks/cps2-bus "$@"
