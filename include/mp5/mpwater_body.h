/* Mario Party 5 / 6 water (Hu3DWater*), the renderer itself. Included once by src/REL/mp5/lib/mp5engine.c and once by
 * src/REL/mp6/lib/mp6engine.c: both games have the same code (MP5 and MP6 decomp src/game/hsfanim.c, end of the file),
 * only the texture numbers differ. The including file defines first:
 *   MPWATER_DATA            the 0x684-byte state (an lvalue with that address)
 *   MPWATER_READ(num)       reads one file of the game's effect archive into HEAP_MODEL, NULL when it is not there
 *   MPWATER_BUMP / _SURFACE / _SKY / _WAVE   the numbers of the four textures
 *   MPWATER_NAME            "mp5" / "mp6" for the log
 *
 * How a frame goes, for a camera in cameraBit:
 *   before layer n: the picture so far (what lies under the water) is copied to fbWater;
 *   after layer n: the picture is kept in fbDisp, everything that stands in FRONT of the water is painted over with
 *   fbWater (so heroes above the surface do not smear into it), the result becomes fbWater, fbDisp is put back, and
 *   the surface is drawn: fbWater bent by the bump texture, then the sky mirror, the glow color, the sparkle texture and
 *   the rings of Hu3DWaterWaveCreate.
 *
 * Added for MP4: every texture and buffer may be missing (nothing is then read through NULL), GX states that MP4's
 * model code may leave behind are set before drawing and put back after it. MP4's Hu3DModelAllKill and Hu3DAllKill
 * clear the two layer hooks, and the buffers carry HU_MEMNUM_OVL, so nothing outlives the game. */

#define MPWATER_WAVE_MAX 32
#define MPWATER_ANIM_DEFAULT ((void *)1) /* MP5 HU3D_WATER_ANIM_NONE: the effect archive's own texture */
#define MPWATER_FB_W 640
#define MPWATER_FB_H 480

typedef struct {
    HuVecF pos;
    float radiusMax;
    float radius;
    float texMtx[2][3];
    s16 time; /* -1 free */
} MPWATERWAVE; /* 0x30 */

typedef struct {
    s16 layerNo;        /* 0x00 */
    u16 cameraBit;      /* 0x02 */
    float texMtx[2][3]; /* 0x04 how far the bump texture bends the picture */
    s16 glowMode;       /* 0x1C 1 add, 2 subtract, 4 multiply, 8 blend by glowCol.a */
    s16 fbWaterW;       /* 0x1E */
    s16 fbWaterH;       /* 0x20 */
    void *fbWater;      /* 0x24 */
    ANIMDATA *animBump; /* 0x28 */
    ANIMDATA *animSurface;
    ANIMDATA *animSky;
    ANIMDATA *animWave;
    void *fbDisp;       /* 0x38 */
    HuVecF texPos;      /* 0x3C */
    HuVecF texScale;    /* 0x48 */
    HuVecF posMin;      /* 0x54 */
    HuVecF posMax;      /* 0x60 */
    float padY;         /* 0x6C */
    GXColor glowCol;    /* 0x70 */
    GXColor hiliteCol;  /* 0x74 */
    BOOL mipMapF;       /* 0x78 */
    s16 unk7C;
    MPWATERWAVE wave[MPWATER_WAVE_MAX]; /* 0x80 */
    float maxTime;      /* 0x680 */
} MPWATER; /* 0x684 */

#define MPWATER_P ((MPWATER *)(MPWATER_DATA))

static const float mpWaterTexMtx[2][3] = { { 0.05f, 0.0f, 0.0f }, { 0.0f, 0.05f, 0.0f } };
static const float mpWaterWaveTexMtx[2][3] = { { 0.1f, 0.0f, 0.0f }, { 0.0f, 0.1f, 0.0f } };

static void *MpWaterFbAlloc(s16 w, s16 h)
{
    u32 size = GXGetTexBufferSize(w, h, GX_TF_RGB565, GX_FALSE, 0);
    void *buf = HuMemDirectMallocNum(HEAP_MODEL, size, HU_MEMNUM_OVL);

    if (buf != NULL) {
        /* GX writes it behind the CPU's back: no old cache line may land on it later */
        DCFlushRange(buf, size);
    }
    return buf;
}

/* 1 = the effect archive's texture, NULL = none, else a texture file the game has read (HuSprAnimRead takes one that is
   already set up as well: Trap Ease Artist passes such a one) */
