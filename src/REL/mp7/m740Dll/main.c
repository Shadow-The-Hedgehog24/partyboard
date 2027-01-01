/*
 * Hop-O-Matic 4000 (Mario Party 7, m740) ported to Mario Party 4.
 *
 * 2 vs 2: each team rides a four-legged walking machine. A button appears
 * over one rider at a time; pressing it lifts one leg. Four correct presses
 * make the machine take a big step forward. A wrong button freezes that
 * rider for a second. First machine past the finish wins.
 *
 * Rewritten by hand from MP7's m740dll.rel (USA). Logic, numbers and tables
 * are MP7's; names are ours. Built on the shared MP7 minigame base
 * (mp7-minigames/SHARED.md): MP5-style actman, seqman, mgtimer.
 *
 * The world exists twice, once per camera: camera 1 (bit 1) shows team 0,
 * camera 2 (bit 2) shows team 1, both machines walk the same track.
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

#define M740_DATA(n) DATA_MAKE_NUM(DATADIR_M740, (n))

/* stage: base + 14 pieces placed on the base's nulls */
static const s32 m740StageMdlTbl[15] = {
    M740_DATA(0), M740_DATA(10), M740_DATA(14), M740_DATA(11), M740_DATA(12),
    M740_DATA(13), M740_DATA(1), M740_DATA(2), M740_DATA(3), M740_DATA(4),
    M740_DATA(5), M740_DATA(6), M740_DATA(7), M740_DATA(8), M740_DATA(9)
};

/* machine: body + 4 legs, per team */
static const s32 m740MachineMdlTbl[2][5] = {
    { M740_DATA(20), M740_DATA(21), M740_DATA(22), M740_DATA(23), M740_DATA(24) },
    { M740_DATA(15), M740_DATA(16), M740_DATA(17), M740_DATA(18), M740_DATA(19) }
};

/* six motions per machine part:
   0 idle, 1 leg lift, 2 intro step, 3 big step, 4 stand, 5 leg down */
static const s32 m740MachineMotTbl[5][6] = {
    { M740_DATA(35), M740_DATA(36), M740_DATA(37), M740_DATA(38), M740_DATA(39), M740_DATA(40) },
    { M740_DATA(41), M740_DATA(42), M740_DATA(43), M740_DATA(44), M740_DATA(45), M740_DATA(46) },
    { M740_DATA(47), M740_DATA(48), M740_DATA(49), M740_DATA(50), M740_DATA(51), M740_DATA(52) },
    { M740_DATA(53), M740_DATA(54), M740_DATA(55), M740_DATA(56), M740_DATA(57), M740_DATA(58) },
    { M740_DATA(59), M740_DATA(60), M740_DATA(61), M740_DATA(62), M740_DATA(63), M740_DATA(64) }
};
#define M740_MOT_IDLE 0
#define M740_MOT_LIFT 1
#define M740_MOT_INTRO 2
#define M740_MOT_STEP 3
#define M740_MOT_STAND 4
#define M740_MOT_DOWN 5

static const s32 m740ConfettiMdlTbl[10] = {
    M740_DATA(25), M740_DATA(26), M740_DATA(27), M740_DATA(28), M740_DATA(29),
    M740_DATA(30), M740_DATA(31), M740_DATA(32), M740_DATA(33), M740_DATA(34)
};

/* button sprites: [button * 2] up, [button * 2 + 1] pressed */
static const s32 m740BtnSprTbl[12] = {
    M740_DATA(0x45), M740_DATA(0x46), M740_DATA(0x47), M740_DATA(0x48),
    M740_DATA(0x49), M740_DATA(0x4A), M740_DATA(0x4B), M740_DATA(0x4C),
    M740_DATA(0x4D), M740_DATA(0x4E), M740_DATA(0x4F), M740_DATA(0x50)
};
/* speech-bubble marks: [side * 2] up, [side * 2 + 1] pressed */
static const s32 m740MarkSprTbl[4] = {
    M740_DATA(0x41), M740_DATA(0x42), M740_DATA(0x43), M740_DATA(0x44)
};
#define M740_SPR_MISS M740_DATA(0x51)
#define M740_DATA_SPECTATOR M740_DATA(0x52)
#define M740_MOT_SPECTATOR M740_DATA(0x53)
#define M740_DATA_WALKER M740_DATA(0x54)
#define M740_MOT_WALKER M740_DATA(0x55)
#define M740_MOT_CHEER M740_DATA(0x56)
#define M740_DATA_SHADOW M740_DATA(0x57)
#define M740_ANM_DUST M740_DATA(0x58)

/* character motions (MP7 numbers, mapped by the base): ride, idle, win, lose */
static unsigned int m740CharMotTbl[5] = {
    MP7_MARIO(0x9B), MP7_MARIOMOT(0), MP7_MARIOMOT(6), MP7_MARIO(0x31), 0
};

#define M740_STREAM_BGM 0x3D
#define M740_SE_AMBIENT0 0x62B
#define M740_SE_AMBIENT1 0x62C
#define M740_SE_STEP0 0x62D
#define M740_SE_STEP1 0x62E
#define M740_SE_BIGSTEP0 0x62F
#define M740_SE_BIGSTEP1 0x630
#define M740_SE_RIGHT0 0x631
#define M740_SE_RIGHT1 0x632
#define M740_SE_WRONG0 0x633
#define M740_SE_WRONG1 0x634
#define M740_SE_LAND0 0x635
#define M740_SE_LAND1 0x636

#define M740_RECORD_NO 6
#define M740_TIME_MAX 18000 /* frames, as in MP7 */
#define M740_FINISH_Z -4400.0f
#define M740_START_Z 5800.0f
#define M740_INTRO_STEP 538.29f /* distance of the intro step */
#define M740_BIG_STEP 1614.8699f /* distance of one big step */

/* MP4's practice flag (MP7 checks its own 0x10010) */
#define M740_PRACTICE() _CheckFlag(FLAG_ID_MAKE(1, 12))

#define M740_STAGE_MDL_NUM 0x73
#define M740_VIS_NUM 51
#define M740_SPRGRP_NUM 4
#define M740_CONFETTI_NUM 150

/* ------------------------------------------------------------------ */
/* types                                                               */

typedef struct {
    /* 0x00 */ MGPLAYER *player;
    /* 0x04 */ s16 winF;
    /* 0x06 */ s16 playerNo;
    /* 0x08 */ s16 slot; /* 0-1 team 0, 2-3 team 1 */
    /* 0x0A */ s16 team;
    /* 0x0C */ s16 charNo;
    /* 0x0E */ s16 padNo;
    /* 0x10 */ s32 motNo;
    /* 0x14 */ s32 timer;
    /* 0x18 */ s32 freeze; /* frames left after a wrong button */
    /* 0x20 */ s16 comF;
    /* 0x22 */ s16 dif;
    /* 0x24 */ s16 comWait;
    /* 0x28 */ s32 comBtn;
} M740_PLAYERWORK;

typedef struct {
    /* 0x00 */ s16 team;
    /* 0x02 */ s16 player[2];
    /* 0x06 */ s16 mdl[5]; /* body, legs 1-4 */
    /* 0x10 */ s16 mot[5][6];
    /* 0x4C */ s32 motNo[5];
    /* 0x62 */ s16 state; /* -1 shuffle, 0-11 three per leg, 12-14 big step */
    /* 0x64 */ s16 legOrder[4];
    /* 0x6C */ s16 btnOrder[4];
    /* 0x74 */ s16 slotOrder[4]; /* which rider gets each button */
    /* 0x7C */ s16 introState; /* 0 walking in, 1 last step, 2 ready */
    /* 0x80 */ f32 motSpeed;
    /* 0x84 */ f32 z;
    /* 0x8C */ s16 bigStep; /* always 1 in MP7 */
    /* 0x8E */ u16 counter;
    /* 0x94 */ s32 timer;
    /* 0x98 */ s16 particle[4];
} M740_MACHINEWORK;

typedef struct {
    /* 0x00 */ Vec pos[2];
    /* 0x18 */ Vec target[2];
    /* 0x30 */ Vec focus[2]; /* point the camera follows (rider / body) */
    /* 0x48 */ f32 camZ[2]; /* camera z, trails focus.z */
    /* 0x50 */ f32 speedScale[2];
    /* 0x58 */ s32 timer;
} M740_CAMWORK;

typedef struct {
    Vec pos;
    f32 velX;
    f32 fall;
    f32 velZ;
    Vec rot;
    f32 tpLvl;
    s16 mdlId;
} M740_CONFETTI;

typedef struct {
    Vec a;
    Vec b;
} M740_CORNER;

typedef struct {
    /* 0x04 */ OMOBJ *obj; /* holds the 0x73 stage models */
    /* 0x08 */ s16 timer;
    /* 0x0A */ s16 spectator[3][2]; /* [stand][camera] */
    /* 0x16 */ s16 spectatorShadow[3][2];
    /* 0x22 */ s16 walker[4][2];
    /* 0x32 */ s16 walkerShadow[4][2];
    /* 0x42 */ s16 walkerDir[4][2]; /* 0 +z, 1 +x, 2 -z, 3 -x */
    /* 0x52 */ s16 walkerTurn[4][2];
    /* 0x62 */ s16 walkerSide[4];
    /* 0x6C */ M740_CORNER corner[4];
    /* 0xD4 */ s16 cheerSpectator[2];
    /* 0xD8 */ s16 cheerSpectatorShadow[2];
    /* 0xDC */ s16 cheerWalker[4];
    /* 0xE0 */ s16 cheerWalkerShadow[4];
} M740_STAGEWORK;

typedef struct {
    /* 0x00 */ s16 grp;
    /* 0x02 */ s16 mode; /* 0 shown, 1 pop in, 2 pressed, 3 miss, 4 hidden */
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 cur; /* member of the shown button */
    /* 0x08 */ f32 scale;
    /* 0x0C */ s16 btn;
} M740_SPRWORK;

typedef struct {
    s32 unk0;
    s32 unk4;
    s16 timer;
} M740_MAINWORK;

/* ------------------------------------------------------------------ */
/* tables (MP7 .data)                                                  */

/* COM: frames between presses {min, max}, and the odds of pressing the
   right button, per difficulty */
static const s16 m740ComWait[4][2] = { { 70, 90 }, { 60, 80 }, { 50, 75 }, { 30, 60 } };
static const f32 m740ComAccuracy[4] = { 0.7f, 0.85f, 2.0f, 2.0f };

/* leg nulls on the machine (legs 1-4), then the dust nulls on legs 1-4 */
static char *m740LegNull[8] = {
    "mashin_move_A-Null3", "mashin_move_A-Null5", "mashin_move_A-Null6", "mashin_move_A-Null4",
    "mashin_move_A-null7", "mashin_move_A-null8", "mashin_move_A-null9", "mashin_move_A-null10"
};
static char *m740SeatNull[2] = { "mashin_move_A-null1", "mashin_move_A-null2" };

/* nulls on the stage base where each piece type sits */
static char *m740Null6[8] = { "null1", "null2", "null3", "null4", "null5", "null6", "null7", "null8" };
static char *m740Null7[3] = { "null11", "null12", "null13" };
static char *m740Null8[4] = { "null16", "null17", "null18", "null20" };
static char *m740Null9[5] = { "null24", "null25", "null26", "null27", "null28" };
static char *m740Null10[3] = { "null29", "null34", "null37" };
static char *m740Null11[3] = { "null30", "null33", "null38" };
static char *m740Null12[4] = { "null31", "null35", "null39", "null43" };
static char *m740Null13[3] = { "null32", "null36", "null40" };
static char *m740Null14[13] = {
    "null29", "null33", "null37", "null30", "null34", "null38", "null31",
    "null35", "null39", "null43", "null32", "null36", "null40"
};
static char *m740CornerNull[4][2] = {
    { "null44", "null45" }, { "null46", "null47" }, { "null48", "null49" }, { "null50", "null51" }
};
static char *m740CheerSpectatorNull[2] = { "null52", "null55" };
static char *m740CheerWalkerNull[4] = { "null53", "null54", "null56", "null57" };
static const f32 m740CheerSpectatorRot[2] = { 10.0f, -10.0f };
static const f32 m740CheerWalkerRot[4] = { 16.0f, 18.0f, -16.0f, -18.0f };

