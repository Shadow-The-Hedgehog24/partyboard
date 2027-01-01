/* Pirate Dream (Mario Party 5 board 3), Pirate Dream thread 12-21: MP5's own board code. No C source exists for
   MP5's w03Dll, so this is hand-written C from the dtk split of Kyle's w03Dll.rel (m2c first pass, then checked
   function by function against the original with MP5's own compiler settings: 39 of 40 functions compile to
   75-100% the same instructions, the rest being register order). It runs here as it is; mp5board/mb5.h maps its
   MP5 board engine calls onto the MP4 engine (mp5engine.c). Changes from MP5 are marked "MP5 port". */
#include "mp5board/mb5.h"
#include "mp5board/datanum/board.h"
#include "mp5board/datanum/charmot.h"
#include "mp5board/datanum/w03.h"
#include "mp5board/messnum/board_w03.h"
#include "game/hsfex.h"
#include "game/minigame_seq.h"

/* MP5 port: MP5 gamemes.h timer = MP4's minigame sequence timer (MP4 board code uses it the same way, mg_coin.c) */
typedef s16 GAMEMESID;
#define GameMesTimerCreate(time) MGSeqCreate(1, (int)(time), -1, -1)
#define GameMesTimerValueSet(id, value) MGSeqParamSet((id), 1, (int)(value))
#define GameMesTimerEnd(id) MGSeqParamSet((id), 2, -1)
/* MP5 port: MP5 wipe.h WipeCheckEnd = MP4 WipeStatGet */

#ifndef MSM_SE_BD3_01
#define MSM_SE_BD3_01 1500
#endif
#ifndef MSM_SE_BD3_02
#define MSM_SE_BD3_02 1501
#endif
#ifndef MSM_SE_BD3_03
#define MSM_SE_BD3_03 1502
#endif
#ifndef MSM_SE_BD3_04
#define MSM_SE_BD3_04 1503
#endif
#ifndef MSM_SE_BD3_05
#define MSM_SE_BD3_05 1504
#endif
#ifndef MSM_SE_BD3_06
#define MSM_SE_BD3_06 1505
#endif
#ifndef MSM_SE_BD3_07
#define MSM_SE_BD3_07 1506
#endif
#ifndef MSM_SE_BD3_08
#define MSM_SE_BD3_08 1507
#endif
#ifndef MSM_SE_BD3_09
#define MSM_SE_BD3_09 1508
#endif
#ifndef MSM_SE_BD3_10
#define MSM_SE_BD3_10 1509
#endif
#ifndef MSM_SE_BD3_11
#define MSM_SE_BD3_11 1510
#endif
#ifndef MSM_SE_BD3_12
#define MSM_SE_BD3_12 1511
#endif

#define MB3EV_MASU_KUBI1 MASU_FLAG_BIT(5)
#define MB3EV_MASU_YYBONE MASU_FLAG_BIT(7)
#define MB3EV_MASU_ROCK MASU_FLAG_BIT(6)
#define MB3EV_MASU_ROCK_BITS 0x1018
#define MB3EV_MASU_TURUHASI MASU_FLAG_BIT(11)
#define MB3EV_MASU_YYHOU MASU_FLAG_BIT(13)
#define MB3EV_MASU_ASIBA MASU_FLAG_BIT(14)
#define MB3EV_MASU_KUBI_BITS 0x8020
#define MB3EV_MASU_HOU_BITS 0x300

#define MB3_OBJ_SHIP 0
#define MB3_OBJ_YYHOU 1
#define MB3_OBJ_GUIDE 2
#define MB3_OBJ_YYBONE 3
#define MB3_OBJ_NONE 4
#define MB3_OBJ_ASIBAUP 5
#define MB3_OBJ_ASIBADOWN 6
#define MB3_OBJ_ROLLROCK 7
#define MB3_OBJ_TURUHASI 8
#define MB3_OBJ_MAX 9

#define MB3_BONE_MAX 20

typedef struct MB3_Bone_s {
    HuVecF vel; //0x00
    u16 time; //0x0C
    s16 mdlId; //0x0E
    int seNo1; //0x10
    int seNo2; //0x14
} MB3_BONE;

typedef struct MB3_EvPlayer_s {
    int mode; //0x00
    int asibaNo; //0x04
    int rockMode; //0x08
    int no; //0x0C
    int state; //0x10
    int masuId; //0x14
    int count; //0x18
    float time; //0x1C
    float gravity; //0x20
    float rotY; //0x24
    s16 motId[2]; //0x28
    float unk2C; //0x2C
    int effMdlId; //0x30
    HuVecF pos; //0x34
    HuVecF rot; //0x40
    HuVecF vel; //0x4C
    float unk58[3]; //0x58
} MB3_EVPLAYER;

typedef struct MB3_CoinEff_s {
    s16 time; //0x00
    s16 mdlId; //0x02
    HuVecF pos; //0x04
    HuVecF vel; //0x10
    float rotY; //0x1C
    float scale; //0x20
} MB3_COINEFF;

typedef struct MB3_Work_s {
    int objMdlId[MB3_OBJ_MAX]; //0x00
    int guideMasu; //0x24
    int rockMasu; //0x28
    int asibaMasu[2]; //0x2C
    ANIMDATA *anim[4]; //0x34
    s16 takiEffMdlId[4]; //0x44
    s16 splash1EffMdlId[3]; //0x4C
    s16 splash2EffMdlId[3]; //0x52
    s16 eff58MdlId; //0x58
    s16 eff5AMdlId; //0x5A
    s16 evEffMdlId[2]; //0x5C
    s16 guideMotId[2]; //0x60
    HuVecF rockPos; //0x64
    int rockHitNum; //0x70
    BOOL yyBoneF; //0x74
    int kubiTimer[4]; //0x78
    MB3_BONE bone[MB3_BONE_MAX]; //0x88
    MB3_EVPLAYER player[4]; //0x268
    MB3_COINEFF coinEff[8]; //0x3F8
} MB3_WORK;

static HuVecF mb3ev_AsibaPosTbl[8] = {
    { 0, 3443.403f, -1884.013f },
    { 0, 3300.175f, -969.244f },
    { 0, 3142.127f, -829.8f },
    { 0, 1363.629f, -754.184f },
    { 0, 1344.007f, -325.654f },
    { 0, 1235.695f, -239.724f },
    { 0, 1.0f, -154.724f },
    { 0, 1.0f, 345.276f },
};

static unsigned int mb3_ObjFileTbl[MB3_OBJ_MAX] = {
    W03_HSF_ship,
    W03_HSF_yyHou,
    W03_HSF_guide,
    W03_HSF_yyBone,
    HU_DATANUM_NONE,
    W03_HSF_asibaUp,
    W03_HSF_asibaDown,
    W03_HSF_rollRock,
    W03_HSF_turuhasi
};

static HuVecF mb3ev_TakiEffPosTbl[3] = {
    { 0, 3345, -1885 },
    { 0, 1285, -775 },
    { 0, -35, -185 },
};

static OMOBJ *mb3_MainObj;
static MB3_WORK mb3_Work;
static MBMODELID mb3_MainMdlId;

void MB3_Create(void);
void MB3_ObjectCreate(void);
void MB3_Kill(void);
void MB3_MainObjUpdate(OMOBJ *obj);
void MB3_Splash1EffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB3_Splash2EffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB3_LightSet(void);
void MB3_LightReset(void);
int MB3Ev_MasuHatena(int playerNo);
void MB3_Stub(void);
int MB3Ev_MasuWalkPre(int playerNo);
int MB3Ev_MasuWalkPost(int playerNo);
void MB3Ev_KubiBone(MASU *masuP, int no);
void MB3Ev_YYHou(int playerNo);
void MB3_ImpactEffUpdate(MBMODELID mdlId, int time);
void MB3_ImpactEffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB3_ImpactEffPosSet(HuVecF *pos, float rotX, float rotY);
void MB3Ev_RollRock(int playerNo);
void MB3_RollRockPathUpdate(void);
void MB3_RollRockEffUpdate(HuVecF *pos);
void MB3_RollRockEffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB3_RollRockDustCreate(HuVecF *pos);
void MB3Ev_Turuhasi(int playerNo);
void MB3_TuruhasiEffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB3_TuruhasiEffCreate(MB3_EVPLAYER *evPlayer);
void MB3Ev_Asiba(int playerNo);
void MB3_AsibaPlayerUpdate(void);
float MB3_AsibaMinYGet(int no, HuVecF *pos);
void MB3_TakiEffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix);
void MB3_AsibaPlayerEffCreate(MB3_EVPLAYER *evPlayer, int type);
void MB3_CoinEffInit(void);
void MB3_CoinEffClose(void);
void MB3_CoinEffCreate(HuVecF *pos);
void MB3_CoinEffUpdate(void);
float MB3_DistRatioGet(HuVecF *a, HuVecF *b, HuVecF *dir);
int MB3Ev_BitGet(u16 flag, int mask);
u32 MB3Ev_MasuFlagGet(int value, int mask);

void MB3_Create(void)
{
    int boardNo = MBBoardNoGet();
    HuAudSndGrpSetSet(MSM_GRP_BD3);
    memset(&mb3_Work, 0, sizeof(mb3_Work));
    MBMasuCreate(W03_BIN_masuData);
    mb3_MainMdlId = MBModelCreate(W03_HSF_map, NULL, FALSE);
    MBModelPosSet(mb3_MainMdlId, 0, 0, 0);
    MBModelAttrSet(mb3_MainMdlId, HU3D_MOTATTR_LOOP);
    MBScrollInit(W03_HSF_scrollCol, 20000, -1700);
    {
        HuVecF cameraPos = { 0, 0, -4500 };
        HuVecF cameraRot = { -33, 0, 0 };
        HuVecF mapCameraPos = { -250, 0, -1700 };
        HuVecF mapCameraRot = { -78, 0, 0 };
        MBOpeningViewSet(&cameraRot, &cameraPos, 20000);
        MBMapViewCameraSet(&mapCameraRot, &mapCameraPos, 20000);
    }
    MBLightHookSet(MB3_LightSet, MB3_LightReset);
    MBCapsuleColCreate(W03_HSF_capsuleCol);
    MBBranchFlagSet(MB3EV_MASU_ROCK);
    MBBranchFlagSet(MASU_FLAG_BIT(1));
    MB3_ObjectCreate();
    HuDataDirClose(DATA_w03);
    MBMasuWalkPreHookSet(MB3Ev_MasuWalkPre);
    MBMasuWalkPostHookSet(MB3Ev_MasuWalkPost);
    MBMasuHatenaHookSet(MB3Ev_MasuHatena);
    mb3_MainObj = MBAddObj(32768, 0, 0, MB3_MainObjUpdate);
}

