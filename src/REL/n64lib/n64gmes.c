/* Unified N64 game messages HUD (START, FINISH, WINNER 1-4, DRAW, CLEAR, MISS, TIMER).
 * Supports MP1, MP2, and MP3 visual styles via data/mp3sys.bin sprites with safe
 * fallback when mp3sys.bin is absent. */
#include "n64mg/n64lib.h"
#include "stdarg.h"
#include "game/sprite.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/memory.h"
#include "game/minigame_seq.h"

#define N64_GMES_MAX    8
#define N64_GMES_STRMAX 18
#define N64_GMES_TXTMAX 5
#define N64_SX          1.8f
#define N64_SY          2.0f
#define N64_FONT_ADV    22
#define N64_FONT_SPACE  11

typedef struct {
    s16 grp;
    s16 n;
    s16 spr[N64_GMES_STRMAX];
    float x[N64_GMES_STRMAX];
} N64GMesText;

typedef struct {
    u8 mesNo;
    u8 stat;
    u8 alpha;
    s16 time;
    s16 len;
    s16 state;
    s16 a;
    s16 c;
    s16 e;
    s16 w[4]; /* winner character IDs */
    float f10, f14;
    float x, y;
    float sx, sy;
    float rot;
    s16 txtNum;
    N64GMesText txt[N64_GMES_TXTMAX];
} N64GMes;

static N64GMes n64MesData[N64_GMES_MAX];
s32 N64GMesWinnerY = 180;
static s32 n64MesStyle = N64_GAME_MP3;
static ANIMDATA *n64MesFont;
static ANIMDATA *n64MesDraw;
static ANIMDATA *n64MesDigit;
static s8 n64MesSysPresent; /* 0 unknown, 1 present, 2 missing */
static s8 n64MesTimerId = -1;

static const char *const n64ChrName[] = {
    " MARIO ", " LUIGI ", " PEACH ", " YOSHI ", " WARIO ", "  DK  ", " WALUIGI ", " DAISY ", "  ALL "
};

static char n64MesNameBuf[N64_GMES_TXTMAX][N64_GMES_STRMAX + 1];

static const char *N64GMesName(s32 chr, s32 slot)
{
    char *guest = CharGuestNameGet((s16)chr);
    char *out = n64MesNameBuf[slot % N64_GMES_TXTMAX];
    s32 n = 0;

    if (guest == NULL) {
        switch (chr) {
        case 6: return n64ChrName[7]; /* Daisy */
        case 7: return n64ChrName[6]; /* Waluigi */
        default:
            if (chr >= 0 && chr < 6) {
                return n64ChrName[chr];
            }
            return n64ChrName[0];
        }
    }
    out[n++] = ' ';
    for (; *guest != 0 && n < N64_GMES_STRMAX - 1; guest++) {
        char ch = *guest;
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
    out[n++] = ' ';
    out[n] = 0;
    return out;
}

static s32 N64StrLen(const char *s)
{
    s32 n = 0;

    while (s[n] != 0) {
        n++;
    }
    return n;
}

static ANIMDATA *N64GMesAnim(s32 file)
{
    ANIMDATA **slot = (file == 0) ? &n64MesFont : (file == 1) ? &n64MesDraw : &n64MesDigit;

    if (n64MesSysPresent == 0) {
        n64MesSysPresent = (DVDConvertPathToEntrynum("data/mp3sys.bin") >= 0) ? 1 : 2;
    }
    if (n64MesSysPresent != 1) {
        return NULL;
    }
    if (*slot == NULL) {
        void *buf = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_MP3SYS, file), HU_MEMNUM_OVL, HEAP_MODEL);
        if (buf != NULL) {
            *slot = HuSprAnimRead(buf);
            if (*slot != NULL) {
                HuSprAnimLock(*slot);
            }
        }
    }
    return *slot;
}

static s32 N64GlyphBank(char ch)
{
    u8 c = (u8)ch;

    if (c >= 'A' && c <= 'Z') {
        return c - 'A';
    }
    if (c == 0xC2 || c == 0xC4 || c == '!') {
        return 26;
    }
    return -1;
}

