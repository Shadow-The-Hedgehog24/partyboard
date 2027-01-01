/* MP3 port: MP3's own model calls on MP4 character models (MP3 hmfman.c), for games that drive a
 * character model themselves instead of through the minigame player library: a character model
 * (MP3 func_8000B108 on a character folder), its moves (func_8000B460 + func_80017BB8) and the motion
 * calls func_8001C5B4 (set), func_8001C624 (blend into), func_8001C6A8 (time), func_8001C814 (flags:
 * 1 = paused, 2 = loop, neither = once, holding the end).
 *
 * Other models (MP3 stage models, make_m3mg.py M: and X: specs: their MTN1 animation as the model's
 * motion, MTNX motions as motion files with the same object names) take the same calls on Hu3D.
 *
 * MP3's own moves (data/mp3mot_<hero>.bin) carry keys at 2x the MP3 frame, so MP4's motion clock at
 * 60 Hz plays them at MP3's 30 Hz speed; MP3 times become MP4 times * 2. */
#include "mp3/mp3game.h"

#define MP3_CHRMDL_MAX 8

typedef struct {
    s16 mdlId;
    s16 chr;    /* MP4 character */
    u8 flags;   /* MP3 HmfModel unk03 */
    s16 mot;    /* MP4 motion playing, -1 none */
} Mp3ChrMdl;
static Mp3ChrMdl mp3ChrMdl[MP3_CHRMDL_MAX];
static s32 mp3ChrMdlNum;

static Mp3ChrMdl *Mp3ChrMdlGet(s16 mdlId)
{
    s32 i;

    for (i = 0; i < mp3ChrMdlNum; i++) {
        if (mp3ChrMdl[i].mdlId == mdlId) {
            return &mp3ChrMdl[i];
        }
    }
    return NULL;
}

void Mp3MotCacheReset(void);
float Mp3CharBaseScaleGet(s32 chr);

float Mp3ChrMdlBaseScaleGet(s16 mdlId)
{
    Mp3ChrMdl *m = Mp3ChrMdlGet(mdlId);

    if (m != NULL) {
        return Mp3CharBaseScaleGet(m->chr);
    }
    return 1.0f;
}

void Mp3ChrMdlReset(void)
{
    mp3ChrMdlNum = 0;
    Mp3MotCacheReset();
}

/* MP3 func_8000B108((character folder << 16) | 160/161/162): MP3's body in one of its three levels of
 * detail. MP4 has one character model for the minigames: every level is that model. */
s16 Mp3ChrModelCreate(s32 chr)
{
    Mp3ChrMdl *m;
    float bs;
    s16 mdlId;
    s32 i;

    for (i = 0; i < mp3ChrMdlNum; i++) {
        if (mp3ChrMdl[i].chr == chr) {
            return mp3ChrMdl[i].mdlId;
        }
    }
    mdlId = CharModelCreate(chr, 2);
    Hu3DModelAmbSet(mdlId, 1.0f, 1.0f, 1.0f);
    bs = Mp3CharBaseScaleGet(chr);
    Hu3DModelScaleSet(mdlId, bs, bs, bs);
    CharModelFxFlagSet(chr, FALSE);
    if (mp3ChrMdlNum < MP3_CHRMDL_MAX) {
        m = &mp3ChrMdl[mp3ChrMdlNum++];
        m->mdlId = mdlId;
        m->chr = chr;
        m->flags = 0;
        m->mot = -1;
    }
    return mdlId;
}

/* func_8000B460(obj, slot, mp3Num): a motion file of the game (MTNX, make_m3mg.py X: spec) */
void Mp3ObjMotionLoad(Mp3Obj *obj, s32 slot, s32 mp3Num)
{
    if (obj != NULL && obj->motion != NULL && slot >= 0 && slot < obj->mtncnt) {
        obj->motion[slot] = Hu3DMotionCreateFile(Mp3ModelDataNum(mp3Num));
    }
}

/* func_8000B460(obj, slot, func_80017BB8(chr, mp3Mot)) */
void Mp3ChrMotionLoad(Mp3Obj *obj, s32 slot, s32 chr, s32 mp3Mot)
{
    s16 mot = Mp3ChrMotionCreate(chr, mp3Mot);

    if (mot >= 0 && obj != NULL && obj->motion != NULL && slot >= 0 && slot < obj->mtncnt) {
        obj->motion[slot] = mot;
    }
}

/* func_8001C5B4: the motion from its first frame, no blend, flags cleared (plays once) */
void Mp3HmfMotionSet(s16 mdlId, s16 mot)
{
    Mp3ChrMdl *m = Mp3ChrMdlGet(mdlId);

    if (mdlId < 0 || mot < 0) {
        return;
    }
    Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_LOOP);
    if (m == NULL) {
        Hu3DMotionSet(mdlId, mot);
        Hu3DMotionTimeSet(mdlId, 0.0f);
        return;
    }
    m->mot = mot;
    m->flags = 0;
    CharMotionShiftSet(m->chr, mot, 0.0f, 0.0f, HU3D_MOTATTR_NONE);
}