void MB3_ObjectCreate(void)
{
    int i;
    MBMODELID mdlId;
    for(i=0; i<MB3_OBJ_MAX; i++) {
        mb3_Work.objMdlId[i] = MB_MODEL_NONE;
        if(mb3_ObjFileTbl[i] != HU_DATANUM_NONE) {
            mb3_Work.objMdlId[i] = mdlId = MBModelCreate(mb3_ObjFileTbl[i], NULL, FALSE);
            MBModelPosSet(mdlId, 0, 0, 0);
            MBMotionSpeedSet(mdlId, 0);
        }
    }
    {
        int mdlId = mb3_Work.objMdlId[MB3_OBJ_SHIP];
        MBModelAttrSet(mdlId, HU3D_MOTATTR_LOOP);
        MBMotionSpeedSet(mdlId, 1);
    }
    MBModelDispSet(mb3_Work.objMdlId[MB3_OBJ_TURUHASI], FALSE);
    for(i=0; i<MB3_BONE_MAX; i++) {
        mb3_Work.bone[i].mdlId = MB_MODEL_NONE;
        mb3_Work.bone[i].mdlId = mdlId = MBModelCreate(W03_HSF_bone, NULL, TRUE);
        MBModelPosSet(mdlId, 0, 0, 0);
        MBModelAttrSet(mdlId, HU3D_MOTATTR_LOOP);
        MBModelDispSet(mdlId, FALSE);
    }
    if(mb3_Work.objMdlId[MB3_OBJ_GUIDE] > 0) {
        int masuId = MBMasuFlagFind(MASU_LAYER_DEFAULT, MB3EV_MASU_TURUHASI, MB3EV_MASU_TURUHASI);
        MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
        MASU *guideMasuP;
        u16 linkMasu = -1;
        int mdlId;
        for(i=0; i<masuP->linkNum; i++) {
            linkMasu = masuP->linkTbl[i];
            if(MBMasuGet(MASU_LAYER_DEFAULT, linkMasu)->linkNum == 0) {
                break;
            }
            linkMasu = -1;
        }
        if((s16)linkMasu < 0) {
            linkMasu = masuId;
        }
        mb3_Work.guideMasu = linkMasu;
        guideMasuP = MBMasuGet(MASU_LAYER_DEFAULT, linkMasu);
        mdlId = mb3_Work.objMdlId[MB3_OBJ_GUIDE];
        MBModelDispSet(mdlId, FALSE);
        MBModelPosSetV(mdlId, &guideMasuP->pos);
        MBModelRotSet(mdlId, 0, HuAtan(masuP->pos.x-guideMasuP->pos.x, masuP->pos.z-guideMasuP->pos.z), 0);
        mb3_Work.guideMotId[0] = MBMotionCreate(mdlId, W03_HSF_guideMot1);
        mb3_Work.guideMotId[1] = MBMotionCreate(mdlId, W03_HSF_guideMot2);
        MBMotionNoSet(mdlId, mb3_Work.guideMotId[0], 0);
        MBMotionSpeedSet(mdlId, 0);
    }
    if(mb3_Work.objMdlId[MB3_OBJ_ASIBAUP] > 0) {
        int masuNum = MBMasuNumGet(MASU_LAYER_DEFAULT);
        int masuId;
        for(masuId=1; masuId<=masuNum; masuId++) {
            MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
            if(masuP->flag & MB3EV_MASU_ASIBA) {
                if(masuP->pos.y > 2000) {
                    mb3_Work.asibaMasu[0] = masuId;
                } else {
                    mb3_Work.asibaMasu[1] = masuId;
                }
            }
        }
    }
    mb3_Work.anim[0] = HuSprAnimRead(HuDataReadNum(W03_ANM_taki, HU_MEMNUM_OVL));
    mb3_Work.anim[1] = HuSprAnimRead(HuDataReadNum(W03_ANM_splash, HU_MEMNUM_OVL));
    mb3_Work.anim[2] = HuSprAnimRead(HuDataReadNum(W03_ANM_dust, HU_MEMNUM_OVL));
    mb3_Work.anim[3] = HuSprAnimRead(HuDataReadNum(W03_ANM_smoke, HU_MEMNUM_OVL));
    for(i=0; i<4; i++) {
        mb3_Work.takiEffMdlId[i] = MBEffCreate(mb3_Work.anim[0], 64);
        MBEffHookSet(mb3_Work.takiEffMdlId[i], MB3_TakiEffHook);
        Hu3DModelLayerSet(mb3_Work.takiEffMdlId[i], 3);
    }
    for(i=0; i<3; i++) {
        mb3_Work.splash1EffMdlId[i] = MBEffCreate(mb3_Work.anim[1], 192);
        MBEffHookSet(mb3_Work.splash1EffMdlId[i], MB3_Splash1EffHook);
        Hu3DModelLayerSet(mb3_Work.splash1EffMdlId[i], 2);
        Hu3DModelPosSetV(mb3_Work.splash1EffMdlId[i], &mb3ev_TakiEffPosTbl[i]);
        mb3_Work.splash2EffMdlId[i] = MBEffCreate(mb3_Work.anim[1], 48);
        MBEffHookSet(mb3_Work.splash2EffMdlId[i], MB3_Splash2EffHook);
        Hu3DModelLayerSet(mb3_Work.splash2EffMdlId[i], 2);
        Hu3DModelPosSet(mb3_Work.splash2EffMdlId[i], mb3ev_TakiEffPosTbl[i].x, mb3ev_TakiEffPosTbl[i].y, mb3ev_TakiEffPosTbl[i].z+50);
        MBAudFXEmiterSet(MSM_SE_BD3_01, &mb3ev_TakiEffPosTbl[i]);
    }
    mb3_Work.eff58MdlId = MBEffCreate(mb3_Work.anim[2], 1);
    mb3_Work.eff5AMdlId = MBEffCreate(mb3_Work.anim[3], 1);
}

void MB3_Kill(void)
{
    int i;
    if(mb3_MainMdlId >= 0) {
        MBModelKill(mb3_MainMdlId);
        mb3_MainMdlId = MB_MODEL_NONE;
    }
    MBCameraModelViewSet(MB_MODEL_NONE, NULL, NULL, -1, 45, 63);
    for(i=0; i<MB3_OBJ_MAX; i++) {
        if(mb3_Work.objMdlId[i] >= 0) {
            MBModelKill(mb3_Work.objMdlId[i]);
        }
        mb3_Work.objMdlId[i] = MB_MODEL_NONE;
    }
    for(i=0; i<MB3_BONE_MAX; i++) {
        if(mb3_Work.bone[i].mdlId >= 0) {
            MBModelKill(mb3_Work.bone[i].mdlId);
        }
        mb3_Work.bone[i].mdlId = MB_MODEL_NONE;
    }
    for(i=0; i<4; i++) {
        if(mb3_Work.takiEffMdlId[i] >= 0) {
            MBEffKill(mb3_Work.takiEffMdlId[i]);
        }
        mb3_Work.takiEffMdlId[i] = MB_MODEL_NONE;
    }
    for(i=0; i<3; i++) {
        if(mb3_Work.splash1EffMdlId[i] >= 0) {
            MBEffKill(mb3_Work.splash1EffMdlId[i]);
        }
        mb3_Work.splash1EffMdlId[i] = MB_MODEL_NONE;
        if(mb3_Work.splash2EffMdlId[i] >= 0) {
            MBEffKill(mb3_Work.splash2EffMdlId[i]);
        }
        mb3_Work.splash2EffMdlId[i] = MB_MODEL_NONE;
    }
    if(mb3_Work.eff58MdlId >= 0) {
        MBEffKill(mb3_Work.eff58MdlId);
    }
    if(mb3_Work.eff5AMdlId >= 0) {
        MBEffKill(mb3_Work.eff5AMdlId);
    }
    mb3_Work.eff58MdlId = mb3_Work.eff5AMdlId = MB_MODEL_NONE;
}

void MB3_MainObjUpdate(OMOBJ *obj)
{
    MBCAMERA *cameraP;
    int i;
    MB3_BONE *boneP;
    HuVecF pos;
    Mtx mtx;
    if(MBKillCheck()) {
        if(mb3_MainObj) {
            omDelObj(mbObjMan, mb3_MainObj);
        }
        return;
    }
    cameraP = MBCameraGet();
    for(i=0; i<4; i++) {
        if(mb3_Work.kubiTimer[i]) {
            mb3_Work.kubiTimer[i]--;
        }
    }
    for(boneP=&mb3_Work.bone[0], i=0; i<MB3_BONE_MAX; i++, boneP++) {
        if(boneP->time) {
            MBMODELID mdlId = boneP->mdlId;
            boneP->time--;
            if(boneP->time == 0) {
                MBModelDispSet(mdlId, FALSE);
                boneP->seNo2 = boneP->seNo1 = -1;
            } else {
                if(boneP->vel.y < 13.333333f) {
                    boneP->vel.y += 0.1388889f;
                }
                MBModelPosGet(mdlId, &pos);
                VECAdd(&pos, &boneP->vel, &pos);
                MBModelPosSetV(mdlId, &pos);
                if(boneP->seNo1 >= 0) {
                    HuAudFXEmiterUpDate(boneP->seNo1, &pos);
                }
                if(boneP->seNo2 >= 0) {
                    HuAudFXEmiterUpDate(boneP->seNo2, &pos);
                }
            }
        }
    }
    if(mb3_Work.yyBoneF) {
        Hu3DModelObjMtxGet(MBModelIdGet(mb3_Work.objMdlId[MB3_OBJ_YYBONE]), "yybone3-bnhook", mtx);
        MBMasuMtxSet(MBMasuFlagMatchFind(MASU_LAYER_DEFAULT, MB3EV_MASU_YYBONE), mtx);
        if(MBMotionEndCheck(mb3_Work.objMdlId[MB3_OBJ_YYBONE])) {
            mb3_Work.yyBoneF = FALSE;
        }
    }
}

void MB3_Splash1EffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    static float radius[3] = { 250, 250, 250 };
    int i;
    MBEFFECTDATA *effDataP;
    if(effP->count == 0) {
        effDataP = effP->data;
        for(i=0; i<effP->num; i++, effDataP++) {
            effDataP->scale = 0;
            effDataP->color.a = 0;
            effDataP->time = -(i >> 3);
        }
        effP->count = 1;
    }
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time < 0) {
            effDataP->time++;
            continue;
        }
        if(effDataP->time == 0) {
            float colorOfs;
            effDataP->time++;
            effDataP->rot.z = 360*MBEffRandF();
            colorOfs = MBEffRandF();
            effDataP->color.r = 0.98f*(160+(70*colorOfs));
            effDataP->color.g = 0.98f*(200+(40*colorOfs));
            effDataP->color.b = 0.98f*(180+(55*colorOfs));
            effDataP->vel.x = 1.6666666f*(0.8f*MBEffSRandF());
            effDataP->vel.z = 1.6666666f+(1.6666666f*(2.0f*MBEffRandF()));
            effDataP->vel.y = 6.6666665f+(1.6666666f*(4.0f*MBEffRandF()));
            effDataP->parManId = effP->num >> 3;
            effDataP->pos.x = radius[0]*MBEffSRandF();
            effDataP->pos.z = 100.0f*(0.3f*MBEffSRandF());
            effDataP->pos.y = 100.0f*(0.5f*MBEffRandF());
            effDataP->color.a = 180+(70*MBEffRandF());
            effDataP->scale = 60+(40*MBEffRandF());
        }
        VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
        effDataP->vel.y += -0.5444445f;
        effDataP->parManId--;
        if(effDataP->parManId <= 0) {
            effDataP->time = 0;
            effDataP->scale = 0;
            effDataP->color.a = 0;
        } else if(effDataP->parManId < 10) {
            if(effDataP->color.a >= 20) {
                effDataP->color.a -= 20;
            }
            effDataP->scale += 5;
        }
    }
}

void MB3_Splash2EffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    static float radius[3] = { 250, 250, 250 };
    int i;
    MBEFFECTDATA *effDataP;
    if(effP->count == 0) {
        effDataP = effP->data;
        for(i=0; i<effP->num; i++, effDataP++) {
            effDataP->scale = 0;
            effDataP->color.a = 0;
            effDataP->time = -(i >> 1);
        }
        effP->count = 1;
        effP->blendMode = MB_EFFECT_BLEND_ADDCOL;
    }
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time < 0) {
            effDataP->time++;
            continue;
        }
        if(effDataP->time == 0) {
            float colorOfs;
            effDataP->time++;
            effDataP->rot.z = 360*MBEffRandF();
            colorOfs = MBEffRandF();
            effDataP->color.r = effDataP->color.g = effDataP->color.b = 255;
            effDataP->vel.x = 1.6666666f*(0.8f*MBEffSRandF());
            effDataP->vel.z = 1.6666666f+(1.6666666f*(4.0f*MBEffRandF()));
            effDataP->vel.y = 4.1666665f+(1.6666666f*(2.5f*MBEffRandF()));
            effDataP->parManId = effP->num >> 1;
            effDataP->pos.x = radius[0]*MBEffSRandF();
            effDataP->pos.z = (100.0f*(0.3f*MBEffSRandF()))-50;
            effDataP->pos.y = 50+(100.0f*(1.5f*MBEffRandF()));
            effDataP->color.a = 20+(20*MBEffRandF());
            effDataP->scale = 120+(50*MBEffRandF());
        }
        VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
        effDataP->vel.y += -0.5444445f;
        effDataP->parManId--;
        if(effDataP->parManId <= 0) {
            effDataP->time = 0;
            effDataP->scale = 0;
            effDataP->color.a = 0;
        } else if(effDataP->parManId < 10) {
            if(effDataP->color.a >= 10) {
                effDataP->color.a -= 10;
            }
            effDataP->scale += 5;
        }
    }
}

