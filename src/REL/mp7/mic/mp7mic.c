/* MP7 port: MP7's microphone library (HuMC*) played with the controller. See include/mp7/mp7mic.h.
 *
 * Not built on its own (this folder is not a game folder): a mic game's folder has a one-line
 * m7NN_mic.c that #includes this file, so the game's REL carries its own copy.
 *
 * How MP7's mic games talk to the library (checked in MP7's main.dol, mic.c, no-mic mode):
 * - HuMCListenerCreate(ctx, cb, pad) listens for the whole turn; every recognised word calls cb.
 * - HuMCContextCallbackSet(ctx, cb) listens for one word and calls cb once.
 * - HuMCSelWinCreate / HuMCSelWinItemSet(mesBase, n, pad) say which words are allowed right now
 *   (MP7 message dir 0x2D, word i = mesBase + i) and whose controller answers.
 * - cb gets an MP7 HUMC_RESPONSE: result 0, *itemP = the word's number in that list.
 * Here a word is answered by its button (mp7mic_text.h), shown in a small window, instead of
 * MP7's "hold R, pick a word from a menu". */
#include "mp7/mp7compat.h"
#include "mp7/mp7mic.h"
#include "mp7/mp7charmap.h"
#include "game/window.h"
#include "game/sprite.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/object.h"
#include "game/chrman.h"
#include "game/hsfman.h"
#include "string.h"

enum {
    MP7MIC_KEY_NONE,
    MP7MIC_KEY_A,
    MP7MIC_KEY_B,
    MP7MIC_KEY_X,
    MP7MIC_KEY_Y,
    MP7MIC_KEY_L,
    MP7MIC_KEY_R,
    MP7MIC_KEY_SU, /* Control Stick pushed up (newly) */
    MP7MIC_KEY_SD,
    MP7MIC_KEY_SL,
    MP7MIC_KEY_SR,
    MP7MIC_KEY_AIM /* numbers 1-9: aim with the stick like a number pad, A fires */
};

#include "mp7/mp7mic_text.h"

#define MC_RESP_MAX 16
#define MC_ITEM_MAX 10
#define MC_COOL_TIME 12 /* frames between two words (MP7 waited 10 frames after each pick) */
#define MC_TEXT_MAX 200

#define MC_SEL_IDLE 0
#define MC_SEL_LISTEN 1
#define MC_SEL_EXIT 2

static MP7MCRESP mcResp[MC_RESP_MAX];
static s16 mcRespItem[MC_RESP_MAX];
static s32 mcRespNum;
static s32 mcRespRead;
static MP7MCRESP mcRespOut;

static HUPROCESS *mcProc;
static MP7MCCALLBACK mcCallback; /* answers go here */
static MP7MCCALLBACK mcListenCb;
static s32 mcListenOn;
static u8 mcListenPad;

static struct {
    s32 on;       /* HuMCSelWinCheck */
    s16 win;      /* MP4 window, -1 none */
    s16 mode;     /* MC_SEL_* */
    s16 pad;
    s16 num;
    u32 mesBase;
    float x, y;
    s32 shown;
    s32 cool;
    s32 aim;      /* 0-8 while aiming */
    s32 textAim;  /* aim the text was made for */
    char text[MC_TEXT_MAX];
    s16 grp;      /* v17z288: sprite group of our window when made (is the slot still ours?) */
} mcSel = { 0, -1 }; /* v17z288: win -1. Zero meant window 0: HuMCSelWinCreate/ItemSet killed the
                        game's own message window 0 (Clock Watchers: game texts then went into the
                        small word window in the corner, one word at a time, waiting for A) */

/* Control Stick directions newly pushed this frame, per pad: bit 0 up, 1 down, 2 left, 3 right */
static u8 mcStkHeld[4];
static u8 mcStkDown[4];

static void McProcMain(void);

/* ---- responses ---- */

static void McRespWrite(s16 result, s16 item)
{
    MP7MCRESP *r;
    s32 i;

    /* v17z233: a listener stays on for a whole turn (Wheel of Woe, Mathemortician, Number
       Crunchers) and the queue was only emptied when listening started, so after 16 words every
       later word came out as result -1 ("nothing heard") and the game stopped reacting. Start
       over once everything written has been read. */
    if (mcRespRead >= mcRespNum) {
        mcRespNum = 0;
        mcRespRead = 0;
    }
    i = mcRespNum;
    if (i >= MC_RESP_MAX) {
        i = MC_RESP_MAX - 1;
    }
    else {
        mcRespNum++;
    }
    r = &mcResp[i];
    memset(r, 0, sizeof(MP7MCRESP));
    r->result = result;
    if (result == 0) {
        mcRespItem[i] = item;
        r->conf = 10000;
        r->nbrWords = 1;
        r->itemP = &mcRespItem[i];
        r->val = item + 1;
    }
    else {
        r->conf = 0;
        r->nbrWords = 0;
        r->itemP = NULL;
        r->val = -1;
    }
}

