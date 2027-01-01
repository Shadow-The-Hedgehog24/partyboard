/* Auto-generated N64 overlay runtime glue for MP3 ovl 65 (m365: Stardust Battle) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m365_files.inc"

extern int m365_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m365_data_img[3216];

static N64RecompCtx m365_mem;
static N64CpuCtx m365_cpu;

static s32 m365_sfx_511_handle = -1;
static s32 m365_sfx_511_ttl = 0;
static s32 m365_intro_st1_cnt = 0;
static s32 m365_intro_st2_cnt = 0;

/* Intro fn_80108120 waits for 0x800E4A90(player) == 1 (motion finished -> idle),
 * while mp3_player_status_get returns 2 when idle, stalling intro while 0x050C loops. */
void m365_intro_mot_check(N64CpuCtx *ctx)
{
    s16 phase = 0;
    u32 work = ctx->r[16];

    if (work != 0U) {
        phase = (s16)n64_rd16s(ctx, work + 0x3AU);
    }
    if (phase == 1) {
        m365_intro_st1_cnt++;
        if (m365_intro_st1_cnt >= 24) {
            m365_intro_st1_cnt = 0;
            m365_intro_st2_cnt = 0;
            ctx->r[2] = 1U;
            return;
        }
        ctx->r[2] = 0U;
        return;
    }
    if (phase == 2) {
        m365_intro_st2_cnt++;
        if (m365_intro_st2_cnt >= 35) {
            m365_intro_st2_cnt = 0;
            ctx->r[2] = 1U;
            return;
        }
        ctx->r[2] = 0U;
        return;
    }
    n64_call_sys(ctx, 0x800E4A90U);
}

/* Pre-emptive fix: 0x0511 in mpgcsnd.msm Bank 365 has a bogus DSP loop
 * (nsamp=7830 @ 11025Hz ~= 0.71s, loopStart=2758, loopLen=5072) and is played untracked. */
void m365_fx_play_511(N64CpuCtx *ctx)
{
    if (m365_sfx_511_handle >= 0) {
        N64FXStop(m365_sfx_511_handle);
        m365_sfx_511_handle = -1;
        m365_sfx_511_ttl = 0;
    }
    n64_call_sys(ctx, 0x8004AA88U);
    if ((s32)ctx->r[2] >= 0) {
        m365_sfx_511_handle = (s32)ctx->r[2];
        m365_sfx_511_ttl = 22;
    }
}

static int m365_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x80105DA0U && m365_sfx_511_handle >= 0) {
        m365_sfx_511_ttl--;
        if (m365_sfx_511_ttl <= 0) {
            N64FXStop(m365_sfx_511_handle);
            m365_sfx_511_handle = -1;
            m365_sfx_511_ttl = 0;
        }
    }
    return m365_dispatch(ctx, addr);
}

static const N64OvlDesc m365_desc = {
    N64_GAME_MP3,
    65,
    365,
    DATADIR_M365,
    m365_data_nums,
    M365_DATA_COUNT,
    0x801059A0U,
    0x80113CB0U,
    0x80113CB0U,
    0x80114940U,
    0x80114940U,
    0x80114BE0U,
    0x801059A0U,
    m365_data_img,
    3216U,
    m365_dispatch_wrap
};

void ObjectSetup(void)
{
    m365_sfx_511_handle = -1;
    m365_sfx_511_ttl = 0;
    m365_intro_st1_cnt = 0;
    m365_intro_st2_cnt = 0;
    N64DataSetup(m365_desc.data_dir, m365_desc.data_nums, m365_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m365_desc.data_dir, 0));
    if (N64RecompInit(&m365_mem, &m365_cpu, &m365_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m365_desc.game, m365_desc.ovl_id, N64_ABI_KIND_1P, m365_desc.entry_addr);
}
