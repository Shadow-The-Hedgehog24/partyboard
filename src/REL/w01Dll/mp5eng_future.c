/* MP5 board engine calls (MB*) that Future Dream (mp5future.c) needs and mp5engine.c does not have yet, MP5 boards
 * thread "Port Future Dream" 12-21 (BOARD-API.md: new shared MB* functions go in mp5eng_<board>.c until the shared
 * thread moves them into mp5engine.c; two files must never define the same one).
 *
 * Each one does what the MP5 decomp's (github.com/mariopartyrd/marioparty5 @721f6ce) src/game/board/<file>.c does,
 * with the MP4 piece that does the same job; the MP5 file and function are named above each block. */
#define MB5_ENGINE /* MP4's own HuDataSelHeapReadNum / HuAudFXPlay here (mb5lib.h) */
#include "datadir_enum.h"
#include "mp5board/mb5.h"
#include "mp5board/mb5future.h"
#include "mp5board/mgtimer.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/view.h"
#include "game/board/window.h"
#include "game/board/basic_space.h"
#include "game/board/orb.h"
#include "game/board/item5.h"
#include "game/minigame_seq.h"
#include "game/hsfex.h"
#include "game/window.h"
#include "dolphin/os.h"
#include "game/disp.h"
#include "stdlib.h"
#include "string.h"
#include "math.h"

/* ---- small library pieces --------------------------------------------------------------------------------- */

char *Mb5StrCat(char *dst, const char *src)
{
    strcpy(dst + strlen(dst), src);
    return dst;
}

/* ---- models (MP5 model.c) ---------------------------------------------------------------------------------- */


/* MP5 MBMotionNoSet = MP4 BoardModelMotionStart (same code: speed 1, start/end, REV starts at the end) */

BOOL MBMotionStartEndSet(MBMODELID modelId, s16 start, s16 end)
{
    return BoardModelMotionStartEndSet(modelId, start, end) == 0;
}

/* MP5 guide.c */

/* ---- spaces (MP5 masu.c) ----------------------------------------------------------------------------------- */

static int Mb5MasuFlagFindLink(int layer, int masuId, u32 flag, u32 mask)
{
    MASU *masuP = MBMasuGet(layer, masuId);
    int i;

    if (masuP == NULL) {
        return MASU_NULL;
    }
    for (i = 0; i < masuP->linkNum; i++) {
        if (flag == (MBMasuFlagGet(layer, masuP->linkTbl[i]) & mask)) {
            return masuP->linkTbl[i];
        }
    }
    return MASU_NULL;
}

int MBMasuFlagMatchFindLink(int layer, int masuId, u32 flag)
{
    return Mb5MasuFlagFindLink(layer, masuId, flag, flag);
}

int MBMasuTypeLinkGet(int layer, int id, u16 type)
{
    MASU *masuP = MBMasuGet(layer, id);
    int i;

    if (masuP == NULL) {
        return MASU_NULL;
    }
    for (i = 0; i < masuP->linkNum; i++) {
        if (MBMasuTypeGet(layer, masuP->linkTbl[i]) == type) {
            return masuP->linkTbl[i];
        }
    }
    return MASU_NULL;
}

/* the spaces that link to id (MP5 MBMasuLinkTblGet) */
static int Mb5MasuLinkTblGet(int layer, int id, s16 *linkTbl)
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

static BOOL Mb5MasuRotGet(int layer, int id, HuVecF *rot)
{
    MASU *masuP = MBMasuGet(layer, id);

    if (masuP == NULL) {
        return FALSE;
    }
    if (masuP->useMtxF) {
        Hu3DMtxRotGet(masuP->matrix, rot);
    } else {
        *rot = masuP->rot;
    }
    return TRUE;
}

/* MP5 MBMasuCornerPosGet: the corner (of 8, 100 units out) a player steps aside to, the least crowded by links */
typedef struct {
    int no;
    int order;
} Mb5MasuCorner;

#define MB5_CORNER_MAX 8

