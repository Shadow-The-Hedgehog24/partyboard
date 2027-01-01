#ifdef TARGET_PC
#include "port/bowser_bridge.h"
#endif
#ifdef BYTESWAPPING
#include "port/byteswap.h"
#endif
/* bowser_work.c - Bowser Mode: main.dol-resident state and companion-app logic.
 *
 * This is a NEW compilation unit (not in the original ROM) so the linker is
 * free to place its sections wherever there is room.  All Bowser Mode code
 * that must survive overlay swaps lives here, keeping gamework.c untouched.
 */
#include "game/bowser_mode.h"
#include "game/bowser_telemetry.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/object.h"
#include "game/sprite.h"
#include "game/memory.h"
#include "game/pad.h"
#include "game/hu3d.h"
#include "game/chrman.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include <string.h>

void *bowserBoardStatePtr = NULL;
BowserModeWork bowserModeWork = {
    { 'B', 'W', 'S', 'R', 'M', 'O', 'D', 'E' },
    BOWSER_MODE_VERSION,
};

/* v16: offsets the companion bridge depends on (bridge.py checks the same) */
static u8 bowserResumePending; /* a saved Bowser game was loaded, its first turn has not come yet */

typedef char bowserWorkSizeCheck[(sizeof(BowserModeWork) == 0xDC) ? 1 : -1];

s32 BowserModeIsActive(void)
{
    return bowserModeWork.active != 0;
}

void BowserModeWantedSet(s32 on)
{
    volatile void *keep;
    bowserModeWork.wanted = on ? 1 : 0;
    /* QA3: this is the menu, so no Bowser game is running. A party that was quit left active on, and the
     * next one (a saved game without Bowser, the Mini-Game mode) was taken for a Bowser game. The board
     * (BowserModeBoardReset) or the save (BowserModeSaveRead) turns it on again. */
    bowserModeWork.active = 0;
    bowserModeWork.mg_pending = BOWSER_MG_RANDOM;
    bowserModeWork.mg_style = BOWSER_STYLE_NONE;
    bowserModeWork.mg_no = 0;
    bowserModeWork.phase = BOWSER_PHASE_IDLE;
    bowserModeWork.inject_port = 0;
    bowserResumePending = 0;
    BowserModePadLive(0);
    if (on) {
        BowserModeInstallHooks();
    }
    keep = (void *)BowserModeMGTake;
    keep = (void *)BowserModeMGResult;
    keep = (void *)BowserModeBattleReturn;
    keep = (void *)BowserModePadUpdate;
    keep = (void *)BowserModeMenuIcon;
    keep = (void *)BowserModeBoardReset;
    keep = (void *)BowserModeBoardCreate;
    keep = (void *)BowserModeBoardDestroy;
    keep = (void *)BowserModeTurnExec;
    keep = (void *)BowserModeBoardSync;
    keep = (void *)BowserModeIntroExec;
    keep = (void *)BowserModeResumePair;
    keep = (void *)BowserModeHeroLand;
    keep = (void *)BowserModeSuitActivate;
    keep = (void *)BowserModeBoardSaveExtra;
    keep = (void *)BowserModeBoardLoadExtra;
    keep = (void *)BowserModeMGSetup;
    keep = (void *)BowserModeStarPrice;
    keep = (void *)BowserModeStarBought;
    keep = (void *)BowserModeHeroPass;
    keep = (void *)BowserModeBowserSpace;
    keep = (void *)BowserModeVaultKey;
    keep = (void *)BowserModeMGStyle;
    keep = (void *)BowserModeMGPlan;
    keep = (void *)BowserModeMGReturn;
    keep = (void *)BowserModeLive;
    keep = (void *)BowserModeLiveInfo;
    keep = (void *)BowserModeHeroOut;
    keep = (void *)BowserModeBoardWanted;
    keep = (void *)BowserModeLendPort;
    keep = (void *)BowserModePortReturn;
    keep = (void *)BowserModeMGLossGet;
    keep = (void *)BowserModeMGLossTake;
    keep = (void *)BowserModeMGLossSet;
    keep = (void *)BowserLiveTelemetryBoardTick;
    keep = (void *)BowserLiveTelemetryMgSet;
    keep = (void *)BowserLiveTelemetryMgHeroSet;
    keep = (void *)BowserLiveTelemetryHotspotSet;
    (void)keep;
}

/* ---- Bowser Mode crest for the setup menus --------------------------------
 * An original emblem (a crown of points over a red shield, the same crest
 * the companion app uses), drawn into a 48x48 texture in code, so the patch
 * needs no image files. */
#define CREST_SIZE 48

typedef struct { float x, y; } CrestPt;

static const CrestPt crestCrown[] = { {8,18}, {12,4}, {18,14}, {24,2}, {30,14}, {36,4}, {40,18} };
static const CrestPt crestShield[] = { {6,18}, {42,18}, {38,40}, {31,43}, {24,44}, {17,43}, {10,40} };
static const CrestPt crestInner[] = { {12,22}, {36,22}, {33,36}, {28,38}, {24,39}, {20,38}, {15,36} };

