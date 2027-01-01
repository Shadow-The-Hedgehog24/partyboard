/* Rainbow Dream (Mario Party 5 board 2), MP5 boards thread 12-21: MP5's own board code, w02Dll of Mario Party 5.
   The MP5 decomp (github.com/mariopartyrd/marioparty5 @721f6ce) has this REL as assembly only
   (build/GP5E01_00/w02Dll/asm/REL/w02Dll/world02.s, names from its symbols.txt); this file is that assembly turned
   into C (m2c, then by hand against the assembly), function by function and table by table, same names and order.
   mp5board/mb5.h maps its MP5 board engine calls onto the MP4 engine (mp5engine.c, mp5eng_rainbow.c).
   Changes from MP5 are marked "MP5 port". */
#include "mp5board/mb5.h"
#include "mp5board/board/effect.h"
#include "mp5board/datanum/board.h"
#include "mp5board/datanum/capsule.h"
#include "mp5board/datanum/charmot.h"
#include "mp5board/datanum/guide.h"
#include "mp5board/datanum/w02.h"
#include "mp5board/messnum/board_w02.h"
#include "mp5board/gamemes.h"
#include "mp5board/board/pad.h"
#include "game/board/mp5board.h"

/* w02 space flags (MP5 masu.c MASU flag low 16 bits, this board's meaning) */
#define MB2EV_MASU_RAINBOW_MASK 0xF /* rainbow bridge 1-9 (odd/even ends), 9 = free ride */
#define MB2EV_MASU_HATENA_MASK 0x70 /* '?' event: 1 Shock-a-Lot generator, 2 rain, 3 cloud cannon, 4 seesaw */
#define MB2EV_MASU_WINDGURU_MASK 0x380 /* Wind Gondola stop 1-4 */
#define MB2EV_MASU_RAINOBJ_MASK 0xC00 /* space on a floating cloud (rain event) 1-3 */
#define MB2EV_MASU_BRIDGE_HIDDEN 0x4000 /* rainbow track node (taken out of the board's ways) */
#define MB2EV_MASU_RAIN 0x8000 /* space in the fountain basin (rain event) */
#define MB2EV_MASU_SPRING1 0x1000
#define MB2EV_MASU_SPRING2 0x2000

typedef struct MB2_Work_s {
    int mdlId[27]; //0x00
    ANIMDATA *rainbowAnim; //0x6C
    void *zenSegBuf; //0x70
    int glight; //0x74
    HuVecF lightPos; //0x78
    HuVecF lightTarget; //0x84
    GXColor lightColor; //0x90
    float lightAlpha; //0x94
    BOOL lightOnF; //0x98
    BOOL sisoF; //0x9C
    BOOL splashF; //0xA0
    int splashCnt; //0xA4
    int unkA8; //0xA8
    float windmillTime; //0xAC
    int cloudAngle[5]; //0xB0
} MB2_WORK;

/* models in mb2_Work.mdlId (w02.bin file) */
#define MB2_MDL_MAP 0 /* 1 */
#define MB2_MDL_FOUNTAIN 1 /* 7 */
#define MB2_MDL_2 2 /* 13 */
#define MB2_MDL_WINDMILL 3 /* 16 */
#define MB2_MDL_WINDGURU 4 /* 19 */
#define MB2_MDL_5 5 /* 20 */
#define MB2_MDL_6 6 /* 12 */
#define MB2_MDL_CLOUD1 7 /* 21-24 */
#define MB2_MDL_SKYCLOUD 11 /* 26 */
#define MB2_MDL_DENTYU 12 /* 2 */
#define MB2_MDL_DYNAMO 13 /* 3 */
#define MB2_MDL_METER 14 /* 4 */
#define MB2_MDL_DYNAMOFAN 15 /* 5 */
#define MB2_MDL_16 16 /* 6 */
#define MB2_MDL_SPRING1 17 /* 8 */
#define MB2_MDL_SPRING2 18 /* 8 */
#define MB2_MDL_WATER 19 /* 9 */
#define MB2_MDL_FALL1 20 /* 10 */
#define MB2_MDL_FALL2 21 /* 11 */
#define MB2_MDL_CANNON 22 /* 14 */
#define MB2_MDL_23 23 /* 15 */
#define MB2_MDL_SISOBALL 24 /* 17 */
#define MB2_MDL_SISO 25 /* 18 */
#define MB2_MDL_SKY 26 /* 25 */


#include "mp5board/mp5rainbow_vtx.inc"

static HuVecF mb2ev_Emiter1Pos = { 0.0f, 200.0f, 2150.0f };
static HuVecF mb2ev_Emiter2Pos = { -2925.0f, 1210.0f, -25.0f };
static HuVecF openingRot = { -33.0f, 0.0f, 0.0f };
static HuVecF openingOfs = { 0.0f, 1400.0f, 0.0f };
static float openingZoom = 20000.0f;
static HuVecF mapViewRot = { -78.0f, 0.0f, 0.0f };
static HuVecF mapViewPos = { 19.0f, -3.0f, 187.0f };
static float mapViewZoom = 19866.0f;

static int mb2ev_RainbowNoTbl[11] = { 0, 1, 1, 2, 2, 3, 3, 4, 4, 0, 0 };
static int mb2ev_RainbowDirTbl[11] = { 0, 1, -1, 1, -1, 1, -1, 1, -1, 1, -1 };
static HuVecF *mb2ev_RainbowVtxTbl[5] = {
    mb2ev_Rainbow1VtxTbl,
    mb2ev_Rainbow2VtxTbl,
    mb2ev_Rainbow3VtxTbl,
    mb2ev_Rainbow4VtxTbl,
    mb2ev_Rainbow5VtxTbl,
};
static int mb2ev_RainbowVtxNumTbl[5] = { 10, 20, 20, 20, 20 };
static int mb2ev_RainbowRevF[5] = { FALSE, FALSE, FALSE, FALSE, TRUE };
static float mb2ev_WindGuru2RotTbl[5] = { 0.0f, 180.0f, 90.0f, 0.0f, -90.0f };
static char *mb2ev_WindGuru2HookTbl[5] = { "hazure", "k_f3", "k_f2", "k_f1", "k_f4" };
static HuVecF mb2ev_DynamoPos = { 0.0f, 300.0f, 2150.0f };
static HuVecF mb2ev_BiriQCapsulePos = { 0.0f, 250.0f, 1650.0f };
static char *mb2ev_RainObjTbl[10] = { "suimon", "hs_a", "hs_b", "hs_c", "hs_d", "hs_e", "hs_f", "hs_g", "hs_h", "hs_i" };
static s8 mb2ev_RainNoTbl[10] = { -1, 1, 2, 3, -1, -1, -1, -1, -1, -1 };
static int mb2ev_RainSwimLenTbl[10] = { 0, 240, 60, 180, 0, 90, 0, 0, 0, 0 };
static HuVecF mb2ev_RainSwimMidPos = { -3570.0f, 1190.0f, -625.0f };
static HuVecF mb2ev_RainSwimRightPos = { -2450.0f, 1210.0f, 500.0f };
static HuVecF mb2ev_RainSwimLeftPos = { -3200.0f, 1620.0f, -250.0f };
static HuVecF mb2ev_RainSwimDefPos = { 0.0f, 0.0f, 0.0f };
static HuVecF *mb2ev_Zen2RainbowVtxTbl[3][3] = {
    { mb2ev_Zen2Rainbow1VtxTbl, mb2ev_Zen2Rainbow2VtxTbl, mb2ev_Zen2Rainbow3VtxTbl },
    { mb2ev_Zen2Rainbow4VtxTbl, mb2ev_Zen2Rainbow5VtxTbl, mb2ev_Zen2Rainbow6VtxTbl },
    { mb2ev_Zen2Rainbow7VtxTbl, mb2ev_Zen2Rainbow8VtxTbl, mb2ev_Zen2Rainbow9VtxTbl },
};
static int mb2ev_Zen2RainbowVtxNumTbl[3][3] = { { 20, 20, 20 }, { 20, 20, 20 }, { 20, 20, 20 } };
static int mb2ev_Zen2DestTbl[3][3] = { { 0, 1, 2 }, { 1, 2, 0 }, { 2, 0, 1 } };
static HuVecF mb2ev_Zen2CoinBasePos = { 0.0f, 3917.0f, -2497.0f };
static int mb2ev_TimerGameMesId = -1;
static float yajiAngleTbl[3] = { -45.0f, 0.0f, 45.0f };
static GXColor mb2ev_CoinEffColTbl[7] = {
    { 0xFF, 0x7F, 0x7F, 0xFF },
    { 0xFF, 0x7F, 0x40, 0xFF },
    { 0xFF, 0xFF, 0x7F, 0xFF },
    { 0x7F, 0xFF, 0x7F, 0xFF },
    { 0x7F, 0x7F, 0xFF, 0xFF },
    { 0x40, 0x40, 0xFF, 0xFF },
    { 0xFF, 0x7F, 0xFF, 0xFF },
};

static OMOBJ *mb2_MainObj;
static OMOBJ *mb2_CoinObj;
static OMOBJ *mb2_CoinEffObj;
static OMOBJ *mb2_SplashEffObj;
static OMOBJ *mb2_YajiObj;
static OMOBJ *mb2_RainbowObj;
static HuVecF mb2_CoinMaxDist;
static int mb2ev_TimerValue;
static int mb2ev_TimerObj;
static s16 mb2_PathValidF;
static s16 mb2_PathAllF;
static s16 mb2_PathLen;
static s16 mb2_PathMasuNo;
static u32 *mb2_SaveWorkP;
static MB2_WORK mb2_Work;

/* MP5 port: _prolog / _epilog / ObjectSetup are the board program's (mp5boards.c); Mp5RainbowCreate below calls
   MBObjectSetup's part (MP5 ObjectSetup: GWPartyFSet(TRUE); MBObjectSetup(MBNO_WORLD_2, MB2_Create, MB2_Kill)) */
static void MB2_Create(void);
static void MB2_Kill(void);
static void MB2_MainObjUpdate(OMOBJ *obj);
static void MB2_LightSet(void);
static void MB2_LightReset(void);
static int MB2Ev_MasuHatena(int playerNo);
static void MB2_Stub(void);
static int MB2Ev_MasuWalkPre(int playerNo);
static int MB2Ev_MasuWalkPost(int playerNo);
static int MB2_MasuPathCheck(s16 masuId, u32 flag, s16 *linkTbl, BOOL endF);
static void MB2Ev_Rainbow(int no, int playerNo);
static void MB2Ev_WindGuru2(int no, int playerNo);
static void MB2Ev_Thunder(int playerNo);
static void MB2Ev_Rain(int playerNo);
static void MB2Ev_Zen2(int playerNo);
static void MB2Ev_Zen4(int playerNo);
static void MB2_TimerObjUpdate(OMOBJ *obj);
static void MB2_DentyuObjFlash(OMOBJ *obj);
static void MB2_WaterSplashUpdate(OMOBJ *obj);
static s16 MB2_WindGuru2MasuNoGet(s16 masuId, int no);
static s16 MB2_RainbowMasuNoEndGet(s16 masuId);
static BOOL MB2_PathCheck(s16 masuId);
static s16 MB2_PathLenGet(s16 masuId, s16 len, s16 allF);
static s16 PathCheck(s16 masuId, s16 len);
static void MB2_CoinDispUpdate(int playerNo, int coinNum, int maxCoin);
static float MB2_AngleDiff(float a, float b);
static float MB2_AngleLerp(float a, float b, float step);
static float fn_1_BF54(float t, float a, float b);
static int MB2_MasuLinkGet(s16 masuId, s16 *linkTbl, BOOL fwdF, BOOL backF);
static HSFOBJECT *MB2_ModelObjPtrGet(HU3DMODEL *modelP, char *name);
static HSFOBJECT *objCall(HU3DMODEL *modelP, char *name, HSFOBJECT *obj);
static float MB2_BezierCalc(float t, float a, float b, float c);
static void MB2_BezierCalcV(float t, float *a, float *b, float *c, float *out);
static void MB2_HermiteCalc(float t, float *p0Coef, float *p1Coef, float *m0Coef, float *m1Coef);
static float fn_1_CEB8(float t, float p0, float p1, float p2, float p3, float d);
static void MB2_HermiteCalcV(float t, HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out);
static void MB2_CoinInit(void);
static void MB2_CoinUpdate(OMOBJ *obj);
static void MB2_CoinClose(void);
static int MB2_CoinNumGet(void);
static int MB2_CoinCreate(HuVecF *start, HuVecF *end, int time, float height);
static void MB2_CoinEffInit(void);
static void MB2_CoinEffUpdate(OMOBJ *obj);
static void MB2_CoinEffClose(void);
static int MB2_CoinEffNumGet(void);
static void MB2_CoinEffBlendModeSet(int blendMode);
static int MB2_CoinEffCreate(HuVecF pos, HuVecF vel, float scale, float speed, float gravity, GXColor color);
static int MB2_CoinEffCreateRand(HuVecF *pos, int dir, float scale, float speed, float rangeX, float rangeY, float ofsZ);
static int MB2_CoinEffCreateColRand(HuVecF *pos, int dir, float scale, float speed, float rangeX, float rangeY, float ofsZ);
static void MB2_SplashEffInit(void);
static void MB2_SplashEffUpdate(OMOBJ *obj);
static void MB2_SplashEffClose(void);
static int MB2_SplashEffNumGet(void);
static void MB2_SplashEffCreate(HuVecF *pos, HuVecF *vel, GXColor color, s16 time, int layerNo, float scale, float rotZ, float gravity);
static void MB2_SplashEffCreateRandX(HuVecF *pos, GXColor color, int layerNo, float scale);
static HU3DMODELID MB2_ParticleCreate(ANIMDATA *animP, s16 num);
static HU3DMODELID MB2_ParticleCopy(HU3DMODELID oldMdlId);
static void ParticleDraw(HU3DMODEL *modelP, Mtx *mtx);
static void MB2_YajiInit(HuVecF *pos);
static void MB2_YajiUpdate(OMOBJ *obj);
static void MB2_YajiClose(void);
static void MB2_YajiHiliteSet(int no);
static void MB2_YajiDispSet(BOOL dispF);
static void MB2_RainbowObjInit(void);
static void MB2_RainbowObjUpdate(OMOBJ *obj);
static void MB2_RainbowObjClose(void);
static int MB2_RainbowObjCreate(HuVecF *vtx, int vtxNum, BOOL revF);
static void MB2_RainbowObjAlphaSet(int no, u8 alpha);
static int MB2_RainbowObjVtxTopGet(int no, HuVecF **vtx);
static void RainbowObjDraw(HU3DMODEL *modelP, Mtx *mtx);

#define MB2_RAND7F() (0.007874016f * (frand() & 0x7F)) /* MP5 frandf-like: 0..1 in 1/127 steps */

static void MB2_Create(void)
{
    int boardNo;
    int i;

    boardNo = GWSystem.board & 0x1F; /* MP5 port: MP5 reads the board number and does not use it */
    (void)boardNo;
    HuAudSndGrpSetSet(MSM_GRP_BD2); /* MP5 15 */
    MBMasuCreate(W02_BIN_masuData);
    MBScrollInit(W02_HSF_scroll, 18000.0f, -500.0f);
    mb2_Work.mdlId[0] = MBModelCreate(W02_HSF_map, NULL, FALSE);
    MBModelAttrSet(mb2_Work.mdlId[0], HU3D_MOTATTR_LOOP);
    mb2_Work.mdlId[1] = MBModelCreate(W02_HSF_07, NULL, FALSE);
    MBModelAttrSet(mb2_Work.mdlId[1], HU3D_MOTATTR_LOOP);
    MBMotionSpeedSet(mb2_Work.mdlId[1], 0.5f);
    mb2_Work.mdlId[2] = MBModelCreate(W02_HSF_0D, NULL, FALSE);
    MBModelAttrSet(mb2_Work.mdlId[2], HU3D_MOTATTR_LOOP);
    mb2_Work.mdlId[3] = MBModelCreate(W02_HSF_10, NULL, FALSE);
    MBModelAttrSet(mb2_Work.mdlId[3], HU3D_MOTATTR_LOOP);
    mb2_Work.mdlId[4] = MBModelCreate(W02_HSF_13, NULL, FALSE);
    MBMotionSpeedSet(mb2_Work.mdlId[4], 0.05f);
    MBModelAttrSet(mb2_Work.mdlId[4], HU3D_MOTATTR_LOOP);
    mb2_Work.mdlId[5] = MBModelCreate(W02_HSF_14, NULL, FALSE);
    mb2_Work.mdlId[6] = MBModelCreate(W02_HSF_0C, NULL, FALSE);
    mb2_Work.mdlId[11] = MBModelCreate(W02_HSF_1A, NULL, FALSE);
    MBModelAttrSet(mb2_Work.mdlId[11], HU3D_MOTATTR_LOOP);
    mb2_Work.mdlId[7] = MBModelCreate(W02_HSF_15, NULL, FALSE);
    mb2_Work.mdlId[8] = MBModelCreate(W02_HSF_16, NULL, FALSE);
    mb2_Work.mdlId[9] = MBModelCreate(W02_HSF_17, NULL, FALSE);
    mb2_Work.mdlId[10] = MBModelCreate(W02_HSF_18, NULL, FALSE);
    mb2_Work.mdlId[12] = MBModelCreate(W02_HSF_02, NULL, FALSE);
    MBMotionSpeedSet(mb2_Work.mdlId[12], 0.0f);
    mb2_Work.mdlId[13] = MBModelCreate(W02_HSF_03, NULL, FALSE);
    mb2_Work.mdlId[14] = MBModelCreate(W02_HSF_04, NULL, FALSE);
    MBMotionSpeedSet(mb2_Work.mdlId[14], 0.0f);
    mb2_Work.mdlId[15] = MBModelCreate(W02_HSF_05, NULL, FALSE);
    MBModelAttrSet(mb2_Work.mdlId[15], HU3D_MOTATTR_LOOP);
    MBMotionSpeedSet(mb2_Work.mdlId[15], 0.5f);
    mb2_Work.mdlId[16] = MBModelCreate(W02_HSF_06, NULL, FALSE);
    MBModelAttrSet(mb2_Work.mdlId[16], HU3D_MOTATTR_LOOP);
    mb2_Work.mdlId[17] = MBModelCreate(W02_HSF_08, NULL, FALSE);
    MBMotionSpeedSet(mb2_Work.mdlId[17], 0.0f);
    MBModelPosSet(mb2_Work.mdlId[17], -2640.0f, 1250.0f, 900.0f);
    MBModelLayerSet(mb2_Work.mdlId[17], 2);
    mb2_Work.mdlId[18] = MBModelCreate(W02_HSF_08, NULL, TRUE);
    MBMotionSpeedSet(mb2_Work.mdlId[18], 0.0f);
    MBModelPosSet(mb2_Work.mdlId[18], -2950.0f, 1300.0f, 800.0f);
    MBModelLayerSet(mb2_Work.mdlId[18], 2);
    mb2_Work.mdlId[19] = MBModelCreate(W02_HSF_09, NULL, FALSE);
    MBModelAttrSet(mb2_Work.mdlId[19], HU3D_MOTATTR_LOOP);
    MBMotionSpeedSet(mb2_Work.mdlId[19], 0.33f);
    mb2_Work.mdlId[20] = MBModelCreate(W02_HSF_0A, NULL, FALSE);
    MBModelPosSet(mb2_Work.mdlId[20], -2930.0f, 1210.0f, 20.0f);
    MBModelRotSet(mb2_Work.mdlId[20], 0.0f, 45.0f, 0.0f);
    MBModelAttrSet(mb2_Work.mdlId[20], HU3D_MOTATTR_LOOP);
    mb2_Work.mdlId[21] = MBModelCreate(W02_HSF_0B, NULL, FALSE);
    MBModelPosSet(mb2_Work.mdlId[21], -2930.0f, 1215.0f, 20.0f);
    MBModelAttrSet(mb2_Work.mdlId[21], HU3D_MOTATTR_LOOP);
    mb2_Work.mdlId[22] = MBModelCreate(W02_HSF_0E, NULL, FALSE);
    MBMotionSpeedSet(mb2_Work.mdlId[22], 0.0f);
    MBMotionTimeSet(mb2_Work.mdlId[22], 0.0f);
    mb2_Work.mdlId[23] = MBModelCreate(W02_HSF_0F, NULL, FALSE);
    mb2_Work.mdlId[24] = MBModelCreate(W02_HSF_11, NULL, FALSE);
    MBModelRotSet(mb2_Work.mdlId[24], 0.0f, -50.0f, 0.0f);
    mb2_Work.mdlId[25] = MBModelCreate(W02_HSF_12, NULL, FALSE);
    MBMotionSpeedSet(mb2_Work.mdlId[25], 0.0f);
    mb2_Work.mdlId[26] = MBModelCreate(W02_HSF_19, NULL, FALSE);
    MBCapsuleColCreate(W02_HSF_capsuleCol);
    mb2_Work.rainbowAnim = HuSprAnimRead(HuDataReadNum(W02_ANM_rainbow, HU_MEMNUM_OVL));
    mb2_Work.zenSegBuf = NULL;
    mb2_Work.glight = -1;
    mb2_Work.lightAlpha = 1.0f;
    mb2_Work.lightOnF = TRUE;
    mb2_Work.sisoF = TRUE;
    mb2_Work.splashF = TRUE;
    mb2_Work.splashCnt = 0;
    for (i = 0; i < 5; i++) {
        mb2_Work.cloudAngle[i] = 360.0f * MB2_RAND7F();
    }
    mb2_Work.windmillTime = 0.0f;
    mb2_SaveWorkP = MBSaveWorkPGet();
    if (!_CheckFlag(FLAG_BOARD_OPENING)) {
        *mb2_SaveWorkP = (frand() & 0x7FFF) % 3;
    }
    if (*mb2_SaveWorkP == 0) {
        *mb2_SaveWorkP = (frand() & 0x7FFF) % 3;
    }
    if ((int)*mb2_SaveWorkP < 1) {
        *mb2_SaveWorkP = 1;
    } else if ((int)*mb2_SaveWorkP > 3) {
        *mb2_SaveWorkP = 3;
    }
    MB2_SplashEffInit();
    HuDataDirClose(W02_BIN_masuData);
    MBBranchFlagSet(MB2EV_MASU_BRIDGE_HIDDEN);
    MBLightHookSet(MB2_LightSet, MB2_LightReset);
    MBMasuWalkPreHookSet(MB2Ev_MasuWalkPre);
    MBMasuWalkPostHookSet(MB2Ev_MasuWalkPost);
    MBMasuHatenaHookSet(MB2Ev_MasuHatena);
    MBMasuPathCheckHookSet(MB2_MasuPathCheck);
    HuDataDirRead(DATA_capsule);
    mb2_MainObj = MBAddObj(32768, 0, 0, MB2_MainObjUpdate);
    MBAudFXEmiterCreate(MSM_SE_BD2_09, &mb2ev_Emiter1Pos, FALSE);
    MBAudFXEmiterCreate(MSM_SE_BD2_19, &mb2ev_Emiter2Pos, FALSE);
    MBOpeningViewSet(&openingRot, &openingOfs, openingZoom);
    MBMapViewCameraSet(&mapViewRot, &mapViewPos, mapViewZoom);
}

