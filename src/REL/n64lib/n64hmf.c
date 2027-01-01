/* Shared N64 direct HMF model/motion playback on MP4 Hu3D/CharMan.
 * Supports configurable frame scaling (2.0f for 30 Hz N64 titles, 1.0f for 60 Hz). */
#include "n64mg/n64lib.h"

#define N64_CHRMDL_MAX 8
#define N64_MOTCACHE_MAX 8

typedef struct {
    s16 mdlId;
    s16 chr;
    u8 flags;
    s16 mot;
} N64ChrMdl;

typedef struct {
    s16 mot;
    s16 step;
    s16 frames;
} N64MotCache;

static N64ChrMdl n64ChrMdl[N64_CHRMDL_MAX];
static s32 n64ChrMdlNum;

static N64MotCache n64MotCache[N64_MOTCACHE_MAX];
static s32 n64MotCacheNum;

static float n64HmfFrameScale = 2.0f;

void N64HmfFrameScaleSet(float scale)
{
    if (scale <= 0.0f) {
        scale = 1.0f;
    }
    n64HmfFrameScale = scale;
}

float N64HmfFrameScaleGet(void)
{
    return n64HmfFrameScale;
}

static N64ChrMdl *N64ChrMdlGet(s16 mdlId)
{
    s32 i;

    for (i = 0; i < n64ChrMdlNum; i++) {
        if (n64ChrMdl[i].mdlId == mdlId) {
            return &n64ChrMdl[i];
        }
    }
    return NULL;
}

extern float N64CharBaseScaleGet(s32 chr);

float N64ChrMdlBaseScaleGet(s16 mdlId)
{
    N64ChrMdl *m = N64ChrMdlGet(mdlId);

    if (m != NULL) {
        return N64CharBaseScaleGet(m->chr);
    }
    return 1.0f;
}

void N64MotCacheReset(void)
{
    n64MotCacheNum = 0;
}

void N64ChrMdlReset(void)
{
    n64ChrMdlNum = 0;
    N64MotCacheReset();
}

s16 N64ChrModelCreate(s32 chr)
{
    N64ChrMdl *m;
    float bs;
    s16 mdlId;
    s32 i;

    for (i = 0; i < n64ChrMdlNum; i++) {
        if (n64ChrMdl[i].chr == chr) {
            return n64ChrMdl[i].mdlId;
        }
    }
    mdlId = CharModelCreate((s16)chr, 2);
    if (mdlId >= 0) {
        Hu3DModelAmbSet(mdlId, 1.0f, 1.0f, 1.0f);
        bs = N64CharBaseScaleGet(chr);
        Hu3DModelScaleSet(mdlId, bs, bs, bs);
    }
    CharModelFxFlagSet((s16)chr, FALSE);
    if (n64ChrMdlNum < N64_CHRMDL_MAX) {
        m = &n64ChrMdl[n64ChrMdlNum++];
        m->mdlId = mdlId;
        m->chr = (s16)chr;
        m->flags = 0;
        m->mot = -1;
    }
    return mdlId;
}

void N64ObjMotionLoad(N64Obj *obj, s32 slot, s32 n64Num)
{
    s32 dataNum;
    void *raw;

    if (obj != NULL && obj->motion != NULL && slot >= 0 && slot < obj->mtncnt) {
        dataNum = N64ModelDataNum(n64Num);
        if (dataNum < 0) {
            obj->motion[slot] = -1;
            return;
        }
        raw = HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
        obj->motion[slot] = (raw != NULL) ? Hu3DMotionCreate(raw) : -1;
    }
}

void N64ChrMotionLoad(N64Obj *obj, s32 slot, s32 chr, s32 n64Mot)
{
    s16 mot = N64ChrMotionCreate(chr, n64Mot);

    if (mot >= 0 && obj != NULL && obj->motion != NULL && slot >= 0 && slot < obj->mtncnt) {
        obj->motion[slot] = mot;
    }
}

void N64HmfMotionSet(s16 mdlId, s16 mot)
{
    N64ChrMdl *m = N64ChrMdlGet(mdlId);

    if (mdlId < 0 || mot < 0) {
        return;
    }
    Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_REV);
    if (m == NULL) {
        Hu3DMotionSet(mdlId, mot);
        Hu3DMotionTimeSet(mdlId, 0.0f);
    } else {
        m->mot = mot;
        m->flags = 0;
        CharMotionSet(m->chr, mot);
        CharMotionTimeSet(m->chr, 0.0f);
    }
    if (mdlId < HU3D_MODEL_MAX && Hu3DData[mdlId].hsf != NULL &&
        Hu3DData[mdlId].hsf != (HSFDATA *)-1 && Hu3DData[mdlId].hsf->cenvNum != 0) {
        Hu3DMotionCalc(mdlId);
    }
}

