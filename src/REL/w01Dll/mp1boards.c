/* The eight Mario Party 1 boards (GW_BOARD_CUSTOM 19-26, data/w41.bin - w48.bin): one Create / Destroy per board,
   each in its own file (MP1 thread 12-20). Boards are added here as they are ported; the build waits for all eight. */
#include "game/board/mp1board.h"
#include "game/bowser_mode.h"
#include "game/audio.h"
#include "game/board/audio.h"
#include "game/gamework_data.h"
#include "game/board/space.h"
#include "game/board/main.h"
#include "game/flag.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/window.h"
#include "game/board/item3.h" /* M3G_* text glyphs */
#include "game/board/view.h"
#include "game/board/star.h"
#include "game/window.h"
#include "game/gamework.h"
#include "game/process.h"
#include "ext_math.h"
#include "stdio.h"
#include "string.h"
#include "game/pad.h"
#include "game/data.h"
#include "game/sprite.h"
#include "game/chrman.h"
#include "dolphin/os.h"
#include "game/board/mp1mg.h" /* MP1 minigames thread: Mp1MgSpaceStart, Mp1BowserMgStart, Mp1MgResultTake */
#include "game/board/battle.h"
#include "game/board/ui.h"
#include "game/wipe.h"

void Mp1DkCreate(void); /* mp1dk.c DK's Jungle Adventure (MP1 board overlay 0x36) */
void Mp1DkDestroy(void);
void Mp1PeachCreate(void); /* mp1peach.c Peach's Birthday Cake (overlay 0x37) */
void Mp1PeachDestroy(void);
void Mp1YoshiCreate(void); /* mp1yoshi.c Yoshi's Tropical Island (overlay 0x38) */
void Mp1YoshiDestroy(void);
void Mp1WarioCreate(void); /* mp1wario.c Wario's Battle Canyon (overlay 0x39) */
void Mp1WarioDestroy(void);
void Mp1LuigiCreate(void); /* mp1luigi.c Luigi's Engine Room (overlay 0x3A) */
void Mp1LuigiDestroy(void);
void Mp1MarioCreate(void); /* mp1mario.c Mario's Rainbow Castle (overlay 0x3B) */
void Mp1MarioDestroy(void);
void Mp1MagmaCreate(void); /* mp1magma.c Bowser's Magma Mountain (overlay 0x3C) */
void Mp1MagmaDestroy(void);
void Mp1EternalCreate(void); /* mp1eternal.c Eternal Star (overlay 0x3D) */
void Mp1EternalDestroy(void);

typedef struct {
    void (*create)(void);
    void (*destroy)(void);
} Mp1BoardFuncs;

static const Mp1BoardFuncs mp1BoardFuncs[GW_BOARD_CUSTOM_MP1_LAST - GW_BOARD_CUSTOM_MP1_FIRST + 1] = {
    { Mp1DkCreate, Mp1DkDestroy },
    { Mp1PeachCreate, Mp1PeachDestroy },
    { Mp1YoshiCreate, Mp1YoshiDestroy },
    { Mp1WarioCreate, Mp1WarioDestroy },
    { Mp1LuigiCreate, Mp1LuigiDestroy },
    { Mp1MarioCreate, Mp1MarioDestroy },
    { Mp1MagmaCreate, Mp1MagmaDestroy },
    { Mp1EternalCreate, Mp1EternalDestroy },
};

static s32 Mp1MgReturn(s32 player);
static void Mp1PlacesKill(void);
static void Mp1BowserSceneLeave(s32 player);
static s32 mp1MusDepth;

void Mp1BoardsCreate(void)
{
    const Mp1BoardFuncs *f = &mp1BoardFuncs[GWBoardCustomGet() - GW_BOARD_CUSTOM_MP1_FIRST];

    if (f->create == NULL) {
        OSReport("mp1boards: board %d is not ported yet\n", GWBoardCustomGet());
        return;
    }
    f->create();
    Mp1StarTypesApply(); /* Reapply Chance Time icons on former star spots after every minigame reload */
    boardMgReturnHook = Mp1MgReturn;
    mp1MusDepth = 0;
    /* sounds: the Items rule bank (MP1 items = entry 302 ...), then the board's own MP1 bank in the second slot
       (MP7X entry 154 DK .. 161 Eternal Star, mp1-port/tools/mk_mp1board_snd.py), like the MP3 boards */
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(154 + GWBoardCustomGet() - GW_BOARD_CUSTOM_MP1_FIRST);
}

void Mp1BoardsDestroy(void)
{
    const Mp1BoardFuncs *f = &mp1BoardFuncs[GWBoardCustomGet() - GW_BOARD_CUSTOM_MP1_FIRST];

    boardMgReturnHook = NULL;
    BowserModeStarMovedHookSet(NULL);
    mp1StarBuyDirHook = NULL;
    mp1StarSceneHook = NULL;
    mp1BooDirHook = NULL;
    Mp1ToadKill();
    Mp1PlacesKill();
    if (f->destroy != NULL) {
        f->destroy();
    }
}

/* ---- MP1 board models (make_w4n.py models(): file MP1_FILE_MODELS = 'MP1M' u32 n; n x {u32 id (MBModelCreate
   table row, or dir << 16 | file), u16 file, u16 motions, f32 scale}) ---- */
typedef struct {
    u32 id;
    u16 file;
    u16 mots;
    float scale;
} Mp1ModelRow;

static Mp1ModelRow *Mp1ModelRowGet(s32 id)
{
    static u32 *tbl;
    static s32 tblBoard = -1;
    Mp1ModelRow *row;
    u32 n, i;

    if (tblBoard != GWBoardCustomGet()) {
        tbl = NULL;
        tblBoard = GWBoardCustomGet();
        if (HuDataDirFileCountGet(DATA_MAKE_NUM(DATADIR_W01, 0)) > MP1_FILE_MODELS) {
            tbl = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, MP1_FILE_MODELS), HU_MEMNUM_OVL, HEAP_HEAP);
        }
        if (tbl == NULL || PpcLoadBe32(&tbl[0]) != 0x4D50314DU) {
            OSReport("mp1: board file %d has no model table\n", MP1_FILE_MODELS);
            tbl = NULL;
        } else {
            tbl[0] = 0x4D50314DU;
            tbl[1] = PpcLoadBe32(&tbl[1]);
            row = (Mp1ModelRow *)&tbl[2];
            for (i = 0; i < tbl[1]; i++) {
                row[i].id = PpcLoadBe32(&row[i].id);
                row[i].file = PpcLoadBe16(&row[i].file);
                row[i].mots = PpcLoadBe16(&row[i].mots);
                row[i].scale = PpcLoadBeF32(&row[i].scale);
            }
        }
    }
    if (tbl == NULL) {
        return NULL;
    }
    n = tbl[1];
    row = (Mp1ModelRow *)&tbl[2];
    for (i = 0; i < n; i++) {
        if (row[i].id == id) {
            return &row[i];
        }
    }
    return NULL;
}

s32 Mp1ModelMotCount(s32 id)
{
    Mp1ModelRow *row = Mp1ModelRowGet(id);

    return row ? row->mots : 0;
}

s16 Mp1ModelCreate(s32 id)
{
    Mp1ModelRow *row = Mp1ModelRowGet(id);
    s32 mot[9];
    s32 i;
    s16 mdl;

    if (row == NULL) {
        OSReport("mp1: model 0x%02X is not in this board's file\n", id);
        return -1;
    }
    for (i = 0; i < row->mots && i < 8; i++) {
        mot[i] = DATA_MAKE_NUM(DATADIR_W01, row->file + 1 + i);
    }
    mot[i] = -1;
    mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_W01, row->file), row->mots ? mot : NULL, 0);
    if (mdl >= 0 && row->scale > 0.0f) {
        BoardModelScaleSet(mdl, row->scale, row->scale, row->scale);
    }
    return mdl;
}

s16 Mp1ModelAt(s32 id, s32 space, float yaw)
{
    s16 mdl = Mp1ModelCreate(id);
    Vec pos;

    if (mdl < 0) {
        return mdl;
    }
    BoardSpacePosGet(0, space, &pos);
    BoardModelPosSetV(mdl, &pos);
    BoardModelRotYSet(mdl, yaw);
    return mdl;
}

/* ---- star spots, shared by all eight boards (each overlay carries its own copy of this code) ---- */
static const Mp1StarDef *mp1Star;

#define MP4(mp1) ((mp1) + 1)
#define MP4TYPE_BLUE 1
#define MP4TYPE_STAR 8

static void Mp1StarMoved(s32 slot);

void Mp1StarInit(const Mp1StarDef *def)
{
    s32 i;

    mp1Star = def;
    BowserModeStarMovedHookSet(def ? Mp1StarMoved : NULL);
    if (MP1_FLAGS & MP1_FLAG_INIT) {
        return;
    }
    MP1_FLAGS = MP1_FLAG_INIT;
    MP1_STAR_CUR = 0;
    if (def == NULL) {
        return; /* one fixed star (Peach's Birthday Cake) */
    }
    for (i = 0; i < MP1_STAR_NUM; i++) {
        MP1_STAR_ORDER(i) = def->order[i];
        MP1_STAR_KEEP(i) = def->keep[i];
    }
}

/* func_800F663C: 30 random swaps; a spot never moves before the place its 'keep' value names */
static void Mp1StarShuffle(void)
{
    s32 i, a, b, t;

    if (mp1Star != NULL && mp1Star->preset != NULL) { /* Magma func_800F663C: preset[rand8() % n] */
        a = BoardRandMod(256) % mp1Star->presetNum;
        for (i = 0; i < MP1_STAR_NUM; i++) {
            MP1_STAR_ORDER(i) = mp1Star->preset[a][i];
        }
        return;
    }

    for (i = 0; i < 30; i++) {
        a = BoardRandMod(7);
        b = BoardRandMod(7);
        if (a == b || a < MP1_STAR_KEEP(b) || b < MP1_STAR_KEEP(a)) {
            continue;
        }
        t = MP1_STAR_ORDER(a);
        MP1_STAR_ORDER(a) = MP1_STAR_ORDER(b);
        MP1_STAR_ORDER(b) = t;
        t = MP1_STAR_KEEP(a);
        MP1_STAR_KEEP(a) = MP1_STAR_KEEP(b);
        MP1_STAR_KEEP(b) = t;
    }
}

/* Entrypoint1 shuffles once; func_800F67A4 moves on after a purchase: after the 7th spot flag 0x44 is set and the
   order is drawn again, never starting where the last star was */
s32 Mp1StarNext(s32 placed)
{
    s32 last;

    if (!(MP1_FLAGS & MP1_FLAG_SHUFFLED)) {
        Mp1StarShuffle();
        MP1_STAR_CUR = 0;
        MP1_FLAGS |= MP1_FLAG_SHUFFLED;
        return MP1_STAR_ORDER(0);
    }
    if (placed && ++MP1_STAR_CUR >= MP1_STAR_NUM) {
        last = MP1_STAR_ORDER(6);
        MP1_STAR_CUR = 0;
        MP1_FLAGS |= MP1_FLAG_ALLUSED;
        Mp1StarShuffle();
        if (last == MP1_STAR_ORDER(0)) {
            MP1_STAR_ORDER(0) = MP1_STAR_ORDER(6);
            MP1_STAR_ORDER(6) = last;
        }
    }
    return MP1_STAR_ORDER(MP1_STAR_CUR);
}

/* Bowser Mode's Star Shuffle: Bowser put the Star on another spot. That spot trades places with the one the
   order was at, so every spot still gets its turn. */
static void Mp1StarMoved(s32 slot)
{
    s32 i, t;

    if (!(MP1_FLAGS & MP1_FLAG_SHUFFLED)) {
        return;
    }
    for (i = 0; i < MP1_STAR_NUM; i++) {
        if (MP1_STAR_ORDER(i) != slot) {
            continue;
        }
        MP1_STAR_ORDER(i) = MP1_STAR_ORDER(MP1_STAR_CUR);
        MP1_STAR_ORDER(MP1_STAR_CUR) = slot;
        t = MP1_STAR_KEEP(i);
        MP1_STAR_KEEP(i) = MP1_STAR_KEEP(MP1_STAR_CUR);
        MP1_STAR_KEEP(MP1_STAR_CUR) = t;
        break;
    }
    Mp1StarTypesApply();
}

static s32 Mp1StarUsedNum(void)
{
    return (MP1_FLAGS & MP1_FLAG_ALLUSED) ? MP1_STAR_NUM : MP1_STAR_CUR;
}

/* func_800F6830: every spot blue, the ones the star has left Chance spaces (MP1 type 6), the star's own spot is
   Mario Party 4's star space (type 8, space.c BoardSpaceStarSetIndex) */
/* Toad (model 0x3A) stands by the current star spot, on its host space (make_w4n star=/toad= link, flag
   0x04000000); MP1 creates one per spot (DK D_800F9928) and shows the current one */
static s16 mp1ToadMdl = -1;

static void Mp1ToadUpdate(void)
{
    BoardSpace *sp;
    s32 i, host = -1;

    if (mp1Star == NULL || !(MP1_FLAGS & MP1_FLAG_SHUFFLED)) {
        return;
    }
    sp = BoardSpaceGet(0, MP4(mp1Star->space[MP1_STAR_ORDER(MP1_STAR_CUR)]));
    for (i = 0; sp != NULL && i < sp->link_cnt; i++) {
        if (BoardSpaceFlagGet(0, sp->link[i]) & 0x04000000) {
            host = sp->link[i];
        }
    }
    if (mp1ToadMdl < 0) {
        mp1ToadMdl = Mp1ModelCreate(0x3A);
    }
    if (mp1ToadMdl < 0) {
        return;
    }
    if (host < 0) {
        BoardModelVisibilitySet(mp1ToadMdl, FALSE);
        return;
    }
    {
        Vec pos;

        BoardSpacePosGet(0, host, &pos);
        BoardModelPosSetV(mp1ToadMdl, &pos);
        BoardModelVisibilitySet(mp1ToadMdl, TRUE);
    }
}

#define MP1_PLACE_MAX 32
static s16 mp1PlaceMdl[MP1_PLACE_MAX];
static s32 mp1PlaceNum;

void Mp1PlacesCreate(const Mp1Place *tbl, s32 num)
{
    Vec pos, at;
    s16 mdl;
    s32 i;

    for (i = 0; i < num && mp1PlaceNum < MP1_PLACE_MAX; i++) {
        mdl = Mp1ModelCreate(tbl[i].id);
        if (mdl < 0) {
            continue;
        }
        BoardSpacePosGet(0, MP4(tbl[i].space), &pos);
        if (tbl[i].face >= 0) {
            BoardSpacePosGet(0, MP4(tbl[i].face), &at);
            BoardModelRotYSet(mdl, Mp1AngleTo(&pos, &at));
        }
        pos.y += tbl[i].lift;
        BoardModelPosSetV(mdl, &pos);
        if (tbl[i].scale != 1.0f) {
            BoardModelScaleSet(mdl, tbl[i].scale, tbl[i].scale, tbl[i].scale);
        }
        mp1PlaceMdl[mp1PlaceNum++] = mdl;
    }
}

static void Mp1PlacesKill(void)
{
    while (mp1PlaceNum > 0) {
        BoardModelKill(mp1PlaceMdl[--mp1PlaceNum]);
    }
}

void Mp1ToadKill(void)
{
    if (mp1ToadMdl >= 0) {
        BoardModelKill(mp1ToadMdl);
        mp1ToadMdl = -1;
    }
}

