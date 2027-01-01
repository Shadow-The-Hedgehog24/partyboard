/* Mario Party 6 minigame port: characters (include/mp6/mp6char.h).
 *
 * Every player plays in the body they picked (MP4 heroes, guests, N64 skins, Lancelot, Shadow, Pangoro, Koopa Kid ...):
 * the model always comes from MP4's CharModelCreate. MP6 code sees MP6 character numbers (GwPlayerConf[].charNo):
 * the character's own MP6 number when MP6 has it (heroes, Toad, Toadette, Boo, Koopa Kid), else a free number 0-10 (lowest first),
 * so every MP6 per-character table has a row. The calls below change the number back to MP4's.
 *
 * Moves: MP6's hero rigs are MP4's (24 of MP6's Mario moves are MP4's own), so an MP4 hero plays MP6's own
 * moves: data/mp6mot_<hero>.bin (DATADIR_MP6MOT0 + MP4 slot; file k = MP6 <hero>mot.bin file k, 200 + j = <hero>.bin
 * file j). Everyone else (Donkey Kong, guests, own-body characters) gets the same move from MP4 where MP4 has it
 * (MP6 -> MP4 twin table) and MP4's idle otherwise, never a hero's MP6 move on another rig (the v17z223 MP7 rule:
 * a hero move on Bowser's rig = T-pose). Game-folder moves (per character files in m6NN.bin) go the same way. */
#include "mp6/mp6compat.h"
#include "game/charhook.h"
#include "game/msm.h"

SHARED_SYM extern HU3DLIGHT Hu3DLocalLight[0x20]; /* main.dol hsfman.c */
extern char *MakeObjectName(char *name);

/* ---- the number map ---- */

static s8 mp6ChrGame[8];               /* MP4 slot -> MP6 number */
static s8 mp6ChrEngine[MP6_CHARNO_MAX]; /* MP6 number -> MP4 slot, -1 nobody */
static HU3DMODELID mp6ChrModel[8];
static s16 mp6ChrTiming[8];
static s16 mp6ChrTimingPrev[8];
static HU3DMOTID mp6ChrMotPrev[8];
static float mp6ChrTimePrev[8];
static s16 mp6ChrMarkMot[8]; /* the move seen last frame, how far it was, and whether it passed its mark */
static float mp6ChrMarkTime[8];
static u8 mp6ChrMarkF[8];
static s16 mp6MotNowStart[HU3D_MOTION_MAX];
static s16 mp6MotNowEnd[HU3D_MOTION_MAX];
static s16 mp6ChrVoicePan[8];
static s16 mp6ChrVoiceVol[8];
#define MP6_SND_DONE_MAX 32
static int mp6SndDone[MP6_SND_DONE_MAX]; /* sound handles already seen to, newest over oldest */
static s16 mp6SndDonePos;
static int mp6CharLastHandle[8];

/* MP4 slot -> the character's own MP6 number, -1 when MP6 does not have it */
static s16 Mp6ChrOwn(s16 slot)
{
    static const s8 heroTbl[8] = { 0, 1, 2, 3, 4, -1, 5, 6 }; /* Mario Luigi Peach Yoshi Wario (DK) Daisy Waluigi */
    s16 guest;

    if (slot < 0 || slot >= 8) {
        return -1;
    }
    guest = CharGuestGet(slot);
    if (guest >= 0) {
        /* MP4 guests: 0 Toad, 1 Toadette, 2 Boo, 5 Koopa Kid have MP6 numbers; Birdo, Dry Bones, Bowser and the
           own-body guests do not */
        return guest == 0 ? MP6_CHARNO_KINOPIO : guest == 1 ? MP6_CHARNO_KINOPIKO : guest == 2 ? MP6_CHARNO_TERESA
            : guest == 5 ? MP6_CHARNO_MINIKOOPA : -1;
    }
    return heroTbl[slot];
}

/* TRUE: this MP4 slot is an MP4 hero body that can play MP6's own moves */
static BOOL Mp6ChrMp6Moves(s16 slot)
{
    static s8 have[8]; /* 0 unknown, 1 data/mp6mot_<hero>.bin on the disc, 2 missing */
    static const char *path[8] = {
        "data/mp6mot_mario.bin", "data/mp6mot_luigi.bin", "data/mp6mot_peach.bin", "data/mp6mot_yoshi.bin",
        "data/mp6mot_wario.bin", "data/mp6mot_donkey.bin", "data/mp6mot_daisy.bin", "data/mp6mot_waluigi.bin",
    };

    if (slot < 0 || slot >= 8 || slot == 5 || CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0) {
        return FALSE;
    }
    if (have[slot] == 0) {
        have[slot] = (DVDConvertPathToEntrynum((char *)path[slot]) >= 0) ? 1 : 2;
        if (have[slot] == 2) {
            OSReport("mp6char: no %s, MP4 moves stand in\n", path[slot]);
        }
    }
    return have[slot] == 1;
}

