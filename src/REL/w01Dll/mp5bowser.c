/* Bowser's Nightmare (Mario Party 5 board 7), MP5 boards thread 12-21. MP5's w07Dll has no C in the decomp
   (github.com/mariopartyrd/marioparty5 @721f6ce): this is C written from its dtk-split asm and checked with objdiff
   against the retail w07Dll.rel object code (about 90% identical, the rest register order), then ported with
   tools/mp5/port_mp5c.py. mp5board/mb5.h maps its MP5 board engine calls onto the MP4 engine. Changes from MP5
   are marked "MP5 port". */
#include "mp5board/mb5.h"
#include "mp5board/board/main.h"
#include "mp5board/board/model.h"
#include "mp5board/board/scroll.h"
#include "mp5board/board/opening.h"
#include "mp5board/board/masu.h"
#include "mp5board/board/branch.h"
#include "mp5board/board/player.h"
#include "mp5board/board/window.h"
#include "mp5board/board/com.h"
#include "mp5board/board/status.h"
#include "mp5board/board/camera.h"
#include "mp5board/board/coin.h"
#include "mp5board/board/effect.h"
#include "mp5board/board/audio.h"
#include "mp5board/board/capsule.h"

#include "game/wipe.h"
#include "game/pad.h"
#include "mp5board/datanum/charmot.h"
#include "mp5board/datanum/capsulechar4.h"
#include "mp5board/messdir_enum.h"
#include "mp5board/datadir_enum.h"

/* Bowser's Nightmare (Mario Party 5 board 7). Written from the w07Dll.rel disassembly (dtk split of the
   retail GP5E01 REL, names from the decomp's symbols.txt) and checked against the original object code. */

#define W07_DATA(n) DATANUM(DATA_w07, n)
#define W07_MESS(n) MESSNUM(MESS_BOARD_W07, n)

/* MP5's own board space flags (low 16 bits) */
#ifndef MSM_SE_BD7_01
#define MSM_SE_BD7_01 1558
#define MSM_SE_BD7_02 1559
#define MSM_SE_BD7_03 1560
#define MSM_SE_BD7_04 1561
#define MSM_SE_BD7_05 1562
#define MSM_SE_BD7_06 1563
#define MSM_SE_BD7_07 1564
#define MSM_SE_BD7_08 1565
#define MSM_SE_BD7_09 1566
#define MSM_SE_BD7_10 1567
#define MSM_SE_BD7_11 1568
#define MSM_SE_BD7_12 1569
#endif

#define MB7EV_MASU_KOOPAWALK MASU_FLAG_BIT(15) /* ? space: Bowser walks out of his door */
#define MB7EV_MASU_KOOPAPATH MASU_FLAG_BIT(14) /* the way Bowser walks */
#define MB7EV_MASU_DOKAN_L MASU_FLAG_BIT(13)
#define MB7EV_MASU_DOKANIN_L MASU_FLAG_BIT(12)
#define MB7EV_MASU_DOKAN_R MASU_FLAG_BIT(11)
#define MB7EV_MASU_DOKANIN_R MASU_FLAG_BIT(10)
#define MB7EV_MASU_KOOPACUBE MASU_FLAG_BIT_MULTI(8, 2)
#define MB7EV_MASU_HOU MASU_FLAG_BIT(7)
#define MB7EV_MASU_ASIBA_L MASU_FLAG_BIT(6)
#define MB7EV_MASU_ASIBA_R MASU_FLAG_BIT(5)
#define MB7EV_MASU_ASIBA (MB7EV_MASU_ASIBA_L|MB7EV_MASU_ASIBA_R)

typedef struct MB7_Koopa_s {
    int jumpF; //0x00
    int jumpNextF; //0x04
    int coinLoseF; //0x08
    int mode; //0x0C
    int prevMasuId; //0x10
    int masuId; //0x14
    int turnF; //0x18
    int stompF; //0x1C
    int step; //0x20
    float time; //0x24
    float maxTime; //0x28
    float gravity; //0x2C
    float rotTarget; //0x30
    int mdlId[4]; //0x34
    int motId[9]; //0x44
    int effMdlId; //0x68
    int dirId; //0x6C
    int motNo; //0x70
    int fxState; //0x74
    HuVecF pos; //0x78
    HuVecF rot; //0x84
    HuVecF vel; //0x90
} MB7_KOOPA;

typedef struct MB7_Hou_s {
    int mode; //0x00
    int unk04[3]; //0x04
    float rotY; //0x10
    float rotSpeed; //0x14
    float fireScale; //0x18
    BOOL fireF; //0x1C
    int unk20[4]; //0x20
    int effMdlId[4]; //0x30
    HuVecF firePos; //0x40
    HuVecF rot; //0x4C
    HuVecF unk58; //0x58
    HuVecF kupaPos; //0x64
    int unk70[5]; //0x70
} MB7_HOU;

typedef struct MB7_Player_s {
    BOOL hitF; //0x00
    int unk04; //0x04
    int mode; //0x08
    int masuId; //0x0C
    int step; //0x10
    float maxTime; //0x14
    float unk18; //0x18
    float rotTarget; //0x1C
    int motId; //0x20
    int unk24[2]; //0x24
    HuVecF pos; //0x2C
    HuVecF rot; //0x38
    HuVecF vel; //0x44
    int unk50[3]; //0x50
} MB7_PLAYER;

typedef struct MB7_Work_s {
    int objMdlId[11]; //0x00
    int backObjMdlId[24]; //0x2C
    ANIMDATA *effAnim[2]; //0x8C
    s16 effMdlId[4]; //0x94
    int unk9C; //0x9C
    MB7_KOOPA koopa; //0xA0
    MB7_HOU hou; //0x13C
    MB7_PLAYER player[4]; //0x1C0
    int masuNum; //0x330
    u8 *redTime; //0x334
} MB7_WORK;

static u32 mb7_ObjFileTbl[11] = {
    W07_DATA(4),
    W07_DATA(6),
    W07_DATA(7),
    W07_DATA(8),
    W07_DATA(11),
    W07_DATA(12),
    W07_DATA(13),
    W07_DATA(14),
    W07_DATA(16),
    W07_DATA(17),
    W07_DATA(18)
};

static int mb7_BackObjFileTbl[24] = {
    W07_DATA(5), W07_DATA(5), W07_DATA(5), W07_DATA(5), W07_DATA(5), W07_DATA(5),
    W07_DATA(9), W07_DATA(9), W07_DATA(9), W07_DATA(9),
    W07_DATA(10), W07_DATA(10), W07_DATA(10), W07_DATA(10), W07_DATA(10), W07_DATA(10),
    W07_DATA(15), W07_DATA(15), W07_DATA(15), W07_DATA(15), W07_DATA(15), W07_DATA(15), W07_DATA(15), W07_DATA(15)
};

static HuVecF mb7_BackObjPosTbl[24] = {
    { -685, 685, -4260 }, { 685, 685, -4260 },
    { -945, 400, -1120 }, { 945, 400, -1120 },
    { -615, -315, 645 }, { 615, -315, 645 },
    { -715, -100, -1600 }, { 715, -100, -1600 },
    { -715, -100, -2435 }, { 715, -100, -2435 },
    { -2270, 1465, -5835 }, { 2270, 1465, -5835 },
    { -3530, 500, -2660 }, { 3530, 500, -2660 },
    { -2895, 500, -2030 }, { 2895, 500, -2030 },
    { -615, 1400, -4950 }, { 615, 1400, -4950 },
    { -3025, 500, -3175 }, { 3025, 500, -3175 },
    { -2385, 500, -2545 }, { 2385, 500, -2545 },
    { -1245, -400, -300 }, { 1245, -400, -300 }
};

static float mb7_BackObjRotYTbl[24] = {
    -60, 60, -45, 45, 30, -30, 0, 0, 0, 0, -150, 150, -45, 45, -45, 45, 0, 0, -45, 45, -45, 45, 45, -45
};

static HuVecF mb7ev_DoorPosTbl[2] = {
    { 4400, 495, -4000 },
    { -4400, 495, -4000 }
};

static HuVecF mb7ev_KoopaWalkStartPosTbl[2] = {
    { 4580, 495, -4260 },
    { -4580, 495, -4260 }
};

static HuVecF mb7ev_DustColTbl[4] = {
    { 128, 128, 128 },
    { 64, 64, 64 },
    { 64, 64, 192 },
    { 131, 131, 0 }
};

static HuVecF mb7ev_KoopaCubePosTbl[2][2] = {
    { { -3850, 1150, -5780 }, { -3635, 1150, -6000 } },
    { { 3850, 1150, -5780 }, { 3635, 1150, -6000 } }
};

static HuVecF mb7ev_KoopaAsibaPosTbl[2] = {
    { -3925, 1350, -6085 },
    { 3925, 1350, -6085 }
};

static HuVecF mb7ev_KoopaCubeDustColTbl[4] = {
    { 192, 64, 64 },
    { 0, 131, 131 },
    { 64, 64, 192 },
    { 131, 131, 0 }
};

static int mb7ev_KoopaMotFileTbl[9] = {
    DATANUM(DATA_capsulechar4, 1),
    DATANUM(DATA_capsulechar4, 2),
    DATANUM(DATA_capsulechar4, 3),
    DATANUM(DATA_capsulechar4, 4),
    DATANUM(DATA_capsulechar4, 5),
    DATANUM(DATA_capsulechar4, 7),
    DATANUM(DATA_capsulechar4, 6),
    DATANUM(DATA_capsulechar4, 13),
    DATANUM(DATA_capsulechar4, 16)
};

static OMOBJ *mb7_MainObj;
static MB7_WORK mb7_Work;
static u8 *mb7_SaveWorkP;
static MBMODELID mb7_MainMdlId;

void MB7_Create(void);
void MB7_ObjectCreate(void);
void MB7_Kill(void);
void MB7_MainObjUpdate(OMOBJ *obj);
void MB7_LightSet(void);
void MB7_LightReset(void);
int MB7Ev_MasuHatena(int playerNo);
int MB7Ev_MasuWalkPre(int playerNo);
int MB7Ev_MasuWalkPost(int playerNo);
int MB7_MasuPathCheck(s16 id, u32 flag, s16 *linkTbl, BOOL endF);
void MB7Ev_KoopaWalk(int playerNo);
void MB7Ev_KoopaWalkUpdate(void);
void MB7Ev_KoopaWalkPlayerUpdate(void);
void MB7Ev_KoopaWalkCoinLose(void);
void MB7Ev_KoopaWalkDustCreate(int type);
void MB7_EffDustHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB7Ev_Dokan(int playerNo);
void MB7Ev_DokanSet(int playerNo, s16 masuId, BOOL upF);
void MB7Ev_DokanPlayerSet(int playerNo, s16 masuId, BOOL outF);
void MB7Ev_DokanIn(int playerNo);
void MB7Ev_KoopaCube(int playerNo);
void MB7Ev_KoopaAsibaUpdate(void);
HU3DMODELID MB7Ev_KoopaCubeDustCreate(HuVecF *pos, int type);
void MB7Ev_KoopaCubeDustEffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB7Ev_Hou(int playerNo);
void MB7Ev_HouPlayerUpdate(void);
void MB7Ev_KoopaInit(void);
void MB7Ev_KoopaCreate(void);
void MB7Ev_KoopaMotionCreate(int motNo);
void MB7Ev_KoopaDataClose(void);
void MB7Ev_KoopaMotionNoSet(int motNo, BOOL loopF);
void MB7Ev_KoopaMotionShiftSet(int motNo, BOOL loopF);
BOOL MB7Ev_KoopaMotionCheck(void);
void MB7Ev_KoopaWalkFxPlay(void);
void MB7Ev_KoopaClose(void);
void MB7Ev_KoopaFire1Hook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB7Ev_KoopaFire2Hook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB7Ev_KoopaFire3Hook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB7Ev_KoopaFire4Hook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB7Ev_MasuRedInit(void);
void MB7Ev_MasuRedClose(void);
void MB7Ev_MasuRedSet(int masuId);
BOOL MB7Ev_RedResetWin(void);
void MB7Ev_RedResetHook(void);
float MB7_DistRatioGet(HuVecF *a, HuVecF *b, HuVecF *dir);
float MB7_AngleDiff(float a, float b);
u32 MB7Ev_BitGet(u32 flag, u32 mask);
u32 MB7Ev_MasuFlagGet(u32 no, u32 mask);

void MB7_Create(void)
{
    HuVecF openingPos = { 0, -1000, -4500 };
    HuVecF openingRot = { -33, 0, 0 };
    HuVecF mapPos = { 0, 0, -2500 };
    HuVecF mapRot = { -78, 0, 0 };
    int boardNo = MBBoardNoGet();
    memset(&mb7_Work, 0, sizeof(mb7_Work));
    HuAudSndGrpSetSet(MSM_GRP_BD7);
    mb7_SaveWorkP = (u8 *)&Mb5SystemX()->mbSaveWork[0];
    MBMasuCreate(W07_DATA(0));
    mb7_MainMdlId = MBModelCreate(W07_DATA(1), NULL, FALSE);
    MBModelPosSet(mb7_MainMdlId, 0, 0, 0);
    MBModelAttrSet(mb7_MainMdlId, HU3D_MOTATTR_LOOP);
    MBScrollInit(W07_DATA(2), 21000, -2500);
    MBOpeningViewSet(&openingRot, &openingPos, 20000);
    MBMapViewCameraSet(&mapRot, &mapPos, 21000);
    MBLightHookSet(MB7_LightSet, MB7_LightReset);
    MBCapsuleColCreate(W07_DATA(3));
    MBBranchFlagSet(MB7EV_MASU_ASIBA_L);
    MBBranchFlagSet(MB7EV_MASU_ASIBA_R);
    MBMasuPathCheckHookSet(MB7_MasuPathCheck);
    if(Mb5SystemX()->last5Effect == 3) {
        MBMasuTypeChange(MASU_TYPE_RED, MASU_TYPE_KUPA);
    }
    MB7Ev_MasuRedInit();
    MB7_ObjectCreate();
    HuDataDirClose(W07_DATA(0));
    MBMasuWalkPreHookSet(MB7Ev_MasuWalkPre);
    MBMasuWalkPostHookSet(MB7Ev_MasuWalkPost);
    MBMasuHatenaHookSet(MB7Ev_MasuHatena);
    mb7_MainObj = omAddObjEx(mbObjMan, 32768, 0, 0, -1, MB7_MainObjUpdate);
}

