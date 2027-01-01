/* Auto-generated N64 overlay runtime glue for MP2 ovl 57 (m257: BOWSER's Big Blast) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m257_files.inc"

extern int m257_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m257_data_img[592];

static N64RecompCtx m257_mem;
static N64CpuCtx m257_cpu;

static f32 m257_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union { u32 u; f32 f; } v;
    v.u = n64_rd32(ctx, addr);
    return v.f;
}

static void m257_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union { u32 u; f32 f; } v;
    v.f = val;
    n64_wr32(ctx, addr, v.u);
}

/* Move plunger billboards forward from z=125 to z=188 so they render cleanly in
 * front of the background pipes (z=172.6) rather than intersecting behind them. */
void m257_fix_plunger_z(N64CpuCtx *ctx, s32 hmf_id)
{
    N64AbiState *st = N64AbiStateGet();
    u32 hbase;

    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    hbase = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    m257_wr_f32(ctx, hbase + 0x24U, 188.0f);
}

/* Keep paused plunger anim billboards from auto-advancing in n64_abi_common.c:1749
 * (which checks eattr & 8 without checking PAUSE bit 1). */
void m257_sync_plunger_pause(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    u32 anim_tbl;
    s32 i;

    if (st == NULL) {
        return;
    }
    anim_tbl = n64_rd32(ctx, 0x800F86D8U);
    if (anim_tbl == 0U) {
        return;
    }
    for (i = 0; i < 5; i++) {
        u32 e = anim_tbl + (u32)i * 36U;
        u16 eattr = (u16)n64_rd16u(ctx, e + 0x10U);
        s16 hid = (s16)n64_rd16s(ctx, e + 0x00U);
        if ((eattr & 1U) != 0U) {
            if ((eattr & 8U) != 0U) {
                n64_wr16(ctx, e + 0x10U, (u16)(eattr & ~8U));
            }
            n64_wr16(ctx, e + 0x04U, 0U);
            if (hid >= 0 && hid < N64_ABI_HMF_MAX && st->hmfs[hid].used) {
                s16 mdl = st->hmfs[hid].mp4_mdl;
                if (mdl >= 0 && mdl < HU3D_MODEL_MAX && Hu3DData[mdl].hookData != NULL) {
                    HU3DPARTICLE *pp = (HU3DPARTICLE *)Hu3DData[mdl].hookData;
                    pp->animBank = 0;
                    pp->animTime = 0.0f;
                }
            }
        } else {
            if ((eattr & 8U) == 0U) {
                n64_wr16(ctx, e + 0x10U, (u16)(eattr | 8U));
            }
        }
    }
}

/* Drive reverse-playback motion time during lever-push state 3 (hmf+0x44 = -1.0f)
 * so hmf+0x40 counts down below 1.0f and never softlocks CPU/player lever pushes. */
void m257_tick_rev_push(N64CpuCtx *ctx, s32 hmf_id)
{
    N64AbiState *st = N64AbiStateGet();
    u32 hbase;
    f32 cur;
    s16 mp4_mdl;

    m257_sync_plunger_pause(ctx);
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    hbase = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    cur = m257_rd_f32(ctx, hbase + 0x40U);
    cur -= 0.85f;
    if (cur < 0.0f) {
        cur = 0.0f;
    }
    m257_wr_f32(ctx, hbase + 0x40U, cur);
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl >= 0) {
        Hu3DMotionTimeSet(mp4_mdl, cur);
    }
}

static const N64OvlDesc m257_desc = {
    N64_GAME_MP2,
    57,
    257,
    DATADIR_M257,
    m257_data_nums,
    M257_DATA_COUNT,
    0x80102800U,
    0x80107AD0U,
    0x80107AD0U,
    0x80107D20U,
    0x80107D20U,
    0x80107D80U,
    0x80102800U,
    m257_data_img,
    592U,
    m257_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m257_desc.data_dir, m257_desc.data_nums, m257_desc.data_count);
    if (N64RecompInit(&m257_mem, &m257_cpu, &m257_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m257_desc.game, m257_desc.ovl_id, N64_ABI_KIND_BATTLE, m257_desc.entry_addr);
}
