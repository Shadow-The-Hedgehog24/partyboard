/* N64 overlay runtime glue for MP2 ovl 9 (m209: Bumper Balloon Cars) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "datadir_enum.h"
#include "m209_files.inc"

extern int m209_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m209_data_img[272];

static N64RecompCtx m209_mem;
static N64CpuCtx m209_cpu;

static s16 m209_car_mdl[4] = { -1, -1, -1, -1 };
static s16 m209_head_mdl[4] = { -1, -1, -1, -1 };
static s16 m209_head_mot[4] = { -1, -1, -1, -1 };
static s32 m209_head_dir_used;
static s32 m209_heads_loaded;

static s32 m209_strip_n64_driver_head(s16 car_mp4_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *obj;
    HSFBUFFER *vbuf;
    Vec *verts;
    u32 vi;
    s32 oi;

    if (car_mp4_mdl < 0 || car_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[car_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 0) {
        return 0;
    }
    for (oi = 0; oi < hsf->objectNum; oi++) {
        obj = &hsf->object[oi];
        if (obj->type != HSF_OBJ_MESH) {
            continue;
        }
        vbuf = obj->mesh.vertex;
        if (vbuf == NULL || vbuf->data == NULL || vbuf->count == 0U) {
            continue;
        }
        verts = (Vec *)vbuf->data;
        for (vi = 0; vi < vbuf->count; vi++) {
            /* Collapse N64 driver head vertices in the cockpit while preserving
             * the car body (y <= 68) and rear balloon pole (z <= -52). */
            if (verts[vi].y > 68.0f && verts[vi].x > -34.0f &&
                verts[vi].x < 34.0f && verts[vi].z > -52.0f) {
                verts[vi].x = 0.0f;
                verts[vi].y = 66.0f;
                verts[vi].z = -10.0f;
            }
        }
        DCFlushRange(verts, vbuf->count * sizeof(Vec));
    }
    return 1;
}

static s32 m209_hook_head_to_car(s16 car_mp4_mdl, s16 head_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *hook_obj;
    HSFCONSTDATA *const_data;
    u32 alloc_no;

    if (car_mp4_mdl < 0 || car_mp4_mdl >= HU3D_MODEL_MAX ||
        head_mdl < 0 || head_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[car_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 0) {
        return 0;
    }
    hook_obj = &hsf->object[0];
    const_data = (HSFCONSTDATA *)hook_obj->constData;
    if (const_data == NULL) {
        alloc_no = (Hu3DData[car_mp4_mdl].linkMdlId != -1)
            ? Hu3DData[car_mp4_mdl].mallocNoLink
            : Hu3DData[car_mp4_mdl].mallocNo;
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
        const_data->attr |= 0x10000000U;
    }
    Hu3DData[head_mdl].attr |= HU3D_ATTR_HOOK;
    return 1;
}

void m209_attach_car_head(s32 player_idx, s16 car_hmf_id)
{
    N64AbiState *st;
    s16 car_mp4_mdl;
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
    m209_heads_loaded++;
    st = N64AbiStateGet();
    if (st == NULL || car_hmf_id < 0 || car_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    car_mp4_mdl = st->hmfs[car_hmf_id].mp4_mdl;
    if (car_mp4_mdl < 0 || car_mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    chr = GWPlayerCfg[player_idx].character;
    if (chr < 0 || chr >= CHARNO_MAX) {
        return;
    }

    (void)CharGuestHeadDataNum(chr);
    head_data = DATA_MAKE_NUM(DATADIR_BKOOPASUIT, (s32)chr * 3);
    need_pose = (CharGuestGet(chr) != CHAR_GUEST_NONE)
        || (CharSkinGet(chr) != 0 && HuDataRedirectHas(head_data));
    if (!HuDataRedirectHas(head_data)) {
        m209_head_dir_used = 1;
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
                Hu3DMotionSet(head_mdl, head_mot);
                Hu3DMotionTimeSet(head_mdl, 0.0f);
                Hu3DMotionSpeedSet(head_mdl, 0.0f);
                Hu3DMotionCalc(head_mdl);
            }
        }
    }

    kk_col = KoopaKidColorGet(player_idx);
    if (kk_col >= 0) {
        KoopaKidColorHu3DSet(head_mdl, kk_col);
    }

    Hu3DModelAmbSet(head_mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelPosSet(head_mdl, 0.0f, 88.0f, -10.0f);
    Hu3DModelRotSet(head_mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(head_mdl, 0.78f, 0.78f, 0.78f);

    if (!m209_strip_n64_driver_head(car_mp4_mdl)
        || !m209_hook_head_to_car(car_mp4_mdl, head_mdl)) {
        if (head_mot >= 0) {
            Hu3DMotionKill(head_mot);
        }
        Hu3DModelKill(head_mdl);
        return;
    }

    m209_car_mdl[player_idx] = car_mp4_mdl;
    m209_head_mdl[player_idx] = head_mdl;
    m209_head_mot[player_idx] = head_mot;

    if (m209_heads_loaded >= 4 && m209_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m209_head_dir_used = 0;
    }
}

void m209_fix_balloon_cull(s16 hmf_id)
{
    N64AbiState *st = N64AbiStateGet();
    s16 mp4_mdl;

    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
        Hu3DModelAttrSet(mp4_mdl, HU3D_ATTR_NOCULL);
    }
}

static void m209_cleanup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m209_car_mdl[i] >= 0) {
            Hu3DModelHookReset(m209_car_mdl[i]);
            m209_car_mdl[i] = -1;
        }
        if (m209_head_mdl[i] >= 0) {
            Hu3DModelKill(m209_head_mdl[i]);
            m209_head_mdl[i] = -1;
        }
        if (m209_head_mot[i] >= 0) {
            Hu3DMotionKill(m209_head_mot[i]);
            m209_head_mot[i] = -1;
        }
    }
    if (m209_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m209_head_dir_used = 0;
    }
}

static const N64OvlDesc m209_desc = {
    N64_GAME_MP2,
    9,
    209,
    DATADIR_M209,
    m209_data_nums,
    M209_DATA_COUNT,
    0x80102800U,
    0x80108520U,
    0x80108520U,
    0x80108630U,
    0x80108630U,
    0x8010A5A0U,
    0x80102800U,
    m209_data_img,
    272U,
    m209_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m209_car_mdl[i] = -1;
        m209_head_mdl[i] = -1;
        m209_head_mot[i] = -1;
    }
    m209_head_dir_used = 0;
    m209_heads_loaded = 0;
    N64DataSetup(m209_desc.data_dir, m209_desc.data_nums, m209_desc.data_count);
    if (N64RecompInit(&m209_mem, &m209_cpu, &m209_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m209_desc.game, m209_desc.ovl_id, N64_ABI_KIND_BATTLE, m209_desc.entry_addr);
    m209_cleanup();
}
