/*
 * Battery Ram (Mario Party 7, m736) ported to Mario Party 4.
 *
 * 2 vs 2: each team carries a battery between its two players through a
 * maze of blocks to the rocket. First team past the finish line wins.
 *
 * Rewritten by hand from MP7's m736dll.rel (USA). Logic, numbers and tables
 * are MP7's; names are ours. Built on the shared MP7 minigame base
 * (mp7-minigames/SHARED.md): MP5-style actman, seqman, mgtimer.
 */

#include "mp7/mp7compat.h"
#include "game/object.h"
#include "game/hsfformat.h"
#include "game/data.h"
#include "game/memory.h"
#include "game/process.h"
#include "game/audio.h"
#include "game/pad.h"
#include "game/chrman.h"
#include "game/wipe.h"
#include "game/frand.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "math.h"
#include "string.h"


/* ------------------------------------------------------------------ */
/* data numbers                                                        */

#define M736_DATA(n) DATA_MAKE_NUM(DATADIR_M736, (n))

/* stage models: field, blocks, rocket, rocket stand, wall top, collision */
static const s32 m736StageMdlTbl[6] = {
    M736_DATA(0), M736_DATA(2), M736_DATA(9), M736_DATA(11), M736_DATA(10), M736_DATA(3)
};

/* battery team 0, battery team 1, rocket fire, rocket flag team 0, team 1 */
static const s32 m736BatteryMdlTbl[5] = {
    M736_DATA(5), M736_DATA(4), M736_DATA(8), M736_DATA(7), M736_DATA(6)
};

#define M736_MOT_ROCKET_START M736_DATA(12)
#define M736_MOT_ROCKET_FLY M736_DATA(13)

/* character motions (MP7 numbers, mapped by the base): idle, walk, carry
   walk, win, lose */
static unsigned int m736CharMotTbl[6] = {
    MP7_MARIO(0x89), MP7_MARIO(0x8B), MP7_MARIOMOT(0), MP7_MARIOMOT(6), MP7_MARIOMOT(7), 0
};

#define M736_STREAM_BGM 0x35
#define M736_SE_START 0x60C
#define M736_SE_ROCKET 0x60B

#define M736_RECORD_NO 5
#define M736_TIME_MAX 18000 /* frames, as in MP7 */
#define M736_FINISH_Z -3150.0f
#define M736_COL_Y 30.0f /* MP7 left the ray height unset; see notes */

/* ------------------------------------------------------------------ */
/* types                                                               */

typedef struct {
    s16 ax, az; /* target for slots 0 and 2 */
    s16 bx, bz; /* target for slots 1 and 3 */
    s16 wait;
    s16 rangeAx, rangeAz;
    s16 rangeBx, rangeBz;
    s16 condFlagA;
    s16 condA[4];
    s16 condFlagB;
    s16 condB[4];
} M736_WAYPOINT;

typedef struct {
    s16 id;
    s16 weight;
    s16 pick[2];
    s16 pad[2];
    s16 next[2];
} M736_BRANCH;

typedef struct {
    s16 branch;
    s16 last;
    s16 pts[4];
} M736_PATH;

typedef struct {
    s16 type;
    s16 x0, z0, x1, z1;
    s16 branch;
    s16 target;
    s16 path;
    s16 pathIdx;
} M736_SHORTCUT;

#include "m736_data.h"

typedef struct {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ s16 flagMdl;
    /* 0x06 */ s16 motStart;
    /* 0x08 */ s16 motFly;
    /* 0x0A */ s16 timer;
} M736_STAGEWORK;

typedef struct {
    /* 0x00 */ MGPLAYER *player;
    /* 0x04 */ Vec pos;
    /* 0x10 */ Vec curPos;
    /* 0x1C */ s16 winF;
    /* 0x1E */ s16 playerNo;
    /* 0x20 */ s16 slot;
    /* 0x22 */ s16 team;
    /* 0x24 */ s16 charNo;
    /* 0x26 */ s16 padNo;
    /* 0x28 */ s32 motNo;
    /* 0x2C */ s16 side;
    /* 0x2E */ s16 moveF;
    /* 0x30 */ s32 timer;
    /* 0x34 */ f32 motSpeed;
    /* 0x38 */ f32 rotY;
    /* 0x3C */ s32 pushTime;
    /* 0x40 */ f32 pushX;
    /* 0x44 */ f32 pushY;
    /* 0x48 */ f32 pushZ;
    /* 0x4C */ f32 velX;
    /* 0x50 */ f32 velY;
    /* 0x54 */ f32 velZ;
    /* 0x58 */ s16 comF;
    /* 0x5A */ s16 dif;
    /* 0x5C */ s16 branch;
    /* 0x5E */ s16 path;
    /* 0x60 */ s16 pathIdx;
    /* 0x62 */ s16 target;
    /* 0x64 */ s16 lastTarget;
    /* 0x66 */ s16 wait;
    /* 0x68 */ s16 stuck;
    /* 0x6C */ Vec lastPos;
    /* 0x78 */ f32 speed;
} M736_PLAYERWORK;

typedef struct {
    /* 0x000 */ s16 team;
    /* 0x002 */ s16 mdlId;
    /* 0x004 */ Vec center;
    /* 0x010 */ Vec unk10;
    /* 0x01C */ Vec ptA[16];
    /* 0x0DC */ Vec ptB[16];
    /* 0x19C */ Vec endA;
    /* 0x1A8 */ Vec endB;
    /* 0x1B4 */ Vec oldEndA;
    /* 0x1C0 */ Vec oldEndB;
    /* 0x1CC */ f32 oldAngle;
    /* 0x1D0 */ f32 oldRotY;
    /* 0x1D4 */ f32 angle;
    /* 0x1D8 */ f32 rotY;
    /* 0x1DC */ s16 player[2];
    /* 0x1E0 */ u32 hitRun;
    /* 0x1E4 */ s32 timer;
    /* 0x1E8 */ u32 hitNum;
    /* 0x1EC */ f32 pushAX;
    /* 0x1F0 */ f32 pushAZ;
    /* 0x1F4 */ f32 pushBX;
    /* 0x1F8 */ f32 pushBZ;
} M736_TEAMWORK;

typedef struct {
    /* 0x00 */ Vec pos1;
    /* 0x0C */ Vec pos2;
    /* 0x18 */ Vec target1;
    /* 0x24 */ Vec target2;
    /* 0x30 */ f32 z1;
    /* 0x34 */ f32 z2;
    /* 0x38 */ s32 timer;
    /* 0x3C */ s32 timer2;
} M736_CAMWORK;

typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s16 timer;
} M736_MAINWORK;

/* ------------------------------------------------------------------ */
/* state                                                               */

static void M736SeqInit(s16 mode, s16 frameNo);
static void M736SeqNone(s16 mode, s16 frameNo);
static void M736SeqStart(s16 mode, s16 frameNo);
static void M736SeqEnd(s16 mode, s16 frameNo);

static MGSEQ_PARAM m736SeqParam = {
    0, 1,
    M736SeqInit, M736SeqNone, M736SeqStart, M736SeqNone, M736SeqEnd,
    M736SeqNone, M736SeqNone, M736SeqNone, M736SeqNone
};

static s32 m736StreamNo = -1;
static s32 m736Record = M736_TIME_MAX;
static Vec m736CamOfsStart = { 0.0f, 1200.0f, 750.0f };
static Vec m736CamOfsRace = { 0.0f, 2800.0f, 1750.0f };
static Vec m736CamOfsWin = { 0.0f, 600.0f, 1800.0f };
static Vec m736CamUp = { 0.0f, 1.0f, 0.0f };
static Vec m736CamStart = { 0.0f, 0.0f, 0.0f };
static Vec m736PlayerStart[4] = {
    { -620.0f, 10.0f, 4029.0f },
    { -250.0f, 10.0f, 3650.0f },
    { -620.0f, 10.0f, 4029.0f },
    { -250.0f, 10.0f, 3650.0f }
};
static Vec m736PlayerGrab[4] = {
    { -270.0f, 10.0f, 3175.0f },
    { 270.0f, 10.0f, 3175.0f },
    { -270.0f, 10.0f, 3175.0f },
    { 270.0f, 10.0f, 3175.0f }
};
static Vec m736PlayerWinPos[4] = {
    { 0.0f, 1.0f, 1420.0f },
    { 0.0f, 1.0f, 1310.0f },
    { -135.0f, 1.0f, 1470.0f },
    { 135.0f, 1.0f, 1470.0f }
};
/* partner of each slot; overwritten with player numbers at setup */
static s16 m736Partner[4] = { 1, 0, 3, 2 };

static s32 m736StreamWait;
static OMOBJMAN *m736ObjMan; /* HUPROCESS in MP4 */
static MGTIMER *m736Timer;
static MGTIMER *m736EndTimer;
static s32 m736RecordF;
static f32 m736RocketSpeed;
static s16 m736RocketStage;
static s32 m736StartF;
static s16 m736Winner;
static s32 m736SlotTeam1;
static s32 m736SlotTeam0;
static M736_PLAYERWORK *m736Player[4];
static M736_TEAMWORK *m736Team[2];
static s16 m736WinTeamCam;
static M736_STAGEWORK *m736Stage;