static s32 CrestInside(const CrestPt *pt, s32 count, float x, float y)
{
    s32 i, j, in = 0;
    for (i = 0, j = count - 1; i < count; j = i++) {
        if (((pt[i].y > y) != (pt[j].y > y))
            && (x < (pt[j].x - pt[i].x) * (y - pt[i].y) / (pt[j].y - pt[i].y) + pt[i].x)) {
            in = !in;
        }
    }
    return in;
}

static s32 CrestFill(float x, float y)
{
    if (CrestInside(crestInner, 7, x, y)) {
        return 4;
    }
    if (CrestInside(crestShield, 7, x, y)) {
        return 3;
    }
    if (CrestInside(crestCrown, 7, x, y)) {
        return 2;
    }
    return 0;
}

static u16 CrestPixel(s32 px, s32 py)
{
    static const u16 colors[5] = {
        0x0000,
        0x8000 | (2 << 10) | (0 << 5) | 1,
        0x8000 | (31 << 10) | (30 << 5) | 25,
        0x8000 | (27 << 10) | (6 << 5) | 3,
        0x8000 | (31 << 10) | (15 << 5) | 5
    };
    float x = px + 0.5f;
    float y = py + 0.5f;
    s32 fill = CrestFill(x, y);
    s32 dx, dy;

    if (fill == 4 || fill == 0) {
        if (fill == 4) {
            return colors[4];
        }
        for (dy = -1; dy <= 1; dy++) {
            for (dx = -1; dx <= 1; dx++) {
                if (CrestFill(x + dx * 1.5f, y + dy * 1.5f) != 0) {
                    return colors[1];
                }
            }
        }
        return colors[0];
    }
    if (fill == 2 && CrestInside(crestShield, 7, x, y + 1.5f)) {
        return colors[1];
    }
    return colors[fill];
}

void BowserModeMenuIcon(void)
{
    ANIMDATA *anim;
    u16 *pix;
    s16 sprite, group;
    s32 x, y;

    if (!bowserModeWork.wanted) {
        return;
    }
    anim = HuSprAnimMake(CREST_SIZE, CREST_SIZE, ANIM_BMP_RGB5A3);
    pix = HuMemDirectMallocNum(HEAP_MODEL, CREST_SIZE * CREST_SIZE * 2, HU_MEMNUM_OVL);
    if (anim == NULL || pix == NULL) {
        return;
    }
    for (y = 0; y < CREST_SIZE; y++) {
        for (x = 0; x < CREST_SIZE; x++) {
            s32 tile = (y / 4) * (CREST_SIZE / 4) + (x / 4);
            {
                u16 c = CrestPixel(x, y);
#ifdef BYTESWAPPING
                byteswap_u16(&c);
#endif
                pix[tile * 16 + (y % 4) * 4 + (x % 4)] = c;
            }
        }
    }
    DCStoreRange(pix, CREST_SIZE * CREST_SIZE * 2);
    anim->bmp->data = pix;
    sprite = HuSprCreate(anim, 10, 0);
    group = HuSprGrpCreate(1);
    HuSprGrpMemberSet(group, 0, sprite);
    HuSprPosSet(group, 0, 0.0f, 0.0f);
    HuSprGrpPosSet(group, 576.0f - 44.0f, 40.0f);
}

/* ---- saving a Bowser game ------------------------------------------------- */
#define BOWSER_SAVE_PAYLOAD 0xA0  /* bytes of BowserModeWork to save (excludes _board_state) */
static const char bowserSaveTag[4] = { 'B', 'W', 'S', 'V' };

static s32 BowserSame(const u8 *a, const u8 *b, s32 n)
{
    while (n-- > 0) {
        if (*a++ != *b++) {
            return 0;
        }
    }
    return 1;
}

static u16 BowserSaveSum(const u8 *data)
{
    u32 sum = 0x4257; /* so that an empty block is not a good one */
    s32 i;

    for (i = 0; i < BOWSER_SAVE_SIZE - 2; i++) {
        sum += data[i];
    }
    return (u16)sum;
}

/* saveload.c: the Bowser game that goes with the party just saved, or an empty block if it is a normal party.
 * The game's own checksum does not cover this part of the file, so the block has one of its own. */
