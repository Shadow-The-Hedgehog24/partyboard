/* Auto-generated N64 overlay runtime glue for MP3 ovl 21 (m321: Treadmill Grill) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m321_files.inc"

extern int m321_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m321_data_img[864];

static N64RecompCtx m321_mem;
static N64CpuCtx m321_cpu;

static const N64OvlDesc m321_desc = {
    N64_GAME_MP3,
    21,
    321,
    DATADIR_M321,
    m321_data_nums,
    M321_DATA_COUNT,
    0x801059A0U,
    0x8010AF80U,
    0x8010AF80U,
    0x8010B2E0U,
    0x8010B2E0U,
    0x8010B470U,
    0x801059A0U,
    m321_data_img,
    864U,
    m321_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m321_desc.data_dir, m321_desc.data_nums, m321_desc.data_count);
    if (N64RecompInit(&m321_mem, &m321_cpu, &m321_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m321_desc.game, m321_desc.ovl_id, N64_ABI_KIND_4P, m321_desc.entry_addr);
}
