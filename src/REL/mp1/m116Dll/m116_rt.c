/* Auto-generated N64 overlay runtime glue for MP1 ovl 16 (m116: Bash 'n' Cash) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m116_files.inc"

extern int m116_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m116_data_img[416];

static N64RecompCtx m116_mem;
static N64CpuCtx m116_cpu;

static const N64OvlDesc m116_desc = {
    N64_GAME_MP1,
    16,
    116,
    DATADIR_M116,
    m116_data_nums,
    M116_DATA_COUNT,
    0x800F65E0U,
    0x800FE3A0U,
    0x800FE3A0U,
    0x800FE540U,
    0x800FE540U,
    0x800FE760U,
    0x800F65E0U,
    m116_data_img,
    416U,
    m116_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m116_desc.data_dir, m116_desc.data_nums, m116_desc.data_count);
    if (N64RecompInit(&m116_mem, &m116_cpu, &m116_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m116_desc.game, m116_desc.ovl_id, N64_ABI_KIND_1V3, m116_desc.entry_addr);
}
