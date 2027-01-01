/* N64 overlay runtime glue for MP2 ovl 6 (m206: Mallet-Go-Round) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m206_files.inc"

extern int m206_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m206_data_img[512];

static N64RecompCtx m206_mem;
static N64CpuCtx m206_cpu;

/* Track one-shot hammer-hit smoke HMFs so they auto-hide after playback */
#define M206_SMOKE_SLOTS 8
static s16 m206_smoke_hmf[M206_SMOKE_SLOTS];
static s16 m206_smoke_timer[M206_SMOKE_SLOTS];

void m206_smoke_trigger(s16 hmf_id)
{
    s32 i;
    s32 free_idx = -1;

    if (hmf_id < 0) {
        return;
    }
    for (i = 0; i < M206_SMOKE_SLOTS; i++) {
        if (m206_smoke_hmf[i] == hmf_id) {
            m206_smoke_timer[i] = 36;
            return;
        }
        if (m206_smoke_hmf[i] < 0 && free_idx < 0) {
            free_idx = i;
        }
    }
    if (free_idx >= 0) {
        m206_smoke_hmf[free_idx] = hmf_id;
        m206_smoke_timer[free_idx] = 36;
    }
}

void m206_smoke_tick(N64CpuCtx *ctx)
{
    s32 i;
    u32 sr4, sr5, sr6;

    if (ctx == NULL) {
        return;
    }
    for (i = 0; i < M206_SMOKE_SLOTS; i++) {
        if (m206_smoke_hmf[i] >= 0 && m206_smoke_timer[i] > 0) {
            m206_smoke_timer[i]--;
            if (m206_smoke_timer[i] == 0) {
                sr4 = ctx->r[4];
                sr5 = ctx->r[5];
                sr6 = ctx->r[6];
                ctx->r[4] = (u32)(s32)m206_smoke_hmf[i];
                ctx->r[5] = 4U;
                ctx->r[6] = 4U;
                N64Abi_ModelAttrSet(ctx);
                ctx->r[4] = sr4;
                ctx->r[5] = sr5;
                ctx->r[6] = sr6;
                m206_smoke_hmf[i] = -1;
            }
        }
    }
}

static const N64OvlDesc m206_desc = {
    N64_GAME_MP2,
    6,
    206,
    DATADIR_M206,
    m206_data_nums,
    M206_DATA_COUNT,
    0x80102800U,
    0x80108450U,
    0x80108450U,
    0x80108650U,
    0x80108650U,
    0x801087B0U,
    0x80102800U,
    m206_data_img,
    512U,
    m206_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < M206_SMOKE_SLOTS; i++) {
        m206_smoke_hmf[i] = -1;
        m206_smoke_timer[i] = 0;
    }
    N64DataSetup(m206_desc.data_dir, m206_desc.data_nums, m206_desc.data_count);
    if (N64RecompInit(&m206_mem, &m206_cpu, &m206_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m206_desc.game, m206_desc.ovl_id, N64_ABI_KIND_1P, m206_desc.entry_addr);
}
