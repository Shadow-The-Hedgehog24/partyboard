/* Auto-generated N64 overlay runtime glue for MP1 ovl 52 (m152: Bumper Ball Maze 1) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m152_files.inc"

extern int m152_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m152_data_img[736];

static N64RecompCtx m152_mem;
static N64CpuCtx m152_cpu;

static const N64OvlDesc m152_desc = {
    N64_GAME_MP1,
    52,
    152,
    DATADIR_M152,
    m152_data_nums,
    M152_DATA_COUNT,
    0x800F65E0U,
    0x800FAB00U,
    0x800FAB00U,
    0x800FADE0U,
    0x800FADE0U,
    0x800FB1D0U,
    0x800F65E0U,
    m152_data_img,
    736U,
    m152_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m152_desc.data_dir, m152_desc.data_nums, m152_desc.data_count);
    if (N64RecompInit(&m152_mem, &m152_cpu, &m152_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m152_desc.game, m152_desc.ovl_id, N64_ABI_KIND_1P, m152_desc.entry_addr);
}
