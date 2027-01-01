#ifdef BYTESWAPPING
#include "port/byteswap.h"
#endif
#include "game/audio.h"
#include "game/chrman.h"
#include "game/frand.h"
#include "game/memory.h"
#include "game/gamework.h"
#include "game/armem.h"
#include "game/msm.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/gamework_data.h"
#include "string.h"
#include "game/objsub.h"
#include "game/process.h"
#include "mp7/mp7deluxe.h"

#ifndef DVDRead
#define DVDRead(fileInfo, addr, length, offset) DVDReadPrio((fileInfo), (addr), (length), (offset), 2)
#endif

#define HUMSMHEAP_SIZE 0x13FC00

#define MSM_FILE_PATH "/sound/mpgcsnd.msm"
#define PDT_FILE_PATH "/sound/mpgcstr.pdt"

static int HuSePlay(int seId, MSM_SEPARAM *param);

SHARED_SYM s32 charVoiceGroupStat[8];
static s32 sndFXBuf[64][2];
#define CHAR_FX_RECENT_MAX 8
static s32 charFxRecent[CHARNO_MAX][CHAR_FX_RECENT_MAX];
static u8 charFxRecentPos[CHARNO_MAX];

static s16 Hu3DAudVol;
static s16 sndGroupBak;
static BOOL auxANoBak;
static BOOL auxBNoBak;
static s8 HuAuxAVol;
static s8 HuAuxBVol;
float Snd3DBackSurDisOffset;
float Snd3DFrontSurDisOffset;
float Snd3DStartDisOffset;
float Snd3DSpeedOffset;
float Snd3DDistOffset;
BOOL musicOffF;
u8 fadeStat;

static char *lbl_8012E9AC[] = {
    "sound/MPNGC02.son",
    "sound/MPNGC16.son",
    ""
};

void HuAudInit(void)
{
    MSM_INIT msmInit;
    MSM_ARAM msmAram;
    s32 result;
    s16 i;

    msmInit.heap = HuMemDirectMalloc(HEAP_SOUND, HUMSMHEAP_SIZE);
    msmInit.heapSize = HUMSMHEAP_SIZE;
    msmInit.msmPath = MSM_FILE_PATH;
    msmInit.pdtPath = PDT_FILE_PATH;
    msmInit.open = NULL;
    msmInit.read = NULL;
    msmInit.close = NULL;
    msmAram.skipARInit = TRUE;
    msmAram.aramEnd = HU_AMEM_BASE;
    result = msmSysInit(&msmInit, &msmAram);

    if (result < 0) {
        OSReport("MSM(Sound Manager) Error:Error Code %d\n", result);
        while (1);
    }
    if (OSGetSoundMode() == OS_SOUND_MODE_MONO) {
        msmSysSetOutputMode(SND_OUTPUTMODE_MONO);
    } else {
        msmSysSetOutputMode(SND_OUTPUTMODE_SURROUND);
    }
    for (i = 0; i < 64; i++) {
        sndFXBuf[i][0] = -1;
    }
    for (i = 0; i < 8; i++) {
        s16 j;
        charVoiceGroupStat[i] = 0;
        charFxRecentPos[i] = 0;
        for (j = 0; j < CHAR_FX_RECENT_MAX; j++) {
            charFxRecent[i][j] = -1;
        }
    }
    sndGroupBak = MSM_GRPSET_NONE;
    auxANoBak = auxBNoBak = -1;
    fadeStat = 0;
    musicOffF = 0;
}

s32 HuAudStreamPlay(char *name, BOOL flag) {
    return 0;
}

void HuAudStreamVolSet(s16 vol) {
    AISetStreamVolLeft(vol);
    AISetStreamVolRight(vol);
    Hu3DAudVol = vol;
}

void HuAudStreamPauseOn(void) {
    AISetStreamPlayState(0);
}

void HuAudStreamPauseOff(void) {
    AISetStreamPlayState(1);
}

void HuAudStreamFadeOut(s32 arg0) {
}

void HuAudAllStop(void) {
    HuAudSeqAllStop();
    HuAudFXAllStop();
    HuAudSStreamAllStop();
}

void HuAudFadeOut(s32 speed) {
    HuAudFXAllStop();
    HuAudSeqAllFadeOut(speed);
    HuAudSStreamAllFadeOut(speed);
}

extern s32 (*mpsMusHook)(s32 kind, s32 no); /* game/board/mpsboard.h: Mario Party Superstars boards, 2 = jingle, 3 = sound */

int HuAudFXPlay(int seId)
{
    WipeState *wipe = &wipeData;

    if (mpsMusHook != NULL) {
        seId = mpsMusHook(3, seId);
        if (seId < 0) {
            return -1;
        }
    }
    if (omSysExitReq != 0 || (wipeData.mode == WIPE_MODE_OUT && wipe->time / wipe->duration > 0.5)) {
        return 0;
    }
    return HuAudFXPlayVolPan(seId, MSM_VOL_MAX, MSM_PAN_CENTER);
}

int HuAudFXPlayVol(int seId, s16 vol) {
    if (omSysExitReq != 0) {
        return 0;
    }
    return HuAudFXPlayVolPan(seId, vol, MSM_PAN_CENTER);
}

int HuAudFXPlayVolPan(int seId, s16 vol, s16 pan)
{
    MSM_SEPARAM seParam;

    if (omSysExitReq) {
        return 0;
    }
    seParam.flag = MSM_SEPARAM_VOL|MSM_SEPARAM_PAN;
    seParam.vol = vol;
    seParam.pan = pan;
    return HuSePlay(seId, &seParam);
}

void HuAudFXStop(int seNo) {
    msmSeStop(seNo, 0);
}

void HuAudFXAllStop(void) {
    msmSeStopAll(0, 0);
}

void HuAudFXFadeOut(int seNo, s32 speed) {
    msmSeStop(seNo, speed);
}

void HuAudFXPanning(int seNo, s16 pan) {
    MSM_SEPARAM param;

    if (omSysExitReq == 0) {
        param.flag = MSM_SEPARAM_PAN;
        param.pan = pan;
        msmSeSetParam(seNo, &param);
    }
}

void HuAudFXListnerSet(Vec *pos, Vec *heading, float sndDist, float sndSpeed)
{
    if(omSysExitReq) {
      return;
    }
    HuAudFXListnerSetEX(pos, heading,
        sndDist + Snd3DDistOffset,
        sndSpeed + Snd3DSpeedOffset,
        Snd3DStartDisOffset,
        Snd3DFrontSurDisOffset + (0.25 * sndDist + Snd3DStartDisOffset),
        Snd3DBackSurDisOffset + (0.25 * sndDist + Snd3DStartDisOffset));
}

void HuAudFXListnerSetEX(Vec *pos, Vec *heading, float sndDist, float sndSpeed, float startDis, float frontSurDis, float backSurDis)
{
    MSM_SELISTENER listener;
    if(omSysExitReq) {
      return;
    }
    listener.flag = MSM_LISTENER_STARTDIS|MSM_LISTENER_FRONTSURDIS|MSM_LISTENER_BACKSURDIS;
    listener.startDis = startDis + Snd3DStartDisOffset;
    listener.frontSurDis = frontSurDis + Snd3DFrontSurDisOffset;
    listener.backSurDis = backSurDis + Snd3DBackSurDisOffset;
    msmSeSetListener(pos, heading, sndDist + Snd3DDistOffset, sndSpeed + Snd3DSpeedOffset, &listener);
#ifdef DEBUG_AUDIO_LOG
    OSReport("//////////////////////////////////\n");
    OSReport("sndDist %f\n", sndDist);
    OSReport("sndSpeed %f\n", sndSpeed);
    OSReport("startDis %f\n", listener.startDis);
    OSReport("frontSurDis %f\n", listener.frontSurDis);
    OSReport("backSurDis %f\n", listener.backSurDis);
    OSReport("//////////////////////////////////\n");
#endif
}

void HuAudFXListnerUpdate(Vec *pos, Vec *heading)
{
    if (omSysExitReq) {
        return;
    }
    msmSeUpdataListener(pos, heading);
}

int HuAudFXEmiterPlay(int seId, Vec *pos)
{
    MSM_SEPARAM seParam;
    if(omSysExitReq) {
      return 0;
    }
    seParam.flag = MSM_SEPARAM_POS;
    seParam.pos.x = pos->x;
    seParam.pos.y = pos->y;
    seParam.pos.z = pos->z;
    return HuSePlay(seId, &seParam);
}

void HuAudFXEmiterUpDate(int seNo, Vec *pos)
{
    MSM_SEPARAM param;
    if(omSysExitReq) {
        return;
    }
    param.flag = MSM_SEPARAM_POS;
    param.pos.x = pos->x;
    param.pos.y = pos->y;
    param.pos.z = pos->z;
    msmSeSetParam(seNo, &param);
}

void HuAudFXListnerKill(void) {
    msmSeDelListener();
}

void HuAudFXPauseAll(BOOL pauseF) {
    msmSePauseAll(pauseF, 100);
}

s32 HuAudFXStatusGet(int seNo) {
    return msmSeGetStatus(seNo);
}

s32 HuAudFXPitchSet(int seNo, s16 pitch)
{
    MSM_SEPARAM param;
    if(omSysExitReq) {
        return 0;
    }
    param.flag = MSM_SEPARAM_PITCH;
    param.pitch = pitch;
    return msmSeSetParam(seNo, &param);
}

s32 HuAudFXVolSet(int seNo, s16 vol)
{
    MSM_SEPARAM param;

    if(omSysExitReq) {
        return 0;
    }
    param.flag = MSM_SEPARAM_VOL;
    param.vol = vol;
    return msmSeSetParam(seNo, &param);
}

s32 HuAudSeqPlay(s16 musId) {
    s32 channel;

    if (musicOffF || omSysExitReq) {
        return 0;
    }
    channel = msmMusPlay(musId, NULL);
    return channel;
}

void HuAudSeqStop(s32 musNo) {
    if (musicOffF || omSysExitReq) {
        return;
    }
    msmMusStop(musNo, 0);
}

void HuAudSeqFadeOut(s32 musNo, s32 speed) {
    if (musicOffF) {
        return;
    }
    msmMusStop(musNo, speed);
}

void HuAudSeqAllFadeOut(s32 speed) {
    s16 i;

    for (i = 0; i < MSM_MUS_MAX; i++) {
        if (msmMusGetStatus(i) == MSM_MUS_PLAY) {
            msmMusStop(i, speed);
        }
    }
}

void HuAudSeqAllStop(void) {
    msmMusStopAll(FALSE, 0);
}

void HuAudSeqPauseAll(BOOL pause) {
    msmMusPauseAll(pause, 100);
}

void HuAudSeqPause(s32 musNo, s32 pause, s32 speed) {
    if (musicOffF || omSysExitReq) {
        return;
    }
    msmMusPause(musNo, pause, speed);
}

s32 HuAudSeqMidiCtrlGet(s32 musNo, s8 channel, s8 ctrl) {
    if (musicOffF || omSysExitReq) {
        return 0;
    }
    return msmMusGetMidiCtrl(musNo, channel, ctrl);
}

extern s32 (*boardMusSwapHook)(BOOL stream, s32 no); /* game/board/audio.c */

