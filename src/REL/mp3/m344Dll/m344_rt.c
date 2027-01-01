/* N64 overlay runtime glue for MP3 ovl 44 (m344: Rockin' Raceway) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m344_files.inc"

extern int m344_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m344_data_img[3040];
extern float N64CharBaseScaleGet(s32 chr);

static N64RecompCtx m344_mem;
static N64CpuCtx m344_cpu;

u32 m344_scoreboard_frame(s32 player_idx, u32 orig_frame)
{
    s16 chr;
    s16 g;

    if (player_idx < 0 || player_idx >= 4) {
        return orig_frame;
    }
    chr = GWPlayerCfg[player_idx].character;
    if (chr < 0 || chr >= CHARNO_MAX) {
        return orig_frame;
    }
    if (CharGuestIsShadow(chr)) {
        return 17U;
    }
    if (CharGuestIsLancelot(chr)) {
        return 16U;
    }
    if (CharGuestIsPangoro(chr)) {
        return 18U;
    }
    g = CharGuestGet(chr);
    if (g == CHAR_GUEST_DRYBONES && CharSkinGet(chr) > 0) {
        return 19U;
    }
    if (g >= 0 && g < 7) {
        return 9U + (u32)g;
    }
    return orig_frame;
}

static s16 m344_horse_mdl[4];
static s16 m344_rider_mdl[4];
static s16 m344_rider_mot[4];
static s32 m344_board_dir_open;
static s32 m344_icons_loaded;

/* Collapse baked N64 rider sub-objects (obj[7..14] on 0x004D0001) inside the
 * opaque wooden horse body so only the horse renders and the picked character
 * can be mounted on the saddle cleanly. */
