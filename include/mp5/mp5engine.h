/* Mario Party 5 main.dol engine functions that MP4 lacks (or has with another meaning), done inside
 * each MP5 minigame REL by src/REL/mp5/lib (mp5engine.c, mp5data.c, mp5snd.c, mp5gw.c).
 * Prototypes are MP5's (MP5 decomp include/game/*.h). */
#ifndef MP5_ENGINE_H
#define MP5_ENGINE_H

#include "mp5/mp5base.h"

/* ---- camera view moves (MP5 objmain.c omCameraView*) ---- */
typedef struct omCameraView_s {
    HuVecF center;
    HuVecF rot;
    float zoom;
} OMCAMERAVIEW;
#define OM_CAMERA_SINGLE 0x10000
#define OM_CAMERAMOVE_SIMPLE 0
#define OM_CAMERAMOVE_COS 1
#define OM_CAMERAMOVE_LINEAR 2
#define OM_CAMERAMOVE_COSSIN 2
void Mp5CameraViewInit(void);
void Mp5EngineReset(void);
void Mp5TimingHookExec(void);
void Hu3DMotionTimingHookSet(HU3DMODELID modelId, void (*timingHook)(HU3DMODELID, HU3DMOTID, BOOL));
void Hu3DMotionTimingHookReset(HU3DMODELID modelId);
void omCameraViewSet(OMCAMERAVIEW *view);
void omCameraViewSetMulti(s16 cameraBit, OMCAMERAVIEW *view);
s16 omCameraViewMove(OMCAMERAVIEW *view, s32 time, s16 moveType);
s16 omCameraViewMoveMulti(u32 cameraBit, OMCAMERAVIEW *view, s32 time, s16 moveType);
s16 omCameraViewMoveSimple(OMCAMERAVIEW *view, s32 time);
s16 omCameraViewMoveSimpleMulti(u32 cameraBit, OMCAMERAVIEW *view, s32 time);
BOOL omCameraViewCheck(u32 cameraBit);

/* ---- wipe ---- */
void Mp5WipeCreate(s16 mode, s16 type, s16 maxTime);
void Mp5WipeFrame(void); /* every frame, after the game's processes */
void Mp5CharSndUpdate(void); /* part of Mp5CharTimingUpdate: volume and side of the moves' own sounds */
void Mp5SndVolPanSet(int handle, s16 vol, s16 pan); /* lib/mp5snd.c */
u8 Mp5WipeCheckEnd(void); /* MP5 WipeCheckEnd: TRUE while the wipe still runs */
u8 Mp5WipeCheck(void);

/* ---- 3D ---- */
void Mp5CameraCreate(int cameraBit); /* MP5 Hu3DCameraCreate: MP5's default camera (aspect 1.2) */
void Hu3DCameraPosGet(int cameraBit, Vec *pos, Vec *up, Vec *target);
void Hu3DCameraPerspectiveGet(int cameraBit, float *fov, float *nearZ, float *farZ);
void Hu3DModelShadowMapObjReset(HU3DMODELID modelId);
void Hu3DShadowColSet(u8 r, u8 g, u8 b);
void Hu3DShadowMultiCreate(float fov, float nearZ, float farZ, s16 cameraBit);
void Hu3DShadowMultiPosSet(HuVecF *pos, HuVecF *up, HuVecF *target, s16 cameraBit);
void Hu3DShadowMultiTPLvlSet(float tpLvl, s16 cameraBit);
void Hu3DShadowMultiColSet(u8 r, u8 g, u8 b, s16 cameraBit);
void Hu3DShadowMultiSizeSet(u16 size, s16 cameraBit);
HU3DLIGHTID Hu3DModelLightIdGet(HU3DMODELID modelId, const char *objName);
s16 Hu3DGLightParamGet(HU3DLIGHTID lightId, Vec *pos, Vec *dir, GXColor *color);
void Hu3DMotionClusterSpeedSet(HU3DMODELID modelId, s16 clusterNo, float speed);
void Hu3DMotionClusterTimeSet(HU3DMODELID modelId, s16 clusterNo, float time);
void Hu3DMotionAttrSet(HU3DMOTID motId, u16 attr);
void Hu3DMotionAttrReset(HU3DMOTID motId, u16 attr);
float Hu3DMotionOverlayMaxTimeGet(HU3DMODELID modelId);
void Hu3DMotionShiftTimeSet(HU3DMODELID modelId, float time);
void Hu3DSubMotionSet(HU3DMODELID modelId, HU3DMOTID motId, float time);
void Hu3DSubMotionReset(HU3DMODELID modelId);
void Hu3DSubMotionTimeSet(HU3DMODELID modelId, float time);
void Hu3DZClearLayerSet(s16 layerNo);
void Hu3DAmbColorSet(float r, float g, float b);
void Mp5LLightSpotSet(HU3DMODELID modelId, HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff);
void Mp5GLightSpotSet(HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff);
s32 Mp5MotionEndCheck(HU3DMODELID modelId); /* MP5 Hu3DMotionEndCheck (end frame) */
void Mp5MotionKill(HU3DMOTID motId);          /* MP5 Hu3DMotionKill (keeps motions in use) */
void Mp5MotionSet(HU3DMODELID modelId, HU3DMOTID motId);

