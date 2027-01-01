/* Auto-generated N64 overlay runtime glue for MP3 ovl 27 (m327: Chip Shot Challenge) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "datadir_enum.h"
#include "m327_files.inc"

extern int m327_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m327_data_img[576];

static N64RecompCtx m327_mem;
static N64CpuCtx m327_cpu;
static HSFDATA *m327_mound_hsf;
static s16 m327_marker_mdl[4] = { -1, -1, -1, -1 };
static s16 m327_head_mdl[4] = { -1, -1, -1, -1 };
static s16 m327_head_mot[4] = { -1, -1, -1, -1 };
static s32 m327_head_dir_used;
static s32 m327_heads_loaded;
static s16 m327_pangoro_aim_mot[4] = { -1, -1, -1, -1 };
static s16 m327_pangoro_swing_mot[4] = { -1, -1, -1, -1 };

static f32 m327_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    N64F32Bits u;

    u.u = n64_rd32(ctx, addr);
    return u.s;
}

static void m327_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    N64F32Bits u;

    u.s = val;
    n64_wr32(ctx, addr, u.u);
}

static HSFDATA *m327_find_mound_hsf(void)
{
    s32 i;

    if (m327_mound_hsf != NULL) {
        return m327_mound_hsf;
    }
    for (i = 0; i < HU3D_MODEL_MAX; i++) {
        HSFDATA *hsf = Hu3DData[i].hsf;

        if (hsf != NULL && hsf != (HSFDATA *)-1 &&
            hsf->vertex != NULL && hsf->vertexNum > 0 &&
            hsf->face != NULL && hsf->faceNum > 0 &&
            hsf->vertex[0].name != NULL) {
            if (strcmp(hsf->vertex[0].name, "mp3_60_0_b0") == 0 ||
                strcmp(hsf->vertex[0].name, "mp3_60_1_b0") == 0) {
                m327_mound_hsf = hsf;
                return hsf;
            }
        }
    }
    return NULL;
}

/* Fallback triangle-mesh ground height & normal query for fn_8010A04C when
 * N64Abi_SpatialGridQueryInit/Next returns no N64 HMF triangles.
 * Queries the loaded HSFDATA mesh of mound 0x003C0000 or 0x003C0001 directly. */
