/**
 * @file start.c
 * @brief Handles the start of the game board.
 * 
 * @details This file contains everything needed to start the game board,
 * including the creation of the player start objects, the execution of the
 * start roll, and the initialization of the camera and host. 
 */
#include "game/board/windmill.h"
#include "game/board/mpsboard.h" /* Mario Party Superstars boards */
#include "game/board/start.h"
#include "game/audio.h"
#include "game/gamework_data.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"
#include "game/board/audio.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/roll.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/tutorial.h"
#include "game/board/ui.h"
#include "game/board/window.h"
#include "game/board/mp3board.h"

#include "dolphin.h"
#include "ext_math.h"
#include <string.h>

typedef struct {
    struct {
        u8 isBoardVisible : 1;
        u8 state : 3;
        u8 index : 2;
        u8 isActionable : 1;
        u8 hasRolled : 1;
    };
    u8 delay;
    u8 time;
    s8 _unused;  // Seems to be totally unused. Maybe padding?
    s8 digit;
    s16 yRot;
    s16 diceMdl;
    s16 model;
    s16 diceParManId;
    s8 tutJumpCountdown;
} PlayerStartWork;

static void DestroyStart(void);
static void ExecStart(void);
static void ShowLogo(void);
static void FocusStart(void);
static void CreatePlayerStart(void);
static void ExecPlayerStart(omObjData *arg0);
static void PlayerFall(omObjData *arg0, PlayerStartWork *arg1);
static void PlayerWaitSpeak(omObjData *arg0, PlayerStartWork *arg1);
static void PlayerDiceFall(omObjData *arg0, PlayerStartWork *arg1);
static void PlayerDiceRoll(omObjData *arg0, PlayerStartWork *arg1);
static void PlayerDiceNumShow(omObjData *arg0, PlayerStartWork *arg1);
static void PlayerDiceNumHide(omObjData *arg0, PlayerStartWork *arg1);
static void SetPlayerStartState(s32 arg0, s32 arg1);
static s32 GetPlayerStartState(s32 arg0);
static void ExecStartRoll(void);
static void InitCamera(void);
static void InitHost(void);
static void CreateTapWin(void);
static void OrderPlayers(void);

static Vec spacePos;
static Vec camStartFocusPos;

static s16 hostMdl;
static s16 startSpace;
static s8 playerOrderNew[4];
static s8 playerOrderOld[4];
static Process *startProc;

static s16 logoSprGrp = -1;
static s16 logoSpr = -1;
static s16 camFocus = -1;
static s16 tapWin = -1;
static s32 streamStatus = -1;

static s8 tutorialRollTbl[] = {
    0x02, 0x08, 0x06, 0x00
};

static omObjData *playerStartObj[4] = {
    NULL, NULL, NULL, NULL
};

static s32 hitFX[4] = {
    -1, -1, -1, -1
};

u32 (*boardStartMesHook)(s32 no, s16 focusMdl) = NULL; /* Super Mario Party boards: their own opening; 0 = MP4's text */

static s32 startMesTbl[9][5] = {
    { MAKE_MESSID(0x15, 0x01), MAKE_MESSID(0x15, 0x07), MAKE_MESSID(0x15, 0x0D), MAKE_MESSID(0x15, 0x16), MAKE_MESSID(0x15, 0x1C) },
    { MAKE_MESSID(0x15, 0x02), MAKE_MESSID(0x15, 0x08), MAKE_MESSID(0x15, 0x0E), MAKE_MESSID(0x15, 0x17), MAKE_MESSID(0x15, 0x1D) },
    { MAKE_MESSID(0x15, 0x03), MAKE_MESSID(0x15, 0x09), MAKE_MESSID(0x15, 0x0F), MAKE_MESSID(0x15, 0x18), MAKE_MESSID(0x15, 0x1E) },
    { MAKE_MESSID(0x15, 0x04), MAKE_MESSID(0x15, 0x0A), MAKE_MESSID(0x15, 0x10), MAKE_MESSID(0x15, 0x19), MAKE_MESSID(0x15, 0x1F) },
    { MAKE_MESSID(0x15, 0x05), MAKE_MESSID(0x15, 0x0B), MAKE_MESSID(0x15, 0x11), MAKE_MESSID(0x15, 0x1A), MAKE_MESSID(0x15, 0x20) },
    { MAKE_MESSID(0x15, 0x06), MAKE_MESSID(0x15, 0x0C), MAKE_MESSID(0x15, 0x12), MAKE_MESSID(0x15, 0x1B), MAKE_MESSID(0x15, 0x21) },
    { MAKE_MESSID(0x15, 0x01), MAKE_MESSID(0x15, 0x07), MAKE_MESSID(0x15, 0x0D), MAKE_MESSID(0x15, 0x16), MAKE_MESSID(0x15, 0x1C) },
    { MAKE_MESSID(0x15, 0x33), MAKE_MESSID(0x15, 0x34), MAKE_MESSID(0x15, 0x35), MAKE_MESSID(0x15, 0x36), MAKE_MESSID(0x15, 0x37) },
    { MAKE_MESSID(0x15, 0x3B), MAKE_MESSID(0x15, 0x3C), MAKE_MESSID(0x15, 0x3D), MAKE_MESSID(0x15, 0x3E), MAKE_MESSID(0x15, 0x3F) }
};

/* Windmillville, Mario Party 7 style (w01Dll): there is no Star to show at the start */
void (*boardStartStarHook)(void) = NULL;

static s32 logoSprTbl[] = {
    DATA_MAKE_NUM(DATADIR_BOARD, 0x57), DATA_MAKE_NUM(DATADIR_BOARD, 0x58), DATA_MAKE_NUM(DATADIR_BOARD, 0x59),
    DATA_MAKE_NUM(DATADIR_BOARD, 0x5A), DATA_MAKE_NUM(DATADIR_BOARD, 0x5B), DATA_MAKE_NUM(DATADIR_BOARD, 0x5C),
    DATA_MAKE_NUM(DATADIR_BOARD, 0x57), DATA_MAKE_NUM(DATADIR_BOARD, 0x5D), DATA_MAKE_NUM(DATADIR_BOARD, 0x5E)
};

void BoardStartExec(void) {
    startProc = HuPrcChildCreate(ExecStart, 0x2007, 0x3800, 0, boardMainProc);
    HuPrcDestructorSet2(startProc, DestroyStart);
    while (startProc != NULL) {
        HuPrcVSleep();
    }
}

static void DestroyStart(void) {
    if (tapWin != -1) {
        HuWinKill(tapWin);
        tapWin = -1;
    }
    if (logoSprGrp != -1) {
        HuSprGrpKill(logoSprGrp);
        logoSprGrp = -1;
    }
    if (camFocus != -1) {
        BoardModelKill(camFocus);
        camFocus = -1;
    }
    BoardCameraNearFarSet(100.0f, 13000.0f);
    startProc = NULL;
}

