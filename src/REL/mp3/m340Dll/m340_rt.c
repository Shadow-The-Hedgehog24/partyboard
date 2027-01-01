/* Auto-generated N64 overlay runtime glue for MP3 ovl 40 (m340: Snowball Summit) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m340_files.inc"

extern int m340_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m340_data_img[816];

static N64RecompCtx m340_mem;
static N64CpuCtx m340_cpu;

static const N64OvlDesc m340_desc = {
    N64_GAME_MP3,
    40,
    340,
    DATADIR_M340,
    m340_data_nums,
    M340_DATA_COUNT,
    0x801059A0U,
    0x8010F550U,
    0x8010F550U,
    0x8010F880U,
    0x8010F880U,
    0x801102A0U,
    0x801059A0U,
    m340_data_img,
    816U,
    m340_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m340_desc.data_dir, m340_desc.data_nums, m340_desc.data_count);
    if (N64RecompInit(&m340_mem, &m340_cpu, &m340_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m340_desc.game, m340_desc.ovl_id, N64_ABI_KIND_4P, m340_desc.entry_addr);
}
