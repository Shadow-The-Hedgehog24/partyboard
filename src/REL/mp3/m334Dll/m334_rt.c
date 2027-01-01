/* Auto-generated N64 overlay runtime glue for MP3 ovl 34 (m334: Curtain Call) */
#include "n64mg/n64_abi.h"
#include "game/window.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "dolphin.h"
#include "datadir_enum.h"
#include "m334_files.inc"

extern int m334_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m334_data_img[1008];

static N64RecompCtx m334_mem;
static N64CpuCtx m334_cpu;

static s16 m334_qwin = -1;
static s32 m334_win_inited = 0;
static u8 m334_qbuf[128];

static s16 m334_hmf_to_mp4_mdl(s16 hmf_id)
{
    N64AbiState *st;

    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return -1;
    }
    if (!st->hmfs[hmf_id].used) {
        return -1;
    }
    return st->hmfs[hmf_id].mp4_mdl;
}

static u8 m334_encode_mp4_char(u8 c)
{
    if (c == ' ') {
        return 0x10U;
    }
    if (c == '?') {
        return 0xC3U;
    }
    return c;
}

static u8 *m334_append_mp4_str(u8 *dst, const char *src)
{
    while (*src != '\0') {
        *dst++ = m334_encode_mp4_char((u8)*src++);
    }
    return dst;
}

void m334_question_hide(void)
{
    if (m334_qwin >= 0) {
        HuWinKill(m334_qwin);
        m334_qwin = -1;
    }
}

void m334_question_show(N64CpuCtx *ctx)
{
    static const char *const ord_tbl[6] = {
        "1st", "2nd", "3rd", "4th", "5th", "6th"
    };
    s32 dir_flag;
    s32 ord_idx;
    u8 *p;

    dir_flag = (s32)(s8)n64_rd8s(ctx, 0x8010CE8AU);
    ord_idx = (s32)(s8)n64_rd8s(ctx, 0x8010CE8BU);
    if (ord_idx < 0) {
        ord_idx = 0;
    }
    if (ord_idx > 5) {
        ord_idx = 5;
    }

    p = m334_qbuf;
    *p++ = 0x0BU;
    p = m334_append_mp4_str(p, "Who was ");
    *p++ = 0x1EU;
    *p++ = 0x07U;
    p = m334_append_mp4_str(p, ord_tbl[ord_idx]);
    *p++ = 0x1EU;
    *p++ = 0x08U;
    p = m334_append_mp4_str(p, " from the ");
    *p++ = 0x1EU;
    *p++ = 0x07U;
    p = m334_append_mp4_str(p, (dir_flag != 0) ? "right" : "left");
    *p++ = 0x1EU;
    *p++ = 0x08U;
    p = m334_append_mp4_str(p, "?");
    *p = 0x00U;

    m334_question_hide();
    if (!m334_win_inited) {
        HuWinInit(1);
        m334_win_inited = 1;
    }
    m334_qwin = HuWinCreate(-10000.0f, 68.0f, 480, 56, 0);
    if (m334_qwin >= 0) {
        HuWinMesSpeedSet(m334_qwin, 0);
        HuWinAttrSet(m334_qwin, 0x800U);
        HuWinMesSet(m334_qwin, MAKE_MESSID_PTR(m334_qbuf));
    }
}

/* Mark only the IA8 thought-cloud backdrop (mat[0]/vtx[0]) of 0x00430004 as XLU;
 * keep the white card (vtx[1]) and red/orange arrows (vtx[2]) opaque so depth order
 * with the clipped choice icons (Z = +5.5) stays clean both before and after repack. */
void m334_fix_choice_box(s16 hmf_id)
{
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 i;

    mp4_mdl = m334_hmf_to_mp4_mdl(hmf_id);
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL) {
        return;
    }
    if (hsf->material != NULL && hsf->materialNum > 0) {
        hsf->material[0].pass = (u16)((hsf->material[0].pass & 0xF0U) | 1U);
        for (i = 1; i < hsf->materialNum; i++) {
            hsf->material[i].pass = (u16)(hsf->material[i].pass & 0xF0U);
        }
    }
    if (hsf->object != NULL && hsf->vertex != NULL && hsf->vertexNum > 0) {
        for (i = 0; i < hsf->objectNum; i++) {
            HSFOBJECT *obj = &hsf->object[i];
            HSFCONSTDATA *cd = (HSFCONSTDATA *)obj->constData;
            if (obj->type != HSF_OBJ_MESH || cd == NULL) {
                continue;
            }
            if (obj->mesh.vertex == &hsf->vertex[0]) {
                cd->attr |= HU3D_CONST_XLU;
            } else {
                cd->attr &= ~HU3D_CONST_XLU;
            }
        }
    }
}

