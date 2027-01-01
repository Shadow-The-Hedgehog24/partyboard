#include "game/board/era_rules.h"
#include "game/board/orb.h"
#include "game/board/battle.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"
#include "game/board/audio.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/tutorial.h"
#include "game/board/ui.h"
#include "game/board/window.h"
#include "game/board/item2.h"
#include "game/board/mp6hook.h"
#include "game/board/item5.h"
#include "game/board/itemdx.h"

#include "ext_math.h"

#include "game/hsfex.h"
#include "game/bowser_mode.h"
#include "mp6/mp6mg_list.h"
#include "game/pad.h"
#include "game/window.h"
#include "string.h"
#include "dolphin.h"

typedef struct {
    struct {
        u8 unk00_field0 : 1;
        u8 unk00_field1 : 2;
    };
    s8 unk01;
    s16 unk02;
    s16 unk04[4];
} ExplodeWork;

typedef struct {
    struct {
        u8 unk00_field0 : 1;
        u8 unk00_field1 : 4;
        u8 unk00_field2 : 1;
        u8 unk00_field3 : 1;
    };
    u8 unk01;
    s8 unk02;
    s8 unk03;
    s8 unk04;
    char unk05[3];
    s16 unk08;
} BattleWork;

extern s32 BoardMGSetupPlaySearch(s32, s16);
extern void BoardMGSetupPlayPush(s32, s16);

void DestroyBattle(void);
static void ExecBattle(void);
static void TakeCoins(void);
static void InitExplode(void);
static s32 CheckExplode(void);
static void UpdateExplode(OMOBJ *arg0);
static void CreateBattleMain(void);
static void UpdateBattleMain(OMOBJ *arg0);
static void DescendBattleBomb(BattleWork *arg0, OMOBJ *arg1);
static void EndBattle(BattleWork *arg0, OMOBJ *arg1);
static void ShowBattleGame(BattleWork *arg0, OMOBJ *arg1);
static void RaiseBattleGame(BattleWork *arg0, OMOBJ *arg1);
static void UpdateBattleCoin(BattleWork *arg0, OMOBJ *arg1);
static void ShowBattleCoin(BattleWork *arg0, OMOBJ *arg1);
static void InitBattleGameSpr(BattleWork *arg0, OMOBJ *arg1);
static void HideBattleSpr(void);
static void VibratePad(BattleWork *arg0, OMOBJ *arg1);
static void StopBattleBomb(void);
static s32 GetBattleBombState(void);
static void SetBattleBombState(s32 arg0);
static void SetBattleCoinValue(void);
static s32 Mp7DuelSpace(s32 player);
s32 Mp7MicSpace(s32 player, s32 space);

static s16 battleMGList[64];
static s32 battleMGCount;

static s8 currPlayer;
static s8 coinTakeMax;
static u8 mgChoice;
static s16 currSpace;
static s8 battleCoinIdx;
static s16 battleMGIdx[2];
static s16 battleNameWin[2] = { -1, -1 };
static char totalCoinStr[8];
static float battleCoinSpeed;
static float battleCoinPosF;
static OMOBJ *explodeObj;
static OMOBJ *battleObj;
HUPROCESS *battleProc;

static const s8 battleCoinTbl[] = {
    5, 10, 20, 30, 50
};

static float battleCursorPosTbl[] = {
    144.0f, 330.0f, 0.0f,
    432.0f, 330.0f, 0.0f
};

static s32 bombFXTbl[] = {
    0x00000123,
    0x00000163,
    0x000001A3,
    0x000001E3,
    0x00000223,
    0x00000263,
    0x000002A3,
    0x000002E3
};

static s16 battleSprPrioTbl[] = {
    1000, 990, 1000, 980,
     980, 970,  970, 970,
     970, 970,  970
};

s32 (*boardMgReturnHook)(s32 player) = NULL;

void BoardBattleExec(s32 player, s32 space) {
    if (_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        HuAudFXPlay(0x34A);
        BoardCameraViewSet(2);
        BoardPlayerMotBlendSet(player, 0, 0xF);
        while (!BoardPlayerMotBlendCheck(player)) {
            HuPrcVSleep();
        }
        BoardCameraMotionWait();
        BoardTutorialHookExec(0xF, 0);
        GWPlayer[player].color = 3;
        return;
    }
    if (boardMgReturnHook != NULL && boardMgReturnHook(player)) { /* MP1 boards: an MP1 game's result */
        return;
    }
    if (Mp7DuelSpace(player)) { /* MP7 port: Duel Space under MP7 rules */
        GWPlayer[player].color = 3;
        return;
    }
    currPlayer = player;
    currSpace = space;
    battleProc = HuPrcChildCreate(ExecBattle, 0x2004, 0x3800, 0, boardMainProc);
    HuPrcDestructorSet2(battleProc, DestroyBattle);
    while (battleProc) {
        HuPrcVSleep();
    }
    GWPlayer[player].color = 3;
}

void DestroyBattle(void) {
    HuDataDirClose(DATADIR_BBATTLE);
    battleProc = NULL;
}

static void ExecBattle(void) {
    s16 temp_r28;
    s16 var_r26;
    s32 temp_r22;
    s32 var_r21;
    s32 var_r30;
    s32 var_r31;
    s32 var_r25;
    s32 var_r24;
    s32 var_r23;
    MgInfo *var_r29;
    s32 var_r27 = 0;
    s32 sp8[] = {
        DATADIR_W01,
        DATADIR_W02,
        DATADIR_W03,
        DATADIR_W04,
        DATADIR_W05,
        DATADIR_W06,
        DATADIR_W10,
        DATADIR_W20,
        DATADIR_W21
    };

    battleMGCount = 0;
    for (var_r31 = 0; var_r31 < PORTMG_END && battleMGCount < 64; var_r31++) {
        if (mgInfoTbl[var_r31].type == 4 && Mp7MgAllowed(var_r31, 4)) {
            battleMGList[battleMGCount++] = var_r31 + 401;
        }
    }
    if (battleMGCount == 0) {
        for (var_r31 = 0; var_r31 < MP7MG_FIRST && battleMGCount < 64; var_r31++) {
            if (mgInfoTbl[var_r31].type == 4) {
                battleMGList[battleMGCount++] = var_r31 + 401;
            }
        }
    }
    for (var_r30 = 0; var_r30 < 2; var_r30++) {
        s32 tries = 0;
        while (1) {
            var_r31 = BoardRandMod(battleMGCount);
            temp_r28 = battleMGList[var_r31];
            if (++tries <= 200) {
                if (GWMGListGet() == 2) {
                    if (GWMGCustomGet(temp_r28) == 0) {
                        continue;
                    }
                } else {
                    if (GWMGListGet() == 1) {
                        var_r29 = &mgInfoTbl[temp_r28 - 401];
                        if (!(var_r29->flag & 1)) {
                            continue;
                        }
                    } else if (BoardMGSetupPlaySearch(4, temp_r28) != 0) {
                        continue;
                    }
                }
            }
            if (battleMGCount > 1 && var_r30 == 1 && var_r31 == battleMGIdx[var_r30 - 1]) {
                continue;
            }
            break;
        }
        battleMGIdx[var_r30] = (s16)var_r31;
        BoardMGSetupPlayPush(4, temp_r28);
    }
    if (_CheckFlag(FLAG_ID_MAKE(1, 4))) {
        BoardStatusItemSet(1);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, -1);
        while (WipeStatGet() != 0) {
            HuPrcVSleep();
        }
        _ClearFlag(FLAG_ID_MAKE(1, 28));
        HuPrcSleep(60);
        HuPrcEnd();
    }
    HuAudFXPlay(0x34A);
    omVibrate(GWSystem.player_curr, 12, 6, 6);
    BoardAudSeqPause(0, 1, 500);
    temp_r22 = BoardDataDirReadAsync(DATADIR_BBATTLE);
    BoardCameraViewSet(3);
    BoardCameraMotionWait();
    BoardPlayerMotBlendSet(currPlayer, 0, 0xF);
    while (!BoardPlayerMotBlendCheck(currPlayer)) {
        HuPrcVSleep();
    }
    BoardDataAsyncWait(temp_r22);
    SetBattleCoinValue();
    BoardMusStart(1, 4, 0x7F, 0);
    omVibrate(GWSystem.player_curr, 12, 6, 6);
    InitExplode();
    while (CheckExplode() == 0) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    CreateBattleMain();
    while (GetBattleBombState() != 8) {
        HuPrcVSleep();
    }
    var_r26 = 0;
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        if (BoardPlayerCoinsGet(var_r31) >= 10) {
            var_r26 = 1;
            break;
        }
    }
    if (var_r26 == 0) {
        BoardWinCreate(2, MAKE_MESSID(2, 1), 1);
        BoardWinWait();
        BoardWinKill();
        var_r27 = 1;
    } else {
        HuAudFXPlay(0x4F);
        BoardWinCreate(2, MAKE_MESSID(2, 0), 1);
        BoardWinWait();
        BoardWinKill();
        SetBattleBombState(3);
        while (GetBattleBombState() != 8) {
            HuPrcVSleep();
        }
        SetBattleBombState(4);
        while (GetBattleBombState() != 8) {
            HuPrcVSleep();
        }
        TakeCoins();
        if (GWPlayer[currPlayer].com) {
            if (BoardRandFloat() < 0.5f) {
                var_r23 = 0;
            } else {
                var_r23 = 1;
            }
            var_r25 = var_r23;
            HuPrcSleep(60);
        } else {
            var_r25 = -1;
        }
        SetBattleBombState(5);
        BoardPickerCreate(currPlayer, 2, battleCursorPosTbl, var_r25);
        BoardPickerBackFlagSet(0);
        while (!BoardPickerDoneCheck()) {
            HuPrcVSleep();
        }
        mgChoice = BoardPickerChoiceGet();
        if (mgChoice > 1) {
            mgChoice = 0;
        }
        SetBattleBombState(6);
        while (GetBattleBombState() != 8) {
            HuPrcVSleep();
        }
        BoardAudSeqFadeOut(1, 1000);
        BoardMusVolPanSet(0, 0, 1);
        BoardAudSeqPause(0, 0, 1);
        if (var_r27 == 0) {
            HuDataDirClose(DATADIR_BOARD);
            HuDataDirClose(DATADIR_BGUEST);
            HuDataDirClose(sp8[GWBoardGet()]);
            HuPrcSleep(2);
            temp_r28 = battleMGList[battleMGIdx[mgChoice]];
            GWMGAvailSet(temp_r28);
            GWSystem.mg_next = temp_r28 - 401;
            if (_CheckFlag(FLAG_ID_MAKE(0, 11))) {
                var_r24 = DATADIR_INST;
            } else {
                var_r24 = mgInfoTbl[temp_r28 - 401].data_dir;
            }
            var_r21 = BoardDataDirReadAsync(var_r24);
        }
        _SetFlag(FLAG_ID_MAKE(1, 14));
        WipeColorSet(0xFF, 0xFF, 0xFF);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, -1);
        while (WipeStatGet() != 0) {
            HuPrcVSleep();
        }
        HuAudFXAllStop();
        _SetFlag(FLAG_ID_MAKE(1, 28));
        HideBattleSpr();
        for (var_r31 = 0; var_r31 < 4; var_r31++) {
            BoardPlayerMotionStart(var_r31, 1, 0x40000001);
        }
        BoardDataAsyncWait(var_r21);
        if (var_r27 == 0) {
            _SetFlag(FLAG_ID_MAKE(1, 4));
            BoardNextOvlSet(DLL_instdll);
            BoardFilterFadeOut(30);
            StopBattleBomb();
            HuPrcEnd();
        }
    }
    BoardAudSeqFadeOut(1, 1000);
    SetBattleBombState(1);
    while (GetBattleBombState() != 8) {
        HuPrcVSleep();
    }
    StopBattleBomb();
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        BoardPlayerIdleSet(var_r31);
        BoardPlayerVoiceEnableSet(var_r31, 6, 1);
    }
    BoardAudSeqPause(0, 0, 1000);
    HuPrcEnd();
}

