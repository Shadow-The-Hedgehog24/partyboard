/* Pirate Land (Mario Party 2 board 2, ROM board overlay 0x41, space file MainFS 10/65, picture HVQ dir 10, song 9).
   MP2 boards thread 12-21, ported from the MP2 decomp overlay (m2c of ovl_41, notes mp2-port/boards/RESEARCH.md).
   Data: data/w52.bin (mp2-port/boards/tools/make_w5n.py <rom> 1 ...).
   Board events: two Skeleton Key gates (119 / 121), two bid tolls (120 / 122, the price only goes up), the ride on
   the back of the sea creature from the Blue Spaces 3 / 20 / 29, and the two cannons (Happening Spaces 9 12 15 60
   63 and 25 47). */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/mp2board.h"
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/board/window.h"
#include "game/board/com.h"
#include "game/board/view.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/wipe.h"
#include "game/window.h"
#include "game/pad.h"
#include "ext_math.h"
#include "dolphin/os.h"
#include "stdio.h"

#define MP4(mp2) ((mp2) + 1)
#define PL_U MP3_BOARD_UNIT
#define PL_MDL (0.1f * MP3_BOARD_UNIT) /* model scale 1.0 x the picture camera's 0.1, MP4 units */
#define PL_SLEEP(mp2Frames) HuPrcSleep((mp2Frames) * 2)

/* the board's own models (make_w5n.py BOARDS[1]) */
#define PL_FILE_GATE (MP2_FILE_BOARD + 0)  /* model 0x7C = 0A/0x19F, its MTN1 (doors swing 90) baked: 100 frames */
#define PL_FILE_PILE (MP2_FILE_BOARD + 1)  /* model 0x0B = 8/0xBD, the toll's coin pile */
#define PL_FILE_RIDER (MP2_FILE_BOARD + 2) /* model 0x7E = 0A/0x1A4, the sea creature */
#define PL_FILE_RING (MP2_FILE_BOARD + 3)  /* model 0x7D = 0A/0x1A3, the water ring around it */
#define PL_FILE_BALL (MP2_FILE_BOARD + 4)  /* model 0x7F = 0A/0x1A5, the cannon ball */
#define PL_FACE_KEY MP2_FACE_BOARD(0)      /* MP2 face 0x14: the Skeleton Key */
#define PL_FACE_RIDER MP2_FACE_BOARD(1)    /* 0x17 */
#define PL_FACE_TOLL MP2_FACE_BOARD(2)     /* 0x18 */

/* board state (MP2 D_800F8CE4 s16[1], [2]: the toll prices) */
#define PL_PRICE_HI(k) (GWSystem.board_data[MP2_BOARD_DATA + (k) * 2])
#define PL_PRICE_LO(k) (GWSystem.board_data[MP2_BOARD_DATA + (k) * 2 + 1])

/* D_80110A94 star spots, D_80110AA4 Toads, D_80110A60 order, D_80110A70 keep, D_80110A80 never Baby Bowser */
static const Mp2StarDef plStar = {
    { 2, 19, 32, 39, 90, 70, 82 },
    { 91, 102, 106, 107, 108, 109, 110 },
    { 0, 1, 2, 3, 4, 5, 6 },
    { 0, 0, 0, 0, 1, 1, 1 },
    { 0, -1, -1, -1 },
};

/* CPU decision trees (mk_mp2_tree.py <rom> 41 65 include/mp2board/pl_tree.inc prefix=Pl ...) */
static s32 PlWork(s32 k);
#include "mp2board/pl_tree.inc"

static void PlSpacePos(s32 mp2, Vec *pos)
{
    BoardSpacePosGet(0, MP4(mp2), pos);
}

static float PlAngle(s32 fromMp2, s32 toMp2)
{
    Vec a, b;

    PlSpacePos(fromMp2, &a);
    PlSpacePos(toMp2, &b);
    return atan2d(b.x - a.x, b.z - a.z);
}

static float PlAngleV(Vec *a, Vec *b)
{
    return atan2d(b->x - a->x, b->z - a->z);
}

static s32 PlPriceGet(s32 k)
{
    return (PL_PRICE_HI(k) << 8) | PL_PRICE_LO(k);
}

static void PlPriceSet(s32 k, s32 v)
{
    PL_PRICE_HI(k) = (u8)(v >> 8);
    PL_PRICE_LO(k) = (u8)v;
}

/* MP2 D_800F8CE4[k] for the trees: [1] and [2] are the toll prices */
static s32 PlWork(s32 k)
{
    return (k == 1 || k == 2) ? PlPriceGet(k - 1) : 0;
}