s32 HuAudSStreamPlay(s16 streamId) {
    MSM_STREAMPARAM param;
    s32 result;

    if (musicOffF || omSysExitReq) {
        return 0;
    }
    if (mpsMusHook != NULL && mpsMusHook(2, streamId) > 0) { /* Mario Party Superstars boards */
        param.flag = MSM_STREAMPARAM_NONE;
        result = msmStreamPlay(mpsMusHook(2, streamId), &param);
        if (result >= 0) {
            return result;
        }
    }
    param.flag = MSM_STREAMPARAM_NONE ;
    if (boardMusSwapHook != NULL && boardMusSwapHook(TRUE, streamId) > 0) { /* Super Mario Party boards 12-23 */
        result = msmStreamPlay(boardMusSwapHook(TRUE, streamId), &param);
        if (result >= 0) {
            return result;
        }
    }
    result = msmStreamPlay(streamId, &param);
    return result;
}

void HuAudSStreamStop(s32 seNo) {
    if (musicOffF) {
        return;
    }
    msmStreamStop(seNo, 0);
}

void HuAudSStreamFadeOut(s32 seNo, s32 speed) {
    if (musicOffF) {
        return;
    }
    msmStreamStop(seNo, speed);
}

void HuAudSStreamAllFadeOut(s32 speed) {
    msmStreamStopAll(speed);
}

void HuAudSStreamAllStop(void) {
    msmStreamStopAll(0);
}

s32 HuAudSStreamStatGet(s32 seNo) {
    return msmStreamGetStatus(seNo);
}

SNDGRPTBL sndGrpTable[] = {
    { DLL_bootdll, MSM_GRPSET_NONE, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_instdll, MSM_GRPSET_NONE, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m401dll, MSM_GRPSET_MG401, MSM_AUXA_DEFAULT, 2, 64, 64 },
    { DLL_m402dll, MSM_GRPSET_MG402, MSM_AUXA_DEFAULT, 3, 48, 32 },
    { DLL_m403dll, MSM_GRPSET_MG403, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m404dll, MSM_GRPSET_MG404, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m405dll, MSM_GRPSET_MG405, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, 64, 32 },
    { DLL_m406dll, MSM_GRPSET_MG406, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m407dll, MSM_GRPSET_MG407, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m408dll, MSM_GRPSET_MG408, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m409dll, MSM_GRPSET_MG409, MSM_AUXA_DEFAULT, 4, -1, -1 },
    { DLL_m410dll, MSM_GRPSET_MG410, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m411dll, MSM_GRPSET_MG411, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m412dll, MSM_GRPSET_MG412, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m413dll, MSM_GRPSET_MG413, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m414dll, MSM_GRPSET_MG414, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m415dll, MSM_GRPSET_MG415, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m416dll, MSM_GRPSET_MG416, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m417dll, MSM_GRPSET_MG417, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m418dll, MSM_GRPSET_MG418, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, 64, 64 },
    { DLL_m419dll, MSM_GRPSET_MG419, MSM_AUXA_DEFAULT, 6, -1, -1 },
    { DLL_m420dll, MSM_GRPSET_MG420, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m421dll, MSM_GRPSET_MG421, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m422dll, MSM_GRPSET_MG422, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m423dll, MSM_GRPSET_MG423, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m424dll, MSM_GRPSET_MG424, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m425dll, MSM_GRPSET_MG425, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m426dll, MSM_GRPSET_MG426, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m427dll, MSM_GRPSET_MG427, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, 64, 72 },
    { DLL_m428dll, MSM_GRPSET_MG428, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m429dll, MSM_GRPSET_MG429, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m430dll, MSM_GRPSET_MG430, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m431dll, MSM_GRPSET_MG431, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m432dll, MSM_GRPSET_MG432, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, 48, 32 },
    { DLL_m433dll, MSM_GRPSET_MG433, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m434dll, MSM_GRPSET_MG434, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m435dll, MSM_GRPSET_MG435, MSM_AUXA_DEFAULT, 9, 32, 64 },
    { DLL_m436dll, MSM_GRPSET_MG436, MSM_AUXA_DEFAULT, 10, 32, 64 },
    { DLL_m437dll, MSM_GRPSET_MG437, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, 32, 64 },
    { DLL_m438dll, MSM_GRPSET_MG438, MSM_AUXA_DEFAULT, 11, -1, -1 },
    { DLL_m439dll, MSM_GRPSET_MG439, MSM_AUXA_DEFAULT, 12, 48, 32 },
    { DLL_m440dll, MSM_GRPSET_MG440, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m441dll, MSM_GRPSET_MG441, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m442dll, MSM_GRPSET_MG442, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m443dll, MSM_GRPSET_MG443, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m444dll, MSM_GRPSET_MG444, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m445dll, MSM_GRPSET_MG445, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m446dll, MSM_GRPSET_MG446, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m447dll, MSM_GRPSET_MG447, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m448dll, MSM_GRPSET_MG448, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m449dll, MSM_GRPSET_MG449, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m450dll, MSM_GRPSET_MG450, MSM_AUXA_DEFAULT, 13, 64, 64 },
    { DLL_m451dll, MSM_GRPSET_MG451, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m453dll, MSM_GRPSET_MG453, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m455dll, MSM_GRPSET_MG455, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m456dll, MSM_GRPSET_MG456, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m457dll, MSM_GRPSET_MG457, MSM_AUXA_DEFAULT, 14, 64, 32 },
    { DLL_m458dll, MSM_GRPSET_MG458, MSM_AUXA_DEFAULT, 15, 64, 32 },
    { DLL_m459dll, MSM_GRPSET_MG459, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m460dll, MSM_GRPSET_MG460, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m461dll, MSM_GRPSET_MG461, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m462dll, MSM_GRPSET_MG462, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_m463dll, MSM_GRPSET_MG463, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_mentdll, MSM_GRPSET_NONE, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_mgmodedll, MSM_GRPSET_CMN, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_modeseldll, MSM_GRPSET_INIT, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_modeltestdll, MSM_GRPSET_MG401, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_msetupdll, MSM_GRPSET_INIT, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_mstorydll, MSM_GRPSET_MSTORY, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_mstory2dll, MSM_GRPSET_MSTORY, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_mstory3dll, MSM_GRPSET_MSTORY3, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_nisdll, MSM_GRPSET_BD1, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_option, MSM_GRPSET_NONE, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_present, MSM_GRPSET_NONE, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_resultdll, MSM_GRPSET_NONE, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_safdll, MSM_GRPSET_INIT, MSM_AUXA_DEFAULT, 2, 127, 127 },
    { DLL_selmenuDLL, MSM_GRPSET_INIT, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_w01dll, MSM_GRPSET_BD1, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_w02dll, MSM_GRPSET_BD2, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_w03dll, MSM_GRPSET_BD3, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_w04dll, MSM_GRPSET_BD4, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_w05dll, MSM_GRPSET_BD5, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_w06dll, MSM_GRPSET_BD6, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_w10dll, MSM_GRPSET_BD10, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_w20dll, MSM_GRPSET_BD20, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_w21dll, MSM_GRPSET_BD21, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_mpexdll, 4, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_ztardll, MSM_GRPSET_NONE, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_e3setupDLL, MSM_GRPSET_INIT, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_staffdll, MSM_GRPSET_NONE, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, -1, -1 },
    { DLL_NONE, MSM_GRPSET_NONE, MSM_AUXA_DEFAULT, MSM_AUXB_DEFAULT, 0, 0 }
};

/* MP7 port: Mario Party 7 minigames' own sound banks.
   tools/mp7/mk_mp7snd.py copies each MP7 minigame's MSM group out of MP7_SND.msm with new ids and
   appends it to mpgcsnd.msm, found by a 32 byte footer ('MP7X', block offset, block size) at the end
   of the file. When an MP7 minigame overlay loads its sounds, the minigame set is cut down to the
   shared minigame groups, m402's group slot is pointed at the MP7 bank and loaded, and the game's
   sound effects are copied into MSM sound slots 0x380-0x3FF (empty in MP4). The slot is put back
   after the next overlay unloads the groups. Without the appended block nothing changes. */
#define MP7X_MAGIC 0x4D503758
#define MP7X_GRP 27       /* m402's group, only in its own set: borrowed while an MP7 game runs */
#define MP7X_GRP_MG0 113  /* the shared minigame groups of every MP4 minigame set */
#define MP7X_GRP_MG1 25
#define MP7X_SE 0x380
#define MP7X_SE_MAX 128
#define MP7X_GAME_MAX 512 /* MP7 minigames + Deluxe Cruise + MP7 orbs + MP6 boards + MP1/MP2/MP3 minigame & board banks */
typedef struct {
    s16 mgNo;
    s16 seNum;
    s32 rowOfs;
    s32 dataOfs;
    s32 dataSize;
    s32 sampOfs;
    s32 sampSize;
    s32 pad[2];
} MP7XGAME;
typedef struct {
    u32 magic;
    s32 num;
    s32 gid;
    s32 pad;
    MP7XGAME game[MP7X_GAME_MAX];
} MP7XHEAD;
extern MSM_GRP_INFO *msmSysGetGrpInfoPtr(s32 grpId);
extern MSM_SE *msmSeGetIndexPtr(s32 seId);
static u8 ATTRIBUTE_ALIGN(32) mp7xBuf[0x4020]; /* MP7XHEAD (16 + 32 * MP7X_GAME_MAX bytes), read as whole 32 byte blocks */
static u8 ATTRIBUTE_ALIGN(32) mp7xRowBuf[MP7X_SE_MAX * 20 + 64];
static s8 mp7xStat = -1;
static s8 mp7xGrpSet;
static MSM_GRP_INFO mp7xGrpBak;
static u16 mp7xSeId[MP7X_SE_MAX];
static u8 mp7xSeTag[MP7X_SE_MAX]; /* v17z297: 0 = an MP7 sound id, 6 = a Mario Party 6 sound id */
static s16 mp7xSeNum;
#define MP7X_GRP2 29      /* m404's group, only in its own set (README-banks.md) */
static s8 mp7xGrp2Set; /* MP3 port: a second bank (MP3 board events, MP7X entry 372) in group slot 29 */
static s16 mp7xGrp2Id = MP7X_GRP2;
static MSM_GRP_INFO mp7xGrp2Bak;
#define ANN_SE_BASE 0x4E0 /* empty MSM_SE slots 0x4E0-0x4EF for minigame announcer voice banks (911-918) */
static u16 annSeClip[ANN_SE_MAX];
static s16 annSeNum;
static s8 annLoadedId;
static s32 annPreviewHandle = -1;
static s8 selVoxGuest; /* v17z222: guest + 1 whose voice group sits in the MP7X slot (character select) */
static MSM_GRP_INFO selVoxGrpBak;
static s32 selVoxHandle = -1;
static s32 mp7xMsmEntryNum = -1;

#define SNDGRP_TIMEOUT 500
#define SNDGRP_FALLBACK_TIMEOUT 100

static void SndGrpWait(OSTick tickStart)
{
    if (HuPrcCurrentGet() != NULL) {
        while ((msmMusGetNumPlay(TRUE) != 0 || msmSeGetNumPlay(TRUE) != 0)
            && OSTicksToMilliseconds(OSGetTick() - tickStart) < SNDGRP_TIMEOUT) {
            HuPrcVSleep();
        }
    } else {
        while ((msmMusGetNumPlay(TRUE) != 0 || msmSeGetNumPlay(TRUE) != 0)
            && OSTicksToMilliseconds(OSGetTick() - tickStart) < SNDGRP_FALLBACK_TIMEOUT) {
        }
    }
}

static void Mp7xCopyMsmSe(MSM_SE *dst, const u8 *src)
{
    if (dst == NULL || src == NULL) {
        return;
    }
    memcpy(dst, src, sizeof(MSM_SE));
#ifdef BYTESWAPPING
    byteswap_u16(&dst->gid);
    byteswap_u16(&dst->fxId);
    byteswap_s16(&dst->pitchBend);
#endif
}