static void ExecStart(void) {
    Vec pos;
    s32 i;

    BoardCameraNearFarSet(100.0f, 23000.0f);
    GWSystem.player_curr = -1;
    startSpace = BoardSpaceFlagPosGet(0, 0x80000000, &spacePos);
    if ((GWBoardGet() == BOARD_ID_MAIN3 || GWBoardGet() == BOARD_ID_MAIN6 || GWBoardCustomIsMP6() /* v17z309 MP6 boards (mbLightFuncSet) */) && boardLightResetHook) {
        boardLightResetHook();
    }
    for (i = 0; i < 4; i++) {
        BoardModelVisibilitySet(BoardPlayerModelGet(i), 0);
    }
#ifdef DEBUG_MEM_AUDIT
    HuMemHeapCheckAll("start: before camera"); /* v17z381 diagnostic */
#endif
    InitCamera();
#ifdef DEBUG_MEM_AUDIT
    HuMemHeapCheckAll("start: before window");
#endif
    CreateTapWin();
    InitHost();
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 21);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    _ClearFlag(FLAG_ID_MAKE(1, 28));
    if (!_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        streamStatus = HuAudSStreamPlay(5);
        ShowLogo();
        FocusStart();
        if ((GWBoardGet() == BOARD_ID_MAIN3 || GWBoardGet() == BOARD_ID_MAIN6 || GWBoardCustomIsMP6() /* v17z309 MP6 boards (mbLightFuncSet) */) && boardLightSetHook) {
            boardLightSetHook();
        }
        BoardCameraMotionWait();
    } else {
        BoardMusStart(0, 0x28, 0x7F, 0);
    }
    if (!_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        Mp3CeremonyBegin(MP3_CEREMONY_START, &spacePos, TRUE); /* Kyle 12-20: MP3 boards: on their ceremony picture */
    }
    CreatePlayerStart();
    ExecStartRoll();
    if (Mp3CeremonyOn()) {
        /* Kyle 12-20: one fade from the ceremony picture to the Star: fade out here, and BoardStarShowNext fades
           in on the Star (it skips its own fade-out when the screen is already out) */
        WipeColorSet(255, 255, 255);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 32);
        while (WipeStatGet() != 0) {
            HuPrcVSleep();
        }
        Mp3CeremonyEnd(FALSE);
        if (GWBoardStarHiddenCheck()) {
            WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 32); /* no Star to show: back in on the board */
            while (WipeStatGet() != 0) {
                HuPrcVSleep();
            }
        }
    }
    if (!_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        BoardAudSeqFadeOut(0, 0x1F4);
    }
    if (_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        BoardTutorialHookExec(4, 0);
        WipeColorSet(0, 0, 0);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 21);
        while (WipeStatGet() != 0) {
            HuPrcVSleep();
        }
        for (i = 0; i < 4; i++) {
            BoardPlayerCornerPosSet(i);
        }
        BoardSpacePosGet(0, GWPlayer->space_curr, &pos);
        BoardPlayerPosSetV(0, &pos);
        BoardCameraMoveSet(0);
        BoardCameraViewSet(2);
        BoardCameraMotionWait();
        BoardCameraTargetPlayerSet(0);
        BoardCameraMotionWait();
        BoardCameraMoveSet(1);
        BoardModelVisibilitySet(BoardStarHostMdlGet(), 0);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 21);
        while (WipeStatGet() != 0) {
            HuPrcVSleep();
        }
        HuPrcEnd();
    }
    BoardCameraNearFarSet(100.0f, 13000.0f);
    if (GWBoardGet() == BOARD_ID_EXTRA1 || GWBoardGet() == BOARD_ID_EXTRA2) {
        WipeColorSet(0, 0, 0);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 21);
        while (WipeStatGet() != 0) {
            HuPrcVSleep();
        }
        GWSystem.player_curr = 0;
        BoardModelVisibilitySet(hostMdl, 0);
        BoardStatusItemSet(1);
        BoardPlayerCornerPosSet(0);
        BoardPlayerCornerPosSet(1);
        BoardPlayerCornerPosSet(2);
        BoardPlayerCornerPosSet(3);
        BoardPlayerPosSetV(0, &spacePos);
        BoardCameraMoveSet(0);
        BoardCameraViewSet(2);
        BoardCameraMotionWait();
        BoardCameraMoveSet(1);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 21);
        while (WipeStatGet() != 0) {
            HuPrcVSleep();
        }
    } else if (boardStartStarHook && (GWBoardCustomGet() == GW_BOARD_CUSTOM_WINDMILL || GWBoardCustomGet() == GW_BOARD_CUSTOM_NEON /* v17z127 */
                                  || GWBoardCustomGet() == GW_BOARD_CUSTOM_CLOCKWORK /* v17z303: MP6 w06 opening (fn_1_E104 / E224) */
                                  || GWBoardCustomGet() == GW_BOARD_CUSTOM_GADD /* v17z306: MP6 w02 opening (mbOpeningInstHookSet fn_30F4) */
                                  || GWBoardCustomGet() == GW_BOARD_CUSTOM_CASTAWAY /* v17z316: MP6 w05 opening (fn_1_1FB8) */
                                  || GWBoardCustomIsMP5() /* MP5 boards 12-21: MP5's DK spot + opening capsules (mp5engine.c) */)) {
        boardStartStarHook();
    } else {
        BoardStarShowNext(-1);
    }
    HuPrcEnd();
}

/* v17z431: Mario Party 1 two-layer board title logo intro, matching each board's original N64 ROM animation
   (overlay rom 0x2a2500-0x2a9970, funcs 0x800f6854..0x800f73fc, pos_tbl 0x800fd554).
   Layer textures in w41-w48 files 113 (base/bg) and 114 (name/fg) are scaled by 1.44x native MP1 (0.72x 2x PNG). */
#define MP1_LOGO_S 1.44f
#define MP1_LOGO_X(mx) (((float)(mx) - 160.0f) * MP1_LOGO_S)
#define MP1_LOGO_Y(my) (((float)(my) - 90.0f) * MP1_LOGO_S)

