/* Auto-generated N64 overlay runtime glue for MP3 ovl 43 (m343: Three Door Monty) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m343_files.inc"

extern int m343_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m343_data_img[1312];

static N64RecompCtx m343_mem;
static N64CpuCtx m343_cpu;

static ANIMDATA *m343_target_anm[3];
static ANIMDATA *m343_bg_anm;       /* 0x804C0003: 320x192 castle + 3 bridges (Y=49..241) */
static ANIMDATA *m343_top_anm;      /* 0x804C0004: 320x52 castle top (Y=0..52) */
static ANIMDATA *m343_pillar_anm[2];/* 0x804C0005..6: 8x32 archway side strips */
static s16 m343_bridge_hook_mdl = -1;
static s16 m343_zwall_hook_mdl = -1;
static s16 m343_top_hook_mdl = -1;

/* World-space sign tracking: 4 players x 3 signs (A/B/Z) */
static u32 m343_sign_player_obj[4];
static s16 m343_sign_hmf[4][3];
static s32 m343_sign_count;

static f32 m343_u32_to_f32(u32 u)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = u;
    return cvt.f;
}

static ANIMDATA *m343_load_atb(s32 n64_id)
{
    s32 dnum = N64ModelDataNumQuiet(n64_id);
    void *raw = (dnum >= 0) ? HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL) : NULL;

    return (raw != NULL) ? HuSprAnimRead(raw) : NULL;
}

