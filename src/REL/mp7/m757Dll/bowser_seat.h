/* MP7 1-vs-3 games in Bowser Mode: Bowser has the solo place and all four heroes are the team, for the
 * m7NN_bowser.c files. The game itself still knows three team members and one solo player: the board gives the
 * solo seat to one of the heroes (group 0, a human one if there is one, BowserMp7Launch). The game's glue shows
 * Bowser in his place, plays that hero as the fourth team member itself, and hands the game Bowser's controller
 * for the solo's port while the game's own code runs:
 *   bsPadIn();  ... the game reads the solo's controller ...  bsPadOut();
 * Include it after bowser_body.h. */
#ifndef BOWSER_SEAT_H
#define BOWSER_SEAT_H

#include "game/gamework_data.h"
#include "game/pad.h"

SHARED_SYM extern u16 Mp7PadBtn[4];
SHARED_SYM extern u16 Mp7PadBtnDown[4];

typedef struct {
    s32 on;     /* seat and port are known */
    s32 seat;   /* the hero whose seat Bowser has */
    s32 port;
    s32 com;    /* that hero is a computer */
    s32 in;     /* Bowser's controller is in the port now */
    u16 keep[4];
    s8 keepStk[4];
    u8 keepTrig[2];
    u16 btn;    /* what Bowser holds and pressed, in MP7's bits */
    u16 down;
    s8 stk[4];
    u8 trig[2];
} BOWSERSEAT;

static BOWSERSEAT bs;

static void bsInit(void)
{
    s32 i;

    memset(&bs, 0, sizeof(bs));
    for (i = 0; i < 4; i++) {
        if (GWPlayerCfg[i].group == 0) {
            bs.seat = i;
            break;
        }
    }
    bs.port = GWPlayerCfg[bs.seat].pad_idx & 3;
    bs.com = GWPlayerCfg[bs.seat].iscom != 0;
    bs.on = 1;
}

/* Bowser's controller, once a frame; the computer's Bowser fills bs.btn .. bs.trig itself afterwards */
static void bsPadRead(void)
{
    u16 btn;

    bs.btn = bs.down = 0;
    bs.stk[0] = bs.stk[1] = bs.stk[2] = bs.stk[3] = 0;
    bs.trig[0] = bs.trig[1] = 0;
    if (bb.com) {
        return;
    }
    BowserModePadUpdate();
    btn = bowserPadBtn;
    bs.down = bowserPadBtnDown;
    if (bowserPadTrigL > 105 || (btn & PAD_TRIGGER_L)) {
        btn |= 0x4000;
        bs.trig[0] = bowserPadTrigL > 105 ? bowserPadTrigL : 255;
    }
    if (bowserPadTrigR > 105 || (btn & PAD_TRIGGER_R)) {
        btn |= 0x2000;
        bs.trig[1] = bowserPadTrigR > 105 ? bowserPadTrigR : 255;
    }
    bs.btn = btn;
    bs.stk[0] = bowserPadStkX;
    bs.stk[1] = bowserPadStkY;
    bs.stk[2] = bowserPadSubX;
    bs.stk[3] = bowserPadSubY;
}

static void bsPadPut(const u16 *btn, const s8 *stk, const u8 *trig)
{
    s32 p = bs.port;

    HuPadBtn[p] = btn[0];
    HuPadBtnDown[p] = btn[1];
    Mp7PadBtn[p] = btn[2];
    Mp7PadBtnDown[p] = btn[3];
    HuPadStkX[p] = stk[0];
    HuPadStkY[p] = stk[1];
    HuPadSubStkX[p] = stk[2];
    HuPadSubStkY[p] = stk[3];
    HuPadTrigL[p] = trig[0];
    HuPadTrigR[p] = trig[1];
}

/* the game's own code comes next: it finds Bowser's controller in the solo's port */
static void bsPadIn(void)
{
    u16 btn[4];
    s32 p = bs.port;

    if (!bs.on || bs.in) {
        return;
    }
    bs.in = 1;
    bs.keep[0] = HuPadBtn[p];
    bs.keep[1] = HuPadBtnDown[p];
    bs.keep[2] = Mp7PadBtn[p];
    bs.keep[3] = Mp7PadBtnDown[p];
    bs.keepStk[0] = HuPadStkX[p];
    bs.keepStk[1] = HuPadStkY[p];
    bs.keepStk[2] = HuPadSubStkX[p];
    bs.keepStk[3] = HuPadSubStkY[p];
    bs.keepTrig[0] = HuPadTrigL[p];
    bs.keepTrig[1] = HuPadTrigR[p];
    btn[0] = btn[2] = bs.btn;
    btn[1] = btn[3] = bs.down;
    bsPadPut(btn, bs.stk, bs.trig);
}

static void bsPadOut(void)
{
    if (bs.in) {
        bs.in = 0;
        bsPadPut(bs.keep, bs.keepStk, bs.keepTrig);
    }
}

#endif
