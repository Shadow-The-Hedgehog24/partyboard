/* Auto-generated N64 overlay runtime glue for MP1 ovl 20 (m120: Coin Block Blitz) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m120_files.inc"

extern int m120_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m120_data_img[192];

static N64RecompCtx m120_mem;
static N64CpuCtx m120_cpu;

void m120_block_bounds_init(N64CpuCtx *ctx, u32 block_obj)
{
    u32 sr2 = ctx->r[2];
    u32 sr4 = ctx->r[4];
    u32 sr5 = ctx->r[5];
    u32 sr6 = ctx->r[6];
    u32 sr7 = ctx->r[7];
    u32 sr29 = ctx->r[29];

    if (block_obj == 0U) {
        return;
    }
    ctx->r[29] = sr29 - 0x20U;
    /* min_z = -50.0f, max_x = 49.0f, max_z = 50.0f */
    n64_wr32(ctx, ctx->r[29] + 0x10U, 0xC2480000U);
    n64_wr32(ctx, ctx->r[29] + 0x14U, 0x42440000U);
    n64_wr32(ctx, ctx->r[29] + 0x18U, 0x42480000U);
    ctx->r[4] = block_obj;
    ctx->r[5] = 0x42C60000U; /* top_y = 99.0f */
    ctx->r[6] = 0x42C60000U; /* h = 99.0f */
    ctx->r[7] = 0xC2440000U; /* min_x = -49.0f */
    n64_call_sys(ctx, 0x80009058U);
    ctx->r[2] = sr2;
    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
    ctx->r[6] = sr6;
    ctx->r[7] = sr7;
    ctx->r[29] = sr29;
}

static const N64OvlDesc m120_desc = {
    N64_GAME_MP1,
    20,
    120,
    DATADIR_M120,
    m120_data_nums,
    M120_DATA_COUNT,
    0x800F65E0U,
    0x800FA7C0U,
    0x800FA7C0U,
    0x800FA880U,
    0x800FA880U,
    0x800FAAF0U,
    0x800F65E0U,
    m120_data_img,
    192U,
    m120_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m120_desc.data_dir, m120_desc.data_nums, m120_desc.data_count);
    if (N64RecompInit(&m120_mem, &m120_cpu, &m120_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m120_desc.game, m120_desc.ovl_id, N64_ABI_KIND_4P, m120_desc.entry_addr);
}