/* the player turns to face a point over 'frames' MP4 frames (func_80056B78) */
static void PlPlayerTurn(s32 player, float to, s32 frames)
{
    Vec rot;
    float from, d;
    s32 i;

    BoardPlayerRotGet(player, &rot);
    from = rot.y;
    d = to - from;
    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    for (i = 1; i <= frames; i++) {
        BoardPlayerRotYSet(player, from + d * i / frames);
        HuPrcVSleep();
    }
}

/* func_80056D80 + jump velocity: the player hops from where they are to 'to' (MP2: vy 5.5, gravity g a frame) */
static void PlPlayerHop(s32 player, Vec *to, s32 mp2Frames, float g)
{
    Vec from, p;
    s32 i, n = mp2Frames * 2;
    float y = 0.0f, vy = 5.5f;

    BoardPlayerPosGet(player, &from);
    BoardPlayerMotionStart(player, 4, 0); /* the jump */
    for (i = 1; i <= n; i++) {
        float t = (float)i / n;

        if (i & 1) {
            y += vy;
            vy += g;
            if (y < 0.0f) {
                y = 0.0f;
            }
        }
        p.x = from.x + (to->x - from.x) * t;
        p.y = from.y + (to->y - from.y) * t + y * PL_U;
        p.z = from.z + (to->z - from.z) * t;
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
}

/* ---- the gates (func_80106C40 / func_80106F38 at 119 / 121, func_80106660 shuts them at 93 / 94, models
   D_80111F64 at 93 / 94 facing from 84 / 86 to 119 / 121) ---- */
static const s16 plGateSpace[2] = { 119, 121 };
static const s16 plGateOpen[2] = { 93, 94 };
static const s16 plGateShut[2] = { 7, 17 };
static const s16 plGateFace[2][2] = { { 84, 119 }, { 86, 121 } };
static s16 plGateMdl[2] = { -1, -1 };
static u8 plGateIsOpen[2];
#define PL_GATE_END 98.0f /* MTN1 frames 0-49 at 2x */

static void PlGateSwing(s32 k, BOOL open)
{
    float t;

    if (plGateMdl[k] == -1 || plGateIsOpen[k] == open) {
        plGateIsOpen[k] = open;
        return;
    }
    plGateIsOpen[k] = open;
    if (open) {
        Item2SePlay(0x3B0, -1); /* D_80110BF4[Pirate] */
    }
    for (t = 0.0f; t <= PL_GATE_END; t += 2.0f) {
        BoardModelMotionTimeSet(plGateMdl[k], open ? t : PL_GATE_END - t);
        HuPrcVSleep();
    }
}

static void PlGatesCreate(void)
{
    Vec pos;
    s32 k;

    for (k = 0; k < 2; k++) {
        plGateMdl[k] = BoardModelCreate(MP2_FILE_NUM(PL_FILE_GATE), NULL, 0);
        plGateIsOpen[k] = FALSE;
        if (plGateMdl[k] == -1) {
            continue;
        }
        PlSpacePos(plGateOpen[k], &pos);
        BoardModelPosSetV(plGateMdl[k], &pos);
        BoardModelRotYSet(plGateMdl[k], PlAngle(plGateFace[k][0], plGateFace[k][1]));
        BoardModelScaleSet(plGateMdl[k], PL_MDL, PL_MDL, PL_MDL);
        BoardModelMotionStart(plGateMdl[k], 0, 0);
        BoardModelMotionSpeedSet(plGateMdl[k], 0.0f);
        BoardModelMotionTimeSet(plGateMdl[k], 0.0f);
    }
}

static void PlGatesKill(void)
{
    s32 k;

    for (k = 0; k < 2; k++) {
        if (plGateMdl[k] != -1) {
            BoardModelKill(plGateMdl[k]);
            plGateMdl[k] = -1;
        }
    }
}

static s32 PlKeySlot(s32 player)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == ITEM2_ITEM(ITEM2_SKELETON_KEY)
            || GWPlayer[player].items[i] == ITEM3_ITEM(ITEM3_SKELETON_KEY)) {
            return i;
        }
    }
    return -1;
}

