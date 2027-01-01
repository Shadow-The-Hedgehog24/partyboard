/* Deluxe Cruise: Mario Party 7's 8-player mode, on its own ticket in Mario Party 4's mode select
 * (between the Present Room and the Extra Room tickets).
 *
 * Options and rules follow MP7's Deluxe Cruise:
 *   - Deluxe Free Play: pick any of the twelve 8-player games.
 *   - 8-Player Ice Battle: win 3 (or 5) games to reach the center ice. Formats: Battle Royale
 *     (everyone for themselves, Battle Royale games), Team Battle (4 teams, Team Battle games),
 *     Combined Battles (4 teams, individual and team games take turns).
 *   - 8 players, two to a controller: the left player uses L + Control Stick, the right player
 *     R + C Stick. Every half can be a person or the computer.
 * The look follows Mario Party 4's own menus: the mode select's night sky, MP4 message windows
 * with a host (Koopa, from the Deluxe night ticket), MP4 character faces and Star icons.
 *
 * Flow: ObjectSetup -> DxMain (process). A game is started with omOvlCallEx and returns here with
 * omOvlReturnEx; Mp7DeluxeWork (main.dol) remembers where we were and who won. Nothing outside
 * Deluxe Cruise reads Mp7DeluxeWork or Mp7PlayerConf8. */
#include "ext_math.h"
#include "game/audio.h"
#include "game/frand.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"
#include "dolphin/dvd.h"
#include "mp7/mp7deluxe.h"
#include "mp7/mp7deluxe_text.h"
#include "string.h"

#define DX_GAME_NUM 12

/* modesel.bin (the mode select's archive; Deluxe Cruise ships an extended copy) */
#define DX_FILE_SKY DATA_MAKE_NUM(DATADIR_MODESEL, 0x09)       /* night sky behind the mode select */
#define DX_FILE_FACE(ch) DATA_MAKE_NUM(DATADIR_MODESEL, 0x0D + (ch)) /* MP4 faces, character order */
#define DX_FILE_STAR DATA_MAKE_NUM(DATADIR_MODESEL, 0x15)      /* Star face */
#define DX_FILE_TITLE DATA_MAKE_NUM(DATADIR_MODESEL, 0x40)     /* DELUXE CRUISE banner (added) */

#define DX_HOST_PORTRAIT 7 /* window portrait: Koopa (window.c winPortraitTbl) */
#define DX_BGM 44          /* Mini-Game Mode music */

typedef struct {
    s16 no;
    s16 team;
    s16 pic;
    s16 ovl;
    const char *name;
    const char *rules;
    const char *ctrlL;
    const char *ctrlR;
    const char *tip;
} DXGAME;

#define MP7DXGAME(no, team, pic, name, rules, l, r, tip) { no, team, pic, DLL_m##no##dll, name, rules, l, r, tip },
static const DXGAME dxGame[DX_GAME_NUM] = { MP7DX_GAME_LIST };
#undef MP7DXGAME

/* MP7's default partners: Mario/Luigi, Peach/Daisy, Wario/Waluigi, Yoshi/DK */
static const s16 dxDefaultChar[MP7DX_PLAYERS] = { 0, 1, 2, 6, 4, 7, 3, 5 };

static HUPROCESS *dxObjMan;
static s16 dxHostWin = -1;
static s16 dxSky = -1;
static s16 dxTitle = -1;
static s8 dxUsable[DX_GAME_NUM]; /* 0 unknown, 1 on the disc, 2 missing */
static char dxBuf[1024];
static char dxBuf2[512];

/* ------------------------------------------------------------------------------------------ */
/* text */

/* MP4's code for an ASCII character (letters and digits are ASCII); 0 = none. Same table as
 * the Bowser Mode instruction text (bowser_mode_board.c BowserInstChar). */
static s32 DxChar(s32 c)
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
    return c; /* control bytes (choice 0x0F, colour 0x1E, icons 0x0E, key wait 0xFF) pass as is */
}

/* Appends ASCII text (converted) to dst. Returns the new end. */
static char *DxCat(char *dst, const char *src)
{
    while (*dst) {
        dst++;
    }
    while (*src) {
        s32 c = DxChar((u8)*src++);
        if (c) {
            *dst++ = c;
        }
    }
    *dst = 0;
    return dst;
}

/* Appends text that is already in the game's encoding (MP7 message text). */
static char *DxCatRaw(char *dst, const char *src)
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

