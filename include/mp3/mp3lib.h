/* MP3 port: Mario Party 3 (N64) minigame library on Mario Party 4.
 *
 * Mario Party 3 runs its game logic at 30 frames a second. An MP3 game keeps its own
 * object list (Mp3Obj) and the library runs it on every second MP4 frame, in MP3's order
 * (lowest priority first, then the object's first model gets the object's position).
 * Everything else here is the MP3 engine API the games call, on top of MP4. */
#ifndef MP3_LIB_H
#define MP3_LIB_H

#include "dolphin.h"
#include "math.h"
#include "string.h"
#include "ext_math.h"
#include "game/humath.h"
#include "game/audio.h"
#include "game/chrman.h"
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

/* ---- MP3 objects (MP3 objman.c, 30 Hz) ---- */
typedef struct mp3_obj Mp3Obj;
typedef void (*Mp3ObjFunc)(Mp3Obj *);
struct mp3_obj {
    u16 stat;
    s16 prio;
    s16 next;
    s16 prev;
    s16 idx;
    u16 mdlcnt;
    u16 mtncnt;
    s16 *model;
    s16 *motion;
    Mp3ObjFunc func;
    void *data;
    Vec trans;
    Vec rot;
    Vec scale;
    s32 work[4];
};
#define MP3_OBJ_STAT_NOMODELSYNC 0x100

void Mp3InitObjMan(s16 maxObjs);
Mp3Obj *Mp3AddObj(s16 prio, u16 mdlcnt, u16 mtncnt, s16 group, Mp3ObjFunc func);
void Mp3DelObj(Mp3Obj *obj);
void Mp3SetStatBit(Mp3Obj *obj, u16 bit);
extern u32 Mp3FrameCount; /* MP3 frames run so far */

/* ---- pads: MP3 keeps its own arrays; a game may write them (CPU players, intros) ---- */
#define MP3_A_BUTTON 0x8000
#define MP3_B_BUTTON 0x4000
#define MP3_Z_TRIG 0x2000
#define MP3_START_BUTTON 0x1000
extern u16 Mp3PadBtn[4];
extern u16 Mp3PadBtnDown[4];
extern s8 Mp3PadStkX[4];
extern s8 Mp3PadStkY[4];

/* ---- players (MP4 GWPlayerCfg seen the MP3 way) ---- */
#define Mp3PlayerChr(i) (GWPlayerCfg[(i)].character)
#define Mp3PlayerGroup(i) (GWPlayerCfg[(i)].group)
#define Mp3PlayerIsCom(i) (GWPlayerCfg[(i)].iscom)
#define Mp3PlayerDif(i) (GWPlayerCfg[(i)].diff)
#define Mp3PlayerPad(i) (GWPlayerCfg[(i)].pad_idx)
void Mp3BonusCoinAdd(s32 player, s32 coins); /* GwPlayer[].bonusCoin += coins (minigame prize) */
s32 Mp3Mp3CharOf(s32 mp4Char);               /* MP3 character for an MP4 one (guests: Mario) */

/* ---- MP3 math (degrees) ---- */
float Mp3Sind(float deg);
float Mp3Cosd(float deg);
float Mp3Atan2d(float y, float x);
s32 Mp3Rand16(void);

/* ---- models ---- */
#define HmfModelData Hu3DData
s16 Mp3ModelCreate(s32 dataNum);           /* a converted MP3 model from the game's archive */
void Mp3ModelDispSet(s16 mdlId, s32 on);   /* MP3 func_8001C258(model, 4, 0 / 4) */
void Mp3ModelLightSet(s16 mdlId);          /* MP3's minigame light: everything lit full */

