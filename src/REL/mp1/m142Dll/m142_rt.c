/* Auto-generated N64 overlay runtime glue for MP1 ovl 42 (m142: Bombsketball) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m142_files.inc"

extern int m142_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m142_data_img[496];

static N64RecompCtx m142_mem;
static N64CpuCtx m142_cpu;

static const N64OvlDesc m142_desc = {
    N64_GAME_MP1,
    42,
    142,
    DATADIR_M142,
    m142_data_nums,
    M142_DATA_COUNT,
    0x800F65E0U,
    0x800FDD50U,
    0x800FDD50U,
    0x800FDF40U,
    0x800FDF40U,
    0x800FE060U,
    0x800F65E0U,
    m142_data_img,
    496U,
    m142_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m142_desc.data_dir, m142_desc.data_nums, m142_desc.data_count);
    if (N64RecompInit(&m142_mem, &m142_cpu, &m142_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m142_desc.game, m142_desc.ovl_id, N64_ABI_KIND_2V2, m142_desc.entry_addr);
}