static s16 N64GMesTextCreate(N64GMes *gm, const char *str, float advScale)
{
    N64GMesText *t;
    s32 width = 0, k, n;
    float x;
    ANIMDATA *font = N64GMesAnim(0);

    if (gm->txtNum >= N64_GMES_TXTMAX) {
        return HUSPR_GRP_NONE;
    }
    t = &gm->txt[gm->txtNum];
    t->grp = HUSPR_GRP_NONE;
    t->n = 0;
    if (font == NULL) {
        gm->txtNum++;
        return HUSPR_GRP_NONE;
    }
    n = N64StrLen(str);
    if (n > N64_GMES_STRMAX) {
        n = N64_GMES_STRMAX;
    }
    for (k = 0; k < n; k++) {
        u8 c = (u8)str[k];
        if (c >= 'a' && c <= 'z') {
            width += 10;
        } else if (c == 0x10 || c == 0x20) {
            width += N64_FONT_SPACE;
        } else {
            width += N64_FONT_ADV;
        }
    }
    x = -(width / 2) + (N64_FONT_ADV * advScale) / 2.0f;
    x = (float)(s32)x;
    t->grp = HuSprGrpCreate((s16)n);
    t->n = (s16)n;
    for (k = 0; k < n; k++) {
        u8 c = (u8)str[k];
        s32 bank = N64GlyphBank(str[k]);
        t->x[k] = x;
        t->spr[k] = HUSPR_NONE;
        if (bank >= 0) {
            s16 spr = HuSprCreate(font, 5, (s16)bank);
            t->spr[k] = spr;
            HuSprGrpMemberSet(t->grp, (s16)k, spr);
            HuSprPosSet(t->grp, (s16)k, x * N64_SX, 0.0f);
            HuSprScaleSet(t->grp, (s16)k, N64_SX, N64_SY);
            HuSprAttrSet(t->grp, (s16)k, HUSPR_ATTR_LINEAR);
        }
        if (c == 0x10 || c == 0x20) {
            x = (float)((s32)x + N64_FONT_SPACE);
        } else {
            x = (float)(s32)((s32)x + N64_FONT_ADV * advScale);
        }
    }
    HuSprGrpDrawNoSet(t->grp, 0);
    gm->txtNum++;
    return t->grp;
}

static void N64TxtPos(N64GMes *gm, s32 i, float x, float y)
{
    if (i < gm->txtNum && gm->txt[i].grp != HUSPR_GRP_NONE) {
        HuSprGrpPosSet(gm->txt[i].grp, (s32)x * N64_SX, (s32)y * N64_SY);
    }
}

static void N64TxtScale(N64GMes *gm, s32 i, float sx, float sy)
{
    N64GMesText *t;
    s32 k;

    if (i >= gm->txtNum || gm->txt[i].grp == HUSPR_GRP_NONE) {
        return;
    }
    t = &gm->txt[i];
    for (k = 0; k < t->n; k++) {
        if (t->spr[k] != HUSPR_NONE) {
            HuSprScaleSet(t->grp, (s16)k, sx * N64_SX, sy * N64_SY);
        }
    }
}

static void N64TxtAlpha(N64GMes *gm, s32 i, s32 a)
{
    N64GMesText *t;
    s32 k;

    if (i >= gm->txtNum || gm->txt[i].grp == HUSPR_GRP_NONE) {
        return;
    }
    t = &gm->txt[i];
    for (k = 0; k < t->n; k++) {
        if (t->spr[k] != HUSPR_NONE) {
            HuSprTPLvlSet(t->grp, (s16)k, a >= 255 ? 1.0f : (float)a / 255.0f);
        }
    }
}

static void N64TxtDisp(N64GMes *gm, s32 i, s32 on)
{
    N64GMesText *t;
    s32 k;

    if (i >= gm->txtNum || gm->txt[i].grp == HUSPR_GRP_NONE) {
        return;
    }
    t = &gm->txt[i];
    for (k = 0; k < t->n; k++) {
        if (t->spr[k] != HUSPR_NONE) {
            if (on) {
                HuSprAttrReset(t->grp, (s16)k, HUSPR_ATTR_DISPOFF);
            } else {
                HuSprAttrSet(t->grp, (s16)k, HUSPR_ATTR_DISPOFF);
            }
        }
    }
}

