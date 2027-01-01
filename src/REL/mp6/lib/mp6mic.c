/* Mario Party 6 minigame port: MP6's microphone library (HuMC*) played with the controller (the MP6 port's
 * src/REL/mp6/mic/mp6mic.c, same idea and same answers; include/mp6/mp6mic.h).
 *
 * How MP6's mic games talk to the library with MP6's own "no microphone" setting (GwCommon.mic 2, MP6 mic.c):
 * - HuMCListenerCreate(ctx, cb, pad) listens for the whole turn; every recognised word calls cb.
 * - HuMCSelWinCreate / HuMCSelWinItemSet(mesBase, n, pad) say which words are allowed right now
 *   (MP6 message dir 0x45, word i = mesBase + i) and whose controller answers.
 * - cb gets an MP6 HUMC_RESPONSE: result 0, *itemP = the word's number in that list.
 * Here a word is answered by its button (mp6mic_text.h), shown in a small window, instead of
 * MP6's "pick a word from a menu". Computer players do not use this: the games decide for them. */
#include "mp6/mp6compat.h"
#include "mp6/mp6mic.h"
#include "game/window.h"
#include "game/sprite.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/object.h"
#include "game/chrman.h"
#include "game/hsfman.h"
#include "string.h"

enum {
    MP6MIC_KEY_NONE,
    MP6MIC_KEY_A,
    MP6MIC_KEY_B,
    MP6MIC_KEY_X,
    MP6MIC_KEY_Y,
    MP6MIC_KEY_L,
    MP6MIC_KEY_R,
    MP6MIC_KEY_SU, /* Control Stick pushed up (newly) */
    MP6MIC_KEY_SD,
    MP6MIC_KEY_SL,
    MP6MIC_KEY_SR,
    MP6MIC_KEY_AIM /* numbers 1-9: aim with the stick like a number pad, A fires */
};

#include "mp6/mp6mic_text.h"

#define MC_RESP_MAX 16
#define MC_ITEM_MAX 10
#define MC_COOL_TIME 12 /* frames between two words (MP6 waited 10 frames after each pick) */
#define MC_TEXT_MAX 200

#define MC_SEL_IDLE 0
#define MC_SEL_LISTEN 1
#define MC_SEL_EXIT 2

static MP6MCRESP mcResp[MC_RESP_MAX];
static s16 mcRespItem[MC_RESP_MAX];
static s32 mcRespNum;
static s32 mcRespRead;
static MP6MCRESP mcRespOut;

static HUPROCESS *mcProc;
static MP6MCCALLBACK mcCallback; /* answers go here */
static MP6MCCALLBACK mcListenCb;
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
    s16 grp;      /* sprite group of our window when made (is the slot still ours?) */
} mcSel = { 0, -1 }; /* win -1, not 0: window 0 can be the game's own message window */

/* Control Stick directions newly pushed this frame, per pad: bit 0 up, 1 down, 2 left, 3 right */
static u8 mcStkHeld[4];
static u8 mcStkDown[4];

static void McProcMain(void);

/* ---- responses ---- */