static const char *dxCharName[8] = { "Mario", "Luigi", "Peach", "Yoshi", "Wario", "DK", "Daisy", "Waluigi" };

static char *DxCatName(char *dst, s32 player)
{
    return DxCat(dst, dxCharName[Mp7PlayerConf8[player].character & 7]);
}

/* ------------------------------------------------------------------------------------------ */
/* host window (MP4 message window with Koopa's portrait) */

static void DxHostOpen(void)
{
    WindowData *win;

    if (dxHostWin >= 0) {
        return;
    }
    dxHostWin = HuWinExCreateStyled(-10000, 318, 500, 130, DX_HOST_PORTRAIT, 0);
    win = &winData[dxHostWin];
    win->active_pad = 1;
    HuWinExAnimIn(dxHostWin);
}

static void DxHostClose(void)
{
    if (dxHostWin < 0) {
        return;
    }
    HuWinExAnimOut(dxHostWin);
    HuWinExCleanup(dxHostWin);
    dxHostWin = -1;
}

/* Says dxBuf and waits for A. */
static void DxSayBuf(void)
{
    DxHostOpen();
    DxCatRaw(dxBuf, "\xFF");
    HuWinMesSet(dxHostWin, PPC_MES_PTR(dxBuf));
    HuWinMesWait(dxHostWin);
}

static void DxSay(const char *text)
{
    dxBuf[0] = 0;
    DxCat(dxBuf, text);
    DxSayBuf();
}

/* Asks dxBuf (choices marked with \x0F); returns the choice, -1 for B. */
static s16 DxAskBuf(s16 start)
{
    DxHostOpen();
    HuWinMesSet(dxHostWin, PPC_MES_PTR(dxBuf));
    return HuWinChoiceGet(dxHostWin, start);
}

static s16 DxAsk(const char *text, s16 start)
{
    dxBuf[0] = 0;
    DxCat(dxBuf, text);
    return DxAskBuf(start);
}

/* ------------------------------------------------------------------------------------------ */
/* games */

static s32 DxGameUsable(s32 i)
{
    char path[24];
    s32 no = dxGame[i].no;

    if (dxUsable[i] == 0) {
        strcpy(path, "dll/m000dll.rel");
        path[5] = '0' + no / 100;
        path[6] = '0' + (no / 10) % 10;
        path[7] = '0' + no % 10;
        dxUsable[i] = (DVDConvertPathToEntrynum(path) >= 0) ? 1 : 2;
        strcpy(path, "data/m000.bin");
        path[6] = '0' + no / 100;
        path[7] = '0' + (no / 10) % 10;
        path[8] = '0' + no % 10;
        if (DVDConvertPathToEntrynum(path) < 0 || DVDConvertPathToEntrynum("data/mp7instpic.bin") < 0) {
            dxUsable[i] = 2;
        }
    }
    return dxUsable[i] == 1;
}

static s32 DxGameCount(s32 team)
{
    s32 i, n = 0;

    for (i = 0; i < DX_GAME_NUM; i++) {
        if (DxGameUsable(i) && (team < 0 || dxGame[i].team == team)) {
            n++;
        }
    }
    return n;
}

/* MP4's per-controller config gets the left player of each team (the MP7 library and the
 * winner message read GWPlayerCfg for some things). Mp7PlayerConf8 is what the games use. */
static void DxConfApply(void)
{
    s32 i;

    for (i = 0; i < MP7DX_PLAYERS; i++) {
        Mp7PlayerConf8[i].pad_idx = i / 2;
        Mp7PlayerConf8[i].group = i / 2;
    }
    for (i = 0; i < 4; i++) {
        GWPlayerCfg[i].character = Mp7PlayerConf8[i * 2].character;
        GWPlayerCfg[i].pad_idx = i;
        GWPlayerCfg[i].diff = Mp7PlayerConf8[i * 2].diff;
        GWPlayerCfg[i].group = i;
        GWPlayerCfg[i].iscom = Mp7PlayerConf8[i * 2].iscom && Mp7PlayerConf8[i * 2 + 1].iscom;
    }
}