void N64HmfMotionShift(s16 mdlId, s16 mot, s32 start, s32 shift, s32 flags)
{
    N64ChrMdl *m = N64ChrMdlGet(mdlId);
    float sStart = n64HmfFrameScale * (float)start;
    float sShift = n64HmfFrameScale * (float)shift;
    u32 attr;

    if (mdlId < 0 || mot < 0) {
        return;
    }
    attr = ((flags & 2) ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE)
        | ((flags & 1) ? HU3D_MOTATTR_PAUSE : 0U)
        | ((flags & 4) ? HU3D_MOTATTR_REV : 0U);
    if (flags & 4) {
        Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_REV);
    } else {
        Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_REV);
    }
    if (m == NULL) {
        Hu3DMotionShiftSet(mdlId, mot, sStart, sShift, attr);
        return;
    }
    m->mot = mot;
    m->flags = (u8)flags;
    CharMotionShiftSet(m->chr, mot, sStart, sShift, attr);
}

void N64HmfMotionTimeSet(s16 mdlId, float time)
{
    N64ChrMdl *m = N64ChrMdlGet(mdlId);
    float max;

    if (mdlId < 0) {
        return;
    }
    time *= n64HmfFrameScale;
    if (time < 0.0f) {
        time = 0.0f;
    }
    if (m == NULL) {
        max = Hu3DMotionMaxTimeGet(mdlId);
        Hu3DMotionTimeSet(mdlId, time < max ? time : max);
    } else {
        max = CharMotionMaxTimeGet(m->chr);
        CharMotionTimeSet(m->chr, time < max ? time : max);
    }
    if (mdlId < HU3D_MODEL_MAX && Hu3DData[mdlId].hsf != NULL &&
        Hu3DData[mdlId].hsf != (HSFDATA *)-1 && Hu3DData[mdlId].hsf->cenvNum != 0) {
        Hu3DMotionCalc(mdlId);
    }
}

void N64HmfMotionFlagSet(s16 mdlId, s32 mask, s32 val)
{
    N64ChrMdl *m = N64ChrMdlGet(mdlId);
    s32 flags;

    if (mdlId < 0) {
        return;
    }
    flags = (m != NULL) ? m->flags
        : (((Hu3DData[mdlId].motAttr & (HU3D_MOTATTR_PAUSE & ~HU3D_MOTATTR)) ? 1 : 0)
            | ((Hu3DData[mdlId].motAttr & (HU3D_MOTATTR_LOOP & ~HU3D_MOTATTR)) ? 2 : 0)
            | ((Hu3DData[mdlId].motAttr & (HU3D_MOTATTR_REV & ~HU3D_MOTATTR)) ? 4 : 0));
    flags = (flags & ~mask) | val;
    if (m != NULL) {
        m->flags = (u8)flags;
    }
    if (flags & 1) {
        s32 was_paused = ((Hu3DData[mdlId].motAttr & (HU3D_MOTATTR_PAUSE & ~HU3D_MOTATTR)) != 0);
        Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_PAUSE);
        if (Hu3DData[mdlId].motIdShift != -1) {
            Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_SHIFT_PAUSE);
        } else if (!was_paused) {
            Hu3DMotionCalc(mdlId);
        }
    } else {
        Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_PAUSE);
        if (Hu3DData[mdlId].motIdShift != -1) {
            Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_SHIFT_PAUSE);
        }
    }
    if (flags & 2) {
        Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_LOOP);
        if (Hu3DData[mdlId].motIdShift != -1) {
            Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_SHIFT_LOOP);
        }
    } else {
        Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_LOOP);
        if (Hu3DData[mdlId].motIdShift != -1) {
            Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_SHIFT_LOOP);
        }
    }
    if (flags & 4) {
        Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_REV);
        if (Hu3DData[mdlId].motIdShift != -1) {
            Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_SHIFT_REV);
        }
    } else {
        Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_REV);
        if (Hu3DData[mdlId].motIdShift != -1) {
            Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_SHIFT_REV);
        }
    }
}

s32 N64MotCacheCreate(s16 mdlId, s32 step)
{
    N64MotCache *c;

    if (mdlId < 0 || n64MotCacheNum >= N64_MOTCACHE_MAX) {
        return 0;
    }
    c = &n64MotCache[n64MotCacheNum++];
    c->mot = Hu3DData[mdlId].motId;
    c->step = (s16)(step > 0 ? step : 1);
    c->frames = (s16)(Hu3DMotionMaxTimeGet(mdlId) / n64HmfFrameScale) + 1;
    return n64MotCacheNum;
}

void N64MotCachePose(s16 mdlId, s32 handle, s16 frame)
{
    N64MotCache *c;

    if (mdlId < 0 || handle <= 0 || handle > n64MotCacheNum) {
        return;
    }
    c = &n64MotCache[handle - 1];
    if (frame >= c->frames) {
        frame = (s16)(c->frames - 1);
    }
    if (frame < 0) {
        frame = 0;
    }
    frame = (s16)((frame / c->step) * c->step);
    if (Hu3DData[mdlId].motId != c->mot) {
        Hu3DMotionSet(mdlId, c->mot);
    }
    Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_PAUSE);
    Hu3DMotionTimeSet(mdlId, n64HmfFrameScale * (float)frame);
}
