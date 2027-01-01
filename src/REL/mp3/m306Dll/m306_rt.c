/* Auto-generated N64 overlay runtime glue for MP3 ovl 6 (m306: Hide and Sneak) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m306_files.inc"

extern int m306_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m306_data_img[1008];

static N64RecompCtx m306_mem;
static N64CpuCtx m306_cpu;

/* Foreground stick direction indicator sprites (0x80270008..0x8027000B) */
static s16 m306_dir_grp = HUSPR_GRP_NONE;
static s16 m306_dir_spr[4];
static ANIMDATA *m306_dir_anm[4];

static f32 m306_u32_to_f32(u32 u)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = u;
    return cvt.f;
}

/* Fix Hu3DModelObjUVScroll (0x8001E888) arg shift & slide hiding place down:
 * MP3 signature: (r4=hmf_id, r5=u_px, r6=v_px, r7=tex_w, sp+0x10=tex_h, sp+0x14=obj_name).
 * N64Abi_ModelObjUVScroll had off-by-one args, sliding U left/right and tearing
 * slits across the 3 vertical strips. Keep UV X=0 and slide the cutout panel
 * cleanly downward as v_px progresses 0..tex_h. */
void m306_hiding_scroll(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 hmf_id;
    f32 v_px;
    s32 tex_h;
    s16 mp4_mdl;
    HSFDATA *hsf;
    f32 frac;
    s32 ai;

    st = N64AbiStateGet();
    hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    v_px = m306_u32_to_f32(ctx->r[6]);
    tex_h = (s32)N64AbiArgStack32(ctx, 4);
    if (tex_h <= 0) {
        tex_h = 64;
    }
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1) {
        return;
    }
    frac = v_px / (f32)tex_h;
    if (frac < 0.0f) {
        frac = 0.0f;
    }
    if (frac > 1.0f) {
        frac = 1.0f;
    }
    /* Keep attribute UV offsets zeroed so strips never drift horizontally or slit */
    if (hsf->attribute != NULL) {
        for (ai = 0; ai < hsf->attributeNum; ai++) {
            hsf->attribute[ai].trans.x = 0.0f;
            hsf->attribute[ai].trans.y = 0.0f;
        }
    }
    /* Slide front panel (obj[1]) straight down into the stage to reveal hiders */
    if (hsf->object != NULL && hsf->objectNum > 1) {
        hsf->object[1].mesh.curr.pos.y = -frac * 410.0f;
        if (frac >= 0.98f) {
            Hu3DModelAttrSet(mp4_mdl, HU3D_ATTR_DISPOFF);
        } else {
            Hu3DModelAttrReset(mp4_mdl, HU3D_ATTR_DISPOFF);
        }
    }
}

/* Swap each solo-player button's face texture to its distinct hiding-place icon
 * (0x8027000E..0x80270011) replacing stubbed Hu3DAnimCreateFromPtr (0x800323CC). */