static void Mb5MasuCornerPosGet(int id, int cornerNo, HuVecF *pos)
{
    MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, id);
    Mb5MasuCorner cornerTbl[MB5_CORNER_MAX];
    s16 linkTbl[MASU_LINK_MAX * 2];
    int cornerNum[MB5_CORNER_MAX];
    HuVecF posMasu;
    HuVecF posLink;
    HuVecF linkDir;
    int i, j;
    int linkNum;
    static int cornerNoTbl[MB5_CORNER_MAX] = { 3, 1, 7, 5, 4, 2, 0, 6 };

    pos->x = pos->y = pos->z = 0;
    if (masuP == NULL) {
        return;
    }
    for (linkNum = 0, i = 0; i < masuP->linkNum; i++) {
        linkTbl[linkNum++] = masuP->linkTbl[i];
    }
    linkNum += Mb5MasuLinkTblGet(MASU_LAYER_DEFAULT, id, &linkTbl[linkNum]);
    for (i = 0; i < MB5_CORNER_MAX; i++) {
        cornerNum[i] = 0;
    }
    MBMasuPosGet(MASU_LAYER_DEFAULT, id, &posMasu);
    for (i = 0; i < linkNum; i++) {
        float linkAngle;
        s32 cornerIdx;
        MBMasuPosGet(MASU_LAYER_DEFAULT, linkTbl[i], &posLink);
        VECSubtract(&posLink, &posMasu, &linkDir);
        linkAngle = HuAtan(-linkDir.z, linkDir.x);
        if (linkAngle < 0) {
            linkAngle += 360;
        }
        cornerIdx = (s16)((linkAngle + 22.5f) / 45);
        cornerNum[cornerIdx & 7]++; /* MP5 indexes [8] for 337.5-360 degrees: wraps to corner 0 here */
    }
    for (i = 0; i < MB5_CORNER_MAX; i++) {
        cornerTbl[i].no = cornerNoTbl[i];
        cornerTbl[i].order = cornerNum[cornerTbl[i].no];
    }
    for (i = 0; i < MB5_CORNER_MAX - 1; i++) {
        for (j = i; j < MB5_CORNER_MAX; j++) {
            if (cornerTbl[j].order < cornerTbl[i].order) {
                Mb5MasuCorner temp = cornerTbl[i];
                cornerTbl[i] = cornerTbl[j];
                cornerTbl[j] = temp;
            }
        }
    }
    pos->x = HuCos((cornerTbl[cornerNo].no * 360.0f) / 8.0f) * 100;
    pos->y = 0;
    pos->z = -HuSin((cornerTbl[cornerNo].no * 360.0f) / 8.0f) * 100;
}

void MBMasuCornerRotPosGet(int id, int cornerNo, HuVecF *pos)
{
    HuVecF posMasu;
    HuVecF posCorner;
    HuVecF rot;

    Mb5MasuCornerPosGet(id, cornerNo, &posCorner);
    MBMasuPosGet(MASU_LAYER_DEFAULT, id, &posMasu);
    if (!Mb5MasuRotGet(MASU_LAYER_DEFAULT, id, &rot)) {
        rot.x = rot.y = rot.z = 0;
    }
    pos->x = ((posCorner.x * HuCos(rot.z)) + posMasu.x + (posCorner.y * HuSin(rot.z)));
    pos->y = (posCorner.z * HuSin(-rot.x)) + (posMasu.y + (posCorner.x * HuSin(rot.z)) + (posCorner.y * (HuCos(rot.x) * HuCos(rot.z))));
    pos->z = ((posCorner.y * HuSin(rot.x)) + posMasu.z + (posCorner.z * HuCos(rot.x)));
}

/* ---- camera (MP5 camera.c; MP4's board camera is the same design: target, rot, zoom, offset, a two-key move) -- */

void MBCameraPosSetV(HuVecF *pos) { BoardCameraPosSet(pos->x, pos->y, pos->z); } /* both recompute the eye each frame */

/* MP5 MBCameraPosViewSet: from where the camera is to pos (+ the camera offset) at rot / zoom / fov in maxTime frames;
   whom the camera follows stays as it is */

/* MP5 views ZOOMIN 0 (-33, 1800), ZOOMOUT 1 (-33, 2100), WALK 2 (-33, 3200) = MP4 camViewTbl 3, 2, 1 (same numbers) */

/* ---- the camera flight to a space (MP5 scroll.c MBStarScroll*: what MP4 does when the Star moves, view.c) ----- */


/* ---- players (MP5 player.c) ------------------------------------------------------------------------------- */


/* MP5 MBPlayerWalkMain: the player runs (jumps, climbs) from srcPos (where it is) to dstPos (the next space,
   GWPlayer.space_next) in maxTime frames. Only the move: no step is counted. */
#define MB5_WALK_RUN 0
#define MB5_WALK_JUMP 1
#define MB5_WALK_CLIMB 2

typedef struct {
    OMOBJ *obj;
    s16 mode;
    s16 time;
    s16 maxTime;
    BOOL moveF;
    HuVecF start;
    HuVecF end;
} Mb5WalkWork;

