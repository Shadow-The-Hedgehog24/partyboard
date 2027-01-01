/* Auto-generated N64 overlay runtime glue for MP3 ovl 63 (m363: Swinging with Sharks) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m363_files.inc"

extern int m363_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m363_data_img[2944];

static N64RecompCtx m363_mem;
static N64CpuCtx m363_cpu;

static const N64OvlDesc m363_desc = {
    N64_GAME_MP3,
    63,
    363,
    DATADIR_M363,
    m363_data_nums,
    M363_DATA_COUNT,
    0x801059A0U,
    0x8010ACE0U,
    0x8010ACE0U,
    0x8010B860U,
    0x8010B860U,
    0x8010BBC0U,
    0x801059A0U,
    m363_data_img,
    2944U,
    m363_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m363_desc.data_dir, m363_desc.data_nums, m363_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m363_desc.data_dir, 0));
    if (N64RecompInit(&m363_mem, &m363_cpu, &m363_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m363_desc.game, m363_desc.ovl_id, N64_ABI_KIND_1P, m363_desc.entry_addr);
}
