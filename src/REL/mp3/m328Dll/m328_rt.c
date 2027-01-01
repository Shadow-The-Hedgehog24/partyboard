/* N64 overlay runtime glue for MP3 ovl 28 (m328: Parasol Plummet) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m328_files.inc"

extern int m328_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m328_data_img[688];

static N64RecompCtx m328_mem;
static N64CpuCtx m328_cpu;

static s16 m328_icon_grp[4] = { -1, -1, -1, -1 };
static s16 m328_icon_espr[4] = { -1, -1, -1, -1 };
static s32 m328_board_dir_open;

static s16 m328_hmf_to_mp4_mdl(s16 hmf_id)
{
    N64AbiState *st;

    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return -1;
    }
    if (!st->hmfs[hmf_id].used) {
        return -1;
    }
    return st->hmfs[hmf_id].mp4_mdl;
}

static s16 m328_resolve_mp4_mot(s16 mot_handle)
{
    N64AbiState *st;
    s32 idx;

    st = N64AbiStateGet();
    if (st == NULL) {
        return -1;
    }
    if (mot_handle >= N64_ABI_HMF_MAX && mot_handle < (N64_ABI_HMF_MAX + st->mot_count)) {
        idx = (s32)mot_handle - N64_ABI_HMF_MAX;
        return st->mot_ids[idx];
    }
    if (mot_handle >= 0 && mot_handle < st->mot_count) {
        return st->mot_ids[mot_handle];
    }
    return -1;
}

/* Fix #1: Cloud model 0x000A011A (mp3_10_282) uses a soft-alpha RGB5A3 puff
 * texture on mat[0] (objects o17..o11, ordered front-to-back) with pass = 0.
 * In opaque pass, Z-write stays ON so the front puff's semi-transparent ring
 * blends sky and punches Z-buffer cutouts through the 6 back puffs around the
 * cloud's face (mat[1], o10). Mark mat[0] XLU (pass = 1, Z-write OFF) with
 * HU3D_CONST_NEAR so all 7 puffs sort back-to-front behind the face (o10). */
void m328_fix_cloud(s16 hmf_id)
{
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 i;

    mp4_mdl = m328_hmf_to_mp4_mdl(hmf_id);
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1) {
        return;
    }
    if (hsf->material != NULL && hsf->materialNum >= 2) {
        hsf->material[0].pass = (u16)((hsf->material[0].pass & 0xF0U) | 1U);
        hsf->material[1].pass = (u16)((hsf->material[1].pass & 0xF0U) | 1U);
    }
    if (hsf->object != NULL && hsf->vertex != NULL && hsf->vertexNum >= 8) {
        for (i = 0; i < hsf->objectNum; i++) {
            HSFOBJECT *obj;
            HSFCONSTDATA *cd;

            obj = &hsf->object[i];
            cd = (HSFCONSTDATA *)obj->constData;
            if (obj->type != HSF_OBJ_MESH || cd == NULL) {
                continue;
            }
            if (obj->mesh.vertex == &hsf->vertex[7]) {
                /* Cloud face (mp3_10_282_o10): draw strictly after all puffs */
                cd->attr |= HU3D_CONST_XLU;
                cd->attr &= ~HU3D_CONST_NEAR;
            } else {
                /* Cloud puffs (o17..o11): XLU back-to-front behind face */
                cd->attr |= (HU3D_CONST_XLU | HU3D_CONST_NEAR);
            }
        }
    }
}

/* Fix #2: Standalone MTNX files 0x003D0000 (open parasol) and 0x003D0001
 * (close parasol) are loaded via Hu3DMotionCreate (object count == 0), so
 * LoadHSF leaves track->target as the raw string-table offset 0x0004
 * ("mp3_61_6_o1"). On 0x003D0006 (5 objects), target 4 hit obj[4] (the stick)
 * instead of obj[2] ("mp3_61_6_o1", the canopy scale bone). Remap 4 -> 2. */
void m328_fix_parasol_mot(s16 mot_handle)
{
    s16 mp4_mot;
    HSFDATA *mot_hsf;
    HSFMOTION *mot;
    s32 i;

    mp4_mot = m328_resolve_mp4_mot(mot_handle);
    if (mp4_mot < 0 || mp4_mot >= HU3D_MOTION_MAX) {
        return;
    }
    mot_hsf = Hu3DMotion[mp4_mot].hsf;
    if (mot_hsf == NULL || mot_hsf->motion == NULL || mot_hsf->motion->track == NULL) {
        return;
    }
    mot = mot_hsf->motion;
    for (i = 0; i < mot->numTracks; i++) {
        if (mot->track[i].type == HSF_TRACK_TRANSFORM &&
            (mot->track[i].target == 4U || mot->track[i].target == 0xFFFFU)) {
            mot->track[i].target = 2U;
        }
    }
}

/* Same standalone MTNX string-offset target fix for Fly Guy motions
 * 0x000A0118 and 0x000A0119 targeting 0x000A0117 (mp3_10_279). */
