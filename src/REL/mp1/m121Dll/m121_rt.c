/* Auto-generated N64 overlay runtime glue for MP1 ovl 21 (m121: Coin Block Bash) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m121_files.inc"

extern int m121_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m121_data_img[2512];

static N64RecompCtx m121_mem;
static N64CpuCtx m121_cpu;

static const N64OvlDesc m121_desc = {
    N64_GAME_MP1,
    21,
    121,
    DATADIR_M121,
    m121_data_nums,
    M121_DATA_COUNT,
    0x800F65E0U,
    0x80101B20U,
    0x80101B20U,
    0x801024F0U,
    0x801024F0U,
    0x801032A0U,
    0x800F65E0U,
    m121_data_img,
    2512U,
    m121_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m121_desc.data_dir, m121_desc.data_nums, m121_desc.data_count);
    if (N64RecompInit(&m121_mem, &m121_cpu, &m121_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m121_desc.game, m121_desc.ovl_id, N64_ABI_KIND_1V3, m121_desc.entry_addr);
}
