/* Auto-generated N64 overlay runtime glue for MP3 ovl 30 (m330: Picture Imperfect) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m330_files.inc"

extern int m330_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m330_data_img[304];

static N64RecompCtx m330_mem;
static N64CpuCtx m330_cpu;

static const N64OvlDesc m330_desc = {
    N64_GAME_MP3,
    30,
    330,
    DATADIR_M330_N64,
    m330_data_nums,
    M330_DATA_COUNT,
    0x801059A0U,
    0x80109FE0U,
    0x80109FE0U,
    0x8010A110U,
    0x8010A110U,
    0x8010A2C0U,
    0x801059A0U,
    m330_data_img,
    304U,
    m330_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m330_desc.data_dir, m330_desc.data_nums, m330_desc.data_count);
    if (N64RecompInit(&m330_mem, &m330_cpu, &m330_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m330_desc.game, m330_desc.ovl_id, N64_ABI_KIND_4P, m330_desc.entry_addr);
}
