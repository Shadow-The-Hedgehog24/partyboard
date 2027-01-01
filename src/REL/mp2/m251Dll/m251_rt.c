/* N64 overlay runtime glue for MP2 ovl 51 (m251: Driver's Ed) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "datadir_enum.h"
#include "m251_files.inc"

extern int m251_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m251_data_img[2320];

static N64RecompCtx m251_mem;
static N64CpuCtx m251_cpu;

static s16 m251_car_mdl = -1;
static s16 m251_head_mdl = -1;
static s16 m251_head_mot = -1;
static s32 m251_head_dir_used;

static s32 m251_strip_n64_driver_head(s16 car_mp4_mdl)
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
             * the car body (y <= 68). */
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

static s32 m251_hook_head_to_car(s16 car_mp4_mdl, s16 head_mdl)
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

void m251_attach_car_head(s32 player_idx, s16 car_hmf_id)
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
        m251_head_dir_used = 1;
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

    if (!m251_strip_n64_driver_head(car_mp4_mdl)
        || !m251_hook_head_to_car(car_mp4_mdl, head_mdl)) {
        if (head_mot >= 0) {
            Hu3DMotionKill(head_mot);
        }
        Hu3DModelKill(head_mdl);
        return;
    }

    m251_car_mdl = car_mp4_mdl;
    m251_head_mdl = head_mdl;
    m251_head_mot = head_mot;

    if (m251_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m251_head_dir_used = 0;
    }
}

static void m251_cleanup(void)
{
    if (m251_car_mdl >= 0) {
        Hu3DModelHookReset(m251_car_mdl);
        m251_car_mdl = -1;
    }
    if (m251_head_mdl >= 0) {
        Hu3DModelKill(m251_head_mdl);
        m251_head_mdl = -1;
    }
    if (m251_head_mot >= 0) {
        Hu3DMotionKill(m251_head_mot);
        m251_head_mot = -1;
    }
    if (m251_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m251_head_dir_used = 0;
    }
}

static const N64OvlDesc m251_desc = {
    N64_GAME_MP2,
    51,
    251,
    DATADIR_M251,
    m251_data_nums,
    M251_DATA_COUNT,
    0x80102800U,
    0x80107D70U,
    0x80107D70U,
    0x80108680U,
    0x80108680U,
    0x8010A540U,
    0x80102800U,
    m251_data_img,
    2320U,
    m251_dispatch
};

void ObjectSetup(void)
{
    m251_car_mdl = -1;
    m251_head_mdl = -1;
    m251_head_mot = -1;
    m251_head_dir_used = 0;
    N64DataSetup(m251_desc.data_dir, m251_desc.data_nums, m251_desc.data_count);
    if (N64RecompInit(&m251_mem, &m251_cpu, &m251_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m251_desc.game, m251_desc.ovl_id, N64_ABI_KIND_1P, m251_desc.entry_addr);
    m251_cleanup();
}
