/* Auto-generated N64 overlay runtime glue for MP3 ovl 11 (m311: Eatsa Pizza) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m311_files.inc"

extern int m311_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m311_data_img[352];

static N64RecompCtx m311_mem;
static N64CpuCtx m311_cpu;

static const N64OvlDesc m311_desc = {
    N64_GAME_MP3,
    11,
    311,
    DATADIR_M311,
    m311_data_nums,
    M311_DATA_COUNT,
    0x801059A0U,
    0x80109100U,
    0x80109100U,
    0x80109260U,
    0x80109260U,
    0x801093E0U,
    0x801059A0U,
    m311_data_img,
    352U,
    m311_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m311_desc.data_dir, m311_desc.data_nums, m311_desc.data_count);
    if (N64RecompInit(&m311_mem, &m311_cpu, &m311_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m311_desc.game, m311_desc.ovl_id, N64_ABI_KIND_2V2, m311_desc.entry_addr);
}