void BowserModeSaveWrite(u8 *dst)
{
    u16 sum;

    memset(dst, 0, BOWSER_SAVE_SIZE);
    #ifdef TARGET_PC
    if (!bowserModeWork.active || bowserBoardStatePtr == NULL) {
#else
    if (!bowserModeWork.active || bowserModeWork._board_state == NULL) {
#endif
        return;
    }
    memcpy(dst, bowserSaveTag, 4);
    memcpy(dst + 4, &bowserModeWork, BOWSER_SAVE_PAYLOAD);
    BowserModeBoardSaveExtra(dst + 4 + BOWSER_SAVE_PAYLOAD);
    sum = BowserSaveSum(dst);
    dst[BOWSER_SAVE_SIZE - 2] = (u8)(sum >> 8);
    dst[BOWSER_SAVE_SIZE - 1] = (u8)sum;
}

/* saveload.c: right after the party (GWSystem, GWPlayer) was read. Turns Bowser Mode on or off for it. */
void BowserModeSaveRead(const u8 *src)
{
    BowserModeWork *work = &bowserModeWork;
    BowserModeWork saved;
    u16 sum = (src[BOWSER_SAVE_SIZE - 2] << 8) | src[BOWSER_SAVE_SIZE - 1];
    u32 cmdSeq, padSeq;

    memset(&saved, 0, sizeof(saved));
    memcpy(&saved, src + 4, BOWSER_SAVE_PAYLOAD);
    if (!BowserSame(src, (const u8 *)bowserSaveTag, 4) || sum != BowserSaveSum(src)
        || !BowserSame((const u8 *)saved.magic, (const u8 *)work->magic, 8) || !BOWSER_MODE_VERSION_SAVE_OK(saved.version)
        || !saved.active) {
        BowserModeWantedSet(0); /* a normal party */
        return;
    }
    BowserModeWantedSet(1); /* also puts the hooks in: "No" may have been the answer in the menu */
    /* everything as in a new party, then the saved part over it. The app's own fields stay. */
    BowserModeBoardReset(GWSystem.board);
    cmdSeq = work->cmd_seq;
    padSeq = work->pad_seq;
    memcpy(work, &saved, BOWSER_SAVE_PAYLOAD);
    work->version = BOWSER_MODE_VERSION; /* a version 5 or 6 save loads into the version 7 layout */
    work->active = 1;
    work->wanted = 1;
    work->phase = BOWSER_PHASE_IDLE;
    work->mg_pending = BOWSER_MG_RANDOM;
    work->choice_count = 0;
    work->roll_left = 0;
    work->cmd_seq = cmdSeq;
    work->cmd_ack = cmdSeq;
    work->pad_seq = padSeq;
    work->pad_btn = 0;
    work->pad_stk_x = 0;
    work->pad_stk_y = 0;
    work->pad_trig_l = 0;
    work->pad_trig_r = 0;
    work->pad_live = 0;
    work->space_table = 0;
#ifdef TARGET_PC
    BowserBridgeSetSpaceTable(NULL, 0, 0);
#endif
    work->app_link = 0;
    BowserModeBoardLoadExtra(src + 4 + BOWSER_SAVE_PAYLOAD);
    bowserResumePending = 1;
}

s32 BowserModeResumePendingTake(void)
{
    s32 pending = bowserResumePending;
    bowserResumePending = 0;
    return pending;
}

u8 bowserCmdArg0;
s16 bowserCmdArg1;

s32 BowserModeCmdPoll(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 cmd;

    work->frame++;
    if (work->cmd_seq == work->cmd_ack) {
        return BOWSER_CMD_NONE;
    }
    cmd = work->cmd_type;
    bowserCmdArg0 = work->cmd_arg0;
    bowserCmdArg1 = work->cmd_arg1;
    work->cmd_ack = work->cmd_seq;
    return cmd;
}

u16 bowserPadBtn;
u16 bowserPadBtnDown;
s8 bowserPadStkX;
s8 bowserPadStkY;
s8 bowserPadSubX; /* MP7 port: right stick and analog triggers for the MP7 games' twin-stick controls */
s8 bowserPadSubY;
u8 bowserPadTrigL;
u8 bowserPadTrigR;
static u32 bowserPadSeqSeen;
static s32 bowserPadAge;

void BowserModePadLive(s32 on)
{
    bowserModeWork.pad_live = on ? 1 : 0;
    bowserPadBtn = bowserPadBtnDown = 0;
    bowserPadStkX = bowserPadStkY = 0;
    bowserPadSubX = bowserPadSubY = 0;
    bowserPadTrigL = bowserPadTrigR = 0;
    bowserPadSeqSeen = bowserModeWork.pad_seq;
    bowserPadAge = BOWSER_PAD_STALE;
}

s32 BowserModePadPort(void)
{
    u8 port = bowserModeWork.pad_port;
    return (port >= 1 && port <= 4) ? port - 1 : -1;
}

/* port the app's pad is written into: a fixed port, or the one lent for a
 * duel (v15), or -1 */
static s32 BowserPadInjectPort(void)
{
    s32 port = BowserModePadPort();
    if (port < 0 && bowserModeWork.inject_port >= 1 && bowserModeWork.inject_port <= 4) {
        port = bowserModeWork.inject_port - 1;
    }
    return port;
}

/* v14: Bowser's controller as a real GameCube port. Hooked in place of the
 * main loop's "bl HuPadRead" (main.c), so it runs once per frame in every
 * mode, board and minigames alike. When the app streams its gamepad
 * (pad_inject), that port reads exactly as if a controller were plugged
 * into it. Without fresh data from the app the port is left alone, so a
 * real controller in that port (set up in Dolphin) works as usual. */
static u32 bowserInjSeq;
static s32 bowserInjAge = BOWSER_PAD_STALE;
static u16 bowserInjPrev;
static u16 bowserInjPrev7; /* the same for the buttons as MP5, MP6 and MP7 games read them */
#define BOWSER_INJ_DPAD (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_UP | PAD_BUTTON_DOWN)
static u8 bowserInjDirPrev;

/* v17h: what the app's debug box shows about memory and the heroes. Only
 * on the board (space_table is set there and cleared when it closes). */
static u32 bowserDbgTick;
static u8 bowserDbgOnBoard;
extern s32 BowserModePauseOpen(void);
static void BowserDebugReadout(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;
    u32 freeBytes;

    if (!work->active || !work->space_table) {
        bowserDbgOnBoard = 0;
        return;
    }
    if (++bowserDbgTick % 10 != 0 && bowserDbgOnBoard) {
        return;
    }
    freeBytes = HuMemHeapSizeGet(HEAP_MODEL) - HuMemUsedMallocSizeGet(HEAP_MODEL);
    if (!bowserDbgOnBoard || freeBytes < work->dbg_heap_low) {
        work->dbg_heap_low = freeBytes;
    }
    bowserDbgOnBoard = 1;
    work->dbg_heap_free = freeBytes;
    work->dbg_hero_shown = 0;
    work->dbg_hero_drawn = 0;
    for (i = 0; i < 4; i++) {
        s16 mdl = BoardPlayerModelGet(i);
        s16 id;
        if (mdl < 0) {
            continue;
        }
        if (BoardModelVisibilityGet(mdl)) {
            work->dbg_hero_shown |= 1 << i;
        }
        id = BoardModelIDGet(mdl);
        if (id >= 0 && id < HU3D_MODEL_MAX && !(Hu3DData[id].attr & HU3D_ATTR_DISPOFF)) {
            work->dbg_hero_drawn |= 1 << i;
        }
    }
    work->dbg_pause = (u8)BowserModePauseOpen();
}

/* v17z40: frames since the bridge last bumped app_beat (its heartbeat, every
 * half second, whether or not the app's page is showing) */
static u32 bowserBeatSeen;
static s32 bowserBeatAge = 10000;

/* QA4: frames since Bowser's own port last had a controller in it (a real one, set up in Dolphin) */
static s32 bowserPortGone;

s32 BowserModePadSynced(void)
{
    BowserModeWork *work = &bowserModeWork;

    if (!work->active) {
        return 0;
    }
    if (BowserModePadPort() >= 0 && !work->pad_inject) {
        return bowserPortGone < BOWSER_PORT_GONE; /* a controller plugged into Bowser's own port in Dolphin */
    }
    return work->pad_synced && bowserBeatAge < BOWSER_SYNC_STALE;
}

/* QA4: a 1v1 battle with Bowser as player 1 is on (BowserModeMGSetup, BowserMp7BattleLaunch) */
static s32 bowserDuelOn;

void BowserModeDuelSeatSet(s32 on)
{
    bowserDuelOn = on;
}

/* Who plays Bowser in that duel right now. An MP5, MP6 or MP7 duel starts his seat as a COM's either way (the game
 * then sets its COM up). Every duel follows this each frame, so a controller can drop and come back at any time. */
s32 BowserModeDuelSeat(void)
{
    if (!bowserDuelOn || !bowserModeWork.active) {
        return BOWSER_SEAT_NONE;
    }
    return BowserModePadSynced() ? BOWSER_SEAT_PLAYER : BOWSER_SEAT_COM;
}

static s32 bowserPauseReqAge; /* v17z37 */
static s32 bowserTauntReqAge;

void BowserHook_PadRead(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 port;
    u16 btn;
    u16 btn7;
    u8 dir;

    HuPadRead();
    work->ext = 1; /* MP7 port: the bridge may write pad_sub_x/y (0xD4-0xD5) */
    BowserDebugReadout();
    {
        s16 pieceMdl = -1;
        s32 walking = 0;
        s32 diceActive = 0;
        if (work->active && work->space_table) {
            BowserBoardPieceTelemetryGet(&pieceMdl, &walking, &diceActive);
        }
        BowserLiveTelemetryBoardTick(pieceMdl, walking, diceActive);
    }
    if (work->app_beat != bowserBeatSeen) {
        bowserBeatSeen = work->app_beat;
        bowserBeatAge = 0;
    }
    else if (bowserBeatAge < 10000) {
        bowserBeatAge++;
    }
    /* v17z37: the app's pause and taunt requests are taken by the board
     * (pause.c, BowserTauntUpdate). One the board can't act on soon (a
     * minigame, a cutscene that blocks pausing) is dropped, so it never
     * fires much later by surprise. */
    if (work->pause_req != BOWSER_PAUSE_NONE) {
        if (++bowserPauseReqAge > BOWSER_REQ_TIMEOUT) {
            work->pause_req = BOWSER_PAUSE_NONE;
        }
    }
    else {
        bowserPauseReqAge = 0;
    }
    if (work->taunt_req) {
        if (++bowserTauntReqAge > BOWSER_REQ_TIMEOUT / 4) {
            work->taunt_req = 0;
        }
    }
    else {
        bowserTauntReqAge = 0;
    }
    /* v17: Bowser's live controls in a hazard minigame. Taken every frame
     * here, so a tap in the app reaches the game at once whatever the
     * minigame is doing. Only MG_LIVE commands are taken; anything else is
     * left for whoever polls next. */
    if (work->active && work->phase == BOWSER_PHASE_MG_LIVE && work->cmd_seq != work->cmd_ack
        && work->cmd_type == BOWSER_CMD_MG_LIVE) {
        if (work->cmd_arg0 < sizeof(work->mg_plan)) {
            work->mg_plan[work->cmd_arg0] = (u8)work->cmd_arg1;
        }
        work->cmd_ack = work->cmd_seq;
    }
    /* v15c: keep the app's star where the game's star is. The star moves
     * in the start ceremony and whenever a hero buys it, and v15 only
     * updated it when the board loaded and on Bowser's turn. */
    if (work->active && work->space_table) {
        work->star_space = BowserModeStarSpaceGet();
    }
    port = BowserPadInjectPort();
    if (BowserModePadPort() >= 0 && HuPadErr[BowserModePadPort()] == PAD_ERR_NO_CONTROLLER) {
        if (bowserPortGone < BOWSER_PORT_GONE) {
            bowserPortGone++;
        }
    }
    else {
        bowserPortGone = 0;
    }
    if (work->pad_seq != bowserInjSeq) {
        bowserInjSeq = work->pad_seq;
        bowserInjAge = 0;
    }
    else if (bowserInjAge < BOWSER_PAD_STALE) {
        bowserInjAge++;
    }
    if (port < 0 || !work->pad_inject || bowserInjAge >= BOWSER_PAD_STALE) {
        bowserInjPrev = 0;
        bowserInjPrev7 = 0;
        bowserInjDirPrev = 0;
        return;
    }
    btn = work->pad_btn;
    dir = btn & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_UP | PAD_BUTTON_DOWN);
    if (work->pad_stk_x < -30) {
        dir |= PAD_BUTTON_LEFT;
    }
    else if (work->pad_stk_x > 30) {
        dir |= PAD_BUTTON_RIGHT;
    }
    if (work->pad_stk_y > 30) {
        dir |= PAD_BUTTON_UP;
    }
    else if (work->pad_stk_y < -30) {
        dir |= PAD_BUTTON_DOWN;
    }
    HuPadBtn[port] = btn & ~(PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_UP | PAD_BUTTON_DOWN);
    HuPadBtnDown[port] = (btn & ~bowserInjPrev) & ~(PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_UP | PAD_BUTTON_DOWN);
    HuPadBtnRep[port] = HuPadBtnDown[port];
    HuPadStkX[port] = work->pad_stk_x;
    HuPadStkY[port] = work->pad_stk_y;
    HuPadSubStkX[port] = work->pad_sub_x; /* MP7 port: the app's right stick (0 from an older bridge) */
    HuPadSubStkY[port] = work->pad_sub_y;
    HuPadTrigL[port] = work->pad_trig_l;
    HuPadTrigR[port] = work->pad_trig_r;
    HuPadDStk[port] = dir;
    HuPadDStkRep[port] = dir & ~bowserInjDirPrev;
    HuPadErr[port] = 0;
    /* QA3: MP5, MP6 and MP7 games read their buttons from their own pair of arrays (pad.c), which stayed empty:
     * in their duels the app's stick worked and its buttons did not. Triggers count from 105 there. */
    btn7 = btn;
    if (work->pad_trig_l > 105) {
        btn7 |= PAD_TRIGGER_L;
    }
    if (work->pad_trig_r > 105) {
        btn7 |= PAD_TRIGGER_R;
    }
    Mp7PadBtn[port] = btn7 & ~BOWSER_INJ_DPAD;
    Mp7PadBtnDown[port] = (btn7 & ~bowserInjPrev7) & ~BOWSER_INJ_DPAD;
    bowserInjPrev7 = btn7;
    bowserInjPrev = btn;
    bowserInjDirPrev = dir;
}