static void N64GMesSprKill(N64GMes *gm)
{
    s32 i;

    for (i = 0; i < gm->txtNum; i++) {
        if (gm->txt[i].grp != HUSPR_GRP_NONE) {
            HuSprGrpKill(gm->txt[i].grp);
            gm->txt[i].grp = HUSPR_GRP_NONE;
        }
    }
    gm->txtNum = 0;
}

/* Per-era authentic N64 HUD SFX IDs matching build_all_n64_audio.py GAME_HUD_SFX:
 *   MP1: 0x0F5 START, 0x0F6 FINISH, 0x0F8 DRAW, 0x047 TIMER
 *   MP2: 0x0CE START, 0x0D8 FINISH, 0x0CF DRAW, 0x008 TIMER
 *   MP3: 0x251 START, 0x253 FINISH, 0x255 DRAW, 0x008 TIMER */
static s32 N64GMesHudSe(s32 kind)
{
    static const s16 seTbl[3][4] = {
        { 0x0F5, 0x0F6, 0x0F8, 0x047 }, /* MP1 */
        { 0x0CE, 0x0D8, 0x0CF, 0x008 }, /* MP2 */
        { 0x251, 0x253, 0x255, 0x008 }  /* MP3 */
    };
    s32 era = n64MesStyle - N64_GAME_MP1;

    if (era < 0 || era > 2 || kind < 0 || kind > 3) {
        return -1;
    }
    return seTbl[era][kind];
}

/* ---- START ---- */
static s32 N64GMesStart(N64GMes *gm)
{
    s32 ret = 1;
    float s;

    if (gm->stat == 4) {
        gm->state = 6;
    }
    if (gm->state == 0) {
        N64GMesTextCreate(gm, (n64MesStyle == N64_GAME_MP1) ? "START!" : "START", 1.0f);
        N64TxtPos(gm, 0, 160, 120);
        N64TxtScale(gm, 0, 1.0f, 1.0f);
        N64TxtAlpha(gm, 0, 0x80);
        gm->e = gm->c = gm->a = 0;
        gm->time = 0;
        gm->len = 0;
        gm->x = gm->y = 0.0f;
        gm->sx = gm->sy = 1.0f;
        gm->rot = 0.0f;
    } else if (gm->state == 6) {
        N64GMesSprKill(gm);
        MGSeqPauseEnableCtrl(1);
        ret = 0;
    }
    if (gm->time == 60) {
        if (HuAudAnnouncerPlay(ANN_SE_START, -1) < 0) {
            if (N64FXPlay(N64GMesHudSe(0)) < 0) {
                HuAudFXPlay(36);
            }
        }
    }
    switch (gm->state) {
    case 0:
        N64TxtScale(gm, 0, 0.3f, 0.3f);
        N64TxtAlpha(gm, 0, 0x80);
        gm->state = 1;
        break;
    case 1:
        if (gm->time >= 61) {
            gm->state = 2;
            N64TxtAlpha(gm, 0, 0xFF);
        } else if (gm->time >= 39) {
            N64TxtScale(gm, 0, 1.0f, 1.0f);
        } else if (gm->time < 31) {
            s = (gm->time >= 11) ? (gm->time - 10) * 1.2f * 0.05f + 0.3f : 0.3f;
            N64TxtScale(gm, 0, s, s);
        } else {
            s = 1.5f - ((float)gm->time - 30.0f) * 0.5f * 0.125f;
            N64TxtScale(gm, 0, s, s);
        }
        break;
    case 2:
        if (gm->time >= 90) {
            gm->state = 5;
            gm->a = 0;
        }
        break;
    case 5:
        if (gm->a < 6) {
            s = N64Cosd((float)gm->a * 15.0f);
            gm->a++;
        } else {
            s = 0.0f;
            gm->state = 6;
        }
        N64TxtScale(gm, 0, s, s);
        gm->stat = 2;
        break;
    }
    return ret;
}