void MB7_ObjectCreate(void)
{
    HuVecF pos = { 0, 0, 0 };
    int i;
    int mdlId;
    for(i=0; i<11; i++) {
        mb7_Work.objMdlId[i] = MB_MODEL_NONE;
    }
    for(i=0; i<24; i++) {
        mb7_Work.backObjMdlId[i] = MB_MODEL_NONE;
    }
    for(i=0; i<4; i++) {
        mb7_Work.effMdlId[i] = HU3D_MODELID_NONE;
    }
    for(i=0; i<11; i++) {
        if(mb7_ObjFileTbl[i] != 0) {
            mb7_Work.objMdlId[i] = mdlId = MBModelCreate(mb7_ObjFileTbl[i], NULL, FALSE);
            MBModelPosSet(mdlId, 0, 0, 0);
            MBMotionSpeedSet(mdlId, 0);
            MBMotionShapeSpeedSet(mdlId, 0);
        }
    }
    for(i=0; i<24; i++) {
        mb7_Work.backObjMdlId[i] = mdlId = MBModelCreate(mb7_BackObjFileTbl[i], NULL, TRUE);
        MBModelPosSetV(mdlId, &mb7_BackObjPosTbl[i]);
        MBModelRotSet(mdlId, 0, mb7_BackObjRotYTbl[i], 0);
    }
    mdlId = mb7_Work.objMdlId[0];
    if(mdlId >= 0) {
        MBModelAttrSet(mdlId, HU3D_MOTATTR_LOOP);
        MBModelAttrSet(mdlId, HU3D_MOTATTR_SHAPE_LOOP);
        MBMotionSpeedSet(mdlId, 0.5f);
        MBMotionShapeSpeedSet(mdlId, 0.5f);
    }
    if(mb7_Work.objMdlId[2] >= 0) {
        MBModelPosSet(mb7_Work.objMdlId[2], 0, 1495, -4645);
    }
    for(i=4; i<=10; i++) {
        mdlId = mb7_Work.objMdlId[i];
        if(mdlId >= 0) {
            MBModelDispSet(mdlId, FALSE);
        }
    }
    Hu3DModelLayerSet(MBModelIdGet(mb7_Work.objMdlId[10]), 2);
    for(i=16; i<24; i++) {
        mdlId = mb7_Work.backObjMdlId[i];
        if(mdlId >= 0) {
            MBModelAttrSet(mdlId, HU3D_MOTATTR_LOOP);
            MBMotionSpeedSet(mdlId, 1);
        }
    }
    mb7_Work.effAnim[0] = HuSprAnimRead(HuDataReadNum(W07_DATA(19), HU_MEMNUM_OVL));
    mb7_Work.effAnim[1] = HuSprAnimRead(HuDataReadNum(W07_DATA(20), HU_MEMNUM_OVL));
    mb7_Work.effMdlId[0] = MBEffCreate(mb7_Work.effAnim[0], 1);
    mb7_Work.effMdlId[1] = MBEffCreate(mb7_Work.effAnim[1], 1);
}

void MB7_Kill(void)
{
    int i;
    if(mb7_MainMdlId >= 0) {
        MBModelKill(mb7_MainMdlId);
        mb7_MainMdlId = MB_MODEL_NONE;
    }
    MB7Ev_MasuRedClose();
    MBCameraModelViewSet(MB_MODEL_NONE, NULL, NULL, -1, 45, 63);
    for(i=0; i<11; i++) {
        if(mb7_Work.objMdlId[i] >= 0) {
            MBModelKill(mb7_Work.objMdlId[i]);
        }
        mb7_Work.objMdlId[i] = MB_MODEL_NONE;
    }
    for(i=0; i<24; i++) {
        if(mb7_Work.backObjMdlId[i] >= 0) {
            MBModelKill(mb7_Work.backObjMdlId[i]);
        }
        mb7_Work.backObjMdlId[i] = MB_MODEL_NONE;
    }
    for(i=0; i<4; i++) {
        if(mb7_Work.effMdlId[i] >= 0) {
            MBEffKill(mb7_Work.effMdlId[i]);
        }
        mb7_Work.effMdlId[i] = HU3D_MODELID_NONE;
    }
}

void MB7_MainObjUpdate(OMOBJ *obj)
{
    MBCAMERA *cameraP;
    if(MBKillCheck()) {
        if(mb7_MainObj) {
            omDelObjEx(mbObjMan, mb7_MainObj);
        }
        return;
    }
    cameraP = MBCameraGet();
}

void MB7_LightSet(void)
{
    Hu3DShadowCreate(45, 1000, 250000);
    Hu3DShadowTPLvlSet(0.3f);
    Hu3DBGColorSet(0, 0, 0);
    Hu3DModelLightInfoSet(MBModelIdGet(mb7_MainMdlId), 1);
    MBPreTurnHookSet(MB7Ev_RedResetHook);
}

void MB7_LightReset(void)
{

}

int MB7Ev_MasuHatena(int playerNo)
{
    u32 flag = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr)->flag;
    if(flag & MB7EV_MASU_KOOPAWALK) {
        MB7Ev_KoopaWalk(playerNo);
        return 0;
    }
    if(flag & (MB7EV_MASU_DOKAN_L|MB7EV_MASU_DOKAN_R)) {
        MB7Ev_Dokan(playerNo);
        return 0;
    }
    if(flag & (MB7EV_MASU_DOKANIN_L|MB7EV_MASU_DOKANIN_R)) {
        MB7Ev_DokanIn(playerNo);
        return 0;
    }
    if(flag & MB7EV_MASU_KOOPACUBE) {
        MB7Ev_KoopaCube(playerNo);
        return 0;
    }
    if(flag & MB7EV_MASU_HOU) {
        MB7Ev_Hou(playerNo);
    }
}

void MB7_MasuStub(void)
{

}

int MB7Ev_MasuWalkPre(int playerNo)
{

}

int MB7Ev_MasuWalkPost(int playerNo)
{
    int flag = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr)->flag & MASU_FLAG_MAP;
    return FALSE;
}

int MB7_MasuPathCheck(s16 id, u32 flag, s16 *linkTbl, BOOL endF)
{
    int num = 0;
    if(flag & (MB7EV_MASU_DOKANIN_L|MB7EV_MASU_DOKANIN_R)) {
        int masuNum = MBMasuNumGet(MASU_LAYER_DEFAULT);
        int i;
        for(i=1; i<=masuNum; i++) {
            if(MBMasuGet(MASU_LAYER_DEFAULT, i)->flag & (MB7EV_MASU_DOKAN_L|MB7EV_MASU_DOKAN_R)) {
                linkTbl[num++] = i;
            }
        }
    }
    if(num <= 0) {
        num = -1;
    }
    return num;
}

void MB7Ev_KoopaWalk(int playerNo)
{
    MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr);
    int flag = masuP->flag & MASU_FLAG_MAP;
    float zoom = MBCameraZoomGet();
    int side;
    int i;
    int seNo;
    side = 0;
    if(masuP->pos.x < 0) {
        side = 1;
    }
    MB7Ev_KoopaInit();
    MBPlayerMotIdleSet(playerNo);
    MBMotionTimeSet(mb7_Work.objMdlId[1], 0);
    MBMotionSpeedSet(mb7_Work.objMdlId[1], 1);
    seNo = MSM_SENO_NONE;
    for(i=0; i<130; i++) {
        if(i == 0) {
            seNo = HuAudFXEmiterPlay(MSM_SE_BD7_01, &mb7ev_DoorPosTbl[side]);
        } else if(i == 120) {
            HuAudFXStop(seNo);
            HuAudFXEmiterPlay(MSM_SE_BD7_02, &mb7ev_DoorPosTbl[side]);
        }
        HuPrcVSleep();
    }
    MBMotionSpeedSet(mb7_Work.objMdlId[1], 0);
    MB7Ev_KoopaCreate();
    MB7Ev_KoopaMotionCreate(1);
    MB7Ev_KoopaMotionCreate(3);
    MB7Ev_KoopaMotionCreate(6);
    MB7Ev_KoopaMotionCreate(7);
    MB7Ev_KoopaDataClose();
    mb7_Work.koopa.effMdlId = MBEffCreate(mb7_Work.effAnim[1], 128);
    MBEffHookSet(mb7_Work.koopa.effMdlId, MB7_EffDustHook);
    Hu3DModelLayerSet(mb7_Work.koopa.effMdlId, 2);
    mb7_Work.koopa.prevMasuId = -1;
    mb7_Work.koopa.masuId = GWPlayer[playerNo].space_curr;
    MB7Ev_KoopaWalkUpdate();
    memset(&mb7_Work.player[0], 0, sizeof(mb7_Work.player));
    MB7Ev_KoopaWalkPlayerUpdate();
    MBAudFXPlay(MSM_SE_GUIDE_12);
    MBWinCreate(MBWIN_TYPE_TALKEVENT, W07_MESS(0), HUWIN_SPEAKER_KOOPA);
    MBTopWinWait();
    MBTopWinKill();
    MBCameraPosViewSet(NULL, NULL, NULL, 2800, -1, 30);
    while(mb7_Work.koopa.mode < 11) {
        MB7Ev_KoopaWalkUpdate();
        MB7Ev_KoopaWalkPlayerUpdate();
        HuPrcVSleep();
    }
    MBWinCreate(MBWIN_TYPE_TALKEVENT, W07_MESS(1), HUWIN_SPEAKER_KOOPA);
    MBTopWinWait();
    MBTopWinKill();
    MBCameraFocusSet(MB_MODEL_NONE);
    while(mb7_Work.koopa.mode != -1) {
        MB7Ev_KoopaWalkUpdate();
        MB7Ev_KoopaWalkPlayerUpdate();
        HuPrcVSleep();
    }
    MBMotionSpeedSet(mb7_Work.objMdlId[1], 1);
    MBMotionTimeSet(mb7_Work.objMdlId[1], 240);
    for(i=0; i<130; i++) {
        if(i == 0) {
            seNo = HuAudFXEmiterPlay(MSM_SE_BD7_01, &mb7ev_DoorPosTbl[1-side]);
        } else if(i == 120) {
            HuAudFXStop(seNo);
            HuAudFXEmiterPlay(MSM_SE_BD7_02, &mb7ev_DoorPosTbl[1-side]);
        }
        MB7Ev_KoopaWalkPlayerUpdate();
        HuPrcVSleep();
    }
    MBMotionTimeSet(mb7_Work.objMdlId[1], 0);
    MBMotionSpeedSet(mb7_Work.objMdlId[1], 0);
    MBEffKill(mb7_Work.koopa.effMdlId);
    mb7_Work.koopa.effMdlId = HU3D_MODELID_NONE;
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for(i=0; i<4; i++) {
        mb7_Work.player[i].mode = -1;
    }
    MB7Ev_KoopaWalkPlayerUpdate();
    MB7Ev_KoopaClose();
    MBCameraFocusPlayerSet(playerNo);
    MBCameraSkipSet(FALSE);
    MBCameraZoomSet(zoom);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for(i=0; i<30.0f; i++) {
        HuPrcVSleep();
    }
}