static void TakeCoins(void) {
    u16 var_r30;
    s32 temp_r26;
    s32 var_r25;
    s32 var_r24;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 i;

    for (var_r30 = i = 0; i < 4; i++) {
        temp_r26 = BoardPlayerCoinsGet(i);
        if (temp_r26 >= coinTakeMax) {
            var_r30 += coinTakeMax;
        } else {
            var_r30 += temp_r26;
        }
    }
    if (coinTakeMax >= 50) {
        var_r27 = 1;
    } else if (coinTakeMax >= 20) {
        var_r27 = 3;
    } else {
        var_r27 = 6;
    }
    for (i = 0; i < 4; i++) {
        if (BoardPlayerCoinsGet(i) < coinTakeMax) {
            var_r25 = BoardPlayerCoinsGet(i);
        } else {
            var_r25 = coinTakeMax;
        }
        GWPlayer[i].coins_battle = var_r25;
    }
    for (var_r29 = 0; var_r29 < coinTakeMax; var_r29++) {
        for (var_r28 = i = 0; i < 4; i++) {
            BoardPlayerCoinsAdd(i, -1);
            var_r28 += BoardPlayerCoinsGet(i);
        }
        if (var_r28 <= 0) {
            break;
        }
        HuAudFXPlay(0xE);
        HuPrcSleep(var_r27);
    }
    HuAudFXPlay(0xF);
    sprintf(totalCoinStr, "%d", var_r30);
    if (var_r30 != coinTakeMax * 4) {
        var_r24 = MAKE_MESSID(2, 3);
    } else {
        var_r24 = MAKE_MESSID(2, 2);
    }
    BoardWinCreate(2, var_r24, 1);
    BOARD_WIN_INSERT_MES_SET_PTR(MAKE_MESSID_PTR(totalCoinStr), 0);
    BoardWinWait();
    BoardWinKill();
}

static void InitExplode(void) {
    Vec sp14;
    Vec sp8;
    s32 i;
    ExplodeWork *temp_r31;
    float sp20[4][2] = {
        { -50.0f, -50.0f },
        {  50.0f, -50.0f },
        { -50.0f,  50.0f },
        {  50.0f,  50.0f }
    };

    BoardPlayerPosGet(currPlayer, &sp14);
    explodeObj = omAddObjEx(boardObjMan, 0x101, 0, 0, -1, UpdateExplode);
    temp_r31 = omObjGetWork(explodeObj, ExplodeWork);
    temp_r31->unk00_field0 = 0;
    temp_r31->unk00_field1 = 0;
    temp_r31->unk01 = 0x10;
    temp_r31->unk02 = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BGUEST, 38), NULL, 0);
    BoardModelLayerSet(temp_r31->unk02, 2);
    explodeObj->trans.x = sp14.x;
    explodeObj->trans.y = sp14.y - 100.0f;
    explodeObj->trans.z = sp14.z;
    BoardModelPosSet(temp_r31->unk02, explodeObj->trans.x, explodeObj->trans.y, explodeObj->trans.z);
    BoardModelMotionStart(temp_r31->unk02, 0, 0x40000001);
    for (i = 0; i < 4; i++) {
        temp_r31->unk04[i] = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 102), NULL, 0);
        sp8.x = sp14.x + sp20[i][0];
        sp8.y = sp14.y;
        sp8.z = sp14.z + sp20[i][1];
        BoardModelPosSetV(temp_r31->unk04[i], &sp8);
        BoardModelLayerSet(temp_r31->unk04[i], 2);
    }
    HuAudFXPlay(0x33C);
}

static s32 CheckExplode(void) {
    ExplodeWork *temp_r31;

    if (!explodeObj) {
        return 0;
    }
    temp_r31 = omObjGetWork(explodeObj, ExplodeWork);
    return temp_r31->unk00_field1;
}

static void UpdateExplode(OMOBJ *arg0) {
    Vec sp14;
    Vec sp8;
    float temp_f31;
    ExplodeWork *temp_r30;
    Mtx sp20;
    s32 i;

    (void) 1000.0f; // TODO: 1000.0f needs to appear right before 20.0f in sdata2 to match.
    temp_r30 = omObjGetWork(arg0, ExplodeWork);
    if (temp_r30->unk00_field0 != 0 || BoardIsKill()) {
        BoardModelKill(temp_r30->unk02);
        for (i = 0; i < 4; i++) {
            BoardModelKill(temp_r30->unk04[i]);
        }
        explodeObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), arg0);
        return;
    }
    switch (temp_r30->unk00_field1) {
        case 0:
            if (temp_r30->unk01 == 0) {
                for (i = 0; i < 4; i++) {
                    if (currSpace == GWPlayer[i].space_curr) {
                        temp_f31 = 20.0f * BoardRandFloat();
                        HuAudFXPlay(bombFXTbl[GWPlayer[i].character]);
                        BoardPlayerMotionShiftSet(i, 6, temp_f31, 8.0f, HU3D_MOTATTR_LOOP);
                    }
                }
                CharEffectLayerSet(2);
            }
            if (temp_r30->unk01-- <= 0) {
                arg0->trans.y += 50.0f;
                if (arg0->trans.y >= 800.0f) {
                    arg0->scale.x = 288.0f;
                    arg0->scale.y = -128.0f;
                    arg0->scale.z = 1000.0f;
                    for (i = 0; i < 4; i++) {
                        BoardModelVisibilitySet(temp_r30->unk04[i], 0);
                    }
                    temp_r30->unk00_field1 = 2;
                }
            }
            break;
        case 3:
            BoardModelVisibilitySet(temp_r30->unk02, 0);
            temp_r30->unk00_field0 = 1;
            break;
        case 2:
            BoardCameraRotGet(&sp8);
            MTXRotRad(sp20, 'x', MTXDegToRad(sp8.x + 10.0f));
            BoardModelMtxSet(temp_r30->unk02, &sp20);
            BoardModelRotSet(temp_r30->unk02, 0.0f, 0.0f, 0.0f);
            sp14.x = arg0->scale.x;
            sp14.y = arg0->scale.y;
            sp14.z = arg0->scale.z;
            Hu3D2Dto3D(&sp14, 1, &sp14);
            arg0->trans.x = sp14.x;
            arg0->trans.y = sp14.y;
            arg0->trans.z = sp14.z;
            break;
    }
    BoardModelPosSet(temp_r30->unk02, arg0->trans.x, arg0->trans.y, arg0->trans.z);
}

static void CreateBattleMain(void) {
    s16 sp8;
    s32 var_r29;
    s32 i;
    BattleWork *temp_r31;
    s32 spC[] = {
        DATA_MAKE_NUM(DATADIR_BBATTLE, 0),
        DATA_MAKE_NUM(DATADIR_BBATTLE, 1),
        DATA_MAKE_NUM(DATADIR_BBATTLE, 2),
        DATA_MAKE_NUM(DATADIR_BBATTLE, 3),
        DATA_MAKE_NUM(DATADIR_BBATTLE, 3),
        DATA_MAKE_NUM(DATADIR_BBATTLE, 4),
        DATA_MAKE_NUM(DATADIR_BBATTLE, 5),
        DATA_MAKE_NUM(DATADIR_BBATTLE, 6),
        DATA_MAKE_NUM(DATADIR_BBATTLE, 7),
        DATA_MAKE_NUM(DATADIR_BBATTLE, 8),
        DATA_MAKE_NUM(DATADIR_BBATTLE, 9)
    };

    battleObj = omAddObjEx(boardObjMan, 0x101, 0, 0, -1, UpdateBattleMain);
    temp_r31 = omObjGetWork(battleObj, BattleWork);
    temp_r31->unk00_field0 = 0;
    temp_r31->unk00_field2 = 0;
    temp_r31->unk01 = 0;
    temp_r31->unk02 = 2;
    temp_r31->unk03 = 2;
    temp_r31->unk04 = 0;
    temp_r31->unk00_field3 = 0;
    temp_r31->unk00_field1 = 0;
    battleCoinSpeed = 1.0f;
    battleCoinPosF = 5.0f * BoardRandFloat();
    coinTakeMax = 0;
    temp_r31->unk08 = HuSprGrpCreate(11);
    for (i = 0; i < 11; i++) {
        var_r29 = spC[i];
        BoardSpriteCreate(var_r29, battleSprPrioTbl[i], 0, &sp8);
        HuSprGrpMemberSet(temp_r31->unk08, i, sp8);
        HuSprAttrSet(temp_r31->unk08, i, 9);
        HuSprAttrSet(temp_r31->unk08, i, 4);
    }
    HuSprGrpPosSet(temp_r31->unk08, 288.0f, 240.0f);
    battleObj->trans.x = -308.0f;
    BoardFilterFadeInit(30, 0xA0);
}

static void UpdateBattleMain(OMOBJ *arg0) {
    BattleWork *temp_r30;
    ExplodeWork *temp_r29;
    float var_f31;

    temp_r30 = omObjGetWork(arg0, BattleWork);
    if (temp_r30->unk00_field0 != 0 || BoardIsKill()) {
        s32 k;
        for (k = 0; k < 2; k++) {
            if (battleNameWin[k] != -1) {
                HuWinKill(battleNameWin[k]);
                battleNameWin[k] = -1;
            }
        }
        HuSprGrpKill(temp_r30->unk08);
        battleObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), arg0);
        return;
    }
    switch (temp_r30->unk00_field1) {
        case 0:
            DescendBattleBomb(temp_r30, arg0);
            break;
        case 1:
            EndBattle(temp_r30, arg0);
            break;
        case 2:
            ShowBattleGame(temp_r30, arg0);
            break;
        case 3:
            RaiseBattleGame(temp_r30, arg0);
            break;
        case 4:
            UpdateBattleCoin(temp_r30, arg0);
            break;
        case 5:
            InitBattleGameSpr(temp_r30, arg0);
            break;
        case 6:
            VibratePad(temp_r30, arg0);
            break;
        case 7:
            ShowBattleCoin(temp_r30, arg0);
            break;
        case 8:
            break;
    }
    var_f31 = arg0->trans.x + 240.0f;
    if (explodeObj) {
        temp_r29 = omObjGetWork(explodeObj, ExplodeWork);
        if (temp_r29->unk00_field1 == 2) {
            explodeObj->scale.x = 288.0f;
            explodeObj->scale.y = var_f31;
            explodeObj->scale.z = 1000.0f;
        }
    }
    HuSprPosSet(temp_r30->unk08, 0, 0.0f, arg0->trans.y);
    HuSprScaleSet(temp_r30->unk08, 0, arg0->trans.z, arg0->trans.z);
}

static void DescendBattleBomb(BattleWork *arg0, OMOBJ *arg1) {
    float temp_f31 = -132.0f - arg1->trans.x;

    if (temp_f31 < 0.1f) {
        arg1->trans.x = -132.0f;
        arg0->unk00_field1 = 2;
    } else {
        arg1->trans.x += 0.3f * temp_f31;
    }
}

static void EndBattle(BattleWork *arg0, OMOBJ *arg1) {
    float temp_f31 = 548.0f - arg1->trans.x;

    if (temp_f31 < 0.1f) {
        BoardFilterFadeOut(30);
        arg0->unk00_field1 = 8;
    } else {
        arg1->trans.x += 0.3f * temp_f31;
    }
}

