/* Auto-generated N64 overlay runtime glue for MP1 ovl 46 (m146: Hot Rope Jump) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m146_files.inc"

extern int m146_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m146_data_img[1728];

static N64RecompCtx m146_mem;
static N64CpuCtx m146_cpu;

static const N64OvlDesc m146_desc = {
    N64_GAME_MP1,
    46,
    146,
    DATADIR_M146,
    m146_data_nums,
    M146_DATA_COUNT,
    0x800F65E0U,
    0x800FE450U,
    0x800FE450U,
    0x800FEB10U,
    0x800FEB10U,
    0x80100860U,
    0x800F65E0U,
    m146_data_img,
    1728U,
    m146_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m146_desc.data_dir, m146_desc.data_nums, m146_desc.data_count);
    if (N64RecompInit(&m146_mem, &m146_cpu, &m146_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m146_desc.game, m146_desc.ovl_id, N64_ABI_KIND_4P, m146_desc.entry_addr);
}