static BOOL ShowMp1Logo(void) {
    s16 bgSpr;
    s16 fgSpr;
    s32 board;
    s32 bgFile;
    s32 fgFile;
    s16 angleS;
    float angleF;
    float scale;
    float amp;
    float deg;
    float x;
    float y;
    float rx;
    float ry;
    float bgX;
    float bgY;
    float fgX;
    float fgY;

    bgFile = DATA_MAKE_NUM(DATADIR_W01, BOARD_MP1_LOGO_BG_FILE);
    fgFile = DATA_MAKE_NUM(DATADIR_W01, BOARD_MP1_LOGO_FG_FILE);
    if (HuDataDirFileCountGet(DATA_MAKE_NUM(DATADIR_W01, 0)) <= BOARD_MP1_LOGO_FG_FILE
        || HuDataPackedSizeGet(bgFile) <= 16
        || HuDataPackedSizeGet(fgFile) <= 16) {
        return FALSE;
    }
    board = GWBoardCustomGet();
    bgX = 0.0f;
    bgY = 0.0f;
    fgX = 0.0f;
    fgY = 0.0f;
    logoSprGrp = HuSprGrpCreate(2);
    HuSprGrpPosSet(logoSprGrp, 288.0f, 232.0f);
    /* member 0 = bg (prio 1000), member 1 = fg (prio 999, drawn on top) */
    BoardSpriteCreate(bgFile, 1000, 0, &bgSpr);
    BoardSpriteCreate(fgFile, 999, 0, &fgSpr);
    HuSprGrpMemberSet(logoSprGrp, 0, bgSpr);
    HuSprGrpMemberSet(logoSprGrp, 1, fgSpr);
    HuSprAttrSet(logoSprGrp, 0, HUSPR_ATTR_NOANIM | HUSPR_ATTR_LINEAR | HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(logoSprGrp, 1, HUSPR_ATTR_NOANIM | HUSPR_ATTR_LINEAR | HUSPR_ATTR_DISPOFF);
    HuSprScaleSet(logoSprGrp, 0, 1.0f, 1.0f);
    HuSprScaleSet(logoSprGrp, 1, 1.0f, 1.0f);

    if (board == GW_BOARD_CUSTOM_DK) {
        /* 0x800f6854: base (160,84) zooms 0->1 (+0.2/f), wait 34f, swap to full (160,84) with bounce */
        bgX = MP1_LOGO_X(160);
        bgY = MP1_LOGO_Y(84);
        fgX = MP1_LOGO_X(160);
        fgY = MP1_LOGO_Y(84);
        HuSprPosSet(logoSprGrp, 0, bgX, bgY);
        HuSprPosSet(logoSprGrp, 1, fgX, fgY);
        HuPrcSleep(30);
        HuSprAttrReset(logoSprGrp, 0, HUSPR_ATTR_DISPOFF);
        for (scale = 0.0f; scale <= 1.0f; scale += 0.2f) {
            HuSprScaleSet(logoSprGrp, 0, scale > 0.01f ? scale : 0.01f, scale > 0.01f ? scale : 0.01f);
            HuPrcVSleep();
        }
        HuSprScaleSet(logoSprGrp, 0, 1.0f, 1.0f);
        HuPrcSleep(34);
        HuSprAttrSet(logoSprGrp, 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(logoSprGrp, 1, HUSPR_ATTR_DISPOFF);
        amp = 0.5f;
        deg = 180.0f;
        while (amp > 0.0f) {
            scale = 1.0f + amp * sind(deg);
            HuSprScaleSet(logoSprGrp, 1, scale, scale);
            HuPrcVSleep();
            amp -= 0.033f;
            deg += 30.0f;
        }
        HuSprScaleSet(logoSprGrp, 1, 1.0f, 1.0f);
        HuPrcSleep(12);
    } else if (board == GW_BOARD_CUSTOM_PEACH) {
        /* 0x800f69f8: base slides from left (-161 -> 159, +8/f) at y=80, wait 30f, name unfolds X 0->1 (+0.1/f) */
        bgX = MP1_LOGO_X(159);
        bgY = MP1_LOGO_Y(80);
        fgX = MP1_LOGO_X(162);
        fgY = MP1_LOGO_Y(102);
        HuSprPosSet(logoSprGrp, 0, MP1_LOGO_X(-161), bgY);
        HuSprPosSet(logoSprGrp, 1, fgX, fgY);
        HuPrcSleep(10);
        HuSprAttrReset(logoSprGrp, 0, HUSPR_ATTR_DISPOFF);
        for (x = -161.0f; x < 160.0f; x += 8.0f) {
            HuSprPosSet(logoSprGrp, 0, MP1_LOGO_X(x), bgY);
            HuPrcVSleep();
        }
        HuSprPosSet(logoSprGrp, 0, bgX, bgY);
        HuPrcSleep(30);
        HuSprAttrReset(logoSprGrp, 1, HUSPR_ATTR_DISPOFF);
        for (scale = 0.0f; scale <= 1.0f; scale += 0.1f) {
            HuSprScaleSet(logoSprGrp, 1, scale > 0.01f ? scale : 0.01f, 1.0f);
            HuPrcVSleep();
        }
        HuSprScaleSet(logoSprGrp, 1, 1.0f, 1.0f);
        HuPrcSleep(20);
    } else if (board == GW_BOARD_CUSTOM_YOSHI) {
        /* 0x800f6b18: base (160,84) unfolds Y 0->1 (+0.1/f), wait 34f, name (161,97) pops on */
        bgX = MP1_LOGO_X(160);
        bgY = MP1_LOGO_Y(84);
        fgX = MP1_LOGO_X(161);
        fgY = MP1_LOGO_Y(97);
        HuSprPosSet(logoSprGrp, 0, bgX, bgY);
        HuSprPosSet(logoSprGrp, 1, fgX, fgY);
        HuPrcSleep(10);
        HuSprAttrReset(logoSprGrp, 0, HUSPR_ATTR_DISPOFF);
        for (scale = 0.0f; scale <= 1.0f; scale += 0.1f) {
            HuSprScaleSet(logoSprGrp, 0, 1.0f, scale > 0.01f ? scale : 0.01f);
            HuPrcVSleep();
        }
        HuSprScaleSet(logoSprGrp, 0, 1.0f, 1.0f);
        HuPrcSleep(34);
        HuSprAttrReset(logoSprGrp, 1, HUSPR_ATTR_DISPOFF);
        HuPrcSleep(42);
    } else if (board == GW_BOARD_CUSTOM_WARIO) {
        /* 0x800f6be4: base drops from top (y=-79 -> 81, +16/f) at x=156, damped Y bounce, wait 12f, name pops on */
        bgX = MP1_LOGO_X(156);
        bgY = MP1_LOGO_Y(81);
        fgX = MP1_LOGO_X(161);
        fgY = MP1_LOGO_Y(99);
        HuSprPosSet(logoSprGrp, 0, bgX, MP1_LOGO_Y(-79));
        HuSprPosSet(logoSprGrp, 1, fgX, fgY);
        HuPrcSleep(10);
        HuSprAttrReset(logoSprGrp, 0, HUSPR_ATTR_DISPOFF);
        for (y = -79.0f; y < 81.0f; y += 16.0f) {
            HuSprPosSet(logoSprGrp, 0, bgX, MP1_LOGO_Y(y));
            HuPrcVSleep();
        }
        amp = 16.0f;
        deg = 5.0f;
        while (amp > 1.0f) {
            HuSprPosSet(logoSprGrp, 0, bgX, MP1_LOGO_Y(81.0f + amp * sind(deg)));
            HuPrcVSleep();
            amp -= 0.4f;
            deg += 50.0f;
        }
        HuSprPosSet(logoSprGrp, 0, bgX, bgY);
        HuPrcSleep(12);
        HuSprAttrReset(logoSprGrp, 1, HUSPR_ATTR_DISPOFF);
        HuPrcSleep(27);
    } else if (board == GW_BOARD_CUSTOM_LUIGI) {
        /* 0x800f6dac: base drops from top (-73 -> 87, +16/f), wait 23f, name slides from right (485 -> 165, -16/f), both shake X */
        bgX = MP1_LOGO_X(165);
        bgY = MP1_LOGO_Y(87);
        fgX = MP1_LOGO_X(165);
        fgY = MP1_LOGO_Y(87);
        HuSprPosSet(logoSprGrp, 0, bgX, MP1_LOGO_Y(-73));
        HuSprPosSet(logoSprGrp, 1, MP1_LOGO_X(485), fgY);
        HuPrcSleep(10);
        HuSprAttrReset(logoSprGrp, 0, HUSPR_ATTR_DISPOFF);
        for (y = -73.0f; y < 88.0f; y += 16.0f) {
            HuSprPosSet(logoSprGrp, 0, bgX, MP1_LOGO_Y(y));
            HuPrcVSleep();
        }
        HuSprPosSet(logoSprGrp, 0, bgX, bgY);
        HuPrcSleep(23);
        HuSprAttrReset(logoSprGrp, 1, HUSPR_ATTR_DISPOFF);
        for (x = 485.0f; x >= 166.0f; x -= 16.0f) {
            HuSprPosSet(logoSprGrp, 1, MP1_LOGO_X(x), fgY);
            HuPrcVSleep();
        }
        amp = 16.0f;
        deg = 180.0f;
        while (amp > 1.0f) {
            float dx = amp * sind(deg) * MP1_LOGO_S;
            HuSprPosSet(logoSprGrp, 0, bgX + dx, bgY);
            HuSprPosSet(logoSprGrp, 1, fgX + dx, fgY);
            HuPrcVSleep();
            amp -= 2.0f;
            deg += 50.0f;
        }
        HuSprPosSet(logoSprGrp, 0, bgX, bgY);
        HuSprPosSet(logoSprGrp, 1, fgX, fgY);
        HuPrcSleep(25);
    } else if (board == GW_BOARD_CUSTOM_MARIO) {
        /* 0x800f7054: base spirals into (160,100), wait 20f, name (160,111) zooms 0->1 (+0.2/f) + bounce */
        bgX = MP1_LOGO_X(160);
        bgY = MP1_LOGO_Y(100);
        fgX = MP1_LOGO_X(160);
        fgY = MP1_LOGO_Y(111);
        HuSprPosSet(logoSprGrp, 1, fgX, fgY);
        HuPrcSleep(10);
        rx = 164.0f;
        ry = 54.0f;
        deg = -90.0f;
        HuSprPosSet(logoSprGrp, 0, MP1_LOGO_X(160.0f - 110.0f * sind(deg) + rx), MP1_LOGO_Y(100.0f + 70.0f * cosd(deg) + ry));
        HuSprAttrReset(logoSprGrp, 0, HUSPR_ATTR_DISPOFF);
        while (deg <= 450.0f) {
            HuSprPosSet(logoSprGrp, 0, MP1_LOGO_X(160.0f - 110.0f * sind(deg) + rx), MP1_LOGO_Y(100.0f + 70.0f * cosd(deg) + ry));
            HuPrcVSleep();
            rx -= 1.0f;
            ry -= 1.0f;
            deg += 10.0f;
        }
        HuSprPosSet(logoSprGrp, 0, bgX, bgY);
        HuPrcSleep(20);
        HuSprAttrReset(logoSprGrp, 1, HUSPR_ATTR_DISPOFF);
        for (scale = 0.0f; scale < 1.0f; scale += 0.2f) {
            HuSprScaleSet(logoSprGrp, 1, scale > 0.01f ? scale : 0.01f, scale > 0.01f ? scale : 0.01f);
            HuPrcVSleep();
        }
        amp = 0.3f;
        deg = 0.0f;
        while (amp > 0.0f) {
            scale = 1.0f + amp * sind(deg);
            HuSprScaleSet(logoSprGrp, 1, scale, scale);
            HuPrcVSleep();
            amp -= 0.01f;
            deg += 30.0f;
        }
        HuSprScaleSet(logoSprGrp, 1, 1.0f, 1.0f);
    } else if (board == GW_BOARD_CUSTOM_MAGMA) {
        /* 0x800f7330: base (160,93) unfolds X 0->1 (+0.1/f), wait 34f, name (161,103) pops on */
        bgX = MP1_LOGO_X(160);
        bgY = MP1_LOGO_Y(93);
        fgX = MP1_LOGO_X(161);
        fgY = MP1_LOGO_Y(103);
        HuSprPosSet(logoSprGrp, 0, bgX, bgY);
        HuSprPosSet(logoSprGrp, 1, fgX, fgY);
        HuPrcSleep(10);
        HuSprAttrReset(logoSprGrp, 0, HUSPR_ATTR_DISPOFF);
        for (scale = 0.0f; scale <= 1.0f; scale += 0.1f) {
            HuSprScaleSet(logoSprGrp, 0, scale > 0.01f ? scale : 0.01f, 1.0f);
            HuPrcVSleep();
        }
        HuSprScaleSet(logoSprGrp, 0, 1.0f, 1.0f);
        HuPrcSleep(34);
        HuSprAttrReset(logoSprGrp, 1, HUSPR_ATTR_DISPOFF);
        HuPrcSleep(42);
    } else {
        /* Eternal Star 0x800f73fc: name (160,88) on top zooms 0->1 (+0.1/f), wait 25f, shooting star zips from (811,-80) behind it */
        bgX = MP1_LOGO_X(171);
        bgY = MP1_LOGO_Y(80);
        fgX = MP1_LOGO_X(160);
        fgY = MP1_LOGO_Y(88);
        HuSprPosSet(logoSprGrp, 0, MP1_LOGO_X(811), MP1_LOGO_Y(-80));
        HuSprPosSet(logoSprGrp, 1, fgX, fgY);
        HuPrcSleep(18);
        HuSprAttrReset(logoSprGrp, 1, HUSPR_ATTR_DISPOFF);
        for (scale = 0.0f; scale <= 1.0f; scale += 0.1f) {
            HuSprScaleSet(logoSprGrp, 1, scale > 0.01f ? scale : 0.01f, scale > 0.01f ? scale : 0.01f);
            HuPrcVSleep();
        }
        HuSprScaleSet(logoSprGrp, 1, 1.0f, 1.0f);
        HuPrcSleep(25);
        HuSprAttrReset(logoSprGrp, 0, HUSPR_ATTR_DISPOFF);
        x = 811.0f;
        y = -80.0f;
        while (x >= 171.0f && y < 81.0f) {
            HuSprPosSet(logoSprGrp, 0, MP1_LOGO_X(x), MP1_LOGO_Y(y));
            HuPrcVSleep();
            x -= 64.0f;
            y += 16.0f;
        }
        HuSprPosSet(logoSprGrp, 0, bgX, bgY);
        HuPrcSleep(30);
    }

    HuPrcSleep(60);
    for (angleS = 0; angleS < 90; angleS += 4) {
        OSs16tof32(&angleS, &angleF);
        scale = cosd(angleF);
        HuSprScaleSet(logoSprGrp, 0, scale, scale);
        HuSprScaleSet(logoSprGrp, 1, scale, scale);
        HuPrcVSleep();
    }
    HuSprGrpKill(logoSprGrp);
    logoSprGrp = -1;
    return TRUE;
}

static void ShowLogo(void) {
    float scale;
    float angleF;
    s16 angleS;
    s16 anglePosY;
    s32 logoFile;

    /* v17z103: the ported boards' own title cards (Kyle's pictures), the last file of their archive:
       w71.bin 36 (Grand Canal, since w71 test4), w76.bin 34 (Bowser's Enchanted Inferno, since w76 test2) */
    logoFile = logoSprTbl[GWBoardGet()];
    if (GWBoardCustomIsMP6()) {
        static const s32 mp6SplashCard[6] = { 315, 929, 556, 929, 661, 555 };
        s32 idx = GWBoardCustomGet() - GW_BOARD_CUSTOM_MP6_FIRST;
        if (idx < 0 || idx >= 6 || HuDataDirFileCountGet(DATA_MAKE_NUM(DATADIR_W01, 0)) <= mp6SplashCard[idx]) {
            return;
        }
        logoFile = DATA_MAKE_NUM(DATADIR_W01, mp6SplashCard[idx]); /* v17z434: MP6 title card */
    }
    if (GWBoardCustomIsMP1() && ShowMp1Logo()) {
        return; /* v17z431: authentic two-layer Mario Party 1 intro logo animation */
    }
    if (GWBoardCustomGet() == GW_BOARD_CUSTOM_GCANAL) {
        logoFile = DATA_MAKE_NUM(DATADIR_W01, 36);
    } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_INFERNO) {
        logoFile = DATA_MAKE_NUM(DATADIR_W01, 34);
    } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_PAGODA) {
        logoFile = DATA_MAKE_NUM(DATADIR_W01, 38); /* v17z111: Kyle's picture, w72.bin 38 since w72 test2 */
    } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_NEON) {
        logoFile = DATA_MAKE_NUM(DATADIR_W01, 37); /* v17z131: Kyle's picture, w74.bin 37 since w74 test3 */
    } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_PYRAMID) {
        logoFile = DATA_MAKE_NUM(DATADIR_W01, 43); /* Kyle's picture (a placeholder), w75.bin 43 since w75 test3 (v17z132) */
    } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_WINDMILL) {
        logoFile = DATA_MAKE_NUM(DATADIR_W01, 56); /* v17z151: Kyle's picture, w73.bin 56 since w73 test5 */
    } else if (GWBoardCustomIsSMP()) {
        logoFile = DATA_MAKE_NUM(DATADIR_W01, 99); /* Super Mario Party boards: card.anm */
    } else if (BoardMp3CardHas()) {
        logoFile = DATA_MAKE_NUM(DATADIR_W01, BOARD_MP3_CARD_FILE); /* v17z405: Kyle's MP3 title card (add_mp3select.py) */
    }
    logoSprGrp = HuSprGrpCreate(1);
    BoardSpriteCreate(logoFile, 1000, 0, &logoSpr);
    HuSprGrpMemberSet(logoSprGrp, 0, logoSpr);
    HuSprAttrSet(logoSprGrp, 0, 1);
    HuSprAttrSet(logoSprGrp, 0, 8);
    HuSprScaleSet(logoSprGrp, 0, 0.01f, 0.01f);
    HuSprGrpPosSet(logoSprGrp, 288.0f, 240.0f);
    for (angleS = 0; angleS < 90; angleS += 4) {
        OSs16tof32(&angleS, &angleF);
        scale = sind(angleF);
        HuSprScaleSet(logoSprGrp, 0, scale, scale);
        HuPrcVSleep();
    }
    HuSprScaleSet(logoSprGrp, 0, 1.0f, 1.0f);
    for (angleS = 0; angleS < 540; angleS += 4) {
        anglePosY = angleS % 180;
        OSs16tof32(&anglePosY, &angleF);
        scale = 1.0 + 0.7f * sind(angleF);
        HuSprScaleSet(logoSprGrp, 0, scale, scale);
        HuPrcVSleep();
    }
    HuSprScaleSet(logoSprGrp, 0, 1.0f, 1.0f);
    HuPrcSleep(0x78);
    for (angleS = 0; angleS < 90; angleS += 4) {
        OSs16tof32(&angleS, &angleF);
        scale = cosd(angleF);
        HuSprScaleSet(logoSprGrp, 0, scale, scale);
        HuPrcVSleep();
    }
    HuSprGrpKill(logoSprGrp);
    logoSprGrp = -1;
}

