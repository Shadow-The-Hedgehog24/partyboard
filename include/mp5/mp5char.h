/* Mario Party 5 character numbers for the MP5 minigames.
 *
 * MP5 code indexes its own per-character tables (names, icons, colors, file numbers) with MP5's
 * numbers: 0 Mario 1 Luigi 2 Peach 3 Yoshi 4 Wario 5 Daisy 6 Waluigi 7 Toad 8 Boo 9 Koopa Kid
 * (10-12 = MP5's red/green/blue Koopa Kids). MP4 numbers its heroes 0 Mario 1 Luigi 2 Peach 3 Yoshi
 * 4 Wario 5 Donkey Kong 6 Daisy 7 Waluigi, and a guest (Toad, Toadette, Boo, Birdo, Dry Bones, Koopa Kid,
 * Bowser, Lancelot, Shadow, Pangoro, N64 skins...) plays in a hero's slot (chrman.c CharGuestGet).
 *
 * While an MP5 game runs, GwPlayerConf[i].charNo and every MGPLAYER charNo hold the MP5 number the game
 * should see: the character's own MP5 number when MP5 has the character, else a number no other player
 * in this game has (lowest first). Every engine call that takes a character goes through the Mp5Char*
 * wrappers below, which change it back to the MP4 number. The map is one to one per game.
 * lib/mp5char.c. */
#ifndef MP5_CHAR_H
#define MP5_CHAR_H

#include "mp5/mp5base.h"

#define MP5_CHARNO_MARIO 0
#define MP5_CHARNO_LUIGI 1
#define MP5_CHARNO_PEACH 2
#define MP5_CHARNO_YOSHI 3
#define MP5_CHARNO_WARIO 4
#define MP5_CHARNO_DAISY 5
#define MP5_CHARNO_WALUIGI 6
#define MP5_CHARNO_KINOPIO 7
#define MP5_CHARNO_TERESA 8
#define MP5_CHARNO_MINIKOOPA 9
#define MP5_CHARNO_NUM 10 /* players only ever get 0-9: every MP5 per-player table has these rows */

/* MP5 names (MP5 charman.h) */
#define CHARNO_MARIO 0
#define CHARNO_LUIGI 1
#define CHARNO_PEACH 2
#define CHARNO_YOSHI 3
#define CHARNO_WARIO 4
#define CHARNO_DAISY 5
#define CHARNO_WALUIGI 6
#define CHARNO_KINOPIO 7
#define CHARNO_TERESA 8
#define CHARNO_MINIKOOPA 9
#define CHARNO_MINIKOOPAR 10
#define CHARNO_MINIKOOPAG 11
#define CHARNO_MINIKOOPAB 12
#define MP5_CHARNO_MAX 13
#define CHAR_NPC_NO_BASE 14
#define CHAR_NPC_NONE -1
#define CHAR_MOTNO(dataNum) FILENUM(dataNum)
#define CHARMOT_DATANUM(dataNum, charName) (DATANUM(DATA_##charName##mot, FILENUM(dataNum)))
#define CHAR_DATANUM(dataNum, charName) (DATANUM(DATA_##charName, FILENUM(dataNum)))
#define CHARVOICEID(no) (MSM_SE_VOICE_MARIO + (no))
#define CHARSEID(no) (MSM_SE_MARIO + (no))
#define CHARNO_NONE -1

void Mp5CharMapInit(void);           /* Mp5GameStart: build the map from GWPlayerCfg */
s16 Mp5ChrToGame(s16 mp4CharNo);     /* MP4 number -> number MP5 code sees */
s16 Mp5ChrToEngine(s16 gameCharNo);  /* MP5 code number -> MP4 number (0 = Mario for nobody) */
s16 Mp5ChrTwin(s16 mp4CharNo);       /* MP5 character with the same body (own MP5 moves), -1 none */
BOOL Mp5ChrUsesMp5Moves(s16 charNo); /* TRUE if this MP5 charNo plays MP5 native motions */
s32 Mp5CharVoiceSePlay(s32 seId, s16 vol, s16 pan); /* -2 if seId is not an MP5 MSM_SE_VOICE_* id */
HU3DMODELID Mp5CharModelGet(s16 charNo); /* the model Mp5CharModelCreate made for this MP5 number */
BOOL Mp5CharDirCheck(u32 dataNum);   /* an MP5 character folder (mp5data.c asks) */
u32 Mp5CharDataNum(u32 dataNum);

