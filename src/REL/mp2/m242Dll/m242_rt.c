/* Auto-generated N64 overlay runtime glue for MP2 ovl 42 (m242: Bumper Balls) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m242_files.inc"

extern int m242_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m242_data_img[624];

static N64RecompCtx m242_mem;
static N64CpuCtx m242_cpu;

static const N64OvlDesc m242_desc = {
    N64_GAME_MP2,
    42,
    242,
    DATADIR_M242,
    m242_data_nums,
    M242_DATA_COUNT,
    0x80102800U,
    0x80109FE0U,
    0x80109FE0U,
    0x8010A250U,
    0x8010A250U,
    0x8010A570U,
    0x80102800U,
    m242_data_img,
    624U,
    m242_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m242_desc.data_dir, m242_desc.data_nums, m242_desc.data_count);
    if (N64RecompInit(&m242_mem, &m242_cpu, &m242_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m242_desc.game, m242_desc.ovl_id, N64_ABI_KIND_4P, m242_desc.entry_addr);
}