/* ---- FINISH / CLEAR / MISS / NEW RECORD ---- */
static s32 N64GMesBanner(N64GMes *gm, const char *label, s32 disablePause, s32 seId, s32 annClip, s32 fallbackSe)
{
    s32 ret = 1;
    float f, s;

    if (gm->stat == 4) {
        gm->state = 6;
    }
    if (gm->state == 0) {
        gm->e = gm->c = gm->a = 0;
        gm->time = 0;
        gm->x = gm->y = 0.0f;
        gm->sx = gm->sy = 1.0f;
        gm->rot = 0.0f;
        N64GMesTextCreate(gm, label, 1.0f);
        N64TxtPos(gm, 0, 160, 120);
        N64TxtScale(gm, 0, 1.0f, 0.0f);
        N64TxtAlpha(gm, 0, 0);
    } else if (gm->state == 6) {
        N64GMesSprKill(gm);
        ret = 0;
    }
    if (gm->time == 0) {
        if (disablePause) {
            MGSeqPauseEnableCtrl(0);
        }
        if (annClip >= 0 && HuAudAnnouncerPlay(annClip, -1) >= 0) {
            /* announcer bank played */
        } else if (seId >= 0 && N64FXPlay(seId) >= 0) {
            /* authentic N64 HUD SFX played */
        } else if (fallbackSe >= 0) {
            HuAudFXPlay(fallbackSe);
        }
    }
    switch (gm->state) {
    case 0:
        N64TxtScale(gm, 0, 1.0f, 1.0f);
        N64TxtAlpha(gm, 0, 0xE1);
        gm->state = 1;
        break;
    case 1:
        gm->state = 2;
        break;
    case 2:
        if (gm->time >= 30) {
            gm->state = 5;
            gm->c = 0;
            gm->a = 0;
        }
        N64TxtPos(gm, 0, 160, 120);
        break;
    case 5:
        gm->stat = 2;
        if (gm->time >= 61) {
            N64TxtDisp(gm, 0, FALSE);
            N64TxtScale(gm, 0, 1.0f, 1.0f);
            gm->c = 0;
            gm->state = 6;
        } else if (gm->time >= 51) {
            f = ((float)gm->c - 20.0f) / 10.0f;
            if (f > 1.0f) {
                f = 1.0f;
            }
            gm->c++;
            s = 1.5f - f * 1.4f * f;
            N64TxtScale(gm, 0, s, s);
        } else {
            f = (float)gm->c / 20.0f;
            if (f > 1.0f) {
                f = 1.0f;
            }
            gm->c++;
            s = f * f * 0.5f + 1.0f;
            N64TxtScale(gm, 0, s, s);
        }
        break;
    }
    return ret;
}

static const char n64MesWon[] = { 'W', 'O', 'N', '!', ' ', 0 };

/* ---- WINNER (1 winner) ---- */
static s32 N64GMesWinner(N64GMes *gm)
{
    s32 ret = 1;
    const char *name = N64GMesName(gm->w[0], 0);
    float nl = (float)N64StrLen(name);
    float wl = (float)N64StrLen(n64MesWon);
    float tot, s;
    s32 i;

    if (gm->stat == 4) {
        gm->state = 5;
    }
    switch (gm->state) {
    case 0:
        N64GMesTextCreate(gm, name, 1.0f);
        N64GMesTextCreate(gm, n64MesWon, 1.0f);
        tot = nl + wl + 1.0f;
        gm->a = (s16)((160.0f - (tot * 17.6f) / 2.0f) + (nl * 17.6f) / 2.0f);
        gm->x = (float)gm->a;
        gm->sx = gm->sy = 1.0f;
        N64TxtPos(gm, 0, gm->x, gm->y);
        N64TxtScale(gm, 0, 0.8f, gm->sy);
        N64TxtAlpha(gm, 0, 0xFF);
        gm->c = (s16)((160.0f - (tot * 17.6f) / 2.0f) + (nl * 17.6f + 17.6f) + (wl * 17.6f) / 2.0f);
        gm->x = (float)gm->c;
        N64TxtPos(gm, 1, gm->x, gm->y);
        N64TxtScale(gm, 1, 0.8f, gm->sy);
        N64TxtAlpha(gm, 1, 0xFF);
        gm->state = 1;
        gm->f10 = gm->f14 = 0.0f;
        break;
    case 1:
        gm->y = N64Sind(gm->f14) + gm->y;
        gm->x = (float)gm->c + N64Sind(gm->f10);
        N64TxtPos(gm, 1, gm->x, gm->y);
        gm->f10 += 90.0f;
        gm->f14 += 45.0f;
        if (gm->f10 >= 360.0f) gm->f10 = 0.0f;
        if (gm->f14 >= 360.0f) gm->f14 = 0.0f;
        if (gm->time >= gm->len) {
            gm->state = 5;
        }
        if (gm->len - 10 < gm->time) {
            s = ((float)(gm->len - gm->time) / 10.0f) * 0.8f;
            for (i = 0; i < 2; i++) {
                N64TxtScale(gm, i, s, s);
            }
        }
        break;
    case 5:
        N64GMesSprKill(gm);
        ret = 0;
        break;
    }
    if (gm->len - 5 < gm->time) {
        gm->stat = 2;
    }
    return ret;
}

