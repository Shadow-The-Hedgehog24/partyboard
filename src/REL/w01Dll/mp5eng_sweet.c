/* Mario Party 5's board engine calls (MB*) that Sweet Dream (mp5sweet.c) needs and the shared mp5engine.c did not
 * have yet (Sweet Dream thread 12-21). Each one does what the MP5 decomp's src/game/board/<file>.c does (named per
 * function), on the MP4 board engine. The shared MP5 thread moves them into mp5engine.c; until then they live here so
 * the board threads' patches stay apart. */
#define MB5_ENGINE
#include "mp5board/mb5.h"
#include "mp5board/datanum/board.h"
#include "mp5board/datanum/capsule.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/audio.h"
#include "game/board/basic_space.h"
#include "game/board/com_path.h"
#include "game/board/item.h"
#include "game/board/item2.h"
#include "game/board/item5.h"
#include "game/board/star.h"
#include "game/board/ui.h"
#include "game/board/window.h"
#include "game/frand.h"
#include "game/init.h"
#include "game/object.h"
#include "dolphin/os.h"
#include "string.h"
#include "math.h"
#include "stdlib.h"

SHARED_SYM extern u32 GlobalCounter;
s32 BoardModelMotionShapeSpeedSet(s16 model, float speed); /* model.c (not in model.h) */
/* mp5engine.c: an MP5 message in MP4 words (2 rotating buffers) */
char *Mb5MesGet(u32 mess);

/* ---- main.c ------------------------------------------------------------------------------------------------- */

/* ---- hsfman.c: Hu3DAmbColorSet (MP5 multiplies every model's ambient by one global colour; MP4 has only the per
   model one, so each model's own value is kept and multiplied, and given back when the colour is white again) ---- */

static float mb5AmbBase[HU3D_MODEL_MAX][3];
static u8 mb5AmbSaved[HU3D_MODEL_MAX];

void Mb5Hu3DAmbColorSet(float r, float g, float b);
void Mb5Hu3DAmbColorSet(float r, float g, float b)
{
    HU3DMODEL *modelP = Hu3DData;
    BOOL whiteF = (r == 1.0f && g == 1.0f && b == 1.0f);
    s32 i;

    for (i = 0; i < HU3D_MODEL_MAX; i++, modelP++) {
        if (modelP->hsf == NULL || (modelP->attr & HU3D_ATTR_HOOKFUNC)) {
            mb5AmbSaved[i] = FALSE;
            continue;
        }
        if (!mb5AmbSaved[i]) {
            mb5AmbBase[i][0] = modelP->ambR;
            mb5AmbBase[i][1] = modelP->ambG;
            mb5AmbBase[i][2] = modelP->ambB;
            mb5AmbSaved[i] = TRUE;
        }
        modelP->ambR = mb5AmbBase[i][0] * r;
        modelP->ambG = mb5AmbBase[i][1] * g;
        modelP->ambB = mb5AmbBase[i][2] * b;
        if (whiteF) {
            mb5AmbSaved[i] = FALSE;
        }
    }
}

/* ---- branch.c --------------------------------------------------------------------------------------------------- */

/* MBBranchFlagReset is in mp5engine.c (it needs the engine's branch flag and relink) */

/* ---- masu.c ----------------------------------------------------------------------------------------------------- */

/* ---- model.c ---------------------------------------------------------------------------------------------------- */


/* ---- camera.c --------------------------------------------------------------------------------------------------- */


/* MP5 camera.c MBCameraPosViewSet: a straight move (rot, zoom, fov < 0 = keep) to pos (NULL = where it looks now)
   plus the camera offset, in maxTime frames */

/* ---- effect.c: MBEffCreate (MP5's board particle model: a hook model drawing up to maxCnt textured quads, moved by
   the board's own hook every frame), word for word on MP4's Hu3D ------------------------------------------------- */

static void Mb5EffectDraw(HU3DMODEL *modelP, Mtx mtx);

static Vec mb5EffBasePos[] = {
    { -0.5f, 0.5f, 0.0f },
    { 0.5f, 0.5f, 0.0f },
    { 0.5f, -0.5f, 0.0f },
    { -0.5f, -0.5f, 0.0f },
};

static void Mb5EffAnimStep(MBEFFECT *effP, MBEFFECTDATA *effData, ANIMBANK *animBank, ANIMFRAME **animFrameP)
{
    effData->animNo++;
    effData->animTime -= (*animFrameP)->time;
    *animFrameP = &animBank->frame[effData->animNo];
    if (effData->animNo >= animBank->timeNum || (*animFrameP)->time == -1) {
        if (!(effP->attr & MB_EFFECT_ATTR_LOOP)) {
            effData->dispF = FALSE;
            effData->pauseF = TRUE;
        }
        effData->animNo = 0;
    }
}

