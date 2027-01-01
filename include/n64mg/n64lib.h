/* Shared N64 (MP1 / MP2 / MP3) minigame engine library on Mario Party 4.
 *
 * Factors and extends src/REL/mp3/lib/ so Mario Party 1, 2, and 3 minigames share:
 *  - Priority-sorted N64 object manager with configurable tick divisor (30 Hz or 60 Hz)
 *  - N64 controller translation (stick +-80, buttons, D-pad, C-buttons)
 *  - Multi-camera omOutView / omOutViewMulti (up to 4 cameras)
 *  - RDP + F3DEX1 / F3DEX2 + 3D RSP display list interpreter over GX
 *  - Direct HMF model/motion playback and raw ImgPack sprite loader
 *  - Universal MP4 player spawning (heroes, N64 skins, guests, customs) with per-game
 *    retargeted motion archives and cross-rig held-item attachment hooks
 *  - Unified START / FINISH / WINNER / DRAW / TIMER HUD and audio routing
 */
#ifndef N64_LIB_H
#define N64_LIB_H

#include "dolphin.h"
#include "math.h"
#include "string.h"
#include "ext_math.h"
#include "game/humath.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/charhook.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/sprite.h"
#include "game/wipe.h"

/* ---- game era & RSP microcode ---- */
#define N64_GAME_MP1 1
#define N64_GAME_MP2 2
#define N64_GAME_MP3 3

#define N64_UCODE_F3DEX1 1
#define N64_UCODE_F3DEX2 2

/* ---- N64 objects (omMain, 30 Hz default or 60 Hz) ---- */
#define N64_OBJ_MAX 64
#define N64_OBJ_STAT_NOMODELSYNC 0x100

typedef struct n64_obj N64Obj;
typedef void (*N64ObjFunc)(N64Obj *);
struct n64_obj {
    u16 stat;
    s16 prio;
    s16 next;
    s16 prev;
    s16 idx;
    u16 mdlcnt;
    u16 mtncnt;
    s16 *model;
    s16 *motion;
    N64ObjFunc func;
    void *data;
    Vec trans;
    Vec rot;
    Vec scale;
    s32 work[4];
};

void N64InitObjMan(s16 maxObjs);
void N64TickDivSet(s32 div);
s32 N64TickDivGet(void);
N64Obj *N64AddObj(s16 prio, u16 mdlcnt, u16 mtncnt, s16 group, N64ObjFunc func);
void N64DelObj(N64Obj *obj);
void N64SetStatBit(N64Obj *obj, u16 bit);
void N64ResetStatBit(N64Obj *obj, u16 bit);
extern u32 N64FrameCount;

/* ---- N64 pads ---- */
#define N64_A_BUTTON     0x8000
#define N64_B_BUTTON     0x4000
#define N64_Z_TRIG       0x2000
#define N64_START_BUTTON 0x1000
#define N64_U_JPAD       0x0800
#define N64_D_JPAD       0x0400
#define N64_L_JPAD       0x0200
#define N64_R_JPAD       0x0100
#define N64_L_TRIG       0x0020
#define N64_R_TRIG       0x0010
#define N64_U_CBUTTONS   0x0008
#define N64_D_CBUTTONS   0x0004
#define N64_L_CBUTTONS   0x0002
#define N64_R_CBUTTONS   0x0001

extern u16 N64PadBtn[4];
extern u16 N64PadBtnDown[4];
extern s8 N64PadStkX[4];
extern s8 N64PadStkY[4];
void N64PadCButtonsEnable(s32 enable);

/* ---- players (MP4 GWPlayerCfg accessors) ---- */
#define N64PlayerChr(i)   (GWPlayerCfg[(i)].character)
#define N64PlayerGroup(i) (GWPlayerCfg[(i)].group)
#define N64PlayerIsCom(i) (GWPlayerCfg[(i)].iscom)
#define N64PlayerDif(i)   (GWPlayerCfg[(i)].diff)
#define N64PlayerPad(i)   (GWPlayerCfg[(i)].pad_idx)