void Mp6CharMapInit(void)
{
    s32 i, j;
    s16 c, own;

    for (i = 0; i < 8; i++) {
        mp6ChrGame[i] = -1;
        mp6ChrModel[i] = HU3D_MODELID_NONE;
        mp6ChrTiming[i] = 0;
        mp6ChrTimingPrev[i] = 0;
        mp6ChrMotPrev[i] = HU3D_MOTID_NONE;
        mp6ChrTimePrev[i] = -1.0f;
        mp6ChrMarkMot[i] = -1;
        mp6ChrMarkTime[i] = 0.0f;
        mp6ChrMarkF[i] = FALSE;
        mp6ChrVoicePan[i] = MSM_PAN_CENTER;
        mp6ChrVoiceVol[i] = MSM_VOL_MAX;
        mp6CharLastHandle[i] = 0;
    }
    for (i = 0; i < HU3D_MOTION_MAX; i++) {
        mp6MotNowStart[i] = -1;
        mp6MotNowEnd[i] = -1;
    }
    for (i = 0; i < MP6_CHARNO_MAX; i++) {
        mp6ChrEngine[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        c = GWPlayerCfg[i].character;
        own = Mp6ChrOwn(c);
        if (c >= 0 && c < 8 && own >= 0 && mp6ChrEngine[own] < 0 && mp6ChrGame[c] < 0) {
            mp6ChrEngine[own] = c;
            mp6ChrGame[c] = own;
        }
    }
    for (i = 0; i < 4; i++) {
        c = GWPlayerCfg[i].character;
        if (c < 0 || c >= 8 || mp6ChrGame[c] >= 0) {
            continue;
        }
        for (j = 0; j < MP6_CHARNO_NUM; j++) {
            if (mp6ChrEngine[j] < 0) {
                break;
            }
        }
        if (j < MP6_CHARNO_NUM) {
            mp6ChrEngine[j] = c;
            mp6ChrGame[c] = j;
        }
    }
    OSReport("mp6 chars: %d>%d %d>%d %d>%d %d>%d\n", GWPlayerCfg[0].character, Mp6ChrToGame(GWPlayerCfg[0].character),
        GWPlayerCfg[1].character, Mp6ChrToGame(GWPlayerCfg[1].character), GWPlayerCfg[2].character,
        Mp6ChrToGame(GWPlayerCfg[2].character), GWPlayerCfg[3].character, Mp6ChrToGame(GWPlayerCfg[3].character));
}

s16 Mp6ChrToGame(s16 slot)
{
    if (slot < 0 || slot >= 8) {
        return slot;
    }
    if (mp6ChrGame[slot] >= 0) {
        return mp6ChrGame[slot];
    }
    /* not playing (MP6 code asks about every character in some tables): its own number if free */
    if (Mp6ChrOwn(slot) >= 0 && mp6ChrEngine[Mp6ChrOwn(slot)] < 0) {
        return Mp6ChrOwn(slot);
    }
    return 0;
}

s16 Mp6ChrToEngine(s16 charNo)
{
    static const s8 ownTbl[MP6_CHARNO_MAX] = { 0, 1, 2, 3, 4, 6, 7, 0, 0, 0, 0, 0, 0, 0 };

    if (charNo < 0 || charNo >= MP6_CHARNO_MAX) {
        return charNo < 0 ? charNo : 0;
    }
    if (mp6ChrEngine[charNo] >= 0) {
        return mp6ChrEngine[charNo];
    }
    return ownTbl[charNo];
}

s16 Mp6ChrTwin(s16 slot)
{
    return Mp6ChrMp6Moves(slot) ? Mp6ChrOwn(slot) : -1;
}

/* Custom display name for an active MP6 character slot when it holds Donkey Kong or a guest */
const char *Mp6ChrCustomNameGet(s16 charNo)
{
    s16 slot;
    s16 guest;
    const char *name;

    if (charNo < 0 || charNo >= MP6_CHARNO_MAX) {
        return NULL;
    }
    slot = mp6ChrEngine[charNo];
    if (slot < 0 || slot >= 8) {
        return NULL;
    }
    guest = CharGuestGet(slot);
    if (guest >= 0) {
        name = CharGuestNameGet(slot);
        if (name != NULL && name[0] != '\0') {
            return name;
        }
    }
    if (slot == 5 && guest < 0) {
        return "Donkey Kong";
    }
    return NULL;
}

/* ---- MP6 move numbers -> MP4 data numbers ---- */

/* MP6 <char>mot.bin file -> MP4 mariomot.bin file with the same/matched full-body or overlay move, -1 none */
static const s16 mp6MotTwin[][2] = {
    { 0, 0 }, { 1, 2 }, { 2, 3 }, { 3, 5 }, { 4, 6 }, { 5, 7 }, { 6, 23 }, { 7, 24 },
    { 8, 8 }, { 9, 9 }, { 10, 10 }, { 11, 47 }, { 12, 96 }, { 13, 53 }, { 14, 54 }, { 15, 12 },
    { 16, 13 }, { 17, 15 }, { 18, 16 }, { 19, 17 }, { 20, 19 }, { 21, 21 }, { 22, 22 }, { 23, 26 },
    { 24, 27 }, { 25, 28 }, { 26, 43 }, { 30, 27 }, { 32, 71 }, { 34, 20 }, { 35, 30 }, { 36, 72 },
    { 37, 73 }, { 38, 75 }, { 39, 23 }, { 40, 114 }, { 41, 23 }, { 42, 114 }, { 43, 51 }, { 44, 26 },
    { 46, 31 }, { 49, 98 }, { 50, 20 }, { 63, 91 }, { 67, 118 }, { 76, 2 }, { 77, 78 }, { 85, 66 },
    { 89, 63 }, { 95, 0 }, { 96, 2 }, { 97, 3 }, { 101, 0 }, { 106, 50 }, { 108, 0 }, { 109, 49 },
    { 111, 3 }, { 115, 66 }, { 116, 66 }, { 118, 21 }, { 120, 0 }, { 122, 2 }, { 124, 75 },
};
/* MP6 <char>.bin (model archive) file -> MP4 mariomot.bin file */
static const s16 mp6BinTwin[][2] = {
    { 4, 0 }, { 5, 2 }, { 6, 3 }, { 7, 5 }, { 8, 6 }, { 9, 7 }, { 10, 23 }, { 11, 24 },
    { 12, 8 }, { 13, 9 }, { 14, 10 }, { 15, 47 }, { 16, 96 }, { 17, 53 }, { 18, 54 }, { 19, 12 },
    { 20, 13 }, { 21, 14 }, { 22, 15 }, { 23, 16 }, { 24, 17 }, { 25, 19 }, { 26, 21 }, { 27, 22 },
    { 28, 25 }, { 29, 26 }, { 30, 27 }, { 31, 28 }, { 32, 66 }, { 33, 42 }, { 34, 43 }, { 37, 28 },
    { 38, 19 }, { 39, 0 }, { 41, 27 },
    { 43, 88 }, { 44, 89 }, { 45, 71 }, { 47, 20 }, { 48, 30 }, { 49, 72 }, { 50, 73 }, { 51, 75 },
    { 52, 23 }, { 53, 114 }, { 54, 23 }, { 55, 114 }, { 56, 51 }, { 57, 26 }, { 59, 31 }, { 64, 98 },
    { 65, 20 }, { 68, 36 }, { 69, 41 }, { 70, 0 }, { 88, 91 }, { 90, 66 }, { 96, 118 }, { 112, 2 }, { 113, 78 },
    { 127, 66 }, { 131, 63 }, { 145, 0 }, { 146, 2 }, { 147, 3 }, { 161, 0 }, { 167, 71 }, { 174, 50 },
    { 182, 0 }, { 183, 49 }, { 185, 50 }, { 187, 3 }, { 193, 0 }, { 200, 71 }, { 201, 66 }, { 203, 66 }, { 207, 21 }, { 209, 0 },
    { 211, 2 }, { 218, 75 },
};

/* MP6 character motions that contain a "NOW" timing track: { file, startFrame, endFrame (-1 = until end) } */
static const s16 mp6MotNowTbl[][3] = {
    { 11, 26, -1 }, { 12, 5, -1 }, { 58, 9, -1 }, { 98, 14, 15 },
};
static const s16 mp6BinNowTbl[][3] = {
    { 15, 26, -1 }, { 16, 5, -1 }, { 79, 9, -1 }, { 116, 9, 10 }, { 149, 14, 15 },
};

static BOOL Mp6NowWindowFind(s32 kind, s32 file, s16 *outStart, s16 *outEnd)
{
    const s16 (*tbl)[3];
    s32 num;
    s32 i;

    if (kind == 1) {
        tbl = mp6MotNowTbl;
        num = sizeof(mp6MotNowTbl) / sizeof(mp6MotNowTbl[0]);
    }
    else if (kind == 2) {
        tbl = mp6BinNowTbl;
        num = sizeof(mp6BinNowTbl) / sizeof(mp6BinNowTbl[0]);
    }
    else {
        return FALSE;
    }
    for (i = 0; i < num; i++) {
        if (tbl[i][0] == file) {
            *outStart = tbl[i][1];
            *outEnd = tbl[i][2];
            return TRUE;
        }
    }
    return FALSE;
}

static s32 Mp6TwinFind(const s16 (*tbl)[2], s32 num, s32 file)
{
    s32 i;

    for (i = 0; i < num; i++) {
        if (tbl[i][0] == file) {
            return tbl[i][1];
        }
    }
    return -1;
}

/* MP6 CharDataDirTbl (MP6 charman.c): mdl0-3, mot, model archive per MP6 character */
unsigned int CharDataDirTbl[MP6_CHARNO_MAX][6] = {
    { MP6DATA_mariomdl0, MP6DATA_mariomdl1, MP6DATA_mariomdl2, MP6DATA_mariomdl3, MP6DATA_mariomot, MP6DATA_mario },
    { MP6DATA_luigimdl0, MP6DATA_luigimdl1, MP6DATA_luigimdl2, MP6DATA_luigimdl3, MP6DATA_luigimot, MP6DATA_luigi },
    { MP6DATA_peachmdl0, MP6DATA_peachmdl1, MP6DATA_peachmdl2, MP6DATA_peachmdl3, MP6DATA_peachmot, MP6DATA_peach },
    { MP6DATA_yoshimdl0, MP6DATA_yoshimdl1, MP6DATA_yoshimdl2, MP6DATA_yoshimdl3, MP6DATA_yoshimot, MP6DATA_yoshi },
    { MP6DATA_wariomdl0, MP6DATA_wariomdl1, MP6DATA_wariomdl2, MP6DATA_wariomdl3, MP6DATA_wariomot, MP6DATA_wario },
    { MP6DATA_daisymdl0, MP6DATA_daisymdl1, MP6DATA_daisymdl2, MP6DATA_daisymdl3, MP6DATA_daisymot, MP6DATA_daisy },
    { MP6DATA_waluigimdl0, MP6DATA_waluigimdl1, MP6DATA_waluigimdl2, MP6DATA_waluigimdl3, MP6DATA_waluigimot, MP6DATA_waluigi },
    { MP6DATA_kinopiomdl0, MP6DATA_kinopiomdl1, MP6DATA_kinopiomdl2, MP6DATA_kinopiomdl3, MP6DATA_kinopiomot, MP6DATA_kinopio },
    { MP6DATA_teresamdl0, MP6DATA_teresamdl1, MP6DATA_teresamdl2, MP6DATA_teresamdl3, MP6DATA_teresamot, MP6DATA_teresa },
    { MP6DATA_minikoopamdl0, MP6DATA_minikoopamdl1, MP6DATA_minikoopamdl2, MP6DATA_minikoopamdl3, MP6DATA_minikoopamot, MP6DATA_minikoopa },
    { MP6DATA_kinopikomdl0, MP6DATA_kinopikomdl1, MP6DATA_kinopikomdl2, MP6DATA_kinopikomdl3, MP6DATA_kinopikomot, MP6DATA_kinopiko },
    { MP6DATA_minikoopaRmdl0, MP6DATA_minikoopaRmdl1, MP6DATA_minikoopaRmdl2, MP6DATA_minikoopaRmdl3, MP6DATA_minikoopamot, MP6DATA_minikoopaR },
    { MP6DATA_minikoopaGmdl0, MP6DATA_minikoopaGmdl1, MP6DATA_minikoopaGmdl2, MP6DATA_minikoopaGmdl3, MP6DATA_minikoopamot, MP6DATA_minikoopaG },
    { MP6DATA_minikoopaBmdl0, MP6DATA_minikoopaBmdl1, MP6DATA_minikoopaBmdl2, MP6DATA_minikoopaBmdl3, MP6DATA_minikoopamot, MP6DATA_minikoopaB },
};

/* the head object of every character's model (MP6 charman.c). A character that plays under a free number, or in a body
   of its own, gets the name its model really has when the model is made (Mp6CharModelCreate). */
char *CharHeadObjNameTbl[MP6_CHARNO_MAX + 1] = {
    "root_head", "root_head", "root_hair1", "ske_head", "eff_head", "hair1", "eff_head", "root_head",
    "root_head", "root_head", "root_head", "root_head", "root_head", "root_head", "root_head",
};

/* 0 no, 1 an MP6 move folder (<char>mot), 2 an MP6 model archive (<char>), 3 an MP6 LOD model folder */
static s32 Mp6CharDirKind(u32 dataNum)
{
    u32 dir = dataNum & 0xFFFF0000;
    s32 i, j;

    if (dir == 0) {
        return 1; /* MP6 CharMotionCreate: dir 0 = the character's own move folder */
    }
    for (i = 0; i < MP6_CHARNO_MAX; i++) {
        if (dir == CharDataDirTbl[i][4]) {
            return 1;
        }
        if (dir == CharDataDirTbl[i][5]) {
            return 2;
        }
        for (j = 0; j < 4; j++) {
            if (dir == CharDataDirTbl[i][j]) {
                return 3;
            }
        }
    }
    if (dir == MP6DATA_donkeymot) {
        return 1;
    }
    if (dir == MP6DATA_donkey) {
        return 2;
    }
    return 0;
}

BOOL Mp6CharDirCheck(u32 dataNum)
{
    return Mp6CharDirKind(dataNum) != 0;
}

/* an MP6 character file read outside a character call (MP6 code reading e.g. CharDataDirTbl[charNo][4] in m606):
   resolve the actual character's MP4 slot so heroes get their own MP6 moves and DK/guests/N64 skins get MP4 twins */
u32 Mp6CharDataNum(u32 dataNum)
{
    static const s32 mdlDir[8] = { DATADIR_MARIOMDL1, DATADIR_LUIGIMDL1, DATADIR_PEACHMDL1, DATADIR_YOSHIMDL1,
        DATADIR_WARIOMDL1, DATADIR_DONKEYMDL1, DATADIR_DAISYMDL1, DATADIR_WALUIGIMDL1 };
    static const s32 motDir[8] = { DATADIR_MARIOMOT, DATADIR_LUIGIMOT, DATADIR_PEACHMOT, DATADIR_YOSHIMOT,
        DATADIR_WARIOMOT, DATADIR_DONKEYMOT, DATADIR_DAISYMOT, DATADIR_WALUIGIMOT };
    s32 file = FILENUM(dataNum);
    u32 dir = dataNum & 0xFFFF0000;
    s32 kind = Mp6CharDirKind(dataNum);
    s32 i, j, twin;
    s16 slot = 0;

    for (i = 0; i < MP6_CHARNO_MAX; i++) {
        if (dir == CharDataDirTbl[i][4] || dir == CharDataDirTbl[i][5]) {
            slot = Mp6ChrToEngine((s16)i);
            break;
        }
        for (j = 0; j < 4; j++) {
            if (dir == CharDataDirTbl[i][j]) {
                slot = Mp6ChrToEngine((s16)i);
                return DATA_MAKE_NUM(mdlDir[slot & 7], j > 1 ? j - 1 : 0);
            }
        }
    }
    if (dir == MP6DATA_donkey || dir == MP6DATA_donkeymot) {
        slot = 5;
    }
    if (kind == 1 || kind == 2) {
        if (Mp6ChrMp6Moves(slot)) {
            return DATA_MAKE_NUM(DATADIR_MP6MOT0 + (slot << 16), (kind == 2 ? 200 : 0) + file);
        }
        twin = (kind == 1) ? Mp6TwinFind(mp6MotTwin, sizeof(mp6MotTwin) / sizeof(mp6MotTwin[0]), file)
                           : Mp6TwinFind(mp6BinTwin, sizeof(mp6BinTwin) / sizeof(mp6BinTwin[0]), file);
        return DATA_MAKE_NUM(motDir[slot & 7], twin >= 0 ? twin : 0);
    }
    return DATA_MAKE_NUM(DATADIR_MARIOMDL1, 0);
}

/* MP4 data number of MP6 move dataNum for the character in MP4 slot 'slot' */
static s32 Mp6MotDataNum(s16 slot, u32 dataNum)
{
    s32 file = FILENUM(dataNum);
    s32 kind = Mp6CharDirKind(dataNum);
    s32 twin;
    BOOL own = Mp6ChrMp6Moves(slot);

    if (kind == 1 || kind == 2) {
        if (own) {
            return DATA_MAKE_NUM(DATADIR_MP6MOT0 + (slot << 16), (kind == 2 ? 200 : 0) + file);
        }
        twin = (kind == 1) ? Mp6TwinFind(mp6MotTwin, sizeof(mp6MotTwin) / sizeof(mp6MotTwin[0]), file)
                           : Mp6TwinFind(mp6BinTwin, sizeof(mp6BinTwin) / sizeof(mp6BinTwin[0]), file);
        /* MP4 chrman.c reads DATADIR_MARIOMOT file n from the character's own move folder (guests: their own fit) */
        return DATA_MAKE_NUM(DATADIR_MARIOMOT, twin >= 0 ? twin : 0);
    }
    /* a move of the game's own folder, made for an MP6 hero rig (never put hero moves on guests or N64 skins) */
    if (own || (Mp6ChrOwn(slot) >= 0 && CharGuestGet(slot) < 0 && CharSkinGet(slot) == 0)) {
        return (s32)Mp6DataNum(dataNum);
    }
    return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
}

/* ---- the calls ---- */

#define ENG(charNo) Mp6ChrToEngine(charNo)

HU3DMODELID Mp6CharModelGet(s16 charNo)
{
    s16 slot = ENG(charNo);

    return (slot >= 0 && slot < 8) ? mp6ChrModel[slot] : HU3D_MODELID_NONE;
}

static void Mp6HeadNameSet(s16 charNo, HU3DMODELID mdlId)
{
    static char *headName[5] = { "root_head", "ske_head", "eff_head", "root_hair1", "hair1" };
    HSFDATA *hsf;
    s16 slot = ENG(charNo);
    const char *hookHead;
    s32 i, j;

    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX || charNo < 0 || charNo >= MP6_CHARNO_MAX) {
        return;
    }
    hsf = Hu3DData[mdlId].hsf;
    if (hsf == NULL) {
        return;
    }
    if (slot >= 0 && slot < CHARNO_MAX) {
        hookHead = CharHookNameGet(slot, CHAR_HOOK_HEAD);
        if (hookHead != NULL && hookHead[0] != '\0') {
            CharHeadObjNameTbl[charNo] = (char *)hookHead;
            return;
        }
    }
    if (hsf->object == NULL) {
        return;
    }
    for (i = -1; i < 5; i++) { /* the table's own name first */
        char *name = (i < 0) ? CharHeadObjNameTbl[charNo] : headName[i];

        if (name == NULL) {
            continue;
        }
        for (j = 0; j < hsf->objectNum; j++) {
            if (hsf->object[j].name != NULL && strcmp(hsf->object[j].name, name) == 0) {
                CharHeadObjNameTbl[charNo] = name;
                return;
            }
        }
    }
}