static BOOL Mp7xMsmOpen(DVDFileInfo *file)
{
    if (mp7xMsmEntryNum < 0) {
        mp7xMsmEntryNum = DVDConvertPathToEntrynum(MSM_FILE_PATH);
        if (mp7xMsmEntryNum < 0) {
            return FALSE;
        }
    }
    return DVDFastOpen(mp7xMsmEntryNum, file);
}

static void Mp7SndInit(void)
{
    DVDFileInfo file;
    MP7XHEAD *head = (MP7XHEAD *)mp7xBuf;
    u32 *foot = (u32 *)mp7xRowBuf;
    s32 ofs;

    mp7xStat = 0;
    if (mp7xMsmEntryNum < 0) {
        mp7xMsmEntryNum = DVDConvertPathToEntrynum(MSM_FILE_PATH);
    }
    if (!Mp7xMsmOpen(&file)) {
        return;
    }
    if (file.length >= 64 && (file.length & 31) == 0 && DVDRead(&file, mp7xRowBuf, 32, file.length - 32) == 32) {
#ifdef BYTESWAPPING
        byteswap_u32(&foot[0]);
        byteswap_u32(&foot[1]);
#endif
        if (foot[0] == MP7X_MAGIC) {
            ofs = (s32)foot[1];
            if (ofs > 0 && (ofs & 31) == 0 && ofs + (s32)sizeof(mp7xBuf) <= (s32)file.length
                && DVDRead(&file, mp7xBuf, sizeof(mp7xBuf), ofs) == sizeof(mp7xBuf)) {
#ifdef BYTESWAPPING
                byteswap_u32(&head->magic);
                byteswap_s32(&head->num);
                byteswap_s32(&head->gid);
                byteswap_s32(&head->pad);
#endif
                if (head->magic == MP7X_MAGIC && head->num > 0 && head->num <= MP7X_GAME_MAX) {
#ifdef BYTESWAPPING
                    s32 k;
                    for (k = 0; k < head->num; k++) {
                        byteswap_s16(&head->game[k].mgNo);
                        byteswap_s16(&head->game[k].seNum);
                        byteswap_s32(&head->game[k].rowOfs);
                        byteswap_s32(&head->game[k].dataOfs);
                        byteswap_s32(&head->game[k].dataSize);
                        byteswap_s32(&head->game[k].sampOfs);
                        byteswap_s32(&head->game[k].sampSize);
                        byteswap_s32(&head->game[k].pad[0]);
                        byteswap_s32(&head->game[k].pad[1]);
                    }
#endif
                    mp7xStat = 1;
                }
            }
        }
    }
    DVDClose(&file);
#ifdef DEBUG_AUDIO_LOG
    OSReport("MP7 minigame sounds %d\n", mp7xStat);
#endif
}

/* after msmSysDelGroupAll/msmSysDelGroupBase: the borrowed group slot is free again */
static s8 mp7xInstBase; /* v17z226: instDll loaded the lean MP7 set (HuAudMp7InstGrpSet), nothing changed since */

static void Mp7SndRestore(void)
{
    mp7xInstBase = 0; /* the groups it loaded are gone */
    if (mp7xGrpSet) {
        *msmSysGetGrpInfoPtr(MP7X_GRP) = mp7xGrpBak;
        mp7xGrpSet = 0;
    }
    if (mp7xGrp2Set) {
        *msmSysGetGrpInfoPtr(mp7xGrp2Id) = mp7xGrp2Bak;
        mp7xGrp2Set = 0;
        mp7xGrp2Id = MP7X_GRP2;
    }
    mp7xSeNum = 0;
    annSeNum = 0;
    annLoadedId = 0;
    annPreviewHandle = -1;
    selVoxHandle = -1;
    if (selVoxGuest) { /* v17z222: the select screen's guest voice group went with the others */
        *msmSysGetGrpInfoPtr(MP7X_GRP) = selVoxGrpBak;
        selVoxGuest = 0;
    }
}

/* MSM sound id for MP7 sound effect mp7Id of the running MP7 minigame, or -1 */
s32 Mp7SndSeGet(s32 mp7Id)
{
    s16 i;

    for (i = 0; i < mp7xSeNum; i++) {
        if (mp7xSeId[i] == mp7Id && mp7xSeTag[i] != 6 /* merge 12-16: MP1/2/3 rows carry their own tag (3) */) {
            return MP7X_SE + i;
        }
    }
    return -1;
}

/* v17z255: how many MP7 sounds the loaded MP7 bank holds (0 = none loaded), for orbmp7.c's report */
s32 Mp7SndSeNumGet(void)
{
    return mp7xGrpSet ? mp7xSeNum : 0;
}

static BOOL Mp7SndBankLoad(s32 no, BOOL keep);

static s32 Mp7xPortMgNoGet(s16 ovl)
{
    s32 no;

    no = Mp7MgOvlNo(ovl);
    if (no < 0) {
        no = Mp7DeluxeOvlNo(ovl); /* Deluxe Cruise 8-player games */
    }
    if (no < 0) {
        no = Mp3MgOvlNo(ovl); /* MP3 port: entry 3NN = the MP3 game's sounds (tools/mk_mp3snd.py) */
    }
    if (no < 0) {
        no = Mp2MgOvlNo(ovl); /* MP2 port: entry 2NN = the MP2 game's sounds */
    }
    if (no < 0) {
        no = Mp1MgOvlNo(ovl); /* MP1 port: entry 1NN = the MP1 game's sounds */
    }
    if (no < 0) {
        no = Mp5MgOvlNo(ovl); /* MP5 port: entry 5NN = the MP5 game's sounds */
    }
    if (no < 0) {
        no = Mp6MgOvlNo(ovl); /* MP6 port: entry 6NN = the MP6 game's sounds */
    }
    if (no < 0) {
        no = Mp10MgOvlNo(ovl); /* MP10 port: entry 10NN = the MP10 game's sounds */
    }
    return no;
}

static BOOL Mp7SndOvlSet(s16 ovl)
{
    s32 no;
    BOOL keep;

    mp7xSeNum = 0;
    /* v17z226: the rules screen already holds the MP7 games' shared groups (113, 25) and its music
     * may still be playing: only the game's own bank goes on top, like an MP4 game's ObjectSetup
     * adding its group. instDll reported set 18 so the overlay change kept them; whatever happens
     * below, the next overlay reloads its whole set. */
    keep = mp7xInstBase && sndGroupBak == MSM_GRPSET_MG401;
    mp7xInstBase = 0;
    if (keep) {
        sndGroupBak = MSM_GRPSET_NONE;
    }
    no = Mp7xPortMgNoGet(ovl);
    if (no < 0) {
        return keep;
    }
    return Mp7SndBankLoad(no, keep);
}

/* load MP7X entry 'no' (700 + MP7 minigame number, 700 = the MP7 orb sounds) into the borrowed group
   slot. keep: the groups already loaded stay (rules screen, board); else only the shared minigame ones */
static BOOL Mp7SndBankLoad(s32 no, BOOL keep)
{
    MP7XHEAD *head = (MP7XHEAD *)mp7xBuf;
    MP7XGAME *game;
    MSM_GRP_INFO *grpInfo;
    MSM_SE *se;
    DVDFileInfo file;
    s32 ofs, len, n, i;
    u8 *row;
    BOOL baseLoaded = keep;

    mp7xSeNum = 0;
    if (mp7xStat < 0) {
        Mp7SndInit();
    }
    if (!mp7xStat) {
        return baseLoaded;
    }
    for (i = 0; i < head->num; i++) {
        if (head->game[i].mgNo == no) {
            break;
        }
    }
    if (i >= head->num) {
        if (no == 700) { /* v17z256: say so (the orb bank was skipped by mk_mp7snd.py and nothing told) */
            OSReport("MP7 orb sounds: no orb bank in mpgcsnd.msm (re-run tools/mp7/mk_mp7snd.py with 'orbs')\n");
        }
        return baseLoaded;
    }
    game = &head->game[i];
    grpInfo = msmSysGetGrpInfoPtr(MP7X_GRP);
    n = game->seNum;
    if (n > MP7X_SE_MAX) {
        n = MP7X_SE_MAX;
    }
    if (grpInfo == NULL || msmSeGetIndexPtr(MP7X_SE + MP7X_SE_MAX - 1) == NULL || !Mp7xMsmOpen(&file)) {
        return baseLoaded;
    }
    ofs = game->rowOfs & ~31;
    len = (game->rowOfs + n * 20 - ofs + 31) & ~31;
    if (len > (s32)sizeof(mp7xRowBuf) || DVDRead(&file, mp7xRowBuf, len, ofs) != len) {
        DVDClose(&file);
        return baseLoaded;
    }
    DVDClose(&file);
    for (i = 0; i < n; i++) {
        row = &mp7xRowBuf[game->rowOfs - ofs + i * 20];
        mp7xSeId[i] = (row[0] << 8) | row[1];
        mp7xSeTag[i] = row[3];
        se = msmSeGetIndexPtr(MP7X_SE + i);
        Mp7xCopyMsmSe(se, row + 4);
    }
    /* keep only the shared minigame groups of the set just loaded, then the MP7 bank */
    /* v17z222: instDll now loads this same set for MP7 games (rules music), so HuAudSndGrpSetSet
     * skips its own stop-and-wait here; the rules music may still be fading. Stop it first. */
    if (!keep) {
        msmMusStopAll(1, 0);
        msmSeStopAll(1, 0);
        msmStreamStopAll(0);
        {
            OSTick tickStart = OSGetTick();
            SndGrpWait(tickStart);
        }
        msmSysDelGroupAll();
        Mp7SndRestore();
        HuAudSndGrpSet(MP7X_GRP_MG0);
        HuAudSndGrpSet(MP7X_GRP_MG1);
        sndGroupBak = MSM_GRPSET_NONE;
        baseLoaded = TRUE;
    }
    {
        void *buf;
        s32 res;
        s32 size = game->sampSize;

        if (size <= 0) {
            return baseLoaded;
        }
        mp7xGrpBak = *grpInfo;
        grpInfo->gid = head->gid;
        grpInfo->stackNo = 1;
        grpInfo->subGrpId = 0;
        grpInfo->dataOfs = game->dataOfs;
        grpInfo->dataSize = game->dataSize;
        grpInfo->sampOfs = game->sampOfs;
        grpInfo->sampSize = game->sampSize;
        buf = HuMemDirectMalloc(HEAP_MODEL, size);
        if (buf == NULL) {
            buf = HuMemDirectMalloc(HEAP_DVD, size);
        }
        if (buf == NULL) {
            *grpInfo = mp7xGrpBak;
            OSReport("MP7 minigame %d sounds: no room for %d bytes, bank not loaded\n", no, size);
            return baseLoaded;
        }
        res = msmSysLoadGroup(MP7X_GRP, buf, FALSE);
        HuMemDirectFree(buf);
        if (res < 0) {
            *grpInfo = mp7xGrpBak;
            OSReport("MP7 minigame %d sounds: load error %d\n", no, res);
            return baseLoaded;
        }
        mp7xGrpSet = 1;
    }
    mp7xSeNum = n;
    sndGroupBak = MSM_GRPSET_NONE; /* the next overlay reloads its whole set */
#ifdef DEBUG_AUDIO_LOG
    OSReport("MP7 minigame %d sounds: %d%s\n", no, n, keep ? " (rules music kept)" : "");
#endif
    return baseLoaded;
}