/* ---- WINNERS (2, 3, or 4 winners) ---- */
static s32 N64GMesWinnersMulti(N64GMes *gm, s32 count)
{
    s32 ret = 1;
    s32 i;
    float s;

    if (gm->stat == 4) {
        gm->state = 5;
    }
    switch (gm->state) {
    case 0:
        for (i = 0; i < count; i++) {
            const char *nm = N64GMesName(gm->w[i], i);
            float adv = 0.75f;
            s32 slen = N64StrLen(nm);
            if (slen > 8) {
                adv = 0.75f * 8.0f / (float)slen;
            }
            N64GMesTextCreate(gm, nm, adv);
            N64TxtScale(gm, i, adv, 0.85f);
            N64TxtAlpha(gm, i, 0xFF);
            if (count == 2) {
                N64TxtPos(gm, i, i == 0 ? 80.0f : 240.0f, 100.0f);
            } else if (count == 3) {
                static const float x3[3] = { 80.0f, 240.0f, 160.0f };
                static const float y3[3] = { 80.0f, 80.0f, 120.0f };
                N64TxtPos(gm, i, x3[i], y3[i]);
            } else {
                static const float x4[4] = { 80.0f, 240.0f, 80.0f, 240.0f };
                static const float y4[4] = { 76.0f, 76.0f, 116.0f, 116.0f };
                N64TxtPos(gm, i, x4[i], y4[i]);
            }
        }
        N64GMesTextCreate(gm, n64MesWon, 1.0f);
        N64TxtPos(gm, count, 160.0f, 160.0f);
        N64TxtScale(gm, count, 1.0f, 1.0f);
        N64TxtAlpha(gm, count, 0xFF);
        gm->f10 = gm->f14 = 0.0f;
        gm->state = 1;
        break;
    case 1:
        N64TxtPos(gm, count, 160.0f + N64Sind(gm->f10), 160.0f + N64Sind(gm->f14));
        gm->f10 += 90.0f;
        gm->f14 += 45.0f;
        if (gm->f10 >= 360.0f) gm->f10 = 0.0f;
        if (gm->f14 >= 360.0f) gm->f14 = 0.0f;
        if (gm->time >= gm->len) {
            gm->state = 5;
        }
        if (gm->len - 10 < gm->time) {
            s = (float)(gm->len - gm->time) / 10.0f;
            for (i = 0; i <= count; i++) {
                N64TxtScale(gm, i, s * 0.75f, s * 0.85f);
            }
        }
        break;
    case 5:
        N64GMesSprKill(gm);
        ret = 0;
        break;
    }
    if (gm->len - 5 < gm->time) {
        gm->stat = 2;
    }
    return ret;
}

/* ---- DRAW ---- */
static void N64DrawSet(N64GMes *gm)
{
    N64GMesText *t = &gm->txt[0];
    s32 k;

    if (t->grp == HUSPR_GRP_NONE) {
        return;
    }
    HuSprGrpPosSet(t->grp, (s32)gm->x * N64_SX, (s32)gm->y * N64_SY);
    HuSprGrpZRotSet(t->grp, gm->rot);
    for (k = 0; k < t->n; k++) {
        if (t->spr[k] != HUSPR_NONE) {
            HuSprScaleSet(t->grp, (s16)k, gm->sx * N64_SX, gm->sy * N64_SY);
        }
    }
}