/* MP6 counts the "NOW" marks of the running move (CharModelTimingHookNoGet); engine: lib/mp6engine.c */
static void Mp6CharTimingHook(HU3DMODELID modelId, HU3DMOTID motId, BOOL lagF)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (mp6ChrModel[i] == modelId) {
            if (mp6ChrTiming[i] < 2) {
                mp6ChrTiming[i]++;
            }
            return;
        }
    }
}

/* where the body's running move is (the move being blended in counts first); FALSE nobody there */
static BOOL Mp6CharMoveGet(s16 slot, HU3DMOTID *motId, float *time, float *last)
{
    HU3DMODEL *modelP;
    HU3DMOTWORK *work;

    if (mp6ChrModel[slot] < 0 || mp6ChrModel[slot] >= HU3D_MODEL_MAX || Hu3DData[mp6ChrModel[slot]].hsf == NULL) {
        return FALSE;
    }
    modelP = &Hu3DData[mp6ChrModel[slot]];
    if (modelP->motIdShift >= 0) {
        *motId = modelP->motIdShift;
        work = &modelP->motShiftWork;
    }
    else {
        *motId = modelP->motId;
        work = &modelP->motWork;
    }
    *time = work->time;
    *last = work->end - work->speed - 1.0f;
    return *motId >= 0;
}