/* ---- MP5 water (Hu3DWater*, used by a few games): drawn as MP4 can, see mp5water.c ---- */
void Hu3DWaterCreate(s16 type, void *tex1, void *tex2, void *tex3, BOOL flag, HuVecF *pos, HuVecF *scale);
void Hu3DWaterTexPosSet(float x, float y, float z);
void Hu3DWaterTexScaleSet(float x, float y, float z);
void Hu3DWaterIndTexMtxSet(float (*mtx)[3]);
void Hu3DWaterCameraSet(u16 cameraBit);
void Hu3DWaterPadYSet(float y);
void Hu3DWaterGlowSet(s16 no, GXColor *color);
void Hu3DWaterHiliteSet(float value);
void Hu3DWaterWaveCreate(HuVecF *pos, float a, float b);
extern u8 Hu3DWaterData[0x684];

/* ---- windows ---- */
typedef s16 HUWINID;
HUWINID HuWinExCreateFrame(float x, float y, s16 w, s16 h, s16 speakerNo, s16 frame); /* mp5engine.c: MP4 HuWinExCreateStyled */
void HuWinExOpen(HUWINID winId);
void HuWinExClose(HUWINID winId);
void HuWinExKill(HUWINID winId);

/* ---- sound (lib/mp5snd.c): MP5 sound and music numbers ---- */
int Mp5HuAudFXPlay(int seId);
int Mp5HuAudFXPlayVol(int seId, s16 vol);
int Mp5HuAudFXPlayVolPan(int seId, s16 vol, s16 pan);
int HuAudFXPlayPan(int seId, s16 pan);
int Mp5HuAudBGMPlay(s16 musId);
int Mp5HuAudSeqPlay(s16 musId);
int Mp5HuAudSStreamPlay(s16 streamId);
int HuAudSStreamChanPlay(s16 streamId, s16 chan);
void HuAudSStreamVolSet(int streamNo, u8 vol, u32 time);
int Mp5HuAudJinglePlay(s16 jingleNo);
void Mp5HuAudBGMFadeOut(int handle, s32 ms);
s32 Mp5SndSeGet(s32 mp5SeId); /* the running MP5 game's sound -> MP4 sound id, -1 none */

/* ---- OS / C runtime pieces ---- */
#ifndef TARGET_PC
long OSCheckActiveThreads(void);
#endif
OSPriority OSGetThreadPriority(OSThread *thread);
BOOL OSIsThreadTerminated(OSThread *thread);
void PSMTXTransApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z);
void PSMTXScaleApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z);
void GXSetVtxDescv(GXVtxDescList *list);
void GXSetVtxAttrFmtv(GXVtxFmt vtxfmt, const GXVtxAttrFmtList *list);

/* ---- records, minigame mode bits (MP5 mgdata.c) ---- */
u32 GWMgRecordGet(s32 recordNo);
void GWMgRecordSet(s32 recordNo, u32 value);
int MgSubModeGet(void);
extern int mgSubMode;
extern int m562CtrlNo;
extern s16 mgMatchMaxScore;
extern int lbl_80288A28;

#endif
