/* Mario Party 5 board engine calls, part 2 (MP5 boards thread 12-21): what MP5's capsule scenes, dice, coins,
 * roulette and duel circuit (mp5b_*.c, MP5 decomp src/game/board/ word for word) call, on the MP4 board engine.
 * Same rule as mp5engine.c: each function does what the MP5 decomp's version does, with MP4's piece for the job.
 * "MP5 port gap:" marks the few that do less than MP5's for now. */
#define MB5_ENGINE
#include "mp5board/mb5.h"
#include "mp5board/messnum/board_star.h"
#include "mp5board/board/model.h"
#include "mp5board/board/guide.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/com.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/ui.h"
#include "game/board/view.h"
#include "game/board/window.h"
#include "game/board/battle.h"
#include "game/flag.h"
#include "game/board/audio.h"
#include "game/board/orb.h"
#include "game/board/item5.h"
#include "game/hsfman.h"
#include "game/disp.h"
#include "game/hsfex.h"
#include "game/window.h"
#include "game/pad.h"
#include "dolphin/os.h"
#include "string.h"
#include "math.h"
#include "game/bowser_mode.h"

/* ---- MP5 main.c helpers -------------------------------------------------------------------------------- */

MBCAMERA *MBCameraGet(void);

void MB2Dto3D(HuVecF *src, HuVecF *dst)
{
    MBCAMERA *cameraP = MBCameraGet();
    float tanFov = HuSin(cameraP->fov * 0.5f) / HuCos(cameraP->fov * 0.5f);
    float height = 2.0f * (tanFov * src->z);
    float width = HU_DISP_ASPECT * height;
    float normX = src->x / HU_DISP_WIDTH;
    float normY = src->y / HU_DISP_HEIGHT;
    Mtx lookAt;

    dst->x = (normX - 0.5) * width;
    dst->y = -(normY - 0.5) * height;
    dst->z = -src->z;
    MTXLookAt(lookAt, &cameraP->pos, &cameraP->up, &cameraP->target);
    MTXInverse(lookAt, lookAt);
    MTXMultVec(lookAt, dst, dst);
}

void MB3Dto2D(HuVecF *src, HuVecF *dst)
{
    MBCAMERA *cameraP = MBCameraGet();
    float tanFov;
    float width;
    float height;
    Mtx lookAt;
    HuVecF pos;

    MTXLookAt(lookAt, &cameraP->pos, &cameraP->up, &cameraP->target);
    MTXMultVec(lookAt, src, &pos);
    tanFov = HuSin(cameraP->fov * 0.5f) / HuCos(cameraP->fov * 0.5f);
    width = HU_DISP_ASPECT * (tanFov * pos.z);
    height = tanFov * pos.z;
    dst->x = HU_DISP_CENTERX + (pos.x * (HU_DISP_CENTERX / (-width)));
    dst->y = HU_DISP_CENTERY + (pos.y * (HU_DISP_CENTERY / height));
    dst->z = -pos.z;
}

float MBAngleLerp(float a, float b, float t)
{
    float diff = fmod(b - a, 360);
    float ret;

    if (diff < 0.0f) {
        diff += 360.0f;
    }
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    ret = fmod(a + (t * diff), 360);
    if (ret < 0) {
        ret += 360.0f;
    }
    return ret;
}

float MBAngleWrap(float angle)
{
    angle = fmod(angle, 360);
    if (angle < -180.0f) {
        angle += 360.0f;
    } else if (angle > 180.0f) {
        angle -= 360.0f;
    }
    return angle;
}

static float Mb5HermiteCalc(float a, float b, float c, float d, float t)
{
    float tt = t * t;
    float ttt = tt * t;
    float aCoef = (2.0f * ttt) - (3.0f * tt) + 1.0f;
    float bCoef = (-2.0f * ttt) + (3.0f * tt);
    float cCoef = ttt - (2.0f * tt) + t;
    float dCoef = ttt - tt;
    return (aCoef * a) + (bCoef * b) + (cCoef * c) + (dCoef * d);
}

float MBHermiteCalcSlope(float a, float b, float c, float d, float t)
{
    float tt = t * t;
    float aCoef = (6.0f * tt) - (6.0f * t);
    float bCoef = (-6.0f * tt) + (6.0f * t);
    float cCoef = 1.0f + ((3.0f * tt) - (4.0f * t));
    float dCoef = (3.0f * tt) - (2.0f * t);
    return (aCoef * a) + (bCoef * b) + (cCoef * c) + (dCoef * d);
}

void MBHermiteCalcV(HuVecF *a, HuVecF *b, HuVecF *c, HuVecF *d, HuVecF *dst, float t)
{
    dst->x = Mb5HermiteCalc(a->x, b->x, c->x, d->x, t);
    dst->y = Mb5HermiteCalc(a->y, b->y, c->y, d->y, t);
    dst->z = Mb5HermiteCalc(a->z, b->z, c->z, d->z, t);
}

void MBDataClose(void) { } /* MP4 reads MP5's data from mp5rt.bin file by file: nothing stays open */
void MBOvlGoto(OMOVL ovl) { (void)ovl; } /* MP5 story / tutorial exits only */
BOOL MBPauseFlagCheck(void) { return FALSE; }
BOOL MBPauseProcCheck(void) { return FALSE; }
void MBPauseDisableSet(BOOL disableF) { (void)disableF; } /* MP4's pause menu is MP4's */
void MBPauseWatchProcStop(void) { }
BOOL MBTutorialExec(int instNo) { (void)instNo; return FALSE; } /* MP5 tutorial: party boards never run it */
BOOL MBTutorialExitFlagGet(void) { return FALSE; }
void MBTelopLast5Create(void) { } /* MP4 runs its own last 5 turns */

static s32 Mb5Abs(s32 v) { return v < 0 ? -v : v; }

/* MP5 telop.c: the stronger of the two sticks, 8 dead zone */
static s8 Mb5StkPick(s8 a, s8 b)
{
    if (Mb5Abs(a) > Mb5Abs(b)) {
        return (Mb5Abs(a) < 8) ? 0 : a;
    }
    return (Mb5Abs(b) < 8) ? 0 : b;
}

s8 MBPadStkXGet(int padNo) { return Mb5StkPick(HuPadStkX[padNo], HuPadSubStkX[padNo]); }
s8 MBPadStkYGet(int padNo) { return Mb5StkPick(HuPadStkY[padNo], HuPadSubStkY[padNo]); }

/* ---- motions: MP5 hu3d extras ------------------------------------------------------------------------- */

void Mb5MotionAttrSet(s16 motId, u16 attr) { (void)motId; (void)attr; } /* MP5 port gap: RESET_LOCK (circuit win loop) */
void Mb5MotionAttrReset(s16 motId, u16 attr) { (void)motId; (void)attr; }

/* MP5 hsfmotion.c timing hook: the hook runs when the model's "NOW" object key fires (capsule grab sound). MP4 has
   no such key check: the engine calls the hook once, when the motion passes its middle */
typedef struct {
    s16 modelId;
    s16 motId;
    BOOL done;
    HU3DTIMINGHOOK hook;
} Mb5TimingHook;

#define MB5_TIMINGHOOK_MAX 8
static Mb5TimingHook mb5TimingHook[MB5_TIMINGHOOK_MAX];
static OMOBJ *mb5TimingObj;

