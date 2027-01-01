/* MP7 games in Bowser Mode: who was out first, for Loser's Penalty (BowserModeHeroOut), for the m7NN_bowser.c files.
 * Call it every frame of play. A game's own file is loaded new for every match, so this starts over by itself. */
#ifndef BOWSER_OUT_H
#define BOWSER_OUT_H

#include "dolphin.h"
#include "game/bowser_mode.h"
#include "game/frand.h"

static s32 boDone;

/* mask = the seats that are out now (bit 0-3). Two out in the same frame: chance picks one of them, not the seat's number */
static void boOut(s32 mask)
{
    s32 i, n = 0;

    mask &= 15;
    if (boDone || mask == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        n += (mask >> i) & 1;
    }
    n = n > 1 ? (s32)frandmod(n) : 0;
    for (i = 0; i < 4; i++) {
        if ((mask & (1 << i)) && n-- == 0) {
            break;
        }
    }
    boDone = 1;
    BowserModeHeroOut(i);
    OSReport("bowser: hero %d is out first (%x)\n", i, mask);
}

#endif
