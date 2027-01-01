/* Auto-generated N64 overlay runtime glue for MP1 ovl 49 (m149: Piranha's Pursuit) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m149_files.inc"

extern int m149_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m149_data_img[2736];

static N64RecompCtx m149_mem;
static N64CpuCtx m149_cpu;

static const N64OvlDesc m149_desc = {
    N64_GAME_MP1,
    49,
    149,
    DATADIR_M149,
    m149_data_nums,
    M149_DATA_COUNT,
    0x800F65E0U,
    0x801001F0U,
    0x801001F0U,
    0x80100CA0U,
    0x80100CA0U,
    0x80101300U,
    0x800F65E0U,
    m149_data_img,
    2736U,
    m149_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m149_desc.data_dir, m149_desc.data_nums, m149_desc.data_count);
    if (N64RecompInit(&m149_mem, &m149_cpu, &m149_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m149_desc.game, m149_desc.ovl_id, N64_ABI_KIND_1V3, m149_desc.entry_addr);
}