s32 BowserModePadFresh(void)
{
    return bowserModeWork.pad_inject && bowserInjAge < BOWSER_PAD_STALE;
}

/* v17i, minigame code: a GameCube port for Bowser's player in a 1-on-1
 * game where the game itself plays Bowser (the Mega hero's wrestle on
 * Bowser's Gnarly Party). His own fixed port, or one lent for the game like
 * the duel's (v15): never heroPort (the hero's port, -1 for a COM hero),
 * and a port no human hero uses if there is one. Returns -1 when Bowser
 * has no controller, so the game keeps playing him. BowserModePortReturn()
 * gives a lent port back. */
s32 BowserModeLendPort(s32 heroPort)
{
    BowserModeWork *work = &bowserModeWork;
    s32 port, p, best = -1;

    if (!work->active) {
        return -1;
    }
    port = BowserModePadPort();
    if (port >= 0) {
        return port;
    }
    /* v17z48 (audit): only a synced controller gets the port. "Fresh" pad
     * data alone no longer counts: the companion streams whatever controller
     * it finds, so with nobody holding Bowser's he got a port and no AI. */
    if (!BowserModePadSynced()) {
        return -1;
    }
    for (p = 0; p < 4; p++) {
        if (p == heroPort) {
            continue;
        }
        if (best < 0) {
            best = p;
        }
        if (!(work->human_ports & (1 << p))) {
            best = p;
            break;
        }
    }
    if (best >= 0) {
        work->inject_port = best + 1;
    }
    return best;
}

