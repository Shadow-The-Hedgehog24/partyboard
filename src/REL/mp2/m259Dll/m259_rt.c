/* Auto-generated N64 overlay runtime glue for MP2 ovl 59 (m259: Destruction Duet) */
#include "n64mg/n64_abi.h"
#include "game/gamework_data.h"
#include "game/pad.h"
#include "datadir_enum.h"
#include "m259_files.inc"
#include "math.h"

extern int m259_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m259_data_img[1584];

static N64RecompCtx m259_mem;
static N64CpuCtx m259_cpu;
static u8 m259_prev_atk[4];

static f32 m259_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union { u32 u; f32 f; } v;
    v.u = n64_rd32(ctx, addr);
    return v.f;
}

static void m259_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union { u32 u; f32 f; } v;
    v.f = val;
    n64_wr32(ctx, addr, v.u);
}

/* Enforce solid cylinder bounds around the Bowser statues (0x0010 bounds are skipped
 * by mp2_stage_wall_collision) and invoke fn_80107F48 (player cb[6]) on attacks. */
void m259_statue_tick(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    s16 state;
    s32 p, s;

    if (st == NULL) {
        return;
    }
    state = (s16)n64_rd16s(ctx, 0x80108B92U);
    for (p = 0; p < 4; p++) {
        u32 pobj = n64_rd32(ctx, 0x800FFFD8U + (u32)p * 4U);
        u32 pwork;
        f32 px, py, pz;
        s32 attacking = 0;
        u8 atk_now = 0U;

        if (pobj == 0U) {
            continue;
        }
        pwork = n64_rd32(ctx, pobj + 0x50U);
        if (pwork == 0U) {
            continue;
        }
        px = m259_rd_f32(ctx, pobj + 0x18U);
        py = m259_rd_f32(ctx, pobj + 0x1CU);
        pz = m259_rd_f32(ctx, pobj + 0x20U);

        /* Detect punch / kick / hip-drop from human pad or MP2 player attack state */
        if (!GWPlayerCfg[p].iscom) {
            s32 pad = GWPlayerCfg[p].pad_idx;
            if (pad >= 0 && pad < 4) {
                u16 down = HuPadBtnDown[pad];
                if ((down & PAD_BUTTON_B) != 0U ||
                    ((down & PAD_BUTTON_A) != 0U && py > 15.0f)) {
                    atk_now = 1U;
                }
            }
        }
        if (n64_rd8u(ctx, pwork + 0xF0U) != 0U ||
            (n64_rd16u(ctx, pwork + 0x00U) & 0x000CU) != 0U) {
            atk_now = 1U;
        }
        if (atk_now != 0U && m259_prev_atk[p] == 0U) {
            attacking = 1;
        }
        m259_prev_atk[p] = atk_now;

        for (s = 0; s < 4; s++) {
            u32 sobj = n64_rd32(ctx, 0x80108B60U + (u32)s * 4U);
            u32 swork;
            s32 team = s & 1;
            f32 hp = m259_rd_f32(ctx, 0x80108B04U + (u32)team * 4U);
            f32 sx, sy, sz, dx, dz, d2, dist;
            f32 rad = 95.0f;

            if (sobj == 0U || hp <= 0.0f) {
                continue;
            }
            swork = n64_rd32(ctx, sobj + 0x50U);
            if (swork == 0U) {
                continue;
            }
            sx = m259_rd_f32(ctx, sobj + 0x18U);
            sy = m259_rd_f32(ctx, sobj + 0x1CU);
            sz = m259_rd_f32(ctx, sobj + 0x20U);
            if (py > sy + 240.0f) {
                continue;
            }
            dx = px - sx;
            dz = pz - sz;
            d2 = dx * dx + dz * dz;
            if (d2 < rad * rad) {
                dist = (f32)sqrt((double)d2);
                if (dist < 0.01f) {
                    dx = 0.0f;
                    dz = 1.0f;
                    dist = 1.0f;
                }
                px = sx + (dx / dist) * rad;
                pz = sz + (dz / dist) * rad;
                m259_wr_f32(ctx, pobj + 0x18U, px);
                m259_wr_f32(ctx, pobj + 0x20U, pz);
                {
                    u32 mdl_arr = n64_rd32(ctx, pobj + 0x40U);
                    if (mdl_arr != 0U) {
                        s16 hid = (s16)n64_rd16s(ctx, mdl_arr);
                        if (hid >= 0 && hid < N64_ABI_HMF_MAX && st->hmfs[hid].used) {
                            u32 hbase = st->hmf_pool_vaddr + (u32)hid * N64_HMF_STRIDE;
                            m259_wr_f32(ctx, hbase + 0x1CU, px);
                            m259_wr_f32(ctx, hbase + 0x24U, pz);
                        }
                    }
                }
            }
            if (attacking && state == 1 && d2 < 185.0f * 185.0f &&
                (s16)n64_rd16s(ctx, 0x80108B1AU + (u32)p * 2U) <= 0) {
                u32 sr4 = ctx->r[4];
                u32 sr5 = ctx->r[5];
                u32 sr31 = ctx->r[31];
                ctx->r[4] = pobj;
                ctx->r[5] = swork;
                ctx->r[31] = 0x80107F48U;
                m259_dispatch(ctx, 0x80107F48U);
                ctx->r[4] = sr4;
                ctx->r[5] = sr5;
                ctx->r[31] = sr31;
                attacking = 0;
                break;
            }
        }
    }
}

static const N64OvlDesc m259_desc = {
    N64_GAME_MP2,
    59,
    259,
    DATADIR_M259,
    m259_data_nums,
    M259_DATA_COUNT,
    0x80102800U,
    0x80108420U,
    0x80108420U,
    0x80108A50U,
    0x80108A50U,
    0x80108BF0U,
    0x80102800U,
    m259_data_img,
    1584U,
    m259_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m259_desc.data_dir, m259_desc.data_nums, m259_desc.data_count);
    if (N64RecompInit(&m259_mem, &m259_cpu, &m259_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m259_desc.game, m259_desc.ovl_id, N64_ABI_KIND_2V2, m259_desc.entry_addr);
}
