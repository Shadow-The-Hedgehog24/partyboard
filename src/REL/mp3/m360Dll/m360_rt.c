/* Auto-generated N64 overlay runtime glue for MP3 ovl 60 (m360: Hey, Batter, Batter!) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m360_files.inc"

extern int m360_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m360_data_img[832];

static N64RecompCtx m360_mem;
static N64CpuCtx m360_cpu;

static const N64OvlDesc m360_desc = {
    N64_GAME_MP3,
    60,
    360,
    DATADIR_M360,
    m360_data_nums,
    M360_DATA_COUNT,
    0x801059A0U,
    0x80109B60U,
    0x80109B60U,
    0x80109EA0U,
    0x80109EA0U,
    0x80109F40U,
    0x801059A0U,
    m360_data_img,
    832U,
    m360_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m360_desc.data_dir, m360_desc.data_nums, m360_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m360_desc.data_dir, 0));
    if (N64RecompInit(&m360_mem, &m360_cpu, &m360_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m360_desc.game, m360_desc.ovl_id, N64_ABI_KIND_1P, m360_desc.entry_addr);
}
