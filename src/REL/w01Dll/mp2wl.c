/* Western Land (Mario Party 2 board 1, ROM board overlay 0x3E, space file MainFS 10/64, picture HVQ dir 2).
   MP2 boards thread 12-20, ported from the MP2 decomp overlay asm (asm/nonmatchings/overlays/ovl_3E_name).
   Data: data/w51.bin (mp2-port/boards/tools/make_w5n.py <rom> 0 ...). In progress: MP2's direction block picture for the train
   ride (now a coin flip), the hootenanny's dance. */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/mp2board.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/wipe.h"
#include "game/board/item2.h"
#include "game/board/window.h"
#include "game/board/com.h"
#include "game/board/view.h"
#include "ext_math.h"
#include "dolphin/os.h"

#define MP4(mp2) ((mp2) + 1)

/* D_80111984 star spots, D_80111994 Toads, D_80111950 order, D_80111960 keep, D_80111970 never Baby Bowser */
static const Mp2StarDef wlStar = {
    { 55, 72, 135, 142, 126, 90, 47 },
    { 147, 158, 162, 163, 161, 160, 164 },
    { 3, 4, 2, 0, 1, 5, 6 },
    { 0, 0, 0, 0, 0, 1, 4 },
    { 6, -1, -1, -1 },
};

/* ---- the train (func_80106C44 create, func_80106FE0 forward run, func_801075F8 backward run, func_801069C8 the
   car 12 frames behind, func_80106DCC a player hit, func_80110794 stations, func_80110F78 Happening).
   The train stands at station WL_TRAIN_AT (D_800F8CE4): 0 by space 174, 1 by 176, 2 by 178, at the first space of
   track chain 19 + n; a run follows that chain to its end (the next station). ---- */
#define WL_TRAIN_AT (GWSystem.board_data[MP2_BOARD_DATA])
#define WL_FILE_TRAIN (MP2_FILE_BOARD + 0) /* model 0x74 (dir 0x0A file 0x18A) */
#define WL_FILE_CAR (MP2_FILE_BOARD + 1)   /* model 0x75 (0x18B) */
#define WL_MDL (0.1f * MP3_BOARD_UNIT)     /* model scale 1.0 x the picture camera's 0.1, MP4 units */
#define WL_U MP3_BOARD_UNIT
#define WL_FACE_TRAIN MP2_FACE_8
#define WL_HIST 12

/* track chains 19-21 (MP2 space indices), the spaces whose players the train hits (D_80111BF4, counts D_801135A4),
   the platform each station puts a rider off at (D_80112750 chain / D_80112758 index) and the space before it */
static const s16 wlTrack0[] = { 29, 30, 31, 32, 1, 2, 3, 25, 26, 61, 4 };
static const s16 wlTrack1[] = { 4, 5, 6, 7, 8, 9, 10, 12, 13 };
static const s16 wlTrack2[] = { 13, 14, 15, 16, 17, 18, 19, 20, 21, 23, 24, 0, 11, 22, 27, 28, 29 };
static const s16 *const wlTrack[3] = { wlTrack0, wlTrack1, wlTrack2 };
static const s16 wlTrackNum[3] = { 11, 9, 17 };
static const s16 wlHit0[] = { 45, 52, 53, 54, 55, 56, 57, 58, 59, 61, 62, 63, 64, 65 };
static const s16 wlHit1[] = { 68, 69, 70, 72, 73, 74, 75, 76, 77, 78, 79, 80, 82 };
static const s16 wlHit2[] = { 85, 86, 87, 88, 89, 90, 91, 93, 94, 95, 96, 97, 101, 92, 103, 114, 125 };
static const s16 *const wlHit[3] = { wlHit0, wlHit1, wlHit2 };
static const s16 wlHitNum[3] = { 14, 13, 17 };
static const s16 wlStation[3] = { 174, 176, 178 };
static const s16 wlStationBack[3] = { 136, 66, 83 };
/* D_80112760: where the players the train hit land around the start space */
static const float wlHitOfs[4][2] = { { 20.0f, -5.0f }, { 30.0f, -5.0f }, { 20.0f, 5.0f }, { 30.0f, 5.0f } };
#define WL_START 165