/* Emulate N64 ZMODE_DEC clipping for the 230-unit 4-icon strip (0x00430005)
 * inside each player's 60x60 choice card (rel_x in [-29, +29]). */
void m334_clip_choice_icons_bits(s16 hmf_id, u32 scroll_bits)
{
    static const f32 qx0[4] = { 0.0f, 59.94f, 119.89f, 179.97f };
    static const f32 qx1[4] = { 49.88f, 109.97f, 169.91f, 229.86f };
    union {
        u32 u;
        f32 f;
    } conv;
    s16 mp4_mdl;
    HSFDATA *hsf;
    HuVecF *v;
    HuVec2f *st;
    f32 scroll_x;
    f32 ofs;
    f32 win_lo;
    f32 win_hi;
    f32 qy;
    f32 qz;
    f32 q_u0[4];
    f32 q_u1[4];
    f32 vis_w[4];
    s32 vis[4];
    f32 shared_u1;
    f32 best_w;
    s32 q;

    mp4_mdl = m334_hmf_to_mp4_mdl(hmf_id);
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf->vertex == NULL || hsf->vertexNum < 1 || hsf->st == NULL || hsf->stNum < 1) {
        return;
    }
    if (hsf->vertex[0].count < 16 || hsf->vertex[0].data == NULL || hsf->st[0].count < 12 || hsf->st[0].data == NULL) {
        return;
    }

    conv.u = scroll_bits;
    scroll_x = conv.f;
    ofs = scroll_x - 25.0f;
    win_lo = -29.0f;
    win_hi = 29.0f;
    qy = 24.87f;
    qz = 0.5f;

    v = (HuVecF *)hsf->vertex[0].data;
    st = (HuVec2f *)hsf->st[0].data;

    for (q = 0; q < 4; q++) {
        f32 rx0 = qx0[q] + ofs;
        f32 rx1 = qx1[q] + ofs;
        f32 cx0 = (rx0 < win_lo) ? win_lo : rx0;
        f32 cx1 = (rx1 > win_hi) ? win_hi : rx1;
        s32 base = q * 4;

        q_u0[q] = 0.0f;
        q_u1[q] = 1.0f;
        if (cx1 <= cx0) {
            s32 k;
            vis[q] = 0;
            vis_w[q] = 0.0f;
            for (k = 0; k < 4; k++) {
                v[base + k].x = 0.0f;
                v[base + k].y = 0.0f;
                v[base + k].z = 0.0f;
            }
        } else {
            f32 lx0 = cx0 - ofs;
            f32 lx1 = cx1 - ofs;
            f32 span = qx1[q] - qx0[q];
            vis[q] = 1;
            vis_w[q] = cx1 - cx0;
            q_u0[q] = (lx0 - qx0[q]) / span;
            q_u1[q] = (lx1 - qx0[q]) / span;
            v[base + 0].x = lx0;
            v[base + 0].y = qy;
            v[base + 0].z = qz;
            v[base + 1].x = lx0;
            v[base + 1].y = -qy;
            v[base + 1].z = qz;
            v[base + 2].x = lx1;
            v[base + 2].y = -qy;
            v[base + 2].z = qz;
            v[base + 3].x = lx1;
            v[base + 3].y = qy;
            v[base + 3].z = qz;
        }
    }

    st[0].x = q_u0[0];
    st[1].x = q_u0[0];
    st[4].x = q_u0[1];
    st[5].x = q_u0[1];
    st[6].x = q_u1[1];
    st[7].x = q_u1[1];
    st[8].x = q_u0[2];
    st[9].x = q_u0[2];
    st[10].x = q_u0[3];
    st[11].x = q_u0[3];

    /* st[2..3] is shared by right edges of quads 0, 2, 3 in the baked DL. */
    shared_u1 = 1.0f;
    best_w = 0.0f;
    if (vis[0] && vis_w[0] > best_w) {
        best_w = vis_w[0];
        shared_u1 = q_u1[0];
    }
    if (vis[2] && vis_w[2] > best_w) {
        best_w = vis_w[2];
        shared_u1 = q_u1[2];
    }
    if (vis[3] && vis_w[3] > best_w) {
        shared_u1 = q_u1[3];
    }
    st[2].x = shared_u1;
    st[3].x = shared_u1;

    DCFlushRange(v, 16U * sizeof(HuVecF));
    DCFlushRange(st, 12U * sizeof(HuVec2f));
}

