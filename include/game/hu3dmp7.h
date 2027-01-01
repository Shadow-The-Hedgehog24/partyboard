#ifndef _GAME_HU3DMP7_H
#define _GAME_HU3DMP7_H
#include "version.h"
/* Mario Party 7 3D engine pieces MP4 lacks, under MP7's names, for the recompiled MP7
   minigames (src/REL/mp7). Implemented in hsfman.c / hsfdraw.c. */
#include "game/hu3d.h"

/* Called for every material with HSF_MATERIAL_MATHOOK (flag 1 << 13) of a model that has a
   hook, instead of the engine's own TEV setup. */
typedef void (*HU3DMATHOOK)(HU3DDRAWOBJ *drawObj, HSFMATERIAL *matP);

SHARED_SYM extern HU3DMATHOOK Hu3DMatHookTbl[HU3D_MODEL_MAX];
SHARED_SYM extern s32 Hu3DReflectCamF;

SHARED_SYM extern s32 Hu3DTevStageNum;
SHARED_SYM extern s32 Hu3DTexGenNum;
void Hu3DTevStageNoTexSet(HU3DDRAWOBJ *drawObj, HSFMATERIAL *matP);
void Hu3DTevStageTexSet(HU3DDRAWOBJ *drawObj, HSFMATERIAL *matP);
void Hu3DModelMatHookSet(s16 modelId, HU3DMATHOOK hook);
void Hu3DMatLightSet(HU3DMODEL *modelP, u32 flags, f32 hilitePower);
void Hu3DCameraLayerHookSet(s16 camBit, s16 layerNo, HU3DLAYERHOOK hook);
void Hu3DCameraLayerHookReset(s16 camBit, s16 layerNo);
void Hu3DCameraReflectCreate(s16 camBit, f32 x, f32 y, f32 z, f32 d);
void Hu3DCameraReflectKill(s16 camBit);
void Hu3DZClear(s16 layerNo);
/* v17z223: a stand-in object for an MP7 item hook (a-itemhook-fl/fr/body/l/r) that this model
   lacks, or NULL (hsfman.c). forHook: only mesh objects (Hu3DModelHookSet). */
char *Hu3DMp7HookAlias(s16 modelId, char *objName, BOOL forHook);

#endif
