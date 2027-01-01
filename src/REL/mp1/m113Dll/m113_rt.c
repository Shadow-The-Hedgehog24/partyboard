/* Auto-generated N64 overlay runtime glue for MP1 ovl 13 (m113: Crazy Cutter) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m113_files.inc"

extern int m113_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m113_data_img[1088];

static N64RecompCtx m113_mem;
static N64CpuCtx m113_cpu;

static const N64OvlDesc m113_desc = {
    N64_GAME_MP1,
    13,
    113,
    DATADIR_M113,
    m113_data_nums,
    M113_DATA_COUNT,
    0x800F65E0U,
    0x800FCCF0U,
    0x800FCCF0U,
    0x800FD130U,
    0x800FD130U,
    0x800FD5D0U,
    0x800F65E0U,
    m113_data_img,
    1088U,
    m113_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m113_desc.data_dir, m113_desc.data_nums, m113_desc.data_count);
    if (N64RecompInit(&m113_mem, &m113_cpu, &m113_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m113_desc.game, m113_desc.ovl_id, N64_ABI_KIND_4P, m113_desc.entry_addr);
}
