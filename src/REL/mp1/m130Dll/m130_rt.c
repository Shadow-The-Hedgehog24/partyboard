/* Auto-generated N64 overlay runtime glue for MP1 ovl 30 (m130: Bumper Balls) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m130_files.inc"

extern int m130_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m130_data_img[464];

static N64RecompCtx m130_mem;
static N64CpuCtx m130_cpu;

static const N64OvlDesc m130_desc = {
    N64_GAME_MP1,
    30,
    130,
    DATADIR_M130,
    m130_data_nums,
    M130_DATA_COUNT,
    0x800F65E0U,
    0x800FCB30U,
    0x800FCB30U,
    0x800FCD00U,
    0x800FCD00U,
    0x800FD000U,
    0x800F65E0U,
    m130_data_img,
    464U,
    m130_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m130_desc.data_dir, m130_desc.data_nums, m130_desc.data_count);
    if (N64RecompInit(&m130_mem, &m130_cpu, &m130_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m130_desc.game, m130_desc.ovl_id, N64_ABI_KIND_4P, m130_desc.entry_addr);
}
