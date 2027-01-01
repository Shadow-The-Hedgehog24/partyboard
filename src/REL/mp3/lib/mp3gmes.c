/* MP3 game messages (gamemes.c / asm/nonmatchings/gamemes in the MP3 decomp) on MP4 sprites:
 * START (func_800392AC + func_80038208), FINISH (func_8003CE20 + func_8003C058), WINNER (func_8003DE60),
 * WINNERS_2 (func_80040CF4), DRAW (func_80041700 + func_8003DCA4). Same frame counts (MP3 frames, so it
 * runs from the 30 Hz tick), same scales, positions and sounds. MP3 screen 320x240 -> MP4 576x480.
 * Pictures from data/mp3sys.bin (tools/make_mp3sys.py): file 0 big font (bank = letter, 26 = '!'),
 * file 1 DRAW (bank 0 letters, bank 1 glow mask).
 * MP3 sprite groups: member 0 is the group's anchor; letters are members 1..n placed around it. Here the
 * anchor is the MP4 group position and letter k is member k-1. */
#include "mp3/mp3lib.h"
#include "stdarg.h"
#include "game/sprite.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/memory.h"
#include "game/minigame_seq.h"
#include "game/data.h"

#define GMES_MAX 8
#define GMES_STRMAX 16
#define GMES_TXTMAX 3
#define SX 1.8f
#define SY 2.0f
#define FONT_ADV 22  /* big font advance (func_8003A3C4, flag 1) */
#define FONT_SPACE 11

typedef struct {
    s16 grp;
    s16 n;            /* characters (members), blanks have no sprite */
    s16 spr[GMES_STRMAX];
    float x[GMES_STRMAX];
} GMesText;

typedef struct {
    u8 mesNo;
    u8 stat;
    u8 alpha;   /* unk03 */
    s16 time;   /* unk04 */
    s16 len;    /* unk06 */
    s16 state;  /* unk08 */
    s16 a;      /* unk0A */
    s16 c;      /* unk0C */
    s16 e;      /* unk0E */
    float f10, f14;
    float x, y; /* unk60, unk64 */
    float sx, sy; /* unk68, unk6C */
    float rot;  /* unk70 */
    s16 txtNum;
    GMesText txt[GMES_TXTMAX];
} Mp3GMes;

static Mp3GMes gMesData[GMES_MAX];
s32 Mp3GMesWinnerY = 180; /* func_800452C4: by overlay (Tick Tock Hop 180); a game may set it in ObjectSetup */
static ANIMDATA *gMesFont;
static ANIMDATA *gMesDraw;
static ANIMDATA *gMesDigit;
static s8 gMesTimerId = -1;

static const char *const mp3ChrName[] = {
    " MARIO ", " LUIGI ", " PEACH ", " YOSHI ", " WARIO ", "\t DK\t  ", " WALUIGI ", " DAISY ", "  ALL\t"
};

static char gMesNameBuf[GMES_TXTMAX][GMES_STRMAX + 1];

