/* N64 overlay runtime glue for MP3 ovl 23 (m323: Aces High) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/pad.h"
#include "datadir_enum.h"
#include "m323_files.inc"

extern int m323_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m323_data_img[784];
extern HUPROCESS *N64ObjManGet(void);

/* Analog trigger Schmitt-trigger thresholds (0..255) for responsive rapid tapping
 * without staying latched during half-releases on GameCube / Steam Deck triggers. */
#define M323_TRIG_PRESS_THRESH   105U
#define M323_TRIG_RELEASE_THRESH  60U

static N64RecompCtx m323_mem;
static N64CpuCtx m323_cpu;

static u8 m323_prev_fire[4];
static u8 m323_fire_held[4];
static u8 m323_fire_down_latch[4];
static u8 m323_trig_r_on[4];
static u8 m323_trig_l_on[4];
static u32 m323_fire_poll_tick;
static s32 m323_fire_poll_active;
static s16 m323_plane_mdl[4] = { -1, -1, -1, -1 };
static s16 m323_head_mdl[4] = { -1, -1, -1, -1 };
static s16 m323_head_mot[4] = { -1, -1, -1, -1 };
static s32 m323_head_dir_used;
static s32 m323_heads_loaded;

static const N64OvlDesc m323_desc = {
    N64_GAME_MP3,
    23,
    323,
    DATADIR_M323,
    m323_data_nums,
    M323_DATA_COUNT,
    0x801059A0U,
    0x8010DB40U,
    0x8010DB40U,
    0x8010DE50U,
    0x8010DE50U,
    0x8010DF30U,
    0x801059A0U,
    m323_data_img,
    784U,
    m323_dispatch
};

static void m323_sample_fire_pad(s32 pad_idx)
{
    u16 digital_btn;
    u16 digital_down;
    u8 fire_now;

    digital_btn = (u16)(HuPadBtn[pad_idx] & (PAD_TRIGGER_R | PAD_TRIGGER_Z | PAD_TRIGGER_L));
    digital_down = (u16)(HuPadBtnDown[pad_idx] & (PAD_TRIGGER_R | PAD_TRIGGER_Z | PAD_TRIGGER_L));

    if (m323_trig_r_on[pad_idx] == 0U) {
        if ((u32)HuPadTrigR[pad_idx] >= M323_TRIG_PRESS_THRESH) {
            m323_trig_r_on[pad_idx] = 1U;
        }
    } else {
        if ((u32)HuPadTrigR[pad_idx] <= M323_TRIG_RELEASE_THRESH) {
            m323_trig_r_on[pad_idx] = 0U;
        }
    }

    if (m323_trig_l_on[pad_idx] == 0U) {
        if ((u32)HuPadTrigL[pad_idx] >= M323_TRIG_PRESS_THRESH) {
            m323_trig_l_on[pad_idx] = 1U;
        }
    } else {
        if ((u32)HuPadTrigL[pad_idx] <= M323_TRIG_RELEASE_THRESH) {
            m323_trig_l_on[pad_idx] = 0U;
        }
    }

    fire_now = (digital_btn != 0U || m323_trig_r_on[pad_idx] != 0U || m323_trig_l_on[pad_idx] != 0U) ? 1U : 0U;
    if ((fire_now != 0U && m323_prev_fire[pad_idx] == 0U) || digital_down != 0U) {
        m323_fire_down_latch[pad_idx] = 1U;
    }
    m323_prev_fire[pad_idx] = fire_now;
    m323_fire_held[pad_idx] = fire_now;
}

/* 60 Hz sampler running before N64TickObjFunc so brief trigger taps/releases and
 * digital R clicks between 30 Hz game ticks are never dropped. */
static void m323_fire_poll_func(OMOBJ *object)
{
    s32 p;

    (void)object;
    if (m323_fire_poll_tick != N64FrameCount) {
        for (p = 0; p < 4; p++) {
            m323_fire_down_latch[p] = 0U;
        }
        m323_fire_poll_tick = N64FrameCount;
    }
    for (p = 0; p < 4; p++) {
        m323_sample_fire_pad(p);
    }
}

/* Map R (digital or analog with hysteresis), Z, and L (digital or analog) to N64 Z trigger
 * (0x2000) so firing missiles (edge-triggered) and charging Bullet Bills (held) work cleanly. */
void m323_apply_fire_triggers(N64CpuCtx *ctx, s32 pad_idx, u32 down_vaddr, u32 held_vaddr)
{
    u16 held;
    u16 down;

    if (pad_idx < 0 || pad_idx >= 4) {
        return;
    }
    if (!m323_fire_poll_active) {
        m323_sample_fire_pad(pad_idx);
    }
    if (m323_fire_held[pad_idx] != 0U) {
        held = (u16)n64_rd16u(ctx, held_vaddr);
        n64_wr16(ctx, held_vaddr, (u16)(held | 0x2000U));
    }
    if (m323_fire_down_latch[pad_idx] != 0U) {
        down = (u16)n64_rd16u(ctx, down_vaddr);
        n64_wr16(ctx, down_vaddr, (u16)(down | 0x2000U));
        m323_fire_down_latch[pad_idx] = 0U;
    }
}