/* ------------------------------------------------------------------ */
/* helpers                                                             */

static void *M736ObjCreate(s32 prio, u32 size, OMOBJFUNC func)
{
    OMOBJ *obj = omAddObjEx(m736ObjMan, prio, 0, 0, 0, func);
    if (size != 0) {
        obj->data = HuMemDirectMallocNum(HEAP_HEAP, size, HU_MEMNUM_OVL);
        memset(obj->data, 0, size);
    } else {
        obj->data = NULL;
    }
    return obj->data;
}

static void M736ObjFuncSet(OMOBJ *obj, OMOBJFUNC func)
{
    obj->objFunc = func;
}

static void M736ModelPosGet(s16 mdlId, Vec *pos)
{
    Mp7ModelPosGet(mdlId, pos);
}

static s16 M736PlayerMdl(M736_PLAYERWORK *work)
{
    return work->player->actor->mdlId;
}

static HU3DMOTID M736PlayerMot(M736_PLAYERWORK *work, s32 no)
{
    return work->player->omObj->mtnId[no];
}

static void M736MotionSet(M736_PLAYERWORK *work, s32 no, f32 shift, u32 attr)
{
    if (work->motNo != no) {
        work->motNo = no;
        CharMotionShiftSet(work->charNo, M736PlayerMot(work, no), 0.0f, shift, attr);
    }
}

/* ------------------------------------------------------------------ */
/* setup                                                               */

static void M736MainProc(void);
static void M736MainInit(OMOBJ *obj);
static void M736TeamRotUpdate(void);

/* MP4 stand-in sounds go here (unmapped MP7 ids are silent). Mp7SndMapSet also
   starts the base's per-game setup, so it is called even while the maps are empty. */
static const MP7SNDMAP m736FxMap[] = { { -1, -1 } };
static const MP7SNDMAP m736BgmMap[] = { { -1, -1 } };

void ObjectSetup(void)
{
    Vec shadowPos = { -1000.0f, 8000.0f, -1000.0f };
    Vec shadowUp = { 0.0f, 1.0f, 0.0f };
    Vec shadowTarget = { 0.0f, 0.0f, 0.0f };

    Mp7SndMapSet(m736FxMap, m736BgmMap);
    m736ObjMan = MgActorObjectSetup();
    Hu3DGLightInfinitytSet(Hu3DGLightCreate(-1000.0f, 8000.0f, -1000.0f, 1.0f, -8.0f, 1.0f, 255, 255, 255));
    Hu3DShadowMultiCreate(24.0f, 10.0f, 10000.0f, 3);
    Hu3DShadowMultiColSet(0, 0, 0, 3);
    Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 3);
    Hu3DShadowMultiTPLvlSet(0.6f, 3);
    HuPrcChildCreate(M736MainProc, 100, 0x3000, 0, m736ObjMan);
}

static void M736MainProc(void)
{
    MgSeqCreate(&m736SeqParam);
    while (1) {
        MgActorExec();
        M736TeamRotUpdate();
        HuPrcVSleep();
    }
}

static void M736SeqInit(s16 mode, s16 frameNo)
{
    OMOBJ *obj = omAddObjEx(m736ObjMan, 100, 0, 0, 0, M736MainInit);
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(M736_MAINWORK), HU_MEMNUM_OVL);
    memset(obj->data, 0, sizeof(M736_MAINWORK));
    MgSeqModeNext();
}

static void M736SeqNone(s16 mode, s16 frameNo)
{
}

static void M736SeqStart(s16 mode, s16 frameNo)
{
    if (m736StreamNo == -1) {
        if (m736StreamWait == 5) {
            m736StreamNo = HuAudSStreamPlay(M736_STREAM_BGM);
        }
        m736StreamWait++;
    }
}

static void M736SeqEnd(s16 mode, s16 frameNo)
{
    if (m736StreamNo != -1) {
        HuAudSStreamFadeOut(m736StreamNo, 1000);
        m736StreamNo = -1;
    }
}

/* ------------------------------------------------------------------ */
/* main object                                                         */

static void M736CameraInit(OMOBJ *obj);
static void M736StageInit(OMOBJ *obj);
static void M736PlayerInit(OMOBJ *obj);
static void M736TeamInit(OMOBJ *obj);
static void M736MainWait(OMOBJ *obj);
static void M736MainPlay(OMOBJ *obj);
static void M736MainEnd(OMOBJ *obj);

static void M736MainInit(OMOBJ *obj)
{
    s16 i;

    M736ObjCreate(60, sizeof(M736_CAMWORK), M736CameraInit);
    m736Stage = M736ObjCreate(10, sizeof(M736_STAGEWORK), M736StageInit);
    m736SlotTeam0 = 0;
    m736SlotTeam1 = 2;
    for (i = 0; i < 4; i++) {
        m736Player[i] = M736ObjCreate(20, sizeof(M736_PLAYERWORK), M736PlayerInit);
        m736Player[i]->playerNo = i;
    }
    for (i = 0; i < 2; i++) {
        m736Team[i] = M736ObjCreate(30, sizeof(M736_TEAMWORK), M736TeamInit);
        m736Team[i]->team = i;
    }
    m736Record = GWMgRecordGet(M736_RECORD_NO);
    Hu3DReflectNoSet(2);
    m736Winner = -1;
    M736ObjFuncSet(obj, M736MainWait);
}

static void M736MainWait(OMOBJ *obj)
{
    M736_MAINWORK *work = obj->data;

    if (MgSeqModeGet() == 2 && MgSeqFrameNoGet() == 1) {
        m736Timer = MgTimerCreate(1);
        MgTimerParamSet(m736Timer, 0, M736_TIME_MAX, m736Record);
        MgTimerPosSet(m736Timer, 292.0f, 74.0f);
        MgTimerRecordDispOn(m736Timer);
    }
    if (MgSeqModeGet() == 2 && MgSeqFrameNoGet() == 5) {
        HuAudFXPlayVolPan(M736_SE_START, 127, 64);
    }
    if (MgSeqModeGet() >= 2 && m736Player[0]->target >= 2) {
        work->timer = 0;
        M736ObjFuncSet(obj, M736MainPlay);
    }
}

static void M736MainPlay(OMOBJ *obj)
{
    M736_MAINWORK *work = obj->data;
    Vec posA;
    Vec posB;
    s32 winMdl[4] = { -1, -1, -1, -1 };
    s32 winNum;
    s32 i;

    work->timer++;
    M736ModelPosGet(m736Team[0]->mdlId, &posA);
    M736ModelPosGet(m736Team[1]->mdlId, &posB);
    if (MgSeqModeGet() == 5) {
        if (m736StartF == 0) {
            MgSeqModeChangeOff();
            m736StartF = 1;
            MgTimerModeOnSet(m736Timer, 0);
        } else {
            if (MgTimerValueGet(m736Timer) == M736_TIME_MAX - 1800) {
                m736EndTimer = MgTimerCreate(0);
                MgTimerParamSet(m736EndTimer, 1800, 0, 0);
                MgTimerPosSet(m736EndTimer, 288.0f, 418.0f);
                MgTimerRecordDispOn(m736EndTimer);
                MgTimerModeOnSet(m736EndTimer, 1);
            }
            if (MgTimerValueGet(m736Timer) == M736_TIME_MAX) {
                MgSeqModeNext();
            }
            if (posA.z <= M736_FINISH_Z || posB.z <= M736_FINISH_Z) {
                if (posA.z < posB.z) {
                    m736Winner = 0;
                } else if (posA.z > posB.z) {
                    m736Winner = 1;
                } else if (frandf() >= 0.5f) {
                    m736Winner = 0;
                } else {
                    m736Winner = 1;
                }
                if (MgTimerValueGet(m736Timer) < m736Record
                    && (GWPlayerCfg[m736Team[m736Winner]->player[0]].iscom == 0 || GWPlayerCfg[m736Team[m736Winner]->player[1]].iscom == 0)
                    && _CheckFlag(FLAG_ID_MAKE(1, 12)) /* MP4 practice flag */ == 0) {
                    m736RecordF = 1;
                    m736Record = MgTimerValueGet(m736Timer);
                    MgSeqRecordSet(m736Record);
                }
                MgTimerModeOffSet(m736Timer);
                MgSeqModeNext();
            }
        }
    }
    if (MgSeqModeGet() == 6 && MgSeqFrameNoGet() == 0) {
        winNum = 0;
        if (m736EndTimer != NULL && m736EndTimer->stopF == 0) {
            m736EndTimer->stopF = 1;
            m736EndTimer->mode = 1;
        }
        for (i = 0; i < 4; i++) {
            if (m736Winner == m736Player[i]->team) {
                m736Player[i]->winF = 1;
                winMdl[winNum] = m736Player[i]->player->charNo;
                winNum++;
                Mp7CoinWinAdd(i, 10);
            }
        }
        MgSeqWinSet(winMdl[0], winMdl[1], winMdl[2], winMdl[3]);
        MgTimerModeOffSet(m736Timer);
    }
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M736ObjFuncSet(obj, M736MainEnd);
    }
}

