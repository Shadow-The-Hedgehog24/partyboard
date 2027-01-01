/* Auto-generated N64 overlay runtime glue for MP3 ovl 41 (m341: All Fired Up) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m341_files.inc"
#include <math.h>

extern int m341_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m341_data_img[400];

static N64RecompCtx m341_mem;
static N64CpuCtx m341_cpu;

static f32 m341_u32_to_f32(u32 u)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = u;
    return cvt.f;
}

static u32 m341_f32_to_u32(f32 f)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = f;
    return cvt.u;
}

/* Fix All Fired Up player facing & circular arena boundary:
 * 1) Intro writes a rotation matrix via guRotateRPYF into hmf+0x74; clear it
 *    during gameplay so obj->rot.y cleanly drives facing direction.
 * 2) Stage 0x004A0000 relies on stubbed wall collision; clamp alive players
 *    (obj->work[0] == 0) inside radius 640.0 (700.0 floor - 60.0 player rad). */
void m341_player_tick(N64CpuCtx *ctx)
{
    u32 obj_vaddr;
    u32 work_vaddr;
    u32 mdl_arr;
    s16 hmf_id;
    s16 sh_id;
    u32 hmf_tbl;

    obj_vaddr = ctx->r[4];
    if (obj_vaddr == 0U) {
        n64_call_sys(ctx, 0x800DDD94U);
        return;
    }
    work_vaddr = n64_rd32(ctx, obj_vaddr + 0x5CU);
    mdl_arr = n64_rd32(ctx, obj_vaddr + 0x40U);
    hmf_id = (mdl_arr != 0U) ? (s16)n64_rd16s(ctx, mdl_arr) : -1;
    sh_id = (mdl_arr != 0U) ? (s16)n64_rd16s(ctx, mdl_arr + 2U) : -1;
    hmf_tbl = n64_rd32(ctx, 0x800D03F8U);

    if (hmf_tbl != 0U && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
        u32 hbase = hmf_tbl + (u32)hmf_id * N64_HMF_STRIDE;
        u32 nz = 0U;
        u32 bi;

        for (bi = 0U; bi < 64U; bi += 4U) {
            if (n64_rd32(ctx, hbase + 0x74U + bi) != 0U) {
                nz = 1U;
                break;
            }
        }
        if (nz != 0U) {
            if (work_vaddr != 0U && n64_rd32(ctx, obj_vaddr + 0x28U) == 0U) {
                u32 wyaw = n64_rd32(ctx, work_vaddr + 0x3CU);
                n64_wr32(ctx, obj_vaddr + 0x28U, wyaw);
            }
            for (bi = 0U; bi < 64U; bi += 4U) {
                n64_wr32(ctx, hbase + 0x74U + bi, 0U);
            }
        }
    }

    n64_call_sys(ctx, 0x800DDD94U);

    if (n64_rd32(ctx, obj_vaddr + 0x4CU) == 0U) {
        f32 px = m341_u32_to_f32(n64_rd32(ctx, obj_vaddr + 0x18U));
        f32 pz = m341_u32_to_f32(n64_rd32(ctx, obj_vaddr + 0x20U));
        f32 dist = (f32)sqrt((double)(px * px + pz * pz));
        f32 lim = 640.0f;

        if (dist > lim && dist > 0.001f) {
            u32 ux;
            u32 uz;

            px = (px / dist) * lim;
            pz = (pz / dist) * lim;
            ux = m341_f32_to_u32(px);
            uz = m341_f32_to_u32(pz);
            n64_wr32(ctx, obj_vaddr + 0x18U, ux);
            n64_wr32(ctx, obj_vaddr + 0x20U, uz);
            if (hmf_tbl != 0U && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
                u32 hbase = hmf_tbl + (u32)hmf_id * N64_HMF_STRIDE;
                n64_wr32(ctx, hbase + 0x1CU, ux);
                n64_wr32(ctx, hbase + 0x24U, uz);
            }
            if (hmf_tbl != 0U && sh_id >= 0 && sh_id < N64_ABI_HMF_MAX) {
                u32 sbase = hmf_tbl + (u32)sh_id * N64_HMF_STRIDE;
                n64_wr32(ctx, sbase + 0x1CU, ux);
                n64_wr32(ctx, sbase + 0x24U, uz);
            }
        }
    }
}

static const N64OvlDesc m341_desc = {
    N64_GAME_MP3,
    41,
    341,
    DATADIR_M341,
    m341_data_nums,
    M341_DATA_COUNT,
    0x801059A0U,
    0x80109930U,
    0x80109930U,
    0x80109AC0U,
    0x80109AC0U,
    0x80109C60U,
    0x801059A0U,
    m341_data_img,
    400U,
    m341_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m341_desc.data_dir, m341_desc.data_nums, m341_desc.data_count);
    if (N64RecompInit(&m341_mem, &m341_cpu, &m341_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m341_desc.game, m341_desc.ovl_id, N64_ABI_KIND_BATTLE, m341_desc.entry_addr);
}