/* Fix spotlight beam (0x00430006):
 * 1. Boost col[0] alpha from 25 -> 200 so RASA*TEXA*tpLvl is visible.
 * 2. Use additive XLU blending so the golden cone glows cleanly over the stage.
 * 3. Pre-mirror 16x64 IA8 half-beam into a 32x64 GX IA8 texture and remap U 2->1
 *    because GX has no wrapS=MIRROR in hsfdraw.c. */
void m334_fix_spotlight(s16 hmf_id)
{
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 i;

    mp4_mdl = m334_hmf_to_mp4_mdl(hmf_id);
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL) {
        return;
    }

    if (hsf->color != NULL && hsf->colorNum >= 1 && hsf->color[0].count >= 1 && hsf->color[0].data != NULL) {
        u8 *col = (u8 *)hsf->color[0].data;
        col[3] = 200U;
        DCFlushRange(col, 4U);
    }

    if (hsf->material != NULL && hsf->materialNum >= 1) {
        hsf->material[0].flags |= HSF_MATERIAL_ADDCOL;
        hsf->material[0].pass = (u16)((hsf->material[0].pass & 0xF0U) | 1U);
    }
    if (hsf->object != NULL) {
        for (i = 0; i < hsf->objectNum; i++) {
            if (hsf->object[i].constData != NULL) {
                ((HSFCONSTDATA *)hsf->object[i].constData)->attr |= (HU3D_CONST_XLU | HU3D_CONST_ALTBLEND);
            }
        }
    }

    if (hsf->bitmap != NULL && hsf->bitmapNum >= 1) {
        HSFBITMAP *bmp = &hsf->bitmap[0];
        if (bmp->dataFmt == HSF_BMPFMT_IA8 && bmp->sizeX == 16 && bmp->sizeY == 64 && bmp->data != NULL) {
            u8 *src = (u8 *)bmp->data;
            u8 *dst = (u8 *)HuMemDirectMallocNum(HEAP_MODEL, 32 * 64 * 2, HU_MEMNUM_OVL);
            if (dst != NULL) {
                s32 y;
                s32 x;
                for (y = 0; y < 64; y++) {
                    for (x = 0; x < 32; x++) {
                        s32 sx = (x < 16) ? x : (31 - x);
                        u32 soff = (u32)((((y >> 2) * 4 + (sx >> 2)) << 5) + (((y & 3) * 4 + (sx & 3)) << 1));
                        u32 doff = (u32)((((y >> 2) * 8 + (x >> 2)) << 5) + (((y & 3) * 4 + (x & 3)) << 1));
                        dst[doff] = src[soff];
                        dst[doff + 1U] = src[soff + 1U];
                    }
                }
                bmp->sizeX = 32;
                bmp->data = dst;
                DCFlushRange(dst, 32U * 64U * 2U);
                GXInvalidateTexAll();

                if (hsf->st != NULL && hsf->stNum >= 1 && hsf->st[0].data != NULL && hsf->st[0].count > 0) {
                    HuVec2f *st = (HuVec2f *)hsf->st[0].data;
                    for (i = 0; i < hsf->st[0].count; i++) {
                        if (st[i].x > 1.5f) {
                            st[i].x = 1.0f;
                        }
                    }
                    DCFlushRange(st, (u32)hsf->st[0].count * sizeof(HuVec2f));
                }
            }
        }
    }
}

