/* Mario Party 5's board engine calls (MB*) for the MP5 boards, on the MP4 board engine (MP5 boards thread 12-21).
 *
 * Kyle 12-21: the MP4 engine runs the MP5 boards (so the Rules / Items / Minigames mixes, the guests and Bowser Mode
 * keep working); the boards' own MP5 code (mp5toy.c ...) runs on top, word for word, through these functions.
 * Each one does what the MP5 decomp's src/game/board/<file>.c does, with the MP4 piece that does the same job
 * (MP4's board engine is MP5's ancestor: most calls are the same function under an older name).
 * See include/mp5board/mb5lib.h for the header side (MP5 names, numbers and the data / sound remaps). */
#define MB5_ENGINE
#include "datadir_enum.h"
#include "mp5board/mb5.h"
#include "mp5board/datanum/guide.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/com.h"
#include "game/board/basic_space.h"
#include "game/board/space.h"
#include "game/board/ui.h"
#include "game/board/view.h"
#include "game/board/window.h"
#include "game/board/windmill.h"
#include "game/board/orb.h"
#include "game/board/item5.h"
#include "game/board/star.h"
#include "game/board/battle.h"
void MBVsMgExec(int playerNo); /* capmain.c (no MP5 header has it) */
void Mb5MgReturnHookSet(BOOL onF); /* mp5eng_core.c */
#include "game/chrman.h"
#include "game/hsfex.h"
#include "game/object.h"
#include "dolphin/os.h"
#include "string.h"
#include "math.h"
#include "game/bowser_mode.h"

/* ---- data numbers ------------------------------------------------------------------------------------- */

typedef struct {
    s16 dir; /* MP5 dir (_MB5_*) */
    s16 base; /* first file in data/mp5rt.bin */
} Mb5RtDir;

static const Mb5RtDir mb5RtDirTbl[] = {
    { _MB5_board, MP5RT_BOARD }, { _MB5_guide, MP5RT_GUIDE }, { _MB5_effect, MP5RT_EFFECT },
    { _MB5_blast5, MP5RT_BLAST5 }, { _MB5_bdemo, MP5RT_BDEMO }, { _MB5_bbattle, MP5RT_BBATTLE },
    { _MB5_bpause, MP5RT_BPAUSE }, { _MB5_win, MP5RT_WIN }, { _MB5_w10, MP5RT_W10 }, { _MB5_w20, MP5RT_W20 },
    { _MB5_gamemes, MP5RT_GAMEMES }, { _MB5_capsule, MP5RT_CAPSULE },
    { _MB5_capsulechar0, MP5RT_CAPSULECHAR(0) }, { _MB5_capsulechar1, MP5RT_CAPSULECHAR(1) },
    { _MB5_capsulechar2, MP5RT_CAPSULECHAR(2) }, { _MB5_capsulechar3, MP5RT_CAPSULECHAR(3) },
    { _MB5_capsulechar4, MP5RT_CAPSULECHAR(4) },
};

s32 Mb5DataNum(s32 mp5DataNum)
{
    s32 dir = (mp5DataNum >> 16) & 0xFFFF;
    s32 file = mp5DataNum & 0xFFFF;
    s32 i;

    if (mp5DataNum < 0) {
        return -1;
    }
    if (dir == _MB5_w01 + 2 * Mp5BoardNo()) {
        return W6_FILE(file); /* the board's own w0N.bin (w6N.bin files 100+) */
    }
    for (i = 0; i < (s32)(sizeof(mb5RtDirTbl) / sizeof(mb5RtDirTbl[0])); i++) {
        if (mb5RtDirTbl[i].dir == dir) {
            return MP5RT_FILE(mb5RtDirTbl[i].base, file);
        }
    }
    OSReport("mp5engine: MP5 data %08x has no copy (dir %d)\n", mp5DataNum, dir);
    return -1;
}

void Mb5DataDirClose(s32 mp5DataNum)
{
    /* the MP5 dirs live in w6N.bin and mp5rt.bin, both read file by file (data.c): nothing to close */
    (void)mp5DataNum;
}

s32 MBDataDirReadAsync(int dataNum)
{
    (void)dataNum; /* file by file: nothing to read ahead */
    return -1;
}

void MBDataAsyncWait(s32 statId)
{
    (void)statId;
}

void Mb5SndGrpSetSet(s32 mp5GrpSet)
{
    /* MP5 loads the board's sound group set here; its sounds come from the MP5 board bank (audio.c, entry 850 + board),
       which the board loads with the orb bank (HuAudMp7OrbSndSet), MP4's own set stays */
    (void)mp5GrpSet;
}

/* ---- characters ---------------------------------------------------------------------------------------- */

/* MP5 character number (MP5 tables are by it) of the player: MP4 characters and guests to their MP5 twin */
s32 Mb5CharNo(s32 playerNo)
{
    static const s8 mp4Tbl[8] = { CHARNO_MARIO, CHARNO_LUIGI, CHARNO_PEACH, CHARNO_YOSHI, CHARNO_WARIO,
        CHARNO_WARIO /* DK: MP5 board tables have no DK row, Wario's size */, CHARNO_DAISY, CHARNO_WALUIGI };
    static const s8 guestTbl[CHAR_GUEST_MAX] = { CHARNO_KINOPIO, CHARNO_KINOPIO, CHARNO_TERESA, CHARNO_YOSHI,
        CHARNO_MINIKOOPA, CHARNO_MINIKOOPA, CHARNO_WARIO };
    s32 c = GWPlayer[playerNo & 3].character;
    s32 g;

    if (c < 0 || c >= 8) {
        return CHARNO_MARIO;
    }
    g = CharGuestGet(c);
    if (g >= 0 && g < CHAR_GUEST_MAX) {
        return guestTbl[g];
    }
    return mp4Tbl[c];
}

/* MP5 CHARVOICEID(n) / CHARSEID(n) -> the player's own MP4 sound (0x1xx + character << 6, guests keep theirs).
   MP4 0x123 = "ouch", 0x124 = win, 0x128 = scream (chrman.c / player.c tables); the rest are guesses to check by ear
   on the Deck (RESEARCH.md). -1 = no MP4 match, stays silent. */
static const s16 mb5VoiceTbl[20] = { 0x122, 0x122, 0x124, 0x123, 0x123, 0x124, 0x125, 0x125, -1, 0x128,
    0x129, -1, 0x124, -1, -1, -1, -1, -1, -1, -1 };
static const s16 mb5CharSeTbl[30] = { -1 };

