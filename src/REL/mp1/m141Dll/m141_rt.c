/* Auto-generated N64 overlay runtime glue for MP1 ovl 41 (m141: Limbo Dance) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m141_files.inc"

extern int m141_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m141_data_img[1648];

static N64RecompCtx m141_mem;
static N64CpuCtx m141_cpu;

static const N64OvlDesc m141_desc = {
    N64_GAME_MP1,
    41,
    141,
    DATADIR_M141,
    m141_data_nums,
    M141_DATA_COUNT,
    0x800F65E0U,
    0x800FE980U,
    0x800FE980U,
    0x800FEFF0U,
    0x800FEFF0U,
    0x80103300U,
    0x800F65E0U,
    m141_data_img,
    1648U,
    m141_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m141_desc.data_dir, m141_desc.data_nums, m141_desc.data_count);
    if (N64RecompInit(&m141_mem, &m141_cpu, &m141_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m141_desc.game, m141_desc.ovl_id, N64_ABI_KIND_1P, m141_desc.entry_addr);
}
