/* Auto-generated N64 overlay runtime glue for MP2 ovl 50 (m250: Sneak 'n' Snore) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m250_files.inc"

extern int m250_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m250_data_img[352];

static N64RecompCtx m250_mem;
static N64CpuCtx m250_cpu;

static const N64OvlDesc m250_desc = {
    N64_GAME_MP2,
    50,
    250,
    DATADIR_M250,
    m250_data_nums,
    M250_DATA_COUNT,
    0x80102800U,
    0x801082B0U,
    0x801082B0U,
    0x80108410U,
    0x80108410U,
    0x801084C0U,
    0x80102800U,
    m250_data_img,
    352U,
    m250_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m250_desc.data_dir, m250_desc.data_nums, m250_desc.data_count);
    if (N64RecompInit(&m250_mem, &m250_cpu, &m250_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m250_desc.game, m250_desc.ovl_id, N64_ABI_KIND_4P, m250_desc.entry_addr);
}