s32 Mb5PlayerFXPlay(s32 playerNo, s32 seId)
{
    s32 n;
    s32 id = -1;

    if (seId >= MB5_CHARSE) {
        n = seId - MB5_CHARSE;
        if (n < 30) {
            id = mb5CharSeTbl[n];
        }
    } else if (seId >= MB5_CHARVOICE) {
        n = seId - MB5_CHARVOICE;
        if (n < 20) {
            id = mb5VoiceTbl[n];
        }
    }
    if (id <= 0) {
        OSReport("mp5engine: MP5 character sound %x has no MP4 match\n", seId);
        return -1;
    }
    return PlayerFXPlay(playerNo, id);
}

/* MP5's GwPlayer / GwSystem extras, MP5-only flags and the MP5 rules state live in main.dol (battle.c
   Mp5KeepWorkGet, 0x400 bytes): MP4 reloads this board program after every minigame, MP5 kept them in its GW.
   GWSystem.board_data[24] == MB5_KEEP_MAGIC says the area belongs to this party (MP4 clears board_data at a new one). */
typedef struct {
    MB5SYSTEMX sys;
    MB5PLAYERX player[4];
    u32 flags;
    u8 keep[8];
    u8 mgResult[32]; /* mp5b_capmain.c MgResultData (Mb5KeepMgResult) */
} MB5KEEPWORK;
typedef char mb5KeepSizeCheck[(sizeof(MB5KEEPWORK) <= 0x400) ? 1 : -1];
#define MB5_KEEP_MAGIC 0x5A
#define mb5Keep ((MB5KEEPWORK *)Mp5KeepWorkGet())
#define mb5PlayerX (mb5Keep->player)
#define mb5SystemX (mb5Keep->sys)
#define mb5Flags (mb5Keep->flags) /* MP5-only flags (mb5flag.h MB5_FLAG_OWN) */

void *Mb5KeepMgResult(void)
{
    return mb5Keep->mgResult;
}

static void Mb5KeepInit(void)
{
    if (GWSystem.board_data[24] != MB5_KEEP_MAGIC) {
        memset(Mp5KeepWorkGet(), 0, sizeof(MB5KEEPWORK));
        mb5Keep->keep[1] = 255; /* no DK spot yet */
        GWSystem.board_data[24] = MB5_KEEP_MAGIC;
    }
}

s32 Mb5CheckFlag(u32 flag)
{
    if (flag & 0x80000000) {
        return (mb5Flags >> (flag & 31)) & 1;
    }
    return _CheckFlag(flag);
}

void Mb5SetFlag(u32 flag)
{
    if (flag & 0x80000000) {
        mb5Flags |= 1U << (flag & 31);
        return;
    }
    _SetFlag(flag);
}

void Mb5ClearFlag(u32 flag)
{
    if (flag & 0x80000000) {
        mb5Flags &= ~(1U << (flag & 31));
        return;
    }
    _ClearFlag(flag);
}

MB5SYSTEMX *Mb5SystemX(void)
{
    return &mb5SystemX;
}

MB5PLAYERX *Mb5PlayerX(s32 playerNo)
{
    return &mb5PlayerX[playerNo & 3];
}

/* ---- models and motions -------------------------------------------------------------------------------- */

#define MB5_MOTLIST_MAX 32

MBMODELID MBModelCreate(int dataNum, const int *motDataNum, BOOL link)
{
    s32 mot[MB5_MOTLIST_MAX + 1];
    s32 num = Mb5DataNum(dataNum);
    s32 i;

    if (num < 0) {
        return MB_MODEL_NONE;
    }
    if (motDataNum == NULL) {
        return BoardModelCreate(num, NULL, link);
    }
    for (i = 0; i < MB5_MOTLIST_MAX && motDataNum[i] != HU_DATANUM_NONE; i++) {
        mot[i] = Mb5DataNum(motDataNum[i]);
    }
    mot[i] = -1;
    return BoardModelCreate(num, mot, link);
}

s16 Mb5Hu3DModelCreateData(s32 dataNum)
{
    s32 num = Mb5DataNum(dataNum);

    if (num < 0) {
        return -1;
    }
    return Hu3DModelCreateFile(num);
}

void MBModelKill(MBMODELID modelId) { BoardModelKill(modelId); }
HU3DMODELID MBModelIdGet(MBMODELID modelId) { return BoardModelIDGet(modelId); }
BOOL MBModelAttrSet(MBMODELID modelId, u32 attr) { return BoardModelAttrSet(modelId, attr) == 0; }
BOOL MBModelDispSet(MBMODELID modelId, BOOL dispF) { return BoardModelVisibilitySet(modelId, dispF) == 0; }
BOOL MBModelPosGet(MBMODELID modelId, HuVecF *pos) { return BoardModelPosGet(modelId, pos) == 0; }
BOOL MBModelPosSet(MBMODELID modelId, float x, float y, float z) { return BoardModelPosSet(modelId, x, y, z) == 0; }
BOOL MBModelPosSetV(MBMODELID modelId, const HuVecF *pos) { return BoardModelPosSetV(modelId, (Vec *)pos) == 0; }
BOOL MBModelRotSetV(MBMODELID modelId, const HuVecF *rot) { return BoardModelRotSetV(modelId, (Vec *)rot) == 0; }
BOOL MBModelUnkSpeedSet(MBMODELID modelId, float speed) { return fn_8006DDE8(modelId, speed) == 0; }
BOOL MBMotionEndCheck(MBMODELID modelId) { return BoardModelMotionEndCheck(modelId); }
float MBMotionMaxTimeGet(MBMODELID modelId) { return BoardModelMotionMaxTimeGet(modelId); }
int MBMotionShiftIDGet(MBMODELID modelId) { return BoardModelMotionShiftIDGet(modelId); }
float MBMotionSpeedGet(MBMODELID modelId) { return BoardModelMotionSpeedGet(modelId); }
BOOL MBMotionSpeedSet(MBMODELID modelId, float speed) { return BoardModelMotionSpeedSet(modelId, speed) == 0; }
float MBMotionTimeGet(MBMODELID modelId) { return BoardModelMotionTimeGet(modelId); }
BOOL MBMotionTimeSet(MBMODELID modelId, float time) { return BoardModelMotionTimeSet(modelId, time) == 0; }

/* ---- players ------------------------------------------------------------------------------------------- */

/* MP5 MB_PLAYER_MOT_* 1-13 are MP4's board player slots 1-13 (same moves, same order); 14 (climb) MP4 has none */
static s32 Mb5PlayerMot(s32 motNo)
{
    if (motNo == MB_PLAYER_MOT_CLIMB) {
        return MB_PLAYER_MOT_RUN;
    }
    return motNo;
}