/* each stage piece is shown on a camera while that camera's z is inside
   {hi, lo} */
static const f32 m740VisRange[M740_VIS_NUM][2] = {
    { 7000.0f, -7000.0f }, { 5000.0f, -1500.0f }, { 3000.0f, -7000.0f }, { 3000.0f, -7000.0f },
    { 1000.0f, -7000.0f }, { 7000.0f, 5000.0f }, { 7000.0f, 4000.0f }, { 7000.0f, 2000.0f },
    { 7000.0f, -3000.0f }, { 7000.0f, -4500.0f }, { 4000.0f, -7000.0f }, { -4000.0f, -7000.0f },
    { -4000.0f, -7000.0f }, { 7000.0f, 4500.0f }, { 7000.0f, 3500.0f }, { 7000.0f, -4500.0f },
    { 7000.0f, 4500.0f }, { 7000.0f, 1500.0f }, { 7000.0f, -2000.0f }, { 5500.0f, -4500.0f },
    { 7000.0f, 3000.0f }, { 7000.0f, -1000.0f }, { 7000.0f, -3500.0f }, { 4000.0f, -7000.0f },
    { -4000.0f, -7000.0f }, { 9000.0f, 7000.0f }, { 7000.0f, -3000.0f }, { 7000.0f, -7000.0f },
    { 7000.0f, 4500.0f }, { 7000.0f, -2000.0f }, { -1500.0f, -7000.0f }, { 7000.0f, 4000.0f },
    { 7000.0f, -4500.0f }, { -4000.0f, -7000.0f }, { 4500.0f, 1500.0f }, { 7000.0f, 2500.0f },
    { 7000.0f, -7000.0f }, { -4000.0f, -7000.0f }, { 9000.0f, 7000.0f }, { 7000.0f, -3000.0f },
    { 7000.0f, -7000.0f }, { 7000.0f, 4500.0f }, { 7000.0f, -2000.0f }, { -2500.0f, -7000.0f },
    { 7000.0f, 4000.0f }, { 7000.0f, -4500.0f }, { -4000.0f, -7000.0f }, { 4500.0f, 1500.0f },
    { 7000.0f, 2500.0f }, { 7000.0f, -7000.0f }, { -4000.0f, -7000.0f }
};
/* stage model slot of each piece, {camera 1, camera 2} */
static const s16 m740VisMdl[M740_VIS_NUM][2] = {
    { 0x01, 0x0F }, { 0x02, 0x10 }, { 0x03, 0x11 }, { 0x04, 0x12 }, { 0x05, 0x13 },
    { 0x14, 0x1C }, { 0x15, 0x1D }, { 0x16, 0x1E }, { 0x17, 0x1F }, { 0x18, 0x20 },
    { 0x19, 0x21 }, { 0x1A, 0x22 }, { 0x1B, 0x23 }, { 0x24, 0x27 }, { 0x25, 0x28 },
    { 0x26, 0x29 }, { 0x2A, 0x2E }, { 0x2B, 0x2F }, { 0x2C, 0x30 }, { 0x2D, 0x31 },
    { 0x32, 0x37 }, { 0x33, 0x38 }, { 0x34, 0x39 }, { 0x35, 0x3A }, { 0x36, 0x3B },
    { 0x3C, 0x3F }, { 0x3D, 0x40 }, { 0x3E, 0x41 }, { 0x42, 0x45 }, { 0x43, 0x46 },
    { 0x44, 0x47 }, { 0x48, 0x4C }, { 0x49, 0x4D }, { 0x4A, 0x4E }, { 0x4B, 0x4F },
    { 0x50, 0x53 }, { 0x51, 0x54 }, { 0x52, 0x55 }, { 0x56, 0x63 }, { 0x57, 0x64 },
    { 0x58, 0x65 }, { 0x59, 0x66 }, { 0x5A, 0x67 }, { 0x5B, 0x68 }, { 0x5C, 0x69 },
    { 0x5D, 0x6A }, { 0x5E, 0x6B }, { 0x5F, 0x6C }, { 0x60, 0x6D }, { 0x61, 0x6E },
    { 0x62, 0x6F }
};

/* A, B, X, Y, L, R */
static const u16 m740BtnTbl[6] = { PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y, PAD_TRIGGER_L, PAD_TRIGGER_R };
/* every other button: pressing one of these is a miss */
static const u16 m740BtnMissTbl[6] = { 0xE60, 0xD60, 0xB60, 0x760, 0xF20, 0xF40 };

static const f32 m740SprGrpPos[M740_SPRGRP_NUM][2] = {
    { 80.0f, 190.0f }, { 170.0f, 200.0f }, { 354.0f, 190.0f }, { 444.0f, 200.0f }
};

static const u16 m740CamBit[2] = { 1, 2 };
static Vec m740CamOfsStart = { 800.0f, 1300.0f, 600.0f };
static Vec m740CamOfsPlay = { 900.0f, 1140.0f, 1850.0f };
static Vec m740CamTargetOfsStart = { -130.0f, 0.0f, -340.0f };
static Vec m740CamTargetOfsPlay = { -260.0f, 0.0f, -680.0f };
static Vec m740CamUp = { 0.0f, 1.0f, 0.0f };
static Vec m740WinCamTarget = { 0.0f, 0.0f, -5400.0f };
static Vec m740WinCamOfs = { 0.0f, 500.0f, 1800.0f };
static Vec m740MachineStart[2] = { { 0.0f, 0.0f, M740_START_Z }, { 0.0f, 0.0f, M740_START_Z } };
static Vec m740MachineWinPos = { 0.0f, 0.0f, -5350.0f };
static Vec m740PlayerWinPos[4] = {
    { -150.0f, 1.0f, -4500.0f }, { 150.0f, 1.0f, -4500.0f },
    { -150.0f, 1.0f, -4500.0f }, { 150.0f, 1.0f, -4500.0f }
};

/* ------------------------------------------------------------------ */
/* state                                                               */

static void M740SeqInit(s16 mode, s16 frameNo);
static void M740SeqNone(s16 mode, s16 frameNo);
static void M740SeqStart(s16 mode, s16 frameNo);
static void M740SeqEnd(s16 mode, s16 frameNo);

static MGSEQ_PARAM m740SeqParam = {
    0, 1,
    M740SeqInit, M740SeqNone, M740SeqStart, M740SeqNone, M740SeqEnd,
    M740SeqNone, M740SeqNone, M740SeqNone, M740SeqNone
};

static s32 m740StreamNo = -1;
static s32 m740Record = M740_TIME_MAX;
static s16 m740SprAlive = 1;
static Vec m740CamOfs; /* lerps from Start to Play */
static Vec m740CamTargetOfs;

static s32 m740StreamWait;
static OMOBJMAN *m740ObjMan;
static MGTIMER *m740Timer;
static MGTIMER *m740EndTimer;
static s32 m740RecordF;
static s32 m740StartF;
static ANIMDATA *m740DustAnim;
static M740_MACHINEWORK *m740Machine[2];
static s16 m740Winner;
static s32 m740SlotTeam1;
static s32 m740SlotTeam0;
static M740_PLAYERWORK *m740Player[4];
static M740_CAMWORK *m740Cam;
static M740_SPRWORK m740Spr[M740_SPRGRP_NUM];
static M740_CONFETTI m740Confetti[M740_CONFETTI_NUM];
static M740_STAGEWORK *m740Stage;
static u16 m740BtnShuffle[6];
static s32 m740AmbientSe[2];

/* ------------------------------------------------------------------ */
/* helpers                                                             */

static void *M740ObjCreate(s32 prio, u32 size, OMOBJFUNC func)
{
    OMOBJ *obj = omAddObjEx(m740ObjMan, prio, 0, 0, 0, func);
    if (size != 0) {
        obj->data = HuMemDirectMallocNum(HEAP_HEAP, size, HU_MEMNUM_OVL);
        memset(obj->data, 0, size);
    } else {
        obj->data = NULL;
    }
    return obj->data;
}

static void M740ObjFuncSet(OMOBJ *obj, OMOBJFUNC func)
{
    obj->objFunc = func;
}

static s16 M740PlayerMdl(M740_PLAYERWORK *work)
{
    return work->player->actor->mdlId;
}

static HU3DMOTID M740PlayerMot(M740_PLAYERWORK *work, s32 no)
{
    return work->player->omObj->mtnId[no];
}

static BOOL M740SeqAfterWin(void)
{
    return MgSeqModeGet() > 7 || (MgSeqModeGet() == 7 && MgSeqFrameNoGet() >= 60);
}

static void M740SePlay(s16 team, s32 se0, s32 se1)
{
    HuAudFXPlayVolPan(team == 0 ? se0 : se1, 127, 64);
}

static u16 M740PadBtnGet(s16 padNo)
{
    u16 btn = HuPadBtnDown[padNo];

    if (btn & 0x4000) {
        btn |= PAD_TRIGGER_L;
    }
    if (btn & 0x2000) {
        btn |= PAD_TRIGGER_R;
    }
    return btn;
}

/* ------------------------------------------------------------------ */
/* setup                                                               */

static void M740MainProc(void);
static void M740MainInit(OMOBJ *obj);

/* MP4 stand-in sounds go here (unmapped MP7 ids are silent). Mp7SndMapSet also
   starts the base's per-game setup, so it is called even while the maps are empty. */
static const MP7SNDMAP m740FxMap[] = { { -1, -1 } };
static const MP7SNDMAP m740BgmMap[] = { { -1, -1 } };

void ObjectSetup(void)
{
    Vec shadowPos = { -100.0f, 8000.0f, 0.0f };
    Vec shadowUp = { 0.0f, 1.0f, 0.0f };
    Vec shadowTarget = { 0.0f, 0.0f, 0.0f };

    Mp7SndMapSet(m740FxMap, m740BgmMap);
    m740ObjMan = MgActorObjectSetup();
    Hu3DGLightInfinitytSet(Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, -1.0f, -1.0f, -1.0f, 255, 255, 255));
    Hu3DShadowMultiCreate(24.0f, 100.0f, 10000.0f, 3);
    Hu3DShadowMultiColSet(50, 70, 90, 3);
    Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 3);
    Hu3DShadowMultiTPLvlSet(0.6f, 3);
    HuPrcChildCreate(M740MainProc, 100, 0x3000, 0, m740ObjMan);
}

static void M740MainProc(void)
{
    MgSeqCreate(&m740SeqParam);
    while (1) {
        MgActorExec();
        HuPrcVSleep();
    }
}

static void M740SeqInit(s16 mode, s16 frameNo)
{
    OMOBJ *obj = omAddObjEx(m740ObjMan, 100, 0, 0, 0, M740MainInit);
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(M740_MAINWORK), HU_MEMNUM_OVL);
    memset(obj->data, 0, sizeof(M740_MAINWORK));
    MgSeqModeNext();
}

static void M740SeqNone(s16 mode, s16 frameNo)
{
}

static void M740SeqStart(s16 mode, s16 frameNo)
{
    if (m740StreamNo == -1) {
        if (m740StreamWait == 5) {
            m740StreamNo = HuAudSStreamPlay(M740_STREAM_BGM);
        }
        m740StreamWait++;
    }
}

