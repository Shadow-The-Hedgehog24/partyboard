/* Auto-generated N64 overlay runtime glue for MP2 ovl 36 (m236: TOAD in the Box) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m236_files.inc"

extern int m236_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m236_data_img[2192];

static N64RecompCtx m236_mem;
static N64CpuCtx m236_cpu;

static const N64OvlDesc m236_desc = {
    N64_GAME_MP2,
    36,
    236,
    DATADIR_M236,
    m236_data_nums,
    M236_DATA_COUNT,
    0x80102800U,
    0x8010AB00U,
    0x8010AB00U,
    0x8010B390U,
    0x8010B390U,
    0x8010B4E0U,
    0x80102800U,
    m236_data_img,
    2192U,
    m236_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m236_desc.data_dir, m236_desc.data_nums, m236_desc.data_count);
    if (N64RecompInit(&m236_mem, &m236_cpu, &m236_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m236_desc.game, m236_desc.ovl_id, N64_ABI_KIND_4P, m236_desc.entry_addr);
}