/* MP5 character move (an MP5 CHARMOT number: dir mariomot, file k = MP5 c000m1_3xx) of the player's character:
   the character's own MP5 file from mp5rt.bin (tools/mp5/make_mp5rt.py, slot = MP4 character or 8 + guest); a
   character MP5 does not have plays MP4's idle */
static u8 *mb5MotHave;

int MBPlayerMotionCreate(int playerNo, int dataNum)
{
    s32 k = dataNum & 0xFFFF;
    s32 c = GWPlayer[playerNo].character;
    s32 slot = c;
    s32 g;

    if (c >= 0 && c < 8) {
        g = CharGuestGet(c);
        if (g >= 0 && g < CHAR_GUEST_MAX) {
            slot = 8 + g;
        }
    }
    if (mb5MotHave == NULL) {
        mb5MotHave = HuDataSelHeapReadNum(MP5RT_FILE(MP5RT_CHARMOT_HAVE, 0), HU_MEMNUM_OVL, HEAP_HEAP);
    }
    if (mb5MotHave != NULL && slot >= 0 && slot < 16 && mb5MotHave[slot] && k < MP5RT_CHARMOT_PER) {
        return BoardPlayerMotionCreate(playerNo, MP5RT_FILE(MP5RT_CHARMOT(slot, k), 0));
    }
    OSReport("mp5engine: no MP5 move %d for player %d (slot %d), MP4 idle\n", k, playerNo, slot);
    return BoardPlayerMotionCreate(playerNo, DATA_MAKE_NUM(DATADIR_MARIOMOT, 0) + (c << 16));
}

int MBPlayerMotionKill(int playerNo, int motNo) { return BoardPlayerMotionKill(playerNo, motNo); }
BOOL MBPlayerMotionEndCheck(int playerNo) { return BoardPlayerMotionEndCheck(playerNo); }
float MBPlayerMotionMaxTimeGet(int playerNo) { return BoardPlayerMotionMaxTimeGet(playerNo); }
float MBPlayerMotionTimeGet(int playerNo) { return BoardPlayerMotionTimeGet(playerNo); }
void MBPlayerMotionSpeedSet(int playerNo, float speed) { BoardPlayerMotionSpeedSet(playerNo, speed); }

void MBPlayerMotionNoSet(int playerNo, int motNo, u32 attr)
{
    BoardPlayerMotionStart(playerNo, Mb5PlayerMot(motNo), attr);
}

void MBPlayerMotionNoShiftSet(int playerNo, int motNo, float start, float end, u32 attr)
{
    BoardPlayerMotionShiftSet(playerNo, Mb5PlayerMot(motNo), start, end, attr);
}

void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int seId)
{
    /* MP4's coin win / lose moves carry their voice themselves (chrman.c motion voices) */
    (void)playerNo;
    (void)motNo;
    (void)seId;
}

s16 MBPlayerModelGet(int playerNo) { return BoardPlayerModelGet(playerNo); }
void MBPlayerPosGet(int playerNo, HuVecF *pos) { BoardPlayerPosGet(playerNo, pos); }
void MBPlayerPosSetV(int playerNo, HuVecF *pos) { BoardPlayerPosSetV(playerNo, pos); }
void MBPlayerRotGet(int playerNo, HuVecF *rot) { BoardPlayerRotGet(playerNo, rot); }
void MBPlayerRotSet(int playerNo, float rotX, float rotY, float rotZ) { BoardPlayerRotSet(playerNo, rotX, rotY, rotZ); }
void MBPlayerRotSetV(int playerNo, HuVecF *rot) { BoardPlayerRotSetV(playerNo, rot); }
void MBPlayerScaleSet(int playerNo, float x, float y, float z) { BoardPlayerScaleSet(playerNo, x, y, z); }
void MBPlayerDispSet(int playerNo, BOOL dispF) { BoardModelVisibilitySet(BoardPlayerModelGet(playerNo), dispF); }
BOOL MBPlayerAliveCheck(int playerNo) { (void)playerNo; return TRUE; } /* MP5 deadF: story mode only */
int MBPlayerCoinGet(int playerNo) { return BoardPlayerCoinsGet(playerNo); }
void MBPlayerCoinAdd(int playerNo, int coinNum) { BoardPlayerCoinsAdd(playerNo, coinNum); }

/* MP5 player.c MBPlayerRotateStart: turn to endAngle (Y, degrees) the short way round in maxTime frames */
typedef struct {
    s16 playerNo;
    s16 time;
    s16 maxTime;
    float start;
    float diff;
} Mb5RotateWork;

static OMOBJ *mb5RotateObj[4];
static Mb5RotateWork mb5RotateWork[4];

static void Mb5RotateUpdate(OMOBJ *obj)
{
    Mb5RotateWork *work = &mb5RotateWork[obj->work[0]];

    if (BoardIsKill()) {
        mb5RotateObj[work->playerNo] = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    work->time++;
    BoardPlayerRotYSet(work->playerNo, work->start + work->diff * ((float)work->time / work->maxTime));
    if (work->time >= work->maxTime) {
        mb5RotateObj[work->playerNo] = NULL;
        omDelObjEx(boardObjMan, obj);
    }
}

void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime)
{
    Mb5RotateWork *work = &mb5RotateWork[playerNo];
    float angle;

    if (maxTime <= 0) {
        return;
    }
    if (mb5RotateObj[playerNo] == NULL) {
        mb5RotateObj[playerNo] = omAddObjEx(boardObjMan, 256, 0, 0, -1, Mb5RotateUpdate);
        mb5RotateObj[playerNo]->work[0] = playerNo;
    }
    work->playerNo = playerNo;
    work->time = 0;
    work->maxTime = maxTime;
    work->start = BoardPlayerRotYGet(playerNo);
    angle = fmod(endAngle - work->start, 360);
    if (angle > 180) {
        angle -= 360;
    } else if (angle < -180) {
        angle += 360;
    }
    work->diff = angle;
}

BOOL MBPlayerRotateCheck(int playerNo)
{
    return mb5RotateObj[playerNo] == NULL;
}


/* ---- spaces -------------------------------------------------------------------------------------------- */

/* MP5's MASU rows: MP4's spaces (pos, rot, scale, which MP4 moves along) with MP5's own flag, type and links */
static MASU mb5Masu[MP5_MASU_MAX];
static s32 mb5MasuNum;
static u32 mb5BranchFlag;
static MASUPLAYERHOOK mb5HatenaHook;
static MASUPLAYERHOOK mb5WalkPostHook;
static MASUPLAYERHOOK mb5WalkPreHook;