void m327_mound_ground_query(N64CpuCtx *ctx)
{
    HSFDATA *hsf;
    Vec *verts;
    HSFFACE *faces;
    s32 vtx_cnt;
    s32 face_cnt;
    s32 i;
    f32 lx;
    f32 ly;
    f32 lz;
    f32 stage_y;
    f32 best_y;
    f32 best_nx;
    f32 best_ny;
    f32 best_nz;
    s32 found;
    u32 stage_obj;
    u32 out_norm;

    hsf = m327_find_mound_hsf();
    if (hsf == NULL || hsf->vertex[0].data == NULL || hsf->face[0].data == NULL) {
        return;
    }
    verts = (Vec *)hsf->vertex[0].data;
    vtx_cnt = hsf->vertex[0].count;
    faces = (HSFFACE *)hsf->face[0].data;
    face_cnt = hsf->face[0].count;

    /* Local query point was written to sp+0x20 by mp3_player_col_mtx_build */
    lx = m327_rd_f32(ctx, ctx->r[29] + 0x20U);
    ly = m327_rd_f32(ctx, ctx->r[29] + 0x24U);
    lz = m327_rd_f32(ctx, ctx->r[29] + 0x28U);
    stage_obj = n64_rd32(ctx, 0x800EC1C0U);
    stage_y = (stage_obj != 0U) ? m327_rd_f32(ctx, stage_obj + 0x1CU) : 0.0f;
    out_norm = ctx->r[17];

    best_y = -65536.0f;
    best_nx = 0.0f;
    best_ny = 1.0f;
    best_nz = 0.0f;
    found = 0;

    for (i = 0; i < face_cnt; i++) {
        s32 i0;
        s32 i1;
        s32 i2;
        Vec v0;
        Vec v1;
        Vec v2;
        f32 c0;
        f32 c1;
        f32 c2;
        f32 ax;
        f32 ay;
        f32 az;
        f32 bx;
        f32 by;
        f32 bz;
        f32 nx;
        f32 ny;
        f32 nz;
        f32 len;
        f32 tri_y;

        if ((faces[i].type & HSF_FACE_MASK) != HSF_FACE_TRI) {
            continue;
        }
        i0 = (s32)faces[i].indices[0][0];
        i1 = (s32)faces[i].indices[1][0];
        i2 = (s32)faces[i].indices[2][0];
        if (i0 < 0 || i0 >= vtx_cnt || i1 < 0 || i1 >= vtx_cnt || i2 < 0 || i2 >= vtx_cnt) {
            continue;
        }
        v0 = verts[i0];
        v1 = verts[i1];
        v2 = verts[i2];

        c0 = (v1.x - v0.x) * (lz - v0.z) - (v1.z - v0.z) * (lx - v0.x);
        c1 = (v2.x - v1.x) * (lz - v1.z) - (v2.z - v1.z) * (lx - v1.x);
        c2 = (v0.x - v2.x) * (lz - v2.z) - (v0.z - v2.z) * (lx - v2.x);
        if (!((c0 >= -0.01f && c1 >= -0.01f && c2 >= -0.01f) ||
              (c0 <= 0.01f && c1 <= 0.01f && c2 <= 0.01f))) {
            continue;
        }

        ax = v1.x - v0.x;
        ay = v1.y - v0.y;
        az = v1.z - v0.z;
        bx = v2.x - v0.x;
        by = v2.y - v0.y;
        bz = v2.z - v0.z;
        nx = ay * bz - az * by;
        ny = az * bx - ax * bz;
        nz = ax * by - ay * bx;
        len = (f32)sqrt((double)(nx * nx + ny * ny + nz * nz));
        if (len <= 0.00001f) {
            continue;
        }
        nx /= len;
        ny /= len;
        nz /= len;
        if (ny <= 0.0001f) {
            continue;
        }

        tri_y = stage_y + v0.y - (nx * (lx - v0.x) + nz * (lz - v0.z)) / ny;
        if (tri_y >= best_y && tri_y < (stage_y + ly + 150.0f)) {
            best_y = tri_y;
            best_nx = nx;
            best_ny = ny;
            best_nz = nz;
            found = 1;
        }
    }

    if (found) {
        n64_wr32(ctx, 0x8010AAA0U, 1U);
        n64_set_f32(ctx, 22, best_y);
        if (out_norm != 0U) {
            m327_wr_f32(ctx, out_norm + 0U, best_nx);
            m327_wr_f32(ctx, out_norm + 4U, best_ny);
            m327_wr_f32(ctx, out_norm + 8U, best_nz);
        }
    }
}

/* Collapse the baked 2D N64 character-face flag quad (v[0..3], X in [-95, -9.9])
 * on a Chip Shot Challenge landing marker HSF (0x003C0012..0x003C0019), keeping
 * only the vertical marker pin/pole (v[4..7], X in [-9.9, +9.9], Y in [0, 254.8]). */