/* MP7 orbs (Kyle 2026-12-11: orbs sound exactly like MP7): board/orbmp7.c plays MP7 sound ids through
   Mp7SndSeGet; the orb bank (mk_mp7snd.py 'orbs', entry 700) goes into the borrowed group slot next to
   the board's own groups. The board calls this after its sounds are set up; a minigame overlay's own
   sound setup replaces it, and the board calls it again when it comes back. */
static void Mp3BoardSndRoom(void);

void HuAudMp7OrbSndSet(void)
{
    if (mp7xGrpSet) {
        return;
    }
    Mp3BoardSndRoom();
    /* v17z297: on a Mario Party 6 board its own bank (entry 800 + board 1-6: the board's MP6 sounds, then
       the MP7 orb sounds that still fit), else the plain orb bank */
    if (GWBoardCustomIsMP6()) {
        Mp7SndBankLoad(800 + GWBoardCustomGet() - GW_BOARD_CUSTOM_MP6_FIRST + 1, TRUE);
        if (mp7xGrpSet) {
            return;
        }
        OSReport("MP6 board sounds: no bank %d in mpgcsnd.msm (build script: mk_mp7snd.py mp6=... mp6bN)\n",
            800 + GWBoardCustomGet() - GW_BOARD_CUSTOM_MP6_FIRST + 1);
    }
    if (GWBoardCustomIsMP5()) {
        /* MP5 boards thread 12-21: a Mario Party 5 board's own bank (entry 850 + board 1-7, mk_mp7snd.py mp5bK) */
        Mp7SndBankLoad(850 + GWBoardCustomGet() - GW_BOARD_CUSTOM_MP5_FIRST + 1, TRUE);
        if (mp7xGrpSet) {
            return;
        }
        OSReport("MP5 board sounds: no bank %d in mpgcsnd.msm (build script: mk_mp7snd.py mp5=... mp5bN)\n",
            850 + GWBoardCustomGet() - GW_BOARD_CUSTOM_MP5_FIRST + 1);
    }
    if (GWItemsGet() == GW_ITEMS_MP6) {
        /* v17z316: Items rule Mario Party 6 on any other board: the MP6 orb sounds (mk_mp7snd.py mp6b7) */
        Mp7SndBankLoad(807, TRUE);
        if (mp7xGrpSet) {
            return;
        }
        OSReport("MP6 orb sounds: no bank 807 in mpgcsnd.msm (build script: mk_mp7snd.py mp6=... mp6b7)\n");
    }
    Mp7SndBankLoad(700, TRUE);
}

/* MP3 items (Items rule 3, Kyle 2026-12-16: everything exactly like MP3): MP3's own board sounds (items, shop
   hosts, Boo, Skeleton Key gates) are MP7X entry 300 in mpgcsnd.msm (tools mk_mp3snd.py), rows keyed by the raw
   MP3 sound id; item3.c plays them through Mp7SndSeGet. Same borrowed slot as the MP7 orb bank (never both on). */
/* v17z385: on a Mario Party 3 board, Toad's Midway's own sound group (19, the last group of board set 9, which
   MP3 boards borrow) is never played: unload it so the MP3 banks fit in sound ARAM (Kyle's log 12-16: base
   groups 5.2 MB + characters 1.8 MB + set 9 = 7.84 of 8 MB, MP3 items need 1 MB) */
static void Mp3BoardSndRoom(void)
{
    /* v17z390: every ported board (MP3, MP6 ...) borrows set 9; Castaway Bay's MP6 bank (1022368) did not fit */
    if (!GWBoardCustomIsPort()) {
        return;
    }
    if (msmSysDelGroupLast(19) == 0) {
#ifdef DEBUG_AUDIO_LOG
        OSReport("ported board: Toad's Midway sound group 19 unloaded (room for the board's own sounds)\n");
#endif
    }
}

BOOL Item3On(void);
BOOL Item1On(void);
BOOL Item2On(void);
BOOL OrbItemsOn(void);
void HuAudMp1BoardSndSet(void);
void HuAudMp2BoardSndSet(void);

/* v17z412 (Kyle's v411 log, Creepy Cavern with MP6 orbs: "MP6 sound 0x410 not loaded" all game): every MP3 board
   asked for the MP3 items bank (300) whatever the Items rule, before its own board bank. That took the shared slot,
   so the orb bank never loaded. Now the slot gets the rule's bank; it must be in before the board bank (that one's
   rows follow it). Under other rules MP3 shop greetings use MP4's sounds. */
void HuAudMp3BoardSndSet(void)
{
    if (mp7xGrpSet) {
        return;
    }
    Mp3BoardSndRoom();
    if (Item3On()) {
        Mp7SndBankLoad(300, TRUE);
    } else if (OrbItemsOn()) {
        HuAudMp7OrbSndSet();
    } else if (Item1On()) {
        HuAudMp1BoardSndSet();
    } else if (Item2On()) {
        HuAudMp2BoardSndSet();
    }
}

/* MP2 items (Items rule 2): MP2's own item / shop / Boo / gate sounds, MP7X entry 301 (mk_mp2snd.py), rows keyed by
   the raw MP2 sound id; item2.c Item2SePlay. */
void HuAudMp1BoardSndSet(void)
{
    if (mp7xGrpSet) {
        return;
    }
    Mp7SndBankLoad(302, TRUE); /* MP1 items (mp1snd.bin): MP1's Mushroom Space block sounds, keyed by raw MP1 id */
}

void HuAudMp2BoardSndSet(void)
{
    if (mp7xGrpSet) {
        return;
    }
    Mp7SndBankLoad(301, TRUE);
}

/* MP3 port: a board's own MP3 bank (Chilly Waters = MP7X entry 372, group id in the entry's pad[0]) in a
   second borrowed slot (group 29, m404's only), on top of the items bank; its rows follow the first bank's
   in the MP7X sound slots, so Mp7SndSeGet finds both. Gone with the board's groups (Mp7SndRestore). */
void HuAudMp3BoardBankSet(s32 no)
{
    MP7XHEAD *head = (MP7XHEAD *)mp7xBuf;
    MP7XGAME *game;
    MSM_GRP_INFO *grpInfo;
    DVDFileInfo file;
    s32 ofs, len, n, i, base;
    u8 *row;

    if (mp7xGrp2Set) {
        return;
    }
    if (!mp7xGrpSet) {
        Mp3BoardSndRoom(); /* no MP3 items bank loaded first */
    }
    if (mp7xStat < 0) {
        Mp7SndInit();
    }
    if (!mp7xStat) {
        return;
    }
    for (i = 0; i < head->num; i++) {
        if (head->game[i].mgNo == no) {
            break;
        }
    }
    if (i >= head->num) {
        OSReport("MP3 board sounds: no entry %d in mpgcsnd.msm\n", no);
        return;
    }
    game = &head->game[i];
    base = mp7xGrpSet ? mp7xSeNum : 0;
    n = game->seNum;
    if (base + n > MP7X_SE_MAX) {
        n = MP7X_SE_MAX - base;
    }
    grpInfo = msmSysGetGrpInfoPtr(MP7X_GRP2);
    if (n <= 0 || grpInfo == NULL || msmSeGetIndexPtr(MP7X_SE + MP7X_SE_MAX - 1) == NULL || !Mp7xMsmOpen(&file)) {
        return;
    }
    ofs = game->rowOfs & ~31;
    len = (game->rowOfs + n * 20 - ofs + 31) & ~31;
    if (len > (s32)sizeof(mp7xRowBuf) || DVDRead(&file, mp7xRowBuf, len, ofs) != len) {
        DVDClose(&file);
        return;
    }
    DVDClose(&file);
    for (i = 0; i < n; i++) {
        row = &mp7xRowBuf[game->rowOfs - ofs + i * 20];
        mp7xSeId[base + i] = (row[0] << 8) | row[1];
        mp7xSeTag[base + i] = 0; /* merge 12-16: not a Mario Party 6 id */
        Mp7xCopyMsmSe(msmSeGetIndexPtr(MP7X_SE + base + i), row + 4);
    }
    {
        void *buf;
        s32 res;
        s32 size = game->sampSize;

        if (size <= 0) {
            return;
        }
        mp7xGrp2Bak = *grpInfo;
        mp7xGrp2Id = MP7X_GRP2;
        grpInfo->gid = game->pad[0] ? game->pad[0] : head->gid;
        grpInfo->stackNo = 1;
        grpInfo->subGrpId = 0;
        grpInfo->dataOfs = game->dataOfs;
        grpInfo->dataSize = game->dataSize;
        grpInfo->sampOfs = game->sampOfs;
        grpInfo->sampSize = game->sampSize;
        buf = HuMemDirectMalloc(HEAP_MODEL, size);
        if (buf == NULL) {
            buf = HuMemDirectMalloc(HEAP_DVD, size);
        }
        if (buf == NULL) {
            *grpInfo = mp7xGrp2Bak;
            OSReport("MP3 board %d sounds: no room for %d bytes, bank not loaded\n", no, size);
            return;
        }
        res = msmSysLoadGroup(MP7X_GRP2, buf, FALSE);
        HuMemDirectFree(buf);
        if (res < 0) {
            *grpInfo = mp7xGrp2Bak;
            OSReport("MP3 board %d sounds: load error %d\n", no, res);
            return;
        }
        mp7xGrp2Set = 1;
    }
    mp7xSeNum = base + n;
#ifdef DEBUG_AUDIO_LOG
    OSReport("MP3 board %d sounds: %d (after %d)\n", no, n, base);
#endif
}

/* v17z297: the MSM id of Mario Party 6 sound mp6Id in the loaded MP6 board bank, -1 if it is not there */
s32 Mp6SndSeGet(s32 mp6Id)
{
    s16 i;

    for (i = 0; i < mp7xSeNum; i++) {
        if (mp7xSeId[i] == mp6Id && mp7xSeTag[i] == 6) {
            return MP7X_SE + i;
        }
    }
    return -1;
}

/* v17z297: play Mario Party 6 sound mp6Id (MP6 board code), -1 (silent) when the bank lacks it */
s32 HuAudMp6FXPlay(s32 mp6Id)
{
    s32 se = Mp6SndSeGet(mp6Id);

    if (se < 0) {
#ifdef DEBUG_AUDIO_LOG
        static s32 lastMissMp6 = -1;
        if (mp6Id != lastMissMp6) {
            lastMissMp6 = mp6Id;
            OSReport("MP6 sound 0x%X not loaded\n", mp6Id);
        }
#endif
        return -1;
    }
    return HuAudFXPlay(se);
}

/* MP5 boards thread 12-21: Mario Party 5 board sounds (rows tag 5 of the MP5 board bank), as the MP6 ones */
s32 Mp5SndSeGet(s32 mp5Id)
{
    s16 i;

    for (i = 0; i < mp7xSeNum; i++) {
        if (mp7xSeId[i] == mp5Id && mp7xSeTag[i] == 5) {
            return MP7X_SE + i;
        }
    }
    return -1;
}

s32 HuAudMp5FXPlay(s32 mp5Id)
{
    s32 se = Mp5SndSeGet(mp5Id);

    if (se < 0) {
#ifdef DEBUG_AUDIO_LOG
        static s32 lastMissMp5 = -1;
        if (mp5Id != lastMissMp5) {
            lastMissMp5 = mp5Id;
            OSReport("MP5 sound %d not loaded\n", mp5Id);
        }
#endif
        return -1;
    }
    return HuAudFXPlay(se);
}

s32 HuAudMp5FXEmiterPlay(s32 mp5Id, Vec *pos)
{
    s32 se = Mp5SndSeGet(mp5Id);

    if (se < 0) {
#ifdef DEBUG_AUDIO_LOG
        static s32 lastMissMp5Emit = -1;
        if (mp5Id != lastMissMp5Emit) {
            lastMissMp5Emit = mp5Id;
            OSReport("MP5 sound %d not loaded\n", mp5Id);
        }
#endif
        return -1;
    }
    return HuAudFXEmiterPlay(se, pos);
}