static ANIMDATA *MpWaterAnim(void *anim, s32 defaultNum)
{
    if (anim == MPWATER_ANIM_DEFAULT) {
        anim = MPWATER_READ(defaultNum);
        if (anim == NULL) {
            OSReport(MPWATER_NAME ": water texture 0x%08X missing, drawn without it\n", defaultNum);
        }
    }
    return anim != NULL ? HuSprAnimRead(anim) : NULL;
}

static void MpWaterTexLoad(void *buf, s16 w, s16 h, GXTexMapID mapId)
{
    GXTexObj texObj;

    GXInitTexObj(&texObj, buf, w, h, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&texObj, mapId);
}

static void MpWaterFbCopy(void *buf, BOOL halfF)
{
    GXSetTexCopySrc(0, 0, MPWATER_FB_W, MPWATER_FB_H);
    if (halfF) {
        GXSetTexCopyDst(MPWATER_FB_W / 2, MPWATER_FB_H / 2, GX_TF_RGB565, GX_TRUE);
    }
    else {
        GXSetTexCopyDst(MPWATER_FB_W, MPWATER_FB_H, GX_TF_RGB565, GX_FALSE);
    }
    GXCopyTex(buf, GX_FALSE);
    GXPixModeSync();
    GXInvalidateTexAll();
}

static void MpWaterQuad(HuVecF *min, HuVecF *max)
{
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetZCompLoc(GX_TRUE);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(min->x, min->y, min->z);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(max->x, max->y, min->z);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(max->x, max->y, max->z);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(min->x, min->y, max->z);
    GXTexCoord2f32(0.0f, 1.0f);
    GXEnd();
}

