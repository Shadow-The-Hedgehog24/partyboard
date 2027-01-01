/* N64 overlay runtime glue for MP2 ovl 47 (m247: Skateboard Scamper) */
#include "n64mg/n64_abi.h"
#include "game/audio.h"
#include "datadir_enum.h"
#include "m247_files.inc"

extern int m247_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m247_data_img[672];

static N64RecompCtx m247_mem;
static N64CpuCtx m247_cpu;
static s32 m247_win_seq_played;
static s16 m247_sparkle_timer[4];

static f32 m247_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static u32 m247_f32_bits(f32 v)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = v;
    return cvt.u;
}

static void m247_call_mdl_pos(N64CpuCtx *ctx, s16 hmf_id, f32 x, f32 y, f32 z)
{
    u32 sr2 = ctx->r[2];
    u32 sr4 = ctx->r[4];
    u32 sr5 = ctx->r[5];
    u32 sr6 = ctx->r[6];
    u32 sr7 = ctx->r[7];

    ctx->r[4] = (u32)(s32)hmf_id;
    ctx->r[5] = m247_f32_bits(x);
    ctx->r[6] = m247_f32_bits(y);
    ctx->r[7] = m247_f32_bits(z);
    n64_call_sys(ctx, 0x80029714U);
    ctx->r[2] = sr2;
    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
    ctx->r[6] = sr6;
    ctx->r[7] = sr7;
}

static void m247_call_mdl_disp(N64CpuCtx *ctx, s16 hmf_id, s32 visible)
{
    u32 sr2 = ctx->r[2];
    u32 sr4 = ctx->r[4];
    u32 sr5 = ctx->r[5];
    u32 sr6 = ctx->r[6];

    ctx->r[4] = (u32)(s32)hmf_id;
    ctx->r[5] = 0x4U;
    ctx->r[6] = visible ? 0U : 0x4U;
    n64_call_sys(ctx, 0x800298A4U);
    ctx->r[2] = sr2;
    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
    ctx->r[6] = sr6;
}

void m247_play_win_seq_once(N64CpuCtx *ctx)
{
    u32 sr4;

    if (m247_win_seq_played) {
        return;
    }
    m247_win_seq_played = 1;
    sr4 = ctx->r[4];
    ctx->r[4] = 0x51U;
    n64_call_sys(ctx, 0x80079390U);
    ctx->r[4] = sr4;
}

void m247_coin_init(N64CpuCtx *ctx, u32 coin_obj)
{
    u32 mdl_arr;
    s16 coin_hmf;
    s16 spkl_hmf;
    f32 cx, cy, cz;

    if (coin_obj == 0U) {
        return;
    }
    mdl_arr = n64_rd32(ctx, coin_obj + 0x40U);
    if (mdl_arr == 0U) {
        return;
    }
    cx = m247_rd_f32(ctx, coin_obj + 0x18U);
    cy = m247_rd_f32(ctx, coin_obj + 0x1CU);
    cz = m247_rd_f32(ctx, coin_obj + 0x20U);
    coin_hmf = (s16)n64_rd16s(ctx, mdl_arr + 0U);
    spkl_hmf = (s16)n64_rd16s(ctx, mdl_arr + 6U);
    if (coin_hmf >= 0) {
        m247_call_mdl_pos(ctx, coin_hmf, cx, cy, cz);
    }
    if (spkl_hmf >= 0) {
        m247_call_mdl_pos(ctx, spkl_hmf, cx, cy, cz);
        m247_call_mdl_disp(ctx, spkl_hmf, 0);
    }
}

