/* Auto-generated N64 overlay runtime glue for MP1 ovl 7 (m107: Hot Bob-omb) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m107_files.inc"

extern int m107_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m107_data_img[2864];

static N64RecompCtx m107_mem;
static N64CpuCtx m107_cpu;

static const N64OvlDesc m107_desc = {
    N64_GAME_MP1,
    7,
    107,
    DATADIR_M107,
    m107_data_nums,
    M107_DATA_COUNT,
    0x800F65E0U,
    0x800F9D30U,
    0x800F9D30U,
    0x800FA860U,
    0x800FA860U,
    0x800FA9C0U,
    0x800F65E0U,
    m107_data_img,
    2864U,
    m107_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m107_desc.data_dir, m107_desc.data_nums, m107_desc.data_count);
    if (N64RecompInit(&m107_mem, &m107_cpu, &m107_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m107_desc.game, m107_desc.ovl_id, N64_ABI_KIND_4P, m107_desc.entry_addr);
}
