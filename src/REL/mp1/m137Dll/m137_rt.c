/* N64 overlay runtime glue for MP1 ovl 37 (m137: Slot Car Derby) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "datadir_enum.h"
#include "m137_files.inc"

extern int m137_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m137_data_img[4464];

static N64RecompCtx m137_mem;
static N64CpuCtx m137_cpu;

static s16 m137_car_mdl[4] = { -1, -1, -1, -1 };
static s16 m137_hook_idx[4] = { -1, -1, -1, -1 };
static s16 m137_head_mdl[4] = { -1, -1, -1, -1 };
static s16 m137_head_mot[4] = { -1, -1, -1, -1 };
static s32 m137_head_dir_used;
static s32 m137_heads_loaded;

static s32 m137_find_car_head_nodes(HSFDATA *hsf, s32 *out_hook_idx, s32 *out_dummy_idx)
{
    s32 i;
    s32 dummy_idx = -1;
    s32 hook_idx = -1;

    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 1) {
        return 0;
    }
    for (i = 0; i < (s32)hsf->objectNum; i++) {
        HSFOBJECT *obj = &hsf->object[i];
        if (obj->type == HSF_OBJ_MESH && obj->mesh.vertex != NULL &&
            obj->mesh.vertex->count > 0U && obj->mesh.vertex->count <= 8U && i >= 3) {
            dummy_idx = i;
            break;
        }
    }
    if (dummy_idx < 0 && hsf->objectNum > 4 && hsf->object[4].type == HSF_OBJ_MESH) {
        dummy_idx = 4;
    }
    if (dummy_idx >= 0) {
        if (hsf->object[dummy_idx].mesh.parent != NULL) {
            s32 par = (s32)(hsf->object[dummy_idx].mesh.parent - hsf->object);
            if (par >= 0 && par < (s32)hsf->objectNum) {
                hook_idx = par;
            }
        }
        if (hook_idx < 0 && dummy_idx > 0) {
            hook_idx = dummy_idx - 1;
        }
    }
    if (hook_idx < 0) {
        hook_idx = (hsf->objectNum > 3) ? 3 : 0;
    }
    *out_hook_idx = hook_idx;
    *out_dummy_idx = dummy_idx;
    return 1;
}

static void m137_strip_car_dummy_quad(HSFDATA *hsf, s32 dummy_idx)
{
    HSFOBJECT *obj;
    HSFBUFFER *vbuf;
    Vec *verts;
    u32 vi;

    if (hsf == NULL || dummy_idx < 0 || dummy_idx >= (s32)hsf->objectNum) {
        return;
    }
    obj = &hsf->object[dummy_idx];
    if (obj->type != HSF_OBJ_MESH) {
        return;
    }
    vbuf = obj->mesh.vertex;
    if (vbuf == NULL || vbuf->data == NULL || vbuf->count == 0U) {
        return;
    }
    verts = (Vec *)vbuf->data;
    for (vi = 0; vi < vbuf->count; vi++) {
        verts[vi].x = 0.0f;
        verts[vi].y = 0.0f;
        verts[vi].z = 0.0f;
    }
    DCFlushRange(verts, vbuf->count * sizeof(Vec));
}

static s32 m137_hook_head_to_car(s16 car_mp4_mdl, s32 hook_idx, s16 head_mdl)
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
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL ||
        hook_idx < 0 || hook_idx >= (s32)hsf->objectNum) {
        return 0;
    }
    hook_obj = &hsf->object[hook_idx];
    const_data = (HSFCONSTDATA *)hook_obj->constData;
    if (const_data == NULL) {
        alloc_no = (Hu3DData[car_mp4_mdl].linkMdlId != -1)
            ? Hu3DData[car_mp4_mdl].mallocNoLink
            : Hu3DData[car_mp4_mdl].mallocNo;
        const_data = (HSFCONSTDATA *)HuMemDirectMallocNum(
            HEAP_MODEL, (s32)sizeof(HSFCONSTDATA), alloc_no);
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

void m137_attach_car_head(s32 player_idx, s16 car_hmf_id)
{
    N64AbiState *st;
    s16 car_mp4_mdl;
    HSFDATA *hsf;
    s16 chr;
    s32 head_data;
    void *raw_mdl;
    void *raw_mot;
    s16 head_mdl;
    s16 head_mot;
    s32 need_pose;
    s32 kk_col;
    s32 hook_idx;
    s32 dummy_idx;

    if (player_idx < 0 || player_idx >= 4) {
        return;
    }
    m137_heads_loaded++;
    st = N64AbiStateGet();
    if (st == NULL || car_hmf_id < 0 || car_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    car_mp4_mdl = st->hmfs[car_hmf_id].mp4_mdl;
    if (car_mp4_mdl < 0 || car_mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[car_mp4_mdl].hsf;
    if (!m137_find_car_head_nodes(hsf, &hook_idx, &dummy_idx)) {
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
        m137_head_dir_used = 1;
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
    Hu3DModelPosSet(head_mdl, 0.0f, 4.0f, 0.0f);
    Hu3DModelRotSet(head_mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(head_mdl, 0.65f, 0.65f, 0.65f);

    m137_strip_car_dummy_quad(hsf, dummy_idx);
    if (!m137_hook_head_to_car(car_mp4_mdl, hook_idx, head_mdl)) {
        if (head_mot >= 0) {
            Hu3DMotionKill(head_mot);
        }
        Hu3DModelKill(head_mdl);
        return;
    }

    m137_car_mdl[player_idx] = car_mp4_mdl;
    m137_hook_idx[player_idx] = (s16)hook_idx;
    m137_head_mdl[player_idx] = head_mdl;
    m137_head_mot[player_idx] = head_mot;

    if (m137_heads_loaded >= 4 && m137_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m137_head_dir_used = 0;
    }
}

void m137_cleanup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m137_car_mdl[i] >= 0 && m137_car_mdl[i] < HU3D_MODEL_MAX &&
            m137_hook_idx[i] >= 0) {
            HSFDATA *hsf = Hu3DData[m137_car_mdl[i]].hsf;
            if (hsf != NULL && hsf != (HSFDATA *)-1 && hsf->object != NULL &&
                (s32)m137_hook_idx[i] < (s32)hsf->objectNum) {
                HSFCONSTDATA *cd = (HSFCONSTDATA *)hsf->object[m137_hook_idx[i]].constData;
                if (cd != NULL && cd->hookMdlId == m137_head_mdl[i]) {
                    cd->hookMdlId = -1;
                }
            }
            m137_car_mdl[i] = -1;
            m137_hook_idx[i] = -1;
        }
        if (m137_head_mdl[i] >= 0) {
            Hu3DModelKill(m137_head_mdl[i]);
            m137_head_mdl[i] = -1;
        }
        if (m137_head_mot[i] >= 0) {
            Hu3DMotionKill(m137_head_mot[i]);
            m137_head_mot[i] = -1;
        }
    }
    if (m137_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m137_head_dir_used = 0;
    }
}

static const N64OvlDesc m137_desc = {
    N64_GAME_MP1,
    37,
    137,
    DATADIR_M137,
    m137_data_nums,
    M137_DATA_COUNT,
    0x800F65E0U,
    0x801002B0U,
    0x801002B0U,
    0x80101420U,
    0x80101420U,
    0x80103300U,
    0x800F65E0U,
    m137_data_img,
    4464U,
    m137_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m137_car_mdl[i] = -1;
        m137_hook_idx[i] = -1;
        m137_head_mdl[i] = -1;
        m137_head_mot[i] = -1;
    }
    m137_head_dir_used = 0;
    m137_heads_loaded = 0;
    N64DataSetup(m137_desc.data_dir, m137_desc.data_nums, m137_desc.data_count);
    if (N64RecompInit(&m137_mem, &m137_cpu, &m137_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m137_desc.game, m137_desc.ovl_id, N64_ABI_KIND_4P, m137_desc.entry_addr);
    m137_cleanup();
}