void m344_strip_horse_rider(s16 horse_hmf_id)
{
    N64AbiState *st;
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 oi;

    st = N64AbiStateGet();
    if (st == NULL || horse_hmf_id < 0 || horse_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    mp4_mdl = st->hmfs[horse_hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return;
    }
    for (oi = 7; oi <= 14 && oi < hsf->objectNum; oi++) {
        HSFOBJECT *obj = &hsf->object[oi];
        HSFBUFFER *vbuf;
        Vec *verts;
        s32 vi;

        if (obj->type != HSF_OBJ_MESH) {
            continue;
        }
        vbuf = obj->mesh.vertex;
        if (vbuf == NULL || vbuf->data == NULL || vbuf->count <= 0) {
            continue;
        }
        verts = (Vec *)vbuf->data;
        for (vi = 0; vi < vbuf->count; vi++) {
            verts[vi].x = 0.0f;
            verts[vi].y = 40.0f;
            verts[vi].z = 0.0f;
        }
        DCFlushRange(verts, (u32)vbuf->count * sizeof(Vec));
    }
}

static s32 m344_hook_to_horse(s16 horse_mp4_mdl, s16 rider_mdl)
{
    HSFDATA *hsf;
    HSFOBJECT *hook_obj;
    HSFCONSTDATA *const_data;
    u32 alloc_no;
    s32 oi;

    if (horse_mp4_mdl < 0 || horse_mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    if (rider_mdl < 0 || rider_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[horse_mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return 0;
    }
    hook_obj = hsf->root;
    if (hook_obj == NULL
        || (hook_obj->type != HSF_OBJ_NULL1 && hook_obj->type != HSF_OBJ_NULL2
            && hook_obj->type != HSF_OBJ_NULL3 && hook_obj->type != HSF_OBJ_JOINT)) {
        hook_obj = NULL;
        for (oi = 0; oi < hsf->objectNum; oi++) {
            HSFOBJECT *cand = &hsf->object[oi];
            if (cand->type == HSF_OBJ_NULL1 || cand->type == HSF_OBJ_NULL2
                || cand->type == HSF_OBJ_NULL3 || cand->type == HSF_OBJ_JOINT) {
                hook_obj = cand;
                break;
            }
        }
    }
    if (hook_obj == NULL) {
        return 0;
    }
    const_data = (HSFCONSTDATA *)hook_obj->constData;
    if (const_data == NULL) {
        alloc_no = (Hu3DData[horse_mp4_mdl].linkMdlId != -1)
            ? Hu3DData[horse_mp4_mdl].mallocNoLink
            : Hu3DData[horse_mp4_mdl].mallocNo;
        const_data = (HSFCONSTDATA *)HuMemDirectMallocNum(HEAP_MODEL, (s32)sizeof(HSFCONSTDATA), alloc_no);
        if (const_data == NULL) {
            return 0;
        }
        memset(const_data, 0, sizeof(HSFCONSTDATA));
        const_data->hookMdlId = -1;
        const_data->hiliteMap = NULL;
        hook_obj->constData = const_data;
    }
    const_data->hookMdlId = rider_mdl;
    if (hook_obj->type == HSF_OBJ_MESH) {
        const_data->attr |= 0x10000000U;
    }
    Hu3DData[rider_mdl].attr |= HU3D_ATTR_HOOK;
    return 1;
}

void m344_attach_horse_rider(s32 player_idx, s16 horse_hmf_id)
{
    N64AbiState *st;
    s16 horse_mp4_mdl;
    s16 chr;
    s16 rider_mdl;
    s16 rider_mot;
    f32 bs;

    m344_strip_horse_rider(horse_hmf_id);
    if (player_idx < 0 || player_idx >= 4) {
        return;
    }
    st = N64AbiStateGet();
    if (st == NULL || horse_hmf_id < 0 || horse_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    horse_mp4_mdl = st->hmfs[horse_hmf_id].mp4_mdl;
    if (horse_mp4_mdl < 0 || horse_mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    chr = GWPlayerCfg[player_idx].character;
    if (chr < 0 || chr >= CHARNO_MAX) {
        return;
    }

    rider_mdl = N64ChrModelCreate(chr);
    if (rider_mdl < 0) {
        return;
    }
    rider_mot = N64ChrMotionCreate(chr, 0x00);
    if (rider_mot >= 0) {
        CharMotionSet(chr, rider_mot);
        CharMotionTimeSet(chr, 0.0f);
        Hu3DModelAttrSet(rider_mdl, HU3D_MOTATTR_LOOP);
    }
    bs = N64CharBaseScaleGet(chr) * 0.68f;
    Hu3DModelPosSet(rider_mdl, 0.0f, 38.0f, -6.0f);
    Hu3DModelRotSet(rider_mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(rider_mdl, bs, bs, bs);
    if (m344_hook_to_horse(horse_mp4_mdl, rider_mdl)) {
        m344_horse_mdl[player_idx] = horse_mp4_mdl;
        m344_rider_mdl[player_idx] = rider_mdl;
        m344_rider_mot[player_idx] = rider_mot;
    }
}

/* Replace member 0 of the carrot meter sprite group (default N64 portrait) with
 * the player's actual picked MP4/guest/N64-skin portrait from DATADIR_BOARD. */
void m344_replace_meter_icon(N64CpuCtx *ctx, s32 player_idx, s32 lane_idx)
{
    N64AbiState *st;
    s16 n64_grp;
    s16 mp4_grp;
    s16 chr;
    s32 icon_num;
    void *raw;
    ANIMDATA *anim;
    s16 spr;
    f32 px;
    f32 py;

    if (player_idx < 0 || player_idx >= 4 || lane_idx < 0 || lane_idx >= 4) {
        return;
    }
    st = N64AbiStateGet();
    if (st == NULL) {
        return;
    }
    n64_grp = (s16)n64_rd16s(ctx, 0x80111B6CU + (u32)lane_idx * 2U);
    if (n64_grp < 0 || n64_grp >= N64_ABI_SPR_GRP_MAX || !st->spr_grps[n64_grp].used) {
        return;
    }
    mp4_grp = st->spr_grps[n64_grp].mp4_grp;
    if (mp4_grp < 0) {
        return;
    }
    chr = GWPlayerCfg[player_idx].character;
    if (chr < 0 || chr >= CHARNO_MAX) {
        return;
    }

    (void)CharGuestHeadDataNum(chr);
    icon_num = DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (s32)chr);
    m344_board_dir_open = 1;
    raw = HuDataSelHeapReadNum(icon_num, HU_MEMNUM_OVL, HEAP_MODEL);
    if (raw != NULL) {
        anim = HuSprAnimRead(raw);
        if (anim != NULL) {
            px = st->spr_grps[n64_grp].member_x[0];
            py = st->spr_grps[n64_grp].member_y[0];
            HuSprGrpMemberKill(mp4_grp, 0);
            st->spr_grps[n64_grp].member_spr[0] = -1;
            spr = HuSprCreate(anim, 0, 0);
            if (spr >= 0) {
                HuSprGrpMemberSet(mp4_grp, 0, spr);
                st->spr_grps[n64_grp].member_spr[0] = spr;
                HuSprPosSet(mp4_grp, 0, N64_SCR_X(px), N64_SCR_Y(py));
                HuSprDrawNoSet(mp4_grp, 0, 0);
                HuSprBankSet(mp4_grp, 0, 0);
                HuSprSpeedSet(mp4_grp, 0, 0.0f);
                HuSprScaleSet(mp4_grp, 0, 0.56f, 0.56f);
                HuSprAttrReset(mp4_grp, 0, HUSPR_ATTR_DISPOFF);
            }
        }
    }
    m344_icons_loaded++;
    if (m344_icons_loaded >= 4 && m344_board_dir_open) {
        HuDataDirClose(DATADIR_BOARD);
        m344_board_dir_open = 0;
    }
}

static const N64OvlDesc m344_desc = {
    N64_GAME_MP3,
    44,
    344,
    DATADIR_M344,
    m344_data_nums,
    M344_DATA_COUNT,
    0x801059A0U,
    0x80110EE0U,
    0x80110EE0U,
    0x80111AC0U,
    0x80111AC0U,
    0x80111C60U,
    0x801059A0U,
    m344_data_img,
    3040U,
    m344_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m344_horse_mdl[i] = -1;
        m344_rider_mdl[i] = -1;
        m344_rider_mot[i] = -1;
    }
    m344_board_dir_open = 0;
    m344_icons_loaded = 0;

    N64DataSetup(m344_desc.data_dir, m344_desc.data_nums, m344_desc.data_count);
    if (N64RecompInit(&m344_mem, &m344_cpu, &m344_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m344_desc.game, m344_desc.ovl_id, N64_ABI_KIND_4P, m344_desc.entry_addr);
    for (i = 0; i < 4; i++) {
        if (m344_horse_mdl[i] >= 0) {
            Hu3DModelHookReset(m344_horse_mdl[i]);
            m344_horse_mdl[i] = -1;
        }
    }
    if (m344_board_dir_open) {
        HuDataDirClose(DATADIR_BOARD);
        m344_board_dir_open = 0;
    }
}
