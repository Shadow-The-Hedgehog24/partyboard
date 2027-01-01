/* N64 overlay runtime glue for MP2 ovl 48 (m248: Slot Car Derby) */
#include "n64mg/n64_abi.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "game/sprite.h"
#include "datadir_enum.h"
#include "m248_files.inc"

extern int m248_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m248_data_img[9328];

static N64RecompCtx m248_mem;
static N64CpuCtx m248_cpu;

static s16 m248_car_mdl[4] = { -1, -1, -1, -1 };
static s16 m248_head_mdl[4] = { -1, -1, -1, -1 };
static s16 m248_head_mot[4] = { -1, -1, -1, -1 };
static s32 m248_head_dir_used;
static s32 m248_heads_loaded;

static ANIMDATA *m248_font_anim;
static s16 m248_name_grp[4] = { -1, -1, -1, -1 };
static s16 m248_eng_vol[4] = { -1, -1, -1, -1 };
static s32 m248_eng_hdl[4] = { -1, -1, -1, -1 };

static const char *const m248_chr_names[8] = {
    "MARIO", "LUIGI", "PEACH", "YOSHI", "WARIO", "DK", "DAISY", "WALUIGI"
};

static s32 m248_strip_car_dummy_quad(s16 car_mp4_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *obj;
    HSFBUFFER *vbuf;
    Vec *verts;
    u32 vi;

    if (car_mp4_mdl < 0 || car_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[car_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 4) {
        return 0;
    }
    obj = &hsf->object[4];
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

static s32 m248_hook_head_to_car(s16 car_mp4_mdl, s16 head_mdl)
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
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 3) {
        return 0;
    }
    hook_obj = &hsf->object[3];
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

void m248_attach_car_head(s32 player_idx, s16 car_hmf_id)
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
    m248_heads_loaded++;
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
        m248_head_dir_used = 1;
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

    if (!m248_strip_car_dummy_quad(car_mp4_mdl)
        || !m248_hook_head_to_car(car_mp4_mdl, head_mdl)) {
        if (head_mot >= 0) {
            Hu3DMotionKill(head_mot);
        }
        Hu3DModelKill(head_mdl);
        return;
    }

    m248_car_mdl[player_idx] = car_mp4_mdl;
    m248_head_mdl[player_idx] = head_mdl;
    m248_head_mot[player_idx] = head_mot;

    if (m248_heads_loaded >= 4 && m248_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m248_head_dir_used = 0;
    }
}

static void m248_get_upper_name(s16 chr, char *out, s32 max_len)
{
    char *guest = CharGuestNameGet(chr);
    const char *src;
    s32 n = 0;

    if (guest != NULL) {
        src = guest;
    } else if (chr >= 0 && chr < 8) {
        src = m248_chr_names[chr];
    } else {
        src = m248_chr_names[0];
    }
    while (*src != 0 && n < max_len - 1) {
        char ch = *src++;
        if (ch >= 'a' && ch <= 'z') {
            ch = (char)(ch - ('a' - 'A'));
        }
        if (ch == 0x10) {
            ch = ' ';
        }
        if ((ch >= 'A' && ch <= 'Z') || ch == ' ') {
            out[n++] = ch;
        }
    }
    out[n] = 0;
}

void m248_replace_corner_name(N64CpuCtx *ctx, s32 player_idx)
{
    static const f32 corner_x[4] = { 30.0f, 290.0f, 30.0f, 290.0f };
    static const f32 corner_y[4] = { 28.0f, 28.0f, 200.0f, 200.0f };
    N64AbiState *st = N64AbiStateGet();
    s16 n64_grp;
    s16 chr;
    char name[20];
    s32 len, i, right_align;
    f32 scale, adv, start_x, base_y;
    s16 grp;

    if (st == NULL || player_idx < 0 || player_idx >= 4) {
        return;
    }
    n64_grp = (s16)n64_rd16s(ctx, 0x801109C0U + (u32)player_idx * 2U);
    if (n64_grp >= 0 && n64_grp < N64_ABI_SPR_GRP_MAX &&
        st->spr_grps[n64_grp].used && st->spr_grps[n64_grp].mp4_grp >= 0) {
        HuSprAttrSet(st->spr_grps[n64_grp].mp4_grp, 0, HUSPR_ATTR_DISPOFF);
    }
    if (m248_name_grp[player_idx] >= 0) {
        HuSprGrpKill(m248_name_grp[player_idx]);
        m248_name_grp[player_idx] = -1;
    }
    if (m248_font_anim == NULL) {
        void *buf = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_MP3SYS, 0), HU_MEMNUM_OVL, HEAP_MODEL);
        if (buf != NULL) {
            m248_font_anim = HuSprAnimRead(buf);
            if (m248_font_anim != NULL) {
                HuSprAnimLock(m248_font_anim);
            }
        }
    }
    if (m248_font_anim == NULL) {
        return;
    }
    chr = GWPlayerCfg[player_idx].character;
    m248_get_upper_name(chr, name, (s32)sizeof(name));
    len = 0;
    while (name[len] != 0) {
        len++;
    }
    if (len <= 0) {
        return;
    }
    grp = HuSprGrpCreate((s16)len);
    if (grp < 0) {
        return;
    }
    scale = (len > 8) ? 0.42f : 0.52f;
    adv = 24.0f * scale;
    right_align = (player_idx & 1) != 0;
    base_y = N64_SCR_Y(corner_y[player_idx]) - 10.0f;
    if (right_align) {
        start_x = N64_SCR_X(corner_x[player_idx]) - (f32)(len - 1) * adv;
    } else {
        start_x = N64_SCR_X(corner_x[player_idx]);
    }
    for (i = 0; i < len; i++) {
        char ch = name[i];
        if (ch >= 'A' && ch <= 'Z') {
            s16 spr = HuSprCreate(m248_font_anim, 8, (s16)(ch - 'A'));
            if (spr >= 0) {
                HuSprGrpMemberSet(grp, (s16)i, spr);
                HuSprSpeedSet(grp, (s16)i, 0.0f);
                HuSprScaleSet(grp, (s16)i, scale, scale);
                HuSprPosSet(grp, (s16)i, start_x + (f32)i * adv, base_y);
            }
        }
    }
    m248_name_grp[player_idx] = grp;
}