void MB7Ev_KoopaWalkUpdate(void)
{
    MB7_KOOPA *koopaP = &mb7_Work.koopa;
    MASU *masuP = NULL;
    MASU *prevMasuP = NULL;
    int mdlId;
    BOOL arriveF;
    BOOL redF;
    int i;
    float t;
    if(koopaP->prevMasuId > 0) {
        prevMasuP = MBMasuGet(MASU_LAYER_DEFAULT, koopaP->prevMasuId);
    }
    if(koopaP->masuId > 0) {
        masuP = MBMasuGet(MASU_LAYER_DEFAULT, koopaP->masuId);
    }
    mdlId = koopaP->mdlId[0];
    MB7Ev_KoopaWalkFxPlay();
    if(koopaP->turnF) {
        if(koopaP->step == 0) {
            float diff;
            koopaP->rotTarget = HuAtan(masuP->pos.x-koopaP->pos.x, masuP->pos.z-koopaP->pos.z);
            diff = fabs(MB7_AngleDiff(koopaP->rot.y, koopaP->rotTarget));
            if(diff > 20) {
                koopaP->maxTime = 1.0f/(diff*(1.0f/3.0f));
                koopaP->time = 0;
                MB7Ev_KoopaMotionShiftSet(1, TRUE);
                MBMotionSpeedSet(mdlId, 2);
                koopaP->step++;
            }
        }
        if(koopaP->step > 0) {
            koopaP->time++;
            t = koopaP->time*koopaP->maxTime;
            if(t > 1) {
                t = 1;
            }
            MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f*t);
            if(fabs(MB7_AngleDiff(koopaP->rot.y, koopaP->rotTarget)) < 5) {
                koopaP->turnF = FALSE;
                koopaP->step = 0;
            }
            MBModelPosSetV(koopaP->mdlId[0], &koopaP->pos);
            MBModelRotSetV(koopaP->mdlId[0], &koopaP->rot);
            return;
        }
    }
    arriveF = FALSE;
    redF = FALSE;
    switch(koopaP->mode) {
        case 0:
            i = 0;
            if(masuP->pos.x < 0) {
                i = 1;
            }
            mb7_SaveWorkP[i] = 2;
            koopaP->pos = mb7ev_KoopaWalkStartPosTbl[i];
            koopaP->mode = 1;
            break;
            
        case 1:
            if(koopaP->step == 0) {
                MBModelDispSet(mdlId, TRUE);
                MB7Ev_KoopaMotionShiftSet(1, TRUE);
                MBMotionSpeedSet(mdlId, 2);
                VECSubtract(&masuP->pos, &koopaP->pos, &koopaP->vel);
                koopaP->rot.y = koopaP->rotTarget = HuAtan(koopaP->vel.x, koopaP->vel.z);
                koopaP->maxTime = VECMag(&koopaP->vel)*0.12f;
                VECScale(&koopaP->vel, &koopaP->vel, 1.0f/koopaP->maxTime);
                koopaP->time = 0;
                koopaP->step++;
            } else {
                koopaP->time++;
                MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f);
                VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
                if(koopaP->time >= koopaP->maxTime*0.68f) {
                    koopaP->jumpNextF = TRUE;
                    koopaP->mode = 2;
                    koopaP->step = 0;
                }
            }
            break;
            
        case 2:
            if(koopaP->step == 0) {
                MB7Ev_KoopaMotionShiftSet(1, TRUE);
                MBMotionSpeedSet(mdlId, 2);
                VECSubtract(&masuP->pos, &koopaP->pos, &koopaP->vel);
                koopaP->rotTarget = HuAtan(koopaP->vel.x, koopaP->vel.z);
                koopaP->maxTime = VECMag(&koopaP->vel)*0.15f;
                VECScale(&koopaP->vel, &koopaP->vel, 1.0f/koopaP->maxTime);
                koopaP->time = 0;
                koopaP->step++;
            } else {
                koopaP->time++;
                t = koopaP->time*(1.0f/15.0f);
                if(t > 1) {
                    t = 1;
                }
                MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f*t);
                VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
                if(koopaP->maxTime-koopaP->time < 15) {
                    redF = TRUE;
                }
                if(koopaP->time >= koopaP->maxTime) {
                    arriveF = TRUE;
                }
            }
            break;
            
        case 3:
            if(koopaP->step == 0) {
                MB7Ev_KoopaMotionShiftSet(6, FALSE);
                koopaP->stompF = FALSE;
                koopaP->time = 0;
                koopaP->step++;
            } else if(koopaP->step == 1) {
                koopaP->time++;
                if(koopaP->time >= 25) {
                    VECSubtract(&masuP->pos, &koopaP->pos, &koopaP->vel);
                    koopaP->rotTarget = HuAtan(koopaP->vel.x, koopaP->vel.z);
                    koopaP->vel.x = koopaP->vel.x/1.0f;
                    koopaP->vel.z = koopaP->vel.z/1.0f;
                    koopaP->vel.y = (koopaP->vel.y/1.0f)-(0.5f*1.0f*-4900.0f);
                    VECScale(&koopaP->vel, &koopaP->vel, 1.0f/60.0f);
                    koopaP->maxTime = 60.0f*1.0f;
                    koopaP->gravity = (1.0f/60.0f)*((1.0f/60.0f)*-4900.0f);
                    koopaP->time = 0;
                    koopaP->step++;
                }
            } else if(koopaP->step == 2) {
                koopaP->time++;
                MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f);
                koopaP->vel.y += koopaP->gravity;
                VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
                if(koopaP->time > 3) {
                    MBMotionSpeedSet(mdlId, MBMotionSpeedGet(mdlId)*0.95f);
                }
                if(MBMotionTimeGet(mdlId) > 40) {
                    MBMotionSpeedSet(mdlId, 0);
                    koopaP->step++;
                }
            } else if(koopaP->step == 3) {
                koopaP->time++;
                MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f);
                koopaP->vel.y += koopaP->gravity;
                VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
                if(koopaP->maxTime-koopaP->time < 10) {
                    MBMotionSpeedSet(mdlId, 1);
                    koopaP->stompF = TRUE;
                }
                if(koopaP->vel.y < 0) {
                    if(koopaP->pos.y-masuP->pos.y < 200) {
                        koopaP->stompF = TRUE;
                    }
                    if(koopaP->pos.y <= masuP->pos.y) {
                        koopaP->pos.y = masuP->pos.y;
                        koopaP->step++;
                        MBCameraQuakeSet(12, 50);
                        MBAudFXPlay(MSM_SE_BOARD_115);
                        MB7Ev_KoopaWalkDustCreate(0);
                        redF = TRUE;
                    }
                }
            } else if(koopaP->step == 4) {
                MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f);
                if(MBMotionEndCheck(mdlId)) {
                    koopaP->stompF = FALSE;
                    arriveF = TRUE;
                }
            }
            break;
            
        case 4:
            if(koopaP->step == 0) {
                MB7Ev_KoopaMotionShiftSet(7, FALSE);
                koopaP->time = 0;
                koopaP->step++;
            } else if(koopaP->step == 1) {
                koopaP->time++;
                if(koopaP->time >= 10) {
                    VECSubtract(&masuP->pos, &koopaP->pos, &koopaP->vel);
                    koopaP->rotTarget = HuAtan(koopaP->vel.x, koopaP->vel.z);
                    koopaP->vel.x = koopaP->vel.x/(2.0f/3.0f);
                    koopaP->vel.z = koopaP->vel.z/(2.0f/3.0f);
                    koopaP->vel.y = (koopaP->vel.y/(2.0f/3.0f))-(0.5f*(2.0f/3.0f)*-4900.0f);
                    VECScale(&koopaP->vel, &koopaP->vel, 1.0f/60.0f);
                    koopaP->maxTime = 60.0f*(2.0f/3.0f);
                    koopaP->gravity = (1.0f/60.0f)*((1.0f/60.0f)*-4900.0f);
                    koopaP->time = 0;
                    koopaP->step++;
                }
            } else if(koopaP->step == 2) {
                koopaP->time++;
                t = koopaP->time*(1.0f/15.0f);
                if(t > 1) {
                    t = 1;
                }
                MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f*t);
                koopaP->vel.y += koopaP->gravity;
                VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
                if(koopaP->vel.y < 0) {
                    if(koopaP->pos.y <= masuP->pos.y) {
                        koopaP->pos.y = masuP->pos.y;
                        koopaP->step++;
                        MBCameraQuakeSet(12, 30.000002f);
                        MBAudFXPlay(MSM_SE_BOARD_115);
                        MB7Ev_KoopaWalkDustCreate(1);
                        redF = TRUE;
                    }
                }
            } else if(koopaP->step == 3) {
                MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f);
                if(MB7Ev_KoopaMotionCheck()) {
                    arriveF = TRUE;
                }
            }
            break;
            
        case 5:
            if(koopaP->step == 0) {
                MB7Ev_KoopaMotionShiftSet(3, FALSE);
                MBAudFXPlay(MSM_SE_GUIDE_12);
                koopaP->time = 0;
                koopaP->step++;
            } else if(koopaP->step == 1 && !koopaP->coinLoseF && MB7Ev_KoopaMotionCheck()) {
                arriveF = TRUE;
            }
            break;
            
        case 10:
            if(koopaP->step == 0) {
                MB7Ev_KoopaMotionShiftSet(1, TRUE);
                MBMotionSpeedSet(mdlId, 2);
                koopaP->rotTarget = 0;
                koopaP->time = 0;
                koopaP->step++;
            } else if(koopaP->step == 1) {
                koopaP->time++;
                t = koopaP->time*0.1f;
                if(t > 1) {
                    t = 1;
                }
                MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f*t);
                if(fabs(MB7_AngleDiff(koopaP->rot.y, koopaP->rotTarget)) < 5) {
                    MBAudFXPlay(MSM_SE_GUIDE_12);
                    MB7Ev_KoopaMotionShiftSet(3, FALSE);
                    koopaP->step++;
                }
            } else if(koopaP->step == 2 && MB7Ev_KoopaMotionCheck()) {
                MB7Ev_KoopaMotionShiftSet(0, TRUE);
                koopaP->step = 0;
                koopaP->mode++;
            }
            break;
            
        case 11:
            if(koopaP->step == 0) {
                MB7Ev_KoopaMotionShiftSet(1, TRUE);
                MBMotionSpeedSet(mdlId, 2);
                i = 0;
                if(masuP->pos.x < 0) {
                    i = 1;
                }
                VECSubtract(&mb7ev_KoopaWalkStartPosTbl[i], &koopaP->pos, &koopaP->vel);
                koopaP->rotTarget = HuAtan(koopaP->vel.x, koopaP->vel.z);
                koopaP->maxTime = VECMag(&koopaP->vel)*0.12f;
                VECScale(&koopaP->vel, &koopaP->vel, 1.0f/koopaP->maxTime);
                koopaP->time = 0;
                koopaP->step++;
            } else if(koopaP->step == 1) {
                koopaP->time++;
                t = koopaP->time*(1.0f/30.0f);
                if(t > 1) {
                    t = 1;
                }
                MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f*t);
                if(fabs(MB7_AngleDiff(koopaP->rot.y, koopaP->rotTarget)) < 20) {
                    koopaP->step++;
                }
            } else if(koopaP->step == 2) {
                koopaP->time++;
                MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f);
                VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
                if(koopaP->time >= koopaP->maxTime) {
                    koopaP->mode++;
                    koopaP->step = 0;
                }
            }
            break;
            
        case 12:
            koopaP->mode = -1;
            break;
    }
    if(redF && MBMasuTypeGet(MASU_LAYER_DEFAULT, koopaP->masuId) == MASU_TYPE_BLUE) {
        MBMODELID redMdlId;
        MBMasuTypeSet(MASU_LAYER_DEFAULT, koopaP->masuId, MASU_TYPE_RED);
        MB7Ev_MasuRedSet(koopaP->masuId);
        MBAudFXPlay(MSM_SE_BOARD_85);
        redMdlId = mb7_Work.objMdlId[10];
        MBModelPosSetV(redMdlId, &masuP->pos);
        MBModelDispSet(redMdlId, TRUE);
        MBMotionTimeSet(redMdlId, 0);
        MBMotionSpeedSet(redMdlId, 1);
    }
    MBModelPosSetV(koopaP->mdlId[0], &koopaP->pos);
    MBModelRotSetV(koopaP->mdlId[0], &koopaP->rot);
    if(arriveF && masuP != NULL) {
        MASU *startMasuP;
        int num;
        if(koopaP->jumpF) {
            koopaP->mode = 5;
            koopaP->step = 0;
            koopaP->jumpF = FALSE;
            return;
        }
        koopaP->jumpF = koopaP->jumpNextF;
        koopaP->jumpNextF = FALSE;
        if(!koopaP->jumpF) {
            MBCameraFocusMasuSet(-1);
            MBCameraFocusSet(koopaP->mdlId[0]);
        } else {
            MBCameraFocusSet(MB_MODEL_NONE);
            MBCameraFocusMasuSet(koopaP->masuId);
        }
        if(prevMasuP != NULL && (masuP->flag & MB7EV_MASU_KOOPAWALK)) {
            koopaP->mode = 10;
            koopaP->step = 0;
            return;
        }
        koopaP->prevMasuId = koopaP->masuId;
        startMasuP = masuP;
        num = 0;
        do {
            MASU *linkMasuP;
            do {
                linkMasuP = masuP;
                num++;
                for(i=0; i<linkMasuP->linkNum; i++) {
                    koopaP->masuId = linkMasuP->linkTbl[i];
                    masuP = MBMasuGet(MASU_LAYER_DEFAULT, koopaP->masuId);
                    if(masuP->flag & MB7EV_MASU_KOOPAPATH) {
                        break;
                    }
                }
            } while(masuP->flag & MASU_FLAG_CLIMBFROM);
        } while(masuP->flag & MASU_FLAG_CLIMBTO);
        for(i=0; i<4; i++) {
            if(koopaP->masuId == GWPlayer[i].space_curr) {
                num = 2;
                koopaP->jumpNextF = TRUE;
            }
        }
        if(num > 1) {
            koopaP->mode = 3;
            koopaP->turnF = TRUE;
        } else if((startMasuP->flag & MASU_FLAG_JUMPFROM) && (masuP->flag & MASU_FLAG_JUMPTO)) {
            koopaP->mode = 4;
            koopaP->turnF = TRUE;
        } else if((startMasuP->flag & MASU_FLAG_CLIMBFROM) && (masuP->flag & MASU_FLAG_CLIMBTO)) {
            koopaP->mode = 3;
            koopaP->turnF = TRUE;
        } else {
            koopaP->mode = 2;
        }
        koopaP->step = 0;
    }
}

void MB7Ev_KoopaWalkPlayerUpdate(void)
{
    MB7_PLAYER *playerP = &mb7_Work.player[0];
    int i;
    for(i=0; i<4; i++, playerP++) {
        switch(playerP->mode) {
            case 0:
                playerP->masuId = GWPlayer[i].space_curr;
                MBPlayerPosGet(i, &playerP->pos);
                MBPlayerRotGet(i, &playerP->rot);
                playerP->unk04 = -1;
                playerP->mode++;
                break;
                
            case 1:
                if(mb7_Work.koopa.masuId == playerP->masuId && mb7_Work.koopa.stompF) {
                    playerP->step = 0;
                    playerP->mode++;
                }
                break;
                
            case 2:
                if(playerP->step == 0) {
                    omVibrate(i, 12, 4, 2);
                    MBPlayerMotionNoSet(i, MB_PLAYER_MOT_FLATTEN, HU3D_MOTATTR_NONE);
                    playerP->step++;
                } else if(playerP->step == 1 && (MBPlayerMotionTimeGet(i) > 30 || MBPlayerMotionEndCheck(i))) {
                    MBPlayerMotionSpeedSet(i, 0);
                    playerP->mode++;
                    playerP->step = 0;
                }
                break;
                
            case 3:
                if(playerP->step == 0) {
                    HuVecF dir;
                    VECSubtract(&mb7_Work.koopa.pos, &playerP->pos, &dir);
                    dir.y = 0.01f;
                    if(VECMag(&dir) > 150) {
                        MBPlayerMotionSpeedSet(i, 1);
                        HuPrcChildCreate(MB7Ev_KoopaWalkCoinLose, 8205, 16384, 0, mbMainProcess)->user_data = (void *)(intptr_t)(i);
                        playerP->step++;
                    }
                } else if(playerP->step == 1 && MBPlayerMotionEndCheck(i)) {
                    playerP->mode++;
                    MBPlayerMotionNoShiftSet(i, MB_PLAYER_MOT_DIZZY, 0, 8, HU3D_MOTATTR_LOOP);
                }
                break;
                
            case -1:
                MBPlayerMotionNoSet(i, MB_PLAYER_MOT_IDLE, HU3D_MOTATTR_LOOP);
                playerP->motId = -1;
                playerP->rot.y = 0;
                break;
        }
        MBPlayerPosSetV(i, &playerP->pos);
        MBPlayerRotSetV(i, &playerP->rot);
    }
}

void MB7Ev_KoopaWalkCoinLose(void)
{
    HUPROCESS *proc = HuPrcCurrentGet();
    mb7_Work.koopa.coinLoseF = TRUE;
    MBCoinAddDispExec((int)(intptr_t)proc->user_data, -10, TRUE);
    proc->user_data = NULL;
    mb7_Work.koopa.coinLoseF = FALSE;
    HuPrcEnd();
}

void MB7Ev_KoopaWalkDustCreate(int type)
{
    Hu3DModelPosSetV(mb7_Work.koopa.effMdlId, &mb7_Work.koopa.pos);
    ((MBEFFECT *)Hu3DData[mb7_Work.koopa.effMdlId].hookData)->mode = type+1;
}

void MB7_EffDustHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    MBEFFECTDATA *effDataP;
    int i;
    float angle;
    HuVecF dir;
    float colScale;
    if(effP->count == 0) {
        effDataP = effP->data;
        for(i=0; i<effP->num; i++, effDataP++) {
            effDataP->time = 0;
            effDataP->scale = 0;
            effDataP->color.a = 0;
            effDataP->parManId = 0;
        }
        effP->mode = 0;
        effP->count = 1;
        return;
    }
    if(effP->mode) {
        effDataP = effP->data;
        for(i=0; i<effP->num; i++, effDataP++) {
            effDataP->parManId = effP->mode-1;
            effDataP->time = 60.0f*(0.7f+(0.4f*MBEffRandF()));
            angle = 360.0f*MBEffRandF();
            dir.x = HuSin(angle);
            dir.z = HuCos(angle);
            dir.y = 0;
            if(effDataP->parManId == 0) {
                VECScale(&dir, &effDataP->pos, 100.0f*(0.7f*(0.5f+(0.5f*MBEffRandF()))));
                effDataP->pos.y = 20.0f+(20.0f*MBEffRandF());
                VECScale(&dir, &effDataP->vel, (100.0f/60.0f)*(15.0f*(0.7f+(0.3f*MBEffRandF()))));
                effDataP->vel.y = (100.0f/60.0f)*(0.7f*(0.4f+(0.6f*MBEffRandF())));
                effDataP->scale = 30.0f+(20.0f*MBEffRandF());
                effDataP->color.a = 50.0f+(60.0f*MBEffRandF());
            } else if(effDataP->parManId == 1) {
                VECScale(&dir, &effDataP->pos, 100.0f*(0.7f*(0.5f+(0.5f*MBEffRandF()))));
                effDataP->pos.y = 20.0f+(20.0f*MBEffRandF());
                VECScale(&dir, &effDataP->vel, (100.0f/60.0f)*(9.0f*(0.7f+(0.3f*MBEffRandF()))));
                effDataP->vel.y = (100.0f/60.0f)*(1.2f*(0.4f+(0.6f*MBEffRandF())));
                effDataP->scale = 30.0f+(20.0f*MBEffRandF());
                effDataP->color.a = 40.0f+(30.0f*MBEffRandF());
            }
            effDataP->rot.z = 360.0f*MBEffRandF();
            colScale = 0.3f+(0.7f*MBEffRandF());
            effDataP->color.r = mb7ev_DustColTbl[0].x+(mb7ev_DustColTbl[0].x*colScale);
            effDataP->color.g = mb7ev_DustColTbl[0].y+(mb7ev_DustColTbl[0].y*colScale);
            effDataP->color.b = mb7ev_DustColTbl[0].z+(mb7ev_DustColTbl[0].z*colScale);
        }
        effP->mode = 0;
    }
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time) {
            VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
            if(effDataP->parManId == 0) {
                effDataP->vel.x *= 0.84f;
                effDataP->vel.z *= 0.84f;
            } else if(effDataP->parManId == 1) {
                effDataP->vel.x *= 0.88f;
                effDataP->vel.z *= 0.88f;
            }
            effDataP->time--;
            if(effDataP->time <= 0) {
                effDataP->time = 0;
                effDataP->scale = 0;
                effDataP->color.a = 0;
            } else if(effDataP->time < 16 && effDataP->color.a >= 5) {
                effDataP->color.a -= 5;
            }
            if(effDataP->color.a >= 2) {
                effDataP->color.a -= 2;
            }
            effDataP->scale += 3.0f;
        }
    }
}

