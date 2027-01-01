/* Auto-generated N64 overlay runtime glue for MP2 ovl 44 (m244: Tipsy Tourney) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m244_files.inc"

extern int m244_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m244_data_img[544];

static N64RecompCtx m244_mem;
static N64CpuCtx m244_cpu;

static const N64OvlDesc m244_desc = {
    N64_GAME_MP2,
    44,
    244,
    DATADIR_M244,
    m244_data_nums,
    M244_DATA_COUNT,
    0x80102800U,
    0x80107B80U,
    0x80107B80U,
    0x80107DA0U,
    0x80107DA0U,
    0x80107F20U,
    0x80102800U,
    m244_data_img,
    544U,
    m244_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m244_desc.data_dir, m244_desc.data_nums, m244_desc.data_count);
    if (N64RecompInit(&m244_mem, &m244_cpu, &m244_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m244_desc.game, m244_desc.ovl_id, N64_ABI_KIND_4P, m244_desc.entry_addr);
}