static void m343_draw_ortho_atb(ANIMDATA *anm, f32 x0, f32 y0, f32 x1, f32 y1)
{
    ANIMBMP *bmp;
    GXTexObj tex;
    Mtx44 proj;
    Mtx mv;

    if (anm == NULL || anm->bmp == NULL || anm->bmpNum <= 0) {
        return;
    }
    bmp = &anm->bmp[0];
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
    GXPosition3f32(x0, y0, -1.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(x1, y0, -1.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(x1, y1, -1.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(x0, y1, -1.0f);
    GXTexCoord2f32(0.0f, 1.0f);
    GXEnd();
}

static void m343_restore_gx(void)
{
    if (Hu3DCameraNo >= 0 && Hu3DCameraNo < HU3D_CAM_MAX) {
        HU3DCAMERA *cam = &Hu3DCamera[Hu3DCameraNo];
        Mtx44 proj;
        MTXPerspective(proj, cam->fov, cam->aspect, cam->nnear, cam->ffar);
        GXSetProjection(proj, GX_PERSPECTIVE);
        GXSetViewport(cam->viewportX, cam->viewportY, cam->viewportW, cam->viewportH,
            cam->viewportNear, cam->viewportFar);
    }
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_TRUE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
}

/* Cam 0, Layer 7: Draw 0x804C0003 (castle + 3 bridges + grass, Y=49..241) AFTER 3D water
 * (0x004C000D) so water only shows through the transparent moat cutouts and the 3 bridges
 * appear cleanly beneath Toad, Koopa, and Boo. */
static void m343_bridge_hook_cb(HU3DMODEL *model, Mtx mtx)
{
    (void)model;
    (void)mtx;
    if (m343_bg_anm != NULL) {
        m343_draw_ortho_atb(m343_bg_anm, 0.0f, 98.0f, 640.0f, 482.0f);
        m343_restore_gx();
    }
}

/* Cam 1, Layer 0: Write depth-only castle facade wall at z=-772 leaving 3 doorway openings
 * at x = -345 +/- 74, 0 +/- 74, +345 +/- 74 (y = 0..184) so NPCs walking inside the castle
 * behind the solid wall are naturally occluded by hardware GX Z-buffer. */
static void m343_zwall_quad(f32 x0, f32 x1, f32 y0, f32 y1, f32 z)
{
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(x0, y0, z);
    GXPosition3f32(x1, y0, z);
    GXPosition3f32(x1, y1, z);
    GXPosition3f32(x0, y1, z);
    GXEnd();
}

static void m343_zwall_hook_cb(HU3DMODEL *model, Mtx mtx)
{
    (void)model;
    (void)mtx;
    GXLoadPosMtxImm(Hu3DCameraMtx, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_FALSE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    /* Left outer wall, 2 pillars between doors, right outer wall, and upper lintel */
    m343_zwall_quad(-1400.0f, -419.0f, -50.0f, 700.0f, -772.0f);
    m343_zwall_quad(-271.0f,   -74.0f, -50.0f, 700.0f, -772.0f);
    m343_zwall_quad(  74.0f,   271.0f, -50.0f, 700.0f, -772.0f);
    m343_zwall_quad( 419.0f,  1400.0f, -50.0f, 700.0f, -772.0f);
    m343_zwall_quad(-1400.0f, 1400.0f, 184.0f, 700.0f, -772.0f);
    m343_restore_gx();
}

/* Cam 1, Layer 7: Draw 0x804C0004 (castle parapet top, Y=0..52) and 0x804C0005/6
 * (archway side strips at (99,51) and (212,51)) in front of NPCs. */
static void m343_top_hook_cb(HU3DMODEL *model, Mtx mtx)
{
    (void)model;
    (void)mtx;
    if (m343_top_anm != NULL) {
        m343_draw_ortho_atb(m343_top_anm, 0.0f, 0.0f, 640.0f, 104.0f);
    }
    if (m343_pillar_anm[0] != NULL) {
        m343_draw_ortho_atb(m343_pillar_anm[0], 198.0f, 102.0f, 214.0f, 166.0f);
    }
    if (m343_pillar_anm[1] != NULL) {
        m343_draw_ortho_atb(m343_pillar_anm[1], 424.0f, 102.0f, 440.0f, 166.0f);
    }
    m343_restore_gx();
}

/* Replace the 3 gfxBg GfxHookCreate calls (0x8001AC8C) with properly layered Hu3D hooks. */
void m343_gfx_hook_init(N64CpuCtx *ctx)
{
    if (m343_bg_anm == NULL) {
        m343_bg_anm = m343_load_atb(0x804C0003);
    }
    if (m343_top_anm == NULL) {
        m343_top_anm = m343_load_atb(0x804C0004);
    }
    if (m343_pillar_anm[0] == NULL) {
        m343_pillar_anm[0] = m343_load_atb(0x804C0005);
    }
    if (m343_pillar_anm[1] == NULL) {
        m343_pillar_anm[1] = m343_load_atb(0x804C0006);
    }
    if (m343_bridge_hook_mdl < 0) {
        m343_bridge_hook_mdl = Hu3DHookFuncCreate(m343_bridge_hook_cb);
        if (m343_bridge_hook_mdl >= 0) {
            Hu3DModelCameraSet(m343_bridge_hook_mdl, HU3D_CAM0);
            Hu3DModelLayerSet(m343_bridge_hook_mdl, 7);
        }
    }
    if (m343_zwall_hook_mdl < 0) {
        m343_zwall_hook_mdl = Hu3DHookFuncCreate(m343_zwall_hook_cb);
        if (m343_zwall_hook_mdl >= 0) {
            Hu3DModelCameraSet(m343_zwall_hook_mdl, HU3D_CAM1);
            Hu3DModelLayerSet(m343_zwall_hook_mdl, 0);
        }
    }
    if (m343_top_hook_mdl < 0) {
        m343_top_hook_mdl = Hu3DHookFuncCreate(m343_top_hook_cb);
        if (m343_top_hook_mdl >= 0) {
            Hu3DModelCameraSet(m343_top_hook_mdl, HU3D_CAM1);
            Hu3DModelLayerSet(m343_top_hook_mdl, 7);
        }
    }
    ctx->r[2] = 0xFFFFFFFFU;
}

/* Swap target picture bitmap (bmp[1], 40x40 on 0x004C000E) from 0x804C0000..0x804C0002
 * (Toad / Koopa / Boo) replacing stubbed Hu3DAnimCreateFromPtr (0x800323CC). */
void m343_target_tex_set(N64CpuCtx *ctx)
{
    N64AbiState *st;
    u32 data_ptr;
    u32 tex_ptr;
    s32 tex_idx;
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
    tex_ptr = ctx->r[5];
    tex_idx = -1;
    for (i = 0; i < 3; i++) {
        if (n64_rd32(ctx, 0x8010D238U + (u32)(i * 4)) == tex_ptr && tex_ptr != 0U) {
            tex_idx = i;
            break;
        }
    }
    if (tex_idx < 0 || tex_idx >= 3) {
        return;
    }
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
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->bitmap == NULL || hsf->bitmapNum < 2) {
        return;
    }
    if (m343_target_anm[tex_idx] == NULL) {
        m343_target_anm[tex_idx] = m343_load_atb(0x804C0000 + tex_idx);
    }
    if (m343_target_anm[tex_idx] == NULL || m343_target_anm[tex_idx]->bmp == NULL ||
        m343_target_anm[tex_idx]->bmpNum <= 0) {
        return;
    }
    sb = &m343_target_anm[tex_idx]->bmp[0];
    db = &hsf->bitmap[1];
    db->dataFmt = 5;
    db->pixSize = 16;
    db->sizeX = sb->sizeX;
    db->sizeY = sb->sizeY;
    db->data = sb->data;
    GXInvalidateTexAll();
}

/* Track all 3 answer signs (A/B/Z) per player in world space instead of attaching all 3
 * to the single "item_hook" slot (which overwrote A and B with Z and rotated signs sideways). */
void m343_sign_attach(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 sign_hmf;
    s16 parent_hmf;
    s32 pi;
    s32 si;
    u32 pobj;

    sign_hmf = (s16)(ctx->r[4] & 0xFFFFU);
    parent_hmf = (s16)(ctx->r[5] & 0xFFFFU);
    pobj = ctx->r[18];
    ctx->r[2] = 0U;
    (void)parent_hmf;

    /* Find or allocate player entry */
    pi = -1;
    for (si = 0; si < m343_sign_count; si++) {
        if (m343_sign_player_obj[si] == pobj) {
            pi = si;
            break;
        }
    }
    if (pi < 0 && m343_sign_count < 4) {
        pi = m343_sign_count++;
        m343_sign_player_obj[pi] = pobj;
        m343_sign_hmf[pi][0] = -1;
        m343_sign_hmf[pi][1] = -1;
        m343_sign_hmf[pi][2] = -1;
    }
    if (pi >= 0) {
        for (si = 0; si < 3; si++) {
            if (m343_sign_hmf[pi][si] < 0) {
                m343_sign_hmf[pi][si] = sign_hmf;
                break;
            }
        }
    }
    /* Make sign double-sided (NOCULL) so button graphic is always crisp facing camera */
    st = N64AbiStateGet();
    if (st != NULL && sign_hmf >= 0 && sign_hmf < N64_ABI_HMF_MAX && st->hmfs[sign_hmf].used) {
        s16 mp4_mdl = st->hmfs[sign_hmf].mp4_mdl;
        if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
            HSFDATA *hsf = Hu3DData[mp4_mdl].hsf;
            if (hsf != NULL && hsf != (HSFDATA *)-1 && hsf->material != NULL) {
                s32 mi;
                for (mi = 0; mi < hsf->materialNum; mi++) {
                    hsf->material[mi].flags |= HSF_MATERIAL_NOCULL;
                }
            }
        }
    }
}

static void m343_signs_sync(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 pi;
    s32 si;

    st = N64AbiStateGet();
    if (st == NULL || st->hmf_pool_vaddr == 0U) {
        return;
    }
    for (pi = 0; pi < m343_sign_count; pi++) {
        u32 pobj = m343_sign_player_obj[pi];
        f32 px, py, pz;

        if (pobj == 0U) {
            continue;
        }
        px = m343_u32_to_f32(n64_rd32(ctx, pobj + 0x18U));
        py = m343_u32_to_f32(n64_rd32(ctx, pobj + 0x1CU));
        pz = m343_u32_to_f32(n64_rd32(ctx, pobj + 0x20U));
        for (si = 0; si < 3; si++) {
            s16 sh = m343_sign_hmf[pi][si];
            if (sh >= 0 && sh < N64_ABI_HMF_MAX && st->hmfs[sh].used) {
                u32 sbase = st->hmf_pool_vaddr + (u32)sh * N64_HMF_STRIDE;
                u32 attr = n64_rd32(ctx, sbase + 0x18U);
                s16 mp4_mdl = st->hmfs[sh].mp4_mdl;
                /* Clear hook bit 0x4000 so N64AbiSyncOut uses our world pos/rot */
                if ((attr & 0x4000U) != 0U) {
                    attr &= ~0x4000U;
                    n64_wr32(ctx, sbase + 0x18U, attr);
                }
                if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
                    /* Sign geometry extends along +Z [-15..89.8], flat in X-Z:
                     * rx = -90 stands stick upright (+Z -> +Y) and faces board toward camera. */
                    n64_wr_f32(ctx, sbase + 0x1CU, px);
                    n64_wr_f32(ctx, sbase + 0x20U, py + 88.0f);
                    n64_wr_f32(ctx, sbase + 0x24U, pz + 30.0f);
                    n64_wr_f32(ctx, sbase + 0x28U, -90.0f);
                    n64_wr_f32(ctx, sbase + 0x2CU, 0.0f);
                    n64_wr_f32(ctx, sbase + 0x30U, 0.0f);
                    Hu3DModelPosSet(mp4_mdl, px, py + 88.0f, pz + 30.0f);
                    Hu3DModelRotSet(mp4_mdl, -90.0f, 0.0f, 0.0f);
                    if ((attr & 4U) != 0U) {
                        Hu3DModelAttrSet(mp4_mdl, HU3D_ATTR_DISPOFF);
                    } else {
                        Hu3DModelAttrReset(mp4_mdl, HU3D_ATTR_DISPOFF);
                    }
                }
            }
        }
    }
}

static int m343_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    s32 i;
    int ret;

    if (addr == 0x801059A0U) {
        for (i = 0; i < 3; i++) {
            m343_target_anm[i] = NULL;
        }
        m343_bg_anm = NULL;
        m343_top_anm = NULL;
        m343_pillar_anm[0] = NULL;
        m343_pillar_anm[1] = NULL;
        m343_bridge_hook_mdl = -1;
        m343_zwall_hook_mdl = -1;
        m343_top_hook_mdl = -1;
        m343_sign_count = 0;
        for (i = 0; i < 4; i++) {
            m343_sign_player_obj[i] = 0U;
            m343_sign_hmf[i][0] = -1;
            m343_sign_hmf[i][1] = -1;
            m343_sign_hmf[i][2] = -1;
        }
    }
    ret = m343_dispatch(ctx, addr);
    if (m343_sign_count > 0 && addr == 0x80107384U) {
        m343_signs_sync(ctx);
    }
    return ret;
}

static const N64OvlDesc m343_desc = {
    N64_GAME_MP3,
    43,
    343,
    DATADIR_M343,
    m343_data_nums,
    M343_DATA_COUNT,
    0x801059A0U,
    0x8010CD10U,
    0x8010CD10U,
    0x8010D230U,
    0x8010D230U,
    0x8010EC60U,
    0x801059A0U,
    m343_data_img,
    1312U,
    m343_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m343_desc.data_dir, m343_desc.data_nums, m343_desc.data_count);
    if (N64RecompInit(&m343_mem, &m343_cpu, &m343_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m343_desc.game, m343_desc.ovl_id, N64_ABI_KIND_BATTLE, m343_desc.entry_addr);
}