static s32 m327_strip_marker_flag(s16 marker_mp4_mdl)
{
    HSFDATA *hsf;
    s32 stripped;
    s32 oi;

    stripped = 0;
    if (marker_mp4_mdl < 0 || marker_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[marker_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return 0;
    }
    for (oi = 0; oi < hsf->objectNum; oi++) {
        HSFOBJECT *obj;
        HSFBUFFER *vbuf;
        HSFBUFFER *fbuf;
        Vec *verts;
        HSFFACE *faces;
        u8 pole_mark[64];
        s32 fi;
        s32 vi;

        obj = &hsf->object[oi];
        if (obj->type != HSF_OBJ_MESH) {
            continue;
        }
        vbuf = obj->mesh.vertex;
        fbuf = obj->mesh.face;
        if (vbuf == NULL || fbuf == NULL || vbuf->data == NULL || fbuf->data == NULL) {
            continue;
        }
        if (vbuf->count <= 0 || vbuf->count > 64 || fbuf->count <= 0) {
            continue;
        }
        verts = (Vec *)vbuf->data;
        faces = (HSFFACE *)fbuf->data;
        memset(pole_mark, 0, (size_t)vbuf->count);
        for (fi = 0; fi < fbuf->count; fi++) {
            s32 i0;
            s32 i1;
            s32 i2;
            float min_x;

            if ((faces[fi].type & HSF_FACE_MASK) != HSF_FACE_TRI) {
                continue;
            }
            i0 = (s32)faces[fi].indices[0][0];
            i1 = (s32)faces[fi].indices[1][0];
            i2 = (s32)faces[fi].indices[2][0];
            if (i0 < 0 || i0 >= vbuf->count || i1 < 0 || i1 >= vbuf->count || i2 < 0 || i2 >= vbuf->count) {
                continue;
            }
            min_x = verts[i0].x;
            if (verts[i1].x < min_x) {
                min_x = verts[i1].x;
            }
            if (verts[i2].x < min_x) {
                min_x = verts[i2].x;
            }
            if (min_x >= -15.0f) {
                pole_mark[i0] = 1U;
                pole_mark[i1] = 1U;
                pole_mark[i2] = 1U;
            }
        }
        for (vi = 0; vi < vbuf->count; vi++) {
            if (pole_mark[vi] == 0U) {
                verts[vi].x = 0.0f;
                verts[vi].y = 0.0f;
                verts[vi].z = 0.0f;
            }
        }
        DCFlushRange(verts, (u32)vbuf->count * sizeof(Vec));
        obj->flags |= HSF_MATERIAL_NOCULL;
        stripped = 1;
    }
    return stripped;
}

/* Hook head_mdl onto the marker's root NULL node (obj[0], HSF_OBJ_NULL1) so the
 * MP4/guest head follows all hide/unhide and position updates on the marker pin. */
static s32 m327_hook_to_marker(s16 marker_mp4_mdl, s16 head_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *hook_obj;
    HSFCONSTDATA *const_data;
    u32 alloc_no;
    s32 oi;

    if (marker_mp4_mdl < 0 || marker_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    if (head_mdl < 0 || head_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[marker_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return 0;
    }
    hook_obj = hsf->root;
    if (hook_obj == NULL
        || (hook_obj->type != HSF_OBJ_NULL1 && hook_obj->type != HSF_OBJ_NULL2
            && hook_obj->type != HSF_OBJ_NULL3 && hook_obj->type != HSF_OBJ_JOINT)) {
        hook_obj = NULL;
        for (oi = 0; oi < hsf->objectNum; oi++) {
            HSFOBJECT *cand;

            cand = &hsf->object[oi];
            if (cand->type == HSF_OBJ_NULL1 || cand->type == HSF_OBJ_NULL2
                || cand->type == HSF_OBJ_NULL3 || cand->type == HSF_OBJ_JOINT) {
                hook_obj = cand;
                break;
            }
        }
    }
    if (hook_obj == NULL) {
        for (oi = 0; oi < hsf->objectNum; oi++) {
            if (hsf->object[oi].type == HSF_OBJ_MESH && hsf->object[oi].constData != NULL) {
                hook_obj = &hsf->object[oi];
                break;
            }
        }
    }
    if (hook_obj == NULL) {
        return 0;
    }
    const_data = (HSFCONSTDATA *)hook_obj->constData;
    if (const_data == NULL) {
        alloc_no = (Hu3DData[marker_mp4_mdl].linkMdlId != -1)
            ? Hu3DData[marker_mp4_mdl].mallocNoLink
            : Hu3DData[marker_mp4_mdl].mallocNo;
        const_data = (HSFCONSTDATA *)HuMemDirectMallocNum(HEAP_MODEL, (s32)sizeof(HSFCONSTDATA), alloc_no);
        if (const_data == NULL) {
            return 0;
        }
        memset(const_data, 0, sizeof(HSFCONSTDATA));
        const_data->hookMdlId = -1;
        const_data->hiliteMap = NULL;
        hook_obj->constData = const_data;
    }
    const_data->hookMdlId = head_mdl;
    if (hook_obj->type == HSF_OBJ_MESH) {
        /* HU3D_CONST_KEEP_MESH (1 << 28): keep rendering marker pole mesh */
        const_data->attr |= 0x10000000U;
    }
    Hu3DData[head_mdl].attr |= HU3D_ATTR_HOOK;
    return 1;
}

/* Load the active MP4/guest/N64-skin character head via DATADIR_BKOOPASUIT and
 * mount it cleanly on top of the player's ball-landing marker pin. */
void m327_attach_marker_head(s32 player_idx, s16 marker_hmf_id)
{
    N64AbiState *st;
    s16 marker_mp4_mdl;
    s16 chr;
    s32 head_data;
    void *raw_mdl;
    void *raw_mot;
    s16 head_mdl;
    s16 head_mot;
    s32 need_pose;
    s32 kk_col;

    if (player_idx < 0 || player_idx >= 4) {
        return;
    }
    m327_heads_loaded++;
    st = N64AbiStateGet();
    if (st == NULL || marker_hmf_id < 0 || marker_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    marker_mp4_mdl = st->hmfs[marker_hmf_id].mp4_mdl;
    if (marker_mp4_mdl < 0 || marker_mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    chr = GWPlayerCfg[player_idx].character;
    if (chr < 0 || chr >= CHARNO_MAX) {
        return;
    }

    /* Ensure guest/skin redirects are synced for this character slot */
    (void)CharGuestHeadDataNum(chr);
    head_data = DATA_MAKE_NUM(DATADIR_BKOOPASUIT, (s32)chr * 3);
    need_pose = (CharGuestGet(chr) != CHAR_GUEST_NONE)
        || (CharSkinGet(chr) != 0 && HuDataRedirectHas(head_data));
    if (!HuDataRedirectHas(head_data)) {
        m327_head_dir_used = 1;
    }

    raw_mdl = HuDataSelHeapReadNum(head_data, HU_MEMNUM_OVL, HEAP_MODEL);
    if (raw_mdl == NULL) {
        return;
    }
    head_mdl = Hu3DModelCreate(raw_mdl);
    if (head_mdl < 0) {
        return;
    }

    head_mot = -1;
    if (need_pose) {
        raw_mot = HuDataSelHeapReadNum(head_data + 1, HU_MEMNUM_OVL, HEAP_MODEL);
        if (raw_mot != NULL) {
            head_mot = Hu3DJointMotion(head_mdl, raw_mot);
            if (head_mot >= 0) {
                /* Hold frame 0 at speed 0.0f so EnvelopeProc collapses body bones */
                Hu3DMotionSet(head_mdl, head_mot);
                Hu3DMotionTimeSet(head_mdl, 0.0f);
                Hu3DMotionSpeedSet(head_mdl, 0.0f);
                Hu3DMotionCalc(head_mdl);
            }
        }
    }

    /* Restore player's chosen Koopa Kid color */
    kk_col = KoopaKidColorGet(player_idx);
    if (kk_col >= 0) {
        KoopaKidColorHu3DSet(head_mdl, kk_col);
    }

    Hu3DModelAmbSet(head_mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelPosSet(head_mdl, 0.0f, 252.0f, 0.0f);
    Hu3DModelRotSet(head_mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(head_mdl, 0.90f, 0.90f, 0.90f);

    if (!m327_strip_marker_flag(marker_mp4_mdl)
        || !m327_hook_to_marker(marker_mp4_mdl, head_mdl)) {
        if (head_mot >= 0) {
            Hu3DMotionKill(head_mot);
        }
        Hu3DModelKill(head_mdl);
        return;
    }

    m327_marker_mdl[player_idx] = marker_mp4_mdl;
    m327_head_mdl[player_idx] = head_mdl;
    m327_head_mot[player_idx] = head_mot;

    /* Release bkoopasuit archive cache from HEAP_DATA once all 4 markers are loaded */
    if (m327_heads_loaded >= 4 && m327_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m327_head_dir_used = 0;
    }
}

/* Cancel a just-queued N64 motion shift so CharMotionShiftSet blends directly
 * from the previous clean motion instead of promoting the twisted N64 pose. */
static void m327_clear_pending_shift(s16 chr)
{
    s16 shift_mot;
    s32 i;

    shift_mot = CharMotionShiftIDGet(chr);
    if (shift_mot < 0) {
        return;
    }
    for (i = 0; i < HU3D_MODEL_MAX; i++) {
        if (Hu3DData[i].motIdShift == shift_mot) {
            Hu3DData[i].motIdShift = -1;
            break;
        }
    }
}

/* Replace Pangoro's retargeted N64 golf aim stance (0x5E, which crosses both
 * upper arms to +/-170 deg across his torso) with his native MP4 idle stance. */
void m327_aim_motion_sync(N64CpuCtx *ctx)
{
    s32 p;
    s16 chr;
    s16 mot;

    p = (s32)ctx->r[19];
    if (p < 0 || p >= 4) {
        return;
    }
    chr = GWPlayerCfg[p].character;
    if (!CharGuestIsPangoro(chr)) {
        return;
    }
    if (m327_pangoro_aim_mot[p] < 0) {
        mot = CharMotionCreate(chr, DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x00));
        if (mot >= 0) {
            CharMotionVoiceOnSet(chr, mot, FALSE);
            m327_pangoro_aim_mot[p] = mot;
        }
    }
    if (m327_pangoro_aim_mot[p] >= 0) {
        m327_clear_pending_shift(chr);
        CharMotionShiftSet(chr, m327_pangoro_aim_mot[p], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        CharMotionSpeedSet(chr, 1.0f);
    }
}

/* Synchronize MP3 golf swing motion (0x5F, stored at 2x = 238 GC frames with
 * impact at t=148..152) to m327's 30 Hz hit timer (counter == 0x26 = 76 GC
 * frames -> 76 * 2.0 = 152.0). For Pangoro, play his native MP4 punch/hammer
 * swing (DATADIR_MARIOMOT 0x07, 106 GC frames, strike peak at t=58..64) at
 * 0.80x speed (76 * 0.80 = 60.8) so his arms never overlap across his chest. */
void m327_swing_motion_sync(N64CpuCtx *ctx)
{
    s32 p;
    s16 chr;
    s16 shift_mot;
    s16 mot;
    float spd;
    s32 i;

    p = (s32)ctx->r[19];
    if (p < 0 || p >= 4) {
        return;
    }
    chr = GWPlayerCfg[p].character;
    spd = 2.0f;
    if (CharGuestIsPangoro(chr)) {
        if (m327_pangoro_swing_mot[p] < 0) {
            mot = CharMotionCreate(chr, DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x07));
            if (mot >= 0) {
                CharMotionVoiceOnSet(chr, mot, FALSE);
                m327_pangoro_swing_mot[p] = mot;
            }
        }
        if (m327_pangoro_swing_mot[p] >= 0) {
            m327_clear_pending_shift(chr);
            CharMotionShiftSet(chr, m327_pangoro_swing_mot[p], 0.0f, 6.0f, HU3D_MOTATTR_NONE);
            spd = 0.80f;
        }
    }
    CharMotionSpeedSet(chr, spd);
    shift_mot = CharMotionShiftIDGet(chr);
    if (shift_mot >= 0) {
        for (i = 0; i < HU3D_MODEL_MAX; i++) {
            if (Hu3DData[i].motIdShift == shift_mot) {
                Hu3DData[i].motShiftWork.speed = spd;
                Hu3DData[i].motOvlWork.end = 6.0f;
                break;
            }
        }
    }
}

void m327_cleanup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        s16 chr;

        chr = GWPlayerCfg[i].character;
        if (m327_marker_mdl[i] >= 0) {
            Hu3DModelHookReset(m327_marker_mdl[i]);
            m327_marker_mdl[i] = -1;
        }
        if (m327_head_mdl[i] >= 0) {
            Hu3DModelKill(m327_head_mdl[i]);
            m327_head_mdl[i] = -1;
        }
        if (m327_head_mot[i] >= 0) {
            Hu3DMotionKill(m327_head_mot[i]);
            m327_head_mot[i] = -1;
        }
        if (m327_pangoro_aim_mot[i] >= 0) {
            CharMotionKill(chr, (u32)m327_pangoro_aim_mot[i]);
            m327_pangoro_aim_mot[i] = -1;
        }
        if (m327_pangoro_swing_mot[i] >= 0) {
            CharMotionKill(chr, (u32)m327_pangoro_swing_mot[i]);
            m327_pangoro_swing_mot[i] = -1;
        }
    }
    if (m327_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m327_head_dir_used = 0;
    }
}

static const N64OvlDesc m327_desc = {
    N64_GAME_MP3,
    27,
    327,
    DATADIR_M327,
    m327_data_nums,
    M327_DATA_COUNT,
    0x801059A0U,
    0x8010A820U,
    0x8010A820U,
    0x8010AA60U,
    0x8010AA60U,
    0x8010AB00U,
    0x801059A0U,
    m327_data_img,
    576U,
    m327_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    m327_mound_hsf = NULL;
    for (i = 0; i < 4; i++) {
        m327_marker_mdl[i] = -1;
        m327_head_mdl[i] = -1;
        m327_head_mot[i] = -1;
        m327_pangoro_aim_mot[i] = -1;
        m327_pangoro_swing_mot[i] = -1;
    }
    m327_head_dir_used = 0;
    m327_heads_loaded = 0;

    N64DataSetup(m327_desc.data_dir, m327_desc.data_nums, m327_desc.data_count);
    if (N64RecompInit(&m327_mem, &m327_cpu, &m327_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m327_desc.game, m327_desc.ovl_id, N64_ABI_KIND_4P, m327_desc.entry_addr);
}
