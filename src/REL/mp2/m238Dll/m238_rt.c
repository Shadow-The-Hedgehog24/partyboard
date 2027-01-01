/* Auto-generated N64 overlay runtime glue for MP2 ovl 38 (m238: Roll Call) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m238_files.inc"

extern int m238_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m238_data_img[1792];

static N64RecompCtx m238_mem;
static N64CpuCtx m238_cpu;

static const N64OvlDesc m238_desc = {
    N64_GAME_MP2,
    38,
    238,
    DATADIR_M238,
    m238_data_nums,
    M238_DATA_COUNT,
    0x80102800U,
    0x80109DC0U,
    0x80109DC0U,
    0x8010A4C0U,
    0x8010A4C0U,
    0x8010C1D0U,
    0x80102800U,
    m238_data_img,
    1792U,
    m238_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m238_desc.data_dir, m238_desc.data_nums, m238_desc.data_count);
    if (N64RecompInit(&m238_mem, &m238_cpu, &m238_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m238_desc.game, m238_desc.ovl_id, N64_ABI_KIND_4P, m238_desc.entry_addr);
}
