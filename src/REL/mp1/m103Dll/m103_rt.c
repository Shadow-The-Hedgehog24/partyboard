/* Auto-generated N64 overlay runtime glue for MP1 ovl 3 (m103: Buried Treasure) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m103_files.inc"

extern int m103_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m103_data_img[1456];

static N64RecompCtx m103_mem;
static N64CpuCtx m103_cpu;

static const N64OvlDesc m103_desc = {
    N64_GAME_MP1,
    3,
    103,
    DATADIR_M103,
    m103_data_nums,
    M103_DATA_COUNT,
    0x800F65E0U,
    0x800FBA70U,
    0x800FBA70U,
    0x800FC020U,
    0x800FC020U,
    0x800FC600U,
    0x800F65E0U,
    m103_data_img,
    1456U,
    m103_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m103_desc.data_dir, m103_desc.data_nums, m103_desc.data_count);
    if (N64RecompInit(&m103_mem, &m103_cpu, &m103_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m103_desc.game, m103_desc.ovl_id, N64_ABI_KIND_4P, m103_desc.entry_addr);
}
