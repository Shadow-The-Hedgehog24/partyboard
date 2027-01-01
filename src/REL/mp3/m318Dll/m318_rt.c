/* Auto-generated N64 overlay runtime glue for MP3 ovl 18 (m318: Etch 'n' Catch) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m318_files.inc"

extern int m318_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m318_data_img[400];

static N64RecompCtx m318_mem;
static N64CpuCtx m318_cpu;

static const N64OvlDesc m318_desc = {
    N64_GAME_MP3,
    18,
    318,
    DATADIR_M318,
    m318_data_nums,
    M318_DATA_COUNT,
    0x801059A0U,
    0x8010C6A0U,
    0x8010C6A0U,
    0x8010C830U,
    0x8010C830U,
    0x801113F0U,
    0x801059A0U,
    m318_data_img,
    400U,
    m318_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m318_desc.data_dir, m318_desc.data_nums, m318_desc.data_count);
    if (N64RecompInit(&m318_mem, &m318_cpu, &m318_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m318_desc.game, m318_desc.ovl_id, N64_ABI_KIND_2V2, m318_desc.entry_addr);
}