static void Mb5EffectDraw(HU3DMODEL *modelP, Mtx mtx)
{
    MBEFFECTDATA *effData;
    HuVecF *vertex;
    MBEFFECT *effP;
    ANIMLAYER *animLayer;
    HuVec2f *st;
    ANIMFRAME *animFrame;
    ANIMBMP *animBmp;
    ANIMBANK *animBank;
    ANIMDATA *anim;
    int j, i;
    s16 bmpFmt;
    ANIMPAT *animPat;
    Mtx mtxInv;
    Mtx mtxPos;
    Mtx mtxRotZ;
    Vec scaleVtx[4];
    Vec finalVtx[4];
    Vec initVtx[4];
    ROMtx basePosMtx;
    MBEFFHOOK hook;
    float scale;

    effP = modelP->hookData;
    anim = effP->anim;
    if (HmfInverseMtxF3X3(mtx, mtxInv) == FALSE) {
        PSMTXIdentity(mtxInv);
    }
    PSMTXReorder(mtxInv, basePosMtx);
    if ((Hu3DPauseF == FALSE || (modelP->attr & HU3D_ATTR_NOPAUSE))) {
        if (effP->hook && effP->prevCounter != GlobalCounter) {
            hook = effP->hook;
            hook(modelP, effP, mtx);
        }
    } else if (effP->prevCounter == (u32)-1) {
        return;
    }
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSETARRAY(GX_VA_POS, effP->vertex, effP->num * 4 * sizeof(HuVecF), sizeof(HuVecF), true);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSETARRAY(GX_VA_CLR0, &effP->data->color, effP->num * sizeof(MBEFFECTDATA), sizeof(MBEFFECTDATA), true);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSETARRAY(GX_VA_TEX0, effP->st, effP->num * 4 * 8, 8, true);
    GXSetCullMode(GX_CULL_NONE);
    GXLoadPosMtxImm(mtx, 0);
    if (shadowModelDrawF != 0) {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ONE, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetZMode(0, GX_LEQUAL, 0);
    } else {
        bmpFmt = (effP->anim->bmp->dataFmt & 0xF);
        if (bmpFmt == ANIM_BMP_I8 || bmpFmt == ANIM_BMP_I4) {
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_ZERO);
        } else {
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
        }
        if (modelP->attr & HU3D_ATTR_ZWRITE_OFF) {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
    }
    switch (effP->blendMode) {
        case MB_EFFECT_BLEND_NORMAL:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
            break;
        case MB_EFFECT_BLEND_ADDCOL:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
            break;
        case MB_EFFECT_BLEND_INVCOL:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVDSTCLR, GX_LO_NOOP);
            break;
    }
    effData = effP->data;
    vertex = effP->vertex;
    st = effP->st;
    PSMTXROMultVecArray(basePosMtx, &mb5EffBasePos[0], initVtx, 4);
    for (i = 0; i < effP->num; i++, effData++) {
        if (effData->scale && (effData->cameraBit & Hu3DCameraBit) && effData->dispF) {
            if (effData->rot.x == 0.0f && effData->rot.y == 0.0f && effData->rot.z == 0.0f) {
                scale = effData->scale;
                for (j = 0; j < 4; j++, vertex++) {
                    Vec *b = (effP->attr & MB_EFFECT_ATTR_3D) ? &mb5EffBasePos[j] : &initVtx[j];
                    vertex->x = b->x * scale + effData->pos.x;
                    vertex->y = b->y * scale + effData->pos.y;
                    vertex->z = b->z * scale + effData->pos.z;
                }
            } else {
                VECScale(&mb5EffBasePos[0], &scaleVtx[0], effData->scale);
                VECScale(&mb5EffBasePos[1], &scaleVtx[1], effData->scale);
                VECScale(&mb5EffBasePos[2], &scaleVtx[2], effData->scale);
                VECScale(&mb5EffBasePos[3], &scaleVtx[3], effData->scale);
                if (!(effP->attr & MB_EFFECT_ATTR_3D)) {
                    MTXRotDeg(mtxRotZ, 'Z', effData->rot.z);
                    PSMTXConcat(mtxInv, mtxRotZ, mtxPos);
                } else {
                    mtxRot(mtxPos, effData->rot.x, effData->rot.y, effData->rot.z);
                }
                PSMTXMultVecArray(mtxPos, scaleVtx, finalVtx, 4);
                VECAdd(&finalVtx[0], &effData->pos, vertex++);
                VECAdd(&finalVtx[1], &effData->pos, vertex++);
                VECAdd(&finalVtx[2], &effData->pos, vertex++);
                VECAdd(&finalVtx[3], &effData->pos, vertex++);
            }
        } else {
            for (j = 0; j < 4; j++, vertex++) {
                vertex->x = vertex->y = vertex->z = 0.0f;
            }
        }
        animBank = &anim->bank[effData->animBank];
        animFrame = &animBank->frame[effData->animNo];
        animPat = &anim->pat[animFrame->pat];
        if ((effP->attr & MB_EFFECT_ATTR_UPAUSE) && !effData->pauseF) {
            if (Hu3DPauseF == FALSE || (modelP->attr & HU3D_ATTR_NOPAUSE)) {
                for (j = 0; j < (s32)effData->animSpeed * (s32)minimumVcount; j++) {
                    effData->animTime += 1.0f;
                    if (effData->animTime >= animFrame->time) {
                        Mb5EffAnimStep(effP, effData, animBank, &animFrame);
                    }
                }
                effData->animTime += effData->animSpeed * minimumVcount - j;
                if (effData->animTime >= animFrame->time) {
                    Mb5EffAnimStep(effP, effData, animBank, &animFrame);
                }
            }
        }
        animLayer = animPat->layer;
        animBmp = &anim->bmp[animLayer->bmpNo];
        for (j = 0; j < 4; j++, st++) {
            st->x = (float)(animLayer->startX + animLayer->vtx[j * 2]) / animBmp->sizeX;
            st->y = (float)(animLayer->startY + animLayer->vtx[j * 2 + 1]) / animBmp->sizeY;
        }
        DCFlushRangeNoSync(&effData->color, sizeof(GXColor));
    }
    HuSprTexLoad(effP->anim, 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    DCFlushRangeNoSync(effP->vertex, effP->num * sizeof(HuVecF) * 4);
    DCFlushRangeNoSync(effP->st, effP->num * sizeof(HuVec2f) * 4);
    GXCallDisplayList(effP->dl, effP->dlSize);
    totalPolyCnt += effP->num;
    if (shadowModelDrawF == FALSE) {
        if (!(effP->attr & MB_EFFECT_ATTR_STOPCNT) && Hu3DPauseF == FALSE) {
            effP->count++;
        }
        if (effP->prevCount != 0 && effP->prevCount <= effP->count) {
            if (effP->attr & MB_EFFECT_ATTR_LOOP) {
                effP->count = 0;
            } else {
                effP->count = effP->prevCount;
            }
        }
        effP->prevCounter = GlobalCounter;
    }
}