static void M736MainEnd(OMOBJ *obj)
{
    M736_MAINWORK *work = obj->data;

    work->timer++;
    if (work->timer > 60 && m736RecordF != 0) {
        MgTimerRecordSet(m736Timer, -1);
    }
    if (MgSeqModeGet() == 7) {
        if (m736Winner == -1) {
            if (MgSeqFrameNoGet() == 60) {
                MgSeqModeNext();
            }
        } else if (m736RecordF != 0) {
            if (MgSeqFrameNoGet() == 270) {
                MgSeqModeNext();
            }
        } else if (MgSeqFrameNoGet() == 150) {
            MgSeqModeNext();
        }
    }
}

/* ------------------------------------------------------------------ */
/* camera                                                              */

static void M736CameraShadowSet(Vec *target, f32 dist, s32 bit, f32 lift)
{
    Vec pos;
    Vec up = { 0.0f, 1.0f, 0.0f };
    Vec at = *target;

    pos.x = (at.x - ((400.0f * dist) / 4000.0f)) - ((400.0f * lift) / 8000.0f);
    pos.y = lift + (at.y + ((8000.0f * dist) / 4000.0f));
    pos.z = (at.z - ((400.0f * dist) / 4000.0f)) - ((400.0f * lift) / 8000.0f);
    Hu3DShadowMultiPosSet(&pos, &up, &at, bit);
}

static void M736CameraSet(M736_CAMWORK *work, Vec *target1, Vec *target2, Vec *ofs, f32 dist)
{
    Vec pos;
    Vec up;
    Vec at;

    if (MgSeqModeGet() < 5) {
        work->z1 = target1->z;
    } else {
        if (target1->z > 20.0f + work->z1) {
            work->z1 += 4.0f;
        }
        if (target1->z < work->z1 - 20.0f) {
            work->z1 -= 4.0f;
        }
    }
    work->target1.x = target1->x;
    work->target1.y = target1->y;
    work->target1.z = work->z1;
    work->pos1.x = work->target1.x + ofs->x;
    work->pos1.y = work->target1.y + ofs->y;
    work->pos1.z = work->target1.z + ofs->z;
    Hu3DCameraPosSetV(1, &work->pos1, &m736CamUp, &work->target1);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    at = work->target1;
    pos.x = at.x - ((1000.0f * dist) / 4000.0f);
    pos.y = at.y + ((8000.0f * dist) / 4000.0f);
    pos.z = at.z - ((1000.0f * dist) / 4000.0f);
    Hu3DShadowMultiPosSet(&pos, &up, &at, 1);

    if (MgSeqModeGet() < 5) {
        work->z2 = target2->z;
    } else {
        if (target2->z > 20.0f + work->z2) {
            work->z2 += 4.0f;
        }
        if (target2->z < work->z2 - 20.0f) {
            work->z2 -= 4.0f;
        }
    }
    work->target2.x = target2->x;
    work->target2.y = target2->y;
    work->target2.z = work->z2;
    work->pos2.x = work->target2.x + ofs->x;
    work->pos2.y = ofs->y;
    work->pos2.z = work->target2.z + ofs->z;
    Hu3DCameraPosSetV(2, &work->pos2, &m736CamUp, &work->target2);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    at = work->target2;
    pos.x = at.x - ((1000.0f * dist) / 4000.0f);
    pos.y = at.y + ((8000.0f * dist) / 4000.0f);
    pos.z = at.z - ((1000.0f * dist) / 4000.0f);
    Hu3DShadowMultiPosSet(&pos, &up, &at, 2);
}

static void M736CameraWait(OMOBJ *obj);
static void M736CameraIntro(OMOBJ *obj);
static void M736CameraSplit(OMOBJ *obj);
static void M736CameraPull(OMOBJ *obj);
static void M736CameraRace(OMOBJ *obj);
static void M736CameraResult(OMOBJ *obj);
static void M736CameraWin(OMOBJ *obj);

static void M736CameraInit(OMOBJ *obj)
{
    M736_CAMWORK *work = obj->data;
    Vec ofs;
    Vec target;

    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 45.0f, 400.0f, 5000.0f, 1.2f);
    Hu3DCameraViewportSet(3, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    m736CamStart.x = (m736PlayerStart[0].x + m736PlayerStart[1].x) * 0.5f;
    m736CamStart.z = (m736PlayerStart[0].z + m736PlayerStart[1].z) * 0.5f;
    work->z1 = m736CamStart.z;
    work->z2 = m736CamStart.z;
    ofs = m736CamOfsStart;
    target = m736CamStart;
    M736CameraSet(work, &target, &target, &ofs, m736CamOfsStart.y);
    Hu3DCameraScissorSet(2, 0, 0, 0, 0);
    work->timer = 0;
    M736ObjFuncSet(obj, M736CameraWait);
}

static void M736CameraWait(OMOBJ *obj)
{
    M736_CAMWORK *work = obj->data;

    work->timer++;
    if (work->timer > 30) {
        work->timer = 0;
        M736ObjFuncSet(obj, M736CameraIntro);
    }
}

static void M736CameraIntro(OMOBJ *obj)
{
    M736_CAMWORK *work = obj->data;
    Vec pos;
    Vec ofs;

    if (work->timer <= 10) {
        MgSeqModeChangeOff();
    }
    M736ModelPosGet(m736Team[0]->mdlId, &pos);
    pos.y = 0.0f;
    ofs = m736CamOfsStart;
    M736CameraSet(work, &pos, &pos, &ofs, m736CamOfsStart.y);
    if (m736Player[0]->target >= 2) {
        work->timer = 0;
        M736ObjFuncSet(obj, M736CameraSplit);
    }
}

static void M736CameraSplit(OMOBJ *obj)
{
    M736_CAMWORK *work = obj->data;
    Vec pos;
    Vec ofs;
    f32 t;
    f32 w1;
    f32 w2;
    f32 x2;

    t = work->timer / 60.0f;
    w1 = 640.0f + (-320.0f * t);
    w2 = 640.0f * t;
    x2 = 640.0f - (3.0f * w2 * 0.25f);
    M736ModelPosGet(m736Team[0]->mdlId, &pos);
    pos.x = 0.0f;
    pos.y = 0.0f;
    ofs = m736CamOfsStart;
    M736CameraSet(work, &pos, &pos, &ofs, m736CamOfsStart.y);
    Hu3DCameraViewportSet(1, ((640.0f + (-304.0f * t)) * 0.5f) - 320.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    if (w1 > 2.0f) {
        Hu3DCameraScissorSet(1, 0, 0, (u32)w1 - 1, 480);
    } else {
        Hu3DCameraScissorSet(1, 0, 0, 0, 480);
    }
    if (work->timer >= 1) {
        Hu3DCameraViewportSet(2, x2 - (8.0f * t), 0.0f, w2, 480.0f, 0.0f, 1.0f);
        if (w1 > 2.0f) {
            Hu3DCameraScissorSet(2, (u32)w1 + 1, 0, 639 - (u32)w1, 480);
        } else {
            Hu3DCameraScissorSet(2, 0, 0, 0, 480);
        }
    }
    work->timer++;
    if (work->timer > 60) {
        work->timer = 0;
        M736ObjFuncSet(obj, M736CameraPull);
    }
}

static void M736CameraPull(OMOBJ *obj)
{
    M736_CAMWORK *work = obj->data;
    Vec pos;
    Vec ofs;
    f32 t;

    t = work->timer / 80.0f;
    work->timer++;
    M736ModelPosGet(m736Team[0]->mdlId, &pos);
    pos.z += -300.0f * t;
    pos.x = 0.0f;
    pos.y = 0.0f;
    ofs.x = m736CamOfsStart.x + (t * (m736CamOfsRace.x - m736CamOfsStart.x));
    ofs.y = m736CamOfsStart.y + (t * (m736CamOfsRace.y - m736CamOfsStart.y));
    ofs.z = m736CamOfsStart.z + (t * (m736CamOfsRace.z - m736CamOfsStart.z));
    M736CameraSet(work, &pos, &pos, &ofs, ofs.y);
    if (work->timer > 80) {
        MgSeqModeNext();
        work->timer = 0;
        M736ObjFuncSet(obj, M736CameraRace);
    }
}

static void M736CameraRace(OMOBJ *obj)
{
    M736_CAMWORK *work = obj->data;
    Vec posA;
    Vec posB;
    Vec ofs;

    if (MgSeqModeGet() == 6) {
        if (m736Winner == -1) {
            M736ObjFuncSet(obj, NULL);
            return;
        }
        if (m736Winner == 0) {
            m736WinTeamCam = 1;
        } else {
            m736WinTeamCam = 2;
        }
        work->timer = 0;
        M736ObjFuncSet(obj, M736CameraResult);
        return;
    }
    M736ModelPosGet(m736Team[0]->mdlId, &posA);
    posA.z += -300.0f;
    posA.x = 0.0f;
    posA.y = 0.0f;
    if (posA.z > 2875.0f) {
        posA.z = 2875.0f;
    }
    M736ModelPosGet(m736Team[1]->mdlId, &posB);
    posB.z += -300.0f;
    posB.x = 0.0f;
    posB.y = 0.0f;
    if (posB.z > 2875.0f) {
        posB.z = 2875.0f;
    }
    ofs = m736CamOfsRace;
    M736CameraSet(work, &posA, &posB, &ofs, m736CamOfsRace.y);
}

static void M736CameraResult(OMOBJ *obj)
{
    M736_CAMWORK *work = obj->data;

    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M736ObjFuncSet(obj, M736CameraWin);
        return;
    }
    work->timer++;
}

