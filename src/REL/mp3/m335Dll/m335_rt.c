/* Auto-generated N64 overlay runtime glue for MP3 ovl 35 (m335: Water Whirled) */
#include "n64mg/n64_abi.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "datadir_enum.h"
#include "m335_files.inc"

extern int m335_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m335_data_img[1024];

static N64RecompCtx m335_mem;
static N64CpuCtx m335_cpu;
static s16 m335_boat_mdl[4] = { -1, -1, -1, -1 };
static s16 m335_head_mdl[4] = { -1, -1, -1, -1 };
static s16 m335_head_mot[4] = { -1, -1, -1, -1 };
static s32 m335_head_dir_used;
static s32 m335_heads_loaded;
static s16 m335_icon_grp[4] = { -1, -1, -1, -1 };
static s16 m335_icon_espr[4] = { -1, -1, -1, -1 };
static s32 m335_board_dir_open;

static f32 m335_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    N64F32Bits u;

    u.u = n64_rd32(ctx, addr);
    return u.s;
}

static void m335_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    N64F32Bits u;

    u.s = val;
    n64_wr32(ctx, addr, u.u);
}

/* Course wall collision for Water Whirled (replaces stubbed MP3 0x800DD530 Mp3PlayerWallCol).
 * The oval water track in 0x00440001 is an exact stadium annulus around the X spine
 * [-1000.0, +1000.0] at Z = 0: inner island radius = 200.0, outer wall radius = 1200.0.
 * Boat collision radius is 100.0 (from work+0x48), leaving lanes [300.0..1100.0] matching
 * the four starting positions at Z = 325, 575, 825, 1075. */
void m335_wall_col(N64CpuCtx *ctx, u32 pos_rad_vaddr)
{
    f32 px;
    f32 pz;
    f32 rad;
    f32 spine_x;
    f32 dx;
    f32 dz;
    f32 dist;
    f32 min_d;
    f32 max_d;
    f32 nx;
    f32 nz;
    f32 pen;
    u16 hit_cnt;

    if (pos_rad_vaddr == 0U) {
        return;
    }
    /* Skip if n64lib Mp3PlayerWallCol already resolved a mesh wall hit */
    if (n64_rd16u(ctx, 0x800EB736U) != 0U) {
        return;
    }
    px = m335_rd_f32(ctx, pos_rad_vaddr + 0x00U);
    pz = m335_rd_f32(ctx, pos_rad_vaddr + 0x08U);
    rad = m335_rd_f32(ctx, pos_rad_vaddr + 0x0CU);
    if (rad < 10.0f) {
        rad = 100.0f;
    }

    spine_x = px;
    if (spine_x < -1000.0f) {
        spine_x = -1000.0f;
    } else if (spine_x > 1000.0f) {
        spine_x = 1000.0f;
    }
    dx = px - spine_x;
    dz = pz;
    dist = (f32)sqrt((double)(dx * dx + dz * dz));

    min_d = 200.0f + rad;
    max_d = 1200.0f - rad;
    nx = 0.0f;
    nz = 0.0f;
    pen = 0.0f;

    if (dist < min_d) {
        if (dist > 0.001f) {
            nx = dx / dist;
            nz = dz / dist;
        } else {
            nx = 0.0f;
            nz = 1.0f;
        }
        pen = min_d - dist;
    } else if (dist > max_d) {
        nx = -dx / dist;
        nz = -dz / dist;
        pen = dist - max_d;
    }

    if (pen > 0.0f) {
        hit_cnt = (u16)n64_rd16u(ctx, 0x800EB736U);
        m335_wr_f32(ctx, 0x800EC298U, nx);
        m335_wr_f32(ctx, 0x800EC29CU, 0.0f);
        m335_wr_f32(ctx, 0x800EC2A0U, nz);
        m335_wr_f32(ctx, 0x800EBE2CU, m335_rd_f32(ctx, 0x800EBE2CU) + nx * pen);
        m335_wr_f32(ctx, 0x800EC5D8U, m335_rd_f32(ctx, 0x800EC5D8U) + nz * pen);
        n64_wr8(ctx, 0x800EBDC4U, 0U);
        n64_wr16(ctx, 0x800EB736U, (u16)(hit_cnt + 1U));
        ctx->r[2] = 1U;
    }
}

