/* Auto-generated N64 overlay runtime glue for MP3 ovl 70 (m370: Dizzy Dinghies) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m370_files.inc"

extern int m370_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m370_data_img[2080];

static N64RecompCtx m370_mem;
static N64CpuCtx m370_cpu;

#define M370_SFX_RING 4
static s32 m370_sfx_handles[M370_SFX_RING];
static s32 m370_sfx_ttl[M370_SFX_RING];

static void m370_reset_state(void)
{
    s32 i;

    for (i = 0; i < M370_SFX_RING; i++) {
        m370_sfx_handles[i] = -1;
        m370_sfx_ttl[i] = 0;
    }
}

/* Pre-emptive fix: 0x0426 and 0x0427 in mpgcsnd.msm Bank 370 have bogus DSP loops
 * (nsamp=69990 @ 22050Hz ~= 3.17s, loopStart=5516, loopLen=64474) and are played untracked. */
void m370_fx_play_oneshot(N64CpuCtx *ctx)
{
    s32 h;
    s32 i;
    s32 slot;

    n64_call_sys(ctx, 0x8004AA88U);
    h = (s32)ctx->r[2];
    if (h >= 0) {
        slot = -1;
        for (i = 0; i < M370_SFX_RING; i++) {
            if (m370_sfx_handles[i] < 0) {
                slot = i;
                break;
            }
        }
        if (slot < 0) {
            slot = 0;
            if (m370_sfx_handles[0] >= 0) {
                N64FXStop(m370_sfx_handles[0]);
            }
        }
        m370_sfx_handles[slot] = h;
        m370_sfx_ttl[slot] = 95;
    }
}

static int m370_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x80106DF4U) {
        s32 i;
        for (i = 0; i < M370_SFX_RING; i++) {
            if (m370_sfx_handles[i] >= 0) {
                m370_sfx_ttl[i]--;
                if (m370_sfx_ttl[i] <= 0) {
                    N64FXStop(m370_sfx_handles[i]);
                    m370_sfx_handles[i] = -1;
                    m370_sfx_ttl[i] = 0;
                }
            }
        }
    }
    return m370_dispatch(ctx, addr);
}

static const N64OvlDesc m370_desc = {
    N64_GAME_MP3,
    70,
    370,
    DATADIR_M370,
    m370_data_nums,
    M370_DATA_COUNT,
    0x801059A0U,
    0x80109740U,
    0x80109740U,
    0x80109F60U,
    0x80109F60U,
    0x8010A150U,
    0x801059A0U,
    m370_data_img,
    2080U,
    m370_dispatch_wrap
};

void ObjectSetup(void)
{
    m370_reset_state();
    N64DataSetup(m370_desc.data_dir, m370_desc.data_nums, m370_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m370_desc.data_dir, 0));
    if (N64RecompInit(&m370_mem, &m370_cpu, &m370_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m370_desc.game, m370_desc.ovl_id, N64_ABI_KIND_1P, m370_desc.entry_addr);
}