static void FocusStart(void) {
    Vec boardPos;
    Vec offset;
    Vec offset2;
    Vec camRot;
    float zoom;
    u32 i;

    for (zoom = 14000.0f; zoom >= 2000.0f; zoom -= 50.0f) {
        BoardCameraZoomSet(zoom);
        HuPrcVSleep();
    }
    BoardCameraZoomSet(2000.0f);
    BoardModelPosGet(camFocus, &boardPos);
    offset.x = spacePos.x + 150.0f;
    offset.y = spacePos.y + 100.0f;
    offset.z = spacePos.z + 150.0f;
    VECSubtract(&offset, &boardPos, &offset2);
    offset2.x /= 120.0f;
    offset2.y /= 120.0f;
    offset2.z /= 120.0f;
    HuAudSStreamFadeOut(streamStatus, 0x1388);
    for (i = 0; i < 120; i++) {
        VECAdd(&offset2, &boardPos, &boardPos);
        BoardModelPosSetV(camFocus, &boardPos);
        HuPrcVSleep();
    }
    BoardModelPosSetV(camFocus, &offset);
    camRot.x = -22.0f;
    camRot.y = 0.0f;
    camRot.z = 0.0f;
    BoardCameraMotionStartEx(camFocus, &camRot, NULL, 1500.0f, -1.0f, 21);
}