static void Mb5MasuBuild(void)
{
    s32 i, j;

    memset(mb5Masu, 0, sizeof(mb5Masu));
    mb5MasuNum = Mp5MasuNum();
    if (mb5MasuNum > BoardSpaceCountGet(0)) {
        mb5MasuNum = BoardSpaceCountGet(0);
    }
    for (i = 0; i < mb5MasuNum; i++) {
        BoardSpace *sp = BoardSpaceGet(0, i + 1);
        Mp5MasuInfo *info = Mp5MasuInfoGet(i + 1);
        MASU *masuP = &mb5Masu[i];

        masuP->pos = sp->pos;
        masuP->rot = sp->rot;
        masuP->scale = sp->scale;
        masuP->flag = info->flag;
        masuP->type = info->type;
        masuP->capsuleNo = -1;
        masuP->effNo = -1;
        masuP->linkNum = info->linkNum;
        for (j = 0; j < info->linkNum && j < MASU_LINK_MAX; j++) {
            masuP->linkTbl[j] = info->link[j];
        }
    }
}

/* MP5 branch.c: a junction never offers a way onto a space with a branch flag (or a block flag); MP4 walks its own
   links, so those links leave MP4's copy */
static void Mb5MasuRelink(void)
{
    s32 i, j;

    for (i = 0; i < mb5MasuNum; i++) {
        BoardSpace *sp = BoardSpaceGet(0, i + 1);
        MASU *masuP = &mb5Masu[i];
        s32 n = 0;

        for (j = 0; j < masuP->linkNum && n < BOARD_SPACE_LINKMAX; j++) {
            u32 flag = MBMasuFlagGet(MASU_LAYER_DEFAULT, masuP->linkTbl[j]);
            if (flag & (mb5BranchFlag | MASU_FLAG_BLOCKL | MASU_FLAG_BLOCKR)) {
                continue;
            }
            sp->link[n++] = masuP->linkTbl[j];
        }
        sp->link_cnt = n;
    }
}

void MBMasuCreate(int dataNum)
{
    (void)dataNum; /* mp5boards.c read the spaces (w6N.bin file 0 + the MP5 table); the shared MP5 rules come later */
}

MASU *MBMasuGet(int layer, int id)
{
    (void)layer;
    if (id <= 0 || id > mb5MasuNum) {
        return NULL;
    }
    return &mb5Masu[id - 1];
}

int MBMasuNumGet(int layer) { (void)layer; return mb5MasuNum; }

u32 MBMasuFlagGet(int layer, int id)
{
    MASU *masuP = MBMasuGet(layer, id);
    return masuP ? masuP->flag : MASU_FLAG_NONE;
}

int MBMasuTypeGet(int layer, int id)
{
    MASU *masuP = MBMasuGet(layer, id);
    return masuP ? masuP->type : MASU_TYPE_NONE;
}

BOOL MBMasuPosGet(int layer, int id, HuVecF *pos)
{
    MASU *masuP = MBMasuGet(layer, id);

    if (masuP == NULL) {
        return FALSE;
    }
    if (!masuP->useMtxF) {
        *pos = masuP->pos;
    } else {
        pos->x = masuP->matrix[0][3];
        pos->y = masuP->matrix[1][3];
        pos->z = masuP->matrix[2][3];
    }
    return TRUE;
}

int MBMasuFlagPosGet(int layer, u32 flag, HuVecF *pos)
{
    s32 i;

    for (i = 1; i <= mb5MasuNum; i++) {
        if ((MBMasuFlagGet(layer, i) & flag) == flag) {
            if (pos) {
                MBMasuPosGet(layer, i, pos);
            }
            return i;
        }
    }
    return MASU_NULL;
}

/* MP5 masu.c MBMasuMtxSet: a space riding a moving model (Toy Dream's bridges, the car). MP4 places players from its
   own space copy, so that moves too, and (MP5 MBPlayerPosFixSet, while the event asks for it) whoever stands there */
void MBMasuMtxSet(int masuId, Mtx matrix)
{
    MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    BoardSpace *sp = BoardSpaceGet(0, masuId);
    s32 i;

    if (masuP == NULL || sp == NULL) {
        return;
    }
    if (matrix != NULL) {
        MTXCopy(matrix, masuP->matrix);
        masuP->useMtxF = TRUE;
        sp->pos.x = matrix[0][3];
        sp->pos.y = matrix[1][3];
        sp->pos.z = matrix[2][3];
        MBPlayerPosFixSet(-1, masuId);
    } else {
        masuP->useMtxF = FALSE;
        sp->pos = masuP->pos;
    }
}

void MBBranchFlagSet(u32 flag)
{
    mb5BranchFlag |= flag;
    Mb5MasuRelink();
}

void MBBranchFlagReset(u32 flag) /* Sweet Dream thread: the cookie ways close again */
{
    mb5BranchFlag &= ~flag;
    Mb5MasuRelink();
}

u32 MBBranchFlagGet(void)
{
    return mb5BranchFlag;
}

/* MP5's space hooks on MP4's: '?' spaces (MP4 happening spaces) -> the board's hatena hook, every step -> walk post */
static s32 Mb5LandEvent(void)
{
    if (mb5HatenaHook) {
        mb5HatenaHook(GWSystem.player_curr);
    }
    return 0;
}

static s32 Mb5WalkEvent(void)
{
    s32 player = GWSystem.player_curr;
    s32 space = GWPlayer[player].space_curr;

    /* MP5 MBMasuWalkExec: passing the Star = MP5's star talk (MBMasuStarExec), not MP4's host scene */
    if (space == BoardSpaceStarGetCurr() && !GWBoardStarHiddenCheck() && BoardPlayerSizeGet(player) != 2
        && !GWPlayer[player].bowser_suit) {
        MBMasuStarExec(player, space);
        return 1;
    }
    /* MP5 MBMasuWalkExec: a capsule machine on the way hands out a capsule (Capsule Machine item style with MP5
       capsules; other Items / Item Style settings: the machine stands there and does nothing yet) */
    if (MBMasuFlagGet(MASU_LAYER_DEFAULT, space) & MASU_FLAG_CAPMACHINE) {
        if (Item5On() && GWItemStyleGet() == GW_ITEM_STYLE_CAPSULE) {
            MBCapMachineExec(player);
            return 1;
        }
        OSReport("mp5engine: capsule machine passed, Items/Item Style are not MP5 capsules + machine\n");
    }
    if (mb5WalkPostHook) {
        return mb5WalkPostHook(GWSystem.player_curr) ? 1 : 0;
    }
    return 0;
}

