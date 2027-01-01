/* Auto-generated N64 overlay runtime glue for MP1 ovl 28 (m128: Grab Bag) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m128_files.inc"

extern int m128_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m128_data_img[400];

static N64RecompCtx m128_mem;
static N64CpuCtx m128_cpu;

static const N64OvlDesc m128_desc = {
    N64_GAME_MP1,
    28,
    128,
    DATADIR_M128,
    m128_data_nums,
    M128_DATA_COUNT,
    0x800F65E0U,
    0x800FB090U,
    0x800FB090U,
    0x800FB220U,
    0x800FB220U,
    0x800FB2A0U,
    0x800F65E0U,
    m128_data_img,
    400U,
    m128_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m128_desc.data_dir, m128_desc.data_nums, m128_desc.data_count);
    if (N64RecompInit(&m128_mem, &m128_cpu, &m128_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m128_desc.game, m128_desc.ovl_id, N64_ABI_KIND_4P, m128_desc.entry_addr);
}