static void PlGateExec(s32 player, s32 k)
{
    s32 slot = PlKeySlot(player);
    s32 next = MP4(plGateShut[k]);
    s32 choice, ways[2];

    if (slot >= 0) {
        Mp3PlayerStop(player);
        BoardCameraTargetSpaceSet(MP4(plGateOpen[k]));
        BoardCameraMotionWait();
        while (1) {
            /* func_801069E8: a CPU answers with tree D_80110D28 */
            choice = Mp2Choose(PL_FACE_KEY, 0x13, Mp2ComTreeRun(player, plComGate, PlWork), -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            BoardPlayerItemRemove(player, slot);
            Mp2Say(PL_FACE_KEY, 0x14, -1, -1);
            PlGateSwing(k, TRUE);
            PL_SLEEP(20);
            /* func_80041A74: the way on, through the gate (chain 12 / 8) or past it (chain 2 / 4) */
            ways[0] = MP4(plGateOpen[k]);
            ways[1] = MP4(plGateShut[k]);
            if (GWPlayer[player].com) {
                next = ways[Mp2ComTreeRun(player, k == 0 ? plComGate0Way : plComGate1Way, PlWork) != 0];
            } else {
                Mp3NavLinksSet(MP4(plGateSpace[k]), 2, ways);
                next = BoardPlayerJunctionPick(player);
                if (next != ways[0] && next != ways[1]) {
                    next = ways[0];
                }
            }
            if (next != ways[0]) {
                PlGateSwing(k, FALSE); /* func_80106660: shut again */
            }
        } else {
            Mp2Say(PL_FACE_KEY, 0x15, -1, -1);
        }
        BoardCameraTargetPlayerSet(player);
        BoardCameraMotionWait();
    }
    Mp3NavLinksSet(MP4(plGateSpace[k]), 1, &next);
}

/* ---- the tolls (func_8010EADC at 120 / 122): pay more than the last player paid for the short way. The coin piles
   (model 0x0B at 111 / 112, D_80111F70) show only while someone stands at the toll, (price + 50) / 50 big (max 2) ---- */
static const s16 plTollSpace[2] = { 120, 122 };
static const s16 plTollPaid[2] = { 111, 112 }; /* chain 10 / 6 */
static const s16 plTollFree[2] = { 16, 23 };   /* chain 3 / 5 */
static const s16 plPileFace[2][2] = { { 124, 120 }, { 123, 122 } };
static s16 plPileMdl[2] = { -1, -1 };

static float PlPileSize(s32 k)
{
    float s = (PlPriceGet(k) + 50.0f) / 50.0f;

    return s > 2.0f ? 2.0f : s;
}

static void PlPileScale(s32 k, float s)
{
    s *= PL_MDL;
    BoardModelScaleSet(plPileMdl[k], s, s, s);
}

/* func_8010E7E8: the pile pops up with a fading wobble (sin 0..1080, 24 MP2 frames) */
static void PlPileShow(s32 k)
{
    s32 a;
    float f = 1.0f, base = PlPileSize(k);

    if (plPileMdl[k] == -1) {
        return;
    }
    Item2SePlay(0x36D, -1);
    BoardModelVisibilitySet(plPileMdl[k], 1);
    for (a = 0; a < 1081; a += 45) {
        PlPileScale(k, (sind((float)a) * f + 1.0f) * base);
        PL_SLEEP(1);
        f -= 1.0f / 24.0f;
    }
}

/* func_8010E960: it shrinks away (sin 180..270, 19 MP2 frames) */
static void PlPileHide(s32 k)
{
    s32 a;
    float f = 0.0f, base = PlPileSize(k);

    if (plPileMdl[k] == -1 || !BoardModelVisibilityGet(plPileMdl[k])) {
        return;
    }
    Item2SePlay(0x36E, -1);
    for (a = 180; a < 271; a += 5) {
        PlPileScale(k, (sind((float)a) * f + 1.0f) * base);
        PL_SLEEP(1);
        f += 1.0f / 18.0f;
    }
    BoardModelVisibilitySet(plPileMdl[k], 0);
}

static void PlPilesCreate(void)
{
    Vec pos;
    s32 k;

    for (k = 0; k < 2; k++) {
        plPileMdl[k] = BoardModelCreate(MP2_FILE_NUM(PL_FILE_PILE), NULL, 0);
        if (plPileMdl[k] == -1) {
            continue;
        }
        PlSpacePos(plTollPaid[k], &pos);
        BoardModelPosSetV(plPileMdl[k], &pos);
        BoardModelRotYSet(plPileMdl[k], PlAngle(plPileFace[k][0], plPileFace[k][1]));
        PlPileScale(k, PlPileSize(k));
        BoardModelVisibilitySet(plPileMdl[k], 0);
    }
}

static void PlPilesKill(void)
{
    s32 k;

    for (k = 0; k < 2; k++) {
        if (plPileMdl[k] != -1) {
            BoardModelKill(plPileMdl[k]);
            plPileMdl[k] = -1;
        }
    }
}

/* the tree helpers (func_8010E4B4 .. func_8010E554): coins >= price + n */
static BOOL PlComCoins(s32 k, s32 n)
{
    return BoardPlayerCoinsGet(GWSystem.player_curr) >= PlPriceGet(k) + n;
}
static BOOL PlCom_8010E4B4(void) { return PlComCoins(0, 0x18); }
static BOOL PlCom_8010E4D4(void) { return PlComCoins(0, 0x14); }
static BOOL PlCom_8010E4F4(void) { return PlComCoins(0, 0x0A); }
static BOOL PlCom_8010E534(void) { return PlComCoins(1, 0x18); }
static BOOL PlCom_8010E554(void) { return PlComCoins(1, 0x14); }

/* func_8010E290: what a CPU bids, price + 1..4 by its coins (more when it is rich and not on the easy level) */
static s32 PlComBid(s32 player, s32 k)
{
    s32 r = BoardRandMod(100);
    s32 price = PlPriceGet(k);
    s32 coins = BoardPlayerCoinsGet(player);
    BOOL easy = GWPlayer[player].diff == 0;
    s32 add;

    if (price + 40 < coins && !easy) {
        add = r < 60 ? 1 : r < 80 ? 2 : r < 90 ? 3 : 4;
    } else if (price + 20 < coins && !easy) {
        add = r < 70 ? 1 : r < 90 ? 2 : 3;
    } else if (price + 20 < coins || (price + 40 < coins)) {
        add = r < 80 ? 1 : r < 95 ? 2 : 3;
    } else {
        add = (easy || r < 80) ? 1 : r < 95 ? 2 : 3;
    }
    add += price;
    if (add > 999) {
        add = 999;
    }
    if (add > coins) {
        add = coins;
    }
    return add;
}

/* the toll amount window (mes 0x9E, updated while the stick moves it) */
static char plTollNum[8];

static s32 PlTollAmount(s32 player, s32 k)
{
    s32 port = GWPlayer[player].port;
    s32 coins = BoardPlayerCoinsGet(player);
    s32 min = PlPriceGet(k) + 1;
    s32 amount = min, shown = -1, done = -1, wait = 0, bid = 0, t = 0;
    float size[2];
    s16 win;
    u32 mes = Mp2MesGet(0x9E);

    if (GWPlayer[player].com) {
        bid = PlComBid(player, k);
    }
    sprintf(plTollNum, "%-3d", amount);
    HuWinMesMaxSizeGet(1, size, mes);
    win = HuWinCreate(288.0f - size[0] / 2, 304.0f, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    while (done < 0) {
        if (amount != shown) {
            sprintf(plTollNum, "%-3d", amount);
            HuWinInsertMesSet(win, PPC_MES_PTR(plTollNum), 0);
            HuWinMesSet(win, mes);
            if (shown >= 0) {
                HuAudFXPlay(1);
            }
            shown = amount;
        }
        if (GWPlayer[player].com) {
            if (t == 0) {
                HuPrcSleep(GWMessDelayGet());
            }
            t++;
            if (++wait >= 16 * 2) {
                wait = 0;
                if (amount < bid) {
                    amount++;
                } else {
                    done = 1;
                    HuAudFXPlay(3);
                }
            }
        } else if (HuPadBtnDown[port] & PAD_BUTTON_A) {
            done = 1;
            HuAudFXPlay(3);
        } else if (HuPadBtnDown[port] & PAD_BUTTON_B) {
            done = 0;
            HuAudFXPlay(4);
        } else if (HuPadDStkRep[port] & PAD_BUTTON_UP) {
            if (coins >= amount + 1) {
                amount++;
            }
        } else if (HuPadDStkRep[port] & PAD_BUTTON_RIGHT) {
            amount += 10;
            if (amount > coins) {
                amount = coins;
            }
        } else if (HuPadDStkRep[port] & PAD_BUTTON_DOWN) {
            if (amount - 1 >= min) {
                amount--;
            }
        } else if (HuPadDStkRep[port] & PAD_BUTTON_LEFT) {
            amount -= 10;
            if (amount < min) {
                amount = min;
            }
        }
        if (amount > 999) {
            amount = 999;
        }
        HuPrcVSleep();
    }
    HuWinKill(win);
    HuPrcVSleep();
    return done ? amount : -1;
}

static void PlTollExec(s32 player, s32 k)
{
    s32 next = MP4(plTollFree[k]);
    s32 price, choice, amount;

    Mp3PlayerStop(player);
    BoardCameraTargetSpaceSet(MP4(plTollPaid[k]));
    PlPileShow(k);
    BoardCameraMotionWait();
    Item2SePlay(0xE5, -1);
    price = PlPriceGet(k);
    if (price >= 999) {
        Mp2Say(PL_FACE_TOLL, 0x9C, -1, -1);
    } else if (price >= BoardPlayerCoinsGet(player)) {
        Mp2Say(PL_FACE_TOLL, 0x9B, price + 1, -1);
    } else {
        while (1) {
            choice = Mp2Choose(PL_FACE_TOLL, 0x9A, Mp2ComTreeRun(player, k == 0 ? plComToll1 : plComToll2, PlWork),
                               price + 1);
            if (choice == 2) {
                BoardViewMapExec(player);
                continue;
            }
            if (choice == 1) {
                Mp2Say(PL_FACE_TOLL, 0x9D, -1, -1);
                break;
            }
            amount = PlTollAmount(player, k);
            if (amount < 0) {
                continue; /* B: back to the question */
            }
            BoardPlayerCoinsAdd(player, -amount);
            HuAudFXPlay(14);
            PL_SLEEP(30);
            PlPriceSet(k, amount);
            if (plPileMdl[k] != -1) {
                PlPileScale(k, PlPileSize(k));
            }
            Mp2Say(PL_FACE_TOLL, 0x9F, -1, -1);
            PlPileHide(k);
            next = MP4(plTollPaid[k]);
            break;
        }
    }
    Mp3NavLinksSet(MP4(plTollSpace[k]), 1, &next);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

/* ---- the ride (func_8010F448, Happening Spaces 3 / 20 / 29): the sea creature rises at a rope point, takes 5 coins
   (all, if fewer; free for none) and carries the player across to the next Happening Space ---- */
static const s16 plRideSpace[3] = { 3, 20, 29 };
static const s16 plRideWalk[3][2] = { { 118, 116 }, { 116, 117 }, { 117, 118 } }; /* D_801112D4 */
static const s16 plRidePoint[3][2] = { { 98, 99 }, { 99, 100 }, { 100, 98 } };   /* D_801112E0 */
static const s16 plRideEnd[3] = { 20, 29, 3 };                                    /* D_801112EC */

static void PlRideExec(s32 player, s32 k)
{
    s16 rider, ring;
    Vec w0, w1, p0, p1, end, pos, rp;
    float ofs = -25.0f, wob = 0.0f;
    s32 coins, i, n;

    PlSpacePos(plRideWalk[k][0], &w0);
    PlSpacePos(plRideWalk[k][1], &w1);
    PlSpacePos(plRidePoint[k][0], &p0);
    PlSpacePos(plRidePoint[k][1], &p1);
    PlSpacePos(plRideEnd[k], &end);
    BoardCameraTargetSpaceSet(MP4(plRideWalk[k][0]));
    BoardCameraMotionWait();
    BoardPlayerPosGet(player, &pos);
    BoardPlayerRotYSet(player, PlAngleV(&pos, &w0));
    BoardPlayerMotionShiftSet(player, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardPlayerPosLerpStart(player, &pos, &w0, 10 * 2);
    PL_SLEEP(10);
    BoardPlayerIdleSet(player);
    rider = BoardModelCreate(MP2_FILE_NUM(PL_FILE_RIDER), NULL, 0);
    ring = BoardModelCreate(MP2_FILE_NUM(PL_FILE_RING), NULL, 0);
    if (rider != -1) {
        BoardModelScaleSet(rider, PL_MDL, PL_MDL, PL_MDL);
        BoardModelRotYSet(rider, PlAngleV(&p0, &w0));
    }
    if (ring != -1) {
        BoardModelScaleSet(ring, PL_MDL, PL_MDL, PL_MDL);
        BoardModelPosSetV(ring, &p0);
    }
    Item2SePlay(0x3AD, -1);
    /* it comes up out of the water (25 MP2 frames), then bobs (func_8010F3D8: y = sin(t), t + 2 a frame) */
    while (1) {
        rp = p0;
        rp.y += ofs * PL_U;
        if (rider != -1) {
            BoardModelPosSetV(rider, &rp);
        }
        if (ofs >= 0.0f) {
            break;
        }
        ofs += 1.0f;
        PL_SLEEP(1);
    }
    PlPlayerTurn(player, PlAngleV(&w0, &p0), 2);
    coins = BoardPlayerCoinsGet(player);
    if (coins >= 5) {
        Mp2Say(PL_FACE_RIDER, 0xFA, -1, -1);
        BoardPlayerCoinsAdd(player, -5);
        HuAudFXPlay(14);
        PL_SLEEP(30);
    } else if (coins == 0) {
        Mp2Say(PL_FACE_RIDER, 0xFC, -1, -1);
    } else {
        Mp2Say(PL_FACE_RIDER, 0xFB, coins, -1);
        BoardPlayerCoinsAdd(player, -coins);
        HuAudFXPlay(14);
        PL_SLEEP(30);
    }
    /* it turns to the far point (30 MP2 frames) */
    if (rider != -1) {
        Vec rot;
        float a0, d;

        BoardModelRotGet(rider, &rot);
        a0 = rot.y;
        d = PlAngleV(&p0, &p1) - a0;
        while (d > 180.0f) {
            d -= 360.0f;
        }
        while (d < -180.0f) {
            d += 360.0f;
        }
        for (i = 1; i <= 60; i++) {
            BoardModelRotYSet(rider, a0 + d * i / 60);
            HuPrcVSleep();
        }
    }
    /* the player hops on (20 MP2 frames toward p0, vy 5.5, g -0.5) */
    rp = p0;
    rp.y += 7.0f * PL_U;
    PlPlayerHop(player, &rp, 18, -0.5f);
    BoardPlayerIdleSet(player);
    PL_SLEEP(10);
    /* and rides across (60 MP2 frames) */
    BoardCameraTargetModelSet(rider);
    n = 60 * 2;
    for (i = 1; i <= n; i++) {
        float t = (float)i / n;

        if (!(i & 1)) {
            wob += 2.0f;
        }
        rp.x = p0.x + (p1.x - p0.x) * t;
        rp.y = p0.y + (p1.y - p0.y) * t;
        rp.z = p0.z + (p1.z - p0.z) * t;
        if (ring != -1) {
            BoardModelPosSetV(ring, &rp);
        }
        rp.y += sind(wob) * PL_U;
        if (rider != -1) {
            BoardModelPosSetV(rider, &rp);
        }
        rp.y += 7.0f * PL_U;
        BoardPlayerPosSetV(player, &rp);
        if (rider != -1) {
            Vec rot;

            BoardModelRotGet(rider, &rot);
            BoardPlayerRotYSet(player, rot.y);
        }
        HuPrcVSleep();
    }
    /* off at the far side (vy 5.5, g -0.55), the creature sinks, the player walks onto the next Happening Space */
    PlPlayerTurn(player, PlAngleV(&p1, &w1), 20);
    PlPlayerHop(player, &w1, 10, -0.55f);
    Item2SePlay(0x3AD, -1);
    BoardPlayerRotYSet(player, PlAngleV(&w1, &end));
    BoardPlayerMotionShiftSet(player, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardPlayerPosLerpStart(player, &w1, &end, 10 * 2);
    for (i = 0; i < 20; i++) {
        if (rider != -1) {
            BoardModelPosGet(rider, &rp);
            rp.y -= 1.0f * PL_U;
            BoardModelPosSetV(rider, &rp);
        }
        PL_SLEEP(1);
    }
    BoardPlayerIdleSet(player);
    GWPlayer[player].space_curr = MP4(plRideEnd[k]);
    Mp3NavBackSet(player, 0);
    if (rider != -1) {
        BoardModelKill(rider);
    }
    if (ring != -1) {
        BoardModelKill(ring);
    }
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

/* ---- the cannons (func_8010FD98): a ball for every space of the group with players on it, in order; the players hit
   fly off and land around the start space ---- */
static const s16 plCannonHit0[] = { 8, 9, 10, 12, 13, 14, 15, 58, 59, 60, 61, 62, 63, 64, -1 };
static const s16 plCannonHit1[] = { 23, 24, 25, 26, 42, 43, 45, 46, 47, 48, -1 };
static const s16 *const plCannonHit[2] = { plCannonHit0, plCannonHit1 };
static const s16 plCannonAt[2] = { 104, 105 };                      /* D_80111344 */
static const float plCannonCamOfs[2][2] = { { 0.0f, 0.0f }, { -18.0f, 0.0f } }; /* D_80111368 */
static const float plCannonDrop[4][2] = { { -12.0f, 15.0f }, { -2.0f, 15.0f }, { -12.0f, 25.0f }, { -2.0f, 25.0f } };
static const s16 plCannonSpaces[] = { 9, 12, 15, 60, 63, 25, 47 };
#define PL_START 114 /* chain 0 index 0 (func_80054BB0(0, 0)) */

/* func_8010FC54: the hit player flies 100 out (30 MP2 frames) and is hidden */
static void PlCannonHitPlayer(s32 player)
{
    Vec from, to;

    CharFXPlay(GWPlayer[player].character, 0x123); /* MP2 voice 0x111 */
    Item2SePlay(0x3AB, -1);
    BoardPlayerPosGet(player, &from);
    to = from;
    to.x += 100.0f * 0.4472136f * PL_U; /* (1, 2, 0) normalized x 100 */
    to.y += 100.0f * 0.8944272f * PL_U;
    BoardPlayerPosLerpStart(player, &from, &to, 30 * 2);
}

static void PlWipe(s32 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 0x10 * 2);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static void PlCannonExec(s32 k)
{
    const s16 *hit = plCannonHit[k];
    Vec cam, at, tgt, p, start;
    s32 i, n, f, p2, mask, all = 0;
    s16 ball, focus;

    /* the camera between the group's spaces */
    cam.x = cam.y = cam.z = 0.0f;
    for (n = 0; hit[n] >= 0; n++) {
        PlSpacePos(hit[n], &p);
        VECAdd(&cam, &p, &cam);
    }
    VECScale(&cam, &cam, 1.0f / n);
    cam.x += plCannonCamOfs[k][0] * PL_U;
    cam.z += plCannonCamOfs[k][1] * PL_U;
    focus = BoardModelCreate(MP2_FILE_NUM(PL_FILE_BALL), NULL, 0);
    if (focus != -1) {
        BoardModelVisibilitySet(focus, 0);
        BoardModelPosSetV(focus, &cam);
        BoardCameraTargetModelSet(focus);
        BoardCameraMotionWait();
    }
    PL_SLEEP(5);
    PlSpacePos(plCannonAt[k], &at);
    for (i = 0; hit[i] >= 0; i++) {
        mask = 0;
        for (p2 = 0; p2 < 4; p2++) {
            if (GWPlayer[p2].space_curr == MP4(hit[i]) && !(all & (1 << p2))) {
                mask |= 1 << p2;
            }
        }
        if (mask == 0) {
            continue;
        }
        all |= mask;
        Item2SePlay(0x3AA, -1);
        PlSpacePos(hit[i], &tgt);
        ball = BoardModelCreate(MP2_FILE_NUM(PL_FILE_BALL), NULL, 0);
        if (ball != -1) {
            float y = 0.0f, vy = 9.0f;

            BoardModelScaleSet(ball, PL_MDL, PL_MDL, PL_MDL);
            for (f = 1; f <= 27 * 2; f++) {
                float t = f / 60.0f;

                if (f & 1) {
                    y += vy;
                    vy -= 0.6f;
                }
                p.x = at.x + (tgt.x - at.x) * t;
                p.y = at.y + (tgt.y - at.y) * t + y * PL_U;
                p.z = at.z + (tgt.z - at.z) * t;
                BoardModelPosSetV(ball, &p);
                HuPrcVSleep();
            }
            BoardModelVisibilitySet(ball, 0);
        }
        for (p2 = 0; p2 < 4; p2++) {
            if (mask & (1 << p2)) {
                PlCannonHitPlayer(p2);
            }
        }
        PL_SLEEP(3);
        if (ball != -1) {
            BoardModelKill(ball);
        }
    }
    PL_SLEEP(30);
    if (all) {
        PlWipe(WIPE_MODE_OUT);
        n = MP4(PL_START);
        BoardSpacePosGet(0, n, &start);
        if (focus != -1) {
            BoardModelPosSetV(focus, &start);
        }
        BoardCameraTargetSpaceSet(n);
        BoardCameraMotionWait();
        PL_SLEEP(5);
        PlWipe(WIPE_MODE_IN);
        for (p2 = 0; p2 < 4; p2++) {
            if (!(all & (1 << p2))) {
                continue;
            }
            GWPlayer[p2].space_curr = n;
            Mp3NavBackSet(p2, 0);
            tgt = start;
            tgt.x += plCannonDrop[p2][0] * PL_U;
            tgt.z += plCannonDrop[p2][1] * PL_U;
            p = tgt;
            p.y += 120.0f * PL_U;
            BoardPlayerPosLerpStart(p2, &p, &tgt, 10 * 2);
            HuAudFXPlay(0xFC);
        }
        PL_SLEEP(10);
        PL_SLEEP(50);
    }
    if (focus != -1) {
        BoardModelKill(focus);
    }
    BoardCameraTargetPlayerSet(GWSystem.player_curr);
    BoardCameraMotionWait();
}

/* the cannons' Happening Spaces (event table 80111398, activation 3) */
static s32 PlHappening(void)
{
    s32 player = GWSystem.player_curr;
    s32 space = GWPlayer[player].space_curr;
    s32 k;

    for (k = 0; k < 7; k++) {
        if (space == MP4(plCannonSpaces[k])) {
            PlCannonExec(k < 5 ? 0 : 1);
            return 0;
        }
    }
    return 0;
}

static void PlTurn(s32 player)
{
    Mp2StarTypesApply();
}

/* event tables 80110FD8 / 80111398 / 80111040 (activation 1 = passing) */
static s32 PlWalk(s32 player, s32 space, s32 back)
{
    BOOL passing = GWPlayer[player].roll > 1;

    if (Mp2StarExec(player, space)) { /* func_80107574 at the seven star spots: Toad */
        return 1;
    }
    if (Mp2BabyBowserExec(player, space)) { /* ... and Baby Bowser */
        return 0;
    }
    switch (space) {
        case MP4(77):
        case MP4(37):
            if (passing) {
                Mp2BankExec(player, FALSE); /* func_80107DB4 */
            }
            break;

        case MP4(115):
            Mp2ShopExec(player); /* func_80108298 */
            break;

        case MP4(125):
            Mp2BooExec(player); /* func_8010A1B0 (board hook 0) */
            break;

        case MP4(119):
            PlGateExec(player, 0);
            break;

        case MP4(121):
            PlGateExec(player, 1);
            break;

        case MP4(93):
            PlGateSwing(0, FALSE); /* func_80106660(0) */
            break;

        case MP4(94):
            PlGateSwing(1, FALSE);
            break;

        case MP4(120):
            PlTollExec(player, 0);
            break;

        case MP4(122):
            PlTollExec(player, 1);
            break;

        case MP4(16):
            PlPileHide(0); /* func_8010F33C */
            break;

        case MP4(23):
            PlPileHide(1);
            break;
    }
    return 0;
}

/* landing events (activation 3): the ride waits at the Blue Spaces 3 / 20 / 29; the space's own coins come after
   it, at the space the ride ends on (also blue) */
static BOOL PlLand(s32 player, s32 space)
{
    s32 k;

    for (k = 0; k < 3; k++) {
        if (space == MP4(plRideSpace[k])) {
            PlRideExec(player, k);
            return FALSE;
        }
    }
    return Mp2LandExec(player, space);
}

/* Bowser's turn: gates shut, tolls unpaid (func_8010EADC for player "4": chain 3 / 5) */
static s32 PlBowserWay(s32 space)
{
    switch (space) {
        case MP4(119):
            return MP4(7);
        case MP4(121):
            return MP4(17);
        case MP4(120):
            return MP4(16);
        case MP4(122):
            return MP4(23);
    }
    return 0;
}

static const Mp3BoardDef plDef = { NULL, PlWalk, PlLand, Mp2StarNext, NULL, NULL };

void Mp2PlCreate(void)
{
    BoardSpaceInit(DATA_MAKE_NUM(DATADIR_W01, 0));
    Mp2StarInit(&plStar);
    Mp3BoardCreate(&plDef);
    Mp3TurnHookSet(PlTurn);
    Mp3RoundEndHookSet(Mp2BowserTurn);
    Mp2BowserWaySet(PlBowserWay);
    Mp2BabyBowserCreate();
    Mp2ToadCreate();
    Mp2BankCoinsCreate(101, 103); /* D_80110B68 */
    PlGatesCreate();
    PlPilesCreate();
    BoardSpaceLandEventFuncSet(PlHappening);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(MP2_BOARD_BANK(1)); /* Pirate Land: shared MP2 board sounds + its own */
}

void Mp2PlDestroy(void)
{
    PlGatesKill();
    PlPilesKill();
    Mp2BankCoinsKill();
    Mp2BabyBowserKill();
    Mp2ToadKill();
    Mp3TurnHookSet(NULL);
    Mp3RoundEndHookSet(NULL);
    Mp2BowserWaySet(NULL);
    Mp3BoardKill();
    BoardSpaceDestroy();
}