void MB3_LightSet(void)
{
    Hu3DShadowCreate(45, 1000, 250000);
    Hu3DShadowTPLvlSet(0.3f);
    Hu3DBGColorSet(0, 0, 0);
    Hu3DModelLightInfoSet(MBModelIdGet(mb3_MainMdlId), 1);
}

void MB3_LightReset(void)
{

}

int MB3Ev_MasuHatena(int playerNo)
{
    u16 flag = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr)->flag;
    if(flag & MB3EV_MASU_TURUHASI) {
        MB3Ev_Turuhasi(playerNo);
    }
    if((flag & MB3EV_MASU_ROCK_BITS) && MB3Ev_BitGet(flag, MB3EV_MASU_ROCK_BITS) == 1) {
        MB3Ev_RollRock(playerNo);
    }
    if(flag & MB3EV_MASU_YYHOU) {
        MB3Ev_YYHou(playerNo);
    }
    if(flag & MB3EV_MASU_ASIBA) {
        MB3Ev_Asiba(playerNo);
    }
}

void MB3_Stub(void)
{

}

int MB3Ev_MasuWalkPre(int playerNo)
{

}

int MB3Ev_MasuWalkPost(int playerNo)
{
    MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr);
    u16 flag = masuP->flag;
    if((flag & MB3EV_MASU_YYBONE) && !mb3_Work.yyBoneF) {
        int mdlId = mb3_Work.objMdlId[MB3_OBJ_YYBONE];
        if(mdlId >= 0) {
            MBMotionTimeSet(mdlId, 0);
            MBMotionSpeedSet(mdlId, 1);
        }
        mb3_Work.yyBoneF = TRUE;
        MBAudFXPlay(MSM_SE_BD3_08);
    }
    if(flag & MB3EV_MASU_KUBI_BITS) {
        MB3Ev_KubiBone(masuP, MB3Ev_BitGet(flag, MB3EV_MASU_KUBI_BITS));
    }
    return FALSE;
}

void MB3Ev_KubiBone(MASU *masuP, int no)
{
    static float radius[4] = { 0, 10, 60, 0 };
    int i;
    int num;
    MB3_BONE *boneP;
    float angle;
    float speed;
    float baseAngle;
    MBMODELID mdlId;
    HuVecF pos;
    HuVecF rot;
    Mtx rotMtx;
    Mtx mtx;
    if(mb3_Work.kubiTimer[no] != 0) {
        return;
    }
    mb3_Work.kubiTimer[no] = 180;
    pos = masuP->pos;
    pos.y += 300;
    baseAngle = radius[no];
    num = 10;
    for(boneP=&mb3_Work.bone[0], i=0; i<MB3_BONE_MAX; i++, boneP++) {
        if(boneP->time != 0) {
            continue;
        }
        boneP->time = 180;
        angle = baseAngle+(20*MBEffSRandF());
        speed = 6.6666665f+(1.6666666f*(3.0f*MBEffRandF()));
        boneP->vel.x = speed*HuSin(angle);
        boneP->vel.z = speed*HuCos(angle);
        boneP->vel.y = (1.6666666f*(-2.0f*MBEffRandF()))-1.6666666f;
        MTXRotRad(mtx, 'Y', MTXDegToRad(angle));
        MTXRotRad(rotMtx, 'Z', MTXDegToRad(45*MBEffSRandF()));
        MTXConcat(rotMtx, mtx, mtx);
        Hu3DMtxRotGet(mtx, &rot);
        mdlId = boneP->mdlId;
        MBModelDispSet(mdlId, TRUE);
        MBModelPosSet(mdlId, pos.x+(100.0*(0.3*MBEffSRandF())), pos.y-(100.0*(0.3*MBEffRandF())), pos.z+(100.0*(0.3*MBEffSRandF())));
        MBModelRotSetV(mdlId, &rot);
        MBMotionTimeSet(mdlId, 6*MBEffRandF());
        boneP->seNo2 = boneP->seNo1 = -1;
        if(i == 0) {
            boneP->seNo1 = HuAudFXEmiterPlay(MSM_SE_BD3_03, &pos);
            boneP->seNo2 = HuAudFXEmiterPlay(MSM_SE_BD3_09, &pos);
        }
        if(--num <= 0) {
            break;
        }
    }
}

void MB3Ev_YYHou(int playerNo)
{
    MASU *masuP;
    int i;
    int time;
    int hitNum;
    int masuId;
    int mdlId;
    float scale;
    float rotY;
    float gravity;
    u16 linkMasu;
    MBMODELID effMdlId;
    int hitPlayer[4];
    HuVecF pos;
    HuVecF vel;
    HuVecF effPos;
    HuVecF rot;
    u16 flag;
    Mtx mtx;
    Mtx rotMtx;
    
    time = 0;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr);
    MBPlayerMotIdleSet(playerNo);
    flag = masuP->flag;
    effMdlId = MBModelCreate(BOARD_HSF_effExplode, NULL, FALSE);
    MBModelLayerSet(effMdlId, 6);
    MBModelDispSet(effMdlId, FALSE);
    hitPlayer[0] = hitPlayer[1] = hitPlayer[2] = hitPlayer[3] = -1;
    mb3_Work.evEffMdlId[0] = MBEffCreate(mb3_Work.anim[3], 32);
    MBEffAttrSet(mb3_Work.evEffMdlId[0], MB_EFFECT_ATTR_UPAUSE);
    MBEffHookSet(mb3_Work.evEffMdlId[0], MB3_ImpactEffHook);
    Hu3DModelLayerSet(mb3_Work.evEffMdlId[0], 3);
    if(TRUE) {
        mdlId = mb3_Work.objMdlId[MB3_OBJ_YYHOU];
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0, 8, HU3D_MOTATTR_NONE);
        MBPlayerPosGet(playerNo, &pos);
        Hu3DModelObjPosGet(MBModelIdGet(mb3_Work.objMdlId[MB3_OBJ_YYHOU]), "yy_hou2-thook", &vel);
        vel.y += 200;
        VECSubtract(&vel, &pos, &vel);
        vel.x /= 0.6f;
        vel.z /= 0.6f;
        vel.y = (vel.y/0.6f)-(0.5f*0.6f*-4900.0f);
        VECScale(&vel, &vel, 1.0f/60.0f);
        gravity = -4900.0f*(1.0f/3600.0f);
        MBPlayerRotSet(playerNo, 0, HuAtan(vel.x, vel.z), 0);
        for(i=0; i<3; i++) {
            HuPrcVSleep();
        }
        for(i=0; i<(int)(0.6f*60.0f); i++) {
            vel.y += gravity;
            VECAdd(&pos, &vel, &pos);
            MBPlayerPosSetV(playerNo, &pos);
            HuPrcVSleep();
        }
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMPEND, 0, 0, HU3D_MOTATTR_NONE);
        scale = 1;
        for(i=0; i<(int)30.0f; i++) {
            pos.y += -200.0f/30.0f;
            scale *= 0.95f;
            MBPlayerPosSetV(playerNo, &pos);
            MBPlayerScaleSet(playerNo, scale, scale, scale);
            HuPrcVSleep();
        }
        linkMasu = -1;
        for(i=0; i<masuP->linkNum; i++) {
            linkMasu = masuP->linkTbl[i];
            if(MBMasuGet(MASU_LAYER_DEFAULT, linkMasu)->linkNum == 0) {
                break;
            }
            linkMasu = -1;
        }
        if((s16)linkMasu < 0) {
            
        }
        MBCameraFocusSet(MB_MODEL_NONE);
        MBMotionSpeedSet(mdlId, 1);
        MBMotionTimeSet(mdlId, 0);
        MBAudFXPlay(MSM_SE_BD3_04);
        for(i=0; i<MBMotionMaxTimeGet(mdlId)-10; i++) {
            HuPrcVSleep();
        }
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 0, HU3D_MOTATTR_LOOP);
        MBPlayerPosGet(playerNo, &pos);
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_IDLE, 505);
        rotY = 0;
        vel.x = HuSin(210.0f)*HuCos(60.0f);
        vel.y = HuSin(60.0f);
        vel.z = HuCos(210.0f)*HuCos(60.0f);
        VECScale(&vel, &effPos, 200);
        VECAdd(&pos, &effPos, &effPos);
        MB3_ImpactEffPosSet(&effPos, 60, 200);
        MBAudFXPlay(MSM_SE_BD3_05);
        omVibrate(playerNo, 12, 4, 2);
        VECScale(&vel, &vel, 33.333332f);
        MBCameraQuakeSet(18, 500);
        for(i=0; i<30.0f; i++) {
            rotY += 18;
            MTXRotRad(mtx, 'Y', MTXDegToRad(rotY));
            MTXRotRad(rotMtx, 'X', MTXDegToRad(30.0f));
            MTXConcat(rotMtx, mtx, mtx);
            MTXRotRad(rotMtx, 'Y', MTXDegToRad(210.0f));
            MTXConcat(rotMtx, mtx, mtx);
            Hu3DMtxRotGet(mtx, &rot);
            MBPlayerRotSetV(playerNo, &rot);
            VECAdd(&pos, &vel, &pos);
            MBPlayerPosSetV(playerNo, &pos);
            scale += 0.3f*(1-scale);
            MBPlayerScaleSet(playerNo, scale, scale, scale);
            HuPrcVSleep();
        }
        MBPlayerScaleSet(playerNo, 1, 1, 1);
        masuId = MBMasuFlagFind(MASU_LAYER_DEFAULT, MB3Ev_MasuFlagGet((int)(3.0f*MBEffRandF())+1, MB3EV_MASU_HOU_BITS), MB3EV_MASU_HOU_BITS);
        hitNum = 0;
        for(i=0; i<4; i++) {
            if(masuId == GWPlayer[i].space_curr) {
                hitPlayer[i] = i;
                hitNum++;
            }
        }
        WipeColorSet(0, 0, 0);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
        MBEffKill(mb3_Work.evEffMdlId[0]);
        mb3_Work.evEffMdlId[0] = mb3_Work.evEffMdlId[1] = MB_MODEL_NONE;
        MBPlayerPosFixWarp(playerNo, masuId, TRUE);
        MBCameraFocusMasuSet(masuId);
        MBCameraSkipSet(FALSE);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
        masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
        pos = masuP->pos;
        pos.y += 1000;
        vel.x = vel.z = 0;
        vel.y = -5;
        MBPlayerRotSet(playerNo, 0, 0, 0);
        MBPlayerScaleSet(playerNo, 1, 1, 1);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0, 0, HU3D_MOTATTR_NONE);
        while(pos.y > masuP->pos.y) {
            if(pos.y-masuP->pos.y < 200 && MBPlayerMotionNoGet(playerNo) != MB_PLAYER_MOT_JUMPEND) {
                MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMPEND, 0, 0, HU3D_MOTATTR_NONE);
                time = 0;
                if(hitNum) {
                    MBModelDispSet(effMdlId, TRUE);
                    MBMotionTimeSet(effMdlId, 0);
                }
            }
            MBPlayerPosSetV(playerNo, &pos);
            MB3_ImpactEffUpdate(effMdlId, time++);
            HuPrcVSleep();
            VECAdd(&pos, &vel, &pos);
            vel.y += gravity;
        }
        GWPlayer[playerNo].space_curr = masuId;
        do {
            MB3_ImpactEffUpdate(effMdlId, time++);
            HuPrcVSleep();
        } while(!MBPlayerMotionEndCheck(playerNo));
        MBPlayerMotIdleSet(playerNo);
        for(i=0; i<30; i++) {
            MB3_ImpactEffUpdate(effMdlId, ++time);
            HuPrcVSleep();
        }
        if(hitNum) {
            MBModelDispSet(effMdlId, FALSE);
            for(i=0; i<4; i++) {
                if(hitPlayer[i] >= 0) {
                    MBPlayerMotionNoSet(i, MB_PLAYER_MOT_DIZZY, HU3D_MOTATTR_LOOP);
                }
            }
            for(i=0; i<4; i++) {
                if(hitPlayer[i] >= 0) {
                    MBCoinAddDispExec(i, -5, TRUE);
                }
            }
        }
        WipeColorSet(0, 0, 0);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
        for(i=0; i<4; i++) {
            if(hitPlayer[i] >= 0) {
                MBPlayerMotionNoSet(i, MB_PLAYER_MOT_IDLE, HU3D_MOTATTR_LOOP);
            }
        }
        MBMotionSpeedSet(mb3_Work.objMdlId[MB3_OBJ_YYHOU], 0);
        MBMotionTimeSet(mb3_Work.objMdlId[MB3_OBJ_YYHOU], 0);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
    MBModelKill(effMdlId);
}