void m306_button_tex_swap(N64CpuCtx *ctx, s32 hmf_id, s32 btn_idx)
{
    N64AbiState *st;
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 dnum;
    void *atb_raw;
    ANIMDATA *anim;
    ANIMBMP *sb;
    HSFBITMAP *db;
    s32 bi;

    (void)ctx;
    st = N64AbiStateGet();
    if (st == NULL || btn_idx < 0 || btn_idx >= 4 ||
        hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->bitmap == NULL || hsf->bitmapNum <= 0) {
        return;
    }
    dnum = N64ModelDataNumQuiet(0x8027000E + btn_idx);
    atb_raw = (dnum >= 0) ? HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL) : NULL;
    if (atb_raw == NULL) {
        return;
    }
    anim = HuSprAnimRead(atb_raw);
    if (anim == NULL || anim->bmp == NULL || anim->bmpNum <= 0) {
        return;
    }
    sb = &anim->bmp[0];
    db = NULL;
    for (bi = 0; bi < hsf->bitmapNum; bi++) {
        if (hsf->bitmap[bi].name != NULL && strcmp(hsf->bitmap[bi].name, "s206_004_DEF") == 0) {
            db = &hsf->bitmap[bi];
            break;
        }
    }
    if (db == NULL) {
        db = &hsf->bitmap[0];
    }
    /* Map ANIM_BMP_* format to HSF bitmap format */
    if ((sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_RGB5A3 ||
        (sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_RGB5A3_DUPE) {
        db->dataFmt = 5;
        db->pixSize = 16;
    } else if ((sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_RGBA8) {
        db->dataFmt = 6;
        db->pixSize = 32;
    } else if ((sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_C8) {
        db->dataFmt = 9;
        db->pixSize = 8;
        db->palSize = sb->palNum;
        db->palData = (u16 *)sb->palData;
    }
    db->sizeX = sb->sizeX;
    db->sizeY = sb->sizeY;
    db->data = sb->data;
}

/* Foreground stick direction indicator HUD (replaces gfxBg-hidden fn_8010ACC4) */
void m306_stick_hud_update(N64CpuCtx *ctx)
{
    s16 alpha;
    s32 i;

    if (m306_dir_grp == HUSPR_GRP_NONE) {
        m306_dir_grp = HuSprGrpCreate(4);
        if (m306_dir_grp != HUSPR_GRP_NONE) {
            for (i = 0; i < 4; i++) {
                s32 dnum = N64ModelDataNumQuiet(0x80270008 + i);
                void *raw = (dnum >= 0) ? HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL) : NULL;
                m306_dir_spr[i] = HUSPR_NONE;
                m306_dir_anm[i] = (raw != NULL) ? HuSprAnimRead(raw) : NULL;
                if (m306_dir_anm[i] != NULL) {
                    m306_dir_spr[i] = HuSprCreate(m306_dir_anm[i], 10, 0);
                    if (m306_dir_spr[i] != HUSPR_NONE) {
                        HuSprGrpMemberSet(m306_dir_grp, i, m306_dir_spr[i]);
                        HuSprScaleSet(m306_dir_grp, i, 1.8f, 2.0f);
                        HuSprAttrSet(m306_dir_grp, i, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_NOANIM);
                    }
                }
            }
        }
    }
    if (m306_dir_grp == HUSPR_GRP_NONE) {
        return;
    }
    alpha = (s16)n64_rd16s(ctx, 0x8010CE58U);
    if (alpha < 0) {
        alpha = 0;
    }
    if (alpha > 255) {
        alpha = 255;
    }
    for (i = 0; i < 4; i++) {
        s16 hidden;
        s16 sx, sy;

        if (m306_dir_spr[i] == HUSPR_NONE) {
            continue;
        }
        hidden = (s16)n64_rd16s(ctx, 0x8010C766U + (u32)(i * 8));
        if (alpha == 0 || hidden != 0) {
            HuSprAttrSet(m306_dir_grp, i, HUSPR_ATTR_DISPOFF);
            continue;
        }
        sx = (s16)n64_rd16s(ctx, 0x8010C762U + (u32)(i * 8));
        sy = (s16)n64_rd16s(ctx, 0x8010C764U + (u32)(i * 8));
        HuSprAttrReset(m306_dir_grp, i, HUSPR_ATTR_DISPOFF);
        HuSprPosSet(m306_dir_grp, i, ((f32)sx + 16.0f) * 1.8f, ((f32)sy + 16.0f) * 2.0f);
        HuSprTPLvlSet(m306_dir_grp, i, (f32)alpha / 255.0f);
    }
}

static int m306_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    s32 i;

    if (addr == 0x801059A0U) {
        m306_dir_grp = HUSPR_GRP_NONE;
        for (i = 0; i < 4; i++) {
            m306_dir_spr[i] = HUSPR_NONE;
            m306_dir_anm[i] = NULL;
        }
    }
    return m306_dispatch(ctx, addr);
}

static const N64OvlDesc m306_desc = {
    N64_GAME_MP3,
    6,
    306,
    DATADIR_M306,
    m306_data_nums,
    M306_DATA_COUNT,
    0x801059A0U,
    0x8010C370U,
    0x8010C370U,
    0x8010C760U,
    0x8010C760U,
    0x8010E1C0U,
    0x801059A0U,
    m306_data_img,
    1008U,
    m306_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m306_desc.data_dir, m306_desc.data_nums, m306_desc.data_count);
    if (N64RecompInit(&m306_mem, &m306_cpu, &m306_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m306_desc.game, m306_desc.ovl_id, N64_ABI_KIND_1V3, m306_desc.entry_addr);
}
