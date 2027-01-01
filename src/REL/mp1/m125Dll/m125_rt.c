/* Auto-generated N64 overlay runtime glue for MP1 ovl 25 (m125: Teetering Towers) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m125_files.inc"

extern int m125_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m125_data_img[2224];

static N64RecompCtx m125_mem;
static N64CpuCtx m125_cpu;

static const N64OvlDesc m125_desc = {
    N64_GAME_MP1,
    25,
    125,
    DATADIR_M125,
    m125_data_nums,
    M125_DATA_COUNT,
    0x800F65E0U,
    0x800FA930U,
    0x800FA930U,
    0x800FB1E0U,
    0x800FB1E0U,
    0x800FB280U,
    0x800F65E0U,
    m125_data_img,
    2224U,
    m125_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m125_desc.data_dir, m125_desc.data_nums, m125_desc.data_count);
    if (N64RecompInit(&m125_mem, &m125_cpu, &m125_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m125_desc.game, m125_desc.ovl_id, N64_ABI_KIND_1P, m125_desc.entry_addr);
}
