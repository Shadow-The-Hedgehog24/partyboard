/* Auto-generated N64 overlay runtime glue for MP1 ovl 11 (m111: Musical Mushroom) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m111_files.inc"

extern int m111_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m111_data_img[224];

static N64RecompCtx m111_mem;
static N64CpuCtx m111_cpu;

static const N64OvlDesc m111_desc = {
    N64_GAME_MP1,
    11,
    111,
    DATADIR_M111,
    m111_data_nums,
    M111_DATA_COUNT,
    0x800F65E0U,
    0x800FB4C0U,
    0x800FB4C0U,
    0x800FB5A0U,
    0x800FB5A0U,
    0x800FB7A0U,
    0x800F65E0U,
    m111_data_img,
    224U,
    m111_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m111_desc.data_dir, m111_desc.data_nums, m111_desc.data_count);
    if (N64RecompInit(&m111_mem, &m111_cpu, &m111_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m111_desc.game, m111_desc.ovl_id, N64_ABI_KIND_4P, m111_desc.entry_addr);
}