/* Start a boat's looping engine SFX (0x41A via 0x8004ACE0 HuAudCharFXPlayerPlay)
 * and return the real MSM voice handle in ctx->r[2].
 * N64Abi_CharFXPlayerPlay has two issues here:
 *  1) It only looks up 0x41A + char + 1 (0x41B..0x422), which are missing from
 *     bank 335 (only base 0x41A is packed, even though 0x41A is a real looping
 *     motor sound with maxVoices=4).
 *  2) It hardcodes ctx->r[2] = 0 instead of returning the active voice handle,
 *     breaking per-boat FXPitchSet / FXVolSet / FXFadeOut.
 * Try per-character 0x41B..0x422 first (future-proof if added to mp3_catalog.json),
 * then fall back cleanly to base 0x41A, and return the real voice handle. */
void m335_play_boat_motor(N64CpuCtx *ctx)
{
    s32 se;
    s32 player;
    s32 id;
    s32 h;

    se = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    player = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    id = -1;
    if (player >= 0 && player < 4) {
        s32 chr;

        chr = (s32)GWPlayerCfg[player].character;
        id = N64FXFind(se + N64CharOf(chr, N64GameGet()) + 1);
    }
    if (id < 0) {
        id = N64FXFind(se);
    }
    if (id < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    h = HuAudFXPlayVol(id, 86);
    ctx->r[2] = (h >= 0) ? (u32)h : 0xFFFFFFFFU;
}

/* Collapse the baked N64 pilot-head vertices on a Water Whirled boat HSF
 * (0x00440009..0x00440010, archive slots 21..28). Across all 8 boat models,
 * faces 0..43 (40 hull faces + 4 cockpit floor/backrest faces, vertices 0..121)
 * are 100% vertex-disjoint from the baked N64 pilot head (faces 44..N-1,
 * vertices 122..V-1). Collapsing head vertices inside the opaque hull hides the
 * baked N64 head cleanly without rebuilding display lists. */
static s32 m335_strip_baked_pilot_head(s16 boat_mp4_mdl)
{
    HSFDATA *hsf;
    s32 stripped;
    s32 oi;

    stripped = 0;
    if (boat_mp4_mdl < 0 || boat_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[boat_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return 0;
    }
    for (oi = 0; oi < hsf->objectNum; oi++) {
        HSFOBJECT *obj;
        HSFBUFFER *vbuf;
        HSFBUFFER *fbuf;
        Vec *verts;
        HSFFACE *faces;
        static u8 body_mark[512];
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
        if (vbuf->count <= 0 || vbuf->count > 512 || fbuf->count <= 44) {
            continue;
        }
        verts = (Vec *)vbuf->data;
        faces = (HSFFACE *)fbuf->data;
        memset(body_mark, 0, (size_t)vbuf->count);
        for (fi = 0; fi < 44; fi++) {
            s32 i0;
            s32 i1;
            s32 i2;

            if ((faces[fi].type & HSF_FACE_MASK) != HSF_FACE_TRI) {
                continue;
            }
            i0 = (s32)faces[fi].indices[0][0];
            i1 = (s32)faces[fi].indices[1][0];
            i2 = (s32)faces[fi].indices[2][0];
            if (i0 < 0 || i0 >= vbuf->count || i1 < 0 || i1 >= vbuf->count || i2 < 0 || i2 >= vbuf->count) {
                continue;
            }
            body_mark[i0] = 1U;
            body_mark[i1] = 1U;
            body_mark[i2] = 1U;
        }
        for (vi = 0; vi < vbuf->count; vi++) {
            if (body_mark[vi] == 0U) {
                verts[vi].x = 0.0f;
                verts[vi].y = 50.0f;
                verts[vi].z = 0.0f;
            }
        }
        DCFlushRange(verts, (u32)vbuf->count * sizeof(Vec));
        stripped = 1;
    }
    return stripped;
}

/* Hook head_mdl directly onto the boat's root NULL node (obj[0], HSF_OBJ_NULL1).
 * Do not use Hu3DModelHookSet() because MakeObjectName() truncates "mp3_68_..."
 * at the digit. Hooking onto the root NULL node draws both the MP4/guest head
 * and the boat hull mesh with the boat's full position, rotation, and 1.1x scale. */
static s32 m335_hook_to_boat(s16 boat_mp4_mdl, s16 head_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *hook_obj;
    HSFCONSTDATA *const_data;
    u32 alloc_no;
    s32 oi;

    if (boat_mp4_mdl < 0 || boat_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    if (head_mdl < 0 || head_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[boat_mp4_mdl].hsf;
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
        alloc_no = (Hu3DData[boat_mp4_mdl].linkMdlId != -1)
            ? Hu3DData[boat_mp4_mdl].mallocNoLink
            : Hu3DData[boat_mp4_mdl].mallocNo;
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
        /* HU3D_CONST_KEEP_MESH (1 << 28): keep rendering boat hull mesh */
        const_data->attr |= 0x10000000U;
    }
    Hu3DData[head_mdl].attr |= HU3D_ATTR_HOOK;
    return 1;
}

/* Load the active MP4/guest/N64-skin character head via DATADIR_BKOOPASUIT and
 * mount it in the boat cockpit after stripping the baked N64 pilot head. */
void m335_attach_pilot_head(s32 player_idx, s16 boat_hmf_id)
{
    N64AbiState *st;
    s16 boat_mp4_mdl;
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
    m335_heads_loaded++;
    st = N64AbiStateGet();
    if (st == NULL || boat_hmf_id < 0 || boat_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    boat_mp4_mdl = st->hmfs[boat_hmf_id].mp4_mdl;
    if (boat_mp4_mdl < 0 || boat_mp4_mdl >= HU3D_MODEL_MAX) {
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
        m335_head_dir_used = 1;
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
    Hu3DModelPosSet(head_mdl, 0.0f, 112.0f, -10.0f);
    Hu3DModelRotSet(head_mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(head_mdl, 1.52f, 1.52f, 1.52f);

    if (!m335_strip_baked_pilot_head(boat_mp4_mdl)
        || !m335_hook_to_boat(boat_mp4_mdl, head_mdl)) {
        if (head_mot >= 0) {
            Hu3DMotionKill(head_mot);
        }
        Hu3DModelKill(head_mdl);
        return;
    }

    m335_boat_mdl[player_idx] = boat_mp4_mdl;
    m335_head_mdl[player_idx] = head_mdl;
    m335_head_mot[player_idx] = head_mot;

    /* Release bkoopasuit archive cache from HEAP_DATA once all 4 pilots are loaded */
    if (m335_heads_loaded >= 4 && m335_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m335_head_dir_used = 0;
    }
}

/* Replace the default N64 corner character portrait esprite (0x00210008..0x0021000F)
 * with the player's active MP4/guest/N64-skin 64x64 face icon from DATADIR_BOARD. */
void m335_replace_hud_icon(s32 player_idx, s16 espr_slot)
{
    N64AbiState *st;
    s16 chr;
    s32 icon_num;
    void *raw;
    ANIMDATA *anim;
    s16 grp;
    s16 spr;

    if (player_idx < 0 || player_idx >= 4) {
        return;
    }
    st = N64AbiStateGet();
    if (st == NULL || espr_slot < 0 || espr_slot >= st->espr_cnt) {
        return;
    }
    chr = GWPlayerCfg[player_idx].character;
    if (chr < 0 || chr >= CHARNO_MAX) {
        return;
    }

    (void)CharGuestHeadDataNum(chr);
    icon_num = DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (s32)chr);
    m335_board_dir_open = 1;
    raw = HuDataSelHeapReadNum(icon_num, HU_MEMNUM_OVL, HEAP_MODEL);
    if (raw != NULL) {
        anim = HuSprAnimRead(raw);
        if (anim != NULL) {
            grp = HuSprGrpCreate(1);
            if (grp >= 0) {
                spr = HuSprCreate(anim, 0, 0);
                if (spr >= 0) {
                    HuSprGrpMemberSet(grp, 0, spr);
                    HuSprBankSet(grp, 0, 0);
                    HuSprSpeedSet(grp, 0, 0.0f);
                    /* 64x64 face icon scaled to 33.3x33.3 GC px to match the
                     * original 18x18 N64 portrait (32.4x36.0 GC px) cleanly. */
                    HuSprScaleSet(grp, 0, 0.52f, 0.52f);
                    if (st->esprs[espr_slot].mp4_spr_grp >= 0) {
                        HuSprGrpKill(st->esprs[espr_slot].mp4_spr_grp);
                    }
                    st->esprs[espr_slot].mp4_spr_grp = grp;
                    m335_icon_grp[player_idx] = grp;
                    m335_icon_espr[player_idx] = espr_slot;
                } else {
                    HuSprGrpKill(grp);
                }
            }
        }
    }

    if (player_idx == 3 && m335_board_dir_open) {
        HuDataDirClose(DATADIR_BOARD);
        m335_board_dir_open = 0;
    }
}

void m335_cleanup(void)
{
    N64AbiState *st;
    s32 i;

    st = N64AbiStateGet();
    for (i = 0; i < 4; i++) {
        if (m335_boat_mdl[i] >= 0) {
            Hu3DModelHookReset(m335_boat_mdl[i]);
            m335_boat_mdl[i] = -1;
        }
        if (m335_head_mdl[i] >= 0) {
            Hu3DModelKill(m335_head_mdl[i]);
            m335_head_mdl[i] = -1;
        }
        if (m335_head_mot[i] >= 0) {
            Hu3DMotionKill(m335_head_mot[i]);
            m335_head_mot[i] = -1;
        }
        if (m335_icon_grp[i] >= 0) {
            HuSprGrpKill(m335_icon_grp[i]);
            m335_icon_grp[i] = -1;
        }
        if (st != NULL && m335_icon_espr[i] >= 0 && m335_icon_espr[i] < st->espr_cnt) {
            st->esprs[m335_icon_espr[i]].mp4_spr_grp = -1;
        }
        m335_icon_espr[i] = -1;
    }
    if (m335_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m335_head_dir_used = 0;
    }
    if (m335_board_dir_open) {
        HuDataDirClose(DATADIR_BOARD);
        m335_board_dir_open = 0;
    }
}

static const N64OvlDesc m335_desc = {
    N64_GAME_MP3,
    35,
    335,
    DATADIR_M335,
    m335_data_nums,
    M335_DATA_COUNT,
    0x801059A0U,
    0x8010A160U,
    0x8010A160U,
    0x8010A560U,
    0x8010A560U,
    0x8010AC90U,
    0x801059A0U,
    m335_data_img,
    1024U,
    m335_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m335_boat_mdl[i] = -1;
        m335_head_mdl[i] = -1;
        m335_head_mot[i] = -1;
        m335_icon_grp[i] = -1;
        m335_icon_espr[i] = -1;
    }
    m335_head_dir_used = 0;
    m335_heads_loaded = 0;
    m335_board_dir_open = 0;

    N64DataSetup(m335_desc.data_dir, m335_desc.data_nums, m335_desc.data_count);
    if (N64RecompInit(&m335_mem, &m335_cpu, &m335_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m335_desc.game, m335_desc.ovl_id, N64_ABI_KIND_4P, m335_desc.entry_addr);
}
