/* Auto-generated N64 overlay runtime glue for MP3 ovl 37 (m337: Awful Tower) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m337_files.inc"

extern int m337_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m337_data_img[1392];

static N64RecompCtx m337_mem;
static N64CpuCtx m337_cpu;

static const N64OvlDesc m337_desc = {
    N64_GAME_MP3,
    37,
    337,
    DATADIR_M337,
    m337_data_nums,
    M337_DATA_COUNT,
    0x801059A0U,
    0x8010CB60U,
    0x8010CB60U,
    0x8010D0D0U,
    0x8010D0D0U,
    0x8010D400U,
    0x801059A0U,
    m337_data_img,
    1392U,
    m337_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m337_desc.data_dir, m337_desc.data_nums, m337_desc.data_count);
    if (N64RecompInit(&m337_mem, &m337_cpu, &m337_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m337_desc.game, m337_desc.ovl_id, N64_ABI_KIND_4P, m337_desc.entry_addr);
}
