/* MP7 port (SHARED), v17z191: Mario Party 7's particle models.
 *
 * MP7's particle element is 0x48 bytes, MP4's HU3DPARTICLEDATA is 0x44: MP7 has a separate Y
 * scale at 0x30, so zRot, pos and color sit 4 bytes later. Translated MP7 particle hooks walk
 * particleP->data with the 0x48 stride, so a particle made by MP4's Hu3DParticleCreate was
 * overrun by 4 bytes per particle (Fun Run: model heap block broken, freeze). mp7recomp.h maps
 * Hu3DParticleCreate / ScaleSet / ZRotSet / ColSet / TPLvlSet to these, which use MP7's layout
 * and draw it the way MP7's particleFunc does (0x8003413C-0x800354BC in MP7's main.dol). The
 * HU3DPARTICLE header is the same in both games, so MP4's BlendModeSet, HookSet, AttrSet,
 * AttrReset, CntSet and AnimModeSet still work on these. */
#define MP7_NO_REDIRECT
#include "game/hu3d.h"
#include "game/init.h"
#include "game/memory.h"
#include "game/sprite.h"
#include "game/frand.h"
#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXVert.h"

typedef struct Mp7ParticleData_s {
    /* 0x00 */ s16 time;
    /* 0x02 */ s16 parManId;
    /* 0x04 */ s16 unk04; /* bit 0x4: scale X/Y separately, then rotate by zRot */
    /* 0x06 */ s16 cameraBit;
    /* 0x08 */ HuVecF vel;
    /* 0x14 */ HuVecF accel;
    /* 0x20 */ float speedDecay;
    /* 0x24 */ float colorIdx;
    /* 0x28 */ float scaleBase;
    /* 0x2C */ float scale;
    /* 0x30 */ float scaleY;
    /* 0x34 */ float zRot;
    /* 0x38 */ HuVecF pos;
    /* 0x44 */ GXColor color;
} MP7PARTICLEDATA; /* size 0x48 */

#define MP7PARTICLE_DATA(p) ((MP7PARTICLEDATA *)(p)->data)

SHARED_SYM extern u32 GlobalCounter;
SHARED_SYM extern s32 shadowModelDrawF;
SHARED_SYM extern s16 Hu3DCameraBit;
SHARED_SYM extern s16 Hu3DPauseF;
s16 HmfInverseMtxF3X3(Mtx src, Mtx dst);
void mtxTransCat(Mtx mtx, float x, float y, float z);

static Vec mp7BasePos[] = {
    { -0.5f, 0.5f, 0.0f },
    { 0.5f, 0.5f, 0.0f },
    { 0.5f, -0.5f, 0.0f },
    { -0.5f, -0.5f, 0.0f }
};

static float mp7BaseST[] = {
    0.0f, 0.0f, 1.0f, 0.0f,
    1.0f, 1.0f, 0.0f, 1.0f
};

static void Mp7ParticleFunc(HU3DMODEL *modelP, Mtx mtx);

