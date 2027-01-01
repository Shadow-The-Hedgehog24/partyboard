/* Mario Party 6 character numbers for the MP6 minigames.
 *
 * MP6 code indexes its own per-character tables (names, icons, colors, file numbers) with MP6's
 * numbers: 0 Mario 1 Luigi 2 Peach 3 Yoshi 4 Wario 5 Daisy 6 Waluigi 7 Toad 8 Boo 9 Koopa Kid
 * 10 Toadette (11-13 = MP6's red/green/blue Koopa Kids). MP4 numbers its heroes 0 Mario 1 Luigi 2 Peach 3 Yoshi
 * 4 Wario 5 Donkey Kong 6 Daisy 7 Waluigi, and a guest (Toad, Toadette, Boo, Birdo, Dry Bones, Koopa Kid,
 * Bowser, Lancelot, Shadow, Pangoro, N64 skins...) plays in a hero's slot (chrman.c CharGuestGet).
 *
 * While an MP6 game runs, GwPlayerConf[i].charNo and every MP6 player actor hold the MP6 number the game
 * should see: the character's own MP6 number when MP6 has the character, else a number no other player
 * in this game has (lowest first). Every engine call that takes a character goes through the Mp6Char*
 * wrappers below, which change it back to the MP4 number. The map is one to one per game.
 * lib/mp6char.c. */
#ifndef MP6_CHAR_H
#define MP6_CHAR_H

#include "mp6/mp6base.h"

#define MP6_CHARNO_MARIO 0
#define MP6_CHARNO_LUIGI 1
#define MP6_CHARNO_PEACH 2
#define MP6_CHARNO_YOSHI 3
#define MP6_CHARNO_WARIO 4
#define MP6_CHARNO_DAISY 5
#define MP6_CHARNO_WALUIGI 6
#define MP6_CHARNO_KINOPIO 7
#define MP6_CHARNO_TERESA 8
#define MP6_CHARNO_MINIKOOPA 9
#define MP6_CHARNO_KINOPIKO 10
#define MP6_CHARNO_NUM 11 /* players only ever get 0-10: every MP6 per-player table has these rows */
#define MP6_CHARNO_MAX 14

/* MP6 sound numbers of a character (MP6 msm_se.h): Mario's block stands for the player's own */
#define MP6_SE_CHAR_BASE 177       /* 30 effects per character */
#define MP6_SE_CHARVOICE_BASE 573  /* 24 voice lines per character */
#define MP6_SE_CHARMIC_BASE 837    /* 6 microphone lines per character */
#define MP6_VOICE(no) (MP6_SE_CHARVOICE_BASE + (no))

void Mp6CharMapInit(void);           /* Mp6GameStart: build the map from GWPlayerCfg */
s16 Mp6ChrToGame(s16 mp4CharNo);     /* MP4 number -> number MP6 code sees */
s16 Mp6ChrToEngine(s16 gameCharNo);  /* MP6 code number -> MP4 number (0 = Mario for nobody) */
s16 Mp6ChrTwin(s16 mp4CharNo);       /* MP6 character with the same body (own MP6 moves), -1 none */
HU3DMODELID Mp6CharModelGet(s16 charNo); /* the model Mp6CharModelCreate made for this MP6 number */
BOOL Mp6CharDirCheck(u32 dataNum);   /* an MP6 character folder (mp6data.c asks) */
u32 Mp6CharDataNum(u32 dataNum);