void m247_coin_tick(N64CpuCtx *ctx, u32 coin_obj)
{
    u32 mdl_arr;
    u32 work;
    u32 lane_ptr;
    s32 lane_idx;
    s16 coin_hmf;
    s16 shad_hmf;
    s16 spkl_hmf;
    u8 active;
    f32 cx, cy, cz;
    s32 p;

    if (coin_obj == 0U) {
        return;
    }
    mdl_arr = n64_rd32(ctx, coin_obj + 0x40U);
    work = n64_rd32(ctx, coin_obj + 0x50U);
    if (mdl_arr == 0U || work == 0U) {
        return;
    }
    cx = m247_rd_f32(ctx, coin_obj + 0x18U);
    cy = m247_rd_f32(ctx, coin_obj + 0x1CU);
    cz = m247_rd_f32(ctx, coin_obj + 0x20U);
    coin_hmf = (s16)n64_rd16s(ctx, mdl_arr + 0U);
    shad_hmf = (s16)n64_rd16s(ctx, mdl_arr + 2U);
    spkl_hmf = (s16)n64_rd16s(ctx, mdl_arr + 6U);
    active = (u8)n64_rd8u(ctx, work + 0x54U);

    lane_idx = -1;
    lane_ptr = n64_rd32(ctx, work + 0xA8U);
    if (lane_ptr != 0U) {
        u32 lv = n64_rd32(ctx, lane_ptr);
        if (lv < 4U) {
            lane_idx = (s32)lv;
        }
    }

    if (coin_hmf >= 0) {
        m247_call_mdl_pos(ctx, coin_hmf, cx, cy, cz);
    }

    if (lane_idx >= 0 && m247_sparkle_timer[lane_idx] > 0) {
        if (active != 0U) {
            m247_sparkle_timer[lane_idx] = 0;
            if (spkl_hmf >= 0) {
                m247_call_mdl_disp(ctx, spkl_hmf, 0);
            }
        } else {
            m247_sparkle_timer[lane_idx]--;
            if (m247_sparkle_timer[lane_idx] <= 0 && spkl_hmf >= 0) {
                m247_call_mdl_disp(ctx, spkl_hmf, 0);
            }
        }
    }

    if (active == 0U || n64_rd32(ctx, 0x800F8FD0U) != 1U) {
        return;
    }

    for (p = 0; p < 4; p++) {
        u32 pobj = n64_rd32(ctx, 0x800FFFD8U + (u32)p * 4U);
        f32 px, py, pz, dx, dz;

        if (pobj == 0U) {
            continue;
        }
        px = m247_rd_f32(ctx, pobj + 0x18U);
        py = m247_rd_f32(ctx, pobj + 0x1CU);
        pz = m247_rd_f32(ctx, pobj + 0x20U);
        dx = px - cx;
        if (dx < 0.0f) {
            dx = -dx;
        }
        dz = pz - cz;
        if (dz < 0.0f) {
            dz = -dz;
        }
        if (dx <= 55.0f && dz <= 55.0f && py >= (cy - 140.0f) && py <= (cy + 55.0f)) {
            u32 gwp = 0x800FD2C0U + (u32)p * 0x34U;
            u16 cur_mg = (u16)n64_rd16u(ctx, gwp + 0x0AU);

            n64_wr8(ctx, work + 0x54U, 0U);
            if (coin_hmf >= 0) {
                m247_call_mdl_disp(ctx, coin_hmf, 0);
            }
            if (shad_hmf >= 0) {
                m247_call_mdl_disp(ctx, shad_hmf, 0);
            }
            if (spkl_hmf >= 0 && lane_idx >= 0) {
                m247_call_mdl_pos(ctx, spkl_hmf, cx, cy, cz);
                m247_call_mdl_disp(ctx, spkl_hmf, 1);
                m247_sparkle_timer[lane_idx] = 16;
            }
            n64_wr16(ctx, gwp + 0x0AU, (u16)(cur_mg + 1U));
            HuAudFXPlay(7);
            break;
        }
    }
}

static const N64OvlDesc m247_desc = {
    N64_GAME_MP2,
    47,
    247,
    DATADIR_M247,
    m247_data_nums,
    M247_DATA_COUNT,
    0x80102800U,
    0x80108AF0U,
    0x80108AF0U,
    0x80108D90U,
    0x80108D90U,
    0x80108DB0U,
    0x80102800U,
    m247_data_img,
    672U,
    m247_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    m247_win_seq_played = 0;
    for (i = 0; i < 4; i++) {
        m247_sparkle_timer[i] = 0;
    }
    N64DataSetup(m247_desc.data_dir, m247_desc.data_nums, m247_desc.data_count);
    if (N64RecompInit(&m247_mem, &m247_cpu, &m247_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m247_desc.game, m247_desc.ovl_id, N64_ABI_KIND_4P, m247_desc.entry_addr);
}