static MP7MCRESP *McRespNext(void)
{
    if (mcRespNum > mcRespRead) {
        mcRespOut = mcResp[mcRespRead];
        mcRespRead++;
    }
    else {
        memset(&mcRespOut, 0, sizeof(MP7MCRESP));
        mcRespOut.result = -1;
        mcRespOut.conf = 0xFFFF;
        mcRespOut.val = -1;
        mcRespRead = mcRespNum;
    }
    return &mcRespOut;
}

static void McRespReset(void)
{
    mcRespNum = 0;
    mcRespRead = 0;
}

/* ---- the word window ---- */

static void McWinKill(void)
{
    if (mcSel.win >= 0 && mcSel.win < 32 && winData[mcSel.win].group == mcSel.grp && mcSel.grp >= 0) {
        HuWinKill(mcSel.win);
    }
    mcSel.win = -1;
    mcSel.shown = 0;
}

static s32 McWordNo(s32 i)
{
    u32 mess = mcSel.mesBase + i;

    if ((mess >> 16) != 0x2D || (mess & 0xFFFF) >= MP7MIC_WORD_NUM) {
        return -1;
    }
    return mess & 0xFFFF;
}

static s32 McAimMode(void)
{
    s32 w = McWordNo(0);
    return w >= 0 && mp7MicWordKey[w][0] == MP7MIC_KEY_AIM;
}

static void McCat(char *dst, const char *src)
{
    s32 n = strlen(dst);
    while (*src && n < MC_TEXT_MAX - 1) {
        dst[n++] = *src++;
    }
    dst[n] = 0;
}

static const char *McKeyIcon(s32 key)
{
    switch (key) {
        case MP7MIC_KEY_A: return "\x0E\x03";
        case MP7MIC_KEY_B: return "\x0E\x04";
        case MP7MIC_KEY_X: return "\x0E\x05";
        case MP7MIC_KEY_Y: return "\x0E\x06";
        case MP7MIC_KEY_L: return "\x0E\x09";
        case MP7MIC_KEY_R: return "\x0E\x07";
        case MP7MIC_KEY_SU: return "\x0E\x01" "Up";
        case MP7MIC_KEY_SD: return "\x0E\x01" "Down";
        case MP7MIC_KEY_SL: return "\x0E\x01" "Left";
        case MP7MIC_KEY_SR: return "\x0E\x01" "Right";
    }
    return "";
}

/* v17z233: a game can say which number sits in which cell of its 3 x 3 grid as seen on screen
   (Mathemortician's numbers are shuffled every turn). MP7MIC_AIM_MAP(cell) gets the cell (0 top
   left .. 8 bottom right) and returns the word for it (number - 1), or -1 when it cannot tell. */
#ifdef MP7MIC_AIM_MAP
extern s32 MP7MIC_AIM_MAP(s32 cell);
#endif

static s32 McAimWord(s32 cell)
{
    s32 w = -1;
#ifdef MP7MIC_AIM_MAP
    w = MP7MIC_AIM_MAP(cell);
#endif
    if (w < 0 || w > 8) {
        w = cell;
    }
    return w;
}

static void McTextMake(char *out, s32 aim)
{
    s32 i, w, key;
    char num[4];

    out[0] = 0;
#ifdef MP7MIC_AIM_MAP
    if (McAimMode()) {
        /* the grid as it looks on screen, the aimed number in brackets; the stick picks the cell */
        McCat(out, "\x0E\x01" "\x10" "Aim" "\x10\x10" "\x0E\x03" "\x10" "Fire");
        for (i = 0; i < 9; i++) {
            McCat(out, (i % 3 == 0) ? "\x0A" : "\x10");
            num[0] = (i == aim) ? '[' : '\x10';
            num[1] = '1' + McAimWord(i);
            num[2] = (i == aim) ? ']' : '\x10';
            num[3] = 0;
            McCat(out, num);
        }
        return;
    }
#endif
    if (McAimMode()) {
        num[0] = '1' + McAimWord(aim);
        num[1] = 0;
        McCat(out, "\x0E\x01" "\x10" "Aim" "\x0A" "\x0E\x03" "\x10" "Fire" "\x10" "at" "\x10");
        McCat(out, num);
        return;
    }
    for (i = 0; i < mcSel.num; i++) {
        w = McWordNo(i);
        if (w < 0) {
            continue;
        }
        key = mp7MicWordKey[w][0];
        /* the stick also answers L/R words; the window shows the button */
        if (out[0]) {
            McCat(out, "\x0A");
        }
        McCat(out, McKeyIcon(key));
        McCat(out, "\x10");
        McCat(out, mp7MicWordText[w]);
    }
}

