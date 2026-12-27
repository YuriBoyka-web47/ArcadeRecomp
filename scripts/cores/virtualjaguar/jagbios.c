/* SPDX-License-Identifier: GPL-3.0-only */
/* Atari's Series K boot ROM is not free software, so it is not built in here: this is empty. Games on cartridges start
   without it: the engine does itself what that ROM did, or uses the free boot ROM that comes with it (budboot). */
#include "jagbios.h"

uint8_t jaguarBootROM[0x20000];
