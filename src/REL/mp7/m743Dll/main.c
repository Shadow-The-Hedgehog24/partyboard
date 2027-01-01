/*
 * Herbicidal Maniac (Mario Party 7, m743) ported to Mario Party 4.
 *
 * 2 vs 2: each team owns a garden and two cannons. Aim the target with the
 * stick and press A to lob herbicide at the weeds in your own garden.
 * Hitting one of the bad bulbs (the ones you must not hit) shakes the garden
 * and grows three more weeds. A team that clears its garden first wins the
 * round and a star; first to three stars wins. Rounds last 10 seconds.
 *
 * Rewritten by hand from MP7's m743dll.rel (USA). Logic, numbers and tables
 * are MP7's; names are ours. Built on the shared MP7 minigame base
 * (mp7-minigames/SHARED.md): MP5-style actman, seqman, mgtimer, score boxes.
 *
 * Port notes:
 * - MP7's Hu3DZClearLayerSet(8) has no MP4 equivalent and is left out.
 * - MP7's voice pan/volume per character is a no-op in MP4 and is left out,
 *   as are its unused debug camera and spline helpers.
 * - A weed hit while still rising sank with its rise motion and never freed
 *   its slot in MP7; here it frees the slot when that motion ends too.
 * - The lever pose after a round uses each rider's own cannon (MP7 used the
 *   cannon with the player's number; the frames are the same in practice).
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
#include "game/frand.h"
#include "game/flag.h"
#include "game/objsub.h"
#include "game/gamework_data.h"
#include "math.h"
#include "string.h"

/* ------------------------------------------------------------------ */
/* data numbers                                                        */

#define M743_DATA(n) DATA_MAKE_NUM(DATADIR_M743, (n))

/* MP7 mgconst.bin (dir 0xBA) files 14/15: round star, lit and empty. MP4 has
   no such archive: until Mp7DataNum maps them to a file on the disc the stars
   are left out (the number would otherwise name an unrelated MP4 archive). */
#define M743_MP7_STAR_ON 0xBA000E
#define M743_MP7_STAR_OFF 0xBA000F

#define M743_MDL_NUM 28
static const s32 m743MdlTbl[M743_MDL_NUM] = {
    M743_DATA(0x00), M743_DATA(0x01), M743_DATA(0x02), M743_DATA(0x03), M743_DATA(0x04),
    M743_DATA(0x05), M743_DATA(0x06), M743_DATA(0x07), M743_DATA(0x08), M743_DATA(0x09),
    M743_DATA(0x0A), M743_DATA(0x0B), M743_DATA(0x0C), M743_DATA(0x0D), M743_DATA(0x0E),
    M743_DATA(0x0F), M743_DATA(0x10), M743_DATA(0x11), M743_DATA(0x12), M743_DATA(0x13),
    M743_DATA(0x14), M743_DATA(0x15), M743_DATA(0x16), M743_DATA(0x17), M743_DATA(0x18),
    M743_DATA(0x19), M743_DATA(0x1A), M743_DATA(0x21)
};
/* slots in m743Mdl[] */
#define M743_MDL_STAGE 0
#define M743_MDL_GARDEN 1 /* + team */
#define M743_MDL_GARDEN_BASE 3 /* + team */
#define M743_MDL_CANNON 5 /* + cannon */
#define M743_MDL_BARREL 9 /* + cannon */
#define M743_MDL_LEVER 13
#define M743_MDL_CANNON_BASE 14
#define M743_MDL_PUFF 15
#define M743_MDL_BALL 16 /* + team */
#define M743_MDL_BAD 18
#define M743_MDL_BOOM 19
#define M743_MDL_SPLAT 20
#define M743_MDL_BADBOOM 21
#define M743_MDL_CURSOR 22 /* + cannon */
#define M743_MDL_WEED 26

/* weed motions: 0 idle, 1 (unused), 2 rise (played backwards) / sink,
   3 sway, 4 shake, 5 wither */
static const s32 m743WeedMotTbl[6] = {
    M743_DATA(0x1B), M743_DATA(0x1D), M743_DATA(0x1D), M743_DATA(0x1E), M743_DATA(0x1F), M743_DATA(0x20)
};
#define M743_WMOT_IDLE 0
#define M743_WMOT_SINK 2
#define M743_WMOT_SWAY 3
#define M743_WMOT_SHAKE 4
#define M743_WMOT_DIE 5

#define M743_DATA_COLMAP M743_DATA(0x22)
#define M743_ANM_DUST M743_DATA(0x24)

/* character motions: idle, lever, round win, round lose, win, lose, walk */
static const u32 m743CharMotTbl[7] = {
    MP7_MARIOMOT(0x00), MP7_MARIO(0x7E), MP7_MARIOMOT(0x1D), MP7_MARIOMOT(0x1E),
    MP7_MARIOMOT(0x1F), MP7_MARIO(0x31), MP7_MARIOMOT(0x01)
};
#define M743_CMOT_IDLE 0
#define M743_CMOT_LEVER 1
#define M743_CMOT_ROUNDWIN 2
#define M743_CMOT_ROUNDLOSE 3
#define M743_CMOT_WIN 4
#define M743_CMOT_LOSE 5
#define M743_CMOT_WALK 6

#define M743_BGM 0x3B
#define M743_SE_RISE 0x644
#define M743_SE_ROUND 0x646 /* round start, bad hit */
#define M743_SE_FIRE0 0x647 /* + cannon */
#define M743_SE_SPLAT 0x64B
#define M743_SE_WEEDHIT 0x64C
#define M743_SE_BADHIT 0x64D
#define M743_SE_STAR0 0x64E /* + team */
#define M743_SE_SINK0 0x650 /* + team */
#define M743_SE_CHEER0 0x652 /* + team */

#define M743_ROUND_TIME 600
#define M743_WIN_STARS 3
#define M743_ROUND_MAX 5
#define M743_COINS 10

#define M743_WEED_MAX 34
#define M743_SLOT_NUM 17
#define M743_PARTICLE_NUM 16
#define M743_SCR_W 576.0f
#define M743_SCR_H 480.0f

/* ------------------------------------------------------------------ */
/* types                                                               */

struct M743Com_s;
struct M743Cannon_s;

typedef struct M743Player_s {
    s16 playerNo;
    s16 charNo;
    s32 padNo;
    s16 mdl;
    s16 *mot;
    s16 team;
    s16 slot;
    struct M743Com_s *com;
} M743_PLAYER;

typedef struct M743Com_s {
    s32 isCom;
    s32 dif;
    s32 stkX;
    s32 stkY;
    u32 btn;
    M743_PLAYER *player;
    struct M743Cannon_s *cannon;
    struct M743Com_s *partner;
    s32 state;
    s32 wait;
    float dist[M743_SLOT_NUM];
    s16 weedNo[M743_SLOT_NUM];
    s16 skip[M743_SLOT_NUM];
    s32 num;
    s32 found;
    s32 choice; /* index into weedNo, -1 none */
    Vec target;
    float angle;
    float targetDist;
    s32 refireWait;
} M743_COM;

typedef struct M743Shot_s {
    s16 id; /* cannon * 2 + shot */
    s16 ballMdl;
    s16 boomMdl;
    s16 splatMdl;
    s16 badBoomMdl;
    s32 state; /* 0 free, 1 flying, 2 splat, 3 hit */
    s32 shotHit; /* hit another shot */
    Vec pos;
    float t;
    float dt;
    float key[3];
    Vec p[3]; /* start, apex, cursor */
    Vec vel;
    MGACTOR *actor;
    struct M743Cannon_s *cannon;
} M743_SHOT;

typedef struct M743Cannon_s {
    s16 idx;
    s16 team;
    s16 slot;
    Vec pos;
    s16 mdl;
    s16 baseMdl;
    s16 barrelMdl;
    s16 leverMdl;
    s16 particle;
    float rotY;
    float tilt;
    float prevRotY;
    s16 cursorMdl;
    Vec cursorPos;
    Vec cursorRot;
    M743_PLAYER *player;
    M743_SHOT shot[2];
    s32 shotLimit; /* never set in MP7: always 0 */
    s16 wait;
    s32 leverDir;
    s32 swayTimer;
    float leverTime;
} M743_CANNON;

typedef struct M743Weed_s {
    s16 idx;
    s16 mdl;
    s16 badMdl;
    s16 puffMdl;
    s16 *mot;
    s16 kind; /* 0 weed, 1 bad bulb */
    s32 state;
    s32 timer;
    s16 slot;
    s16 team;
    MGACTOR *actor;
    Vec pos;
    s32 wait;
} M743_WEED;

#define M743_WEED_NONE 0
#define M743_WEED_RISE 1
#define M743_WEED_IDLE 2
#define M743_WEED_DIE 3
#define M743_WEED_SINK 4
#define M743_BAD_RISE 5
#define M743_BAD_IDLE 6
#define M743_BAD_HIT 7
#define M743_BAD_SINK 8

typedef struct M743Garden_s {
    s16 team;
    s16 mdl;
    s16 baseMdl;
    Vec pos;
    Vec ofs; /* shake */
    u32 flags;
    s16 shakeTimer;
    s32 lock;
    s16 box;
    s16 motMode;
    s32 loopCnt;
    s16 stars;
    s16 starSpr[3];
    s16 starBgSpr[3];
    s16 grp;
    s16 popState;
    s16 popTimer;
    M743_CANNON *cannon[2];
    M743_PLAYER *player[2];
    s16 layout[M743_SLOT_NUM];
    s16 badHits;
    s16 weedNum;
} M743_GARDEN;

#define M743_GARDEN_SHAKE 2
#define M743_GARDEN_MOTION 4

typedef struct {
    s16 weeds;
    s16 bads;
} M743_ROUND;

/* ------------------------------------------------------------------ */
/* tables                                                              */

/* weeds and bad bulbs per round, picked in random order */
static const M743_ROUND m743RoundTbl[5] = { { 6, 2 }, { 5, 2 }, { 4, 2 }, { 3, 1 }, { 3, 3 } };

/* the gardens fill row by row before the game (1 weed, 2 bad bulb) */
typedef struct {
    s32 frame;
    s32 slot;
    s32 num;
    s32 type[4];
} M743_DEMOROW;
static const M743_DEMOROW m743DemoTbl[5] = {
    { 0, 0, 3, { 1, 2, 1, 0 } },
    { 0, 3, 4, { 1, 2, 1, 2 } },
    { 0, 7, 3, { 2, 1, 2, 0 } },
    { 0, 10, 4, { 2, 1, 2, 1 } },
    { 0, 14, 3, { 1, 2, 1, 0 } }
};

/* the winners' garden grows weeds row by row */
static const s16 m743CheerTbl[5][4] = {
    { 0, 1, 2, -1 }, { 3, 4, 5, 6 }, { 7, 8, 9, -1 }, { 10, 11, 12, 13 }, { 14, 15, 16, -1 }
};

static const Vec m743CannonPosTbl[4] = {
    { -540.0f, 150.0f, 800.0f }, { -200.0f, 150.0f, 800.0f },
    { 200.0f, 150.0f, 800.0f }, { 540.0f, 150.0f, 800.0f }
};
static char m743BarrelHook[4][10] = { "hook_hou0", "hook_hou1", "hook_hou2", "hook_hou3" };
static char m743LeverHook[4][12] = { "hook_lever0", "hook_lever1", "hook_lever2", "hook_lever3" };

static const s32 m743ComWaitTbl[4] = { 25, 25, 20, 10 };
static const s32 m743ComMissTbl[4] = { 50, 20, 20, 10 };

/* ------------------------------------------------------------------ */
/* state                                                               */

