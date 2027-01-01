/* Auto-generated N64 overlay runtime glue for MP2 ovl 29 (m229: Speed Hockey) */
#include "n64mg/n64_abi.h"
#include "game/gamework_data.h"
#include "datadir_enum.h"
#include "m229_files.inc"

extern int m229_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m229_data_img[1728];

static N64RecompCtx m229_mem;
static N64CpuCtx m229_cpu;

/* MP2 asymmetric 2v2 expects GWPlayer[i].group in {0,1} (team 0) and {2,3} (team 1). */
void m229_fix_2v2_groups(N64CpuCtx *ctx)
{
    s32 i;
    u8 t0 = 0U;
    u8 t1 = 2U;

    for (i = 0; i < 4; i++) {
        u8 grp = (GWPlayerCfg[i].group != 0) ? t1++ : t0++;
        n64_wr8(ctx, 0x800FD2C0U + (u32)i * 0x34U, grp);
    }
}

static const N64OvlDesc m229_desc = {
    N64_GAME_MP2,
    29,
    229,
    DATADIR_M229,
    m229_data_nums,
    M229_DATA_COUNT,
    0x80102800U,
    0x801065E0U,
    0x801065E0U,
    0x80106CA0U,
    0x80106CA0U,
    0x80106EE0U,
    0x80102800U,
    m229_data_img,
    1728U,
    m229_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m229_desc.data_dir, m229_desc.data_nums, m229_desc.data_count);
    if (N64RecompInit(&m229_mem, &m229_cpu, &m229_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m229_desc.game, m229_desc.ovl_id, N64_ABI_KIND_2V2, m229_desc.entry_addr);
}