void MB3_ImpactEffUpdate(MBMODELID mdlId, int time)
{
    HuVecF ofs = { 0, 0, -500 };
    HuVecF pos;
    Mtx mtx;
    float t;
    float scale;
    MTXInverse(Hu3DCameraMtx, mtx);
    MTXMultVec(mtx, &ofs, &pos);
    mtx[0][3] = mtx[1][3] = mtx[2][3] = 0;
    t = time/30.0f;
    scale = (1+(5*t))+(0.5*HuSin(16*(360*t)));
    scale *= 0.4f;
    MBModelPosSetV(mdlId, &pos);
    MBModelMtxSet(mdlId, &mtx);
    MBModelScaleSet(mdlId, scale, scale, scale);
}

void MB3_ImpactEffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    MBEFFECTDATA *effDataP = effP->data;
    int i;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time == 0) {
            continue;
        }
        VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
        effDataP->vel.x *= 0.9f;
        effDataP->vel.y *= 0.9f;
        effDataP->vel.z *= 0.9f;
        effDataP->scale += 6;
        effDataP->color.a = effDataP->color.a*0.98f;
        if(effDataP->time < 24.0f) {
            effDataP->color.a = 0.9f*effDataP->color.a;
        }
        if(--effDataP->time == 0) {
            effDataP->time = 0;
            effDataP->scale = 0;
            effDataP->color.a = 0;
        }
    }
}

void MB3_ImpactEffPosSet(HuVecF *pos, float rotX, float rotY)
{
    MBEFFECT *effP = Hu3DData[mb3_Work.evEffMdlId[0]].hookData;
    MBEFFECTDATA *effDataP;
    int i;
    u32 num;
    float angle;
    float colorOfs;
    HuVecF dir;
    HuVecF temp;
    Mtx mtx;
    Mtx rotMtx;
    MTXRotRad(mtx, 'X', MTXDegToRad(rotX));
    MTXRotRad(rotMtx, 'Y', MTXDegToRad(rotY));
    MTXConcat(mtx, rotMtx, mtx);
    mtx[0][3] += pos->x; /* MP5 port: MTXTransApply(mtx, mtx, pos) (PSMTXTransApply is not in MP4's main.dol) */
    mtx[1][3] += pos->y;
    mtx[2][3] += pos->z;
    effDataP = effP->data;
    num = 32;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time != 0) {
            continue;
        }
        effDataP->time = 60.0f*(0.7f+(0.5f*MBEffRandF()));
        angle = 360*MBEffSRandF();
        dir.x = HuCos(angle);
        dir.y = HuSin(angle);
        dir.z = 0.5f;
        VECScale(&dir, &temp, 20);
        MTXMultVec(mtx, &temp, &effDataP->pos);
        VECScale(&dir, &temp, 13.333333f+(1.6666666f*(7.0f*MBEffRandF())));
        MTXMultVecSR(mtx, &temp, &effDataP->vel);
        effDataP->rot.z = 360*MBEffRandF();
        effDataP->scale = 20+(20*MBEffRandF());
        effDataP->color.a = 100+(80*MBEffRandF());
        colorOfs = MBEffRandF();
        effDataP->color.r = 150+(70*colorOfs);
        effDataP->color.g = 144+(70*colorOfs);
        effDataP->color.b = 140+(70*colorOfs);
        if(--num < 1) {
            break;
        }
    }
}

void MB3Ev_RollRock(int playerNo)
{
    MASU *masuP;
    MASU *linkMasuP;
    MASU *nextMasuP;
    int i;
    int j;
    int mode;
    int seNo;
    int len;
    int maxLen;
    s16 startMasu;
    int masuNum;
    int mdlId;
    int wait;
    BOOL doneF;
    s16 masuId;
    float zoom;
    u16 flag;
    HuVecF rockPos;
    HuVecF dir;
    int playerNoSave;

    playerNoSave = playerNo;
    mode = 0;
    seNo = -1;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNoSave].space_curr);
    MBPlayerMotIdleSet(playerNo);
    flag = masuP->flag;
    memset(&mb3_Work.player[0], 0, sizeof(mb3_Work.player));
    for(i=0; i<4; i++) {
        MASU *playerMasuP = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[i].space_curr);
        for(j=0; j<playerMasuP->linkNum; j++) {
            u16 link = playerMasuP->linkTbl[j];
            if(MBMasuGet(MASU_LAYER_DEFAULT, (s16)link)->flag & MB3EV_MASU_ROCK) {
                mb3_Work.player[i].rockMode = 1;
                mb3_Work.player[i].masuId = (s16)link;
                break;
            }
        }
    }
    mb3_Work.rockHitNum = 0;
    masuNum = MBMasuNumGet(MASU_LAYER_DEFAULT);
    maxLen = 0;
    startMasu = 0;
    for(i=1; i<=masuNum; i++) {
        len = 0;
        linkMasuP = MBMasuGet(MASU_LAYER_DEFAULT, i);
        while((linkMasuP->flag & MB3EV_MASU_ROCK) && linkMasuP->linkNum != 0) {
            nextMasuP = NULL;
            for(j=0; j<linkMasuP->linkNum; j++) {
                nextMasuP = MBMasuGet(MASU_LAYER_DEFAULT, linkMasuP->linkTbl[j]);
                if(nextMasuP->flag & MB3EV_MASU_ROCK) {
                    break;
                }
                nextMasuP = NULL;
            }
            if(nextMasuP == NULL) {
                break;
            }
            linkMasuP = nextMasuP;
            len++;
        }
        if(maxLen < len) {
            startMasu = i;
            maxLen = len;
        }
    }
    mb3_Work.rockMasu = startMasu;
    MB3_RollRockPathUpdate();
    mdlId = mb3_Work.objMdlId[MB3_OBJ_ROLLROCK];
    MBMotionSpeedSet(mdlId, 0);
    MBMotionTimeSet(mdlId, 0);
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    zoom = MBCameraZoomGet();
    mb3_Work.evEffMdlId[0] = MBEffCreate(mb3_Work.anim[2], 32);
    MBEffAttrSet(mb3_Work.evEffMdlId[0], MB_EFFECT_ATTR_UPAUSE);
    MBEffHookSet(mb3_Work.evEffMdlId[0], MB3_TuruhasiEffHook);
    Hu3DModelLayerSet(mb3_Work.evEffMdlId[0], 3);
    mb3_Work.evEffMdlId[1] = MBEffCreate(mb3_Work.anim[3], 64);
    MBEffAttrSet(mb3_Work.evEffMdlId[1], MB_EFFECT_ATTR_UPAUSE);
    MBEffHookSet(mb3_Work.evEffMdlId[1], MB3_RollRockEffHook);
    Hu3DModelLayerSet(mb3_Work.evEffMdlId[1], 3);
    MBCameraFocusSet(MB_MODEL_NONE);
    Hu3DModelObjPosGet(MBModelIdGet(mdlId), "trap-iwa1", &dir);
    MBCameraPosTargetSetV(&dir);
    MBCameraZoomSet(3000);
    MBCameraSkipSet(FALSE);
    MBStarDispSetAll(FALSE);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
    MBCameraQuakeSet(60, 50);
    while(WipeCheckEnd()) {
        MBCameraPosTargetSetV(&dir);
        HuPrcVSleep();
    }
    MBMotionSpeedSet(mdlId, 1.2f);
    do {
        linkMasuP = MBMasuGet(MASU_LAYER_DEFAULT, mb3_Work.rockMasu);
        switch(mode) {
            case 0:
                if(MB3Ev_BitGet(linkMasuP->flag, MB3EV_MASU_ROCK_BITS) == 2) {
                    mode++;
                }
                break;
            
            case 1:
                WipeColorSet(0, 0, 0);
                WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
                mode++;
                break;
            
            case 2:
                if(!WipeCheckEnd()) {
                    MBAudFXPlay(MSM_SE_BD3_10);
                    MBMotionSpeedSet(mdlId, 6);
                    wait = 25;
                    mode++;
                }
                break;
                
            case 3:
                if(--wait < 0) {
                    MBMotionSpeedSet(mdlId, 1.2f);
                    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
                    MB3Ev_KubiBone(MBMasuGet(MASU_LAYER_DEFAULT, MBMasuFlagFind(MASU_LAYER_DEFAULT, MB3Ev_MasuFlagGet(2, MB3EV_MASU_KUBI_BITS), MB3EV_MASU_KUBI_BITS)), 2);
                    mode++;
                }
                break;
        }
        Hu3DModelObjPosGet(MBModelIdGet(mdlId), "trap-iwa1", &rockPos);
        mb3_Work.rockPos = rockPos;
        dir = mb3_Work.rockPos;
        MBCameraPosTargetSetV(&dir);
        VECSubtract(&rockPos, &linkMasuP->pos, &rockPos);
        rockPos.y = 0.1f;
        if(VECMag(&rockPos) < 240.00002f) {
            for(j=0; j<linkMasuP->linkNum; j++) {
                if(MBMasuGet(MASU_LAYER_DEFAULT, linkMasuP->linkTbl[j])->flag & MB3EV_MASU_ROCK) {
                    mb3_Work.rockMasu = linkMasuP->linkTbl[j];
                    break;
                }
            }
        }
        if(MBMotionTimeGet(mdlId) > 10 && MBMotionTimeGet(mdlId) < 800) {
            MB3_RollRockEffUpdate(&mb3_Work.rockPos);
            MB3_RollRockDustCreate(&mb3_Work.rockPos);
        }
        if(MBMotionTimeGet(mdlId) > 10) {
            if(MBMotionTimeGet(mdlId) < 820) {
                if(seNo < 0) {
                    seNo = HuAudFXPlay(MSM_SE_BD3_07);
                }
            } else if(seNo >= 0) {
                HuAudFXStop(seNo);
                seNo = -1;
                OSReport("GOROGORO Stop!\n");
            }
        }
        MB3_RollRockPathUpdate();
        HuPrcVSleep();
        doneF = TRUE;
        for(i=0; i<4; i++) {
            if(mb3_Work.player[i].rockMode == 1) {
                doneF = FALSE;
            }
        }
    } while(!doneF);
    for(i=0; i<60; i++) {
        MB3_RollRockPathUpdate();
        HuPrcVSleep();
    }
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    MBStarDispSetAll(TRUE);
    MBEffKill(mb3_Work.evEffMdlId[0]);
    MBEffKill(mb3_Work.evEffMdlId[1]);
    mb3_Work.evEffMdlId[0] = mb3_Work.evEffMdlId[1] = MB_MODEL_NONE;
    for(i=0; i<4; i++) {
        mb3_Work.player[i].state = -1;
    }
    MB3_RollRockPathUpdate();
    masuId = GWPlayer[playerNoSave].space_curr;
    MBPlayerPosFixCurr(masuId, TRUE);
    MBMotionSpeedSet(mdlId, 0);
    MBMotionTimeSet(mdlId, 0);
    MBCameraFocusSet(MB_MODEL_NONE);
    MBCameraZoomSet(zoom);
    MBCameraFocusMasuSet(masuId);
    MBCameraSkipSet(FALSE);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for(i=0; i<60; i++) {
        HuPrcVSleep();
    }
}