static void M743SeqInit(s16 mode, s16 frameNo);
static void M743SeqFadeIn(s16 mode, s16 frameNo);
static void M743SeqStart(s16 mode, s16 frameNo);
static void M743SeqMain(s16 mode, s16 frameNo);
static void M743SeqFinish(s16 mode, s16 frameNo);
static void M743SeqPreWin(s16 mode, s16 frameNo);
static void M743SeqWin(s16 mode, s16 frameNo);
static void M743SeqFadeOut(s16 mode, s16 frameNo);

static MGSEQ_PARAM m743SeqParam = {
    0, 0,
    M743SeqInit, M743SeqFadeIn, M743SeqStart, M743SeqMain, M743SeqFinish,
    M743SeqPreWin, M743SeqWin, M743SeqFadeOut, NULL
};

static OMOBJMAN *m743ObjMan;
static s32 m743Bgm = -1;
static s16 m743Light;
static Vec m743LightPos;
static Vec m743LightDir;
static GXColor m743LightCol;
static OMCAMERAVIEW m743CamView;
static s16 m743Mdl[M743_MDL_NUM];
static s16 m743ColMdl[2];
static s16 m743CharMot[4][7];
static s16 m743WeedMot[6];
static ANIMDATA *m743DustAnim;
static ANIMDATA *m743StarAnim;
static ANIMDATA *m743StarBgAnim;
static M743_PLAYER m743Player[4];
static M743_COM m743Com[4];
static M743_CANNON m743Cannon[4];
static M743_WEED m743Weed[M743_WEED_MAX];
static M743_GARDEN m743Garden[2];
static s32 m743SeqState;
static s32 m743Timer;
static s32 m743Frame;
static s32 m743CheerRow;
static s32 m743Counter; /* marker scale, cheer wait */
static s32 m743Round;
static s32 m743RoundState;
static MGTIMER *m743RoundTimer;
static s32 m743SwayOn; /* levers follow the aim */
static M743_ROUND m743Rounds[5];
static s32 m743Winner;
static s32 m743RoundWinner;

/* ------------------------------------------------------------------ */
/* small helpers                                                       */

static float M743Rate(s32 time, s32 len)
{
    return (float)time / (float)len;
}

static float M743EaseIn(s32 time, s32 len)
{
    return 1.0 - cos((M_PI * (0.5f * time)) / len);
}

static float M743EaseOut(s32 time, s32 len)
{
    return sin((M_PI * (0.5f * time)) / len);
}

static float M743EaseInOut(s32 time, s32 len)
{
    return 1.0 - (0.5 * (1.0 + cos((M_PI * time) / len)));
}

static float M743AngleWrap(float angle)
{
    while (angle >= 180.0f) {
        angle -= 360.0f;
    }
    while (angle < -180.0f) {
        angle += 360.0f;
    }
    return angle;
}

static void M743Lerp(Vec *out, Vec *a, Vec *b, float t)
{
    out->x = a->x + (t * (b->x - a->x));
    out->y = a->y + (t * (b->y - a->y));
    out->z = a->z + (t * (b->z - a->z));
}

/* offset (0, 0, z) turned by rotY degrees */
static void M743RotYVec(Vec *out, float z, float rotY)
{
    Mtx mtx;
    Vec v;

    v.x = 0.0f;
    v.y = 0.0f;
    v.z = z;
    PSMTXRotRad(mtx, 'Y', MTXDegToRad(rotY));
    PSMTXMultVec(mtx, &v, out);
}

/* sound placed by the model on screen; -1 when off screen */
static s32 M743FXPlay3D(s32 seNo, s16 mdl, s16 camBit)
{
    Vec pos;
    Vec scr;
    float z;
    s32 id;

    pos = Hu3DData[mdl].pos;
    Hu3D3Dto2D(&pos, camBit, &scr);
    if (scr.x < 0.0f || scr.x > M743_SCR_W) {
        return -1;
    }
    if (scr.y < 0.0f || scr.y > M743_SCR_H) {
        return -1;
    }
    id = HuAudFXPlay(seNo);
    if (id < 0) {
        return id;
    }
    HuAudFXPanning(id, (s16)((s32)(scr.x / (M743_SCR_W / (0x50 - 0x30))) + 0x30));
    z = 400.0f + pos.z;
    if (z < 0.0f) {
        z = 0.0f;
    } else if (z > 1200.0f) {
        z = 1200.0f;
    }
    HuAudFXVolSet(id, (s16)((s32)(z / (1200.0f / (0x7F - 0x68))) + 0x68));
    return id;
}

/* ------------------------------------------------------------------ */
/* forward declarations                                                */

static void M743MainProc(void);
static void M743CameraInit(void);
static void M743LightInit(void);
static void M743ModelInit(void);
static void M743PlayerInit(void);
static void M743GardenInit(void);
static void M743GardenMotSet(M743_GARDEN *garden, s16 mode);
static void M743GardenStarPop(s16 team, s16 stars);
static void M743GardenUpdate(void);
static void M743CannonInit(void);
static void M743CannonUpdate(void);
static void M743ShotUpdate(void);
static void M743ShotAllSplat(void);
static void M743WeedInit(void);
static M743_WEED *M743WeedCreate(s16 team, s16 slot);
static void M743WeedCreateUp(s16 team, s16 slot);
static M743_WEED *M743BadCreate(s16 team, s16 slot);
static void M743BadCreateUp(s16 team, s16 slot);
static void M743WeedSink(M743_WEED *weed);
static void M743BadSink(M743_WEED *weed);
static void M743WeedAllSink(void);
static void M743WeedUpdate(void);
static void M743RoundInit(void);
static void M743LayoutMake(s32 round);
static void M743LayoutSpawn(s16 team, s16 value);
static void M743ComInit(M743_COM *com);
static void M743ComReset(M743_COM *com);
static void M743ComUpdate(M743_COM *com);

/* ------------------------------------------------------------------ */
/* setup                                                               */

static const MP7SNDMAP m743FxMap[] = { { -1, -1 } };
static const MP7SNDMAP m743BgmMap[] = { { -1, -1 } };

void ObjectSetup(void)
{
    Mp7SndMapSet(m743FxMap, m743BgmMap);
    m743ObjMan = MgActorObjectSetup();
    HuPrcChildCreate(M743MainProc, 100, 0x3000, 0, m743ObjMan);
}

static void M743MainProc(void)
{
    MgSeqCreate(&m743SeqParam);
    while (1) {
        HuPrcVSleep();
    }
}

static void M743FrameUpdate(void)
{
    M743GardenUpdate();
    M743CannonUpdate();
    M743ShotUpdate();
    M743WeedUpdate();
    MgActorExec();
}

static void M743SeqInit(s16 mode, s16 frameNo)
{
    M743CameraInit();
    M743LightInit();
    M743ModelInit();
    M743PlayerInit();
    M743GardenInit();
    M743CannonInit();
    M743WeedInit();
    M743RoundInit();
    m743RoundTimer = MgTimerCreate(0);
    m743Bgm = -1;
    m743SeqState = 0;
    m743Timer = 0;
    m743Frame = 0;
    MgActorExec();
    MgSeqModeNext();
}

static void M743CameraInit(void)
{
    Vec eye = { 0.0f, 2050.0f, 2380.0f };
    Vec center = { 0.0f, 46.0f, 168.0f };
    Vec axisX = { 1.0f, 0.0f, 0.0f };
    Vec axisY = { 0.0f, 1.0f, 0.0f };
    Vec dir;

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 30.0f, 20.0f, 30000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    omAddObjEx(m743ObjMan, 0x7FDA, 0, 0, -1, omOutViewMulti)->work[0] = 1;
    PSVECSubtract(&eye, &center, &dir);
    m743CamView.zoom = PSVECMag(&dir);
    PSVECNormalize(&dir, &dir);
    m743CamView.center = center;
    m743CamView.rot.x = ((180.0f * (float)acos(PSVECDotProduct(&axisY, &dir))) / M_PI) - 90.0;
    m743CamView.rot.y = ((180.0f * (float)acos(PSVECDotProduct(&axisX, &dir))) / M_PI) - 90.0;
    m743CamView.rot.z = 0.0f;
    omCameraViewSetMulti(1, &m743CamView);
}

static void M743LightInit(void)
{
    m743LightPos.x = 0.0f;
    m743LightPos.y = 3200.0f;
    m743LightPos.z = 4000.0f;
    m743LightDir.x = 0.0f;
    m743LightDir.y = -1.6f;
    m743LightDir.z = -2.0f;
    m743LightCol.r = 255;
    m743LightCol.g = 255;
    m743LightCol.b = 255;
    m743LightCol.a = 0;
    PSVECNormalize(&m743LightDir, &m743LightDir);
    m743Light = Hu3DGLightCreateV(&m743LightPos, &m743LightDir, &m743LightCol);
    Hu3DGLightStaticSet(m743Light, 1);
}

static void M743ModelInit(void)
{
    s16 mdl;
    s32 i;

    for (i = 0; i < M743_MDL_NUM; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(m743MdlTbl[i], HU_MEMNUM_OVL, HEAP_MODEL));
        m743Mdl[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    }
    for (i = 0; i < 6; i++) {
        m743WeedMot[i] = Hu3DJointMotion(m743Mdl[M743_MDL_WEED],
            HuDataSelHeapReadNum(m743WeedMotTbl[i], HU_MEMNUM_OVL, HEAP_MODEL));
    }
    /* collision: the two garden beds */
    for (i = 0; i < 2; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(M743_DATA_COLMAP, HU_MEMNUM_OVL, HEAP_MODEL));
        m743ColMdl[i] = mdl;
        Hu3DModelPosSet(mdl, (i == 0) ? 400.0f : -400.0f, 100.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
    }
    m743DustAnim = HuSprAnimRead(HuDataSelHeapReadNum(M743_ANM_DUST, HU_MEMNUM_OVL, HEAP_MODEL));
    m743StarAnim = NULL;
    m743StarBgAnim = NULL;
    if (Mp7DataNum(M743_MP7_STAR_ON) != M743_MP7_STAR_ON) {
        m743StarAnim = HuSprAnimRead(HuDataSelHeapReadNum(Mp7DataNum(M743_MP7_STAR_ON), HU_MEMNUM_OVL, HEAP_MODEL));
        m743StarBgAnim = HuSprAnimRead(HuDataSelHeapReadNum(Mp7DataNum(M743_MP7_STAR_OFF), HU_MEMNUM_OVL, HEAP_MODEL));
    }
    MgActorColMapInit(m743ColMdl, 2, 0x40);
}

static void M743PlayerInit(void)
{
    s32 slotNum[2] = { 0, 0 };
    M743_PLAYER *player;
    M743_COM *com;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        player = &m743Player[i];
        player->playerNo = i;
        player->charNo = GWPlayerCfg[i].character;
        player->padNo = GWPlayerCfg[i].pad_idx;
        player->team = GWPlayerCfg[i].group % 2;
        player->slot = slotNum[player->team]++;
        m743Garden[player->team].player[player->slot] = player;
        com = &m743Com[i];
        player->com = com;
        com->isCom = GWPlayerCfg[i].iscom;
        com->dif = GWPlayerCfg[i].diff;
        com->player = player;
        M743ComInit(com);
        player->mdl = CharModelCreate(player->charNo, 2);
        for (j = 0; j < 7; j++) {
            m743CharMot[i][j] = CharMotionCreate(player->charNo, m743CharMotTbl[j]);
        }
        CharMotionDataClose(player->charNo);
        player->mot = m743CharMot[i];
        CharMotionSet(player->charNo, player->mot[M743_CMOT_LEVER]);
        CharModelAttrReset(player->charNo, HU3D_ATTR_DISPOFF);
        CharModelAttrSet(player->charNo, HU3D_MOTATTR_PAUSE);
        CharModelAttrReset(player->charNo, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(player->mdl, 1);
    }
    for (i = 0; i < 4; i++) {
        player = &m743Player[i];
        player->com->partner = m743Garden[player->team].player[(player->slot == 0) ? 1 : 0]->com;
    }
}