static void ShowBattleGame(BattleWork *arg0, OMOBJ *arg1) {
    float var_r29;

    if (arg0->unk01 == 0) {
        if (BoardFilterFadePauseCheck()) {
            arg0->unk01 = 1;
            arg1->trans.z = 0.01f;
            arg1->trans.y = 0.0f;
            HuSprAttrReset(arg0->unk08, 0, HUSPR_ATTR_DISPOFF);
            HuSprPosSet(arg0->unk08, 0, 0.0f, 0.0f);
        } else {
            return;
        }
    }
    if (arg0->unk01 >= 90) {
        arg0->unk00_field1 = 8;
        arg0->unk01 = 90;
    }
    OSs8tof32((s8*) &arg0->unk01, &var_r29);
    arg1->trans.z = sind(var_r29);
    arg0->unk01 += 4;
}

static void RaiseBattleGame(BattleWork *arg0, OMOBJ *arg1) {
    float temp_f31 = -60.0f - arg1->trans.y;

    if (ABS(temp_f31) < 0.1f) {
        arg1->trans.y = -60.0f;
        arg0->unk00_field1 = 8;
    } else {
        arg1->trans.y += 0.2f * temp_f31;
    }
}

static void UpdateBattleCoin(BattleWork *arg0, OMOBJ *arg1) {
    s8 temp_r28;

    if (arg0->unk00_field2 != 0) {
        if (arg0->unk03++ < arg0->unk02) {
            arg0->unk04++;
            if (arg0->unk04 > 20) {
                arg0->unk04 = 20;
            }
            return;
        }
        if (arg0->unk00_field3 == 0 && arg0->unk04 >= 20 && BoardRandMod(100) > 50) {
            arg0->unk00_field3 = 1;
        }
        arg0->unk03 = 0;
        if (arg0->unk00_field3 != 0) {
            arg0->unk02 += 4;
            if (arg0->unk02 > 30) {
                arg0->unk02 = 30;
            }
        }
        OSf32tos8(&battleCoinPosF, &temp_r28);
        if (arg0->unk02 >= 30 && temp_r28 == battleCoinIdx) {
            arg0->unk00_field1 = 7;
            arg0->unk01 = 0;
            coinTakeMax = battleCoinTbl[temp_r28];
            HuAudFXPlay(0x305);
        } else {
            battleCoinPosF += 1.0f;
            HuAudFXPlay(0x304);
            if (battleCoinPosF >= 5.0f) {
                battleCoinPosF = 0.0f;
            }
        }
        HuSprBankSet(arg0->unk08, 1, temp_r28);
        return;
    }
    HuSprAttrReset(arg0->unk08, 2, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(arg0->unk08, 1, HUSPR_ATTR_NOANIM | HUSPR_ATTR_DISPOFF);
    HuSprPosSet(arg0->unk08, 2, 0.0f, 40.0f);
    HuSprPosSet(arg0->unk08, 1, 34.0f, 40.0f);
    HuSprScaleSet(arg0->unk08, 1, 0.9f, 0.9f);
    arg0->unk00_field2 = 1;
    arg0->unk01 = 0;
    arg1->rot.x = 50.0f;
}

static void ShowBattleCoin(BattleWork *arg0, OMOBJ *arg1) {
    float temp_f29;
    float var_f30;

    if (arg0->unk01 >= 90) {
        arg0->unk01 = 0;
        arg0->unk00_field1 = 8;
        var_f30 = 90.0f;
    } else {
        arg0->unk01++;
        OSu8tof32(&arg0->unk01, &var_f30);
    }
    if (coinTakeMax != 50) {
        var_f30 *= 6.0f;
    } else {
        var_f30 *= 10.0f;
    }
    while (var_f30 > 180.0f) {
        var_f30 -= 180.0f;
    }
    temp_f29 = 0.9f + sind(var_f30);
    HuSprScaleSet(arg0->unk08, 1, temp_f29, temp_f29);
}

/* Vanilla MP4 Battle card index (0..5) in DATADIR_BBATTLE files 4..9, or -1 for ported Battle games */
static s32 BattleMp4CardIndex(s32 mgIdx)
{
    s32 i;
    s32 card = 0;

    if (mgIdx < 0 || mgIdx >= MP7MG_FIRST) {
        return -1;
    }
    for (i = 0; i < MP7MG_FIRST; i++) {
        if (mgInfoTbl[i].type == 4) {
            if (i == mgIdx) {
                return (card < 6) ? card : -1;
            }
            card++;
        }
    }
    return -1;
}

static void InitBattleGameSpr(BattleWork *arg0, OMOBJ *arg1) {
    s32 k;
    s32 mgIdx;
    s32 card;
    s16 win;
    float sp8[2][2] = {
        { -130.0f, 30.0f },
        {  130.0f, 30.0f }
    };

    HuSprAttrReset(arg0->unk08, 3, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(arg0->unk08, 4, HUSPR_ATTR_DISPOFF);
    HuSprPosSet(arg0->unk08, 3, sp8[0][0], sp8[0][1]);
    HuSprPosSet(arg0->unk08, 4, sp8[1][0], sp8[1][1]);
    for (k = 0; k < 2; k++) {
        if (battleNameWin[k] != -1) {
            HuWinKill(battleNameWin[k]);
            battleNameWin[k] = -1;
        }
        mgIdx = battleMGList[battleMGIdx[k]] - 401;
        card = BattleMp4CardIndex(mgIdx);
        if (card >= 0) {
            HuSprAttrReset(arg0->unk08, card + 5, HUSPR_ATTR_DISPOFF);
            HuSprPosSet(arg0->unk08, card + 5, sp8[k][0], sp8[k][1]);
        } else if (mgIdx >= 0 && mgIdx < PORTMG_END && mgInfoTbl[mgIdx].name_mess != 0) {
            win = HuWinCreate(288.0f + sp8[k][0] - 96.0f, 240.0f + sp8[k][1] - 24.0f, 192, 48, 0);
            HuWinBGTPLvlSet(win, 0.0f);
            HuWinMesSpeedSet(win, 0);
            HuWinPriSet(win, 960);
            HuWinAttrSet(win, 0x100);
            HuWinMesSet(win, mgInfoTbl[mgIdx].name_mess);
            battleNameWin[k] = win;
        }
    }
    arg0->unk00_field1 = 8;
}

static void HideBattleSpr(void) {
    BattleWork *temp_r30;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (battleNameWin[i] != -1) {
            HuWinKill(battleNameWin[i]);
            battleNameWin[i] = -1;
        }
    }
    if (!battleObj) {
        return;
    }
    temp_r30 = omObjGetWork(battleObj, BattleWork);
    for (i = 0; i < 11; i++) {
        HuSprAttrSet(temp_r30->unk08, i, 4);
    }
}


static void VibratePad(BattleWork *arg0, OMOBJ *arg1) {
    s32 i;

    for (i = 0; i < 4; i++) {
        omVibrate(i, 12, 0xC, 0);
    }
    arg0->unk00_field1 = 8;
}

static void StopBattleBomb(void) {
    if (battleObj) {
        omObjGetWork(battleObj, BattleWork)->unk00_field0 = 1;
    }
}

static s32 GetBattleBombState(void) {
    if (!battleObj) {
        return 8;
    }
    return omObjGetWork(battleObj, BattleWork)->unk00_field1;
}

static void SetBattleBombState(s32 arg0) {
    BattleWork *var_r31;

    if (!battleObj) {
        return;
    }
    var_r31 = omObjGetWork(battleObj, BattleWork);
    var_r31->unk00_field1 = arg0;
    var_r31->unk01 = 0;
}

static s8 battleChanceTbl[][3][5] = {
    {
        { 10, 85,  5, 0, 0 },
        { 10, 75, 15, 0, 0 },
        { 10, 65, 25, 0, 0 },
    },
    {
        { 5, 70, 20,  5, 0 },
        { 5, 60, 25, 10, 0 },
        { 5, 50, 30, 10, 0 },
    },
    {
        { 5, 60, 20, 10,  5 },
        { 5, 45, 30, 15,  5 },
        { 5, 35, 30, 20, 10 },
    },
    {
        { 5, 45, 30, 15,  5 },
        { 5, 30, 35, 20, 10 },
        { 5, 20, 35, 25, 15 }
    }
};

static void SetBattleCoinValue(void) {
    s32 temp_r26;
    s32 temp_r25;
    s32 var_r28;
    s32 var_r29;
    s32 var_r30;
    s32 var_r27;
    s32 i;

    var_r30 = -1;
    for (i = 0; i < 4; i++) {
        if (BoardPlayerCoinsGet(i) > var_r30) {
            var_r30 = BoardPlayerCoinsGet(i);
        }
    }
    if (var_r30 >= 50) {
        var_r29 = 3;
    } else if (var_r30 >= 30) {
        var_r29 = 2;
    } else if (var_r30 >= 20) {
        var_r29 = 1;
    } else {
        var_r29 = 0;
    }
    temp_r25 = 3.0f * ((float) GWSystem.turn / GWSystem.max_turn);
    if (temp_r25 < 0) {
        temp_r25 = 0;
    } else if (temp_r25 > 2) {
        temp_r25 = 2;
    }
    temp_r26 = BoardRandMod(100);
    var_r27 = var_r28 = 0;
    for (i = 4; i >= 0; i--) {
        var_r28 += battleChanceTbl[var_r29][temp_r25][i];
        if (temp_r26 < var_r28) {
            var_r27 = i;
            break;
        }
    }
    battleCoinIdx = var_r27;
}

/* ==== MP7 port, duel/battle thread =========================================================
 * Under MP7 rules (settings page 2, GWRulesGet() == 7) the board plays like Mario Party 7:
 *  - an MP7 battle sometimes replaces the end-of-turn minigame (Mp7BattleRoll); the pot is
 *    taken like a Battle Space's and paid by MP4's result screen (coin_win = placing);
 *  - a Battle Space becomes a Duel Space (Mp7DuelExec): the lander picks a rival, they play an
 *    MP7 duel, and the winner stops the ! Block for a prize taken from the loser.
 * The games themselves are only offered when the minigame filter allows MP7 games. */

#define MP7_BATTLE_CHANCE 15 /* percent of end-of-turn minigames that become an MP7 battle */

static s32 mp7DuelResult = -1;
static s8 mp7DuelPlayer = -1;
static s8 mp7DuelRival = -1;
static s8 mp7DuelGroup[4];
static char mp7DuelText[128];

static s32 Mp7RulesOn(void)
{
    return GWRulesGet() == 7 && !BowserModeIsActive() && !_CheckFlag(FLAG_ID_MAKE(1, 11));
}

static s32 Mp6RulesOn(void)
{
    return GWRulesGet() == 6 && !BowserModeIsActive() && !_CheckFlag(FLAG_ID_MAKE(1, 11));
}

static s32 Mp6Or7RulesOn(void)
{
    return Mp7RulesOn() || Mp6RulesOn();
}

s32 Mp1RulesOn(void)
{
    return GWRulesGet() == 1 && !BowserModeIsActive() && !_CheckFlag(FLAG_ID_MAKE(1, 11));
}

s32 Mp2RulesOn(void)
{
    return GWRulesGet() == 2 && !BowserModeIsActive() && !_CheckFlag(FLAG_ID_MAKE(1, 11));
}

s32 Mp3RulesOn(void)
{
    return GWRulesGet() == 3 && !BowserModeIsActive() && !_CheckFlag(FLAG_ID_MAKE(1, 11));
}

static s32 MpPortRowMatches(s32 idx, s32 type)
{
    if (type == 9) {
        if (idx < MP7MG_FIRST) {
            return mgInfoTbl[idx].type == 6 && Mp7MgAllowed(idx, 9);
        }
        return mgInfoTbl[idx].type == 9 && Mp7MgAllowed(idx, 9);
    }
    return mgInfoTbl[idx].type == type && Mp7MgAllowed(idx, type);
}

/* a random row of this MP4 type across MP4/MP7/MP3/MP2/MP1 that the filter allows, or -1 */
static s32 Mp7RandomRow(s32 type)
{
    s16 list[PORTMG_END];
    s32 n = 0;
    s32 i;

    for (i = 0; i < PORTMG_END; i++) {
        if (MpPortRowMatches(i, type)) {
            list[n++] = (s16)i;
        }
    }
    if (n == 0) {
        return -1;
    }
    return list[BoardRandMod(n)];
}

/* Custom window text: ASCII letters and digits, ' ' -> the font's narrow space, 0xFF = wait for A. */
static void Mp7WinText(const char *text)
{
    char *c;

    strcpy(mp7DuelText, text);
    for (c = mp7DuelText; *c; c++) {
        if (*c == ' ') {
            *c = 0x10;
        }
    }
    BoardWinCreate(2, (uintptr_t)mp7DuelText, -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep(); /* let the old window's destructor run before the next one opens */
}

s32 Mp7BattleRoll(void)
{
    s32 idx;
    s32 i;

    if (!Mp6Or7RulesOn() || BoardRandMod(100) >= MP7_BATTLE_CHANCE) {
        return -1;
    }
    for (i = 0; i < 4; i++) {
        if (BoardPlayerCoinsGet(i) >= 10) {
            break;
        }
    }
    if (i == 4) {
        return -1; /* nobody could pay in, like a Battle Space */
    }
    idx = Mp7RandomRow(4);
    if (idx < 0) {
        return -1;
    }
    HuAudFXPlay(0x4F);
    Mp7WinText("It\x5Cs a Battle minigame\xC2\xFF");
    SetBattleCoinValue();
    coinTakeMax = battleCoinTbl[battleCoinIdx];
    TakeCoins();
    return idx;
}

void Mp7DuelResultSet(s32 player)
{
    mp7DuelResult = player;
}

s32 Mp7DuelResultGet(void)
{
    return mp7DuelResult;
}

/* ---- the ! Block prize ---- */
enum { MP7_PRIZE_COIN10, MP7_PRIZE_HALF, MP7_PRIZE_ALL, MP7_PRIZE_STAR1, MP7_PRIZE_STAR2, MP7_PRIZE_NONE, MP7_PRIZE_NUM };
static const char *mp7PrizeText[MP7_PRIZE_NUM] = {
    "\xC2 10 Coins", "\xC2 Half the Coins", "\xC2 All the Coins", "\xC2 1 Star", "\xC2 2 Stars", "\xC2 Nothing",
};
static char mp7PrizeBuf[MP7_PRIZE_NUM][40]; /* also the DK and Bowser wheel roulettes (at most MP7_PRIZE_NUM lines) */

/* A one-line roulette window cycling through texts; player stops it with A (a COM stops
 * it by itself). Returns the index shown when it stopped. */
static s32 Mp7TextRoulette(s32 winner, const char **text, s32 num)
{
    s16 win;
    s32 sel = BoardRandMod(num);
    s32 t = 0;
    s32 comStop = 90 + BoardRandMod(90);
    s32 i;
    s32 fx;
    char *c;

    for (i = 0; i < num; i++) {
        strcpy(mp7PrizeBuf[i], text[i]);
        for (c = mp7PrizeBuf[i]; *c; c++) {
            if (*c == ' ') {
                *c = 0x10;
            }
        }
    }
    win = HuWinCreate(180.0f, 200.0f, 280, 64, 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, (uintptr_t)mp7PrizeBuf[sel]);
    /* v17z208: 0x30A is MP4's looping wheel sound (char_wheel.c starts it once and stops it);
     * starting it every step left it running until the next minigame (Kyle 2026-12-06) */
    fx = HuAudFXPlay(0x30A);
    while (1) {
        HuPrcVSleep();
        if (++t % 5 == 0) {
            sel = (sel + 1) % num;
            HuWinMesSet(win, (uintptr_t)mp7PrizeBuf[sel]);
        }
        if (t < 30) {
            continue;
        }
        if (GWPlayer[winner].com ? (t >= comStop) : (HuPadBtnDown[GWPlayer[winner].port] & PAD_BUTTON_A)) {
            break;
        }
    }
    if (fx != -1) {
        HuAudFXStop(fx);
    }
    HuAudFXPlay(0x30B);
    HuPrcSleep(60);
    HuWinKill(win);
    return sel;
}

static s32 Mp7PrizeRoulette(s32 winner)
{
    return Mp7TextRoulette(winner, mp7PrizeText, MP7_PRIZE_NUM);
}

static void Mp7PrizeGive(s32 winner, s32 loser, s32 prize)
{
    s32 n = 0;
    s32 coins = BoardPlayerCoinsGet(loser);
    s32 stars = GWPlayer[loser].stars;
    s32 i;

    switch (prize) {
        case MP7_PRIZE_COIN10: n = coins < 10 ? coins : 10; break;
        case MP7_PRIZE_HALF: n = coins / 2; break;
        case MP7_PRIZE_ALL: n = coins; break;
        case MP7_PRIZE_STAR1: n = stars < 1 ? stars : 1; break;
        case MP7_PRIZE_STAR2: n = stars < 2 ? stars : 2; break;
    }
    if (prize == MP7_PRIZE_NONE || n == 0) {
        Mp7WinText("No prize this time\x85\xFF");
        return;
    }
    if (prize == MP7_PRIZE_STAR1 || prize == MP7_PRIZE_STAR2) {
        BoardPlayerStarsAdd(loser, -n);
        BoardPlayerStarsAdd(winner, n);
        HuAudFXPlay(0x338);
        Mp7WinText(n == 1 ? "The winner takes a Star\xC2\xFF" : "The winner takes 2 Stars\xC2\xFF");
        return;
    }
    for (i = 0; i < n; i++) {
        BoardPlayerCoinsAdd(loser, -1);
        BoardPlayerCoinsAdd(winner, 1);
        HuAudFXPlay(0xE);
        HuPrcSleep(n > 20 ? 1 : 3);
    }
    HuAudFXPlay(0xF);
    Mp7WinText("The winner takes the coins\xC2\xFF");
}

/* ---- the Duel Space ---- */
/* Mario Party 4 Deluxe's Dueling Swords (itemdx.h, hooks #027/#030/#034) and MP4-filtered Duel Spaces
   play MP4's Story Mode duels (m445-m449), which play GWPlayerCfg 0 and 1: the two duelists' configs
   go to slots 0 and 1 for the game and back before the board loads (main.c Mp7DuelCfgRestore); the
   winner is the slot whose coin_win reached 10. */
static s8 dxDuelSwapPending;
static s8 dxDuelSwapped;
static s8 mp4DuelUsed;
static s8 dxDuelOrder[4];
static s32 dxDuelWinner = -1;
static PlayerConfig dxDuelCfg[4];
void Mp7DuelCfgRestore(void);

static void Mp7DuelReturn(void)
{
    s32 winner = mp7DuelResult;
    s32 loser;
    s32 i;

    for (i = 0; i < 4; i++) {
        GWPlayerCfg[i].group = mp7DuelGroup[i];
    }
    BoardStatusItemSet(1);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    _ClearFlag(FLAG_ID_MAKE(1, 28));
    HuPrcSleep(30);
    if (mp4DuelUsed) {
        Mp7DuelCfgRestore();
        winner = dxDuelWinner;
        mp4DuelUsed = 0;
    }
    if (winner == mp7DuelPlayer || winner == mp7DuelRival) {
        loser = (winner == mp7DuelPlayer) ? mp7DuelRival : mp7DuelPlayer;
        Mp7WinText("Hit the \xC2 Block for a prize\xC2\xFF");
        Mp7PrizeGive(winner, loser, Mp7PrizeRoulette(winner));
    } else {
        Mp7WinText("It\x5Cs a draw\xC2\xFF");
    }
    mp7DuelPlayer = mp7DuelRival = -1;
    mp7DuelResult = -1;
}

static void Mp7DkCfgSwap(void);
static s8 mp7DkSwapPending;
static void Mp7BowserCfgSwap(void);
static s8 mp7BowserSwapPending;

/* Leave the board for row idx (instructions first); the board comes back through
 * BoardBattleExec with flag 1,4 set. */

static void Mp7DuelCfgSwap(void)
{
    s32 n = 2;
    s32 i;

    for (i = 0; i < 4; i++) {
        dxDuelCfg[i] = GWPlayerCfg[i];
    }
    dxDuelOrder[0] = mp7DuelPlayer;
    dxDuelOrder[1] = mp7DuelRival;
    for (i = 0; i < 4; i++) {
        if (i != mp7DuelPlayer && i != mp7DuelRival) {
            dxDuelOrder[n++] = i;
        }
    }
    for (i = 0; i < 4; i++) {
        GWPlayerCfg[i] = dxDuelCfg[dxDuelOrder[i]];
        GWPlayerCfg[i].group = i;
        GWPlayer[i].coin_win = 0;
    }
    dxDuelSwapped = 1;
    dxDuelWinner = -1;
}

void Mp7DuelCfgRestore(void)
{
    s32 i;

    if (!dxDuelSwapped) {
        return;
    }
    if (GWPlayer[0].coin_win >= 10) {
        dxDuelWinner = dxDuelOrder[0];
    }
    else if (GWPlayer[1].coin_win >= 10) {
        dxDuelWinner = dxDuelOrder[1];
    }
    else {
        dxDuelWinner = -1;
    }
    for (i = 0; i < 4; i++) {
        GWPlayerCfg[i] = dxDuelCfg[i];
    }
    dxDuelSwapped = 0;
}

void Mp7MgLaunch(s32 idx)
{
    s32 boardDir[] = { DATADIR_W01, DATADIR_W02, DATADIR_W03, DATADIR_W04, DATADIR_W05, DATADIR_W06, DATADIR_W10, DATADIR_W20, DATADIR_W21 };
    s32 async;
    s32 dir;
    s32 i;

    BoardAudSeqFadeOut(0, 1000);
    HuDataDirClose(DATADIR_BOARD);
    HuDataDirClose(DATADIR_BGUEST);
    HuDataDirClose(boardDir[GWBoardGet()]);
    HuPrcSleep(2);
    GWMGAvailSet(idx + 401);
    GWSystem.mg_next = idx;
    dir = _CheckFlag(FLAG_ID_MAKE(0, 11)) ? DATADIR_INST : mgInfoTbl[idx].data_dir;
    async = BoardDataDirReadAsync(dir);
    mp7DuelResult = -1;
    _SetFlag(FLAG_ID_MAKE(1, 14));
    WipeColorSet(0xFF, 0xFF, 0xFF);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    HuAudFXAllStop();
    _SetFlag(FLAG_ID_MAKE(1, 28));
    for (i = 0; i < 4; i++) {
        BoardPlayerMotionStart(i, 1, 0x40000001);
    }
    BoardDataAsyncWait(async);
    if (mp7DkSwapPending) {
        mp7DkSwapPending = 0;
        Mp7DkCfgSwap(); /* the screen is white now: the solo DK game plays player 0 */
    }
    if (mp7BowserSwapPending) {
        mp7BowserSwapPending = 0;
        Mp7BowserCfgSwap(); /* the solo Bowser game plays player 0 too */
    }
    if (dxDuelSwapPending) {
        dxDuelSwapPending = 0;
        Mp7DuelCfgSwap(); /* Deluxe Dueling Swords: MP4's Story duels play slots 0 and 1 */
    }
    BoardSoloDuelCfgSwap();
    _SetFlag(FLAG_ID_MAKE(1, 4));
    BoardNextOvlSet(DLL_instdll);
    BoardFilterFadeOut(30);
}

/* mp6hook.h (Super Mario Party boards, VS Space): a Battle minigame drawn as on MP4's Battle Space, no scene; the board has
   taken the coins (coins_battle). Back through BoardBattleExec with flag 1,4 set, as after ExecBattle. */
void BoardBattleStart(void)
{
    s16 list[64];
    s32 num = 0;
    s32 tries, mg, i;

    for (i = 0; i < PORTMG_END && num < 64; i++) {
        if (mgInfoTbl[i].type == 4 && Mp7MgAllowed(i, 4)) {
            list[num++] = i;
        }
    }
    if (num == 0) {
        for (i = 0; i < MP7MG_FIRST && num < 64; i++) {
            if (mgInfoTbl[i].type == 4) {
                list[num++] = i;
            }
        }
    }
    for (tries = 0; tries <= 200; tries++) {
        i = list[BoardRandMod(num)];
        mg = i + 401;
        if (GWMGListGet() == 2) {
            if (GWMGCustomGet(mg) != 0) {
                break;
            }
        } else if (GWMGListGet() == 1) {
            if (mgInfoTbl[i].flag & 1) {
                break;
            }
        } else if (BoardMGSetupPlaySearch(4, mg) == 0) {
            break;
        }
    }
    BoardMGSetupPlayPush(4, mg);
    for (tries = 0; tries < 4; tries++) {
        GWPlayer[tries].coin_win = 0;
        GWPlayer[tries].coin_collect = 0;
    }
    Mp7MgLaunch(i);
}

static void Mp7DuelPlay(s32 idx)
{
    s32 grp = 2;
    s32 i;

    for (i = 0; i < 4; i++) {
        mp7DuelGroup[i] = GWPlayerCfg[i].group;
        if (i == mp7DuelPlayer) {
            GWPlayerCfg[i].group = 0;
        } else if (i == mp7DuelRival) {
            GWPlayerCfg[i].group = 1;
        } else {
            GWPlayerCfg[i].group = grp++;
        }
    }
    if (idx < MP7MG_FIRST) {
        dxDuelSwapPending = 1;
        mp4DuelUsed = 1;
    } else {
        dxDuelSwapPending = 0;
        mp4DuelUsed = 0;
    }
    Mp7MgLaunch(idx);
}

static void Mp7DuelExec(void)
{
    Vec pos[3];
    s32 who[3];
    s32 com = -1;
    s32 best = -1;
    s32 idx;
    s32 n = 0;
    s32 i;
    s32 pick;

    if (_CheckFlag(FLAG_ID_MAKE(1, 4)) && mp7DuelPlayer == currPlayer) {
        Mp7DuelReturn();
        HuPrcEnd();
    }
    idx = Mp7RandomRow(9);
    HuAudFXPlay(0x34A);
    omVibrate(GWSystem.player_curr, 12, 6, 6);
    Mp7WinText("Duel\xC2 Pick your rival\x85\xFF");
    for (i = 0; i < 4; i++) {
        if (i == currPlayer) {
            continue;
        }
        BoardStatusPosGet(i, &pos[n]);
        pos[n].z = 0.0f;
        /* COM goes after the rival with the most to take */
        if (GWPlayer[i].stars * 100 + BoardPlayerCoinsGet(i) > best) {
            best = GWPlayer[i].stars * 100 + BoardPlayerCoinsGet(i);
            com = n;
        }
        who[n++] = i;
    }
    if (!GWPlayer[currPlayer].com) {
        com = -1;
    }
    BoardPickerCreate(currPlayer, 3, pos, com);
    BoardPickerBackFlagSet(0);
    while (!BoardPickerDoneCheck()) {
        HuPrcVSleep();
    }
    mp7DuelPlayer = currPlayer;
    pick = BoardPickerChoiceGet();
    mp7DuelRival = who[(pick >= 0 && pick < 3) ? pick : 0];
    Mp7DuelPlay(idx);
    HuPrcEnd();
}

/* ---- the DK Space (MP7 rules: MP4's Mushroom spaces) ----
 * As in MP7: Donkey Kong shows up, a wheel picks who plays (a solo DK game for the lander, or
 * one for everyone), then a DK minigame. Solo: the lander spins for a bonus first and gets it
 * by beating DK. Everyone: a banana slot sets the rate and every banana becomes coins.
 * The board comes back through BoardBattleExec (flag 1,4), like the Duel Space. */
enum { MP7_DK_STAR, MP7_DK_COIN30, MP7_DK_COIN20, MP7_DK_COIN10, MP7_DK_BONUS_NUM };
static const char *mp7DkBonusText[MP7_DK_BONUS_NUM] = { "\xC2 1 Star", "\xC2 30 Coins", "\xC2 20 Coins", "\xC2 10 Coins" };
static const char *mp7DkWhoText[2] = { "\xC2 Solo", "\xC2 Everyone" };
static const char *mp7DkRateText[3] = { "\xC2 1 Coin a Banana", "\xC2 2 Coins a Banana", "\xC2 3 Coins a Banana" };
static s8 mp7DkPlayer = -1;
static s8 mp7DkSolo;
static s8 mp7DkBonus;
static s8 mp7DkSwapped;
static s8 mp7DkGroup[4];
static s16 mp7DkResult[4];

/* The solo DK games play player 0, so the lander trades places with player 0 for the game. */
static void Mp7DkCfgSwap(void)
{
    PlayerConfig tmp;

    if (mp7DkPlayer <= 0) {
        return;
    }
    tmp = GWPlayerCfg[0];
    GWPlayerCfg[0] = GWPlayerCfg[mp7DkPlayer];
    GWPlayerCfg[mp7DkPlayer] = tmp;
    mp7DkSwapped ^= 1;
}

/* Called by every DK game's OvlReturnEx: +0x32 of MP7's GwPlayer = bananas (everyone),
 * or 10 when player 0 beat DK (solo). Puts the players back before the board loads. */
void Mp7DkResultSet(u8 *gwPlayer7)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        mp7DkResult[i] = *(s16 *)&gwPlayer7[i * 0x110 + 0x32];
    }
    if (mp7DkSwapped) {
        Mp7DkCfgSwap();
    }
}