/* ---- player.c --------------------------------------------------------------------------------------------------- */

/* MP5 returns the MP5 name message; an MP4 window takes the MP4 character number as its name insert (guests too) */

/* MP5 MBPlayerPosFixWarp: whoever else stands on masuId steps aside to a corner (MP4 BoardPlayerMoveAwayStart; the
   moving player is not on masuId yet, so it stays in the middle like MP5) */

/* capsules = the items of whatever Items rule this party plays (MP4 items, orbs, capsules ...) */

/* MP5 MBPlayerWalkExec / MBPlayerWalkMain with a goal (run mode): a straight run in maxTime frames */
typedef struct {
    s16 playerNo;
    s16 time;
    s16 maxTime;
    Vec from;
    Vec to;
} Mb5WalkWork;

static Mb5WalkWork mb5Walk[4];
static OMOBJ *mb5WalkObj[4];

static void Mb5WalkUpdate(OMOBJ *obj)
{
    Mb5WalkWork *work = &mb5Walk[obj->work[0]];
    float weight;
    Vec pos;

    if (BoardIsKill()) {
        mb5WalkObj[work->playerNo] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    work->time++;
    weight = (float)work->time / work->maxTime;
    if (work->time >= work->maxTime) {
        BoardPlayerPosSetV(work->playerNo, &work->to);
        mb5WalkObj[work->playerNo] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    pos.x = work->from.x + weight * (work->to.x - work->from.x);
    pos.y = work->from.y + weight * (work->to.y - work->from.y);
    pos.z = work->from.z + weight * (work->to.z - work->from.z);
    BoardPlayerPosSetV(work->playerNo, &pos);
}

void MBPlayerMasuWalkSpeed(int playerNo, int masuId, s16 maxTime, BOOL waitF)
{
    Mb5WalkWork *work = &mb5Walk[playerNo];
    Vec dir;

    BoardPlayerPosGet(playerNo, &work->from);
    MBMasuPosGet(MASU_LAYER_DEFAULT, masuId, &work->to);
    work->playerNo = playerNo;
    work->time = 0;
    work->maxTime = (maxTime <= 0) ? 1 : maxTime;
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_RUN, 0, 4, HU3D_MOTATTR_LOOP);
    MBPlayerMotionSpeedSet(playerNo, 1.0f);
    VECSubtract(&work->to, &work->from, &dir);
    if (dir.x != 0 || dir.z != 0) {
        BoardPlayerRotYSet(playerNo, 90 - HuAtan(dir.z, dir.x));
    }
    if (mb5WalkObj[playerNo] == NULL) {
        mb5WalkObj[playerNo] = omAddObjEx(boardObjMan, 256, 0, 0, -1, Mb5WalkUpdate);
        mb5WalkObj[playerNo]->work[0] = playerNo;
    }
    if (!waitF) {
        return;
    }
    while (mb5WalkObj[playerNo] != NULL) {
        HuPrcVSleep();
    }
}

/* ---- coin.c ----------------------------------------------------------------------------------------------------- */

/* ---- star.c ----------------------------------------------------------------------------------------------------- */

/* MP5 MBStarGetProcExec with a start position (an event gives Stars, not the Star spot): MP4's own Star giving scene
   (the Star falls from pos, the jingle) for the first, the rest are added after it */
void MBStarGetProcExec(int playerNo, HuVecF *pos, int starNum, BOOL focusF)
{
    Vec from;

    (void)focusF;
    if (starNum <= 0) {
        return;
    }
    if (pos != NULL) {
        from = *(Vec *)pos;
    } else {
        BoardPlayerPosGet(playerNo, &from);
        from.y += 700;
    }
    BoardStarGive(playerNo, &from);
    if (starNum > 1) {
        MBPlayerStarAdd(playerNo, starNum - 1);
    }
    MBPlayerMotIdleSet(playerNo);
    HuPrcSleep(30);
}

/* ---- capsule.c / capmain.c -------------------------------------------------------------------------------------- */

/* the model of an item for BoardModelCreate (an MP4 data number, whatever the Items rule) */

/* MP5 capmain.c: three Miracle Capsules held give a Star (Items rule MP5 only) */

/* ---- guide.c ---------------------------------------------------------------------------------------------------- */

/* MBGuideKill is in mp5engine.c (it needs the guide MBGuideCreateFlag made) */

/* ---- audio.c ---------------------------------------------------------------------------------------------------- */

/* ---- window.c: inserts (MP5 messages, text pointers, MP4 name numbers) -------------------------------------------- */

static char mb5InsertBuf[4][256];

static u32 Mb5InsertGet(u32 insertMes, int insertMesNo)
{
    char *text;
    char *dst;
    int n;

    if (insertMes >= 0x80000000 || (insertMes >> 16) == 0) {
        return insertMes; /* a text (MESSNUM_PTR) or MP4 character name number (MBPlayerNameMesGet) */
    }
    text = Mb5MesGet(insertMes);
    dst = mb5InsertBuf[insertMesNo & 3]; /* own copy loop: main.dol has no strncpy symbol for RELs */
    for (n = 0; text != NULL && text[n] != 0 && n < (int)sizeof(mb5InsertBuf[0]) - 1; n++) {
        dst[n] = text[n];
    }
    dst[n] = 0;
    return PPC_MES_PTR(mb5InsertBuf[insertMesNo & 3]);
}

void MBWinInsertMesSet(s16 winNo, u32 insertMes, int insertMesNo)
{
    (void)winNo; /* MP4 has one board window */
    MBTopWinInsertMesSet(insertMes, insertMesNo);
}

/* ---- roulette.c: MP5's roulette (the Sweet Dream bell's coin / star / capsule wheel, and the player wheel), word for
   word; MP5 sprites from mp5rt.bin --------------------------------------------------------------------------------- */


static s8 rouletteAngleNo = -1;
static HUSPRGRPID rouletteSprGrpId = HUSPR_GRP_NONE;
static int rouletteSeNo = MSM_SENO_NONE;
static float rouletteDecel = 0.92f;

static s8 rouletteResultTbl[GW_PLAYER_MAX];
static s16 rouletteComDelay;
static s16 rouletteCounter;
static float rouletteMaxSpeed;
static s16 rouletteValueForce;
static float rouletteOffset;
static s16 rouletteValueForceF;
static u8 rouletteCapsuleF;
static OMOBJ *rouletteObj;

typedef struct RouletteWork_s {
    unsigned killF : 1;
    unsigned stopF : 1;
    unsigned mode : 4;
    u8 maxPlayer;
    s8 playerNo;
    s8 time;
    u8 hideTime;
    u8 angleNo;
    s16 maxCounter;
    s16 angle;
    s16 speed;
} ROULETTE_WORK;

static void RouletteObjMain(OMOBJ *obj);

static BOOL RouletteCreate(int playerNo, int maxPlayer, BOOL capsuleF)
{
    ROULETTE_WORK *work;
    int i;
    int num;

    if (capsuleF) {
        maxPlayer = 3;
        rouletteCapsuleF = TRUE;
    } else {
        rouletteCapsuleF = FALSE;
    }
    if (rouletteCapsuleF) {
        rouletteDecel = ((frand() & 0x7F) * (1.0f / 127.0f) * 0.05f) + 0.92f;
    } else {
        rouletteDecel = 0.92f;
    }
    maxPlayer = 3;
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        rouletteResultTbl[i] = -1;
    }
    if (!rouletteCapsuleF) {
        for (i = 0, num = 0; i < GW_PLAYER_MAX; i++) {
            if (maxPlayer != 3 || i != playerNo) {
                if (MBPlayerAliveCheck(i)) {
                    rouletteResultTbl[num++] = i;
                }
            }
        }
    } else {
        for (i = 0, num = 0; i < 3; i++) {
            rouletteResultTbl[num++] = i;
        }
    }
    maxPlayer = num;
    if (maxPlayer <= 1) {
        if (num == 0) {
            rouletteResultTbl[0] = playerNo;
        }
        rouletteAngleNo = 0;
        return FALSE;
    }
    rouletteObj = omAddObjEx(boardObjMan, 259, 0, 0, -1, RouletteObjMain);
    work = omObjGetWork(rouletteObj, ROULETTE_WORK);
    memset(work, 0, sizeof(ROULETTE_WORK)); /* MP5 port: MP4 object work is not cleared by omAddObjEx */
    work->killF = FALSE;
    work->stopF = FALSE;
    work->maxPlayer = maxPlayer;
    work->playerNo = playerNo;
    work->time = 0;
    work->hideTime = 0;
    work->angleNo = 0;
    work->angle = 0;
    rouletteMaxSpeed = 18;
    if (GWPlayer[work->playerNo].com) {
        work->maxCounter = 180;
    } else {
        work->maxCounter = 3600;
    }
    return TRUE;
}



