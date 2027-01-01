/* Auto-generated N64 overlay runtime glue for MP3 ovl 45 (m345: Merry-Go-Chomp) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m345_files.inc"

extern int m345_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m345_data_img[720];

static N64RecompCtx m345_mem;
static N64CpuCtx m345_cpu;

static ANIMDATA *m345_rim_anm;      /* 0x804E0001: 320x60 front hole rim (Y=180..240) */
static ANIMDATA *m345_chomp_anm;    /* 0x800A00E5: Chain Chomp eyes/highlight */
static s16 m345_rim_hook_mdl = -1;

/* Track looping merry-go-round SFX and auto-stop bogus-looped 0x0473 */
static s32 m345_sfx_471 = -1;
static s32 m345_sfx_472 = -1;
static s32 m345_sfx_473[4];
static s32 m345_sfx_473_ttl[4];

static ANIMDATA *m345_load_atb(s32 n64_id)
{
    s32 dnum = N64ModelDataNumQuiet(n64_id);
    void *raw = (dnum >= 0) ? HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL) : NULL;

    return (raw != NULL) ? HuSprAnimRead(raw) : NULL;
}

/* Draw 0x804E0001 (front lip of the merry-go-round hole, screen Y=360..480) on Cam 0 Layer 7
 * AFTER all 3D models so the platform cleanly disappears behind the rim as it drops into the hole. */
