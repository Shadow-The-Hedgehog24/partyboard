/* Auto-generated N64 overlay runtime glue for MP1 ovl 23 (m123: Box Mountain Mayhem) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m123_files.inc"

extern int m123_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m123_data_img[288];

static N64RecompCtx m123_mem;
static N64CpuCtx m123_cpu;
static s16 m123_sparkle_timer[12];

static f32 m123_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static u32 m123_f32_bits(f32 v)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = v;
    return cvt.u;
}

static void m123_call_mdl_pos(N64CpuCtx *ctx, s16 hmf_id, f32 x, f32 y, f32 z)
{
    u32 sr2 = ctx->r[2];
    u32 sr4 = ctx->r[4];
    u32 sr5 = ctx->r[5];
    u32 sr6 = ctx->r[6];
    u32 sr7 = ctx->r[7];

    ctx->r[4] = (u32)(s32)hmf_id;
    ctx->r[5] = m123_f32_bits(x);
    ctx->r[6] = m123_f32_bits(y);
    ctx->r[7] = m123_f32_bits(z);
    n64_call_sys(ctx, 0x80025798U);
    ctx->r[2] = sr2;
    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
    ctx->r[6] = sr6;
    ctx->r[7] = sr7;
}

static void m123_call_mdl_scale(N64CpuCtx *ctx, s16 hmf_id, f32 sx, f32 sy, f32 sz)
{
    u32 sr2 = ctx->r[2];
    u32 sr4 = ctx->r[4];
    u32 sr5 = ctx->r[5];
    u32 sr6 = ctx->r[6];
    u32 sr7 = ctx->r[7];

    ctx->r[4] = (u32)(s32)hmf_id;
    ctx->r[5] = m123_f32_bits(sx);
    ctx->r[6] = m123_f32_bits(sy);
    ctx->r[7] = m123_f32_bits(sz);
    n64_call_sys(ctx, 0x80025830U);
    ctx->r[2] = sr2;
    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
    ctx->r[6] = sr6;
    ctx->r[7] = sr7;
}

static void m123_call_mdl_disp(N64CpuCtx *ctx, s16 hmf_id, s32 visible)
{
    u32 sr2 = ctx->r[2];
    u32 sr4 = ctx->r[4];
    u32 sr5 = ctx->r[5];
    u32 sr6 = ctx->r[6];

    ctx->r[4] = (u32)(s32)hmf_id;
    ctx->r[5] = 0x4U;
    ctx->r[6] = visible ? 0U : 0x4U;
    n64_call_sys(ctx, 0x800258ECU);
    ctx->r[2] = sr2;
    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
    ctx->r[6] = sr6;
}

static void m123_play_coin_sfx(N64CpuCtx *ctx, s32 player_idx)
{
    u32 sr2 = ctx->r[2];
    u32 sr4 = ctx->r[4];
    u32 sr5 = ctx->r[5];

    ctx->r[4] = 0xFCU;
    n64_call_sys(ctx, 0x800602ACU);
    ctx->r[4] = 0x195U;
    ctx->r[5] = (u32)player_idx;
    n64_call_sys(ctx, 0x80060540U);
    ctx->r[2] = sr2;
    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
}

void m123_coin_tick(N64CpuCtx *ctx, u32 item_obj)
{
    u32 mdl_arr;
    u32 work;
    u16 stat;
    u16 cnt;
    s32 slot;
    s32 i;
    s16 coin_hmf;
    s16 shad_hmf;
    s16 spkl_hmf;
    u8 active;
    u8 item_type;
    f32 ix, iy, iz;
    f32 sx, sy, sz;
    s32 p;

    if (item_obj == 0U) {
        return;
    }
    mdl_arr = n64_rd32(ctx, item_obj + 0x40U);
    work = n64_rd32(ctx, item_obj + 0x50U);
    if (mdl_arr == 0U || work == 0U) {
        return;
    }

    /* Disable default omObjData->model[0] sync so we can lift the 64u billboard
     * center by +32u above floor_y without affecting item bounce physics. */
    stat = (u16)n64_rd16u(ctx, item_obj + 0x00U);
    n64_wr16(ctx, item_obj + 0x00U, (u16)(stat | 0x0100U));

    slot = -1;
    cnt = (u16)n64_rd16u(ctx, 0x800EE984U);
    if (cnt > 12U) {
        cnt = 12U;
    }
    for (i = 0; i < (s32)cnt; i++) {
        if (n64_rd32(ctx, 0x800EDE70U + (u32)i * 4U) == item_obj) {
            slot = i;
            break;
        }
    }

    ix = m123_rd_f32(ctx, item_obj + 0x18U);
    iy = m123_rd_f32(ctx, item_obj + 0x1CU);
    iz = m123_rd_f32(ctx, item_obj + 0x20U);
    sx = m123_rd_f32(ctx, item_obj + 0x30U);
    sy = m123_rd_f32(ctx, item_obj + 0x34U);
    sz = m123_rd_f32(ctx, item_obj + 0x38U);
    coin_hmf = (s16)n64_rd16s(ctx, mdl_arr + 0U);
    shad_hmf = (s16)n64_rd16s(ctx, mdl_arr + 2U);
    spkl_hmf = (s16)n64_rd16s(ctx, mdl_arr + 6U);
    active = (u8)n64_rd8u(ctx, work + 0x54U);
    item_type = (u8)n64_rd8u(ctx, work + 0x52U);

    if (coin_hmf >= 0) {
        m123_call_mdl_pos(ctx, coin_hmf, ix, iy + 32.0f, iz);
        m123_call_mdl_scale(ctx, coin_hmf, sx, sy, sz);
    }

    if (slot >= 0 && m123_sparkle_timer[slot] > 0) {
        if (active != 0U) {
            m123_sparkle_timer[slot] = 0;
            if (spkl_hmf >= 0) {
                m123_call_mdl_disp(ctx, spkl_hmf, 0);
            }
        } else {
            m123_sparkle_timer[slot]--;
            if (m123_sparkle_timer[slot] <= 0 && spkl_hmf >= 0) {
                m123_call_mdl_disp(ctx, spkl_hmf, 0);
            }
        }
    }

    if (active == 0U || n64_rd32(ctx, 0x800ED430U) != 1U) {
        return;
    }

    for (p = 0; p < 4; p++) {
        u32 pobj = n64_rd32(ctx, 0x800F3FB0U + (u32)p * 4U);
        f32 px, py, pz, dx, dz;

        if (pobj == 0U) {
            continue;
        }
        px = m123_rd_f32(ctx, pobj + 0x18U);
        py = m123_rd_f32(ctx, pobj + 0x1CU);
        pz = m123_rd_f32(ctx, pobj + 0x20U);
        dx = px - ix;
        if (dx < 0.0f) {
            dx = -dx;
        }
        dz = pz - iz;
        if (dz < 0.0f) {
            dz = -dz;
        }
        if (dx <= 65.0f && dz <= 65.0f && iy >= (py - 40.0f) && iy <= (py + 140.0f)) {
            u32 gwp = 0x800F32B0U + (u32)p * 0x30U;
            u16 cur_mg = (u16)n64_rd16u(ctx, gwp + 0x0AU);
            u16 add_val = (item_type == 6U) ? 5U : 1U;

            n64_wr8(ctx, work + 0x54U, 0U);
            if (coin_hmf >= 0) {
                m123_call_mdl_disp(ctx, coin_hmf, 0);
            }
            if (shad_hmf >= 0) {
                m123_call_mdl_disp(ctx, shad_hmf, 0);
            }
            if (spkl_hmf >= 0 && slot >= 0) {
                m123_call_mdl_pos(ctx, spkl_hmf, ix, iy + 32.0f, iz);
                m123_call_mdl_disp(ctx, spkl_hmf, 1);
                m123_sparkle_timer[slot] = 16;
            }
            n64_wr16(ctx, gwp + 0x0AU, (u16)(cur_mg + add_val));
            m123_play_coin_sfx(ctx, p);
            break;
        }
    }
}

static const N64OvlDesc m123_desc = {
    N64_GAME_MP1,
    23,
    123,
    DATADIR_M123,
    m123_data_nums,
    M123_DATA_COUNT,
    0x800F65E0U,
    0x800FBFC0U,
    0x800FBFC0U,
    0x800FC0E0U,
    0x800FC0E0U,
    0x800FC290U,
    0x800F65E0U,
    m123_data_img,
    288U,
    m123_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 12; i++) {
        m123_sparkle_timer[i] = 0;
    }
    N64DataSetup(m123_desc.data_dir, m123_desc.data_nums, m123_desc.data_count);
    if (N64RecompInit(&m123_mem, &m123_cpu, &m123_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m123_desc.game, m123_desc.ovl_id, N64_ABI_KIND_4P, m123_desc.entry_addr);
}
