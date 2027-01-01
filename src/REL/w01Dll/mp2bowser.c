/* Mario Party 2's Bowser Space (ROM overlay 0x53, every MP2 board): Bowser's scene (HVQ dir 1), his roulette of
   five events and the events. MP2 boards thread 12-20, ported from the MP2 decomp: overlay 0x53 (m2c + the asm of
   func_80102ED0, the roulette, which m2c can't do). The roulette is the same machine the Mario Party 3 port's
   Bowser hall uses (mp3cw.c KpRoulette*): MP3 took it over from MP2; only the tables differ.
     func_80102A08  the scene: Bowser (model 0x80049, motions 0x8003D idle, 0x80048 roar, 0x80047 laugh), greeting
                    0x262, the roulette, the event, out
     func_80104570  the five windows: 0, 1 Coins for Bowser; 2 a joke (6-9, Bowser runs off); 3, 4 drawn
     func_80102ED0  the roulette: Bowser's nudge, the rigged spin, the slow-down
     events (D_80105C2C) 0 Coins for Bowser, 1 Coin Potluck, 2 Chance Time, 3 Revolution, 4 Appearing Act,
                    5 Multiplying Toads, 6-9 he runs off, 10 = back from the board after Multiplying Toads
   Archive files: MP2_FILE_BS_* (mp2board.h, make_w5n.py). */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/window.h"
#include "game/board/audio.h"
#include "game/board/ui.h"
#include "game/board/mp2board.h"
#include "game/board/item2.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/objsub.h"
#include "game/wipe.h"
#include "game/window.h"
#include "game/sprite.h"
#include "game/pad.h"
#include "game/bowser_mode.h"
#include "ext_math.h"
#include "string.h"
#include "stdio.h"
#include "dolphin/os.h"

#define MP4(mp2) ((mp2) + 1)
#define BS_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define BS_SLEEP(mp2Frames) HuPrcSleep((mp2Frames) * 2) /* MP2 runs at 30 frames a second */

/* The scene sits far under the board, like the MP3 port's Bowser hall: nothing of the board reaches its view.
   Camera = HVQ dir 1 meta (fov 40, eye (0, 33.5, 388.5), look (0, 63, 0), scale 1) x MP3_BOARD_UNIT; MP2 near/far
   func_8005321C(80, 8000). Bowser stands at the origin. */
#define BS_OFS_Y (-100000.0f)
#define BS_U MP3_BOARD_UNIT
#define BS_FOV 40.0f
/* MP2 sets the model's scale 2; MP2's units for this scene are not worked out yet, so his size is fitted to the
   picture: about half the view's height, feet on the stone (converted model 305 tall). Check in the game. */
#define BS_BOWSER_SCALE (0.5f * BS_U)

#define BS_MOT_IDLE 0  /* 0x8003D (the model's own) */
#define BS_MOT_ROAR 1  /* 0x80048: arms up, mouth open */
#define BS_MOT_LAUGH 2 /* 0x80047: the fist */

/* MP2 sounds (Item2SePlay: MP2 bank when loaded, else the MP4 sound or none) */
#define BS_SE_TICK 0x324
#define BS_SE_HELLO 0x333
#define BS_SE_ROAR 0x123
#define BS_SE_LAUGH 0x332
#define BS_SE_REVO 0x33B
#define BS_SE_RUN 0x350
#define BS_SE_TOADS 0x122
#define BS_MUS 0x12      /* MP2 song 0x12 */
#define BS_MUS_STREAM (0x200 + BS_MUS) /* MP2 stream (mk_mp2mus.py); MP4's Bowser music if the disc lacks it */
#define BS_MUS_MP4 6

#define BS_EV_COINS 0
#define BS_EV_POTLUCK 1
#define BS_EV_CHANCE 2
#define BS_EV_REVOLUTION 3
#define BS_EV_APPEAR 4
#define BS_EV_TOADS 5
#define BS_EV_JOKE 6 /* 6-9 */
#define BS_EV_TOADS_BACK 10

/* D_80105C9C [event][tier][rank]: Coins for Bowser, Coin Potluck */
static const u8 bsCoinTbl[2][3][4] = {
    { { 20, 20, 10, 10 }, { 20, 20, 15, 15 }, { 30, 30, 20, 20 } },
    { { 10, 10, 10, 10 }, { 20, 20, 20, 20 }, { 30, 30, 30, 30 } },
};
/* D_80105CCC: the turns after which the price goes up, per game length (MP2 20 / 35 / 50 turns) */
static const u8 bsTierTbl[3][2] = { { 5, 15 }, { 10, 20 }, { 15, 35 } };
/* func_801044A8: the pointing hand's frames (frame it lasts to, x offset), as the MP3 port */
static const s8 bsHandOfs[4][2] = { { 1, 0 }, { 9, 15 }, { 11, 8 }, { 13, 0 } };
static const s32 bsBowserMot[] = { BS_FILE(MP2_FILE_BS_ROAR), BS_FILE(MP2_FILE_BS_LAUGH), -1 };

static s16 bsBowserMdl = -1;
static BOOL bsIdleAfter;
static s32 bsPlayer;
static char bsText[8];
static u32 bsFrame;

