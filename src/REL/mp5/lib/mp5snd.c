/* Mario Party 5 minigame port: sounds and music.
 *
 * Sound effects: MP5 sound ids (mp5/msm_se5.h) of the running game play from its MP7X bank, entry 500 + NN of
 * mpgcsnd.msm (tools/mp5mg/mk_mp5mgsnd.py, rows tagged 5 like the MP5 boards' banks), looked up with main.dol's
 * Mp5SndSeGet. An id the bank lacks is silent (never a wrong MP4 sound). Handles from a silent play are -1 and every
 * call that takes a handle ignores them.
 * Music: MP5 plays its minigame music and jingles as streams (MSM_STREAM_*). Stream n plays as MP4 stream 0x400 + n
 * (the MP5 streams the build script copied from MP5_Str.pdt, tools/mp5mg/mk_mp5mgmus.py with the boards' mk_mp5mus.py);
 * if the disc lacks it, an MP4 minigame song (or MP4's win / draw jingle) plays instead. Such a stand-in song handle
 * carries bit 16 so the stream calls below stop or fade the song. */
#define MP5_NO_REDIRECT /* this file calls MP4's own HuAud* */
#include "mp5/mp5compat.h"

#include "game/msm.h"

#define MP5_STREAM_BASE 0x400
#define MP5_SEQ_HANDLE 0x10000

static s16 mp5SndMissing[16];

s32 Mp5SndId(s32 seId)
{
    s32 se;
    s32 i;

    if (seId < 0) {
        return -1;
    }
    if (seId >= 25 && seId <= 28) {
        s32 ann = HuAudAnnouncerSeGet(seId - 25);
        if (ann >= 0) {
            return ann;
        }
    }
    se = Mp5SndSeGet(seId);
    if (se < 0) {
        for (i = 0; i < 16; i++) {
            if (mp5SndMissing[i] == seId) {
                return -1;
            }
            if (mp5SndMissing[i] == 0) {
                mp5SndMissing[i] = seId;
                OSReport("mp5snd: MP5 sound %d not in this game's bank (mpgcsnd.msm entry 5NN)\n", seId);
                break;
            }
        }
    }
    return se;
}

int Mp5HuAudFXPlay(int seId)
{
    s32 se;

    se = Mp5CharVoiceSePlay(seId, MSM_VOL_MAX, MSM_PAN_CENTER);
    if (se != -2) {
        return se;
    }
    se = Mp5SndId(seId);
    return se < 0 ? -1 : HuAudFXPlay(se);
}

int Mp5HuAudFXPlayVol(int seId, s16 vol)
{
    s32 se;

    se = Mp5CharVoiceSePlay(seId, vol, MSM_PAN_CENTER);
    if (se != -2) {
        return se;
    }
    se = Mp5SndId(seId);
    return se < 0 ? -1 : HuAudFXPlayVol(se, vol);
}

int Mp5HuAudFXPlayVolPan(int seId, s16 vol, s16 pan)
{
    s32 se;

    se = Mp5CharVoiceSePlay(seId, vol, pan);
    if (se != -2) {
        return se;
    }
    se = Mp5SndId(seId);
    return se < 0 ? -1 : HuAudFXPlayVolPan(se, vol, pan);
}

int Mp5HuAudFXPlayPan(int seId, s16 pan)
{
    return Mp5HuAudFXPlayVolPan(seId, 127, pan);
}

int Mp5HuAudFXEmiterPlay(int seId, Vec *pos)
{
    s32 se;

    se = Mp5CharVoiceSePlay(seId, MSM_VOL_MAX, MSM_PAN_CENTER);
    if (se != -2) {
        return se;
    }
    se = Mp5SndId(seId);
    return se < 0 ? -1 : HuAudFXEmiterPlay(se, pos);
}

void Mp5HuAudFXStop(int handle)
{
    if (handle >= 0) {
        HuAudFXStop(handle);
    }
}

s32 Mp5HuAudFXVolSet(int handle, s16 vol)
{
    return handle >= 0 ? HuAudFXVolSet(handle, vol) : 0;
}

void Mp5HuAudFXPanning(int handle, s16 pan)
{
    if (handle >= 0) {
        HuAudFXPanning(handle, pan);
    }
}

s32 Mp5HuAudFXPitchSet(int handle, s16 pitch)
{
    return handle >= 0 ? HuAudFXPitchSet(handle, pitch) : 0;
}

void Mp5HuAudFXFadeOut(int handle, s32 speed)
{
    if (handle >= 0) {
        HuAudFXFadeOut(handle, speed);
    }
}