static void DxGameStart(s32 i)
{
    Mp7DeluxeWork.game = i;
    Mp7DeluxeWork.gameDone = 0;
    DxConfApply();
    HuAudSeqAllFadeOut(500);
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    HuAudSeqAllStop();
    omOvlCallEx(dxGame[i].ovl, 1, 0, 0);
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Rules screen: the game's picture and its rules in an MP4 window. Returns 1 = play,
 * 0 = back. */
static s32 DxRules(s32 i)
{
    const DXGAME *g = &dxGame[i];
    s16 pic, win, choice;

    pic = espEntry(DATA_MAKE_NUM(DATADIR_MP7INSTPIC, g->pic), 100, 0);
    if (pic >= 0) {
        espPosSet(pic, 152, 168);
        espScaleSet(pic, 0.85f, 0.85f);
        espDrawNoSet(pic, 0);
        espDispOn(pic);
    }
    dxBuf2[0] = 0;
    DxCat(dxBuf2, "\x1E\x05");
    DxCatRaw(dxBuf2, g->name);
    DxCat(dxBuf2, "\x1E\x08\n");
    DxCatRaw(dxBuf2, g->rules);
    DxCat(dxBuf2, "\n\x1E\x03Left player\x1E\x08 (L + Control Stick)\n");
    DxCatRaw(dxBuf2, g->ctrlL);
    DxCat(dxBuf2, "\n\x1E\x03Right player\x1E\x08 (R + C Stick)\n");
    DxCatRaw(dxBuf2, g->ctrlR);
    win = HuWinCreate(300, 40, 260, 256, 0);
    HuWinMesSpeedSet(win, 0);
    HuWinBGTPLvlSet(win, 0.8f);
    HuWinMesSet(win, PPC_MES_PTR(dxBuf2));

    dxBuf[0] = 0;
    DxCat(dxBuf, "You'll play \x1E\x05");
    DxCatRaw(dxBuf, g->name);
    DxCat(dxBuf, "\x1E\x08!\n");
    DxCatRaw(dxBuf, g->tip);
    DxCat(dxBuf, "\xFF");
    DxHostOpen();
    HuWinMesSet(dxHostWin, PPC_MES_PTR(dxBuf));
    HuWinMesWait(dxHostWin);
    choice = DxAsk("Is everyone ready?\n\x0FLet's go  \x0FNot yet", 0);
    HuWinKill(win);
    if (pic >= 0) {
        espKill(pic);
    }
    return choice == 0;
}

/* ------------------------------------------------------------------------------------------ */
/* team and character setup: 4 teams (one per controller) of two faces */

static s16 dxFace[MP7DX_PLAYERS];
static s16 dxTeamWin[MP7DX_TEAMS];
static char dxTeamText[MP7DX_TEAMS][96];

static float DxSlotX(s32 player)
{
    return 72.0f + 144.0f * (player / 2) + ((player & 1) ? 30.0f : -30.0f);
}

static void DxFaceSet(s32 player)
{
    if (dxFace[player] >= 0) {
        espKill(dxFace[player]);
    }
    dxFace[player] = espEntry(DX_FILE_FACE(Mp7PlayerConf8[player].character & 7), 110, 0);
    if (dxFace[player] >= 0) {
        espPosSet(dxFace[player], DxSlotX(player), 170);
        espScaleSet(dxFace[player], 0.45f, 0.45f);
        espDrawNoSet(dxFace[player], 0);
        espDispOn(dxFace[player]);
    }
}

static void DxTeamTextSet(s32 team)
{
    s32 k;

    dxTeamText[team][0] = 0;
    DxCat(dxTeamText[team], "\x1E\x05");
    dxTeamText[team][2] = 0;
    {
        char num[4];
        num[0] = '1' + team;
        num[1] = 'P';
        num[2] = 0;
        DxCat(dxTeamText[team], num);
    }
    DxCat(dxTeamText[team], "\x1E\x08\n");
    for (k = 0; k < 2; k++) {
        s32 p = team * 2 + k;
        DxCat(dxTeamText[team], k ? "R " : "L ");
        DxCat(dxTeamText[team], Mp7PlayerConf8[p].iscom ? "COM" : "Player");
        if (k == 0) {
            DxCat(dxTeamText[team], "\n");
        }
    }
    HuWinMesSet(dxTeamWin[team], PPC_MES_PTR(dxTeamText[team]));
}

static void DxSetupOpen(void)
{
    s32 i;

    for (i = 0; i < MP7DX_PLAYERS; i++) {
        dxFace[i] = -1;
        DxFaceSet(i);
    }
    for (i = 0; i < MP7DX_TEAMS; i++) {
        dxTeamWin[i] = HuWinCreate(72.0f + 144.0f * i - 64.0f, 212, 128, 92, 0);
        HuWinMesSpeedSet(dxTeamWin[i], 0);
        HuWinBGTPLvlSet(dxTeamWin[i], 0.8f);
        DxTeamTextSet(i);
    }
}

static void DxSetupClose(void)
{
    s32 i;

    for (i = 0; i < MP7DX_PLAYERS; i++) {
        if (dxFace[i] >= 0) {
            espKill(dxFace[i]);
            dxFace[i] = -1;
        }
    }
    for (i = 0; i < MP7DX_TEAMS; i++) {
        HuWinKill(dxTeamWin[i]);
    }
}

static void DxSetupDefaults(void)
{
    s32 i;

    for (i = 0; i < MP7DX_PLAYERS; i++) {
        Mp7PlayerConf8[i].character = dxDefaultChar[i];
        Mp7PlayerConf8[i].diff = 1;
        Mp7PlayerConf8[i].iscom = HuPadStatGet(i / 2) ? 1 : 0;
    }
    if (Mp7PlayerConf8[0].iscom && Mp7PlayerConf8[1].iscom) {
        Mp7PlayerConf8[0].iscom = 0;
    }
    DxConfApply();
}

/* Controller 1 edits all eight places: stick/+ moves, A switches Player/COM, X and Y step the
 * character (two places swap when one takes the other's character, so all eight stay
 * different), Start is done, B goes back. Returns 1 when done, 0 for back. */
static s32 DxSetup(void)
{
    s32 cur = 0, i, ret = -1;
    float t = 0;

    DxSetupOpen();
    DxSay("Let's decide who will team up...\nTwo players share each Controller.\nThe left player uses L and the Control Stick.\nThe right player uses R and the C Stick.");
    DxAsk("Move with \x0E\x01, \x0E\x03 switches Player and COM,\n\x0E\x06 and \x0E\x05 change the character.\nPress START when everyone is ready.", 0);
    HuPrcVSleep();
    while (ret < 0) {
        u16 dir = HuPadDStkRep[0];
        u16 btn = HuPadBtnDown[0];
        s32 old = cur;

        if (dir & PAD_BUTTON_LEFT) {
            cur = (cur + MP7DX_PLAYERS - 1) % MP7DX_PLAYERS;
        }
        else if (dir & PAD_BUTTON_RIGHT) {
            cur = (cur + 1) % MP7DX_PLAYERS;
        }
        if (cur != old) {
            HuAudFXPlay(0);
        }
        if (btn & PAD_BUTTON_A) {
            HuAudFXPlay(2);
            Mp7PlayerConf8[cur].iscom ^= 1;
            DxTeamTextSet(cur / 2);
        }
        else if (btn & (PAD_BUTTON_X | PAD_BUTTON_Y)) {
            s32 ch = Mp7PlayerConf8[cur].character;
            s32 nch = (ch + ((btn & PAD_BUTTON_X) ? 1 : 7)) % 8;

            HuAudFXPlay(0);
            for (i = 0; i < MP7DX_PLAYERS; i++) {
                if (i != cur && Mp7PlayerConf8[i].character == nch) {
                    Mp7PlayerConf8[i].character = ch;
                    DxFaceSet(i);
                }
            }
            Mp7PlayerConf8[cur].character = nch;
            DxFaceSet(cur);
        }
        else if (btn & PAD_BUTTON_START) {
            HuAudFXPlay(2);
            ret = 1;
        }
        else if (btn & PAD_BUTTON_B) {
            HuAudFXPlay(3);
            ret = 0;
        }
        t += 6.0f;
        for (i = 0; i < MP7DX_PLAYERS; i++) {
            float s = 0.45f;
            if (i == cur) {
                s = 0.52f + 0.03f * sind(t);
            }
            if (dxFace[i] >= 0) {
                espScaleSet(dxFace[i], s, s);
                espTPLvlSet(dxFace[i], (i == cur) ? 1.0f : 0.7f);
            }
        }
        HuPrcVSleep();
    }
    DxSetupClose();
    DxConfApply();
    if (ret) {
        Mp7DeluxeWork.setupDone = 1;
    }
    return ret;
}

/* ------------------------------------------------------------------------------------------ */
/* Ice Battle standings: faces with a row of Stars (one per win needed; won ones lit) */

static s16 dxStdFace[MP7DX_PLAYERS];
static s16 dxStdStar[MP7DX_PLAYERS][5];

static s32 DxTeamFormat(void)
{
    return Mp7DeluxeWork.format != MP7DX_FORMAT_ROYALE;
}

static s32 DxScore(s32 player)
{
    return DxTeamFormat() ? Mp7DeluxeWork.teamWins[player / 2] : Mp7DeluxeWork.wins[player];
}

static void DxStandingsOpen(void)
{
    s32 i, k;

    for (i = 0; i < MP7DX_PLAYERS; i++) {
        float x = DxSlotX(i);
        dxStdFace[i] = espEntry(DX_FILE_FACE(Mp7PlayerConf8[i].character & 7), 110, 0);
        if (dxStdFace[i] >= 0) {
            espPosSet(dxStdFace[i], x, 120);
            espScaleSet(dxStdFace[i], 0.45f, 0.45f);
            espDrawNoSet(dxStdFace[i], 0);
            espDispOn(dxStdFace[i]);
        }
        for (k = 0; k < 5; k++) {
            dxStdStar[i][k] = -1;
            if (k >= Mp7DeluxeWork.winsNeeded) {
                continue;
            }
            if (DxTeamFormat() && (i & 1)) {
                continue; /* a team shares one column of Stars, under the left player */
            }
            dxStdStar[i][k] = espEntry(DX_FILE_STAR, 110, 0);
            if (dxStdStar[i][k] >= 0) {
                espPosSet(dxStdStar[i][k], DxTeamFormat() ? DxSlotX(i) + 30.0f : x, 172.0f + 26.0f * k);
                espScaleSet(dxStdStar[i][k], 0.18f, 0.18f);
                espTPLvlSet(dxStdStar[i][k], (k < DxScore(i)) ? 1.0f : 0.25f);
                espDrawNoSet(dxStdStar[i][k], 0);
                espDispOn(dxStdStar[i][k]);
            }
        }
    }
}

static void DxStandingsClose(void)
{
    s32 i, k;

    for (i = 0; i < MP7DX_PLAYERS; i++) {
        if (dxStdFace[i] >= 0) {
            espKill(dxStdFace[i]);
            dxStdFace[i] = -1;
        }
        for (k = 0; k < 5; k++) {
            if (dxStdStar[i][k] >= 0) {
                espKill(dxStdStar[i][k]);
                dxStdStar[i][k] = -1;
            }
        }
    }
}

/* ------------------------------------------------------------------------------------------ */
/* modes */

static void DxFreePlay(void)
{
    s16 choice;
    s32 i, n;
    s16 map[DX_GAME_NUM + 2];

    while (TRUE) {
        dxBuf[0] = 0;
        DxCat(dxBuf, "Which game shall we play?\n");
        n = 0;
        for (i = 0; i < DX_GAME_NUM; i++) {
            if (!DxGameUsable(i)) {
                continue;
            }
            DxCat(dxBuf, (n & 1) ? "  \x0F" : "\n\x0F");
            DxCatRaw(dxBuf, dxGame[i].name);
            map[n++] = i;
        }
        DxCat(dxBuf, (n & 1) ? "  \x0FChange teams" : "\n\x0FChange teams");
        map[n++] = -2;
        if (n == 1) {
            DxSay("Sorry, old bean! The 8-player games\nare not on this disc yet.");
            return;
        }
        DxHostClose();
        {
            s16 win = HuWinExCreateStyled(-10000, -10000, 520, 360, -1, 0);
            winData[win].active_pad = 1;
            HuWinExAnimIn(win);
            HuWinMesSet(win, PPC_MES_PTR(dxBuf));
            choice = HuWinChoiceGet(win, (Mp7DeluxeWork.cursor >= 0 && Mp7DeluxeWork.cursor < n) ? Mp7DeluxeWork.cursor : 0);
            HuWinExAnimOut(win);
            HuWinExCleanup(win);
        }
        if (choice < 0) {
            return;
        }
        Mp7DeluxeWork.cursor = choice;
        if (map[choice] == -2) {
            DxSetup();
            continue;
        }
        if (DxRules(map[choice])) {
            DxHostClose();
            DxGameStart(map[choice]);
        }
    }
}

/* Next Ice Battle game: Battle Royale games for Battle Royale, Team Battle games for Team
 * Battle, both in turn for Combined Battles; no repeats until every such game was played. */
static s32 DxIcePick(void)
{
    s32 want, i, n, k, pick;
    s16 list[DX_GAME_NUM];

    if (Mp7DeluxeWork.format == MP7DX_FORMAT_ROYALE) {
        want = 0;
    }
    else if (Mp7DeluxeWork.format == MP7DX_FORMAT_TEAM) {
        want = 1;
    }
    else {
        want = Mp7DeluxeWork.round & 1;
    }
    if (DxGameCount(want) == 0) {
        want = -1;
    }
    for (k = 0; k < 2; k++) {
        n = 0;
        for (i = 0; i < DX_GAME_NUM; i++) {
            if (DxGameUsable(i) && (want < 0 || dxGame[i].team == want) && !Mp7DeluxeWork.played[i]) {
                list[n++] = i;
            }
        }
        if (n) {
            break;
        }
        for (i = 0; i < DX_GAME_NUM; i++) {
            if (want < 0 || dxGame[i].team == want) {
                Mp7DeluxeWork.played[i] = 0;
            }
        }
    }
    if (n == 0) {
        return -1;
    }
    pick = list[frandmod(n)];
    Mp7DeluxeWork.played[pick] = 1;
    return pick;
}

static void DxIceStart(void)
{
    s16 c;
    s32 i;

    DxSay("W-welcome to the \x1E\x06""8-Player Ice Battle\x1E\x08!\nBrrr! I'm c-colder than a frozen kipper!");
    c = DxAsk("Shall I explain the rules?\n\x0FPlease  \x0FNo thanks", 1);
    if (c < 0) {
        return;
    }
    if (c == 0) {
        DxSay("Win minigames and reach the center ice\nto win... There are 3 battle formats to\nchoose from...");
        DxSay("\x1E\x06""8-Player Battle Royale\x1E\x08 pits you against\neveryone else! A challenge, I say!");
        DxSay("In \x1E\x06""8-Player Team Battle\x1E\x08, you'll pair\nup with a chap and battle other teams!");
        DxSay("In \x1E\x06""8-Player Combined Battles\x1E\x08, you\nalternate individual and team battles...\nUse teamwork to win the day! Huzzah!");
    }
    c = DxAsk("Choose the battle format.........\n\x0F""8-Player Battle Royale\n\x0F""8-Player Team Battle\n\x0F""8-Player Combined Battles", 0);
    if (c < 0) {
        return;
    }
    Mp7DeluxeWork.format = c;
    c = DxAsk("Set the number of wins...\n\x0F""3-Win Game  \x0F""5-Win Game", 0);
    if (c < 0) {
        return;
    }
    Mp7DeluxeWork.winsNeeded = c ? 5 : 3;
    for (i = 0; i < MP7DX_PLAYERS; i++) {
        Mp7DeluxeWork.wins[i] = 0;
    }
    for (i = 0; i < MP7DX_TEAMS; i++) {
        Mp7DeluxeWork.teamWins[i] = 0;
    }
    for (i = 0; i < DX_GAME_NUM; i++) {
        Mp7DeluxeWork.played[i] = 0;
    }
    Mp7DeluxeWork.round = 0;
    if (!DxSetup()) {
        return;
    }
    Mp7DeluxeWork.mode = MP7DX_MODE_ICE;
    dxBuf[0] = 0;
    DxCat(dxBuf, Mp7DeluxeWork.winsNeeded == 5 ? "Beat \x1E\x05""5 minigames\x1E\x08 to reach\nthe center ice block and win!" : "Beat \x1E\x05""3 minigames\x1E\x08 to reach the\ncenter ice block and win!");
    DxSayBuf();
}

/* Next game of a running Ice Battle (also after "Not yet"). Never returns when a game starts. */
static void DxIceNext(void)
{
    s32 g;

    while (TRUE) {
        DxSay("Let's decide what you'll play, shall we?");
        g = DxIcePick();
        if (g < 0) {
            DxSay("Sorry, old bean! The 8-player games\nare not on this disc yet.");
            Mp7DeluxeWork.mode = MP7DX_MODE_FREE;
            return;
        }
        if (DxRules(g)) {
            DxHostClose();
            DxGameStart(g);
        }
        if (DxAsk("Quit \x1E\x06""8-Player Ice Battle\x1E\x08?\n\x0FYes  \x0FNever!", 1) == 0) {
            Mp7DeluxeWork.mode = MP7DX_MODE_FREE;
            return;
        }
    }
}

/* Back from an Ice Battle game: count the wins, show the standings, crown a champion. */
static void DxIceResult(void)
{
    s32 i, n, champ, close;
    s32 team = DxTeamFormat();
    s16 teamWon[MP7DX_TEAMS];

    Mp7DeluxeWork.round++;
    for (i = 0; i < MP7DX_TEAMS; i++) {
        teamWon[i] = Mp7DeluxeWork.won[i * 2] || Mp7DeluxeWork.won[i * 2 + 1];
    }
    DxStandingsOpen();
    dxBuf[0] = 0;
    n = 0;
    if (team) {
        for (i = 0; i < MP7DX_TEAMS; i++) {
            if (!teamWon[i]) {
                continue;
            }
            DxCat(dxBuf, n ? ",\nand the team of " : "The team of ");
            DxCatName(dxBuf, i * 2);
            DxCat(dxBuf, " and ");
            DxCatName(dxBuf, i * 2 + 1);
            n++;
        }
    }
    else {
        for (i = 0; i < MP7DX_PLAYERS; i++) {
            if (!Mp7DeluxeWork.won[i]) {
                continue;
            }
            if (n) {
                DxCat(dxBuf, (n % 3) ? ", " : ",\n");
            }
            DxCatName(dxBuf, i);
            n++;
        }
    }
    if (n == 0) {
        DxCat(dxBuf, "A tie?! By my double-decker bus pass!\nWhat a shame...");
    }
    else {
        DxCat(dxBuf, " won!");
    }
    DxSayBuf();
    /* add the wins and light the Stars */
    if (team) {
        for (i = 0; i < MP7DX_TEAMS; i++) {
            if (teamWon[i] && Mp7DeluxeWork.teamWins[i] < Mp7DeluxeWork.winsNeeded) {
                Mp7DeluxeWork.teamWins[i]++;
            }
        }
    }
    else {
        for (i = 0; i < MP7DX_PLAYERS; i++) {
            if (Mp7DeluxeWork.won[i] && Mp7DeluxeWork.wins[i] < Mp7DeluxeWork.winsNeeded) {
                Mp7DeluxeWork.wins[i]++;
            }
        }
    }
    if (n) {
        HuAudFXPlay(2);
    }
    DxStandingsClose();
    DxStandingsOpen();
    champ = -1;
    close = 0;
    for (i = 0; i < MP7DX_PLAYERS; i++) {
        if (DxScore(i) >= Mp7DeluxeWork.winsNeeded && champ < 0) {
            champ = i;
        }
        if (DxScore(i) == Mp7DeluxeWork.winsNeeded - 1) {
            close++;
        }
    }
    if (champ >= 0) {
        s32 champCnt = 0;
        if (team) {
            for (i = 0; i < MP7DX_TEAMS; i++) {
                if (Mp7DeluxeWork.teamWins[i] >= Mp7DeluxeWork.winsNeeded) {
                    champCnt++;
                }
            }
            DxSay(champCnt > 1 ? "Ah, smashing! We have winning teams!" : "Ah, smashing! We have a winning team!");
            dxBuf[0] = 0;
            DxCat(dxBuf, champCnt > 1
                ? "Let me declare the winners for all to\nhear! The winning teams are.........\n\x1E\x05"
                : "Let me declare the winner for all to\nhear! The winning team is.........\n\x1E\x05");
            n = 0;
            for (i = 0; i < MP7DX_TEAMS; i++) {
                if (Mp7DeluxeWork.teamWins[i] < Mp7DeluxeWork.winsNeeded) {
                    continue;
                }
                if (n) {
                    DxCat(dxBuf, ",\n");
                }
                DxCatName(dxBuf, i * 2);
                DxCat(dxBuf, " and ");
                DxCatName(dxBuf, i * 2 + 1);
                n++;
            }
            DxCat(dxBuf, "\x1E\x08!");
        }
        else {
            for (i = 0; i < MP7DX_PLAYERS; i++) {
                if (Mp7DeluxeWork.wins[i] >= Mp7DeluxeWork.winsNeeded) {
                    champCnt++;
                }
            }
            DxSay(champCnt > 1 ? "Ah, smashing! We have champions!" : "Ah, smashing! We have a champion!");
            dxBuf[0] = 0;
            DxCat(dxBuf, champCnt > 1
                ? "Let me declare the winners for all to\nhear! The new champions are.........\n\x1E\x05"
                : "Let me declare the winner for all to\nhear! The new champion is.........\n\x1E\x05");
            n = 0;
            for (i = 0; i < MP7DX_PLAYERS; i++) {
                if (Mp7DeluxeWork.wins[i] < Mp7DeluxeWork.winsNeeded) {
                    continue;
                }
                if (n) {
                    DxCat(dxBuf, (n % 3) ? ", " : ",\n");
                }
                DxCatName(dxBuf, i);
                n++;
            }
            DxCat(dxBuf, "\x1E\x08!");
        }
        DxSayBuf();
        DxStandingsClose();
        if (DxAsk("Do you want to play again?\n\x0F""Of course!  \x0FNo way!", 0) == 0) {
            for (i = 0; i < MP7DX_PLAYERS; i++) {
                Mp7DeluxeWork.wins[i] = 0;
            }
            for (i = 0; i < MP7DX_TEAMS; i++) {
                Mp7DeluxeWork.teamWins[i] = 0;
            }
            Mp7DeluxeWork.round = 0;
            DxIceNext();
        }
        Mp7DeluxeWork.mode = MP7DX_MODE_FREE;
        return;
    }
    if (close) {
        if (team) {
            DxSay(close > 2 ? "We have more teams that need\nonly 1 more victory to win the battle!" : "Look out! We have a team that\nonly needs 1 more victory to win!");
        }
        else {
            DxSay(close > 1 ? "We have more players who need\nonly 1 more victory to win the battle!" : "Look out! We have a player who\nonly needs 1 more victory to win!");
        }
        DxSay("Good luck to all of you!");
    }
    DxSay("On to the next minigame!");
    DxStandingsClose();
    DxIceNext();
}

static void DxExit(void)
{
    Mp7DeluxeWork.active = 0;
    DxHostClose();
    HuAudSeqAllFadeOut(1000);
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    HuAudSeqAllStop();
    omOvlReturnEx(1, 1);
    while (TRUE) {
        HuPrcVSleep();
    }
}

static void DxMain(void)
{
    s16 c;
    s32 back = Mp7DeluxeWork.active && Mp7DeluxeWork.gameDone;

    HuAudSeqPlay(DX_BGM);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    if (back) {
        Mp7DeluxeWork.gameDone = 0;
        if (Mp7DeluxeWork.mode == MP7DX_MODE_ICE) {
            DxIceResult();
        }
        else {
            DxFreePlay();
        }
    }
    else {
        memset(&Mp7DeluxeWork, 0, sizeof(Mp7DeluxeWork));
        Mp7DeluxeWork.active = 1;
        Mp7DeluxeWork.winsNeeded = 3;
        DxSetupDefaults();
        DxSay("Welcome to the \x1E\x06""Deluxe Cruise\x1E\x08!\nWhat makes this cruise so special?\nEight players get to join in!\nIt's the bee's knees, I say!");
    }
    while (TRUE) {
        Mp7DeluxeWork.mode = MP7DX_MODE_FREE;
        c = DxAsk("What would you like to play?\n\x0F""Deluxe Free Play\n\x0F""8-Player Ice Battle\n\x0FLeave the Deluxe Cruise", 0);
        if (c == 0) {
            DxSay("Welcome to \x1E\x06""Deluxe Free Play\x1E\x08!\nYou can play 8-player minigames\nto your heart's content!");
            if (Mp7DeluxeWork.setupDone || DxSetup()) {
                DxFreePlay();
            }
        }
        else if (c == 1) {
            DxIceStart();
            if (Mp7DeluxeWork.mode == MP7DX_MODE_ICE) {
                DxIceNext();
            }
        }
        else {
            if (DxAsk("You want to leave the \x1E\x06""Deluxe Cruise\x1E\x08?\n\x0FYes  \x0FNo", 1) == 0) {
                DxExit();
            }
        }
    }
}

void ObjectSetup(void)
{
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 30, 20, 8000, 1.2f);
    Hu3DCameraViewportSet(1, 0, 0, 640, 480, 0, 1);
    Hu3DCameraScissorSet(1, 0, 16, 640, 448);
    Hu3DBGColorSet(0, 0, 0);
    mgPracticeEnableF = 0;
    CharGuestReset(); /* the eight MP4 heroes play under their own numbers */
    dxObjMan = omInitObjMan(32, 0x2000);
    omGameSysInit(dxObjMan);
    HuWinInit(1);
    espInit();
    dxHostWin = -1;
    dxSky = espEntry(DX_FILE_SKY, 200, 0);
    if (dxSky >= 0) {
        espPosSet(dxSky, 288, 240);
        espDrawNoSet(dxSky, 127);
        espDispOn(dxSky);
    }
    dxTitle = espEntry(DX_FILE_TITLE, 120, 0);
    if (dxTitle >= 0) {
        espPosSet(dxTitle, 288, 52);
        espDrawNoSet(dxTitle, 0);
        espDispOn(dxTitle);
    }
    HuPrcChildCreate(DxMain, 100, 0x4000, 0, dxObjMan);
}
