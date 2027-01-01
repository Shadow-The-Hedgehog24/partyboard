/* Auto-generated N64 overlay runtime glue for MP1 ovl 50 (m150: Tug o' War) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m150_files.inc"

extern int m150_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m150_data_img[768];

static N64RecompCtx m150_mem;
static N64CpuCtx m150_cpu;

static const N64OvlDesc m150_desc = {
    N64_GAME_MP1,
    50,
    150,
    DATADIR_M150,
    m150_data_nums,
    M150_DATA_COUNT,
    0x800F65E0U,
    0x800FDAE0U,
    0x800FDAE0U,
    0x800FDDE0U,
    0x800FDDE0U,
    0x800FDFC0U,
    0x800F65E0U,
    m150_data_img,
    768U,
    m150_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m150_desc.data_dir, m150_desc.data_nums, m150_desc.data_count);
    if (N64RecompInit(&m150_mem, &m150_cpu, &m150_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m150_desc.game, m150_desc.ovl_id, N64_ABI_KIND_1V3, m150_desc.entry_addr);
}