s32 Mp5HuAudFXStatusGet(int handle)
{
    return handle >= 0 ? HuAudFXStatusGet(handle) : 0;
}

void Mp5HuAudFXEmiterUpDate(int handle, Vec *pos)
{
    if (handle >= 0) {
        HuAudFXEmiterUpDate(handle, pos);
    }
}

s32 Mp5msmSeSetParam(int handle, MSM_SEPARAM *param)
{
    return handle >= 0 ? msmSeSetParam(handle, param) : 0;
}

/* volume (0-127) and side (0 left, 64 middle, 127 right) of a sound that has just started */
void Mp5SndVolPanSet(int handle, s16 vol, s16 pan)
{
    MSM_SEPARAM param;

    if (handle < 0) {
        return;
    }
    param.flag = MSM_SEPARAM_VOL | MSM_SEPARAM_PAN;
    param.vol = vol < 0 ? 0 : vol > MSM_VOL_MAX ? MSM_VOL_MAX : vol;
    param.pan = pan < 0 ? 0 : pan > 127 ? 127 : pan;
    msmSeSetParam(handle, &param);
}

/* ---- music ---- */

/* Existing looping streamed minigame songs in mpgcstr.pdt (within 0x014-0x02E) used if an MP5 stream is missing.
 * MP4's sequence songs (0x3D-0x4D) require groups 114-126 which are not loaded during MP5 minigames. */
static const s16 mp5FallbackStreams[] = {
    0x01E, 0x01F, 0x020, 0x021, 0x022, 0x023, 0x024, 0x025,
    0x026, 0x027, 0x028, 0x029, 0x02C, 0x02D, 0x02E
};

static s16 Mp5FallbackStream(s16 streamId)
{
    u32 idx;

    if (streamId >= MSM_STREAM_JNGL_MG_WIN && streamId <= MSM_STREAM_JNGL_MG_DRAW + 20) {
        return (s16)(streamId == MSM_STREAM_JNGL_MG_WIN ? 1 : 4);
    }
    idx = (GwSystem.mgNo == GW_MGNO_NONE) ? (u32)(u16)streamId : (u32)GwSystem.mgNo;
    return mp5FallbackStreams[idx % (u32)(sizeof(mp5FallbackStreams) / sizeof(mp5FallbackStreams[0]))];
}

int Mp5HuAudSStreamChanPlay(s16 streamId, s16 chanNo)
{
    s32 handle;
    s16 fallback;

    (void)chanNo;
    if (streamId < 0) {
        return -1;
    }
    handle = HuAudSStreamPlay(MP5_STREAM_BASE + streamId);
    if (handle >= 0) {
        return handle;
    }
    fallback = Mp5FallbackStream(streamId);
    OSReport("mp5snd: MP5 stream %d not on the disc (0x%X), fallback stream 0x%X\n",
        streamId, MP5_STREAM_BASE + streamId, fallback);
    handle = HuAudSStreamPlay(fallback);
    return handle < 0 ? -1 : handle;
}

int Mp5HuAudSStreamPlay(s16 streamId)
{
    return Mp5HuAudSStreamChanPlay(streamId, 0);
}

int Mp5HuAudBGMPlay(s16 streamId)
{
    return Mp5HuAudSStreamChanPlay(streamId, 0);
}

int Mp5HuAudJinglePlay(s16 streamId)
{
    return Mp5HuAudSStreamChanPlay(streamId, 2);
}

/* MP5's HuAudSeqPlay: MP5 sequence numbers are not MP4's; MP5 minigames play music as streams */
int Mp5HuAudSeqPlay(s16 musId)
{
    return -1;
}

void Mp5HuAudSStreamFadeOut(int handle, s32 speed)
{
    if (handle < 0) {
        return;
    }
    if (handle & MP5_SEQ_HANDLE) {
        HuAudSeqFadeOut(handle & 0xFFFF, speed);
        return;
    }
    HuAudSStreamFadeOut(handle, speed);
}

void Mp5HuAudSStreamStop(int handle)
{
    if (handle < 0) {
        return;
    }
    if (handle & MP5_SEQ_HANDLE) {
        HuAudSeqStop(handle & 0xFFFF);
        return;
    }
    HuAudSStreamStop(handle);
}

/* MP4 has no stream volume change: volume 0 fades the stream out, anything else keeps it */
void Mp5HuAudSStreamVolSet(int handle, u8 vol, u32 speed)
{
    if (vol == 0) {
        Mp5HuAudSStreamFadeOut(handle, speed);
    }
}

void Mp5HuAudBGMFadeOut(int handle, s32 ms)
{
    Mp5HuAudSStreamFadeOut(handle, ms);
}