HU3DMODELID Mp7ParticleCreate(ANIMDATA *anim, s16 maxCnt)
{
    HU3DMODEL *modelP;
    HU3DPARTICLE *particleP;
    MP7PARTICLEDATA *dataP;
    Vec *vtxBuf;
    void *dlBuf;
    HU3DMODELID modelId;
    s16 i;

    if (anim == NULL || maxCnt <= 0) {
        return HU3D_MODELID_NONE;
    }
    modelId = Hu3DHookFuncCreate(Mp7ParticleFunc);
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return HU3D_MODELID_NONE;
    }
    modelP = &Hu3DData[modelId];
    Hu3DModelAttrSet(modelId, HU3D_ATTR_PARTICLE_KILL);
    particleP = HuMemDirectMallocNum(HEAP_MODEL, sizeof(HU3DPARTICLE), modelP->mallocNo);
    if (particleP == NULL) {
        Hu3DModelKill(modelId);
        return HU3D_MODELID_NONE;
    }
    dataP = HuMemDirectMallocNum(HEAP_MODEL, maxCnt * sizeof(MP7PARTICLEDATA), modelP->mallocNo);
    vtxBuf = HuMemDirectMallocNum(HEAP_MODEL, maxCnt * sizeof(Vec) * 4, modelP->mallocNo);
    dlBuf = HuMemDirectMallocNum(HEAP_MODEL, maxCnt * 0x60 + 0x80, modelP->mallocNo);
    if (dataP == NULL || vtxBuf == NULL || dlBuf == NULL) {
        if (dlBuf != NULL) {
            HuMemDirectFree(dlBuf);
        }
        if (vtxBuf != NULL) {
            HuMemDirectFree(vtxBuf);
        }
        if (dataP != NULL) {
            HuMemDirectFree(dataP);
        }
        HuMemDirectFree(particleP);
        modelP->hookData = NULL;
        Hu3DModelKill(modelId);
        return HU3D_MODELID_NONE;
    }
    modelP->hookData = particleP;
    particleP->anim = anim;
    anim->useNum++;
    particleP->maxCnt = maxCnt;
    particleP->blendMode = HU3D_PARTICLE_BLEND_NORMAL;
    particleP->hook = NULL;
    particleP->count = 0;
    particleP->attr = HU3D_PARTICLE_ATTR_NONE;
    particleP->prevCount = 0;
    particleP->dataCnt = particleP->emitCnt = 0;
    particleP->data = (HU3DPARTICLEDATA *)dataP;
    particleP->prevCounter = -1;
    for (i = 0; i < maxCnt; i++, dataP++) {
        dataP->scale = 0.0f;
        dataP->scaleY = 0.0f;
        dataP->unk04 = 0;
        dataP->cameraBit = HU3D_CAM_ALL;
        dataP->zRot = 0.0f;
        dataP->pos.x = ((s32)(frand() & 0x7F) - 64) * 20;
        dataP->pos.y = ((s32)(frand() & 0x7F) - 64) * 30;
        dataP->pos.z = ((s32)(frand() & 0x7F) - 64) * 20;
        dataP->color.r = dataP->color.g = dataP->color.b = dataP->color.a = 0xFF;
    }
    particleP->vtxBuf = vtxBuf;
    for (i = 0; i < maxCnt * 4; i++, vtxBuf++) {
        vtxBuf->x = vtxBuf->y = vtxBuf->z = 0.0f;
    }
    particleP->dlBuf = dlBuf;
    DCInvalidateRange(dlBuf, maxCnt * 0x60 + 0x80);
    GXBeginDisplayList(dlBuf, 0x20000);
    GXBegin(GX_QUADS, GX_VTXFMT0, maxCnt * 4);
    for (i = 0; i < maxCnt; i++) {
        GXPosition1x16(i * 4);
        GXColor1x16(i);
        GXTexCoord1x16(0);
        GXPosition1x16(i * 4 + 1);
        GXColor1x16(i);
        GXTexCoord1x16(1);
        GXPosition1x16(i * 4 + 2);
        GXColor1x16(i);
        GXTexCoord1x16(2);
        GXPosition1x16(i * 4 + 3);
        GXColor1x16(i);
        GXTexCoord1x16(3);
    }
    particleP->dlSize = GXEndDisplayList();
    return modelId;
}

void Mp7ParticleScaleSet(HU3DMODELID modelId, float scale)
{
    HU3DPARTICLE *particleP;
    MP7PARTICLEDATA *dataP;
    s16 i;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return;
    }
    particleP = Hu3DData[modelId].hookData;
    if (particleP == NULL || particleP->data == NULL) {
        return;
    }
    dataP = MP7PARTICLE_DATA(particleP);
    for (i = 0; i < particleP->maxCnt; i++, dataP++) {
        dataP->scale = scale;
    }
}

void Mp7ParticleZRotSet(HU3DMODELID modelId, float zRot)
{
    HU3DPARTICLE *particleP;
    MP7PARTICLEDATA *dataP;
    s16 i;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return;
    }
    particleP = Hu3DData[modelId].hookData;
    if (particleP == NULL || particleP->data == NULL) {
        return;
    }
    dataP = MP7PARTICLE_DATA(particleP);
    for (i = 0; i < particleP->maxCnt; i++, dataP++) {
        dataP->zRot = zRot;
    }
}

void Mp7ParticleColSet(HU3DMODELID modelId, u8 r, u8 g, u8 b)
{
    HU3DPARTICLE *particleP;
    MP7PARTICLEDATA *dataP;
    s16 i;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return;
    }
    particleP = Hu3DData[modelId].hookData;
    if (particleP == NULL || particleP->data == NULL) {
        return;
    }
    dataP = MP7PARTICLE_DATA(particleP);
    for (i = 0; i < particleP->maxCnt; i++, dataP++) {
        dataP->color.r = r;
        dataP->color.g = g;
        dataP->color.b = b;
    }
}