/* Mark flat 2D XY billboard quad models (bullets slots 0..7, explosions slot 32/33,
 * created with N64 HMF billboard attr 0x0800) with MP4 HSF_MATERIAL_BBOARD |
 * HSF_MATERIAL_NOCULL so they face every split-screen camera and never disappear
 * edge-on or get backface-culled when turning the plane. */
void m323_enable_billboard(s16 hmf_id)
{
    N64AbiState *st;
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 oi;

    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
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
    for (oi = 0; oi < hsf->objectNum; oi++) {
        if (hsf->object[oi].type == HSF_OBJ_MESH) {
            hsf->object[oi].flags |= (HSF_MATERIAL_BBOARD | HSF_MATERIAL_NOCULL);
        }
    }
}

/* Collapse the baked N64 pilot-head vertices on an Aces High biplane HSF (slots 12..19).
 * Across all 8 biplane models, the 28 plane-body triangles (70 vertices) are completely
 * vertex-disjoint from the pilot-head triangles (minY > 51.0, excluding the single flat
 * cockpit-top triangle at Y == 60.0 with maxZ >= -11.0). Collapsing head vertices to a
 * point inside the fuselage hides the baked N64 head without rebuilding display lists. */
static s32 m323_strip_baked_pilot_head(s16 plane_mp4_mdl)
{
    HSFDATA *hsf;
    s32 stripped;
    s32 oi;

    stripped = 0;
    if (plane_mp4_mdl < 0 || plane_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[plane_mp4_mdl].hsf;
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
        if (vbuf->count <= 0 || vbuf->count > 512 || fbuf->count <= 0) {
            continue;
        }
        verts = (Vec *)vbuf->data;
        faces = (HSFFACE *)fbuf->data;
        memset(body_mark, 0, (size_t)vbuf->count);
        for (fi = 0; fi < fbuf->count; fi++) {
            s32 i0;
            s32 i1;
            s32 i2;
            float y0;
            float y1;
            float y2;
            float min_y;
            float max_y;
            float max_z;
            s32 is_cockpit_cap;
            s32 is_head;

            if ((faces[fi].type & HSF_FACE_MASK) != HSF_FACE_TRI) {
                continue;
            }
            i0 = (s32)faces[fi].indices[0][0];
            i1 = (s32)faces[fi].indices[1][0];
            i2 = (s32)faces[fi].indices[2][0];
            if (i0 < 0 || i0 >= vbuf->count || i1 < 0 || i1 >= vbuf->count || i2 < 0 || i2 >= vbuf->count) {
                continue;
            }
            y0 = verts[i0].y;
            y1 = verts[i1].y;
            y2 = verts[i2].y;
            min_y = y0;
            if (y1 < min_y) {
                min_y = y1;
            }
            if (y2 < min_y) {
                min_y = y2;
            }
            max_y = y0;
            if (y1 > max_y) {
                max_y = y1;
            }
            if (y2 > max_y) {
                max_y = y2;
            }
            max_z = verts[i0].z;
            if (verts[i1].z > max_z) {
                max_z = verts[i1].z;
            }
            if (verts[i2].z > max_z) {
                max_z = verts[i2].z;
            }
            is_cockpit_cap = (max_y <= 60.2f && min_y >= 59.8f && max_z >= -11.0f);
            is_head = (min_y > 51.0f && !is_cockpit_cap);
            if (!is_head) {
                body_mark[i0] = 1U;
                body_mark[i1] = 1U;
                body_mark[i2] = 1U;
            }
        }
        for (vi = 0; vi < vbuf->count; vi++) {
            if (body_mark[vi] == 0U) {
                verts[vi].x = 0.0f;
                verts[vi].y = 35.0f;
                verts[vi].z = -40.0f;
            }
        }
        DCFlushRange(verts, (u32)vbuf->count * sizeof(Vec));
        stripped = 1;
    }
    return stripped;
}

/* Hook head_mdl directly onto the plane's root NULL node (obj[0], HSF_OBJ_NULL1).
 * Hu3DModelHookSet(plane, "mp3_56_XX_o1", head) fails because MakeObjectName()
 * truncates at "_5" -> "mp3", and hooking onto the HSF_OBJ_MESH node without
 * HU3D_CONST_KEEP_MESH would hide the plane mesh. Hooking onto the root NULL node
 * draws both the pilot head and all child plane meshes with the full plane transform. */