static void MB2_Kill(void)
{
    mb2_MainObj = NULL;
    if (mb2_Work.rainbowAnim != NULL) {
        HuSprAnimKill(mb2_Work.rainbowAnim);
    }
    mb2_Work.rainbowAnim = NULL;
    if (mb2_Work.zenSegBuf != NULL) {
        HuMemDirectFree(mb2_Work.zenSegBuf);
    }
    mb2_Work.zenSegBuf = NULL;
    MB2_CoinClose();
    MB2_CoinEffClose();
    MB2_YajiClose();
    MB2_RainbowObjClose();
    MB2_SplashEffClose();
}

static void MB2_MainObjUpdate(OMOBJ *obj)
{
    HuVecF pos;
    HuVecF vel;
    GXColor color;
    float speed;
    Mtx mtx;
    MBCAMERA *cameraP;
    HSFOBJECT *cloudObj;
    float scaleX, scaleY, scaleZ;
    float colorOfs;
    float ofs;
    int layerNo;
    int i;

    if (MBKillCheck() || mb2_MainObj == NULL) {
        omDelObj(mbObjMan, mb2_MainObj);
        mb2_MainObj = NULL;
        return;
    }
    cameraP = MBCameraGet();
    (void)cameraP;
    for (i = 0; i < 4; i++) {
        mb2_Work.cloudAngle[i] += ((frand() & 0x7FFF) % 3) + 1;
        scaleX = 1.0 + (0.01 * sind(mb2_Work.cloudAngle[i]));
        scaleY = 1.0 + (0.0025 * sind(mb2_Work.cloudAngle[i]));
        scaleZ = 1.0 + (0.01 * sind(mb2_Work.cloudAngle[i]));
        MBModelScaleSet(mb2_Work.mdlId[MB2_MDL_CLOUD1 + i], scaleX, scaleY, scaleZ);
    }
    mb2_Work.cloudAngle[4] += ((frand() & 0x7FFF) % 3) + 1;
    scaleX = 1.0 + (0.01 * sind(mb2_Work.cloudAngle[4]));
    scaleY = 1.0 + (0.0025 * sind(mb2_Work.cloudAngle[4]));
    scaleZ = 1.0 + (0.01 * sind(mb2_Work.cloudAngle[4]));
    cloudObj = MB2_ModelObjPtrGet(&Hu3DData[MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SKY])], "s_cloud00");
    if (cloudObj != NULL) {
        cloudObj->mesh.base.scale.x = scaleX;
        cloudObj->mesh.base.scale.y = scaleY;
        cloudObj->mesh.base.scale.z = scaleZ;
    }
    if (mb2_Work.glight != -1) {
        if (mb2_Work.lightOnF) {
            if (mb2_Work.lightAlpha < 1.0f) {
                if ((mb2_Work.lightAlpha += 0.03f) > 1.0f) {
                    mb2_Work.lightAlpha = 1.0f;
                }
            }
        } else if (mb2_Work.lightAlpha > 0.0f) {
            if ((mb2_Work.lightAlpha -= 0.03f) < 0.0f) {
                mb2_Work.lightAlpha = 0.0f;
            }
        }
        mb2_Work.lightColor.r = mb2_Work.lightColor.g = mb2_Work.lightColor.b = mb2_Work.lightColor.a = 255.0f * mb2_Work.lightAlpha;
        Hu3DGLightColorSet(mb2_Work.glight, mb2_Work.lightColor.r, mb2_Work.lightColor.g, mb2_Work.lightColor.b, mb2_Work.lightColor.a); /* MP5 port: MP4 takes the parts */
    }
    if (mb2_Work.sisoF) {
        Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof2", mtx);
        MBModelPosSet(mb2_Work.mdlId[MB2_MDL_SISOBALL], mtx[0][3], mtx[1][3], mtx[2][3]);
    }
    if (mb2_Work.splashF) {
        for (i = 0; i < 3; i++) {
            ofs = 0.5f - MB2_RAND7F();
            pos.x = -2925.0 + (1.5 * (100.0 * (ofs * sind(-45.0))));
            pos.y = 1210.0f + (0.25f * (100.0f * (0.5f - MB2_RAND7F())));
            pos.z = -25.0 + (1.5 * (100.0 * (ofs * cosd(-45.0))));
            vel.x = vel.y = vel.z = 0.0f;
            colorOfs = 64.0f * MB2_RAND7F();
            color.r = 170.0f + colorOfs;
            color.g = 170.0f + colorOfs;
            color.b = 190.0f + colorOfs;
            color.a = 64.0f + (63.0f * MB2_RAND7F());
            if (frand() & 1) {
                speed = 0.1f;
            } else {
                speed = -0.1f;
            }
            (void)speed;
            (void)vel;
            if (i < 2 || (++mb2_Work.splashCnt & 1) != 0) {
                if (i < 2) {
                    layerNo = 0;
                } else {
                    layerNo = 1;
                }
                MB2_SplashEffCreateRandX(&pos, color, layerNo, 1.0f);
            }
        }
    }
    if (mb2_Work.mdlId[MB2_MDL_WINDMILL] != -1) {
        if (mb2_Work.windmillTime > 10.0f && MBMotionTimeGet(mb2_Work.mdlId[MB2_MDL_WINDMILL]) < 10.0f) {
            /* MP5 has a test here with nothing in it */
        }
        mb2_Work.windmillTime = MBMotionTimeGet(mb2_Work.mdlId[MB2_MDL_WINDMILL]);
    }
    if (MBMotionSpeedGet(mb2_Work.mdlId[MB2_MDL_SPRING1]) > 0.0f && MBMotionEndCheck(mb2_Work.mdlId[MB2_MDL_SPRING1])) {
        MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_SPRING1], 0.0f);
        MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_SPRING1], 0.0f);
    }
    if (MBMotionSpeedGet(mb2_Work.mdlId[MB2_MDL_SPRING2]) > 0.0f && MBMotionEndCheck(mb2_Work.mdlId[MB2_MDL_SPRING2])) {
        MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_SPRING2], 0.0f);
        MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_SPRING2], 0.0f);
    }
}

static void MB2_LightSet(void)
{
    Hu3DShadowCreate(45.0f, 1000.0f, 250000.0f);
    Hu3DShadowTPLvlSet(0.3f);
    Hu3DBGColorSet(255, 255, 255);
    mb2_Work.lightPos.x = -3700.0f;
    mb2_Work.lightPos.y = 18100.0f;
    mb2_Work.lightPos.z = 21300.0f;
    mb2_Work.lightTarget.x = 3700.0f;
    mb2_Work.lightTarget.y = -18100.0f;
    mb2_Work.lightTarget.z = -21300.0f;
    mb2_Work.lightColor.r = 255;
    mb2_Work.lightColor.g = 255;
    mb2_Work.lightColor.b = 255;
    mb2_Work.glight = Hu3DGLightCreateV(&mb2_Work.lightPos, &mb2_Work.lightTarget, &mb2_Work.lightColor);
    Hu3DGLightInfinitytSet(mb2_Work.glight);
}

static void MB2_LightReset(void)
{
}

static int MB2Ev_MasuHatena(int playerNo)
{
    u32 flag = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr)->flag;

    if (flag & MB2EV_MASU_HATENA_MASK) {
        switch ((flag & MB2EV_MASU_HATENA_MASK) >> 4) {
            case 1:
                MB2Ev_Thunder(playerNo);
                break;
            case 2:
                MB2Ev_Rain(playerNo);
                break;
            case 3:
                MB2Ev_Zen2(playerNo);
                break;
            case 4:
                MB2Ev_Zen4(playerNo);
                break;
        }
    }
    if (flag & MB2EV_MASU_WINDGURU_MASK) {
        MB2Ev_WindGuru2((flag & MB2EV_MASU_WINDGURU_MASK) >> 7, playerNo);
    }
    return 0; /* MP5 port: MP5's hook returns nothing (void) */
}

static void MB2_Stub(void)
{
}

static int MB2Ev_MasuWalkPre(int playerNo)
{
    return 0; /* MP5 port: MP5's hook returns nothing (void) */
}

static int MB2Ev_MasuWalkPost(int playerNo)
{
    u32 flag = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr)->flag;

    if (flag & MB2EV_MASU_SPRING1) {
        HuAudFXPlay(MSM_SE_BD2_08);
        MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_SPRING1], 0.0f);
        MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_SPRING1], 1.0f);
    }
    if (flag & MB2EV_MASU_SPRING2) {
        HuAudFXPlay(MSM_SE_BD2_08);
        MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_SPRING2], 0.0f);
        MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_SPRING2], 1.0f);
    }
    if (flag & MB2EV_MASU_RAINBOW_MASK) {
        MB2Ev_Rainbow(flag & MB2EV_MASU_RAINBOW_MASK, playerNo);
    }
    return FALSE;
}

static int MB2_MasuPathCheck(s16 masuId, u32 flag, s16 *linkTbl, BOOL endF)
{
    MASU *masuP;
    s16 endMasu;
    int linkNum;
    int i;
    s8 playerNo;

    if (flag & MB2EV_MASU_RAINBOW_MASK) {
        endMasu = MB2_RainbowMasuNoEndGet(masuId);
        if (endMasu == -1) {
            return -1;
        }
        masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
        for (linkNum = 0, i = 0; i < masuP->linkNum; i++) {
            if ((MBMasuFlagGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]) & (MBBranchFlagGet() | MASU_FLAG_BLOCKL | MASU_FLAG_BLOCKR)) == 0) {
                linkTbl[linkNum++] = masuP->linkTbl[i];
            }
        }
        playerNo = GWSystem.player_curr;
        if (playerNo < 0) {
            playerNo = 0;
        }
        if (MBPlayerCoinGet(playerNo) <= 5 || endF) {
            linkTbl[linkNum++] = endMasu;
        }
        return linkNum;
    }
    return -1;
}

/* rainbow bridge (spaces with flag & 0xF): pay 5 coins (9 = free) and ride the rainbow to the other end */
static void MB2Ev_Rainbow(int no, int playerNo)
{
    HuVecF start;
    HuVecF end;
    HuVecF dir;
    HuVecF rot;
    HuVecF effPos;
    HuVecF *vtx;
    MASU *masuP;
    float len;
    float t;
    float rotY;
    float speed;
    s16 masuId;
    s16 endMasu;
    s16 lenNow;
    s16 lenEnd;
    int rainbowNo;
    int rainbowId;
    int choice;
    int stepNum;
    int i;
    int j;
    int comLen;
    BOOL rideF;

    rideF = FALSE;
    if (no <= 0 || no > 10) {
        return;
    }
    if (no == 10) {
        return;
    }
    masuId = GWPlayer[playerNo].space_curr;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    (void)masuP;
    rainbowNo = mb2ev_RainbowNoTbl[no];
    endMasu = MB2_RainbowMasuNoEndGet(masuId);
    if (endMasu == -1) {
        return;
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    MB2_RainbowObjInit();
    rainbowId = MB2_RainbowObjCreate(mb2ev_RainbowVtxTbl[rainbowNo], mb2ev_RainbowVtxNumTbl[rainbowNo], mb2ev_RainbowRevF[rainbowNo]);
    MB2_RainbowObjAlphaSet(rainbowId, 0);
    MB2_CoinEffInit();
    MBWalkNumDispSet(playerNo, FALSE);
    MBCameraFocusPlayerSet(playerNo);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    do {
        if (no == 9) {
            choice = 0;
            break;
        }
        MBAudFXPlay(MSM_SE_GUIDE_56);
        MBWinCreateChoice(MBWIN_TYPE_TALKCHOICE, MESS_BOARD_W02_RAINBOW_CHOICE, HUWIN_SPEAKER_NONE, 0);
        MBTopWinAttrSet(HUWIN_ATTR_NOCANCEL);
        if (MBPlayerCoinGet(playerNo) < 5) {
            MBTopWinChoiceDisable(0);
        }
        if (GWPlayer[playerNo].com) {
            comLen = (GWPlayer[playerNo].diff + 1) * 10;
            lenNow = MB2_PathLenGet(masuId, comLen, TRUE);
            lenEnd = MB2_PathLenGet(endMasu, comLen, TRUE);
            if (MBPlayerCoinGet(playerNo) < 5) {
                choice = 1;
            } else if (lenNow == -1 && lenEnd == -1) {
                if (MB2_PathCheck(masuId)) {
                    choice = 1;
                } else if (MB2_PathCheck(endMasu)) {
                    choice = 0;
                } else {
                    t = 0.6f + (0.4f * (GWPlayer[playerNo].diff / 3.0f));
                    if (MB2_RAND7F() <= t) {
                        choice = 0;
                    } else {
                        choice = 1;
                    }
                }
            } else if (lenNow != -1 && lenEnd != -1) {
                if (lenEnd < lenNow) {
                    choice = 0;
                } else {
                    choice = 1;
                }
            } else if (lenEnd != -1) {
                choice = 0;
            } else {
                choice = 1;
            }
            if (MBPlayerCoinGet(playerNo) >= 10) {
                if (choice == 0) {
                    MBComChoiceSetUp();
                } else {
                    MBComChoiceSetDown();
                }
            } else {
                MBComChoiceSetUp();
            }
        }
        MBTopWinWait();
        choice = MBWinLastChoiceGet();
        MBTopWinKill();
        if (choice == 2) {
            MBScrollExec(playerNo);
            MBStatusDispSetAll(TRUE);
        }
    } while (choice == 2);
    if (choice == 0) {
        if (no != 9) {
            MBCoinAddExec(playerNo, -5);
        }
        HuAudFXPlay(MSM_SE_BD2_01);
        for (i = 0; i < 30.0f; i++) {
            MB2_RainbowObjAlphaSet(rainbowId, 255.0f * (i / 30.0f));
            HuPrcVSleep();
        }
        MB2_RainbowObjAlphaSet(rainbowId, 255);
        MBPlayerPosFixEvent(playerNo, endMasu, FALSE);
        vtx = mb2ev_RainbowVtxTbl[rainbowNo];
        for (len = 0.0f, i = 1; i < mb2ev_RainbowVtxNumTbl[rainbowNo]; i++) {
            VECSubtract(&vtx[i - 1], &vtx[i], &dir);
            len += VECMag(&dir);
        }
        (void)(int)(len / 20.0f); /* MP5 computes this (into a stack slot) and does not use it */
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_RUN, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        if (mb2ev_RainbowDirTbl[no] > 0) {
            MBPlayerPosGet(playerNo, &start);
            end = vtx[0];
            VECSubtract(&end, &start, &dir);
            stepNum = VECMag(&dir) / 20.0f;
            for (i = 0; i < stepNum; i++) {
                VECSubtract(&end, &start, &dir);
                VECScale(&dir, &dir, (float)i / stepNum);
                VECAdd(&start, &dir, &dir);
                MBPlayerPosSetV(playerNo, &dir);
                VECSubtract(&end, &start, &dir);
                MBPlayerRotGet(playerNo, &rot);
                rot.y = atan2d(dir.x, dir.z);
                MBPlayerRotSetV(playerNo, &rot);
                HuPrcVSleep();
            }
            MBPlayerPosSetV(playerNo, &end);
            for (i = 0; i < mb2ev_RainbowVtxNumTbl[rainbowNo] - 1; i++) {
                MBPlayerPosGet(playerNo, &start);
                end = vtx[i + 1];
                VECSubtract(&end, &start, &dir);
                stepNum = VECMag(&dir) / 20.0f;
                MBPlayerRotGet(playerNo, &rot);
                VECSubtract(&end, &start, &dir);
                rotY = atan2d(dir.x, dir.z);
                for (j = 0; j < stepNum; j++) {
                    t = (float)j / stepNum;
                    VECSubtract(&end, &start, &dir);
                    VECScale(&dir, &dir, t);
                    VECAdd(&start, &dir, &dir);
                    MBPlayerPosSetV(playerNo, &dir);
                    rot.y = fn_1_BF54(t, rot.y, rotY);
                    MBPlayerRotSet(playerNo, 0.0f, rot.y, 0.0f);
                    MBPlayerPosGet(playerNo, &dir);
                    effPos = dir;
                    speed = 0.016666668f * (0.5f + (0.3f * MB2_RAND7F()));
                    MB2_CoinEffCreateColRand(&effPos, 2, 100.0f * (0.2f + (0.1f * MB2_RAND7F())), speed, 150.0f, 100.0f, 0.0f);
                    HuPrcVSleep();
                }
                MBPlayerPosSetV(playerNo, &end);
                MBPlayerRotSet(playerNo, 0.0f, rotY, 0.0f);
            }
        } else {
            MBPlayerPosGet(playerNo, &start);
            end = vtx[mb2ev_RainbowVtxNumTbl[rainbowNo] - 1];
            VECSubtract(&end, &start, &dir);
            stepNum = VECMag(&dir) / 20.0f;
            for (i = 0; i < stepNum; i++) {
                VECSubtract(&end, &start, &dir);
                VECScale(&dir, &dir, (float)i / stepNum);
                VECAdd(&start, &dir, &dir);
                MBPlayerPosSetV(playerNo, &dir);
                VECSubtract(&end, &start, &dir);
                MBPlayerRotGet(playerNo, &rot);
                rot.y = atan2d(dir.x, dir.z);
                MBPlayerRotSetV(playerNo, &rot);
                HuPrcVSleep();
            }
            MBPlayerPosSetV(playerNo, &end);
            for (i = mb2ev_RainbowVtxNumTbl[rainbowNo] - 1; i > 0; i--) {
                MBPlayerPosGet(playerNo, &start);
                end = vtx[i - 1];
                VECSubtract(&end, &start, &dir);
                stepNum = VECMag(&dir) / 20.0f;
                MBPlayerRotGet(playerNo, &rot);
                VECSubtract(&end, &start, &dir);
                rotY = atan2d(dir.x, dir.z);
                for (j = 0; j < stepNum; j++) {
                    t = (float)j / stepNum;
                    VECSubtract(&end, &start, &dir);
                    VECScale(&dir, &dir, t);
                    VECAdd(&start, &dir, &dir);
                    MBPlayerPosSetV(playerNo, &dir);
                    rot.y = fn_1_BF54(t, rot.y, rotY);
                    MBPlayerRotSet(playerNo, 0.0f, rot.y, 0.0f);
                    MBPlayerPosGet(playerNo, &dir);
                    effPos = dir;
                    speed = 0.016666668f * (0.5f + (0.3f * MB2_RAND7F()));
                    MB2_CoinEffCreateColRand(&effPos, 2, 100.0f * (0.3f + (0.1f * MB2_RAND7F())), speed, 150.0f, 100.0f, 0.0f);
                    HuPrcVSleep();
                }
                MBPlayerPosSetV(playerNo, &end);
                MBPlayerRotSet(playerNo, 0.0f, rotY, 0.0f);
            }
        }
        MBPlayerPosGet(playerNo, &start);
        MBMasuPosGet(MASU_LAYER_DEFAULT, endMasu, &end);
        VECSubtract(&end, &start, &dir);
        stepNum = VECMag(&dir) / 20.0f;
        for (i = 0; i < stepNum; i++) {
            VECSubtract(&end, &start, &dir);
            VECScale(&dir, &dir, (float)i / stepNum);
            VECAdd(&start, &dir, &dir);
            MBPlayerPosSetV(playerNo, &dir);
            VECSubtract(&end, &start, &dir);
            MBPlayerRotGet(playerNo, &rot);
            rot.y = atan2d(dir.x, dir.z);
            MBPlayerRotSetV(playerNo, &rot);
            HuPrcVSleep();
        }
        MBPlayerPosSetV(playerNo, &end);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        GWPlayer[playerNo].space_curr = endMasu;
        for (i = 0; i < 60.0f; i++) {
            MB2_RainbowObjAlphaSet(rainbowId, 255.0f * (1.0f - (i / 60.0f)));
            HuPrcVSleep();
        }
        MB2_RainbowObjAlphaSet(rainbowId, 0);
        rideF = TRUE;
    }
    (void)rideF;
    MB2_RainbowObjClose();
    MB2_CoinEffClose();
    MBWalkNumDispSet(playerNo, TRUE);
}

/* Wind Gondola stop (flag & 0x380 = stop 1-4): ride the windmill gondola to the next stop */
static void MB2Ev_WindGuru2(int no, int playerNo)
{
    HuVecF start;
    HuVecF end;
    HuVecF dir;
    HuVecF rot;
    Mtx hookMtx;
    MASU *masuP;
    float timeStart;
    float time;
    float quarter;
    float timeEnd;
    float t;
    float speed;
    s16 masuId;
    s16 destMasu;
    s16 lenNow;
    s16 lenDest;
    int choice;
    int linkNum;
    int quarterNum;
    int hookNo;
    int comLen;
    int i;

    masuId = GWPlayer[playerNo].space_curr;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    if (no <= 0 || no > 4) {
        return;
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    MBWalkNumDispSet(playerNo, FALSE);
    MBCameraFocusPlayerSet(playerNo);
    MBPlayerRotateStart(playerNo, mb2ev_WindGuru2RotTbl[no], 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    do {
        for (linkNum = 0, i = 0; i < masuP->linkNum; i++) {
            if ((MBMasuFlagGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]) & (MBBranchFlagGet() | MASU_FLAG_BLOCKL | MASU_FLAG_BLOCKR)) == 0) {
                linkNum++;
            }
        }
        if (linkNum <= 0) {
            choice = 0;
            break;
        }
        MBAudFXPlay(MSM_SE_GUIDE_56);
        MBWinCreateChoice(MBWIN_TYPE_TALKCHOICE, MESS_BOARD_W02_WINDGURU_CHOICE, HUWIN_SPEAKER_NONE, 0);
        MBTopWinAttrSet(HUWIN_ATTR_NOCANCEL);
        if (GWPlayer[playerNo].com) {
            destMasu = MB2_WindGuru2MasuNoGet(masuId, -1);
            comLen = (GWPlayer[playerNo].diff + 1) * 10;
            lenNow = MB2_PathLenGet(masuId, comLen, TRUE);
            lenDest = MB2_PathLenGet(destMasu, comLen, TRUE);
            if (lenNow == -1 && lenDest == -1) {
                if (MB2_PathCheck(masuId)) {
                    MBComChoiceSetDown();
                } else if (MB2_PathCheck(destMasu)) {
                    MBComChoiceSetUp();
                } else if (frand() & 1) {
                    MBComChoiceSetUp();
                } else {
                    MBComChoiceSetDown();
                }
            } else if (lenNow != -1 && lenDest != -1) {
                if (lenDest < lenNow) {
                    MBComChoiceSetUp();
                } else {
                    MBComChoiceSetDown();
                }
            } else if (lenDest != -1) {
                MBComChoiceSetUp();
            } else {
                MBComChoiceSetDown();
            }
        }
        MBTopWinWait();
        choice = MBWinLastChoiceGet();
        MBTopWinKill();
        if (choice == 2) {
            MBScrollExec(playerNo);
            MBStatusDispSetAll(TRUE);
        }
    } while (choice == 2);
    if (choice == 0) {
        quarterNum = *mb2_SaveWorkP;
        *mb2_SaveWorkP = ((frand() & 0x7FFF) % 3) + 1;
        timeStart = MBMotionTimeGet(mb2_Work.mdlId[MB2_MDL_WINDGURU]);
        quarter = 0.25f * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_WINDGURU]);
        for (i = 0; i < 4; i++) {
            if (timeStart < i * quarter) {
                break;
            }
        }
        if (i >= 4) {
            i = 0;
            timeEnd = 4.0f * quarter;
        } else {
            timeEnd = i * quarter;
        }
        do {
            HuPrcVSleep();
            time = MBMotionTimeGet(mb2_Work.mdlId[MB2_MDL_WINDGURU]);
        } while (time < timeEnd && time >= timeStart);
        hookNo = no - i;
        if (hookNo < 1) {
            hookNo += 4;
        }
        MBPlayerPosGet(playerNo, &start);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        for (i = 0; i < 24.0f; i++) {
            t = i / 24.0f;
            Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_WINDGURU]), mb2ev_WindGuru2HookTbl[hookNo], hookMtx);
            end.x = hookMtx[0][3];
            end.y = hookMtx[1][3];
            end.z = hookMtx[2][3];
            VECSubtract(&end, &start, &dir);
            VECScale(&dir, &dir, t);
            VECAdd(&start, &dir, &dir);
            dir.y += 300.0 * sind(180.0f * t);
            MBPlayerPosSetV(playerNo, &dir);
            MBPlayerRotGet(playerNo, &rot);
            VECSubtract(&end, &start, &dir);
            rot.y = atan2d(dir.x, dir.z);
            MBPlayerRotSetV(playerNo, &rot);
            HuPrcVSleep();
        }
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        MBMotionTimeGet(mb2_Work.mdlId[MB2_MDL_WINDGURU]);
        timeEnd = 0.25f * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_WINDGURU]) * quarterNum;
        speed = MBMotionSpeedGet(mb2_Work.mdlId[MB2_MDL_WINDGURU]);
        for (time = 24.0f * speed; time < timeEnd; time += speed) {
            Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_WINDGURU]), mb2ev_WindGuru2HookTbl[hookNo], hookMtx);
            end.x = hookMtx[0][3];
            end.y = hookMtx[1][3];
            end.z = hookMtx[2][3];
            MBPlayerPosSetV(playerNo, &end);
            HuPrcVSleep();
        }
        destMasu = MB2_WindGuru2MasuNoGet(masuId, quarterNum);
        MBPlayerPosFixEvent(playerNo, destMasu, FALSE);
        MBPlayerPosGet(playerNo, &start);
        MBMasuPosGet(MASU_LAYER_DEFAULT, destMasu, &end);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        for (i = 0; i < 24.0f; i++) {
            t = i / 24.0f;
            VECSubtract(&end, &start, &dir);
            VECScale(&dir, &dir, t);
            VECAdd(&start, &dir, &dir);
            dir.y += 300.0 * sind(180.0f * t);
            MBPlayerPosSetV(playerNo, &dir);
            MBPlayerRotGet(playerNo, &rot);
            VECSubtract(&end, &start, &dir);
            rot.y = atan2d(dir.x, dir.z);
            MBPlayerRotSetV(playerNo, &rot);
            HuPrcVSleep();
        }
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        GWPlayer[playerNo].space_curr = destMasu;
    }
    MBWalkNumDispSet(playerNo, TRUE);
}