void MB7Ev_Dokan(int playerNo)
{
    MB7_KOOPA *koopaP = &mb7_Work.koopa;
    MB7_PLAYER *playerP;
    s16 masuId = GWPlayer[playerNo].space_curr;
    u16 flag = MBMasuGet(MASU_LAYER_DEFAULT, masuId)->flag;
    HuVecF guruPos;
    HuVecF viewPos;
    u32 dstFlag;
    int dstMasuId;
    int i;
    MBPlayerMotIdleSet(playerNo);
    MB7Ev_KoopaInit();
    dstFlag = MB7EV_MASU_DOKANIN_L;
    if(flag & MB7EV_MASU_DOKAN_R) {
        dstFlag = MB7EV_MASU_DOKANIN_R;
    }
    dstMasuId = MBMasuFlagFind(MASU_LAYER_DEFAULT, dstFlag, dstFlag);
    Hu3DModelObjPosGet(MBModelIdGet(mb7_MainMdlId), "kupa_dream_all-guru_pos", &guruPos);
    memset(&mb7_Work.player[0], 0, sizeof(mb7_Work.player));
    playerP = &mb7_Work.player[0];
    MBPlayerPosGet(playerNo, &playerP->pos);
    MBPlayerRotGet(playerNo, &playerP->rot);
    playerP->motId = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_434);
    MBCameraFocusPlayerSet(-1);
    MB7Ev_DokanSet(playerNo, masuId, TRUE);
    MBPlayerMotionNoShiftSet(playerNo, playerP->motId, 0, 8, HU3D_MOTATTR_NONE);
    MB7Ev_DokanPlayerSet(playerNo, masuId, FALSE);
    MBPlayerMotionKill(playerNo, playerP->motId);
    MB7Ev_DokanSet(playerNo, masuId, FALSE);
    MB7Ev_KoopaCreate();
    MB7Ev_KoopaMotionCreate(3);
    MB7Ev_KoopaMotionCreate(2);
    MB7Ev_KoopaDataClose();
    koopaP->effMdlId = MBEffCreate(mb7_Work.effAnim[1], 128);
    MBEffHookSet(koopaP->effMdlId, MB7_EffDustHook);
    Hu3DModelLayerSet(koopaP->effMdlId, 2);
    MBMasuGet(MASU_LAYER_DEFAULT, dstMasuId);
    GWPlayer[playerNo].space_curr = dstMasuId;
    MBPlayerPosFixPlayer(playerNo, dstMasuId, TRUE);
    MBPlayerPosReset(playerNo);
    playerP->rot.y = 0;
    MBPlayerPosGet(playerNo, &playerP->pos);
    MBPlayerRotSetV(playerNo, &playerP->rot);
    MBPlayerMotIdleSet(playerNo);
    MBCameraFocusMasuSet(dstMasuId);
    MB7Ev_DokanSet(playerNo, dstMasuId, TRUE);
    MB7Ev_DokanPlayerSet(playerNo, dstMasuId, TRUE);
    MB7Ev_DokanSet(playerNo, dstMasuId, FALSE);
    koopaP->pos = guruPos;
    koopaP->rot.y = HuAtan(playerP->pos.x-koopaP->pos.x, playerP->pos.z-koopaP->pos.z);
    MBModelPosSetV(koopaP->mdlId[0], &koopaP->pos);
    MBModelRotSetV(koopaP->mdlId[0], &koopaP->rot);
    MBModelDispSet(koopaP->mdlId[0], TRUE);
    MB7Ev_KoopaMotionNoSet(2, FALSE);
    MBMotionTimeSet(koopaP->mdlId[0], 100);
    koopaP->pos.y += 1000;
    koopaP->vel.y = 0;
    while(guruPos.y < koopaP->pos.y) {
        koopaP->vel.y += -0.5444445f;
        VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
        if(guruPos.y > koopaP->pos.y) {
            koopaP->pos.y = guruPos.y;
        }
        MBModelPosSetV(koopaP->mdlId[0], &koopaP->pos);
        HuPrcVSleep();
    }
    Hu3DModelPosSetV(koopaP->effMdlId, &koopaP->pos);
    ((MBEFFECT *)Hu3DData[koopaP->effMdlId].hookData)->mode = 1;
    MBPlayerMotionNoSet(playerNo, MB_PLAYER_MOT_SHOCK, HU3D_MOTATTR_NONE);
    playerP->rotTarget = HuAtan(koopaP->pos.x-playerP->pos.x, koopaP->pos.z-playerP->pos.z);
    MBCameraQuakeSet(18, 200);
    MBAudFXPlay(MSM_SE_BOARD_115);
    while(!MBMotionEndCheck(koopaP->mdlId[0])) {
        MBAngleMoveTo(&playerP->rot.y, playerP->rotTarget, 0.15f);
        MBPlayerRotSetV(playerNo, &playerP->rot);
        HuPrcVSleep();
    }
    MBPlayerMotIdleSet(playerNo);
    MBCameraFocusMasuSet(-1);
    VECSubtract(&koopaP->pos, &playerP->pos, &viewPos);
    VECScale(&viewPos, &viewPos, 0.5f);
    VECAdd(&playerP->pos, &viewPos, &viewPos);
    viewPos.y += 100;
    MBCameraPosViewSet(&viewPos, NULL, NULL, 2500, -1, 60);
    MB7Ev_KoopaMotionShiftSet(3, FALSE);
    while(!MBMotionEndCheck(koopaP->mdlId[0])) {
        HuPrcVSleep();
    }
    MB7Ev_KoopaMotionShiftSet(0, TRUE);
    MBAudFXPlay(MSM_SE_GUIDE_12);
    MBWinCreate(MBWIN_TYPE_TALKEVENT, W07_MESS(2), HUWIN_SPEAKER_KOOPA);
    MBTopWinWait();
    MBTopWinKill();
    MB7Ev_KoopaMotionShiftSet(2, FALSE);
    koopaP->vel.y = 16.666666f;
    for(i=0; i<100; i++) {
        if(i == 65) {
            MBCameraQuakeSet(18, 50);
            Hu3DModelPosSetV(koopaP->effMdlId, &koopaP->pos);
            ((MBEFFECT *)Hu3DData[koopaP->effMdlId].hookData)->mode = 2;
            MBAudFXPlay(MSM_SE_GUIDE_15);
        }
        if(i > 70) {
            koopaP->vel.y += -0.27222225f;
            VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
            MBModelPosSetV(koopaP->mdlId[0], &koopaP->pos);
        }
        HuPrcVSleep();
    }
    MBMotionSpeedSet(koopaP->mdlId[0], 0);
    MBEffKill(koopaP->effMdlId);
    koopaP->effMdlId = HU3D_MODELID_NONE;
    MB7Ev_KoopaClose();
}

void MB7Ev_DokanSet(int playerNo, s16 masuId, BOOL upF)
{
    MB7_PLAYER *playerP = &mb7_Work.player[0];
    MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    int mdlId = mb7_Work.objMdlId[8];
    HuVecF pos;
    float maxTime;
    float t;
    float speed;
    float scale;
    int i;
    MBModelDispSet(mdlId, TRUE);
    pos = masuP->pos;
    if(upF) {
        pos.y -= 100;
    }
    maxTime = 30;
    if(upF) {
        maxTime = 45;
    }
    if(upF) {
        MBAudFXPlay(MSM_SE_BD7_03);
    }
    for(i=0; i<maxTime; i++) {
        t = (0.4f*i)/maxTime;
        speed = 100/maxTime;
        if(upF) {
            pos.y += speed;
            scale = t+0.8f;
        } else {
            pos.y -= speed;
            scale = 1.2f-t;
        }
        MBModelPosSetV(mdlId, &pos);
        MBModelScaleSet(mdlId, scale, 1, scale);
        playerP->pos.y = pos.y+100;
        MBPlayerPosSetV(playerNo, &playerP->pos);
        HuPrcVSleep();
    }
    if(!upF) {
        MBModelDispSet(mdlId, FALSE);
        playerP->pos = masuP->pos;
        MBPlayerPosSetV(playerNo, &playerP->pos);
    }
}

void MB7Ev_DokanPlayerSet(int playerNo, s16 masuId, BOOL outF)
{
    MB7_PLAYER *playerP = &mb7_Work.player[0];
    float baseY = MBMasuGet(MASU_LAYER_DEFAULT, masuId)->pos.y;
    float topY = playerP->pos.y;
    float maxTime;
    float t;
    float scale;
    int i;
    maxTime = 45;
    if(outF) {
        MBModelDispSet(MBPlayerModelGet(playerNo), TRUE);
        maxTime = 30;
    } else {
        MBAudFXPlay(MSM_SE_BD7_04);
    }
    for(i=0; i<=maxTime; i++) {
        t = i*(1.0f/maxTime);
        if(!outF) {
            t = 1.0f-t;
        }
        scale = t*t;
        playerP->pos.y = baseY+(t*(topY-baseY));
        MBPlayerPosSetV(playerNo, &playerP->pos);
        MBPlayerScaleSet(playerNo, scale, scale, scale);
        HuPrcVSleep();
    }
    if(!outF) {
        MBModelDispSet(MBPlayerModelGet(playerNo), FALSE);
    }
}

void MB7Ev_DokanIn(int playerNo)
{
    MB7_KOOPA *koopaP = &mb7_Work.koopa;
    MB7_PLAYER *playerP;
    s16 masuId = GWPlayer[playerNo].space_curr;
    u32 masuFlag = MBMasuGet(MASU_LAYER_DEFAULT, masuId)->flag;
    int flag = masuFlag & MASU_FLAG_MAP;
    HuVecF guruPos;
    HuVecF viewPos;
    u32 dstFlag;
    int dstMasuId;
    int i;
    float t;
    float scale;
    float baseY;
    float topY;
    MASU *masuP;
    void *hookData;
    MBPlayerMotIdleSet(playerNo);
    MB7Ev_KoopaInit();
    dstFlag = MB7EV_MASU_DOKAN_L;
    if((u16)masuFlag & MB7EV_MASU_DOKANIN_R) {
        dstFlag = MB7EV_MASU_DOKAN_R;
    }
    dstMasuId = MBMasuFlagFind(MASU_LAYER_DEFAULT, dstFlag, dstFlag);
    MB7Ev_KoopaCreate();
    MB7Ev_KoopaMotionCreate(5);
    MB7Ev_KoopaMotionCreate(2);
    MB7Ev_KoopaDataClose();
    koopaP->effMdlId = MBEffCreate(mb7_Work.effAnim[1], 128);
    MBEffHookSet(koopaP->effMdlId, MB7_EffDustHook);
    Hu3DModelLayerSet(koopaP->effMdlId, 2);
    Hu3DModelObjPosGet(MBModelIdGet(mb7_MainMdlId), "kupa_dream_all-guru_pos", &guruPos);
    memset(&mb7_Work.player[0], 0, sizeof(mb7_Work.player));
    playerP = &mb7_Work.player[0];
    MBPlayerPosGet(playerNo, &playerP->pos);
    MBPlayerRotGet(playerNo, &playerP->rot);
    playerP->motId = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_434);
    koopaP->pos = guruPos;
    koopaP->rot.y = HuAtan(playerP->pos.x-koopaP->pos.x, playerP->pos.z-koopaP->pos.z);
    MBModelPosSetV(koopaP->mdlId[0], &koopaP->pos);
    MBModelRotSetV(koopaP->mdlId[0], &koopaP->rot);
    MBModelDispSet(koopaP->mdlId[0], TRUE);
    MB7Ev_KoopaMotionNoSet(2, FALSE);
    MBMotionTimeSet(koopaP->mdlId[0], 100);
    koopaP->pos.y += 1000;
    koopaP->vel.y = 0;
    while(guruPos.y < koopaP->pos.y) {
        koopaP->vel.y += -0.5444445f;
        VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
        if(guruPos.y > koopaP->pos.y) {
            koopaP->pos.y = guruPos.y;
        }
        MBModelPosSetV(koopaP->mdlId[0], &koopaP->pos);
        HuPrcVSleep();
    }
    Hu3DModelPosSetV(koopaP->effMdlId, &koopaP->pos);
    ((MBEFFECT *)Hu3DData[koopaP->effMdlId].hookData)->mode = 1;
    MBPlayerMotionNoSet(playerNo, MB_PLAYER_MOT_SHOCK, HU3D_MOTATTR_NONE);
    playerP->rotTarget = HuAtan(koopaP->pos.x-playerP->pos.x, koopaP->pos.z-playerP->pos.z);
    MBCameraQuakeSet(18, 200);
    MBAudFXPlay(MSM_SE_BOARD_115);
    while(!MBMotionEndCheck(koopaP->mdlId[0])) {
        MBAngleMoveTo(&playerP->rot.y, playerP->rotTarget, 0.15f);
        MBPlayerRotSetV(playerNo, &playerP->rot);
        HuPrcVSleep();
    }
    MBPlayerMotIdleSet(playerNo);
    MBCameraFocusPlayerSet(-1);
    VECSubtract(&koopaP->pos, &playerP->pos, &viewPos);
    VECScale(&viewPos, &viewPos, 0.5f);
    VECAdd(&playerP->pos, &viewPos, &viewPos);
    viewPos.y += 100;
    MBCameraPosViewSet(&viewPos, NULL, NULL, 2500, -1, 30);
    MB7Ev_KoopaMotionNoSet(5, FALSE);
    while(!MBMotionEndCheck(koopaP->mdlId[0])) {
        HuPrcVSleep();
    }
    MB7Ev_KoopaMotionShiftSet(0, TRUE);
    MBAudFXPlay(MSM_SE_GUIDE_13);
    MBWinCreate(MBWIN_TYPE_TALKEVENT, W07_MESS(3), HUWIN_SPEAKER_KOOPA);
    MBTopWinWait();
    MBTopWinKill();
    MB7Ev_KoopaMotionShiftSet(2, FALSE);
    koopaP->vel.y = 16.666666f;
    for(i=0; i<100; i++) {
        if(i == 65) {
            MBCameraQuakeSet(18, 50);
            Hu3DModelPosSetV(koopaP->effMdlId, &koopaP->pos);
            hookData = Hu3DData[koopaP->effMdlId].hookData;
            ((MBEFFECT *)hookData)->mode = 2;
            MBAudFXPlay(MSM_SE_GUIDE_15);
        }
        if(i > 70) {
            koopaP->vel.y += -0.27222225f;
            VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
            MBModelPosSetV(koopaP->mdlId[0], &koopaP->pos);
        }
        HuPrcVSleep();
    }
    MBMotionSpeedSet(koopaP->mdlId[0], 0);
    MBCameraFocusPlayerSet(-1);
    MB7Ev_DokanSet(playerNo, masuId, TRUE);
    MBPlayerMotionNoShiftSet(playerNo, playerP->motId, 0, 8, HU3D_MOTATTR_NONE);
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    baseY = masuP->pos.y;
    topY = playerP->pos.y;
    MBAudFXPlay(MSM_SE_BD7_04);
    for(i=0; i<=45.0f; i++) {
        t = 1.0f-(i*(1.0f/45.0f));
        scale = t*t;
        playerP->pos.y = baseY+(t*(topY-baseY));
        MBPlayerPosSetV(playerNo, &playerP->pos);
        MBPlayerScaleSet(playerNo, scale, scale, scale);
        HuPrcVSleep();
    }
    MBModelDispSet(MBPlayerModelGet(playerNo), FALSE);
    MBPlayerMotionKill(playerNo, playerP->motId);
    MB7Ev_DokanSet(playerNo, masuId, FALSE);
    MBMasuGet(MASU_LAYER_DEFAULT, dstMasuId);
    GWPlayer[playerNo].space_curr = dstMasuId;
    MBPlayerPosFixPlayer(playerNo, dstMasuId, TRUE);
    MBPlayerPosReset(playerNo);
    playerP->rot.y = 0;
    MBPlayerPosGet(playerNo, &playerP->pos);
    MBPlayerRotSetV(playerNo, &playerP->rot);
    MBPlayerMotIdleSet(playerNo);
    MBCameraFocusMasuSet(dstMasuId);
    MB7Ev_DokanSet(playerNo, dstMasuId, TRUE);
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, dstMasuId);
    baseY = masuP->pos.y;
    topY = playerP->pos.y;
    MBModelDispSet(MBPlayerModelGet(playerNo), TRUE);
    for(i=0; i<=30.0f; i++) {
        t = i*(1.0f/30.0f);
        scale = t*t;
        playerP->pos.y = baseY+(t*(topY-baseY));
        MBPlayerPosSetV(playerNo, &playerP->pos);
        MBPlayerScaleSet(playerNo, scale, scale, scale);
        HuPrcVSleep();
    }
    MB7Ev_DokanSet(playerNo, dstMasuId, FALSE);
    MBEffKill(koopaP->effMdlId);
    koopaP->effMdlId = HU3D_MODELID_NONE;
    MB7Ev_KoopaClose();
}