static void CreatePlayerStart(void) {
    Vec boardPos;
    float offsetX;
    omObjData *boardObj;
    PlayerStartWork *boardData;
    s8 i;

    BoardModelPosGet(camFocus, &boardPos);
    for (i = 0; i < 4; i++) {
        playerOrderOld[i] = i;
        boardObj = omAddObjEx(boardObjMan, 0x100, 0, 0, -1, ExecPlayerStart);
        playerStartObj[i] = boardObj;
        boardData = OM_GET_WORK_PTR(boardObj, PlayerStartWork);
        boardData->isBoardVisible = 0;
        boardData->index = i;
        boardData->_unused = -1;
        boardData->model = -1;
        boardData->diceParManId = -1;
        boardData->state = 1;
        boardData->delay = i * 30;
        boardData->isActionable = 0;
        boardData->hasRolled = 0;
        boardData->yRot = 2;
        boardData->digit = 1;
        boardData->tutJumpCountdown = 0x3C;
        boardData->diceMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x18), NULL, 0);
        BoardModelVisibilitySet(boardData->diceMdl, 0);
        BoardModelMotionSpeedSet(boardData->diceMdl, 0.0f);
        OSs8tof32(&i, &offsetX);
        offsetX = 135.0f * (offsetX - 2.0f + 0.5f);
        BoardModelVisibilitySet(BoardPlayerModelGet(playerOrderOld[boardData->index]), 1);
        boardObj->trans.x = boardPos.x + offsetX;
        boardObj->trans.y = boardPos.y + 700.0f;
        boardObj->trans.z = boardPos.z + 100.0f;
        BoardPlayerPosSet(playerOrderOld[boardData->index], boardObj->trans.x, boardObj->trans.y, boardObj->trans.z);
        BoardPlayerMotionShiftSet(playerOrderOld[boardData->index], 4, 10.0f, 1.0f, HU3D_MOTATTR_NONE);
    }
    if (!_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        BoardMusStart(0, 0xC, 0x7F, 0);
    }
    while (GetPlayerStartState(3) != 0) {
        HuPrcVSleep();
    }
}

static void ExecPlayerStart(omObjData *object) {
    PlayerStartWork *data = OM_GET_WORK_PTR(object, PlayerStartWork);

    if (data->isBoardVisible != 0 || BoardIsKill()) {
        if (hitFX[data->index] != -1) {
            HuAudFXStop(hitFX[data->index]);
            hitFX[data->index] = -1;
        }
        /* Bowser Mode fix: free the ceremony's dice and number models,
         * vanilla kept all 8 loaded (hidden) for the whole of round 1 */
        if (data->diceMdl != -1) {
            BoardModelKill(data->diceMdl);
            data->diceMdl = -1;
        }
        if (data->model != -1) {
            BoardModelKill(data->model);
            data->model = -1;
        }
        playerStartObj[data->index] = NULL;
        omDelObjEx(HuPrcCurrentGet(), object);
        return;
    }
    if (data->delay != 0) {
        data->delay--;
        return;
    }
    switch (data->state) {
        case 0:
            break;
        case 1:
            PlayerFall(object, data);
            break;
        case 2:
            PlayerWaitSpeak(object, data);
            break;
        case 3:
            PlayerDiceFall(object, data);
            break;
        case 4:
            PlayerDiceRoll(object, data);
            break;
        case 5:
            PlayerDiceNumShow(object, data);
            break;
        case 6:
            PlayerDiceNumHide(object, data);
            break;
    }
}