static void McWinMake(void)
{
    float size[2];
    float x, y;

    McWinKill();
    McTextMake(mcSel.text, McAimMode() ? 7 : 0); /* widest digit case for the size */
    if (mcSel.text[0] == 0) {
        return;
    }
    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(mcSel.text));
    if (mcSel.x == -10000.0f) {
        x = 16.0f;
    }
    else if (mcSel.x == -10001.0f) {
        x = 560.0f - size[0] * 0.8f;
    }
    else {
        x = mcSel.x;
    }
    if (mcSel.y == -10002.0f) {
        y = 40.0f;
    }
    else if (mcSel.y == -10003.0f) {
        y = 440.0f - size[1] * 0.8f;
    }
    else {
        y = mcSel.y;
    }
    mcSel.win = HuWinCreate(x, y, size[0], size[1], 0);
    if (mcSel.win < 0) {
        return;
    }
    mcSel.grp = winData[mcSel.win].group;
    HuWinScaleSet(mcSel.win, 0.8f, 0.8f);
    HuWinMesSpeedSet(mcSel.win, 0);
    HuWinDispOff(mcSel.win);
    mcSel.textAim = -1;
}

static void McWinShow(s32 on)
{
    if (mcSel.win >= 0 && (mcSel.win >= 32 || winData[mcSel.win].group != mcSel.grp)) {
        mcSel.win = -1; /* the slot was freed and handed to another window: not ours to write */
        mcSel.shown = 0;
    }
    if (mcSel.win < 0) {
        return;
    }
    if (on) {
        if (McAimMode()) {
            /* rebuilt every frame: the aim moves and the game can shuffle its numbers */
            static char aimText[MC_TEXT_MAX];
            McTextMake(aimText, mcSel.aim);
            if (strcmp(aimText, mcSel.text) != 0 || mcSel.textAim != mcSel.aim) {
                strcpy(mcSel.text, aimText);
                mcSel.textAim = mcSel.aim;
                HuWinMesSet(mcSel.win, PPC_MES_PTR(mcSel.text));
            }
        }
        else if (!mcSel.shown) {
            McTextMake(mcSel.text, mcSel.aim);
            HuWinMesSet(mcSel.win, PPC_MES_PTR(mcSel.text));
        }
        if (!mcSel.shown) {
            HuWinDispOn(mcSel.win);
        }
        mcSel.shown = 1;
    }
    else {
        if (mcSel.shown) {
            HuWinDispOff(mcSel.win);
        }
        mcSel.shown = 0;
    }
}

/* ---- controller ---- */

static void McStkUpdate(void)
{
    s32 i, x, y;
    u8 held, now;

    for (i = 0; i < 4; i++) {
        x = HuPadStkX[i];
        y = HuPadStkY[i];
        held = mcStkHeld[i];
        now = 0;
        /* push past 48, let go below 24 */
        if (y >= 48 || (y >= 24 && (held & 1))) {
            now |= 1;
        }
        if (y <= -48 || (y <= -24 && (held & 2))) {
            now |= 2;
        }
        if (x <= -48 || (x <= -24 && (held & 4))) {
            now |= 4;
        }
        if (x >= 48 || (x >= 24 && (held & 8))) {
            now |= 8;
        }
        mcStkDown[i] = now & ~held;
        mcStkHeld[i] = now;
    }
}