void MB3_RollRockPathUpdate(void)
{
    static float radius[4] = { 180, 90, 270, 0 };
    MB3_EVPLAYER *evPlayer;
    int i;
    int masuId;
    BOOL endF;
    MASU *masuP;
    MASU *playerMasuP;
    float dist;
    float len;
    float rotY;
    HuVecF pos;
    HuVecF ofs;
    HuVecF temp;
    HuVecF dir;
    
    dist = 450;
    masuId = mb3_Work.rockMasu;
    pos = mb3_Work.rockPos;
    while(1) {
        masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
        VECSubtract(&masuP->pos, &pos, &temp);
        temp.y = 0.0001f;
        len = VECMag(&temp);
        dist -= len;
        if(dist <= 0.0f) {
            break;
        }
        pos = masuP->pos;
        masuId = masuP->linkTbl[0];
    }
    rotY = HuAtan(temp.x, temp.z);
    VECSubtract(&masuP->pos, &pos, &dir);
    VECScale(&dir, &temp, (dist+len)/len);
    VECAdd(&pos, &temp, &pos);
    VECNormalize(&dir, &dir);
    endF = FALSE;
    if(!(masuP->flag & MB3EV_MASU_ROCK)) {
        endF = TRUE;
    }
    for(evPlayer=&mb3_Work.player[0], i=0; i<4; i++, evPlayer++) {
        if(evPlayer->rockMode == 0) {
            continue;
        }
        playerMasuP = MBMasuGet(MASU_LAYER_DEFAULT, evPlayer->masuId);
        switch(evPlayer->state) {
            case 0:
                MBPlayerPosGet(i, &evPlayer->pos);
                MBPlayerRotGet(i, &evPlayer->rot);
                evPlayer->no = -1;
                evPlayer->state++;
                break;
            
            case 1:
                MBAngleMoveTo(&evPlayer->rot.y, 0, 0.1f);
                VECSubtract(&pos, &playerMasuP->pos, &temp);
                temp.y = 0.01f;
                if(VECMag(&temp) > 600) {
                    break;
                }
                evPlayer->no = mb3_Work.rockHitNum++;
                MBPlayerMotionNoShiftSet(i, MB_PLAYER_MOT_SHOCK, 0, 0, HU3D_MOTATTR_NONE);
                evPlayer->time = 36;
                evPlayer->state++;
            
            case 2:
                MBAngleMoveTo(&evPlayer->rot.y, HuAtan(mb3_Work.rockPos.x-evPlayer->pos.x, mb3_Work.rockPos.z-evPlayer->pos.z), 0.1f);
                if((evPlayer->time -= 1.0f) > 0.0f) {
                    break;
                }
                MBPlayerMotionNoShiftSet(i, MB_PLAYER_MOT_RUN, 0, 8, HU3D_MOTATTR_LOOP);
                evPlayer->state++;
            
            case 3:
                VECScale(&dir, &temp, 14.166666f);
                VECAdd(&evPlayer->pos, &temp, &evPlayer->pos);
                ofs.x = 100.0*(1.2f*HuSin(rotY+radius[evPlayer->no]));
                ofs.y = 0;
                ofs.z = 100.0*(1.2f*HuCos(rotY+radius[evPlayer->no]));
                VECAdd(&pos, &ofs, &temp);
                VECSubtract(&temp, &evPlayer->pos, &temp);
                VECScale(&temp, &temp, 0.08f);
                VECAdd(&temp, &evPlayer->pos, &evPlayer->pos);
                MBAngleMoveTo(&evPlayer->rot.y, rotY, 0.15f);
                if(endF) {
                    VECAdd(&masuP->pos, &ofs, &temp);
                    VECSubtract(&temp, &evPlayer->pos, &temp);
                    temp.x /= 0.8f;
                    temp.z /= 0.8f;
                    temp.y = (temp.y/0.8f)-(0.5f*0.8f*-2450.0f);
                    VECScale(&temp, &evPlayer->vel, 1.0f/60.0f);
                    evPlayer->time = 60.0f*0.8f;
                    evPlayer->gravity = (1.0f/60.0f)*((1.0f/60.0f)*-2450.0f);
                    evPlayer->rotY = rotY;
                    MBPlayerMotionNoShiftSet(i, MB_PLAYER_MOT_JUMP, 0, 8, HU3D_MOTATTR_NONE);
                    evPlayer->count = 0;
                    evPlayer->masuId = masuP->linkTbl[0];
                    evPlayer->state++;
                }
                break;
            
            case 4:
                evPlayer->vel.y += evPlayer->gravity;
                VECAdd(&evPlayer->pos, &evPlayer->vel, &evPlayer->pos);
                if(evPlayer->count == 0 && evPlayer->time <= 5.0f) {
                    MBPlayerMotionNoShiftSet(i, MB_PLAYER_MOT_JUMPEND, 0, 0, HU3D_MOTATTR_NONE);
                    evPlayer->count++;
                }
                MBAngleMoveTo(&evPlayer->rot.y, evPlayer->rotY, 0.15f);
                if((evPlayer->time -= 1.0f) <= 0.0f) {
                    evPlayer->rockMode = 2;
                    evPlayer->time = 12;
                    evPlayer->state++;
                }
                break;
            
            case 5:
                if((evPlayer->time -= 1.0f) <= 0.0f) {
                    MBPlayerMotionNoShiftSet(i, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP);
                    evPlayer->state++;
                }
                break;
            
            case 6:
                MBAngleMoveTo(&evPlayer->rot.y, 0, 0.15f);
                evPlayer->rockMode = 2;
                break;
            
            case -1:
                GWPlayer[i].space_curr = evPlayer->masuId;
                MBPlayerPosReset(i);
                evPlayer->rot.x = evPlayer->rot.y = evPlayer->rot.z = 0;
                MBPlayerMotionNoShiftSet(i, MB_PLAYER_MOT_IDLE, 0, 0, HU3D_MOTATTR_LOOP);
                break;
        }
        if(evPlayer->state >= 0) {
            MBPlayerPosSetV(i, &evPlayer->pos);
        }
        MBPlayerRotSetV(i, &evPlayer->rot);
    }
}

void MB3_RollRockEffUpdate(HuVecF *pos)
{
    MBEFFECT *effP = Hu3DData[mb3_Work.evEffMdlId[0]].hookData;
    MBEFFECTDATA *effDataP;
    int i;
    int num;
    float angle;
    float speed;
    float sinAngle;
    float cosAngle;
    num = 1;
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time != 0) {
            continue;
        }
        effDataP->time++;
        effDataP->rot.z = 360*MBEffRandF();
        MBEffRandF();
        effDataP->color.r = 230;
        effDataP->color.g = 255;
        effDataP->color.b = 255;
        effDataP->pos.x = pos->x+(100.0f*(0.2f*MBEffSRandF()));
        effDataP->pos.y = pos->y-150.0f;
        effDataP->pos.z = pos->z+(100.0f*(0.2f*MBEffSRandF()));
        angle = 360*MBEffRandF();
        sinAngle = HuSin(angle);
        cosAngle = HuCos(angle);
        speed = 13.333333f+(1.6666666f*(5.0f*MBEffRandF()));
        effDataP->vel.x = (sinAngle*speed)+(1.6666666f*MBEffSRandF());
        effDataP->vel.z = (cosAngle*speed)+(1.6666666f*MBEffSRandF());
        effDataP->vel.y = 3.3333333f+(1.6666666f*(2.0f*MBEffRandF()));
        effDataP->parManId = 18.0f+(0.2f*(60.0f*MBEffRandF()));
        effDataP->color.a = 150+(100*MBEffRandF());
        effDataP->scale = 20+(40*MBEffRandF());
        effDataP->animBank = 3.0f*MBEffRandF();
        if(--num <= 0) {
            break;
        }
    }
}

void MB3_RollRockEffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    MBEFFECTDATA *effDataP = effP->data;
    int i;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time == 0) {
            continue;
        }
        VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
        effDataP->vel.x *= 0.94f;
        effDataP->vel.z *= 0.94f;
        effDataP->scale += 6;
        effDataP->color.a = effDataP->color.a*0.99f;
        if(effDataP->time < 24.0f) {
            effDataP->color.a = 0.9f*effDataP->color.a;
        }
        if(--effDataP->time == 0) {
            effDataP->time = 0;
            effDataP->scale = 0;
            effDataP->color.a = 0;
        }
    }
}

void MB3_RollRockDustCreate(HuVecF *pos)
{
    MBEFFECT *effP = Hu3DData[mb3_Work.evEffMdlId[1]].hookData;
    MBEFFECTDATA *effDataP;
    int i;
    u32 num;
    float angle;
    float speed;
    float colorOfs;
    HuVecF dir;
    effDataP = effP->data;
    num = 1;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time != 0) {
            continue;
        }
        effDataP->time = 60.0f*(0.7f+(0.5f*MBEffRandF()));
        angle = 360*MBEffSRandF();
        dir.x = HuSin(angle);
        dir.y = 0;
        dir.z = HuCos(angle);
        effDataP->pos.x = pos->x+(100.0f*MBEffSRandF());
        effDataP->pos.y = pos->y-120.00001f;
        effDataP->pos.z = pos->z+(100.0f*MBEffSRandF());
        speed = 1.6666666f*(10.0f*MBEffRandF());
        effDataP->vel.x = dir.x*speed;
        effDataP->vel.z = dir.z*speed;
        effDataP->vel.y = speed*(0.1f+(0.2f*MBEffRandF()));
        effDataP->rot.z = 360*MBEffRandF();
        effDataP->scale = 90+(100*MBEffRandF());
        effDataP->color.a = 100+(80*MBEffRandF());
        colorOfs = MBEffRandF();
        effDataP->color.r = 70+(70*colorOfs);
        effDataP->color.g = 64+(68*colorOfs);
        effDataP->color.b = 54+(60*colorOfs);
        if(--num < 1) {
            break;
        }
    }
}

