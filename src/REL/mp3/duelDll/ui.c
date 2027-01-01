/* MP3 Duel Mode: text (MP3's own duel messages in MP4 windows), the status panels, coins and hearts, the Dice
 * Block, roulettes, junction arrows, music. Message text: duelmes.inc (tools/mkduelmes.py from MP3's text). */
#include "duel.h"

typedef struct {
    u16 id;
    const char *text;
} DUELMES;

#define DMES(id, text) { id, text },
static const DUELMES duelMes[] = {
#include "duelmes.inc"
};
#undef DMES

#define DUEL_MES_NUM (sizeof(duelMes) / sizeof(duelMes[0]))

static s16 duelWin = -1;
static s16 duelWinPortrait = -2;
static char duelFmtBuf[1024];
static char duelNameBuf[2][32];

const char *DuelMesGet(s32 id)
{
    s32 lo = 0, hi = DUEL_MES_NUM - 1;

    while (lo <= hi) {
        s32 mid = (lo + hi) / 2;

        if (duelMes[mid].id == id) {
            return duelMes[mid].text;
        }
        if (duelMes[mid].id < id) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return "\x0B?\xFF";
}

/* MP4's code for an ASCII character (same table as the Deluxe Cruise / Bowser Mode text) */
static s32 DuelChr(s32 c)
{
    if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
        return c;
    }
    switch (c) {
        case ' ': return 0x10;
        case '\n': return 0x0A;
        case '.': return 0x85;
        case ',': return 0x82;
        case '!': return 0xC2;
        case '?': return 0xC3;
        case '\'': return 0x5C;
        case '-': return 0x3D;
        case ':': return 0x7B;
        case '(': return 0x5D;
        case ')': return 0x5E;
        case '/': return 0x5F;
        case '&': return 0x7E;
        case '+': return 0x3F;
    }
    return c;
}

/* ASCII -> MP4 text, appended */
char *DuelCat(char *dst, const char *src)
{
    while (*dst) {
        dst++;
    }
    while (*src) {
        *dst++ = DuelChr((u8)*src++);
    }
    *dst = 0;
    return dst;
}

char *DuelCatRaw(char *dst, const char *src)
{
    while (*dst) {
        dst++;
    }
    while (*src) {
        *dst++ = *src++;
    }
    *dst = 0;
    return dst;
}

char *DuelCatNum(char *dst, s32 num)
{
    char tmp[12];
    s32 i = 0, k;

    if (num < 0) {
        DuelCat(dst, "-");
        num = -num;
    }
    do {
        tmp[i++] = '0' + num % 10;
        num /= 10;
    } while (num && i < 11);
    while (*dst) {
        dst++;
    }
    for (k = i - 1; k >= 0; k--) {
        *dst++ = tmp[k];
    }
    *dst = 0;
    return dst;
}

static const char *duelCharName[8] = { "Mario", "Luigi", "Peach", "Yoshi", "Wario", "DK", "Daisy", "Waluigi" };

const char *DuelCharName(s32 player)
{
    char *buf = duelNameBuf[player & 1];
    s16 chr = DP(player)->character;
    const char *name = CharGuestNameGet(chr);

    buf[0] = 0;
    DuelCat(buf, (name != NULL) ? name : duelCharName[chr & 7]);
    return buf;
}

/* MP3's partner names 1F0A-1F15 without the page code */
const char *DuelPartnerNameGet(s32 id)
{
    const char *s = DuelMesGet(0x1F0A + id);

    return (s[0] == 0x0B) ? s + 1 : s;
}

/* ---- the host's window (Tumble's lines; MP4 window, portrait none) ---------------------------------- */

static void WinOpen(s32 portrait)
{
    if (duelWin >= 0 && duelWinPortrait == portrait) {
        return;
    }
    if (duelWin >= 0) {
        HuWinExAnimOut(duelWin);
        HuWinExCleanup(duelWin);
    }
    duelWin = HuWinExCreateStyled(-10000, 318, 500, 130, portrait, 0);
    duelWinPortrait = portrait;
    HuWinExAnimIn(duelWin);
}