static void M736CameraWin(OMOBJ *obj)
{
    M736_CAMWORK *work = obj->data;
    Vec target;
    Vec stagePos;
    f32 dist;

    if (work->timer == 0) {
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    } else if (work->timer == 60) {
        Hu3DCameraKill(2);
        Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
        Hu3DCameraScissorSet(1, 0, 0, 640, 480);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 60); /* MP7 type 5 does not exist in MP4 */
    }
    if (work->timer >= 60) {
        if (m736RocketStage == 1) {
            m736RocketStage++;
            work->timer2 = 0;
        } else if (m736RocketStage > 1) {
            work->timer2++;
        }
        if (m736Winner == 0) {
            M736ModelPosGet(M736PlayerMdl(m736Player[m736Team[0]->player[0]]), &target);
        } else {
            M736ModelPosGet(M736PlayerMdl(m736Player[m736Team[1]->player[0]]), &target);
        }
        target.y = 400.0f;
        target.x = 0.0f;
        dist = 1000.0f + (m736CamOfsWin.y + 400.0f);
        work->target1 = target;
        work->pos1.x = work->target1.x + m736CamOfsWin.x;
        work->pos1.y = work->target1.y + m736CamOfsWin.y;
        work->pos1.z = work->target1.z + m736CamOfsWin.z;
        Hu3DCameraPosSetV(1, &work->pos1, &m736CamUp, &work->target1);
        M736ModelPosGet(m736Stage->obj->mdlId[2], &stagePos);
        M736CameraShadowSet(&work->target1, dist, 1, 2.0f * stagePos.y);
    }
    work->timer++;
}

/* ------------------------------------------------------------------ */
/* stage                                                               */

static void M736StageWait(OMOBJ *obj);
static void M736StageRocket(OMOBJ *obj);

static void M736StageInit(OMOBJ *obj)
{
    M736_STAGEWORK *work = obj->data;
    s16 colMdl;
    s32 i;

    /* MP7 seeds its random numbers from the clock */
    frandom(OSGetTick());
    work->obj = omAddObjEx(m736ObjMan, 0x7FDA, 6, 0, -1, NULL);
    for (i = 0; i < 6; i++) {
        work->obj->mdlId[i] = Hu3DModelCreateFile(m736StageMdlTbl[i]);
    }
    Hu3DModelShadowMapSet(work->obj->mdlId[0]);
    Hu3DModelAttrSet(work->obj->mdlId[5], HU3D_ATTR_DISPOFF);
    Hu3DModelLayerSet(work->obj->mdlId[3], 1);
    work->motStart = Hu3DJointMotion(work->obj->mdlId[2], HuDataSelHeapReadNum(M736_MOT_ROCKET_START, HU_MEMNUM_OVL, HEAP_MODEL));
    work->motFly = Hu3DJointMotion(work->obj->mdlId[2], HuDataSelHeapReadNum(M736_MOT_ROCKET_FLY, HU_MEMNUM_OVL, HEAP_MODEL));
    colMdl = work->obj->mdlId[5];
    MgActorColMapInit(&colMdl, 1, 4);
    MgActorColMapMaskSet(0, 7);
    work->timer = 0;
    M736ObjFuncSet(obj, M736StageWait);
}

static void M736StageWait(OMOBJ *obj)
{
    M736_STAGEWORK *work = obj->data;

    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M736ObjFuncSet(obj, M736StageRocket);
        return;
    }
    work->timer++;
}

static void M736StageRocket(OMOBJ *obj)
{
    M736_STAGEWORK *work = obj->data;
    Vec pos;

    work->timer++;
    if (work->timer == 60 && m736Winner != -1) {
        if (m736RecordF != 0) {
            GWMgRecordSet(M736_RECORD_NO, m736Record);
        }
        Hu3DMotionSet(work->obj->mdlId[2], work->motStart);
        Hu3DModelShadowSet(work->obj->mdlId[2]);
        Hu3DModelAttrSet(work->obj->mdlId[3], HU3D_ATTR_DISPOFF);
        Hu3DModelShadowMapSet(Hu3DModelCreateFile(m736BatteryMdlTbl[2]));
        work->flagMdl = Hu3DModelCreateFile(m736BatteryMdlTbl[m736Winner + 3]);
        HuAudFXPlayVolPan(M736_SE_ROCKET, 127, 64);
    }
    if (work->timer >= 60 && m736Winner != -1) {
        if (Hu3DMotionEndCheck(work->obj->mdlId[2])) {
            m736RocketStage++;
            Hu3DMotionSet(work->obj->mdlId[2], work->motFly);
            Hu3DMotionTimeSet(work->obj->mdlId[2], 0.0f);
        }
        Hu3DModelObjPosGet(work->obj->mdlId[2], "mg736_rocket_move-null1", &pos);
        Hu3DModelPosSetV(work->flagMdl, &pos);
    }
    if ((MgSeqModeGet() == 8 && MgSeqFrameNoGet() >= 60) || MgSeqModeGet() > 8) {
        M736ModelPosGet(work->obj->mdlId[2], &pos);
        pos.y += 2.0f * m736RocketSpeed;
        Hu3DModelPosSetV(work->obj->mdlId[2], &pos);
        M736ModelPosGet(work->obj->mdlId[4], &pos);
        pos.y += 2.0f * m736RocketSpeed;
        Hu3DModelPosSetV(work->obj->mdlId[4], &pos);
        m736RocketSpeed += 0.03f;
        Hu3DModelObjPosGet(work->obj->mdlId[2], "mg736_rocket_move-null1", &pos);
        Hu3DModelPosSetV(work->flagMdl, &pos);
    }
}

/* ------------------------------------------------------------------ */
/* players                                                             */

static void M736PlayerWait(OMOBJ *obj);
static void M736PlayerWalkIn(OMOBJ *obj);
static void M736PlayerReady(OMOBJ *obj);
static void M736PlayerPlay(OMOBJ *obj);
static void M736PlayerStop(OMOBJ *obj);
static void M736PlayerWinWalk(OMOBJ *obj);
static void M736PlayerTurn(OMOBJ *obj);
static void M736PlayerResult(OMOBJ *obj);
static void M736ComMove(OMOBJ *obj);

static void M736PlayerInit(OMOBJ *obj)
{
    M736_PLAYERWORK *work = obj->data;
    MGACTOR_PARAM param;
    s16 team;
    u16 camBit;
    s32 colMask;
    s32 slot;

    memset(&param, 0, sizeof(param));
    work->timer = 0;
    work->charNo = GWPlayerCfg[work->playerNo].character;
    team = Mp7TeamGet(work->playerNo);
    work->team = team;
    work->padNo = GWPlayerCfg[work->playerNo].pad_idx;
    work->dif = GWPlayerCfg[work->playerNo].diff;
    work->winF = 0;
    if (work->team == 0) {
        camBit = 1;
    } else {
        camBit = 2;
    }
    if (work->team == 0) {
        m736Team[0]->player[m736SlotTeam0] = work->playerNo;
        m736Partner[1 - m736SlotTeam0] = work->playerNo;
        slot = m736SlotTeam0++;
        work->slot = slot;
        work->side = slot;
    } else {
        m736Team[1]->player[m736SlotTeam1 - 2] = work->playerNo;
        m736Partner[5 - m736SlotTeam1] = work->playerNo;
        slot = m736SlotTeam1++;
        work->slot = slot;
        work->side = slot;
    }
    param.height = 150.0f;
    param.radius = 26.0f;
    param.param = work->playerNo;
    work->player = MgPlayerCreate(work->playerNo, &param, 4, camBit, MGPLAYER_ACTFLAG_WALK, m736CharMotTbl);
    work->motSpeed = 1.0f;
    work->comF = GWPlayerCfg[work->playerNo].iscom;
    work->branch = 0;
    work->path = 0;
    work->pathIdx = 0;
    work->target = 0;
    work->speed = 0.0f;
    work->lastTarget = -1;
    work->pushTime = 0;
    work->velZ = 0.0f;
    work->velX = 0.0f;
    MgPlayerComStkOn(work->player);
    if (work->team == 0) {
        colMask = 1;
    } else {
        colMask = 2;
    }
    MgActorColMaskSet(work->player->actor, colMask);
    Hu3DModelCameraSet(M736PlayerMdl(work), camBit);
    MgPlayerDespawn(work->player);
    Hu3DModelShadowSet(M736PlayerMdl(work));
    Hu3DModelPosSetV(M736PlayerMdl(work), &m736PlayerStart[work->slot]);
    work->curPos = m736PlayerStart[work->slot];
    work->curPos.y = 0.0f;
    if ((work->slot & 1) == 0) {
        Hu3DModelRotSet(M736PlayerMdl(work), 0.0f, 90.0f, 0.0f);
    } else {
        Hu3DModelRotSet(M736PlayerMdl(work), 0.0f, -90.0f, 0.0f);
    }
    Hu3DModelAttrSet(M736PlayerMdl(work), HU3D_ATTR_DISPOFF);
    M736ObjFuncSet(obj, M736PlayerWait);
}