void MB3Ev_Turuhasi(int playerNo)
{
    s16 masuId;
    MASU *masuP;
    MASU *guideMasuP;
    int mdlId;
    int i;
    BOOL choiceF;
    GAMEMESID timerId;
    int coinNum;
    BOOL motStartF;
    BOOL tapF;
    BOOL hitF;
    BOOL coinF;
    u16 btn;
    float t;
    float zoom;
    char *hookName;
    u16 flag;
    HuVecF guidePos;
    HuVecF cameraRot;
    HuVecF coinPos;
    int timeLeft;
    
    masuId = GWPlayer[playerNo].space_curr;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    MBPlayerMotIdleSet(playerNo);
    flag = masuP->flag;
    guideMasuP = MBMasuGet(MASU_LAYER_DEFAULT, mb3_Work.guideMasu);
    mdlId = mb3_Work.objMdlId[MB3_OBJ_GUIDE];
    if(MBPlayerCoinGet(playerNo) < 5) {
        guidePos = guideMasuP->pos;
        guidePos.y -= 100;
        MBMotionNoSet(mdlId, mb3_Work.guideMotId[0], HU3D_MOTATTR_NONE);
        MBMotionTimeSet(mdlId, 0);
        MBMotionSpeedSet(mdlId, 1);
        MBModelPosSetV(mdlId, &guidePos);
        MBModelDispSet(mdlId, TRUE);
        MBAudFXPlay(MSM_SE_BD3_12);
        HuPrcVSleep();
        for(i=0; i<20; i++) {
            t = 1.0f-((1.0f/19.0f)*i);
            MBModelPosSet(mdlId, guidePos.x, guidePos.y+(100*(1-(t*t))), guidePos.z);
            HuPrcVSleep();
        }
        MBMotionNoSet(mdlId, mb3_Work.guideMotId[1], HU3D_MOTATTR_LOOP);
        MBWinCreate(MBWIN_TYPE_TALKEVENT, MESS_BOARD_W03_TURUHASI_NOCOIN, 19);
        MBTopWinWait();
        MBTopWinKill();
        MBMotionNoSet(mdlId, mb3_Work.guideMotId[0], HU3D_MOTATTR_NONE);
        MBMotionTimeSet(mdlId, MBMotionMaxTimeGet(mdlId));
        MBMotionSpeedSet(mdlId, -2);
        for(i=0; i<10; i++) {
            t = (1.0f/9.0f)*i;
            MBModelPosSet(mdlId, guidePos.x, guidePos.y+(100*(1-(t*t))), guidePos.z);
            HuPrcVSleep();
        }
        MBModelDispSet(mdlId, FALSE);
        return;
    }
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for(i=0; i<4; i++) {
        if(i != playerNo) {
            MBModelDispSet(MBPlayerModelGet(i), FALSE);
        }
    }
    MBPlayerRotSet(playerNo, 0, HuAtan(guideMasuP->pos.x-masuP->pos.x, guideMasuP->pos.z-masuP->pos.z), 0);
    MBCameraFocusMasuSet(mb3_Work.guideMasu);
    zoom = MBCameraZoomGet();
    MBCameraZoomSet(2000);
    MBCameraSkipSet(FALSE);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    mdlId = mb3_Work.objMdlId[MB3_OBJ_GUIDE];
    guidePos = guideMasuP->pos;
    guidePos.y -= 100;
    MBMotionNoSet(mdlId, mb3_Work.guideMotId[0], HU3D_MOTATTR_NONE);
    MBMotionTimeSet(mdlId, 0);
    MBMotionSpeedSet(mdlId, 1);
    MBModelPosSetV(mdlId, &guidePos);
    MBModelDispSet(mdlId, TRUE);
    MBAudFXPlay(MSM_SE_BD3_12);
    HuPrcVSleep();
    for(i=0; i<20; i++) {
        t = 1.0f-((1.0f/19.0f)*i);
        MBModelPosSet(mdlId, guidePos.x, guidePos.y+(100*(1-(t*t))), guidePos.z);
        HuPrcVSleep();
    }
    MBMotionNoSet(mdlId, mb3_Work.guideMotId[1], HU3D_MOTATTR_LOOP);
    MBWinCreateChoice(MBWIN_TYPE_RESULT, MESS_BOARD_W03_TURUHASI_CHOICE, 19, 0);
    if(GWPlayer[playerNo].com) {
        MBComChoiceSetUp();
    }
    MBTopWinWait();
    choiceF = FALSE;
    if(MBWinLastChoiceGet() == 0) {
        choiceF = TRUE;
    }
    MBTopWinKill();
    if(choiceF) {
        MB3_EVPLAYER *evPlayer = &mb3_Work.player[0];
        memset(&mb3_Work.player[0], 0, sizeof(mb3_Work.player));
        MBCoinAddDispExec(playerNo, -5, TRUE);
        WipeColorSet(0, 0, 0);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
        for(i=0; i<4; i++) {
            if(i != playerNo) {
                MBModelDispSet(MBPlayerModelGet(i), FALSE);
            }
        }
        MBPlayerRotSet(playerNo, 0, HuAtan(guideMasuP->pos.x-masuP->pos.x, guideMasuP->pos.z-masuP->pos.z), 0);
        guidePos.x = -826;
        guidePos.y = 4162;
        guidePos.z = -2260;
        MBMotionNoSet(mdlId, mb3_Work.guideMotId[0], HU3D_MOTATTR_NONE);
        MBMotionTimeSet(mdlId, 0);
        MBMotionSpeedSet(mdlId, 0);
        MBModelPosSetV(mdlId, &guidePos);
        MBPlayerPosSet(playerNo, masuP->pos.x+200, masuP->pos.y, masuP->pos.z+600);
        MBPlayerRotSet(playerNo, 0, 0, 0);
        MBPlayerPosGet(playerNo, &mb3_Work.player[0].pos);
        MBPlayerRotGet(playerNo, &mb3_Work.player[0].rot);
        mb3_Work.player[0].motId[0] = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_381);
        mb3_Work.player[0].motId[1] = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_382);
        MBPlayerMotionNoShiftSet(playerNo, mb3_Work.player[0].motId[0], 0, 0, HU3D_MOTATTR_LOOP);
        MBModelRotSet(mb3_Work.objMdlId[MB3_OBJ_TURUHASI], 90, 0, 0);
        MBModelPosSet(mb3_Work.objMdlId[MB3_OBJ_TURUHASI], 0, 0, 10);
        MBModelDispSet(mb3_Work.objMdlId[MB3_OBJ_TURUHASI], TRUE);
        hookName = CharModelItemHookGet(GWPlayer[playerNo].character, CHAR_MODEL1, 0);
        MBModelHookSet(MBPlayerModelGet(playerNo), hookName, mb3_Work.objMdlId[MB3_OBJ_TURUHASI]);
        mb3_Work.player[0].effMdlId = MBEffCreate(mb3_Work.anim[2], 64);
        MBEffAttrSet(mb3_Work.player[0].effMdlId, MB_EFFECT_ATTR_UPAUSE);
        MBEffHookSet(mb3_Work.player[0].effMdlId, MB3_TuruhasiEffHook);
        Hu3DModelLayerSet(mb3_Work.player[0].effMdlId, 3);
        Hu3DModelPosSetV(mb3_Work.player[0].effMdlId, &mb3_Work.player[0].pos);
        MB3_CoinEffInit();
        MBCameraFocusSet(MB_MODEL_NONE);
        MBCameraPosTargetSet(masuP->pos.x+150, masuP->pos.y, masuP->pos.z+500);
        MBCameraZoomSet(2500);
        MBCameraRotGet(&cameraRot);
        MBCameraRotSet(cameraRot.x, -20, cameraRot.z);
        MBCameraSkipSet(FALSE);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
        MBMotionSpeedSet(mdlId, 1);
        MBAudFXPlay(MSM_SE_BD3_12);
        for(i=0; i<20; i++) {
            t = 1.0f-((1.0f/19.0f)*i);
            MBModelPosSet(mdlId, guidePos.x, guidePos.y+(100*(1-(t*t))), guidePos.z);
            HuPrcVSleep();
        }
        MBMotionNoSet(mdlId, mb3_Work.guideMotId[1], HU3D_MOTATTR_LOOP);
        timerId = GameMesTimerCreate(5);
        GameMesTimerValueSet(timerId, 5);
        MBWinCreate(MBWIN_TYPE_TALKEVENT, MESS_BOARD_W03_TURUHASI_INST, 19);
        MBTopWinWait();
        MBTopWinKill();
        MBPlayerMotionNoSet(playerNo, mb3_Work.player[0].motId[1], HU3D_MOTATTR_NONE);
        MBPlayerMotionTimeSet(playerNo, 0);
        MBPlayerMotionSpeedSet(playerNo, 0);
        coinNum = 0;
        motStartF = TRUE;
        tapF = FALSE;
        hitF = FALSE;
        coinF = FALSE;
        for(i=0; i<360; i++) {
            btn = HuPadBtnDown[GWPlayer[playerNo].port];
            if(GWPlayer[playerNo].com && (i & 3) == 0 && MBEffRandF() < 0.6f) {
                btn |= PAD_BUTTON_A;
            }
            if(i >= 300) {
                btn = 0;
            }
            if(btn & PAD_BUTTON_A) {
                tapF = TRUE;
                mb3_Work.player[0].count++;
            }
            if(mb3_Work.player[0].count >= 3) {
                mb3_Work.player[0].count = 0;
                coinNum++;
                coinF = TRUE;
            }
            if(tapF) {
                if(!motStartF) {
                    MBPlayerMotionTimeSet(playerNo, 0);
                    MBPlayerMotionSpeedSet(playerNo, 2);
                    motStartF = TRUE;
                } else {
                    MBPlayerMotionTimeSet(playerNo, 5);
                    MBPlayerMotionSpeedSet(playerNo, 1);
                    tapF = FALSE;
                    motStartF = FALSE;
                }
            }
            if(MBPlayerMotionEndCheck(playerNo)) {
                MBPlayerMotionTimeSet(playerNo, 0);
                MBPlayerMotionSpeedSet(playerNo, 0);
                motStartF = TRUE;
            }
            if(!hitF) {
                if(MBPlayerMotionTimeGet(playerNo) >= 5.0f) {
                    hitF = TRUE;
                    MBAudFXPlay(MSM_SE_BD3_06);
                    MB3_TuruhasiEffCreate(&mb3_Work.player[0]);
                    if(coinF) {
                        coinPos = mb3_Work.player[0].pos;
                        coinPos.z += 100;
                        MB3_CoinEffCreate(&coinPos);
                        coinF = FALSE;
                    }
                }
            } else if(motStartF) {
                hitF = FALSE;
            }
            MB3_CoinEffUpdate();
            if(timerId >= 0) {
                timeLeft = 299-i;
                if(timeLeft >= 0) {
                    GameMesTimerValueSet(timerId, timeLeft/60);
                } else {
                    GameMesTimerEnd(timerId);
                    timerId = -1;
                }
            }
            HuPrcVSleep();
        }
        MBCoinAddDispExec(playerNo, coinNum, TRUE);
        MBMotionNoSet(mdlId, mb3_Work.guideMotId[0], HU3D_MOTATTR_NONE);
        MBMotionTimeSet(mdlId, MBMotionMaxTimeGet(mdlId));
        MBMotionSpeedSet(mdlId, -2);
        for(i=0; i<10; i++) {
            t = (1.0f/9.0f)*i;
            MBModelPosSet(mdlId, guidePos.x, guidePos.y+(100*(1-(t*t))), guidePos.z);
            HuPrcVSleep();
        }
        WipeColorSet(0, 0, 0);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
        MBCameraRotSetV(&cameraRot);
        MBModelHookReset(MBPlayerModelGet(playerNo));
        MBModelDispSet(mb3_Work.objMdlId[MB3_OBJ_TURUHASI], FALSE);
        MBPlayerMotionKill(playerNo, mb3_Work.player[0].motId[0]);
        MBPlayerMotionKill(playerNo, mb3_Work.player[0].motId[1]);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 0, HU3D_MOTATTR_LOOP);
        MB3_CoinEffClose();
        MBEffKill(mb3_Work.player[0].effMdlId);
    } else {
        MBMotionNoSet(mdlId, mb3_Work.guideMotId[0], HU3D_MOTATTR_NONE);
        MBMotionTimeSet(mdlId, MBMotionMaxTimeGet(mdlId));
        MBMotionSpeedSet(mdlId, -2);
        for(i=0; i<10; i++) {
            t = (1.0f/9.0f)*i;
            MBModelPosSet(mdlId, guidePos.x, guidePos.y+(100*(1-(t*t))), guidePos.z);
            HuPrcVSleep();
        }
        WipeColorSet(0, 0, 0);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
    }
    MBModelDispSet(mdlId, FALSE);
    for(i=0; i<4; i++) {
        MBModelDispSet(MBPlayerModelGet(i), TRUE);
    }
    MBPlayerPosReset(playerNo);
    MBPlayerRotSet(playerNo, 0, 0, 0);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 0, HU3D_MOTATTR_LOOP);
    MBModelPosSetV(mb3_Work.objMdlId[MB3_OBJ_GUIDE], &guideMasuP->pos);
    MBCameraFocusMasuSet(masuId);
    MBCameraZoomSet(zoom);
    MBCameraSkipSet(FALSE);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
}