/* func_8001C624(model, motion, start, blend frames, flags) */
void Mp3HmfMotionShift(s16 mdlId, s16 mot, s32 start, s32 shift, s32 flags)
{
    Mp3ChrMdl *m = Mp3ChrMdlGet(mdlId);
    u32 motAttr;

    if (mdlId < 0 || mot < 0) {
        return;
    }
    motAttr = (flags & 2) ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE;
    if (flags & 1) {
        motAttr |= HU3D_MOTATTR_PAUSE;
        Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_PAUSE);
    }
    else {
        Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_PAUSE);
    }
    if (m == NULL) {
        Hu3DMotionShiftSet(mdlId, mot, 2.0f * start, 2.0f * shift, motAttr);
        return;
    }
    m->mot = mot;
    m->flags = flags;
    CharMotionShiftSet(m->chr, mot, 2.0f * start, 2.0f * shift, motAttr);
}

/* func_8001C6A8: motion time (MP3 frames, kept inside the motion) */
void Mp3HmfMotionTimeSet(s16 mdlId, float time)
{
    Mp3ChrMdl *m = Mp3ChrMdlGet(mdlId);
    float max;

    if (mdlId < 0) {
        return;
    }
    if (time < 0.0f) {
        time = 0.0f;
    }
    time *= 2.0f;
    if (m == NULL) {
        max = Hu3DMotionMaxTimeGet(mdlId);
        Hu3DMotionTimeSet(mdlId, time < max ? time : max);
        return;
    }
    max = CharMotionMaxTimeGet(m->chr);
    CharMotionTimeSet(m->chr, time < max ? time : max);
}

/* func_8001C814: flags &= ~mask, |= val */
void Mp3HmfMotionFlagSet(s16 mdlId, s32 mask, s32 val)
{
    Mp3ChrMdl *m = Mp3ChrMdlGet(mdlId);
    s32 flags;

    if (mdlId < 0) {
        return;
    }
    /* MP4: plain models keep MP3's flags in their motion attributes */
    flags = (m != NULL) ? m->flags : ((Hu3DData[mdlId].motAttr & (HU3D_MOTATTR_PAUSE & ~HU3D_MOTATTR)) ? 1 : 0)
        | ((Hu3DData[mdlId].motAttr & (HU3D_MOTATTR_LOOP & ~HU3D_MOTATTR)) ? 2 : 0);
    flags = (flags & ~mask) | val;
    if (m != NULL) {
        m->flags = flags;
    }
    if (flags & 1) {
        Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_PAUSE);
    }
    else {
        Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_PAUSE);
    }
    if (flags & 2) {
        Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_LOOP);
    }
    else {
        Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_LOOP);
    }
}

/* MP3 func_80016784(model, step): bakes the model's motion into matrices every step frames (a cache many
 * copies of one model pose from); func_80016FB4(model, cache, frame) poses a model from it,
 * func_80017320 frees it. MP4 poses straight from the motion at the same frames. */
#define MP3_MOTCACHE_MAX 8
typedef struct {
    s16 mot;
    s16 step;
    s16 frames;
} Mp3MotCache;
static Mp3MotCache mp3MotCache[MP3_MOTCACHE_MAX];
static s32 mp3MotCacheNum;

s32 Mp3MotCacheCreate(s16 mdlId, s32 step)
{
    Mp3MotCache *c;

    if (mdlId < 0 || mp3MotCacheNum >= MP3_MOTCACHE_MAX) {
        return 0;
    }
    c = &mp3MotCache[mp3MotCacheNum++];
    c->mot = Hu3DData[mdlId].motId;
    c->step = step > 0 ? step : 1;
    c->frames = (s16)(Hu3DMotionMaxTimeGet(mdlId) / 2.0f) + 1;
    return mp3MotCacheNum; /* handle: index + 1 */
}

void Mp3MotCachePose(s16 mdlId, s32 handle, s16 frame)
{
    Mp3MotCache *c;

    if (mdlId < 0 || handle <= 0 || handle > mp3MotCacheNum) {
        return;
    }
    c = &mp3MotCache[handle - 1];
    if (frame >= c->frames) {
        frame = c->frames - 1;
    }
    if (frame < 0) {
        frame = 0;
    }
    frame = (frame / c->step) * c->step;
    if (Hu3DData[mdlId].motId != c->mot) {
        Hu3DMotionSet(mdlId, c->mot);
    }
    Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_PAUSE);
    Hu3DMotionTimeSet(mdlId, 2.0f * frame);
}

void Mp3MotCacheReset(void)
{
    mp3MotCacheNum = 0;
}
