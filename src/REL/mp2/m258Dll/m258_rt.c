/* Auto-generated N64 overlay runtime glue for MP2 ovl 58 (m258: Torpedo Targets) */
#include "n64mg/n64_abi.h"
#include "game/gamework_data.h"
#include "datadir_enum.h"
#include "m258_files.inc"

extern int m258_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m258_data_img[432];

static N64RecompCtx m258_mem;
static N64CpuCtx m258_cpu;

/* MP2 asymmetric 2v2 (Torpedo Targets): 0,2=Pilot, 1,3=Gunner. */
void m258_fix_2v2_groups(N64CpuCtx *ctx)
{
    s32 i;
    u8 t0 = 0U;
    u8 t1 = 2U;

    for (i = 0; i < 4; i++) {
        u8 grp = (GWPlayerCfg[i].group != 0) ? t1++ : t0++;
        n64_wr8(ctx, 0x800FD2C0U + (u32)i * 0x34U, grp);
    }
}

static const N64OvlDesc m258_desc = {
    N64_GAME_MP2,
    58,
    258,
    DATADIR_M258,
    m258_data_nums,
    M258_DATA_COUNT,
    0x80102800U,
    0x80109260U,
    0x80109260U,
    0x80109410U,
    0x80109410U,
    0x801094A0U,
    0x80102800U,
    m258_data_img,
    432U,
    m258_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m258_desc.data_dir, m258_desc.data_nums, m258_desc.data_count);
    if (N64RecompInit(&m258_mem, &m258_cpu, &m258_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m258_desc.game, m258_desc.ovl_id, N64_ABI_KIND_2V2, m258_desc.entry_addr);
}