void Mp1StarTypesApply(void)
{
    s32 i, sp;

    if (mp1Star == NULL || !(MP1_FLAGS & MP1_FLAG_SHUFFLED)) {
        return;
    }
    Mp1ToadUpdate();
    for (i = 0; i < MP1_STAR_NUM; i++) {
        sp = MP4(mp1Star->space[i]);
        if (BoardSpaceTypeGet(0, sp) != MP4TYPE_STAR) {
            BoardSpaceTypeSet(0, sp, MP4TYPE_BLUE);
        }
    }
    for (i = 0; i < Mp1StarUsedNum(); i++) {
        sp = MP4(mp1Star->space[MP1_STAR_ORDER(i)]);
        if (i != MP1_STAR_CUR && BoardSpaceTypeGet(0, sp) != MP4TYPE_STAR) {
            BoardSpaceTypeSet(0, sp, MP3_MP4TYPE_CHANCE);
        }
    }
}

s32 Mp1StarSpotKind(s32 space)
{
    s32 i, j;

    if (mp1Star == NULL) {
        return 0;
    }
    for (i = 0; i < MP1_STAR_NUM; i++) {
        if (MP4(mp1Star->space[i]) != space) {
            continue;
        }
        if (i == MP1_STAR_ORDER(MP1_STAR_CUR)) {
            return 1;
        }
        for (j = 0; j < Mp1StarUsedNum(); j++) {
            if (i == MP1_STAR_ORDER(j)) {
                return 2;
            }
        }
        return 0;
    }
    return 0;
}

/* ---- small shared pieces ---- */
u32 Mp1MesGet(const Mp1Mes *tbl, s32 num, s32 id)
{
    s32 i;

    for (i = 0; i < num; i++) {
        if (tbl[i].id == id) {
            return PPC_INTERN_MES_PTR(tbl[i].text);
        }
    }
    OSReport("mp1: message 0x%X missing\n", id);
    return PPC_INTERN_MES_PTR("\x0B?\xFF");
}

/* MP1's own sound (MP7X entry 154 + board - 1 = its board bank, mk_mp1board_snd.py; entry 302 = the MP1 items bank),
   keyed by the raw MP1 PlaySound id. Returns the MP4 sound handle (-1: not in this build's sound data). */
s32 Mp1SePlay(s32 mp1Se)
{
    s32 se = Mp7SndSeGet(mp1Se);

    if (se < 0) {
        OSReport("mp1: sound 0x%X not loaded\n", mp1Se);
        return -1;
    }
    return HuAudFXPlay(se);
}

/* func_80060468 / func_80060618: a character's voice = MP1 id + MP1 character (0 Mario 1 Luigi 2 Peach 3 Yoshi
   4 Wario 5 DK, the same as MP4's first six). Daisy, Waluigi and guests have no MP1 voice: MP4's own for the same
   moment, (character << 6) + 0x120 star / 0x12E lose (lottery.c) / 0x123 ouch (battle.c) */
/* MP1 event songs (streams 0x300 + MP1 song, mk_mp1mus.py) over the board song, like the MP3 boards' events:
   the board song pauses, the event plays on channel 1 (fallback = MP4 seq if this disc lacks the stream, -1 none).
   Nested calls (Bowser's Chance Time inside the Bowser Space) keep the outer song. */

void Mp1MusEvent(s32 song, s32 mp4Seq)
{
    if (mp1MusDepth++ > 0) {
        return;
    }
    BoardAudSeqPause(0, 1, 1000);
    BoardMusStartFallback(1, 0x300 + song, mp4Seq, 0x7F, 0);
}

void Mp1MusEventEnd(void)
{
    if (mp1MusDepth <= 0 || --mp1MusDepth > 0) {
        return;
    }
    BoardAudSeqFadeOut(1, 300);
    BoardAudSeqPause(0, 0, 1000);
}

s32 Mp1VoicePlay(s32 player, s32 mp1Base)
{
    s32 chr = GWPlayer[player & 3].character;

    if (chr < 6) {
        return Mp1SePlay(mp1Base + chr);
    }
    switch (mp1Base) {
        case 0x44A:
            return HuAudFXPlay((chr << 6) + 0x12E);
        case 0x45E:
        case 0x45F:
            return HuAudFXPlay((chr << 6) + 0x123);
    }
    return HuAudFXPlay((chr << 6) + 0x120);
}

float Mp1AngleTo(Vec *from, Vec *to)
{
    return atan2d(to->x - from->x, to->z - from->z);
}

static float Mp1AngleLerp(float a, float b, float t)
{
    float d = b - a;

    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    return a + d * t;
}

static void Mp1ModelTurn(s16 mdl, float to, s32 frames)
{
    Vec rot;
    float from;
    s32 i;

    BoardModelRotGet(mdl, &rot);
    from = rot.y;
    for (i = 1; i <= frames; i++) {
        BoardModelRotYSet(mdl, Mp1AngleLerp(from, to, (float)i / frames));
        HuPrcSleep(2); /* MP1 frames run at 30 */
    }
}

/* func_800F8114 (DK's Whomps): walk motion, turn to the space, move there, turn to 'face', idle loop */
void Mp1ModelWalkTo(s16 mdl, s32 space, s32 face, s32 turnFrames, s32 moveFrames)
{
    Vec from, to, at, pos;
    s32 i;

    if (mdl < 0) {
        return;
    }
    BoardModelPosGet(mdl, &from);
    BoardSpacePosGet(0, space, &to);
    BoardSpacePosGet(0, face, &at);
    BoardModelMotionStart(mdl, 0, HU3D_MOTATTR_LOOP);
    Mp1ModelTurn(mdl, Mp1AngleTo(&from, &to), turnFrames);
    for (i = 1; i <= moveFrames; i++) {
        float t = (float)i / moveFrames;

        pos.x = from.x + (to.x - from.x) * t;
        pos.y = from.y + (to.y - from.y) * t;
        pos.z = from.z + (to.z - from.z) * t;
        BoardModelPosSetV(mdl, &pos);
        HuPrcSleep(2);
    }
    Mp1ModelTurn(mdl, Mp1AngleTo(&to, &at), turnFrames);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
}

/* ---- MP1 scenes (make_w4n.py scenes(): file MP1_FILE_SCENES = 'MP1S' u32 n; n x {u16 dir, u16 file, f32 fov,
   eye xyz, look xyz}) ---- */
static void *mp1ScenePic;
static BOOL mp1SceneOn;
static float mp1SceneFov;
static Vec mp1SceneEye, mp1SceneLook;
static s16 mp1SceneTalkHost = -1;
#define MP1_EVENT_MDL_MAX 8
static s16 mp1EventMdl[MP1_EVENT_MDL_MAX] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static s16 mp1VisitProp = -1;
static void Mp1VisitPropStop(void);

static void Mp1Wipe(s32 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 0x10 * 2);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

void Mp1CamSnapSpace(s32 space)
{
    Vec pos;

    BoardSpacePosGet(0, space, &pos);
    BoardCameraMoveSet(0);
    BoardCameraTargetSpaceSet(space);
    BoardCameraTargetSet(pos.x, pos.y, pos.z);
    HuPrcVSleep();
    BoardCameraMoveSet(1);
}

void Mp1CamSnapPlayer(s32 player)
{
    Vec pos;

    BoardPlayerPosGet(player, &pos);
    BoardCameraMoveSet(0);
    BoardCameraTargetPlayerSet(player);
    BoardCameraTargetSet(pos.x, pos.y, pos.z);
    HuPrcVSleep();
    BoardCameraMoveSet(1);
}

BOOL Mp1SceneBegin(s32 dir)
{
    u32 *tbl = NULL;
    u32 n, i;
    u16 *row;
    float *cam;
    Vec eye, look;
    void *old = mp1ScenePic; /* a second picture in the same scene (Yoshi ovl 0x4E): the old one goes after */

    Mp1Wipe(WIPE_MODE_OUT);
    BoardRollDispSet(0);
    BoardCameraTargetModelSet(-1);
    mp1ScenePic = NULL;
    if (HuDataDirFileCountGet(DATA_MAKE_NUM(DATADIR_W01, 0)) > MP1_FILE_SCENES) {
        tbl = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, MP1_FILE_SCENES), HU_MEMNUM_OVL, HEAP_HEAP);
    }
    if (tbl == NULL || PpcLoadBe32(&tbl[0]) != 0x4D503153U) {
        OSReport("mp1: board file %d has no scene table\n", MP1_FILE_SCENES);
    } else {
        n = PpcLoadBe32(&tbl[1]);
        for (i = 0; i < n; i++) {
            float cfov;
            row = (u16 *)&tbl[2 + 8 * i];
            if (PpcLoadBe16(&row[0]) != dir) {
                continue;
            }
            cam = (float *)&tbl[2 + 8 * i + 1];
            cfov = PpcLoadBeF32(&cam[0]);
            eye.x = PpcLoadBeF32(&cam[1]);
            eye.y = PpcLoadBeF32(&cam[2]) + MP1_SCENE_Y;
            eye.z = PpcLoadBeF32(&cam[3]);
            look.x = PpcLoadBeF32(&cam[4]);
            look.y = PpcLoadBeF32(&cam[5]) + MP1_SCENE_Y;
            look.z = PpcLoadBeF32(&cam[6]);
            mp1ScenePic = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, PpcLoadBe16(&row[1])), HU_MEMNUM_OVL, HEAP_MODEL);
            Mp3SceneSet(mp1ScenePic, cfov, &eye, &look, 20.0f, 20000.0f);
            mp1SceneFov = cfov;
            mp1SceneEye = eye;
            mp1SceneLook = look;
            break;
        }
        if (i == n) {
            OSReport("mp1: scene picture dir %d is not in this board's file\n", dir);
        }
    }
    if (tbl != NULL) {
        HuMemDirectFree(tbl);
    }
    if (old != NULL) {
        if (mp1ScenePic == NULL) {
            Mp3SceneSet(NULL, 0.0f, NULL, NULL, 0.0f, 0.0f);
        }
        HuDataClose(old);
    }
    mp1SceneOn = TRUE; /* the status windows stay, as in MP1's scenes (func_800546B4 for each player) */
    return mp1ScenePic != NULL;
}

void Mp1SceneFadeIn(void)
{
    Mp1Wipe(WIPE_MODE_IN);
}

void Mp1SceneEnd(void)
{
    Vec pos;
    s32 i;

    if (!mp1SceneOn) {
        return;
    }
    mp1SceneOn = FALSE;
    Mp1Wipe(WIPE_MODE_OUT);
    /* Despawn scene models behind the black wipe so they never pop out before fade-out */
    for (i = 0; i < MP1_EVENT_MDL_MAX; i++) {
        if (mp1EventMdl[i] >= 0) {
            BoardModelKill(mp1EventMdl[i]);
            mp1EventMdl[i] = -1;
        }
    }
    if (mp1SceneTalkHost >= 0) {
        BoardModelKill(mp1SceneTalkHost);
        mp1SceneTalkHost = -1;
    }
    Mp1VisitPropStop();
    if (mp1VisitProp >= 0) {
        BoardModelKill(mp1VisitProp);
        mp1VisitProp = -1;
    }
    Mp3SceneSet(NULL, 0.0f, NULL, NULL, 0.0f, 0.0f);
    if (mp1ScenePic != NULL) {
        HuDataClose(mp1ScenePic);
        mp1ScenePic = NULL;
    }
    for (i = 0; i < 4; i++) {
        BoardSpacePosGet(0, GWPlayer[i].space_curr, &pos);
        BoardPlayerPosSetV(i, &pos);
        if (i != GWSystem.player_curr) {
            BoardPlayerCornerPosSet(i);
        }
    }
    Mp1CamSnapPlayer(GWSystem.player_curr);
    if (GWPlayer[GWSystem.player_curr].roll > 0) {
        BoardRollDispSet(1);
    }
    Mp1Wipe(WIPE_MODE_IN);
}

/* "See Map" from inside a scene: back to the board for the map, then onto the picture again (models stay) */
void Mp1SceneMap(s32 player)
{
    Vec pos, at;
    float rot;

    if (!mp1SceneOn || mp1ScenePic == NULL) {
        BoardViewMapExec(player);
        return;
    }
    BoardPlayerPosGet(player, &at);
    rot = BoardPlayerRotYGet(player);
    Mp1Wipe(WIPE_MODE_OUT);
    Mp3SceneSet(NULL, 0.0f, NULL, NULL, 0.0f, 0.0f);
    BoardSpacePosGet(0, GWPlayer[player].space_curr, &pos);
    BoardPlayerPosSetV(player, &pos);
    Mp1CamSnapPlayer(player);
    Mp1Wipe(WIPE_MODE_IN);
    BoardViewMapExec(player);
    Mp1Wipe(WIPE_MODE_OUT);
    BoardCameraTargetModelSet(-1);
    BoardPlayerPosSetV(player, &at);
    BoardPlayerRotYSet(player, rot);
    Mp3SceneSet(mp1ScenePic, mp1SceneFov, &mp1SceneEye, &mp1SceneLook, 20.0f, 20000.0f);
    Mp1Wipe(WIPE_MODE_IN);
}

/* the MP1 talk scenes (ovl 0x5F Koopa, 0x46 Bowser Space ...): the host model at hostAt and the player at playerAt
   (MP1 scene coordinates) look at each other on talk picture dir; the player is the MP4 player model */
static s32 mp1SceneHostMots; /* motions of the last talk scene's host (Mp1HostMotion) */

static s16 Mp1TalkSceneBeginEx(s32 player, s32 dir, s32 hostId, float scale, const Vec *hostAt, const Vec *playerAt,
    BOOL fadeIn)
{
    Vec a = *hostAt, b = *playerAt;
    s16 host;

    a.y += MP1_SCENE_Y;
    b.y += MP1_SCENE_Y;
    Mp1SceneBegin(dir);
    host = hostId >= 0 ? Mp1ModelCreate(hostId) : -1;
    mp1SceneTalkHost = host;
    mp1SceneHostMots = (host >= 0) ? Mp1ModelRowGet(hostId)->mots : 0;
    if (host >= 0 && mp1SceneHostMots > 0) {
        BoardModelMotionStart(host, 0, HU3D_MOTATTR_LOOP); /* MP1 hosts: motion 0 = standing (MBModelCreate's) */
    }
    if (host >= 0) {
        BoardModelPosSetV(host, &a);
        BoardModelRotYSet(host, Mp1AngleTo(&a, &b));
        if (scale != 1.0f) {
            BoardModelScaleSet(host, scale, scale, scale);
        }
    }
    BoardPlayerPosSetV(player, &b);
    BoardPlayerRotYSet(player, Mp1AngleTo(&b, &a));
    if (fadeIn) {
        Mp1SceneFadeIn();
    }
    return host;
}

static s16 Mp1TalkSceneBegin(s32 player, s32 dir, s32 hostId, float scale, const Vec *hostAt, const Vec *playerAt)
{
    return Mp1TalkSceneBeginEx(player, dir, hostId, scale, hostAt, playerAt, TRUE);
}