void DuelWinClose(void)
{
    if (duelWin < 0) {
        return;
    }
    HuWinExAnimOut(duelWin);
    HuWinExCleanup(duelWin);
    duelWin = -1;
    duelWinPortrait = -2;
}

static void WinPadSet(s32 player)
{
    WindowData *win = &winData[duelWin];
    s32 i;

    win->active_pad = 0;
    for (i = 0; i < 2; i++) {
        if ((player < 0 || player == i) && !DuelIsCom(i)) {
            win->active_pad |= 1 << DP(i)->pad;
        }
    }
    if (win->active_pad == 0) {
        win->active_pad = 1 << DP(player < 0 ? 0 : player)->pad;
    }
}

static void ComKeys(s32 player, uintptr_t mess)
{
    s32 key[4] = { 0, 0, 0, 0 };
    s32 n, i;

    if (player >= 0 && !DuelIsCom(player)) {
        return;
    }
    if (player < 0 && (!DuelIsCom(0) || !DuelIsCom(1))) {
        return;
    }
    key[DP(player < 0 ? 0 : player)->pad & 3] = PAD_BUTTON_A;
    n = HuWinKeyWaitNumGet(mess);
    HuWinComKeyReset();
    for (i = 0; i < n; i++) {
        HuWinComKeyWait(key[0], key[1], key[2], key[3], 40);
    }
}

static void InsSet(const char *a0, const char *a1)
{
    if (a0 != NULL) {
        HuWinInsertMesSet(duelWin, (uintptr_t)a0, 0);
    }
    if (a1 != NULL) {
        HuWinInsertMesSet(duelWin, (uintptr_t)a1, 1);
    }
}

/* a message for a player (-1: both); waits for A (COM: by itself) */
void DuelMesText(s32 player, const char *text, const char *a0, const char *a1)
{
    WinOpen(DUEL_PORTRAIT_NONE);
    WinPadSet(player);
    InsSet(a0, a1);
    HuWinMesSet(duelWin, (uintptr_t)text);
    ComKeys(player, (uintptr_t)text);
    HuWinMesWait(duelWin);
    HuWinComKeyReset();
}

void DuelMesId(s32 player, s32 id, const char *a0, const char *a1)
{
    DuelMesText(player, DuelMesGet(id), a0, a1);
}

void DuelMes(s32 portrait, const char *text)
{
    DuelMesText(DCUR(), text, NULL, NULL);
}

/* a choice (choices marked 0x0F in the text). COM: comPick (moves down that many, then A). -1 = B */
s32 DuelChoiceText(s32 player, const char *text, s32 comPick, const char *a0, const char *a1)
{
    s32 c;

    WinOpen(DUEL_PORTRAIT_NONE);
    WinPadSet(player);
    InsSet(a0, a1);
    HuWinMesSet(duelWin, (uintptr_t)text);
    if (player >= 0 && DuelIsCom(player)) {
        s32 key[4] = { 0, 0, 0, 0 };
        s32 pad = DP(player)->pad & 3;
        s32 i;

        HuWinComKeyReset();
        key[pad] = 0;
        HuWinComKeyWait(key[0], key[1], key[2], key[3], 40);
        for (i = 0; i < comPick; i++) {
            key[pad] = PAD_BUTTON_DOWN;
            HuWinComKeyWait(key[0], key[1], key[2], key[3], 12);
        }
        key[pad] = PAD_BUTTON_A;
        HuWinComKeyWait(key[0], key[1], key[2], key[3], 20);
    }
    c = HuWinChoiceGet(duelWin, 0);
    HuWinComKeyReset();
    return c;
}

s32 DuelChoiceId(s32 player, s32 id, s32 comPick, const char *a0, const char *a1)
{
    return DuelChoiceText(player, DuelMesGet(id), comPick, a0, a1);
}

