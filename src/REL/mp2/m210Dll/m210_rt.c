/* N64 overlay runtime glue for MP2 ovl 10 (m210: Rakin' 'em In) */
#include "n64mg/n64_abi.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/sprite.h"
#include "datadir_enum.h"
#include "m210_files.inc"

extern int m210_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m210_data_img[992];

static N64RecompCtx m210_mem;
static N64CpuCtx m210_cpu;

static ANIMDATA *m210_font_anim;
static s16 m210_name_grp[4] = { -1, -1, -1, -1 };

static const char *const m210_chr_names[8] = {
    "MARIO", "LUIGI", "PEACH", "YOSHI", "WARIO", "DK", "DAISY", "WALUIGI"
};

static void m210_get_upper_name(s16 chr, char *out, s32 max_len)
{
    char *guest = CharGuestNameGet(chr);
    const char *src;
    s32 n = 0;

    if (guest != NULL) {
        src = guest;
    } else if (chr >= 0 && chr < 8) {
        src = m210_chr_names[chr];
    } else {
        src = m210_chr_names[0];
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

void m210_replace_score_name(N64CpuCtx *ctx, s32 player_idx)
{
    N64AbiState *st = N64AbiStateGet();
    s16 n64_grp;
    s16 chr;
    char name[20];
    s32 len, i;
    f32 scale, adv, start_x, base_y;
    f32 n64_x, n64_y;
    s16 grp;

    if (st == NULL || player_idx < 0 || player_idx >= 4) {
        return;
    }
    n64_grp = (s16)n64_rd16s(ctx, 0x80107AC4U);
    if (n64_grp >= 0 && n64_grp < N64_ABI_SPR_GRP_MAX &&
        st->spr_grps[n64_grp].used && st->spr_grps[n64_grp].mp4_grp >= 0) {
        HuSprAttrSet(st->spr_grps[n64_grp].mp4_grp, (s16)player_idx, HUSPR_ATTR_DISPOFF);
    }
    if (m210_name_grp[player_idx] >= 0) {
        HuSprGrpKill(m210_name_grp[player_idx]);
        m210_name_grp[player_idx] = -1;
    }
    if (m210_font_anim == NULL) {
        void *buf = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_MP3SYS, 0), HU_MEMNUM_OVL, HEAP_MODEL);
        if (buf != NULL) {
            m210_font_anim = HuSprAnimRead(buf);
            if (m210_font_anim != NULL) {
                HuSprAnimLock(m210_font_anim);
            }
        }
    }
    if (m210_font_anim == NULL) {
        return;
    }
    chr = GWPlayerCfg[player_idx].character;
    m210_get_upper_name(chr, name, (s32)sizeof(name));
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
    n64_x = (f32)n64_rd16u(ctx, 0x80106F1CU + (u32)player_idx * 4U);
    n64_y = (f32)n64_rd16u(ctx, 0x80106F1EU + (u32)player_idx * 4U);
    scale = (len > 8) ? 0.40f : 0.48f;
    adv = 24.0f * scale;
    start_x = N64_SCR_X(n64_x) - (f32)(len - 1) * adv * 0.5f;
    base_y = N64_SCR_Y(n64_y);
    for (i = 0; i < len; i++) {
        char ch = name[i];
        if (ch >= 'A' && ch <= 'Z') {
            s16 spr = HuSprCreate(m210_font_anim, 8, (s16)(ch - 'A'));
            if (spr >= 0) {
                HuSprGrpMemberSet(grp, (s16)i, spr);
                HuSprSpeedSet(grp, (s16)i, 0.0f);
                HuSprScaleSet(grp, (s16)i, scale, scale);
                HuSprPosSet(grp, (s16)i, start_x + (f32)i * adv, base_y);
            }
        }
    }
    m210_name_grp[player_idx] = grp;
}

void m210_fix_mushroom_cull(s16 hmf_id)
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

static void m210_cleanup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m210_name_grp[i] >= 0) {
            HuSprGrpKill(m210_name_grp[i]);
            m210_name_grp[i] = -1;
        }
    }
    if (m210_font_anim != NULL) {
        HuSprAnimKill(m210_font_anim);
        m210_font_anim = NULL;
    }
}

static const N64OvlDesc m210_desc = {
    N64_GAME_MP2,
    10,
    210,
    DATADIR_M210,
    m210_data_nums,
    M210_DATA_COUNT,
    0x80102800U,
    0x80106CC0U,
    0x80106CC0U,
    0x801070A0U,
    0x801070A0U,
    0x80108070U,
    0x80102800U,
    m210_data_img,
    992U,
    m210_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m210_name_grp[i] = -1;
    }
    m210_font_anim = NULL;
    N64DataSetup(m210_desc.data_dir, m210_desc.data_nums, m210_desc.data_count);
    if (N64RecompInit(&m210_mem, &m210_cpu, &m210_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m210_desc.game, m210_desc.ovl_id, N64_ABI_KIND_BATTLE, m210_desc.entry_addr);
    m210_cleanup();
}
