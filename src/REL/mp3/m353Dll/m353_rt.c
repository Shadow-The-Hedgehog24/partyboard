/* Auto-generated N64 overlay runtime glue for MP3 ovl 53 (m353: Baby Bowser Bonkers) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "game/sprite.h"
#include "datadir_enum.h"
#include "m353_files.inc"

extern int m353_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m353_data_img[2048];

static N64RecompCtx m353_mem;
static N64CpuCtx m353_cpu;
static HSFOBJECT *m353_bg_children[4];

static f32 m353_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static void m353_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = val;
    n64_wr32(ctx, addr, cvt.u);
}

/* Fix #1: Fix HMF-to-HSF sibling-parenting bug on 0x00560001 (stage floor + 14 holes)
 * and 0x00560002 (backdrop). In 0x00560001, obj[1] (floor) is at y = -394.2 while
 * holes 1..13 (obj[4,6..28]) were reparented to obj[0] at y = +433.3 (floating in air).
 * Shift all flattened hole objects down by obj[1].base.pos.y, and reparent obj[3] -> obj[1]
 * in 0x00560002. */
void m353_model_load_stage(N64CpuCtx *ctx)
{
    N64AbiState *st;
    u32 data_id;
    s16 hmf_id;
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 oi;

    data_id = ctx->r[4];
    n64_call_sys(ctx, 0x8000B0A0U);
    hmf_id = (s16)(ctx->r[2] & 0xFFFFU);
    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return;
    }
    if (data_id == 0x00560001U && hsf->objectNum >= 28) {
        f32 dy = hsf->object[1].mesh.base.pos.y;
        if (dy < -300.0f) {
            for (oi = 4; oi < hsf->objectNum; oi++) {
                HSFOBJECT *o = &hsf->object[oi];
                if (o->mesh.parent == &hsf->object[0] && o->mesh.base.pos.y > 300.0f) {
                    o->mesh.base.pos.y += dy;
                    o->mesh.curr.pos.y += dy;
                }
            }
        }
    } else if (data_id == 0x00560002U && hsf->objectNum == 4) {
        HSFOBJECT *root = &hsf->object[0];
        HSFOBJECT *par = &hsf->object[1];
        HSFOBJECT *ch = &hsf->object[3];
        if (ch->mesh.parent == root) {
            u32 i;
            u32 dst = 0U;
            u32 pc = 0U;
            for (i = 0U; i < root->mesh.childrenCount; i++) {
                if (root->mesh.children[i] != ch) {
                    root->mesh.children[dst++] = root->mesh.children[i];
                }
            }
            root->mesh.childrenCount = dst;
            for (i = 0U; i < par->mesh.childrenCount && pc < 3U; i++) {
                m353_bg_children[pc++] = par->mesh.children[i];
            }
            m353_bg_children[pc++] = ch;
            par->mesh.children = m353_bg_children;
            par->mesh.childrenCount = pc;
            ch->mesh.parent = par;
        }
    }
}

/* Fix #2: Temporarily clear lib_mode (0x800EB739) around mp3_player_tick so Batch 6's
 * lib_mode == 0 gate does not block A-button Jump / Ground Pound in this duel minigame,
 * while retaining rectangular stage bounds clamping to +/-900.0f. */
