/* Auto-generated N64 overlay runtime glue for MP1 ovl 40 (m140: Shy Guy Says) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m140_files.inc"

extern int m140_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m140_data_img[960];

static N64RecompCtx m140_mem;
static N64CpuCtx m140_cpu;

static const N64OvlDesc m140_desc = {
    N64_GAME_MP1,
    40,
    140,
    DATADIR_M140,
    m140_data_nums,
    M140_DATA_COUNT,
    0x800F65E0U,
    0x800FD5C0U,
    0x800FD5C0U,
    0x800FD980U,
    0x800FD980U,
    0x800FDD20U,
    0x800F65E0U,
    m140_data_img,
    960U,
    m140_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m140_desc.data_dir, m140_desc.data_nums, m140_desc.data_count);
    if (N64RecompInit(&m140_mem, &m140_cpu, &m140_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m140_desc.game, m140_desc.ovl_id, N64_ABI_KIND_4P, m140_desc.entry_addr);
}