static s32 N64GMesDraw(N64GMes *gm)
{
    s32 ret = 1;
    N64GMesText *t = &gm->txt[0];
    float k;
    s32 i;

    if (gm->stat == 4) {
        gm->state = 3;
    }
    switch (gm->state) {
    case 0: {
        ANIMDATA *anim = N64GMesAnim(1);
        if (anim != NULL) {
            t->grp = HuSprGrpCreate(2);
            t->n = 2;
            gm->txtNum = 1;
            for (i = 0; i < 2; i++) {
                t->spr[i] = HuSprCreate(anim, (s16)(5 + i), (s16)i);
                HuSprGrpMemberSet(t->grp, (s16)i, t->spr[i]);
                HuSprAttrSet(t->grp, (s16)i, HUSPR_ATTR_LINEAR);
            }
            HuSprColorSet(t->grp, 1, 0x45, 0x02, 0x85);
            HuSprGrpDrawNoSet(t->grp, 0);
        } else {
            N64GMesTextCreate(gm, "DRAW", 1.0f);
        }
        gm->x = 160.0f;
        gm->y = 120.0f;
        gm->sx = gm->sy = 0.5f;
        gm->rot = 0.0f;
        gm->alpha = 0xFF;
        N64DrawSet(gm);
        N64TxtAlpha(gm, 0, gm->alpha);
        gm->state = 1;
        break;
    }
    case 1:
        gm->sx += 0.05f;
        gm->sy = gm->sx;
        gm->rot += 36.0f;
        if (gm->time >= 10) {
            gm->rot = 0.0f;
            gm->sx = gm->sy = 1.0f;
            gm->state = 2;
            gm->f10 = 0.0f;
        }
        N64DrawSet(gm);
        break;
    case 2:
        gm->alpha = (u8)(s32)(N64Cosd(gm->f10) * 55.0f + 200.0f);
        gm->f10 += 20.0f;
        k = (gm->len - 10 < gm->time) ? (float)(gm->len - gm->time) / 10.0f : 1.0f;
        N64TxtAlpha(gm, 0, (s32)(gm->alpha * k) & 0xFFFF);
        if (gm->time >= gm->len) {
            gm->state = 3;
        }
        break;
    case 3:
        N64GMesSprKill(gm);
        ret = 0;
        break;
    }
    if (gm->time == 30) {
        if (HuAudAnnouncerPlay(ANN_SE_DRAW, -1) < 0) {
            if (N64FXPlay(N64GMesHudSe(2)) < 0) {
                HuAudFXPlay(40);
            }
        }
    }
    if (gm->time == gm->len - 5) {
        gm->stat = 2;
    }
    return ret;
}

/* ---- TIMER ---- */
static void N64TimerDigit(N64GMes *gm, s32 k, s32 digit)
{
    N64GMesText *t = &gm->txt[0];

    if (t->grp != HUSPR_GRP_NONE && t->spr[k] != HUSPR_NONE) {
        HuSprBankSet(t->grp, (s16)k, (s16)digit);
    }
}

static void N64TimerScale(N64GMes *gm, float s)
{
    N64GMesText *t = &gm->txt[0];
    s32 k;

    if (t->grp == HUSPR_GRP_NONE) {
        return;
    }
    for (k = 0; k < 2; k++) {
        HuSprScaleSet(t->grp, (s16)k, s * N64_SX, s * N64_SY);
    }
}

static void N64TimerAlpha(N64GMes *gm, s32 a)
{
    N64GMesText *t = &gm->txt[0];
    s32 k;

    if (t->grp == HUSPR_GRP_NONE) {
        return;
    }
    for (k = 0; k < 2; k++) {
        HuSprTPLvlSet(t->grp, (s16)k, a >= 255 ? 1.0f : (float)a / 255.0f);
    }
}

