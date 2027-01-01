/* Auto-generated N64 overlay runtime glue for MP1 ovl 33 (m133: Tipsy Tourney) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m133_files.inc"

extern int m133_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m133_data_img[544];

static N64RecompCtx m133_mem;
static N64CpuCtx m133_cpu;

static const N64OvlDesc m133_desc = {
    N64_GAME_MP1,
    33,
    133,
    DATADIR_M133,
    m133_data_nums,
    M133_DATA_COUNT,
    0x800F65E0U,
    0x800FB7B0U,
    0x800FB7B0U,
    0x800FB9D0U,
    0x800FB9D0U,
    0x800FBB30U,
    0x800F65E0U,
    m133_data_img,
    544U,
    m133_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m133_desc.data_dir, m133_desc.data_nums, m133_desc.data_count);
    if (N64RecompInit(&m133_mem, &m133_cpu, &m133_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m133_desc.game, m133_desc.ovl_id, N64_ABI_KIND_4P, m133_desc.entry_addr);
}
