/* Auto-generated N64 overlay runtime glue for MP1 ovl 43 (m143: Cast Aways) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m143_files.inc"

extern int m143_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m143_data_img[464];

static N64RecompCtx m143_mem;
static N64CpuCtx m143_cpu;

static const N64OvlDesc m143_desc = {
    N64_GAME_MP1,
    43,
    143,
    DATADIR_M143,
    m143_data_nums,
    M143_DATA_COUNT,
    0x800F65E0U,
    0x800FB930U,
    0x800FB930U,
    0x800FBB00U,
    0x800FBB00U,
    0x800FBBB0U,
    0x800F65E0U,
    m143_data_img,
    464U,
    m143_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m143_desc.data_dir, m143_desc.data_nums, m143_desc.data_count);
    if (N64RecompInit(&m143_mem, &m143_cpu, &m143_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m143_desc.game, m143_desc.ovl_id, N64_ABI_KIND_4P, m143_desc.entry_addr);
}
