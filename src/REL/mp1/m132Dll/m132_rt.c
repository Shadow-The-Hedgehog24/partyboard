/* Auto-generated N64 overlay runtime glue for MP1 ovl 32 (m132: Knock Block Tower) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m132_files.inc"

extern int m132_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m132_data_img[176];

static N64RecompCtx m132_mem;
static N64CpuCtx m132_cpu;

static const N64OvlDesc m132_desc = {
    N64_GAME_MP1,
    32,
    132,
    DATADIR_M132,
    m132_data_nums,
    M132_DATA_COUNT,
    0x800F65E0U,
    0x800FB500U,
    0x800FB500U,
    0x800FB5B0U,
    0x800FB5B0U,
    0x800FB900U,
    0x800F65E0U,
    m132_data_img,
    176U,
    m132_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m132_desc.data_dir, m132_desc.data_nums, m132_desc.data_count);
    if (N64RecompInit(&m132_mem, &m132_cpu, &m132_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m132_desc.game, m132_desc.ovl_id, N64_ABI_KIND_1P, m132_desc.entry_addr);
}