static s16 wlTrainMdl = -1;
static s16 wlCarMdl = -1;
static Vec wlTrainPos;
static float wlTrainRot;
static Vec wlHistPos[WL_HIST];
static float wlHistRot[WL_HIST];
static s32 wlHistAt;
static s32 wlRider = -1;

static void WlSpacePos(s32 mp2, Vec *pos)
{
    BoardSpacePosGet(0, MP4(mp2), pos);
}

static void WlTrainApply(void)
{
    s32 i;

    if (wlTrainMdl == -1) {
        return;
    }
    BoardModelPosSetV(wlTrainMdl, &wlTrainPos);
    BoardModelRotYSet(wlTrainMdl, wlTrainRot);
    /* func_801069C8: the car takes the loco's place of 12 frames ago */
    wlHistPos[wlHistAt] = wlTrainPos;
    wlHistRot[wlHistAt] = wlTrainRot;
    wlHistAt = (wlHistAt + 1) % WL_HIST;
    i = wlHistAt;
    BoardModelPosSetV(wlCarMdl, &wlHistPos[i]);
    BoardModelRotYSet(wlCarMdl, wlHistRot[i]);
    if (wlRider >= 0) {
        /* func_80106944: the rider sits in the car */
        Vec p = wlHistPos[i];

        p.y += 7.0f * WL_U;
        BoardPlayerPosSetV(wlRider, &p);
        BoardPlayerRotYSet(wlRider, wlHistRot[i]);
    }
}

static void WlTrainPlace(void)
{
    Vec a, b;
    s32 i;
    s32 at = WL_TRAIN_AT % 3;

    WlSpacePos(wlTrack[at][0], &a);
    WlSpacePos(wlTrack[at][1], &b);
    wlTrainPos = a;
    wlTrainRot = atan2d(b.x - a.x, b.z - a.z);
    for (i = 0; i < WL_HIST; i++) {
        wlHistPos[i] = a;
        wlHistRot[i] = wlTrainRot;
    }
    wlHistAt = 0;
    WlTrainApply();
}

static void WlTrainCreate(void)
{
    wlTrainMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_W01, WL_FILE_TRAIN), NULL, 0);
    wlCarMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_W01, WL_FILE_CAR), NULL, 0);
    if (wlTrainMdl == -1 || wlCarMdl == -1) {
        OSReport("western: train models missing\n");
        return;
    }
    BoardModelScaleSet(wlTrainMdl, WL_MDL, WL_MDL, WL_MDL);
    BoardModelScaleSet(wlCarMdl, WL_MDL, WL_MDL, WL_MDL);
    wlRider = -1;
    WlTrainPlace();
}

static void WlTrainKill(void)
{
    if (wlTrainMdl != -1) {
        BoardModelKill(wlTrainMdl);
        wlTrainMdl = -1;
    }
    if (wlCarMdl != -1) {
        BoardModelKill(wlCarMdl);
        wlCarMdl = -1;
    }
}

/* func_80106DCC: a player on the track flies 100 away from the train (30 frames) and is put back to start */
static void WlTrainHit(s32 player)
{
    Vec from, to, d;
    float len;

    Item2SePlay(0x3A8, -1);
    BoardPlayerPosGet(player, &from);
    VECSubtract(&from, &wlTrainPos, &d);
    d.y = 0.0f;
    len = VECMag(&d);
    if (len < 1.0f) {
        d.x = 1.0f;
        d.z = 0.0f;
        len = 1.0f;
    }
    to.x = from.x + d.x / len * 100.0f * WL_U;
    to.y = from.y;
    to.z = from.z + d.z / len * 100.0f * WL_U;
    BoardPlayerPosLerpStart(player, &from, &to, 30 * 2);
}

static void WlWipe(s32 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 0x10 * 2);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

