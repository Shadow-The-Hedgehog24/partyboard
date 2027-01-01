/* Auto-generated N64 overlay runtime glue for MP2 ovl 68 (m268: Mushroom Brew) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m268_files.inc"

extern int m268_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m268_data_img[1376];

static N64RecompCtx m268_mem;
static N64CpuCtx m268_cpu;

static const N64OvlDesc m268_desc = {
    N64_GAME_MP2,
    68,
    268,
    DATADIR_M268,
    m268_data_nums,
    M268_DATA_COUNT,
    0x80102800U,
    0x80108920U,
    0x80108920U,
    0x80108E80U,
    0x80108E80U,
    0x80109060U,
    0x80102800U,
    m268_data_img,
    1376U,
    m268_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m268_desc.data_dir, m268_desc.data_nums, m268_desc.data_count);
    if (N64RecompInit(&m268_mem, &m268_cpu, &m268_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m268_desc.game, m268_desc.ovl_id, N64_ABI_KIND_DUEL, m268_desc.entry_addr);
}