static void m345_rim_hook_cb(HU3DMODEL *model, Mtx mtx)
{
    ANIMBMP *bmp;
    GXTexObj tex;
    Mtx44 proj;
    Mtx mv;

    (void)model;
    (void)mtx;
    if (m345_rim_anm == NULL || m345_rim_anm->bmp == NULL || m345_rim_anm->bmpNum <= 0) {
        return;
    }
    bmp = &m345_rim_anm->bmp[0];
    if (bmp->data == NULL || bmp->sizeX <= 0 || bmp->sizeY <= 0) {
        return;
    }
    MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 10.0f);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    MTXIdentity(mv);
    GXLoadPosMtxImm(mv, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_GREATER, 128, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_FALSE);
    GXSetNumChans(0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXInitTexObj(&tex, bmp->data, (u16)bmp->sizeX, (u16)bmp->sizeY,
        GX_TF_RGB5A3, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&tex, GX_TEXMAP0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(0.0f, 360.0f, -1.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(640.0f, 360.0f, -1.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(640.0f, 480.0f, -1.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(0.0f, 480.0f, -1.0f);
    GXTexCoord2f32(0.0f, 1.0f);
    GXEnd();

    if (Hu3DCameraNo >= 0 && Hu3DCameraNo < HU3D_CAM_MAX) {
        HU3DCAMERA *cam = &Hu3DCamera[Hu3DCameraNo];
        MTXPerspective(proj, cam->fov, cam->aspect, cam->nnear, cam->ffar);
        GXSetProjection(proj, GX_PERSPECTIVE);
        GXSetViewport(cam->viewportX, cam->viewportY, cam->viewportW, cam->viewportH,
            cam->viewportNear, cam->viewportFar);
    }
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_TRUE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
}

void m345_rim_hook_init(N64CpuCtx *ctx)
{
    if (m345_rim_anm == NULL) {
        m345_rim_anm = m345_load_atb(0x804E0001);
    }
    if (m345_rim_hook_mdl < 0) {
        m345_rim_hook_mdl = Hu3DHookFuncCreate(m345_rim_hook_cb);
        if (m345_rim_hook_mdl >= 0) {
            Hu3DModelCameraSet(m345_rim_hook_mdl, HU3D_CAM0);
            Hu3DModelLayerSet(m345_rim_hook_mdl, 7);
        }
    }
    ctx->r[2] = 0xFFFFFFFFU;
}

/* Keep all 3D models (platform, hole walls, Chain Chomp, players) on Cam 0 (bit 1)
 * so they share a single GX Z-buffer instead of Cam 1 clearing Z and drawing on top of Cam 0. */
void m345_cam0_set(N64CpuCtx *ctx)
{
    ctx->r[5] = 0x1U;
    n64_call_sys(ctx, 0x8001C8A8U);
}

/* Fix grey Chain Chomp (0x000A00D9): darken untextured body material (attrNum == 0)
 * from bright grey vertex-colored white to glossy jet-black while preserving red mouth & white teeth. */
void m345_chomp_create(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 hmf_id;
    s16 mp4_mdl;

    n64_call_sys(ctx, 0x8000B108U);
    hmf_id = (s32)(s16)(ctx->r[2] & 0xFFFFU);
    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
        HSFDATA *hsf = Hu3DData[mp4_mdl].hsf;
        if (hsf != NULL && hsf != (HSFDATA *)-1 && hsf->material != NULL) {
            s32 mi;
            for (mi = 0; mi < hsf->materialNum; mi++) {
                if (hsf->material[mi].attrNum == 0U) {
                    hsf->material[mi].vtxMode = 1;
                    hsf->material[mi].litColor[0] = 28;
                    hsf->material[mi].litColor[1] = 28;
                    hsf->material[mi].litColor[2] = 36;
                    hsf->material[mi].color[0] = 16;
                    hsf->material[mi].color[1] = 16;
                    hsf->material[mi].color[2] = 22;
                    hsf->material[mi].shadowColor[0] = 6;
                    hsf->material[mi].shadowColor[1] = 6;
                    hsf->material[mi].shadowColor[2] = 10;
                    hsf->material[mi].refAlpha = 0.0f;
                    hsf->material[mi].unk2C = 1.0f;
                }
            }
        }
    }
}

/* Apply Chain Chomp eye/sheen texture (0x800A00E5) onto bmp[2] replacing stubbed 0x800323CC. */
void m345_chomp_tex_set(N64CpuCtx *ctx)
{
    N64AbiState *st;
    u32 data_ptr;
    s32 i;
    s16 hmf_id;
    s16 mp4_mdl;
    HSFDATA *hsf;
    ANIMBMP *sb;
    HSFBITMAP *db;

    ctx->r[2] = 0U;
    st = N64AbiStateGet();
    if (st == NULL || st->hmf_pool_vaddr == 0U) {
        return;
    }
    data_ptr = ctx->r[4];
    hmf_id = -1;
    for (i = 0; i < N64_ABI_HMF_MAX; i++) {
        if (st->hmfs[i].used &&
            n64_rd32(ctx, st->hmf_pool_vaddr + (u32)i * N64_HMF_STRIDE + 0x64U) == data_ptr) {
            hmf_id = (s16)i;
            break;
        }
    }
    if (hmf_id < 0) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->bitmap == NULL || hsf->bitmapNum < 3) {
        return;
    }
    if (m345_chomp_anm == NULL) {
        m345_chomp_anm = m345_load_atb(0x800A00E5);
    }
    if (m345_chomp_anm == NULL || m345_chomp_anm->bmp == NULL || m345_chomp_anm->bmpNum <= 0) {
        return;
    }
    sb = &m345_chomp_anm->bmp[0];
    db = &hsf->bitmap[2];
    db->dataFmt = 5;
    db->pixSize = 16;
    db->sizeX = sb->sizeX;
    db->sizeY = sb->sizeY;
    db->data = sb->data;
    GXInvalidateTexAll();
}

/* Fix looping merry-go-round SFX:
 * 1) 0x0473 was encoded with a bogus loop in mpgcsnd.msm and never stopped by m345;
 *    auto-stop it after 22 ticks (~0.73s).
 * 2) Always stop previous 0x0471/0x0472 handles before starting new ones, and stop both
 *    whenever 0x0477 (carousel stop) plays. */
void m345_fx_play(N64CpuCtx *ctx)
{
    s32 se = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 h;
    s32 i;

    if (se == 0x471 && m345_sfx_471 >= 0) {
        N64FXStop(m345_sfx_471);
        m345_sfx_471 = -1;
    } else if (se == 0x472 && m345_sfx_472 >= 0) {
        N64FXStop(m345_sfx_472);
        m345_sfx_472 = -1;
    } else if (se == 0x477) {
        if (m345_sfx_471 >= 0) {
            N64FXStop(m345_sfx_471);
            m345_sfx_471 = -1;
        }
        if (m345_sfx_472 >= 0) {
            N64FXStop(m345_sfx_472);
            m345_sfx_472 = -1;
        }
    }
    n64_call_sys(ctx, 0x8004AA88U);
    h = (s32)ctx->r[2];
    if (h < 0) {
        return;
    }
    if (se == 0x471) {
        m345_sfx_471 = h;
    } else if (se == 0x472) {
        m345_sfx_472 = h;
    } else if (se == 0x473) {
        for (i = 0; i < 4; i++) {
            if (m345_sfx_473[i] < 0) {
                m345_sfx_473[i] = h;
                m345_sfx_473_ttl[i] = 22;
                break;
            }
        }
        if (i == 4) {
            N64FXStop(m345_sfx_473[0]);
            m345_sfx_473[0] = h;
            m345_sfx_473_ttl[0] = 22;
        }
    }
}

void m345_fx_stop(N64CpuCtx *ctx)
{
    s32 h = (s32)ctx->r[4];

    if (h == m345_sfx_471) {
        m345_sfx_471 = -1;
    }
    if (h == m345_sfx_472) {
        m345_sfx_472 = -1;
    }
    n64_call_sys(ctx, 0x8004AD50U);
}

static int m345_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    s32 i;

    if (addr == 0x801059A0U) {
        m345_rim_anm = NULL;
        m345_chomp_anm = NULL;
        m345_rim_hook_mdl = -1;
        m345_sfx_471 = -1;
        m345_sfx_472 = -1;
        for (i = 0; i < 4; i++) {
            m345_sfx_473[i] = -1;
            m345_sfx_473_ttl[i] = 0;
        }
    } else if (addr == 0x80106668U) {
        for (i = 0; i < 4; i++) {
            if (m345_sfx_473[i] >= 0) {
                if (m345_sfx_473_ttl[i] > 0) {
                    m345_sfx_473_ttl[i]--;
                }
                if (m345_sfx_473_ttl[i] <= 0) {
                    N64FXStop(m345_sfx_473[i]);
                    m345_sfx_473[i] = -1;
                }
            }
        }
    }
    return m345_dispatch(ctx, addr);
}

static const N64OvlDesc m345_desc = {
    N64_GAME_MP3,
    45,
    345,
    DATADIR_M345,
    m345_data_nums,
    M345_DATA_COUNT,
    0x801059A0U,
    0x8010C140U,
    0x8010C140U,
    0x8010C410U,
    0x8010C410U,
    0x8010DEE0U,
    0x801059A0U,
    m345_data_img,
    720U,
    m345_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m345_desc.data_dir, m345_desc.data_nums, m345_desc.data_count);
    if (N64RecompInit(&m345_mem, &m345_cpu, &m345_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m345_desc.game, m345_desc.ovl_id, N64_ABI_KIND_BATTLE, m345_desc.entry_addr);
}