static void M740SeqEnd(s16 mode, s16 frameNo)
{
    if (m740StreamNo != -1) {
        HuAudSStreamFadeOut(m740StreamNo, 1000);
        m740StreamNo = -1;
    }
}

/* ------------------------------------------------------------------ */
/* main object: timer, finish, result                                  */

static void M740CameraInit(OMOBJ *obj);
static void M740StageInit(OMOBJ *obj);
static void M740PlayerInit(OMOBJ *obj);
static void M740MachineInit(OMOBJ *obj);
static void M740MainWait(OMOBJ *obj);
static void M740MainPlay(OMOBJ *obj);
static void M740MainEnd(OMOBJ *obj);

static void M740MainInit(OMOBJ *obj)
{
    s32 i;
    s32 j;
    u32 k;
    u16 tmp;

    /* MP7 seeds its random numbers from the clock */
    frandom(OSGetTick());
    /* the four buttons of the game, shared by both teams */
    for (i = 0; i < 6; i++) {
        m740BtnShuffle[i] = i;
    }
    for (j = 0; j < 10; j++) {
        for (i = 0; i < 6; i++) {
            k = frandmod(6);
            tmp = m740BtnShuffle[i];
            m740BtnShuffle[i] = m740BtnShuffle[k];
            m740BtnShuffle[k] = tmp;
        }
    }
    m740Cam = M740ObjCreate(60, sizeof(M740_CAMWORK), M740CameraInit);
    m740Stage = M740ObjCreate(10, sizeof(M740_STAGEWORK), M740StageInit);
    m740SlotTeam0 = 0;
    m740SlotTeam1 = 2;
    for (i = 0; i < 4; i++) {
        m740Player[i] = M740ObjCreate(30, sizeof(M740_PLAYERWORK), M740PlayerInit);
        m740Player[i]->playerNo = i;
    }
    for (i = 0; i < 2; i++) {
        m740Machine[i] = M740ObjCreate(20, sizeof(M740_MACHINEWORK), M740MachineInit);
        m740Machine[i]->team = i;
    }
    m740Record = GWMgRecordGet(M740_RECORD_NO);
    Hu3DReflectNoSet(0);
    m740Winner = -1;
    m740DustAnim = HuSprAnimRead(HuDataReadNum(M740_ANM_DUST, HU_MEMNUM_OVL));
    M740ObjFuncSet(obj, M740MainWait);
}

static void M740MainWait(OMOBJ *obj)
{
    M740_MAINWORK *work = obj->data;

    if (MgSeqModeGet() == 2) {
        m740Timer = MgTimerCreate(1);
        MgTimerParamSet(m740Timer, 0, M740_TIME_MAX, m740Record);
        MgTimerPosSet(m740Timer, 292.0f, 74.0f);
        MgTimerRecordDispOn(m740Timer);
        m740AmbientSe[0] = HuAudFXPlayVolPan(M740_SE_AMBIENT0, 127, 64);
        m740AmbientSe[1] = HuAudFXPlayVolPan(M740_SE_AMBIENT1, 127, 64);
        work->timer = 0;
        M740ObjFuncSet(obj, M740MainPlay);
    }
}

static void M740MainPlay(OMOBJ *obj)
{
    M740_MAINWORK *work = obj->data;
    Vec posA;
    Vec posB;
    s32 winMdl[4] = { -1, -1, -1, -1 };
    s32 winNum;
    s32 i;

    work->timer++;
    Mp7ModelPosGet(m740Machine[0]->mdl[0], &posA);
    Mp7ModelPosGet(m740Machine[1]->mdl[0], &posB);
    if (MgSeqModeGet() == 5) {
        if (m740StartF == 0) {
            MgSeqModeChangeOff();
            m740StartF = 1;
            MgTimerModeOnSet(m740Timer, 0);
        } else {
            if (MgTimerValueGet(m740Timer) == M740_TIME_MAX - 1800) {
                m740EndTimer = MgTimerCreate(0);
                MgTimerParamSet(m740EndTimer, 1800, 0, 0);
                MgTimerPosSet(m740EndTimer, 288.0f, 418.0f);
                MgTimerRecordDispOn(m740EndTimer);
                MgTimerModeOnSet(m740EndTimer, 1);
            }
            if (MgTimerValueGet(m740Timer) == M740_TIME_MAX) {
                MgSeqModeNext();
            }
            if (posA.z <= M740_FINISH_Z || posB.z <= M740_FINISH_Z) {
                if (posA.z < posB.z) {
                    m740Winner = 0;
                } else if (posA.z > posB.z) {
                    m740Winner = 1;
                } else if (frandf() >= 0.5f) {
                    m740Winner = 0;
                } else {
                    m740Winner = 1;
                }
                if (MgTimerValueGet(m740Timer) < m740Record
                    && (GWPlayerCfg[m740Machine[m740Winner]->player[0]].iscom == 0
                        || GWPlayerCfg[m740Machine[m740Winner]->player[1]].iscom == 0)
                    && M740_PRACTICE() == 0) {
                    m740RecordF = 1;
                    m740Record = MgTimerValueGet(m740Timer);
                    MgSeqRecordSet(m740Record);
                }
                MgTimerModeOffSet(m740Timer);
                MgSeqModeNext();
            }
        }
    }
    if (MgSeqModeGet() == 6 && MgSeqFrameNoGet() == 0) {
        winNum = 0;
        if (m740EndTimer != NULL && m740EndTimer->stopF == 0) {
            m740EndTimer->stopF = 1;
            m740EndTimer->mode = 1;
        }
        for (i = 0; i < 4; i++) {
            if (m740Winner == m740Player[i]->team) {
                m740Player[i]->winF = 1;
                winMdl[winNum] = m740Player[i]->player->charNo;
                winNum++;
                Mp7CoinWinAdd(i, 10);
            }
        }
        MgSeqWinSet(winMdl[0], winMdl[1], winMdl[2], winMdl[3]);
        MgTimerModeOffSet(m740Timer);
    }
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M740ObjFuncSet(obj, M740MainEnd);
    }
}

static void M740MainEnd(OMOBJ *obj)
{
    M740_MAINWORK *work = obj->data;

    work->timer++;
    if (work->timer > 60 && m740RecordF != 0) {
        MgTimerRecordSet(m740Timer, -1);
    }
    if (MgSeqModeGet() == 7) {
        if (m740Winner == -1) {
            if (MgSeqFrameNoGet() == 60) {
                MgSeqModeNext();
            }
        } else if (m740RecordF != 0) {
            if (MgSeqFrameNoGet() == 270) {
                MgSeqModeNext();
            }
        } else if (MgSeqFrameNoGet() == 150) {
            MgSeqModeNext();
        }
    }
    if (MgSeqModeGet() == 10) {
        /* -1 when the effect has no MP4 sound mapped yet */
        if (m740AmbientSe[0] >= 0) {
            HuAudFXStop(m740AmbientSe[0]);
            m740AmbientSe[0] = -1;
        }
        if (m740AmbientSe[1] >= 0) {
            HuAudFXStop(m740AmbientSe[1]);
            m740AmbientSe[1] = -1;
        }
    }
}

/* ------------------------------------------------------------------ */
/* camera: one per team, trailing its machine                          */

static void M740ShadowSet(Vec *focus, u16 camBit)
{
    Vec pos;
    Vec up = { 0.0f, 1.0f, 0.0f };

    pos.x = -400.0f + focus->x;
    pos.y = 6000.0f + focus->y;
    pos.z = -200.0f + focus->z;
    Hu3DShadowMultiPosSet(&pos, &up, focus, camBit);
}

static void M740CameraUpdate(M740_CAMWORK *work, u16 team)
{
    f32 step;

    if (work->camZ[team] > 100.0f + work->focus[team].z) {
        step = sqrtf(work->speedScale[team] * m740Machine[team]->motSpeed);
        work->camZ[team] -= 7.0f * step;
    } else if (work->camZ[team] > -10.0f + work->focus[team].z) {
        step = sqrtf(work->speedScale[team] * m740Machine[team]->motSpeed);
        work->camZ[team] -= ((work->camZ[team] - work->focus[team].z - -10.0f) / 110.0f) * (7.0f * step);
    }
    work->target[team].x = work->focus[team].x + m740CamTargetOfs.x;
    work->target[team].y = 200.0f + m740CamTargetOfs.y;
    work->target[team].z = work->camZ[team] + m740CamTargetOfs.z;
    work->pos[team].x = (work->target[team].x + m740CamOfs.x) - m740CamTargetOfs.x;
    work->pos[team].y = (work->target[team].y + m740CamOfs.y) - m740CamTargetOfs.y;
    work->pos[team].z = (work->target[team].z + m740CamOfs.z) - m740CamTargetOfs.z;
    Hu3DCameraPosSetV(m740CamBit[team], &work->pos[team], &m740CamUp, &work->target[team]);
    M740ShadowSet(&work->focus[team], m740CamBit[team]);
}

/* the camera has caught up with the machine's last step */
static BOOL M740CameraStepDone(M740_CAMWORK *work, u16 team)
{
    return work->camZ[team] <= 10.0f + work->focus[team].z;
}

static void M740CameraStart(OMOBJ *obj);
static void M740CameraWait(OMOBJ *obj);
static void M740CameraSplit(OMOBJ *obj);
static void M740CameraZoom(OMOBJ *obj);
static void M740CameraPlay(OMOBJ *obj);
static void M740CameraResult(OMOBJ *obj);
static void M740CameraWin(OMOBJ *obj);

static void M740CameraInit(OMOBJ *obj)
{
    M740_CAMWORK *work = obj->data;

    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 45.0f, 200.0f, 15000.0f, 1.2f);
    Hu3DCameraScissorSet(2, 0, 0, 0, 0);
    m740CamOfs = m740CamOfsStart;
    m740CamTargetOfs = m740CamTargetOfsStart;
    work->focus[0].z = m740MachineStart[0].z;
    work->camZ[0] = m740MachineStart[0].z;
    work->focus[1].z = m740MachineStart[1].z;
    work->camZ[1] = m740MachineStart[1].z;
    work->speedScale[0] = 1.0f;
    work->speedScale[1] = 1.0f;
    work->timer = 0;
    M740ObjFuncSet(obj, M740CameraStart);
}

static void M740CameraStart(OMOBJ *obj)
{
    M740_CAMWORK *work = obj->data;

    M740CameraUpdate(work, 0);
    M740CameraUpdate(work, 1);
    work->timer++;
    if (work->timer > 30) {
        work->timer = 0;
        M740ObjFuncSet(obj, M740CameraWait);
    }
}

/* full screen on team 0 until the machines have walked in */
static void M740CameraWait(OMOBJ *obj)
{
    M740_CAMWORK *work = obj->data;

    if (work->timer <= 10) {
        MgSeqModeChangeOff();
    }
    M740CameraUpdate(work, 0);
    M740CameraUpdate(work, 1);
    work->timer++;
    if (m740Machine[0]->introState == 2) {
        work->timer = 0;
        M740ObjFuncSet(obj, M740CameraSplit);
    }
}

static void M740CameraSplit(OMOBJ *obj)
{
    M740_CAMWORK *work = obj->data;
    f32 t = work->timer / 60.0f;
    f32 edge = 640.0f + (-320.0f * t);
    f32 width = 640.0f * t;
    f32 left = 640.0f - (3.0f * width * 0.25f);

    M740CameraUpdate(work, 0);
    M740CameraUpdate(work, 1);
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
        work->timer = 0;
        M740ObjFuncSet(obj, M740CameraZoom);
    }
}