/* engine calls with an MP5 character number (wrappers in lib/mp5char.c) */
HU3DMODELID Mp5CharModelCreate(s16 charNo, s16 model);
HU3DMOTID Mp5CharMotionCreate(s16 charNo, unsigned int dataNum);
HU3DMODELID Mp5CharModelMotListCreate(s16 charNo, s16 model, unsigned int *motDataNum, HU3DMOTID *motId);
void Mp5CharMotionKill(s16 charNo, unsigned int motId);
void Mp5CharMotionDataClose(s16 charNo);
void Mp5CharModelDataClose(s16 charNo);
void Mp5CharModelKill(s16 charNo);
void Mp5CharMotionSet(s16 charNo, HU3DMOTID motId);
char **Mp5CharModelEyeBmpGet(s16 charNo, s16 model);
char *Mp5CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo);
void Mp5ModelHookSet(HU3DMODELID modelId, char *objName, HU3DMODELID hookMdlId);
void Mp5ModelHookObjReset(HU3DMODELID modelId, char *objName);
void Mp5ModelObjPosGet(HU3DMODELID modelId, char *objName, Vec *pos);
void Mp5ModelObjMtxGet(HU3DMODELID modelId, char *objName, Mtx mtx);
void Mp5MotionForceSet(s16 modelId, char *objName, u32 attr, float val);
void Mp5CharMotionTimeSet(s16 charNo, float time);
float Mp5CharMotionTimeGet(s16 charNo);
float Mp5CharMotionMaxTimeGet(s16 charNo);
BOOL Mp5CharMotionEndCheck(s16 charNo);
HU3DMOTID Mp5CharMotionShiftIDGet(s16 charNo);
void Mp5CharMotionShiftSet(s16 charNo, HU3DMOTID motId, float start, float end, u32 attr);
float Mp5CharMotionShiftTimeGet(s16 charNo);
void Mp5CharMotionSpeedSet(s16 charNo, float speed);
void Mp5CharMotionStartEndSet(s16 charNo, float start, float end);
void Mp5CharModelAttrSet(s16 charNo, u32 attr);
void Mp5CharModelAttrReset(s16 charNo, u32 attr);
float Mp5CharModelHeightGet(s16 charNo);
s32 Mp5CharModelTimingHookNoGet(s16 charNo);
void Mp5CharTimingUpdate(void);
void Mp5CharModelHookDustCreate(s16 charNo, char *objName);
void Mp5CharModelHitCreate(s16 charNo);
void Mp5CharModelShoeHitCreate(s16 charNo);
void Mp5CharMotionVoiceOnSet(s16 charNo, s16 motNo, BOOL voiceOn);
void Mp5CharModelVoicePanAutoSet(s16 charNo, BOOL voicePanAuto);
void Mp5CharModelFxFlagSet(s16 charNo, BOOL fxFlag);
void Mp5CharMotionUpdateSet(s16 charNo, unsigned int dataNum, BOOL updateF);
void Mp5CharModelStepFxSet(s16 charNo, s16 stepFx);
void Mp5CharModelLandDustCreate(s16 charNo, HuVecF *pos);
void Mp5CharModelCryCreate(s16 charNo, float yOfs, float ofsY);
void Mp5CharModelVoicePanSet(s16 charNo, s16 pan);
void Mp5CharModelVoiceVolSet(s16 charNo, s16 vol);
void Mp5CharWinLoseVoicePlay(s16 charNo, unsigned int motId, s16 seId);
void Mp5CharLoseVoicePlay(s16 charNo1, s16 charNo2, s16 charNo3, s16 charNo4);
s16 Mp5CharMotionTotalTimeGet(s16 charNo, int motNo);
s16 Mp5CharMotionExtraTimeGet(s16 charNo, int motNo);
s32 Mp5CharFXPlay(s16 charNo, s16 seId);
s32 Mp5CharFXPlayPan(s16 charNo, s16 seId, s16 pan);
s32 Mp5CharFXPlayVolPan(s16 charNo, s16 seId, s16 vol, s16 pan);
void Mp5CharEffectDustCreate(s16 cameraBit, float scale, HuVecF *pos);
void Mp5CharEffectCryCreate(s16 cameraBit, HuVecF *pos, HuVecF *offset, float scale);
extern unsigned int charDataDirTbl[MP5_CHARNO_MAX][6]; /* MP5 table: model / motion data numbers */

