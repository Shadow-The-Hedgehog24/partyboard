/* Auto-generated N64 overlay runtime glue for MP3 ovl 58 (m358: Fowl Play) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m358_files.inc"
#include <math.h>

extern int m358_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m358_data_img[2656];

static N64RecompCtx m358_mem;
static N64CpuCtx m358_cpu;
static s32 m358_grab_ticks[4];

static f32 m358_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static void m358_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = val;
    n64_wr32(ctx, addr, cvt.u);
}

/* Fix #1: fn_80105BEC calls 0x8004B340 (N64Abi_omOutView) after m358 has already
 * configured 2 split-screen cameras via CamCreate(2) + ScissorSet + ViewportSet.
 * N64Abi_omOutView clears st->cam_multi_used = 0, causing N64Abi_omOutViewMulti on
 * frame 1 to call N64CameraMultiInit(2) -> Hu3DCameraCreate(3), wiping both viewports
 * and scissors back to fullscreen so both screens overlap and draw double characters.
 * Preserve st->cam_multi_used across this call. */
void m358_om_out_view(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    s32 saved_multi = (st != NULL) ? st->cam_multi_used : 0;

    n64_call_sys(ctx, 0x8004B340U);
    if (st != NULL) {
        st->cam_multi_used = saved_multi;
    }
}

/* Fix #2 & #3:
 * (a) Temporarily clear lib_mode (0x800EB739) around mp3_player_tick so Batch 6's
 *     lib_mode == 0 gate does not block A-button Jump and B-button Grab in this duel.
 * (b) Compute actual horizontal speed each tick and write it to work_vaddr + 0x40U
 *     so fn_80105E4C (which reads work->0x40 >= 0.1) rotates each split-screen camera
 *     smoothly behind its player.
 * (c) Track B-button ground punch/grab frames so hmf->0x40 hits the [16.0, 20.0]
 *     chicken-pickup window reliably. */
void m358_player_tick(N64CpuCtx *ctx)
{
    u32 obj_vaddr;
    u32 work_vaddr;
    u8 saved_mode;
    f32 px0;
    f32 pz0;
    f32 px1;
    f32 pz1;
    f32 spd;
    s32 pidx;

    obj_vaddr = ctx->r[4];
    px0 = (obj_vaddr != 0U) ? m358_rd_f32(ctx, obj_vaddr + 0x18U) : 0.0f;
    pz0 = (obj_vaddr != 0U) ? m358_rd_f32(ctx, obj_vaddr + 0x20U) : 0.0f;

    saved_mode = (u8)n64_rd8u(ctx, 0x800EB739U);
    n64_wr8(ctx, 0x800EB739U, 0U);
    n64_call_sys(ctx, 0x800DDD94U);
    n64_wr8(ctx, 0x800EB739U, saved_mode);

    if (obj_vaddr == 0U) {
        return;
    }
    work_vaddr = n64_rd32(ctx, obj_vaddr + 0x5CU);
    if (work_vaddr == 0U) {
        return;
    }
    px1 = m358_rd_f32(ctx, obj_vaddr + 0x18U);
    pz1 = m358_rd_f32(ctx, obj_vaddr + 0x20U);
    spd = (f32)sqrt((double)((px1 - px0) * (px1 - px0) + (pz1 - pz0) * (pz1 - pz0)));
    m358_wr_f32(ctx, work_vaddr + 0x40U, spd);

    pidx = (s32)n64_rd8s(ctx, work_vaddr + 0x59U);
    if (pidx >= 0 && pidx < 4) {
        u16 cur_m = (u16)(n64_rd16u(ctx, work_vaddr + 0xDAU) & 0x3FFFU);
        u32 mot_bits = n64_rd32(ctx, work_vaddr + 0x5CU);
        if ((mot_bits & 0x40U) != 0U || cur_m == 5U || cur_m == 0x11U) {
            m358_grab_ticks[pidx]++;
            if (m358_grab_ticks[pidx] >= 2 && m358_grab_ticks[pidx] <= 10) {
                u32 hmf_base = n64_rd32(ctx, 0x800D03F8U);
                u32 mdl_ptr = n64_rd32(ctx, obj_vaddr + 0x40U);
                if (hmf_base != 0U && mdl_ptr != 0U) {
                    s16 hmf_id = (s16)n64_rd16s(ctx, mdl_ptr);
                    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
                        u32 h = hmf_base + (u32)hmf_id * N64_HMF_STRIDE;
                        f32 mt = m358_rd_f32(ctx, h + 0x40U);
                        if (mt < 16.0f || mt > 20.0f) {
                            m358_wr_f32(ctx, h + 0x40U, 17.0f);
                        }
                    }
                }
            }
        } else {
            m358_grab_ticks[pidx] = 0;
        }
    }
}

/* Fix #4: mp3_player_status_get (0x800E4A90) only reads work+0x50U and omits bit 0x40U
 * from work+0x5CU (mot_bits for ground punch/grab), which m358 checks at 0x801086BC
 * before calling fn_8010A738(player_obj, 1) to pick up the chicken. Include bit 0x40U. */
void m358_player_status_get(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];

    n64_call_sys(ctx, 0x800E4A90U);
    if (obj_vaddr != 0U) {
        u32 work_vaddr = n64_rd32(ctx, obj_vaddr + 0x5CU);
        if (work_vaddr != 0U) {
            u32 mot_bits = n64_rd32(ctx, work_vaddr + 0x5CU);
            u16 cur_m = (u16)(n64_rd16u(ctx, work_vaddr + 0xDAU) & 0x3FFFU);
            if ((mot_bits & 0x40U) != 0U || cur_m == 5U || cur_m == 0x11U) {
                ctx->r[2] |= 0x40U;
            }
        }
    }
}

static const N64OvlDesc m358_desc = {
    N64_GAME_MP3,
    58,
    358,
    DATADIR_M358,
    m358_data_nums,
    M358_DATA_COUNT,
    0x801059A0U,
    0x8010E7A0U,
    0x8010E7A0U,
    0x8010F200U,
    0x8010F200U,
    0x8010F440U,
    0x801059A0U,
    m358_data_img,
    2656U,
    m358_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m358_grab_ticks[i] = 0;
    }
    N64DataSetup(m358_desc.data_dir, m358_desc.data_nums, m358_desc.data_count);
    if (N64RecompInit(&m358_mem, &m358_cpu, &m358_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m358_desc.game, m358_desc.ovl_id, N64_ABI_KIND_DUEL, m358_desc.entry_addr);
}
