/* Mystery Land (Mario Party 2 board 5, ROM board overlay 0x47, space file MainFS 10/68, picture HVQ dir 30, song 0x0C).
   MP2 boards thread 12-21, ported from the MP2 decomp overlay (m2c + asm of ovl_47, notes mp2-port/boards/RESEARCH.md
   "Mystery Land").
   Data: data/w55.bin (make_w5n.py <rom> 4 w55-links.json hvq30.png hvq01.png out).
   Trees: mk_mp2_tree.py <rom> 47 68 include/mp2board/ml_tree.inc prefix=Ml mlComJct112=80110C74 mlComBowser=80110C8C
   mlComKey0=80110CA0 mlComKey1=80110CB8 mlComGate0Way=80110BF0 mlComGate1Way=80110C50 mlComCurse=80111200
   mlComCurseP0=8011153C mlComCurseP1=8011159C mlComCurseP2=801115FC mlComCurseP3=8011165C mlComRelic0=801116DC
   mlComRelic1=801116F4
   Board events: the Slow Curse (105 / 111: 5 coins, someone moves 1 to 3 spaces next turn), the two relics (103 /
   109: 10 coins, the aliens beam you to the other relic, 1 in 6 to space 72), the warp Happening Spaces (five groups,
   each to its own place, the last one anywhere), two Skeleton Key gates (107 / 110) and the fork at 112. */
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
#define ML_U MP3_BOARD_UNIT
#define ML_MDL (0.1f * MP3_BOARD_UNIT)
#define ML_SLEEP(mp2Frames) HuPrcSleep((mp2Frames) * 2)

#define ML_FILE_GATE (MP2_FILE_BOARD + 0)  /* model 0x82 = 0A/0x200, MTN1 baked */
#define ML_FILE_CURSE (MP2_FILE_BOARD + 1) /* 0x8A = 0A/0x206, the Slow Curse cloud */
#define ML_FILE_SHIP (MP2_FILE_BOARD + 2)  /* 0x89 = 0A/0x201, the aliens' ship */
#define ML_FILE_BEAM (MP2_FILE_BOARD + 3)  /* 0x8B = 0A/0x207, its beam */
#define ML_FACE_KEY MP2_FACE_BOARD(0)      /* MP2 face 0x14 */
#define ML_FACE_CURSE MP2_FACE_BOARD(1)    /* 0x1C */
#define ML_FACE_ALIEN MP2_FACE_BOARD(2)    /* 0x1D */

/* board state: MP2 D_800F8CE4[0..3] = player p carries the Slow Curse to their next turn */
#define ML_CURSE(p) (GWSystem.board_data[MP2_BOARD_DATA + (p)])

static const Mp2StarDef mlStar = {
    { 26, 33, 46, 51, 61, 69, 7 },
    { 81, 92, 95, 96, 97, 98, 99 },
    { 0, 1, 2, 3, 6, 4, 5 },
    { 0, 0, 0, 0, 0, 1, 1 },
    { 6, -1, -1, -1 },
};

static s32 MlWork(s32 k)
{
    return 0;
}
#include "mp2board/ml_tree.inc"

static void MlSpacePos(s32 mp2, Vec *pos)
{
    BoardSpacePosGet(0, MP4(mp2), pos);
}

static float MlAngleV(Vec *a, Vec *b)
{
    return atan2d(b->x - a->x, b->z - a->z);
}

static float MlAngle(s32 fromMp2, s32 toMp2)
{
    Vec a, b;

    MlSpacePos(fromMp2, &a);
    MlSpacePos(toMp2, &b);
    return MlAngleV(&a, &b);
}

static void MlCamSpace(s32 mp2)
{
    BoardCameraTargetSpaceSet(MP4(mp2));
    BoardCameraMotionWait();
}

static void MlCamBack(s32 player)
{
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

static BOOL MlIsBowser(s32 player)
{
    return player < 0 || player >= 4;
}

static void MlWipe(s32 mode, s32 mp2Frames)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, mp2Frames * 2);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static void MlLerp(Vec *a, Vec *b, float t, Vec *out)
{
    out->x = a->x + (b->x - a->x) * t;
    out->y = a->y + (b->y - a->y) * t;
    out->z = a->z + (b->z - a->z) * t;
}