static s32 Mb5WalkMiniEvent(void)
{
    return 0;
}

/* ---- MP5 rules on an MP5 board (Rules = Mario Party 5): MP5's start setup and landing ------------------------
   MP5 masu.c MBMasuCreate / main.c: a new party puts the Bowser capsule on a random red space (KUPA), picks one of
   the four DK spots (GwSystem.mgEvent) and drops 6 random capsules on blue / red spaces; MBMasuWalkEndExec runs the
   space's capsule, then the space (KUPA = Bowser, DONKEY = DK, VS = VS, ?, blue, red). MP4 reloads this program
   after every minigame, so what has to last is kept with the game in GWSystem.board_data[24..31]:
   24 setup done, 25 DK spot index (255 none), 26-31 Bowser spaces (0 = none). Capsules on spaces are MP4's orb
   space list under Items rule 5 (item5.c), as MP5 keeps them in GwSystem.masuCapsule. */
#define MB5_KEEP(n) (mb5Keep->keep[n])
#define MB5_KEEP_SETUP 0
#define MB5_KEEP_DKSPOT 1
#define MB5_KEEP_KOOPA 2
#define MB5_KEEP_KOOPA_MAX 6

BOOL Mb5RulesOn(void)
{
    return GWRulesGet() == 5 ? TRUE : FALSE;
}

/* MP5 MBMasuTypeSet's MP4 half (mp5eng_core.c): a KUPA space shows as MP4's Bowser space, and so on */
void Mb5KoopaKeepSet(s32 masuId, BOOL onF)
{
    s32 i;
    s32 freeNo = -1;

    if (masuId <= 0 || masuId > 255) {
        return;
    }
    for (i = 0; i < MB5_KEEP_KOOPA_MAX; i++) {
        if (MB5_KEEP(MB5_KEEP_KOOPA + i) == masuId) {
            if (!onF) {
                MB5_KEEP(MB5_KEEP_KOOPA + i) = 0;
            }
            return;
        }
        if (MB5_KEEP(MB5_KEEP_KOOPA + i) == 0 && freeNo < 0) {
            freeNo = i;
        }
    }
    if (onF && freeNo >= 0) {
        MB5_KEEP(MB5_KEEP_KOOPA + freeNo) = masuId;
    }
}

/* board start (and after every minigame): the kept Bowser / DK spaces and the capsules on spaces again */
/* MP5 MBMasuDataRead: the DK spots (type 8) are blue spaces until DK is put on one (masuDonkeyTbl) */
static void Mb5DonkeySpotsInit(void)
{
    s32 i;

    for (i = 0; i < mb5MasuNum; i++) {
        if (mb5Masu[i].type == MASU_TYPE_DONKEY) {
            mb5Masu[i].flag |= MB5_MASU_DONKEYSPOT;
            mb5Masu[i].type = MASU_TYPE_BLUE;
        }
    }
}

static void Mb5RulesRestore(void)
{
    s32 i;

    if (!Mb5RulesOn()) {
        return;
    }
    if (Item5On()) {
        for (i = 1; i <= mb5MasuNum; i++) {
            s32 capsule = OrbMasuGet(i);
            if (capsule >= 0) {
                mb5Masu[i - 1].capsuleNo = capsule;
            }
        }
    }
    if (MB5_KEEP(MB5_KEEP_SETUP)) {
        for (i = 0; i < MB5_KEEP_KOOPA_MAX; i++) {
            s32 id = MB5_KEEP(MB5_KEEP_KOOPA + i);
            if (id > 0 && id <= mb5MasuNum) {
                MBMasuTypeSet(MASU_LAYER_DEFAULT, id, MASU_TYPE_KUPA);
                MBMasuCapsuleSet(MASU_LAYER_DEFAULT, id, CAPSULE_KOOPA);
            }
        }
        Mb5SystemX()->mgEvent = MB5_KEEP(MB5_KEEP_DKSPOT);
        if (MB5_KEEP(MB5_KEEP_DKSPOT) != 255 && MB5_KEEP(MB5_KEEP_SETUP) >= 2) {
            MBMasuDonkeySet(MB5_KEEP(MB5_KEEP_DKSPOT));
        }
    }
}

/* MP5 masu.c (new party): the DK spot pick and the Bowser capsule; the opening (start.c boardStartStarHook) shows
   the DK spot and drops the 6 capsules */
static void Mb5RulesSetup(void)
{
    s32 i;
    s32 dkNum = 0;

    if (!Mb5RulesOn() || MB5_KEEP(MB5_KEEP_SETUP) || !GWPartyFGet()) {
        return;
    }
    for (i = 0; i < MB5_KEEP_KOOPA_MAX; i++) {
        MB5_KEEP(MB5_KEEP_KOOPA + i) = 0;
    }
    for (i = 0; i < mb5MasuNum; i++) {
        if (mb5Masu[i].flag & MB5_MASU_DONKEYSPOT) {
            dkNum++;
        }
    }
    MB5_KEEP(MB5_KEEP_DKSPOT) = dkNum ? frandmod(dkNum) : 255;
    Mb5SystemX()->mgEvent = MB5_KEEP(MB5_KEEP_DKSPOT);
    MBCapsuleBowserAdd();
    MB5_KEEP(MB5_KEEP_SETUP) = 1;
}

static void Mb5StartIntro(void)
{
    if (Mb5RulesOn() && MB5_KEEP(MB5_KEEP_SETUP) == 1) {
        BoardStarShowNext(-1);
        if (MB5_KEEP(MB5_KEEP_DKSPOT) != 255) {
            MBDonkeyOpeningExec(); /* DK shows his spot (capmain.c MBCapsuleDonkeyExec, donkeyOpeningF) */
        }
        MBCapsuleOpeningAdd(6);
        MB5_KEEP(MB5_KEEP_SETUP) = 2;
        return;
    }
    BoardStarShowNext(-1);
}