static void Mp1TalkSceneEnd(s32 player, s16 host)
{
    if (host >= 0 && mp1SceneTalkHost < 0) {
        mp1SceneTalkHost = host;
    }
    Mp1SceneEnd();
    if (host >= 0 && host == mp1SceneTalkHost) {
        BoardModelKill(host);
        mp1SceneTalkHost = -1;
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
}

/* the player alone on a picture, turned to lookAt (Magma ovl 0x59 road roulette) */
void Mp1PlayerSceneBegin(s32 player, s32 dir, const Vec *lookAt, const Vec *playerAt)
{
    Mp1TalkSceneBegin(player, dir, -1, 1.0f, lookAt, playerAt);
}

void Mp1PlayerSceneEnd(s32 player)
{
    Mp1TalkSceneEnd(player, -1);
}

/* a board event's picture (ovl 0x4A..0x5E): the player at playerAt turned to faceAt, + up to 8 models (Mp1EventModel)
   that Mp1EventSceneEnd takes away */
void Mp1EventSceneBegin(s32 player, s32 dir, const Vec *playerAt, const Vec *faceAt)
{
    Mp3PlayerStop(player);
    Mp1TalkSceneBegin(player, dir, -1, 1.0f, faceAt, playerAt);
}

void Mp1EventSceneBeginDark(s32 player, s32 dir, const Vec *playerAt, const Vec *faceAt)
{
    Mp3PlayerStop(player);
    Mp1TalkSceneBeginEx(player, dir, -1, 1.0f, faceAt, playerAt, FALSE);
}

s16 Mp1EventModel(s32 id, float x, float y, float z, float rotY, float scale)
{
    Vec p;
    s32 i;
    s16 mdl;

    for (i = 0; i < MP1_EVENT_MDL_MAX && mp1EventMdl[i] >= 0; i++) {
    }
    if (i >= MP1_EVENT_MDL_MAX || (mdl = Mp1ModelCreate(id)) < 0) {
        return -1;
    }
    if (Mp1ModelRowGet(id)->mots > 0) {
        BoardModelMotionStart(mdl, 0, HU3D_MOTATTR_LOOP); /* MP1 models play their motion 0 */
    }
    p.x = x;
    p.y = y + MP1_SCENE_Y;
    p.z = z;
    BoardModelPosSetV(mdl, &p);
    BoardModelRotYSet(mdl, rotY);
    if (scale != 1.0f) {
        BoardModelScaleSet(mdl, scale, scale, scale);
    }
    mp1EventMdl[i] = mdl;
    return mdl;
}

void Mp1EventSceneEnd(s32 player)
{
    Mp1TalkSceneEnd(player, -1);
}

/* ovl 0x5F (KoopaVisit, matched C): Koopa (model 8; 0x83 with flag 0x2C) at (-80, 0, 1310) and the player at
   (80, 0, 1520) face each other on the board's talk picture; after the text the player turns to the camera and
   cheers (MP1 motion 0x39 = MP4 motion 7 here), voice 0x451. The player is the MP4 player model. */
static s16 Mp1KoopaSceneBegin(s32 player, s32 talkDir)
{
    static const Vec koopaAt = { -80.0f, 0.0f, 1310.0f };
    static const Vec playerAt = { 80.0f, 0.0f, 1520.0f };
    s16 koopa = Mp1TalkSceneBegin(player, talkDir, 8, 1.0f, &koopaAt, &playerAt);

    HuPrcSleep(26);
    return koopa;
}

static void Mp1KoopaSceneCheer(s32 player)
{
    BoardPlayerRotYSet(player, 0.0f);
    BoardPlayerMotionShiftSet(player, 7, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    Mp1VoicePlay(player, 0x451);
    HuPrcSleep(40 * 2);
}

/* ---- Koopa at the start space (every board: DK func_800F9674 -> func_800F95A4 / func_800F9470, ovl 0x5F
   KoopaVisit). Laps count up on every pass. The first pass and every 10th open Koopa's own scene (ovl 0x5F: the
   board's talk picture, Koopa model 8 at (-80, 0, 1310), the player at (80, 0, 1520) cheering, voice 0x451):
   10th, 20th ... pass: msg 0x17A "{laps} ... {bonus}" with 10/20/30/40/50 coins (laps / 10, max 50), else msg 0x239
   and 10 coins. Other passes: Koopa's line on the board, 0x239 + 10 coins, or 0x23A + 20 in the last five turns
   (flag 0x42); sound 0x432. ---- */
static const Mp1Mes mp1KoopaMes[] = {
#include "mp1board/koopa_mes.inc"
};
#define KOOPA_MES(id) Mp1MesGet(mp1KoopaMes, sizeof(mp1KoopaMes) / sizeof(mp1KoopaMes[0]), (id))

BOOL Mp1LastFiveTurns(void)
{
    s32 left = GWSystem.max_turn - GWSystem.turn + 1;

    return left > 0 && left < 6;
}

static char mp1Num[2][8];

void Mp1KoopaPass(s32 player, s32 talkDir)
{
    static const u8 bonusTbl[5] = { 10, 20, 30, 40, 50 };
    s32 coins, n;
    BOOL scene = FALSE;
    s16 koopa = -1;

    MP1_LAPS++;
    Mp3PlayerStop(player);
    if (!Mp1LastFiveTurns() && (MP1_LAPS % 10 == 0 || !(MP1_FLAGS & MP1_FLAG_LAPBONUS))) {
        MP1_FLAGS |= MP1_FLAG_LAPBONUS;
        scene = TRUE;
        koopa = Mp1KoopaSceneBegin(player, talkDir);
        if (MP1_LAPS % 10 == 0) {
            n = MP1_LAPS / 10;
            coins = bonusTbl[n >= 5 ? 4 : n];
            sprintf(mp1Num[0], "%d", MP1_LAPS);
            sprintf(mp1Num[1], "%d", coins);
            BoardWinCreate(2, KOOPA_MES(0x17A), -1);
            BoardWinInsertMesSet(PPC_MES_PTR(mp1Num[0]), 0);
            BoardWinInsertMesSet(PPC_MES_PTR(mp1Num[1]), 1);
        } else {
            coins = bonusTbl[0];
            BoardWinCreate(2, KOOPA_MES(0x239), -1);
        }
    } else if (Mp1LastFiveTurns()) {
        coins = 20;
        BoardWinCreate(2, KOOPA_MES(0x23A), -1);
    } else {
        coins = 10;
        BoardWinCreate(2, KOOPA_MES(0x239), -1);
    }
    Mp1SePlay(0x432);
    BoardWinWait();
    BoardWinKill();
    if (scene) {
        Mp1KoopaSceneCheer(player);
    }
    BoardPlayerCoinsAdd(player, coins);
    HuPrcSleep(30 * 2);
    if (scene) {
        Mp1TalkSceneEnd(player, koopa);
    }
}

/* ---- CPU answers in a choice window ---- */
static s32 mp1ComDowns;

static void Mp1ComKey(void)
{
    s32 comkey[4];
    s32 port = GWPlayer[GWSystem.player_curr].port;
    s16 delay = GWMessDelayGet();

    comkey[0] = comkey[1] = comkey[2] = comkey[3] = 0;
    while (mp1ComDowns-- > 0) {
        comkey[port] = PAD_BUTTON_DOWN;
        HuWinComKeyWait(comkey[0], comkey[1], comkey[2], comkey[3], delay);
    }
    comkey[port] = 0x100;
    HuWinComKeyWait(comkey[0], comkey[1], comkey[2], comkey[3], delay);
}

s32 Mp1RankGet(s32 player)
{
    s32 i, n = 0;
    s32 me = GWStarsGet(player) * 1000 + BoardPlayerCoinsGet(player);

    for (i = 0; i < 4; i++) {
        if (i != player && GWStarsGet(i) * 1000 + BoardPlayerCoinsGet(i) > me) {
            n++;
        }
    }
    return n;
}

BOOL (*mp1StarBoughtHook)(s32 spot);

static BOOL Mp1ComTake(s32 player, const Mp1ComNode *n, s32 (*work)(s32 k))
{
    s32 i, v, cmp;

    switch (n->type) {
        case 0:
            return TRUE;
        case 1:
            return BoardPlayerCoinsGet(player) >= (s32)n->data;
        case 2: /* MP1 flags 70-76 (D_800C4C30): set when the star at spot i was bought (GwSystem+0x1A = the spot's
                   flag from the board's table, e.g. Wario D_800F9810); taken when one of the masked spots is still unused */
            for (i = 0; i < MP1_STAR_NUM; i++) {
                if (!(n->data & (1 << i))) {
                    continue;
                }
                if (mp1StarBoughtHook != NULL) { /* Eternal Star: the flags themselves */
                    if (!mp1StarBoughtHook(i)) {
                        return TRUE;
                    }
                    continue;
                }
                for (v = 0; v < Mp1StarUsedNum(); v++) {
                    if (MP1_STAR_ORDER(v) == i) {
                        break;
                    }
                }
                if (mp1Star == NULL || v >= Mp1StarUsedNum()) {
                    return TRUE;
                }
            }
            return FALSE;
        case 3: /* D_800F3FF0 = steps left */
            v = GWPlayer[player].roll;
            return v > 0 && v <= 32 && (n->data & (1 << (v - 1)));
        case 4:
            v = (work != NULL) ? work((n->data >> 20) & 0xF) : 0;
            cmp = (s16)(n->data & 0xFFFF);
            switch ((n->data >> 16) & 0xF) {
                case 0: return v == cmp;
                case 1: return v != cmp;
                case 2: return v < cmp;
                case 3: return v <= cmp;
                case 4: return v > cmp;
                case 5: return v >= cmp;
            }
            return TRUE;
        case 5:
            return (n->data & (1 << Mp1RankGet(player))) != 0;
        case 6:
            return n->fn != NULL && n->fn();
        case 7: /* GetTurnsElapsed */
            return GWSystem.turn - 1 >= (s32)n->data;
    }
    return FALSE;
}

s32 Mp1ComTreeRun(s32 player, const Mp1ComNode *tree, s32 (*work)(s32 k))
{
    const Mp1ComNode *n = tree;
    s32 pct, ans;

    for (;; n++) {
        if (!Mp1ComTake(player, n, work)) {
            continue;
        }
        if (n->sub >= 0) {
            n = &tree[n->sub] - 1;
            continue;
        }
        pct = (GWPlayer[player].diff == 0) ? (n->leaf & 0xFF) : ((n->leaf >> 8) & 0xFF);
        ans = (n->leaf >> 16) & 1;
        return ((s32)BoardRandMod(100) < pct) ? ans : (ans ^ 1); /* RNGPercentChance */
    }
}

void Mp1ComChoiceSet(s32 player, s32 downs)
{
    if (!GWPlayer[player].com) {
        return;
    }
    mp1ComDowns = downs;
    BoardWinComKeyFuncSet(Mp1ComKey);
}

/* ---- Boo (ovl 0x65, every board's Boo spaces). Menu 0x268: Steal Coins (free; greyed when nobody else has
   coins) / Steal Stars (50 coins; greyed when nobody else has a star or the player has < 50 coins or 99 stars) /
   Don't do anything / See Map. Then 0x269 "From whom?" (the three others, greyed without coins / stars, + See Map;
   B goes back to the first menu). Nothing: Boo fades, 0x26B. Else (star: -50 coins first) 0x26A and the theft:
   coins = rand8() % 10 + 1 + {0, 5, 10, 15}[turn < 10, < 20, < 40, else], at most what the target has; a star = 1.
   CPU (func_800F6788): someone else has a star and it has >= 50 coins: the last turn always steals a star, else a
   star when rand 0-99 < {60,70,80,85 | 70,80,90,95 | 80,90,95,95}[turn < 10 | < 30 | else][coins < 61, < 71,
   < 101, else]; otherwise coins if anyone has some, else nothing. CPU targets (func_800F699C / 6B3C): the best
   ranked of the players who have them (TODO: the exact coin-pick window of func_800F699C). The theft itself is
   MP1's Boo scene (TODO with models). ---- */
static const Mp1Mes mp1BooMes[] = {
#include "mp1board/boo_mes.inc"
};
#define BOO_MES(id) Mp1MesGet(mp1BooMes, sizeof(mp1BooMes) / sizeof(mp1BooMes[0]), (id))

static s32 Mp1BooComKind(s32 player)
{
    static const u8 starOdds[3][4] = { { 60, 70, 80, 85 }, { 70, 80, 90, 95 }, { 80, 90, 95, 95 } };
    s32 i, coins = BoardPlayerCoinsGet(player);
    s32 t, c;
    BOOL star = BowserModeBooVault() > 0, coin = FALSE;

    for (i = 0; i < 4; i++) {
        if (i != player && GWStarsGet(i) > 0) {
            star = TRUE;
        }
        if (i != player && BoardPlayerCoinsGet(i) > 0) {
            coin = TRUE;
        }
    }
    if (star && coins >= 50) {
        if (GWSystem.turn >= GWSystem.max_turn) {
            return 1;
        }
        t = (GWSystem.turn < 10) ? 0 : (GWSystem.turn < 30) ? 1 : 2;
        c = (coins < 61) ? 0 : (coins < 71) ? 1 : (coins < 101) ? 2 : 3;
        if ((s32)BoardRandMod(100) < starOdds[t][c]) {
            return 1;
        }
    }
    return coin ? 0 : 2;
}

static s32 Mp1BooComTarget(s32 player, s32 kind)
{
    s32 i, best = -1;

    for (i = 0; i < 4; i++) {
        if (i == player || (kind ? GWStarsGet(i) : BoardPlayerCoinsGet(i)) <= 0) {
            continue;
        }
        if (best < 0 || BoardPlayerRankCalc(i) < BoardPlayerRankCalc(best)) {
            best = i;
        }
    }
    return best;
}

/* the scene (ovl 0x65 func_800F922C / 800F9024): Boo (0x6D) at (-80, 0, 1310) floating 150 up (sin x 20, 2 degrees a
   frame: func_800F8F78), the player at (80, 0, 1520); pictures D_800F93E0 DK 2, Peach 9 (0xC on chain 2), Yoshi 20,
   Luigi 41, Mario 49, Magma 58, Eternal 70; Wario by island (the board's hook). */
s32 (*mp1BooDirHook)(s32 player) = NULL;
static s16 mp1BooMdl = -1;
static BOOL mp1BooScene;
static HUPROCESS *mp1BooPrc;

static void Mp1BooFloatProc(void)
{
    float a = 0.0f;
    Vec p = { -80.0f, 0.0f, 1310.0f };

    while (1) {
        if (mp1BooMdl >= 0) {
            p.y = MP1_SCENE_Y + 150.0f + sind(a) * 20.0f;
            BoardModelPosSetV(mp1BooMdl, &p);
        }
        a += 1.0f;
        if (a >= 360.0f) {
            a -= 360.0f;
        }
        HuPrcVSleep();
    }
}

/* func_80021240 / func_800211BC: Boo fades out (out TRUE, then hidden) or back in, 16 MP1 frames */
static void Mp1BooFade(BOOL out)
{
    s32 i;

    if (mp1BooMdl < 0) {
        return;
    }
    BoardModelVisibilitySet(mp1BooMdl, 1);
    for (i = 0; i <= 16 * 2; i++) {
        s32 a = (255 * i) / (16 * 2);

        BoardModelAlphaSet(mp1BooMdl, out ? 255 - a : a);
        HuPrcVSleep();
    }
    if (out) {
        BoardModelVisibilitySet(mp1BooMdl, 0);
    }
}

static void Mp1BooSceneBegin(s32 player)
{
    static const u8 dir[8] = { 2, 9, 20, 0x1E, 41, 49, 58, 70 };
    static const Vec booAt = { -80.0f, 0.0f, 1310.0f };
    static const Vec playerAt = { 80.0f, 0.0f, 1520.0f };
    s32 d = mp1BooDirHook != NULL ? mp1BooDirHook(player) : dir[(GWBoardCustomGet() - GW_BOARD_CUSTOM_MP1_FIRST) & 7];

    mp1BooScene = FALSE;
    mp1BooMdl = -1;
    if (d >= 0) {
        mp1BooMdl = Mp1TalkSceneBegin(player, d, 0x6D, 1.0f, &booAt, &playerAt);
        mp1BooPrc = HuPrcChildCreate(Mp1BooFloatProc, 0x2004, 0x2000, 0, boardMainProc);
        mp1BooScene = TRUE;
    }
}

static void Mp1BooSceneEnd(s32 player)
{
    if (mp1BooScene) {
        if (mp1BooPrc != NULL) {
            HuPrcKill(mp1BooPrc);
            mp1BooPrc = NULL;
        }
        Mp1TalkSceneEnd(player, mp1BooMdl);
        mp1BooMdl = -1;
        mp1BooScene = FALSE;
    }
}

static void Mp1BooExecBody(s32 player);

void Mp1BooExec(s32 player)
{
    Mp3PlayerStop(player);
    Mp1BooSceneBegin(player);
    Mp1BooExecBody(player);
    Mp1BooSceneEnd(player);
}

static void Mp1BooExecBody(s32 player)
{
    s32 kind, choice, i, n, target, amount, downs;
    s32 who[3];
    BOOL anyCoins = FALSE, anyStars = BowserModeBooVault() > 0; /* Bowser Mode: his vault can be robbed */

    Mp3PlayerStop(player);
    Mp1SePlay(0x43A);
    for (i = 0; i < 4; i++) {
        if (i != player && BoardPlayerCoinsGet(i) > 0) {
            anyCoins = TRUE;
        }
        if (i != player && GWStarsGet(i) > 0) {
            anyStars = TRUE;
        }
    }
    while (TRUE) {
        BoardWinCreateChoice(2, BOO_MES(0x268), -1, 0);
        if (!anyCoins) {
            BoardWinChoiceDisable(0);
        }
        if (!anyStars || BoardPlayerCoinsGet(player) < 50 || GWStarsGet(player) >= 99) {
            BoardWinChoiceDisable(1);
        }
        if (GWPlayer[player].com) {
            kind = Mp1BooComKind(player);
            downs = kind;
            if (kind >= 1 && !anyCoins) {
                downs--;
            }
            if (kind == 2 && (!anyStars || BoardPlayerCoinsGet(player) < 50 || GWStarsGet(player) >= 99)) {
                downs--;
            }
            Mp1ComChoiceSet(player, downs);
        }
        BoardWinWait();
        kind = BoardWinChoiceGet();
        BoardWinKill();
        if (kind == 3) {
            Mp1SceneMap(player);
            continue;
        }
        if (kind != 0 && kind != 1) {
            Mp1SePlay(0x43A);
            Mp1BooFade(TRUE);
            BoardWinCreate(2, BOO_MES(0x26B), -1);
            BoardWinWait();
            BoardWinKill();
            return;
        }
        if (kind == 1 && BowserModeBooVault() > 0) {
            /* Bowser Mode (v17z90's rule): the Star comes out of Bowser's vault, not from a team mate, so there is
               no "From whom?"; Boo's own picture closes first, Bowser is on the board */
            BoardPlayerCoinsAdd(player, -50);
            BoardWinCreate(2, BOO_MES(0x26A), -1);
            BoardWinWait();
            BoardWinKill();
            Mp1BooFade(TRUE);
            Mp1SePlay(0x94);
            Mp1BooSceneEnd(player);
            BowserModeBooVaultSteal(player);
            Mp1SePlay(0x474);
            BoardPlayerStarsAdd(player, 1);
            Mp1VoicePlay(player, 0x443);
            HuPrcSleep(24 * 2);
            return;
        }
        for (n = 0, i = 0; i < 4; i++) {
            if (i != player) {
                who[n++] = i;
            }
        }
        BoardWinCreateChoice(2, BOO_MES(0x269), -1, 0);
        for (i = 0; i < 3; i++) {
            BoardWinInsertMesSet(GWPlayer[who[i]].character, i);
            if ((kind ? GWStarsGet(who[i]) : BoardPlayerCoinsGet(who[i])) <= 0) {
                BoardWinChoiceDisable(i);
            }
        }
        if (GWPlayer[player].com) {
            target = Mp1BooComTarget(player, kind);
            for (downs = 0, i = 0; i < 3 && who[i] != target; i++) {
                if ((kind ? GWStarsGet(who[i]) : BoardPlayerCoinsGet(who[i])) > 0) {
                    downs++;
                }
            }
            Mp1ComChoiceSet(player, downs);
        }
        BoardWinWait();
        choice = BoardWinChoiceGet();
        BoardWinKill();
        if (choice == 3) {
            Mp1SceneMap(player);
            continue;
        }
        if (choice < 0 || choice > 2) {
            continue; /* B: back to the first question */
        }
        break;
    }
    target = who[choice];
    if (kind == 1) {
        BoardPlayerCoinsAdd(player, -50);
    }
    BoardWinCreate(2, BOO_MES(0x26A), -1);
    BoardWinWait();
    BoardWinKill();
    /* func_800F7B54: Boo fades away, flies off to the target (MP1 shows a Boo picture swooping over the screen
       twice with the whoosh 0x94; here only the whooshes), comes back and fades in; the star arcs from Boo onto the
       player (0x44, 0x6D, 0x474, cheer 0x443) or the coins are handed over (voice 0x44A, none: 0x451) */
    Mp1BooFade(TRUE);
    HuPrcSleep(10 * 2);
    Mp1SePlay(0x94);
    HuPrcSleep(30 * 2);
    Mp1SePlay(0x94);
    HuPrcSleep(30 * 2);
    Mp1BooFade(FALSE);
    if (kind == 1) {
        static Vec booAt = { -80.0f, 0.0f, 1310.0f };
        static Vec playerAt = { 80.0f, 0.0f, 1520.0f };

        if (mp1BooScene) {
            Mp1StarArcTo(&booAt, &playerAt);
            Mp1SePlay(0x474);
        }
        BoardPlayerStarsAdd(target, -1);
        BoardPlayerStarsAdd(player, 1);
        Mp1VoicePlay(player, 0x443);
        HuPrcSleep(24 * 2);
    } else {
        static const u8 base[4] = { 0, 5, 10, 15 };
        s32 t = (GWSystem.turn < 10) ? 0 : (GWSystem.turn < 20) ? 1 : (GWSystem.turn < 40) ? 2 : 3;

        amount = BoardRandMod(10) + base[t] + 1;
        if (amount > BoardPlayerCoinsGet(target)) {
            amount = BoardPlayerCoinsGet(target);
        }
        BoardPlayerCoinsAdd(target, -amount);
        BoardPlayerCoinsAdd(player, amount);
        Mp1VoicePlay(player, amount > 0 ? 0x44A : 0x451);
        HuPrcSleep(35 * 2);
    }
}

/* ---- buying the Star (ovl 0x44, passing the star's spot; DK func_800F96A8). 99 stars: 0x11D. Under 20 coins:
   0x118 (sound 0x467). Else Toad hops (sound 0x465), 0x119 Yes (20 coins) / No / See Map; Yes: -20, 0x11B, the
   star (model 0x40) circles down onto the player (sound 0x474), +1 star, cheer voice 0x443, then Toad's board
   line ((all stars - 1) % 6 + the board's first line: DK 286, Peach 293, Yoshi 300, Wario 307, Luigi 314, Mario 321,
   Magma 328, Eternal 335); No: 0x11A. The star then moves (func_800F67A4) and Toad shows where (Mp1StarShow). ---- */
static const Mp1Mes mp1StarMes[] = {
#include "mp1board/star_mes.inc"
};
#define STAR_MES(id) Mp1MesGet(mp1StarMes, sizeof(mp1StarMes) / sizeof(mp1StarMes[0]), (id))

/* the scene (ovl 0x44 func_800F7374): Toad (model 7) at (-80, 0, 1310), the player at (80, 0, 1520) on the
   board's star picture D_800F750C (DK 2, Peach 11, Wario 29, Luigi 41, Mario 49, Magma 58, Eternal 71; Yoshi 0x16 /
   0x17 and Wario's islands by the board's hook). */
s32 (*mp1StarBuyDirHook)(s32 player) = NULL;
const Mp1StarSceneDef *mp1StarSceneHook = NULL; /* a board's own sale scene (Mario's castle top) */
static s16 mp1StarToad = -1;
static BOOL mp1StarScene;

/* func_8004F00C(obj, 40, -5) + func_8004F044: a hop (40 up a MP1 frame, gravity 5, at 30 Hz), n times */
void Mp1ModelHop(s16 mdl, s32 n)
{
    Vec base, p;

    if (mdl < 0) {
        return;
    }
    BoardModelPosGet(mdl, &base);
    while (n-- > 0) {
        float y = 0.0f, vy = 20.0f;

        do {
            y += vy;
            vy -= 1.25f;
            if (y < 0.0f) {
                y = 0.0f;
            }
            p = base;
            p.y += y;
            BoardModelPosSetV(mdl, &p);
            HuPrcVSleep();
        } while (y > 0.0f);
    }
}

static void Mp1StarSceneBegin(s32 player)
{
    static const u8 dir[8] = { 2, 11, 20, 29, 41, 49, 58, 71 };
    static const Vec toadAt = { -80.0f, 0.0f, 1310.0f };
    static const Vec playerAt = { 80.0f, 0.0f, 1520.0f };
    s32 d = mp1StarBuyDirHook != NULL ? mp1StarBuyDirHook(player)
        : dir[(GWBoardCustomGet() - GW_BOARD_CUSTOM_MP1_FIRST) & 7];

    mp1StarScene = FALSE;
    mp1StarToad = -1;
    if (mp1StarSceneHook != NULL) {
        mp1StarSceneHook->begin(player);
        mp1StarScene = TRUE;
        return;
    }
    if (d >= 0) {
        mp1StarToad = Mp1TalkSceneBegin(player, d, 7, 1.0f, &toadAt, &playerAt);
        mp1StarScene = TRUE;
    }
}

static void Mp1StarSceneEnd(s32 player)
{
    if (mp1StarScene && mp1StarSceneHook != NULL) {
        mp1StarSceneHook->end(player);
        mp1StarScene = FALSE;
        return;
    }
    if (mp1StarScene) {
        Mp1TalkSceneEnd(player, mp1StarToad);
        mp1StarToad = -1;
        mp1StarScene = FALSE;
    }
}

/* func_800F68A0: the star (0x40, x0.5) leaves 200 over Toad and arcs to the player (sin x 100 high), turning 10
   degrees per degree of the arc; 0..180 in steps of 5 (2.5 a 60 Hz frame). Sounds 0x44 + 0x6D, then 0x474. */
static void Mp1StarArc(void)
{
    static const Vec toadAt = { -80.0f, 0.0f, 1310.0f };
    static const Vec playerAt = { 80.0f, 0.0f, 1520.0f };

    if (mp1StarSceneHook != NULL) {
        Mp1StarArcTo(&mp1StarSceneHook->toadAt, &mp1StarSceneHook->playerAt);
        return;
    }
    Mp1StarArcTo(&toadAt, &playerAt);
}

void Mp1StarArcTo(const Vec *toadAt, const Vec *playerAt)
{
    Mp1SePlay(0x6D);
    Mp1ModelArcTo(0x40, toadAt, playerAt);
}

void Mp1ModelArcTo(s32 id, const Vec *toadAt, const Vec *playerAt)
{
    float t;
    Vec p;
    s16 star;

    Mp1SePlay(0x44);
    star = Mp1ModelCreate(id);
    if (star >= 0) {
        BoardModelScaleSet(star, 0.5f, 0.5f, 0.5f);
        for (t = 0.0f; t <= 180.0f; t += 2.5f) {
            p.x = toadAt->x + (playerAt->x - toadAt->x) * t / 180.0f;
            p.y = toadAt->y + 200.0f + sind(t) * 100.0f + MP1_SCENE_Y;
            p.z = toadAt->z + (playerAt->z - toadAt->z) * t / 180.0f;
            BoardModelPosSetV(star, &p);
            BoardModelRotYSet(star, t * 10.0f);
            HuPrcVSleep();
        }
        BoardModelKill(star);
    }
}

static BOOL Mp1StarBuyBody(s32 player, s32 talkBase);

void Mp1StarBuy(s32 player, s32 talkBase)
{
    BOOL bought;

    Mp3PlayerStop(player);
    Mp1StarSceneBegin(player);
    bought = Mp1StarBuyBody(player, talkBase);
    Mp1StarSceneEnd(player);
    if (!bought || mp1Star == NULL) {
        return; /* mp1Star NULL: a board with one fixed star (Peach's Birthday Cake): it stays where it is */
    }
    _SetFlag(FLAG_ID_MAKE(1, 1)); /* a star was placed and taken: Mp1StarNext moves on */
    BoardStarShowNext(player);
}

static BOOL Mp1StarBuyBody(s32 player, s32 talkBase)
{
    s32 choice, i, all, price;

    if (GWStarsGet(player) >= 99) {
        Mp1SePlay(0x467);
        BoardWinCreate(2, STAR_MES(0x11D), BoardWinPortraitGetStar());
        BoardWinWait();
        BoardWinKill();
        return FALSE;
    }
    price = BowserModeStarTaxShow(); /* 20, or more under Bowser Mode's Star Tax */
    if (BoardPlayerCoinsGet(player) < price) {
        Mp1SePlay(0x467);
        BoardWinCreate(2, STAR_MES(0x118), BoardWinPortraitGetStar());
        BoardWinWait();
        BoardWinKill();
        return FALSE;
    }
    Mp1SePlay(0x465);
    if (mp1StarScene && mp1StarSceneHook == NULL) {
        Mp1ModelHop(mp1StarToad, 1); /* Toad hops */
    }
    while (TRUE) {
        BoardWinCreateChoice(2, STAR_MES(0x119), BoardWinPortraitGetStar(), 0);
        Mp1ComChoiceSet(player, 0); /* a CPU always buys (ovl 0x44 func_800F66E0) */
        BoardWinWait();
        choice = BoardWinChoiceGet();
        BoardWinKill();
        if (choice == 2) {
            Mp1SceneMap(player);
            continue;
        }
        break;
    }
    if (choice != 0) {
        BoardWinCreate(2, STAR_MES(0x11A), BoardWinPortraitGetStar());
        BoardWinWait();
        BoardWinKill();
        return FALSE;
    }
    BoardPlayerCoinsAdd(player, -price);
    BowserModeStarBought();
    BoardWinCreate(2, STAR_MES(0x11B), BoardWinPortraitGetStar());
    BoardWinWait();
    BoardWinKill();
    if (mp1StarScene) {
        Mp1StarArc();
    }
    Mp1SePlay(0x474);
    BoardPlayerStarsAdd(player, 1);
    Mp1VoicePlay(player, 0x443);
    HuPrcSleep(48 * 2);
    for (all = 0, i = 0; i < 4; i++) {
        all += GWStarsGet(i);
    }
    BoardWinCreate(2, STAR_MES(talkBase + (all - 1) % 6), BoardWinPortraitGetStar());
    BoardWinWait();
    BoardWinKill();
    return TRUE;
}

/* func_800F6A38 (every board overlay): the star (model 64) appears 500 over the spot, pops to x2.4 and back to x1.2
   (0.4 a frame), waits, then spins 20 degrees a frame, shrinks 0.02 and sinks 6 a frame until gone (MP1 30 Hz frames:
   each step here runs every other 60 Hz frame). */
static void Mp1StarFlashProc(void)
{
    s32 space = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    float sc = 0.0f, rot = 0.0f, lift = 500.0f;
    Vec pos, at;
    s16 mdl;
    s32 i;

    Mp1SePlay(109);
    mdl = Mp1ModelCreate(64);
    if (mdl < 0) {
        HuPrcEnd();
    }
    BoardSpacePosGet(0, space, &pos);
    at = pos;
    at.y += lift;
    BoardModelPosSetV(mdl, &at);
    for (i = 0; i < 9; i++) {
        BoardModelScaleSet(mdl, sc, sc, sc);
        sc += (i < 6) ? 0.4f : -0.4f;
        HuPrcSleep(2);
    }
    HuPrcSleep(30 * 2);
    Mp1SePlay(68);
    while (TRUE) {
        BoardModelRotYSet(mdl, rot);
        sc -= 0.02f;
        rot += 20.0f;
        if (sc < 0.0f) {
            break;
        }
        BoardModelScaleSet(mdl, sc, sc, sc);
        lift -= 6.0f;
        at.y = pos.y + lift;
        BoardModelPosSetV(mdl, &at);
        HuPrcSleep(2);
    }
    HuPrcSleep(30 * 2);
    BoardModelKill(mdl);
    HuPrcEnd();
}

static void Mp1StarFlash(s32 space)
{
    HUPROCESS *proc = HuPrcChildCreate(Mp1StarFlashProc, 0x2004, 0x2000, 0, boardMainProc);

    proc->user_data = (void *)(intptr_t)(space);
}

/* func_800F6CD8: Toad tells where the Star is (first: 1256 / 1257, later 1258 / 1259), the camera goes to the
   spot, the spot flashes (func_800F6A38: model 64 grows and fades, sounds 109 / 68) */
static BOOL Mp1StarShowBody(s32 player)
{
    BOOL first = (MP1_STAR_CUR == 0 && !(MP1_FLAGS & MP1_FLAG_ALLUSED));

    BoardSpaceStarMove();
    Mp1StarTypesApply();
    if (player < 0) {
        s32 i;
        for (i = 0; i < 4; i++) {
            BoardPlayerCornerPosSet(i);
        }
    }
    if (wipeData.mode != 0) {
        /* start.c faded out to white after the opening ceremony: jump to the Star behind the wipe and fade in */
        BoardCameraMoveSet(0);
        BoardCameraTargetSpaceSet(BoardSpaceStarGetCurr());
        BoardCameraMotionWait();
        BoardCameraMoveSet(1);
        HuPrcSleep(1);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 32);
        while (WipeStatGet() != 0) {
            HuPrcVSleep();
        }
    }
    BoardWinCreate(2, STAR_MES(first ? 1256 : 1258), BoardWinPortraitGetStar());
    Mp1SePlay(1125);
    BoardWinWait();
    BoardWinKill();
    BoardCameraTargetSpaceSet(BoardSpaceStarGetCurr());
    BoardCameraMotionWait();
    HuPrcSleep(5 * 2);
    Mp1StarFlash(BoardSpaceStarGetCurr()); /* its own process, like MP1 */
    HuPrcSleep(30 * 2);
    BoardWinCreate(2, STAR_MES(first ? 1257 : 1259), BoardWinPortraitGetStar());
    BoardWinWait();
    BoardWinKill();
    HuPrcSleep(30 * 2);
    BoardCameraTargetPlayerSet(player < 0 ? 0 : player);
    BoardCameraMotionWait();
    return TRUE;
}

BOOL Mp1StarShow(s32 player)
{
    BOOL r;

    Mp1MusEvent(MP1_MUS_STAR, -1);
    r = Mp1StarShowBody(player);
    Mp1MusEventEnd();
    return r;
}

/* ---- Bowser Space (ovl 0x46, all of it C in the decomp). In MP1's talk scene (the board's talk picture, Bowser
   model 6 x1.5, the player). No coins and no stars: 0xCA, Bowser gives 20 coins, 0xCB. No coins but stars: 0xC8,
   takes a star, gives 10 coins, 0xC9. Else 0xC6 and a roulette of seven events (func_80049E60): ---- */
static const Mp1Mes mp1BowserMes[] = {
#include "mp1board/bowser_mes.inc"
};
#define BOWSER_MES(id) Mp1MesGet(mp1BowserMes, sizeof(mp1BowserMes) / sizeof(mp1BowserMes[0]), (id))


static void Mp1Say(u32 mes, s32 portrait)
{
    BoardWinCreate(2, mes, portrait);
    BoardWinWait();
    BoardWinKill();
}

/* func_800F66FC: Bowser's price by turn */
static s32 Mp1BowserPrice(void)
{
    s32 t = GWSystem.turn;

    return (t <= 5) ? 10 : (t <= 15) ? 20 : (t <= 30) ? 30 : (t <= 45) ? 40 : 50;
}

/* event 0, func_800F677C: Coins for Bowser */
static void Mp1BowserCoins(s32 player)
{
    s32 price = Mp1BowserPrice();

    if (price > BoardPlayerCoinsGet(player)) {
        Mp1SePlay(145);
        Mp1Say(BOWSER_MES(0xCD), -1);
        price = BoardPlayerCoinsGet(player);
    } else {
        sprintf(mp1Num[0], "%d", price);
        BoardWinCreate(2, BOWSER_MES(0xCC), -1);
        BoardWinInsertMesSet(PPC_MES_PTR(mp1Num[0]), 0);
        Mp1SePlay(145);
        BoardWinWait();
        BoardWinKill();
    }
    Mp1HostMotion(3);
    Mp1VoicePlay(player, 0x44A);
    BoardPlayerCoinsAdd(player, -price);
    Mp1SePlay(76);
    Mp1HostMotion(2);
    Mp1Say(BOWSER_MES(0xCE), -1);
}

/* event 2, func_800F6AF8: Bowser Revolution, everyone's coins evened out (the total / 4, rounded down) */
static void Mp1BowserRevolution(s32 player)
{
    s32 i, all = 0, even;

    Mp1SePlay(145);
    Mp1Say(BOWSER_MES(0xD4), -1);
    Mp1SePlay(0x56);
    HuPrcSleep(60 * 2);
    for (i = 0; i < 4; i++) {
        all += BoardPlayerCoinsGet(i);
    }
    even = all / 4;
    for (i = 0; i < 4; i++) {
        BoardPlayerCoinsAdd(i, even - BoardPlayerCoinsGet(i));
    }
    HuPrcSleep(30 * 2);
    Mp1SePlay(0x4C);
    Mp1Say(BOWSER_MES(0xD5), -1);
}

static const Mp1Mes mp1BowserMgMes[] = {
#include "mp1board/bowsermg_mes.inc"
};
#define BOWSERMG_MES(id) Mp1MesGet(mp1BowserMgMes, sizeof(mp1BowserMgMes) / sizeof(mp1BowserMgMes[0]), (id))

/* Bowser Space events 3-6: Bowser's four games. The game runs in its own program (MP1 minigames thread,
   mp1mg.c): Mp1BowserMgStart leaves the board, and the board comes back through Mp1MgReturn. */
static void Mp1BowserMg(s32 kind, s32 player)
{
    static const u16 intro[4] = { 0xD6, 0xDA, 0xE1, 0xE6 };

    Mp1SePlay(0x91);
    Mp1Say(BOWSER_MES(intro[kind]), -1);
    mp1SceneOn = FALSE; /* the game's own wipe leaves the scene: the board reloads after it */
    Mp3SceneSet(NULL, 0.0f, NULL, NULL, 0.0f, 0.0f);
    Mp1BowserMgStart(kind, player);
}

/* coins in one by one, like MP1's coin counter */
static void Mp1MgCoinsGive(s32 player, s32 n)
{
    s32 i;

    if (n == 0) {
        return;
    }
    for (i = 0; i < (n < 0 ? -n : n); i++) {
        if (n < 0 && BoardPlayerCoinsGet(player) == 0) {
            break;
        }
        BoardPlayerCoinsAdd(player, n < 0 ? -1 : 1);
        HuAudFXPlay(n < 0 ? 14 : 0xE); /* MP4 bowser.c plays 14 for each coin taken too */
        HuPrcSleep((n < 0 ? -n : n) > 20 ? 1 : 3);
    }
    if (n > 0) {
        HuAudFXPlay(0xF);
    }
}

static void Mp1MgCoinsAll(const Mp1MgResult *r)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (r->coins[i] < 0) {
            Mp1VoicePlay(i, 0x44A);
        }
        Mp1MgCoinsGive(i, r->coins[i]);
    }
}