static s32 m323_hook_to_plane(s16 plane_mp4_mdl, s16 head_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *hook_obj;
    HSFCONSTDATA *const_data;
    u32 alloc_no;
    s32 oi;

    if (plane_mp4_mdl < 0 || plane_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    if (head_mdl < 0 || head_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[plane_mp4_mdl].hsf;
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
        alloc_no = (Hu3DData[plane_mp4_mdl].linkMdlId != -1)
            ? Hu3DData[plane_mp4_mdl].mallocNoLink
            : Hu3DData[plane_mp4_mdl].mallocNo;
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
        /* HU3D_CONST_KEEP_MESH (1 << 28): keep rendering plane body mesh */
        const_data->attr |= 0x10000000U;
    }
    Hu3DData[head_mdl].attr |= HU3D_ATTR_HOOK;
    return 1;
}

/* Load the active MP4 character head (hero, N64 skin, guest, Pangoro, Shadow, Lancelot,
 * Bowser, Koopa Kid with chosen color, Koopa Troopa) via DATADIR_BKOOPASUIT and hook it
 * onto the player's biplane cockpit after stripping the baked N64 pilot head. */
void m323_attach_pilot_head(s32 player_idx, s16 plane_hmf_id)
{
    N64AbiState *st;
    s16 plane_mp4_mdl;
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
    m323_heads_loaded++;
    st = N64AbiStateGet();
    if (st == NULL || plane_hmf_id < 0 || plane_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    plane_mp4_mdl = st->hmfs[plane_hmf_id].mp4_mdl;
    if (plane_mp4_mdl < 0 || plane_mp4_mdl >= HU3D_MODEL_MAX) {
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
        m323_head_dir_used = 1;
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
                /* Hold pose at frame 0 with speed 0.0f (NOT HU3D_MOTATTR_PAUSE, so
                 * EnvelopeProc still runs and collapses body bones to scale 0). */
                Hu3DMotionSet(head_mdl, head_mot);
                Hu3DMotionTimeSet(head_mdl, 0.0f);
                Hu3DMotionSpeedSet(head_mdl, 0.0f);
                Hu3DMotionCalc(head_mdl);
            }
        }
    }

    /* Restore player's chosen Koopa Kid color (Hu3DModelCreate applied random NPC color) */
    kk_col = KoopaKidColorGet(player_idx);
    if (kk_col >= 0) {
        KoopaKidColorHu3DSet(head_mdl, kk_col);
    }

    Hu3DModelAmbSet(head_mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelPosSet(head_mdl, 0.0f, 74.0f, -48.0f);
    Hu3DModelRotSet(head_mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(head_mdl, 0.78f, 0.78f, 0.78f);

    if (!m323_strip_baked_pilot_head(plane_mp4_mdl)
        || !m323_hook_to_plane(plane_mp4_mdl, head_mdl)) {
        if (head_mot >= 0) {
            Hu3DMotionKill(head_mot);
        }
        Hu3DModelKill(head_mdl);
        return;
    }

    m323_plane_mdl[player_idx] = plane_mp4_mdl;
    m323_head_mdl[player_idx] = head_mdl;
    m323_head_mot[player_idx] = head_mot;

    /* Release bkoopasuit archive cache from HEAP_DATA once all 4 pilots are loaded */
    if (m323_heads_loaded >= 4 && m323_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m323_head_dir_used = 0;
    }
}

void m323_pilot_cleanup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m323_plane_mdl[i] >= 0) {
            Hu3DModelHookReset(m323_plane_mdl[i]);
            m323_plane_mdl[i] = -1;
        }
        if (m323_head_mdl[i] >= 0) {
            Hu3DModelKill(m323_head_mdl[i]);
            m323_head_mdl[i] = -1;
        }
        if (m323_head_mot[i] >= 0) {
            Hu3DMotionKill(m323_head_mot[i]);
            m323_head_mot[i] = -1;
        }
    }
    if (m323_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m323_head_dir_used = 0;
    }
}

void ObjectSetup(void)
{
    s32 i;
    HUPROCESS *objman;

    for (i = 0; i < 4; i++) {
        m323_prev_fire[i] = 0U;
        m323_fire_held[i] = 0U;
        m323_fire_down_latch[i] = 0U;
        m323_trig_r_on[i] = 0U;
        m323_trig_l_on[i] = 0U;
        m323_plane_mdl[i] = -1;
        m323_head_mdl[i] = -1;
        m323_head_mot[i] = -1;
    }
    m323_fire_poll_tick = 0U;
    m323_fire_poll_active = 0;
    m323_head_dir_used = 0;
    m323_heads_loaded = 0;

    N64DataSetup(m323_desc.data_dir, m323_desc.data_nums, m323_desc.data_count);
    if (N64RecompInit(&m323_mem, &m323_cpu, &m323_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m323_desc.game, m323_desc.ovl_id, N64_ABI_KIND_4P, m323_desc.entry_addr);
    objman = N64ObjManGet();
    if (objman != NULL) {
        if (omAddObjEx(objman, 50, 0, 0, -1, m323_fire_poll_func) != NULL) {
            m323_fire_poll_active = 1;
        }
    }
}
