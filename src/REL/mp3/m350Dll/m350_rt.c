/* Auto-generated N64 overlay runtime glue for MP3 ovl 50 (m350: Popgun Pick-Off) */
#include "n64mg/n64_abi.h"
#include "game/charhook.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "game/sprite.h"
#include "datadir_enum.h"
#include "m350_files.inc"

extern int m350_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m350_data_img[1600];

static N64RecompCtx m350_mem;
static N64CpuCtx m350_cpu;
static u32 m350_last_se900_frame;

static f32 m350_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static void m350_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = val;
    n64_wr32(ctx, addr, cvt.u);
}

/* Fix #1: Replace N64 scoreboard portraits with real MP4/guest/N64-skin portraits. */
void m350_replace_scoreboard_icons(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 n64_grp;
    s16 mp4_grp;
    s32 i;
    s32 opened = 0;

    st = N64AbiStateGet();
    if (st == NULL) {
        return;
    }
    n64_grp = (s16)n64_rd16s(ctx, ctx->r[16] + 0x8U);
    if (n64_grp < 0 || n64_grp >= N64_ABI_SPR_GRP_MAX || !st->spr_grps[n64_grp].used) {
        return;
    }
    mp4_grp = st->spr_grps[n64_grp].mp4_grp;
    if (mp4_grp < 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        u32 pobj = n64_rd32(ctx, 0x800EC598U + (u32)i * 4U);
        s32 pidx = i;
        s16 chr;
        s32 icon_num;
        void *raw;
        ANIMDATA *anim;
        s16 spr;
        f32 px;
        f32 py;

        if (pobj != 0U) {
            u32 work = n64_rd32(ctx, pobj + 0x5CU);
            if (work != 0U) {
                s32 p = (s32)n64_rd8s(ctx, work + 0x59U);
                if (p >= 0 && p < 4) {
                    pidx = p;
                }
            }
        }
        chr = GWPlayerCfg[pidx].character;
        if (chr < 0 || chr >= CHARNO_MAX) {
            continue;
        }
        (void)CharGuestHeadDataNum(chr);
        icon_num = DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (s32)chr);
        opened = 1;
        raw = HuDataSelHeapReadNum(icon_num, HU_MEMNUM_OVL, HEAP_MODEL);
        if (raw == NULL) {
            continue;
        }
        anim = HuSprAnimRead(raw);
        if (anim == NULL) {
            continue;
        }
        px = st->spr_grps[n64_grp].member_x[i];
        py = st->spr_grps[n64_grp].member_y[i];
        HuSprGrpMemberKill(mp4_grp, (s16)i);
        st->spr_grps[n64_grp].member_spr[i] = -1;
        spr = HuSprCreate(anim, 0, 0);
        if (spr >= 0) {
            HuSprGrpMemberSet(mp4_grp, (s16)i, spr);
            st->spr_grps[n64_grp].member_spr[i] = spr;
            HuSprPosSet(mp4_grp, (s16)i, N64_SCR_X(px), N64_SCR_Y(py));
            HuSprDrawNoSet(mp4_grp, (s16)i, 0);
            HuSprBankSet(mp4_grp, (s16)i, 0);
            HuSprSpeedSet(mp4_grp, (s16)i, 0.0f);
            HuSprScaleSet(mp4_grp, (s16)i, 0.56f, 0.56f);
            HuSprAttrReset(mp4_grp, (s16)i, HUSPR_ATTR_DISPOFF);
        }
    }
    if (opened) {
        HuDataDirClose(DATADIR_BOARD);
    }
}

/* Fix #2: Replace no-op fn_80108FE4 (Hu3DModelBoneMtxCompute) which returned (0,0,0)
 * with the live world position of the player's right-hand gun hook bone. */
void m350_get_gun_pos(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 hmf_id;
    u32 out_vaddr;
    Vec pos;
    s32 got = 0;

    hmf_id = (s16)(ctx->r[4] & 0xFFFFU);
    out_vaddr = ctx->r[7];
    if (out_vaddr == 0U) {
        return;
    }
    pos.x = 0.0f;
    pos.y = 55.0f;
    pos.z = 0.0f;
    st = N64AbiStateGet();
    if (st != NULL && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used) {
        s32 pidx = st->hmfs[hmf_id].player_idx;
        if (pidx >= 0 && pidx < 4 && N64Abi_PlayerBonePosGet(pidx, CHAR_HOOK_HAND_R, &pos)) {
            got = 1;
        }
        if (!got && st->hmfs[hmf_id].char_no >= 0 &&
            CharHookPosGet(st->hmfs[hmf_id].char_no, CHAR_HOOK_HAND_R, &pos)) {
            got = 1;
        }
        if (!got && st->hmf_pool_vaddr != 0U) {
            u32 h = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
            pos.x = m350_rd_f32(ctx, h + 0x0CU);
            pos.y = m350_rd_f32(ctx, h + 0x10U) + 55.0f;
            pos.z = m350_rd_f32(ctx, h + 0x14U);
        }
    }
    m350_wr_f32(ctx, out_vaddr + 0x0U, pos.x);
    m350_wr_f32(ctx, out_vaddr + 0x4U, pos.y);
    m350_wr_f32(ctx, out_vaddr + 0x8U, pos.z);
}

/* Fix #3: Deduplicate SE 0x499 (SE 900) calls within a 2-frame window when multiple
 * targets spawn on the same frame, avoiding MSM ErrorNo -33 polyphony overflow. */
void m350_fx_play_dedup(N64CpuCtx *ctx)
{
    if (m350_last_se900_frame != 0U && (N64FrameCount - m350_last_se900_frame) < 2U) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    m350_last_se900_frame = N64FrameCount;
    n64_call_sys(ctx, 0x8004AA88U);
}

static const N64OvlDesc m350_desc = {
    N64_GAME_MP3,
    50,
    350,
    DATADIR_M350,
    m350_data_nums,
    M350_DATA_COUNT,
    0x801059A0U,
    0x8010C590U,
    0x8010C590U,
    0x8010CBD0U,
    0x8010CBD0U,
    0x8010DEE0U,
    0x801059A0U,
    m350_data_img,
    1600U,
    m350_dispatch
};

void ObjectSetup(void)
{
    m350_last_se900_frame = 0U;
    N64DataSetup(m350_desc.data_dir, m350_desc.data_nums, m350_desc.data_count);
    if (N64RecompInit(&m350_mem, &m350_cpu, &m350_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m350_desc.game, m350_desc.ovl_id, N64_ABI_KIND_DUEL, m350_desc.entry_addr);
}