static void M740CameraZoom(OMOBJ *obj)
{
    M740_CAMWORK *work = obj->data;
    f32 t = work->timer / 80.0f;

    work->timer++;
    m740CamOfs.x = m740CamOfsStart.x + (t * (m740CamOfsPlay.x - m740CamOfsStart.x));
    m740CamOfs.y = m740CamOfsStart.y + (t * (m740CamOfsPlay.y - m740CamOfsStart.y));
    m740CamOfs.z = m740CamOfsStart.z + (t * (m740CamOfsPlay.z - m740CamOfsStart.z));
    m740CamTargetOfs.x = m740CamTargetOfsStart.x + (t * (m740CamTargetOfsPlay.x - m740CamTargetOfsStart.x));
    m740CamTargetOfs.y = m740CamTargetOfsStart.y + (t * (m740CamTargetOfsPlay.y - m740CamTargetOfsStart.y));
    m740CamTargetOfs.z = m740CamTargetOfsStart.z + (t * (m740CamTargetOfsPlay.z - m740CamTargetOfsStart.z));
    M740CameraUpdate(work, 0);
    M740CameraUpdate(work, 1);
    if (work->timer > 80) {
        work->timer = 0;
        M740ObjFuncSet(obj, M740CameraPlay);
    }
}

static void M740CameraPlay(OMOBJ *obj)
{
    M740_CAMWORK *work = obj->data;

    work->timer++;
    if (work->timer == 30) {
        MgSeqModeNext();
    }
    if (MgSeqModeGet() == 6 && m740Winner != -1) {
        work->timer = 0;
        M740ObjFuncSet(obj, M740CameraResult);
        return;
    }
    M740CameraUpdate(work, 0);
    M740CameraUpdate(work, 1);
}

static void M740CameraResult(OMOBJ *obj)
{
    M740_CAMWORK *work = obj->data;

    M740CameraUpdate(work, 0);
    M740CameraUpdate(work, 1);
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M740ObjFuncSet(obj, M740CameraWin);
        return;
    }
    work->timer++;
}