/* v17z226 (Kyle): the rules screen tune was cut off when an MP7 game loaded. instDll loaded set 18
 * (m401's), and the MP7 game's sound setup above then stopped all music and rebuilt the groups to
 * make room for the MP7 bank. Now instDll loads only what an MP7 game keeps (shared minigame groups
 * 113 = rules music and 25), and reports set 18 as loaded so the overlay change leaves them alone. */
void HuAudMp7InstGrpSet(void)
{
    OSTick tickStart;

    if (mp7xInstBase && sndGroupBak == MSM_GRPSET_MG401) {
        return;
    }
    msmMusStopAll(1, 0);
    msmSeStopAll(1, 0);
    msmStreamStopAll(0);
    tickStart = OSGetTick();
    SndGrpWait(tickStart);
    msmSysDelGroupAll();
    Mp7SndRestore();
    HuAudSndGrpSet(MP7X_GRP_MG0);
    HuAudSndGrpSet(MP7X_GRP_MG1);
    sndGroupBak = MSM_GRPSET_MG401;
    mp7xInstBase = 1;
#ifdef DEBUG_AUDIO_LOG
    OSReport("MP7 rules screen sounds: 113 + 25\n");
#endif
}

void HuAudDllSndGrpSet(u16 ovl) {
    SNDGRPTBL *sndGrpP;
    s16 grpSet;
    s32 portMgNo;
    BOOL skipSet18;
    BOOL ovlHandled;

    sndGrpP = sndGrpTable;
    while (1) {
        if (sndGrpP->ovl == ovl) {
            grpSet = sndGrpP->grpSet;
            break;
        }
        if (sndGrpP->ovl == DLL_NONE) {
            grpSet = 0x12;
            break;
        }
        sndGrpP++;
    }
    portMgNo = Mp7xPortMgNoGet(ovl);
    if (mp7xInstBase && portMgNo < 0) {
        mp7xInstBase = 0; /* v17z226: the lean MP7 set is not set 18: anything else reloads */
        sndGroupBak = MSM_GRPSET_NONE;
    }
    skipSet18 = (portMgNo >= 0 && grpSet == MSM_GRPSET_MG401
        && !(mp7xInstBase && sndGroupBak == MSM_GRPSET_MG401));
    if (grpSet != MSM_GRPSET_NONE) {
#ifdef DEBUG_AUDIO_LOG
        OSReport("SOUND ##########################\n");
#endif
        if (ovl == DLL_w01dll && GWBoardCustomIsPort()) {
            /* Ported boards borrow DLL_w01dll (set 9 = groups 96 + 19), but never use Toad's
             * Midway Madness group 19 (502 KB) which Mp3BoardSndRoom immediately pops. Load
             * only group 96 directly to avoid the wasted 502 KB DVD + ARAM transfer. */
            OSTick tickStart;

            msmMusStopAll(1, 0);
            msmSeStopAll(1, 0);
            msmStreamStopAll(0);
            tickStart = OSGetTick();
            SndGrpWait(tickStart);
            msmSysDelGroupAll();
            Mp7SndRestore();
            HuAudSndGrpSet(96);
            sndGroupBak = MSM_GRPSET_NONE;
        } else if (!skipSet18) {
            HuAudSndGrpSetSet(grpSet);
        }
        if (sndGrpP->auxANo != auxANoBak || sndGrpP->auxBNo != auxBNoBak) {
            msmSysSetAux(sndGrpP->auxANo, sndGrpP->auxBNo);
#ifdef DEBUG_AUDIO_LOG
            OSReport("Change AUX %d,%d\n", sndGrpP->auxANo, sndGrpP->auxBNo);
#endif
            auxANoBak = sndGrpP->auxANo;
            auxBNoBak = sndGrpP->auxBNo;
            HuPrcVSleep();
        }
        HuAudAUXVolSet(sndGrpP->auxAVol, sndGrpP->auxBVol);
#ifdef DEBUG_AUDIO_LOG
        OSReport("##########################\n");
#endif
    }
    ovlHandled = Mp7SndOvlSet(ovl); /* MP7 port */
    if (skipSet18 && !ovlHandled) {
        HuAudSndGrpSetSet(grpSet);
    }
    {
        /* Load selected minigame announcer voice bank (MP7X entries 911-918) into MP7X_GRP2 */
        s32 era = 0;
        s32 ann;
        if (Mp1MgOvlNo(ovl) >= 0) {
            era = 1;
        } else if (Mp2MgOvlNo(ovl) >= 0) {
            era = 2;
        } else if (Mp3MgOvlNo(ovl) >= 0) {
            era = 3;
        } else if (Mp5MgOvlNo(ovl) >= 0) {
            era = 5;
        } else if (Mp6MgOvlNo(ovl) >= 0) {
            era = 6;
        } else if (Mp7MgOvlNo(ovl) >= 0 || Mp7DeluxeOvlNo(ovl) >= 0) {
            era = 7;
        } else if (omMgIndexGet(ovl) >= 0) {
            era = 4;
        }
        if (era != 0 && !mp7xGrp2Set) {
            ann = GWAnnouncerGet();
            if (ann == GW_ANNOUNCER_DEFAULT) {
                if (era == 1 || era == 2 || era == 3 || era == 7) {
                    ann = era;
                } else {
                    ann = 0; /* MP4/MP5/MP6 use native announcer at 0 extra ARAM */
                }
            } else if ((ann == GW_ANNOUNCER_MP4 && era == 4) || (ann == GW_ANNOUNCER_MP5 && era == 5)
                || (ann == GW_ANNOUNCER_MP6 && era == 6)) {
                ann = 0;
            }
            if (ann >= GW_ANNOUNCER_MP1 && ann <= GW_ANNOUNCER_ULTIMATE) {
                MP7XHEAD *head = (MP7XHEAD *)mp7xBuf;
                MP7XGAME *game;
                MSM_GRP_INFO *grpInfo;
                DVDFileInfo file;
                s32 ofs, len, n, i;
                u8 *row;
                if (mp7xStat < 0) {
                    Mp7SndInit();
                }
                if (mp7xStat) {
                    for (i = 0; i < head->num; i++) {
                        if (head->game[i].mgNo == 910 + ann) {
                            break;
                        }
                    }
                    if (i < head->num) {
                        game = &head->game[i];
                        n = game->seNum;
                        if (n > ANN_SE_MAX) {
                            n = ANN_SE_MAX;
                        }
                        {
                            /* Avoid colliding with m404's own group 29 (MP7X_GRP2); group 27 (MP7X_GRP) is free for MP4 games */
                            s16 annGrp = (ovl == DLL_m404dll && !mp7xGrpSet) ? MP7X_GRP : MP7X_GRP2;
                            grpInfo = msmSysGetGrpInfoPtr(annGrp);
                            if (n > 0 && game->sampSize > 0 && grpInfo != NULL && msmSeGetIndexPtr(ANN_SE_BASE + ANN_SE_MAX - 1) != NULL
                                && Mp7xMsmOpen(&file)) {
                                ofs = game->rowOfs & ~31;
                                len = (game->rowOfs + n * 20 - ofs + 31) & ~31;
                                if (len <= (s32)sizeof(mp7xRowBuf) && DVDRead(&file, mp7xRowBuf, len, ofs) == len) {
                                    void *buf;
                                    s32 res;

                                    DVDClose(&file);
                                    for (i = 0; i < n; i++) {
                                        row = &mp7xRowBuf[game->rowOfs - ofs + i * 20];
                                        annSeClip[i] = (row[0] << 8) | row[1];
                                        Mp7xCopyMsmSe(msmSeGetIndexPtr(ANN_SE_BASE + i), row + 4);
                                    }
                                    mp7xGrp2Bak = *grpInfo;
                                    mp7xGrp2Id = annGrp;
                                    grpInfo->gid = game->pad[0] ? game->pad[0] : 303;
                                    grpInfo->stackNo = 1;
                                    grpInfo->subGrpId = 0;
                                    grpInfo->dataOfs = game->dataOfs;
                                    grpInfo->dataSize = game->dataSize;
                                    grpInfo->sampOfs = game->sampOfs;
                                    grpInfo->sampSize = game->sampSize;
                                    buf = HuMemDirectMalloc(HEAP_MODEL, game->sampSize);
                                    if (buf == NULL) {
                                        buf = HuMemDirectMalloc(HEAP_DVD, game->sampSize);
                                    }
                                    if (buf != NULL) {
                                        res = msmSysLoadGroupFree(annGrp, buf);
                                        HuMemDirectFree(buf);
                                    } else {
                                        res = MSM_ERR_OUTOFMEM;
                                    }
                                    if (res >= 0) {
                                        mp7xGrp2Set = 1;
                                        annSeNum = (s16)n;
                                        annLoadedId = (s8)ann;
                                        sndGroupBak = MSM_GRPSET_NONE;
#ifdef DEBUG_AUDIO_LOG
                                        OSReport("announcer %d loaded (%d clips)\n", ann, n);
#endif
                                    } else {
                                        *grpInfo = mp7xGrp2Bak;
                                        mp7xGrp2Id = MP7X_GRP2;
                                        OSReport("announcer %d load error %d (using native fallback)\n", ann, res);
                                    }
                                } else {
                                    DVDClose(&file);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

s32 HuAudAnnouncerSeGet(s32 clipId)
{
    s32 i;

    for (i = 0; i < annSeNum; i++) {
        if (annSeClip[i] == (u16)clipId) {
            return ANN_SE_BASE + i;
        }
    }
    if (clipId == ANN_SE_TIME_UP) {
        for (i = 0; i < annSeNum; i++) {
            if (annSeClip[i] == ANN_SE_FINISH) {
                return ANN_SE_BASE + i;
            }
        }
    }
    return -1;
}

s32 HuAudAnnouncerPlay(s32 clipId, s32 fallbackSe)
{
    s32 se = HuAudAnnouncerSeGet(clipId);

    if (se >= 0) {
        s32 handle = HuAudFXPlay(se);
        if (handle >= 0) {
            return handle;
        }
    }
    if (fallbackSe >= 0) {
        return HuAudFXPlay(fallbackSe);
    }
    return -1;
}

void HuAudAnnouncerPreviewStop(void)
{
    MSM_GRP_INFO *grpInfo;

    if (annPreviewHandle >= 0) {
        HuAudFXStop(annPreviewHandle);
        annPreviewHandle = -1;
    }
    if (annLoadedId > 0 && mp7xGrp2Set) {
        grpInfo = msmSysGetGrpInfoPtr(mp7xGrp2Id);
        if (grpInfo != NULL && msmSysDelGroupLast(mp7xGrp2Id) == 0) {
            *grpInfo = mp7xGrp2Bak;
            mp7xGrp2Set = 0;
            mp7xGrp2Id = MP7X_GRP2;
        }
        annLoadedId = 0;
        annSeNum = 0;
    }
}

s32 HuAudAnnouncerPreview(s32 announcer)
{
    MP7XHEAD *head = (MP7XHEAD *)mp7xBuf;
    MP7XGAME *game;
    MSM_GRP_INFO *grpInfo;
    DVDFileInfo file;
    void *buf;
    s32 ofs, len, n, i, res;
    u8 *row;

    if (annPreviewHandle >= 0) {
        HuAudFXStop(annPreviewHandle);
        annPreviewHandle = -1;
    }
    if (announcer <= GW_ANNOUNCER_DEFAULT || announcer >= GW_ANNOUNCER_MAX) {
        HuAudAnnouncerPreviewStop();
        annPreviewHandle = HuAudFXPlay(36);
        return annPreviewHandle;
    }
    if (annLoadedId != (s8)announcer) {
        HuAudAnnouncerPreviewStop();
        if (mp7xGrp2Set) {
            annPreviewHandle = HuAudFXPlay(36);
            return annPreviewHandle;
        }
        if (mp7xStat < 0) {
            Mp7SndInit();
        }
        if (!mp7xStat) {
            annPreviewHandle = HuAudFXPlay(36);
            return annPreviewHandle;
        }
        for (i = 0; i < head->num; i++) {
            if (head->game[i].mgNo == 910 + announcer) {
                break;
            }
        }
        if (i >= head->num) {
            annPreviewHandle = HuAudFXPlay(36);
            return annPreviewHandle;
        }
        game = &head->game[i];
        n = game->seNum;
        if (n > ANN_SE_MAX) {
            n = ANN_SE_MAX;
        }
        grpInfo = msmSysGetGrpInfoPtr(MP7X_GRP2);
        if (n <= 0 || game->sampSize <= 0 || grpInfo == NULL || msmSeGetIndexPtr(ANN_SE_BASE + ANN_SE_MAX - 1) == NULL || !Mp7xMsmOpen(&file)) {
            annPreviewHandle = HuAudFXPlay(36);
            return annPreviewHandle;
        }
        ofs = game->rowOfs & ~31;
        len = (game->rowOfs + n * 20 - ofs + 31) & ~31;
        if (len > (s32)sizeof(mp7xRowBuf) || DVDRead(&file, mp7xRowBuf, len, ofs) != len) {
            DVDClose(&file);
            annPreviewHandle = HuAudFXPlay(36);
            return annPreviewHandle;
        }
        DVDClose(&file);
        for (i = 0; i < n; i++) {
            row = &mp7xRowBuf[game->rowOfs - ofs + i * 20];
            annSeClip[i] = (row[0] << 8) | row[1];
            Mp7xCopyMsmSe(msmSeGetIndexPtr(ANN_SE_BASE + i), row + 4);
        }
        mp7xGrp2Bak = *grpInfo;
        mp7xGrp2Id = MP7X_GRP2;
        grpInfo->gid = game->pad[0] ? game->pad[0] : 303;
        grpInfo->stackNo = 1;
        grpInfo->subGrpId = 0;
        grpInfo->dataOfs = game->dataOfs;
        grpInfo->dataSize = game->dataSize;
        grpInfo->sampOfs = game->sampOfs;
        grpInfo->sampSize = game->sampSize;
        buf = HuMemDirectMalloc(HEAP_MODEL, game->sampSize);
        if (buf == NULL) {
            buf = HuMemDirectMalloc(HEAP_DVD, game->sampSize);
        }
        if (buf == NULL) {
            *grpInfo = mp7xGrp2Bak;
            annPreviewHandle = HuAudFXPlay(36);
            return annPreviewHandle;
        }
        res = msmSysLoadGroupFree(MP7X_GRP2, buf);
        HuMemDirectFree(buf);
        if (res < 0) {
            *grpInfo = mp7xGrp2Bak;
            OSReport("announcer preview %d load error %d\n", announcer, res);
            annPreviewHandle = HuAudFXPlay(36);
            return annPreviewHandle;
        }
        mp7xGrp2Set = 1;
        annSeNum = (s16)n;
        annLoadedId = (s8)announcer;
    }
    annPreviewHandle = HuAudAnnouncerPlay(ANN_SE_START, 36);
    return annPreviewHandle;
}

/* Player 3 character-select joke announcer line (MP7X bank 919, 1 clip in MP7X_GRP2).
 * Preloaded before guest voices when 3+ humans enter character select so MP7X_GRP2 sits
 * below MP7X_GRP on MusyX's LIFO stack and never blocks guest select voice reloads. */
#define P3_JOKE_MGNO 919
#define ANN_LOADED_P3_JOKE 99

extern BOOL msmSysCheckLoadGroupID(s32 grpId);

s32 HuAudP3JokePreload(void)
{
    MP7XHEAD *head = (MP7XHEAD *)mp7xBuf;
    MP7XGAME *game;
    MSM_GRP_INFO *grpInfo;
    DVDFileInfo file;
    void *buf;
    s32 ofs, len, i, res;
    u8 *row;

    if (annLoadedId == ANN_LOADED_P3_JOKE && mp7xGrp2Set) {
        grpInfo = msmSysGetGrpInfoPtr(mp7xGrp2Id);
        if (grpInfo != NULL && msmSysCheckLoadGroupID(grpInfo->gid)) {
            return 0;
        }
        if (grpInfo != NULL) {
            *grpInfo = mp7xGrp2Bak;
        }
        mp7xGrp2Set = 0;
        mp7xGrp2Id = MP7X_GRP2;
        annLoadedId = 0;
        annSeNum = 0;
    }
    if (annLoadedId > 0) {
        HuAudAnnouncerPreviewStop();
    }
    if (mp7xGrp2Set) {
        return -1;
    }
    if (selVoxGuest) {
        MSM_GRP_INFO *svInfo = msmSysGetGrpInfoPtr(MP7X_GRP);
        if (selVoxHandle >= 0) {
            HuAudFXStop(selVoxHandle);
            selVoxHandle = -1;
        }
        if (svInfo != NULL && msmSysDelGroupLast(MP7X_GRP) == 0) {
            *svInfo = selVoxGrpBak;
            selVoxGuest = 0;
        }
    }
    if (mp7xStat < 0) {
        Mp7SndInit();
    }
    if (!mp7xStat) {
        return -1;
    }
    for (i = 0; i < head->num; i++) {
        if (head->game[i].mgNo == P3_JOKE_MGNO) {
            break;
        }
    }
    if (i >= head->num) {
        return -1;
    }
    game = &head->game[i];
    grpInfo = msmSysGetGrpInfoPtr(MP7X_GRP2);
    if (game->seNum <= 0 || game->sampSize <= 0 || grpInfo == NULL || msmSeGetIndexPtr(ANN_SE_BASE) == NULL
        || !Mp7xMsmOpen(&file)) {
        return -1;
    }
    ofs = game->rowOfs & ~31;
    len = (game->rowOfs + 20 - ofs + 31) & ~31;
    if (len > (s32)sizeof(mp7xRowBuf) || DVDRead(&file, mp7xRowBuf, len, ofs) != len) {
        DVDClose(&file);
        return -1;
    }
    DVDClose(&file);
    row = &mp7xRowBuf[game->rowOfs - ofs];
    annSeClip[0] = (row[0] << 8) | row[1];
    Mp7xCopyMsmSe(msmSeGetIndexPtr(ANN_SE_BASE), row + 4);

    mp7xGrp2Bak = *grpInfo;
    mp7xGrp2Id = MP7X_GRP2;
    grpInfo->gid = game->pad[0] ? game->pad[0] : 303;
    grpInfo->stackNo = 1;
    grpInfo->subGrpId = 0;
    grpInfo->dataOfs = game->dataOfs;
    grpInfo->dataSize = game->dataSize;
    grpInfo->sampOfs = game->sampOfs;
    grpInfo->sampSize = game->sampSize;
    buf = HuMemDirectMalloc(HEAP_MODEL, game->sampSize);
    if (buf == NULL) {
        buf = HuMemDirectMalloc(HEAP_DVD, game->sampSize);
    }
    if (buf == NULL) {
        *grpInfo = mp7xGrp2Bak;
        return -1;
    }
    res = msmSysLoadGroupFree(MP7X_GRP2, buf);
    HuMemDirectFree(buf);
    if (res < 0) {
        *grpInfo = mp7xGrp2Bak;
        OSReport("p3 joke voice load error %d\n", res);
        return -1;
    }
    mp7xGrp2Set = 1;
    annSeNum = 1;
    annLoadedId = ANN_LOADED_P3_JOKE;
    return 0;
}

s32 HuAudP3JokePlay(void)
{
    if (annPreviewHandle >= 0) {
        HuAudFXStop(annPreviewHandle);
        annPreviewHandle = -1;
    }
    if (HuAudP3JokePreload() < 0) {
        return -1;
    }
    annPreviewHandle = HuAudFXPlay(ANN_SE_BASE);
    return annPreviewHandle;
}

void HuAudSndGrpSetSet(s16 grpSet) {
    void *buf;
    OSTick tickStart;
#ifdef DEBUG_AUDIO_LOG
    s32 numPlay;
#endif
    s32 result;

    if (sndGroupBak != grpSet) {
        msmMusStopAll(1, 0);
        msmSeStopAll(1, 0);
        msmStreamStopAll(0);
        tickStart = OSGetTick();
        SndGrpWait(tickStart);
#ifdef DEBUG_AUDIO_LOG
        OSReport("%d\n", OSTicksToMilliseconds(OSGetTick() - tickStart));
        if (OSTicksToMilliseconds(OSGetTick() - tickStart) >= SNDGRP_TIMEOUT) {
            numPlay = msmSeGetNumPlay(1);
            OSReport("Timed Out! Mus %d:SE %d\n", msmMusGetNumPlay(TRUE), numPlay);
        }
        OSReport("GroupSet %d\n", grpSet);
#endif
        sndGroupBak = grpSet;
        result = msmSysDelGroupAll();
        Mp7SndRestore(); /* MP7 port: the borrowed group slot is free now */
        buf = HuMemDirectMalloc(HEAP_MODEL, msmSysGetSampSize(1));
        result = msmSysLoadGroupSet(grpSet, buf);
        if (result < 0) {
            OSReport("***********GroupSet Error %d\n", result);
        }
#ifdef DEBUG_AUDIO_LOG
        else {
            OSReport("***********GroupSet Error %d\n", result);
        }
#endif
        HuMemDirectFree(buf);
    }
}

void HuAudSndGrpSet(s16 grpId) {
    void *buf;

    buf = HuMemDirectMalloc(HEAP_MODEL, msmSysGetSampSize(grpId));
    if (buf == NULL) { /* v17z243: the MP7 orb bank loads on a board, with the board's models in the heap */
        buf = HuMemDirectMalloc(HEAP_DVD, msmSysGetSampSize(grpId));
        if (buf == NULL) {
            OSReport("HuAudSndGrpSet %d: no room for %d bytes, group not loaded\n", grpId, msmSysGetSampSize(grpId));
            return;
        }
    }
    msmSysLoadGroup(grpId, buf, FALSE);
    HuMemDirectFree(buf);
}

void HuAudSndCommonGrpSet(s16 grp, BOOL delGrpF) {
    OSTick tickStart;
    s16 result;
    void *buf;
    s16 i;

    for (i = 0; i < CHARNO_MAX; i++) {
        charVoiceGroupStat[i] = 0;
    }
    msmMusStopAll(TRUE, 0);
    msmSeStopAll(TRUE, 0);
    msmStreamStopAll(0);
    tickStart = OSGetTick();
    SndGrpWait(tickStart);
#ifdef DEBUG_AUDIO_LOG
    OSReport("CommonGrpSet %d\n", grp);
#endif
    if (delGrpF != 0) {
        result = msmSysDelGroupBase(0);
        Mp7SndRestore();
        if (result < 0) {
            OSReport("Del Group Error %d\n", result);
        }
    }
    buf = HuMemDirectMalloc(HEAP_MODEL, msmSysGetSampSize(grp));
    msmSysLoadGroupBase(grp, buf);
    HuMemDirectFree(buf);
    sndGroupBak = MSM_GRPSET_NONE;
}

void HuAudAUXSet(s32 auxA, s32 auxB) {
    if (auxA == MSM_AUX_NONE) {
        auxA = MSM_AUXA_DEFAULT;
    }
    if (auxB == MSM_AUX_NONE) {
        auxB = MSM_AUXB_DEFAULT;
    }
    msmSysSetAux(auxA, auxB);
}

void HuAudAUXVolSet(s8 volA, s8 volB) {
    HuAuxAVol = volA;
    HuAuxBVol = volB;
}

/* Guests' own voices.
   The six new characters borrow an original character's number, so they would speak with that character's voice.
   Their own voice groups are appended to mpgcsnd.msm after its original end (GVOX_OFS), behind a small table.
   Before the character voice groups are loaded, the lender's group entry and its 64 sound entries are pointed
   at the guest's group; they are put back when the lender is itself again. Without the appended data nothing changes. */
#define GVOX_OFS 36823392
#define GVOX_MAGIC 0x47564F58
#define GVOX_MAX 10 /* 8 guests + Lancelot + Pangoro; 8 + 24 * 10 bytes still fit gvoxBuf */
typedef struct {
    s32 gid;
    s32 dataOfs;
    s32 dataSize;
    s32 sampOfs;
    s32 sampSize;
    s32 fxBase;
} GVOXGRP;
typedef struct {
    u32 magic;
    s32 num;
    GVOXGRP grp[GVOX_MAX];
} GVOX;
extern MSM_GRP_INFO *msmSysGetGrpInfoPtr(s32 grpId);
extern MSM_SE *msmSeGetIndexPtr(s32 seId);
static u8 ATTRIBUTE_ALIGN(32) gvoxBuf[0x100];
static s8 gvoxStat = -1;
static s8 charVoiceGuest[CHARNO_MAX];
static MSM_GRP_INFO charVoiceGrpBak[CHARNO_MAX];
static MSM_SE charVoiceSeBak[CHARNO_MAX][64];

static void GuestVoiceInit(void)
{
    DVDFileInfo file;
    GVOX *gvox = (GVOX *)gvoxBuf;
    MSM_GRP_INFO *grpInfo;
    MSM_SE *se;
    s16 i;

    gvoxStat = 0;
    if (!Mp7xMsmOpen(&file)) {
        return;
    }
    if (file.length >= GVOX_OFS + sizeof(gvoxBuf) && DVDRead(&file, gvoxBuf, sizeof(gvoxBuf), GVOX_OFS) == sizeof(gvoxBuf)) {
#ifdef BYTESWAPPING
        byteswap_u32(&gvox->magic);
        byteswap_s32(&gvox->num);
#endif
        if (gvox->magic == GVOX_MAGIC && gvox->num > 0 && gvox->num <= GVOX_MAX) {
#ifdef BYTESWAPPING
            for (i = 0; i < gvox->num; i++) {
                byteswap_s32(&gvox->grp[i].gid);
                byteswap_s32(&gvox->grp[i].dataOfs);
                byteswap_s32(&gvox->grp[i].dataSize);
                byteswap_s32(&gvox->grp[i].sampOfs);
                byteswap_s32(&gvox->grp[i].sampSize);
                byteswap_s32(&gvox->grp[i].fxBase);
            }
#endif
            gvoxStat = 1;
        }
    }
    DVDClose(&file);
    if (gvoxStat) {
        for (i = 0; i < CHARNO_MAX; i++) {
            grpInfo = msmSysGetGrpInfoPtr(i + 10);
            se = msmSeGetIndexPtr(0x100 + (i << 6));
            if (grpInfo == NULL || se == NULL || msmSeGetIndexPtr(0x13F + (i << 6)) == NULL) {
                gvoxStat = 0;
                break;
            }
            charVoiceGrpBak[i] = *grpInfo;
            memcpy(charVoiceSeBak[i], se, sizeof(charVoiceSeBak[i]));
            charVoiceGuest[i] = 0;
        }
    }
#ifdef DEBUG_AUDIO_LOG
    OSReport("Guest voices %d\n", gvoxStat);
#endif
}

/* Pangoro (Kyle 2026-12-13): his own voice group is GVOX entry 8, the one after Lancelot's (CHAR_GUEST_PANGORO is 9
 * because 8 is Shadow's pick, who has no group of his own). Without it he keeps Dry Bones's voice. */
#define GVOX_PANGORO 8
/* v17z421 (Kyle 2026-12-20): Koopa Troopa (Dry Bones in a Koopa Troopa body) has his own voice group, GVOX entry 9
 * (voices-koopa1.bin: Mario Party 4's Koopa Troopa host clips). Without it he keeps Dry Bones's voice. */
#define GVOX_KOOPA 9

static s16 GuestVoiceWant(s16 charNo)
{
    s16 guest;

    if (gvoxStat < 0) {
        GuestVoiceInit();
    }
    if (!gvoxStat) {
        return 0;
    }
    guest = CharGuestGet(charNo);
    /* Lancelot build: Lancelot wears Bowser's guest place but has his own voice group, GVOX entry 7 */
    if (guest == CHAR_GUEST_BOWSER && CharGuestIsLancelot(charNo) && CHAR_GUEST_LANCELOT < ((GVOX *)gvoxBuf)->num
        && ((GVOX *)gvoxBuf)->grp[CHAR_GUEST_LANCELOT].dataSize > 0) {
        guest = CHAR_GUEST_LANCELOT;
    }
    if (guest == CHAR_GUEST_DRYBONES && CharGuestIsPangoro(charNo) && GVOX_PANGORO < ((GVOX *)gvoxBuf)->num
        && ((GVOX *)gvoxBuf)->grp[GVOX_PANGORO].dataSize > 0) {
        guest = GVOX_PANGORO;
    }
    if (guest == CHAR_GUEST_DRYBONES && CharSkinGet(charNo) != 0 && GVOX_KOOPA < ((GVOX *)gvoxBuf)->num
        && ((GVOX *)gvoxBuf)->grp[GVOX_KOOPA].dataSize > 0) {
        guest = GVOX_KOOPA;
    }
    if (guest < 0 || guest >= ((GVOX *)gvoxBuf)->num || ((GVOX *)gvoxBuf)->grp[guest].dataSize <= 0) {
        return 0;
    }
    return guest + 1;
}

/* only while no character voice group is loaded */
static void GuestVoiceApply(s16 charNo)
{
    s16 want = GuestVoiceWant(charNo);
    MSM_GRP_INFO *grpInfo;
    MSM_SE *se;
    GVOXGRP *grp;
    s16 i;

    if (!gvoxStat || want == charVoiceGuest[charNo]) {
        return;
    }
    grpInfo = msmSysGetGrpInfoPtr(charNo + 10);
    se = msmSeGetIndexPtr(0x100 + (charNo << 6));
    *grpInfo = charVoiceGrpBak[charNo];
    memcpy(se, charVoiceSeBak[charNo], sizeof(charVoiceSeBak[charNo]));
    if (want) {
        grp = &((GVOX *)gvoxBuf)->grp[want - 1];
        grpInfo->gid = grp->gid;
        grpInfo->dataOfs = grp->dataOfs;
        grpInfo->dataSize = grp->dataSize;
        grpInfo->sampOfs = grp->sampOfs;
        grpInfo->sampSize = grp->sampSize;
        for (i = 0; i < 64; i++) {
            if (se[i].gid != 0xFFFF && se[i].fxId != 0xFFFF) {
                se[i].gid = grp->gid;
                se[i].fxId = grp->fxBase + i;
            }
        }
    }
    charVoiceGuest[charNo] = want;
}

/* Lancelot's orb lines (Kyle 12-11): slots past MP4's 50 (voices-lancelot3.bin: 0x34 orb used, 0x35 attack,
   0x36 orb ends). MP4's own rows for those slots are empty (gid 0xFFFF), so the row is filled from a voice
   row (0x20) each time, pointing at the guest's group, before it plays. -1 when the guest voice is not on. */
s32 HuAudGuestLinePlay(s16 charNo, s16 slot)
{
    MSM_SE *se;
    GVOXGRP *grp;
    s16 want;

    if (charNo < 0 || charNo >= CHARNO_MAX || slot < 0 || slot >= 64) {
        return -1;
    }
    want = GuestVoiceWant(charNo);
    if (!want || charVoiceGuest[charNo] != want) {
        return -1;
    }
    grp = &((GVOX *)gvoxBuf)->grp[want - 1];
    se = msmSeGetIndexPtr(0x100 + (charNo << 6));
    se[slot] = charVoiceSeBak[charNo][0x20];
    se[slot].gid = grp->gid;
    se[slot].fxId = grp->fxBase + slot;
    return CharFXPlay(charNo, 0x100 + slot);
}

/* v17z222 (Kyle): a guest says something when picked on the character select, like the MP4 cast's
   name calls (SE 0x6D + character, which guests do not have). Their voice group (appended GVOX data)
   is loaded into the MP7X group slot on top of the menu's set, only into a free stack slot, and sound
   slot 0x3FF plays the guest's MP4 slot 0x28 line (the story mode "cleared" cheer). Picking another
   guest takes the previous group off when it is still the last one loaded; any group set change
   drops it with the others (Mp7SndRestore). Returns -1 when it could not play: the caller falls back. */
#define SELVOX_SE (MP7X_SE + MP7X_SE_MAX - 1)
#define SELVOX_LINE 0x28
/* v17z233 (Kyle 12-09): slot 0x28 (MP7 clip 8) sounds hurt for Toad and Toadette and flat for
   Birdo on the select screen. Each guest now has its own line: Toad and Toadette slot 0x22 (MP7
   clip 2, the short rising "let's go" call, Mario's own clip 2 is the same kind), Birdo slot 0x21
   (MP7 clip 1, her rising excited call). Boo, Dry Bones, Koopa Kid and Bowser keep 0x28.
   Order: Toad, Toadette, Boo, Birdo, Dry Bones, Koopa Kid, Bowser. */
static const u8 selVoxLine[] = { 0x22, 0x22, 0x28, 0x21, 0x28, 0x28, 0x28, 0x32, 0x32, 0x32 }; /* Koopa Troopa (entry 9) too. Lancelot build: his select line is in slot 0x32; Pangoro (entry 8) too */
extern BOOL msmSysCheckLoadGroupID(s32 grpId);
s32 HuAudGuestSelVoicePlay(s16 guest)
{
    MSM_GRP_INFO *grpInfo;
    MSM_SE *se;
    GVOXGRP *grp;
    void *buf;
    s32 result;
    s32 line;
    s32 noRare = FALSE;

    if (guest == CHAR_GUEST_SHADOW) {
        guest = CHAR_GUEST_LANCELOT; /* Shadow (Kyle 2026-12-13): Lancelot's voice, only his usual select line */
        noRare = TRUE;
    }
    if (guest == CHAR_GUEST_PANGORO) {
        guest = GVOX_PANGORO; /* Pangoro: his own group, entry 8 */
    }
    if (gvoxStat < 0) {
        GuestVoiceInit();
    }
    if (guest == CHAR_GUEST_KOOPA) {
        /* v17z421: Koopa Troopa's own group, entry 9; older voice data: Dry Bones's line */
        guest = (gvoxStat && GVOX_KOOPA < ((GVOX *)gvoxBuf)->num && ((GVOX *)gvoxBuf)->grp[GVOX_KOOPA].dataSize > 0) ? GVOX_KOOPA : CHAR_GUEST_DRYBONES;
    }
    if (!gvoxStat || guest < 0 || guest >= ((GVOX *)gvoxBuf)->num || mp7xGrpSet) {
        OSReport("guest select voice %d: no voice data (%d) or MP7 bank loaded (%d)\n", guest, gvoxStat, mp7xGrpSet); /* v17z226 */
        return -1;
    }
    grp = &((GVOX *)gvoxBuf)->grp[guest];
    grpInfo = msmSysGetGrpInfoPtr(MP7X_GRP);
    se = msmSeGetIndexPtr(SELVOX_SE);
    if (grp->dataSize <= 0 || grpInfo == NULL || se == NULL) {
        return -1;
    }
    if (selVoxGuest && !msmSysCheckLoadGroupID(grpInfo->gid)) {
        *grpInfo = selVoxGrpBak; /* a base group load (msmSysLoadGroupBase) dropped it */
        selVoxGuest = 0;
    }
    /* v17z226: after a party with this guest its voice group is still loaded as the lender's voice
     * (GuestVoiceApply). msmSysLoadGroup then loaded nothing but returned OK, selVoxGuest said the
     * MP7X slot held it, and the next guest's msmSysDelGroupLast failed: every later pick fell back
     * to the old sounds. Play from the group that is there and leave the MP7X slot alone. */
    if (selVoxGuest != guest + 1 && msmSysCheckLoadGroupID(grp->gid)) {
        goto play;
    }
    if (selVoxGuest != guest + 1) {
        if (selVoxGuest) {
            if (selVoxHandle >= 0) {
                HuAudFXStop(selVoxHandle);
                selVoxHandle = -1;
            }
            if (msmSysDelGroupLast(MP7X_GRP) < 0) {
                OSReport("guest select voice %d: previous voice is not the last group\n", guest); /* v17z226 */
                return -1; /* something else was loaded after it: leave the stacks alone */
            }
            *grpInfo = selVoxGrpBak;
            selVoxGuest = 0;
        }
        selVoxGrpBak = *grpInfo;
        grpInfo->gid = grp->gid;
        grpInfo->stackNo = 1;
        grpInfo->subGrpId = 0;
        grpInfo->dataOfs = grp->dataOfs;
        grpInfo->dataSize = grp->dataSize;
        grpInfo->sampOfs = grp->sampOfs;
        grpInfo->sampSize = grp->sampSize;
        buf = HuMemDirectMalloc(HEAP_MODEL, grp->sampSize);
        if (buf == NULL) {
            *grpInfo = selVoxGrpBak;
            return -1;
        }
        result = msmSysLoadGroupFree(MP7X_GRP, buf);
        HuMemDirectFree(buf);
        if (result < 0) {
            *grpInfo = selVoxGrpBak;
            OSReport("guest select voice %d: load error %d\n", guest, result);
            return -1;
        }
        selVoxGuest = guest + 1;
    }
play:
    line = (guest < (s16)sizeof(selVoxLine)) ? selVoxLine[guest] : SELVOX_LINE;
    if (guest == CHAR_GUEST_LANCELOT && !noRare && frandmod(10) == 0) {
        line = 0x33; /* Lancelot build (Kyle): now and then his full introduction instead (slot 0x33) */
    }
    *se = charVoiceSeBak[0][(line < 0x32) ? line : 0x20]; /* Mario's row: volume, pan and the rest (slot 0x32 is unused in MP4: use a voice row) */
    se->gid = grp->gid;
    se->fxId = grp->fxBase + line;
    selVoxHandle = HuAudFXPlay(SELVOX_SE);
#ifdef DEBUG_AUDIO_LOG
    OSReport("guest select voice %d: gid %d fx %d -> %d\n", guest, grp->gid, se->fxId, selVoxHandle); /* v17z226 */
#endif
    return selVoxHandle;
}

/* v17z423 (Kyle 12-20, memory plan step 3): after a party the four players' voice groups (up to 1.8 MB) stayed in
 * sound ARAM through the board and character select (mentDll), so a guest's select voice found no room ("group 27 not
 * loaded: ARAM full", Dry Bones silent). Going back to the menus now drops them: the select voices load one at a time
 * into the free room, and the next board or minigame loads the players' voices again (HuAudSndCharGrpSet below). */
static void CharVoiceGroupsDrop(void)
{
    OSTick tickStart;
    s32 result;
    s16 i;
    s16 n;

    for (i = n = 0; i < CHARNO_MAX; i++) {
        if (charVoiceGroupStat[i] != 0) {
            n++;
        }
        charVoiceGroupStat[i] = 0;
    }
    if (n == 0) {
        return;
    }
    msmMusStopAll(TRUE, 0);
    msmSeStopAll(TRUE, 0);
    msmStreamStopAll(0);
    tickStart = OSGetTick();
    SndGrpWait(tickStart);
    result = msmSysDelGroupBase(0);
    Mp7SndRestore();
    sndGroupBak = MSM_GRPSET_NONE;
#ifdef DEBUG_AUDIO_LOG
    OSReport("audio: %d character voice groups dropped for the menus (%d)\n", n, result);
#else
    (void)result;
#endif
}

void HuAudSndCharGrpSet(s16 ovl) {
    SNDGRPTBL *sndGrpP;
    OSTick tickStart;
    s16 grpSet;
    s16 charNo;
    s16 loadNum;
    s16 result;
    void *buf;
    s16 i;

    if (ovl == DLL_mentdll) {
        CharVoiceGroupsDrop();
        return;
    }
    if (ovl != DLL_NONE) {
        sndGrpP = sndGrpTable;
        while (1) {
            if (sndGrpP->ovl == ovl && sndGrpP->grpSet == MSM_GRPSET_NONE) {
                return;
            }
            if (sndGrpP->ovl == DLL_NONE) {
                break;
            }
            sndGrpP++;
        }
    }
    for (i = loadNum = 0; i < GW_PLAYER_MAX; i++) {
        charNo = GWPlayerCfg[i].character;
        if (charNo < 0 || charNo >= CHARNO_MAX || charNo == 0xFF || (charVoiceGroupStat[charNo] != 0 && GuestVoiceWant(charNo) == charVoiceGuest[charNo])) {
            loadNum++;
        }
    }
    if (loadNum < GW_PLAYER_MAX) {
        for (i = 0; i < CHARNO_MAX; i++) {
            charVoiceGroupStat[i] = 0;
        }
        msmMusStopAll(TRUE, 0);
        msmSeStopAll(TRUE, 0);
        msmStreamStopAll(0);
        tickStart = OSGetTick();
        SndGrpWait(tickStart);
#ifdef DEBUG_AUDIO_LOG
        OSReport("############CharGrpSet\n");
#endif
        result = msmSysDelGroupBase(0);
        Mp7SndRestore();
        if (result < 0) {
            OSReport("Del Group Error %d\n", result);
        }
#ifdef DEBUG_AUDIO_LOG
        else {
            OSReport("Del Group OK\n");
        }
#endif
        for (i = 0; i < CHARNO_MAX; i++) {
            GuestVoiceApply(i); /* guests' own voices */
        }
        for (i = 0; i < GW_PLAYER_MAX; i++) {
            charNo = GWPlayerCfg[i].character;
            if (charNo >= 0 && charNo < CHARNO_MAX && charNo != 0xFF) {
                charVoiceGroupStat[charNo] = 1;
                grpSet = charNo + 10;
                buf = HuMemDirectMalloc(HEAP_MODEL, msmSysGetSampSize(grpSet));
                #if VERSION_NTSC
                msmSysLoadGroupBase(grpSet, buf);
                #else
                result = msmSysLoadGroupBase(grpSet, buf);
                #endif
                HuMemDirectFree(buf);
            }
        }
        sndGroupBak = MSM_GRPSET_NONE;
    }
}

s32 PlayerFXPlay(s16 player, s16 seId) {
    s16 charNo;

    if (player < 0 || player >= GW_PLAYER_MAX) {
        return -1;
    }
    charNo = GWPlayerCfg[player].character;
    return CharFXPlay(charNo, seId);
}

s32 PlayerFXPlayPos(s16 player, s16 seId, Vec *pos) {
    s16 charNo;

    if (player < 0 || player >= GW_PLAYER_MAX) {
        return -1;
    }
    charNo = GWPlayerCfg[player].character;
    return CharFXPlayPos(charNo, seId, pos);
}

void PlayerFXStop(s16 player, s16 seId) {
    s16 charNo;

    if (player < 0 || player >= GW_PLAYER_MAX) {
        return;
    }
    charNo = GWPlayerCfg[player].character;
    CharFXStop(charNo, seId);
}

s32 CharFXPlay(s16 charNo, s16 seId)
{
    MSM_SEPARAM param;
    s32 result;
    s16 rawSeId;

    if (omSysExitReq) {
        return 0;
    }
    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return -1;
    }
    if (seId < 0) {
        s16 idx = (s16)(-1 - seId);
        if (idx < 0 || idx >= CHAR_FX_RECENT_MAX) {
            return -1;
        }
        return charFxRecent[charNo][idx];
    }
    rawSeId = seId;
    seId += (charNo << 6);
    param.flag = MSM_SEPARAM_NONE;
    if (HuAuxAVol != -1) {
        param.flag |= MSM_SEPARAM_AUXVOLA;
    }
    if (HuAuxBVol != -1) {
        param.flag |= MSM_SEPARAM_AUXVOLB;
    }
    param.auxAVol = HuAuxAVol;
    param.auxBVol = HuAuxBVol;
    result = HuSePlay(seId, &param);
    if (result > 0 && rawSeId >= 0x100 && rawSeId < 0x130) {
        charFxRecent[charNo][charFxRecentPos[charNo]] = result;
        charFxRecentPos[charNo] = (u8)((charFxRecentPos[charNo] + 1) & (CHAR_FX_RECENT_MAX - 1));
    }
    return result;
}

s32 CharFXPlayPos(s16 charNo, s16 seId, Vec *pos) {
    MSM_SEPARAM param;
    s32 result;
    s16 rawSeId;

    if (omSysExitReq) {
        return 0;
    }
    if (charNo < 0 || charNo >= CHARNO_MAX || pos == NULL) {
        return -1;
    }
    rawSeId = seId;
    seId += (charNo << 6);
    param.flag = MSM_SEPARAM_POS;
    if (HuAuxAVol != -1) {
        param.flag |= MSM_SEPARAM_AUXVOLA;
    }
    if (HuAuxBVol != -1) {
        param.flag |= MSM_SEPARAM_AUXVOLB;
    }
    param.auxAVol = HuAuxAVol;
    param.auxBVol = HuAuxBVol;
    param.pos.x = pos->x;
    param.pos.y = pos->y;
    param.pos.z = pos->z;
    result = HuSePlay(seId, &param);
    if (result > 0 && rawSeId >= 0x100 && rawSeId < 0x130) {
        charFxRecent[charNo][charFxRecentPos[charNo]] = result;
        charFxRecentPos[charNo] = (u8)((charFxRecentPos[charNo] + 1) & (CHAR_FX_RECENT_MAX - 1));
    }
    return result;
}

void CharFXStop(s16 charNo, s16 seId) {
    int entrySeNo[MSM_ENTRY_SENO_MAX];
    u16 entryNum;
    u16 i;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    seId += (charNo << 6);
    entryNum = msmSeGetEntryID(seId, entrySeNo);
    for (i = 0; i < entryNum; i++) {
        msmSeStop(entrySeNo[i], 0);
    }
}

static int HuSePlay(int seId, MSM_SEPARAM *param)
{
    s32 result;

    result = msmSePlay(seId, param);
#ifdef DEBUG_AUDIO_LOG
    if (result < 0) {
        OSReport("#########SE Entry Error<SE %d:ErrorNo %d>\n", seId, result);
    }
#endif
    return result;
}