static void McRespWrite(s16 result, s16 item)
{
    MP6MCRESP *r;
    s32 i;

    /* a listener stays on for a whole turn: start over once everything written has been read */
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
    memset(r, 0, sizeof(MP6MCRESP));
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

static MP6MCRESP *McRespNext(void)
{
    if (mcRespNum > mcRespRead) {
        mcRespOut = mcResp[mcRespRead];
        mcRespRead++;
    }
    else {
        memset(&mcRespOut, 0, sizeof(MP6MCRESP));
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

    if ((mess >> 16) != 0x45 || (mess & 0xFFFF) >= MP6MIC_WORD_NUM) {
        return -1;
    }
    return mess & 0xFFFF;
}

static s32 McAimMode(void)
{
    s32 w = McWordNo(0);
    return w >= 0 && mp6MicWordKey[w][0] == MP6MIC_KEY_AIM;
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
        case MP6MIC_KEY_A: return "\x0E\x03";
        case MP6MIC_KEY_B: return "\x0E\x04";
        case MP6MIC_KEY_X: return "\x0E\x05";
        case MP6MIC_KEY_Y: return "\x0E\x06";
        case MP6MIC_KEY_L: return "\x0E\x09";
        case MP6MIC_KEY_R: return "\x0E\x07";
        case MP6MIC_KEY_SU: return "\x0E\x01" "Up";
        case MP6MIC_KEY_SD: return "\x0E\x01" "Down";
        case MP6MIC_KEY_SL: return "\x0E\x01" "Left";
        case MP6MIC_KEY_SR: return "\x0E\x01" "Right";
    }
    return "";
}



static void McTextMake(char *out, s32 aim)
{
    s32 i, w, key;
    char num[4];

    out[0] = 0;
    if (McAimMode()) {
        num[0] = '1' + aim;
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
        key = mp6MicWordKey[w][0];
                if (out[0]) {
            McCat(out, "\x0A");
        }
        McCat(out, McKeyIcon(key));
        McCat(out, "\x10");
        McCat(out, mp6MicWordText[w]);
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
        case MP6MIC_KEY_A: return (btn & PAD_BUTTON_A) != 0;
        case MP6MIC_KEY_B: return (btn & PAD_BUTTON_B) != 0;
        case MP6MIC_KEY_X: return (btn & PAD_BUTTON_X) != 0;
        case MP6MIC_KEY_Y: return (btn & PAD_BUTTON_Y) != 0;
        case MP6MIC_KEY_L: return (btn & PAD_TRIGGER_L) != 0;
        case MP6MIC_KEY_R: return (btn & PAD_TRIGGER_R) != 0;
        case MP6MIC_KEY_SU: return (mcStkDown[pad] & 1) != 0;
        case MP6MIC_KEY_SD: return (mcStkDown[pad] & 2) != 0;
        case MP6MIC_KEY_SL: return (mcStkDown[pad] & 4) != 0;
        case MP6MIC_KEY_SR: return (mcStkDown[pad] & 8) != 0;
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

    /* eight equal 45-degree slices. Outside a dead zone of 28, an axis counts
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
            i = mcSel.aim;
            return (i < mcSel.num) ? i : -1;
        }
        return -1;
    }
    for (i = 0; i < mcSel.num; i++) {
        w = McWordNo(i);
        if (w < 0) {
            continue;
        }
        if (McKeyDown(mp6MicWordKey[w][0], pad) || McKeyDown(mp6MicWordKey[w][1], pad)) {
            return i;
        }
    }
    return -1;
}

static void McAnswer(s16 item)
{
    MP6MCCALLBACK cb = mcCallback;

    McRespWrite(0, item);
    mcSel.cool = MC_COOL_TIME;
    if (!mcListenOn) {
        /* one word only (HuMCContextCallbackSet): the window goes away like MP6's */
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
                /* MP6 waited for R before listening; here the listener is always ready */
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
        mcProc = HuPrcChildCreate(McProcMain, 65000, 0x8000, 0, omwatchproc); /* answers run the game's recompiled callbacks */
        if (mcProc != NULL) {
            HuPrcSetStat(mcProc, PROCESS_STAT_PAUSE_EN | PROCESS_STAT_UPAUSE_EN);
        }
    }
}

/* ---- MP6 API ---- */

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

/* no-mic setting: MP6 has no contexts then either (-1) */
s16 HuMCContextCreate(char *path)
{
    return -1;
}

void HuMCThresholdSet(s32 threshold)
{
}

s32 HuMCResponseResultGet(void)
{
    MP6MCRESP *r;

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

s32 HuMCProbe(s32 chan)
{
    return -3; /* MIC_RESULT_NOCARD */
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
    if (numItem < 0) {
        numItem = 0;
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

void HuMCListenerCreate(s16 ctxId, MP6MCCALLBACK cb, u8 pad)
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
        /* MP6 takes the word window down with the listener */
        HuMCSelWinKill();
    }
    mcListenOn = 0;
    mcListenCb = NULL;
}