void BowserModePortReturn(void)
{
    bowserModeWork.inject_port = 0;
}

void BowserModePadUpdate(void)
{
    BowserModeWork *work = &bowserModeWork;
    u16 btn;
    s32 port = BowserModePadPort();

    if (port >= 0) {
        /* v14: Bowser has a real port (a controller there, or the app's
         * gamepad streamed into it by BowserHook_PadRead) */
        btn = HuPadBtn[port] | HuPadDStk[port];
        bowserPadStkX = HuPadStkX[port];
        bowserPadStkY = HuPadStkY[port];
        bowserPadSubX = HuPadSubStkX[port];
        bowserPadSubY = HuPadSubStkY[port];
        bowserPadTrigL = HuPadTrigL[port];
        bowserPadTrigR = HuPadTrigR[port];
        bowserPadBtnDown = btn & ~bowserPadBtn;
        bowserPadBtn = btn;
        return;
    }

    if (work->pad_seq != bowserPadSeqSeen) {
        bowserPadSeqSeen = work->pad_seq;
        bowserPadAge = 0;
    }
    else if (bowserPadAge < BOWSER_PAD_STALE) {
        bowserPadAge++;
    }
    /* v15: with the app's gamepad as Bowser's controller (pad_inject) the
     * app streams all the time, so no pad_live handshake is needed */
    if ((!work->pad_live && !work->pad_inject) || bowserPadAge >= BOWSER_PAD_STALE) {
        btn = 0;
        bowserPadStkX = bowserPadStkY = 0;
        bowserPadSubX = bowserPadSubY = 0;
        bowserPadTrigL = bowserPadTrigR = 0;
    }
    else {
        btn = work->pad_btn;
        bowserPadStkX = work->pad_stk_x;
        bowserPadStkY = work->pad_stk_y;
        bowserPadSubX = work->pad_sub_x;
        bowserPadSubY = work->pad_sub_y;
        bowserPadTrigL = work->pad_trig_l;
        bowserPadTrigR = work->pad_trig_r;
    }
    bowserPadBtnDown = btn & ~bowserPadBtn;
    bowserPadBtn = btn;
}

