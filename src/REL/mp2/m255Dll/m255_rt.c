/* Auto-generated N64 overlay runtime glue for MP2 ovl 55 (m255: Tile Driver) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m255_files.inc"

extern int m255_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m255_data_img[704];

static N64RecompCtx m255_mem;
static N64CpuCtx m255_cpu;

static const N64OvlDesc m255_desc = {
    N64_GAME_MP2,
    55,
    255,
    DATADIR_M255,
    m255_data_nums,
    M255_DATA_COUNT,
    0x80102800U,
    0x80107940U,
    0x80107940U,
    0x80107C00U,
    0x80107C00U,
    0x80109910U,
    0x80102800U,
    m255_data_img,
    704U,
    m255_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m255_desc.data_dir, m255_desc.data_nums, m255_desc.data_count);
    if (N64RecompInit(&m255_mem, &m255_cpu, &m255_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m255_desc.game, m255_desc.ovl_id, N64_ABI_KIND_4P, m255_desc.entry_addr);
}