/* MP3 D_800A1410[chr] for an MP4 character; guests get their own name in the same font */
static const char *Mp3GMesName(s32 chr, s32 slot)
{
    char *guest = CharGuestNameGet(chr);
    char *out = gMesNameBuf[slot];
    s32 n = 0;

    if (guest == NULL) {
        switch (chr) {
            case 6: return mp3ChrName[7]; /* MP4 Daisy */
            case 7: return mp3ChrName[6]; /* MP4 Waluigi */
            default:
                if (chr >= 0 && chr < 6) {
                    return mp3ChrName[chr];
                }
                return mp3ChrName[0];
        }
    }
    out[n++] = ' ';
    for (; *guest != 0 && n < GMES_STRMAX - 1; guest++) {
        char ch = *guest;
        if (ch >= 'a' && ch <= 'z') {
            ch -= 'a' - 'A';
        }
        if (ch == 0x10) { /* MP4 text space */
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

static s32 Mp3StrLen(const char *s)
{
    s32 n = 0;
    while (s[n] != 0) {
        n++;
    }
    return n;
}

static ANIMDATA *Mp3GMesAnim(s32 file)
{
    ANIMDATA **slot = (file == 0) ? &gMesFont : (file == 1) ? &gMesDraw : &gMesDigit;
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

static s32 Mp3GlyphBank(char ch)
{
    u8 c = (u8)ch;
    if (c >= 'A' && c <= 'Z') {
        return c - 'A';
    }
    if (c == 0xC2 || c == 0xC4 || c == '!') {
        return 26;
    }
    return -1; /* blank (MP3 glyph 0x59) */
}

/* func_8003A3C4: letters of str around the anchor, advance scaled by advScale */
static s16 Mp3GMesTextCreate(Mp3GMes *gm, const char *str, float advScale)
{
    GMesText *t;
    s32 width = 0, k, n;
    float x;
    ANIMDATA *font = Mp3GMesAnim(0);

    if (gm->txtNum >= GMES_TXTMAX) {
        return HUSPR_GRP_NONE;
    }
    t = &gm->txt[gm->txtNum];
    t->grp = HUSPR_GRP_NONE;
    t->n = 0;
    if (font == NULL || str == NULL) {
        gm->txtNum++;
        return HUSPR_GRP_NONE;
    }
    n = Mp3StrLen(str);
    if (n > GMES_STRMAX) {
        n = GMES_STRMAX;
    }
    for (k = 0; k < n; k++) {
        u8 c = (u8)str[k];
        if (c >= 'a' && c <= 'z') {
            width += 10;
        } else if (c == 0x10 || c == 0x20) {
            width += FONT_SPACE;
        } else {
            width += FONT_ADV;
        }
    }
    x = -(width / 2) + (FONT_ADV * advScale) / 2.0f;
    x = (s32)x;
    t->grp = HuSprGrpCreate(n);
    t->n = n;
    for (k = 0; k < n; k++) {
        u8 c = (u8)str[k];
        s32 bank = Mp3GlyphBank(str[k]);
        t->x[k] = x;
        t->spr[k] = HUSPR_NONE;
        if (bank >= 0) {
            s16 spr = HuSprCreate(font, 5, bank);
            t->spr[k] = spr;
            HuSprGrpMemberSet(t->grp, k, spr);
            HuSprPosSet(t->grp, k, x * SX, 0.0f);
            HuSprScaleSet(t->grp, k, SX, SY);
            HuSprAttrSet(t->grp, k, HUSPR_ATTR_LINEAR);
        }
        if (c == 0x10 || c == 0x20) {
            x = (s32)x + FONT_SPACE;
        } else {
            x = (s32)((s32)x + FONT_ADV * advScale);
        }
    }
    HuSprGrpDrawNoSet(t->grp, 0);
    gm->txtNum++;
    return t->grp;
}

static void TxtPos(Mp3GMes *gm, s32 i, float x, float y)
{
    if (i >= 0 && i < gm->txtNum && gm->txt[i].grp != HUSPR_GRP_NONE) {
        HuSprGrpPosSet(gm->txt[i].grp, (s32)x * SX, (s32)y * SY);
    }
}

static void TxtScale(Mp3GMes *gm, s32 i, float sx, float sy)
{
    GMesText *t;
    s32 k;
    if (i < 0 || i >= gm->txtNum || gm->txt[i].grp == HUSPR_GRP_NONE) {
        return;
    }
    t = &gm->txt[i];
    for (k = 0; k < t->n; k++) {
        if (t->spr[k] != HUSPR_NONE) {
            HuSprScaleSet(t->grp, k, sx * SX, sy * SY);
        }
    }
}

static void TxtAlpha(Mp3GMes *gm, s32 i, s32 a)
{
    GMesText *t;
    s32 k;
    if (i < 0 || i >= gm->txtNum || gm->txt[i].grp == HUSPR_GRP_NONE) {
        return;
    }
    t = &gm->txt[i];
    for (k = 0; k < t->n; k++) {
        if (t->spr[k] != HUSPR_NONE) {
            HuSprTPLvlSet(t->grp, k, a >= 255 ? 1.0f : a / 255.0f);
        }
    }
}

static void TxtDisp(Mp3GMes *gm, s32 i, s32 on)
{
    GMesText *t;
    s32 k;
    if (i < 0 || i >= gm->txtNum || gm->txt[i].grp == HUSPR_GRP_NONE) {
        return;
    }
    t = &gm->txt[i];
    for (k = 0; k < t->n; k++) {
        if (t->spr[k] != HUSPR_NONE) {
            if (on) {
                HuSprAttrReset(t->grp, k, HUSPR_ATTR_DISPOFF);
            } else {
                HuSprAttrSet(t->grp, k, HUSPR_ATTR_DISPOFF);
            }
        }
    }
}

static void Mp3GMesSprKill(Mp3GMes *gm)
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

/* ---- START ---- */
static s32 GMesStart(Mp3GMes *gm)
{
    s32 ret = 1;
    float s;

    /* func_80038208 */
    if (gm->stat == 4) {
        gm->state = 6;
    }
    if (gm->state == 0) {
        Mp3GMesTextCreate(gm, "START", 1.0f);
        TxtPos(gm, 0, 160, 120);
        TxtScale(gm, 0, 1.0f, 1.0f);
        TxtAlpha(gm, 0, 0x80);
        gm->e = gm->c = gm->a = 0;
        gm->time = 0;
        gm->len = 0;
        gm->x = gm->y = 0.0f;
        gm->sx = gm->sy = 1.0f;
        gm->rot = 0.0f;
    } else if (gm->state == 6) {
        Mp3GMesSprKill(gm);
        /* MP4: START over -> pause allowed (MGSeq start does the same) */
        MGSeqPauseEnableCtrl(1);
        ret = 0;
    }
    if (gm->time == 60) {
        if (HuAudAnnouncerPlay(ANN_SE_START, -1) < 0) {
            if (Mp3FXPlay(0x251) < 0) {
                HuAudFXPlay(36);
            }
        }
    }
    /* func_800392AC */
    switch (gm->state) {
        case 0:
            TxtScale(gm, 0, 0.3f, 0.3f);
            TxtAlpha(gm, 0, 0x80);
            gm->state = 1;
            break;
        case 1:
            if (gm->time >= 61) {
                gm->state = 2;
                TxtAlpha(gm, 0, 0xFF);
            } else if (gm->time >= 39) {
                TxtScale(gm, 0, 1.0f, 1.0f);
            } else if (gm->time < 31) {
                s = (gm->time >= 11) ? (gm->time - 10) * 1.2f * 0.05f + 0.3f : 0.3f;
                TxtScale(gm, 0, s, s);
            } else {
                s = 1.5f - ((float)gm->time - 30.0f) * 0.5f * 0.125f;
                TxtScale(gm, 0, s, s);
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
                s = Mp3Cosd(gm->a * 15.0f);
                gm->a++;
            } else {
                s = 0.0f;
                gm->state = 6;
            }
            TxtScale(gm, 0, s, s);
            gm->stat = 2;
            break;
    }
    return ret;
}

/* ---- FINISH ---- */
static s32 GMesFinish(Mp3GMes *gm)
{
    s32 ret = 1;
    float f, s;

    /* func_8003C058 */
    if (gm->stat == 4) {
        gm->state = 6;
    }
    if (gm->state == 0) {
        gm->e = gm->c = gm->a = 0;
        gm->time = 0;
        gm->len = 0;
        gm->x = gm->y = 0.0f;
        gm->sx = gm->sy = 1.0f;
        gm->rot = 0.0f;
        Mp3GMesTextCreate(gm, "FINISH", 1.0f);
        TxtPos(gm, 0, 160, 120);
        TxtScale(gm, 0, 1.0f, 0.0f);
        TxtAlpha(gm, 0, 0);
    } else if (gm->state == 6) {
        Mp3GMesSprKill(gm);
        ret = 0;
    }
    if (gm->time == 0) {
        /* MP4: no pause once FINISH shows */
        MGSeqPauseEnableCtrl(0);
        if (HuAudAnnouncerPlay(ANN_SE_FINISH, -1) < 0) {
            if (Mp3FXPlay(0x253) < 0) {
                HuAudFXPlay(37);
            }
        }
    }
    /* func_8003CE20 */
    switch (gm->state) {
        case 0:
            TxtScale(gm, 0, 1.0f, 1.0f);
            TxtAlpha(gm, 0, 0xE1);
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
            TxtPos(gm, 0, 160, 120);
            break;
        case 5:
            gm->stat = 2;
            if (gm->time >= 61) {
                TxtDisp(gm, 0, FALSE);
                TxtScale(gm, 0, 1.0f, 1.0f);
                gm->c = 0;
                gm->state = 6;
            } else if (gm->time >= 51) {
                f = ((float)gm->c - 20.0f) / 10.0f;
                if (f > 1.0f) {
                    f = 1.0f;
                }
                gm->c++;
                s = 1.5f - f * 1.4f * f;
                TxtScale(gm, 0, s, s);
            } else {
                f = (float)gm->c / 20.0f;
                if (f > 1.0f) {
                    f = 1.0f;
                }
                gm->c++;
                s = f * f * 0.5f + 1.0f;
                TxtScale(gm, 0, s, s);
            }
            break;
    }
    return ret;
}

static const char gMesWon[] = { 'W', 'O', 'N', (char)0xC4, ' ', 0 };

/* ---- WINNER (func_8003DE60) ---- */
static s32 GMesWinner(Mp3GMes *gm)
{
    s32 ret = 1;
    const char *name = Mp3GMesName(gm->e, 0);
    float nl = Mp3StrLen(name), wl = Mp3StrLen(gMesWon), tot, s;
    s32 i;

    if (gm->stat == 4) {
        gm->state = 5;
    }
    switch (gm->state) {
        case 0:
            Mp3GMesTextCreate(gm, name, 1.0f);
            Mp3GMesTextCreate(gm, gMesWon, 1.0f);
            tot = nl + wl + 1.0f;
            gm->a = (s32)((160.0f - (tot * 17.6f) / 2.0f) + (nl * 17.6f) / 2.0f);
            gm->x = gm->a;
            gm->sx = gm->sy = 1.0f;
            TxtPos(gm, 0, gm->x, gm->y);
            TxtScale(gm, 0, 0.8f, gm->sy);
            TxtAlpha(gm, 0, 0xFF);
            gm->c = (s32)((160.0f - (tot * 17.6f) / 2.0f) + (nl * 17.6f + 17.6f) + (wl * 17.6f) / 2.0f);
            gm->x = gm->c;
            TxtPos(gm, 1, gm->x, gm->y);
            TxtScale(gm, 1, 0.8f, gm->sy);
            TxtAlpha(gm, 1, 0xFF);
            gm->state = 1;
            gm->f10 = gm->f14 = 0.0f;
            break;
        case 1:
            gm->y = Mp3Sind(gm->f14) + gm->y;
            gm->x = (float)gm->c + Mp3Sind(gm->f10);
            TxtPos(gm, 1, gm->x, gm->y);
            gm->f10 += 90.0f;
            gm->f14 += 45.0f;
            if (gm->f10 >= 360.0f) {
                gm->f10 = 0.0f;
            }
            if (gm->f14 >= 360.0f) {
                gm->f14 = 0.0f;
            }
            if (gm->time >= gm->len) {
                gm->state = 5;
            }
            if (gm->len - 10 < gm->time) {
                s = ((float)(gm->len - gm->time) / 10.0f) * 0.8f;
                for (i = 0; i < 2; i++) {
                    TxtScale(gm, i, s, s);
                }
            }
            break;
        case 5:
            Mp3GMesSprKill(gm);
            ret = 0;
            break;
    }
    if (gm->len - 5 < gm->time) {
        gm->stat = 2;
    }
    return ret;
}

/* ---- WINNERS_2 (func_80040CF4) ---- */
static s32 GMesWinners2(Mp3GMes *gm)
{
    s32 ret = 1;
    const char *name1 = Mp3GMesName(gm->c, 0);
    const char *name2 = Mp3GMesName(gm->e, 1);
    float x2 = (gm->c == 5) ? 256.0f : 240.0f;
    float s, adv1 = 0.8f, adv2 = 0.8f;

    if (gm->stat == 4) {
        gm->state = 5;
    }
    switch (gm->state) {
        case 0:
            /* guest names longer than MP3's longest (" WALUIGI ") are squeezed to the same width */
            if (Mp3StrLen(name1) > 9) {
                adv1 = 0.8f * 9.0f / Mp3StrLen(name1);
            }
            if (Mp3StrLen(name2) > 9) {
                adv2 = 0.8f * 9.0f / Mp3StrLen(name2);
            }
            Mp3GMesTextCreate(gm, name1, adv1);
            Mp3GMesTextCreate(gm, name2, adv2);
            Mp3GMesTextCreate(gm, gMesWon, 1.0f);
            gm->x = 80.0f;
            gm->y = 0.0f;
            gm->sx = gm->sy = 1.0f;
            TxtPos(gm, 0, gm->x, gm->y);
            TxtScale(gm, 0, adv1, gm->sy);
            TxtAlpha(gm, 0, 0xFF);
            TxtPos(gm, 1, x2, gm->y);
            TxtScale(gm, 1, adv2, gm->sy);
            TxtAlpha(gm, 1, 0xFF);
            TxtDisp(gm, 2, FALSE);
            gm->state = 1;
            gm->f10 = 0.0f;
            gm->f14 = 1.5f;
            break;
        case 1:
        case 2:
            gm->f10 += gm->f14;
            gm->y += gm->f10;
            TxtPos(gm, 0, 80.0f, gm->y);
            TxtPos(gm, 1, x2, gm->y);
            if (gm->state == 1 && gm->time >= 15) {
                gm->state = 2;
                gm->f10 = -12.0f;
                gm->f14 = 1.0f;
            } else if (gm->state == 2 && gm->time >= 25) {
                gm->state = 3;
                gm->a = (s32)gm->y;
            }
            break;
        case 3:
            gm->x = 170.0f;
            gm->y = 145.0f;
            gm->sx = gm->sy = 1.0f;
            TxtPos(gm, 2, gm->x, gm->y);
            TxtScale(gm, 2, 1.0f, 1.0f);
            TxtAlpha(gm, 2, 0xFF);
            TxtDisp(gm, 2, TRUE);
            gm->state = 4;
            gm->f10 = gm->f14 = 0.0f;
            break;
        case 4:
            gm->x = Mp3Sind(gm->f10) + 160.0f;
            gm->y = Mp3Sind(gm->f14) + 145.0f;
            TxtPos(gm, 2, gm->x, gm->y);
            gm->f10 += 90.0f;
            gm->f14 += 45.0f;
            if (gm->f10 >= 360.0f) {
                gm->f10 = 0.0f;
            }
            if (gm->f14 >= 360.0f) {
                gm->f14 = 0.0f;
            }
            if (gm->time >= gm->len) {
                gm->state = 5;
            }
            if (gm->len - 10 < gm->time) {
                s = (float)(gm->len - gm->time) / 10.0f;
                TxtScale(gm, 0, adv1, s * 0.8f);
                TxtScale(gm, 1, adv2, s * 0.8f);
                TxtScale(gm, 2, 1.0f, s);
            }
            break;
        case 5:
            Mp3GMesSprKill(gm);
            ret = 0;
            break;
    }
    if (gm->len - 5 < gm->time) {
        gm->stat = 2;
    }
    return ret;
}

/* ---- DRAW (func_80041700, pictures by func_8003DCA4(0xC0096)) ---- */
static void DrawSet(Mp3GMes *gm)
{
    GMesText *t = &gm->txt[0];
    s32 k;
    HuSprGrpPosSet(t->grp, (s32)gm->x * SX, (s32)gm->y * SY);
    HuSprGrpZRotSet(t->grp, gm->rot);
    for (k = 0; k < 2; k++) {
        HuSprScaleSet(t->grp, k, gm->sx * SX, gm->sy * SY);
    }
}

static s32 GMesDraw(Mp3GMes *gm)
{
    s32 ret = 1;
    GMesText *t = &gm->txt[0];
    float k;
    s32 i;

    if (gm->stat == 4) {
        gm->state = 3;
    }
    switch (gm->state) {
        case 0: {
            ANIMDATA *anim = Mp3GMesAnim(1);
            t->grp = HuSprGrpCreate(2);
            t->n = 2;
            gm->txtNum = 1;
            for (i = 0; i < 2; i++) {
                t->spr[i] = HuSprCreate(anim, 5 + i, i);
                HuSprGrpMemberSet(t->grp, i, t->spr[i]);
                HuSprAttrSet(t->grp, i, HUSPR_ATTR_LINEAR);
            }
            HuSprColorSet(t->grp, 1, 0x45, 0x02, 0x85);
            HuSprGrpDrawNoSet(t->grp, 0);
            gm->x = 160.0f;
            gm->y = 120.0f;
            gm->sx = gm->sy = 0.5f;
            gm->rot = 0.0f;
            gm->alpha = 0xFF;
            DrawSet(gm);
            TxtAlpha(gm, 0, gm->alpha);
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
            DrawSet(gm);
            break;
        case 2:
            gm->alpha = (u8)(s32)(Mp3Cosd(gm->f10) * 55.0f + 200.0f);
            gm->f10 += 20.0f;
            k = (gm->len - 10 < gm->time) ? (float)(gm->len - gm->time) / 10.0f : 1.0f;
            TxtAlpha(gm, 0, (s32)(gm->alpha * k) & 0xFFFF);
            if (gm->time >= gm->len) {
                gm->state = 3;
            }
            break;
        case 3:
            Mp3GMesSprKill(gm);
            ret = 0;
            break;
    }
    if (gm->time == 30) {
        if (HuAudAnnouncerPlay(ANN_SE_DRAW, -1) < 0) {
            if (Mp3FXPlay(0x255) < 0) {
                HuAudFXPlay(40);
            }
        }
    }
    if (gm->time == gm->len - 5) {
        gm->stat = 2;
    }
    return ret;
}

/* ---- TIMER (GMesTimerExec): two small digits (MainFS 0x0C 0x86, mp3sys.bin file 2) at 160,28 ---- */
static void TimerDigit(Mp3GMes *gm, s32 k, s32 digit)
{
    GMesText *t = &gm->txt[0];
    if (t->spr[k] != HUSPR_NONE) {
        HuSprBankSet(t->grp, k, digit);
    }
}

static void TimerScale(Mp3GMes *gm, float s)
{
    GMesText *t = &gm->txt[0];
    s32 k;
    for (k = 0; k < 2; k++) {
        HuSprScaleSet(t->grp, k, s * SX, s * SY);
    }
}

static void TimerAlpha(Mp3GMes *gm, s32 a)
{
    GMesText *t = &gm->txt[0];
    s32 k;
    for (k = 0; k < 2; k++) {
        HuSprTPLvlSet(t->grp, k, a >= 255 ? 1.0f : a / 255.0f);
    }
}

static s32 GMesTimer(Mp3GMes *gm)
{
    GMesText *t = &gm->txt[0];
    float s;
    u8 v, d;
    s32 k;

    if (gm->time == 0) {
        /* func_8003A37C(gMes, "99", 0, -1, -1): small font (flag 0), advance 15, centred on the anchor */
        ANIMDATA *dig = Mp3GMesAnim(2);
        t->grp = HuSprGrpCreate(2);
        t->n = 2;
        for (k = 0; k < 2; k++) {
            t->x[k] = -7 + k * 15;
            t->spr[k] = HuSprCreate(dig, 5, 9);
            HuSprGrpMemberSet(t->grp, k, t->spr[k]);
            HuSprPosSet(t->grp, k, t->x[k] * SX, 0.0f);
            HuSprScaleSet(t->grp, k, SX, SY);
            HuSprAttrSet(t->grp, k, HUSPR_ATTR_LINEAR);
        }
        HuSprGrpDrawNoSet(t->grp, 0);
        gm->txtNum = 1;
        TxtPos(gm, 0, gm->x, gm->y);
        TimerAlpha(gm, 0x100);
        gm->a = 0;
    }
    v = gm->state % 100;
    d = v / 10;
    if (d == 0) {
        HuSprAttrSet(t->grp, 0, HUSPR_ATTR_DISPOFF);
    } else {
        HuSprAttrReset(t->grp, 0, HUSPR_ATTR_DISPOFF);
    }
    TimerDigit(gm, 0, d);
    TimerDigit(gm, 1, v % 10);
    switch (gm->a) {
        case 0:
            if (gm->time < 14) {
                s = Mp3Sind(gm->time * 10.0f) * 5.0f + (1.0f - Mp3Sind(130.0f) * 5.0f);
                TimerScale(gm, s);
            } else {
                gm->a = 1;
            }
            break;
        case 1:
            if (gm->e != gm->state && gm->state < 6) {
                gm->c = 0;
                if (gm->state != 0) {
                    gm->a = 3;
                    if (Mp3FXPlay(8) < 0) {
                        HuAudFXPlay(6);
                    }
                }
            } else {
                TimerAlpha(gm, 0x100);
            }
            break;
        case 2:
            if (gm->c < 10) {
                TimerAlpha(gm, 230 - gm->c * 23);
            } else {
                gm->a = 1;
                gm->stat = 4;
            }
            gm->c++;
            break;
        case 3:
            if (gm->c < 11) {
                s = 1.0f + Mp3Sind(gm->c * 18.0f);
                TimerScale(gm, s);
                TimerAlpha(gm, (s32)(230.0f - Mp3Sind(gm->c * 18.0f) * 60.0f));
            } else {
                gm->a = 1;
            }
            gm->c++;
            break;
    }
    gm->e = gm->state;
    if (gm->stat == 4) {
        Mp3GMesSprKill(gm);
        gMesTimerId = -1;
        return 0;
    }
    return 1;
}

/* func_8003F578: the timer shows n */
void Mp3GMesTimerSet(s32 n)
{
    if (gMesTimerId < 0 || n < 0) {
        return;
    }
    gMesData[gMesTimerId].state = n;
}

/* func_8003F5C0: the timer fades out */
void Mp3GMesTimerKill(void)
{
    if (gMesTimerId < 0) {
        return;
    }
    gMesData[gMesTimerId].a = 2;
    gMesData[gMesTimerId].c = 0;
}

s16 Mp3GMesCreate(s16 mesNo, ...)
{
    Mp3GMes *gm;
    s16 id;
    s32 a = 0, b = 0;
    va_list args;

    va_start(args, mesNo);
    if (mesNo == GMES_MES_MG_WINNER || mesNo == GMES_MES_TIMER) {
        a = va_arg(args, s32);
    } else if (mesNo == GMES_MES_MG_WINNERS_2) {
        a = va_arg(args, s32);
        b = va_arg(args, s32);
    }
    va_end(args);

    for (id = 0; id < GMES_MAX; id++) {
        if (gMesData[id].stat == 0) {
            break;
        }
    }
    if (id == GMES_MAX) {
        return -1;
    }
    gm = &gMesData[id];
    gm->stat = 1;
    gm->mesNo = mesNo;
    gm->time = 0;
    gm->x = 160.0f;
    gm->y = 120.0f;
    gm->sx = gm->sy = 1.0f;
    gm->rot = 0.0f;
    gm->alpha = 0xFF;
    gm->len = 0x3C;
    gm->state = gm->a = gm->c = gm->e = 0;
    gm->f10 = gm->f14 = 0.0f;
    gm->txtNum = 0;
    switch (mesNo) {
        case GMES_MES_MG_DRAW:
            gm->len = 0x82;
            break;
        case GMES_MES_MG_WINNER:
            gm->e = a;
            gm->y = Mp3GMesWinnerY;
            gm->len = 0x78;
            break;
        case GMES_MES_MG_WINNERS_2:
            gm->c = a;
            gm->e = b;
            gm->len = 0x78;
            break;
        case GMES_MES_TIMER:
            gMesTimerId = id;
            gm->state = a;
            gm->x = 160.0f;
            gm->y = 28.0f;
            break;
    }
    return id;
}

s32 Mp3GMesStatGet(void)
{
    s32 stat = 0, i;
    for (i = 0; i < GMES_MAX; i++) {
        if (gMesData[i].mesNo != GMES_MES_TIMER) {
            stat |= gMesData[i].stat;
        }
    }
    return stat;
}

/* GMesExec: once per MP3 frame (Mp3ObjMain) */
void Mp3GMesExec(void)
{
    s32 i, ret;
    for (i = 0; i < GMES_MAX; i++) {
        Mp3GMes *gm = &gMesData[i];
        if (gm->stat == 0) {
            continue;
        }
        switch (gm->mesNo) {
            case 3:
            case 4:
            case 5:
            case GMES_MES_MG_START:
            case 7:
            case 8:
            case 9:
                ret = GMesStart(gm);
                break;
            case 0x0E:
            case 0x0F:
            case 0x10:
            case GMES_MES_MG_FINISH:
            case 0x12:
            case 0x13:
            case 0x14:
                ret = GMesFinish(gm);
                break;
            case GMES_MES_MG_WINNER: ret = GMesWinner(gm); break;
            case GMES_MES_MG_WINNERS_2: ret = GMesWinners2(gm); break;
            case GMES_MES_MG_DRAW: ret = GMesDraw(gm); break;
            case GMES_MES_TIMER: ret = GMesTimer(gm); break;
            default: ret = 0; break;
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

void Mp3GMesInit(void)
{
    s32 i;
    for (i = 0; i < GMES_MAX; i++) {
        gMesData[i].stat = 0;
        gMesData[i].txtNum = 0;
    }
    gMesFont = gMesDraw = gMesDigit = NULL;
    gMesTimerId = -1;
}

