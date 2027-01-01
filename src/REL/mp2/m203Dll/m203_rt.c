/* Auto-generated N64 overlay runtime glue for MP2 ovl 3 (m203: Coffin Congestion) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m203_files.inc"

extern int m203_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m203_data_img[1968];

static N64RecompCtx m203_mem;
static N64CpuCtx m203_cpu;

static const N64OvlDesc m203_desc = {
    N64_GAME_MP2,
    3,
    203,
    DATADIR_M203,
    m203_data_nums,
    M203_DATA_COUNT,
    0x80102800U,
    0x80106600U,
    0x80106600U,
    0x80106DB0U,
    0x80106DB0U,
    0x80106E20U,
    0x80102800U,
    m203_data_img,
    1968U,
    m203_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m203_desc.data_dir, m203_desc.data_nums, m203_desc.data_count);
    if (N64RecompInit(&m203_mem, &m203_cpu, &m203_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m203_desc.game, m203_desc.ovl_id, N64_ABI_KIND_1P, m203_desc.entry_addr);
}
