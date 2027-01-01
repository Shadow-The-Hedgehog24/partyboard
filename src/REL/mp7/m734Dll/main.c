/*
 * Buzzstormer (Mario Party 7, m734) ported to Mario Party 4.
 *
 * 2 vs 2: each team rides a flying car along a field of giant dandelions.
 * Both riders steer with the stick; pulling in different directions slows
 * the car down. First team past the finish line wins.
 *
 * Rewritten by hand from MP7's m734dll.rel (USA). Logic, numbers and tables
 * are MP7's; names are ours. Built on the shared MP7 minigame base
 * (mp7-minigames/SHARED.md): MP5-style actman, seqman, mgtimer.
 */

#include "mp7/mp7compat.h"
#include "game/object.h"
#include "game/hsfformat.h"
#include "game/hsfex.h"
#include "game/data.h"
#include "game/memory.h"
#include "game/process.h"
#include "game/audio.h"
#include "game/pad.h"
#include "game/chrman.h"
#include "game/sprite.h"
#include "game/wipe.h"
#include "game/frand.h"
#include "game/flag.h"
#include "game/objsub.h"
#include "game/gamework_data.h"
#include "math.h"
#include "string.h"

/* ------------------------------------------------------------------ */
/* data numbers                                                        */

#define M734_DATA(n) DATA_MAKE_NUM(DATADIR_M734, (n))

/* the 15 stage models; every visible piece is a link of one of these */
static const s32 m734StageMdlTbl[15] = {
    M734_DATA(9), M734_DATA(10), M734_DATA(11), M734_DATA(12), M734_DATA(14),
    M734_DATA(0), M734_DATA(1), M734_DATA(2), M734_DATA(3), M734_DATA(5),
    M734_DATA(6), M734_DATA(8), M734_DATA(7), M734_DATA(4), M734_DATA(15)
};
#define M734_DATA_CAR M734_DATA(13)
#define M734_MOT_BURST M734_DATA(19) /* dandelion head blown apart */
#define M734_MOT_WINCAM M734_DATA(16) /* winner camera motion */
static const s32 m734WinMdlTbl[2] = { M734_DATA(17), M734_DATA(18) };
#define M734_SPR_BAR M734_DATA(20)
#define M734_SPR_MARK0 M734_DATA(21)
#define M734_SPR_MARK1 M734_DATA(22)

/* character motions (MP7 numbers, mapped by the base): ride, lean, win, lose */
static unsigned int m734CharMotTbl[5] = {
    MP7_MARIO(0x1F), MP7_MARIO(0x5A), MP7_MARIO(0x5B), MP7_MARIO(0x1F), 0
};

#define M734_STREAM_BGM 0x37
#define M734_SE_ENGINE0 0x602
#define M734_SE_ENGINE1 0x603
#define M734_SE_WIN0 0x604
#define M734_SE_CRASH0 0x605
#define M734_SE_CRASH1 0x606
#define M734_SE_WIN1 0x607

#define M734_RECORD_NO 4
#define M734_TIME_MAX 18000 /* frames, as in MP7 */
#define M734_FINISH_Z -204000.0f
#define M734_START_Z 56888.887f
#define M734_SPEED_MAX 177.77777f
#define M734_SPEED_ACC 1.4814814f

/* MP4's practice flag (MP7 checks its own 0x10010) */
#define M734_PRACTICE() _CheckFlag(FLAG_ID_MAKE(1, 12))

/* model slots in the stage object (see M734StageInit) */
#define M734_MDL_GOAL0 14
#define M734_MDL_GOAL1 0x1CF
#define M734_MDL_BURST 0x1D0 /* + team */
#define M734_MDL_NUM 0x1D2 /* MP7 asked for 0x1D1 and wrote one past the end */
#define M734_FLOWER_NUM 50 /* 20 near flowers, then 30 far ones */
#define M734_FLOWER_NEAR 20

static const s16 m734MdlRoad[2] = { 15, 21 };
static const s16 m734MdlRoadEnd[2] = { 27, 33 };
static const s16 m734MdlGoalA[2] = { 39, 45 };
static const s16 m734MdlGoalB[2] = { 51, 57 };
static const s16 m734MdlFlower[2] = { 63, 213 };
static const s16 m734MdlSide[2] = { 363, 365 };
static const s16 m734MdlDeco[2] = { 367, 415 };
static const s16 m734MdlSeed[2] = { 403, 451 };

/* ------------------------------------------------------------------ */
/* types                                                               */

typedef struct {
    s16 col; /* x in units of 250, repeated every 14 */
    s16 row; /* z in units of -8000 */
} M734_FLOWER;

typedef struct {
    f32 y;
    f32 rotY;
} M734_FLOWERVAR;

typedef struct {
    f32 x, z, rotY;
    f32 x2, z2, rotY2;
} M734_DECO;

typedef struct {
    /* 0x00 */ MGPLAYER *player;
    /* 0x04 */ s16 winF;
    /* 0x06 */ s16 playerNo;
    /* 0x08 */ s16 slot;
    /* 0x0A */ s16 team;
    /* 0x0C */ s16 charNo;
    /* 0x0E */ s16 padNo;
    /* 0x10 */ s32 motNo;
    /* 0x14 */ s32 timer;
    /* 0x18 */ f32 stick; /* lean target, -1..1 */
    /* 0x1C */ f32 lean; /* -7.5..7.5 */
    /* 0x20 */ s16 comF;
    /* 0x22 */ s16 dif;
    /* 0x24 */ f32 stkX; /* stick used to steer (pad or COM) */
} M734_PLAYERWORK;

typedef struct {
    /* 0x00 */ s16 team;
    /* 0x02 */ s16 mdlId;
    /* 0x04 */ f32 speed;
    /* 0x08 */ f32 roll;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 player[2];
    /* 0x14 */ s32 timer;
    /* 0x18 */ s32 bob;
    /* 0x1C */ s16 state; /* 0 fly, 1 glancing hit, 2 head-on hit */
    /* 0x20 */ f32 recover;
    /* 0x24 */ s32 pushDir;
    /* 0x28 */ f32 pushScale;
    /* 0x2C */ s32 stateTimer;
    /* 0x30 */ f32 camLift;
} M734_CARWORK;

typedef struct {
    /* 0x00 */ Vec pos1;
    /* 0x0C */ Vec pos2;
    /* 0x18 */ Vec target1;
    /* 0x24 */ Vec target2;
    /* 0x30 */ f32 fov;
    /* 0x34 */ s32 timer;
} M734_CAMWORK;

typedef struct {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ s16 winCamMot;
    /* 0x06 */ s16 winCam;
    /* 0x08 */ s16 timer;
} M734_STAGEWORK;

typedef struct {
    f32 x, y, unk8;
} M734_SPRPOS;

typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s16 timer;
    /* 0x14 */ f32 barScale;
    /* 0x18 */ s32 sprGrp;
    /* 0x1C */ s32 barWidth;
    /* 0x20 */ M734_SPRPOS spr[3];
} M734_MAINWORK;

/* ------------------------------------------------------------------ */
/* tables (MP7 .data)                                                  */

#define M734_FLOWER_MAX 96
static const M734_FLOWER m734Flower[M734_FLOWER_MAX] = {
    { -3, -5 }, { 3, -5 }, { -5, -4 }, { 5, -4 }, { -6, -3 }, { 0, -3 }, { 6, -3 }, { -5, -2 },
    { 5, -2 }, { -5, -1 }, { -3, -1 }, { 3, -1 }, { 5, -1 }, { -6, 0 }, { 6, 0 }, { -3, 1 },
    { 3, 1 }, { -5, 2 }, { 5, 2 }, { 0, 3 }, { -4, 4 }, { 4, 4 }, { -5, 5 }, { 0, 5 },
    { 5, 5 }, { -5, 6 }, { -3, 6 }, { 3, 6 }, { 5, 6 }, { -2, 7 }, { 0, 7 }, { 2, 7 },
    { -6, 8 }, { 6, 8 }, { -5, 9 }, { 0, 9 }, { 5, 9 }, { -6, 10 }, { -4, 10 }, { -2, 10 },
    { 0, 10 }, { 0, 11 }, { 2, 11 }, { 4, 11 }, { 6, 11 }, { -6, 12 }, { -4, 12 }, { -2, 12 },
    { 0, 12 }, { 0, 13 }, { 2, 13 }, { 4, 13 }, { 6, 13 }, { -5, 14 }, { -2, 14 }, { 2, 14 },
    { 5, 14 }, { -3, 15 }, { 0, 15 }, { 3, 15 }, { -6, 16 }, { -3, 16 }, { 3, 16 }, { 6, 16 },
    { -6, 17 }, { -4, 17 }, { -1, 17 }, { 2, 17 }, { -6, 18 }, { -3, 18 }, { 3, 18 }, { 6, 18 },
    { -6, 19 }, { -4, 19 }, { -1, 19 }, { 2, 19 }, { -5, 20 }, { -1, 20 }, { 6, 20 }, { -3, 21 },
    { 1, 21 }, { 4, 21 }, { -4, 22 }, { -2, 22 }, { 2, 22 }, { 4, 22 }, { -6, 23 }, { 0, 23 },
    { 5, 23 }, { -6, 24 }, { -3, 24 }, { 1, 24 }, { 4, 24 }, { -5, 25 }, { 0, 25 }, { 5, 25 }
};

/* repeats of the flower pattern checked around the car, nearest first */
static const s32 m734RepeatOfs[11] = { 0, 1, -1, 2, -2, 3, -3, 4, -4, 5, -5 };

/* COM: frames between decisions, and the odds of taking the 2nd/3rd/4th
   widest gap, per difficulty */