/* ---- characters (MP3 minigame player library, ovl 0x82) ---- */
enum {
    MP3_MOT_IDLE = 0x00,
    MP3_MOT_WALK = 0x02,
    MP3_MOT_RUN = 0x03,
    MP3_MOT_JUMP = 0x04,
    MP3_MOT_KNOCKED = 0x1A,
    MP3_MOT_LAND = 0x1F,
    MP3_MOT_WIN = 0x30,
    MP3_MOT_LOSE = 0x36
};
typedef struct {
    s16 mdlId;      /* character model (MP4 CharModelCreate) */
    s16 shadowId;   /* MP3 ground shadow (model[1]) */
    s16 player;     /* GW player */
    s16 chr;        /* MP4 character */
    s16 mot[48];    /* MP4 motion per MP3 state, -1 = none */
    u8 motLoop[48];
    s16 motLen[48]; /* MP3 motion length (30 Hz frames) */
    u8 motMp3[48];  /* 1 = MP3's own move (data/mp3mot_<hero>.bin), 0 = MP4 stand-in (guests) */
    s16 motLoopStart[48]; /* frame MP3 goes on from after the end, -1 = holds the last frame */
    s16 state;      /* state whose motion plays, -1 none */
    float time;     /* MP3 motion time (30 Hz frames) */
    float speed;
} Mp3Player;
/* MP3 func_800E1BA8: character model in obj->model[0], MP3 shadow (shadowNum) in obj->model[1] */
Mp3Player *Mp3PlayerCreate(Mp3Obj *obj, s32 player, s32 shadowNum);
/* MP3 func_800E5A00(obj, state, motion data, flags, arg4): flags bit 0 = loop */
void Mp3PlayerMotionRegister(Mp3Obj *obj, s32 state, s32 mp3Mot, s32 loop);
/* MP3 func_800E5690(obj, state): play the state's motion (same state again: keeps playing) */
void Mp3PlayerMotionSet(Mp3Obj *obj, s32 state);
/* MP3 func_800E4E30: the player's per-frame update (motion clock) */
void Mp3PlayerUpdate(Mp3Obj *obj);
float Mp3PlayerMotionTime(Mp3Obj *obj);     /* MP3 func_8001C7D0 / HmfModel unk40 */
s32 Mp3PlayerMotionLen(Mp3Obj *obj);        /* MP3 D_800CCF58[model->unk02].unk02 */
void Mp3PlayerVoice(s32 player, s32 mp3Voice); /* MP3 func_8004AC98(0x287/0x290 + chr, player) */
void Mp3CharFX(s32 player, s32 mp3Fx);       /* MP3 CharFXPlay(fx, chr) */
s16 Mp3ChrMotionCreate(s32 chr, s32 mp3Mot);  /* MP3 move of an MP4 character (MP4 stand-in for guests) */
/* MP3 hmfman model calls on a character model the game drives itself (lib/mp3hmf.c) */
s16 Mp3ChrModelCreate(s32 chr);
void Mp3ChrMdlReset(void);
void Mp3EsprReset(void);          /* lib/mp3espr.c */
void Mp3ChrMotionLoad(Mp3Obj *obj, s32 slot, s32 chr, s32 mp3Mot);
void Mp3ObjMotionLoad(Mp3Obj *obj, s32 slot, s32 mp3Num);
s32 Mp3MotCacheCreate(s16 mdlId, s32 step);              /* MP3 func_80016784 */
void Mp3MotCachePose(s16 mdlId, s32 handle, s16 frame);  /* MP3 func_80016FB4 */
void Mp3MotCacheReset(void);
void Mp3HmfMotionSet(s16 mdlId, s16 mot);
void Mp3HmfMotionShift(s16 mdlId, s16 mot, s32 start, s32 shift, s32 flags);
void Mp3HmfMotionTimeSet(s16 mdlId, float time);
void Mp3HmfMotionFlagSet(s16 mdlId, s32 mask, s32 val);

/* ---- 2D sprites (MP3 320x240 screen on MP4's 576x480) ---- */
#define MP3_SCR_X(x) ((x) * 1.8f)
#define MP3_SCR_Y(y) ((y) * 2.0f)
s16 Mp3SprCreate(s32 dataNum, s16 prio, s32 background);
void Mp3SprPosSet(s16 grp, float x, float y);   /* MP3 screen coordinates */
void Mp3SprDispSet(s16 grp, s32 on);
void Mp3SprBankSet(s16 grp, s32 bank);          /* MP3 func_80054FF8(group, 0, frame) */
s32 Mp3SprFrameNum(s16 grp);

/* ---- billboards: MP3 picture animations drawn as camera-facing quads ---- */
s16 Mp3BillCreate(s32 dataNum, s32 frames, float w, float h, s32 additive);
void Mp3BillFrameSet(s16 bill, s32 frame);
s16 Mp3BillModel(s16 bill);