static s32 McKeyDown(s32 key, s32 pad)
{
    u16 btn = HuPadBtnDown[pad];

    switch (key) {
        case MP7MIC_KEY_A: return (btn & PAD_BUTTON_A) != 0;
        case MP7MIC_KEY_B: return (btn & PAD_BUTTON_B) != 0;
        case MP7MIC_KEY_X: return (btn & PAD_BUTTON_X) != 0;
        case MP7MIC_KEY_Y: return (btn & PAD_BUTTON_Y) != 0;
        case MP7MIC_KEY_L: return (btn & PAD_TRIGGER_L) != 0;
        case MP7MIC_KEY_R: return (btn & PAD_TRIGGER_R) != 0;
        case MP7MIC_KEY_SU: return (mcStkDown[pad] & 1) != 0;
        case MP7MIC_KEY_SD: return (mcStkDown[pad] & 2) != 0;
        case MP7MIC_KEY_SL: return (mcStkDown[pad] & 4) != 0;
        case MP7MIC_KEY_SR: return (mcStkDown[pad] & 8) != 0;
    }
    return 0;
}

static s32 McAimGet(s32 pad)
{
    s32 x = HuPadStkX[pad];
    s32 y = HuPadStkY[pad];
    s32 col = 1, row = 1;
    s32 ax = (x < 0) ? -x : x;
    s32 ay = (y < 0) ? -y : y;

    /* batch-1214: eight equal 45-degree slices (Kyle: diagonals were hard to hit, both axes had
       to pass 40 of ~72, a narrow corner of the gate). Outside a dead zone of 28, an axis counts
       when it is at least tan(22.5) = 0.41 of the other one. */
    if (ax * ax + ay * ay < 28 * 28) {
        return 4;
    }
    if (ax * 100 >= ay * 41) {
        col = (x < 0) ? 0 : 2;
    }
    if (ay * 100 >= ax * 41) {
        row = (y > 0) ? 0 : 2;
    }
    return row * 3 + col;
}

/* the word whose button was pressed this frame, or -1 */
static s32 McPickGet(void)
{
    s32 pad = mcSel.pad & 3;
    s32 i, w;

    if (McAimMode()) {
        mcSel.aim = McAimGet(pad);
        if (HuPadBtnDown[pad] & PAD_BUTTON_A) {
            i = McAimWord(mcSel.aim); /* v17z233: the number shown in the aimed cell */
            return (i < mcSel.num) ? i : -1;
        }
        return -1;
    }
    for (i = 0; i < mcSel.num; i++) {
        w = McWordNo(i);
        if (w < 0) {
            continue;
        }
        if (McKeyDown(mp7MicWordKey[w][0], pad) || McKeyDown(mp7MicWordKey[w][1], pad)) {
            return i;
        }
    }
    return -1;
}

static void McAnswer(s16 item)
{
    MP7MCCALLBACK cb = mcCallback;

    McRespWrite(0, item);
    mcSel.cool = MC_COOL_TIME;
    if (!mcListenOn) {
        /* one word only (HuMCContextCallbackSet): the window goes away like MP7's */
        mcSel.mode = MC_SEL_EXIT;
    }
    if (cb != NULL) {
        cb(McRespNext());
    }
}

static void McProcMain(void)
{
    s32 item;

    while (1) {
        McStkUpdate();
        if (mcSel.on) {
            if (mcSel.mode == MC_SEL_IDLE && mcListenOn) {
                /* MP7 waited for R before listening; here the listener is always ready */
                mcCallback = mcListenCb;
                McRespReset();
                mcSel.mode = MC_SEL_LISTEN;
            }
            if (mcSel.mode == MC_SEL_LISTEN) {
                if (omUPauseFlag + omPauseChk() != 0) {
                    McWinShow(0);
                }
                else {
                    if (mcSel.win < 0) {
                        McWinMake();
                    }
                    if (mcSel.cool > 0) {
                        mcSel.cool--;
                        if (McAimMode()) {
                            mcSel.aim = McAimGet(mcSel.pad & 3);
                        }
                    }
                    else {
                        item = McPickGet();
                        if (item >= 0) {
                            McAnswer(item);
                        }
                    }
                    if (mcSel.on && mcSel.mode == MC_SEL_LISTEN) {
                        McWinShow(1);
                    }
                }
            }
            if (mcSel.on && mcSel.mode == MC_SEL_EXIT) {
                McWinShow(0);
                mcSel.mode = MC_SEL_IDLE;
            }
        }
        HuPrcVSleep();
    }
}

static void McProcStart(void)
{
    if (mcProc == NULL) {
        if (omwatchproc != NULL) {
            mcProc = HuPrcChildCreate(McProcMain, 65000, 0x8000, 0, omwatchproc); /* answers run the game's recompiled callbacks */
        }
        else {
            mcProc = HuPrcCreate(McProcMain, 65000, 0x8000, 0);
        }
        HuPrcSetStat(mcProc, PROCESS_STAT_PAUSE_EN | PROCESS_STAT_UPAUSE_EN);
    }
}