/* Shock-a-Lot generator ('?' event 1): mash A for 10 seconds; the power gives capsules (MP5 BiriQ) */
static void MB2Ev_Thunder(int playerNo)
{
    HuVecF playerPos;
    HuVecF dynamoPos;
    HuVecF guidePos;
    HuVecF cameraRot;
    HuVecF rot;
    HuVecF pos;
    HuVecF capsuleStart;
    HuVecF capsuleMid;
    HuVecF capsuleEnd;
    MBCAMERA *cameraP;
    MASU *masuP;
    HU3DMODEL *modelP;
    HSFOBJECT *dynamoObj;
    OMOBJ *flashObj;
    float cameraZoom;
    float power;
    float spin;
    float speed;
    float t;
    float scale;
    float wave;
    MBMODELID guideMdlId;
    MBMODELID capsuleMdlId;
    s16 masuId;
    int capsuleNo;
    int choice;
    int seNo;
    int seTimer;
    int motNo;
    int comTimer;
    int capsuleNum;
    int capsuleRoom;
    int capsuleMax;
    int i;
    int j;

    power = 0.0f; /* MP5 port: MP5 never sets f30 before the first press (it holds the caller's value), the power
                     starts from that and is kept in 0..1; 0 is what it means */
    masuId = GWPlayer[playerNo].space_curr;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    (void)masuP;
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    MB2_CoinInit();
    MB2_CoinEffInit();
    cameraP = MBCameraGet();
    cameraRot = cameraP->rot;
    cameraZoom = cameraP->zoom;
    (void)cameraZoom;
    MBPlayerRotateStart(playerNo, 180, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBDataAsyncWait(MBDataDirReadAsync(DATA_guide));
    MBPlayerPosGet(playerNo, &playerPos);
    guidePos = playerPos;
    guidePos.z -= 400.0f;
    guidePos.y += 200.0f;
    guideMdlId = MBGuideCreateFlag(MB_GUIDE_TERL, &guidePos, FALSE, TRUE, TRUE, FALSE);
    MBModelLayerSet(guideMdlId, 2);
    HuDataDirClose(DATA_guide);
    capsuleMax = MBPlayerCapsuleMaxGet();
    if (MBPlayerCapsuleNumGet(playerNo) < capsuleMax) {
        MBAudFXPlay(MSM_SE_GUIDE_56);
        MBWinCreateChoice(MBWIN_TYPE_TALKCHOICE, MESS_BOARD_W02_THUNDER_CHOICE, HUWIN_SPEAKER_NONE, 0);
        MBTopWinAttrSet(HUWIN_ATTR_NOCANCEL);
        if (GWPlayer[playerNo].com) {
            MBComChoiceSetUp();
        }
        MBTopWinWait();
        choice = MBWinLastChoiceGet();
        MBTopWinKill();
    } else {
        MBWinCreate(MBWIN_TYPE_TALKEVENT, MESS_BOARD_W02_CAPSULE_MAX, HUWIN_SPEAKER_NONE);
        MBTopWinWait();
        MBTopWinKill();
        choice = 1;
    }
    if (choice == 1) {
        MB2_CoinClose();
        MB2_CoinEffClose();
        MBGuideEnd(guideMdlId);
        return;
    }
    MBPlayerPosGet(playerNo, &playerPos);
    dynamoPos = mb2ev_DynamoPos;
    mb2_Work.lightOnF = FALSE;
    rot.x = cameraRot.x;
    rot.y = cameraRot.y - 30.0f;
    rot.z = cameraRot.z;
    MBCameraModelViewSet(MBPlayerModelGet(playerNo), &rot, NULL, 3000.0f, -1.0f, 42);
    MBCameraMotionWait();
    for (i = 0; i < 60.0f; i++) {
        guidePos.y = (200.0f + playerPos.y) + (3.0 * (100.0 * sind(90.0f * (i / 60.0f))));
        MBGuideMdlPosSetV(guideMdlId, &guidePos);
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i <= 24.0f; i++) {
        t = i / 24.0f;
        VECSubtract(&dynamoPos, &playerPos, &pos);
        VECScale(&pos, &pos, t);
        VECAdd(&playerPos, &pos, &pos);
        pos.y += 200.0 * sind(180.0f * t);
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    motNo = MB_PLAYER_MOT_IDLE;
    MBWinCreate(MBWIN_TYPE_TALKEVENT, MESS_BOARD_W02_THUNDER_INST, HUWIN_SPEAKER_NONE);
    MBTopWinWait();
    MBTopWinKill();
    MBWinCreateHelp(MESS_BOARD_W02_THUNDER_HELP);
    modelP = &Hu3DData[MBModelIdGet(mb2_Work.mdlId[MB2_MDL_DYNAMO])];
    dynamoObj = MB2_ModelObjPtrGet(modelP, "dynamo");
    seNo = -1;
    seTimer = 0;
    omAddObjEx(mbObjMan, 32768, 0, 0, -1, MB2_TimerObjUpdate);
    mb2ev_TimerObj = 600;
    mb2ev_TimerValue = 600;
    comTimer = 0;
    while (mb2ev_TimerObj > 0) {
        if (GWPlayer[playerNo].com) {
            if (--comTimer <= 0) {
                comTimer = (8 - (GWPlayer[playerNo].diff * 2)) + (0.01f * (60.0f * MB2_RAND7F()));
                if (comTimer < 2) {
                    comTimer = 2;
                }
                power += 0.02f;
            }
        } else if (HuPadBtnDown[GWPlayer[playerNo].port] & PAD_BUTTON_A) {
            power += 0.02f;
        }
        if (power > 0.0f) {
            power -= 0.0015f;
            if (power < 0.0f) {
                power = 0.0f;
            }
        }
        if (power > 1.0f) {
            power = 1.0f;
        }
        if (seNo == -1 && power > 0.0f) {
            seNo = HuAudFXPlay(MSM_SE_BD2_04);
        } else if (seNo != -1 && power <= 0.0f) {
            HuAudFXStop(seNo);
            seNo = -1;
        } else if (seNo != -1) {
            HuAudFXPitchSet(seNo, 8191.0f * power);
        }
        MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_DYNAMOFAN], 0.5f + power);
        if (power > 0.0f) {
            if (--seTimer <= 0) {
                seTimer = (int)(20.0f * (1.0f - power)) + 3;
                HuAudFXPlay(MSM_SE_BD2_03);
            }
        }
        if (power > 0.5f) {
            spin = 1.0f;
        } else {
            spin = 2.0f * power;
        }
        if (dynamoObj != NULL) {
            if ((dynamoObj->mesh.base.rot.x += 10.0f * spin) > 360.0f) {
                dynamoObj->mesh.base.rot.x -= 360.0f;
            }
        }
        if (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) == HU3D_MOTID_NONE) {
            if (spin <= 0.0f) {
                if (motNo != MB_PLAYER_MOT_IDLE) {
                    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 24.0f, HU3D_MOTATTR_LOOP);
                    motNo = MB_PLAYER_MOT_IDLE;
                }
            } else if (spin < 0.3f) {
                if (motNo != MB_PLAYER_MOT_WALK) {
                    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_WALK, 0.0f, 40.0f, HU3D_MOTATTR_LOOP);
                    motNo = MB_PLAYER_MOT_WALK;
                }
                speed = 5.0f * power;
                if (speed < 0.5f) {
                    speed = 0.5f;
                } else if (speed > 1.0f) {
                    speed = 1.0f;
                }
                MBPlayerMotionSpeedSet(playerNo, speed);
            } else {
                if (motNo != MB_PLAYER_MOT_RUN) {
                    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_RUN, 0.0f, 40.0f, HU3D_MOTATTR_LOOP);
                    motNo = MB_PLAYER_MOT_RUN;
                }
                speed = 5.0f * (power - 0.3f);
                if (speed < 0.75f) {
                    speed = 0.75f;
                } else if (speed > 1.0f) {
                    speed = 1.0f;
                }
                MBPlayerMotionSpeedSet(playerNo, speed);
            }
        }
        MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_METER], power * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_METER]));
        HuPrcVSleep();
        if (power >= 1.0f) {
            break;
        }
    }
    MBTopWinKill();
    mb2ev_TimerObj = 0;
    if (seNo != -1) {
        HuAudFXStop(seNo);
    }
    if (power > 0.85) {
        power = 1.0f;
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    capsuleMax = MBPlayerCapsuleMaxGet();
    capsuleRoom = capsuleMax - MBPlayerCapsuleNumGet(playerNo);
    capsuleNum = (s16)(power * capsuleRoom);
    if (power > 0.9f) {
        capsuleNum = capsuleRoom;
    }
    if (capsuleNum > capsuleRoom) {
        capsuleNum = capsuleRoom;
    }
    if (capsuleNum > 0) {
        MBWinCreate(MBWIN_TYPE_TALKEVENT, MESS_BOARD_W02_THUNDER_REWARD, HUWIN_SPEAKER_NONE);
        MBTopWinWait();
        MBTopWinKill();
        mb2_Work.lightOnF = TRUE;
        HuAudFXPlay(MSM_SE_BD2_10);
        MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_DENTYU], 1.0f);
        do {
            HuPrcVSleep();
        } while (!MBMotionEndCheck(mb2_Work.mdlId[MB2_MDL_DENTYU]));
        HuPrcSleep(30);
        for (i = 0; i < capsuleNum; i++) {
            MBPlayerPosGet(playerNo, &capsuleEnd);
            capsuleEnd.y += 250.0f;
            capsuleStart = mb2ev_BiriQCapsulePos;
            VECSubtract(&capsuleEnd, &capsuleStart, &capsuleMid);
            VECScale(&capsuleMid, &capsuleMid, 1.2f);
            VECAdd(&capsuleMid, &capsuleStart, &capsuleMid);
            if (frand() & 1) {
                capsuleMid.x += 200.0f;
            } else {
                capsuleMid.x -= 200.0f;
            }
            capsuleMid.y += 100.0f * (1.0f + MB2_RAND7F());
            do {
                capsuleNo = MBCapsuleNextGet(-1);
            } while (capsuleNo == CAPSULE_KOOPA || capsuleNo == CAPSULE_MIRACLE);
            capsuleMdlId = MBModelCreate(MBCapsuleMdlGet(capsuleNo), NULL, FALSE);
            MBModelAttrSet(capsuleMdlId, HU3D_MOTATTR_LOOP);
            MBModelLayerSet(capsuleMdlId, 2);
            HuAudFXPlay(MSM_SE_BOARD_110);
            for (j = 0; j <= 60.0f; j++) {
                t = j / 60.0f;
                scale = sind(90.0f * t);
                MB2_BezierCalcV(t, &capsuleStart.x, &capsuleMid.x, &capsuleEnd.x, &pos.x);
                MBModelPosSetV(capsuleMdlId, &pos);
                MBModelScaleSet(capsuleMdlId, scale, scale, scale);
                HuPrcVSleep();
            }
            for (j = 0; j <= 120.0f; j++) {
                pos.y = capsuleEnd.y + (0.2f * (100.0 * sind(720.0f * (j / 120.0f))));
                MBModelPosSetV(capsuleMdlId, &pos);
                HuPrcVSleep();
            }
            capsuleStart = capsuleEnd;
            capsuleEnd.y -= 150.0f;
            HuAudFXPlay(MSM_SE_BOARD_38);
            for (j = 0; j <= 60.0f; j++) {
                t = j / 60.0f;
                scale = cosd(90.0f * t);
                VECSubtract(&capsuleEnd, &capsuleStart, &pos);
                VECScale(&pos, &pos, t);
                VECAdd(&pos, &capsuleStart, &pos);
                wave = sind(180.0f * t);
                pos.x += 200.0 * (sind(720.0f * t) * wave);
                wave = sind(180.0f * t);
                pos.z += 200.0 * (cosd(720.0f * t) * wave);
                MBModelPosSetV(capsuleMdlId, &pos);
                MBModelScaleSet(capsuleMdlId, scale, scale, scale);
                HuPrcVSleep();
            }
            MBModelDispSet(capsuleMdlId, FALSE);
            MBPlayerCapsuleAdd(playerNo, capsuleNo);
            MBWinCreate(MBWIN_TYPE_TALKEVENT, MESS_BOARD_W02_CAPSULE_GET, HUWIN_SPEAKER_NONE);
            MBTopWinInsertMesSet(MBCapsuleMesGet(capsuleNo), 0);
            MBTopWinWait();
            MBTopWinKill();
            MBModelKill(capsuleMdlId);
        }
        MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_DENTYU], -1.0f);
        do {
            HuPrcVSleep();
        } while (MBMotionTimeGet(mb2_Work.mdlId[MB2_MDL_DENTYU]) > 0.0f);
        HuAudFXPlay(MSM_SE_BD2_15);
        MBPlayerRotateStart(playerNo, 0, 15);
        while (!MBPlayerRotateCheck(playerNo)) {
            HuPrcVSleep();
        }
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINWIN, 0x1F8);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_COINWIN, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    } else {
        MBWinCreate(MBWIN_TYPE_TALKEVENT, MESS_BOARD_W02_THUNDER_WEAK, HUWIN_SPEAKER_NONE);
        MBTopWinWait();
        MBTopWinKill();
        MBPlayerRotateStart(playerNo, 0, 15);
        while (!MBPlayerRotateCheck(playerNo)) {
            HuPrcVSleep();
        }
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINLOSE, 0x200);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_COINLOSE, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    }
    flashObj = omAddObjEx(mbObjMan, 32768, 0, 0, -1, MB2_DentyuObjFlash);
    flashObj->work[0] = 1;
    flashObj->work[1] = 0;
    flashObj->work[2] = 0;
    flashObj->trans.x = power;
    do {
        do {
            HuPrcVSleep();
        } while (!MBPlayerMotionEndCheck(playerNo));
    } while (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != HU3D_MOTID_NONE);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 0; i < 30.0f; i++) {
        HuPrcVSleep();
    }
    MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_METER], power * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_METER]));
    flashObj->work[0] = 0;
    MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_DYNAMOFAN], 0.5f);
    MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_DENTYU], 0.0f);
    MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_METER], 0.0f);
    MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_METER], 0.0f);
    for (i = 0; i < 30.0f; i++) {
        /* MP5 sets these 30 times in one frame */
        MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_DENTYU], (1.0f - (i / 30.0f)) * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_DENTYU]));
    }
    MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_DENTYU], 0.0f);
    MBGuideEnd(guideMdlId);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i <= 24.0f; i++) {
        t = i / 24.0f;
        VECSubtract(&playerPos, &dynamoPos, &pos);
        VECScale(&pos, &pos, t);
        VECAdd(&dynamoPos, &pos, &pos);
        pos.y += 200.0 * sind(180.0f * t);
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    mb2_Work.lightOnF = TRUE;
    rot = cameraRot;
    MBCameraModelViewSet(MBPlayerModelGet(playerNo), &rot, NULL, 3000.0f, -1.0f, 42);
    MBCameraMotionWait();
    MB2_CoinClose();
    MB2_CoinEffClose();
    MB3MiracleGetExec(playerNo);
}

typedef struct MB2_ObjHead_s { /* MP5 copies the first 0x64 bytes of an HSFOBJECT and puts them back after */
    u8 data[0x64];
} MB2_OBJHEAD;

typedef struct MB2Ev_RainObj_s {
    HSFOBJECT *obj; //0x00
    MB2_OBJHEAD orig; //0x04
    int mdlId; //0x68
    float dist; //0x6C
    float rotSpeed; //0x70
    float ofsY; //0x74
    int masuId; //0x78
    int time; //0x7C
    int maxTime; //0x80
    int delay; //0x84
    BOOL bezierF; //0x88
    HuVecF pos; //0x8C
    HuVecF midOfs; //0x98
    HuVecF rightOfs; //0xA4
    HuVecF rot; //0xB0
    HuVecF masuPos; //0xBC
    HuVecF masuOfs; //0xC8
    int playerNum; //0xD4
    int playerNo[4]; //0xD8
    HuVecF playerOfs[4]; //0xE8
} MB2EV_RAINOBJ;

typedef struct MB2Ev_RainPlayer_s {
    int playerNo; //0x00
    int motId; //0x04
    int time; //0x08
    int maxTime; //0x0C
    float dist; //0x10
    BOOL leftF; //0x14
    BOOL landF; //0x18
    HuVecF pos; //0x1C
    HuVecF rot; //0x28
    HuVecF vel; //0x34
    HuVecF prevPos; //0x40
    HuVecF basePos; //0x4C
} MB2EV_RAINPLAYER;

typedef struct MB2Ev_RainMasu_s {
    int masuId;
    HuVecF pos;
} MB2EV_RAINMASU;

#define MB2EV_RAIN_WATER_Y 1190.0f
#define MB2_OBJ_POS(o) ((o)->mesh.base.pos)
#define MB2_OBJ_ROT(o) ((o)->mesh.base.rot)
#define MB2_HEAD_POS(h) (*(HuVecF *)&(h).data[0x1C])
#define MB2_HEAD_ROT(h) (*(HuVecF *)&(h).data[0x28])