static void Mb5TimingUpdate(OMOBJ *obj)
{
    s32 i;
    BOOL any = FALSE;

    if (BoardIsKill()) {
        memset(mb5TimingHook, 0, sizeof(mb5TimingHook));
        mb5TimingObj = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    for (i = 0; i < MB5_TIMINGHOOK_MAX; i++) {
        Mb5TimingHook *h = &mb5TimingHook[i];
        HU3DMODEL *modelP;
        if (h->hook == NULL) {
            continue;
        }
        any = TRUE;
        modelP = &Hu3DData[h->modelId];
        if (modelP->hsf == NULL) {
            h->hook = NULL;
            continue;
        }
        if (modelP->motId != h->motId) {
            h->motId = modelP->motId;
            h->done = FALSE;
        }
        if (!h->done && Hu3DMotionMaxTimeGet(h->modelId) > 0
            && Hu3DMotionTimeGet(h->modelId) >= Hu3DMotionMaxTimeGet(h->modelId) * 0.5f) {
            h->done = TRUE;
            h->hook(h->modelId, h->motId, FALSE);
        }
    }
    if (!any) {
        mb5TimingObj = NULL;
        omDelObjEx(boardObjMan, obj);
    }
}

void Mb5MotionTimingHookSet(s16 modelId, HU3DTIMINGHOOK hook)
{
    s32 i;
    s32 freeNo = -1;

    if (modelId < 0) {
        return;
    }
    for (i = 0; i < MB5_TIMINGHOOK_MAX; i++) {
        if (mb5TimingHook[i].hook != NULL && mb5TimingHook[i].modelId == modelId) {
            freeNo = i;
            break;
        }
        if (mb5TimingHook[i].hook == NULL && freeNo < 0) {
            freeNo = i;
        }
    }
    if (freeNo < 0) {
        return;
    }
    mb5TimingHook[freeNo].modelId = modelId;
    mb5TimingHook[freeNo].motId = Hu3DData[modelId].motId;
    mb5TimingHook[freeNo].done = FALSE;
    mb5TimingHook[freeNo].hook = hook;
    if (hook != NULL && mb5TimingObj == NULL) {
        mb5TimingObj = omAddObjEx(boardObjMan, 257, 0, 0, -1, Mb5TimingUpdate);
    }
}

/* ---- models (MP5 model.c) ------------------------------------------------------------------------------ */

BOOL MBModelAlphaSet(MBMODELID modelId, u8 alpha) { return BoardModelAlphaSet(modelId, alpha) == 0; }
BOOL MBModelAttrReset(MBMODELID modelId, u32 attr) { return BoardModelAttrReset(modelId, attr) == 0; }
BOOL MBModelDispGet(MBMODELID modelId) { return BoardModelVisibilityGet(modelId) ? TRUE : FALSE; }
BOOL MBModelHookReset(MBMODELID modelId) { return BoardModelHookReset(modelId) == 0; }
BOOL MBModelLayerSet(MBMODELID modelId, u8 layer) { return BoardModelLayerSet(modelId, layer) == 0; }
BOOL MBModelMtxSet(MBMODELID modelId, Mtx *mtx) { return mtx != NULL && BoardModelMtxSet(modelId, mtx) == 0; }
BOOL MBModelRotGet(MBMODELID modelId, HuVecF *rot) { return rot != NULL && BoardModelRotGet(modelId, rot) == 0; }
BOOL MBModelRotSet(MBMODELID modelId, float x, float y, float z) { return BoardModelRotSet(modelId, x, y, z) == 0; }
BOOL MBModelScaleGet(MBMODELID modelId, HuVecF *scale) { return scale != NULL && BoardModelScaleGet(modelId, scale) == 0; }
BOOL MBModelScaleSet(MBMODELID modelId, float x, float y, float z) { return BoardModelScaleSet(modelId, x, y, z) == 0; }

BOOL MBModelScaleSetV(MBMODELID modelId, const HuVecF *scale)
{
    if (!scale) {
        return FALSE;
    }
    return MBModelScaleSet(modelId, scale->x, scale->y, scale->z);
}

BOOL MBModelRotYSet(MBMODELID modelId, float rotY)
{
    HuVecF rot;

    if (!MBModelRotGet(modelId, &rot)) {
        return FALSE;
    }
    return MBModelRotSet(modelId, rot.x, MBAngleWrap(rotY), rot.z);
}

BOOL MBModelHookSet(MBMODELID modelId, char *objName, MBMODELID hookMdlId)
{
    if (objName == NULL || BoardModelHookSet(modelId, objName, hookMdlId) != 0) {
        return FALSE;
    }
    BoardModelPosSet(hookMdlId, 0, 0, 0);
    return TRUE;
}

BOOL MBModelMtxGet(MBMODELID modelId, Mtx *mtx)
{
    s16 id = BoardModelIDGet(modelId);

    if (id < 0 || mtx == NULL) {
        return FALSE;
    }
    MTXCopy(Hu3DData[id].mtx, *mtx);
    return TRUE;
}

BOOL MBModelZWriteOffSet(MBMODELID modelId, BOOL zWriteOff)
{
    if (zWriteOff) {
        return BoardModelAttrSet(modelId, HU3D_ATTR_ZWRITE_OFF) == 0;
    }
    return BoardModelAttrReset(modelId, HU3D_ATTR_ZWRITE_OFF) == 0;
}

int MBMotionCreate(MBMODELID modelId, int dataNum)
{
    s32 num = Mb5DataNum(dataNum);

    if (num < 0) {
        return MB_MOT_NONE;
    }
    return BoardModelMotionCreate(modelId, num);
}

BOOL MBMotionNoSet(MBMODELID modelId, int motNo, u32 attr)
{
    if (motNo < 0) {
        return FALSE;
    }
    BoardModelMotionSpeedSet(modelId, 1);
    return BoardModelMotionStart(modelId, motNo, attr) == 0;
}

BOOL MBMotionShiftSet(MBMODELID modelId, int motNo, float start, float end, u32 attr)
{
    if (motNo < 0) {
        return FALSE;
    }
    return BoardModelMotionShiftSet(modelId, motNo, start, end, attr) == 0;
}

/* ---- players (MP5 player.c) --------------------------------------------------------------------------- */

BOOL MBPlayerAliveCheck(int playerNo);
void MBPlayerMotionNoSet(int playerNo, int motNo, u32 attr);
void MBPlayerMotionNoShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
BOOL MBPlayerMotionEndCheck(int playerNo);
void MBSaiObjHit(int playerNo);

int MBPlayerAliveGet(int *playerNo)
{
    int num = 0;
    int i;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        if (MBPlayerAliveCheck(i)) {
            if (playerNo) {
                playerNo[num] = i;
            }
            num++;
        }
    }
    return num;
}

BOOL MBPlayerAllComCheck(void) { return BoardPlayerIsAllCom() ? TRUE : FALSE; }
BOOL MBPlayerStoryComCheck(int playerNo) { (void)playerNo; return TRUE; } /* party: everyone plays */
BOOL MBPlayerStoryPlayerCheck(int playerNo) { return playerNo == 0; }
int MBPlayerStoryPlayerGet(void) { return 0; }

/* capsules in hand = MP4's item slots (the Items rule's orbs / capsules, OrbAdd ...): MP5 team mode's shared 5 are
   MP4's 3 each */
int MBPlayerCapsuleMaxGet(void) { return 3; }
s8 MBPlayerCapsuleGet(int playerNo, int index) { return (s8)OrbGetSlot(playerNo, index); }
int MBPlayerCapsuleAdd(int playerNo, int capsuleNo) { return OrbAdd(playerNo, capsuleNo); }
int MBPlayerCapsuleFind(int playerNo, int capsuleNo) { return OrbFind(playerNo, capsuleNo); }
int MBPlayerCapsuleNumGet(int playerNo) { return OrbCount(playerNo); }
int MBPlayerCapsuleRemove(int playerNo, int index) { return OrbRemoveSlot(playerNo, index); }
int MBPlayerCapsuleUseGet(void) { return Mb5PlayerX(GWSystem.player_curr)->capsuleUse; }
void MBPlayerCapsuleUseSet(int capsuleNo) { Mb5PlayerX(GWSystem.player_curr)->capsuleUse = capsuleNo; }

void MBPlayerCoinSet(int playerNo, int coinNum) { BoardPlayerCoinsSet(playerNo, coinNum); }

static s32 Mb5PlayerGrpGet(s32 playerNo) { return GWPlayer[playerNo].team; }

int MBPlayerGrpFind(int playerNo)
{
    int i;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        if (i != playerNo && Mb5PlayerGrpGet(playerNo) == Mb5PlayerGrpGet(i)) {
            break;
        }
    }
    return i;
}

int MBPlayerGrpFindPlayer(int grpNo, int memberNo)
{
    int i;
    int no = 0;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        if (grpNo != Mb5PlayerGrpGet(i)) {
            continue;
        }
        if (no == memberNo) {
            return i;
        }
        no++;
    }
    return -1;
}

s16 MBPlayerGrpRankGet(int grp)
{
    int score[2] = { 0, 0 };
    int i;
    int rank = 0;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        s32 g = Mb5PlayerGrpGet(i) & 1;
        score[g] += GWPlayer[i].coins + GWPlayer[i].stars * 2048;
    }
    for (i = 0; i < 2; i++) {
        if (i != grp && score[grp] < score[i]) {
            rank++;
        }
    }
    return rank;
}

void MBPlayerLayerSet(int playerNo, int layer) { BoardPlayerLayerSet(playerNo, layer); }
void MBPlayerMotIdleSet(int playerNo) { MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP); }

void MBPlayerMotionEndWait(int playerNo)
{
    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
}

int MBPlayerMotionNoGet(int playerNo) { return BoardPlayerCurrMotionGet(playerNo); }
void MBPlayerMotionTimeSet(int playerNo, float time) { BoardPlayerMotionTimeSet(playerNo, time); }
/* MP5 names by MP5 character number; MP4's window takes the player's character (guests too) as the insert */
u32 MBPlayerNameMesGet(int playerNo) { return GWPlayer[playerNo].character; }

void MBPlayerPosReset(int playerNo)
{
    Vec pos;

    BoardSpacePosGet(0, GWPlayer[playerNo].space_curr, &pos);
    BoardPlayerPosSetV(playerNo, &pos);
}

void MBPlayerPosRestoreAll(void)
{
    int i;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        BoardPlayerCornerPosSet(i); /* MP4: corner by turn order on a shared space, like MP5's orderNo corners */
    }
}

void MBPlayerPosSet(int playerNo, float posX, float posY, float posZ) { BoardPlayerPosSet(playerNo, posX, posY, posZ); }
float MBPlayerRotYGet(int playerNo) { return BoardPlayerRotYGet(playerNo); }

void MBPlayerRotYSet(int playerNo, float rotY)
{
    rotY = fmod(rotY, 360);
    if (rotY < 0) {
        rotY += 360;
    }
    BoardPlayerRotYSet(playerNo, rotY);
}

void MBPlayerSaiMotExec(int playerNo)
{
    int time = 0;

    MBPlayerMotionNoSet(playerNo, MB_PLAYER_MOT_JUMPSAI, HU3D_MOTATTR_NONE);
    do {
        if (time++ == 27) {
            MBSaiObjHit(playerNo);
        }
        HuPrcVSleep();
    } while (MBPlayerMotionEndCheck(playerNo) == FALSE);
    MBPlayerMotIdleSet(playerNo);
}

