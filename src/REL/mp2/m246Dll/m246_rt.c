/* Auto-generated N64 overlay runtime glue for MP2 ovl 46 (m246: Hexagon Heat) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m246_files.inc"

extern int m246_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m246_data_img[704];

static N64RecompCtx m246_mem;
static N64CpuCtx m246_cpu;

static const N64OvlDesc m246_desc = {
    N64_GAME_MP2,
    46,
    246,
    DATADIR_M246,
    m246_data_nums,
    M246_DATA_COUNT,
    0x80102800U,
    0x80106520U,
    0x80106520U,
    0x801067E0U,
    0x801067E0U,
    0x80106870U,
    0x80102800U,
    m246_data_img,
    704U,
    m246_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m246_desc.data_dir, m246_desc.data_nums, m246_desc.data_count);
    if (N64RecompInit(&m246_mem, &m246_cpu, &m246_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m246_desc.game, m246_desc.ovl_id, N64_ABI_KIND_4P, m246_desc.entry_addr);
}