/* rain ('?' event 2): the fountain basin drains, swimmers and the clouds drift away, everyone there falls to the start */
static void MB2Ev_Rain(int playerNo)
{
    MB2EV_RAINOBJ rainObj[10];
    MB2EV_RAINPLAYER swimPlayer[4];
    MB2EV_RAINPLAYER fallPlayer[4];
    MB2EV_RAINMASU rainMasu[3];
    Mtx mtx;
    HuVecF playerPos;
    HuVecF startPos;
    HuVecF pos;
    HuVecF ofs;
    GXColor color;
    MB2EV_RAINOBJ *objP;
    MB2EV_RAINPLAYER *rainPlayerP;
    float waterY;
    float t;
    float y;
    float colorOfs;
    float dx;
    float dz;
    float dist;
    MBMODELID focusMdlId;
    s16 masuId;
    s16 startMasu;
    int seNo;
    int motId;
    int swimNum;
    int masuNum;
    int fallNum;
    int riderNum;
    int i;
    int j;
    BOOL swimEndF;
    BOOL objEndF;

    waterY = MB2EV_RAIN_WATER_Y;
    masuId = GWPlayer[playerNo].space_curr;
    MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    MBPlayerPosGet(playerNo, &playerPos);
    startPos = playerPos;
    memset(rainObj, 0, sizeof(rainObj)); /* MP5 port: MP5 leaves objects it can't find uninitialised */
    for (objP = rainObj, riderNum = 0, i = 0; i < 10; i++, objP++) {
        objP->mdlId = mb2_Work.mdlId[MB2_MDL_FOUNTAIN];
        objP->obj = MB2_ModelObjPtrGet(&Hu3DData[MBModelIdGet(objP->mdlId)], mb2ev_RainObjTbl[i]);
        objP->masuId = -1; /* MP5 port: set before the check (see memset) */
        if (objP->obj == NULL) {
            continue;
        }
        memcpy(&objP->orig, objP->obj, sizeof(MB2_OBJHEAD));
        objP->masuId = -1;
        if (mb2ev_RainNoTbl[i] > 0) {
            for (j = 0; j <= MBMasuNumGet(MASU_LAYER_DEFAULT); j++) {
                if (MBMasuFlagGet(MASU_LAYER_DEFAULT, j) & MB2EV_MASU_RAINOBJ_MASK) {
                    if (((MBMasuFlagGet(MASU_LAYER_DEFAULT, j) & MB2EV_MASU_RAINOBJ_MASK) >> 10) == mb2ev_RainNoTbl[i]) {
                        objP->masuId = j;
                    }
                }
            }
        }
        objP->time = 0;
        objP->maxTime = 0;
        Hu3DModelObjMtxGet(MBModelIdGet(objP->mdlId), mb2ev_RainObjTbl[i], mtx);
        objP->pos.x = mtx[0][3];
        objP->pos.y = mtx[1][3];
        objP->pos.z = mtx[2][3];
        objP->rot.x = objP->rot.y = objP->rot.z = 0.0f;
        VECSubtract(&mb2ev_RainSwimMidPos, &objP->pos, &objP->midOfs);
        VECSubtract(&mb2ev_RainSwimRightPos, &objP->pos, &objP->rightOfs);
        objP->ofsY = objP->pos.y - MB2EV_RAIN_WATER_Y;
        objP->rotSpeed = 0.0f;
        VECSubtract(&mb2ev_RainSwimMidPos, &objP->pos, &ofs);
        dist = (ofs.x * ofs.x) + (ofs.z * ofs.z);
        if (dist > 0.0f) {
            dist = sqrtf(dist);
        }
        objP->dist = dist;
        objP->time = 0;
        objP->maxTime = dist / 5.0f;
        objP->delay = mb2ev_RainSwimLenTbl[i];
        if (i >= 1 && i <= 3) {
            objP->bezierF = TRUE;
        } else {
            objP->bezierF = FALSE;
        }
        if (objP->masuId != -1) {
            MBMasuPosGet(MASU_LAYER_DEFAULT, objP->masuId, &objP->masuPos);
            VECSubtract(&objP->masuPos, &objP->pos, &objP->masuOfs);
            for (objP->playerNum = 0, j = 0; j < 4; j++) {
                if (objP->masuId == GWPlayer[j].space_curr) {
                    objP->playerNo[objP->playerNum] = j;
                    MBPlayerPosGet(j, &ofs);
                    VECSubtract(&ofs, &objP->pos, &objP->playerOfs[objP->playerNum]);
                    objP->playerNum++;
                }
            }
            riderNum += objP->playerNum;
        }
    }
    for (rainPlayerP = swimPlayer, swimNum = 0, i = 0; i < 4; i++) {
        if (MBMasuFlagGet(MASU_LAYER_DEFAULT, GWPlayer[i].space_curr) & MB2EV_MASU_RAIN) {
            rainPlayerP->playerNo = i;
            rainPlayerP->motId = MBPlayerMotionCreate(i, CHARMOT_HSF_c000m1_343);
            if (masuId == GWPlayer[i].space_curr) {
                rainPlayerP->leftF = FALSE;
            } else {
                rainPlayerP->leftF = TRUE;
            }
            MBPlayerPosGet(i, &rainPlayerP->pos);
            MBPlayerRotGet(i, &rainPlayerP->rot);
            rainPlayerP->prevPos = rainPlayerP->pos;
            VECSubtract(&mb2ev_RainSwimMidPos, &rainPlayerP->pos, &ofs);
            dist = (ofs.x * ofs.x) + (ofs.z * ofs.z);
            if (dist > 0.0f) {
                dist = sqrtf(dist);
            }
            rainPlayerP->dist = dist;
            rainPlayerP->time = 0;
            rainPlayerP->maxTime = dist / 5.0f;
            rainPlayerP++;
            swimNum++;
        }
    }
    for (masuNum = 0, i = 1; i <= MBMasuNumGet(MASU_LAYER_DEFAULT); i++) {
        if ((MBMasuFlagGet(MASU_LAYER_DEFAULT, i) & MB2EV_MASU_RAIN) && masuNum < 3) {
            rainMasu[masuNum].masuId = i;
            MBMasuPosGet(MASU_LAYER_DEFAULT, i, &rainMasu[masuNum].pos);
            masuNum++;
        }
    }
    motId = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_325);
    focusMdlId = MBModelCreate(BOARD_HSF_coin, NULL, FALSE);
    MBModelDispSet(focusMdlId, FALSE);
    MBPlayerPosGet(playerNo, &ofs);
    MBModelPosSetV(focusMdlId, &ofs);
    MBCameraModelViewSet(focusMdlId, NULL, NULL, 3000.0f, -1.0f, 10);
    MBCameraMotionWait();
    mb2_Work.splashF = FALSE;
    for (i = 0; i < 60.0f; i++) {
        t = 1.0f - (i / 60.0f);
        MBModelScaleSet(mb2_Work.mdlId[MB2_MDL_FALL1], t, 1.0f, 1.0f);
        MBModelScaleSet(mb2_Work.mdlId[MB2_MDL_FALL2], t, 1.0f, t);
        HuPrcVSleep();
    }
    MBModelDispSet(mb2_Work.mdlId[MB2_MDL_FALL1], FALSE);
    MBModelDispSet(mb2_Work.mdlId[MB2_MDL_FALL2], FALSE);
    MBPlayerRotateStart(playerNo, 45, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, motId, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(60);
    HuAudFXPlay(MSM_SE_BD2_11);
    for (i = 0; i < swimNum; i++) {
        MBPlayerMotionNoSet(swimPlayer[i].playerNo, MB_PLAYER_MOT_SHOCK, HU3D_MOTATTR_NONE);
        omVibrate(swimPlayer[i].playerNo, 12, 6, 6);
    }
    seNo = HuAudFXPlay(MSM_SE_BD2_05);
    for (i = 0; i < 60.0f; i++) {
        t = i / 60.0f;
        MB2_OBJ_POS(rainObj[0].obj).y = MB2_HEAD_POS(rainObj[0].orig).y - (600.0f * t);
        for (rainPlayerP = swimPlayer, j = 0; j < swimNum; j++, rainPlayerP++) {
            y = rainPlayerP->pos.y - (600.0f * t);
            if (y <= MB2EV_RAIN_WATER_Y - 50.0f) {
                if (rainPlayerP->prevPos.y > MB2EV_RAIN_WATER_Y - 50.0f) {
                    int k;

                    MBPlayerMotionNoShiftSet(rainPlayerP->playerNo, rainPlayerP->motId, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    for (k = 0; k < 16; k++) {
                        float colorAdd;

                        pos.x = rainPlayerP->pos.x + (1.5f * (100.0f * (0.5f - MB2_RAND7F())));
                        pos.z = rainPlayerP->pos.z + (1.5f * (100.0f * (0.5f * MB2_RAND7F())));
                        pos.y = MB2EV_RAIN_WATER_Y - 50.0f;
                        colorAdd = k & 1;
                        color.r = 230.0f + colorAdd;
                        color.g = 230.0f + colorAdd;
                        color.b = 240.0f + colorAdd;
                        color.a = 32.0f + (32.0f * MB2_RAND7F());
                        MB2_SplashEffCreateRandX(&pos, color, colorAdd, 1.0f);
                    }
                    {
                        OMOBJ *obj = MBAddObj(32768, 0, 0, MB2_WaterSplashUpdate);

                        obj->work[0] = 18;
                        obj->trans.x = rainPlayerP->pos.x;
                        obj->trans.y = MB2EV_RAIN_WATER_Y - 50.0f;
                        obj->trans.z = rainPlayerP->pos.z;
                    }
                }
                y = MB2EV_RAIN_WATER_Y - 50.0f;
            }
            MBPlayerPosSet(rainPlayerP->playerNo, rainPlayerP->pos.x, y, rainPlayerP->pos.z);
            rainPlayerP->prevPos.y = y;
        }
        for (j = 0; j < masuNum; j++) {
            y = rainMasu[j].pos.y - (600.0f * t);
            MTXIdentity(mtx);
            mtx[0][3] = rainMasu[j].pos.x;
            mtx[1][3] = y;
            mtx[2][3] = rainMasu[j].pos.z;
            MBMasuMtxSet(rainMasu[j].masuId, mtx);
        }
        HuPrcVSleep();
    }
    if (seNo != -1) {
        HuAudFXStop(seNo);
    }
    MBMasuPlayerLightSet(playerNo, FALSE);
    HuAudFXPlay(MSM_SE_BD2_13);
    HuAudFXPlay(MSM_SE_BD2_12);
    objEndF = FALSE;
    swimEndF = FALSE;
    do {
        if (waterY > 1040.0f) {
            waterY -= 0.5f;
        } else {
            waterY = 1040.0f;
        }
        MBModelPosSet(mb2_Work.mdlId[MB2_MDL_WATER], 0.0f, waterY - MB2EV_RAIN_WATER_Y, 0.0f);
        for (i = 0, rainPlayerP = swimPlayer; i < swimNum; i++, rainPlayerP++) {
            t = (float)(++rainPlayerP->time) / rainPlayerP->maxTime;
            if (t > 1.0f) {
                t = 1.0f;
            }
            t = sind(90.0f * t);
            if (!rainPlayerP->leftF) {
                VECSubtract(&mb2ev_RainSwimMidPos, &rainPlayerP->pos, &pos);
                VECScale(&pos, &pos, t);
                VECAdd(&rainPlayerP->pos, &pos, &pos);
            } else {
                MB2_BezierCalcV(t, &rainPlayerP->pos.x, &mb2ev_RainSwimLeftPos.x, &mb2ev_RainSwimMidPos.x, &pos.x);
            }
            pos.y = waterY - 50.0f;
            if (i == 0) {
                rainPlayerP->rot.y += 2.0f;
            } else {
                rainPlayerP->rot.y -= 2.0f;
            }
            MBPlayerPosSetV(rainPlayerP->playerNo, &pos);
            MBPlayerRotSetV(rainPlayerP->playerNo, &rainPlayerP->rot);
        }
        for (i = 0, rainPlayerP = swimPlayer; i < swimNum; i++, rainPlayerP++) {
            if (rainPlayerP->time < rainPlayerP->maxTime) {
                break;
            }
        }
        if (i >= swimNum) {
            swimEndF = TRUE;
        }
        for (i = 1, objP = &rainObj[1]; i < 10; i++, objP++) {
            if (objP->obj == NULL) {
                continue;
            }
            if (++objP->time < objP->delay) {
                t = 0.0f;
            } else {
                t = (float)(objP->time - objP->delay) / objP->maxTime;
            }
            if (t > 1.0f) {
                t = 1.0f;
            }
            t = sind(90.0f * t);
            if (!objP->bezierF) {
                VECScale(&objP->midOfs, &pos, t);
            } else {
                MB2_BezierCalcV(t, &mb2ev_RainSwimDefPos.x, &objP->rightOfs.x, &objP->midOfs.x, &pos.x);
            }
            pos.y = waterY - MB2EV_RAIN_WATER_Y;
            MB2_OBJ_POS(objP->obj).x = MB2_HEAD_POS(objP->orig).x + pos.x;
            MB2_OBJ_POS(objP->obj).y = MB2_HEAD_POS(objP->orig).y + pos.y;
            MB2_OBJ_POS(objP->obj).z = MB2_HEAD_POS(objP->orig).z + pos.z;
            if (objP->rotSpeed < 2.0f) {
                objP->rotSpeed += 0.01f;
            }
            if (i == 0) {
                objP->rot.y += objP->rotSpeed;
            } else {
                objP->rot.y -= objP->rotSpeed;
            }
            MB2_OBJ_ROT(objP->obj).y = MB2_HEAD_ROT(objP->orig).y + objP->rot.y;
            if (objP->masuId != -1) {
                Hu3DModelObjMtxGet(MBModelIdGet(objP->mdlId), mb2ev_RainObjTbl[i], mtx);
                pos.x = mtx[0][3];
                pos.y = waterY + objP->ofsY;
                pos.z = mtx[2][3];
                VECAdd(&pos, &objP->masuOfs, &pos);
                MTXIdentity(mtx);
                mtx[0][3] = pos.x;
                mtx[1][3] = pos.y;
                mtx[2][3] = pos.z;
                MBMasuMtxSet(objP->masuId, mtx);
                for (j = 0; j < objP->playerNum; j++) {
                    Hu3DModelObjMtxGet(MBModelIdGet(objP->mdlId), mb2ev_RainObjTbl[i], mtx);
                    pos.x = mtx[0][3];
                    pos.y = waterY + objP->ofsY;
                    pos.z = mtx[2][3];
                    mtxRot(mtx, objP->rot.x, objP->rot.y, objP->rot.z);
                    MTXMultVec(mtx, &objP->playerOfs[j], &ofs);
                    VECAdd(&pos, &ofs, &pos);
                    MBPlayerPosSetV(objP->playerNo[j], &pos);
                    MBPlayerRotSetV(objP->playerNo[j], &objP->rot);
                }
            }
        }
        for (i = 1, objP = &rainObj[1]; i < 10; i++, objP++) {
            if ((float)(objP->time - objP->delay) < objP->maxTime) {
                break;
            }
        }
        if (i >= 10) {
            objEndF = TRUE;
        }
        if (riderNum <= 0) {
            objEndF = TRUE;
        }
        HuPrcVSleep();
    } while (!swimEndF || !objEndF);
    WipeColorSet(255, 255, 255);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    MBMasuPlayerLightSet(playerNo, TRUE);
    for (fallNum = 0, i = 0; i < swimNum; i++) {
        if (fallNum < 4) {
            fallPlayer[fallNum++].playerNo = swimPlayer[i].playerNo;
        }
    }
    for (i = 1, objP = &rainObj[1]; i < 10; i++, objP++) {
        if (objP->masuId != -1) {
            for (j = 0; j < objP->playerNum; j++) {
                if (fallNum < 4) {
                    fallPlayer[fallNum++].playerNo = objP->playerNo[j];
                }
            }
        }
    }
    startMasu = MBMasuFlagPosGet(MASU_LAYER_DEFAULT, MASU_FLAG_START, NULL);
    for (i = 0; i < fallNum; i++) {
        GWPlayer[fallPlayer[i].playerNo].space_curr = startMasu;
    }
    MBPlayerPosFixEvent(playerNo, startMasu, TRUE);
    MBMasuPosGet(MASU_LAYER_DEFAULT, startMasu, &pos);
    MBPlayerPosSetV(playerNo, &pos);
    for (i = 0, rainPlayerP = fallPlayer; i < fallNum; i++, rainPlayerP++) {
        MBPlayerPosGet(rainPlayerP->playerNo, &rainPlayerP->basePos);
        rainPlayerP->pos.x = rainPlayerP->basePos.x;
        rainPlayerP->pos.y = 2000.0f + rainPlayerP->basePos.y + (500.0f * i);
        rainPlayerP->pos.z = rainPlayerP->basePos.z;
        rainPlayerP->vel.x = rainPlayerP->vel.y = rainPlayerP->vel.z = 0.0f;
        MBPlayerRotSet(rainPlayerP->playerNo, 0.0f, 0.0f, 0.0f);
        rainPlayerP->landF = FALSE;
    }
    MBCameraSkipSet(FALSE);
    MBCameraFocusMasuSet(startMasu);
    MBCameraMotionWait();
    MBCameraSkipSet(TRUE);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
    do {
        for (i = 0, rainPlayerP = fallPlayer; i < fallNum; i++, rainPlayerP++) {
            if (!rainPlayerP->landF) {
                VECAdd(&rainPlayerP->pos, &rainPlayerP->vel, &rainPlayerP->pos);
                rainPlayerP->vel.y -= 3.266667f;
                if (rainPlayerP->pos.y <= rainPlayerP->basePos.y) {
                    MBPlayerMotionNoShiftSet(rainPlayerP->playerNo, MB_PLAYER_MOT_DIZZY, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    rainPlayerP->pos = rainPlayerP->basePos;
                    rainPlayerP->landF = TRUE;
                }
                MBPlayerPosSetV(rainPlayerP->playerNo, &rainPlayerP->pos);
            }
        }
        for (i = 0, rainPlayerP = fallPlayer; i < fallNum; i++, rainPlayerP++) {
            if (!rainPlayerP->landF) {
                break;
            }
        }
        HuPrcVSleep();
    } while (i < fallNum);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for (i = 0; i < 60.0f; i++) {
        HuPrcVSleep();
    }
    for (i = 0; i < fallNum; i++) {
        MBPlayerMotionNoShiftSet(fallPlayer[i].playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    for (i = 0; i < 60.0f; i++) {
        HuPrcVSleep();
    }
    mb2_Work.splashF = TRUE;
    MBModelPosSet(mb2_Work.mdlId[MB2_MDL_WATER], 0.0f, 0.0f, 0.0f);
    MBModelScaleSet(mb2_Work.mdlId[MB2_MDL_FALL1], 1.0f, 1.0f, 1.0f);
    MBModelDispSet(mb2_Work.mdlId[MB2_MDL_FALL1], TRUE);
    MBModelScaleSet(mb2_Work.mdlId[MB2_MDL_FALL2], 1.0f, 1.0f, 1.0f);
    MBModelDispSet(mb2_Work.mdlId[MB2_MDL_FALL2], TRUE);
    for (objP = rainObj, i = 0; i < 10; i++, objP++) {
        if (objP->obj != NULL) { /* MP5 port: MP5 copies back into every entry */
            memcpy(objP->obj, &objP->orig, sizeof(MB2_OBJHEAD));
        }
    }
    for (i = 0; i < masuNum; i++) {
        MBMasuMtxSet(rainMasu[i].masuId, NULL);
    }
    for (i = 1, objP = &rainObj[1]; i < 10; i++, objP++) {
        if (objP->masuId != -1) {
            MBMasuMtxSet(objP->masuId, NULL);
        }
    }
    for (i = 0; i < swimNum; i++) {
        if (swimPlayer[i].motId != -1) {
            MBPlayerMotionKill(swimPlayer[i].playerNo, swimPlayer[i].motId);
        }
    }
    if (motId != -1) {
        MBPlayerMotionKill(playerNo, motId);
    }
    if (focusMdlId != -1) {
        MBModelKill(focusMdlId);
    }
}

typedef struct MB2Ev_ZenSeg_s {
    float len; //0x00
    float start; //0x04
    HuVecF p0; //0x08
    HuVecF p1; //0x14
    HuVecF rot; //0x20
    HuVecF prevRot; //0x2C
} MB2EV_ZENSEG;

/* cloud cannon ('?' event 3): three rainbows, pick one with the stick and fly along it over the coins */
static void MB2Ev_Zen2(int playerNo)
{
    HuVecF playerPos;
    HuVecF targetPos;
    HuVecF rot;
    HuVecF pos;
    HuVecF effPos;
    HuVecF prevRot;
    HuVecF *topVtx;
    MASU *masuP;
    MB2EV_ZENSEG *segP;
    float speed;
    float dist;
    float totalLen;
    float t;
    float stkAngle;
    float len;
    s16 masuId;
    int destMasu[3];
    int rainbowId[3];
    int setNo;
    int coinStart;
    int motId;
    int seNo;
    int choice;
    int choicePrev;
    int vtxNum;
    int dest;
    int stkX;
    int stkY;
    int btn;
    int helpWin;
    int i;
    int j;

    masuId = GWPlayer[playerNo].space_curr;
    (void)(MBMasuGet(MASU_LAYER_DEFAULT, masuId)->flag & 0xFFFF);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    MB2_CoinInit();
    mb2_CoinMaxDist.x = 100.0f;
    mb2_CoinMaxDist.y = 200.0f;
    mb2_CoinMaxDist.z = -1.0f;
    MB2_CoinEffInit();
    setNo = (frand() & 0x7FFF) % 3;
    coinStart = MBPlayerCoinGet(playerNo);
    motId = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_308);
    for (i = 1; i < MBMasuNumGet(MASU_LAYER_DEFAULT); i++) {
        masuP = MBMasuGet(MASU_LAYER_DEFAULT, i);
        if ((masuP->flag & MB2EV_MASU_RAINBOW_MASK) && (masuP->flag & 0xFFFF) == 2) {
            break;
        }
    }
    if (i >= MBMasuNumGet(MASU_LAYER_DEFAULT)) {
        destMasu[0] = masuId;
    } else {
        destMasu[0] = i;
    }
    for (i = 1; i < MBMasuNumGet(MASU_LAYER_DEFAULT); i++) {
        masuP = MBMasuGet(MASU_LAYER_DEFAULT, i);
        if ((masuP->flag & MB2EV_MASU_HATENA_MASK) && ((masuP->flag & 0xFFFF) >> 4) == 1) {
            break;
        }
    }
    if (i >= MBMasuNumGet(MASU_LAYER_DEFAULT)) {
        destMasu[1] = masuId;
    } else {
        destMasu[1] = i;
    }
    for (i = 1; i < MBMasuNumGet(MASU_LAYER_DEFAULT); i++) {
        masuP = MBMasuGet(MASU_LAYER_DEFAULT, i);
        if ((masuP->flag & MB2EV_MASU_RAINBOW_MASK) && (masuP->flag & 0xFFFF) == 7) {
            break;
        }
    }
    if (i >= MBMasuNumGet(MASU_LAYER_DEFAULT)) {
        destMasu[2] = masuId;
    } else {
        destMasu[2] = i;
    }
    MBPlayerPosGet(playerNo, &playerPos);
    targetPos.x = playerPos.x;
    targetPos.y = 150.0f + playerPos.y;
    targetPos.z = playerPos.z - 300.0f;
    MBCameraModelViewSet(MBPlayerModelGet(playerNo), NULL, NULL, 3000.0f, -1.0f, 10);
    MBCameraMotionWait();
    MBPlayerRotateStart(playerNo, 180, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i < 27.0f; i++) {
        t = i / 24.0f;
        VECSubtract(&targetPos, &playerPos, &pos);
        VECScale(&pos, &pos, t);
        VECAdd(&playerPos, &pos, &pos);
        pos.y += 200.0 * sind(180.0f * t);
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    MB2_YajiInit(&targetPos);
    seNo = HuAudFXPlay(MSM_SE_BD2_17);
    MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_CANNON], 0.25f);
    MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_CANNON], 0.0f);
    while (MBMotionTimeGet(mb2_Work.mdlId[MB2_MDL_CANNON]) <= 15.0f && !MBMotionEndCheck(mb2_Work.mdlId[MB2_MDL_CANNON])) {
        HuPrcVSleep();
    }
    if (seNo != -1) {
        HuAudFXStop(seNo);
    }
    HuAudFXPlay(MSM_SE_BD2_16);
    while (MBMotionTimeGet(mb2_Work.mdlId[MB2_MDL_CANNON]) <= 25.0f && !MBMotionEndCheck(mb2_Work.mdlId[MB2_MDL_CANNON])) {
        HuPrcVSleep();
    }
    WipeColorSet(255, 255, 255);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    while (!MBMotionEndCheck(mb2_Work.mdlId[MB2_MDL_CANNON])) {
        HuPrcVSleep();
    }
    MB2_RainbowObjInit();
    rainbowId[0] = MB2_RainbowObjCreate(mb2ev_Zen2RainbowVtxTbl[setNo][0], mb2ev_Zen2RainbowVtxNumTbl[setNo][0], FALSE);
    rainbowId[1] = MB2_RainbowObjCreate(mb2ev_Zen2RainbowVtxTbl[setNo][1], mb2ev_Zen2RainbowVtxNumTbl[setNo][1], FALSE);
    rainbowId[2] = MB2_RainbowObjCreate(mb2ev_Zen2RainbowVtxTbl[setNo][2], mb2ev_Zen2RainbowVtxNumTbl[setNo][2], FALSE);
    for (i = 0; i < 16; i++) {
        pos = mb2ev_Zen2CoinBasePos;
        pos.y += 100.0f;
        effPos = pos;
        speed = 0.016666668f * (0.5f + (0.3f * MB2_RAND7F()));
        MB2_CoinEffCreateColRand(&effPos, 2, 100.0f * (0.2f + (0.1f * MB2_RAND7F())), speed, 150.0f, 100.0f, 0.0f);
    }
    MBMasuPlayerLightSet(playerNo, FALSE);
    HuAudFXPlay(MSM_SE_BD2_01);
    WipeColorSet(255, 255, 255);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 90);
    do {
        if ((frand() & 1) == 0) {
            effPos = mb2ev_Zen2CoinBasePos;
            speed = 0.016666668f * (0.5f + (0.3f * MB2_RAND7F()));
            MB2_CoinEffCreateColRand(&effPos, 2, 100.0f * (0.2f + (0.1f * MB2_RAND7F())), speed, 150.0f, 50.0f, 0.0f);
        }
        for (i = 0; i < 6; i++) {
            if (MB2_RainbowObjVtxTopGet(rainbowId[(frand() & 0x7FFF) % 3], &topVtx)) {
                effPos = topVtx[(frand() & 0x7FFF) % 15];
                speed = 0.016666668f * (0.5f + (0.3f * MB2_RAND7F()));
                MB2_CoinEffCreateColRand(&effPos, 2, 100.0f * (0.1f + (0.1f * MB2_RAND7F())), speed, 150.0f, 50.0f, 0.0f);
            }
        }
        HuPrcVSleep();
    } while (WipeCheckEnd());
    MBPlayerRotateStart(playerNo, 0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_SHOCK, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    while (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != HU3D_MOTID_NONE) {
        HuPrcVSleep();
    }
    while (!MBMotionEndCheck(MBPlayerModelGet(playerNo))) {
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    MBWinCreate(MBWIN_TYPE_TALKEVENT, MESS_BOARD_W02_ZEN2_RAINBOW, HUWIN_SPEAKER_NONE);
    MBTopWinWait();
    MBTopWinKill();
    helpWin = MBWinCreateHelp(MESS_BOARD_W02_ZEN2_HELP);
    MBWinPosSet(helpWin, 201, 288);
    MB2_YajiDispSet(TRUE);
    choice = 1;
    choicePrev = 1;
    if (!GWPlayer[playerNo].com) {
        do {
            HuPrcVSleep();
            stkX = MBPadStkXGet(GWPlayer[playerNo].port);
            stkY = MBPadStkYGet(GWPlayer[playerNo].port);
            btn = HuPadBtnDown[GWPlayer[playerNo].port];
            if (fabs(stkX) > 8.0 || fabs(stkY) > 8.0) {
                stkAngle = atan2d(stkX, -stkY);
                if (fabs(stkAngle) < 45.0) {
                    choice = 1;
                } else if (stkAngle >= 45.0f) {
                    choice = 2;
                } else if (stkAngle <= -45.0f) {
                    choice = 0;
                }
                if (choice != choicePrev) {
                    MB2_YajiHiliteSet(choice);
                }
                choicePrev = choice;
            }
        } while ((btn & PAD_BUTTON_A) == 0);
    } else {
        HuPrcSleep(60.0f * MB2_RAND7F());
        choice = (frand() & 0x7FFF) % 3;
        MB2_YajiHiliteSet(choice);
        HuPrcSleep(60.0f * MB2_RAND7F());
    }
    MB2_YajiDispSet(FALSE);
    MBTopWinKill();
    vtxNum = MB2_RainbowObjVtxTopGet(rainbowId[choice], &topVtx);
    dest = destMasu[mb2ev_Zen2DestTbl[setNo][choice]];
    MBPlayerPosFixEvent(playerNo, dest, TRUE);
    segP = HuMemDirectMallocNum(HEAP_HEAP, vtxNum * sizeof(MB2EV_ZENSEG), HU_MEMNUM_OVL);
    mb2_Work.zenSegBuf = segP;
    memset(segP, 0, vtxNum * sizeof(MB2EV_ZENSEG));
    for (totalLen = 0.0f, i = 0; i < vtxNum - 1; i++, segP++) {
        VECSubtract(&topVtx[i + 1], &topVtx[i], &pos);
        segP->len = VECMag(&pos);
        segP->start = totalLen;
        segP->p0 = topVtx[i];
        segP->p1 = topVtx[i + 1];
        len = (pos.x * pos.x) + (pos.z * pos.z);
        if (len > 0.0f) {
            len = sqrtf(len);
        }
        segP->rot.x = -atan2d(pos.y, len);
        segP->rot.y = atan2d(pos.x, pos.z);
        segP->rot.z = 0.0f;
        if (i == 0) {
            segP->prevRot = segP->rot;
        } else {
            segP->prevRot = prevRot;
        }
        prevRot = segP->rot;
        totalLen += segP->len;
    }
    for (i = 4; i < mb2ev_Zen2RainbowVtxNumTbl[setNo][choice]; i++) {
        if (frand() & 0xF) {
            pos = mb2ev_Zen2RainbowVtxTbl[setNo][choice][i];
            pos.y += 50.0f;
            MB2_CoinCreate(&pos, &pos, 1, 0.0f);
        }
    }
    MBPlayerMotionNoShiftSet(playerNo, motId, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    MBPlayerPosGet(playerNo, &playerPos);
    targetPos = topVtx[0];
    VECSubtract(&targetPos, &playerPos, &pos);
    VECMag(&pos);
    for (i = 0; i < 27.0f; i++) {
        t = i / 27.0f;
        VECSubtract(&targetPos, &playerPos, &pos);
        VECScale(&pos, &pos, t);
        VECAdd(&playerPos, &pos, &pos);
        pos.y += 2.0 * (100.0 * sind(180.0f * t));
        MBPlayerPosSetV(playerNo, &pos);
        VECSubtract(&targetPos, &playerPos, &pos);
        MBPlayerRotGet(playerNo, &rot);
        rot.y = atan2d(pos.x, pos.z);
        MBPlayerRotSetV(playerNo, &rot);
        HuPrcVSleep();
    }
    MBPlayerPosSetV(playerNo, &targetPos);
    seNo = HuAudFXPlay(MSM_SE_BD2_18);
    dist = 0.0f;
    speed = 10.0f;
    do {
        if (speed < 30.000002f) {
            speed += 0.1f;
        }
        dist += speed;
        for (segP = mb2_Work.zenSegBuf, j = 0; j < vtxNum - 1; j++, segP++) {
            if (dist < segP->len + segP->start) {
                break;
            }
        }
        if (j >= vtxNum - 1) {
            break;
        }
        t = (dist - segP->start) / segP->len;
        VECSubtract(&segP->p1, &segP->p0, &pos);
        VECScale(&pos, &pos, t);
        VECAdd(&segP->p0, &pos, &pos);
        MBPlayerRotGet(playerNo, &rot);
        rot.x = fn_1_BF54(t, segP->prevRot.x, segP->rot.x);
        rot.y = fn_1_BF54(t, segP->prevRot.y, segP->rot.y);
        rot.z = 0.0f;
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSetV(playerNo, &rot);
        effPos = pos;
        {
            float effSpeed = 0.016666668f * (0.5f + (0.3f * MB2_RAND7F()));

            MB2_CoinEffCreateColRand(&effPos, 2, 100.0f * (0.2f + (0.1f * MB2_RAND7F())), effSpeed, 150.0f, 100.0f, 0.0f);
        }
        HuPrcVSleep();
    } while (dist < totalLen);
    MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
    if (seNo != -1) {
        HuAudFXStop(seNo);
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    MBPlayerPosGet(playerNo, &playerPos);
    MBMasuPosGet(MASU_LAYER_DEFAULT, dest, &targetPos);
    VECSubtract(&targetPos, &playerPos, &pos);
    VECMag(&pos);
    for (i = 0; i < 27.0f; i++) {
        t = i / 27.0f;
        VECSubtract(&targetPos, &playerPos, &pos);
        VECScale(&pos, &pos, t);
        VECAdd(&playerPos, &pos, &pos);
        pos.y += 2.0 * (100.0 * sind(180.0f * t));
        MBPlayerPosSetV(playerNo, &pos);
        VECSubtract(&targetPos, &playerPos, &pos);
        MBPlayerRotGet(playerNo, &rot);
        rot.y = atan2d(pos.x, pos.z);
        MBPlayerRotSetV(playerNo, &rot);
        HuPrcVSleep();
    }
    MBPlayerPosSetV(playerNo, &targetPos);
    GWPlayer[playerNo].space_curr = dest;
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    MBMasuPlayerLightSet(playerNo, TRUE);
    for (i = 0; i < 60.0f; i++) {
        t = 1.0f - (i / 60.0f);
        MB2_RainbowObjAlphaSet(rainbowId[0], 255.0f * t);
        MB2_RainbowObjAlphaSet(rainbowId[1], 255.0f * t);
        MB2_RainbowObjAlphaSet(rainbowId[2], 255.0f * t);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    MB2_CoinDispUpdate(playerNo, MBPlayerCoinGet(playerNo) - coinStart, 100);
    HuPrcSleep(30);
    MBMotionSpeedSet(mb2_Work.mdlId[MB2_MDL_CANNON], 0.0f);
    MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_CANNON], 0.0f);
    if (motId != -1) {
        MBPlayerMotionKill(playerNo, motId);
    }
    if (mb2_Work.zenSegBuf != NULL) {
        HuMemDirectFree(mb2_Work.zenSegBuf);
    }
    mb2_Work.zenSegBuf = NULL;
    MB2_RainbowObjClose();
    MB2_YajiClose();
    MB2_CoinClose();
    MB2_CoinEffClose();
}

/* MP5's jump speed for height h with gravity g (inlined in MP5): g + g * ((-1 + sqrt(1 + 8h/g)) / 2) */
static inline float MB2_JumpVelGet(float h, float g)
{
    float r;

    if (g != 0.0f) {
        r = 1.0f + (8.0f * (h / g));
        if (r > 0.0f) {
            r = sqrtf(r);
        }
        return g + (g * ((-1.0f + r) * 0.5f));
    }
    return 0.0f;
}

/* snowman seesaw ('?' event 4): jump with A (hold for height), ground pound with A or B, the snowman
   flies up, lands on the other end and throws the player up through the coins */
static void MB2Ev_Zen4(int playerNo)
{
    Mtx mtx;
    HuVecF startPos;
    HuVecF sisoPos;
    HuVecF pos;
    HuVecF vel;
    HuVecF ofs;
    MASU *masuP;
    OMOBJ *timerObj;
    float power;
    float v;
    float dv;
    float maxH;
    float groundY;
    int motPound;
    int motNo9;
    int coinStart;
    int frame;
    int upNum;
    int comTimer;
    int n;
    int i;
    BOOL releaseF;
    BOOL poundF;
    BOOL doneF;

    frame = 0;
    power = 0.0f;
    doneF = FALSE;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr);
    (void)masuP;
    MB2_CoinInit();
    MB2_CoinEffInit();
    MBPlayerPosGet(playerNo, &pos);
    startPos = pos;
    Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof1", mtx);
    sisoPos.x = mtx[0][3];
    sisoPos.y = mtx[1][3];
    sisoPos.z = mtx[2][3];
    motPound = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_308);
    motNo9 = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_309);
    VECSubtract(&sisoPos, &startPos, &ofs);
    MBPlayerRotateStart(playerNo, atan2d(ofs.x, ofs.z), 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i <= 24.0f; i++) {
        float t = i / 24.0f;

        VECSubtract(&sisoPos, &startPos, &ofs);
        VECScale(&ofs, &ofs, t);
        VECAdd(&startPos, &ofs, &ofs);
        ofs.y += 200.0 * sind(180.0f * t);
        MBPlayerPosSetV(playerNo, &ofs);
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 0; i < 12.0f; i++) {
        MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_SISO], 0.33000001311302185 * sind(180.0f * (i / 12.0f)) * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_SISO]));
        Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof1", mtx);
        MBPlayerPosSet(playerNo, mtx[0][3], mtx[1][3], mtx[2][3]);
        Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof2", mtx);
        MBModelPosSet(mb2_Work.mdlId[MB2_MDL_SISOBALL], mtx[0][3], mtx[1][3], mtx[2][3]);
        HuPrcVSleep();
    }
    ofs.x = 0.0f;
    ofs.y = 100.0f;
    ofs.z = 0.0f;
    MBCameraModelViewSet(MBPlayerModelGet(playerNo), NULL, &ofs, 3000.0f, -1.0f, 21);
    MBCameraMotionWait();
    for (i = 0; i < 20; i++) {
        ofs = sisoPos;
        ofs.y = 800.0f + sisoPos.y + (1.5f * (100.0f * i));
        ofs.z = sisoPos.z;
        MB2_CoinCreate(&ofs, &ofs, 1, 0.0f);
    }
    coinStart = MBPlayerCoinGet(playerNo);
    MBWinCreate(MBWIN_TYPE_TALKEVENT, MESS_BOARD_W02_ZEN4_INST, HUWIN_SPEAKER_NONE);
    MBTopWinWait();
    MBTopWinKill();
    MBWinCreateHelp(MESS_BOARD_W02_ZEN4_HELP);
    /* the highest jump: A held for the first 10 frames */
    maxH = 0.0f;
    v = MB2_JumpVelGet(25000.0f, 150.0f);
    upNum = 0;
    do {
        if (upNum < 10) {
            v = MB2_JumpVelGet(25000.0f, 150.0f) - (upNum * 150.0f);
        }
        v -= 150.0f;
        maxH += 0.0f + (v / 100.0f);
        upNum++;
    } while (v >= 0.0f);
    timerObj = MBAddObj(32768, 0, 0, MB2_TimerObjUpdate);
    (void)timerObj;
    mb2ev_TimerObj = 3600;
    mb2ev_TimerValue = 300;
    for (;;) {
        if (GWPlayer[playerNo].com) {
            HuPrcSleep(60.0f * MB2_RAND7F());
        } else {
            while ((HuPadBtnDown[GWPlayer[playerNo].port] & PAD_BUTTON_A) == 0 && mb2ev_TimerObj > 0) {
                HuPrcVSleep();
            }
            if (mb2ev_TimerObj <= 0) {
                power = 0.0f;
                break;
            }
        }
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        MBPlayerPosGet(playerNo, &pos);
        vel.x = vel.y = vel.z = 0.0f;
        frame = 0;
        releaseF = FALSE;
        v = MB2_JumpVelGet(25000.0f, 150.0f);
        comTimer = upNum * ((0.15f * GWPlayer[playerNo].diff) + (0.35f + (0.2f * MB2_RAND7F())));
        Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof1", mtx);
        groundY = mtx[1][3];
        for (;;) {
            HuPrcVSleep();
            poundF = FALSE;
            if (frame < 10 && mb2ev_TimerObj > 0 && !releaseF) {
                v = MB2_JumpVelGet(25000.0f, 150.0f) - (frame * 150.0f);
                if (!GWPlayer[playerNo].com && (HuPadBtn[GWPlayer[playerNo].port] & PAD_BUTTON_A) == 0) {
                    v = MB2_JumpVelGet(4000.0f, 150.0f);
                    releaseF = TRUE;
                }
            }
            v -= 150.0f;
            vel.y += v / 100.0f;
            VECAdd(&pos, &vel, &pos);
            MBPlayerPosSetV(playerNo, &pos);
            frame++;
            if (GWPlayer[playerNo].com) {
                if (--comTimer <= 0) {
                    poundF = TRUE;
                }
            } else if ((HuPadBtnDown[GWPlayer[playerNo].port] & (PAD_BUTTON_A | PAD_BUTTON_B)) && mb2ev_TimerObj > 0) {
                poundF = TRUE;
            }
            if (pos.y > groundY && poundF) {
                MBPlayerMotionNoShiftSet(playerNo, motPound, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
                MBTopWinKill();
                power = (pos.y - groundY) / maxH;
                if (power > 1.0f) {
                    power = 1.0f;
                } else if (power < 0.0f) {
                    power = 0.0f;
                }
                doneF = TRUE;
                frame = 20;
                break;
            }
            vel.x = vel.y = vel.z = 0.0f;
            if (!(pos.y > groundY)) {
                break;
            }
        }
        if (!doneF) {
            MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMPEND, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            for (i = 0; i < 12.0f; i++) {
                MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_SISO], 0.33000001311302185 * sind(180.0f * (i / 12.0f)) * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_SISO]));
                Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof1", mtx);
                MBPlayerPosSet(playerNo, mtx[0][3], mtx[1][3], mtx[2][3]);
                Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof2", mtx);
                MBModelPosSet(mb2_Work.mdlId[MB2_MDL_SISOBALL], mtx[0][3], mtx[1][3], mtx[2][3]);
                HuPrcVSleep();
            }
            do {
                do {
                    HuPrcVSleep();
                } while (!MBPlayerMotionEndCheck(playerNo));
            } while (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != HU3D_MOTID_NONE);
            MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
        if (doneF) {
            break;
        }
    }
    mb2ev_TimerObj = 0;
    MBTopWinKill();
    if (power > 0.01f) {
        do {
            HuPrcVSleep();
        } while (--frame > 0);
        Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof1", mtx);
        groundY = mtx[1][3];
        v = 150.0f;
        vel.x = vel.y = vel.z = 0.0f;
        do {
            HuPrcVSleep();
            v -= 150.0f;
            dv = v / 100.0f;
            vel.y += dv;
            VECAdd(&pos, &vel, &pos);
            MBPlayerPosSetV(playerNo, &pos);
            vel.x = vel.y = vel.z = 0.0f;
        } while (pos.y > groundY);
        pos.y = groundY;
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerMotionNoShiftSet(playerNo, motPound, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        n = 30.0f * (0.6f - (0.5f * power));
        if (n < 5) {
            n = 5;
        }
        for (i = 0; i <= n; i++) {
            MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_SISO], ((float)i / n) * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_SISO]));
            Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof1", mtx);
            MBPlayerPosSet(playerNo, mtx[0][3], mtx[1][3], mtx[2][3]);
            Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof2", mtx);
            MBModelPosSet(mb2_Work.mdlId[MB2_MDL_SISOBALL], mtx[0][3], mtx[1][3], mtx[2][3]);
            HuPrcVSleep();
        }
        Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof2", mtx);
        groundY = mtx[1][3];
        vel.x = 0.0f;
        vel.y = -dv;
        vel.z = 0.0f;
        MBModelPosGet(mb2_Work.mdlId[MB2_MDL_SISOBALL], &pos);
        mb2_Work.sisoF = FALSE;
        do {
            HuPrcVSleep();
            VECAdd(&pos, &vel, &pos);
            MBModelPosSetV(mb2_Work.mdlId[MB2_MDL_SISOBALL], &pos);
            vel.y -= 3.266667f;
        } while (pos.y > groundY);
        MBModelPosSet(mb2_Work.mdlId[MB2_MDL_SISOBALL], mtx[0][3], mtx[1][3], mtx[2][3]);
        mb2_Work.sisoF = TRUE;
        HuAudFXPlay(MSM_SE_BD2_14);
        for (i = 0; i <= n; i++) {
            MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_SISO], (1.0f - ((float)i / n)) * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_SISO]));
            Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof1", mtx);
            MBPlayerPosSet(playerNo, mtx[0][3], mtx[1][3], mtx[2][3]);
            Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof2", mtx);
            MBModelPosSet(mb2_Work.mdlId[MB2_MDL_SISOBALL], mtx[0][3], mtx[1][3], mtx[2][3]);
            HuPrcVSleep();
        }
        HuAudFXPlay(MSM_SE_BD2_07);
        Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof1", mtx);
        groundY = mtx[1][3];
        vel.x = 0.0f;
        vel.y = 160.0f * (0.3f + (0.7f * power));
        vel.z = 0.0f;
        MBPlayerPosGet(playerNo, &pos);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        do {
            HuPrcVSleep();
            VECAdd(&pos, &vel, &pos);
            MBPlayerPosSetV(playerNo, &pos);
            vel.y -= 3.266667f;
        } while (pos.y > groundY);
        pos.y = groundY;
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        for (i = 0; i < 12.0f; i++) {
            MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_SISO], 0.33000001311302185 * sind(180.0f * (i / 12.0f)) * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_SISO]));
            Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof1", mtx);
            MBPlayerPosSet(playerNo, mtx[0][3], mtx[1][3], mtx[2][3]);
            Hu3DModelObjMtxGet(MBModelIdGet(mb2_Work.mdlId[MB2_MDL_SISO]), "sisof2", mtx);
            MBModelPosSet(mb2_Work.mdlId[MB2_MDL_SISOBALL], mtx[0][3], mtx[1][3], mtx[2][3]);
            HuPrcVSleep();
        }
    }
    HuPrcSleep(60);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i <= 24.0f; i++) {
        float t = i / 24.0f;

        VECSubtract(&startPos, &sisoPos, &ofs);
        VECScale(&ofs, &ofs, t);
        VECAdd(&sisoPos, &ofs, &ofs);
        ofs.y += 200.0 * sind(180.0f * t);
        MBPlayerPosSetV(playerNo, &ofs);
        VECSubtract(&startPos, &sisoPos, &ofs);
        MBPlayerRotSet(playerNo, 0.0f, atan2d(ofs.x, ofs.z), 0.0f);
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(30);
    MB2_CoinDispUpdate(playerNo, MBPlayerCoinGet(playerNo) - coinStart, 20);
    HuPrcSleep(30);
    if (motPound != -1) {
        MBPlayerMotionKill(playerNo, motPound);
    }
    if (motNo9 != -1) {
        MBPlayerMotionKill(playerNo, motNo9);
    }
    MB2_CoinClose();
    MB2_CoinEffClose();
}