static void M736PlayerWait(OMOBJ *obj)
{
    M736_PLAYERWORK *work = obj->data;

    if (MgSeqModeGet() == 2) {
        Hu3DModelAttrReset(M736PlayerMdl(work), HU3D_ATTR_DISPOFF);
        work->timer = 0;
        M736ObjFuncSet(obj, M736PlayerWalkIn);
    }
}

static f32 M736MoveSpeed(M736_PLAYERWORK *work, f32 dist2)
{
    f32 speed;

    if (dist2 < 6400.0f) {
        speed = 10.0f + (70.0f * (dist2 / 6400.0f));
    } else {
        speed = 80.0f;
    }
    if (speed > 10.0f + work->speed) {
        work->speed += 10.0f;
    } else {
        work->speed = speed;
    }
    return work->speed;
}

static void M736WaypointGet(M736_PLAYERWORK *work, s16 side, Vec *target)
{
    M736_WAYPOINT *wp = &m736Waypoint[work->target];

    if (side == 0 || side == 2) {
        target->x = wp->ax;
        target->z = wp->az;
    } else {
        target->x = wp->bx;
        target->z = wp->bz;
    }
    target->y = 0.0f;
}

/* walk from the start line to the battery along the first waypoints */
static void M736PlayerWalkInMove(OMOBJ *obj)
{
    M736_PLAYERWORK *work = obj->data;
    Vec pos;
    Vec target;
    Vec dir;
    f32 dist2;

    M736ModelPosGet(M736PlayerMdl(work), &pos);
    pos.y = 0.0f;
    if (work->target >= 2) {
        return;
    }
    M736WaypointGet(work, work->slot, &target);
    VECSubtract(&pos, &target, &dir);
    dist2 = VECSquareMag(&dir);
    if (dist2 < 256.0f) {
        if (work->pathIdx == -1) {
            work->branch = m736Path[work->path].branch;
            work->path = m736Branch[work->branch].id;
            work->pathIdx = 0;
            work->target = m736Path[work->path].pts[work->pathIdx];
        } else {
            work->pathIdx++;
            if (m736Path[work->path].pts[work->pathIdx] == -1) {
                work->target = m736Path[work->path].last;
                work->pathIdx = -1;
            } else {
                work->target = m736Path[work->path].pts[work->pathIdx];
            }
        }
        if (work->target >= 2) {
            CharMotionShiftSet(work->player->charNo, M736PlayerMot(work, 0), 0.0f, 5.0f, HU3D_MOTATTR_LOOP);
        }
        return;
    }
    VECNormalize(&dir, &dir);
    VECScale(&dir, &dir, M736MoveSpeed(work, dist2));
    M736ModelPosGet(M736PlayerMdl(work), &pos);
    pos.x -= 0.125f * dir.x;
    pos.y = 0.0f;
    pos.z -= 0.125f * dir.z;
    Hu3DModelPosSetV(M736PlayerMdl(work), &pos);
}

static void M736PlayerWalkIn(OMOBJ *obj)
{
    M736_PLAYERWORK *work = obj->data;

    work->timer++;
    if (work->timer >= 60) {
        if (work->timer == 60 && work->motNo != 1) {
            work->motNo = 1;
            CharMotionShiftSet(work->charNo, M736PlayerMot(work, 1), 0.0f, 1.0f, HU3D_MOTATTR_LOOP);
        }
        M736PlayerWalkInMove(obj);
    }
    if (work->timer == 260 && work->motNo != 0) {
        work->motNo = 0;
        CharMotionShiftSet(work->charNo, M736PlayerMot(work, 0), 0.0f, 5.0f, HU3D_MOTATTR_LOOP);
    }
    if (MgSeqModeGet() == 5) {
        work->timer = 0;
        M736ObjFuncSet(obj, M736PlayerReady);
    }
}

static void M736PlayerReady(OMOBJ *obj)
{
    if (MgSeqModeGet() == 5) {
        M736ObjFuncSet(obj, M736PlayerPlay);
    }
}

static void M736PlayerPlay(OMOBJ *obj)
{
    M736_PLAYERWORK *work = obj->data;
    Vec pos;
    f32 stkX;
    f32 stkY;
    s16 motNo;

    work->timer++;
    work->moveF = 0;
    work->velZ = 0.0f;
    work->velX = 0.0f;
    if (work->comF != 0) {
        M736ComMove(obj);
    } else {
        stkX = Mp7PadStkXf(work->padNo);
        stkY = Mp7PadStkYf(work->padNo);
        M736ModelPosGet(M736PlayerMdl(work), &pos);
        pos.x += 10.0f * stkX;
        pos.y = 0.0f;
        pos.z -= 10.0f * stkY;
        Hu3DModelPosSetV(M736PlayerMdl(work), &pos);
        work->velX = 10.0f * stkX;
        work->velZ = 10.0f * -stkY;
        work->pos = pos;
        if (stkX != 0.0f || stkY != 0.0f) {
            work->moveF = 1;
        }
    }
    if (work->moveF == 0) {
        motNo = 0;
        work->motSpeed = 1.0f;
    } else {
        motNo = 1;
        work->motSpeed = 1.5f;
    }
    if (work->motNo != motNo) {
        work->motNo = motNo;
        CharMotionShiftSet(work->charNo, M736PlayerMot(work, motNo), 0.0f, 5.0f, HU3D_MOTATTR_LOOP);
    }
    CharMotionSpeedSet(work->charNo, work->motSpeed);
    Hu3DMotionSpeedSet(M736PlayerMdl(work), work->motSpeed);
    if (MgSeqModeGet() == 6) {
        if (work->motNo != 0) {
            work->motNo = 0;
            CharMotionShiftSet(work->charNo, M736PlayerMot(work, 0), 0.0f, 1.0f, HU3D_MOTATTR_NONE);
        }
        M736ObjFuncSet(obj, M736PlayerStop);
    }
}

static void M736PlayerStop(OMOBJ *obj)
{
    M736_PLAYERWORK *work = obj->data;
    Vec rot;

    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        if (m736Winner != -1) {
            M736ObjFuncSet(obj, M736PlayerWinWalk);
            return;
        }
        Mp7ModelRotGet(M736PlayerMdl(work), &rot);
        work->rotY = rot.y;
        M736ObjFuncSet(obj, M736PlayerTurn);
    }
}

static void M736PlayerPadPosGet(M736_PLAYERWORK *work, Vec *pos)
{
    if (work->slot == 0 || work->slot == 2) {
        Hu3DModelObjPosGet(m736Stage->obj->mdlId[4], "null1", pos);
    } else {
        Hu3DModelObjPosGet(m736Stage->obj->mdlId[4], "null2", pos);
    }
}

static void M736PlayerWinWalk(OMOBJ *obj)
{
    M736_PLAYERWORK *work = obj->data;
    Vec pos;

    if (work->timer >= 60) {
        M736PlayerPadPosGet(work, &pos);
        Hu3DModelPosSetV(M736PlayerMdl(work), &pos);
    }
    work->timer++;
    if (work->timer == 60) {
        if (work->winF != 0) {
            Hu3DModelCameraSet(M736PlayerMdl(work), 1);
            Hu3DModelPosSetV(M736PlayerMdl(work), &m736PlayerWinPos[work->slot]);
        } else {
            Hu3DModelCameraSet(M736PlayerMdl(work), 2);
        }
        Hu3DModelRotSet(M736PlayerMdl(work), 0.0f, 0.0f, 0.0f);
        if (work->motNo != 2) {
            work->motNo = 2;
            CharMotionShiftSet(work->charNo, M736PlayerMot(work, 2), 0.0f, 1.0f, HU3D_MOTATTR_NONE);
        }
    }
    if (MgSeqModeGet() == 8) {
        M736ObjFuncSet(obj, M736PlayerResult);
    }
}