/* ---- MP7 API ---- */

s32 HuMCInit(s16 lang)
{
    HuWinInit(1);
    mcSel.win = -1;
    McRespReset();
    memset(mcStkHeld, 0, sizeof(mcStkHeld));
    memset(mcStkDown, 0, sizeof(mcStkDown));
    McProcStart();
    return 0;
}

void HuMCClose(void)
{
    HuMCListenerKill();
    HuMCSelWinKill();
    if (mcProc != NULL && mcProc != HuPrcCurrentGet()) {
        HuPrcKill(mcProc);
        mcProc = NULL;
    }
    mcCallback = NULL;
}

/* no-mic mode: MP7 has no contexts then either (-1) */
s16 HuMCContextCreate(char *path)
{
    return -1;
}

void HuMCContextKill(s16 ctxId)
{
}

void HuMCConfThresholdSet(s32 threshold)
{
}

s32 HuMCContextCallbackSet(s16 ctxId, MP7MCCALLBACK cb)
{
    if (mcSel.on) {
        if (cb != NULL) {
            mcCallback = cb;
        }
        McRespReset();
        mcSel.mode = MC_SEL_LISTEN;
    }
    return 0;
}

s32 HuMCResponseGet(void)
{
    MP7MCRESP *r;

    if (!mcSel.on) {
        return -1;
    }
    if (mcSel.mode != MC_SEL_IDLE) {
        mcSel.mode = MC_SEL_EXIT;
    }
    if (mcRespRead >= mcRespNum) {
        return -1;
    }
    r = &mcResp[mcRespRead];
    if (r->nbrWords == 0) {
        return -1;
    }
    return r->val;
}

s32 HuMCButtonGet(void)
{
    return 0;
}

s32 HuMCProbe(s32 chan)
{
    return -3; /* MIC_RESULT_NOCARD */
}

/* 2 = MP7's no-microphone (window) mode: every mic game has its own code for it */
s32 HuMCMicGet(void)
{
    return 2;
}

s32 HuMCMicSaveGet(void)
{
    return 2;
}

void HuMCSelWinCreate(float posX, float posY)
{
    McWinKill();
    mcSel.on = 1;
    mcSel.mode = MC_SEL_IDLE;
    mcSel.x = posX;
    mcSel.y = posY;
    mcSel.num = 0;
    mcSel.mesBase = 0;
    mcSel.cool = 0;
    mcSel.aim = 4;
    McProcStart();
}

void HuMCSelWinKill(void)
{
    McWinKill();
    mcSel.on = 0;
    mcSel.mode = MC_SEL_IDLE;
}

s16 HuMCSelWinItemSet(u32 mesBase, s16 numItem, s16 padNo)
{
    if (!mcSel.on) {
        return -1;
    }
    if (numItem > MC_ITEM_MAX) {
        numItem = MC_ITEM_MAX;
    }
    McWinKill();
    mcSel.mesBase = mesBase;
    mcSel.num = numItem;
    mcSel.pad = padNo;
    mcSel.aim = 4;
    McWinMake();
    return mcSel.win;
}

void HuMCListenerCreate(s16 ctxId, MP7MCCALLBACK cb, u8 pad)
{
    mcListenCb = cb;
    mcListenPad = pad;
    mcListenOn = 1;
    McProcStart();
}

void HuMCListenerKill(void)
{
    McRespWrite(-1, 0);
    if (mcSel.on) {
        /* MP7 takes the word window down with the listener */
        HuMCSelWinKill();
    }
    mcListenOn = 0;
    mcListenCb = NULL;
}

void HuMCSessionSet(s16 sessionId)
{
}

void HuMCSessionClose(void)
{
}

s32 HuMCThreadPriSet(s32 pri)
{
    return (pri >= 0 && pri <= 31);
}

/* ---- MP7 windows on MP4 ---- */

#define MP4_PORTRAIT_NUM 19

s16 HuWinExCreateFrame(float x, float y, s16 w, s16 h, s16 portrait, s16 frame)
{
    if (portrait >= MP4_PORTRAIT_NUM) {
        portrait = -1;
    }
    return HuWinExCreateStyled(x, y, w, h, portrait, frame);
}

s16 Mp7MicWinExCreate(float x, float y, s16 w, s16 h, s16 portrait)
{
    /* MP7's portraits (Toadsworth) are not MP4's; the texts are written without one */
    return HuWinExCreateStyled(x, y, w, h, -1, 0);
}

