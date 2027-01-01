/* Auto-generated N64 overlay runtime glue for MP3 ovl 62 (m362: Dorrie Dip) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m362_files.inc"

extern int m362_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m362_data_img[432];

static N64RecompCtx m362_mem;
static N64CpuCtx m362_cpu;

static const N64OvlDesc m362_desc = {
    N64_GAME_MP3,
    62,
    362,
    DATADIR_M362,
    m362_data_nums,
    M362_DATA_COUNT,
    0x801059A0U,
    0x8010A040U,
    0x8010A040U,
    0x8010A1F0U,
    0x8010A1F0U,
    0x8010A270U,
    0x801059A0U,
    m362_data_img,
    432U,
    m362_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m362_desc.data_dir, m362_desc.data_nums, m362_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m362_desc.data_dir, 0));
    if (N64RecompInit(&m362_mem, &m362_cpu, &m362_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m362_desc.game, m362_desc.ovl_id, N64_ABI_KIND_1P, m362_desc.entry_addr);
}