void MB7Ev_KoopaCube(int playerNo)
{
    HuVecF camRot;
    HuVecF viewPos;
    HuVecF cubePos;
    HuVecF cubeVel;
    int seNo;
    MBMODELID cubeMdlId;
    MB7_KOOPA *koopaP = &mb7_Work.koopa;
    MB7_PLAYER *playerP;
    s16 masuId = GWPlayer[playerNo].space_curr;
    MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr);
    MASU *linkMasuP;
    int asibaMasuId;
    int side;
    int choice;
    int i;
    int j;
    int mdlId;
    HU3DMODELID dustMdlId;
    float t;
    asibaMasuId = -1;
    for(i=0; i<masuP->linkNum; i++) {
        linkMasuP = MBMasuGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]);
        if(linkMasuP->flag & MB7EV_MASU_ASIBA) {
            asibaMasuId = masuP->linkTbl[i];
            break;
        }
    }
    if(asibaMasuId < 0) {
        return;
    }
    side = 0;
    if(linkMasuP->pos.x >= 0) {
        side = 1;
    }
    MB7Ev_KoopaInit();
    memset(&mb7_Work.player[0], 0, sizeof(mb7_Work.player));
    playerP = &mb7_Work.player[0];
    MBPlayerPosGet(playerNo, &playerP->pos);
    MBPlayerRotGet(playerNo, &playerP->rot);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_WALK, 0, 8, HU3D_MOTATTR_LOOP);
    playerP->rotTarget = HuAtan(linkMasuP->pos.x-playerP->pos.x, linkMasuP->pos.z-playerP->pos.z);
    for(i=0; i<30.0f; i++) {
        MBAngleMoveTo(&playerP->rot.y, playerP->rotTarget, 0.15f);
        MBPlayerRotSetV(playerNo, &playerP->rot);
        HuPrcVSleep();
    }
    MB7Ev_KoopaCreate();
    MB7Ev_KoopaMotionCreate(3);
    MB7Ev_KoopaDataClose();
    VECSubtract(&linkMasuP->pos, &playerP->pos, &playerP->vel);
    playerP->maxTime = VECMag(&playerP->vel)*0.060000002f;
    VECScale(&playerP->vel, &playerP->vel, 1.0f/playerP->maxTime);
    playerP->rot.y = playerP->rotTarget;
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_RUN, 0, 8, HU3D_MOTATTR_LOOP);
    MBPlayerPosFixPlayer(playerNo, asibaMasuId, FALSE);
    for(i=0; i<playerP->maxTime; i++) {
        VECAdd(&playerP->pos, &playerP->vel, &playerP->pos);
        MBPlayerPosSetV(playerNo, &playerP->pos);
        MBPlayerRotSetV(playerNo, &playerP->rot);
        HuPrcVSleep();
    }
    MBPlayerMotIdleSet(playerNo);
    mdlId = mb7_Work.objMdlId[7];
    MBMotionSpeedSet(mdlId, 1);
    MBModelAttrSet(mdlId, HU3D_MOTATTR_LOOP);
    MBModelDispSet(mdlId, TRUE);
    MBModelHookSet(mdlId, "hikou_pos", koopaP->mdlId[0]);
    koopaP->pos = mb7ev_KoopaAsibaPosTbl[side];
    koopaP->pos.y += 500;
    koopaP->maxTime = 120;
    koopaP->vel.y = -1000/koopaP->maxTime;
    koopaP->rot.y = koopaP->rotTarget = 180+playerP->rotTarget;
    MBModelDispSet(koopaP->mdlId[0], TRUE);
    MBCameraFocusPlayerSet(-1);
    VECSubtract(&mb7ev_KoopaAsibaPosTbl[side], &playerP->pos, &viewPos);
    VECScale(&viewPos, &viewPos, 0.75f);
    VECAdd(&playerP->pos, &viewPos, &viewPos);
    viewPos.y -= 350;
    MBCameraPosViewSet(&viewPos, NULL, NULL, 3000, -1, 120);
    MBCameraRotGet(&camRot);
    for(i=0; i<koopaP->maxTime; i++) {
        if(i > 0.7f*koopaP->maxTime) {
            koopaP->vel.y *= 0.9f;
        }
        MB7Ev_KoopaAsibaUpdate();
        HuPrcVSleep();
    }
    koopaP->vel.y = 0;
    MB7Ev_KoopaMotionShiftSet(3, FALSE);
    MBAudFXPlay(MSM_SE_GUIDE_12);
    MBWinCreate(MBWIN_TYPE_TALKEVENT, W07_MESS(4), HUWIN_SPEAKER_KOOPA);
    MBTopWinWait();
    MBTopWinKill();
    while(!MBMotionEndCheck(koopaP->mdlId[0])) {
        HuPrcVSleep();
    }
    MB7Ev_KoopaMotionShiftSet(0, TRUE);
    HuPrcVSleep();
    HuPrcVSleep();
    for(i=0; i<2; i++) {
        cubeMdlId = mb7_Work.objMdlId[i+4];
        MBModelDispSet(cubeMdlId, TRUE);
        MBModelPosSetV(cubeMdlId, &mb7ev_KoopaCubePosTbl[side][i]);
        MBModelRotSet(cubeMdlId, 0, playerP->rotTarget, 0);
    }
    MBAudFXPlay(MSM_SE_BD7_11);
    for(i=0; i<=16; i++) {
        t = HuSin(90.0f*(i*(1.0f/16.0f)));
        for(j=0; j<2; j++) {
            MBModelScaleSet(mb7_Work.objMdlId[j+4], t, t, t);
        }
        HuPrcVSleep();
    }
    MBWinCreateChoice(MBWIN_TYPE_TALKEVENT, W07_MESS(5), HUWIN_SPEAKER_KOOPA, 0);
    if(GWPlayer[playerNo].com) {
        if(MBEffSRandF() >= 0) {
            MBComChoiceSetUp();
        } else {
            MBComChoiceSetDown();
        }
    }
    MBTopWinWait();
    choice = MBWinLastChoiceGet() & 1;
    MBTopWinKill();
    cubePos = playerP->pos;
    cubePos.y += 275;
    VECSubtract(&cubePos, &mb7ev_KoopaCubePosTbl[side][choice], &cubeVel);
    VECScale(&cubeVel, &cubeVel, 1.0f/30.0f);
    cubePos = mb7ev_KoopaCubePosTbl[side][choice];
    MBModelDispSet(mb7_Work.objMdlId[5-choice], FALSE);
    dustMdlId = MB7Ev_KoopaCubeDustCreate(&mb7ev_KoopaCubePosTbl[side][1-choice], 1-choice);
    MBAudFXPlay(MSM_SE_BD7_12);
    for(i=0; i<30.0f; i++) {
        VECAdd(&cubePos, &cubeVel, &cubePos);
        MBModelPosSetV(mb7_Work.objMdlId[choice+4], &cubePos);
        HuPrcVSleep();
    }
    MBEffKill(dustMdlId);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_WALK, 0, 8, HU3D_MOTATTR_LOOP);
    for(i=0; i<30.0f; i++) {
        MBAngleMoveTo(&playerP->rot.y, camRot.y, 0.15f);
        MBPlayerRotSetV(playerNo, &playerP->rot);
        MB7Ev_KoopaAsibaUpdate();
        HuPrcVSleep();
    }
    koopaP->rotTarget = koopaP->rot.y;
    MBPlayerMotionNoSet(playerNo, MB_PLAYER_MOT_JUMPSAI, HU3D_MOTATTR_NONE);
    for(j=0, i=0; i<42; i++) {
        if(i >= 27) {
            if(i == 27) {
                MBAudFXPlay(MSM_SE_BOARD_56);
            }
            j++;
            t = HuSin(12.0f*j);
            cubeVel = cubePos;
            cubeVel.y += 100*t;
            MBModelPosSetV(mb7_Work.objMdlId[choice+4], &cubeVel);
            MBModelScaleSet(mb7_Work.objMdlId[choice+4], 1.0f+(0.5f*t), 1.0f-(0.5f*t), 1.0f+(0.5f*t));
        }
        HuPrcVSleep();
    }
    while(!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotIdleSet(playerNo);
    for(i=0; i<2; i++) {
        cubeMdlId = mb7_Work.objMdlId[i+4];
        MBModelDispSet(cubeMdlId, FALSE);
    }
    dustMdlId = MB7Ev_KoopaCubeDustCreate(&cubePos, choice);
    MBCameraQuakeSet(60, 50);
    seNo = MBAudFXPlay(MSM_SE_BD7_05);
    for(i=0; i<60; i++) {
        if(i == 30) {
            MBAudFXStop(seNo);
        }
        HuPrcVSleep();
    }
    MBEffKill(dustMdlId);
    if(MBEffSRandF() >= 0) {
        mdlId = mb7_Work.objMdlId[6];
        MBModelPosSetV(mdlId, &playerP->pos);
        MBMotionTimeSet(mdlId, 0);
        MBMotionSpeedSet(mdlId, 1);
        MBModelDispSet(mdlId, TRUE);
        MBAudFXPlay(MSM_SE_BD7_07);
        MBPlayerMotionNoSet(playerNo, MB_PLAYER_MOT_SHOCK, HU3D_MOTATTR_NONE);
        i = 0;
        while(!MBPlayerMotionEndCheck(playerNo)) {
            i++;
            if(i == 10) {
                omVibrate(playerNo, 12, 6, 6);
                WipeColorSet(255, 255, 255);
                WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 54);
            }
            HuPrcVSleep();
        }
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_DIZZY, 0, 8, HU3D_MOTATTR_LOOP);
        while(!MBMotionEndCheck(mdlId)) {
            HuPrcVSleep();
        }
        MBModelDispSet(mdlId, FALSE);
        MBCoinAddDispExec(playerNo, -(MBPlayerCoinGet(playerNo)/2), TRUE);
    } else {
        MASU *startMasuP;
        mdlId = mb7_Work.objMdlId[3];
        MBMotionTimeSet(mdlId, 0);
        MBMotionSpeedSet(mdlId, 1);
        playerP->motId = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_376);
        MBPlayerMotionNoSet(playerNo, MB_PLAYER_MOT_SHOCK, HU3D_MOTATTR_NONE);
        playerP->vel.x = playerP->vel.y = playerP->vel.z = 0;
        for(i=0; i<10; i++) {
            if((i & 3) == 0) {
                MBAudFXPlay(MSM_SE_BD7_06);
            }
            HuPrcVSleep();
        }
        for(i=0; i<60.0f; i++) {
            if(((i+10) & 3) == 0 && i < 20) {
                MBAudFXPlay(MSM_SE_BD7_06);
            }
            if(i == 15) {
                MBPlayerMotionNoShiftSet(playerNo, playerP->motId, 0, 8, HU3D_MOTATTR_NONE);
            } else if(i == 30) {
                WipeColorSet(0, 0, 0);
                WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
            }
            if((i & 15) == 0) {
                omVibrate(playerNo, 12, 6, 6);
            }
            playerP->vel.y -= 0.5444445f;
            VECAdd(&playerP->pos, &playerP->vel, &playerP->pos);
            MBPlayerPosSetV(playerNo, &playerP->pos);
            MBCameraPosTargetGet(&viewPos);
            viewPos.y += playerP->vel.y;
            MBCameraPosTargetSetV(&viewPos);
            HuPrcVSleep();
        }
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
        masuId = MBMasuFlagFind(MASU_LAYER_DEFAULT, MASU_FLAG_START, MASU_FLAG_START);
        startMasuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
        MBPlayerPosFixPlayer(playerNo, masuId, TRUE);
        GWPlayer[playerNo].space_curr = masuId;
        MBPlayerPosReset(playerNo);
        MBPlayerMotionNoSet(playerNo, MB_PLAYER_MOT_DIZZY, HU3D_MOTATTR_LOOP);
        MBPlayerRotSet(playerNo, 0, 0, 0);
        MBPlayerPosGet(playerNo, &playerP->pos);
        for(i=0; i<4; i++) {
            if(i != playerNo) {
                MBModelDispSet(MBPlayerModelGet(i), FALSE);
            }
        }
        MBCameraSkipSet(FALSE);
        MBCameraFocusPlayerSet(-1);
        viewPos = playerP->pos;
        viewPos.y += 150;
        MBCameraPosViewSet(&viewPos, NULL, NULL, 2500, -1, 1);
        for(i=0; i<10; i++) {
            HuPrcVSleep();
        }
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
        MBMotionTimeSet(mdlId, 0);
        MBMotionSpeedSet(mdlId, 0);
        MBPlayerMotionKill(playerNo, playerP->motId);
        playerP->motId = -1;
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
        koopaP->pos = startMasuP->pos;
        koopaP->pos.y += 1000;
        koopaP->pos.z -= 400;
        koopaP->maxTime = 120;
        koopaP->vel.y = -1000/koopaP->maxTime;
        koopaP->rot.y = koopaP->rotTarget = 0;
        for(i=0; i<koopaP->maxTime; i++) {
            if(i > 0.7f*koopaP->maxTime) {
                koopaP->vel.y *= 0.9f;
            }
            MB7Ev_KoopaAsibaUpdate();
            HuPrcVSleep();
        }
        koopaP->vel.y = 0;
    }
    MB7Ev_KoopaMotionShiftSet(3, FALSE);
    MBAudFXPlay(MSM_SE_GUIDE_12);
    MBWinCreate(MBWIN_TYPE_TALKEVENT, W07_MESS(6), HUWIN_SPEAKER_KOOPA);
    MBTopWinWait();
    MBTopWinKill();
    while(!MBMotionEndCheck(koopaP->mdlId[0])) {
        HuPrcVSleep();
    }
    MB7Ev_KoopaMotionShiftSet(0, TRUE);
    koopaP->maxTime = 120;
    koopaP->vel.y = 0;
    for(i=0; i<koopaP->maxTime; i++) {
        if(koopaP->vel.y < 11.666666f) {
            koopaP->vel.y += 0.2777778f;
        }
        MB7Ev_KoopaAsibaUpdate();
        HuPrcVSleep();
    }
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    MBModelHookReset(mb7_Work.objMdlId[7]);
    MB7Ev_KoopaClose();
    MBModelDispSet(mb7_Work.objMdlId[7], FALSE);
    for(i=0; i<4; i++) {
        MBModelDispSet(MBPlayerModelGet(i), TRUE);
    }
    MBPlayerPosFixPlayer(playerNo, masuId, TRUE);
    GWPlayer[playerNo].space_curr = masuId;
    MBPlayerPosReset(playerNo);
    MBPlayerMotionNoSet(playerNo, MB_PLAYER_MOT_IDLE, HU3D_MOTATTR_LOOP);
    MBPlayerRotSet(playerNo, 0, 0, 0);
    MBCameraFocusMasuSet(masuId);
    MBCameraSkipSet(FALSE);
    MBCameraZoomSet(2000);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for(i=0; i<30.0f; i++) {
        HuPrcVSleep();
    }
}

