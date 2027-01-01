/* Mario Party 6 minigame port: sounds and music.
 *
 * Sound effects: MP6 sound ids (MP6 decomp include/msm_se.h) of the running game play from its MP7X bank, entry 600 + NN of
 * mpgcsnd.msm (tools/mp6mg/mk_mp6mgsnd.py, rows tagged 6 like the MP6 boards' banks), looked up with main.dol's
 * Mp6SndSeGet. An id the bank lacks is silent (never a wrong MP4 sound). Handles from a silent play are -1 and every
 * call that takes a handle ignores them.
 * Music: MP6 plays its minigame music and jingles as streams (MSM_STREAM_*). Stream n plays as MP4 stream 0x600 + n
 * (the MP6 streams tools/mp6mg/mk_mp6mgmus.py copied from MP6_Str.pdt);
 * if the disc lacks it, an MP4 minigame song (or MP4's win / draw jingle) plays instead. Such a stand-in song handle
 * carries bit 16 so the stream calls below stop or fade the song. */
#include "mp6/mp6compat.h"

#include "game/msm.h"

#define MP6_STREAM_BASE 0x600
#define MP6_SEQ_HANDLE 0x10000

static s16 mp6SndMissing[16];

s32 Mp6SndId(s32 seId)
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
    se = Mp6SndSeGet(seId);
    if (se < 0 && seId == 7) {
        return 7; /* MP4 MSM_SE_CMN_08 (coin collect), always loaded */
    }
    if (se < 0) {
        for (i = 0; i < 16; i++) {
            if (mp6SndMissing[i] == seId) {
                return -1;
            }
            if (mp6SndMissing[i] == 0) {
                mp6SndMissing[i] = seId;
                OSReport("mp6snd: MP6 sound %d not in this game's bank (mpgcsnd.msm entry 6NN)\n", seId);
                break;
            }
        }
    }
    return se;
}

int Mp6HuAudFXPlay(int seId)
{
    s32 se = Mp6SndId(seId);

    return se < 0 ? -1 : HuAudFXPlay(se);
}

int Mp6HuAudFXPlayVol(int seId, s16 vol)
{
    s32 se = Mp6SndId(seId);

    return se < 0 ? -1 : HuAudFXPlayVol(se, vol);
}

int Mp6HuAudFXPlayVolPan(int seId, s16 vol, s16 pan)
{
    s32 se = Mp6SndId(seId);

    return se < 0 ? -1 : HuAudFXPlayVolPan(se, vol, pan);
}

int Mp6HuAudFXPlayPan(int seId, s16 pan)
{
    return Mp6HuAudFXPlayVolPan(seId, 127, pan);
}

int Mp6HuAudFXEmiterPlay(int seId, Vec *pos)
{
    s32 se = Mp6SndId(seId);

    return se < 0 ? -1 : HuAudFXEmiterPlay(se, pos);
}

void Mp6HuAudFXStop(int handle)
{
    if (handle >= 0) {
        HuAudFXStop(handle);
    }
}

s32 Mp6HuAudFXVolSet(int handle, s16 vol)
{
    return handle >= 0 ? HuAudFXVolSet(handle, vol) : 0;
}

void Mp6HuAudFXPanning(int handle, s16 pan)
{
    if (handle >= 0) {
        HuAudFXPanning(handle, pan);
    }
}

s32 Mp6HuAudFXPitchSet(int handle, s16 pitch)
{
    return handle >= 0 ? HuAudFXPitchSet(handle, pitch) : 0;
}

void Mp6HuAudFXFadeOut(int handle, s32 speed)
{
    if (handle >= 0) {
        HuAudFXFadeOut(handle, speed);
    }
}

s32 Mp6HuAudFXStatusGet(int handle)
{
    return handle >= 0 ? HuAudFXStatusGet(handle) : 0;
}

void Mp6HuAudFXEmiterUpDate(int handle, Vec *pos)
{
    if (handle >= 0) {
        HuAudFXEmiterUpDate(handle, pos);
    }
}

s32 Mp6msmSeSetParam(int handle, MSM_SEPARAM *param)
{
    return handle >= 0 ? msmSeSetParam(handle, param) : 0;
}

/* volume (0-127) and side (0 left, 64 middle, 127 right) of a sound that has just started */
void Mp6SndVolPanSet(int handle, s16 vol, s16 pan)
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

/* MP6 streams 66-69 are the end jingles (67 win, 69 draw), 71-91 the minigame tunes; anything else is a tune too */
#define MP6_STREAM_JNGL_FIRST 66
#define MP6_STREAM_JNGL_WIN 67
#define MP6_STREAM_JNGL_DRAW 69

/* Existing looping streamed minigame songs in mpgcstr.pdt (within 0x014-0x02E) used if an MP6 stream is missing.
 * MP4's sequence songs (0x3D-0x4D) require groups 114-126 which are not loaded during MP6 minigames. */