void Mp7ParticleTPLvlSet(HU3DMODELID modelId, float tpLvl)
{
    HU3DPARTICLE *particleP;
    MP7PARTICLEDATA *dataP;
    u8 alpha;
    s16 i;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return;
    }
    particleP = Hu3DData[modelId].hookData;
    if (particleP == NULL || particleP->data == NULL) {
        return;
    }
    if (tpLvl < 0.0f) {
        tpLvl = 0.0f;
    }
    else if (tpLvl > 1.0f) {
        tpLvl = 1.0f;
    }
    alpha = (u8)(tpLvl * 255.0f);
    dataP = MP7PARTICLE_DATA(particleP);
    for (i = 0; i < particleP->maxCnt; i++, dataP++) {
        dataP->color.a = alpha;
    }
}

static void Mp7ParticleFunc(HU3DMODEL *modelP, Mtx mtx)
{
    HU3DPARTICLE *particleP;
    MP7PARTICLEDATA *dataP;
    ANIMDATA *anim;
    ANIMBANK *animBank;
    ANIMFRAME *animFrame;
    ANIMPAT *animPat;
    ANIMLAYER *animLayer;
    ANIMBMP *animBmp;
    HuVecF *vtxBuf;
    Mtx mtxInv;
    Mtx mtxPos;
    Mtx mtxRot;
    HuVecF scaleVtx[4];
    HuVecF finalVtx[4];
    HuVecF initVtx[4];
    ROMtx basePosMtx;
    float scale;
    float x;
    float y;
    s16 bmpFmt;
    s16 dispF;
    s32 i;
    s32 j;

    particleP = modelP->hookData;
    if (particleP == NULL || particleP->anim == NULL || particleP->data == NULL || particleP->vtxBuf == NULL) {
        return;
    }
    anim = particleP->anim;
    if (HmfInverseMtxF3X3(mtx, mtxInv) == 0) {
        MTXIdentity(mtxInv);
    }
    PSMTXReorder(mtxInv, basePosMtx);
    if ((Hu3DPauseF == 0 || (modelP->attr & HU3D_ATTR_NOPAUSE)) && particleP->hook && particleP->prevCounter != GlobalCounter) {
        HU3DPARTICLEHOOK hook = particleP->hook;
        hook(modelP, particleP, mtx);
    }
    dataP = MP7PARTICLE_DATA(particleP);
    vtxBuf = particleP->vtxBuf;
    PSMTXROMultVecArray(basePosMtx, &mp7BasePos[0], initVtx, 4);
    for (i = 0, dispF = FALSE; i < particleP->maxCnt; i++, dataP++) {
        if (dataP->scale && (dataP->cameraBit & Hu3DCameraBit)) {
            if (dataP->unk04 & 4) {
                /* MP7: separate X and Y scale, then the Z rotation */
                for (j = 0; j < 4; j++) {
                    scaleVtx[j].x = mp7BasePos[j].x * dataP->scale;
                    scaleVtx[j].y = mp7BasePos[j].y * dataP->scaleY;
                    scaleVtx[j].z = mp7BasePos[j].z;
                }
                MTXRotRad(mtxRot, 'Z', dataP->zRot);
                MTXConcat(mtxInv, mtxRot, mtxPos);
                MTXMultVecArray(mtxPos, scaleVtx, finalVtx, 4);
                for (j = 0; j < 4; j++) {
                    VECAdd(&finalVtx[j], &dataP->pos, vtxBuf++);
                }
            } else if (!dataP->zRot) {
                scale = dataP->scale;
                for (j = 0; j < 4; j++, vtxBuf++) {
                    vtxBuf->x = initVtx[j].x * scale + dataP->pos.x;
                    vtxBuf->y = initVtx[j].y * scale + dataP->pos.y;
                    vtxBuf->z = initVtx[j].z * scale + dataP->pos.z;
                }
            } else {
                for (j = 0; j < 4; j++) {
                    VECScale(&mp7BasePos[j], &scaleVtx[j], dataP->scale);
                }
                MTXRotRad(mtxRot, 'Z', dataP->zRot);
                MTXConcat(mtxInv, mtxRot, mtxPos);
                MTXMultVecArray(mtxPos, scaleVtx, finalVtx, 4);
                for (j = 0; j < 4; j++) {
                    VECAdd(&finalVtx[j], &dataP->pos, vtxBuf++);
                }
            }
            dispF = TRUE;
        } else {
            for (j = 0; j < 4; j++, vtxBuf++) {
                vtxBuf->x = vtxBuf->y = vtxBuf->z = 0.0f;
            }
        }
    }
    if (dispF) {
        DCFlushRangeNoSync(particleP->vtxBuf, particleP->maxCnt * sizeof(Vec) * 4);
        GXLoadPosMtxImm(mtx, 0);
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        if (shadowModelDrawF != 0) {
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ONE, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
            GXSetZMode(0, GX_LEQUAL, 0);
        } else {
            bmpFmt = (particleP->anim->bmp->dataFmt & 0xF);
            if (bmpFmt == 7 || bmpFmt == 8) {
                GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_ZERO);
            } else {
                GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
            }
            if (modelP->attr & HU3D_ATTR_ZWRITE_OFF) {
                GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
            } else {
                GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
            }
        }
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        if (particleP->attr & HU3D_PARTICLE_ATTR_ANIMON) {
            animBank = &anim->bank[particleP->animBank];
            animFrame = &animBank->frame[particleP->animNo];
            animPat = &anim->pat[animFrame->pat];
            HuSprTexLoad(particleP->anim, animPat->layer->bmpNo, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
            if (Hu3DPauseF == FALSE || (modelP->attr & HU3D_ATTR_NOPAUSE)) {
                for (i = 0; i < (s32)particleP->animSpeed * minimumVcount; i++) {
                    particleP->animTime += 1.0f;
                    if (particleP->animTime >= animFrame->time) {
                        particleP->animNo++;
                        particleP->animTime -= animFrame->time;
                        if (particleP->animNo >= animBank->timeNum || animFrame[1].time == -1) {
                            particleP->animNo = 0;
                        }
                    }
                    animFrame = &animBank->frame[particleP->animNo];
                }
                particleP->animTime += particleP->animSpeed * minimumVcount - i;
                if (particleP->animTime >= animFrame->time) {
                    particleP->animNo++;
                    particleP->animTime -= animFrame->time;
                    if (particleP->animNo >= animBank->timeNum || animFrame[1].time == -1) {
                        particleP->animNo = 0;
                    }
                }
            }
            animLayer = animPat->layer;
            animBmp = &anim->bmp[animLayer->bmpNo];
            if (animBmp->sizeX > 0 && animBmp->sizeY > 0) {
                x = (float)animLayer->sizeX / animBmp->sizeX;
                y = (float)animLayer->sizeY / animBmp->sizeY;
                MTXScale(mtxInv, x, y, 1.0f);
                x = (float)animLayer->startX / animBmp->sizeX;
                y = (float)animLayer->startY / animBmp->sizeY;
                mtxTransCat(mtxInv, x, y, 0.0f);
            } else {
                MTXIdentity(mtxInv);
            }
            GXLoadTexMtxImm(mtxInv, GX_TEXMTX0, GX_MTX2x4);
            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
        } else {
            HuSprTexLoad(particleP->anim, 0, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
        }
        GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
        GXSetZCompLoc(0);
        switch (particleP->blendMode) {
            case 0:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
                break;
            case 1:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
                break;
            case 2:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVDSTCLR, GX_LO_NOOP);
                break;
        }
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_RGBA6, 0);
        GXSetArray(GX_VA_POS, particleP->vtxBuf, 4 * particleP->maxCnt * sizeof(HuVecF), sizeof(HuVecF), true);
        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetArray(GX_VA_CLR0, &MP7PARTICLE_DATA(particleP)->color, particleP->maxCnt * sizeof(MP7PARTICLEDATA), sizeof(MP7PARTICLEDATA), true);
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_RGBA6, 0);
        GXSetArray(GX_VA_TEX0, mp7BaseST, sizeof(mp7BaseST), sizeof(HuVec2f), true);
        GXCallDisplayList(particleP->dlBuf, particleP->dlSize);
    }
    if (shadowModelDrawF == FALSE) {
        if (!(particleP->attr & HU3D_PARTICLE_ATTR_STOPCNT) && Hu3DPauseF == FALSE) {
            particleP->count++;
        }
        if (particleP->prevCount != 0 && particleP->prevCount <= particleP->count) {
            if (particleP->attr & HU3D_PARTICLE_ATTR_RESETCNT) {
                particleP->count = 0;
            }
            else {
                particleP->count = particleP->prevCount;
            }
        }
        particleP->prevCounter = GlobalCounter;
    }
}