static const s16 m734ComWait[4] = { 20, 15, 10, 5 };
static const f32 m734ComPick[4][3] = {
    { 0.65f, 0.85f, 0.95f },
    { 0.75f, 0.9f, 1.0f },
    { 0.8f, 0.95f, 1.0f },
    { 0.88f, 0.96f, 1.0f }
};

/* sideways sway of the cars while they fly in (MP7 lbl_1_data_724) */
static f32 M734IntroSway(s32 timer)
{
    static const f32 tbl[39] = {
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 5.0f, 10.0f, 15.0f, 15.0f, 15.0f, 15.0f, 15.0f, 15.0f, 10.0f, 5.0f, 0.0f, 0.0f,
        -5.0f, -10.0f, -15.0f, -15.0f, -15.0f, -15.0f, -15.0f, -15.0f, -10.0f, -5.0f, 0.0f
    };
    s32 i = (timer * 45) / 320;

    if (i < 0 || i >= 39) {
        return 0.0f;
    }
    return tbl[i];
}

/* ------------------------------------------------------------------ */
/* state                                                               */

static void M734SeqInit(s16 mode, s16 frameNo);
static void M734SeqNone(s16 mode, s16 frameNo);
static void M734SeqStart(s16 mode, s16 frameNo);
static void M734SeqEnd(s16 mode, s16 frameNo);

static MGSEQ_PARAM m734SeqParam = {
    0, 1,
    M734SeqInit, M734SeqNone, M734SeqStart, M734SeqNone, M734SeqEnd,
    M734SeqNone, M734SeqNone, M734SeqNone, M734SeqNone
};

static s32 m734StreamNo = -1;
static s32 m734Record = M734_TIME_MAX;
static s32 m734HitTimer[2];
static M734_FLOWERVAR m734FlowerVar[M734_FLOWER_MAX];
static Vec m734CamOfs = { 0.0f, 100.0f, 1500.0f };
static Vec m734CamUp = { 0.0f, 1.0f, 0.0f };
static f32 m734CamY[2] = { 100.0f, 100.0f };
static f32 m734MoveRate = 1.0f;
/* partner of each slot; overwritten with player numbers at setup */
static s16 m734Partner[4] = { 1, 0, 3, 2 };

static s32 m734StreamWait;
static OMOBJMAN *m734ObjMan;
static MGTIMER *m734Timer;
static MGTIMER *m734EndTimer;
static s32 m734RecordF;
static s32 m734StartF;
static s16 m734Winner;
static s32 m734SlotTeam1;
static s32 m734SlotTeam0;
static M734_PLAYERWORK *m734Player[4];
static M734_CARWORK *m734Car[2];
static M734_CAMWORK *m734Cam;
static M734_DECO m734Deco[31];
static s32 m734HitFlower[2];
static M734_STAGEWORK *m734Stage;
static s32 m734SeNo[4]; /* engine 0, engine 1, win 0, win 1 */

/* ------------------------------------------------------------------ */
/* helpers                                                             */

static void *M734ObjCreate(s32 prio, u32 size, OMOBJFUNC func)
{
    OMOBJ *obj = omAddObjEx(m734ObjMan, prio, 0, 0, 0, func);
    if (size != 0) {
        obj->data = HuMemDirectMallocNum(HEAP_HEAP, size, HU_MEMNUM_OVL);
        memset(obj->data, 0, size);
    } else {
        obj->data = NULL;
    }
    return obj->data;
}

static void M734ObjFuncSet(OMOBJ *obj, OMOBJFUNC func)
{
    obj->objFunc = func;
}

static s16 M734PlayerMdl(M734_PLAYERWORK *work)
{
    return work->player->actor->mdlId;
}

static HU3DMOTID M734PlayerMot(M734_PLAYERWORK *work, s32 no)
{
    return work->player->omObj->mtnId[no];
}

static BOOL M734SeqAfterWin(void)
{
    return MgSeqModeGet() > 7 || (MgSeqModeGet() == 7 && MgSeqFrameNoGet() >= 60);
}

/* nearest multiple of 14 to the car's column */
static s32 M734ColBase(s32 col)
{
    if (col >= 0) {
        return ((col + 7) / 14) * 14;
    }
    return ((col - 7) / 14) * 14;
}

static void M734EngineStart(s16 team)
{
    if (team == 0) {
        m734SeNo[0] = HuAudFXPlayVolPan(M734_SE_ENGINE0, 127, 64);
    } else {
        m734SeNo[1] = HuAudFXPlayVolPan(M734_SE_ENGINE1, 127, 64);
    }
}

/* ------------------------------------------------------------------ */
/* setup                                                               */

static void M734MainProc(void);
static void M734MainInit(OMOBJ *obj);

/* MP4 stand-in sounds go here (unmapped MP7 ids are silent). Mp7SndMapSet also
   starts the base's per-game setup, so it is called even while the maps are empty. */
static const MP7SNDMAP m734FxMap[] = { { -1, -1 } };
static const MP7SNDMAP m734BgmMap[] = { { -1, -1 } };

void ObjectSetup(void)
{
    Vec shadowPos = { 200.0f, 8000.0f, -500.0f };
    Vec shadowUp = { 0.0f, 1.0f, 0.0f };
    Vec shadowTarget = { 0.0f, 0.0f, 0.0f };

    Mp7SndMapSet(m734FxMap, m734BgmMap);
    m734ObjMan = MgActorObjectSetup();
    Hu3DGLightInfinitytSet(Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, -1.0f, -1.0f, -1.0f, 255, 255, 255));
    Hu3DShadowMultiCreate(24.0f, 10.0f, 10000.0f, 3);
    Hu3DShadowMultiColSet(0, 0, 0, 3);
    Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 3);
    Hu3DShadowMultiTPLvlSet(0.5f, 3);
    HuPrcChildCreate(M734MainProc, 100, 0x3000, 0, m734ObjMan);
}

static void M734MainProc(void)
{
    MgSeqCreate(&m734SeqParam);
    while (1) {
        MgActorExec();
        HuPrcVSleep();
    }
}

static void M734SeqInit(s16 mode, s16 frameNo)
{
    OMOBJ *obj = omAddObjEx(m734ObjMan, 100, 0, 0, 0, M734MainInit);
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(M734_MAINWORK), HU_MEMNUM_OVL);
    memset(obj->data, 0, sizeof(M734_MAINWORK));
    MgSeqModeNext();
}

static void M734SeqNone(s16 mode, s16 frameNo)
{
}

static void M734SeqStart(s16 mode, s16 frameNo)
{
    if (m734StreamNo == -1) {
        if (m734StreamWait == 5) {
            m734StreamNo = HuAudSStreamPlay(M734_STREAM_BGM);
        }
        m734StreamWait++;
    }
}

static void M734SeqEnd(s16 mode, s16 frameNo)
{
    if (m734StreamNo != -1) {
        HuAudSStreamFadeOut(m734StreamNo, 1000);
        m734StreamNo = -1;
    }
}

/* ------------------------------------------------------------------ */
/* main object: progress bar, timer, finish, result                    */

static void M734CameraInit(OMOBJ *obj);
static void M734StageInit(OMOBJ *obj);
static void M734PlayerInit(OMOBJ *obj);
static void M734CarInit(OMOBJ *obj);
static void M734MainWait(OMOBJ *obj);
static void M734MainPlay(OMOBJ *obj);
static void M734MainEnd(OMOBJ *obj);

static void M734MainInit(OMOBJ *obj)
{
    M734_MAINWORK *work = obj->data;
    ANIMDATA *anim;
    s16 grp;
    s16 i;

    m734Cam = M734ObjCreate(40, sizeof(M734_CAMWORK), M734CameraInit);
    m734Stage = M734ObjCreate(10, sizeof(M734_STAGEWORK), M734StageInit);
    m734SlotTeam0 = 0;
    m734SlotTeam1 = 2;
    for (i = 0; i < 4; i++) {
        m734Player[i] = M734ObjCreate(30, sizeof(M734_PLAYERWORK), M734PlayerInit);
        m734Player[i]->playerNo = i;
    }
    for (i = 0; i < 2; i++) {
        m734Car[i] = M734ObjCreate(20, sizeof(M734_CARWORK), M734CarInit);
        m734Car[i]->team = i;
    }
    work->barScale = 0.0f;
    grp = HuSprGrpCreate(3);
    work->sprGrp = grp;
    HuSprGrpPosSet(grp, 288.0f, 0.0f);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(M734_SPR_BAR, HU_MEMNUM_OVL, HEAP_MODEL));
    work->barWidth = anim->pat->sizeX;
    HuSprGrpMemberSet(grp, 0, HuSprCreate(anim, 201, 0));
    work->spr[0].x = 0.0f;
    work->spr[0].y = 240.0f;
    HuSprGrpMemberSet(grp, 1, HuSprCreate(HuSprAnimRead(HuDataSelHeapReadNum(M734_SPR_MARK0, HU_MEMNUM_OVL, HEAP_MODEL)), 200, 0));
    work->spr[1].x = -8.0f;
    work->spr[1].y = 360.0f;
    HuSprGrpMemberSet(grp, 2, HuSprCreate(HuSprAnimRead(HuDataSelHeapReadNum(M734_SPR_MARK1, HU_MEMNUM_OVL, HEAP_MODEL)), 200, 0));
    work->spr[2].x = 8.0f;
    work->spr[2].y = 360.0f;
    for (i = 0; i < 3; i++) {
        HuSprAttrSet(grp, i, HUSPR_ATTR_DISPOFF);
    }
    m734Record = GWMgRecordGet(M734_RECORD_NO);
    Hu3DReflectNoSet(4);
    m734Winner = -1;
    M734ObjFuncSet(obj, M734MainWait);
}