void N64BonusCoinAdd(s32 player, s32 coins);
s32 N64CharOf(s32 mp4Char, s32 game);

/* ---- math & RNG (degrees) ---- */
float N64Sind(float deg);
float N64Cosd(float deg);
float N64Atan2d(float y, float x);
s32 N64Rand16(void);
u8 N64Rand8(void);

/* ---- data archive & models ---- */
#define N64ModelData Hu3DData
void N64DataSetup(s32 dataDir, const s32 *n64Nums, s32 count);
s32 N64ModelDataNumQuiet(s32 n64Num);
s32 N64ModelDataNum(s32 n64Num);
s16 N64ModelCreateRaw(void *raw);
s16 N64ModelCreate(s32 dataNum);
s16 N64ModelLoad(s32 n64Num);
s16 N64ModelLink(s16 mdlId);
void N64ModelDispSet(s16 mdlId, s32 on);
void N64ModelAttrSet(s16 mdlId, s32 mask, s32 val);
void N64ModelLightSet(s16 mdlId);

/* ---- canonical cross-rig attachment slots (matches game/charhook.h) ---- */
#define N64_HOOK_R_HAND CHAR_HOOK_HAND_R
#define N64_HOOK_L_HAND CHAR_HOOK_HAND_L
#define N64_HOOK_R_FOOT CHAR_HOOK_FOOT_R
#define N64_HOOK_L_FOOT CHAR_HOOK_FOOT_L
#define N64_HOOK_BODY   CHAR_HOOK_BODY
#define N64_HOOK_HEAD   CHAR_HOOK_HEAD
#define N64_HOOK_MOUTH  CHAR_HOOK_MOUTH
#define N64_HOOK_MAX    CHAR_HOOK_MAX

/* ---- character player library ---- */
enum {
    N64_MOT_IDLE    = 0x00,
    N64_MOT_WALK    = 0x02,
    N64_MOT_RUN     = 0x03,
    N64_MOT_JUMP    = 0x04,
    N64_MOT_KNOCKED = 0x1A,
    N64_MOT_LAND    = 0x1F,
    N64_MOT_WIN     = 0x30,
    N64_MOT_LOSE    = 0x36
};

#define N64_PLAYER_MOT_MAX 48

typedef struct {
    s16 mdlId;
    s16 shadowId;
    s16 player;
    s16 chr;
    s16 mot[N64_PLAYER_MOT_MAX];
    u8 motLoop[N64_PLAYER_MOT_MAX];
    s16 motLen[N64_PLAYER_MOT_MAX];
    u8 motN64[N64_PLAYER_MOT_MAX];
    s16 motLoopStart[N64_PLAYER_MOT_MAX];
    s16 state;
    float time;
    float speed;
    s16 propMdl[N64_HOOK_MAX];
} N64Player;

void N64MotDirBaseSet(s32 game, s32 dataDirBase);
void N64MotLenTableSet(const s16 *tbl, s32 chars, s32 motsPerChar);
N64Player *N64PlayerCreate(N64Obj *obj, s32 player, s32 shadowNum);
void N64PlayerMotionRegister(N64Obj *obj, s32 state, s32 n64Mot, s32 loopStart);
void N64PlayerMotionSet(N64Obj *obj, s32 state);
void N64PlayerMotionRestart(N64Obj *obj, s32 state, s32 force);
s32 N64PlayerMotionFinished(N64Obj *obj);
void N64PlayerMotionSwap(N64Obj *obj, s32 idxA, s32 idxB);
void N64PlayerUpdate(N64Obj *obj);
void N64PlayerFrameEnd(void);
float N64PlayerMotionTime(N64Obj *obj);
s32 N64PlayerMotionLen(N64Obj *obj);
void N64PlayerVoice(s32 player, s32 voiceId);
s32 N64CharFX(s32 player, s32 fxId);
s16 N64CharFXChr(s32 fxId, s32 mp4Chr);
s16 N64ChrMotionCreate(s32 chr, s32 n64Mot);
void N64ChrMp4MotNormalizeScale(s32 chr, s16 mot);
void N64PlayerLibReset(void);