static s32 N64GMesTimer(N64GMes *gm)
{
    N64GMesText *t = &gm->txt[0];
    float s;
    u8 v, d;
    s32 k;

    if (gm->time == 0) {
        ANIMDATA *dig = N64GMesAnim(2);
        t->grp = HUSPR_GRP_NONE;
        t->n = 0;
        if (dig != NULL) {
            t->grp = HuSprGrpCreate(2);
            t->n = 2;
            for (k = 0; k < 2; k++) {
                t->x[k] = (float)(-7 + k * 15);
                t->spr[k] = HuSprCreate(dig, 5, 9);
                HuSprGrpMemberSet(t->grp, (s16)k, t->spr[k]);
                HuSprPosSet(t->grp, (s16)k, t->x[k] * N64_SX, 0.0f);
                HuSprScaleSet(t->grp, (s16)k, N64_SX, N64_SY);
                HuSprAttrSet(t->grp, (s16)k, HUSPR_ATTR_LINEAR);
            }
            HuSprGrpDrawNoSet(t->grp, 0);
        }
        gm->txtNum = 1;
        N64TxtPos(gm, 0, gm->x, gm->y);
        N64TimerAlpha(gm, 0xFF);
        gm->a = 0;
    }
    v = (u8)(gm->state % 100);
    d = (u8)(v / 10);
    if (t->grp != HUSPR_GRP_NONE) {
        if (d == 0) {
            HuSprAttrSet(t->grp, 0, HUSPR_ATTR_DISPOFF);
        } else {
            HuSprAttrReset(t->grp, 0, HUSPR_ATTR_DISPOFF);
        }
        N64TimerDigit(gm, 0, d);
        N64TimerDigit(gm, 1, v % 10);
    }
    switch (gm->a) {
    case 0:
        if (gm->time < 14) {
            s = N64Sind((float)gm->time * 10.0f) * 5.0f + (1.0f - N64Sind(130.0f) * 5.0f);
            N64TimerScale(gm, s);
        } else {
            gm->a = 1;
        }
        break;
    case 1:
        if (gm->e != gm->state && gm->state < 6) {
            gm->c = 0;
            if (gm->state != 0) {
                gm->a = 3;
                if (N64FXPlay(N64GMesHudSe(3)) < 0) {
                    HuAudFXPlay(6);
                }
            }
        } else {
            N64TimerAlpha(gm, 0xFF);
        }
        break;
    case 2:
        if (gm->c < 10) {
            N64TimerAlpha(gm, 230 - gm->c * 23);
        } else {
            gm->a = 1;
            gm->stat = 4;
        }
        gm->c++;
        break;
    case 3:
        if (gm->c < 11) {
            s = 1.0f + N64Sind((float)gm->c * 18.0f);
            N64TimerScale(gm, s);
            N64TimerAlpha(gm, (s32)(230.0f - N64Sind((float)gm->c * 18.0f) * 60.0f));
        } else {
            gm->a = 1;
        }
        gm->c++;
        break;
    }
    gm->e = gm->state;
    if (gm->stat == 4) {
        N64GMesSprKill(gm);
        n64MesTimerId = -1;
        return 0;
    }
    return 1;
}

void N64GMesStyleSet(s32 style)
{
    n64MesStyle = style;
}

void N64GMesTimerSet(s32 n)
{
    if (n64MesTimerId < 0 || n < 0) {
        return;
    }
    n64MesData[n64MesTimerId].state = (s16)n;
}

void N64GMesTimerKill(void)
{
    if (n64MesTimerId < 0) {
        return;
    }
    n64MesData[n64MesTimerId].a = 2;
    n64MesData[n64MesTimerId].c = 0;
}

s16 N64GMesCreate(s16 mesNo, ...)
{
    N64GMes *gm;
    s16 id;
    s32 w[4];
    va_list args;

    w[0] = w[1] = w[2] = w[3] = 0;
    va_start(args, mesNo);
    switch (mesNo) {
    case N64_GMES_MG_WINNER:
    case N64_GMES_TIMER:
        w[0] = va_arg(args, s32);
        break;
    case N64_GMES_MG_WINNERS_2:
        w[0] = va_arg(args, s32);
        w[1] = va_arg(args, s32);
        break;
    case N64_GMES_MG_WINNERS_3:
        w[0] = va_arg(args, s32);
        w[1] = va_arg(args, s32);
        w[2] = va_arg(args, s32);
        break;
    case N64_GMES_MG_WINNERS_4:
        w[0] = va_arg(args, s32);
        w[1] = va_arg(args, s32);
        w[2] = va_arg(args, s32);
        w[3] = va_arg(args, s32);
        break;
    default:
        break;
    }
    va_end(args);

    for (id = 0; id < N64_GMES_MAX; id++) {
        if (n64MesData[id].stat == 0) {
            break;
        }
    }
    if (id == N64_GMES_MAX) {
        return -1;
    }
    gm = &n64MesData[id];
    memset(gm, 0, sizeof(N64GMes));
    gm->stat = 1;
    gm->mesNo = (u8)mesNo;
    gm->x = 160.0f;
    gm->y = 120.0f;
    gm->sx = gm->sy = 1.0f;
    gm->alpha = 0xFF;
    gm->len = 0x3C;
    gm->w[0] = (s16)w[0];
    gm->w[1] = (s16)w[1];
    gm->w[2] = (s16)w[2];
    gm->w[3] = (s16)w[3];

    switch (mesNo) {
    case N64_GMES_MG_DRAW:
        gm->len = 0x82;
        break;
    case N64_GMES_MG_WINNER:
    case N64_GMES_MG_WINNERS_2:
    case N64_GMES_MG_WINNERS_3:
    case N64_GMES_MG_WINNERS_4:
        gm->y = (float)N64GMesWinnerY;
        gm->len = 0x78;
        break;
    case N64_GMES_TIMER:
        n64MesTimerId = (s8)id;
        gm->state = (s16)w[0];
        gm->x = 160.0f;
        gm->y = 28.0f;
        break;
    default:
        break;
    }
    return id;
}