/* N64Abi_ObjMotionLoad creates standalone non-character MTNX files with
 * Hu3DMotionCreate(raw), leaving HSF_TRACK_TRANSFORM track->target as raw
 * string-table byte offsets instead of model object indices (so track[0] at
 * offset 4 animates obj[4] while all later tracks are out of range).
 * Bind each standalone NPC motion to its model via JointModel_Motion right
 * after loading; idempotent even if N64Abi_ObjMotionLoad already bound it. */
void m334_bind_obj_motion(N64CpuCtx *ctx, u32 obj_vaddr, s16 mot_handle)
{
    N64AbiState *st;
    u32 mdl_vaddr;
    s16 hmf_id;
    s16 mp4_mdl;
    s16 mp4_mot;
    HSFDATA *mdl_hsf;
    HSFDATA *mot_hsf;
    HSFMOTION *mot;
    HSFTRACK *trk;
    s32 i;
    s32 needs_bind;

    st = N64AbiStateGet();
    if (st == NULL || obj_vaddr == 0U) {
        return;
    }
    mdl_vaddr = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (mdl_vaddr == 0U) {
        return;
    }
    hmf_id = (s16)n64_rd16s(ctx, mdl_vaddr);
    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    if (mot_handle >= N64_ABI_HMF_MAX && mot_handle < (N64_ABI_HMF_MAX + st->mot_count)) {
        mp4_mot = st->mot_ids[mot_handle - N64_ABI_HMF_MAX];
    } else if (mot_handle >= 0 && mot_handle < st->mot_count) {
        mp4_mot = st->mot_ids[mot_handle];
    } else {
        return;
    }
    if (mp4_mot < 0 || mp4_mot >= HU3D_MOTION_MAX) {
        return;
    }
    mdl_hsf = Hu3DData[mp4_mdl].hsf;
    mot_hsf = Hu3DMotion[mp4_mot].hsf;
    if (mdl_hsf == NULL || mdl_hsf == (HSFDATA *)-1 || mot_hsf == NULL ||
        mot_hsf->motion == NULL || mot_hsf->motion->track == NULL) {
        return;
    }
    mot = mot_hsf->motion;
    trk = mot->track;
    needs_bind = 0;
    for (i = 0; i < mot->numTracks; i++, trk++) {
        if ((trk->type == HSF_TRACK_TRANSFORM || trk->type == HSF_TRACK_MORPH) &&
            trk->target != 0xFFFFU && (s32)trk->target >= mdl_hsf->objectNum) {
            needs_bind = 1;
            break;
        }
    }
    if (needs_bind) {
        JointModel_Motion(mp4_mdl, mp4_mot);
    }
}

/* MP3 0x8004A670(frames) pauses/fades-out BGM before each answer reveal, and
 * 0x8004A72C(frames) resumes/fades-in BGM before the next round. Because
 * mp3_abi.c maps 0x8004A670 to SeqStop (1-frame kill) and 0x8004A72C to a
 * no-op, BGM stays silent after Round 1. Fade out over the requested frames
 * before each reveal and restart Curtain Call BGM (seq 0x31) for Round 2+. */
void m334_bgm_pause(s32 frames)
{
    if (frames <= 0) {
        frames = 1;
    }
    N64SeqFadeOut(frames);
}

void m334_bgm_resume(void)
{
    N64SeqPlay(0x31);
}

static const N64OvlDesc m334_desc = {
    N64_GAME_MP3,
    34,
    334,
    DATADIR_M334,
    m334_data_nums,
    M334_DATA_COUNT,
    0x801059A0U,
    0x8010B0C0U,
    0x8010B0C0U,
    0x8010B4B0U,
    0x8010B4B0U,
    0x8010CF40U,
    0x801059A0U,
    m334_data_img,
    1008U,
    m334_dispatch
};

void ObjectSetup(void)
{
    m334_qwin = -1;
    m334_win_inited = 0;
    N64DataSetup(m334_desc.data_dir, m334_desc.data_nums, m334_desc.data_count);
    if (N64RecompInit(&m334_mem, &m334_cpu, &m334_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m334_desc.game, m334_desc.ovl_id, N64_ABI_KIND_4P, m334_desc.entry_addr);
    m334_question_hide();
}