/* Cross-rig held-item attachment & bone query helpers */
s32 N64PlayerPropAttach(N64Obj *obj, s32 slot, s16 propMdlId, const Vec *posOfs, const Vec *rotOfs);
void N64PlayerPropDetach(N64Obj *obj, s32 slot);
s32 N64PlayerBonePosGet(N64Obj *obj, s32 slot, Vec *outPos);
s32 N64PlayerBoneMtxGet(N64Obj *obj, s32 slot, Mtx outMtx);

/* ---- direct HMF model/motion playback (n64hmf.c) ---- */
void N64HmfFrameScaleSet(float scale);
float N64HmfFrameScaleGet(void);
s16 N64ChrModelCreate(s32 chr);
void N64ChrMdlReset(void);
void N64ChrMotionLoad(N64Obj *obj, s32 slot, s32 chr, s32 n64Mot);
void N64ObjMotionLoad(N64Obj *obj, s32 slot, s32 n64Num);
s32 N64MotCacheCreate(s16 mdlId, s32 step);
void N64MotCachePose(s16 mdlId, s32 handle, s16 frame);
void N64MotCacheReset(void);
void N64HmfMotionSet(s16 mdlId, s16 mot);
void N64HmfMotionShift(s16 mdlId, s16 mot, s32 start, s32 shift, s32 flags);
void N64HmfMotionTimeSet(s16 mdlId, float time);
void N64HmfMotionFlagSet(s16 mdlId, s32 mask, s32 val);

/* ---- raw N64 ImgPack sprite loader (n64espr.c) ---- */
typedef struct {
    void *unk00; /* pixels */
    u16 unk04;   /* width */
    u16 unk06;   /* height */
    s16 unk08;
    s16 unk0A;
} N64SprPic;

typedef struct {
    N64SprPic *unk00;
    void **unk04;
    void *unk08;
    void *unk0C; /* palette */
    u16 unk10;
    u16 unk12;
    s16 unk14;
    s16 unk16;
    u16 unk18;
    u16 unk1A;
} N64SprAnm;

typedef struct {
    u8 unk_00[0x84];
    N64SprAnm *unk_84;
    s8 unk_88;
    f32 unk_8C;
    s16 unk_90;
} N64HuSprite;

typedef struct {
    char unk00[4];
    s16 unk04;
    char unk06[0x1E];
} N64EsprSlot;

extern N64EsprSlot *N64EsprSlots;
void N64EsprReset(void);
s16 N64EsprRead(s32 n64Num);
s16 N64EsprCreate(s16 anmId, s32 prio, s32 attr);
N64HuSprite *N64HuSprGet(s16 grp, s32 member);

/* ---- 2D sprites (320x240 -> 576x480) & billboards ---- */
#define N64_SCR_X(x) ((x) * 1.8f)
#define N64_SCR_Y(y) ((y) * 2.0f)

s16 N64SprCreate(s32 dataNum, s16 prio, s32 background);
void N64SprPosSet(s16 grp, float x, float y);
void N64SprDispSet(s16 grp, s32 on);
void N64SprBankSet(s16 grp, s32 bank);
s32 N64SprFrameNum(s16 grp);

s16 N64BillCreate(s32 dataNum, s32 frames, float w, float h, s32 additive);
void N64BillFrameSet(s16 bill, s32 frame);
s16 N64BillModel(s16 bill);
HU3DPARTICLEDATA *N64BillData(s16 bill);

/* ---- cameras (omOutView / omOutViewMulti) ---- */
#define N64_CAM_MAX 8
extern Vec N64CenterM[N64_CAM_MAX];
extern Vec N64CRotM[N64_CAM_MAX];
extern float N64CZoomM[N64_CAM_MAX];
#define N64Center (N64CenterM[0])
#define N64CRot   (N64CRotM[0])
#define N64CZoom  (N64CZoomM[0])