void BowserModeEventSet(s32 event, s32 arg)
{
    bowserModeWork.last_event = event;
    bowserModeWork.last_event_arg = arg;
    bowserModeWork.event_seq++;
}

void BowserModeBPAdd(s32 amount)
{
    s32 bp = bowserModeWork.bp + amount;
    if (bp < 0) {
        bp = 0;
    }
    if (bp > BOWSER_BP_MAX) {
        bp = BOWSER_BP_MAX;
    }
    bowserModeWork.bp = bp;
}

/* QA3: the character in the low 4 bits, and in the high 4 who wears that number (0 nobody), so the app names
 * Toad or Lancelot and not the character whose number they borrowed: 1-7 the guests in CHAR_GUEST_* order,
 * then 8 Lancelot, 9 Shadow, 10 Pangoro, 11 Koopa Troopa. */
static u8 BowserHeroCharGet(s16 charNo)
{
    s32 who = CharGuestGet(charNo) + 1;

    if (who <= 0) {
        return (u8)charNo;
    }
    if (CharGuestIsShadow(charNo)) {
        who = 9;
    }
    else if (CharGuestIsLancelot(charNo)) {
        who = 8;
    }
    else if (CharGuestIsPangoro(charNo)) {
        who = 10;
    }
    else if (who - 1 == CHAR_GUEST_DRYBONES && CharSkinGet(charNo) != 0) {
        who = 11;
    }
    return (u8)((charNo & 0xF) | (who << 4));
}

void BowserModeSync(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;
    s32 j;
    s32 stars = 0;

    work->board_custom = GWBoardCustomGet(); /* v17z105: the app shows Sink Island on the Inferno */

    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        work->hero_space[i] = GWPlayer[i].space_curr;
        work->hero_coins[i] = GWPlayer[i].coins;
        work->hero_stars[i] = GWPlayer[i].stars;
        work->hero_char[i] = BowserHeroCharGet(GWPlayer[i].character);
        stars += GWPlayer[i].stars;
        for (j = 0; j < 3; j++) {
            work->hero_items[i][j] = (work->peek & 1) ? GWPlayer[i].items[j] : -1;
        }
    }
    work->team_stars = stars;
    work->human_ports = 0;
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (!GWPlayerCfg[i].iscom && GWPlayerCfg[i].pad_idx < 4) {
            work->human_ports |= 1 << GWPlayerCfg[i].pad_idx;
        }
    }
    work->block_space = (work->peek & 2) ? GWSystem.block_pos : 0;
    work->turn = GWSystem.turn;
    work->max_turn = GWSystem.max_turn;
}

/* ---- Read-only live 3D telemetry ("BTL1", 512 bytes) for Bowser GamePad v3 ---- */
BowserLiveTelemetry bowserLiveTelemetry = {
    { 'B', 'T', 'L', '1' },
    BTL_VERSION,
    BTL_SIZE,
};

typedef char btlPlayerSizeCheck[(sizeof(BtlPlayer) == 0x30) ? 1 : -1];
typedef char btlHotspotSizeCheck[(sizeof(BtlHotspot) == 0x10) ? 1 : -1];
typedef char btlTotalSizeCheck[(sizeof(BowserLiveTelemetry) == BTL_SIZE) ? 1 : -1];

static Vec prevHeroPos[4];
static Vec prevBowserPos;