/* ---- camera (MP3 omOutView: Center, CRot, CZoom) ---- */
#define MP3_CAM_MAX 4
extern Vec Mp3CenterM[MP3_CAM_MAX];
extern Vec Mp3CRotM[MP3_CAM_MAX];
extern float Mp3CZoomM[MP3_CAM_MAX];
#define Mp3Center (Mp3CenterM[0])
#define Mp3CRot (Mp3CRotM[0])
#define Mp3CZoom (Mp3CZoomM[0])
void Mp3CameraInit(float fov, float near, float far);   /* one camera, whole screen */
void Mp3CameraMultiInit(s32 n);                          /* MP3 omOutViewMulti, work[0] = n */
void Mp3CamPerspectiveSet(s32 cam, float fov, float near, float far);
void Mp3ScissorSet(s32 cam, float x0, float y0, float x1, float y1);
void Mp3ViewportSet(s32 cam, float sx, float sy, float sz, float tx, float ty, float tz);
void Mp3ModelCamSet(s16 mdlId, s32 mask);               /* MP3 func_8001C8A8 */
void Mp3LightSet(float dirX, float dirY, float dirZ); /* MP3 minigame light: white ambient + white sun */

/* ---- sound: MP3 ids mapped to MP4 ones; unmapped ids are silent ---- */
typedef struct {
    s32 mp3; /* MP3 id; 0x10000 | n = MP3 character sound n (CharFXPlay) */
    s32 mp4;
} Mp3SndMap;
void Mp3SndMapSet(const Mp3SndMap *fx);
s32 Mp7SndSeGet(s32 mp7Id); /* main.dol audio.c: MSM id of a sound in the loaded MP7X/MP3 bank, -1 */
s32 Mp3FXPlay(s32 mp3Se);
void Mp3FXStop(s32 handle);
void Mp3FXFadeOut(s32 handle, s32 frames);  /* MP3 func_8004AEF0 */
void Mp3FXAllFadeOut(s32 frames);           /* MP3 func_8004AB0C */
s32 Mp3FXPlayerPlay(s32 mp3Se, s32 player); /* MP3 func_8004AC5C */
void Mp3FXVolSet(s32 handle, s32 vol);        /* MP3 func_8004AAD0 */
void Mp3FXPitchSet(s32 handle, s32 pitch);   /* MP3 pitch units (1/100 semitone) */
void Mp3SeqPlay(s32 mp3Seq);
void Mp3SeqFadeOut(s32 frames);
void Mp3JinglePlay(s32 mp3Seq);

/* ---- game messages (MP3 GMes): START, FINISH, WINNER, DRAW ... ---- */
#define GMES_STAT_NONE 0
#define GMES_MES_MG_START 6
#define GMES_MES_MG_FINISH 17
#define GMES_MES_MG_WINNER 22
#define GMES_MES_MG_WINNERS_2 30
#define GMES_MES_MG_DRAW 32
#define GMES_MES_TIMER 26
void Mp3GMesTimerSet(s32 n);   /* MP3 func_8003F578 */
void Mp3GMesTimerKill(void);   /* MP3 func_8003F5C0 */
s16 Mp3GMesCreate(s16 mesNo, ...); /* WINNER: chr; WINNERS_2: chr, chr; TIMER: n, x, y */
s32 Mp3GMesStatGet(void);
void Mp3GMesInit(void);
void Mp3GMesExec(void);      /* once per MP3 frame, from Mp3ObjMain */
extern s32 Mp3GMesWinnerY;   /* MP3 func_800452C4 for this overlay */

/* ---- overlay ---- */
void Mp3GameStart(void);        /* call first in ObjectSetup */
s32 Mp3ExitRequested(void);     /* MP3 D_800D530C == 1 (pause menu quit) */
void Mp3OvlReturn(void);        /* MP3 omOvlReturnEx(1) */
void Mp3DuelResultSet(s32 player); /* -1 draw */


/* N64 display lists (mp3gfx.c): MP3 gMainGfxPos lists drawn with GX */
s32 Mp3CamUsed(s32 cam);
void Mp3GfxInit(void);
void Mp3GfxTickBegin(void);
void Mp3GfxTickEnd(void);
void Mp3GfxUse(void);
void Mp3GfxClose(void);
s16 Mp3GfxHookCreate(void *func, s32 flags);

#endif