/* every frame after the hooks: check per-motion "NOW" windows for all characters (MP4 character models lack a "NOW"
   object, so heroes, DK, guests, and N64 skins all fire here, unsoftlocking m640 Body Builder) */
void Mp6CharTimingUpdate(void)
{
    s32 i;
    HU3DMODEL *modelP;
    HU3DMOTID motId;
    HU3DMOTID markMot;
    float curTime;
    float prevTime;
    float startF;
    float endF;
    float maxT;
    float markTime;
    float markLast;
    BOOL active;

    for (i = 0; i < 8; i++) {
        active = FALSE;
        if (mp6ChrTiming[i] != mp6ChrTimingPrev[i]) {
            active = TRUE;
        }
        if (!active && !Hu3DPauseF && mp6ChrModel[i] >= 0 && mp6ChrModel[i] < HU3D_MODEL_MAX) {
            modelP = &Hu3DData[mp6ChrModel[i]];
            if (modelP->hsf != NULL && (modelP->attr & HU3D_ATTR_MOTION_OFF) == 0) {
                motId = modelP->motId;
                curTime = modelP->motWork.time;
                if (motId < 0 || motId >= HU3D_MOTION_MAX || mp6MotNowStart[motId] < 0) {
                    if (modelP->motIdShift >= 0 && modelP->motIdShift < HU3D_MOTION_MAX
                        && mp6MotNowStart[modelP->motIdShift] >= 0) {
                        motId = modelP->motIdShift;
                        curTime = modelP->motShiftWork.time;
                    }
                }
                if (motId >= 0 && motId < HU3D_MOTION_MAX && mp6MotNowStart[motId] >= 0) {
                    prevTime = (mp6ChrMotPrev[i] == motId) ? mp6ChrTimePrev[i] : -1.0f;
                    startF = (float)mp6MotNowStart[motId];
                    maxT = Hu3DMotionMotionMaxTimeGet(motId);
                    if (maxT > 1.0f && startF >= maxT) {
                        startF = maxT - 1.0f;
                    }
                    if (mp6MotNowEnd[motId] < 0) {
                        if (curTime + 0.0001f >= startF) {
                            active = TRUE;
                        }
                    }
                    else {
                        endF = (float)mp6MotNowEnd[motId];
                        if ((curTime + 0.0001f >= startF && curTime < endF)
                            || (prevTime < startF && curTime + 0.0001f >= startF)) {
                            active = TRUE;
                        }
                    }
                    mp6ChrMotPrev[i] = motId;
                    mp6ChrTimePrev[i] = curTime;
                }
                else {
                    mp6ChrMotPrev[i] = HU3D_MOTID_NONE;
                    mp6ChrTimePrev[i] = -1.0f;
                }
            }
            if (active && mp6ChrTiming[i] < 2) {
                mp6ChrTiming[i]++;
            }
        }
        if (!active) {
            mp6ChrTiming[i] = 0;
        }
        mp6ChrTimingPrev[i] = mp6ChrTiming[i];
        if (!Mp6CharMoveGet((s16)i, &markMot, &markTime, &markLast)) {
            mp6ChrMarkMot[i] = -1;
            continue;
        }
        if (markMot != mp6ChrMarkMot[i] || markTime < mp6ChrMarkTime[i]) {
            mp6ChrMarkF[i] = FALSE; /* another move, or the same one again */
        }
        if (active) {
            mp6ChrMarkF[i] = TRUE;
        }
        mp6ChrMarkMot[i] = markMot;
        mp6ChrMarkTime[i] = markTime;
    }
    Mp6CharSndUpdate();
}

HU3DMODELID Mp6CharModelCreate(s16 charNo, s16 model)
{
    s16 slot = ENG(charNo);
    HU3DMODELID mdlId;

    if (slot < 0 || slot >= 8) {
        return HU3D_MODELID_NONE;
    }
    mdlId = CharModelCreate(slot, model);
    mp6ChrModel[slot] = mdlId;
    if (mdlId >= 0 && mdlId < HU3D_MODEL_MAX) {
        Mp6HeadNameSet(charNo, mdlId);
        mp6ChrTiming[slot] = mp6ChrTimingPrev[slot] = 0;
        mp6ChrMotPrev[slot] = HU3D_MOTID_NONE;
        mp6ChrTimePrev[slot] = -1.0f;
        Hu3DMotionTimingHookSet(mdlId, Mp6CharTimingHook);
    }
    return mdlId;
}

HU3DMOTID Mp6CharMotionCreate(s16 charNo, unsigned int dataNum)
{
    s16 slot = ENG(charNo);
    s32 kind = Mp6CharDirKind(dataNum);
    s32 file = FILENUM(dataNum);
    HU3DMOTID motId = CharMotionCreate(slot, Mp6MotDataNum(slot, dataNum));
    s16 nowStart;
    s16 nowEnd;

    if (motId >= 0 && motId < HU3D_MOTION_MAX) {
        if (Mp6NowWindowFind(kind, file, &nowStart, &nowEnd)) {
            mp6MotNowStart[motId] = nowStart;
            mp6MotNowEnd[motId] = nowEnd;
        }
        else {
            mp6MotNowStart[motId] = -1;
            mp6MotNowEnd[motId] = -1;
        }
    }
    return motId;
}

HU3DMODELID Mp6CharModelMotListCreate(s16 charNo, s16 model, unsigned int *motDataNum, HU3DMOTID *motId)
{
    HU3DMODELID mdlId = Mp6CharModelCreate(charNo, model);
    s16 no;

    if (motDataNum != NULL && motId != NULL) {
        for (no = 0; motDataNum[no] != 0; no++) {
            motId[no] = Mp6CharMotionCreate(charNo, motDataNum[no]);
        }
    }
    Mp6CharMotionDataClose(charNo);
    return mdlId;
}