static Mb5WalkWork mb5WalkWork[4];

static void Mb5WalkUpdate(OMOBJ *obj)
{
    s32 playerNo = obj->work[0];
    Mb5WalkWork *work = &mb5WalkWork[playerNo];
    float weight;
    HuVecF pos;

    if (BoardIsKill()) {
        work->moveF = FALSE;
        work->obj = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    work->time++;
    weight = (float)work->time / work->maxTime;
    pos.x = work->start.x + (weight * (work->end.x - work->start.x));
    pos.y = work->start.y + (weight * (work->end.y - work->start.y));
    pos.z = work->start.z + (weight * (work->end.z - work->start.z));
    if (work->time >= work->maxTime) {
        work->moveF = FALSE;
        work->obj = NULL;
        omDelObjEx(boardObjMan, obj);
        BoardPlayerPosSet(playerNo, work->end.x, work->end.y, work->end.z);
    } else if (work->mode != MB5_WALK_JUMP) {
        BoardPlayerPosSetV(playerNo, &pos);
    } else {
        BoardPlayerPosSet(playerNo, pos.x, pos.y + (100 * (1.5 * HuSin((work->time * 180.0f) / work->maxTime))), pos.z);
        if (work->time == work->maxTime - 4) {
            MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMPEND, 0, 4, HU3D_MOTATTR_NONE);
        }
    }
}

void MBPlayerWalkMain(int playerNo, HuVecF *srcPos, HuVecF *dstPos, u32 motId, float motSpeed, u32 motAttr, s16 maxTime, HuVecF *rot, BOOL waitF)
{
    Mb5WalkWork *work = &mb5WalkWork[playerNo];
    BOOL setAngle = FALSE;
    HuVecF walkDir;
    HuVecF playerRot;

    if (work->obj) {
        omDelObjEx(boardObjMan, work->obj); /* MP5 keeps one walk per player too (playerWork.walkObj) */
    }
    work->obj = omAddObjEx(boardObjMan, 256, 0, 0, -1, Mb5WalkUpdate);
    work->obj->work[0] = playerNo;
    if (srcPos != NULL) {
        work->start = *srcPos;
    } else {
        MBPlayerPosGet(playerNo, &work->start);
    }
    if (dstPos != NULL) {
        work->end = *dstPos;
        work->mode = MB5_WALK_RUN;
    } else {
        s16 masuIdPrev = GWPlayer[playerNo].space_prev;
        s16 masuIdNext = GWPlayer[playerNo].space_next;
        u32 flagPrev = MBMasuFlagGet(MASU_LAYER_DEFAULT, masuIdPrev);
        u32 flagNext = MBMasuFlagGet(MASU_LAYER_DEFAULT, masuIdNext);

        if (masuIdPrev <= 0) {
            work->mode = MB5_WALK_RUN;
        } else if ((flagPrev & MASU_FLAG_JUMPFROM) && (flagNext & MASU_FLAG_JUMPTO)) {
            work->mode = MB5_WALK_JUMP;
        } else if ((flagPrev & MASU_FLAG_CLIMBFROM) && (flagNext & MASU_FLAG_CLIMBTO)) {
            work->mode = MB5_WALK_CLIMB;
        } else {
            work->mode = MB5_WALK_RUN;
        }
        MBMasuPosGet(MASU_LAYER_DEFAULT, masuIdNext, &work->end);
    }
    if (motId == MB_MOT_DEFAULT) {
        switch (work->mode) {
            case MB5_WALK_RUN:
                MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_RUN, 0, 4, HU3D_MOTATTR_LOOP);
                break;
            case MB5_WALK_JUMP:
                MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0, 4, HU3D_MOTATTR_NONE);
                break;
            case MB5_WALK_CLIMB:
                MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_CLIMB, 0, 4, HU3D_MOTATTR_LOOP);
                motSpeed = 2;
                VECSubtract(&work->end, &work->start, &walkDir);
                maxTime = VECMag(&walkDir) / 10.0f;
                if (work->start.y >= work->end.y) {
                    walkDir.x = -walkDir.x;
                    walkDir.y = -walkDir.y;
                    walkDir.z = -walkDir.z;
                    motSpeed = -motSpeed;
                }
                playerRot.x = playerRot.z = 0;
                playerRot.y = HuAtan(walkDir.x, walkDir.z);
                MBPlayerRotSetV(playerNo, &playerRot);
                setAngle = TRUE;
                break;
        }
    } else {
        MBPlayerMotionNoShiftSet(playerNo, motId, 0, 4, motAttr);
    }
    MBPlayerMotionSpeedSet(playerNo, motSpeed);
    if (!setAngle) {
        if (rot == NULL) {
            VECSubtract(&work->end, &work->start, &playerRot);
            BoardPlayerRotYSet(playerNo, 90 - HuAtan(playerRot.z, playerRot.x));
        } else {
            MBPlayerRotSetV(playerNo, rot);
        }
    }
    if (srcPos != NULL) {
        MBPlayerPosSetV(playerNo, srcPos);
    }
    work->time = 0;
    work->maxTime = (maxTime > 0) ? maxTime : 1;
    work->moveF = TRUE;
    if (!waitF) {
        return;
    }
    while (work->moveF) {
        HuPrcVSleep();
    }
}

