/* Auto-generated N64 overlay runtime glue for MP3 ovl 54 (m354: Motor Rooter) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/memory.h"
#include "game/sprite.h"
#include "datadir_enum.h"
#include "m354_files.inc"

extern int m354_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m354_data_img[8816];

static N64RecompCtx m354_mem;
static N64CpuCtx m354_cpu;

/* Fix #1: N64Abi_EsprReadFile forgets to write anm_vaddr + 0x1AU (pal_cnt).
 * For 0x0057000F (CI8 electricity, 23-color palette at file_vaddr + 26 = 0x17),
 * pal_cnt == 0 caused fn_8010EFF8/fn_8010FC10 to skip G_LOADTLUT and draw raw
 * CI8 indices as corrupted greyscale. Populate pal_cnt right after EsprReadFile. */
void m354_espr_read_file(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 idx;

    n64_call_sys(ctx, 0x8000B838U);
    idx = (s16)(ctx->r[2] & 0xFFFFU);
    st = N64AbiStateGet();
    if (st != NULL && idx >= 0 && idx < st->espr_anm_cnt && st->espr_anms[idx].used) {
        u32 anm_vaddr = st->espr_anms[idx].anm_vaddr;
        u32 file_vaddr = st->espr_anms[idx].file_vaddr;
        u32 pal_vaddr = st->espr_anms[idx].pal_vaddr;
        if (anm_vaddr != 0U && file_vaddr != 0U && pal_vaddr != 0U) {
            u16 pal_cnt = (u16)n64_rd8u(ctx, file_vaddr + 26U);
            n64_wr16(ctx, anm_vaddr + 0x1AU, pal_cnt);
        }
    }
}

/* Fix #2: Replace center-map player icons with real MP4/guest/N64-skin portraits. */
void m354_replace_map_icon(N64CpuCtx *ctx)
{
    N64AbiState *st;
    u32 slot;
    s32 pidx;
    s16 icon_slot;
    u32 tbl;
    s16 n64_grp;
    s16 mp4_grp;
    s16 chr;
    s32 icon_num;
    void *raw;
    ANIMDATA *anim;
    s16 spr;
    f32 px;
    f32 py;

    st = N64AbiStateGet();
    if (st == NULL) {
        return;
    }
    slot = n64_rd32(ctx, ctx->r[18] + 0x4CU);
    pidx = (s32)n64_rd16s(ctx, 0x801137D4U + (slot << 1U));
    if (pidx < 0 || pidx >= 4) {
        return;
    }
    icon_slot = (s16)(ctx->r[16] & 0xFFFFU);
    tbl = n64_rd32(ctx, 0x801137E0U);
    if (tbl == 0U || icon_slot < 0) {
        return;
    }
    n64_grp = (s16)n64_rd8u(ctx, tbl + (u32)icon_slot * 8U + 1U);
    if (n64_grp < 0 || n64_grp >= N64_ABI_SPR_GRP_MAX || !st->spr_grps[n64_grp].used) {
        return;
    }
    mp4_grp = st->spr_grps[n64_grp].mp4_grp;
    if (mp4_grp < 0) {
        return;
    }
    chr = GWPlayerCfg[pidx].character;
    if (chr < 0 || chr >= CHARNO_MAX) {
        return;
    }
    (void)CharGuestHeadDataNum(chr);
    icon_num = DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (s32)chr);
    raw = HuDataSelHeapReadNum(icon_num, HU_MEMNUM_OVL, HEAP_MODEL);
    if (raw != NULL) {
        anim = HuSprAnimRead(raw);
        if (anim != NULL) {
            px = st->spr_grps[n64_grp].member_x[0];
            py = st->spr_grps[n64_grp].member_y[0];
            HuSprGrpMemberKill(mp4_grp, 0);
            st->spr_grps[n64_grp].member_spr[0] = -1;
            spr = HuSprCreate(anim, 0, 0);
            if (spr >= 0) {
                HuSprGrpMemberSet(mp4_grp, 0, spr);
                st->spr_grps[n64_grp].member_spr[0] = spr;
                HuSprPosSet(mp4_grp, 0, N64_SCR_X(px), N64_SCR_Y(py));
                HuSprDrawNoSet(mp4_grp, 0, 0);
                HuSprBankSet(mp4_grp, 0, 0);
                HuSprSpeedSet(mp4_grp, 0, 0.0f);
                HuSprScaleSet(mp4_grp, 0, 0.50f, 0.50f);
                HuSprAttrReset(mp4_grp, 0, HUSPR_ATTR_DISPOFF);
            }
        }
        HuDataDirClose(DATADIR_BOARD);
    }
}

static const N64OvlDesc m354_desc = {
    N64_GAME_MP3,
    54,
    354,
    DATADIR_M354,
    m354_data_nums,
    M354_DATA_COUNT,
    0x801059A0U,
    0x80111550U,
    0x80111550U,
    0x801137C0U,
    0x801137C0U,
    0x801137F0U,
    0x801059A0U,
    m354_data_img,
    8816U,
    m354_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m354_desc.data_dir, m354_desc.data_nums, m354_desc.data_count);
    if (N64RecompInit(&m354_mem, &m354_cpu, &m354_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m354_desc.game, m354_desc.ovl_id, N64_ABI_KIND_DUEL, m354_desc.entry_addr);
}
