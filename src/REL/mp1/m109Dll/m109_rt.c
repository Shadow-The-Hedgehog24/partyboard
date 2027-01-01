/* Auto-generated N64 overlay runtime glue for MP1 ovl 9 (m109: Pipe Maze) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m109_files.inc"

extern int m109_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m109_data_img[304];

static N64RecompCtx m109_mem;
static N64CpuCtx m109_cpu;

static const N64OvlDesc m109_desc = {
    N64_GAME_MP1,
    9,
    109,
    DATADIR_M109,
    m109_data_nums,
    M109_DATA_COUNT,
    0x800F65E0U,
    0x800F9900U,
    0x800F9900U,
    0x800F9A30U,
    0x800F9A30U,
    0x800F9B90U,
    0x800F65E0U,
    m109_data_img,
    304U,
    m109_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m109_desc.data_dir, m109_desc.data_nums, m109_desc.data_count);
    if (N64RecompInit(&m109_mem, &m109_cpu, &m109_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m109_desc.game, m109_desc.ovl_id, N64_ABI_KIND_1V3, m109_desc.entry_addr);
}
