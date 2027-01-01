/* MP3 overlay start, light and music (MP3 HuAudSeqPlay / jingles) on MP4. */
#include "mp3/mp3lib.h"
#include "game/hsfman.h"
#include "game/audio.h"
#include "game/msm.h"

/* MP3 music (MBF0 sequences) rendered to MP4 streams appended to mpgcstr.pdt after the MP7 ones.
 * mp3mus.inc (tools/make_mp3mus.py) lists { MP3 sequence, MP4 stream }. */
typedef struct {
    s16 seq;
    s16 stream;
} Mp3MusMap;
static const Mp3MusMap mp3MusMap[] = {
#include "mp3mus.inc"
    { -1, -1 }
};

static s32 mp3SeqHandle = -1;
static s32 mp3JingleHandle = -1;
static s32 mp3PendingSeqStream = -1;
static s32 mp3PendingJingleStream = -1;
static s16 mp3PendingTries = 0;

static s32 Mp3MusStream(s32 seq)
{
    const Mp3MusMap *m;
    for (m = mp3MusMap; m->seq >= 0; m++) {
        if (m->seq == seq) {
            return m->stream;
        }
    }
    return -1;
}

void Mp3PlayerLibReset(void);

void Mp3GameStart(void)
{
    Mp3PlayerLibReset();
    mp3SeqHandle = mp3JingleHandle = -1;
    mp3PendingSeqStream = mp3PendingJingleStream = -1;
    mp3PendingTries = 0;
    Mp3GMesInit();
    Mp3SndMapSet(NULL);
}

/* MP3 minigame light: one white directional light plus full white ambient (models use amb 1) */
void Mp3LightSet(float dirX, float dirY, float dirZ)
{
    HuVecF pos, dir;
    GXColor col = { 255, 255, 255, 255 };
    s16 light;
    float len = sqrtf(dirX * dirX + dirY * dirY + dirZ * dirZ);

    if (len <= 0.0f) {
        len = 1.0f;
    }
    dir.x = dirX / len;
    dir.y = dirY / len;
    dir.z = dirZ / len;
    pos.x = -dir.x * 10000.0f;
    pos.y = -dir.y * 10000.0f;
    pos.z = -dir.z * 10000.0f;
    light = Hu3DGLightCreateV(&pos, &dir, &col);
    Hu3DGLightInfinitytSet(light);
}

/* MP4's stream pool has chanMax == 2 (one stereo stream at a time) and msmStreamStop closes
 * slots asynchronously on the next DSP callback. If HuAudSStreamPlay returns < 0 (MSM_ERR_CHANLIMIT)
 * right after stopping a previous track, queue the stream and start it in Mp3SeqUpdate on the next tick. */
void Mp3SeqUpdate(void)
{
    s32 h;

    if (mp3PendingJingleStream >= 0) {
        h = HuAudSStreamPlay((s16)mp3PendingJingleStream);
        if (h >= 0) {
            mp3JingleHandle = h;
            mp3PendingJingleStream = -1;
            mp3PendingTries = 0;
        } else if (h == MSM_ERR_CHANLIMIT && mp3PendingTries < 120) {
            mp3PendingTries++;
            if (mp3PendingTries == 30 || mp3PendingTries == 60) {
                HuAudSStreamAllStop();
            }
        } else {
            mp3PendingJingleStream = -1;
            mp3PendingTries = 0;
        }
        return;
    }
    if (mp3PendingSeqStream >= 0) {
        h = HuAudSStreamPlay((s16)mp3PendingSeqStream);
        if (h >= 0) {
            mp3SeqHandle = h;
            mp3PendingSeqStream = -1;
            mp3PendingTries = 0;
        } else if (h == MSM_ERR_CHANLIMIT && mp3PendingTries < 120) {
            mp3PendingTries++;
            if (mp3PendingTries == 30 || mp3PendingTries == 60) {
                HuAudSStreamAllStop();
            }
        } else {
            mp3PendingSeqStream = -1;
            mp3PendingTries = 0;
        }
    }
}

void Mp3SeqStopAll(void)
{
    mp3PendingSeqStream = -1;
    mp3PendingJingleStream = -1;
    mp3PendingTries = 0;
    mp3SeqHandle = -1;
    mp3JingleHandle = -1;
    HuAudSStreamAllStop();
}

void Mp3SeqPlay(s32 mp3Seq)
{
    s32 stream = Mp3MusStream(mp3Seq);
    s32 h;

    if (stream < 0) {
        return;
    }
    mp3PendingJingleStream = -1;
    mp3PendingSeqStream = -1;
    mp3PendingTries = 0;
    HuAudSStreamAllStop();
    mp3SeqHandle = -1;
    mp3JingleHandle = -1;
    h = HuAudSStreamPlay((s16)stream);
    if (h >= 0) {
        mp3SeqHandle = h;
    } else if (h == MSM_ERR_CHANLIMIT) {
        mp3PendingSeqStream = stream;
    }
}

/* MP3 fade time is in 1/60 s */
void Mp3SeqFadeOut(s32 frames)
{
    s32 ms = frames * 1000 / 60;

    mp3PendingSeqStream = -1;
    mp3PendingJingleStream = -1;
    mp3PendingTries = 0;
    if (mp3SeqHandle >= 0) {
        HuAudSStreamFadeOut(mp3SeqHandle, ms);
        mp3SeqHandle = -1;
    }
    if (mp3JingleHandle >= 0) {
        HuAudSStreamFadeOut(mp3JingleHandle, ms);
        mp3JingleHandle = -1;
    }
}

void Mp3JinglePlay(s32 mp3Seq)
{
    s32 stream = Mp3MusStream(mp3Seq);
    s32 h;

    if (stream < 0) {
        return;
    }
    mp3PendingSeqStream = -1;
    mp3PendingJingleStream = -1;
    mp3PendingTries = 0;
    HuAudSStreamAllStop();
    mp3SeqHandle = -1;
    mp3JingleHandle = -1;
    h = HuAudSStreamPlay((s16)stream);
    if (h >= 0) {
        mp3JingleHandle = h;
    } else if (h == MSM_ERR_CHANLIMIT) {
        mp3PendingJingleStream = stream;
    }
}