#ifndef MP5_CHAR_ENGINE
/* MP5 library code (src/REL/mp5/lib) uses MP5 names with MP5 numbers */
#define CharModelCreate Mp5CharModelCreate
#define CharMotionCreate Mp5CharMotionCreate
#define CharModelMotListCreate Mp5CharModelMotListCreate
#define CharMotionKill Mp5CharMotionKill
#define CharMotionDataClose Mp5CharMotionDataClose
#define CharModelDataClose Mp5CharModelDataClose
#define CharModelKill Mp5CharModelKill
#define CharMotionSet Mp5CharMotionSet
#define CharModelEyeBmpGet Mp5CharModelEyeBmpGet
#define CharModelItemHookGet Mp5CharModelItemHookGet
#define CharMotionTimeSet Mp5CharMotionTimeSet
#define CharMotionTimeGet Mp5CharMotionTimeGet
#define CharMotionMaxTimeGet Mp5CharMotionMaxTimeGet
#define CharMotionEndCheck Mp5CharMotionEndCheck
#define CharMotionShiftIDGet Mp5CharMotionShiftIDGet
#define CharMotionShiftSet Mp5CharMotionShiftSet
#define CharMotionShiftTimeGet Mp5CharMotionShiftTimeGet
#define CharMotionSpeedSet Mp5CharMotionSpeedSet
#define CharMotionStartEndSet Mp5CharMotionStartEndSet
#define CharModelAttrSet Mp5CharModelAttrSet
#define CharModelAttrReset Mp5CharModelAttrReset
#define CharModelHeightGet Mp5CharModelHeightGet
#define CharModelTimingHookNoGet Mp5CharModelTimingHookNoGet
#define CharModelHookDustCreate Mp5CharModelHookDustCreate
#define CharModelHitCreate Mp5CharModelHitCreate
#define CharModelShoeHitCreate Mp5CharModelShoeHitCreate
#define CharMotionVoiceOnSet Mp5CharMotionVoiceOnSet
#define CharModelVoicePanAutoSet Mp5CharModelVoicePanAutoSet
#define CharModelFxFlagSet Mp5CharModelFxFlagSet
#define CharMotionUpdateSet Mp5CharMotionUpdateSet
#define CharModelStepFxSet Mp5CharModelStepFxSet
#define CharModelLandDustCreate Mp5CharModelLandDustCreate
#define CharModelCryCreate Mp5CharModelCryCreate
#define CharModelVoicePanSet Mp5CharModelVoicePanSet
#define CharModelVoiceVolSet Mp5CharModelVoiceVolSet
#define CharWinLoseVoicePlay Mp5CharWinLoseVoicePlay
#define CharLoseVoicePlay Mp5CharLoseVoicePlay
#define CharMotionTotalTimeGet Mp5CharMotionTotalTimeGet
#define CharMotionExtraTimeGet Mp5CharMotionExtraTimeGet
#define CharFXPlay Mp5CharFXPlay
#define CharFXPlayPan Mp5CharFXPlayPan
#define CharFXPlayVolPan Mp5CharFXPlayVolPan
#define CharEffectDustCreate Mp5CharEffectDustCreate
#define CharEffectCryCreate Mp5CharEffectCryCreate
#endif

#endif