int MBPlayerSaiTypeGet(int saiMode)
{
    static const int saiTbl[5][2] = {
        { MB_SAIMODE_NORMAL, SAITYPE_NORMAL }, { MB_SAIMODE_KINOKO, SAITYPE_KINOKO },
        { MB_SAIMODE_SKINOKO, SAITYPE_SKINOKO }, { MB_SAIMODE_NKINOKO, SAITYPE_NKINOKO },
        { MB_SAIMODE_KILLER, SAITYPE_KILLER },
    };
    int i;

    for (i = 0; i < 5; i++) {
        if (saiTbl[i][0] == saiMode) {
            return saiTbl[i][1];
        }
    }
    return SAITYPE_NORMAL;
}

int MBPlayerStarGet(int playerNo) { return GWPlayer[playerNo].stars; }

void MBPlayerStarAdd(int playerNo, int starNum)
{
    MBAudFXPlay(MSM_SE_CMN_09);
    BoardPlayerStarsAdd(playerNo, starNum);
}

/* MP5 MBPlayerWalkMain: walk (run move, looping) from srcPos to dstPos in maxTime frames, facing the way */
typedef struct {
    s16 playerNo;
    s16 time;
    s16 maxTime;
    HuVecF src;
    HuVecF dst;
} Mb5WalkWork;

static Mb5WalkWork mb5WalkWork[GW_PLAYER_MAX];
static OMOBJ *mb5WalkObj[GW_PLAYER_MAX];

static void Mb5WalkUpdate(OMOBJ *obj)
{
    Mb5WalkWork *work = &mb5WalkWork[obj->work[0]];
    HuVecF pos;
    float t;

    if (BoardIsKill()) {
        mb5WalkObj[work->playerNo] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    work->time++;
    t = (float)work->time / work->maxTime;
    pos.x = work->src.x + (work->dst.x - work->src.x) * t;
    pos.y = work->src.y + (work->dst.y - work->src.y) * t;
    pos.z = work->src.z + (work->dst.z - work->src.z) * t;
    BoardPlayerPosSetV(work->playerNo, &pos);
    if (work->time >= work->maxTime) {
        MBPlayerMotIdleSet(work->playerNo);
        mb5WalkObj[work->playerNo] = NULL;
        omDelObjEx(boardObjMan, obj);
    }
}

void MBPlayerWalkExec(int playerNo, HuVecF *srcPos, HuVecF *dstPos, s16 maxTime, HuVecF *rot, BOOL waitF)
{
    Mb5WalkWork *work = &mb5WalkWork[playerNo];
    HuVecF src;

    if (srcPos) {
        src = *srcPos;
    } else {
        BoardPlayerPosGet(playerNo, &src);
    }
    if (maxTime <= 0) {
        maxTime = 1;
    }
    work->playerNo = playerNo;
    work->time = 0;
    work->maxTime = maxTime;
    work->src = src;
    work->dst = *dstPos;
    if (rot) {
        BoardPlayerRotSetV(playerNo, rot);
    } else if (dstPos->x != src.x || dstPos->z != src.z) {
        BoardPlayerRotYSet(playerNo, atan2d(dstPos->x - src.x, dstPos->z - src.z));
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_WALK, 0, 8, HU3D_MOTATTR_LOOP);
    if (mb5WalkObj[playerNo] == NULL) {
        mb5WalkObj[playerNo] = omAddObjEx(boardObjMan, 256, 0, 0, -1, Mb5WalkUpdate);
        mb5WalkObj[playerNo]->work[0] = playerNo;
    }
    if (waitF) {
        while (mb5WalkObj[playerNo] != NULL) {
            HuPrcVSleep();
        }
    }
}

/* the steps-left counter over the player (MP5 walk number = MP4's roll counter) */
void MBWalkNumCreate(int playerNo, BOOL carF) { (void)carF; BoardRollCreate(playerNo, 0); }
void MBWalkNumDispSet(int playerNo, BOOL dispF) { (void)playerNo; BoardRollDispSet(dispF); }
void MBWalkNumKill(int playerNo) { (void)playerNo; BoardRollUpdateSet(0); }

/* ---- spaces (MP5 masu.c) ------------------------------------------------------------------------------ */

void Mb5KoopaKeepSet(s32 masuId, BOOL onF); /* mp5engine.c */

int MBMasuNumGet(int layer);
MASU *MBMasuGet(int layer, int id);
int MBMasuTypeGet(int layer, int id);
u32 MBMasuFlagGet(int layer, int id);

int MBMasuFlagFind(int layer, u32 flag, u32 mask)
{
    int num = MBMasuNumGet(layer);
    int i;

    for (i = 1; i <= num; i++) {
        if (flag == (MBMasuGet(layer, i)->flag & mask)) {
            return i;
        }
    }
    return MASU_NULL;
}

int MBMasuCapsuleGet(int layer, int id)
{
    MASU *masuP = MBMasuGet(layer, id);

    if (masuP == NULL) {
        return CAPSULE_NULL;
    }
    return masuP->capsuleNo;
}

void MBMasuCapsuleSet(int layer, int id, int capsuleNo)
{
    MASU *masuP = MBMasuGet(layer, id);

    if (masuP == NULL) {
        return;
    }
    if (id == Mb5SystemX()->saiMasuId) {
        MBMasuSaiHiddenSet();
    }
    if (id <= 256) {
        Mb5SystemX()->masuCapsule[id - 1] = capsuleNo;
    }
    if (masuP->capsuleNo == CAPSULE_KOOPA && capsuleNo != CAPSULE_KOOPA) {
        Mb5KoopaKeepSet(id, FALSE);
    }
    masuP->capsuleNo = capsuleNo;
    if (layer != MASU_LAYER_DEFAULT) {
        return;
    }
    if (capsuleNo == CAPSULE_KOOPA) {
        Mb5KoopaKeepSet(id, TRUE); /* kept with the game (mp5engine.c) */
    }
    /* under Items rule 5 the capsule is MP4's orb-space list's too (it lasts over minigames, item5.c draws it) */
    if (Item5On()) {
        OrbMasuClear(id);
        if (capsuleNo >= 0) {
            OrbMasuSet(id, capsuleNo, -1);
        }
    }
}

/* MP5 type -> the MP4 space type drawn and walked on (KUPA = Bowser space, VS = battle, ? = happening) */
static const s8 mb5Mp4TypeTbl[MASU_TYPE_MAX] = { 0, 1, 2, 3, 6, 1, 6, 5, 1 };

void MBMasuTypeSet(int layer, int id, int type)
{
    MASU *masuP = MBMasuGet(layer, id);

    if (masuP == NULL) {
        return;
    }
    masuP->type = type;
    if (layer == MASU_LAYER_DEFAULT && type >= 0 && type < MASU_TYPE_MAX && BoardSpaceTypeGet(0, id) != 8) {
        BoardSpaceTypeSet(0, id, mb5Mp4TypeTbl[type]); /* 8 = MP4's star space now: MP4 puts it back itself */
    }
}

void MBMasuEffSet(int masuId, int effNo)
{
    MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);

    if (masuP) {
        masuP->effNo = effNo;
    }
}

void MBMasuEffClear(void)
{
    int i;
    int num = MBMasuNumGet(MASU_LAYER_DEFAULT);

    for (i = 1; i <= num; i++) {
        MBMasuEffSet(i, MASU_EFF_NONE);
    }
}

int MBMasuFlagMatchFind(int layer, u32 flag) { return MBMasuFlagFind(layer, flag, flag); }

int MBMasuLinkTblGet(int layer, int id, s16 *linkTbl)
{
    int i, j;
    int linkNum = 0;
    int num = MBMasuNumGet(layer);

    for (i = 1; i <= num; i++) {
        MASU *masuP = MBMasuGet(layer, i);
        for (j = 0; j < masuP->linkNum; j++) {
            if (masuP->linkTbl[j] == id && linkNum < MASU_LINK_MAX) {
                linkTbl[linkNum++] = i;
            }
        }
    }
    return linkNum;
}

/* MP5 masu.c path search, word for word (MBMasuPathCheck asks the board's path-check hook first, e.g. Rainbow
   Dream's rainbows). One change: MP5's Star is a space type; here a search for MASU_TYPE_STAR finds MP4's star. */
static MASUPATHCHECKHOOK masuPathCheckHook;
static int masuPathCnt;
static int masuPathLen;
static int masuPathId;
static u8 masuPathVisitF[MP5_MASU_MAX + 1];

void MBMasuPathCheckHookSet(MASUPATHCHECKHOOK hook)
{
    masuPathCheckHook = hook;
}

int MBMasuPathCheck(s16 masuId, s16 *linkTbl, BOOL endF)
{
    MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    MASU *masuLinkP;
    int i;
    int linkNum;

    if (masuP == NULL) {
        return 0;
    }
    if (masuPathCheckHook != NULL) {
        if ((linkNum = masuPathCheckHook(masuId, masuP->flag, linkTbl, endF)) >= 0) {
            return linkNum;
        }
    }
    linkNum = 0;
    for (i = 0; i < masuP->linkNum; i++) {
        masuLinkP = MBMasuGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]);
        if (masuLinkP == NULL) {
            continue;
        }
        if ((masuLinkP->flag & MASU_FLAG_BLOCKL) == 0 && (masuLinkP->flag & MASU_FLAG_BLOCKR) == 0 && (masuLinkP->flag & MBBranchFlagGet()) == 0) {
            linkTbl[linkNum++] = masuP->linkTbl[i];
        }
    }
    return linkNum;
}

