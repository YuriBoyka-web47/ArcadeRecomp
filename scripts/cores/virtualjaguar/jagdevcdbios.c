/* SPDX-License-Identifier: GPL-3.0-only */
/* Atari's developer CD boot ROM is not free software, so it is not built in here: this is empty. Games on cartridges start
   without it: the engine does itself what that ROM did, or uses the free boot ROM that comes with it (budboot). */
#include "jagdevcdbios.h"

uint8_t jaguarDevCDBootROM[0x40000];
