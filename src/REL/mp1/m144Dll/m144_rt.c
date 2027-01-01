/* Auto-generated N64 overlay runtime glue for MP1 ovl 44 (m144: Key-pa-Way) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m144_files.inc"

extern int m144_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m144_data_img[656];

static N64RecompCtx m144_mem;
static N64CpuCtx m144_cpu;

static const N64OvlDesc m144_desc = {
    N64_GAME_MP1,
    44,
    144,
    DATADIR_M144,
    m144_data_nums,
    M144_DATA_COUNT,
    0x800F65E0U,
    0x800FF270U,
    0x800FF270U,
    0x800FF500U,
    0x800FF500U,
    0x800FF5B0U,
    0x800F65E0U,
    m144_data_img,
    656U,
    m144_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m144_desc.data_dir, m144_desc.data_nums, m144_desc.data_count);
    if (N64RecompInit(&m144_mem, &m144_cpu, &m144_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m144_desc.game, m144_desc.ovl_id, N64_ABI_KIND_4P, m144_desc.entry_addr);
}