int MBMasuPathNoLoopCheck(s16 masuId, s16 *linkTbl)
{
    return MBMasuPathCheck(masuId, linkTbl, FALSE);
}

static BOOL MasuPathTypeHit(s16 masuId, s16 type)
{
    if (type == MASU_TYPE_STAR) {
        return masuId == BoardSpaceStarGetCurr();
    }
    return type == MBMasuTypeGet(MASU_LAYER_DEFAULT, masuId);
}

static void MasuPathCheckType(s16 masuId, s16 type, BOOL endF)
{
    s16 linkTbl[MASU_LINK_MAX];
    int i;
    int linkNum;

    if (MasuPathTypeHit(masuId, type)) {
        if (masuPathCnt < masuPathLen) {
            masuPathLen = masuPathCnt;
            masuPathId = masuId;
        }
        return;
    }
    masuPathCnt++;
    masuPathVisitF[masuId] = TRUE;
    linkNum = MBMasuPathCheck(masuId, linkTbl, endF);
    for (i = 0; i < linkNum; i++) {
        if (masuPathVisitF[linkTbl[i]]) {
            continue;
        }
        MasuPathCheckType(linkTbl[i], type, endF);
    }
    masuPathCnt--;
    masuPathVisitF[masuId] = FALSE;
}

int MBMasuPathTypeWrapLenGet(s16 masuId, s16 type, BOOL endF)
{
    masuPathCnt = 0;
    masuPathLen = 9999;
    masuPathId = MASU_NULL;
    memset(masuPathVisitF, 0, sizeof(masuPathVisitF));
    if (masuId > 0 && masuId <= MP5_MASU_MAX) {
        MasuPathCheckType(masuId, type, endF);
    }
    return masuPathLen;
}

int MBMasuPathTypeLenGet(s16 masuId, s16 type)
{
    return MBMasuPathTypeWrapLenGet(masuId, type, FALSE);
}

static void MasuPathCheckFlag(s16 masuId, u32 flag, u32 mask)
{
    s16 linkTbl[MASU_LINK_MAX];
    int i;
    int linkNum;

    if (flag == (mask & MBMasuFlagGet(MASU_LAYER_DEFAULT, masuId))) {
        if (masuPathCnt < masuPathLen) {
            masuPathLen = masuPathCnt;
            masuPathId = masuId;
        }
        return;
    }
    masuPathCnt++;
    masuPathVisitF[masuId] = TRUE;
    linkNum = MBMasuPathNoLoopCheck(masuId, linkTbl);
    for (i = 0; i < linkNum; i++) {
        if (masuPathVisitF[linkTbl[i]]) {
            continue;
        }
        MasuPathCheckFlag(linkTbl[i], flag, mask);
    }
    masuPathCnt--;
    masuPathVisitF[masuId] = FALSE;
}

int MBMasuPathFlagLenGet(s16 masuId, u32 flag, u32 mask)
{
    masuPathCnt = 0;
    masuPathLen = 9999;
    masuPathId = MASU_NULL;
    memset(masuPathVisitF, 0, sizeof(masuPathVisitF));
    if (masuId > 0 && masuId <= MP5_MASU_MAX) {
        MasuPathCheckFlag(masuId, flag, mask);
    }
    return masuPathLen;
}

int MBMasuPathFlagMatchLenGet(s16 masuId, u32 mask)
{
    return MBMasuPathFlagLenGet(masuId, mask, mask);
}

s16 MBMasuPathMasuGet(s16 masuId, s16 type)
{
    MBMasuPathTypeLenGet(masuId, type);
    return masuPathId;
}

s16 MBMasuPathMasuWrapGet(s16 masuId, s16 type, BOOL endF)
{
    MBMasuPathTypeWrapLenGet(masuId, type, endF);
    return masuPathId;
}

static void MasuPathCheck(s16 masuId, s16 masuIdEnd, BOOL endF)
{
    s16 linkTbl[MASU_LINK_MAX];
    int i;
    int linkNum;

    if (masuId == masuIdEnd) {
        if (masuPathCnt < masuPathLen) {
            masuPathLen = masuPathCnt;
            masuPathId = masuId;
        }
        return;
    }
    masuPathCnt++;
    masuPathVisitF[masuId] = TRUE;
    linkNum = MBMasuPathCheck(masuId, linkTbl, endF);
    for (i = 0; i < linkNum; i++) {
        if (masuPathVisitF[linkTbl[i]]) {
            continue;
        }
        MasuPathCheck(linkTbl[i], masuIdEnd, endF);
    }
    masuPathCnt--;
    masuPathVisitF[masuId] = FALSE;
}

int MBMasuPathWrapLenGet(s16 masuId, s16 masuIdEnd, BOOL endF)
{
    masuPathCnt = 0;
    masuPathLen = 9999;
    masuPathId = MASU_NULL;
    memset(masuPathVisitF, 0, sizeof(masuPathVisitF));
    if (masuId > 0 && masuId <= MP5_MASU_MAX) {
        MasuPathCheck(masuId, masuIdEnd, endF);
    }
    return masuPathLen;
}

int MBMasuPathLenGet(s16 masuId, s16 masuIdEnd)
{
    return MBMasuPathWrapLenGet(masuId, masuIdEnd, FALSE);
}

int MBPlayerBestPathGet(void)
{
    int i;
    int bestPlayer = -1;
    int minLen = 9999;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        int len = MBMasuPathTypeLenGet(GWPlayer[i].space_curr, MASU_TYPE_STAR);
        if (len < minLen) {
            minLen = len;
            bestPlayer = i;
        }
    }
    if (bestPlayer < 0) {
        return frandmod(4);
    }
    return bestPlayer;
}

void MBMasuPlayerLightSet(int playerNo, BOOL dispLightF) { Mb5PlayerX(playerNo)->dispLightF = dispLightF; }

void MBMasuSaiHiddenSet(void)
{
    /* MP5's hidden Dice Block space: MP4 hides its own blocks (Bonus "hidden blocks" rule), MP5's stays off */
    Mb5SystemX()->saiMasuId = MASU_NULL;
}

int MBMasuStarGet(int starNo) { return BoardSpaceStarGet(starNo % MASU_STAR_MAX); }

s16 MBMasuTargetGet(s16 masuId)
{
    int i;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
        s16 linkTbl[MASU_LINK_MAX];
        if (masuP == NULL) {
            break;
        }
        if (masuP->flag & MASU_FLAG_JUMPFROM) {
            return masuId;
        }
        if (MBMasuLinkTblGet(MASU_LAYER_DEFAULT, masuId, linkTbl) == 0) {
            break;
        }
        masuId = linkTbl[0];
    }
    return MASU_NULL;
}

s16 MBMasuCarNextGet(s16 masuId)
{
    s16 masuTarget = MBMasuTargetGet(masuId);
    MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuTarget);
    int i;

    if (masuP == NULL) {
        return MASU_NULL;
    }
    for (i = 0; i < masuP->linkNum; i++) {
        MASU *linkMasuP = MBMasuGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]);
        if (linkMasuP && (linkMasuP->flag & MASU_FLAG_JUMPFROM)) {
            return masuP->linkTbl[i];
        }
    }
    return MASU_NULL;
}

s16 MBMasuCarPrevGet(s16 masuId)
{
    s16 masuTarget = MBMasuTargetGet(masuId);
    int num = MBMasuNumGet(MASU_LAYER_DEFAULT);
    int i, j;

    for (i = 1; i <= num; i++) {
        MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, i);
        for (j = 0; j < masuP->linkNum; j++) {
            if (masuP->linkTbl[j] == masuTarget && (masuP->flag & MASU_FLAG_JUMPFROM)) {
                return i;
            }
        }
    }
    return MASU_NULL;
}

s16 MBMasuCarTargetGet(s16 masuId, s16 playerNo)
{
    int i, j;

    for (i = 0; i < playerNo; i++) {
        MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
        if (masuP == NULL) {
            break;
        }
        for (j = 0; j < masuP->linkNum; j++) {
            MASU *linkMasuP = MBMasuGet(MASU_LAYER_DEFAULT, masuP->linkTbl[j]);
            if (linkMasuP && !(linkMasuP->flag & MASU_FLAG_JUMPFROM) && !(linkMasuP->flag & MASU_FLAG_BLOCKR)) {
                masuId = masuP->linkTbl[j];
                break;
            }
        }
    }
    return masuId;
}

/* MP5 masu.c masuDonkeyTbl: the board's DK spots (type 8) in file order */
s16 MBMasuDonkeySet(s16 no)
{
    int num = MBMasuNumGet(MASU_LAYER_DEFAULT);
    int i;
    int k = 0;

    if (no < 0) {
        return MASU_NULL;
    }
    for (i = 1; i <= num; i++) {
        MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, i);
        if (masuP->flag & MB5_MASU_DONKEYSPOT) {
            if (k++ == no) {
                masuP->flag |= MB5_MASU_DONKEYSPOT;
                MBMasuTypeSet(MASU_LAYER_DEFAULT, i, MASU_TYPE_DONKEY);
                MBMasuCapsuleSet(MASU_LAYER_DEFAULT, i, CAPSULE_DONKEY);
                return i;
            }
        }
    }
    return MASU_NULL;
}