/* ------------------------------------------------------------------ */
/* gardens                                                             */

static void M743GardenInit(void)
{
    static const float boxX[2] = { 64.0f, 512.0f };
    M743_GARDEN *garden;
    float x;
    s16 mdl;
    s16 i;
    s32 team;
    Vec shadowPos = { 0.0f, 4900.0f, 1.0f };
    Vec shadowUp = { 0.0f, 1.0f, 0.0f };
    Vec shadowTarget = { 0.0f, 0.0f, 0.0f };

    for (team = 0; team < 2; team++) {
        garden = &m743Garden[team];
        garden->team = team;
        garden->flags = 0;
        garden->pos.x = (team == 0) ? -400.0f : 400.0f;
        garden->pos.y = 0.0f;
        garden->pos.z = 0.0f;
        garden->ofs.x = garden->ofs.y = garden->ofs.z = 0.0f;
        garden->lock = 1;
        garden->motMode = 0;
        garden->popState = 0;
        garden->stars = 0;
        garden->box = MgScoreBoxCreate(0x58, 0x30);
        if (team == 0) {
            MgScoreBoxColorSet(garden->box, 250, 0, 30);
        } else {
            MgScoreBoxColorSet(garden->box, 0, 50, 250);
        }
        MgScoreBoxPosSet(garden->box, boxX[team], 60.0f);
        MgScoreBoxDispSet(garden->box, 0);
        garden->grp = -1;
        for (i = 0; i < 3 && m743StarAnim != NULL; i++) {
            if (i == 0) {
                garden->grp = HuSprGrpCreate(6);
            }
            garden->starSpr[i] = HuSprCreate(m743StarAnim, 0x62, 0);
            garden->starBgSpr[i] = HuSprCreate(m743StarBgAnim, 0x63, 0);
            HuSprGrpMemberSet(garden->grp, i, garden->starSpr[i]);
            HuSprGrpMemberSet(garden->grp, i + 3, garden->starBgSpr[i]);
            x = ((60.0f + boxX[team]) - 12.0f) - 72.0f;
            HuSprPosSet(garden->grp, i, x + (24.0f * i), 60.0f);
            HuSprPosSet(garden->grp, i + 3, x + (24.0f * i), 60.0f);
            HuSprAttrSet(garden->grp, i, HUSPR_ATTR_DISPOFF);
            HuSprAttrSet(garden->grp, i + 3, HUSPR_ATTR_DISPOFF);
        }
        mdl = m743Mdl[M743_MDL_GARDEN + team];
        garden->mdl = mdl;
        Hu3DModelPosSetV(mdl, &garden->pos);
        Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
        mdl = m743Mdl[M743_MDL_GARDEN_BASE + team];
        garden->baseMdl = mdl;
        Hu3DModelPosSetV(mdl, &garden->pos);
        Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
    }
    mdl = m743Mdl[M743_MDL_STAGE];
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DShadowMultiCreate(15.0f, 4000.0f, 5000.0f, 1);
    Hu3DShadowMultiTPLvlSet(0.3f, 1);
    Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 1);
    Hu3DShadowMultiSizeSet(480, 1);
    Hu3DModelShadowMapSet(m743Garden[0].baseMdl);
    Hu3DModelShadowMapSet(m743Garden[1].baseMdl);
}

static void M743GardenShake(M743_GARDEN *garden)
{
    garden->shakeTimer = 30;
    garden->flags |= M743_GARDEN_SHAKE;
}

/* garden animation: 1 intro, 2 round start, 3 weed hit (twice), 4 bad hit,
   5 round won, 6 game won (loops) */
static void M743GardenMotSet(M743_GARDEN *garden, s16 mode)
{
    s16 mdl = garden->mdl;

    garden->motMode = mode;
    switch (mode) {
    case 1:
        Hu3DMotionStartEndSet(mdl, 0.0f, 139.0f);
        Hu3DMotionTimeSet(mdl, 0.0f);
        break;
    case 2:
        Hu3DMotionStartEndSet(mdl, 139.0f, 199.0f);
        Hu3DMotionTimeSet(mdl, 139.0f);
        break;
    case 3:
        Hu3DMotionStartEndSet(mdl, 209.0f, 239.0f);
        Hu3DMotionTimeSet(mdl, 209.0f);
        garden->loopCnt = 2;
        break;
    case 4:
        Hu3DMotionStartEndSet(mdl, 249.0f, 279.0f);
        Hu3DMotionTimeSet(mdl, 249.0f);
        break;
    case 5:
        Hu3DMotionStartEndSet(mdl, 289.0f, 349.0f);
        Hu3DMotionTimeSet(mdl, 289.0f);
        HuAudFXPlay(M743_SE_CHEER0 + garden->team);
        break;
    case 6:
        Hu3DMotionStartEndSet(mdl, 399.0f, 499.0f);
        Hu3DMotionTimeSet(mdl, 399.0f);
        break;
    }
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
    if (mode != 6) {
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
    } else {
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    }
    Hu3DMotionSpeedSet(mdl, (mode != 3) ? 1.0f : 2.0f);
    garden->flags |= M743_GARDEN_MOTION;
}

static void M743GardenStarPop(s16 team, s16 stars)
{
    M743_GARDEN *garden = &m743Garden[team];

    garden->stars = stars;
    if (garden->grp < 0) {
        HuAudFXPlay(M743_SE_STAR0 + team);
        return;
    }
    HuSprAttrReset(garden->grp, stars - 1, HUSPR_ATTR_DISPOFF);
    garden->popState = 1;
    garden->popTimer = 0;
}

