/* Mario Party 5 main.dol engine functions that MP4 lacks (or has with another meaning), done inside
 * each MP6 minigame REL by src/REL/mp6/lib (mp6engine.c, mp6data.c, mp6snd.c, mp6gw.c).
 * Prototypes are MP6's (MP6 decomp include/game/*.h). */
#ifndef MP6_ENGINE_H
#define MP6_ENGINE_H

#include "mp6/mp6base.h"

/* ---- camera view moves (MP6 objsysobj.c omCameraView*) ---- */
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
void omCameraViewSet(OMCAMERAVIEW *view);
void omCameraViewSetMulti(s16 cameraBit, OMCAMERAVIEW *view);
s16 omCameraViewMove(OMCAMERAVIEW *view, s32 time, s16 moveType);
s16 omCameraViewMoveMulti(u32 cameraBit, OMCAMERAVIEW *view, s32 time, s16 moveType);
s16 omCameraViewMoveSimple(OMCAMERAVIEW *view, s32 time);
s16 omCameraViewMoveSimpleMulti(u32 cameraBit, OMCAMERAVIEW *view, s32 time);
BOOL omCameraViewCheck(u32 cameraBit);

/* ---- wipe ---- */
void Mp6WipeCreate(s16 mode, s16 type, s16 maxTime);
void Mp6WipeFrame(void); /* every frame, after the game's processes */
u8 WipeCheckIn(void);
u8 Mp6WipeCheck(void);

/* ---- 3D ---- */
void Mp6CameraCreate(int cameraBit); /* MP6 Hu3DCameraCreate: MP6's default camera (aspect 1.2) */
void Hu3DCameraPosGet(int cameraBit, Vec *pos, Vec *up, Vec *target);
void Hu3DCameraPerspectiveGet(int cameraBit, float *fov, float *nearZ, float *farZ);
void Hu3DModelShadowMapReset(HU3DMODELID modelId);
void Hu3DModelShadowMapTPLvlSet(HU3DMODELID modelId, float tpLvl);
void Mp6ShadowUpdate(void); /* every frame: Hu3DShadowBuf -> MP4 */
void Mp6LightUpdate(void);  /* every frame: ambient colour and shine -> MP4's models and lights */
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
void Mp6LLightSpotSet(HU3DMODELID modelId, HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff);
void Mp6GLightSpotSet(HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff);
s32 Mp6MotionEndCheck(HU3DMODELID modelId); /* MP6 Hu3DMotionEndCheck (end frame) */
void Mp6MotionKill(HU3DMOTID motId);          /* MP6 Hu3DMotionKill (keeps motions in use) */
void Mp6MotionSet(HU3DMODELID modelId, HU3DMOTID motId);

/* ---- MP6 water (Hu3DWater*, used by a few games): not drawn yet ---- */
void Hu3DWaterCreate(s16 type, void *tex1, void *tex2, void *tex3, BOOL flag, HuVecF *pos, HuVecF *scale);
void Hu3DWaterTexPosSet(float x, float y, float z);
void Hu3DWaterTexScaleSet(float x, float y, float z);
void Hu3DWaterIndTexMtxSet(float (*mtx)[3]);
void Hu3DWaterCameraSet(u16 cameraBit);
void Hu3DWaterPadYSet(float y);
void Hu3DWaterGlowSet(s16 no, GXColor *color);
void Hu3DWaterHiliteSet(float value);

/* ---- windows: MP6's window records for translated code that looks into them (m677) ---- */
typedef s16 HUWINID;
void Mp6WinDataUpdate(void); /* every frame and when a window is made */
HUWINID HuWinExCreateFrame(float x, float y, s16 w, s16 h, s16 speakerNo, s16 frame);
void HuWinExOpen(HUWINID winId);
void HuWinExClose(HUWINID winId);
void HuWinExKill(HUWINID winId);

/* ---- memory ---- */
void *Mp6MemDirectMalloc(HeapID heap, s32 size); /* MP6 library buffers go away with the game */

/* ---- sound (lib/mp6snd.c): MP6 sound and music numbers ---- */
int Mp6HuAudFXPlay(int seId);
int Mp6HuAudFXPlayVol(int seId, s16 vol);
int Mp6HuAudFXPlayPan(int seId, s16 pan);
int Mp6HuAudBGMPlay(s16 musId);
int Mp6HuAudSeqPlay(s16 musId);
int Mp6HuAudSStreamPlay(s16 streamId);
int Mp6HuAudSStreamChanPlay(s16 streamId, s16 chan);
int Mp6HuAudJinglePlay(s16 jingleNo);
void Mp6HuAudSStreamFadeOut(int handle, s32 speed);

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

#endif
