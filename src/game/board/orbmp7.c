/* Mario Party 7's orb engine on Mario Party 4's board, part 1: the effect objects and the orb-use scene.
 * Read from MP7 USA main.dol board/capmain.c and board/capsule.c (m2c output kept in
 * /mnt/project-files/mp7-orbs/decomp, function names as in MP7's symbols). Kyle 2026-12-11: every orb
 * must work, function and look exactly like MP7. Numbers, timings and layouts below are MP7's own. */

#include "game/board/orbmp7.h"
#include "game/board/item5.h"
#include "game/board/orb.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/roll.h"
#include "game/board/audio.h"
#include "game/audio.h"
#include "game/hsfman.h"
#include "game/sprite.h"
#include "game/data.h"
#include "game/chrman.h"
#include "game/memory.h"
#include "game/process.h"
#include "game/object.h"
#include "game/objsub.h"
#include "ext_math.h"
#include "string.h"
#include "game/frand.h"

extern u32 GlobalCounter;
extern s32 Mp7SndSeGet(s32 mp7Id);
extern s32 Mp7SndSeNumGet(void); /* v17z255 (audio.c) */

/* MP7 board sound effects: the MP7 orb sounds come from MP7's board sound group, loaded next to MP4's
   when the game plays with MP7 orbs (audio.c; Mp7SndSeGet maps MP7 ids). Silent until it is loaded. */
/* v17z255: an MP7 id the orb bank lacks is reported once (Kyle: the throw makes no sound) */
static void Orb7FXMissing(s32 mp7Id)
{
    static u16 told[32];
    static s32 toldNum;
    s32 i;

    for (i = 0; i < toldNum; i++) {
        if (told[i] == mp7Id) {
            return;
        }
    }
    if (toldNum < 32) {
        told[toldNum++] = mp7Id;
    }
    OSReport("orb sound 0x%x: not in the MP7 orb sound bank (bank loaded: %d sounds)\n", mp7Id, Mp7SndSeNumGet());
}

s32 Orb7FXPlay(s32 mp7Id)
{
    s32 se = Mp7SndSeGet(mp7Id);

    if (se < 0) {
        Orb7FXMissing(mp7Id);
        return -1;
    }
    return HuAudFXPlay(se);
}

s32 Orb7FXPlay3D(s32 mp7Id, Vec *pos)
{
    s32 se = Mp7SndSeGet(mp7Id);

    if (se < 0) {
        Orb7FXMissing(mp7Id);
        return -1;
    }
    return HuAudFXEmiterPlay(se, pos);
}

/* MP7 MBRandMod(0x10000000) * (1 / 2^28): a float in [0, 1) */
static float Orb7Rand(void)
{
    return (float)BoardRandMod(0x10000000) * 3.7252903e-9f;
}

/* ---- matrices (MP7 board/math.c MBMtxRot*Deg: the rotation is put in front, M = R * M) ---- */

void Orb7MtxRotXDeg(Mtx m, float deg)
{
    float s = sind(deg);
    float c = cosd(deg);
    s32 i;

    for (i = 0; i < 4; i++) {
        float r1 = m[1][i];
        float r2 = m[2][i];

        m[1][i] = c * r1 - s * r2;
        m[2][i] = s * r1 + c * r2;
    }
}

void Orb7MtxRotYDeg(Mtx m, float deg)
{
    float s = sind(deg);
    float c = cosd(deg);
    s32 i;

    for (i = 0; i < 4; i++) {
        float r0 = m[0][i];
        float r2 = m[2][i];

        m[0][i] = c * r0 + s * r2;
        m[2][i] = c * r2 - s * r0;
    }
}

void Orb7MtxRotZDeg(Mtx m, float deg)
{
    float s = sind(deg);
    float c = cosd(deg);
    s32 i;

    for (i = 0; i < 4; i++) {
        float r0 = m[0][i];
        float r1 = m[1][i];

        m[0][i] = c * r0 - s * r1;
        m[1][i] = s * r0 + c * r1;
    }
}

static void Orb7MtxTransCat(Mtx m, float x, float y, float z)
{
    m[0][3] += x;
    m[1][3] += y;
    m[2][3] += z;
}

/* capmain.c MBCapsuleAngleSumLerp: from 'from' toward 'to' the short way round, t of the way (0..360) */
static float Orb7AngleWrap(float a)
{
    if (a >= 360.0f) {
        a -= 360.0f;
    }
    else if (a < 0.0f) {
        a += 360.0f;
    }
    return a;
}

float Orb7AngleSumLerp(float t, float from, float to)
{
    float a = Orb7AngleWrap(from);
    float b = Orb7AngleWrap(to);
    float d = b - a;
    float step;
    float diff;
    float out;

    if (d <= -180.0f) {
        d += 360.0f;
    }
    else if (d >= 180.0f) {
        d -= 360.0f;
    }
    step = fabs(d * t);
    diff = 360.0f + (b - a);
    if (fabs(diff) >= 360.0f) {
        diff = fmod(diff, 360.0);
    }
    if (diff < 180.0f) {
        out = (diff <= step) ? diff : step;
    }
    else {
        out = ((360.0f - diff) <= step) ? -(360.0f - diff) : -step;
    }
    return Orb7AngleWrap(out + a);
}

void Orb7ColorLerp(GXColor *from, GXColor *to, GXColor *out, float t)
{
    out->r = (u8)(s32)(from->r + t * (to->r - from->r));
    out->g = (u8)(s32)(from->g + t * (to->g - from->g));
    out->b = (u8)(s32)(from->b + t * (to->b - from->b));
    out->a = (u8)(s32)(from->a + t * (to->a - from->a));
}

/* capmain.c capsuleEffColor (0x802765C8) */
static const GXColor orb7EffColor[7] = {
    { 0xFF, 0x7F, 0x7F, 0xFF }, { 0xFF, 0x7F, 0x40, 0xFF }, { 0xFF, 0xFF, 0x7F, 0xFF }, { 0x7F, 0xFF, 0x7F, 0xFF },
    { 0x7F, 0x7F, 0xFF, 0xFF }, { 0x40, 0x40, 0xFF, 0xFF }, { 0xFF, 0x7F, 0xFF, 0xFF },
};

void Orb7EffColorSet(GXColor *color, s32 no)
{
    if (no < 0) {
        no = -no;
    }
    *color = orb7EffColor[no % 7];
}

/* ---- the sprite particle model (capmain.c CapsuleEffCreate / CapsuleEffDraw / CapsuleEffUpdate) ----- */

typedef struct orb7_eff_part {
    /* 0x00 */ s16 active;
    /* 0x02 */ s16 mode;
    /* 0x04 */ s16 time;
    /* 0x06 */ s16 count;
    /* 0x08 */ Vec vel;
    /* 0x14 */ float f14;
    /* 0x18 */ float f18;
    /* 0x1C */ float f1C;
    /* 0x20 */ float f20;
    /* 0x24 */ float f24;
    /* 0x28 */ float f28;
    /* 0x2C */ float f2C;
    /* 0x30 */ float f30;
    /* 0x34 */ float f34;
    /* 0x38 */ float f38;
    /* 0x3C */ float f3C;
    /* 0x40 */ float scale;
    /* 0x44 */ Vec scaleV;
    /* 0x50 */ Vec rot;
    /* 0x5C */ Vec pos;
    /* 0x68 */ GXColor color;
    /* 0x6C */ GXColor color2;
    /* 0x70 */ s32 pat;
} ORB7EFFPART; /* 0x74, as MP7 */

typedef struct orb7_eff_data {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ u8 pad4[0x1C];
    /* 0x20 */ u8 blend;
    /* 0x21 */ u8 blend2;
    /* 0x22 */ u8 blendMode;
    /* 0x23 */ u8 attr;
    /* 0x24 */ s16 unk24;
    /* 0x26 */ s16 pad26;
    /* 0x28 */ s16 num;
    /* 0x2A */ s16 pad2A;
    /* 0x2C */ float unk2C;
    /* 0x30 */ u32 drawCount;
    /* 0x34 */ float unk34;
    /* 0x38 */ u32 dlSize;
    /* 0x3C */ ANIMDATA *anim;
    /* 0x40 */ ORB7EFFPART *part;
    /* 0x44 */ Vec *vtx;
    /* 0x48 */ Vec *vtx2;
    /* 0x4C */ float *st;
    /* 0x50 */ void *dl;
    /* 0x54 */ void (*hook)(HU3DMODEL *model, struct orb7_eff_data *data, Mtx mtx);
    /* 0x58 */ float *stTbl;
    /* 0x5C */ Vec *basePos;
    /* 0x60 */ s32 stNum;
    /* 0x64 */ s32 bmp;
    /* 0x68 */ HU3DMODEL *link;
} ORB7EFFDATA; /* 0x6C */

#define ORB7_EFF_NOTEX 0x02     /* every quad shows the whole picture */
#define ORB7_EFF_STSET 0x20     /* (with NOTEX) the ST list is filled */
#define ORB7_EFF_NOZ 0x01
#define ORB7_EFF_SCREEN 0x04    /* not turned to face the camera */
#define ORB7_EFF_ROT3 0x08      /* turned on all three axes */
#define ORB7_EFF_SCALE3 0x10    /* scaled on each axis, turned on all three */
#define ORB7_EFF_DOUBLE 0x80    /* a second, 0.75 size pass (CapsuleEffVertexCreate) */

static const float orb7STQuarter[4][2] = { { 0.0f, 0.0f }, { 0.25f, 0.0f }, { 0.25f, 0.25f }, { 0.0f, 0.25f } };
static const float orb7ST[4][2] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
static const Vec orb7BasePos[4] = { { -0.5f, 0.5f, 0.0f }, { 0.5f, 0.5f, 0.0f }, { 0.5f, -0.5f, 0.0f }, { -0.5f, -0.5f, 0.0f } };

static void Orb7EffDraw(HU3DMODEL *model, Mtx mtx);

static void Orb7EffUpdate(ORB7EFFDATA *data, Vec *out, Mtx camInv, float size)
{
    Vec base[4];
    Vec v[4];
    Mtx m;
    ORB7EFFPART *part = data->part;
    s32 i;
    s32 k;

    for (k = 0; k < 4; k++) {
        base[k] = (data->basePos == NULL) ? orb7BasePos[k] : data->basePos[k];
        PSVECScale(&base[k], &base[k], size);
    }
    for (i = 0; i < data->num; i++, part++, out += 4) {
        if (part->active == 0) {
            for (k = 0; k < 4; k++) {
                out[k].x = out[k].y = out[k].z = 0.0f;
            }
            continue;
        }
        if (data->attr & ORB7_EFF_SCALE3) {
            for (k = 0; k < 4; k++) {
                v[k].x = base[k].x * part->scaleV.x;
                v[k].y = base[k].y * part->scaleV.y;
                v[k].z = base[k].z * part->scaleV.z;
                PSVECScale(&v[k], &v[k], part->scale);
            }
            mtxRot(m, part->rot.x, part->rot.y, part->rot.z);
            PSMTXConcat(camInv, m, m);
        }
        else if (data->attr & ORB7_EFF_ROT3) {
            for (k = 0; k < 4; k++) {
                PSVECScale(&base[k], &v[k], part->scale);
            }
            mtxRot(m, part->rot.x, part->rot.y, part->rot.z);
            PSMTXConcat(camInv, m, m);
        }
        else {
            for (k = 0; k < 4; k++) {
                PSVECScale(&base[k], &v[k], part->scale);
            }
            if (part->rot.z == 0.0f) {
                PSMTXCopy(camInv, m);
            }
            else {
                /* MP7 passes the degrees straight to PSMTXRotRad (CapsuleEffUpdate) */
                PSMTXRotRad(m, 'Z', part->rot.z);
                PSMTXConcat(camInv, m, m);
            }
        }
        m[0][3] = part->pos.x;
        m[1][3] = part->pos.y;
        m[2][3] = part->pos.z;
        PSMTXMultVecArray(m, v, out, 4);
    }
}

static s16 Orb7EffCreate(ANIMDATA *anim, s16 num)
{
    HU3DMODEL *model;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    float *st;
    void *dlBuf;
    s16 mdl;
    s16 i;

    mdl = Hu3DHookFuncCreate(Orb7EffDraw);
    Hu3DModelCameraSet(mdl, 1);
    model = &Hu3DData[mdl];
    data = HuMemDirectMallocNum(HEAP_MODEL, sizeof(ORB7EFFDATA), model->mallocNo);
    model->hookData = data;
    memset(data, 0, sizeof(ORB7EFFDATA));
    data->anim = anim;
    HuSprAnimLock(anim);
    data->num = num;
    data->stNum = 16;
    data->part = part = HuMemDirectMallocNum(HEAP_MODEL, num * sizeof(ORB7EFFPART), model->mallocNo);
    memset(part, 0, num * sizeof(ORB7EFFPART));
    for (i = 0; i < num; i++, part++) {
        part->scale = 0.0f;
        part->scaleV.x = part->scaleV.y = part->scaleV.z = 1.0f;
        part->f3C = 1.0f;
        part->color.r = part->color.g = part->color.b = part->color.a = 0xFF;
    }
    data->vtx = HuMemDirectMallocNum(HEAP_MODEL, num * 4 * sizeof(Vec), model->mallocNo);
    memset(data->vtx, 0, num * 4 * sizeof(Vec));
    data->st = st = HuMemDirectMallocNum(HEAP_MODEL, num * 8 * sizeof(float), model->mallocNo);
    for (i = 0; i < num; i++, st += 8) {
        st[0] = 0.0f; st[1] = 0.0f; st[2] = 1.0f; st[3] = 0.0f;
        st[4] = 1.0f; st[5] = 1.0f; st[6] = 0.0f; st[7] = 1.0f;
    }
    dlBuf = HuMemDirectMallocNum(HEAP_MODEL, 0x10000, model->mallocNo);
    DCFlushRange(dlBuf, 0x10000);
    GXBeginDisplayList(dlBuf, 0x10000);
    GXBegin(GX_QUADS, GX_VTXFMT0, num * 4);
    for (i = 0; i < num; i++) {
        GXPosition1x16(i * 4);
        GXColor1x16(i);
        GXTexCoord1x16(i * 4);
        GXPosition1x16(i * 4 + 1);
        GXColor1x16(i);
        GXTexCoord1x16(i * 4 + 1);
        GXPosition1x16(i * 4 + 2);
        GXColor1x16(i);
        GXTexCoord1x16(i * 4 + 2);
        GXPosition1x16(i * 4 + 3);
        GXColor1x16(i);
        GXTexCoord1x16(i * 4 + 3);
    }
    data->dlSize = GXEndDisplayList();
    data->dl = HuMemDirectMallocNum(HEAP_MODEL, data->dlSize, model->mallocNo);
    memcpy(data->dl, dlBuf, data->dlSize);
    DCFlushRange(data->dl, data->dlSize);
    HuMemDirectFree(dlBuf);
    return mdl;
}

static void Orb7EffGridSet(s16 mdl, s32 w, s32 h, s32 flip)
{
    HU3DMODEL *model = &Hu3DData[mdl];
    ORB7EFFDATA *data = model->hookData;
    float *st;
    float sw;
    float sh;
    s32 x;
    s32 y;

    if (w < 1) {
        w = 1;
    }
    if (h < 1) {
        h = 1;
    }
    sw = 1.0f / w;
    sh = 1.0f / h;
    data->stNum = w * h;
    data->stTbl = st = HuMemDirectMallocNum(HEAP_MODEL, w * h * 8 * sizeof(float), model->mallocNo);
    memset(st, 0, w * h * 8 * sizeof(float));
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++, st += 8) {
            if (flip) {
                st[0] = y * sw; st[1] = x * sh; st[2] = (y + 1) * sw; st[3] = x * sh;
                st[4] = (y + 1) * sw; st[5] = (x + 1) * sh; st[6] = y * sw; st[7] = (x + 1) * sh;
            }
            else {
                st[0] = x * sw; st[1] = y * sh; st[2] = (x + 1) * sw; st[3] = y * sh;
                st[4] = (x + 1) * sw; st[5] = (y + 1) * sh; st[6] = x * sw; st[7] = (y + 1) * sh;
            }
        }
    }
}

static void Orb7EffVertexCreate(s16 mdl)
{
    HU3DMODEL *model = &Hu3DData[mdl];
    ORB7EFFDATA *data = model->hookData;

    data->vtx2 = HuMemDirectMallocNum(HEAP_MODEL, data->num * 4 * sizeof(Vec), model->mallocNo);
    memset(data->vtx2, 0, data->num * 4 * sizeof(Vec));
    data->attr |= ORB7_EFF_DOUBLE;
    data->blend = 0;
    data->blend2 = 1;
}

static void Orb7EffBlendSet(u8 blend)
{
    switch (blend) {
        case 0:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
            break;
        case 1:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
            break;
        case 2:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVSRCALPHA, GX_LO_NOOP);
            break;
    }
}

static void Orb7EffDraw(HU3DMODEL *model, Mtx mtx)
{
    ORB7EFFDATA *data = model->hookData;
    ORB7EFFPART *part;
    float *st;
    Mtx inv;
    ROMtx camInv;
    s32 fmt;
    s16 i;
    s16 k;

    if (data->drawCount == GlobalCounter && shadowModelDrawF == 0) {
        return;
    }
    if (data->link != NULL && data->link != model) {
        Orb7EffDraw(data->link, mtx);
    }
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    if (shadowModelDrawF != 0) {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ONE, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    }
    else {
        fmt = data->anim->bmp->dataFmt & 0xF;
        if (fmt == 7 || fmt == 8) {
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_ZERO);
        }
        else {
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
        }
        if (data->attr & ORB7_EFF_NOZ) {
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        }
        else if (model->attr & 2) {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        }
        else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
    }
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    HuSprTexLoad(data->anim, data->bmp, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    Orb7EffBlendSet(data->blend);
    if (data->attr & 0x40) {
        GXSetCullMode(GX_CULL_NONE);
    }
    else {
        GXSetCullMode(GX_CULL_BACK);
    }
    if (HmfInverseMtxF3X3(mtx, inv) == 0) {
        PSMTXIdentity(inv);
    }
    PSMTXReorder(inv, camInv);
    if (data->hook != NULL) {
        data->hook(model, data, mtx);
    }
    if (data->attr & ORB7_EFF_SCREEN) {
        PSMTXIdentity(inv);
    }
    /* MP7 hands the 3x3 inverse (not the reordered copy) to CapsuleEffUpdate */
    Orb7EffUpdate(data, data->vtx, inv, 1.0f);
    part = data->part;
    st = data->st;
    if (!(data->attr & ORB7_EFF_NOTEX)) {
        if (data->stTbl == NULL) {
            for (i = 0; i < data->num; i++, part++) {
                for (k = 0; k < 4; k++, st += 2) {
                    st[0] = 0.25f * (part->pat & 3) + orb7STQuarter[k][0];
                    st[1] = 0.25f * ((part->pat >> 2) & 3) + orb7STQuarter[k][1];
                }
            }
        }
        else {
            for (i = 0; i < data->num; i++, part++) {
                for (k = 0; k < 4; k++, st += 2) {
                    st[0] = data->stTbl[(k + part->pat * 4) * 2];
                    st[1] = data->stTbl[(k + part->pat * 4) * 2 + 1];
                }
            }
        }
    }
    else if (!(data->attr & ORB7_EFF_STSET)) {
        for (i = 0; i < data->num; i++) {
            for (k = 0; k < 4; k++, st += 2) {
                st[0] = orb7ST[k][0];
                st[1] = orb7ST[k][1];
            }
        }
        data->attr |= ORB7_EFF_STSET;
    }
    if (data->attr & ORB7_EFF_DOUBLE) {
        Orb7EffUpdate(data, data->vtx2, inv, 0.75f);
        DCFlushRangeNoSync(data->vtx2, data->num * 4 * sizeof(Vec));
    }
    DCFlushRangeNoSync(data->vtx, data->num * 4 * sizeof(Vec));
    DCFlushRangeNoSync(data->st, data->num * 8 * sizeof(float));
    DCFlushRangeNoSync(data->part, data->num * sizeof(ORB7EFFPART));
    PPCSync();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSETARRAY(GX_VA_POS, data->vtx, data->num * 4 * sizeof(Vec), sizeof(Vec), TRUE);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSETARRAY(GX_VA_CLR0, &data->part->color, data->num * sizeof(ORB7EFFPART), sizeof(ORB7EFFPART), TRUE);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSETARRAY(GX_VA_TEX0, data->st, data->num * 8 * sizeof(float), 8, TRUE);
    GXCallDisplayList(data->dl, data->dlSize);
    if (data->attr & ORB7_EFF_DOUBLE) {
        Orb7EffBlendSet(data->blend2);
        GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSETARRAY(GX_VA_POS, data->vtx2, data->num * 4 * sizeof(Vec), sizeof(Vec), TRUE);
        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSETARRAY(GX_VA_CLR0, &data->part->color2, data->num * sizeof(ORB7EFFPART), sizeof(ORB7EFFPART), TRUE);
        GXCallDisplayList(data->dl, data->dlSize);
    }
}

static ORB7EFFDATA *Orb7EffDataGet(s16 mdl)
{
    return Hu3DData[mdl].hookData;
}

/* audit 12-11: HuSprAnimKill(NULL) would crash (a picture that could not be read) */
static void Orb7AnimKill(ANIMDATA *anim)
{
    if (anim != NULL) {
        HuSprAnimKill(anim);
    }
}

static ANIMDATA *Orb7AnimRead(s32 file)
{
    void *raw;

    if (Orb6On() && file >= 0x2A && file <= 0x3D) {
        /* v17z316: under the Mario Party 6 items rule data/orb6.bin is MP6's capsule.bin, whose effect pictures
           sit 4 files earlier than MP7's (MP6 mbev_CapEffGlowCreate 0x29 = MP7 0x2D, MasuHit 0x39 = MP7 Shoot 0x3D,
           Explode 0x2F = 0x33, Exhaust 0x2E = 0x32, Fire/Snow 0x35 = 0x39) */
        file -= 4;
    }
    raw = HuDataReadNum(OrbDataNum(file), HU_MEMNUM_OVL);

    return (raw != NULL) ? HuSprAnimRead(raw) : NULL;
}

/* ---- glow (capmain.c MBCapsuleGlowEff*): soft sparks that drift, fade and turn ---- */

typedef struct orb7_glow_work {
    s16 mdl;
    s16 pad;
    s32 num;     /* sparks alive */
    s32 slot;
    ANIMDATA *anim;
} ORB7GLOWWORK;

#define ORB7_EFF_SLOTS 8
static ORB7EFF *orb7GlowObj[ORB7_EFF_SLOTS];
#define ORB7_EFF_DEAD ((ORB7EFF *)-1)

static s32 Orb7SlotFind(ORB7EFF **list, ORB7EFF *obj)
{
    s32 i;

    for (i = 0; i < ORB7_EFF_SLOTS; i++) {
        if (list[i] == obj) {
            return i;
        }
    }
    return -1;
}

static void Orb7GlowEffUpdate(OMOBJ *obj)
{
    ORB7GLOWWORK *work = obj->data;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;

    if (BoardIsKill() || orb7GlowObj[work->slot] == ORB7_EFF_DEAD) {
        Hu3DModelKill(work->mdl);
        work->mdl = -1;
        Orb7AnimKill(work->anim);
        work->anim = NULL;
        orb7GlowObj[work->slot] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (work->num <= 0) {
        Hu3DModelAttrSet(work->mdl, HU3D_ATTR_DISPOFF);
        return;
    }
    Hu3DModelAttrReset(work->mdl, HU3D_ATTR_DISPOFF);
    data = Orb7EffDataGet(work->mdl);
    part = data->part;
    data->unk24 = 0;
    for (i = 0; i < data->num; i++, part++) {
        if (part->active == 0) {
            continue;
        }
        part->pos.x += part->vel.x;
        part->pos.y += part->vel.y;
        part->pos.z += part->vel.z;
        if (part->f24 != 0.0f) {
            part->vel.y -= part->f24;
        }
        switch (part->mode) {
            case 0:
                part->scale = part->f14 * part->f18;
                break;
            case 1: {
                float peak = part->time / 100.0f;

                if (part->f18 > peak) {
                    part->scale = part->f14 * cosd(90.0f * ((1.0f / (1.0f - peak)) * (part->f18 - peak)));
                }
                else {
                    part->scale = part->f14 * sind(90.0f * (part->f18 * (1.0f / peak)));
                }
                break;
            }
            case 2:
                part->count++;
                part->pos.x += 10.0f * (part->f18 * sind(360.0f * ((float)part->count / part->time)));
                break;
            case 3:
                part->count++;
                part->pos.x += 10.0f * (part->f18 * sind(180.0f + 360.0f * ((float)part->count / part->time)));
                break;
        }
        part->f18 -= part->f1C;
        part->rot.z += part->f28;
        if (part->f18 <= 0.0f) {
            part->active = 0;
            part->pat = 0;
            part->mode = 0;
            part->scale = 0.0f;
            work->num--;
        }
    }
}

static ORB7EFF *Orb7GlowCreateFile(s32 file, BOOL twoPass)
{
    ORB7EFF *obj;
    ORB7GLOWWORK *work;
    ORB7EFFDATA *data;
    s32 slot = Orb7SlotFind(orb7GlowObj, NULL);

    if (slot < 0) {
        return NULL;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7GlowEffUpdate);
    orb7GlowObj[slot] = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7GLOWWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(ORB7GLOWWORK));
    work->anim = Orb7AnimRead(file);
    work->mdl = Orb7EffCreate(work->anim, 0x200);
    Hu3DModelLayerSet(work->mdl, 5);
    work->num = 0;
    work->slot = slot;
    data = Orb7EffDataGet(work->mdl);
    data->blend = 1;
    data->attr = ORB7_EFF_NOTEX;
    if (twoPass) {
        Orb7EffVertexCreate(work->mdl);
    }
    return obj;
}

ORB7EFF *Orb7GlowEffCreate(void)
{
    return Orb7GlowCreateFile(0x2D, FALSE);
}

ORB7EFF *Orb7GlowFireEffCreate(void)
{
    return Orb7GlowCreateFile(0x39, FALSE);
}

ORB7EFF *Orb7GlowEffCreate2(void)
{
    return Orb7GlowCreateFile(0x2D, TRUE);
}

void Orb7GlowEffKill(ORB7EFF *obj)
{
    s32 slot;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    slot = Orb7SlotFind(orb7GlowObj, obj);

    if (slot >= 0) {
        orb7GlowObj[slot] = ORB7_EFF_DEAD;
    }
}

s32 Orb7GlowEffDispGet(ORB7EFF *obj)
{
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return 0;
    }
    return ((ORB7GLOWWORK *)obj->data)->num;
}

void Orb7GlowEffPatSet(ORB7EFF *obj, u8 pat)
{
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    Orb7EffDataGet(((ORB7GLOWWORK *)obj->data)->mdl)->blend = pat;
}

/* ---- v17z316: MP6 electric bolts (capevent.s mbev_CapEffElectric*): 8 effects, each a capsule.bin 0x37 sprite
   model of 192 quads (4 x 1 grid, added, layer 5, world-turned, no Z) = 32 bolts of 6 segments. Every 'interval'
   frames a bolt's end jumps up to 125 about its point (a model's position + offset when one is set: the whole
   bolt moves with it), the segments are handed on (MP6 copies them upward one by one, so all five take the old
   first one) and segment 0 spans the last two ends: midpoint, turned along them, as long as they are apart, a
   random pattern. After 'count' jumps the bolt is gone. Colours: ev_CapEffElectricColor at random. */
#define ORB6_ELEC_BOLTS 32
#define ORB6_ELEC_SEG 6

typedef struct {
    s32 no;
    s32 count;
    s32 countMax;
    s32 time;
    s32 interval;
    Vec base;
    Vec cur;
    Vec prev;
    s16 mdl;
    Vec ofs;
} ORB6ELECBOLT;

typedef struct {
    s16 mdl;
    s32 num;
    s32 slot;
    ANIMDATA *anim;
    ORB6ELECBOLT bolt[ORB6_ELEC_BOLTS];
} ORB6ELECWORK;

static ORB7EFF *orb6ElecObj[ORB7_EFF_SLOTS];
static const GXColor orb6ElecColor[4] = { { 0xC0, 0xC0, 0xFF, 0xFF }, { 0xA4, 0xC0, 0xFF, 0xFF }, { 0xC0, 0xFF, 0xFF, 0xFF },
    { 0xC0, 0xA4, 0xFF, 0xFF } };

static void Orb6ElectricEffUpdate(OMOBJ *obj)
{
    ORB6ELECWORK *work = obj->data;
    ORB6ELECBOLT *b;
    ORB7EFFPART *part;
    Vec p;
    Vec d;
    float len;
    s32 i;
    s32 k;

    if (BoardIsKill() || orb6ElecObj[work->slot] == ORB7_EFF_DEAD) {
        Hu3DModelKill(work->mdl);
        Orb7AnimKill(work->anim);
        orb6ElecObj[work->slot] = NULL;
        HuMemDirectFree(work);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    part = Orb7EffDataGet(work->mdl)->part;
    for (i = 0, b = work->bolt; i < ORB6_ELEC_BOLTS; i++, b++, part += ORB6_ELEC_SEG) {
        if (b->no < 0 || ++b->time < b->interval) {
            continue;
        }
        b->time = 0;
        if (b->mdl < 0) {
            p = b->base;
        }
        else {
            BoardModelPosGet(b->mdl, &p);
            VECAdd(&p, &b->ofs, &p);
            VECSubtract(&p, &b->prev, &d);
            for (k = 0; k < ORB6_ELEC_SEG; k++) {
                VECAdd(&part[k].pos, &d, &part[k].pos);
            }
        }
        p.x += 2.5f * (100.0f * (-0.5f + Orb7Rand())); /* mbRand */
        p.y += 2.5f * (100.0f * (-0.5f + Orb7Rand()));
        p.z += 2.5f * (100.0f * (-0.5f + Orb7Rand()));
        b->prev = b->cur;
        b->cur = p;
        for (k = 0; k < ORB6_ELEC_SEG - 1; k++) {
            part[k + 1] = part[k];
        }
        VECSubtract(&b->cur, &b->prev, &d);
        VECScale(&d, &d, 0.5f);
        VECAdd(&b->prev, &d, &part[0].pos);
        VECSubtract(&b->cur, &b->prev, &d);
        len = sqrtf(d.x * d.x + d.z * d.z);
        part[0].rot.x = 180.0 * (atan2(-d.y, len) / M_PI);
        part[0].rot.y = 90.0 + 180.0 * (atan2(d.x, d.z) / M_PI);
        part[0].rot.z = 0.0f;
        part[0].pat = BoardRandMod(4);
        len = VECMag(&d);
        if (len <= 0.0f) {
            len = 0.01f;
        }
        part[0].scale = len;
        if (++b->count >= b->countMax) {
            b->no = -1;
            for (k = 0; k < ORB6_ELEC_SEG; k++) {
                part[k].scale = 0.0f;
            }
            work->num--;
        }
    }
}

ORB7EFF *Orb6ElectricEffCreate(void)
{
    ORB7EFF *obj;
    ORB6ELECWORK *work;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 slot = Orb7SlotFind(orb6ElecObj, NULL);
    s32 i;

    if (slot < 0) {
        return NULL;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6ElectricEffUpdate);
    orb6ElecObj[slot] = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6ELECWORK), HU_MEMNUM_OVL);
    memset(work, 0, sizeof(ORB6ELECWORK));
    obj->data = work;
    work->slot = slot;
    work->anim = Orb7AnimRead(0x3B); /* MP6 capsule.bin 0x37 */
    work->mdl = Orb7EffCreate(work->anim, ORB6_ELEC_BOLTS * ORB6_ELEC_SEG);
    Orb7EffGridSet(work->mdl, 4, 1, 0);
    Hu3DModelLayerSet(work->mdl, 5);
    data = Orb7EffDataGet(work->mdl);
    data->attr = 0x40 | ORB7_EFF_SCALE3 | ORB7_EFF_ROT3 | ORB7_EFF_SCREEN | ORB7_EFF_NOZ; /* MP6 0x5D */
    data->blend = 1;
    for (i = 0, part = data->part; i < data->num; i++, part++) {
        part->active = 1; /* MP6 draws every quad; empty ones have scale 0 */
    }
    for (i = 0; i < ORB6_ELEC_BOLTS; i++) {
        work->bolt[i].no = -1;
    }
    return obj;
}

/* mbev_CapEffElectricAdd(eff, pos, count, interval): the bolt's number, -1 when all are busy */
s32 Orb6ElectricEffAdd(ORB7EFF *obj, Vec *pos, s32 count, s32 interval)
{
    ORB6ELECWORK *work;
    ORB6ELECBOLT *b;
    ORB7EFFPART *part;
    s32 i;
    s32 k;

    if (obj == NULL || obj == ORB7_EFF_DEAD) {
        return -1;
    }
    work = obj->data;
    part = Orb7EffDataGet(work->mdl)->part;
    for (i = 0, b = work->bolt; i < ORB6_ELEC_BOLTS; i++, b++, part += ORB6_ELEC_SEG) {
        if (b->no < 0) {
            break;
        }
    }
    if (i >= ORB6_ELEC_BOLTS) {
        return -1;
    }
    part[0].pos = *pos;
    part[0].rot.x = part[0].rot.y = part[0].rot.z = 0.0f;
    part[0].pat = BoardRandMod(4);
    part[0].scale = 0.0f;
    part[0].color = orb6ElecColor[BoardRandMod(4)];
    for (k = 0; k < ORB6_ELEC_SEG; k++) {
        part[k].scale = 0.0f;
    }
    b->no = i;
    b->base = b->cur = b->prev = *pos;
    b->count = 0;
    b->countMax = count;
    b->time = 0;
    b->interval = interval;
    b->mdl = -1;
    work->num++;
    return i;
}

/* mbev_CapEffElectricModelSet(eff, model, bolt, ofs): the bolt rides on a board model */
void Orb6ElectricEffModelSet(ORB7EFF *obj, s16 mdl, s32 no, Vec *ofs)
{
    ORB6ELECWORK *work;

    if (obj == NULL || obj == ORB7_EFF_DEAD || no < 0 || no >= ORB6_ELEC_BOLTS) {
        return;
    }
    work = obj->data;
    work->bolt[no].mdl = mdl;
    if (ofs != NULL) {
        work->bolt[no].ofs = *ofs;
    }
    else {
        work->bolt[no].ofs.x = work->bolt[no].ofs.y = work->bolt[no].ofs.z = 0.0f;
    }
}

void Orb6ElectricEffKill(ORB7EFF *obj)
{
    s32 slot;

    if (obj == NULL || obj == ORB7_EFF_DEAD) {
        return;
    }
    slot = Orb7SlotFind(orb6ElecObj, obj);
    if (slot >= 0) {
        orb6ElecObj[slot] = ORB7_EFF_DEAD;
    }
}

void Orb7GlowEffBlendModeSet(ORB7EFF *obj, u8 mode)
{
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    Orb7EffDataGet(((ORB7GLOWWORK *)obj->data)->mdl)->blendMode = mode;
}

void Orb7GlowEffAnimSet2(ORB7EFF *obj, s32 file, s32 w, s32 h)
{
    ORB7GLOWWORK *work;
    ORB7EFFDATA *data;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    work = obj->data;
    data = Orb7EffDataGet(work->mdl);

    Orb7AnimKill(work->anim);
    work->anim = data->anim = Orb7AnimRead(file);
    if (w > 1 || h > 1) {
        Orb7EffGridSet(work->mdl, w, h, 0);
        if (data->attr & ORB7_EFF_NOTEX) {
            data->attr &= ~(ORB7_EFF_NOTEX | ORB7_EFF_STSET);
        }
    }
}

s32 Orb7GlowEffAdd(ORB7EFF *obj, Vec *pos, Vec *vel, s32 life, GXColor *color, float scale, float rotSpeed, float gravity)
{
    ORB7GLOWWORK *work;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return -1;
    }
    work = obj->data;
    data = Orb7EffDataGet(work->mdl);
    part = data->part;

    for (i = 0; i < data->num; i++, part++) {
        if (part->active == 0) {
            break;
        }
    }
    if (i >= data->num) {
        return -1;
    }
    part->active = 1;
    part->time = 0;
    part->mode = 0;
    part->pos = *pos;
    part->vel = *vel;
    part->f14 = scale;
    part->f18 = 1.0f;
    part->f1C = (life > 1) ? 1.0f / life : 1.0f;
    part->f24 = gravity;
    part->f28 = rotSpeed;
    part->scale = scale;
    part->color = *color;
    part->rot.z = 360.0f * Orb7Rand();
    part->pat = 0;
    part->color2 = part->color;
    work->num++;
    return i;
}

void Orb7GlowEffColorSet(ORB7EFF *obj, s32 no, GXColor *color)
{
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    Orb7EffDataGet(((ORB7GLOWWORK *)obj->data)->mdl)->part[no].color2 = *color;
}

void Orb7GlowEffSzeSet(ORB7EFF *obj, s32 no, s32 pat)
{
    ORB7EFFDATA *data;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    data = Orb7EffDataGet(((ORB7GLOWWORK *)obj->data)->mdl);

    data->part[no].pat = (pat >= 0) ? pat : BoardRandMod(data->stNum);
}

/* ---- star streaks (capmain.c MBCapsuleStarEff*): coloured ribbons that sweep round the orb ---- */

typedef struct orb7_star {
    /* 0x000 */ s32 no;
    /* 0x004 */ s32 active;
    /* 0x008 */ s32 frame;
    /* 0x00C */ s32 time;
    /* 0x010 */ float scaleMax;
    /* 0x014 */ float scale;
    /* 0x018 */ Vec pos;
    /* 0x024 */ Vec rotStart;
    /* 0x030 */ Vec rotEnd;
    /* 0x03C */ Vec rot;
    /* 0x048 */ Vec vtx[12];
    /* 0x0D8 */ GXColor color[12];
    /* 0x108 */ Vec vtx2[12];
    /* 0x198 */ GXColor color2[12];
    /* 0x1C8 */ u8 pad[0x18];
} ORB7STAR; /* 0x1E0 */

#define ORB7_STAR_MAX 0x80

typedef struct orb7_star_work {
    /* 0x00 */ s16 mdl;
    /* 0x04 */ s32 slot;
    /* 0x08 */ float alpha;
    /* 0x0C */ void *dl;
    /* 0x10 */ u32 dlSize;
    /* 0x14 */ ORB7STAR *star;
} ORB7STARWORK;

static ORB7EFF *orb7StarObj[ORB7_EFF_SLOTS];

static void Orb7StarEffUpdate(OMOBJ *obj)
{
    ORB7STARWORK *work = obj->data;
    ORB7STAR *star = work->star;
    float t;
    s32 i;
    s32 k;

    if (BoardIsKill() || orb7StarObj[work->slot] == ORB7_EFF_DEAD) {
        Hu3DModelKill(work->mdl);
        orb7StarObj[work->slot] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    for (i = 0; i < ORB7_STAR_MAX; i++, star++) {
        if (star->active == 0) {
            continue;
        }
        star->frame++;
        t = (float)star->frame / star->time;
        if (t >= 1.0f) {
            star->active = 0;
            continue;
        }
        star->scale = star->scaleMax * sind(180.0f * t);
        star->rot.x = Orb7AngleSumLerp(t, star->rotStart.x, star->rotEnd.x);
        star->rot.y = Orb7AngleSumLerp(t, star->rotStart.y, star->rotEnd.y);
        star->rot.z = Orb7AngleSumLerp(t, star->rotStart.z, star->rotEnd.z);
        for (k = 0; k < 6; k++) {
            Orb7ColorLerp(&star->color[k], &star->color[k + 6], &star->color2[k], t);
            star->color2[k].a = (u8)(s32)(star->color[k].a * work->alpha);
        }
    }
    DCFlushRangeNoSync(work->star, sizeof(ORB7STAR) * ORB7_STAR_MAX);
}

static void Orb7StarEffDraw(HU3DMODEL *model, Mtx mtx)
{
    ORB7STARWORK *work = model->hookData;
    ORB7STAR *star;
    Mtx m;
    s32 pass;
    s32 i;

    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    GXSetNumChans(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    for (pass = 0; pass < 2; pass++) {
        /* first a wide soft pass, then the bright core added on top */
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, (pass == 0) ? GX_BL_INVSRCALPHA : GX_BL_ONE, GX_LO_NOOP);
        star = work->star;
        for (i = 0; i < ORB7_STAR_MAX; i++, star++) {
            if (star->active == 0) {
                continue;
            }
            PSMTXIdentity(m);
            if (pass == 0) {
                m[0][0] = 1.3f * (1.0f - star->scale);
                m[1][1] = 1.2f * star->scale;
                m[2][2] = 1.2f * star->scale;
            }
            else {
                m[0][0] = 1.0f - star->scale;
                m[1][1] = star->scale;
                m[2][2] = star->scale;
            }
            Orb7MtxRotXDeg(m, star->rot.x);
            Orb7MtxRotYDeg(m, star->rot.y);
            Orb7MtxRotZDeg(m, star->rot.z);
            Orb7MtxTransCat(m, star->pos.x, star->pos.y, star->pos.z);
            PSMTXConcat(mtx, m, m);
            GXLoadPosMtxImm(m, GX_PNMTX0);
            GXSETARRAY(GX_VA_POS, star->vtx2, sizeof(star->vtx2), sizeof(Vec), TRUE);
            GXSETARRAY(GX_VA_CLR0, star->color2, sizeof(star->color2), sizeof(GXColor), TRUE);
            GXCallDisplayList(work->dl, work->dlSize);
        }
    }
}

ORB7EFF *Orb7StarEffCreate(float base, float spread)
{
    ORB7EFF *obj;
    ORB7STARWORK *work;
    HU3DMODEL *model;
    ORB7STAR *star;
    void *dlBuf;
    s32 slot = Orb7SlotFind(orb7StarObj, NULL);
    s32 i;
    s32 k;

    if (slot < 0) {
        return NULL;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7StarEffUpdate);
    orb7StarObj[slot] = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7STARWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(ORB7STARWORK));
    work->slot = slot;
    work->alpha = 1.0f;
    work->mdl = Hu3DHookFuncCreate(Orb7StarEffDraw);
    Hu3DModelCameraSet(work->mdl, 1);
    Hu3DModelLayerSet(work->mdl, 5);
    model = &Hu3DData[work->mdl];
    model->hookData = work;
    work->star = star = HuMemDirectMallocNum(HEAP_MODEL, sizeof(ORB7STAR) * ORB7_STAR_MAX, model->mallocNo);
    memset(star, 0, sizeof(ORB7STAR) * ORB7_STAR_MAX);
    for (i = 0; i < ORB7_STAR_MAX; i++, star++) {
        star->no = i;
        star->scaleMax = 1.0f;
        for (k = 0; k < 12; k += 2) {
            float t = (k / 2) / 5.0f;

            star->vtx[k].x = -0.05f - spread * t;
            star->vtx[k].y = base + t;
            star->vtx[k].z = 0.0f;
            star->vtx[k + 1].x = 0.05f + spread * t;
            star->vtx[k + 1].y = base + t;
            star->vtx[k + 1].z = 0.0f;
            star->vtx2[k] = star->vtx[k];
            star->vtx2[k + 1] = star->vtx[k + 1];
        }
        for (k = 0; k < 12; k++) {
            Orb7EffColorSet(&star->color[k], BoardRandMod(0x8000));
            star->color[k].a = (u8)(s32)((127.0f + 64.0f * Orb7Rand()) * sind(180.0f * (k / 5.0f)));
        }
    }
    DCFlushRangeNoSync(work->star, sizeof(ORB7STAR) * ORB7_STAR_MAX);
    dlBuf = HuMemDirectMallocNum(HEAP_MODEL, 0x10000, model->mallocNo);
    DCFlushRange(dlBuf, 0x10000);
    GXBeginDisplayList(dlBuf, 0x10000);
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 12);
    for (i = 0; i < 6; i++) {
        GXPosition1x16(i * 2);
        GXColor1x16(i);
        GXPosition1x16(i * 2 + 1);
        GXColor1x16(i);
    }
    work->dlSize = GXEndDisplayList();
    work->dl = HuMemDirectMallocNum(HEAP_MODEL, work->dlSize, model->mallocNo);
    memcpy(work->dl, dlBuf, work->dlSize);
    DCFlushRange(work->dl, work->dlSize);
    HuMemDirectFree(dlBuf);
    return obj;
}

void Orb7StarEffKill(ORB7EFF *obj)
{
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    if (obj != NULL) {
        orb7StarObj[((ORB7STARWORK *)obj->data)->slot] = ORB7_EFF_DEAD;
    }
}

s32 Orb7StarEffAdd(ORB7EFF *obj, Vec *pos, Vec *rotStart, Vec *rotEnd, s32 time, float scale)
{
    ORB7STAR *star;
    s32 i;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return -1;
    }
    star = ((ORB7STARWORK *)obj->data)->star;

    for (i = 0; i < ORB7_STAR_MAX; i++, star++) {
        if (star->active == 0) {
            break;
        }
    }
    if (i >= ORB7_STAR_MAX) {
        return -1;
    }
    star->active = 1;
    star->frame = 0;
    star->time = time;
    star->scaleMax = scale;
    star->pos = *pos;
    star->rotStart = *rotStart;
    star->rotEnd = *rotEnd;
    return i;
}

void Orb7StarEffAlphaSet(ORB7EFF *obj, float alpha)
{
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    ((ORB7STARWORK *)obj->data)->alpha = alpha;
}

void Orb7StarEffTransformSet(ORB7EFF *obj, Vec *pos, Vec *rot, Mtx *mtx)
{
    s16 mdl;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    mdl = ((ORB7STARWORK *)obj->data)->mdl;

    if (pos != NULL) {
        Hu3DModelPosSet(mdl, pos->x, pos->y, pos->z);
    }
    if (rot != NULL) {
        Hu3DModelRotSet(mdl, rot->x, rot->y, rot->z);
    }
    if (mtx != NULL) {
        PSMTXCopy(*mtx, Hu3DData[mdl].mtx);
    }
}

/* ---- shooting sparks (capmain.c MBCapsuleShootEff*): sparks thrown out from a centre on arcs ---- */

static ORB7EFF *orb7ShootObj[ORB7_EFF_SLOTS];

static void Orb7ShootEffUpdate(OMOBJ *obj)
{
    ORB7GLOWWORK *work = obj->data;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    float t;
    float scale;
    float r;
    float rx;
    float ry;
    s32 i;

    if (BoardIsKill() || orb7ShootObj[work->slot] == ORB7_EFF_DEAD) {
        Hu3DModelKill(work->mdl);
        work->mdl = -1;
        Orb7AnimKill(work->anim);
        work->anim = NULL;
        orb7ShootObj[work->slot] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    data = Orb7EffDataGet(work->mdl);
    part = data->part;
    for (i = 0; i < data->num; i++, part++) {
        if (part->active == 0) {
            continue;
        }
        part->mode++;
        t = (float)part->mode / part->time;
        if (t >= 1.0f) {
            part->active = 0;
            continue;
        }
        scale = part->f2C * cosd(90.0f * t);
        r = part->f30;
        rx = Orb7AngleSumLerp(t, part->f14, part->f20);
        ry = Orb7AngleSumLerp(t, part->f18, part->f24);
        part->pos.x = part->vel.x + r * (sind(rx) * sind(ry));
        part->pos.y = part->vel.y + r * cosd(rx);
        part->pos.z = part->vel.z + r * (sind(rx) * cosd(ry));
        part->scale = scale;
        part->rot.z = Orb7AngleSumLerp(t, part->f1C, part->f28);
        part->color.a = (u8)(s32)(255.0f * sind(180.0f * t));
    }
}

static ORB7EFF *Orb7ShootCreateFile(s32 file, s32 gridH, BOOL plain)
{
    ORB7EFF *obj;
    ORB7GLOWWORK *work;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 slot = Orb7SlotFind(orb7ShootObj, NULL);
    s32 i;

    if (slot < 0) {
        return NULL;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7ShootEffUpdate);
    orb7ShootObj[slot] = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7GLOWWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(ORB7GLOWWORK));
    work->anim = Orb7AnimRead(file);
    work->num = 0;
    work->slot = slot;
    work->mdl = Orb7EffCreate(work->anim, 0x80);
    Orb7EffGridSet(work->mdl, 1, gridH, 0);
    Hu3DModelLayerSet(work->mdl, 5);
    data = Orb7EffDataGet(work->mdl);
    if (plain) {
        data->attr |= ORB7_EFF_NOTEX;
    }
    data->blend = 1;
    part = data->part;
    for (i = 0; i < data->num; i++, part++) {
        Orb7EffColorSet(&part->color, BoardRandMod(0x8000));
        if (!plain) {
            part->color.a = (u8)(s32)(127.0f + 64.0f * Orb7Rand());
            part->color2 = part->color;
        }
        part->active = 0;
    }
    return obj;
}

ORB7EFF *Orb7ShootEffCreate(void)
{
    return Orb7ShootCreateFile(0x3D, 6, FALSE);
}

ORB7EFF *Orb7ShootEffCreate2(void)
{
    return Orb7ShootCreateFile(0x2D, 1, TRUE);
}

void Orb7ShootEffKill(ORB7EFF *obj)
{
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    if (obj != NULL) {
        orb7ShootObj[((ORB7GLOWWORK *)obj->data)->slot] = ORB7_EFF_DEAD;
    }
}

s32 Orb7ShootEffAdd(ORB7EFF *obj, Vec *pos, Vec *rotStart, Vec *rotEnd, s32 time, float radius, float scale)
{
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return -1;
    }
    data = Orb7EffDataGet(((ORB7GLOWWORK *)obj->data)->mdl);
    part = data->part;

    for (i = 0; i < data->num; i++, part++) {
        if (part->active == 0) {
            break;
        }
    }
    if (i >= data->num) {
        return -1;
    }
    part->active = 1;
    part->mode = 0;
    part->time = time;
    part->count = 0;
    part->scale = scale;
    part->vel = *pos;
    part->f14 = rotStart->x;
    part->f18 = rotStart->y;
    part->f1C = rotStart->z;
    part->f20 = rotEnd->x;
    part->f24 = rotEnd->y;
    part->f28 = rotEnd->z;
    part->f2C = scale;
    part->f30 = radius;
    part->pat = BoardRandMod(data->stNum);
    part->color.a = 0;
    return i;
}

void Orb7ShootEffTransformSet(ORB7EFF *obj, Vec *pos, Vec *rot, Mtx *mtx)
{
    s16 mdl;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    mdl = ((ORB7GLOWWORK *)obj->data)->mdl;

    if (pos != NULL) {
        Hu3DModelPosSet(mdl, pos->x, pos->y, pos->z);
    }
    if (rot != NULL) {
        Hu3DModelRotSet(mdl, rot->x, rot->y, rot->z);
    }
    if (mtx != NULL) {
        PSMTXCopy(*mtx, Hu3DData[mdl].mtx);
    }
}

/* ---- orb models (capsule.c MBCapsuleMdlCreate, MBCapsuleBorderCreate) ----------------------------
 * The capsule model (CapsuleData +0x00) gets its kind's coloured border hooked on its "center" node
 * (CapsuleData +0x14 -> borderFileTbl 0x1D-0x21: green self, yellow space, red roadblock, purple char,
 * Koopa Kid). One border model per colour is shared by every capsule showing it. */

static const s8 orb7Border[ORB_MAX] = {
    /* 0x00 */ 0, 0, 0, 0, 0, 0, 0, 0, -1, -1,
    /* 0x0A */ 1, 1, 1, 1, 1, 1, 1, 1, -1, -1,
    /* 0x14 */ 2, 2, 2, 2, 2, 2, 3 /* 0x1A Circle Throw */, -1, -1, -1,
    /* 0x1E */ 3, 3, 3, 3, 3, 3,
    /* 0x24 new character orbs */ 3, 3, 3, 3,
    /* 0x28 */ 4,
};
static const s16 orb7BorderFile[6] = { 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x1D };
static s16 orb7BorderMdl[6] = { -1, -1, -1, -1, -1, -1 };
static s16 orb7BorderUser[6][0x40];
static BOOL orb7BorderInit;

static s32 Orb7ModelFile(s32 orb)
{
    /* CapsuleData +0x00; the files are in order except Snack/Lakitu (0x06/0x07 swapped) and Mini Koopa */
    static const s8 file[ORB_MAX] = {
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x07, 0x06, -1, -1,
        0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, -1, -1,
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16 /* 0x1A Circle Throw: the Fireball capsule */, -1, -1, -1,
        0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B,
        0x16, 0x16, 0x16, 0x16, /* new character orbs: the Fireball capsule (their own icons are on the HUD) */
        0x1C,
    };

    if (Orb6On()) { /* MP6 mbCapObjCreate: capsuleData +0 (orb6.bin = MP6 capsule.bin, same numbers) */
        const ORBDATA *data = OrbDataGet(orb);

        return (data != NULL) ? data->model : -1;
    }
    return (orb >= 0 && orb < ORB_MAX) ? file[orb] : -1;
}

/* MP6 mbCapObjBorderCreate: border = capsuleBorderFileTbl[orb / 10] = 0x18-0x1B, hooked on "center" */
static s32 Orb7BorderKind(s32 orb)
{
    if (Orb6On()) {
        return (orb >= 0 && orb < 0x28 && OrbDataGet(orb) != NULL) ? orb / 10 : -1;
    }
    return (orb >= 0 && orb < ORB_MAX) ? orb7Border[orb] : -1;
}

static s32 Orb7BorderFile(s32 kind)
{
    return Orb6On() ? 0x18 + kind : orb7BorderFile[kind];
}

s16 Orb7MdlCreate(s32 orb)
{
    s16 mdl;
    s32 kind;
    s32 i;

    if (!orb7BorderInit) {
        memset(orb7BorderUser, 0xFF, sizeof(orb7BorderUser));
        orb7BorderInit = TRUE;
    }
    if (Item5On()) {
        return (Item5ModelFile(orb) < 0) ? -1 : BoardModelCreate(OrbDataNum(Item5ModelFile(orb)), NULL, 0);
    }
    if (Orb7ModelFile(orb) < 0) {
        return -1;
    }
    mdl = BoardModelCreate(OrbDataNum(Orb7ModelFile(orb)), NULL, 0);
    kind = Orb7BorderKind(orb);
    if (kind < 0) {
        return mdl;
    }
    if (orb7BorderMdl[kind] < 0 || BoardModelIDGet(orb7BorderMdl[kind]) < 0) {
        orb7BorderMdl[kind] = BoardModelCreate(OrbDataNum(Orb7BorderFile(kind)), NULL, 1);
    }
    if (orb7BorderMdl[kind] >= 0) {
        BoardModelHookSet(mdl, "center", orb7BorderMdl[kind]);
        for (i = 0; i < 0x40; i++) {
            if (orb7BorderUser[kind][i] == -1) {
                orb7BorderUser[kind][i] = mdl;
                break;
            }
        }
    }
    return mdl;
}

void Orb7MdlKill(s16 mdl)
{
    s32 kind;
    s32 i;

    if (mdl < 0) {
        return;
    }
    for (kind = 0; kind < 6; kind++) {
        BOOL used = FALSE;

        for (i = 0; i < 0x40; i++) {
            if (orb7BorderUser[kind][i] == mdl) {
                orb7BorderUser[kind][i] = -1;
            }
            if (orb7BorderUser[kind][i] >= 0) {
                used = TRUE;
            }
        }
        if (!used && orb7BorderMdl[kind] >= 0) {
            BoardModelKill(orb7BorderMdl[kind]);
            orb7BorderMdl[kind] = -1;
        }
    }
    BoardModelKill(mdl);
}

/* ---- the picked orb, per player (capselect.c MBCapsuleSelResult*, MBCapsuleSelFocusSet) ---- */

static s32 orb7SelMdl[4] = { -1, -1, -1, -1 };
static s32 orb7SelSlot[4] = { -1, -1, -1, -1 };

void Orb7SelResultSet(s32 player, s32 mdl, s32 slot)
{
    orb7SelMdl[player & 3] = mdl;
    orb7SelSlot[player & 3] = slot;
}

void Orb7SelResultGet(s32 player, s32 *mdl, s32 *slot)
{
    if (mdl != NULL) {
        *mdl = orb7SelMdl[player & 3];
    }
    if (slot != NULL) {
        *slot = orb7SelSlot[player & 3];
    }
}

void Orb7SelResultReset(s32 player)
{
    orb7SelMdl[player & 3] = -1;
    orb7SelSlot[player & 3] = -1;
}

/* the picked orb's model, or a new one 150 above the player when there is none (an orb used from
   elsewhere, such as an Orb Space) */
static void Orb7SelFocusSet(s32 player, s32 orb, s32 *mdl, s32 *slot)
{
    Vec pos;

    *mdl = orb7SelMdl[player & 3];
    *slot = orb7SelSlot[player & 3];
    if (*mdl == -1) {
        *mdl = Orb7MdlCreate(orb);
        BoardModelVisibilitySet(*mdl, 1);
        BoardPlayerPosGet(player, &pos);
        BoardModelPosSet(*mdl, pos.x, pos.y + 150.0f, pos.z);
        BoardModelScaleSet(*mdl, 1.0f, 1.0f, 1.0f);
        *slot = 0;
        Orb7SelResultSet(player, *mdl, *slot);
    }
}

/* ---- the orb cracking open (capsule.c MBCapsuleUseEffCreate, CapsuleUseEffMain) --------------------
 * 30 frames of star streaks and shooting sparks round the orb (fading), then 256 glow sparks burst out
 * (half one frame, half the next), the orb shrinks away over 20 frames, and the scene ends when the last
 * spark is gone. The mode steps 1, 2, 3 let the orb's own scene start at the right moment
 * (MBCapsuleUseEffModeGet). Sound 0x456 is MP7's (Mp7SndSeGet maps it on MP4). */

typedef struct orb7_use_work {
    s32 player;
    s32 orb;
    s32 mp6; /* v17z316: MP6 CapEffUse (Orb6UseEffCreate) */
} ORB7USEWORK;

static HUPROCESS *orb7UseProc[4];
static s32 orb7UseMp6Next; /* v17z316: the next Orb7UseEffStart is MP6's */
static s32 orb7SelMdlWas; /* v17z316: the ring left a model for this use */
static s32 orb7UseResult[4] = { -1, -1, -1, -1 };
static Vec orb7UsePos[4];

#define ORB7_SE_USE 0x456

static void Orb7UseEffDestroy(void)
{
    ORB7USEWORK *work = HuPrcCurrentGet()->user_data;

    orb7UseProc[work->player] = NULL;
    orb7UseResult[work->player] = -1;
    HuMemDirectFree(work);
}

static void Orb7UseEffMain(void)
{
    ORB7USEWORK *work = HuPrcCurrentGet()->user_data;
    ORB7EFF *star;
    ORB7EFF *shoot;
    ORB7EFF *glow;
    Vec pos;
    Vec zero;
    Vec rotA;
    Vec rotB;
    Vec gpos;
    Vec gvel;
    GXColor color;
    Mtx tilt;
    float fade;
    float r;
    float ang;
    float sz;
    s32 mdl;
    s32 slot;
    s32 i;
    s32 j;

    star = Orb7StarEffCreate(0.0f, 0.02f);
    shoot = Orb7ShootEffCreate();
    glow = Orb7GlowEffCreate2();
    if (work->mp6) {
        /* MP6 CapEffUse: the ring's model (x moved over the player), or a new orb that rises from 100 to 250
           over the player in 18 frames while it grows to 1.2 (and the camera has stopped), at player + 250 */
        Vec ppos;
        float t;
        float sc;

        Orb7SelResultGet(work->player, &mdl, &slot);
        Orb7SelResultReset(work->player);
        if (mdl == -1) {
            mdl = Orb7MdlCreate(work->orb);
        }
        BoardPlayerPosGet(work->player, &ppos);
        pos = ppos;
        pos.y += 250.0f;
        if (slot != -1 && orb7SelMdlWas) {
            BoardModelPosGet(mdl, &pos);
            pos.x = ppos.x;
        }
        BoardModelPosSetV(mdl, &pos);
        BoardModelLayerSet(mdl, 4);
        BoardModelAttrSet(mdl, 0x40000001);
        Orb7StarEffTransformSet(star, &pos, NULL, NULL);
        Orb7ShootEffTransformSet(shoot, &pos, NULL, NULL);
        if (!orb7SelMdlWas) {
            BoardModelVisibilitySet(mdl, 1);
            i = 0;
            do {
                t = ++i / 18.0f;
                if (t > 1.0f) {
                    t = 1.0f;
                }
                BoardPlayerPosGet(work->player, &ppos);
                ppos.y += 100.0f + 150.0f * sind(90.0f * t);
                BoardModelPosSetV(mdl, &ppos);
                sc = 1.2f * sind(90.0f * t);
                BoardModelScaleSet(mdl, sc, sc, sc);
                HuPrcVSleep();
            } while (!BoardCameraMotionIsDone() || t < 1.0f); /* mbCameraMoveCheck */
        }
        orb7UseResult[work->player] = 1;
        orb7UsePos[work->player] = pos;
        HuAudMp6FXPlay(0x40A);
    }
    else {
        Orb7SelFocusSet(work->player, work->orb, &mdl, &slot);
        Orb7SelResultReset(work->player);
        BoardModelLayerSet(mdl, 4);
        BoardModelAttrSet(mdl, 0x40000001);
        BoardModelPosGet(mdl, &pos);
        Orb7StarEffTransformSet(star, &pos, NULL, NULL);
        Orb7ShootEffTransformSet(shoot, &pos, NULL, NULL);
        orb7UseResult[work->player] = 1;
        orb7UsePos[work->player] = pos;
        Orb7FXPlay3D(ORB7_SE_USE, &orb7UsePos[work->player]);
    }
    zero.x = zero.y = zero.z = 0.0f;
    for (i = 0; i < 30; i++) {
        fade = cosd(90.0f * (i / 30.0f));
        for (j = 0; j < 3; j++) {
            rotA.x = 360.0f * Orb7Rand();
            rotA.y = 360.0f * Orb7Rand();
            rotA.z = 360.0f * Orb7Rand();
            rotB.x = rotA.x + 45.0f * (-0.5f + Orb7Rand());
            rotB.y = rotA.y + 45.0f * (-0.5f + Orb7Rand());
            rotB.z = rotA.z + 45.0f * (-0.5f + Orb7Rand());
            sz = 5.0f * Orb7Rand();
            Orb7StarEffAdd(star, &zero, &rotA, &rotB, (s32)(15.0f + sz), 200.0f * (1.0f + 0.25f * Orb7Rand()));
        }
        Orb7StarEffAlphaSet(star, fade);
        for (j = 0; j < 5; j++) {
            rotA.x = 360.0f * Orb7Rand();
            rotA.y = 360.0f * Orb7Rand();
            rotA.z = 360.0f * Orb7Rand();
            rotB.x = 360.0f * (-0.5f + Orb7Rand());
            rotB.y = 360.0f * (-0.5f + Orb7Rand());
            rotB.z = 360.0f * (-0.5f + Orb7Rand());
            sz = 10.0f * Orb7Rand();
            r = 1.0f + 0.5f * Orb7Rand();
            Orb7ShootEffAdd(shoot, &zero, &rotA, &rotB, (s32)(20.0f + sz), 100.0f * fade * (1.5f + Orb7Rand()), 25.0f * fade * r);
        }
        HuPrcVSleep();
    }
    orb7UseResult[work->player] = 2;
    orb7UsePos[work->player] = pos;
    mtxRot(tilt, 20.0f, 0.0f, 0.0f);
    for (i = 0; i < 0x100; i++) {
        gpos.x = pos.x + 75.0f * (-0.5f + Orb7Rand());
        gpos.y = pos.y + 75.0f * (-0.5f + Orb7Rand());
        gpos.z = pos.z + 30.000002f;
        ang = 360.0f * Orb7Rand();
        r = 5.0f * (0.5f + Orb7Rand());
        gvel.x = r * sind(ang);
        gvel.y = r * (0.3f * (-0.5f + Orb7Rand()));
        gvel.z = r * cosd(ang);
        PSMTXMultVec(tilt, &gvel, &gvel);
        Orb7EffColorSet(&color, BoardRandMod(0x8000));
        {
            float rot = 5.0f * (-0.5f + Orb7Rand());
            float scale = 100.0f * (0.3f + 0.2f * Orb7Rand());
            s32 life = (s32)(60.0f * (0.4f + 0.5f * Orb7Rand()));

            Orb7GlowEffAdd(glow, &gpos, &gvel, life, &color, scale, rot, 0.0f);
        }
        if (i == 0x80) {
            HuPrcVSleep();
        }
    }
    orb7UseResult[work->player] = 3;
    orb7UsePos[work->player] = pos;
    BoardModelVisibilitySet(mdl, 0);
    for (i = 0; i < 20; i++) {
        float s = cosd(90.0f * (i / 20.0f));

        BoardModelScaleSet(mdl, s, s, s);
        HuPrcVSleep();
    }
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((Orb7GlowEffDispGet(glow) != 0) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    if (mdl != -1) {
        Orb7MdlKill(mdl);
    }
    Orb7StarEffKill(star);
    Orb7ShootEffKill(shoot);
    Orb7GlowEffKill(glow);
    HuPrcEnd();
}

static s32 Orb7UseEffStart(s32 player, s32 orb)
{
    ORB7USEWORK *work;

    orb7UseProc[player] = HuPrcChildCreate(Orb7UseEffMain, 0x2004, 0x6000, 0, boardMainProc);
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7USEWORK), HU_MEMNUM_OVL);
    orb7UseProc[player]->user_data = work;
    work->player = player;
    work->orb = orb;
    work->mp6 = orb7UseMp6Next;
    orb7UseMp6Next = 0;
    orb7SelMdlWas = (orb7SelMdl[player & 3] != -1);
    orb7UsePos[player].x = orb7UsePos[player].y = orb7UsePos[player].z = 0.0f;
    HuPrcDestructorSet2(orb7UseProc[player], Orb7UseEffDestroy);
    return 1;
}

/* v17z316: MP6 mbCapEffUseCreate (the same scene with MP6's rise, sound 0x40A and modes 1 / 2) */
s32 Orb6UseEffCreate(s32 player, s32 orb)
{
    orb7UseMp6Next = 1;
    return Orb7UseEffStart(player, orb);
}

/* MP6 mbCapEffUseWanWanCreate (Snack orb fed to a Chain Chomp, MP6 w04): the same scene, but the orb is a hidden
   model made at 'pos' and handed over as the ring's result, so CapEffUse does no rise and sparkles at
   (player x, pos y, pos z) */
s32 Orb6UseEffCreate2(s32 player, s32 orb, Vec *pos)
{
    s16 mdl;

    orb7UseMp6Next = 1;
    Orb7UseEffStart(player, orb);
    mdl = Orb7MdlCreate(orb);
    BoardModelPosSetV(mdl, pos);
    BoardModelVisibilitySet(mdl, 0);
    Orb7SelResultSet(player, mdl, 0);
    orb7SelMdlWas = 1; /* read by the scene on its first frame */
    return 1;
}

/* MP6 mbCapEffUseModeGet: 1 while it sparkles, 2 once the orb has burst (MP7's 3) */
s32 Orb6UseEffModeGet(s32 player)
{
    s32 mode = orb7UseResult[player];

    return (mode >= 3) ? 2 : (mode >= 1) ? 1 : mode;
}

s32 Orb7UseEffCreate(s32 player, s32 orb)
{
    return Orb7UseEffStart(player, orb);
}

/* the same, for an orb that is not in the player's hand: its model is made at 'pos' first */
s32 Orb7UseEffCreate2(s32 player, s32 orb, Vec *pos)
{
    s16 mdl;

    Orb7UseEffStart(player, orb);
    mdl = Orb7MdlCreate(orb);
    BoardModelPosSetV(mdl, pos);
    BoardModelVisibilitySet(mdl, 0);
    Orb7SelResultSet(player, mdl, 0);
    return 1;
}

s32 Orb7UseEffModeGet(s32 player)
{
    return orb7UseResult[player];
}

s32 Orb7UseEffPosGet(s32 player, Vec *pos)
{
    if (orb7UseResult[player] < 1) {
        return 0;
    }
    *pos = orb7UsePos[player];
    return 1;
}

/* ====================================================================================================
 * part 2: the throw (capsule.c MBCapsuleThrow, CapsuleThrowMain, CapsuleThrowEff*, CapsuleThrowMasu*)
 * and the effects it uses (capmain.c MBCapsuleRingEff*, MBCapsuleCoinEff*; capsule.c CapsuleCrackEff*,
 * CapsuleTrailEff*, CapsuleCameraSet/Calc)
 * ==================================================================================================== */

/* MP7 MBCapsuleEffData: a table of 0x400 random s16 (0-0x7FFF) read in turn, times 1/32767 */
static float Orb7EffRand(void)
{
    return (float)BoardRandMod(0x8000) * 0.00003051851f;
}

/* ---- natural cubic spline through n points, parameter = length along the x/y chord (capsule.c
 * CapsuleCameraSet / CapsuleCameraCalc; MP7 measures the chords on x and y only, kept) ---- */

#define ORB7_SPLINE_MAX 8
static float orb7SplineT[ORB7_SPLINE_MAX];
static float orb7SplineZ[3][ORB7_SPLINE_MAX];

static void Orb7SplineAxisSet(float *p, float *z, s32 n)
{
    float h[ORB7_SPLINE_MAX];
    float d[ORB7_SPLINE_MAX];
    float k;
    s32 i;

    z[0] = 0.0f;
    z[n - 1] = 0.0f;
    for (i = 0; i < n - 1; i++) {
        h[i] = orb7SplineT[i + 1] - orb7SplineT[i];
        d[i + 1] = (p[i + 1] - p[i]) / h[i];
    }
    z[1] = (d[2] - d[1]) - h[0] * z[0];
    d[1] = 2.0f * (orb7SplineT[2] - orb7SplineT[0]);
    for (i = 1; i < n - 2; i++) {
        k = h[i] / d[i];
        z[i + 1] = (d[i + 2] - d[i + 1]) - k * z[i];
        d[i + 1] = 2.0f * (orb7SplineT[i + 2] - orb7SplineT[i]) - k * h[i];
    }
    z[n - 2] -= h[n - 2] * z[n - 1];
    for (i = n - 2; i > 0; i--) {
        z[i] = (z[i] - h[i] * z[i + 1]) / d[i];
    }
}

static void Orb7SplineSet(float *x, float *y, float *z, s32 n)
{
    float dx;
    float dy;
    s32 i;

    orb7SplineT[0] = 0.0f;
    for (i = 1; i < n; i++) {
        dx = x[i] - x[i - 1];
        dy = y[i] - y[i - 1];
        orb7SplineT[i] = orb7SplineT[i - 1] + sqrtf(dx * dx + dy * dy);
    }
    for (i = 1; i < n; i++) {
        orb7SplineT[i] /= orb7SplineT[n - 1];
    }
    Orb7SplineAxisSet(x, orb7SplineZ[0], n);
    Orb7SplineAxisSet(y, orb7SplineZ[1], n);
    Orb7SplineAxisSet(z, orb7SplineZ[2], n);
}

static float Orb7SplineAxisCalc(float *p, float *z, s32 n, float t)
{
    s32 lo = 0;
    s32 hi = n - 1;
    s32 mid;
    float h;
    float d;

    while (lo < hi) {
        mid = (lo + hi) / 2;
        if (orb7SplineT[mid] < t) {
            lo = mid + 1;
        }
        else {
            hi = mid;
        }
    }
    if (lo > 0) {
        lo--;
    }
    h = orb7SplineT[lo + 1] - orb7SplineT[lo];
    d = t - orb7SplineT[lo];
    return p[lo] + d * (d * (3.0f * z[lo] + (d * (z[lo + 1] - z[lo])) / h) + ((p[lo + 1] - p[lo]) / h - h * (2.0f * z[lo] + z[lo + 1])));
}

static void Orb7SplineCalc(float *x, float *y, float *z, Vec *out, s32 n, float t)
{
    out->x = Orb7SplineAxisCalc(x, orb7SplineZ[0], n, t);
    out->y = Orb7SplineAxisCalc(y, orb7SplineZ[1], n, t);
    out->z = Orb7SplineAxisCalc(z, orb7SplineZ[2], n, t);
}

/* ---- rings (capmain.c MBCapsuleRingEff*): flat rings that open on a space and fade ----------------
 * three sprite models (ringFile$1300 0x35, 0x36, 0x37), 32 rings each. A ring grows from 'from' x base
 * to base size over 'inTime' frames while it brightens, then to 'to' x base over 'outTime' frames while
 * it fades. */

typedef struct orb7_ring_work {
    s16 mdl[3];
    s16 pad;
    s32 num;
    s32 slot;
    ANIMDATA *anim[3];
} ORB7RINGWORK;

static ORB7EFF *orb7RingObj[ORB7_EFF_SLOTS];
static const s16 orb7RingFile[3] = { 0x35, 0x36, 0x37 };

static void Orb7RingEffUpdate(OMOBJ *obj)
{
    ORB7RINGWORK *work = obj->data;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    float s;
    s32 i;
    s32 j;

    if (BoardIsKill() || orb7RingObj[work->slot] == ORB7_EFF_DEAD) {
        for (i = 0; i < 3; i++) {
            Hu3DModelKill(work->mdl[i]);
            work->mdl[i] = -1;
        }
        for (i = 0; i < 3; i++) {
            Orb7AnimKill(work->anim[i]);
            work->anim[i] = NULL;
        }
        orb7RingObj[work->slot] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    for (i = 0; i < 3; i++) {
        if (work->num <= 0) {
            Hu3DModelAttrSet(work->mdl[i], HU3D_ATTR_DISPOFF);
            continue;
        }
        Hu3DModelAttrReset(work->mdl[i], HU3D_ATTR_DISPOFF);
        data = Orb7EffDataGet(work->mdl[i]);
        part = data->part;
        data->unk24 = 0;
        for (j = 0; j < data->num; j++, part++) {
            if (part->active == 0) {
                continue;
            }
            /* vel.x = start factor, vel.y = end factor, vel.z = base size, f14/f18 = in/out frames,
               f1C = alpha */
            switch (part->mode) {
                case 0:
                    part->time++;
                    s = sind(90.0f * (part->time / part->f14));
                    part->scale = part->vel.z * (part->vel.x + s * (1.0f - part->vel.x));
                    part->color.a = part->f1C * s;
                    if (s >= 1.0f) {
                        part->scale = part->vel.z;
                        part->color.a = part->f1C;
                        part->mode++;
                        part->time = 0;
                    }
                    break;
                case 1:
                    part->time++;
                    s = sind(90.0f * (part->time / part->f18));
                    part->scale = part->vel.z * (1.0f + s * (part->vel.y - 1.0f));
                    part->color.a = part->f1C * (1.0f - s);
                    if (s >= 1.0f) {
                        part->active = 0;
                        part->scale = 0.0f;
                        work->num--;
                    }
                    break;
            }
        }
    }
}

static ORB7EFF *Orb7RingEffCreateTbl(const s16 *files);

ORB7EFF *Orb7RingEffCreate(void)
{
    return Orb7RingEffCreateTbl(orb7RingFile);
}

/* MBCapsuleRingHitEffCreate: the same rings with CapsuleRingHitEff2Anim (0xF0035) and Eff1Anim (0xF003C) */
static const s16 orb7RingHitFile[3] = { 0x35, 0x3C, 0x3C };

ORB7EFF *Orb7RingHitEffCreate(void)
{
    return Orb7RingEffCreateTbl(orb7RingHitFile);
}

static ORB7EFF *Orb7RingEffCreateTbl(const s16 *files)
{
    ORB7EFF *obj;
    ORB7RINGWORK *work;
    ORB7EFFDATA *data;
    s32 slot = Orb7SlotFind(orb7RingObj, NULL);
    s32 i;

    if (slot < 0) {
        return NULL;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7RingEffUpdate);
    orb7RingObj[slot] = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7RINGWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(ORB7RINGWORK));
    work->slot = slot;
    for (i = 0; i < 3; i++) {
        work->anim[i] = Orb7AnimRead(files[i]);
        work->mdl[i] = Orb7EffCreate(work->anim[i], 0x20);
        Hu3DModelLayerSet(work->mdl[i], 5);
        data = Orb7EffDataGet(work->mdl[i]);
        data->blend = 1;
        data->attr = 0x4F; /* no z, whole picture, not facing the camera, turned on 3 axes, both sides */
    }
    return obj;
}

void Orb7RingEffKill(ORB7EFF *obj)
{
    s32 slot;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    slot = Orb7SlotFind(orb7RingObj, obj);

    if (slot >= 0) {
        orb7RingObj[slot] = ORB7_EFF_DEAD;
    }
}

s32 Orb7RingEffDispGet(ORB7EFF *obj)
{
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return 0;
    }
    return (obj != NULL) ? ((ORB7RINGWORK *)obj->data)->num : 0;
}

/* scale: x = start factor, y = end factor, z = base size */
s32 Orb7RingEffAdd(ORB7EFF *obj, Vec *pos, Vec *rot, Vec *scale, s32 inTime, s32 outTime, s32 type, GXColor *color)
{
    ORB7RINGWORK *work;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return -1;
    }

    if (obj == NULL || Orb7SlotFind(orb7RingObj, obj) < 0) {
        return -1;
    }
    work = obj->data;
    data = Orb7EffDataGet(work->mdl[type % 3]);
    part = data->part;
    for (i = 0; i < data->num; i++, part++) {
        if (part->active == 0) {
            break;
        }
    }
    if (i >= data->num) {
        return -1;
    }
    part->active = 1;
    part->time = 0;
    part->mode = 0;
    part->pos = *pos;
    part->vel.x = scale->x;
    part->vel.y = scale->y;
    part->vel.z = scale->z;
    part->f14 = inTime;
    part->f18 = outTime;
    part->f1C = color->a;
    part->scale = scale->z;
    part->color = *color;
    part->rot = *rot;
    part->pat = 0;
    work->num++;
    return i;
}

/* ---- coins (capmain.c MBCapsuleCoinEff*): coin models that fly, spin and fade or burst ------------
 * MP7 draws them with its coin manager (MBCoinObjCreate2); here each is a linked copy of MP4's board
 * coin (board.bin file 10). mode 0 fades out over the life, 1-3 burst into glow sparks of the glow
 * effect set with Orb7CoinGlowSet, 4 = coin pickup sparkle. */

#define ORB7_COIN_MAX 0x80

typedef struct orb7_coin {
    s16 mdl;
    s16 pad;
    s32 slot;
    s32 active;
    s32 mode;
    s32 life;
    s32 time;
    float spin;
    float gravity;
    float maxY;
    float alpha;
    float alphaV;
    Vec pos;
    Vec rot;
    Vec scale;
    Vec vel;
    ORB7EFF *glow;
} ORB7COIN;

typedef struct orb7_coin_work {
    s32 slot;
    ORB7COIN coin[ORB7_COIN_MAX];
} ORB7COINWORK;

static ORB7EFF *orb7CoinObj[ORB7_EFF_SLOTS];

static void Orb7CoinBurst(ORB7COIN *coin, s32 num, BOOL down)
{
    GXColor color;
    Vec vel;
    float ang = 0.0f;
    float spd;
    float pitch;
    float t;
    s32 i;

    for (i = 0; i < num; i++) {
        ang += 22.5f * (1.0f + Orb7Rand());
        if (down) {
            spd = 50.0f * (1.0f + 0.2f * Orb7Rand());
            pitch = -(75.0f + 15.0f * Orb7Rand());
        }
        else {
            spd = 2.5f * (1.0f + Orb7Rand());
            pitch = 45.0f - 90.0f * Orb7Rand();
        }
        vel.x = spd * (sind(ang) * cosd(pitch));
        vel.y = spd * (cosd(ang) * cosd(pitch));
        vel.z = spd * sind(pitch);
        t = Orb7Rand();
        color.r = 192.0f + 63.0f * t;
        color.g = 192.0f + 63.0f * t;
        color.b = 64.0f + 63.0f * t;
        color.a = 192.0f + 63.0f * Orb7Rand();
        if (coin->glow != NULL) {
            if (down) {
                Orb7GlowEffAdd(coin->glow, &coin->pos, &vel, 6, &color, 100.0f * (0.3f + 0.1f * Orb7Rand()), 0.0f, 3.266667f);
            }
            else {
                float sz = 0.3f + 0.1f * Orb7Rand();

                Orb7GlowEffAdd(coin->glow, &coin->pos, &vel, (s32)(60.0f * (1.0f + 0.5f * Orb7Rand())), &color, 100.0f * sz, 0.0f, 0.0f);
            }
        }
    }
}

static void Orb7CoinFree(ORB7COIN *coin)
{
    coin->active = 0;
    if (coin->mdl >= 0) {
        BoardModelKill(coin->mdl);
    }
    coin->mdl = -1;
}

static void Orb7CoinEffUpdate(OMOBJ *obj)
{
    ORB7COINWORK *work = obj->data;
    ORB7COIN *coin;
    float t;
    s32 i;

    if (BoardIsKill() || orb7CoinObj[work->slot] == ORB7_EFF_DEAD) {
        for (i = 0, coin = work->coin; i < ORB7_COIN_MAX; i++, coin++) {
            Orb7CoinFree(coin);
        }
        orb7CoinObj[work->slot] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    for (i = 0, coin = work->coin; i < ORB7_COIN_MAX; i++, coin++) {
        if (coin->active == 0) {
            continue;
        }
        PSVECAdd(&coin->pos, &coin->vel, &coin->pos);
        coin->vel.y -= coin->gravity;
        coin->vel.y *= 0.95f;
        coin->rot.y += coin->spin;
        BoardModelPosSetV(coin->mdl, &coin->pos);
        BoardModelRotSetV(coin->mdl, &coin->rot);
        BoardModelScaleSetV(coin->mdl, &coin->scale);
        if (coin->mode == 0) {
            coin->alpha -= coin->alphaV;
            t = 1.0f - coin->alpha;
            BoardModelAlphaSet(coin->mdl, (u8)(255.0f * cosd(90.0f * (t * t))));
        }
        coin->time++;
        if (coin->time > coin->life || (coin->vel.y < 0.0f && coin->pos.y < coin->maxY)) {
            Orb7CoinFree(coin);
            switch (coin->mode) {
                case 1:
                    Orb7CoinBurst(coin, 0x10, FALSE);
                    break;
                case 2:
                    Orb7CoinBurst(coin, 0x20, FALSE);
                    break;
                case 3:
                    Orb7CoinBurst(coin, 0x10, TRUE);
                    break;
                case 4:
                    /* MP7 MBCoinCollectEffCreate 50 below: MP4's coin-get sound stands for it */
                    HuAudFXPlay(7);
                    break;
            }
        }
    }
}

ORB7EFF *Orb7CoinEffCreate(void)
{
    ORB7EFF *obj;
    ORB7COINWORK *work;
    s32 slot = Orb7SlotFind(orb7CoinObj, NULL);
    s32 i;

    if (slot < 0) {
        return NULL;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7CoinEffUpdate);
    orb7CoinObj[slot] = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7COINWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(ORB7COINWORK));
    work->slot = slot;
    for (i = 0; i < ORB7_COIN_MAX; i++) {
        work->coin[i].mdl = -1;
        work->coin[i].maxY = -1000000.0f;
        work->coin[i].scale.x = work->coin[i].scale.y = work->coin[i].scale.z = 1.0f;
    }
    return obj;
}

void Orb7CoinEffKill(ORB7EFF *obj)
{
    s32 slot;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    slot = Orb7SlotFind(orb7CoinObj, obj);

    if (slot >= 0) {
        orb7CoinObj[slot] = ORB7_EFF_DEAD;
    }
}

s32 Orb7CoinEffNumGet(ORB7EFF *obj)
{
    ORB7COINWORK *work;
    s32 num;
    s32 i;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return 0;
    }
    num = 0;

    if (obj == NULL || Orb7SlotFind(orb7CoinObj, obj) < 0) {
        return 0;
    }
    work = obj->data;
    for (i = 0; i < ORB7_COIN_MAX; i++) {
        if (work->coin[i].active) {
            num++;
        }
    }
    return num;
}

s32 Orb7CoinEffAdd(ORB7EFF *obj, Vec *pos, Vec *vel, s32 life, s32 mode, float scale, float gravity)
{
    ORB7COINWORK *work;
    ORB7COIN *coin;
    s32 i;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return -1;
    }

    if (obj == NULL || Orb7SlotFind(orb7CoinObj, obj) < 0) {
        return -1;
    }
    work = obj->data;
    for (i = 0, coin = work->coin; i < ORB7_COIN_MAX; i++, coin++) {
        if (coin->active == 0) {
            break;
        }
    }
    if (i >= ORB7_COIN_MAX) {
        return -1;
    }
    coin->active = 1;
    coin->mode = mode;
    coin->life = life;
    coin->time = 0;
    coin->gravity = gravity;
    coin->maxY = -1000000.0f;
    coin->alpha = 1.0f;
    coin->alphaV = 1.0f / life;
    coin->pos = *pos;
    coin->rot.y = 360.0f * Orb7Rand();
    coin->rot.x = 30.0f * (-0.5f + Orb7Rand());
    coin->rot.z = 0.0f;
    coin->scale.x = coin->scale.y = coin->scale.z = scale;
    coin->vel = *vel;
    coin->spin = 10.0f * (-0.5f + Orb7Rand());
    coin->mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 10), NULL, 1);
    BoardModelPosSetV(coin->mdl, &coin->pos);
    BoardModelRotSetV(coin->mdl, &coin->rot);
    BoardModelScaleSetV(coin->mdl, &coin->scale);
    BoardModelLayerSet(coin->mdl, 2);
    return i;
}

void Orb7CoinEffMaxYSet(ORB7EFF *obj, s32 no, float y)
{
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    if (obj != NULL && Orb7SlotFind(orb7CoinObj, obj) >= 0 && no >= 0 && no < ORB7_COIN_MAX) {
        ((ORB7COINWORK *)obj->data)->coin[no].maxY = y;
    }
}

void Orb7CoinGlowSet(ORB7EFF *obj, ORB7EFF *glow)
{
    ORB7COINWORK *work;
    s32 i;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }

    if (obj == NULL || Orb7SlotFind(orb7CoinObj, obj) < 0) {
        return;
    }
    work = obj->data;
    for (i = 0; i < ORB7_COIN_MAX; i++) {
        work->coin[i].glow = glow;
    }
}

/* bonus coins popping out of a space (MBCapsuleCoinShardEffAdd): 'num' coins thrown up and out */
void Orb7CoinShardEffAdd(ORB7EFF *obj, Vec *pos, s32 num)
{
    Vec p;
    Vec vel;
    float ang;
    float pitch;
    float spd;
    s32 i;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    ang = 360.0f * Orb7EffRand();

    for (i = 0; i < num; i++) {
        ang += 360.0f * (1.0f / num);
        p = *pos;
        p.y += 100.0f;
        pitch = 65.0f + 15.0f * Orb7EffRand();
        spd = 20.0f * (0.8f + 0.4f * Orb7EffRand());
        vel.x = spd * (sind(ang) * cosd(pitch));
        vel.z = spd * (cosd(ang) * cosd(pitch));
        vel.y = spd * sind(pitch);
        Orb7CoinEffAdd(obj, &p, &vel, 30, 0, 0.75f, 0.81666666f);
    }
}

/* ---- the space's shell cracking (capsule.c CapsuleCrackEff*) --------------------------------------
 * 200 triangles over a 10 x 10 grid of 20-unit squares, cut to a disc of radius 100 and lifted into a
 * dome. On landing the dome rises from the flat space over 18 frames, then the pieces fly outwards,
 * turning and fading (texture capsule.bin 0x2F, added on top). */

#define ORB7_CRACK_NUM 200

typedef struct orb7_crack_tri {
    /* 0x00 */ s32 active;
    /* 0x04 */ float scale;
    /* 0x08 */ float angle;
    /* 0x0C */ float angleV;
    /* 0x10 */ float fade;
    /* 0x14 */ s32 delay;
    /* 0x18 */ Vec center0;
    /* 0x24 */ Vec vtx0[3];
    /* 0x48 */ Vec vel;
    /* 0x54 */ Vec center;
    /* 0x60 */ Vec vtx[3];
    /* 0x84 */ float st[3][2];
    /* 0x9C */ GXColor color;
} ORB7CRACKTRI; /* 0xA0, as MP7 */

typedef struct orb7_crack_work {
    s16 mdl;
    s16 pad;
    s32 mode;
    s32 time;
    s32 num;
    s32 vtxNum;
    Vec *vtx;
    float *st;
    ORB7CRACKTRI *tri;
    ANIMDATA *anim;
    GXColor color;
    u32 dlSize;
    void *dl;
} ORB7CRACKWORK;

static OMOBJ *orb7CrackObj;

static void Orb7CrackEffDraw(HU3DMODEL *model, Mtx mtx)
{
    ORB7CRACKWORK *work = model->hookData;
    ORB7CRACKTRI *tri = work->tri;
    Vec *vtx = work->vtx;
    float *st = work->st;
    GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
    GXColor mat = { 0xFF, 0xFF, 0xFF, 0xFF };
    Vec v;
    float s;
    float c;
    s32 i;
    s32 k;

    if (work->mode == 0 || shadowModelDrawF != 0) {
        return;
    }
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetTevColor(GX_TEVREG2, work->color);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_C2);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_A2);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetChanAmbColor(GX_COLOR0A0, amb);
    GXSetChanMatColor(GX_COLOR0A0, mat);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_SPOT);
    HuSprTexLoad(work->anim, 0, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_BACK);
    for (i = 0; i < work->num; i++, tri++) {
        if (tri->active == 0) {
            for (k = 0; k < 3; k++, vtx++, st += 2) {
                vtx->x = vtx->y = vtx->z = 0.0f;
            }
            continue;
        }
        if (tri->angle == 0.0f) {
            for (k = 0; k < 3; k++, vtx++, st += 2) {
                PSVECScale(&tri->vtx[k], &v, tri->scale);
                PSVECAdd(&v, &tri->center, vtx);
                st[0] = tri->st[k][0];
                st[1] = tri->st[k][1];
            }
        }
        else {
            /* MP7 turns the unscaled corners here (CapsuleCrackEffDraw), kept */
            s = sind(tri->angle);
            c = cosd(tri->angle);
            for (k = 0; k < 3; k++, vtx++, st += 2) {
                vtx->x = (tri->center.x + tri->vtx[k].x * c) - tri->vtx[k].y * s;
                vtx->y = tri->center.y + tri->vtx[k].x * s + tri->vtx[k].y * c;
                vtx->z = tri->center.z + tri->vtx[k].z;
                st[0] = tri->st[k][0];
                st[1] = tri->st[k][1];
            }
        }
    }
    DCFlushRangeNoSync(work->vtx, work->vtxNum * sizeof(Vec));
    DCFlushRangeNoSync(work->st, work->vtxNum * 2 * sizeof(float));
    DCFlushRangeNoSync(work->tri, work->num * sizeof(ORB7CRACKTRI));
    PPCSync();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSETARRAY(GX_VA_POS, work->vtx, work->vtxNum * sizeof(Vec), sizeof(Vec), TRUE);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSETARRAY(GX_VA_CLR0, &work->tri->color, work->num * sizeof(ORB7CRACKTRI), sizeof(ORB7CRACKTRI), TRUE);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSETARRAY(GX_VA_TEX0, work->st, work->vtxNum * 2 * sizeof(float), 8, TRUE);
    GXCallDisplayList(work->dl, work->dlSize);
}

static void Orb7CrackEffUpdate(OMOBJ *obj)
{
    ORB7CRACKWORK *work = obj->data;
    ORB7CRACKTRI *tri;
    float t;
    s32 i;

    if (BoardIsKill() || orb7CrackObj == NULL) {
        Orb7AnimKill(work->anim);
        Hu3DModelKill(work->mdl);
        omDelObjEx(boardObjMan, obj);
        orb7CrackObj = NULL;
        return;
    }
    switch (work->mode) {
        case 1:
            for (i = 0, tri = work->tri; i < work->num; i++, tri++) {
                tri->color.a = 0x40;
                tri->center.y = 0.0f;
                tri->vtx[0].y = 0.0f;
                tri->vtx[1].y = 0.0f;
                tri->vtx[2].y = 0.0f;
            }
            Hu3DModelScaleSet(work->mdl, 0.0f, 1.0f, 0.0f);
            work->time = 0;
            work->mode++;
            break;
        case 2:
            work->time++;
            t = work->time / 6.0f;
            if (t >= 1.0f) {
                t = 1.0f;
            }
            Hu3DModelScaleSet(work->mdl, t, 1.0f, t);
            if (work->time >= 6) {
                work->time = 0;
                work->mode++;
            }
            break;
        case 3:
            work->time++;
            t = 0.055555556f * work->time;
            if (t >= 1.0f) {
                t = 1.0f;
            }
            for (i = 0, tri = work->tri; i < work->num; i++, tri++) {
                tri->color.a = 64.0f + 191.0f * t;
                tri->center.y = tri->center0.y * t;
                tri->vtx[0].y = tri->vtx0[0].y * t;
                tri->vtx[1].y = tri->vtx0[1].y * t;
                tri->vtx[2].y = tri->vtx0[2].y * t;
            }
            work->color.r = work->color.g = work->color.b = 64.0f * t;
            work->color.a = 255.0f * t;
            if (work->time >= 18) {
                work->time = 0;
                work->mode++;
            }
            break;
        case 4:
            if (work->color.a > 0x14) {
                work->color.a -= 0x14;
            }
            else {
                work->color.a = 0;
            }
            for (i = 0, tri = work->tri; i < work->num; i++, tri++) {
                if (tri->active == 0) {
                    continue;
                }
                if (tri->delay != 0) {
                    tri->delay--;
                    continue;
                }
                PSVECAdd(&tri->center, &tri->vel, &tri->center);
                tri->angle += tri->angleV;
                tri->scale -= tri->fade;
                if (tri->scale <= 0.0f) {
                    tri->active = 0;
                }
                else if (tri->scale > 1.0f) {
                    tri->color.a = 0xFF;
                }
                else {
                    tri->color.a = 255.0f * tri->scale;
                }
            }
            break;
    }
}

void Orb7CrackEffCreate(void)
{
    static const Vec corner[2][3] = {
        { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
        { { 1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f } },
    };
    static const GXColor vtxColor = { 0xFF, 0xFF, 0x80, 0x40 };
    OMOBJ *obj;
    ORB7CRACKWORK *work;
    ORB7CRACKTRI *tri;
    HU3DMODEL *model;
    float r[3];
    float x0 = -100.0f;
    float z0 = -100.0f;
    float d;
    float h;
    Vec sum;
    void *dlBuf;
    s32 gx;
    s32 gz;
    s32 n;
    s32 k;

    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7CrackEffUpdate);
    orb7CrackObj = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7CRACKWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(ORB7CRACKWORK));
    work->mdl = Hu3DHookFuncCreate(Orb7CrackEffDraw);
    Hu3DModelCameraSet(work->mdl, 1);
    Hu3DModelLayerSet(work->mdl, 3);
    model = &Hu3DData[work->mdl];
    model->hookData = work;
    work->mode = 0;
    work->num = ORB7_CRACK_NUM;
    work->vtxNum = ORB7_CRACK_NUM * 3;
    work->tri = tri = HuMemDirectMallocNum(HEAP_MODEL, work->num * sizeof(ORB7CRACKTRI), model->mallocNo);
    memset(tri, 0, work->num * sizeof(ORB7CRACKTRI));
    work->vtx = HuMemDirectMallocNum(HEAP_MODEL, work->vtxNum * sizeof(Vec), model->mallocNo);
    memset(work->vtx, 0, work->vtxNum * sizeof(Vec));
    work->st = HuMemDirectMallocNum(HEAP_MODEL, work->vtxNum * 2 * sizeof(float), model->mallocNo);
    memset(work->st, 0, work->vtxNum * 2 * sizeof(float));
    work->anim = Orb7AnimRead(0x2F);
    work->color.r = work->color.g = work->color.b = work->color.a = 0;
    for (gz = 0; gz < 10; gz++) {
        for (gx = 0; gx < 10; gx++) {
            for (n = 0; n < 2; n++, tri++) {
                tri->active = 1;
                tri->scale = 1.0f;
                tri->angle = 0.0f;
                if (BoardRandMod(0x8000) & 1) {
                    tri->angleV = 5.0f + 2.0f * Orb7Rand();
                }
                else {
                    tri->angleV = -(5.0f + 2.0f * Orb7Rand());
                }
                tri->fade = 0.035f + 0.035f * Orb7Rand();
                tri->delay = BoardRandMod(0x8000) & 0xF;
                for (k = 0; k < 3; k++) {
                    tri->vtx[k].x = x0 + 20.0f * corner[n][k].x;
                    tri->vtx[k].z = z0 + 20.0f * corner[n][k].z;
                    tri->vtx[k].y = 0.0f;
                    d = sqrtf(tri->vtx[k].x * tri->vtx[k].x + tri->vtx[k].z * tri->vtx[k].z) / 100.0f;
                    r[k] = d;
                    if (r[k] > 1.0f) {
                        d = 1.0f;
                        if (PSVECMag(&tri->vtx[k]) > 0.0f) {
                            PSVECNormalize(&tri->vtx[k], &tri->vtx[k]);
                        }
                        PSVECScale(&tri->vtx[k], &tri->vtx[k], 100.0f);
                    }
                    h = 100.0f * d;
                    tri->vtx[k].y = (10000.0f - h * h > 0.0f) ? sqrtf(10000.0f - h * h) : 0.0f;
                    tri->st[k][0] = (tri->vtx[k].x + 100.0f) / 200.0f;
                    tri->st[k][1] = (tri->vtx[k].z + 100.0f) / 200.0f;
                }
                sum = tri->vtx[0];
                PSVECAdd(&sum, &tri->vtx[1], &sum);
                PSVECAdd(&sum, &tri->vtx[2], &sum);
                PSVECScale(&sum, &tri->center, 0.333333f);
                tri->delay = BoardRandMod(0x8000) & 7;
                if (PSVECMag(&tri->center) > 0.0f) {
                    PSVECNormalize(&tri->center, &tri->vel);
                }
                PSVECScale(&tri->vel, &tri->vel, 10.0f * (0.5f + 0.5f * Orb7Rand()));
                tri->center0 = tri->center;
                for (k = 0; k < 3; k++) {
                    PSVECSubtract(&tri->vtx[k], &tri->center, &tri->vtx[k]);
                    tri->vtx0[k] = tri->vtx[k];
                }
                tri->color = vtxColor;
                if (r[0] > 1.0f && r[1] > 1.0f && r[2] > 1.0f) {
                    tri->active = 0;
                    tri->scale = 0.0f;
                }
            }
            x0 += 20.0f;
        }
        x0 = -100.0f;
        z0 += 20.0f;
    }
    dlBuf = HuMemDirectMallocNum(HEAP_MODEL, 0x10000, model->mallocNo);
    DCFlushRange(dlBuf, 0x10000);
    GXBeginDisplayList(dlBuf, 0x10000);
    GXBegin(GX_TRIANGLES, GX_VTXFMT0, work->vtxNum);
    for (n = 0; n < work->vtxNum / 3; n++) {
        for (k = 0; k < 3; k++) {
            GXPosition1x16(n * 3 + k);
            GXColor1x16(n);
            GXTexCoord1x16(n * 3 + k);
        }
    }
    work->dlSize = GXEndDisplayList();
    work->dl = HuMemDirectMallocNum(HEAP_MODEL, work->dlSize, model->mallocNo);
    memcpy(work->dl, dlBuf, work->dlSize);
    DCFlushRange(work->dl, work->dlSize);
    HuMemDirectFree(dlBuf);
}

void Orb7CrackEffKill(void)
{
    orb7CrackObj = NULL;
}

void Orb7CrackEffAdd(Vec *pos, Vec *rot)
{
    ORB7CRACKWORK *work;

    if (orb7CrackObj == NULL) {
        return;
    }
    work = orb7CrackObj->data;
    work->mode = 1;
    if (pos != NULL) {
        Hu3DModelPosSet(work->mdl, pos->x, pos->y, pos->z);
    }
    else {
        Hu3DModelPosSet(work->mdl, 0.0f, 0.0f, 0.0f);
    }
    if (rot != NULL) {
        Hu3DModelRotSet(work->mdl, rot->x, rot->y, rot->z);
    }
    else {
        Hu3DModelRotSet(work->mdl, 0.0f, 0.0f, 0.0f);
    }
}

/* ---- the trail behind a thrown orb (capsule.c CapsuleTrailEff*) -----------------------------------
 * 24 remembered positions; two strings of 24 soft sprites (capsule.bin 0x2E, added on top) are spread
 * along the last 240 units of the path (evenly over a shorter path): an outer one in the border colour
 * (alpha 32 fading) and an inner one 0.75 the size in the light border colour (alpha 64 fading).
 * MP7 draws it with its MBEffect sprites; here with the same sprite model as the other orb effects. */

#define ORB7_TRAIL_NUM 0x18

typedef struct orb7_trail_work {
    s16 mdl;
    s16 pad;
    s32 on;
    s32 head;
    Vec pos;
    Vec hist[ORB7_TRAIL_NUM];
    ANIMDATA *anim;
} ORB7TRAILWORK;

static OMOBJ *orb7TrailObj;
static const GXColor orb7TrailColor[5][2] = {
    { { 0x80, 0xFF, 0x80, 0xFF }, { 0xC0, 0xFF, 0xC0, 0xFF } },
    { { 0xFF, 0xFF, 0x80, 0xFF }, { 0xFF, 0xFF, 0xC0, 0xFF } },
    { { 0xFF, 0x80, 0x80, 0xFF }, { 0xFF, 0xC0, 0xC0, 0xFF } },
    { { 0x80, 0xFF, 0xFF, 0xFF }, { 0xC0, 0xFF, 0xFF, 0xFF } },
    { { 0xC0, 0x80, 0xFF, 0xFF }, { 0xFF, 0xC0, 0xFF, 0xFF } },
};

static void Orb7TrailEffUpdate(OMOBJ *obj)
{
    ORB7TRAILWORK *work = obj->data;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    Vec seg[ORB7_TRAIL_NUM - 1][2];
    float segLen[ORB7_TRAIL_NUM - 1];
    float segStart[ORB7_TRAIL_NUM - 1];
    Vec pt[ORB7_TRAIL_NUM];
    Vec d;
    float total;
    float at;
    s32 a;
    s32 b;
    s32 i;
    s32 j;

    if (BoardIsKill() || orb7TrailObj == NULL) {
        Hu3DModelKill(work->mdl);
        Orb7AnimKill(work->anim);
        omDelObjEx(boardObjMan, obj);
        orb7TrailObj = NULL;
        return;
    }
    if (work->on == 0) {
        return;
    }
    work->hist[work->head] = work->pos;
    total = 0.0f;
    for (i = 0; i < ORB7_TRAIL_NUM - 1; i++) {
        a = (i + work->head) % ORB7_TRAIL_NUM;
        b = (a + 1) % ORB7_TRAIL_NUM;
        PSVECSubtract(&work->hist[a], &work->hist[b], &d);
        seg[i][0] = work->hist[a];
        seg[i][1] = work->hist[b];
        segLen[i] = PSVECMag(&d);
        segStart[i] = total;
        total += segLen[i];
    }
    for (i = 0; i < ORB7_TRAIL_NUM; i++) {
        if (total <= 0.0f) {
            at = 0.0f;
        }
        else if (total <= 240.0f) {
            at = (total / 24.0f) * i;
        }
        else {
            at = 10.0f * i;
        }
        for (j = 0; j < ORB7_TRAIL_NUM - 1; j++) {
            if (at < segStart[j] + segLen[j]) {
                break;
            }
        }
        if (j < ORB7_TRAIL_NUM - 1) {
            if (segLen[j] > 0.0f) {
                PSVECSubtract(&seg[j][1], &seg[j][0], &d);
                PSVECScale(&d, &d, (at - segStart[j]) / segLen[j]);
                PSVECAdd(&seg[j][0], &d, &pt[i]);
            }
            else {
                pt[i] = seg[j][0];
            }
        }
        else {
            pt[i] = seg[ORB7_TRAIL_NUM - 2][1];
        }
    }
    data = Orb7EffDataGet(work->mdl);
    part = data->part;
    for (i = 0; i < data->num / 2; i++, part++) {
        part->pos = pt[i];
    }
    for (i = 0; i < data->num / 2; i++, part++) {
        part->pos = pt[i];
    }
    work->head--;
    if (work->head < 0) {
        work->head = ORB7_TRAIL_NUM - 1;
    }
}

void Orb7TrailEffCreate(void)
{
    OMOBJ *obj;
    ORB7TRAILWORK *work;
    ORB7EFFDATA *data;
    s32 i;

    obj = omAddObjEx(boardObjMan, -0x8000, 0x19, 0, -1, Orb7TrailEffUpdate);
    orb7TrailObj = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7TRAILWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(ORB7TRAILWORK));
    work->anim = Orb7AnimRead(0x2E);
    work->mdl = Orb7EffCreate(work->anim, ORB7_TRAIL_NUM * 2);
    Hu3DModelLayerSet(work->mdl, 5);
    data = Orb7EffDataGet(work->mdl);
    data->blend = 1;
    data->attr = ORB7_EFF_NOTEX;
    for (i = 0; i < data->num; i++) {
        data->part[i].active = 0;
        data->part[i].scale = 0.0f;
    }
    work->on = 0;
    work->head = 0;
}

void Orb7TrailEffKill(void)
{
    orb7TrailObj = NULL;
}

void Orb7TrailEffAdd(Vec *pos, s32 orb)
{
    ORB7TRAILWORK *work;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 cls = (Orb7BorderKind(orb) >= 0) ? Orb7BorderKind(orb) : 0;
    float t;
    s32 i;

    if (orb7TrailObj == NULL) {
        return;
    }
    work = orb7TrailObj->data;
    for (i = 0; i < ORB7_TRAIL_NUM; i++) {
        work->hist[i] = *pos;
    }
    work->pos = *pos;
    data = Orb7EffDataGet(work->mdl);
    part = data->part;
    for (i = 0; i < data->num / 2; i++, part++) {
        t = i / 24.0f;
        part->active = 1;
        part->scale = 100.0f * (0.9f + -0.49999997f * t);
        part->pos = *pos;
        part->color = orb7TrailColor[cls][0];
        part->color.a = 32.0f * (1.0f - t);
    }
    for (i = 0; i < data->num / 2; i++, part++) {
        t = i / 24.0f;
        part->active = 1;
        part->scale = 0.75f * (100.0f * (0.9f + -0.49999997f * t));
        part->pos = *pos;
        part->color = orb7TrailColor[cls][1];
        part->color.a = 64.0f * (1.0f - t);
    }
    work->on = 1;
}

void Orb7TrailEffPosSet(Vec *pos)
{
    if (orb7TrailObj != NULL) {
        ((ORB7TRAILWORK *)orb7TrailObj->data)->pos = *pos;
    }
}

/* ---- board player moves (MP7 MBPlayerCommonMotionCreate: CharMotDirTbl[char] | CharMotNoTbl[n]) ----
 * MP7's common move n is MP7 mariomot file CharMotNoTbl[n]; every one is a copy of a mario.bin file
 * (orb7mot_tbl.h mp7MotCommonTbl). Where MP4 has the same move the character's own MP4 move is used,
 * else MP7's move refitted to the MP4 character (data/mp7mot_<hero>.bin, DATADIR_MP7MOT0 + character,
 * guest and Lancelot files aliased by chrman.c), else the idle. Same rule as the MP7 minigames
 * (lib/mp7data.c Mp7MotDataNum). */

#include "game/board/orb7mot_tbl.h"

static const u8 orb7CharMotNoTbl[30] = {
    0x00, 0x00, 0x01, 0x02, 0x18, 0x03, 0x04, 0x0B, 0x27, 0x1D, 0x1E, 0x15, 0x2A, 0x07, 0x21,
    0x13, 0x28, 0x29, 0x1C, 0x22, 0x17, 0x23, 0x24, 0x25, 0x26, 0x1B, 0x19, 0x1A, 0x11, 0x00,
};

static s32 Orb7Mp7FileMotNum(s32 player, s32 file);

/* v17z249 (Kyle 12-12, Donkey Kong used a Zap Orb: OSPanic data.c "File Open Error (00cd0062)"): only
   data/mp7mot_mario.bin was checked, then every character's data/mp7mot_<hero>.bin was read. There is no
   mp7mot_donkey.bin (DK is not an MP7 player; tools/mp7/make_mp7mot.py makes none), so DK's MP7 moves
   opened a missing file. Same per-character check as the MP7 minigames (lib/mp7data.c Mp7MotArcPresent):
   a guest's own file (chrman.c alias) counts, a guest without one gets the MP4 move, else the hero's file
   must be on the disc. */
static const char *orb7Mp7MotArcName[8] = {
    "data/mp7mot_mario.bin", "data/mp7mot_luigi.bin", "data/mp7mot_peach.bin", "data/mp7mot_yoshi.bin",
    "data/mp7mot_wario.bin", "data/mp7mot_donkey.bin", "data/mp7mot_daisy.bin", "data/mp7mot_waluigi.bin",
};
static s8 orb7Mp7MotArcState[8]; /* 0 unknown, 1 on the disc, 2 missing */

static BOOL Orb7Mp7MotArcPresent(s32 chr)
{
    if (chr < 0 || chr >= 8) {
        return FALSE;
    }
    if (HuDataDirAliasCheck(DATADIR_MP7MOT0 + (chr << 16))) {
        return TRUE;
    }
    if (CharGuestGet(chr) >= 0 && CharGuestGet(chr) < CHAR_GUEST_MAX) {
        return FALSE;
    }
    if (orb7Mp7MotArcState[chr] == 0) {
        orb7Mp7MotArcState[chr] = (DVDConvertPathToEntrynum((char *)orb7Mp7MotArcName[chr]) >= 0) ? 1 : 2;
    }
    return orb7Mp7MotArcState[chr] == 1;
}

s32 Orb7MotDataNum(s32 player, s32 n)
{
    s32 file;

    if (n < 0 || n >= 30) {
        return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
    }
    file = orb7CharMotNoTbl[n];
    if (file >= (s32)(sizeof(mp7MotCommonTbl) / sizeof(mp7MotCommonTbl[0]))) {
        return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
    }
    return Orb7Mp7FileMotNum(player, mp7MotCommonTbl[file]);
}

/* MP7 MBPlayerMotionCreate with a mario.bin file (0xAA00nn) or a mariomot.bin one (0xB000nn, = mario.bin
   file mp7MotCommonTbl[nn]), turned into the player's move as Orb7MotDataNum does */
static s32 Orb7Mp7PlayerMotionCreate(s32 player, s32 mp7Data)
{
    s32 file = mp7Data & 0xFFFF;

    if ((mp7Data >> 16) == 0xB0) {
        if (file >= (s32)(sizeof(mp7MotCommonTbl) / sizeof(mp7MotCommonTbl[0]))) {
            return BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, 0));
        }
        file = mp7MotCommonTbl[file];
    }
    return BoardPlayerMotionCreate(player, Orb7Mp7FileMotNum(player, file));
}

static s32 Orb7Mp7FileMotNum(s32 player, s32 file)
{
    s32 chr = GWPlayer[player].character;
    s32 mp4No;

    if (file < 0 || file >= (s32)(sizeof(mp7MotMp4Tbl) / sizeof(mp7MotMp4Tbl[0]))) {
        return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
    }
    mp4No = mp7MotMp4Tbl[file];
    if (mp4No >= 0) {
        return DATA_MAKE_NUM(DATADIR_MARIOMOT, mp4No);
    }
    if (Orb7Mp7MotArcPresent(chr)) {
        return DATA_MAKE_NUM(DATADIR_MP7MOT0, file) + (chr << 16);
    }
    return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
}

s32 Orb7PlayerMotionCreate(s32 player, s32 n)
{
    return BoardPlayerMotionCreate(player, Orb7MotDataNum(player, n));
}

/* v17z316: MP6 mbPlayerMotionCreate(player, 0x9300kk / 0x8E00kk) for the MP6 orbs: the character's own MP6 move
   from data/mp6rt.bin (1000 + 64 * slot + j, j = place in orb6RtMoves[] = tools/mp6/make_mp6rt.py MOVES, have-bits
   in file 999, as w01Dll Mp6PlayerMotionCreate); a character MP6 does not have (Donkey Kong, Birdo, Dry Bones,
   Bowser) or a missing file takes the MP7 move 'mp7n' (orb7CharMotNoTbl, MP7 numbers these moves the same way) */
#define ORB6RT_PER 64
static const u16 orb6RtMoves[] = {
    0x9300, 0x9301, 0x9302, 0x9303, 0x9304, 0x9316, 0x9306, 0x9307, 0x9318, 0x932E, 0x930B, 0x9324, 0x9325, 0x9349, 0x9314,
    0x9310, 0x9311, 0x9312, 0x9313, 0x9317, 0x931A, 0x9322, 0x9323, 0x9342, 0x934A, 0x935E,
    0x8E15, 0x8E21, 0x8E22, 0x8ED9,
    0x930A, 0x9319, 0x931E, 0x9362, 0x9363, 0x9364, 0x936E,
    0x9308, 0x9309, 0x9346, 0x9347,
    0x9331, 0x9338, 0x8ED6, 0x8ED8,
    0x9328, 0x933F, 0x9343, 0x9344, 0x9345, 0x9348, 0x934E, 0x8E25, /* v17z316 the orbs */
};
static u8 *orb6RtHave;

s32 Orb6PlayerMotionCreate(s32 player, s32 num, s32 mp7n)
{
    s32 mot = Orb6PlayerMotionTry(player, num);

    if (mot >= 0) {
        return mot;
    }
    if (mp7n >= 0) {
        return Orb7PlayerMotionCreate(player, mp7n);
    }
    return BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, 0));
}

/* -1 when the character has no MP6 file for this move (the caller picks the stand-in) */
s32 Orb6PlayerMotionTry(s32 player, s32 num)
{
    u16 key = (u16)(((num >> 8) & 0xFF00) | (num & 0xFF));
    s32 c = GWPlayer[player].character;
    s32 slot = -1;
    s32 g;
    s32 j;

    if (c >= 0 && c < 8) {
        g = CharGuestGet(c);
        slot = (g >= 0 && g < CHAR_GUEST_MAX) ? 8 + g : c;
    }
    for (j = 0; j < (s32)(sizeof(orb6RtMoves) / sizeof(orb6RtMoves[0])); j++) {
        if (orb6RtMoves[j] == key) {
            break;
        }
    }
    if (orb6RtHave == NULL) {
        u8 *have = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_MP6RT, 999), HU_MEMNUM_OVL, HEAP_HEAP);

        if (have != NULL && have[0] == 0 && have[1] == 0 && have[2] == 0 && have[3] == 0) {
            HuMemDirectFree(have); /* a stub: no mp6rt.bin moves */
            have = NULL;
        }
        orb6RtHave = have;
    }
    if (orb6RtHave != NULL && slot >= 0 && slot < 16 && j < (s32)(sizeof(orb6RtMoves) / sizeof(orb6RtMoves[0]))
        && (orb6RtHave[ORB6RT_PER / 8 * slot + (j >> 3)] & (1 << (j & 7)))) {
        return BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MP6RT, 1000 + ORB6RT_PER * slot + j));
    }
    return -1;
}

/* MP6 mbPlayerMotionShiftSet / mbPlayerMotionSet standard moves 1-15 (charMotNoTbl = orb6RtMoves[0..14]): the
   character's MP6 file, made once per player and board; else MP4's board move of the same slot (as w01Dll
   Mp6PlayerStdMotion) */
static s16 orb6StdMot[4][16];
static s8 orb6StdMotInit;

s32 Orb6StdMotion(s32 player, s32 std)
{
    s32 i;
    s32 j;

    if (!orb6StdMotInit) {
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 16; j++) {
                orb6StdMot[i][j] = -2;
            }
        }
        orb6StdMotInit = TRUE;
    }
    if (std <= 1 || std > 15 || player < 0 || player > 3) {
        return 1; /* idle: MP4's own, the move the board goes on with */
    }
    if (orb6StdMot[player][std] == -2) {
        orb6StdMot[player][std] = Orb6PlayerMotionTry(player, 0x930000 | (orb6RtMoves[std - 1] & 0xFF));
    }
    return (orb6StdMot[player][std] >= 0) ? orb6StdMot[player][std] : std;
}

/* the board went away: the have-bits went with HU_MEMNUM_OVL, the moves with the players' models */
void Orb6PlayerMotionReset(void)
{
    orb6RtHave = NULL;
    orb6StdMotInit = FALSE;
}

/* v17z267: MP7 MBPlayerMotionCreate for board RELs (Pyramid Park's Chain Chomp ride, MP7 move 0xAA0044) */
s32 Orb7Mp7MotionCreate(s32 player, s32 mp7Data)
{
    return Orb7Mp7PlayerMotionCreate(player, mp7Data);
}

/* MP7 MBPlayerRotateStart + MBPlayerRotateCheck: turn to 'deg' the short way over 'time' frames */
void Orb7PlayerRotate(s32 player, float deg, s32 time)
{
    Vec rot;
    float from;
    s32 i;

    BoardPlayerRotGet(player, &rot);
    from = rot.y;
    for (i = 1; i <= time; i++) {
        BoardPlayerRotYSet(player, Orb7AngleSumLerp((float)i / time, from, deg));
        HuPrcVSleep();
    }
}

static void Orb7PlayerShiftWait(s32 player)
{
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((BoardModelMotionShiftIDGet(BoardPlayerModelGet(player)) != -1) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
}

/* the right hand ("a-itemhook-r"; the Bowser guest/Lancelot models name theirs differently). Hu3D
   matches object names after MakeObjectName (the part after the first '-'). */
extern char *MakeObjectName(char *name);
extern s32 BoardModelMtxGet(s16 model, Mtx *dst);

static char *Orb7HandHookGet(s32 player)
{
    static char *names[] = { "a-itemhook-r", "itemhook_R", "Sword_Point_R" };
    HU3DMODEL *model = &Hu3DData[BoardModelIDGet(BoardPlayerModelGet(player))];
    HSFOBJECT *obj;
    char want[64];
    s32 i;
    s32 j;

    if (model->hsf == NULL) {
        return NULL;
    }
    for (i = 0; i < 3; i++) {
        strncpy(want, MakeObjectName(names[i]), sizeof(want) - 1);
        want[sizeof(want) - 1] = 0;
        for (j = 0, obj = model->hsf->object; j < model->hsf->objectNum; j++, obj++) {
            if (obj->constData != NULL && strcmp(obj->name, want) == 0) {
                return names[i];
            }
        }
    }
    return NULL;
}

/* v17z316: MP6 CharModelItemHookGet(char, 4, 0) (the right hand) for the MP6 orbs */
char *Orb6PlayerHandHookGet(s32 player)
{
    return Orb7HandHookGet(player);
}

static void Orb7HandPosGet(s32 player, Vec *out)
{
    s16 mdlId = BoardModelIDGet(BoardPlayerModelGet(player));
    char *hook = Orb7HandHookGet(player);
    Mtx m;

    Hu3DMotionCalc(mdlId);
    if (hook == NULL) {
        BoardPlayerPosGet(player, out);
        out->y += 100.0f;
        return;
    }
    Hu3DModelObjMtxGet(mdlId, hook, m);
    out->x = m[0][3];
    out->y = m[1][3];
    out->z = m[2][3];
}

/* ---- MP7 MBCapsuleBonusCoinGet: coins found in a used orb, by the orb's class (CapsuleData +0x1C:
 * self/character 0, space 1, roadblock 2) and the player's CPU level --------------------------------- */
s32 Orb7BonusCoinGet(s32 player, s32 orb)
{
    s32 dif = GWPlayer[player].diff & 3;
    s32 coins = 0;

    if (Item5On()) {
        return 0; /* MP5 capsules hide no coins */
    }
    switch (OrbKindGet(orb)) {
        case ORB_KIND_SPACE:
            if (100.0f * Orb7Rand() < 40.0f + dif * 10) {
                coins = BoardRandMod(dif / 2 + 2) + 3;
                if (coins > 5) {
                    coins = 5;
                }
            }
            break;
        case ORB_KIND_ROADBLOCK:
            if (100.0f * Orb7Rand() < 30.0f + dif * 10) {
                coins = BoardRandMod(dif / 2 + 2) + 2;
                if (coins > 4) {
                    coins = 4;
                }
            }
            break;
        default:
            if (100.0f * Orb7Rand() < 20.0f + dif * 10) {
                coins = BoardRandMod(dif / 2 + 2) + 1;
                if (coins > 3) {
                    coins = 3;
                }
            }
            break;
    }
    return coins;
}

/* ---- the orb landing on its space (capsule.c CapsuleThrowMasuSet / Exec / WaitMain) ---------------- */

static ORB7EFF *orb7ThrowGlow;   /* CapsuleGlowEff: sparks behind the flying orb */
static ORB7EFF *orb7ThrowRing;   /* CapsuleRingEff */
static ORB7EFF *orb7ThrowStar;   /* CapsuleStarEff */
static ORB7EFF *orb7ThrowShoot;  /* CapsuleLightEff */
static ORB7EFF *orb7ThrowCoin;   /* CapsuleThrowMasuEff: the bonus coins */
static ORB7EFF *orb7ThrowBurst;  /* CapsuleThrowEff: the landing burst (glow, picture 0x3D 1 x 6) */

static void Orb7ThrowMasuSet(s32 space, s32 orb)
{
    Vec pos;
    Vec rot;

    if (space > 0) {
        BoardSpacePosGet(0, space, &pos);
        BoardSpaceRotGet(0, space, &rot);
    }
    orb7ThrowGlow = Orb7GlowEffCreate2();
    orb7ThrowRing = Orb7RingEffCreate();
    orb7ThrowStar = Orb7StarEffCreate(0.0f, 0.02f);
    if (space > 0) {
        Orb7StarEffTransformSet(orb7ThrowStar, &pos, &rot, NULL);
    }
    orb7ThrowShoot = Orb7ShootEffCreate();
    if (space > 0) {
        Orb7ShootEffTransformSet(orb7ThrowShoot, &pos, &rot, NULL);
    }
    orb7ThrowCoin = Orb7CoinEffCreate();
    orb7ThrowBurst = Orb7GlowEffCreate2();
    Orb7GlowEffAnimSet2(orb7ThrowBurst, 0x3D, 1, 6);
    Orb7TrailEffCreate();
    Orb7CrackEffCreate();
}

/* the space cracks, rings open, star streaks and sparks burst; at frame 20 the orb is set on the space;
   bonus coins pop out one by one. Returns the bonus coins (0 when 'bonus' is FALSE). */
static s32 Orb7ThrowMasuExec(s32 space, s32 orb, s32 player, BOOL bonus)
{
    GXColor color;
    Vec pos;
    Vec rot;
    Vec center;
    Vec scale;
    Vec zero;
    Vec rotA;
    Vec rotB;
    Vec dir;
    float fade;
    float f;
    s32 coins;
    s32 left;
    s32 delay;
    s32 num;
    s32 t;
    s32 frames = 0; /* audit 12-11 */
    s32 i;
    s32 no;

    if (bonus) {
        coins = Orb6On() ? Orb6BonusCoinGet(player, orb) : Orb7BonusCoinGet(player, orb); /* MP6 mbCapBonusCoinNumGet */
        left = coins;
        delay = 30;
    }
    else {
        coins = left = delay = 0;
    }
    zero.x = zero.y = zero.z = 0.0f;
    BoardSpacePosGet(0, space, &pos);
    BoardSpaceRotGet(0, space, &rot);
    Orb7CrackEffAdd(&pos, &rot);
    center = pos;
    rot.x = -90.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    scale.x = 2.0f;
    scale.y = 4.0f;
    scale.z = 100.0f * (1.0f + 0.25f * Orb7Rand());
    Orb7EffColorSet(&color, BoardRandMod(0x8000));
    Orb7RingEffAdd(orb7ThrowRing, &pos, &rot, &scale, 3, 15, 1, &color);
    for (t = 0; (t <= 60 || left > 0) && frames++ < 900; t++) { /* audit: capped */
        if (t > 60) {
            t = 60;
        }
        if (t == 20) {
            OrbMasuSet(space, orb, player);
            if (Orb6On()) {
                HuAudMp6FXPlay(0x408); /* MP6 CapEffThrowMasu: with mbCapMasuCapsuleSet */
            }
        }
        if (t == 10 || t == 20) {
            BoardSpacePosGet(0, space, &pos);
            rot.x = -90.0f;
            rot.y = 0.0f;
            rot.z = 0.0f;
            scale.x = 2.0f;
            scale.y = 6.0f;
            scale.z = 100.0f * (1.0f + 0.25f * Orb7EffRand());
            Orb7EffColorSet(&color, (s32)(Orb7EffRand() * 32767.0f));
            Orb7RingEffAdd(orb7ThrowRing, &pos, &rot, &scale, 3, 10, 2, &color);
        }
        delay--;
        if (delay <= 0 && left > 0) {
            BoardSpacePosGet(0, space, &pos);
            Orb7CoinShardEffAdd(orb7ThrowCoin, &pos, 1);
            left--;
            delay = 3.0f * Orb7EffRand();
        }
        if (space > 0) {
            BoardSpacePosGet(0, space, &pos);
            BoardSpaceRotGet(0, space, &rot);
            Orb7StarEffTransformSet(orb7ThrowStar, &pos, &rot, NULL);
            Orb7ShootEffTransformSet(orb7ThrowShoot, &pos, &rot, NULL);
        }
        fade = cosd(90.0f * (t / 60.0f));
        for (i = 0; i < 2.0f * fade; i++) {
            rotA.x = 180.0f * (Orb7EffRand() - 0.5f);
            rotA.y = 360.0f * (Orb7EffRand() - 0.5f);
            rotA.z = 180.0f * (Orb7EffRand() - 0.5f);
            rotB.x = rotA.x + 45.0f * (Orb7EffRand() - 0.5f);
            rotB.y = rotA.y + 45.0f * (Orb7EffRand() - 0.5f);
            rotB.z = rotA.z + 45.0f * (Orb7EffRand() - 0.5f);
            f = Orb7EffRand();
            Orb7StarEffAdd(orb7ThrowStar, &zero, &rotA, &rotB, (s32)(20.0f + 5.0f * Orb7EffRand()), 200.0f * (1.0f + f));
        }
        Orb7StarEffAlphaSet(orb7ThrowStar, fade);
        f = cosd(90.0f * ((t - 10) / 60.0f));
        f = f * f;
        if (t < 10) {
            num = 0;
        }
        else if (t < 15) {
            num = 0x10;
        }
        else {
            num = 3.0f * f;
        }
        for (i = 0; i < num; i++) {
            pos.x = center.x + f * (0.5f * (100.0f * (Orb7EffRand() - 0.5f)));
            pos.y = center.y + f * (0.5f * (100.0f * Orb7EffRand()));
            pos.z = center.z + f * (0.5f * (100.0f * (Orb7EffRand() - 0.5f)));
            PSVECSubtract(&pos, &center, &dir);
            if (PSVECMag(&dir) <= 0.0f) {
                dir.y = 1.0f;
            }
            PSVECScale(&dir, &dir, 0.45f * (1.0f + 0.5f * Orb7Rand()));
            Orb7EffColorSet(&color, (s32)(Orb7EffRand() * 32767.0f));
            {
                float life = 45.0f * (0.2f + Orb7EffRand());
                float sz = fade * (100.0f * (0.5f + 0.025f * Orb7EffRand()));
                float spin = 0.1f * Orb7EffRand();

                no = Orb7GlowEffAdd(orb7ThrowBurst, &pos, &dir, (s32)life, &color, sz, spin, 0.97999996f);
            }
            if (no >= 0) {
                Orb7GlowEffSzeSet(orb7ThrowBurst, no, -1);
            }
        }
        HuPrcVSleep();
        if (t == 60 && left <= 0) {
            break;
        }
    }
    return coins;
}

static void Orb7ThrowMasuWait(BOOL wait)
{
    s32 t;

    if (wait) {
        for (t = 0; (t < 0x12 || Orb7CoinEffNumGet(orb7ThrowCoin) > 0 || Orb7GlowEffDispGet(orb7ThrowGlow) > 0) && t < 900; t++) { /* audit: capped */
            HuPrcVSleep();
        }
    }
    if (orb7ThrowGlow != NULL) {
        Orb7GlowEffKill(orb7ThrowGlow);
    }
    orb7ThrowGlow = NULL;
    if (orb7ThrowRing != NULL) {
        Orb7RingEffKill(orb7ThrowRing);
    }
    orb7ThrowRing = NULL;
    if (orb7ThrowStar != NULL) {
        Orb7StarEffKill(orb7ThrowStar);
    }
    orb7ThrowStar = NULL;
    if (orb7ThrowShoot != NULL) {
        Orb7ShootEffKill(orb7ThrowShoot);
    }
    orb7ThrowShoot = NULL;
    if (orb7ThrowCoin != NULL) {
        Orb7CoinEffKill(orb7ThrowCoin);
    }
    orb7ThrowCoin = NULL;
    if (orb7ThrowBurst != NULL) {
        Orb7GlowEffKill(orb7ThrowBurst);
    }
    orb7ThrowBurst = NULL;
    Orb7CrackEffKill();
    Orb7TrailEffKill();
}

/* MP6 mbCapAutoThrow(pos, pos, pos, owner, space, orb, 1, 1.0) as Kamek calls it: with the flight part
   at 1.0 there is no flight, no camera, no trail, no wipe; the throw effects are made, sound 0x407, the
   space takes the orb for 'owner' (CapEffThrowMasu, no bonus coins), 18 frames, wait for the coins and
   sparks, all killed. (CapThrowEndWin only talks for orbs 0x1E / 0x2B.) */
void Orb6AutoThrowLand(s32 owner, s32 space, s32 orb)
{
    Orb7ThrowMasuSet(space, orb);
    HuAudMp6FXPlay(0x407);
    Orb7ThrowMasuExec(space, orb, owner, FALSE);
    Orb7ThrowMasuWait(TRUE);
}

/* ---- the throw (capsule.c MBCapsuleThrow, CapsuleThrowMain) ----------------------------------------
 * The orb floats in above the player and curls into the right hand over 45 frames (sound 0x441), the
 * player turns to the space and winds up (MP7 common move 0x11, sound 0x454); at 35% of the move the
 * orb leaves the hand on a spline through the hand, an apex over the middle of the way and the space
 * (sound 0x455 while it flies, spinning, with a trail and sparks in its border colour; the camera
 * rides 3/4 of the way from the straight line to the orb). On landing (sound 0x428, rumble) the space
 * cracks open and the orb is set (Orb7ThrowMasuExec). MP7 tries 48 apex spots against the board's
 * collision so the arc clears walls (CapsuleThrowEffDraw, throwFrameTbl); MP4 boards have no such
 * collision data, so the first spot (the middle, MP7's usual pick) is always taken.
 * Returns the bonus coins found (the caller gives them, MBCapsuleCoinGive). */

typedef struct orb7_throw_work {
    s32 player;
    s32 space;
    s32 orb;
    s32 coins;
    BOOL done;
} ORB7THROWWORK;

static HUPROCESS *orb7ThrowProc;

void Orb6DissolveIn(s32 time);

/* MP6 mbCapColorGet (capsuleData +0x14): 0 self 1 space 2 roadblock 3 kept -> capsulePlayerThrowColorTbl
   (the same first four colours as MP7's table) */
static s32 Orb6ThrowColorGet(s32 orb)
{
    s32 kind = OrbKindGet(orb);

    return (kind == ORB_KIND_PASSIVE) ? 3 : (kind >= 0 && kind <= 2) ? kind : 0;
}

static void Orb7ThrowMain(void)
{
    ORB7THROWWORK *work = HuPrcCurrentGet()->user_data;
    s32 player = work->player;
    s16 playerMdl = BoardPlayerModelGet(player);
    s32 orbMdl;
    s16 focusMdl;
    s16 flyMdl;
    s32 mot;
    s32 slot;
    s32 fx;
    s32 frames;
    char *hook;
    float motTime;
    float maxTime;
    float apexH;
    float t;
    float s;
    float scale0;
    float sz;
    float x[3];
    float y[3];
    float z[3];
    Vec start;
    Vec target;
    Vec apex;
    Vec rot0;
    Vec d;
    Vec pos;
    Vec hand;
    Vec orbPos;
    Vec line;
    Vec cam;
    Vec axis;
    Vec vel;
    Vec offset;
    Mtx rm;
    Mtx mm;
    GXColor color;
    static const GXColor glowColor[5] = {
        { 0xC0, 0xFF, 0xC0, 0xFF }, { 0xFF, 0xFF, 0xC0, 0xFF }, { 0xFF, 0xC0, 0xC0, 0xFF },
        { 0xC0, 0xFF, 0xFF, 0xFF }, { 0xC0, 0x80, 0xFF, 0xFF },
    };
    s32 cls = (Orb7BorderKind(work->orb) >= 0) ? Orb7BorderKind(work->orb) : 0;
    s32 i;
    float zoom0 = BoardCameraZoomGet(); /* v17z255: the view the Dice Block had, given back at the end */

    /* v17z316 MP6 CapPlayerThrow: the same scene; sounds 0x410 / 0x405 / 0x406 / 0x407, the orb starts at 1.2,
       glow colour by mbCapColorGet (capsulePlayerThrowColorTbl), glow size 100 x (0.2 + 0.025 r) */
    BOOL mp6 = Orb6On();

    Orb7ThrowMasuSet(work->space, work->orb);
    mot = mp6 ? Orb6PlayerMotionCreate(player, 0x93005E, 0x11) : Orb7PlayerMotionCreate(player, 0x11); /* MP6 0x93005E */
    HuPrcVSleep();
    Orb7SelFocusSet(player, work->orb, &orbMdl, &slot);
    Orb7SelResultReset(player);
    BoardPlayerPosGet(player, &pos);
    BoardModelPosSet(orbMdl, pos.x, pos.y + 250.0f, pos.z);
    if (mp6) {
        BoardModelScaleSet(orbMdl, 1.2f, 1.2f, 1.2f);
    }
    BoardModelLayerSet(orbMdl, mp6 ? 6 : 4); /* v17z396: MP6 keeps the held orb over the spaces (Orb6PosMain) */
    focusMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 10), NULL, 0);
    BoardModelVisibilitySet(focusMdl, 0);
    Orb7PlayerShiftWait(player);

    /* where the hand is at the release: pose the throw at 35% for a moment */
    motTime = BoardModelMotionTimeGet(playerMdl);
    BoardPlayerRotGet(player, &rot0);
    BoardSpacePosGet(0, work->space, &target);
    BoardPlayerPosGet(player, &start);
    PSVECSubtract(&target, &start, &d);
    BoardPlayerRotSet(player, 0.0f, atan2d(d.x, d.z), 0.0f);
    BoardModelMotionStart(playerMdl, mot, 0);
    BoardPlayerMotionTimeSet(player, 0.35f * BoardPlayerMotionMaxTimeGet(player));
    Orb7HandPosGet(player, &start);
    BoardModelMotionStart(playerMdl, 1, 0x40000001);
    BoardModelMotionTimeSet(playerMdl, motTime);
    BoardPlayerRotSetV(player, &rot0);
    Hu3DMotionCalc(BoardModelIDGet(playerMdl));
    HuPrcVSleep();

    BoardSpacePosGet(0, work->space, &target);
    target.y += 20.0f;
    PSVECSubtract(&target, &start, &d);
    apexH = 50.0f + 0.1f * PSVECMag(&d);
    if (apexH > 700.0f) {
        apexH = 700.0f;
    }
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    BoardCameraMotionStartEx(playerMdl, NULL, &offset, 2500.0f, -1.0f, 30);
    if (mp6 && !GWPlayer[player].com) {
        Orb6DissolveIn(15); /* MP6 CapPlayerThrow: the picker ended with a dissolve out (mbWipeDissolveFadeInTime 15) */
    }

    /* the orb curls into the hand */
    BoardModelPosGet(orbMdl, &orbPos);
    if (mp6) {
        HuAudMp6FXPlay(0x410);
    }
    else {
        Orb7FXPlay(0x441);
    }
    BoardModelScaleGet(orbMdl, &pos);
    scale0 = pos.x;
    for (i = 0; i < 45; i++) {
        Orb7HandPosGet(player, &hand);
        t = sind(90.0f * (i / 45.0f));
        s = 100.0f * sind(180.0f * t);
        pos.x = orbPos.x + t * (hand.x - orbPos.x) + s * sind(180.0f - 270.0f * t);
        pos.y = orbPos.y + t * (hand.y - orbPos.y);
        pos.z = orbPos.z + t * (hand.z - orbPos.z) + s * cosd(180.0f - 270.0f * t);
        sz = scale0 + t * ((0.35f + 0.85f * cosd(90.0f * t)) - scale0);
        BoardModelPosSetV(orbMdl, &pos);
        BoardModelScaleSet(orbMdl, sz, sz, sz);
        HuPrcVSleep();
    }
    hook = Orb7HandHookGet(player);
    if (hook != NULL) {
        BoardModelHookSet(playerMdl, hook, orbMdl);
    }
    PSVECSubtract(&target, &start, &d);
    Orb7PlayerRotate(player, atan2d(d.x, d.z), 15);

    /* the arc (CapsuleThrowEffDraw with throwFrameTbl[0] = { 0.5, 0, 0, 0 }) */
    PSVECSubtract(&target, &start, &apex);
    PSVECScale(&apex, &apex, 0.5f);
    PSVECAdd(&apex, &start, &apex);
    if (apex.y < start.y) {
        apex.y = start.y;
    }
    else if (apex.y < target.y) {
        apex.y = target.y;
    }
    apex.y += apexH;
    PSVECSubtract(&apex, &start, &d);
    t = PSVECMag(&d);
    PSVECSubtract(&target, &apex, &d);
    frames = (t + PSVECMag(&d)) / 25.0f;
    if (frames < 24) {
        frames = 24;
    }

    /* wind up and let go at 35% of the move */
    BoardPlayerMotionShiftSet(player, mot, 0.0f, 8.0f, 0);
    if (mp6) {
        HuAudMp6FXPlay(0x405);
    }
    else {
        Orb7FXPlay(0x454);
    }
    Orb7PlayerShiftWait(player);
    maxTime = BoardPlayerMotionMaxTimeGet(player);
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((BoardPlayerMotionTimeGet(player) <= 0.35f * maxTime) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    Orb7HandPosGet(player, &start);
    if (hook != NULL) {
        BoardModelHookObjReset(playerMdl, hook);
    }
    BoardModelVisibilitySet(orbMdl, 0);
    flyMdl = Orb7MdlCreate(work->orb);
    BoardPlayerPosGet(player, &pos);
    BoardModelPosSet(flyMdl, pos.x, pos.y + 100.0f, pos.z);
    BoardModelScaleSet(flyMdl, 0.5f, 0.5f, 0.5f);
    BoardModelLayerSet(flyMdl, 6);
    Orb7TrailEffAdd(&start, work->orb);
    x[0] = start.x;
    y[0] = start.y;
    z[0] = start.z;
    x[1] = apex.x;
    y[1] = apex.y;
    z[1] = apex.z;
    x[2] = target.x;
    y[2] = target.y;
    z[2] = target.z;
    Orb7SplineSet(x, y, z, 3);
    fx = mp6 ? HuAudMp6FXPlay(0x406) : Orb7FXPlay(0x455);
    BoardCameraTargetModelSet(focusMdl);
    for (i = 1; i <= frames; i++) {
        t = (float)i / frames;
        PSVECSubtract(&target, &start, &d);
        PSVECScale(&d, &d, t);
        PSVECAdd(&start, &d, &line);
        Orb7SplineCalc(x, y, z, &pos, 3, t);
        PSVECSubtract(&pos, &line, &cam);
        PSVECScale(&cam, &cam, 0.75f);
        PSVECAdd(&line, &cam, &cam);
        BoardModelPosSetV(flyMdl, &pos);
        BoardModelScaleSet(flyMdl, 0.5f, 0.5f, 0.5f);
        PSVECSubtract(&target, &start, &d);
        axis.x = d.z;
        axis.y = 0.0f;
        axis.z = -d.x;
        if (PSVECMag(&axis) <= 0.0f) {
            axis.z = 1.0f;
        }
        PSMTXRotAxisRad(rm, &axis, 0.1f);
        BoardModelMtxGet(flyMdl, &mm);
        PSMTXConcat(rm, mm, mm);
        BoardModelMtxSet(flyMdl, &mm);
        Orb7TrailEffPosSet(&pos);
        BoardModelPosSetV(focusMdl, &cam);
        if (orb7ThrowGlow != NULL) {
            Vec gp;

            gp.x = pos.x + 0.75f * (100.0f * (0.5f - Orb7Rand()));
            gp.y = pos.y + 0.75f * (100.0f * (0.5f - Orb7Rand()));
            gp.z = pos.z + 0.75f * (100.0f * (0.5f - Orb7Rand()));
            vel.x = vel.y = vel.z = 0.0f;
            color = mp6 ? glowColor[Orb6ThrowColorGet(work->orb)] : glowColor[cls];
            color.a = 192.0f + 63.0f * Orb7Rand();
            {
                float k9 = 1.0f + 0.25f * Orb7Rand();
                float k10 = (mp6 ? 0.2f : 0.3f) + 0.025f * Orb7Rand();
                s32 life = 60.0f * (1.0f + Orb7Rand());

                Orb7GlowEffAdd(orb7ThrowGlow, &gp, &vel, life, &color, 100.0f * k10, 0.05f * k9, -0.025f);
            }
        }
        HuPrcVSleep();
    }
    if (fx != -1) {
        HuAudFXStop(fx);
    }
    if (mp6) {
        HuAudMp6FXPlay(0x407);
    }
    else {
        Orb7FXPlay(0x428);
    }
    pos = target;
    pos.y -= 10000.0f;
    Orb7TrailEffPosSet(&pos);
    BoardModelVisibilitySet(orbMdl, 0);
    BoardModelVisibilitySet(focusMdl, 0);
    BoardModelVisibilitySet(flyMdl, 0);
    omVibrate(player, 20, 4, 4);
    work->coins = Orb7ThrowMasuExec(work->space, work->orb, player, TRUE);
    Orb7ThrowMasuWait(TRUE);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, 0x40000001);
    Orb7PlayerShiftWait(player);
    Orb7PlayerRotate(player, 0.0f, 15);
    /* MP7 MBCameraPlayerViewNextSnapSet + MBCameraMotionWait: the camera goes all the way back to the
       player before the Dice Block. v17z255 (Kyle 12-11: "the camera only goes about halfway back"): a bare
       BoardCameraTargetPlayerSet only eased the target 15% a frame, and roll.c freezes the target
       (BoardCameraTargetModelSet(-1)) a few frames later, halfway between the space and the player. */
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    BoardCameraMotionStartEx(playerMdl, NULL, &offset, zoom0, -1.0f, 21);
    BoardCameraMotionWait();
    BoardCameraTargetPlayerSet(player);
    Orb7MdlKill(orbMdl);
    Orb7MdlKill(flyMdl);
    BoardModelKill(focusMdl);
    if (mot >= 0 && !BoardIsKill()) {
        BoardPlayerMotionKill(player, mot);
    }
    work->done = TRUE;
    HuPrcEnd();
}

static void Orb7ThrowDestroy(void)
{
    orb7ThrowProc = NULL;
}

/* MP7 MBCapsuleThrow: blocks until the orb is set on the space; returns the bonus coins found */
s32 Orb7Throw(s32 player, s32 space, s32 orb)
{
    ORB7THROWWORK *work;
    s32 coins;

    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7THROWWORK), HU_MEMNUM_OVL);
    memset(work, 0, sizeof(ORB7THROWWORK));
    work->player = player;
    work->space = space;
    work->orb = orb;
    orb7ThrowProc = HuPrcChildCreate(Orb7ThrowMain, 0x2004, 0x6000, 0, boardMainProc);
    orb7ThrowProc->user_data = work;
    HuPrcDestructorSet2(orb7ThrowProc, Orb7ThrowDestroy);
    while (orb7ThrowProc != NULL) {
        HuPrcVSleep();
    }
    coins = work->coins;
    HuMemDirectFree(work);
    return coins;
}

/* ====================================================================================================
 * part 3: picking the orb (capselect.c CapsuleSelectEvent, MBCapsuleSelectSizeSet, CapsuleSelBtnGet,
 * CapsuleSelResultUpdate, CapsuleEscape*, CapsuleHelpWinCreate; capsule.c MBCapsuleDescWinCreate,
 * CapsuleUseWinMain)
 * The held orbs stand on a ring of radius 125, 250 above the player and 125 toward the camera. They
 * swing in from far out (18 frames, sound 0x426); the front one is full size and pulses, the others are
 * 0.75. Left/right turns the ring (12 frames) while the description window rolls out on an arc and the
 * next rolls in. A picks (0x427), B goes back to the Dice Block. On leaving, the picked orb stays where
 * it is (the use or throw scene takes it from there) and the others fly out and are removed.
 * Windows: MP7 window type 4 for the description (x 16, y 346 - 8, 25 x 3 characters) and the help
 * line (auto size, centred, y 279), MP7 text from messdata bank 0x1B (decomp/mes-1B-orbs.txt).
 * MP4 items still held with orbs (the Bowser Suit) stand on the ring as MP4's item model.
 * ==================================================================================================== */

#include "game/window.h"
#include "game/pad.h"
#include "game/board/window.h"
#include "game/board/ui.h"
#include "game/board/view.h"
#include "game/board/com.h"
#include "game/esprite.h"
#include "game/hsfex.h"
#include "game/wipe.h"

#define ORB7_SEL_MAX 4 /* 3 held + the new one (MBCapsuleRemove) */
#define ORB7_SE_SEL_OPEN 0x426
#define ORB7_SE_SEL_DECIDE 0x427

typedef struct orb7_sel_work {
    s32 player;
    s32 num;
    s32 cur;
    s32 com;      /* CPU target slot, -1 = back out */
    s32 comWait;
    s32 pulse;
    s16 mdl[ORB7_SEL_MAX];
    s16 descWin;
    s16 helpWin;
    s16 pad;
    float scale[ORB7_SEL_MAX];
    float ang[ORB7_SEL_MAX];  /* where each one stands now */
    float base[ORB7_SEL_MAX]; /* 360 - i * 360 / num */
    Vec ring;                 /* the ring centre */
} ORB7SELWORK;

static char orb7SelText[2][256];

/* MBCapsuleRemove (CapsuleSelTypeSet): the ring also holds the new orb, last, and A throws away */
static s32 orb7SelExtra = -1;     /* the new orb, -1 = the normal ring */
static s32 orb7SelExtraSlot = -1; /* its place on the ring (= orbs held) */

static s32 Orb7SelItemOrb(s32 player, s32 slot)
{
    if (orb7SelExtra >= 0 && slot == orb7SelExtraSlot) {
        return orb7SelExtra;
    }
    if (slot < 0 || slot >= ORB_HOLD_MAX) {
        return ORB_NONE;
    }
    return ORB_OF_ITEM(GWPlayer[player].items[slot]);
}

static BOOL Orb7SelIsOrb(s32 player, s32 slot)
{
    return (orb7SelExtra >= 0 && slot == orb7SelExtraSlot) || (slot >= 0 && slot < ORB_HOLD_MAX && ORB_ITEM_IS_ORB(GWPlayer[player].items[slot]));
}

/* MBCapsuleSelectSizeSet: t 0..1 swings the model in from 3x the radius and 300 up (negative t = out) */
static float Orb7SelSizeSet(Vec *ring, s16 mdl, float ang, float t, float scale)
{
    float sign = 1.0f;
    float s;
    float a;
    float k;
    Vec pos;

    if (t < 0.0f) {
        sign = -1.0f;
        t = -t;
    }
    s = sind(90.0f * t);
    a = ang + 180.0f * (1.0f - t) * sign;
    k = 1.0f + 2.0f * cosd(90.0f * t);
    pos.x = ring->x + k * (125.0f * sind(a));
    pos.y = ring->y + 3.0f * (100.0f * (1.0f - s));
    pos.z = ring->z + k * (125.0f * cosd(a));
    BoardModelPosSetV(mdl, &pos);
    BoardModelScaleSet(mdl, scale, scale, scale);
    return scale;
}

/* MP7 CapsuleData desc: "<Name> Orb (Use on yourself)" then the text, in MP7's colours */
static char *Orb7DescText(s32 orb, char *buf, s32 size)
{
    const char *desc = OrbDescGet(orb);
    char line[64];
    s32 i;

    buf[0] = 0;
    if (Item5On()) {
        /* MP5 EX99: "Mushroom Capsule (coin x 5)" then the description */
        const ITEM5DATA *data = Item5DataGet(orb);

        OrbTextCat(buf, size, "\x1E\x05");
        OrbTextCat(buf, size, OrbNameGet(orb));
        OrbTextCat(buf, size, " Capsule (");
        if (data != NULL && data->cost >= 0 && orb != ITEM5_HONE && orb != ITEM5_MIRACLE) {
            OrbTextNumCat(buf, size, data->cost);
            OrbTextCat(buf, size, " coins)\x1E\x08\n");
        }
        else {
            OrbTextCat(buf, size, (orb == ITEM5_KOOPA) ? "can't use on yourself)\x1E\x08\n" : "used automatically)\x1E\x08\n");
        }
        OrbTextCat(buf, size, desc);
        return buf;
    }
    OrbTextCat(buf, size, "\x1E\x05");
    OrbTextCat(buf, size, OrbNameGet(orb));
    OrbTextCat(buf, size, " Orb\x1E\x08 \x1E\x06(");
    for (i = 0; desc[i] != 0 && desc[i] != '\n' && i < (s32)sizeof(line) - 1; i++) {
        line[i] = desc[i];
    }
    line[i] = 0;
    OrbTextCat(buf, size, line);
    OrbTextCat(buf, size, ")\x1E\x08");
    if (desc[i] == '\n') {
        OrbTextCat(buf, size, desc + i);
    }
    return buf;
}

static s16 Orb7DescWinCreate(s32 player, s32 slot, s32 bufNo)
{
    s32 orb = Orb7SelItemOrb(player, slot);
    s16 win;
    u32 mess;

    if (orb != ORB_NONE) {
        mess = PPC_MES_PTR(Orb7DescText(orb, orb7SelText[bufNo], sizeof(orb7SelText[0])));
    }
    else if (slot >= 0 && slot < ORB_HOLD_MAX) {
        mess = GWPlayer[player].items[slot] + MAKE_MESSID(0x08, 0x0E);
    }
    else {
        mess = PPC_INTERN_MES_PTR("");
    }
    win = HuWinCreate(16.0f, 346.0f - 8.0f, 25 * 21 + 16, 3 * 26 + 16, 0);
    HuWinDrawNoSet(win, 0x40);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, mess);
    return win;
}

/* CapsuleHelpWinCreate: 0x1B002E/2F (several orbs, use / throw) or 0x1B0031/32 (one orb), with MP7's
   second line: X the map, Y view the board (Orb7Select returns ORB7_SEL_MAP / ORB7_SEL_VIEW) */
static char orb7HelpText[128];

static s16 Orb7HelpWinCreate(s32 player, s32 slot, s32 num)
{
    s32 orb = Orb7SelItemOrb(player, slot);
    BOOL thrown = orb != ORB_NONE && (OrbKindGet(orb) == ORB_KIND_SPACE || OrbKindGet(orb) == ORB_KIND_ROADBLOCK);
    float size[2];
    s16 win;

    orb7HelpText[0] = 0;
    if (num > 1) {
        OrbTextCat(orb7HelpText, sizeof(orb7HelpText), "\x0E\x0F Choose  ");
    }
    if (orb7SelExtra >= 0) { /* 0x1B0035 / 0x1B0036 */
        OrbTextCat(orb7HelpText, sizeof(orb7HelpText), Item5On() ? "\x0E\x03 Throw Capsule away  \x0E\x04 Quit" : "\x0E\x03 Throw Orb away  \x0E\x04 Quit");
    }
    else {
        OrbTextCat(orb7HelpText, sizeof(orb7HelpText), Item5On() ? "\x0E\x03 Confirm  " : thrown ? "\x0E\x03 Throw Orb  " : "\x0E\x03 Use Orb  ");
        OrbTextCat(orb7HelpText, sizeof(orb7HelpText), "\x0E\x04 Dice Block");
    }
    if (!GWPlayer[player].com) {
        OrbTextCat(orb7HelpText, sizeof(orb7HelpText), "\n\x0E\x06 Map  \x0E\x05 View board");
    }
    HuWinMesMaxSizeGet(1, size, (uintptr_t)orb7HelpText);
    win = HuWinCreate(288.0f - (0.5f * size[0] - 16.0f), 279.0f, size[0], size[1], 0);
    HuWinDrawNoSet(win, 0x40);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, (uintptr_t)orb7HelpText);
    return win;
}

static s16 Orb7SelMdlCreate(s32 player, s32 slot)
{
    s32 item = (slot >= 0 && slot < ORB_HOLD_MAX) ? GWPlayer[player].items[slot] : -1;
    s16 mdl;

    if (orb7SelExtra >= 0 && slot == orb7SelExtraSlot) {
        mdl = Orb7MdlCreate(orb7SelExtra);
    }
    else if (ORB_ITEM_IS_ORB(item)) {
        mdl = Orb7MdlCreate(ORB_OF_ITEM(item));
    }
    else {
        mdl = BoardModelCreate(BoardItemModelGet(item), NULL, 0);
    }
    BoardModelLayerSet(mdl, 4);
    BoardModelAttrSet(mdl, 0x40000001);
    BoardModelMotionSpeedSet(mdl, 0.0f);
    return mdl;
}

/* CapsuleSelBtnGet for a CPU: one step every 20 frames toward its pick */
static u32 Orb7SelBtnGet(ORB7SELWORK *work)
{
    s32 port;

    if (!GWPlayer[work->player].com) {
        port = GWPlayer[work->player].port;
        return HuPadDStkRep[port] | HuPadBtnDown[port];
    }
    if (work->comWait > 0) {
        work->comWait--;
        return 0;
    }
    work->comWait = 20;
    if (work->com == -1) {
        return PAD_BUTTON_B;
    }
    if (work->com == work->cur) {
        return PAD_BUTTON_A;
    }
    return (work->cur < work->com) ? PAD_BUTTON_RIGHT : PAD_BUTTON_LEFT;
}

/* returns the picked slot, -1 for B (back to the Dice Block). 'pre' = slot to start on (-1 = first).
   'comSlot' = the CPU's pick (-1 = none). The picked model is left as the select result
   (Orb7SelResultGet) for the use / throw scene. */
static s32 Orb6Select(s32 player, s32 pre, s32 comSlot);

s32 Orb7Select(s32 player, s32 pre, s32 comSlot)
{
    ORB7SELWORK work;
    Vec pos;
    float step;
    float off;
    float t;
    float s;
    float dir;
    float aOut;
    float aIn;
    float cx;
    float cy;
    float r;
    float winX;
    float winY;
    float newX;
    float newY;
    s16 newWin;
    s32 prev;
    s32 move;
    s32 result;
    u32 btn;
    s32 i;
    s32 j;

    if (Orb6On()) {
        return Orb6Select(player, pre, comSlot);
    }
    memset(&work, 0, sizeof(work));
    work.player = player;
    work.num = BoardPlayerItemCount(player);
    if (work.num > ORB_HOLD_MAX) {
        work.num = ORB_HOLD_MAX;
    }
    if (orb7SelExtra >= 0) {
        orb7SelExtraSlot = work.num++;
        pre = orb7SelExtraSlot; /* CapsuleSelectEvent: the cursor starts on the new one */
    }
    if (work.num <= 0) {
        return -1;
    }
    if (work.num > ORB7_SEL_MAX) {
        work.num = ORB7_SEL_MAX;
    }
    work.cur = (pre >= 0 && pre < work.num) ? pre : 0;
    work.com = comSlot;
    work.comWait = 20;
    Orb7SelResultReset(player);
    BoardPlayerPosGet(player, &pos);
    pos.y += 100.0f;
    work.ring.x = pos.x;
    work.ring.y = 150.0f + pos.y;
    work.ring.z = pos.z - 125.0f;
    step = 360.0f / work.num;
    off = work.cur * step;
    for (i = 0; i < work.num; i++) {
        work.base[i] = 360.0f - i * step;
        work.ang[i] = off + work.base[i];
        work.mdl[i] = Orb7SelMdlCreate(player, i);
    }
    Orb7FXPlay(ORB7_SE_SEL_OPEN);
    for (i = 0; i <= 18; i++) {
        t = i / 18.0f;
        for (j = 0; j < work.num; j++) {
            work.scale[j] = Orb7SelSizeSet(&work.ring, work.mdl[j], work.ang[j], t, (j == work.cur) ? 1.0f : 0.75f);
        }
        HuPrcVSleep();
    }
    work.helpWin = Orb7HelpWinCreate(player, work.cur, work.num);
    work.descWin = Orb7DescWinCreate(player, work.cur, 0);
    winX = 16.0f;
    winY = 346.0f - 8.0f;
    cx = winX;
    cy = 480.0f;
    r = cy - winY;
    BoardModelMotionSpeedSet(work.mdl[work.cur], 1.0f);
    result = -2;
    while (result == -2) {
        btn = Orb7SelBtnGet(&work);
        move = 0;
        prev = work.cur;
        if ((btn & PAD_BUTTON_LEFT) && work.num > 1) {
            HuAudFXPlay(0);
            if (--work.cur < 0) {
                work.cur = work.num - 1;
            }
            move = -1;
        }
        else if ((btn & PAD_BUTTON_RIGHT) && work.num > 1) {
            HuAudFXPlay(0);
            if (++work.cur >= work.num) {
                work.cur = 0;
            }
            move = 1;
        }
        else if (btn & PAD_BUTTON_A) {
            Orb7FXPlay(ORB7_SE_SEL_DECIDE);
            result = work.cur;
            break;
        }
        else if (btn & PAD_BUTTON_B) {
            HuAudFXPlay(3);
            result = -1;
            break;
        }
        else if ((btn & PAD_BUTTON_X) && !GWPlayer[player].com) {
            Orb7FXPlay(0x26); /* CapsuleSelMain: X = the map (-3) */
            result = ORB7_SEL_MAP;
            break;
        }
        else if ((btn & PAD_BUTTON_Y) && !GWPlayer[player].com) {
            Orb7FXPlay(0x26); /* Y = view the board (-4) */
            result = ORB7_SEL_VIEW;
            break;
        }
        if (move != 0) {
            HuWinKill(work.helpWin);
            work.helpWin = Orb7HelpWinCreate(player, work.cur, work.num);
            BoardModelMotionTimeSet(work.mdl[prev], 0.0f);
            BoardModelMotionSpeedSet(work.mdl[prev], 0.0f);
            BoardModelScaleSet(work.mdl[prev], work.scale[prev], work.scale[prev], work.scale[prev]);
            newWin = Orb7DescWinCreate(player, work.cur, (work.cur ^ prev) & 1);
            off = prev * step;
            dir = (move > 0) ? step : -step;
            aOut = (move > 0) ? -90.0f : 90.0f;
            aIn = (move > 0) ? 270.0f : 90.0f;
            for (i = 0; i <= 12; i++) {
                t = i / 12.0f;
                for (j = 0; j < work.num; j++) {
                    work.scale[j] = Orb7SelSizeSet(&work.ring, work.mdl[j], off + work.base[j] + t * dir, 1.0f, 1.0f);
                    work.ang[j] = dir + (off + work.base[j]);
                    if (j == work.cur) {
                        s = 0.75f * work.scale[j] + 0.25f * (t * work.scale[j]);
                    }
                    else if (j == prev) {
                        s = work.scale[j] - 0.25f * (t * work.scale[j]);
                    }
                    else {
                        s = 0.75f * work.scale[j];
                    }
                    BoardModelScaleSet(work.mdl[j], s, s, s);
                }
                HuWinPosSet(work.descWin, cx + r * sind(180.0f + aOut * t), cy + r * cosd(180.0f + aOut * t));
                newX = cx + r * sind(aIn + aOut * t);
                newY = cy + r * cosd(aIn + aOut * t);
                HuWinPosSet(newWin, newX, newY);
                HuPrcVSleep();
            }
            HuWinKill(work.descWin);
            work.descWin = newWin;
            BoardModelMotionSpeedSet(work.mdl[work.cur], 1.0f);
            work.pulse = 0;
        }
        s = work.scale[work.cur] * (1.0f + 0.2f * fabs(sind((90.0f * work.pulse) / 12.0f)));
        BoardModelScaleSet(work.mdl[work.cur], s, s, s);
        work.pulse++;
        HuPrcVSleep();
    }
    if (result >= 0) {
        Orb7SelResultSet(player, work.mdl[result], result);
    }
    HuWinKill(work.descWin);
    HuWinKill(work.helpWin);
    /* CapsuleEscapeUpdate: 10 frames; the pick eases to size 1, the rest fly out at 0.75 */
    {
        float grow = 1.0f;
        Vec sc;

        if (result >= 0) {
            BoardModelScaleGet(work.mdl[result], &sc);
            grow = sc.x - 1.0f;
        }
        for (i = 0; i <= 9; i++) {
            t = i / 9.0f;
            s = 1.0f + grow * (1.0f - t);
            for (j = 0; j < work.num; j++) {
                if (j == result) {
                    BoardModelScaleSet(work.mdl[j], s, s, s);
                }
                else {
                    Orb7SelSizeSet(&work.ring, work.mdl[j], work.ang[j], -1.0f + t, 0.75f);
                }
            }
            HuPrcVSleep();
        }
    }
    for (j = 0; j < work.num; j++) {
        if (j != result) {
            if (Orb7SelIsOrb(player, j)) {
                Orb7MdlKill(work.mdl[j]);
            }
            else {
                BoardModelKill(work.mdl[j]);
            }
        }
    }
    return result;
}

/* ---- v17z316: the Mario Party 6 orb ring (capselect.c CapSelect / CapSelectPadExec / CapSelectShrink) ----
   MP6 builds the ring from fixed places 125 around a centre 100 over the player and 125 toward the
   camera, 150 up: every orb flies out of the player (mbCapSelectGrow: x/z linear, y eased, size by t) in
   12 frames, sound 0x401. Two arrows (capsule.bin 0x26, size 0.5, pulsing +0.1) stand 48 left/right of
   the front orb when more than one is held. A turn takes 12 frames; the descriptions (window type 6,
   mess 0x37kk) slide 576 sideways. On a pick the ring closes in 10 frames (sound 0x402): the pick goes
   to 250 over the player, the rest shrink back into the player and are removed. */
#define ORB6_SEL_MAX 4

typedef struct {
    s32 player;
    s32 pick;
    s32 num;
    s16 mdl[ORB6_SEL_MAX];
    Vec from[ORB6_SEL_MAX];
    Vec to[ORB6_SEL_MAX];
} ORB6SHRINK;

static ORB6SHRINK orb6Shrink[4];
static HUPROCESS *orb6ShrinkProc[4];
static char orb6DescText[2][256];
static char orb6HelpText[128];

static void Orb6SelShrinkMain(void)
{
    ORB6SHRINK *w = (ORB6SHRINK *)HuPrcCurrentGet()->user_data;
    float grow = 1.0f;
    float rotY = 0.0f;
    float t;
    float s;
    float big;
    float k;
    Vec sc;
    Vec rot;
    Vec pos;
    s32 i;
    s32 j;

    if (w->pick != -1) {
        BoardModelScaleGet(w->pick, &sc);
        grow = sc.x - 1.0f;
        BoardModelRotGet(w->pick, &rot);
        rotY = rot.y;
        if (rotY > 180.0f) {
            rotY -= 360.0f;
        }
    }
    for (i = 0; i <= 9; i++) {
        t = i / 9.0f;
        big = 1.0f + grow * (1.0f - t);
        k = sind(90.0f * (1.0f - t));
        for (j = 0; j < w->num; j++) {
            pos.x = w->to[j].x + (1.0f - t) * (w->from[j].x - w->to[j].x);
            pos.y = w->to[j].y + k * (w->from[j].y - w->to[j].y);
            pos.z = w->to[j].z + (1.0f - t) * (w->from[j].z - w->to[j].z);
            BoardModelPosSetV(w->mdl[j], &pos);
            if (w->mdl[j] == w->pick) {
                BoardModelScaleSet(w->mdl[j], big, big, big);
                BoardModelRotSet(w->mdl[j], 0.0f, rotY * (1.0f - t), 0.0f);
            }
            else {
                s = 0.75f * (1.0f - t);
                BoardModelScaleSet(w->mdl[j], s, s, s);
            }
        }
        HuPrcVSleep();
    }
    HuPrcEnd();
}

static void Orb6SelShrinkDestroy(void)
{
    ORB6SHRINK *w = (ORB6SHRINK *)HuPrcCurrentGet()->user_data;
    s32 j;

    for (j = 0; j < w->num; j++) {
        if (w->mdl[j] != w->pick && w->mdl[j] != -1) {
            Orb7MdlKill(w->mdl[j]);
        }
    }
    orb6ShrinkProc[w->player & 3] = NULL;
}

/* mbCapSelectShrinkCheck */
BOOL Orb6SelShrinkCheck(s32 player)
{
    return orb6ShrinkProc[player & 3] == NULL;
}

/* mbCapDescWinCreate: window type 6 (36, 352 - 8, 504 x 96, widened to the text from its centre) */
static char *Orb6DescText(s32 orb, char *buf, s32 size)
{
    const char *desc = OrbDescGet(orb);
    char line[64];
    s32 i;

    buf[0] = 0;
    OrbTextCat(buf, size, OrbNameGet(orb));
    OrbTextCat(buf, size, " Orb\x1E\x05 (");
    for (i = 0; desc[i] != 0 && desc[i] != '\n' && i < (s32)sizeof(line) - 1; i++) {
        line[i] = desc[i];
    }
    line[i] = 0;
    OrbTextCat(buf, size, line);
    OrbTextCat(buf, size, ")\x1E\x08");
    if (desc[i] == '\n') {
        OrbTextCat(buf, size, desc + i);
    }
    return buf;
}

static float orb6WinX;
static float orb6WinY;

static s16 Orb6WinCreate(float x, float y, float w, float h, u32 mess)
{
    float size[2];
    s16 win;

    HuWinMesMaxSizeGet(1, size, mess);
    if (w < size[0]) {
        x -= 0.5f * (size[0] - w);
        w = size[0];
    }
    if (h < size[1]) {
        y -= 0.5f * (size[1] - h);
        h = size[1];
    }
    orb6WinX = x;
    orb6WinY = y;
    win = HuWinCreate(x, y, w, h, 0);
    HuWinDrawNoSet(win, 0x40);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, mess);
    return win;
}

/* v17z316: mbCapDescWinCreate for the Orb Hut (orbmp6.c), with the caller's text buffer */
s16 Orb6DescWinMake(s32 orb, char *buf, s32 size, float *x, float *y)
{
    s16 win = Orb6WinCreate(36.0f, 352.0f - 8.0f, 504.0f, 96.0f, PPC_MES_PTR(Orb6DescText(orb, buf, size)));

    *x = orb6WinX;
    *y = orb6WinY;
    return win;
}

/* v17z316: mbCapDelete with no new orb (the Orb Hut's full bag): help "Throw away Orb / Quit" */
BOOL orb6DeleteMode;

static s16 Orb6DescWinCreate(s32 orb, s32 bufNo, float *x, float *y)
{
    s16 win = Orb6WinCreate(36.0f, 352.0f - 8.0f, 504.0f, 96.0f, PPC_MES_PTR(Orb6DescText(orb, orb6DescText[bufNo], sizeof(orb6DescText[0]))));

    if (x != NULL) {
        *x = orb6WinX;
        *y = orb6WinY;
    }
    return win;
}

/* CapHelpWinCreate (party): 0x37002C-2E "Choose / A Use Orb / B Dice Block // Y View board / X Map",
   0x37002F with the new orb (Throw away Orb / Quit); mbWinCreateHelp centres it, CapSelect puts it at 284 */
static s16 Orb6HelpWinCreate(void)
{
    float size[2];
    s16 win;

    orb6HelpText[0] = 0;
    OrbTextCat(orb6HelpText, sizeof(orb6HelpText), "\x0E\x0F Choose  ");
    if (orb7SelExtra >= 0 || orb6DeleteMode) {
        OrbTextCat(orb6HelpText, sizeof(orb6HelpText), "\x0E\x03 Throw away Orb  \x0E\x04 Quit");
    }
    else {
        OrbTextCat(orb6HelpText, sizeof(orb6HelpText), "\x0E\x03 Use Orb  \x0E\x04 Dice Block");
    }
    OrbTextCat(orb6HelpText, sizeof(orb6HelpText), "\n\x0E\x05 View board  \x0E\x06 Map");
    HuWinMesMaxSizeGet(1, size, (uintptr_t)orb6HelpText);
    win = HuWinCreate(288.0f - (0.5f * size[0] - 16.0f), 284.0f, size[0], size[1], 0);
    HuWinDrawNoSet(win, 0x40);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, (uintptr_t)orb6HelpText);
    return win;
}

/* mbCapSelectGrow: from 'from' to 'to' (y eased by sin 90t), size t (1 for the reused pick) */
static float Orb6SelGrow(Vec *from, Vec *to, s16 mdl, float t, float size, s16 keep)
{
    float e = sind(90.0f * t);
    float k = (mdl == keep) ? 1.0f : t;
    Vec pos;

    pos.x = from->x + t * (to->x - from->x);
    pos.y = from->y + e * (to->y - from->y);
    pos.z = from->z + t * (to->z - from->z);
    BoardModelPosSetV(mdl, &pos);
    BoardModelScaleSet(mdl, k * size, k * size, k * size);
    return k;
}

/* CapSelectPadExec: returns -1/1 for a turn, 0 otherwise; *result = the pick / -1 B / ORB7_SEL_* */
static s32 Orb6SelPad(s32 player, s32 num, s32 *cur, s32 com, s16 *comWait, s32 *result)
{
    u32 btn = 0;
    s32 port;
    s32 move = 0;

    if (!GWPlayer[player].com) {
        port = GWPlayer[player].port;
        btn = HuPadBtnDown[port];
        if (HuPadStkX[port] < -20) {
            btn |= PAD_BUTTON_LEFT;
        }
        else if (HuPadStkX[port] > 20) {
            btn |= PAD_BUTTON_RIGHT;
        }
    }
    else if (--*comWait == 0) {
        if (com == -1) {
            btn = PAD_BUTTON_B;
        }
        else if (com == *cur) {
            btn = PAD_BUTTON_A;
        }
        else {
            btn = (*cur < com) ? PAD_BUTTON_RIGHT : PAD_BUTTON_LEFT;
        }
        *comWait = 20;
    }
    if ((btn & PAD_BUTTON_LEFT) && num > 1) {
        HuAudFXPlay(0);
        if (--*cur < 0) {
            *cur = num - 1;
        }
        move = -1;
    }
    if ((btn & PAD_BUTTON_RIGHT) && num > 1) {
        HuAudFXPlay(0);
        if (++*cur >= num) {
            *cur = 0;
        }
        move = 1;
    }
    if (btn & PAD_BUTTON_A) {
        *result = *cur;
        HuAudFXPlay(2); /* MP6 sound 1, decide */
    }
    else if (btn & PAD_BUTTON_Y) {
        *result = ORB7_SEL_VIEW;
        HuAudFXPlay(2);
    }
    else if (btn & PAD_BUTTON_X) {
        *result = ORB7_SEL_MAP;
        HuAudFXPlay(2);
    }
    else if (btn & PAD_BUTTON_B) {
        *result = -1;
        HuAudFXPlay(3);
    }
    return move;
}

static s32 Orb6Select(s32 player, s32 pre, s32 comSlot)
{
    ORB6SHRINK *shrink;
    s16 mdl[ORB6_SEL_MAX];
    s16 arrow[2];
    s16 desc[2];
    s16 help;
    s16 comWait = 0;
    s16 keep;
    s16 pulse = 0;
    float scale[ORB6_SEL_MAX];
    float base[ORB6_SEL_MAX];
    Vec from[ORB6_SEL_MAX];
    Vec to[ORB6_SEL_MAX];
    Vec scr[ORB6_SEL_MAX];
    Vec ppos;
    Vec ring;
    float off;
    float dir;
    float t;
    float s;
    float descX;
    float descY;
    s32 keepMdl;
    s32 keepSlot;
    s32 num;
    s32 cur;
    s32 prev;
    s32 prevOrb;
    s32 curOrb;
    s32 helpOrb;
    s32 next = 1;
    s32 move;
    s32 result = -2;
    s32 i;
    s32 j;

    while (!Orb6SelShrinkCheck(player)) {
        HuPrcVSleep();
    }
    num = BoardPlayerItemCount(player);
    if (num > ORB_HOLD_MAX) {
        num = ORB_HOLD_MAX;
    }
    if (orb7SelExtra >= 0) {
        orb7SelExtraSlot = num++;
    }
    if (num <= 0) {
        return -1;
    }
    if (num > ORB6_SEL_MAX) {
        num = ORB6_SEL_MAX;
    }
    cur = 0;
    if (GWPlayer[player].com) {
        comWait = 30;
    }
    Orb7SelResultGet(player, &keepMdl, &keepSlot);
    keep = (keepMdl != -1) ? keepMdl : -2;
    BoardPlayerPosGet(player, &ppos);
    ppos.y += 100.0f;
    ring.x = ppos.x;
    ring.y = ppos.y;
    ring.z = ppos.z - 125.0f;
    off = 0.0f;
    if (orb7SelExtra >= 0) {
        cur = num - 1;
        off = cur * (360.0f / num);
    }
    if (keepSlot != -1) {
        cur = keepSlot;
        off = cur * (360.0f / num);
    }
    else if (pre >= 0 && pre < num && orb7SelExtra < 0) {
        cur = pre; /* MP4: the ring comes back on the orb it was left on */
        off = cur * (360.0f / num);
    }
    for (i = 0; i < num; i++) {
        base[i] = 360.0f - i * (360.0f / num);
        to[i].x = ring.x + 125.0 * sind(off + base[i]);
        to[i].y = 150.0f + ring.y;
        to[i].z = ring.z + 125.0 * cosd(off + base[i]);
        from[i] = ppos;
        if (keepMdl != -1 && keepSlot == i) {
            mdl[i] = keepMdl;
            BoardModelLayerSet(mdl[i], 4);
            BoardModelAttrSet(mdl[i], 0x40000001);
            BoardModelPosGet(mdl[i], &from[i]);
        }
        else {
            mdl[i] = Orb7SelMdlCreate(player, i);
        }
        if (mdl[i] < 0) {
            mdl[i] = BoardModelCreate(OrbDataNum(0x1C), NULL, 0); /* never: a held orb with no model */
        }
    }
    for (i = 0; i < 2; i++) {
        arrow[i] = espEntry(OrbDataNum(0x26), 0x578, 0);
        if (arrow[i] >= 0) {
            espDispOff(arrow[i]);
            espScaleSet(arrow[i], 0.5f, 0.5f);
            espDrawNoSet(arrow[i], 0x20);
            espZRotSet(arrow[i], (i == 0) ? 180.0f : 360.0f);
        }
    }
    HuAudMp6FXPlay(0x401);
    for (i = 0; i <= 12; i++) {
        t = i / 12.0f;
        for (j = 0; j < num; j++) {
            scale[j] = Orb6SelGrow(&from[j], &to[j], mdl[j], t, (j == cur) ? 1.0f : 0.75f, keep);
        }
        HuPrcVSleep();
    }
    curOrb = helpOrb = prevOrb = Orb7SelItemOrb(player, cur);
    help = Orb6HelpWinCreate();
    for (j = 0; j < num; j++) {
        BoardModelPosGet(mdl[j], &from[j]);
        Hu3D3Dto2D(&from[j], 1, &scr[j]);
    }
    for (i = 0; i < 2; i++) {
        if (arrow[i] >= 0) {
            espPosSet(arrow[i], scr[cur].x + ((i == 0) ? -48.0f : 48.0f), scr[cur].y);
            if (num > 1) {
                espDispOn(arrow[i]);
            }
        }
    }
    desc[0] = Orb6DescWinCreate(curOrb, 0, &descX, &descY);
    desc[1] = -1;
    next = 1;
    while (TRUE) {
        if (num > 1) {
            for (i = 0; i < 2; i++) {
                if (arrow[i] >= 0) {
                    espDispOn(arrow[i]);
                }
            }
        }
        prev = cur;
        move = Orb6SelPad(player, num, &cur, comSlot, &comWait, &result);
        if (result != -2) {
            break;
        }
        curOrb = Orb7SelItemOrb(player, cur);
        if (cur != prev || curOrb != prevOrb) {
            BoardModelMotionTimeSet(mdl[prev], 0.0f);
            BoardModelMotionSpeedSet(mdl[prev], 0.0f);
            BoardModelScaleSet(mdl[prev], scale[prev], scale[prev], scale[prev]);
            desc[next] = Orb6DescWinCreate(curOrb, next, NULL, NULL);
            off = prev * (360.0f / num);
            dir = (move > 0) ? (360.0f / num) : -(360.0f / num);
            for (i = 0; i < 2; i++) {
                if (arrow[i] >= 0) {
                    espDispOff(arrow[i]);
                }
            }
            for (i = 0; i <= 12; i++) {
                t = i / 12.0f;
                for (j = 0; j < num; j++) {
                    to[j].x = ring.x + 125.0 * sind(off + base[j] + t * dir);
                    to[j].y = 150.0f + ring.y;
                    to[j].z = ring.z + 125.0 * cosd(off + base[j] + t * dir);
                    BoardModelPosSetV(mdl[j], &to[j]);
                    s = scale[j];
                    if (j == cur) {
                        s = 0.75f * s + 0.25f * (t * s);
                    }
                    else if (j == prev) {
                        s = s - 0.25f * (t * s);
                    }
                    else {
                        s = 0.75f * s;
                    }
                    BoardModelScaleSet(mdl[j], s, s, s);
                }
                if (cur != prev) {
                    if (move < 0) {
                        HuWinPosSet(desc[next ^ 1], descX - 576.0f * t, descY);
                        HuWinPosSet(desc[next], 576.0f + descX - 576.0f * t, descY);
                    }
                    else {
                        HuWinPosSet(desc[next ^ 1], descX + 576.0f * t, descY);
                        HuWinPosSet(desc[next], descX - 576.0f + 576.0f * t, descY);
                    }
                }
                HuPrcVSleep();
            }
            HuWinKill(desc[next ^ 1]);
            desc[next ^ 1] = -1;
            next ^= 1;
            pulse = 0;
            prevOrb = curOrb;
        }
        BoardModelMotionSpeedSet(mdl[cur], 1.0f);
        if (help >= 0 && helpOrb != curOrb) {
            helpOrb = curOrb;
            HuWinKill(help);
            help = Orb6HelpWinCreate();
        }
        s = scale[cur] * (1.0 + 0.2 * fabs(sind(90.0f * pulse / 12.0f)));
        BoardModelScaleSet(mdl[cur], s, s, s);
        for (i = 0; i < 2; i++) {
            if (arrow[i] >= 0) {
                s = 0.5 + 0.1 * fabs(sind(90.0f * pulse / 12.0f));
                espScaleSet(arrow[i], s, s);
            }
        }
        pulse++;
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        if (arrow[i] >= 0) {
            espDispOff(arrow[i]);
        }
    }
    shrink = &orb6Shrink[player & 3];
    memset(shrink, 0, sizeof(*shrink));
    shrink->player = player;
    shrink->num = num;
    shrink->pick = -1;
    for (j = 0; j < num; j++) {
        shrink->mdl[j] = mdl[j];
        BoardModelPosGet(mdl[j], &shrink->from[j]);
        shrink->to[j] = ppos;
    }
    if (result >= 0) {
        Orb7SelResultSet(player, mdl[cur], cur);
        shrink->pick = mdl[cur];
        shrink->to[cur].y = ppos.y + 150.0f;
    }
    else {
        Orb7SelResultSet(player, -1, -1);
    }
    HuAudMp6FXPlay(0x402);
    orb6ShrinkProc[player & 3] = HuPrcChildCreate(Orb6SelShrinkMain, 0x2005, 0x4000, 0, boardMainProc);
    orb6ShrinkProc[player & 3]->user_data = shrink;
    HuPrcDestructorSet2(orb6ShrinkProc[player & 3], Orb6SelShrinkDestroy);
    if (help >= 0) {
        HuWinKill(help);
    }
    for (i = 0; i < 2; i++) {
        if (desc[i] >= 0) {
            HuWinKill(desc[i]);
        }
        if (arrow[i] >= 0) {
            espKill(arrow[i]);
        }
    }
    return result;
}

/* CapsuleUseWinMain (human players): 0x1B0029 "Use the X Orb? You bet! / Not now". TRUE = use it */
BOOL Orb7UseWin(s32 player, s32 orb)
{
    static char text[128];

    if (GWPlayer[player].com) {
        return TRUE;
    }
    text[0] = 0;
    if (Orb6On()) { /* MP6 CapUseSelect: 0x370027 "Use this <name> Orb?" (CPUs: Yes) */
        OrbTextCat(text, sizeof(text), "Use this ");
        OrbTextCat(text, sizeof(text), OrbNameGet(orb));
        OrbTextCat(text, sizeof(text), " Orb?\n       \x0FYes   \x0FNo");
        BoardWinCreateChoice(2, (uintptr_t)text, -1, 0);
        BoardWinWait();
        BoardWinKill();
        return BoardWinChoiceGet() == 0;
    }
    OrbTextCat(text, sizeof(text), "Use the \x1E\x05");
    OrbTextCat(text, sizeof(text), OrbNameGet(orb));
    OrbTextCat(text, sizeof(text), " Orb\x1E\x08?\n \x0F You bet!  \x0F Not now");
    BoardWinCreateChoice(2, (uintptr_t)text, -1, 0);
    BoardWinWait();
    BoardWinKill();
    return BoardWinChoiceGet() == 0;
}

/* the select model is not needed (MP4 item picked, or the orb went back): remove it */
void Orb7SelDrop(s32 player)
{
    s32 mdl;
    s32 slot;

    while (!Orb6SelShrinkCheck(player)) { /* MP6: the ring is still closing */
        HuPrcVSleep();
    }
    Orb7SelResultGet(player, &mdl, &slot);
    if (mdl != -1) {
        Orb7MdlKill(mdl);
    }
    Orb7SelResultReset(player);
}

/* ---- part 4: the throw target picker (capsule.c MBCapsulePosSet, PosSetMain, PosSetComMain,
 * PosSetMasuPath*, CapsuleGuideObj*, CapsuleSelectObj*) ---------------------------------------------
 * MP7 builds a small map of the spaces up to 5 counted spaces ahead and 5 behind (path points do not
 * count): every space on it can be walked over with the stick, only valid targets (bit 0) can be
 * picked. Valid = PosSetMasuCheck (red or blue, no player on it); on MP4 the project's own rule
 * OrbThrowTargetOk (Kyle 12-11: red/blue or a space already holding an orb). A space that is not a
 * target and has exactly one way on and one way back is passed over in the direction of travel. The
 * camera follows an unseen model that glides 30 units a frame; arrows (capsule.bin 0x27) point at the
 * neighbours, markers (0x28) lie on every target, and a turning ring (0x2B) marks the cursor. CPUs
 * never move the cursor (PosSetComMain): 30% of the time they go for a Koopa Kid Space, else an empty
 * target, else any target. */

#include "game/board/space.h"

#define ORB7_POS_LINK 8

typedef struct orb7_pos_masu {
    u16 flag; /* 1 = target, 0x8000 = on the map only */
    s16 fwdNum;
    s16 fwd[ORB7_POS_LINK];
    s16 backNum;
    s16 back[ORB7_POS_LINK];
} ORB7POSMASU;

static ORB7POSMASU *orb7PosTbl;
static s32 orb7PosTblNum;
static BOOL orb7PosSearchNext;
static BOOL orb7PosComBack[4]; /* MP7 capsuleSearchBackF: set by the CPU logic */
/* MP5 capsules (item5.c): MP5's own picker reach (CapsuleMasuListGet: 10 ahead, none behind), the player's own
   space is a target too (= use on yourself), and players on a space do not block it */
static s32 orb7PosAhead = ORB_THROW_RANGE;
static s32 orb7PosBehind = ORB_THROW_RANGE;
static BOOL orb7PosMp5;

void Orb7PosMp5Set(BOOL on)
{
    orb7PosMp5 = on;
    orb7PosAhead = on ? 10 : ORB_THROW_RANGE;
    orb7PosBehind = on ? 0 : ORB_THROW_RANGE;
}

void Orb7PosSetComBackSet(s32 player, BOOL back)
{
    orb7PosComBack[player & 3] = back;
}

BOOL Orb7PosComBackGet(s32 player)
{
    return orb7PosComBack[player & 3];
}

static BOOL Orb7PosMasuCheck(s32 space)
{
    s32 i;

    if (!OrbThrowTargetOk(space)) {
        return FALSE;
    }
    if (orb7PosMp5) {
        return TRUE; /* MP5 CapsuleMasuCheck: any blue or red space */
    }
    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].space_curr == space) {
            return FALSE;
        }
    }
    return TRUE;
}

static BOOL Orb7PosMasuDisp(s32 space)
{
    return BoardSpaceTypeGet(0, space) != 0;
}

/* PosSetMasuLoopCheck: add 'to' to the first (fwd) or second (back) list of 'from' once */
static void Orb7PosLinkAdd(s32 from, s32 to, BOOL fwd)
{
    ORB7POSMASU *m = &orb7PosTbl[from];
    s16 *list = fwd ? m->fwd : m->back;
    s16 *num = fwd ? &m->fwdNum : &m->backNum;
    s32 i;

    for (i = 0; i < *num; i++) {
        if (list[i] == to) {
            return;
        }
    }
    if (*num < ORB7_POS_LINK) {
        list[(*num)++] = to;
    }
}

static s32 Orb7PosNextGet(s32 space, s16 *list, BOOL fwd)
{
    BoardSpace *data;
    s32 num;
    s32 i;
    s32 out = 0;
    s16 tmp[BOARD_SPACE_LINKMAX * 4];

    if (fwd) {
        data = BoardSpaceGet(0, space);
        if (data == NULL) {
            return 0;
        }
        num = data->link_cnt;
        for (i = 0; i < num; i++) {
            tmp[i] = data->link[i];
        }
    }
    else {
        num = BoardSpaceLinkTargetListGet(0, space, tmp);
    }
    for (i = 0; i < num && out < 16; i++) {
        if (tmp[i] > 0 && tmp[i] < orb7PosTblNum) {
            list[out++] = tmp[i];
        }
    }
    return out;
}

/* PosSetMasuPath (fwd) / PosSetMasuPathForward (back): mark 'space', go on while counted spaces are left */
static void Orb7PosPath(s32 space, s32 left, s32 from, BOOL fwd, s32 depth)
{
    s16 next[16];
    s32 num;
    s32 i;

    if (Orb7PosMasuCheck(space)) {
        orb7PosTbl[space].flag |= 1;
    }
    else {
        orb7PosTbl[space].flag |= 0x8000;
    }
    if (Orb7PosMasuDisp(space) && !orb7PosSearchNext) {
        left--;
    }
    orb7PosSearchNext = FALSE;
    if (left <= 0 || depth > 64) {
        return;
    }
    num = Orb7PosNextGet(space, next, fwd);
    for (i = 0; i < num; i++) {
        if (next[i] == from) {
            continue;
        }
        Orb7PosLinkAdd(space, next[i], fwd);
        Orb7PosLinkAdd(next[i], space, !fwd);
        Orb7PosPath(next[i], left, space, fwd, depth + 1);
    }
}

/* PosSetMasuListGet */
static void Orb7PosListGet(s32 space, s32 ahead, s32 behind)
{
    memset(orb7PosTbl, 0, orb7PosTblNum * sizeof(ORB7POSMASU));
    if (ahead > 0) {
        orb7PosSearchNext = TRUE;
        Orb7PosPath(space, ahead, -1, TRUE, 0);
    }
    if (behind > 0) {
        orb7PosSearchNext = TRUE;
        Orb7PosPath(space, behind, -1, FALSE, 0);
    }
    if (orb7PosMp5) {
        orb7PosTbl[space].flag = (orb7PosTbl[space].flag & ~0x8000) | 1; /* MP5: your own space = use it yourself */
    }
}

static BOOL Orb7PosTblAlloc(void)
{
    orb7PosTblNum = BoardSpaceCountGet(0) + 1;
    orb7PosTbl = HuMemDirectMallocNum(HEAP_HEAP, orb7PosTblNum * sizeof(ORB7POSMASU), HU_MEMNUM_OVL);
    return orb7PosTbl != NULL;
}

static void Orb7PosTblFree(void)
{
    if (orb7PosTbl != NULL) {
        HuMemDirectFree(orb7PosTbl);
    }
    orb7PosTbl = NULL;
}

/* number of targets a throw would have (0 = the orb cannot be thrown) */
s32 Orb7PosTargetNum(s32 player)
{
    s32 num = 0;
    s32 i;

    if (!Orb7PosTblAlloc()) {
        return 0;
    }
    Orb7PosListGet(GWPlayer[player].space_curr, orb7PosAhead, orb7PosBehind);
    for (i = 1; i < orb7PosTblNum; i++) {
        if (orb7PosTbl[i].flag & 1) {
            num++;
        }
    }
    Orb7PosTblFree();
    return num;
}

/* v17z316 MP6 mbCapSelectMasuBackNum: targets behind only */
s32 Orb7PosBackNum(s32 player)
{
    s32 here = GWPlayer[player].space_curr;
    s32 num = 0;
    s32 i;

    if (!Orb7PosTblAlloc()) {
        return 0;
    }
    Orb7PosListGet(here, 0, ORB_THROW_RANGE);
    for (i = 1; i < orb7PosTblNum; i++) {
        if (i != here && (orb7PosTbl[i].flag & 1)) {
            num++;
        }
    }
    Orb7PosTblFree();
    return num;
}

/* ---- guide arrows (CapsuleGuideObj): 10 arrows, 150 out from the space towards each neighbour ---- */

typedef struct orb7_guide {
    s16 mdl;
    s16 pad;
    s32 mode;
    s32 angle;
    float scale;
} ORB7GUIDE;

typedef struct orb7_guide_work {
    ORB7GUIDE arrow[10];
    s32 shrink;
    s32 wait;
} ORB7GUIDEWORK;

static OMOBJ *orb7GuideObj;

static void Orb7GuideObjUpdate(OMOBJ *obj)
{
    ORB7GUIDEWORK *work = obj->data;
    ORB7GUIDE *a;
    s32 i;

    if (BoardIsKill() || orb7GuideObj == NULL) {
        for (i = 0; i < 10; i++) {
            BoardModelKill(work->arrow[i].mdl);
        }
        omDelObjEx(boardObjMan, obj); /* audit 12-11: omDelObjEx frees obj->data itself (was freed twice) */
        if (orb7GuideObj == obj) {
            orb7GuideObj = NULL;
        }
        return;
    }
    if (work->wait != 0) {
        work->wait--;
        return;
    }
    for (i = 0, a = work->arrow; i < 10; i++, a++) {
        if (!BoardModelVisibilityGet(a->mdl)) {
            continue;
        }
        if (work->shrink == 0) {
            switch (a->mode) {
                case 0:
                    if (a->scale < 2.0f) {
                        a->scale += 0.2f;
                    }
                    else {
                        a->scale = 2.0f;
                        a->mode = 1;
                    }
                    BoardModelScaleSet(a->mdl, a->scale, a->scale, a->scale);
                    /* fallthrough, as MP7 */
                case 1:
                    a->angle += 20;
                    if (a->angle > 360) {
                        a->angle -= 360;
                    }
                    a->scale = 1.0f + 0.2f * sind(a->angle);
                    break;
            }
        }
        else {
            a->scale -= 0.2f;
            if (a->scale < 0.0f) {
                a->mode = 0;
                BoardModelVisibilitySet(a->mdl, 0);
            }
            BoardModelScaleSet(a->mdl, a->scale, a->scale, a->scale);
        }
    }
}

static void Orb7GuideObjCreate(void)
{
    ORB7GUIDEWORK *work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7GUIDEWORK), HU_MEMNUM_OVL);
    s32 i;

    memset(work, 0, sizeof(ORB7GUIDEWORK));
    orb7GuideObj = omAddObjEx(boardObjMan, 0x7FFF, 0, 0, -1, Orb7GuideObjUpdate);
    orb7GuideObj->data = work;
    for (i = 0; i < 10; i++) {
        /* v17z395: orb6.bin (MP6 capsule.bin) keeps the guide arrow 4 files earlier, at 0x23 ("s3_guide02",
           the same model as MP7's 0x27). Its 0x27 is a picture: read as a model it crashed in PaletteLoad
           after an orb throw on the MP6 boards (data num 0x7B0027) */
        work->arrow[i].mdl = BoardModelCreate(OrbDataNum(Orb6On() ? 0x23 : 0x27), NULL, 1);
        BoardModelLayerSet(work->arrow[i].mdl, 5);
        BoardModelVisibilitySet(work->arrow[i].mdl, 0);
    }
}

static void Orb7GuideObjRotYSet(s32 space, float angle)
{
    ORB7GUIDEWORK *work;
    ORB7GUIDE *a;
    Vec pos;
    s32 i;

    if (orb7GuideObj == NULL) {
        return;
    }
    work = orb7GuideObj->data;
    BoardSpacePosGet(0, space, &pos);
    for (i = 0, a = work->arrow; i < 10; i++, a++) {
        if (BoardModelVisibilityGet(a->mdl)) {
            continue;
        }
        BoardModelRotSet(a->mdl, 0.0f, angle, 0.0f);
        BoardModelPosSet(a->mdl, pos.x + 150.0f * sind(angle), pos.y + 10.0f, pos.z + 150.0f * cosd(angle));
        BoardModelScaleSet(a->mdl, 0.0f, 0.0f, 0.0f);
        BoardModelVisibilitySet(a->mdl, 1);
        BoardModelLayerSet(a->mdl, 5);
        BoardModelAttrSet(a->mdl, HU3D_ATTR_ZCMP_OFF);
        a->mode = 0;
        a->angle = 0;
        a->scale = 0.0f;
        break;
    }
    work->shrink = 0;
    work->wait = 1;
}

static void Orb7GuideObjGrowSet(void)
{
    if (orb7GuideObj != NULL) {
        ((ORB7GUIDEWORK *)orb7GuideObj->data)->shrink = 1;
    }
}

static void Orb7GuideObjKill(void)
{
    orb7GuideObj = NULL; /* the object kills its arrows on its next run */
}

/* ---- target markers and the cursor ring (CapsuleSelectObj) ---- */

typedef struct orb7_mark {
    s16 mdl;
    s16 pad;
    s32 mode;
    s32 space;
    s32 unkC;
    float t;
} ORB7MARK;

typedef struct orb7_select_work {
    ORB7MARK mark[32];
    ORB7MARK cursor; /* mdl = sprite model with one flat turning ring */
    ANIMDATA *anim;
} ORB7SELECTWORK;

static OMOBJ *orb7SelectObj;

static void Orb7SelectObjUpdate(OMOBJ *obj)
{
    ORB7SELECTWORK *work = obj->data;
    ORB7EFFPART *part;
    Vec pos;
    Vec rot;
    s32 i;

    if (BoardIsKill() || orb7SelectObj == NULL) {
        for (i = 0; i < 32; i++) {
            BoardModelKill(work->mark[i].mdl);
        }
        Hu3DModelKill(work->cursor.mdl);
        Orb7AnimKill(work->anim);
        omDelObjEx(boardObjMan, obj); /* audit 12-11: omDelObjEx frees obj->data itself (was freed twice) */
        if (orb7SelectObj == obj) {
            orb7SelectObj = NULL;
        }
        return;
    }
    for (i = 0; i < 32; i++) {
        if (work->mark[i].space > 0) {
            BoardSpacePosGet(0, work->mark[i].space, &pos);
            BoardSpaceRotGet(0, work->mark[i].space, &rot);
            BoardModelPosSet(work->mark[i].mdl, pos.x, pos.y + 10.0f, pos.z);
            BoardModelRotSetV(work->mark[i].mdl, &rot);
        }
    }
    part = Orb7EffDataGet(work->cursor.mdl)->part;
    if (work->cursor.space > 0) {
        BoardSpacePosGet(0, work->cursor.space, &pos);
        part->pos.x = pos.x;
        part->pos.y = pos.y + 10.0f;
        part->pos.z = pos.z;
        part->rot.x = 90.0f;
        part->rot.y += 2.5f;
        part->rot.z = 0.0f;
        if (part->rot.y > 360.0f) {
            part->rot.y -= 360.0f;
        }
    }
    switch (work->cursor.mode) {
        case 1:
            work->cursor.mode++;
            part->active = 1;
            break;
        case 2:
            work->cursor.t += 0.2f;
            if (work->cursor.t >= 1.0f) {
                work->cursor.t = 1.0f;
                work->cursor.mode++;
            }
            part->scale = 300.0f * work->cursor.t;
            break;
        case 10:
            work->cursor.t -= 0.2f;
            if (work->cursor.t <= 0.001f) {
                part->active = 0;
                work->cursor.t = 0.001f;
                work->cursor.mode++;
            }
            part->scale = 300.0f * work->cursor.t;
            break;
    }
}

static void Orb7SelectObjCreate(void)
{
    ORB7SELECTWORK *work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7SELECTWORK), HU_MEMNUM_OVL);
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;

    memset(work, 0, sizeof(ORB7SELECTWORK));
    orb7SelectObj = omAddObjEx(boardObjMan, 0x7FFF, 0, 0, -1, Orb7SelectObjUpdate);
    orb7SelectObj->data = work;
    for (i = 0; i < 32; i++) {
        work->mark[i].mdl = BoardModelCreate(OrbDataNum(0x28), NULL, 1);
        BoardModelVisibilitySet(work->mark[i].mdl, 0);
        BoardModelAttrSet(work->mark[i].mdl, HU3D_MOTATTR_LOOP);
        BoardModelLayerSet(work->mark[i].mdl, 5);
        BoardModelScaleSet(work->mark[i].mdl, 2.0f, 2.0f, 2.0f);
    }
    work->anim = Orb7AnimRead(0x2B);
    work->cursor.mdl = Orb7EffCreate(work->anim, 1);
    Hu3DModelLayerSet(work->cursor.mdl, 5);
    data = Orb7EffDataGet(work->cursor.mdl);
    data->blend = 1;
    data->attr = 0x4F; /* flat, turned on 3 axes (MP7 MBEffect unk21 |= 0x10) */
    part = data->part;
    part->active = 1;
    part->scale = 0.0f;
    part->color.r = 0xFF;
    part->color.g = 0xFF;
    part->color.b = 0;
    part->color.a = 0xFF;
    part->pos.x = part->pos.y = part->pos.z = 0.0f;
    part->rot.x = 0.0f;
    part->rot.y = 360.0f * Orb7EffRand();
    part->rot.z = 0.0f;
    part->pat = 0;
}

static void Orb7SelectObjAddAll(void)
{
    ORB7SELECTWORK *work = orb7SelectObj->data;
    Vec pos;
    Vec rot;
    s32 n = 0;
    s32 i;

    for (i = 1; i < orb7PosTblNum && n < 32; i++) {
        if (orb7PosTbl[i].flag & 1) {
            BoardSpacePosGet(0, i, &pos);
            BoardSpaceRotGet(0, i, &rot);
            BoardModelPosSet(work->mark[n].mdl, pos.x, pos.y + 10.0f, pos.z);
            BoardModelRotSetV(work->mark[n].mdl, &rot);
            work->mark[n].space = i;
            work->mark[n].mode = 1;
            n++;
        }
    }
}

static void Orb7SelectObjDispSet(BOOL on)
{
    ORB7SELECTWORK *work = orb7SelectObj->data;
    s32 i;

    for (i = 0; i < 32; i++) {
        BoardModelVisibilitySet(work->mark[i].mdl, (work->mark[i].mode == 1 && on) ? 1 : 0);
    }
}

static void Orb7SelectObjPosSet(s32 space)
{
    ORB7SELECTWORK *work = orb7SelectObj->data;

    work->cursor.space = space;
    work->cursor.mode = 1;
    work->cursor.t = 0.0f;
}

static void Orb7SelectObjNext(void)
{
    ((ORB7SELECTWORK *)orb7SelectObj->data)->cursor.mode = 10;
}

static void Orb7SelectObjKill(void)
{
    orb7SelectObj = NULL;
}

/* ---- PosSetMain / PosSetComMain ---- */

static s16 orb7PosHelpWin = -1;
static char orb7PosHelpText[96];

static void Orb7PosKill(s16 *camMdl)
{
    Orb7GuideObjKill();
    Orb7SelectObjKill();
    if (*camMdl != -1) {
        BoardModelKill(*camMdl);
    }
    *camMdl = -1;
    if (orb7PosHelpWin != -1) {
        HuWinKill(orb7PosHelpWin);
    }
    orb7PosHelpWin = -1;
}

/* the screen-space angle of a direction on the board (MP7 CameraXZAngleGet) */
static float Orb7CameraXZAngle(float angle)
{
    Vec rot;

    BoardCameraRotGet(&rot);
    return Orb7AngleWrap(angle - rot.y);
}

static s32 Orb7PosMain(s32 player, s32 orb)
{
    s16 nbr[2 * ORB7_POS_LINK];
    float nbrAngle[2 * ORB7_POS_LINK];
    float nbrScreen[2 * ORB7_POS_LINK];
    s32 cur = GWPlayer[player].space_curr;
    s32 prev = cur;
    s32 dir = 1;
    s32 result = -1;
    s32 nbrNum;
    s32 fwdNum;
    s32 backNum;
    s32 mdl;
    s32 slot;
    s16 camMdl;
    BOOL first = TRUE;
    BOOL isTarget;
    BOOL pass;
    float zoom;
    float stkX;
    float stkY;
    float stick;
    float a;
    Vec here;
    Vec to;
    Vec d;
    Vec from;
    s32 steps;
    s32 port = GWPlayer[player].port;
    u32 btn;
    s32 pick;
    s32 i;
    float size[2];

    Orb7SelFocusSet(player, orb, &mdl, &slot);
    BoardModelLayerSet(mdl, 4);
    BoardModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    zoom = BoardCameraZoomGet();
    camMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 10), NULL, 1);
    BoardModelVisibilitySet(camMdl, 0);
    BoardPlayerPosGet(player, &here);
    BoardModelPosSetV(camMdl, &here);
    BoardCameraMotionStartEx(camMdl, NULL, NULL, 3200.0f, -1.0f, 15);
    /* 0x1B0026 "(stick) Choose  (B) Back  (A) Confirm" */
    orb7PosHelpText[0] = 0;
    OrbTextCat(orb7PosHelpText, sizeof(orb7PosHelpText), "\x0E\x0F Choose  \x0E\x04 Back  \x0E\x03 Confirm");
    HuWinMesMaxSizeGet(1, size, (uintptr_t)orb7PosHelpText);
    orb7PosHelpWin = HuWinCreate(288.0f - (0.5f * size[0] - 16.0f), 440.0f - size[1], size[0], size[1], 0);
    HuWinDrawNoSet(orb7PosHelpWin, 0x40);
    HuWinMesSpeedSet(orb7PosHelpWin, 0);
    HuWinMesSet(orb7PosHelpWin, (uintptr_t)orb7PosHelpText);
    Orb7GuideObjCreate();
    Orb7SelectObjCreate();
    Orb7SelectObjAddAll();
    Orb7SelectObjDispSet(TRUE);
    while (TRUE) {
        /* arrive on 'cur' */
        BoardSpacePosGet(0, cur, &here);
        isTarget = (orb7PosTbl[cur].flag & 1) != 0;
        if (isTarget) {
            Orb7SelectObjPosSet(cur);
        }
        nbrNum = 0;
        fwdNum = 0;
        backNum = 0;
        for (i = 0; i < orb7PosTbl[cur].fwdNum; i++) {
            if (orb7PosTbl[orb7PosTbl[cur].fwd[i]].flag != 0) {
                nbr[nbrNum++] = orb7PosTbl[cur].fwd[i];
                fwdNum++;
            }
        }
        for (i = 0; i < orb7PosTbl[cur].backNum; i++) {
            if (orb7PosTbl[orb7PosTbl[cur].back[i]].flag != 0) {
                nbr[nbrNum++] = orb7PosTbl[cur].back[i];
                backNum++;
            }
        }
        pass = !isTarget && fwdNum == 1 && backNum == 1 && cur != GWPlayer[player].space_curr;
        for (i = 0; i < nbrNum; i++) {
            BoardSpacePosGet(0, nbr[i], &to);
            a = atan2d(to.x - here.x, to.z - here.z);
            if (a < 0.0f) {
                a += 360.0f;
            }
            if (a > 360.0f) {
                a -= 360.0f;
            }
            nbrAngle[i] = a;
            nbrScreen[i] = Orb7CameraXZAngle(a);
        }
        if (!pass) {
            for (i = 0; i < nbrNum; i++) {
                Orb7GuideObjRotYSet(cur, nbrAngle[i]);
            }
        }
        if (isTarget) {
            HuAudFXPlay(0); /* MP7 0x25 cursor */
        }
        /* wait for input on 'cur' */
        while (TRUE) {
            stkX = HuPadStkX[port];
            stkY = HuPadStkY[port];
            btn = HuPadBtnDown[port];
            if (first) {
                BoardModelVisibilitySet(mdl, 1);
                BoardCameraMotionWait();
                first = FALSE;
            }
            pick = -1;
            /* (MP7's tutorial CPU stepping is left out: MP4 has no orb tutorial, CPUs use Orb7PosCom) */
            if (pass) {
                pick = (dir > 0) ? nbr[0] : nbr[1];
            }
            else if (btn & PAD_BUTTON_A) {
                if (isTarget) {
                    HuAudFXPlay(2); /* MP7 0x26 decide */
                    result = cur;
                    goto done;
                }
            }
            else if (btn & PAD_BUTTON_B) {
                HuAudFXPlay(3);
                result = -1;
                goto done;
            }
            else if (pick < 0 && (fabs(stkX) >= 8.0f || fabs(stkY) >= 8.0f)) {
                stick = atan2d(stkX, -stkY);
                for (i = 0; i < nbrNum; i++) {
                    a = Orb7AngleWrap(stick - nbrScreen[i]);
                    if (fabs(a) < 45.0f) {
                        pick = nbr[i];
                    }
                }
            }
            HuPrcVSleep();
            if (pick > 0 && pick != cur) {
                break;
            }
        }
        /* glide to 'pick' */
        Orb7GuideObjGrowSet();
        Orb7SelectObjNext();
        from = here;
        BoardSpacePosGet(0, pick, &to);
        VECSubtract(&to, &from, &d);
        steps = VECMag(&d) / 30.000002f;
        for (i = 1; i < steps; i++) {
            VECSubtract(&to, &from, &d);
            VECScale(&d, &d, (float)i / steps);
            VECAdd(&from, &d, &d);
            BoardModelPosSetV(camMdl, &d);
            HuPrcVSleep();
        }
        for (i = 0; i < nbrNum; i++) {
            if (nbr[i] == pick) {
                break;
            }
        }
        dir = (i < fwdNum) ? 1 : -1;
        prev = cur;
        cur = pick;
    }
done:
    (void)prev;
    Orb7PosKill(&camMdl);
    BoardCameraMotionStartEx(BoardPlayerModelGet(player), NULL, NULL, zoom, -1.0f, 15);
    BoardCameraMotionWait();
    BoardCameraTargetPlayerSet(player);
    return result;
}

/* PosSetComMain: no cursor; 30% a Koopa Kid Space, else a target without an orb, else any target */
static s32 Orb7PosCom(s32 player, s32 orb)
{
    s32 here = GWPlayer[player].space_curr;
    s16 list[256];
    s32 num = 0;
    s32 mdl;
    s32 slot;
    s32 result;
    s32 i;

    if (orb7PosComBack[player & 3]) {
        Orb7PosListGet(here, 0, orb7PosBehind);
    }
    else {
        Orb7PosListGet(here, orb7PosAhead, orb7PosBehind);
    }
    orb7PosTbl[here].flag = 0x8000;
    for (i = 1; i < orb7PosTblNum && num < 256; i++) {
        if (i != here && (orb7PosTbl[i].flag & 1) && OrbMasuGet(i) == ORB_KOOPA_KID) {
            list[num++] = i;
        }
    }
    if (Orb6On() || 100.0f * Orb7EffRand() < 70.0f) {
        num = 0; /* MP6 CapSelectMasuCom: no Koopa Kid Spaces, empty targets first */
    }
    if (num <= 0) {
        for (i = 1; i < orb7PosTblNum && num < 256; i++) {
            if (i != here && (orb7PosTbl[i].flag & 1) && OrbMasuGet(i) == ORB_NONE) {
                list[num++] = i;
            }
        }
    }
    if (num <= 0) {
        for (i = 1; i < orb7PosTblNum && num < 256; i++) {
            if (i != here && (orb7PosTbl[i].flag & 1)) {
                list[num++] = i;
            }
        }
    }
    if (num <= 0) {
        result = -1;
    }
    else if (num <= 1) {
        result = list[0];
    }
    else {
        result = list[BoardRandMod(num)];
    }
    if (Orb6On()) { /* MP6: a new orb shows at 250 over the player at 1.2; sound 0x404 on the pick */
        Vec pos;

        Orb7SelResultGet(player, &mdl, &slot);
        if (mdl == -1) {
            Orb7SelFocusSet(player, orb, &mdl, &slot);
            BoardPlayerPosGet(player, &pos);
            BoardModelPosSet(mdl, pos.x, pos.y + 250.0f, pos.z);
            BoardModelScaleSet(mdl, 1.2f, 1.2f, 1.2f);
        }
        if (result >= 0) {
            HuAudMp6FXPlay(0x404);
        }
    }
    Orb7SelFocusSet(player, orb, &mdl, &slot);
    BoardModelLayerSet(mdl, 4);
    BoardModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    return result;
}

/* ---- v17z316: the Mario Party 6 throw target picker (capsule.s mbCapSelectMasu, CapSelectMasuPlayer,
 * CapGuide*, CapEffMasuOk*, CapEffHilite*) -------------------------------------------------------------
 * MP6's picker is the parent of MP7's: the same map of 5 counted spaces each way, the same arrows
 * (capsule.bin 0x23), the same stick rule and the same pass-through of plain path spaces. What MP6 does
 * its own way: the player's own space is never a target; targets carry the 3D marker 0x24 and the cursor
 * is the 3D model 0x25 (grows 0.2 a frame, lies on the space 10 up, turned with it); every 19 frames on a
 * target a flat ring (capsule.bin 0x32, additive) grows from 50 to 500 over 18 frames and fades, in the
 * orb's colour (capsuleMasuSelectColorTbl by mbCapColorGet); the orb rises from 100 to 250 over the
 * player and grows to 1.2 over 18 frames (only when the ring left no model); help 0x370024 at y 284,
 * "Where do you want to throw your Orb?" (0x370034, type 6, 8 up) from the first space on; sound 0x403
 * on each target, 0x404 on A, none on B; A ends with a 1-frame dissolve out (the throw fades back in over
 * 15 frames) and the camera snaps back to the player. */

void Orb6DissolveOut(void)
{
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSS, 1);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

void Orb6DissolveIn(s32 time)
{
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSS, time);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

/* CapEffMasuOk: 32 markers + the cursor */
typedef struct orb6_masu_ok {
    s16 mdl;
    s16 pad;
    s32 mode;
    s32 space;
    float t;
} ORB6MASUOK;

typedef struct orb6_masu_ok_work {
    ORB6MASUOK mark[32];
    ORB6MASUOK cursor;
} ORB6MASUOKWORK;

static OMOBJ *orb6MasuOkObj;

static void Orb6MasuOkPlace(ORB6MASUOK *m)
{
    Vec pos;
    Vec rot;

    BoardSpacePosGet(0, m->space, &pos);
    BoardSpaceRotGet(0, m->space, &rot);
    pos.y += 10.0f;
    BoardModelPosSetV(m->mdl, &pos);
    BoardModelRotSetV(m->mdl, &rot);
}

static void Orb6MasuOkUpdate(OMOBJ *obj)
{
    ORB6MASUOKWORK *work = obj->data;
    ORB6MASUOK *c = &work->cursor;
    s32 i;

    if (BoardIsKill() || orb6MasuOkObj == NULL) {
        for (i = 0; i < 32; i++) {
            BoardModelKill(work->mark[i].mdl);
        }
        BoardModelKill(c->mdl);
        omDelObjEx(boardObjMan, obj);
        if (orb6MasuOkObj == obj) {
            orb6MasuOkObj = NULL;
        }
        return;
    }
    for (i = 0; i < 32; i++) {
        if (work->mark[i].space > 0) {
            Orb6MasuOkPlace(&work->mark[i]);
        }
    }
    if (c->space > 0) {
        Orb6MasuOkPlace(c);
    }
    switch (c->mode) {
        case 1:
            c->mode++;
            break;
        case 2:
            c->t += 0.2f;
            if (c->t >= 1.0f) {
                c->t = 1.0f;
                c->mode++;
            }
            BoardModelScaleSet(c->mdl, c->t, c->t, c->t);
            break;
        case 10:
            c->t -= 0.2f;
            if (c->t <= 0.001f) {
                BoardModelVisibilitySet(c->mdl, 0);
                c->t = 0.001f;
                c->mode++;
            }
            BoardModelScaleSet(c->mdl, c->t, c->t, c->t);
            break;
    }
}

static s16 Orb6MasuOkMdlCreate(s32 file)
{
    s16 mdl = BoardModelCreate(OrbDataNum(file), NULL, 1);

    BoardModelVisibilitySet(mdl, 0);
    BoardModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    BoardModelLayerSet(mdl, 5);
    return mdl;
}

static void Orb6MasuOkCreate(void)
{
    ORB6MASUOKWORK *work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6MASUOKWORK), HU_MEMNUM_OVL);
    s32 i;

    memset(work, 0, sizeof(ORB6MASUOKWORK));
    orb6MasuOkObj = omAddObjEx(boardObjMan, 0x7FFF, 0, 0, -1, Orb6MasuOkUpdate);
    orb6MasuOkObj->data = work;
    for (i = 0; i < 32; i++) {
        work->mark[i].mdl = Orb6MasuOkMdlCreate(0x24);
    }
    work->cursor.mdl = Orb6MasuOkMdlCreate(0x25);
}

static void Orb6MasuOkAddAll(void)
{
    ORB6MASUOKWORK *work = orb6MasuOkObj->data;
    s32 n = 0;
    s32 i;

    for (i = 1; i < orb7PosTblNum && n < 32; i++) {
        if (orb7PosTbl[i].flag & 1) {
            work->mark[n].space = i;
            work->mark[n].mode = 1;
            Orb6MasuOkPlace(&work->mark[n]);
            n++;
        }
    }
}

static void Orb6MasuOkDispSet(BOOL on)
{
    ORB6MASUOKWORK *work = orb6MasuOkObj->data;
    s32 i;

    for (i = 0; i < 32; i++) {
        BoardModelVisibilitySet(work->mark[i].mdl, (work->mark[i].mode == 1 && on) ? 1 : 0);
    }
}

static void Orb6MasuOkPosSet(s32 space)
{
    ORB6MASUOK *c = &((ORB6MASUOKWORK *)orb6MasuOkObj->data)->cursor;

    c->space = space;
    Orb6MasuOkPlace(c);
    BoardModelVisibilitySet(c->mdl, 1);
    BoardModelScaleSet(c->mdl, 0.001f, 0.001f, 0.001f);
    c->mode = 1;
    c->t = 0.0f;
}

static void Orb6MasuOkKill(void)
{
    orb6MasuOkObj = NULL; /* the object kills its models on its next run */
}

static void Orb6MasuOkNext(void)
{
    ((ORB6MASUOKWORK *)orb6MasuOkObj->data)->cursor.mode = 10;
}

/* CapEffHilite: three flat-ring pictures (capsuleHiliteFileTbl 0x31-0x33), 32 rings each. A ring: phase 0
   over 'in' frames, phase 1 over 'out' frames; ease 1 = sin(90 t), 2 = cos(90 (1 - t)); size s2 x (s0 + e (1 - s0))
   then s2 x (1 + e (s1 - 1)), alpha a x e then a x (1 - e) */
typedef struct orb6_hilite_work {
    s16 mdl[3];
    s16 pad;
    s32 num;
    ANIMDATA *anim[3];
} ORB6HILITEWORK;

static OMOBJ *orb6HiliteObj;

static float Orb6HiliteEase(s32 ease, float t)
{
    switch (ease) {
        case 1:
            return sind(90.0f * t);
        case 2:
            return cosd(90.0f * (1.0f - t));
        default:
            return t;
    }
}

static void Orb6HiliteUpdate(OMOBJ *obj)
{
    ORB6HILITEWORK *work = obj->data;
    ORB7EFFDATA *data;
    ORB7EFFPART *p;
    float t;
    s32 i;
    s32 k;

    if (BoardIsKill() || orb6HiliteObj == NULL) {
        for (i = 0; i < 3; i++) {
            Hu3DModelKill(work->mdl[i]);
            Orb7AnimKill(work->anim[i]);
        }
        omDelObjEx(boardObjMan, obj);
        if (orb6HiliteObj == obj) {
            orb6HiliteObj = NULL;
        }
        return;
    }
    for (i = 0; i < 3; i++) {
        if (work->num <= 0) {
            Hu3DModelAttrSet(work->mdl[i], HU3D_ATTR_DISPOFF);
            continue;
        }
        Hu3DModelAttrReset(work->mdl[i], HU3D_ATTR_DISPOFF);
        data = Orb7EffDataGet(work->mdl[i]);
        for (k = 0, p = data->part; k < data->num; k++, p++) {
            if (p->scale <= 0.0f) {
                continue;
            }
            if (p->mode == 0) {
                t = (p->f20 > 0.0f) ? ++p->time / p->f20 : 1.0f;
                t = Orb6HiliteEase(p->count, t);
                p->scale = p->f1C * (p->f14 + t * (1.0f - p->f14));
                p->color.a = (u8)(s32)(p->f28 * t);
                if (t >= 1.0f) {
                    p->scale = p->f1C;
                    p->color.a = (u8)(s32)p->f28;
                    p->mode++;
                    p->time = 0;
                }
            }
            else if (p->mode == 1) {
                t = (p->f24 > 0.0f) ? ++p->time / p->f24 : 1.0f;
                t = Orb6HiliteEase(p->count, t);
                p->scale = p->f1C * (1.0f + t * (p->f18 - 1.0f));
                p->color.a = (u8)(s32)(p->f28 * (1.0f - t));
                if (t >= 1.0f) {
                    p->scale = 0.0f;
                    p->active = 0;
                    work->num--;
                }
            }
        }
    }
}

static void Orb6HiliteCreate(void)
{
    ORB6HILITEWORK *work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6HILITEWORK), HU_MEMNUM_OVL);
    ORB7EFFDATA *data;
    void *raw;
    s32 i;

    memset(work, 0, sizeof(ORB6HILITEWORK));
    orb6HiliteObj = omAddObjEx(boardObjMan, 0x7FFF, 0, 0, -1, Orb6HiliteUpdate);
    orb6HiliteObj->data = work;
    for (i = 0; i < 3; i++) {
        raw = HuDataReadNum(OrbDataNum(0x31 + i), HU_MEMNUM_OVL); /* not Orb7AnimRead: MP6's own numbers */
        work->anim[i] = (raw != NULL) ? HuSprAnimRead(raw) : NULL;
        work->mdl[i] = Orb7EffCreate(work->anim[i], 32);
        Hu3DModelLayerSet(work->mdl[i], 5);
        data = Orb7EffDataGet(work->mdl[i]);
        data->blend = 1;
        data->attr = ORB7_EFF_NOTEX | ORB7_EFF_SCREEN | ORB7_EFF_ROT3; /* MP6 0xE */
    }
}

static void Orb6HiliteAdd(Vec *pos, Vec *rot, const float *size, s32 in, s32 out, s32 pic, s32 ease, GXColor *color)
{
    ORB6HILITEWORK *work;
    ORB7EFFDATA *data;
    ORB7EFFPART *p;
    s32 k;

    if (orb6HiliteObj == NULL) {
        return;
    }
    work = orb6HiliteObj->data;
    data = Orb7EffDataGet(work->mdl[pic % 3]);
    for (k = 0, p = data->part; k < data->num; k++, p++) {
        if (p->scale <= 0.0f) {
            break;
        }
    }
    if (k >= data->num) {
        return;
    }
    p->time = 0;
    p->mode = 0;
    p->pos = *pos;
    p->f14 = size[0];
    p->f18 = size[1];
    p->f1C = size[2];
    p->f20 = in;
    p->f24 = out;
    p->f28 = color->a;
    p->scale = size[2];
    p->color = *color;
    p->rot = *rot;
    p->pat = 0;
    p->count = ease;
    p->active = 1;
    work->num++;
}

static void Orb6HiliteKill(void)
{
    orb6HiliteObj = NULL;
}

static s16 orb6PosWin = -1;
static char orb6PosText[64];

/* CapAngleSumWrap: both into 0..360, the difference into -180..180 */
static float Orb6AngleSumWrap(float a, float b)
{
    float d;

    if (a >= 360.0f) {
        a -= 360.0f;
    }
    else if (a < 0.0f) {
        a += 360.0f;
    }
    if (b >= 360.0f) {
        b -= 360.0f;
    }
    else if (b < 0.0f) {
        b += 360.0f;
    }
    d = a - b;
    if (d <= -180.0f) {
        d += 360.0f;
    }
    else if (d >= 180.0f) {
        d -= 360.0f;
    }
    return d;
}

/* CapCameraXZAngleGet: the direction turned by the camera's rotation, read back on the XZ plane */
static float Orb6CameraXZAngle(float angle)
{
    Vec rot;
    Vec v;
    Mtx m;

    BoardCameraRotGet(&rot);
    mtxRot(m, rot.x, rot.y, rot.z);
    v.x = sind(angle);
    v.y = 0.0f;
    v.z = cosd(angle);
    PSMTXMultVec(m, &v, &v);
    return atan2d(v.x, v.z);
}
static s16 orb6PosHelpWin = -1;

static void Orb6PosWinKill(void)
{
    if (orb6PosHelpWin != -1) {
        HuWinKill(orb6PosHelpWin);
    }
    orb6PosHelpWin = -1;
    if (orb6PosWin != -1) {
        HuWinKill(orb6PosWin);
    }
    orb6PosWin = -1;
}

void Hu3DZClear(s16 layerNo);

static s32 Orb6PosMain(s32 player, s32 orb)
{
    static const float rotTbl[6] = { -90.0f, 0.0f, 0.0f, 0.0f, 10.0f, 50.0f }; /* capsuleMasuSelectRotTbl */
    static const GXColor colorTbl[4] = { /* capsuleMasuSelectColorTbl */
        { 0xC0, 0xFF, 0xC0, 0xFF }, { 0xFF, 0xFF, 0xC0, 0xFF }, { 0xFF, 0xC0, 0xC0, 0xFF }, { 0xC0, 0xFF, 0xFF, 0xFF },
    };
    s16 nbr[2 * ORB7_POS_LINK];
    float nbrAngle[2 * ORB7_POS_LINK];
    float nbrScreen[2 * ORB7_POS_LINK];
    s32 cur = GWPlayer[player].space_curr;
    s32 last = -1;
    s32 dir = 1;
    s32 result = -1;
    s32 nbrNum;
    s32 fwdNum;
    s32 backNum;
    s32 ringMdl;
    s32 ringSlot;
    s32 mdl;
    s32 hilite = 0;
    s32 rise = 0;
    s32 port = GWPlayer[player].port;
    s32 steps;
    s32 pick;
    s32 i;
    s16 camMdl;
    BOOL first = TRUE;
    BOOL winDone = FALSE;
    BOOL isTarget;
    BOOL pass;
    float zoom;
    float stkX;
    float stkY;
    float stick;
    float best;
    float a;
    float t = 1.0f;
    float size[2];
    u32 btn;
    Vec here;
    Vec to;
    Vec d;
    Vec from;
    Vec rot;
    GXColor color;

    orb7PosTbl[cur].flag = 0x8000; /* CapSelectMasuPlayer: the player's own space is no target */
    Orb6HiliteCreate();
    Orb7SelResultGet(player, &ringMdl, &ringSlot);
    Orb7SelResultReset(player);
    if (ringMdl != -1) {
        mdl = ringMdl;
    }
    else {
        mdl = Orb7MdlCreate(orb);
        BoardModelVisibilitySet(mdl, 0);
        BoardPlayerPosGet(player, &here);
        BoardModelPosSet(mdl, here.x, here.y + 250.0f, here.z);
        BoardModelScaleSet(mdl, 1.2f, 1.2f, 1.2f);
    }
    /* v17z396 (Kyle 12-18: "when you go to throw an orb and it appears above you, the space on castaway bay
       was rendering on top of it"): MP6 shows the held orb over everything while you aim and throw. It goes
       to layer 6, whose depth buffer is cleared first (OrbThrowExec takes the clear off after the throw) */
    BoardModelLayerSet(mdl, 6);
    Hu3DLayerHookSet(6, Hu3DZClear);
    BoardModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    zoom = BoardCameraZoomGet();
    camMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 10), NULL, 1);
    BoardModelVisibilitySet(camMdl, 0);
    BoardPlayerPosGet(player, &here);
    BoardModelPosSetV(camMdl, &here);
    BoardCameraMotionStartEx(camMdl, NULL, NULL, 3200.0f, -1.0f, 15);
    /* 0x370024 "(stick) Choose  (B) Go back  (A) OK" (mbWinCreateHelp, moved to 284) */
    orb7PosHelpText[0] = 0;
    OrbTextCat(orb7PosHelpText, sizeof(orb7PosHelpText), "\x0E\x0F Choose \x0E\x04 Go back \x0E\x03 OK");
    HuWinMesMaxSizeGet(1, size, (uintptr_t)orb7PosHelpText);
    orb6PosHelpWin = HuWinCreate(288.0f - (0.5f * size[0] - 16.0f), 284.0f, size[0], size[1], 0);
    HuWinDrawNoSet(orb6PosHelpWin, 0x40);
    HuWinMesSpeedSet(orb6PosHelpWin, 0);
    HuWinMesSet(orb6PosHelpWin, (uintptr_t)orb7PosHelpText);
    Orb7GuideObjCreate();
    Orb6MasuOkCreate();
    Orb6MasuOkAddAll();
    Orb6MasuOkDispSet(TRUE);
    while (TRUE) {
        BoardSpacePosGet(0, cur, &here);
        isTarget = (orb7PosTbl[cur].flag & 1) != 0;
        if (isTarget) {
            Orb6MasuOkPosSet(cur);
        }
        nbrNum = 0;
        fwdNum = 0;
        backNum = 0;
        for (i = 0; i < orb7PosTbl[cur].fwdNum; i++) {
            if (orb7PosTbl[orb7PosTbl[cur].fwd[i]].flag != 0) {
                nbr[nbrNum++] = orb7PosTbl[cur].fwd[i];
                fwdNum++;
            }
        }
        for (i = 0; i < orb7PosTbl[cur].backNum; i++) {
            if (orb7PosTbl[orb7PosTbl[cur].back[i]].flag != 0) {
                nbr[nbrNum++] = orb7PosTbl[cur].back[i];
                backNum++;
            }
        }
        pass = !isTarget && fwdNum == 1 && backNum == 1 && cur != GWPlayer[player].space_curr;
        if (!pass && !winDone) { /* CapSelectMasuWinCreate: once, from the first space shown */
            winDone = TRUE;
            orb6PosText[0] = 0;
            OrbTextCat(orb6PosText, sizeof(orb6PosText), "Where do you want to throw your Orb?");
            orb6PosWin = Orb6WinCreate(36.0f, 352.0f - 8.0f, 504.0f, 96.0f, PPC_MES_PTR(orb6PosText));
        }
        for (i = 0; i < nbrNum; i++) {
            BoardSpacePosGet(0, nbr[i], &to);
            a = (s16)(90.0f - atan2d(to.z - here.z, to.x - here.x)); /* stored as a whole number */
            if (a < 0.0f) {
                a += 360.0f;
            }
            if (a > 360.0f) {
                a -= 360.0f;
            }
            nbrAngle[i] = a;
            nbrScreen[i] = Orb6CameraXZAngle(a);
        }
        if (!pass) {
            for (i = 0; i < nbrNum; i++) {
                Orb7GuideObjRotYSet(cur, nbrAngle[i]);
            }
        }
        if (isTarget) {
            HuAudMp6FXPlay(0x403);
        }
        while (TRUE) {
            stkX = HuPadStkX[port];
            stkY = HuPadStkY[port];
            btn = HuPadBtnDown[port];
            if (first) { /* the orb rises over the player while the camera pulls out */
                BoardModelVisibilitySet(mdl, 1);
                do {
                    if (ringMdl == -1) {
                        t = ++rise / 18.0f;
                        if (t > 1.0f) {
                            t = 1.0f;
                        }
                        BoardPlayerPosGet(player, &from);
                        from.y += 100.0f + 150.0f * sind(90.0f * t);
                        BoardModelPosSetV(mdl, &from);
                        BoardModelScaleSet(mdl, 1.2f * sind(90.0f * t), 1.2f * sind(90.0f * t), 1.2f * sind(90.0f * t));
                    }
                    else {
                        t = 1.0f;
                    }
                    HuPrcVSleep();
                } while (!BoardCameraMotionIsDone() || t < 1.0f);
                first = FALSE;
            }
            if (isTarget && --hilite <= 0) {
                BoardSpacePosGet(0, cur, &to);
                BoardSpaceRotGet(0, cur, &rot);
                to.y += 3.0f;
                rot.x += rotTbl[0];
                rot.y += rotTbl[1];
                rot.z += rotTbl[2];
                color = colorTbl[Orb6ThrowColorGet(orb)];
                Orb6HiliteAdd(&to, &rot, &rotTbl[3], 1, 18, 1, 2, &color);
                hilite = 19;
            }
            pick = -1;
            if (pass) {
                pick = (dir > 0) ? nbr[0] : nbr[fwdNum];
            }
            else if (btn & PAD_BUTTON_A) {
                if (isTarget) {
                    HuAudMp6FXPlay(0x404);
                    result = cur;
                    goto done;
                }
            }
            else if (btn & PAD_BUTTON_B) {
                result = -1;
                goto done;
            }
            else if (fabs(stkX) >= 8.0f || fabs(stkY) >= 8.0f) {
                stick = atan2d(stkX, -stkY);
                best = 180.0f;
                for (i = 0; i < nbrNum; i++) {
                    a = Orb6AngleSumWrap(nbrScreen[i], stick);
                    if (fabs(a) < 45.0f && fabs(a) < best) {
                        best = fabs(a);
                        pick = nbr[i];
                    }
                }
            }
            HuPrcVSleep();
            if (pick > 0 && pick != cur) {
                break;
            }
        }
        Orb7GuideObjGrowSet();
        Orb6MasuOkNext();
        from = here;
        BoardSpacePosGet(0, pick, &to);
        VECSubtract(&to, &from, &d);
        steps = VECMag(&d) / 30.0f;
        for (i = 1; i < steps; i++) {
            VECSubtract(&to, &from, &d);
            VECScale(&d, &d, (float)i / steps);
            VECAdd(&from, &d, &d);
            BoardModelPosSetV(camMdl, &d);
            HuPrcVSleep();
        }
        for (i = 0; i < nbrNum; i++) {
            if (nbr[i] == pick) {
                break;
            }
        }
        dir = (i < fwdNum) ? 1 : -1;
        last = cur;
        cur = pick;
    }
done:
    (void)last;
    Orb6PosWinKill();
    if (result != -1) {
        Orb6DissolveOut();
        Orb7SelResultSet(player, mdl, (ringMdl != -1) ? ringSlot : 0); /* the throw (Orb7ThrowMain) takes it */
    }
    else if (ringMdl != -1) {
        Orb7SelResultSet(player, ringMdl, ringSlot); /* mbCapSelectResultSet: back into the ring */
    }
    else {
        Orb7MdlKill(mdl);
    }
    Orb7GuideObjKill();
    Orb6MasuOkKill();
    Orb6HiliteKill();
    BoardModelKill(camMdl);
    BoardCameraMotionStartEx(BoardPlayerModelGet(player), NULL, NULL, zoom, -1.0f, 1); /* time -1 = 1 frame */
    BoardCameraMotionWait();
    BoardCameraTargetPlayerSet(player);
    return result;
}

/* MBCapsulePosSet for a thrown orb: the target space, or -1 (B: back to the orb ring) */
s32 Orb7PosSet(s32 player, s32 orb)
{
    s32 result;

    if (!Orb7PosTblAlloc()) {
        return -1;
    }
    if (GWPlayer[player].com) {
        result = Orb7PosCom(player, orb);
    }
    else {
        Orb7PosListGet(GWPlayer[player].space_curr, orb7PosAhead, orb7PosBehind);
        result = Orb6On() ? Orb6PosMain(player, orb) : Orb7PosMain(player, orb);
    }
    Orb7PosTblFree();
    return result;
}

/* ---- batch 2: self orbs (capitem.c) --------------------------------------------------------------- */

/* MBCapsuleKinokoGlowEffAdd: a spark round 'pos' (spread x/y centred, z one way), type 2 = rising and
   turning; MBCapsuleKinokoGlowEffTimeSet: grow to full size at 'peak' % of its life, then fade */
s32 Orb7KinokoGlowEffAdd(ORB7EFF *obj, Vec *pos, s32 life, s32 type, GXColor *color, float scale,
                                float sx, float sy, float sz)
{
    Vec p;
    Vec vel;
    GXColor c;
    float rot;
    float grav;
    float t;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return -1;
    }

    p.x = pos->x + sx * (-0.5f + Orb7EffRand());
    p.y = pos->y + sy * (-0.5f + Orb7EffRand());
    p.z = pos->z + sz * Orb7EffRand();
    vel.x = vel.z = 0.0f;
    switch (type) {
        case 1:
            vel.y = -1.0f * (1.0f + 0.2f * Orb7EffRand());
            rot = 0.0f;
            grav = 0.0f;
            break;
        case 2:
            vel.y = 1.0f + 0.2f * Orb7EffRand();
            rot = 0.05f + 0.02f * Orb7EffRand();
            grav = 0.0f;
            if (BoardRandMod(0x8000) & 1) {
                rot = -rot;
            }
            break;
        case 3:
            vel.y = 0.0f;
            rot = 0.05f + 0.02f * Orb7EffRand();
            grav = 0.08166666f;
            if (BoardRandMod(0x8000) & 1) {
                rot = -rot;
            }
            break;
        default:
            vel.y = 0.0f;
            rot = 0.0f;
            grav = 0.0f;
            break;
    }
    if (color != NULL) {
        c = *color;
    }
    else {
        t = Orb7EffRand();
        c.r = c.g = c.b = 192.0f + 63.0f * t;
        c.a = 192.0f + 63.0f * Orb7EffRand();
    }
    return Orb7GlowEffAdd(obj, &p, &vel, life, &c, scale, rot, grav);
}

void Orb7KinokoGlowEffTimeSet(ORB7EFF *obj, s32 no, s32 mode, s32 peak)
{
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    data = Orb7EffDataGet(((ORB7GLOWWORK *)obj->data)->mdl);

    if (no < 0 || no >= data->num) {
        return;
    }
    part = &data->part[no];
    part->mode = mode;
    part->time = peak;
    part->count = 0;
    part->scale = 0.0001f;
}

/* MBKinokoObjCreate / KinokoObjUpdate / MBKinokoObjShrinkSet: the mushroom grows (with a little
   overshoot) 250 over the player's head, bobs, then on Shrink spirals down into the player over 90 frames
   while it shrinks; sparks in the orb's colour fall off it the whole time */
typedef struct orb7_kinoko_work {
    s16 mdl;
    s16 pad;
    s32 orb;
    s32 player;
    s32 mode;
    s32 time;
    Vec pos;
    Vec from;
    Vec to;
    Vec home;
    ORB7EFF *glow;
} ORB7KINOKOWORK;

static const s32 orb7KinokoMdlTbl[][2] = { { 0, 0x4A }, { 1, 0x4B }, { 2, 0x4D }, { 3, 0x4E }, { 8, 0x4C }, { -1, 0x4A } };

static void Orb7KinokoEff(ORB7KINOKOWORK *work, float s)
{
    Vec pos;
    GXColor c;
    float t;
    s32 no;

    if (BoardRandMod(0x8000) & 1) {
        return;
    }
    BoardModelPosGet(work->mdl, &pos);
    if (s > 1.0f) {
        s = 1.0f;
    }
    t = Orb7EffRand();
    switch (work->orb) {
        case 0:
            c.r = c.g = c.b = 192.0f + 63.0f * t;
            break;
        case 1:
            Orb7EffColorSet(&c, BoardRandMod(0x8000));
            break;
        case 2:
            c.r = c.g = 100.0f + 63.0f * t;
            c.b = 192.0f + 63.0f * t;
            break;
        default:
            c.r = c.g = c.b = 128.0f + 63.0f * t;
            break;
    }
    c.a = 192.0f + 63.0f * Orb7EffRand();
    t = 0.25f + 0.1f * Orb7EffRand();
    no = Orb7KinokoGlowEffAdd(work->glow, &pos, 60.0f * (0.6f + 3.0f * (-0.5f + Orb7EffRand())), 2, &c,
                              100.0f * s * t, 100.0f * s, 100.0f * s, 50.0f * s);
    if (no >= 0) {
        Orb7KinokoGlowEffTimeSet(work->glow, no, 1, 80.0f + 20.0f * (-0.5f + Orb7EffRand()));
    }
}

static void Orb7KinokoObjUpdate(OMOBJ *obj)
{
    ORB7KINOKOWORK *work = obj->data;
    float s = 1.0f;
    float t;
    float w;
    float a;

    if (BoardIsKill() || obj->work[0] != 0) {
        if (!BoardIsKill()) {
            BoardModelKill(work->mdl);
            Orb7GlowEffKill(work->glow);
        }
        omDelObjEx(boardObjMan, obj); /* audit 12-11: omDelObjEx frees obj->data itself (was freed twice) */
        return;
    }
    switch (work->mode) {
        case 0:
            t = ++work->time / 30.0f;
            s = t + sind(180.0f * t);
            BoardModelScaleSet(work->mdl, s, s, s);
            if (t >= 1.0f) {
                work->mode++;
                work->time = 0;
            }
            break;
        case 1:
            work->time++;
            work->pos = work->home;
            work->pos.y += 0.1f * (100.0f * sind(360.0f * (work->time / 60.0f)));
            BoardModelPosSetV(work->mdl, &work->pos);
            break;
        case 2:
            work->from = work->pos;
            BoardPlayerPosGet(work->player, &work->to);
            work->mode++;
            work->time = 0;
            /* fallthrough */
        case 3:
            t = 1.0f - (++work->time / 90.0f);
            s = t;
            w = sind(180.0f * (t * t));
            a = (work->orb == 8) ? 2.0f * (360.0f * t) : 2.0f * (360.0f * -t);
            BoardPlayerPosGet(work->player, &work->to);
            work->to.y += 50.0f;
            work->pos.x = work->to.x + (work->from.x - work->to.x) * t;
            work->pos.y = work->to.y + (work->from.y - work->to.y) * t;
            work->pos.z = work->to.z + (work->from.z - work->to.z) * t;
            work->pos.x += 1.5f * (100.0f * (w * cosd(a)));
            work->pos.z += 1.5f * (100.0f * (w * sind(a)));
            BoardModelPosSetV(work->mdl, &work->pos);
            BoardModelScaleSet(work->mdl, s, s, s);
            if (t <= 0.0f) {
                BoardModelVisibilitySet(work->mdl, 0);
                work->mode++;
                work->time = 0;
            }
            break;
        case 4:
            s = 0.0f;
            if (++work->time >= 60) {
                obj->work[0] = 1;
                work->mode++;
            }
            break;
    }
    Orb7KinokoEff(work, s);
}

static OMOBJ *Orb7KinokoObjCreate(s32 player, s32 orb)
{
    OMOBJ *obj;
    ORB7KINOKOWORK *work;
    s32 i;

    if (orb == 3) {
        Orb7FXPlay(0x43E);
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7KinokoObjUpdate);
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7KINOKOWORK), HU_MEMNUM_OVL);
    obj->data = work;
    obj->work[0] = 0;
    memset(work, 0, sizeof(ORB7KINOKOWORK));
    for (i = 0; orb7KinokoMdlTbl[i][0] >= 0 && orb7KinokoMdlTbl[i][0] != orb; i++) {
    }
    BoardPlayerPosGet(player, &work->home);
    work->home.y += 250.0f;
    work->mdl = BoardModelCreate(OrbDataNum(orb7KinokoMdlTbl[i][1]), NULL, 0);
    BoardModelPosSetV(work->mdl, &work->home);
    BoardModelScaleSet(work->mdl, 0.001f, 0.001f, 0.001f);
    work->orb = orb;
    work->player = player;
    work->pos = work->from = work->to = work->home;
    work->glow = Orb7GlowEffCreate2();
    Orb7GlowEffBlendModeSet(work->glow, 1);
    return obj;
}

static void Orb7KinokoObjShrinkSet(OMOBJ *obj)
{
    ORB7KINOKOWORK *work = obj->data;

    if (work->mode == 1) {
        Orb7FXPlay(0x441);
        work->mode++;
    }
}

/* MBCapsuleKinoko / SKinoko / PKinoko / MKinoko: the orb cracks open, the mushroom comes out, the bonus
   coins (coinGive), the mushroom goes into the player, then MBPlayerStatusEffSet (the caller) */
void Orb7Kinoko(s32 player, s32 orb, void (*coinGive)(s32 player, s32 orb))
{
    OMOBJ *obj;

    Orb7UseEffCreate(player, orb);
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((Orb7UseEffModeGet(player) < 3) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    obj = Orb7KinokoObjCreate(player, orb);
    HuPrcSleep(30);
    if (coinGive != NULL) {
        coinGive(player, orb); /* MP7 gives them in a child process while the mushroom bobs; MP4's give blocks */
    }
    HuPrcSleep(60);
    Orb7KinokoObjShrinkSet(obj);
    HuPrcSleep(90);
    omVibrate(player, 20, 4, 4);
    HuPrcSleep(60);
}

/* ---- MBCapsuleHone (Snack): the bone comes out of the orb, bobs over the player while the bonus coins
   come out, then spirals down into the player; HoneEffUpdate puts a glow spark on it every frame ---- */
typedef struct {
    s16 mdl;
    s16 pad;
    s32 player;
    s32 orb;
    s32 mode; /* 0 grow, 1 bob, 2 ease, 3 spiral, 4 done */
    s32 time;
    s32 bob;
    BOOL sparkEnd;
    Vec pos;
    ORB7EFF *glow;
} ORB7HONEWORK;

static void Orb7HoneEff(ORB7HONEWORK *work)
{
    Vec pos;
    Vec scale;
    GXColor c;
    float s;
    float t;
    s32 no;

    if (work->sparkEnd) {
        return;
    }
    BoardModelPosGet(work->mdl, &pos);
    BoardModelScaleGet(work->mdl, &scale);
    s = scale.x;
    if (s > 1.0f) {
        s = 1.0f;
    }
    if (s <= 0.2f || !BoardModelVisibilityGet(work->mdl)) {
        work->sparkEnd = TRUE; /* MP7: the effect object ends itself (this frame's spark still goes out) */
    }
    t = Orb7EffRand();
    switch (work->orb) {
        case 0:
            c.r = c.g = c.b = 192.0f + 63.0f * t;
            break;
        case 1:
            Orb7EffColorSet(&c, BoardRandMod(0x8000));
            break;
        case 2:
            c.r = c.g = 100.0f + 63.0f * t;
            c.b = 192.0f + 63.0f * t;
            break;
        default:
            /* MP7 has no case for the Snack (6): its colour bytes are left as they were on the stack.
               The neutral grey of case 3 stands in for that undefined value. */
            c.r = c.g = c.b = 128.0f + 63.0f * t;
            break;
    }
    c.a = 192.0f + 63.0f * Orb7EffRand();
    t = 0.15f + 0.05f * Orb7EffRand();
    no = Orb7KinokoGlowEffAdd(work->glow, &pos, 60.0f * (0.6f + 3.0f * (-0.5f + Orb7EffRand())), 2, &c,
                              100.0f * s * t, 150.0f * s, 150.0f * s, 50.0f * s);
    if (no >= 0) {
        Orb7KinokoGlowEffTimeSet(work->glow, no, 1, 80.0f + 20.0f * (-0.5f + Orb7EffRand()));
    }
}

static void Orb7HoneObjUpdate(OMOBJ *obj)
{
    ORB7HONEWORK *work = obj->data;
    Vec p;
    float t;
    float w;

    switch (work->mode) {
        case 0:
            t = 1.0f + sind(180.0f * (work->time / 30.0f));
            BoardModelScaleSet(work->mdl, t, t, t);
            if (++work->time >= 30) {
                BoardModelScaleSet(work->mdl, 1.0f, 1.0f, 1.0f);
                work->mode = 1;
                work->time = 0;
            }
            break;
        case 1:
            BoardPlayerPosGet(work->player, &work->pos);
            work->pos.y += 250.0f + 0.1f * (100.0f * sind(360.0f * (work->bob / 60.0f)));
            BoardModelPosSetV(work->mdl, &work->pos);
            work->bob++;
            break;
        case 2:
            work->time++;
            BoardPlayerPosGet(work->player, &p);
            work->pos.y += (work->time / 10.0f) * ((250.0f + p.y) - work->pos.y);
            BoardModelPosSetV(work->mdl, &work->pos);
            if (work->time >= 10) {
                Orb7FXPlay(0x441);
                work->mode = 3;
                work->time = 0;
            }
            break;
        case 3:
            t = 1.0f - (work->time / 90.0f);
            w = sind(180.0f * (t * t));
            BoardPlayerPosGet(work->player, &work->pos);
            work->pos.x += 1.5f * (100.0f * (w * cosd(2.0f * (360.0f * t))));
            work->pos.z += 1.5f * (100.0f * (w * sind(2.0f * (360.0f * t))));
            work->pos.y += 50.0f + 200.0f * (t * t);
            BoardModelPosSetV(work->mdl, &work->pos);
            BoardModelScaleSet(work->mdl, t, t, t);
            if (++work->time >= 90) {
                BoardModelVisibilitySet(work->mdl, 0);
                work->mode = 4;
            }
            break;
        default:
            break;
    }
    Orb7HoneEff(work);
}

/* MBCapsuleHone: the whole Snack scene; the caller sets the Snack status (MBPlayerStatusEffSet 7, 3 turns) */
void Orb7Hone(s32 player, s32 orb, void (*coinGive)(s32 player, s32 orb))
{
    OMOBJ *obj;
    ORB7HONEWORK *work;

    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7HONEWORK), HU_MEMNUM_OVL);
    memset(work, 0, sizeof(ORB7HONEWORK));
    work->player = player;
    work->orb = orb;
    work->glow = Orb7GlowEffCreate2();
    Orb7GlowEffBlendModeSet(work->glow, 1);
    BoardPlayerPosGet(player, &work->pos);
    work->pos.y += 250.0f;
    work->mdl = BoardModelCreate(OrbDataNum(7), NULL, 0); /* capsule.bin 0xF0007: the bone */
    BoardModelPosSetV(work->mdl, &work->pos);
    BoardModelScaleSet(work->mdl, 1.0f, 1.0f, 1.0f);
    BoardModelVisibilitySet(work->mdl, 0);
    Orb7UseEffCreate(player, orb);
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((Orb7UseEffModeGet(player) < 3) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    BoardModelVisibilitySet(work->mdl, 1);
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7HoneObjUpdate);
    obj->data = work;
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((work->mode == 0) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    if (coinGive != NULL) {
        coinGive(player, orb); /* MP7 gives them in a child process while the bone bobs; MP4's give blocks */
    }
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((work->bob < 60) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    work->mode = 2;
    work->time = 0;
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((work->mode != 4) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    omVibrate(player, 20, 4, 4);
    HuPrcSleep(6);
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((Orb7GlowEffDispGet(work->glow) > 0) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    Orb7GlowEffKill(work->glow);
    BoardModelKill(work->mdl);
    omDelObjEx(boardObjMan, obj); /* frees work (obj->data) */
}

/* ---- MP7 Metal look (modeleff.c MBModelMetalCreate / ModelMetalMatHook, player.c MBPlayerMetalSet /
   PlayerMetalObjUpdate): the engine's own TEV stages, then 3 more: an environment map (MP7 board.bin
   0x80080 on map 4), a highlight map turned to the light (board.bin 0x8007F on map 5) tinted with the
   shadow colour, plus the highlight colour by its alpha. Fades in/out over 20 frames (MBModelMetalTPLvlSet).
   The two maps are in orb.bin 0x7E (0x8007F) / 0x7F (0x80080) (make_orb.py argv[7] = MP7 board.bin);
   while orb.bin lacks them the player keeps the normal look. ---- */
#include "game/hu3dmp7.h"

#define ORB7_FILE_METAL_HILITE 0x7E /* MP7 board.bin 0x7F (map 5) */
#define ORB7_FILE_METAL_ENV 0x7F /* MP7 board.bin 0x80 (map 4) */
#define ORB7_FILE_METAL_SPARK 0x7B /* MP7 board.bin 0x81 (PlayerMetalEffectCreate) */

typedef struct {
    HU3DMODEL *model;
    HSFDATA *hsf; /* the model's data when the look went on: if the model was killed or reloaded since, leave it */
    s16 mdl;
    s16 time;
    s16 maxTime;
    u8 on;
    u8 kill;
    ANIMDATA *env;
    ANIMDATA *hilite;
    float tp;
    GXColor shadow;
    GXColor hiliteColor;
    /* MP7 PlayerMetalEffectCreate / Hook: 5 sparkles on the player's body */
    s16 sparkMdl;
    s16 sparkObj; /* the mesh object they sit on */
    ANIMDATA *sparkAnim;
    u8 sparkFirst;
    s16 sparkTime[5];
    s16 sparkLife[5];
    float sparkMax[5];
    float sparkRotV[5];
    s32 sparkVtx[5];
} ORB7METAL;

static ORB7METAL *orb7Metal[4];
static OMOBJ *orb7MetalObj[4];
static const GXColor orb7MetalShadowColor = { 0x80, 0xBE, 0x8C, 0xFF }; /* MP7 lbl_802F2878 */
static const GXColor orb7MetalHiliteColor = { 0x64, 0x32, 0x82, 0xFF };
static const GXTevKColorSel orb7MetalKSelTbl[8] = { GX_TEV_KCSEL_8_8, GX_TEV_KCSEL_7_8, GX_TEV_KCSEL_6_8,
    GX_TEV_KCSEL_5_8, GX_TEV_KCSEL_4_8, GX_TEV_KCSEL_3_8, GX_TEV_KCSEL_2_8, GX_TEV_KCSEL_1_8 }; /* BiriQKColorTbl */

static void Orb7MetalMatHook(HU3DDRAWOBJ *drawObj, HSFMATERIAL *matP)
{
    ORB7METAL *m = NULL;
    Mtx mtx;
    Mtx tmp;
    Vec view = { 0.0f, 0.0f, -1.0f };
    Vec half;
    Vec axis;
    GXColor c;
    s32 stage;
    s32 gen;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (orb7Metal[i] != NULL && orb7Metal[i]->model == drawObj->model && drawObj->model->hsf == orb7Metal[i]->hsf) {
            m = orb7Metal[i];
        }
    }
    if (matP->attrNum == 0) {
        Hu3DTevStageNoTexSet(drawObj, matP);
    }
    else {
        Hu3DTevStageTexSet(drawObj, matP);
    }
    if (m == NULL || m->tp <= 0.05f) {
        return;
    }
    stage = Hu3DTevStageNum;
    gen = Hu3DTexGenNum;
    HuSprTexLoad(m->env, 0, GX_TEXMAP4, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    HuSprTexLoad(m->hilite, 0, GX_TEXMAP5, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    PSMTXCopy(drawObj->matrix, mtx);
    PSMTXScale(tmp, 0.5f / drawObj->scale.x, -0.5f / drawObj->scale.y, 0.5f / drawObj->scale.z);
    PSMTXConcat(tmp, mtx, mtx);
    mtx[1][3] = mtx[0][3] = 0.5f;
    GXLoadTexMtxImm(mtx, GX_TEXMTX4, GX_MTX2x4);
    PSMTXCopy(drawObj->matrix, mtx);
    PSMTXMultVecSR(Hu3DCameraMtx, &Hu3DGlobalLight[0].dir, &half);
    C_VECHalfAngle(&view, &half, &half);
    if (fabs(half.z) < 0.999f) {
        float a = acos(half.z);

        PSVECCrossProduct(&view, &half, &axis);
        PSMTXRotAxisRad(tmp, &axis, a);
        PSMTXConcat(tmp, mtx, mtx);
    }
    PSMTXScale(tmp, 0.5f / drawObj->scale.x, -0.5f / drawObj->scale.y, 0.5f / drawObj->scale.z);
    PSMTXConcat(tmp, mtx, mtx);
    mtx[0][3] = mtx[1][3] = 0.5f;
    GXLoadTexMtxImm(mtx, GX_TEXMTX5, GX_MTX2x4);
    GXSetNumTexGens(gen + 2);
    GXSetNumTevStages(stage + 3);
    GXSetTexCoordGen2(gen, GX_TG_MTX2x4, GX_TG_NRM, GX_TEXMTX4, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(gen + 1, GX_TG_MTX2x4, GX_TG_NRM, GX_TEXMTX5, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(stage, gen, GX_TEXMAP4, GX_COLOR_NULL);
    GXSetTevKColorSel(stage, orb7MetalKSelTbl[(s32)(7.9f * (1.0f - m->tp))]);
    GXSetTevColorIn(stage, GX_CC_CPREV, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    stage++;
    GXSetTevOrder(stage, gen + 1, GX_TEXMAP5, GX_COLOR_NULL);
    c.r = m->shadow.r * m->tp;
    c.g = m->shadow.g * m->tp;
    c.b = m->shadow.b * m->tp;
    c.a = 0xFF;
    GXSetTevKColor(GX_KCOLOR2, c);
    GXSetTevKColorSel(stage, GX_TEV_KCSEL_K2);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    stage++;
    GXSetTevOrder(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    c.r = m->hiliteColor.r * m->tp;
    c.g = m->hiliteColor.g * m->tp;
    c.b = m->hiliteColor.b * m->tp;
    c.a = 0xFF;
    GXSetTevKColor(GX_KCOLOR3, c);
    GXSetTevKColorSel(stage, GX_TEV_KCSEL_K3);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_A0, GX_CC_KONST, GX_CC_CPREV);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}

static void Orb7MetalMatFlagSet(HU3DMODEL *model, BOOL on)
{
    HSFDATA *hsf = model->hsf;
    s32 i;

    if (hsf == NULL) {
        return;
    }
    for (i = 0; i < hsf->materialNum; i++) {
        if (on) {
            hsf->material[i].flags |= HSF_MATERIAL_MATHOOK;
        }
        else {
            hsf->material[i].flags &= ~HSF_MATERIAL_MATHOOK;
        }
    }
}

static ANIMDATA *Orb7MetalAnimRead(s32 file)
{
    u32 *data = HuDataSelHeapReadNum(OrbDataNum(file), HU_MEMNUM_OVL, HEAP_MODEL);
    s32 i;

    if (data == NULL) {
        return NULL;
    }
    for (i = 0; i < 4 && data[i] == 0; i++) {
    }
    if (i == 4) { /* orb.bin made without MP7 board.bin: an empty 32-byte file */
        HuMemDirectFree(data);
        return NULL;
    }
    return HuSprAnimRead(data);
}

static void Orb7MetalSparkKill(ORB7METAL *m);

static void Orb7MetalKill(s32 player)
{
    ORB7METAL *m = orb7Metal[player];
    s16 id;

    if (m == NULL) {
        return;
    }
    id = m->model - Hu3DData;
    if (Hu3DMatHookTbl[id] == Orb7MetalMatHook) {
        Hu3DModelMatHookSet(id, NULL);
    }
    if (m->model->hsf == m->hsf) {
        Orb7MetalMatFlagSet(m->model, FALSE);
    }
    Orb7MetalSparkKill(m);
    Orb7AnimKill(m->env);
    Orb7AnimKill(m->hilite);
    HuMemDirectFree(m);
    orb7Metal[player] = NULL;
}

/* MBEffectCreate on an MP7 sparkle picture: each pattern is one sparkle shape (its layer's texture corners),
   the quad is the pattern's size around its centre; additive, layer 5 */
static s16 Orb7SparkEffCreate(ANIMDATA *anim, s32 num)
{
    ORB7EFFDATA *data;
    s16 mdl;
    s32 i;

    mdl = Orb7EffCreate(anim, num);
    if (mdl < 0) {
        return -1;
    }
    Hu3DModelLayerSet(mdl, 5);
    data = Orb7EffDataGet(mdl);
    data->blend = 1;
    /* MBEffectCreate: each pattern of the picture is one sparkle shape (its layer's texture corners), the
       quad is the pattern's size around its centre, scaled so the bigger side of pattern 0 is 1 */
    if (anim->patNum > 0 && anim->pat[0].layerNum > 0) {
        HU3DMODEL *model = &Hu3DData[mdl];
        ANIMPAT *pat = anim->pat;
        float *st;
        float k;
        s32 n = anim->patNum;
        s32 j;

        data->stTbl = st = HuMemDirectMallocNum(HEAP_MODEL, n * 8 * sizeof(float), model->mallocNo);
        for (i = 0; i < n; i++, st += 8) {
            ANIMLAYER *layer = pat[i].layer;
            ANIMBMP *bmp = &anim->bmp[(layer != NULL && pat[i].layerNum > 0) ? layer->bmpNo : 0];

            for (j = 0; j < 4; j++) {
                if (layer == NULL || pat[i].layerNum <= 0 || bmp->sizeX <= 0 || bmp->sizeY <= 0) {
                    st[j * 2] = orb7ST[j][0];
                    st[j * 2 + 1] = orb7ST[j][1];
                    continue;
                }
                st[j * 2] = (float)(layer->startX + layer->vtx[j * 2]) / bmp->sizeX;
                st[j * 2 + 1] = (float)(layer->startY + layer->vtx[j * 2 + 1]) / bmp->sizeY;
            }
        }
        data->stNum = n;
        k = (pat[0].sizeX > pat[0].sizeY) ? pat[0].sizeX : pat[0].sizeY;
        if (k > 0.0f) {
            k = 1.0f / k;
            data->basePos = HuMemDirectMallocNum(HEAP_MODEL, 4 * sizeof(Vec), model->mallocNo);
            data->basePos[0].x = -pat[0].centerX * k;
            data->basePos[0].y = pat[0].centerY * k;
            data->basePos[1].x = (pat[0].sizeX - pat[0].centerX) * k;
            data->basePos[1].y = pat[0].centerY * k;
            data->basePos[2].x = (pat[0].sizeX - pat[0].centerX) * k;
            data->basePos[2].y = (pat[0].centerY - pat[0].sizeY) * k;
            data->basePos[3].x = -pat[0].centerX * k;
            data->basePos[3].y = (pat[0].centerY - pat[0].sizeY) * k;
            for (j = 0; j < 4; j++) {
                data->basePos[j].z = 0.0f;
            }
        }
    }
    else {
        data->attr = ORB7_EFF_NOTEX;
    }
    return mdl;
}

/* PlayerMetalEffectCreate: an MP7 colour effect of 5 (MBEffectColorCreate), on the mesh object with
   the most points (MP7 EffectRadiusGet picks the body) */
static void Orb7MetalSparkCreate(ORB7METAL *m)
{
    HSFDATA *hsf = m->model->hsf;
    s32 best = -1;
    s32 most = 0;
    s32 i;

    m->sparkMdl = -1;
    if (hsf == NULL || !Orb7FileHas(ORB7_FILE_METAL_SPARK)) {
        return;
    }
    for (i = 0; i < hsf->objectNum; i++) {
        HSFOBJECT *o = &hsf->object[i];

        if (o->type == HSF_OBJ_MESH && o->mesh.vertex != NULL && o->mesh.vertex->count > most) {
            most = o->mesh.vertex->count;
            best = i;
        }
    }
    if (best < 0) {
        return;
    }
    m->sparkAnim = Orb7AnimRead(ORB7_FILE_METAL_SPARK);
    if (m->sparkAnim == NULL) {
        return;
    }
    m->sparkObj = best;
    m->sparkMdl = Orb7SparkEffCreate(m->sparkAnim, 5);
    m->sparkFirst = 1;
}

static void Orb7MetalSparkKill(ORB7METAL *m)
{
    if (m->sparkMdl >= 0) {
        Hu3DModelKill(m->sparkMdl);
        m->sparkMdl = -1;
    }
    if (m->sparkAnim != NULL) {
        Orb7AnimKill(m->sparkAnim);
        m->sparkAnim = NULL;
    }
}

/* PlayerMetalEffectHook: each sparkle sits on a random point of the body, 200 toward the camera, grows
   and shrinks over 30-60 frames (60-100 at the start) turning 3 deg a frame either way, colour 120-239,
   alpha 100-147 fading after 80 %; it stops following after 60 %; new ones only while the look is on */
static void Orb7MetalSparkUpdate(ORB7METAL *m, BOOL spawn)
{
    HSFOBJECT *o;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    Mtx inv;
    Mtx mtx;
    Vec cam;
    Vec v;
    Vec d;
    Vec *vtx;
    float t;
    float len;
    s32 i;
    BOOL follow;
    s16 id;

    if (m->sparkMdl < 0 || m->model->hsf != m->hsf) {
        return;
    }
    id = m->model - Hu3DData;
    o = &m->hsf->object[m->sparkObj];
    vtx = o->mesh.vertex->data;
    PSMTXInverse(Hu3DCameraMtx, inv);
    cam.x = inv[0][3];
    cam.y = inv[1][3];
    cam.z = inv[2][3];
    PSMTXIdentity(mtx);
    Hu3DModelObjMtxGet(id, o->name, mtx);
    data = Orb7EffDataGet(m->sparkMdl);
    part = data->part;
    for (i = 0; i < 5; i++, part++) {
        if (m->sparkTime[i] == 0) {
            if (!spawn) {
                part->active = 0;
                continue;
            }
            m->sparkVtx[i] = BoardRandMod(o->mesh.vertex->count);
            part->color.r = BoardRandMod(0x78) + 0x78;
            part->color.g = BoardRandMod(0x78) + 0x78;
            part->color.b = BoardRandMod(0x78) + 0x78;
            part->color.a = BoardRandMod(0x30) + 0x64;
            m->sparkMax[i] = 30.0f + 60.0f * BoardRandFloat();
            m->sparkRotV[i] = 6.0f * BoardRandFloat() - 3.0f;
            part->f14 = 360.0f * BoardRandFloat(); /* degrees; the quad takes radians */
            m->sparkLife[i] = BoardRandMod(0x1E) + 0x1E;
            part->pat = (m->sparkAnim->patNum > 1) ? BoardRandMod(2) : 0;
            if (m->sparkFirst) {
                m->sparkMax[i] = 60.0f + 80.0f * BoardRandFloat();
                m->sparkLife[i] = BoardRandMod(0x28) + 0x28;
            }
            part->active = 1;
        }
        follow = TRUE;
        m->sparkTime[i]++;
        t = (float)m->sparkTime[i] / m->sparkLife[i];
        part->scale = m->sparkMax[i] * sind(180.0f * t);
        part->f14 += m->sparkRotV[i];
        part->rot.z = MTXDegToRad(part->f14);
        if (t > 0.8f) {
            part->color.a = part->color.a * 0.9f;
        }
        if (t > 0.6f) {
            follow = FALSE;
        }
        if (m->sparkTime[i] >= m->sparkLife[i]) {
            m->sparkTime[i] = 0;
            part->color.a = 0;
            part->scale = 0.0f;
            part->active = 0;
        }
        if (follow) {
            PSMTXMultVec(mtx, &vtx[m->sparkVtx[i]], &v);
            PSVECSubtract(&cam, &v, &d);
            len = PSVECMag(&d);
            if (len > 0.0f) {
                PSVECScale(&d, &d, 200.0f / len);
            }
            PSVECAdd(&v, &d, &part->pos);
        }
    }
    m->sparkFirst = 0;
}

static void Orb7MetalObjUpdate(OMOBJ *obj)
{
    s32 player = obj->work[0];
    ORB7METAL *m = orb7Metal[player];
    float t;

    if (m == NULL || BoardIsKill() || m->kill) {
        Orb7MetalKill(player);
        orb7MetalObj[player] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    Orb7MetalSparkUpdate(m, m->on);
    if (m->time < m->maxTime) {
        m->time++;
        t = (float)m->time / m->maxTime;
        if (t > 1.0f) {
            t = 1.0f;
        }
        m->tp = m->on ? t : 1.0f - t;
        if (!m->on && m->time >= m->maxTime) {
            m->kill = TRUE;
        }
    }
}

/* MBPlayerMetalSet(player, on) */
void Orb7PlayerMetalSet(s32 player, BOOL on)
{
    ORB7METAL *m;
    s16 id;

    player &= 3;
    m = orb7Metal[player];
    if (!on) {
        if (m != NULL && m->on) {
            m->on = FALSE;
            m->time = 0;
        }
        return;
    }
    if (m != NULL) {
        m->on = TRUE;
        m->kill = FALSE;
        m->time = m->maxTime * m->tp; /* fades back in from where it is */
        return;
    }
    id = BoardModelIDGet(BoardPlayerModelGet(player));
    if (id < 0) {
        return;
    }
    m = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7METAL), HU_MEMNUM_OVL);
    memset(m, 0, sizeof(ORB7METAL));
    m->env = Orb7MetalAnimRead(ORB7_FILE_METAL_ENV);
    m->hilite = Orb7MetalAnimRead(ORB7_FILE_METAL_HILITE);
    if (m->env == NULL || m->hilite == NULL) {
        OSReport("orb7 metal: orb.bin has no MP7 board.bin maps (0x7E/0x7F), normal look\n");
        if (m->env != NULL) {
            Orb7AnimKill(m->env);
        }
        if (m->hilite != NULL) {
            Orb7AnimKill(m->hilite);
        }
        HuMemDirectFree(m);
        return;
    }
    m->model = &Hu3DData[id];
    m->hsf = m->model->hsf;
    Orb7MetalSparkCreate(m);
    m->on = TRUE;
    m->maxTime = 20;
    m->tp = 0.0f;
    m->shadow = orb7MetalShadowColor;
    m->hiliteColor = orb7MetalHiliteColor;
    orb7Metal[player] = m;
    Orb7MetalMatFlagSet(m->model, TRUE);
    Hu3DModelMatHookSet(id, Orb7MetalMatHook);
    if (orb7MetalObj[player] == NULL) {
        orb7MetalObj[player] = omAddObjEx(boardObjMan, 0x100, 0, 0, -1, Orb7MetalObjUpdate);
        orb7MetalObj[player]->work[0] = player;
    }
}

/* ---- MP7 orb data outside capsule.bin: capsulechar0-4.bin (MP7 data dirs 0x10-0x14) are in orb.bin at
   0x80 + (dir - 0x10) * 0x40 + file (make_orb.py, orb-test8.bin) ---- */
#include "game/wipe.h"
/* (mp7compat.h is for MP7 minigame RELs only: its functions live in the REL lib, not main.dol) */
#include "game/chrman.h"
/* MP7 character number (main.dol copy of the MP7 REL lib's Mp7CharNo, src/REL/mp7/lib/mp7data.c):
   0 Mario 1 Luigi 2 Peach 3 Yoshi 4 Wario 5 Daisy 6 Waluigi 7 Toad 8 Boo 9 Toadette 10 Birdo
   11 Dry Bones 12 Koopa Kid; DK and Bowser use Mario's */
static s16 Orb7Mp7CharNo(s16 mp4CharNo)
{
    static const s8 guestTbl[7] = { 7, 9, 8, 10, 11, 12, 0 };
    static const s8 mp4Tbl[8] = { 0, 1, 2, 3, 4, 0, 5, 6 };
    s16 guest;

    if (mp4CharNo < 0 || mp4CharNo >= 8) {
        return 0;
    }
    guest = CharGuestGet(mp4CharNo);
    if (guest >= 0 && guest < 7) {
        return guestTbl[guest];
    }
    return mp4Tbl[mp4CharNo];
}
#define Mp7CharNo Orb7Mp7CharNo

s32 Orb7CharDataNum(s32 mp7Num)
{
    s32 dir = (mp7Num >> 16) & 0xFFFF;
    s32 file = mp7Num & 0xFFFF;

    if (dir == 0x0F) {
        return OrbDataNum(file);
    }
    if (dir < 0x10 || dir > 0x14 || file >= 0x40) {
        return -1;
    }
    return OrbDataNum(0x80 + (dir - 0x10) * 0x40 + file);
}

/* an MP7 mario.bin move (data dir 0xAA) for this player */
static s32 Orb7MarioMotDataNum(s32 player, s32 file)
{
    s32 chr = GWPlayer[player].character;
    s32 mp4No;

    if (file < 0 || file >= (s32)(sizeof(mp7MotMp4Tbl) / sizeof(mp7MotMp4Tbl[0]))) {
        return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
    }
    mp4No = mp7MotMp4Tbl[file];
    if (mp4No >= 0) {
        return DATA_MAKE_NUM(DATADIR_MARIOMOT, mp4No);
    }
    if (Orb7Mp7MotArcPresent(chr)) {
        return DATA_MAKE_NUM(DATADIR_MP7MOT0, file) + (chr << 16);
    }
    return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
}

/* MBCapsuleModelCreate: a model from MP7 data numbers with its moves (slots 1, 2, ...) */
static s16 Orb7ModelCreate(s32 mdlNum, const s32 *mot, s32 motNum)
{
    s32 list[8];
    s32 i;

    for (i = 0; i < motNum && i < 7; i++) {
        list[i] = Orb7CharDataNum(mot[i]);
    }
    list[i] = -1;
    return BoardModelCreate(Orb7CharDataNum(mdlNum), list, 0);
}

static void Orb7BezierGetV(Vec *a, Vec *b, Vec *c, Vec *out, float t)
{
    float u = 1.0f - t;

    out->x = c->x * (t * t) + (a->x * (u * u) + 2.0f * (b->x * (u * t)));
    out->y = c->y * (t * t) + (a->y * (u * u) + 2.0f * (b->y * (u * t)));
    out->z = c->z * (t * t) + (a->z * (u * u) + 2.0f * (b->z * (u * t)));
}

void Orb7VecChase(Vec *a, Vec *b, Vec *out, float t)
{
    out->x = a->x + (b->x - a->x) * t;
    out->y = a->y + (b->y - a->y) * t;
    out->z = a->z + (b->z - a->z) * t;
}

/* MBWipeDissolveFadeOut / In */
static void Orb7WipeOut(void)
{
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 15);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

static void Orb7WipeIn(void)
{
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 15);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

/* MBCameraMasuViewSet: the camera on a space (an unseen model on it is the target) */
static s16 orb7CamMasuMdl = -1;

static void Orb7CameraMasuViewSet(s32 space, Vec *offset, s32 time)
{
    Vec pos;

    if (orb7CamMasuMdl < 0 || BoardModelIDGet(orb7CamMasuMdl) < 0) {
        orb7CamMasuMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 10), NULL, 1);
        BoardModelVisibilitySet(orb7CamMasuMdl, 0);
    }
    BoardSpacePosGet(0, space, &pos);
    BoardModelPosSetV(orb7CamMasuMdl, &pos);
    BoardCameraMotionStartEx(orb7CamMasuMdl, NULL, offset, -1.0f, -1.0f, time);
}

static void Orb7CameraMasuViewEnd(void)
{
    if (orb7CamMasuMdl >= 0) {
        BoardModelKill(orb7CamMasuMdl);
    }
    orb7CamMasuMdl = -1;
}

/* MBWinCreate + MBTopWinWait with an MP7 line (portrait-less: MP4 has no art for MP7's guides) */
static char orb7WinText[256];

static void Orb7WinSay(const char *text)
{
    orb7WinText[0] = 0;
    OrbTextCat(orb7WinText, sizeof(orb7WinText), text);
    OrbTextCat(orb7WinText, sizeof(orb7WinText), "\xFF"); /* v17z247: wait for A, like MP4 message data */
    BoardWinCreate(2, (uintptr_t)orb7WinText, -1);
    BoardWinWait();
    BoardWinKill();
}

/* v17z316: MP6's hanging move 0x93003F (Flutter, Paratroopa); a character MP6 does not have takes MP7's
   hanging move (mario.bin 0xAF), as MP7's Flutter does */
s32 Orb6HangMotionCreate(s32 player)
{
    s32 mot = Orb6PlayerMotionTry(player, 0x93003F);

    if (mot >= 0) {
        return mot;
    }
    return BoardPlayerMotionCreate(player, Orb7MarioMotDataNum(player, 0xAF));
}

/* ---- Flutter (capitem.c MBCapsuleHanachan, HanachanObjUpdate) ----
 * Flutter (capsulechar0 7, moves 8 hover / 9 carry) spins out of the orb over the player's head, talks
 * (0x190000, 0x190001), the player jumps up and hangs from Flutter's "itemhook_C" (per-character hang
 * offsets angleTbl$950), they sway and fly off, a fade, then they fly in to the Star space on a Bezier
 * curve, the player drops onto it, Flutter flies away and the Star is offered (MBMasuStarExec). Sparks
 * fall off Flutter the whole time. Sound 0x334 (flight loop), 0x335 (Flutter's call). */
static const float orb7FlutterHang[15][3] = {
    { 0.0f, -130.0f, 30.0f }, { 0.0f, -135.0f, 30.0f }, { -20.0f, -120.0f, 80.0f }, { 0.0f, -130.0f, 30.0f },
    { 0.0f, -120.0f, 40.0f }, { -20.0f, -130.0f, 80.0f }, { 0.0f, -140.0f, 30.0f }, { 0.0f, -100.0f, 50.0f },
    { 0.0f, -105.0f, 70.0f }, { 0.0f, -100.0f, 50.0f }, { 0.0f, -130.0f, 30.0f }, { 0.0f, -130.0f, 30.0f },
    { -10.0f, -130.0f, 30.0f }, { -10.0f, -130.0f, 30.0f }, { -10.0f, -130.0f, 30.0f },
};

typedef struct orb7_flutter_work {
    s16 mdl;
    BOOL kill;
    ORB7EFF *glow;
} ORB7FLUTTERWORK;

static void Orb7FlutterObjUpdate(OMOBJ *obj)
{
    ORB7FLUTTERWORK *work = obj->data;
    Vec pos;
    Vec rot;
    Vec off;
    Vec vel;
    Mtx m;
    GXColor c;
    float a;
    float s;

    if (BoardIsKill() || work->kill) {
        omDelObjEx(boardObjMan, obj); /* audit 12-11: omDelObjEx frees obj->data itself (was freed twice) */
        return;
    }
    if (!BoardModelVisibilityGet(work->mdl)) {
        return;
    }
    BoardModelPosGet(work->mdl, &pos);
    BoardModelRotGet(work->mdl, &rot);
    pos.y += 50.0f;
    off.x = 100.0f * (1.5f * (-0.5f + Orb7EffRand()));
    off.y = 100.0f * (-0.5f + Orb7EffRand());
    off.z = -100.0f * (1.0f + 0.5f * Orb7EffRand());
    mtxRot(m, rot.x, rot.y, rot.z);
    PSMTXMultVec(m, &off, &off);
    VECAdd(&pos, &off, &pos);
    vel.x = vel.y = vel.z = 0.0f;
    Orb7EffColorSet(&c, BoardRandMod(0x8000));
    a = 0.02f * Orb7EffRand();
    s = 0.15f + 0.025f * Orb7EffRand();
    Orb7GlowEffAdd(work->glow, &pos, &vel, 60.0f * (1.0f + 0.5f * Orb7EffRand()), &c, 100.0f * s, 0.05f + a, 0.08166666f);
}

/* Flutter carries the player: hang position from Flutter's hook */
static void Orb7FlutterHangSet(s32 player, s16 mdl, Vec *rot, const float *hang, Vec *out)
{
    Mtx m;
    s16 id = BoardModelIDGet(mdl);

    Hu3DMotionCalc(id);
    Hu3DModelObjMtxGet(id, "itemhook_C", m);
    out->x = m[0][3] + hang[2] * sind(rot->y);
    out->y = m[1][3] + hang[1];
    out->z = m[2][3] + hang[2] * cosd(rot->y);
}

BOOL Orb7Flutter(s32 player)
{
    static const s32 flutterMot[2] = { 0x100008, 0x100009 };
    ORB7FLUTTERWORK *work;
    OMOBJ *obj;
    ORB7EFF *glow;
    const float *hang;
    s32 here = GWPlayer[player].space_curr;
    s32 star;
    s32 hangMot;
    s32 jumpMot;
    s32 flySe;
    s32 dir;
    s32 chr;
    s32 i;
    s16 mdl;
    float t;
    float w;
    Vec start;
    Vec mdlPos;
    Vec base;
    Vec rot;
    Vec prot;
    Vec p;
    Vec from;
    Vec to;
    Vec b0;
    Vec b1;
    Vec b2;
    Vec offset;
    Vec spacePos;

    star = BoardSpaceStarGetCurr();
    if (star <= 0 || GWBoardStarHiddenCheck()) {
        star = here;
    }
    chr = Mp7CharNo(GWPlayer[player].character);
    hang = orb7FlutterHang[(chr >= 0 && chr < 15) ? chr : 0];
    glow = Orb7GlowEffCreate();
    BoardPlayerPosGet(player, &start);
    hangMot = BoardPlayerMotionCreate(player, Orb7MarioMotDataNum(player, 0xAF));
    jumpMot = Orb7PlayerMotionCreate(player, 5);
    mdl = Orb7ModelCreate(0x100007, flutterMot, 2);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(mdl, 0);
    mdlPos = start;
    mdlPos.y += 250.0f;
    BoardModelPosSetV(mdl, &mdlPos);
    Orb7UseEffCreate(player, ORB_FLUTTER);
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((Orb7UseEffModeGet(player) < 2) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    flySe = Orb7FXPlay(0x334);
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7FlutterObjUpdate);
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7FLUTTERWORK), HU_MEMNUM_OVL);
    obj->data = work;
    work->mdl = mdl;
    work->kill = FALSE;
    work->glow = glow;
    BoardModelVisibilitySet(mdl, 1);
    for (i = 1; i <= 60; i++) {
        t = i / 60.0f;
        w = sind(90.0f * t);
        BoardModelRotSet(mdl, 0.0f, 720.0f * (-(1.0f - t) * (1.0f - t)), 0.0f);
        BoardModelScaleSet(mdl, w, w, w);
        HuPrcVSleep();
    }
    Orb7FXPlay(0x335);
    Orb7WinSay("Hi there! I'm \x1E\x05" "Flutter\x1E\x08! I'm going\nto take you to the \x1E\x07Star\x1E\x08!"); /* 0x190000 */
    for (i = 1; i <= 30; i++) {
        mdlPos = start;
        mdlPos.y += 250.0f;
        mdlPos.z -= 100.0f * sind(90.0f * (i / 30.0f));
        BoardModelPosSetV(mdl, &mdlPos);
        HuPrcVSleep();
    }
    Orb7FXPlay(0x335);
    Orb7WinSay("Ready? Here we go!\nHold on tight!"); /* 0x190001 */
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    Orb7CameraMasuViewSet(here, &offset, 60);
    /* jump up under Flutter */
    BoardPlayerPosGet(player, &from);
    to = from;
    to.y += 150.0f;
    to.z -= 25.0f;
    rot.x = rot.y = rot.z = 0.0f;
    BoardPlayerMotionShiftSet(player, jumpMot, 0.0f, 8.0f, 0);
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        Orb7VecChase(&from, &to, &p, sind(90.0f * t));
        p.y += 0.25f * (100.0f * sind(180.0f * t));
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSetV(player, &rot);
        HuPrcVSleep();
    }
    /* grab on */
    BoardPlayerPosGet(player, &from);
    BoardPlayerMotionShiftSet(player, hangMot, 0.0f, 8.0f, 0);
    BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 1; i <= 6; i++) {
        t = i / 6.0f;
        mdlPos.z += 0.2f * (100.0f * sind(90.0f * t));
        BoardModelPosSetV(mdl, &mdlPos);
        prot.x = rot.x + hang[0];
        prot.y = rot.y;
        prot.z = rot.z;
        Orb7FlutterHangSet(player, mdl, &rot, hang, &to);
        Orb7VecChase(&from, &to, &p, sind(90.0f * t));
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSetV(player, &prot);
        HuPrcVSleep();
    }
    /* dip */
    base = mdlPos;
    for (i = 1; i <= 30; i++) {
        mdlPos.y = base.y - 0.5f * (100.0f * sind(180.0f * (i / 30.0f)));
        BoardModelPosSetV(mdl, &mdlPos);
        BoardModelRotSetV(mdl, &rot);
        Orb7FlutterHangSet(player, mdl, &rot, hang, &p);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSetV(player, &prot);
        HuPrcVSleep();
    }
    /* fly off in a curve */
    for (i = 1; i <= 120; i++) {
        t = i / 120.0f;
        rot.y = 80.0f * sind(270.0f * t);
        w = sind(90.0f * t);
        mdlPos.x += 0.125f * (100.0f * (sind(rot.y) * w));
        mdlPos.y += 0.065f * (100.0f * w);
        mdlPos.z += 0.125f * (100.0f * (cosd(rot.y) * w));
        BoardModelPosSetV(mdl, &mdlPos);
        BoardModelRotSetV(mdl, &rot);
        prot.x = rot.x + hang[0];
        prot.y = rot.y;
        prot.z = rot.z;
        Orb7FlutterHangSet(player, mdl, &rot, hang, &p);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSetV(player, &prot);
        HuPrcVSleep();
    }
    Orb7WipeOut();
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    BoardModelVisibilitySet(mdl, 0);
    Orb7CameraMasuViewSet(star, &offset, 1);
    BoardCameraMotionWait();
    GWPlayer[player].space_curr = star;
    Orb7WipeIn();
    dir = (BoardRandMod(0x8000) & 1) ? 1 : -1;
    BoardSpacePosGet(0, star, &spacePos);
    b2 = spacePos;
    b2.y += 200.0f;
    b2.z -= 150.0f;
    b1.x = spacePos.x + 500.0f * dir;
    b1.y = spacePos.y + 400.0f;
    b1.z = spacePos.z - 100.0f;
    b0.x = spacePos.x;
    b0.y = spacePos.y + 800.0f;
    b0.z = spacePos.z + 600.0f;
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    BoardModelVisibilitySet(mdl, 1);
    /* fly in */
    for (i = 1; i <= 180; i++) {
        t = i / 180.0f;
        Orb7BezierGetV(&b0, &b1, &b2, &mdlPos, t);
        rot.x = 0.0f;
        rot.y = dir * (90.0f + 270.0f * sind(90.0f * (t * t * t)));
        rot.z = 0.0f;
        BoardModelPosSetV(mdl, &mdlPos);
        BoardModelRotSetV(mdl, &rot);
        prot.x = rot.x + hang[0];
        prot.y = rot.y;
        prot.z = rot.z;
        Orb7FlutterHangSet(player, mdl, &rot, hang, &p);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSetV(player, &prot);
        HuPrcVSleep();
    }
    /* drop onto the space */
    BoardPlayerPosGet(player, &from);
    BoardPlayerMotionShiftSet(player, jumpMot, 0.0f, 8.0f, 0);
    BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        Orb7VecChase(&from, &spacePos, &p, 1.0f - cosd(90.0f * t));
        rot.x = Orb7AngleSumLerp(t, prot.x, 0.0f);
        rot.y = Orb7AngleSumLerp(t, prot.y, 0.0f);
        rot.z = Orb7AngleSumLerp(t, prot.z, 0.0f);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSetV(player, &rot);
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    GWPlayer[player].space_curr = star;
    /* Flutter flies away */
    b0 = spacePos;
    b0.y += 200.0f;
    b0.z -= 100.0f;
    b1.x = spacePos.x - 500.0f * dir;
    b1.y = spacePos.y + 400.0f;
    b1.z = spacePos.z + 200.0f;
    b2.x = spacePos.x;
    b2.y = spacePos.y + 800.0f;
    b2.z = spacePos.z + 600.0f;
    for (i = 1; i <= 120; i++) {
        t = i / 120.0f;
        Orb7BezierGetV(&b0, &b1, &b2, &mdlPos, sind(90.0f * t));
        rot.x = 0.0f;
        rot.y = dir * (45.0f * sind(180.0f * t));
        rot.z = 0.0f;
        BoardModelPosSetV(mdl, &mdlPos);
        BoardModelRotSetV(mdl, &rot);
        HuPrcVSleep();
    }
    work->kill = TRUE;
    BoardModelVisibilitySet(mdl, 0);
    if (flySe >= 0) {
        HuAudFXStop(flySe);
    }
    BoardCameraTargetPlayerSet(player);
    Orb7CameraMasuViewEnd();
    BoardPlayerMotionKill(player, hangMot);
    BoardPlayerMotionKill(player, jumpMot);
    BoardModelKill(mdl);
    Orb7GlowEffKill(glow);
    return star != here;
}

/* ---- explosion / exhaust puffs (capmain.c MBCapsuleExplodeEff*, ExhaustEffCreate, DustHeavyAdd/Add2) --
 * one sprite model of 256 puffs (capsule.bin 0x33 explosion, 0x32 exhaust smoke). A puff moves by its
 * speed (times 'drag' each frame when set), turns, and its frame counter runs to 16 while it fades. */
typedef struct orb7_explode_work {
    s16 mdl;
    s16 pad;
    s32 num;
    s32 slot;
    ANIMDATA *anim;
} ORB7EXPLODEWORK;

static ORB7EFF *orb7ExplodeObj[ORB7_EFF_SLOTS];

static void Orb7ExplodeEffUpdate(OMOBJ *obj)
{
    ORB7EXPLODEWORK *work = obj->data;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;

    if (BoardIsKill() || orb7ExplodeObj[work->slot] == ORB7_EFF_DEAD) {
        Hu3DModelKill(work->mdl);
        Orb7AnimKill(work->anim);
        orb7ExplodeObj[work->slot] = NULL;
        omDelObjEx(boardObjMan, obj); /* audit 12-11: omDelObjEx frees obj->data itself (was freed twice) */
        return;
    }
    if (work->num <= 0) {
        Hu3DModelAttrSet(work->mdl, HU3D_ATTR_DISPOFF);
        return;
    }
    Hu3DModelAttrReset(work->mdl, HU3D_ATTR_DISPOFF);
    data = Orb7EffDataGet(work->mdl);
    data->unk24 = 0;
    for (i = 0, part = data->part; i < data->num; i++, part++) {
        if (part->active == 0) {
            continue;
        }
        part->pos.x += part->vel.x;
        part->pos.y += part->vel.y;
        part->pos.z += part->vel.z;
        if (part->f18 != 0.0f) {
            VECScale(&part->vel, &part->vel, part->f18);
        }
        part->rot.z += part->f1C;
        if (part->rot.z >= 360.0f) {
            part->rot.z -= 360.0f;
        }
        part->f38 += part->f3C;
        part->color.a = (1.0f - part->f38 * 0.0625f) * part->f14;
        if (part->f38 >= 16.0f) {
            part->active = 0;
            part->pat = 0;
            part->mode = 0;
            part->scale = 0.0f;
            work->num--;
        }
    }
}

static ORB7EFF *Orb7ExplodeCreateFile(s32 file)
{
    ORB7EFF *obj;
    ORB7EXPLODEWORK *work;
    ORB7EFFDATA *data;
    s32 slot = Orb7SlotFind(orb7ExplodeObj, NULL);

    if (slot < 0) {
        return NULL;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7ExplodeEffUpdate);
    orb7ExplodeObj[slot] = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7EXPLODEWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(ORB7EXPLODEWORK));
    work->anim = Orb7AnimRead(file);
    work->mdl = Orb7EffCreate(work->anim, 0x100);
    Hu3DModelLayerSet(work->mdl, 5);
    work->slot = slot;
    data = Orb7EffDataGet(work->mdl);
    data->blend = 0;
    data->attr = ORB7_EFF_NOTEX;
    return obj;
}

ORB7EFF *Orb7ExplodeEffCreate(void)
{
    return Orb7ExplodeCreateFile(0x33);
}

ORB7EFF *Orb7ExhaustEffCreate(void)
{
    return Orb7ExplodeCreateFile(0x32);
}

void Orb7ExplodeEffKill(ORB7EFF *obj)
{
    s32 slot;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    slot = Orb7SlotFind(orb7ExplodeObj, obj);

    if (slot >= 0) {
        orb7ExplodeObj[slot] = ORB7_EFF_DEAD;
    }
}

s32 Orb7ExplodeEffAnimGet(ORB7EFF *obj)
{
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return 0;
    }
    return (obj != NULL && Orb7SlotFind(orb7ExplodeObj, obj) >= 0) ? ((ORB7EXPLODEWORK *)obj->data)->num : 0;
}

/* (obj, pos, speed, colour (only its alpha is kept: puffs are white), size, turn speed, frame step) */
s32 Orb7ExplodeEffAdd(ORB7EFF *obj, Vec *pos, Vec *vel, GXColor *color, float scale, float rotSpeed, float step)
{
    ORB7EXPLODEWORK *work;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return -1;
    }
    work = obj->data;
    data = Orb7EffDataGet(work->mdl);
    part = data->part;

    for (i = 0; i < data->num; i++, part++) {
        if (part->active == 0) {
            break;
        }
    }
    if (i >= data->num) {
        return -1;
    }
    part->active = 1;
    part->time = 0;
    part->mode = 0;
    part->pos = *pos;
    part->vel = *vel;
    part->f1C = rotSpeed;
    part->f14 = color->a;
    part->f18 = 0.0f;
    part->scale = scale;
    part->color.r = part->color.g = part->color.b = 0xFF;
    part->color.a = color->a;
    part->rot.z = 0.0f;
    part->pat = 0;
    part->f38 = 0.0f;
    part->f3C = step;
    work->num++;
    return i;
}

void Orb7ExplodeEffScaleSet(ORB7EFF *obj, s32 no, float drag)
{
    ORB7EFFDATA *data;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }
    data = Orb7EffDataGet(((ORB7EXPLODEWORK *)obj->data)->mdl);

    if (no >= 0 && no < data->num) {
        data->part[no].f18 = drag;
    }
}

/* ---- v17z316 MP6 capevent.s mbev_CapEffBoostCreate / BoostOMExec / BoostAdd / BoostBlendModeSet: Bullet Bill's
 * exhaust sparks, one sprite model of 256 (capsule.bin 0x35 = here 0x39 - 4). A spark moves by its speed, turns,
 * and fades out over its life (alpha = start alpha * sin(90 * life left / life)). */
typedef struct orb6_boost_work {
    s16 mdl;
    s16 pad;
    s32 num;
    s32 slot;
    ANIMDATA *anim;
} ORB6BOOSTWORK;

static ORB7EFF *orb6BoostObj[ORB7_EFF_SLOTS];

static void Orb6BoostEffUpdate(OMOBJ *obj)
{
    ORB6BOOSTWORK *work = obj->data;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    float t;
    s32 i;

    if (BoardIsKill() || orb6BoostObj[work->slot] == ORB7_EFF_DEAD) {
        Hu3DModelKill(work->mdl);
        Orb7AnimKill(work->anim);
        orb6BoostObj[work->slot] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (work->num <= 0) {
        Hu3DModelAttrSet(work->mdl, HU3D_ATTR_DISPOFF);
        return;
    }
    Hu3DModelAttrReset(work->mdl, HU3D_ATTR_DISPOFF);
    data = Orb7EffDataGet(work->mdl);
    for (i = 0, part = data->part; i < data->num; i++, part++) {
        if (part->scale <= 0.0f) {
            continue;
        }
        VECAdd(&part->pos, &part->vel, &part->pos);
        part->rot.z += part->f1C;
        if (part->rot.z >= 360.0f) {
            part->rot.z -= 360.0f;
        }
        t = (float)part->time / (float)part->count;
        part->time--;
        part->color.a = (u8)(part->f14 * sind(90.0f * t));
        if (part->time < 0) {
            part->scale = 0.0f;
            part->active = 0;
            work->num--;
        }
    }
}

ORB7EFF *Orb6BoostEffCreate(void)
{
    ORB7EFF *obj;
    ORB6BOOSTWORK *work;
    ORB7EFFDATA *data;
    s32 slot = Orb7SlotFind(orb6BoostObj, NULL);

    if (slot < 0) {
        return NULL;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6BoostEffUpdate);
    orb6BoostObj[slot] = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6BOOSTWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(ORB6BOOSTWORK));
    work->anim = Orb7AnimRead(0x39);
    work->mdl = Orb7EffCreate(work->anim, 0x100);
    Hu3DModelLayerSet(work->mdl, 5);
    work->slot = slot;
    data = Orb7EffDataGet(work->mdl);
    data->blend = 0;
    data->blendMode = 2;
    return obj;
}

void Orb6BoostEffBlendModeSet(ORB7EFF *obj, u8 mode)
{
    if (obj == NULL || obj == (ORB7EFF *)-1 || Orb7SlotFind(orb6BoostObj, obj) < 0) {
        return;
    }
    Orb7EffDataGet(((ORB6BOOSTWORK *)obj->data)->mdl)->blend = mode;
}

void Orb6BoostEffKill(ORB7EFF *obj)
{
    s32 slot;

    if (obj == NULL || obj == (ORB7EFF *)-1) {
        return;
    }
    slot = Orb7SlotFind(orb6BoostObj, obj);
    if (slot >= 0) {
        orb6BoostObj[slot] = ORB7_EFF_DEAD;
    }
}

/* mbev_CapEffBoostAdd(obj, pos, vel, scale, rotSpeed, life, color) */
s32 Orb6BoostEffAdd(ORB7EFF *obj, Vec *pos, Vec *vel, float scale, float rotSpeed, s32 life, GXColor *color)
{
    ORB6BOOSTWORK *work;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;

    if (obj == NULL || obj == (ORB7EFF *)-1 || Orb7SlotFind(orb6BoostObj, obj) < 0) {
        return -1;
    }
    work = obj->data;
    data = Orb7EffDataGet(work->mdl);
    for (i = 0, part = data->part; i < data->num; i++, part++) {
        if (part->scale <= 0.0f) {
            break;
        }
    }
    if (i >= data->num) {
        return -1;
    }
    part->active = 1;
    part->time = part->count = (s16)life;
    part->vel = *vel;
    part->f14 = color->a;
    part->f1C = rotSpeed;
    part->scale = scale;
    part->rot.x = part->rot.y = 0.0f;
    part->rot.z = 360.0f * Orb7Rand();
    part->pos = *pos;
    part->color = *color;
    part->pat = 0;
    work->num++;
    return i;
}

/* MBCapsuleDustHeavyAdd: a ring of 32 puff pairs thrown out along the ground, then a quake */
void Orb7DustHeavyAdd(ORB7EFF *obj, Vec *at)
{
    Vec pos;
    Vec vel;
    Vec dir;
    Vec p;
    GXColor c;
    float a;
    float r;
    float sp;
    float t;
    float rot;
    float step;
    float size;
    float off;
    s32 i;
    s32 n1;
    s32 n2;
    s32 n;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }

    for (i = 0; i < 32; i++) {
        a = 22.5f * i + 20.0f * (-0.5f + Orb7EffRand());
        r = 0.33f * (100.0f * Orb7EffRand());
        pos.x = at->x + r * cosd(a);
        pos.y = 50.0f + at->y;
        pos.z = at->z + r * sind(a);
        sp = 100.0f * (0.03f + 0.06f * Orb7EffRand());
        vel.x = sp * cosd(a);
        vel.y = 0.01f * (100.0f * Orb7EffRand());
        vel.z = sp * sind(a);
        t = Orb7EffRand();
        c.r = c.g = c.b = 192.0f + 63.0f * t;
        c.a = 64.0f + 63.0f * Orb7EffRand();
        step = 0.33f + 0.66f * Orb7EffRand();
        off = 0.5f + 0.5f * Orb7EffRand();
        rot = -0.5f + Orb7EffRand();
        size = 100.0f * (1.0f + 0.5f * Orb7EffRand());
        dir.x = vel.z;
        dir.y = 0.0f;
        dir.z = vel.x;
        if (VECMag(&dir) > 0.0f) {
            VECNormalize(&dir, &dir);
        }
        off = 0.5f * (100.0f * off);
        p.x = pos.x + dir.x * off;
        p.y = pos.y + dir.y * off;
        p.z = pos.z + dir.z * off;
        n1 = Orb7ExplodeEffAdd(obj, &p, &vel, &c, size, rot, step);
        p.x = pos.x - dir.x * off;
        p.y = pos.y - dir.y * off;
        p.z = pos.z - dir.z * off;
        n2 = Orb7ExplodeEffAdd(obj, &p, &vel, &c, size, -rot, step);
        /* MP7 packs both numbers into one ((n1 << 16) | n2) before its range check: only n1 gets the drag,
           and n2 only when n1 is 0 */
        n = (n1 << 16) | n2;
        Orb7ExplodeEffScaleSet(obj, n, 0.95f);
        Orb7ExplodeEffScaleSet(obj, n >> 16, 0.95f);
    }
    BoardCameraQuakeSet(30, 50.0f);
}

/* MBCapsuleDustHeavyAdd2: a ring of 'num' puffs turned by 'rot' (the cannon's blast) */
void Orb7DustHeavyAdd2(ORB7EFF *obj, Vec *at, Vec *rot, s32 num)
{
    Mtx m;
    Vec vel;
    GXColor c;
    float a;
    float t;
    s32 i;
    if (obj == NULL || obj == (ORB7EFF *)-1) { /* audit 12-11: effect not made (all slots busy) */
        return;
    }

    mtxRot(m, rot->x, rot->y, rot->z);
    for (i = 0; i < num; i++) {
        a = (360.0f / num) * i;
        vel.x = 0.032f * (100.0f * sind(a)) * (0.9f + 0.1f * Orb7EffRand());
        vel.y = 0.0f;
        vel.z = 0.032f * (100.0f * cosd(a)) * (0.9f + 0.1f * Orb7EffRand());
        PSMTXMultVec(m, &vel, &vel);
        t = Orb7EffRand();
        c.r = c.g = c.b = 0xC0 + (s32)(63.0f * t);
        c.a = 127.0f + 63.0f * Orb7EffRand();
        t = -0.5f + Orb7EffRand();
        Orb7ExplodeEffAdd(obj, at, &vel, &c, 100.0f * (0.9f + 0.2f * Orb7EffRand()), 0.5f * t, 0.33f);
    }
}

/* MBCapsuleVecRotGet: x/y turn that points along 'v' */
static void Orb7VecRotGet(Vec *v, Vec *rot)
{
    float h = sqrtf(v->x * v->x + v->z * v->z);

    rot->x = atan2d(-v->y, h);
    rot->y = atan2d(v->x, v->z);
    rot->z = 0.0f;
}

/* MBCapsuleAngleLerp: from 'from' toward 'to' by at most 'step' degrees, the short way */
static float Orb7AngleLerp(float to, float from, float step)
{
    float d;
    float out;

    to = fmodf(to, 360.0f);
    if (to < 0.0f) {
        to += 360.0f;
    }
    from = fmodf(from, 360.0f);
    if (from < 0.0f) {
        from += 360.0f;
    }
    d = fmodf(360.0f + (to - from), 360.0f);
    if (d < 180.0f) {
        out = (d <= step) ? d : step;
    }
    else {
        out = ((360.0f - d) <= step) ? -(360.0f - d) : -step;
    }
    out += from;
    if (out >= 360.0f) {
        out -= 360.0f;
    }
    else if (out < 0.0f) {
        out += 360.0f;
    }
    return out;
}

/* ---- Cannon (capitem.c MBCapsuleTaihou, TaihouMasuGet, TaihouPathCheck, TaihouShootCreate/Update) ----
 * Where: a red or blue space 10 to 10-14 counted spaces ahead (1 to ... when there is none), of those the
 * ones in front of the cannon (within 45 degrees of its facing, 180) and nearer than 3000 + 50 per turn
 * (at most 6000), else any of them. The cannon (capsule.bin 0x51 base, 0x50 barrel on "center") grows on
 * the space while the player jumps in and shrinks into it, sways, turns to the target, lifts the barrel,
 * fires (0x444): the player flies a spline through the arc's apex, spinning, trailing smoke, and lands with
 * a dusty thud (0x323). With nowhere to go, the cannon shakes (0x448), blows up (0x42, 0x323) and the
 * player is left dazed on the space. */
static void Orb7TaihouPath(u8 *ok, s32 space, s32 left, s32 skip, s32 from, s32 depth)
{
    BoardSpace *data;
    s32 type;
    s32 i;
    s32 next;

    if (space <= 0 || space >= orb7PosTblNum || depth > 64) {
        return;
    }
    type = BoardSpaceTypeGet(0, space);
    if (skip <= 0 && (type == 1 || type == 2)) {
        ok[space] = 1;
    }
    if (BoardSpaceTypeGet(0, space) != 0) {
        left--;
        if (left >= 0) {
            skip--;
        }
    }
    if (left <= 0) {
        return;
    }
    data = BoardSpaceGet(0, space);
    if (data == NULL) {
        return;
    }
    for (i = 0; i < data->link_cnt && i < BOARD_SPACE_LINKMAX; i++) {
        next = data->link[i];
        if (next != from) {
            Orb7TaihouPath(ok, next, left, skip, space, depth + 1);
        }
    }
}

static s32 Orb7TaihouMasuGet(s32 here)
{
    static u8 ok[0x200];
    s16 list[0x100];
    s32 num;
    s32 max = BoardRandMod(5) + 11;
    s32 i;
    float limit;
    float d;
    Vec at;
    Vec pos;
    Vec v;

    orb7PosTblNum = BoardSpaceCountGet(0) + 1;
    if (orb7PosTblNum > 0x200) {
        orb7PosTblNum = 0x200;
    }
    memset(ok, 0, sizeof(ok));
    Orb7TaihouPath(ok, here, max, 10, here, 0);
    for (num = 0, i = 1; i < orb7PosTblNum; i++) {
        if (i != here && ok[i]) {
            num++;
        }
    }
    if (num <= 0) {
        Orb7TaihouPath(ok, here, max, 1, here, 0);
    }
    BoardSpacePosGet(0, here, &at);
    limit = 3000.0f + 0.5f * (100.0f * GWSystem.turn);
    if (limit > 6000.0f) {
        limit = 6000.0f;
    }
    for (num = 0, i = 1; i < orb7PosTblNum && num < 0x100; i++) {
        if (i == here || !ok[i]) {
            continue;
        }
        BoardSpacePosGet(0, i, &pos);
        VECSubtract(&pos, &at, &v);
        if (fabs(Orb7AngleWrap(atan2d(v.x, v.z) - 180.0f)) < 45.0f) {
            d = sqrtf(v.x * v.x + v.z * v.z);
            if (d < limit) {
                list[num++] = i;
            }
        }
    }
    if (num <= 0) {
        for (i = 1; i < orb7PosTblNum && num < 0x100; i++) {
            if (i != here && ok[i]) {
                list[num++] = i;
            }
        }
    }
    return (num > 0) ? list[BoardRandMod(num)] : -1;
}

typedef struct orb7_taihou_shot {
    s32 player;
    s16 cannon;
    s16 barrel;
    s32 space;
    float rotY;   /* player turn on the way */
    float spin;
    float height;
    BOOL stay;    /* no target: not used to land */
    BOOL curve;   /* fly the spline through the apex */
    s32 mode;
    s32 time;
    s32 frames;
    Vec start;
    Vec end;
    Vec apex;
    Vec last;
    Vec offset;
    Vec aim;
    ORB7EFF *smoke;
    BOOL done;
    s32 dazeMot;
} ORB7TAIHOUSHOT;

static BOOL orb7TaihouShootF[4];
static s32 orb7TaihouDazeMot;
static float orb7TaihouSplX[3], orb7TaihouSplY[3], orb7TaihouSplZ[3];

static void Orb7TaihouPathPos(ORB7TAIHOUSHOT *s, float t, Vec *out)
{
    if (!s->curve) {
        Orb7VecChase(&s->start, &s->end, out, t);
        out->y += s->height * sind(180.0f * t);
    }
    else {
        Orb7SplineSet(orb7TaihouSplX, orb7TaihouSplY, orb7TaihouSplZ, 3);
        Orb7SplineCalc(orb7TaihouSplX, orb7TaihouSplY, orb7TaihouSplZ, out, 3, t);
    }
}

static void Orb7TaihouShootUpdate(OMOBJ *obj)
{
    ORB7TAIHOUSHOT *s = obj->data;
    Mtx m;
    Mtx m2;
    Vec pos;
    Vec rot;
    Vec d;
    Vec vel;
    GXColor c;
    float t;
    float sc;
    float a;
    float r;
    s32 i;
    s32 n;

    if (BoardIsKill() || s->done) {
        if (!BoardIsKill()) {
            Orb7ExplodeEffKill(s->smoke);
        }
        orb7TaihouShootF[s->player & 3] = FALSE;
        omDelObjEx(boardObjMan, obj); /* audit 12-11: omDelObjEx frees obj->data itself (was freed twice) */
        return;
    }
    switch (s->mode) {
        case 0:
            BoardCameraQuakeSet(12, 200.0f);
            Hu3DModelObjMtxGet(BoardModelIDGet(s->cannon), "center", m);
            Hu3DModelObjMtxGet(BoardModelIDGet(s->barrel), "can_mast", m2);
            PSMTXConcat(m, m2, m);
            pos.x = m[0][3];
            pos.y = m[1][3];
            pos.z = m[2][3];
            rot.x = 90.0f + s->aim.x;
            rot.y = s->aim.y;
            rot.z = 0.0f;
            Orb7DustHeavyAdd2(s->smoke, &pos, &rot, 0x40);
            s->last = pos;
            s->start = pos;
            BoardSpacePosGet(0, s->space, &s->end);
            VECAdd(&s->end, &s->offset, &s->end);
            s->end.y += 50.0f;
            BoardPlayerMotionStart(s->player, 1, HU3D_MOTATTR_LOOP);
            BoardPlayerMotionSpeedSet(s->player, 0.0f);
            BoardPlayerPosSetV(s->player, &pos);
            BoardPlayerScaleSet(s->player, 1.0f, 1.0f, 1.0f);
            orb7TaihouSplX[0] = s->start.x;
            orb7TaihouSplY[0] = s->start.y;
            orb7TaihouSplZ[0] = s->start.z;
            orb7TaihouSplX[1] = s->apex.x;
            orb7TaihouSplY[1] = s->apex.y;
            orb7TaihouSplZ[1] = s->apex.z;
            orb7TaihouSplX[2] = s->end.x;
            orb7TaihouSplY[2] = s->end.y;
            orb7TaihouSplZ[2] = s->end.z;
            Orb7TaihouPathPos(s, 0.1f, &pos);
            VECSubtract(&pos, &s->last, &d);
            Orb7VecRotGet(&d, &rot);
            s->rotY = 90.0f + rot.x;
            s->time = 0;
            s->mode = 3;
            /* fallthrough */
        case 3:
            t = (float)++s->time / s->frames;
            if (t > 1.0f) {
                t = 1.0f;
            }
            sc = (t < 0.5f) ? 0.5f + t : 1.0f;
            Orb7TaihouPathPos(s, t, &pos);
            BoardPlayerPosSetV(s->player, &pos);
            BoardPlayerScaleSet(s->player, sc, sc, sc);
            BoardModelVisibilitySet(BoardPlayerModelGet(s->player), 1);
            VECSubtract(&pos, &s->last, &d);
            Orb7VecRotGet(&d, &rot);
            s->rotY = Orb7AngleLerp(90.0f + rot.x, s->rotY, 10.0f);
            BoardPlayerRotSet(s->player, s->rotY, s->aim.y, 0.0f);
            s->spin += 20.0f;
            mtxRot(m, 0.0f, s->spin, 0.0f);
            BoardPlayerMtxSet(s->player, &m);
            s->last = pos;
            vel.x = vel.y = vel.z = 0.0f;
            c.r = c.g = c.b = 192.0f + 63.0f * Orb7EffRand();
            c.a = 127.0f * cosd(90.0f * t) + 63.0f * Orb7EffRand();
            a = 0.3f * Orb7EffRand();
            r = -0.5f + Orb7EffRand();
            Orb7ExplodeEffAdd(s->smoke, &pos, &vel, &c, 100.0f * (0.5f + 0.5f * Orb7EffRand()), 10.0f * r, 0.5f + a);
            if (t >= 1.0f) {
                PSMTXIdentity(m);
                BoardPlayerMtxSet(s->player, &m);
                BoardPlayerRotSet(s->player, 0.0f, 0.0f, 0.0f);
                BoardPlayerPosSetV(s->player, &s->end);
                if (!s->stay) {
                    GWPlayer[s->player].space_curr = s->space;
                    BoardPlayerMotionSpeedSet(s->player, 1.0f);
                    BoardPlayerMotionShiftSet(s->player, s->dazeMot, 0.0f, 0.0f, HU3D_MOTATTR_LOOP); /* MP7 common move 0xB */
                    BoardCameraQuakeSet(21, 400.0f);
                    Orb7FXPlay(0x323);
                    pos.y -= 50.0f;
                    Orb7DustHeavyAdd(s->smoke, &pos);
                    s->time = 0;
                    s->mode = 4;
                }
                else {
                    BoardModelVisibilitySet(BoardPlayerModelGet(s->player), 0);
                    s->time = 0;
                    s->mode = 5;
                }
            }
            break;
        case 4:
            for (i = 0; i < 8; i++) {
                pos.x = s->end.x + 1.25f * (100.0f * (-0.5f + Orb7EffRand()));
                pos.y = s->end.y + 1.5f * (100.0f * Orb7EffRand());
                pos.z = s->end.z + 100.0f * Orb7EffRand();
                sc = 100.0f * (0.5f + 0.75f * Orb7EffRand());
                r = 0.15f * sc;
                a = 360.0f * Orb7EffRand();
                vel.x = r * sind(a);
                vel.y = 0.0f;
                vel.z = r * cosd(a);
                c.r = c.g = c.b = 192.0f + 63.0f * Orb7EffRand();
                c.a = 127.0f * cosd(90.0f * r) + 63.0f * Orb7EffRand();
                r = -0.5f + Orb7EffRand();
                n = Orb7ExplodeEffAdd(s->smoke, &pos, &vel, &c, 100.0f * (1.0f + 0.5f * Orb7EffRand()), 5.0f * r,
                                      0.4f + 0.2f * Orb7EffRand());
                Orb7ExplodeEffScaleSet(s->smoke, n, 0.95f);
            }
            if (++s->time > 5) {
                s->time = 0;
                s->mode = 5;
            }
            break;
        case 5:
            if (Orb7ExplodeEffAnimGet(s->smoke) <= 0) {
                s->done = TRUE;
            }
            break;
    }
}

static void Orb7TaihouShootCreate(s32 player, s16 cannon, s16 barrel, s32 space, s32 frames, Vec *offset, Vec *aim,
                                  Vec *apex, float height, BOOL stay, BOOL curve)
{
    OMOBJ *obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7TaihouShootUpdate);
    ORB7TAIHOUSHOT *s = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7TAIHOUSHOT), HU_MEMNUM_OVL);

    memset(s, 0, sizeof(ORB7TAIHOUSHOT));
    obj->data = s;
    omVibrate(player, 20, 7, 3);
    s->player = player;
    s->cannon = cannon;
    s->barrel = barrel;
    s->space = space;
    s->frames = (frames > 0) ? frames : 1;
    s->height = height;
    s->stay = stay;
    s->curve = curve;
    s->offset = *offset;
    s->aim = *aim;
    if (apex != NULL) {
        s->apex = *apex;
    }
    s->dazeMot = orb7TaihouDazeMot;
    s->smoke = Orb7ExhaustEffCreate();
    orb7TaihouShootF[player & 3] = TRUE;
}

/* MBCapsuleMotionSet's arc for the Cannon: apex over the middle, frames along it (as Orb7Throw) */
static s32 Orb7TaihouArc(Vec *start, Vec *target, Vec *apex)
{
    Vec d;
    float h;
    float t;
    s32 frames;

    VECSubtract(target, start, &d);
    h = 50.0f + 0.1f * VECMag(&d);
    if (h > 700.0f) {
        h = 700.0f;
    }
    VECScale(&d, apex, 0.5f);
    VECAdd(apex, start, apex);
    if (apex->y < start->y) {
        apex->y = start->y;
    }
    else if (apex->y < target->y) {
        apex->y = target->y;
    }
    apex->y += h;
    VECSubtract(apex, start, &d);
    t = VECMag(&d);
    VECSubtract(target, apex, &d);
    frames = (t + VECMag(&d)) / 25.0f;
    return (frames < 24) ? 24 : frames;
}

/* returns the space the player ends on */
s32 Orb7Taihou(s32 player)
{
    ORB7EFF *explode;
    s32 here = GWPlayer[player].space_curr;
    s32 target;
    s32 shotMot;
    s32 jumpMot;
    s32 dazeMot;
    s32 shake;
    s32 arcFrames;
    s32 frames;
    s32 i;
    s32 n;
    s16 cannon;
    s16 barrel;
    s16 boom;
    float dist;
    float height;
    float yaw;
    float pitch;
    float t;
    float s;
    Mtx m;
    Vec a;
    Vec b;
    Vec p;
    Vec d;
    Vec apex;
    Vec zero;
    Vec aim;

    explode = Orb7ExplodeEffCreate();
    target = Orb7TaihouMasuGet(here);
    if (target <= 0) {
        target = here;
    }
    BoardSpacePosGet(0, here, &a);
    a.y += 100.0f;
    BoardSpacePosGet(0, target, &b);
    b.y += 50.0f;
    arcFrames = Orb7TaihouArc(&a, &b, &apex);
    Orb7UseEffCreate(player, ORB_CANNON);
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((Orb7UseEffModeGet(player) != -1) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    shotMot = BoardPlayerMotionCreate(player, Orb7MarioMotDataNum(player, mp7MotCommonTbl[8]));
    HuPrcVSleep();
    dazeMot = BoardPlayerMotionCreate(player, Orb7MarioMotDataNum(player, mp7MotCommonTbl[0xB]));
    HuPrcVSleep();
    jumpMot = Orb7PlayerMotionCreate(player, 5);
    orb7TaihouDazeMot = dazeMot;
    cannon = BoardModelCreate(OrbDataNum(0x51), NULL, 0);
    BoardSpacePosGet(0, here, &p);
    BoardModelPosSetV(cannon, &p);
    BoardModelRotSet(cannon, 0.0f, 180.0f, 0.0f);
    BoardModelMotionSpeedSet(cannon, 0.0f);
    BoardModelMotionTimeSet(cannon, 0.0f);
    BoardModelVisibilitySet(cannon, 0);
    barrel = BoardModelCreate(OrbDataNum(0x50), NULL, 0);
    BoardModelHookSet(cannon, "center", barrel);
    BoardModelMotionSpeedSet(barrel, 0.0f);
    BoardPlayerMotionShiftSet(player, jumpMot, 0.0f, 0.0f, 0);
    for (i = 0; i < 30; i++) {
        BoardSpacePosGet(0, here, &p);
        p.y += 300.0f * sind(90.0f * (i / 30.0f));
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    Orb7FXPlay(0x443);
    BoardPlayerMotionShiftSet(player, shotMot, 0.0f, 8.0f, 0);
    for (i = 0; i < 30; i++) {
        t = i / 30.0f;
        BoardSpacePosGet(0, here, &p);
        p.y += 300.0f * sind(90.0f + 90.0f * t);
        p.y += 100.0f * t;
        BoardPlayerPosSetV(player, &p);
        s = 0.5f + 0.5f * cosd(90.0f * t);
        BoardPlayerScaleSet(player, s, s, s);
        s = t + 0.5f * sind(180.0f * t);
        BoardModelScaleSet(cannon, s, s, s);
        BoardModelVisibilitySet(cannon, 1);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    BoardModelScaleSet(cannon, 1.0f, 1.0f, 1.0f);
    BoardCameraViewSet(1);
    BoardCameraMotionWait();
    /* aim */
    VECSubtract(&b, &a, &d);
    dist = VECMag(&d);
    frames = dist / 40.0f;
    if (frames < 45) {
        frames = 45;
    }
    height = dist / 3.0f;
    if (height < 500.0f) {
        height = 500.0f;
    }
    yaw = atan2d(d.x, d.z);
    pitch = atan2d(-d.y, sqrtf(d.x * d.x + d.z * d.z));
    if (here == target) {
        pitch = 0.0f;
        yaw = 180.0f;
        height = 500.0f;
    }
    for (i = 1; i <= 90; i++) {
        BoardModelRotSet(cannon, 0.0f, 180.0f + 45.0f * ((yaw / fabs(yaw)) * sind(360.0f * (i / 90.0f))), 0.0f);
        HuPrcVSleep();
    }
    n = fabs(yaw / 2.5f);
    for (i = 1; i <= n; i++) {
        BoardModelRotSet(cannon, 0.0f, 180.0f + yaw * sind(90.0f * ((float)i / n)), 0.0f);
        HuPrcVSleep();
    }
    for (i = 1; i <= 120; i++) {
        mtxRot(m, 45.0f * -sind(180.0f * (i / 120.0f)), 0.0f, 0.0f);
        BoardModelMtxSet(barrel, &m);
        HuPrcVSleep();
    }
    if (here != target) {
        n = fabs((90.0f + pitch) / 1.5f);
        for (i = 1; i <= n; i++) {
            mtxRot(m, (-pitch - 90.0f) * sind(90.0f * ((float)i / n)), 0.0f, 0.0f);
            BoardModelMtxSet(barrel, &m);
            HuPrcVSleep();
        }
    }
    HuPrcSleep(12);
    BoardModelMotionSpeedSet(barrel, 1.0f);
    BoardModelMotionTimeSet(barrel, 0.0f);
    HuPrcSleep(9);
    Orb7FXPlay(0x444);
    zero.x = zero.y = zero.z = 0.0f;
    aim.x = pitch;
    aim.y = yaw;
    aim.z = 0.0f;
    if (here != target) {
        Orb7TaihouShootCreate(player, cannon, barrel, target, 0.75f * arcFrames, &zero, &aim, &apex, height, FALSE, TRUE);
        HuPrcSleep(frames + 15);
        for (i = 0; i < 12; i++) {
            s = cosd(90.0f * (i / 12.0f));
            BoardModelScaleSet(cannon, s, s, s);
            HuPrcVSleep();
        }
        BoardModelVisibilitySet(cannon, 0);
        {
            s32 waitGuard = 0; /* audit 12-11: never wait forever */
            while ((orb7TaihouShootF[player & 3]) && waitGuard++ < 900) {
                HuPrcVSleep();
            }
        }
        BoardCameraTargetPlayerSet(player);
        BoardCameraViewSet(2);
        BoardCameraMotionWait();
    }
    else {
        BoardCameraViewSet(2);
        d.x = 0.0f;
        d.y = 50.0f;
        d.z = 0.0f;
        Orb7TaihouShootCreate(player, cannon, barrel, here, 45, &d, &aim, NULL, 1000.0f, TRUE, FALSE);
        HuPrcSleep(60);
        BoardCameraTargetPlayerSet(player);
        BoardCameraMotionWait();
        shake = Orb7FXPlay(0x448);
        BoardModelMotionStart(barrel, 0, HU3D_MOTATTR_LOOP);
        for (i = 1; i <= 60; i++) {
            t = i / 60.0f;
            BoardModelRotSet(cannon, t * (10.0f * sind(1440.0f * t)), 0.0f, t * (10.0f * -sind(1440.0f * t)));
            HuPrcVSleep();
        }
        if (shake >= 0) {
            HuAudFXStop(shake);
        }
        Orb7FXPlay(0x323);
        BoardSpacePosGet(0, here, &p);
        p.y += 75.0f;
        p.z += 50.0f;
        boom = BoardModelCreate(OrbDataNum(0x42), NULL, 0);
        BoardModelPosSetV(boom, &p);
        BoardModelLayerSet(boom, 3);
        BoardModelScaleSet(boom, 1.5f, 1.5f, 1.5f);
        BoardModelMotionSpeedSet(boom, 1.0f);
        HuPrcSleep(10);
        BoardModelVisibilitySet(cannon, 0);
        HuPrcSleep(5);
        BoardSpacePosGet(0, here, &p);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSet(player, 0.0f, 0.0f, 0.0f);
        BoardPlayerScaleSet(player, 1.0f, 1.0f, 1.0f);
        BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
        BoardPlayerMotionSpeedSet(player, 1.0f);
        BoardPlayerMotionShiftSet(player, dazeMot, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        HuPrcSleep(60);
        BoardModelKill(boom);
    }
    HuPrcSleep(60);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    {
        s32 waitGuard = 0; /* audit 12-11: never wait forever */
        while ((Orb7ExplodeEffAnimGet(explode) > 0) && waitGuard++ < 900) {
            HuPrcVSleep();
        }
    }
    Orb7ExplodeEffKill(explode);
    BoardPlayerMotionKill(player, shotMot);
    BoardPlayerMotionKill(player, dazeMot);
    BoardPlayerMotionKill(player, jumpMot);
    BoardModelKill(barrel);
    BoardModelKill(cannon);
    return GWPlayer[player].space_curr;
}

/* =====================================================================================================
 * ---- space orbs (capmasu.c): Hammer Bro, Piranha Plant, Spear Guy, Kamek, Toady, Mr. Blizzard, Pink Boo
 * Each one follows MP7's own script: the same models (capsulechar2/3), moves, sounds, timings, texts
 * (message bank 0x1A) and rules. Lander = the player who landed on the rival's space, owner = the
 * player who set the orb there.
 * ===================================================================================================== */
#include "game/board/basic_space.h"
#include "game/board/star.h"

/* MBWinCreate + MBTopWinInsertMesSet (names: character mess id, numbers: a string) + MBTopWinWait */
static char orb7NumText[2][12];

static u32 Orb7NumIns(s32 slot, s32 value)
{
    orb7NumText[slot & 1][0] = 0;
    OrbTextNumCat(orb7NumText[slot & 1], sizeof(orb7NumText[0]), value);
    return PPC_MES_PTR(orb7NumText[slot & 1]);
}

static u32 Orb7NameIns(s32 player)
{
    return (u32)GWPlayer[player & 3].character;
}

static void Orb7SayIns(const char *text, u32 ins0, u32 ins1)
{
    orb7WinText[0] = 0;
    OrbTextCat(orb7WinText, sizeof(orb7WinText), text);
    OrbTextCat(orb7WinText, sizeof(orb7WinText), "\xFF"); /* v17z247: wait for A, like MP4 message data */
    BoardWinCreate(2, (uintptr_t)orb7WinText, -1);
    if (ins0 != (u32)-1) {
        BoardWinInsertMesSet(ins0, 0);
    }
    if (ins1 != (u32)-1) {
        BoardWinInsertMesSet(ins1, 1);
    }
    BoardWinWait();
    BoardWinKill();
}

/* MBCoinAddProcExec / MBCoinAddExec: the coin change counter over the player, one coin at a time */
static void Orb7CoinsChg(s32 player, s32 n)
{
    Vec pos;
    s32 chg;
    s32 i;
    s32 guard;

    if (n == 0) {
        return;
    }
    if (n < -99) {
        n = -99;
    }
    if (n > 99) {
        n = 99;
    }
    BoardPlayerPosGet(player, &pos);
    pos.y += 250.0f;
    chg = BoardCoinChgCreate(&pos, (s8)n);
    HuAudFXPlay(n > 0 ? 839 : 840);
    for (i = 0; i < (n > 0 ? n : -n); i++) {
        BoardPlayerCoinsAdd(player, n > 0 ? 1 : -1);
        HuAudFXPlay(n > 0 ? 7 : 14);
        HuPrcSleep(3);
    }
    HuAudFXPlay(15);
    for (guard = 0; chg >= 0 && BoardCoinChgKillCheck(chg) == 0 && guard < 600; guard++) {
        HuPrcVSleep();
    }
}

/* MBCapsulePlayerWinPlay / LosePlay (MP4 board moves 12 happy, 13 sad) */
static void Orb7PlayerWinPlay(s32 player)
{
    BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
}

static void Orb7PlayerLosePlay(s32 player)
{
    s32 guard;

    BoardPlayerMotionShiftSet(player, 13, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (guard = 0; !BoardPlayerMotionEndCheck(player) && guard < 300; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
}

/* the dissolve to the owner's space (MBCameraPlayerViewNextSnapSet + MBPlayerDispSet: only the owner).
   With someone else on the owner's space MP7 shows both, the owner 65 to the left and the other 65 to
   the right (MBPlayerOtherGet + MBCapsulePlayerPosSet); only = -1 shows everyone back where they were. */
static s32 orb7ShowMoved[2] = { -1, -1 };
static Vec orb7ShowPos[2];
static s32 orb7ShowTurn = -1; /* only put back in the same turn of the same board (a reset mid-scene) */
static s32 orb7ShowBoard = -1;

static void Orb7PlayersShow(s32 only)
{
    s32 other = -1;
    s32 i;
    Vec pos;

    for (i = 0; i < 2; i++) {
        if (orb7ShowMoved[i] >= 0) {
            if (orb7ShowTurn == GWSystem.turn && orb7ShowBoard == GWBoardGet() && !BoardIsKill()) {
                BoardPlayerPosSetV(orb7ShowMoved[i], &orb7ShowPos[i]);
            }
            orb7ShowMoved[i] = -1;
        }
    }
    if (only >= 0 && only < 4) {
        for (i = 0; i < 4; i++) {
            if (i != only && GWPlayer[i].space_curr == GWPlayer[only].space_curr) {
                other = i;
                break;
            }
        }
        if (other >= 0) {
            BoardPlayerPosGet(only, &orb7ShowPos[0]);
            BoardPlayerPosGet(other, &orb7ShowPos[1]);
            orb7ShowMoved[0] = only;
            orb7ShowMoved[1] = other;
            orb7ShowTurn = GWSystem.turn;
            orb7ShowBoard = GWBoardGet();
            BoardSpacePosGet(0, GWPlayer[only].space_curr, &pos);
            pos.x -= 65.0f;
            BoardPlayerPosSetV(only, &pos);
            pos.x += 130.0f;
            BoardPlayerPosSetV(other, &pos);
        }
    }
    for (i = 0; i < 4; i++) {
        BoardModelVisibilitySet(BoardPlayerModelGet(i), (only == -1 || i == only || i == other) ? 1 : 0);
    }
}

void Orb7CameraPlayerSnap(s32 player)
{
    BoardCameraMoveSet(0);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    BoardCameraMoveSet(1);
}

static void Orb7VisitStart(s32 owner)
{
    Orb7WipeOut();
    Orb7PlayersShow(owner);
    Orb7CameraPlayerSnap(owner);
    Orb7WipeIn();
}

static void Orb7VisitEnd(s32 lander, BOOL wipeIn)
{
    Orb7WipeOut();
    Orb7PlayersShow(-1);
    Orb7CameraPlayerSnap(lander);
    if (wipeIn) {
        Orb7WipeIn();
    }
}

static void Orb7MdlPosSpace(s16 mdl, s32 space, float dx, float dy, float dz)
{
    Vec pos;

    BoardSpacePosGet(0, space, &pos);
    pos.x += dx;
    pos.y += dy;
    pos.z += dz;
    BoardModelPosSetV(mdl, &pos);
}

static void Orb7MdlMotWait(s16 mdl, float time)
{
    s32 guard;

    for (guard = 0; guard < 600; guard++) {
        if (BoardModelMotionShiftIDGet(mdl) == -1 && (time < 0.0f ? BoardModelMotionEndCheck(mdl)
                                                                    : BoardModelMotionTimeGet(mdl) >= time)) {
            break;
        }
        HuPrcVSleep();
    }
}

/* MBModelObjMtxGet: world position of a model's named object */
static void Orb7MdlObjPosGet(s16 mdl, char *name, Vec *out)
{
    Mtx mtx;
    s16 id = BoardModelIDGet(mdl);

    BoardModelPosGet(mdl, out);
    if (id < 0) {
        return;
    }
    Hu3DMotionCalc(id);
    Hu3DModelObjMtxGet(id, name, mtx);
    out->x = mtx[0][3];
    out->y = mtx[1][3];
    out->z = mtx[2][3];
}

/* MBCapsulePlayerShockSet: everyone else on the player's space jumps in surprise (board move 4) and
   goes back to standing (MBCapsulePlayerMotionUpdate) */
static s32 orb7ShockPlayer[4];

static void Orb7PlayerShockUpdate(OMOBJ *obj)
{
    s32 i;
    s32 left = 0;

    for (i = 0; i < 4; i++) {
        if (!orb7ShockPlayer[i]) {
            continue;
        }
        if (BoardIsKill()) {
            orb7ShockPlayer[i] = 0;
            continue;
        }
        if (orb7ShockPlayer[i]++ > 8 && BoardPlayerMotionEndCheck(i)) {
            BoardPlayerMotionShiftSet(i, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            orb7ShockPlayer[i] = 0;
            continue;
        }
        if (orb7ShockPlayer[i] > 300) {
            orb7ShockPlayer[i] = 0;
            continue;
        }
        left++;
    }
    if (left == 0) {
        omDelObjEx(boardObjMan, obj);
    }
}

static void Orb7PlayerShockSet(s32 player)
{
    s32 space = GWPlayer[player].space_curr;
    s32 n = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != player && GWPlayer[i].space_curr == space) {
            BoardPlayerMotionShiftSet(i, 4, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            orb7ShockPlayer[i] = 1;
            n++;
        }
    }
    if (n > 0) {
        omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7PlayerShockUpdate);
    }
}

/* ---- Hammer Bro (MBCapsuleHammerBro, ThrowHammer*, HammerBroCoin*) ----
 * Hammer Bro (capsulechar2 4, moves 5-9) comes down on his cloud (0x18) juggling four hammers, says
 * 0x1A0000, lets two fly off and catches two, throws the right one at the lander (motion 2, frame 33)
 * and the left one at where the lander is knocked to (frame 43); the lander is knocked up and down
 * (two hops) losing up to 10 coins; new hammers drop into his hands. Then he flies them to the owner
 * (0x1A0001, 0x1A0002) or leaves empty-handed (0x1A0003). 12-11: juggling, throws and hops as MP7. */
static const s32 orb7HammerMot[5] = { 0x120005, 0x120006, 0x120007, 0x120008, 0x120009 };

/* ---- Hammer Bro's own objects (capmasu.c HammerObj*, ThrowHammer*, HammerBroCoin*) ---------------- */

/* MBCapsuleMtxChase: each rotation term of a toward b, t of the way; no translation */
static void Orb7MtxChase(Mtx a, Mtx b, Mtx out, float t)
{
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            out[i][j] = a[i][j] + (b[i][j] - a[i][j]) * t;
        }
        out[i][3] = 0.0f;
    }
}

/* MBCapsuleCoinGlowEffAdd: 16 yellow sparks round a ring (tilted by rot) */
void Orb7CoinGlowEffAdd(ORB7EFF *glow, Vec *pos, Vec *rot)
{
    Mtx m;
    Vec vel;
    GXColor c;
    float ang;
    float pitch;
    float speed;
    float life;
    s32 i;

    if (glow == NULL || glow == (ORB7EFF *)-1) {
        return;
    }
    if (rot != NULL) {
        mtxRot(m, rot->x, rot->y, rot->z);
    }
    else {
        MTXIdentity(m);
    }
    for (i = 0; i < 16; i++) {
        ang = 45.0f * i + 10.0f * (-0.5f + Orb7Rand());
        pitch = (i & 1) ? 10.0f * Orb7Rand() : -10.0f * Orb7Rand();
        speed = 5.0f * (0.5f + Orb7Rand());
        vel.x = speed * (cosd(pitch) * sind(ang));
        vel.y = speed * sind(pitch);
        vel.z = speed * (cosd(pitch) * cosd(ang));
        MTXMultVec(m, &vel, &vel);
        c.r = 192.0f + 64.0f * Orb7Rand();
        c.g = 192.0f + 64.0f * Orb7Rand();
        c.b = 96.0f * Orb7Rand();
        c.a = 64.0f + 64.0f * Orb7Rand();
        life = 60.0f * (0.5f + 0.25f * Orb7Rand());
        Orb7GlowEffAdd(glow, pos, &vel, (s32)life, &c, 100.0f * (0.5f + 0.3f * Orb7Rand()), 0.0f, 0.08166667f);
    }
}

/* the four juggled hammers: a high toss (60 frames, 200 up) from the right hand to the left, a hold,
   a low pass (20 frames, 50 up) back to the right, a hold. Once told to stop, two fly off high
   (80 frames, 400 up, gone half way) and the other two are caught, one in each hand. */
typedef struct {
    s16 mdl;
    s16 vis;
    s32 state;
    s32 time;
    s32 dur;
    float height;
    float rotAdd;
    Vec pos;
    Vec from;
    Vec to;
    float rx;
} ORB7JUGGLE;

typedef struct {
    s16 bro;
    s16 slot[2]; /* 0 = right hand, 1 = left hand */
    s32 catchF;
    s32 stopF;
    s32 flown;
    s32 done;
    Vec handL;
    Vec handR;
    ORB7JUGGLE h[4];
} ORB7HAMMERWORK;

static ORB7HAMMERWORK orb7HammerWork;
static OMOBJ *orb7HammerObj;

static void Orb7JuggleMtx(ORB7JUGGLE *j)
{
    Mtx m;

    mtxRot(m, j->rx, 0.0f, 0.0f);
    BoardModelMtxSet(j->mdl, &m);
}

static void Orb7JuggleHold(ORB7HAMMERWORK *w, ORB7JUGGLE *j, Vec *hand, Mtx handMtx, s32 slot)
{
    Mtx cur;
    Vec rot;
    float f;
    s16 id = BoardModelIDGet(j->mdl);

    j->time++;
    f = 2.0f * ((float)j->time / j->dur);
    if (f > 1.0f) {
        f = 1.0f;
    }
    Orb7VecChase(&j->pos, hand, &j->pos, f);
    BoardModelPosSetV(j->mdl, &j->pos);
    if (slot < 0) {
        return;
    }
    BoardModelRotGet(j->mdl, &rot);
    BoardModelRotSet(j->mdl, rot.x * 0.9f, rot.y * 0.9f, rot.z * 0.9f);
    if (id >= 0) {
        MTXCopy(Hu3DData[id].mtx, cur);
        Orb7MtxChase(cur, handMtx, cur, f);
        BoardModelMtxSet(j->mdl, &cur);
    }
}

static void Orb7HammerObjUpdate(OMOBJ *obj)
{
    ORB7HAMMERWORK *w = &orb7HammerWork;
    ORB7JUGGLE *j;
    Mtx mL;
    Mtx mR;
    Vec handL;
    Vec handR;
    Vec bp;
    s16 id;
    s32 n;
    s32 i;
    float t;

    if (w->done >= 2 || BoardIsKill()) {
        if (!BoardIsKill()) {
            for (i = 0; i < 4; i++) {
                if (w->h[i].mdl != -1) {
                    BoardModelKill(w->h[i].mdl);
                    w->h[i].mdl = -1;
                }
            }
        }
        orb7HammerObj = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    id = BoardModelIDGet(w->bro);
    if (id < 0) {
        return;
    }
    Hu3DMotionCalc(id);
    Hu3DModelObjMtxGet(id, "itemhook_L", mL);
    Hu3DModelObjMtxGet(id, "itemhook_R", mR);
    handL.x = mL[0][3];
    handL.y = mL[1][3];
    handL.z = mL[2][3];
    handR.x = mR[0][3];
    handR.y = mR[1][3];
    handR.z = mR[2][3];
    BoardModelPosGet(w->bro, &bp);
    if (BoardModelVisibilityGet(w->bro) && w->stopF == 0) {
        for (i = 0; i < 4; i++) {
            if (w->h[i].mdl != -1 && !w->h[i].vis) {
                w->h[i].vis = 1;
                BoardModelVisibilitySet(w->h[i].mdl, 1);
            }
        }
    }
    if (w->done != 0 && w->catchF == 0) {
        for (i = 0, n = 0; i < 4; i++) {
            if (w->h[i].state == 1 || w->h[i].state == 3) {
                n++;
            }
        }
        if (n >= 2) {
            w->catchF = 1;
        }
    }
    for (i = 0; i < 4; i++) {
        j = &w->h[i];
        if (j->mdl == -1 || !j->vis) {
            continue;
        }
        switch (j->state) {
            case 2: /* in the left hand */
                if (w->catchF && (w->slot[1] == -1 || w->slot[1] == j->mdl)) {
                    w->slot[1] = j->mdl;
                    Orb7JuggleHold(w, j, &handL, mL, 1);
                }
                else {
                    Orb7JuggleHold(w, j, &handL, mL, -1);
                    if (j->time >= j->dur) {
                        j->state = 0;
                        j->time = 0;
                        j->dur = 20;
                        j->height = 50.0f + 0.5f * (100.0f * Orb7Rand());
                        j->rotAdd = 45.0f * (-0.5f + Orb7Rand());
                        VECSubtract(&j->pos, &bp, &j->from);
                        j->to = w->handR;
                        if (w->slot[0] != -1) {
                            j->state = 2;
                            j->dur = 10;
                        }
                    }
                }
                break;
            case 3: /* in the right hand */
                if (w->catchF && (w->slot[0] == -1 || w->slot[0] == j->mdl)) {
                    w->slot[0] = j->mdl;
                    Orb7JuggleHold(w, j, &handR, mR, 0);
                }
                else {
                    Orb7JuggleHold(w, j, &handR, mR, -1);
                    if (j->time >= j->dur) {
                        if (w->stopF == 0 || w->done != 0) {
                            j->state = 1;
                            j->time = 0;
                            j->dur = 60;
                            j->height = 200.0f + 0.5f * (100.0f * Orb7Rand());
                            j->rotAdd = 45.0f * (-0.5f + Orb7Rand());
                            VECSubtract(&j->pos, &bp, &j->from);
                            j->to = w->handL;
                            if (w->slot[1] != -1) {
                                j->state = 3;
                                j->dur = 10;
                            }
                        }
                        else {
                            j->state = 4;
                            j->time = 0;
                            j->dur = 80;
                            j->height = 400.0f;
                            VECSubtract(&j->pos, &bp, &j->from);
                            j->to = w->handL;
                            if (++w->flown >= 2) {
                                w->done = 1;
                            }
                        }
                    }
                }
                break;
            case 4: /* flying off */
                j->time++;
                t = (float)j->time / j->dur;
                Orb7VecChase(&j->from, &j->to, &j->pos, t);
                j->pos.y += j->height * sind(180.0f * t);
                j->rx += 10.0f + 2.0f * Orb7Rand();
                if (j->rx > 360.0f) {
                    j->rx -= 360.0f;
                }
                VECAdd(&j->pos, &bp, &j->pos);
                BoardModelPosSetV(j->mdl, &j->pos);
                Orb7JuggleMtx(j);
                if (t >= 0.5f) {
                    BoardModelVisibilitySet(j->mdl, 0);
                    j->vis = 0;
                    j->state++;
                }
                break;
            case 0:
            case 1:
                j->time++;
                t = (float)j->time / j->dur;
                Orb7VecChase(&j->from, &j->to, &j->pos, t);
                j->pos.y += j->height * sind(180.0f * t);
                j->rx = (j->state == 1) ? 720.0f * sind(90.0f * t) : 360.0f * -t;
                j->rx += t * j->rotAdd;
                VECAdd(&j->pos, &bp, &j->pos);
                BoardModelPosSetV(j->mdl, &j->pos);
                Orb7JuggleMtx(j);
                if (t >= 1.0f) {
                    j->state = (j->state == 0) ? 3 : 2;
                    j->time = 0;
                    j->dur = 20;
                }
                break;
            default:
                break;
        }
    }
}

static void Orb7HammerObjCreate(s16 bro)
{
    ORB7HAMMERWORK *w = &orb7HammerWork;
    ORB7JUGGLE *j;
    Mtx m;
    s16 id = BoardModelIDGet(bro);
    float t;
    s32 i;

    memset(w, 0, sizeof(*w));
    w->bro = bro;
    w->slot[0] = w->slot[1] = -1;
    BoardModelPosSet(bro, 0.0f, 0.0f, 0.0f);
    BoardModelRotSet(bro, 0.0f, 0.0f, 0.0f);
    BoardModelScaleSet(bro, 1.0f, 1.0f, 1.0f);
    if (id >= 0) {
        BoardModelMotionTimeSet(bro, 0.0f);
        Hu3DMotionCalc(id);
        Hu3DModelObjMtxGet(id, "itemhook_L", m);
        w->handL.x = m[0][3];
        w->handL.y = m[1][3];
        w->handL.z = m[2][3];
        BoardModelMotionTimeSet(bro, 20.0f);
        Hu3DMotionCalc(id);
        Hu3DModelObjMtxGet(id, "itemhook_R", m);
        w->handR.x = m[0][3];
        w->handR.y = m[1][3];
        w->handR.z = m[2][3];
        BoardModelMotionTimeSet(bro, 0.0f);
    }
    for (i = 0; i < 4; i++) {
        j = &w->h[i];
        j->mdl = Orb7ModelCreate(0x12000B, NULL, 0);
        if (i == 0) {
            j->state = 0;
            j->time = 0;
            j->dur = 20;
            j->height = 50.0f;
            j->from = w->handL;
            j->to = w->handR;
        }
        else {
            j->state = 1;
            j->time = 60 - i * 20;
            j->dur = 60;
            j->height = 200.0f;
            j->from = w->handR;
            j->to = w->handL;
        }
        t = (float)j->time / j->dur;
        Orb7VecChase(&j->from, &j->to, &j->pos, t);
        j->pos.y += j->height * sind(180.0f * t);
        j->rx = 360.0f * Orb7Rand();
        j->rotAdd = 30.0f * (-0.5f + Orb7Rand());
        if (j->mdl != -1) {
            BoardModelPosSetV(j->mdl, &j->pos);
            Orb7JuggleMtx(j);
            BoardModelVisibilitySet(j->mdl, 0);
            BoardModelRotSet(j->mdl, 0.0f, 90.0f, 0.0f);
        }
    }
    orb7HammerObj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7HammerObjUpdate);
}

/* ThrowHammer: along a Bezier curve, turning 10 a frame; on the hit a ring and yellow sparks, then
   it bounces off (60 frames, blinking) */
typedef struct {
    s16 mdl;
    s16 mode;
    s32 time;
    s32 dur;
    s32 snd;
    Vec from;
    Vec ctrl;
    Vec to;
    Vec spin;
    Vec pos;
    Vec rot;
    Vec vel;
} ORB7THROWHAMMER;

static ORB7THROWHAMMER orb7ThrowHammer[2];
static ORB7EFF *orb7HammerGlow;
static ORB7EFF *orb7HammerRing;

static void Orb7ThrowHammerUpdate(OMOBJ *obj)
{
    ORB7THROWHAMMER *h = &orb7ThrowHammer[obj->work[0] & 1];
    Vec p;
    Vec sc;
    GXColor col = { 0xFF, 0xFF, 0x7F, 0xFF }; /* capsuleRingHitColor */
    float t;

    if (BoardIsKill() || h->mode >= 2) {
        if (!BoardIsKill() && h->mdl != -1) {
            BoardModelKill(h->mdl);
        }
        h->mdl = -1;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (h->mode == 0) {
        h->time++;
        t = (float)h->time / h->dur;
        Orb7BezierGetV(&h->from, &h->ctrl, &h->to, &h->pos, t);
        h->rot.x += 10.0f;
        BoardModelPosSetV(h->mdl, &h->pos);
        BoardModelRotSetV(h->mdl, &h->rot);
        if (t >= 1.0f) {
            p = h->pos;
            p.y += 50.0f;
            Orb7CoinGlowEffAdd(orb7HammerGlow, &p, &h->spin);
            sc.x = 0.5f;
            sc.y = 3.0f;
            sc.z = 100.0f * (1.0f + 0.25f * Orb7Rand());
            Orb7RingEffAdd(orb7HammerRing, &p, &h->spin, &sc, 1, 30, 2, &col);
            h->vel.x = 5.0f * (-0.5f + Orb7Rand());
            h->vel.y = 50.0f * (0.7f + 0.3f * Orb7Rand());
            h->vel.z = 5.0f * (-0.5f + Orb7Rand());
            h->spin.x = 10.0f * (-0.5f + Orb7Rand());
            h->spin.y = 10.0f * (-0.5f + Orb7Rand());
            h->spin.z = 10.0f * (-0.5f + Orb7Rand());
            h->dur = 60;
            if (h->snd >= 0) {
                HuAudFXStop(h->snd);
                h->snd = -1;
            }
            h->time = 0;
            h->mode = 1;
        }
    }
    else {
        VECAdd(&h->pos, &h->vel, &h->pos);
        VECAdd(&h->rot, &h->spin, &h->rot);
        h->vel.y -= 3.2666669f;
        BoardModelPosSetV(h->mdl, &h->pos);
        BoardModelRotSetV(h->mdl, &h->rot);
        BoardModelVisibilitySet(h->mdl, (h->time & 1) ? 1 : 0);
        if (++h->time >= h->dur) {
            h->mode = 2;
        }
    }
}

static void Orb7ThrowHammerCreate(s32 no, Vec *from, Vec *ctrl, Vec *to, Vec *spin, s32 dur)
{
    ORB7THROWHAMMER *h = &orb7ThrowHammer[no & 1];
    OMOBJ *obj;
    Mtx m;

    memset(h, 0, sizeof(*h));
    h->mdl = Orb7ModelCreate(0x12000B, NULL, 0);
    if (h->mdl == -1) {
        return;
    }
    h->snd = Orb7FXPlay(0x33E);
    h->from = *from;
    h->ctrl = *ctrl;
    h->to = *to;
    h->spin = *spin;
    h->pos = *from;
    h->dur = dur;
    BoardModelPosSetV(h->mdl, &h->pos);
    mtxRot(m, spin->x, spin->y, spin->z);
    BoardModelMtxSet(h->mdl, &m);
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7ThrowHammerUpdate);
    if (obj != NULL) {
        obj->work[0] = no & 1;
    }
    else {
        BoardModelKill(h->mdl);
        h->mdl = -1;
    }
}

/* HammerBroCoin: after a 5-frame wait the hero is knocked up into the air and down again (hops of 20
   and 30 frames, 280-350 high, a full turn each), losing 5 coins a hop; the lose move from frame 15 of
   the last hop */
typedef struct {
    s32 player;
    s32 num;
    s32 wait;
    s32 hop;
    s32 time;
    s32 dur[2];
    s32 coins[2];
    s32 owe;
    s32 loseMot;
    float height;
    Vec at[2];
    Vec orig;
    Vec from;
    Vec to;
    s32 done;
} ORB7HAMMERCOIN;

static ORB7HAMMERCOIN orb7HammerCoin;

static void Orb7HammerCoinUpdate(OMOBJ *obj)
{
    ORB7HAMMERCOIN *c = &orb7HammerCoin;
    Vec pos;
    float t;

    if (BoardIsKill() || c->done) {
        c->done = 1;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (c->owe > 0 && (c->time % 3) == 0 && BoardPlayerCoinsGet(c->player) > 0) {
        BoardPlayerCoinsAdd(c->player, -1);
        HuAudFXPlay(14);
        c->owe--;
    }
    if (c->wait > 0) {
        c->wait--;
        return;
    }
    if (c->time == 0) {
        BoardPlayerPosGet(c->player, &c->from);
        if (c->hop == c->num - 1) {
            BoardSpacePosGet(0, GWPlayer[c->player].space_curr, &c->to);
            c->to.x = c->orig.x;
            c->to.z = c->orig.z;
        }
        else {
            c->to = c->at[c->hop];
        }
        c->height = 3.5f * (100.0f * (0.8f + 0.2f * Orb7Rand()));
        BoardPlayerMotionStart(c->player, 4, 0);
        omVibrate(c->player, 20, 7, 3);
        c->owe += -c->coins[c->hop];
    }
    c->time++;
    t = (float)c->time / c->dur[c->hop];
    Orb7VecChase(&c->from, &c->to, &pos, t);
    pos.y += c->height * sind(180.0f * t);
    BoardPlayerPosSetV(c->player, &pos);
    if (((c->hop + GWPlayer[c->player].space_curr) & 1) != 0) {
        BoardPlayerRotSet(c->player, 0.0f, 360.0f * t, 0.0f);
    }
    else {
        BoardPlayerRotSet(c->player, 0.0f, 360.0f * -t, 0.0f);
    }
    if (c->time == 15 && c->hop == c->num - 1 && c->loseMot >= 0) {
        BoardPlayerMotionShiftSet(c->player, c->loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    if (t >= 1.0f) {
        c->time = 0;
        if (++c->hop >= c->num) {
            BoardPlayerRotSet(c->player, 0.0f, 0.0f, 0.0f);
            while (c->owe > 0 && BoardPlayerCoinsGet(c->player) > 0) {
                BoardPlayerCoinsAdd(c->player, -1);
                c->owe--;
            }
            c->done = 1;
        }
    }
}

static void Orb7HammerCoinCreate(s32 player, Vec *at0, Vec *orig, s32 loseMot)
{
    ORB7HAMMERCOIN *c = &orb7HammerCoin;

    memset(c, 0, sizeof(*c));
    c->player = player;
    c->num = 2;
    c->wait = 5;
    c->dur[0] = 20;
    c->dur[1] = 30;
    c->coins[0] = c->coins[1] = -5;
    c->at[0] = *at0;
    c->orig = *orig;
    c->loseMot = loseMot;
    if (omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7HammerCoinUpdate) == NULL) {
        c->done = 1;
    }
}

static void Orb7HammerBroDescend(s16 bro, s16 cloud, s32 space, BOOL up)
{
    Vec pos;
    s32 i;
    float t;

    for (i = 1; i <= 60; i++) {
        t = i / 60.0f;
        BoardSpacePosGet(0, space, &pos);
        pos.y += 200.0f + 500.0f * (up ? (1.0f - cosd(90.0f * t)) : cosd(90.0f * t));
        pos.z -= 150.0f;
        BoardModelPosSetV(bro, &pos);
        BoardModelPosSetV(cloud, &pos);
        HuPrcVSleep();
    }
}

static void Orb7HammerBro(s32 lander, s32 owner)
{
    s32 space = GWPlayer[lander].space_curr;
    s32 shockMot = Orb7PlayerMotionCreate(lander, 0x14);
    s32 loseMot = Orb7PlayerMotionCreate(lander, 0xB);
    s32 coins = BoardPlayerCoinsGet(lander);
    s32 guard;
    s32 i;
    s16 bro;
    s16 cloud;
    s16 hamR;
    s16 hamL;
    s16 drop;
    Vec from;
    Vec to;
    Vec ctrl;
    Vec spin;
    Vec p;
    Vec base;
    Vec orig;
    Vec hop0;
    float t;

    if (coins > 10) {
        coins = 10;
    }
    BoardPlayerPosGet(lander, &orig);
    orb7HammerGlow = Orb7GlowEffCreate2();
    if (orb7HammerGlow != NULL && orb7HammerGlow != (ORB7EFF *)-1) {
        Orb7GlowEffAnimSet2(orb7HammerGlow, 0x3A, 1, 1);
    }
    orb7HammerRing = Orb7RingEffCreate();
    BoardPlayerMotionShiftSet(lander, shockMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    bro = Orb7ModelCreate(0x120004, orb7HammerMot, 5);
    BoardModelMotionStart(bro, 5, HU3D_MOTATTR_LOOP);
    Orb7HammerObjCreate(bro);
    BoardModelVisibilitySet(bro, 0);
    cloud = Orb7ModelCreate(0x120018, NULL, 0);
    BoardModelAttrSet(cloud, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(bro, 1);
    Orb7HammerBroDescend(bro, cloud, space, FALSE);
    Orb7FXPlay(0x33F);
    Orb7SayIns("I'm here to take your \x1E\x05" "coins\x1E\x08, sucka!", -1, -1); /* 0x1A0000 */
    /* he stops juggling: two hammers fly off, he catches the other two */
    orb7HammerWork.stopF++;
    for (guard = 0; guard < 600 && orb7HammerObj != NULL
                    && (orb7HammerWork.slot[0] == -1 || orb7HammerWork.slot[1] == -1); guard++) {
        HuPrcVSleep();
    }
    HuPrcSleep(19);
    BoardModelMotionShiftSet(bro, 2, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    /* where the first hop knocks the hero to (the other two of MP7's three are never used) */
    BoardSpacePosGet(0, space, &base);
    hop0 = base;
    hop0.x += 400.0f * (-0.5f + Orb7Rand());
    hop0.y += 250.0f * (0.7f + 0.3f * Orb7Rand());
    (void)Orb7Rand();
    (void)Orb7Rand();
    (void)Orb7Rand();
    (void)Orb7Rand();
    /* the right hammer, at the hero (30 frames, curving 300 to one side) */
    Orb7MdlMotWait(bro, 33.0f);
    Orb7FXPlay(0x33F);
    if (orb7HammerWork.slot[0] != -1) {
        BoardModelVisibilitySet(orb7HammerWork.slot[0], 0);
    }
    Orb7MdlObjPosGet(bro, "itemhook_R", &from);
    BoardPlayerPosGet(lander, &to);
    to.y += 100.0f;
    VECSubtract(&from, &to, &ctrl);
    VECScale(&ctrl, &ctrl, 0.5f);
    VECAdd(&ctrl, &to, &ctrl);
    ctrl.x -= 300.0f;
    ctrl.y += 500.0f * (0.7f + 0.3f * Orb7Rand());
    spin.x = spin.y = 0.0f;
    spin.z = 30.0f;
    Orb7ThrowHammerCreate(0, &from, &ctrl, &to, &spin, 30);
    /* the left hammer, at where the first hop takes the hero (40 frames, the other side) */
    Orb7MdlMotWait(bro, 43.0f);
    Orb7FXPlay(0x33F);
    if (orb7HammerWork.slot[1] != -1) {
        BoardModelVisibilitySet(orb7HammerWork.slot[1], 0);
    }
    Orb7MdlObjPosGet(bro, "itemhook_L", &from);
    to = hop0;
    to.y += 100.0f;
    VECSubtract(&from, &to, &ctrl);
    VECScale(&ctrl, &ctrl, 0.5f);
    VECAdd(&ctrl, &to, &ctrl);
    ctrl.x += 300.0f;
    ctrl.y += 500.0f * (0.7f + 0.3f * Orb7Rand());
    spin.z = -30.0f;
    Orb7ThrowHammerCreate(1, &from, &ctrl, &to, &spin, 40);
    HuPrcSleep(15);
    orb7HammerWork.done = 2; /* MP7 adds one (it is 1 by now); 2 ends the juggling either way */
    Orb7HammerCoinCreate(lander, &hop0, &orig, loseMot);
    /* new hammers drop into his hands from 500 up (30 frames each, two turns) */
    drop = Orb7ModelCreate(0x12000B, NULL, 0);
    hamR = hamL = -1;
    for (i = 0; i < 2; i++) {
        BoardModelPosGet(bro, &to);
        to.x += (i == 0) ? -45.0f : 45.0f;
        to.y += 120.00001f;
        from = to;
        from.y += 500.0f;
        if (drop != -1) {
            BoardModelVisibilitySet(drop, 1);
        }
        for (guard = 1; guard <= 30; guard++) {
            t = guard / 30.0f;
            Orb7VecChase(&to, &from, &p, cosd(90.0f * t));
            if (drop != -1) {
                BoardModelPosSetV(drop, &p);
                BoardModelRotSet(drop, 720.0f * t, 0.0f, 0.0f);
            }
            HuPrcVSleep();
        }
        if (drop != -1) {
            BoardModelVisibilitySet(drop, 0);
        }
        if (i == 0) {
            hamR = Orb7ModelCreate(0x12000A, NULL, 0);
            BoardModelHookSet(bro, "itemhook_R", hamR);
        }
        else {
            hamL = Orb7ModelCreate(0x12000A, NULL, 0);
            BoardModelHookSet(bro, "itemhook_L", hamL);
        }
    }
    BoardModelMotionShiftSet(bro, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(60);
    for (guard = 0; guard < 300 && !orb7HammerCoin.done; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(lander, &orig);
    if (coins > 0) {
        BoardPlayerPosGet(lander, &p);
        p.y += 250.0f;
        BoardCoinChgCreate(&p, (s8)-coins);
        HuPrcSleep(60);
        Orb7SayIns(coins == 1 ? "You lost \x1E\x05\x1F\x01 coin\x1E\x08 to the \x1E\x05Hammer Bro\x1E\x08!"
                              : "You lost \x1E\x05\x1F\x01 coins\x1E\x08 to the \x1E\x05Hammer Bro\x1E\x08!",
            Orb7NumIns(0, coins), -1); /* 0x1A0001 */
        Orb7WipeOut();
        BoardModelVisibilitySet(bro, 0);
        BoardModelVisibilitySet(cloud, 0);
        Orb7PlayersShow(owner);
        Orb7CameraPlayerSnap(owner);
        Orb7WipeIn();
        BoardModelVisibilitySet(bro, 1);
        BoardModelVisibilitySet(cloud, 1);
        BoardModelMotionShiftSet(bro, 1, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        Orb7HammerBroDescend(bro, cloud, GWPlayer[owner].space_curr, FALSE);
        BoardModelMotionShiftSet(bro, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7FXPlay(0x33F);
        Orb7SayIns(coins == 1 ? "You took \x1E\x05\x1F\x02 coin\x1E\x08 from\n\x1E\x05\x1F\x01\x1E\x08!"
                              : "You took \x1E\x05\x1F\x02 coins\x1E\x08 from\n\x1E\x05\x1F\x01\x1E\x08!",
            Orb7NameIns(lander), Orb7NumIns(1, coins)); /* 0x1A0002 */
        BoardModelMotionShiftSet(bro, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7CoinsChg(owner, coins);
        Orb7PlayerWinPlay(owner);
        Orb7HammerBroDescend(bro, cloud, GWPlayer[owner].space_curr, TRUE);
        BoardModelVisibilitySet(bro, 0);
        BoardModelVisibilitySet(cloud, 0);
        BoardPlayerMotionShiftSet(owner, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7VisitEnd(lander, TRUE);
        Orb7PlayerLosePlay(lander);
    } else {
        Orb7FXPlay(0x33F);
        BoardModelMotionShiftSet(bro, 4, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7SayIns("You have no \x1E\x05" "coins\x1E\x08,\nso none were taken!", -1, -1); /* 0x1A0003 */
        BoardModelMotionShiftSet(bro, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7HammerBroDescend(bro, cloud, space, TRUE);
    }
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardModelHookReset(bro);
    if (hamR != -1) {
        BoardModelKill(hamR);
    }
    if (hamL != -1) {
        BoardModelKill(hamL);
    }
    if (drop != -1) {
        BoardModelKill(drop);
    }
    BoardModelKill(cloud);
    BoardModelKill(bro);
    Orb7GlowEffKill(orb7HammerGlow);
    Orb7RingEffKill(orb7HammerRing);
    orb7HammerGlow = orb7HammerRing = NULL;
    BoardPlayerMotionKill(lander, shockMot);
    BoardPlayerMotionKill(lander, loseMot);
}

/* ---- Piranha Plant (MBCapsulePakkun, CapsulePakkunEff1/2) ----
 * The ground rumbles (dust, 3 frames x 32), Piranha Plant (capsulechar2 0, moves 1-3) bursts out of the
 * space and swallows the lander (shock move 0x15), chews (move 2 loop, sound 0x448, 120 frames) when the
 * lander has coins, spits them out (move 3) and the lander falls back losing half their coins rounded up;
 * the owner gets them (0x1A0004) or nothing is taken (0x1A0005). */
static const s32 orb7PakkunMot[3] = { 0x120001, 0x120002, 0x120003 };

static void Orb7PakkunDust(ORB7EFF *eff, s32 space, float spread, s32 num)
{
    Vec pos;
    Vec vel;
    GXColor c = { 160, 128, 96, 255 };
    s32 i;
    float a;

    for (i = 0; i < num; i++) {
        BoardSpacePosGet(0, space, &pos);
        a = 360.0f * (BoardRandMod(1000) / 1000.0f);
        pos.x += spread * sind(a);
        pos.z += spread * cosd(a);
        vel.x = 3.0f * sind(a);
        vel.y = 6.0f + 4.0f * (BoardRandMod(1000) / 1000.0f);
        vel.z = 3.0f * cosd(a);
        Orb7GlowEffAdd(eff, &pos, &vel, 30, &c, 50.0f, 0.0f, 0.4f);
    }
}

static void Orb7Pakkun(s32 lander, s32 owner)
{
    s32 space = GWPlayer[lander].space_curr;
    s32 shockMot = Orb7PlayerMotionCreate(lander, 0x14);
    s32 eatenMot = Orb7PlayerMotionCreate(lander, 0x15);
    s32 spitMot = Orb7PlayerMotionCreate(lander, 0x16);
    s32 loseMot = Orb7PlayerMotionCreate(lander, 0xB);
    s32 coins;
    s32 se;
    s32 i;
    s32 guard;
    s16 mdl;
    ORB7EFF *dust = Orb7GlowEffCreate();
    Vec start;
    Vec mouth;
    Vec p;
    Vec base;
    Vec offset;
    float t;
    float s;
    float vy;

    BoardPlayerPosGet(lander, &start);
    mdl = Orb7ModelCreate(0x120000, orb7PakkunMot, 3);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_NONE);
    Orb7MdlPosSpace(mdl, space, 0.0f, 0.0f, 0.0f);
    BoardModelVisibilitySet(mdl, 0);
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    Orb7CameraMasuViewSet(space, &offset, 21);
    BoardPlayerMotionShiftSet(lander, shockMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(60);
    for (i = 0; i < 3; i++) {
        Orb7PakkunDust(dust, space, 60.0f, 32);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(mdl, 1);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_NONE);
    BoardModelMotionTimeSet(mdl, 0.0f);
    BoardModelMotionSpeedSet(mdl, 0.5f);
    BoardModelScaleSet(mdl, 0.0f, 0.0f, 0.0f);
    Orb7PlayerShockSet(lander);
    BoardPlayerMotionShiftSet(lander, eatenMot, 0.0f, 5.0f, HU3D_MOTATTR_NONE);
    Orb7FXPlay(0x447);
    for (i = 0; i < 10; i++) {
        t = i / 9.0f;
        s = sind(90.0f * t);
        BoardModelScaleSet(mdl, s, s, s);
        Orb7MdlObjPosGet(mdl, "itemhook_C", &mouth);
        if (mouth.y > start.y + 400.0f) {
            mouth.y = start.y + 400.0f;
        }
        Orb7VecChase(&start, &mouth, &p, t);
        BoardPlayerPosSetV(lander, &p);
        Orb7PakkunDust(dust, space, 40.0f, 2);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(BoardPlayerModelGet(lander), 0);
    omVibrate(lander, 20, 7, 3);
    BoardModelMotionSpeedSet(mdl, 1.0f);
    Orb7MdlMotWait(mdl, -1.0f);
    coins = (BoardPlayerCoinsGet(lander) + 1) / 2;
    if (coins >= 1) {
        se = Orb7FXPlay(0x448);
        BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        HuPrcSleep(120);
        if (se >= 0) {
            HuAudFXStop(se);
        }
    }
    BoardModelMotionShiftSet(mdl, 3, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(38);
    Orb7MdlObjPosGet(mdl, "itemhook_C", &mouth);
    BoardPlayerMotionShiftSet(lander, spitMot, 0.0f, 0.0f, HU3D_MOTATTR_NONE);
    BoardModelVisibilitySet(BoardPlayerModelGet(lander), 1);
    BoardSpacePosGet(0, space, &base);
    p.x = base.x;
    p.y = mouth.y;
    p.z = base.z;
    BoardPlayerPosSetV(lander, &p);
    if (coins > 0) {
        BoardPlayerPosGet(lander, &start);
        start.y += 250.0f;
        BoardCoinChgCreate(&start, (s8)-coins);
        for (i = 0; i < coins; i++) {
            BoardPlayerCoinsAdd(lander, -1);
        }
        HuAudFXPlay(840);
    }
    vy = 35.0f;
    for (i = 1, guard = 0; guard < 300; guard++) {
        p.y += vy;
        vy -= 3.266667f;
        BoardPlayerPosSetV(lander, &p);
        if (i >= 12) {
            t = (i - 12.0f) / 15.0f;
            if (t >= 1.0f) {
                BoardModelVisibilitySet(mdl, 0);
            } else {
                BoardModelScaleSet(mdl, 1.0f - t, 1.0f - t, 1.0f - t);
            }
        }
        i++;
        HuPrcVSleep();
        if (p.y <= base.y) {
            break;
        }
    }
    BoardModelVisibilitySet(mdl, 0);
    BoardPlayerPosSetV(lander, &base);
    BoardPlayerMotionShiftSet(lander, loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    if (coins != 0) {
        HuPrcSleep(30);
        Orb7VisitStart(owner);
        Orb7CoinsChg(owner, coins);
        Orb7PlayerWinPlay(owner);
        Orb7SayIns(coins == 1 ? "You got \x1E\x05\x1F\x02 coin\x1E\x08 from\n\x1E\x05\x1F\x01\x1E\x08!"
                              : "You got \x1E\x05\x1F\x02 coins\x1E\x08 from\n\x1E\x05\x1F\x01\x1E\x08!",
            Orb7NameIns(lander), Orb7NumIns(1, coins)); /* 0x1A0004 */
        BoardPlayerMotionShiftSet(owner, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7VisitEnd(lander, TRUE);
        Orb7PlayerLosePlay(lander);
    } else {
        BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7SayIns("You have no \x1E\x05" "coins\x1E\x08,\nso none were taken!", -1, -1); /* 0x1A0005 */
    }
    BoardCameraTargetPlayerSet(lander);
    Orb7CameraMasuViewEnd();
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardModelKill(mdl);
    Orb7GlowEffKill(dust);
    BoardPlayerMotionKill(lander, shockMot);
    BoardPlayerMotionKill(lander, eatenMot);
    BoardPlayerMotionKill(lander, spitMot);
    BoardPlayerMotionKill(lander, loseMot);
}

static void Orb7PlayerMotionThen(s32 player, s32 first, s32 next);
static void Orb7PlayerMotionThenStop(s32 player);

/* MBSaiExec for Spear Guy: MP7's Dice Block with his faces (MP7 board.bin 0x2A, in orb.bin 0x7D, put there by
   tools/mp7/orb_metal_maps.py from the MP7 disc at build time). The block comes up over the player spinning
   in, its face jumps to a random other one of 'values' every 6 frames (SaiObjUpdate), the player hits it
   with A (a CPU after a short random wait), the hit block pops and the number floats over the player.
   Returns the index in 'values' that was hit. Without the MP7 block in orb.bin: the start face, no block. */
#define ORB7_FILE_YARIHO_SAI 0x7D /* MP7 board.bin 0x2A */

/* orb.bin file 'file' has data (orb.bin made without the MP7 disc has an empty 32-byte file there) */
BOOL Orb7FileHas(s32 file)
{
    u32 *data = HuDataSelHeapReadNum(OrbDataNum(file), HU_MEMNUM_OVL, HEAP_MODEL);
    s32 i;

    if (data == NULL) {
        return FALSE;
    }
    for (i = 0; i < 4 && data[i] == 0; i++) {
    }
    HuMemDirectFree(data);
    return i < 4;
}

static s32 Orb7SaiExec(s32 player, const s8 *values, s32 num, s32 start, s16 *eff)
{
    s16 mdl;
    s32 face = start;
    s32 faceTime = 0;
    s32 time;
    s32 comWait;
    s32 i;
    s32 snd;
    s32 guard;
    s32 pick[6];
    s32 n;
    Vec pos;
    Vec rot;
    float s;

    *eff = -1;
    if (num < 1 || num > 6) {
        return 0;
    }
    if (!Orb7FileHas(ORB7_FILE_YARIHO_SAI)) {
        OSReport("orb7 sai: orb.bin has no MP7 board.bin Dice Block (0x7D), start face used\n");
        return start;
    }
    mdl = BoardModelCreate(OrbDataNum(ORB7_FILE_YARIHO_SAI), NULL, 0);
    BoardModelMotionStart(mdl, 0, 0);
    BoardModelMotionSpeedSet(mdl, 0.0f);
    BoardModelMotionTimeSet(mdl, values[face] + 0.5f);
    BoardPlayerPosGet(player, &pos);
    pos.y += 250.0f;
    BoardModelPosSetV(mdl, &pos);
    BoardModelScaleSet(mdl, 0.001f, 0.001f, 0.001f);
    HuAudFXPlay(0x302);
    snd = HuAudFXPlay(0x300);
    rot.x = rot.y = rot.z = 0.0f;
    comWait = 30 + BoardRandMod(60);
    /* spins in (MP4 / MP7 dice: 1080 degrees, grows past full size and settles) */
    for (time = 0; ; time++) {
        if (time * 25 >= 1080) {
            BoardModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
            BoardModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
            break;
        }
        BoardModelRotSet(mdl, 0.0f, (float)((time * 25) % 360), 0.0f);
        i = (time * 6 < 180) ? time * 6 : 180 + (time * 6 - 180) * 3;
        if (i > 360) {
            i = 360;
        }
        s = (i < 180) ? sind((float)(i % 180)) : 1.0f + 0.5f * sind((float)(i % 180));
        BoardModelScaleSet(mdl, s, s, s);
        if (faceTime++ > 4) {
            faceTime = 0;
            for (n = 0, i = 0; i < num; i++) {
                if (i != face) {
                    pick[n++] = i;
                }
            }
            if (n > 0) {
                face = pick[BoardRandMod(n)];
            }
            BoardModelMotionTimeSet(mdl, values[face] + 0.5f);
        }
        HuPrcVSleep();
    }
    /* waits for A, bobbing, the face still changing */
    for (time = 0, guard = 0; ; time++) {
        BoardModelPosSet(mdl, pos.x, pos.y + 2.86f * (1.0f - cosd((float)((time * 4) % 360))), pos.z);
        if (faceTime++ > 4) {
            faceTime = 0;
            for (n = 0, i = 0; i < num; i++) {
                if (i != face) {
                    pick[n++] = i;
                }
            }
            if (n > 0) {
                face = pick[BoardRandMod(n)];
            }
            BoardModelMotionTimeSet(mdl, values[face] + 0.5f);
        }
        HuPrcVSleep();
        if (BoardIsKill()) {
            break;
        }
        if (GWPlayer[player].com) {
            if (--comWait <= 0) {
                break;
            }
        }
        else if (HuPadBtnDown[GWPlayer[player].port] & PAD_BUTTON_A) {
            break;
        }
        if (++guard > 60 * 60) { /* a minute with no press: hit anyway */
            break;
        }
    }
    BoardPlayerDiceJumpStart(player);
    for (guard = 0; !BoardPlayerDiceJumpCheck(player) && guard < 120; guard++) {
        HuPrcVSleep();
    }
    BoardModelMotionTimeSet(mdl, values[face] + 0.5f);
    if (snd >= 0) {
        HuAudFXStop(snd);
    }
    /* the hit: up, a little bigger, fading out (MP4 DiceMain state 2) */
    BoardModelPosGet(mdl, &pos);
    for (time = 0; time < 8; time++) {
        if (time < 4) {
            pos.y += 10.0f + 0.5f * time;
            s = 1.0f + 0.1f * sind(4.0f * time);
            BoardModelScaleSet(mdl, s, s, s);
        }
        else {
            BoardModelAlphaSet(mdl, 0xFF - (time << 5));
        }
        pos.y += -0.49f * time * time;
        BoardModelPosSetV(mdl, &pos);
        HuPrcVSleep();
    }
    HuAudFXPlay(0x303);
    HuAudFXPlay(0x30C);
    *eff = BoardDiceEffectCreate();
    Hu3DParManPosSet(*eff, pos.x, pos.y, pos.z);
    BoardModelKill(mdl);
    for (guard = 0; GWPlayer[player].jump != 0 && guard < 120; guard++) {
        HuPrcVSleep();
    }
    return face;
}

/* ---- Spear Guy (MBCapsuleYariho) ----
 * A stage (capsulechar3 0x1A) rises on the space, the lander hops up onto its left side and Spear Guy
 * (capsulechar3 5, moves 6-10) drops onto the right side. 0x1A0006: a Dice Block decides how many coins
 * go to the owner (MP7's block with faces 5/10/20/30, starting face drawn 20/30/30/20 %, hit by the lander
 * like a roll; 12-11: as MP7), 0x1A0007, then he pokes
 * the lander with his spear (move 5: once, or twice for half each when it is over 10 coins). With
 * coins: off to the owner (0x1A0008), back, 0x1A0009; without: 0x1A000A. */
static const s32 orb7YarihoMot[5] = { 0x130006, 0x130007, 0x130008, 0x130009, 0x13000A };
static const s8 orb7YarihoSaiValue[4] = { 2, 3, 4, 5 };
static const s8 orb7YarihoSaiResult[6] = { 1, 3, 5, 10, 20, 30 };

static void Orb7Yariho(s32 lander, s32 owner)
{
    s32 space = GWPlayer[lander].space_curr;
    s32 shockMot = Orb7PlayerMotionCreate(lander, 0x14);
    s32 jumpMot = Orb7PlayerMotionCreate(lander, 5);
    s32 loseMot = Orb7PlayerMotionCreate(lander, 0xB);
    s32 hitMot = Orb7Mp7PlayerMotionCreate(lander, 0xB0001C); /* commonMotTbl$150 + 0x50: hurt */
    s32 hopMot = Orb7Mp7PlayerMotionCreate(lander, 0xB00008); /* the hop onto the stage, played backward */
    float tm;
    float max;
    s32 coins;
    s32 left;
    s32 chunk;
    s32 r;
    s32 i;
    s32 guard;
    s16 guy;
    s16 stage;
    ORB7EFF *explode = Orb7ExplodeEffCreate();
    s16 saiEff = -1;
    Vec base;
    Vec from;
    Vec to;
    Vec p;
    Vec offset;
    float t;

    BoardSpacePosGet(0, space, &base);
    BoardPlayerMotionShiftSet(lander, shockMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    guy = Orb7ModelCreate(0x130005, orb7YarihoMot, 5);
    BoardModelMotionStart(guy, 1, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(guy, 0);
    HuPrcSleep(60);
    stage = Orb7ModelCreate(0x13001A, NULL, 0);
    Orb7MdlPosSpace(stage, space, 0.0f, 0.0f, 0.0f);
    Orb7FXPlay(0x43B);
    offset.x = 0.0f;
    offset.y = 350.0f;
    offset.z = 0.0f;
    Orb7CameraMasuViewSet(space, &offset, 60);
    /* the lander rises with the stage, then hops onto its left side */
    BoardPlayerPosGet(lander, &from);
    for (i = 1; i < 12; i++) {
        p = from;
        p.y += 250.0f * (i / 12.0f);
        BoardPlayerPosSetV(lander, &p);
        HuPrcVSleep();
    }
    BoardPlayerPosGet(lander, &from);
    /* MP7: 0xB00008 from its last frame at -0.5 speed (its length read by setting it for a moment) */
    tm = BoardPlayerMotionTimeGet(lander);
    BoardPlayerMotionStart(lander, hopMot, 0);
    max = BoardPlayerMotionMaxTimeGet(lander);
    BoardPlayerMotionStart(lander, shockMot, 0);
    BoardPlayerMotionTimeSet(lander, tm);
    BoardPlayerMotionShiftSet(lander, hopMot, max, 8.0f, HU3D_MOTATTR_NONE);
    {
        s16 id = BoardModelIDGet(BoardPlayerModelGet(lander));

        if (id >= 0) {
            Hu3DData[id].motShiftWork.speed = -0.5f; /* the shift's motion runs at it once the blend ends */
        }
    }
    to = base;
    to.x -= 100.0f;
    to.y += 250.0f;
    for (i = 1; i < 45; i++) {
        t = i / 45.0f;
        Orb7VecChase(&from, &to, &p, t);
        p.y += 2.5f * (100.0f * sind(180.0f * t));
        BoardPlayerPosSetV(lander, &p);
        BoardPlayerRotYSet(lander, 45.0f * t);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(lander, &to);
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 1; i < 15; i++) {
        t = i / 15.0f;
        BoardModelScaleSet(stage, 1.0f, 1.0f - 0.1f * sind(180.0f * t), 1.0f);
        HuPrcVSleep();
    }
    /* Spear Guy drops in on the right */
    to = base;
    to.x += 100.0f;
    to.y += 250.0f;
    from = to;
    from.y += 400.0f;
    Orb7FXPlay(0x342);
    BoardModelVisibilitySet(guy, 1);
    BoardModelRotSet(guy, 0.0f, -45.0f, 0.0f);
    for (i = 1; i <= 20; i++) {
        t = i / 20.0f;
        Orb7VecChase(&from, &to, &p, t * t);
        BoardModelPosSetV(guy, &p);
        HuPrcVSleep();
    }
    Orb7DustHeavyAdd(explode, &to);
    omVibrate(lander, 12, 4, 2);
    HuPrcSleep(30);
    Orb7FXPlay(0x379);
    BoardModelMotionShiftSet(guy, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb7SayIns("Hit the Dice Block. The number\nrolled is the amount of coins\nyou give to \x1E\x05\x1F\x01\x1E\x08!",
        Orb7NameIns(owner), -1); /* 0x1A0006 */
    BoardModelMotionShiftSet(guy, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb7PlayerRotate(lander, 0.0f, 15);
    r = BoardRandMod(0x8000) % 10;
    r = (r < 2) ? 0 : (r < 5) ? 1 : (r < 8) ? 2 : 3;
    /* MBSaiExec: the Dice Block with his faces, hit by the lander; the number floats over them */
    r = Orb7SaiExec(lander, orb7YarihoSaiValue, 4, r, &saiEff);
    coins = orb7YarihoSaiResult[(s32)orb7YarihoSaiValue[r]];
    BoardDiceValueSet(0, coins);
    HuPrcSleep(30);
    Orb7FXPlay(0x37A);
    BoardModelMotionShiftSet(guy, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb7SayIns(coins == 1 ? "Ha! I'll take \x1E\x05\x1F\x01 coin\x1E\x08\nfrom ya!"
                          : "Ha! I'll take \x1E\x05\x1F\x01 coins\x1E\x08\nfrom ya!",
        Orb7NumIns(0, coins), -1); /* 0x1A0007 */
    BoardDiceStop(0); /* MBSaiNumKill */
    if (saiEff >= 0) {
        Hu3DParManKill(saiEff);
        saiEff = -1;
    }
    if (coins > BoardPlayerCoinsGet(lander)) {
        coins = BoardPlayerCoinsGet(lander);
    }
    left = coins;
    Orb7PlayerRotate(lander, 90.0f, 30);
    BoardModelMotionShiftSet(guy, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 1; i <= 30; i++) {
        BoardModelRotSet(guy, 0.0f, -45.0f - 45.0f * (i / 30.0f), 0.0f);
        HuPrcVSleep();
    }
    chunk = (left > 10) ? left / 2 : left;
    BoardModelMotionShiftSet(guy, 5, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    for (guard = 0; guard < 3; guard++) {
        if (BoardModelMotionEndCheck(guy)) {
            BoardModelMotionShiftSet(guy, 5, 0.0f, 0.0f, HU3D_MOTATTR_NONE);
        }
        Orb7MdlMotWait(guy, 25.0f);
        BoardModelMotionSpeedSet(guy, 0.0f);
        HuPrcSleep(12);
        BoardModelMotionSpeedSet(guy, 1.0f);
        Orb7MdlMotWait(guy, 35.0f);
        omVibrate(lander, 20, 7, 3);
        if (left != 0) {
            if (chunk > left) {
                chunk = left;
            }
            BoardPlayerPosGet(lander, &p);
            p.y += 250.0f;
            BoardCoinChgCreate(&p, (s8)-chunk);
            HuAudFXPlay(840);
            for (i = 0; i < chunk; i++) {
                BoardPlayerCoinsAdd(lander, -1);
            }
            left -= chunk;
        }
        /* MBCapsulePlayerMotionSet(.., 4, hurt or 0xB): a jump, then hurt (or knocked down on the last) */
        Orb7PlayerMotionThen(lander, 4, (left > 0) ? hitMot : loseMot);
        Orb7MdlMotWait(guy, -1.0f);
        if (left <= 0) {
            break;
        }
    }
    BoardModelMotionShiftSet(guy, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(60);
    if (coins != 0) {
        Orb7WipeOut();
        BoardModelVisibilitySet(guy, 0);
        BoardModelVisibilitySet(stage, 0);
        Orb7PlayersShow(owner);
        Orb7CameraPlayerSnap(owner);
        Orb7WipeIn();
        Orb7FXPlay(0x379);
        Orb7SayIns(coins == 1 ? "Whooo hooo! I stole \x1E\x05\x1F\x02 coin\x1E\x08\nfrom \x1E\x05\x1F\x01\x1E\x08!!"
                              : "Whooo hooo! I stole \x1E\x05\x1F\x02 coins\x1E\x08\nfrom \x1E\x05\x1F\x01\x1E\x08!!",
            Orb7NameIns(lander), Orb7NumIns(1, coins)); /* 0x1A0008 */
        Orb7CoinsChg(owner, coins);
        Orb7PlayerWinPlay(owner);
        HuPrcSleep(30);
        BoardPlayerMotionShiftSet(owner, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7VisitEnd(lander, FALSE);
        BoardModelVisibilitySet(guy, 1);
        BoardModelVisibilitySet(stage, 1);
        BoardPlayerRotSet(lander, 0.0f, 0.0f, 0.0f);
        BoardPlayerMotionShiftSet(lander, loseMot, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        Orb7CameraMasuViewSet(space, &offset, 1);
        BoardCameraMotionWait();
        Orb7WipeIn();
        Orb7FXPlay(0x379);
        Orb7SayIns("I'll go get more \x1E\x05" "coins\x1E\x08 for ya!\nYou just wait right here!", -1, -1); /* 0x1A0009 */
    } else {
        Orb7FXPlay(0x37B);
        Orb7SayIns("Wha--?! You have no \x1E\x05" "coins\x1E\x08!?\nWeeeell...I'll let it slide this time.\nBut only because I'm a nice guy!",
            -1, -1); /* 0x1A000A */
    }
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    /* he jumps off, the lander hops down and the stage sinks */
    BoardModelPosGet(guy, &from);
    to = from;
    to.y += 400.0f;
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        Orb7VecChase(&from, &to, &p, sind(90.0f * t));
        BoardModelPosSetV(guy, &p);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(guy, 0);
    BoardPlayerPosGet(lander, &from);
    BoardPlayerMotionShiftSet(lander, jumpMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        Orb7VecChase(&from, &base, &p, t);
        p.y += 150.0f * sind(180.0f * t);
        BoardPlayerPosSetV(lander, &p);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(lander, &base);
    Orb7DustHeavyAdd(explode, &base);
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb7PlayerRotate(lander, 0.0f, 15);
    for (i = 1; i <= 20; i++) {
        BoardModelScaleSet(stage, 1.0f, 1.0f - (i / 20.0f), 1.0f);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(stage, 0);
    if (coins != 0) {
        Orb7PlayerLosePlay(lander);
    }
    BoardCameraTargetPlayerSet(lander);
    Orb7CameraMasuViewEnd();
    for (guard = 0; Orb7ExplodeEffAnimGet(explode) > 0 && guard < 300; guard++) {
        HuPrcVSleep();
    }
    Orb7ExplodeEffKill(explode);
    BoardModelKill(guy);
    BoardModelKill(stage);
    Orb7PlayerMotionThenStop(lander);
    BoardPlayerMotionSpeedSet(lander, 1.0f);
    BoardPlayerMotionKill(lander, shockMot);
    BoardPlayerMotionKill(lander, jumpMot);
    BoardPlayerMotionKill(lander, hitMot);
    BoardPlayerMotionKill(lander, hopMot);
    BoardPlayerMotionKill(lander, loseMot);
}

/* MBCapsulePlayerPlace(owner, -1, 0): where Toady sets the orb. Red/blue spaces without an orb first,
   then red/blue spaces holding a rival's orb, then any red/blue space, else any space. */
static BOOL Orb7PlaceRedBlue(s32 space)
{
    s32 type = BoardSpaceTypeGet(0, space);

    return (type == 1 || type == 2) && !OrbSpaceIs(space);
}

static s32 Orb7PlaceSpaceGet(s32 owner, s32 exclude)
{
    static s16 list[256];
    s32 num = BoardSpaceCountGet(0);
    s32 n = 0;
    s32 pass;
    s32 i;
    s32 a;
    s32 b;
    s16 tmp;

    if (num > 256) {
        num = 256;
    }
    for (pass = 0; pass < 3 && n == 0; pass++) {
        for (i = 1; i <= num; i++) {
            if (i == exclude || !Orb7PlaceRedBlue(i)) {
                continue;
            }
            if (pass == 0 && OrbMasuGet(i) != ORB_NONE) {
                continue;
            }
            if (pass == 1 && (OrbMasuGet(i) == ORB_NONE || OrbMasuOwnerGet(i) == owner)) {
                continue;
            }
            list[n++] = i;
        }
    }
    if (n <= 0) {
        return (num > 1) ? BoardRandMod(num - 1) + 1 : 1;
    }
    for (i = 0; i < n * 10; i++) {
        a = i % n;
        b = BoardRandMod(n);
        tmp = list[a];
        list[a] = list[b];
        list[b] = tmp;
    }
    return list[BoardRandMod(n)];
}

static u32 Orb7OrbNameIns(s32 orb)
{
    static char name[2][24];
    static s32 next;
    char *dst = name[next];

    next ^= 1;
    dst[0] = 0;
    OrbTextCat(dst, sizeof(name[0]), OrbNameGet(orb));
    return PPC_MES_PTR(dst);
}

/* ---- Kamek (MBCapsuleKamec, KameckBukuro*, KameckTrailAdd) ----
 * Kamek (capsulechar2 0x11, moves 0x12-0x15) sweeps in on a high arc and spirals down to the lander
 * (60 + 150 frames, sparks trailing, sound 0x345), 0x1A000C: up to 3 of the lander's own orb spaces
 * (character spaces first, then roadblocks, each list shuffled) are handed over to the owner, one per
 * dissolve, each cracking open as a thrown orb lands; none: 0x1A000E (sound 0x346). His spell trails a
 * magic swirl from the wand tip and bursts into 192 sparks (KameckBukuro). Then 0x1A000F and he spins
 * away in a puff (0x342). 12-11: flight, trail, swirl, burst and the space scenes as MP7. */
static const s32 orb7KamecMot[4] = { 0x120012, 0x120013, 0x120014, 0x120015 };

/* KameckTrailAdd: four sparks a frame round Kamek in one of six pale colours (colorTbl$650), growing
   to full size at 90 % of their life */
static const GXColor orb7KamecTrailCol[6] = {
    { 0x7F, 0xFF, 0xFF, 0xFF }, { 0xFF, 0x7F, 0xFF, 0xFF }, { 0xFF, 0xFF, 0x7F, 0xFF },
    { 0x7F, 0x7F, 0xFF, 0xFF }, { 0x7F, 0xFF, 0x7F, 0xFF }, { 0xFF, 0x7F, 0x7F, 0xFF }
};

static void Orb7KamecTrailAdd(ORB7EFF *glow, s16 mdl)
{
    Vec base;
    Vec pos;
    Vec vel;
    GXColor col;
    float rot;
    float sz;
    float life;
    s32 no;
    s32 i;

    if (glow == NULL || glow == (ORB7EFF *)-1) {
        return;
    }
    BoardModelPosGet(mdl, &base);
    for (i = 0; i < 4; i++) {
        pos.x = base.x + 0.75f * (100.0f * (-0.5f + Orb7Rand()));
        pos.y = base.y + 0.75f * (100.0f * (-0.5f + Orb7Rand()));
        pos.z = base.z + 0.75f * (100.0f * (-0.5f + Orb7Rand()));
        vel.x = vel.y = vel.z = 0.0f;
        col = orb7KamecTrailCol[BoardRandMod(6)];
        rot = 0.02f * Orb7Rand();
        sz = 0.15f + 0.05f * Orb7Rand();
        life = 60.0f * (1.0f + 0.3f * Orb7Rand());
        no = Orb7GlowEffAdd(glow, &pos, &vel, (s32)life, &col, 100.0f * sz, 0.05f + rot, 0.08166666f);
        if (no >= 0) {
            Orb7KinokoGlowEffTimeSet(glow, no, 1, 0x5A);
        }
    }
}

/* KameckBukuro: 16 copies of the magic swirl (capsulechar2 0x1C, 1.2 size, layer 3) trail behind his
   wand tip (itemhook_T), each one frame further back and fainter (0.25 x (16 - n) / 16); they fade in
   over 60 frames when he starts the spell; when the spell goes off (his move 3 past frame 29) 192
   sparks spiral out of the tip and the trail fades away (x 0.9 a frame) */
#define ORB7_KAMEC_BAG_NUM 16

typedef struct {
    s16 kamek;
    s16 mdl[ORB7_KAMEC_BAG_NUM];
    s32 mode;
    s32 head;
    s32 time;
    s32 effOn;
    s32 burst;
    float tp[ORB7_KAMEC_BAG_NUM];
    Vec hist[ORB7_KAMEC_BAG_NUM];
    ORB7EFF *glow;
} ORB7KAMECBAG;

static ORB7KAMECBAG orb7KamecBag;
static OMOBJ *orb7KamecBagObj;

static void Orb7KamecTip(ORB7KAMECBAG *b, Vec *out)
{
    Mtx m;
    s16 id = BoardModelIDGet(b->kamek);

    BoardModelPosGet(b->kamek, out);
    if (id < 0) {
        return;
    }
    Hu3DModelObjMtxGet(id, "itemhook_T", m);
    out->x = m[0][3];
    out->y = m[1][3];
    out->z = m[2][3];
}

static void Orb7KamecBagFollow(ORB7KAMECBAG *b, float tpScale, BOOL tpSet)
{
    Vec tip;
    s32 head;
    s32 k;
    s32 i;

    Orb7KamecTip(b, &tip);
    b->hist[b->head] = tip;
    head = b->head;
    if (++b->head >= ORB7_KAMEC_BAG_NUM) {
        b->head = 0;
    }
    for (i = 0; i < ORB7_KAMEC_BAG_NUM; i++) {
        k = head - i;
        if (k < 0) {
            k += ORB7_KAMEC_BAG_NUM;
        }
        if (b->mdl[i] == -1) {
            continue;
        }
        BoardModelPosSetV(b->mdl[i], &b->hist[k]);
        if (tpSet) {
            BoardModelAlphaSet(b->mdl[i], (u8)(255.0f * b->tp[i] * tpScale));
        }
    }
}

static void Orb7KamecBagUpdate(OMOBJ *obj)
{
    ORB7KAMECBAG *b = &orb7KamecBag;
    Vec tip;
    Vec pos;
    Vec vel;
    GXColor col;
    float ang;
    float sp;
    float life;
    BOOL done;
    s32 i;

    if (b->mode >= 5 || BoardIsKill()) {
        if (!BoardIsKill()) {
            for (i = 0; i < ORB7_KAMEC_BAG_NUM; i++) {
                if (b->mdl[i] != -1) {
                    BoardModelKill(b->mdl[i]);
                }
                b->mdl[i] = -1;
            }
        }
        orb7KamecBagObj = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (b->burst == 0 && b->effOn != 0 && BoardModelMotionShiftIDGet(b->kamek) == -1
        && BoardModelMotionTimeGet(b->kamek) > 29.0f) {
        Orb7KamecTip(b, &tip);
        for (i = 0, ang = 0.0f; i < 192; i++) {
            ang += 10.0f * (1.0f + Orb7Rand());
            pos.x = tip.x + 25.0f * (-0.5f + Orb7Rand());
            pos.y = tip.y + 25.0f * (-0.5f + Orb7Rand());
            pos.z = tip.z + 25.0f;
            sp = 2.5f * (0.2f + 1.8f * Orb7Rand());
            vel.x = sp * sind(ang);
            vel.y = sp * cosd(ang);
            vel.z = 0.0f;
            Orb7EffColorSet(&col, BoardRandMod(0x8000));
            life = 0.5f + Orb7Rand();
            Orb7GlowEffAdd(b->glow, &pos, &vel, (s32)(60.0f * life), &col, 100.0f * (0.3f + 0.1f * Orb7Rand()), 0.0f, 0.0f);
        }
        b->burst = 1;
        b->mode = 4;
    }
    switch (b->mode) {
        case 1:
            Orb7KamecTip(b, &tip);
            for (i = 0; i < ORB7_KAMEC_BAG_NUM; i++) {
                b->hist[i] = tip;
                if (b->mdl[i] != -1) {
                    BoardModelVisibilitySet(b->mdl[i], 1);
                }
            }
            b->mode++;
            b->time = 0;
            /* fallthrough */
        case 2:
            b->time++;
            ang = b->time / 60.0f;
            if (ang > 1.0f) {
                ang = 1.0f;
            }
            Orb7KamecBagFollow(b, ang, TRUE);
            if (ang >= 1.0f) {
                b->mode++;
            }
            break;
        case 3:
            Orb7KamecBagFollow(b, 1.0f, FALSE);
            break;
        case 4:
            done = TRUE;
            for (i = 0; i < ORB7_KAMEC_BAG_NUM; i++) {
                b->tp[i] *= 0.9f;
                if (b->tp[i] < 0.01f) {
                    b->tp[i] = 0.0f;
                }
                else {
                    done = FALSE;
                }
            }
            Orb7KamecBagFollow(b, 1.0f, TRUE);
            if (done) {
                for (i = 0; i < ORB7_KAMEC_BAG_NUM; i++) {
                    if (b->mdl[i] != -1) {
                        BoardModelVisibilitySet(b->mdl[i], 0);
                    }
                    b->tp[i] = 0.25f * ((ORB7_KAMEC_BAG_NUM - i) * 0.0625f);
                }
                b->mode = b->head = b->time = b->effOn = b->burst = 0;
            }
            break;
        default:
            break;
    }
}

static void Orb7KamecBagCreate(s16 kamek, ORB7EFF *glow)
{
    ORB7KAMECBAG *b = &orb7KamecBag;
    s32 i;

    memset(b, 0, sizeof(*b));
    b->kamek = kamek;
    b->glow = glow;
    for (i = 0; i < ORB7_KAMEC_BAG_NUM; i++) {
        b->mdl[i] = BoardModelCreate(Orb7CharDataNum(0x12001C), NULL, 0);
        b->tp[i] = 0.25f * ((ORB7_KAMEC_BAG_NUM - i) * 0.0625f);
        if (b->mdl[i] == -1) {
            continue;
        }
        BoardModelAttrSet(b->mdl[i], HU3D_MOTATTR_LOOP);
        BoardModelAlphaSet(b->mdl[i], (u8)(255.0f * b->tp[i]));
        BoardModelLayerSet(b->mdl[i], 3);
        BoardModelScaleSet(b->mdl[i], 1.2f, 1.2f, 1.2f);
        BoardModelMotionTimeSet(b->mdl[i], BoardModelMotionMaxTimeGet(b->mdl[i]) - 0.35f * i);
        BoardModelVisibilitySet(b->mdl[i], 0);
    }
    orb7KamecBagObj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7KamecBagUpdate);
}

static void Orb7Kamec(s32 lander, s32 owner)
{
    s32 space = GWPlayer[lander].space_curr;
    s32 loseMot = Orb7PlayerMotionCreate(lander, 0xA);
    s16 listSpace[ORB_MASU_MAX];
    s16 listRoad[ORB_MASU_MAX];
    s16 list[ORB_MASU_MAX * 2];
    s32 nSpace = 0;
    s32 nRoad = 0;
    s32 n = 0;
    s32 sp;
    s32 i;
    s32 a;
    s32 guard;
    s16 tmp;
    s16 mdl;
    ORB7EFF *explode = Orb7ExplodeEffCreate();
    ORB7EFF *glow = Orb7GlowEffCreate();
    Vec pos;
    Vec base;
    Vec offset;
    float t;
    float ang;
    float r;
    float h;
    float f;
    float half;

    BoardSpacePosGet(0, space, &base);
    mdl = Orb7ModelCreate(0x120011, orb7KamecMot, 4);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(mdl, 0);
    Orb7KamecBagCreate(mdl, glow);
    BoardModelVisibilitySet(mdl, 1);
    /* in high (700 up) on a 900 arc from the right (60 frames), then a spiral down to 200 above and
       150 behind the space (150 frames), sparks trailing */
    for (i = 0; i <= 60; i++) {
        ang = 45.0f - 90.0f * (i / 60.0f);
        pos.x = base.x + 900.0f * sind(ang);
        pos.y = base.y + 700.0f;
        pos.z = base.z + 900.0f * cosd(ang);
        BoardModelPosSetV(mdl, &pos);
        BoardModelRotSet(mdl, -5.0f, ang - 90.0f, 0.0f);
        Orb7KamecTrailAdd(glow, mdl);
        HuPrcVSleep();
    }
    for (i = 0; i <= 150; i++) {
        t = i / 150.0f;
        ang = -450.0f * (1.0f - t * t);
        r = 800.0f * cosd(90.0f * t);
        h = 500.0f * cosd(90.0f * t);
        f = (t < 0.9f) ? 0.0f : 10.0f * (t - 0.9f);
        pos.x = base.x + r * sind(ang);
        pos.y = base.y + 200.0f + h;
        pos.z = base.z + 0.33f * r * cosd(ang) - 150.0f;
        BoardModelPosSetV(mdl, &pos);
        BoardModelRotSet(mdl, -5.0f, ang + 90.0f * cosd(90.0f * f), 0.0f);
        Orb7KamecTrailAdd(glow, mdl);
        HuPrcVSleep();
    }
    Orb7FXPlay(0x345);
    Orb7SayIns("Look out! It's \x1E\x05Kamek\x1E\x08 time!\nI'm gonna give 3 of your\n\x1E\x05Orb Spaces\x1E\x08 to \x1E\x05\x1F\x01\x1E\x08!",
        Orb7NameIns(owner), -1); /* 0x1A000C */
    for (i = 0; i < ORB_MASU_MAX; i++) {
        sp = GWOrbMasuSpace(i);
        if (sp <= 0 || OrbMasuOwnerGet(sp) != lander) {
            continue;
        }
        if (OrbKindGet(OrbMasuGet(sp)) == ORB_KIND_SPACE) {
            listSpace[nSpace++] = sp;
        } else if (OrbKindGet(OrbMasuGet(sp)) == ORB_KIND_ROADBLOCK) {
            listRoad[nRoad++] = sp;
        }
    }
    HuPrcVSleep();
    if (nSpace <= 0 && nRoad <= 0) {
        Orb7FXPlay(0x346);
        Orb7SayIns("Hey, what's the big idea?!\nYou don't have any \x1E\x05Orb Spaces\x1E\x08!?", -1, -1); /* 0x1A000E */
        Orb7SayIns("Aw, man, this was a waste\nof time!", -1, -1);
    } else {
        for (i = 0; nSpace >= 2 && i < nSpace; i++) {
            a = BoardRandMod(nSpace);
            tmp = listSpace[i];
            listSpace[i] = listSpace[a];
            listSpace[a] = tmp;
        }
        for (i = 0; nRoad >= 2 && i < nRoad; i++) {
            a = BoardRandMod(nRoad);
            tmp = listRoad[i];
            listRoad[i] = listRoad[a];
            listRoad[a] = tmp;
        }
        for (i = 0; i < nSpace; i++) {
            list[n++] = listSpace[i];
        }
        for (i = 0; i < nRoad; i++) {
            list[n++] = listRoad[i];
        }
        /* the spell: move 2, the swirl trails his wand while he turns once (105 frames), then move 3
           sets it off (sound 0x449) */
        BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        for (guard = 0; guard < 60 && BoardModelMotionShiftIDGet(mdl) != -1; guard++) {
            HuPrcVSleep();
        }
        if (orb7KamecBag.mode < 4) {
            orb7KamecBag.mode++;
        }
        for (i = 1; i <= 105; i++) {
            BoardModelRotSet(mdl, 0.0f, 360.0f * sind(90.0f * (i / 105.0f)), 0.0f);
            HuPrcVSleep();
        }
        Orb7MdlMotWait(mdl, -1.0f);
        orb7KamecBag.effOn = 1;
        Orb7FXPlay(0x449);
        BoardModelMotionShiftSet(mdl, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        HuPrcSleep(9);
        half = BoardModelMotionMaxTimeGet(mdl) * 0.5f;
        for (guard = 0; guard < 300 && BoardModelMotionTimeGet(mdl) < half; guard++) {
            HuPrcVSleep();
        }
        HuPrcSleep(30);
        Orb7WipeOut();
        Orb7PlayersShow(4);
        offset.x = 0.0f;
        offset.y = 100.0f;
        offset.z = 0.0f;
        for (i = 0; i < n && i < 3; i++) {
            sp = list[i];
            Orb7CameraMasuViewSet(sp, &offset, 1);
            BoardCameraMotionWait();
            BoardModelVisibilitySet(mdl, 0);
            Orb7WipeIn();
            /* MBCapsuleLaunchCreate at the space: it cracks open and the orb comes back as the owner's */
            Orb7FXPlay(0x30D);
            Orb7ThrowMasuSet(sp, OrbMasuGet(sp));
            Orb7ThrowMasuExec(sp, OrbMasuGet(sp), owner, FALSE);
            Orb7ThrowMasuWait(FALSE);
            Orb7WipeOut();
        }
        Orb7PlayersShow(-1);
        Orb7CameraMasuViewSet(space, &offset, 1);
        BoardCameraMotionWait();
        Orb7MdlPosSpace(mdl, space, 0.0f, 200.0f, -150.0f);
        BoardModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        BoardModelVisibilitySet(mdl, 1);
        Orb7WipeIn();
        BoardPlayerMotionShiftSet(lander, loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7FXPlay(0x345);
        Orb7SayIns("Good luck setting \x1E\x05Orbs\x1E\x08\nagain! Whee hee hee!", Orb7NameIns(owner), -1); /* 0x1A000F */
    }
    for (i = 1; i <= 90; i++) {
        t = i / 90.0f;
        BoardModelRotSet(mdl, 0.0f, 1080.0f * (t * t), 0.0f);
        HuPrcVSleep();
    }
    Orb7FXPlay(0x342);
    BoardModelPosGet(mdl, &pos);
    Orb7DustHeavyAdd(explode, &pos);
    BoardModelVisibilitySet(mdl, 0);
    HuPrcSleep(90);
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardCameraTargetPlayerSet(lander);
    Orb7CameraMasuViewEnd();
    Orb7ExplodeEffKill(explode);
    orb7KamecBag.mode = 5; /* KameckBukuroKill */
    for (i = 0; i < 5 && orb7KamecBagObj != NULL; i++) {
        HuPrcVSleep();
    }
    Orb7GlowEffKill(glow);
    BoardModelKill(mdl);
    BoardPlayerMotionKill(lander, loseMot);
}

/* ---- Toady (MBCapsuleKokameck, KokameckCapsule*) ----
 * Toady (capsulechar2 0x0C, moves 0x0D-0x10) spins in over the lander, 0x1A0010, takes one of the
 * lander's orbs (a character-space or roadblock orb when there is one; MP7's own fallback list repeats
 * the last orb's id for every slot, kept as is). A space/roadblock orb: 0x1A0012, set for the owner
 * (MBCapsulePlayerPlace) with a dissolve to it, 0x1A0015; any other orb: 0x1A0013 and it is gone,
 * 0x1A0015. No orbs: 0x1A0011. Sound 0x329 with each line. */
static const s32 orb7KokameckMot[4] = { 0x12000D, 0x12000E, 0x12000F, 0x120010 };

static void Orb7Kokameck(s32 lander, s32 owner)
{
    s32 space = GWPlayer[lander].space_curr;
    s32 loseMot = Orb7PlayerMotionCreate(lander, 0xA);
    s32 cand[ORB_HOLD_MAX][2];
    s32 n = 0;
    s32 orb = ORB_NONE;
    s32 last = ORB_NONE;
    s32 target;
    s32 i;
    s32 a;
    s32 t0;
    s32 t1;
    s16 mdl;
    s16 orbMdl = -1;
    ORB7EFF *glow = Orb7GlowEffCreate();
    Vec pos;
    Vec from;
    Vec to;
    Vec offset;
    float t;
    float w;

    mdl = Orb7ModelCreate(0x12000C, orb7KokameckMot, 4);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    Orb7MdlPosSpace(mdl, space, 0.0f, 200.0f, -150.0f);
    BoardModelScaleSet(mdl, 0.0f, 1.0f, 0.0f);
    for (i = 0; i <= 45; i++) {
        t = i / 45.0f;
        w = 1.0f - t;
        BoardModelRotSet(mdl, 0.0f, 720.0f * -(w * w), 0.0f);
        BoardModelScaleSet(mdl, sind(90.0f * t), 1.0f, sind(90.0f * t));
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    Orb7FXPlay(0x329);
    Orb7SayIns("\x1E\x05Toady\x1E\x08 is gonna rock your world!\nI'll take 1 \x1E\x05Orb\x1E\x08, please!\nHar har har!", -1, -1); /* 0x1A0010 */
    for (i = 0; i < ORB_HOLD_MAX; i++) {
        last = OrbGetSlot(lander, i);
        if (last == ORB_NONE) {
            continue;
        }
        if (OrbKindGet(last) == ORB_KIND_SPACE || OrbKindGet(last) == ORB_KIND_ROADBLOCK) {
            cand[n][0] = last;
            cand[n][1] = i;
            n++;
        }
    }
    if (n <= 0) {
        for (i = 0; i < ORB_HOLD_MAX; i++) {
            if (OrbGetSlot(lander, i) != ORB_NONE) {
                cand[n][0] = last; /* MP7: var_r26 = the last orb looked at, for every slot */
                cand[n][1] = i;
                n++;
            }
        }
        if (n > 0 && last == ORB_NONE) {
            for (i = 0; i < n; i++) {
                cand[i][0] = OrbGetSlot(lander, cand[i][1]);
            }
        }
    }
    for (i = 0; n > 0 && i < n * 10; i++) {
        a = BoardRandMod(n);
        t0 = cand[i % n][0];
        t1 = cand[i % n][1];
        cand[i % n][0] = cand[a][0];
        cand[i % n][1] = cand[a][1];
        cand[a][0] = t0;
        cand[a][1] = t1;
    }
    BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    if (n <= 0) {
        Orb7MdlMotWait(mdl, -1.0f);
        BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7FXPlay(0x32A);
        Orb7SayIns("Wait a minute... WAIT A MINUTE...\nYou don't have any \x1E\x05Orbs\x1E\x08!?\nWow. That's pretty sad.", -1, -1); /* 0x1A0011 */
    } else {
        orb = cand[0][0];
        Orb7MdlMotWait(mdl, -1.0f);
        BoardModelMotionShiftSet(mdl, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        OrbRemoveSlot(lander, cand[0][1]);
        /* KokameckCapsule: the orb rises out of the lander up to Toady */
        orbMdl = Orb7MdlCreate(orb);
        BoardPlayerPosGet(lander, &from);
        from.y += 100.0f;
        BoardModelPosGet(mdl, &to);
        to.y += 120.0f;
        for (i = 1; i <= 90; i++) {
            t = i / 90.0f;
            if (orbMdl >= 0) {
                Orb7VecChase(&from, &to, &pos, sind(90.0f * ((t < 0.5f) ? t * 2.0f : 1.0f)));
                BoardModelPosSetV(orbMdl, &pos);
                BoardModelRotSet(orbMdl, 0.0f, 8.0f * i, 0.0f);
            }
            HuPrcVSleep();
        }
        if (OrbKindGet(orb) != ORB_KIND_SPACE && OrbKindGet(orb) != ORB_KIND_ROADBLOCK) {
            BoardModelMotionShiftSet(mdl, 1, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
            Orb7FXPlay(0x329);
            Orb7SayIns("Say good-bye to your\n\x1E\x05\x1F\x01 Orb\x1E\x08!", Orb7OrbNameIns(orb), -1); /* 0x1A0013 */
            BoardPlayerMotionShiftSet(lander, loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            if (orbMdl >= 0) {
                GXColor c = { 255, 255, 255, 255 };
                Vec v = { 0.0f, 2.0f, 0.0f };

                BoardModelPosGet(orbMdl, &pos);
                for (i = 0; i < 12; i++) {
                    Orb7GlowEffAdd(glow, &pos, &v, 30, &c, 50.0f, 0.0f, 0.0f);
                }
                BoardModelVisibilitySet(orbMdl, 0);
            }
            HuPrcSleep(60);
            Orb7FXPlay(0x329);
            Orb7SayIns("An unused Orb is a wasted Orb!\nThat's what Mom used\nto say.", -1, -1); /* 0x1A0015 */
        } else {
            Orb7FXPlay(0x329);
            Orb7SayIns("Now that \x1E\x05\x1F\x01 Orb\x1E\x08\nbelongs to \x1E\x05\x1F\x02\x1E\x08.\nI'll even set it, too!",
                Orb7OrbNameIns(orb), Orb7NameIns(owner)); /* 0x1A0012 */
            target = Orb7PlaceSpaceGet(owner, -1);
            /* MBCapsuleThrowEffCreate: thrown high, a dissolve, then it lands on its new space */
            if (orbMdl >= 0) {
                BoardModelPosGet(orbMdl, &from);
                to = from;
                to.y += 700.0f;
                BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
                for (i = 1; i <= 45; i++) {
                    Orb7VecChase(&from, &to, &pos, sind(90.0f * (i / 45.0f)));
                    BoardModelPosSetV(orbMdl, &pos);
                    HuPrcVSleep();
                }
                BoardModelVisibilitySet(orbMdl, 0);
            }
            HuPrcSleep(45);
            Orb7WipeOut();
            BoardModelVisibilitySet(mdl, 0);
            Orb7PlayersShow(4);
            offset.x = 0.0f;
            offset.y = 100.0f;
            offset.z = 0.0f;
            Orb7CameraMasuViewSet(target, &offset, 1);
            BoardCameraMotionWait();
            Orb7WipeIn();
            BoardSpacePosGet(0, target, &to);
            from = to;
            from.y += 700.0f;
            if (orbMdl >= 0) {
                BoardModelVisibilitySet(orbMdl, 1);
                for (i = 1; i <= 30; i++) {
                    t = i / 30.0f;
                    Orb7VecChase(&from, &to, &pos, t * t);
                    BoardModelPosSetV(orbMdl, &pos);
                    HuPrcVSleep();
                }
                BoardModelVisibilitySet(orbMdl, 0);
            }
            OrbMasuSet(target, orb, owner);
            Orb7FXPlay(0x30D);
            HuPrcSleep(45);
            Orb7WipeOut();
            Orb7PlayersShow(-1);
            Orb7CameraMasuViewSet(space, &offset, 1);
            BoardCameraMotionWait();
            BoardModelVisibilitySet(mdl, 1);
            BoardModelMotionShiftSet(mdl, 4, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
            Orb7WipeIn();
            Orb7FXPlay(0x329);
            Orb7SayIns("An unused Orb is a wasted Orb!\nThat's what Mom used\nto say.", -1, -1); /* 0x1A0015 */
            BoardPlayerMotionShiftSet(lander, loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            HuPrcSleep(75);
        }
    }
    /* up and away */
    BoardModelPosGet(mdl, &from);
    for (i = 1; i <= 60; i++) {
        pos = from;
        pos.y += 500.0f * (1.0f - cosd(90.0f * (i / 60.0f)));
        BoardModelPosSetV(mdl, &pos);
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardCameraTargetPlayerSet(lander);
    Orb7CameraMasuViewEnd();
    if (orbMdl >= 0) {
        Orb7MdlKill(orbMdl);
    }
    BoardModelKill(mdl);
    Orb7GlowEffKill(glow);
    BoardPlayerMotionKill(lander, loseMot);
}

/* MBCapsuleSnowEff: snowflakes (picture 0x39) that fall, sway (amplitude 0.75-0.85, twice the turn of
   a counter that starts anywhere in 0-359) and fade out over their life */
typedef struct {
    s16 mdl;
    s16 num;
    ANIMDATA *anim;
} ORB7SNOWWORK;

static OMOBJ *orb7SnowObj;
static ORB7SNOWWORK orb7SnowWork;
static s32 orb7SnowKill;

static void Orb7SnowEffUpdate(OMOBJ *obj)
{
    ORB7SNOWWORK *work = &orb7SnowWork;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;

    if (BoardIsKill() || orb7SnowKill) {
        if (work->mdl != -1) {
            Hu3DModelKill(work->mdl);
        }
        work->mdl = -1;
        Orb7AnimKill(work->anim);
        work->anim = NULL;
        orb7SnowObj = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (work->num <= 0) {
        Hu3DModelAttrSet(work->mdl, HU3D_ATTR_DISPOFF);
        return;
    }
    Hu3DModelAttrReset(work->mdl, HU3D_ATTR_DISPOFF);
    data = Orb7EffDataGet(work->mdl);
    part = data->part;
    for (i = 0; i < data->num; i++, part++) {
        if (part->active == 0) {
            continue;
        }
        if (++part->mode > 360) {
            part->mode -= 360;
        }
        part->pos.x += part->vel.x * sind(2.0f * part->mode);
        part->pos.y += part->vel.y;
        part->f14 -= part->f18;
        part->color.a = (u8)(255.0f * ((part->f14 > 0.0f) ? part->f14 : 0.0f));
        if (part->f14 < 0.0f) {
            part->active = 0;
            part->scale = 0.0f;
            part->mode = 0;
            work->num--;
        }
    }
}

void Orb7SnowEffCreate(void)
{
    ORB7SNOWWORK *work = &orb7SnowWork;
    ORB7EFFDATA *data;

    orb7SnowKill = 0;
    memset(work, 0, sizeof(*work));
    work->anim = Orb7AnimRead(0x39);
    work->mdl = Orb7EffCreate(work->anim, 0x80);
    if (work->mdl == -1) {
        Orb7AnimKill(work->anim);
        work->anim = NULL;
        return;
    }
    Hu3DModelLayerSet(work->mdl, 5);
    data = Orb7EffDataGet(work->mdl);
    data->blend = 0;
    data->attr = ORB7_EFF_NOTEX;
    orb7SnowObj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7SnowEffUpdate);
}

void Orb7SnowEffAdd(Vec *pos, s32 life)
{
    ORB7SNOWWORK *work = &orb7SnowWork;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;

    if (orb7SnowObj == NULL || work->mdl == -1) {
        return;
    }
    data = Orb7EffDataGet(work->mdl);
    part = data->part;
    for (i = 0; i < data->num; i++, part++) {
        if (part->active == 0) {
            break;
        }
    }
    if (i >= data->num) {
        return;
    }
    part->active = 1;
    part->time = 0;
    part->pos = *pos;
    part->vel.x = 0.5f * (1.5f + 0.2f * Orb7Rand());
    part->vel.z = 1.5f + 0.2f * Orb7Rand();
    part->vel.y = 2.0f * -(1.5f + 0.2f * Orb7Rand());
    part->f14 = 1.0f;
    part->f18 = 1.0f / ((life > 1) ? life : 1);
    part->mode = BoardRandMod(360);
    part->scale = 15.000001f * (1.0f + 0.25f * Orb7Rand());
    part->color.r = part->color.g = part->color.b = part->color.a = 255;
    part->rot.z = 0.0f;
    part->pat = 0;
    work->num++;
}

/* MBCapsuleLoseEff: each orb the player holds pops out of them (a ring 100 round, at 75-90 degrees up,
   65-71.5 fast, gravity 4.9 with 0.98 drag) and fades out over 30 frames */
typedef struct {
    s16 mdl;
    s16 time;
    Vec pos;
    Vec vel;
} ORB7LOSEORB;

static ORB7LOSEORB orb7LoseOrb[6];
static OMOBJ *orb7LoseObj;

static void Orb7LoseEffUpdate(OMOBJ *obj)
{
    ORB7LOSEORB *o;
    s32 i;

    for (i = 0; i < 6; i++) {
        o = &orb7LoseOrb[i];
        if (o->mdl == -1) {
            continue;
        }
        if (BoardIsKill()) {
            o->mdl = -1;
            continue;
        }
        VECAdd(&o->pos, &o->vel, &o->pos);
        o->vel.y -= 4.9000006f;
        o->vel.y *= 0.98f;
        o->time++;
        BoardModelPosSetV(o->mdl, &o->pos);
        BoardModelAlphaSet(o->mdl, (u8)(255.0f - 255.0f * (o->time / 30.0f)));
        if (o->time >= 30) {
            Orb7MdlKill(o->mdl);
            o->mdl = -1;
        }
    }
    for (i = 0; i < 6; i++) {
        if (orb7LoseOrb[i].mdl != -1) {
            return;
        }
    }
    orb7LoseObj = NULL;
    omDelObjEx(boardObjMan, obj);
}

s32 Orb7LoseEffAdd(s32 player, float radius)
{
    ORB7LOSEORB *o;
    Vec base;
    float ang = 360.0f * Orb7Rand();
    float speed;
    float elev;
    s32 max = ORB_HOLD_MAX;
    s32 orb;
    s32 n = 0;
    s32 i;
    s32 k;

    for (i = 0; i < 6; i++) {
        orb7LoseOrb[i].mdl = -1;
    }
    BoardPlayerPosGet(player, &base);
    for (i = 0; i < max; i++) {
        orb = OrbGetSlot(player, i);
        if (orb == ORB_NONE) {
            continue;
        }
        speed = 65.0f * (1.0f + 0.1f * Orb7Rand());
        elev = 75.0f + 15.0f * Orb7Rand();
        ang += 360.0f / max + 10.0f * Orb7Rand();
        for (k = 0; k < 6 && orb7LoseOrb[k].mdl != -1; k++) { }
        if (k >= 6) {
            break;
        }
        o = &orb7LoseOrb[k];
        o->mdl = Orb7MdlCreate(orb);
        if (o->mdl == -1) {
            continue;
        }
        o->time = 0;
        o->pos.x = base.x + radius * sind(ang);
        o->pos.y = base.y;
        o->pos.z = base.z + radius * cosd(ang);
        o->vel.x = speed * (sind(ang) * cosd(elev));
        o->vel.z = speed * (cosd(ang) * cosd(elev));
        o->vel.y = speed * sind(elev);
        BoardModelAttrSet(o->mdl, HU3D_MOTATTR_LOOP);
        BoardModelPosSetV(o->mdl, &o->pos);
        BoardModelLayerSet(o->mdl, 3);
        n++;
    }
    if (n > 0) {
        orb7LoseObj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7LoseEffUpdate);
        if (orb7LoseObj == NULL) {
            for (i = 0; i < 6; i++) {
                if (orb7LoseOrb[i].mdl != -1) {
                    Orb7MdlKill(orb7LoseOrb[i].mdl);
                    orb7LoseOrb[i].mdl = -1;
                }
            }
        }
    }
    return n;
}

void Orb7SnowEffKill(void)
{
    orb7SnowKill = 1;
}

BOOL Orb7LoseEffBusy(void)
{
    return orb7LoseObj != NULL;
}

static void Orb7BlizzardSnow(Vec *base)
{
    Vec pos;
    float f;

    pos.x = base->x + 200.0f * (Orb7Rand() - 0.5f);
    pos.y = base->y + 600.0f * (1.0f + 0.2f * Orb7Rand());
    pos.z = base->z + 200.0f * (Orb7Rand() - 0.5f);
    f = 3.5f + Orb7Rand();
    Orb7SnowEffAdd(&pos, (s32)(60.0f * f));
}

/* ---- Mr. Blizzard (MBCapsuleThrowman) ----
 * Snow falls on the lander for 120 frames (sound 0x44A, a flake every 4th frame from 600-720 up), they
 * look up (0x14, shifted in 3 times as fast) while it keeps snowing, brace (0x1A), the giant snowball
 * (capsulechar2 0x16) drops on them (0x331, heavy dust, move 0xE held at frame 20); every orb they hold
 * pops out of them and fades (MBCapsuleLoseEff) and is lost (0x1A0016); the snowball squashes and
 * melts away over 120 frames. 12-11: snowflakes and the lost orbs as MP7. */
static void Orb7Throwman(s32 lander)
{
    s32 space = GWPlayer[lander].space_curr;
    s32 lookMot = Orb7PlayerMotionCreate(lander, 0x14);
    s32 braceMot = Orb7PlayerMotionCreate(lander, 0x1A);
    s32 crushMot = Orb7PlayerMotionCreate(lander, 0xE);
    s32 loseMot = Orb7PlayerMotionCreate(lander, 0xB);
    s32 se;
    s32 i;
    s32 guard;
    s16 ball;
    s16 id;
    ORB7EFF *explode = Orb7ExplodeEffCreate();
    Vec base;
    Vec pos;
    Vec vel;
    Vec p;
    float t;
    float fade;

    BoardSpacePosGet(0, space, &base);
    Orb7SnowEffCreate();
    se = Orb7FXPlay(0x44A);
    for (i = 0; i < 120; i++) {
        if ((i & 3) == 0) {
            Orb7BlizzardSnow(&base);
        }
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(lander, lookMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    id = BoardModelIDGet(BoardPlayerModelGet(lander));
    if (id >= 0) {
        Hu3DData[id].motShiftWork.speed = 3.0f;
    }
    i = 0;
    guard = 0;
    do {
        HuPrcVSleep();
        i++;
        if ((i & 3) == 0) {
            Orb7BlizzardSnow(&base);
        }
    } while ((BoardModelMotionShiftIDGet(BoardPlayerModelGet(lander)) != -1 || !BoardPlayerMotionEndCheck(lander))
             && ++guard < 600);
    BoardPlayerMotionShiftSet(lander, braceMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    ball = Orb7ModelCreate(0x120016, NULL, 0);
    BoardPlayerPosGet(lander, &pos);
    pos.y += 800.0f;
    BoardModelPosSetV(ball, &pos);
    BoardModelLayerSet(ball, 5);
    vel.x = vel.y = vel.z = 0.0f;
    for (guard = 0; guard < 300; guard++) {
        HuPrcVSleep();
        BoardPlayerPosGet(lander, &p);
        VECAdd(&pos, &vel, &pos);
        vel.y -= 2.4500003f;
        BoardModelPosSetV(ball, &pos);
        if (!(pos.y > p.y)) {
            break;
        }
    }
    pos.y = p.y + 10.0f;
    BoardModelPosSetV(ball, &pos);
    if (se >= 0) {
        HuAudFXStop(se);
    }
    Orb7FXPlay(0x331);
    Orb7DustHeavyAdd(explode, &p);
    omVibrate(lander, 20, 7, 3);
    BoardPlayerMotionStart(lander, crushMot, HU3D_MOTATTR_NONE);
    BoardPlayerMotionSpeedSet(lander, 0.0f);
    BoardPlayerMotionTimeSet(lander, 20.0f);
    Orb7PlayerShockSet(lander);
    if (OrbCount(lander) > 0) {
        Orb7LoseEffAdd(lander, 100.0f);
        OrbRemoveAll(lander);
        for (guard = 0; orb7LoseObj != NULL && guard < 300; guard++) {
            HuPrcVSleep();
        }
        HuPrcSleep(60);
        Orb7SayIns("By my great-uncle's whiskers!\nYou lost all your \x1E\x05Orbs\x1E\x08!\nOh, that's a right shame.", -1, -1); /* 0x1A0016 */
    } else {
        HuPrcSleep(60);
    }
    omVibrate(lander, 120, 4, 4);
    for (i = 0; i < 120; i++) {
        t = i / 120.0f;
        fade = (t < 0.5f) ? 0.0f : 2.0f * (t - 0.5f);
        BoardModelScaleSet(ball, 1.0f + t, 1.0f - t, 1.0f + t);
        BoardModelAlphaSet(ball, (u8)(255.0f * (1.0f - fade)));
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(ball, 0);
    BoardPlayerMotionSpeedSet(lander, 1.0f);
    for (guard = 0; !BoardPlayerMotionEndCheck(lander) && guard < 300; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(lander, loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(60);
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (guard = 0; Orb7ExplodeEffAnimGet(explode) > 0 && guard < 300; guard++) {
        HuPrcVSleep();
    }
    Orb7ExplodeEffKill(explode);
    orb7SnowKill = 1;
    BoardModelKill(ball);
    BoardPlayerMotionKill(lander, lookMot);
    BoardPlayerMotionKill(lander, braceMot);
    BoardPlayerMotionKill(lander, crushMot);
    BoardPlayerMotionKill(lander, loseMot);
}

/* ---- Pink Boo (MBCapsuleTeresa, TeresaModel*) ----
 * Pink Boo (capsulechar2 0x1D, moves 0x1E-0x20, scale 2, layer 4) is drawn see-through: MP7 TeresaMatHook
 * copies the screen behind her (half size) and blends her lit texture over it by her TP level. She fades
 * in spinning behind the lander (who flinches, common 0x14), they turn round and hop (move 4), 0x1A001F;
 * with no Star 0x1A0020 and coins = ((turn-1)/10+1)*10 + rand 10 (max 50, max what they have). She swoops
 * to the lander's head (their own moves mariomot 0x1C, then mariomot 0x1A -> mario 0x3C) and up and down
 * three more times (common 0xB knocked down on the last), takes the Star or the coins and goes. Dissolve to
 * the owner (with someone else on that space the two stand -65 / +65 apart): 0x1A0021 + the Star, 0x1A0022 +
 * coins, or 0x1A0023 (nothing), then 0x1A0024 / 0x1A0025; back to the lander, who sulks (0xD with the Star,
 * 0xA with coins). Sound 0x31B (0x31C for nothing). 12-11: as MP7. */
static const s32 orb7TeresaMot[3] = { 0x12001E, 0x12001F, 0x120020 };
static const s32 orb7TeresaCommonMot[4] = { 0x14, 0x19, 0xB, 0xD };
static const s32 orb7TeresaPlayerMot[3] = { 0xB0001C, 0xB0001A, 0xAA003C };
static const float orb7TeresaHeight[15] = {
    200.0f, 200.0f, 170.0f, 200.0f, 200.0f, 170.0f, 200.0f, 100.0f, 180.0f, 100.0f, 200.0f, 150.0f, 125.0f, 135.0f, 135.0f,
};

typedef struct {
    void *buf;
    u32 size;
    float tp;
    s32 copied;
    u16 srcW;
    u16 srcH;
    u16 w;
    u16 h;
    s16 id;
    OMOBJ *obj;
} ORB7TERESAWORK;

static ORB7TERESAWORK *orb7TeresaWork;

/* TeresaMatHook: the screen as it is before her first material (once a frame), then stage 0 = her texture
   lit, stage 1 = the screen copy where she is, mixed toward stage 0 by the TP level */
static void Orb7TeresaMatHook(HU3DDRAWOBJ *drawObj, HSFMATERIAL *matP)
{
    ORB7TERESAWORK *w = orb7TeresaWork;
    Mtx44 proj;
    Mtx inv;
    Mtx model;
    Mtx mtx;
    GXTexObj tex;
    GXColor c;
    float fov;

    if (w == NULL || BoardIsKill() || matP->attrNum != 1) {
        /* MP7 leaves whatever was set; here the engine's own setup */
        if (matP->attrNum == 0) {
            Hu3DTevStageNoTexSet(drawObj, matP);
        }
        else {
            Hu3DTevStageTexSet(drawObj, matP);
        }
        return;
    }
    if (w->copied == 0) {
        GXDrawDone();
        GXSetTexCopySrc(0, 0, w->srcW, w->srcH);
        GXSetTexCopyDst(w->w, w->h, GX_TF_RGB565, GX_TRUE);
        GXCopyTex(w->buf, GX_FALSE);
        GXPixModeSync();
        w->copied = 1;
    }
    GXSetNumTexGens(2);
    GXSetNumTevStages(2);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    Hu3DMatLightSet(drawObj->model, 0, matP->hiliteScale);
    fov = Hu3DCamera[Hu3DCameraNo].fov;
    if (fov <= 0.0f) {
        fov = 30.0f;
    }
    C_MTXLightPerspective(proj, fov, 1.2f, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXInverse(Hu3DCameraMtx, inv);
    PSMTXConcat(inv, drawObj->matrix, model);
    PSMTXConcat(proj, Hu3DCameraMtx, mtx);
    PSMTXConcat(mtx, model, mtx);
    GXLoadTexMtxImm(mtx, GX_TEXMTX1, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    c.r = c.g = c.b = 0xFF;
    c.a = (u8)w->tp;
    GXSetTevColor(GX_TEVREG2, c);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
    GXSetTevKAlphaSel(GX_TEVSTAGE1, GX_TEV_KASEL_1);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_TEXC, GX_CC_CPREV, GX_CC_A2, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXInitTexObj(&tex, w->buf, w->w, w->h, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&tex, GX_TEXMAP1);
}

/* TeresaModelFbCopySet: a new screen copy every frame */
static void Orb7TeresaFbCopyUpdate(OMOBJ *obj)
{
    ORB7TERESAWORK *w = orb7TeresaWork;

    if (BoardIsKill() || w == NULL) {
        if (w != NULL) {
            /* the board is going away mid-scene: free the copy now, the models go with the board */
            orb7TeresaWork = NULL;
            GXDrawDone();
            HuMemDirectFree(w->buf);
            HuMemDirectFree(w);
        }
        omDelObjEx(boardObjMan, obj);
        return;
    }
    orb7TeresaWork->copied = 0;
}

static void Orb7TeresaTPLvlSet(float tp)
{
    if (orb7TeresaWork != NULL) {
        if (tp < 0.0f) {
            tp = 0.0f;
        }
        if (tp > 255.0f) {
            tp = 255.0f;
        }
        orb7TeresaWork->tp = tp;
    }
}

/* TeresaModelCreate: hook on every material; without memory for the screen copy she is drawn plain */
static void Orb7TeresaModelCreate(s16 mdl)
{
    s16 id = BoardModelIDGet(mdl);
    ORB7TERESAWORK *w;

    if (id < 0 || orb7TeresaWork != NULL) {
        return;
    }
    w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7TERESAWORK), HU_MEMNUM_OVL);
    if (w == NULL) {
        return;
    }
    memset(w, 0, sizeof(ORB7TERESAWORK));
    w->tp = 255.0f;
    w->srcW = 640;
    w->srcH = 480;
    w->w = 320;
    w->h = 240;
    w->id = id;
    w->size = GXGetTexBufferSize(w->w, w->h, GX_TF_RGB565, GX_FALSE, 0);
    w->buf = HuMemDirectMallocNum(HEAP_MODEL, w->size, HU_MEMNUM_OVL);
    if (w->buf == NULL) {
        OSReport("orb7 teresa: no memory for the screen copy, plain look\n");
        HuMemDirectFree(w);
        return;
    }
    memset(w->buf, 0, w->size);
    DCFlushRange(w->buf, w->size);
    orb7TeresaWork = w;
    Orb7MetalMatFlagSet(&Hu3DData[id], TRUE);
    Hu3DModelMatHookSet(id, Orb7TeresaMatHook);
    w->obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7TeresaFbCopyUpdate);
}

static void Orb7TeresaModelKill(void)
{
    ORB7TERESAWORK *w = orb7TeresaWork;

    if (w == NULL) {
        return;
    }
    if (Hu3DMatHookTbl[w->id] == Orb7TeresaMatHook) {
        Hu3DModelMatHookSet(w->id, NULL);
        Orb7MetalMatFlagSet(&Hu3DData[w->id], FALSE);
    }
    if (w->obj != NULL) {
        omDelObjEx(boardObjMan, w->obj);
    }
    orb7TeresaWork = NULL;
    GXDrawDone();
    HuMemDirectFree(w->buf);
    HuMemDirectFree(w);
}

/* her see-through level and spin together (fade in: sin, out: cos) */
static void Orb7TeresaSpin(s16 mdl, BOOL in)
{
    s32 i;
    s32 time = in ? 60 : 90;
    float s;

    for (i = 1; i <= time; i++) {
        s = in ? sind(90.0f * ((float)i / time)) : cosd(90.0f * ((float)i / time));
        Orb7TeresaTPLvlSet(255.0f * s);
        BoardModelAlphaSet(mdl, (orb7TeresaWork != NULL) ? 255 : (u8)(255.0f * s));
        BoardModelRotSet(mdl, 0.0f, 720.0f * s, 0.0f);
        HuPrcVSleep();
    }
}

static void Orb7TeresaMove(s16 mdl, Vec *from, Vec *to, s32 time, BOOL fadeIn)
{
    Vec p;
    s32 i;
    float t;
    float tp;

    for (i = 1; i <= time; i++) {
        t = (float)i / time;
        Orb7VecChase(from, to, &p, sind(90.0f * t));
        BoardModelPosSetV(mdl, &p);
        tp = 127.0f + 127.0f * (fadeIn ? sind(90.0f * t) : cosd(90.0f * t));
        Orb7TeresaTPLvlSet(tp);
        BoardModelAlphaSet(mdl, (orb7TeresaWork != NULL) ? 255 : (u8)tp);
        HuPrcVSleep();
    }
}

/* MBCapsulePlayerMotionSet(player, 0, first, next, 0, LOOP, 1, 1): shift to 'first', then to 'next' looped
   when it ends (MBCapsulePlayerMotionUpdate) */
static s32 orb7PlayerMotNext[4];
static s32 orb7PlayerMotTime[4];
static OMOBJ *orb7PlayerMotObj;

static void Orb7PlayerMotNextUpdate(OMOBJ *obj)
{
    s32 i;
    s32 left = 0;

    for (i = 0; i < 4; i++) {
        if (orb7PlayerMotTime[i] == 0) {
            continue;
        }
        if (BoardIsKill() || orb7PlayerMotTime[i]++ > 600) {
            orb7PlayerMotTime[i] = 0;
            continue;
        }
        if (orb7PlayerMotTime[i] > 8 && BoardModelMotionShiftIDGet(BoardPlayerModelGet(i)) == -1
            && BoardPlayerMotionEndCheck(i)) {
            BoardPlayerMotionShiftSet(i, orb7PlayerMotNext[i], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            orb7PlayerMotTime[i] = 0;
            continue;
        }
        left++;
    }
    if (left == 0) {
        orb7PlayerMotObj = NULL;
        omDelObjEx(boardObjMan, obj);
    }
}

static void Orb7PlayerMotionThen(s32 player, s32 first, s32 next)
{
    BoardPlayerMotionShiftSet(player, first, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    orb7PlayerMotNext[player] = next;
    orb7PlayerMotTime[player] = 1;
    if (orb7PlayerMotObj == NULL) {
        orb7PlayerMotObj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7PlayerMotNextUpdate);
    }
}

static void Orb7PlayerMotionThenStop(s32 player)
{
    orb7PlayerMotTime[player] = 0;
}

/* MBCapsulePlayerPosSet with an offset: the player stands 'dx' to the side of their space */
static void Orb7PlayerSpaceOffset(s32 player, float dx)
{
    Vec pos;

    BoardSpacePosGet(0, GWPlayer[player].space_curr, &pos);
    pos.x += dx;
    BoardPlayerPosSetV(player, &pos);
}

/* MBPlayerOtherGet: someone else on the player's space, or -1 */
static s32 Orb7PlayerOtherGet(s32 player)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != player && GWPlayer[i].space_curr == GWPlayer[player].space_curr) {
            return i;
        }
    }
    return -1;
}

static void Orb7Teresa(s32 lander, s32 owner)
{
    s32 common[4];
    s32 mot[3];
    s32 chr = GWPlayer[lander].character;
    s32 coins = 0;
    BOOL star = FALSE;
    s32 other;
    s32 i;
    s32 round;
    s16 mdl;
    Vec mdlPos;
    Vec mid;
    Vec high;
    Vec p;
    Vec ownerPos;
    Vec otherPos;
    float t;

    for (i = 0; i < 4; i++) {
        common[i] = Orb7PlayerMotionCreate(lander, orb7TeresaCommonMot[i]);
        HuPrcVSleep();
    }
    for (i = 0; i < 3; i++) {
        mot[i] = Orb7Mp7PlayerMotionCreate(lander, orb7TeresaPlayerMot[i]);
        HuPrcVSleep();
    }
    mdl = Orb7ModelCreate(0x12001D, orb7TeresaMot, 3);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelScaleSet(mdl, 2.0f, 2.0f, 2.0f);
    BoardModelVisibilitySet(mdl, 0);
    Orb7TeresaModelCreate(mdl);
    BoardModelLayerSet(mdl, 4);
    Orb7PlayerRotate(lander, 0.0f, 15);
    BoardPlayerMotionShiftSet(lander, common[0], 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(60);
    BoardPlayerPosGet(lander, &mdlPos);
    mdlPos.y += 200.0f;
    mdlPos.z -= 150.0f;
    BoardModelPosSetV(mdl, &mdlPos);
    BoardModelAlphaSet(mdl, (orb7TeresaWork != NULL) ? 255 : 0);
    BoardModelVisibilitySet(mdl, 1);
    Orb7TeresaSpin(mdl, TRUE);
    Orb7PlayerRotate(lander, 180.0f, 15);
    Orb7PlayerMotionThen(lander, 4, 1);
    Orb7FXPlay(0x31B);
    Orb7SayIns("Whooooo! I'm here to take a\n\x1E\x07Star\x1E\x08 from yooooou.", -1, -1); /* 0x1A001F */
    if (GWStarsGet(lander) <= 0) {
        Orb7SayIns("Whoo... Ooo? You have no \x1E\x05Stars\x1E\x08?\nThen I'll take your \x1E\x07" "coins\x1E\x08!\nWhooooooooo!", -1, -1); /* 0x1A0020 */
        coins = ((GWSystem.turn - 1) / 10 + 1) * 10 + BoardRandMod(10);
        if (coins > 50) {
            coins = 50;
        }
        if (coins > BoardPlayerCoinsGet(lander)) {
            coins = BoardPlayerCoinsGet(lander);
        }
    }
    Orb7PlayerMotionThenStop(lander);
    BoardModelPosGet(mdl, &mdlPos);
    BoardPlayerPosGet(lander, &mid);
    mid.y += orb7TeresaHeight[(chr >= 0 && chr < 15) ? chr : 0];
    BoardPlayerPosGet(lander, &high);
    high.y += 300.0f;
    Orb7FXPlay(0x31B);
    BoardPlayerMotionShiftSet(lander, mot[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 1; i <= 60; i++) {
        t = i / 60.0f;
        Orb7VecChase(&mdlPos, &mid, &p, sind(90.0f * t));
        BoardModelPosSetV(mdl, &p);
        Orb7TeresaTPLvlSet(127.0f + 127.0f * cosd(90.0f * t));
        if (orb7TeresaWork == NULL) {
            BoardModelAlphaSet(mdl, (u8)(127.0f + 127.0f * cosd(90.0f * t)));
        }
        if (t <= 0.5f) {
            BoardPlayerRotSet(lander, 0.0f, 180.0f - 360.0f * t, 0.0f);
            if ((i + 1) / 60.0f > 0.5f) {
                omVibrate(lander, 72, 4, 4);
                Orb7PlayerMotionThen(lander, mot[1], mot[2]);
            }
        }
        HuPrcVSleep();
    }
    HuPrcSleep(45);
    for (round = 0; round < 3; round++) {
        BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7TeresaMove(mdl, &mid, &high, 30, TRUE);
        Orb7PlayerMotionThen(lander, mot[1], (round < 2) ? mot[2] : common[2]);
        omVibrate(lander, 72, 4, 4);
        Orb7FXPlay(0x31B);
        BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7TeresaMove(mdl, &high, &mid, 30, FALSE);
        HuPrcSleep(45);
    }
    if (GWStarsGet(lander) > 0) {
        BoardPlayerPosGet(lander, &p);
        p.y += 250.0f;
        BoardPlayerStarsAdd(lander, -1);
        star = TRUE;
    }
    else if (coins > 0) {
        Orb7CoinsChg(lander, -coins);
    }
    BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb7TeresaMove(mdl, &mid, &high, 30, TRUE);
    Orb7TeresaSpin(mdl, FALSE);
    BoardModelVisibilitySet(mdl, 0);
    Orb7WipeOut();
    Orb7PlayerMotionThenStop(lander);
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    for (i = 0; i < 4; i++) {
        BoardModelVisibilitySet(BoardPlayerModelGet(i), 0);
    }
    other = Orb7PlayerOtherGet(owner);
    BoardPlayerPosGet(owner, &ownerPos);
    Orb7PlayerSpaceOffset(owner, (other < 0) ? 0.0f : -65.0f);
    BoardModelVisibilitySet(BoardPlayerModelGet(owner), 1);
    if (other >= 0) {
        BoardPlayerPosGet(other, &otherPos);
        Orb7PlayerSpaceOffset(other, 65.0f);
        BoardModelVisibilitySet(BoardPlayerModelGet(other), 1);
    }
    Orb7CameraPlayerSnap(owner);
    Orb7WipeIn();
    Orb7MdlPosSpace(mdl, GWPlayer[owner].space_curr, 0.0f, 200.0f, -150.0f);
    BoardModelAlphaSet(mdl, (orb7TeresaWork != NULL) ? 255 : 0);
    BoardModelVisibilitySet(mdl, 1);
    Orb7TeresaSpin(mdl, TRUE);
    if (star) {
        Orb7FXPlay(0x31B);
        Orb7SayIns("Whoooooo! I stole a \x1E\x07Star\x1E\x08\nfor yoooooooou.", -1, -1); /* 0x1A0021 */
        BoardModelPosGet(mdl, &p);
        BoardAudSeqPause(0, 1, 1000);
        BoardStarGive(owner, &p);
        BoardAudSeqPause(0, 0, 1000);
    }
    else if (coins > 0) {
        Orb7FXPlay(0x31B);
        Orb7SayIns(coins == 1 ? "Whooooo! I stole \x1E\x05\x1F\x01 coin\x1E\x08\nfor yoooooooou."
                              : "Whooooo! I stole \x1E\x05\x1F\x01 coins\x1E\x08\nfor yoooooooou.",
            Orb7NumIns(0, coins), -1); /* 0x1A0022 */
        Orb7CoinsChg(owner, coins);
        Orb7PlayerWinPlay(owner);
    }
    else {
        Orb7FXPlay(0x31C);
        Orb7SayIns("Whooooo! I found no \x1E\x07Stars\x1E\x08\nor \x1E\x05" "coins\x1E\x08, so you get nothing!", -1, -1); /* 0x1A0023 */
        Orb7PlayerLosePlay(owner);
    }
    Orb7SayIns(star ? "I'll get more \x1E\x07Stars\x1E\x08 later.\nWhoooooo!"
                    : "Next, I'll get a \x1E\x07Star\x1E\x08 for you!\nWhoooo!", -1, -1); /* 0x1A0024 / 0x1A0025 */
    Orb7TeresaSpin(mdl, FALSE);
    BoardModelVisibilitySet(mdl, 0);
    Orb7TeresaModelKill();
    Orb7WipeOut();
    BoardPlayerMotionShiftSet(owner, 1, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    BoardPlayerPosSetV(owner, &ownerPos);
    if (other >= 0) {
        BoardPlayerPosSetV(other, &otherPos);
    }
    Orb7PlayersShow(-1);
    Orb7CameraPlayerSnap(lander);
    Orb7WipeIn();
    if (star) {
        BoardPlayerMotionShiftSet(lander, common[3], 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        Orb7PlayerShiftWait(lander);
        for (i = 0; i < 300 && !BoardPlayerMotionEndCheck(lander); i++) {
            HuPrcVSleep();
        }
        HuPrcSleep(15);
        BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7PlayerShiftWait(lander);
    }
    else if (coins > 0) {
        Orb7PlayerMotionThen(lander, common[2], 1);
        HuPrcSleep(75);
    }
    Orb7PlayerMotionThenStop(lander);
    BoardModelKill(mdl);
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    for (i = 0; i < 4; i++) {
        BoardPlayerMotionKill(lander, common[i]);
    }
    for (i = 0; i < 3; i++) {
        BoardPlayerMotionKill(lander, mot[i]);
    }
}

/* MBMasuWalkEndEvent for a rival's character space: runs the orb's MP7 scene. FALSE = not one of these */
BOOL Orb7MasuExec(s32 lander, s32 owner, s32 orb)
{
    if (lander < 0 || lander > 3 || owner < 0 || owner > 3) {
        return FALSE;
    }
    switch (orb) {
        case ORB_HAMMER_BRO:
            Orb7HammerBro(lander, owner);
            break;
        case ORB_PIRANHA_PLANT:
            Orb7Pakkun(lander, owner);
            break;
        case ORB_SPEAR_GUY:
            Orb7Yariho(lander, owner);
            break;
        case ORB_KAMEK:
            Orb7Kamec(lander, owner);
            break;
        case ORB_TOADY:
            Orb7Kokameck(lander, owner);
            break;
        case ORB_MR_BLIZZARD:
            Orb7Throwman(lander);
            break;
        case ORB_PINK_BOO:
            Orb7Teresa(lander, owner);
            break;
        case ORB_BANDIT:
            /* MP7 w05dll fn_1_1E3B8: Windmillville plays it (OrbBoardOrbHookSet) */
            if (orbBoardOrbHook == NULL || orbBoardOrbHook(lander, ORB_BANDIT, 1 + owner, -1) <= 0) {
                return FALSE;
            }
            break;
        default:
            return FALSE;
    }
    BoardPlayerIdleSet(lander);
    return TRUE;
}

/* =====================================================================================================
 * ---- roadblock orbs (captrap.c): Spiny, Zap, Tweester, Thwomp, Warp Pipe, Bob-omb
 * They fire on a rival walking past (MBCapsuleTrapCall) and are used up. Rules as MP7: Spiny takes
 * 5 + 5 coins (lost, nobody gets them), Zap takes 3 coins on every space still walked this move,
 * Tweester blows the walker to another space (MBCapsulePlace), Thwomp flattens them and ends the move,
 * Warp Pipe sends them back to where the turn began, Bob-omb blasts them back to Start. Models are
 * capsule.bin 0x40-0x4F as MP7.
 * ===================================================================================================== */

/* the walker leaves for another space and walks on from there */
static void Orb7PlayerSpaceSet(s32 player, s32 space)
{
    Vec pos;

    BoardSpacePosGet(0, space, &pos);
    BoardPlayerPosSetV(player, &pos);
    GWPlayer[player].space_curr = space;
    Orb7CameraPlayerSnap(player);
}

static void Orb7TrapRise(s16 mdl, s32 time, BOOL in, float size)
{
    s32 i;
    float s;

    for (i = 1; i <= time; i++) {
        s = size * (in ? sind(90.0f * ((float)i / time)) : cosd(90.0f * ((float)i / time)));
        BoardModelScaleSet(mdl, s, s, s);
        HuPrcVSleep();
    }
}

/* MBCapsuleTogezo / TogezoObjUpdate: the Spiny spins in 250 above the space growing (19 frames), drops
   to 100 above it (15), and as it comes down onto the space (21) the walker is hit twice (sparks, a
   ring, 5 coins each) and bounced up and back down spinning (45 frames each, the lose move from frame
   27 of the second); the Spiny spins (30) and shrinks away (30). 12-11: as MP7. */
typedef struct {
    s16 mdl;
    s16 space;
    s32 state;
    s32 time;
} ORB7TOGEZO;

static ORB7TOGEZO orb7Togezo;

static void Orb7TogezoObjUpdate(OMOBJ *obj)
{
    ORB7TOGEZO *w = &orb7Togezo;
    Vec base;
    Vec a;
    Vec b;
    Vec p;
    float t;
    float s;

    if (BoardIsKill() || w->state >= 6) {
        if (!BoardIsKill() && w->mdl != -1) {
            BoardModelKill(w->mdl);
        }
        w->mdl = -1;
        w->state = 6;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    BoardSpacePosGet(0, w->space, &base);
    switch (w->state) {
        case 1:
            t = ++w->time / 19.0f;
            s = sind(90.0f * t);
            p = base;
            p.y += 250.0f;
            BoardModelPosSetV(w->mdl, &p);
            BoardModelRotSet(w->mdl, 0.0f, 720.0f * sind(90.0f * t), 0.0f);
            BoardModelScaleSet(w->mdl, s, s, s);
            BoardModelVisibilitySet(w->mdl, 1);
            break;
        case 2:
            t = ++w->time / 15.0f;
            a = base;
            a.y += 100.0f;
            b = base;
            b.y += 250.0f;
            Orb7VecChase(&a, &b, &p, cosd(90.0f * t));
            BoardModelPosSetV(w->mdl, &p);
            BoardModelRotSet(w->mdl, 60.0f * sind(90.0f * t), 0.0f, 0.0f);
            break;
        case 3:
            t = ++w->time / 21.0f;
            a = base;
            a.y += 100.0f;
            Orb7VecChase(&a, &base, &p, sind(90.0f * t));
            BoardModelPosSetV(w->mdl, &p);
            s = cosd(90.0f * t);
            BoardModelRotSet(w->mdl, 60.0f * s, 0.0f, 60.0f * sind(720.0f * t) * s);
            break;
        case 4:
            t = ++w->time / 30.0f;
            BoardModelPosSetV(w->mdl, &base);
            BoardModelRotSet(w->mdl, 0.0f, 720.0f * (t * t), 0.0f);
            break;
        case 5:
            t = ++w->time / 30.0f;
            s = cosd(90.0f * t);
            BoardModelPosSetV(w->mdl, &base);
            BoardModelRotSet(w->mdl, 0.0f, 720.0f * t, 0.0f);
            BoardModelScaleSet(w->mdl, s, s, s);
            break;
        default:
            return;
    }
    if (t >= 1.0f) {
        w->time = 0;
        w->state++;
    }
}

static void Orb7TogezoHit(s32 player, ORB7EFF *glow, ORB7EFF *ring)
{
    Vec p;
    Vec rot;
    Vec sc;
    GXColor col = { 0xFF, 0xFF, 0x7F, 0xFF };
    s32 take;

    BoardPlayerPosGet(player, &p);
    p.y += 100.0f;
    rot.x = 360.0f * Orb7Rand();
    rot.y = 360.0f * Orb7Rand();
    rot.z = 0.0f;
    Orb7CoinGlowEffAdd(glow, &p, &rot);
    sc.x = 0.5f;
    sc.y = 3.0f;
    sc.z = 100.0f * (1.0f + 0.25f * Orb7Rand());
    Orb7RingEffAdd(ring, &p, &rot, &sc, 1, 30, 2, &col);
    omVibrate(player, 20, 7, 3);
    take = BoardPlayerCoinsGet(player) > 5 ? 5 : BoardPlayerCoinsGet(player);
    for (; take > 0; take--) {
        BoardPlayerCoinsAdd(player, -1);
    }
    HuAudFXPlay(14);
}

static void Orb7Togezo(s32 player, s32 space)
{
    s32 loseMot = Orb7PlayerMotionCreate(player, 0xB);
    s32 i;
    s32 guard;
    ORB7EFF *glow = Orb7GlowEffCreate2();
    ORB7EFF *ring = Orb7RingEffCreate();
    Vec base;
    Vec up;
    Vec p;
    Vec rot;
    float t;

    if (glow != NULL && glow != (ORB7EFF *)-1) {
        Orb7GlowEffAnimSet2(glow, 0x3A, 1, 1);
    }
    memset(&orb7Togezo, 0, sizeof(orb7Togezo));
    orb7Togezo.space = space;
    orb7Togezo.mdl = Orb7ModelCreate(0xF0040, NULL, 0);
    if (orb7Togezo.mdl != -1) {
        BoardModelLayerSet(orb7Togezo.mdl, 3);
        BoardModelVisibilitySet(orb7Togezo.mdl, 0);
        orb7Togezo.state = 1;
        if (omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7TogezoObjUpdate) == NULL) {
            BoardModelKill(orb7Togezo.mdl);
            orb7Togezo.mdl = -1;
            orb7Togezo.state = 6;
        }
    }
    else {
        orb7Togezo.state = 6;
    }
    for (guard = 0; orb7Togezo.state < 3 && guard < 120; guard++) {
        HuPrcVSleep();
    }
    BoardSpacePosGet(0, space, &base);
    up = base;
    up.y += 50.0f;
    /* hit 1: bounced up */
    Orb7TogezoHit(player, glow, ring);
    BoardPlayerMotionStart(player, 4, 0);
    BoardPlayerMotionSpeedSet(player, 0.5f);
    BoardPlayerRotGet(player, &rot);
    for (i = 0; i <= 45; i++) {
        t = i / 45.0f;
        Orb7VecChase(&base, &up, &p, t);
        p.y += 250.0f * sind(180.0f * t);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSet(player, 0.0f, rot.y + 360.0f * sind(90.0f * t), 0.0f);
        HuPrcVSleep();
    }
    /* hit 2: and back down */
    Orb7TogezoHit(player, glow, ring);
    BoardPlayerMotionSpeedSet(player, 1.0f);
    BoardPlayerMotionStart(player, 4, 0);
    BoardPlayerRotGet(player, &rot);
    for (i = 0; i <= 45; i++) {
        t = i / 45.0f;
        Orb7VecChase(&up, &base, &p, t);
        p.y += 250.0f * sind(180.0f * t);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSet(player, 0.0f, rot.y * cosd(90.0f * t) - 360.0f * sind(90.0f * t), 0.0f);
        if (i == 27) {
            BoardPlayerMotionShiftSet(player, loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &base);
    BoardPlayerPosGet(player, &p);
    p.y += 250.0f;
    BoardCoinChgCreate(&p, -10);
    HuAudFXPlay(840);
    HuPrcSleep(30);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(12);
    for (guard = 0; orb7Togezo.state < 6 && guard < 120; guard++) {
        HuPrcVSleep();
    }
    Orb7GlowEffKill(glow);
    Orb7RingEffKill(ring);
    BoardPlayerMotionKill(player, loseMot);
}

/* ---- Zap electrified look (MP7 player.c MBPlayerBiriQSet / PlayerBiriQObjUpdate / PlayerBiriQEffect*,
 * modeleff.c ModelBiriQMatHook) ----
 * While zapped the walker's materials get one or two extra TEV stages (BiriQMatTbl): mode 1 adds white,
 * 2 takes white away, 3 blends toward the inverted colour, by the TP level. Each shock flashes 1/3/2/3
 * (two frames each) at full strength for 24 frames (20 at the start), then it flickers the same way at
 * 0.1 with 20 blue sparks (MP7 board.bin 0x82, orb.bin 0x76) on random points of the body, 18 toward the
 * camera. It ends at the end of the move, or when a shock finds no coins left. */
#define ORB7_FILE_BIRIQ_SPARK 0x76 /* MP7 board.bin 0x82 */
#define ORB7_BIRIQ_SPARKS 20

typedef struct {
    s16 id;
    s16 player;
    s16 t;
    s16 dur;
    u8 flash;     /* 0x20: a new flash wanted */
    u8 flashDone; /* 0x40 */
    u8 ending;    /* 0x10 */
    u8 kill;      /* 0x80 */
    s32 mode;
    float tp;
    GXColor color;
    HSFDATA *hsf;
    s16 sparkMdl;
    s16 sparkObj;
    ANIMDATA *sparkAnim;
    s16 sparkMdl2; /* v17z316 MP6 BiriQEffect2: board.bin 0x6C, a white copy of the sparks (alpha x 1.2) */
    ANIMDATA *sparkAnim2;
    s16 sparkVtx[ORB7_BIRIQ_SPARKS];
    s16 sparkTime[ORB7_BIRIQ_SPARKS];
    s16 sparkLife[ORB7_BIRIQ_SPARKS];
    float sparkMax[ORB7_BIRIQ_SPARKS];
} ORB7BIRIQLOOK;

static ORB7BIRIQLOOK *orb7BiriQLook[4];
static OMOBJ *orb7BiriQLookObj[4];
static const u8 orb7BiriQMatNum[4] = { 2, 1, 1, 2 };
/* per mode, per stage: colour op, out, a, b, c, d; alpha op, out, a, b, c, d (BiriQMatTbl) */
static const u8 orb7BiriQMatTbl[4][2][12] = {
    { { 0, 1, 0xF, 0xF, 0xF, 0xE, 0, 1, 7, 7, 7, 6 }, { 0, 0, 0, 2, 3, 0xF, 0, 0, 7, 7, 7, 0 } },
    { { 0, 0, 0xE, 0xF, 0xF, 0, 0, 0, 7, 7, 7, 0 }, { 0, 0, 0xF, 0xF, 0xF, 0, 0, 0, 7, 7, 7, 0 } },
    { { 1, 0, 0xE, 0xF, 0xF, 0, 0, 0, 7, 7, 7, 0 }, { 0, 0, 0xF, 0xF, 0xF, 0, 0, 0, 7, 7, 7, 0 } },
    { { 1, 1, 0, 0xF, 0xF, 0xC, 0, 1, 7, 7, 7, 6 }, { 0, 0, 0, 2, 3, 0xF, 0, 0, 7, 7, 7, 0 } },
};
static const u8 orb7BiriQFlashTbl[4] = { 1, 3, 2, 3 };

static void Orb7BiriQMatHook(HU3DDRAWOBJ *drawObj, HSFMATERIAL *matP)
{
    ORB7BIRIQLOOK *b = NULL;
    GXColor k;
    s32 stage;
    s32 i;
    const u8 *e;

    for (i = 0; i < 4; i++) {
        if (orb7BiriQLook[i] != NULL && drawObj->model == &Hu3DData[orb7BiriQLook[i]->id]) {
            b = orb7BiriQLook[i];
        }
    }
    if (matP->attrNum == 0) {
        Hu3DTevStageNoTexSet(drawObj, matP);
    }
    else {
        Hu3DTevStageTexSet(drawObj, matP);
    }
    if (b == NULL || b->tp <= 0.01f || b->mode < 0 || b->mode > 3) {
        return;
    }
    stage = Hu3DTevStageNum;
    GXSetNumTevStages(stage + orb7BiriQMatNum[b->mode]);
    k = b->color;
    if (b->mode == 1 || b->mode == 2) {
        k.r = b->color.r * b->tp;
        k.g = b->color.g * b->tp;
        k.b = b->color.b * b->tp;
    }
    k.a = 255.0f * b->tp;
    GXSetTevKColor(GX_KCOLOR3, k);
    GXSetTevKColorSel(stage, GX_TEV_KCSEL_K3);
    GXSetTevKAlphaSel(stage, GX_TEV_KASEL_K3_A);
    for (i = 0; i < orb7BiriQMatNum[b->mode]; i++, stage++) {
        e = orb7BiriQMatTbl[b->mode][i];
        GXSetTevOrder(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        GXSetTevColorOp(stage, e[0], GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, e[1]);
        GXSetTevColorIn(stage, e[2], e[3], e[4], e[5]);
        GXSetTevAlphaOp(stage, e[6], GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, e[7]);
        GXSetTevAlphaIn(stage, e[8], e[9], e[10], e[11]);
    }
}

/* PlayerBiriQEffectCreate: the sparks on the mesh object with the most points (EffectRadiusGet) */
static void Orb7BiriQSparkCreate(ORB7BIRIQLOOK *b)
{
    HSFDATA *hsf = Hu3DData[b->id].hsf;
    s32 most = 0;
    s32 i;

    b->sparkMdl = -1;
    b->sparkObj = -1;
    b->sparkMdl2 = -1;
    b->sparkAnim2 = NULL;
    if (hsf == NULL || (!Orb6On() && !Orb7FileHas(ORB7_FILE_BIRIQ_SPARK))) {
        return;
    }
    for (i = 0; i < hsf->objectNum; i++) {
        HSFOBJECT *o = &hsf->object[i];

        if (o->type == HSF_OBJ_MESH && o->mesh.vertex != NULL && o->mesh.vertex->count > most) {
            most = o->mesh.vertex->count;
            b->sparkObj = i;
        }
    }
    if (b->sparkObj < 0) {
        return;
    }
    if (Orb6On()) {
        /* v17z316 MP6 BiriQEffectCreate: the sparks are board.bin 0x6B in their own colour, and 0x6C copies them in
           white (BiriQEffect2Hook) */
        void *raw = HuDataReadNum(DATA_MAKE_NUM(DATADIR_MP6RT, 0x6B), HU_MEMNUM_OVL);

        b->sparkAnim = (raw != NULL) ? HuSprAnimRead(raw) : NULL;
        raw = HuDataReadNum(DATA_MAKE_NUM(DATADIR_MP6RT, 0x6C), HU_MEMNUM_OVL);
        b->sparkAnim2 = (raw != NULL) ? HuSprAnimRead(raw) : NULL;
    }
    else {
        b->sparkAnim = Orb7AnimRead(ORB7_FILE_BIRIQ_SPARK);
    }
    if (b->sparkAnim == NULL) {
        Orb7AnimKill(b->sparkAnim2);
        b->sparkAnim2 = NULL;
        return;
    }
    b->sparkMdl = Orb7SparkEffCreate(b->sparkAnim, ORB7_BIRIQ_SPARKS);
    if (b->sparkMdl < 0) {
        Orb7AnimKill(b->sparkAnim);
        b->sparkAnim = NULL;
    }
    if (b->sparkAnim2 != NULL) {
        b->sparkMdl2 = (b->sparkMdl >= 0) ? Orb7SparkEffCreate(b->sparkAnim2, ORB7_BIRIQ_SPARKS) : -1;
        if (b->sparkMdl2 < 0) {
            Orb7AnimKill(b->sparkAnim2);
            b->sparkAnim2 = NULL;
        }
    }
}

/* v17z316 MP6 BiriQEffect2Hook: the second set is the first one's sparks, white, alpha x 1.2 (max 255); the first
   set draws in its own colour */
static void Orb6BiriQSpark2Update(ORB7BIRIQLOOK *b)
{
    ORB7EFFPART *src;
    ORB7EFFPART *dst;
    s32 a;
    s32 i;

    if (b->sparkMdl < 0) {
        return;
    }
    src = Orb7EffDataGet(b->sparkMdl)->part;
    for (i = 0; i < ORB7_BIRIQ_SPARKS; i++) {
        src[i].color2 = src[i].color;
    }
    if (b->sparkMdl2 < 0) {
        return;
    }
    dst = Orb7EffDataGet(b->sparkMdl2)->part;
    for (i = 0; i < ORB7_BIRIQ_SPARKS; i++) {
        dst[i] = src[i];
        a = (s32)(1.2f * src[i].color.a);
        dst[i].color2.r = dst[i].color2.g = dst[i].color2.b = 0xFF;
        dst[i].color2.a = (a > 255) ? 255 : a;
    }
}

/* PlayerBiriQEffect1Hook */
static void Orb7BiriQSparkUpdate(ORB7BIRIQLOOK *b)
{
    HSFOBJECT *o;
    ORB7EFFPART *part;
    Mtx inv;
    Mtx mtx;
    Vec cam;
    Vec v;
    Vec d;
    Vec *vtx;
    float t;
    float len;
    s32 i;
    BOOL follow;

    if (b->sparkMdl < 0 || Hu3DData[b->id].hsf != b->hsf) {
        return;
    }
    o = &b->hsf->object[b->sparkObj];
    vtx = o->mesh.vertex->data;
    PSMTXInverse(Hu3DCameraMtx, inv);
    cam.x = inv[0][3];
    cam.y = inv[1][3];
    cam.z = inv[2][3];
    PSMTXIdentity(mtx);
    Hu3DModelObjMtxGet(b->id, o->name, mtx);
    part = Orb7EffDataGet(b->sparkMdl)->part;
    for (i = 0; i < ORB7_BIRIQ_SPARKS; i++, part++) {
        if (b->sparkTime[i] == 0) {
            if (b->ending) {
                part->active = 0;
                continue;
            }
            b->sparkVtx[i] = BoardRandMod(o->mesh.vertex->count);
            part->color.r = BoardRandMod(0x28) + 0x1E;
            part->color.g = BoardRandMod(0x28) + 0x5A;
            part->color.b = BoardRandMod(0x28) + 0xB4;
            part->color.a = BoardRandMod(0x3A) + 0x82;
            part->color2.r = part->color2.g = part->color2.b = 0xFF;
            part->color2.a = (1.2f * part->color.a > 255.0f) ? 255 : (u8)(1.2f * part->color.a);
            b->sparkMax[i] = 30.0f + 60.0f * Orb7Rand();
            part->scale = 0.0f;
            part->f14 = 360.0f * Orb7Rand();
            b->sparkLife[i] = BoardRandMod(0xC) + 0xC;
            part->pat = BoardRandMod(4) % ((b->sparkAnim->patNum > 0) ? b->sparkAnim->patNum : 1);
            part->active = 1;
            b->sparkTime[i] = 1;
            continue;
        }
        follow = TRUE;
        b->sparkTime[i]++;
        t = (float)b->sparkTime[i] / b->sparkLife[i];
        part->scale = b->sparkMax[i] * (0.1f + 0.9f * sind(180.0f * t));
        if (b->sparkTime[i] & 1) {
            part->pat = BoardRandMod(4) % ((b->sparkAnim->patNum > 0) ? b->sparkAnim->patNum : 1);
            if (BoardRandMod(100) < 25) {
                part->f14 += 180.0f;
            }
        }
        part->rot.z = MTXDegToRad(part->f14);
        if (t > 0.8f) {
            part->color.a = part->color.a * 0.9f;
        }
        if (t > 0.6f) {
            follow = FALSE;
        }
        if (b->sparkTime[i] >= b->sparkLife[i]) {
            b->sparkTime[i] = 0;
            part->color2.a = 0;
            part->color.a = 0;
            part->scale = 0.0f;
            part->active = 0;
        }
        if (follow) {
            PSMTXMultVec(mtx, &vtx[b->sparkVtx[i]], &v);
            PSVECSubtract(&cam, &v, &d);
            len = PSVECMag(&d);
            if (len > 0.0f) {
                PSVECScale(&d, &d, 18.0f / len);
            }
            PSVECAdd(&v, &d, &part->pos);
        }
    }
}

/* PlayerBiriQKill */
static void Orb7BiriQLookKill(s32 player)
{
    ORB7BIRIQLOOK *b = orb7BiriQLook[player];

    if (b == NULL) {
        return;
    }
    orb7BiriQLook[player] = NULL;
    if (!BoardIsKill()) {
        if (Hu3DMatHookTbl[b->id] == Orb7BiriQMatHook) {
            Hu3DModelMatHookSet(b->id, NULL);
            Orb7MetalMatFlagSet(&Hu3DData[b->id], FALSE);
        }
        if (b->sparkMdl >= 0) {
            Hu3DModelKill(b->sparkMdl);
        }
        if (b->sparkMdl2 >= 0) {
            Hu3DModelKill(b->sparkMdl2);
        }
    }
    Orb7AnimKill(b->sparkAnim);
    Orb7AnimKill(b->sparkAnim2);
    HuMemDirectFree(b);
}

/* PlayerBiriQObjUpdate */
static void Orb7BiriQLookUpdate(OMOBJ *obj)
{
    s32 player = obj->work[0];
    ORB7BIRIQLOOK *b = orb7BiriQLook[player];
    BOOL show = TRUE;

    if (b == NULL || BoardIsKill() || b->kill || b->ending) {
        Orb7BiriQLookKill(player);
        orb7BiriQLookObj[player] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (b->flash) {
        b->t = 0;
        b->dur = 24;
        b->flash = FALSE;
        b->flashDone = FALSE;
    }
    if (!b->flashDone) {
        b->mode = orb7BiriQFlashTbl[(b->t >> 1) & 3];
        b->tp = 1.0f;
        if (b->t >= b->dur) {
            b->flashDone = TRUE;
            b->mode = 0;
            b->tp = 0.0f;
            if (b->sparkMdl < 0 && b->sparkAnim == NULL) {
                Orb7BiriQSparkCreate(b);
            }
        }
        b->t++;
        show = FALSE;
    }
    else {
        b->mode = orb7BiriQFlashTbl[(b->t >> 1) & 3];
        b->tp = 0.1f;
        b->t++;
    }
    if (b->sparkMdl >= 0) {
        if (!show || (Hu3DData[b->id].attr & HU3D_ATTR_DISPOFF)) {
            Hu3DModelAttrSet(b->sparkMdl, HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrReset(b->sparkMdl, HU3D_ATTR_DISPOFF);
        }
        Orb7BiriQSparkUpdate(b);
        if (Orb6On()) {
            Orb6BiriQSpark2Update(b);
        }
    }
}

/* MBPlayerBiriQSet(player, on): on = a new flash (made if needed); off = gone next frame */
void Orb7PlayerBiriQSet(s32 player, BOOL on)
{
    ORB7BIRIQLOOK *b;
    s16 id;

    if (player < 0 || player > 3) {
        return;
    }
    b = orb7BiriQLook[player];
    if (b != NULL && (Hu3DMatHookTbl[b->id] != Orb7BiriQMatHook || orb7BiriQLookObj[player] == NULL)) {
        orb7BiriQLook[player] = NULL; /* left over from a board that is gone */
        orb7BiriQLookObj[player] = NULL;
        b = NULL;
    }
    if (!on) {
        if (b != NULL) {
            b->ending = TRUE;
        }
        return;
    }
    if (b == NULL) {
        id = BoardModelIDGet(BoardPlayerModelGet(player));
        if (id < 0 || Hu3DMatHookTbl[id] != NULL) {
            return; /* another look owns the hook */
        }
        b = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7BIRIQLOOK), HU_MEMNUM_OVL);
        if (b == NULL) {
            return;
        }
        memset(b, 0, sizeof(ORB7BIRIQLOOK));
        b->id = id;
        b->player = player;
        b->hsf = Hu3DData[id].hsf;
        b->sparkMdl = -1;
        b->color.r = b->color.g = b->color.b = b->color.a = 0xFF;
        b->mode = 1;
        orb7BiriQLookObj[player] = omAddObjEx(boardObjMan, 0x100, 0, 0, -1, Orb7BiriQLookUpdate);
        if (orb7BiriQLookObj[player] == NULL) {
            HuMemDirectFree(b);
            return;
        }
        orb7BiriQLookObj[player]->work[0] = player;
        orb7BiriQLook[player] = b;
        Orb7MetalMatFlagSet(&Hu3DData[id], TRUE);
        Hu3DModelMatHookSet(id, Orb7BiriQMatHook);
    }
    b->ending = FALSE;
    b->flashDone = FALSE;
    b->t = 0;
    b->dur = 20;
    b->flash = TRUE; /* PlayerBiriQFlashSet */
}

/* MBCapsuleBiriQ: three Zap balls swirl in and stick to the walker; MBBiriQShock does the rest */
static u8 orb7ZapOn[4];

/* BiriQExplodeEffAdd: a ring burst; types 1-2 turned at random, the others face the camera */
static void Orb7BiriQExplodeEffAdd(ORB7EFF *ring, Vec *pos, s32 type)
{
    Vec rot;
    Vec sc;
    GXColor c;
    s32 life;

    if (type > 0 && type < 3) {
        rot.x = 180.0f * Orb7EffRand();
        rot.y = 180.0f * Orb7EffRand();
        rot.z = 180.0f * Orb7EffRand();
    }
    else {
        BoardCameraRotGet(&rot);
    }
    sc.x = 0.5f;
    sc.y = 2.5f;
    if (type < 3) {
        sc.z = 100.0f * (2.0f + 1.5f * Orb7EffRand());
    }
    else {
        sc.z = 100.0f * (1.5f + Orb7EffRand());
    }
    Orb7EffColorSet(&c, BoardRandMod(0x8000));
    life = (s32)(60.0 * (0.30000001192092896 + 0.15 * Orb7EffRand()));
    Orb7RingEffAdd(ring, pos, &rot, &sc, 1, life, type % 3, &c);
}

/* BiriQEffAdd: 'n' blue-white sparks around the walker (100 up), flying out slowly */
static void Orb7BiriQEffAdd(ORB7EFF *glow, Vec *pos, s32 n)
{
    Vec p;
    Vec vel;
    GXColor c;
    float a;
    float b;
    float sp;
    s32 i;

    for (i = 0; i < n; i++) {
        a = 180.0f * Orb7EffRand() - 90.0f;
        b = 360.0f * Orb7EffRand();
        sp = 100.0f * (0.21000001f * Orb7EffRand());
        p.x = pos->x + 0.5f * (100.0f * (Orb7EffRand() - 0.5f));
        p.y = 100.0f + (pos->y + 0.5f * (100.0f * (Orb7EffRand() - 0.5f)));
        p.z = pos->z + 0.5f * (100.0f * (Orb7EffRand() - 0.5f));
        vel.x = sp * sind(a) * sind(b);
        vel.y = sp * cosd(a);
        vel.z = sp * sind(a) * cosd(b);
        c.r = 64.0f + 63.0f * Orb7EffRand();
        c.g = 127.0f + 63.0f * Orb7EffRand();
        c.b = 192.0f + 63.0f * Orb7EffRand();
        c.a = 192.0f + 63.0f * Orb7EffRand();
        Orb7GlowEffAdd(glow, &p, &vel, 60.0f * (0.4f + 0.2f * Orb7EffRand()), &c, 100.0f * (0.4f + 0.2f * Orb7EffRand()),
            3.0f * (-0.5f + Orb7Rand()), 0.0f);
    }
}

/* the walker's "a-itemhook-body" (MP7 CharModelItemHookGet(.., 4)); without it 100 above the feet */
static void Orb7BodyPosGet(s32 player, Vec *out)
{
    s16 id = BoardModelIDGet(BoardPlayerModelGet(player));
    HU3DMODEL *model;
    HSFOBJECT *obj;
    Mtx m;
    s32 j;

    BoardPlayerPosGet(player, out);
    out->y += 100.0f;
    if (id < 0 || (model = &Hu3DData[id])->hsf == NULL) {
        return;
    }
    for (j = 0, obj = model->hsf->object; j < model->hsf->objectNum; j++, obj++) {
        if (obj->constData != NULL && strcmp(obj->name, MakeObjectName("a-itemhook-body")) == 0) {
            PSMTXIdentity(m);
            Hu3DModelObjMtxGet(id, "a-itemhook-body", m);
            out->x = m[0][3];
            out->y = m[1][3];
            out->z = m[2][3];
            return;
        }
    }
}

/* MBBiriQShock: three ring bursts at the body, 127 sparks, sound 0x44C, quake, up to 3 coins lost, the
   shock move (0x1B from frame 50) with a camera-facing burst every 9 frames */
static void Orb7BiriQShock(s32 player)
{
    s32 shockMot = Orb7PlayerMotionCreate(player, 0x1B);
    ORB7EFF *ring = Orb7RingHitEffCreate();
    ORB7EFF *glow = Orb7GlowFireEffCreate();
    s32 i;
    s32 n;
    s32 guard;
    Vec p;

    HuPrcVSleep();
    Orb7BodyPosGet(player, &p);
    for (i = 0; i < 3; i++) {
        Orb7BiriQExplodeEffAdd(ring, &p, i);
    }
    BoardPlayerPosGet(player, &p);
    Orb7BiriQEffAdd(glow, &p, 0x7F);
    Orb7FXPlay(0x44C);
    BoardCameraQuakeSet(18, 50.0f);
    HuPrcVSleep();
    omVibrate(player, 20, 7, 3);
    if (BoardPlayerCoinsGet(player) > 0) {
        Vec cp;
        s32 take = BoardPlayerCoinsGet(player) > 3 ? 3 : BoardPlayerCoinsGet(player);

        BoardPlayerPosGet(player, &cp);
        cp.y += 250.0f;
        BoardCoinChgCreate(&cp, (s8)-take);
        HuAudFXPlay(840);
        for (i = 0; i < take; i++) {
            BoardPlayerCoinsAdd(player, -1);
        }
    }
    HuPrcVSleep();
    BoardPlayerMotionShiftSet(player, shockMot, 50.0f, 8.0f, HU3D_MOTATTR_NONE);
    n = 0;
    for (guard = 0; BoardModelMotionShiftIDGet(BoardPlayerModelGet(player)) != -1 && guard < 60; guard++, n++) {
        if ((n % 9) == 0) {
            Orb7BodyPosGet(player, &p);
            Orb7BiriQExplodeEffAdd(ring, &p, 4);
        }
        HuPrcVSleep();
    }
    for (guard = 0; !BoardPlayerMotionEndCheck(player) && guard < 300; guard++, n++) {
        if ((n % 9) == 0 && n < 24) {
            Orb7BodyPosGet(player, &p);
            Orb7BiriQExplodeEffAdd(ring, &p, 4);
        }
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb7PlayerShiftWait(player);
    for (guard = 0; Orb7RingEffDispGet(ring) > 0 && guard < 120; guard++) {
        HuPrcVSleep();
    }
    for (guard = 0; Orb7GlowEffDispGet(glow) > 0 && guard < 120; guard++) {
        HuPrcVSleep();
    }
    if (BoardPlayerCoinsGet(player) <= 0) {
        Orb7PlayerBiriQSet(player, FALSE); /* MBBiriQShock: no coins left, the zap is over */
    }
    Orb7RingEffKill(ring);
    Orb7GlowEffKill(glow);
    BoardPlayerMotionKill(player, shockMot);
}

/* MBCapsuleBiriQ: three Zap balls (0x49, looping) circle 100 out, 250 over the space at 6 deg a frame,
   one after another growing in over CapsuleTrapCall's 30-frame count; then 30 frames drifting over to the
   walker and 30 frames sinking to 50 up while they close in and shrink. It runs on its own while the
   shock (MBBiriQShock) starts after the count. */
typedef struct {
    s16 ball[3];
    s16 player;
    s16 time;
    s16 state;
    float ang[3];
    Vec space;
} ORB7BIRIQ;

static void Orb7BiriQObjUpdate(OMOBJ *obj)
{
    ORB7BIRIQ *w = obj->data;
    Vec c;
    Vec p;
    Vec at;
    float t;
    float r;
    float s;
    float k;
    s32 i;

    if (BoardIsKill() || w->state > 2) {
        if (!BoardIsKill()) {
            for (i = 0; i < 3; i++) {
                if (w->ball[i] != -1) {
                    BoardModelKill(w->ball[i]);
                }
            }
        }
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    w->time++;
    t = w->time / 30.0f;
    if (t > 1.0f) {
        t = 1.0f;
    }
    c = w->space;
    r = 100.0f;
    s = -1.0f;
    switch (w->state) {
        case 0:
            c.y += 250.0f;
            break;
        case 1:
            BoardPlayerPosGet(w->player, &at);
            Orb7VecChase(&w->space, &at, &c, t);
            c.y += 250.0f;
            break;
        default:
            c.y += 250.0f - 200.0f * t;
            r = 100.0f * cosd(90.0f * t);
            s = cosd(90.0f * t);
            break;
    }
    for (i = 0; i < 3; i++) {
        if (w->ball[i] == -1) {
            continue;
        }
        w->ang[i] += 6.0f;
        if (w->state == 0) {
            k = 3.0f * (t - 0.33333334f * i);
            if (k <= 0.0f) {
                continue;
            }
            if (k > 1.0f) {
                k = 1.0f;
            }
            s = sind(90.0f * k);
            BoardModelVisibilitySet(w->ball[i], 1);
        }
        p.x = c.x + r * sind(w->ang[i]);
        p.y = c.y;
        p.z = c.z + r * cosd(w->ang[i]);
        BoardModelPosSetV(w->ball[i], &p);
        if (s >= 0.0f) {
            BoardModelScaleSet(w->ball[i], s, s, s);
        }
    }
    if (w->time >= 30) {
        w->time = 0;
        w->state++;
    }
}

static void Orb7BiriQ(s32 player, s32 space)
{
    ORB7BIRIQ *w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7BIRIQ), HU_MEMNUM_OVL);
    float a0 = 360.0f * Orb7Rand();
    OMOBJ *obj;
    s32 i;

    if (w != NULL) {
        memset(w, 0, sizeof(ORB7BIRIQ));
        w->player = player;
        BoardSpacePosGet(0, space, &w->space);
        for (i = 0; i < 3; i++) {
            w->ball[i] = Orb7ModelCreate(0xF0049, NULL, 0);
            w->ang[i] = a0 + 120.0f * i;
            if (w->ball[i] != -1) {
                BoardModelVisibilitySet(w->ball[i], 0);
                BoardModelMotionStart(w->ball[i], 0, HU3D_MOTATTR_LOOP);
                BoardModelLayerSet(w->ball[i], 3);
                BoardModelScaleSet(w->ball[i], 0.0f, 0.0f, 0.0f);
            }
        }
        obj = omAddObjEx(boardObjMan, 0x100, 0, 0, -1, Orb7BiriQObjUpdate);
        if (obj == NULL) {
            for (i = 0; i < 3; i++) {
                if (w->ball[i] != -1) {
                    BoardModelKill(w->ball[i]);
                }
            }
            HuMemDirectFree(w);
        }
        else {
            obj->data = w;
        }
    }
    HuPrcSleep(30); /* CapsuleTrapCall: the 30-frame count before the roadblock's own part */
    orb7ZapOn[player & 3] = 1;
    Orb7PlayerBiriQSet(player, TRUE); /* MBCapsuleBiriQMotReset: MBPlayerBiriQSet(player, 1) */
    Orb7BiriQShock(player);
}

/* each later step of this move (orbuse.c OrbWalkExec) */
BOOL Orb7ZapStep(s32 player)
{
    if (!orb7ZapOn[player & 3]) {
        return FALSE;
    }
    if (BoardPlayerCoinsGet(player) <= 0) {
        /* MP7 CapsuleApplyEffStart / MBCapsuleMetalOnEvent: no coins, the zap ends with no shock */
        Orb7PlayerBiriQSet(player, FALSE);
        orb7ZapOn[player & 3] = 0;
        return FALSE;
    }
    Orb7BiriQShock(player);
    return TRUE;
}

void Orb7ZapEnd(s32 player)
{
    orb7ZapOn[player & 3] = 0;
    Orb7PlayerBiriQSet(player & 3, FALSE); /* MBCapsuleEnd: MBPlayerBiriQSet(player, 0) */
}

/* MBCapsuleTumuji: the Tweester (0x45, moves 0x46/0x47; 0x48 its dust ring) rises on the space, spins
   the walker up and away (0x372), a dissolve, they drop onto their new space (MBCapsulePlace) */
static const s32 orb7TumujiMot[2] = { 0xF0046, 0xF0047 };

static void Orb7Tumuji(s32 player, s32 space)
{
    s32 spinMot = Orb7PlayerMotionCreate(player, 0x19);
    s32 loseMot = Orb7PlayerMotionCreate(player, 0xB);
    s32 dest = Orb7PlaceSpaceGet(player, space);
    s32 se;
    s32 i;
    s16 mdl = Orb7ModelCreate(0xF0045, orb7TumujiMot, 2);
    s16 ring = Orb7ModelCreate(0xF0048, NULL, 0);
    Vec base;
    Vec p;
    Vec from;
    float t;

    OSReport("orb7 tweester: player %d space %d dest %d mdl %d ring %d mots %d %d\n", player, space, dest, mdl, ring,
        spinMot, loseMot); /* v17z247 */
    BoardSpacePosGet(0, space, &base);
    BoardModelPosSetV(mdl, &base);
    BoardModelPosSetV(ring, &base);
    BoardModelMotionStart(ring, 0, HU3D_MOTATTR_NONE);
    BoardModelMotionTimeSet(ring, 0.0f);
    BoardModelMotionSpeedSet(ring, 0.5f);
    BoardModelScaleSet(ring, 2.0f, 2.0f, 2.0f);
    BoardModelScaleSet(mdl, 1.5f, 0.0f, 1.5f);
    HuPrcSleep(15);
    BoardPlayerMotionShiftSet(player, spinMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    omVibrate(player, 20, 7, 3);
    se = Orb7FXPlay(0x372);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    for (i = 0; i <= 30; i++) {
        BoardModelScaleSet(mdl, 1.5f, 1.5f * sind(90.0f * (i / 30.0f)), 1.5f);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    BoardPlayerPosGet(player, &from);
    for (i = 0; i < 60; i++) {
        t = i / 60.0f;
        p = from;
        p.y += 600.0f * t * t;
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotYSet(player, 24.0f * i);
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(30);
    if (se >= 0) {
        HuAudFXStop(se);
    }
    Orb7WipeOut();
    BoardModelVisibilitySet(mdl, 0);
    BoardModelVisibilitySet(ring, 0);
    Orb7PlayerSpaceSet(player, dest);
    BoardSpacePosGet(0, dest, &base);
    from = base;
    from.y += 600.0f;
    BoardPlayerPosSetV(player, &from);
    Orb7WipeIn();
    BoardPlayerMotionShiftSet(player, spinMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 1; i <= 60; i++) {
        t = i / 60.0f;
        Orb7VecChase(&from, &base, &p, sind(90.0f * t));
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotYSet(player, 24.0f * (60 - i));
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &base);
    BoardPlayerRotSet(player, 0.0f, 0.0f, 0.0f);
    BoardPlayerMotionShiftSet(player, loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(60);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(12);
    BoardModelKill(mdl);
    BoardModelKill(ring);
    BoardPlayerMotionKill(player, spinMot);
    BoardPlayerMotionKill(player, loseMot);
}

/* MBCapsuleDossun: Thwomp (0x44) drops from 1000 up onto the walker (0x332 + 0x331), Thwomp rises
   over 180 frames; the move ends here. Kyle 12-11: the walker is squashed the way MP4's Mega Mushroom
   squashes a player (MegaSquishFunc: board move 10 at double speed to frame 50, held flat, sounds 798 +
   the character's squish voice, then the rest of the move at double speed), not MP7's paper sheet. */
static const s32 orb7SquishSfxTbl[8] = { 0x128, 0x168, 0x1A8, 0x1E8, 0x228, 0x268, 0x2A8, 0x2E8 };

static void Orb7Dossun(s32 player, s32 space)
{
    s32 loseMot = Orb7PlayerMotionCreate(player, 0xB);
    s32 i;
    s32 guard;
    s16 mdl = Orb7ModelCreate(0xF0044, NULL, 0);
    ORB7EFF *explode = Orb7ExplodeEffCreate();
    Vec base;
    Vec high;
    Vec p;
    Vec offset;
    float t;

    BoardSpacePosGet(0, space, &base);
    high = base;
    high.y += 1000.0f;
    BoardModelLayerSet(mdl, 3);
    BoardModelPosSetV(mdl, &high);
    for (i = 1; i <= 20; i++) {
        t = i / 20.0f;
        Orb7VecChase(&base, &high, &p, sind(90.0f * (1.0f - t)));
        BoardModelPosSetV(mdl, &p);
        HuPrcVSleep();
    }
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    Orb7CameraMasuViewSet(space, &offset, 30);
    Orb7FXPlay(0x332);
    Orb7FXPlay(0x331);
    HuAudFXPlay(798);
    if (GWPlayer[player].character < 8) {
        HuAudFXPlay(orb7SquishSfxTbl[GWPlayer[player].character]);
    }
    BoardPlayerMotionStart(player, 10, 0);
    BoardPlayerMotionSpeedSet(player, 2.0f);
    Orb7DustHeavyAdd(explode, &base);
    BoardModelPosSetV(mdl, &base);
    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].space_curr == space) {
            omVibrate(i, 20, 7, 3);
        }
    }
    for (guard = 0; BoardModelMotionTimeGet(BoardPlayerModelGet(player)) < 50.0f && guard < 120; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerMotionSpeedSet(player, 0.0f);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    HuPrcSleep((guard < 60) ? 60 - guard : 1);
    BoardPlayerPosSetV(player, &base);
    for (i = 0; i < 180; i++) {
        t = sind(90.0f * (i / 180.0f));
        Orb7VecChase(&base, &high, &p, t);
        BoardModelPosSetV(mdl, &p);
        if (p.y > base.y + 200.0f) {
            BoardModelVisibilitySet(BoardPlayerModelGet(player), 1); /* the flattened walker, seen once Thwomp is up */
        }
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(mdl, 0);
    /* back up, as after a Mega Mushroom squash */
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    BoardPlayerMotionSpeedSet(player, 2.0f);
    for (guard = 0; !BoardPlayerMotionEndCheck(player) && guard < 300; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerMotionSpeedSet(player, 1.0f);
    BoardPlayerIdleSet(player);
    BoardPlayerMotionShiftSet(player, loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(60);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(12);
    BoardCameraTargetPlayerSet(player);
    Orb7CameraMasuViewEnd();
    for (guard = 0; Orb7ExplodeEffAnimGet(explode) > 0 && guard < 300; guard++) {
        HuPrcVSleep();
    }
    Orb7ExplodeEffKill(explode);
    BoardModelKill(mdl);
    BoardPlayerMotionKill(player, loseMot);
}

/* MBCapsuleDokan: a Warp Pipe (0x4F) grows under the walker (0x443), they sink in (0x15, 0x459), a
   dissolve, and pop out (0x16) of a pipe on the space where this turn began */
static void Orb7Dokan(s32 player, s32 space, s32 dest)
{
    s32 inMot = Orb7PlayerMotionCreate(player, 0x15);
    s32 outMot = Orb7PlayerMotionCreate(player, 0x16);
    s32 loseMot = Orb7PlayerMotionCreate(player, 0xB);
    s32 i;
    s16 mdl = Orb7ModelCreate(0xF004F, NULL, 0);
    Vec base;
    Vec p;
    float t;

    BoardSpacePosGet(0, space, &base);
    BoardModelPosSetV(mdl, &base);
    Orb7FXPlay(0x443);
    Orb7TrapRise(mdl, 20, TRUE, 1.0f);
    BoardPlayerPosGet(player, &p);
    p.y = base.y + 100.0f;
    BoardPlayerPosSetV(player, &p);
    BoardPlayerMotionShiftSet(player, inMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(15);
    Orb7FXPlay(0x459);
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        p.y = base.y + 100.0f - 250.0f * t * t;
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    Orb7WipeOut();
    Orb7PlayerSpaceSet(player, dest);
    BoardSpacePosGet(0, dest, &base);
    BoardModelPosSetV(mdl, &base);
    Orb7WipeIn();
    Orb7FXPlay(0x443);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    BoardPlayerMotionShiftSet(player, outMot, 0.0f, 0.0f, HU3D_MOTATTR_NONE);
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        p = base;
        p.y += -150.0f + 250.0f * sind(90.0f * t) + 100.0f * sind(180.0f * t);
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    for (i = 1; i <= 15; i++) {
        p = base;
        p.y += 100.0f * (1.0f - i / 15.0f);
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &base);
    Orb7TrapRise(mdl, 20, FALSE, 1.0f);
    BoardModelVisibilitySet(mdl, 0);
    BoardPlayerMotionShiftSet(player, loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(60);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardModelKill(mdl);
    BoardPlayerMotionKill(player, inMot);
    BoardPlayerMotionKill(player, outMot);
    BoardPlayerMotionKill(player, loseMot);
}

/* MBCapsuleBomhei: a Bob-omb (0x41, fuse 0x43) walks up, the walker panics (0xB00017/19 -> MP7 common
   0x14/0x19), fuse 0x324, blast (0x42, 0x323, scale 1.2 from frame 5), they fly off and land on Start */
static void Orb7Bomhei(s32 player, s32 space, s32 dest)
{
    s32 scaredMot = Orb7Mp7PlayerMotionCreate(player, 0xB00017); /* MP7's own moves (captrap.c MBCapsuleBomhei) */
    s32 braceMot = Orb7Mp7PlayerMotionCreate(player, 0xB00019);
    s32 flyMot = Orb7Mp7PlayerMotionCreate(player, 0xAA004B);
    s32 loseMot = Orb7PlayerMotionCreate(player, 0xB);
    s32 i;
    s16 bomb = Orb7ModelCreate(0xF0041, NULL, 0);
    s16 boom = Orb7ModelCreate(0xF0042, NULL, 0);
    ORB7EFF *glow = Orb7GlowEffCreate();
    Vec base;
    Vec p;
    Vec from;
    Vec vel;
    GXColor c = { 255, 160, 64, 255 };
    float t;

    BoardSpacePosGet(0, space, &base);
    BoardModelVisibilitySet(boom, 0);
    from = base;
    from.x += 150.0f;
    BoardModelPosSetV(bomb, &from);
    Orb7TrapRise(bomb, 15, TRUE, 1.0f);
    BoardPlayerMotionShiftSet(player, scaredMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(27);
    Orb7FXPlay(0x324);
    BoardPlayerMotionShiftSet(player, braceMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i < 40; i++) {
        if ((i & 3) == 0) {
            p = from;
            p.y += 120.0f;
            vel.x = 2.0f * (BoardRandMod(1000) / 1000.0f - 0.5f);
            vel.y = 3.0f;
            vel.z = 0.0f;
            Orb7GlowEffAdd(glow, &p, &vel, 15, &c, 30.0f, 0.0f, 0.0f);
        }
        p = from;
        p.x -= 100.0f * (i / 40.0f);
        BoardModelPosSetV(bomb, &p);
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, flyMot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    BoardModelVisibilitySet(bomb, 0);
    Orb7FXPlay(0x323);
    BoardModelPosSetV(boom, &base);
    BoardModelScaleSet(boom, 1.2f, 1.2f, 1.2f);
    BoardModelVisibilitySet(boom, 1);
    BoardModelMotionStart(boom, 0, HU3D_MOTATTR_NONE);
    BoardModelMotionTimeSet(boom, 5.0f);
    BoardModelMotionSpeedSet(boom, 1.0f);
    BoardCameraQuakeSet(20, 60.0f);
    omVibrate(player, 20, 7, 3);
    BoardPlayerPosGet(player, &from);
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        p = from;
        p.y += 300.0f * t + 200.0f * sind(180.0f * t);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotYSet(player, 30.0f * i);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    HuPrcSleep(60);
    BoardModelVisibilitySet(boom, 0);
    Orb7WipeOut();
    Orb7PlayerSpaceSet(player, dest);
    BoardSpacePosGet(0, dest, &base);
    from = base;
    from.y += 800.0f;
    BoardPlayerPosSetV(player, &from);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    Orb7WipeIn();
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        Orb7VecChase(&from, &base, &p, t * t);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotYSet(player, 30.0f * (30 - i));
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &base);
    BoardPlayerRotSet(player, 0.0f, 0.0f, 0.0f);
    omVibrate(player, 20, 7, 3);
    BoardPlayerMotionShiftSet(player, loseMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(120);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb7GlowEffKill(glow);
    BoardModelKill(bomb);
    BoardModelKill(boom);
    BoardPlayerMotionKill(player, scaredMot);
    BoardPlayerMotionKill(player, flyMot);
    BoardPlayerMotionKill(player, braceMot);
    BoardPlayerMotionKill(player, loseMot);
}


/* =====================================================================================================
 * ---- Metal Mushroom vs roadblocks (captrap.c MBCapsuleTogezoMetal, BiriQMetal, TumujiMetal, DossunMetal,
 * DokanMetal, BomheiMetal): the metal walker smashes the roadblock in its own scene, takes nothing and
 * walks on. MP7 starts each scene a step before the space; here it starts on the space (the walk hook).
 * ===================================================================================================== */

/* MP7 MBCapsuleCoinGlowEffAdd + MBCapsuleRingHitEffAdd at the walker, sound 0x460 (the metal clang) */
static void Orb7MetalClang(s32 player, ORB7EFF *glow, ORB7EFF *ring, float yOfs)
{
    Vec p;
    Vec rot;
    Vec sc;
    GXColor col = { 0xFF, 0xFF, 0x7F, 0xFF };

    Orb7FXPlay(0x460);
    BoardPlayerPosGet(player, &p);
    p.y += yOfs;
    rot.x = 45.0f * Orb7Rand();
    rot.y = 360.0f * Orb7Rand();
    rot.z = 0.0f;
    Orb7CoinGlowEffAdd(glow, &p, &rot);
    sc.x = 0.5f;
    sc.y = 3.0f;
    sc.z = 100.0f * (1.0f + 0.25f * Orb7Rand());
    Orb7RingEffAdd(ring, &p, &rot, &sc, 1, 30, 2, &col);
    omVibrate(player, 12, 4, 2);
}

/* MP7 MBPlayerMotionShiftSet(player, mot, MOTATTR_REV, maxTime, blend): 'mot' played backward from its end */
static void Orb7PlayerShiftBack(s32 player, s32 mot, s32 cur, float blend, float speed)
{
    float tm = BoardPlayerMotionTimeGet(player);
    float max;
    s16 id;

    BoardPlayerMotionStart(player, mot, 0);
    max = BoardPlayerMotionMaxTimeGet(player);
    BoardPlayerMotionStart(player, cur, 0);
    BoardPlayerMotionTimeSet(player, tm);
    BoardPlayerMotionShiftSet(player, mot, max, blend, HU3D_MOTATTR_NONE);
    id = BoardModelIDGet(BoardPlayerModelGet(player));
    if (id >= 0) {
        Hu3DData[id].motShiftWork.speed = -speed;
    }
}

static void Orb7PlayerMotionWaitEnd(s32 player)
{
    s32 guard;

    for (guard = 0; !BoardPlayerMotionEndCheck(player) && guard < 300; guard++) {
        HuPrcVSleep();
    }
}

/* ---- Spiny (MBCapsuleTogezoMetal + TogezoMetalObjUpdate): the Spiny pops out spinning 250 above the space
   (30 frames), drops to 200 (12), bounces 300 high spinning (60); the walker strikes the metal pose (two
   clangs) and jumps up into it, it flies off into the distance (30) */
typedef struct {
    s16 mdl;
    s16 space;
    s32 state;
    s32 time;
} ORB7TOGEZOMETAL;

static ORB7TOGEZOMETAL orb7TogezoMetal;

static void Orb7TogezoMetalObjUpdate(OMOBJ *obj)
{
    ORB7TOGEZOMETAL *w = &orb7TogezoMetal;
    Vec base;
    Vec a;
    Vec b;
    Vec p;
    float t;
    float s;

    if (BoardIsKill() || w->state >= 7) {
        if (!BoardIsKill() && w->mdl != -1) {
            BoardModelKill(w->mdl);
        }
        w->mdl = -1;
        w->state = 7;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (w->state < 1) {
        return;
    }
    BoardSpacePosGet(0, w->space, &base);
    if (w->state == 1) {
        t = ++w->time / 30.0f;
        s = sind(90.0f * t);
        p = base;
        p.y += 250.0f;
        BoardModelPosSetV(w->mdl, &p);
        BoardModelRotSet(w->mdl, 0.0f, 720.0f * s, 0.0f);
        BoardModelScaleSet(w->mdl, s, s, s);
        BoardModelVisibilitySet(w->mdl, 1);
        if (t >= 1.0f) {
            w->time = 0;
            w->state = 2;
        }
    }
    else if (w->state < 4) {
        t = ++w->time / 12.0f;
        a = base;
        a.y += 200.0f;
        b = base;
        b.y += 250.0f;
        Orb7VecChase(&a, &b, &p, cosd(90.0f * t));
        BoardModelPosSetV(w->mdl, &p);
        BoardModelRotSet(w->mdl, 60.0f * sind(90.0f * t), 0.0f, 0.0f);
        w->state = (t < 0.7f) ? 2 : 3;
        if (t >= 1.0f) {
            w->time = 0;
            w->state = 4;
        }
    }
    else if (w->state < 6) {
        t = ++w->time / 60.0f;
        p = base;
        p.y += 200.0f + 300.0f * sind(180.0f * t);
        BoardModelPosSetV(w->mdl, &p);
        BoardModelRotSet(w->mdl, 60.0f * cosd(90.0f * t), 720.0f * sind(90.0f * t), 0.0f);
        w->state = (t < 0.6f) ? 4 : 5;
        if (t >= 1.0f) {
            w->time = 0;
            w->state = 6;
        }
    }
    else {
        t = ++w->time / 30.0f;
        a = base;
        a.y += 200.0f;
        b = base;
        b.y += 1900.0f;
        b.z += 2500.0f;
        Orb7VecChase(&a, &b, &p, sind(90.0f * t));
        BoardModelPosSetV(w->mdl, &p);
        BoardModelRotSet(w->mdl, 0.0f, 1440.0f * sind(90.0f * t), 0.0f);
        if (t >= 1.0f) {
            BoardModelKill(w->mdl);
            w->mdl = -1;
            w->state = 7;
        }
    }
}

static void Orb7TogezoMetal(s32 player, s32 space)
{
    s32 poseMot = Orb7Mp7PlayerMotionCreate(player, 0xB00019);
    s32 kickMot = Orb7Mp7PlayerMotionCreate(player, 0xAA003B);
    s32 hopMot = Orb7Mp7PlayerMotionCreate(player, 0xB00008);
    s32 flexMot = Orb7PlayerMotionCreate(player, 7);
    s32 jumpMot = Orb7PlayerMotionCreate(player, 5);
    s32 landMot = Orb7PlayerMotionCreate(player, 6);
    ORB7EFF *glow = Orb7GlowEffCreate2();
    ORB7EFF *ring = Orb7RingEffCreate();
    s32 guard;
    s32 i;
    Vec from;
    Vec base;
    Vec p;

    if (glow != NULL && glow != (ORB7EFF *)-1) {
        Orb7GlowEffAnimSet2(glow, 0x3A, 1, 1);
    }
    memset(&orb7TogezoMetal, 0, sizeof(orb7TogezoMetal));
    orb7TogezoMetal.space = space;
    orb7TogezoMetal.mdl = Orb7ModelCreate(0xF0040, NULL, 0);
    orb7TogezoMetal.state = 7;
    if (orb7TogezoMetal.mdl != -1) {
        BoardModelLayerSet(orb7TogezoMetal.mdl, 3);
        BoardModelVisibilitySet(orb7TogezoMetal.mdl, 0);
        orb7TogezoMetal.state = 0;
        if (omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7TogezoMetalObjUpdate) == NULL) {
            BoardModelKill(orb7TogezoMetal.mdl);
            orb7TogezoMetal.mdl = -1;
            orb7TogezoMetal.state = 7;
        }
    }
    if (orb7TogezoMetal.state == 0) {
        orb7TogezoMetal.state = 1;
    }
    BoardPlayerMotionStart(player, poseMot, 0);
    HuPrcSleep(18);
    BoardPlayerMotionStart(player, flexMot, 0);
    HuPrcSleep(18);
    Orb7MetalClang(player, glow, ring, 200.0f);
    Orb7PlayerMotionWaitEnd(player);
    Orb7PlayerRotate(player, 0.0f, 15);
    for (guard = 0; orb7TogezoMetal.state < 5 && guard < 300; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerPosGet(player, &from);
    BoardPlayerMotionShiftSet(player, jumpMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 1; i <= 20; i++) {
        p = from;
        p.y += 200.0f * sind(90.0f * (i / 20.0f));
        BoardPlayerPosSetV(player, &p);
        if (i == 12) {
            BoardPlayerMotionShiftSet(player, kickMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        }
        HuPrcVSleep();
    }
    Orb7PlayerShiftWait(player);
    Orb7PlayerShiftBack(player, hopMot, kickMot, 8.0f, 1.0f);
    Orb7MetalClang(player, glow, ring, 50.0f);
    HuPrcSleep(30);
    BoardPlayerPosGet(player, &from);
    BoardSpacePosGet(0, GWPlayer[player].space_curr, &base);
    BoardPlayerMotionShiftSet(player, jumpMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 1; i <= 20; i++) {
        Orb7VecChase(&from, &base, &p, sind(90.0f * (i / 20.0f)));
        BoardPlayerPosSetV(player, &p);
        if (i == 12) {
            BoardPlayerMotionShiftSet(player, landMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        }
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &base);
    Orb7PlayerShiftWait(player);
    HuPrcSleep(15);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    {
        s16 id = BoardModelIDGet(BoardPlayerModelGet(player));

        if (id >= 0) {
            Hu3DData[id].motShiftWork.speed = 1.0f;
        }
    }
    HuPrcSleep(12);
    for (guard = 0; orb7TogezoMetal.state < 7 && guard < 120; guard++) {
        HuPrcVSleep();
    }
    Orb7GlowEffKill(glow);
    Orb7RingEffKill(ring);
    BoardPlayerMotionKill(player, poseMot);
    BoardPlayerMotionKill(player, kickMot);
    BoardPlayerMotionKill(player, hopMot);
    BoardPlayerMotionKill(player, flexMot);
    BoardPlayerMotionKill(player, jumpMot);
    BoardPlayerMotionKill(player, landMot);
}

/* ---- Zap (MBCapsuleBiriQMetal + BiriQMetalObjUpdate, BiriQEffAdd, BiriQExplodeEffAdd): three Zap balls
   come down circling the space (60 frames), the walker spins in surprise (60), then knocks them away one
   by one: a punch, a jump kick and a backward hop, sparks and rings at each, and hops back onto the space */
typedef struct {
    s16 mdl;
    s16 space;
    s32 state;
    s32 time;
    float delay;
    float ang;
    float tilt;
    float dist;
} ORB7BIRIQMETAL;

static ORB7BIRIQMETAL orb7BiriQMetal[3];

static void Orb7BiriQMetalObjUpdate(OMOBJ *obj)
{
    s32 k;
    ORB7BIRIQMETAL *w;
    Vec base;
    Vec a;
    Vec b;
    Vec p;
    float t;
    float s;
    float r;
    float h;
    float roll;
    s32 live = 0;

    for (k = 0; k < 3; k++) {
        w = &orb7BiriQMetal[k];
        if (BoardIsKill() || w->state >= 4) {
            if (!BoardIsKill() && w->mdl != -1) {
                BoardModelKill(w->mdl);
            }
            w->mdl = -1;
            w->state = 4;
            continue;
        }
        live++;
        if (w->state < 3) {
            w->ang += 10.0f;
            if (w->ang > 360.0f) {
                w->ang -= 360.0f;
            }
        }
        BoardSpacePosGet(0, w->space, &base);
        switch (w->state) {
            case 0:
                w->delay += 1.0f;
                if (w->delay >= 0.0f) {
                    w->delay = 0.0f;
                    w->time = 0;
                    w->state = 1;
                }
                break;
            case 1:
            case 2:
                t = (w->state == 1) ? ++w->time / 60.0f : 1.0f;
                s = sind(90.0f * t);
                r = 125.0f + 25.0f * cosd(90.0f * t);
                h = 200.0f * cosd(90.0f * t);
                p.x = base.x + r * sind(w->ang);
                p.y = base.y + 50.0f + h;
                p.z = base.z + r * cosd(w->ang);
                BoardModelPosSetV(w->mdl, &p);
                BoardModelScaleSet(w->mdl, s, s, s);
                BoardModelVisibilitySet(w->mdl, 1);
                if (w->state == 1 && t >= 1.0f) {
                    w->tilt = 90.0f + 90.0f * Orb7Rand();
                    w->dist = 100.0f * (2.5f + Orb7Rand());
                    w->time = 0;
                    w->state = 2;
                }
                break;
            case 3:
                t = ++w->time / 60.0f;
                s = cosd(90.0f * t);
                a.x = base.x + 125.0f * sind(w->ang);
                a.y = base.y + 50.0f;
                a.z = base.z + 125.0f * cosd(w->ang);
                b.x = base.x + w->dist * sind(w->ang);
                b.y = base.y + 100.0f;
                b.z = base.z + w->dist * cosd(w->ang);
                roll = (a.x > b.x) ? -w->tilt : w->tilt;
                Orb7VecChase(&a, &b, &p, t);
                p.y += 300.0f * sind(180.0f * t);
                BoardModelPosSetV(w->mdl, &p);
                BoardModelRotSet(w->mdl, 0.0f, 0.0f, roll * sind(90.0f * t));
                BoardModelScaleSet(w->mdl, s, s, s);
                if (t >= 1.0f) {
                    BoardModelKill(w->mdl);
                    w->mdl = -1;
                    w->time = 0;
                    w->state = 4;
                }
                break;
        }
    }
    if (live == 0) {
        omDelObjEx(boardObjMan, obj);
    }
}

/* BiriQEffAdd: 'num' blue-white sparks bursting from 100 above 'pos' */
static void Orb7BiriQSparkAdd(ORB7EFF *glow, Vec *pos, s32 num)
{
    s32 i;
    float el;
    float az;
    float spd;
    Vec p;
    Vec vel;
    GXColor c;

    for (i = 0; i < num; i++) {
        el = 180.0f * Orb7EffRand() - 90.0f;
        az = 360.0f * Orb7EffRand();
        spd = 100.0f * (0.21f * Orb7EffRand());
        p.x = pos->x + 50.0f * (Orb7EffRand() - 0.5f);
        p.y = pos->y + 100.0f + 50.0f * (Orb7EffRand() - 0.5f);
        p.z = pos->z + 50.0f * (Orb7EffRand() - 0.5f);
        vel.x = spd * sind(el) * sind(az);
        vel.y = spd * cosd(el);
        vel.z = spd * sind(el) * cosd(az);
        c.r = 64.0f + 63.0f * Orb7EffRand();
        c.g = 127.0f + 63.0f * Orb7EffRand();
        c.b = 192.0f + 63.0f * Orb7EffRand();
        c.a = 192.0f + 63.0f * Orb7EffRand();
        Orb7GlowEffAdd(glow, &p, &vel, 60.0f * (0.4f + 0.2f * Orb7EffRand()), &c, 100.0f * (0.4f + 0.2f * Orb7EffRand()),
            3.0f * (-0.5f + Orb7Rand()), 0.0f);
    }
}

/* BiriQExplodeEffAdd (types 1 and 2): a ring at a random tilt in a random colour */
static void Orb7BiriQRingAdd(ORB7EFF *ring, Vec *pos, s32 type)
{
    Vec rot;
    Vec sc;
    GXColor c;

    rot.x = 180.0f * Orb7EffRand();
    rot.y = 180.0f * Orb7EffRand();
    rot.z = 180.0f * Orb7EffRand();
    sc.x = 0.5f;
    sc.y = 2.5f;
    sc.z = 100.0f * (2.0f + 1.5f * Orb7EffRand());
    Orb7EffColorSet(&c, (s32)(Orb7EffRand() * 32767.0f));
    Orb7RingEffAdd(ring, pos, &rot, &sc, 1, 60.0f * (0.3f + 0.15f * Orb7EffRand()), type % 3, &c);
}

static void Orb7BiriQMetalHit(s32 k, ORB7EFF *glow, ORB7EFF *ring, s32 sparks)
{
    ORB7BIRIQMETAL *w = &orb7BiriQMetal[k];
    Vec p;

    if (w->state < 3) {
        w->time = 0;
        w->state = 3; /* MP7 steps 2 -> 3 */
    }
    Orb7FXPlay(0x460);
    if (w->mdl != -1) {
        BoardModelPosGet(w->mdl, &p);
        Orb7BiriQSparkAdd(glow, &p, sparks);
        Orb7BiriQRingAdd(ring, &p, 1);
        Orb7BiriQRingAdd(ring, &p, 2);
    }
}

/* one MP7 hop: 'frames' long, 'height' arc, turning to 'face'; 'at' frame switches the move */
static void Orb7MetalHop(s32 player, Vec *from, Vec *to, s32 frames, float height, float face, s32 at, s32 mot, BOOL back,
    s32 cur, float blend)
{
    Vec rot;
    Vec p;
    float t;
    s32 i;

    BoardPlayerRotGet(player, &rot);
    for (i = 1; i <= frames; i++) {
        t = (float)i / frames;
        Orb7VecChase(from, to, &p, t);
        p.y += height * sind(180.0f * t);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotYSet(player, Orb7AngleSumLerp(t, rot.y, face));
        if (i == at) {
            if (back) {
                Orb7PlayerShiftBack(player, mot, cur, 0.0f, 1.0f);
            }
            else {
                BoardPlayerMotionShiftSet(player, mot, 0.0f, blend, HU3D_MOTATTR_NONE);
            }
        }
        HuPrcVSleep();
    }
}

static void Orb7BiriQMetal(s32 player, s32 space)
{
    s32 surpriseMot = Orb7PlayerMotionCreate(player, 0x14);
    s32 kickMot = Orb7Mp7PlayerMotionCreate(player, 0xAA003B);
    s32 hopMot = Orb7Mp7PlayerMotionCreate(player, 0xB00008);
    s32 punchMot = Orb7Mp7PlayerMotionCreate(player, 0xB00005);
    s32 jumpMot = Orb7PlayerMotionCreate(player, 5);
    s32 landMot = Orb7PlayerMotionCreate(player, 6);
    ORB7EFF *ring = Orb7RingEffCreate();
    ORB7EFF *glow = Orb7GlowFireEffCreate();
    float ang0 = 360.0f * Orb7Rand();
    float face;
    s32 k;
    s32 guard;
    Vec base;
    Vec from;
    Vec to;
    BOOL objOk;
    s16 id;

    memset(orb7BiriQMetal, 0, sizeof(orb7BiriQMetal));
    for (k = 0; k < 3; k++) {
        orb7BiriQMetal[k].mdl = Orb7ModelCreate(0xF0049, NULL, 0);
        orb7BiriQMetal[k].space = space;
        orb7BiriQMetal[k].delay = -3.0f * k;
        orb7BiriQMetal[k].ang = ang0 + 120.0f * k;
        if (orb7BiriQMetal[k].mdl == -1) {
            orb7BiriQMetal[k].state = 4;
            continue;
        }
        BoardModelVisibilitySet(orb7BiriQMetal[k].mdl, 0);
        BoardModelMotionStart(orb7BiriQMetal[k].mdl, 0, HU3D_MOTATTR_LOOP);
        BoardModelLayerSet(orb7BiriQMetal[k].mdl, 3);
    }
    objOk = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7BiriQMetalObjUpdate) != NULL;
    if (!objOk) {
        for (k = 0; k < 3; k++) {
            if (orb7BiriQMetal[k].mdl != -1) {
                BoardModelKill(orb7BiriQMetal[k].mdl);
            }
            orb7BiriQMetal[k].mdl = -1;
            orb7BiriQMetal[k].state = 4;
        }
    }
    BoardPlayerMotionStart(player, surpriseMot, 0);
    BoardPlayerMotionSpeedSet(player, 3.0f);
    HuPrcSleep(60);
    BoardPlayerMotionSpeedSet(player, 1.0f);
    Orb7PlayerRotate(player, fmodf(orb7BiriQMetal[0].ang + 180.0f, 360.0f), 8);
    /* 1: a punch */
    BoardPlayerMotionShiftSet(player, punchMot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(10);
    Orb7BiriQMetalHit(0, glow, ring, 0x40);
    HuPrcSleep(12);
    /* 2: a jump kick */
    face = fmodf(orb7BiriQMetal[1].ang + 200.0f, 360.0f);
    BoardSpacePosGet(0, space, &base);
    from = base;
    to.x = base.x + 20.0f * sind(face);
    to.y = base.y + 50.0f;
    to.z = base.z + 20.0f * cosd(face);
    BoardPlayerMotionStart(player, jumpMot, 0);
    Orb7MetalHop(player, &from, &to, 20, 150.0f, face, 10, kickMot, FALSE, jumpMot, 3.0f);
    Orb7BiriQMetalHit(1, glow, ring, 0x40);
    /* 3: a backward hop */
    face = fmodf(orb7BiriQMetal[2].ang + 200.0f, 360.0f);
    BoardPlayerPosGet(player, &from);
    to.x = from.x + 20.0f * sind(face);
    to.y = from.y + 50.0f;
    to.z = from.z + 20.0f * cosd(face);
    BoardPlayerMotionShiftSet(player, jumpMot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    Orb7MetalHop(player, &from, &to, 20, 150.0f, face, 17, hopMot, TRUE, jumpMot, 0.0f);
    Orb7BiriQMetalHit(2, glow, ring, 0x7F);
    /* back onto the space */
    BoardPlayerPosGet(player, &from);
    BoardSpacePosGet(0, space, &base);
    Orb7MetalHop(player, &from, &base, 30, 250.0f, face, 24, landMot, FALSE, hopMot, 8.0f);
    BoardPlayerPosSetV(player, &base);
    HuPrcSleep(18);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    id = BoardModelIDGet(BoardPlayerModelGet(player));
    if (id >= 0) {
        Hu3DData[id].motShiftWork.speed = 1.0f;
    }
    HuPrcSleep(10);
    for (guard = 0; guard < 90; guard++) {
        if (orb7BiriQMetal[0].state >= 4 && orb7BiriQMetal[1].state >= 4 && orb7BiriQMetal[2].state >= 4) {
            break;
        }
        HuPrcVSleep();
    }
    Orb7GlowEffKill(glow);
    Orb7RingEffKill(ring);
    BoardPlayerMotionKill(player, surpriseMot);
    BoardPlayerMotionKill(player, kickMot);
    BoardPlayerMotionKill(player, hopMot);
    BoardPlayerMotionKill(player, punchMot);
    BoardPlayerMotionKill(player, jumpMot);
    BoardPlayerMotionKill(player, landMot);
}

/* ---- Tweester (MBCapsuleTumujiMetal): the swirl (0x48) opens on the space, the Tweester (0x45) rises under
   the walker and lifts it 250 (30 frames, move 0xAA0020), it bobs (60), jumps 500 above the space and
   stomps down (0xB00008), crushing the Tweester flat in 12 frames: dust, clang, the wind stops */
static void Orb7TumujiMetal(s32 player, s32 space)
{
    s32 rideMot = Orb7Mp7PlayerMotionCreate(player, 0xAA0020);
    s32 stompMot = Orb7Mp7PlayerMotionCreate(player, 0xB00008);
    s32 jumpMot = Orb7PlayerMotionCreate(player, 5);
    ORB7EFF *dust = Orb7ExplodeEffCreate();
    s16 mdl = Orb7ModelCreate(0xF0045, orb7TumujiMot, 2);
    s16 ring = Orb7ModelCreate(0xF0048, NULL, 0);
    s32 se;
    s32 i;
    Vec base;
    Vec top;
    Vec from;
    Vec p;
    float s;
    s16 id;

    BoardSpacePosGet(0, space, &base);
    if (mdl != -1) {
        BoardModelVisibilitySet(mdl, 0);
        BoardModelLayerSet(mdl, 3);
    }
    if (ring != -1) {
        BoardModelLayerSet(ring, 3);
        BoardModelPosSetV(ring, &base);
        BoardModelMotionStart(ring, 0, HU3D_MOTATTR_NONE);
        BoardModelMotionTimeSet(ring, 0.0f);
        BoardModelMotionSpeedSet(ring, 0.5f);
        BoardModelScaleSet(ring, 2.0f, 2.0f, 2.0f);
        BoardModelVisibilitySet(ring, 1);
    }
    HuPrcSleep(15);
    se = Orb7FXPlay(0x372);
    if (mdl != -1) {
        BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
        BoardModelPosSetV(mdl, &base);
        BoardModelScaleSet(mdl, 1.5f, 0.0f, 1.5f);
        BoardModelVisibilitySet(mdl, 1);
    }
    BoardPlayerMotionShiftSet(player, rideMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 1; i <= 30; i++) {
        float t = i / 30.0f;

        if (mdl != -1) {
            BoardModelScaleSet(mdl, 1.5f, 1.5f * sind(90.0f * t), 1.5f);
        }
        top = base;
        top.y += 250.0f;
        Orb7VecChase(&base, &top, &p, t);
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    BoardPlayerPosGet(player, &from);
    for (i = 1; i <= 60; i++) {
        p = from;
        p.y += 50.0f * sind(360.0f * (i / 60.0f));
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    BoardPlayerPosGet(player, &from);
    top = base;
    top.y += 500.0f;
    BoardPlayerMotionShiftSet(player, jumpMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 1; i <= 30; i++) {
        Orb7VecChase(&from, &top, &p, sind(90.0f * (i / 30.0f)));
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    BoardPlayerMotionStart(player, stompMot, 0);
    Orb7PlayerMotionWaitEnd(player);
    BoardPlayerPosGet(player, &from);
    for (i = 1; i <= 12; i++) {
        Orb7VecChase(&from, &base, &p, sind(90.0f * (i / 12.0f)));
        BoardPlayerPosSetV(player, &p);
        if (mdl != -1 && p.y < base.y + 180.0f) {
            s = 1.5f * ((p.y - base.y) / 180.0f);
            BoardModelScaleSet(mdl, s, s, s);
        }
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &base);
    if (mdl != -1) {
        BoardModelVisibilitySet(mdl, 0);
    }
    if (ring != -1) {
        BoardModelVisibilitySet(ring, 0);
    }
    Orb7DustHeavyAdd(dust, &base);
    Orb7FXPlay(0x460);
    omVibrate(player, 12, 4, 2);
    if (se >= 0) {
        HuAudFXStop(se);
    }
    HuPrcSleep(30);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    id = BoardModelIDGet(BoardPlayerModelGet(player));
    if (id >= 0) {
        Hu3DData[id].motShiftWork.speed = 1.0f;
    }
    HuPrcSleep(12);
    HuPrcSleep(30); /* the dust settles before its effect is freed */
    Orb7ExplodeEffKill(dust);
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
    if (ring != -1) {
        BoardModelKill(ring);
    }
    BoardPlayerMotionKill(player, rideMot);
    BoardPlayerMotionKill(player, stompMot);
    BoardPlayerMotionKill(player, jumpMot);
}

static float Orb7CharHeight(s32 player)
{
    /* MP7 charHeightTbl (MP7 character numbers): Luigi and Peach 135, Toad and Toadette 100, the rest 125 */
    static const float tbl[12] = { 125.0f, 135.0f, 135.0f, 125.0f, 125.0f, 125.0f, 125.0f, 100.0f, 125.0f, 100.0f, 125.0f, 125.0f };
    s32 chr = Mp7CharNo(GWPlayer[player].character);

    return (chr >= 0 && chr < 12) ? tbl[chr] : 125.0f;
}

/* ---- Thwomp (MBCapsuleDossunMetal): the Thwomp (0x44) comes down on the walker, who holds it up squashed to
   half height (0xAA0050), it shakes (60 frames), the walker pushes it up to full height (60), holds it (30),
   throws it (0xB0000B, 27): clang, and it flies off spinning (30) */
static void Orb7DossunMetal(s32 player, s32 space)
{
    s32 holdMot = Orb7Mp7PlayerMotionCreate(player, 0xAA0050);
    s32 throwMot = Orb7Mp7PlayerMotionCreate(player, 0xB0000B);
    float h = Orb7CharHeight(player);
    ORB7EFF *dust = Orb7ExplodeEffCreate();
    ORB7EFF *ring = Orb7RingEffCreate();
    ORB7EFF *glow = Orb7GlowEffCreate2();
    s16 mdl = Orb7ModelCreate(0xF0044, NULL, 0);
    s32 i;
    Vec base;
    Vec low;
    Vec high;
    Vec p;
    Vec rot;
    Vec sc;
    GXColor col = { 0xFF, 0xFF, 0x7F, 0xFF };
    float t;
    float w;
    s16 id;

    if (glow != NULL && glow != (ORB7EFF *)-1) {
        Orb7GlowEffAnimSet2(glow, 0x3A, 1, 1);
    }
    BoardSpacePosGet(0, space, &base);
    if (mdl != -1) {
        BoardModelMotionStart(mdl, 0, HU3D_MOTATTR_LOOP);
        BoardModelLayerSet(mdl, 3);
        BoardModelVisibilitySet(mdl, 0);
    }
    low = base;
    low.y += h / 3.0f;
    high = base;
    high.y += 1000.0f;
    for (i = 1; i <= 20; i++) {
        Orb7VecChase(&low, &high, &p, cosd(90.0f * (i / 20.0f)));
        if (mdl != -1) {
            BoardModelPosSetV(mdl, &p);
            BoardModelVisibilitySet(mdl, 1);
        }
        HuPrcVSleep();
    }
    Orb7FXPlay(0x332);
    Orb7FXPlay(0x331);
    BoardPlayerMotionStart(player, holdMot, HU3D_MOTATTR_LOOP);
    BoardPlayerScaleSet(player, 1.0f, 0.5f, 1.0f);
    BoardPlayerPosSetV(player, &base);
    BoardPlayerRotSet(player, 0.0f, 0.0f, 0.0f);
    Orb7DustHeavyAdd(dust, &base);
    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].space_curr == space) {
            omVibrate(i, 20, 7, 3);
        }
    }
    for (i = 0; i < 60; i++) {
        t = i / 60.0f;
        w = t * 2.5f * sind(1440.0f * t);
        if (mdl != -1) {
            BoardModelPosSetV(mdl, &low);
            BoardModelRotSet(mdl, w, 0.0f, w);
        }
        HuPrcVSleep();
    }
    for (i = 1; i <= 60; i++) {
        t = i / 60.0f;
        w = 2.5f * sind(1440.0f * t);
        p = base;
        p.y += h / 3.0f + t * (2.0f * h / 3.0f) + 100.0f * (0.025f + 0.1f * t) * sind(1440.0f * t);
        if (mdl != -1) {
            BoardModelPosSetV(mdl, &p);
            BoardModelRotSet(mdl, w, 0.0f, w);
        }
        BoardPlayerScaleSet(player, 1.0f, 0.5f + 0.5f * t, 1.0f);
        HuPrcVSleep();
    }
    for (i = 0; i < 30; i++) {
        t = i / 60.0f;
        w = 2.5f * sind(1440.0f * t);
        p = base;
        p.y += h + 12.5f * sind(720.0f * t);
        if (mdl != -1) {
            BoardModelPosSetV(mdl, &p);
            BoardModelRotSet(mdl, w, 0.0f, w);
        }
        HuPrcVSleep();
    }
    BoardPlayerScaleSet(player, 1.0f, 1.0f, 1.0f);
    BoardPlayerMotionShiftSet(player, throwMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    if (mdl != -1) {
        BoardModelPosGet(mdl, &low);
        high = low;
        high.y += 15.0f;
        for (i = 1; i <= 27; i++) {
            t = i / 27.0f;
            Orb7VecChase(&low, &high, &p, sind(90.0f * t));
            BoardModelPosSetV(mdl, &p);
            BoardModelRotSet(mdl, 20.0f * sind(360.0f * t), 0.0f, 0.0f);
            HuPrcVSleep();
        }
    }
    else {
        HuPrcSleep(27);
    }
    Orb7FXPlay(0x460);
    BoardPlayerPosGet(player, &p);
    p.y += 200.0f;
    p.x -= 20.0f;
    rot.x = -30.0f * Orb7Rand();
    rot.y = 90.0f * (-0.5f + Orb7Rand());
    rot.z = 0.0f;
    Orb7CoinGlowEffAdd(glow, &p, &rot);
    sc.x = 0.5f;
    sc.y = 3.0f;
    sc.z = 100.0f * (1.0f + 0.25f * Orb7Rand());
    Orb7RingEffAdd(ring, &p, &rot, &sc, 1, 30, 2, &col);
    omVibrate(player, 20, 7, 3);
    if (mdl != -1) {
        BoardModelPosGet(mdl, &low);
        high = low;
        high.y += 1000.0f;
        high.z -= 400.0f;
        for (i = 1; i <= 30; i++) {
            t = i / 30.0f;
            Orb7VecChase(&low, &high, &p, sind(90.0f * t));
            BoardModelPosSetV(mdl, &p);
            BoardModelRotSet(mdl, -90.0f * t, 720.0f * t, 0.0f);
            HuPrcVSleep();
        }
        BoardModelVisibilitySet(mdl, 0);
    }
    HuPrcSleep(18);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    id = BoardModelIDGet(BoardPlayerModelGet(player));
    if (id >= 0) {
        Hu3DData[id].motShiftWork.speed = 1.0f;
    }
    HuPrcSleep(12);
    Orb7ExplodeEffKill(dust);
    Orb7RingEffKill(ring);
    Orb7GlowEffKill(glow);
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
    BoardPlayerMotionKill(player, holdMot);
    BoardPlayerMotionKill(player, throwMot);
}

/* ---- Warp Pipe (MBCapsuleDokanMetal): the pipe (0x4F) pops up under the walker and lifts it (30 frames), it
   sinks into the pipe top (0x15, sound 0x459, 45), the pipe strains and shakes (0x461, 60), the walker
   stands back on the space in the metal pose (move 7 from frame 25): dust, clang, the pipe flies off (30) */
static void Orb7DokanMetal(s32 player, s32 space)
{
    s32 rideMot = Orb7PlayerMotionCreate(player, 0x19);
    s32 sinkMot = Orb7PlayerMotionCreate(player, 0x15);
    s32 flexMot = Orb7PlayerMotionCreate(player, 7);
    ORB7EFF *dust = Orb7ExplodeEffCreate();
    s16 mdl = Orb7ModelCreate(0xF004F, NULL, 0);
    s32 i;
    Vec base;
    Vec high;
    Vec p;
    float t;
    float s;
    s16 id;

    BoardSpacePosGet(0, space, &base);
    if (mdl != -1) {
        BoardModelLayerSet(mdl, 3);
        BoardModelPosSetV(mdl, &base);
        BoardModelScaleSet(mdl, 0.0f, 0.0f, 0.0f);
    }
    BoardPlayerMotionShiftSet(player, rideMot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        s = sind(90.0f * t) + sind(180.0f * t);
        if (mdl != -1) {
            BoardModelScaleSet(mdl, s, s, s);
        }
        p = base;
        p.y += 100.0f * s;
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, sinkMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    Orb7FXPlay(0x459);
    for (i = 1; i <= 45; i++) {
        p = base;
        p.y += 100.0f - 50.0f * sind(90.0f * (i / 45.0f));
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    Orb7FXPlay(0x461);
    for (i = 1; i <= 60; i++) {
        t = i / 60.0f;
        if (mdl != -1) {
            BoardModelRotSet(mdl, t * 10.0f * sind(1440.0f * t), 0.0f, t * -10.0f * sind(1440.0f * t));
        }
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &base);
    BoardPlayerMotionStart(player, flexMot, 0);
    BoardPlayerMotionTimeSet(player, 25.0f);
    Orb7DustHeavyAdd(dust, &base);
    Orb7DustHeavyAdd(dust, &base);
    Orb7FXPlay(0x460);
    omVibrate(player, 12, 4, 2);
    high = base;
    high.y += 1000.0f;
    high.z -= 400.0f;
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        if (mdl != -1) {
            Orb7VecChase(&base, &high, &p, sind(90.0f * t));
            BoardModelPosSetV(mdl, &p);
            BoardModelRotSet(mdl, -90.0f * t, 720.0f * t, 0.0f);
        }
        HuPrcVSleep();
    }
    if (mdl != -1) {
        BoardModelVisibilitySet(mdl, 0);
    }
    HuPrcSleep(18);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    id = BoardModelIDGet(BoardPlayerModelGet(player));
    if (id >= 0) {
        Hu3DData[id].motShiftWork.speed = 1.0f;
    }
    HuPrcSleep(12);
    Orb7ExplodeEffKill(dust);
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
    BoardPlayerMotionKill(player, rideMot);
    BoardPlayerMotionKill(player, sinkMot);
    BoardPlayerMotionKill(player, flexMot);
}

/* ---- Bob-omb (MBCapsuleBomheiMetal + BomheiMetalObjUpdate): the Bob-omb (0x41, fuse 0x43 on itemhook_C) drops
   from 1000 to 200 above the space (45 frames) and hops toward the walker (60); the walker strikes the metal
   pose (clang), takes out a bat (0x58, in the right hand), winds up (0xAA0051) and swings (0xAA0052 at 1.25):
   sparks + a ring, the Bob-omb flies off (24) and explodes far away (0x42, sound 0x323) */
typedef struct {
    s16 mdl;
    s16 space;
    s32 state;
    s32 time;
    s32 player;
} ORB7BOMHEIMETAL;

static ORB7BOMHEIMETAL orb7BomheiMetal;

static void Orb7BomheiMetalObjUpdate(OMOBJ *obj)
{
    /* MP7 effectHeightTbl (MP7 character numbers) */
    static const float effH[12] = { 25.0f, 25.0f, 35.0f, 25.0f, 25.0f, 35.0f, 40.0f, 0.0f, 25.0f, 0.0f, 25.0f, 25.0f };
    ORB7BOMHEIMETAL *w = &orb7BomheiMetal;
    Vec base;
    Vec a;
    Vec b;
    Vec p;
    float t;
    s32 chr;

    if (BoardIsKill() || w->state >= 4) {
        w->state = 4;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    BoardSpacePosGet(0, w->space, &base);
    switch (w->state) {
        case 0:
            a = base;
            a.y += 1000.0f;
            b = base;
            b.y += 200.0f;
            t = ++w->time / 45.0f;
            Orb7VecChase(&a, &b, &p, t * t);
            BoardModelPosSetV(w->mdl, &p);
            BoardModelVisibilitySet(w->mdl, 1);
            break;
        case 1:
            chr = Mp7CharNo(GWPlayer[w->player].character);
            a = base;
            a.y += 200.0f;
            b = base;
            b.x -= 75.0f;
            b.y += (chr >= 0 && chr < 12) ? effH[chr] : 25.0f;
            b.z += 45.0f;
            t = ++w->time / 60.0f;
            Orb7VecChase(&a, &b, &p, t);
            p.y += 450.0f * sind(180.0f * t);
            BoardModelPosSetV(w->mdl, &p);
            BoardModelRotSet(w->mdl, 0.0f, 360.0f * t, 0.0f);
            break;
        case 2:
            a = base;
            a.x -= 75.0f;
            a.y += 75.0f;
            b = base;
            b.y += 600.0f;
            b.z += 700.0f;
            b.x += ((GWSystem.turn + GWPlayer[w->player].space_curr) & 1) ? 150.0f : -150.0f;
            t = ++w->time / 24.0f;
            Orb7VecChase(&a, &b, &p, sind(90.0f * t));
            p.y += 150.0f * sind(180.0f * t);
            BoardModelPosSetV(w->mdl, &p);
            BoardModelRotSet(w->mdl, 45.0f * t, 720.0f * t, 0.0f);
            break;
        default:
            BoardModelVisibilitySet(w->mdl, 0);
            w->state = 4;
            return;
    }
    if (t >= 1.0f) {
        w->time = 0;
        w->state++;
    }
}

static void Orb7BomheiMetalSparks(ORB7EFF *glow, Vec *pos, Vec *rot)
{
    /* MBCapsuleBomheiGlowEffAdd: 32 sparks in a ring, colours from the effect table, falling slowly */
    Mtx m;
    Vec vel;
    GXColor c;
    float ang;
    float pitch;
    float speed;
    float life;
    s32 i;

    if (glow == NULL || glow == (ORB7EFF *)-1) {
        return;
    }
    mtxRot(m, rot->x, rot->y, rot->z);
    for (i = 0; i < 32; i++) {
        ang = 45.0f * i + 10.0f * (-0.5f + Orb7Rand());
        pitch = (i & 1) ? 10.0f * Orb7Rand() : -10.0f * Orb7Rand();
        speed = 5.0f * (0.5f + Orb7Rand());
        vel.x = speed * (cosd(pitch) * sind(ang));
        vel.y = speed * sind(pitch);
        vel.z = speed * (cosd(pitch) * cosd(ang));
        MTXMultVec(m, &vel, &vel);
        Orb7EffColorSet(&c, BoardRandMod(0x8000));
        c.a = 64.0f + 64.0f * Orb7Rand();
        life = 60.0f * (0.5f + 0.25f * Orb7Rand());
        Orb7GlowEffAdd(glow, pos, &vel, (s32)life, &c, 100.0f * (0.5f + 0.3f * Orb7Rand()), 0.0f, 0.08166667f);
    }
}

/* MP7 CharModelItemHookGet(.., 1): the left hand; models without "a-itemhook-l" use their right */
static char *Orb7LeftHookGet(s32 player)
{
    s16 id = BoardModelIDGet(BoardPlayerModelGet(player));
    HSFOBJECT *obj;
    s32 j;

    if (id >= 0 && Hu3DData[id].hsf != NULL) {
        for (j = 0, obj = Hu3DData[id].hsf->object; j < Hu3DData[id].hsf->objectNum; j++, obj++) {
            if (obj->constData != NULL && strcmp(obj->name, MakeObjectName("a-itemhook-l")) == 0) {
                return "a-itemhook-l";
            }
        }
    }
    return Orb7HandHookGet(player);
}

/* BomheiMetalGlowCreate / Update: one glint (MP7 board.bin 0x81 sparkle, white) at the tip of the bat
   ((0, 0, 135) in the hand), size 2 * 100 * sin(180 t) over 27 frames, turning 2.5 deg a frame, shape
   swapped at random every 5 frames */
typedef struct {
    s16 mdl;
    s16 player;
    s16 time;
    s16 patTime;
    char *hook;
    ANIMDATA *anim;
    Vec ofs;
} ORB7BOMHEIGLOW;

static ORB7BOMHEIGLOW orb7BomheiGlow;

static void Orb7BomheiGlowPosSet(ORB7BOMHEIGLOW *w, Vec *out)
{
    s16 id = BoardModelIDGet(BoardPlayerModelGet(w->player));
    Mtx m;

    *out = w->ofs;
    if (id >= 0 && w->hook != NULL) {
        PSMTXIdentity(m);
        Hu3DModelObjMtxGet(id, w->hook, m);
        PSMTXMultVec(m, &w->ofs, out);
    }
}

static void Orb7BomheiGlowUpdate(OMOBJ *obj)
{
    ORB7BOMHEIGLOW *w = &orb7BomheiGlow;
    ORB7EFFPART *part;
    float t;

    if (BoardIsKill() || w->mdl < 0 || w->time >= 27) {
        if (w->mdl >= 0 && !BoardIsKill()) {
            Hu3DModelKill(w->mdl);
        }
        w->mdl = -1;
        Orb7AnimKill(w->anim);
        w->anim = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    part = Orb7EffDataGet(w->mdl)->part;
    Orb7BomheiGlowPosSet(w, &part->pos);
    w->time++;
    t = w->time / 27.0f;
    part->scale = 2.0f * (100.0f * sind(180.0f * t));
    part->f14 += 2.5f;
    part->rot.z = MTXDegToRad(part->f14);
    if (++w->patTime >= 5) {
        part->pat = (w->anim->patNum > 1) ? BoardRandMod(2) : 0;
        w->patTime = 0;
    }
}

static void Orb7BomheiGlowCreate(s32 player, char *hook, Vec *ofs)
{
    ORB7BOMHEIGLOW *w = &orb7BomheiGlow;
    ORB7EFFPART *part;

    if (w->anim != NULL) {
        return; /* one at a time */
    }
    memset(w, 0, sizeof(ORB7BOMHEIGLOW));
    w->mdl = -1;
    if (!Orb7FileHas(ORB7_FILE_METAL_SPARK)) {
        return;
    }
    w->anim = Orb7AnimRead(ORB7_FILE_METAL_SPARK);
    if (w->anim == NULL) {
        return;
    }
    w->mdl = Orb7SparkEffCreate(w->anim, 1);
    if (w->mdl < 0) {
        Orb7AnimKill(w->anim);
        w->anim = NULL;
        return;
    }
    w->player = player;
    w->hook = hook;
    w->ofs = *ofs;
    part = Orb7EffDataGet(w->mdl)->part;
    part->active = 1;
    part->scale = 0.0f;
    part->color.r = part->color.g = part->color.b = part->color.a = 0xFF;
    part->f14 = 360.0f * Orb7Rand();
    part->rot.z = MTXDegToRad(part->f14);
    part->pat = (w->anim->patNum > 1) ? BoardRandMod(2) : 0;
    Orb7BomheiGlowPosSet(w, &part->pos);
    if (omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7BomheiGlowUpdate) == NULL) {
        Hu3DModelKill(w->mdl);
        w->mdl = -1;
        Orb7AnimKill(w->anim);
        w->anim = NULL;
    }
}

static void Orb7BomheiMetal(s32 player, s32 space)
{
    s32 poseMot = Orb7Mp7PlayerMotionCreate(player, 0xB00019);
    s32 windMot = Orb7Mp7PlayerMotionCreate(player, 0xAA0051);
    s32 swingMot = Orb7Mp7PlayerMotionCreate(player, 0xAA0052);
    s32 flexMot = Orb7PlayerMotionCreate(player, 7);
    s16 bat = Orb7ModelCreate(0xF0058, NULL, 0);
    s16 bomb = Orb7ModelCreate(0xF0041, NULL, 0);
    s16 fuse = Orb7ModelCreate(0xF0043, NULL, 0);
    s16 boom = -1;
    ORB7EFF *glow = Orb7GlowEffCreate2();
    ORB7EFF *ring = Orb7RingEffCreate();
    s16 playerMdl = BoardPlayerModelGet(player);
    char *hook = NULL;
    s32 i;
    s32 guard;
    Vec p;
    Vec rot;
    Vec sc;
    GXColor col = { 0xFF, 0xFF, 0x7F, 0xFF };
    float s;
    s16 id;

    if (glow != NULL && glow != (ORB7EFF *)-1) {
        Orb7GlowEffAnimSet2(glow, 0x3A, 1, 1);
    }
    if (bat != -1) {
        BoardModelVisibilitySet(bat, 0);
    }
    memset(&orb7BomheiMetal, 0, sizeof(orb7BomheiMetal));
    orb7BomheiMetal.space = space;
    orb7BomheiMetal.player = player;
    orb7BomheiMetal.mdl = bomb;
    orb7BomheiMetal.state = 4;
    if (bomb != -1) {
        BoardModelLayerSet(bomb, 3);
        BoardModelMotionStart(bomb, 0, HU3D_MOTATTR_LOOP);
        BoardModelVisibilitySet(bomb, 0);
        if (fuse != -1) {
            BoardModelMotionStart(fuse, 0, HU3D_MOTATTR_LOOP);
            BoardModelLayerSet(fuse, 5);
            BoardModelHookSet(bomb, "itemhook_C", fuse);
        }
        orb7BomheiMetal.state = 0;
        if (omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7BomheiMetalObjUpdate) == NULL) {
            orb7BomheiMetal.state = 4;
        }
    }
    BoardPlayerMotionStart(player, poseMot, 0);
    HuPrcSleep(15);
    BoardPlayerMotionStart(player, flexMot, 0);
    HuPrcSleep(27);
    Orb7FXPlay(0x460);
    BoardPlayerPosGet(player, &p);
    p.y += 200.0f;
    p.x -= 20.0f;
    rot.x = -30.0f * Orb7Rand();
    rot.y = 90.0f * (-0.5f + Orb7Rand());
    rot.z = 0.0f;
    Orb7CoinGlowEffAdd(glow, &p, &rot);
    sc.x = 0.5f;
    sc.y = 3.0f;
    sc.z = 100.0f * (1.0f + 0.25f * Orb7Rand());
    Orb7RingEffAdd(ring, &p, &rot, &sc, 1, 30, 2, &col);
    for (guard = 0; guard < 300 && BoardPlayerMotionTimeGet(player) < BoardPlayerMotionMaxTimeGet(player) - 15.0f; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, windMot, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    if (bat != -1) {
        hook = Orb7LeftHookGet(player); /* MP7 CharModelItemHookGet(.., 1) */
        if (hook != NULL) {
            BoardModelHookSet(playerMdl, hook, bat);
        }
        BoardModelVisibilitySet(bat, 1);
        for (i = 1; i <= 10; i++) {
            s = i / 10.0f;
            BoardModelScaleSet(bat, s, s, s);
            HuPrcVSleep();
        }
        if (hook != NULL) {
            Vec tip = { 0.0f, 0.0f, 135.0f };

            Orb7BomheiGlowCreate(player, hook, &tip); /* MP7 BomheiMetalGlowCreate */
        }
    }
    else {
        HuPrcSleep(10);
    }
    HuPrcSleep(21);
    BoardPlayerMotionStart(player, swingMot, 0);
    BoardPlayerMotionSpeedSet(player, 1.25f);
    HuPrcSleep(7);
    Orb7FXPlay(0x462);
    BoardPlayerPosGet(player, &p);
    p.y += 50.0f;
    p.x -= 75.0f;
    p.z -= 35.0f;
    rot.x = -45.0f * Orb7Rand();
    rot.y = 90.0f * (-0.5f + Orb7Rand());
    rot.z = 0.0f;
    Orb7BomheiMetalSparks(glow, &p, &rot);
    rot.x = -45.0f * Orb7Rand();
    rot.y = 90.0f * (-0.5f + Orb7Rand());
    Orb7BomheiMetalSparks(glow, &p, &rot);
    rot.x = -30.0f * Orb7Rand();
    rot.y = 90.0f * (-0.5f + Orb7Rand());
    sc.z = 100.0f * (1.0f + 0.25f * Orb7Rand());
    Orb7RingEffAdd(ring, &p, &rot, &sc, 1, 30, 2, &col);
    omVibrate(player, 12, 4, 2);
    for (guard = 0; orb7BomheiMetal.state < 4 && guard < 300; guard++) {
        HuPrcVSleep();
    }
    orb7BomheiMetal.state = 4; /* the object lets go of the Bob-omb before it is freed below */
    Orb7FXPlay(0x323);
    boom = Orb7ModelCreate(0xF0042, NULL, 0);
    if (boom != -1) {
        BoardModelLayerSet(boom, 3);
        BoardModelScaleSet(boom, 1.2f, 1.2f, 1.2f);
        BoardModelMotionStart(boom, 0, HU3D_MOTATTR_NONE);
        BoardModelMotionTimeSet(boom, 5.0f);
        BoardModelMotionSpeedSet(boom, 1.0f);
        if (bomb != -1) {
            BoardModelPosGet(bomb, &p);
        }
        else {
            BoardSpacePosGet(0, space, &p);
        }
        p.y -= 100.0f;
        BoardModelPosSetV(boom, &p);
    }
    HuPrcSleep(60);
    BoardPlayerMotionSpeedSet(player, 1.0f);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    id = BoardModelIDGet(playerMdl);
    if (id >= 0) {
        Hu3DData[id].motShiftWork.speed = 1.0f;
    }
    if (bat != -1) {
        for (i = 1; i <= 8; i++) {
            s = 1.0f - i * 0.125f;
            BoardModelScaleSet(bat, s, s, s);
            HuPrcVSleep();
        }
        if (hook != NULL) {
            BoardModelHookObjReset(playerMdl, hook);
        }
        BoardModelVisibilitySet(bat, 0);
        BoardModelKill(bat);
    }
    if (bomb != -1) {
        if (fuse != -1) {
            BoardModelHookReset(bomb);
        }
        BoardModelKill(bomb);
    }
    if (fuse != -1) {
        BoardModelKill(fuse);
    }
    if (boom != -1) {
        BoardModelKill(boom);
    }
    Orb7GlowEffKill(glow);
    Orb7RingEffKill(ring);
    BoardPlayerMotionKill(player, poseMot);
    BoardPlayerMotionKill(player, windMot);
    BoardPlayerMotionKill(player, swingMot);
    BoardPlayerMotionKill(player, flexMot);
}

/* MBCapsuleTrapCall with the walker made of metal: the roadblock's metal scene; nothing is taken */
void Orb7TrapMetalExec(s32 player, s32 orb, s32 space)
{
    if (player < 0 || player > 3) {
        return;
    }
    switch (orb) {
        case ORB_SPINY:
            Orb7TogezoMetal(player, space);
            break;
        case ORB_ZAP:
            Orb7BiriQMetal(player, space);
            break;
        case ORB_TWEESTER:
            Orb7TumujiMetal(player, space);
            break;
        case ORB_THWOMP:
            Orb7DossunMetal(player, space);
            break;
        case ORB_WARP_PIPE:
            Orb7DokanMetal(player, space);
            break;
        case ORB_BOBOMB:
            Orb7BomheiMetal(player, space);
            break;
        default:
            break;
    }
}


/* =====================================================================================================
 * ---- Fireball (capspecial.c MBSpFireStart / MBSpFireMain / MBSpFireEnd, SpFireRing*, SpFireObj*,
 * capmain.c MBCapsuleFireEff*): while the orb is on, two flames circle the walker; each rival on a space
 * passed is shot with a fireball (move 0x11, sound 0x44F) and loses up to 10 coins; at the end of the move
 * the walker gets them all (move 9, = MP4's happy move 12 with the character's voice).
 * ===================================================================================================== */

typedef struct {
    s16 mdl;
    s16 pad;
    s32 num;
    s32 slot;
    ANIMDATA *anim;
} ORB7FIREWORK;

static ORB7EFF *orb7FireObj[ORB7_EFF_SLOTS];

static void Orb7FireEffUpdate(OMOBJ *obj)
{
    ORB7FIREWORK *work = obj->data;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;

    if (BoardIsKill() || orb7FireObj[work->slot] == ORB7_EFF_DEAD) {
        Hu3DModelKill(work->mdl);
        work->mdl = -1;
        Orb7AnimKill(work->anim);
        work->anim = NULL;
        orb7FireObj[work->slot] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (work->num <= 0) {
        Hu3DModelAttrSet(work->mdl, HU3D_ATTR_DISPOFF);
        return;
    }
    Hu3DModelAttrReset(work->mdl, HU3D_ATTR_DISPOFF);
    data = Orb7EffDataGet(work->mdl);
    part = data->part;
    for (i = 0; i < data->num; i++, part++) {
        if (part->active == 0) {
            continue;
        }
        part->pos.x += part->vel.x;
        part->pos.y += part->vel.y;
        part->pos.z += part->vel.z;
        if (part->f24 != 0.0f) {
            part->vel.y -= part->f24;
        }
        part->f18 -= part->f1C;
        part->color.a = part->f14 * part->f18;
        part->rot.z += part->f28;
        part->color2.a = (part->mode == 0) ? 127.0f * part->f18 * part->f18 : 127.0f * part->f18;
        if (part->f18 <= 0.0f) {
            part->active = 0;
            part->pat = 0;
            part->mode = 0;
            part->scale = 0.0f;
            work->num--;
        }
    }
}

static ORB7EFF *Orb7FireEffCreate(void)
{
    ORB7EFF *obj;
    ORB7FIREWORK *work;
    ORB7EFFDATA *data;
    s32 slot = Orb7SlotFind(orb7FireObj, NULL);

    if (slot < 0) {
        return NULL;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7FireEffUpdate);
    if (obj == NULL) {
        return NULL;
    }
    orb7FireObj[slot] = obj;
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7FIREWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(ORB7FIREWORK));
    work->anim = Orb7AnimRead(0x39);
    work->mdl = Orb7EffCreate(work->anim, 0x100);
    Hu3DModelLayerSet(work->mdl, 5);
    Hu3DModelAttrSet(work->mdl, HU3D_ATTR_DISPOFF);
    work->slot = slot;
    data = Orb7EffDataGet(work->mdl);
    data->blend = 0;
    data->attr = ORB7_EFF_NOTEX;
    Orb7EffVertexCreate(work->mdl);
    return obj;
}

static void Orb7FireEffKill(ORB7EFF *obj)
{
    s32 slot;

    if (obj == NULL || obj == ORB7_EFF_DEAD) {
        return;
    }
    slot = Orb7SlotFind(orb7FireObj, obj);
    if (slot >= 0) {
        orb7FireObj[slot] = ORB7_EFF_DEAD;
    }
}

/* MBCapsuleFireEffAdd (type 0 runs on into type 1's colours, as MP7) */
static s32 Orb7FireEffAdd(ORB7EFF *obj, Vec *pos, Vec *vel, s32 life, s32 type, float scale, float rotSpeed, float gravity)
{
    ORB7FIREWORK *work;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    s32 i;

    if (obj == NULL || obj == ORB7_EFF_DEAD || Orb7SlotFind(orb7FireObj, obj) < 0) {
        return -1;
    }
    work = obj->data;
    data = Orb7EffDataGet(work->mdl);
    part = data->part;
    for (i = 0; i < data->num; i++, part++) {
        if (part->active == 0) {
            break;
        }
    }
    if (i >= data->num) {
        return -1;
    }
    part->active = 1;
    part->mode = 0;
    part->time = 0;
    part->pos = *pos;
    part->vel = *vel;
    part->f18 = 1.0f;
    part->f1C = (life > 1) ? 1.0f / life : 1.0f;
    part->f24 = gravity;
    part->f28 = rotSpeed;
    part->color.r = 192.0f + 64.0f * Orb7EffRand();
    part->color.g = 127.0f + 64.0f * Orb7EffRand();
    part->color.b = 64.0f + 64.0f * Orb7EffRand();
    part->f14 = 192.0f + 64.0f * Orb7EffRand();
    part->color.a = part->f14;
    part->color2.r = 0xFF;
    part->color2.g = 192.0f + 32.0f * Orb7EffRand();
    part->color2.b = 128.0f + 32.0f * Orb7EffRand();
    part->color2.a = 0x80;
    part->scale = scale;
    part->rot.z = 360.0f * Orb7EffRand();
    part->pat = 0;
    (void)type;
    work->num++;
    return i;
}

static void Orb7FireEffAddMulti(ORB7EFF *obj, Vec *at, s32 life, s32 type, float scale, float spread)
{
    Vec p;
    Vec vel;

    p.x = at->x + spread * (Orb7EffRand() - 0.5f);
    p.y = at->y + spread * (Orb7EffRand() - 0.5f);
    p.z = at->z + spread * (Orb7EffRand() - 0.5f);
    vel.x = 10.0f * (Orb7EffRand() - 0.5f);
    vel.z = 10.0f * (Orb7EffRand() - 0.5f);
    vel.y = 10.0f * (1.0f + 0.5f * Orb7EffRand());
    Orb7FireEffAdd(obj, &p, &vel, life, type, scale, 5.0f * (Orb7EffRand() - 0.5f), 0.0f);
}

/* SpFireEffAdd / SpFireExplodeEffAdd: orange glow sparks */
static void Orb7SpFireSparkAdd(ORB7EFF *glow, Vec *at, float spread)
{
    Vec p;
    Vec vel = { 0.0f, 0.0f, 0.0f };
    GXColor c;

    p.x = at->x + spread * (Orb7EffRand() - 0.5f);
    p.y = at->y + spread * (Orb7EffRand() - 0.5f);
    p.z = at->z + spread * (Orb7EffRand() - 0.5f);
    c.r = 192.0f + 63.0f * Orb7EffRand();
    c.g = 128.0f + 63.0f * Orb7EffRand();
    c.b = 0x40;
    c.a = 127.0f + 63.0f * Orb7EffRand();
    Orb7GlowEffAdd(glow, &p, &vel, 60.0f * (0.5f + 0.1f * Orb7Rand()), &c, 100.0f * (0.3f + 0.2f * Orb7EffRand()),
        3.0f * (Orb7EffRand() - 0.5f), -0.8166667f);
}

static void Orb7SpFireExplodeAdd(ORB7EFF *glow, Vec *at)
{
    s32 i;
    float el;
    float az;
    float spd;
    Vec p;
    Vec vel;
    GXColor c;

    for (i = 0; i < 16; i++) {
        el = 45.0f * Orb7EffRand();
        az = 360.0f * Orb7EffRand();
        spd = 100.0f * (0.21f * Orb7Rand());
        p.x = at->x + 50.0f * (Orb7EffRand() - 0.5f);
        p.y = at->y + 50.0f * (Orb7EffRand() - 0.5f);
        p.z = at->z + 50.0f * (Orb7EffRand() - 0.5f);
        vel.x = spd * sind(el) * sind(az);
        vel.y = spd * cosd(el);
        vel.z = spd * sind(el) * cosd(az);
        c.r = 192.0f + 63.0f * Orb7EffRand();
        c.g = 128.0f + 63.0f * Orb7EffRand();
        c.b = 0x40;
        c.a = 127.0f + 63.0f * Orb7EffRand();
        Orb7GlowEffAdd(glow, &p, &vel, 60.0f * (0.5f + 0.1f * Orb7EffRand()), &c, 100.0f * (0.4f + 0.3f * Orb7EffRand()),
            3.0f * (Orb7EffRand() - 0.5f), 0.0f);
    }
}

/* SpFireRing: two flames 100 out from the walker (100 up), circling 10 degrees a frame, tilting 30 */
typedef struct {
    s32 player;
    s32 time;
    s32 state;
    float radius;
    Vec pos;
    Vec rot;
    ORB7EFF *fire;
    ORB7EFF *glow;
    BOOL stop;
} ORB7SPFIRERING;

static OMOBJ *orb7SpFireRingObj;
static ORB7SPFIRERING orb7SpFireRing;
static s32 orb7SpFireCoin[4];
static u8 orb7SpFireOn[4];
static s32 orb7SpFireShockMot[4];

static void Orb7SpFireRingUpdate(OMOBJ *obj)
{
    ORB7SPFIRERING *w = &orb7SpFireRing;
    float k = 1.0f;
    float t;
    Mtx m;
    Vec a;
    Vec b;
    s32 i;
    s32 j;

    if (BoardIsKill() || w->state >= 3) {
        if (!BoardIsKill()) {
            Orb7FireEffKill(w->fire);
            Orb7GlowEffKill(w->glow);
        }
        w->fire = NULL;
        w->glow = NULL;
        orb7SpFireRingObj = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    BoardPlayerPosGet(w->player, &w->pos);
    w->pos.y += 100.0f;
    w->rot.y += 10.0f;
    if (w->rot.y >= 360.0f) {
        w->rot.y -= 360.0f;
    }
    switch (w->state) {
        case 0:
            t = ++w->time / 60.0f;
            w->radius = 100.0f * sind(90.0f * t);
            k = 0.5f + 0.5f * sind(90.0f * t);
            if (t >= 1.0f) {
                w->state = 1;
                w->time = 0;
            }
            break;
        case 1:
            if (++w->time > 360) {
                w->time -= 360;
            }
            w->rot.x = 30.0f * sind((float)w->time);
            if (w->stop) {
                w->state = 2;
                w->time = 0;
            }
            break;
        default:
            t = ++w->time / 60.0f;
            w->radius = 100.0f * cosd(90.0f * t);
            k = cosd(90.0f * t);
            if (t >= 1.0f) {
                w->state = 3;
            }
            break;
    }
    if (BoardModelVisibilityGet(BoardPlayerModelGet(w->player))) {
        mtxRot(m, w->rot.x, w->rot.y, w->rot.z);
        a.x = 0.0f;
        a.y = 0.0f;
        a.z = w->radius;
        MTXMultVec(m, &a, &a);
        PSVECAdd(&a, &w->pos, &a);
        b.x = 0.0f;
        b.y = 0.0f;
        b.z = -w->radius;
        MTXMultVec(m, &b, &b);
        PSVECAdd(&b, &w->pos, &b);
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 1.0f + 2.0f * k; j++) {
                Orb7FireEffAddMulti(w->fire, i ? &b : &a, 10.0f * k, 0, 65.0f * k, 25.0f * k);
            }
        }
    }
}

/* MBSpFireStart: the flames come out (the walk starts) */
void Orb7SpFireStart(s32 player)
{
    s32 i;
    s32 guard;

    if (player < 0 || player > 3) {
        return;
    }
    if (orb7SpFireRingObj != NULL) {
        /* a move that never reached its landing left the flames on: put them out first */
        orb7SpFireRing.stop = TRUE;
        for (i = 0; i < 4; i++) {
            orb7SpFireOn[i] = 0;
        }
        for (guard = 0; orb7SpFireRingObj != NULL && guard < 90; guard++) {
            HuPrcVSleep();
        }
        if (orb7SpFireRingObj != NULL) {
            return;
        }
    }
    orb7SpFireCoin[player] = 0;
    orb7SpFireOn[player] = 1;
    memset(&orb7SpFireRing, 0, sizeof(orb7SpFireRing));
    orb7SpFireRing.player = player;
    orb7SpFireRing.fire = Orb7FireEffCreate();
    orb7SpFireRing.glow = Orb7GlowEffCreate();
    if (orb7SpFireRing.glow != NULL) {
        Orb7GlowEffAnimSet2(orb7SpFireRing.glow, 0x39, 1, 1);
    }
    orb7SpFireRingObj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7SpFireRingUpdate);
    if (orb7SpFireRingObj == NULL) {
        Orb7FireEffKill(orb7SpFireRing.fire);
        Orb7GlowEffKill(orb7SpFireRing.glow);
    }
}

/* SpFireObj: the fireball charges in the right hand ('charge' frames), flies 18 frames in an arc to the
   space, bursts there in a ring of flames (30) */
typedef struct {
    s32 player;
    s32 state;
    s32 time;
    s32 charge;
    Vec from;
    Vec to;
    BOOL done;
} ORB7SPFIREBALL;

static ORB7SPFIREBALL orb7SpFireBall;

static void Orb7SpFireBallUpdate(OMOBJ *obj)
{
    ORB7SPFIREBALL *w = &orb7SpFireBall;
    ORB7EFF *fire = orb7SpFireRing.fire;
    ORB7EFF *glow = orb7SpFireRing.glow;
    char *hook;
    Vec p;
    Vec d;
    Vec vel;
    float t;
    float f;
    float h;
    float ang;
    float ofs;
    s32 n;
    s32 i;

    if (BoardIsKill() || w->done || orb7SpFireRingObj == NULL) {
        w->done = TRUE;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    switch (w->state) {
        case 0:
            t = ++w->time / (float)(w->charge > 0 ? w->charge : 1);
            hook = Orb7HandHookGet(w->player);
            if (hook != NULL) {
                Orb7MdlObjPosGet(BoardPlayerModelGet(w->player), hook, &w->from);
            }
            for (i = 0; i < 1.0f + 5.0f * t; i++) {
                Orb7FireEffAddMulti(fire, &w->from, 10, 0, 95.0f * t, 50.0f * t);
            }
            if (t >= 1.0f) {
                w->time = 0;
                w->state = 1;
            }
            break;
        case 1:
            t = ++w->time / 18.0f;
            PSVECSubtract(&w->to, &w->from, &d);
            h = 0.5f * PSVECMag(&d);
            if (h < 100.0f) {
                h = 100.0f;
            }
            PSVECScale(&d, &d, t);
            PSVECAdd(&w->from, &d, &p);
            p.y += h * sind(180.0f * t);
            for (i = 0; i < 5; i++) {
                Orb7FireEffAddMulti(fire, &p, 10, 0, 95.0f, 50.0f);
            }
            if ((w->time & 3) == 0) {
                Orb7SpFireSparkAdd(glow, &p, 50.0f);
            }
            if (t >= 1.0f) {
                Orb7SpFireExplodeAdd(glow, &p);
                w->time = 0;
                w->state = 2;
            }
            break;
        default:
            t = ++w->time / 30.0f;
            n = 3.0f + 5.0f * t;
            h = 250.0f * sind(90.0f * t);
            f = cosd(80.0f * t);
            ofs = 45.0f * (Orb7EffRand() - 0.5f);
            for (i = 0; i < n; i++) {
                ang = ofs + (360.0f / n) * i;
                p.x = w->to.x + h * sind(ang) + 10.0f * (Orb7EffRand() - 0.5f);
                p.y = w->to.y + 25.0f * (Orb7EffRand() - 0.5f);
                p.z = w->to.z + h * cosd(ang) + 10.0f * (Orb7EffRand() - 0.5f);
                vel.x = 10.0f * (Orb7EffRand() - 0.5f);
                vel.z = 10.0f * (Orb7EffRand() - 0.5f);
                vel.y = 10.0f * (1.0f + 0.5f * Orb7Rand());
                Orb7FireEffAdd(fire, &p, &vel, 25.0f * f, 1, f * 150.0f * (1.0f + 0.5f * Orb7Rand()), 5.0f * (Orb7EffRand() - 0.5f), 0.0f);
            }
            if (t >= 1.0f) {
                w->done = TRUE;
            }
            break;
    }
}

/* MBSpFireMain: rivals on 'space' are shot; returns the coins they lost (also kept for MBSpFireEnd) */
s32 Orb7SpFireMain(s32 player, s32 space)
{
    s32 throwMot;
    s32 hit[4];
    s32 i;
    s32 n = 0;
    s32 got = 0;
    s32 take;
    s32 guard;
    s32 mot;
    float max;
    Vec from;
    Vec to;
    Vec d;

    if (player < 0 || player > 3 || !orb7SpFireOn[player]) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (i != player && GWPlayer[i].space_curr == space) {
            hit[n++] = i;
        }
    }
    if (n == 0) {
        return 0;
    }
    throwMot = Orb7PlayerMotionCreate(player, 0x11);
    BoardPlayerIdleSet(player);
    BoardPlayerPosGet(player, &from);
    BoardSpacePosGet(0, space, &to);
    PSVECSubtract(&to, &from, &d);
    Orb7PlayerRotate(player, atan2d(d.x, d.z), 15);
    BoardPlayerMotionShiftSet(player, throwMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    Orb7PlayerShiftWait(player);
    max = BoardPlayerMotionMaxTimeGet(player);
    Orb7FXPlay(0x44F);
    omVibrate(player, 20, 4, 4);
    memset(&orb7SpFireBall, 0, sizeof(orb7SpFireBall));
    orb7SpFireBall.player = player;
    orb7SpFireBall.charge = 0.3f * max;
    orb7SpFireBall.from = from;
    orb7SpFireBall.to = to;
    if (orb7SpFireRingObj == NULL || omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7SpFireBallUpdate) == NULL) {
        orb7SpFireBall.done = TRUE;
    }
    for (guard = 0; BoardPlayerMotionTimeGet(player) < max && !BoardPlayerMotionEndCheck(player) && guard < 300; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(12);
    for (i = 0; i < n; i++) {
        omVibrate(hit[i], 20, 4, 4);
        mot = Orb7PlayerMotionCreate(hit[i], 4);
        orb7SpFireShockMot[hit[i]] = mot;
        Orb7PlayerMotionThen(hit[i], mot, 1);
        take = BoardPlayerCoinsGet(hit[i]);
        if (take > 10) {
            take = 10;
        }
        got += take;
    }
    for (i = 0; i < n; i++) {
        take = BoardPlayerCoinsGet(hit[i]);
        Orb7CoinsChg(hit[i], -(take > 10 ? 10 : take));
    }
    orb7SpFireCoin[player] += got;
    HuPrcSleep(60);
    for (guard = 0; !orb7SpFireBall.done && guard < 120; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerMotionKill(player, throwMot);
    for (i = 0; i < n; i++) {
        Orb7PlayerMotionThenStop(hit[i]);
        BoardPlayerMotionShiftSet(hit[i], 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    HuPrcSleep(10); /* the 8-frame blend is over before the move is freed */
    for (i = 0; i < n; i++) {
        if (orb7SpFireShockMot[hit[i]] > 0) {
            BoardPlayerMotionKill(hit[i], orb7SpFireShockMot[hit[i]]);
        }
        orb7SpFireShockMot[hit[i]] = 0;
    }
    return got;
}

/* MBSpFireEnd: the flames go, the walker turns to the camera and gets the coins (capped 999) */
void Orb7SpFireEnd(s32 player)
{
    s32 coins;

    if (player < 0 || player > 3 || !orb7SpFireOn[player]) {
        return;
    }
    orb7SpFireOn[player] = 0;
    if (orb7SpFireRingObj != NULL) {
        orb7SpFireRing.stop = TRUE;
    }
    Orb7PlayerRotate(player, 0.0f, 15);
    coins = orb7SpFireCoin[player];
    orb7SpFireCoin[player] = 0;
    if (coins > 0) {
        if (coins > 999) {
            coins = 999;
        }
        while (coins > 0) {
            Orb7CoinsChg(player, coins > 99 ? 99 : coins);
            coins -= 99;
        }
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        Orb7PlayerMotionWaitEnd(player);
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(8);
}


/* ---- Magic (capspecial.c MBBikkuriBegin / BikkuriGlowCreate / MBBikkuriEnd): at the start of the move the
   walker takes out the wand (0x100017) and waves it (0xAA0043, held at its end while 25 sparkle streaks fly
   from the tip for 30 frames, sounds 0x457 / 0x458), the tip sparkles to the end of the move, a burst of 127
   sparkles and the walker turns see-through; the roll is doubled (orbuse.c). MP7 gives Boo and Dry Bones
   their own wave (capsulechar0 3/4); here every character uses MP7's 0xAA0043 refit. */
static ORB7EFF *orb7BikkuriGlow;

static void Orb7BikkuriGlowBurst(Vec *at, s32 num, float size)
{
    s32 i;
    float a1;
    float a2;
    float spd;
    Vec p;
    Vec vel;
    GXColor c;

    for (i = 0; i < num; i++) {
        p.x = at->x + size * (50.0f * (Orb7EffRand() - 0.5f));
        p.y = at->y + size * (50.0f * (Orb7EffRand() - 0.5f));
        p.z = at->z + size * (50.0f * (Orb7EffRand() - 0.5f));
        a1 = 180.0f * (Orb7EffRand() - 0.5f);
        a2 = 45.0f + 135.0f * (Orb7EffRand() - 0.5f);
        spd = 5.0f * (0.5f + Orb7EffRand());
        vel.x = spd * (sind(a2) * sind(a1));
        vel.y = spd * cosd(a1);
        vel.z = spd * (cosd(a2) * sind(a1));
        Orb7EffColorSet(&c, BoardRandMod(0x8000));
        a1 = Orb7EffRand() - 0.5f;
        a2 = 0.3f + 0.1f * Orb7EffRand();
        Orb7GlowEffAdd(orb7BikkuriGlow, &p, &vel, 60.0f * (0.5f + 0.2f * Orb7EffRand()), &c, size * (100.0f * a2), 5.0f * a1,
            0.16333334f);
    }
}

/* ---- Magic orb ghost look (MP7 modeleff.c MBModelGhost*, player.c MBPlayerGhostSet / PlayerGhostObjUpdate) ----
 * MP7 draws the Magic Orb walker see-through: ModelGhostMatHook adds two stages after the model's own:
 * a rim map (MP7 board.bin 0x84, orb.bin 0x77 via tools/mp7/orb_metal_maps.py) picked by the normal, and
 * the screen copy (320x240, once a frame) where the walker stands, mixed over the model by KColorSel
 * GhostKColorTbl[6.9 * (1 - TP) + 1]; the player is moved to layer 4 while it lasts. The TP level fades
 * 0 -> 1 over 20 frames when the ghost starts and 1 -> 0 over 20 when it ends. MP7 turns it off on Star,
 * Orb and shop spaces (MBBikkuriMain types 7/8/9) and back on after them. */
#define ORB7_FILE_GHOST 0x77 /* MP7 board.bin 0x84 */
#define ORB7_GHOST_FADE 20

typedef struct {
    s16 id;
    s16 layer;
    s16 t;
    u8 out; /* fading out, then gone */
    u8 in;  /* faded in */
    float tp;
} ORB7GHOST;

static ORB7GHOST *orb7Ghost[4];
static void *orb7GhostFb;
static ANIMDATA *orb7GhostAnim;
static u8 orb7GhostCopied;
static OMOBJ *orb7GhostObj;
static u8 orb7BikkuriOn[4]; /* MP7 BikkuriOnF */
static const GXTevKColorSel orb7GhostKSelTbl[8] = {
    GX_TEV_KCSEL_1, GX_TEV_KCSEL_7_8, GX_TEV_KCSEL_3_4, GX_TEV_KCSEL_5_8,
    GX_TEV_KCSEL_1_2, GX_TEV_KCSEL_3_8, GX_TEV_KCSEL_1_4, GX_TEV_KCSEL_1_8,
};

static void Orb7GhostMatHook(HU3DDRAWOBJ *drawObj, HSFMATERIAL *matP)
{
    ORB7GHOST *g = NULL;
    Mtx44 proj;
    Mtx mtx;
    Mtx tmp;
    GXTexObj tex;
    float fov;
    s32 stage;
    s32 gen;
    s32 idx;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (orb7Ghost[i] != NULL && drawObj->model == &Hu3DData[orb7Ghost[i]->id]) {
            g = orb7Ghost[i];
        }
    }
    if (matP->attrNum == 0) {
        Hu3DTevStageNoTexSet(drawObj, matP);
    }
    else {
        Hu3DTevStageTexSet(drawObj, matP);
    }
    if (g == NULL || orb7GhostFb == NULL || BoardIsKill() || g->tp <= 0.05f) {
        return;
    }
    stage = Hu3DTevStageNum;
    gen = Hu3DTexGenNum;
    if (!orb7GhostCopied) {
        GXSetTexCopySrc(0, 0, 640, 480);
        GXSetTexCopyDst(320, 240, GX_TF_RGB565, GX_TRUE);
        GXCopyTex(orb7GhostFb, GX_FALSE);
        GXPixModeSync();
        orb7GhostCopied = TRUE;
    }
    if (orb7GhostAnim != NULL) {
        HuSprTexLoad(orb7GhostAnim, 0, GX_TEXMAP4, GX_CLAMP, GX_CLAMP, GX_LIN_MIP_NEAR);
    }
    GXInitTexObj(&tex, orb7GhostFb, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_TRUE);
    GXInitTexObjLOD(&tex, GX_LIN_MIP_NEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&tex, GX_TEXMAP5);
    PSMTXCopy(drawObj->matrix, mtx);
    PSMTXScale(tmp, 1.0f / drawObj->scale.x, 1.0f / drawObj->scale.y, 1.0f / drawObj->scale.z);
    PSMTXConcat(tmp, mtx, mtx);
    PSMTXRotRad(tmp, 'X', MTXDegToRad(-90.0f));
    PSMTXConcat(tmp, mtx, mtx);
    mtx[0][3] = 0.0f;
    mtx[1][3] = -0.25f;
    GXLoadTexMtxImm(mtx, GX_TEXMTX4, GX_MTX2x4);
    fov = Hu3DCamera[Hu3DCameraNo].fov;
    if (fov <= 0.0f) {
        fov = 30.0f;
    }
    C_MTXLightPerspective(proj, fov, 1.2f, 0.65f, -0.65f, 0.5f, 0.5f);
    PSMTXInverse(Hu3DCameraMtx, tmp);
    PSMTXConcat(tmp, drawObj->matrix, tmp);
    PSMTXConcat(proj, Hu3DCameraMtx, mtx);
    PSMTXConcat(mtx, tmp, mtx);
    GXLoadTexMtxImm(mtx, GX_TEXMTX5, GX_MTX3x4);
    /* stage 1: the rim map into TEVREG0 */
    GXSetTexCoordGen2(gen, GX_TG_MTX2x4, GX_TG_NRM, GX_TEXMTX4, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(stage, gen, GX_TEXMAP4, GX_COLOR_NULL);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, (orb7GhostAnim != NULL) ? GX_CC_TEXC : GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    gen++;
    stage++;
    /* stage 2: model -> screen behind it by the TP level, plus the rim */
    idx = (s32)(6.9f * (1.0f - g->tp)) + 1;
    if (idx < 0) {
        idx = 0;
    }
    if (idx > 7) {
        idx = 7;
    }
    GXSetTevKColorSel(stage, orb7GhostKSelTbl[idx]);
    GXSetTexCoordGen2(gen, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX5, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(stage, gen, GX_TEXMAP5, GX_COLOR_NULL);
    GXSetTevColorIn(stage, GX_CC_CPREV, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    gen++;
    stage++;
    GXSetNumTexGens(gen);
    GXSetNumTevStages(stage);
}

/* PlayerGhostKill: hook off, layer back, the shared screen copy goes with the last ghost */
static void Orb7GhostKill(s32 player)
{
    ORB7GHOST *g = orb7Ghost[player];
    s32 i;

    if (g == NULL) {
        return;
    }
    orb7Ghost[player] = NULL;
    if (!BoardIsKill() && Hu3DMatHookTbl[g->id] == Orb7GhostMatHook) {
        Hu3DModelMatHookSet(g->id, NULL);
        Orb7MetalMatFlagSet(&Hu3DData[g->id], FALSE);
        Hu3DModelLayerSet(g->id, g->layer);
    }
    HuMemDirectFree(g);
    for (i = 0; i < 4 && orb7Ghost[i] == NULL; i++) {
    }
    if (i == 4) {
        GXDrawDone();
        if (orb7GhostFb != NULL) {
            HuMemDirectFree(orb7GhostFb);
            orb7GhostFb = NULL;
        }
        Orb7AnimKill(orb7GhostAnim);
        orb7GhostAnim = NULL;
    }
}

/* PlayerGhostObjUpdate for every ghost, and a new screen copy each frame */
static void Orb7GhostObjUpdate(OMOBJ *obj)
{
    s32 i;
    s32 live = 0;

    for (i = 0; i < 4; i++) {
        ORB7GHOST *g = orb7Ghost[i];

        if (g == NULL) {
            continue;
        }
        if (BoardIsKill()) {
            Orb7GhostKill(i);
            continue;
        }
        if (g->out) {
            g->t++;
            g->tp = 1.0f - (float)g->t / ORB7_GHOST_FADE;
            if (g->t >= ORB7_GHOST_FADE) {
                Orb7GhostKill(i);
                continue;
            }
        }
        else if (!g->in) {
            g->t++;
            g->tp = (float)g->t / ORB7_GHOST_FADE;
            if (g->t >= ORB7_GHOST_FADE) {
                g->tp = 1.0f;
                g->in = TRUE;
            }
        }
        live++;
    }
    orb7GhostCopied = FALSE;
    if (live == 0) {
        orb7GhostObj = NULL;
        omDelObjEx(boardObjMan, obj);
    }
}

/* MBPlayerGhostSet */
void Orb7PlayerGhostSet(s32 player, BOOL on)
{
    ORB7GHOST *g;
    s16 id;
    u32 size;

    if (player < 0 || player > 3) {
        return;
    }
    g = orb7Ghost[player];
    if (g != NULL && Hu3DMatHookTbl[g->id] != Orb7GhostMatHook) {
        /* left over from a board that is gone (its models and memory went with it) */
        memset(orb7Ghost, 0, sizeof(orb7Ghost));
        orb7GhostFb = NULL;
        orb7GhostAnim = NULL;
        orb7GhostObj = NULL;
        g = NULL;
    }
    if (!on) {
        if (g != NULL && !g->out) {
            g->out = TRUE;
            g->t = 0;
        }
        return;
    }
    if (g != NULL) {
        if (g->out) { /* back on before it was gone: fade in again */
            g->out = FALSE;
            g->in = FALSE;
            g->t = (s16)(g->tp * ORB7_GHOST_FADE);
        }
        return;
    }
    id = BoardModelIDGet(BoardPlayerModelGet(player));
    if (id < 0 || Hu3DMatHookTbl[id] != NULL) {
        return; /* another look (Metal) owns the hook */
    }
    if (orb7GhostFb == NULL) {
        size = GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0);
        orb7GhostFb = HuMemDirectMallocNum(HEAP_MODEL, size, HU_MEMNUM_OVL);
        if (orb7GhostFb == NULL) {
            OSReport("orb7 ghost: no memory for the screen copy, plain look\n");
            return;
        }
        memset(orb7GhostFb, 0, size);
        DCFlushRange(orb7GhostFb, size);
        orb7GhostAnim = Orb7FileHas(ORB7_FILE_GHOST) ? Orb7MetalAnimRead(ORB7_FILE_GHOST) : NULL;
        if (orb7GhostAnim == NULL) {
            OSReport("orb7 ghost: orb.bin 0x77 (MP7 board.bin 0x84) missing, no rim light\n");
        }
    }
    g = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7GHOST), HU_MEMNUM_OVL);
    if (g == NULL) {
        return;
    }
    memset(g, 0, sizeof(ORB7GHOST));
    g->id = id;
    g->layer = Hu3DData[id].layerNo;
    orb7Ghost[player] = g;
    Hu3DModelLayerSet(id, 4);
    Orb7MetalMatFlagSet(&Hu3DData[id], TRUE);
    Hu3DModelMatHookSet(id, Orb7GhostMatHook);
    if (orb7GhostObj == NULL) {
        orb7GhostObj = omAddObjEx(boardObjMan, 0x100, 0, 0, -1, Orb7GhostObjUpdate);
    }
}

/* MBBikkuriMain: off on Star, Orb and shop spaces (MP7 types 7/8/9), on again after them */
void Orb7BikkuriMain(s32 player, s32 space)
{
    BOOL on = TRUE;

    if (player < 0 || player > 3 || space <= 0) {
        return;
    }
    if (space == BoardSpaceStarGetCurr() || (BoardSpaceFlagGet(0, space) & 0x80000) || OrbSpaceIs(space)) {
        on = FALSE;
    }
    if (on != orb7BikkuriOn[player]) {
        Orb7PlayerGhostSet(player, on);
        orb7BikkuriOn[player] = on;
    }
}

void Orb7BikkuriBegin(s32 player)
{
    s32 waveMot;
    s16 playerMdl = BoardPlayerModelGet(player);
    s16 wand;
    s16 id;
    ORB7EFF *shoot;
    char *hook = Orb7HandHookGet(player);
    Vec fook = { 0.0f, 0.0f, 0.0f };
    Vec tip;
    Vec zero = { 0.0f, 0.0f, 0.0f };
    Vec r0;
    Vec r1;
    Vec p;
    Vec v0 = { 0.0f, 0.0f, 0.0f };
    Mtx m;
    GXColor c;
    float t;
    float s;
    float k;
    float sz;
    s32 i;
    s32 j;
    s32 guard;

    if (player < 0 || player > 3) {
        return;
    }
    if (orb7BikkuriGlow == NULL || Orb7SlotFind(orb7GlowObj, orb7BikkuriGlow) < 0) {
        orb7BikkuriGlow = Orb7GlowEffCreate(); /* (a board change freed the old one) */
    }
    shoot = Orb7ShootEffCreate2();
    waveMot = Orb7Mp7PlayerMotionCreate(player, 0xAA0043);
    wand = Orb7ModelCreate(0x100017, NULL, 0);
    if (wand != -1) {
        BoardModelPosSet(wand, 0.0f, 0.0f, 0.0f);
        Orb7MdlObjPosGet(wand, "fook", &fook);
        if (hook != NULL) {
            BoardModelHookSet(playerMdl, hook, wand);
        }
        BoardModelScaleSet(wand, 0.0001f, 0.0001f, 0.0001f);
        BoardModelPosSet(wand, 0.0f, 0.0f, 0.0f);
        BoardModelRotSet(wand, 0.0f, 0.0f, 0.0f);
    }
    BoardPlayerMotionShiftSet(player, waveMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 1; i <= 12; i++) {
        s = sind(90.0f * (i / 12.0f));
        if (wand != -1) {
            BoardModelScaleSet(wand, s, s, s);
        }
        HuPrcVSleep();
    }
    Orb7PlayerShiftWait(player);
    BoardPlayerMotionSpeedSet(player, 0.0f);
    id = BoardModelIDGet(playerMdl);
    tip = fook;
    if (id >= 0 && hook != NULL) {
        Hu3DModelObjMtxGet(id, hook, m);
        MTXMultVec(m, &fook, &tip);
    }
    Orb7FXPlay(0x457);
    Orb7ShootEffTransformSet(shoot, &tip, NULL, NULL);
    for (i = 0; i < 30; i++) {
        t = i / 30.0f;
        s = sind(90.0f * t);
        k = cosd(90.0f * t);
        for (j = 0; j < 5; j++) {
            r0.x = 360.0f * Orb7Rand();
            r0.y = 360.0f * Orb7Rand();
            r0.z = 360.0f * Orb7Rand();
            r1.x = 360.0f * (Orb7Rand() - 0.5f);
            r1.y = 360.0f * (Orb7Rand() - 0.5f);
            r1.z = 360.0f * (Orb7Rand() - 0.5f);
            sz = 1.0f + 0.5f * Orb7Rand();
            Orb7ShootEffAdd(shoot, &zero, &r0, &r1, 20.0f + 10.0f * Orb7Rand(), 100.0f * k * (1.5f + Orb7Rand()), 25.0f * s * sz);
        }
        HuPrcVSleep();
    }
    Orb7FXPlay(0x458);
    BoardPlayerMotionSpeedSet(player, 1.0f);
    for (guard = 0; !BoardPlayerMotionEndCheck(player) && guard < 300; guard++) {
        if (id >= 0 && hook != NULL) {
            Hu3DModelObjMtxGet(id, hook, m);
            MTXMultVec(m, &fook, &tip);
        }
        for (j = 0; j < 5; j++) {
            p.x = tip.x + 0.5f * (100.0f * (Orb7EffRand() - 0.5f));
            p.y = tip.y + 0.5f * (100.0f * (Orb7EffRand() - 0.5f));
            p.z = tip.z + 0.5f * (100.0f * (Orb7EffRand() - 0.5f));
            Orb7EffColorSet(&c, BoardRandMod(0x8000));
            t = Orb7EffRand() - 0.5f;
            sz = 0.2f + 0.05f * Orb7EffRand();
            Orb7GlowEffAdd(orb7BikkuriGlow, &p, &v0, 60.0f * (0.5f + 0.5f * Orb7EffRand()), &c, 100.0f * sz, 5.0f * t, 0.16333334f);
        }
        HuPrcVSleep();
    }
    omVibrate(player, 20, 4, 4);
    BoardPlayerPosGet(player, &p);
    p.y += 100.0f;
    Orb7BikkuriGlowBurst(&p, 0x7F, 1.5f);
    if (wand != -1) {
        if (hook != NULL) {
            BoardModelHookObjReset(playerMdl, hook);
        }
        BoardModelKill(wand);
    }
    Orb7PlayerGhostSet(player, TRUE); /* MBPlayerGhostSet(player, 1) */
    orb7BikkuriOn[player] = TRUE;
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(10);
    BoardPlayerMotionKill(player, waveMot);
    Orb7ShootEffKill(shoot);
}

/* MBBikkuriEnd: the ghost look fades out (72 frames), the sparkles go */
void Orb7BikkuriEnd(s32 player)
{
    if (player >= 0 && player <= 3 && orb7BikkuriOn[player]) {
        Orb7PlayerGhostSet(player, FALSE);
        orb7BikkuriOn[player] = FALSE;
        HuPrcSleep(0x48);
    }
    if (orb7BikkuriGlow != NULL && Orb7SlotFind(orb7GlowObj, orb7BikkuriGlow) >= 0) {
        Orb7GlowEffKill(orb7BikkuriGlow);
        orb7BikkuriGlow = NULL;
    }
}

/* MBCapsuleTrapCall. 'turnStart' = the space this turn began on (Warp Pipe). Returns: 0 the walk goes on,
   1 the move ends here (Thwomp), 2 the walker was moved to another space (the walk goes on from there) */
s32 Orb7TrapExec(s32 player, s32 orb, s32 space, s32 turnStart)
{
    s32 dest;

    if (player < 0 || player > 3) {
        return 0;
    }
    OSReport("orb7 trap: player %d orb 0x%x space %d start %d\n", player, orb, space, turnStart); /* v17z247 */
    Orb7FXPlay(0x457);
    omVibrate(player, 20, 4, 4);
    switch (orb) {
        case ORB_SPINY:
            Orb7Togezo(player, space);
            return 0;
        case ORB_ZAP:
            Orb7BiriQ(player, space);
            return 0;
        case ORB_TWEESTER:
            Orb7Tumuji(player, space);
            return 2;
        case ORB_THWOMP:
            Orb7Dossun(player, space);
            return 1;
        case ORB_WARP_PIPE:
            dest = (turnStart > 0) ? turnStart : space;
            Orb7Dokan(player, space, dest);
            return 2;
        case ORB_BOBOMB:
            dest = BoardSpaceFlagSearch(0, 0x80000000);
            if (dest <= 0) {
                dest = space;
            }
            Orb7Bomhei(player, space, dest);
            return 2;
        default:
            return 0;
    }
}

/* ---- Triple 'Shroom (capspecial.c MBCapsuleTriKinoko + TriKinokoObjUpdate): after the crack scene three
   mushrooms (0x4A) pop up 250 over the walker 6 frames apart (basePos: (-50,0,-50) (50,25,-50) (0,50,50)),
   bob, then one every 12 frames spirals down into the walker over 90 frames (sound 0x441), sparkling.
   No bonus coins in MP7. */
typedef struct {
    s16 mdl;
    s16 no;
    s32 player;
    s32 state;
    s32 time;
    Vec pos;
    Vec from;
    Vec to;
    Vec base;
} ORB7TRIKINOKO;

static ORB7TRIKINOKO orb7TriKinoko[3];
static ORB7EFF *orb7TriKinokoGlow;

static void Orb7TriKinokoObjUpdate(OMOBJ *obj)
{
    ORB7TRIKINOKO *w;
    float k;
    float t;
    float s;
    float a;
    s32 i;
    s32 live = 0;
    s32 no;
    GXColor c;

    for (i = 0; i < 3; i++) {
        w = &orb7TriKinoko[i];
        if (w->mdl == -1 || w->state >= 4) {
            continue;
        }
        if (BoardIsKill()) {
            w->state = 4;
            continue;
        }
        live++;
        k = 1.0f;
        switch (w->state) {
            case 0:
                t = ++w->time / 30.0f;
                k = t + sind(180.0f * t);
                BoardModelScaleSet(w->mdl, k, k, k);
                if (t >= 1.0f) {
                    w->state = 1;
                    w->time = 0;
                }
                break;
            case 1:
                w->time++;
                w->pos = w->base;
                w->pos.y += 0.1f * (100.0f * sind(360.0f * (w->time / 60.0f)));
                BoardModelPosSetV(w->mdl, &w->pos);
                break;
            case 2:
                w->from = w->pos;
                w->state = 3;
                w->time = 0;
                /* fall through */
            default:
                t = 1.0f - (++w->time / 90.0f);
                k = t;
                s = sind(180.0f * (t * t));
                a = (w->no == 0) ? 2.0f * (360.0f * t) : 2.0f * (360.0f * -t);
                BoardPlayerPosGet(w->player, &w->to);
                Orb7VecChase(&w->to, &w->from, &w->pos, t);
                w->pos.x += 1.5f * (100.0f * (s * cosd(a)));
                w->pos.z += 1.5f * (100.0f * (s * sind(a)));
                BoardModelPosSetV(w->mdl, &w->pos);
                BoardModelScaleSet(w->mdl, k, k, k);
                if (t <= 0.0f) {
                    BoardModelVisibilitySet(w->mdl, 0);
                    w->state = 4;
                }
                break;
        }
        if (k >= 0.1f && w->state < 4) {
            float r = Orb7Rand();

            c.r = c.g = c.b = 192.0f + 63.0f * r;
            c.a = 192.0f + 63.0f * Orb7Rand();
            r = 0.15f + 0.05f * Orb7Rand();
            no = Orb7KinokoGlowEffAdd(orb7TriKinokoGlow, &w->pos, 60.0f * (0.6f + 3.0f * (-0.5f + Orb7EffRand())), 2, &c,
                100.0f * k * r, 150.0f * k, 150.0f * k, 50.0f * k);
            if (no >= 0) {
                Orb7KinokoGlowEffTimeSet(orb7TriKinokoGlow, no, 1, 80.0f + 20.0f * (-0.5f + Orb7Rand()));
            }
        }
    }
    if (live == 0) {
        omDelObjEx(boardObjMan, obj);
    }
}

static void Orb7TriKinoko(s32 player)
{
    static const Vec basePos[3] = { { -50.0f, 0.0f, -50.0f }, { 50.0f, 25.0f, -50.0f }, { 0.0f, 50.0f, 50.0f } };
    s32 i;
    s32 guard;
    BOOL objOk = FALSE;
    Vec p;

    orb7TriKinokoGlow = Orb7GlowEffCreate2();
    Orb7GlowEffBlendModeSet(orb7TriKinokoGlow, 1);
    memset(orb7TriKinoko, 0, sizeof(orb7TriKinoko));
    for (i = 0; i < 3; i++) {
        orb7TriKinoko[i].mdl = -1;
        orb7TriKinoko[i].state = 4;
    }
    for (i = 0; i < 3; i++) {
        ORB7TRIKINOKO *w = &orb7TriKinoko[i];

        BoardPlayerPosGet(player, &p);
        p.y += 250.0f;
        PSVECAdd(&p, (Vec *)&basePos[i], &w->base);
        w->mdl = Orb7ModelCreate(0xF004A, NULL, 0);
        if (w->mdl != -1) {
            BoardModelLayerSet(w->mdl, 5);
            BoardModelPosSetV(w->mdl, &w->base);
            BoardModelScaleSet(w->mdl, 0.001f, 0.001f, 0.001f);
            w->pos = w->base;
            w->no = i;
            w->player = player;
            w->state = 0;
            if (!objOk) {
                objOk = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7TriKinokoObjUpdate) != NULL;
                if (!objOk) {
                    w->state = 4;
                }
            }
        }
        HuPrcSleep(6);
    }
    HuPrcSleep(60);
    Orb7FXPlay(0x441);
    for (i = 0; i < 3; i++) {
        if (orb7TriKinoko[i].state == 1) {
            orb7TriKinoko[i].state = 2;
        }
        HuPrcSleep(12);
    }
    HuPrcSleep(90);
    omVibrate(player, 20, 4, 4);
    for (guard = 0; guard < 150; guard++) {
        if (orb7TriKinoko[0].state >= 4 && orb7TriKinoko[1].state >= 4 && orb7TriKinoko[2].state >= 4
            && Orb7GlowEffDispGet(orb7TriKinokoGlow) <= 0) {
            break;
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 3; i++) {
        if (orb7TriKinoko[i].mdl != -1) {
            BoardModelKill(orb7TriKinoko[i].mdl);
        }
        orb7TriKinoko[i].mdl = -1;
        orb7TriKinoko[i].state = 4;
    }
    Orb7GlowEffKill(orb7TriKinokoGlow);
    orb7TriKinokoGlow = NULL;
}

/* =====================================================================================================
 * ---- character orbs (capspecial.c): MBCapsuleSpFire, Flower, Tamago, Vaccum, Bikkuri, TriKinoko
 * Each starts with the crack scene (MBCapsuleUseEffCreate, wait for mode 3). Fireball (capsule.bin
 * 0x16), Vacuum (capsulechar0 0x16) and Magic (capsulechar0 0x17) then show their item over the player:
 * it swells (30 frames), the bonus coins come out while it bobs (60), it settles (10), and spirals down
 * into the player over 90 frames (sound 0x441). Flower, Egg and Triple go straight to their effect
 * (Triple's three mushrooms: 0x441 too). Kyle 12-11: the new character orbs (DK, Koopa Kid, Bowser,
 * Lancelot) get the same crack scene before their own scenes.
 * ===================================================================================================== */
/* MBCapsuleBikkuri (the Magic orb's use scene): the wand (0x100017) swells 250 over the walker turned 45
   degrees, the walker reaches for it (move 7), it flies into the right hand (10 frames), is held to the end
   of the move and shrinks away (10). Boo (no hands) instead takes it in, spiralling (90). */
/* MBCapsuleDustCloudAdd (dark, wide) / MBCapsuleDustExplodeAdd (white, tight): a ring of 32 puff pairs,
   standing up (x/y), at pos */
static void Orb7DustRingAdd(ORB7EFF *eff, Vec *at, BOOL white)
{
    Vec pos;
    Vec vel;
    Vec dir;
    Vec p;
    GXColor c;
    float a;
    float r;
    float sp;
    float g;
    float step;
    float off;
    float rotSpeed;
    float scale;
    s32 i;

    if (eff == NULL || eff == (ORB7EFF *)-1) {
        return;
    }
    for (i = 0; i < 32; i++) {
        a = 11.25f * i;
        r = white ? 0.33f * (100.0f * Orb7Rand()) : 0.75f * (100.0f * (0.5f * Orb7Rand()));
        pos.x = at->x + r * cosd(a);
        pos.y = 100.0f + (at->y + r * sind(a));
        pos.z = 50.0f + at->z;
        sp = 100.0f * (0.005f + 0.04f * Orb7Rand());
        vel.x = sp * cosd(a);
        vel.y = sp * sind(a);
        vel.z = 0.0f;
        g = Orb7Rand();
        c.r = c.g = c.b = (u8)((white ? 192.0f : 32.0f) + 32.0f * g);
        c.a = (u8)((white ? 192.0f : 128.0f) + 63.0f * Orb7Rand());
        step = 0.33f + 0.66f * Orb7Rand();
        off = 0.5f + 0.5f * Orb7Rand();
        rotSpeed = -0.5f + Orb7Rand();
        scale = 100.0f * ((white ? 1.0f : 1.5f) + 0.5f * Orb7Rand());
        dir.x = vel.z;
        dir.y = 0.0f;
        dir.z = vel.x;
        if (PSVECMag(&dir) > 0.0f) {
            PSVECNormalize(&dir, &dir);
        }
        off *= 0.5f * 100.0f;
        p.x = pos.x + dir.x * off;
        p.y = pos.y + dir.y * off;
        p.z = pos.z + dir.z * off;
        Orb7ExplodeEffAdd(eff, &p, &vel, &c, scale, rotSpeed, step);
        p.x = pos.x - dir.x * off;
        p.y = pos.y - dir.y * off;
        p.z = pos.z - dir.z * off;
        Orb7ExplodeEffAdd(eff, &p, &vel, &c, scale, rotSpeed, step);
    }
}

/* =====================================================================================================
 * ---- Flower (capspecial.c MBCapsuleFlower, MBFlowerBegin, FlowerWalk, MBFlowerMain, FlowerObj*): while
 * the orb is on, a flower (capsule.bin 0x52) springs up on every counted space ahead with three coins on top;
 * the walker hops from flower to flower (300 high), takes the coins (squashing the flower) and rides the last
 * one down when the move ends. At most 6 stand at once (the oldest shrinks away). MP4's player.c walk is
 * left alone (Bowser Mode hooks it): an object after the walk's own lerp lifts the walker into the hop.
 * ===================================================================================================== */

#define ORB7_FLOWER_MAX 16
#define ORB7_FLOWER_TOP 220.0f

typedef struct {
    s16 mdl;
    s16 coin[3];
    s32 space;
    s32 state;
    s32 time;
    s32 coins;
    s32 player;
    s32 no;
    float scale;
    float posY;
    float coinRot[3];
    s32 coinTime[3];
    Vec coinFrom[3];
    Vec coinTo[3];
} ORB7FLOWER;

typedef struct {
    ORB7FLOWER f[ORB7_FLOWER_MAX];
    s32 count;
    BOOL closing;
    BOOL end;
    /* the walk overlay (FlowerWalk) */
    s32 player;
    BOOL walking;
    BOOL hop;
    BOOL toFlower;
    s32 to;
    s32 frame;
    float fromY;
    float toY;
} ORB7FLOWERWORK;

static OMOBJ *orb7FlowerObj;

static ORB7FLOWERWORK *Orb7FlowerWork(void)
{
    return (orb7FlowerObj != NULL) ? orb7FlowerObj->data : NULL;
}

static ORB7FLOWER *Orb7FlowerFind(s32 space)
{
    ORB7FLOWERWORK *w = Orb7FlowerWork();
    s32 i;

    if (w == NULL || space <= 0) {
        return NULL;
    }
    for (i = 0; i < ORB7_FLOWER_MAX; i++) {
        if (w->f[i].mdl >= 0 && w->f[i].space == space) {
            return &w->f[i];
        }
    }
    return NULL;
}

/* FlowerPlayerNoSet */
static void Orb7FlowerPlayerSet(s32 space, s32 player)
{
    ORB7FLOWER *f = Orb7FlowerFind(space);

    if (f != NULL) {
        f->player = player;
    }
}

/* the flower's "center" height over its space */
static float Orb7FlowerTopGet(ORB7FLOWER *f)
{
    Mtx m;
    Vec pos;
    s16 id = BoardModelIDGet(f->mdl);

    if (id < 0) {
        return 0.0f;
    }
    Hu3DModelObjMtxGet(id, "center", m);
    BoardSpacePosGet(0, f->space, &pos);
    return m[1][3] - pos.y;
}

static void Orb7FlowerRide(ORB7FLOWER *f)
{
    Vec pos;

    BoardSpacePosGet(0, f->space, &pos);
    pos.y += f->posY;
    BoardPlayerPosSetV(f->player, &pos);
}

static void Orb7FlowerFree(ORB7FLOWER *f)
{
    s32 k;

    if (f->mdl >= 0) {
        BoardModelKill(f->mdl);
    }
    for (k = 0; k < 3; k++) {
        if (f->coin[k] >= 0) {
            BoardModelKill(f->coin[k]);
        }
        f->coin[k] = -1;
    }
    f->mdl = -1;
    f->space = -1;
}

/* FlowerWalk: no flower on MP7's types 0/7/8/9/0xC = MP4's uncounted spaces (player.c: 0, 8, 10) */
static BOOL Orb7FlowerSpaceOk(s32 space)
{
    s32 type;

    if (space <= 0 || space > BoardSpaceCountGet(0)) {
        return FALSE;
    }
    type = BoardSpaceTypeGet(0, space);
    return !((type == 0 || type == 8 || type == 10) && (BoardSpaceFlagGet(0, space) & 0x20000000) == 0);
}

static void Orb7FlowerCreate(s32 space, s32 coins);

/* FlowerObjUpdate + the FlowerWalk hop (MP4: the walk overlay) */
static void Orb7FlowerObjUpdate(OMOBJ *obj)
{
    ORB7FLOWERWORK *w = obj->data;
    ORB7FLOWER *f;
    s32 i;
    s32 k;
    s32 done;
    float t;
    float max;
    Vec at;
    Vec pos;
    Vec d;

    if (BoardIsKill() || w->end || orb7FlowerObj != obj) {
        if (!BoardIsKill()) {
            for (i = 0; i < ORB7_FLOWER_MAX; i++) {
                Orb7FlowerFree(&w->f[i]);
            }
        }
        if (orb7FlowerObj == obj) {
            orb7FlowerObj = NULL;
        }
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    /* FlowerWalk: the hop over player.c's own lerp (it runs first, priority 0x100) */
    if (w->player >= 0) {
        if (!w->walking && GWPlayer[w->player].moving) {
            w->walking = TRUE;
            w->frame = 0;
            w->to = GWPlayer[w->player].space_next;
            Orb7FlowerPlayerSet(GWPlayer[w->player].space_curr, -1);
            Orb7FlowerPlayerSet(w->to, -1);
            if (Orb7FlowerFind(w->to) == NULL && Orb7FlowerSpaceOk(w->to)) {
                Orb7FlowerCreate(w->to, 3);
            }
            w->toFlower = (Orb7FlowerFind(w->to) != NULL);
            w->hop = w->toFlower || Orb7FlowerFind(GWPlayer[w->player].space_curr) != NULL;
            BoardSpacePosGet(0, GWPlayer[w->player].space_curr, &pos);
            w->fromY = pos.y + (Orb7FlowerFind(GWPlayer[w->player].space_curr) != NULL ? ORB7_FLOWER_TOP : 0.0f);
            BoardSpacePosGet(0, w->to, &pos);
            w->toY = pos.y + (w->toFlower ? ORB7_FLOWER_TOP : 0.0f);
            if (w->hop) {
                BoardPlayerMotionShiftSet(w->player, 5, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            }
        }
        if (w->walking) {
            if (GWPlayer[w->player].moving) {
                w->frame++;
                if (w->hop) {
                    t = w->frame / 25.0f; /* player.c BoardPlayerMoveTo: 25 frames a space */
                    if (t > 1.0f) {
                        t = 1.0f;
                    }
                    BoardPlayerPosGet(w->player, &pos);
                    pos.y = w->fromY + t * (w->toY - w->fromY) + 300.0f * sind(180.0f * t);
                    BoardPlayerPosSetV(w->player, &pos);
                }
            }
            else {
                w->walking = FALSE;
                if (w->hop) {
                    BoardPlayerPosGet(w->player, &pos);
                    pos.y = w->toY;
                    BoardPlayerPosSetV(w->player, &pos);
                    BoardPlayerMotionShiftSet(w->player, 6, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
                }
            }
        }
    }
    for (i = 0; i < ORB7_FLOWER_MAX; i++) {
        f = &w->f[i];
        if (f->mdl < 0) {
            continue;
        }
        BoardSpacePosGet(0, f->space, &at);
        switch (f->state) {
            case 0: /* growing (its own motion), then the coins pop out */
                max = BoardModelMotionMaxTimeGet(f->mdl);
                f->scale = (max > 0.0f) ? BoardModelMotionTimeGet(f->mdl) / max : 1.0f;
                if (f->scale >= 1.0f || ++f->time > 600) {
                    t = 360.0f * Orb7Rand();
                    for (k = 0; k < f->coins && k < 3; k++) {
                        f->coin[k] = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 10), NULL, 1);
                        f->coinTime[k] = 0;
                        f->coinRot[k] = 360.0f * Orb7Rand();
                        f->coinFrom[k].x = 0.0f;
                        f->coinFrom[k].y = ORB7_FLOWER_TOP;
                        f->coinFrom[k].z = 0.0f;
                        f->coinTo[k].x = 100.0f * sind(t);
                        f->coinTo[k].y = ORB7_FLOWER_TOP;
                        f->coinTo[k].z = 100.0f * cosd(t);
                        t += 120.0f;
                        PSVECAdd(&at, &f->coinFrom[k], &pos);
                        BoardModelPosSetV(f->coin[k], &pos);
                        BoardModelRotSet(f->coin[k], 0.0f, f->coinRot[k], 0.0f);
                    }
                    f->time = 0;
                    f->state++;
                }
                break;
            case 1: /* the coins hop out to a ring */
                for (k = 0, done = 0; k < 3; k++) {
                    if (f->coin[k] < 0) {
                        if (k < f->coins) {
                            done++; /* (no model: nothing to wait for) */
                        }
                        continue;
                    }
                    t = ++f->coinTime[k] / 15.0f;
                    if (t >= 1.0f) {
                        t = 1.0f;
                        done++;
                    }
                    Orb7VecChase(&f->coinFrom[k], &f->coinTo[k], &pos, t);
                    pos.y += 2.0f * (100.0f * sind(180.0f * t));
                    PSVECAdd(&at, &pos, &pos);
                    BoardModelPosSetV(f->coin[k], &pos);
                }
                if (done >= f->coins) {
                    f->time = 0;
                    f->state++;
                }
                break;
            case 2: /* standing: the coins turn; the one standing on it is held on top */
                for (k = 0; k < 3; k++) {
                    if (f->coin[k] >= 0) {
                        f->coinTime[k]++;
                        BoardModelRotSet(f->coin[k], 0.0f, f->coinRot[k] + 5.0f * f->coinTime[k], 0.0f);
                    }
                }
                BoardModelScaleSet(f->mdl, 1.0f, f->scale, 1.0f);
                if (f->player >= 0) {
                    BoardPlayerPosGet(f->player, &pos);
                    PSVECSubtract(&pos, &at, &d);
                    d.y = 0.0f;
                    if (PSVECMag(&d) < 100.0f && GWPlayer[f->player].space_curr == f->space && !GWPlayer[f->player].moving) {
                        f->posY = Orb7FlowerTopGet(f);
                        Orb7FlowerRide(f);
                    }
                }
                break;
            case 3: /* shrinking away (FlowerObjClose or too many) */
                f->scale = 1.0f - (++f->time / 15.0f);
                if (f->scale < 0.0f) {
                    f->scale = 0.0f;
                }
                BoardModelScaleSet(f->mdl, f->scale, f->scale, f->scale);
                if (f->player >= 0 && GWPlayer[f->player].space_curr == f->space) {
                    f->posY = Orb7FlowerTopGet(f);
                    Orb7FlowerRide(f);
                }
                if (f->scale <= 0.0f) {
                    Orb7FlowerFree(f);
                    if (w->closing) {
                        for (k = 0, done = 1; k < ORB7_FLOWER_MAX; k++) {
                            if (w->f[k].mdl >= 0) {
                                done = 0;
                            }
                        }
                        if (done) {
                            w->end = TRUE;
                        }
                    }
                    continue;
                }
                break;
        }
        f->posY = Orb7FlowerTopGet(f);
    }
}

/* FlowerObjModelCreate (static: Orb7FlowerObjUpdate makes them as the walker goes) */
static void Orb7FlowerCreate(s32 space, s32 coins)
{
    ORB7FLOWERWORK *w = Orb7FlowerWork();
    ORB7FLOWER *f = NULL;
    Vec pos;
    s32 no;
    s32 oldest;
    s32 i;
    s32 k;

    if (w == NULL) {
        return;
    }
    for (i = 0; i < ORB7_FLOWER_MAX; i++) {
        if (w->f[i].mdl < 0) {
            f = &w->f[i];
            break;
        }
    }
    if (f == NULL) {
        return;
    }
    no = w->count++;
    Orb7FXPlay(0x450);
    f->mdl = Orb7ModelCreate(0xF0052, NULL, 0);
    if (f->mdl < 0) {
        return;
    }
    BoardModelMotionTimeSet(f->mdl, 0.0f);
    BoardModelMotionSpeedSet(f->mdl, 1.0f);
    BoardSpacePosGet(0, space, &pos);
    BoardModelPosSetV(f->mdl, &pos);
    f->space = space;
    f->state = 0;
    f->time = 0;
    f->coins = coins;
    f->player = -1;
    f->no = no;
    f->scale = 0.0f;
    f->posY = 0.0f;
    for (k = 0; k < 3; k++) {
        f->coin[k] = -1;
    }
    if (no > 5) { /* more than six: the oldest one goes */
        oldest = -1;
        for (i = 0; i < ORB7_FLOWER_MAX; i++) {
            if (w->f[i].mdl >= 0 && w->f[i].state != 3 && (oldest < 0 || w->f[i].no < w->f[oldest].no)) {
                oldest = i;
            }
        }
        if (oldest >= 0 && &w->f[oldest] != f) {
            w->f[oldest].state = 3;
            w->f[oldest].time = 0;
        }
    }
}

/* MBCapsuleFlower after the crack scene: FlowerObjCreate, FlowerOnF */
void Orb7FlowerStart(s32 player)
{
    OMOBJ *obj;
    ORB7FLOWERWORK *w;
    s32 i;
    s32 k;

    if (orb7FlowerObj != NULL) {
        return;
    }
    w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7FLOWERWORK), HU_MEMNUM_OVL);
    if (w == NULL) {
        return;
    }
    obj = omAddObjEx(boardObjMan, 0x101, 0, 0, -1, Orb7FlowerObjUpdate); /* after PlayerPosLerpFunc (0x100) */
    if (obj == NULL) {
        HuMemDirectFree(w);
        return;
    }
    memset(w, 0, sizeof(ORB7FLOWERWORK));
    for (i = 0; i < ORB7_FLOWER_MAX; i++) {
        w->f[i].mdl = -1;
        w->f[i].space = -1;
        w->f[i].player = -1;
        for (k = 0; k < 3; k++) {
            w->f[i].coin[k] = -1;
        }
    }
    w->player = player;
    obj->data = w;
    orb7FlowerObj = obj;
}

/* FlowerWalk's landing on a flower (called on each space passed): the coins, the squash */
void Orb7FlowerStep(s32 player, s32 space)
{
    ORB7FLOWER *f = Orb7FlowerFind(space);
    Vec pos;
    s32 k;
    s32 i;

    if (f == NULL || Orb7FlowerWork() == NULL || Orb7FlowerWork()->player != player) {
        return;
    }
    for (i = 0; i < 3 && GWPlayer[player].moving; i++) {
        HuPrcVSleep(); /* the overlay finishes the hop */
    }
    omVibrate(player, 20, 4, 4);
    /* FlowerCoinDispCreate */
    for (k = 0; k < 3; k++) {
        if (f->coin[k] >= 0) {
            BoardModelKill(f->coin[k]);
            f->coin[k] = -1;
        }
    }
    if (f->coins > 0) {
        BoardSpacePosGet(0, space, &pos);
        pos.y += f->posY + 250.0f;
        BoardCoinChgCreate(&pos, (s8)f->coins);
        BoardPlayerCoinsAdd(player, f->coins);
        HuAudFXPlay(7);
        f->coins = 0;
    }
    for (i = 1; i <= 15; i++) {
        f->scale = 1.0f - 0.3f * sind(180.0f * (i / 15.0f));
        BoardSpacePosGet(0, space, &pos);
        pos.y += f->posY;
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    f->scale = 1.0f;
    f->player = player;
}

/* MBFlowerMain (end of the move): every flower shrinks away, the walker rides his down */
void Orb7FlowerEnd(s32 player)
{
    ORB7FLOWERWORK *w = Orb7FlowerWork();
    ORB7FLOWER *f;
    s32 space = GWPlayer[player].space_curr;
    s32 other;
    s32 i;
    s32 guard;

    if (w == NULL) {
        return;
    }
    w->player = -1; /* no more hops */
    f = Orb7FlowerFind(space);
    if (f != NULL) {
        f->player = player;
    }
    BoardCameraTargetPlayerSet(player);
    Orb7PlayerRotate(player, 0.0f, 15);
    BoardCameraMotionWait();
    /* FlowerObjClose */
    w->closing = TRUE;
    for (i = 0; i < ORB7_FLOWER_MAX; i++) {
        if (w->f[i].mdl >= 0) {
            w->f[i].state = 3;
            w->f[i].time = 0;
        }
    }
    if (f != NULL) {
        for (guard = 0; orb7FlowerObj != NULL && Orb7FlowerFind(space) != NULL && guard < 120; guard++) {
            HuPrcVSleep();
        }
    }
    else {
        for (i = 0, other = -1; i < 4; i++) {
            if (i != player && GWPlayer[i].space_curr == space) {
                other = i;
            }
        }
        if (other >= 0) {
            HuPrcSleep(16);
        }
    }
    HuPrcSleep(3); /* the other flowers finish shrinking on their own, then the object ends */
}

/* =====================================================================================================
 * ---- Vacuum (capspecial.c MBCapsuleVaccum, VacuumRoulette, VacuumSuck*, VacuumCoin*, VacuumWindUpdate;
 * capmain.c MBCapsuleVacuumEff*, MBCapsuleVacuumCoin*, VacuumEffAdd/VacuumEffAdd2).
 * The vacuum (0x100016) comes out of the orb, 0x190003 is said, the Wheel of Woe (MP7 board.bin 0x8F pointer,
 * 0x8E base, 0x9C numbers 20/10/5/3) spins until A (CPU: 60-150 frames) and stops by rank for a human; the
 * walker takes the vacuum in hand (0xAA0028, frames 30-120 looped), wind streaks (0xF003F) blow in, every
 * rival leans against the pull (0xB0001C), the camera visits each rival's space and their coins fly out one by
 * one into the vacuum's nozzle, then up to 10 coins rain into it on the walker's space and he gets them all.
 * ===================================================================================================== */

#define ORB7_FILE_VACUUM_PTR 0x78  /* MP7 board.bin 0x8F */
#define ORB7_FILE_VACUUM_BASE 0x79 /* MP7 board.bin 0x8E */
#define ORB7_FILE_VACUUM_NUM 0x7A  /* MP7 board.bin 0x9C, banks 1-4 = 3 5 10 20 */

/* tamagoOfsTbl+0x164 (non-team rows: data, prio, x, y, bank), +0x1DC rouletteStopNum, +0x22C results */
static const s32 orb7VacuumSprTbl[6][5] = {
    { ORB7_FILE_VACUUM_PTR, 0x14, 0, 0, 0 },     { ORB7_FILE_VACUUM_BASE, 0x50, 0, 0, 0 },
    { ORB7_FILE_VACUUM_NUM, 0x46, 0, 70, 4 },    { ORB7_FILE_VACUUM_NUM, 0x46, -70, 0, 3 },
    { ORB7_FILE_VACUUM_NUM, 0x46, 0, -70, 2 },   { ORB7_FILE_VACUUM_NUM, 0x46, 70, 0, 1 },
};
static const u8 orb7VacuumStopTbl[4][4] = { { 1, 2, 3, 3 }, { 1, 2, 2, 3 }, { 0, 1, 1, 2 }, { 0, 0, 1, 2 } };
static const s32 orb7VacuumResultTbl[4] = { 20, 10, 5, 3 };
/* vtxData$1800 (first quad: flat, along z) */
static Vec orb7VacuumVtx[4] = { { -0.5f, 0.0f, 0.5f }, { 0.5f, 0.0f, 0.5f }, { 0.5f, 0.0f, -0.5f }, { -0.5f, 0.0f, -0.5f } };

static void Orb7VacuumSprPos(s16 *spr, float s)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        if (spr[i] >= 0) {
            espScaleSet(spr[i], s, s);
            espPosSet(spr[i], 288.0f + s * orb7VacuumSprTbl[i][2], 240.0f + s * orb7VacuumSprTbl[i][3]);
        }
    }
}

static float Orb7VacuumWrap(float a)
{
    if (a >= 360.0f) {
        a -= 360.0f;
    }
    return a;
}

static s32 Orb7VacuumIndex(float a)
{
    s32 n = (s32)((45.0f + a) / 90.0f);

    if (n < 0) {
        n += 4;
    }
    else if (n >= 4) {
        n -= 4;
    }
    return n;
}

/* VacuumRoulette: returns the coins each rival loses */
static s32 Orb7VacuumRoulette(s32 player)
{
    static char helpText[32];
    s16 spr[6];
    s32 com = GWPlayer[player].com;
    s32 port = GWPlayer[player].port & 3;
    s32 se;
    s32 i;
    s32 t;
    s32 n;
    s32 stop;
    s32 want;
    s32 spinMin;
    s32 decel;
    s16 help;
    float ang = 180.0f;
    float speed = 0.0f;
    float a;
    float v;
    float s;
    float size[2];
    BOOL vis = Orb7FileHas(ORB7_FILE_VACUUM_PTR);

    for (i = 0; i < 6; i++) {
        spr[i] = -1;
        if (vis) {
            spr[i] = espEntry(OrbDataNum(orb7VacuumSprTbl[i][0]), orb7VacuumSprTbl[i][1], orb7VacuumSprTbl[i][4]);
        }
        if (spr[i] >= 0) {
            espAttrSet(spr[i], HUSPR_ATTR_NOANIM | HUSPR_ATTR_LINEAR);
            espDrawNoSet(spr[i], 0x20);
        }
    }
    Orb7VacuumSprPos(spr, 0.0f);
    for (t = 1; t <= 30; t++) {
        a = t / 30.0f;
        Orb7VacuumSprPos(spr, a + sind(180.0f * a));
        if (spr[0] >= 0) {
            espZRotSet(spr[0], 180.0f + 180.0f);
        }
        HuPrcVSleep();
    }
    /* 0x1B0041 "(A) Stop" */
    helpText[0] = 0;
    OrbTextCat(helpText, sizeof(helpText), "\x0E\x03 Stop");
    HuWinMesMaxSizeGet(1, size, (uintptr_t)helpText);
    help = HuWinCreate(288.0f - (0.5f * size[0] - 16.0f), 440.0f - size[1], size[0], size[1], 0);
    HuWinDrawNoSet(help, 0x40);
    HuWinMesSpeedSet(help, 0);
    HuWinMesSet(help, (uintptr_t)helpText);
    se = Orb7FXPlay(0x45A);
    for (t = 1; t <= 30; t++) {
        a = t / 30.0f;
        speed = 20.0f * (a * a);
        ang = Orb7VacuumWrap(ang + speed);
        if (spr[0] >= 0) {
            espZRotSet(spr[0], 180.0f + ang);
        }
        HuPrcVSleep();
    }
    spinMin = (s32)(60.0f + 90.0f * Orb7Rand());
    for (t = 1; t < 0x8000; t++) { /* MP7: no limit for a human (A), the CPU stops after 60-150 frames */
        ang = Orb7VacuumWrap(ang + speed);
        if (spr[0] >= 0) {
            espZRotSet(spr[0], 180.0f + ang);
        }
        if (com ? (t >= spinMin) : ((HuPadBtnDown[port] & PAD_BUTTON_A) != 0)) {
            break;
        }
        HuPrcVSleep();
    }
    if (se >= 0) {
        HuAudFXStop(se);
    }
    HuWinKill(help);
    if (com) {
        decel = (s32)(60.0f * (1.0f + 0.3f * Orb7Rand()));
    }
    else {
        /* a human's wheel stops where rank says (rouletteStopNum) */
        want = orb7VacuumStopTbl[BoardPlayerRankCalc(player) & 3][BoardRandMod(4)];
        n = 60;
        do {
            n += 2;
            v = speed;
            a = ang;
            while (v > 0.0f) {
                v -= 20.0f * (1.0f / n);
                if (v < 0.0f) {
                    v = 0.0f;
                }
                a = Orb7VacuumWrap(a + v);
            }
        } while (Orb7VacuumIndex(a) != want && n < 2000);
        decel = n + (s32)(6.0f * Orb7Rand());
    }
    while (speed > 0.0f) {
        speed -= 20.0f * (1.0f / decel);
        if (speed < 0.0f) {
            speed = 0.0f;
        }
        ang = Orb7VacuumWrap(ang + speed);
        if (spr[0] >= 0) {
            espZRotSet(spr[0], 180.0f + ang);
        }
        HuPrcVSleep();
    }
    Orb7FXPlay(0x42C);
    stop = Orb7VacuumIndex(ang);
    for (t = 1; t <= 180; t += 3) {
        s = 1.0f + 0.3f * sind(3.0f * (360.0f * (t / 180.0f)));
        if (spr[stop + 2] >= 0) {
            espScaleSet(spr[stop + 2], s, s);
        }
        HuPrcVSleep();
    }
    for (t = 1; t <= 18; t++) {
        Orb7VacuumSprPos(spr, 1.0f - t / 18.0f);
        HuPrcVSleep();
    }
    for (i = 0; i < 6; i++) {
        if (spr[i] >= 0) {
            espKill(spr[i]);
        }
    }
    return orb7VacuumResultTbl[stop];
}

/* VacuumEffAdd's work (0xA8): a point pulled into the nozzle along a curve, circling the pull's axis */
typedef struct {
    s32 used;
    s32 time;
    s32 timeMax;
    s32 life;
    s32 trailOn;
    Vec cur;
    Vec prev;
    Vec trail[4];
    Vec p0;
    Vec p1;
    Vec p2;
    float ang;
    float angSpeed;
    float dist;
    float radius;
    float dir;
    Vec rot;
    s16 mdl;
    s16 part;
} ORB7VACUUMP;

static Vec orb7VacuumNear; /* capsuleVacuumCoinPos: the nozzle (hook * (0,100,0)) */
static Vec orb7VacuumFar;  /* and hook * (0,750,0) */

static void Orb7VacuumPAdd(ORB7VACUUMP *p, Vec *pos, float speed, float ctrl)
{
    Vec d;
    float mag;
    s32 i;

    p->time = 0;
    p->timeMax = 0;
    p->life = -1;
    p->trailOn = 0;
    p->prev = p->cur = *pos;
    for (i = 0; i < 4; i++) {
        p->trail[i] = p->cur;
    }
    p->p0 = *pos;
    p->p2 = orb7VacuumFar;
    PSVECSubtract(&p->p2, &p->p0, &d);
    mag = PSVECMag(&d);
    PSVECScale(&d, &d, ctrl);
    p->p1.x = d.x + 0.2f * (mag * (-0.5f + Orb7Rand()));
    p->p1.y = d.y + 0.2f * (mag * (-0.5f + Orb7Rand()));
    p->p1.z = d.z + 0.2f * (mag * (-0.5f + Orb7Rand()));
    PSVECAdd(&p->p1, &p->p0, &p->p1);
    PSVECSubtract(&p->p2, &p->p0, &d);
    p->ang = 360.0f * Orb7Rand();
    p->angSpeed = 10.0f + 5.0f * Orb7Rand();
    p->dist = PSVECMag(&d);
    p->radius = 0.35f * p->dist + 100.0f * (1.0f + Orb7Rand());
    p->dir = 1.0f;
    if (speed <= 0.0f) {
        speed = 0.01f;
    }
    p->timeMax = (s32)(p->dist / (50.0f * speed));
    if (p->timeMax < 1) {
        p->timeMax = 1;
    }
}

static void Orb7VacuumPStep(ORB7VACUUMP *p)
{
    Vec b;
    Vec axis;
    Vec c;
    Vec off;
    float t;
    float w;
    float k;
    s32 i;

    p->time++;
    t = (float)p->time / p->timeMax;
    p->p2 = orb7VacuumFar;
    Orb7BezierGetV(&p->p0, &p->p1, &p->p2, &b, t);
    PSVECSubtract(&orb7VacuumFar, &orb7VacuumNear, &axis);
    if (PSVECMag(&axis) > 0.0f) {
        PSVECNormalize(&axis, &axis);
    }
    PSVECScale(&axis, &axis, p->dist * (0.3f * cosd(90.0f * t)));
    PSVECAdd(&orb7VacuumNear, &axis, &c);
    p->ang += p->dir * (5.0f + t * p->angSpeed);
    if (p->ang > 360.0f) {
        p->ang -= 360.0f;
    }
    off.x = (1.0f - 0.9f * t) * (p->radius * sind(p->ang));
    off.y = 0.0f;
    off.z = (1.0f - 0.9f * t) * (p->radius * cosd(p->ang));
    PSVECAdd(&c, &off, &c);
    w = (t < 0.75f) ? 1.333333f * t : 1.0f;
    k = sind(90.0f * w);
    k = k * k;
    p->prev = p->cur;
    p->cur.x = b.x + k * (c.x - b.x);
    p->cur.y = b.y + k * (c.y - b.y);
    p->cur.z = b.z + k * (c.z - b.z);
    if (p->trailOn) {
        for (i = 2; i > 0; i--) {
            p->trail[i] = p->trail[i - 1];
        }
        p->trail[0] = p->cur;
    }
}

/* ---- MBCapsuleVacuumEff: wind streaks (0xF003F, 3x3 grid, three quads per streak) ---- */
#define ORB7_VACUUM_WIND_MAX 0x100

typedef struct {
    s16 mdl;
    s16 pad;
    float tpLvl;
    ANIMDATA *anim;
    ORB7VACUUMP p[ORB7_VACUUM_WIND_MAX];
} ORB7VACUUMEFF;

static OMOBJ *orb7VacuumEffObj;

static void Orb7VacuumEffUpdate(OMOBJ *obj)
{
    ORB7VACUUMEFF *work = obj->data;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    ORB7VACUUMP *p;
    Vec d;
    Vec pos;
    Vec rot;
    float scale;
    s32 alpha;
    s32 a;
    s32 i;
    s32 k;
    Vec prevPos;
    Vec prevRot;
    float prevScale;
    s32 prevAlpha;

    if (BoardIsKill() || orb7VacuumEffObj != obj) {
        if (work->mdl >= 0) {
            Hu3DModelKill(work->mdl);
        }
        Orb7AnimKill(work->anim);
        if (orb7VacuumEffObj == obj) {
            orb7VacuumEffObj = NULL;
        }
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (work->mdl < 0) {
        return;
    }
    data = Orb7EffDataGet(work->mdl);
    for (i = 0, p = work->p; i < ORB7_VACUUM_WIND_MAX; i++, p++) {
        if (!p->used) {
            continue;
        }
        part = &data->part[i * 3];
        Orb7VacuumPStep(p);
        if (p->time >= p->timeMax || --p->life == 0) {
            p->used = 0;
            for (k = 0; k < 3; k++) {
                part[k].active = 0;
            }
            continue;
        }
        alpha = part[0].color.a + part[0].time;
        if (alpha > part[0].mode) {
            alpha = part[0].mode;
        }
        prevPos = part[0].pos;
        prevRot = part[0].rot;
        prevScale = part[0].scale;
        prevAlpha = alpha;
        for (k = 0; k < 3; k++) {
            pos = part[k].pos;
            rot = part[k].rot;
            scale = part[k].scale;
            a = part[k].color.a;
            if (k == 0) {
                PSVECSubtract(&p->trail[0], &p->trail[1], &d);
                PSVECScale(&d, &d, 0.5f);
                PSVECAdd(&p->trail[1], &d, &part[0].pos);
                Orb7VecRotGet(&d, &part[0].rot);
                part[0].color.a = (u8)(alpha * work->tpLvl);
            }
            else {
                part[k].pos = prevPos;
                part[k].rot = prevRot;
                part[k].scale = prevScale;
                part[k].color.a = (u8)(prevAlpha * work->tpLvl);
            }
            prevPos = pos;
            prevRot = rot;
            prevScale = scale;
            prevAlpha = a;
        }
    }
}

static void Orb7VacuumEffCreate(void)
{
    OMOBJ *obj;
    ORB7VACUUMEFF *work;
    ORB7EFFDATA *data;

    if (orb7VacuumEffObj != NULL) {
        return;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7VacuumEffUpdate);
    if (obj == NULL) {
        return;
    }
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7VACUUMEFF), HU_MEMNUM_OVL);
    if (work == NULL) {
        omDelObjEx(boardObjMan, obj);
        return;
    }
    memset(work, 0, sizeof(ORB7VACUUMEFF));
    obj->data = work;
    orb7VacuumEffObj = obj;
    work->tpLvl = 1.0f;
    work->mdl = -1;
    work->anim = Orb7AnimRead(0x3F);
    if (work->anim == NULL) {
        return;
    }
    work->mdl = Orb7EffCreate(work->anim, ORB7_VACUUM_WIND_MAX * 3);
    data = Orb7EffDataGet(work->mdl);
    data->basePos = orb7VacuumVtx;
    Orb7EffGridSet(work->mdl, 3, 3, 1);
    Hu3DModelLayerSet(work->mdl, 5);
    data->attr |= 0x40 | ORB7_EFF_SCALE3 | ORB7_EFF_ROT3 | ORB7_EFF_SCREEN;
}

static void Orb7VacuumEffKill(void)
{
    orb7VacuumEffObj = NULL; /* the object frees itself */
}

static void Orb7VacuumEffTPLvlSet(float lvl)
{
    if (orb7VacuumEffObj != NULL) {
        ((ORB7VACUUMEFF *)orb7VacuumEffObj->data)->tpLvl = lvl;
    }
}

/* MBCapsuleVacuumEffAdd */
static void Orb7VacuumEffAdd(Vec *pos, s32 shortLife)
{
    ORB7VACUUMEFF *work;
    ORB7EFFDATA *data;
    ORB7EFFPART *part;
    ORB7VACUUMP *p;
    Vec d;
    float h;
    s32 i;
    s32 k;

    if (orb7VacuumEffObj == NULL) {
        return;
    }
    work = orb7VacuumEffObj->data;
    if (work->mdl < 0) {
        return;
    }
    data = Orb7EffDataGet(work->mdl);
    for (i = 0, p = work->p; i < ORB7_VACUUM_WIND_MAX; i++, p++) {
        if (!p->used) {
            break;
        }
    }
    if (i >= ORB7_VACUUM_WIND_MAX) {
        return;
    }
    Orb7VacuumPAdd(p, pos, 1.0f + Orb7Rand(), 0.75f);
    p->radius *= 1.0f + 0.2f * Orb7Rand();
    p->trailOn = 1;
    p->life = shortLife ? 20 : -1;
    p->used = 1;
    part = &data->part[i * 3];
    part->active = 1;
    part->scale = 100.0f * (1.25f + 0.5f * Orb7Rand());
    part->scaleV.x = 0.5f;
    part->scaleV.y = part->scaleV.z = 1.0f;
    part->pos = *pos;
    part->pat = (frand() & 0x7FFF) % 3 * 3;
    part->color.r = part->color.g = part->color.b = 0xFF;
    part->color.a = 0;
    part->mode = (s16)(64.0f + 64.0f * Orb7Rand()); /* MP7 +0x02: the most alpha */
    part->time = 8;                                  /* MP7 +0x04: alpha step */
    PSVECSubtract(&orb7VacuumNear, pos, &d);
    h = sqrtf(d.x * d.x + d.z * d.z);
    part->rot.x = atan2d(-d.y, h);
    part->rot.y = atan2d(d.x, d.z);
    part->rot.z = 0.0f;
    for (k = 1; k < 3; k++) {
        part[k].active = 1;
        part[k].scale = part->scale;
        part[k].scaleV = part->scaleV;
        part[k].pos = part->pos;
        part[k].rot = part->rot;
        part[k].pat = part->pat + k;
        part[k].color = part->color;
    }
}

/* ---- MBCapsuleVacuumCoin: 32 coins pulled into the nozzle ---- */
#define ORB7_VACUUM_COIN_MAX 0x20

static ORB7VACUUMP *orb7VacuumCoin;
static OMOBJ *orb7VacuumCoinObj;

static void Orb7VacuumCoinUpdate(OMOBJ *obj)
{
    ORB7VACUUMP *p = obj->data;
    s32 i;

    if (BoardIsKill() || orb7VacuumCoinObj != obj) {
        for (i = 0; i < ORB7_VACUUM_COIN_MAX; i++) {
            if (p[i].mdl >= 0) {
                BoardModelKill(p[i].mdl);
            }
        }
        if (orb7VacuumCoinObj == obj) {
            orb7VacuumCoinObj = NULL;
            orb7VacuumCoin = NULL;
        }
        HuMemDirectFree(p);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    for (i = 0; i < ORB7_VACUUM_COIN_MAX; i++, p++) {
        if (!p->used) {
            continue;
        }
        Orb7VacuumPStep(p);
        p->rot.z = p->ang;
        BoardModelPosSetV(p->mdl, &p->cur);
        BoardModelRotSetV(p->mdl, &p->rot);
        if (p->time >= p->timeMax || --p->life == 0) {
            BoardModelVisibilitySet(p->mdl, 0);
            p->used = 0;
        }
    }
}

static void Orb7VacuumCoinCreate(void)
{
    OMOBJ *obj;
    ORB7VACUUMP *p;
    s32 i;

    if (orb7VacuumCoinObj != NULL) {
        return;
    }
    p = HuMemDirectMallocNum(HEAP_HEAP, ORB7_VACUUM_COIN_MAX * sizeof(ORB7VACUUMP), HU_MEMNUM_OVL);
    if (p == NULL) {
        return;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7VacuumCoinUpdate);
    if (obj == NULL) {
        HuMemDirectFree(p);
        return;
    }
    memset(p, 0, ORB7_VACUUM_COIN_MAX * sizeof(ORB7VACUUMP));
    for (i = 0; i < ORB7_VACUUM_COIN_MAX; i++) {
        p[i].mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 10), NULL, 1);
        BoardModelVisibilitySet(p[i].mdl, 0);
    }
    obj->data = p;
    orb7VacuumCoinObj = obj;
    orb7VacuumCoin = p;
}

static void Orb7VacuumCoinReset(Vec *pos, s32 shortLife)
{
    ORB7VACUUMP *p = orb7VacuumCoin;
    s32 i;

    if (orb7VacuumCoinObj == NULL || p == NULL) {
        return;
    }
    for (i = 0; i < ORB7_VACUUM_COIN_MAX; i++, p++) {
        if (!p->used) {
            break;
        }
    }
    if (i >= ORB7_VACUUM_COIN_MAX) {
        return;
    }
    Orb7VacuumPAdd(p, pos, 1.0f, 0.5f);
    p->dir = 0.5f + 0.5f * Orb7Rand();
    if (shortLife) {
        p->life = 15;
    }
    BoardModelVisibilitySet(p->mdl, 1);
    p->used = 1;
    p->rot.x = 180.0f * Orb7Rand();
    p->rot.y = 180.0f * Orb7Rand();
    p->rot.z = 0.0f;
    BoardModelPosSetV(p->mdl, &p->p0);
    BoardModelRotSetV(p->mdl, &p->rot);
}

static s32 Orb7VacuumCoinNumGet(void)
{
    ORB7VACUUMP *p = orb7VacuumCoin;
    s32 n = 0;
    s32 i;

    if (orb7VacuumCoinObj == NULL || p == NULL) {
        return 0;
    }
    for (i = 0; i < ORB7_VACUUM_COIN_MAX; i++, p++) {
        if (p->used) {
            n++;
        }
    }
    return n;
}

static void Orb7VacuumCoinKill(void)
{
    orb7VacuumCoinObj = NULL; /* the object frees itself */
    orb7VacuumCoin = NULL;
}

/* ---- VacuumCoinCreate/Update: the nozzle follows the walker's hand; at the end a dust cloud ---- */
typedef struct {
    s32 player;
    s32 stop;
    char *hook;
    ORB7EFF *dust;
} ORB7VACUUMHAND;

static OMOBJ *orb7VacuumHandObj;

static void Orb7VacuumHandMtxGet(ORB7VACUUMHAND *work, Mtx m)
{
    s16 id = BoardModelIDGet(BoardPlayerModelGet(work->player));

    PSMTXIdentity(m);
    if (id >= 0 && work->hook != NULL) {
        Hu3DModelObjMtxGet(id, work->hook, m);
    }
}

static void Orb7VacuumHandUpdate(OMOBJ *obj)
{
    static const Vec yOfsNear = { 0.0f, 100.0f, 0.0f }; /* yOfs$1250 */
    static const Vec yOfsFar = { 0.0f, 750.0f, 0.0f };  /* yOfs$1251 */
    ORB7VACUUMHAND *work = obj->data;
    Mtx m;
    Vec pos;

    if (work->stop || BoardIsKill() || orb7VacuumHandObj != obj) {
        if (work->stop && !BoardIsKill()) {
            Orb7VacuumHandMtxGet(work, m);
            pos.x = m[0][3];
            pos.y = m[1][3];
            pos.z = m[2][3];
            Orb7DustRingAdd(work->dust, &pos, FALSE);
        }
        if (orb7VacuumHandObj == obj) {
            orb7VacuumHandObj = NULL;
        }
        HuMemDirectFree(work);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    Orb7VacuumHandMtxGet(work, m);
    PSMTXMultVec(m, (Vec *)&yOfsNear, &orb7VacuumNear);
    PSMTXMultVec(m, (Vec *)&yOfsFar, &orb7VacuumFar);
}

static ORB7VACUUMHAND *Orb7VacuumHandCreate(s32 player, char *hook, ORB7EFF *dust)
{
    OMOBJ *obj;
    ORB7VACUUMHAND *work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7VACUUMHAND), HU_MEMNUM_OVL);

    if (work == NULL) {
        return NULL;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7VacuumHandUpdate);
    if (obj == NULL) {
        HuMemDirectFree(work);
        return NULL;
    }
    memset(work, 0, sizeof(ORB7VACUUMHAND));
    work->player = player;
    work->hook = hook;
    work->dust = dust;
    obj->data = work;
    orb7VacuumHandObj = obj;
    Orb7VacuumHandUpdate(obj); /* the nozzle is known before the first coin */
    return work;
}

/* ---- VacuumSuckCreate/Update: a rival is tugged toward the walker, turns away and leans against it ---- */
typedef struct {
    s32 player;
    s32 state;
    float c;
    s32 n;
    s32 nMax;
    BOOL stop;
    BOOL done;
    Vec from;
    Vec to;
    s32 mot;
} ORB7VACUUMSUCK;

static ORB7VACUUMSUCK *orb7VacuumSuck[4];

static void Orb7VacuumSuckPos(ORB7VACUUMSUCK *s, float f)
{
    Vec pos;

    pos.x = s->from.x + f * (s->to.x - s->from.x);
    pos.y = s->from.y + f * (s->to.y - s->from.y);
    pos.z = s->from.z + f * (s->to.z - s->from.z);
    BoardPlayerPosSetV(s->player, &pos);
}

static void Orb7VacuumSuckUpdate(OMOBJ *obj)
{
    ORB7VACUUMSUCK *s = obj->data;
    Vec d;
    Vec rot;
    float f;
    float t;

    if (BoardIsKill() || s->done) {
        if (!BoardIsKill() && s->mot >= 0) {
            BoardPlayerMotionKill(s->player, s->mot);
        }
        if (orb7VacuumSuck[s->player & 3] == s) {
            orb7VacuumSuck[s->player & 3] = NULL;
        }
        HuMemDirectFree(s);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    switch (s->state) {
        case 0:
            s->c += 1.0f + 2.0f * Orb7Rand();
            Orb7VacuumSuckPos(s, fabs(sind(s->c)));
            if (s->c >= 90.0f) {
                BoardPlayerMotionShiftSet(s->player, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                s->state++;
            }
            break;
        case 1:
            s->c += 1.0f + 2.0f * Orb7Rand();
            Orb7VacuumSuckPos(s, fabs(sind(s->c)));
            BoardPlayerRotGet(s->player, &rot);
            PSVECSubtract(&s->from, &s->to, &d);
            rot.y = Orb7AngleLerp(atan2d(d.x, d.z), rot.y, 5.0f);
            BoardPlayerRotSetV(s->player, &rot);
            if (s->c >= 180.0f) {
                if (s->mot >= 0) {
                    BoardPlayerMotionShiftSet(s->player, s->mot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                }
                s->state++;
            }
            break;
        case 2:
            s->c += 1.0f + 2.0f * Orb7Rand();
            f = fabs(sind(s->c));
            t = 0.0f;
            if (s->stop) {
                t = (float)s->n++ / s->nMax;
                f *= cosd(90.0f * t);
            }
            Orb7VacuumSuckPos(s, f);
            if (s->stop && t >= 1.0f) {
                BoardPlayerMotionShiftSet(s->player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                BoardPlayerPosGet(s->player, &s->to);
                s->state++;
                s->c = 0.0f;
            }
            break;
        default:
            BoardPlayerRotGet(s->player, &rot); /* MBPlayerRotateStart(0, 15) */
            rot.y = Orb7AngleLerp(0.0f, rot.y, 12.0f);
            BoardPlayerRotSetV(s->player, &rot);
            if (++s->c > 20.0f) {
                s->done = TRUE;
            }
            break;
    }
}

static void Orb7VacuumSuckCreate(s32 player, Vec *toward)
{
    OMOBJ *obj;
    ORB7VACUUMSUCK *s = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7VACUUMSUCK), HU_MEMNUM_OVL);
    Vec d;
    float len;

    if (s == NULL) {
        return;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7VacuumSuckUpdate);
    if (obj == NULL) {
        HuMemDirectFree(s);
        return;
    }
    memset(s, 0, sizeof(ORB7VACUUMSUCK));
    s->player = player;
    s->nMax = (s32)(30.0f * (1.0f + 0.5f * Orb7Rand()));
    len = 100.0f * (0.3f + 0.2f * Orb7Rand());
    BoardPlayerPosGet(player, &s->from);
    PSVECSubtract(toward, &s->from, &d);
    if (PSVECMag(&d) > 0.0f) {
        PSVECNormalize(&d, &d);
    }
    PSVECScale(&d, &d, len);
    PSVECAdd(&s->from, &d, &s->to);
    s->mot = Orb7Mp7PlayerMotionCreate(player, 0xB0001C);
    obj->data = s;
    orb7VacuumSuck[player & 3] = s;
}

/* ---- VacuumWindUpdate: n streaks a frame around the camera's target; the walker's pad rumbles ---- */
typedef struct {
    s32 num;
    s32 shortLife;
    s32 player;
    BOOL end;
    s32 vib;
} ORB7VACUUMWIND;

static ORB7VACUUMWIND *orb7VacuumWind;
static OMOBJ *orb7VacuumWindObj;

static void Orb7VacuumWindUpdate(OMOBJ *obj)
{
    ORB7VACUUMWIND *w = obj->data;
    Vec pos;
    s32 i;

    if (w->end || BoardIsKill() || orb7VacuumWindObj != obj) {
        if (orb7VacuumWindObj == obj) {
            orb7VacuumWindObj = NULL;
            orb7VacuumWind = NULL;
        }
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (++w->vib >= 20) {
        omVibrate(w->player, 20, 4, 4);
        w->vib = 0;
    }
    for (i = 0; i < w->num; i++) {
        BoardCameraTargetGet(&pos);
        pos.x += 30.0f * (100.0f * (-0.5f + Orb7Rand()));
        pos.y += 3.0f * (100.0f * (1.0f + 0.5f * (-0.5f + Orb7Rand())));
        pos.z += 20.0f * (100.0f * (-0.5f + Orb7Rand()));
        Orb7VacuumEffAdd(&pos, w->shortLife);
    }
}

static void Orb7VacuumWindSet(s32 num, s32 shortLife)
{
    if (orb7VacuumWind != NULL) {
        orb7VacuumWind->num = num;
        orb7VacuumWind->shortLife = shortLife;
    }
}

static void Orb7VacuumWindCreate(s32 player)
{
    OMOBJ *obj;
    ORB7VACUUMWIND *w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7VACUUMWIND), HU_MEMNUM_OVL);

    if (w == NULL) {
        return;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7VacuumWindUpdate);
    if (obj == NULL) {
        HuMemDirectFree(w);
        return;
    }
    memset(w, 0, sizeof(ORB7VACUUMWIND));
    w->player = player;
    w->num = 3;
    obj->data = w;
    orb7VacuumWindObj = obj;
    orb7VacuumWind = w;
}

static void Orb7VacuumAllShow(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        BoardModelVisibilitySet(BoardPlayerModelGet(i), 1);
    }
}

/* MBCapsuleVaccum (after the crack scene) */
static void Orb7Vacuum(s32 player)
{
    s16 playerMdl = BoardPlayerModelGet(player);
    s16 vac = Orb7ModelCreate(0x100016, NULL, 0);
    s32 mot = Orb7Mp7PlayerMotionCreate(player, 0xAA0028);
    ORB7EFF *dust = Orb7ExplodeEffCreate();
    ORB7VACUUMHAND *hand = NULL;
    char *hook = Orb7HandHookGet(player);
    s32 coins;
    s32 total = 0;
    s32 far = 0;
    s32 se;
    s32 victim[4];
    s32 loss[4];
    s32 lost[4];
    s32 chg[4];
    s32 num;
    s32 space;
    s32 ownSpace = GWPlayer[player].space_curr;
    s32 i;
    s32 j;
    s32 t;
    s32 guard;
    BOOL left;
    float f;
    Vec home;
    Vec from;
    Vec to;
    Vec pos;
    Vec off;

    BoardPlayerPosGet(player, &home);
    if (vac >= 0) {
        BoardModelMotionSpeedSet(vac, 0.0f);
        BoardModelAttrSet(vac, 0x40000001);
        BoardPlayerPosGet(player, &from);
        from.y += 30.0f;
        from.z += 65.0f;
        BoardPlayerPosGet(player, &to);
        to.y += 250.0f;
        for (t = 1; t <= 30; t++) {
            f = t / 30.0f;
            Orb7VecChase(&from, &to, &pos, cosd(90.0f * f));
            pos.y += 100.0f * sind(180.0f * f);
            BoardModelPosSetV(vac, &pos);
            HuPrcVSleep();
        }
    }
    Orb7SayIns("The \x1E\x06Wheel of Woe\x1E\x08 will decide\nhow many \x1E\x05" "coins\x1E\x08 you lose!", -1, -1); /* 0x190003 */
    coins = Orb7VacuumRoulette(player);
    BoardStatusShowSetAll(1);
    if (mot >= 0) {
        BoardPlayerMotionShiftSet(player, mot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    HuPrcSleep(8);
    if (vac >= 0 && hook != NULL) {
        BoardModelPosGet(vac, &from);
        for (t = 1; t <= 30; t++) {
            f = t / 30.0f;
            Orb7MdlObjPosGet(playerMdl, hook, &to);
            Orb7VecChase(&from, &to, &pos, f);
            BoardModelPosSetV(vac, &pos);
            HuPrcVSleep();
        }
        BoardModelPosSet(vac, 0.0f, 0.0f, 0.0f);
        BoardModelRotSet(vac, 0.0f, 0.0f, 0.0f);
        BoardModelHookSet(playerMdl, hook, vac);
    }
    if (mot >= 0 && BoardModelIDGet(playerMdl) >= 0) {
        Hu3DMotionStartEndSet(BoardModelIDGet(playerMdl), 30.0f, 120.0f);
    }
    hand = Orb7VacuumHandCreate(player, hook, dust);
    Orb7VacuumEffCreate();
    HuPrcVSleep();
    Orb7VacuumCoinCreate();
    HuPrcVSleep();
    for (i = 0; i < 4; i++) {
        orb7VacuumSuck[i] = NULL;
        if (i != player) {
            Orb7VacuumSuckCreate(i, &home);
        }
    }
    Orb7VacuumWindCreate(player);
    se = Orb7FXPlay(0x452);
    for (t = 0; t < 30; t++) {
        f = t / 30.0f;
        Orb7VacuumEffTPLvlSet(0.9f * f);
        if (vac >= 0) {
            BoardModelMotionSpeedSet(vac, f);
        }
        HuPrcVSleep();
    }
    Orb7VacuumWindSet(6, 0);
    HuPrcSleep(60);
    Orb7WipeOut();
    Orb7VacuumWindSet(6, 1);
    /* MP7 goes through the spaces in order: each space with rivals on it */
    for (space = 1; space <= BoardSpaceCountGet(0); space++) {
        num = 0;
        for (i = 0; i < 4; i++) {
            if (i != player && GWPlayer[i].space_curr == space) {
                victim[num] = i;
                lost[num] = coins;
                if (lost[num] > BoardPlayerCoinsGet(i)) {
                    lost[num] = BoardPlayerCoinsGet(i);
                }
                loss[num] = lost[num];
                chg[num] = -1;
                num++;
            }
        }
        if (num == 0) {
            continue;
        }
        BoardSpacePosGet(0, space, &home);
        for (i = 0; i < 4; i++) {
            BoardPlayerPosGet(i, &pos);
            BoardModelVisibilitySet(BoardPlayerModelGet(i), (fabs(pos.x - home.x) < 1000.0 && fabs(pos.z - home.z) < 1000.0) ? 1 : 0);
        }
        off.x = 0.0f;
        off.y = 150.0f;
        off.z = 0.0f;
        BoardCameraMoveSet(0);
        Orb7CameraMasuViewSet(space, &off, 1);
        BoardCameraMotionWait();
        BoardCameraMoveSet(1);
        Orb7WipeIn();
        for (t = 0, left = TRUE; (t < 60 || left) && t < 1200; t++) {
            for (i = 0; i < 4; i++) {
                if (i != player && GWPlayer[i].space_curr == ownSpace && (t % 20) == 0) {
                    omVibrate(i, 20, 4, 4);
                }
            }
            if (t > 15 && (t & 3) == 0) {
                for (j = 0; j < num; j++) {
                    if (loss[j] > 0) {
                        HuAudFXPlay(7);
                        loss[j]--;
                        total++;
                        if (space != ownSpace) {
                            far++;
                        }
                        BoardPlayerCoinsAdd(victim[j], -1);
                        BoardPlayerPosGet(victim[j], &pos);
                        pos.y += 150.0f;
                        Orb7VacuumCoinReset(&pos, 1);
                    }
                }
            }
            for (j = 0, left = FALSE; j < num; j++) {
                if (loss[j] > 0) {
                    left = TRUE;
                }
            }
            HuPrcVSleep();
        }
        for (j = 0; j < num; j++) {
            BoardPlayerPosGet(victim[j], &pos);
            pos.y += 250.0f;
            chg[j] = BoardCoinChgCreate(&pos, (s8)(-lost[j] < -99 ? -99 : -lost[j]));
        }
        for (guard = 0; chg[num - 1] >= 0 && BoardCoinChgKillCheck(chg[num - 1]) == 0 && guard < 600; guard++) {
            HuPrcVSleep();
        }
        Orb7WipeOut();
    }
    Orb7CameraMasuViewEnd();
    Orb7VacuumAllShow();
    Orb7CameraPlayerSnap(player);
    Orb7VacuumWindSet(6, 0);
    for (i = 0; i < 10 && i < total && i < far; i++) {
        BoardPlayerPosGet(player, &pos);
        pos.x += 15.0f * (100.0f * (-0.5f + Orb7Rand())) - 2000.0f;
        pos.y += 5.0f * (100.0f * (1.0f + 0.5f * Orb7Rand()));
        pos.z += 1500.0f + 20.0f * (100.0f * (-0.5f + Orb7Rand()));
        Orb7VacuumCoinReset(&pos, 0);
    }
    Orb7WipeIn();
    for (t = 0; (t < 60 || Orb7VacuumCoinNumGet() > 0) && t < 900; t++) {
        HuPrcVSleep();
    }
    for (i = 0; i < 4; i++) {
        if (orb7VacuumSuck[i] != NULL) {
            orb7VacuumSuck[i]->stop = TRUE;
        }
    }
    if (se >= 0) {
        HuAudFXStop(se);
    }
    Orb7VacuumWindSet(3, 1);
    for (t = 0; t < 30; t++) {
        f = t / 30.0f;
        Orb7VacuumEffTPLvlSet(0.9f * (1.0f - f));
        if (vac >= 0) {
            BoardModelMotionSpeedSet(vac, 1.0f - f);
        }
        HuPrcVSleep();
    }
    if (orb7VacuumWind != NULL) {
        orb7VacuumWind->end = TRUE;
    }
    if (hand != NULL && orb7VacuumHandObj != NULL && orb7VacuumHandObj->data == hand) {
        hand->stop = TRUE;
    }
    if (vac >= 0) {
        if (hook != NULL) {
            BoardModelHookObjReset(playerMdl, hook);
        }
        BoardModelVisibilitySet(vac, 0);
    }
    Orb7FXPlay(0x342);
    Orb7VacuumAllShow();
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb7PlayerShiftWait(player);
    Orb7VacuumEffKill();
    Orb7VacuumCoinKill();
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    if (total != 0) {
        for (i = total; i > 0; i -= 99) {
            Orb7CoinsChg(player, (i > 99) ? 99 : i);
        }
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        Orb7PlayerMotionWaitEnd(player);
        BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb7PlayerShiftWait(player);
    }
    for (t = 0; t < 30; t++) { /* the rivals' tug objects let go (20 frames after standing) */
        for (i = 0, left = FALSE; i < 4; i++) {
            if (orb7VacuumSuck[i] != NULL) {
                left = TRUE;
            }
        }
        if (!left) {
            break;
        }
        HuPrcVSleep();
    }
    if (mot >= 0) {
        BoardPlayerMotionKill(player, mot);
    }
    if (vac >= 0) {
        BoardModelKill(vac);
    }
    Orb7ExplodeEffKill(dust);
}

/* ---- MBCapsuleRemove (capselect.c): with full hands, the orb ring with the new orb last; A throws the
 * one under the cursor away after 0x1B003B "Throw away the X Orb? Yes / No" (No = the ring again), with
 * sound 0x342 and a white dust burst; B quits (the new one goes). X / Y show the map / the board. CPU:
 * comSlot (MBCapsuleRemoveComGet), Yes. Returns the slot thrown away (held 0..n-1, n = the new orb) or -1. */
s32 Orb7Remove(s32 player, s32 orb, s32 comSlot)
{
    static char text[128];
    ORB7EFF *eff;
    s32 slot;
    s32 mdl;
    s32 res;
    s32 guard;
    Vec pos;

    while (!BoardIsKill()) {
        orb7SelExtra = orb;
        slot = Orb7Select(player, -1, comSlot);
        orb7SelExtra = -1;
        if (slot == ORB7_SEL_MAP || slot == ORB7_SEL_VIEW) {
            Orb7SelDrop(player);
            if (slot == ORB7_SEL_MAP) {
                BoardViewMapExec(player);
            }
            else {
                BoardViewOverheadExec(player);
            }
            continue;
        }
        if (slot < 0) {
            Orb7SelDrop(player);
            return -1;
        }
        text[0] = 0;
        OrbTextCat(text, sizeof(text), "Throw away the \x1E\x05");
        OrbTextCat(text, sizeof(text), OrbNameGet(slot == orb7SelExtraSlot ? orb : OrbGetSlot(player, slot)));
        OrbTextCat(text, sizeof(text), " Orb\x1E\x08?\n  \x0F Yes  \x0F No");
        BoardWinCreateChoice(2, (uintptr_t)text, -1, 0);
        if (GWPlayer[player].com) {
            BoardComKeySetLeft();
        }
        BoardWinWait();
        BoardWinKill();
        if (BoardWinChoiceGet() != 0) {
            Orb7SelDrop(player);
            continue;
        }
        Orb7SelResultGet(player, &mdl, &res);
        if (mdl != -1) {
            BoardModelPosGet(mdl, &pos);
            Orb7FXPlay(0x342);
            eff = Orb7ExplodeEffCreate();
            Orb7DustRingAdd(eff, &pos, TRUE);
            BoardModelVisibilitySet(mdl, 0);
            for (guard = 0; Orb7ExplodeEffAnimGet(eff) > 0 && guard < 300; guard++) {
                HuPrcVSleep();
            }
            Orb7ExplodeEffKill(eff);
            omVibrate(player, 20, 4, 4);
        }
        Orb7SelDrop(player);
        return slot;
    }
    return -1;
}

/* MP6 mbCapDelete (capselect.s): the MP6 ring with the new orb; A asks 0x3A0002 "Are you sure you want to throw
 * away a <orb> Orb? Yes / No" (No and B: the ring again, as mbCapMasuExec loops), Yes: sound 0x3FD and the white
 * dust burst (mbev_CapEffDustExplodeAdd = MP7's DustExplodeAdd), rumble 20/4/4. X / Y: map / board view. A CPU
 * picks comSlot and says Yes. Returns the slot thrown away (held 0..n-1, n = the new orb). */
s32 Orb6Remove(s32 player, s32 orb, s32 comSlot)
{
    static char text[160];
    ORB7EFF *eff;
    s32 slot;
    s32 mdl;
    s32 res;
    s32 guard;
    Vec pos;

    while (!BoardIsKill()) {
        orb7SelExtra = orb;
        slot = Orb7Select(player, -1, comSlot);
        orb7SelExtra = -1;
        if (slot == ORB7_SEL_MAP || slot == ORB7_SEL_VIEW) {
            Orb7SelDrop(player);
            if (slot == ORB7_SEL_MAP) {
                BoardViewMapExec(player);
            }
            else {
                BoardViewOverheadExec(player);
            }
            continue;
        }
        if (slot < 0) {
            Orb7SelDrop(player);
            continue;
        }
        text[0] = 0;
        OrbTextCat(text, sizeof(text), "Are you sure you want to throw away a\n");
        OrbTextCat(text, sizeof(text), OrbNameGet(slot == orb7SelExtraSlot ? orb : OrbGetSlot(player, slot)));
        OrbTextCat(text, sizeof(text), " Orb?\n       \x0FYes   \x0FNo");
        BoardWinCreateChoice(2, (uintptr_t)text, -1, 0);
        if (GWPlayer[player].com) {
            BoardComKeySetLeft();
        }
        BoardWinWait();
        BoardWinKill();
        if (BoardWinChoiceGet() != 0) {
            Orb7SelDrop(player);
            continue;
        }
        Orb7SelResultGet(player, &mdl, &res);
        if (mdl != -1) {
            BoardModelPosGet(mdl, &pos);
            HuAudMp6FXPlay(0x3FD);
            eff = Orb7ExplodeEffCreate();
            Orb7DustRingAdd(eff, &pos, TRUE);
            BoardModelVisibilitySet(mdl, 0);
            for (guard = 0; Orb7ExplodeEffAnimGet(eff) > 0 && guard < 300; guard++) {
                HuPrcVSleep();
            }
            Orb7ExplodeEffKill(eff);
            omVibrate(player, 20, 4, 4);
        }
        Orb7SelDrop(player);
        return slot;
    }
    return -1;
}

/* =====================================================================================================
 * ---- Egg (capspecial.c MBCapsuleTamagoTeam, MBTamagoBegin, TamagoWalk, TamagoObjCreate/Update,
 * TamagoCharCreate, TamagoCapsuleGet, MBTamagoMain): on a blue or red space with an orb the walker eats it
 * (sound 0x451, a little jump of 80), and an egg (capsule.bin 0x53, 0x54 for Peach/Daisy/Toadette/Birdo)
 * follows him, wobbling, along his own path (4, 8, 12 frames behind); at the end of the move each egg
 * shrinks away as its orb is handed over. MP7's Yoshi / Birdo tongue moves (capsulechar1 0-2) are MP7
 * skeleton moves with no MP4 refit: every walker uses board move 4, as MP7 does for everyone else.
 * ===================================================================================================== */

#define ORB7_TAMAGO_HIST 128

typedef struct {
    s16 mdl;
    s16 pad;
    s32 orb;
    s32 state;
    s32 time;
    s32 timeMax;
    s32 delay;
    s32 rotA;
    s32 rotB;
    float ampA;
    float ampB;
    Vec pos;
    Vec rot;
    Vec ofs;
    Vec from;
} ORB7EGG;

typedef struct {
    s32 player;
    s32 hist;
    float c;
    BOOL end;
    Vec pos;
    Vec rot;
    Vec histPos[ORB7_TAMAGO_HIST];
    Vec histRot[ORB7_TAMAGO_HIST];
    ORB7EGG egg[3];
} ORB7TAMAGO;

static OMOBJ *orb7TamagoObj;
static const Vec orb7TamagoOfs[3] = { { 0.0f, 0.0f, -50.0f }, { -50.0f, 0.0f, -100.0f }, { 50.0f, 0.0f, -100.0f } }; /* tamagoOfsTbl */

static void Orb7EggTrailPos(ORB7TAMAGO *w, ORB7EGG *e, Vec *out)
{
    Mtx m;
    Vec off;
    s32 k = w->hist - e->delay;

    while (k > ORB7_TAMAGO_HIST - 1) {
        k -= ORB7_TAMAGO_HIST;
    }
    while (k < 0) {
        k += ORB7_TAMAGO_HIST;
    }
    e->pos = w->histPos[k];
    e->rot.x = Orb7AngleSumLerp(0.1f, e->rot.x, w->histRot[k].x);
    e->rot.y = Orb7AngleSumLerp(0.1f, e->rot.y, w->histRot[k].y);
    e->rot.z = Orb7AngleSumLerp(0.1f, e->rot.z, w->histRot[k].z);
    mtxRot(m, e->rot.x, e->rot.y, e->rot.z);
    PSMTXMultVec(m, &e->ofs, &off);
    PSVECAdd(&e->pos, &off, out);
}

static void Orb7TamagoObjUpdate(OMOBJ *obj)
{
    ORB7TAMAGO *w = obj->data;
    ORB7EGG *e;
    Vec prev;
    Vec to;
    Vec d;
    float t;
    float s;
    s32 i;

    if (BoardIsKill() || w->end || orb7TamagoObj != obj) {
        if (!BoardIsKill()) {
            for (i = 0; i < 3; i++) {
                if (w->egg[i].mdl >= 0) {
                    BoardModelKill(w->egg[i].mdl);
                }
            }
        }
        if (orb7TamagoObj == obj) {
            orb7TamagoObj = NULL;
        }
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    BoardPlayerPosGet(w->player, &w->pos);
    BoardPlayerRotGet(w->player, &w->rot);
    if (++w->hist >= ORB7_TAMAGO_HIST) {
        w->hist = 0;
    }
    w->histPos[w->hist] = w->pos;
    w->histRot[w->hist] = w->rot;
    for (i = 0; i < 3; i++) {
        e = &w->egg[i];
        if (e->mdl < 0) {
            continue;
        }
        switch (e->state) {
            case 0: /* it grows (20 frames), and already follows */
                t = ++e->time / 20.0f;
                s = 0.75f * sind(90.0f * t);
                BoardModelScaleSet(e->mdl, s, s, s);
                if (t >= 1.0f) {
                    BoardModelScaleSet(e->mdl, 0.75f, 0.75f, 0.75f);
                    e->time = 0;
                    e->state++;
                }
                /* fall through */
            case 1: /* following, wobbling while it moves */
                prev = e->pos;
                Orb7EggTrailPos(w, e, &e->pos);
                BoardModelPosSetV(e->mdl, &e->pos);
                PSVECSubtract(&prev, &e->pos, &d);
                if (fabs(d.x) > 10.0 || fabs(d.y) > 10.0 || fabs(d.z) > 10.0) {
                    e->rotA = (s32)(e->rotA + (5.0f + 6.0f * Orb7Rand()));
                    e->rotB = (s32)(e->rotB + (5.0f + 6.0f * Orb7Rand()));
                }
                BoardModelRotSet(e->mdl, e->ampA * sind((float)e->rotA), 0.0f, e->ampB * sind((float)e->rotB));
                break;
            case 2: /* (MBTamagoEnableSet off) into the walker */
                t = (float)++e->time / (e->timeMax > 0 ? e->timeMax : 1);
                Orb7VecChase(&e->from, &w->pos, &e->pos, t > 1.0f ? 1.0f : t);
                BoardModelPosSetV(e->mdl, &e->pos);
                if (t >= 1.0f) {
                    BoardModelVisibilitySet(e->mdl, 0);
                }
                break;
            case 3: /* (MBTamagoEnableSet on) back out to its place */
                Orb7EggTrailPos(w, e, &to);
                t = (float)++e->time / (e->timeMax > 0 ? e->timeMax : 1);
                Orb7VecChase(&e->from, &to, &e->pos, t > 1.0f ? 1.0f : t);
                BoardModelPosSetV(e->mdl, &e->pos);
                BoardModelVisibilitySet(e->mdl, 1);
                if (t >= 1.0f) {
                    e->state++;
                }
                break;
            case 4:
                Orb7EggTrailPos(w, e, &e->pos);
                BoardModelPosSetV(e->mdl, &e->pos);
                break;
            case 10: /* its orb is handed over: it shrinks away (20 frames) */
                t = ++e->time / 20.0f;
                s = 0.75f * cosd(90.0f * (t > 1.0f ? 1.0f : t));
                BoardModelScaleSet(e->mdl, s, s, s);
                w->c += 0.2f;
                if (t >= 1.0f) {
                    BoardModelKill(e->mdl);
                    e->mdl = -1;
                }
                break;
            default:
                break;
        }
    }
}

/* MBCapsuleTamagoTeam after the crack scene: TamagoObjCreate */
void Orb7TamagoStart(s32 player)
{
    OMOBJ *obj;
    ORB7TAMAGO *w;
    s32 i;

    if (orb7TamagoObj != NULL) {
        ((ORB7TAMAGO *)orb7TamagoObj->data)->end = TRUE; /* an old one still there: it goes */
        orb7TamagoObj = NULL;
    }
    w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB7TAMAGO), HU_MEMNUM_OVL);
    if (w == NULL) {
        return;
    }
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb7TamagoObjUpdate);
    if (obj == NULL) {
        HuMemDirectFree(w);
        return;
    }
    memset(w, 0, sizeof(ORB7TAMAGO));
    w->player = player;
    BoardPlayerPosGet(player, &w->pos);
    BoardPlayerRotGet(player, &w->rot);
    for (i = 0; i < ORB7_TAMAGO_HIST; i++) {
        w->histPos[i] = w->pos;
        w->histRot[i] = w->rot;
    }
    for (i = 0; i < 3; i++) {
        w->egg[i].mdl = -1;
        w->egg[i].orb = -1;
        w->egg[i].delay = (i + 1) * 4;
        w->egg[i].ampA = 60.0f * (-0.5f + Orb7Rand());
        w->egg[i].ampB = 60.0f * (-0.5f + Orb7Rand());
        w->egg[i].ofs = orb7TamagoOfs[i];
    }
    obj->data = w;
    orb7TamagoObj = obj;
}

/* TamagoCharCreate: a new egg (up to 3) for an eaten orb */
static void Orb7TamagoCharCreate(s32 orb, s32 player)
{
    ORB7TAMAGO *w;
    ORB7EGG *e = NULL;
    s32 chr = Mp7CharNo(GWPlayer[player].character);
    s32 i;

    if (orb7TamagoObj == NULL || orb < 0 || orb >= 0x28) {
        return;
    }
    w = orb7TamagoObj->data;
    for (i = 0; i < 3; i++) {
        if (w->egg[i].mdl == -1) {
            e = &w->egg[i];
            break;
        }
    }
    if (e == NULL) {
        return;
    }
    e->mdl = Orb7ModelCreate((chr == 2 || chr == 5 || chr == 9 || chr == 10) ? 0xF0054 : 0xF0053, NULL, 0);
    if (e->mdl < 0) {
        return;
    }
    BoardModelPosSetV(e->mdl, &w->pos);
    BoardModelScaleSet(e->mdl, 0.001f, 0.001f, 0.001f);
    e->orb = orb;
    e->state = 0;
    e->time = 0;
    e->rotA = 0;
    e->rotB = 0;
    e->ampA = 60.0f * (-0.5f + Orb7Rand());
    e->ampB = 60.0f * (-0.5f + Orb7Rand());
    e->delay = (i + 1) * 4;
    e->pos = w->pos;
}

/* MBCapsuleMasuEffUpdate: where the eaten orb flies to: Yoshi's tongue (a-itemhook-body, 70 up), Birdo's
   "ske_head" (70 up), anyone else the body hook */
static void Orb7TamagoMouthGet(s32 player, s32 chr, Vec *out)
{
    static Vec ofs = { 0.0f, 70.0f, 0.0f };
    s16 id = BoardModelIDGet(BoardPlayerModelGet(player));
    HSFOBJECT *obj;
    Mtx m;
    s32 j;

    Orb7BodyPosGet(player, out);
    if (chr != 3 && chr != 10) {
        return;
    }
    if (id < 0 || Hu3DData[id].hsf == NULL) {
        return;
    }
    for (j = 0, obj = Hu3DData[id].hsf->object; j < Hu3DData[id].hsf->objectNum; j++, obj++) {
        if (obj->constData != NULL && strcmp(obj->name, MakeObjectName(chr == 3 ? "a-itemhook-body" : "ske_head")) == 0) {
            PSMTXIdentity(m);
            Hu3DModelObjMtxGet(id, chr == 3 ? "a-itemhook-body" : "ske_head", m);
            PSMTXMultVec(m, &ofs, out);
            return;
        }
    }
}

/* TamagoWalk's end on a blue / red space holding an orb: the walker eats it. Returns the orb, -1 = none */
s32 Orb7TamagoEat(s32 player, s32 space, s32 orb)
{
    s32 chr;
    s32 eatMot = -1;
    s16 tongue = -1;
    s16 orbMdl;
    s32 guard;
    s32 i;
    float t;
    Vec base;
    Vec pos;
    Vec from;
    Vec to;

    if (orb7TamagoObj == NULL || ((ORB7TAMAGO *)orb7TamagoObj->data)->player != player) {
        return -1;
    }
    /* MBCapsuleTamagoTeam: Yoshi (MP7 3) eats with capsulechar0 move 0 and the tongue 0x100001 on his
       "a-itemhook-body", Birdo (MP7 10) with move 2, everyone else with their jump (4) */
    chr = Mp7CharNo(GWPlayer[player].character);
    if (chr == 3 || chr == 10) {
        eatMot = BoardPlayerMotionCreate(player, Orb7CharDataNum(chr == 3 ? 0x100000 : 0x100002));
    }
    if (chr == 3) {
        tongue = BoardModelCreate(Orb7CharDataNum(0x100001), NULL, 0);
        if (tongue != -1) {
            BoardModelHookSet(BoardPlayerModelGet(player), "a-itemhook-body", tongue);
            BoardModelVisibilitySet(tongue, 1);
        }
    }
    Orb7FXPlay(0x451);
    BoardPlayerMotionShiftSet(player, (eatMot >= 0) ? eatMot : 4, 0.0f, 4.0f, HU3D_MOTATTR_NONE); /* TamagoTeamMotId */
    for (guard = 0; BoardModelMotionTimeGet(BoardPlayerModelGet(player)) < 10.0f && !BoardPlayerMotionEndCheck(player) && guard < 60; guard++) {
        HuPrcVSleep();
    }
    BoardSpacePosGet(0, space, &base);
    for (i = 1; i <= 10; i++) {
        pos = base;
        pos.y += 0.8f * (100.0f * sind(90.0f * (i / 10.0f)));
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    /* MBCapsuleMasuEffAdd(..., 10): the space's orb is pulled into the mouth over 10 frames */
    orbMdl = Orb7MdlCreate(orb);
    BoardSpacePosGet(0, space, &from);
    from.y += 40.0f;
    OrbMasuClear(space);
    for (i = 1; i <= 10; i++) {
        t = i / 10.0f;
        Orb7TamagoMouthGet(player, chr, &to);
        Orb7VecChase(&from, &to, &pos, t);
        if (orbMdl >= 0) {
            BoardModelPosSetV(orbMdl, &pos);
            BoardModelScaleSet(orbMdl, cosd(90.0f * t), cosd(90.0f * t), cosd(90.0f * t));
        }
        HuPrcVSleep();
    }
    if (orbMdl >= 0) {
        Orb7MdlKill(orbMdl);
    }
    for (i = 1; i <= 10; i++) {
        pos = base;
        pos.y += 0.8f * (100.0f * cosd(90.0f * (i / 10.0f)));
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    omVibrate(player, 20, 7, 3);
    for (guard = 0; !BoardPlayerMotionEndCheck(player) && guard < 120; guard++) {
        HuPrcVSleep();
    }
    if (tongue != -1) {
        BoardModelVisibilitySet(tongue, 0);
        BoardModelHookObjReset(BoardPlayerModelGet(player), "a-itemhook-body");
        BoardModelKill(tongue);
    }
    Orb7TamagoCharCreate(orb, player);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    if (eatMot >= 0) {
        HuPrcSleep(8);
        BoardPlayerMotionKill(player, eatMot);
    }
    return orb;
}

/* TamagoCapsuleGet: the next egg's orb (the egg shrinks away), -1 = none left */
s32 Orb7TamagoOrbGet(void)
{
    ORB7TAMAGO *w;
    s32 i;

    if (orb7TamagoObj == NULL) {
        return -1;
    }
    w = orb7TamagoObj->data;
    for (i = 0; i < 3; i++) {
        if (w->egg[i].mdl != -1 && w->egg[i].state != 10) {
            w->egg[i].state = 10;
            w->egg[i].time = 0;
            return w->egg[i].orb;
        }
    }
    return -1;
}

/* MBTamagoMain's end: TamagoObjKill */
void Orb7TamagoEnd(void)
{
    if (orb7TamagoObj != NULL) {
        ((ORB7TAMAGO *)orb7TamagoObj->data)->end = TRUE;
        orb7TamagoObj = NULL;
    }
}

static void Orb7BikkuriUse(s32 player)
{
    s16 playerMdl = BoardPlayerModelGet(player);
    s16 wand = Orb7ModelCreate(0x100017, NULL, 0);
    s32 reachMot;
    char *hook;
    s32 i;
    s32 guard;
    float t;
    float s;
    float r;
    Vec pos;
    Vec from;
    Vec to;

    if (wand == -1) {
        HuPrcSleep(30);
        return;
    }
    BoardPlayerPosGet(player, &pos);
    pos.y += 250.0f;
    BoardModelPosSetV(wand, &pos);
    BoardModelMotionSpeedSet(wand, 0.0f);
    BoardModelRotSet(wand, 0.0f, 0.0f, 45.0f);
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        s = sind(90.0f * t) + sind(180.0f * t);
        BoardModelScaleSet(wand, s, s, s);
        HuPrcVSleep();
    }
    hook = Orb7HandHookGet(player);
    if (Mp7CharNo(GWPlayer[player].character) != 8 && hook != NULL) {
        reachMot = Orb7PlayerMotionCreate(player, 7);
        BoardPlayerMotionShiftSet(player, reachMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        HuPrcSleep(24);
        BoardModelPosGet(wand, &from);
        for (i = 1; i <= 10; i++) {
            t = i / 10.0f;
            Orb7MdlObjPosGet(playerMdl, hook, &to);
            Orb7VecChase(&from, &to, &pos, t);
            BoardModelPosSetV(wand, &pos);
            BoardModelRotSet(wand, 0.0f, 0.0f, 45.0f * (1.0f - t));
            HuPrcVSleep();
        }
        BoardModelPosSet(wand, 0.0f, 0.0f, 0.0f);
        BoardModelRotSet(wand, 0.0f, 0.0f, 0.0f);
        BoardModelScaleSet(wand, 1.0f, 1.0f, 1.0f);
        BoardModelHookSet(playerMdl, hook, wand);
        for (guard = 0; !BoardPlayerMotionEndCheck(player) && guard < 300; guard++) {
            HuPrcVSleep();
        }
        BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        for (i = 1; i <= 10; i++) {
            s = cosd(90.0f * (i / 10.0f));
            BoardModelScaleSet(wand, s, s, s);
            HuPrcVSleep();
        }
        BoardModelVisibilitySet(wand, 0);
        BoardModelHookObjReset(playerMdl, hook);
        HuPrcSleep(4);
        BoardPlayerMotionKill(player, reachMot);
    }
    else {
        BoardModelPosGet(wand, &from);
        for (i = 1; i <= 90; i++) {
            t = i / 90.0f;
            BoardPlayerPosGet(player, &to);
            to.y += 75.0f;
            Orb7VecChase(&from, &to, &pos, t);
            r = 100.0f * sind(180.0f * t);
            pos.x += r * sind(720.0f * t);
            pos.z += r * cosd(720.0f * t);
            BoardModelPosSetV(wand, &pos);
            s = cosd(90.0f * t);
            BoardModelScaleSet(wand, s, s, s);
            HuPrcVSleep();
        }
        BoardModelVisibilitySet(wand, 0);
    }
    BoardModelKill(wand);
}

void Orb7CharUse(s32 player, s32 orb, void (*coinGive)(s32 player, s32 orb))
{
    s32 mdlNum;
    s32 i;
    s32 guard;
    s16 mdl = -1;
    ORB7EFF *glow = NULL;
    Vec pos;
    Vec p;
    GXColor c;
    float s;
    float t;
    float w;

    switch (orb) {
        case ORB_FIREBALL:
            mdlNum = 0xF0016;
            break;
        case ORB_VACUUM:
            mdlNum = 0x100016;
            break;
        case ORB_MAGIC:
            mdlNum = 0x100017;
            break;
        default:
            mdlNum = -1;
            break;
    }
    Orb7UseEffCreate(player, orb);
    for (guard = 0; Orb7UseEffModeGet(player) < 3 && guard < 900; guard++) {
        HuPrcVSleep();
    }
    if (orb == ORB_TRIPLE_SHROOM) {
        Orb7TriKinoko(player); /* MP7 MBCapsuleTriKinoko: no bonus coins */
        return;
    }
    if (orb == ORB_MAGIC) {
        Orb7BikkuriUse(player);
        return;
    }
    if (orb == ORB_VACUUM) {
        Orb7Vacuum(player); /* MP7 MBCapsuleVaccum: wheel, vacuum, coins; no bonus coins */
        return;
    }
    if (orb == ORB_FLOWER || orb == ORB_EGG || orb == ORB_VACUUM || orb == ORB_MAGIC) {
        coinGive = NULL; /* in capspecial.c only MBCapsuleSpFire calls MBCapsuleBonusCoinGive */
    }
    if (mdlNum < 0 || (mdl = Orb7ModelCreate(mdlNum, NULL, 0)) < 0) {
        if (coinGive != NULL) {
            coinGive(player, orb);
        }
        omVibrate(player, 20, 4, 4);
        HuPrcSleep(6);
        return;
    }
    glow = Orb7GlowEffCreate2();
    Orb7GlowEffBlendModeSet(glow, 1);
    BoardModelLayerSet(mdl, 5);
    BoardPlayerPosGet(player, &pos);
    pos.y += 250.0f;
    BoardModelPosSetV(mdl, &pos);
    for (i = 0; i < 30; i++) {
        s = 1.0f + sind(180.0f * (i / 30.0f));
        BoardModelScaleSet(mdl, s, s, s);
        HuPrcVSleep();
    }
    BoardModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    if (coinGive != NULL) {
        coinGive(player, orb); /* MP7 gives them in a child process while the item bobs; MP4's give blocks */
    }
    for (i = 0; i < 60; i++) {
        BoardPlayerPosGet(player, &pos);
        pos.y += 250.0f + 0.1f * (100.0f * sind(360.0f * (i / 60.0f)));
        BoardModelPosSetV(mdl, &pos);
        HuPrcVSleep();
    }
    BoardModelPosGet(mdl, &p);
    for (i = 1; i <= 10; i++) {
        BoardPlayerPosGet(player, &pos);
        p.y += (i / 10.0f) * ((250.0f + pos.y) - p.y);
        p.x = pos.x;
        p.z = pos.z;
        BoardModelPosSetV(mdl, &p);
        HuPrcVSleep();
    }
    Orb7FXPlay(0x441);
    for (i = 0; i < 90; i++) {
        t = 1.0f - (i / 90.0f);
        w = sind(180.0f * (t * t));
        BoardPlayerPosGet(player, &p);
        p.x += 1.5f * (100.0f * (w * cosd(2.0f * (360.0f * t))));
        p.z += 1.5f * (100.0f * (w * sind(2.0f * (360.0f * t))));
        p.y += 50.0f + 200.0f * (t * t);
        BoardModelPosSetV(mdl, &p);
        BoardModelScaleSet(mdl, t, t, t);
        if ((i & 1) == 0) {
            Vec v = { 0.0f, 0.0f, 0.0f };

            Orb7EffColorSet(&c, BoardRandMod(0x8000));
            Orb7GlowEffAdd(glow, &p, &v, 20, &c, 60.0f * t + 20.0f, 0.0f, 0.0f);
        }
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(mdl, 0);
    omVibrate(player, 20, 4, 4);
    HuPrcSleep(6);
    for (guard = 0; Orb7GlowEffDispGet(glow) > 0 && guard < 120; guard++) {
        HuPrcVSleep();
    }
    Orb7GlowEffKill(glow);
    BoardModelKill(mdl);
}

/* ---- board orbs: Lakitu (MP7 w04Dll fn_1_20798) and Bandit (w05dll fn_1_1E3B8) ------------------
 * MP7 registers them per board (MBCapsuleFuncSet). Here the board REL registers one function with
 * OrbBoardOrbHookSet (orbuse.c); main.dol plays the generic part (crack scene, Lakitu in a puff of
 * smoke) and the board plays the part on its own props. */

static const s32 orb7JugemMot[5] = { 0x10000B, 0x10000C, 0x10000D, 0x10000E, 0x10000F };

/* the smoke puff Lakitu appears in (both 60-frame loops of fn_1_20798), growTo: Lakitu scales in */
static void Orb7JugemSmoke(ORB7EFF *eff, Vec *at, s16 jugem, s32 second)
{
    Vec pos;
    Vec vel;
    GXColor c;
    float t;
    float ang;
    float rad;
    float spd;
    float g;
    s32 i;

    for (i = 0; i < 60; i++) {
        t = i / 60.0f;
        ang = 360.0f * Orb7EffRand();
        rad = 0.75f * (100.0f * (0.5f * Orb7EffRand()));
        if (!second) {
            rad *= t;
        }
        pos.x = at->x + rad * cosd(ang);
        pos.y = 50.0f + (at->y + rad * sind(ang));
        pos.z = 50.0f + at->z;
        spd = t * (100.0f * (0.0025f + 0.02f * Orb7EffRand()));
        vel.x = spd * cosd(ang);
        vel.y = spd * sind(ang);
        vel.z = 0.0f;
        g = 32.0f + 32.0f * Orb7EffRand();
        c.r = c.g = c.b = g;
        c.a = 128.0f + 63.0f * Orb7EffRand();
        Orb7ExplodeEffAdd(eff, &pos, &vel, &c, (second ? 1.0f : t) * (100.0f * (1.0f + 0.5f * Orb7EffRand())),
            0.5f * (-0.5f + Orb7EffRand()), 0.33f + 0.66f * Orb7EffRand());
        if (second && jugem != -1) {
            float s = sind(90.0f * t);

            BoardModelVisibilitySet(jugem, 1);
            BoardModelScaleSet(jugem, s, s, s);
        }
        HuPrcVSleep();
    }
}

/* Lakitu flies 700 up from where he is (60 frames, 1 - cos easing) */
static void Orb7JugemFlyUp(s16 jugem)
{
    Vec from;
    Vec pos;
    s32 i;

    BoardModelPosGet(jugem, &from);
    for (i = 1; i <= 60; i++) {
        pos = from;
        pos.y += 700.0f * (1.0f - cosd(90.0f * (i / 60.0f)));
        BoardModelPosSetV(jugem, &pos);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(jugem, 0);
}

/* TRUE = used. hook(player, orb, 0, -1) = the chest Lakitu goes for (-1 none);
   hook(player, orb, 1 + chest, lakitu) = the board's part (Lakitu hidden, 700 above the player) */
BOOL Orb7Jugem(s32 player, s32 (*hook)(s32 player, s32 orb, s32 step, s16 mdl))
{
    ORB7EFF *eff;
    s16 jugem;
    Vec pos;
    s32 chest;
    s32 guard;

    BoardPlayerPosGet(player, &pos);
    pos.y += 250.0f;
    eff = Orb7ExplodeEffCreate();
    jugem = Orb7ModelCreate(0x10000A, orb7JugemMot, 5);
    if (jugem != -1) {
        BoardModelMotionStart(jugem, 1, HU3D_MOTATTR_LOOP);
        BoardModelPosSetV(jugem, &pos);
        BoardModelVisibilitySet(jugem, 0);
    }
    Orb7UseEffCreate(player, ORB_LAKITU);
    for (guard = 0; Orb7UseEffModeGet(player) < 3 && guard < 900; guard++) {
        HuPrcVSleep();
    }
    Orb7FXPlay(0x342);
    Orb7JugemSmoke(eff, &pos, -1, 0);
    Orb7JugemSmoke(eff, &pos, jugem, 1);
    if (jugem != -1) {
        BoardModelScaleSet(jugem, 1.0f, 1.0f, 1.0f);
    }
    Orb7FXPlay(0x343);
    Orb7SayIns("I'm off to get a \x1E\x05treasure chest\x1E\x08.\nI hope \x1E\x05Koopa Kid\x1E\x08 can't see me.\nOooo... I'm so nervous...", -1, -1); /* 0x160076 */
    chest = (hook != NULL) ? hook(player, ORB_LAKITU, 0, -1) : -1;
    if (chest < 0) {
        Orb7FXPlay(0x344);
        Orb7SayIns("Wait a minute... Hey, there are\nno \x1E\x05" "chests\x1E\x08 to take!\nTry again later!", -1, -1); /* 0x160079 */
        Orb7PlayerLosePlay(player);
    }
    if (jugem != -1) {
        Orb7JugemFlyUp(jugem);
    }
    if (chest >= 0 && jugem != -1) {
        hook(player, ORB_LAKITU, 1 + chest, jugem);
    }
    for (guard = 0; Orb7ExplodeEffAnimGet(eff) > 0 && guard < 900; guard++) {
        HuPrcVSleep();
    }
    Orb7ExplodeEffKill(eff);
    if (jugem != -1) {
        BoardModelKill(jugem);
    }
    BoardPlayerIdleSet(player);
    return TRUE;
}

/* ---- Orb Space pickup (MP7 capselect.c MBCapsulePlayerTake) --------------------------------------
   The orb pops up 250 above the walker (15 frames), waits 15, then spirals down into them while it
   shrinks (33 frames, sound 0x441). */
void Orb7CapsulePlayerTake(s32 player, s32 orb)
{
    s16 mdl = Orb7MdlCreate(orb);
    Vec base;
    Vec pos;
    float t;
    float c;
    float s;
    float h;
    s32 i;

    if (mdl < 0) {
        return;
    }
    BoardModelLayerSet(mdl, 4);
    BoardPlayerPosGet(player, &base);
    base.y += 250.0f;
    BoardModelPosSetV(mdl, &base);
    for (i = 0; i < 15; i++) {
        t = i / 15.0f;
        BoardModelScaleSet(mdl, t, t, t);
        HuPrcVSleep();
    }
    BoardModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    HuPrcSleep(15);
    Orb7FXPlay(0x441);
    for (i = 0; i < 33; i++) {
        t = i / 33.0f;
        c = cosd(90.0f * t);
        s = sind(90.0f * t);
        h = sind(180.0f * t);
        pos.x = base.x + 200.0f * (sind(270.0f * s) * h);
        pos.y = base.y - 150.0f * s;
        pos.z = base.z + 200.0f * (cosd(270.0f * s) * h);
        BoardModelPosSetV(mdl, &pos);
        BoardModelScaleSet(mdl, c, c, c);
        HuPrcVSleep();
    }
    Orb7MdlKill(mdl);
}

/* ---- Koopa Kid orb from an Orb Space (MP7 capselect.c MasuCapsuleMinikoopaEvent) ------------------
   Koopa Kid comes down on his cloud (capsulechar4 1, cloud capsulechar2 0x18), says 0x1B003E/3F, the
   orb flies up into his right hand, he turns to a free red or blue space and throws it (move 4, sound
   0x454); the screen dissolves to that space where it lands and cracks open as a Koopa Kid Space,
   back to the walker, 0x1B0040, and he flies off. Moves: 1 idle, 2 talk B, 3 talk A, 4 throw. */
static const s32 orb7MiniKoopaMot[4] = { 0x140002, 0x140010, 0x140018, 0x140019 };

void Orb7MiniKoopaOrb(s32 player)
{
    s32 target = OrbKoopaKidSpacePick();
    s16 kk;
    s16 cloud;
    s16 orbMdl;
    Vec me;
    Vec at;
    Vec top;
    Vec pos;
    Vec hand;
    Vec from;
    Vec tpos;
    Vec offset;
    float t;
    float ang;
    float r;
    float a;
    float sc;
    float max;
    s32 guard;
    s32 i;

    BoardPlayerPosGet(player, &me);
    kk = Orb7ModelCreate(0x140001, orb7MiniKoopaMot, 4);
    cloud = Orb7ModelCreate(0x120018, NULL, 0);
    if (kk < 0) {
        if (target > 0) {
            OrbMasuSet(target, ORB_KOOPA_KID, 0);
        }
        return;
    }
    BoardModelMotionStart(kk, 1, HU3D_MOTATTR_LOOP);
    if (cloud >= 0) {
        BoardModelMotionStart(cloud, 0, HU3D_MOTATTR_LOOP);
    }
#ifdef KOOPA_KID_COLOR_MAX
    KoopaKidColorModelSet(kk, KoopaKidColorRandom()); /* Kyle 12-11: never the Koopa Kid player's colour */
#endif
    /* down from 1000 above to 200 over and 100 behind the walker (60 frames) */
    at = me;
    at.y += 200.0f;
    at.z -= 100.0f;
    top = at;
    top.y += 1000.0f;
    for (i = 1; i < 60; i++) {
        Orb7VecChase(&top, &at, &pos, sind(90.0f * (i / 60.0f)));
        BoardModelPosSetV(kk, &pos);
        if (cloud >= 0) {
            BoardModelPosSetV(cloud, &pos);
        }
        HuPrcVSleep();
    }
    BoardModelPosSetV(kk, &at);
    if (cloud >= 0) {
        BoardModelPosSetV(cloud, &at);
    }
    ang = 0.0f;
    if (target > 0) {
        BoardSpacePosGet(0, target, &tpos);
        ang = atan2d(tpos.x - at.x, tpos.z - at.z);
    }
    Orb7FXPlay(0x35F);
    BoardModelMotionShiftSet(kk, 3, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    Orb7SayIns("Gwa ha ha! Saaay.........nice going!\nYou won the \x1E\x05Koopa Kid Orb\x1E\x08!", -1, -1); /* 0x1B003E */
    for (guard = 0; guard < 300 && (BoardModelMotionShiftIDGet(kk) != -1 || !BoardModelMotionEndCheck(kk)); guard++) {
        HuPrcVSleep();
    }
    Orb7FXPlay(0x35D);
    Orb7SayIns("Let me get this for you...\nNo, no......... No need to thank me!", -1, -1); /* 0x1B003F */
    BoardModelMotionShiftSet(kk, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    /* the orb rises from the walker and spirals into his right hand (60 frames) */
    from = me;
    from.y += 50.0f;
    orbMdl = Orb7MdlCreate(ORB_KOOPA_KID);
    for (i = 1; i < 60 && orbMdl >= 0; i++) {
        t = i / 60.0f;
        Orb7MdlObjPosGet(kk, "a-itemhook-r", &hand);
        sc = 0.25f * sind(90.0f * t) + sind(180.0f * t);
        r = 200.0f * sind(180.0f * t);
        a = -360.0f * t;
        Orb7VecChase(&from, &hand, &pos, sind(90.0f * t));
        pos.x += r * sind(a);
        pos.z += r * cosd(a);
        pos.y += 100.0f * sind(180.0f * t);
        BoardModelPosSetV(orbMdl, &pos);
        BoardModelScaleSet(orbMdl, sc, sc, sc);
        HuPrcVSleep();
    }
    if (orbMdl >= 0) {
        BoardModelPosSet(orbMdl, 0.0f, 0.0f, 0.0f);
        BoardModelHookSet(kk, "a-itemhook-r", orbMdl);
    }
    /* turns to the target (18 frames) and throws */
    for (i = 1; i < 18; i++) {
        BoardModelRotSet(kk, 0.0f, Orb7AngleSumLerp(sind(90.0f * (i / 18.0f)), 0.0f, ang), 0.0f);
        HuPrcVSleep();
    }
    BoardModelRotSet(kk, 0.0f, ang, 0.0f);
    BoardModelMotionShiftSet(kk, 4, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    Orb7FXPlay(0x454);
    for (guard = 0; guard < 60 && BoardModelMotionShiftIDGet(kk) != -1; guard++) {
        HuPrcVSleep();
    }
    max = BoardModelMotionMaxTimeGet(kk);
    for (guard = 0; guard < 300 && BoardModelMotionTimeGet(kk) <= 0.35f * max; guard++) {
        HuPrcVSleep();
    }
    if (orbMdl >= 0) {
        BoardModelHookObjReset(kk, "a-itemhook-r");
        Orb7MdlObjPosGet(kk, "a-itemhook-r", &hand);
        /* up and out of sight before the dissolve (MBCapsuleLaunchTimeCreate, 0.3) */
        for (i = 1; i <= 15; i++) {
            pos = hand;
            pos.x += (i / 15.0f) * 150.0f * sind(ang);
            pos.z += (i / 15.0f) * 150.0f * cosd(ang);
            pos.y += 600.0f * (i / 15.0f);
            BoardModelPosSetV(orbMdl, &pos);
            HuPrcVSleep();
        }
        Orb7MdlKill(orbMdl);
    }
    BoardModelMotionShiftSet(kk, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    if (target > 0) {
        Orb7WipeOut();
        offset.x = 0.0f;
        offset.y = 100.0f;
        offset.z = 0.0f;
        Orb7CameraMasuViewSet(target, &offset, 1);
        BoardCameraMotionWait();
        Orb7WipeIn();
        Orb7FXPlay(0x30D);
        Orb7ThrowMasuSet(target, ORB_KOOPA_KID);
        Orb7ThrowMasuExec(target, ORB_KOOPA_KID, 0, FALSE);
        Orb7ThrowMasuWait(TRUE);
        Orb7WipeOut();
        Orb7CameraMasuViewEnd();
        Orb7CameraPlayerSnap(player);
        BoardModelRotSet(kk, 0.0f, 0.0f, 0.0f);
        Orb7WipeIn();
    } else {
        BoardModelRotSet(kk, 0.0f, 0.0f, 0.0f);
    }
    Orb7FXPlay(0x35F);
    BoardModelMotionShiftSet(kk, 2, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    Orb7SayIns("Now I have yet another chance\nto ruin your life... I'll see ya on\na \x1E\x05Koopa Kid Space\x1E\x08 next!", -1, -1); /* 0x1B0040 */
    for (guard = 0; guard < 300 && (BoardModelMotionShiftIDGet(kk) != -1 || !BoardModelMotionEndCheck(kk)); guard++) {
        HuPrcVSleep();
    }
    BoardModelMotionShiftSet(kk, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 1; i < 60; i++) {
        Orb7VecChase(&top, &at, &pos, cosd(90.0f * (i / 60.0f)));
        BoardModelPosSetV(kk, &pos);
        if (cloud >= 0) {
            BoardModelPosSetV(cloud, &pos);
        }
        HuPrcVSleep();
    }
    BoardModelKill(kk);
    if (cloud >= 0) {
        BoardModelKill(cloud);
    }
}

/* ---- for Pangoro's Circle Throw (orbuse.c OrbCircleThrow, Kyle 2026-12-14) ---- */
s32 Orb7ThrowSpaceGet(s32 owner, s32 exclude)
{
    return Orb7PlaceSpaceGet(owner, exclude); /* MBCapsulePlayerPlace: red/blue spaces first, as Tweester */
}

void Orb7WipeSet(BOOL out)
{
    if (out) {
        Orb7WipeOut();
    }
    else {
        Orb7WipeIn();
    }
}

void Orb7CameraSnapTo(s32 player)
{
    Orb7CameraPlayerSnap(player);
}

/* v17z427: the board is made anew after every minigame, and its models, objects and HU_MEMNUM_OVL memory are
   gone by then. Forget all of them here: a border or picked orb number left from the old board is most likely
   another model's number on the new one, so the first throw hooked that model onto the orb and then killed it.
   Runs before the new board has made anything (OrbBoardDataOpen -> OrbMasuDispReset). */
void Orb7BoardReset(void)
{
    s32 i;

    for (i = 0; i < ORB7_EFF_SLOTS; i++) {
        orb7GlowObj[i] = NULL;
        orb6ElecObj[i] = NULL;
        orb7StarObj[i] = NULL;
        orb7ShootObj[i] = NULL;
        orb7RingObj[i] = NULL;
        orb7CoinObj[i] = NULL;
        orb7ExplodeObj[i] = NULL;
        orb6BoostObj[i] = NULL;
        orb7FireObj[i] = NULL;
    }
    for (i = 0; i < 6; i++) {
        orb7BorderMdl[i] = -1;
    }
    orb7BorderInit = FALSE; /* Orb7MdlCreate empties orb7BorderUser */
    for (i = 0; i < 4; i++) {
        Orb7SelResultReset(i);
        orb7UseProc[i] = NULL;
        orb7UseResult[i] = -1;
        orb6ShrinkProc[i] = NULL;
        orb7Metal[i] = NULL;
        orb7MetalObj[i] = NULL;
        orb7BiriQLook[i] = NULL;
        orb7BiriQLookObj[i] = NULL;
        orb7Ghost[i] = NULL;
        orb7VacuumSuck[i] = NULL;
    }
    orb7UseMp6Next = 0;
    orb7SelMdlWas = 0;
    orb7SelExtra = -1;
    orb7SelExtraSlot = -1;
    orb7ThrowProc = NULL;
    orb7ThrowGlow = orb7ThrowRing = orb7ThrowStar = NULL;
    orb7ThrowShoot = orb7ThrowCoin = orb7ThrowBurst = NULL;
    orb7HammerGlow = orb7HammerRing = NULL;
    orb7BikkuriGlow = NULL;
    orb7TriKinokoGlow = NULL;
    orb7PosTbl = NULL;
    orb7PosHelpWin = -1;
    orb6PosWin = -1;
    orb6PosHelpWin = -1;
    orb7CamMasuMdl = -1;
    orb7CrackObj = NULL;
    orb7TrailObj = NULL;
    orb7GuideObj = NULL;
    orb7SelectObj = NULL;
    orb6MasuOkObj = NULL;
    orb6HiliteObj = NULL;
    orb7HammerObj = NULL;
    orb7KamecBagObj = NULL;
    orb7SnowObj = NULL;
    orb7LoseObj = NULL;
    orb7TeresaWork = NULL;
    orb7PlayerMotObj = NULL;
    orb7SpFireRingObj = NULL;
    orb7GhostFb = NULL;
    orb7GhostAnim = NULL;
    orb7GhostObj = NULL;
    orb7FlowerObj = NULL;
    orb7VacuumEffObj = NULL;
    orb7VacuumCoin = NULL;
    orb7VacuumCoinObj = NULL;
    orb7VacuumHandObj = NULL;
    orb7VacuumWind = NULL;
    orb7VacuumWindObj = NULL;
    orb7TamagoObj = NULL;
}
