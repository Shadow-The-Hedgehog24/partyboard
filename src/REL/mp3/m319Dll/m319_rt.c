/* Auto-generated N64 overlay runtime glue for MP3 ovl 19 (m319: Log Jam) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m319_files.inc"

extern int m319_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m319_data_img[1792];

static N64RecompCtx m319_mem;
static N64CpuCtx m319_cpu;

static const N64OvlDesc m319_desc = {
    N64_GAME_MP3,
    19,
    319,
    DATADIR_M319,
    m319_data_nums,
    M319_DATA_COUNT,
    0x801059A0U,
    0x8010DE90U,
    0x8010DE90U,
    0x8010E590U,
    0x8010E590U,
    0x8010E670U,
    0x801059A0U,
    m319_data_img,
    1792U,
    m319_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m319_desc.data_dir, m319_desc.data_nums, m319_desc.data_count);
    if (N64RecompInit(&m319_mem, &m319_cpu, &m319_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m319_desc.game, m319_desc.ovl_id, N64_ABI_KIND_2V2, m319_desc.entry_addr);
}
