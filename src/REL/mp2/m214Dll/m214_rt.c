/* N64 overlay runtime glue for MP2 ovl 14 (m214: Bowl Over) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "datadir_enum.h"
#include "m214_files.inc"

extern int m214_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m214_data_img[1184];

static N64RecompCtx m214_mem;
static N64CpuCtx m214_cpu;

static s16 m214_pin_hmf[4] = { -1, -1, -1, -1 };
static s16 m214_head_mdl[4] = { -1, -1, -1, -1 };
static s16 m214_head_mot[4] = { -1, -1, -1, -1 };
static s32 m214_head_dir_used;

static s32 m214_strip_pin_dummy_cube(s16 pin_mp4_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *obj;
    HSFBUFFER *vbuf;
    Vec *verts;
    u32 vi;

    if (pin_mp4_mdl < 0 || pin_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[pin_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 2) {
        return 0;
    }
    obj = &hsf->object[2];
    if (obj->type != HSF_OBJ_MESH) {
        return 1;
    }
    vbuf = obj->mesh.vertex;
    if (vbuf == NULL || vbuf->data == NULL || vbuf->count == 0U) {
        return 1;
    }
    verts = (Vec *)vbuf->data;
    for (vi = 0; vi < vbuf->count; vi++) {
        verts[vi].x = 0.0f;
        verts[vi].y = 0.0f;
        verts[vi].z = 0.0f;
    }
    DCFlushRange(verts, vbuf->count * sizeof(Vec));
    return 1;
}

static s32 m214_hook_head_to_pin(s16 pin_mp4_mdl, s16 head_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *hook_obj;
    HSFCONSTDATA *const_data;
    u32 alloc_no;

    if (pin_mp4_mdl < 0 || pin_mp4_mdl >= HU3D_MODEL_MAX ||
        head_mdl < 0 || head_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[pin_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 2) {
        return 0;
    }
    hook_obj = &hsf->object[2];
    const_data = (HSFCONSTDATA *)hook_obj->constData;
    if (const_data == NULL) {
        alloc_no = (Hu3DData[pin_mp4_mdl].linkMdlId != -1)
            ? Hu3DData[pin_mp4_mdl].mallocNoLink
            : Hu3DData[pin_mp4_mdl].mallocNo;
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

void m214_attach_pin_head(s32 player_idx, s16 pin_hmf_id)
{
    N64AbiState *st;
    s16 pin_mp4_mdl;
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
    if (st == NULL || pin_hmf_id < 0 || pin_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    pin_mp4_mdl = st->hmfs[pin_hmf_id].mp4_mdl;
    if (pin_mp4_mdl < 0 || pin_mp4_mdl >= HU3D_MODEL_MAX) {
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
        m214_head_dir_used = 1;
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
    Hu3DModelPosSet(head_mdl, 0.0f, -14.0f, -20.0f);
    Hu3DModelRotSet(head_mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(head_mdl, 0.72f, 0.72f, 0.72f);
    Hu3DModelCameraSet(head_mdl, 1);

    if (!m214_strip_pin_dummy_cube(pin_mp4_mdl)
        || !m214_hook_head_to_pin(pin_mp4_mdl, head_mdl)) {
        if (head_mot >= 0) {
            Hu3DMotionKill(head_mot);
        }
        Hu3DModelKill(head_mdl);
        return;
    }

    m214_pin_hmf[player_idx] = pin_hmf_id;
    m214_head_mdl[player_idx] = head_mdl;
    m214_head_mot[player_idx] = head_mot;
}

void m214_sync_pin_head_cam(s16 hmf_id, u16 cam_mask)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m214_pin_hmf[i] == hmf_id && m214_head_mdl[i] >= 0) {
            Hu3DModelCameraSet(m214_head_mdl[i], cam_mask);
        }
    }
}

static const N64OvlDesc m214_desc = {
    N64_GAME_MP2,
    14,
    214,
    DATADIR_M214,
    m214_data_nums,
    M214_DATA_COUNT,
    0x80102800U,
    0x80109960U,
    0x80109960U,
    0x80109E00U,
    0x80109E00U,
    0x8010A0D0U,
    0x80102800U,
    m214_data_img,
    1184U,
    m214_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m214_pin_hmf[i] = -1;
        m214_head_mdl[i] = -1;
        m214_head_mot[i] = -1;
    }
    m214_head_dir_used = 0;
    N64DataSetup(m214_desc.data_dir, m214_desc.data_nums, m214_desc.data_count);
    if (N64RecompInit(&m214_mem, &m214_cpu, &m214_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m214_desc.game, m214_desc.ovl_id, N64_ABI_KIND_1V3, m214_desc.entry_addr);
    if (m214_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m214_head_dir_used = 0;
    }
}