/* ---- MP5 board library parts (the same code as Toy Dream, mp5toy.c MB1_*) ---- */
#define MB2_PARTICLE_ATTR_NONE 0
#define MB2_PARTICLE_ATTR_COUNTER_RESET (1 << 0)
#define MB2_PARTICLE_ATTR_COUNTER_UPDATE (1 << 1)

#define MB2_PARTICLE_DISPATTR_NONE 0
#define MB2_PARTICLE_DISPATTR_ZBUF_OFF (1 << 0)
#define MB2_PARTICLE_DISPATTR_NOANIM (1 << 1)
#define MB2_PARTICLE_DISPATTR_CAMERA_ROT (1 << 2)
#define MB2_PARTICLE_DISPATTR_ROT3D (1 << 3)
#define MB2_PARTICLE_DISPATTR_ALL 15

typedef struct MB2Particle_s MB2_PARTICLE;
typedef void (*MB2_PARTICLE_HOOK)(HU3DMODEL *modelP, MB2_PARTICLE *particleP, Mtx *matrix);

typedef struct MB2ParticleData_s {
    s16 time; //0x00
    s16 work; //0x02
    s16 mode; //0x04
    s16 cameraBit; //0x06
    HuVecF vel; //0x08
    float baseScale; //0x14
    float scaleFactor; //0x18
    float speed; //0x1C
    float unk20; //0x20
    float gravity; //0x24
    float unk28; //0x28
    float animTime; //0x2C
    float animSpeed; //0x30
    float scale; //0x34
    HuVecF rot; //0x38
    HuVecF pos; //0x44
    GXColor color; //0x50
    int animNo; //0x54
} MB2_PARTICLE_DATA;

