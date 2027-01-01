/* Auto-generated N64 overlay runtime glue for MP1 ovl 24 (m124: Platform Peril) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m124_files.inc"

extern int m124_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m124_data_img[5136];

static N64RecompCtx m124_mem;
static N64CpuCtx m124_cpu;

static const N64OvlDesc m124_desc = {
    N64_GAME_MP1,
    24,
    124,
    DATADIR_M124,
    m124_data_nums,
    M124_DATA_COUNT,
    0x800F65E0U,
    0x800FCD90U,
    0x800FCD90U,
    0x800FE1A0U,
    0x800FE1A0U,
    0x800FEF10U,
    0x800F65E0U,
    m124_data_img,
    5136U,
    m124_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m124_desc.data_dir, m124_desc.data_nums, m124_desc.data_count);
    if (N64RecompInit(&m124_mem, &m124_cpu, &m124_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m124_desc.game, m124_desc.ovl_id, N64_ABI_KIND_4P, m124_desc.entry_addr);
}
