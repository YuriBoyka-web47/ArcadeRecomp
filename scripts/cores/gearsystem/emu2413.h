/* SPDX-License-Identifier: GPL-3.0-only */
/* A Master System without the FM sound chip (YM2413), for the Gearsystem in Arcade Games.
 *
 * Gearsystem's own file for that chip comes from Genesis Plus GX, whose licence forbids commercial use, so it cannot be
 * given out together with this launcher (GPL). The chip was an extra of the Japanese Master System: without it a game
 * plays its music on the ordinary sound chip, as on every other Master System. Written from the calls Gearsystem makes
 * (src/YM2413.cpp); nothing is taken from the file it stands in for. */
#ifndef AG_NO_YM2413_H
#define AG_NO_YM2413_H

typedef struct { unsigned char address; } YM2413_OPLL;   /* all that is asked of it: the register written last */

#ifdef __cplusplus
extern "C" {
#endif
void YM2413Init(void);
void YM2413ResetChip(void);
int YM2413Update(void);
void YM2413Write(unsigned int port, unsigned int value);
unsigned int YM2413Read(void);
unsigned char *YM2413GetContextPtr(void);
unsigned int YM2413GetContextSize(void);
void YM2413ValidateContext(void);
#ifdef __cplusplus
}
#endif
#endif