s32 DuelChoice(s32 player, s32 portrait, const char *text, s32 comPick)
{
    return DuelChoiceText(player, text, comPick, NULL, NULL);
}

/* ASCII text in the host window */
void DuelSay(s32 player, const char *ascii)
{
    duelFmtBuf[0] = 0x0B;
    duelFmtBuf[1] = 0;
    DuelCat(duelFmtBuf, ascii);
    DuelCat(duelFmtBuf, "\xFF");
    DuelMesText(player, duelFmtBuf, NULL, NULL);
}

char *DuelFmt(const char *text, const char *a0, const char *a1)
{
    strcpy(duelFmtBuf, text);
    return duelFmtBuf;
}

/* ---- status panels (MP3: face, heart pieces, coins, the two partners with stamina / attack) -------------- */

static s16 statWin[2] = { -1, -1 };
static char statText[2][160];
static BOOL statOn;

void DuelStatusCreate(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        statWin[i] = HuWinCreate(i == 0 ? 16.0f : 360.0f, 20.0f, 264, 96, 0);
        HuWinMesSpeedSet(statWin[i], 0);
        HuWinBGTPLvlSet(statWin[i], 0.7f);
        HuWinMesPalSet(statWin[i], 1, i == 0 ? 0x60 : 0xFF, i == 0 ? 0xB0 : 0x50, i == 0 ? 0xFF : 0x50);
        HuWinDrawNoSet(statWin[i], 63);
    }
    statOn = TRUE;
    DuelStatusUpdate();
}

void DuelStatusKill(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (statWin[i] >= 0) {
            HuWinKill(statWin[i]);
        }
        statWin[i] = -1;
    }
    statOn = FALSE;
}

void DuelStatusUpdate(void)
{
    s32 i, k;

    if (!statOn) {
        return;
    }
    for (i = 0; i < 2; i++) {
        MP3DUELPLAYER *p = DP(i);
        char *t = statText[i];

        t[0] = 0x0B;
        t[1] = 0x1E;
        t[2] = i == 0 ? 0x03 : 0x04; /* blue corner / red corner */
        t[3] = 0;
        DuelCatRaw(t, DuelCharName(i));
        DuelCat(t, "\x1E\x08  Hearts ");
        DuelCatNum(t, p->star);
        DuelCat(t, "  \x0E\x13");
        DuelCatNum(t, p->coin);
        for (k = 0; k < 2; k++) {
            DuelCat(t, k ? "\nBack:  " : "\nFront: ");
            if (p->p.id[k] < 0) {
                DuelCat(t, "-");
                continue;
            }
            DuelCatRaw(t, DuelPartnerNameGet(p->p.id[k]));
            DuelCat(t, " ");
            DuelCatNum(t, p->p.hp[k]);
            DuelCat(t, "/");
            DuelCatNum(t, p->p.power[k]);
            if (p->p.up[k] == 2) {
                DuelCat(t, "+");
            }
        }
        HuWinMesSet(statWin[i], (uintptr_t)t);
    }
}

void DuelStatusShow(BOOL on)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (statWin[i] < 0) {
            continue;
        }
        if (on) {
            HuWinDispOn(statWin[i]);
        } else {
            HuWinDispOff(statWin[i]);
        }
    }
}

/* func_800E14D8 + func_800F7378: coins with the count shown */
void DuelCoinAdd(s32 player, s32 coins)
{
    MP3DUELPLAYER *p = DP(player);
    s32 i, n = (coins < 0) ? -coins : coins;
    s32 step = (n > 20) ? n / 20 : 1;

    for (i = 0; i < n; i += step) {
        s32 d = (n - i < step) ? n - i : step;

        p->coin += (coins < 0) ? -d : d;
        if (p->coin < 0) {
            p->coin = 0;
        }
        if (p->coin > 999) {
            p->coin = 999;
        }
        HuAudFXPlay(coins < 0 ? 0x0F : 0x07);
        DuelStatusUpdate();
        HuPrcSleep(3);
    }
    if (p->coin > p->maxCoin) {
        p->maxCoin = p->coin;
    }
}

