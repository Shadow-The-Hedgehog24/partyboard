/* N64 overlay runtime glue for MP2 ovl 34 (m234: Shell Shocked) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "datadir_enum.h"
#include "m234_files.inc"

extern int m234_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m234_data_img[2704];

static N64RecompCtx m234_mem;
static N64CpuCtx m234_cpu;

static s16 m234_tank_mdl[4] = { -1, -1, -1, -1 };
static s16 m234_head_mdl[4] = { -1, -1, -1, -1 };
static s16 m234_head_mot[4] = { -1, -1, -1, -1 };
static s32 m234_head_dir_used;
static s32 m234_heads_loaded;

static s32 m234_strip_baked_tank_head(s16 tank_mp4_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *obj;
    HSFBUFFER *vbuf;
    Vec *verts;
    u32 vi;

    if (tank_mp4_mdl < 0 || tank_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[tank_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 12) {
        return 0;
    }
    obj = &hsf->object[12];
    if (obj->type != HSF_OBJ_MESH) {
        return 0;
    }
    vbuf = obj->mesh.vertex;
    if (vbuf == NULL || vbuf->data == NULL || vbuf->count == 0U) {
        return 0;
    }
    verts = (Vec *)vbuf->data;
    for (vi = 0; vi < vbuf->count; vi++) {
        verts[vi].x = 0.0f;
        verts[vi].y = -20.0f;
        verts[vi].z = 0.0f;
    }
    DCFlushRange(verts, vbuf->count * sizeof(Vec));
    return 1;
}

/* Hook the player's chosen head directly onto tank body node obj[2] (143tank-bmerge1_3_1)
 * so it spins and launches skyward together with the tank on defeat. */
static s32 m234_hook_to_tank_body(s16 tank_mp4_mdl, s16 head_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *hook_obj;
    HSFCONSTDATA *const_data;
    u32 alloc_no;

    if (tank_mp4_mdl < 0 || tank_mp4_mdl >= HU3D_MODEL_MAX ||
        head_mdl < 0 || head_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[tank_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 2) {
        return 0;
    }
    hook_obj = &hsf->object[2];
    const_data = (HSFCONSTDATA *)hook_obj->constData;
    if (const_data == NULL) {
        alloc_no = (Hu3DData[tank_mp4_mdl].linkMdlId != -1)
            ? Hu3DData[tank_mp4_mdl].mallocNoLink
            : Hu3DData[tank_mp4_mdl].mallocNo;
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

void m234_attach_tank_head(s32 player_idx, s16 tank_hmf_id)
{
    N64AbiState *st;
    s16 tank_mp4_mdl;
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
    m234_heads_loaded++;
    st = N64AbiStateGet();
    if (st == NULL || tank_hmf_id < 0 || tank_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    tank_mp4_mdl = st->hmfs[tank_hmf_id].mp4_mdl;
    if (tank_mp4_mdl < 0 || tank_mp4_mdl >= HU3D_MODEL_MAX) {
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
        m234_head_dir_used = 1;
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
    Hu3DModelPosSet(head_mdl, 0.0f, 82.0f, -4.0f);
    Hu3DModelRotSet(head_mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(head_mdl, 0.75f, 0.75f, 0.75f);

    if (!m234_strip_baked_tank_head(tank_mp4_mdl)
        || !m234_hook_to_tank_body(tank_mp4_mdl, head_mdl)) {
        if (head_mot >= 0) {
            Hu3DMotionKill(head_mot);
        }
        Hu3DModelKill(head_mdl);
        return;
    }

    m234_tank_mdl[player_idx] = tank_mp4_mdl;
    m234_head_mdl[player_idx] = head_mdl;
    m234_head_mot[player_idx] = head_mot;

    if (m234_heads_loaded >= 4 && m234_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m234_head_dir_used = 0;
    }
}

void m234_tank_head_cleanup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m234_tank_mdl[i] >= 0) {
            Hu3DModelHookReset(m234_tank_mdl[i]);
            m234_tank_mdl[i] = -1;
        }
        if (m234_head_mdl[i] >= 0) {
            Hu3DModelKill(m234_head_mdl[i]);
            m234_head_mdl[i] = -1;
        }
        if (m234_head_mot[i] >= 0) {
            Hu3DMotionKill(m234_head_mot[i]);
            m234_head_mot[i] = -1;
        }
    }
    if (m234_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m234_head_dir_used = 0;
    }
}

static const N64OvlDesc m234_desc = {
    N64_GAME_MP2,
    34,
    234,
    DATADIR_M234,
    m234_data_nums,
    M234_DATA_COUNT,
    0x80102800U,
    0x8010CAE0U,
    0x8010CAE0U,
    0x8010D570U,
    0x8010D570U,
    0x8010DFF0U,
    0x80102800U,
    m234_data_img,
    2704U,
    m234_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m234_tank_mdl[i] = -1;
        m234_head_mdl[i] = -1;
        m234_head_mot[i] = -1;
    }
    m234_head_dir_used = 0;
    m234_heads_loaded = 0;

    N64DataSetup(m234_desc.data_dir, m234_desc.data_nums, m234_desc.data_count);
    if (N64RecompInit(&m234_mem, &m234_cpu, &m234_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m234_desc.game, m234_desc.ovl_id, N64_ABI_KIND_4P, m234_desc.entry_addr);
}
