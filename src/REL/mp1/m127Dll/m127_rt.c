/* Auto-generated N64 overlay runtime glue for MP1 ovl 27 (m127: Hammer Drop) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m127_files.inc"

extern int m127_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m127_data_img[272];

static N64RecompCtx m127_mem;
static N64CpuCtx m127_cpu;

static const N64OvlDesc m127_desc = {
    N64_GAME_MP1,
    27,
    127,
    DATADIR_M127,
    m127_data_nums,
    M127_DATA_COUNT,
    0x800F65E0U,
    0x800FB590U,
    0x800FB590U,
    0x800FB6A0U,
    0x800FB6A0U,
    0x800FB9B0U,
    0x800F65E0U,
    m127_data_img,
    272U,
    m127_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m127_desc.data_dir, m127_desc.data_nums, m127_desc.data_count);
    if (N64RecompInit(&m127_mem, &m127_cpu, &m127_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m127_desc.game, m127_desc.ovl_id, N64_ABI_KIND_4P, m127_desc.entry_addr);
}