/* the players the run hit stand around the start space (D_80112760), dropped from 120 up */
static void WlHitPlayersStart(s32 hit)
{
    Vec start, from, to;
    s32 i;

    WlSpacePos(WL_START, &start);
    for (i = 0; i < 4; i++) {
        if (!(hit & (1 << i))) {
            continue;
        }
        GWPlayer[i].space_curr = MP4(WL_START);
        Mp3NavBackSet(i, 0);
        to = start;
        to.x += wlHitOfs[i][0] * WL_U;
        to.z += wlHitOfs[i][1] * WL_U;
        from = to;
        from.y += 120.0f * WL_U;
        BoardPlayerPosLerpStart(i, &from, &to, 10 * 2);
        HuAudFXPlay(0xFC);
    }
    BoardCameraTargetSpaceSet(MP4(WL_START));
    BoardCameraMotionWait();
    HuPrcSleep(60 * 2);
}

/* one run, forward (func_80106FE0) or backward (func_801075F8); the bit mask of the players it hit */
static s32 WlTrainRun(BOOL forward, s32 rider)
{
    s32 at, n, k, step, frames, f, hitIdx, hitEnd, hitDir, p, hit = 0;
    const s16 *track;
    const s16 *hitList;
    Vec a, b;
    float rot0, rot1, dr;

    if (wlTrainMdl == -1) {
        return 0;
    }
    if (!forward) {
        WL_TRAIN_AT = (WL_TRAIN_AT + 2) % 3;
    }
    at = WL_TRAIN_AT % 3;
    track = wlTrack[at];
    n = wlTrackNum[at];
    hitList = wlHit[at];
    hitIdx = forward ? 0 : wlHitNum[at] - 1;
    hitEnd = forward ? wlHitNum[at] : -1;
    hitDir = forward ? 1 : -1;
    wlRider = rider;
    BoardCameraTargetModelSet(wlTrainMdl);
    Item2SePlay(0x398, -1);
    for (k = 0; k < n - 1; k++) {
        step = forward ? k : n - 1 - k;
        WlSpacePos(track[step], &a);
        WlSpacePos(track[forward ? step + 1 : step - 1], &b);
        /* 2 MP2 units a frame (MP2 frame = 2 here), turning toward the next space over the same time */
        frames = (s32)(VECDistance(&a, &b) / (1.0f * WL_U));
        if (frames < 1) {
            frames = 1;
        }
        rot0 = wlTrainRot;
        rot1 = atan2d(b.x - a.x, b.z - a.z);
        dr = rot1 - rot0;
        while (dr > 180.0f) {
            dr -= 360.0f;
        }
        while (dr < -180.0f) {
            dr += 360.0f;
        }
        Item2SePlay(0x399, -1);
        for (f = 1; f <= frames; f++) {
            float t = (float)f / frames;

            wlTrainPos.x = a.x + (b.x - a.x) * t;
            wlTrainPos.y = a.y + (b.y - a.y) * t;
            wlTrainPos.z = a.z + (b.z - a.z) * t;
            wlTrainRot = rot0 + dr * t;
            WlTrainApply();
            HuPrcVSleep();
            if (hitIdx != hitEnd) {
                Vec h;

                WlSpacePos(hitList[hitIdx], &h);
                if (VECDistance(&h, &wlTrainPos) <= 20.0f * WL_U) {
                    for (p = 0; p < 4; p++) {
                        if (p != rider && GWPlayer[p].space_curr == MP4(hitList[hitIdx]) && !(hit & (1 << p))) {
                            WlTrainHit(p);
                            hit |= 1 << p;
                        }
                    }
                    hitIdx += hitDir;
                }
            }
        }
    }
    Item2SePlay(0x39A, -1);
    wlRider = -1;
    if (forward) {
        WL_TRAIN_AT = (WL_TRAIN_AT + 1) % 3;
    }
    WlTrainPlace();
    return hit;
}