void MB7Ev_KoopaAsibaUpdate(void)
{
    int mdlId = mb7_Work.objMdlId[7];
    MB7_KOOPA *koopaP = &mb7_Work.koopa;
    MBModelDispSet(mdlId, TRUE);
    MBAngleMoveTo(&koopaP->rot.y, koopaP->rotTarget, 0.15f);
    VECAdd(&koopaP->pos, &koopaP->vel, &koopaP->pos);
    MBModelPosSetV(mdlId, &koopaP->pos);
    MBModelRotSetV(mdlId, &koopaP->rot);
    MBModelPosSet(koopaP->mdlId[0], 0, 0, 0);
    MBModelRotSet(koopaP->mdlId[0], 0, 0, 0);
}

HU3DMODELID MB7Ev_KoopaCubeDustCreate(HuVecF *pos, int type)
{
    HU3DMODELID mdlId = MBEffCreate(mb7_Work.effAnim[1], 64);
    MBEffHookSet(mdlId, MB7Ev_KoopaCubeDustEffHook);
    Hu3DModelLayerSet(mdlId, 2);
    Hu3DModelPosSetV(mdlId, pos);
    ((MBEFFECT *)Hu3DData[mdlId].hookData)->mode = type;
    return mdlId;
}

void MB7Ev_KoopaCubeDustEffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    MBEFFECTDATA *effDataP;
    int i;
    float angle;
    HuVecF dir;
    float colScale;
    if(effP->count == 0) {
        effDataP = effP->data;
        for(i=0; i<effP->num; i++, effDataP++) {
            effDataP->time = 1;
            effDataP->parManId = 60.0f*(0.4f+(0.3f*MBEffRandF()));
            angle = 360.0f*MBEffSRandF();
            dir.x = HuSin(angle);
            dir.z = HuCos(angle);
            dir.y = 1.0+HuSin(360.0f*MBEffRandF());
            if(dir.y > 1.0f) {
                dir.y -= 2.0f;
            }
            VECScale(&dir, &effDataP->pos, 100.0f*(0.5f*(0.5f+(0.5f*MBEffRandF()))));
            VECScale(&dir, &effDataP->vel, (100.0f/60.0f)*(1.5f*(0.7f+(0.3f*MBEffRandF()))));
            effDataP->rot.z = 360.0f*MBEffRandF();
            effDataP->scale = 60.0f+(60.0f*MBEffRandF());
            effDataP->color.a = 50.0f+(80.0f*MBEffRandF());
            colScale = (0.7f*((0.5f+(0.5f*dir.y))*0.7f))+(0.3f*MBEffRandF());
            effDataP->color.r = mb7ev_KoopaCubeDustColTbl[effP->mode*2].x+(colScale*mb7ev_KoopaCubeDustColTbl[(effP->mode*2)+1].x);
            effDataP->color.g = mb7ev_KoopaCubeDustColTbl[effP->mode*2].y+(colScale*mb7ev_KoopaCubeDustColTbl[(effP->mode*2)+1].y);
            effDataP->color.b = mb7ev_KoopaCubeDustColTbl[effP->mode*2].z+(colScale*mb7ev_KoopaCubeDustColTbl[(effP->mode*2)+1].z);
        }
        effP->count = 1;
    }
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time) {
            VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
            effDataP->vel.y += 0.27222225f;
            effDataP->parManId--;
            if(effDataP->parManId <= 0) {
                effDataP->time = 0;
                effDataP->scale = 0;
                effDataP->color.a = 0;
            } else if(effDataP->parManId < 10 && effDataP->color.a >= 10) {
                effDataP->color.a -= 10;
            }
            if(effDataP->color.a >= 10) {
                effDataP->color.a -= 2;
            }
            effDataP->scale += 4.0f;
        }
    }
}

void MB7Ev_Hou(int playerNo)
{
    HuVecF kupaPos;
    HuVecF sePos;
    HuVecF viewPos;
    HuVecF rot;
    int flag;
    MB7_PLAYER *playerP;
    int seNo;
    int i;
    BOOL doneF;
    int statueMdlId;
    s16 masuId;
    seNo = MSM_SENO_NONE;
    flag = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr)->flag & MASU_FLAG_MAP;
    MB7Ev_KoopaInit();
    MBCameraFocusPlayerSet(-1);
    MBCameraPlayerViewSet(playerNo, NULL, NULL, 1500, -1, 30);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_WALK, 0, 8, HU3D_MOTATTR_LOOP);
    for(i=0; i<30.0f; i++) {
        MBPlayerRotGet(playerNo, &rot);
        MBAngleMoveTo(&rot.y, 0, 0.15f);
        MBPlayerRotSetV(playerNo, &rot);
        HuPrcVSleep();
    }
    memset(&mb7_Work.player[0], 0, sizeof(mb7_Work.player));
    for(playerP=&mb7_Work.player[0], i=0; i<4; i++, playerP++) {
        masuId = GWPlayer[i].space_curr;
        if(MBMasuGet(MASU_LAYER_DEFAULT, masuId)->flag & MB7EV_MASU_HOU) {
            playerP->hitF = TRUE;
            playerP->masuId = masuId;
        }
    }
    MB7Ev_HouPlayerUpdate();
    MB7Ev_KoopaCreate();
    MB7Ev_KoopaMotionCreate(3);
    MB7Ev_KoopaMotionCreate(2);
    MB7Ev_KoopaMotionCreate(8);
    MB7Ev_KoopaDataClose();
    MBPlayerMotionNoSet(playerNo, MB_PLAYER_MOT_SHOCK, HU3D_MOTATTR_NONE);
    MBCameraQuakeSet(18, 200);
    MBAudFXPlay(MSM_SE_BOARD_115);
    for(i=0; i<18.0f; i++) {
        HuPrcVSleep();
    }
    MBPlayerMotIdleSet(playerNo);
    memset(&mb7_Work.hou, 0, sizeof(mb7_Work.hou));
    statueMdlId = mb7_Work.objMdlId[2];
    Hu3DModelObjPosGet(MBModelIdGet(statueMdlId), "kupa_dream_all-kupa_pos", &kupaPos);
    Hu3DModelObjPosGet(MBModelIdGet(statueMdlId), "kupa_dream_all-fire_pos", &mb7_Work.hou.firePos);
    mb7_Work.hou.kupaPos = kupaPos;
    MBMotionSpeedSet(mb7_Work.objMdlId[9], 1);
    MBModelAttrSet(mb7_Work.objMdlId[9], HU3D_MOTATTR_LOOP);
    mb7_Work.koopa.pos = kupaPos;
    mb7_Work.koopa.pos.z -= 120.00001f;
    MBModelPosSetV(mb7_Work.koopa.mdlId[0], &mb7_Work.koopa.pos);
    MBModelDispSet(mb7_Work.koopa.mdlId[0], TRUE);
    MBCameraFocusPlayerSet(-1);
    viewPos = kupaPos;
    viewPos.z += 500;
    MBCameraPosViewSet(&viewPos, NULL, NULL, 3000, -1, 60);
    MBAudFXPlay(MSM_SE_GUIDE_12);
    MB7Ev_KoopaMotionShiftSet(3, FALSE);
    while(!MBMotionEndCheck(mb7_Work.koopa.mdlId[0])) {
        HuPrcVSleep();
    }
    MB7Ev_KoopaMotionShiftSet(0, TRUE);
    MBWinCreate(MBWIN_TYPE_TALKEVENT, W07_MESS(7), HUWIN_SPEAKER_KOOPA);
    MBTopWinWait();
    MBTopWinKill();
    MB7Ev_KoopaMotionShiftSet(8, FALSE);
    mb7_Work.hou.effMdlId[0] = MBEffCreate(mb7_Work.effAnim[0], 256);
    MBEffHookSet(mb7_Work.hou.effMdlId[0], MB7Ev_KoopaFire1Hook);
    Hu3DModelLayerSet(mb7_Work.hou.effMdlId[0], 2);
    Hu3DModelPosSet(mb7_Work.hou.effMdlId[0], 0, 0, 0);
    mb7_Work.hou.effMdlId[1] = MBEffCreate(mb7_Work.effAnim[0], 64);
    MBEffHookSet(mb7_Work.hou.effMdlId[1], MB7Ev_KoopaFire2Hook);
    Hu3DModelLayerSet(mb7_Work.hou.effMdlId[1], 2);
    Hu3DModelPosSet(mb7_Work.hou.effMdlId[1], 0, 0.05f, 0.05f);
    mb7_Work.hou.effMdlId[2] = MBEffCreate(mb7_Work.effAnim[0], 64);
    MBEffHookSet(mb7_Work.hou.effMdlId[2], MB7Ev_KoopaFire3Hook);
    Hu3DModelLayerSet(mb7_Work.hou.effMdlId[2], 2);
    Hu3DModelPosSet(mb7_Work.hou.effMdlId[2], 0, -0.05f, -0.05f);
    mb7_Work.hou.effMdlId[3] = MBEffCreate(mb7_Work.effAnim[0], 64);
    MBEffHookSet(mb7_Work.hou.effMdlId[3], MB7Ev_KoopaFire4Hook);
    Hu3DModelLayerSet(mb7_Work.hou.effMdlId[3], 2);
    Hu3DModelPosSet(mb7_Work.hou.effMdlId[3], 0, 0, -0.05f);
    doneF = FALSE;
    while(!doneF) {
        switch(mb7_Work.hou.mode) {
            case 0:
                mb7_Work.hou.rotY = 0;
                mb7_Work.hou.rotSpeed = 0;
                mb7_Work.hou.fireScale = 0;
                mb7_Work.hou.fireF = FALSE;
                mb7_Work.koopa.maxTime = 1;
                mb7_Work.hou.mode++;
                seNo = HuAudFXEmiterPlay(MSM_SE_BD7_08, &kupaPos);
                
            case 1:
                mb7_Work.hou.rotY += mb7_Work.hou.rotSpeed;
                if(mb7_Work.hou.rotY > -45) {
                    if(mb7_Work.hou.rotSpeed > -1) {
                        mb7_Work.hou.rotSpeed += -0.02f;
                    }
                } else if(mb7_Work.hou.rotY < -80 && mb7_Work.hou.rotSpeed < -1.0f/3.0f) {
                    mb7_Work.hou.rotSpeed += 0.02f;
                }
                if(!(mb7_Work.hou.rotY > -100)) {
                    mb7_Work.hou.fireF = TRUE;
                    mb7_Work.hou.rotY = -100;
                    mb7_Work.hou.rotSpeed = 0;
                    mb7_Work.hou.mode++;
                    HuAudFXStop(seNo);
                    seNo = HuAudFXEmiterPlay(MSM_SE_BD7_10, &sePos);
                }
                break;
                
            case 2:
                HuAudFXEmiterUpDate(seNo, &sePos);
                mb7_Work.hou.fireScale += 0.05f*(1.0f-mb7_Work.hou.fireScale);
                mb7_Work.hou.rotY += mb7_Work.hou.rotSpeed;
                if(mb7_Work.hou.rotY < 0) {
                    if(mb7_Work.hou.rotSpeed < 0.5f) {
                        mb7_Work.hou.rotSpeed += 0.01f;
                    }
                } else if(mb7_Work.hou.rotY > 100 && mb7_Work.hou.rotSpeed > 1.0f/3.0f) {
                    mb7_Work.hou.rotSpeed += -0.015000001f;
                }
                if(!(mb7_Work.hou.rotY < 115)) {
                    mb7_Work.hou.rotY = 115;
                    mb7_Work.hou.rotSpeed = 0;
                    mb7_Work.hou.fireF = FALSE;
                    MBAudFXStop(seNo);
                    mb7_Work.hou.mode++;
                    seNo = HuAudFXEmiterPlay(MSM_SE_BD7_08, &kupaPos);
                }
                break;
                
            case 3:
                mb7_Work.hou.fireScale *= 0.95f;
                mb7_Work.hou.rotY += mb7_Work.hou.rotSpeed;
                if(mb7_Work.hou.rotY > 45) {
                    if(mb7_Work.hou.rotSpeed > -1) {
                        mb7_Work.hou.rotSpeed += -0.02f;
                    }
                } else if(mb7_Work.hou.rotY < 20 && mb7_Work.hou.rotSpeed < -1.0f/3.0f) {
                    mb7_Work.hou.rotSpeed += 0.02f;
                }
                if(mb7_Work.hou.rotY > 0) {
                    break;
                }
                mb7_Work.hou.rotY = 0;
                mb7_Work.hou.mode++;
                HuAudFXStop(seNo);
                MBAudFXPlay(MSM_SE_BD7_09);
                
            case 4:
                doneF = TRUE;
                break;
        }
        mb7_Work.hou.rot.y = mb7_Work.hou.rotY;
        MBModelRotSetV(statueMdlId, &mb7_Work.hou.rot);
        Hu3DModelObjPosGet(MBModelIdGet(statueMdlId), "kupa_dream_all-kupa_pos", &kupaPos);
        Hu3DModelObjPosGet(MBModelIdGet(statueMdlId), "kupa_dream_all-fire_pos", &mb7_Work.hou.firePos);
        mb7_Work.hou.kupaPos = kupaPos;
        mb7_Work.koopa.maxTime *= 0.93f;
        kupaPos.x += ((-50*mb7_Work.koopa.maxTime)-50)*HuSin(mb7_Work.hou.rot.y);
        kupaPos.z += ((-50*mb7_Work.koopa.maxTime)-50)*HuCos(mb7_Work.hou.rot.y);
        MBModelPosSetV(mb7_Work.koopa.mdlId[0], &kupaPos);
        MBModelRotSetV(mb7_Work.koopa.mdlId[0], &mb7_Work.hou.rot);
        if(mb7_Work.hou.fireScale <= 0 || !mb7_Work.hou.fireF) {
            MBModelDispSet(mb7_Work.objMdlId[9], FALSE);
        } else {
            MBModelDispSet(mb7_Work.objMdlId[9], TRUE);
            MBModelPosSet(mb7_Work.objMdlId[9], mb7_Work.hou.firePos.x, mb7_Work.hou.firePos.y-60.000004f, mb7_Work.hou.firePos.z);
            MBModelRotSetV(mb7_Work.objMdlId[9], &mb7_Work.hou.rot);
            MBModelScaleSet(mb7_Work.objMdlId[9], mb7_Work.hou.fireScale, mb7_Work.hou.fireScale, mb7_Work.hou.fireScale);
        }
        sePos.x = 250.0*(mb7_Work.hou.fireScale*HuSin(mb7_Work.hou.rot.y));
        sePos.z = 250.0*(mb7_Work.hou.fireScale*HuCos(mb7_Work.hou.rot.y));
        sePos.y = mb7_Work.hou.firePos.y;
        MB7Ev_HouPlayerUpdate();
        for(playerP=&mb7_Work.player[0], i=0; i<4; i++, playerP++) {
            if(playerP->hitF && playerP->mode < 3) {
                doneF = FALSE;
            }
        }
        HuPrcVSleep();
    }
    MBEffKill(mb7_Work.hou.effMdlId[0]);
    MBEffKill(mb7_Work.hou.effMdlId[1]);
    MBEffKill(mb7_Work.hou.effMdlId[2]);
    MBEffKill(mb7_Work.hou.effMdlId[3]);
    mb7_Work.hou.effMdlId[0] = mb7_Work.hou.effMdlId[1] = mb7_Work.hou.effMdlId[2] = mb7_Work.hou.effMdlId[3] = HU3D_MODELID_NONE;
    MB7Ev_KoopaMotionShiftSet(0, TRUE);
    MBAudFXPlay(MSM_SE_GUIDE_12);
    MBWinCreate(MBWIN_TYPE_TALKEVENT, W07_MESS(8), HUWIN_SPEAKER_KOOPA);
    MBTopWinWait();
    MBTopWinKill();
    MB7Ev_KoopaMotionShiftSet(2, FALSE);
    viewPos = kupaPos;
    viewPos.z -= 80;
    for(i=0; i<100; i++) {
        kupaPos.z += 0.15f*(viewPos.z-kupaPos.z);
        MBModelPosSetV(mb7_Work.koopa.mdlId[0], &kupaPos);
        if(i == 65) {
            MBCameraQuakeSet(18, 50);
            MBAudFXPlay(MSM_SE_GUIDE_15);
        }
        HuPrcVSleep();
    }
    MBMotionSpeedSet(mb7_Work.koopa.mdlId[0], 0);
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for(playerP=&mb7_Work.player[0], i=0; i<4; i++, playerP++) {
        if(playerP->hitF) {
            playerP->mode = -1;
        }
    }
    MB7Ev_HouPlayerUpdate();
    MB7Ev_KoopaClose();
    MBCameraFocusPlayerSet(playerNo);
    MBCameraSkipSet(FALSE);
    MBCameraZoomSet(2000);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for(i=0; i<30.0f; i++) {
        HuPrcVSleep();
    }
}