void m328_fix_flyguy_mot(s16 mot_handle)
{
    static const u16 raw_ofs[8] = { 4U, 18U, 32U, 46U, 60U, 75U, 89U, 103U };
    static const u16 obj_idx[8] = { 1U,  2U,  4U,  6U,  7U, 10U, 12U,  13U };
    s16 mp4_mot;
    HSFDATA *mot_hsf;
    HSFMOTION *mot;
    s32 i;
    s32 k;

    mp4_mot = m328_resolve_mp4_mot(mot_handle);
    if (mp4_mot < 0 || mp4_mot >= HU3D_MOTION_MAX) {
        return;
    }
    mot_hsf = Hu3DMotion[mp4_mot].hsf;
    if (mot_hsf == NULL || mot_hsf->motion == NULL || mot_hsf->motion->track == NULL) {
        return;
    }
    mot = mot_hsf->motion;
    {
        s32 needs_remap = 0;
        for (i = 0; i < mot->numTracks; i++) {
            if (mot->track[i].type == HSF_TRACK_TRANSFORM && mot->track[i].target >= 18U &&
                mot->track[i].target != 0xFFFFU) {
                needs_remap = 1;
                break;
            }
        }
        if (!needs_remap) {
            return;
        }
    }
    for (i = 0; i < mot->numTracks; i++) {
        if (mot->track[i].type != HSF_TRACK_TRANSFORM) {
            continue;
        }
        for (k = 0; k < 8; k++) {
            if (mot->track[i].target == raw_ofs[k]) {
                mot->track[i].target = obj_idx[k];
                break;
            }
        }
    }
}

/* Fix #3: Play the winning player's native MP4/guest/custom cheer voice
 * (0x124) during the end cloud celebration instead of broken 0x80045ED0
 * ((char_dir << 16) | 0x2F), which N64Abi_VoicePlay truncated to N64FXPlay(0x2F). */
void m328_play_win_voice(N64CpuCtx *ctx)
{
    s32 player_idx;
    s16 chr;

    player_idx = (s32)n64_rd32(ctx, ctx->r[16] + 0x24U);
    if (player_idx >= 0 && player_idx < 4) {
        chr = GWPlayerCfg[player_idx].character;
        if (chr >= 0 && chr < CHARNO_MAX) {
            CharFXPlay(chr, 0x124);
        }
    }
    ctx->r[2] = 0U;
}

/* Fix #4: Replace the default N64 character icon esprite next to each
 * player's coin counter with the active MP4 character face icon
 * (DATADIR_BOARD | (0x2E + chr)), which is automatically redirected by
 * CharGuestArtSync for all heroes, N64 skins, guests, and custom characters. */
void m328_replace_hud_icon(s32 player_idx, s16 espr_slot)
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
    m328_board_dir_open = 1;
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
                    /* 64x64 face icon scaled to ~34.6x34.6 GC px to match the
                     * original 20x20 N64 icon (36x40) with clean coin spacing. */
                    HuSprScaleSet(grp, 0, 0.54f, 0.54f);
                    if (st->esprs[espr_slot].mp4_spr_grp >= 0) {
                        HuSprGrpKill(st->esprs[espr_slot].mp4_spr_grp);
                    }
                    st->esprs[espr_slot].mp4_spr_grp = grp;
                    m328_icon_grp[player_idx] = grp;
                    m328_icon_espr[player_idx] = espr_slot;
                } else {
                    HuSprGrpKill(grp);
                }
            }
        }
    }

    if (player_idx == 3 && m328_board_dir_open) {
        HuDataDirClose(DATADIR_BOARD);
        m328_board_dir_open = 0;
    }
}

void m328_hud_cleanup(void)
{
    N64AbiState *st;
    s32 i;

    st = N64AbiStateGet();
    for (i = 0; i < 4; i++) {
        if (m328_icon_grp[i] >= 0) {
            HuSprGrpKill(m328_icon_grp[i]);
            m328_icon_grp[i] = -1;
        }
        if (st != NULL && m328_icon_espr[i] >= 0 && m328_icon_espr[i] < st->espr_cnt) {
            st->esprs[m328_icon_espr[i]].mp4_spr_grp = -1;
        }
        m328_icon_espr[i] = -1;
    }
    if (m328_board_dir_open) {
        HuDataDirClose(DATADIR_BOARD);
        m328_board_dir_open = 0;
    }
}

static const N64OvlDesc m328_desc = {
    N64_GAME_MP3,
    28,
    328,
    DATADIR_M328,
    m328_data_nums,
    M328_DATA_COUNT,
    0x801059A0U,
    0x8010A8A0U,
    0x8010A8A0U,
    0x8010AB50U,
    0x8010AB50U,
    0x8010AD10U,
    0x801059A0U,
    m328_data_img,
    688U,
    m328_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m328_icon_grp[i] = -1;
        m328_icon_espr[i] = -1;
    }
    m328_board_dir_open = 0;

    N64DataSetup(m328_desc.data_dir, m328_desc.data_nums, m328_desc.data_count);
    if (N64RecompInit(&m328_mem, &m328_cpu, &m328_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m328_desc.game, m328_desc.ovl_id, N64_ABI_KIND_4P, m328_desc.entry_addr);
}