static BOOL Mb5LandPre(s32 player, s32 space)
{
    MASU *masuP;
    s32 capsule;

    if (!Mb5RulesOn() || BoardSpaceTypeGet(0, space) == 8) {
        return FALSE; /* MP4's star space keeps MP4's star (the star scene) */
    }
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, space);
    if (masuP == NULL) {
        return FALSE;
    }
    if (masuP->type == MASU_TYPE_KUPA && BowserModeIsActive()) {
        return FALSE; /* space.c counts and plays it: Bowser Mode has its own Bowser */
    }
    switch (masuP->type) {
        case MASU_TYPE_BLUE:
        case MASU_TYPE_STAR:
            if (++GWPlayer[player].blue_count > 99) GWPlayer[player].blue_count = 99;
            break;
        case MASU_TYPE_RED:
            if (++GWPlayer[player].red_count > 99) GWPlayer[player].red_count = 99;
            break;
        case MASU_TYPE_KUPA:
            if (++GWPlayer[player].bowser_count > 99) GWPlayer[player].bowser_count = 99;
            break;
        case MASU_TYPE_HATENA:
        case MASU_TYPE_BLANKHATENA:
            if (++GWPlayer[player].question_count > 99) GWPlayer[player].question_count = 99;
            break;
        case MASU_TYPE_DONKEY:
            if (++Mb5PlayerX(player)->donkeyMasuNum > 99) Mb5PlayerX(player)->donkeyMasuNum = 99;
            break;
    }
    capsule = masuP->capsuleNo;
    if (masuP->type != MASU_TYPE_KUPA && masuP->type != MASU_TYPE_DONKEY && capsule >= 0 && (Item5On() || capsule >= CAPSULE_DONKEY)) {
        MBCapsuleExec(player, capsule, FALSE, FALSE);
        MB3MiracleGetExec(player);
    }
    switch (masuP->type) {
        case MASU_TYPE_BLUE:
        case MASU_TYPE_STAR:
            BoardLandBlueExec(player, space);
            break;
        case MASU_TYPE_RED:
            BoardLandRedExec(player, space);
            break;
        case MASU_TYPE_KUPA:
            MBKupaExec(player);
            GWPlayer[player].color = 2;
            break;
        case MASU_TYPE_HATENA:
        case MASU_TYPE_BLANKHATENA:
            HuAudFXPlay(842);
            omVibrate(player, 12, 4, 2);
            Mb5LandEvent();
            GWPlayer[player].color = 3;
            break;
        case MASU_TYPE_DONKEY:
            MBDonkeyExec(player);
            GWPlayer[player].color = 3;
            break;
        case MASU_TYPE_VS:
            MBVsMgExec(player);
            GWPlayer[player].color = 3;
            break;
        default:
            break;
    }
    return TRUE;
}

void MBMasuHatenaHookSet(MASUPLAYERHOOK hook) { mb5HatenaHook = hook; }
void MBMasuWalkPostHookSet(MASUPLAYERHOOK hook) { mb5WalkPostHook = hook; }
void MBMasuWalkPreHookSet(MASUPLAYERHOOK hook) { mb5WalkPreHook = hook; } /* MP4 has no step-before hook yet */

/* ---- camera -------------------------------------------------------------------------------------------- */

static MBCAMERA mb5CameraDummy; /* MP5 code only takes the pointer (MP4's camera is BoardCameraData) */

/* MP5 code reads the camera's pos / up / target / fov (MB3Dto2D ...): MP4's, copied in each time */
MBCAMERA *MBCameraGet(void)
{
    mb5CameraDummy.fov = boardCamera.fov;
    mb5CameraDummy.near = boardCamera.nnear;
    mb5CameraDummy.far = boardCamera.ffar;
    mb5CameraDummy.aspect = boardCamera.aspect;
    mb5CameraDummy.pos = boardCamera.pos;
    mb5CameraDummy.up = boardCamera.up;
    mb5CameraDummy.target = boardCamera.target;
    mb5CameraDummy.offset = boardCamera.offset;
    mb5CameraDummy.rot = boardCamera.rot;
    mb5CameraDummy.zoom = boardCamera.zoom;
    mb5CameraDummy.skipF = boardCamera.moving;
    return &mb5CameraDummy;
}
void MBCameraFocusPlayerSet(int playerNo) /* MP5: -1 = stop following (camera stays put) */
{
    if (playerNo >= 0) {
        BoardCameraTargetPlayerSet(playerNo);
    } else {
        BoardCameraTargetModelSet(-1);
    }
}
void MBCameraFocusMasuSet(int masuId) /* -1: stop following, like MBCameraFocusPlayerSet */
{
    if (masuId >= 0) {
        BoardCameraTargetSpaceSet(masuId);
    } else {
        BoardCameraTargetModelSet(-1);
    }
}
void MBCameraMotionWait(void) { BoardCameraMotionWait(); }
void MBCameraQuakeSet(int maxTime, float power) { BoardCameraQuakeSet(maxTime, power); }
void MBCameraRotGet(HuVecF *rot) { BoardCameraRotGet(rot); }
float MBCameraZoomGet(void) { return BoardCameraZoomGet(); }
void MBCameraSkipSet(BOOL skipF) { BoardCameraMoveSet(skipF); } /* MP5 skipF = smooth follow, MP4 "moving" */

void MBCameraModelViewSet(MBMODELID modelId, const HuVecF *rot, const HuVecF *offset, float zoom, float fov, s16 maxTime)
{
    BoardCameraMotionStartEx(modelId, (Vec *)rot, (Vec *)offset, zoom < 0 ? -1 : zoom, fov < 0 ? -1 : fov, maxTime);
}

void MBCameraMasuViewSet(s16 masuId, const HuVecF *rot, const HuVecF *offset, float zoom, float fov, s16 maxTime)
{
    Vec pos;

    BoardCameraMotionStartEx(-1, (Vec *)rot, (Vec *)offset, zoom < 0 ? -1 : zoom, fov < 0 ? -1 : fov, maxTime);
    if (masuId != MASU_NULL && MBMasuPosGet(MASU_LAYER_DEFAULT, masuId, &pos)) {
        BoardCameraTargetSpaceSet(masuId);
        if (offset) {
            BoardCameraOffsetSet(offset->x, offset->y, offset->z);
            VECAdd(&pos, (Vec *)offset, &pos);
        }
        boardCamera.focus.target_end = pos;
    }
}

/* the board start view and the map view (MP5 opening.c / scroll.c); MP4 keeps its own views for now */
static HuVecF mb5OpeningRot, mb5OpeningPos, mb5MapRot, mb5MapPos;
static float mb5OpeningZoom = -1, mb5MapZoom = -1;

void MBOpeningViewSet(HuVecF *rot, HuVecF *pos, float zoom)
{
    if (rot) mb5OpeningRot = *rot;
    if (pos) mb5OpeningPos = *pos;
    if (zoom >= 0) mb5OpeningZoom = zoom;
}

void MBMapViewCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom)
{
    if (rot) mb5MapRot = *rot;
    if (pos) mb5MapPos = *pos;
    if (zoom >= 0) mb5MapZoom = zoom;
}

