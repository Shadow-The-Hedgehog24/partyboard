/* MP7 port (SHARED, owned by the 4-player thread). Include this first in every MP7 minigame
 * file (src/REL/mp7/m7NNDll/). It gives MP7's helper library (MgSeq, MgTimer, MgScore, GMes,
 * MgActor/MgPlayer, ColMap) and maps MP7's engine calls onto Mario Party 4.
 * Every redirect below has a real exported function (Mp7...) for code translated from MP7's
 * binaries, which cannot see macros. See /mnt/project-files/mp7-minigames/SHARED.md. */
#ifndef MP7_COMPAT_H
#define MP7_COMPAT_H

#include "mp7/mp7base.h"
#include "mp7/gamemes.h"
#include "mp7/mgtimer.h"
#include "mp7/mgscore.h"
#include "mp7/seqman.h"
#include "mp7/colman.h"
#include "mp7/actman.h"
#include "mp7/mp7mg_list.h"

/* ---- players (MP7 GwPlayerConf -> MP4 GWPlayerCfg) ---- */
#define MP7_PLAYER_CHAR(n) (GWPlayerCfg[n].character)
#define MP7_PLAYER_PAD(n) (GWPlayerCfg[n].pad_idx)
#define MP7_PLAYER_COM(n) (GWPlayerCfg[n].iscom)
#define MP7_PLAYER_DIF(n) (GWPlayerCfg[n].diff)
#define MP7_PLAYER_GRP(n) (GWPlayerCfg[n].group)
s16 Mp7TeamGet(s32 player);
s16 Mp7CharNo(s16 mp4CharNo);  /* MP7 character id (guests included) for MP7 per-character tables */
s16 Mp4CharNo(s16 mp7CharNo);  /* -1 for MP7's own characters */
#define MP7_CHAR_MARIO 0
#define MP7_CHAR_LUIGI 1
#define MP7_CHAR_PEACH 2
#define MP7_CHAR_YOSHI 3
#define MP7_CHAR_WARIO 4
#define MP7_CHAR_DAISY 5
#define MP7_CHAR_WALUIGI 6
#define MP7_CHAR_TOAD 7
#define MP7_CHAR_BOO 8
#define MP7_CHAR_TOADETTE 9
#define MP7_CHAR_BIRDO 10
#define MP7_CHAR_DRYBONES 11
#define MP7_CHAR_KOOPAKID 12              /* team of player n in a 2v2 (MP4 group) */
void Mp7CoinWinAdd(s32 player, s32 coins); /* minigame prize; nothing in practice (MP4 FLAG(1,12)) */
void Mp7CoinWinSet(s32 player, s32 coins);
float Mp7PadStkXf(s32 pad);              /* MP7 HuPadStkXf[pad]: -1..1 */
float Mp7PadStkYf(s32 pad);
u32 frandom(u32 seed);                  /* MP7: Park-Miller step, 0 = seed from the clock */

/* ---- data numbers ---- */
/* MP7 data dir ids (alphabetical, see mp7-minigames/2v2/tools/mp7_datadirs.json) */
#define MP7_DIR_MARIO 0xAA    /* mario.bin: 5 models then the minigame motions */
#define MP7_DIR_MARIOMOT 0xB0 /* mariomot.bin: 44 common motions (copies of mario.bin files) */
#define MP7_DIR_MGCONST 0xBA  /* mgconst.bin -> data/mp7mgconst.bin via Mp7DataNum */
#define MP7_DIR_EFFECT 0x2B   /* effect.bin -> data/mp7effect.bin via Mp7DataNum */
#define MP7_DIR_INSTPIC 0x32  /* instpic.bin -> data/mp7instpic.bin */
/* Any MP7 data number a translated game reads: its shared archives, other ported games'
 * archives, character models/motions; logs and passes through what MP4 has no copy of. */