void DuelHeartAdd(s32 player, s32 hearts)
{
    MP3DUELPLAYER *p = DP(player);

    p->star += hearts;
    if (p->star < 0) {
        p->star = 0;
    }
    if (p->star > 99) {
        p->star = 99;
    }
    DuelStatusUpdate();
}

/* ---- Dice Block (MP3 func_800DB148: 1-10; the Piranha Plant's 1-3) ---------------------------------- */

static s16 stepMdl[2] = { -1, -1 };

void DuelStepCountShow(s32 player, s32 num)
{
    Vec pos;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (stepMdl[i] >= 0) {
            Hu3DModelKill(stepMdl[i]);
            stepMdl[i] = -1;
        }
    }
    if (num <= 0) {
        return;
    }
    DuelPlayerPosGet(player, &pos);
    if (num >= 10) {
        stepMdl[0] = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_BOARD, 0x0C + num / 10));
        stepMdl[1] = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_BOARD, 0x0C + num % 10));
    } else {
        stepMdl[0] = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_BOARD, 0x0C + num));
    }
    for (i = 0; i < 2; i++) {
        if (stepMdl[i] < 0) {
            continue;
        }
        Hu3DModelCameraSet(stepMdl[i], 1);
        Hu3DModelLayerSet(stepMdl[i], 2);
        Hu3DModelPosSet(stepMdl[i], pos.x + ((stepMdl[1] >= 0) ? (i ? 45.0f : -45.0f) : 0.0f), pos.y + 300.0f, pos.z);
    }
}

void DuelStepCountMove(s32 player)
{
    Vec pos;
    s32 i;

    DuelPlayerPosGet(player, &pos);
    for (i = 0; i < 2; i++) {
        if (stepMdl[i] >= 0) {
            Hu3DModelPosSet(stepMdl[i], pos.x + ((stepMdl[1] >= 0) ? (i ? 45.0f : -45.0f) : 0.0f), pos.y + 300.0f, pos.z);
        }
    }
}

s32 DuelDiceRoll(s32 player, s32 maxRoll)
{
    Vec pos;
    s16 dice;
    s32 value = 1, t = 0, comWait = 40 + DuelRand(40);
    s32 snd;

    DuelPlayerPosGet(player, &pos);
    dice = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_BOARD, maxRoll <= 3 ? 0x1A : 0x18));
    if (dice >= 0) {
        Hu3DModelCameraSet(dice, 1);
        Hu3DModelLayerSet(dice, 2);
        Hu3DModelAttrSet(dice, HU3D_MOTATTR_PAUSE);
        Hu3DModelPosSet(dice, pos.x, pos.y + 330.0f, pos.z);
    }
    HuAudFXPlay(0x302);
    snd = HuAudFXPlay(0x300);
    while (TRUE) {
        if ((t & 3) == 0) {
            value = DuelRand(maxRoll) + 1;
            if (dice >= 0) {
                Hu3DMotionTimeSet(dice, value - 0.5f);
            }
        }
        if (dice >= 0) {
            Hu3DModelRotSet(dice, 0.0f, t * 6.0f, 0.0f);
        }
        t++;
        if (DuelIsCom(player) ? (t > comWait) : (t > 10 && (HuPadBtnDown[DP(player)->pad] & PAD_BUTTON_A))) {
            break;
        }
        HuPrcVSleep();
    }
    HuAudFXStop(snd);
    /* the hit: jump up into the block */
    DuelPlayerMot(player, DUEL_MOT_JUMP, FALSE);
    HuPrcSleep(10);
    HuAudFXPlay(0x303);
    HuAudFXPlay(0x30C);
    if (dice >= 0) {
        Hu3DModelRotSet(dice, 0.0f, 0.0f, 0.0f);
    }
    HuPrcSleep(20);
    if (dice >= 0) {
        Hu3DModelKill(dice);
    }
    DuelPlayerMot(player, DUEL_MOT_IDLE, TRUE);
    return value;
}

