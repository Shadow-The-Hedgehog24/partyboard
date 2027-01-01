/* Auto-generated N64 overlay runtime glue for MP2 ovl 4 (m204: Hammer Slammer) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m204_files.inc"

extern int m204_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m204_data_img[2800];

static N64RecompCtx m204_mem;
static N64CpuCtx m204_cpu;

static const N64OvlDesc m204_desc = {
    N64_GAME_MP2,
    4,
    204,
    DATADIR_M204,
    m204_data_nums,
    M204_DATA_COUNT,
    0x80102800U,
    0x80109030U,
    0x80109030U,
    0x80109B20U,
    0x80109B20U,
    0x80109C50U,
    0x80102800U,
    m204_data_img,
    2800U,
    m204_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m204_desc.data_dir, m204_desc.data_nums, m204_desc.data_count);
    if (N64RecompInit(&m204_mem, &m204_cpu, &m204_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m204_desc.game, m204_desc.ovl_id, N64_ABI_KIND_1P, m204_desc.entry_addr);
}
