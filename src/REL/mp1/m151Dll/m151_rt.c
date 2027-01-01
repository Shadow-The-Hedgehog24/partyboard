/* Auto-generated N64 overlay runtime glue for MP1 ovl 51 (m151: Paddle Battle) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m151_files.inc"

extern int m151_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m151_data_img[4432];

static N64RecompCtx m151_mem;
static N64CpuCtx m151_cpu;

static const N64OvlDesc m151_desc = {
    N64_GAME_MP1,
    51,
    151,
    DATADIR_M151,
    m151_data_nums,
    M151_DATA_COUNT,
    0x800F65E0U,
    0x800FE1F0U,
    0x800FE1F0U,
    0x800FF340U,
    0x800FF340U,
    0x80100140U,
    0x800F65E0U,
    m151_data_img,
    4432U,
    m151_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m151_desc.data_dir, m151_desc.data_nums, m151_desc.data_count);
    if (N64RecompInit(&m151_mem, &m151_cpu, &m151_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m151_desc.game, m151_desc.ovl_id, N64_ABI_KIND_1V3, m151_desc.entry_addr);
}