void BowserLiveTelemetryBoardTick(s16 bowserPieceMdl, s32 bowserWalking, s32 bowserDiceActive)
{
    BowserLiveTelemetry *t = &bowserLiveTelemetry;
    BowserModeWork *w = &bowserModeWork;
    Vec pos, spPos;
    s32 i, hSlot = 0;
    s32 onBoard;

    t->magic[0] = 'B';
    t->magic[1] = 'T';
    t->magic[2] = 'L';
    t->magic[3] = '1';
    t->version = BTL_VERSION;
    t->size = BTL_SIZE;
    t->frame++;
    t->overlay_id = (u16)omcurovl;
    t->board_id = GWSystem.board;
    t->board_custom = (u8)GWBoardCustomGet();
    t->mg_no = w->mg_no;

    onBoard = (w->active && w->space_table != 0 && BoardSpaceCountGet(0) > 0);
    if (w->phase == BOWSER_PHASE_MG_LIVE || w->phase == BOWSER_PHASE_MG_CANNON
        || w->phase == BOWSER_PHASE_MG_BOMB || w->phase == BOWSER_PHASE_MG_WAIT) {
        t->game_mode = BTL_MODE_MINIGAME;
    } else if (onBoard) {
        t->game_mode = BTL_MODE_BOARD;
    } else {
        t->game_mode = BTL_MODE_MENU;
    }

    if (!onBoard) {
        return;
    }

    if (w->phase >= BOWSER_PHASE_PLAN && w->phase <= BOWSER_PHASE_MOVING) {
        t->active_player = 4;
    } else if (GWSystem.player_curr >= 0 && GWSystem.player_curr < 4) {
        t->active_player = (u8)GWSystem.player_curr;
    } else {
        t->active_player = 0xFF;
    }

    t->cam_pos[0] = boardCamera.pos.x;
    t->cam_pos[1] = boardCamera.pos.y;
    t->cam_pos[2] = boardCamera.pos.z;
    t->cam_target[0] = boardCamera.target.x;
    t->cam_target[1] = boardCamera.target.y;
    t->cam_target[2] = boardCamera.target.z;
    t->cam_fov = boardCamera.fov > 1.0f ? boardCamera.fov : 35.0f;

    t->star_space = w->star_space;
    if (w->star_space > 0 && BoardSpacePosGet(0, w->star_space, &spPos) == 0) {
        t->star_pos[0] = spPos.x;
        t->star_pos[1] = spPos.y + 110.0f;
        t->star_pos[2] = spPos.z;
        t->star_visible = 1;
    } else {
        t->star_visible = 0;
    }

    if (bowserPieceMdl >= 0) {
        Vec rot;
        BoardModelPosGet(bowserPieceMdl, &pos);
        BoardModelRotGet(bowserPieceMdl, &rot);
        t->bowser_pos[0] = pos.x;
        t->bowser_pos[1] = pos.y;
        t->bowser_pos[2] = pos.z;
        t->bowser_yaw = rot.y;
        t->bowser_flags = BTL_BFLAG_VISIBLE;
        if (bowserDiceActive) {
            t->bowser_action = (w->phase == BOWSER_PHASE_ROLL) ? BTL_ACT_DICE_SPINNING : BTL_ACT_DICE_HIT;
        } else if (bowserWalking || w->phase == BOWSER_PHASE_MOVING) {
            t->bowser_action = BTL_ACT_WALKING;
        } else if (pos.y > prevBowserPos.y + 6.0f) {
            t->bowser_action = BTL_ACT_JUMPING;
        } else {
            t->bowser_action = BTL_ACT_IDLE;
        }
        prevBowserPos = pos;
    } else if (w->space > 0 && BoardSpacePosGet(0, w->space, &spPos) == 0) {
        t->bowser_pos[0] = spPos.x;
        t->bowser_pos[1] = spPos.y;
        t->bowser_pos[2] = spPos.z;
        t->bowser_flags = BTL_BFLAG_VISIBLE;
        t->bowser_action = BTL_ACT_IDLE;
    } else {
        t->bowser_flags = 0;
    }
    t->bowser_dice_val = (u8)(w->dice[0] + w->dice[1] + w->dice[2] + w->dice4);
    t->bowser_steps_left = w->roll_left;
    t->bowser_anim_frame = t->frame;

    for (i = 0; i < 4; i++) {
        BtlPlayer *p = &t->players[i];
        PlayerState *gw = &GWPlayer[i];
        float dx, dz, dy;

        memset(p, 0, sizeof(*p));
        p->char_id = w->hero_char[i];
        p->space_curr = gw->space_curr;
        p->space_next = gw->space_next;
        p->spaces_left = (u8)(gw->roll > 0 ? gw->roll : 0);
        p->dice_val = p->spaces_left;
        p->dice_count = (gw->size == 2) ? 2 : 1;
        p->scale = (gw->size == 1) ? 0.55f : (gw->size == 2) ? 1.85f : 1.0f;

        if (BoardSpacePosGet(0, gw->space_curr, &spPos) == 0) {
            p->ground_y = spPos.y;
        }

        if (boardPlayerMdl[i] >= 0) {
            BoardPlayerPosGet(i, &pos);
            p->pos[0] = pos.x;
            p->pos[1] = pos.y;
            p->pos[2] = pos.z;
            p->yaw = BoardPlayerRotYGet(i);
            p->vel_y = pos.y - p->ground_y;
            p->flags = BTL_PFLAG_VISIBLE | BTL_PFLAG_ALIVE;
            if (gw->size == 2) {
                p->flags |= BTL_PFLAG_MEGA;
            } else if (gw->size == 1) {
                p->flags |= BTL_PFLAG_MINI;
            }
            if (gw->bowser_suit) {
                p->flags |= BTL_PFLAG_BOWSER_SUIT;
            }

            dx = pos.x - prevHeroPos[i].x;
            dz = pos.z - prevHeroPos[i].z;
            dy = pos.y - p->ground_y;
            if (BoardPlayerDiceJumpCheck(i)) {
                p->action = BTL_ACT_DICE_HIT;
            } else if (dy > 18.0f) {
                p->action = BTL_ACT_JUMPING;
            } else if (dx * dx + dz * dz > 1.5f) {
                p->action = BTL_ACT_WALKING;
            } else if (t->active_player == i && gw->roll == 0 && w->phase == BOWSER_PHASE_IDLE) {
                p->action = BTL_ACT_DICE_SPINNING;
            } else {
                p->action = BTL_ACT_IDLE;
            }
            p->anim_frame = (u16)(BoardPlayerMotionTimeGet(i) * 10.0f);
            prevHeroPos[i] = pos;
        } else if (BoardSpacePosGet(0, gw->space_curr, &spPos) == 0) {
            p->pos[0] = spPos.x;
            p->pos[1] = spPos.y;
            p->pos[2] = spPos.z;
            p->flags = BTL_PFLAG_VISIBLE | BTL_PFLAG_ALIVE;
        }
    }

    memset(t->hotspots, 0, sizeof(t->hotspots));
    for (i = 0; i < BOWSER_TRAP_MAX && hSlot < BTL_HOTSPOT_MAX; i++) {
        if (w->trap_space[i] > 0 && BoardSpacePosGet(0, w->trap_space[i], &spPos) == 0) {
            t->hotspots[hSlot].id = w->trap_space[i];
            t->hotspots[hSlot].kind = BTL_HOT_TRAP;
            t->hotspots[hSlot].flags = w->trap_type[i];
            t->hotspots[hSlot].pos[0] = spPos.x;
            t->hotspots[hSlot].pos[1] = spPos.y;
            t->hotspots[hSlot].pos[2] = spPos.z;
            hSlot++;
        }
    }
    if (w->thwomp_space > 0 && hSlot < BTL_HOTSPOT_MAX
        && BoardSpacePosGet(0, w->thwomp_space, &spPos) == 0) {
        t->hotspots[hSlot].id = w->thwomp_space;
        t->hotspots[hSlot].kind = BTL_HOT_THWOMP;
        t->hotspots[hSlot].flags = 1;
        t->hotspots[hSlot].pos[0] = spPos.x;
        t->hotspots[hSlot].pos[1] = spPos.y;
        t->hotspots[hSlot].pos[2] = spPos.z;
        hSlot++;
    }
}