/* v17z220: Clock Watchers (m716) crashed right after START inside HuWinExOpen -> HuWinExAnimIn ->
   HuSprScaleSet reading a NULL member list: the window handed in had no live sprite group (a
   window slot that was never made or already killed). MP4's window code trusts the handle, so
   check it here and log the caller's bad handle once instead of crashing. */
static BOOL McWinLive(s16 win, const char *who)
{
    static s32 logged;
    s16 grp;

    if (win >= 0 && win < 32) {
        grp = winData[win].group;
        if (grp >= 0 && grp < HUSPR_GRP_MAX && HuSprGrpData[grp].members != NULL) {
            return TRUE;
        }
    }
    if (logged < 8) {
        logged++;
        OSReport("mp7 mic: %s on dead window %d (group %d)\n", who, win,
            (win >= 0 && win < 32) ? winData[win].group : -99);
    }
    return FALSE;
}

void HuWinExOpen(s16 win)
{
    if (McWinLive(win, "HuWinExOpen")) {
        HuWinExAnimIn(win);
    }
}

void HuWinExClose(s16 win)
{
    if (McWinLive(win, "HuWinExClose")) {
        HuWinExAnimOut(win);
    }
}

void HuWinExKill(s16 win)
{
    if (McWinLive(win, "HuWinExKill")) {
        HuWinKill(win);
    }
}

void HuWinActivePadSet(s16 win, s16 pad)
{
    if (win >= 0 && win < 32) {
        winData[win].active_pad = pad;
    }
}

u32 HuWinMesMaxNumGet(u32 mess)
{
    return 1;
}

void Mp7MicWinInit(s32 messDataNo)
{
    HuWinInit(1);
}

/* MP7 message number -> MP4 (string pointer, or an MP4 message number) */
static u32 McMesGet(u32 mess)
{
    s32 i;
    s32 charNo;
    char *guestName;

    if (mess & 0x80000000) {
        return mess; /* already a string */
    }
    if ((mess >> 16) == 1) {
        /* MP7 character names: map from MP7's character ID (Mp7GwPlayerCfg) back to MP4's slot */
        charNo = Mp7ChrToEngine((s16)(mess & 0xFFFF));
        if (charNo < 0 || charNo >= 8) {
            return PPC_INTERN_MES_PTR("");
        }
        guestName = CharGuestNameGet((s16)charNo);
        if (guestName != NULL) {
            return PPC_INTERN_MES_PTR(guestName);
        }
        return (u32)charNo; /* MP4 message 0-7: the character's name */
    }
    for (i = 0; mp7MicMesTbl[i].mess != 0; i++) {
        if (mp7MicMesTbl[i].mess == mess) {
            return PPC_INTERN_MES_PTR(mp7MicMesTbl[i].text);
        }
    }
    return PPC_INTERN_MES_PTR(""); /* not an MP4 message: show nothing rather than a wrong one */
}

void Mp7MicWinMesSet(s16 win, u32 mess)
{
    HuWinMesSet(win, McMesGet(mess));
}

void Mp7MicWinInsertMesSet(s16 win, u32 mess, s16 index)
{
    HuWinInsertMesSet(win, McMesGet(mess), index);
}

void Mp7MicWinMesMaxSizeGet(s16 num, float *size, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5)
{
    HuWinMesMaxSizeGet(num, size, McMesGet(m0), McMesGet(m1), McMesGet(m2), McMesGet(m3), McMesGet(m4), McMesGet(m5));
}

/* ---- other MP7 main.dol functions the mic games call that MP4 lacks ---- */

void Hu3DMotionAttrSet(s16 motId, u16 attr)
{
    Hu3DMotion[motId].attr |= attr;
}

/* Oil Crisis: MP7 highlight map on the karts; MP4 draws them without it */
void Hu3DObjHiliteMapSet(s16 modelId, char *objName, void *hook)
{
}

float Hu3DMotionOverlayMaxTimeGet(s16 modelId)
{
    return Hu3DMotionMotionMaxTimeGet(Hu3DData[modelId].motIdOvl);
}

s32 Hu3DMotionOverlayEndCheck(s16 modelId)
{
    return Hu3DMotionOverlayMaxTimeGet(modelId) <= Hu3DMotionOverlayTimeGet(modelId) + 0.0001f;
}

void Hu3DFbCopyExec(s16 x, s16 y, s16 w, s16 h, GXTexFmt texFmt, s16 mipmapF, void *buf)
{
    GXSetTexCopySrc(x, y, w, h);
    if (mipmapF) {
        GXSetTexCopyDst(w / 2, h / 2, texFmt, mipmapF);
    }
    else {
        GXSetTexCopyDst(w, h, texFmt, mipmapF);
    }
    GXCopyTex(buf, GX_FALSE);
}

