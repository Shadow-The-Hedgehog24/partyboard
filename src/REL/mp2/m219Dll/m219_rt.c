/* N64 overlay runtime glue for MP2 ovl 19 (m219: Look Away) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m219_files.inc"

extern int m219_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m219_data_img[688];

static N64RecompCtx m219_mem;
static N64CpuCtx m219_cpu;
static s32 m219_head_dir_used;
static s32 m219_heads_loaded;

void m219_replace_player_head(s32 player_idx, s16 head_hmf_id)
{
    N64AbiState *st;
    s16 old_mdl;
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
    m219_heads_loaded++;
    st = N64AbiStateGet();
    if (st == NULL || head_hmf_id < 0 || head_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    if (!st->hmfs[head_hmf_id].used) {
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
        m219_head_dir_used = 1;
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

    old_mdl = st->hmfs[head_hmf_id].mp4_mdl;
    if (old_mdl >= 0 && old_mdl < HU3D_MODEL_MAX) {
        Hu3DModelKill(old_mdl);
    }
    st->hmfs[head_hmf_id].mp4_mdl = head_mdl;
    st->hmfs[head_hmf_id].embed_mot = head_mot;
    st->hmfs[head_hmf_id].cur_mot = head_mot;

    if (m219_heads_loaded >= 4 && m219_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m219_head_dir_used = 0;
    }
}

static const N64OvlDesc m219_desc = {
    N64_GAME_MP2,
    19,
    219,
    DATADIR_M219,
    m219_data_nums,
    M219_DATA_COUNT,
    0x80102800U,
    0x801066F0U,
    0x801066F0U,
    0x801069A0U,
    0x801069A0U,
    0x80107AF0U,
    0x80102800U,
    m219_data_img,
    688U,
    m219_dispatch
};

void ObjectSetup(void)
{
    m219_head_dir_used = 0;
    m219_heads_loaded = 0;
    N64DataSetup(m219_desc.data_dir, m219_desc.data_nums, m219_desc.data_count);
    if (N64RecompInit(&m219_mem, &m219_cpu, &m219_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m219_desc.game, m219_desc.ovl_id, N64_ABI_KIND_1V3, m219_desc.entry_addr);
    if (m219_head_dir_used) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        m219_head_dir_used = 0;
    }
}