static void M743GardenUpdate(void)
{
    M743_GARDEN *garden;
    Vec pos;
    float t;
    s32 team;

    for (team = 0; team < 2; team++) {
        garden = &m743Garden[team];
        if (garden->shakeTimer < 0) {
            garden->flags &= ~M743_GARDEN_SHAKE;
        }
        if (garden->flags & M743_GARDEN_SHAKE) {
            t = M743Rate(garden->shakeTimer, 30);
            garden->ofs.x = (5.0f + (5.0f * t)) * sin((M_PI * (2160.0f * t)) / 180.0);
            garden->ofs.y = 0.0f;
            garden->ofs.z = (10.0f + (10.0f * t)) * sin((M_PI * (1080.0f * t)) / 180.0);
            PSVECAdd(&garden->ofs, &garden->pos, &pos);
            Hu3DModelPosSetV(garden->mdl, &pos);
            Hu3DModelPosSetV(garden->baseMdl, &pos);
            garden->shakeTimer--;
        }
        if ((garden->flags & M743_GARDEN_MOTION) && Hu3DMotionEndCheck(garden->mdl) == 1) {
            if (garden->motMode == 3 && --garden->loopCnt != 0) {
                Hu3DMotionTimeSet(garden->mdl, 209.0f);
            } else {
                garden->motMode = 0;
                garden->flags &= ~M743_GARDEN_MOTION;
            }
        }
        if (garden->popState == 1) {
            t = M743EaseOut(garden->popTimer, 30);
            HuSprScaleSet(garden->grp, garden->stars - 1, 4.0 - (3.0 * t), 4.0 - (3.0 * t));
            HuSprTPLvlSet(garden->grp, garden->stars - 1, t);
            if (++garden->popTimer > 30) {
                garden->popState = 0;
                HuAudFXPlay(M743_SE_STAR0 + team);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* cannons                                                             */

static void M743ParticleHook(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx mtx);
static int M743ShotHitHook(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);

static void M743ParticleInit(M743_CANNON *cannon)
{
    HU3DPARTICLE *particle;
    HU3DPARTICLEDATA *data;
    s32 i;

    cannon->particle = Hu3DParticleCreate(m743DustAnim, M743_PARTICLE_NUM);
    Hu3DModelAttrSet(cannon->particle, HU3D_ATTR_DISPOFF);
    Hu3DModelLayerSet(cannon->particle, 1);
    Hu3DModelCameraSet(cannon->particle, 1);
    Hu3DParticleColSet(cannon->particle, 0xE0, 0xE0, 0xE0);
    Hu3DParticleScaleSet(cannon->particle, 1.0f);
    Hu3DParticleBlendModeSet(cannon->particle, 0);
    Hu3DParticleTPLvlSet(cannon->particle, 1.0f);
    Hu3DParticleHookSet(cannon->particle, M743ParticleHook);
    particle = Hu3DData[cannon->particle].hookData;
    particle->work = cannon;
    data = particle->data;
    for (i = 0; i < M743_PARTICLE_NUM; i++, data++) {
        data->scale = 0.0f;
        data->time = 0;
        data->parManId = 0;
    }
}

static void M743ParticleHook(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx mtx)
{
    HU3DPARTICLEDATA *data = particle->data;
    M743_CANNON *cannon;
    s32 done = 0;
    s32 i;

    for (i = 0; i < M743_PARTICLE_NUM; i++, data++) {
        if (data->time == 0) {
            continue;
        }
        data->parManId++;
        if (data->parManId > 30) {
            data->time = 0;
            done = 1;
        } else {
            PSVECAdd(&data->pos, &data->vel, &data->pos);
            PSVECScale(&data->vel, &data->vel, 0.98f);
            data->scale *= 1.01;
            data->color.a = 255.0f - (255.0f * M743Rate(data->parManId, 30));
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3DPARTICLEDATA));
    if (done) {
        cannon = particle->work;
        Hu3DModelAttrSet(cannon->particle, HU3D_ATTR_DISPOFF);
    }
}

/* a ring of smoke at the muzzle */
static void M743ParticleBurst(M743_CANNON *cannon, Vec *pos)
{
    HU3DPARTICLE *particle = Hu3DData[cannon->particle].hookData;
    HU3DPARTICLEDATA *data = particle->data;
    float speed;
    float angle;
    s32 i;

    for (i = 0; i < M743_PARTICLE_NUM; i++, data++) {
        data->time = 1;
        data->parManId = 0;
        speed = 4.0 + (0.2 * sin((M_PI * frandmod(180)) / 180.0));
        angle = ((360.0f * i) * 0.0625f) + (15.0 * sin((M_PI * frandmod(180)) / 180.0));
        data->pos.x = 35.0 * cos((M_PI * angle) / 180.0);
        data->pos.y = 35.0 * sin((M_PI * angle) / 180.0);
        data->pos.z = 0.0f;
        data->vel.x = speed * cos((M_PI * angle) / 180.0);
        data->vel.y = speed * sin((M_PI * angle) / 180.0);
        data->vel.z = 1.0f;
        data->zRot = 0.0f;
        data->scale = 100.0f;
    }
    Hu3DModelAttrReset(cannon->particle, HU3D_ATTR_DISPOFF);
    Hu3DModelScaleSet(cannon->particle, 1.0f, 1.0f, 1.0f);
    Hu3DModelRotSet(cannon->particle, -cannon->tilt, cannon->rotY, 0.0f);
    Hu3DModelPosSet(cannon->particle, pos->x, 35.0f + pos->y, pos->z);
}

static void M743CannonInit(void)
{
    M743_CANNON *cannon;
    M743_SHOT *shot;
    M743_PLAYER *player;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        cannon = &m743Cannon[i];
        cannon->idx = i;
        cannon->team = i / 2;
        cannon->slot = i % 2;
        cannon->pos = m743CannonPosTbl[i];
        cannon->swayTimer = frandmod(90);
        cannon->leverDir = 0;
        cannon->leverTime = 11.0f;
        m743Garden[cannon->team].cannon[cannon->slot] = cannon;
        cannon->mdl = m743Mdl[M743_MDL_CANNON + i];
        Hu3DModelPosSet(cannon->mdl, cannon->pos.x, 0.0f, cannon->pos.z);
        Hu3DModelAttrReset(cannon->mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelLayerSet(cannon->mdl, 1);
        cannon->baseMdl = Hu3DModelLink(m743Mdl[M743_MDL_CANNON_BASE]);
        Hu3DModelPosSet(cannon->baseMdl, cannon->pos.x, 0.0f, cannon->pos.z);
        Hu3DModelAttrReset(cannon->baseMdl, HU3D_ATTR_DISPOFF);
        Hu3DModelLayerSet(cannon->baseMdl, 1);
        cannon->barrelMdl = Hu3DModelLink(m743Mdl[M743_MDL_BARREL + i]);
        Hu3DModelHookSet(cannon->mdl, m743BarrelHook[i], cannon->barrelMdl);
        Hu3DModelAttrReset(cannon->barrelMdl, HU3D_ATTR_DISPOFF);
        Hu3DModelRotSet(cannon->barrelMdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelLayerSet(cannon->barrelMdl, 1);
        cannon->leverMdl = Hu3DModelLink(m743Mdl[M743_MDL_LEVER]);
        Hu3DModelHookSet(cannon->mdl, m743LeverHook[i], cannon->leverMdl);
        Hu3DModelAttrReset(cannon->leverMdl, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(cannon->leverMdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(cannon->leverMdl, HU3D_MOTATTR_LOOP);
        cannon->cursorMdl = Hu3DModelLink(m743Mdl[M743_MDL_CURSOR + i]);
        cannon->cursorPos.x = cannon->pos.x;
        cannon->cursorPos.y = 150.0f - cannon->slot;
        cannon->cursorPos.z = 430.0f;
        cannon->cursorRot.x = cannon->cursorRot.y = cannon->cursorRot.z = 0.0f;
        Hu3DModelLayerSet(cannon->cursorMdl, 1);
        Hu3DModelPosSetV(cannon->cursorMdl, &cannon->cursorPos);
        Hu3DModelRotSetV(cannon->cursorMdl, &cannon->cursorRot);
        Hu3DModelShadowSet(cannon->cursorMdl);
        cannon->shotLimit = 0;
        for (j = 0; j < 2; j++) {
            shot = &cannon->shot[j];
            shot->id = j + (i * 2);
            shot->state = 0;
            shot->ballMdl = Hu3DModelLink(m743Mdl[M743_MDL_BALL + cannon->team]);
            shot->boomMdl = Hu3DModelLink(m743Mdl[M743_MDL_BOOM]);
            shot->splatMdl = Hu3DModelLink(m743Mdl[M743_MDL_SPLAT]);
            shot->badBoomMdl = Hu3DModelLink(m743Mdl[M743_MDL_BADBOOM]);
            Hu3DModelLayerSet(shot->splatMdl, 1);
            Hu3DModelLayerSet(shot->badBoomMdl, 1);
            Hu3DModelShadowSet(shot->ballMdl);
        }
        cannon->player = NULL;
        for (j = 0; j < 4; j++) {
            player = &m743Player[j];
            if (cannon->team == player->team && cannon->slot == player->slot) {
                cannon->player = player;
                player->com->cannon = cannon;
            }
        }
        Hu3DModelPosSetV(cannon->player->mdl, &cannon->pos);
        Hu3DModelRotSet(cannon->player->mdl, 0.0f, -180.0f, 0.0f);
        M743ParticleInit(cannon);
    }
}

static void M743CursorClamp(Vec *out, s16 team, Vec *pos)
{
    if (team == 0) {
        if (pos->x < -627.5f) {
            pos->x = -627.5f;
        }
        if (pos->x > -172.5f) {
            pos->x = -172.5f;
        }
    } else {
        if (pos->x < 172.5f) {
            pos->x = 172.5f;
        }
        if (pos->x > 627.5f) {
            pos->x = 627.5f;
        }
    }
    if (pos->z < -330.0f) {
        pos->z = -330.0f;
    }
    if (pos->z > 430.0f) {
        pos->z = 430.0f;
    }
    *out = *pos;
}

/* stick moves the target; cannon and rider turn to face it */
static void M743CannonAim(M743_CANNON *cannon)
{
    M743_PLAYER *player = cannon->player;
    Vec move;
    Vec dir;
    Vec pos;

    if (m743Garden[cannon->team].lock == 0) {
        if (player->com->isCom == 0) {
            move.x = 0.17857143f * HuPadStkX[player->padNo];
            move.y = 0.0f;
            move.z = -(0.17857143f * HuPadStkY[player->padNo]);
        } else {
            move.x = 0.17857143f * player->com->stkX;
            move.y = 0.0f;
            move.z = -(0.17857143f * player->com->stkY);
        }
    } else {
        move.x = move.y = move.z = 0.0f;
    }
    PSVECAdd(&cannon->cursorPos, &move, &cannon->cursorPos);
    pos = cannon->cursorPos;
    M743CursorClamp(&cannon->cursorPos, cannon->team, &pos);
    Hu3DModelPosSetV(cannon->cursorMdl, &cannon->cursorPos);
    PSVECSubtract(&cannon->cursorPos, &cannon->pos, &dir);
    dir.y = 0.0f;
    cannon->rotY = M743AngleWrap(180.0 * (atan2(dir.x, dir.z) / M_PI));
    Hu3DModelRotSet(cannon->mdl, 0.0f, cannon->rotY - 180.0f, 0.0f);
    M743RotYVec(&pos, -60.0f, cannon->rotY);
    PSVECAdd(&cannon->pos, &pos, &pos);
    Hu3DModelPosSetV(player->mdl, &pos);
    Hu3DModelRotSet(player->mdl, 0.0f, cannon->rotY, 0.0f);
    cannon->tilt = 20.0f + (25.0f * M743Rate((s32)(430.0f - cannon->cursorPos.z), 760));
    Hu3DModelRotSet(cannon->barrelMdl, cannon->tilt, 0.0f, 0.0f);
}

/* the rider pushes the lever the way the cannon turns */
static void M743LeverUpdate(M743_CANNON *cannon)
{
    s16 mdl = cannon->player->mdl;
    float delta;

    delta = cannon->prevRotY - cannon->rotY;
    cannon->prevRotY = cannon->rotY;
    if (delta < 0.0f) {
        cannon->leverDir = 1;
    } else if (delta > 0.0f) {
        cannon->leverDir = 2;
    } else {
        cannon->leverDir = 0;
    }
    switch (cannon->leverDir) {
    case 0:
        if (cannon->leverTime < 11.0f) {
            cannon->leverTime += 1.0f;
        } else if (cannon->leverTime > 11.0f) {
            cannon->leverTime -= 1.0f;
        }
        Hu3DMotionTimeSet(mdl, cannon->leverTime);
        Hu3DMotionTimeSet(cannon->leverMdl, cannon->leverTime);
        if (cannon->leverTime == 11.0f) {
            Hu3DModelScaleSet(mdl, 1.0f,
                0.98f - (0.02 * sin((M_PI * (360.0f * M743Rate(cannon->swayTimer, 90))) / 180.0)), 1.0f);
            if (cannon->swayTimer < 90) {
                cannon->swayTimer++;
            } else {
                cannon->swayTimer = 0;
            }
        }
        break;
    case 1:
        if (cannon->leverTime > 0.0f) {
            cannon->leverTime -= 1.0f;
            Hu3DMotionTimeSet(mdl, cannon->leverTime);
            Hu3DMotionTimeSet(cannon->leverMdl, cannon->leverTime);
        }
        break;
    case 2:
        if (cannon->leverTime < 20.0f) {
            cannon->leverTime += 1.0f;
            Hu3DMotionTimeSet(mdl, cannon->leverTime);
            Hu3DMotionTimeSet(cannon->leverMdl, cannon->leverTime);
        }
        break;
    }
}

/* A fires: the ball flies a curve through three points to the target */
static s32 M743CannonFire(M743_CANNON *cannon)
{
    M743_PLAYER *player = cannon->player;
    M743_SHOT *shot = NULL;
    MGACTOR_PARAM param;
    Vec ofs;
    Vec dir;
    float dist;
    float height;
    s32 press = 0;
    s32 i;

    if (cannon->wait != 0) {
        cannon->wait--;
        return 0;
    }
    if (player->com->isCom == 0) {
        if (HuPadBtnDown[player->padNo] & PAD_BUTTON_A) {
            press = 1;
        }
    } else if (player->com->btn & PAD_BUTTON_A) {
        press = 1;
    }
    if (cannon->shotLimit >= 2) {
        return 0;
    }
    if (press == 0 || m743Garden[cannon->team].lock == 1) {
        return 0;
    }
    for (i = 0; i < 2; i++) {
        if (cannon->shot[i].state == 0) {
            shot = &cannon->shot[i];
            break;
        }
    }
    if (shot == NULL) {
        return 0;
    }
    omVibrate(player->playerNo, 20, 4, 4);
    HuAudFXPlay(M743_SE_FIRE0 + cannon->idx);
    cannon->wait = 45;
    shot->state = 1;
    shot->shotHit = 0;
    shot->cannon = cannon;
    M743RotYVec(&ofs, 150.0f, cannon->rotY);
    ofs.y = 35.0f * M743Rate((s32)(cannon->tilt - 20.0f), 25);
    PSVECAdd(&cannon->pos, &ofs, &shot->p[0]);
    shot->p[2] = cannon->cursorPos;
    PSVECSubtract(&shot->p[2], &shot->p[0], &dir);
    dist = PSVECMag(&dir);
    height = (dist - 150.0f) * 0.5f;
    M743Lerp(&shot->p[1], &shot->p[0], &shot->p[2], 0.7f);
    shot->p[1].y = shot->p[0].y + height;
    shot->key[0] = 0.0f;
    shot->key[1] = 0.7f;
    shot->key[2] = 1.0f;
    dir.x = 0.0f;
    dir.y = height;
    dir.z = dist;
    PSVECNormalize(&dir, &dir);
    PSVECScale(&dir, &dir, 30.0f);
    shot->dt = 1.0f / (dist / dir.z);
    shot->t = 0.0f;
    shot->pos = shot->p[0];
    param.height = 70.0f;
    param.radius = 35.0f;
    param.param = shot->id;
    param.type = 6;
    param.narrowHook = M743ShotHitHook;
    param.attr = 0;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    shot->actor = MgActorCreate(&param, shot->ballMdl);
    if (shot->actor == NULL) {
        shot->state = 0;
        return 0;
    }
    MgActorPosSet(shot->actor, &shot->pos);
    MgActorGravitySet(shot->actor, 0.0f);
    Hu3DModelAttrReset(shot->ballMdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(cannon->barrelMdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(cannon->barrelMdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(cannon->barrelMdl, 8.0f);
    Hu3DModelAttrReset(cannon->cursorMdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(cannon->cursorMdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(cannon->cursorMdl, 0.0f);
    M743ParticleBurst(cannon, &shot->p[0]);
    return 1;
}

static void M743CannonUpdate(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        M743CannonAim(&m743Cannon[i]);
        if (m743SwayOn == 1) {
            M743LeverUpdate(&m743Cannon[i]);
        }
        M743CannonFire(&m743Cannon[i]);
    }
}

/* ------------------------------------------------------------------ */
/* shots                                                               */

static void M743ShotSplat(M743_SHOT *shot)
{
    shot->state = 2;
    Hu3DModelAttrSet(shot->ballMdl, HU3D_ATTR_DISPOFF);
    MgPlayerColDisable(shot->actor);
    Hu3DModelPosSet(shot->splatMdl, shot->pos.x, 35.0f + shot->pos.y, shot->pos.z);
    Hu3DModelAttrReset(shot->splatMdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(shot->splatMdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(shot->splatMdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(shot->splatMdl, 0.0f);
    M743FXPlay3D(M743_SE_SPLAT, shot->splatMdl, 1);
}

/* round over: every ball still in the air splats */
static void M743ShotAllSplat(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            if (m743Cannon[i].shot[j].state == 1) {
                M743ShotSplat(&m743Cannon[i].shot[j]);
            }
        }
    }
}

/* hit flash between the ball and what it hit */
static void M743ShotBoom(M743_SHOT *shot, M743_WEED *weed)
{
    Vec pos;
    Vec dir;

    shot->state = 3;
    Hu3DModelAttrSet(shot->ballMdl, HU3D_ATTR_DISPOFF);
    MgPlayerColDisable(shot->actor);
    pos = shot->pos;
    pos.y += 35.0f;
    PSVECSubtract(&weed->pos, &shot->pos, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECScale(&dir, &dir, 35.0f);
    PSVECAdd(&pos, &dir, &pos);
    Hu3DModelPosSetV(shot->boomMdl, &pos);
    Hu3DModelAttrReset(shot->boomMdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(shot->boomMdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(shot->boomMdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(shot->boomMdl, 0.0f);
}

static void M743BadBoom(M743_SHOT *shot, M743_WEED *weed)
{
    s16 mdl = shot->badBoomMdl;

    Hu3DMotionTimeSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
    Hu3DModelPosSet(mdl, weed->pos.x, 100.0f + weed->pos.y, weed->pos.z);
}

static void M743WeedHit(M743_WEED *weed);
static void M743WeedPuff(M743_WEED *weed);
static void M743BadHit(M743_WEED *weed);

static int M743ShotHitHook(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    M743_CANNON *cannon = &m743Cannon[a->paramB / 2];
    M743_SHOT *shot = &cannon->shot[a->paramB % 2];
    M743_GARDEN *garden;
    M743_WEED *weed;
    s32 ok = 1;

    if (b->paramB >= 0x2A && shot->state == 1) {
        /* a bad bulb: shake the garden and grow three more weeds */
        weed = &m743Weed[b->paramB - 0x2A];
        if (weed->state == M743_BAD_RISE && weed->timer < 6) {
            ok = 0;
        }
        if (ok && weed->state != M743_BAD_HIT) {
            M743ShotBoom(shot, weed);
            M743BadBoom(shot, weed);
            M743BadHit(weed);
            garden = &m743Garden[weed->team];
            M743GardenShake(garden);
            M743GardenMotSet(garden, 4);
            M743LayoutSpawn(weed->team, garden->badHits + 2);
            garden->badHits++;
            omVibrate(m743Garden[cannon->team].player[0]->playerNo, 20, 20, 0);
            omVibrate(m743Garden[cannon->team].player[1]->playerNo, 20, 20, 0);
            HuAudFXPlay(M743_SE_ROUND);
        }
    } else if (b->paramB >= 8 && shot->state == 1) {
        weed = &m743Weed[b->paramB - 8];
        if (weed->state == M743_WEED_RISE) {
            /* a rising weed only counts once the ball is below its top */
            if (weed->timer < 6) {
                ok = 0;
            } else if (shot->pos.y > (float)(s32)(-30.0f + (180.0f * M743EaseOut(weed->timer - 1, 15)))) {
                ok = 0;
            }
        }
        if (ok && weed->state != M743_WEED_DIE) {
            M743ShotBoom(shot, weed);
            M743WeedHit(weed);
            M743WeedPuff(weed);
            garden = &m743Garden[weed->team];
            M743GardenMotSet(garden, 3);
            garden->weedNum--;
        } else {
            M743ShotSplat(shot);
        }
    } else if (b->paramB < 8) {
        /* two balls collide */
        M743ShotSplat(shot);
        shot->shotHit = 1;
    }
    return 0;
}

static void M743ShotUpdate(void)
{
    M743_SHOT *shot;
    Vec pos;
    float t;
    float t0;
    float t1;
    float t2;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            shot = &m743Cannon[i].shot[j];
            switch (shot->state) {
            case 1:
                if (shot->actor->colGroundAttr != 0) {
                    M743ShotSplat(shot);
                } else if (shot->t == 1.0f) {
                    /* past the target: keep falling */
                    shot->vel.y *= 1.05f;
                    shot->vel.x *= 0.9f;
                    shot->vel.z *= 0.9f;
                    PSVECAdd(&shot->pos, &shot->vel, &shot->pos);
                    MgActorPosSetRaw(shot->actor, &shot->pos);
                } else {
                    t = shot->t;
                    t0 = shot->key[0];
                    t1 = shot->key[1];
                    t2 = shot->key[2];
                    pos.x = shot->p[0].x + (t * (shot->p[2].x - shot->p[0].x));
                    pos.z = shot->p[0].z + (t * (shot->p[2].z - shot->p[0].z));
                    pos.y = (shot->p[0].y * ((t - t1) / (t0 - t1)) * ((t - t2) / (t0 - t2)))
                        + (shot->p[1].y * ((t - t0) / (t1 - t0)) * ((t - t2) / (t1 - t2)))
                        + (shot->p[2].y * ((t - t0) / (t2 - t0)) * ((t - t1) / (t2 - t1)));
                    MgActorPosSetRaw(shot->actor, &pos);
                    shot->t += shot->dt;
                    if (shot->t > 1.0f) {
                        shot->t = 1.0f;
                        PSVECSubtract(&pos, &shot->pos, &shot->vel);
                    }
                    shot->pos = pos;
                }
                break;
            case 2:
                if (Hu3DMotionEndCheck(shot->splatMdl) == 1) {
                    Hu3DModelAttrSet(shot->splatMdl, HU3D_ATTR_DISPOFF);
                    shot->state = 0;
                }
                break;
            case 3:
                if (Hu3DMotionEndCheck(shot->boomMdl) == 1) {
                    Hu3DModelAttrSet(shot->boomMdl, HU3D_ATTR_DISPOFF);
                    shot->state = 0;
                }
                break;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* weeds                                                               */

static void M743WeedInit(void)
{
    M743_WEED *weed;
    s16 i;

    for (i = 0; i < M743_WEED_MAX; i++) {
        weed = &m743Weed[i];
        weed->idx = i;
        weed->mot = m743WeedMot;
        weed->slot = -1;
        weed->team = -1;
        weed->state = M743_WEED_NONE;
        weed->kind = 0;
        weed->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(m743MdlTbl[M743_MDL_WEED], HU_MEMNUM_OVL, HEAP_MODEL));
        Hu3DModelAttrSet(weed->mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelShadowMapSet(weed->mdl);
        weed->badMdl = Hu3DModelLink(m743Mdl[M743_MDL_BAD]);
        Hu3DModelAttrSet(weed->badMdl, HU3D_ATTR_DISPOFF);
        Hu3DModelShadowMapSet(weed->badMdl);
        weed->puffMdl = Hu3DModelLink(m743Mdl[M743_MDL_PUFF]);
        Hu3DModelAttrSet(weed->puffMdl, HU3D_ATTR_DISPOFF);
    }
}

static M743_WEED *M743WeedFree(void)
{
    s32 i;

    for (i = 0; i < M743_WEED_MAX; i++) {
        if (m743Weed[i].state == M743_WEED_NONE) {
            return &m743Weed[i];
        }
    }
    return NULL;
}

/* 17 spots per garden in rows of 3, 4, 3, 4, 3 */
static void M743SlotPosGet(Vec *out, s16 team, s16 slot)
{
    if (slot < 3) {
        out->x = -160.0f + (160.0f * slot);
        out->z = -360.0f;
    } else if (slot < 7) {
        out->x = -240.0f + (160.0f * (slot - 3));
        out->z = -180.0f;
    } else if (slot < 10) {
        out->x = -160.0f + (160.0f * (slot - 7));
        out->z = 0.0f;
    } else if (slot < 14) {
        out->x = -240.0f + (160.0f * (slot - 10));
        out->z = 180.0f;
    } else {
        out->x = -160.0f + (160.0f * (slot - 14));
        out->z = 360.0f;
    }
    out->x += (team == 0) ? -400.0f : 400.0f;
    out->y = 0.0f;
}

static void M743WeedActorCreate(M743_WEED *weed)
{
    MGACTOR_PARAM param;
    Vec pos;
    Vec rot;
    s16 mdl;

    param.height = 150.0f;
    param.radius = 50.0f;
    param.param = (weed->kind == 0) ? (weed->idx + 8) : (weed->idx + 0x2A);
    param.type = 7;
    param.narrowHook = NULL;
    param.attr = 2;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    mdl = (weed->kind == 0) ? weed->mdl : weed->badMdl;
    Hu3DModelPosGet(mdl, &pos);
    Hu3DModelRotGet(mdl, &rot);
    weed->actor = MgActorCreate(&param, mdl);
    if (weed->actor == NULL) {
        return;
    }
    MgActorPosSet(weed->actor, &pos);
    MgActorRotYSet(weed->actor, rot.y);
    weed->actor->gravity = 0.0f;
}

/* a weed grows out of the ground */
static M743_WEED *M743WeedCreate(s16 team, s16 slot)
{
    M743_WEED *weed = M743WeedFree();

    if (weed == NULL) {
        return NULL;
    }
    weed->state = M743_WEED_RISE;
    weed->team = team;
    weed->kind = 0;
    weed->timer = 0;
    weed->wait = frandmod(300) + 30;
    weed->slot = slot;
    M743SlotPosGet(&weed->pos, team, slot);
    weed->pos.y = -50.0f;
    Hu3DModelPosSetV(weed->mdl, &weed->pos);
    Hu3DMotionSet(weed->mdl, weed->mot[M743_WMOT_SINK]);
    Hu3DMotionTimeSet(weed->mdl, 15.0f);
    Hu3DModelAttrReset(weed->mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(weed->mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(weed->mdl, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(weed->mdl, HU3D_MOTATTR_REV);
    M743WeedActorCreate(weed);
    return weed;
}

/* a weed that is already up */
static void M743WeedCreateUp(s16 team, s16 slot)
{
    M743_WEED *weed = M743WeedCreate(team, slot);

    if (weed == NULL) {
        return;
    }
    Hu3DMotionTimeSet(weed->mdl, 0.0f);
    weed->timer = 15;
}

static void M743WeedSink(M743_WEED *weed)
{
    if (weed->actor != NULL) {
        MgPlayerColDisable(weed->actor);
    }
    if (weed->state == M743_WEED_RISE) {
        Hu3DModelAttrReset(weed->mdl, HU3D_MOTATTR_LOOP);
    } else {
        Hu3DMotionShiftSet(weed->mdl, weed->mot[M743_WMOT_SINK], 0.0f, 8.0f, 0);
    }
    Hu3DModelAttrReset(weed->mdl, HU3D_MOTATTR_REV);
    weed->state = M743_WEED_SINK;
}

static void M743WeedHit(M743_WEED *weed)
{
    if (weed->state == M743_WEED_RISE) {
        M743WeedSink(weed);
    } else {
        Hu3DMotionSet(weed->mdl, weed->mot[M743_WMOT_DIE]);
        Hu3DModelAttrReset(weed->mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(weed->mdl, HU3D_MOTATTR_REV);
    }
    weed->timer = 30;
    weed->state = M743_WEED_DIE;
    M743FXPlay3D(M743_SE_WEEDHIT, weed->mdl, 1);
}

static void M743WeedPuff(M743_WEED *weed)
{
    Hu3DMotionTimeSet(weed->puffMdl, 0.0f);
    Hu3DModelAttrReset(weed->puffMdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(weed->puffMdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(weed->puffMdl, HU3D_MOTATTR_LOOP);
    Hu3DModelPosSet(weed->puffMdl, weed->pos.x, 1.0f + weed->pos.y, weed->pos.z);
}

/* a bad bulb grows out of the ground */
static M743_WEED *M743BadCreate(s16 team, s16 slot)
{
    M743_WEED *weed = M743WeedFree();

    if (weed == NULL) {
        return NULL;
    }
    weed->state = M743_BAD_RISE;
    weed->kind = 1;
    weed->team = team;
    weed->timer = 0;
    weed->slot = slot;
    M743SlotPosGet(&weed->pos, team, slot);
    weed->pos.y = -50.0f;
    Hu3DModelPosSetV(weed->badMdl, &weed->pos);
    Hu3DMotionTimeSet(weed->badMdl, 0.0f);
    Hu3DModelAttrSet(weed->badMdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(weed->badMdl, HU3D_ATTR_DISPOFF);
    M743WeedActorCreate(weed);
    return weed;
}

static void M743BadCreateUp(s16 team, s16 slot)
{
    M743_WEED *weed = M743BadCreate(team, slot);

    if (weed != NULL) {
        weed->timer = 15;
    }
}

static void M743BadSink(M743_WEED *weed)
{
    if (weed->actor != NULL) {
        MgPlayerColDisable(weed->actor);
    }
    weed->state = M743_BAD_SINK;
}

static void M743BadHit(M743_WEED *weed)
{
    if (weed->actor != NULL) {
        MgPlayerColDisable(weed->actor);
    }
    Hu3DModelAttrReset(weed->badMdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(weed->badMdl, HU3D_MOTATTR_LOOP);
    weed->state = M743_BAD_HIT;
    weed->timer = 6;
    M743FXPlay3D(M743_SE_BADHIT, weed->badMdl, 1);
}

/* everything still standing goes back into the ground */
static void M743WeedAllSink(void)
{
    M743_WEED *weed;
    s32 i;

    for (i = 0; i < M743_WEED_MAX; i++) {
        weed = &m743Weed[i];
        if (weed->state == M743_WEED_IDLE || weed->state == M743_WEED_RISE) {
            M743WeedSink(weed);
        } else if (weed->state == M743_BAD_IDLE || weed->state == M743_BAD_RISE) {
            M743BadSink(weed);
        }
    }
}

static void M743WeedFollow(M743_WEED *weed, Vec *ofs, Vec *out)
{
    out->x = weed->pos.x + ofs->x;
    out->y = weed->pos.y;
    out->z = weed->pos.z + ofs->z;
}

static void M743WeedUpdate(void)
{
    M743_WEED *weed;
    M743_GARDEN *garden;
    Vec pos;
    float scale;
    s32 i;

    for (i = 0; i < M743_WEED_MAX; i++) {
        weed = &m743Weed[i];
        if (weed->state == M743_WEED_NONE) {
            continue;
        }
        garden = &m743Garden[(weed->team >= 0) ? weed->team : 0];
        switch (weed->state) {
        case M743_WEED_RISE:
            weed->pos.y = -50.0f + (50.0f * M743Rate(weed->timer, 15));
            PSVECAdd(&garden->ofs, &weed->pos, &pos);
            MgActorPosSetRaw(weed->actor, &pos);
            if (weed->timer < 15) {
                weed->timer++;
            }
            if (Hu3DMotionEndCheck(weed->mdl) == 1) {
                weed->state = M743_WEED_IDLE;
                if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
                    Hu3DMotionShiftSet(weed->mdl, weed->mot[M743_WMOT_IDLE], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                } else {
                    Hu3DMotionSet(weed->mdl, weed->mot[M743_WMOT_IDLE]);
                }
                Hu3DModelAttrReset(weed->mdl, HU3D_MOTATTR_REV);
            }
            break;
        case M743_WEED_SINK:
            weed->pos.y = -50.0f + (50.0f * M743Rate(weed->timer, 15));
            PSVECAdd(&garden->ofs, &weed->pos, &pos);
            Hu3DModelPosSetV(weed->mdl, &pos);
            if (weed->timer != 0) {
                weed->timer--;
            }
            if (weed->mot[M743_WMOT_SINK] == Hu3DMotionIDGet(weed->mdl) && Hu3DMotionEndCheck(weed->mdl) == 1) {
                weed->state = M743_WEED_NONE;
                weed->team = -1;
                Hu3DModelAttrSet(weed->mdl, HU3D_ATTR_DISPOFF);
            }
            break;
        case M743_WEED_IDLE:
            if (weed->mot[M743_WMOT_IDLE] == Hu3DMotionIDGet(weed->mdl)) {
                if (weed->wait != 0) {
                    weed->wait--;
                } else if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
                    /* now and then a weed sways or shakes */
                    if (frandmod(2) != 0) {
                        Hu3DMotionShiftSet(weed->mdl, weed->mot[M743_WMOT_SWAY], 6.0f, 4.0f, HU3D_MOTATTR_LOOP);
                    } else {
                        Hu3DMotionSet(weed->mdl, weed->mot[M743_WMOT_SHAKE]);
                        Hu3DMotionTimeSet(weed->mdl, 0.0f);
                        Hu3DModelAttrSet(weed->mdl, HU3D_MOTATTR_LOOP);
                    }
                    Hu3DModelAttrReset(weed->mdl, HU3D_MOTATTR_REV);
                    weed->wait = frandmod(60) + 30;
                }
            } else if (weed->wait == 0) {
                Hu3DMotionShiftSet(weed->mdl, weed->mot[M743_WMOT_IDLE], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                weed->wait = frandmod(300) + 30;
            } else {
                weed->wait--;
            }
            if (garden->flags & M743_GARDEN_SHAKE) {
                M743WeedFollow(weed, &garden->ofs, &pos);
                MgActorPosSetRaw(weed->actor, &pos);
            }
            break;
        case M743_WEED_DIE:
            weed->pos.y = -50.0f + (50.0f * M743Rate(weed->timer, 30));
            PSVECAdd(&garden->ofs, &weed->pos, &pos);
            Hu3DModelPosSetV(weed->mdl, &pos);
            if (weed->timer != 0) {
                weed->timer--;
            }
            if ((weed->mot[M743_WMOT_DIE] == Hu3DMotionIDGet(weed->mdl) || weed->mot[M743_WMOT_SINK] == Hu3DMotionIDGet(weed->mdl))
                && Hu3DMotionEndCheck(weed->mdl) == 1) {
                if (weed->actor != NULL) {
                    MgPlayerColDisable(weed->actor);
                }
                weed->state = M743_WEED_NONE;
                weed->team = -1;
                Hu3DModelAttrSet(weed->mdl, HU3D_ATTR_DISPOFF);
            }
            break;
        case M743_BAD_RISE:
            weed->pos.y = -180.0f + (180.0f * M743EaseOut(weed->timer, 15));
            PSVECAdd(&garden->ofs, &weed->pos, &pos);
            MgActorPosSetRaw(weed->actor, &pos);
            scale = 0.5f + (0.5f * M743Rate(weed->timer, 15));
            Hu3DModelScaleSet(weed->badMdl, scale, 1.0f, scale);
            if (weed->timer < 15) {
                weed->timer++;
            } else {
                weed->state = M743_BAD_IDLE;
            }
            break;
        case M743_BAD_IDLE:
            if (garden->flags & M743_GARDEN_SHAKE) {
                M743WeedFollow(weed, &garden->ofs, &pos);
                MgActorPosSetRaw(weed->actor, &pos);
            }
            break;
        case M743_BAD_SINK:
            weed->pos.y = -180.0f + (180.0f * M743EaseIn(weed->timer, 15));
            PSVECAdd(&garden->ofs, &weed->pos, &pos);
            Hu3DModelPosSetV(weed->badMdl, &pos);
            scale = 0.5f + (0.5f * M743Rate(weed->timer, 15));
            Hu3DModelScaleSet(weed->badMdl, scale, 1.0f, scale);
            if (weed->timer != 0) {
                weed->timer--;
            } else {
                weed->state = M743_WEED_NONE;
                Hu3DModelAttrSet(weed->badMdl, HU3D_ATTR_DISPOFF);
            }
            break;
        case M743_BAD_HIT:
            if (garden->flags & M743_GARDEN_SHAKE) {
                M743WeedFollow(weed, &garden->ofs, &pos);
                Hu3DModelPosSetV(weed->badMdl, &pos);
            }
            if (weed->timer == 0) {
                weed->state = M743_WEED_NONE;
                Hu3DModelAttrSet(weed->badMdl, HU3D_ATTR_DISPOFF);
                Hu3DModelTPLvlSet(weed->badMdl, 1.0f);
            } else {
                Hu3DModelTPLvlSet(weed->badMdl, M743Rate(weed->timer, 6));
                weed->timer--;
            }
            break;
        }
    }
}

/* ------------------------------------------------------------------ */
/* rounds                                                              */

/* five round setups in random order */
static void M743RoundInit(void)
{
    s32 order[5] = { 0, 1, 2, 3, 4 };
    s32 pick;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        pick = frandmod(5 - i);
        m743Rounds[i] = m743RoundTbl[order[pick]];
        for (j = pick; j < 4; j++) {
            order[j] = order[j + 1];
        }
    }
    m743Rounds[4] = m743RoundTbl[order[0]];
}

static s32 M743ShuffleTake(s32 *list, u32 num)
{
    u32 pick = frandmod(num);
    s32 value = list[pick];
    u32 i;

    for (i = pick; (s32)i < (s32)(num - 1); i++) {
        list[i] = list[i + 1];
    }
    return value;
}

/* both gardens get the same layout: -1 bad bulb, 1 weed, k + 2 the three
   weeds that grow when the k-th bad bulb is hit, 0 empty */
static void M743LayoutMake(s32 round)
{
    s32 list[M743_SLOT_NUM];
    u32 num = M743_SLOT_NUM;
    s32 slot;
    s32 i;
    s32 j;

    for (i = 0; i < M743_SLOT_NUM; i++) {
        list[i] = i;
        m743Garden[0].layout[i] = 0;
        m743Garden[1].layout[i] = 0;
    }
    m743Garden[1].weedNum = 0;
    m743Garden[0].weedNum = 0;
    m743Garden[1].badHits = 0;
    m743Garden[0].badHits = 0;
    for (i = 0; i < m743Rounds[round].bads; i++) {
        slot = M743ShuffleTake(list, num--);
        m743Garden[0].layout[slot] = -1;
        m743Garden[1].layout[slot] = -1;
    }
    for (i = 0; i < m743Rounds[round].weeds; i++) {
        slot = M743ShuffleTake(list, num--);
        m743Garden[0].layout[slot] = 1;
        m743Garden[1].layout[slot] = 1;
    }
    for (i = 0; i < m743Rounds[round].bads; i++) {
        for (j = 0; j < 3; j++) {
            slot = M743ShuffleTake(list, num--);
            m743Garden[0].layout[slot] = i + 2;
            m743Garden[1].layout[slot] = i + 2;
        }
    }
}

static void M743LayoutSpawn(s16 team, s16 value)
{
    s16 slot;

    for (slot = 0; slot < M743_SLOT_NUM; slot++) {
        if (m743Garden[team].layout[slot] == value) {
            if (value < 0) {
                M743BadCreate(team, slot);
            } else {
                M743WeedCreate(team, slot);
                m743Garden[team].weedNum++;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* sequence                                                            */

static void M743CannonHeightSet(M743_CANNON *cannon, float y)
{
    Hu3DModelPosSet(cannon->mdl, cannon->pos.x, y, cannon->pos.z);
    Hu3DModelPosSet(cannon->baseMdl, cannon->pos.x, y, cannon->pos.z);
}

/* cannons rise out of the ground while the gardens fill up */
static void M743SeqFadeIn(s16 mode, s16 frameNo)
{
    const M743_DEMOROW *row;
    float y;
    s32 i;
    s32 j;

    switch (m743SeqState) {
    case 0:
        if (m743Timer == 0) {
            MgSeqModeChangeOff();
            for (i = 0; i < 4; i++) {
                m743Cannon[i].pos.y = -750.0f;
                M743CannonHeightSet(&m743Cannon[i], -900.0f);
            }
            M743GardenMotSet(&m743Garden[0], 1);
            M743GardenMotSet(&m743Garden[1], 1);
            m743SwayOn = 1;
        }
        if (m743Timer++ <= 30) {
            break;
        }
        m743SeqState++;
        m743Timer = 0;
        /* fallthrough */
    case 1:
        y = -900.0f + (900.0f * M743EaseOut(m743Timer, 90));
        for (i = 0; i < 4; i++) {
            m743Cannon[i].pos.y = 150.0f + y;
            M743CannonHeightSet(&m743Cannon[i], y);
        }
        if (m743Timer == 15) {
            HuAudFXPlay(M743_SE_RISE);
        }
        if (m743Timer++ > 90) {
            Hu3DMotionTimeSet(m743Garden[0].mdl, 0.0f);
            Hu3DModelAttrSet(m743Garden[0].mdl, HU3D_MOTATTR_PAUSE);
            m743Timer = 0;
            m743SeqState = 0;
            MgSeqModeNext();
        }
        break;
    }
    for (i = 0; i < 5; i++) {
        row = &m743DemoTbl[i];
        if (m743Frame != row->frame) {
            continue;
        }
        for (j = 0; j < row->num; j++) {
            switch (row->type[j]) {
            case 1:
                M743WeedCreateUp(0, row->slot + j);
                M743WeedCreateUp(1, row->slot + j);
                break;
            case 2:
                M743BadCreateUp(0, row->slot + j);
                M743BadCreateUp(1, row->slot + j);
                break;
            }
        }
    }
    m743Frame++;
    M743FrameUpdate();
}

/* "Start!": the demo weeds go, the score boxes fade in */
static void M743SeqStart(s16 mode, s16 frameNo)
{
    M743_GARDEN *garden;
    float t;
    s32 i;
    s32 team;

    if (m743Bgm == -1) {
        m743Bgm = HuAudBGMPlay(M743_BGM);
    }
    switch (m743SeqState) {
    case 0:
        for (i = 0; i < M743_WEED_MAX; i++) {
            if (m743Weed[i].state == M743_WEED_IDLE) {
                M743WeedSink(&m743Weed[i]);
            } else if (m743Weed[i].state == M743_BAD_IDLE) {
                M743BadSink(&m743Weed[i]);
            }
        }
        m743Timer = 0;
        for (team = 0; team < 2; team++) {
            garden = &m743Garden[team];
            MgScoreBoxDispSet(garden->box, 1);
            MgScoreBoxTPLvlSet(garden->box, 0.0f);
            for (i = 0; i < 3 && garden->grp >= 0; i++) {
                HuSprAttrReset(garden->grp, i + 3, HUSPR_ATTR_DISPOFF);
                HuSprTPLvlSet(garden->grp, i + 3, 0.0f);
            }
        }
        m743Round = 0;
        m743RoundState = 0;
        m743SeqState++;
        break;
    case 1:
        if (m743Timer < 15) {
            m743Timer++;
            t = M743Rate(m743Timer, 15);
            for (team = 0; team < 2; team++) {
                garden = &m743Garden[team];
                MgScoreBoxTPLvlSet(garden->box, t);
                for (i = 0; i < 3 && garden->grp >= 0; i++) {
                    HuSprTPLvlSet(garden->grp, i + 3, t);
                }
            }
        }
        break;
    }
    M743FrameUpdate();
}

static void M743MarkerScale(float scale)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        Hu3DModelScaleSet(m743Cannon[i].cursorMdl, scale, 1.0f, scale);
    }
}

/* targets shrink away over 15 frames */
static void M743MarkerShrink(void)
{
    s32 i;

    if (m743Counter < 15) {
        m743Counter++;
        M743MarkerScale(1.001 - M743EaseOut(m743Counter, 15));
        if (m743Counter == 15) {
            for (i = 0; i < 4; i++) {
                Hu3DModelAttrSet(m743Cannon[i].cursorMdl, HU3D_ATTR_DISPOFF);
            }
        }
    }
}

static void M743SeqMain(s16 mode, s16 frameNo)
{
    M743_GARDEN *garden;
    M743_PLAYER *player;
    s32 roundEnd = 0;
    s32 gameEnd = 0;
    s32 motNo;
    s32 i;
    s32 j;

    switch (m743RoundState) {
    case 0:
        MgTimerParamSet(m743RoundTimer, M743_ROUND_TIME, 0, 0);
        MgTimerModeOnSet(m743RoundTimer, 1);
        M743LayoutMake(m743Round);
        M743LayoutSpawn(0, -1);
        M743LayoutSpawn(1, -1);
        M743LayoutSpawn(0, 1);
        M743LayoutSpawn(1, 1);
        HuAudFXPlay(M743_SE_ROUND);
        M743GardenMotSet(&m743Garden[0], 2);
        M743GardenMotSet(&m743Garden[1], 2);
        for (i = 0; i < 4; i++) {
            Hu3DModelAttrReset(m743Cannon[i].cursorMdl, HU3D_ATTR_DISPOFF);
            Hu3DModelScaleSet(m743Cannon[i].cursorMdl, 0.001f, 1.0f, 0.001f);
        }
        m743Garden[1].lock = 0;
        m743Garden[0].lock = 0;
        m743Counter = 0;
        m743RoundWinner = -1;
        m743RoundState++;
        break;
    case 1:
        for (i = 0; i < 4; i++) {
            if (m743Com[i].isCom != 0) {
                M743ComUpdate(&m743Com[i]);
            }
        }
        if (m743Counter < 15) {
            m743Counter++;
            M743MarkerScale(M743EaseOut(m743Counter, 15));
        }
        if (m743Garden[0].weedNum == 0 || m743Garden[1].weedNum == 0) {
            /* a garden is clear: that team takes the round */
            MgTimerModeOffSet(m743RoundTimer);
            MgTimerRecordDispOff(m743RoundTimer);
            if (m743Garden[0].weedNum == 0 && m743Garden[1].weedNum == 0) {
                m743RoundWinner = (frandmod(10) < 5) ? 0 : 1;
            } else if (m743Garden[0].weedNum == 0) {
                m743RoundWinner = 0;
            } else {
                m743RoundWinner = 1;
            }
            garden = &m743Garden[m743RoundWinner];
            M743GardenStarPop(m743RoundWinner, garden->stars + 1);
            roundEnd = 1;
        } else if (MgTimerDoneCheck(m743RoundTimer) == 1) {
            roundEnd = 1;
        }
        if (roundEnd == 1) {
            for (i = 0; i < 4; i++) {
                M743ComReset(&m743Com[i]);
            }
            m743Round++;
            m743Garden[1].lock = 1;
            m743Garden[0].lock = 1;
            M743ShotAllSplat();
            if (m743Garden[0].stars == M743_WIN_STARS || m743Garden[1].stars == M743_WIN_STARS) {
                gameEnd = 1;
            }
            /* neither team can reach three stars any more */
            if ((m743Garden[0].stars + M743_ROUND_MAX) - m743Round < M743_WIN_STARS
                && (m743Garden[1].stars + M743_ROUND_MAX) - m743Round < M743_WIN_STARS) {
                gameEnd = 1;
            }
            if (gameEnd == 0) {
                m743Timer = 60;
                m743RoundState++;
            } else {
                if (m743Garden[0].stars == M743_WIN_STARS && m743Garden[1].stars < M743_WIN_STARS) {
                    m743Winner = 0;
                } else if (m743Garden[1].stars == M743_WIN_STARS && m743Garden[0].stars < M743_WIN_STARS) {
                    m743Winner = 1;
                } else {
                    m743Winner = -1;
                }
                m743SeqState = 0;
                m743Timer = 60;
                MgSeqModeNext();
            }
            m743Counter = 0;
        }
        break;
    case 2:
        M743MarkerShrink();
        if (--m743Timer == 0) {
            for (i = 0; i < 2; i++) {
                motNo = (m743RoundWinner == i) ? M743_CMOT_ROUNDWIN : M743_CMOT_ROUNDLOSE;
                for (j = 0; j < 2; j++) {
                    player = m743Garden[i].player[j];
                    CharMotionShiftSet(player->charNo, player->mot[motNo], 0.0f, 8.0f, 0);
                }
            }
            m743SwayOn = 0;
            if (m743RoundWinner >= 0) {
                M743GardenMotSet(&m743Garden[m743RoundWinner], 5);
            }
            M743WeedAllSink();
            m743Timer = 120;
            m743RoundState++;
        }
        break;
    case 3:
        for (i = 0; i < 4; i++) {
            player = &m743Player[i];
            if (Hu3DMotionEndCheck(player->mdl) == 1) {
                CharMotionSet(player->charNo, player->mot[M743_CMOT_IDLE]);
                m743RoundState = 4;
            }
        }
        m743Timer--;
        break;
    case 4:
        if (m743Timer == 16) {
            for (i = 0; i < 4; i++) {
                player = &m743Player[i];
                CharMotionShiftSet(player->charNo, player->mot[M743_CMOT_LEVER], player->com->cannon->leverTime, 16.0f,
                    HU3D_MOTATTR_PAUSE);
            }
        }
        if (m743Timer > 0) {
            m743Timer--;
        } else {
            m743SwayOn = 1;
            m743RoundState = 0;
        }
        break;
    }
    M743FrameUpdate();
}

/* riders climb down; cannons turn their backs */
static void M743SeqFinish(s16 mode, s16 frameNo)
{
    M743_CANNON *cannon;
    M743_PLAYER *player;
    Vec pos;
    float t;
    float rot;
    float riderRot;
    s32 i;

    if (m743Bgm != -1) {
        HuAudSStreamFadeOut(m743Bgm, 1000);
        m743Bgm = -1;
    }
    switch (m743SeqState) {
    case 0:
        m743Frame = 0;
        for (i = 0; i < 4; i++) {
            player = &m743Player[i];
            CharMotionShiftSet(player->charNo, player->mot[M743_CMOT_WALK], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
        m743SeqState++;
        break;
    case 1:
        M743MarkerShrink();
        t = M743EaseInOut(m743Frame, 60);
        for (i = 0; i < 4; i++) {
            cannon = &m743Cannon[i];
            if (cannon->rotY < 0.0f) {
                rot = cannon->rotY + ((-180.0f - cannon->rotY) * t);
            } else {
                rot = cannon->rotY + ((180.0f - cannon->rotY) * t);
            }
            riderRot = cannon->rotY - (cannon->rotY * t);
            Hu3DModelRotSet(cannon->mdl, 0.0f, -180.0f + rot, 0.0f);
            Hu3DModelRotSet(cannon->player->mdl, 0.0f, riderRot, 0.0f);
            M743RotYVec(&pos, -60.0f, rot);
            PSVECAdd(&cannon->pos, &pos, &pos);
            Hu3DModelPosSetV(cannon->player->mdl, &pos);
        }
        if (++m743Frame > 60) {
            m743SeqState++;
        }
        break;
    case 2:
        for (i = 0; i < 4; i++) {
            player = &m743Player[i];
            CharMotionShiftSet(player->charNo, player->mot[M743_CMOT_IDLE], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
        m743SeqState++;
        break;
    }
    if (m743Timer != 0) {
        if (--m743Timer == 0) {
            M743WeedAllSink();
        }
    }
    M743GardenUpdate();
    M743WeedUpdate();
    MgActorExec();
}

static void M743SeqPreWin(s16 mode, s16 frameNo)
{
    M743_GARDEN *garden;

    m743SeqState = 0;
    if (m743Winner < 0) {
        MgSeqDrawSet();
        MgSeqModeNext();
        return;
    }
    garden = &m743Garden[m743Winner];
    MgSeqWinSet(garden->player[0]->charNo, garden->player[1]->charNo, -1, -1);
    Mp7CoinWinSet(garden->player[0]->playerNo, M743_COINS);
    Mp7CoinWinSet(garden->player[1]->playerNo, M743_COINS);
    MgSeqModeNext();
}

/* the winners' garden keeps growing weeds, row after row */
static void M743CheerUpdate(void)
{
    s16 slot;
    s32 i;

    switch (m743Frame) {
    case 0:
        for (i = 0; i < 4; i++) {
            slot = m743CheerTbl[m743CheerRow][i];
            if (slot != -1) {
                M743WeedCreate(m743Winner, slot);
            }
        }
        m743Frame++;
        m743Counter = 45;
        break;
    case 1:
        if (--m743Counter == 0) {
            m743Frame++;
        }
        break;
    case 2:
        for (i = 0; i < M743_SLOT_NUM; i++) {
            if (m743Weed[i].state == M743_WEED_IDLE) {
                M743WeedSink(&m743Weed[i]);
            }
        }
        if (m743CheerRow < 4) {
            m743CheerRow++;
        } else {
            m743CheerRow = 0;
        }
        for (i = 0; i < 4; i++) {
            slot = m743CheerTbl[m743CheerRow][i];
            if (slot != -1) {
                M743WeedCreate(m743Winner, slot);
            }
        }
        m743Counter = 45;
        m743Frame = 1;
        break;
    }
    M743WeedUpdate();
    MgActorExec();
}

/* the losers' cannons sink with their riders */
static void M743SeqWin(s16 mode, s16 frameNo)
{
    M743_CANNON *cannon;
    M743_PLAYER *player;
    Vec pos;
    float y;
    s32 i;
    s32 team;

    switch (m743SeqState) {
    case 0:
        for (i = 0; i < 2; i++) {
            player = m743Garden[0].player[i];
            CharMotionShiftSet(player->charNo, player->mot[(m743Winner == 0) ? M743_CMOT_WIN : M743_CMOT_LOSE], 0.0f, 8.0f, 0);
            player = m743Garden[1].player[i];
            CharMotionShiftSet(player->charNo, player->mot[(m743Winner == 1) ? M743_CMOT_WIN : M743_CMOT_LOSE], 0.0f, 8.0f, 0);
        }
        if (m743Winner >= 0) {
            M743GardenMotSet(&m743Garden[m743Winner], 6);
        }
        MgSeqModeChangeOff();
        m743Timer = 60;
        m743Frame = 0;
        m743CheerRow = 0;
        m743Counter = 0;
        m743SeqState++;
        break;
    case 1:
        if (--m743Timer == 0) {
            m743SeqState++;
        }
        break;
    case 2:
        y = -900.0f * M743EaseIn(m743Timer, 90);
        for (team = 0; team < 2; team++) {
            if (m743Winner == team) {
                continue;
            }
            for (i = 0; i < 2; i++) {
                cannon = m743Garden[team].cannon[i];
                cannon->pos.y = 150.0f + y;
                M743CannonHeightSet(cannon, y);
                Hu3DModelPosGet(cannon->player->mdl, &pos);
                Hu3DModelPosSet(cannon->player->mdl, pos.x, cannon->pos.y, pos.z);
                if (m743Timer == 0) {
                    HuAudFXPlay(M743_SE_SINK0 + team);
                }
            }
        }
        if (m743Timer++ > 90) {
            m743SeqState++;
            MgSeqModeChangeOn();
        }
        break;
    }
    if (m743Winner >= 0) {
        M743CheerUpdate();
    }
}

static void M743SeqFadeOut(s16 mode, s16 frameNo)
{
    if (m743Winner >= 0) {
        M743CheerUpdate();
    }
}

/* ------------------------------------------------------------------ */
/* computer players                                                    */

static void M743ComInit(M743_COM *com)
{
    com->state = 0;
    com->found = 0;
    com->num = 0;
    com->choice = -1;
    com->btn = 0;
    com->stkY = 0;
    com->stkX = 0;
}

static void M743ComReset(M743_COM *com)
{
    com->state = 0;
    com->num = 0;
    com->choice = -1;
    com->btn = 0;
    com->stkY = 0;
    com->stkX = 0;
}

static void M743ComStick(M743_COM *com, float angle)
{
    com->stkX = 56.0 * sin((M_PI * angle) / 180.0);
    com->stkY = -56.0 * cos((M_PI * angle) / 180.0);
}

/* list our garden's weeds with their distance from our target */
static void M743ComGather(M743_COM *com)
{
    M743_WEED *weed;
    Vec dir;
    s32 i;

    com->num = 0;
    com->choice = -1;
    for (i = 0; i < M743_WEED_MAX && com->num < M743_SLOT_NUM; i++) {
        weed = &m743Weed[i];
        if (weed->state != M743_WEED_NONE && weed->state != M743_WEED_DIE && weed->state != M743_WEED_SINK
            && weed->kind != 1 && weed->team == com->player->team) {
            PSVECSubtract(&weed->pos, &com->cannon->cursorPos, &dir);
            dir.y = 0.0f;
            com->dist[com->num] = PSVECMag(&dir);
            com->weedNo[com->num] = weed->idx;
            com->skip[com->num] = 0;
            com->num++;
        }
    }
}

static s32 M743ComChoiceState(M743_COM *com)
{
    if (com->choice != -1) {
        return m743Weed[com->weedNo[com->choice]].state;
    }
    return 0;
}

/* nearest weed; smarter players leave the ones nearer their partner */
static s32 M743ComChoose(M743_COM *com)
{
    M743_COM *partner = com->partner;
    Vec dir;
    float best = 0.0f;
    s32 bestNo;
    s32 i;

    com->found = 0;
    com->choice = -1;
    while (1) {
        bestNo = -1;
        for (i = 0; i < com->num; i++) {
            if ((bestNo == -1 || best > com->dist[i]) && (com->skip[i] == 0 || com->dif < 2)) {
                best = com->dist[i];
                bestNo = i;
            }
        }
        if (bestNo == -1) {
            break;
        }
        PSVECSubtract(&m743Weed[com->weedNo[bestNo]].pos, &partner->cannon->cursorPos, &dir);
        dir.y = 0.0f;
        if (best > PSVECMag(&dir) && com->dif >= 2) {
            com->skip[bestNo] = 1;
            continue;
        }
        com->found = 1;
        com->target = m743Weed[com->weedNo[bestNo]].pos;
        com->choice = bestNo;
        return com->found;
    }
    if (com->num > 1) {
        /* every weed is nearer the partner: take one the partner is not
           after (MP7 compares the running index, not the distance) */
        bestNo = -1;
        for (i = 0; i < com->num; i++) {
            if ((bestNo == -1 || (float)bestNo < com->dist[i])
                && (partner->choice == -1 || partner->weedNo[partner->choice] != com->weedNo[i])) {
                bestNo = i;
            }
        }
        if (bestNo != -1) {
            com->found = 1;
            com->target = m743Weed[com->weedNo[bestNo]].pos;
            com->choice = bestNo;
        }
    }
    return com->found;
}

/* aim somewhere near the weed instead */
static void M743ComMiss(M743_COM *com)
{
    float angle;
    float dist;
    Vec pos;

    com->choice = -1;
    angle = (s32)frandmod(360) - 180;
    dist = frandmod(300) + 35;
    pos = com->target;
    pos.x = pos.x + (dist * sin((M_PI * angle) / 180.0));
    pos.z = pos.z - (dist * cos((M_PI * angle) / 180.0));
    M743CursorClamp(&com->target, com->player->team, &pos);
}

static s32 M743ComSameChoice(M743_COM *com)
{
    M743_COM *partner = com->partner;

    if (partner->choice != -1 && com->choice != -1
        && com->weedNo[com->choice] == partner->weedNo[partner->choice]) {
        return 1;
    }
    return 0;
}

static float M743ComAim(M743_COM *com)
{
    Vec dir;
    float dist;
    float angle = 0.0f;

    PSVECSubtract(&com->target, &com->cannon->cursorPos, &dir);
    dir.y = 0.0f;
    dist = PSVECMag(&dir);
    if (dist > 1.0f) {
        angle = M743AngleWrap(180.0 * (atan2(dir.x, dir.z) / M_PI));
    }
    com->angle = angle;
    com->targetDist = dist;
    return dist;
}

static M743_SHOT *M743ComShotGet(M743_COM *com)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (com->cannon->shot[i].state != 0) {
            return &com->cannon->shot[i];
        }
    }
    return NULL;
}

static void M743ComUpdate(M743_COM *com)
{
    M743_SHOT *shot;

    com->btn = 0;
    com->stkX = 0;
    com->stkY = 0;
    switch (com->state) {
    case 0:
        com->wait = frandmod(m743ComWaitTbl[com->dif]);
        com->state = 1;
        /* fallthrough */
    case 1:
        if (com->wait != 0) {
            com->wait--;
            return;
        }
        M743ComGather(com);
        if (M743ComChoose(com) == 1) {
            if (m743ComMissTbl[com->dif] > (s32)frandmod(100)) {
                M743ComMiss(com);
            }
            com->state = 2;
        }
        break;
    case 2:
        if (com->choice != -1 && M743ComChoiceState(com) != M743_WEED_IDLE) {
            com->state = 0;
            return;
        }
        if (M743ComSameChoice(com) == 1 && com->dif >= 2) {
            com->state = 0;
            return;
        }
        if (M743ComAim(com) < 35.0f) {
            com->state = 3;
            com->wait = frandmod(m743ComWaitTbl[com->dif]);
            return;
        }
        M743ComStick(com, com->angle);
        break;
    case 3:
        if (com->wait != 0) {
            com->wait--;
            return;
        }
        if ((s32)frandmod(100) < m743ComMissTbl[com->dif]) {
            com->state = 1;
            return;
        }
        com->btn = PAD_BUTTON_A;
        com->state = 4;
        break;
    case 4:
        shot = M743ComShotGet(com);
        if (shot == NULL) {
            com->state = 3;
            return;
        }
        if (shot->state != 1) {
            if (shot->shotHit != 0) {
                /* blocked by another ball: fire again */
                com->refireWait = com->cannon->wait + (frandmod(3) * 15);
                com->state = 5;
                return;
            }
            com->state = 0;
        }
        break;
    case 5:
        if (com->refireWait != 0) {
            com->refireWait--;
            return;
        }
        com->state = 3;
        break;
    }
}
