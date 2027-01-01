/* Auto-generated N64 overlay runtime glue for MP2 ovl 43 (m243: Bombs Away) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m243_files.inc"

extern int m243_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m243_data_img[3248];

static N64RecompCtx m243_mem;
static N64CpuCtx m243_cpu;

static const N64OvlDesc m243_desc = {
    N64_GAME_MP2,
    43,
    243,
    DATADIR_M243,
    m243_data_nums,
    M243_DATA_COUNT,
    0x80102800U,
    0x8010CC90U,
    0x8010CC90U,
    0x8010D940U,
    0x8010D940U,
    0x8010E650U,
    0x80102800U,
    m243_data_img,
    3248U,
    m243_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m243_desc.data_dir, m243_desc.data_nums, m243_desc.data_count);
    if (N64RecompInit(&m243_mem, &m243_cpu, &m243_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m243_desc.game, m243_desc.ovl_id, N64_ABI_KIND_4P, m243_desc.entry_addr);
}