static void M736PlayerTurn(OMOBJ *obj)
{
    M736_PLAYERWORK *work = obj->data;

    work->timer++;
    if (work->timer == 60 && work->motNo != 2) {
        work->motNo = 2;
        CharMotionShiftSet(work->charNo, M736PlayerMot(work, 2), 0.0f, 5.0f, HU3D_MOTATTR_LOOP);
    }
    if (work->timer <= 90) {
        Hu3DModelRotSet(M736PlayerMdl(work), 0.0f, (work->rotY * (f32)(90 - work->timer)) / 30.0f, 0.0f);
    }
    if (MgSeqModeGet() == 8) {
        M736ObjFuncSet(obj, M736PlayerResult);
    }
}

static void M736PlayerResult(OMOBJ *obj)
{
    M736_PLAYERWORK *work = obj->data;
    Vec pos;

    if (m736Winner != -1) {
        M736PlayerPadPosGet(work, &pos);
        Hu3DModelPosSetV(M736PlayerMdl(work), &pos);
    }
    if (work->winF != 0) {
        if (work->motNo != 3) {
            work->motNo = 3;
            CharMotionShiftSet(work->charNo, M736PlayerMot(work, 3), 0.0f, 4.0f, HU3D_MOTATTR_NONE);
        }
    } else if (work->motNo != 4) {
        work->motNo = 4;
        CharMotionShiftSet(work->charNo, M736PlayerMot(work, 4), 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    }
}

/* ------------------------------------------------------------------ */
/* COM                                                                 */

static const s32 m736ComWaitCom[4] = { 60, 42, 34, 16 };
static const s32 m736ComWaitHuman[4] = { 80, 60, 40, 10 };

static void M736ComMove(OMOBJ *obj)
{
    M736_PLAYERWORK *work = obj->data;
    M736_PLAYERWORK *partner;
    M736_WAYPOINT *wp;
    Vec pos;
    Vec target;
    Vec dir;
    Vec moved;
    f32 dist2;
    s16 flags;
    s16 *cond;
    s16 pick;
    BOOL arrived = TRUE;
    BOOL move;

    partner = m736Player[m736Partner[work->slot]];
    if (partner->comF != 0 && work->wait > 0) {
        work->wait--;
        return;
    }
    M736ModelPosGet(M736PlayerMdl(work), &pos);
    pos.y = 0.0f;
    if (work->target == -1 || (work->lastTarget == partner->target && partner->comF != 0)) {
        return;
    }
    wp = &m736Waypoint[work->target];
    M736WaypointGet(work, work->side, &target);
    VECSubtract(&pos, &target, &dir);
    dist2 = VECSquareMag(&dir);
    if (work->side == 0 || work->side == 2) {
        if (wp->rangeAx > 0 && (pos.x < target.x - wp->rangeAx || pos.x > target.x + wp->rangeAx)) {
            arrived = FALSE;
        }
        if (arrived && wp->rangeAz > 0 && (pos.z < target.z - wp->rangeAz || pos.z > target.z + wp->rangeAz)) {
            arrived = FALSE;
        }
    } else {
        if (wp->rangeBx > 0 && (pos.x < target.x - wp->rangeBx || pos.x > target.x + wp->rangeBx)) {
            arrived = FALSE;
        }
        if (arrived && wp->rangeBz > 0 && (pos.z < target.z - wp->rangeBz || pos.z > target.z + wp->rangeBz)) {
            arrived = FALSE;
        }
    }
    if (arrived && ((partner->comF != 0 && dist2 > 256.0f) || (partner->comF == 0 && dist2 > 40000.0f))) {
        arrived = FALSE;
    }
    if (arrived) {
        work->wait = wp->wait;
        if (work->wait <= 0) {
            if (partner->comF != 0) {
                work->wait = m736ComWaitCom[work->dif] + (frandmod(4) + 1);
            } else {
                work->wait = m736ComWaitHuman[work->dif] + (frandmod(4) + 1);
            }
        } else {
            switch (work->dif) {
                case 0:
                    work->wait = 3;
                    break;
                case 1:
                    work->wait = 2;
                    break;
                case 2:
                    work->wait = 1;
                    break;
                default:
                    work->wait = 0;
                    break;
            }
        }
        work->lastTarget = work->target;
        if (work->pathIdx == -1) {
            work->branch = m736Path[work->path].branch;
            if (work->branch == -1) {
                work->target = -1;
                return;
            }
            pick = m736Branch[work->branch].pick[work->team];
            if (pick != -1) {
                work->path = m736Branch[work->branch].next[pick];
            } else {
                work->path = m736Branch[work->branch].id;
            }
            work->pathIdx = 0;
            work->target = m736Path[work->path].pts[0];
        } else {
            work->pathIdx++;
            if (work->pathIdx >= 4 || m736Path[work->path].pts[work->pathIdx] == -1) {
                work->target = m736Path[work->path].last;
                work->pathIdx = -1;
            } else {
                work->target = m736Path[work->path].pts[work->pathIdx];
            }
        }
        return;
    }
    move = TRUE;
    if (partner->comF == 0) {
        /* human partner: wait until the partner is where the waypoint asks */
        if (work->side & 1) {
            flags = wp->condFlagB;
            cond = wp->condB;
        } else {
            flags = wp->condFlagA;
            cond = wp->condA;
        }
        if (((flags & 1) && cond[0] > partner->curPos.x) || ((flags & 2) && cond[1] < partner->curPos.x)
            || ((flags & 4) && cond[2] > partner->curPos.z) || ((flags & 8) && cond[3] < partner->curPos.z)) {
            move = FALSE;
        }
        if (move == FALSE) {
            return;
        }
        if (work->wait > 0) {
            work->wait--;
            return;
        }
    }
    VECSubtract(&pos, &work->lastPos, &moved);
    moved.y = 0.0f;
    if (VECSquareMag(&moved) < 4.0f) {
        work->stuck++;
        if (work->stuck > 4) {
            work->wait = 12;
            return;
        }
    } else {
        work->lastPos = pos;
        work->stuck = 0;
    }
    VECNormalize(&dir, &dir);
    VECScale(&dir, &dir, M736MoveSpeed(work, dist2));
    M736ModelPosGet(M736PlayerMdl(work), &pos);
    pos.x -= dir.x * 0.125f;
    pos.y = 0.0f;
    pos.z -= dir.z * 0.125f;
    Hu3DModelPosSetV(M736PlayerMdl(work), &pos);
    work->velX = -dir.x * 0.125f;
    work->velZ = -dir.z * 0.125f;
    work->pos = pos;
    if (dir.x != 0.0f || dir.z != 0.0f) {
        work->moveF = 1;
    }
}

/* ------------------------------------------------------------------ */
/* battery                                                             */

/* place the battery between the two carriers; posA/posB are pulled in to
   the grip length, endA/endB get the battery's ends */
static void M736TeamPlace(M736_TEAMWORK *work, Vec *posA, Vec *posB, Vec *endA, Vec *endB, s32 initF)
{
    f32 cx;
    f32 cz;
    f32 cy;
    f32 angle;
    f32 dx;
    f32 dz;
    s32 i;

    cx = (posA->x + posB->x) * 0.5f;
    cz = (posA->z + posB->z) * 0.5f;
    cy = 0.0f;
    work->center.x = cx;
    work->center.y = cy;
    work->center.z = cz;
    angle = atan2(posA->z - posB->z, posA->x - posB->x);
    work->angle = angle;
    dx = 270.0 * cos(angle);
    posA->x = cx + dx;
    posB->x = cx - dx;
    dz = 270.0 * sin(angle);
    posA->z = cz + dz;
    posB->z = cz - dz;
    dx = 296.0 * cos(angle);
    endA->x = cx + dx;
    endB->x = cx - dx;
    dz = 296.0 * sin(angle);
    endA->z = cz + dz;
    endB->z = cz - dz;
    work->endA = *endA;
    work->endB = *endB;
    if (initF == 0) {
        for (i = 0; i < 16; i++) {
            dx = ((296.0f * (f32)(i + 1)) / 17.0f) * cos(angle);
            work->ptA[i].x = cx + dx;
            work->ptB[i].x = cx - dx;
            dz = ((296.0f * (f32)(i + 1)) / 17.0f) * sin(angle);
            work->ptA[i].z = cz + dz;
            work->ptB[i].z = cz - dz;
        }
    }
    work->rotY = 90.0 + (180.0 * (-angle / M_PI));
    Hu3DModelPosSet(work->mdlId, cx, cy, cz);
}

static void M736TeamSetup(M736_TEAMWORK *work);
static void M736TeamPlay(OMOBJ *obj);
static void M736TeamEnd(OMOBJ *obj);

static void M736TeamInit(OMOBJ *obj)
{
    M736_TEAMWORK *work = obj->data;
    Vec posA;
    Vec posB;
    Vec endA;
    Vec endB;
    u16 camBit;
    s16 picks;
    s16 total;
    s16 roll;
    s16 wrap;
    s16 i;
    s16 j;
    s16 weight;

    work->mdlId = Hu3DModelCreateFile(m736BatteryMdlTbl[work->team]);
    work->hitRun = 0;
    Hu3DModelShadowSet(work->mdlId);
    if (work->team == 0) {
        camBit = 1;
    } else {
        camBit = 2;
    }
    Hu3DModelCameraSet(work->mdlId, camBit);
    posA = m736PlayerGrab[m736Player[work->player[0]]->slot];
    posB = m736PlayerGrab[m736Player[work->player[1]]->slot];
    M736TeamPlace(work, &posA, &posB, &endA, &endB, 1);
    /* two COM carriers: pick the route through each weighted fork */
    if (m736Player[work->player[0]]->comF != 0 && m736Player[work->player[1]]->comF != 0) {
        picks = (6 - m736Player[work->player[0]]->dif) - m736Player[work->player[1]]->dif;
        total = 0;
        for (i = 0; i < (s16)(sizeof(m736Branch) / sizeof(m736Branch[0])); i++) {
            total += m736Branch[i].weight;
        }
        for (j = 0; j < picks; j++) {
            roll = frandmod(total);
            wrap = 0;
            i = 0;
            while (wrap < 2) {
                weight = m736Branch[i].weight;
                if (weight > 0) {
                    if (roll >= weight) {
                        roll -= weight;
                        i++;
                        continue;
                    }
                    if (m736Branch[i].pick[work->team] == -1) {
                        m736Branch[i].pick[work->team] = roll;
                        break;
                    }
                    roll++;
                    continue;
                }
                i++;
                if (i == (s16)(sizeof(m736Branch) / sizeof(m736Branch[0]))) {
                    i = 0;
                    wrap++;
                }
            }
        }
    }
    M736ObjFuncSet(obj, M736TeamPlay);
}

/* ------------------------------------------------------------------ */
/* battery collision                                                   */

#define M736_POLY_NORMAL(poly) (((HSFFACE *)(poly).obj->mesh.face->data)[(poly).triNo].nbt)

static f32 M736XZDist(Vec *a, f32 x, f32 z)
{
    f32 dx = a->x - x;
    f32 dz = a->z - z;
    f32 d2 = (dx * dx) + (dz * dz);

    if (d2 > 0.0f) {
        return sqrtf(d2);
    }
    return d2;
}

/* MP7's weight curve: how much of a hit at fraction t along the battery
   goes to the near carrier (near) and the far one (far) */
static void M736Weight(f32 t, f32 *near, f32 *far)
{
    if (t < 0.25f) {
        *near = 1.0f + ((2.0f * t) / 3.0f);
        *far = 2.0f * t;
    } else if (t < 0.5f) {
        *near = 1.3333334f - ((2.0f * t) / 3.0f);
        *far = 2.0f * t;
    } else if (t < 0.75f) {
        *near = 2.0f - (2.0f * t);
        *far = 0.6666667f + ((2.0f * t) / 3.0f);
    } else {
        *near = 2.0f - (2.0f * t);
        *far = 1.6666666f - ((2.0f * t) / 3.0f);
    }
}

static void M736PushAdd(M736_TEAMWORK *work, s16 a, s16 b, s32 *hit, Vec *n, BOOL useA, f32 wA, BOOL useB, f32 wB)
{
    M736_PLAYERWORK *pA = m736Player[a];
    M736_PLAYERWORK *pB = m736Player[b];

    if (*hit == 0) {
        pA->pushX = 0.0f;
        pA->pushZ = 0.0f;
        pB->pushX = 0.0f;
        pB->pushZ = 0.0f;
    }
    if (useA) {
        work->pushAX += 3.0f * (n->x * wA);
        work->pushAZ += 3.0f * (n->z * wA);
        pA->pushX += n->x * wA;
        pA->pushZ += n->z * wA;
        pA->pushTime = 2;
    }
    if (useB) {
        work->pushBX += 3.0f * (n->x * wB);
        work->pushBZ += 3.0f * (n->z * wB);
        pB->pushX += n->x * wB;
        pB->pushZ += n->z * wB;
        pB->pushTime = 2;
    }
    work->hitNum++;
    *hit = 1;
}

static BOOL M736Ray(M736_TEAMWORK *work, Vec *from, Vec *to, MGACTOR_COLMAP_POLY *poly)
{
    from->y = M736_COL_Y;
    to->y = M736_COL_Y;
    return MgActorColMapPolyGet(from, to, (work->team == 0) ? 3 : 4, poly) == TRUE;
}

/* ray along the battery's edge, offset sideways by (dx, dz) */
static s32 M736ColEdge(M736_TEAMWORK *work, s16 a, s16 b, s32 hit, Vec *p0, Vec *p1, s32 flip, f32 dx, f32 dz)
{
    MGACTOR_COLMAP_POLY poly;
    Vec from;
    Vec to;
    Vec n;
    f32 d0;
    f32 d1;
    f32 wA;
    f32 wB;

    from.x = p0->x + dx;
    from.z = p0->z + dz;
    to.x = p1->x + dx;
    to.z = p1->z + dz;
    if (M736Ray(work, &from, &to, &poly)) {
        n = M736_POLY_NORMAL(poly);
        d0 = M736XZDist(&poly.pos, from.x, from.z);
        d1 = M736XZDist(&poly.pos, to.x, to.z);
        if (flip == 0) {
            M736Weight(d0 / (d0 + d1), &wA, &wB);
        } else {
            M736Weight(d1 / (d0 + d1), &wB, &wA);
        }
        M736PushAdd(work, a, b, &hit, &n, TRUE, wA, TRUE, wB);
    }
    return hit;
}

/* short ray across one end of the battery */
static s32 M736ColSide(M736_TEAMWORK *work, s16 a, s16 b, s32 hit, Vec *p, s32 side, f32 dx, f32 dz)
{
    MGACTOR_COLMAP_POLY poly;
    Vec from;
    Vec to;
    Vec n;

    from.x = p->x + dx;
    from.z = p->z + dz;
    to.x = p->x - dx;
    to.z = p->z - dz;
    if (M736Ray(work, &from, &to, &poly)) {
        n = M736_POLY_NORMAL(poly);
        M736PushAdd(work, a, b, &hit, &n, side == 0, 1.0f, side != 0, 1.0f);
    }
    return hit;
}

/* short ray across the battery at point k of 17 from the middle */
static s32 M736ColMid(M736_TEAMWORK *work, s16 a, s16 b, s32 hit, Vec *p, s32 k, f32 dx, f32 dz)
{
    MGACTOR_COLMAP_POLY poly;
    Vec from;
    Vec to;
    Vec n;
    f32 t;
    f32 u;
    f32 wA;
    f32 wB;

    from.x = p->x + dx;
    from.z = p->z + dz;
    to.x = p->x - dx;
    to.z = p->z - dz;
    if (M736Ray(work, &from, &to, &poly)) {
        n = M736_POLY_NORMAL(poly);
        t = (f32)((17 - k) / 17); /* integer division, as in MP7 */
        u = 1.0f - t;
        if (k >= 0) {
            M736Weight(t / (t + u), &wA, &wB);
        } else {
            M736Weight(u / (t + u), &wB, &wA);
        }
        M736PushAdd(work, a, b, &hit, &n, TRUE, wA, TRUE, wB);
    }
    return hit;
}

/* rays from the battery's end to the carrier's hands, both directions */
static s32 M736ColArm(M736_TEAMWORK *work, s16 a, s16 b, s32 hit, Vec *end, Vec *hand, s32 side, f32 dx, f32 dz)
{
    MGACTOR_COLMAP_POLY poly;
    Vec from;
    Vec to;
    Vec n;

    from.x = end->x + dx;
    from.z = end->z + dz;
    to.x = hand->x;
    to.z = hand->z;
    if (M736Ray(work, &from, &to, &poly)) {
        n = M736_POLY_NORMAL(poly);
        M736PushAdd(work, a, b, &hit, &n, side == 0, 1.0f, side != 0, 1.0f);
    }
    from.x = end->x + dx;
    from.z = end->z + dz;
    to.x = hand->x;
    to.z = hand->z;
    if (M736Ray(work, &to, &from, &poly)) {
        n = M736_POLY_NORMAL(poly);
        M736PushAdd(work, a, b, &hit, &n, side == 0, 1.0f, side != 0, 1.0f);
    }
    return hit;
}

/* a human and a COM in one team: when the battery crosses a shortcut box,
   point the COM at the matching route */
static void M736ShortcutCheck(M736_TEAMWORK *work, Vec *posA, Vec *posB)
{
    M736_SHORTCUT *sc;
    M736_PLAYERWORK *pA = m736Player[work->player[0]];
    M736_PLAYERWORK *pB = m736Player[work->player[1]];
    s32 found;
    s32 i;

    for (i = 0; i < 7; i++) {
        sc = &m736Shortcut[i];
        found = 0;
        switch (sc->type) {
            case 0:
            case 2:
                if (posA->x > sc->x0 && posA->z < sc->z0 && posB->x < sc->x1 && posB->z > sc->z1) {
                    pA->side = (sc->type == 0) ? 1 : 0;
                    pB->side = (sc->type == 0) ? 0 : 1;
                    found = 1;
                }
                if (posB->x > sc->x0 && posB->z < sc->z0 && posA->x < sc->x1 && posA->z > sc->z1) {
                    pA->side = (sc->type == 0) ? 0 : 1;
                    pB->side = (sc->type == 0) ? 1 : 0;
                    found = 2;
                }
                break;
            case 1:
            case 3:
                if (posA->x < sc->x0 && posA->z < sc->z0 && posB->x > sc->x1 && posB->z > sc->z1) {
                    pA->side = (sc->type == 1) ? 1 : 0;
                    pB->side = (sc->type == 1) ? 0 : 1;
                    found = 1;
                }
                if (posB->x < sc->x0 && posB->z < sc->z0 && posA->x > sc->x1 && posA->z > sc->z1) {
                    pA->side = (sc->type == 1) ? 0 : 1;
                    pB->side = (sc->type == 1) ? 1 : 0;
                    found = 2;
                }
                break;
        }
        if (found != 0) {
            pA->branch = pB->branch = sc->branch;
            pA->target = pB->target = sc->target;
            pA->path = pB->path = sc->path;
            pA->pathIdx = pB->pathIdx = sc->pathIdx;
            pA->lastTarget = pB->lastTarget = -1;
        }
    }
}

/* ------------------------------------------------------------------ */
/* battery per frame                                                   */

static void M736TeamPlay(OMOBJ *obj)
{
    M736_TEAMWORK *work = obj->data;
    M736_PLAYERWORK *pA;
    M736_PLAYERWORK *pB;
    Vec posA;
    Vec posB;
    Vec endA;
    Vec endB;
    Vec ptA;
    Vec ptB;
    f32 bx;
    f32 bz;
    f32 s;
    f32 c;
    s32 hit;
    s32 i;
    s16 a;
    s16 b;

    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M736ObjFuncSet(obj, M736TeamEnd);
        return;
    }
    a = work->player[0];
    b = work->player[1];
    pA = m736Player[a];
    pB = m736Player[b];
    M736ModelPosGet(M736PlayerMdl(pA), &posA);
    M736ModelPosGet(M736PlayerMdl(pB), &posB);
    if ((pA->comF != 0 && pB->comF == 0) || (pA->comF == 0 && pB->comF != 0)) {
        M736ShortcutCheck(work, &posA, &posB);
    }
    /* each carrier drags the other a little */
    bx = posB.x - (0.1f * (posA.x - pA->curPos.x));
    bz = posB.z - (0.1f * (posA.z - pA->curPos.z));
    posA.x -= 0.1f * (posB.x - pB->curPos.x);
    posA.z -= 0.1f * (posB.z - pB->curPos.z);
    posB.x = bx;
    posB.z = bz;
    if (pA->pushTime != 0) {
        pA->pushTime--;
        posA.x += pA->pushX;
        posA.z += pA->pushZ;
    } else {
        pA->pushX = 0.0f;
        pA->pushZ = 0.0f;
    }
    if (pB->pushTime != 0) {
        pB->pushTime--;
        posB.x += pB->pushX;
        posB.z += pB->pushZ;
    } else {
        pB->pushX = 0.0f;
        pB->pushZ = 0.0f;
    }
    if (MgSeqModeGet() == 5) {
        if (posA.z > 3560.0f) {
            posA.z = 3560.0f;
        }
        if (posB.z > 3560.0f) {
            posB.z = 3560.0f;
        }
    }
    M736TeamPlace(work, &posA, &posB, &endA, &endB, 0);
    work->hitNum = 0;
    work->pushBZ = 0.0f;
    work->pushAZ = 0.0f;
    work->pushBX = 0.0f;
    work->pushAX = 0.0f;

    s = 58.0 * sin(work->angle);
    c = 58.0 * cos(work->angle);
    hit = M736ColEdge(work, a, b, 0, &endA, &endB, 0, -s, c);
    hit = M736ColEdge(work, a, b, hit, &endB, &endA, 1, s, -c);
    hit = M736ColEdge(work, a, b, hit, &endB, &endA, 1, -s, c);
    hit = M736ColEdge(work, a, b, hit, &endA, &endB, 0, s, -c);
    hit = M736ColSide(work, a, b, hit, &endA, 0, s, -c);
    hit = M736ColSide(work, a, b, hit, &endB, 1, -s, c);
    hit = M736ColSide(work, a, b, hit, &endA, 0, -s, c);
    hit = M736ColSide(work, a, b, hit, &endB, 1, s, -c);
    hit = M736ColMid(work, a, b, hit, &work->center, 0, s, -c);
    hit = M736ColMid(work, a, b, hit, &work->center, 0, -s, c);
    hit = M736ColArm(work, a, b, hit, &endA, &posA, 0, s, -c);
    hit = M736ColArm(work, a, b, hit, &endB, &posB, 1, -s, c);
    hit = M736ColArm(work, a, b, hit, &endA, &posA, 0, -s, c);
    hit = M736ColArm(work, a, b, hit, &endB, &posB, 1, s, -c);
    s = 46.4f * sin(work->angle);
    c = 46.4f * cos(work->angle);
    hit = M736ColEdge(work, a, b, hit, &endA, &endB, 0, -s, c);
    hit = M736ColEdge(work, a, b, hit, &endB, &endA, 1, s, -c);
    hit = M736ColEdge(work, a, b, hit, &endB, &endA, 1, -s, c);
    hit = M736ColEdge(work, a, b, hit, &endA, &endB, 0, s, -c);
    s = 58.0 * sin(work->angle);
    c = 58.0 * cos(work->angle);
    for (i = 0; i < 16; i++) {
        ptA = work->ptA[i];
        ptB = work->ptB[i];
        hit = M736ColMid(work, a, b, hit, &ptA, i + 1, s, -c);
        hit = M736ColMid(work, a, b, hit, &ptB, -(i + 1), -s, c);
        hit = M736ColMid(work, a, b, hit, &ptA, i + 1, -s, c);
        hit = M736ColMid(work, a, b, hit, &ptB, -(i + 1), s, -c);
    }
    if (hit == 1) {
        work->hitRun++;
        posA.x = pA->curPos.x + ((posA.x - pA->curPos.x) / (1.0f + (f32)work->hitRun));
        posA.z = pA->curPos.z + ((posA.z - pA->curPos.z) / (1.0f + (f32)work->hitRun));
        posB.x = pB->curPos.x + ((posB.x - pB->curPos.x) / (1.0f + (f32)work->hitRun));
        posB.z = pB->curPos.z + ((posB.z - pB->curPos.z) / (1.0f + (f32)work->hitRun));
        posA.x += work->pushAX / (f32)work->hitNum;
        posA.z += work->pushAZ / (f32)work->hitNum;
        posB.x += work->pushBX / (f32)work->hitNum;
        posB.z += work->pushBZ / (f32)work->hitNum;
        M736TeamPlace(work, &posA, &posB, &endA, &endB, 1);
    } else {
        work->hitRun = 0;
    }
    Hu3DModelPosSetV(M736PlayerMdl(pA), &posA);
    Hu3DModelPosSetV(M736PlayerMdl(pB), &posB);
    pA->curPos = posA;
    pB->curPos = posB;
    work->oldEndA = work->endA;
    work->oldEndB = work->endB;
    work->oldAngle = work->angle;
    work->oldRotY = work->rotY;
    work->timer++;
}

