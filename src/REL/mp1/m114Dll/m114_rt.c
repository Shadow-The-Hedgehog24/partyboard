/* Auto-generated N64 overlay runtime glue for MP1 ovl 14 (m114: Face Lift) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m114_files.inc"

extern int m114_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m114_data_img[1424];

static N64RecompCtx m114_mem;
static N64CpuCtx m114_cpu;

static const N64OvlDesc m114_desc = {
    N64_GAME_MP1,
    14,
    114,
    DATADIR_M114,
    m114_data_nums,
    M114_DATA_COUNT,
    0x800F65E0U,
    0x800FC3D0U,
    0x800FC3D0U,
    0x800FC960U,
    0x800FC960U,
    0x800FCA40U,
    0x800F65E0U,
    m114_data_img,
    1424U,
    m114_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m114_desc.data_dir, m114_desc.data_nums, m114_desc.data_count);
    if (N64RecompInit(&m114_mem, &m114_cpu, &m114_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m114_desc.game, m114_desc.ovl_id, N64_ABI_KIND_4P, m114_desc.entry_addr);
}
