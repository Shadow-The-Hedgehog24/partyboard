/* Auto-generated N64 overlay runtime glue for MP3 ovl 38 (m338: Cheep Cheep Chase) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m338_files.inc"

extern int m338_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m338_data_img[848];

static N64RecompCtx m338_mem;
static N64CpuCtx m338_cpu;

static const N64OvlDesc m338_desc = {
    N64_GAME_MP3,
    38,
    338,
    DATADIR_M338,
    m338_data_nums,
    M338_DATA_COUNT,
    0x801059A0U,
    0x8010E010U,
    0x8010E010U,
    0x8010E360U,
    0x8010E360U,
    0x8010E3A0U,
    0x801059A0U,
    m338_data_img,
    848U,
    m338_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m338_desc.data_dir, m338_desc.data_nums, m338_desc.data_count);
    if (N64RecompInit(&m338_mem, &m338_cpu, &m338_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m338_desc.game, m338_desc.ovl_id, N64_ABI_KIND_4P, m338_desc.entry_addr);
}