void MBScrollInit(unsigned int dataNum, float zoom, float posZ)
{
    (void)dataNum; /* the scroll collision model: MP4's map view has none */
    mb5MapZoom = zoom;
    mb5MapPos.x = mb5MapPos.y = 0;
    mb5MapPos.z = posZ;
    mb5MapRot.x = -78;
    mb5MapRot.y = mb5MapRot.z = 0;
}

void MBScrollExec(int playerNo)
{
    BoardViewMapExec(playerNo);
}

/* ---- board ------------------------------------------------------------------------------------------- */

BOOL MBKillCheck(void) { return BoardIsKill(); }
void MBLightHookSet(MBLIGHTHOOK setHook, MBLIGHTHOOK resetHook) { BoardLightHookSet(setHook, resetHook); }
void MBStatusDispSetAll(BOOL dispF) { BoardStatusShowSetAll(dispF); }

/* ---- windows ------------------------------------------------------------------------------------------- */

/* MP5 message (dir << 16 | number) out of mp5rt.bin 2000 + dir (messdata_eng.bin's dir as it is), in MP4 words: the
   codes are MP4's own (0x10 space, 0x0A line, 0x0F choice, 0xFF wait ...); MP5 starts each line with four spaces,
   MP4 windows do not */
static char mb5MesBuf[2][1024];
static s32 mb5MesBufNo;


char *Mb5MesGet(u32 mess);

char *Mb5MesText(u32 mess)
{
    return Mb5MesGet(mess);
}

