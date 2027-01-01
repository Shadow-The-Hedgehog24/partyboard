/* Auto-generated N64 overlay runtime glue for MP3 ovl 9 (m309: River Raiders) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m309_files.inc"

extern int m309_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m309_data_img[1568];

static N64RecompCtx m309_mem;
static N64CpuCtx m309_cpu;

static f32 m309_u32_to_f32(u32 u)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = u;
    return cvt.f;
}

/* Fix MP3 Hu3DModelObjUVScroll (0x8001E888) arg shift for river water scroll */
void m309_river_uv_scroll(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 hmf_id;
    f32 u_px;
    f32 v_px;
    s32 tex_w;
    s32 tex_h;
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 ai;

    st = N64AbiStateGet();
    hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u_px = m309_u32_to_f32(ctx->r[5]);
    v_px = m309_u32_to_f32(ctx->r[6]);
    tex_w = (s32)ctx->r[7];
    tex_h = (s32)N64AbiArgStack32(ctx, 4);
    if (tex_w <= 0) {
        tex_w = 32;
    }
    if (tex_h <= 0) {
        tex_h = 32;
    }
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->attribute == NULL) {
        return;
    }
    for (ai = 0; ai < hsf->attributeNum; ai++) {
        hsf->attribute[ai].trans.x = u_px / (f32)tex_w;
        hsf->attribute[ai].trans.y = v_px / (f32)tex_h;
    }
}

static int m309_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x801059A0U) {
        /* Replace black void skybox with bright daytime sky blue */
        Hu3DBGColorSet(92, 180, 248);
    }
    return m309_dispatch(ctx, addr);
}

static const N64OvlDesc m309_desc = {
    N64_GAME_MP3,
    9,
    309,
    DATADIR_M309,
    m309_data_nums,
    M309_DATA_COUNT,
    0x801059A0U,
    0x8010D3B0U,
    0x8010D3B0U,
    0x8010D9D0U,
    0x8010D9D0U,
    0x80110DF0U,
    0x801059A0U,
    m309_data_img,
    1568U,
    m309_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m309_desc.data_dir, m309_desc.data_nums, m309_desc.data_count);
    if (N64RecompInit(&m309_mem, &m309_cpu, &m309_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m309_desc.game, m309_desc.ovl_id, N64_ABI_KIND_1V3, m309_desc.entry_addr);
}