/* Bowser's results text (MP1 0xD7-0xE9): who lost how much; {0} = coins, {1}.. = names */
static void Mp1BowserMgResult(const Mp1MgResult *r)
{
    s32 lose[4];
    s32 n = 0, amount = 0, i, mes, bye;

    for (i = 0; i < 4; i++) {
        if (r->coins[i] < 0) {
            lose[n++] = i;
            amount = -r->coins[i];
        }
    }
    sprintf(mp1Num[0], "%d", amount);
    switch (r->game) {
        case 0x10: /* Bash 'n' Cash: the others hit Bowser-the-lander and took his coins */
            amount = r->coins[r->player] < 0 ? -r->coins[r->player] : 0;
            sprintf(mp1Num[0], "%d", amount);
            mes = amount ? 0xD7 : 0xD9;
            bye = 0xD8;
            BoardWinCreate(2, BOWSERMG_MES(mes), -1);
            BoardWinInsertMesSet(PPC_MES_PTR(mp1Num[0]), 1);
            break;
        case 0x0E: /* Face Lift: everyone who did not match Bowser's face loses */
            mes = n == 4 ? 0xDB : n == 3 ? 0xDC : n == 2 ? 0xDD : n == 1 ? 0xDE : 0xDF;
            bye = 0xE0;
            BoardWinCreate(2, BOWSERMG_MES(mes), -1);
            BoardWinInsertMesSet(PPC_MES_PTR(mp1Num[0]), 0);
            for (i = 0; i < n && n < 4; i++) {
                BoardWinInsertMesSet(GWPlayer[lose[i]].character, i + 1);
            }
            break;
        case 0x32: /* Tug o' War: the lander against the other three */
            mes = n >= 4 ? 0xE4 : (n == 1 && lose[0] == r->player) ? 0xE2 : 0xE3;
            bye = 0xE5;
            BoardWinCreate(2, BOWSERMG_MES(mes), -1);
            BoardWinInsertMesSet(PPC_MES_PTR(mp1Num[0]), 0);
            break;
        default: /* 0x13 Balloon Burst: everyone but the winner loses; nobody burst it = a tie */
            mes = n >= 4 ? 0xE8 : 0xE7;
            bye = 0xE9;
            BoardWinCreate(2, BOWSERMG_MES(mes), -1);
            BoardWinInsertMesSet(PPC_MES_PTR(mp1Num[0]), 0);
            for (i = 0; i < n && n < 4; i++) {
                BoardWinInsertMesSet(GWPlayer[lose[i]].character, i + 1);
            }
            break;
    }
    Mp1SePlay(0x91);
    BoardWinWait();
    BoardWinKill();
    Mp1MgCoinsAll(r);
    Mp1SePlay(76);
    Mp1Say(BOWSERMG_MES(bye), -1);
}