static void RouletteObjKill(void);
static void RouletteObjInit(ROULETTE_WORK *work);
static void RouletteObjDispOn(ROULETTE_WORK *work);
static void RouletteObjWait(ROULETTE_WORK *work);
static void RouletteObjResultDisp(ROULETTE_WORK *work);
static void RouletteObjDispOff(ROULETTE_WORK *work);

static void RouletteObjMain(OMOBJ *obj)
{
    ROULETTE_WORK *work = omObjGetWork(obj, ROULETTE_WORK);

    if (work->killF || MBKillCheck()) {
        RouletteObjKill();
        rouletteObj = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (rouletteCounter < work->maxCounter) {
        rouletteCounter++;
    }
    switch (work->mode) {
        case 0:
            RouletteObjInit(work);
            break;
        case 1:
            RouletteObjDispOn(work);
            break;
        case 2:
            RouletteObjWait(work);
            break;
        case 3:
            RouletteObjResultDisp(work);
            break;
        case 4:
            RouletteObjDispOff(work);
            break;
    }
}

static void RouletteResultTblGet(int maxPlayer, int playerNo, s8 *result);
static s16 RouletteComDelayGet(int playerNo, int maxPlayer);

static int rouletteFileTbl[8] = { BOARD_ANM_rouletteBorder, BOARD_ANM_rouletteSeg3, BOARD_ANM_rouletteSeg3,
    BOARD_ANM_rouletteSeg3, BOARD_ANM_rouletteSeg2, BOARD_ANM_rouletteSeg2, BOARD_ANM_rouletteCursor,
    BOARD_ANM_rouletteCursorShadow };

static s8 roulettePrioTbl[8 + GW_PLAYER_MAX] = { 60, 80, 80, 80, 80, 80, 20, 30, 70, 70, 70, 70 };

static int charFileTbl[CHARNO_MAX] = { BOARD_ANM_rouletteMario, BOARD_ANM_rouletteLuigi, BOARD_ANM_roulettePeach,
    BOARD_ANM_rouletteYoshi, BOARD_ANM_rouletteWario, BOARD_ANM_rouletteDaisy, BOARD_ANM_rouletteWaluigi,
    BOARD_ANM_rouletteKinopio, BOARD_ANM_rouletteTeresa, BOARD_ANM_rouletteMinikoopa, BOARD_ANM_rouletteMinikoopaR,
    BOARD_ANM_rouletteMinikoopaG, BOARD_ANM_rouletteMinikoopaB };

static int rouletteCapsuleFileTbl[4] = { CAPSULE_ANM_rouletteCoin, CAPSULE_ANM_rouletteStar,
    CAPSULE_ANM_rouletteCapsuleMulti, CAPSULE_ANM_rouletteCapsule };

/* MP5 status.c MBSpriteCreate: a sprite from an MP5 data number */
static void Mb5SpriteCreate(int dataNum, int prio, ANIMDATA **animP, HUSPRID *sprIdP)
{
    BoardSpriteCreate(Mb5DataNum(dataNum), prio, animP, sprIdP);
}

static void RouletteObjInit(ROULETTE_WORK *work)
{
    GXColor colorTbl[13] = {
        { 227, 67, 67, 255 }, { 68, 67, 227, 255 }, { 241, 158, 220, 255 }, { 67, 228, 68, 255 },
        { 138, 60, 180, 255 }, { 227, 228, 68, 255 }, { 40, 40, 40, 255 }, { 227, 227, 227, 255 },
        { 40, 227, 227, 255 }, { 227, 139, 40, 255 }, { 180, 40, 40, 255 }, { 40, 180, 40, 255 },
        { 40, 40, 180, 255 },
    };
    GXColor color;
    s16 i;
    s16 num = 3;
    HUSPRID sprId;
    s16 comDelay = 0;
    int sprOfs = 1;
    float zRotScale;
    float zRotOfs;

    rouletteSeNo = MSM_SENO_NONE;
    rouletteCounter = 0;
    switch (work->maxPlayer) {
        case 3:
            num = 3;
            sprOfs = 1;
            break;
        case 2:
            num = 2;
            sprOfs = 4;
            break;
    }
    rouletteSprGrpId = HuSprGrpCreate(num + 12);
    RouletteResultTblGet(work->maxPlayer, work->playerNo, rouletteResultTbl);
    if (GWPlayer[work->playerNo].com) {
        rouletteComDelay = RouletteComDelayGet(work->playerNo, work->maxPlayer);
        switch (GWPlayer[work->playerNo].diff) {
            case 0:
                comDelay = frandmod(80);
                break;
            case 1:
                comDelay = frandmod(60);
                break;
            case 2:
                comDelay = frandmod(30);
                break;
            case 3:
                comDelay = frandmod(10);
                break;
        }
        comDelay -= frandmod(20);
        rouletteComDelay += comDelay;
        if (rouletteComDelay > 360.0f) {
            rouletteComDelay -= 360.0f;
        }
        if (rouletteComDelay < 0) {
            rouletteComDelay += 360.0f;
        }
    } else {
        rouletteComDelay = 0;
    }
    for (i = 0; i <= 7; i++) {
        Mb5SpriteCreate(rouletteFileTbl[i], roulettePrioTbl[i], NULL, &sprId);
        HuSprGrpMemberSet(rouletteSprGrpId, i, sprId);
        HuSprAttrSet(rouletteSprGrpId, i, HUSPR_ATTR_LINEAR);
    }
    for (i = 1; i < 6; i++) {
        HuSprDispOff(rouletteSprGrpId, i);
    }
    switch (work->maxPlayer) {
        case 3:
            for (i = 0; i < 3; i++) {
                HuSprDispOn(rouletteSprGrpId, i + 1);
            }
            break;
        case 2:
            for (i = 0; i < 4; i++) {
                HuSprDispOn(rouletteSprGrpId, i + 4);
            }
            break;
    }
    for (i = 0; i < num; i++) {
        if (!rouletteCapsuleF) {
            s16 charNo = Mb5CharNo(rouletteResultTbl[i]);
            Mb5SpriteCreate(charFileTbl[charNo], roulettePrioTbl[i + 8], NULL, &sprId);
        } else {
            Mb5SpriteCreate(rouletteCapsuleFileTbl[rouletteResultTbl[i]], roulettePrioTbl[i + 8], NULL, &sprId);
        }
        HuSprGrpMemberSet(rouletteSprGrpId, i + 8, sprId);
        HuSprAttrSet(rouletteSprGrpId, i + 8, HUSPR_ATTR_LINEAR);
    }
    HuSprPosSet(rouletteSprGrpId, 7, 3, 3);
    HuSprColorSet(rouletteSprGrpId, 7, 64, 64, 64);
    HuSprGrpPosSet(rouletteSprGrpId, 288, 240);
    HuSprGrpScaleSet(rouletteSprGrpId, 0.01f, 0.01f);
    OSs16tof32(&num, &zRotScale);
    zRotScale = 360 / zRotScale;
    for (i = 0; i < num; i++) {
        switch (work->maxPlayer) {
            case 3:
                switch (i) {
                    case 0:
                        HuSprPosSet(rouletteSprGrpId, i + 8, 50, -35);
                        break;
                    case 1:
                        HuSprPosSet(rouletteSprGrpId, i + 8, 0, 57);
                        break;
                    case 2:
                        HuSprPosSet(rouletteSprGrpId, i + 8, -50, -35);
                        break;
                }
                break;
            case 2:
                switch (i) {
                    case 0:
                        HuSprPosSet(rouletteSprGrpId, i + 8, 50, 0);
                        break;
                    case 1:
                        HuSprPosSet(rouletteSprGrpId, i + 8, -50, 0);
                        break;
                }
                break;
        }
        OSs16tof32(&i, &zRotOfs);
        HuSprZRotSet(rouletteSprGrpId, sprOfs + i, zRotScale * zRotOfs);
        /* MP5 colours a segment by the character of player <result> (for the bell wheel: players 1-3) */
        color = colorTbl[Mb5CharNo(rouletteResultTbl[i])];
        HuSprColorSet(rouletteSprGrpId, sprOfs + i, color.r, color.g, color.b);
    }
    for (i = 0; i < 3; i++) {
        if (rouletteResultTbl[i] == rouletteValueForce) {
            break;
        }
    }
    rouletteOffset = i * 120.0f;
    if (rouletteOffset > 180) {
        rouletteOffset -= 360;
    }
    work->mode = 1;
}

static int RoulettePadGet(ROULETTE_WORK *work);
static int RouletteAngleNoGet(ROULETTE_WORK *work);

static void RouletteObjWait(ROULETTE_WORK *work)
{
    float speed;
    float angle;
    float pitch;
    s16 angle2;
    s16 angleDist = 120;
    u32 btn;
    s16 pitchVal;

    OSs16tof32(&work->angle, &angle);
    OSs16tof32(&work->speed, &speed);
    angle = 0.0625f * angle;
    speed = 0.0625f * speed;
    if (!work->stopF) {
        if (speed < 18) {
            speed += 0.7f;
            if (speed > rouletteMaxSpeed) {
                speed = rouletteMaxSpeed;
            }
        } else {
            btn = RoulettePadGet(work);
            if (btn & PAD_BUTTON_A) {
                work->stopF = TRUE;
            }
        }
    } else {
        OSf32tos16(&angle, &angle2);
        switch (work->maxPlayer) {
            case 3:
                angleDist = 120;
                break;
            case 2:
                angleDist = 180;
                break;
        }
        angle2 %= angleDist;
        if (speed < 0.5f && (angle2 < 2 || angle2 >= angleDist - 2)) {
            speed += speed / 2;
        }
        speed *= rouletteDecel;
    }
    if (work->angleNo != RouletteAngleNoGet(work)) {
        work->angleNo = RouletteAngleNoGet(work);
    }
    pitch = 8191 - (8191 * (speed / rouletteMaxSpeed));
    OSf32tos16(&pitch, &pitchVal);
    if (rouletteSeNo >= 0) {
        HuAudFXPitchSet(rouletteSeNo, -pitchVal);
    }
    if (speed > -0.0000001f && speed < 0.0000001f) {
        work->mode = 3;
        if (rouletteSeNo != MSM_SENO_NONE) {
            HuAudFXStop(rouletteSeNo);
            rouletteSeNo = MSM_SENO_NONE;
        }
        MBAudFXPlay(MSM_SE_BOARD_11);
    }
    angle += speed;
    if (angle > 360) {
        angle -= 360;
    }
    HuSprZRotSet(rouletteSprGrpId, 6, angle);
    HuSprZRotSet(rouletteSprGrpId, 7, angle);
    angle *= 16;
    speed *= 16;
    OSf32tos16(&angle, &work->angle);
    OSf32tos16(&speed, &work->speed);
}

static void RouletteObjResultDisp(ROULETTE_WORK *work)
{
    u8 hideTime;

    if (work->hideTime == 0) {
        work->angle >>= 4;
        rouletteAngleNo = RouletteAngleNoGet(work);
    }
    hideTime = work->hideTime % 6;
    if (hideTime < 3) {
        HuSprDispOff(rouletteSprGrpId, rouletteAngleNo + 8);
    } else {
        HuSprDispOn(rouletteSprGrpId, rouletteAngleNo + 8);
    }
    if (work->hideTime < 90) {
        work->hideTime++;
    } else {
        HuSprDispOn(rouletteSprGrpId, rouletteAngleNo + 8);
        work->mode = 4;
    }
}

static void RouletteObjDispOn(ROULETTE_WORK *work)
{
    float angle;

    if (work->time < 90) {
        work->time += 3;
    } else {
        work->time = 90;
        work->mode = 2;
        rouletteSeNo = MBAudFXPlay(MSM_SE_BOARD_09);
    }
    OSs8tof32(&work->time, &angle);
    HuSprGrpScaleSet(rouletteSprGrpId, HuSin(angle), HuSin(angle));
}

static void RouletteObjDispOff(ROULETTE_WORK *work)
{
    float angle;

    if (work->time > 0) {
        work->time -= 3;
    } else {
        work->time = 0;
        work->killF = TRUE;
        work->mode = 15; /* MP5 255 into a 4-bit field */
        rouletteValueForceF = FALSE;
    }
    OSs8tof32(&work->time, &angle);
    HuSprGrpScaleSet(rouletteSprGrpId, HuSin(angle), HuSin(angle));
}

static void RouletteObjKill(void)
{
    if (rouletteSprGrpId != HUSPR_GRP_NONE) {
        HuSprGrpKill(rouletteSprGrpId);
        rouletteSprGrpId = HUSPR_GRP_NONE;
    }
}

static void RouletteResultTblGet(int maxPlayer, int playerNo, s8 *result)
{
    int i;

    (void)playerNo;
    for (i = 0; i < 255; i++) {
        int index1 = (frand() & 0x7FFF) % maxPlayer;
        int index2 = (frand() & 0x7FFF) % maxPlayer;
        if (index1 != index2) {
            s8 temp = result[index1];
            result[index1] = result[index2];
            result[index2] = temp;
        }
    }
}

static int RouletteComPadGet(ROULETTE_WORK *work);

static int RoulettePadGet(ROULETTE_WORK *work)
{
    int btn;

    if (rouletteCounter >= work->maxCounter) {
        return PAD_BUTTON_A;
    }
    if (!GWPlayer[work->playerNo].com) {
        btn = HuPadBtnDown[GWPlayer[work->playerNo].port];
        return btn;
    }
    btn = RouletteComPadGet(work);
    if (rouletteValueForceF) {
        ROULETTE_WORK *workP = omObjGetWork(rouletteObj, ROULETTE_WORK);
        float angleStart;
        float angleEnd;
        float angle;
        float speed;

        OSs16tof32(&workP->angle, &angle);
        OSs16tof32(&workP->speed, &speed);
        angle = 0.0625f * angle;
        speed = 0.0625f * speed;
        angleStart = angle + (speed * 46);
        angleStart = fmod(angleStart, 360);
        if (angleStart > 180) {
            angleStart -= 360;
        }
        angleEnd = rouletteOffset - angleStart;
        if (angleEnd >= 360) {
            angleEnd += 360;
        }
        if (angleEnd >= 0 && angleEnd < (120 - (2 * speed))) {
            btn = PAD_BUTTON_A;
        } else {
            btn = 0;
        }
    }
    return btn;
}

/* MP5 player.c MBPlayerBestPathGet: the player nearest the Star (MP4's CPU path length to the Star space) */
static int Mb5PlayerBestPathGet(void)
{
    int i;
    int bestPlayer = -1;
    int len;
    int minLen = 9999;

    for (i = 0; i < GW_PLAYER_MAX; i++) {
        len = BoardComPathShortcutLenGet(GWPlayer[i].space_curr, 8, 0);
        if (len > 0 && len < minLen) {
            minLen = len;
            bestPlayer = i;
        }
    }
    return (bestPlayer < 0) ? frandmod(4) : bestPlayer;
}

static s16 RouletteComDelayGet(int playerNo, int maxPlayer)
{
    int playerBest;
    int num;
    int i;
    s16 delay;

    playerBest = Mb5PlayerBestPathGet(); /* MP5: party mode */
    if (playerBest == -1 || playerBest == playerNo) {
        do {
            playerBest = frandmod(GW_PLAYER_MAX);
        } while (playerBest == playerNo);
    }
    num = maxPlayer;
    for (delay = i = 0; i < num; i++) {
        if (playerBest == rouletteResultTbl[i]) {
            float angle = i * (360 / num);
            angle += 45;
            angle -= 180;
            if (angle < 0) {
                angle += 360;
            }
            if (angle >= 360) {
                angle -= 360;
            }
            OSf32tos16(&angle, &delay);
            break;
        }
    }
    return delay;
}

static int RouletteComPadGet(ROULETTE_WORK *work)
{
    int angle = 120;
    s16 origAngle;
    int delayMax;
    int delayMin;

    origAngle = work->angle >> 4;
    switch (work->maxPlayer) {
        case 3:
            angle = 120;
            break;
        case 2:
            angle = 180;
            break;
    }
    delayMin = rouletteComDelay;
    delayMax = rouletteComDelay + angle;
    if (origAngle >= delayMin && origAngle < delayMax) {
        return PAD_BUTTON_A;
    }
    return 0;
}

static int RouletteAngleNoGet(ROULETTE_WORK *work)
{
    int result = 0;

    switch (work->maxPlayer) {
        case 3:
            result = work->angle / 120;
            break;
        case 2:
            result = work->angle / 180;
            break;
    }
    return result;
}
