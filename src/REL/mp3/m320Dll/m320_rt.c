/* Auto-generated N64 overlay runtime glue for MP3 ovl 20 (m320: Slot Synch) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m320_files.inc"

extern int m320_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m320_data_img[1872];

static N64RecompCtx m320_mem;
static N64CpuCtx m320_cpu;

static const N64OvlDesc m320_desc = {
    N64_GAME_MP3,
    20,
    320,
    DATADIR_M320,
    m320_data_nums,
    M320_DATA_COUNT,
    0x801059A0U,
    0x8010D7F0U,
    0x8010D7F0U,
    0x8010DF40U,
    0x8010DF40U,
    0x8010E020U,
    0x801059A0U,
    m320_data_img,
    1872U,
    m320_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m320_desc.data_dir, m320_desc.data_nums, m320_desc.data_count);
    if (N64RecompInit(&m320_mem, &m320_cpu, &m320_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m320_desc.game, m320_desc.ovl_id, N64_ABI_KIND_2V2, m320_desc.entry_addr);
}