/* ---- stars: MP4's star (one at a time, MP4's order) ----------------------------------------------------- */

u8 MBStarNextNoGet(void) { return GWSystem.star_pos; }
int MBStarNoRandGet(void) { return BoardSpaceStarGetRandom(GWSystem.star_pos); }
void MBStarNoReset(int no) { (void)no; }
void MBStarCreate(int no) { if (no >= 0) BoardSpaceStarSetIndex(no); }
void MBStarDispSetAll(BOOL dispF) { (void)dispF; } /* MP5 port gap: MP4's star stand stays */
void MBStarMasuDispSet(int masuId, BOOL dispF) { (void)masuId; (void)dispF; }
void MBStarGetExec(int playerNo, HuVecF *pos)
{
    Vec from;

    if (pos != NULL) {
        from = *(Vec *)pos;
    } else { /* MP5 StarGetMain passes none: the Star comes down over the player */
        BoardPlayerPosGet(playerNo, &from);
        from.y += 700;
    }
    BoardStarGive(playerNo, &from);
}
void MBStarMapViewExec(int playerNo, int no) { if (no >= 0) BoardSpaceStarSetIndex(no); BoardStarShowNext(playerNo); }

void MBStarMapViewProcExec(int playerNo, HuVecF *pos, int no)
{
    (void)pos;
    MBStarMapViewExec(playerNo, no);
}

/* the star scroll of MP5 scroll.c (camera glides to the new star): MP4's star show does it */
void MBStarScrollCreate(HuVecF *startPos, HuVecF *endPos, s16 maxTime) { (void)startPos; (void)endPos; (void)maxTime; }
BOOL MBStarScrollDoneCheck(void) { return TRUE; }
void MBStarScrollKill(void) { }
void MBStarScrollStart(void) { }

/* ---- camera (MP5 camera.c) ---------------------------------------------------------------------------- */

void MBCameraPosViewSet(const HuVecF *pos, const HuVecF *rot, const HuVecF *offset, float zoom, float fov, s16 maxTime)
{
    BoardCameraMotionStartEx(-1, (Vec *)rot, (Vec *)offset, zoom < 0 ? -1 : zoom, fov < 0 ? -1 : fov, maxTime);
    if (pos) {
        Vec p = *(Vec *)pos;
        if (offset) {
            VECAdd(&p, (Vec *)offset, &p);
        }
        boardCamera.target_space = -1;
        boardCamera.target_mdl = -1;
        boardCamera.focus.target_end = p;
    }
}

void MBCameraPlayerViewSet(s16 playerNo, const HuVecF *rot, const HuVecF *offset, float zoom, float fov, s16 maxTime)
{
    if (playerNo < 0) {
        MBCameraPosViewSet(NULL, rot, offset, zoom, fov, maxTime);
        return;
    }
    BoardCameraMotionStartEx(BoardPlayerModelGet(playerNo), (Vec *)rot, (Vec *)offset, zoom < 0 ? -1 : zoom,
        fov < 0 ? -1 : fov, maxTime);
}

void MBCameraFocusSet(MBMODELID modelId)
{
    if (modelId >= 0) {
        BoardCameraTargetModelSet(modelId);
    }
}

/* MP5 viewTbl (camera.c): rotX, zoom, fov of the board views */
static const MBVIEW mb5ViewTbl[] = {
    { -33, 1800, 25 }, { -33, 2100, 25 }, { -33, 3200, 25 },
};
static int mb5ViewNo;

int MBCameraViewNoGet(void) { return mb5ViewNo; }

void MBCameraViewNoSet(int playerNo, int viewNo)
{
    static const HuVecF offset = { 0, 100, 0 };
    HuVecF rot;

    if (viewNo < 0 || viewNo >= (int)(sizeof(mb5ViewTbl) / sizeof(mb5ViewTbl[0]))) {
        return;
    }
    mb5ViewNo = viewNo;
    rot.x = mb5ViewTbl[viewNo].rotX;
    rot.y = rot.z = 0;
    MBCameraPlayerViewSet(playerNo, &rot, &offset, mb5ViewTbl[viewNo].zoom, mb5ViewTbl[viewNo].fov,
        boardCamera.moving ? 21 : 1);
}

void MBCameraPointFocusSet(HuVecF *rot, HuVecF *offset, float fov, s16 maxTime)
{
    /* MP5 frames every live player; MP4's camera frames the current one at the middle view */
    MBCameraPlayerViewSet(GWSystem.player_curr, rot, offset, mb5ViewTbl[2].zoom, fov, maxTime);
}

BOOL MBCameraMotionCheck(void) { return BoardCameraMotionIsDone() ? TRUE : FALSE; }
void MBCameraZoomSet(float zoom) { BoardCameraZoomSet(zoom); }

/* ---- music (MP5 audio.c) ------------------------------------------------------------------------------ */

/* MP5 streams are not on this disc yet: each plays from 0x400 + MP5 number if imported, else MP4's nearest music */
static s32 Mb5MusMp4(s32 id)
{
    switch (id) {
        case MSM_STREAM_BOARD_STAR: return 7;
        case MSM_STREAM_BOARD_BATTLE: return 4;
        case MSM_STREAM_CAPSULE_KOOPA: return 6;
        case MSM_STREAM_BOARD_LAST5: return 8;
        case MSM_STREAM_BOARD_RESULT_KETTOU: return 4;
        case MSM_STREAM_CAPSULE_CHANCE: return 9;
        default: return 1;
    }
}

static s32 mb5MusId[2] = { -1, -1 };

void MBMusPlay(int chan, int id, s8 vol, u16 fadeSpeed)
{
    if (chan < 0 || chan > 1) {
        return;
    }
    if (mb5MusId[chan] == id && BoardMusStatusGet(chan) == MSM_MUS_PLAY) {
        return;
    }
    mb5MusId[chan] = id;
    BoardMusStartFallback(chan, 0x400 + id, Mb5MusMp4(id), vol, fadeSpeed);
}

void MBMusMainPlay(void)
{
    mb5MusId[0] = -1;
    BoardMusStartBoard();
}

BOOL MBMusCheck(int chan) { return BoardMusStatusGet(chan) != MSM_MUS_DONE; }

void MBMusFadeOut(int chan, u16 speed)
{
    mb5MusId[chan & 1] = -1;
    BoardAudSeqFadeOut(chan, speed);
}

void MBMusFadeOutDefault(int chan) { MBMusFadeOut(chan, 1000); }
void MBMusPauseFadeOut(int chan, BOOL pauseF, int speed) { BoardAudSeqPause(chan, pauseF, speed); }

/* MP5 jingles -> MP4's (6 fanfare, 2 bad news, 9 / 10 good news) */
int MBMusPlayJingle(s16 id)
{
    s16 mp4;

    switch (id) {
        case MSM_STREAM_JNGL_BOWSER_IN:
        case MSM_STREAM_JNGL_MG_LOSE: mp4 = 2; break;
        case MSM_STREAM_JNGL_MG_WIN: mp4 = 10; break;
        case MSM_STREAM_JNGL_SAMENUM:
        case MSM_STREAM_JNGL_SAMENUM_TRIPLE: mp4 = 9; break;
        default: mp4 = 6; break;
    }
    return HuAudSStreamPlay(mp4);
}

s32 MBMusJingleStatGet(int streamNo)
{
    if (streamNo < 0) {
        return MSM_MUS_DONE;
    }
    return HuAudSStreamStatGet(streamNo) ? MSM_STREAM_PLAY : MSM_MUS_DONE;
}

void MBAudFXStop(int seNo) { HuAudFXStop(seNo); }

/* ---- status (MP5 status.c on MP4's ui.c) -------------------------------------------------------------- */

static const float mb5StatusOn[GW_PLAYER_MAX][2] = {
    { 114, 84 }, { HU_DISP_WIDTH - 114, 84 }, { 114, HU_DISP_HEIGHT - 84 }, { HU_DISP_WIDTH - 114, HU_DISP_HEIGHT - 84 },
};
static const float mb5StatusHideOfs[GW_PLAYER_MAX] = { -230, 230, -230, 230 }; /* MP4's off-screen offsets */

void MBStatusPosOnGet(int statusNo, HuVecF *pos)
{
    pos->x = mb5StatusOn[statusNo & 3][0];
    pos->y = mb5StatusOn[statusNo & 3][1];
    pos->z = 0;
}

void MBStatusPosOffGet(int statusNo, HuVecF *pos)
{
    MBStatusPosOnGet(statusNo, pos);
    pos->x += mb5StatusHideOfs[statusNo & 3];
}

void MBStatusPosGet(int playerNo, HuVecF *pos)
{
    BoardStatusPosGet(playerNo, pos);
    pos->z = 0;
}

void MBStatusDispFocusSet(int playerNo, BOOL dispF) { BoardStatusShowSet(playerNo, dispF); }
BOOL MBStatusDispGet(int playerNo) { return BoardStatusVisibleGet(playerNo) ? TRUE : FALSE; }
void MBStatusLayoutSet(int statusNo, int layoutNo) { (void)statusNo; (void)layoutNo; }
BOOL MBStatusMoveCheck(int playerNo) { return BoardStatusStopCheck(playerNo); }

