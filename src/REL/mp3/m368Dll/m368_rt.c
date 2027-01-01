/* Auto-generated N64 overlay runtime glue for MP3 ovl 68 (m368: Game Guy's Magic Boxes) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m368_files.inc"

extern int m368_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m368_data_img[1008];

static N64RecompCtx m368_mem;
static N64CpuCtx m368_cpu;

static const N64OvlDesc m368_desc = {
    N64_GAME_MP3,
    68,
    368,
    DATADIR_M368,
    m368_data_nums,
    M368_DATA_COUNT,
    0x801059A0U,
    0x8010C1E0U,
    0x8010C1E0U,
    0x8010C5D0U,
    0x8010C5D0U,
    0x8010CB10U,
    0x801059A0U,
    m368_data_img,
    1008U,
    m368_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m368_desc.data_dir, m368_desc.data_nums, m368_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m368_desc.data_dir, 0));
    if (N64RecompInit(&m368_mem, &m368_cpu, &m368_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m368_desc.game, m368_desc.ovl_id, N64_ABI_KIND_1P, m368_desc.entry_addr);
}