/* battle.c boardMgReturnHook: the board came back from an MP1 game (flag 1,4) */
static s32 Mp1MgReturn(s32 player)
{
    Mp1MgResult r;

    if (!Mp1MgResultTake(&r)) {
        return FALSE;
    }
    BoardStatusItemSet(1);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    _ClearFlag(FLAG_ID_MAKE(1, 28));
    HuPrcSleep(30);
    if (r.kind == MP1MG_KIND_BOWSER) {
        Mp1BowserMgResult(&r);
    } else {
        Mp1MgCoinsAll(&r); /* the game has shown its own win/lose: the board only pays */
    }
    return TRUE;
}

/* Interactive MP1 Bowser Space roulette (7 events: 0 Coins, 1 Chance Time, 2 Revolution, 3-6 MP1 Bowser MGs) */
static void Mp1RouletteCat(char *dst, s32 size, const char *src)
{
    s32 n = 0;
    u8 c;

    while (n < size - 1 && dst[n] != 0) {
        n++;
    }
    for (; *src != 0 && n < size - 1; src++) {
        c = (u8)*src;
        if (c == 0x0E || c == 0x1E) {
            dst[n++] = (char)c;
            if (src[1] != 0 && n < size - 1) {
                dst[n++] = *++src;
            }
            continue;
        }
        switch (c) {
            case ' ': c = 0x10; break;
            case '\'': c = 0x5C; break;
            case '!': c = 0xC2; break;
            case '.': c = 0x85; break;
            case '-': c = 0x3D; break;
        }
        dst[n++] = (char)c;
    }
    dst[n] = 0;
}

static void Mp1BowserRouletteDraw(s16 win, s32 cur, s32 state, BOOL flashOn)
{
    static const char *const evName[7] = {
        "Coins for Bowser",
        "Bowser's Chance Time",
        "Bowser Revolution",
        "Bash 'n' Cash",
        "Face Lift",
        "Bowser's Tug o' War",
        "Bowser Balloon Burst"
    };
    char buf[512];
    s32 i;

    buf[0] = 0;
    Mp1RouletteCat(buf, sizeof(buf), "\x0B\x1E\x02  BOWSER ROULETTE\x1E\x08\x0A");
    for (i = 0; i < 7; i++) {
        if (i == cur && flashOn) {
            Mp1RouletteCat(buf, sizeof(buf), "\x1E\x06" M3G_STAR " ");
            Mp1RouletteCat(buf, sizeof(buf), evName[i]);
            Mp1RouletteCat(buf, sizeof(buf), "\x1E\x08\x0A");
        } else {
            Mp1RouletteCat(buf, sizeof(buf), "  ");
            Mp1RouletteCat(buf, sizeof(buf), evName[i]);
            Mp1RouletteCat(buf, sizeof(buf), "\x0A");
        }
    }
    if (state == 0) {
        Mp1RouletteCat(buf, sizeof(buf), "\x1E\x05  Press " M3G_A " to stop!\x1E\x08");
    } else if (state == 1) {
        Mp1RouletteCat(buf, sizeof(buf), "\x1E\x06  Slowing down...\x1E\x08");
    } else {
        Mp1RouletteCat(buf, sizeof(buf), "\x1E\x02  BWAHAHAHA!\x1E\x08");
    }
    HuWinHomeClear(win);
    HuWinMesSet(win, PPC_MES_PTR(buf));
}

static s32 Mp1BowserRoulette(s32 player)
{
    s16 win;
    s32 cur = BoardRandMod(7);
    s32 hasMg = (Mp1MgOvl(0x32) != DLL_NONE);
    s32 maxEv = hasMg ? 7 : 3;
    s32 comWait = 45 + BoardRandMod(45);
    s32 elapsed = 0;
    s32 tick = 0;
    s32 steps, delay, i;
    s32 port = GWPlayer[player].port;

    cur %= maxEv;
    win = HuWinExCreate(-10000.0f, 84.0f, 380, 260, -1);
    if (win < 0) {
        return BoardRandMod(maxEv);
    }
    HuWinExAnimIn(win);
    HuWinMesSpeedSet(win, 0);
    Mp1BowserRouletteDraw(win, cur, 0, TRUE);

    /* Phase 1: spin rapidly until A button (or CPU timer) */
    while (1) {
        elapsed++;
        if (++tick >= 3) {
            tick = 0;
            cur = (cur + 1) % maxEv;
            HuAudFXPlay(0);
            Mp1BowserRouletteDraw(win, cur, 0, TRUE);
        }
        if (elapsed >= 20) {
            if (GWPlayer[player].com) {
                if (elapsed >= comWait) {
                    break;
                }
            } else if (HuPadBtnDown[port] & PAD_BUTTON_A) {
                break;
            }
        }
        HuPrcVSleep();
    }
    HuAudFXPlay(2);

    /* Phase 2: decelerate smoothly to landing event */
    steps = 10 + BoardRandMod(7);
    for (i = 0; i < steps; i++) {
        delay = 3 + (i * i * 12) / (steps * steps);
        cur = (cur + 1) % maxEv;
        HuAudFXPlay(0);
        Mp1BowserRouletteDraw(win, cur, 1, TRUE);
        HuPrcSleep(delay);
    }

    /* Phase 3: flash winning row and confirm */
    Mp1SePlay(0x91);
    for (i = 0; i < 6; i++) {
        Mp1BowserRouletteDraw(win, cur, 2, (i & 1) == 0);
        HuPrcSleep(8);
    }
    HuWinExAnimOut(win);
    HuWinExCleanup(win);
    return cur;
}

