/* Auto-generated N64 overlay runtime glue for MP2 ovl 53 (m253: Looney Lumberjacks) */
#include "n64mg/n64_abi.h"
#include "game/gamework_data.h"
#include "datadir_enum.h"
#include "m253_files.inc"

extern int m253_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m253_data_img[2336];

static N64RecompCtx m253_mem;
static N64CpuCtx m253_cpu;

/* Initialize N64 default Vp scale/trans (0x800C98C4 / 0x800C990C) so fn_801049C0
 * does not copy zeros and collapse the 3D viewport to 0x0, and set 2v2 groups {0,1,2,3}. */
void m253_init_env(N64CpuCtx *ctx)
{
    s32 i;
    u8 t0 = 0U;
    u8 t1 = 2U;

    /* Scale = (640.0f, 480.0f, 511.0f), Trans = (640.0f, 480.0f, 511.0f) */
    n64_wr32(ctx, 0x800C98C4U, 0x44200000U);
    n64_wr32(ctx, 0x800C98C8U, 0x43F00000U);
    n64_wr32(ctx, 0x800C98CCU, 0x43FF8000U);
    n64_wr32(ctx, 0x800C990CU, 0x44200000U);
    n64_wr32(ctx, 0x800C9910U, 0x43F00000U);
    n64_wr32(ctx, 0x800C9914U, 0x43FF8000U);

    for (i = 0; i < 4; i++) {
        u8 grp = (GWPlayerCfg[i].group != 0) ? t1++ : t0++;
        n64_wr8(ctx, 0x800FD2C0U + (u32)i * 0x34U, grp);
    }
}

static const N64OvlDesc m253_desc = {
    N64_GAME_MP2,
    53,
    253,
    DATADIR_M253,
    m253_data_nums,
    M253_DATA_COUNT,
    0x80102800U,
    0x8010A610U,
    0x8010A610U,
    0x8010AF30U,
    0x8010AF30U,
    0x8010B060U,
    0x80102800U,
    m253_data_img,
    2336U,
    m253_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m253_desc.data_dir, m253_desc.data_nums, m253_desc.data_count);
    if (N64RecompInit(&m253_mem, &m253_cpu, &m253_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m253_desc.game, m253_desc.ovl_id, N64_ABI_KIND_2V2, m253_desc.entry_addr);
}
