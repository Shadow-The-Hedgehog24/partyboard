/* Auto-generated N64 overlay runtime glue for MP2 ovl 8 (m208: Lava Tile Isle) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m208_files.inc"

extern int m208_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m208_data_img[736];

static N64RecompCtx m208_mem;
static N64CpuCtx m208_cpu;

static const N64OvlDesc m208_desc = {
    N64_GAME_MP2,
    8,
    208,
    DATADIR_M208,
    m208_data_nums,
    M208_DATA_COUNT,
    0x80102800U,
    0x8010A1B0U,
    0x8010A1B0U,
    0x8010A490U,
    0x8010A490U,
    0x8010A620U,
    0x80102800U,
    m208_data_img,
    736U,
    m208_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m208_desc.data_dir, m208_desc.data_nums, m208_desc.data_count);
    if (N64RecompInit(&m208_mem, &m208_cpu, &m208_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m208_desc.game, m208_desc.ovl_id, N64_ABI_KIND_4P, m208_desc.entry_addr);
}