static void Mp7DkCoinsAdd(s32 player, s32 n)
{
    s32 i;

    for (i = 0; i < n; i++) {
        BoardPlayerCoinsAdd(player, 1);
        HuAudFXPlay(0xE);
        HuPrcSleep(n > 20 ? 1 : 3);
    }
    HuAudFXPlay(0xF);
}

static void Mp7DkReturn(void)
{
    s32 player = mp7DkPlayer;
    s32 rate;
    s32 i;

    if (mp7DkSwapped) {
        Mp7DkCfgSwap(); /* the game never reported back */
    }
    for (i = 0; i < 4; i++) {
        GWPlayerCfg[i].group = mp7DkGroup[i];
    }
    BoardStatusItemSet(1);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    _ClearFlag(FLAG_ID_MAKE(1, 28));
    HuPrcSleep(30);
    if (mp7DkSolo) {
        if (mp7DkResult[0] >= 10) {
            Mp7WinText("Well done\xC2\x0AYou beat Donkey Kong\xC2\xFF");
            if (mp7DkBonus == MP7_DK_STAR) {
                BoardPlayerStarsAdd(player, 1);
                HuAudFXPlay(0x338);
                Mp7WinText("You earned a Star\xC2\xFF");
            } else {
                Mp7DkCoinsAdd(player, mp7DkBonus == MP7_DK_COIN30 ? 30 : mp7DkBonus == MP7_DK_COIN20 ? 20 : 10);
                Mp7WinText("You earned the coins\xC2\xFF");
            }
        } else {
            Mp7WinText("Too bad\x85\x0AYou didn\x5Ct beat the minigame\x82\x0Aso you get nothing\x85\xFF");
        }
    } else {
        Mp7WinText("Now spin the banana slot\x0A""for the exchange rate\xC2\xFF");
        rate = Mp7TextRoulette(player, mp7DkRateText, 3) + 1;
        for (i = 0; i < 4; i++) {
            if (mp7DkResult[i] > 0) {
                Mp7DkCoinsAdd(i, mp7DkResult[i] * rate);
            }
        }
        Mp7WinText("Donkey Kong turned the bananas\x0Ainto coins\xC2\xFF");
    }
    mp7DkPlayer = -1;
    for (i = 0; i < 4; i++) {
        mp7DkResult[i] = 0;
    }
}