/* MP5 MBPlayerMasuWalk: to GWPlayer.space_next at MP5's walk speed (MBPlayerWalkSpeedGet 25 frames, MP4's too) */
void MBPlayerMasuWalk(int playerNo, BOOL waitF)
{
    MBPlayerWalkMain(playerNo, NULL, NULL, MB_MOT_DEFAULT, 1.0f, HU3D_MOTATTR_LOOP, 25, NULL, waitF);
}

/* ---- capsules (MP5 player.c / capsule.c / capmain.c) on the Items rule in play --------------------------------
   Items rule 5 (MP5 capsules, item5.c, the MP5 boards' own default) holds capsules as orb items, 1:1. Under another
   rule a capsule an event hands out becomes that rule's own: an orb of the MP6 / MP7 Orb Space draw, or an MP4 item
   (MP1-3 / Deluxe rules turn it into theirs in BoardPlayerItemAdd). */

/* three Miracle Capsules held: MP5's Miracle scene (item5.c has it for Items rule 5) */

/* the capsule's name: MP5's English words (item5.c table), as a string message */

/* MP5 capsule objects: a capsule (its coloured shell) flying about, from data/mp5cap.bin like Items rule 5 */
#define MB5_CAPOBJ_MAX 16
static MBMODELID mb5CapObj[MB5_CAPOBJ_MAX];
static BOOL mb5CapObjInitF;

static int Mb5CapObjSearch(int id)
{
    int i;

    for (i = 0; i < MB5_CAPOBJ_MAX; i++) {
        if (id != MB_MODEL_NONE && mb5CapObj[i] == id) {
            return i;
        }
    }
    return -1;
}

/* ---- coins (MP5 coin.c) ------------------------------------------------------------------------------------ */

/* MP5 MBCoinAddProcExec(playerNo, coinNum, FALSE, FALSE): one coin at a time with MP5's coin sounds */

/* ---- windows (MP5 window.c on MP4's board window, like mp5engine.c) ------------------------------------------ */

/* an MP5 message's words (mp5rt.bin 2000 + dir, MP4 codes; MP5's four-space line starts dropped) or a string
   message as it is; 4 buffers in turn */
static char mb5FutMesBuf[4][1024];
static s32 mb5FutMesBufNo;

char *HuWinMesPtrGet(u32 mess)
{
    u8 *dirData;
    u8 *src;
    char *dst;
    s32 dir = mess >> 16;
    s32 no = mess & 0xFFFF;
    s32 n = 0;
    BOOL lineStart = TRUE;
    s32 sp = 0;

    if (mess & 0x80000000) {
        return PPC_MES_STR(mess);
    }
    mb5FutMesBufNo = (mb5FutMesBufNo + 1) & 3;
    dst = mb5FutMesBuf[mb5FutMesBufNo];
    dst[0] = 0;
    dirData = HuDataSelHeapReadNum(MP5RT_FILE(MP5RT_MES, dir), HU_MEMNUM_OVL, HEAP_HEAP);
    if (dirData == NULL || (u32)no >= PpcLoadBe32(dirData)) {
        OSReport("mp5future: no MP5 message %08x\n", mess);
        if (dirData) {
            HuDataClose(dirData);
        }
        return dst;
    }
    src = dirData + 4 + PpcLoadBe32(dirData + 4 + no * 4) + 4; /* after the window size word */
    while (*src && n < (s32)sizeof(mb5FutMesBuf[0]) - 1) {
        u8 c = *src++;
        if (lineStart && c == ' ' && sp < 4) {
            sp++;
            continue;
        }
        lineStart = (c == 0x0A);
        sp = 0;
        dst[n++] = c;
    }
    dst[n] = 0;
    HuDataClose(dirData);
    return dst;
}

