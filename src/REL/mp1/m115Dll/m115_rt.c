/* Auto-generated N64 overlay runtime glue for MP1 ovl 15 (m115: Whack-a-Plant) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m115_files.inc"

extern int m115_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m115_data_img[272];

static N64RecompCtx m115_mem;
static N64CpuCtx m115_cpu;

static const N64OvlDesc m115_desc = {
    N64_GAME_MP1,
    15,
    115,
    DATADIR_M115,
    m115_data_nums,
    M115_DATA_COUNT,
    0x800F65E0U,
    0x800FB580U,
    0x800FB580U,
    0x800FB690U,
    0x800FB690U,
    0x800FB750U,
    0x800F65E0U,
    m115_data_img,
    272U,
    m115_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m115_desc.data_dir, m115_desc.data_nums, m115_desc.data_count);
    if (N64RecompInit(&m115_mem, &m115_cpu, &m115_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m115_desc.game, m115_desc.ovl_id, N64_ABI_KIND_1P, m115_desc.entry_addr);
}
