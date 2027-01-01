/* Auto-generated N64 overlay runtime glue for MP1 ovl 4 (m104: Treasure Divers) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m104_files.inc"

extern int m104_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m104_data_img[864];

static N64RecompCtx m104_mem;
static N64CpuCtx m104_cpu;

static const N64OvlDesc m104_desc = {
    N64_GAME_MP1,
    4,
    104,
    DATADIR_M104,
    m104_data_nums,
    M104_DATA_COUNT,
    0x800F65E0U,
    0x800FE390U,
    0x800FE390U,
    0x800FE6F0U,
    0x800FE6F0U,
    0x800FFB20U,
    0x800F65E0U,
    m104_data_img,
    864U,
    m104_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m104_desc.data_dir, m104_desc.data_nums, m104_desc.data_count);
    if (N64RecompInit(&m104_mem, &m104_cpu, &m104_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m104_desc.game, m104_desc.ovl_id, N64_ABI_KIND_4P, m104_desc.entry_addr);
}