void MB7Ev_HouPlayerUpdate(void)
{
    MB7_PLAYER *playerP = &mb7_Work.player[0];
    MASU *masuP;
    int i;
    int j;
    int capsuleMax;
    for(i=0; i<4; i++, playerP++) {
        if(!playerP->hitF) {
            continue;
        }
        masuP = MBMasuGet(MASU_LAYER_DEFAULT, playerP->masuId);
        switch(playerP->mode) {
            case 0:
                playerP->motId = MBPlayerMotionCreate(i, CHARMOT_HSF_c000m1_321);
                MBPlayerPosGet(i, &playerP->pos);
                MBPlayerRotGet(i, &playerP->rot);
                playerP->unk04 = -1;
                playerP->mode++;
                break;
                
            case 1:
                if(mb7_Work.hou.fireScale < 0.8f || fabs(MB7_AngleDiff(HuAtan(playerP->pos.x-mb7_Work.hou.kupaPos.x, playerP->pos.z-mb7_Work.hou.kupaPos.z), mb7_Work.hou.rotY)) > 10) {
                    break;
                }
                capsuleMax = MBPlayerCapsuleMaxGet();
                for(j=0; j<capsuleMax; j++) {
                    MBPlayerCapsuleRemove(i, 0);
                }
                omVibrate(i, 12, 4, 2);
                MBPlayerMotionNoShiftSet(i, playerP->motId, 0, 8, HU3D_MOTATTR_LOOP);
                MBPlayerWinLoseVoicePlay(i, MB_PLAYER_MOT_IDLE, 505);
                playerP->vel.y = 32.666668f;
                playerP->step = 0;
                playerP->mode++;
                
            case 2:
                playerP->vel.y += -0.8166667f;
                VECAdd(&playerP->pos, &playerP->vel, &playerP->pos);
                if(!(playerP->pos.y > masuP->pos.y)) {
                    playerP->pos.y = masuP->pos.y;
                    playerP->vel.y *= -0.7f;
                    playerP->step++;
                    omVibrate(i, 12, 4, 2);
                    if(playerP->step >= 2) {
                        playerP->vel.y = 0;
                        playerP->mode++;
                        MBPlayerMotionNoShiftSet(i, MB_PLAYER_MOT_DIZZY, 0, 8, HU3D_MOTATTR_LOOP);
                    }
                }
                break;
                
            case 3:
                break;
                
            case -1:
                MBPlayerMotionNoSet(i, MB_PLAYER_MOT_IDLE, HU3D_MOTATTR_LOOP);
                MBPlayerMotionKill(i, playerP->motId);
                playerP->motId = -1;
                playerP->rot.y = 0;
                break;
        }
        MBPlayerPosSetV(i, &playerP->pos);
        MBPlayerRotSetV(i, &playerP->rot);
    }
}

void BowserModePieceHide(s32 hide); /* game/bowser_mode.h */

void MB7Ev_KoopaInit(void)
{
    int i;
    BowserModePieceHide(1); /* QA5: one Bowser on screen */
    memset(&mb7_Work.koopa, 0, sizeof(mb7_Work.koopa));
    mb7_Work.koopa.motNo = -1;
    mb7_Work.koopa.fxState = 0;
    mb7_Work.koopa.mdlId[3] = mb7_Work.koopa.mdlId[2] = mb7_Work.koopa.mdlId[1] = mb7_Work.koopa.mdlId[0] = MB_MODEL_NONE;
    for(i=0; i<9; i++) {
        mb7_Work.koopa.motId[i] = MB_MOT_NONE;
    }
    mb7_Work.koopa.dirId = MBDataDirReadAsync(DATANUM(DATA_capsulechar4, 0));
}

void MB7Ev_KoopaCreate(void)
{
    MBDataAsyncWait(mb7_Work.koopa.dirId);
    mb7_Work.koopa.mdlId[0] = MBModelCreate(DATANUM(DATA_capsulechar4, 0), NULL, TRUE);
    MBModelDispSet(mb7_Work.koopa.mdlId[0], FALSE);
    HuPrcVSleep();
    MB7Ev_KoopaMotionCreate(0);
    MB7Ev_KoopaMotionNoSet(0, TRUE);
    HuPrcVSleep();
}

void MB7Ev_KoopaMotionCreate(int motNo)
{
    if(mb7_Work.koopa.motId[motNo] < 0) {
        mb7_Work.koopa.motId[motNo] = MBMotionCreate(mb7_Work.koopa.mdlId[0], mb7ev_KoopaMotFileTbl[motNo]);
    }
}

void MB7Ev_KoopaDataClose(void)
{
    HuDataDirClose(mb7_Work.koopa.dirId);
}

void MB7Ev_KoopaMotionNoSet(int motNo, BOOL loopF)
{
    u32 attr = HU3D_MOTATTR_NONE;
    if(loopF) {
        attr = HU3D_MOTATTR_LOOP;
        if(motNo == mb7_Work.koopa.motNo) {
            return;
        }
        mb7_Work.koopa.fxState = 0;
    }
    MBMotionNoSet(mb7_Work.koopa.mdlId[0], mb7_Work.koopa.motId[motNo], attr);
    mb7_Work.koopa.motNo = motNo;
}

void MB7Ev_KoopaMotionShiftSet(int motNo, BOOL loopF)
{
    u32 attr = HU3D_MOTATTR_NONE;
    if(loopF) {
        attr = HU3D_MOTATTR_LOOP;
        if(motNo == mb7_Work.koopa.motNo) {
            return;
        }
        mb7_Work.koopa.fxState = 0;
    }
    MBMotionShiftSet(mb7_Work.koopa.mdlId[0], mb7_Work.koopa.motId[motNo], 0, 8, attr);
    mb7_Work.koopa.motNo = motNo;
}

BOOL MB7Ev_KoopaMotionCheck(void)
{
    if(MBMotionShiftIDGet(mb7_Work.koopa.mdlId[0]) >= 0) {
        return FALSE;
    }
    return MBMotionEndCheck(mb7_Work.koopa.mdlId[0]);
}

void MB7Ev_KoopaWalkFxPlay(void)
{
    float time;
    if(mb7_Work.koopa.motNo == 1) {
        time = MBMotionTimeGet(mb7_Work.koopa.mdlId[0]);
        if(mb7_Work.koopa.fxState == 0) {
            if(time >= 15) {
                if(time < 25) {
                    HuAudFXEmiterPlay(MSM_SE_GUIDE_10, &mb7_Work.koopa.pos);
                }
                mb7_Work.koopa.fxState = 1;
            }
        } else if(mb7_Work.koopa.fxState == 1) {
            if(time >= 65) {
                if(time < 75) {
                    HuAudFXEmiterPlay(MSM_SE_GUIDE_10, &mb7_Work.koopa.pos);
                }
                mb7_Work.koopa.fxState = 2;
            }
        } else if(time < 65) {
            mb7_Work.koopa.fxState = 0;
        }
    }
}

void MB7Ev_KoopaClose(void)
{
    int i;
    for(i=0; i<4; i++) {
        if(mb7_Work.koopa.mdlId[i] >= 0) {
            MBModelKill(mb7_Work.koopa.mdlId[i]);
        }
        mb7_Work.koopa.mdlId[i] = MB_MODEL_NONE;
    }
    BowserModePieceHide(0);
}

/* MP5's spread of a fire particle: a random direction on a sphere (y from 1-sin), xz pushed out by sqrtf(1+(1-y*y)^2) */
#define MB7_FIRE_DIR_SET(effDataP, len, tmp) { \
    float angle_ = 360.0f*MBEffRandF(); \
    effDataP->pos.x = HuSin(angle_); \
    effDataP->pos.z = HuCos(angle_); \
    len = 1.0-HuSin(90.0f*MBEffRandF()); \
    if(MBEffSRandF() < 0.0f) { \
        len *= -1.0f; \
    } \
    effDataP->pos.y = len; \
    tmp = 1.0f-(len*len); \
    if(tmp <= 0.0f) { \
        len = 0.0f; \
    } else { \
        len = sqrtf(1.0f+(tmp*tmp)); \
    } \
    effDataP->pos.x *= len; \
    effDataP->pos.z *= len; \
}

void MB7Ev_KoopaFire1Hook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    MBEFFECTDATA *effDataP;
    int i;
    HuVecF dir;
    HuVecF basePos;
    HuVecF ofs;
    float len;
    float tmp;
    float speed;
    float power;
    float angle;
    float rate;
    int col;
    if(effP->count == 0) {
        effDataP = effP->data;
        for(i=0; i<effP->num; i++, effDataP++) {
            effDataP->scale = 0;
            effDataP->color.a = 0;
            effDataP->time = -(i >> 3);
        }
        effP->count = 1;
    }
    dir.x = HuSin(mb7_Work.hou.rotY);
    dir.y = -0.15f;
    dir.z = HuCos(mb7_Work.hou.rotY);
    VECScale(&dir, &basePos, 250.0f*mb7_Work.hou.fireScale);
    VECAdd(&basePos, &mb7_Work.hou.firePos, &basePos);
    rate = 0.3f+(0.7f*mb7_Work.hou.fireScale);
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time < 0) {
            if(mb7_Work.hou.fireF) {
                effDataP->time++;
            }
            continue;
        } else if(effDataP->time == 0) {
            if(!mb7_Work.hou.fireF) {
                continue;
            }
            effDataP->time++;
            effDataP->rot.z = 360.0f*MBEffRandF();
            col = 160.0f+(95.0f*MBEffRandF());
            effDataP->color.r = effDataP->color.g = effDataP->color.b = col;
            MB7_FIRE_DIR_SET(effDataP, len, tmp);
            speed = rate*(2.5f+((100.0f/60.0f)*(1.5f*MBEffRandF())));
            effDataP->vel.x = effDataP->pos.x*speed;
            effDataP->vel.z = effDataP->pos.z*speed;
            effDataP->vel.y = effDataP->pos.y*speed;
            effDataP->parManId = 20;
            VECScale(&effDataP->pos, &effDataP->pos, 30.000002f*rate);
            if(effDataP->pos.y > 0.0f) {
                effDataP->pos.y *= 1.0f+(3.0f*MBEffRandF());
            }
            VECAdd(&basePos, &effDataP->pos, &effDataP->pos);
            effDataP->accel.x = 100.0f+(80.0f*MBEffRandF());
            effDataP->accel.y = rate;
            effDataP->color.a = 0;
            effDataP->scale = rate*(30.0f+(30.0f*MBEffRandF()));
            effDataP->animBank = (int)(1000.0f*MBEffRandF()) & 3;
            angle = 360.0f*MBEffRandF();
            power = rate*((10.0f/3.0f)+((100.0f/60.0f)*(2.0f*MBEffRandF())));
            effDataP->speedDecay += power*HuSin(angle);
            effDataP->scaleBase += power*HuCos(angle);
        }
        VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
        effDataP->vel.y += 0.8166668f*effDataP->accel.y;
        effDataP->vel.x *= 0.95f;
        effDataP->vel.z *= 0.95f;
        if(effDataP->pos.y > basePos.y+(50.0f*effDataP->accel.y)) {
            VECSubtract(&basePos, &effDataP->pos, &ofs);
            effDataP->vel.x += 0.7f*((1.0f/60.0f)*ofs.x);
            effDataP->vel.z += 0.7f*((1.0f/60.0f)*ofs.z);
            if(effDataP->pos.y > basePos.y+(90.0f*effDataP->accel.y)) {
                effDataP->vel.x += 1.3f*((1.0f/60.0f)*effDataP->speedDecay);
                effDataP->vel.z += 1.3f*((1.0f/60.0f)*effDataP->scaleBase);
            }
        }
        effDataP->parManId--;
        if(effDataP->parManId <= 0) {
            effDataP->time = 0;
            effDataP->scale = 0;
            effDataP->color.a = 0;
        } else if(effDataP->parManId < 8) {
            if(effDataP->color.a >= 30) {
                effDataP->color.a -= 30;
            }
            effDataP->scale += 5.0f;
        } else {
            effDataP->color.a = effDataP->color.a+(0.3f*(effDataP->accel.x-effDataP->color.a));
            effDataP->scale += 2.0f;
        }
    }
}

