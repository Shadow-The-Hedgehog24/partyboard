/* Auto-generated N64 overlay runtime glue for MP2 ovl 31 (m231: Dungeon Dash) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m231_files.inc"

extern int m231_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m231_data_img[2384];

static N64RecompCtx m231_mem;
static N64CpuCtx m231_cpu;

static const N64OvlDesc m231_desc = {
    N64_GAME_MP2,
    31,
    231,
    DATADIR_M231,
    m231_data_nums,
    M231_DATA_COUNT,
    0x80102800U,
    0x8010A6E0U,
    0x8010A6E0U,
    0x8010B030U,
    0x8010B030U,
    0x8010B2F0U,
    0x80102800U,
    m231_data_img,
    2384U,
    m231_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m231_desc.data_dir, m231_desc.data_nums, m231_desc.data_count);
    if (N64RecompInit(&m231_mem, &m231_cpu, &m231_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m231_desc.game, m231_desc.ovl_id, N64_ABI_KIND_2V2, m231_desc.entry_addr);
}
