/* Auto-generated N64 overlay runtime glue for MP2 ovl 13 (m213: Hot BOB-OMB) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m213_files.inc"

extern int m213_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m213_data_img[848];

static N64RecompCtx m213_mem;
static N64CpuCtx m213_cpu;
static s32 m213_smoke_age[3];

static f32 m213_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union { u32 u; f32 f; } v;
    v.u = n64_rd32(ctx, addr);
    return v.f;
}

static void m213_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union { u32 u; f32 f; } v;
    v.f = val;
    n64_wr32(ctx, addr, v.u);
}

/* Reset explosion smoke animation & alpha when spawned at fn_80104E34. */
void m213_smoke_start(N64CpuCtx *ctx, s32 hmf_id)
{
    N64AbiState *st = N64AbiStateGet();
    u32 hbase;
    s16 mp4_mdl;

    m213_smoke_age[0] = 1;
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    hbase = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    m213_wr_f32(ctx, hbase + 0x40U, 0.0f);
    m213_wr_f32(ctx, hbase + 0x44U, 1.0f);
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl >= 0) {
        Hu3DModelTPLvlSet(mp4_mdl, 1.0f);
        Hu3DMotionTimeSet(mp4_mdl, 0.0f);
        Hu3DMotionSpeedSet(mp4_mdl, 1.0f);
    }
}

/* Advance and fade active explosion smoke so it fades out smoothly even if no new bomb spawns. */
void m213_smoke_tick(N64CpuCtx *ctx, s32 idx, s32 hmf_id)
{
    N64AbiState *st = N64AbiStateGet();
    u32 hbase;
    u32 attr;
    s16 mp4_mdl;
    f32 spd;
    f32 cur;
    f32 dur = 36.0f;
    f32 alpha;

    if (idx < 0 || idx >= 3 || st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    hbase = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    attr = n64_rd32(ctx, hbase + 0x08U);
    if ((attr & 4U) != 0U) {
        m213_smoke_age[idx] = 0;
        return;
    }
    spd = m213_rd_f32(ctx, hbase + 0x44U);
    if (spd <= 0.0f && m213_smoke_age[idx] == 0) {
        return;
    }
    m213_smoke_age[idx]++;
    cur = m213_rd_f32(ctx, hbase + 0x40U);
    if ((f32)m213_smoke_age[idx] > cur) {
        cur = (f32)m213_smoke_age[idx];
        m213_wr_f32(ctx, hbase + 0x40U, cur);
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl >= 0) {
        if (cur >= dur) {
            alpha = 0.0f;
            /* Ensure hmf+0x40 exceeds MotionLenGet so game hides the smoke cleanly. */
            m213_wr_f32(ctx, hbase + 0x40U, 999.0f);
            m213_smoke_age[idx] = 0;
        } else if (cur > dur * 0.45f) {
            alpha = 1.0f - (cur - dur * 0.45f) / (dur * 0.55f);
            if (alpha < 0.0f) {
                alpha = 0.0f;
            }
        } else {
            alpha = 1.0f;
        }
        Hu3DModelTPLvlSet(mp4_mdl, alpha);
    }
}

static const N64OvlDesc m213_desc = {
    N64_GAME_MP2,
    13,
    213,
    DATADIR_M213,
    m213_data_nums,
    M213_DATA_COUNT,
    0x80102800U,
    0x80106B10U,
    0x80106B10U,
    0x80106E60U,
    0x80106E60U,
    0x80107030U,
    0x80102800U,
    m213_data_img,
    848U,
    m213_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m213_desc.data_dir, m213_desc.data_nums, m213_desc.data_count);
    if (N64RecompInit(&m213_mem, &m213_cpu, &m213_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m213_desc.game, m213_desc.ovl_id, N64_ABI_KIND_BATTLE, m213_desc.entry_addr);
}