static void PlayerFall(omObjData *object, PlayerStartWork *data) {
    float fall_duration;

    if (data->isActionable != 0) {
        SetPlayerStartState(playerOrderOld[data->index], 0);
        BoardPlayerIdleSet(playerOrderOld[data->index]);
        if (_CheckFlag(FLAG_ID_MAKE(1, 11)) && data->index == 3) {
            BoardTutorialHookExec(0, 0);
        }
        return;
    }
    if (data->time > 200) {
        data->time = -56;
    }
    OSu8tof32(&data->time, &fall_duration);
    object->trans.y += -0.08166667f * fall_duration * fall_duration;
    if (object->trans.y < spacePos.y) {
        object->trans.y = spacePos.y;
        data->time = 0;
        BoardPlayerMotionShiftSet(playerOrderOld[data->index], 5, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
        data->delay = 0xC;
        data->isActionable = 1;
    }
    data->time++;
    BoardPlayerPosSet(playerOrderOld[data->index], object->trans.x, object->trans.y, object->trans.z);
}

static void PlayerWaitSpeak(omObjData *object, PlayerStartWork *data) {
    float yRot;

    if (data->time == 0) {
        yRot = 180.0f + BoardPlayerRotYGet(playerOrderOld[data->index]);
        BoardPlayerMotBlendSet(playerOrderOld[data->index], yRot, 0xF);
        data->time = 1;
        return;
    }
    if (BoardPlayerMotBlendCheck(playerOrderOld[data->index])) {
        BoardPlayerIdleSet(playerOrderOld[data->index]);
        SetPlayerStartState(playerOrderOld[data->index], 0);
    }
}

static void PlayerDiceFall(omObjData *object, PlayerStartWork *data) {
    Vec boardPos;
    float max;
    float min;
    s32 i;

    if (data->time == 0) {
        HuAudFXPlay(0x302);
        BoardPlayerPosGet(playerOrderOld[data->index], &boardPos);
        min = 250.0f;
        max = 700.0f;
        object->rot.x = (min - max) / 30.0f;
        boardPos.y += max;
        BoardModelPosSetV(data->diceMdl, &boardPos);
        BoardModelVisibilitySet(data->diceMdl, 1);
    } else {
        if (data->time > 30.0f) {
            if (_CheckFlag(FLAG_ID_MAKE(1, 11))) {
                if (data->index == 3) {
                    BoardTutorialHookExec(1, 0);
                    for (i = 0; i < 4; i++) {
                        SetPlayerStartState(playerOrderOld[i], 4);
                    }
                }
                return;
            }
            SetPlayerStartState(playerOrderOld[data->index], 4);
            return;
        }
        BoardModelPosGet(data->diceMdl, &boardPos);
        boardPos.y += object->rot.x;
        BoardModelPosSetV(data->diceMdl, &boardPos);
    }
    data->time++;
}

static s32 digitMdlTbl[9] = {
    DATA_MAKE_NUM(DATADIR_BOARD, 0x0D), DATA_MAKE_NUM(DATADIR_BOARD, 0x0E), DATA_MAKE_NUM(DATADIR_BOARD, 0x0F),
    DATA_MAKE_NUM(DATADIR_BOARD, 0x10), DATA_MAKE_NUM(DATADIR_BOARD, 0x11), DATA_MAKE_NUM(DATADIR_BOARD, 0x12),
    DATA_MAKE_NUM(DATADIR_BOARD, 0x13), DATA_MAKE_NUM(DATADIR_BOARD, 0x14), DATA_MAKE_NUM(DATADIR_BOARD, 0x15)
};

static s32 playerOrderMesTbl[3] = {
    MAKE_MESSID(0x15, 0x13),
    MAKE_MESSID(0x15, 0x14),
    MAKE_MESSID(0x15, 0x15)
};

static void PlayerDiceRoll(omObjData *object, PlayerStartWork *data) {
    Vec boardPos;
    float time;
    u32 jumpCheck;
    s8 player;
    s8 digit;

    jumpCheck = 0;
    if (data->time > data->yRot) {
        data->time = 0;
        digit = data->digit;
        do {
            data->digit = BoardRandMod(9);
        } while (data->digit == digit);
        OSs8tof32(&data->digit, &time);
        BoardModelMotionTimeSet(data->diceMdl, time + 0.5f);
    }
    if (data->hasRolled == 0) {
        if (GWPlayer[playerOrderOld[data->index]].com) {
            if (_CheckFlag(FLAG_ID_MAKE(1, 11))) {
                if (data->tutJumpCountdown != 0) {
                    data->tutJumpCountdown--;
                } else {
                    jumpCheck = PAD_BUTTON_A;
                }
            } else if (BoardRandMod(100) < 5) {
                jumpCheck = PAD_BUTTON_A;
            }
        } else {
            jumpCheck = HuPadBtnDown[GWPlayer[playerOrderOld[data->index]].port];
        }
        if (jumpCheck & PAD_BUTTON_A) {
            BoardPlayerDiceJumpStart(playerOrderOld[data->index]);
            data->hasRolled = 1;
        }
    } else {
        if (BoardPlayerDiceJumpCheck(playerOrderOld[data->index])) {
            SetPlayerStartState(playerOrderOld[data->index], 5);
            data->yRot = 360;
            object->rot.x = object->rot.y = 1.0f;
            data->digit = BoardRandMod(9);
            HuAudFXPlay(0x303);
            if (hitFX[data->index] != -1) {
                HuAudFXStop(hitFX[data->index]);
                hitFX[data->index] = -1;
            }
            player = 0;
            while (player < 4) {
                if (playerOrderNew[player] == data->digit && player != playerOrderOld[data->index]) {
                    data->digit = BoardRandMod(9);
                    player = 0;
                } else {
                    player++;
                }
            }
            if (_CheckFlag(FLAG_ID_MAKE(1, 11))) {
                data->digit = tutorialRollTbl[data->index];
            }
            playerOrderNew[playerOrderOld[data->index]] = data->digit;
            data->model = BoardModelCreate(digitMdlTbl[data->digit], NULL, 0);
            BoardModelPosGet(data->diceMdl, &boardPos);
            boardPos.x += 50.0 * sin(0.0);
            boardPos.z += 50.0 * cos(0.0);
            BoardModelPosSetV(data->model, &boardPos);
            BoardModelMotionStart(data->model, 0, 0);
            BoardModelMotionSpeedSet(data->model, 0.0f);
            BoardModelMotionTimeSet(data->model, 0.0f);
            BoardModelLayerSet(data->model, 2);
            data->diceParManId = BoardDiceEffectCreate();
            Hu3DParManPosSet(data->diceParManId, boardPos.x, boardPos.y, boardPos.z);
            Hu3DParManTimeLimitSet(data->diceParManId, 0x96);
            BoardModelVisibilitySet(data->diceMdl, 0);
            return;
        }
    }
    data->time++;
}

static void PlayerDiceNumShow(omObjData *object, PlayerStartWork *data) {
    float yRot;

    data->yRot -= 18;
    if (data->yRot < 0) {
        data->yRot = 0;
        SetPlayerStartState(playerOrderOld[data->index], 0);
        if (_CheckFlag(FLAG_ID_MAKE(1, 11))) {
            BoardTutorialHookExec(2, 0);
        }
    }
    OSs16tof32(&data->yRot, &yRot);
    BoardModelRotYSet(data->model, yRot);
}

static void PlayerDiceNumHide(omObjData *object, PlayerStartWork *data) {
    float yRot;

    switch (data->time) {
        case 0:
            data->yRot += 18;
            if (data->yRot > 360) {
                data->yRot = 0;
                data->time = 1;
                object->rot.x = 1.0f;
                object->rot.y = 1.0f;
            }
            OSs16tof32(&data->yRot, &yRot);
            BoardModelRotYSet(data->model, yRot);
            return;
        case 1:
            data->yRot += 9;
            if (data->yRot > 180) {
                data->yRot = 0;
                data->time = 2;
            }
            OSs16tof32(&data->yRot, &yRot);
            object->rot.x = 1.0 + 1.3f * sind(yRot);
            break;
        case 2:
            data->yRot += 9;
            if (data->yRot > 180) {
                data->yRot = 179;
                data->time = 3;
            }
            OSs16tof32(&data->yRot, &yRot);
            object->rot.x = cosd(0.5f * yRot);
            object->rot.y = 1.0 + 1.3f * sind(yRot);
            break;
        case 3:
            BoardModelVisibilitySet(data->model, 0);
            data->isBoardVisible = 1;
            return;
    }
    BoardModelScaleSet(data->model, object->rot.x, object->rot.y, 1.0f);
}

static void SetPlayerStartState(s32 player, s32 state) {
    PlayerStartWork *data;
    omObjData *object;

    object = playerStartObj[player];
    data = OM_GET_WORK_PTR(object, PlayerStartWork);
    data->state = state;
    data->time = 0;
    data->delay = 0;
    switch (state) {
        case 4:
            hitFX[player] = HuAudFXPlay(0x300);
            break;
        case 5:
            break;
        case 6:
            data->yRot = 0;
            break;
    }
}

static s32 GetPlayerStartState(s32 player) {
    PlayerStartWork *data;
    omObjData *object;

    object = playerStartObj[player];
    data = OM_GET_WORK_PTR(object, PlayerStartWork);
    return data->state;
}

static u32 StartMes(s32 no)
{
    u32 id = (boardStartMesHook != NULL) ? boardStartMesHook(no, camFocus) : 0;

    return (id != 0) ? id : startMesTbl[GWBoardGet()][no];
}

static void ExecStartRoll(void) {
    s32 sp84[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    s32 id;
    s32 time;
    s32 coinCount;
    s32 j;
    s32 i;

    if (!_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        for (i = 0; i < 4; i++) {
            SetPlayerStartState(i, 2);
        }
        while (GetPlayerStartState(3) != 0) {
            HuPrcVSleep();
        }
        _CheckFlag(FLAG_ID_MAKE(1, 11));
        if (MpsOpeningTalk()) {
            goto mpsTalked; /* Superstars boards: their own opening words */
        }
        id = StartMes(0);
        BoardWinCreate(2, id, BoardWinPortraitGetStar());
        BoardWinWait();
        id = StartMes(1);
        BoardWinCreate(2, id, BoardWinPortraitGetStar());
        BoardWinWait();
    mpsTalked:
        BoardWinKill();
        for (i = 0; i < 4; i++) {
            SetPlayerStartState(i, 2);
        }
        while (GetPlayerStartState(3) != 0) {
            HuPrcVSleep();
        }
    }
    for (i = 0; i < 4; i++) {
        SetPlayerStartState(i, 3);
    }
    if (tapWin != -1) {
        HuWinDispOn(tapWin);
    }
    if (GWBoardCustomIsMP2()) {
        OSReport("mp2dbg: ExecStartRoll waiting for order rolls\n");
    }
    while (1) {
        if (GetPlayerStartState(0) == 0 && GetPlayerStartState(1) == 0
            && GetPlayerStartState(2) == 0 && GetPlayerStartState(3) == 0) {
            break;
        }
        HuPrcVSleep();
    }
    if (GWBoardCustomIsMP2()) {
        OSReport("mp2dbg: ExecStartRoll order rolls done\n");
    }
    if (tapWin != -1) {
        HuWinDispOff(tapWin);
    }
    HuPrcSleep(30);
    HuPadRumbleAllStop();
    OrderPlayers();
    BoardStatusKill();
    BoardStatusCreate();
    BoardStatusItemSet(0);
    HuPrcVSleep();
    for (i = 0; i < 4; i++) {
        if (_CheckFlag(FLAG_ID_MAKE(1, 11))) {
            BoardTutorialHookExec(3, i);
        } else {
            if (i == 0) {
                id = StartMes(2);
            } else {
                id = (boardStartMesHook != NULL) ? boardStartMesHook(4 + i, camFocus) : playerOrderMesTbl[i - 1];
            }
            BoardWinCreate(0, id, -1);
            BoardWinInsertMesSet(BoardPlayerGetCharMess(i), i);
            BoardWinWait();
        }
        BoardStatusShowSet(i, 1);
        SetPlayerStartState(playerOrderOld[i], 6);
        BoardPlayerMotionShiftSet(i, 7, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        HuPrcSleep(8);
        while (!BoardPlayerMotionEndCheck(i)) {
            HuPrcVSleep();
        }
    }
    BoardWinKill();
    for (i = 0; i < 4; i++) {
        BoardPlayerIdleSet(i);
    }
    if (!_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        id = StartMes(3);
        BoardWinCreate(2, id, BoardWinPortraitGetStar());
        BoardWinWait();
        HuPrcSleep(30);
        if (GWBoardGet() == BOARD_ID_EXTRA1 || GWBoardGet() == BOARD_ID_EXTRA2) {
            coinCount = 100;
            time = 1;
        } else {
            coinCount = GWBoardCustomIsSMP() ? 5 : 10; /* Super Mario Party boards: 5 coins each */
            time = 6;
        }
        for (i = 0; i < coinCount; i++) {
            for (j = 0; j < 4; j++) {
                BoardPlayerCoinsAdd(j, 1);
            }
            HuAudFXPlay(7);
            HuPrcSleep(time);
        }
        for (i = 0; i < 4; i++) {
            BoardPlayerMotionShiftSet(i, 7, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        }
        HuAudFXPlay(0xF);
        while (1) {
            if (BoardPlayerMotionEndCheck(0) && BoardPlayerMotionEndCheck(1)
                && BoardPlayerMotionEndCheck(2) && BoardPlayerMotionEndCheck(3)) {
                break;
            }
            HuPrcVSleep();
        }
        HuPrcSleep(60);
        for (i = 0; i < 4; i++) {
            BoardPlayerIdleSet(i);
        }
        id = StartMes(4);
        BoardWinCreate(2, id, BoardWinPortraitGetStar());
        BoardWinWait();
        BoardWinKill();
    }
    if (GWBoardCustomIsMP2()) {
        OSReport("mp2dbg: ExecStartRoll exit\n");
    }
}

static void InitCamera(void) {
    Vec offset;
    Vec rotTarget;

    camStartFocusPos.x = 0.0f;
    camStartFocusPos.y = 100.0f;
    camStartFocusPos.z = 500.0f;
    switch (GWBoardGet()) {
        case BOARD_ID_MAIN1:
            camStartFocusPos.z -= 200.0f;
            camStartFocusPos.x -= 150.0f;
            break;
        case BOARD_ID_MAIN4:
            camStartFocusPos.z -= 250.0f;
            camStartFocusPos.x -= 150.0f;
            break;
        case BOARD_ID_MAIN5:
            camStartFocusPos.z -= 400.0f;
            camStartFocusPos.x -= 150.0f;
            break;
        case BOARD_ID_MAIN6:
            camStartFocusPos.z -= 500.0f;
            break;
        case BOARD_ID_EXTRA1:
            camStartFocusPos.z -= 520.0f;
            camStartFocusPos.x -= 150.0f;
            break;
        case BOARD_ID_EXTRA2:
            camStartFocusPos.z -= 250.0f;
            camStartFocusPos.x -= 150.0f;
            break;
    }
    if (GWBoardCustomGet() == GW_BOARD_CUSTOM_GCANAL) {
        /* Grand Canal: open on the middle of the board, which reaches much further north */
        camStartFocusPos.x = 0.0f;
        camStartFocusPos.z = -1400.0f;
    }
    if (GWBoardCustomGet() == GW_BOARD_CUSTOM_INFERNO) {
        /* Bowser's Enchanted Inferno: open on the centre island */
        camStartFocusPos.x = 0.0f;
        camStartFocusPos.z = 0.0f;
    }
    if (GWBoardCustomGet() == GW_BOARD_CUSTOM_PAGODA) {
        /* Pagoda Peak: open on the middle of the mountain */
        camStartFocusPos.x = 0.0f;
        camStartFocusPos.z = -200.0f;
    }
    if (GWBoardCustomGet() == GW_BOARD_CUSTOM_NEON) {
        /* v17z127 Neon Heights: open on the middle of the town */
        camStartFocusPos.x = 0.0f;
        camStartFocusPos.z = -2400.0f;
    }
    if (GWBoardCustomGet() == GW_BOARD_CUSTOM_PYRAMID) {
        /* v17z126 Pyramid Park: open on the bridges between its two halves */
        camStartFocusPos.x = 0.0f;
        camStartFocusPos.z = 0.0f;
    }
    if (GWBoardCustomGet() == GW_BOARD_CUSTOM_WINDMILL) {
        /* Windmillville: open on the big windmill in the middle */
        camStartFocusPos.x = 0.0f;
        camStartFocusPos.z = 1500.0f;
    }
    if (GWBoardCustomIsMP6()) {
        /* v17z289 Mario Party 6 boards: the middle of the map until each board sets its own */
        camStartFocusPos.x = 0.0f;
        camStartFocusPos.z = 0.0f;
    }
    if (MpsCameraGet() != NULL) {
        /* Superstars boards: open on their own whole-board view */
        camStartFocusPos.x = 0.0f;
        camStartFocusPos.z = MpsCameraGet()->allZ;
    }
    camFocus = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x0A), NULL, 0);
    BoardModelVisibilitySet(camFocus, 0);
    BoardModelPosSetV(camFocus, &camStartFocusPos);
    if (_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        BoardCameraMoveSet(0);
        offset.x = spacePos.x + 150.0f;
        offset.y = spacePos.y + 100.0f;
        offset.z = spacePos.z + 150.0f;
        BoardModelPosSetV(camFocus, &offset);
        rotTarget.x = -22.0f;
        rotTarget.y = 0.0f;
        rotTarget.z = 0.0f;
        offset.x = offset.y = offset.z = 0.0f;
        BoardCameraMotionStartEx(camFocus, &rotTarget, NULL, 1500.0f, -1.0f, 1);
        BoardCameraMotionWait();
        BoardCameraMoveSet(1);
    } else {
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        rotTarget.x = -70.0f;
        rotTarget.y = 0.0f;
        rotTarget.z = 0.0f;
        BoardCameraMoveSet(0);
        if (GWBoardCustomGet() == GW_BOARD_CUSTOM_GCANAL) {
            BoardCameraMotionStartEx(camFocus, &rotTarget, &offset, 19000.0f, -1.0f, 1);
        } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_INFERNO) {
            BoardCameraMotionStartEx(camFocus, &rotTarget, &offset, 20000.0f, -1.0f, 1);
        } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_PAGODA || GWBoardCustomGet() == GW_BOARD_CUSTOM_NEON) {
            BoardCameraMotionStartEx(camFocus, &rotTarget, &offset, 21000.0f, -1.0f, 1);
        } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_PYRAMID) {
            BoardCameraMotionStartEx(camFocus, &rotTarget, &offset, 17000.0f, -1.0f, 1);
        } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_WINDMILL) {
            BoardCameraMotionStartEx(camFocus, &rotTarget, &offset, 21000.0f, -1.0f, 1);
        } else if (GWBoardCustomIsMP6()) {
            BoardCameraMotionStartEx(camFocus, &rotTarget, &offset, 20000.0f, -1.0f, 1); /* v17z289 */
        } else if (MpsCameraGet() != NULL) {
            rotTarget.x = MpsCameraGet()->allRot;
            BoardCameraMotionStartEx(camFocus, &rotTarget, &offset, MpsCameraGet()->allZoom, -1.0f, 1);
        } else {
            BoardCameraMotionStartEx(camFocus, &rotTarget, &offset, 14000.0f, -1.0f, 1);
        }
        BoardCameraMotionWait();
        BoardCameraMoveSet(1);
    }
}

