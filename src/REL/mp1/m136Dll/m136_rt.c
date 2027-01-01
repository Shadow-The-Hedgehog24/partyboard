/* Auto-generated N64 overlay runtime glue for MP1 ovl 36 (m136: Coin Shower Flower) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m136_files.inc"

extern int m136_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m136_data_img[288];

static N64RecompCtx m136_mem;
static N64CpuCtx m136_cpu;

static const N64OvlDesc m136_desc = {
    N64_GAME_MP1,
    36,
    136,
    DATADIR_M136,
    m136_data_nums,
    M136_DATA_COUNT,
    0x800F65E0U,
    0x800FAD30U,
    0x800FAD30U,
    0x800FAE50U,
    0x800FAE50U,
    0x800FAE70U,
    0x800F65E0U,
    m136_data_img,
    288U,
    m136_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m136_desc.data_dir, m136_desc.data_nums, m136_desc.data_count);
    if (N64RecompInit(&m136_mem, &m136_cpu, &m136_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m136_desc.game, m136_desc.ovl_id, N64_ABI_KIND_1V3, m136_desc.entry_addr);
}