/* engine calls with an MP6 character number (wrappers in lib/mp6char.c) */
HU3DMODELID Mp6CharModelCreate(s16 charNo, s16 model);
HU3DMOTID Mp6CharMotionCreate(s16 charNo, unsigned int dataNum);
HU3DMODELID Mp6CharModelMotListCreate(s16 charNo, s16 model, unsigned int *motDataNum, HU3DMOTID *motId);
void Mp6CharMotionKill(s16 charNo, unsigned int motId);
void Mp6CharMotionDataClose(s16 charNo);
void Mp6CharModelDataClose(s16 charNo);
void Mp6CharModelKill(s16 charNo);
void Mp6CharMotionSet(s16 charNo, HU3DMOTID motId);
char **Mp6CharModelEyeBmpGet(s16 charNo, s16 model);
char *Mp6CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo);
void Mp6CharMotionTimeSet(s16 charNo, float time);
float Mp6CharMotionTimeGet(s16 charNo);
float Mp6CharMotionMaxTimeGet(s16 charNo);
BOOL Mp6CharMotionEndCheck(s16 charNo);
HU3DMOTID Mp6CharMotionShiftIDGet(s16 charNo);
void Mp6CharMotionShiftSet(s16 charNo, HU3DMOTID motId, float start, float end, u32 attr);
float Mp6CharMotionShiftTimeGet(s16 charNo);
void Mp6CharMotionSpeedSet(s16 charNo, float speed);
void Mp6CharMotionStartEndSet(s16 charNo, float start, float end);
void Mp6CharModelAttrSet(s16 charNo, u32 attr);
void Mp6CharModelAttrReset(s16 charNo, u32 attr);
float Mp6CharModelHeightGet(s16 charNo);
s32 Mp6CharModelTimingHookNoGet(s16 charNo);
void Mp6CharModelHookDustCreate(s16 charNo, char *objName);
void Mp6CharModelHitCreate(s16 charNo);
void Mp6CharModelShoeHitCreate(s16 charNo);
void Mp6CharMotionVoiceOnSet(s16 charNo, s16 motNo, BOOL voiceOn);
void Mp6CharModelVoicePanAutoSet(s16 charNo, BOOL voicePanAuto);
void Mp6CharModelFxFlagSet(s16 charNo, BOOL fxFlag);
void Mp6CharMotionUpdateSet(s16 charNo, unsigned int dataNum, BOOL updateF);
void Mp6CharModelLandDustCreate(s16 charNo, HuVecF *pos);
void Mp6CharModelCryCreate(s16 charNo, float yOfs, float ofsY);
void Mp6CharModelVoicePanSet(s16 charNo, s16 pan);
void Mp6CharModelVoiceVolSet(s16 charNo, s16 vol);
void Mp6CharWinLoseVoicePlay(s16 charNo, unsigned int motId, s16 seId);
void Mp6CharLoseVoicePlay(s16 charNo1, s16 charNo2, s16 charNo3, s16 charNo4);
s16 Mp6CharMotionTotalTimeGet(s16 charNo, int motNo);
s16 Mp6CharMotionExtraTimeGet(s16 charNo, int motNo);
s32 Mp6CharFXPlay(s16 charNo, s16 seId);
s32 Mp6CharFXPlayPan(s16 charNo, s16 seId, s16 pan);
s32 Mp6CharFXPlayVolPan(s16 charNo, s16 seId, s16 vol, s16 pan);
void Mp6CharEffectDustCreate(s16 cameraBit, float scale, HuVecF *pos);
void Mp6CharEffectCryCreate(s16 cameraBit, HuVecF *pos, HuVecF *offset, float scale);
void Mp6CharModelVoiceFlagSet(s16 charNo, BOOL fxFlag);
s32 Mp6_CharFXPlay(s16 charNo, s16 seId, u8 voiceFlag);
s16 Mp6CharLightCreateV(HuVecF *pos, HuVecF *dir, GXColor *color);
void Mp6CharLightInfinitytSet(void);
void Mp6CharLightStaticSet(BOOL staticF);
void Mp6CharModelLandDustCreateStep(s16 charNo, HuVecF *pos);
void Mp6CharModelStepSet(s16 charNo, s16 step);
u32 Mp6CharAttrGet(s16 charNo);
void Mp6CharEffectSmokeCreateScale(s16 cameraBit, HuVecF *pos, float scale);
void Mp6CharTimingUpdate(void);      /* every frame */
void Mp6CharSndUpdate(void);         /* part of it: volume and side of the moves' own sounds */
void Mp6SndVolPanSet(int handle, s16 vol, s16 pan); /* lib/mp6snd.c */
/* the cross-rig prop seam (Antigravity's game/charhook.h goes behind these) */
void Mp6ModelHookSet(HU3DMODELID modelId, char *objName, HU3DMODELID hookMdlId);
void Mp6ModelHookObjReset(HU3DMODELID modelId, char *objName);
void Mp6ModelObjPosGet(HU3DMODELID modelId, char *objName, Vec *pos);
void Mp6ModelObjMtxGet(HU3DMODELID modelId, char *objName, Mtx mtx);
void Mp6MotionForceSet(s16 modelId, char *objName, u32 attr, float val);
extern unsigned int CharDataDirTbl[MP6_CHARNO_MAX][6]; /* MP6 table: model / motion data numbers */
extern char *CharHeadObjNameTbl[MP6_CHARNO_MAX + 1];

#endif