struct MB2Particle_s {
    s16 mode; //0x00
    s16 time; //0x02
    HuVecF vel; //0x04
    s16 work[8]; //0x10
    u8 blendMode; //0x20
    u8 attr; //0x21
    u8 dispAttr; //0x22
    u8 unk23;
    HU3DMODELID modelId; //0x24
    s16 num; //0x26
    u32 count; //0x28
    u32 prevCounter; //0x2C
    u32 prevCount; //0x30
    u32 dlSize; //0x34
    ANIMDATA *anim; //0x38
    MB2_PARTICLE_DATA *data; //0x3C
    HuVecF *vertex; //0x40
    HuVec2f *st; //0x44
    void *dl; //0x48
    MB2_PARTICLE_HOOK hook; //0x4C
    HU3DMODEL *hookMdlP; //0x50
};



typedef struct MB2CoinEffWork_s {
    int mdlId;
    int num;
    ANIMDATA *animP;
} MB2_COIN_EFF_WORK;

static void MB2_CoinEffUpdate(OMOBJ *obj);

static void MB2_CoinEffInit(void)
{
    MB2_COIN_EFF_WORK *work; //r31
    OMOBJ *obj; //r30
    MB2_PARTICLE *particleP; //r29
    HU3DMODEL *modelP; //r28
    ANIMDATA *animP; //r27
    int mdlId;
    
    obj = mb2_CoinEffObj = MBAddObj(32768, 0, 0, MB2_CoinEffUpdate);
    work = obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MB2_COIN_EFF_WORK), HU_MEMNUM_OVL);
    memset(work, 0, sizeof(MB2_COIN_EFF_WORK));
    work->animP = animP = HuSprAnimRead(HuDataReadNum(CAPSULE_ANM_effCoin, HU_MEMNUM_OVL));
    work->mdlId = mdlId = MB2_ParticleCreate(animP, 256);
    Hu3DModelLayerSet(work->mdlId, 3);
    work->num = 0;
    modelP = &Hu3DData[work->mdlId];
    particleP = modelP->hookData;
    particleP->blendMode = HU3D_PARTICLE_BLEND_ADDCOL;
    particleP->dispAttr = MB2_PARTICLE_DISPATTR_NOANIM;
}

static void MB2_CoinEffUpdate(OMOBJ *obj)
{
    MB2_PARTICLE_DATA *particleDataP; //r31
    MB2_COIN_EFF_WORK *work; //r30
    MB2_PARTICLE *particleP; //r29
    int i; //r28
    HU3DMODEL *modelP; //r27
    work = obj->data;
    
    if(MBKillCheck() || mb2_CoinEffObj == NULL) {
        Hu3DModelKill(work->mdlId);
        work->mdlId = HU3D_MODELID_NONE;
        HuSprAnimKill(work->animP);
        work->animP = NULL;
        omDelObj(mbObjMan, obj);
        mb2_CoinEffObj = NULL;
        return;
    }
    if(work->num <= 0) {
        Hu3DModelDispOff(work->mdlId);
        return;
    }
    Hu3DModelDispOn(work->mdlId);
    modelP = &Hu3DData[work->mdlId];
    particleP = modelP->hookData;
    particleDataP = particleP->data;
    particleP->unk23 = 0;
    for(i=0; i<particleP->num; i++, particleDataP++) {
        if(particleDataP->scale <= 0.0f) {
            continue;
        }
        particleDataP->pos.x += particleDataP->vel.x;
        particleDataP->pos.y += particleDataP->vel.y;
        particleDataP->pos.z += particleDataP->vel.z;
        if(particleDataP->gravity) {
            particleDataP->vel.y -= particleDataP->gravity;
        }
        particleDataP->scale = particleDataP->baseScale*particleDataP->scaleFactor;
        particleDataP->scaleFactor -= particleDataP->speed;
        if(particleDataP->scaleFactor <= 0.0f) {
            particleDataP->animNo = 0;
            particleDataP->time = 0;
            particleDataP->scale = 0;
            work->num--;
        }
    }
}

static void MB2_CoinEffClose(void)
{
    mb2_CoinEffObj = NULL;
}

static int MB2_CoinEffNumGet(void)
{
    OMOBJ *obj;
    MB2_COIN_EFF_WORK *work;
    obj = mb2_CoinEffObj;
    if(mb2_CoinEffObj == NULL) {
        return 0;
    } else {
        work = obj->data;
        return work->num;
    }
}

static void MB2_CoinEffBlendModeSet(int blendMode)
{
    OMOBJ *obj;
    MB2_COIN_EFF_WORK *work;
    MB2_PARTICLE *particleP;
    HU3DMODEL *modelP;
    obj = mb2_CoinEffObj;
    if(mb2_CoinEffObj == NULL) {
        return;
    } else {
        work = obj->data;
        modelP = &Hu3DData[work->mdlId];
        particleP = modelP->hookData;
        particleP->blendMode = blendMode;
    }
}

static int MB2_CoinEffCreate(HuVecF pos, HuVecF vel, float scale, float speed, float gravity, GXColor color)
{
    MB2_PARTICLE_DATA *particleDataP; //r31
    MB2_PARTICLE *particleP; //r30
    int i; //r29
    MB2_COIN_EFF_WORK *work; //r26
    OMOBJ *obj; //r25
    HU3DMODEL *modelP; //r24
    if(mb2_CoinEffObj == NULL){
        return -1;
    }
    obj = mb2_CoinEffObj;
    work = obj->data;
    modelP = &Hu3DData[work->mdlId];
    particleP = modelP->hookData;
    for(particleDataP=particleP->data, i=0; i<particleP->num; i++, particleDataP++) {
        if(particleDataP->scale <= 0.0f) {
            break;
        }
    }
    if(i >= particleP->num) {
        return -1;
    }
    particleDataP->time = particleDataP->work = 0;
    particleDataP->pos.x = pos.x;
    particleDataP->pos.y = pos.y;
    particleDataP->pos.z = pos.z;
    particleDataP->vel.x = vel.x;
    particleDataP->vel.y = vel.y;
    particleDataP->vel.z = vel.z;
    
    particleDataP->baseScale = scale;
    particleDataP->scaleFactor = 1;
    particleDataP->speed = speed;
    particleDataP->gravity = gravity;
    particleDataP->scale = scale;
    particleDataP->color = color;
    particleDataP->rot.z = MBCapsuleEffRandF()*360;
    particleDataP->animNo = 0;
    particleDataP->time = 0;
    
    work->num++;
    return i;
}

static void ParticleDraw(HU3DMODEL *modelP, Mtx *mtx);

static HU3DMODELID MB2_ParticleCreate(ANIMDATA *animP, s16 num)
{
    MB2_PARTICLE *effP;
    MB2_PARTICLE_DATA *effDataP;
    s16 i;
    HuVec2f *st;
    HU3DMODEL *modelP;
    HuVecF *vtx;
    HU3DMODELID modelId;
    void *dlBuf;
    void *dlBegin;
    modelId = Hu3DHookFuncCreate((void *)ParticleDraw); /* MP5 port: MP4 hooks take Mtx, MP5 Mtx * (same pointer) */
    Hu3DModelCameraSet(modelId, HU3D_CAM0);
    modelP = &Hu3DData[modelId];
    modelP->hookData = effP = HuMemDirectMallocNum(HEAP_MODEL, sizeof(MB2_PARTICLE), modelP->mallocNo);
    effP->anim = animP;
    effP->num = num;
    effP->blendMode = HU3D_PARTICLE_BLEND_NORMAL;
    effP->dispAttr = MB2_PARTICLE_DISPATTR_NONE;
    effP->hook = NULL;
    effP->hookMdlP = NULL;
    effP->count = 0;
    effP->attr = MB2_PARTICLE_ATTR_NONE;
    effP->unk23 = 0;
    effP->prevCount = 0;
    effP->mode = effP->time = 0;
    effP->data = effDataP = HuMemDirectMallocNum(HEAP_MODEL, num*sizeof(MB2_PARTICLE_DATA), modelP->mallocNo);
    memset(effDataP, 0, num*sizeof(MB2_PARTICLE_DATA));
    for(i=0; i<num; i++, effDataP++) {
        effDataP->scale = 0;
        effDataP->rot.x = effDataP->rot.y = effDataP->rot.z = 0;
        effDataP->animTime = 0;
        effDataP->animSpeed = 1;
        effDataP->pos.x = ((frand() & 0x7F)-64)*20;
        effDataP->pos.y = ((frand() & 0x7F)-64)*30;
        effDataP->pos.z = ((frand() & 0x7F)-64)*20;
        effDataP->color.r = effDataP->color.g = effDataP->color.b = effDataP->color.a = 255;
        effDataP->animNo = 0;
    }
    effP->vertex = vtx = HuMemDirectMallocNum(HEAP_MODEL, num*sizeof(HuVecF)*4, modelP->mallocNo);
    for(i=0; i<num*4; i++, vtx++) {
        vtx->x = vtx->y = vtx->z = 0;
    }
    effP->st = st = HuMemDirectMallocNum(HEAP_MODEL, num*sizeof(HuVec2f)*4, modelP->mallocNo);
    for(i=0; i<num; i++) {
        st->x = 0;
        st->y = 0;
        st++;
        
        st->x = 1;
        st->y = 0;
        st++;
        
        st->x = 1;
        st->y = 1;
        st++;
        
        st->x = 0;
        st->y = 1;
        st++;
    }
    dlBegin = dlBuf = HuMemDirectMallocNum(HEAP_MODEL, 0x10000, modelP->mallocNo);
    DCFlushRange(dlBuf, 0x10000);
    GXBeginDisplayList(dlBegin, 0x10000);
    GXBegin(GX_QUADS, GX_VTXFMT0, num*4);
    for(i=0; i<num; i++) {
        GXPosition1x16(i*4);
        GXColor1x16(i);
        GXTexCoord1x16(i*4);
        
        GXPosition1x16((i*4)+1);
        GXColor1x16(i);
        GXTexCoord1x16((i*4)+1);
        
        GXPosition1x16((i*4)+2);
        GXColor1x16(i);
        GXTexCoord1x16((i*4)+2);
        
        GXPosition1x16((i*4)+3);
        GXColor1x16(i);
        GXTexCoord1x16((i*4)+3);
    }
    GXEnd();
    effP->dlSize = GXEndDisplayList();
    effP->dl = HuMemDirectMallocNum(HEAP_MODEL, effP->dlSize, modelP->mallocNo);
    memcpy(effP->dl, dlBuf, effP->dlSize);
    DCFlushRange(effP->dl, effP->dlSize);
    HuMemDirectFree(dlBuf);
    return modelId;
}

static HU3DMODELID MB2_ParticleCopy(HU3DMODELID oldMdlId)
{
    MB2_PARTICLE *newParticleP; //r31
    MB2_PARTICLE_DATA *particleDataP; //r30
    HuVec2f *st; //r29
    s16 i; //r28
    HU3DMODEL *newModelP; //r27
    MB2_PARTICLE *oldParticleP; //r26
    HuVecF *pos; //r25
    int num; //r24
    HU3DMODEL *oldModelP; //r23
    HU3DMODELID newMdlId; //r22
    
    oldModelP = &Hu3DData[oldMdlId];
    oldParticleP = oldModelP->hookData;
    newMdlId = Hu3DHookFuncCreate(oldModelP->hookFunc);
    Hu3DModelCameraSet(newMdlId, HU3D_CAM0);
    newModelP = &Hu3DData[newMdlId];
    newModelP->hookData = newParticleP = HuMemDirectMallocNum(HEAP_MODEL, sizeof(MB2_PARTICLE), newModelP->mallocNo);
    newParticleP->anim = oldParticleP->anim;
    newParticleP->num = oldParticleP->num;
    num = newParticleP->num;
    newParticleP->blendMode = HU3D_PARTICLE_BLEND_NORMAL;
    newParticleP->dispAttr = oldParticleP->dispAttr;
    newParticleP->hook = NULL;
    newParticleP->hookMdlP = NULL;
    newParticleP->count = 0;
    newParticleP->attr = MB2_PARTICLE_ATTR_NONE;
    newParticleP->prevCount = 0;
    newParticleP->mode = newParticleP->time = 0;
    newParticleP->data = particleDataP = HuMemDirectMallocNum(HEAP_MODEL, sizeof(MB2_PARTICLE_DATA)*num, newModelP->mallocNo);
    for(i=0; i<num; i++, particleDataP++) {
        particleDataP->scale = 0;
        particleDataP->rot.x = particleDataP->rot.y = particleDataP->rot.z = 0;
        particleDataP->animTime = 0;
        particleDataP->animSpeed = 1;
        particleDataP->pos.x = ((frand()&0x7F)-64)*20;
        particleDataP->pos.y = ((frand()&0x7F)-64)*30;
        particleDataP->pos.z = ((frand()&0x7F)-64)*20;
        particleDataP->color.r = particleDataP->color.g = particleDataP->color.b = particleDataP->color.a = 255;
        particleDataP->animNo = 0;
    }
    newParticleP->vertex = pos = HuMemDirectMallocNum(HEAP_MODEL, sizeof(HuVecF)*num*4, newModelP->mallocNo);
    for(i=0; i<num*4; i++, pos++) {
        pos->x = pos->y = pos->z = 0;
    }
    newParticleP->st = st = HuMemDirectMallocNum(HEAP_MODEL, sizeof(HuVec2f)*num*4, newModelP->mallocNo);
    for(i=0; i<num; i++) {
        st->x = 0;
        st->y = 0;
        st++;
        st->x = 1;
        st->y = 0;
        st++;
        st->x = 1;
        st->y = 1;
        st++;
        st->x = 0;
        st->y = 1;
        st++;
    }
    newParticleP->dlSize = oldParticleP->dlSize;
    newParticleP->dl = oldParticleP->dl;
    return newMdlId;
}

static HuVecF basePos[] = {
    { -0.5f,  0.5f, 0.0f },
    {  0.5f,  0.5f, 0.0f },
    {  0.5f, -0.5f, 0.0f },
    { -0.5f, -0.5f, 0.0f }
};

static HuVec2f baseST[] = {
    { 0.0f, 0.0f },
    { 0.25f, 0.0f },
    { 0.25f, 0.25f },
    { 0.0f, 0.25f },
};
static void ParticleDraw(HU3DMODEL *modelP, Mtx *mtx)
{
    MB2_PARTICLE *effP;
    MB2_PARTICLE_DATA *effDataP;
    HuVecF *vtx;
    HuVec2f *st;
    HuVecF *scaleVtxP;
    s16 i;
    s16 j;
    HuVecF *initVtxP;
    s16 bmpFmt;
    s16 row;
    s16 col;
    MB2_PARTICLE_HOOK hook;
    
    Mtx mtxInv;
    Mtx mtxPos;
    Mtx mtxRotZ;
    HuVecF scaleVtx[4];
    HuVecF finalVtx[4];
    HuVecF initVtx[4];
    ROMtx basePosMtx;
    
    effP = modelP->hookData;
    if(!shadowModelDrawF) {
        if(effP->hookMdlP && effP->hookMdlP != modelP){
            ParticleDraw(effP->hookMdlP, mtx);
        }
        GXLoadPosMtxImm(*mtx, GX_PNMTX0);
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        if(shadowModelDrawF) {
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ONE, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        } else {
            bmpFmt = (effP->anim->bmp->dataFmt & 0xF);
            if(bmpFmt == ANIM_BMP_I8 || bmpFmt == ANIM_BMP_I4) {
                GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_ZERO);
            } else {
                GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
            }
            if(effP->dispAttr & MB2_PARTICLE_DISPATTR_ZBUF_OFF) {
                GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            } else if(modelP->attr & HU3D_ATTR_ZWRITE_OFF) {
                GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
            } else {
                GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
            }
        }
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        HuSprTexLoad(effP->anim, 0, GX_TEXMAP0, GX_REPEAT, GX_REPEAT, GX_LINEAR);
        GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
        GXSetZCompLoc(GX_FALSE);
        switch (effP->blendMode) {
            case HU3D_PARTICLE_BLEND_NORMAL:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
                break;
            case HU3D_PARTICLE_BLEND_ADDCOL:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
                break;
            case HU3D_PARTICLE_BLEND_INVCOL:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVSRCALPHA, GX_LO_NOOP);
                break;
        }
        if(HmfInverseMtxF3X3(*mtx, mtxInv) == FALSE) {
            PSMTXIdentity(mtxInv);
        }
        PSMTXReorder(mtxInv, basePosMtx);
        if(effP->hook) {
            hook = effP->hook;
            hook(modelP, effP, mtx);
        }
        effDataP = effP->data;
        vtx = effP->vertex;
        st = effP->st;
        if(effP->dispAttr & MB2_PARTICLE_DISPATTR_CAMERA_ROT) {
            MTXIdentity(mtxInv);
            MTXIdentity(*(Mtx *)(&basePosMtx));
            initVtx[0] = basePos[0];
            initVtx[1] = basePos[1];
            initVtx[2] = basePos[2];
            initVtx[3] = basePos[3];
        } else {
            PSMTXROMultVecArray(basePosMtx, &basePos[0], initVtx, 4);
        }
        for(i=0; i<effP->num; i++, effDataP++) {
            if(!effDataP->scale) {
                vtx->x = vtx->y = vtx->z = 0;
                vtx++;
                vtx->x = vtx->y = vtx->z = 0;
                vtx++;
                vtx->x = vtx->y = vtx->z = 0;
                vtx++;
                vtx->x = vtx->y = vtx->z = 0;
                vtx++;
            } else if(effP->dispAttr & MB2_PARTICLE_DISPATTR_ROT3D) {
                VECScale(&basePos[0], &scaleVtx[0], effDataP->scale);
                VECScale(&basePos[1], &scaleVtx[1], effDataP->scale);
                VECScale(&basePos[2], &scaleVtx[2], effDataP->scale);
                VECScale(&basePos[3], &scaleVtx[3], effDataP->scale);
                mtxRot(mtxPos, effDataP->rot.x, effDataP->rot.y, effDataP->rot.z);
                PSMTXMultVecArray(mtxPos, scaleVtx, finalVtx, 4);
                VECAdd(&finalVtx[0], &effDataP->pos, vtx++);
                VECAdd(&finalVtx[1], &effDataP->pos, vtx++);
                VECAdd(&finalVtx[2], &effDataP->pos, vtx++);
                VECAdd(&finalVtx[3], &effDataP->pos, vtx++);
            } else if(!effDataP->rot.z) {
                scaleVtxP = scaleVtx;
                initVtxP = initVtx;
                VECScale(initVtxP++, scaleVtxP, effDataP->scale);
                VECAdd(scaleVtxP++, &effDataP->pos, vtx++);
                VECScale(initVtxP++, scaleVtxP, effDataP->scale);
                VECAdd(scaleVtxP++, &effDataP->pos, vtx++);
                VECScale(initVtxP++, scaleVtxP, effDataP->scale);
                VECAdd(scaleVtxP++, &effDataP->pos, vtx++);
                VECScale(initVtxP++, scaleVtxP, effDataP->scale);
                VECAdd(scaleVtxP++, &effDataP->pos, vtx++);
            } else {
                VECScale(&basePos[0], &scaleVtx[0], effDataP->scale);
                VECScale(&basePos[1], &scaleVtx[1], effDataP->scale);
                VECScale(&basePos[2], &scaleVtx[2], effDataP->scale);
                VECScale(&basePos[3], &scaleVtx[3], effDataP->scale);
                MTXRotRad(mtxRotZ, 'Z', effDataP->rot.z);
                PSMTXConcat(mtxInv, mtxRotZ, mtxPos);
                PSMTXMultVecArray(mtxPos, scaleVtx, finalVtx, 4);
                VECAdd(&finalVtx[0], &effDataP->pos, vtx++);
                VECAdd(&finalVtx[1], &effDataP->pos, vtx++);
                VECAdd(&finalVtx[2], &effDataP->pos, vtx++);
                VECAdd(&finalVtx[3], &effDataP->pos, vtx++);

            }
        }
        effDataP = effP->data;
        st = effP->st;
        if(!(effP->dispAttr & MB2_PARTICLE_DISPATTR_NOANIM)) {
            for(i=0; i<effP->num; i++, effDataP++) {
                row = effDataP->animNo & 0x3;
                col = (effDataP->animNo >> 2) & 0x3;
                for(j=0; j<4; j++, st++) {
                    st->x = (0.25f*row)+baseST[j].x;
                    st->y = (0.25f*col)+baseST[j].y;
                }
            }
        } else {
            for(i=0; i<effP->num; i++, effDataP++) {
                for(j=0; j<4; j++, st++) {
                    st->x = 4*baseST[j].x;
                    st->y = 4*baseST[j].y;
                }
            }
        }
        DCFlushRangeNoSync(effP->vertex, effP->num*sizeof(HuVecF)*4);
        DCFlushRangeNoSync(effP->st, effP->num*sizeof(HuVec2f)*4);
        DCFlushRangeNoSync(effP->data, effP->num*sizeof(MB2_PARTICLE_DATA));
        PPCSync();
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSETARRAY(GX_VA_POS, effP->vertex, effP->num * sizeof(HuVecF) * 4, sizeof(HuVecF), true);
        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSETARRAY(GX_VA_CLR0, &effP->data->color, effP->num * sizeof(MB2_PARTICLE_DATA), sizeof(MB2_PARTICLE_DATA), true);
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSETARRAY(GX_VA_TEX0, effP->st, effP->num * sizeof(HuVec2f) * 4, sizeof(HuVec2f), true);
        GXCallDisplayList(effP->dl, effP->dlSize);
        if(shadowModelDrawF == FALSE) {
            if(!(effP->attr & MB2_PARTICLE_ATTR_COUNTER_UPDATE)) {
                effP->count++;
            }
            if(effP->prevCount != 0 && effP->prevCount <= effP->count) {
                if(effP->attr & MB2_PARTICLE_ATTR_COUNTER_RESET) {
                    effP->count = 0;
                }
                effP->count = effP->prevCount;
            }
        }
    }
}

