/* Horror Land (Mario Party 2 board 3, ROM board overlay 0x43, space file MainFS 10/66, pictures HVQ dir 16 by day and
   21 at night, song 0x0B). MP2 boards thread 12-21, ported from the MP2 decomp overlay (m2c of ovl_43, notes
   mp2-port/boards/RESEARCH.md "Horror Land").
   Data: data/w53.bin (mp2-port/boards/tools/make_w5n.py <rom> 2 w53-links.json hvq16.png hvq01.png out hvq21.png).
   Trees: mk_mp2_tree.py <rom> 43 66 include/mp2board/hl_tree.inc prefix=Hl hlComJct0=80113D7C hlComJct0B=80113F2C
   hlComJct15=80113DC4 hlComJct15B=80113F5C hlComKey=80114030 hlComGate0Way=80113E54 hlComGate1Way=80113E9C
   hlComGateB=80113F20 hlComWhomp0=80113EB4 hlComWhomp1=80113ED8 hlComWhomp2=80113EFC hlComWhomp0B=80113F80
   hlComWhomp1B=80113F98 hlComWhomp2B=80113FB0 hlComMrI0=80114558 hlComMrI1=8011457C hlComLamp=80114620
   Board events: day and night (D_800F8CE4[0] 0-1 day, 2-3 night: +1 a round, Happening Spaces flip it), two
   Skeleton Key gates (3 / 20), the forks 0 / 15, three Whomps (4 / 16 / 9), Mr. I (1 / 13), the Mystery Mansion
   lamp (14), Big Boo (21, by day), Boo (day 2 / 19, night 7 / 8), the Boos' dance at night (19), hints (7 / 8 / 2). */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/mp2board.h"
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/bowser_mode.h"
#include "game/board/window.h"
#include "game/board/com.h"
#include "game/board/view.h"
#include "game/board/ui.h"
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
#define HL_U MP3_BOARD_UNIT
#define HL_MDL (0.1f * MP3_BOARD_UNIT) /* model scale 1.0 x the picture camera's 0.1, MP4 units */
#define HL_SLEEP(mp2Frames) HuPrcSleep((mp2Frames) * 2)

/* the board's own models (make_w5n.py BOARDS[2]); scales from MP2's model table D_800CB160 */
#define HL_FILE_GATE (MP2_FILE_BOARD + 0)   /* model 0x80 = 0A/0x22A, MTN1 baked */
#define HL_FILE_WHOMP (MP2_FILE_BOARD + 1)  /* 0x09 = 8/0xBE, scale 0.5 */
#define HL_FILE_WHOMPN (MP2_FILE_BOARD + 2) /* 0xA4 = 0A/0x233: the Whomp at night (stone still) */
#define HL_FILE_MRI (MP2_FILE_BOARD + 3)    /* 0xA0 = 0A/0x22B */
#define HL_FILE_LAMP (MP2_FILE_BOARD + 4)   /* 0xA2 = 0A/0x232, scale 2 */
#define HL_FILE_BOO (MP2_FILE_BOARD + 5)    /* 0x08 = 0A/0x84 (Big Boo = the same x 2.5) */
#define HL_FILE_COIN (MP2_FILE_BOARD + 6)   /* 0x18 = 0/0x27, scale 0.15 */
#define HL_FILE_NIGHT 67                    /* the night picture (HVQ dir 21) */
#define HL_FACE_KEY MP2_FACE_BOARD(0)       /* MP2 face 0x14 */
#define HL_FACE_WHOMP MP2_FACE_BOARD(1)     /* 0x27 */
#define HL_FACE_MRI MP2_FACE_BOARD(2)       /* 0x26 */
#define HL_FACE_LAMP MP2_FACE_BOARD_X(0)    /* 0x22 */
#define HL_FACE_BIGBOO MP2_FACE_BOARD_X(1)  /* 0x28 */

/* board state (MP2 D_800F8CE4: [0] time, [2..4] the Whomps, unkA the dance, unkC the lamp) */
#define HL_TIME (GWSystem.board_data[MP2_BOARD_DATA + 0])
#define HL_WHOMP(k) (GWSystem.board_data[MP2_BOARD_DATA + 1 + (k)])
#define HL_LAMP (GWSystem.board_data[MP2_BOARD_DATA + 4])
#define HL_DANCE (GWSystem.board_data[MP2_BOARD_DATA + 5])
#define HL_NIGHT() (HL_TIME >= 2)

/* D_80113B78 star spots, D_80113BD0 Toads, D_80113AD0 order, D_80113AE0 keep, D_80113AF0 never Baby Bowser */
static const Mp2StarDef hlStar = {
    { 23, 71, 101, 86, 113, 56, 39 },
    { 118, 129, 134, 135, 136, 137, 138 },
    { 0, 1, 2, 3, 6, 4, 5 },
    { 0, 0, 0, 0, 0, 1, 1 },
    { 0, 1, -1, -1 },
};