/* func_80110794: the station whose platform the train stands at sells a ride for 5 coins */
static void WlStationExec(s32 player, s32 space)
{
    s32 st, choice, hit;
    BOOL forward;
    Vec pos;

    for (st = 0; st < 3; st++) {
        if (space == MP4(wlStation[st])) {
            break;
        }
    }
    if (st >= 3 || st != WL_TRAIN_AT % 3) {
        return;
    }
    Mp3PlayerStop(player);
    HuPrcSleep(8 * 2);
    if (BoardPlayerCoinsGet(player) < 5) {
        Mp2Say(WL_FACE_TRAIN, 0x675, -1, -1);
        return;
    }
    while (1) {
        choice = Mp2Choose(WL_FACE_TRAIN, 0x66F, GWPlayer[player].com ? 0 : 0, -1);
        if (choice != 2) {
            break;
        }
        BoardViewMapExec(player);
    }
    if (choice != 0) {
        Mp2Say(WL_FACE_TRAIN, 0x670, -1, -1);
        return;
    }
    BoardPlayerCoinsAdd(player, -5);
    HuAudFXPlay(14);
    HuPrcSleep(30 * 2);
    Mp2Say(WL_FACE_TRAIN, 0x671, -1, -1);
    /* MP2's direction block (func_80048A48 mode 3): the Goomba face sends the train backwards */
    forward = BoardRandMod(2) != 0;
    Item2SePlay(forward ? 0xC : 0xD, -1);
    Mp2Say(WL_FACE_TRAIN, forward ? 0x672 : 0x673, -1, -1);
    hit = WlTrainRun(forward, player);
    if (hit) {
        WlWipe(WIPE_MODE_OUT);
        WlWipe(WIPE_MODE_IN);
        WlHitPlayersStart(hit);
        Mp2Say(WL_FACE_TRAIN, 0x674, -1, -1);
    }
    /* off at the platform of the station the train came to, the walk goes on from there */
    st = WL_TRAIN_AT % 3;
    WlSpacePos(wlStation[st], &pos);
    BoardPlayerPosSetV(player, &pos);
    GWPlayer[player].space_curr = MP4(wlStation[st]);
    Mp3NavBackSet(player, MP4(wlStationBack[st]));
    Mp3NavApply(MP4(wlStation[st]), MP4(wlStationBack[st]));
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

/* func_80110F78: a Happening Space runs the train on to the next station (nobody rides) */
static s32 WlHappening(void)
{
    s32 hit;

    hit = WlTrainRun(TRUE, -1);
    if (hit) {
        WlHitPlayersStart(hit);
    }
    BoardCameraTargetPlayerSet(GWSystem.player_curr);
    BoardCameraMotionWait();
    return 0;
}

/* ---- func_8010FD84 at space 171: for 20 coins the host (MP2 face 0x16) throws a hootenanny and everyone comes over
   to the player's space (the others get the player's chain place, D_8011271C offsets around it) ---- */
#define WL_FACE_HOOT MP2_FACE_BOARD(0)
static const float wlPartyOfs[4][2] = { { -7.0f, 7.0f }, { -7.0f, -7.0f }, { 7.0f, -7.0f }, { 7.0f, 7.0f } };

static void WlPartyExec(s32 player)
{
    s32 choice, i, k;
    Vec at, to, from;

    Mp3PlayerStop(player);
    if (BoardPlayerCoinsGet(player) < 20) {
        Mp2Say(WL_FACE_HOOT, 0xF0, -1, -1);
        return;
    }
    while (1) {
        choice = Mp2Choose(WL_FACE_HOOT, 0xEF, 0, -1);
        if (choice != 2) {
            break;
        }
        BoardViewMapExec(player);
    }
    if (choice != 0) {
        Mp2Say(WL_FACE_HOOT, 0xF1, -1, -1);
        return;
    }
    BoardPlayerCoinsAdd(player, -20);
    HuAudFXPlay(14);
    HuPrcSleep(30 * 2);
    Mp2Say(WL_FACE_HOOT, 0xF2, -1, -1);
    BoardSpacePosGet(0, GWPlayer[player].space_curr, &at);
    for (i = 0, k = 1; i < 4; i++) {
        if (i == player) {
            continue;
        }
        /* they walk over (60 MP2 frames) and take the player's place on the board */
        BoardPlayerPosGet(i, &from);
        to = at;
        to.x += wlPartyOfs[k][0] * WL_U;
        to.z += wlPartyOfs[k][1] * WL_U;
        BoardPlayerPosLerpStart(i, &from, &to, 60 * 2);
        GWPlayer[i].space_curr = GWPlayer[player].space_curr;
        Mp3NavBackSet(i, Mp3NavBackGet(player));
        k++;
    }
    BoardCameraTargetPlayerSet(player);
    HuPrcSleep(60 * 2);
    to = at;
    to.x += wlPartyOfs[0][0] * WL_U;
    to.z += wlPartyOfs[0][1] * WL_U;
    BoardPlayerPosGet(player, &from);
    BoardPlayerPosLerpStart(player, &from, &to, 10 * 2);
    HuPrcSleep(15 * 2);
    Mp2Say(WL_FACE_HOOT, 0xF3, -1, -1);
    Item2SePlay(0x103, -1);
    for (i = 0; i < 4; i++) {
        BoardPlayerMotionShiftSet(i, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* the joy pose */
    }
    HuPrcSleep(60 * 2);
    for (i = 0; i < 4; i++) {
        BoardPlayerIdleSet(i);
    }
    HuAudFXPlay(0xFC);
}

static void WlTurn(s32 player)
{
    Mp2StarTypesApply();
}

/* event tables D_80112484, D_8011280C, D_801124EC (activation 1 = passing) */
static s32 WlWalk(s32 player, s32 space, s32 back)
{
    BOOL passing = GWPlayer[player].roll > 1;

    if (Mp2StarExec(player, space)) { /* func_80108E0C at the seven star spots: Toad */
        return 1;
    }
    if (Mp2BabyBowserExec(player, space)) { /* ... and Baby Bowser */
        return 0;
    }
    switch (space) {
        case MP4(94):
        case MP4(138):
            if (passing) {
                Mp2BankExec(player, FALSE); /* func_8010964C */
            }
            break;

        case MP4(167):
            Mp2ShopExec(player); /* func_80109B30 */
            break;

        case MP4(175):
        case MP4(180):
            Mp2BooExec(player); /* func_8010BA48 */
            break;

        case MP4(169):
            Mp2GateExec(player, space, MP4(148), MP4(132)); /* func_80108424: chain 0xF opened, 0xE shut */
            break;

        case MP4(170):
            Mp2GateExec(player, space, MP4(149), MP4(39)); /* func_8010871C: chain 0x12 opened, 0x11 shut */
            break;

        case MP4(171):
            WlPartyExec(player);
            break;

        case MP4(174):
        case MP4(176):
        case MP4(178):
            WlStationExec(player, space);
            break;
    }
    return 0;
}

static BOOL WlLand(s32 player, s32 space)
{
    return Mp2LandExec(player, space);
}

/* Bowser's turn: the Keyed Gates stay shut (func_80108424 / func_8010871C: no key) */
static s32 WlBowserWay(s32 space)
{
    switch (space) {
        case MP4(169):
            return MP4(132);
        case MP4(170):
            return MP4(39);
    }
    return 0;
}

static const Mp3BoardDef wlDef = { NULL, WlWalk, WlLand, Mp2StarNext, NULL, NULL };

void Mp2WlCreate(void)
{
    BoardSpaceInit(DATA_MAKE_NUM(DATADIR_W01, 0));
    Mp2StarInit(&wlStar);
    Mp3BoardCreate(&wlDef);
    Mp3TurnHookSet(WlTurn);
    Mp3RoundEndHookSet(Mp2BowserTurn);
    Mp2BowserWaySet(WlBowserWay);
    Mp2BabyBowserCreate();
    Mp2ToadCreate();
    Mp2BankCoinsCreate(151, 150); /* D_80111A6C */
    WlTrainCreate();
    BoardSpaceLandEventFuncSet(WlHappening);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(MP2_BOARD_BANK(0)); /* Western Land: shared MP2 board sounds + its own (mk_mp2boardsnd.py) */
}

void Mp2WlDestroy(void)
{
    WlTrainKill();
    Mp2BankCoinsKill();
    Mp2BabyBowserKill();
    Mp2ToadKill();
    Mp3TurnHookSet(NULL);
    Mp3RoundEndHookSet(NULL);
    Mp2BowserWaySet(NULL);
    Mp3BoardKill();
    BoardSpaceDestroy();
}
