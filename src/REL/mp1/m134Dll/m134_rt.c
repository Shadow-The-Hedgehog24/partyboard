/* Auto-generated N64 overlay runtime glue for MP1 ovl 34 (m134: Bombs Away) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m134_files.inc"

extern int m134_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m134_data_img[1744];

static N64RecompCtx m134_mem;
static N64CpuCtx m134_cpu;

static const N64OvlDesc m134_desc = {
    N64_GAME_MP1,
    34,
    134,
    DATADIR_M134,
    m134_data_nums,
    M134_DATA_COUNT,
    0x800F65E0U,
    0x800FFA70U,
    0x800FFA70U,
    0x80100140U,
    0x80100140U,
    0x80100C80U,
    0x800F65E0U,
    m134_data_img,
    1744U,
    m134_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m134_desc.data_dir, m134_desc.data_nums, m134_desc.data_count);
    if (N64RecompInit(&m134_mem, &m134_cpu, &m134_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m134_desc.game, m134_desc.ovl_id, N64_ABI_KIND_4P, m134_desc.entry_addr);
}
