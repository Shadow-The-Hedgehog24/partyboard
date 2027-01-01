/* Auto-generated N64 overlay runtime glue for MP1 ovl 0 (m100: Memory Match) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m100_files.inc"

extern int m100_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m100_data_img[1424];

static N64RecompCtx m100_mem;
static N64CpuCtx m100_cpu;

static const N64OvlDesc m100_desc = {
    N64_GAME_MP1,
    0,
    100,
    DATADIR_M100,
    m100_data_nums,
    M100_DATA_COUNT,
    0x800F65E0U,
    0x800FD7E0U,
    0x800FD7E0U,
    0x800FDD70U,
    0x800FDD70U,
    0x800FE520U,
    0x800F65E0U,
    m100_data_img,
    1424U,
    m100_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m100_desc.data_dir, m100_desc.data_nums, m100_desc.data_count);
    if (N64RecompInit(&m100_mem, &m100_cpu, &m100_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m100_desc.game, m100_desc.ovl_id, N64_ABI_KIND_1P, m100_desc.entry_addr);
}