void Mp6CharMotionKill(s16 charNo, unsigned int motId)
{
    if ((s32)motId >= 0 && (s32)motId < HU3D_MOTION_MAX) {
        mp6MotNowStart[motId] = -1;
        mp6MotNowEnd[motId] = -1;
    }
    CharMotionKill(ENG(charNo), motId);
}

void Mp6CharMotionDataClose(s16 charNo)
{
    CharMotionDataClose(ENG(charNo));
}

void Mp6CharModelDataClose(s16 charNo)
{
    CharModelDataClose(ENG(charNo));
}

void Mp6CharModelKill(s16 charNo)
{
    s16 slot = ENG(charNo);

    if (charNo < 0) {
        CharModelKill(charNo); /* -1: every character */
        for (slot = 0; slot < 8; slot++) {
            mp6ChrModel[slot] = HU3D_MODELID_NONE;
        }
        return;
    }
    CharModelKill(slot);
    if (slot >= 0 && slot < 8) {
        mp6ChrModel[slot] = HU3D_MODELID_NONE;
    }
}

void Mp6CharMotionSet(s16 charNo, HU3DMOTID motId)
{
    CharMotionSet(ENG(charNo), motId);
}

char **Mp6CharModelEyeBmpGet(s16 charNo, s16 model)
{
    return CharModelEyeBmpGet(ENG(charNo), model);
}

/* MP6 hook names are MP6's (itemhook_r / _l, the hero rigs' own); resolve cross-rig via CharHook. */
char *Mp6CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo)
{
    s16 slot = ENG(charNo);
    const char *hook = CharHookNameGet(slot, hookNo);

    if (hook != NULL && hook[0] != '\0') {
        return (char *)hook;
    }
    return CharModelItemHookGet(slot, model, hookNo);
}

void Mp6CharMotionTimeSet(s16 charNo, float time)
{
    CharMotionTimeSet(ENG(charNo), time);
}

float Mp6CharMotionTimeGet(s16 charNo)
{
    return CharMotionTimeGet(ENG(charNo));
}

float Mp6CharMotionMaxTimeGet(s16 charNo)
{
    return CharMotionMaxTimeGet(ENG(charNo));
}

/* MP6's end check (end frame, like Hu3DMotionEndCheck, lib/mp6engine.c) */
BOOL Mp6CharMotionEndCheck(s16 charNo)
{
    HU3DMODELID mdlId = Mp6CharModelGet(charNo);

    if (mdlId >= 0) {
        return Mp6MotionEndCheck(mdlId);
    }
    return CharMotionEndCheck(ENG(charNo));
}

HU3DMOTID Mp6CharMotionShiftIDGet(s16 charNo)
{
    return CharMotionShiftIDGet(ENG(charNo));
}

void Mp6CharMotionShiftSet(s16 charNo, HU3DMOTID motId, float start, float end, u32 attr)
{
    CharMotionShiftSet(ENG(charNo), motId, start, end, attr);
}

float Mp6CharMotionShiftTimeGet(s16 charNo)
{
    return CharMotionShiftTimeGet(ENG(charNo));
}

void Mp6CharMotionSpeedSet(s16 charNo, float speed)
{
    CharMotionSpeedSet(ENG(charNo), speed);
}

void Mp6CharMotionStartEndSet(s16 charNo, float start, float end)
{
    HU3DMODELID mdlId = Mp6CharModelGet(charNo);

    if (mdlId >= 0) {
        Hu3DMotionStartEndSet(mdlId, start, end);
    }
}

void Mp6CharModelAttrSet(s16 charNo, u32 attr)
{
    HU3DMODELID mdlId = Mp6CharModelGet(charNo);

    if (mdlId >= 0) {
        Hu3DModelAttrSet(mdlId, attr);
    }
}

void Mp6CharModelAttrReset(s16 charNo, u32 attr)
{
    HU3DMODELID mdlId = Mp6CharModelGet(charNo);

    if (mdlId >= 0) {
        Hu3DModelAttrReset(mdlId, attr);
    }
}

/* MP6 charHeightTbl by MP6 number; characters MP6 lacks: guest/hero height */
float Mp6CharModelHeightGet(s16 charNo)
{
    static const float heightTbl[MP6_CHARNO_MAX] = { 150, 170, 188, 169, 164, 180, 210, 120, 150, 150, 120, 150, 150, 150 };
    s16 slot = ENG(charNo);
    s16 own = Mp6ChrOwn(slot);
    s16 guest = (slot >= 0 && slot < CHARNO_MAX) ? CharGuestGet(slot) : CHAR_GUEST_NONE;

    if (guest >= 0 && own < 0) {
        if (CharGuestIsPangoro(slot)) {
            return 200.0f;
        }
        if (CharGuestIsShadow(slot) || CharGuestIsLancelot(slot)) {
            return 165.0f;
        }
        if (guest == CHAR_GUEST_BOWSER) {
            return 210.0f;
        }
        if (guest == CHAR_GUEST_BIRDO) {
            return 170.0f;
        }
        if (guest == CHAR_GUEST_DRYBONES) {
            return 145.0f;
        }
    }
    if (slot == 5 && guest < 0) {
        return 190.0f; /* Donkey Kong */
    }
    if (own >= 0) {
        return heightTbl[own];
    }
    if (charNo >= 0 && charNo < MP6_CHARNO_MAX) {
        return heightTbl[charNo];
    }
    return 150.0f;
}

/* 0 no mark of the move was passed lately, 1 the first frame of one, 2 later frames. A move without a mark (an MP4
   stand-in on a guest's or Donkey Kong's body) counts as passing one when it ends: the games wait for it. */
s32 Mp6CharModelTimingHookNoGet(s16 charNo)
{
    s16 slot = ENG(charNo);
    HU3DMOTID motId;
    float time, last;

    if (slot < 0 || slot >= 8) {
        return 0;
    }
    if (mp6ChrTiming[slot] != 0) {
        return mp6ChrTiming[slot] == 1 ? 1 : 2;
    }
    if (Mp6CharMoveGet(slot, &motId, &time, &last) && time >= last && !(mp6ChrMarkF[slot] && mp6ChrMarkMot[slot] == motId)) {
        return 1;
    }
    return 0;
}

void Mp6CharModelHookDustCreate(s16 charNo, char *objName)
{
    CharModelHookDustCreate(ENG(charNo), objName);
}

void Mp6CharModelHitCreate(s16 charNo)
{
    CharModelHitCreate(ENG(charNo));
}

void Mp6CharModelShoeHitCreate(s16 charNo)
{
    CharModelShoeHitCreate(ENG(charNo));
}

void Mp6CharMotionVoiceOnSet(s16 charNo, s16 motNo, BOOL voiceOn)
{
    CharMotionVoiceOnSet(ENG(charNo), motNo, voiceOn);
}

void Mp6CharModelVoicePanAutoSet(s16 charNo, BOOL voicePanAuto)
{
    CharModelVoicePanAutoSet(ENG(charNo), voicePanAuto);
}

void Mp6CharModelFxFlagSet(s16 charNo, BOOL fxFlag)
{
    CharModelFxFlagSet(ENG(charNo), fxFlag);
}

/* MP6 keeps a hidden character's move running when asked; MP4 always does */
void Mp6CharMotionUpdateSet(s16 charNo, unsigned int dataNum, BOOL updateF)
{
}

/* MP6's floor step sounds 0-3 are MP4's; its microphone game floors (4, 5) and 6 are not MP4's 4 and 5 */
void Mp6CharModelStepSet(s16 charNo, s16 step)
{
    if (step >= 0 && step < 4) {
        CharModelStepFxSet(ENG(charNo), step);
    }
}

void Mp6CharModelVoiceFlagSet(s16 charNo, BOOL fxFlag)
{
    if (charNo >= 0 && charNo < MP6_CHARNO_MAX) { /* 14 and up: MP6's NPC effect numbers */
        CharModelFxFlagSet(ENG(charNo), fxFlag);
    }
}

u32 Mp6CharAttrGet(s16 charNo)
{
    return 0;
}

