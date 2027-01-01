/* Auto-generated N64 overlay runtime glue for MP3 ovl 61 (m361: Bobbing Bow-loons) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m361_files.inc"

extern int m361_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m361_data_img[992];

static N64RecompCtx m361_mem;
static N64CpuCtx m361_cpu;

static const N64OvlDesc m361_desc = {
    N64_GAME_MP3,
    61,
    361,
    DATADIR_M361,
    m361_data_nums,
    M361_DATA_COUNT,
    0x801059A0U,
    0x80109720U,
    0x80109720U,
    0x80109B00U,
    0x80109B00U,
    0x80109B70U,
    0x801059A0U,
    m361_data_img,
    992U,
    m361_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m361_desc.data_dir, m361_desc.data_nums, m361_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m361_desc.data_dir, 0));
    if (N64RecompInit(&m361_mem, &m361_cpu, &m361_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m361_desc.game, m361_desc.ovl_id, N64_ABI_KIND_1P, m361_desc.entry_addr);
}