static void M736TeamEnd(OMOBJ *obj)
{
    M736_TEAMWORK *work = obj->data;
    Vec pos;

    work->timer++;
    if (work->timer == 60 && m736Winner != -1) {
        Hu3DModelAttrSet(work->mdlId, HU3D_ATTR_DISPOFF);
        M736ObjFuncSet(obj, NULL);
        return;
    }
    if (work->timer > 60 && m736Winner == -1) {
        M736ModelPosGet(work->mdlId, &pos);
        if (pos.y > -65.0f) {
            pos.y -= 5.0f;
            Hu3DModelPosSetV(work->mdlId, &pos);
        }
    }
}

/* carriers face along the battery */
static void M736TeamRotUpdate(void)
{
    s32 i;

    if ((MgSeqModeGet() != 7 || MgSeqFrameNoGet() < 60) && MgSeqModeGet() >= 2 && MgSeqModeGet() <= 7
        && (MgSeqModeGet() != 2 || MgSeqFrameNoGet() >= 3)) {
        for (i = 0; i < 2; i++) {
            Hu3DModelRotSet(M736PlayerMdl(m736Player[m736Team[i]->player[0]]), 0.0f, 180.0f + m736Team[i]->rotY, 0.0f);
            Hu3DModelRotSet(M736PlayerMdl(m736Player[m736Team[i]->player[1]]), 0.0f, m736Team[i]->rotY, 0.0f);
        }
        for (i = 0; i < 2; i++) {
            Hu3DModelRotSet(m736Team[i]->mdlId, 0.0f, m736Team[i]->rotY - 90.0f, 0.0f);
        }
    }
}