char *Mb5MesGet(u32 mess) /* public: mp5eng_<board>.c insert windows use it */
{
    u8 *dirData;
    u8 *src;
    char *dst = mb5MesBuf[mb5MesBufNo ^= 1];
    s32 dir = mess >> 16;
    s32 no = mess & 0xFFFF;
    s32 n = 0;
    BOOL lineStart = TRUE;
    s32 sp = 0;

    dst[0] = 0;
    dirData = HuDataSelHeapReadNum(MP5RT_FILE(MP5RT_MES, dir), HU_MEMNUM_OVL, HEAP_HEAP);
    if (dirData == NULL || (u32)no >= PpcLoadBe32(dirData)) {
        OSReport("mp5engine: no MP5 message %08x\n", mess);
        if (dirData) {
            HuDataClose(dirData);
        }
        return dst;
    }
    src = dirData + 4 + PpcLoadBe32(dirData + 4 + no * 4) + 4; /* after the window size word */
    while (*src && n < (s32)sizeof(mb5MesBuf[0]) - 1) {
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

void Mb5WinOpened(void); /* mp5eng_core.c */
void Mb5GuideScreenMdlSet(MBMODELID mdlId);

/* MP5 window types are talk / event / choice windows: all of them MP4's board talk window (type 2, as item5use.c) */
int MBWinCreate(int type, u32 mess, int speakerNo)
{
    (void)type;
    (void)speakerNo; /* MP5 speakers (the guides' faces): not in MP4's portraits yet */
    BoardWinCreate(2, PPC_MES_PTR(Mb5MesGet(mess)), -1);
    Mb5WinOpened();
    return 0;
}

int MBWinCreateChoice(int type, u32 mess, int speakerNo, int choiceNo)
{
    (void)type;
    (void)speakerNo;
    BoardWinCreateChoice(2, PPC_MES_PTR(Mb5MesGet(mess)), -1, choiceNo);
    Mb5WinOpened();
    return 0;
}

void MBTopWinAttrSet(u32 attr) { BoardWinAttrSet(attr); }
void MBTopWinWait(void) { BoardWinWait(); }
void MBTopWinKill(void) { BoardWinKill(); }
int MBWinLastChoiceGet(void) { return BoardWinChoiceGet(); }
void MBComChoiceSetUp(void) { BoardComKeySetUp(); }
void MBComChoiceSetDown(void) { BoardComKeySetDown(); }

/* ---- guides (MP5 guide.c: Chorl, Nerl, Terl, Nirl) ------------------------------------------------------- */

static const int mb5GuideFileTbl[MB_GUIDE_MAX][5] = {
    { GUIDE_HSF_chorl, GUIDE_HSF_chorlMot1, GUIDE_HSF_chorlMot2, GUIDE_HSF_chorlMot3, HU_DATANUM_NONE },
    { GUIDE_HSF_nerl, GUIDE_HSF_nerlMot1, GUIDE_HSF_nerlMot2, GUIDE_HSF_nerlMot3, HU_DATANUM_NONE },
    { GUIDE_HSF_terl, GUIDE_HSF_terlMot1, GUIDE_HSF_terlMot2, GUIDE_HSF_terlMot3, HU_DATANUM_NONE },
    { GUIDE_HSF_nirl, GUIDE_HSF_nirlMot1, GUIDE_HSF_nirlMot2, GUIDE_HSF_nirlMot3, HU_DATANUM_NONE },
};

static MBMODELID mb5GuideMdl = MB_MODEL_NONE; /* the last MBGuideCreateFlag guide, for MBGuideKill */

MBMODELID MBGuideCreateFlag(int guideNo, const HuVecF *pos, BOOL screenF, BOOL effInF, BOOL effOutF, BOOL modelOffF)
{
    MBMODELID mdlId;
    Vec posModel;

    (void)effInF; /* the guide's appear / leave puff (MP5 effect.c): to come */
    (void)effOutF;
    if (modelOffF || guideNo < 0 || guideNo >= MB_GUIDE_MAX) {
        return MB_MODEL_NONE;
    }
    mdlId = MBModelCreate(mb5GuideFileTbl[guideNo][0], &mb5GuideFileTbl[guideNo][1], FALSE);
    if (pos == NULL) {
        BoardModelPosSet(mdlId, 0, 0, 0);
    } else if (screenF) {
        posModel = *(Vec *)pos;
        Hu3D2Dto3D(&posModel, 1, &posModel);
        BoardModelPosSetV(mdlId, &posModel);
    } else {
        BoardModelPosSetV(mdlId, (Vec *)pos);
    }
    if (screenF) {
        BoardModelScaleSet(mdlId, 1, 1, 1);
    } else {
        BoardModelScaleSet(mdlId, 1.5f, 1.5f, 1.5f);
    }
    BoardModelMotionStart(mdlId, 1, HU3D_MOTATTR_LOOP);
    BoardModelRotSet(mdlId, 0, 0, 0);
    mb5GuideMdl = mdlId;
    if (screenF) {
        Mb5GuideScreenMdlSet(mdlId);
    }
    return mdlId;
}

void MBGuideEnd(MBMODELID modelId)
{
    if (modelId >= 0) {
        BoardModelKill(modelId);
        if (modelId == mb5GuideMdl) {
            mb5GuideMdl = MB_MODEL_NONE;
        }
    }
}

void MBGuideKill(void) /* MP5: kills the guide made last */
{
    if (mb5GuideMdl >= 0) {
        BoardModelKill(mb5GuideMdl);
        mb5GuideMdl = MB_MODEL_NONE;
    }
}

/* ---- sounds (MP5 board audio.c, the sound-effect half) ------------------------------------------------ */

#define MB5_AUDFX_MAX 32

typedef struct {
    s32 seId;
    s32 seNo;
    int *fxRef;
} Mb5AudFx;

static Mb5AudFx mb5AudFx[MB5_AUDFX_MAX];
static OMOBJ *mb5AudFxObj;

int MBAudFXPlay(s16 seId)
{
    return HuAudMp5FXPlay(seId);
}

int MBAudFXEmiterCreate(int seId, Vec *pos, BOOL multiF)
{
    s32 i;
    s32 seNo;

    if (!multiF) {
        for (i = 0; i < MB5_AUDFX_MAX; i++) {
            if (mb5AudFx[i].seId == seId) {
                return -1;
            }
        }
    }
    for (i = 0; i < MB5_AUDFX_MAX; i++) {
        if (mb5AudFx[i].seId == -1) {
            break;
        }
    }
    if (i >= MB5_AUDFX_MAX) {
        return -1;
    }
    seNo = HuAudMp5FXEmiterPlay(seId, pos);
    if (seNo < 0) {
        return -1;
    }
    mb5AudFx[i].seId = seId;
    mb5AudFx[i].seNo = seNo;
    mb5AudFx[i].fxRef = NULL;
    return seNo;
}

void MBAudFXEmiterUpdate(int seNo, Vec *pos)
{
    if (seNo >= 0) {
        HuAudFXEmiterUpDate(seNo, pos);
    }
}

void MBAudFXKill(int seNo)
{
    s32 i;

    for (i = 0; i < MB5_AUDFX_MAX; i++) {
        if (mb5AudFx[i].seNo == seNo) {
            mb5AudFx[i].seId = mb5AudFx[i].seNo = -1;
            HuAudFXFadeOut(seNo, 1000);
            return;
        }
    }
}

void MBAudFXRefSet(int seId, int *fxRef)
{
    s32 i;

    for (i = 0; i < MB5_AUDFX_MAX; i++) {
        if (mb5AudFx[i].seId == seId) {
            mb5AudFx[i].fxRef = fxRef;
            return;
        }
    }
}

/* finished sounds leave the list (and their owner's copy of the number, MBAudFXRefSet) */
static void Mb5AudFxUpdate(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < MB5_AUDFX_MAX; i++) {
        if (mb5AudFx[i].seNo >= 0 && HuAudFXStatusGet(mb5AudFx[i].seNo) == 0) {
            if (mb5AudFx[i].fxRef) {
                *mb5AudFx[i].fxRef = -1;
            }
            mb5AudFx[i].seId = mb5AudFx[i].seNo = -1;
        }
    }
    if (BoardIsKill()) {
        mb5AudFxObj = NULL;
        omDelObjEx(boardObjMan, obj);
    }
}

static void Mb5AudFxInit(void)
{
    s32 i;

    for (i = 0; i < MB5_AUDFX_MAX; i++) {
        mb5AudFx[i].seId = mb5AudFx[i].seNo = -1;
        mb5AudFx[i].fxRef = NULL;
    }
    mb5AudFxObj = omAddObjEx(boardObjMan, 8193, 0, 0, -1, Mb5AudFxUpdate);
}

static void Mb5AudFxClose(void)
{
    s32 i;

    for (i = 0; i < MB5_AUDFX_MAX; i++) {
        if (mb5AudFx[i].seNo >= 0) {
            MBAudFXKill(mb5AudFx[i].seNo);
        }
    }
    if (mb5AudFxObj) {
        omDelObjEx(boardObjMan, mb5AudFxObj);
        mb5AudFxObj = NULL;
    }
}

/* ---- the board's start and end (MP5 main.c MBObjectSetup / its kill) --------------------------------------- */

void Mb5BoardCreate(int boardNo, MBCREATEHOOK createHook)
{
    s32 i;

    (void)boardNo;
    Mb5KeepInit();
    mb5BranchFlag = MASU_FLAG_NONE;
    mb5GuideMdl = MB_MODEL_NONE;
    Mb5GuideScreenMdlSet(MB_MODEL_NONE);
    mb5HatenaHook = mb5WalkPostHook = mb5WalkPreHook = NULL;
    MBMasuPathCheckHookSet(NULL);
    MBPlayerPosFixFlagSet(FALSE);
    mb5MotHave = NULL;
    for (i = 0; i < 4; i++) {
        mb5RotateObj[i] = NULL;
    }
    Mb5MasuBuild();
    Mb5MasuRelink();
    BoardSpaceAttrSet(0, MP5_SPACE_HIDDEN);
    Mb5AudFxInit();
    MBCapsuleObjInit();
    MBCapMachineInit();
    MBCapMachineCreateAll();
    MBCoinInit();
    MBSaiInit();
    {
        s32 starNum = 0;
        for (i = 0; i < mb5MasuNum; i++) {
            if (mb5Masu[i].type == MASU_TYPE_STAR) {
                starNum++;
            }
        }
        BoardSpaceStarSlotNumSet(starNum ? starNum : 8);
    }
    Mb5DonkeySpotsInit();
    Mb5RulesSetup();
    Mb5RulesRestore();
    boardStartStarHook = Mb5StartIntro;
    BoardLandPreHookSet(Mb5LandPre);
    Mb5MgReturnHookSet(TRUE);
    BoardSpaceLandEventFuncSet(Mb5LandEvent);
    BoardSpaceWalkEventFuncSet(Mb5WalkEvent);
    BoardSpaceWalkMiniEventFuncSet(Mb5WalkMiniEvent);
    if (createHook) {
        createHook();
    }
}

void Mb5BoardDestroy(MBKILLHOOK killHook)
{
    if (killHook) {
        killHook();
    }
    MBSaiClose();
    MBCapMachineClose();
    MBCoinClose();
    Mb5AudFxClose();
    boardStartStarHook = NULL;
    BoardLandPreHookSet(NULL);
    Mb5MgReturnHookSet(FALSE);
    BoardSpaceStarSlotNumSet(8);
    BoardSpaceAttrReset(0, MP5_SPACE_HIDDEN); /* main.dol keeps the hide mask over boards */
    if (mb5MotHave) {
        HuDataClose(mb5MotHave);
        mb5MotHave = NULL;
    }
}
