/* Auto-generated N64 overlay runtime glue for MP3 ovl 25 (m325: Ice Rink Risk) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m325_files.inc"

extern int m325_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m325_data_img[384];

static N64RecompCtx m325_mem;
static N64CpuCtx m325_cpu;

static const N64OvlDesc m325_desc = {
    N64_GAME_MP3,
    25,
    325,
    DATADIR_M325,
    m325_data_nums,
    M325_DATA_COUNT,
    0x801059A0U,
    0x80108550U,
    0x80108550U,
    0x801086D0U,
    0x801086D0U,
    0x80108700U,
    0x801059A0U,
    m325_data_img,
    384U,
    m325_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m325_desc.data_dir, m325_desc.data_nums, m325_desc.data_count);
    if (N64RecompInit(&m325_mem, &m325_cpu, &m325_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m325_desc.game, m325_desc.ovl_id, N64_ABI_KIND_4P, m325_desc.entry_addr);
}