/* a walk on foot from where the player stands to a point (func_80056FD4, speed 2) */
static void MlWalkTo(s32 player, Vec *to)
{
    Vec from;
    float d;
    s32 frames;

    BoardPlayerPosGet(player, &from);
    d = VECDistanceXZ(&from, to);
    frames = (s32)(d / (2.0f * ML_U)) * 2;
    if (frames < 2) {
        BoardPlayerPosSetV(player, to);
        return;
    }
    BoardPlayerRotYSet(player, MlAngleV(&from, to));
    BoardPlayerMotionShiftSet(player, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardPlayerPosLerpStart(player, &from, to, frames);
    HuPrcSleep(frames);
    BoardPlayerIdleSet(player);
}

/* the fork at 112 (801074B0): chain 3 (12) or chain 5 (13) */
static void MlFork(s32 player)
{
    s32 ways[2];
    s32 next;

    ways[0] = MP4(12);
    ways[1] = MP4(13);
    if (GWPlayer[player].com) {
        next = ways[Mp2ComTreeRun(player, mlComJct112, MlWork) != 0];
        Mp3NavLinksSet(MP4(112), 1, &next);
    } else {
        Mp3NavLinksSet(MP4(112), 2, ways);
    }
}

/* ---- the gates (80106EC0 / 801071B8 at 107 / 110; models 0x82 at 101 / 82 facing 35 -> 107 / 38 -> 110, shut again
   at 101 / 82 by 801066AC) ---- */
static const s16 mlGateSpace[2] = { 107, 110 };
static const s16 mlGateMdlSpace[2] = { 101, 82 }; /* D_80110B0C */
static const s16 mlGateOpen[2] = { 101, 82 };     /* chain 4 / 6 */
static const s16 mlGateShut[2] = { 32, 60 };      /* chain 0xA / 0xC */
static const s16 mlGateFace[2][2] = { { 35, 107 }, { 38, 110 } }; /* D_80110A60 */
static s16 mlGateMdl[2] = { -1, -1 };
static u8 mlGateIsOpen[2];

static void MlGateSwing(s32 k, BOOL open)
{
    float t, end;

    if (mlGateMdl[k] == -1 || mlGateIsOpen[k] == open) {
        mlGateIsOpen[k] = open;
        return;
    }
    mlGateIsOpen[k] = open;
    if (open) {
        Item2SePlay(0x3F0, -1); /* D_80110B1C[Mystery]; the second sound 40 frames on (func_801065AC) */
    }
    end = BoardModelMotionMaxTimeGet(mlGateMdl[k]);
    if (end <= 0.0f) {
        return;
    }
    for (t = 0.0f; t <= end; t += 2.0f) {
        BoardModelMotionTimeSet(mlGateMdl[k], open ? t : end - t);
        if (open && t == 80.0f) {
            Item2SePlay(0x3F1, -1);
        }
        HuPrcVSleep();
    }
}

static void MlGatesCreate(void)
{
    Vec pos;
    s32 k;

    for (k = 0; k < 2; k++) {
        mlGateMdl[k] = BoardModelCreate(MP2_FILE_NUM(ML_FILE_GATE), NULL, 0);
        mlGateIsOpen[k] = FALSE;
        if (mlGateMdl[k] == -1) {
            continue;
        }
        MlSpacePos(mlGateMdlSpace[k], &pos);
        BoardModelPosSetV(mlGateMdl[k], &pos);
        BoardModelRotYSet(mlGateMdl[k], MlAngle(mlGateFace[k][0], mlGateFace[k][1]));
        BoardModelScaleSet(mlGateMdl[k], ML_MDL, ML_MDL, ML_MDL);
        BoardModelMotionStart(mlGateMdl[k], 0, 0);
        BoardModelMotionSpeedSet(mlGateMdl[k], 0.0f);
        BoardModelMotionTimeSet(mlGateMdl[k], 0.0f);
    }
}

static void MlGatesKill(void)
{
    s32 k;

    for (k = 0; k < 2; k++) {
        if (mlGateMdl[k] != -1) {
            BoardModelKill(mlGateMdl[k]);
            mlGateMdl[k] = -1;
        }
    }
}

static s32 MlKeySlot(s32 player)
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

static void MlGateExec(s32 player, s32 k)
{
    s32 slot = MlKeySlot(player);
    s32 next = MP4(mlGateShut[k]);
    s32 choice, ways[2];

    if (slot >= 0) {
        Mp3PlayerStop(player);
        MlCamSpace(mlGateMdlSpace[k]);
        while (1) {
            choice = Mp2Choose(ML_FACE_KEY, 0x13, Mp2ComTreeRun(player, k == 0 ? mlComKey0 : mlComKey1, MlWork), -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            BoardPlayerItemRemove(player, slot);
            Mp2Say(ML_FACE_KEY, 0x14, -1, -1);
            MlGateSwing(k, TRUE);
            ML_SLEEP(20);
            ways[0] = MP4(mlGateOpen[k]);
            ways[1] = MP4(mlGateShut[k]);
            if (GWPlayer[player].com) {
                next = ways[Mp2ComTreeRun(player, k == 0 ? mlComGate0Way : mlComGate1Way, MlWork) != 0];
            } else {
                Mp3NavLinksSet(MP4(mlGateSpace[k]), 2, ways);
                next = BoardPlayerJunctionPick(player);
                if (next != ways[0] && next != ways[1]) {
                    next = ways[0];
                }
            }
            if (next != ways[0]) {
                MlGateSwing(k, FALSE);
            }
        } else {
            Mp2Say(ML_FACE_KEY, 0x15, -1, -1);
        }
        MlCamBack(player);
    }
    Mp3NavLinksSet(MP4(mlGateSpace[k]), 1, &next);
}

/* ---- the Slow Curse (8010F098 at 105 / 111; cloud model 0x8A circling the cursed player, 801068A8) ---- */
static s16 mlCurseMdl[4] = { -1, -1, -1, -1 };
static float mlCurseAngle[4], mlCurseRadius[4];
static u8 mlCurseAlpha[4];
static s8 mlSlowPlayer = -1; /* MP2 flag 3: this turn's dice go 1 to 3 */
static HUPROCESS *mlCurseProc;

static void MlCurseShow(s32 p)
{
    if (mlCurseMdl[p] == -1) {
        mlCurseMdl[p] = BoardModelCreate(MP2_FILE_NUM(ML_FILE_CURSE), NULL, 0);
        if (mlCurseMdl[p] == -1) {
            return;
        }
        BoardModelScaleSet(mlCurseMdl[p], ML_MDL, ML_MDL, ML_MDL);
        BoardModelMotionStart(mlCurseMdl[p], 0, HU3D_MOTATTR_LOOP);
    }
    mlCurseAngle[p] = 0.0f;
    mlCurseRadius[p] = 0.0f;
    mlCurseAlpha[p] = 0xA0;
    BoardModelAlphaSet(mlCurseMdl[p], mlCurseAlpha[p]);
    BoardModelVisibilitySet(mlCurseMdl[p], 1);
}

static void MlCurseKill(s32 p)
{
    if (mlCurseMdl[p] != -1) {
        BoardModelKill(mlCurseMdl[p]);
        mlCurseMdl[p] = -1;
    }
}

static void MlCurseFade(s32 p, BOOL in)
{
    s32 a;

    if (mlCurseMdl[p] == -1) {
        return;
    }
    for (a = in ? 0 : 0xA0; in ? a <= 0xA0 : a >= 0; a += in ? 0xC : -0xC) {
        mlCurseAlpha[p] = a;
        BoardModelAlphaSet(mlCurseMdl[p], a);
        HuPrcSleep(2);
    }
    mlCurseAlpha[p] = in ? 0xA0 : 0;
    BoardModelAlphaSet(mlCurseMdl[p], mlCurseAlpha[p]);
}

/* every frame: each cloud circles its player 20 over the head, out to radius 5, 5 degrees a frame (MP2 frame) */
static void MlCurseProcFunc(void)
{
    s32 p;
    Vec pos;

    while (1) {
        for (p = 0; p < 4; p++) {
            if (mlCurseMdl[p] == -1) {
                continue;
            }
            BoardPlayerPosGet(p, &pos);
            pos.y += 20.0f * ML_U;
            pos.x += sind(mlCurseAngle[p]) * mlCurseRadius[p] * ML_U;
            pos.z += cosd(mlCurseAngle[p]) * mlCurseRadius[p] * ML_U;
            BoardModelPosSetV(mlCurseMdl[p], &pos);
            mlCurseAngle[p] += 2.5f;
            if (mlCurseAngle[p] >= 360.0f) {
                mlCurseAngle[p] -= 360.0f;
            }
            if (mlCurseRadius[p] <= 5.0f) {
                mlCurseRadius[p] += 0.125f;
            }
        }
        HuPrcVSleep();
    }
}

/* the CPU's victim (8010ED54): the players by rank, the first whose tree (D_801116BC[p]) says 0; else itself */
static const Mp2ComNode *const mlComCurseP[4] = { mlComCurseP0, mlComCurseP1, mlComCurseP2, mlComCurseP3 };

static s32 MlCurseComTarget(s32 player)
{
    s32 order[4], i, j, t;

    for (i = 0; i < 4; i++) {
        order[i] = i;
    }
    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 4; j++) {
            if (Mp2RankGet(order[j]) < Mp2RankGet(order[i])) {
                t = order[i];
                order[i] = order[j];
                order[j] = t;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (order[i] != player && !ML_CURSE(order[i]) && Mp2ComTreeRun(player, mlComCurseP[order[i]], MlWork) == 0) {
            return order[i];
        }
    }
    for (i = 0; i < 4; i++) {
        if (order[i] != player && !ML_CURSE(order[i])) {
            return order[i];
        }
    }
    return player;
}

static s32 MlCursePick(s32 player)
{
    s32 i, pick;

    while (1) {
        BoardWinCreateChoice(2, Mp2MesGet(0xF6), ML_FACE_CURSE, GWPlayer[player].com ? MlCurseComTarget(player) : 0);
        for (i = 0; i < 4; i++) {
            BoardWinInsertMesSet(BoardPlayerGetCharMess(i), i);
            if (ML_CURSE(i)) {
                BoardWinChoiceDisable(i);
            }
        }
        if (GWPlayer[player].com) {
            BoardComKeySetUp();
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        pick = BoardWinChoiceGet();
        if (pick == 4) {
            BoardViewMapExec(player);
            continue;
        }
        if (pick < 0 || pick > 3 || ML_CURSE(pick)) {
            return -1;
        }
        return pick;
    }
}

static void MlCurseExec(s32 player)
{
    s32 choice, target, i;
    BOOL all = TRUE;

    if (MlIsBowser(player)) {
        return;
    }
    Mp3PlayerStop(player);
    for (i = 0; i < 4; i++) {
        if (!ML_CURSE(i)) {
            all = FALSE;
        }
    }
    if (all) {
        Mp2Say(ML_FACE_CURSE, 0xF9, -1, -1);
        return;
    }
    if (BoardPlayerCoinsGet(player) < 5) {
        Mp2Say(ML_FACE_CURSE, 0xF5, -1, -1);
        return;
    }
    while (1) {
        choice = Mp2Choose(ML_FACE_CURSE, 0xF4, Mp2ComTreeRun(player, mlComCurse, MlWork), -1);
        if (choice == 2) {
            BoardViewMapExec(player);
            continue;
        }
        if (choice != 0) {
            return;
        }
        target = MlCursePick(player);
        if (target >= 0) {
            break;
        }
    }
    BoardPlayerCoinsAdd(player, -5);
    ML_SLEEP(30);
    ML_CURSE(target) = 1;
    if (target != player) {
        MlWipe(WIPE_MODE_OUT, 0xC);
        BoardCameraTargetPlayerSet(target);
        BoardCameraMotionWait();
        MlWipe(WIPE_MODE_IN, 0xC);
    }
    MlCurseShow(target);
    Item2SePlay(0xD, -1);
    MlCurseFade(target, TRUE);
    BoardPlayerMotionShiftSet(target, 73, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP2 motion 4: sad */
    CharFXPlay(GWPlayer[target].character, 0x123); /* MP2 voice 0xFC */
    ML_SLEEP(20);
    Mp2SayIns(-1, 0xF7, BoardPlayerGetCharMess(target), 0);
    BoardPlayerIdleSet(target);
    if (target != player) {
        MlWipe(WIPE_MODE_OUT, 0xC);
        BoardCameraTargetPlayerSet(player);
        BoardCameraMotionWait();
        MlWipe(WIPE_MODE_IN, 0xC);
    }
}

/* the cursed player's turn starts (8010E64C, event -5 act 7): the curse is used up, the dice go 1 to 3 */
static void MlTurn(s32 player)
{
    Mp2StarTypesApply();
    mlSlowPlayer = -1;
    if (MlIsBowser(player) || !ML_CURSE(player)) {
        return;
    }
    ML_CURSE(player) = 0;
    mlSlowPlayer = player;
    Mp2Say(-1, 0xF8, -1, -1);
    MlCurseFade(player, FALSE);
    MlCurseKill(player);
}

static s32 MlRollMax(s32 player)
{
    return player == mlSlowPlayer ? 3 : 0;
}

/* ---- the relics (8010F910 at 103 / 109): 10 coins, the aliens' ship takes you to the other relic ---- */
static const s16 mlRelicSpot[2] = { 89, 88 };  /* D_80111710: where you stand */
static const s16 mlRelicDest[2] = { 109, 103 }; /* D_80111714: the space you come out at */

static void MlBeam(s16 beam, BOOL up)
{
    s32 i;

    if (beam == -1) {
        return;
    }
    for (i = up ? 2 : 30; up ? i < 30 : i > 0; i += up ? 1 : -1) {
        float s = i / 30.0f;

        BoardModelScaleSet(beam, s * ML_MDL, 1.5f * ML_MDL, s * ML_MDL);
        HuPrcSleep(2);
    }
}

static void MlPlayerBeam(s32 player, BOOL up)
{
    s32 i;
    Vec pos;

    BoardPlayerPosGet(player, &pos);
    if (!up) {
        BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    }
    for (i = 0; i < 15; i++) {
        float t = (up ? i : 14 - i) / 15.0f;

        BoardPlayerScaleSet(player, 1.0f - t, 1.0f + t, 1.0f - t);
        pos.y += (up ? 6.0f : -6.0f) * ML_U;
        BoardPlayerPosSetV(player, &pos);
        HuPrcSleep(2);
    }
    BoardPlayerScaleSet(player, 1.0f, 1.0f, 1.0f);
    if (up) {
        BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    }
}

static void MlShipFly(s16 ship, Vec *from, Vec *to, s32 mp2Frames)
{
    s32 i;
    Vec p;

    for (i = 1; i <= mp2Frames * 2; i++) {
        MlLerp(from, to, (float)i / (mp2Frames * 2), &p);
        BoardModelPosSetV(ship, &p);
        HuPrcVSleep();
    }
}

static void MlRelicExec(s32 player, s32 k)
{
    s32 choice, dest;
    BOOL broken = FALSE;
    s16 ship, beam = -1;
    Vec spot, pos, sp, out, dpos;

    if (MlIsBowser(player)) {
        return;
    }
    Mp3PlayerStop(player);
    if (BoardPlayerCoinsGet(player) < 10) {
        Mp2Say(-1, 0x6CF, -1, -1);
        return;
    }
    while (1) {
        choice = Mp2Choose(-1, 0x6CE, Mp2ComTreeRun(player, k == 0 ? mlComRelic0 : mlComRelic1, MlWork), -1);
        if (choice != 2) {
            break;
        }
        BoardViewMapExec(player);
    }
    if (choice != 0) {
        return;
    }
    MlSpacePos(mlRelicSpot[k], &spot);
    MlWalkTo(player, &spot);
    BoardPlayerCoinsAdd(player, -10);
    ML_SLEEP(30);
    /* the ship comes in from (+100, -100), facing 88 -> 89 (D_8011170C), 60 frames */
    ship = BoardModelCreate(MP2_FILE_NUM(ML_FILE_SHIP), NULL, 0);
    BoardPlayerPosGet(player, &pos);
    sp = pos;
    sp.x += 100.0f * ML_U;
    sp.z -= 100.0f * ML_U;
    if (ship != -1) {
        BoardModelScaleSet(ship, ML_MDL, ML_MDL, ML_MDL);
        BoardModelRotYSet(ship, MlAngle(88, 89));
        BoardModelPosSetV(ship, &sp);
        BoardModelMotionStart(ship, 0, HU3D_MOTATTR_LOOP);
        BoardCameraTargetModelSet(ship);
        MlShipFly(ship, &sp, &pos, 60);
    }
    Item2SePlay(0x3EF, -1);
    Mp2Say(ML_FACE_ALIEN, 0x6D0, -1, -1);
    Item2SePlay(0x3F4, -1);
    beam = BoardModelCreate(MP2_FILE_NUM(ML_FILE_BEAM), NULL, 0);
    if (beam != -1) {
        BoardModelPosSetV(beam, &pos);
        BoardModelScaleSet(beam, 0.05f * ML_MDL, 1.5f * ML_MDL, 0.05f * ML_MDL);
    }
    MlBeam(beam, TRUE);
    MlPlayerBeam(player, TRUE);
    MlBeam(beam, FALSE);
    if (beam != -1) {
        BoardModelKill(beam);
        beam = -1;
    }
    /* 1 in 6: a navigational malfunction, off to space 72 */
    if (frandmod(6) == 0) {
        broken = TRUE;
        dest = 72;
        MlSpacePos(72, &dpos);
    } else {
        dest = mlRelicDest[k];
        MlSpacePos(mlRelicSpot[k ^ 1], &dpos);
    }
    if (ship != -1) {
        MlShipFly(ship, &pos, &dpos, 60);
    }
    BoardPlayerPosSetV(player, &dpos);
    GWPlayer[player].space_curr = MP4(dest);
    Mp3NavBackSet(player, 0);
    Item2SePlay(0x3F4, -1);
    beam = BoardModelCreate(MP2_FILE_NUM(ML_FILE_BEAM), NULL, 0);
    if (beam != -1) {
        BoardModelPosSetV(beam, &dpos);
        BoardModelScaleSet(beam, 0.05f * ML_MDL, 1.5f * ML_MDL, 0.05f * ML_MDL);
    }
    MlBeam(beam, TRUE);
    pos = dpos;
    pos.y += 90.0f * ML_U;
    BoardPlayerPosSetV(player, &pos);
    MlPlayerBeam(player, FALSE);
    MlBeam(beam, FALSE);
    if (beam != -1) {
        BoardModelKill(beam);
    }
    Mp2Say(ML_FACE_ALIEN, broken ? 0x6D2 : 0x6D1, -1, -1);
    /* off it flies: on past the spot (x 2 when it broke down, else half as far again), 15 frames */
    if (ship != -1) {
        float f = broken ? 2.0f : 0.5f;

        out.x = dpos.x + (dpos.x - sp.x) * f;
        out.y = dpos.y + (dpos.y - sp.y) * f;
        out.z = dpos.z + (dpos.z - sp.z) * f;
        MlShipFly(ship, &dpos, &out, 15);
        BoardModelKill(ship);
    }
    BoardCameraTargetPlayerSet(player);
    if (!broken) {
        MlSpacePos(dest, &pos);
        MlWalkTo(player, &pos);
    }
}

/* ---- the warp Happening Spaces (8010E738(k)): a beam up, then down at D_801110BC[k] (k 4: any of the four) ---- */
static const s16 mlWarpDest[4] = { 15, 39, 56, 0 };

static void MlWarpExec(s32 player, s32 k)
{
    Vec pos;

    if (MlIsBowser(player)) {
        return;
    }
    if (k >= 4) {
        k = frandmod(4);
    }
    Item2SePlay(0x3EE, -1);
    ML_SLEEP(10);
    MlPlayerBeam(player, TRUE);
    MlWipe(WIPE_MODE_OUT, 0x10);
    MlSpacePos(mlWarpDest[k], &pos);
    GWPlayer[player].space_curr = MP4(mlWarpDest[k]);
    Mp3NavBackSet(player, 0);
    pos.y += 90.0f * ML_U;
    BoardPlayerPosSetV(player, &pos);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    MlWipe(WIPE_MODE_IN, 0x10);
    Item2SePlay(0x3EE, -1);
    MlPlayerBeam(player, FALSE);
    ML_SLEEP(5);
}

static s32 MlHappening(void)
{
    static const s16 group[] = { 42, 0, 64, 0, 1, 0, 6, 0, 22, 1, 27, 1, 29, 1, 34, 1, 41, 2, 47, 2, 50, 2, 55, 2,
                                 63, 3, 65, 3, 71, 3, 73, 4, 76, 4, 78, 4, -1 };
    s32 player = GWSystem.player_curr;
    s32 space = GWPlayer[player].space_curr;
    s32 i;

    for (i = 0; group[i] != -1; i += 2) {
        if (space == MP4(group[i])) {
            MlWarpExec(player, group[i + 1]);
            break;
        }
    }
    return 0;
}

/* event tables 80110F90 / 80111728 / 801116CC / 80111718, activation 1 = passing */
static s32 MlWalk(s32 player, s32 space, s32 back)
{
    BOOL passing = GWPlayer[player].roll > 1;

    if (Mp2StarExec(player, space)) {
        return 1;
    }
    if (Mp2BabyBowserExec(player, space)) {
        return 0;
    }
    switch (space) {
        case MP4(53):
        case MP4(44):
            if (passing) {
                Mp2BankExec(player, FALSE);
            }
            break;

        case MP4(106):
            Mp2ShopExec(player);
            break;

        case MP4(108):
            Mp2BooExec(player);
            break;

        case MP4(112):
            MlFork(player);
            break;

        case MP4(107):
            MlGateExec(player, 0);
            break;

        case MP4(110):
            MlGateExec(player, 1);
            break;

        case MP4(101):
            MlGateSwing(0, FALSE);
            break;

        case MP4(82):
            MlGateSwing(1, FALSE);
            break;

        case MP4(105):
        case MP4(111):
            MlCurseExec(player);
            break;

        case MP4(103):
            MlRelicExec(player, 0);
            break;

        case MP4(109):
            MlRelicExec(player, 1);
            break;
    }
    return 0;
}

static BOOL MlLand(s32 player, s32 space)
{
    return Mp2LandExec(player, space);
}

/* Bowser's turn: gates shut, his own tree at the fork (D_80110C8C) */
static s32 MlBowserWay(s32 space)
{
    switch (space) {
        case MP4(107):
            return MP4(32);
        case MP4(110):
            return MP4(60);
        case MP4(112):
            return Mp2ComTreeRun(0, mlComBowser, MlWork) ? MP4(13) : MP4(12);
    }
    return 0;
}

static const Mp3BoardDef mlDef = { NULL, MlWalk, MlLand, Mp2StarNext, NULL, NULL };

void Mp2MlCreate(void)
{
    s32 p;

    BoardSpaceInit(DATA_MAKE_NUM(DATADIR_W01, 0));
    Mp2StarInit(&mlStar);
    Mp3BoardCreate(&mlDef);
    Mp3TurnHookSet(MlTurn);
    Mp3RollMaxHookSet(MlRollMax);
    Mp3RoundEndHookSet(Mp2BowserTurn);
    Mp2BowserWaySet(MlBowserWay);
    Mp2BabyBowserCreate();
    Mp2ToadCreate();
    Mp2BankCoinsCreate(90, 91); /* D_80110A90 */
    MlGatesCreate();
    mlSlowPlayer = -1;
    for (p = 0; p < 4; p++) {
        mlCurseMdl[p] = -1;
        if (ML_CURSE(p)) {
            MlCurseShow(p); /* 80106BBC */
        }
    }
    mlCurseProc = HuPrcChildCreate(MlCurseProcFunc, 0x2005, 0x2000, 0, boardMainProc);
    BoardSpaceLandEventFuncSet(MlHappening);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(MP2_BOARD_BANK(4)); /* Mystery Land: shared MP2 board sounds + its own */
}

void Mp2MlDestroy(void)
{
    s32 p;

    if (mlCurseProc != NULL) {
        HuPrcKill(mlCurseProc);
        mlCurseProc = NULL;
    }
    for (p = 0; p < 4; p++) {
        MlCurseKill(p);
    }
    MlGatesKill();
    Mp2BankCoinsKill();
    Mp2BabyBowserKill();
    Mp2ToadKill();
    Mp3TurnHookSet(NULL);
    Mp3RollMaxHookSet(NULL);
    Mp3RoundEndHookSet(NULL);
    Mp2BowserWaySet(NULL);
    Mp3BoardKill();
    BoardSpaceDestroy();
}