typedef struct {
    s8 slot[5];      /* D_80105DA2 */
    s32 cheat;       /* the nudge Bowser gives the stop */
    BOOL rigged;
    s16 win[5];      /* D_80105D70 */
    s16 panel, title, flame[2], hand, help;
    s32 state;       /* obj 0x4C: 3 wait, 0 in, 1 spin, 2 stopped, 4 out, -1 done */
    float y;         /* 0x1C */
    BOOL stop;
    float bias;
    float handFrame;
    float speed;
    s32 dir;
    float acc;
    u16 slowRate;
    u16 slowing;
    s32 cur, target, count;
    u32 tickLast;
    s32 result;      /* D_80105DC4 */
} BsRoulette;
static BsRoulette bsRoul;

static s32 BsMod5(s32 v)
{
    v %= 5;
    return (v < 0) ? v + 5 : v;
}

/* func_80059FD0: how many players are ahead (stars x 1000 + coins) */
static s32 BsRank(s32 player)
{
    s32 me = GWStarsGet(player) * 1000 + BoardPlayerCoinsGet(player);
    s32 n = 0, i;

    for (i = 0; i < 4; i++) {
        if (i != player && me < GWStarsGet(i) * 1000 + BoardPlayerCoinsGet(i)) {
            n++;
        }
    }
    return n;
}

/* func_80104A40 */
static s32 BsCoinAmount(s32 tbl, s32 player)
{
    s32 len = (GWSystem.max_turn <= 20) ? 0 : (GWSystem.max_turn <= 35) ? 1 : 2;
    s32 tier = 0;

    while (tier < 2 && bsTierTbl[len][tier] < GWSystem.turn) {
        tier++;
    }
    return bsCoinTbl[tbl][tier][BsRank(player)];
}

static u32 BsNum(s32 n)
{
    sprintf(bsText, "%d", n);
    return PPC_MES_PTR(bsText);
}