/* what the stages below count on and MP4's model code may have changed */
static void MpWaterStateInit(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        GXSetTevDirect((GXTevStageID)i);
        GXSetTevKAlphaSel((GXTevStageID)i, GX_TEV_KASEL_1);
        GXSetTevSwapMode((GXTevStageID)i, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }
    GXSetNumIndStages(0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXLoadPosMtxImm(Hu3DCameraMtx, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetNumChans(0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
}

static void MpWaterStateReset(void)
{
    s32 i;

    GXSetNumIndStages(0);
    for (i = 0; i < 4; i++) {
        GXSetTevDirect((GXTevStageID)i);
        GXSetTexCoordScaleManually((GXTexCoordID)i, GX_FALSE, 0, 0);
    }
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetNumChans(1);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetCullMode(GX_CULL_BACK);
}

/* color = a stage's four inputs, alpha = opaque */
static void MpWaterStage(s32 stage, GXTevColorArg a, GXTevColorArg b, GXTevColorArg c, GXTevColorArg d, GXTevOp op)
{
    GXSetTevColorIn((GXTevStageID)stage, a, b, c, d);
    GXSetTevColorOp((GXTevStageID)stage, op, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn((GXTevStageID)stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp((GXTevStageID)stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}

/* texture coordinate = where the point is on the screen of a camera looking through 'view' */
static void MpWaterScreenGen(HU3DCAMERA *cameraP, Mtx view, GXTexCoordID coord, u32 mtxId)
{
    Mtx proj;
    Mtx texMtx;

    C_MTXLightPerspective(proj, cameraP->fov, cameraP->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(proj, view, texMtx);
    GXLoadTexMtxImm(texMtx, mtxId, GX_MTX3x4);
    GXSetTexCoordGen(coord, GX_TG_MTX3x4, GX_TG_POS, mtxId);
}

/* stage 0: the picture under the water; stage 1 (with a sky texture): the sky seen from the mirrored side. Returns the
   last stage used. */
static s32 MpWaterBaseStages(MPWATER *waterP, HU3DCAMERA *cameraP)
{
    Mtx lookAt;
    Vec diff;
    Vec dir;
    float len;

    MpWaterScreenGen(cameraP, Hu3DCameraMtx, GX_TEXCOORD0, GX_TEXMTX0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    MpWaterStage(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, GX_TEV_ADD);
    GXSetTevColor(GX_TEVREG0, waterP->hiliteCol);
    if (waterP->animSky == NULL) {
        GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        return 0;
    }
    diff.x = cameraP->target.x - cameraP->pos.x;
    diff.y = cameraP->target.y - cameraP->pos.y;
    diff.z = cameraP->target.z - cameraP->pos.z;
    len = PSVECMag(&diff);
    dir.x = 0.0f;
    dir.y = -1.0f;
    dir.z = -0.3f;
    PSVECNormalize(&dir, &dir);
    C_VECHalfAngle(&diff, &dir, &diff);
    dir.x = cameraP->target.x + diff.x * len;
    dir.y = cameraP->target.y + diff.y * len;
    dir.z = cameraP->target.z + diff.z * len;
    C_MTXLookAt(lookAt, &dir, &cameraP->up, &cameraP->target);
    MpWaterScreenGen(cameraP, lookAt, GX_TEXCOORD1, GX_TEXMTX1);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR0);
    MpWaterStage(1, GX_CC_CPREV, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO, GX_TEV_ADD);
    return 1;
}

/* the texture on 'mapId' bends stage 0 and the sky stage */
static void MpWaterBend(MPWATER *waterP, float texMtx[2][3], GXTexCoordID coord, GXTexMapID mapId)
{
    GXSetIndTexOrder(GX_INDTEXSTAGE0, coord, mapId);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetIndTexMtx(GX_ITM_0, texMtx, -1);
    if (waterP->animSky != NULL) {
        GXSetIndTexOrder(GX_INDTEXSTAGE1, coord, mapId);
        GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);
        GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE1, GX_TRUE, GX_FALSE, GX_ITM_0);
        GXSetNumIndStages(2);
    }
    else {
        GXSetNumIndStages(1);
    }
}

static void MpWaterScrollLoad(MPWATER *waterP)
{
    Mtx trans;
    Mtx scale;
    Mtx texMtx;

    PSMTXTrans(trans, waterP->texPos.x, waterP->texPos.y, waterP->texPos.z);
    PSMTXScale(scale, waterP->texScale.x, waterP->texScale.y, waterP->texScale.z);
    PSMTXConcat(scale, trans, texMtx);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX2, GX_MTX2x4);
}

/* one ring: grows from radius to radiusMax in maxTime frames and fades over the last 40 % */
static void MpWaterWaveDraw(MPWATER *waterP, MPWATERWAVE *waveP, HU3DCAMERA *cameraP)
{
    HuVecF min;
    HuVecF max;
    GXColor color;
    float size;
    float fade;
    s32 stage;

    MpWaterTexLoad(waterP->fbWater, waterP->fbWaterW, waterP->fbWaterH, GX_TEXMAP0);
    HuSprTexLoad(waterP->animWave, 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    if (waterP->animSky != NULL) {
        HuSprTexLoad(waterP->animSky, 0, GX_TEXMAP2, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    }
    stage = MpWaterBaseStages(waterP, cameraP) + 1;
    fade = 0.6f * waterP->maxTime;
    color.a = 230;
    if (waveP->time > fade) {
        color.a = (u8)(230.0f * (1.0f - (waveP->time - fade) / (0.4f * waterP->maxTime)));
    }
    color.r = color.g = color.b = 16;
    GXSetTevColor(GX_TEVREG1, color);
    GXSetTevDirect((GXTevStageID)stage);
    GXSetTevOrder((GXTevStageID)stage, GX_TEXCOORD2, GX_TEXMAP1, GX_COLOR0);
    MpWaterStage(stage, GX_CC_C1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, GX_TEV_ADD);
    GXSetTevAlphaIn((GXTevStageID)stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_ZERO);
    GXSetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD3, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX2);
    GXSetNumTexGens(4);
    GXSetNumTevStages((u8)(stage + 1));
    MpWaterBend(waterP, waveP->texMtx, GX_TEXCOORD3, GX_TEXMAP1);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);

    size = HuSin((waveP->time / waterP->maxTime) * 90.0f);
    size = 0.5f * waveP->radius + 0.5f * (size * (waveP->radiusMax - waveP->radius));
    min = max = waveP->pos;
    min.x -= size;
    min.z -= size;
    max.x += size;
    max.z += size;
    MpWaterQuad(&min, &max);
    waveP->time++;
    if (waveP->time > waterP->maxTime) {
        waveP->time = -1;
    }
}

static void MpWaterCopyHook(s16 layerNo)
{
    MPWATER *waterP = MPWATER_P;

    if ((waterP->cameraBit & Hu3DCameraBit) != 0 && waterP->fbWater != NULL) {
        MpWaterFbCopy(waterP->fbWater, waterP->mipMapF);
    }
}

static void MpWaterDrawHook(s16 layerNo)
{
    MPWATER *waterP = MPWATER_P;
    HU3DCAMERA *cameraP = &Hu3DCamera[Hu3DCameraNo];
    HuVecF min;
    HuVecF max;
    s32 stage;
    s32 i;

    if ((waterP->cameraBit & Hu3DCameraBit) == 0 || waterP->fbWater == NULL) {
        return;
    }
    MpWaterStateInit();
    if (waterP->fbDisp != NULL) {
        /* take what stands in front of the water out of the picture under it */
        MpWaterFbCopy(waterP->fbDisp, FALSE);
        MpWaterTexLoad(waterP->fbWater, waterP->fbWaterW, waterP->fbWaterH, GX_TEXMAP0);
        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        MpWaterScreenGen(cameraP, Hu3DCameraMtx, GX_TEXCOORD0, GX_TEXMTX1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
        MpWaterStage(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, GX_TEV_ADD);
        GXSetZMode(GX_TRUE, GX_GREATER, GX_FALSE);
        min = waterP->posMin;
        max = waterP->posMax;
        min.y += waterP->padY;
        max.y += waterP->padY;
        MpWaterQuad(&min, &max);
        MpWaterFbCopy(waterP->fbWater, waterP->mipMapF);
        MpWaterTexLoad(waterP->fbDisp, MPWATER_FB_W, MPWATER_FB_H, GX_TEXMAP0);
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        MpWaterQuad(&min, &max);
    }

    /* the surface */
    MpWaterTexLoad(waterP->fbWater, waterP->fbWaterW, waterP->fbWaterH, GX_TEXMAP0);
    if (waterP->animBump != NULL) {
        HuSprTexLoad(waterP->animBump, 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    }
    if (waterP->animSky != NULL) {
        HuSprTexLoad(waterP->animSky, 0, GX_TEXMAP2, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    }
    if (waterP->animSurface != NULL) {
        HuSprTexLoad(waterP->animSurface, 0, GX_TEXMAP3, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    }
    stage = MpWaterBaseStages(waterP, cameraP);
    if ((waterP->glowMode & 0xF) != 0) {
        stage++;
        GXSetTevColor(GX_TEVREG1, waterP->glowCol);
        GXSetTevOrder((GXTevStageID)stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0);
        if ((waterP->glowMode & 1) != 0) {
            MpWaterStage(stage, GX_CC_C1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, GX_TEV_ADD);
        }
        else if ((waterP->glowMode & 2) != 0) {
            MpWaterStage(stage, GX_CC_C1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, GX_TEV_SUB);
        }
        else if ((waterP->glowMode & 4) != 0) {
            MpWaterStage(stage, GX_CC_ZERO, GX_CC_C1, GX_CC_CPREV, GX_CC_ZERO, GX_TEV_ADD);
        }
        else {
            MpWaterStage(stage, GX_CC_C1, GX_CC_CPREV, GX_CC_A1, GX_CC_ZERO, GX_TEV_ADD);
        }
    }
    if (waterP->animSurface != NULL) {
        stage++;
        GXSetTevOrder((GXTevStageID)stage, GX_TEXCOORD2, GX_TEXMAP3, GX_COLOR0);
        MpWaterStage(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_A0, GX_CC_CPREV, GX_TEV_ADD);
    }
    GXSetNumTexGens(3);
    GXSetNumTevStages((u8)(stage + 1));
    MpWaterScrollLoad(waterP);
    GXSetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX2);
    if (waterP->animBump != NULL) {
        MpWaterBend(waterP, waterP->texMtx, GX_TEXCOORD2, GX_TEXMAP1);
    }
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    MpWaterQuad(&waterP->posMin, &waterP->posMax);

    if (waterP->animWave != NULL) {
        for (i = 0; i < MPWATER_WAVE_MAX; i++) {
            if (waterP->wave[i].time != -1) {
                MpWaterWaveDraw(waterP, &waterP->wave[i], cameraP);
            }
        }
    }
    MpWaterStateReset();
}

void Hu3DWaterCreate(s16 layerNo, void *animBump, void *animSurface, void *animSky, BOOL mipMapF, HuVecF *posMin, HuVecF *posMax)
{
    MPWATER *waterP = MPWATER_P;
    s16 i, j;

    if (layerNo >= 8) {
        layerNo -= 8;
    }
    if (layerNo < 0 || layerNo >= 8) {
        return;
    }
    waterP->fbWater = waterP->fbDisp = NULL;
    if (!mipMapF) {
        waterP->fbWater = MpWaterFbAlloc(MPWATER_FB_W, MPWATER_FB_H);
    }
    if (waterP->fbWater == NULL) {
        mipMapF = TRUE; /* half size: asked for, or no room for the full one */
        waterP->fbWater = MpWaterFbAlloc(MPWATER_FB_W / 2, MPWATER_FB_H / 2);
    }
    if (waterP->fbWater != NULL) {
        waterP->fbDisp = MpWaterFbAlloc(MPWATER_FB_W, MPWATER_FB_H);
    }
    if (waterP->fbDisp == NULL) {
        OSReport(MPWATER_NAME ": water: model heap short, %s\n", waterP->fbWater ? "drawn simpler" : "not drawn");
    }
    waterP->mipMapF = mipMapF;
    waterP->fbWaterW = mipMapF ? MPWATER_FB_W / 2 : MPWATER_FB_W;
    waterP->fbWaterH = mipMapF ? MPWATER_FB_H / 2 : MPWATER_FB_H;
    waterP->animBump = MpWaterAnim(animBump, MPWATER_BUMP);
    waterP->animSurface = MpWaterAnim(animSurface, MPWATER_SURFACE);
    waterP->animSky = MpWaterAnim(animSky, MPWATER_SKY);
    waterP->animWave = NULL;
    waterP->posMin = *posMin;
    waterP->posMax = *posMax;
    waterP->glowMode = 0;
    waterP->glowCol.r = waterP->glowCol.g = waterP->glowCol.b = waterP->glowCol.a = 255;
    waterP->hiliteCol.r = waterP->hiliteCol.g = waterP->hiliteCol.b = 76;
    waterP->hiliteCol.a = 25;
    waterP->padY = 5.0f;
    waterP->texPos.x = waterP->texPos.y = waterP->texPos.z = 0.0f;
    waterP->texScale.x = waterP->texScale.y = waterP->texScale.z = 1.0f;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            waterP->texMtx[i][j] = mpWaterTexMtx[i][j];
        }
    }
    waterP->layerNo = layerNo + 8;
    waterP->cameraBit = 1; /* HU3D_CAM0 */
    waterP->unk7C = 0;
    waterP->maxTime = 60.0f;
    for (i = 0; i < MPWATER_WAVE_MAX; i++) {
        waterP->wave[i].time = -1;
    }
    Hu3DLayerHookSet(layerNo, MpWaterCopyHook);
    Hu3DLayerHookSet(waterP->layerNo, MpWaterDrawHook);
}

void Hu3DWaterCameraSet(u16 cameraBit)
{
    MPWATER_P->cameraBit = cameraBit;
}

void Hu3DWaterGlowSet(s16 glowMode, GXColor *glowCol)
{
    MPWATER_P->glowCol = *glowCol;
    MPWATER_P->glowMode = glowMode;
}

void Hu3DWaterHiliteSet(float level)
{
    MPWATER *waterP = MPWATER_P;

    waterP->hiliteCol.r = waterP->hiliteCol.g = waterP->hiliteCol.b = (u8)(level * 255.0f);
}

void Hu3DWaterIndTexMtxSet(float texMtx[2][3])
{
    s16 i, j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            MPWATER_P->texMtx[i][j] = texMtx[i][j];
        }
    }
}

void Hu3DWaterPadYSet(float padY)
{
    MPWATER_P->padY = padY;
}

void Hu3DWaterTexPosSet(float posX, float posY, float posZ)
{
    MPWATER *waterP = MPWATER_P;

    waterP->texPos.x = posX;
    waterP->texPos.y = posY;
    waterP->texPos.z = posZ;
}

void Hu3DWaterTexScaleSet(float scaleX, float scaleY, float scaleZ)
{
    MPWATER *waterP = MPWATER_P;

    waterP->texScale.x = scaleX;
    waterP->texScale.y = scaleY;
    waterP->texScale.z = scaleZ;
}

void Hu3DWaterWaveCreate(HuVecF *pos, float radius, float radiusMax)
{
    MPWATER *waterP = MPWATER_P;
    MPWATERWAVE *waveP;
    s16 i, j, k;

    if (waterP->fbWater == NULL) {
        return;
    }
    if (waterP->animWave == NULL) {
        waterP->animWave = MpWaterAnim(MPWATER_ANIM_DEFAULT, MPWATER_WAVE);
        if (waterP->animWave == NULL) {
            return;
        }
    }
    for (i = 0, waveP = waterP->wave; i < MPWATER_WAVE_MAX; i++, waveP++) {
        if (waveP->time == -1) {
            waveP->time = 0;
            waveP->pos = *pos;
            waveP->radius = radius;
            waveP->radiusMax = radiusMax;
            /* MP5 and MP6 write the bend matrix with the wrong index: ring 0 gets the first row, ring 1 the second, the
               others stay 0 and do not bend the picture. Kept, so the rings look as in the original. */
            for (j = 0; j < 2; j++) {
                for (k = 0; k < 3; k++) {
                    waterP->wave[j].texMtx[j][k] = mpWaterWaveTexMtx[j][k];
                }
            }
            return;
        }
    }
}