s32 N64GMesStatGet(void)
{
    s32 stat = 0, i;

    for (i = 0; i < N64_GMES_MAX; i++) {
        if (n64MesData[i].mesNo != N64_GMES_TIMER) {
            stat |= n64MesData[i].stat;
        }
    }
    return stat;
}

void N64GMesExec(void)
{
    s32 i, ret;

    for (i = 0; i < N64_GMES_MAX; i++) {
        N64GMes *gm = &n64MesData[i];
        if (gm->stat == 0) {
            continue;
        }
        switch (gm->mesNo) {
        case 3:
        case 4:
        case 5:
        case N64_GMES_MG_START:
        case 7:
        case 8:
        case 9:
            ret = N64GMesStart(gm);
            break;
        case 0x0E:
        case 0x0F:
        case 0x10:
        case N64_GMES_MG_FINISH:
        case 0x12:
        case 0x13:
        case 0x14:
            ret = N64GMesBanner(gm, (n64MesStyle == N64_GAME_MP1) ? "FINISH!" : "FINISH", 1, N64GMesHudSe(1), ANN_SE_FINISH, 37);
            break;
        case N64_GMES_NEW_RECORD:
            ret = N64GMesBanner(gm, "NEW RECORD!", 0, -1, ANN_SE_NEW_RECORD, -1);
            break;
        case N64_GMES_MG_CLEAR:
            ret = N64GMesBanner(gm, "CLEAR!", 0, -1, -1, -1);
            break;
        case N64_GMES_MG_MISS:
            ret = N64GMesBanner(gm, "MISS!", 0, -1, ANN_SE_MISS, -1);
            break;
        case N64_GMES_MG_WINNER:
            ret = N64GMesWinner(gm);
            break;
        case N64_GMES_MG_WINNERS_2:
            ret = N64GMesWinnersMulti(gm, 2);
            break;
        case N64_GMES_MG_WINNERS_3:
            ret = N64GMesWinnersMulti(gm, 3);
            break;
        case N64_GMES_MG_WINNERS_4:
            ret = N64GMesWinnersMulti(gm, 4);
            break;
        case N64_GMES_MG_DRAW:
            ret = N64GMesDraw(gm);
            break;
        case N64_GMES_TIMER:
            ret = N64GMesTimer(gm);
            break;
        default:
            ret = 0;
            break;
        }
        gm->time++;
        if (gm->time >= 0x4000) {
            gm->time = 0x2000;
        }
        if (ret == 0) {
            gm->stat = 0;
        }
    }
}

void N64GMesClose(void)
{
    s32 i;

    for (i = 0; i < N64_GMES_MAX; i++) {
        if (n64MesData[i].stat != 0) {
            N64GMesSprKill(&n64MesData[i]);
            n64MesData[i].stat = 0;
        }
    }
    n64MesTimerId = -1;
}

void N64GMesInit(void)
{
    s32 i;

    for (i = 0; i < N64_GMES_MAX; i++) {
        n64MesData[i].stat = 0;
        n64MesData[i].txtNum = 0;
    }
    n64MesFont = n64MesDraw = n64MesDigit = NULL;
    n64MesSysPresent = 0;
    n64MesTimerId = -1;
}