void Mp6CharModelLandDustCreate(s16 charNo, HuVecF *pos)
{
    HU3DMODELID mdlId = Mp6CharModelGet(charNo);

    if (mdlId >= 0 && mdlId < HU3D_MODEL_MAX && pos != NULL) {
        CharEffectSmokeCreate(Hu3DData[mdlId].cameraBit, pos);
    }
}

void Mp6CharModelLandDustCreateStep(s16 charNo, HuVecF *pos)
{
    HU3DMODELID mdlId = Mp6CharModelGet(charNo);

    if (mdlId >= 0 && mdlId < HU3D_MODEL_MAX && pos != NULL) {
        CharEffectSmokeCreate(Hu3DData[mdlId].cameraBit, pos);
    }
}

/* ---- MP6's crying tears (MP5's effect) ---- */
#define MPCRY_ANIM_READ() Mp6DataSelHeapReadNum(MP6DATA_effect + 9, HU_MEMNUM_OVL, HEAP_MODEL)
#include "mp5/mpcry_body.h"

void Mp6CharModelCryCreate(s16 charNo, float yOfs, float ofsY)
{
    HU3DMODELID modelId = Mp6CharModelGet(charNo);

    if (modelId == HU3D_MODELID_NONE) {
        return;
    }
    if (ENG(charNo) == 4 && CharGuestGet(4) < 0) { /* Wario's head joint sits high (MP6 does the same) */
        yOfs -= 40.0f * Hu3DData[modelId].scale.x;
    }
    MpCryModelCreate(modelId, (charNo >= 0 && charNo < MP6_CHARNO_MAX) ? CharHeadObjNameTbl[charNo] : NULL, yOfs, ofsY);
}

void Mp6CharModelVoicePanSet(s16 charNo, s16 pan)
{
    s16 slot = ENG(charNo);

    if (slot < 0 || slot >= 8) {
        return;
    }
    if (pan < 0) {
        pan = 0;
    }
    else if (pan > 127) {
        pan = 127;
    }
    mp6ChrVoicePan[slot] = pan;
}

void Mp6CharModelVoiceVolSet(s16 charNo, s16 vol)
{
    s16 slot = ENG(charNo);

    if (slot < 0 || slot >= 8) {
        return;
    }
    if (vol < 0) {
        vol = 0;
    }
    else if (vol > MSM_VOL_MAX) {
        vol = MSM_VOL_MAX;
    }
    mp6ChrVoiceVol[slot] = vol;
}

/* ---- volume and side of a character's sounds ----
 * MP6 charman.c keeps a volume and a pan per character and starts every sound of its moves (steps, jumps, voice lines)
 * with them. MP4's chrman.c starts the same sounds itself, at full volume in the middle. Mp6CharSndUpdate runs right
 * after it in the same frame, finds the sounds that began since the last frame and gives them their volume and side.
 * Sounds the game asks for by name (CharFXPlay...) bring their own and are left alone, as in MP6. */
static BOOL Mp6SndDoneCheck(int handle)
{
    s16 i;

    for (i = 0; i < MP6_SND_DONE_MAX; i++) {
        if (mp6SndDone[i] == handle) {
            return TRUE;
        }
    }
    return FALSE;
}

static void Mp6SndDoneSet(int handle)
{
    mp6SndDone[mp6SndDonePos] = handle;
    mp6SndDonePos = (mp6SndDonePos + 1) % MP6_SND_DONE_MAX;
}

void Mp6CharSndUpdate(void)
{
    s16 slot, j;
    int h, maxH;

    for (slot = 0; slot < 8; slot++) {
        if (mp6ChrModel[slot] < 0 || (mp6ChrVoiceVol[slot] == MSM_VOL_MAX && mp6ChrVoicePan[slot] == MSM_PAN_CENTER)) {
            continue;
        }
        maxH = mp6CharLastHandle[slot];
        for (j = 0; j < 8; j++) {
            h = CharFXPlay(slot, (s16)(-1 - j));
            if (h <= mp6CharLastHandle[slot]) {
                continue;
            }
            if (h > maxH) {
                maxH = h;
            }
            if (!Mp6SndDoneCheck(h)) {
                if (msmSeGetStatus(h) != MSM_SE_DONE) {
                    Mp6SndVolPanSet(h, mp6ChrVoiceVol[slot], mp6ChrVoicePan[slot]);
                }
                Mp6SndDoneSet(h);
            }
        }
        mp6CharLastHandle[slot] = maxH;
    }
}

/* ---- voices ----
 * MP6 plays character sounds with Mario's numbers: MSM_SE_CHARVOICE(k) = 573 + k (the character's own voice set),
 * MSM_SE_CHAR(k) = 177 + k (the character's effects), MSM_SE_CHARMIC(k) = 837 + k (what they shout at the
 * microphone). Voice line k plays the player's MP4 voice 0x120 + mp6VoiceMp4[k] (guests and own-body characters their
 * own voice through MP4's chrman/audio): MP6 put a few new lines in between MP4's, those get the nearest MP4 line.
 * The microphone lines have no MP4 twin: silent. */
static const s8 mp6VoiceMp4[24] = {
    0, 1, 2, 3, 4, 4, 5, 5, 6, 7, 8, 9, 10, 11, 11, 12, 13, 14, 15, -1, -1, -1, -1, -1
};

/* the character's effects by their place in MP6's list (charman.c, same move and frame in both games): walk steps on four
   grounds, run steps, landing steps, 16 jump, 17 and 18 = moves 8 and 10, 19 = moves 22 and 23, 24 = 0x100. -1: MP4 has no
   such sound (20-23: ground pound and newer) */
static const s16 mp6EffectMp4[25] = {
    0x101, 0x102, 0x103, 0x104, 0x105, 0x106, 0x107, 0x108, 0x10D, 0x10E, 0x10F, 0x110, -1, -1, -1, -1,
    0x115, 0x118, 0x119, 0x11A, -1, -1, -1, -1, 0x100
};

static s32 Mp6CharSeMp4(s32 seId)
{
    s32 no = seId - MP6_SE_CHARVOICE_BASE;

    if (no >= 0 && no < 24) {
        return mp6VoiceMp4[no] < 0 ? -1 : 0x120 + mp6VoiceMp4[no];
    }
    no = seId - MP6_SE_CHAR_BASE;
    return (no >= 0 && no < 25) ? mp6EffectMp4[no] : -1;
}

s32 Mp6CharFXPlayVolPan(s16 charNo, s16 seId, s16 vol, s16 pan)
{
    s32 id = Mp6CharSeMp4(seId);
    s16 slot = ENG(charNo);
    int handle;

    if (id < 0 || slot < 0 || slot >= 8) {
        return -1;
    }
    handle = CharFXPlay(slot, id);
    Mp6SndVolPanSet(handle, vol, pan);
    Mp6SndDoneSet(handle);
    return handle;
}

s32 Mp6CharFXPlay(s16 charNo, s16 seId)
{
    return Mp6CharFXPlayVolPan(charNo, seId, MSM_VOL_MAX, MSM_PAN_CENTER);
}

/* MP6 _CharFXPlay: bit 0 of the flag keeps the character quiet; volume and side are the character's own */
s32 Mp6_CharFXPlay(s16 charNo, s16 seId, u8 voiceFlag)
{
    s16 slot = ENG(charNo);

    if ((voiceFlag & 1) != 0 || slot < 0 || slot >= 8) {
        return -1;
    }
    return Mp6CharFXPlayVolPan(charNo, seId, mp6ChrVoiceVol[slot], mp6ChrVoicePan[slot]);
}

s32 Mp6CharFXPlayPan(s16 charNo, s16 seId, s16 pan)
{
    return Mp6CharFXPlayVolPan(charNo, seId, MSM_VOL_MAX, pan);
}