/* ---- banner (MP3 func_800EB140 window at the top) ------------------------------------------------- */

void DuelBanner(const char *text, s32 time)
{
    s16 win = HuWinCreate(-10000, 160, 400, 64, 1);

    HuWinMesSpeedSet(win, 0);
    HuWinAttrSet(win, 0x800);
    HuWinMesSet(win, (uintptr_t)text);
    HuPrcSleep(time);
    HuWinKill(win);
}

/* ---- text roulette: the names light up in turn; A stops (COM: comPick) --------------------------------- */

s32 DuelRoulette(s32 player, const char **items, s32 num, s32 speed, s32 comPick)
{
    s16 win;
    static char buf[512];
    s32 cur = 0, t = 0, i, stop = -1, slow = 0;

    win = HuWinCreate(-10000, 150, 360, 40 + num * 26, 0);
    HuWinMesSpeedSet(win, 0);
    while (TRUE) {
        buf[0] = 0x0B;
        buf[1] = 0;
        for (i = 0; i < num; i++) {
            char *e = buf + strlen(buf);

            if (i == cur) {
                e[0] = 0x1E;
                e[1] = 0x07;
                e[2] = 0;
            }
            DuelCatRaw(buf, items[i]);
            if (i == cur) {
                DuelCat(buf, "\x1E\x08");
            }
            if (i + 1 < num) {
                DuelCat(buf, "\n");
            }
        }
        HuWinMesSet(win, (uintptr_t)buf);
        HuPrcSleep(speed + slow);
        if (stop >= 0) {
            if (cur == stop || slow > 24) {
                break;
            }
            slow += 2;
        }
        cur = (cur + 1) % num;
        HuAudFXPlay(0);
        t += speed;
        if (stop < 0) {
            if (DuelIsCom(player)) {
                if (t > 60 && cur == ((comPick >= 0) ? (comPick + num - 3) % num : cur)) {
                    stop = (comPick >= 0) ? comPick : (cur + 3) % num;
                }
            } else if (t > 20 && (HuPadBtn[DP(player)->pad] & PAD_BUTTON_A)) {
                stop = (cur + 2 + DuelRand(2)) % num; /* the roulette coasts on a little */
            }
        }
    }
    HuAudFXPlay(2);
    HuPrcSleep(40);
    HuWinKill(win);
    return cur;
}

/* ---- junction arrows ---------------------------------------------------------------------------------- */

static s32 arrowNum;
static Vec arrowFrom, arrowTo[4];
static s32 arrowCur;
static s16 arrowMdl = -1;

static void ArrowDraw(HU3DMODEL *model, Mtx mtx)
{
    GXColor col;
    s32 i;

    if (arrowNum <= 0) {
        return;
    }
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    for (i = 0; i < arrowNum; i++) {
        float dx = arrowTo[i].x - arrowFrom.x;
        float dz = arrowTo[i].z - arrowFrom.z;
        float len = sqrtf(dx * dx + dz * dz);
        float ux, uz, px, pz, bx, bz;

        if (len < 1.0f) {
            continue;
        }
        ux = dx / len;
        uz = dz / len;
        px = -uz;
        pz = ux;
        bx = arrowFrom.x + ux * 170.0f;
        bz = arrowFrom.z + uz * 170.0f;
        col.r = 0xFF;
        col.g = (i == arrowCur) ? 0xE0 : 0xFF;
        col.b = (i == arrowCur) ? 0x00 : 0xFF;
        col.a = (i == arrowCur) ? 0xFF : 0xA0;
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
        GXPosition3f32(bx + ux * 110.0f, arrowFrom.y + 5.0f, bz + uz * 110.0f);
        GXPosition3f32(bx + px * 60.0f, arrowFrom.y + 5.0f, bz + pz * 60.0f);
        GXPosition3f32(bx - px * 60.0f, arrowFrom.y + 5.0f, bz - pz * 60.0f);
        GXEnd();
    }
}

