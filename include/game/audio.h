#ifndef _GAME_AUDIO_H
#define _GAME_AUDIO_H

#include "dolphin.h"
#include "game/msm_grpset.h"
#include "version.h"

typedef struct sndGrpTbl_s {
    s16 ovl;
    s16 grpSet;
    s32 auxANo;
    s32 auxBNo;
    s8 auxAVol;
    s8 auxBVol;
} SNDGRPTBL;


void HuAudInit(void);
s32 HuAudStreamPlay(char *name, BOOL flag);
void HuAudStreamVolSet(s16 vol);
void HuAudStreamPauseOn(void);
void HuAudStreamPauseOff(void);
void HuAudStreamFadeOut(s32 streamNo);
void HuAudAllStop(void);
void HuAudFadeOut(s32 speed);
int HuAudFXPlay(int seId);
int HuAudFXPlayVol(int seId, s16 vol);
int HuAudFXPlayVolPan(int seId, s16 vol, s16 pan);
void HuAudFXStop(int seNo);
void HuAudFXAllStop(void);
void HuAudFXFadeOut(int seNo, s32 speed);
void HuAudFXPanning(int seNo, s16 pan);
void HuAudFXListnerSet(Vec *pos, Vec *heading, float sndDist, float sndSpeed);
void HuAudFXListnerSetEX(Vec *pos, Vec *heading, float sndDist, float sndSpeed, float startDis, float frontSurDis, float backSurDis);
void HuAudFXListnerUpdate(Vec *pos, Vec *heading);
int HuAudFXEmiterPlay(int seId, Vec *pos);
void HuAudMp7OrbSndSet(void); /* MP7 orb sounds on the board (audio.c); on an MP6 board its MP6 bank */
void HuAudMp1BoardSndSet(void);
void HuAudMp2BoardSndSet(void); /* MP2 item sounds, MP7X entry 301 (audio.c) */
void HuAudMp3BoardSndSet(void); /* MP3 item/board sounds, MP7X entry 300 (audio.c) */
void HuAudMp3BoardBankSet(s32 no); /* MP3 board events bank (Chilly Waters 372) in a second slot (audio.c) */
s32 Mp7SndSeGet(s32 mp7Id);
s32 Mp6SndSeGet(s32 mp6Id); /* v17z297: MSM id of a Mario Party 6 board sound, -1 if not loaded */
s32 HuAudMp6FXPlay(s32 mp6Id); /* v17z297: play a Mario Party 6 board sound (-1 = silent) */
s32 Mp5SndSeGet(s32 mp5Id); /* MP5 boards: MSM id of a Mario Party 5 board sound, -1 if not loaded */
s32 HuAudMp5FXPlay(s32 mp5Id); /* MP5 boards: play a Mario Party 5 board sound (-1 = silent) */
s32 HuAudMp5FXEmiterPlay(s32 mp5Id, Vec *pos);
void HuAudFXEmiterUpDate(int seNo, Vec *pos);
void HuAudFXListnerKill(void);
void HuAudFXPauseAll(BOOL pauseF);
s32 HuAudFXStatusGet(int seNo);
s32 HuAudFXPitchSet(int seNo, s16 pitch);
s32 HuAudFXVolSet(int seNo, s16 vol);
s32 HuAudSeqPlay(s16 musId);
void HuAudSeqStop(s32 musNo);
void HuAudSeqFadeOut(s32 musNo, s32 speed);
void HuAudSeqAllFadeOut(s32 speed);
void HuAudSeqAllStop(void);
void HuAudSeqPauseAll(BOOL pause);
void HuAudSeqPause(s32 musNo, s32 pause, s32 speed);
s32 HuAudSeqMidiCtrlGet(s32 musNo, s8 channel, s8 ctrl);
s32 HuAudSStreamPlay(s16 streamId);
void HuAudSStreamStop(s32 seNo);
void HuAudSStreamFadeOut(s32 seNo, s32 speed);
void HuAudSStreamAllFadeOut(s32 speed);
void HuAudSStreamAllStop(void);
s32 HuAudSStreamStatGet(s32 seNo);
void HuAudDllSndGrpSet(u16 ovl);
void HuAudSndGrpSetSet(s16 grpSet);
void HuAudSndGrpSet(s16 grpId);
void HuAudSndCommonGrpSet(s16 grp, BOOL delGrpF);
void HuAudAUXSet(s32 auxA, s32 auxB);
void HuAudAUXVolSet(s8 volA, s8 volB);
void HuAudSndCharGrpSet(s16 ovl);
void HuAudMp7InstGrpSet(void); /* v17z226: rules screen of an MP7 game: groups 113 + 25 only, its music runs into the game */
s32 HuAudGuestSelVoicePlay(s16 guest); /* v17z222: a guest's cheer on the character select, -1 if it cannot */
s32 PlayerFXPlay(s16 player, s16 seId);
s32 PlayerFXPlayPos(s16 player, s16 seId, Vec *pos);
void PlayerFXStop(s16 player, s16 seId);
s32 CharFXPlay(s16 charNo, s16 seId);
s32 HuAudGuestLinePlay(s16 charNo, s16 slot); /* Lancelot build: a guest line past slot 50, -1 if off */
s32 CharFXPlayPos(s16 charNo, s16 seId, Vec *pos);
void CharFXStop(s16 charNo, s16 seId);

#define ANN_SE_START        0
#define ANN_SE_FINISH       1
#define ANN_SE_NEW_RECORD   2
#define ANN_SE_DRAW         3
#define ANN_SE_MISS         4
#define ANN_SE_READY        5
#define ANN_SE_GO           6
#define ANN_SE_TIME_UP      7
#define ANN_SE_GAME_OVER    8
#define ANN_SE_STRIKE       9
#define ANN_SE_GOT_ITEM     10
#define ANN_SE_CHANCE_TIME  11
#define ANN_SE_321_GO       12
#define ANN_SE_GOT_ITEM_ALT 13
#define ANN_SE_CHANCE_ALT   14
#define ANN_SE_MAX          15

s32 HuAudAnnouncerSeGet(s32 clipId);
s32 HuAudAnnouncerPlay(s32 clipId, s32 fallbackSe);
s32 HuAudAnnouncerPreview(s32 announcer);
void HuAudAnnouncerPreviewStop(void);
s32 HuAudP3JokePreload(void);
s32 HuAudP3JokePlay(void);

SHARED_SYM extern SNDGRPTBL sndGrpTable[];

SHARED_SYM extern float Snd3DBackSurDisOffset;
SHARED_SYM extern float Snd3DFrontSurDisOffset;
SHARED_SYM extern float Snd3DStartDisOffset;
SHARED_SYM extern float Snd3DSpeedOffset;
SHARED_SYM extern float Snd3DDistOffset;
SHARED_SYM extern BOOL musicOffF;
SHARED_SYM extern u8 fadeStat;

#endif