u32 Mp7GameDataNum(u32 dataNum);
s16 Mp7EspEntry(u32 dataNum, s16 prio, s16 bank); /* espEntry with an MP7 data number */
void Mp7HeapCheck(s32 line); /* diagnostic, see lib/mp7heapchk.c */
#define MP7_MARIO(n) ((MP7_DIR_MARIO << 16) | (n))
#define MP7_MARIOMOT(n) ((MP7_DIR_MARIOMOT << 16) | (n))
/* A minigame's own files: DATA_MAKE_NUM(DATADIR_M7NN, n), n = MP7's file number (repacked in order) */
s32 Mp7MotDataNum(s16 charNo, u32 dataNum); /* MP7 Mario motion number -> this MP4 character's motion */
HU3DMOTID Mp7CharMotionCreate(s16 charNo, u32 dataNum);
HU3DMODELID CharModelMotListCreate(s16 charNo, s16 model, unsigned int *motDataNum, HU3DMOTID *motId);
void CharModelLandDustCreate(s16 charNo, HuVecF *pos);
HU3DMODELID Mp7CharModelCreate(s16 charNo, s16 model); /* notes the model for CharModelAttrSet */
HU3DMODELID Mp7CharModelGet(s16 charNo);
void CharModelAttrSet(s16 charNo, u32 attr);
void CharModelAttrReset(s16 charNo, u32 attr);
void CharEffectSmokeCreateScale(s16 cameraBit, HuVecF *pos, float scale);
void CharModelVoiceFlagSet(s16 charNo, BOOL flag);  /* no-op on MP4 */
void CharModelVoicePanSet(s16 charNo, s16 pan);     /* no-op on MP4 */
void CharModelVoiceVolSet(s16 charNo, s16 vol);     /* no-op on MP4 */
#ifndef MP7_NO_REDIRECT
#define CharMotionCreate(charNo, dataNum) Mp7CharMotionCreate((charNo), (dataNum))
#define CharModelCreate(charNo, model) Mp7CharModelCreate((charNo), (model))
#endif

/* ---- 3D engine bits MP7 has ---- */
void Mp7ModelPosGet(s16 mdlId, HuVecF *pos); /* MP7 Hu3DModelPosGet */
void Mp7ModelRotGet(s16 mdlId, HuVecF *rot); /* MP7 Hu3DModelRotGet */
#define Hu3DModelPosGet Mp7ModelPosGet
#define Hu3DModelRotGet Mp7ModelRotGet
void Hu3DShadowMultiCreate(float fov, float nearZ, float farZ, s32 camBit);
void Hu3DShadowMultiColSet(u8 r, u8 g, u8 b, s32 camBit);
void Hu3DShadowMultiPosSet(HuVecF *pos, HuVecF *up, HuVecF *target, s32 camBit);
void Hu3DShadowMultiTPLvlSet(float tpLvl, s32 camBit);
void Hu3DShadowMultiSizeSet(u16 size, s16 camBit);
void Hu3DCameraPerspectiveGet(s16 camBit, float *fov, float *nearZ, float *farZ);
void Hu3DModelMtxSet(s16 mdlId, Mtx mtx);
void Hu3DModelShadowMapReset(s16 mdlId);
void HuSprGrpAttrSet(HUSPRGRPID gid, u32 attr);
void Hu3DParManLayerSet(s16 parManId, s16 layer);
float CharModelHeightGet(s16 charNo);   /* MP4 character id in, MP7's height table */
extern u8 GwCommon[0xB48];              /* MP7 GwCommon: byte 6 bit 2 = rumble on */
void Mp7GwCommonSync(void);
void HuAudSStreamPauseFadeOut(s32 streamId, s32 speed);

/* ---- camera view moves (MP5/MP7 omCameraView*) ---- */
typedef struct Mp7CameraView_s {
    HuVecF center;
    HuVecF rot;
    float zoom;
} OMCAMERAVIEW;
#define OM_CAMERA_SINGLE 0x10000
#define OM_CAMERAMOVE_SIMPLE 0
#define OM_CAMERAMOVE_COS 1
#define OM_CAMERAMOVE_LINEAR 2
void omCameraViewSet(OMCAMERAVIEW *view);
void omCameraViewSetMulti(s16 cameraBit, OMCAMERAVIEW *view);
s16 omCameraViewMove(OMCAMERAVIEW *view, s32 time, s16 moveType);
s16 omCameraViewMoveMulti(u32 camera, OMCAMERAVIEW *view, s32 time, s16 moveType);
BOOL omCameraViewCheck(u32 cameraBit);

/* ---- pads: MP7's float arrays as functions (-1..1, triggers 0..1) ---- */
float Mp7PadSubStkXf(s32 pad);
float Mp7PadSubStkYf(s32 pad);
float Mp7PadTrigLf(s32 pad);
float Mp7PadTrigRf(s32 pad);

/* ---- Dolphin SDK pieces MP4's SDK lacks, and the C++ array runtime ---- */
void PSMTXTransApply(const Mtx src, Mtx dst, float x, float y, float z);
#undef MTXTransApply
#define MTXTransApply PSMTXTransApply
void GXSetVtxAttrFmtv(GXVtxFmt vtxfmt, const GXVtxAttrFmtList *list);
void GXSetVtxDescv(GXVtxDescList *list);
void GXSetProjectionv(const f32 *p);