s32 DuelArrowPick(s32 player, s32 num, Vec *to, s32 comPick, BOOL cancelOk)
{
    s32 i, t = 0;

    if (arrowMdl < 0) {
        arrowMdl = Hu3DHookFuncCreate(ArrowDraw);
        Hu3DModelCameraSet(arrowMdl, 1);
        Hu3DModelLayerSet(arrowMdl, 2);
    }
    DuelPlayerPosGet(player, &arrowFrom);
    for (i = 0; i < num && i < 4; i++) {
        arrowTo[i] = to[i];
    }
    arrowNum = (num > 4) ? 4 : num;
    arrowCur = 0;
    while (TRUE) {
        HuPrcVSleep();
        t++;
        if (DuelIsCom(player)) {
            if (t == 30 && comPick != arrowCur) {
                arrowCur = (comPick >= 0 && comPick < arrowNum) ? comPick : arrowCur;
                HuAudFXPlay(0);
            }
            if (t > 50) {
                break;
            }
            continue;
        } else {
            s32 pad = DP(player)->pad;
            float sx = HuPadStkX[pad], sy = HuPadStkY[pad];

            if (sx * sx + sy * sy > 40.0f * 40.0f) {
                /* screen direction -> the arrow pointing closest to it (camera looks down -z, x right) */
                float best = -2.0f;
                s32 pick = arrowCur;

                for (i = 0; i < arrowNum; i++) {
                    float dx = arrowTo[i].x - arrowFrom.x;
                    float dz = arrowTo[i].z - arrowFrom.z;
                    float len = sqrtf(dx * dx + dz * dz + 1.0f);
                    float d = (dx * sx - dz * sy) / (len * sqrtf(sx * sx + sy * sy));

                    if (d > best) {
                        best = d;
                        pick = i;
                    }
                }
                if (pick != arrowCur) {
                    arrowCur = pick;
                    HuAudFXPlay(0);
                }
            }
            if (HuPadBtnDown[pad] & PAD_TRIGGER_R) {
                arrowNum = 0;
                DuelViewMap(player);
                arrowNum = (num > 4) ? 4 : num;
            }
            if (HuPadBtnDown[pad] & PAD_BUTTON_A) {
                break;
            }
            if (cancelOk && (HuPadBtnDown[pad] & PAD_BUTTON_B)) {
                arrowNum = 0;
                return -1;
            }
        }
    }
    HuAudFXPlay(2);
    arrowNum = 0;
    return arrowCur;
}

/* ---- music and sounds ------------------------------------------------------------------------------ */

static s32 duelStream = -1;
static s32 duelSeq = -1;

/* MP3 songs are MP4 streams 0x100 + song (mk_mp3mus.py); without the track: mp4Song */
void DuelSeqPlay(s32 song, s32 mp4Song)
{
    DuelSeqStop();
    if (song >= 0) {
        duelStream = HuAudSStreamPlay(0x100 + song);
        if (duelStream >= 0) {
            return;
        }
    }
    if (mp4Song >= 0) {
        duelSeq = HuAudSeqPlay(mp4Song);
    }
}

void DuelSeqStop(void)
{
    if (duelStream >= 0) {
        HuAudSStreamFadeOut(duelStream, 500);
        duelStream = -1;
    }
    if (duelSeq >= 0) {
        HuAudSeqFadeOut(duelSeq, 500);
        duelSeq = -1;
    }
}

s32 DuelFX(s32 mp3Id, s32 mp4Id)
{
    s32 se = Mp7SndSeGet(mp3Id);

    if (se < 0) {
        se = mp4Id;
    }
    return (se >= 0) ? HuAudFXPlay(se) : -1;
}
