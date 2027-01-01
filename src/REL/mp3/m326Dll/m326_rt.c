/* Auto-generated N64 overlay runtime glue for MP3 ovl 26 (m326: Locked Out) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m326_files.inc"

extern int m326_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m326_data_img[1136];

static N64RecompCtx m326_mem;
static N64CpuCtx m326_cpu;

static s32 m326_pickup_frame[4];

static f32 m326_u32_to_f32(u32 u)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = u;
    return cvt.f;
}

static u32 m326_f32_to_u32(f32 f)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = f;
    return cvt.u;
}

/* Guard Round 3 door model lookup if 0x003B000F is absent from m326.bin */
void m326_door_model_create(N64CpuCtx *ctx)
{
    if (ctx->r[4] == 0x003B000FU && N64ModelDataNumQuiet(0x003B000F) < 0) {
        ctx->r[4] = 0x003B000EU;
    }
    n64_call_sys(ctx, 0x8000B108U);
}

/* Fix Mp3PlayerStatusGet (0x800E4A90): return 0x00200000 while picking up a key
 * (advancing motTime 0..20 so pickup triggers at ~15.0 and completes at 20.0)
 * and 0x8000 while hit/stunned so rivals can knock a held key loose. */
void m326_player_status_get(N64CpuCtx *ctx)
{
    N64AbiState *st;
    u32 obj_vaddr;
    u32 work_vaddr;
    u32 work2_vaddr;
    s32 p_idx;
    u32 status;
    u8 picking;

    obj_vaddr = ctx->r[4];
    n64_call_sys(ctx, 0x800E4A90U);
    status = ctx->r[2];
    if (obj_vaddr == 0U) {
        return;
    }
    work_vaddr = n64_rd32(ctx, obj_vaddr + 0x5CU);
    p_idx = (s32)n64_rd32(ctx, obj_vaddr + 0x4CU);
    if (p_idx < 0 || p_idx >= 4) {
        p_idx = 0;
    }
    /* Per-player custom work2 struct sits at 0x8010A5A4 + p_idx * 0x48 */
    work2_vaddr = 0x8010A5A4U + (u32)p_idx * 0x48U;
    picking = (u8)n64_rd8u(ctx, work2_vaddr + 0x26U);
    if (picking != 0U) {
        u32 mdl_arr = n64_rd32(ctx, obj_vaddr + 0x40U);
        s16 hmf_id = (mdl_arr != 0U) ? (s16)n64_rd16s(ctx, mdl_arr) : -1;
        u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
        u32 mot_tbl = n64_rd32(ctx, 0x800CCF58U);

        m326_pickup_frame[p_idx]++;
        if (m326_pickup_frame[p_idx] > 20) {
            m326_pickup_frame[p_idx] = 20;
        }
        if (hmf_tbl != 0U && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
            u32 hbase = hmf_tbl + (u32)hmf_id * N64_HMF_STRIDE;
            u32 mot_id = n64_rd8u(ctx, hbase + 0x02U);
            n64_wr32(ctx, hbase + 0x40U, m326_f32_to_u32((f32)m326_pickup_frame[p_idx]));
            if (mot_tbl != 0U) {
                n64_wr16(ctx, mot_tbl + mot_id * 24U + 0x02U, 20U);
            }
        }
        status |= 0x00200000U;
    } else {
        m326_pickup_frame[p_idx] = 0;
    }
    if (work_vaddr != 0U) {
        u16 cur_m = (u16)(n64_rd16u(ctx, work_vaddr + 0xDAU) & 0x3FFFU);
        u16 st50 = (u16)n64_rd16u(ctx, work_vaddr + 0x50U);
        if (cur_m == 0x1EU || cur_m == 0x1FU || (st50 & 0x0010U) != 0U) {
            status |= 0x8000U;
        }
    }
    st = N64AbiStateGet();
    (void)st;
    ctx->r[2] = status;
}

/* Fix Mp3PlayerTick (0x800DDD94) for Locked Out:
 * - Suppress A-button jump (lib_mode 1) while keeping B-button punch active.
 * - Zero stale guRotateRPYF matrix (hmf+0x74) once player returns to normal state.
 * - Clamp player X/Z inside room walls ([-600,600] x [-615,615]) while doors are locked. */