static void Mp7DkExec(void)
{
    s32 soloIdx = Mp7RandomRow(11);
    s32 allIdx = Mp7RandomRow(10);
    s32 grp = 1;
    s32 i;

    HuAudFXPlay(0x34A);
    omVibrate(GWSystem.player_curr, 12, 6, 6);
    Mp7WinText("It\x5Cs Donkey Kong\x5Cs\x0Atime to shine\xC2\xFF");
    if (soloIdx >= 0 && allIdx >= 0) {
        Mp7WinText("Let\x5Cs see who gets to play\xC2\xFF");
        mp7DkSolo = Mp7TextRoulette(currPlayer, mp7DkWhoText, 2) == 0;
    } else {
        mp7DkSolo = soloIdx >= 0;
    }
    if (mp7DkSolo) {
        Mp7WinText("You\x5Cll play it solo\xC2\x0A""Beat it and Donkey Kong\x0Agives you a bonus\xC2\xFF");
        mp7DkBonus = Mp7TextRoulette(currPlayer, mp7DkBonusText, MP7_DK_BONUS_NUM);
    } else {
        Mp7WinText("Everyone plays\xC2\x0A""Donkey Kong will turn\x0Ayour bananas into coins\xC2\xFF");
    }
    mp7DkPlayer = currPlayer;
    for (i = 0; i < 4; i++) {
        mp7DkResult[i] = 0;
        mp7DkGroup[i] = GWPlayerCfg[i].group;
        if (mp7DkSolo) {
            GWPlayerCfg[i].group = (i == currPlayer) ? 0 : grp++;
        }
    }
    mp7DkSwapPending = mp7DkSolo;
    Mp7MgLaunch(mp7DkSolo ? soloIdx : allIdx);
    HuPrcEnd();
}

static void Mp7DkReturnExec(void)
{
    Mp7DkReturn();
    HuPrcEnd();
}

/* BoardMushroomExec (board/mushroom.c): 1 when the space was played as an MP7 DK Space */
s32 Mp7DkSpace(s32 player)
{
    if (Mp7MicSpace(player, GWPlayer[player].space_curr)) {
        return 1; /* an MP7 board's Mic Space, stored as a Mushroom Space */
    }
    if (!Mp6Or7RulesOn() || (Mp7RandomRow(10) < 0 && Mp7RandomRow(11) < 0)) {
        return 0; /* no DK game allowed: the space stays a Mushroom space */
    }
    if (!OrbMp4DkSpaceIs(GWPlayer[player].space_curr)) {
        return 0; /* MP4's own boards: only the MP7-style DK spots (orb.c OrbMp4SpotsPick, Kyle 2026-12-11) */
    }
    currPlayer = player;
    battleProc = HuPrcChildCreate(Mp7DkExec, 0x2004, 0x3800, 0, boardMainProc);
    HuPrcDestructorSet2(battleProc, DestroyBattle);
    while (battleProc) {
        HuPrcVSleep();
    }
    return 1;
}

/* ---- the Bowser Space (MP7 rules: Bowser games thread, 2026-12-08) ----
 * Read from MP7's own board code (main.dol KoopaMainEvent 0x801D4870, KoopaMgReturnEvent, the weight table
 * at 0x802736A0 and messages 0x1C0012-0x1C0025 of messdata_eng.bin):
 *  - Bowser shows up and spins the Wheel of Pain. Its six outcomes are who plays (the lander solo, or everyone)
 *    times what Bowser takes from whoever fails (a Star, all coins, half the coins). The outcome is drawn
 *    before the wheel stops, from a weight table picked by the lander's place (1st place: mostly a solo game
 *    for a Star; 4th place: mostly a game for everyone).
 *  - Outcomes with a Star are left out when the lander has no Star, and on Windmillville and Pyramid Park
 *    (MP7 does the same on its boards 4 and 2, whose Stars work differently).
 *  - A player who beats the game loses nothing. Bowser takes the penalty from everyone who failed; a player
 *    with no coins gets 10 coins from him instead ("That's so pathetic!!").
 * Solo games play player 0, so the lander trades places with player 0 for the game, like the DK solo games.
 * The board comes back through BoardBattleExec (flag 1,4), like the Duel and DK Spaces.
 * MP7 also leaves out "all coins" and every everyone-game when a GwSystem flag (byte 0, bit 0x40) is clear,
 * and turns everyone-games into solo ones when a global is 2 or less; both look like Solo Cruise checks and are
 * not copied (party mode always has four players). */