/* MP6 CharLoseVoicePlay: every given character says voice line 12 */
void Mp6CharLoseVoicePlay(s16 charNo1, s16 charNo2, s16 charNo3, s16 charNo4)
{
    Mp6CharFXPlay(charNo1, MP6_VOICE(12));
    Mp6CharFXPlay(charNo2, MP6_VOICE(12));
    Mp6CharFXPlay(charNo3, MP6_VOICE(12));
    Mp6CharFXPlay(charNo4, MP6_VOICE(12));
}

/* MP6 winAnimLen / okAnimLen / winAnimLen2 / holdUpAnimLen / loseAnimLen (MP6 charman.c), by MP6 number: frames into
   the win or lose move at which the voice comes */
static const u8 mp6WinAnimLen[MP6_CHARNO_MAX] = { 18, 0, 30, 106, 0, 0, 24, 24, 90, 60, 60, 60, 60, 60 };
static const u8 mp6OkAnimLen[MP6_CHARNO_MAX] = { 0, 0, 24, 90, 30, 0, 18, 42, 96, 30, 42, 30, 30, 30 };
static const u8 mp6WinAnimLen2[MP6_CHARNO_MAX] = { 18, 0, 30, 106, 0, 0, 24, 24, 90, 60, 24, 60, 60, 60 };
static const u8 mp6HoldUpAnimLen[MP6_CHARNO_MAX] = { 0, 6, 0, 78, 0, 16, 50, 0, 54, 38, 0, 38, 38, 38 };
static const u8 mp6LoseAnimLen[MP6_CHARNO_MAX] = { 18, 0, 36, 106, 0, 0, 24, 24, 90, 60, 24, 60, 60, 60 };

s16 Mp6CharMotionTotalTimeGet(s16 charNo, int motNo)
{
    if (charNo < 0 || charNo >= MP6_CHARNO_MAX) {
        return 0;
    }
    switch (motNo) { /* mariomot.bin file numbers */
        case 6: /* c000m1_306 win */
            return mp6WinAnimLen[charNo];
        case 38: /* c000m1_358 ok */
            return mp6OkAnimLen[charNo];
        case 39: /* c000m1_359 win 2 */
            return mp6WinAnimLen2[charNo];
        case 41: /* c000m1_361 lose */
            return mp6LoseAnimLen[charNo];
        case 52: /* c000m1_380 hold up */
            return mp6HoldUpAnimLen[charNo];
        default: /* 36 c000m1_356 hand up, 53 c000m1_385 jump: 0 for everyone in MP6 too */
            return 0;
    }
}

s16 Mp6CharMotionExtraTimeGet(s16 charNo, int motNo)
{
    return 0;
}

typedef struct {
    s16 charNo;
    s16 seId;
    s16 wait;
} MP6WINLOSEVOICE;

static void Mp6WinLoseVoiceProc(void)
{
    MP6WINLOSEVOICE *work = HuPrcCurrentGet()->user_data;

    if (work != NULL) {
        if (work->wait > 0) {
            HuPrcSleep(work->wait);
        }
        Mp6CharFXPlay(work->charNo, work->seId);
        HuMemDirectFree(work);
    }
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* MP6 CharWinLoseVoicePlay: the voice when the win/lose move gets to its line. MP4 does not know which MP6 move the
   motion id is, so the wait is the character's win length */
void Mp6CharWinLoseVoicePlay(s16 charNo, unsigned int motId, s16 seId)
{
    HUPROCESS *process = HuPrcChildCreate(Mp6WinLoseVoiceProc, 100, 0x2000, 0, omwatchproc);
    MP6WINLOSEVOICE *work;
    s16 slot;
    s16 own;

    if (process == NULL) {
        Mp6CharFXPlay(charNo, seId);
        return;
    }
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MP6WINLOSEVOICE), HU_MEMNUM_OVL);
    if (work == NULL) {
        HuPrcKill(process);
        Mp6CharFXPlay(charNo, seId);
        return;
    }
    work->charNo = charNo;
    work->seId = seId;
    slot = ENG(charNo);
    own = Mp6ChrOwn(slot);
    if (own >= 0 && own < MP6_CHARNO_MAX) {
        work->wait = mp6WinAnimLen[own];
    }
    else {
        work->wait = 18;
    }
    process->user_data = work;
}

/* ---- character effects (camera bit first, no character) ---- */

void Mp6CharEffectDustCreate(s16 cameraBit, float scale, HuVecF *pos)
{
    CharEffectSmokeCreate(cameraBit, pos);
}

void Mp6CharEffectCryCreate(s16 cameraBit, HuVecF *pos, HuVecF *offset, float scale)
{
    MpCryEffectCreate(cameraBit, pos, offset, scale);
}

void Mp6CharEffectSmokeCreateScale(s16 cameraBit, HuVecF *pos, float scale)
{
    CharEffectSmokeCreate(cameraBit, pos);
}

/* ---- one local light shared by all characters (MP6 charman.c CharLight*) ---- */

s16 Mp6CharLightCreateV(HuVecF *pos, HuVecF *dir, GXColor *color)
{
    HU3DMODEL *modelP;
    HU3DLIGHTID lightId = -1;
    s16 ret = -1;
    s16 i, j;

    if (pos == NULL || dir == NULL || color == NULL) {
        return -1;
    }
    for (i = 0; i < 8; i++) {
        if (mp6ChrModel[i] < 0 || mp6ChrModel[i] >= HU3D_MODEL_MAX || Hu3DData[mp6ChrModel[i]].hsf == NULL) {
            continue;
        }
        modelP = &Hu3DData[mp6ChrModel[i]];
        if (lightId < 0) {
            ret = Hu3DLLightCreateV(mp6ChrModel[i], pos, dir, color); /* the model's light slot */
            if (ret < 0 || ret >= HU3D_MODEL_LLIGHT_MAX) {
                return -1;
            }
            lightId = modelP->lLightId[ret];
            continue;
        }
        for (j = 0; j < HU3D_MODEL_LLIGHT_MAX; j++) {
            if (modelP->lLightId[j] == -1) {
                modelP->lLightId[j] = lightId;
                modelP->attr |= HU3D_ATTR_LLIGHT;
                break;
            }
        }
    }
    return ret;
}

static HU3DLIGHT *Mp6CharLightGet(void)
{
    HU3DMODEL *modelP;
    s16 i, j;

    for (i = 0; i < 8; i++) {
        if (mp6ChrModel[i] < 0 || mp6ChrModel[i] >= HU3D_MODEL_MAX || Hu3DData[mp6ChrModel[i]].hsf == NULL) {
            continue;
        }
        modelP = &Hu3DData[mp6ChrModel[i]];
        for (j = 0; j < HU3D_MODEL_LLIGHT_MAX; j++) {
            if (modelP->lLightId[j] >= 0 && modelP->lLightId[j] < 0x20) {
                return &Hu3DLocalLight[modelP->lLightId[j]];
            }
        }
    }
    return NULL;
}

void Mp6CharLightInfinitytSet(void)
{
    HU3DLIGHT *lightP = Mp6CharLightGet();

    if (lightP != NULL) {
        lightP->type = (lightP->type & 0xFF00) | 1; /* HU3D_LIGHT_TYPE_INFINITYT, same number in MP4 */
    }
}

void Mp6CharLightStaticSet(BOOL staticF)
{
    HU3DLIGHT *lightP = Mp6CharLightGet();

    if (lightP != NULL) {
        if (staticF) {
            lightP->type |= 0x8000;
        }
        else {
            lightP->type &= ~0x8000;
        }
    }
}

/* ---- the prop seam (wired to universal cross-rig CharHook for all 24 characters/skins) ---- */

