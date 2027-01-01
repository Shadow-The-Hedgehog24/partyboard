/* N64 overlay runtime glue for MP2 ovl 22 (m222: Filet Relay) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m222_files.inc"

extern int m222_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m222_data_img[2560];

static N64RecompCtx m222_mem;
static N64CpuCtx m222_cpu;
static s32 m222_col_tagged;

void m222_sync_cam(N64CpuCtx *ctx, u32 cam_work)
{
    s16 cam_idx;
    s16 pt_idx;
    u32 pt_off;
    u32 eye_x, eye_y, eye_z;
    u32 tgt_x, tgt_y, tgt_z;
    u32 sp_save, r4_save, r5_save, r6_save, r7_save, r31_save;
    u32 buf;

    if (cam_work < 0x80000000U || cam_work >= 0xC0000000U) {
        return;
    }
    cam_idx = (s16)n64_rd16s(ctx, cam_work + 0x04U);
    if (cam_idx < 0 || cam_idx >= N64_CAM_MAX) {
        return;
    }
    pt_idx = (s16)n64_rd16s(ctx, cam_work + 0x06U);
    if (pt_idx < 0 || pt_idx >= 8) {
        pt_idx = 0;
    }
    pt_off = cam_work + (u32)pt_idx * 12U;
    eye_x = n64_rd32(ctx, pt_off + 0x08U);
    eye_y = n64_rd32(ctx, pt_off + 0x0CU);
    eye_z = n64_rd32(ctx, pt_off + 0x10U);
    tgt_x = n64_rd32(ctx, cam_work + 0x68U);
    tgt_y = n64_rd32(ctx, cam_work + 0x6CU);
    tgt_z = n64_rd32(ctx, cam_work + 0x70U);

    sp_save = ctx->r[29];
    r4_save = ctx->r[4];
    r5_save = ctx->r[5];
    r6_save = ctx->r[6];
    r7_save = ctx->r[7];
    r31_save = ctx->r[31];

    ctx->r[29] = sp_save - 0x30U;
    buf = ctx->r[29];
    n64_wr32(ctx, buf + 0x00U, eye_x);
    n64_wr32(ctx, buf + 0x04U, eye_y);
    n64_wr32(ctx, buf + 0x08U, eye_z);
    n64_wr32(ctx, buf + 0x0CU, 0U);
    n64_wr32(ctx, buf + 0x10U, 0x3F800000U);
    n64_wr32(ctx, buf + 0x14U, 0U);
    n64_wr32(ctx, buf + 0x18U, tgt_x);
    n64_wr32(ctx, buf + 0x1CU, tgt_y);
    n64_wr32(ctx, buf + 0x20U, tgt_z);

    ctx->r[4] = (u32)(s32)cam_idx;
    ctx->r[5] = buf + 0x00U;
    ctx->r[6] = buf + 0x0CU;
    ctx->r[7] = buf + 0x18U;
    n64_call_sys(ctx, 0x80020260U);

    ctx->r[29] = sp_save;
    ctx->r[4] = r4_save;
    ctx->r[5] = r5_save;
    ctx->r[6] = r6_save;
    ctx->r[7] = r7_save;
    ctx->r[31] = r31_save;
}

void m222_tag_col_polys(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 i;
    s32 tagged_any = 0;

    if (m222_col_tagged) {
        return;
    }
    st = N64AbiStateGet();
    if (st == NULL) {
        return;
    }
    for (i = 0; i < N64_ABI_HMF_MAX; i++) {
        N64AbiHmf *hmf = &st->hmfs[i];
        u32 t;

        if (!hmf->used || hmf->col_poly_cnt == 0U ||
            hmf->col_vtx_vaddr == 0U || hmf->col_poly_vaddr == 0U) {
            continue;
        }
        for (t = 0U; t < (u32)hmf->col_poly_cnt; t++) {
            u32 po = hmf->col_poly_vaddr + t * 8U;
            u16 i0 = (u16)n64_rd16u(ctx, po + 2U);
            u16 i1 = (u16)n64_rd16u(ctx, po + 4U);
            u16 i2 = (u16)n64_rd16u(ctx, po + 6U);
            u32 v0p = hmf->col_vtx_vaddr + (u32)i0 * 6U;
            u32 v1p = hmf->col_vtx_vaddr + (u32)i1 * 6U;
            u32 v2p = hmf->col_vtx_vaddr + (u32)i2 * 6U;
            f32 x0 = (f32)(s16)n64_rd16s(ctx, v0p + 0U);
            f32 y0 = (f32)(s16)n64_rd16s(ctx, v0p + 2U);
            f32 z0 = (f32)(s16)n64_rd16s(ctx, v0p + 4U);
            f32 ax = (f32)(s16)n64_rd16s(ctx, v1p + 0U) - x0;
            f32 ay = (f32)(s16)n64_rd16s(ctx, v1p + 2U) - y0;
            f32 az = (f32)(s16)n64_rd16s(ctx, v1p + 4U) - z0;
            f32 bx = (f32)(s16)n64_rd16s(ctx, v2p + 0U) - x0;
            f32 by = (f32)(s16)n64_rd16s(ctx, v2p + 2U) - y0;
            f32 bz = (f32)(s16)n64_rd16s(ctx, v2p + 4U) - z0;
            f32 nx = ay * bz - az * by;
            f32 ny = az * bx - ax * bz;
            f32 nz = ax * by - ay * bx;
            f32 len2 = nx * nx + ny * ny + nz * nz;

            if (len2 > 1e-4f) {
                /* |ny|/len < 0.5 <=> ny*ny < 0.25 * len2 -> steep wall */
                if ((ny * ny) < (0.25f * len2)) {
                    n64_wr16(ctx, po, 0x4300U);
                } else {
                    n64_wr16(ctx, po, 0x4000U);
                }
            }
        }
        tagged_any = 1;
    }
    if (tagged_any) {
        m222_col_tagged = 1;
    }
}

static const N64OvlDesc m222_desc = {
    N64_GAME_MP2,
    22,
    222,
    DATADIR_M222,
    m222_data_nums,
    M222_DATA_COUNT,
    0x80102800U,
    0x80108C70U,
    0x80108C70U,
    0x80109670U,
    0x80109670U,
    0x80109720U,
    0x80102800U,
    m222_data_img,
    2560U,
    m222_dispatch
};

void ObjectSetup(void)
{
    m222_col_tagged = 0;
    N64DataSetup(m222_desc.data_dir, m222_desc.data_nums, m222_desc.data_count);
    if (N64RecompInit(&m222_mem, &m222_cpu, &m222_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m222_desc.game, m222_desc.ovl_id, N64_ABI_KIND_1V3, m222_desc.entry_addr);
}