/* ---- records (RAM only for now; MP4's save has no room for MP7 records) ---- */
u32 Mp7MgRecordGet(s32 recordNo);
void Mp7MgRecordSet(s32 recordNo, u32 value);
u32 GWMgRecordGet(s32 recordNo);       /* real functions, same as Mp7MgRecordGet/Set */
void GWMgRecordSet(s32 recordNo, u32 value);

/* ---- per-game start (mp7extra.c): GwSystem/MgDataTbl reset, GwCommon sync, and a process
 * that refreshes MP7's float pad arrays every frame. Mp7SndMapSet and MgSeqCreate call it. */
void Mp7GameStart(void);
extern float HuPadStkXf[4], HuPadStkYf[4], HuPadSubStkXf[4], HuPadSubStkYf[4];
extern float HuPadTrigLf[4], HuPadTrigRf[4];

/* ---- more MP7 main.dol functions (mp7extra.c) ---- */
void HuSprGrpAttrReset(HUSPRGRPID gid, u32 attr);
int HuAudFXPlayPan(int seId, s16 pan);
s32 CharFXPlayPan(s16 charNo, s32 seId, s16 pan);
void Hu3DMotionClusterSpeedSet(s16 mdlId, s16 clusterNo, float speed);
float Hu3DMotionShapeTimeGet(s16 mdlId);
u8 Hu3DModelLightBitReset(s16 mdlId, s16 bit);       /* ignored on MP4 */
s16 Hu3DModelLightIdGet(s16 mdlId, char *objName);
s16 Hu3DGLightParamGet(s16 lightId, HuVecF *pos, HuVecF *dir, GXColor *color);
void Hu3DShadowColSet(u8 r, u8 g, u8 b);              /* no-op */
void Hu3DBloomSet(s32 a, s32 b, s32 c);               /* no-op */
void Hu3DBloomPowerSet(float power);                  /* no-op */
void Hu3DBloomFadeSet(float fade, s32 time);          /* no-op */
u32 CharAttrGet(s16 charNo);                          /* 0 */
void CharModelStepSet(s16 charNo, s8 step);
void CharMotionUpdateSet(s16 charNo, u32 dataNum, s32 flag); /* no-op */
void CharModelLandDustCreateStep(s16 charNo, HuVecF *pos);  /* no-op */
void CharModelCryCreate(s16 charNo, s32 flag);              /* no-op */
void ColMapFlagClear(void);                           /* MP7 fn_800821B0 */

/* ---- sound ---- MP7 ids do not exist in MP4's bank yet. Each game maps the ids it uses:
 *   static const MP7SNDMAP fx[] = { { 0x60B, 0x123 }, { -1, -1 } };
 *   static const MP7SNDMAP bgm[] = { { MP7SND_STREAM + 0x35, MP7SND_STREAM + 2 }, { -1, -1 } };
 *   Mp7SndMapSet(fx, bgm);   // in ObjectSetup
 * Unmapped ids are silent. A bgm entry >= MP7SND_STREAM is a stream (key: MP7 stream, value:
 * MP4 stream); below it a sequence. */
typedef struct Mp7SndMap_s {
    s32 mp7Id;
    s32 mp4Id;
} MP7SNDMAP;
#define MP7SND_STREAM 0x10000
#define MP7SND_CHAR 0x20000   /* fx key for a character voice (MP7 _CharFXPlay) -> MP4 CharFXPlay id */
s32 _CharFXPlay(s16 charNo, s32 seId, u8 flag);
void Mp7SndMapSet(const MP7SNDMAP *fx, const MP7SNDMAP *bgm);
int Mp7HuAudFXPlay(int seId);
int Mp7HuAudFXPlayVolPan(int seId, s16 vol, s16 pan);
void Mp7HuAudSndGrpSet(s16 grpId);           /* no-op: audio.c loads the game's MP7 sound bank */
s32 Mp7SndSeGet(s32 mp7Id);                  /* main.dol audio.c: MSM id of the running MP7 game's sound, -1 */
s32 Mp7HuAudBGMPlay(s32 musId);
s32 Mp7HuAudSeqPlay(s16 musId);
s32 Mp7HuAudSStreamPlay(s16 streamId);
void Mp7HuAudBGMFadeOut(s32 handle, s32 speed); /* stops whichever kind the last play started */
s32 Mp7MusicStreamGet(s32 mp7Stream);             /* MP7 stream 51-73 -> MP4 stream, -1 */
#ifndef MP7_NO_REDIRECT
#define HuAudFXPlay Mp7HuAudFXPlay
#define HuAudFXPlayVolPan Mp7HuAudFXPlayVolPan
#define HuAudBGMPlay Mp7HuAudBGMPlay
#define HuAudSeqPlay Mp7HuAudSeqPlay
#define HuAudSStreamPlay Mp7HuAudSStreamPlay
#endif

#endif
