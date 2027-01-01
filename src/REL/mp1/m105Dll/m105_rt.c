/* Auto-generated N64 overlay runtime glue for MP1 ovl 5 (m105: Shell Game) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m105_files.inc"

extern int m105_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m105_data_img[1168];

static N64RecompCtx m105_mem;
static N64CpuCtx m105_cpu;

static const N64OvlDesc m105_desc = {
    N64_GAME_MP1,
    5,
    105,
    DATADIR_M105,
    m105_data_nums,
    M105_DATA_COUNT,
    0x800F65E0U,
    0x800FEC10U,
    0x800FEC10U,
    0x800FF0A0U,
    0x800FF0A0U,
    0x800FFA40U,
    0x800F65E0U,
    m105_data_img,
    1168U,
    m105_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m105_desc.data_dir, m105_desc.data_nums, m105_desc.data_count);
    if (N64RecompInit(&m105_mem, &m105_cpu, &m105_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m105_desc.game, m105_desc.ovl_id, N64_ABI_KIND_1P, m105_desc.entry_addr);
}
