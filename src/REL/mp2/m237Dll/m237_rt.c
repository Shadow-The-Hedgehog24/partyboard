/* Auto-generated N64 overlay runtime glue for MP2 ovl 37 (m237: Mecha-Marathon) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m237_files.inc"

extern int m237_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m237_data_img[1104];

static N64RecompCtx m237_mem;
static N64CpuCtx m237_cpu;

static const N64OvlDesc m237_desc = {
    N64_GAME_MP2,
    37,
    237,
    DATADIR_M237,
    m237_data_nums,
    M237_DATA_COUNT,
    0x80102800U,
    0x80108010U,
    0x80108010U,
    0x80108460U,
    0x80108460U,
    0x80109470U,
    0x80102800U,
    m237_data_img,
    1104U,
    m237_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m237_desc.data_dir, m237_desc.data_nums, m237_desc.data_count);
    if (N64RecompInit(&m237_mem, &m237_cpu, &m237_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m237_desc.game, m237_desc.ovl_id, N64_ABI_KIND_4P, m237_desc.entry_addr);
}