/* the 5 / 0:05 timer (MP5 gamemes timer, MP4 MGSeq timer in mp5eng_rainbow.c) */
static void MB2_TimerObjUpdate(OMOBJ *obj)
{
    if (MBKillCheck()) {
        mb2ev_TimerObj = 0;
    }
    if (mb2ev_TimerObj > mb2ev_TimerValue) {
        mb2ev_TimerGameMesId = -1;
    } else if (mb2ev_TimerObj == mb2ev_TimerValue) {
        mb2ev_TimerGameMesId = GameMesCreate(GAMEMES_MES_TIMER, (mb2ev_TimerObj + 58) / 60, -1, -1);
    } else if (mb2ev_TimerObj < mb2ev_TimerValue) {
        if (mb2ev_TimerGameMesId != -1) {
            GameMesDispSet(mb2ev_TimerGameMesId, GAMEMES_DISP_UPDATE, (mb2ev_TimerObj + 58) / 60);
        }
        if (mb2ev_TimerObj <= 0) {
            if (mb2ev_TimerGameMesId != -1) {
                GameMesDispSet(mb2ev_TimerGameMesId, GAMEMES_DISP_SET, -1);
            }
            mb2ev_TimerGameMesId = -1;
            omDelObj(mbObjMan, obj);
            return;
        }
    }
    mb2ev_TimerObj--;
}

/* the generator's meter flashes at the power reached */
static void MB2_DentyuObjFlash(OMOBJ *obj)
{
    if (MBKillCheck()) {
        obj->work[0] = 0;
    }
    if (obj->work[0] == 0) {
        omDelObj(mbObjMan, obj);
        return;
    }
    obj->work[1]++;
    if ((obj->work[1] & 3) == 0) {
        obj->work[2] ^= 1;
    }
    if (obj->work[2] & 1) {
        MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_METER], obj->trans.x * MBMotionMaxTimeGet(mb2_Work.mdlId[MB2_MDL_METER]));
    } else {
        MBMotionTimeSet(mb2_Work.mdlId[MB2_MDL_METER], 0.0f);
    }
}

static void MB2_WaterSplashUpdate(OMOBJ *obj)
{
    HuVecF pos;
    GXColor color;
    float colorOfs;
    int layerNo;

    if (--obj->work[0] == 0 || MBKillCheck()) {
        omDelObj(mbObjMan, obj);
    }
    pos.x = obj->trans.x + (1.5f * (100.0f * (0.5f - MB2_RAND7F())));
    pos.z = obj->trans.z + (1.5f * (100.0f * (0.5f - MB2_RAND7F())));
    pos.y = obj->trans.y + (0.5f * (100.0f * (0.5f - MB2_RAND7F())));
    colorOfs = 32.0f * MB2_RAND7F();
    color.r = 200.0f + colorOfs;
    color.g = 200.0f + colorOfs;
    color.b = 220.0f + colorOfs;
    color.a = 32.0f + (32.0f * MB2_RAND7F());
    if ((obj->work[0] & 7) == 0) {
        layerNo = 1;
    } else {
        layerNo = 0;
    }
    MB2_SplashEffCreateRandX(&pos, color, layerNo, 1.0f);
}

static s16 MB2_WindGuru2MasuNoGet(s16 masuId, int no)
{
    u32 num;
    int stop;
    int i;

    if (no == -1) {
        num = *mb2_SaveWorkP;
    } else {
        num = no;
    }
    stop = ((MBMasuGet(MASU_LAYER_DEFAULT, masuId)->flag & MB2EV_MASU_WINDGURU_MASK) >> 7) + num;
    if (stop >= 5) {
        stop -= 4;
    }
    for (i = 1; i <= MBMasuNumGet(MASU_LAYER_DEFAULT); i++) {
        MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, i);

        if ((masuP->flag & MB2EV_MASU_WINDGURU_MASK) && ((masuP->flag & MB2EV_MASU_WINDGURU_MASK) >> 7) == stop) {
            break;
        }
    }
    if (i > MBMasuNumGet(MASU_LAYER_DEFAULT)) {
        i = masuId;
    }
    return i;
}

static s16 MB2_RainbowMasuNoEndGet(s16 masuId)
{
    s16 linkTbl[16];
    MASU *masuP;
    int linkNum;
    int no;
    int i;

    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    no = masuP->flag & MB2EV_MASU_RAINBOW_MASK;
    if (no == 2 || no == 4 || no == 6 || no == 8) {
        return -1;
    }
    if (masuP->flag & MB2EV_MASU_RAINBOW_MASK) {
        masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
        for (i = 0; i < masuP->linkNum; i++) {
            if (MBMasuFlagGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]) & MB2EV_MASU_BRIDGE_HIDDEN) {
                break;
            }
        }
        if (i < masuP->linkNum) {
            linkNum = MB2_MasuLinkGet(masuP->linkTbl[i], linkTbl, TRUE, TRUE);
            for (i = 0; i < linkNum; i++) {
                if (masuId != linkTbl[i]) {
                    break;
                }
            }
            if (i < linkNum) {
                return linkTbl[i];
            }
        }
    }
    return -1;
}

static BOOL MB2_PathCheck(s16 masuId)
{
    if (MB2_PathLenGet(masuId, 25, FALSE) != -1) {
        return TRUE;
    }
    return FALSE;
}

/* COM: steps from masuId to a star spot within len steps (allF: rainbows too), -1 if none */
static s16 MB2_PathLenGet(s16 masuId, s16 len, s16 allF)
{
    mb2_PathMasuNo = len;
    mb2_PathLen = len;
    mb2_PathAllF = allF;
    mb2_PathValidF = FALSE;
    PathCheck(masuId, len);
    if (mb2_PathValidF) {
        return mb2_PathLen;
    }
    return -1;
}

static s16 PathCheck(s16 masuId, s16 len)
{
    s16 linkTbl[16];
    MASU *masuP;
    MASU *rainbowP;
    s16 endMasu;
    int linkNum;
    int no;
    int i;
    int j;
    BOOL result;

    result = FALSE;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    if (MBMasuTypeGet(MASU_LAYER_DEFAULT, masuId) == MASU_TYPE_STAR) {
        if (mb2_PathMasuNo - len < mb2_PathLen) {
            mb2_PathLen = mb2_PathMasuNo - len;
        }
        mb2_PathValidF = TRUE;
        return TRUE;
    }
    if (MBMasuTypeGet(MASU_LAYER_DEFAULT, masuId) != MASU_TYPE_NONE && MBMasuTypeGet(MASU_LAYER_DEFAULT, masuId) != MASU_TYPE_STAR) {
        len--;
    }
    if (len >= 0) {
        for (i = 0; i < masuP->linkNum; i++) {
            if ((MBMasuFlagGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]) & (MBBranchFlagGet() | MASU_FLAG_BLOCKL | MASU_FLAG_BLOCKR)) == 0
                && PathCheck(masuP->linkTbl[i], len)) {
                result = TRUE;
            }
        }
    }
    if (mb2_PathAllF && len < mb2_PathMasuNo - 1 && (masuP->flag & MB2EV_MASU_RAINBOW_MASK)) {
        /* MP5 has MB2_RainbowMasuNoEndGet inlined here */
        rainbowP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
        no = rainbowP->flag & MB2EV_MASU_RAINBOW_MASK;
        endMasu = -1;
        if (no == 2 || no == 4 || no == 6 || no == 8) {
            endMasu = -1;
        } else if (rainbowP->flag & MB2EV_MASU_RAINBOW_MASK) {
            rainbowP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
            for (i = 0; i < rainbowP->linkNum; i++) {
                if (MBMasuFlagGet(MASU_LAYER_DEFAULT, rainbowP->linkTbl[i]) & MB2EV_MASU_BRIDGE_HIDDEN) {
                    break;
                }
            }
            if (i < rainbowP->linkNum) {
                linkNum = MB2_MasuLinkGet(rainbowP->linkTbl[i], linkTbl, TRUE, TRUE);
                for (j = 0; j < linkNum; j++) {
                    if (masuId != linkTbl[j]) {
                        break;
                    }
                }
                if (j < linkNum) {
                    endMasu = linkTbl[j];
                }
            }
        }
        if (endMasu != -1 && PathCheck(endMasu, len)) {
            result = TRUE;
        }
    }
    if (result) {
        return TRUE;
    }
    return FALSE;
}

static void MB2_CoinDispUpdate(int playerNo, int coinNum, int maxCoin)
{
    HuVecF pos;
    int motId;
    s16 dispId;

    motId = -1;
    MBPlayerRotateStart(playerNo, 0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    if (coinNum > 0) {
        MBPlayerPosGet(playerNo, &pos);
        pos.y += 250.0f;
        dispId = MBCoinDispCreateSe(&pos, coinNum);
    } else {
        dispId = -1;
    }
    if (coinNum <= 0) {
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINLOSE, 0x200);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_COINLOSE, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    } else if (coinNum < maxCoin) {
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINWIN, 0x1FB);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_COINWIN, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    } else {
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINWIN, 0x1FB);
        motId = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_345);
        MBPlayerMotionNoShiftSet(playerNo, motId, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    }
    do {
        do {
            HuPrcVSleep();
        } while (!MBPlayerMotionEndCheck(playerNo));
    } while (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != HU3D_MOTID_NONE);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    do {
        HuPrcVSleep();
    } while (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != HU3D_MOTID_NONE);
    if (dispId != -1) {
        while (!MBCoinDispKillCheck(dispId)) {
            HuPrcVSleep();
        }
    }
    if (motId != -1) {
        MBPlayerMotionKill(playerNo, motId);
    }
}

static float MB2_AngleDiff(float a, float b)
{
    float delta;

    if (a >= 360.0f) {
        a -= 360.0f;
    } else if (a < 0.0f) {
        a += 360.0f;
    }
    if (b >= 360.0f) {
        b -= 360.0f;
    } else if (b < 0.0f) {
        b += 360.0f;
    }
    delta = a - b;
    if (delta <= -180.0f) {
        delta += 360.0f;
    } else if (delta >= 180.0f) {
        delta -= 360.0f;
    }
    return delta;
}

static float MB2_AngleLerp(float a, float b, float step)
{
    float ret;
    float delta;

    if (a >= 360.0) {
        a -= 360.0;
    } else if (a < 0.0) {
        a += 360.0;
    }
    if (b >= 360.0) {
        b -= 360.0;
    } else if (b < 0.0) {
        b += 360.0;
    }
    delta = 360.0 + (a - b);
    if (fabs(delta) >= 360.0) {
        delta = fmod(delta, 360);
    }
    if (delta < 180.0) {
        if (delta <= step) {
            ret = delta;
        } else {
            ret = step;
        }
    } else if (360.0 - delta <= step) {
        ret = -(360.0 - delta);
    } else {
        ret = -step;
    }
    ret += b;
    if (ret >= 360.0) {
        ret -= 360.0;
    } else if (ret < 0.0) {
        ret += 360.0;
    }
    return ret;
}

static float fn_1_BF54(float t, float a, float b)
{
    float delta = MB2_AngleDiff(b, a);

    return MB2_AngleLerp(b, a, fabs(delta * t));
}

static int MB2_MasuLinkGet(s16 masuId, s16 *linkTbl, BOOL fwdF, BOOL backF)
{
    MASU *masuP;
    int num;
    int i;

    num = 0;
    if (fwdF) {
        masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
        num = masuP->linkNum;
        for (i = 0; i < num; i++) {
            linkTbl[i] = masuP->linkTbl[i];
        }
    }
    if (backF) {
        num += MBMasuLinkTblGet(MASU_LAYER_DEFAULT, masuId, &linkTbl[num]);
    }
    return num;
}

static HSFOBJECT *MB2_ModelObjPtrGet(HU3DMODEL *modelP, char *name)
{
    HSFDATA *hsf = modelP->hsf;

    return objCall(modelP, name, hsf->root);
}

static HSFOBJECT *objCall(HU3DMODEL *modelP, char *name, HSFOBJECT *obj)
{
    int i;
    HSFOBJECT *meshObj;
    HSFOBJECT *replicaObj;
    HSFOBJECT *ret;

    switch (obj->type) {
        case HSF_OBJ_NULL1:
        case HSF_OBJ_MESH:
        case HSF_OBJ_ROOT:
        case HSF_OBJ_JOINT:
        case HSF_OBJ_NULL2:
        case HSF_OBJ_NULL3:
        case HSF_OBJ_MAP:
            meshObj = obj;
            if (!strcmp(name, meshObj->name)) {
                return meshObj;
            }
            for (i = 0; i < meshObj->mesh.childrenCount; i++) {
                ret = objCall(modelP, name, meshObj->mesh.children[i]);
                if (ret) {
                    return ret;
                }
            }
            break;

        case HSF_OBJ_REPLICA:
            replicaObj = obj;
            if (!strcmp(name, replicaObj->name)) {
                return replicaObj;
            }
            for (i = 0; i < replicaObj->mesh.childrenCount; i++) {
                ret = objCall(modelP, name, replicaObj->mesh.children[i]);
                if (ret) {
                    return ret;
                }
            }
            break;
    }
    return NULL;
}

static float MB2_BezierCalc(float t, float a, float b, float c)
{
    float invT = 1.0 - t;
    float ret = (a * (invT * invT)) + (2.0 * (b * (invT * t))) + (c * (t * t));

    return ret;
}

static void MB2_BezierCalcV(float t, float *a, float *b, float *c, float *out)
{
    int i;

    for (i = 0; i < 3; i++) {
        *out++ = MB2_BezierCalc(t, *a++, *b++, *c++);
    }
}

static void MB2_HermiteCalc(float t, float *p0Coef, float *p1Coef, float *m0Coef, float *m1Coef)
{
    float t2 = t * t;
    float t3 = t * t2;
    float coef = ((3.0 * t2) - t3) - t3;

    *p0Coef = 1.0 - coef;
    *p1Coef = coef;
    *m0Coef = t + ((t3 - t2) - t2);
    *m1Coef = t3 - t2;
}

static float fn_1_CEB8(float t, float p0, float p1, float p2, float p3, float d)
{
    float pDelta;
    float p0Coef;
    float p1Coef;
    float m0Coef;
    float m1Coef;
    float ret;
    float m0;
    float m1;
    int pDeltai;

    pDelta = p2 - p1;
    pDeltai = p2 - p1;
    (void)pDeltai;
    if (p1 == p2) {
        m0 = pDelta;
    } else {
        m0 = d * (pDelta + (p1 - p0));
    }
    if (p1 == p3) {
        m1 = pDelta;
    } else {
        m1 = d * (pDelta + (p3 - p2));
    }
    MB2_HermiteCalc(t, &p0Coef, &p1Coef, &m0Coef, &m1Coef);
    return ret = (p0Coef * p1) + (p1Coef * p2) + (m0Coef * m0) + (m1Coef * m1);
}

static void MB2_HermiteCalcV(float t, HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out)
{
    float d = 0.5f;

    out->x = fn_1_CEB8(t, p0->x, p1->x, p2->x, p3->x, d);
    out->y = fn_1_CEB8(t, p0->y, p1->y, p2->y, p3->y, d);
    out->z = fn_1_CEB8(t, p0->z, p1->z, p2->z, p3->z, d);
}

/* ---- coins (32 coins the players pick up by touching them) ---- */

typedef struct MB2_Coin_s {
    int mdlId; //0x00
    BOOL useF; //0x04
    int mode; //0x08
    float height; //0x0C
    int maxTime; //0x10
    int time; //0x14
    HuVecF pos; //0x18
    HuVecF rot; //0x24
    HuVecF scale; //0x30
    HuVecF start; //0x3C
    HuVecF end; //0x48
    HuVecF playerPos[4]; //0x54
} MB2_COIN;

#define MB2_COIN_MAX 32

static void MB2_CoinInit(void)
{
    OMOBJ *obj;
    MB2_COIN *coinP;
    int i;
    int j;

    obj = mb2_CoinObj = MBAddObj(32768, 0, 0, MB2_CoinUpdate);
    obj->data = coinP = HuMemDirectMallocNum(HEAP_HEAP, MB2_COIN_MAX * sizeof(MB2_COIN), HU_MEMNUM_OVL);
    memset(coinP, 0, MB2_COIN_MAX * sizeof(MB2_COIN));
    mb2_CoinMaxDist.x = 100.0f;
    mb2_CoinMaxDist.y = 170.0f;
    mb2_CoinMaxDist.z = 0.0f;
    for (i = 0; i < MB2_COIN_MAX; i++, coinP++) {
        coinP->mdlId = Hu3DModelCreateData(BOARD_HSF_coin);
        Hu3DModelCameraSet(coinP->mdlId, HU3D_CAM0);
        Hu3DModelDispOff(coinP->mdlId);
        coinP->useF = FALSE;
        coinP->mode = 0;
        coinP->height = 0.0f;
        coinP->time = 0;
        coinP->maxTime = 0;
        for (j = 0; j < 4; j++) {
            MBPlayerPosGet(j, &coinP->playerPos[j]);
        }
    }
}

static void MB2_CoinUpdate(OMOBJ *obj)
{
    MB2_COIN *coinP;
    HuVecF playerPos;
    HuVecF prevPos;
    HuVecF dir;
    HuVecF pos;
    HuVecF vel;
    GXColor color;
    float t;
    float dist;
    float angle;
    float speed;
    float angleV;
    float intensity;
    int i;
    int j;
    BOOL hitF;
    BOOL getF;

    coinP = obj->data;
    if (MBKillCheck() || mb2_CoinObj == NULL) {
        for (i = 0; i < MB2_COIN_MAX; i++, coinP++) {
            Hu3DModelKill(coinP->mdlId);
            coinP->mdlId = HU3D_MODELID_NONE;
        }
        omDelObj(mbObjMan, obj);
        mb2_CoinObj = NULL;
        return;
    }
    for (i = 0; i < MB2_COIN_MAX; i++, coinP++) {
        if (!coinP->useF) {
            continue;
        }
        getF = FALSE;
        switch (coinP->mode) {
            case 0:
                t = (float)(++coinP->time) / coinP->maxTime;
                VECSubtract(&coinP->end, &coinP->start, &pos);
                VECScale(&pos, &pos, t);
                VECAdd(&pos, &coinP->start, &pos);
                pos.y += coinP->height * sind(180.0f * t);
                coinP->pos = pos;
                coinP->rot.y += 10.0f;
                if (t >= 1.0f) {
                    coinP->mode++;
                    coinP->time = 0;
                }
                break;

            case 1:
                coinP->pos = coinP->end;
                coinP->rot.y += 10.0f;
                break;
        }
        if (coinP->mode <= 2) {
            for (j = 0; j < 4; j++) {
                MBPlayerPosGet(j, &playerPos);
                prevPos = coinP->playerPos[j];
                VECSubtract(&coinP->pos, &playerPos, &dir);
                hitF = FALSE;
                if (playerPos.y >= prevPos.y) {
                    if (coinP->pos.y >= prevPos.y && coinP->pos.y <= playerPos.y + mb2_CoinMaxDist.y) {
                        hitF = TRUE;
                    } else if (coinP->pos.y <= prevPos.y + mb2_CoinMaxDist.y && coinP->pos.y >= playerPos.y) {
                        hitF = TRUE;
                    }
                }
                if (mb2_CoinMaxDist.z < 0.0f) {
                    hitF = TRUE;
                }
                if (hitF) {
                    dist = (dir.x * dir.x) + (dir.z * dir.z);
                    if (dist > 0.0f) {
                        dist = sqrtf(dist);
                    }
                    if (dist < mb2_CoinMaxDist.x) {
                        MBPlayerCoinAdd(j, 1);
                        MBAudFXPlay(MSM_SE_CMN_08);
                        getF = TRUE;
                    }
                }
                coinP->playerPos[j] = playerPos;
            }
        }
        Hu3DModelPosSet(coinP->mdlId, coinP->pos.x, coinP->pos.y, coinP->pos.z);
        Hu3DModelRotSet(coinP->mdlId, coinP->rot.x, coinP->rot.y, coinP->rot.z);
        Hu3DModelScaleSet(coinP->mdlId, coinP->scale.x, coinP->scale.y, coinP->scale.z);
        if (getF || FALSE) {
            coinP->useF = FALSE;
            Hu3DModelDispOff(coinP->mdlId);
            if (getF) {
                for (angle = 0.0f, j = 0; j < 32; j++) {
                    angle += 22.5f * (1.0f + MB2_RAND7F());
                    pos = coinP->pos;
                    speed = 2.5f * (1.0f + MB2_RAND7F());
                    angleV = 45.0f - (90.0f * MB2_RAND7F());
                    vel.x = speed * (sind(angle) * cosd(angleV));
                    vel.y = speed * (cosd(angle) * cosd(angleV));
                    vel.z = speed * sind(angleV);
                    intensity = MB2_RAND7F();
                    color.r = 192.0f + (63.0f * intensity);
                    color.g = 192.0f + (63.0f * intensity);
                    color.b = 64.0f + (63.0f * intensity);
                    color.a = 192.0f + (63.0f * MB2_RAND7F());
                    MB2_CoinEffCreate(pos, vel, 100.0f * (0.3f + (0.1f * MB2_RAND7F())), 0.016666668f * (1.0f + (0.5f * MB2_RAND7F())), 0.0f, color);
                }
                return;
            }
        }
    }
}

static void MB2_CoinClose(void)
{
    mb2_CoinObj = NULL;
}

static int MB2_CoinNumGet(void)
{
    MB2_COIN *coinP;
    int num;
    int i;

    num = 0;
    if (mb2_CoinObj == NULL) {
        return 0;
    }
    coinP = mb2_CoinObj->data;
    for (i = 0; i < MB2_COIN_MAX; i++, coinP++) {
        if (coinP->useF) {
            num++;
        }
    }
    return num;
}