/* func_8008DACC + func_8005AAC0 + func_800890CC: Bowser's window (no face: he is on screen) */
static void BsSay(s32 mes, u32 ins0)
{
    BoardWinCreate(2, Mp2MesGet(mes), -1);
    if (ins0) {
        BoardWinInsertMesSet(ins0, 0);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* func_80044530(mdl, mot, 0, frames, attr) */
static void BsMot(s32 mot, s32 mp2Frames, BOOL loop)
{
    BoardModelMotionShiftSet(bsBowserMdl, mot, 0.0f, mp2Frames * 2.0f, loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
}

/* func_80044494(mdl, 1, 0) + func_80059520(mdl, 0, 2): the roar once, then standing again */
static void BsRoar(void)
{
    BoardModelMotionStart(bsBowserMdl, BS_MOT_ROAR, HU3D_MOTATTR_NONE);
    bsIdleAfter = TRUE;
}

/* func_80044530(mdl, 2, 0, 6, 2) after SE 0x332: the closing laugh */
static void BsLaugh(void)
{
    Item2SePlay(BS_SE_LAUGH, -1);
    BsMot(BS_MOT_LAUGH, 6, TRUE);
    bsIdleAfter = FALSE;
    BS_SLEEP(30);
}

static void BsBowserObj(OMOBJ *obj)
{
    if (BoardIsKill() || bsBowserMdl < 0) {
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (bsIdleAfter && BoardModelMotionEndCheck(bsBowserMdl)) {
        bsIdleAfter = FALSE;
        BoardModelMotionShiftSet(bsBowserMdl, BS_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
}

/* func_800614B4 / func_8006135C: the coins count on the status, one a frame */
static void BsCoins(const s32 *delta)
{
    s32 left[4], i, any, sum = 0;

    for (i = 0; i < 4; i++) {
        left[i] = delta[i];
        sum += delta[i];
        if (left[i] < 0 && -left[i] > BoardPlayerCoinsGet(i)) {
            left[i] = -BoardPlayerCoinsGet(i);
        }
    }
    do {
        any = 0;
        for (i = 0; i < 4; i++) {
            if (left[i] > 0) {
                BoardPlayerCoinsAdd(i, 1);
                left[i]--;
                any = 1;
            }
            else if (left[i] < 0) {
                BoardPlayerCoinsAdd(i, -1);
                left[i]++;
                any = 1;
            }
        }
        if (any) {
            HuAudFXPlay(sum > 0 ? 7 : 14);
            HuPrcSleep(3);
        }
    } while (any);
}

/* func_8005A4EC(player, 4): the player's pad shakes */
static void BsVibrate(s32 player)
{
    omVibrate(player, 12, 6, 6);
}

/* ---- the roulette ---- */
static void BsSprPos(s16 grp, float x, float y)
{
    HuSprGrpPosSet(grp, 288.0f + (x - 160.0f) * 2.0f, y * 2.0f);
}

static s16 BsSprCreate(s32 file, s16 prio)
{
    s16 grp = HuSprGrpCreate(1);
    s16 spr;

    BoardSpriteCreate(BS_FILE(file), prio, NULL, &spr);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprAttrSet(grp, 0, HUSPR_ATTR_LINEAR);
    return grp;
}

static void BsWinColor(s32 i, u8 r, u8 g, u8 b)
{
    GXColor col;

    col.r = r;
    col.g = g;
    col.b = b;
    col.a = 0xFF;
    HuWinBGColSet(bsRoul.win[i], &col);
}

/* func_800890CC(win, 0x258 + event): Coins for Bowser shows its price */
static void BsWinText(s32 i)
{
    s32 ev = bsRoul.slot[i];

    if (ev == BS_EV_COINS) {
        HuWinInsertMesSet(bsRoul.win[i], BsNum(BsCoinAmount(0, bsPlayer)), 0);
    }
    HuWinMesSet(bsRoul.win[i], Mp2MesGet(0x258 + ev));
}

/* D_80105B60: the windows at (64, -206 + 20 i) 200 x 20, sliding down by the obj's y (MP2 320 x 240) */
static void BsRouletteDraw(void)
{
    BsRoulette *r = &bsRoul;
    s32 i;

    for (i = 0; i < 5; i++) {
        HuWinPosSet(r->win[i], 288.0f + (64.0f - 160.0f) * 2.0f, (-206.0f + i * 20.0f + r->y) * 2.0f);
    }
    BsSprPos(r->panel, 164.0f, -206.0f + 50.0f + r->y);
    BsSprPos(r->title, 164.0f, -206.0f - 30.0f + r->y);
    for (i = 0; i < 2; i++) {
        BsSprPos(r->flame[i], 64.0f + i * 200.0f, -206.0f - 40.0f + r->y);
    }
}

/* func_80104570 + func_801041E4 */
static void BsRouletteSetup(void)
{
    BsRoulette *r = &bsRoul;
    s32 i, v, a, b, prev = -1;

    memset(r, 0, sizeof(*r));
    for (i = 0; i < 5; i++) {
        if (i < 2) {
            r->slot[i] = BS_EV_COINS;
        }
        else if (i == 2) {
            r->slot[i] = BS_EV_JOKE + (BoardRandMod(256) & 3);
        }
        else {
            do {
                v = BoardRandMod(256) % 150;
                if (v < 50) {
                    r->slot[i] = BS_EV_POTLUCK;
                }
                else if (v < 90) {
                    r->slot[i] = BS_EV_CHANCE;
                }
                else if (v < 120) {
                    r->slot[i] = BS_EV_REVOLUTION;
                }
                else if (Mp2BombAround() || v < 140) { /* func_8004E94C: Bowser is coming already */
                    r->slot[i] = BS_EV_TOADS;
                }
                else {
                    r->slot[i] = BS_EV_APPEAR;
                }
            } while (i == 4 && r->slot[4] == prev);
            if (i == 3) {
                prev = r->slot[3];
            }
        }
    }
    /* ten 'swaps' as MP2 writes them: a = b, then b = a (the second copy keeps b), so a window's event can turn
       up twice and another's go */
    for (i = 0; i < 10; i++) {
        do {
            a = BoardRandMod(256) % 5;
            b = BoardRandMod(256) % 5;
        } while (a == b);
        r->slot[a] = r->slot[b];
    }
    for (i = 0; i < 5; i++) {
        r->win[i] = HuWinCreate(0.0f, -200.0f, 400, 40, 0);
        HuWinMesSpeedSet(r->win[i], 0);
        HuWinPriSet(r->win[i], 0x5DE);
        BsWinColor(i, 0x40, 0x40, 0x80);
        BsWinText(i);
    }
    r->panel = BsSprCreate(MP2_FILE_BS_PANEL, 0x5E0);
    HuSprColorSet(r->panel, 0, 0, 0, 0);
    r->title = BsSprCreate(MP2_FILE_BS_TITLE, 0x5DC);
    for (i = 0; i < 2; i++) {
        r->flame[i] = BsSprCreate(MP2_FILE_BS_FLAME, 0x5DC);
        HuSprColorSet(r->flame[i], 0, 0xFF, 0, 0);
    }
    r->hand = -1;
    r->help = -1;
    r->state = 3;
    BsRouletteDraw();
}

/* func_8010401C */
static void BsRouletteKill(void)
{
    BsRoulette *r = &bsRoul;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (r->win[i] >= 0) {
            HuWinKill(r->win[i]);
            r->win[i] = -1;
        }
    }
    if (r->help >= 0) {
        HuWinKill(r->help);
        r->help = -1;
    }
    if (r->panel >= 0) {
        HuSprGrpKill(r->panel);
        HuSprGrpKill(r->title);
        HuSprGrpKill(r->flame[0]);
        HuSprGrpKill(r->flame[1]);
        r->panel = -1;
    }
    if (r->hand >= 0) {
        HuSprGrpKill(r->hand);
        r->hand = -1;
    }
}

/* func_80102E84: the tick, at most every fourth MP2 frame */
static void BsTick(void)
{
    if (bsFrame >= bsRoul.tickLast + 4) {
        Item2SePlay(BS_SE_TICK, -1);
        bsRoul.tickLast = bsFrame;
    }
}

/* func_80102ED0 (asm), one MP2 frame */
static void BsRouletteStep(void)
{
    BsRoulette *r = &bsRoul;
    float size[2];
    s32 i, s2, v;

    switch (r->state) {
        case 0: /* slides down */
            r->y += 16.0f;
            BsRouletteDraw();
            if (r->y < 288.0f) {
                break;
            }
            BsTick();
            /* D_80105D6A: "A: Stop the roulette" at (95, 200) 130 x 20 */
            HuWinMesMaxSizeGet(1, size, Mp2MesGet(0x27C));
            r->help = HuWinCreate(288.0f - size[0] / 2, 400.0f - size[1] / 2, size[0], size[1], 0);
            HuWinMesSpeedSet(r->help, 0);
            HuWinMesSet(r->help, Mp2MesGet(0x27C));
            r->state = 1;
            r->speed = 0.5f;
            r->acc = -1.0f;
            r->dir = 0;
            r->cur = 0;
            r->count = 0;
            r->stop = FALSE;
            /* Bowser's nudge: 30% none, 15% one on, 18% two, 10% three, 5% four, 10% one back, 7% two back, 5% three */
            v = BoardRandMod(256);
            r->cheat = (v < 77) ? 0 : (v < 116) ? 1 : (v < 162) ? 2 : (v < 187) ? 3 : (v < 200) ? 4
                     : (v < 226) ? -1 : (v < 244) ? -2 : -3;
            r->bias = r->cheat;
            r->rigged = (BoardRandMod(256) % 50) == 25; /* 1 in 50: he aims at the joke */
            if (r->rigged) {
                for (i = 0; i < 4 && r->slot[i] < BS_EV_JOKE; i++) {
                }
                r->target = BsMod5(i - (s32)r->bias);
            }
            v = BoardRandMod(256);
            r->slowRate = (v < 154) ? 20 : (v < 231) ? 14 : 8;
            r->hand = BsSprCreate(MP2_FILE_BS_HAND, 0x5DA);
            r->slowing = 0;
            break;

        case 1: /* spins */
            if (!r->stop) {
                if (GWPlayer[bsPlayer].com || (HuPadBtnDown[GWPlayer[bsPlayer].port] & PAD_BUTTON_A)) {
                    r->stop = TRUE;
                }
                if (r->stop && r->help >= 0) {
                    HuWinKill(r->help);
                    r->help = -1;
                }
                if (!r->rigged) { /* the next window that is no joke, less Bowser's nudge */
                    for (i = 0;; i++) {
                        s2 = BsMod5(i + r->cur);
                        if (r->slot[s2] < BS_EV_JOKE || i >= 5) {
                            break;
                        }
                    }
                    r->target = BsMod5(s2 - (s32)r->bias);
                }
            }
            if (r->slowing) {
                r->speed = r->slowRate / 100.0f;
            }
            r->acc += r->speed;
            if (r->acc >= 1.0f) {
                if (r->count != 0 && r->speed <= 0.08f) {
                    r->count--;
                }
                r->acc -= 1.0f;
                if (r->dir == 0) {
                    r->cur = (r->cur + 1) % 5;
                }
                else if (--r->cur < 0) {
                    r->cur = 4;
                }
                BsTick();
            }
            for (i = 0; i < 5; i++) {
                if (i == r->cur) {
                    BsWinColor(i, 0, 0xC8, 0);
                }
                else {
                    BsWinColor(i, 0x40, 0x40, 0x80);
                }
            }
            if (r->stop && (r->cur == r->target || r->speed < 1.0f) && !r->slowing) {
                r->speed -= 0.01f;
            }
            if (r->speed > 0.08f && !r->slowing) {
                break;
            }
            if (!r->slowing) {
                r->speed = 0.08f;
            }
            if (r->cur != r->target || r->count != 0 || r->acc + r->speed < 1.0f) {
                break;
            }
            if ((r->bias > 0.0f) ? (r->bias <= 0.5f) : (-r->bias <= 0.5f)) {
                BsVibrate(bsPlayer);
                r->state = 2;
                r->count = 60;
                BsWinColor(r->cur, 0xFE, 0xFF, 0xD0);
                HuWinMesPalSet(r->win[r->cur], 7, 0x40, 0x40, 0x40);
                BsWinText(r->cur);
                break;
            }
            r->slowing = 1; /* the nudge: one more window on (or back) */
            if (r->bias >= 0.5f) {
                r->bias -= 1.0f;
                r->target = (r->target + 1) % 5;
            }
            else {
                r->bias += 1.0f;
                r->dir = 1;
                if (--r->target < 0) {
                    r->target = 4;
                }
            }
            break;

        case 2: /* the hand points at it */
            if (r->count == 0) {
                r->state = 4;
                HuSprGrpKill(r->hand);
                r->hand = -1;
                break;
            }
            r->count--;
            r->handFrame += 1.0f;
            if (r->handFrame >= 13.0f) {
                r->handFrame -= 13.0f;
            }
            break;

        case 4: /* slides back up */
            r->y -= 32.0f;
            BsRouletteDraw();
            if (r->y <= 0.0f) {
                r->result = r->slot[r->target];
                r->state = -1;
            }
            break;
    }
    if (r->hand >= 0) {
        for (i = 0; i < 3 && r->handFrame >= bsHandOfs[i][0]; i++) {
        }
        BsSprPos(r->hand, 50.0f + bsHandOfs[i][1], 94.0f + r->cur * 20.0f);
    }
}

static s32 BsRouletteRun(void)
{
    bsRoul.state = 0;
    while (bsRoul.state >= 0) {
        bsFrame++;
        BsRouletteStep();
        HuPrcSleep(2);
    }
    BsRouletteKill();
    return bsRoul.result;
}

/* ---- the events (D_80105C2C) ---- */
static void BsEvCoins(void) /* func_80104AEC */
{
    s32 n = BsCoinAmount(0, bsPlayer);
    s32 have = BoardPlayerCoinsGet(bsPlayer);
    s32 mes = 0x263, after = 0x264;
    s32 d[4] = { 0, 0, 0, 0 };

    if (have < n) {
        mes = 0x265;
        after = 0x266;
        if (have <= 0) {
            mes = 0x267; /* none: Bowser gives 10 */
            after = 0x268;
            n = -10;
        }
    }
    BsSay(mes, BsNum(n < 0 ? -n : n));
    BoardStatusShowSet(bsPlayer, 1); /* func_80105B24 */
    BS_SLEEP(20);
    BsRoar();
    BS_SLEEP(14);
    BsVibrate(bsPlayer);
    d[bsPlayer] = -n;
    BsCoins(d);
    BS_SLEEP(45);
    BsSay(after, 0);
    BsLaugh();
}

static void BsEvPotluck(void) /* func_80104D6C */
{
    s32 n = BsCoinAmount(1, bsPlayer);
    s32 mes = 0x269, after = 0x26A, none = 0, d[4], i;

    for (i = 0; i < 4; i++) {
        if (BoardPlayerCoinsGet(i) < n) {
            mes = 0x26B;
            after = 0x26C;
        }
        none += BoardPlayerCoinsGet(i) == 0;
    }
    if (none == 4) {
        mes = 0x26D; /* nobody has any: Bowser gives each 10 */
        after = 0x26E;
        n = -10;
    }
    BsSay(mes, BsNum(n < 0 ? -n : n));
    BoardStatusShowSetAll(1);
    BS_SLEEP(20);
    BsRoar();
    BS_SLEEP(14);
    for (i = 0; i < 4; i++) {
        BsVibrate(i);
        d[i] = -n;
    }
    BsCoins(d);
    BS_SLEEP(45);
    BsSay(after, 0);
    BsLaugh();
}

static void BsEvChance(void) /* func_80105088: on to Chance Time (overlay 0x34) once out of the scene */
{
    BsSay(0x26F, 0);
    BsRoar();
    BS_SLEEP(20);
}

static void BsEvRevolution(void) /* func_80105150 */
{
    s32 total = 0, d[4], i, k;

    for (i = 0; i < 4; i++) {
        total += BoardPlayerCoinsGet(i);
    }
    if (total == 0) {
        BsSay(0x274, 0);
        BsSay(0x275, 0);
        BsLaugh();
        return;
    }
    BsSay(0x272, 0);
    BoardStatusShowSetAll(1);
    BS_SLEEP(20);
    BsRoar();
    BS_SLEEP(20);
    total /= 4;
    Item2SePlay(BS_SE_REVO, -1);
    /* func_80060034: the four statuses flash through the colours, 60 + 30 MP2 frames around the share-out */
    for (k = 0; k < 60; k++) {
        BS_SLEEP(1);
    }
    for (i = 0; i < 4; i++) {
        if (BoardPlayerCoinsGet(i) > total) {
            BsVibrate(i);
        }
        d[i] = total - BoardPlayerCoinsGet(i);
    }
    BsCoins(d);
    BS_SLEEP(30);
    BS_SLEEP(45);
    BsSay(0x273, 0);
    BsLaugh();
}

/* func_80105A10 / the end of func_8010565C: SE 0x350, the roar, he whirls round (obj +0x30 += 120 each MP2 frame
   for 20 frames) and is gone */
static void BsRunOff(void)
{
    float rot = 0.0f;
    s32 i;

    Item2SePlay(BS_SE_RUN, -1);
    BsMot(BS_MOT_ROAR, 2, FALSE);
    bsIdleAfter = FALSE;
    BS_SLEEP(18);
    for (i = 0; i < 40; i++) {
        rot += 60.0f;
        BoardModelRotYSet(bsBowserMdl, rot);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(bsBowserMdl, 0);
}

static void BsEvAppear(void) /* func_8010565C */
{
    BsSay(0x276, 0);
    BsSay(0x277, 0);
    BsRunOff();
    BsSay(0x278, 0);
    MP2_FLAGS |= MP2_FLAG_BOMB; /* D_800F8D16 = 1: Bowser comes onto the board at the end of the turn */
}

static void BsEvJoke(void) /* func_80105A10 */
{
    BS_SLEEP(60);
    BsRunOff();
    BsSay(0x27B, 0);
}

static void BsEvToads(void) /* func_80105870 */
{
    BsSay(0x279, 0);
    Item2SePlay(BS_SE_TOADS, -1);
    BsRoar();
    BS_SLEEP(20);
}

/* the scene: picture, Bowser and the roulette in, out again (func_80102A08 / func_80102D54) */
static void *bsScene;
static OMOBJ *bsObj;

static void BsWipe(s32 mode, s32 frames)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, frames);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static void BsSceneShow(void)
{
    static const Vec eye = { 0.0f, BS_OFS_Y + 33.5f * BS_U, 388.5f * BS_U };
    static const Vec look = { 0.0f, BS_OFS_Y + 63.0f * BS_U, 0.0f };

    Mp3SceneSet(bsScene, BS_FOV, (Vec *)&eye, (Vec *)&look, 80.0f * BS_U, 8000.0f * BS_U);
}

static void BsSceneOpen(void)
{
    BoardStatusShowSetAll(0);
    bsScene = HuDataSelHeapReadNum(BS_FILE(MP2_FILE_BS_SCENE), HU_MEMNUM_OVL, HEAP_MODEL);
    bsBowserMdl = BoardModelCreate(BS_FILE(MP2_FILE_BS_BOWSER), (s32 *)bsBowserMot, 0);
    BoardModelScaleSet(bsBowserMdl, BS_BOWSER_SCALE, BS_BOWSER_SCALE, BS_BOWSER_SCALE);
    BoardModelPosSet(bsBowserMdl, 0.0f, BS_OFS_Y, 0.0f);
    BoardModelRotYSet(bsBowserMdl, 0.0f);
    BoardModelMotionStart(bsBowserMdl, BS_MOT_IDLE, HU3D_MOTATTR_LOOP);
    bsIdleAfter = FALSE;
    bsObj = omAddObjEx(boardObjMan, 0x101, 0, 0, -1, BsBowserObj);
    BsSceneShow();
}

static void BsSceneClose(void)
{
    if (bsRoul.panel >= 0 && bsRoul.state >= 0) {
        BsRouletteKill();
    }
    Mp3SceneSet(NULL, 0.0f, NULL, NULL, 0.0f, 0.0f);
    if (bsBowserMdl >= 0) {
        BoardModelKill(bsBowserMdl);
        bsBowserMdl = -1;
    }
    if (bsObj != NULL) {
        omDelObjEx(boardObjMan, bsObj);
        bsObj = NULL;
    }
    if (bsScene != NULL) {
        HuDataClose(bsScene);
        bsScene = NULL;
    }
}

/* the board's camera and the players back where they stand */
static void BsBoardBack(void)
{
    Vec pos;
    s32 i;

    for (i = 0; i < 4; i++) {
        BoardSpacePosGet(0, GWPlayer[i].space_curr, &pos);
        BoardPlayerPosSetV(i, &pos);
        if (i != GWSystem.player_curr) {
            BoardPlayerCornerPosSet(i);
        }
    }
    BoardCameraTargetPlayerSet(GWSystem.player_curr);
    BoardCameraMotionWait();
    BoardStatusShowSetAll(1);
}

/* Multiplying Toads on the board (the board overlay's entry 4 + func_80102A44): a new star order from a random
   one, the first spot's star, Baby Bowser at the last spot dressed as Toad; the camera shows both */
static void BsToadsOnBoard(void)
{
    BsBoardBack();
    BsWipe(WIPE_MODE_IN, 0x20);
    Mp2ToadsMultiply();
    BoardCameraTargetSpaceSet(BoardSpaceStarGetCurr());
    BoardCameraMotionWait();
    Item2SePlay(BS_SE_TOADS, -1);
    BS_SLEEP(45);
    Mp2BabyBowserFocus();
    BS_SLEEP(45);
    BsWipe(WIPE_MODE_OUT, 0x20);
}

void Mp2BowserExec(s32 player)
{
    s32 ev;

    bsPlayer = player;
    bsRoul.panel = -1;
    bsRoul.state = -1;
    BoardAudSeqPause(0, 1, 1000);
    BsWipe(WIPE_MODE_OUT, 0x20);
    BsSceneOpen();
    BsRouletteSetup();
    BoardMusStartFallback(1, BS_MUS_STREAM, BS_MUS_MP4, 0x7F, 0);
    BsWipe(WIPE_MODE_IN, 0x20);
    BS_SLEEP(16);
    Item2SePlay(BS_SE_HELLO, -1);
    BsSay(0x262, BoardPlayerGetCharMess(player));
    Item2SePlay(BS_SE_ROAR, -1);
    BsMot(BS_MOT_ROAR, 8, FALSE);
    bsIdleAfter = TRUE;
    BS_SLEEP(20);
    ev = BsRouletteRun();
    OSReport("mp2 bowser: player %d, windows %d %d %d %d %d, event %d\n", player, bsRoul.slot[0], bsRoul.slot[1],
        bsRoul.slot[2], bsRoul.slot[3], bsRoul.slot[4], ev);
    switch (ev) {
        case BS_EV_COINS:
            BsEvCoins();
            break;
        case BS_EV_POTLUCK:
            BsEvPotluck();
            break;
        case BS_EV_CHANCE:
            BsEvChance();
            break;
        case BS_EV_REVOLUTION:
            BsEvRevolution();
            break;
        case BS_EV_APPEAR:
            BsEvAppear();
            break;
        case BS_EV_TOADS:
            BsEvToads();
            break;
        default:
            BsEvJoke();
            break;
    }
    if (ev == BS_EV_TOADS) { /* out to the board and back into the scene (D_800CD414 == 1: event 10) */
        BsWipe(WIPE_MODE_OUT, 0x20);
        Mp3SceneSet(NULL, 0.0f, NULL, NULL, 0.0f, 0.0f);
        BsToadsOnBoard();
        BoardStatusShowSetAll(0);
        BoardModelMotionStart(bsBowserMdl, BS_MOT_IDLE, HU3D_MOTATTR_LOOP);
        BsSceneShow();
        BsWipe(WIPE_MODE_IN, 0x20);
        BS_SLEEP(16);
        BsSay(0x27A, 0); /* func_80105948 */
        BsLaugh();
    }
    BsWipe(WIPE_MODE_OUT, 0x28); /* InitFadeOut(3, 0x14) */
    BoardAudSeqFadeOut(1, 1000);
    BsSceneClose();
    BsBoardBack();
    BoardAudSeqPause(0, 0, 1000);
    BsWipe(WIPE_MODE_IN, 0x20);
    if (ev == BS_EV_CHANCE) {
        Mp2ChanceExec(player, TRUE); /* MP2: _SetFlag(0x45), overlay 0x34 */
    }
}

/* ---- Bowser's turn on the board ----------------------------------------------------------------------------------
   After an Appearing Act (MP2_FLAG_BOMB) or while someone holds a Bowser Bomb (func_8004E94C), MP2's turn loop
   (main func_800650F0) gives Bowser a turn of his own after the 4th player (GwSystem.unk1E = 4), before the
   minigame. Every board overlay carries the same three hooks (Western Land: func_8010EB88 start, func_8010F430 each
   space he steps on, func_8010F1FC end); only the land's Bowser (main D_800CC128 models 0x66-0x6B), his face and his
   lines (D_80112584 / D_8011259C, the same 6-entry tables in each overlay) differ:
     start  the Bomb's holder loses it (player +0x19 = -1); Multiplying Toads ends (func_80108C0C: D_800F8D12 = 0);
            smoke (model 0x6F) swaps Baby Bowser for Bowser on Baby Bowser's star spot; line +1
     roll   three Dice Blocks (func_800495D8(4, 3)), 1-10 each
     step   everyone on the space he reaches gives him ALL their coins: line +2..+5 by how many (4 = the
            hootenanny line), +6 / +7 when they have none
     end    smoke, Bowser is gone, line +8 (no face) */
#define LB_U (0.1f * MP3_BOARD_UNIT) /* MP2_MDL_SCALE (mp2common.c): the picture boards' model size */
#define LB_MOT_IDLE 0  /* MP2 -1: the model's own */
#define LB_MOT_WALK 1  /* MP2 0 */
#define LB_MOT_TAUNT 6 /* MP2 5: the land's own */
#define LB_SE_ITEM 0x375
#define LB_SE_ROAR 0x123

static const s16 lbMesBase[6] = { 0x2C5, 0x2DC, 0x2FA, 0x317, 0x337, 0x357 };
static const s32 lbMot[] = {
    BS_FILE(MP2_FILE_LB_MOT + 0), BS_FILE(MP2_FILE_LB_MOT + 1), BS_FILE(MP2_FILE_LB_MOT + 2),
    BS_FILE(MP2_FILE_LB_MOT + 3), BS_FILE(MP2_FILE_LB_MOT + 4), BS_FILE(MP2_FILE_LB_MOT + 5), DATA_NUM_LISTEND
};
static s16 lbMdl = -1;

static s32 LbMes(s32 k)
{
    s32 land = GWBoardCustomGet() - GW_BOARD_CUSTOM_MP2_FIRST;

    if (land < 0 || land > 5) {
        land = 0;
    }
    return lbMesBase[land] + k;
}

static void LbSay(s32 k, s32 portrait, const u32 *ins, s32 n)
{
    s32 i;

    BoardWinCreate(2, Mp2MesGet(LbMes(k)), portrait);
    for (i = 0; i < n; i++) {
        BoardWinInsertMesSet(ins[i], i);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static void LbMotion(s32 mot)
{
    BoardModelMotionShiftSet(lbMdl, mot, 0.0f, 8.0f, (mot == LB_MOT_TAUNT) ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP);
}

/* func_80056658 + func_80056B78: turn to face the camera over 8 MP2 frames */
static void LbFaceCamera(void)
{
    Vec pos, eye;
    float from, to, d;
    s32 t;

    BoardModelPosGet(lbMdl, &pos);
    BoardCameraPosGet(&eye);
    to = atan2d(eye.x - pos.x, eye.z - pos.z);
    from = BoardModelRotYGet(lbMdl);
    d = to - from;
    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    for (t = 1; t <= 16; t++) {
        BoardModelRotYSet(lbMdl, from + d * t / 16.0f);
        HuPrcVSleep();
    }
}

/* func_8010F430: everyone on Bowser's space gives him all their coins */
static void LbCatch(s32 space)
{
    s32 who[4];
    u32 names[4];
    s32 n = 0, total = 0, i;

    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].space_curr == space) {
            names[n] = BoardPlayerGetCharMess(i);
            who[n++] = i;
            total += BoardPlayerCoinsGet(i);
        }
    }
    if (n == 0) {
        return;
    }
    LbMotion(LB_MOT_IDLE);
    LbFaceCamera();
    Item2SePlay(LB_SE_ROAR, -1);
    if (total > 0) {
        LbSay(1 + n, MP2_FACE_LAND_BOWSER, names, n);
        for (i = 0; i < n; i++) {
            omVibrate(who[i], 12, 6, 6);
            BoardPlayerMotionShiftSet(who[i], 6, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP2 4/3: the hurt move */
            if (BoardPlayerCoinsGet(who[i]) > 0) {
                BoardPlayerCoinsAdd(who[i], -BoardPlayerCoinsGet(who[i]));
            }
        }
        HuAudFXPlay(0xF);
        LbMotion(LB_MOT_TAUNT);
        BS_SLEEP(30);
        for (i = 0; i < n; i++) {
            BoardPlayerIdleSet(who[i]);
        }
    }
    else if (n == 1) {
        LbSay(6, MP2_FACE_LAND_BOWSER, names, 1);
    }
    else {
        LbSay(7, MP2_FACE_LAND_BOWSER, NULL, 0);
    }
    LbMotion(LB_MOT_WALK);
}

/* the next space on his way: a junction is taken at random; Toad's and the decoration spaces beside the path are
   not on it */
/* the board's fixed ways for Bowser (gates stay shut, tolls unpaid: the overlays' events for player "4") */
static s32 (*mp2LbWay)(s32 space);

void Mp2BowserWaySet(s32 (*way)(s32 space))
{
    mp2LbWay = way;
}

static s32 LbNext(s32 space, s32 back)
{
    BoardSpace *s, *t;
    s32 cand[BOARD_SPACE_LINKMAX + 1];
    s32 n = 0, i;

    if (mp2LbWay != NULL && (i = mp2LbWay(space)) > 0) {
        return i;
    }
    Mp3NavApply(space, back);
    s = BoardSpaceGet(0, space);
    if (s == NULL) {
        return -1;
    }
    for (i = 0; i < s->link_cnt && i <= BOARD_SPACE_LINKMAX; i++) {
        t = BoardSpaceGet(0, s->link[i]);
        if (t != NULL && !(t->flag & 0x06000000)) {
            cand[n++] = s->link[i];
        }
    }
    return (n > 0) ? cand[BoardRandMod(n)] : -1;
}

void Mp2BowserTurn(void)
{
    s16 baby = Mp2BabyBowserMdlGet();
    s32 holder = -1, i, t, steps, space, next, back = 0, spot;
    Vec from, to, p;

    if (!Mp2BombAround() || BowserModeIsActive()) {
        return;
    }
    OSReport("mp2: Bowser's turn (%s)\n", (MP2_FLAGS & MP2_FLAG_BOMB) ? "Appearing Act" : "Bowser Bomb");
    /* the Bomb's holder: it goes off */
    if (Item2On()) {
        for (i = 0; i < 4; i++) {
            if (GWPlayer[i].items[0] == ITEM2_ITEM(ITEM2_BOWSER_BOMB)) {
                if (holder < 0) {
                    holder = i;
                }
            }
        }
    }
    if (holder >= 0) {
        BoardCameraTargetPlayerSet(holder);
        BoardCameraMotionWait();
        BS_SLEEP(20);
        Item2SePlay(LB_SE_ITEM, -1);
        BoardPlayerItemRemove(holder, 0);
        BS_SLEEP(20);
    }
    spot = (MP2_BABY_SPOT < MP2_STAR_NUM) ? MP2_BABY_SPOT : MP2_STAR_ORDER(MP2_STAR_CUR);
    if (baby != -1) {
        BoardCameraTargetModelSet(baby);
        BoardCameraMotionWait();
    }
    if (MP2_FLAGS & MP2_FLAG_FAKE) {
        Mp2Puff(baby, -1, -1, Mp2ToadsBack);
        BS_SLEEP(30);
    }
    for (i = 0; i < 4; i++) {
        BoardPlayerIdleSet(i);
    }
    lbMdl = BoardModelCreate(BS_FILE(MP2_FILE_LB), (s32 *)lbMot, 0);
    if (lbMdl == -1) {
        MP2_FLAGS &= ~MP2_FLAG_BOMB;
        return;
    }
    BoardModelScaleSet(lbMdl, 0.7f * LB_U, 0.7f * LB_U, 0.7f * LB_U); /* model table 0x66: scale 0.7 */
    BoardModelLayerSet(lbMdl, 2);
    if (baby != -1) {
        BoardModelPosGet(baby, &from);
        BoardModelRotYSet(lbMdl, BoardModelRotYGet(baby));
    }
    else {
        BoardSpacePosGet(0, Mp2StarSpaceGet(spot), &from);
    }
    BoardModelPosSetV(lbMdl, &from);
    BoardModelVisibilitySet(lbMdl, 0);
    BoardModelMotionStart(lbMdl, LB_MOT_IDLE, HU3D_MOTATTR_LOOP);
    BoardAudSeqFadeOut(0, 500);
    Mp2Puff(baby != -1 ? baby : lbMdl, baby, lbMdl, NULL);
    BoardMusStartFallback(1, 0x200 + 0x3C, BS_MUS_MP4, 127, 0); /* main func_800650F0: PlayMusic(0x3C) */
    /* onto the star spot (func_80056D80, 10 MP2 frames) */
    space = Mp2StarSpaceGet(spot);
    BoardSpacePosGet(0, space, &to);
    LbFaceCamera();
    LbMotion(LB_MOT_WALK);
    BoardModelRotYSet(lbMdl, atan2d(to.x - from.x, to.z - from.z));
    for (t = 1; t <= 20; t++) {
        p.x = from.x + (to.x - from.x) * t / 20.0f;
        p.y = from.y + (to.y - from.y) * t / 20.0f;
        p.z = from.z + (to.z - from.z) * t / 20.0f;
        BoardModelPosSetV(lbMdl, &p);
        HuPrcVSleep();
    }
    LbMotion(LB_MOT_IDLE);
    BoardCameraTargetModelSet(lbMdl);
    BoardCameraMotionWait();
    LbFaceCamera();
    LbMotion(LB_MOT_TAUNT);
    BS_SLEEP(30);
    Item2SePlay(LB_SE_ROAR, -1);
    LbSay(1, MP2_FACE_LAND_BOWSER, NULL, 0);
    LbMotion(LB_MOT_IDLE);
    /* three Dice Blocks */
    steps = Item2BombDice(lbMdl);
    OSReport("mp2: Bowser rolls %d\n", steps);
    LbMotion(LB_MOT_WALK);
    while (steps > 0) {
        next = LbNext(space, back);
        if (next < 0) {
            break;
        }
        BoardSpacePosGet(0, space, &from);
        BoardSpacePosGet(0, next, &to);
        BoardModelRotYSet(lbMdl, atan2d(to.x - from.x, to.z - from.z));
        for (t = 1; t <= 20; t++) {
            p.x = from.x + (to.x - from.x) * t / 20.0f;
            p.y = from.y + (to.y - from.y) * t / 20.0f;
            p.z = from.z + (to.z - from.z) * t / 20.0f;
            BoardModelPosSetV(lbMdl, &p);
            HuPrcVSleep();
        }
        back = space;
        space = next;
        if (BoardSpaceTypeGet(0, space) != 0) {
            steps--;
        }
        LbCatch(space);
    }
    /* func_8010F1FC: he's gone */
    LbMotion(LB_MOT_IDLE);
    LbFaceCamera();
    BoardAudSeqFadeOut(1, 1000);
    Mp2Puff(lbMdl, lbMdl, -1, NULL);
    BoardModelKill(lbMdl);
    lbMdl = -1;
    BoardMusStartBoard();
    LbSay(8, -1, NULL, 0);
    MP2_FLAGS &= ~MP2_FLAG_BOMB;
    Mp2BabyBowserShow(TRUE);
    Mp3NavApply(space, back);
}
