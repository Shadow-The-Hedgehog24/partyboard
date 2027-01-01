/* Auto-generated N64 overlay runtime glue for MP1 ovl 22 (m122: Skateboard Scamper) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m122_files.inc"

extern int m122_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m122_data_img[784];

static N64RecompCtx m122_mem;
static N64CpuCtx m122_cpu;
static s16 m122_sparkle_timer[4];

static f32 m122_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static u32 m122_f32_bits(f32 v)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = v;
    return cvt.u;
}

static void m122_call_mdl_pos(N64CpuCtx *ctx, s16 hmf_id, f32 x, f32 y, f32 z)
{
    u32 sr2 = ctx->r[2];
    u32 sr4 = ctx->r[4];
    u32 sr5 = ctx->r[5];
    u32 sr6 = ctx->r[6];
    u32 sr7 = ctx->r[7];

    ctx->r[4] = (u32)(s32)hmf_id;
    ctx->r[5] = m122_f32_bits(x);
    ctx->r[6] = m122_f32_bits(y);
    ctx->r[7] = m122_f32_bits(z);
    n64_call_sys(ctx, 0x80025798U);
    ctx->r[2] = sr2;
    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
    ctx->r[6] = sr6;
    ctx->r[7] = sr7;
}

static void m122_call_mdl_scale(N64CpuCtx *ctx, s16 hmf_id, f32 sx, f32 sy, f32 sz)
{
    u32 sr2 = ctx->r[2];
    u32 sr4 = ctx->r[4];
    u32 sr5 = ctx->r[5];
    u32 sr6 = ctx->r[6];
    u32 sr7 = ctx->r[7];

    ctx->r[4] = (u32)(s32)hmf_id;
    ctx->r[5] = m122_f32_bits(sx);
    ctx->r[6] = m122_f32_bits(sy);
    ctx->r[7] = m122_f32_bits(sz);
    n64_call_sys(ctx, 0x80025830U);
    ctx->r[2] = sr2;
    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
    ctx->r[6] = sr6;
    ctx->r[7] = sr7;
}

static void m122_call_mdl_disp(N64CpuCtx *ctx, s16 hmf_id, s32 visible)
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

static void m122_play_coin_sfx(N64CpuCtx *ctx, s32 player_idx)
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

void m122_bridge_cut(N64CpuCtx *ctx, u32 bridge_obj, s32 step)
{
    u32 mdl_arr;
    s16 hmf_id;
    u16 stat;
    f32 ox, oy, oz;
    f32 scale_z, z_shift;

    if (bridge_obj == 0U) {
        return;
    }
    mdl_arr = n64_rd32(ctx, bridge_obj + 0x40U);
    if (mdl_arr == 0U) {
        return;
    }
    hmf_id = (s16)n64_rd16s(ctx, mdl_arr);
    if (hmf_id < 0) {
        return;
    }
    stat = (u16)n64_rd16u(ctx, bridge_obj + 0x00U);
    n64_wr16(ctx, bridge_obj + 0x00U, (u16)(stat | 0x0100U));
    if (step < 0) {
        step = 0;
    }
    if (step > 10) {
        step = 10;
    }
    ox = m122_rd_f32(ctx, bridge_obj + 0x18U);
    oy = m122_rd_f32(ctx, bridge_obj + 0x1CU);
    oz = m122_rd_f32(ctx, bridge_obj + 0x20U);
    scale_z = (step > 0) ? ((f32)step * 0.1f) : 0.0001f;
    z_shift = -((f32)(10 - step) * 50.0f);
    m122_call_mdl_pos(ctx, hmf_id, ox, oy, oz + z_shift);
    m122_call_mdl_scale(ctx, hmf_id, 1.0f, 1.0f, scale_z);
}

void m122_coin_init(N64CpuCtx *ctx, u32 coin_obj)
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
    cx = m122_rd_f32(ctx, coin_obj + 0x18U);
    cy = m122_rd_f32(ctx, coin_obj + 0x1CU);
    cz = m122_rd_f32(ctx, coin_obj + 0x20U);
    coin_hmf = (s16)n64_rd16s(ctx, mdl_arr + 0U);
    spkl_hmf = (s16)n64_rd16s(ctx, mdl_arr + 6U);
    if (coin_hmf >= 0) {
        m122_call_mdl_pos(ctx, coin_hmf, cx, cy, cz);
    }
    if (spkl_hmf >= 0) {
        m122_call_mdl_pos(ctx, spkl_hmf, cx, cy, cz);
        m122_call_mdl_disp(ctx, spkl_hmf, 0);
    }
}

void m122_coins_tick(N64CpuCtx *ctx)
{
    u16 cnt;
    u32 phase;
    s32 i;

    cnt = (u16)n64_rd16u(ctx, 0x800EE984U);
    if (cnt > 4U) {
        cnt = 4U;
    }
    phase = n64_rd32(ctx, 0x800ED430U);

    for (i = 0; i < (s32)cnt; i++) {
        u32 coin_obj = n64_rd32(ctx, 0x800EDE70U + (u32)i * 4U);
        u32 mdl_arr;
        u32 work;
        s16 coin_hmf;
        s16 shad_hmf;
        s16 spkl_hmf;
        u8 active;
        u8 item_type;
        f32 cx, cy, cz;
        s32 p;

        if (coin_obj == 0U) {
            continue;
        }
        mdl_arr = n64_rd32(ctx, coin_obj + 0x40U);
        work = n64_rd32(ctx, coin_obj + 0x50U);
        if (mdl_arr == 0U || work == 0U) {
            continue;
        }
        cx = m122_rd_f32(ctx, coin_obj + 0x18U);
        cy = m122_rd_f32(ctx, coin_obj + 0x1CU);
        cz = m122_rd_f32(ctx, coin_obj + 0x20U);
        coin_hmf = (s16)n64_rd16s(ctx, mdl_arr + 0U);
        shad_hmf = (s16)n64_rd16s(ctx, mdl_arr + 2U);
        spkl_hmf = (s16)n64_rd16s(ctx, mdl_arr + 6U);
        active = (u8)n64_rd8u(ctx, work + 0x54U);
        item_type = (u8)n64_rd8u(ctx, work + 0x52U);

        if (coin_hmf >= 0) {
            m122_call_mdl_pos(ctx, coin_hmf, cx, cy, cz);
        }

        if (m122_sparkle_timer[i] > 0) {
            if (active != 0U) {
                m122_sparkle_timer[i] = 0;
                if (spkl_hmf >= 0) {
                    m122_call_mdl_disp(ctx, spkl_hmf, 0);
                }
            } else {
                m122_sparkle_timer[i]--;
                if (m122_sparkle_timer[i] <= 0 && spkl_hmf >= 0) {
                    m122_call_mdl_disp(ctx, spkl_hmf, 0);
                }
            }
        }

        if (active == 0U || phase != 1U) {
            continue;
        }

        for (p = 0; p < 4; p++) {
            u32 pobj = n64_rd32(ctx, 0x800F3FB0U + (u32)p * 4U);
            f32 px, py, pz, dx, dz;

            if (pobj == 0U) {
                continue;
            }
            px = m122_rd_f32(ctx, pobj + 0x18U);
            py = m122_rd_f32(ctx, pobj + 0x1CU);
            pz = m122_rd_f32(ctx, pobj + 0x20U);
            dx = px - cx;
            if (dx < 0.0f) {
                dx = -dx;
            }
            dz = pz - cz;
            if (dz < 0.0f) {
                dz = -dz;
            }
            if (dx <= 65.0f && dz <= 75.0f && py >= (cy - 180.0f) && py <= (cy + 75.0f)) {
                u32 gwp = 0x800F32B0U + (u32)p * 0x30U;
                u16 cur_mg = (u16)n64_rd16u(ctx, gwp + 0x0AU);
                u16 add_val = (item_type == 6U) ? 5U : 1U;

                n64_wr8(ctx, work + 0x54U, 0U);
                if (coin_hmf >= 0) {
                    m122_call_mdl_disp(ctx, coin_hmf, 0);
                }
                if (shad_hmf >= 0) {
                    m122_call_mdl_disp(ctx, shad_hmf, 0);
                }
                if (spkl_hmf >= 0) {
                    m122_call_mdl_pos(ctx, spkl_hmf, cx, cy, cz);
                    m122_call_mdl_disp(ctx, spkl_hmf, 1);
                    m122_sparkle_timer[i] = 16;
                }
                n64_wr16(ctx, gwp + 0x0AU, (u16)(cur_mg + add_val));
                m122_play_coin_sfx(ctx, p);
                break;
            }
        }
    }
}

static const N64OvlDesc m122_desc = {
    N64_GAME_MP1,
    22,
    122,
    DATADIR_M122,
    m122_data_nums,
    M122_DATA_COUNT,
    0x800F65E0U,
    0x800FDA00U,
    0x800FDA00U,
    0x800FDD10U,
    0x800FDD10U,
    0x800FDD30U,
    0x800F65E0U,
    m122_data_img,
    784U,
    m122_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m122_sparkle_timer[i] = 0;
    }
    N64DataSetup(m122_desc.data_dir, m122_desc.data_nums, m122_desc.data_count);
    if (N64RecompInit(&m122_mem, &m122_cpu, &m122_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m122_desc.game, m122_desc.ovl_id, N64_ABI_KIND_4P, m122_desc.entry_addr);
}