void BowserLiveTelemetryMgSet(u16 mgNo, const Vec *arenaCenter, float arenaRadius,
    const Vec *bowserPos, float bowserYaw, const Vec *bowserAim, u8 bowserFlags)
{
    BowserLiveTelemetry *t = &bowserLiveTelemetry;
    t->frame++;
    t->game_mode = BTL_MODE_MINIGAME;
    t->mg_no = mgNo;
    t->active_player = 4;
    if (arenaCenter) {
        t->mg_arena_center[0] = arenaCenter->x;
        t->mg_arena_center[1] = arenaCenter->y;
        t->mg_arena_center[2] = arenaCenter->z;
    }
    t->mg_arena_radius = arenaRadius > 10.0f ? arenaRadius : 900.0f;
    if (bowserPos) {
        t->bowser_pos[0] = bowserPos->x;
        t->bowser_pos[1] = bowserPos->y;
        t->bowser_pos[2] = bowserPos->z;
    }
    t->bowser_yaw = bowserYaw;
    if (bowserAim) {
        t->bowser_aim[0] = bowserAim->x;
        t->bowser_aim[1] = bowserAim->y;
        t->bowser_aim[2] = bowserAim->z;
    }
    t->bowser_flags = bowserFlags | BTL_BFLAG_VISIBLE;
    t->bowser_action = BTL_ACT_CELEBRATING;
}

void BowserLiveTelemetryMgHeroSet(s32 idx, const Vec *pos, float yaw, u8 alive, u8 action)
{
    BtlPlayer *p;
    if (idx < 0 || idx >= 4) {
        return;
    }
    p = &bowserLiveTelemetry.players[idx];
    if (pos) {
        p->pos[0] = pos->x;
        p->pos[1] = pos->y;
        p->pos[2] = pos->z;
    }
    p->yaw = yaw;
    p->flags = (u8)(BTL_PFLAG_VISIBLE | (alive ? BTL_PFLAG_ALIVE : 0));
    p->action = action;
    p->scale = 1.0f;
}

void BowserLiveTelemetryHotspotSet(s32 slot, s16 id, u8 kind, u8 flags, const Vec *pos)
{
    BtlHotspot *h;
    if (slot < 0 || slot >= BTL_HOTSPOT_MAX) {
        return;
    }
    h = &bowserLiveTelemetry.hotspots[slot];
    h->id = id;
    h->kind = kind;
    h->flags = flags;
    if (pos) {
        h->pos[0] = pos->x;
        h->pos[1] = pos->y;
        h->pos[2] = pos->z;
    }
}