void MB3_TuruhasiEffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    int i;
    MBEFFECTDATA *effDataP;
    if(effP->count == 0) {
        effDataP = effP->data;
        for(i=0; i<effP->num; i++, effDataP++) {
            effDataP->scale = 0;
            effDataP->color.a = 0;
        }
        effP->count = 1;
    }
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time == 0) {
            continue;
        }
        VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
        effDataP->vel.y += -0.5444445f;
        effDataP->parManId--;
        if(effDataP->parManId <= 0) {
            effDataP->time = 0;
            effDataP->scale = 0;
            effDataP->color.a = 0;
        } else if(effDataP->parManId < 10 && effDataP->color.a >= 20) {
            effDataP->color.a -= 20;
        }
    }
}

void MB3_TuruhasiEffCreate(MB3_EVPLAYER *evPlayer)
{
    MBEFFECT *effP = Hu3DData[evPlayer->effMdlId].hookData;
    MBEFFECTDATA *effDataP;
    int i;
    int num;
    float angle;
    float speed;
    float rotY;
    num = 3;
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time != 0) {
            continue;
        }
        effDataP->time++;
        effDataP->rot.z = 360*MBEffRandF();
        MBEffRandF();
        effDataP->color.r = 215;
        effDataP->color.g = 255;
        effDataP->color.b = 205;
        rotY = evPlayer->rot.y;
        effDataP->pos.x = 100.0*HuSin(rotY);
        effDataP->pos.y = 0;
        effDataP->pos.z = 100.0*HuCos(rotY);
        angle = 360*MBEffRandF();
        speed = 2.5f+(1.6666666f*(1.5f*MBEffRandF()));
        effDataP->vel.x = speed*HuSin(angle);
        effDataP->vel.z = speed*HuCos(angle);
        effDataP->vel.y = 6.6666665f+(1.6666666f*(5.0f*MBEffRandF()));
        effDataP->parManId = 30.0f+(0.3f*(60.0f*MBEffRandF()));
        effDataP->color.a = 128+(100*MBEffRandF());
        effDataP->scale = 5+(40*MBEffRandF());
        effDataP->animBank = 3.0f*MBEffRandF();
        if(--num <= 0) {
            break;
        }
    }
}

void MB3Ev_Asiba(int playerNo)
{
    s16 masuId;
    MASU *masuP;
    int upF;
    int mdlId;
    int i;
    BOOL doneF;
    s16 endMasu;
    u16 flag;
    Mtx mtx;
    
    masuId = GWPlayer[playerNo].space_curr;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    flag = masuP->flag;
    upF = FALSE;
    mdlId = mb3_Work.objMdlId[MB3_OBJ_ASIBADOWN];
    if(masuP->pos.y > 2000) {
        upF = TRUE;
        mdlId = mb3_Work.objMdlId[MB3_OBJ_ASIBAUP];
    }
    MBMotionSpeedSet(mdlId, 0);
    MBMotionTimeSet(mdlId, 0);
    memset(&mb3_Work.player[0], 0, sizeof(mb3_Work.player));
    for(i=0; i<4; i++) {
        if(masuId == GWPlayer[i].space_curr) {
            mb3_Work.player[i].mode = 1;
            mb3_Work.player[i].masuId = masuId;
            if(!upF) {
                mb3_Work.player[i].asibaNo = 3;
            }
            MBPlayerMotionNoShiftSet(i, MB_PLAYER_MOT_SHOCK, 0, 0, HU3D_MOTATTR_NONE);
        } else if(mb3_Work.asibaMasu[0] == GWPlayer[i].space_curr || mb3_Work.asibaMasu[1] == GWPlayer[i].space_curr) {
            MBModelDispSet(MBPlayerModelGet(i), FALSE);
        }
    }
    MB3_AsibaPlayerUpdate();
    HuPrcVSleep();
    MBPlayerPosFixFlagSet(FALSE);
    MBMotionSpeedSet(mb3_Work.objMdlId[MB3_OBJ_ASIBAUP], 1);
    MBMotionSpeedSet(mb3_Work.objMdlId[MB3_OBJ_ASIBADOWN], 1);
    MBAudFXPlay(MSM_SE_BD3_11);
    do {
        Hu3DModelObjMtxGet(MBModelIdGet(mb3_Work.objMdlId[MB3_OBJ_ASIBAUP]), "takispl-tkhook", mtx);
        MBMasuMtxSet(mb3_Work.asibaMasu[0], mtx);
        Hu3DModelObjMtxGet(MBModelIdGet(mb3_Work.objMdlId[MB3_OBJ_ASIBADOWN]), "takispl-tkhook", mtx);
        MBMasuMtxSet(mb3_Work.asibaMasu[1], mtx);
        MB3_AsibaPlayerUpdate();
        HuPrcVSleep();
        doneF = TRUE;
        for(i=0; i<4; i++) {
            if(mb3_Work.player[i].mode == 1) {
                doneF = FALSE;
            }
        }
    } while(!doneF);
    MBPlayerRotSet(playerNo, 0, 0, 0);
    MBMotionSpeedSet(mb3_Work.objMdlId[MB3_OBJ_ASIBAUP], 0);
    MBMotionTimeSet(mb3_Work.objMdlId[MB3_OBJ_ASIBAUP], 0);
    MBMotionSpeedSet(mb3_Work.objMdlId[MB3_OBJ_ASIBADOWN], 0);
    MBMotionTimeSet(mb3_Work.objMdlId[MB3_OBJ_ASIBADOWN], 0);
    for(i=0; i<60; i++) {
        MB3_AsibaPlayerUpdate();
        HuPrcVSleep();
    }
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    Hu3DModelObjMtxGet(MBModelIdGet(mb3_Work.objMdlId[MB3_OBJ_ASIBAUP]), "takispl-tkhook", mtx);
    MBMasuMtxSet(mb3_Work.asibaMasu[0], mtx);
    Hu3DModelObjMtxGet(MBModelIdGet(mb3_Work.objMdlId[MB3_OBJ_ASIBADOWN]), "takispl-tkhook", mtx);
    MBMasuMtxSet(mb3_Work.asibaMasu[1], mtx);
    endMasu = MBMasuFlagFind(MASU_LAYER_DEFAULT, MASU_FLAG_BIT(2), MASU_FLAG_BIT(2));
    for(i=0; i<4; i++) {
        MBModelDispSet(MBPlayerModelGet(i), TRUE);
        mb3_Work.player[i].state = -1;
        if(mb3_Work.player[i].mode != 0) {
            GWPlayer[i].space_curr = endMasu;
            MBPlayerPosReset(i);
        }
    }
    MB3_AsibaPlayerUpdate();
    MBPlayerPosFixFlagSet(TRUE);
    MBPlayerPosFixCurr(endMasu, TRUE);
    MBCameraSkipSet(FALSE);
    MBCameraFocusMasuSet(endMasu);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
    while(WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for(i=0; i<60; i++) {
        HuPrcVSleep();
    }
}

void MB3_AsibaPlayerUpdate(void)
{
    static HuVecF mb3ev_AsibaOfsTbl[4] = {
        { 40, 0, 60.000004f },
        { -120.00001f, 0, 0 },
        { 120.00001f, 0, -60.000004f },
        { -40, 0, -120.00001f },
    };
    static int mb3ev_AsibaYureTimeTbl[4] = { 48, 51, 54, 57 };
    MB3_EVPLAYER *evPlayer;
    int i;
    MASU *masuP;
    float rotX;
    HuVecF temp;
    Mtx rotMtx;
    Mtx mtx;
    for(evPlayer=&mb3_Work.player[0], i=0; i<4; i++, evPlayer++) {
        if(evPlayer->mode == 0) {
            continue;
        }
        switch(evPlayer->state) {
            case 0:
                MBPlayerPosGet(i, &evPlayer->pos);
                MBPlayerRotGet(i, &evPlayer->rot);
                evPlayer->motId[0] = MBPlayerMotionCreate(i, CHARMOT_HSF_c000m1_376);
                evPlayer->motId[1] = MBPlayerMotionCreate(i, CHARMOT_HSF_c000m1_332);
                evPlayer->effMdlId = mb3_Work.takiEffMdlId[i];
                VECSubtract(&evPlayer->pos, &MBMasuGet(MASU_LAYER_DEFAULT, evPlayer->masuId)->pos, &temp);
                temp.y = 0.1f;
                if(VECMag(&temp) < 30.000002f) {
                    evPlayer->no = 1;
                } else if(temp.z >= 0.0f) {
                    evPlayer->no = 0;
                    if(temp.x < 0.0f) {
                        evPlayer->no = 1;
                    }
                } else {
                    evPlayer->no = 2;
                    if(temp.x < 0.0f) {
                        evPlayer->no = 3;
                    }
                }
                VECSubtract(&evPlayer->pos, &MBMasuGet(MASU_LAYER_DEFAULT, evPlayer->masuId)->pos, &evPlayer->vel);
                evPlayer->count = mb3ev_AsibaYureTimeTbl[evPlayer->no];
                evPlayer->state++;
                break;
                
            case 1:
                masuP = MBMasuGet(MASU_LAYER_DEFAULT, evPlayer->masuId);
                MTXMultVec(masuP->matrix, &evPlayer->vel, &evPlayer->pos);
                if(--evPlayer->count != 0) {
                    break;
                }
                VECAdd(&masuP->pos, &mb3ev_AsibaOfsTbl[evPlayer->no], &temp);
                temp.y = MB3_AsibaMinYGet(evPlayer->asibaNo, &temp);
                VECSubtract(&temp, &evPlayer->pos, &temp);
                temp.x /= 0.6f;
                temp.z /= 0.6f;
                temp.y = (temp.y/0.6f)-(0.5f*0.6f*-1960.0f);
                VECScale(&temp, &evPlayer->vel, 1.0f/60.0f);
                evPlayer->time = 60.0f*0.6f;
                evPlayer->gravity = (1.0f/60.0f)*((1.0f/60.0f)*-1960.0f);
                MBPlayerMotionNoShiftSet(i, evPlayer->motId[0], 0, 8, HU3D_MOTATTR_NONE);
                evPlayer->state++;
            
            case 2:
                evPlayer->vel.y += evPlayer->gravity;
                VECAdd(&evPlayer->pos, &evPlayer->vel, &evPlayer->pos);
                if(evPlayer->pos.y+70.0f > MB3_AsibaMinYGet(evPlayer->asibaNo, &evPlayer->pos)) {
                    break;
                }
                MBPlayerMotionNoShiftSet(i, evPlayer->motId[1], 0, 8, HU3D_MOTATTR_LOOP);
                MB3_AsibaPlayerEffCreate(evPlayer, 0);
                MBAudFXPlay(MSM_SE_BD3_02);
                evPlayer->state++;
                break;
            
            case 3:
                evPlayer->vel.x *= 0.5f;
                evPlayer->vel.z *= 0.5f;
                evPlayer->vel.y += -2.0f*evPlayer->gravity;
                if(evPlayer->vel.y < 0.0f) {
                    evPlayer->vel.y *= 0.6f;
                }
                evPlayer->rot.x *= 0.95f;
                VECAdd(&evPlayer->pos, &evPlayer->vel, &evPlayer->pos);
                if(evPlayer->vel.y < 0.0f || evPlayer->pos.y < MB3_AsibaMinYGet(evPlayer->asibaNo, &evPlayer->pos)) {
                    break;
                }
                evPlayer->vel.x = 0;
                evPlayer->vel.y = 0;
                if(evPlayer->asibaNo >= 6) {
                    evPlayer->state = 7;
                } else {
                    evPlayer->state++;
                }
                break;
            
            case 4:
                evPlayer->vel.z += 0.2f*(6.6666665f-evPlayer->vel.z);
                VECAdd(&evPlayer->pos, &evPlayer->vel, &evPlayer->pos);
                evPlayer->pos.y = MB3_AsibaMinYGet(evPlayer->asibaNo, &evPlayer->pos);
                evPlayer->rot.y += 3.0000002f;
                evPlayer->rot.x *= 0.95f;
                MB3_AsibaPlayerEffCreate(evPlayer, 1);
                if(evPlayer->pos.z >= mb3ev_AsibaPosTbl[evPlayer->asibaNo+1].z) {
                    MBPlayerMotionNoShiftSet(i, evPlayer->motId[0], 0, 16, HU3D_MOTATTR_NONE);
                    evPlayer->state++;
                }
                break;
            
            case 5:
                evPlayer->vel.z *= 0.95f;
                evPlayer->vel.y += evPlayer->gravity;
                VECAdd(&evPlayer->pos, &evPlayer->vel, &evPlayer->pos);
                evPlayer->rot.y += 3.0000002f;
                evPlayer->rot.x -= 1.0f;
                if(evPlayer->pos.y <= mb3ev_AsibaPosTbl[evPlayer->asibaNo+2].y) {
                    evPlayer->state++;
                }
                break;
            
            case 6:
                evPlayer->vel.z *= 0.95f;
                evPlayer->vel.y += evPlayer->gravity;
                VECAdd(&evPlayer->pos, &evPlayer->vel, &evPlayer->pos);
                evPlayer->rot.y += 3.0000002f;
                evPlayer->rot.x += 1.5000001f;
                if(evPlayer->pos.y+70.0f > MB3_AsibaMinYGet(evPlayer->asibaNo+3, &evPlayer->pos)) {
                    break;
                }
                MBPlayerMotionNoShiftSet(i, evPlayer->motId[1], 0, 8, HU3D_MOTATTR_LOOP);
                evPlayer->state = 2;
                evPlayer->asibaNo += 3;
                MB3_AsibaPlayerEffCreate(evPlayer, 0);
                MBAudFXPlay(MSM_SE_BD3_02);
                break;
            
            case 7:
                evPlayer->vel.z += 0.2f*(1.6666666f-evPlayer->vel.z);
                VECAdd(&evPlayer->pos, &evPlayer->vel, &evPlayer->pos);
                evPlayer->pos.y = MB3_AsibaMinYGet(evPlayer->asibaNo, &evPlayer->pos);
                evPlayer->rot.x *= 0.95f;
                evPlayer->mode = 2;
                break;
            
            case -1:
                MBPlayerMotionNoShiftSet(i, MB_PLAYER_MOT_IDLE, 0, 0, HU3D_MOTATTR_LOOP);
                MBPlayerMotionKill(i, evPlayer->motId[0]);
                MBPlayerMotionKill(i, evPlayer->motId[1]);
                evPlayer->rot.x = evPlayer->rot.y = evPlayer->rot.z = 0;
                break;
        }
        if(evPlayer->state >= 0) {
            MBPlayerPosSetV(i, &evPlayer->pos);
        }
        MTXRotRad(mtx, 'Y', MTXDegToRad(evPlayer->rot.y));
        MTXRotRad(rotMtx, 'X', MTXDegToRad(evPlayer->rot.x));
        MTXConcat(rotMtx, mtx, mtx);
        Hu3DMtxRotGet(mtx, &temp);
        MBPlayerRotSetV(i, &temp);
    }
}

float MB3_AsibaMinYGet(int no, HuVecF *pos)
{
    HuVecF dir;
    VECSubtract(&mb3ev_AsibaPosTbl[no+1], &mb3ev_AsibaPosTbl[no], &dir);
    if((float)fabs(dir.z) < 0.1f) {
        return mb3ev_AsibaPosTbl[no].y;
    }
    return (dir.y*((pos->z-mb3ev_AsibaPosTbl[no].z)/dir.z))+mb3ev_AsibaPosTbl[no].y;
}

void MB3_TakiEffHook(HU3DMODEL *modelP, MBEFFECT *effP, Mtx matrix)
{
    int i;
    MBEFFECTDATA *effDataP;
    if(effP->count == 0) {
        effDataP = effP->data;
        for(i=0; i<effP->num; i++, effDataP++) {
            effDataP->scale = 0;
            effDataP->color.a = 0;
        }
        effP->count = 1;
    }
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time == 0) {
            continue;
        }
        VECAdd(&effDataP->pos, &effDataP->vel, &effDataP->pos);
        effDataP->vel.y += -0.5444445f;
        effDataP->parManId--;
        if(effDataP->parManId <= 0) {
            effDataP->time = 0;
            effDataP->scale = 0;
            effDataP->color.a = 0;
        } else if(effDataP->parManId < 10) {
            if(effDataP->color.a >= 20) {
                effDataP->color.a -= 20;
            }
            effDataP->scale += 5;
        }
    }
}