static void Mp1BowserSpaceExecBody(s32 player, s32 talkDir)
{
    s32 ev;

    (void)talkDir;
    Mp3PlayerStop(player);
    if (BoardPlayerCoinsGet(player) == 0) {
        if (GWStarsGet(player) == 0) {
            Mp1SePlay(77);
            Mp1Say(BOWSER_MES(0xCA), -1);
            BoardPlayerCoinsAdd(player, 20);
            HuPrcSleep(30 * 2);
            Mp1SePlay(76);
            Mp1Say(BOWSER_MES(0xCB), -1);
        } else {
            Mp1SePlay(0x4D);
            Mp1Say(BOWSER_MES(0xC8), -1);
            Mp1HostMotion(3);
            BoardPlayerStarsAdd(player, -1);
            Mp1VoicePlay(player, 0x44A);
            BoardPlayerCoinsAdd(player, 10);
            HuPrcSleep(30 * 2);
            Mp1SePlay(0x4C);
            Mp1HostMotion(2);
            Mp1Say(BOWSER_MES(0xC9), -1);
        }
        return;
    }
    Mp1SePlay(77);
    Mp1Say(BOWSER_MES(0xC6), -1);
    ev = Mp1BowserRoulette(player);
    switch (ev) {
        case 0:
            Mp1BowserCoins(player);
            break;
        case 1:
            Mp1SePlay(0x91);
            Mp1Say(BOWSER_MES(0xCF), -1);
            Mp1BowserSceneLeave(player);
            Mp1ChanceTimeExec(player, TRUE); /* flag 0x45: Bowser's Chance Time */
            break;
        case 2:
            Mp1BowserRevolution(player);
            break;
        default:
            if (Mp1MgOvl(0x32) == DLL_NONE) {
                Mp1BowserCoins(player); /* v17z426: no MP1 Bowser games in this build (mp1mg_none.c) */
                break;
            }
            Mp1BowserMg(ev - 3, player);
            break;
    }
}

/* ovl 0x46 func_800F8C6C: Bowser (model 6 x1.5) at (-115, 0, 1120), the player at (115, 0, 1520), on the board's
   Bowser picture D_800F8ED4 (2 12 20 32 41 49 58 71); Chance Time and the minigames leave the scene first */
static s16 mp1BowserSceneMdl = -1;

static void Mp1BowserSceneLeave(s32 player)
{
    if (mp1BowserSceneMdl >= 0 || mp1SceneOn) {
        Mp1TalkSceneEnd(player, mp1BowserSceneMdl);
        mp1BowserSceneMdl = -1;
    }
}

/* func_8004F4D4(model, mot, 0): the scene's host plays motion mot once, then back to motion 0 (MP1 Bowser: 3 grabs
   the coins / star, 2 laughs at the end, 1 the long laugh) */
static s32 mp1HostMot;
static HUPROCESS *mp1HostMotPrc;

