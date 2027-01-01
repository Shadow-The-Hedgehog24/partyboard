/* MP3 Duel Mode: the duel map's picture, the camera that matches it, the space icons (MP3 ovl 0x81 MBDCamera*,
 * MBDMasuDraw). The board is Mario Party 3's pre-rendered picture (HVQ dirs 24-29, 896 x 672); camera 0 looks
 * at it from MP3's eye (0, 2100, 2100) x 5 with fov 15, so the 3D players, partners and icons stand on it. */
#include "duel.h"
#include "game/hu3dmp7.h"

#define DUEL_NEAR 100.0f
#define DUEL_FAR 60000.0f
#define ICON_HALF 95.0f /* MP3 MBDMasuDraw quad, x 5 */

typedef struct {
    BOOL on;
    u8 *pic;
    GXTexObj picTex;
    s32 picW, picH; /* texture size (896 x 672, or an upscaled one) */
    void *icon;
    GXTexObj iconTex;
    s16 iconMdl;
    BOOL spacesOn;
    BOOL mapMode;
    Vec target;     /* MBDCameraPos3DSet */
    Vec targetCur;
    float zoom, zoomCur;
    float scale, vx, vy;
    s32 quake;
    float quakePow;
    HUPROCESS *proc;
} DUELVIEW;

static DUELVIEW dv;

static void PicProject(Vec *w, float *px, float *py)
{
    float focal = (DUEL_PIC_H * 0.5f) / tanf(MTXDegToRad(DUEL_FOV * 0.5f));
    float dy = w->y - DUEL_EYE;
    float dz = w->z - DUEL_EYE;
    float y = 0.70710678f * (dy - dz);
    float z = -0.70710678f * (dy + dz);

    if (z < 1.0f) {
        z = 1.0f;
    }
    *px = (DUEL_PIC_W * 0.5f) + focal * w->x / z;
    *py = (DUEL_PIC_H * 0.5f) - focal * y / z;
}

static void ViewCalc(void)
{
    float px, py, half, s;
    float zoom = dv.mapMode ? (HU_FB_WIDTH / (float)DUEL_PIC_W) * 0.5f : dv.zoomCur;

    PicProject(&dv.targetCur, &px, &py);
    s = 2.0f * zoom;
    if (s * DUEL_PIC_H < HU_FB_HEIGHT) {
        s = (float)HU_FB_HEIGHT / DUEL_PIC_H; /* never smaller than the screen */
    }
    half = (HU_FB_WIDTH * 0.5f) / s;
    if (half * 2.0f >= DUEL_PIC_W) {
        px = DUEL_PIC_W * 0.5f;
    } else if (px < half) {
        px = half;
    } else if (px > DUEL_PIC_W - half) {
        px = DUEL_PIC_W - half;
    }
    half = (HU_FB_HEIGHT * 0.5f) / s;
    if (half * 2.0f >= DUEL_PIC_H) {
        py = DUEL_PIC_H * 0.5f;
    } else if (py < half) {
        py = half;
    } else if (py > DUEL_PIC_H - half) {
        py = DUEL_PIC_H - half;
    }
    dv.scale = s;
    dv.vx = HU_FB_WIDTH * 0.5f - px * s;
    dv.vy = HU_FB_HEIGHT * 0.5f - py * s;
    if (dv.quake > 0) {
        dv.quake--;
        dv.vx += (frandf() - 0.5f) * dv.quakePow;
        dv.vy += (frandf() - 0.5f) * dv.quakePow;
    }
}