enum { MP7_BOWSER_STAR, MP7_BOWSER_ALL, MP7_BOWSER_HALF, MP7_BOWSER_ALL_STAR, MP7_BOWSER_ALL_ALL, MP7_BOWSER_ALL_HALF, MP7_BOWSER_NUM };
/* MP7 0x802736A0: { outcome, weight } x 6 for the lander's place 1st..4th */
static const s8 mp7BowserWeight[4][MP7_BOWSER_NUM][2] = {
    { { 0, 50 }, { 1, 15 }, { 2, 15 }, { 4, 10 }, { 5, 10 }, { 3, 0 } },
    { { 0, 30 }, { 1, 20 }, { 2, 10 }, { 4, 20 }, { 5, 10 }, { 3, 10 } },
    { { 0, 0 }, { 1, 10 }, { 2, 20 }, { 4, 30 }, { 5, 20 }, { 3, 20 } },
    { { 0, 0 }, { 1, 0 }, { 2, 10 }, { 4, 40 }, { 5, 20 }, { 3, 30 } },
};
static const char *mp7BowserWheelText[MP7_BOWSER_NUM] = {
    "\xC2 Solo \x3D a Star", "\xC2 Solo \x3D all coins", "\xC2 Solo \x3D half the coins",
    "\xC2 Everyone \x3D a Star", "\xC2 Everyone \x3D all coins", "\xC2 Everyone \x3D half the coins",
};
static const char *mp7BowserTakeText[3] = { "a Star", "all of your coins", "half of your coins" };
static char mp7BowserText[160];
static s8 mp7BowserPlayer = -1;
static s8 mp7BowserSolo;
static s8 mp7BowserTake;
static s8 mp7BowserSwapped;
static s8 mp7BowserReported;
static s8 mp7BowserGroup[4];
static s16 mp7BowserResult[4];

static void Mp7BowserCfgSwap(void)
{
    PlayerConfig tmp;

    if (mp7BowserPlayer <= 0) {
        return;
    }
    tmp = GWPlayerCfg[0];
    GWPlayerCfg[0] = GWPlayerCfg[mp7BowserPlayer];
    GWPlayerCfg[mp7BowserPlayer] = tmp;
    mp7BowserSwapped ^= 1;
}

/* Called by every Bowser game when it ends (OvlReturnEx, or m7NN_result.c's .dtors entry for games that end
 * through the MP7 MgSeq library): +0x32 of MP7's GwPlayer = 10 for a player who beat the game. Puts the
 * players back before the board loads. Does nothing outside a Bowser Space (Free Play). */
void Mp7BowserResultSet(u8 *gwPlayer7)
{
    s32 i;

    BowserModeMp7Result(gwPlayer7); /* MP7 port: an MP7 Bowser game as Bowser Mode's round game */
    if (mp7BowserPlayer < 0 || mp7BowserReported) {
        return;
    }
    mp7BowserReported = 1;
    for (i = 0; i < 4; i++) {
        mp7BowserResult[i] = *(s16 *)&gwPlayer7[i * 0x110 + 0x32];
    }
    if (mp7BowserSwapped) {
        Mp7BowserCfgSwap();
        /* the game's slot 0 was the lander: hand its result back to the lander's own slot */
        i = mp7BowserResult[0];
        mp7BowserResult[0] = mp7BowserResult[(s32)mp7BowserPlayer];
        mp7BowserResult[(s32)mp7BowserPlayer] = i;
    }
}

static void Mp7BowserTextSet(const char *a, const char *b, const char *c)
{
    strcpy(mp7BowserText, a);
    if (b) {
        strcpy(mp7BowserText + strlen(mp7BowserText), b);
    }
    if (c) {
        strcpy(mp7BowserText + strlen(mp7BowserText), c);
    }
    Mp7WinText(mp7BowserText);
}

/* the weighted draw of KoopaMainEvent (0x801D4C38 - 0x801D5070) */
static s32 Mp7BowserOutcome(s32 player)
{
    s32 rank = BoardPlayerRankCalc(player);
    s32 noStar = GWPlayer[player].stars <= 0 || GWBoardCustomGet() == GW_BOARD_CUSTOM_WINDMILL || GWBoardCustomGet() == GW_BOARD_CUSTOM_PYRAMID;
    s32 total = 0;
    s32 r;
    s32 i;

    if (rank < 0 || rank > 3) {
        rank = 0;
    }
    for (i = 0; i < MP7_BOWSER_NUM; i++) {
        s32 type = mp7BowserWeight[rank][i][0];
        if (noStar && (type == MP7_BOWSER_STAR || type == MP7_BOWSER_ALL_STAR)) {
            continue;
        }
        total += mp7BowserWeight[rank][i][1];
    }
    if (total <= 0) {
        return MP7_BOWSER_HALF;
    }
    r = BoardRandMod(total);
    for (i = 0; i < MP7_BOWSER_NUM; i++) {
        s32 type = mp7BowserWeight[rank][i][0];
        if (noStar && (type == MP7_BOWSER_STAR || type == MP7_BOWSER_ALL_STAR)) {
            continue;
        }
        if (r < mp7BowserWeight[rank][i][1]) {
            return type;
        }
        r -= mp7BowserWeight[rank][i][1];
    }
    return MP7_BOWSER_HALF;
}

/* The Wheel of Pain: spins like the other MP7 roulettes and stops on the outcome drawn beforehand. */
static void Mp7BowserWheel(s32 player, s32 outcome)
{
    s16 win;
    s32 sel = BoardRandMod(MP7_BOWSER_NUM);
    s32 t = 0;
    s32 stop = 0;
    s32 comStop = 90 + BoardRandMod(90);
    s32 fx;
    s32 i;
    char *c;

    for (i = 0; i < MP7_BOWSER_NUM; i++) {
        strcpy(mp7PrizeBuf[i], mp7BowserWheelText[i]);
        for (c = mp7PrizeBuf[i]; *c; c++) {
            if (*c == ' ') {
                *c = 0x10;
            }
        }
    }
    win = HuWinCreate(150.0f, 200.0f, 340, 64, 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, (uintptr_t)mp7PrizeBuf[sel]);
    fx = HuAudFXPlay(0x30A);
    while (1) {
        HuPrcVSleep();
        if (++t % 5 == 0) {
            if (stop && sel == outcome) {
                break;
            }
            sel = (sel + 1) % MP7_BOWSER_NUM;
            HuWinMesSet(win, (uintptr_t)mp7PrizeBuf[sel]);
        }
        if (t < 30 || stop) {
            continue;
        }
        if (GWPlayer[player].com ? (t >= comStop) : (HuPadBtnDown[GWPlayer[player].port] & PAD_BUTTON_A)) {
            stop = 1;
        }
    }
    if (fx != -1) {
        HuAudFXStop(fx);
    }
    HuAudFXPlay(0x30B);
    HuPrcSleep(60);
    HuWinKill(win);
}

static void Mp7BowserCoinsAdd(s32 player, s32 n)
{
    s32 step = n < 0 ? -1 : 1;
    s32 i;

    for (i = 0; i != n; i += step) {
        BoardPlayerCoinsAdd(player, step);
        HuAudFXPlay(0xE);
        HuPrcSleep((n > 20 || n < -20) ? 1 : 3);
    }
    HuAudFXPlay(0xF);
}

/* KoopaMgReturnEvent: Bowser takes the penalty from one player who failed */
static void Mp7BowserTakeFrom(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);

    if (mp7BowserTake == 0) {
        if (GWPlayer[player].stars > 0) {
            BoardPlayerStarsAdd(player, -1);
            HuAudFXPlay(0x338);
        }
        return;
    }
    if (coins <= 0) {
        Mp7WinText("Huh\xC3 You have no coins\x0A""at all\xC3 That\x5Cs so pathetic\xC2\xC2\xFF");
        Mp7WinText("OK\x82 chump\x82 here ya go\x85\x0AI\x5Cll give ya 10 coins\x85\x0ANow get with the program\xC2\xFF");
        Mp7BowserCoinsAdd(player, 10);
        return;
    }
    Mp7BowserCoinsAdd(player, -(mp7BowserTake == 1 ? coins : coins / 2));
}

static void Mp7BowserReturn(void)
{
    s32 player = mp7BowserPlayer;
    s32 lost = 0;
    s32 i;

    if (mp7BowserSwapped) {
        Mp7BowserCfgSwap(); /* the game never reported back */
    }
    for (i = 0; i < 4; i++) {
        GWPlayerCfg[i].group = mp7BowserGroup[i];
    }
    BoardStatusItemSet(1);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    _ClearFlag(FLAG_ID_MAKE(1, 28));
    HuPrcSleep(30);
    Mp7WinText("So\x85\x85\x85 Let\x5Cs see how you did\xC2\xFF");
    if (mp7BowserSolo) {
        if (mp7BowserResult[player] >= 10) {
            Mp7WinText("Grrr\xC2\xC2 I hate to show mercy\x82\x0A""but you leave me no choice\xC2\xC2\xFF");
        } else {
            Mp7BowserTextSet("Since you didn\x5Ct beat my\x0Aminigame\x82 say good\x3D""bye\x0Ato ", mp7BowserTakeText[(s32)mp7BowserTake], "\xC2\xFF");
            Mp7BowserTakeFrom(player);
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (mp7BowserResult[i] < 10) {
                lost++;
            }
        }
        if (lost == 0) {
            Mp7WinText("Wha\x3D\x3D\xC3\xC2 How did everyone finish\xC3\xC2\x0ARrraaarrrgghhh\xC2\x0AThat makes me MAD\xC2\xC2\xFF");
        } else {
            Mp7BowserTextSet("Since you didn\x5Ct beat my\x0Aminigame\x82 say good\x3D""bye\x0Ato ", mp7BowserTakeText[(s32)mp7BowserTake], "\xC2\xFF");
            for (i = 0; i < 4; i++) {
                if (mp7BowserResult[i] < 10) {
                    Mp7BowserTakeFrom(i);
                }
            }
        }
    }
    Mp7WinText("Come back and see me again\xC2\xC2\x0A""Bwah ha ha ha\xC2\xC2\xFF");
    mp7BowserPlayer = -1;
    mp7BowserReported = 0;
    for (i = 0; i < 4; i++) {
        mp7BowserResult[i] = 0;
    }
}