void m326_player_tick(N64CpuCtx *ctx)
{
    u32 obj_vaddr;
    u32 work_vaddr;
    u32 work2_vaddr;
    s32 p_idx;
    s8 pad;
    u16 saved_down;
    u8 saved_mode;
    s16 state_3c;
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
    p_idx = (s32)n64_rd32(ctx, obj_vaddr + 0x4CU);
    if (p_idx < 0 || p_idx >= 4) {
        p_idx = 0;
    }
    work2_vaddr = 0x8010A5A4U + (u32)p_idx * 0x48U;
    state_3c = (s16)n64_rd16s(ctx, work2_vaddr + 0x3CU);
    pad = (work_vaddr != 0U) ? (s8)n64_rd8s(ctx, work_vaddr + 0x57U) : (s8)-1;
    saved_down = 0U;
    saved_mode = (u8)n64_rd8u(ctx, 0x800EB739U);
    if (pad >= 0 && pad < 4) {
        saved_down = (u16)n64_rd16u(ctx, 0x800D5558U + (u32)pad * 2U);
        n64_wr16(ctx, 0x800D5558U + (u32)pad * 2U, (u16)(saved_down & ~(0x8000U | 0x2000U)));
    }
    /* Allow B punch while A/Z jump is masked out */
    n64_wr8(ctx, 0x800EB739U, 0U);

    mdl_arr = n64_rd32(ctx, obj_vaddr + 0x40U);
    hmf_id = (mdl_arr != 0U) ? (s16)n64_rd16s(ctx, mdl_arr) : -1;
    sh_id = (mdl_arr != 0U) ? (s16)n64_rd16s(ctx, mdl_arr + 2U) : -1;
    hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
    if (state_3c == 0 && hmf_tbl != 0U && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
        u32 hbase = hmf_tbl + (u32)hmf_id * N64_HMF_STRIDE;
        u32 bi;
        for (bi = 0U; bi < 64U; bi += 4U) {
            n64_wr32(ctx, hbase + 0x74U + bi, 0U);
        }
    }

    n64_call_sys(ctx, 0x800DDD94U);

    n64_wr8(ctx, 0x800EB739U, saved_mode);
    if (pad >= 0 && pad < 4) {
        n64_wr16(ctx, 0x800D5558U + (u32)pad * 2U, saved_down);
    }

    if (state_3c == 0) {
        f32 px = m326_u32_to_f32(n64_rd32(ctx, obj_vaddr + 0x18U));
        f32 pz = m326_u32_to_f32(n64_rd32(ctx, obj_vaddr + 0x20U));
        f32 pl_rad = (work_vaddr != 0U) ? m326_u32_to_f32(n64_rd32(ctx, work_vaddr + 0x48U)) : 40.0f;
        f32 lim_x;
        f32 lim_z;
        s32 clamped = 0;

        if (pl_rad < 20.0f || pl_rad > 80.0f) {
            pl_rad = 40.0f;
        }
        lim_x = 600.0f - pl_rad;
        lim_z = 615.0f - pl_rad;
        if (px < -lim_x) { px = -lim_x; clamped = 1; }
        if (px > lim_x) { px = lim_x; clamped = 1; }
        if (pz < -lim_z) { pz = -lim_z; clamped = 1; }
        if (pz > lim_z) { pz = lim_z; clamped = 1; }
        if (clamped) {
            u32 ux = m326_f32_to_u32(px);
            u32 uz = m326_f32_to_u32(pz);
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

/* Fix stubbed Hu3DModelBoneMtxCompute (0x80016B00) when dropping a key:
 * write a valid local hand-offset matrix into ctx->r[7] instead of stack garbage. */
void m326_drop_bone_mtx(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[7];
    u32 i;

    if (dst == 0U) {
        return;
    }
    for (i = 0U; i < 64U; i += 4U) {
        n64_wr32(ctx, dst + i, 0U);
    }
    n64_wr32(ctx, dst + 0x00U, 0x3F800000U);
    n64_wr32(ctx, dst + 0x14U, 0x3F800000U);
    n64_wr32(ctx, dst + 0x28U, 0x3F800000U);
    n64_wr32(ctx, dst + 0x3CU, 0x3F800000U);
    n64_wr32(ctx, dst + 0x30U, m326_f32_to_u32(0.0f));
    n64_wr32(ctx, dst + 0x34U, m326_f32_to_u32(40.0f));
    n64_wr32(ctx, dst + 0x38U, m326_f32_to_u32(25.0f));
}

static int m326_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    s32 i;

    if (addr == 0x801059A0U) {
        for (i = 0; i < 4; i++) {
            m326_pickup_frame[i] = 0;
        }
    }
    return m326_dispatch(ctx, addr);
}

static const N64OvlDesc m326_desc = {
    N64_GAME_MP3,
    26,
    326,
    DATADIR_M326,
    m326_data_nums,
    M326_DATA_COUNT,
    0x801059A0U,
    0x8010A110U,
    0x8010A110U,
    0x8010A580U,
    0x8010A580U,
    0x8010A710U,
    0x801059A0U,
    m326_data_img,
    1136U,
    m326_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m326_desc.data_dir, m326_desc.data_nums, m326_desc.data_count);
    if (N64RecompInit(&m326_mem, &m326_cpu, &m326_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m326_desc.game, m326_desc.ovl_id, N64_ABI_KIND_BATTLE, m326_desc.entry_addr);
}