/* MP3 runs at 30 frames a second and eases its camera a quarter of the way each frame */
static void ViewProc(void)
{
    s32 tick = 0;

    while (TRUE) {
        if (dv.on) {
            if (!(tick++ & 1)) {
                float d = dv.zoom - dv.zoomCur;

                dv.zoomCur += (d > -0.005f && d < 0.005f) ? d : d * 0.25f;
                dv.targetCur.x += (dv.target.x - dv.targetCur.x) * 0.25f;
                dv.targetCur.y += (dv.target.y - dv.targetCur.y) * 0.25f;
                dv.targetCur.z += (dv.target.z - dv.targetCur.z) * 0.25f;
            }
            ViewCalc();
            Hu3DCameraPerspectiveSet(1, DUEL_FOV, DUEL_NEAR, DUEL_FAR, (float)DUEL_PIC_W / DUEL_PIC_H);
            Hu3DCameraViewportSet(1, dv.vx, dv.vy, DUEL_PIC_W * dv.scale, DUEL_PIC_H * dv.scale, 0.0f, 1.0f);
            Hu3DCameraScissorSet(1, 0, 0, HU_FB_WIDTH, HU_FB_HEIGHT);
            Hu3DCameraPosSet(1, 0.0f, DUEL_EYE, DUEL_EYE, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        HuPrcVSleep();
    }
}

/* camera 0 before layer 0: the picture in screen space */
static void PictureDraw(s16 layer)
{
    Mtx44 proj;
    Mtx ident;
    GXColor white = { 0xFF, 0xFF, 0xFF, 0xFF };
    float x0, y0, x1, y1;

    if (!dv.on || dv.pic == NULL || Hu3DCameraNo != 0) {
        return;
    }
    MTXOrtho(proj, 0.0f, HU_FB_HEIGHT, 0.0f, HU_FB_WIDTH, 0.0f, 10.0f);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, HU_FB_WIDTH, HU_FB_HEIGHT, 0.0f, 1.0f);
    GXSetScissor(0, 0, HU_FB_WIDTH, HU_FB_HEIGHT);
    MTXIdentity(ident);
    GXLoadPosMtxImm(ident, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanMatColor(GX_COLOR0A0, white);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_NONE);
    GXLoadTexObj(&dv.picTex, GX_TEXMAP0);
    x0 = dv.vx;
    y0 = dv.vy;
    x1 = x0 + DUEL_PIC_W * dv.scale;
    y1 = y0 + DUEL_PIC_H * dv.scale;
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(x0, y0, -1.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(x1, y0, -1.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(x1, y1, -1.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(x0, y1, -1.0f);
    GXTexCoord2f32(0.0f, 1.0f);
    GXEnd();
    Hu3DCameraSet(Hu3DCameraNo, Hu3DCameraMtx);
}

/* MBDMasuDraw: a quad on the ground per space, icon by its runtime type (Backtrack's back spaces: cell 1) */
static void IconDraw(HU3DMODEL *model, Mtx mtx)
{
    GXColor white = { 0xFF, 0xFF, 0xFF, 0xFF };
    Mtx m;
    s32 i;

    if (!dv.on || !dv.spacesOn || dv.icon == NULL) {
        return;
    }
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXInvalidateTexAll();
    GXLoadTexObj(&dv.iconTex, GX_TEXMAP0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanMatColor(GX_COLOR0A0, white);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    for (i = 0; i < duelSpaceNum; i++) {
        DSPACE *s = &duelSpace[i];
        s32 cell = s->type;
        float u, v;

        if (cell == DT_BACK && DW->board == 5) {
            cell = 1;
        }
        if (cell < 1 || cell >= 20 || cell == DT_OTHER || cell == DT_EVENT || cell == DT_START_RED || cell == DT_START_BLUE) {
            continue;
        }
        u = (cell & 3) * 0.25f;
        v = (cell >> 2) * 0.2f;
        MTXTrans(m, s->pos.x, s->pos.y + 1.0f, s->pos.z);
        MTXConcat(mtx, m, m);
        GXLoadPosMtxImm(m, GX_PNMTX0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(-ICON_HALF, 0.0f, -ICON_HALF);
        GXTexCoord2f32(u, v);
        GXPosition3f32(ICON_HALF, 0.0f, -ICON_HALF);
        GXTexCoord2f32(u + 0.25f, v);
        GXPosition3f32(ICON_HALF, 0.0f, ICON_HALF);
        GXTexCoord2f32(u + 0.25f, v + 0.2f);
        GXPosition3f32(-ICON_HALF, 0.0f, ICON_HALF);
        GXTexCoord2f32(u, v + 0.2f);
        GXEnd();
    }
}

void DuelViewCreate(s32 board)
{
    u8 *pic;

    memset(&dv, 0, sizeof(dv));
    dv.iconMdl = -1;
    pic = HuDataSelHeapReadNum(MP3D_FILE_PIC(board), HU_MEMNUM_OVL, HEAP_MODEL);
    if (pic != NULL && pic[0] == 'M' && pic[1] == 'P' && pic[2] == '3' && (pic[3] == 'S' || pic[3] == 'T')) {
        dv.picW = *(u16 *)(pic + 4);
        dv.picH = *(u16 *)(pic + 6);
        dv.pic = pic;
        GXInitTexObj(&dv.picTex, pic + 32, dv.picW, dv.picH, (pic[3] == 'T') ? GX_TF_CMPR : GX_TF_RGB565, GX_CLAMP,
            GX_CLAMP, GX_FALSE);
        GXInitTexObjLOD(&dv.picTex, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
        DCFlushRange(pic, 32 + ((pic[3] == 'T') ? (dv.picW * dv.picH / 2) : (dv.picW * dv.picH * 2)));
    } else {
        if (pic != NULL) {
            HuMemDirectFree(pic);
        }
        OSReport("mp3duel: no picture for board %d\n", board);
    }
    dv.icon = HuDataSelHeapReadNum(MP3D_FILE_ICON, HU_MEMNUM_OVL, HEAP_MODEL);
    if (dv.icon != NULL) {
        GXInitTexObj(&dv.iconTex, dv.icon, 128, 160, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
        GXInitTexObjLOD(&dv.iconTex, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
    }
    dv.iconMdl = Hu3DHookFuncCreate(IconDraw);
    Hu3DModelLayerSet(dv.iconMdl, 0);
    Hu3DModelCameraSet(dv.iconMdl, 1);
    dv.spacesOn = TRUE;
    dv.zoom = dv.zoomCur = 1.4f;
    dv.on = TRUE;
    Hu3DCameraLayerHookSet(1, 0, PictureDraw);
    dv.proc = HuPrcChildCreate(ViewProc, 0x1000, 0x1000, 0, HuPrcCurrentGet());
    ViewCalc();
}

void DuelViewKill(void)
{
    dv.on = FALSE;
    Hu3DCameraLayerHookReset(1, 0);
    if (dv.proc != NULL) {
        HuPrcKill(dv.proc);
        dv.proc = NULL;
    }
    if (dv.iconMdl >= 0) {
        Hu3DModelKill(dv.iconMdl);
        dv.iconMdl = -1;
    }
}

void DuelViewTarget(Vec *pos)
{
    dv.target = *pos;
}

void DuelViewTargetNow(Vec *pos)
{
    dv.target = dv.targetCur = *pos;
}

void DuelViewFocusPlayer(s32 player)
{
    Vec pos;

    DuelPlayerPosGet(player, &pos);
    DuelViewTarget(&pos);
}

void DuelViewZoomSet(float zoom)
{
    dv.zoom = dv.zoomCur = zoom;
}

void DuelViewZoomMot(float zoom)
{
    s32 t = 0;

    dv.zoom = zoom;
    while (dv.on && dv.zoomCur != dv.zoom && t++ < 120) {
        HuPrcVSleep();
    }
}

/* where a world point lands on the screen (640 x 480) */
void DuelView3Dto2D(Vec *in, Vec *out)
{
    float px, py;

    PicProject(in, &px, &py);
    out->x = dv.vx + px * dv.scale;
    out->y = dv.vy + py * dv.scale;
    out->z = 0.0f;
}

void DuelViewSpacesOn(BOOL on)
{
    dv.spacesOn = on;
}

void DuelViewMapMode(BOOL on)
{
    dv.mapMode = on;
}

void DuelViewQuake(s32 time, float power)
{
    dv.quake = time;
    dv.quakePow = power;
}

/* a Game Guy game has the screen to itself: no picture, icons or camera 1 (so nothing on the map is drawn) */
void DuelViewShow(BOOL on)
{
    if (on == dv.on) {
        return;
    }
    if (on) {
        Hu3DCameraCreate(1);
        Hu3DCameraPerspectiveSet(1, DUEL_FOV, DUEL_NEAR, DUEL_FAR, (float)DUEL_PIC_W / DUEL_PIC_H);
        Hu3DCameraLayerHookSet(1, 0, PictureDraw);
        dv.on = TRUE;
    } else {
        dv.on = FALSE;
        Hu3DCameraLayerHookReset(1, 0);
        Hu3DCameraKill(1);
    }
}

/* View Map: the whole picture until B (MP3 1D04) */
void DuelViewMap(s32 player)
{
    s32 pad = DP(player)->pad;
    Vec keep = dv.target;

    DuelViewMapMode(TRUE);
    HuPrcSleep(10);
    while (!DuelIsCom(player)) {
        if (HuPadBtnDown[pad] & (PAD_BUTTON_B | PAD_BUTTON_A)) {
            break;
        }
        HuPrcVSleep();
    }
    if (DuelIsCom(player)) {
        HuPrcSleep(60);
    }
    DuelViewMapMode(FALSE);
    dv.target = keep;
    HuPrcSleep(10);
}
