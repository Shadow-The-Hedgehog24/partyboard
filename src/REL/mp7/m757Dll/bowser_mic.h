/* MP7 mic games in Bowser Mode: the word buttons are Bowser's, not the solo hero's, for the m7NN_mic.c and
 * m7NN_bowser.c files. The mic library (src/REL/mp7/mic/mp7mic.c) stays as it is; a game's m7NN_mic.c includes this
 * file with BOWSER_MIC_LIB defined before the library, and the library then finds Bowser's controller here while
 * BowserMicOn is set. The game's glue includes it after bowser_seat.h and fills it once a frame with bmPlay. */
#ifndef BOWSER_MIC_H
#define BOWSER_MIC_H

#ifdef BOWSER_MIC_LIB

#include "mp7/mp7compat.h"
#include "game/pad.h"

s32 BowserMicOn;
u16 BowserMicDown[4];
s8 BowserMicX[4];
s8 BowserMicY[4];

/* the names inside are the game's own again: a macro does not expand itself (mp7compat.h gives MP7 code MP7's bits) */
#undef HuPadBtnDown
#define HuPadBtnDown (BowserMicOn ? BowserMicDown : Mp7PadBtnDown)
#define HuPadStkX (BowserMicOn ? BowserMicX : HuPadStkX)
#define HuPadStkY (BowserMicOn ? BowserMicY : HuPadStkY)

#else

extern s32 BowserMicOn;
extern u16 BowserMicDown[4];
extern s8 BowserMicX[4];
extern s8 BowserMicY[4];

/* what the mic library reads in this frame, on all four ports; the stick in the game's 72 */
static void bmPut(u16 down, s32 x, s32 y)
{
    s32 i;

    BowserMicOn = 1;
    for (i = 0; i < 4; i++) {
        BowserMicDown[i] = down;
        BowserMicX[i] = (s8)x;
        BowserMicY[i] = (s8)y;
    }
}

/* Bowser's own controller (after bbPadRead) */
static void bmPlay(void)
{
    if (bb.com) {
        bmPut(0, 0, 0);
    }
    else {
        bmPut(bb.btn, bowserPadStkX, bowserPadStkY);
    }
}

/* MP7 makes an object for its solo player and moves that character about. The hero whose seat it is plays below with
 * the others, so the object gets a character nobody plays (its model is never shown, Bowser stands there): 1 = the
 * game makes the solo's object next; 2 = it makes the hero as one more of the team next, with the code of a human
 * (the glue fills the computer's pad); 0 = it is made. After bsInit. */
static s16 bmChar;
static s16 bmCom;

static void bmSeat(s32 step)
{
    s32 i, j;

    if (step == 0) {
        GWPlayerCfg[bs.seat].character = bmChar;
        GWPlayerCfg[bs.seat].iscom = bmCom;
        return;
    }
    bmChar = GWPlayerCfg[bs.seat].character;
    bmCom = GWPlayerCfg[bs.seat].iscom;
    if (step == 2) {
        GWPlayerCfg[bs.seat].iscom = 0;
        return;
    }
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 4 && GWPlayerCfg[j].character != i; j++) {
        }
        if (j == 4) {
            break;
        }
    }
    GWPlayerCfg[bs.seat].character = (s16)i;
    GWPlayerCfg[bs.seat].iscom = BowserModePadSynced() ? 0 : 1;
}

/* the model rides where another one is, with its matrix */
static void bmRide(s16 mdl)
{
    if (bb.mdl >= 0) {
        Hu3DData[bb.mdl].pos = Hu3DData[mdl].pos;
        Hu3DData[bb.mdl].rot = Hu3DData[mdl].rot;
        memcpy(Hu3DData[bb.mdl].mtx, Hu3DData[mdl].mtx, sizeof(Mtx));
    }
    Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
}

#endif
#endif