void m248_hide_corner_name(s32 player_idx)
{
    if (player_idx < 0 || player_idx >= 4) {
        return;
    }
    if (m248_name_grp[player_idx] >= 0) {
        HuSprGrpKill(m248_name_grp[player_idx]);
        m248_name_grp[player_idx] = -1;
    }
}

void m248_engine_idle_tune(s32 handle, s32 player_idx)
{
    s32 p = player_idx & 3;
    s32 pitch = -1800 + p * 45;

    if (handle < 0) {
        return;
    }
    N64FXPitchSet(handle, pitch);
    HuAudFXVolSet(handle, 28);
    m248_eng_hdl[p] = handle;
    m248_eng_vol[p] = 28;
}

void m248_engine_race_vol_update(s32 handle, s32 player_idx, f32 speed)
{
    s32 p = player_idx & 3;
    s32 vol;

    if (handle < 0) {
        return;
    }
    if (speed <= 0.1f) {
        vol = 32;
    } else if (speed >= 2.5f) {
        vol = 127;
    } else {
        vol = 32 + (s32)(((speed - 0.1f) / 2.4f) * 95.0f);
    }
    if (m248_eng_hdl[p] != handle || m248_eng_vol[p] != vol) {
        HuAudFXVolSet(handle, (s16)vol);
        m248_eng_hdl[p] = handle;
        m248_eng_vol[p] = (s16)vol;
    }
}

void m248_cleanup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m248_car_mdl[i] >= 0) {
            Hu3DModelHookReset(m248_car_mdl[i]);
            m248_car_mdl[i] = -1;
        }
        if (m248_head_mdl[i] >= 0) {
            Hu3DModelKill(m248_head_mdl[i]);
            m248_head_mdl[i] = -1;
        }
        if (m248_head_mot[i] >= 0) {
            Hu3DMotionKill(m248_head_mot[i]);
            m248_head_mot[i] = -1;
        }
        if (m248_name_grp[i] >= 0) {
            HuSprGrpKill(m248_name_grp[i]);
            m248_name_grp[i] = -1;
        }
    }
    if (m248_font_anim != NULL) {
        HuSprAnimKill(m248_font_anim);
        m248_font_anim = NULL;
    }
    if (m248_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m248_head_dir_used = 0;
    }
}

static const N64OvlDesc m248_desc = {
    N64_GAME_MP2,
    48,
    248,
    DATADIR_M248,
    m248_data_nums,
    M248_DATA_COUNT,
    0x80102800U,
    0x8010DDC0U,
    0x8010DDC0U,
    0x80110230U,
    0x80110230U,
    0x801109E0U,
    0x80102800U,
    m248_data_img,
    9328U,
    m248_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m248_car_mdl[i] = -1;
        m248_head_mdl[i] = -1;
        m248_head_mot[i] = -1;
        m248_name_grp[i] = -1;
        m248_eng_vol[i] = -1;
        m248_eng_hdl[i] = -1;
    }
    m248_font_anim = NULL;
    m248_head_dir_used = 0;
    m248_heads_loaded = 0;
    N64DataSetup(m248_desc.data_dir, m248_desc.data_nums, m248_desc.data_count);
    if (N64RecompInit(&m248_mem, &m248_cpu, &m248_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m248_desc.game, m248_desc.ovl_id, N64_ABI_KIND_4P, m248_desc.entry_addr);
}