static void Mp1HostMotionProc(void)
{
    s16 mdl = mp1BowserSceneMdl;

    BoardModelMotionShiftSet(mdl, mp1HostMot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(10);
    while (mdl == mp1BowserSceneMdl && mdl >= 0 && !BoardModelMotionEndCheck(mdl)) {
        HuPrcVSleep();
    }
    if (mdl == mp1BowserSceneMdl && mdl >= 0) {
        BoardModelMotionShiftSet(mdl, 0, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    mp1HostMotPrc = NULL;
    HuPrcEnd();
}

void Mp1HostMotion(s32 mot)
{
    if (mp1BowserSceneMdl < 0 || mp1HostMotPrc != NULL || mot >= mp1SceneHostMots) {
        return;
    }
    mp1HostMot = mot;
    mp1HostMotPrc = HuPrcChildCreate(Mp1HostMotionProc, 0x2004, 0x2000, 0, boardMainProc);
}

/* the thing Bowser sells (ovl 0x48 statue 0x28, ovl 0x49 cake 0x80, func_800F6C14 / func_800F6C10): it starts at
   lift 350 (above the picture) and turns 5 degrees a frame; when bought it floats down 2 a frame to its place, turns
   on until past -310 degrees, then bobs (sin x 4, 5 degrees a frame). MP1 runs at 30 frames: halves here. */
static HUPROCESS *mp1VisitPropPrc;
static Vec mp1VisitPropBase;
static float mp1VisitPropLift, mp1VisitPropLow, mp1VisitPropRot, mp1VisitPropBob;
static s32 mp1VisitPropLanded;

static void Mp1VisitPropProc(void)
{
    Vec p;

    while (1) {
        if (mp1VisitProp >= 0) {
            if (!mp1VisitPropLanded || mp1VisitPropRot >= -310.0f) {
                mp1VisitPropRot -= 2.5f;
                if (mp1VisitPropRot <= -360.0f) {
                    mp1VisitPropRot += 360.0f;
                }
            } else {
                mp1VisitPropLift = mp1VisitPropLow + sind(mp1VisitPropBob) * 4.0f;
                mp1VisitPropBob += 2.5f;
                if (mp1VisitPropBob >= 360.0f) {
                    mp1VisitPropBob -= 360.0f;
                }
            }
            p = mp1VisitPropBase;
            p.y += mp1VisitPropLift;
            BoardModelPosSetV(mp1VisitProp, &p);
            BoardModelRotYSet(mp1VisitProp, mp1VisitPropRot);
        }
        HuPrcVSleep();
    }
}

void Mp1VisitPropDrop(void)
{
    HuPrcSleep(20 * 2);
    while (mp1VisitPropLift > mp1VisitPropLow) {
        mp1VisitPropLift -= 1.0f;
        HuPrcVSleep();
    }
    mp1VisitPropLift = mp1VisitPropLow;
    mp1VisitPropLanded = TRUE;
    HuPrcSleep(40 * 2);
}

static void Mp1VisitPropStart(float high, float low)
{
    mp1VisitPropLift = high;
    mp1VisitPropLow = low;
    mp1VisitPropRot = -12.0f;
    mp1VisitPropBob = 0.0f;
    mp1VisitPropLanded = FALSE;
    mp1VisitPropPrc = HuPrcChildCreate(Mp1VisitPropProc, 0x2004, 0x2000, 0, boardMainProc);
}

static void Mp1VisitPropStop(void)
{
    if (mp1VisitPropPrc != NULL) {
        HuPrcKill(mp1VisitPropPrc);
        mp1VisitPropPrc = NULL;
    }
}

void Mp1BowserVisitBeginEx(s32 player, s32 dir, float bowserScale, const Vec *bowserAt, const Vec *playerAt,
    s32 propId, float propScale, float propRotY, const Vec *propAt)
{
    Mp1HostSceneBegin(player, dir, 6, bowserScale, bowserAt, playerAt, propId, propScale, propRotY, propAt);
}

void Mp1HostSceneBegin(s32 player, s32 dir, s32 hostId, float hostScale, const Vec *hostAt, const Vec *playerAt,
    s32 propId, float propScale, float propRotY, const Vec *propAt)
{
    Vec p;

    Mp3PlayerStop(player);
    mp1BowserSceneMdl = Mp1TalkSceneBeginEx(player, dir, hostId, hostScale, hostAt, playerAt, FALSE);
    mp1VisitProp = -1;
    if (propId >= 0 && propAt != NULL) {
        mp1VisitProp = Mp1ModelCreate(propId);
        if (mp1VisitProp >= 0) {
            p = *propAt;
            p.y = (propAt->y > 0.0f ? 0.0f : propAt->y) + MP1_SCENE_Y; /* y > 0: a lift (falls in) */
            BoardModelPosSetV(mp1VisitProp, &p);
            BoardModelRotYSet(mp1VisitProp, propRotY);
            if (propAt->y > 0.0f) { /* a lift: the thing for sale, starts high */
                mp1VisitPropBase = p;
                Mp1VisitPropStart(350.0f, propAt->y);
            }
            if (propScale != 1.0f) {
                BoardModelScaleSet(mp1VisitProp, propScale, propScale, propScale);
            }
        }
    }
    Mp1SceneFadeIn();
}

void Mp1BowserVisitBegin(s32 player, s32 dir, s32 propId, const Vec *propAt)
{
    static const Vec bowserAt = { -115.0f, 0.0f, 1120.0f };
    static const Vec playerAt = { 115.0f, 0.0f, 1520.0f };

    Mp1BowserVisitBeginEx(player, dir, 1.5f, &bowserAt, &playerAt, propId, 1.0f, -12.0f, propAt);
}

s16 Mp1VisitPropGet(void)
{
    return mp1VisitProp;
}

void Mp1BowserVisitEnd(s32 player)
{
    Mp1BowserSceneLeave(player);
    Mp1VisitPropStop();
    if (mp1VisitProp >= 0) {
        BoardModelKill(mp1VisitProp);
        mp1VisitProp = -1;
    }
}

void Mp1BowserSpaceExec(s32 player, s32 talkDir)
{
    static const u8 dir[8] = { 2, 12, 20, 32, 41, 49, 58, 71 };
    static const Vec bowserAt = { -115.0f, 0.0f, 1120.0f };
    static const Vec playerAt = { 115.0f, 0.0f, 1520.0f };

    Mp1MusEvent(MP1_MUS_BOWSER, 6);
    Mp3PlayerStop(player);
    mp1BowserSceneMdl = Mp1TalkSceneBegin(player, dir[GWBoardCustomGet() - GW_BOARD_CUSTOM_MP1_FIRST], 6, 1.5f,
        &bowserAt, &playerAt);
    Mp1BowserSpaceExecBody(player, talkDir);
    Mp1BowserSceneLeave(player);
    Mp1MusEventEnd();
}

/* ---- Chance Time (ovl 0x01, ChanceTime D51E0..DE6A0). Three blocks over the player: left and right show the four
   players' faces (dir 0x13 file 4: Mario Luigi Peach Yoshi Wario DK, 6 Bowser), the middle one the event (file 3).
   The player hits each one; the face it shows is the result (func_800FC3D0/800FDDD4/800FD0AC: list index at the
   hit). Once one face block stops, the other turns only through the three other players. The middle block turns
   through D_80101618 (19 faces; result 9, switch places, is never on it); pictures by result D_80101600.
   Bowser's Chance Time (flag 0x45: the Bowser Space's event, text 0xD0): the right block is stopped on Bowser
   ("I've stopped one especially for you"), the middle turns through 10/20/30 coins (D_80101310), and the left
   player's coins go to Bowser (func_800FF3F0: 0xD1, or 0xD2 when short, then 0xD3).
   Results (func_800FED28 sets D_80101324 coins / D_80101328 stars, left then right; nothing moved = func_800F9B50's
   "doesn't have any" lines 0xED / 0xEE / 0xF0 / 0xF4):
     0 / 1  left -> right / right -> left: 1 Star (0xEC)
     2 / 3, 5 / 6, 7 / 8   left -> right / right -> left: 10, 20, 30 Coins, or all the giver has (0xEB)
     4  swap Coins (0xEF)     9  switch places (0xF1, 0xF2 same space)     10  swap Stars (0xF3)
   Stage (12-21): the blocks are MP1's own models on a scene (func_800FE9D8 / func_800FF930): face block 0x130001
   and Bowser block 0x130002 (cubes of 100, x 0.8) at (-140 / 0 / 140, 230, 1400), their shadows 0x130000 (x 0.53)
   on the floor, the player under the middle (Bowser's: under the left, x -140) at z 1400, the Koopa referee
   0xA0072 (x 0.9, motions 0x73 0x74) beside them. The faces go on the cubes' textures like MP1's
   (Hu3DAnimCreate on mp1m130001_tex0-4, banks = the picture banks); guests' MP4 icons swap the anim in.
   GUESSES: the picture behind is the board's talk picture (ovl 0x01 calls no LoadBackgroundIndex; the star sale's
   dirs), the referee's spot (D_80101214 is set at run time), the other three players are not walked in (MP1:
   func_800F7E08 from x -800 / -700 / -600, z 800). TODO: coin / star transfer animations (func_800FAE60). ---- */
static const Mp1Mes mp1ChanceMes[] = {
#include "mp1board/chance_mes.inc"
};
#define CHANCE_MES(id) Mp1MesGet(mp1ChanceMes, sizeof(mp1ChanceMes) / sizeof(mp1ChanceMes[0]), (id))

static const u8 mp1ChanceSeq[19] = { 3, 0, 6, 4, 8, 2, 1, 5, 7, 10, 3, 0, 6, 4, 8, 2, 1, 5, 7 }; /* D_80101618 */
static const u8 mp1ChanceBowserSeq[6] = { 2, 5, 7, 2, 5, 7 };                               /* D_80101310 */
static const u8 mp1ChanceBank[11] = { 9, 10, 5, 1, 4, 6, 2, 7, 3, 0, 8 };                    /* D_80101600 */
static const s8 mp1ChanceGiver[11] = { 0, 1, 0, 1, -1, 0, 1, 0, 1, -1, -1 };                /* 0 left gives, 1 right */
static const s8 mp1ChanceAmount[11] = { 1, 1, 10, 10, 0, 20, 20, 30, 30, 0, 0 };

#define CHANCE_FACE_BOWSER 6
#define CHANCE_FRAMES 6        /* a face every 3 MP1 frames */
#define CHANCE_Y 112.0f
#define CHANCE_SCALE 2.0f

typedef struct {
    s16 grp;
    ANIMDATA *mid, *face, *own[4];
    s32 idx[3];     /* left, right, middle: list index */
    s32 timer[3];
    BOOL stop[3];
    s32 who[2];     /* players on the stopped face blocks */
    s32 list[2][4]; /* players a face block turns through */
    s32 listN[2];
    BOOL bowser;
    s16 blk[3];          /* the blocks' board models (-1: the old sprite look) */
    s16 anim[3][5];      /* their texture anims */
    ANIMDATA *animSrc[3];
    s32 animBank[3];
    s16 ref;             /* the Koopa referee (-1: none) */
    float bounce[3];     /* block hit bounce offset */
} Mp1Chance;

/* Sample one RGBA pixel from a GX ANIMBMP (supports CMPR, RGBA8, RGB5A3 used by character icons) */
static void Mp1SampleAnimBmp(const ANIMBMP *bmp, s32 x, s32 y, u8 out[4])
{
    const u8 *src = (const u8 *)bmp->data;
    s32 w = bmp->sizeX;
    s32 h = bmp->sizeY;
    u8 fmt = bmp->dataFmt & ANIM_BMP_FMTMASK;

    out[0] = out[1] = out[2] = out[3] = 0;
    if (src == NULL || x < 0 || y < 0 || x >= w || y >= h) {
        return;
    }
    if (fmt == ANIM_BMP_CMPR) {
        s32 bw = (w + 7) & ~7;
        s32 mbx = x >> 3;
        s32 mby = y >> 3;
        s32 sbx = (x >> 2) & 1;
        s32 sby = (y >> 2) & 1;
        s32 px = x & 3;
        s32 py = y & 3;
        const u8 *blk = src + ((mby * (bw >> 3) + mbx) * 4 + (sby * 2 + sbx)) * 8;
        u16 c0 = (u16)((blk[0] << 8) | blk[1]);
        u16 c1 = (u16)((blk[2] << 8) | blk[3]);
        u8 idx = (blk[4 + py] >> (6 - 2 * px)) & 3;
        u8 r0 = (u8)(((c0 >> 11) & 0x1F) * 255 / 31);
        u8 g0 = (u8)(((c0 >> 5) & 0x3F) * 255 / 63);
        u8 b0 = (u8)((c0 & 0x1F) * 255 / 31);
        u8 r1 = (u8)(((c1 >> 11) & 0x1F) * 255 / 31);
        u8 g1 = (u8)(((c1 >> 5) & 0x3F) * 255 / 63);
        u8 b1 = (u8)((c1 & 0x1F) * 255 / 31);

        if (idx == 0) {
            out[0] = r0; out[1] = g0; out[2] = b0; out[3] = 255;
        } else if (idx == 1) {
            out[0] = r1; out[1] = g1; out[2] = b1; out[3] = 255;
        } else if (c0 > c1) {
            if (idx == 2) {
                out[0] = (u8)((2 * r0 + r1) / 3);
                out[1] = (u8)((2 * g0 + g1) / 3);
                out[2] = (u8)((2 * b0 + b1) / 3);
            } else {
                out[0] = (u8)((r0 + 2 * r1) / 3);
                out[1] = (u8)((g0 + 2 * g1) / 3);
                out[2] = (u8)((b0 + 2 * b1) / 3);
            }
            out[3] = 255;
        } else if (idx == 2) {
            out[0] = (u8)((r0 + r1) / 2);
            out[1] = (u8)((g0 + g1) / 2);
            out[2] = (u8)((b0 + b1) / 2);
            out[3] = 255;
        }
    } else if (fmt == ANIM_BMP_RGBA8) {
        s32 bw = (w + 3) & ~3;
        s32 tile = (y >> 2) * (bw >> 2) + (x >> 2);
        s32 idx = (y & 3) * 4 + (x & 3);
        const u8 *t = src + tile * 64;

        out[3] = t[idx * 2];
        out[0] = t[idx * 2 + 1];
        out[1] = t[32 + idx * 2];
        out[2] = t[32 + idx * 2 + 1];
    } else if (fmt == ANIM_BMP_RGB5A3 || fmt == ANIM_BMP_RGB5A3_DUPE) {
        s32 bw = (w + 3) & ~3;
        s32 tile = (y >> 2) * (bw >> 2) + (x >> 2);
        s32 idx = (y & 3) * 4 + (x & 3);
        const u8 *p = src + (tile * 16 + idx) * 2;
        u16 v = (u16)((p[0] << 8) | p[1]);

        if (v & 0x8000) {
            out[0] = (u8)(((v >> 10) & 0x1F) * 255 / 31);
            out[1] = (u8)(((v >> 5) & 0x1F) * 255 / 31);
            out[2] = (u8)((v & 0x1F) * 255 / 31);
            out[3] = 255;
        } else {
            out[3] = (u8)(((v >> 12) & 0x7) * 255 / 7);
            out[0] = (u8)(((v >> 8) & 0xF) * 17);
            out[1] = (u8)(((v >> 4) & 0xF) * 17);
            out[2] = (u8)((v & 0xF) * 17);
        }
    }
}

/* Build a solid opaque 64x64 RGBA8 Chance-block face with the transparent character icon composited on top */
static ANIMDATA *Mp1ChanceOpaqueFace(ANIMDATA *src)
{
    u32 hdrSize = (sizeof(ANIMDATA) + sizeof(ANIMBANK) + sizeof(ANIMFRAME) + sizeof(ANIMPAT)
        + sizeof(ANIMLAYER) + sizeof(ANIMBMP) + 31) & ~31U;
    u32 pixSize = 64 * 64 * 4;
    u8 *mem;
    ANIMDATA *dst;
    ANIMBANK *bank;
    ANIMFRAME *frame;
    ANIMPAT *pat;
    ANIMLAYER *layer;
    ANIMBMP *bmp;
    u8 *pix;
    const ANIMBMP *sbmp;
    s32 x, y;

    if (src == NULL || src->bmp == NULL) {
        return src;
    }
    mem = HuMemDirectMallocNum(HEAP_MODEL, hdrSize + pixSize, HU_MEMNUM_OVL);
    if (mem == NULL) {
        return src;
    }
    memset(mem, 0, hdrSize + pixSize);
    dst = (ANIMDATA *)mem;
    bank = (ANIMBANK *)(dst + 1);
    frame = (ANIMFRAME *)(bank + 1);
    pat = (ANIMPAT *)(frame + 1);
    layer = (ANIMLAYER *)(pat + 1);
    bmp = (ANIMBMP *)(layer + 1);
    pix = mem + hdrSize;

    dst->bankNum = 1;
    dst->patNum = 1;
    dst->bmpNum = 1;
    dst->useNum = 1;
    dst->bank = bank;
    dst->pat = pat;
    dst->bmp = bmp;

    bank->timeNum = 1;
    bank->frame = frame;
    frame->pat = 0;
    frame->time = 1;

    pat->layerNum = 1;
    pat->centerX = 32;
    pat->centerY = 32;
    pat->sizeX = 64;
    pat->sizeY = 64;
    pat->layer = layer;

    layer->alpha = 255;
    layer->bmpNo = 0;
    layer->sizeX = 64;
    layer->sizeY = 64;

    bmp->pixSize = 32;
    bmp->dataFmt = ANIM_BMP_RGBA8;
    bmp->palNum = 0;
    bmp->sizeX = 64;
    bmp->sizeY = 64;
    bmp->dataSize = pixSize;
    bmp->palData = NULL;
    bmp->data = pix;

    sbmp = &src->bmp[0];
    for (y = 0; y < 64; y++) {
        for (x = 0; x < 64; x++) {
            u8 r, g, b;
            s32 tile = (y >> 2) * 16 + (x >> 2);
            s32 idx = (y & 3) * 4 + (x & 3);
            u8 *t = pix + tile * 64;

            if (x < 4 || x >= 60 || y < 4 || y >= 60) {
                r = 255; g = 204; b = 36; /* bright Chance block gold outer border */
            } else if (x < 6 || x >= 58 || y < 6 || y >= 58) {
                r = 196; g = 128; b = 16; /* inner gold bevel */
            } else {
                u8 fg[4];
                s32 sx = ((x - 6) * sbmp->sizeX) / 52;
                s32 sy = ((y - 6) * sbmp->sizeY) / 52;
                u32 a, ia;

                r = 244; g = 242; b = 232; /* solid warm cream face background */
                Mp1SampleAnimBmp(sbmp, sx, sy, fg);
                a = fg[3];
                ia = 255 - a;
                r = (u8)((fg[0] * a + r * ia) / 255);
                g = (u8)((fg[1] * a + g * ia) / 255);
                b = (u8)((fg[2] * a + b * ia) / 255);
            }
            t[idx * 2] = 255;
            t[idx * 2 + 1] = r;
            t[32 + idx * 2] = g;
            t[32 + idx * 2 + 1] = b;
        }
    }
    DCFlushRange(pix, pixSize);
    src->useNum = 1;
    HuSprAnimKill(src);
    return dst;
}

#define CHANCE_BLOCK_ID 0x130001
#define CHANCE_BOWSER_BLOCK_ID 0x130002
#define CHANCE_SHADOW_ID 0x130000
#define CHANCE_REF_ID 0x08 /* dir 0x0A file 0x72, the Koopa with flags (MP1 loads it as 0xA0072) */

/* puts picture 'src' bank 'bank' on all five textures of block b (MP1 changes the block's texture the same way) */
static void Mp1ChanceBlockTex(Mp1Chance *c, s32 b, ANIMDATA *src, s32 bank)
{
    char name[24];
    s16 mdl;
    s32 t;

    if (c->blk[b] < 0 || src == NULL) {
        return;
    }
    if (c->animSrc[b] != src) {
        mdl = BoardModelIDGet(c->blk[b]);
        for (t = 0; t < 5; t++) {
            if (c->anim[b][t] >= 0) {
                Hu3DAnimKill(c->anim[b][t]);
            }
            sprintf(name, "mp1m%02x_tex%d", CHANCE_BLOCK_ID, (int)t);
            c->anim[b][t] = Hu3DAnimCreate(src, mdl, name);
            if (c->anim[b][t] >= 0) {
                Hu3DAnimAttrSet(c->anim[b][t], HU3D_ANIM_ATTR_PAUSE);
            }
        }
        c->animSrc[b] = src;
        c->animBank[b] = -1;
    }
    if (c->animBank[b] != bank) {
        for (t = 0; t < 5; t++) {
            if (c->anim[b][t] >= 0) {
                Hu3DAnimBankSet(c->anim[b][t], bank);
            }
        }
        c->animBank[b] = bank;
    }
}

static void Mp1ChanceDraw3D(Mp1Chance *c, s32 cursor)
{
    static const float x[3] = { -140.0f, 140.0f, 0.0f }; /* left, right, middle */
    s32 b;

    for (b = 0; b < 3; b++) {
        float sc = 0.8f * ((b == cursor) ? 1.15f : 1.0f);

        if (c->blk[b] < 0) {
            continue;
        }
        BoardModelScaleSet(c->blk[b], sc, sc, sc);
        BoardModelPosSet(c->blk[b], x[b], 230.0f + MP1_SCENE_Y + ((b == cursor) ? 8.0f : 0.0f) + c->bounce[b], 1400.0f);
        if (b == 2) {
            s32 r = c->bowser ? mp1ChanceBowserSeq[c->idx[2] % 6] : mp1ChanceSeq[c->idx[2] % 19];
            Mp1ChanceBlockTex(c, 2, c->mid, mp1ChanceBank[r]);
        }
        else if (!(c->bowser && b == 1)) {
            s32 p = c->list[b][c->idx[b]];
            s32 ch = GWPlayer[p].character;

            if ((ch >= 0 && ch < 6 && CharGuestGet(ch) == CHAR_GUEST_NONE) || c->own[p] == NULL) {
                Mp1ChanceBlockTex(c, b, c->face, (ch >= 0 && ch < 6) ? ch : 0);
            }
            else {
                Mp1ChanceBlockTex(c, b, c->own[p], 0);
            }
        }
    }
}

static void Mp1ChanceFaceList(Mp1Chance *c, s32 b, s32 skip)
{
    s32 i;

    c->listN[b] = 0;
    for (i = 3; i >= 0; i--) { /* func_800FC3D0: index - 1 & 3 */
        if (i != skip) {
            c->list[b][c->listN[b]++] = i;
        }
    }
    c->idx[b] %= c->listN[b];
}

static void Mp1ChanceDraw(Mp1Chance *c, s32 cursor)
{
    static const float x[3] = { 188.0f, 388.0f, 288.0f }; /* left, right, middle */
    s32 b;

    if (c->blk[2] >= 0) {
        Mp1ChanceDraw3D(c, cursor);
        return;
    }
    if (c->grp == -1) {
        return;
    }

    for (b = 0; b < 3; b++) {
        float sc = CHANCE_SCALE * ((b == cursor) ? 1.2f : 1.0f);
        s32 r;

        HuSprPosSet(c->grp, b, x[b], CHANCE_Y);
        HuSprScaleSet(c->grp, b, sc, sc);
        if (b == 2) {
            r = c->bowser ? mp1ChanceBowserSeq[c->idx[2] % 6] : mp1ChanceSeq[c->idx[2] % 19];
            HuSprBankSet(c->grp, 2, mp1ChanceBank[r]);
        }
        else if (c->bowser && b == 1) {
            HuSprBankSet(c->grp, 1, CHANCE_FACE_BOWSER);
        }
        else {
            s32 p = c->list[b][c->idx[b]];
            s32 ch = GWPlayer[p].character;

            s32 q;

            /* MP1's own faces for its six characters; the others show their MP4 icon (board.bin 0x3B + character,
               as orbmp6.c does), member 3 + block * 4 + player */
            HuSprBankSet(c->grp, b, (ch >= 0 && ch < 6) ? ch : 0);
            HuSprTPLvlSet(c->grp, b, ((ch >= 0 && ch < 6 && CharGuestGet(ch) == CHAR_GUEST_NONE) || c->own[p] == NULL) ? 1.0f : 0.0f);
            for (q = 0; q < 4; q++) {
                if (c->own[q] != NULL) {
                    HuSprPosSet(c->grp, 3 + b * 4 + q, x[b], CHANCE_Y);
                    HuSprScaleSet(c->grp, 3 + b * 4 + q, sc * 0.5f, sc * 0.5f);
                    HuSprTPLvlSet(c->grp, 3 + b * 4 + q, (q == p) ? 1.0f : 0.0f);
                }
            }
        }
    }
}

static s32 Mp1ChanceHit(Mp1Chance *c, s32 b)
{
    s32 r;

    c->stop[b] = TRUE;
    Mp1SePlay(0x7B); /* TODO: the block hit sound */
    if (b == 2) {
        return c->bowser ? mp1ChanceBowserSeq[c->idx[2] % 6] : mp1ChanceSeq[c->idx[2] % 19];
    }
    if (c->bowser && b == 1) {
        return -1;
    }
    c->who[b] = c->list[b][c->idx[b]];
    if (!c->stop[b ^ 1] && !(c->bowser && b == 0)) {
        Mp1ChanceFaceList(c, b ^ 1, c->who[b]); /* the other face block: the three others */
    }
    r = c->who[b];
    return r;
}

/* the player stops the blocks: TRUE once all three stand; *result = the middle block */
/* func_800F8A6C: when a block stops (and at the result) the referee waves his flags (MP1 motion 2 = file 0xA0074) with
   the whistle 0x55 for 16 MP1 frames, then goes back to motion 0 = 0xA0072, the FORM's own pose. Our rows number the
   MTNX files after the FORM from 0 (0 = 0xA0073, 1 = 0xA0074), so rest = our motion 0 held at frame 0 (a guess for
   the FORM pose) and the wave = our motion 1 */
static void Mp1ChanceRefRest(Mp1Chance *c)
{
    if (c->ref >= 0) {
        BoardModelMotionStart(c->ref, 0, HU3D_MOTATTR_PAUSE);
        BoardModelMotionTimeSet(c->ref, 0.0f);
    }
}

static void Mp1ChanceRefWave(Mp1Chance *c)
{
    Mp1ModelRow *row = Mp1ModelRowGet(CHANCE_REF_ID);
    s32 se;

    if (c->ref < 0) {
        HuPrcSleep(32);
        return;
    }
    se = Mp1SePlay(0x55);
    if (row != NULL && row->mots > 1) {
        BoardModelMotionStart(c->ref, 1, HU3D_MOTATTR_LOOP);
    }
    HuPrcSleep(32);
    if (se >= 0) {
        HuAudFXStop(se);
    }
    Mp1ChanceRefRest(c);
}

static void Mp1ChanceSpinStep(Mp1Chance *c)
{
    s32 b;

    for (b = 0; b < 3; b++) {
        if (c->stop[b] || (c->bowser && b == 1)) {
            continue;
        }
        if (--c->timer[b] <= 0) {
            c->timer[b] = CHANCE_FRAMES;
            c->idx[b]++;
            if (b < 2) {
                c->idx[b] %= c->listN[b];
            }
        }
    }
}

static s32 Mp1ChanceBlocks(Mp1Chance *c, s32 player)
{
    static const float sx[3] = { -140.0f, 140.0f, 0.0f };
    s32 cursor = 0;
    s32 comWait = 30 + BoardRandMod(60);
    s32 result = 0;
    s32 left = c->bowser ? 2 : 3;
    float px = c->bowser ? -140.0f : 0.0f;
    BOOL walking = FALSE;
    s32 b, i;

    while (left > 0) {
        Mp1ChanceSpinStep(c);
        if (c->stop[cursor] || (c->bowser && cursor == 1)) {
            for (i = 0; i < 3; i++) {
                if (!c->stop[i] && !(c->bowser && i == 1)) {
                    cursor = i;
                    break;
                }
            }
        }
        if (c->blk[2] >= 0) {
            float dx = sx[cursor] - px;

            if (dx > 12.0f || dx < -12.0f) {
                px += (dx > 0.0f) ? 12.0f : -12.0f;
                BoardPlayerPosSet(player, px, MP1_SCENE_Y, 1400.0f);
                BoardPlayerRotYSet(player, (dx > 0.0f) ? 90.0f : -90.0f);
                if (!walking) {
                    BoardPlayerMotionStart(player, 3, HU3D_MOTATTR_LOOP);
                    walking = TRUE;
                }
            } else if (walking || px != sx[cursor]) {
                px = sx[cursor];
                BoardPlayerPosSet(player, px, MP1_SCENE_Y, 1400.0f);
                BoardPlayerRotYSet(player, 0.0f);
                BoardPlayerIdleSet(player);
                walking = FALSE;
            }
        }
        if (GWPlayer[player].com) {
            if (--comWait <= 0) {
                b = cursor;
                comWait = 30 + BoardRandMod(60);
                goto hit;
            }
        }
        else {
            s32 port = GWPlayer[player].port;
            u16 rep = HuPadBtnRep[port] | HuPadDStkRep[port];

            if (rep & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
                /* screen order left (0), middle (2), right (1) */
                static const s32 order[3] = { 0, 2, 1 };
                s32 at = (cursor == 0) ? 0 : (cursor == 2) ? 1 : 2;
                s32 step = (rep & PAD_BUTTON_LEFT) ? -1 : 1;

                for (i = 0; i < 2; i++) {
                    at += step;
                    if (at < 0 || at > 2) {
                        break;
                    }
                    if (!c->stop[order[at]] && !(c->bowser && order[at] == 1)) {
                        cursor = order[at];
                        Mp1SePlay(0x2D); /* TODO: cursor sound */
                        break;
                    }
                }
            }
            if (HuPadBtnDown[port] & PAD_BUTTON_A) {
                b = cursor;
                goto hit;
            }
        }
        Mp1ChanceDraw(c, cursor);
        HuPrcVSleep();
        continue;
hit:
        if (c->blk[2] >= 0) {
            /* Finish walking underneath the chosen block before jumping up to hit it */
            while (px != sx[b]) {
                float dx = sx[b] - px;

                Mp1ChanceSpinStep(c);
                if (dx > 14.0f || dx < -14.0f) {
                    px += (dx > 0.0f) ? 14.0f : -14.0f;
                    BoardPlayerRotYSet(player, (dx > 0.0f) ? 90.0f : -90.0f);
                    if (!walking) {
                        BoardPlayerMotionStart(player, 3, HU3D_MOTATTR_LOOP);
                        walking = TRUE;
                    }
                } else {
                    px = sx[b];
                }
                BoardPlayerPosSet(player, px, MP1_SCENE_Y, 1400.0f);
                Mp1ChanceDraw(c, b);
                HuPrcVSleep();
            }
            walking = FALSE;
            BoardPlayerRotYSet(player, 0.0f);
            BoardPlayerMotionStart(player, 11, 0); /* MP4's jump at a block */
            for (i = 1; i <= 16; i++) {
                float py = 105.0f * sind(180.0f * i / 16.0f);

                if (i < 8) {
                    Mp1ChanceSpinStep(c);
                } else if (i == 8) {
                    s32 hitRes = Mp1ChanceHit(c, b);

                    if (b == 2) {
                        result = hitRes;
                    }
                    c->bounce[b] = 28.0f;
                } else if (c->bounce[b] > 0.0f) {
                    c->bounce[b] -= 3.5f;
                    if (c->bounce[b] < 0.0f) {
                        c->bounce[b] = 0.0f;
                    }
                }
                BoardPlayerPosSet(player, px, MP1_SCENE_Y + py, 1400.0f);
                Mp1ChanceDraw(c, -1);
                HuPrcVSleep();
            }
            c->bounce[b] = 0.0f;
            BoardPlayerPosSet(player, px, MP1_SCENE_Y, 1400.0f);
        } else {
            BoardPlayerMotionStart(player, 11, 0); /* MP4's jump at a block */
            i = Mp1ChanceHit(c, b);
            if (b == 2) {
                result = i;
            }
        }
        left--;
        Mp1ChanceDraw(c, -1);
        Mp1ChanceRefWave(c);
        BoardPlayerIdleSet(player);
    }
    Mp1ChanceDraw(c, -1);
    return result;
}

static void Mp1ChanceResult(Mp1Chance *c, s32 r)
{
    s32 l = c->who[0], rt = c->who[1];
    s32 giver, taker, n;
    u32 mes;

    if (r == 4) {
        s32 a = BoardPlayerCoinsGet(l), b = BoardPlayerCoinsGet(rt);

        BoardWinInsertMesSet(GWPlayer[l].character, 0);
        BoardWinInsertMesSet(GWPlayer[rt].character, 1);
        if (a == b) {
            Mp1Say(CHANCE_MES(0xF0), -1); /* func_800F9B50: nothing moves */
            return;
        }
        Mp1Say(CHANCE_MES(0xEF), -1);
        BoardPlayerCoinsAdd(l, b - a);
        BoardPlayerCoinsAdd(rt, a - b);
        return;
    }
    if (r == 10) {
        s32 a = GWStarsGet(l), b = GWStarsGet(rt);

        BoardWinInsertMesSet(GWPlayer[l].character, 0);
        BoardWinInsertMesSet(GWPlayer[rt].character, 1);
        if (a == b) {
            Mp1Say(CHANCE_MES(0xF4), -1);
            return;
        }
        Mp1Say(CHANCE_MES(0xF3), -1);
        BoardPlayerStarsAdd(l, b - a);
        BoardPlayerStarsAdd(rt, a - b);
        return;
    }
    if (r == 9) {
        OSReport("mp1: Chance Time switch places is not on MP1's block\n");
        return;
    }
    giver = mp1ChanceGiver[r] ? rt : l;
    taker = mp1ChanceGiver[r] ? l : rt;
    BoardWinInsertMesSet(GWPlayer[giver].character, 0);
    BoardWinInsertMesSet(GWPlayer[taker].character, 1);
    BoardWinInsertMesSet(PPC_MES_PTR("Coins"), 2);
    if (r <= 1) {
        n = (GWStarsGet(giver) > 0) ? 1 : 0;
        mes = n ? CHANCE_MES(0xEC) : CHANCE_MES(0xEE);
    }
    else {
        n = BoardPlayerCoinsGet(giver);
        if (n > mp1ChanceAmount[r]) {
            n = mp1ChanceAmount[r];
        }
        mes = n ? CHANCE_MES(0xEB) : CHANCE_MES(0xED);
    }
    Mp1Say(mes, -1);
    if (n == 0) {
        return;
    }
    if (r <= 1) {
        BoardPlayerStarsAdd(giver, -n);
        BoardPlayerStarsAdd(taker, n);
    }
    else {
        BoardPlayerCoinsAdd(giver, -n);
        BoardPlayerCoinsAdd(taker, n);
    }
}

static void Mp1ChanceBowserResult(Mp1Chance *c, s32 r)
{
    s32 l = c->who[0];
    s32 face = mp1ChanceAmount[r];
    s32 n = BoardPlayerCoinsGet(l);

    if (n > face) {
        n = face;
    }
    sprintf(mp1Num[0], "%d", n);
    BoardWinInsertMesSet(GWPlayer[l].character, 0);
    BoardWinInsertMesSet(PPC_MES_PTR(mp1Num[0]), 1);
    Mp1Say((n < face) ? BOWSER_MES(0xD2) : BOWSER_MES(0xD1), -1);
    BoardPlayerCoinsAdd(l, -n);
    Mp1Say(BOWSER_MES(0xD3), -1);
}

static void Mp1ChanceTimeExecBody(s32 player, BOOL bowser)
{
    Mp1Chance c;
    void *data;
    s32 r, i;
    BOOL stage = FALSE;

    memset(&c, 0, sizeof(c));
    BoardRollDispSet(0);
    c.bowser = bowser;
    c.grp = -1;
    c.ref = -1;
    for (i = 0; i < 3; i++) {
        c.blk[i] = -1;
        c.anim[i][0] = c.anim[i][1] = c.anim[i][2] = c.anim[i][3] = c.anim[i][4] = -1;
    }
    for (i = 0; i < 3; i++) {
        c.timer[i] = CHANCE_FRAMES + i * 2;
    }
    c.idx[0] = 0;
    c.idx[1] = 2;
    Mp1ChanceFaceList(&c, 0, -1);
    Mp1ChanceFaceList(&c, 1, -1);
    if (HuDataDirFileCountGet(DATA_MAKE_NUM(DATADIR_W01, 0)) > MP1_FILE_CHANCE_FACES) {
        data = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, MP1_FILE_CHANCE_MID), HU_MEMNUM_OVL, HEAP_MODEL);
        c.mid = (data != NULL) ? HuSprAnimRead(data) : NULL;
        data = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, MP1_FILE_CHANCE_FACES), HU_MEMNUM_OVL, HEAP_MODEL);
        c.face = (data != NULL) ? HuSprAnimRead(data) : NULL;
    }
    if (c.mid != NULL && c.face != NULL && Mp1ModelRowGet(CHANCE_BLOCK_ID) != NULL) {
        /* MP1's stage (see above) */
        static const u8 dir[8] = { 2, 11, 20, 29, 41, 49, 58, 71 };
        static const float sx[3] = { -140.0f, 140.0f, 0.0f };
        Vec playerAt, faceAt;
        playerAt.x = bowser ? -140.0f : 0.0f;
        playerAt.y = 0.0f;
        playerAt.z = 1400.0f;
        faceAt = playerAt;
        faceAt.z = 3000.0f; /* toward the camera */
        Mp1EventSceneBeginDark(player, dir[(GWBoardCustomGet() - GW_BOARD_CUSTOM_MP1_FIRST) & 7], &playerAt, &faceAt);
        if (mp1ScenePic != NULL) {
            /* Pull Chance Time camera back slightly so blocks and referee do not overlap corner player cards */
            mp1SceneEye.y += 45.0f;
            mp1SceneEye.z += 420.0f;
            mp1SceneFov += 3.0f;
            Mp3SceneSet(mp1ScenePic, mp1SceneFov, &mp1SceneEye, &mp1SceneLook, 20.0f, 20000.0f);
        }
        stage = TRUE;
        for (i = 0; i < 3; i++) {
            s16 sh = Mp1EventModel(CHANCE_SHADOW_ID, sx[i], 0.5f, 1400.0f, 0.0f, 1.0f);

            if (sh >= 0) {
                BoardModelScaleSet(sh, 0.53f, 1.0f, 0.53f);
            }
            c.blk[i] = Mp1EventModel((bowser && i == 1) ? CHANCE_BOWSER_BLOCK_ID : CHANCE_BLOCK_ID, sx[i], 230.0f, 1400.0f, 0.0f, 0.8f);
        }
        c.ref = Mp1EventModel(CHANCE_REF_ID, -300.0f, 0.0f, 1330.0f, 25.0f, 0.9f);
        Mp1ChanceRefRest(&c);
        for (i = 0; i < 4; i++) {
            s32 ch = GWPlayer[i].character;
            if (ch >= 6 || CharGuestGet(ch) != CHAR_GUEST_NONE) {
                c.own[i] = Mp1ChanceOpaqueFace(HuSprAnimReadFile(DATA_MAKE_NUM(DATADIR_BOARD, 0x3B + (ch & 7))));
            }
        }
        if (c.blk[2] < 0) {
            OSReport("mp1: Chance Time stage models missing, blocks drawn as pictures\n");
        }
        Mp1ChanceDraw(&c, -1);
        Mp1SceneFadeIn();
    }
    if (c.blk[2] < 0 && c.mid != NULL && c.face != NULL) {
        c.grp = HuSprGrpCreate(3 + 8);
        HuSprGrpMemberSet(c.grp, 0, HuSprCreate(c.face, 0x0B, 0));
        HuSprGrpMemberSet(c.grp, 1, HuSprCreate(c.face, 0x0B, 0));
        HuSprGrpMemberSet(c.grp, 2, HuSprCreate(c.mid, 0x0B, 0));
        for (i = 0; i < 3; i++) {
            HuSprAttrSet(c.grp, i, HUSPR_ATTR_NOANIM);
        }
        for (i = 0; i < 4; i++) {
            s32 ch = GWPlayer[i].character;
            if (ch >= 6 || CharGuestGet(ch) != CHAR_GUEST_NONE) {
                if (c.own[i] == NULL) {
                    c.own[i] = HuSprAnimReadFile(DATA_MAKE_NUM(DATADIR_BOARD, 0x3B + (ch & 7)));
                }
                if (c.own[i] != NULL) {
                    HuSprGrpMemberSet(c.grp, 3 + i, HuSprCreate(c.own[i], 0x0A, 0));
                    HuSprGrpMemberSet(c.grp, 7 + i, HuSprCreate(c.own[i], 0x0A, 0));
                }
            }
        }
        Mp1ChanceDraw(&c, -1);
    }
    else if (c.blk[2] < 0) {
        OSReport("mp1: Chance Time pictures (board files %d/%d) missing\n", MP1_FILE_CHANCE_MID, MP1_FILE_CHANCE_FACES);
    }
    if (bowser) {
        Mp1Say(BOWSER_MES(0xD0), -1);
    }
    else {
        Mp1SePlay(0x91);
        Mp1Say(CHANCE_MES(0xEA), -1);
    }
    r = Mp1ChanceBlocks(&c, player);
    Mp1ChanceRefWave(&c); /* the referee calls the result */
    if (bowser) {
        Mp1ChanceBowserResult(&c, r);
    }
    else {
        Mp1ChanceResult(&c, r);
    }
    if (c.grp != -1) {
        HuSprGrpKill(c.grp);
    }
    if (stage) {
        Mp1EventSceneEnd(player); /* kills the blocks (and their anims) */
    }
    if (c.grp == -1) {
        if (c.mid != NULL) {
            c.mid->useNum = 1;
            HuSprAnimKill(c.mid);
        }
        if (c.face != NULL) {
            c.face->useNum = 1;
            HuSprAnimKill(c.face);
        }
        for (i = 0; i < 4; i++) {
            if (c.own[i] != NULL) {
                c.own[i]->useNum = 1;
                HuSprAnimKill(c.own[i]);
            }
        }
    }
}