void MBStatusDispForceSet(int playerNo, BOOL dispF)
{
    HuVecF pos;

    BoardStatusShowSet(playerNo, dispF);
    if (dispF) {
        MBStatusPosOnGet(playerNo, &pos);
    } else {
        MBStatusPosOffGet(playerNo, &pos);
    }
    BoardStatusPosSet(playerNo, &pos);
}

void MBStatusDispForceSetAll(BOOL dispF)
{
    int i;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        MBStatusDispForceSet(i, dispF);
    }
}

void MBStatusMoveSet(int playerNo, HuVecF *posBegin, HuVecF *posEnd, int type, int time)
{
    (void)type; /* MP5 easing curve / time: MP4's status moves at its own speed */
    (void)time;
    if (posBegin) {
        BoardStatusPosSet(playerNo, posBegin);
    }
    BoardStatusTargetPosSet(playerNo, posEnd);
}

BOOL MBStatusOffCheckAll(void)
{
    int i;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        if (!BoardStatusStopCheck(i)) {
            return FALSE;
        }
    }
    return TRUE;
}

void MBSpriteCreate(int dataNum, int prio, ANIMDATA **animP, HUSPRID *sprIdP)
{
    s32 num = Mb5DataNum(dataNum);
    ANIMDATA *anim = NULL;
    HUSPRID sprId = -1;

    if (num >= 0) {
        anim = HuSprAnimReadFile(num);
        if (anim) {
            sprId = HuSprCreate(anim, prio, 0);
        }
    }
    if (animP) {
        *animP = anim;
    }
    if (sprIdP) {
        *sprIdP = sprId;
    }
}

/* ---- windows (MP5 window.c: a stack of windows; MP4's board window is one at a time) ------------------- */

/* MP5 insert message: MP4 name (character number < 0x10000), a text pointer, or an MP5 message number */
#define MB5_INSERT_MAX 8
static char mb5InsertBuf[MB5_INSERT_MAX][128];
static s32 mb5InsertNo;
static s32 mb5WinFrame;
static BOOL mb5WinOn;

char *Mb5MesText(u32 mess); /* mp5engine.c Mb5MesGet */

static u32 Mb5InsertMes(u32 insertMes)
{
    char *dst;
    char *src;

    if (insertMes < 0x10000 || (insertMes & 0x80000000)) {
        return insertMes;
    }
    dst = mb5InsertBuf[mb5InsertNo];
    mb5InsertNo = (mb5InsertNo + 1) % MB5_INSERT_MAX;
    src = Mb5MesText(insertMes);
    {
        s32 n = 0;
        while (src[n] && n < (s32)sizeof(mb5InsertBuf[0]) - 1) {
            dst[n] = src[n];
            n++;
        }
        dst[n] = 0;
    }
    return PPC_MES_PTR(dst);
}

void Mb5WinOpened(void)
{
    mb5WinOn = TRUE;
    mb5WinFrame = GlobalCounter;
}

BOOL MBTopWinDoneCheck(void)
{
    if (!mb5WinOn) {
        return TRUE;
    }
    if (BoardWinIDGet() >= 0 || (s32)(GlobalCounter - mb5WinFrame) < 3) {
        return FALSE;
    }
    mb5WinOn = FALSE;
    return TRUE;
}

BOOL MBWinDoneCheck(s16 winNo) { (void)winNo; return MBTopWinDoneCheck(); }
void MBWinKill(s16 winNo) { (void)winNo; BoardWinKill(); mb5WinOn = FALSE; }
void MBWinPause(s16 winNo) { (void)winNo; BoardWinPause(); }
void MBTopWinPause(void) { BoardWinPause(); }
void MBTopWinAttrReset(u32 attr) { BoardWinAttrReset(attr); }
void MBTopWinChoiceDisable(int choiceNo) { BoardWinChoiceDisable(choiceNo); }
void MBTopWinComKeyHookSet(MBWINCOMKEYHOOK comKeyHook) { BoardWinComKeyFuncSet(comKeyHook); }
void MBTopWinInsertMesSet(u32 insertMes, int insertMesNo) { BoardWinInsertMesSet(Mb5InsertMes(insertMes), insertMesNo); }

void MBTopWinPlayerDisable(int playerNo)
{
    s16 id = BoardWinIDGet();
    (void)playerNo; /* MP4's board window takes only the current player's pad (BoardWinPlayerSet) */
    (void)id;
}

void MBWinMesSpeedSet(s16 winNo, int speed) { (void)winNo; BoardWinSpeedSet(speed); }

void MBWinPosSet(s16 winNo, s16 posX, s16 posY)
{
    s16 id = BoardWinIDGet();

    (void)winNo;
    if (id >= 0) {
        HuWinPosSet(id, posX, posY);
    }
}

void MBTopWinPosSet(s16 posX, s16 posY) { MBWinPosSet(0, posX, posY); }

void MBTopWinPosGet(HuVec2f *pos)
{
    s16 id = BoardWinIDGet();

    if (id >= 0) {
        pos->x = winData[id].pos_x;
        pos->y = winData[id].pos_y;
    }
}

int MBWinCreate(int type, u32 mess, int speakerNo);

int MBWinCreateHelp(u32 mess)
{
    int winNo = MBWinCreate(MBWIN_TYPE_HELP, mess, HUWIN_SPEAKER_NONE);

    BoardWinPause();
    return winNo;
}

/* MP5 com.c: the CPU's answer in a two-way choice */
void MBComChoiceSetLeft(void) { BoardWinComKeyFuncSet(BoardComKeySetLeft); }
void MBComChoiceSetRight(void) { BoardWinComKeyFuncSet(BoardComKeySetRight); }

/* ---- guides (rest of MP5 guide.c) --------------------------------------------------------------------- */

MBMODELID MBGuideCreateFlag(int guideNo, const HuVecF *pos, BOOL screenF, BOOL effInF, BOOL effOutF, BOOL modelOffF);

/* MP5: party mode is hosted by Chorl (Toad... MP5's "Chorl" = the party host), story by Nerl */
int MBGuideNoGet(void) { return GWPartyFGet() ? MB_GUIDE_CHORL : MB_GUIDE_NERL; }
int MBGuideSpeakerNoGet(void) { return GWPartyFGet() ? HUWIN_SPEAKER_CHORL : HUWIN_SPEAKER_NERL; }

MBMODELID MBGuideCreateIn(const HuVecF *pos, BOOL screenF, BOOL effInF, BOOL modelOffF)
{
    return MBGuideCreateFlag(MBGuideNoGet(), pos, screenF, effInF, FALSE, modelOffF);
}

MBMODELID MBGuideCreateDirect(void) { return MBGuideCreateIn(NULL, FALSE, FALSE, FALSE); }

MBMODELID MBGuideCreate(int guideNo, const HuVecF *pos, const HuVecF *rot, u32 attr)
{
    MBMODELID mdlId = MBGuideCreateFlag(guideNo, pos, (attr & MB_GUIDE_ATTR_SCREEN) ? TRUE : FALSE,
        (attr & MB_GUIDE_ATTR_EFFIN) ? TRUE : FALSE, FALSE, (attr & MB_GUIDE_ATTR_MODELOFF) ? TRUE : FALSE);

    if (mdlId >= 0 && rot) {
        BoardModelRotSetV(mdlId, (Vec *)rot);
    }
    return mdlId;
}

static MBMODELID mb5GuideScreenMdl = MB_MODEL_NONE;

void Mb5GuideScreenMdlSet(MBMODELID mdlId) { mb5GuideScreenMdl = mdlId; }

void MBGuideScreenPosSet(HuVecF *pos)
{
    Vec posModel;

    if (mb5GuideScreenMdl < 0) {
        return;
    }
    posModel = *(Vec *)pos;
    Hu3D2Dto3D(&posModel, 1, &posModel);
    BoardModelPosSetV(mb5GuideScreenMdl, &posModel);
}

/* ---- the MP5 capsule machine's item flight (capmachine.c) --------------------------------------------- */

/* ---- minigame calls (MP5 mgcall.c) -------------------------------------------------------------------- */

/* MP5 mgcall.c MBMgCallVs/Kupa/Donkey/KettouExec: the board leaves for the minigame and never comes back here (MP5
   sleeps forever; MP4 kills the board). main.dol battle.c Mp5MgLaunch runs it like MP7's Duel / DK / Bowser Spaces
   (flag 1,4), the Minigames setting picks the game (MP4 / MP7 / MP3 rows of the MP7 kind: VS = 4P, DK = everyone
   DK games, Bowser = everyone Bowser games, duel = duel games). Back on the board, Mb5MgReturn (boardMgReturnHook)
   gives each player MP5's mgCoinBonus and runs MP5's *MgEndExec scene (MP5 main.c), then the turn ends. */
