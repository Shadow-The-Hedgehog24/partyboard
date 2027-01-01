/* Auto-generated N64 overlay runtime glue for MP3 ovl 67 (m367: Game Guy's Lucky 7) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m367_files.inc"

extern int m367_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m367_data_img[1152];

static N64RecompCtx m367_mem;
static N64CpuCtx m367_cpu;

static const N64OvlDesc m367_desc = {
    N64_GAME_MP3,
    67,
    367,
    DATADIR_M367,
    m367_data_nums,
    M367_DATA_COUNT,
    0x801059A0U,
    0x8010D150U,
    0x8010D150U,
    0x8010D5D0U,
    0x8010D5D0U,
    0x8010D900U,
    0x801059A0U,
    m367_data_img,
    1152U,
    m367_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m367_desc.data_dir, m367_desc.data_nums, m367_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m367_desc.data_dir, 0));
    if (N64RecompInit(&m367_mem, &m367_cpu, &m367_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m367_desc.game, m367_desc.ovl_id, N64_ABI_KIND_1P, m367_desc.entry_addr);
}
