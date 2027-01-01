/* Space Land (Mario Party 2 board 4, ROM board overlay 0x45, space file MainFS 10/67, picture HVQ dir 24, song 0x0A).
   MP2 boards thread 12-21, ported from the MP2 decomp overlay (m2c + asm of ovl_45, notes mp2-port/boards/RESEARCH.md
   "Space Land").
   Data: data/w54.bin (make_w5n.py <rom> 3 w54-links.json hvq24.png hvq01.png out).
   Trees: mk_mp2_tree.py <rom> 45 67 include/mp2board/sl_tree.inc prefix=Sl slComJct0=80110F9C slComJct0B=80111398
   slComJct8=801110E0 slComJct8B=801113D4 slComJct6=8011117C slComJct6B=80111404 slComStA=80111224 slComStB=8011129C
   slComStC=80111344 slComKey=80111484 slComGate0Way=80111068 slComGate1Way=80111110 slComGateB=80111374
   slComCheck0=80111964 slComCheck1=801119A0
   Board events: the Space Station laser (a countdown on the passes at 69 95 74 101; at 0 everyone on its path loses
   all their coins), the four-way station fork (120), the forks 0 / 8 / 6, two Skeleton Key gates (4 / 1), the police
   checkpoints (7 / 3: 5 coins puts up the barrier) and the shuttle (Happening Spaces 10 87 / 30 37 40). */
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
#include "game/board/ui.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/frand.h"
#include "game/wipe.h"
#include "game/window.h"
#include "game/pad.h"
#include "ext_math.h"
#include "dolphin/os.h"
#include "stdio.h"

#define MP4(mp2) ((mp2) + 1)
#define SL_U MP3_BOARD_UNIT
#define SL_MDL (0.1f * MP3_BOARD_UNIT)
#define SL_SLEEP(mp2Frames) HuPrcSleep((mp2Frames) * 2)

#define SL_FILE_GATE (MP2_FILE_BOARD + 0)     /* model 0x81 = 0A/0x1E2, MTN1 baked */
#define SL_FILE_BAR (MP2_FILE_BOARD + 1)      /* 0x84 = 0A/0x1E4, the checkpoint barrier */
#define SL_FILE_STATION (MP2_FILE_BOARD + 2)  /* 0x87 = 0A/0x1E7 */
#define SL_FILE_LASER (MP2_FILE_BOARD + 3)    /* 0x88 = 0A/0x1F0 */
#define SL_FILE_SHUTTLE (MP2_FILE_BOARD + 4)  /* 0x85 = 0A/0x1E5 */
#define SL_FILE_SHUTTLE2 (MP2_FILE_BOARD + 5) /* 0x86 = 0A/0x1E6: with the barrier up */
#define SL_FACE_KEY MP2_FACE_BOARD(0)         /* MP2 face 0x14 */
#define SL_FACE_POLICE MP2_FACE_BOARD(1)      /* 0x19 */

/* board state: MP2 D_800F8CE4[0] laser countdown (stored as 5 - count, so a new board starts at 5), [1] / [2] the
   barriers */
#define SL_LASER_USED (GWSystem.board_data[MP2_BOARD_DATA + 0])
#define SL_BAR(k) (GWSystem.board_data[MP2_BOARD_DATA + 1 + (k)])
#define SL_LASER() (5 - SL_LASER_USED)

static const Mp2StarDef slStar = {
    { 22, 97, 66, 39, 47, 43, 58 },
    { 106, 116, 125, 126, 127, 128, 129 },
    { 0, 1, 3, 6, 2, 4, 5 },
    { 0, 0, 0, 0, 1, 1, 1 },
    { 5, -1, -1, -1 },
};

static s32 SlWork(s32 k)
{
    if (k == 0) {
        return SL_LASER();
    }
    if (k == 1 || k == 2) {
        return SL_BAR(k - 1);
    }
    return 0;
}
#include "mp2board/sl_tree.inc"

static void SlSpacePos(s32 mp2, Vec *pos)
{
    BoardSpacePosGet(0, MP4(mp2), pos);
}

static float SlAngle(s32 fromMp2, s32 toMp2)
{
    Vec a, b;

    SlSpacePos(fromMp2, &a);
    SlSpacePos(toMp2, &b);
    return atan2d(b.x - a.x, b.z - a.z);
}

static void SlCamSpace(s32 mp2)
{
    BoardCameraTargetSpaceSet(MP4(mp2));
    BoardCameraMotionWait();
}