void MB3_AsibaPlayerEffCreate(MB3_EVPLAYER *evPlayer, int type)
{
    MBEFFECT *effP = Hu3DData[evPlayer->effMdlId].hookData;
    MBEFFECTDATA *effDataP;
    int i;
    int num;
    int no;
    float colorOfs;
    float angle;
    float radius;
    float y;
    HuVecF dir;
    num = 2;
    if(type == 0) {
        num = 60;
    }
    effDataP = effP->data;
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->time != 0) {
            continue;
        }
        effDataP->time++;
        effDataP->rot.z = 360*MBEffRandF();
        colorOfs = MBEffRandF();
        effDataP->color.r = 190+(60*colorOfs);
        effDataP->color.g = 220+(35*colorOfs);
        effDataP->color.b = 205+(43*colorOfs);
        switch(type) {
            case 0:
                effDataP->vel.x = effDataP->vel.z = 0;
                effDataP->vel.y = 6.6666665f+(1.6666666f*(4.0f*MBEffRandF()));
                effDataP->parManId = 36.0f+(0.3f*(60.0f*MBEffRandF()));
                angle = 360*MBEffRandF();
                radius = 50+(100.0f*(0.3f*MBEffRandF()));
                effDataP->pos.x = evPlayer->pos.x+(radius*HuSin(angle));
                effDataP->pos.z = evPlayer->pos.z+(radius*HuCos(angle));
                effDataP->pos.y = evPlayer->pos.y;
                no = evPlayer->asibaNo;
                VECSubtract(&mb3ev_AsibaPosTbl[no+1], &mb3ev_AsibaPosTbl[no], &dir);
                if((float)fabs(dir.z) < 0.1f) {
                    y = mb3ev_AsibaPosTbl[no].y;
                } else {
                    y = (dir.y*((effDataP->pos.z-mb3ev_AsibaPosTbl[no].z)/dir.z))+mb3ev_AsibaPosTbl[no].y;
                }
                effDataP->pos.y = y;
                effDataP->pos.y -= 100*MBEffRandF();
                effDataP->color.a = 180+(70*MBEffRandF());
                effDataP->scale = 40+(50*MBEffRandF());
                break;
            
            case 1:
                effDataP->vel.x = 1.6666666f*(0.3f*MBEffSRandF());
                effDataP->vel.z = 1.6666666f*(2.0f*MBEffRandF());
                effDataP->vel.y = 3.3333333f+(1.6666666f*(2.0f*MBEffRandF()));
                effDataP->parManId = 18;
                angle = 180+(45*MBEffSRandF());
                effDataP->pos.x = evPlayer->pos.x+(100.0*(0.8f*HuSin(angle)));
                effDataP->pos.z = 30.000002f+(evPlayer->pos.z+(100.0*(0.3f*HuCos(angle))));
                effDataP->pos.y = evPlayer->pos.y;
                no = evPlayer->asibaNo;
                VECSubtract(&mb3ev_AsibaPosTbl[no+1], &mb3ev_AsibaPosTbl[no], &dir);
                if((float)fabs(dir.z) < 0.1f) {
                    y = mb3ev_AsibaPosTbl[no].y;
                } else {
                    y = (dir.y*((effDataP->pos.z-mb3ev_AsibaPosTbl[no].z)/dir.z))+mb3ev_AsibaPosTbl[no].y;
                }
                effDataP->pos.y = y;
                effDataP->color.a = 180+(70*MBEffRandF());
                effDataP->scale = 20+(40*MBEffRandF());
                break;
        }
        if(--num <= 0) {
            break;
        }
    }
}

void MB3_CoinEffInit(void)
{
    MB3_COINEFF *coinEffP = &mb3_Work.coinEff[0];
    int i;
    memset(coinEffP, 0, sizeof(mb3_Work.coinEff));
    for(i=0; i<8; i++, coinEffP++) {
        coinEffP->mdlId = MBModelCreate(BOARD_HSF_coin, NULL, TRUE);
        MBModelDispSet(coinEffP->mdlId, FALSE);
        coinEffP->scale = 1;
    }
}

void MB3_CoinEffClose(void)
{
    MB3_COINEFF *coinEffP = &mb3_Work.coinEff[0];
    int i;
    for(i=0; i<8; i++, coinEffP++) {
        if(coinEffP->mdlId != 0) {
            MBModelKill(coinEffP->mdlId);
        }
        coinEffP->mdlId = 0;
    }
}

void MB3_CoinEffCreate(HuVecF *pos)
{
    MB3_COINEFF *coinEffP = &mb3_Work.coinEff[0];
    int i;
    float angle;
    float speed;
    for(i=0; i<8; i++, coinEffP++) {
        if(coinEffP->time == 0) {
            coinEffP->time = 60;
            MBModelDispSet(coinEffP->mdlId, TRUE);
            coinEffP->pos = *pos;
            angle = 360*MBEffRandF();
            speed = 2.1666665f+(1.6666666f*(1.3f*MBEffRandF()));
            coinEffP->vel.x = speed*HuSin(angle);
            coinEffP->vel.z = speed*HuCos(angle);
            coinEffP->vel.y = 21.666666f;
            coinEffP->rotY = 360*MBEffRandF();
            coinEffP->scale = 0.2f;
            return;
        }
    }
}

void MB3_CoinEffUpdate(void)
{
    MB3_COINEFF *coinEffP = &mb3_Work.coinEff[0];
    int i;
    for(i=0; i<8; i++, coinEffP++) {
        if(coinEffP->time == 0) {
            continue;
        }
        VECAdd(&coinEffP->pos, &coinEffP->vel, &coinEffP->pos);
        coinEffP->vel.y += -0.5444445f;
        coinEffP->rotY += 6.0000005f;
        coinEffP->scale += 0.1f*(1-coinEffP->scale);
        MBModelPosSetV(coinEffP->mdlId, &coinEffP->pos);
        MBModelRotSet(coinEffP->mdlId, 0, coinEffP->rotY, 0);
        MBModelScaleSet(coinEffP->mdlId, coinEffP->scale, coinEffP->scale, coinEffP->scale);
        if(--coinEffP->time == 0) {
            MBModelDispSet(coinEffP->mdlId, FALSE);
        }
    }
}

float MB3_DistRatioGet(HuVecF *a, HuVecF *b, HuVecF *dir)
{
    float mag = VECMag(dir);
    if(mag > 0.0f) {
        mag = ((dir->x*(a->x-b->x))+(dir->y*(a->y-b->y))+(dir->z*(a->z-b->z)))/mag;
    }
    return mag;
}

int MB3Ev_BitGet(u16 flag, int mask)
{
    int result = 0;
    int bit = 1;
    int outBit = 1;
    int i;
    for(i=0; i<32; i++) {
        if(mask & bit) {
            if(flag & mask & bit) {
                result |= outBit;
            }
            outBit *= 2;
        }
        bit *= 2;
    }
    return result;
}

u32 MB3Ev_MasuFlagGet(int value, int mask)
{
    int inBit = 1;
    int bit = 1;
    u32 result = 0;
    int i;
    for(i=0; i<32; i++) {
        if(mask & bit) {
            if(value & inBit) {
                result |= bit;
            }
            inBit *= 2;
        }
        bit *= 2;
    }
    return result;
}

/* MP5 port: the board program's entry for this board (MP5 ObjectSetup -> MBObjectSetup(MBNO_WORLD_3, ...)) */
void Mp5PirateCreate(void)
{
    Mb5BoardCreate(MBNO_WORLD_3, MB3_Create);
}

void Mp5PirateDestroy(void)
{
    Mb5BoardDestroy(MB3_Kill);
}