void m353_player_tick(N64CpuCtx *ctx)
{
    u32 obj_vaddr;
    u8 saved_mode;
    f32 px, pz;
    s32 clamped;

    obj_vaddr = ctx->r[4];
    saved_mode = (u8)n64_rd8u(ctx, 0x800EB739U);
    n64_wr8(ctx, 0x800EB739U, 0U);
    n64_call_sys(ctx, 0x800DDD94U);
    n64_wr8(ctx, 0x800EB739U, saved_mode);

    if (obj_vaddr == 0U) {
        return;
    }
    px = m353_rd_f32(ctx, obj_vaddr + 0x18U);
    pz = m353_rd_f32(ctx, obj_vaddr + 0x20U);
    clamped = 0;
    if (px < -900.0f) {
        px = -900.0f;
        clamped = 1;
    } else if (px > 900.0f) {
        px = 900.0f;
        clamped = 1;
    }
    if (pz < -900.0f) {
        pz = -900.0f;
        clamped = 1;
    } else if (pz > 900.0f) {
        pz = 900.0f;
        clamped = 1;
    }
    if (clamped) {
        u32 hmf_base;
        u32 mdl_ptr;

        m353_wr_f32(ctx, obj_vaddr + 0x18U, px);
        m353_wr_f32(ctx, obj_vaddr + 0x20U, pz);
        hmf_base = n64_rd32(ctx, 0x800D03F8U);
        mdl_ptr = n64_rd32(ctx, obj_vaddr + 0x40U);
        if (hmf_base != 0U && mdl_ptr != 0U) {
            s16 hmf_id = (s16)n64_rd16s(ctx, mdl_ptr);
            s16 shd_id = (s16)n64_rd16s(ctx, mdl_ptr + 2U);
            if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
                u32 h = hmf_base + (u32)hmf_id * N64_HMF_STRIDE;
                m353_wr_f32(ctx, h + 0x0CU, px);
                m353_wr_f32(ctx, h + 0x14U, pz);
            }
            if (shd_id >= 0 && shd_id < N64_ABI_HMF_MAX) {
                u32 h = hmf_base + (u32)shd_id * N64_HMF_STRIDE;
                m353_wr_f32(ctx, h + 0x0CU, px);
                m353_wr_f32(ctx, h + 0x14U, pz);
            }
        }
    }
}

/* Fix #3: Replace member 2 of the scorecard HuSprGrp with the real MP4/guest/N64-skin portrait. */
void m353_replace_scorecard_icon(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 n64_grp;
    s16 mp4_grp;
    s32 slot;
    s32 pidx;
    u32 pobj;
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
    n64_grp = (s16)(ctx->r[18] & 0xFFFFU);
    if (n64_grp < 0 || n64_grp >= N64_ABI_SPR_GRP_MAX || !st->spr_grps[n64_grp].used) {
        return;
    }
    mp4_grp = st->spr_grps[n64_grp].mp4_grp;
    if (mp4_grp < 0) {
        return;
    }
    slot = (ctx->r[21] == 0x38U) ? 0 : 1;
    pidx = slot;
    pobj = n64_rd32(ctx, 0x800EC598U + (u32)slot * 4U);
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
        return;
    }
    (void)CharGuestHeadDataNum(chr);
    icon_num = DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (s32)chr);
    raw = HuDataSelHeapReadNum(icon_num, HU_MEMNUM_OVL, HEAP_MODEL);
    if (raw != NULL) {
        anim = HuSprAnimRead(raw);
        if (anim != NULL) {
            px = st->spr_grps[n64_grp].member_x[2];
            py = st->spr_grps[n64_grp].member_y[2];
            HuSprGrpMemberKill(mp4_grp, 2);
            st->spr_grps[n64_grp].member_spr[2] = -1;
            spr = HuSprCreate(anim, 0, 0);
            if (spr >= 0) {
                HuSprGrpMemberSet(mp4_grp, 2, spr);
                st->spr_grps[n64_grp].member_spr[2] = spr;
                HuSprPosSet(mp4_grp, 2, N64_SCR_X(px), N64_SCR_Y(py));
                HuSprDrawNoSet(mp4_grp, 2, 0);
                HuSprBankSet(mp4_grp, 2, 0);
                HuSprSpeedSet(mp4_grp, 2, 0.0f);
                HuSprScaleSet(mp4_grp, 2, 0.56f, 0.56f);
                HuSprAttrReset(mp4_grp, 2, HUSPR_ATTR_DISPOFF);
            }
        }
        HuDataDirClose(DATADIR_BOARD);
    }
}

static const N64OvlDesc m353_desc = {
    N64_GAME_MP3,
    53,
    353,
    DATADIR_M353,
    m353_data_nums,
    M353_DATA_COUNT,
    0x801059A0U,
    0x8010B400U,
    0x8010B400U,
    0x8010BC00U,
    0x8010BC00U,
    0x8010BD30U,
    0x801059A0U,
    m353_data_img,
    2048U,
    m353_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m353_desc.data_dir, m353_desc.data_nums, m353_desc.data_count);
    if (N64RecompInit(&m353_mem, &m353_cpu, &m353_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m353_desc.game, m353_desc.ovl_id, N64_ABI_KIND_DUEL, m353_desc.entry_addr);
}