void MB7Ev_KoopaFire2Hook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    MBEFFECTDATA *effDataP;
    int i;
    HuVecF dir;
    HuVecF basePos;
    HuVecF ofs;
    float len;
    float tmp;
    float speed;
    float rate;
    if(effP->count == 0) {
        effDataP = effP->data;
        for(i=0; i<effP->num; i++, effDataP++) {
            effDataP->scale = 0;
            effDataP->color.a = 0;
            effDataP->time = -(i >> 2);
        }
        effP->count = 1;
        effP->blendMode = MB_EFFECT_BLEND_ADDCOL;
    }
    dir.x = HuSin(mb7_Work.hou.rotY);
    dir.y = -0.15f;
    dir.z = HuCos(mb7_Work.hou.rotY);
    VECScale(&dir, &basePos, 250.0f*mb7_Work.hou.fireScale);
    VECAdd(&basePos, &mb7_Work.hou.firePos, &basePos);
    rate = 0.3f+(0.7f*mb7_Work.hou.fireScale);
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time < 0) {
            if(mb7_Work.hou.fireF) {
                effDataP->time++;
            }
            continue;
        } else if(effDataP->time == 0) {
            if(!mb7_Work.hou.fireF) {
                continue;
            }
            effDataP->time++;
            effDataP->rot.z = 360.0f*MBEffRandF();
            frand();
            effDataP->color.r = effDataP->color.g = effDataP->color.b = 255;
            effDataP->color.r = 128.0f+(127.0f*MBEffRandF());
            MB7_FIRE_DIR_SET(effDataP, len, tmp);
            speed = rate*((4.0f/3.0f)+((100.0f/60.0f)*(1.2f*MBEffRandF())));
            effDataP->vel.x = effDataP->pos.x*speed;
            effDataP->vel.z = effDataP->pos.z*speed;
            effDataP->vel.y = effDataP->pos.y*speed;
            effDataP->parManId = 16;
            VECScale(&effDataP->pos, &effDataP->pos, 30.000002f*rate);
            if(effDataP->pos.y > 0.0f) {
                effDataP->pos.y *= 1.0f+(2.0f*MBEffRandF());
            }
            VECAdd(&basePos, &effDataP->pos, &effDataP->pos);
            effDataP->accel.x = rate*(50.0f+(70.0f*MBEffRandF()));
            effDataP->accel.y = rate;
            effDataP->color.a = 0;
            effDataP->scale = rate*(40.0f+(60.0f*MBEffRandF()));
            effDataP->animBank = (int)(1000.0f*MBEffRandF()) & 3;
        }
        VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
        effDataP->vel.y += 1.088889f*effDataP->accel.y;
        effDataP->vel.x *= 0.95f;
        effDataP->vel.z *= 0.95f;
        if(effDataP->pos.y > basePos.y+(50.0f*effDataP->accel.y)) {
            VECSubtract(&basePos, &effDataP->pos, &ofs);
            effDataP->vel.x += 0.7f*((1.0f/60.0f)*ofs.x);
            effDataP->vel.z += 0.7f*((1.0f/60.0f)*ofs.z);
        }
        effDataP->parManId--;
        if(effDataP->parManId <= 0) {
            effDataP->time = 0;
            effDataP->scale = 0;
            effDataP->color.a = 0;
        } else if(effDataP->parManId < 8) {
            if(effDataP->color.a >= 30) {
                effDataP->color.a -= 30;
            }
            effDataP->scale += 5.0f;
        } else {
            effDataP->color.a = effDataP->color.a+(0.3f*(effDataP->accel.x-effDataP->color.a));
            effDataP->scale += 2.0f;
        }
    }
}

/* Fire3/Fire4: MP5 scales ofs before anything is stored in it (MP5 bug, kept: basePos only steers particles that rise) */
#define MB7_FIRE_LOW_HOOK(name, velDown, alphaBase, alphaRange, scaleBase_, scaleRange, blendF) \
void name(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix) \
{ \
    MBEFFECTDATA *effDataP; \
    int i; \
    HuVecF ofs; \
    HuVecF basePos; \
    HuVecF firePos; \
    HuVecF dir; \
    HuVecF diff; \
    float len; \
    float tmp; \
    float speed; \
    float power; \
    float angle; \
    float rate; \
    float spread; \
    int col; \
    if(effP->count == 0) { \
        effDataP = effP->data; \
        for(i=0; i<effP->num; i++, effDataP++) { \
            effDataP->scale = 0; \
            effDataP->color.a = 0; \
            effDataP->time = -(i >> 2); \
        } \
        effP->count = 1; \
        if(blendF) { \
            effP->blendMode = MB_EFFECT_BLEND_ADDCOL; \
        } \
    } \
    dir.x = HuSin(mb7_Work.hou.rotY); \
    dir.y = 0.0f; \
    dir.z = HuCos(mb7_Work.hou.rotY); \
    VECScale(&ofs, &basePos, 250.0f*mb7_Work.hou.fireScale); \
    VECAdd(&basePos, &mb7_Work.hou.firePos, &basePos); \
    firePos = mb7_Work.hou.firePos; \
    rate = 0.3f+(0.7f*mb7_Work.hou.fireScale); \
    effDataP = effP->data; \
    for(i=0; i<effP->num; i++, effDataP++) { \
        if(effDataP->time < 0) { \
            if(mb7_Work.hou.fireF) { \
                effDataP->time++; \
            } \
            continue; \
        } else if(effDataP->time == 0) { \
            if(!mb7_Work.hou.fireF) { \
                continue; \
            } \
            effDataP->time++; \
            effDataP->rot.z = 360.0f*MBEffRandF(); \
            col = 160.0f+(95.0f*MBEffRandF()); \
            effDataP->color.r = effDataP->color.g = effDataP->color.b = col; \
            MB7_FIRE_DIR_SET(effDataP, len, tmp); \
            spread = HuSin(90.0f*MBEffRandF()); \
            speed = (0.7f+(0.3f*spread))*(rate*(2.5f+((100.0f/60.0f)*(1.5f*MBEffRandF())))); \
            effDataP->vel.x = effDataP->pos.x*speed; \
            effDataP->vel.z = effDataP->pos.z*speed; \
            effDataP->vel.y = effDataP->pos.y*speed; \
            effDataP->vel.y += rate*(velDown-((100.0f/60.0f)*MBEffRandF())); \
            VECScale(&dir, &ofs, (100.0f/60.0f)*(7.0f*((1.0f-(0.7f*spread))*rate))); \
            VECAdd(&ofs, &effDataP->vel, &effDataP->vel); \
            effDataP->parManId = 16; \
            VECScale(&effDataP->pos, &effDataP->pos, 30.000002f*rate*spread); \
            VECScale(&dir, &ofs, 100.0f*(1.8f*(spread*mb7_Work.hou.fireScale))); \
            VECAdd(&firePos, &effDataP->pos, &effDataP->pos); \
            VECAdd(&ofs, &effDataP->pos, &effDataP->pos); \
            effDataP->accel.x = alphaBase+(alphaRange*MBEffRandF()); \
            effDataP->accel.y = rate; \
            effDataP->color.a = 0; \
            effDataP->scale = rate*(scaleBase_+(scaleRange*MBEffRandF())); \
            effDataP->animBank = (int)(1000.0f*MBEffRandF()) & 3; \
            angle = 360.0f*MBEffRandF(); \
            power = rate*((10.0f/3.0f)+((100.0f/60.0f)*(2.0f*MBEffRandF()))); \
            effDataP->speedDecay += power*HuSin(angle); \
            effDataP->scaleBase += power*HuCos(angle); \
        } \
        VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos); \
        effDataP->vel.y += 0.8166668f*effDataP->accel.y; \
        effDataP->vel.x *= 0.98f; \
        effDataP->vel.z *= 0.98f; \
        if(effDataP->pos.y > basePos.y+(30.000002f*effDataP->accel.y)) { \
            VECSubtract(&basePos, &effDataP->pos, &diff); \
            effDataP->vel.x += 0.7f*((1.0f/60.0f)*diff.x); \
            effDataP->vel.z += 0.7f*((1.0f/60.0f)*diff.z); \
            if(effDataP->pos.y > basePos.y+(50.0f*effDataP->accel.y)) { \
                effDataP->vel.x += 1.3f*((1.0f/60.0f)*effDataP->speedDecay); \
                effDataP->vel.z += 1.3f*((1.0f/60.0f)*effDataP->scaleBase); \
            } \
        } \
        effDataP->parManId--; \
        if(effDataP->parManId <= 0) { \
            effDataP->time = 0; \
            effDataP->scale = 0; \
            effDataP->color.a = 0; \
        } else if(effDataP->parManId < 8) { \
            if(effDataP->color.a >= 30) { \
                effDataP->color.a -= 30; \
            } \
            effDataP->scale += 5.0f; \
        } else { \
            effDataP->color.a = effDataP->color.a+(0.3f*(effDataP->accel.x-effDataP->color.a)); \
            effDataP->scale += 2.0f; \
        } \
    } \
}

MB7_FIRE_LOW_HOOK(MB7Ev_KoopaFire3Hook, -2.5f, 80.0f, 80.0f, 30.0f, 30.0f, FALSE)
MB7_FIRE_LOW_HOOK(MB7Ev_KoopaFire4Hook, -2.1666665f, rate*50.0f, rate*60.0f, 40.0f, 40.0f, TRUE)

void MB7Ev_MasuRedInit(void)
{
    MASU *masuP;
    MASU *linkMasuP;
    int side;
    int i;
    int j;
    int masuSide;
    u16 linkId;
    u8 time;
    mb7_Work.masuNum = MBMasuNumGet(MASU_LAYER_DEFAULT)+1;
    mb7_Work.redTime = HuMemDirectMallocNum(HEAP_HEAP, mb7_Work.masuNum, HU_MEMNUM_OVL);
    memset(mb7_Work.redTime, 0, mb7_Work.masuNum);
    for(side=0; side<2; side++) {
        if(mb7_SaveWorkP[side] == 0) {
            continue;
        }
        time = mb7_SaveWorkP[side];
        for(i=1; i<mb7_Work.masuNum; i++) {
            masuP = MBMasuGet(MASU_LAYER_DEFAULT, i);
            if(masuP->type == MASU_TYPE_HATENA && (masuP->flag & MB7EV_MASU_KOOPAWALK)) {
                if(masuP->pos.x >= 0) {
                    masuSide = 0;
                } else {
                    masuSide = 1;
                }
                if(side == masuSide) {
                    break;
                }
            }
        }
        if(i >= mb7_Work.masuNum) {
            continue;
        }
        {
            int steps = 0;
            do {
                linkMasuP = NULL;
                for(j=0; j<masuP->linkNum; j++) {
                    linkId = masuP->linkTbl[j];
                    linkMasuP = MBMasuGet(MASU_LAYER_DEFAULT, linkId);
                    if(linkMasuP != NULL && (linkMasuP->flag & MB7EV_MASU_KOOPAPATH)) {
                        break;
                    }
                    linkMasuP = NULL;
                }
                if(linkMasuP == NULL) {
                    break;
                }
                masuP = linkMasuP;
                if(masuP->type == MASU_TYPE_BLUE) {
                    MBMasuTypeSet(MASU_LAYER_DEFAULT, linkId, MASU_TYPE_RED);
                    if(linkId < mb7_Work.masuNum) {
                        mb7_Work.redTime[linkId] = time;
                    }
                }
            } while(!(masuP->flag & MB7EV_MASU_KOOPAWALK) && ++steps < mb7_Work.masuNum);
        }
    }
}

void MB7Ev_MasuRedClose(void)
{
    if(mb7_Work.redTime) {
        HuMemDirectFree(mb7_Work.redTime);
    }
    mb7_Work.redTime = NULL;
    mb7_Work.masuNum = 0;
    MBPreTurnHookSet(NULL);
}

void MB7Ev_MasuRedSet(int masuId)
{
    if(mb7_Work.redTime) {
        mb7_Work.redTime[masuId] = 2;
    }
}

BOOL MB7Ev_RedResetWin(void)
{
    MBWinPlayerDisable(MBWinCreate(MBWIN_TYPE_TALKEVENT, W07_MESS(11), HUWIN_SPEAKER_NONE), -1);
    MBTopWinWait();
    MBTopWinKill();
    return TRUE;
}

void MB7Ev_RedResetHook(void)
{
    BOOL resetF;
    int i;
    if(!mb7_Work.redTime) {
        return;
    }
    resetF = FALSE;
    for(i=0; i<2; i++) {
        if(mb7_SaveWorkP[i]) {
            mb7_SaveWorkP[i]--;
            if(mb7_SaveWorkP[i] == 0) {
                resetF = TRUE;
            }
        }
    }
    if(GWSystem.max_turn-GWSystem.turn == 4 && (mb7_SaveWorkP[0]+mb7_SaveWorkP[1]) != 0) {
        mb7_SaveWorkP[0] = mb7_SaveWorkP[1] = 0;
        resetF = TRUE;
        for(i=1; i<mb7_Work.masuNum; i++) {
            if(mb7_Work.redTime[i]) {
                mb7_Work.redTime[i] = 1;
            }
        }
    }
    if(resetF) {
        for(i=1; i<mb7_Work.masuNum; i++) {
            if(mb7_Work.redTime[i]) {
                mb7_Work.redTime[i]--;
                if(mb7_Work.redTime[i] == 0 && MBMasuTypeGet(MASU_LAYER_DEFAULT, i) == MASU_TYPE_RED) {
                    MBMasuTypeSet(MASU_LAYER_DEFAULT, i, MASU_TYPE_BLUE);
                }
            }
        }
        MBPlayerPreTurnHookSet(0, MB7Ev_RedResetWin);
        return;
    }
    for(i=1; i<mb7_Work.masuNum; i++) {
        if(mb7_Work.redTime[i]) {
            mb7_Work.redTime[i]--;
        }
    }
}

float MB7_DistRatioGet(HuVecF *a, HuVecF *b, HuVecF *dir)
{
    float len = VECMag(dir);
    if(len > 0) {
        len = ((dir->z*(a->z-b->z))+((dir->x*(a->x-b->x))+(dir->y*(a->y-b->y))))/len;
    }
    return len;
}

float MB7_AngleDiff(float a, float b)
{
    float diff = fmod(b-a, 360.0);
    if(diff < 0) {
        diff += 360;
    }
    if(diff > 180) {
        diff -= 360;
    }
    return diff;
}

u32 MB7Ev_BitGet(u32 flag, u32 mask)
{
    u32 result = 0;
    u32 bit = 1;
    u32 outBit = 1;
    int i;
    for(i=0; i<32; i++) {
        if(mask & bit) {
            if(flag & mask & bit) {
                result |= outBit;
            }
            outBit <<= 1;
        }
        bit <<= 1;
    }
    return result;
}

u32 MB7Ev_MasuFlagGet(u32 no, u32 mask)
{
    u32 inBit = 1;
    u32 bit = 1;
    u32 result = 0;
    int i;
    for(i=0; i<32; i++) {
        if(mask & bit) {
            if(no & inBit) {
                result |= bit;
            }
            inBit <<= 1;
        }
        bit <<= 1;
    }
    return result;
}

/* MP5 port: the board program's entry for this board (MP5 ObjectSetup -> MBObjectSetup(MBNO_WORLD_7, ...)) */
void Mp5BowserCreate(void)
{
    Mb5BoardCreate(MBNO_WORLD_7, MB7_Create);
}

void Mp5BowserDestroy(void)
{
    Mb5BoardDestroy(MB7_Kill);
}