static void Mb5MgGo(s32 kind, s32 type, const char *what)
{
    s32 player = GWSystem.player_curr;
    s32 rival = -1;
    s32 idx;
    s32 i;

    if (kind == 4) {
        for (i = 0; i < 4; i++) {
            if (GWPlayerCfg[i].group == 0) {
                player = i;
            } else if (GWPlayerCfg[i].group == 1) {
                rival = i;
            }
        }
    }
    idx = Mp5MgRow(type);
    if (idx < 0 || (kind == 4 && rival < 0)) {
        OSReport("mp5engine: no %s minigame on the disc, scene goes on without one\n", what);
        return;
    }
    Mp5MgLaunch(kind, player, rival, idx);
    while (1) {
        HuPrcVSleep();
    }
}

static s32 Mb5MgReturn(s32 player)
{
    s16 result[4];
    s32 kind = Mp5MgTake(player, result);
    s32 i;

    if (kind == 0) {
        return 0;
    }
    _ClearFlag(FLAG_ID_MAKE(1, 28));
    BoardStatusItemSet(1);
    for (i = 0; i < 4; i++) {
        GWMgCoinBonusSet(i, result[i]);
    }
    switch (kind) {
        case 1: MBVsMgEndExec(player); break;
        case 2: MBDonkeyMgEndExec(player); break;
        case 3: MBKupaMgEndExec(player); break;
        case 4: MBKettouMgEndExec(player); break;
    }
    return 1;
}

void Mb5MgReturnHookSet(BOOL onF)
{
    boardMgReturnHook = onF ? Mb5MgReturn : NULL;
}

void MBMgCallExec(void) { OSReport("mp5engine: MP5 round minigame call: MP4 plays its own after the turn\n"); }
void MBMgCallVsExec(void) { Mb5MgGo(1, 0, "VS"); }
void MBMgCallKupaExec(void) { Mb5MgGo(3, 12, "Bowser"); }
void MBMgCallDonkeyExec(void) { Mb5MgGo(2, 10, "DK"); }
void MBMgCallKettouExec(void) { Mb5MgGo(4, 9, "duel"); }
void MBMgCallDispSet(BOOL killF) { (void)killF; }

/* MP5 port: shared helpers the boards asked for */
void MBGuideMdlPosSet(MBMODELID modelId, float posX, float posY, float posZ)
{
    MBModelPosSet(modelId, posX, posY, posZ);
}

/* MP4's main.dol has no PSMTXTransApply (MP5 SDK has it): dst = translate(x,y,z) * src */
void PSMTXTransApply(const Mtx src, Mtx dst, f32 xT, f32 yT, f32 zT)
{
    int i;
    for (i = 0; i < 3; i++) {
        dst[i][0] = src[i][0];
        dst[i][1] = src[i][1];
        dst[i][2] = src[i][2];
    }
    dst[0][3] = src[0][3] + xT;
    dst[1][3] = src[1][3] + yT;
    dst[2][3] = src[2][3] + zT;
}

BOOL MBAngleMoveTo(float *dest, float angle, float speed)
{
    float wrapAngle = fmod(angle - (*dest), 360);

    if (fabs(wrapAngle) < 1.0) {
        *dest = angle;
        return TRUE;
    }
    if (wrapAngle < 0.0f) {
        wrapAngle += 360.0f;
    }
    if (wrapAngle > 180.0f) {
        wrapAngle -= 360.0f;
    }
    *dest = fmod(*dest + (speed * wrapAngle), 360.0);
    if (*dest < 0.0f) {
        *dest += 360.0f;
    }
    return FALSE;
}

s32 BoardModelMotionShapeSpeedSet(s16 model, float speed); /* model.c (not in model.h) */
BOOL MBMotionShapeSpeedSet(MBMODELID modelId, float speed) { return BoardModelMotionShapeSpeedSet(modelId, speed) == 0; }
void MBCameraPosTargetGet(HuVecF *target) { BoardCameraTargetGet(target); }
void MBCameraPosTargetSetV(HuVecF *target) { BoardCameraTargetSet(target->x, target->y, target->z); }

/* ---- MP5 player.c MBPlayerPosFix*, word for word: whoever is not fixed stands on its own space, on a corner when
   it shares it (MP5 arrival orderNo = MP4 player order); MBMasuCornerRotPosGet is in mp5eng_future.c ------------ */
typedef struct {
    s8 playerNo;
    s8 mode;
    s8 time;
    s8 maxTime;
    s16 masuId;
    s16 cornerNo;
    float rotYStart;
    HuVecF from;
    HuVecF to;
} Mb5PosFixWork;

static Mb5PosFixWork mb5PosFix[4];
static OMOBJ *mb5PosFixObj[4];
static s8 mb5MasuCorner[4];
static BOOL mb5PosFixAnimF;

static void Mb5PosFixUpdate(OMOBJ *obj)
{
    Mb5PosFixWork *work = &mb5PosFix[obj->work[0]];
    int playerNo = work->playerNo;
    HuVecF pos;
    float weight;

    if (MBKillCheck()) {
        mb5PosFixObj[playerNo] = NULL;
        MBDelObj(obj);
        return;
    }
    if (work->mode == 0) {
        if (work->time > work->maxTime) {
            work->mode = 1;
            work->time = 0;
            work->maxTime = 8;
            MBPlayerPosSetV(playerNo, &work->to);
            MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP);
        } else {
            weight = (float)(work->time++) / work->maxTime;
            pos.x = work->from.x + (weight * (work->to.x - work->from.x));
            pos.y = work->from.y + (weight * (work->to.y - work->from.y));
            pos.z = work->from.z + (weight * (work->to.z - work->from.z));
            MBPlayerPosSetV(playerNo, &pos);
        }
    } else {
        if (work->time > work->maxTime) {
            MBPlayerRotYSet(playerNo, 0);
            mb5PosFixObj[playerNo] = NULL;
            MBDelObj(obj);
            return;
        }
        weight = (float)(work->time++) / work->maxTime;
        MBPlayerRotYSet(playerNo, MBAngleLerpSin(work->rotYStart, 0, weight));
    }
}

static void Mb5PosFixInit(int playerNo, int masuId, int cornerNo, HuVecF *to)
{
    Mb5PosFixWork *work = &mb5PosFix[playerNo];
    float rotY;

    if (mb5PosFixObj[playerNo] == NULL) {
        mb5PosFixObj[playerNo] = MBAddObj(256, 0, 0, Mb5PosFixUpdate);
        mb5PosFixObj[playerNo]->work[0] = playerNo;
    }
    work->playerNo = playerNo;
    work->mode = 0;
    work->time = 0;
    work->maxTime = 12;
    work->masuId = masuId;
    work->cornerNo = cornerNo;
    MBPlayerPosGet(playerNo, &work->from);
    work->to = *to;
    MBPlayerMotionNoSet(playerNo, MB_PLAYER_MOT_RUN, HU3D_MOTATTR_LOOP);
    rotY = 90 - HuAtan(to->z - work->from.z, to->x - work->from.x);
    MBPlayerRotYSet(playerNo, rotY);
    work->rotYStart = rotY;
}

s8 MBPlayerMasuCornerGet(int playerNo) { return mb5MasuCorner[playerNo]; }
void MBPlayerMasuCornerSet(int playerNo, s8 cornerNo) { mb5MasuCorner[playerNo] = cornerNo; }

void MBPlayerPosFix(int *masuIdFix, BOOL snapF)
{
    int i, j;
    int cornerNo;
    int masuId;
    HuVecF pos;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        if (masuIdFix[i] >= 0) {
            MBPlayerMasuCornerSet(i, 0);
            continue;
        }
        masuId = GWPlayer[i].space_curr;
        cornerNo = 0;
        for (j = 0; j < GW_PLAYER_MAX; j++) {
            if (i != j && masuId == masuIdFix[j]) {
                cornerNo++;
            }
        }
        for (j = 0; j < GW_PLAYER_MAX; j++) {
            if (i != j && masuIdFix[j] < 0 && masuId == GWPlayer[j].space_curr && i > j) {
                cornerNo++;
            }
        }
        if (cornerNo == 0) {
            MBMasuPosGet(MASU_LAYER_DEFAULT, masuId, &pos);
        } else {
            MBMasuCornerRotPosGet(masuId, cornerNo - 1, &pos);
        }
        if (snapF) {
            MBPlayerPosSetV(i, &pos);
        } else if (cornerNo != MBPlayerMasuCornerGet(i)) {
            Mb5PosFixInit(i, masuId, cornerNo, &pos);
        }
        MBPlayerMasuCornerSet(i, cornerNo);
    }
}

void MBPlayerPosFixWarp(int playerNo, int masuId, BOOL snapF)
{
    int i, j;
    int cornerNo;
    HuVecF pos;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        if (masuId != GWPlayer[i].space_curr || i == playerNo) {
            continue;
        }
        cornerNo = 1;
        for (j = 0; j < GW_PLAYER_MAX; j++) {
            if (i != j && masuId == GWPlayer[j].space_curr && i > j) {
                cornerNo++;
            }
        }
        MBMasuCornerRotPosGet(masuId, cornerNo - 1, &pos);
        if (snapF) {
            MBPlayerPosSetV(i, &pos);
        } else if (cornerNo != MBPlayerMasuCornerGet(i)) {
            Mb5PosFixInit(i, masuId, cornerNo, &pos);
        }
        MBPlayerMasuCornerSet(i, cornerNo);
    }
    MBPlayerMasuCornerSet(playerNo, 0);
}

