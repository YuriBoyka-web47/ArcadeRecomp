/* SPDX-License-Identifier: GPL-3.0-only */
#include "emu2413.h"

static YM2413_OPLL chip;

void YM2413Init(void) { chip.address = 0; }
void YM2413ResetChip(void) { chip.address = 0; }
int YM2413Update(void) { return 0; }                                                /* silence */
void YM2413Write(unsigned int port, unsigned int value) { if (!(port & 1)) chip.address = (unsigned char)value; }
unsigned int YM2413Read(void) { return 0xff; }                                      /* what a machine without it answers */
unsigned char *YM2413GetContextPtr(void) { return (unsigned char *)&chip; }
unsigned int YM2413GetContextSize(void) { return sizeof chip; }
void YM2413ValidateContext(void) {}