void Hu3DTexLoad(void *buf, s16 w, s16 h, u32 format, GXTexWrapMode wrapS, GXTexWrapMode wrapT, BOOL filterF, GXTexMapID texMapId)
{
    GXTexObj texObj;

    GXInitTexObj(&texObj, buf, w, h, format, wrapS, wrapT, GX_FALSE);
    GXInitTexObjLOD(&texObj, filterF ? GX_LINEAR : GX_NEAR, filterF ? GX_LINEAR : GX_NEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&texObj, texMapId);
}

/* ---- 64-bit PPC Recomp Thunks for MP7 Mic & Window Functions ---- */
#include "port/ppc_thunks.h"

static uint32_t s_mp7McCtxCbAddr;
static uint32_t s_mp7McListenCbAddr;

static void Mp7InvokeMcCallbackPpc(uint32_t cbAddr, MP7MCRESP *resp)
{
    uint32_t ra = PPC_ADDR_SCRATCH_RET_POOL + 0x3A00u;
    if (!cbAddr || !resp) {
        return;
    }
    memset(PpcMemPtr(ra, 0x68u), 0, 0x68u);
    PpcSth(ra + 0x00u, (uint16_t)resp->result);
    PpcSth(ra + 0x02u, (uint16_t)resp->conf);
    PpcSth(ra + 0x04u, (uint16_t)resp->nbrWords);
    PpcSth(ra + 0x06u, (uint16_t)resp->pad6);
    if (resp->itemP != NULL) {
        PpcSth(ra + 0x60u, (uint16_t)(*resp->itemP));
        PpcStw(ra + 0x08u, ra + 0x60u);
    } else {
        PpcStw(ra + 0x08u, 0u);
    }
    PpcStw(ra + 0x0Cu, (uint32_t)resp->val);
    memcpy(PpcMemPtr(ra + 0x10u, 0x50u), resp->words, 0x50u);
    PpcRunToPpcSync();
    PpcCallIndirect(cbAddr, ra, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    PpcRunFromPpcSync();
}

static void Mp7McCtxCbBridge(MP7MCRESP *resp)
{
    Mp7InvokeMcCallbackPpc(s_mp7McCtxCbAddr, resp);
}

static void Mp7McListenCbBridge(MP7MCRESP *resp)
{
    Mp7InvokeMcCallbackPpc(s_mp7McListenCbAddr, resp);
}

uint32_t Mp7Thunk_HuMCInit(RARGS) { return (uint32_t)HuMCInit((s16)a3); }
uint32_t Mp7Thunk_HuMCClose(RARGS) { HuMCClose(); return 0u; }
uint32_t Mp7Thunk_HuMCContextCreate(RARGS) { return (uint32_t)(int32_t)HuMCContextCreate(a3 ? (char *)PpcMemPtr(a3, 1) : NULL); }
uint32_t Mp7Thunk_HuMCContextKill(RARGS) { HuMCContextKill((s16)a3); return 0u; }
uint32_t Mp7Thunk_HuMCConfThresholdSet(RARGS) { HuMCConfThresholdSet((s32)a3); return 0u; }
uint32_t Mp7Thunk_HuMCContextCallbackSet(RARGS)
{
    s_mp7McCtxCbAddr = a4;
    return (uint32_t)HuMCContextCallbackSet((s16)a3, a4 ? Mp7McCtxCbBridge : NULL);
}
uint32_t Mp7Thunk_HuMCResponseGet(RARGS) { return (uint32_t)HuMCResponseGet(); }
uint32_t Mp7Thunk_HuMCButtonGet(RARGS) { return (uint32_t)HuMCButtonGet(); }
uint32_t Mp7Thunk_HuMCProbe(RARGS) { return (uint32_t)HuMCProbe((s32)a3); }
uint32_t Mp7Thunk_HuMCMicGet(RARGS) { return (uint32_t)HuMCMicGet(); }
uint32_t Mp7Thunk_HuMCMicSaveGet(RARGS) { return (uint32_t)HuMCMicSaveGet(); }
uint32_t Mp7Thunk_HuMCSelWinCreate(RARGS) { HuMCSelWinCreate((float)b1, (float)b2); return 0u; }
uint32_t Mp7Thunk_HuMCSelWinKill(RARGS) { HuMCSelWinKill(); return 0u; }
uint32_t Mp7Thunk_HuMCSelWinItemSet(RARGS) { return (uint32_t)(int32_t)HuMCSelWinItemSet(a3, (s16)a4, (s16)a5); }
uint32_t Mp7Thunk_HuMCListenerCreate(RARGS)
{
    s_mp7McListenCbAddr = a4;
    HuMCListenerCreate((s16)a3, a4 ? Mp7McListenCbBridge : NULL, (u8)a5);
    return 0u;
}
uint32_t Mp7Thunk_HuMCListenerKill(RARGS) { HuMCListenerKill(); return 0u; }
uint32_t Mp7Thunk_HuMCSessionSet(RARGS) { HuMCSessionSet((s16)a3); return 0u; }
uint32_t Mp7Thunk_HuMCSessionClose(RARGS) { HuMCSessionClose(); return 0u; }
uint32_t Mp7Thunk_HuMCThreadPriSet(RARGS) { return (uint32_t)HuMCThreadPriSet((s32)a3); }

uint32_t Mp7Thunk_HuWinExCreateFrame(RARGS) { return (uint32_t)(int32_t)HuWinExCreateFrame((float)b1, (float)b2, (s16)a3, (s16)a4, (s16)a5, (s16)a6); }
uint32_t Mp7Thunk_HuWinExOpen(RARGS) { HuWinExOpen((s16)a3); return 0u; }
uint32_t Mp7Thunk_HuWinExClose(RARGS) { HuWinExClose((s16)a3); return 0u; }
uint32_t Mp7Thunk_HuWinExKill(RARGS) { HuWinExKill((s16)a3); return 0u; }
uint32_t Mp7Thunk_HuWinActivePadSet(RARGS) { HuWinActivePadSet((s16)a3, (s16)a4); return 0u; }
uint32_t Mp7Thunk_HuWinMesMaxNumGet(RARGS) { return (uint32_t)HuWinMesMaxNumGet(a3); }

uint32_t Mp7Thunk_Mp7MicWinInit(RARGS) { Mp7MicWinInit((s32)a3); return 0u; }
uint32_t Mp7Thunk_Mp7MicWinExCreate(RARGS) { return (uint32_t)(int32_t)Mp7MicWinExCreate((float)b1, (float)b2, (s16)a3, (s16)a4, (s16)a5); }
uint32_t Mp7Thunk_Mp7MicWinMesSet(RARGS) { Mp7MicWinMesSet((s16)a3, a4); return 0u; }
uint32_t Mp7Thunk_Mp7MicWinInsertMesSet(RARGS) { Mp7MicWinInsertMesSet((s16)a3, a4, (s16)a5); return 0u; }
uint32_t Mp7Thunk_Mp7MicWinMesMaxSizeGet(RARGS)
{
    float sz[2] = { 0.0f, 0.0f };
    Mp7MicWinMesMaxSizeGet((s16)a3, sz, a5, a6, a7, a8, a9, a10);
    if (a4) {
        PpcStfs(a4 + 0u, sz[0]);
        PpcStfs(a4 + 4u, sz[1]);
    }
    return 0u;
}

uint32_t Mp7Thunk_Hu3DMotionAttrSet(RARGS) { Hu3DMotionAttrSet((s16)a3, (u16)a4); return 0u; }
uint32_t Mp7Thunk_Hu3DObjHiliteMapSet(RARGS) { return 0u; }
uint32_t Mp7Thunk_Hu3DMotionOverlayMaxTimeGet(RARGS) { g_ppcRecompF1 = (double)Hu3DMotionOverlayMaxTimeGet((s16)a3); return 0u; }
uint32_t Mp7Thunk_Hu3DMotionOverlayEndCheck(RARGS) { return (uint32_t)Hu3DMotionOverlayEndCheck((s16)a3); }
uint32_t Mp7Thunk_Hu3DFbCopyExec(RARGS) { Hu3DFbCopyExec((s16)a3, (s16)a4, (s16)a5, (s16)a6, (GXTexFmt)a7, (s16)a8, a9 ? PpcMemPtr(a9, 4) : NULL); return 0u; }
uint32_t Mp7Thunk_Hu3DTexLoad(RARGS) { Hu3DTexLoad(a3 ? PpcMemPtr(a3, 4) : NULL, (s16)a4, (s16)a5, (u32)a6, (GXTexWrapMode)a7, (GXTexWrapMode)a8, (BOOL)a9, (GXTexMapID)a10); return 0u; }