void MBPlayerPosFixPlayer(int playerNo, int masuId, BOOL snapF)
{
    int masuIdFix[GW_PLAYER_MAX];
    int i;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        masuIdFix[i] = -1;
    }
    masuIdFix[playerNo] = masuId;
    MBPlayerPosFix(masuIdFix, snapF);
}

BOOL MBPlayerPosFixCheck(void)
{
    int i;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        if (mb5PosFixObj[i]) {
            return FALSE;
        }
    }
    return TRUE;
}

void MBPlayerPosFixEvent(int playerNo, int masuId, BOOL snapF) { MBPlayerPosFixPlayer(playerNo, masuId, snapF); }

void MBPlayerPosFixSet(int playerNo, int masuId)
{
    int i;
    int cornerNo;
    HuVecF pos;

    (void)playerNo;
    if (!mb5PosFixAnimF) {
        return;
    }
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        if (mb5PosFixObj[i] || masuId != GWPlayer[i].space_curr) {
            continue;
        }
        cornerNo = MBPlayerMasuCornerGet(i);
        if (cornerNo == 0) {
            MBMasuPosGet(MASU_LAYER_DEFAULT, masuId, &pos);
        } else {
            MBMasuCornerRotPosGet(masuId, cornerNo - 1, &pos);
        }
        MBPlayerPosSetV(i, &pos);
    }
}

void MBPlayerPosFixFlagSet(BOOL fixF) { mb5PosFixAnimF = fixF; }
void MBPlayerPosFixCurr(int masuId, BOOL snapF) { MBPlayerPosFixPlayer(GWSystem.player_curr, masuId, snapF); }

float MBAngleLerpSin(float a, float b, float t) { return MBAngleLerp(a, b, HuSin(t * 90.0f)); }
float MBAngleLerpCos(float a, float b, float t) { return MBAngleLerp(a, b, 1 - HuCos(t * 90.0f)); }

/* ---- MP5 star.c MBMasuStarExec / MasuStarExec, word for word: passing the Star, the board's guide talks (MP5 shows
   no host model: the guide speaks in the window), 20 coins buy it, MP4's Star comes down and moves on ----------- */
static HUPROCESS *starMasuProc;
static const u32 starBaseMesTbl[1] = { MESS_BOARD_STAR_CHORL_1 };

static void StarGetMain(int playerNo)
{
    int starNo = MBStarNoRandGet();

    MBStarGetExec(playerNo, NULL);
    MBStarMapViewExec(playerNo, starNo);
}

static void MasuStarExec(void)
{
    int guideNo = 0; /* MP5: MBGuideNoGet() indexes a one-row table */
    u32 messBase = starBaseMesTbl[guideNo];
    int playerNo = GWSystem.player_curr;
    int price; /* 20, or more under Bowser Mode's Star Tax */

    MBAudFXPlay(MSM_SE_BOARD_94);
    MBPlayerMotIdleSet(playerNo);
    MBPlayerRotateStart(playerNo, 0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBCameraViewNoSet(GWSystem.player_curr, MB_CAMERA_VIEW_ZOOMOUT);
    MBCameraMotionWait();
    price = BowserModeStarTaxShow();
    if (MBPlayerStarGet(playerNo) >= 999) {
        MBAudFXPlay(MSM_SE_GUIDE_51);
        MBWinCreate(MBWIN_TYPE_TALKEVENT, messBase + 5, MBGuideSpeakerNoGet());
        MBTopWinWait();
        MBTopWinKill();
    } else {
        if (MBPlayerCoinGet(playerNo) < price) {
            MBAudFXPlay(MSM_SE_GUIDE_51);
            MBWinCreate(MBWIN_TYPE_TALKEVENT, messBase + 2, MBGuideSpeakerNoGet());
            MBTopWinWait();
            MBTopWinKill();
        } else {
            MBStatusDispSetAll(FALSE);
            while (!MBStatusOffCheckAll()) {
                HuPrcVSleep();
            }
            MBAudFXPlay(MSM_SE_GUIDE_49);
            MBWinCreate(MBWIN_TYPE_TALKEVENT, messBase + 0, MBGuideSpeakerNoGet());
            MBTopWinInsertMesSet(MBPlayerNameMesGet(playerNo), 0);
            MBTopWinWait();
            MBTopWinKill();
            MBStatusDispFocusSet(playerNo, TRUE);
            while (!MBStatusMoveCheck(playerNo)) {
                HuPrcVSleep();
            }
            MBWinCreateChoice(MBWIN_TYPE_TALKCHOICE, messBase + 1, MBGuideSpeakerNoGet(), 0);
            MBTopWinAttrSet(HUWIN_ATTR_NOCANCEL);
            if (GWPlayer[playerNo].com) {
                if (MBPlayerCoinGet(playerNo) >= price) {
                    MBComChoiceSetUp();
                } else {
                    MBComChoiceSetDown();
                }
            }
            MBTopWinWait();
            switch (MBWinLastChoiceGet()) {
                case 0:
                    if (MBPlayerCoinGet(playerNo) < price) {
                        MBWinCreate(MBWIN_TYPE_TALKEVENT, messBase + 2, MBGuideSpeakerNoGet());
                        MBTopWinWait();
                        MBStatusDispFocusSet(playerNo, FALSE);
                        while (!MBStatusMoveCheck(playerNo)) {
                            HuPrcVSleep();
                        }
                        MBStatusDispSetAll(TRUE);
                    } else {
                        goto starBuy;
                    }
                    break;

                case 1:
                    MBAudFXPlay(MSM_SE_GUIDE_50);
                    MBWinCreate(MBWIN_TYPE_TALKEVENT, messBase + 4, MBGuideSpeakerNoGet());
                    MBTopWinWait();
                    MBStatusDispFocusSet(playerNo, FALSE);
                    while (!MBStatusMoveCheck(playerNo)) {
                        HuPrcVSleep();
                    }
                    MBStatusDispSetAll(TRUE);
                    break;

                default:
                starBuy:
                    MBWinCreate(MBWIN_TYPE_TALKEVENT, messBase + 3, MBGuideSpeakerNoGet());
                    MBTopWinWait();
                    MBTopWinKill();
                    MBCoinAddExec(playerNo, -price);
                    BowserModeStarBought();
                    Mb5SetFlag(FLAG_BOARD_STARMUS_RESET);
                    HuPrcSleep(30);
                    MBMusFadeOut(MB_MUS_CHAN_BG, 1000);
                    StarGetMain(playerNo);
                    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 21);
                    WipeWait();
                    MBMusMainPlay();
                    MBTopWinKill();
                    break;
            }
        }
    }
    Mb5ClearFlag(FLAG_BOARD_STARMUS_RESET);
    MBCameraViewNoSet(GWSystem.player_curr, MB_CAMERA_VIEW_WALK);
    MBCameraFocusPlayerSet(GWSystem.player_curr);
    MBCameraMotionWait();
    HuPrcEnd();
}

static void MasuStarKill(void)
{
    starMasuProc = NULL;
}

void MBMasuStarExec(int playerNo, int masuId)
{
    (void)masuId;
    MBWalkNumDispSet(playerNo, FALSE);
    starMasuProc = MBPrcCreate(MasuStarExec, 8195, 14336);
    MBPrcDestructorSet(starMasuProc, MasuStarKill);
    while (starMasuProc != NULL) {
        HuPrcVSleep();
    }
    MBWalkNumDispSet(playerNo, TRUE);
}

/* ---- asked for by mp5b_capmachine.c ------------------------------------------------------------------------- */
s32 BoardModelMotionShapeEndCheck(s16 model); /* model.c (not in model.h) */

BOOL MBCameraCullCheck(HuVecF *pos, float radius) { return BoardCameraCullCheck((Vec *)pos, radius) ? TRUE : FALSE; }

/* MP5: the camera takes in every player (MB_CAMERA_VIEW_FOCUSALL); MP4 has no such view: the widest walk view on
   the turn player */
void MBCameraFocusPlayerAddAll(void)
{
    MBCameraViewNoSet(GWSystem.player_curr, MB_CAMERA_VIEW_WALK);
}

BOOL MBMotionShapeTimeSet(MBMODELID modelId, float time)
{
    s16 id = BoardModelIDGet(modelId);

    if (id < 0) {
        return FALSE;
    }
    Hu3DData[id].motShapeWork.time = time;
    return TRUE;
}

BOOL MBMotionShapeEndCheck(MBMODELID modelId) { return BoardModelMotionShapeEndCheck(modelId) ? TRUE : FALSE; }

static BOOL mb5BlackoutF;
void MBPlayerBlackoutSet(BOOL value) { mb5BlackoutF = value; }
BOOL MBPlayerBlackoutGet(void) { return mb5BlackoutF; }

/* MP5 sorts the arrival order of players sharing a space; here the order is the player number: nothing to sort */
void MBPlayerPosFixOrderSet(void) { }
void MBPlayerStoryLoseExec(void) { } /* Story Mode only */
void MBStatusCapsuleFocusSet(int statusNo, int index) { (void)statusNo; (void)index; } /* MP4's status has no capsule row */
s16 MBTutorialSprDispOn(unsigned int dataNum) { (void)dataNum; return -1; } /* tutorial only */
void MBTutorialSprDispOff(s16 sprId) { (void)sprId; }
void MBWinPosGet(s16 winNo, HuVec2f *pos) { (void)winNo; MBTopWinPosGet(pos); } /* MP4 has one board window */