static void M734MainWait(OMOBJ *obj)
{
    M734_MAINWORK *work = obj->data;

    if (MgSeqModeGet() == 2) {
        m734Timer = MgTimerCreate(1);
        MgTimerParamSet(m734Timer, 0, M734_TIME_MAX, m734Record);
        MgTimerPosSet(m734Timer, 292.0f, 74.0f);
        MgTimerRecordDispOn(m734Timer);
        m734SeNo[0] = HuAudFXPlayVolPan(M734_SE_ENGINE0, 127, 64);
        m734SeNo[1] = HuAudFXPlayVolPan(M734_SE_ENGINE1, 127, 64);
        work->timer = 0;
        M734ObjFuncSet(obj, M734MainPlay);
    }
}

static void M734MainPlay(OMOBJ *obj)
{
    M734_MAINWORK *work = obj->data;
    Vec posA;
    Vec posB;
    s32 winMdl[4] = { -1, -1, -1, -1 };
    s32 winNum;
    s32 i;
    s16 grp;

    work->timer++;
    if (work->timer > 180 && work->timer <= 200) {
        work->barScale = (f32)(work->timer - 180) / 20.0f;
    } else if (work->timer > 200) {
        work->barScale = 1.0f;
    }
    grp = work->sprGrp;
    Mp7ModelPosGet(m734Car[0]->mdlId, &posA);
    work->spr[1].y = 360.0f + (-240.0f * (posA.z / M734_FINISH_Z));
    Mp7ModelPosGet(m734Car[1]->mdlId, &posB);
    work->spr[2].y = 360.0f + (-240.0f * (posB.z / M734_FINISH_Z));
    for (i = 0; i < 3; i++) {
        if (work->barScale == 0.0f) {
            HuSprAttrSet(grp, i, HUSPR_ATTR_DISPOFF);
        } else {
            HuSprAttrReset(grp, i, HUSPR_ATTR_DISPOFF);
            HuSprPosSet(grp, i, work->spr[i].x, work->spr[i].y);
            HuSprScaleSet(grp, i, work->barScale, 1.0f);
        }
    }
    if (MgSeqModeGet() == 5) {
        if (m734StartF == 0) {
            MgSeqModeChangeOff();
            m734StartF = 1;
            MgTimerModeOnSet(m734Timer, 0);
        } else {
            if (MgTimerValueGet(m734Timer) == M734_TIME_MAX - 1800) {
                m734EndTimer = MgTimerCreate(0);
                MgTimerParamSet(m734EndTimer, 1800, 0, 0);
                MgTimerPosSet(m734EndTimer, 288.0f, 418.0f);
                MgTimerRecordDispOn(m734EndTimer);
                MgTimerModeOnSet(m734EndTimer, 1);
            }
            if (MgTimerValueGet(m734Timer) == M734_TIME_MAX) {
                MgSeqModeNext();
            }
            if (posA.z <= M734_FINISH_Z || posB.z <= M734_FINISH_Z) {
                if (posA.z < posB.z) {
                    m734Winner = 0;
                } else if (posA.z > posB.z) {
                    m734Winner = 1;
                } else if (frandf() >= 0.5f) {
                    m734Winner = 0;
                } else {
                    m734Winner = 1;
                }
                if (MgTimerValueGet(m734Timer) < m734Record
                    && (GWPlayerCfg[m734Car[m734Winner]->player[0]].iscom == 0 || GWPlayerCfg[m734Car[m734Winner]->player[1]].iscom == 0)
                    && M734_PRACTICE() == 0) {
                    m734RecordF = 1;
                    m734Record = MgTimerValueGet(m734Timer);
                    MgSeqRecordSet(m734Record);
                }
                MgTimerModeOffSet(m734Timer);
                MgSeqModeNext();
            }
        }
    }
    if (MgSeqModeGet() == 6 && MgSeqFrameNoGet() == 0) {
        winNum = 0;
        if (m734EndTimer != NULL && m734EndTimer->stopF == 0) {
            m734EndTimer->stopF = 1;
            m734EndTimer->mode = 1;
        }
        HuAudFXStop(m734SeNo[0]);
        HuAudFXStop(m734SeNo[1]);
        for (i = 0; i < 4; i++) {
            if (m734Winner == m734Player[i]->team) {
                m734Player[i]->winF = 1;
                winMdl[winNum] = m734Player[i]->player->charNo;
                winNum++;
                Mp7CoinWinAdd(i, 10);
            }
        }
        MgSeqWinSet(winMdl[0], winMdl[1], winMdl[2], winMdl[3]);
        MgTimerModeOffSet(m734Timer);
    }
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M734ObjFuncSet(obj, M734MainEnd);
    }
}

static void M734MainEnd(OMOBJ *obj)
{
    M734_MAINWORK *work = obj->data;
    s16 i;

    work->timer++;
    if (work->timer > 60 && m734RecordF != 0) {
        MgTimerRecordSet(m734Timer, -1);
    }
    if (work->timer == 60 && m734Winner != -1) {
        work->barScale = 0.0f;
        for (i = 0; i < 3; i++) {
            HuSprAttrSet(work->sprGrp, i, HUSPR_ATTR_DISPOFF);
        }
        m734SeNo[2] = HuAudFXPlayVolPan(M734_SE_WIN0, 127, 64);
        m734SeNo[3] = HuAudFXPlayVolPan(M734_SE_WIN1, 127, 64);
    }
    if (MgSeqModeGet() == 7) {
        if (m734Winner == -1) {
            if (MgSeqFrameNoGet() == 60) {
                MgSeqModeNext();
            }
        } else if (m734RecordF != 0) {
            if (MgSeqFrameNoGet() == 270) {
                MgSeqModeNext();
            }
        } else if (MgSeqFrameNoGet() == 150) {
            MgSeqModeNext();
        }
    }
    if (MgSeqModeGet() == 10) {
        HuAudFXStop(m734SeNo[2]);
        HuAudFXStop(m734SeNo[3]);
    }
}

/* ------------------------------------------------------------------ */
/* camera: one view, then split screen (team 0 left, team 1 right)     */

static void M734ShadowSet(Vec *target, s32 bit)
{
    Vec pos;
    Vec up = { 0.0f, 1.0f, 0.0f };
    Vec at = *target;

    pos.x = 500.0f + at.x;
    pos.y = 3200.0f + at.y;
    pos.z = 1200.0f + at.z;
    Hu3DShadowMultiPosSet(&pos, &up, &at, bit);
}

/* which: 0 = camera 1 only, 1 = camera 2 only, 2 = both */
static void M734CameraSet(M734_CAMWORK *work, Vec *car0, Vec *car1, Vec *ofs, s16 which)
{
    if (which != 1) {
        Hu3DCameraPerspectiveSet(1, work->fov, 50.0f, 50000.0f, 1.2f);
        work->target1.x = car0->x;
        work->target1.y = m734CamY[0];
        work->target1.z = car0->z;
        work->pos1.x = work->target1.x + ofs->x;
        work->pos1.y = work->target1.y + ofs->y;
        work->pos1.z = work->target1.z + ofs->z;
        Hu3DCameraPosSetV(1, &work->pos1, &m734CamUp, &work->target1);
        M734ShadowSet(&work->target1, 1);
    }
    if (which != 0) {
        Hu3DCameraPerspectiveSet(2, work->fov, 50.0f, 50000.0f, 1.2f);
        work->target2.x = car1->x;
        work->target2.y = m734CamY[1];
        work->target2.z = car1->z;
        work->pos2.x = work->target2.x + ofs->x;
        work->pos2.y = work->target2.y + ofs->y;
        work->pos2.z = work->target2.z + ofs->z;
        Hu3DCameraPosSetV(2, &work->pos2, &m734CamUp, &work->target2);
        M734ShadowSet(&work->target2, 2);
    }
}

static void M734CameraFollow(M734_CAMWORK *work, Vec *ofs, f32 fov, s16 which)
{
    Vec car0;
    Vec car1;

    Mp7ModelPosGet(m734Car[0]->mdlId, &car0);
    Mp7ModelPosGet(m734Car[1]->mdlId, &car1);
    work->fov = fov;
    M734CameraSet(work, &car0, &car1, ofs, which);
}

static void M734CameraIntro(OMOBJ *obj);
static void M734CameraSplit(OMOBJ *obj);
static void M734CameraRace(OMOBJ *obj);
static void M734CameraResult(OMOBJ *obj);
static void M734CameraWin(OMOBJ *obj);