static BOOL Mp6StrHas(const char *hay, const char *needle)
{
    const char *p;
    const char *a;
    const char *b;

    if (hay == NULL || needle == NULL) {
        return FALSE;
    }
    for (p = hay; *p != 0; p++) {
        a = p;
        b = needle;
        while (*a != 0 && *b != 0 && *a == *b) {
            a++;
            b++;
        }
        if (*b == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static s16 Mp6ModelSlotFind(HU3DMODELID modelId)
{
    s16 i;

    if (modelId < 0) {
        return -1;
    }
    for (i = 0; i < 8; i++) {
        if (mp6ChrModel[i] == modelId || CharModelIdGet(i) == modelId) {
            return i;
        }
    }
    return -1;
}

static BOOL Mp6ModelHasObjName(HU3DMODELID modelId, const char *objName)
{
    HSFDATA *hsf;
    HSFOBJECT *obj;
    const char *made;
    char targetName[0x100];
    s32 i;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || objName == NULL) {
        return FALSE;
    }
    hsf = Hu3DData[modelId].hsf;
    if (hsf == NULL || hsf->object == NULL) {
        return FALSE;
    }
    made = MakeObjectName((char *)objName);
    if (made == NULL) {
        return FALSE;
    }
    strncpy(targetName, made, sizeof(targetName) - 1);
    targetName[sizeof(targetName) - 1] = '\0';
    obj = hsf->object;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        if (obj->name != NULL && strcmp(targetName, obj->name) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static s32 Mp6HookSlotFromName(const char *objName)
{
    const char *base;

    if (objName == NULL) {
        return -1;
    }
    base = MakeObjectName((char *)objName);
    if (base == NULL) {
        base = objName;
    }
    if (Mp6StrHas(base, "itemhook-fr") || Mp6StrHas(base, "itemhook_fr")
        || Mp6StrHas(base, "itemhook_FR") || Mp6StrHas(base, "ske_R_shoe")
        || Mp6StrHas(base, "ske_r_shoe") || Mp6StrHas(base, "ske_R_foot")
        || strcmp(base, "Foot_R") == 0 || strcmp(base, "RFoot") == 0) {
        return CHAR_HOOK_FOOT_R;
    }
    if (Mp6StrHas(base, "itemhook-fl") || Mp6StrHas(base, "itemhook_fl")
        || Mp6StrHas(base, "itemhook_FL") || Mp6StrHas(base, "ske_L_shoe")
        || Mp6StrHas(base, "ske_l_shoe") || Mp6StrHas(base, "ske_L_foot")
        || strcmp(base, "Foot_L") == 0 || strcmp(base, "LFoot") == 0) {
        return CHAR_HOOK_FOOT_L;
    }
    if (Mp6StrHas(base, "itemhook-r") || Mp6StrHas(base, "itemhook_r")
        || Mp6StrHas(base, "itemhook_R") || Mp6StrHas(base, "ske_R_hand")
        || Mp6StrHas(base, "ske_r_hand") || strcmp(base, "Hand_R") == 0
        || strcmp(base, "RHand") == 0 || strcmp(base, "Sword_Point_R") == 0) {
        return CHAR_HOOK_HAND_R;
    }
    if (Mp6StrHas(base, "itemhook-l") || Mp6StrHas(base, "itemhook_l")
        || Mp6StrHas(base, "itemhook_L") || Mp6StrHas(base, "ske_L_hand")
        || Mp6StrHas(base, "ske_l_hand") || strcmp(base, "Hand_L") == 0
        || strcmp(base, "LHand") == 0 || strcmp(base, "Sword_Point_L") == 0) {
        return CHAR_HOOK_HAND_L;
    }
    if (Mp6StrHas(base, "itemhook-body") || Mp6StrHas(base, "itemhook_body")
        || Mp6StrHas(base, "itemhook_C") || Mp6StrHas(base, "itemhook_c")
        || Mp6StrHas(base, "ske_body") || Mp6StrHas(base, "root_body")
        || Mp6StrHas(base, "ske_hip")) {
        return CHAR_HOOK_BODY;
    }
    if (Mp6StrHas(base, "itemhook_M") || Mp6StrHas(base, "itemhook_m")
        || Mp6StrHas(base, "ske_mouth") || Mp6StrHas(base, "mouth_")) {
        return CHAR_HOOK_MOUTH;
    }
    if (Mp6StrHas(base, "ske_head") || Mp6StrHas(base, "obj_head")
        || Mp6StrHas(base, "root_head") || Mp6StrHas(base, "eff_head")
        || Mp6StrHas(base, "root_hair1") || strcmp(base, "hair1") == 0
        || Mp6StrHas(base, "-head")
        || strcmp(base, "head") == 0 || strcmp(base, "Head") == 0) {
        return CHAR_HOOK_HEAD;
    }
    return -1;
}

void Mp6ModelHookSet(HU3DMODELID modelId, char *objName, HU3DMODELID hookMdlId)
{
    s16 slot;
    s32 hookSlot;
    Vec pos;
    Vec rot;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || objName == NULL
        || hookMdlId < 0 || hookMdlId >= HU3D_MODEL_MAX) {
        return;
    }
    slot = Mp6ModelSlotFind(modelId);
    if (slot >= 0 && (CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0 || !Mp6ModelHasObjName(modelId, objName))) {
        hookSlot = Mp6HookSlotFromName(objName);
        if (hookSlot >= 0) {
            pos = Hu3DData[hookMdlId].pos;
            rot = Hu3DData[hookMdlId].rot;
            if (CharHookAttach(slot, hookSlot, hookMdlId, &pos, &rot)) {
                return;
            }
        }
    }
    if (Hu3DData[modelId].hsf == NULL) {
        return;
    }
    Hu3DModelHookSet(modelId, objName, hookMdlId);
}

void Mp6ModelHookObjReset(HU3DMODELID modelId, char *objName)
{
    s16 slot;
    s32 hookSlot;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || objName == NULL) {
        return;
    }
    slot = Mp6ModelSlotFind(modelId);
    if (slot >= 0 && (CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0 || !Mp6ModelHasObjName(modelId, objName))) {
        hookSlot = Mp6HookSlotFromName(objName);
        if (hookSlot >= 0) {
            CharHookDetach(slot, hookSlot);
            return;
        }
    }
    if (Hu3DData[modelId].hsf == NULL) {
        return;
    }
    Hu3DModelHookObjReset(modelId, objName);
}

void Mp6ModelObjPosGet(HU3DMODELID modelId, char *objName, Vec *pos)
{
    s16 slot;
    s32 hookSlot;

    if (pos == NULL) {
        return;
    }
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || objName == NULL) {
        pos->x = pos->y = pos->z = 0.0f;
        return;
    }
    slot = Mp6ModelSlotFind(modelId);
    if (slot >= 0 && (CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0 || !Mp6ModelHasObjName(modelId, objName))) {
        hookSlot = Mp6HookSlotFromName(objName);
        if (hookSlot >= 0 && CharHookPosGet(slot, hookSlot, pos)) {
            return;
        }
    }
    if (Hu3DData[modelId].hsf == NULL) {
        pos->x = pos->y = pos->z = 0.0f;
        return;
    }
    Hu3DModelObjPosGet(modelId, objName, pos);
}

void Mp6ModelObjMtxGet(HU3DMODELID modelId, char *objName, Mtx mtx)
{
    s16 slot;
    s32 hookSlot;

    if (mtx == NULL) {
        return;
    }
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || objName == NULL) {
        MTXIdentity(mtx);
        return;
    }
    slot = Mp6ModelSlotFind(modelId);
    if (slot >= 0 && (CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0 || !Mp6ModelHasObjName(modelId, objName))) {
        hookSlot = Mp6HookSlotFromName(objName);
        if (hookSlot >= 0 && CharHookMtxGet(slot, hookSlot, mtx)) {
            return;
        }
    }
    if (Hu3DData[modelId].hsf == NULL) {
        MTXIdentity(mtx);
        return;
    }
    Hu3DModelObjMtxGet(modelId, objName, mtx);
}

/* Guard raw Euler bone force overrides on guest and N64 rigs whose bone axes differ
 * from Mario/Luigi's MP4 hero skeleton. */
void Mp6MotionForceSet(s16 modelId, char *objName, u32 attr, float val)
{
    s16 slot;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || objName == NULL || Hu3DData[modelId].hsf == NULL) {
        return;
    }
    slot = Mp6ModelSlotFind(modelId);
    if (slot >= 0 && (CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0)) {
        return;
    }
    Hu3DMotionForceSet(modelId, objName, attr, val);
}
