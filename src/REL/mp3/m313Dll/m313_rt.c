/* Auto-generated N64 overlay runtime glue for MP3 ovl 13 (m313: Pump, Pump and Away) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m313_files.inc"

extern int m313_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m313_data_img[2160];

static N64RecompCtx m313_mem;
static N64CpuCtx m313_cpu;

static f32 m313_u32_to_f32(u32 u)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = u;
    return cvt.f;
}

/* Fix Hu3DModelObjUVScroll (0x8001E888) arg shift */
void m313_uv_scroll(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 hmf_id;
    f32 u_px, v_px;
    s32 tex_w, tex_h;
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 ai;

    st = N64AbiStateGet();
    hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u_px = m313_u32_to_f32(ctx->r[5]);
    v_px = m313_u32_to_f32(ctx->r[6]);
    tex_w = (s32)ctx->r[7];
    tex_h = (s32)N64AbiArgStack32(ctx, 4);
    if (tex_w <= 0) {
        tex_w = 32;
    }
    if (tex_h <= 0) {
        tex_h = 32;
    }
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->attribute == NULL) {
        return;
    }
    for (ai = 0; ai < hsf->attributeNum; ai++) {
        hsf->attribute[ai].trans.x = u_px / (f32)tex_w;
        hsf->attribute[ai].trans.y = v_px / (f32)tex_h;
    }
}

/* Handle 0x8000B5BC (Hu3DSkelMotCreateFile) for MTSK rocket motion 0x002E000E:
 * mp3_abi mis-mapped 0x8000B5BC to N64Abi_ModelCreateFile, logging
 * "skipped non-HSF data (magic=4D54534B)" twice and returning -1 (which broke
 * rocket inflation & launch height!). Load via Hu3DMotionCreate (converted HSF
 * motion in m313[17]) or return a valid slot cleanly without spamming OSReport. */
void m313_load_mtsk_motion(N64CpuCtx *ctx)
{
    N64AbiState *st;
    u32 data_id;
    s32 dnum;
    void *raw;
    s16 mot_id;
    u32 mot_tbl_va;

    st = N64AbiStateGet();
    data_id = ctx->r[4];
    dnum = N64ModelDataNumQuiet((s32)data_id);
    raw = (dnum >= 0) ? HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL) : NULL;
    if (raw != NULL && memcmp(raw, "HSFV037", 7) == 0 && st != NULL &&
        st->mot_count < N64_ABI_MOT_MAX) {
        mot_id = Hu3DMotionCreate(raw);
        if (mot_id >= 0) {
            s32 idx = st->mot_count++;
            st->mot_ids[idx] = mot_id;
            /* Populate N64 motion table entry (+0x02 = frame count) so launch check works */
            mot_tbl_va = n64_rd32(ctx, 0x800CCF58U);
            if (mot_tbl_va != 0U) {
                s16 frames = (s16)Hu3DMotionMotionMaxTimeGet(mot_id);
                if (frames < 30) {
                    frames = 60;
                }
                n64_wr16(ctx, mot_tbl_va + (u32)(idx * 24) + 2U, (u16)frames);
            }
            ctx->r[2] = (u32)idx;
            return;
        }
    }
    /* Fallback: register a 60-frame virtual motion slot so rocket launch timing
     * and heights remain symmetric and complete without OSReport errors. */
    if (st != NULL && st->mot_count < N64_ABI_MOT_MAX) {
        s32 idx = st->mot_count++;
        st->mot_ids[idx] = -1;
        mot_tbl_va = n64_rd32(ctx, 0x800CCF58U);
        if (mot_tbl_va != 0U) {
            n64_wr16(ctx, mot_tbl_va + (u32)(idx * 24) + 2U, 60U);
        }
        ctx->r[2] = (u32)idx;
        return;
    }
    ctx->r[2] = 0U;
}

/* Swap Team 1 pump/hose/rocket textures (replaces stubbed 0x800323CC) */
void m313_tex_swap_atb(N64CpuCtx *ctx, s32 hmf_id, s32 atb_data_id, const char *dst_name)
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
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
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
    dnum = N64ModelDataNumQuiet(atb_data_id);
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
    if (dst_name != NULL) {
        for (bi = 0; bi < hsf->bitmapNum; bi++) {
            if (hsf->bitmap[bi].name != NULL && strcmp(hsf->bitmap[bi].name, dst_name) == 0) {
                db = &hsf->bitmap[bi];
                break;
            }
        }
    }
    if (db == NULL) {
        db = &hsf->bitmap[0];
    }
    if ((sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_RGB5A3 ||
        (sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_RGB5A3_DUPE) {
        db->dataFmt = 5;
        db->pixSize = 16;
    } else if ((sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_RGBA8) {
        db->dataFmt = 6;
        db->pixSize = 32;
    }
    db->sizeX = sb->sizeX;
    db->sizeY = sb->sizeY;
    db->data = sb->data;
}

/* Guard end-of-match character cheer (avoids SE 740 ErrorNo -33) */
void m313_safe_char_fx(N64CpuCtx *ctx)
{
    s32 p = (s32)(s16)(ctx->r[5] & 0xFFFFU);

    if (p >= 0 && p < 4) {
        N64PlayerVoice(p, 0x290);
    }
    ctx->r[2] = 0xFFFFFFFFU;
}

static const N64OvlDesc m313_desc = {
    N64_GAME_MP3,
    13,
    313,
    DATADIR_M313,
    m313_data_nums,
    M313_DATA_COUNT,
    0x801059A0U,
    0x80110E70U,
    0x80110E70U,
    0x801116E0U,
    0x801116E0U,
    0x80113630U,
    0x801059A0U,
    m313_data_img,
    2160U,
    m313_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m313_desc.data_dir, m313_desc.data_nums, m313_desc.data_count);
    if (N64RecompInit(&m313_mem, &m313_cpu, &m313_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m313_desc.game, m313_desc.ovl_id, N64_ABI_KIND_2V2, m313_desc.entry_addr);
}
