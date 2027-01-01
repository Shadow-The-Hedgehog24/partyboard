/* Auto-generated N64 overlay runtime glue for MP1 ovl 17 (m117: Bowl Over) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m117_files.inc"

extern int m117_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m117_data_img[1376];

static N64RecompCtx m117_mem;
static N64CpuCtx m117_cpu;

static const N64OvlDesc m117_desc = {
    N64_GAME_MP1,
    17,
    117,
    DATADIR_M117,
    m117_data_nums,
    M117_DATA_COUNT,
    0x800F65E0U,
    0x800FD2D0U,
    0x800FD2D0U,
    0x800FD830U,
    0x800FD830U,
    0x800FDDB0U,
    0x800F65E0U,
    m117_data_img,
    1376U,
    m117_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m117_desc.data_dir, m117_desc.data_nums, m117_desc.data_count);
    if (N64RecompInit(&m117_mem, &m117_cpu, &m117_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m117_desc.game, m117_desc.ovl_id, N64_ABI_KIND_1V3, m117_desc.entry_addr);
}