static void M740CameraWin(OMOBJ *obj)
{
    M740_CAMWORK *work = obj->data;
    s16 team = m740Winner;

    if (work->timer == 0) {
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    } else if (work->timer == 60) {
        if (team == 0) {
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
    if (work->timer >= 60) {
        work->target[team] = m740WinCamTarget;
        work->pos[team].x = work->target[team].x + m740WinCamOfs.x;
        work->pos[team].y = work->target[team].y + m740WinCamOfs.y;
        work->pos[team].z = work->target[team].z + m740WinCamOfs.z;
        Hu3DCameraPosSetV(m740CamBit[team], &work->pos[team], &m740CamUp, &work->target[team]);
        M740ShadowSet(&work->focus[team], m740CamBit[team]);
    }
    work->timer++;
}

/* ------------------------------------------------------------------ */
/* button sprites: one group per rider                                 */

#define M740_SPR_MARK 12
#define M740_SPR_MARK_ON 13
#define M740_SPR_MISS_NO 14

static void M740SprInit(void)
{
    ANIMDATA *btnAnim[12];
    ANIMDATA *markAnim[4];
    ANIMDATA *missAnim;
    s16 grp;
    s16 i;
    s32 j;

    for (j = 0; j < 12; j++) {
        btnAnim[j] = HuSprAnimRead(HuDataSelHeapReadNum(m740BtnSprTbl[j], HU_MEMNUM_OVL, HEAP_MODEL));
    }
    for (j = 0; j < 4; j++) {
        markAnim[j] = HuSprAnimRead(HuDataSelHeapReadNum(m740MarkSprTbl[j], HU_MEMNUM_OVL, HEAP_MODEL));
    }
    missAnim = HuSprAnimRead(HuDataSelHeapReadNum(M740_SPR_MISS, HU_MEMNUM_OVL, HEAP_MODEL));
    for (j = 0; j < M740_SPRGRP_NUM; j++) {
        grp = HuSprGrpCreate(15);
        m740Spr[j].grp = grp;
        HuSprGrpPosSet(grp, m740SprGrpPos[j][0], m740SprGrpPos[j][1]);
        for (i = 0; i < 12; i++) {
            HuSprGrpMemberSet(grp, i, HuSprCreate(btnAnim[i], 60, 0));
            HuSprPosSet(grp, i, 0.0f, -5.0f);
            HuSprAttrSet(grp, i, HUSPR_ATTR_DISPOFF);
        }
        for (i = 0; i < 2; i++) {
            HuSprGrpMemberSet(grp, M740_SPR_MARK + i, HuSprCreate(markAnim[i + ((j & 1) * 2)], 70, 0));
            HuSprAttrSet(grp, M740_SPR_MARK + i, HUSPR_ATTR_DISPOFF);
            HuSprTPLvlSet(grp, M740_SPR_MARK + i, 0.75f);
        }
        HuSprGrpMemberSet(grp, M740_SPR_MISS_NO, HuSprCreate(missAnim, 50, 0));
        HuSprAttrSet(grp, M740_SPR_MISS_NO, HUSPR_ATTR_DISPOFF);
        m740Spr[j].cur = -1;
        m740Spr[j].mode = 4;
        m740Spr[j].scale = 0.0f;
    }
}

static void M740SprUpdate(void)
{
    M740_SPRWORK *spr;
    f32 tp;
    s32 i;

    for (i = 0; i < M740_SPRGRP_NUM; i++) {
        spr = &m740Spr[i];
        switch (spr->mode) {
            case 0:
                break;
            case 1:
                spr->scale += 0.2f;
                if (spr->scale >= 1.0f) {
                    spr->scale = 1.0f;
                    spr->mode = 0;
                }
                HuSprScaleSet(spr->grp, spr->btn * 2, spr->scale, spr->scale);
                HuSprScaleSet(spr->grp, M740_SPR_MARK, spr->scale, spr->scale);
                break;
            case 2:
                spr->timer--;
                if (spr->timer <= 0) {
                    HuSprAttrSet(spr->grp, spr->cur + 1, HUSPR_ATTR_DISPOFF);
                    HuSprAttrSet(spr->grp, M740_SPR_MARK_ON, HUSPR_ATTR_DISPOFF);
                    spr->mode = 4;
                    spr->scale = 0.0f;
                }
                break;
            case 3:
                tp = (3.0f * spr->timer) / 60.0f;
                if (tp > 1.0f) {
                    tp = 1.0f;
                }
                HuSprTPLvlSet(spr->grp, M740_SPR_MISS_NO, tp);
                spr->timer--;
                if (spr->timer <= 0) {
                    HuSprAttrSet(spr->grp, M740_SPR_MISS_NO, HUSPR_ATTR_DISPOFF);
                    spr->mode = 0;
                }
                break;
            case 4:
                HuSprAttrSet(spr->grp, M740_SPR_MARK_ON, HUSPR_ATTR_DISPOFF);
                break;
        }
    }
}

static void M740SprModeSet(s16 team, s16 slot, s16 mode)
{
    M740_SPRWORK *spr = &m740Spr[slot + (team * 2)];
    s16 member = spr->btn * 2;
    s16 i;

    spr->mode = mode;
    for (i = 0; i < 12; i++) {
        HuSprAttrSet(spr->grp, i, HUSPR_ATTR_DISPOFF);
    }
    for (i = 0; i < 2; i++) {
        HuSprAttrSet(spr->grp, M740_SPR_MARK + i, HUSPR_ATTR_DISPOFF);
    }
    HuSprAttrSet(spr->grp, M740_SPR_MISS_NO, HUSPR_ATTR_DISPOFF);
    switch (mode) {
        case 1:
            spr->scale = 0.0f;
            HuSprAttrReset(spr->grp, member, HUSPR_ATTR_DISPOFF);
            HuSprAttrReset(spr->grp, M740_SPR_MARK, HUSPR_ATTR_DISPOFF);
            HuSprScaleSet(spr->grp, member, 0.0f, 0.0f);
            HuSprScaleSet(spr->grp, M740_SPR_MARK, 0.0f, 0.0f);
            spr->cur = member;
            break;
        case 2:
            spr->timer = 8;
            spr->scale = 1.0f;
            HuSprAttrReset(spr->grp, member + 1, HUSPR_ATTR_DISPOFF);
            HuSprAttrReset(spr->grp, M740_SPR_MARK_ON, HUSPR_ATTR_DISPOFF);
            HuSprScaleSet(spr->grp, M740_SPR_MARK, spr->scale, spr->scale);
            break;
        case 3:
            spr->timer = 60;
            spr->scale = 1.0f;
            HuSprAttrReset(spr->grp, member, HUSPR_ATTR_DISPOFF);
            HuSprAttrReset(spr->grp, M740_SPR_MARK, HUSPR_ATTR_DISPOFF);
            HuSprAttrReset(spr->grp, M740_SPR_MISS_NO, HUSPR_ATTR_DISPOFF);
            HuSprScaleSet(spr->grp, member, spr->scale, spr->scale);
            HuSprScaleSet(spr->grp, M740_SPR_MARK, spr->scale, spr->scale);
            break;
    }
}

static void M740SprKill(void)
{
    s32 i;

    for (i = 0; i < M740_SPRGRP_NUM; i++) {
        HuSprGrpKill(m740Spr[i].grp);
    }
}

/* ------------------------------------------------------------------ */
/* stage                                                               */

static void M740StageMain(OMOBJ *obj);
static void M740StageEnd(OMOBJ *obj);

/* num links of stage model src for each camera, placed on the base's nulls */
static void M740StageLink(s16 *mdl, s32 *no, s16 src, char **null, s32 num, BOOL shadowF, BOOL loopF)
{
    Mtx mtx;
    Vec pos;
    Vec rot;
    s32 cam;
    s32 i;

    for (cam = 0; cam < 2; cam++) {
        for (i = 0; i < num; i++) {
            mdl[*no] = Hu3DModelLink(mdl[src]);
            Hu3DModelObjMtxGet(mdl[0], null[i], mtx);
            Hu3DMtxTransGet(mtx, &pos);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(mdl[*no], &pos);
            Hu3DModelRotSetV(mdl[*no], &rot);
            if (shadowF) {
                Hu3DModelShadowMapSet(mdl[*no]);
            }
            if (loopF) {
                Hu3DModelAttrSet(mdl[*no], HU3D_MOTATTR_LOOP);
            }
            Hu3DModelCameraSet(mdl[*no], m740CamBit[cam]);
            (*no)++;
        }
    }
}

/* piece 0-4 of the base exist once per camera */
static void M740StageBaseLink(s16 *mdl, s16 src, s16 dst, BOOL shadowF)
{
    mdl[dst] = Hu3DModelLink(mdl[src]);
    if (shadowF) {
        Hu3DModelShadowMapSet(mdl[src]);
    }
    Hu3DModelCameraSet(mdl[src], 1);
    if (shadowF) {
        Hu3DModelShadowMapSet(mdl[dst]);
    }
    Hu3DModelCameraSet(mdl[dst], 2);
}

static void M740StageInit(OMOBJ *obj)
{
    M740_STAGEWORK *work = obj->data;
    s16 *mdl;
    s16 dummy;
    s16 walkerMdl;
    s16 shadowMdl;
    Vec pos;
    f32 maxTime;
    s32 no;
    s32 i;
    s32 cam;

    work->obj = omAddObjEx(m740ObjMan, 0x7FDA, M740_STAGE_MDL_NUM, 0, -1, NULL);
    mdl = work->obj->mdlId;
    for (i = 0; i < 15; i++) {
        mdl[i] = Hu3DModelCreate(HuDataSelHeapReadNum(m740StageMdlTbl[i], HU_MEMNUM_OVL, HEAP_MODEL));
        Hu3DModelAttrSet(mdl[i], HU3D_ATTR_DISPOFF);
    }
    Hu3DModelShadowMapSet(mdl[0]);
    Hu3DModelAttrReset(mdl[0], HU3D_ATTR_DISPOFF);
    M740StageBaseLink(mdl, 1, 15, TRUE);
    M740StageBaseLink(mdl, 2, 16, FALSE);
    M740StageBaseLink(mdl, 3, 17, FALSE);
    M740StageBaseLink(mdl, 4, 18, TRUE);
    M740StageBaseLink(mdl, 5, 19, FALSE);
    no = 20;
    M740StageLink(mdl, &no, 6, m740Null6, 8, FALSE, FALSE);
    M740StageLink(mdl, &no, 7, m740Null7, 3, TRUE, FALSE);
    M740StageLink(mdl, &no, 8, m740Null8, 4, FALSE, FALSE);
    M740StageLink(mdl, &no, 9, m740Null9, 5, FALSE, TRUE);
    M740StageLink(mdl, &no, 10, m740Null10, 3, FALSE, FALSE);
    M740StageLink(mdl, &no, 11, m740Null11, 3, FALSE, FALSE);
    M740StageLink(mdl, &no, 12, m740Null12, 4, FALSE, FALSE);
    M740StageLink(mdl, &no, 13, m740Null13, 3, FALSE, FALSE);
    M740StageLink(mdl, &no, 14, m740Null14, 13, FALSE, FALSE);
    Hu3DModelAttrSet(mdl[2], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(mdl[5], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(mdl[16], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(mdl[19], HU3D_MOTATTR_LOOP);
    for (i = 6; i < 15; i++) {
        Hu3DModelAttrSet(mdl[i], HU3D_ATTR_DISPOFF);
    }
    MgActorColMapInit(&dummy, 0, 4);
    M740SprInit();

    /* spectators on the three stands, one per camera */
    work->spectator[0][0] = Hu3DModelCreate(HuDataSelHeapReadNum(M740_DATA_SPECTATOR, HU_MEMNUM_OVL, HEAP_MODEL));
    work->spectatorShadow[0][0] = Hu3DModelCreate(HuDataSelHeapReadNum(M740_DATA_SHADOW, HU_MEMNUM_OVL, HEAP_MODEL));
    Hu3DMotionSet(work->spectator[0][0], Hu3DJointMotion(work->spectator[0][0], HuDataSelHeapReadNum(M740_MOT_SPECTATOR, HU_MEMNUM_OVL, HEAP_MODEL)));
    maxTime = Hu3DMotionMaxTimeGet(work->spectator[0][0]);
    Hu3DMotionTimeSet(work->spectator[0][0], maxTime * frandf());
    Hu3DModelAttrSet(work->spectator[0][0], HU3D_MOTATTR_LOOP);
    Mp7ModelPosGet(mdl[36], &pos);
    pos.y = 110.0f;
    Hu3DModelPosSetV(work->spectator[0][0], &pos);
    Hu3DModelCameraSet(work->spectator[0][0], 1);
    pos.y = 120.0f;
    Hu3DModelPosSetV(work->spectatorShadow[0][0], &pos);
    Hu3DModelCameraSet(work->spectatorShadow[0][0], 1);
    work->spectator[0][1] = Hu3DModelLink(work->spectator[0][0]);
    work->spectatorShadow[0][1] = Hu3DModelLink(work->spectatorShadow[0][0]);
    pos.y = 110.0f;
    Hu3DModelPosSetV(work->spectator[0][1], &pos);
    Hu3DModelCameraSet(work->spectator[0][1], 2);
    pos.y = 120.0f;
    Hu3DModelPosSetV(work->spectatorShadow[0][1], &pos);
    Hu3DModelCameraSet(work->spectatorShadow[0][1], 2);
    Hu3DMotionTimeSet(work->spectator[0][1], maxTime * frandf());
    for (i = 1; i < 3; i++) {
        Mp7ModelPosGet(mdl[i + 36], &pos);
        for (cam = 0; cam < 2; cam++) {
            work->spectator[i][cam] = Hu3DModelLink(work->spectator[0][0]);
            work->spectatorShadow[i][cam] = Hu3DModelLink(work->spectatorShadow[0][0]);
            pos.y = 110.0f;
            Hu3DModelPosSetV(work->spectator[i][cam], &pos);
            Hu3DModelCameraSet(work->spectator[i][cam], m740CamBit[cam]);
            pos.y = 120.0f;
            Hu3DModelPosSetV(work->spectatorShadow[i][cam], &pos);
            Hu3DModelCameraSet(work->spectatorShadow[i][cam], m740CamBit[cam]);
            Hu3DMotionTimeSet(work->spectator[i][cam], maxTime * frandf());
        }
    }

    /* four walkers pacing between corner nulls */
    for (i = 0; i < 4; i++) {
        Hu3DModelObjPosGet(mdl[0], m740CornerNull[i][0], &work->corner[i].a);
        Hu3DModelObjPosGet(mdl[0], m740CornerNull[i][1], &work->corner[i].b);
    }
    walkerMdl = Hu3DModelCreate(HuDataSelHeapReadNum(M740_DATA_WALKER, HU_MEMNUM_OVL, HEAP_MODEL));
    shadowMdl = Hu3DModelCreate(HuDataSelHeapReadNum(M740_DATA_SHADOW, HU_MEMNUM_OVL, HEAP_MODEL));
    Hu3DModelScaleSet(shadowMdl, 1.2f, 1.0f, 1.2f);
    Hu3DMotionSet(walkerMdl, Hu3DJointMotion(walkerMdl, HuDataSelHeapReadNum(M740_MOT_WALKER, HU_MEMNUM_OVL, HEAP_MODEL)));
    maxTime = Hu3DMotionMaxTimeGet(walkerMdl);
    Hu3DModelAttrSet(walkerMdl, HU3D_MOTATTR_LOOP);
    for (i = 0; i < 4; i++) {
        pos = work->corner[i].a;
        for (cam = 0; cam < 2; cam++) {
            work->walkerDir[i][cam] = 0;
            work->walker[i][cam] = Hu3DModelCreate(HuDataSelHeapReadNum(M740_DATA_WALKER, HU_MEMNUM_OVL, HEAP_MODEL));
            Hu3DMotionSet(work->walker[i][cam], Hu3DJointMotion(work->walker[i][cam], HuDataSelHeapReadNum(M740_MOT_WALKER, HU_MEMNUM_OVL, HEAP_MODEL)));
            Hu3DModelAttrSet(work->walker[i][cam], HU3D_MOTATTR_LOOP);
            work->walkerShadow[i][cam] = Hu3DModelLink(shadowMdl);
            pos.y = 0.0f;
            Hu3DModelPosSetV(work->walker[i][cam], &pos);
            Hu3DModelCameraSet(work->walker[i][cam], m740CamBit[cam]);
            pos.y = 10.0f;
            Hu3DModelPosSetV(work->walkerShadow[i][cam], &pos);
            Hu3DModelCameraSet(work->walkerShadow[i][cam], m740CamBit[cam]);
            Hu3DMotionTimeSet(work->walker[i][cam], maxTime * frandf());
        }
    }
    Hu3DModelAttrSet(walkerMdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(shadowMdl, HU3D_ATTR_DISPOFF);
    work->walkerDir[0][0] = work->walkerDir[0][1] = 2;
    work->walkerDir[1][0] = work->walkerDir[1][1] = 0;
    work->walkerDir[2][0] = work->walkerDir[2][1] = 0;
    work->walkerDir[3][0] = work->walkerDir[3][1] = 3;
    work->walkerSide[0] = 1;
    Hu3DModelRotSet(work->walker[0][0], 0.0f, 180.0f, 0.0f);
    Hu3DModelRotSet(work->walker[0][1], 0.0f, 180.0f, 0.0f);
    work->walkerSide[1] = 0;
    work->walkerSide[2] = 0;
    work->walkerSide[3] = 1;
    Hu3DModelRotSet(work->walker[3][0], 0.0f, 270.0f, 0.0f);
    Hu3DModelRotSet(work->walker[3][1], 0.0f, 270.0f, 0.0f);
    for (i = 0; i < 4; i++) {
        for (cam = 0; cam < 2; cam++) {
            work->walkerTurn[i][cam] = 0;
        }
    }
    work->timer = 0;
    M740ObjFuncSet(obj, M740StageMain);
}

/* spectators face their camera's machine; walkers pace and turn around */
static void M740StageCrowd(M740_STAGEWORK *work)
{
    Vec target;
    Vec pos;
    s16 side;
    s16 *turn;
    s32 cam;
    s32 i;

    for (cam = 0; cam < 2; cam++) {
        Mp7ModelPosGet(m740Machine[cam]->mdl[0], &target);
        for (i = 0; i < 3; i++) {
            Mp7ModelPosGet(work->spectator[i][cam], &pos);
            Hu3DModelRotSet(work->spectator[i][cam], 0.0f,
                90.0 + (180.0 * (-atan2(target.z - pos.z, target.x - pos.x) / M_PI)), 0.0f);
        }
    }
    for (cam = 0; cam < 2; cam++) {
        for (i = 0; i < 4; i++) {
            Mp7ModelPosGet(work->walker[i][cam], &pos);
            side = work->walkerSide[i];
            turn = &work->walkerTurn[i][cam];
            switch (work->walkerDir[i][cam]) {
                case 0:
                    if (*turn > 0) {
                        (*turn)--;
                        Hu3DModelRotSet(work->walker[i][cam], 0.0f, 180.0f - ((180.0f * *turn) / 30.0f), 0.0f);
                        if (*turn == 0) {
                            work->walkerDir[i][cam] = 2;
                        }
                    } else if ((side == 0 ? work->corner[i].b.z : work->corner[i].a.z) > pos.z) {
                        pos.z += 5.0f;
                        if ((side == 0 ? work->corner[i].b.z : work->corner[i].a.z) < pos.z) {
                            pos.z = (side == 0 ? work->corner[i].b.z : work->corner[i].a.z);
                            *turn = 30;
                        }
                    }
                    break;
                case 1:
                    if (*turn > 0) {
                        (*turn)--;
                        Hu3DModelRotSet(work->walker[i][cam], 0.0f, 270.0f - ((180.0f * *turn) / 30.0f), 0.0f);
                        if (*turn == 0) {
                            work->walkerDir[i][cam] = 3;
                        }
                    } else if ((side == 0 ? work->corner[i].b.x : work->corner[i].a.x) > pos.x) {
                        pos.x += 5.0f;
                        if ((side == 0 ? work->corner[i].b.x : work->corner[i].a.x) < pos.x) {
                            pos.x = (side == 0 ? work->corner[i].b.x : work->corner[i].a.x);
                            *turn = 30;
                        }
                    }
                    break;
                case 2:
                    if (*turn > 0) {
                        (*turn)--;
                        Hu3DModelRotSet(work->walker[i][cam], 0.0f, -((180.0f * *turn) / 30.0f), 0.0f);
                        if (*turn == 0) {
                            work->walkerDir[i][cam] = 0;
                        }
                    } else if ((side == 0 ? work->corner[i].a.z : work->corner[i].b.z) < pos.z) {
                        pos.z -= 5.0f;
                        if ((side == 0 ? work->corner[i].a.z : work->corner[i].b.z) > pos.z) {
                            pos.z = (side == 0 ? work->corner[i].a.z : work->corner[i].b.z);
                            *turn = 30;
                        }
                    }
                    break;
                case 3:
                    if (*turn > 0) {
                        (*turn)--;
                        Hu3DModelRotSet(work->walker[i][cam], 0.0f, 90.0f - ((180.0f * *turn) / 30.0f), 0.0f);
                        if (*turn == 0) {
                            work->walkerDir[i][cam] = 1;
                        }
                    } else if ((side == 0 ? work->corner[i].a.x : work->corner[i].b.x) < pos.x) {
                        pos.x -= 5.0f;
                        if ((side == 0 ? work->corner[i].a.x : work->corner[i].b.x) > pos.x) {
                            pos.x = (side == 0 ? work->corner[i].a.x : work->corner[i].b.x);
                            *turn = 30;
                        }
                    }
                    break;
            }
            Hu3DModelPosSetV(work->walker[i][cam], &pos);
            pos.y = 10.0f;
            Hu3DModelPosSetV(work->walkerShadow[i][cam], &pos);
        }
    }
}

/* show the pieces of one camera that are in range of its camera z */
static void M740StageVisSet(M740_STAGEWORK *work, s16 cam)
{
    s16 *mdl = work->obj->mdlId;
    f32 camZ = m740Cam->camZ[cam];
    s32 i;

    for (i = 0; i < M740_VIS_NUM; i++) {
        if (camZ <= m740VisRange[i][0] && camZ >= m740VisRange[i][1]) {
            Hu3DModelAttrReset(mdl[m740VisMdl[i][cam]], HU3D_ATTR_DISPOFF);
        } else {
            Hu3DModelAttrSet(mdl[m740VisMdl[i][cam]], HU3D_ATTR_DISPOFF);
        }
    }
    if (M740SeqAfterWin()) {
        Hu3DModelAttrSet(mdl[m740VisMdl[2][cam]], HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl[m740VisMdl[3][cam]], HU3D_ATTR_DISPOFF);
    }
}

static void M740StageVisHide(M740_STAGEWORK *work, s16 cam)
{
    s16 *mdl = work->obj->mdlId;
    s32 i;

    for (i = 0; i < M740_VIS_NUM; i++) {
        Hu3DModelAttrSet(mdl[m740VisMdl[i][cam]], HU3D_ATTR_DISPOFF);
    }
}

/* camera 2 stays empty until the split screen opens */
static void M740StageVisBoth(M740_STAGEWORK *work)
{
    M740StageVisSet(work, 0);
    if (MgSeqModeGet() < 5 && m740Machine[0]->introState < 2) {
        M740StageVisHide(work, 1);
    } else {
        M740StageVisSet(work, 1);
    }
}

static void M740StageMain(OMOBJ *obj)
{
    M740_STAGEWORK *work = obj->data;

    M740StageVisBoth(work);
    M740StageCrowd(work);
    /* MP7 kept updating the sprites after killing them at mode 6; the port
       stops updating once they are gone */
    if (m740SprAlive) {
        M740SprUpdate();
    }
    if (MgSeqModeGet() == 6 && m740SprAlive == 1) {
        M740SprKill();
        m740SprAlive = 0;
    }
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        M740ObjFuncSet(obj, M740StageEnd);
        return;
    }
    work->timer++;
}

/* winner's screen: crowd cheers, confetti */

static void M740ConfettiReset(M740_CONFETTI *c)
{
    c->pos.x = 1200.0f * (frandf() - 0.5f);
    c->pos.z = -4800.0f + (1000.0f * (frandf() - 0.5f));
    c->pos.y = 10.0f + (540.0f * frandf());
    c->pos.y += 540.0f;
    c->velZ = 0.0f;
    c->velX = 0.0f;
    c->fall = 1.5f;
    c->tpLvl = 1.0f;
}

static void M740ConfettiInit(s16 camBit)
{
    M740_CONFETTI *c;
    s32 i;

    for (i = 0; i < 10; i++) {
        m740Confetti[i].mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(m740ConfettiMdlTbl[i], HU_MEMNUM_OVL, HEAP_MODEL));
        Hu3DModelScaleSet(m740Confetti[i].mdlId, 0.75f, 1.0f, 0.75f);
    }
    for (; i < M740_CONFETTI_NUM; i++) {
        m740Confetti[i].mdlId = Hu3DModelLink(m740Confetti[i % 10].mdlId);
        Hu3DModelScaleSet(m740Confetti[i].mdlId, 0.75f, 1.0f, 0.75f);
    }
    for (i = 0; i < M740_CONFETTI_NUM; i++) {
        c = &m740Confetti[i];
        c->pos.x = 1200.0f * (frandf() - 0.5f);
        c->pos.z = -4800.0f + (1000.0f * (frandf() - 0.5f));
        c->pos.y = 10.0f + (540.0f * frandf());
        c->pos.y += 540.0f;
        c->rot.x = 360.0f * frandf();
        c->rot.y = 360.0f * frandf();
        c->rot.z = 360.0f * frandf();
        c->velZ = 0.0f;
        c->velX = 0.0f;
        c->fall = 1.5f;
        c->tpLvl = 1.0f;
        Hu3DModelCameraSet(c->mdlId, camBit);
    }
}

static void M740ConfettiUpdate(void)
{
    M740_CONFETTI *c;
    s32 i;

    for (i = 0; i < M740_CONFETTI_NUM; i++) {
        c = &m740Confetti[i];
        c->velX += frandf() - 0.5f;
        if (c->velX < -c->fall) {
            c->velX = -c->fall;
        } else if (c->velX > c->fall) {
            c->velX = c->fall;
        }
        c->velZ += frandf() - 0.5f;
        if (c->velZ < -1.5f) {
            c->velZ = -1.5f;
        } else if (c->velZ > 1.5f) {
            c->velZ = 1.5f;
        }
        if (c->pos.y < 550.0f && c->pos.y > 10.0f) {
            c->fall += 0.05f;
        }
        if (c->pos.y < 110.0f && c->pos.y > 10.0f) {
            c->tpLvl -= 0.015f;
        }
        c->pos.x += c->velX;
        c->pos.y -= 1.5f + c->fall;
        c->pos.z += c->velZ;
        c->rot.x += 0.05f * (5.0f + (110.0f * frandf()));
        if (c->rot.x > 180.0f) {
            c->rot.x -= 360.0f;
        }
        c->rot.y += 0.1f * (5.0f + (110.0f * frandf()));
        if (c->rot.y > 180.0f) {
            c->rot.y -= 360.0f;
        }
        if (c->tpLvl <= 0.0f || c->pos.y <= 10.0f) {
            M740ConfettiReset(c);
        }
        Hu3DModelPosSetV(c->mdlId, &c->pos);
        Hu3DModelRotSetV(c->mdlId, &c->rot);
        Hu3DModelTPLvlSet(c->mdlId, c->tpLvl);
    }
}

static void M740StageCheerCreate(M740_STAGEWORK *work, s16 camBit)
{
    Vec pos;
    s32 i;

    for (i = 0; i < 2; i++) {
        work->cheerSpectator[i] = Hu3DModelCreate(HuDataSelHeapReadNum(M740_DATA_SPECTATOR, HU_MEMNUM_OVL, HEAP_MODEL));
        work->cheerSpectatorShadow[i] = Hu3DModelCreate(HuDataSelHeapReadNum(M740_DATA_SHADOW, HU_MEMNUM_OVL, HEAP_MODEL));
        Hu3DMotionSet(work->cheerSpectator[i], Hu3DJointMotion(work->cheerSpectator[i], HuDataSelHeapReadNum(M740_MOT_SPECTATOR, HU_MEMNUM_OVL, HEAP_MODEL)));
        Hu3DModelAttrSet(work->cheerSpectator[i], HU3D_MOTATTR_LOOP);
        Hu3DModelObjPosGet(work->obj->mdlId[0], m740CheerSpectatorNull[i], &pos);
        pos.y = 0.0f;
        Hu3DModelPosSetV(work->cheerSpectator[i], &pos);
        Hu3DModelRotSet(work->cheerSpectator[i], 0.0f, m740CheerSpectatorRot[i], 0.0f);
        Hu3DModelCameraSet(work->cheerSpectator[i], camBit);
        pos.y = 10.0f;
        Hu3DModelPosSetV(work->cheerSpectatorShadow[i], &pos);
        Hu3DModelCameraSet(work->cheerSpectatorShadow[i], camBit);
        Hu3DMotionTimeSet(work->cheerSpectator[i], Hu3DMotionMaxTimeGet(work->cheerSpectator[i]) * frandf());
    }
    for (i = 0; i < 4; i++) {
        work->cheerWalker[i] = Hu3DModelCreate(HuDataSelHeapReadNum(M740_DATA_WALKER, HU_MEMNUM_OVL, HEAP_MODEL));
        work->cheerWalkerShadow[i] = Hu3DModelCreate(HuDataSelHeapReadNum(M740_DATA_SHADOW, HU_MEMNUM_OVL, HEAP_MODEL));
        Hu3DMotionSet(work->cheerWalker[i], Hu3DJointMotion(work->cheerWalker[i], HuDataSelHeapReadNum(M740_MOT_CHEER, HU_MEMNUM_OVL, HEAP_MODEL)));
        Hu3DModelAttrSet(work->cheerWalker[i], HU3D_MOTATTR_LOOP);
        Hu3DModelObjPosGet(work->obj->mdlId[0], m740CheerWalkerNull[i], &pos);
        pos.y = 0.0f;
        Hu3DModelPosSetV(work->cheerWalker[i], &pos);
        Hu3DModelRotSet(work->cheerWalker[i], 0.0f, m740CheerWalkerRot[i], 0.0f);
        Hu3DModelCameraSet(work->cheerWalker[i], camBit);
        pos.y = 10.0f;
        Hu3DModelPosSetV(work->cheerWalkerShadow[i], &pos);
        Hu3DModelCameraSet(work->cheerWalkerShadow[i], camBit);
        Hu3DMotionTimeSet(work->cheerWalker[i], Hu3DMotionMaxTimeGet(work->cheerWalker[i]) * frandf());
    }
}

static void M740StageEnd(OMOBJ *obj)
{
    M740_STAGEWORK *work = obj->data;
    s32 i;
    s32 cam;

    if (m740Winner != -1 && work->timer >= 60) {
        M740StageVisSet(work, m740Winner);
    } else {
        M740StageVisBoth(work);
        M740StageCrowd(work);
    }
    if (m740Winner != -1 && work->timer == 60) {
        M740StageVisHide(work, 1 - m740Winner);
    }
    work->timer++;
    if (work->timer == 60 && m740Winner != -1) {
        for (i = 0; i < 3; i++) {
            for (cam = 0; cam < 2; cam++) {
                Hu3DModelKill(work->spectator[i][cam]);
                Hu3DModelKill(work->spectatorShadow[i][cam]);
            }
        }
        for (i = 0; i < 4; i++) {
            for (cam = 0; cam < 2; cam++) {
                Hu3DModelKill(work->walker[i][cam]);
                Hu3DModelKill(work->walkerShadow[i][cam]);
            }
        }
        M740StageCheerCreate(work, m740CamBit[m740Winner]);
        if (m740RecordF != 0) {
            GWMgRecordSet(M740_RECORD_NO, m740Record);
        }
        M740ConfettiInit(m740CamBit[m740Winner]);
    }
    if (work->timer > 60 && m740Winner != -1) {
        M740ConfettiUpdate();
    }
}

/* ------------------------------------------------------------------ */
/* players: two riders per machine                                     */

static void M740PlayerWait(OMOBJ *obj);
static void M740PlayerPlay(OMOBJ *obj);
static void M740PlayerAfter(OMOBJ *obj);
static void M740PlayerWinPose(OMOBJ *obj);
static void M740PlayerNoWin(OMOBJ *obj);
static void M740PlayerResult(OMOBJ *obj);
static void M740ComUpdate(M740_PLAYERWORK *work);

static void M740PlayerInit(OMOBJ *obj)
{
    M740_PLAYERWORK *work = obj->data;
    MGACTOR_PARAM param;
    u16 camBit;

    memset(&param, 0, sizeof(param));
    work->timer = 0;
    work->charNo = GWPlayerCfg[work->playerNo].character;
    work->team = Mp7TeamGet(work->playerNo);
    work->padNo = GWPlayerCfg[work->playerNo].pad_idx;
    work->dif = GWPlayerCfg[work->playerNo].diff;
    work->winF = 0;
    work->freeze = 0;
    camBit = m740CamBit[work->team];
    if (work->team == 0) {
        m740Machine[0]->player[m740SlotTeam0] = work->playerNo;
        work->slot = m740SlotTeam0++;
    } else {
        m740Machine[1]->player[m740SlotTeam1 - 2] = work->playerNo;
        work->slot = m740SlotTeam1++;
    }
    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = work->playerNo;
    work->player = MgPlayerCreate(work->playerNo, &param, 4, camBit, MGPLAYER_ACTFLAG_WALK, m740CharMotTbl);
    work->comF = GWPlayerCfg[work->playerNo].iscom;
    MgPlayerComStkOn(work->player);
    Hu3DModelCameraSet(M740PlayerMdl(work), camBit);
    MgPlayerDespawn(work->player);
    Hu3DModelShadowSet(M740PlayerMdl(work));
    work->player->actor->gravity = 0.0f;
    /* shown and placed on the seat by the machine (M740RideSet) */
    Hu3DModelAttrSet(M740PlayerMdl(work), HU3D_ATTR_DISPOFF);
    M740ObjFuncSet(obj, M740PlayerWait);
}

static void M740PlayerWait(OMOBJ *obj)
{
    M740_PLAYERWORK *work = obj->data;

    work->timer++;
    if (MgSeqModeGet() == 5) {
        work->player->actor->gravity = 0.0f;
        MgPlayerComStkOff(work->player);
        work->timer = 0;
        M740ObjFuncSet(obj, M740PlayerPlay);
    }
}

static void M740PlayerPlay(OMOBJ *obj)
{
    M740_PLAYERWORK *work = obj->data;

    work->timer++;
    if (work->comF != 0) {
        M740ComUpdate(work);
    }
    if (MgSeqModeGet() == 6) {
        MgPlayerComStkOn(work->player);
        work->timer = 0;
        M740ObjFuncSet(obj, M740PlayerAfter);
    }
}

static void M740PlayerAfter(OMOBJ *obj)
{
    M740_PLAYERWORK *work = obj->data;

    work->timer++;
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        if (m740Winner != -1) {
            M740ObjFuncSet(obj, M740PlayerWinPose);
        } else {
            M740ObjFuncSet(obj, M740PlayerNoWin);
        }
    }
}

/* after the wipe everyone stands in front of the winning machine */
static void M740PlayerWinPose(OMOBJ *obj)
{
    M740_PLAYERWORK *work = obj->data;

    work->timer++;
    if (work->timer == 60 && work->motNo != 1) {
        work->motNo = 1;
        CharMotionShiftSet(work->charNo, M740PlayerMot(work, 1), 0.0f, 5.0f, HU3D_MOTATTR_LOOP);
    }
    if (work->timer >= 60) {
        Hu3DModelPosSetV(M740PlayerMdl(work), &m740PlayerWinPos[work->slot]);
        Hu3DModelRotSet(M740PlayerMdl(work), 0.0f, 180.0f, 0.0f);
    }
    if (MgSeqModeGet() == 8) {
        M740ObjFuncSet(obj, M740PlayerResult);
    }
}

static void M740PlayerNoWin(OMOBJ *obj)
{
    M740_PLAYERWORK *work = obj->data;

    work->timer++;
    if (MgSeqModeGet() == 8) {
        M740ObjFuncSet(obj, M740PlayerResult);
    }
}

static void M740PlayerResult(OMOBJ *obj)
{
    M740_PLAYERWORK *work = obj->data;

    if (work->winF != 0) {
        if (work->motNo != 2) {
            work->motNo = 2;
            CharMotionShiftSet(work->charNo, M740PlayerMot(work, 2), 0.0f, 4.0f, 0);
        }
    } else if (work->motNo != 3) {
        work->motNo = 3;
        CharMotionShiftSet(work->charNo, M740PlayerMot(work, 3), 0.0f, 4.0f, 0);
    }
}

/* COM: wait a while, then press a button; right or wrong by difficulty */
static void M740ComUpdate(M740_PLAYERWORK *work)
{
    M740_MACHINEWORK *machine;
    s16 dif = work->dif;

    if (work->comWait > 0) {
        work->comWait--;
        work->comBtn = 0;
        return;
    }
    if (frandf() > m740ComAccuracy[dif]) {
        work->comBtn = m740BtnTbl[frandmod(6)];
    } else {
        machine = m740Machine[work->team];
        work->comBtn = m740BtnTbl[machine->btnOrder[machine->state / 3]];
    }
    work->comWait = m740ComWait[dif][0] + frandmod(m740ComWait[dif][1] - m740ComWait[dif][0]);
}

static void M740ComWaitSet(M740_PLAYERWORK *work)
{
    s16 dif = work->dif;

    work->comWait = m740ComWait[dif][0] + frandmod(m740ComWait[dif][1] - m740ComWait[dif][0]);
}

/* ------------------------------------------------------------------ */
/* machine                                                             */

static void M740MachineIntro(OMOBJ *obj);
static void M740MachinePlay(OMOBJ *obj);

/* dust ring around a foot (MP7 lays its particle data out differently;
   same fields here) */
static void M740DustHook(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx mtx)
{
    HU3DPARTICLEDATA *data;
    f32 angle;
    f32 radius;
    f32 speed;
    s16 i;

    if (particle->count >= 32) {
        particle->attr |= 2;
        return;
    }
    if (particle->count == 0) {
        return;
    }
    if (particle->count == 1) {
        data = particle->data;
        for (i = 0; i < particle->maxCnt; i++, data++) {
            angle = (360.0f * i) / particle->maxCnt;
            radius = 110.0f + (30.0f * frandf());
            data->pos.x = radius * sin((M_PI * angle) / 180.0);
            data->pos.y = 5.0f;
            data->pos.z = 20.0 + (radius * cos((M_PI * angle) / 180.0));
            speed = 5.0f + frandf();
            data->vel.x = speed * sin((M_PI * angle) / 180.0);
            data->vel.y = 0.0f;
            data->vel.z = speed * cos((M_PI * angle) / 180.0);
            data->color.a = 255;
            data->scale = 40.0f + (25.0f * frandf());
        }
    }
    data = particle->data;
    for (i = 0; i < particle->maxCnt; i++, data++) {
        PSVECAdd(&data->vel, &data->pos, &data->pos);
        data->vel.x *= 0.85f;
        data->vel.z *= 0.85f;
        if (data->color.a > 9) {
            data->color.a -= 9;
        } else {
            data->color.a = 0;
        }
        data->scale *= 1.04f;
    }
}

/* puff of dust under leg (1-4) */
static void M740DustStart(M740_MACHINEWORK *work, s32 leg)
{
    Vec pos;
    s16 particle = work->particle[leg - 1];

    Hu3DModelObjPosGet(work->mdl[leg], m740LegNull[leg + 3], &pos);
    Hu3DModelPosSetV(particle, &pos);
    Hu3DParticleAttrReset(particle, 2);
    Hu3DParticleCntSet(particle, 0);
    Hu3DModelAttrReset(particle, HU3D_ATTR_DISPOFF);
    Hu3DParticleAnimModeSet(particle, 0);
}

static void M740MotSpeedSet(M740_MACHINEWORK *work, f32 speed)
{
    s32 i;

    if (work->motSpeed != speed) {
        for (i = 0; i < 5; i++) {
            Hu3DMotionSpeedSet(work->mdl[i], speed);
        }
        work->motSpeed = speed;
    }
}

static void M740PartMotSet(M740_MACHINEWORK *work, s32 part, s32 motNo, BOOL loopF)
{
    Hu3DMotionSet(work->mdl[part], work->mot[part][motNo]);
    if (loopF) {
        Hu3DModelAttrSet(work->mdl[part], HU3D_MOTATTR_LOOP);
    } else {
        Hu3DModelAttrReset(work->mdl[part], HU3D_MOTATTR_LOOP);
    }
    work->motNo[part] = motNo;
    if (motNo == M740_MOT_DOWN) {
        Hu3DMotionTimeSet(work->mdl[part], Hu3DMotionTimeGet(work->mdl[0]));
    }
}

/* riders on their seats, legs on the body; focus for the camera */
static void M740RideSet(s16 team, s16 mode)
{
    M740_MACHINEWORK *work = m740Machine[team];
    Mtx mtx;
    Vec pos;
    Vec rot;
    s16 mdl;
    s32 i;

    Hu3DMotionCalc(work->mdl[0]);
    if (mode == 0) {
        for (i = 0; i < 2; i++) {
            Hu3DModelObjMtxGet(work->mdl[0], m740SeatNull[i], mtx);
            Hu3DMtxTransGet(mtx, &pos);
            Hu3DMtxRotGet(mtx, &rot);
            mdl = M740PlayerMdl(m740Player[work->player[i]]);
            mtxRot(Hu3DData[mdl].mtx, 0.0f, 180.0f, 0.0f);
            mtxRotCat(Hu3DData[mdl].mtx, rot.x, rot.y, rot.z);
            Hu3DModelPosSetV(mdl, &pos);
            Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
        }
    } else {
        Mp7ModelPosGet(work->mdl[0], &pos);
    }
    /* mode 0: the second rider's seat */
    m740Cam->focus[team] = pos;
    if (mode == 1) {
        Hu3DModelRotSet(work->mdl[0], 0.0f, 135.0f, 0.0f);
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelObjMtxGet(work->mdl[0], m740LegNull[i], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        mdl = work->mdl[i + 1];
        mtxRot(Hu3DData[mdl].mtx, 0.0f, 0.0f, 0.0f);
        mtxRotCat(Hu3DData[mdl].mtx, rot.x, rot.y, rot.z);
        Hu3DModelPosSetV(mdl, &pos);
    }
}

static void M740MachineInit(OMOBJ *obj)
{
    M740_MACHINEWORK *work = obj->data;
    s32 i;
    s32 j;
    s16 particle;

    work->timer = 0;
    for (i = 0; i < 5; i++) {
        work->mdl[i] = Hu3DModelCreate(HuDataSelHeapReadNum(m740MachineMdlTbl[work->team][i], HU_MEMNUM_OVL, HEAP_MODEL));
        Hu3DModelCameraSet(work->mdl[i], m740CamBit[work->team]);
        Hu3DModelShadowSet(work->mdl[i]);
        for (j = 0; j < 6; j++) {
            work->mot[i][j] = Hu3DJointMotion(work->mdl[i], HuDataSelHeapReadNum(m740MachineMotTbl[i][j], HU_MEMNUM_OVL, HEAP_MODEL));
        }
        Hu3DMotionSet(work->mdl[i], work->mot[i][M740_MOT_IDLE]);
        Hu3DModelAttrSet(work->mdl[i], HU3D_MOTATTR_LOOP);
        work->motNo[i] = M740_MOT_IDLE;
        Hu3DMotionSpeedSet(work->mdl[i], 3.0f);
    }
    Hu3DModelPosSetV(work->mdl[0], &m740MachineStart[work->team]);
    work->z = m740MachineStart[work->team].z;
    work->introState = 0;
    work->bigStep = 1;
    work->motSpeed = 2.9f; /* forces the first speed set */
    for (i = 0; i < 4; i++) {
        work->legOrder[i] = i;
        work->slotOrder[i] = i & 1;
    }
    for (i = 0; i < 4; i++) {
        work->btnOrder[i] = m740BtnShuffle[i];
    }
    work->state = -1;
    for (i = 0; i < 4; i++) {
        particle = Hu3DParticleCreate(m740DustAnim, 12);
        work->particle[i] = particle;
        Hu3DModelScaleSet(particle, 1.0f, 1.0f, 1.0f);
        Hu3DModelLayerSet(particle, 1);
        Hu3DParticleColSet(particle, 255, 255, 255);
        Hu3DParticleScaleSet(particle, 1.0f);
        Hu3DParticleBlendModeSet(particle, 0);
        Hu3DParticleHookSet(particle, M740DustHook);
        Hu3DModelAttrSet(particle, HU3D_ATTR_DISPOFF);
        Hu3DParticleTPLvlSet(particle, 1.0f);
        Hu3DParticleCntSet(particle, 0);
        Hu3DParticleAnimModeSet(particle, 0);
        Hu3DModelCameraSet(particle, m740CamBit[work->team]);
    }
    M740ObjFuncSet(obj, M740MachineIntro);
}

/* legs land one after another, then the machine takes a first step */
static const s32 m740IntroLegTime[4] = { 60, 140, 180, 100 }; /* legs 1-4 */

static void M740MachineIntro(OMOBJ *obj)
{
    M740_MACHINEWORK *work = obj->data;
    Vec pos;
    s32 i;
    s32 leg;

    work->timer++;
    if (work->timer == 5) {
        for (i = 0; i < 5; i++) {
            Hu3DMotionSet(work->mdl[i], work->mot[i][M740_MOT_STAND]);
            Hu3DModelAttrSet(work->mdl[i], HU3D_MOTATTR_LOOP);
            work->motNo[i] = M740_MOT_STAND;
        }
    } else {
        for (leg = 1; leg <= 4; leg++) {
            if (work->timer == m740IntroLegTime[leg - 1]) {
                if (work->team == 0) {
                    HuAudFXPlayVolPan(M740_SE_STEP0, 127, 64);
                }
                Hu3DMotionSet(work->mdl[leg], work->mot[leg][M740_MOT_LIFT]);
                Hu3DModelAttrReset(work->mdl[leg], HU3D_MOTATTR_LOOP);
                work->motNo[leg] = M740_MOT_LIFT;
            }
        }
    }
    /* legs 1, 4 and 2 come down and wait; leg 3 starts the step */
    for (leg = 1; leg <= 4; leg++) {
        if (leg == 3) {
            continue;
        }
        if (work->timer > m740IntroLegTime[leg - 1] && work->motNo[leg] == M740_MOT_LIFT
            && Hu3DMotionEndCheck(work->mdl[leg])) {
            Hu3DMotionSet(work->mdl[leg], work->mot[leg][M740_MOT_DOWN]);
            Hu3DModelAttrSet(work->mdl[leg], HU3D_MOTATTR_LOOP);
            work->motNo[leg] = M740_MOT_DOWN;
            Hu3DMotionTimeSet(work->mdl[leg], Hu3DMotionTimeGet(work->mdl[0]));
            M740DustStart(work, leg);
            if (work->team == 0) {
                HuAudFXPlayVolPan(M740_SE_LAND0, 127, 64);
            }
        }
    }
    if (work->timer > 180) {
        if (work->introState == 0) {
            if (Hu3DMotionEndCheck(work->mdl[3])) {
                for (i = 0; i < 5; i++) {
                    Hu3DMotionSet(work->mdl[i], work->mot[i][M740_MOT_INTRO]);
                    Hu3DModelAttrReset(work->mdl[i], HU3D_MOTATTR_LOOP);
                    work->motNo[i] = M740_MOT_INTRO;
                }
                M740DustStart(work, 3);
                if (work->team == 0) {
                    HuAudFXPlayVolPan(M740_SE_LAND0, 127, 64);
                }
                work->introState = 1;
            }
        } else if (work->introState == 1 && Hu3DMotionEndCheck(work->mdl[0])) {
            Mp7ModelPosGet(work->mdl[0], &pos);
            work->z -= M740_INTRO_STEP;
            pos.z = work->z;
            Hu3DModelPosSetV(work->mdl[0], &pos);
            for (i = 0; i < 5; i++) {
                Hu3DMotionSet(work->mdl[i], work->mot[i][M740_MOT_STAND]);
                Hu3DModelAttrSet(work->mdl[i], HU3D_MOTATTR_LOOP);
                work->motNo[i] = M740_MOT_STAND;
            }
            M740RideSet(work->team, 0);
            M740DustStart(work, 1);
            M740DustStart(work, 2);
            if (work->team == 0) {
                HuAudFXPlayVolPan(M740_SE_LAND0, 127, 64);
            }
            M740CameraUpdate(m740Cam, work->team);
            work->introState = 2;
        }
    }
    if (MgSeqModeGet() == 5) {
        M740MotSpeedSet(work, 3.0f);
        work->timer = 0;
        M740ObjFuncSet(obj, M740MachinePlay);
        return;
    }
    M740RideSet(work->team, 0);
}

static void M740MachineShuffle(M740_MACHINEWORK *work)
{
    s32 round;
    s32 i;
    u32 k;
    s16 tmp;

    for (round = 0; round < 10; round++) {
        for (i = 0; i < 4; i++) {
            k = frandmod(4);
            tmp = work->legOrder[i];
            work->legOrder[i] = work->legOrder[k];
            work->legOrder[k] = tmp;
        }
        for (i = 0; i < 4; i++) {
            k = frandmod(4);
            tmp = work->btnOrder[i];
            work->btnOrder[i] = work->btnOrder[k];
            work->btnOrder[k] = tmp;
        }
    }
}

static void M740MachinePlay(OMOBJ *obj)
{
    M740_MACHINEWORK *work = obj->data;
    M740_PLAYERWORK *player;
    Vec pos;
    s16 slot;
    s16 btn;
    u16 pad;
    s32 leg;
    s32 done;
    s32 i;

    if (MgSeqModeGet() >= 5) {
        M740MotSpeedSet(work, 3.0f);
        switch (work->state) {
            case -1:
                M740MachineShuffle(work);
                work->state = 0;
                break;

            /* show the next button over the rider whose turn it is */
            case 0:
            case 3:
            case 6:
            case 9:
                slot = work->slotOrder[work->state / 3];
                player = m740Player[work->player[slot]];
                m740Spr[slot + (work->team * 2)].btn = work->btnOrder[work->state / 3];
                if (MgSeqModeGet() == 5) {
                    M740SprModeSet(work->team, slot, 1);
                    if (player->comF != 0) {
                        M740ComWaitSet(player);
                    }
                }
                work->state++;
                break;

            /* wait for that rider's press */
            case 1:
            case 4:
            case 7:
            case 10:
                slot = work->slotOrder[work->state / 3];
                player = m740Player[work->player[slot]];
                btn = work->btnOrder[work->state / 3];
                if (player->freeze > 0) {
                    player->freeze--;
                    M740MotSpeedSet(work, 10.0f);
                    break;
                }
                if (player->comF != 0) {
                    pad = player->comBtn;
                } else {
                    pad = M740PadBtnGet(player->padNo);
                }
                if (MgSeqModeGet() == 5) {
                    if (pad & m740BtnMissTbl[btn]) {
                        M740SePlay(work->team, M740_SE_WRONG0, M740_SE_WRONG1);
                        omVibrate(work->player[slot], 30, 7, 3);
                        M740SprModeSet(work->team, slot, 3);
                        player->freeze = 60;
                    } else if (pad & m740BtnTbl[btn]) {
                        if (work->team == 0) {
                            HuAudFXPlayVolPan(M740_SE_RIGHT0, 127, 64);
                            HuAudFXPlayVolPan(M740_SE_STEP0, 127, 64);
                        } else {
                            HuAudFXPlayVolPan(M740_SE_RIGHT1, 127, 64);
                            HuAudFXPlayVolPan(M740_SE_STEP1, 127, 64);
                        }
                        M740SprModeSet(work->team, slot, 2);
                        leg = work->legOrder[work->state / 3] + 1;
                        Hu3DMotionSet(work->mdl[leg], work->mot[leg][M740_MOT_LIFT]);
                        Hu3DModelAttrReset(work->mdl[leg], HU3D_MOTATTR_LOOP);
                        work->motNo[leg] = M740_MOT_LIFT;
                        player->comBtn = 0;
                        work->state++;
                    }
                }
                break;

            /* the leg comes down */
            case 2:
            case 5:
            case 8:
            case 11:
                leg = work->legOrder[work->state / 3] + 1;
                if (Hu3DMotionEndCheck(work->mdl[leg])) {
                    M740PartMotSet(work, leg, M740_MOT_DOWN, TRUE);
                    M740DustStart(work, leg);
                    M740SePlay(work->team, M740_SE_LAND0, M740_SE_LAND1);
                    work->state++;
                }
                break;

            /* all four legs up: big step */
            case 12:
                for (i = 0; i < 5; i++) {
                    M740PartMotSet(work, i, work->bigStep + 2, FALSE);
                }
                if (work->bigStep == 1) {
                    M740MotSpeedSet(work, 2.0f);
                    M740SePlay(work->team, M740_SE_BIGSTEP0, M740_SE_BIGSTEP1);
                }
                work->counter = 0;
                m740Cam->speedScale[work->team] = 1.0f + (2.0f * work->bigStep);
                work->state++;
                break;

            case 13:
                work->counter++;
                if (work->bigStep == 1) {
                    M740MotSpeedSet(work, 2.0f);
                    if (work->counter == 22) {
                        M740DustStart(work, 3);
                        M740DustStart(work, 4);
                        omVibrate(work->player[0], 10, 7, 3);
                        omVibrate(work->player[1], 10, 7, 3);
                        M740SePlay(work->team, M740_SE_LAND0, M740_SE_LAND1);
                    }
                    if (work->counter == 23) {
                        M740DustStart(work, 1);
                        M740DustStart(work, 2);
                    }
                }
                done = 0;
                for (i = 1; i < 5; i++) {
                    if (Hu3DMotionEndCheck(work->mdl[i])) {
                        done++;
                    }
                }
                if (done >= 4) {
                    Mp7ModelPosGet(work->mdl[0], &pos);
                    if (work->bigStep == 0) {
                        work->z -= M740_INTRO_STEP;
                    } else {
                        work->z -= M740_BIG_STEP;
                    }
                    pos.z = work->z;
                    Hu3DModelPosSetV(work->mdl[0], &pos);
                    for (i = 0; i < 5; i++) {
                        Hu3DMotionSet(work->mdl[i], work->mot[i][M740_MOT_STAND]);
                        Hu3DModelAttrSet(work->mdl[i], HU3D_MOTATTR_LOOP);
                        work->motNo[i] = M740_MOT_STAND;
                    }
                    M740RideSet(work->team, 0);
                    if (work->bigStep != 1) {
                        for (leg = 1; leg <= 4; leg++) {
                            M740DustStart(work, leg);
                        }
                        M740SePlay(work->team, M740_SE_LAND0, M740_SE_LAND1);
                    }
                    M740CameraUpdate(m740Cam, work->team);
                    work->state++;
                    work->bigStep = 1;
                }
                break;

            /* wait for the camera, then a new order */
            case 14:
                if (M740CameraStepDone(m740Cam, work->team)) {
                    work->state = -1;
                }
                break;
        }
    }
    if (m740Winner != -1) {
        if (MgSeqModeGet() == 7 && MgSeqFrameNoGet() == 60 && work->team != m740Winner) {
            for (i = 0; i < 5; i++) {
                Hu3DModelAttrSet(work->mdl[i], HU3D_ATTR_DISPOFF);
            }
        }
        if (M740SeqAfterWin()) {
            Hu3DModelPosSetV(work->mdl[0], &m740MachineWinPos);
            M740RideSet(work->team, 1);
            return;
        }
    }
    M740RideSet(work->team, 0);
}
