/* Auto-generated N64 overlay runtime glue for MP2 ovl 54 (m254: Dizzy Dancing) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m254_files.inc"

extern int m254_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m254_data_img[640];

static N64RecompCtx m254_mem;
static N64CpuCtx m254_cpu;

static const N64OvlDesc m254_desc = {
    N64_GAME_MP2,
    54,
    254,
    DATADIR_M254,
    m254_data_nums,
    M254_DATA_COUNT,
    0x80102800U,
    0x801075D0U,
    0x801075D0U,
    0x80107850U,
    0x80107850U,
    0x80108800U,
    0x80102800U,
    m254_data_img,
    640U,
    m254_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m254_desc.data_dir, m254_desc.data_nums, m254_desc.data_count);
    if (N64RecompInit(&m254_mem, &m254_cpu, &m254_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m254_desc.game, m254_desc.ovl_id, N64_ABI_KIND_4P, m254_desc.entry_addr);
}