static const s16 mp6FallbackStreams[] = {
    0x01E, 0x01F, 0x020, 0x021, 0x022, 0x023, 0x024, 0x025,
    0x026, 0x027, 0x028, 0x029, 0x02C, 0x02D, 0x02E
};

/* When MP6's own stream is not on the disc: MP4's end jingle (stream 1 win, 4 draw), or an existing streamed song */
int Mp6HuAudSStreamChanPlay(s16 streamId, s16 chanNo)
{
    s32 handle;
    s16 fallback;
    u32 idx;

    (void)chanNo;
    if (streamId < 0) {
        return -1;
    }
    handle = HuAudSStreamPlay(MP6_STREAM_BASE + streamId);
    if (handle >= 0) {
        return handle;
    }
    if (streamId >= MP6_STREAM_JNGL_FIRST && streamId <= MP6_STREAM_JNGL_DRAW) {
        fallback = (s16)(streamId == MP6_STREAM_JNGL_DRAW ? 4 : 1);
    }
    else {
        idx = (u32)Mp6GameNoGet();
        fallback = mp6FallbackStreams[idx % (u32)(sizeof(mp6FallbackStreams) / sizeof(mp6FallbackStreams[0]))];
    }
    OSReport("mp6snd: MP6 stream %d not on the disc (0x%X), fallback stream 0x%X\n",
        streamId, MP6_STREAM_BASE + streamId, fallback);
    handle = HuAudSStreamPlay(fallback);
    return handle < 0 ? -1 : handle;
}

int Mp6HuAudSStreamPlay(s16 streamId)
{
    return Mp6HuAudSStreamChanPlay(streamId, 0);
}

int Mp6HuAudBGMPlay(s16 streamId)
{
    return Mp6HuAudSStreamChanPlay(streamId, 0);
}

int Mp6HuAudJinglePlay(s16 streamId)
{
    return Mp6HuAudSStreamChanPlay(streamId, 2);
}

/* MP6's HuAudSeqPlay: MP6 sequence numbers are not MP4's; MP6 minigames play music as streams */
int Mp6HuAudSeqPlay(s16 musId)
{
    return -1;
}

void Mp6HuAudSStreamFadeOut(int handle, s32 speed)
{
    if (handle < 0) {
        return;
    }
    if (handle & MP6_SEQ_HANDLE) {
        HuAudSeqFadeOut(handle & 0xFFFF, speed);
        return;
    }
    HuAudSStreamFadeOut(handle, speed);
}

void Mp6HuAudSStreamStop(int handle)
{
    if (handle < 0) {
        return;
    }
    if (handle & MP6_SEQ_HANDLE) {
        HuAudSeqStop(handle & 0xFFFF);
        return;
    }
    HuAudSStreamStop(handle);
}

/* MP4 has no stream volume change: volume 0 fades the stream out, anything else keeps it */
void Mp6HuAudSStreamVolSet(int handle, u8 vol, u32 speed)
{
    if (vol == 0) {
        Mp6HuAudSStreamFadeOut(handle, speed);
    }
}

void Mp6HuAudBGMFadeOut(int handle, s32 ms)
{
    Mp6HuAudSStreamFadeOut(handle, ms);
}

/* MP6 HuAudSStreamPauseFadeOut: stream off or on again over speed ms */
void Mp6HuAudSStreamPauseFadeOut(int handle, BOOL pause, s32 speed)
{
    if (handle < 0) {
        return;
    }
    if (handle & MP6_SEQ_HANDLE) {
        HuAudSeqPause(handle & 0xFFFF, pause, speed);
        return;
    }
    msmStreamPause(handle, pause ? TRUE : FALSE, speed);
}

/* MP6 HuAudFXPlayDelayPan: the sound comes delay frames later (MP6 hands that to its sound driver) */
typedef struct {
    int seId;
    s16 pan;
    s16 delay;
} MP6SNDDELAY;

static void Mp6SndDelayProc(void)
{
    MP6SNDDELAY *work = HuPrcCurrentGet()->user_data;

    HuPrcSleep(work->delay);
    Mp6HuAudFXPlayPan(work->seId, work->pan);
    HuMemDirectFree(work);
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

void HuAudFXPlayDelayPan(int seId, u8 pan, u16 delay)
{
    HUPROCESS *process;
    MP6SNDDELAY *work;

    if (delay == 0 || (process = HuPrcChildCreate(Mp6SndDelayProc, 100, 0x1000, 0, omwatchproc)) == NULL) {
        Mp6HuAudFXPlayPan(seId, pan);
        return;
    }
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MP6SNDDELAY), HU_MEMNUM_OVL);
    if (work == NULL) {
        HuPrcKill(process);
        Mp6HuAudFXPlayPan(seId, pan);
        return;
    }
    work->seId = seId;
    work->pan = pan;
    work->delay = delay;
    process->user_data = work;
}
