/* Auto-generated N64 overlay runtime glue for MP2 ovl 66 (m266: Saber Slashes) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m266_files.inc"

extern int m266_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m266_data_img[1232];

static N64RecompCtx m266_mem;
static N64CpuCtx m266_cpu;

static const N64OvlDesc m266_desc = {
    N64_GAME_MP2,
    66,
    266,
    DATADIR_M266,
    m266_data_nums,
    M266_DATA_COUNT,
    0x80102800U,
    0x801098A0U,
    0x801098A0U,
    0x80109D70U,
    0x80109D70U,
    0x8010A120U,
    0x80102800U,
    m266_data_img,
    1232U,
    m266_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m266_desc.data_dir, m266_desc.data_nums, m266_desc.data_count);
    if (N64RecompInit(&m266_mem, &m266_cpu, &m266_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m266_desc.game, m266_desc.ovl_id, N64_ABI_KIND_DUEL, m266_desc.entry_addr);
}