static int MB2_CoinCreate(HuVecF *start, HuVecF *end, int time, float height)
{
    MB2_COIN *coinP;
    int i;

    if (mb2_CoinObj == NULL) {
        return -1;
    }
    coinP = mb2_CoinObj->data;
    for (i = 0; i < MB2_COIN_MAX; i++, coinP++) {
        if (!coinP->useF) {
            break;
        }
    }
    if (i >= MB2_COIN_MAX) {
        return -1;
    }
    coinP->useF = TRUE;
    coinP->mode = 0;
    coinP->height = height;
    coinP->maxTime = time;
    coinP->time = 0;
    if (start != NULL) {
        coinP->start = *start;
    }
    if (end != NULL) {
        coinP->end = *end;
    }
    coinP->pos = coinP->start;
    coinP->rot.x = coinP->rot.y = coinP->rot.z = 0.0f;
    coinP->scale.x = coinP->scale.y = coinP->scale.z = 1.0f;
    coinP->rot.y = 360.0f * MB2_RAND7F();
    Hu3DModelPosSet(coinP->mdlId, coinP->pos.x, coinP->pos.y, coinP->pos.z);
    Hu3DModelRotSet(coinP->mdlId, coinP->rot.x, coinP->rot.y, coinP->rot.z);
    Hu3DModelScaleSet(coinP->mdlId, coinP->scale.x, coinP->scale.y, coinP->scale.z);
    Hu3DModelTPLvlSet(coinP->mdlId, 1.0f);
    Hu3DModelDispOn(coinP->mdlId);
    return i;
}

static int MB2_CoinEffCreateRand(HuVecF *pos, int dir, float scale, float speed, float rangeX, float rangeY, float ofsZ)
{
    HuVecF effPos;
    HuVecF vel;
    GXColor color;
    float intensity;

    if (mb2_CoinEffObj == NULL) {
        return -1;
    }
    effPos.x = pos->x + (rangeX * (-0.5f + MB2_RAND7F()));
    effPos.y = pos->y + (rangeY * (-0.5f + MB2_RAND7F()));
    effPos.z = pos->z + ofsZ;
    vel.x = 0.0f;
    vel.z = 0.0f;
    switch (dir) {
        case 1:
            vel.y = -1.0f * (1.0f + (0.2f * MB2_RAND7F()));
            break;
        case 2:
            vel.y = 1.0f + (0.2f * MB2_RAND7F());
            break;
        default:
            vel.y = 0.0f;
            break;
    }
    intensity = MB2_RAND7F();
    color.r = 192.0f + (63.0f * intensity);
    color.g = 192.0f + (63.0f * intensity);
    color.b = 192.0f + (63.0f * intensity);
    color.a = 192.0f + (63.0f * MB2_RAND7F());
    return MB2_CoinEffCreate(effPos, vel, scale, speed, 0.0f, color);
}

static int MB2_CoinEffCreateColRand(HuVecF *pos, int dir, float scale, float speed, float rangeX, float rangeY, float ofsZ)
{
    HuVecF effPos;
    HuVecF vel;
    GXColor color;

    if (mb2_CoinEffObj == NULL) {
        return -1;
    }
    effPos.x = pos->x + (rangeX * (-0.5f + MB2_RAND7F()));
    effPos.y = pos->y + (rangeY * (-0.5f + MB2_RAND7F()));
    effPos.z = pos->z + ofsZ;
    vel.x = 0.0f;
    vel.z = 0.0f;
    switch (dir) {
        case 1:
            vel.y = -1.0f * (1.0f + (0.2f * MB2_RAND7F()));
            break;
        case 2:
            vel.y = 1.0f + (0.2f * MB2_RAND7F());
            break;
        default:
            vel.y = 0.0f;
            break;
    }
    color = mb2ev_CoinEffColTbl[(frand() & 0x7FFF) % 7];
    return MB2_CoinEffCreate(effPos, vel, scale, speed, 0.0f, color);
}

/* ---- fountain spray (two MP5 effect models, layers 1 and 2) ---- */

typedef struct MB2_SplashEffWork_s {
    int mdlId[2];
    int num[2];
    ANIMDATA *animP;
} MB2_SPLASH_EFF_WORK;

static void MB2_SplashEffInit(void)
{
    OMOBJ *obj;
    MB2_SPLASH_EFF_WORK *work;
    ANIMDATA *animP;
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    int i;
    int j;

    obj = mb2_SplashEffObj = MBAddObj(32768, 0, 0, MB2_SplashEffUpdate);
    obj->data = work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MB2_SPLASH_EFF_WORK), HU_MEMNUM_OVL);
    memset(work, 0, sizeof(MB2_SPLASH_EFF_WORK));
    work->animP = animP = HuSprAnimRead(HuDataReadNum(W02_ANM_splash, HU_MEMNUM_OVL));
    for (i = 0; i < 2; i++) {
        work->mdlId[i] = MBEffCreate(animP, 256);
        effP = Hu3DData[work->mdlId[i]].hookData;
        for (effDataP = effP->data, j = 0; j < effP->num; j++, effDataP++) {
            effDataP->dispF = FALSE;
        }
        /* MP5 port: MP5 tests the loop counter (always 256) instead of i, so both models go on layer 2 with blend 1 */
        if (j == 0) {
            Hu3DModelLayerSet(work->mdlId[i], 1);
            effP->blendMode = MB_EFFECT_BLEND_NORMAL;
        } else {
            Hu3DModelLayerSet(work->mdlId[i], 2);
            effP->blendMode = MB_EFFECT_BLEND_ADDCOL;
        }
        MBEffAttrSet(work->mdlId[i], MB_EFFECT_ATTR_STOPCNT);
        work->num[i] = 0;
    }
}

static void MB2_SplashEffUpdate(OMOBJ *obj)
{
    MB2_SPLASH_EFF_WORK *work;
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    float t;
    int i;
    int j;

    work = obj->data;
    if (MBKillCheck() || mb2_SplashEffObj == NULL) {
        for (i = 0; i < 2; i++) {
            if (work->mdlId[i] != -1) {
                MBEffKill(work->mdlId[i]);
            }
            work->mdlId[i] = -1;
        }
        omDelObj(mbObjMan, obj);
        mb2_SplashEffObj = NULL;
        return;
    }
    for (i = 0; i < 2; i++) {
        effP = Hu3DData[work->mdlId[i]].hookData;
        for (effDataP = effP->data, j = 0; j < effP->num; j++, effDataP++) {
            if (!effDataP->dispF) {
                continue;
            }
            VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
            effDataP->vel.y -= effDataP->accel.y;
            t = (float)effDataP->time / effDataP->parManId;
            effDataP->time--;
            effDataP->color.a = effDataP->accel.z * t;
            if (t <= 0.0f) {
                effDataP->dispF = FALSE;
                work->num[i]--;
            }
        }
    }
}

static void MB2_SplashEffClose(void)
{
    mb2_SplashEffObj = NULL;
}

static int MB2_SplashEffNumGet(void)
{
    MB2_SPLASH_EFF_WORK *work;

    if (mb2_SplashEffObj == NULL) {
        return 0;
    }
    work = mb2_SplashEffObj->data;
    return work->num[0] + work->num[1];
}

static void MB2_SplashEffCreate(HuVecF *pos, HuVecF *vel, GXColor color, s16 time, int layerNo, float scale, float rotZ, float gravity)
{
    MB2_SPLASH_EFF_WORK *work;
    HU3DMODEL *modelP;
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    int i;

    work = mb2_SplashEffObj->data;
    if (mb2_SplashEffObj == NULL) {
        return;
    }
    if (layerNo == 0) {
        modelP = &Hu3DData[work->mdlId[0]];
    } else {
        modelP = &Hu3DData[work->mdlId[1]];
    }
    effP = modelP->hookData;
    for (effDataP = effP->data, i = 0; i < effP->num; i++, effDataP++) {
        if (!effDataP->dispF) {
            break;
        }
    }
    if (i >= effP->num) {
        return;
    }
    effDataP->parManId = time; /* MP5 uses this field as the start time */
    effDataP->time = time;
    effDataP->pos = *pos;
    effDataP->scale = scale;
    effDataP->color = color;
    effDataP->rot.z = rotZ;
    effDataP->animBank = 0;
    effDataP->animNo = 0;
    effDataP->animSpeed = 0.0f;
    effDataP->animTime = 0.0f;
    effDataP->dispF = TRUE;
    if (vel == NULL) {
        effDataP->vel.x = effDataP->vel.y = effDataP->vel.z = 0.0f;
    } else {
        effDataP->vel = *vel;
    }
    effDataP->accel.y = gravity;
    effDataP->accel.z = color.a;
    work->num[(layerNo == 0) ? 0 : 1]++;
}

static void MB2_SplashEffCreateRandX(HuVecF *pos, GXColor color, int layerNo, float scale)
{
    HuVecF vel;
    s16 time;
    float rotZ;

    vel.x = 0.0f;
    vel.z = 0.0f;
    vel.y = 5.0f * (0.8f + (0.1f * MB2_RAND7F()));
    time = 60.0f * (0.25f + (0.05f * MB2_RAND7F()));
    rotZ = 360.0f * MB2_RAND7F();
    MB2_SplashEffCreate(pos, &vel, color, time, layerNo, scale * (100.0f * (0.75f + (0.5f * MB2_RAND7F()))), rotZ, 0.8166667f);
}

/* ---- the three arrows of the cloud cannon ---- */

static void MB2_YajiInit(HuVecF *pos)
{
    OMOBJ *obj;
    int *timeP;
    float angle;
    int i;

    obj = mb2_YajiObj = MBAddObj(32768, 3, 0, MB2_YajiUpdate);
    obj->data = timeP = HuMemDirectMallocNum(HEAP_HEAP, sizeof(int), HU_MEMNUM_OVL);
    *timeP = 0;
    for (i = 0; i < 3; i++) {
        angle = yajiAngleTbl[i];
        obj->mdlId[i] = Hu3DModelCreateData(BOARD_HSF_yaji);
        Hu3DModelCameraSet(obj->mdlId[i], HU3D_CAM0);
        Hu3DModelDispOff(obj->mdlId[i]);
        Hu3DModelLayerSet(obj->mdlId[i], 3);
        Hu3DModelPosSet(obj->mdlId[i], pos->x + (3.0 * (100.0 * sind(angle))), 100.0f + pos->y, pos->z + (3.0 * (100.0 * cosd(angle))));
        Hu3DModelRotSet(obj->mdlId[i], 0.0f, angle, 0.0f);
    }
    obj->work[0] = 1;
    obj->stat |= OM_STAT_MODELPAUSE;
}

static void MB2_YajiUpdate(OMOBJ *obj)
{
    int *timeP;
    HU3DMODEL *modelP;
    float scale;
    int i;

    timeP = obj->data;
    if (MBKillCheck() || mb2_YajiObj == NULL) {
        omDelObj(mbObjMan, obj);
        mb2_YajiObj = NULL;
        return;
    }
    for (i = 0; i < 3; i++) {
        modelP = &Hu3DData[obj->mdlId[i]];
        scale = modelP->scale.z;
        if (modelP->attr & HU3D_ATTR_DISPOFF) {
            continue;
        }
        if (obj->work[0] == i) {
            *timeP += 6;
            scale = 2.0 + fabs(sind(*timeP % 360));
        } else {
            if (scale > 2.0f) {
                scale -= 0.1f;
            }
            if (scale < 2.0f) {
                scale += 0.1f;
            }
        }
        Hu3DModelScaleSet(obj->mdlId[i], scale, scale, scale);
    }
}

static void MB2_YajiClose(void)
{
    mb2_YajiObj = NULL;
}

static void MB2_YajiHiliteSet(int no)
{
    OMOBJ *obj = mb2_YajiObj;
    int *timeP = obj->data;

    if (mb2_YajiObj != NULL) {
        obj->work[0] = no;
        *timeP = 0;
    }
}

static void MB2_YajiDispSet(BOOL dispF)
{
    OMOBJ *obj = mb2_YajiObj;
    int *timeP = obj->data;
    int i;

    if (mb2_YajiObj != NULL) {
        for (i = 0; i < 3; i++) {
            if (dispF) {
                Hu3DModelDispOn(obj->mdlId[i]);
            } else {
                Hu3DModelDispOff(obj->mdlId[i]);
            }
        }
        *timeP = 0;
    }
}

/* ---- rainbow strips (hook model, up to 8) ---- */

typedef struct MB2_RainbowStrip_s {
    BOOL useF; //0x00
    int vtxNum; //0x04
    HuVecF *vtx; //0x08
    HuVecF *rot; //0x0C
    HuVecF *pos; //0x10
    HuVec2f *st; //0x14
    GXColor *colors; //0x18
    GXColor color; //0x1C
    void *dl; //0x20
    u32 dlSize; //0x24
} MB2_RAINBOW_STRIP;

typedef struct MB2_RainbowWork_s {
    HU3DMODELID mdlId; //0x00
    ANIMDATA *animP; //0x04
    MB2_RAINBOW_STRIP *strip; //0x08
} MB2_RAINBOW_WORK;

#define MB2_RAINBOW_MAX 8

static void MB2_RainbowObjInit(void)
{
    OMOBJ *obj;
    MB2_RAINBOW_WORK *work;
    HU3DMODEL *modelP;
    MB2_RAINBOW_STRIP *stripP;
    int i;

    obj = mb2_RainbowObj = MBAddObj(32768, 0, 0, MB2_RainbowObjUpdate);
    obj->data = work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MB2_RAINBOW_WORK), HU_MEMNUM_OVL);
    memset(work, 0, sizeof(MB2_RAINBOW_WORK));
    work->mdlId = Hu3DHookFuncCreate((void *)RainbowObjDraw); /* MP5 port: MP4 hooks take Mtx, MP5 Mtx * (same pointer) */
    Hu3DModelCameraSet(work->mdlId, HU3D_CAM0);
    Hu3DModelLayerSet(work->mdlId, 3);
    modelP = &Hu3DData[work->mdlId];
    modelP->pos.y = -100000.0f;
    modelP->pos.z = -100000.0f;
    modelP->hookData = work;
    work->animP = mb2_Work.rainbowAnim;
    work->strip = stripP = HuMemDirectMallocNum(HEAP_MODEL, MB2_RAINBOW_MAX * sizeof(MB2_RAINBOW_STRIP), modelP->mallocNo);
    memset(stripP, 0, MB2_RAINBOW_MAX * sizeof(MB2_RAINBOW_STRIP));
    for (i = 0; i < MB2_RAINBOW_MAX; i++, stripP++) {
        stripP->useF = FALSE;
    }
}

static void MB2_RainbowObjUpdate(OMOBJ *obj)
{
    MB2_RAINBOW_WORK *work;
    int i;

    work = obj->data;
    if (MBKillCheck() || mb2_RainbowObj == NULL) {
        Hu3DModelKill(work->mdlId);
        omDelObj(mbObjMan, obj);
        mb2_RainbowObj = NULL;
        return;
    }
    for (i = 0; i < MB2_RAINBOW_MAX; i++) {
    }
}

static void MB2_RainbowObjClose(void)
{
    mb2_RainbowObj = NULL;
}

static int MB2_RainbowObjCreate(HuVecF *vtx, int vtxNum, BOOL revF)
{
    MB2_RAINBOW_WORK *work;
    MB2_RAINBOW_STRIP *stripP;
    HU3DMODEL *modelP;
    HuVecF p0, p1, p2, p3;
    HuVecF dir;
    HuVecF *outP;
    HuVecF *posP;
    HuVec2f *stP;
    GXColor *colorP;
    void *dlBuf;
    float len;
    int segNum;
    int num;
    int no;
    int i;
    int j;

    if (mb2_RainbowObj == NULL) {
        return -1;
    }
    work = mb2_RainbowObj->data;
    stripP = work->strip;
    modelP = &Hu3DData[work->mdlId];
    for (no = 0; no < MB2_RAINBOW_MAX; no++, stripP++) {
        if (!stripP->useF) {
            break;
        }
    }
    if (no >= MB2_RAINBOW_MAX) {
        return -1;
    }
    stripP->useF = TRUE;
    stripP->vtx = outP = HuMemDirectMallocNum(HEAP_MODEL, vtxNum * 3 * sizeof(HuVecF), modelP->mallocNo);
    memset(stripP->vtx, 0, vtxNum * 3 * sizeof(HuVecF));
    for (i = 0; i < vtxNum - 1; i++) {
        if (i > 0) {
            p0 = vtx[i - 1];
        } else {
            p0 = vtx[i];
        }
        p1 = vtx[i];
        p2 = vtx[i + 1];
        if (i < vtxNum - 2) {
            p3 = vtx[i + 2];
        } else {
            p3 = vtx[i + 1];
        }
        for (j = 0; j < 3; j++) {
            MB2_HermiteCalcV(j / 3.0f, &p0, &p1, &p2, &p3, outP);
            outP++;
        }
    }
    segNum = vtxNum - 1;
    num = segNum * 3;
    stripP->vtxNum = num;
    stripP->rot = HuMemDirectMallocNum(HEAP_MODEL, num * sizeof(HuVecF), modelP->mallocNo);
    memset(stripP->rot, 0, num * sizeof(HuVecF));
    for (i = 0; i < num; i++) {
        if (i < num - 1) {
            VECSubtract(&stripP->vtx[i + 1], &stripP->vtx[i], &dir);
        }
        len = (dir.x * dir.x) + (dir.z * dir.z);
        if (len > 0.0f) {
            len = sqrtf(len);
        }
        stripP->rot[i].x = atan2d(len, dir.y);
        stripP->rot[i].y = atan2d(dir.x, dir.z);
        stripP->rot[i].z = 0.0f;
    }
    stripP->color.r = stripP->color.g = stripP->color.b = stripP->color.a = 255;
    stripP->pos = posP = HuMemDirectMallocNum(HEAP_MODEL, num * sizeof(HuVecF) * 2, modelP->mallocNo);
    memset(stripP->pos, 0, num * sizeof(HuVecF));
    stripP->st = stP = HuMemDirectMallocNum(HEAP_MODEL, segNum * 0x18 * 2, modelP->mallocNo);
    memset(stripP->st, 0, segNum * 0x18);
    stripP->colors = colorP = HuMemDirectMallocNum(HEAP_MODEL, segNum * 0xC * 2, modelP->mallocNo);
    memset(stripP->colors, 0, segNum * 0xC);
    for (i = 0; i < num; i++) {
        posP->x = stripP->vtx[i].x + (75.0 * sind(90.0f + stripP->rot[i].y));
        posP->z = stripP->vtx[i].z + (75.0 * cosd(90.0f + stripP->rot[i].y));
        posP->y = stripP->vtx[i].y;
        stP->x = 0.0f;
        stP->y = (1.0f / num) * i;
        colorP->r = colorP->g = colorP->b = 0xC0;
        if (i < 5) {
            colorP->a = 192.0f * (i / 5.0f);
        } else if (i > num - 5) {
            colorP->a = 192.0f * ((5 - (i - (num - 5))) / 5.0f);
        } else {
            colorP->a = 0xC0;
        }
        posP++;
        stP++;
        colorP++;
        posP->x = stripP->vtx[i].x + (75.0 * sind(stripP->rot[i].y - 90.0f));
        posP->z = stripP->vtx[i].z + (75.0 * cosd(stripP->rot[i].y - 90.0f));
        posP->y = stripP->vtx[i].y;
        stP->x = 1.0f;
        stP->y = (1.0f / num) * i;
        colorP->r = colorP->g = colorP->b = 0xFF;
        if (i < 5) {
            colorP->a = 192.0f * (i / 5.0f);
        } else if (i > num - 5) {
            colorP->a = 192.0f * ((5 - (i - (num - 5))) / 5.0f);
        } else {
            colorP->a = 0xC0;
        }
        posP++;
        stP++;
        colorP++;
    }
    DCFlushRange(stripP->pos, num * sizeof(HuVecF) * 2);
    DCFlushRange(stripP->st, segNum * 0x18 * 2);
    DCFlushRange(stripP->colors, segNum * 0xC * 2);
    dlBuf = HuMemDirectMallocNum(HEAP_MODEL, 0x10000, modelP->mallocNo);
    DCFlushRange(dlBuf, 0x10000);
    GXBeginDisplayList(dlBuf, 0x10000);
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, segNum * 6);
    if (!revF) {
        for (i = 0; i < num; i++) {
            GXPosition1x16(i * 2);
            GXColor1x16(i * 2);
            GXTexCoord1x16(i * 2);
            GXPosition1x16((i * 2) + 1);
            GXColor1x16((i * 2) + 1);
            GXTexCoord1x16((i * 2) + 1);
        }
    } else {
        for (i = num - 1; i >= 0; i--) {
            GXPosition1x16((i * 2) + 1);
            GXColor1x16(i * 2);
            GXTexCoord1x16((i * 2) + 1);
            GXPosition1x16(i * 2);
            GXColor1x16((i * 2) + 1);
            GXTexCoord1x16(i * 2);
        }
    }
    GXEnd();
    stripP->dlSize = GXEndDisplayList();
    stripP->dl = HuMemDirectMallocNum(HEAP_MODEL, stripP->dlSize, modelP->mallocNo);
    memcpy(stripP->dl, dlBuf, stripP->dlSize);
    DCFlushRange(stripP->dl, stripP->dlSize);
    HuMemDirectFree(dlBuf);
    return no;
}

static void MB2_RainbowObjAlphaSet(int no, u8 alpha)
{
    OMOBJ *obj = mb2_RainbowObj;

    if (mb2_RainbowObj != NULL) {
        MB2_RAINBOW_WORK *work = obj->data;

        work->strip[no].color.a = alpha;
    }
}

static int MB2_RainbowObjVtxTopGet(int no, HuVecF **vtx)
{
    if (mb2_RainbowObj != NULL) {
        MB2_RAINBOW_WORK *work = mb2_RainbowObj->data;
        MB2_RAINBOW_STRIP *stripP = &work->strip[no];

        *vtx = stripP->vtx;
        no = stripP->vtxNum;
    }
    return no;
}

static void RainbowObjDraw(HU3DMODEL *modelP, Mtx *mtx)
{
    MB2_RAINBOW_WORK *work;
    MB2_RAINBOW_STRIP *stripP;
    int i;

    if (mb2_RainbowObj == NULL) {
        return;
    }
    work = modelP->hookData;
    if (shadowModelDrawF) {
        return;
    }
    MTXCopy(Hu3DCameraMtx, *mtx);
    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A2, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    HuSprTexLoad(work->animP, 0, 0, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    for (i = 0, stripP = work->strip; i < MB2_RAINBOW_MAX; i++, stripP++) {
        if (!stripP->useF) {
            continue;
        }
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSETARRAY(GX_VA_POS, stripP->pos, stripP->vtxNum * 2 * sizeof(HuVecF), sizeof(HuVecF), true);
        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSETARRAY(GX_VA_CLR0, stripP->colors, stripP->vtxNum * 2 * sizeof(GXColor), sizeof(GXColor), true);
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSETARRAY(GX_VA_TEX0, stripP->st, stripP->vtxNum * 2 * sizeof(HuVec2f), sizeof(HuVec2f), true);
        GXSetTevColor(GX_TEVREG2, stripP->color);
        GXCallDisplayList(stripP->dl, stripP->dlSize);
    }
}

void Mp5RainbowCreate(void)
{
    Mb5BoardCreate(MBNO_WORLD_2, MB2_Create);
}

void Mp5RainbowDestroy(void)
{
    Mb5BoardDestroy(MB2_Kill);
}