static void InitHost(void) {
    Vec newPos;

    if (!_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        hostMdl = BoardStarHostMdlGet();
        newPos.x = spacePos.x + 150.0f;
        newPos.y = spacePos.y;
        newPos.z = spacePos.z - 50.0f;
        BoardModelPosSetV(hostMdl, &newPos);
        BoardModelVisibilitySet(hostMdl, 1);
        BoardModelMotionStart(hostMdl, 1, 0x40000001);
    }
}

static void CreateTapWin(void) {
    float dimensions[2];
    float x;
    float y;
    s32 id;

    if (!_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        id = MAKE_MESSID(0x12, 0x14);
        HuWinMesMaxSizeGet(1, dimensions, id);
        x = -10000.0f;
        y = 368.0f;
        tapWin = HuWinCreate(x, y, dimensions[0], dimensions[1], 0);
        HuWinBGTPLvlSet(tapWin, 0.0f);
        HuWinMesSpeedSet(tapWin, 0);
        HuWinMesSet(tapWin, id);
        HuWinDispOff(tapWin);
    }
}

static void OrderPlayers(void) {
    s32 pOrderTemp;
    PlayerConfig *playerCfg;
    PlayerState *state;
    s32 i;
    s32 j;

    playerCfg = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(GWPlayerCfg), MEMORY_DEFAULT_NUM);
    state = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(GWPlayer), MEMORY_DEFAULT_NUM);
    for (i = 0; i < 4; i++) {
        playerOrderOld[i] = i;
        memcpy(playerCfg + i, &GWPlayerCfg[i], sizeof(PlayerConfig));
        memcpy(state + i, &GWPlayer[i], sizeof(PlayerState));
    }
    for (i = 0; i < 3; i++) {
        for (j = 3; j > i; j--) {
            if (playerOrderNew[j - 1] < playerOrderNew[j]) {
                pOrderTemp = playerOrderNew[j];
                playerOrderNew[j] = playerOrderNew[j - 1];
                playerOrderNew[j - 1] = pOrderTemp;
                pOrderTemp = playerOrderOld[j];
                playerOrderOld[j] = playerOrderOld[j - 1];
                playerOrderOld[j - 1] = pOrderTemp;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        memcpy(&GWPlayerCfg[i], playerCfg + playerOrderOld[i], sizeof(PlayerConfig));
        memcpy(&GWPlayer[i], state + playerOrderOld[i], sizeof(PlayerState));
        GWPlayer[i].port = GWPlayerCfg[i].pad_idx;
        GWPlayerCfg[i].pad_idx = GWPlayerCfg[i].pad_idx;
    }
    HuMemDirectFree(playerCfg);
    HuMemDirectFree(state);
}