static void M734CameraInit(OMOBJ *obj)
{
    M734_CAMWORK *work = obj->data;

    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 45.0f, 50.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(3, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    M734CameraFollow(work, &m734CamOfs, 22.5f, 0);
    Hu3DCameraScissorSet(2, 0, 0, 0, 0);
    work->timer = 0;
    M734ObjFuncSet(obj, M734CameraIntro);
}

static void M734CameraIntro(OMOBJ *obj)
{
    M734_CAMWORK *work = obj->data;
    Vec ofs;
    f32 t;

    if (work->timer < 80) {
        t = work->timer / 80.0f;
        ofs.x = m734CamOfs.x;
        ofs.y = 300.0f + ((m734CamOfs.y - 300.0f) * t);
        ofs.z = 100.0f + ((m734CamOfs.z - 100.0f) * t);
    } else {
        ofs = m734CamOfs;
    }
    M734CameraFollow(work, &ofs, 22.5f, 0);
    if (work->timer <= 10) {
        MgSeqModeChangeOff();
    }
    work->timer++;
    if (work->timer > 120) {
        work->timer = 0;
        M734ObjFuncSet(obj, M734CameraSplit);
    }
}

static void M734CameraSplit(OMOBJ *obj)
{
    M734_CAMWORK *work = obj->data;
    f32 t = work->timer / 60.0f;
    f32 edge = 640.0f + (-320.0f * t);
    f32 width = 640.0f * t;
    f32 left = 640.0f - (3.0f * width * 0.25f);

    M734CameraFollow(work, &m734CamOfs, 22.5f + (27.5f * t), 2);
    Hu3DCameraViewportSet(1, ((640.0f + (-304.0f * t)) * 0.5f) - 320.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    if (edge > 2.0f) {
        Hu3DCameraScissorSet(1, 0, 0, (u32)edge - 1, 480);
    } else {
        Hu3DCameraScissorSet(1, 0, 0, 0, 480);
    }
    if (work->timer >= 1) {
        Hu3DCameraViewportSet(2, left - (8.0f * t), 0.0f, width, 480.0f, 0.0f, 1.0f);
        if (edge > 2.0f) {
            Hu3DCameraScissorSet(2, (u32)edge + 1, 0, 639 - (u32)edge, 480);
        } else {
            Hu3DCameraScissorSet(2, 0, 0, 0, 480);
        }
    }
    work->timer++;
    if (work->timer > 60) {
        MgSeqModeNext();
        work->timer = 0;
        M734ObjFuncSet(obj, M734CameraRace);
    }
}

static void M734CameraRace(OMOBJ *obj)
{
    M734_CAMWORK *work = obj->data;

    M734CameraFollow(work, &m734CamOfs, 50.0f, 2);
    if (MgSeqModeGet() == 6 && m734Winner != -1) {
        work->timer = 0;
        M734ObjFuncSet(obj, M734CameraResult);
    }
}

static void M734CameraResult(OMOBJ *obj)
{
    M734_CAMWORK *work = obj->data;

    M734CameraFollow(work, &m734CamOfs, 50.0f, 2);
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M734ObjFuncSet(obj, M734CameraWin);
        return;
    }
    work->timer++;
}

static void M734CameraWin(OMOBJ *obj)
{
    M734_CAMWORK *work = obj->data;

    if (work->timer == 0) {
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    } else if (work->timer == 60) {
        if (m734Winner == 0) {
            Hu3DCameraScissorSet(2, 0, 0, 0, 0);
            Hu3DCameraKill(2);
            Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
            Hu3DCameraScissorSet(1, 0, 0, 640, 480);
        } else {
            Hu3DCameraScissorSet(1, 0, 0, 0, 0);
            Hu3DCameraKill(1);
            Hu3DCameraViewportSet(2, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
            Hu3DCameraScissorSet(2, 0, 0, 640, 480);
        }
        /* MP7 uses its wipe type 5 here; MP4 has no such wipe (it would cut
           in at once), so the normal fade is used */
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 60);
    }
    if (work->timer < 60) {
        M734CameraFollow(work, &m734CamOfs, 50.0f, 2);
    }
    work->timer++;
}

/* ------------------------------------------------------------------ */
/* stage: road tiles, dandelions, side scenery, all placed around each */
/* team's car every frame (one set of links per camera)                */

static void M734StageMain(OMOBJ *obj);
static void M734StageEnd(OMOBJ *obj);

static void M734LinkGroup(s16 *mdl, s32 *no, s16 src, s32 num, u16 camBit, BOOL hide)
{
    s32 i;

    for (i = 0; i < num; i++) {
        mdl[*no] = Hu3DModelLink(mdl[src]);
        Hu3DModelCameraSet(mdl[*no], camBit);
        if (hide) {
            Hu3DModelAttrSet(mdl[*no], HU3D_ATTR_DISPOFF);
        } else {
            Hu3DModelAttrReset(mdl[*no], HU3D_ATTR_DISPOFF);
        }
        (*no)++;
    }
}

static void M734LinkFlowers(s16 *mdl, s32 *no, s16 head, s16 stem, s32 num, u16 camBit)
{
    s32 i;

    for (i = 0; i < num; i++) {
        M734LinkGroup(mdl, no, head, 1, camBit, TRUE);
        M734LinkGroup(mdl, no, stem, 1, camBit, TRUE);
        M734LinkGroup(mdl, no, 4, 1, camBit, TRUE);
    }
}

static void M734StageInit(OMOBJ *obj)
{
    M734_STAGEWORK *work = obj->data;
    OMOBJ *stage;
    s16 *mdl;
    s32 no;
    s32 i;
    u16 cam;
    s16 dummy;

    stage = omAddObjEx(m734ObjMan, 0x7FDA, M734_MDL_NUM, 0, -1, NULL);
    work->obj = stage;
    mdl = stage->mdlId;
    for (i = 0; i < 15; i++) {
        mdl[i] = Hu3DModelCreate(HuDataSelHeapReadNum(m734StageMdlTbl[i], HU_MEMNUM_OVL, HEAP_MODEL));
        Hu3DModelAttrSet(mdl[i], HU3D_ATTR_DISPOFF);
    }
    /* start / goal gate, one per camera */
    mdl[M734_MDL_GOAL1] = Hu3DModelLink(mdl[M734_MDL_GOAL0]);
    Hu3DModelAttrSet(mdl[M734_MDL_GOAL0], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(mdl[M734_MDL_GOAL1], HU3D_ATTR_DISPOFF);
    Hu3DModelCameraSet(mdl[M734_MDL_GOAL0], 1);
    Hu3DModelCameraSet(mdl[M734_MDL_GOAL1], 2);
    /* dandelion head that bursts when a car flies into it */
    for (i = 0; i < 2; i++) {
        mdl[M734_MDL_BURST + i] = Hu3DModelLink(mdl[0]);
        Hu3DModelAttrSet(mdl[M734_MDL_BURST + i], HU3D_ATTR_DISPOFF);
        Hu3DModelCameraSet(mdl[M734_MDL_BURST + i], (i == 0) ? 1 : 2);
        Hu3DMotionSet(mdl[M734_MDL_BURST + i],
                      Hu3DJointMotion(mdl[M734_MDL_BURST + i], HuDataSelHeapReadNum(M734_MOT_BURST, HU_MEMNUM_OVL, HEAP_MODEL)));
    }
    no = 15;
    M734LinkGroup(mdl, &no, 5, 6, 1, FALSE); /* road */
    M734LinkGroup(mdl, &no, 5, 6, 2, FALSE);
    M734LinkGroup(mdl, &no, 6, 6, 1, TRUE); /* road end */
    M734LinkGroup(mdl, &no, 6, 6, 2, TRUE);
    M734LinkGroup(mdl, &no, 7, 6, 1, TRUE); /* goal pieces */
    M734LinkGroup(mdl, &no, 7, 6, 2, TRUE);
    M734LinkGroup(mdl, &no, 8, 6, 1, TRUE);
    M734LinkGroup(mdl, &no, 8, 6, 2, TRUE);
    for (cam = 1; cam <= 2; cam++) {
        M734LinkFlowers(mdl, &no, 0, 2, M734_FLOWER_NEAR, cam);
        M734LinkFlowers(mdl, &no, 1, 3, M734_FLOWER_NUM - M734_FLOWER_NEAR, cam);
    }
    M734LinkGroup(mdl, &no, 13, 2, 1, FALSE); /* side scenery */
    M734LinkGroup(mdl, &no, 13, 2, 2, FALSE);
    for (cam = 1; cam <= 2; cam++) {
        M734LinkGroup(mdl, &no, 12, 12, cam, TRUE); /* decorations, near rows */
        M734LinkGroup(mdl, &no, 11, 12, cam, TRUE);
        M734LinkGroup(mdl, &no, 10, 12, cam, TRUE);
        M734LinkGroup(mdl, &no, 9, 12, cam, TRUE); /* floating seeds */
    }
    work->winCamMot = Hu3DMotionCreate(HuDataSelHeapReadNum(M734_MOT_WINCAM, HU_MEMNUM_OVL, HEAP_MODEL));
    MgActorColMapInit(&dummy, 0, 4);
    for (i = 0; i < M734_FLOWER_MAX; i++) {
        m734FlowerVar[i].y = -300.0f + (400.0f * frandf());
        m734FlowerVar[i].rotY = 360.0f * frandf();
    }
    for (i = 0; i < 31; i++) {
        m734Deco[i].x = 13.0f * (frandf() - 0.5f);
        m734Deco[i].z = 8000.0f * (1.0f + (2.0f * frandf())) * 0.25f;
        m734Deco[i].rotY = 360.0f * frandf();
        m734Deco[i].x2 = 13.0f * (frandf() - 0.5f);
        m734Deco[i].z2 = 8000.0f * (1.0f + (2.0f * frandf())) * 0.25f;
        m734Deco[i].rotY2 = 360.0f * frandf();
    }
    work->timer = 0;
    M734ObjFuncSet(obj, M734StageMain);
}

/* MP7 reads the row before the table for the first rows behind the start
   (memory that holds small numbers there); 0 is used instead */
static M734_DECO *M734DecoGet(s32 row)
{
    static M734_DECO zero;

    if (row < 0) {
        return &zero;
    }
    return &m734Deco[row];
}

static void M734ModelPlace(s16 mdl, f32 x, f32 y, f32 z, f32 rotY, BOOL tpF, f32 tp)
{
    Hu3DModelPosSet(mdl, x, y, z);
    Hu3DModelRotSet(mdl, 0.0f, rotY, 0.0f);
    Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    if (tpF) {
        Hu3DModelTPLvlSet(mdl, tp);
    }
}

/* place decorations of one row; returns the new count */
static s32 M734DecoPlace(s16 *mdl, s32 grp, s32 num, f32 base, f32 x, f32 z, f32 rotY, s32 repeat, s32 range, s32 col, f32 rowZ)
{
    s32 k;
    f32 px;

    if (num >= 12) {
        return num;
    }
    for (k = 0; k < repeat; k++) {
        px = (base + x) + (f32)(m734RepeatOfs[k] * 14);
        if (px > (f32)(col - range) && px < (f32)(col + range)) {
            M734ModelPlace(mdl[grp + num], 250.0f * px, 0.0f, rowZ + z, rotY, FALSE, 0.0f);
            num++;
        }
        if (num >= 12) {
            break;
        }
    }
    return num;
}

static void M734StageTeamUpdate(M734_STAGEWORK *work, s16 team)
{
    s16 *mdl = work->obj->mdlId;
    Vec pos;
    s32 road = m734MdlRoad[team];
    s32 roadEnd = m734MdlRoadEnd[team];
    s32 goalA = m734MdlGoalA[team];
    s32 goalB = m734MdlGoalB[team];
    s32 side = m734MdlSide[team];
    s32 deco = m734MdlDeco[team];
    s32 seed = m734MdlSeed[team];
    s32 flower = m734MdlFlower[team];
    s32 tileRow;
    f32 tileX;
    s32 nRoad, nEnd, nGoal;
    s32 k, i, r;
    f32 x;
    f32 sideX;
    f32 t;
    s32 col;
    f32 base;
    s32 curRow;
    s32 nDeco, nSeed;
    s32 decoGrp;
    s32 nNear, nFar;
    f32 fade;
    s32 c, px, m, j;
    f32 fx, fz;

    Mp7ModelPosGet(m734Car[team]->mdlId, &pos);
    Hu3DModelPosSet((team == 0) ? mdl[M734_MDL_GOAL0] : mdl[M734_MDL_GOAL1], pos.x, 0.0f, 300.0f + pos.z);

    /* road: 16000 x 40000 tiles, 3 across, around the car */
    if (pos.z < -208000.0f) {
        tileRow = (s32)((208000.0f + pos.z) / 40000.0f) - 1;
    } else {
        tileRow = (s32)((208000.0f + pos.z) / 40000.0f);
    }
    if (pos.x >= 0.0f) {
        tileX = 16000.0f * (f32)(s32)((8000.0f + pos.x) / 16000.0f);
    } else {
        tileX = 16000.0f * (f32)(s32)((pos.x - 8000.0f) / 16000.0f);
    }
    nGoal = 0;
    nEnd = 0;
    nRoad = 0;
    if (m734Winner != -1 && M734SeqAfterWin()) {
        for (k = 0; k < 6; k++) {
            Hu3DModelAttrSet(mdl[road + k], HU3D_ATTR_DISPOFF);
        }
    } else {
        for (k = -1; k <= 1; k++) {
            x = tileX + (16000.0f * k);
            if (tileRow >= 1) {
                Hu3DModelPosSet(mdl[road + nRoad], x, 0.0f, -208000.0f + (40000.0f * tileRow));
                nRoad++;
            }
            if (tileRow >= 0) {
                Hu3DModelPosSet(mdl[road + nRoad], x, 0.0f, -208000.0f + (40000.0f * (tileRow + 1)));
                nRoad++;
            }
            if (tileRow < 1) {
                Hu3DModelAttrReset(mdl[roadEnd + nEnd], HU3D_ATTR_DISPOFF);
                Hu3DModelPosSet(mdl[roadEnd + nEnd], x, 0.0f, -208000.0f);
                nEnd++;
            }
            if (pos.z < -196000.0f) {
                Hu3DModelAttrReset(mdl[goalA + nGoal], HU3D_ATTR_DISPOFF);
                Hu3DModelPosSet(mdl[goalA + nGoal], x, 0.0f, -208000.0f);
                Hu3DModelAttrReset(mdl[goalB + nGoal], HU3D_ATTR_DISPOFF);
                Hu3DModelPosSet(mdl[goalB + nGoal], x, 0.0f, -208000.0f);
                nGoal++;
                Hu3DModelAttrReset(mdl[goalA + nGoal], HU3D_ATTR_DISPOFF);
                Hu3DModelPosSet(mdl[goalA + nGoal], x, 0.0f, -248000.0f);
                Hu3DModelAttrReset(mdl[goalB + nGoal], HU3D_ATTR_DISPOFF);
                Hu3DModelPosSet(mdl[goalB + nGoal], x, 0.0f, -248000.0f);
                nGoal++;
            }
        }
    }
    Hu3DModelAttrSet(mdl[M734_MDL_BURST + team], HU3D_ATTR_DISPOFF);

    /* side scenery, 60000 wide, two copies */
    if (m734Winner != -1 && M734SeqAfterWin()) {
        Hu3DModelPosSet(mdl[side], pos.x, 0.0f, pos.z);
        Hu3DModelPosSet(mdl[side + 1], pos.x - 60000.0f, 0.0f, pos.z);
    } else {
        t = pos.x / 60000.0f;
        if (t >= 0.0f) {
            sideX = 60000.0f * (s32)t;
        } else {
            sideX = 60000.0f * ((s32)t - 1);
        }
        Hu3DModelPosSet(mdl[side], sideX, 0.0f, pos.z);
        Hu3DModelPosSet(mdl[side + 1], 60000.0f + sideX, 0.0f, pos.z);
    }

    /* decorations and floating seeds, rows 5 and 6 ahead */
    col = (s32)(pos.x / 250.0f);
    base = M734ColBase(col);
    curRow = (s32)((80000.0f + (-400.0f - pos.z)) / 8000.0f) - 9;
    nDeco = 0;
    nSeed = 0;
    for (i = 0; i < 36; i++) {
        Hu3DModelAttrSet(mdl[deco + i], HU3D_ATTR_DISPOFF);
    }
    for (r = curRow + 5; r < curRow + 7 && r < 31; r++) {
        M734_DECO *d = M734DecoGet(r);

        if (r >= 21) {
            decoGrp = deco + 24;
        } else if (r >= 11) {
            decoGrp = deco + 12;
        } else {
            decoGrp = deco;
        }
        if (r == curRow + 5) {
            nDeco = M734DecoPlace(mdl, decoGrp, nDeco, base, d->x, d->z, d->rotY, 3, 12, col, 8000.0f * -(f32)curRow);
            nSeed = M734DecoPlace(mdl, seed, nSeed, base, d->x2, d->z2, d->rotY2, 3, 12, col, 8000.0f * -(f32)curRow);
        } else {
            nDeco = M734DecoPlace(mdl, decoGrp, nDeco, base, d->x, d->z, d->rotY, 5, 24, col, 8000.0f * -(f32)(curRow + 1));
            nSeed = M734DecoPlace(mdl, seed, nSeed, base, d->x2, d->z2, d->rotY2, 5, 24, col, 8000.0f * -(f32)(curRow + 1));
        }
    }
    for (; nSeed < 12; nSeed++) {
        Hu3DModelAttrSet(mdl[seed + nSeed], HU3D_ATTR_DISPOFF);
    }

    /* the dandelions themselves: current row, next row, and the row after
       (that one fades in) */
    if (m734HitTimer[team] > 0) {
        m734HitTimer[team]--;
    } else {
        Hu3DModelAttrSet(mdl[M734_MDL_BURST + team], HU3D_ATTR_DISPOFF);
    }
    nNear = 0;
    nFar = M734_FLOWER_NEAR;
    fade = (f32)((s32)(799600.0f - pos.z) % 8000) / 8000.0f;
    for (i = 0; i < M734_FLOWER_MAX; i++) {
        s32 row = m734Flower[i].row;
        s32 repeat;
        s32 range;
        s32 *n;
        BOOL farF;

        if (row < curRow) {
            continue;
        }
        if (row < curRow + 1) {
            repeat = 3;
            range = 12;
            n = &nNear;
            farF = FALSE;
        } else if (row < curRow + 2) {
            repeat = 5;
            range = 24;
            n = &nNear;
            farF = FALSE;
        } else if (row == curRow + 2) {
            if (nNear >= nFar) {
                nFar = nNear + 1;
            }
            repeat = 7;
            range = 36;
            n = &nFar;
            farF = TRUE;
        } else {
            continue;
        }
        c = (s32)(base + (f32)m734Flower[i].col);
        for (k = 0; k < repeat; k++) {
            px = c + (m734RepeatOfs[k] * 14);
            if (px <= col - range || px >= col + range) {
                continue;
            }
            fx = 250.0f * (f32)px;
            fz = 8000.0f * -(f32)row;
            j = flower + (*n * 3);
            m = j;
            if (repeat == 3 && m734HitTimer[team] > 0 && k == 0 && i == m734HitFlower[team]) {
                m = M734_MDL_BURST + team;
                Hu3DModelAttrSet(mdl[j], HU3D_ATTR_DISPOFF);
            }
            M734ModelPlace(mdl[m], fx, m734FlowerVar[i].y, fz, m734FlowerVar[i].rotY, TRUE, farF ? fade : 1.0f);
            M734ModelPlace(mdl[j + 1], fx, 0.0f, fz, m734FlowerVar[i].rotY, TRUE, farF ? fade : 1.0f);
            M734ModelPlace(mdl[j + 2], fx, 0.0f, fz, m734FlowerVar[i].rotY, TRUE, farF ? fade : 1.0f);
            (*n)++;
            if (*n >= M734_FLOWER_NUM) {
                /* MP7 stops here, without hiding the unused ones */
                return;
            }
        }
    }
    for (; nNear < M734_FLOWER_NEAR; nNear++) {
        Hu3DModelAttrSet(mdl[flower + (nNear * 3)], HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl[flower + (nNear * 3) + 1], HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl[flower + (nNear * 3) + 2], HU3D_ATTR_DISPOFF);
    }
    for (; nFar < M734_FLOWER_NUM; nFar++) {
        Hu3DModelAttrSet(mdl[flower + (nFar * 3)], HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl[flower + (nFar * 3) + 1], HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl[flower + (nFar * 3) + 2], HU3D_ATTR_DISPOFF);
    }
}

static void M734StageMain(OMOBJ *obj)
{
    M734_STAGEWORK *work = obj->data;
    s16 *mdl = work->obj->mdlId;

    M734StageTeamUpdate(work, 0);
    M734StageTeamUpdate(work, 1);
    if (MgSeqModeGet() == 5) {
        if (MgSeqFrameNoGet() == 0) {
            Hu3DMotionTimeSet(mdl[M734_MDL_GOAL0], 0.0f);
            Hu3DMotionTimeSet(mdl[M734_MDL_GOAL1], 0.0f);
            Hu3DModelAttrReset(mdl[M734_MDL_GOAL0], HU3D_ATTR_DISPOFF);
            Hu3DModelAttrReset(mdl[M734_MDL_GOAL1], HU3D_ATTR_DISPOFF);
        }
        if (MgSeqFrameNoGet() == 60) {
            Hu3DModelAttrSet(mdl[M734_MDL_GOAL0], HU3D_ATTR_DISPOFF);
            Hu3DModelAttrSet(mdl[M734_MDL_GOAL1], HU3D_ATTR_DISPOFF);
        }
    }
    if (MgSeqModeGet() == 6 && MgSeqFrameNoGet() == 0) {
        if (m734Winner == 0) {
            Hu3DMotionTimeSet(mdl[M734_MDL_GOAL0], 0.0f);
        } else if (m734Winner == 1) {
            Hu3DMotionTimeSet(mdl[M734_MDL_GOAL1], 0.0f);
        }
    }
    if (MgSeqModeGet() == 6) {
        if (m734Winner == 0) {
            Hu3DModelAttrReset(mdl[M734_MDL_GOAL0], HU3D_ATTR_DISPOFF);
        } else if (m734Winner == 1) {
            Hu3DModelAttrReset(mdl[M734_MDL_GOAL1], HU3D_ATTR_DISPOFF);
        }
    }
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M734ObjFuncSet(obj, M734StageEnd);
        return;
    }
    work->timer++;
}

static void M734StageEnd(OMOBJ *obj)
{
    M734_STAGEWORK *work = obj->data;
    u16 cam;

    if (work->timer < 60) {
        M734StageTeamUpdate(work, 0);
        M734StageTeamUpdate(work, 1);
    }
    work->timer++;
    if (work->timer == 60 && m734Winner != -1) {
        if (m734RecordF != 0) {
            GWMgRecordSet(M734_RECORD_NO, m734Record);
        }
        if (m734Winner == 0) {
            cam = 1;
        } else {
            cam = 2;
        }
        work->winCam = Hu3DModelCameraCreate(work->winCamMot, cam);
        Hu3DCameraMotionOn(work->winCam, cam);
        Hu3DCameraMotionStart(work->winCam, cam);
        Hu3DModelCreate(HuDataSelHeapReadNum(m734WinMdlTbl[0], HU_MEMNUM_OVL, HEAP_MODEL));
        Hu3DModelAttrSet(Hu3DModelCreate(HuDataSelHeapReadNum(m734WinMdlTbl[1], HU_MEMNUM_OVL, HEAP_MODEL)), HU3D_MOTATTR_LOOP);
    }
}

/* ------------------------------------------------------------------ */
/* players: two riders per car, leaning with their stick               */

static void M734PlayerWait(OMOBJ *obj);
static void M734PlayerReady(OMOBJ *obj);
static void M734PlayerPlay(OMOBJ *obj);
static void M734PlayerStop(OMOBJ *obj);
static void M734PlayerFinish(OMOBJ *obj);
static void M734PlayerResult(OMOBJ *obj);
static void M734ComStick(M734_PLAYERWORK *work);

static void M734PlayerInit(OMOBJ *obj)
{
    M734_PLAYERWORK *work = obj->data;
    MGACTOR_PARAM param;
    u16 camBit;
    s32 slot;

    memset(&param, 0, sizeof(param));
    work->timer = 0;
    work->charNo = GWPlayerCfg[work->playerNo].character;
    work->team = Mp7TeamGet(work->playerNo);
    work->padNo = GWPlayerCfg[work->playerNo].pad_idx;
    work->dif = GWPlayerCfg[work->playerNo].diff;
    work->winF = 0;
    if (work->team == 0) {
        camBit = 1;
    } else {
        camBit = 2;
    }
    if (work->team == 0) {
        m734Car[0]->player[m734SlotTeam0] = work->playerNo;
        m734Partner[1 - m734SlotTeam0] = work->playerNo;
        slot = m734SlotTeam0++;
        work->slot = slot;
    } else {
        m734Car[1]->player[m734SlotTeam1 - 2] = work->playerNo;
        m734Partner[5 - m734SlotTeam1] = work->playerNo;
        slot = m734SlotTeam1++;
        work->slot = slot;
    }
    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = work->playerNo;
    work->player = MgPlayerCreate(work->playerNo, &param, 0x10, camBit, MGPLAYER_ACTFLAG_WALK, m734CharMotTbl);
    work->comF = GWPlayerCfg[work->playerNo].iscom;
    work->lean = 0.0f;
    MgPlayerComStkOn(work->player);
    Hu3DModelCameraSet(M734PlayerMdl(work), camBit);
    MgPlayerDespawn(work->player);
    work->motNo = 1;
    M734ObjFuncSet(obj, M734PlayerWait);
}

/* the rider leans toward its stick by 1 frame of the lean motion per
   frame; the lean motion is scrubbed, not played */
static void M734PlayerLean(M734_PLAYERWORK *work)
{
    f32 target = 7.5f * work->stick;

    if (work->lean > target) {
        if (work->lean > (1.0f + target)) {
            work->lean -= 1.0f;
        } else {
            work->lean = target;
        }
        if (work->lean < -7.5f) {
            work->lean = -7.5f;
        }
    } else if (work->lean < target) {
        if (work->lean < (target - 1.0f)) {
            work->lean += 1.0f;
        } else {
            work->lean = target;
        }
        if (work->lean > 7.5f) {
            work->lean = 7.5f;
        }
    }
    CharMotionShiftSet(work->charNo, M734PlayerMot(work, 1), 7.5f - work->lean, 0.0f, HU3D_MOTATTR_NONE);
}

/* seat both riders of a team on their car's ride nulls */
static void M734RideSet(s16 team)
{
    static char *nullName[2] = { "mg734-null-ride01", "mg734-null-ride02" };
    M734_CARWORK *car = m734Car[team];
    M734_PLAYERWORK *rider;
    Mtx mtx;
    Vec pos;
    Vec rot;
    f32 roll;
    s16 mdl;
    s32 i;

    for (i = 0; i < 2; i++) {
        rider = m734Player[car->player[i]];
        roll = (20.0f * rider->lean) / 7.5f;
        Hu3DModelObjMtxGet(car->mdlId, nullName[i], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        mdl = M734PlayerMdl(rider);
        mtxRot(Hu3DData[mdl].mtx, 0.0f, 180.0f, -roll);
        mtxRotCat(Hu3DData[mdl].mtx, rot.x, rot.y, rot.z);
        Hu3DModelPosSetV(mdl, &pos);
        Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    }
}

static void M734PlayerWait(OMOBJ *obj)
{
    M734_PLAYERWORK *work = obj->data;

    work->timer++;
    M734PlayerLean(work);
    M734RideSet(work->team);
    if (MgSeqModeGet() == 5) {
        work->timer = 0;
        M734ObjFuncSet(obj, M734PlayerReady);
    }
}

static void M734PlayerReady(OMOBJ *obj)
{
    M734_PLAYERWORK *work = obj->data;

    M734PlayerLean(work);
    M734RideSet(work->team);
    if (MgSeqModeGet() == 5) {
        MgPlayerComStkOff(work->player);
        work->timer = 0;
        M734ObjFuncSet(obj, M734PlayerPlay);
    }
}

static void M734PlayerPlay(OMOBJ *obj)
{
    M734_PLAYERWORK *work = obj->data;

    work->timer++;
    if (work->comF != 0) {
        M734ComStick(work);
    }
    M734PlayerLean(work);
    M734RideSet(work->team);
    if (MgSeqModeGet() == 6) {
        MgPlayerComStkOn(work->player);
        work->timer = 0;
        M734ObjFuncSet(obj, M734PlayerStop);
    }
}

static void M734PlayerStop(OMOBJ *obj)
{
    M734_PLAYERWORK *work = obj->data;

    work->timer++;
    if (work->timer < 5) {
        M734PlayerLean(work);
    }
    M734RideSet(work->team);
    if (work->timer == 5 && work->motNo != 0) {
        work->motNo = 0;
        CharMotionShiftSet(work->charNo, M734PlayerMot(work, 0), 0.0f, 1.0f, HU3D_MOTATTR_LOOP);
    }
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M734ObjFuncSet(obj, M734PlayerFinish);
    }
}

static void M734PlayerFinish(OMOBJ *obj)
{
    M734_PLAYERWORK *work = obj->data;

    M734RideSet(work->team);
    if (m734Winner != -1) {
        work->timer++;
    }
    if (MgSeqModeGet() == 8) {
        work->timer = 0;
        M734ObjFuncSet(obj, M734PlayerResult);
    }
}

static void M734PlayerResult(OMOBJ *obj)
{
    M734_PLAYERWORK *work = obj->data;

    M734RideSet(work->team);
    if (work->winF != 0) {
        if (work->timer <= 1) {
            if (work->motNo != 2) {
                work->motNo = 2;
                CharMotionShiftSet(work->charNo, M734PlayerMot(work, 2), 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            }
        } else if (Hu3DMotionEndCheck(M734PlayerMdl(work))) {
            Hu3DMotionTimeSet(M734PlayerMdl(work), 10.0f);
        }
    } else if (work->motNo != 3) {
        work->motNo = 3;
        CharMotionShiftSet(work->charNo, M734PlayerMot(work, 3), 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    }
    work->timer++;
}

/* COM: a COM next to a human copies the human's stick. Otherwise every few
   frames it works out how far the car gets before the next row of
   dandelions, lists the gaps it could reach, and steers to the middle of
   one of the widest (the widest most of the time, by difficulty). */
#define M734_GAP_MAX 32

static void M734ComStick(M734_PLAYERWORK *work)
{
    M734_PLAYERWORK *partner = m734Player[m734Partner[work->slot]];
    M734_CARWORK *car = m734Car[work->team];
    Vec pos;
    f32 dist, dist2, speed, speed2, n, reach, d;
    s32 frames;
    s32 col, base, row;
    f32 lo, hi;
    f32 edge[M734_GAP_MAX];
    f32 gap[M734_GAP_MAX];
    s32 order[M734_GAP_MAX];
    s32 num, i, j, k, g, best;
    f32 v;
    s32 pick = 0;
    f32 stick;

    if (partner->comF == 0) {
        work->stkX = partner->stkX;
        return;
    }
    if ((work->timer % m734ComWait[work->dif]) != 0 || car->state != 0) {
        return;
    }
    Mp7ModelPosGet(car->mdlId, &pos);
    if (pos.z < -208000.0f) {
        work->stkX = 0.0f;
        return;
    }
    dist = (f32)((s32)(800000.0f + pos.z) % 8000);
    dist2 = 2.0f * dist;
    speed = car->speed;
    speed2 = 2.0f * speed;
    n = (M734_SPEED_MAX - speed) / M734_SPEED_ACC;
    reach = (speed * n) + (M734_SPEED_ACC * (n * (n - 1.0f)) * 0.5f);
    if (dist >= reach) {
        frames = (s32)(n + ((dist - reach) / M734_SPEED_MAX));
    } else {
        d = ((speed2 - M734_SPEED_ACC) * (speed2 - M734_SPEED_ACC)) - (5.9259257f * (speed2 - dist2));
        if (d > 0.0f) {
            d = sqrtf(d);
        }
        frames = (s32)((M734_SPEED_ACC + (d - speed2)) / 2.9629629f);
    }
    if (frames == 0) {
        return;
    }
    col = (s32)(pos.x / 250.0f);
    base = M734ColBase(col);
    lo = (pos.x - (30.0f * frames)) - 400.0f;
    hi = 400.0f + (pos.x + (30.0f * frames));
    num = 1;
    edge[0] = lo;
    row = -(s32)(pos.z / 8000.0f) + 1;
    for (i = 0; i < M734_FLOWER_MAX; i++) {
        if (row != m734Flower[i].row) {
            continue;
        }
        for (k = -1; k <= 1; k++) {
            g = (s32)(250.0f * (f32)(base + m734Flower[i].col + (k * 14)));
            if ((f32)g > lo && (f32)g < hi && num < M734_GAP_MAX - 1) {
                edge[num++] = (f32)g;
            }
        }
    }
    edge[num] = hi;
    num++;
    /* sort the edges, then the gaps between them, widest first */
    for (i = 0; i < num - 1; i++) {
        v = edge[i];
        best = i;
        for (j = i + 1; j < num; j++) {
            if (edge[j] < v) {
                v = edge[j];
                best = j;
            }
        }
        edge[best] = edge[i];
        edge[i] = v;
    }
    for (i = 0; i < num; i++) {
        order[i] = i;
    }
    for (i = 0; i < num - 1; i++) {
        gap[i] = edge[i + 1] - edge[i];
    }
    for (i = 0; i < num - 2; i++) {
        v = gap[order[i]];
        best = i;
        for (j = i + 1; j < num - 1; j++) {
            if (gap[order[j]] > v) {
                v = gap[order[j]];
                best = j;
            }
        }
        g = order[i];
        order[i] = order[best];
        order[best] = g;
    }
    (void)frandf(); /* MP7 draws one number here and does not use it */
    if (work->dif != 0) {
        if (work->dif >= 0 && work->dif < 4) {
            if (num >= 3) {
                if (frandf() > m734ComPick[work->dif][1]) {
                    pick = 2;
                } else if (frandf() > m734ComPick[work->dif][0]) {
                    pick = 1;
                }
            } else if (num >= 2 && frandf() > m734ComPick[work->dif][0]) {
                pick = 1;
            }
        }
    } else {
        switch (num) {
        default:
            if (frandf() > m734ComPick[0][2]) {
                pick = 3;
            } else if (frandf() > m734ComPick[0][1]) {
                pick = 2;
            } else if (frandf() > m734ComPick[0][0]) {
                pick = 1;
            }
            break;
        case 3:
            if (frandf() > m734ComPick[0][1]) {
                pick = 2;
            } else if (frandf() > m734ComPick[0][0]) {
                pick = 1;
            }
            break;
        case 2:
            if (frandf() > m734ComPick[0][0]) {
                pick = 1;
            }
            break;
        }
    }
    /* MP7 can pick one gap more than exist and read past its list */
    if (pick > num - 2) {
        pick = num - 2;
    }
    stick = ((((edge[order[pick]] + edge[order[pick] + 1]) * 0.5f) - pos.x) / (f32)frames) / 30.0f;
    if (gap[order[pick]] < 800.0f && frames <= 5) {
        if (stick > 0.0f) {
            stick = 1.0f;
        }
        if (stick < 0.0f) {
            stick = -1.0f;
        }
    }
    if (stick > 1.0f) {
        stick = 1.0f;
    }
    if (stick < -1.0f) {
        stick = -1.0f;
    }
    work->stkX = stick;
}

/* ------------------------------------------------------------------ */
/* cars                                                                */

static void M734CarSeat(OMOBJ *obj);
static void M734CarIntro(OMOBJ *obj);
static void M734CarRace(OMOBJ *obj);

static void M734CarInit(OMOBJ *obj)
{
    M734_CARWORK *work = obj->data;

    work->mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(M734_DATA_CAR, HU_MEMNUM_OVL, HEAP_MODEL));
    Hu3DModelShadowSet(work->mdlId);
    Hu3DModelCameraSet(work->mdlId, (work->team == 0) ? 1 : 2);
    Hu3DModelPosSet(work->mdlId, 0.0f, 0.0f, M734_START_Z);
    work->roll = 0.0f;
    work->speed = M734_SPEED_MAX;
    work->state = 0;
    work->camLift = 0.0f;
    work->timer = 0;
    M734ObjFuncSet(obj, M734CarSeat);
}

/* Boo floats, so its seat goes down by 20 (MP7 leaves the offset unset for
   everyone else; 0 here) */
static void M734CarSeat(OMOBJ *obj)
{
    M734_CARWORK *work = obj->data;
    HSFOBJECT *root = Hu3DData[work->mdlId].hsf->root;
    HSFOBJECT *child;
    f32 ofs = 0.0f;
    u32 i;

    for (i = 0; i < root->mesh.childrenCount; i++) {
        child = root->mesh.children[i];
        if (strcmp("null-ride01", child->name) == 0) {
            if (Mp7CharNo(m734Player[work->player[0]]->charNo) == 8) {
                ofs = -20.0f;
            }
            child->mesh.base.pos.y += ofs;
        }
    }
    work->timer = 0;
    M734ObjFuncSet(obj, M734CarIntro);
}

static void M734CarMotSpeed(M734_CARWORK *work)
{
    f32 speed;

    if (work->speed < -M734_SPEED_ACC) {
        speed = 0.0f;
    } else {
        speed = ((12.0f * work->speed) / M734_SPEED_MAX) + (2.0f * (0.5f * (0.5f - frandf())));
    }
    Hu3DMotionSpeedSet(work->mdlId, speed);
    if (Hu3DMotionEndCheck(work->mdlId)) {
        Hu3DMotionTimeSet(work->mdlId, 0.0f);
    }
}

/* tilt toward the sideways move */
static f32 M734CarRoll(M734_CARWORK *work, f32 move)
{
    f32 target = 0.7f * (90.0f * -(move / 30.0f));
    f32 rate = move;
    f32 roll = work->roll;

    if (rate < 0.0f) {
        rate = -rate;
    }
    if (target > roll) {
        roll += (2.0f + (rate / 30.0f)) * m734MoveRate;
        if (roll > target) {
            roll = target;
        }
    } else {
        roll -= (2.0f + (rate / 30.0f)) * m734MoveRate;
        if (roll < target) {
            roll = target;
        }
    }
    work->roll = roll;
    Hu3DModelRotSet(work->mdlId, 0.0f, 0.0f, work->roll);
    return target;
}

static void M734CarIntro(OMOBJ *obj)
{
    M734_CARWORK *work = obj->data;
    Vec pos;
    f32 sway;

    m734MoveRate = 0.5f;
    Mp7ModelPosGet(work->mdlId, &pos);
    sway = M734IntroSway(work->timer);
    if (sway > 0.0f) {
        m734Player[work->player[1]]->stick = 0.7f;
        m734Player[work->player[0]]->stick = 0.7f;
    } else if (sway < 0.0f) {
        m734Player[work->player[1]]->stick = -0.7f;
        m734Player[work->player[0]]->stick = -0.7f;
    }
    M734CarRoll(work, sway);
    pos.x += sway;
    work->bob += frandmod(8);
    pos.y = 60.0 * sin((M_PI * work->bob) / 200.0);
    pos.z -= work->speed;
    Hu3DModelPosSetV(work->mdlId, &pos);
    M734CarMotSpeed(work);
    if (MgSeqModeGet() == 5) {
        work->timer = 0;
        M734ObjFuncSet(obj, M734CarRace);
    } else {
        work->timer++;
    }
}

/* does the car hit a dandelion in the next row? 2 = head-on, 1 = glancing
   (with push direction and strength), 0 = no */
static s16 M734CarCol(M734_CARWORK *work, Vec *pos, s32 *dir, f32 *scale, f32 *hitX, f32 *hitZ, f32 speed, f32 roll)
{
    s32 row = -(s32)(pos->z / 8000.0f) + 1;
    f32 halfW;
    s32 col, base;
    s32 i, k;
    f32 fx;

    if ((f32)(8000 - ((s32)(80000.0f - pos->z) % 8000)) > (204.0f + speed)) {
        return 0;
    }
    halfW = 400.0 * cos((M_PI * roll) / 180.0);
    col = (s32)(pos->x / 250.0f);
    base = M734ColBase(col);
    for (i = 0; i < M734_FLOWER_MAX; i++) {
        if (row != m734Flower[i].row) {
            continue;
        }
        for (k = -1; k <= 1; k++) {
            fx = 250.0f * (f32)(base + m734Flower[i].col + (k * 14));
            if ((pos->x - 150.0f) <= fx && (pos->x + 150.0f) >= fx) {
                *hitX = fx;
                *hitZ = 80.0f + (pos->z - 204.0f);
                m734HitFlower[work->team] = i;
                m734HitTimer[work->team] = 90;
                Hu3DMotionTimeSet(m734Stage->obj->mdlId[M734_MDL_BURST + work->team], 0.0f);
                return 2;
            }
            if ((pos->x - halfW) <= fx && (pos->x + halfW) >= fx) {
                *hitZ = 80.0f + (pos->z - 204.0f);
                if (pos->x <= fx) {
                    *dir = -1;
                } else {
                    *dir = 1;
                }
                *hitX = pos->x + ((fx - pos->x) * 0.5f);
                if (pos->x > fx) {
                    *scale = pos->x - fx;
                } else {
                    *scale = fx - pos->x;
                }
                if (halfW != 0.0f) {
                    *scale /= halfW;
                }
                return 1;
            }
        }
    }
    return 0;
}

static void M734CarCrash(M734_CARWORK *work, s16 time)
{
    if (work->team == 0) {
        HuAudFXStop(m734SeNo[0]);
        if (MgSeqModeGet() == 5) {
            HuAudFXPlayVolPan(M734_SE_CRASH0, 127, 64);
        }
    } else {
        HuAudFXStop(m734SeNo[1]);
        if (MgSeqModeGet() == 5) {
            HuAudFXPlayVolPan(M734_SE_CRASH1, 127, 64);
        }
    }
    if (MgSeqModeGet() == 5) {
        omVibrate(work->player[0], time, 7, 3);
        omVibrate(work->player[1], time, 7, 3);
    }
}

static void M734CarRace(OMOBJ *obj)
{
    M734_CARWORK *work = obj->data;
    M734_PLAYERWORK *p0 = m734Player[work->player[0]];
    M734_PLAYERWORK *p1 = m734Player[work->player[1]];
    Vec pos;
    Vec colPos;
    Vec hitPos;
    Vec hitRot;
    f32 sa, sb, diff, move, target;
    f32 hitX, hitZ, scale;
    s32 dir;
    s16 hit;
    s16 camBit;

    m734MoveRate = 1.0f;
    work->timer++;
    M734CarMotSpeed(work);
    if (work->team == m734Winner && M734SeqAfterWin()) {
        /* the winners fly off in the win scene */
        if (MgSeqModeGet() == 7 && MgSeqFrameNoGet() == 60) {
            Hu3DModelPosSet(work->mdlId, 815.0f, -3101.0f, -10108.0f);
            work->speed = 52.491665f;
        } else {
            Mp7ModelPosGet(work->mdlId, &pos);
            pos.x += 12.15f;
            pos.y += 1.2729167f;
            pos.z += -52.491665f;
            Hu3DModelPosSetV(work->mdlId, &pos);
        }
        return;
    }
    if (MgSeqModeGet() < 5) {
        return;
    }
    Mp7ModelPosGet(work->mdlId, &pos);
    if (work->state == 2) {
        /* bounced back from a head-on hit */
        work->speed += work->recover;
        if (work->speed >= 0.0f) {
            work->speed = 0.0f;
            work->state = 0;
            if (MgSeqModeGet() == 5) {
                M734EngineStart(work->team);
            }
        }
        pos.z -= work->speed;
        p1->stick = 0.0f;
        p0->stick = 0.0f;
    } else if (work->state == 1) {
        /* pushed sideways by a glancing hit */
        pos.x += 5.0f * (f32)work->pushDir * work->pushScale;
        pos.z -= work->speed;
        M734CarRoll(work, 5.0f * (f32)work->pushDir);
        work->stateTimer--;
        if (work->stateTimer <= 0) {
            work->state = 0;
            if (MgSeqModeGet() == 5) {
                M734EngineStart(work->team);
            }
        }
        p1->stick = 0.0f;
        p0->stick = 0.0f;
    } else {
        if (p0->comF != 0) {
            sa = p0->stkX;
        } else {
            sa = Mp7PadStkXf(p0->padNo);
            p0->stkX = sa;
        }
        if (p1->comF != 0) {
            sb = p1->stkX;
        } else {
            sb = Mp7PadStkXf(p1->padNo);
            p1->stkX = sb;
        }
        if (MgSeqModeGet() >= 7) {
            if (work->team == m734Winner) {
                if (work->speed > 35.555553f) {
                    work->speed -= 3.7037036f;
                }
                if (MgSeqModeGet() == 7 && MgSeqFrameNoGet() == 60) {
                    pos.z = -224000.0f;
                }
            }
            move = 0.0f;
            p1->stick = 0.0f;
            p0->stick = 0.0f;
        } else if (MgSeqModeGet() >= 6) {
            if (work->team == m734Winner) {
                if (work->speed > 35.555553f) {
                    work->speed -= 3.7037036f;
                }
            } else if (work->speed > 17.777777f) {
                work->speed -= 4.444444f;
            }
            move = 0.0f;
            p1->stick = 0.0f;
            p0->stick = 0.0f;
        } else {
            /* pulling apart costs speed */
            work->speed += M734_SPEED_ACC;
            if (work->speed > M734_SPEED_MAX) {
                work->speed = M734_SPEED_MAX;
            }
            diff = sa - sb;
            if (diff < 0.0f) {
                diff = -diff;
            }
            work->speed -= 0.5925926f * diff;
            work->speed *= 1.0f - (0.005f * diff);
            move = 10.0f * (sa + sb);
            if ((sa * sb) > 0.0f) {
                move *= 1.5f;
            }
            p0->stick = sa;
            p1->stick = sb;
        }
        target = M734CarRoll(work, move);
        pos.x += move;
        pos.z -= work->speed;
        colPos = pos;
        hit = M734CarCol(work, &colPos, &dir, &scale, &hitX, &hitZ, work->speed, target);
        camBit = (work->team == 0) ? 1 : 2;
        hitRot.x = 0.0f;
        hitRot.y = 0.0f;
        hitRot.z = 100.0f;
        if (hit == 2) {
            M734CarCrash(work, 20);
            work->state = 2;
            work->stateTimer = 60;
            work->recover = work->speed / 60.0f;
            if (work->speed > 29.62963f) {
                work->speed = -work->speed;
            } else {
                work->speed = -29.62963f;
            }
            hitPos.x = hitX;
            hitPos.y = 200.0f + pos.y;
            hitPos.z = hitZ;
            CharEffectHitCreate(camBit, &hitPos, &hitRot);
            hitPos.y -= 50.0f;
            hitPos.x += 50.0f;
            CharEffectHitCreate(camBit, &hitPos, &hitRot);
            hitPos.x -= 100.0f;
            CharEffectHitCreate(camBit, &hitPos, &hitRot);
            CharEffectLayerSet(1);
        } else if (hit == 1) {
            M734CarCrash(work, 10);
            work->state = 1;
            work->stateTimer = 30;
            work->speed = 0.2f * work->speed * (0.5f + (scale * 0.5f));
            if (work->speed < 7.4074073f) {
                work->speed = 7.4074073f;
            }
            work->pushDir = dir;
            work->pushScale = 1.0f - (0.8f * scale);
            if (cos((M_PI * work->roll) / 180.0) != 0.0) {
                hitPos.x = hitX;
                hitPos.y = 100.0 + (pos.y + (((hitX - pos.x) * sin((M_PI * work->roll) / 180.0)) / cos((M_PI * work->roll) / 180.0)));
                hitPos.z = hitZ;
                CharEffectHitCreate(camBit, &hitPos, &hitRot);
                CharEffectLayerSet(1);
            }
        }
    }
    work->bob += frandmod(8);
    pos.y = 60.0 * sin((M_PI * work->bob) / 200.0);
    m734CamY[work->team] = 100.0f + work->camLift;
    Hu3DModelPosSetV(work->mdlId, &pos);
}