void Mp1ChanceTimeExec(s32 player, BOOL bowser)
{
    Mp1MusEvent(MP1_MUS_CHANCE, 4);
    Mp1ChanceTimeExecBody(player, bowser);
    Mp1MusEventEnd();
}

/* landings every MP1 board shares (each overlay's act-3 table + space.c's types) */
BOOL Mp1LandCommon(s32 player, s32 space)
{
    switch (BoardSpaceTypeGet(0, space)) {
        case MP1_MP4TYPE_MINIGAME:
            Mp3PlayerStop(player);
            if (Mp1MgOvl(0) == DLL_NONE) {
                return TRUE; /* v17z426: no MP1 minigames in this build (mp1mg_none.c): the space does nothing */
            }
            Mp1MgSpaceStart(player); /* leaves the board; Mp1MgReturn pays when it is back */
            return TRUE;
        case 3: /* Bowser Space */
            if (BowserModeIsActive()) {
                return FALSE; /* Bowser Mode has its own Bowser */
            }
            Mp1BowserSpaceExec(player, -1);
            return TRUE;
    }
    if (Mp1StarSpotKind(space) == 2 || BoardSpaceTypeGet(0, space) == MP3_MP4TYPE_CHANCE) {
        /* an old star spot (DK func_800F970C) or a board's own Chance Space (Peach func_800F79BC) */
        Mp1ChanceTimeExec(player, FALSE);
        return TRUE;
    }
    return FALSE; /* MP4 type 4 = MP1's Mushroom Space: space.c -> mushroom.c -> item2.c Item1MushroomExec on MP1 boards */
}