void N64CameraInit(float fov, float near, float far);
void N64CameraMultiInit(s32 n);
void N64CamPerspectiveSet(s32 cam, float fov, float near, float far);
void N64ScissorSet(s32 cam, float x0, float y0, float x1, float y1);
void N64ViewportSet(s32 cam, float sx, float sy, float sz, float tx, float ty, float tz);
void N64ModelCamSet(s16 mdlId, s32 mask);
s32 N64CamUsed(s32 cam);
void N64CameraUpdate(void);
void N64LightSet(float dirX, float dirY, float dirZ);

/* ---- sound & music (n64sys.c) ---- */
typedef struct {
    s32 n64;
    s32 mp4;
} N64SndMap;

typedef struct {
    s16 seq;
    s16 stream;
} N64MusMap;

void N64SndMapSet(const N64SndMap *fx);
void N64SysSndMapSet(const N64SndMap *sysFx);
void N64VoiceMapSet(const N64SndMap *voice);
void N64MusMapSet(const N64MusMap *mus);
s32 N64FXFind(s32 n64Se);
s32 N64FXPlay(s32 n64Se);
void N64FXStop(s32 handle);
void N64FXFadeOut(s32 handle, s32 frames);
void N64FXAllFadeOut(s32 frames);
s32 N64FXPlayerPlay(s32 n64Se, s32 player);
void N64FXVolSet(s32 handle, s32 vol);
void N64FXPitchSet(s32 handle, s32 pitch);
void N64SeqPlay(s32 n64Seq);
void N64SeqFadeOut(s32 frames);
void N64SeqPause(s32 frames);
void N64SeqResume(s32 frames);
void N64JinglePlay(s32 n64Seq);

/* ---- unified game messages (n64gmes.c) ---- */
#define N64_GMES_STAT_NONE     0
#define N64_GMES_MG_START      6
#define N64_GMES_MG_FINISH     17
#define N64_GMES_MG_WINNER     22
#define N64_GMES_TIMER         26
#define N64_GMES_NEW_RECORD    27
#define N64_GMES_MG_WINNERS_2  30
#define N64_GMES_MG_DRAW       32
#define N64_GMES_MG_WINNERS_3  34
#define N64_GMES_MG_WINNERS_4  35
#define N64_GMES_MG_CLEAR      36
#define N64_GMES_MG_MISS       37

void N64GMesStyleSet(s32 style);
void N64GMesTimerSet(s32 n);
void N64GMesTimerKill(void);
s16 N64GMesCreate(s16 mesNo, ...);
s32 N64GMesStatGet(void);
void N64GMesInit(void);
void N64GMesExec(void);
extern s32 N64GMesWinnerY;

/* ---- overlay lifecycle ---- */
void N64GameStart(s32 game);
s32 N64GameGet(void);
s32 N64ExitRequested(void);
void N64OvlReturn(void);
void N64DuelResultSet(s32 player);

/* ---- N64 display list interpreter (n64gfx.c: F3DEX1 + F3DEX2 + 3D RSP) ---- */
typedef struct {
    u32 w0;
    u32 w1;
} N64RawGfxCmd;

typedef union {
    struct {
        uintptr_t w0;
        uintptr_t w1;
    } words;
    u64 force_structure_alignment;
} N64GfxCmd;

extern N64GfxCmd *N64GfxPos;
void N64GfxUcodeSet(s32 ucode);
s32 N64GfxUcodeGet(void);
void N64GfxTexHashSet(s32 en);
void N64GfxInit(void);
void N64GfxTickBegin(void);
void N64GfxTickEnd(void);
void N64GfxUse(void);
void N64GfxMidBegin(void);
void N64GfxMidEnd(void);
void N64GfxFgBegin(void);
void N64GfxFgEnd(void);
void N64GfxClose(void);
s16 N64GfxHookCreate(void *func, s32 flags);

#endif
