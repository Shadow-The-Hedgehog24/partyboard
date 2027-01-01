/* Auto-generated N64 overlay runtime glue for MP2 ovl 30 (m230: Cake Factory) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m230_files.inc"

extern int m230_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m230_data_img[864];

static N64RecompCtx m230_mem;
static N64CpuCtx m230_cpu;

static void m230_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union { u32 u; f32 f; } v;
    v.f = val;
    n64_wr32(ctx, addr, v.u);
}

/* Populate local "item_hook" hand offset matrix for Hu3DModelSubObjMtxEval (0x80023554)
 * so grabbed cakes/strawberries sit in the character's hands instead of at (0,0,0). */
void m230_eval_item_hook(N64CpuCtx *ctx, u32 out_mtx)
{
    s32 i;

    if (out_mtx == 0U) {
        return;
    }
    for (i = 0; i < 16; i++) {
        m230_wr_f32(ctx, out_mtx + (u32)i * 4U, ((i % 5) == 0) ? 1.0f : 0.0f);
    }
    /* Local hand offset (fn_801035E8 multiplies by player world mtx and subtracts y=20, adds z=6) */
    m230_wr_f32(ctx, out_mtx + 0x30U, 0.0f);
    m230_wr_f32(ctx, out_mtx + 0x34U, 68.0f);
    m230_wr_f32(ctx, out_mtx + 0x38U, 36.0f);
    m230_wr_f32(ctx, out_mtx + 0x3CU, 1.0f);
}

/* Clear any lingering PAUSE bit after MotionShiftSet in end-sequence states 0xC/0xD. */
void m230_unpause_mot(N64CpuCtx *ctx, s32 hmf_id)
{
    N64AbiState *st = N64AbiStateGet();
    u32 hbase;
    u32 attr;
    s16 mp4_mdl;

    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    hbase = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    attr = n64_rd32(ctx, hbase + 0x08U);
    n64_wr32(ctx, hbase + 0x08U, (attr & ~0x00000004U));
    m230_wr_f32(ctx, hbase + 0x44U, 1.0f);
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl >= 0) {
        N64HmfMotionFlagSet(mp4_mdl, 7, 2);
        Hu3DMotionSpeedSet(mp4_mdl, 1.0f);
    }
}

static const N64OvlDesc m230_desc = {
    N64_GAME_MP2,
    30,
    230,
    DATADIR_M230,
    m230_data_nums,
    M230_DATA_COUNT,
    0x80102800U,
    0x80107A30U,
    0x80107A30U,
    0x80107D90U,
    0x80107D90U,
    0x80108070U,
    0x80102800U,
    m230_data_img,
    864U,
    m230_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m230_desc.data_dir, m230_desc.data_nums, m230_desc.data_count);
    if (N64RecompInit(&m230_mem, &m230_cpu, &m230_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m230_desc.game, m230_desc.ovl_id, N64_ABI_KIND_2V2, m230_desc.entry_addr);
}