static void Mp7BowserExec(void)
{
    s32 soloIdx = Mp7RandomRow(13);
    s32 allIdx = Mp7RandomRow(12);
    s32 outcome = Mp7BowserOutcome(currPlayer);
    s32 grp = 1;
    s32 i;

    /* only the kinds of game the filter left on the disc */
    if (outcome >= MP7_BOWSER_ALL_STAR && allIdx < 0) {
        outcome -= 3;
    } else if (outcome < MP7_BOWSER_ALL_STAR && soloIdx < 0) {
        outcome += 3;
    }
    HuAudFXPlay(0x34A);
    omVibrate(GWSystem.player_curr, 12, 6, 6);
    Mp7WinText("Bwaaa ha ha\xC2\xC2 Happy to see me\xC3\x0AYou\x5Cre in Bowser\x5Cs world now\xC2\xFF");
    Mp7WinText("Now it\x5Cs time to spin the\x0AWheel of Pain and see\x0Awhat you play\xC2\xFF");
    Mp7BowserWheel(currPlayer, outcome);
    mp7BowserSolo = outcome < MP7_BOWSER_ALL_STAR;
    mp7BowserTake = mp7BowserSolo ? outcome : outcome - 3;
    if (mp7BowserSolo) {
        Mp7WinText("Too bad\xC2 You\x5Cre playing the\x0A""Bowser Minigame all by\x0Ayour lonesome\xC2\xFF");
        Mp7BowserTextSet("If you can\x5Ct beat my minigame\x82\x0Athen I\x5Cm gonna take\x0A", mp7BowserTakeText[(s32)mp7BowserTake], "\xC2\xFF");
    } else {
        Mp7WinText("The more the merrier\xC2 Now\x0A""everyone can bask in the glory\x0Aof my sweet minigame\xC2\xFF");
        Mp7BowserTextSet("If you lose the minigame\x82\x0Awatch out\xC2 I\x5Cm gonna steal\x0A", mp7BowserTakeText[(s32)mp7BowserTake], "\xC2\xFF");
    }
    mp7BowserPlayer = currPlayer;
    mp7BowserReported = 0;
    for (i = 0; i < 4; i++) {
        mp7BowserResult[i] = 0;
        mp7BowserGroup[i] = GWPlayerCfg[i].group;
        if (mp7BowserSolo) {
            GWPlayerCfg[i].group = (i == currPlayer) ? 0 : grp++;
        }
    }
    mp7BowserSwapPending = mp7BowserSolo;
    Mp7MgLaunch(mp7BowserSolo ? soloIdx : allIdx);
    HuPrcEnd();
}

static void Mp7BowserReturnExec(void)
{
    Mp7BowserReturn();
    HuPrcEnd();
}

/* BoardSpaceLandExec (board/space.c): 1 when the Bowser Space was played as an MP6/MP7 DK or Bowser Space */
s32 Mp7BowserSpace(s32 player)
{
    if (Mp6RulesOn() && GWBoardCustomIsMP6() && !GWMp6NightGet()) {
        /* MP6 boards share space type 6 for DK (day) / Bowser (night), stored as BOWSER_SPACE. */
        if (Mp7RandomRow(10) >= 0 || Mp7RandomRow(11) >= 0) {
            currPlayer = player;
            battleProc = HuPrcChildCreate(Mp7DkExec, 0x2004, 0x3800, 0, boardMainProc);
            HuPrcDestructorSet2(battleProc, DestroyBattle);
            while (battleProc) {
                HuPrcVSleep();
            }
            return 1;
        }
    }
    if (!Mp6Or7RulesOn() || (Mp7RandomRow(12) < 0 && Mp7RandomRow(13) < 0)) {
        return 0; /* no MP6/MP7 Bowser game allowed: MP4's own Bowser event */
    }
    currPlayer = player;
    battleProc = HuPrcChildCreate(Mp7BowserExec, 0x2004, 0x3800, 0, boardMainProc);
    HuPrcDestructorSet2(battleProc, DestroyBattle);
    while (battleProc) {
        HuPrcVSleep();
    }
    return 1;
}

/* ---- the Mic Space (MP7 rules + MP7 minigames: Kyle 2026-12-01) ----
 * MP7's mic minigames (played with buttons, src/REL/mp7/mic/mp7mic.c) are never in the roulette.
 * Under MP7 rules, with the minigame filter on MP7 or All, some spaces are Mic Spaces: landing on one
 * starts a random mic minigame. A 4-player one is for everyone, a 1-vs-3 one puts the lander alone
 * against the other three. MP4's result screen pays the winners as after any minigame, and the board
 * comes back through BoardBattleExec (flag 1,4), like the Duel Space.
 * Which spaces (Kyle: as many as MP7 had, 2 or 3 a board):
 *  - the Mario Party 7 boards: the spaces that were Mic Spaces in MP7 (the ports keep MP7's space
 *    numbers; they store them as Blue or Mushroom Spaces, which they stay under MP4 rules);
 *  - MP4's boards: 2 Blue Spaces (3 when the board has 40 or more), spread evenly over the board's
 *    Blue Spaces in space order, Star spots left out. No change to any board's space data. */
/* MP7's Mic Spaces by GWBoardCustomGet() (MP7 space type 11, read from MP7's w02-w05 space files;
 * Grand Canal and the Inferno from make_w71.py / make_w76.py, whose type 11 became T_MUSH) */
static const s16 mp7MicPortSpaces[7][3] = {
    { 0, 0, 0 },      /* none: an MP4 board */
    { 44, 52, 0 },    /* Grand Canal */
    { 15, 58, 0 },    /* Bowser's Enchanted Inferno */
    { 17, 39, 0 },    /* Pagoda Peak */
    { 18, 33, 0 },    /* Windmillville */
    { 79, 80, 0 },    /* Neon Heights */
    { 74, 93, 101 },  /* Pyramid Park */
};

static s8 mp7MicPlayer = -1;
static s8 mp7MicGroup[4];
static u8 mp7MicSpaceTbl[256 / 8]; /* bit per space (index - 1) */

/* a random installed mic game, or -1 (none installed, or the filter does not allow MP7 games) */
static s32 Mp7MicRow(void)
{
    s32 list[MP7MG_COUNT];
    s32 n = 0;
    s32 filter = Mp7MgFilterGet();
    s32 i;

    if (filter != MP7MG_FILTER_MP7 && filter != MP7MG_FILTER_ALL) {
        return -1;
    }
    for (i = MP7MG_FIRST; i < MP7MG_FIRST + MP7MG_COUNT; i++) {
        if (Mp7MgIsMic(i) && Mp7MgUsable(i) && (mgInfoTbl[i].type == 0 || mgInfoTbl[i].type == 1)) {
            list[n++] = i;
        }
    }
    if (n == 0) {
        return -1;
    }
    return list[BoardRandMod(n)];
}

static s32 Mp7MicOn(void)
{
    s32 filter = Mp7MgFilterGet();
    s32 i;

    if (!Mp7RulesOn() || (filter != MP7MG_FILTER_MP7 && filter != MP7MG_FILTER_ALL)) {
        return 0;
    }
    for (i = MP7MG_FIRST; i < MP7MG_FIRST + MP7MG_COUNT; i++) {
        if (Mp7MgIsMic(i) && Mp7MgUsable(i)) {
            return 1;
        }
    }
    return 0;
}

static s32 Mp7MicStarSpot(s32 space)
{
    s32 j;

    for (j = 0; j < 8; j++) {
        if (boardSpaceStarTbl[j] == space) {
            return 1;
        }
    }
    return 0;
}

/* Marks the Mic Spaces in mp7MicSpaceTbl. Only space data, the board and the Star spot table are
 * read (no BoardRand), so every frame and every landing sees the same spaces, wherever the Star is. */
static void Mp7MicSpaceBuild(void)
{
    s32 cnt = BoardSpaceCountGet(0);
    s32 port = GWBoardCustomGet();
    s32 blue = 0;
    s32 num;
    s32 k;
    s32 n;
    BoardSpace *sp;
    s32 i;

    memset(mp7MicSpaceTbl, 0, sizeof(mp7MicSpaceTbl));
    if (cnt > 256) {
        cnt = 256;
    }
    if (port > 0 && port < 7) {
        for (k = 0; k < 3; k++) {
            i = mp7MicPortSpaces[port][k];
            if (i > 0 && i <= cnt) {
                mp7MicSpaceTbl[(i - 1) >> 3] |= 1 << ((i - 1) & 7);
            }
        }
        return;
    }
    for (i = 1; i <= cnt; i++) {
        sp = BoardSpaceGet(0, i);
        if (sp != NULL && sp->type == 1 && !Mp7MicStarSpot(i)) {
            blue++;
        }
    }
    if (blue == 0) {
        return;
    }
    num = (blue >= 40) ? 3 : 2;
    /* the Blue Spaces numbered (2k+1) * blue / (2 * num), k = 0 .. num-1, in space order */
    for (i = 1, n = 0, k = 0; i <= cnt && k < num; i++) {
        sp = BoardSpaceGet(0, i);
        if (sp == NULL || sp->type != 1 || Mp7MicStarSpot(i)) {
            continue;
        }
        if (n == (2 * k + 1) * blue / (2 * num)) {
            mp7MicSpaceTbl[(i - 1) >> 3] |= 1 << ((i - 1) & 7);
            k++;
        }
        n++;
    }
}

static s32 Mp7MicSpaceIs(s32 space)
{
    if (space <= 0 || space > 256) {
        return 0;
    }
    return (mp7MicSpaceTbl[(space - 1) >> 3] >> ((space - 1) & 7)) & 1;
}

static void Mp7MicReturn(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        GWPlayerCfg[i].group = mp7MicGroup[i];
    }
    BoardStatusItemSet(1);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    _ClearFlag(FLAG_ID_MAKE(1, 28));
    HuPrcSleep(30);
    mp7MicPlayer = -1;
}

static void Mp7MicReturnExec(void)
{
    Mp7MicReturn();
    HuPrcEnd();
}

static void Mp7MicExec(void)
{
    s32 idx = Mp7MicRow();
    s32 i;

    if (idx < 0) {
        HuPrcEnd(); /* cannot happen: Mp7MicOn found one */
    }
    HuAudFXPlay(0x34A);
    omVibrate(GWSystem.player_curr, 12, 6, 6);
    Mp7WinText("It\x5Cs a Mic Space\xC2\x0ATime for a Mic minigame\xC2\xFF");
    for (i = 0; i < 4; i++) {
        mp7MicGroup[i] = GWPlayerCfg[i].group;
    }
    if (mgInfoTbl[idx].type == 1) {
        Mp7WinText("You take on the other three\xC2\xFF");
        for (i = 0; i < 4; i++) {
            GWPlayerCfg[i].group = (i == currPlayer) ? 0 : 1;
        }
    } else {
        Mp7WinText("Everyone plays\xC2\xFF");
    }
    mp7MicPlayer = currPlayer;
    Mp7MgLaunch(idx);
    HuPrcEnd();
}

/* BoardLandBlueExec (board/basic_space.c) and Mp7DkSpace (Mushroom Spaces of the MP7 ports):
 * 1 when this space was played as a Mic Space */
s32 Mp7MicSpace(s32 player, s32 space)
{
    if (!Mp7MicOn()) {
        return 0;
    }
    Mp7MicSpaceBuild();
    if (!Mp7MicSpaceIs(space)) {
        return 0;
    }
    currPlayer = player;
    battleProc = HuPrcChildCreate(Mp7MicExec, 0x2004, 0x3800, 0, boardMainProc);
    HuPrcDestructorSet2(battleProc, DestroyBattle);
    while (battleProc) {
        HuPrcVSleep();
    }
    return 1;
}

/* space.c DrawSpaces: under MP7 rules a Battle Space is drawn as MP7's Duel Space and a Mushroom
 * Space as MP7's DK Space (Kyle: MP7's own symbols on MP4's round space). Only when that space
 * really plays as one (rules on and a game of that kind allowed); no BoardRand use here. */
#include "mp7/mp7_space_icons.h"

static GXTexObj mp7SpaceIconObj;
static s8 mp7SpaceIconInit;

static s32 Mp7RowAny(s32 type)
{
    s32 i;

    for (i = 0; i < PORTMG_END; i++) {
        if (MpPortRowMatches(i, type)) {
            return 1;
        }
    }
    return 0;
}

/* once per frame: bit 0 = Battle Spaces show the Duel icon, bit 1 = Mushroom Spaces show DK,
 * bit 2 = some Blue Spaces show the Mic icon (Mp7MicSpaceIconCheck) */
