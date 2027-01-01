/* Auto-generated N64 overlay runtime glue for MP2 ovl 60 (m260: Deep Sea Salvage) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "game/sprite.h"
#include "m260_files.inc"

extern int m260_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m260_data_img[1024];

static N64RecompCtx m260_mem;
static N64CpuCtx m260_cpu;

static s16 m260_name_grp[4] = { -1, -1, -1, -1 };
static ANIMDATA *m260_font_anim = NULL;

static const char *const m260_chr_names[8] = {
    "MARIO", "LUIGI", "PEACH", "YOSHI", "WARIO", "DK", "DAISY", "WALUIGI"
};

static void m260_get_upper_name(s16 chr, char *out, s32 max_len)
{
    char *guest = CharGuestNameGet(chr);
    const char *src;
    s32 n = 0;

    if (guest != NULL) {
        src = guest;
    } else if (chr >= 0 && chr < 8) {
        src = m260_chr_names[chr];
    } else {
        src = m260_chr_names[0];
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

/* Fix fish school model 0x004C000C: clear alpha<128 RGB5A3 background pixels (0x3026/0x3046)
 * that N64 RGBA5551 discarded and restore opaque cutout pass so no blue box renders behind fish. */
void m260_fix_fish_model(s16 hmf_id)
{
    N64AbiState *st = N64AbiStateGet();
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 i;
    s32 touched_bmp = 0;

    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1) {
        return;
    }
    if (hsf->material != NULL) {
        for (i = 0; i < hsf->materialNum; i++) {
            hsf->material[i].pass = 0;
            hsf->material[i].flags |= HSF_MATERIAL_DISABLE_ZWRITE;
        }
    }
    if (hsf->bitmap != NULL) {
        for (i = 0; i < hsf->bitmapNum; i++) {
            HSFBITMAP *bmp = &hsf->bitmap[i];
            if (bmp->dataFmt == HSF_BMPFMT_RGB5A3 && bmp->data != NULL &&
                bmp->sizeX > 0 && bmp->sizeY > 0) {
                u16 *px = (u16 *)bmp->data;
                u32 n = (u32)bmp->sizeX * (u32)bmp->sizeY;
                u32 k;
                for (k = 0; k < n; k++) {
                    if ((px[k] & 0x8000U) == 0U && ((px[k] >> 12) & 7U) < 4U) {
                        px[k] = 0U;
                    }
                }
                DCFlushRange(px, n * (u32)sizeof(u16));
                touched_bmp = 1;
            }
        }
    }
    if (touched_bmp) {
        GXInvalidateTexAll();
    }
}

/* Replace the 4 hardcoded N64 player nameplates above the coin counters with actual chosen names. */
void m260_replace_hud_names(N64CpuCtx *ctx)
{
    static const f32 cx[4] = { 60.0f, 260.0f, 60.0f, 260.0f };
    static const f32 cy[4] = { 24.0f, 24.0f, 204.0f, 204.0f };
    N64AbiState *st = N64AbiStateGet();
    s16 n64_grp;
    s32 p;

    if (st == NULL) {
        return;
    }
    n64_grp = (s16)n64_rd16s(ctx, 0x80108EC4U);
    if (m260_font_anim == NULL) {
        void *buf = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_MP3SYS, 0), HU_MEMNUM_OVL, HEAP_MODEL);
        if (buf != NULL) {
            m260_font_anim = HuSprAnimRead(buf);
            if (m260_font_anim != NULL) {
                HuSprAnimLock(m260_font_anim);
            }
        }
    }
    for (p = 0; p < 4; p++) {
        s16 chr;
        char name[20];
        s32 len, i;
        f32 scale, adv, start_x, base_y, width;
        s16 grp;

        if (n64_grp >= 0 && n64_grp < N64_ABI_SPR_GRP_MAX &&
            st->spr_grps[n64_grp].used && st->spr_grps[n64_grp].mp4_grp >= 0) {
            HuSprAttrSet(st->spr_grps[n64_grp].mp4_grp, (s16)p, HUSPR_ATTR_DISPOFF);
        }
        if (m260_name_grp[p] >= 0) {
            HuSprGrpKill(m260_name_grp[p]);
            m260_name_grp[p] = -1;
        }
        if (m260_font_anim == NULL) {
            continue;
        }
        chr = GWPlayerCfg[p].character;
        m260_get_upper_name(chr, name, (s32)sizeof(name));
        len = 0;
        while (name[len] != 0) {
            len++;
        }
        if (len <= 0) {
            continue;
        }
        grp = HuSprGrpCreate((s16)len);
        if (grp < 0) {
            continue;
        }
        scale = (len > 8) ? 0.42f : 0.50f;
        adv = 24.0f * scale;
        width = (f32)(len - 1) * adv;
        start_x = N64_SCR_X(cx[p]) - 0.5f * width;
        if (start_x < 28.0f) {
            start_x = 28.0f;
        }
        if (start_x + width > 548.0f) {
            start_x = 548.0f - width;
        }
        base_y = N64_SCR_Y(cy[p]);
        for (i = 0; i < len; i++) {
            char ch = name[i];
            if (ch >= 'A' && ch <= 'Z') {
                s16 spr = HuSprCreate(m260_font_anim, 8, (s16)(ch - 'A'));
                if (spr >= 0) {
                    HuSprGrpMemberSet(grp, (s16)i, spr);
                    HuSprSpeedSet(grp, (s16)i, 0.0f);
                    HuSprScaleSet(grp, (s16)i, scale, scale);
                    HuSprPosSet(grp, (s16)i, start_x + (f32)i * adv, base_y);
                }
            }
        }
        m260_name_grp[p] = grp;
    }
}

void m260_cleanup(void)
{
    s32 p;

    for (p = 0; p < 4; p++) {
        if (m260_name_grp[p] >= 0) {
            HuSprGrpKill(m260_name_grp[p]);
            m260_name_grp[p] = -1;
        }
    }
    if (m260_font_anim != NULL) {
        HuSprAnimKill(m260_font_anim);
        m260_font_anim = NULL;
    }
}

static const N64OvlDesc m260_desc = {
    N64_GAME_MP2,
    60,
    260,
    DATADIR_M260,
    m260_data_nums,
    M260_DATA_COUNT,
    0x80102800U,
    0x80108420U,
    0x80108420U,
    0x80108820U,
    0x80108820U,
    0x8010AC30U,
    0x80102800U,
    m260_data_img,
    1024U,
    m260_dispatch
};

void ObjectSetup(void)
{
    s32 p;

    for (p = 0; p < 4; p++) {
        m260_name_grp[p] = -1;
    }
    m260_font_anim = NULL;
    N64DataSetup(m260_desc.data_dir, m260_desc.data_nums, m260_desc.data_count);
    if (N64RecompInit(&m260_mem, &m260_cpu, &m260_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m260_desc.game, m260_desc.ovl_id, N64_ABI_KIND_4P, m260_desc.entry_addr);
}
