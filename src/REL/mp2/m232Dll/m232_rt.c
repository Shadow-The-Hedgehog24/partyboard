/* N64 overlay runtime glue for MP2 ovl 32 (m232: Magnet Carta) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "datadir_enum.h"
#include "m232_files.inc"

extern int m232_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m232_data_img[608];

static N64RecompCtx m232_mem;
static N64CpuCtx m232_cpu;

static s16 m232_n64_head_mdl[4] = { -1, -1, -1, -1 };
static s16 m232_mp4_head_mdl[4] = { -1, -1, -1, -1 };
static s16 m232_mp4_head_mot[4] = { -1, -1, -1, -1 };
static s32 m232_head_dir_used;
static s32 m232_heads_loaded;

static s32 m232_replace_n64_head_mesh(s16 n64_mp4_mdl, s16 mp4_head_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *mesh_obj = NULL;
    HSFBUFFER *vbuf;
    Vec *verts;
    u32 vi;
    s32 oi;
    f32 minx, maxx, miny, maxy, minz, maxz;
    f32 cx, cy, cz;
    HSFCONSTDATA *const_data;
    u32 alloc_no;

    if (n64_mp4_mdl < 0 || n64_mp4_mdl >= HU3D_MODEL_MAX ||
        mp4_head_mdl < 0 || mp4_head_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[n64_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 0) {
        return 0;
    }
    for (oi = 0; oi < hsf->objectNum; oi++) {
        if (hsf->object[oi].type == HSF_OBJ_MESH &&
            hsf->object[oi].mesh.vertex != NULL &&
            hsf->object[oi].mesh.vertex->data != NULL &&
            hsf->object[oi].mesh.vertex->count > 0U) {
            mesh_obj = &hsf->object[oi];
            break;
        }
    }
    if (mesh_obj == NULL) {
        return 0;
    }
    vbuf = mesh_obj->mesh.vertex;
    verts = (Vec *)vbuf->data;
    minx = maxx = verts[0].x;
    miny = maxy = verts[0].y;
    minz = maxz = verts[0].z;
    for (vi = 1U; vi < vbuf->count; vi++) {
        if (verts[vi].x < minx) { minx = verts[vi].x; }
        if (verts[vi].x > maxx) { maxx = verts[vi].x; }
        if (verts[vi].y < miny) { miny = verts[vi].y; }
        if (verts[vi].y > maxy) { maxy = verts[vi].y; }
        if (verts[vi].z < minz) { minz = verts[vi].z; }
        if (verts[vi].z > maxz) { maxz = verts[vi].z; }
    }
    cx = (minx + maxx) * 0.5f;
    cy = (miny + maxy) * 0.5f;
    cz = (minz + maxz) * 0.5f;

    for (vi = 0U; vi < vbuf->count; vi++) {
        verts[vi].x = 0.0f;
        verts[vi].y = 0.0f;
        verts[vi].z = 0.0f;
    }
    DCFlushRange(verts, vbuf->count * sizeof(Vec));

    const_data = (HSFCONSTDATA *)mesh_obj->constData;
    if (const_data == NULL) {
        alloc_no = (Hu3DData[n64_mp4_mdl].linkMdlId != -1)
            ? Hu3DData[n64_mp4_mdl].mallocNoLink
            : Hu3DData[n64_mp4_mdl].mallocNo;
        const_data = (HSFCONSTDATA *)HuMemDirectMallocNum(HEAP_MODEL, (s32)sizeof(HSFCONSTDATA), alloc_no);
        if (const_data == NULL) {
            return 0;
        }
        memset(const_data, 0, sizeof(HSFCONSTDATA));
        const_data->hookMdlId = -1;
        const_data->hiliteMap = NULL;
        mesh_obj->constData = const_data;
    }
    const_data->hookMdlId = mp4_head_mdl;
    const_data->attr |= 0x10000000U;
    Hu3DData[mp4_head_mdl].attr |= HU3D_ATTR_HOOK;
    Hu3DModelPosSet(mp4_head_mdl, cx, cy - 4.0f, cz);
    Hu3DModelRotSet(mp4_head_mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(mp4_head_mdl, 0.72f, 0.72f, 0.72f);
    return 1;
}

void m232_attach_car_head(s32 player_idx, s16 head_hmf_id)
{
    N64AbiState *st;
    s16 n64_mp4_mdl;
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
    m232_heads_loaded++;
    st = N64AbiStateGet();
    if (st == NULL || head_hmf_id < 0 || head_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    n64_mp4_mdl = st->hmfs[head_hmf_id].mp4_mdl;
    if (n64_mp4_mdl < 0 || n64_mp4_mdl >= HU3D_MODEL_MAX) {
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
        m232_head_dir_used = 1;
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

    if (!m232_replace_n64_head_mesh(n64_mp4_mdl, head_mdl)) {
        if (head_mot >= 0) {
            Hu3DMotionKill(head_mot);
        }
        Hu3DModelKill(head_mdl);
        return;
    }

    m232_n64_head_mdl[player_idx] = n64_mp4_mdl;
    m232_mp4_head_mdl[player_idx] = head_mdl;
    m232_mp4_head_mot[player_idx] = head_mot;

    if (m232_heads_loaded >= 4 && m232_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m232_head_dir_used = 0;
    }
}

static void m232_cleanup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m232_n64_head_mdl[i] >= 0) {
            Hu3DModelHookReset(m232_n64_head_mdl[i]);
            m232_n64_head_mdl[i] = -1;
        }
        if (m232_mp4_head_mdl[i] >= 0) {
            Hu3DModelKill(m232_mp4_head_mdl[i]);
            m232_mp4_head_mdl[i] = -1;
        }
        if (m232_mp4_head_mot[i] >= 0) {
            Hu3DMotionKill(m232_mp4_head_mot[i]);
            m232_mp4_head_mot[i] = -1;
        }
    }
    if (m232_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m232_head_dir_used = 0;
    }
}

static const N64OvlDesc m232_desc = {
    N64_GAME_MP2,
    32,
    232,
    DATADIR_M232,
    m232_data_nums,
    M232_DATA_COUNT,
    0x80102800U,
    0x8010B550U,
    0x8010B550U,
    0x8010B7B0U,
    0x8010B7B0U,
    0x8010DBD0U,
    0x80102800U,
    m232_data_img,
    608U,
    m232_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m232_n64_head_mdl[i] = -1;
        m232_mp4_head_mdl[i] = -1;
        m232_mp4_head_mot[i] = -1;
    }
    m232_head_dir_used = 0;
    m232_heads_loaded = 0;
    N64DataSetup(m232_desc.data_dir, m232_desc.data_nums, m232_desc.data_count);
    if (N64RecompInit(&m232_mem, &m232_cpu, &m232_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m232_desc.game, m232_desc.ovl_id, N64_ABI_KIND_2V2, m232_desc.entry_addr);
    m232_cleanup();
}