s32 Mp7SpaceIconMask(void)
{
    s32 mask = 0;

    if (!Mp6Or7RulesOn()) {
        return 0;
    }
    if (Mp7RowAny(9)) {
        mask |= 1;
    }
    if (Mp7RowAny(10) || Mp7RowAny(11)) {
        mask |= 2;
    }
    if (Mp7MicOn()) {
        Mp7MicSpaceBuild();
        mask |= 4;
    }
    return mask;
}

/* space.c DrawSpaces, only while bit 2 of Mp7SpaceIconMask is set: 1 when Blue or Mushroom Space
 * `space` (1-based) is a Mic Space and is drawn with the Mic icon */
s32 Mp7MicSpaceIconCheck(s32 space)
{
    return Mp7MicSpaceIs(space);
}

/* the 192 x 64 texture: cell 0 Duel, cell 1 DK, cell 2 Mic */
GXTexObj *Mp7SpaceIconTex(void)
{
    if (!mp7SpaceIconInit) {
        DCStoreRange(mp7SpaceIconTex, sizeof(mp7SpaceIconTex));
        GXInitTexObj(&mp7SpaceIconObj, mp7SpaceIconTex, MP7_SPACE_ICON_W, MP7_SPACE_ICON_H, GX_TF_RGB5A3, GX_CLAMP, GX_CLAMP, GX_FALSE);
        GXInitTexObjLOD(&mp7SpaceIconObj, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
        mp7SpaceIconInit = 1;
    }
    return &mp7SpaceIconObj;
}

/* BoardBattleExec: 1 when the space was played as an MP7 Duel Space (or the board is
 * coming back from a DK Space game) */
/* ==== MP2 items (item2use.c): the Dueling Glove ===========================================
 * Used before the roll: the user picks a rival and a wager, they play a ported duel (MP7 / MP3
 * rows; the minigame filter first, any duel if it allows none), the board comes back through
 * BoardBattleExec (flag 1,4), the pot goes to the winner, and the user's turn starts over from the
 * roll (main.c Mp7GloveResumeTake). */
static s8 gloveDuelPlayer = -1;
s8 gloveResume;

/* a duel row for the Dueling Glove, -1 if none is available */
s32 Mp7GloveDuelRow(void)
{
    s16 list[PORTMG_END];
    s32 n = 0;
    s32 idx = Mp7RandomRow(9);
    s32 i;

    if (idx >= 0) {
        return idx;
    }
    for (i = MP7MG_FIRST; i < PORTMG_END; i++) {
        if (mgInfoTbl[i].type == 9 && Mp7MgUsable(i)) {
            list[n++] = (s16)i;
        }
    }
    return (n == 0) ? -1 : list[BoardRandMod(n)];
}

BOOL Mp7GloveDuelExists(void)
{
    s32 i;

    for (i = 0; i < PORTMG_END; i++) {
        if (MpPortRowMatches(i, 9)) {
            return TRUE;
        }
    }
    for (i = MP7MG_FIRST; i < PORTMG_END; i++) {
        if (mgInfoTbl[i].type == 9 && Mp7MgUsable(i)) {
            return TRUE;
        }
    }
    return FALSE;
}

/* leave the board for the duel (does not come back here: the board is killed) */
void Mp7GloveDuelStart(s32 player, s32 rival, s32 idx)
{
    gloveDuelPlayer = player;
    gloveResume = 0;
    mp7DuelPlayer = player;
    mp7DuelRival = rival;
    Mp7DuelPlay(idx);
}

static void Mp7GloveReturnExec(void)
{
    s32 winner = mp7DuelResult;
    s32 resume;
    s32 i;

    for (i = 0; i < 4; i++) {
        GWPlayerCfg[i].group = mp7DuelGroup[i];
    }
    BoardStatusItemSet(1);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    _ClearFlag(FLAG_ID_MAKE(1, 28));
    HuPrcSleep(30);
    if (mp4DuelUsed) {
        Mp7DuelCfgRestore();
        winner = dxDuelWinner;
        mp4DuelUsed = 0;
    }
    if (winner != mp7DuelPlayer && winner != mp7DuelRival) {
        winner = -1;
    }
    resume = 1;
    if (ItemDxOn()) {
        ItemDxDuelResult(mp7DuelPlayer, mp7DuelRival, winner); /* Deluxe: the bets (itemdxduel.c, #030) */
    }
    else if (Item5On()) {
        resume = Item5DuelResult(mp7DuelPlayer, mp7DuelRival, winner); /* MP5 Duel Capsule (item5use.c) */
    }
    else {
        Item2GloveDuelResult(mp7DuelPlayer, mp7DuelRival, winner);
    }
    gloveDuelPlayer = -1;
    mp7DuelPlayer = mp7DuelRival = -1;
    mp7DuelResult = -1;
    gloveResume = resume; /* MP5: a Duel Capsule landed on ends the turn */
    HuPrcEnd();
}

/* main.c, after the board came back from a Dueling Glove duel: TRUE once, the user's turn goes on */
s32 Mp7GloveResumeTake(void)
{
    s32 r = gloveResume;

    gloveResume = 0;
    return r;
}

static s32 Mp7DuelSpace(s32 player)
{
    if (_CheckFlag(FLAG_ID_MAKE(1, 4)) && gloveDuelPlayer == player) {
        currPlayer = player;
        battleProc = HuPrcChildCreate(Mp7GloveReturnExec, 0x2004, 0x3800, 0, boardMainProc);
        HuPrcDestructorSet2(battleProc, DestroyBattle);
        while (battleProc) {
            HuPrcVSleep();
        }
        return 1;
    }
    if (_CheckFlag(FLAG_ID_MAKE(1, 4)) && mp7MicPlayer == player) {
        currPlayer = player;
        battleProc = HuPrcChildCreate(Mp7MicReturnExec, 0x2004, 0x3800, 0, boardMainProc);
        HuPrcDestructorSet2(battleProc, DestroyBattle);
        while (battleProc) {
            HuPrcVSleep();
        }
        return 1;
    }
    if (_CheckFlag(FLAG_ID_MAKE(1, 4)) && mp7BowserPlayer == player) {
        currPlayer = player;
        battleProc = HuPrcChildCreate(Mp7BowserReturnExec, 0x2004, 0x3800, 0, boardMainProc);
        HuPrcDestructorSet2(battleProc, DestroyBattle);
        while (battleProc) {
            HuPrcVSleep();
        }
        return 1;
    }
    if (_CheckFlag(FLAG_ID_MAKE(1, 4)) && mp7DkPlayer == player) {
        currPlayer = player;
        battleProc = HuPrcChildCreate(Mp7DkReturnExec, 0x2004, 0x3800, 0, boardMainProc);
        HuPrcDestructorSet2(battleProc, DestroyBattle);
        while (battleProc) {
            HuPrcVSleep();
        }
        return 1;
    }
    if (!Mp6Or7RulesOn()) {
        return 0;
    }
    if (!(_CheckFlag(FLAG_ID_MAKE(1, 4)) && mp7DuelPlayer == player) && Mp7RandomRow(9) < 0) {
        return 0; /* no MP7 duel allowed: the space stays a Battle Space */
    }
    currPlayer = player;
    battleProc = HuPrcChildCreate(Mp7DuelExec, 0x2004, 0x3800, 0, boardMainProc);
    HuPrcDestructorSet2(battleProc, DestroyBattle);
    while (battleProc) {
        HuPrcVSleep();
    }
    return 1;
}

/* ==== MP5 boards (w01Dll mp5eng_core.c MBMgCall*): MP5's capsule scenes leave the board for a minigame and pick
 * up again with the result when the board comes back (MP5 main.c *MgEndExec). The board program is reloaded after
 * a minigame, so its lasting MP5 state lives here in main.dol (Mp5KeepWorkGet), and the minigame goes through the
 * same launcher as the MP7 Duel / DK / Bowser Spaces (flag 1,4, back through BoardBattleExec -> boardMgReturnHook).
 * kind: 1 VS (row of type 0/1/2 by players), 2 DK (everyone), 3 Bowser (everyone), 4 duel (player vs rival). */
static u8 mp5KeepWork[0x400] ATTRIBUTE_ALIGN(32);
static s8 mp5MgKind;
static s8 mp5MgPlayer = -1;

void *Mp5KeepWorkGet(void)
{
    return mp5KeepWork;
}

/* a row of mgInfoTbl type `type`: the Minigames setting first; if it leaves none, any installed one; -1 none */
s32 Mp5MgRow(s32 type)
{
    s16 list[PORTMG_END];
    s32 n = 0;
    s32 i;

    if (type == 9) {
        return Mp7GloveDuelRow();
    }
    for (i = 0; i < PORTMG_END; i++) { /* MP4 rows too (VS: 4P / 1v3 / 2v2) */
        if (mgInfoTbl[i].type == type && Mp7MgAllowed(i, type)) {
            list[n++] = (s16)i;
        }
    }
    if (n > 0) {
        return list[BoardRandMod(n)];
    }
    for (i = MP7MG_FIRST; i < PORTMG_END; i++) {
        if (mgInfoTbl[i].type == type && Mp7MgUsable(i) && !Mp7MgIsMic(i)) {
            list[n++] = (s16)i;
        }
    }
    return (n == 0) ? -1 : list[BoardRandMod(n)];
}

/* leave the board for row idx (does not come back: the board is killed) */
void Mp5MgLaunch(s32 kind, s32 player, s32 rival, s32 idx)
{
    s32 i;

    mp5MgKind = kind;
    mp5MgPlayer = player;
    for (i = 0; i < 4; i++) {
        GWPlayer[i].coin_win = 0;
        GWPlayer[i].coin_collect = 0;
    }
    if (kind == 4) {
        mp7DuelPlayer = player;
        mp7DuelRival = rival;
        Mp7DuelPlay(idx); /* groups: player 0, rival 1, the others 2 and 3 (put back by Mp5MgTake) */
        return;
    }
    if (kind == 2) {
        mp7DkPlayer = player;
        for (i = 0; i < 4; i++) {
            mp7DkResult[i] = 0;
        }
    }
    if (kind == 3) {
        mp7BowserPlayer = player;
        mp7BowserReported = 0;
        for (i = 0; i < 4; i++) {
            mp7BowserResult[i] = 0;
        }
    }
    Mp7MgLaunch(idx);
}

/* back on the board (boardMgReturnHook): the kind that was played (0 none) and each player's result, MP5's
 * mgCoinBonus: VS = coin_win, DK = bananas, Bowser = 10 if beaten, duel = 10 for the winner */
s32 Mp5MgTake(s32 player, s16 *result)
{
    s32 kind = mp5MgKind;
    s32 i;

    if (kind == 0 || player != mp5MgPlayer || !_CheckFlag(FLAG_ID_MAKE(1, 4))) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        result[i] = GWPlayer[i].coin_win;
    }
    if (kind == 2) {
        for (i = 0; i < 4; i++) {
            result[i] = mp7DkResult[i];
        }
        mp7DkPlayer = -1;
    } else if (kind == 3) {
        for (i = 0; i < 4; i++) {
            result[i] = mp7BowserResult[i];
        }
        mp7BowserPlayer = -1;
        mp7BowserReported = 0;
    } else if (kind == 4) {
        s32 winner = mp7DuelResult;

        if (mp4DuelUsed) {
            Mp7DuelCfgRestore();
            winner = dxDuelWinner;
            mp4DuelUsed = 0;
        }
        for (i = 0; i < 4; i++) {
            GWPlayerCfg[i].group = mp7DuelGroup[i];
            result[i] = (i == winner) ? 10 : 0;
        }
        mp7DuelPlayer = mp7DuelRival = -1;
        mp7DuelResult = -1;
    }
    mp5MgKind = 0;
    mp5MgPlayer = -1;
    return kind;
}