/* MP5 inserts: string pointers go in as they are, MP5 message numbers as their words (kept until the next
   insert into the same slot) */
static char mb5InsertBuf[HUWIN_INSERTMES_MAX][256];

/* MP5 help window: shown without waiting for A, until MBTopWinKill (MP4 BoardWinPause, as star.c) */

/* where the window is and how big it should be: MP4's window sizes itself from its words, so a size asked for only
   counts in MBWinCenterGet (as MP5's, the bigger of it and the words) */
static s16 mb5WinSizeX, mb5WinSizeY;

void MBTopWinSizeSet(s16 sizeX, s16 sizeY)
{
    mb5WinSizeX = sizeX;
    mb5WinSizeY = sizeY;
}

void MBWinCenterGet(s16 winNo, HuVec2f *pos)
{
    s16 win = BoardWinIDGet();
    float sizeX = mb5WinSizeX;
    float sizeY = mb5WinSizeY;

    (void)winNo;
    if (win >= 0) {
        if (winData[win].w > sizeX) {
            sizeX = winData[win].w;
        }
        if (winData[win].h > sizeY) {
            sizeY = winData[win].h;
        }
    }
    pos->x = HU_DISP_CENTERX - (sizeX / 2);
    pos->y = HU_DISP_CENTERY - (sizeY / 2);
}

/* ---- MP5 game/mg/timer.c on MP4's minigame timer (MGSeq timer, the same countdown at the same spot 288, 64) ---- */

static void Mb5TimerProc(void)
{
    MGTIMER *timer = HuPrcCurrentGet()->user_data;
    s32 sec;

    while (1) {
        if (timer->mode == MGTIMER_MODE_ON && timer->time != timer->endTime) {
            timer->time += timer->speed;
            sec = (timer->time + 59) / 60;
            if (timer->seqId >= 0 && sec != timer->shownSec) {
                MGSeqParamSet(timer->seqId, 1, sec);
                timer->shownSec = sec;
            }
            if (timer->time == timer->endTime) {
                if (timer->offType == MGTIMER_OFFTYPE_FADEOUT && timer->seqId >= 0) {
                    MGSeqParamSet(timer->seqId, 2, -1); /* MP4: the timer goes away */
                    timer->seqId = -1;
                }
                timer->mode = MGTIMER_MODE_OFF;
            }
        }
        HuPrcVSleep();
    }
}

MGTIMER *MgTimerCreate(int type)
{
    MGTIMER *timer = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MGTIMER), HU_MEMNUM_OVL);

    if (timer == NULL) {
        return NULL;
    }
    memset(timer, 0, sizeof(MGTIMER));
    timer->type = type;
    timer->mode = MGTIMER_MODE_OFF;
    timer->seqId = -1;
    timer->shownSec = -1;
    timer->posX = 288;
    timer->posY = 64;
    timer->proc = HuPrcChildCreate(Mb5TimerProc, 0x1000, 0x1000, 0, HuPrcCurrentGet());
    timer->proc->user_data = timer;
    return timer;
}

void MgTimerKill(MGTIMER *timer)
{
    if (timer == NULL) {
        return;
    }
    HuPrcKill(timer->proc);
    if (timer->seqId >= 0) {
        MGSeqKill(timer->seqId);
    }
    HuMemDirectFree(timer);
}

int MgTimerModeGet(MGTIMER *timer) { return timer->mode; }
int MgTimerValueGet(MGTIMER *timer) { return timer->time; }

void MgTimerParamSet(MGTIMER *timer, int maxTime, int endTime, int recordTime)
{
    (void)recordTime;
    timer->maxTime = maxTime;
    timer->time = maxTime;
    timer->endTime = endTime;
    timer->speed = (maxTime == endTime) ? 0 : ((maxTime > endTime) ? -1 : 1);
}

void MgTimerPosSet(MGTIMER *timer, float posX, float posY)
{
    timer->posX = posX;
    timer->posY = posY;
}

void MgTimerModeOnSet(MGTIMER *timer, int offType)
{
    timer->offType = offType;
    timer->mode = MGTIMER_MODE_ON;
    if (timer->seqId < 0) {
        timer->shownSec = (timer->time + 59) / 60;
        timer->seqId = MGSeqTimerCreateXY(timer->shownSec, timer->posX, timer->posY);
    }
}

void MgTimerModeOffSet(MGTIMER *timer) { timer->mode = MGTIMER_MODE_OFF; }
BOOL MgTimerDoneCheck(MGTIMER *timer) { return timer->endTime == timer->time; }