/* D_800F8CE4[k] for the trees (Whomp nodes read [2..4]) */
static s32 HlWork(s32 k)
{
    if (k == 0) {
        return HL_TIME;
    }
    if (k >= 2 && k <= 4) {
        return HL_WHOMP(k - 2);
    }
    return 0;
}
#include "mp2board/hl_tree.inc"

static void HlSpacePos(s32 mp2, Vec *pos)
{
    BoardSpacePosGet(0, MP4(mp2), pos);
}

static float HlAngle(s32 fromMp2, s32 toMp2)
{
    Vec a, b;

    HlSpacePos(fromMp2, &a);
    HlSpacePos(toMp2, &b);
    return atan2d(b.x - a.x, b.z - a.z);
}

static void HlCamSpace(s32 mp2)
{
    BoardCameraTargetSpaceSet(MP4(mp2));
    BoardCameraMotionWait();
}

static void HlCamBack(s32 player)
{
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

static BOOL HlIsBowser(s32 player)
{
    return player < 0 || player >= 4;
}

/* a fork: a CPU (or Bowser) takes the way its MP2 tree answers, a human picks between the two */
static void HlFork(s32 player, s32 space, s32 way0, s32 way1, const Mp2ComNode *tree)
{
    s32 ways[2];
    s32 next;

    ways[0] = MP4(way0);
    ways[1] = MP4(way1);
    if (GWPlayer[player].com) {
        next = ways[Mp2ComTreeRun(player, tree, HlWork) != 0];
        Mp3NavLinksSet(MP4(space), 1, &next);
    } else {
        Mp3NavLinksSet(MP4(space), 2, ways);
    }
}

/* ---- the gates (func_801072C0 / func_801075B8 at 3 / 20; models at 130 / 131 facing 74 -> 3 / 61 -> 20) ---- */
static const s16 hlGateSpace[2] = { 3, 20 };
static const s16 hlGateMdlSpace[2] = { 130, 131 };
static const s16 hlGateOpen[2] = { 130, 131 }; /* chain 4 / 0xD */
static const s16 hlGateShut[2] = { 73, 54 };   /* chain 5 / 0xE */
static const s16 hlGateFace[2][2] = { { 74, 3 }, { 61, 20 } };
static s16 hlGateMdl[2] = { -1, -1 };
static u8 hlGateIsOpen[2];

static void HlGateSwing(s32 k, BOOL open)
{
    float t, end;

    if (hlGateMdl[k] == -1 || hlGateIsOpen[k] == open) {
        hlGateIsOpen[k] = open;
        return;
    }
    hlGateIsOpen[k] = open;
    Item2SePlay(open ? 0x3CF : 0x3D0, -1); /* D_80113C80 / D_80113CEC [Horror] */
    end = BoardModelMotionMaxTimeGet(hlGateMdl[k]);
    if (end <= 0.0f) {
        return;
    }
    for (t = 0.0f; t <= end; t += 2.0f) {
        BoardModelMotionTimeSet(hlGateMdl[k], open ? t : end - t);
        HuPrcVSleep();
    }
}

static void HlGatesCreate(void)
{
    Vec pos;
    s32 k;

    for (k = 0; k < 2; k++) {
        hlGateMdl[k] = BoardModelCreate(MP2_FILE_NUM(HL_FILE_GATE), NULL, 0);
        hlGateIsOpen[k] = FALSE;
        if (hlGateMdl[k] == -1) {
            continue;
        }
        HlSpacePos(hlGateMdlSpace[k], &pos);
        BoardModelPosSetV(hlGateMdl[k], &pos);
        BoardModelRotYSet(hlGateMdl[k], HlAngle(hlGateFace[k][0], hlGateFace[k][1]));
        BoardModelScaleSet(hlGateMdl[k], HL_MDL, HL_MDL, HL_MDL);
        BoardModelMotionStart(hlGateMdl[k], 0, 0);
        BoardModelMotionSpeedSet(hlGateMdl[k], 0.0f);
        BoardModelMotionTimeSet(hlGateMdl[k], 0.0f);
    }
}

static void HlGatesKill(void)
{
    s32 k;

    for (k = 0; k < 2; k++) {
        if (hlGateMdl[k] != -1) {
            BoardModelKill(hlGateMdl[k]);
            hlGateMdl[k] = -1;
        }
    }
}

static s32 HlKeySlot(s32 player)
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

static void HlGateExec(s32 player, s32 k)
{
    s32 slot = HlKeySlot(player);
    s32 next = MP4(hlGateShut[k]);
    s32 choice, ways[2];

    if (slot >= 0) {
        Mp3PlayerStop(player);
        HlCamSpace(hlGateMdlSpace[k]);
        while (1) {
            choice = Mp2Choose(HL_FACE_KEY, 0x13, Mp2ComTreeRun(player, hlComKey, HlWork), -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            BoardPlayerItemRemove(player, slot);
            Mp2Say(HL_FACE_KEY, 0x14, -1, -1);
            HlGateSwing(k, TRUE);
            HL_SLEEP(20);
            ways[0] = MP4(hlGateOpen[k]);
            ways[1] = MP4(hlGateShut[k]);
            if (GWPlayer[player].com) {
                next = ways[Mp2ComTreeRun(player, k == 0 ? hlComGate0Way : hlComGate1Way, HlWork) != 0];
            } else {
                Mp3NavLinksSet(MP4(hlGateSpace[k]), 2, ways);
                next = BoardPlayerJunctionPick(player);
                if (next != ways[0] && next != ways[1]) {
                    next = ways[0];
                }
            }
            if (next != ways[0]) {
                HlGateSwing(k, FALSE); /* func_8010693C: shut again */
            }
        } else {
            Mp2Say(HL_FACE_KEY, 0x15, -1, -1);
        }
        HlCamBack(player);
    }
    Mp3NavLinksSet(MP4(hlGateSpace[k]), 1, &next);
}

/* ---- the Whomps (func_8010F548(k) at the forks 4 / 16 / 9): ways D_80113D20, the one he blocks = HL_WHOMP(k),
   models D_80115468 facing the fork D_80113D2C ---- */
static const s16 hlWhompFork[3] = { 4, 16, 9 };
static const s16 hlWhompWay[3][2] = { { 6, 5 }, { 18, 17 }, { 10, 12 } };
static s16 hlWhompMdl[3] = { -1, -1, -1 };

static void HlWhompPlace(s32 k)
{
    Vec pos;

    if (hlWhompMdl[k] == -1) {
        return;
    }
    HlSpacePos(hlWhompWay[k][HL_WHOMP(k) & 1], &pos);
    BoardModelPosSetV(hlWhompMdl[k], &pos);
    BoardModelRotYSet(hlWhompMdl[k], HlAngle(hlWhompWay[k][HL_WHOMP(k) & 1], hlWhompFork[k]));
}

static void HlWhompsCreate(void)
{
    s32 k;
    float s = HL_MDL * 0.5f;

    for (k = 0; k < 3; k++) {
        hlWhompMdl[k] = BoardModelCreate(MP2_FILE_NUM(HL_NIGHT() ? HL_FILE_WHOMPN : HL_FILE_WHOMP), NULL, 0);
        if (hlWhompMdl[k] == -1) {
            continue;
        }
        BoardModelScaleSet(hlWhompMdl[k], s, s, s);
        if (!HL_NIGHT()) {
            BoardModelMotionStart(hlWhompMdl[k], 0, HU3D_MOTATTR_LOOP);
        }
        HlWhompPlace(k);
    }
}

static void HlWhompsKill(void)
{
    s32 k;

    for (k = 0; k < 3; k++) {
        if (hlWhompMdl[k] != -1) {
            BoardModelKill(hlWhompMdl[k]);
            hlWhompMdl[k] = -1;
        }
    }
}

/* func_8010FB24: he turns (10), stomps over to the other way (30), turns back to the fork (10) */
static void HlWhompMove(s32 k)
{
    Vec from, to, p;
    float r0, r1, d;
    s32 i;

    HL_WHOMP(k) ^= 1;
    if (hlWhompMdl[k] == -1) {
        return;
    }
    BoardModelPosGet(hlWhompMdl[k], &from);
    HlSpacePos(hlWhompWay[k][HL_WHOMP(k)], &to);
    r0 = BoardModelRotYGet(hlWhompMdl[k]);
    r1 = atan2d(to.x - from.x, to.z - from.z);
    for (i = 0; i < 2; i++) {
        s32 n;

        d = r1 - r0;
        while (d > 180.0f) {
            d -= 360.0f;
        }
        while (d < -180.0f) {
            d += 360.0f;
        }
        for (n = 1; n <= 20; n++) {
            BoardModelRotYSet(hlWhompMdl[k], r0 + d * n / 20);
            HuPrcVSleep();
        }
        if (i == 0) {
            for (n = 1; n <= 60; n++) {
                p.x = from.x + (to.x - from.x) * n / 60;
                p.y = from.y + (to.y - from.y) * n / 60;
                p.z = from.z + (to.z - from.z) * n / 60;
                BoardModelPosSetV(hlWhompMdl[k], &p);
                HuPrcVSleep();
            }
            r0 = r1;
            r1 = HlAngle(hlWhompWay[k][HL_WHOMP(k)], hlWhompFork[k]);
        }
    }
}

static void HlWhompMoveProc(void)
{
    s32 k = (s32)(intptr_t)HuPrcCurrentGet()->user_data;

    HlWhompMove(k);
    HuPrcEnd();
}

static void HlWhompExec(s32 player, s32 k)
{
    static const Mp2ComNode *const trees[3] = { hlComWhomp0, hlComWhomp1, hlComWhomp2 };
    s32 ways[2], pick, choice, next;

    ways[0] = MP4(hlWhompWay[k][0]);
    ways[1] = MP4(hlWhompWay[k][1]);
    if (GWPlayer[player].com) {
        pick = Mp2ComTreeRun(player, trees[k], HlWork) != 0;
    } else {
        Mp3NavLinksSet(MP4(hlWhompFork[k]), 2, ways);
        next = BoardPlayerJunctionPick(player);
        pick = (next == ways[1]);
    }
    next = ways[pick];
    if ((HL_WHOMP(k) & 1) == pick) {
        Mp3PlayerStop(player);
        HlCamSpace(hlWhompWay[k][pick]);
        if (HL_NIGHT()) {
            Mp2Say(-1, 0x1F, -1, -1); /* magic keeps him from moving */
            next = ways[pick ^ 1];
        } else {
            Item2SePlay(0xEA, -1);
            if (BoardPlayerCoinsGet(player) < 5) {
                Mp2Say(HL_FACE_WHOMP, 0x1C, -1, -1);
                next = ways[pick ^ 1];
            } else {
                while (1) {
                    /* func_8010F32C: a CPU always pays */
                    choice = Mp2Choose(HL_FACE_WHOMP, 0x1B, 0, -1);
                    if (choice != 2) {
                        break;
                    }
                    BoardViewMapExec(player);
                }
                if (choice == 0) {
                    BoardPlayerCoinsAdd(player, -5);
                    HL_SLEEP(30);
                    Mp2Say(HL_FACE_WHOMP, 0x1E, -1, -1);
                    HlWhompMove(k);
                } else {
                    Mp2Say(HL_FACE_WHOMP, 0x1D, -1, -1);
                    next = ways[pick ^ 1];
                }
            }
        }
        HlCamBack(player);
    }
    Mp3NavLinksSet(MP4(hlWhompFork[k]), 1, &next);
}

/* func_8010FD0C(k) at 5 6 / 17 18 / 10 12: by day he steps back over the way the player took */
static void HlWhompPass(s32 player, s32 k)
{
    HUPROCESS *p;

    if (HlIsBowser(player) || HL_NIGHT()) {
        return;
    }
    p = HuPrcChildCreate(HlWhompMoveProc, 0x2005, 0x2000, 0, boardMainProc);
    if (p) {
        p->user_data = (void *)(intptr_t)(k);
    }
}

/* ---- Mr. I (func_80110F2C(k) at 1 / 13): model 0xA0 at 139 / 140 ---- */
static const s16 hlMrISpot[2] = { 139, 140 };
static const s16 hlMrICam[2] = { 1, 13 };
static const s16 hlMrICost[4] = { 10, 10, 5, 5 };
static const s16 hlMrIList[2][14] = {
    { 1, 32, 34, 35, 98, 100, 101, 102, 8, 103, 91, 9, 13, -1 },
    { 13, 9, 91, 103, 8, 102, 101, 100, 98, 35, 34, 32, 1, -1 },
};
static const s16 hlMrIDest[2] = { 109, 99 };
static const float hlMrIOfs[4][2] = { { 0, 0 }, { -5, -5 }, { 5, 5 }, { -10, -10 } };

static void HlMrIExec(s32 player, s32 k)
{
    s32 cost = hlMrICost[HL_TIME & 3];
    s32 choice, i, j, n = 0, mdl;
    s32 carried[4];
    Vec p, from, to, pf[4], pt[4];

    if (HlIsBowser(player)) {
        return;
    }
    Mp3PlayerStop(player);
    Item2SePlay(0x3D3, -1);
    mdl = BoardModelCreate(MP2_FILE_NUM(HL_FILE_MRI), NULL, 0);
    HlSpacePos(hlMrISpot[k], &from);
    if (mdl != -1) {
        BoardModelPosSetV(mdl, &from);
        BoardModelScaleSet(mdl, HL_MDL, HL_MDL, HL_MDL);
        BoardPlayerPosGet(player, &p);
        BoardModelRotYSet(mdl, atan2d(p.x - from.x, p.z - from.z));
        BoardModelMotionStart(mdl, 0, HU3D_MOTATTR_LOOP);
    }
    HlCamSpace(hlMrISpot[k]);
    if (BoardPlayerCoinsGet(player) < cost) {
        Mp2Say(HL_FACE_MRI, 0xE7, -1, -1);
    } else {
        while (1) {
            choice = Mp2Choose(HL_FACE_MRI, HL_NIGHT() ? 0xE6 : 0xE5, Mp2ComTreeRun(player, k == 0 ? hlComMrI0 : hlComMrI1, HlWork), -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            BoardPlayerCoinsAdd(player, -cost);
            HL_SLEEP(30);
            Mp2Say(HL_FACE_MRI, 0xE9, -1, -1);
            /* everyone on the way between the two Mr. I's goes with him (func_801109A4) */
            for (j = 0; j < 4; j++) {
                carried[j] = 0;
                for (i = 0; hlMrIList[k][i] != -1; i++) {
                    if (GWPlayer[j].space_curr == MP4(hlMrIList[k][i])) {
                        carried[j] = 1;
                    }
                }
                if (GWPlayer[j].space_curr == MP4(hlMrIDest[k])) {
                    carried[j] = 2; /* already there: only moved aside */
                }
            }
            HlSpacePos(hlMrIDest[k], &to);
            for (j = 0; j < 4; j++) {
                if (!carried[j]) {
                    continue;
                }
                BoardPlayerPosGet(j, &pf[j]);
                pt[j] = to;
                pt[j].x += hlMrIOfs[n & 3][0] * HL_U;
                pt[j].z += hlMrIOfs[n & 3][1] * HL_U;
                n++;
                if (carried[j] == 1) {
                    CharFXPlay(GWPlayer[j].character, 0x123); /* MP2 voice 0x111 */
                }
            }
            Item2SePlay(0x3E1, -1);
            HlSpacePos(hlMrISpot[k ^ 1], &p);
            if (mdl != -1) {
                BoardCameraTargetModelSet(mdl);
            }
            for (i = 1; i <= 90; i++) {
                Vec q;

                q.x = from.x + (p.x - from.x) * i / 90;
                q.y = from.y + (p.y - from.y) * i / 90;
                q.z = from.z + (p.z - from.z) * i / 90;
                if (mdl != -1) {
                    BoardModelPosSetV(mdl, &q);
                }
                for (j = 0; j < 4; j++) {
                    if (carried[j]) {
                        q.x = pf[j].x + (pt[j].x - pf[j].x) * i / 90;
                        q.y = pf[j].y + (pt[j].y - pf[j].y) * i / 90;
                        q.z = pf[j].z + (pt[j].z - pf[j].z) * i / 90;
                        BoardPlayerPosSetV(j, &q);
                    }
                }
                HuPrcVSleep();
            }
            for (j = 0; j < 4; j++) {
                if (carried[j]) {
                    GWPlayer[j].space_curr = MP4(hlMrIDest[k]);
                    Mp3NavBackSet(j, 0);
                }
            }
        } else {
            Mp2Say(HL_FACE_MRI, 0xE8, -1, -1);
        }
    }
    Item2SePlay(0x3DD, -1);
    HL_SLEEP(30);
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
    HlCamBack(player);
}

/* ---- day and night ---- */
static const s16 hlBooDay[2] = { 122, 121 };
static const s16 hlBooNight[2] = { 119, 120 };
static s16 hlBooMdl[2] = { -1, -1 };

static void HlBoosCreate(void)
{
    Vec pos;
    s32 k;

    for (k = 0; k < 2; k++) {
        hlBooMdl[k] = BoardModelCreate(MP2_FILE_NUM(HL_FILE_BOO), NULL, 0);
        if (hlBooMdl[k] == -1) {
            continue;
        }
        HlSpacePos(HL_NIGHT() ? hlBooNight[k] : hlBooDay[k], &pos);
        BoardModelPosSetV(hlBooMdl[k], &pos);
        BoardModelScaleSet(hlBooMdl[k], HL_MDL, HL_MDL, HL_MDL);
        BoardModelMotionStart(hlBooMdl[k], 0, HU3D_MOTATTR_LOOP);
    }
}

static void HlBoosKill(void)
{
    s32 k;

    for (k = 0; k < 2; k++) {
        if (hlBooMdl[k] != -1) {
            BoardModelKill(hlBooMdl[k]);
            hlBooMdl[k] = -1;
        }
    }
}

/* MP2 reloads the board (func_800558DC(1)); here the picture and the models that differ are swapped */
static void HlTimeApply(void)
{
    Mp3BoardPictureSwap(HL_NIGHT() ? HL_FILE_NIGHT : 1);
    HlWhompsKill();
    HlWhompsCreate();
    HlBoosKill();
    HlBoosCreate();
}

static void HlFlash(void)
{
    WipeColorSet(255, 255, 255);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 10 * 2);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    HlTimeApply();
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 10 * 2);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

/* func_8010F23C (act 7 at space -3): one step of the clock each round; day and night last two rounds */
static void HlRoundEnd(void)
{
    BOOL was = HL_NIGHT();

    Mp2BowserTurn();
    HL_TIME = (HL_TIME + 1) & 3;
    if (was != HL_NIGHT()) {
        HlFlash();
    }
}

/* the Happening Spaces 24 78 73 85 100 53 62 43: func_8010F26C then func_8010F2B4 */
static const s16 hlHappening[8] = { 24, 78, 73, 85, 100, 53, 62, 43 };

static void HlTimeFlip(void)
{
    if (!HL_NIGHT()) {
        Item2SePlay(0x3D1, -1);
        Mp2Say(-1, 0x2F9, -1, -1);
        HL_TIME = 2;
    } else {
        Item2SePlay(0x3D2, -1);
        Mp2Say(-1, 0x2F8, -1, -1);
        HL_TIME = 0;
    }
    HlFlash();
}

/* ---- the Mystery Mansion's Darkness Lamp (func_801124C0 at 14) ---- */
static void HlLampExec(s32 player)
{
    s32 choice, mdl, i;
    Vec pos;

    if (HlIsBowser(player)) {
        return;
    }
    Mp3PlayerStop(player);
    HlCamSpace(127); /* 0x7F: the mansion */
    if (HL_NIGHT()) {
        Mp2Say(HL_FACE_LAMP, 0x43D, -1, -1);
    } else if (BoardPlayerCoinsGet(player) < 10) {
        Mp2Say(HL_FACE_LAMP, 0x439, -1, -1);
    } else {
        while (1) {
            choice = Mp2Choose(HL_FACE_LAMP, 0x438, Mp2ComTreeRun(player, hlComLamp, HlWork), -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            BoardPlayerCoinsAdd(player, -10);
            HL_SLEEP(30);
            Mp2Say(HL_FACE_LAMP, 0x43B, -1, -1);
            HlCamBack(player);
            mdl = BoardModelCreate(MP2_FILE_NUM(HL_FILE_LAMP), NULL, 0);
            BoardPlayerPosGet(player, &pos);
            if (mdl != -1) {
                BoardModelScaleSet(mdl, HL_MDL * 2.0f, HL_MDL * 2.0f, HL_MDL * 2.0f);
                for (i = 100; i > 30; i--) {
                    Vec p = pos;

                    p.y += i * HL_U;
                    BoardModelPosSetV(mdl, &p);
                    HL_SLEEP(1);
                }
            }
            Item2SePlay(0x379, -1);
            HL_SLEEP(54);
            if (mdl != -1) {
                BoardModelKill(mdl);
            }
            HL_LAMP = 1;
            HL_TIME = 2;
            HlFlash();
        } else {
            Mp2Say(HL_FACE_LAMP, 0x43A, -1, -1);
        }
    }
    HlCamBack(player);
}

/* func_80112248 (act 2 at 14): the night the lamp made */
static void HlLampAfter(void)
{
    if (HL_LAMP) {
        Item2SePlay(0x3D2, -1);
        Mp2Say(-1, 0x43C, -1, -1);
        HL_LAMP = 0;
    }
}

/* ---- Big Boo (func_80112C2C at 21, by day): 15 coins takes coins from everyone, 150 a Star from everyone ---- */
static s32 HlBigBooCom(s32 player)
{
    s32 i, stars = BowserModeBooVault(), coins = 0; /* Bowser Mode: the Stars in his vault */

    for (i = 0; i < 4; i++) {
        if (i != player) {
            if (BowserModeBooVault() <= 0) {
                stars += GWPlayer[i].stars != 0;
            }
            coins += BoardPlayerCoinsGet(i);
        }
    }
    if (BoardPlayerCoinsGet(player) >= 150 && stars >= 2) {
        return 1;
    }
    if (coins >= 15) {
        return 0;
    }
    return 2;
}

static void HlBigBooExec(s32 player)
{
    s32 mdl, choice, i, total, got;
    BOOL vault;
    s32 out[4];
    Vec pos;

    if (HlIsBowser(player) || HL_NIGHT()) {
        return;
    }
    Mp3PlayerStop(player);
    HlCamSpace(123);
    Mp2Say(-1, 0x45, -1, -1);
    mdl = BoardModelCreate(MP2_FILE_NUM(HL_FILE_BOO), NULL, 0);
    HlSpacePos(123, &pos);
    pos.y += 10.0f * HL_U;
    if (mdl != -1) {
        BoardModelPosSetV(mdl, &pos);
        BoardModelScaleSet(mdl, HL_MDL * 2.5f, HL_MDL * 2.5f, HL_MDL * 2.5f);
        BoardModelMotionStart(mdl, 0, HU3D_MOTATTR_LOOP);
    }
    Item2SePlay(ITEM2_SE_BOO);
    HL_SLEEP(10);
    if (BoardPlayerCoinsGet(player) < 15) {
        Mp2Say(HL_FACE_BIGBOO, 0x3D, -1, -1);
    } else {
        while (1) {
            choice = Mp2Choose(HL_FACE_BIGBOO, 0x3C, GWPlayer[player].com ? HlBigBooCom(player) : 0, -1);
            if (choice == 1 && BoardPlayerCoinsGet(player) < 150) {
                choice = 2;
            }
            if (choice != 3) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            BoardPlayerCoinsAdd(player, -15);
            HL_SLEEP(30);
            Mp2Say(HL_FACE_BIGBOO, 0x3F, -1, -1);
            total = Item2BooMashAll(player, out);
            for (i = 0; i < 4; i++) {
                if (out[i] > 0) {
                    BoardPlayerCoinsAdd(i, -out[i]);
                }
            }
            Mp2Say(HL_FACE_BIGBOO, 0x44, total, -1);
            Item2SePlay(ITEM2_SE_BOO_GRAB);
            BoardPlayerCoinsAdd(player, total);
            HL_SLEEP(20);
        } else if (choice == 1) {
            BoardPlayerCoinsAdd(player, -150);
            HL_SLEEP(30);
            Mp2Say(HL_FACE_BIGBOO, 0x3F, -1, -1);
            /* func_80109374(-1): a Star from every other player who has one (guess, not read yet) */
            got = 0;
            vault = BowserModeBooVault() > 0;
            if (vault) {
                /* Bowser Mode (v17z90's rule): Stars come out of Bowser's vault while it holds any, not from the
                   team; up to three, as many as there are other heroes */
                while (got < 3 && BowserModeBooVault() > 0) {
                    BowserModeBooVaultSteal(player);
                    got++;
                }
                HlCamSpace(123);
            }
            for (i = 0; i < 4 && !vault; i++) { /* QA7: with an empty vault too, he took 150 coins for nothing */
                if (i != player && GWPlayer[i].stars > 0) {
                    BoardPlayerStarsAdd(i, -1);
                    got++;
                }
            }
            Mp2Say(HL_FACE_BIGBOO, got >= 3 ? 0x40 : (got == 2 ? 0x41 : 0x42), -1, -1);
            if (got > 0) {
                Item2SePlay(ITEM2_SE_BOO_GRAB);
                BoardPlayerStarsAdd(player, got);
                if (GWPlayer[player].stars > 99) {
                    GWPlayer[player].stars = 99;
                }
            }
        } else {
            Mp2Say(HL_FACE_BIGBOO, 0x3E, -1, -1);
        }
    }
    Item2SePlay(ITEM2_SE_BOO_AWAY);
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
    HlCamBack(player);
}

/* ---- the Boos' dance at night (func_801119D4 at 19): 10 coins, the night ends ---- */
static void HlDanceExec(s32 player)
{
    s32 choice;

    if (HlIsBowser(player) || !HL_NIGHT()) {
        return;
    }
    Mp3PlayerStop(player);
    HlCamSpace(128);
    if (BoardPlayerCoinsGet(player) < 10) {
        Mp2Say(MP2_FACE_BOO, 0xEB, -1, -1);
    } else {
        while (1) {
            /* func_801115C0: a CPU with coins dances (guess: tree not read) */
            choice = Mp2Choose(MP2_FACE_BOO, 0xEA, 0, -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            BoardPlayerCoinsAdd(player, -10);
            HL_SLEEP(30);
            Mp2Say(MP2_FACE_BOO, 0xED, -1, -1);
            Item2SePlay(0x3E2, -1);
            HL_SLEEP(90);
            HL_DANCE = 1;
            HL_TIME = 0;
            HlFlash();
        } else {
            Mp2Say(MP2_FACE_BOO, 0xEC, -1, -1);
        }
    }
    HlCamBack(player);
}

/* func_80111528 (act 2 at 19 by day): the morning after the dance */
static void HlDanceAfter(s32 player)
{
    if (HL_DANCE) {
        CharFXPlay(GWPlayer[player].character, 0x123); /* MP2 voice 0x111 */
        Item2SePlay(0x3D1, -1);
        Mp2Say(-1, 0xEE, -1, -1);
        HL_DANCE = 0;
    }
}

/* func_8011081C: the hints (day 7 / 8, night 2) */
static void HlHint(s32 player, s32 space)
{
    s32 cam = 0;

    if (HlIsBowser(player)) {
        return;
    }
    switch (space) {
        case 7:
            cam = 0x77;
            break;
        case 8:
            cam = 0x78;
            break;
        case 2:
            cam = 0x7A;
            break;
        case 19:
            cam = 0x79;
            break;
    }
    Mp3PlayerStop(player);
    HlCamSpace(cam);
    Mp2Say(-1, (space == 7 || space == 8) ? 0x303 : 0x304, -1, -1);
    HlCamBack(player);
}

static s32 HlHappening(void)
{
    s32 player = GWSystem.player_curr;
    s32 space = GWPlayer[player].space_curr;
    s32 k;

    for (k = 0; k < 8; k++) {
        if (space == MP4(hlHappening[k])) {
            HlTimeFlip();
            return 0;
        }
    }
    return 0;
}

static void HlTurn(s32 player)
{
    Mp2StarTypesApply();
}

/* event tables 801142DC / 8011466C / 8011479C (day) / 801147C4 + 8011478C (night), activation 1 = passing */
static s32 HlWalk(s32 player, s32 space, s32 back)
{
    BOOL passing = GWPlayer[player].roll > 1;
    s32 k;

    if (Mp2StarExec(player, space)) {
        return 1;
    }
    if (Mp2BabyBowserExec(player, space)) {
        return 0;
    }
    for (k = 0; k < 3; k++) {
        if (space == MP4(hlWhompFork[k])) {
            HlWhompExec(player, k);
            return 0;
        }
        if (space == MP4(hlWhompWay[k][0]) || space == MP4(hlWhompWay[k][1])) {
            HlWhompPass(player, k);
            return 0;
        }
    }
    switch (space) {
        case MP4(44):
        case MP4(60):
            if (passing) {
                Mp2BankExec(player, FALSE);
            }
            break;

        case MP4(11):
            Mp2ShopExec(player);
            break;

        case MP4(0):
            HlFork(player, 0, 28, 88, hlComJct0); /* func_80106E38: chain 0x10 / 0xF */
            break;

        case MP4(15):
            HlFork(player, 15, 69, 32, hlComJct15); /* func_80106F50: chain 3 / 8 */
            break;

        case MP4(3):
            HlGateExec(player, 0);
            break;

        case MP4(20):
            HlGateExec(player, 1);
            break;

        case MP4(1):
            HlMrIExec(player, 0);
            break;

        case MP4(13):
            HlMrIExec(player, 1);
            break;

        case MP4(14):
            HlLampExec(player);
            break;

        case MP4(21):
            HlBigBooExec(player);
            break;

        case MP4(2):
            if (HL_NIGHT()) {
                HlHint(player, 2);
            } else {
                Mp2BooExec(player);
            }
            break;

        case MP4(19):
            if (HL_NIGHT()) {
                HlDanceExec(player);
            } else {
                Mp2BooExec(player);
            }
            break;

        case MP4(7):
        case MP4(8):
            if (HL_NIGHT()) {
                Mp2BooExec(player);
            } else {
                HlHint(player, space - 1);
            }
            break;
    }
    return 0;
}

static BOOL HlLand(s32 player, s32 space)
{
    if (space == MP4(14)) {
        HlLampAfter();
    }
    if (space == MP4(19) && !HL_NIGHT()) {
        HlDanceAfter(player);
    }
    return Mp2LandExec(player, space);
}

/* Bowser's turn: the gates stay shut, the forks by his trees (D_80113F2C / F5C / F20 / F80..) */
static s32 HlBowserWay(s32 space)
{
    switch (space) {
        case MP4(3):
            return MP4(73);
        case MP4(20):
            return MP4(54);
        case MP4(0):
            return Mp2ComTreeRun(0, hlComJct0B, HlWork) ? MP4(88) : MP4(28);
        case MP4(15):
            return Mp2ComTreeRun(0, hlComJct15B, HlWork) ? MP4(32) : MP4(69);
        case MP4(4):
            return MP4(hlWhompWay[0][(HL_WHOMP(0) & 1) ^ 1]);
        case MP4(16):
            return MP4(hlWhompWay[1][(HL_WHOMP(1) & 1) ^ 1]);
        case MP4(9):
            return MP4(hlWhompWay[2][(HL_WHOMP(2) & 1) ^ 1]);
    }
    return 0;
}

static const Mp3BoardDef hlDef = { NULL, HlWalk, HlLand, Mp2StarNext, NULL, NULL };

void Mp2HlCreate(void)
{
    BoardSpaceInit(DATA_MAKE_NUM(DATADIR_W01, 0));
    Mp2StarInit(&hlStar);
    Mp3BoardCreate(&hlDef);
    if (HL_NIGHT()) {
        Mp3BoardPictureSwap(HL_FILE_NIGHT);
    }
    Mp3TurnHookSet(HlTurn);
    Mp3RoundEndHookSet(HlRoundEnd);
    Mp2BowserWaySet(HlBowserWay);
    Mp2BabyBowserCreate();
    Mp2ToadCreate();
    Mp2BankCoinsCreate(133, 132); /* D_80113BF4 */
    HlGatesCreate();
    HlWhompsCreate();
    HlBoosCreate();
    BoardSpaceLandEventFuncSet(HlHappening);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(MP2_BOARD_BANK(2)); /* Horror Land: shared MP2 board sounds + its own */
}

void Mp2HlDestroy(void)
{
    HlGatesKill();
    HlWhompsKill();
    HlBoosKill();
    Mp2BankCoinsKill();
    Mp2BabyBowserKill();
    Mp2ToadKill();
    Mp3TurnHookSet(NULL);
    Mp3RoundEndHookSet(NULL);
    Mp2BowserWaySet(NULL);
    Mp3BoardKill();
    BoardSpaceDestroy();
}
