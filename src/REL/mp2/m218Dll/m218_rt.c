/* Auto-generated N64 overlay runtime glue for MP2 ovl 18 (m218: BOB-OMB Barrage) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m218_files.inc"

extern int m218_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m218_data_img[1344];

static N64RecompCtx m218_mem;
static N64CpuCtx m218_cpu;

static const N64OvlDesc m218_desc = {
    N64_GAME_MP2,
    18,
    218,
    DATADIR_M218,
    m218_data_nums,
    M218_DATA_COUNT,
    0x80102800U,
    0x80108D40U,
    0x80108D40U,
    0x80109280U,
    0x80109280U,
    0x8010A1E0U,
    0x80102800U,
    m218_data_img,
    1344U,
    m218_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m218_desc.data_dir, m218_desc.data_nums, m218_desc.data_count);
    if (N64RecompInit(&m218_mem, &m218_cpu, &m218_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m218_desc.game, m218_desc.ovl_id, N64_ABI_KIND_1V3, m218_desc.entry_addr);
}