static void SlCamBack(s32 player)
{
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

static BOOL SlIsBowser(s32 player)
{
    return player < 0 || player >= 4;
}

static void SlWipe(s32 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 0x10 * 2);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

/* the forks 0 / 8 / 6 (80106B58 / 801071C0 / 801075D0) */
static void SlFork(s32 player, s32 space, s32 way0, s32 way1, const Mp2ComNode *tree)
{
    s32 ways[2];
    s32 next;

    ways[0] = MP4(way0);
    ways[1] = MP4(way1);
    if (GWPlayer[player].com) {
        next = ways[Mp2ComTreeRun(player, tree, SlWork) != 0];
        Mp3NavLinksSet(MP4(space), 1, &next);
    } else {
        Mp3NavLinksSet(MP4(space), 2, ways);
    }
}

/* the station (8010E828 at 120): four ways, a CPU asks three trees in turn */
static const s16 slStationWay[4] = { 139, 138, 137, 140 }; /* chain 8 / 0xA / 0xC / 0xF */

static void SlStation(s32 player)
{
    s32 ways[4], k, pick;

    for (k = 0; k < 4; k++) {
        ways[k] = MP4(slStationWay[k]);
    }
    if (GWPlayer[player].com) {
        pick = 0;
        if (Mp2ComTreeRun(player, slComStA, SlWork)) {
            pick = 1;
            if (Mp2ComTreeRun(player, slComStB, SlWork)) {
                pick = 2;
                if (Mp2ComTreeRun(player, slComStC, SlWork)) {
                    pick = 3;
                }
            }
        }
        Mp3NavLinksSet(MP4(120), 1, &ways[pick]);
    } else {
        Mp3NavLinksSet(MP4(120), 4, ways);
    }
}

/* ---- the gates (80106EC8 / 801072D8 at 4 / 1; models 0x81 at 121 / 122 facing 81 -> 4 / 103 -> 135, shut again
   at 121 / 122 by 80106700) ---- */
static const s16 slGateSpace[2] = { 4, 1 };
static const s16 slGateMdlSpace[2] = { 121, 122 };
static const s16 slGateOpen[2] = { 121, 135 }; /* chain 0xB / 0x10 */
static const s16 slGateShut[2] = { 33, 102 };  /* chain 5 / 0x13 */
static const s16 slGateFace[2][2] = { { 81, 4 }, { 103, 135 } };
static const s16 slGateCam[2] = { 0x79, 0x7A };
static s16 slGateMdl[2] = { -1, -1 };
static u8 slGateIsOpen[2];

static void SlGateSwing(s32 k, BOOL open)
{
    float t, end;

    if (slGateMdl[k] == -1 || slGateIsOpen[k] == open) {
        slGateIsOpen[k] = open;
        return;
    }
    slGateIsOpen[k] = open;
    if (open) {
        Item2SePlay(0x3CA, -1); /* D_80110C80-style per-land table [Space]; no shut sound in Space Land */
    }
    end = BoardModelMotionMaxTimeGet(slGateMdl[k]);
    if (end <= 0.0f) {
        return;
    }
    for (t = 0.0f; t <= end; t += 2.0f) {
        BoardModelMotionTimeSet(slGateMdl[k], open ? t : end - t);
        HuPrcVSleep();
    }
}

static void SlGatesCreate(void)
{
    Vec pos;
    s32 k;

    for (k = 0; k < 2; k++) {
        slGateMdl[k] = BoardModelCreate(MP2_FILE_NUM(SL_FILE_GATE), NULL, 0);
        slGateIsOpen[k] = FALSE;
        if (slGateMdl[k] == -1) {
            continue;
        }
        SlSpacePos(slGateMdlSpace[k], &pos);
        BoardModelPosSetV(slGateMdl[k], &pos);
        BoardModelRotYSet(slGateMdl[k], SlAngle(slGateFace[k][0], slGateFace[k][1]));
        BoardModelScaleSet(slGateMdl[k], SL_MDL, SL_MDL, SL_MDL);
        BoardModelMotionStart(slGateMdl[k], 0, 0);
        BoardModelMotionSpeedSet(slGateMdl[k], 0.0f);
        BoardModelMotionTimeSet(slGateMdl[k], 0.0f);
    }
}

static void SlGatesKill(void)
{
    s32 k;

    for (k = 0; k < 2; k++) {
        if (slGateMdl[k] != -1) {
            BoardModelKill(slGateMdl[k]);
            slGateMdl[k] = -1;
        }
    }
}

static s32 SlKeySlot(s32 player)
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

static void SlGateExec(s32 player, s32 k)
{
    s32 slot = SlKeySlot(player);
    s32 next = MP4(slGateShut[k]);
    s32 choice, ways[2];

    if (slot >= 0) {
        Mp3PlayerStop(player);
        SlCamSpace(slGateCam[k]);
        while (1) {
            choice = Mp2Choose(SL_FACE_KEY, 0x13, Mp2ComTreeRun(player, slComKey, SlWork), -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            BoardPlayerItemRemove(player, slot);
            Mp2Say(SL_FACE_KEY, 0x14, -1, -1);
            SlGateSwing(k, TRUE);
            SL_SLEEP(20);
            ways[0] = MP4(slGateOpen[k]);
            ways[1] = MP4(slGateShut[k]);
            if (GWPlayer[player].com) {
                next = ways[Mp2ComTreeRun(player, k == 0 ? slComGate0Way : slComGate1Way, SlWork) != 0];
            } else {
                Mp3NavLinksSet(MP4(slGateSpace[k]), 2, ways);
                next = BoardPlayerJunctionPick(player);
                if (next != ways[0] && next != ways[1]) {
                    next = ways[0];
                }
            }
            if (next != ways[0]) {
                SlGateSwing(k, FALSE);
            }
        } else {
            Mp2Say(SL_FACE_KEY, 0x15, -1, -1);
        }
        SlCamBack(player);
    }
    Mp3NavLinksSet(MP4(slGateSpace[k]), 1, &next);
}

/* ---- the Space Station (model 0x87 at 120) and its laser (8010EA40) ---- */
static const s16 slLaserPath[] = { 44, 42, 8, 61, 62, 63, 64, 66, 67, 68, 141, 120, 143, 60, 59, 58, 57, 56, 55, 0, 16, 17, -1 };
static s16 slStationMdl = -1;

static void SlLaserFire(s32 player)
{
    u32 hit = 0;
    s32 i, j, mdl, richest = -1, best = 0;
    BOOL anyone = FALSE;
    Vec a, b, p;

    for (j = 0; j < 4; j++) {
        for (i = 0; slLaserPath[i] != -1; i++) {
            if (GWPlayer[j].space_curr == MP4(slLaserPath[i]) && BoardPlayerCoinsGet(j) > 0) {
                anyone = TRUE;
            }
        }
    }
    SlCamSpace(120);
    Item2SePlay(0x125, -1);
    Mp2Say(MP2_FACE_LAND_BOWSER, anyone ? 0x257 : 0x256, -1, -1);
    Item2SePlay(0x123, -1);
    Mp2Say(MP2_FACE_LAND_BOWSER, 0x253, -1, -1);
    Item2SePlay(0x3C0, -1);
    SL_SLEEP(30);
    Item2SePlay(0x3C1, -1);
    /* the beam runs the path (model 0x88, func_80057150) and hits whoever stands on it */
    mdl = BoardModelCreate(MP2_FILE_NUM(SL_FILE_LASER), NULL, 0);
    if (mdl != -1) {
        BoardModelScaleSet(mdl, SL_MDL, SL_MDL, SL_MDL);
        BoardCameraTargetModelSet(mdl);
    }
    for (i = 0; slLaserPath[i + 1] != -1; i++) {
        s32 n;

        SlSpacePos(slLaserPath[i], &a);
        SlSpacePos(slLaserPath[i + 1], &b);
        if (mdl != -1) {
            BoardModelRotYSet(mdl, atan2d(b.x - a.x, b.z - a.z));
        }
        for (n = 1; n <= 8; n++) {
            p.x = a.x + (b.x - a.x) * n / 8;
            p.y = a.y + (b.y - a.y) * n / 8;
            p.z = a.z + (b.z - a.z) * n / 8;
            if (mdl != -1) {
                BoardModelPosSetV(mdl, &p);
            }
            HuPrcVSleep();
        }
        for (j = 0; j < 4; j++) {
            if (GWPlayer[j].space_curr == MP4(slLaserPath[i + 1]) && BoardPlayerCoinsGet(j) > 0 && !(hit & (1 << j))) {
                hit |= 1 << j;
                CharFXPlay(GWPlayer[j].character, 0x123); /* MP2 voice 0xFC */
                BoardPlayerMotionShiftSet(j, 6, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            }
        }
    }
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
    SlCamBack(player);
    Item2SePlay(0x122, -1);
    Mp2Say(MP2_FACE_LAND_BOWSER, 0x254, -1, -1);
    for (j = 0; j < 4; j++) {
        if ((hit & (1 << j)) && BoardPlayerCoinsGet(j) > best) {
            best = BoardPlayerCoinsGet(j);
            richest = j;
        }
    }
    for (j = 0; j < 4; j++) {
        if (hit & (1 << j)) {
            BoardPlayerCoinsAdd(j, -BoardPlayerCoinsGet(j)); /* everything they have */
        }
    }
    (void)richest;
    if (hit) {
        SL_SLEEP(30);
    }
}

static void SlLaserPass(s32 player)
{
    if (SlIsBowser(player)) {
        return;
    }
    Item2SePlay(0x3BF, -1);
    SL_LASER_USED++;
    if (SL_LASER() > 0) {
        return;
    }
    Mp3PlayerStop(player);
    Item2SePlay(0x3CB, -1);
    SL_SLEEP(20);
    SlLaserFire(player);
    Item2SePlay(0x3BF, -1);
    SL_LASER_USED = 0; /* back to 5 */
}

/* ---- the police checkpoints (8010F8E0 at 7 / 3): 5 coins puts up the barrier (model 0x84) at 133 / 136 ---- */
static const s16 slBarSpace[2] = { 133, 136 };
static const s16 slBarFrom[2] = { 114, 118 };
static const s16 slPoliceCam[2] = { 0x6D, 0x6E };
static s16 slBarMdl[2] = { -1, -1 };

static void SlBarShow(s32 k, BOOL slide)
{
    Vec a, b, p;
    s32 n;

    if (slBarMdl[k] == -1) {
        slBarMdl[k] = BoardModelCreate(MP2_FILE_NUM(SL_FILE_BAR), NULL, 0);
        if (slBarMdl[k] == -1) {
            return;
        }
        BoardModelScaleSet(slBarMdl[k], SL_MDL, SL_MDL, SL_MDL);
    }
    SlSpacePos(slBarFrom[k], &a);
    SlSpacePos(slBarSpace[k], &b);
    BoardModelRotYSet(slBarMdl[k], atan2d(b.x - a.x, b.z - a.z));
    if (!slide) {
        BoardModelPosSetV(slBarMdl[k], &b);
        return;
    }
    for (n = 1; n <= 40; n++) {
        p.x = a.x + (b.x - a.x) * n / 40;
        p.y = a.y + (b.y - a.y) * n / 40;
        p.z = a.z + (b.z - a.z) * n / 40;
        BoardModelPosSetV(slBarMdl[k], &p);
        HuPrcVSleep();
    }
}

static void SlBarKill(s32 k)
{
    if (slBarMdl[k] != -1) {
        BoardModelKill(slBarMdl[k]);
        slBarMdl[k] = -1;
    }
}

static void SlPoliceExec(s32 player, s32 k)
{
    s32 choice;

    if (SlIsBowser(player)) {
        return;
    }
    Mp3PlayerStop(player);
    SlCamSpace(slPoliceCam[k]);
    if (SL_BAR(k)) {
        Mp2Say(-1, 0x42A, -1, -1);
    } else if (BoardPlayerCoinsGet(player) < 5) {
        Mp2Say(SL_FACE_POLICE, 0x429, -1, -1);
    } else {
        while (1) {
            choice = Mp2Choose(SL_FACE_POLICE, 0x428, Mp2ComTreeRun(player, k == 0 ? slComCheck0 : slComCheck1, SlWork), -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            BoardPlayerCoinsAdd(player, -5);
            SL_SLEEP(30);
            Mp2Say(SL_FACE_POLICE, 0x42C, -1, -1);
            SlCamSpace(slBarSpace[k]);
            SlBarShow(k, TRUE);
            Mp2Say(SL_FACE_POLICE, 0x42D, -1, -1);
            SL_BAR(k) = 1;
        } else {
            Mp2Say(SL_FACE_POLICE, 0x42B, -1, -1);
        }
    }
    SlCamBack(player);
}

/* ---- the shuttle (8011012C(k), Happening Spaces 10 87 -> 0, 30 37 40 -> 1): it runs its road and takes everyone
   on it along to the end; with the barrier up it goes on further (and faster), then the barrier comes down ---- */
static const s16 slShuttle0[] = { 113, 14, 13, 12, 11, 98, 87, 76, 65, 54, 43, 32, 21, 10, 114, -1 };
static const s16 slShuttle0b[] = { 113, 14, 13, 12, 11, 98, 87, 76, 65, 54, 43, 32, 21, 10, 7, 53, 6, 52, 51, 50, 49, 5, 48, 47, 46, 115, -1 };
static const s16 slShuttle1[] = { 117, 41, 40, 39, 38, 37, 36, 35, 34, 33, 4, 31, 30, 29, 118, -1 };
static const s16 slShuttle1b[] = { 117, 41, 40, 39, 38, 37, 36, 35, 34, 33, 4, 31, 30, 29, 3, 28, 27, 26, 2, 25, 24, 23, 22, 20, 19, 119, -1 };
static const s16 *const slShuttleRoad[2][2] = { { slShuttle0, slShuttle0b }, { slShuttle1, slShuttle1b } };

static void SlShuttleExec(s32 k)
{
    s32 bar = SL_BAR(k) != 0;
    const s16 *road = slShuttleRoad[k][bar];
    s32 n = 0, i, j, mdl, last, step, steps;
    s32 on[4];
    Vec a, b, p;

    for (n = 0; road[n] != -1; n++) {
    }
    last = road[n - 1];
    for (j = 0; j < 4; j++) {
        on[j] = 0;
        for (i = 1; i < n - 1; i++) {
            if (GWPlayer[j].space_curr == MP4(road[i])) {
                on[j] = 1;
            }
        }
    }
    Item2SePlay(bar ? 0x3B9 : 0x3BA, -1);
    SlWipe(WIPE_MODE_OUT);
    mdl = BoardModelCreate(MP2_FILE_NUM(bar ? SL_FILE_SHUTTLE2 : SL_FILE_SHUTTLE), NULL, 0);
    if (mdl != -1) {
        BoardModelScaleSet(mdl, SL_MDL, SL_MDL, SL_MDL);
        SlSpacePos(road[0], &a);
        BoardModelPosSetV(mdl, &a);
        BoardCameraTargetModelSet(mdl);
    }
    SlWipe(WIPE_MODE_IN);
    steps = bar ? 10 : 12; /* MP2 speed 3.0 / 2.5 */
    for (i = 0; i + 1 < n; i++) {
        SlSpacePos(road[i], &a);
        SlSpacePos(road[i + 1], &b);
        if (mdl != -1) {
            BoardModelRotYSet(mdl, atan2d(b.x - a.x, b.z - a.z));
        }
        for (step = 1; step <= steps; step++) {
            p.x = a.x + (b.x - a.x) * step / steps;
            p.y = a.y + (b.y - a.y) * step / steps;
            p.z = a.z + (b.z - a.z) * step / steps;
            if (mdl != -1) {
                BoardModelPosSetV(mdl, &p);
            }
            for (j = 0; j < 4; j++) {
                if (on[j] == 2) {
                    BoardPlayerPosSetV(j, &p);
                }
            }
            HuPrcVSleep();
        }
        for (j = 0; j < 4; j++) {
            if (on[j] == 1 && GWPlayer[j].space_curr == MP4(road[i + 1])) {
                on[j] = 2; /* picked up */
                CharFXPlay(GWPlayer[j].character, 0x123); /* MP2 voice 0x111 */
            }
        }
    }
    SlWipe(WIPE_MODE_OUT);
    SlSpacePos(last, &b);
    for (j = 0; j < 4; j++) {
        if (on[j]) {
            static const float ofs[4][2] = { { 0, 0 }, { -5, -5 }, { 5, 5 }, { -10, -10 } };

            p = b;
            p.x += ofs[j][0] * SL_U;
            p.z += ofs[j][1] * SL_U;
            BoardPlayerPosSetV(j, &p);
            GWPlayer[j].space_curr = MP4(last);
            Mp3NavBackSet(j, 0);
        }
    }
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
    SL_BAR(k) = 0;
    SlBarKill(k);
    BoardCameraTargetPlayerSet(GWSystem.player_curr);
    SlWipe(WIPE_MODE_IN);
}

static s32 SlHappening(void)
{
    s32 player = GWSystem.player_curr;
    s32 space = GWPlayer[player].space_curr;

    if (space == MP4(10) || space == MP4(87)) {
        SlShuttleExec(0);
    } else if (space == MP4(30) || space == MP4(37) || space == MP4(40)) {
        SlShuttleExec(1);
    }
    return 0;
}

static void SlTurn(s32 player)
{
    Mp2StarTypesApply();
}

/* event tables 801117B4 / 80111B04 / 8011181C, activation 1 = passing */
static s32 SlWalk(s32 player, s32 space, s32 back)
{
    BOOL passing = GWPlayer[player].roll > 1;

    if (Mp2StarExec(player, space)) {
        return 1;
    }
    if (Mp2BabyBowserExec(player, space)) {
        return 0;
    }
    switch (space) {
        case MP4(12):
        case MP4(34):
            if (passing) {
                Mp2BankExec(player, FALSE);
            }
            break;

        case MP4(2):
            Mp2ShopExec(player);
            break;

        case MP4(9):
        case MP4(5):
            Mp2BooExec(player);
            break;

        case MP4(0):
            SlFork(player, 0, 16, 55, slComJct0);
            break;

        case MP4(8):
            SlFork(player, 8, 42, 61, slComJct8);
            break;

        case MP4(6):
            SlFork(player, 6, 53, 88, slComJct6);
            break;

        case MP4(120):
            SlStation(player);
            break;

        case MP4(4):
            SlGateExec(player, 0);
            break;

        case MP4(1):
            SlGateExec(player, 1);
            break;

        case MP4(121):
            SlGateSwing(0, FALSE);
            break;

        case MP4(122):
            SlGateSwing(1, FALSE);
            break;

        case MP4(69):
        case MP4(95):
        case MP4(74):
        case MP4(101):
            SlLaserPass(player);
            break;

        case MP4(7):
            SlPoliceExec(player, 0);
            break;

        case MP4(3):
            SlPoliceExec(player, 1);
            break;
    }
    return 0;
}

static BOOL SlLand(s32 player, s32 space)
{
    return Mp2LandExec(player, space);
}

/* Bowser's turn: gates shut, his own trees at the forks, a random way at the station */
static s32 SlBowserWay(s32 space)
{
    switch (space) {
        case MP4(4):
            return MP4(33);
        case MP4(1):
            return MP4(102);
        case MP4(0):
            return Mp2ComTreeRun(0, slComJct0B, SlWork) ? MP4(55) : MP4(16);
        case MP4(8):
            return Mp2ComTreeRun(0, slComJct8B, SlWork) ? MP4(61) : MP4(42);
        case MP4(6):
            return Mp2ComTreeRun(0, slComJct6B, SlWork) ? MP4(88) : MP4(53);
        case MP4(120):
            return MP4(slStationWay[frandmod(4)]);
    }
    return 0;
}

static const Mp3BoardDef slDef = { NULL, SlWalk, SlLand, Mp2StarNext, NULL, NULL };

void Mp2SlCreate(void)
{
    Vec pos;
    s32 k;

    BoardSpaceInit(DATA_MAKE_NUM(DATADIR_W01, 0));
    Mp2StarInit(&slStar);
    Mp3BoardCreate(&slDef);
    Mp3TurnHookSet(SlTurn);
    Mp3RoundEndHookSet(Mp2BowserTurn);
    Mp2BowserWaySet(SlBowserWay);
    Mp2BabyBowserCreate();
    Mp2ToadCreate();
    Mp2BankCoinsCreate(124, 123); /* D_80110E1C */
    SlGatesCreate();
    slStationMdl = BoardModelCreate(MP2_FILE_NUM(SL_FILE_STATION), NULL, 0);
    if (slStationMdl != -1) {
        SlSpacePos(120, &pos);
        BoardModelPosSetV(slStationMdl, &pos);
        BoardModelScaleSet(slStationMdl, SL_MDL, SL_MDL, SL_MDL);
        BoardModelMotionStart(slStationMdl, 0, HU3D_MOTATTR_LOOP);
    }
    for (k = 0; k < 2; k++) {
        if (SL_BAR(k)) {
            SlBarShow(k, FALSE); /* 80106954 */
        }
    }
    BoardSpaceLandEventFuncSet(SlHappening);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(MP2_BOARD_BANK(3)); /* Space Land: shared MP2 board sounds + its own */
}

void Mp2SlDestroy(void)
{
    SlGatesKill();
    SlBarKill(0);
    SlBarKill(1);
    if (slStationMdl != -1) {
        BoardModelKill(slStationMdl);
        slStationMdl = -1;
    }
    Mp2BankCoinsKill();
    Mp2BabyBowserKill();
    Mp2ToadKill();
    Mp3TurnHookSet(NULL);
    Mp3RoundEndHookSet(NULL);
    Mp2BowserWaySet(NULL);
    Mp3BoardKill();
    BoardSpaceDestroy();
}
