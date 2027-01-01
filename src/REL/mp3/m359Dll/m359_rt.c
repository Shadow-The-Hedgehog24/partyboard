/* Auto-generated N64 overlay runtime glue for MP3 ovl 59 (m359: Winner's Wheel) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m359_files.inc"

extern int m359_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m359_data_img[512];

static N64RecompCtx m359_mem;
static N64CpuCtx m359_cpu;

static const N64OvlDesc m359_desc = {
    N64_GAME_MP3,
    59,
    359,
    DATADIR_M359,
    m359_data_nums,
    M359_DATA_COUNT,
    0x801059A0U,
    0x8010A260U,
    0x8010A260U,
    0x8010A460U,
    0x8010A460U,
    0x8010A4D0U,
    0x801059A0U,
    m359_data_img,
    512U,
    m359_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m359_desc.data_dir, m359_desc.data_nums, m359_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m359_desc.data_dir, 0));
    if (N64RecompInit(&m359_mem, &m359_cpu, &m359_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m359_desc.game, m359_desc.ovl_id, N64_ABI_KIND_1P, m359_desc.entry_addr);
}
