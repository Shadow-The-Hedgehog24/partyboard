/* Mario Party 5 minigame port: characters (include/mp5/mp5char.h).
 *
 * Every player plays in the body they picked (MP4 heroes, guests, N64 skins, Lancelot, Shadow, Pangoro, Koopa Kid ...):
 * the model always comes from MP4's CharModelCreate. MP5 code sees MP5 character numbers (GwPlayerConf[].charNo):
 * the character's own MP5 number when MP5 has it (heroes, Toad, Boo, Koopa Kid), else a free number 0-9 (lowest first),
 * so every MP5 per-character table has a row. The calls below change the number back to MP4's.
 *
 * Moves: MP5's hero rigs are MP4's (25 of MP5's move files are byte for byte MP4's), so an MP4 hero plays MP5's own
 * moves: data/mp5mot_<hero>.bin (DATADIR_MP5MOT0 + MP4 slot; file k = MP5 <hero>mot.bin file k, 200 + j = <hero>.bin
 * file j). Everyone else (Donkey Kong, guests, own-body characters) gets the same move from MP4 where MP4 has it
 * (MP5 -> MP4 twin table) and MP4's idle otherwise, never a hero's MP5 move on another rig (the v17z223 MP7 rule:
 * a hero move on Bowser's rig = T-pose). Game-folder moves (per character files in m5NN.bin) go the same way. */
#define MP5_CHAR_ENGINE /* this file calls MP4's own Char* functions */
#include "mp5/mp5compat.h"
#include "game/charhook.h"
#include "game/msm.h"
#include <string.h>

extern char *MakeObjectName(char *name);

/* ---- the number map ---- */

static s8 mp5ChrGame[8];               /* MP4 slot -> MP5 number */
static s8 mp5ChrEngine[MP5_CHARNO_MAX]; /* MP5 number -> MP4 slot, -1 nobody */
static HU3DMODELID mp5ChrModel[8];
static s16 mp5ChrTiming[8];
static s16 mp5ChrTimingPrev[8];
static HU3DMOTID mp5ChrMotPrev[8];
static float mp5ChrTimePrev[8];
static s16 mp5ChrMarkMot[8]; /* the move seen last frame, how far it was, and whether it passed its mark */
static float mp5ChrMarkTime[8];
static u8 mp5ChrMarkF[8];
static s16 mp5MotNowStart[HU3D_MOTION_MAX];
static s16 mp5MotNowEnd[HU3D_MOTION_MAX];
static s16 mp5ChrVoicePan[8];
static s16 mp5ChrVoiceVol[8];
#define MP5_SND_DONE_MAX 32
static int mp5SndDone[MP5_SND_DONE_MAX]; /* sound handles already seen to, newest over oldest */
static s16 mp5SndDonePos;
static int mp5CharLastHandle[8];

/* MP4 slot -> the character's own MP5 number, -1 when MP5 does not have it */
static s16 Mp5ChrOwn(s16 slot)
{
    static const s8 heroTbl[8] = { 0, 1, 2, 3, 4, -1, 5, 6 }; /* Mario Luigi Peach Yoshi Wario (DK) Daisy Waluigi */
    s16 guest;

    if (slot < 0 || slot >= 8) {
        return -1;
    }
    guest = CharGuestGet(slot);
    if (guest >= 0) {
        /* MP4 guests: 0 Toad, 2 Boo, 5 Koopa Kid have MP5 numbers; Toadette, Birdo, Dry Bones, Bowser and the
           own-body guests do not */
        return guest == 0 ? MP5_CHARNO_KINOPIO : guest == 2 ? MP5_CHARNO_TERESA : guest == 5 ? MP5_CHARNO_MINIKOOPA : -1;
    }
    return heroTbl[slot];
}

/* TRUE: this MP4 slot is an MP4 hero body that can play MP5's own moves */
static BOOL Mp5ChrMp5Moves(s16 slot)
{
    static s8 have[8]; /* 0 unknown, 1 data/mp5mot_<hero>.bin on the disc, 2 missing */
    static const char *path[8] = {
        "data/mp5mot_mario.bin", "data/mp5mot_luigi.bin", "data/mp5mot_peach.bin", "data/mp5mot_yoshi.bin",
        "data/mp5mot_wario.bin", "data/mp5mot_donkey.bin", "data/mp5mot_daisy.bin", "data/mp5mot_waluigi.bin",
    };

    if (slot < 0 || slot >= 8 || slot == 5 || CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0) {
        return FALSE;
    }
    if (have[slot] == 0) {
        have[slot] = (DVDConvertPathToEntrynum((char *)path[slot]) >= 0) ? 1 : 2;
        if (have[slot] == 2) {
            OSReport("mp5char: no %s, MP4 moves stand in\n", path[slot]);
        }
    }
    return have[slot] == 1;
}

void Mp5CharMapInit(void)
{
    s32 i, j;
    s16 c, own;

    for (i = 0; i < 8; i++) {
        mp5ChrGame[i] = -1;
        mp5ChrModel[i] = HU3D_MODELID_NONE;
        mp5ChrTiming[i] = 0;
        mp5ChrTimingPrev[i] = 0;
        mp5ChrMotPrev[i] = HU3D_MOTID_NONE;
        mp5ChrTimePrev[i] = -1.0f;
        mp5ChrMarkMot[i] = -1;
        mp5ChrMarkTime[i] = 0.0f;
        mp5ChrMarkF[i] = FALSE;
        mp5ChrVoicePan[i] = MSM_PAN_CENTER;
        mp5ChrVoiceVol[i] = MSM_VOL_MAX;
        mp5CharLastHandle[i] = 0;
    }
    for (i = 0; i < HU3D_MOTION_MAX; i++) {
        mp5MotNowStart[i] = -1;
        mp5MotNowEnd[i] = -1;
    }
    for (i = 0; i < MP5_CHARNO_MAX; i++) {
        mp5ChrEngine[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        c = GWPlayerCfg[i].character;
        own = Mp5ChrOwn(c);
        if (c >= 0 && c < 8 && own >= 0 && mp5ChrEngine[own] < 0 && mp5ChrGame[c] < 0) {
            mp5ChrEngine[own] = c;
            mp5ChrGame[c] = own;
        }
    }
    for (i = 0; i < 4; i++) {
        c = GWPlayerCfg[i].character;
        if (c < 0 || c >= 8 || mp5ChrGame[c] >= 0) {
            continue;
        }
        for (j = 0; j < MP5_CHARNO_NUM; j++) {
            if (mp5ChrEngine[j] < 0) {
                break;
            }
        }
        if (j < MP5_CHARNO_NUM) {
            mp5ChrEngine[j] = c;
            mp5ChrGame[c] = j;
        }
    }
    OSReport("mp5 chars: %d>%d %d>%d %d>%d %d>%d\n", GWPlayerCfg[0].character, Mp5ChrToGame(GWPlayerCfg[0].character),
        GWPlayerCfg[1].character, Mp5ChrToGame(GWPlayerCfg[1].character), GWPlayerCfg[2].character,
        Mp5ChrToGame(GWPlayerCfg[2].character), GWPlayerCfg[3].character, Mp5ChrToGame(GWPlayerCfg[3].character));
}

s16 Mp5ChrToGame(s16 slot)
{
    if (slot < 0 || slot >= 8) {
        return slot;
    }
    if (mp5ChrGame[slot] >= 0) {
        return mp5ChrGame[slot];
    }
    /* not playing (MP5 code asks about every character in some tables): its own number if free */
    if (Mp5ChrOwn(slot) >= 0 && mp5ChrEngine[Mp5ChrOwn(slot)] < 0) {
        return Mp5ChrOwn(slot);
    }
    return 0;
}

s16 Mp5ChrToEngine(s16 charNo)
{
    static const s8 ownTbl[MP5_CHARNO_MAX] = { 0, 1, 2, 3, 4, 6, 7, 0, 0, 0, 0, 0, 0 };

    if (charNo < 0 || charNo >= MP5_CHARNO_MAX) {
        return charNo < 0 ? charNo : 0;
    }
    if (mp5ChrEngine[charNo] >= 0) {
        return mp5ChrEngine[charNo];
    }
    return ownTbl[charNo];
}

s16 Mp5ChrTwin(s16 slot)
{
    return Mp5ChrMp5Moves(slot) ? Mp5ChrOwn(slot) : -1;
}

BOOL Mp5ChrUsesMp5Moves(s16 charNo)
{
    return Mp5ChrMp5Moves(Mp5ChrToEngine(charNo));
}

/* Custom display name for an active MP5 character slot when it holds Donkey Kong or a guest */
const char *Mp5ChrCustomNameGet(s16 charNo)
{
    s16 slot;
    s16 guest;
    const char *name;

    if (charNo < 0 || charNo >= MP5_CHARNO_MAX) {
        return NULL;
    }
    slot = mp5ChrEngine[charNo];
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

/* ---- MP5 move numbers -> MP4 data numbers ---- */

/* MP5 <char>mot.bin file -> MP4 mariomot.bin file with the same/matched full-body or overlay move, -1 none */
static const s16 mp5MotTwin[][2] = {
    { 0, 0 }, { 1, 2 }, { 2, 3 }, { 3, 5 }, { 4, 6 }, { 5, 7 }, { 6, 23 }, { 7, 24 },
    { 8, 8 }, { 9, 9 }, { 10, 10 }, { 11, 47 }, { 12, 96 }, { 13, 53 }, { 14, 54 }, { 15, 12 },
    { 16, 13 }, { 17, 14 }, { 18, 15 }, { 19, 16 }, { 20, 17 }, { 21, 19 }, { 22, 21 }, { 23, 22 },
    { 24, 25 }, { 25, 26 }, { 26, 27 }, { 27, 28 }, { 28, 66 }, { 29, 42 }, { 30, 43 }, { 33, 49 },
    { 36, 27 }, { 37, 93 }, { 38, 88 }, { 39, 89 }, { 40, 71 }, { 41, 2 }, { 43, 20 }, { 44, 30 }, { 45, 72 },
    { 46, 73 }, { 47, 75 }, { 48, 23 }, { 49, 114 }, { 50, 23 }, { 51, 114 }, { 53, 51 }, { 54, 26 },
    { 55, 4 }, { 57, 31 }, { 62, 98 }, { 63, 20 }, { 64, 48 }, { 65, 50 }, { 66, 78 }, { 67, 23 },
    { 68, 36 }, { 69, 41 }, { 70, 0 }, { 77, 2 }, { 79, 70 }, { 81, 91 }, { 90, 91 }, { 92, 13 }, { 93, 15 }, { 94, 91 }, { 96, 23 },
    { 99, 118 }, { 105, 120 }, { 114, 36 }, { 115, 130 }, { 117, 2 }, { 121, 78 }, { 122, 2 }, { 123, 3 }, { 125, 24 }, { 128, 20 },
    { 136, 63 }, { 140, 2 }, { 142, 11 }, { 143, 23 }, { 144, 24 },
};
/* MP5 <char>.bin (model archive) file -> MP4 mariomot.bin file */
static const s16 mp5BinTwin[][2] = {
    { 4, 0 }, { 5, 2 }, { 6, 3 }, { 7, 5 }, { 8, 6 }, { 9, 7 }, { 10, 23 }, { 11, 24 },
    { 12, 8 }, { 13, 9 }, { 14, 10 }, { 15, 47 }, { 16, 96 }, { 17, 53 }, { 18, 54 }, { 19, 12 },
    { 20, 13 }, { 21, 14 }, { 22, 15 }, { 23, 16 }, { 24, 17 }, { 25, 19 }, { 26, 21 }, { 27, 22 },
    { 28, 25 }, { 29, 26 }, { 30, 27 }, { 31, 28 }, { 32, 66 }, { 33, 30 }, { 34, 42 }, { 35, 43 },
    { 38, 5 }, { 39, 19 }, { 41, 49 },
    { 44, 27 }, { 46, 93 }, { 47, 88 }, { 48, 89 }, { 49, 71 }, { 52, 20 }, { 53, 30 }, { 54, 72 },
    { 55, 73 }, { 56, 75 }, { 57, 23 }, { 58, 114 }, { 59, 23 }, { 60, 114 }, { 62, 51 }, { 63, 26 },
    { 64, 4 }, { 66, 31 }, { 67, 8 }, { 72, 98 }, { 73, 19 }, { 74, 20 }, { 75, 48 }, { 76, 50 }, { 77, 78 }, { 78, 23 },
    { 79, 36 }, { 80, 41 }, { 81, 0 }, { 88, 7 }, { 93, 19 }, { 94, 49 }, { 95, 9 }, { 98, 19 }, { 99, 70 },
    { 101, 7 }, { 103, 91 }, { 105, 19 }, { 111, 9 }, { 114, 30 }, { 116, 8 }, { 117, 19 }, { 120, 91 },
    { 122, 0 }, { 124, 3 }, { 125, 7 }, { 126, 14 }, { 127, 13 }, { 129, 91 },
    { 134, 118 }, { 140, 120 }, { 144, 7 }, { 147, 2 }, { 148, 49 }, { 149, 30 }, { 150, 12 },
    { 151, 30 }, { 152, 7 }, { 153, 49 }, { 154, 19 }, { 159, 36 }, { 160, 130 },
    { 162, 2 }, { 166, 78 }, { 168, 2 }, { 169, 3 }, { 170, 19 }, { 173, 19 }, { 176, 19 },
    { 184, 9 }, { 187, 8 }, { 188, 9 }, { 189, 9 },
    { 190, 66 }, { 199, 11 }, { 204, 63 }, { 209, 19 }, { 210, 19 },
    { 213, 0 }, { 214, 3 }, { 215, 7 }, { 216, 9 }, { 217, 8 }, { 221, 8 },
};

/* MP5 character motions that contain a "NOW" timing track: { file, startFrame, endFrame (-1 = until end) } */
static const s16 mp5MotNowTbl[][3] = {
    { 11, 26, -1 }, { 12, 5, -1 }, { 35, 13, 79 }, { 76, 0, -1 },
    { 78, 9, 10 }, { 82, 9, -1 }, { 87, 14, 15 }, { 88, 14, 15 },
};
static const s16 mp5BinNowTbl[][3] = {
    { 15, 26, -1 }, { 16, 5, -1 }, { 43, 13, 79 }, { 96, 0, -1 },
    { 98, 9, 10 }, { 104, 9, -1 }, { 112, 14, 15 }, { 113, 14, 15 }, { 176, 9, 10 },
};

static BOOL Mp5NowWindowFind(s32 kind, s32 file, s16 *outStart, s16 *outEnd)
{
    const s16 (*tbl)[3];
    s32 num;
    s32 i;

    if (kind == 1) {
        tbl = mp5MotNowTbl;
        num = sizeof(mp5MotNowTbl) / sizeof(mp5MotNowTbl[0]);
    }
    else if (kind == 2) {
        tbl = mp5BinNowTbl;
        num = sizeof(mp5BinNowTbl) / sizeof(mp5BinNowTbl[0]);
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

static s32 Mp5TwinFind(const s16 (*tbl)[2], s32 num, s32 file)
{
    s32 i;

    for (i = 0; i < num; i++) {
        if (tbl[i][0] == file) {
            return tbl[i][1];
        }
    }
    return -1;
}

/* MP5 charDataDirTbl (MP5 charman.c): mdl0-3, mot, model archive per MP5 character */
unsigned int charDataDirTbl[MP5_CHARNO_MAX][6] = {
    { DATA_mariomdl0, DATA_mariomdl1, DATA_mariomdl2, DATA_mariomdl3, DATA_mariomot, DATA_mario },
    { DATA_luigimdl0, DATA_luigimdl1, DATA_luigimdl2, DATA_luigimdl3, DATA_luigimot, DATA_luigi },
    { DATA_peachmdl0, DATA_peachmdl1, DATA_peachmdl2, DATA_peachmdl3, DATA_peachmot, DATA_peach },
    { DATA_yoshimdl0, DATA_yoshimdl1, DATA_yoshimdl2, DATA_yoshimdl3, DATA_yoshimot, DATA_yoshi },
    { DATA_wariomdl0, DATA_wariomdl1, DATA_wariomdl2, DATA_wariomdl3, DATA_wariomot, DATA_wario },
    { DATA_daisymdl0, DATA_daisymdl1, DATA_daisymdl2, DATA_daisymdl3, DATA_daisymot, DATA_daisy },
    { DATA_waluigimdl0, DATA_waluigimdl1, DATA_waluigimdl2, DATA_waluigimdl3, DATA_waluigimot, DATA_waluigi },
    { DATA_kinopiomdl0, DATA_kinopiomdl1, DATA_kinopiomdl2, DATA_kinopiomdl3, DATA_kinopiomot, DATA_kinopio },
    { DATA_teresamdl0, DATA_teresamdl1, DATA_teresamdl2, DATA_teresamdl3, DATA_teresamot, DATA_teresa },
    { DATA_minikoopamdl0, DATA_minikoopamdl1, DATA_minikoopamdl2, DATA_minikoopamdl3, DATA_minikoopamot, DATA_minikoopa },
    { DATA_minikoopaRmdl0, DATA_minikoopaRmdl1, DATA_minikoopaRmdl2, DATA_minikoopaRmdl3, DATA_minikoopamot, DATA_minikoopaR },
    { DATA_minikoopaGmdl0, DATA_minikoopaGmdl1, DATA_minikoopaGmdl2, DATA_minikoopaGmdl3, DATA_minikoopamot, DATA_minikoopaG },
    { DATA_minikoopaBmdl0, DATA_minikoopaBmdl1, DATA_minikoopaBmdl2, DATA_minikoopaBmdl3, DATA_minikoopamot, DATA_minikoopaB },
};

/* 0 no, 1 an MP5 move folder (<char>mot), 2 an MP5 model archive (<char>), 3 an MP5 LOD model folder */
static s32 Mp5CharDirKind(u32 dataNum)
{
    u32 dir = dataNum & 0xFFFF0000;
    s32 i, j;

    if (dir == 0) {
        return 1; /* MP5 CharMotionCreate: dir 0 = the character's own move folder */
    }
    for (i = 0; i < MP5_CHARNO_MAX; i++) {
        if (dir == charDataDirTbl[i][4]) {
            return 1;
        }
        if (dir == charDataDirTbl[i][5]) {
            return 2;
        }
        for (j = 0; j < 4; j++) {
            if (dir == charDataDirTbl[i][j]) {
                return 3;
            }
        }
    }
    if (dir == DATA_donkeymot) {
        return 1;
    }
    if (dir == DATA_donkey) {
        return 2;
    }
    return 0;
}

BOOL Mp5CharDirCheck(u32 dataNum)
{
    return Mp5CharDirKind(dataNum) != 0;
}

/* an MP5 character file read outside a character call (MP5 code reading e.g. mario.bin file j directly):
   resolve the actual character's MP4 slot so heroes get their own MP5 moves and DK/guests/N64 skins get MP4 twins */
u32 Mp5CharDataNum(u32 dataNum)
{
    static const s32 mdlDir[8] = { DATADIR_MARIOMDL1, DATADIR_LUIGIMDL1, DATADIR_PEACHMDL1, DATADIR_YOSHIMDL1,
        DATADIR_WARIOMDL1, DATADIR_DONKEYMDL1, DATADIR_DAISYMDL1, DATADIR_WALUIGIMDL1 };
    static const s32 motDir[8] = { DATADIR_MARIOMOT, DATADIR_LUIGIMOT, DATADIR_PEACHMOT, DATADIR_YOSHIMOT,
        DATADIR_WARIOMOT, DATADIR_DONKEYMOT, DATADIR_DAISYMOT, DATADIR_WALUIGIMOT };
    s32 file = FILENUM(dataNum);
    u32 dir = dataNum & 0xFFFF0000;
    s32 kind = Mp5CharDirKind(dataNum);
    s32 i, j, twin;
    s16 slot = 0;

    for (i = 0; i < MP5_CHARNO_MAX; i++) {
        if (dir == charDataDirTbl[i][4] || dir == charDataDirTbl[i][5]) {
            slot = Mp5ChrToEngine((s16)i);
            break;
        }
        for (j = 0; j < 4; j++) {
            if (dir == charDataDirTbl[i][j]) {
                slot = Mp5ChrToEngine((s16)i);
                return DATA_MAKE_NUM(mdlDir[slot & 7], j > 1 ? j - 1 : 0);
            }
        }
    }
    if (dir == DATA_donkey || dir == DATA_donkeymot) {
        slot = 5;
    }
    if (kind == 1 || kind == 2) {
        if (Mp5ChrMp5Moves(slot)) {
            return DATA_MAKE_NUM(DATADIR_MP5MOT0 + (slot << 16), (kind == 2 ? 200 : 0) + file);
        }
        twin = (kind == 1) ? Mp5TwinFind(mp5MotTwin, sizeof(mp5MotTwin) / sizeof(mp5MotTwin[0]), file)
                           : Mp5TwinFind(mp5BinTwin, sizeof(mp5BinTwin) / sizeof(mp5BinTwin[0]), file);
        return DATA_MAKE_NUM(motDir[slot & 7], twin >= 0 ? twin : 0);
    }
    return DATA_MAKE_NUM(DATADIR_MARIOMDL1, 0);
}

/* MP4 data number of MP5 move dataNum for the character in MP4 slot 'slot' */
static s32 Mp5MotDataNum(s16 slot, u32 dataNum)
{
    s32 file = FILENUM(dataNum);
    s32 kind = Mp5CharDirKind(dataNum);
    s32 twin;
    BOOL own = Mp5ChrMp5Moves(slot);

    if (kind == 1 || kind == 2) {
        if (own) {
            return DATA_MAKE_NUM(DATADIR_MP5MOT0 + (slot << 16), (kind == 2 ? 200 : 0) + file);
        }
        twin = (kind == 1) ? Mp5TwinFind(mp5MotTwin, sizeof(mp5MotTwin) / sizeof(mp5MotTwin[0]), file)
                           : Mp5TwinFind(mp5BinTwin, sizeof(mp5BinTwin) / sizeof(mp5BinTwin[0]), file);
        /* MP4 chrman.c reads DATADIR_MARIOMOT file n from the character's own move folder (guests: their own fit) */
        return DATA_MAKE_NUM(DATADIR_MARIOMOT, twin >= 0 ? twin : 0);
    }
    /* a move of the game's own folder, made for an MP5 hero rig (never put hero moves on guests or N64 skins) */
    if (own || (Mp5ChrOwn(slot) >= 0 && CharGuestGet(slot) < 0 && CharSkinGet(slot) == 0)) {
        return (s32)Mp5DataNum(dataNum);
    }
    return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
}

/* ---- the calls ---- */

#define ENG(charNo) Mp5ChrToEngine(charNo)

HU3DMODELID Mp5CharModelGet(s16 charNo)
{
    s16 slot = ENG(charNo);

    return (slot >= 0 && slot < 8) ? mp5ChrModel[slot] : HU3D_MODELID_NONE;
}

static void Mp5CharTimingHook(HU3DMODELID modelId, HU3DMOTID motId, BOOL lagF)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (mp5ChrModel[i] == modelId) {
            if (mp5ChrTiming[i] < 2) {
                mp5ChrTiming[i]++;
            }
            return;
        }
    }
}

/* where the body's running move is (the move being blended in counts first); FALSE nobody there */
static BOOL Mp5CharMoveGet(s16 slot, HU3DMOTID *motId, float *time, float *last)
{
    HU3DMODEL *modelP;
    HU3DMOTWORK *work;

    if (mp5ChrModel[slot] < 0 || mp5ChrModel[slot] >= HU3D_MODEL_MAX || Hu3DData[mp5ChrModel[slot]].hsf == NULL) {
        return FALSE;
    }
    modelP = &Hu3DData[mp5ChrModel[slot]];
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

/* Every frame after timing hooks: track per-motion "NOW" windows for all characters
 * (MP4 character models lack a "NOW" object, so heroes, DK, guests, and N64 skins all fire here). */
void Mp5CharTimingUpdate(void)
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
        if (mp5ChrTiming[i] != mp5ChrTimingPrev[i]) {
            active = TRUE;
        }
        if (!active && !Hu3DPauseF && mp5ChrModel[i] >= 0 && mp5ChrModel[i] < HU3D_MODEL_MAX) {
            modelP = &Hu3DData[mp5ChrModel[i]];
            if (modelP->hsf != NULL && (modelP->attr & HU3D_ATTR_MOTION_OFF) == 0) {
                motId = modelP->motId;
                curTime = modelP->motWork.time;
                if (motId < 0 || motId >= HU3D_MOTION_MAX || mp5MotNowStart[motId] < 0) {
                    if (modelP->motIdShift >= 0 && modelP->motIdShift < HU3D_MOTION_MAX
                        && mp5MotNowStart[modelP->motIdShift] >= 0) {
                        motId = modelP->motIdShift;
                        curTime = modelP->motShiftWork.time;
                    }
                }
                if (motId >= 0 && motId < HU3D_MOTION_MAX && mp5MotNowStart[motId] >= 0) {
                    prevTime = (mp5ChrMotPrev[i] == motId) ? mp5ChrTimePrev[i] : -1.0f;
                    startF = (float)mp5MotNowStart[motId];
                    maxT = Hu3DMotionMotionMaxTimeGet(motId);
                    if (maxT > 1.0f && startF >= maxT) {
                        startF = maxT - 1.0f;
                    }
                    if (mp5MotNowEnd[motId] < 0) {
                        if (curTime + 0.0001f >= startF) {
                            active = TRUE;
                        }
                    }
                    else {
                        endF = (float)mp5MotNowEnd[motId];
                        if ((curTime + 0.0001f >= startF && curTime < endF)
                            || (prevTime < startF && curTime + 0.0001f >= startF)) {
                            active = TRUE;
                        }
                    }
                    mp5ChrMotPrev[i] = motId;
                    mp5ChrTimePrev[i] = curTime;
                }
                else {
                    mp5ChrMotPrev[i] = HU3D_MOTID_NONE;
                    mp5ChrTimePrev[i] = -1.0f;
                }
            }
            if (active && mp5ChrTiming[i] < 2) {
                mp5ChrTiming[i]++;
            }
        }
        if (!active) {
            mp5ChrTiming[i] = 0;
        }
        mp5ChrTimingPrev[i] = mp5ChrTiming[i];
        if (!Mp5CharMoveGet((s16)i, &markMot, &markTime, &markLast)) {
            mp5ChrMarkMot[i] = -1;
            continue;
        }
        if (markMot != mp5ChrMarkMot[i] || markTime < mp5ChrMarkTime[i]) {
            mp5ChrMarkF[i] = FALSE; /* another move, or the same one again */
        }
        if (active) {
            mp5ChrMarkF[i] = TRUE;
        }
        mp5ChrMarkMot[i] = markMot;
        mp5ChrMarkTime[i] = markTime;
    }
    Mp5CharSndUpdate();
}

HU3DMODELID Mp5CharModelCreate(s16 charNo, s16 model)
{
    s16 slot = ENG(charNo);
    HU3DMODELID mdlId;

    if (slot < 0 || slot >= 8) {
        return HU3D_MODELID_NONE;
    }
    mdlId = CharModelCreate(slot, model);
    mp5ChrModel[slot] = mdlId;
    if (mdlId >= 0 && mdlId < HU3D_MODEL_MAX) {
        mp5ChrTiming[slot] = 0;
        mp5ChrTimingPrev[slot] = 0;
        mp5ChrMotPrev[slot] = HU3D_MOTID_NONE;
        mp5ChrTimePrev[slot] = -1.0f;
        Hu3DMotionTimingHookSet(mdlId, Mp5CharTimingHook);
    }
    return mdlId;
}

HU3DMOTID Mp5CharMotionCreate(s16 charNo, unsigned int dataNum)
{
    s16 slot = ENG(charNo);
    s32 kind = Mp5CharDirKind(dataNum);
    s32 file = FILENUM(dataNum);
    HU3DMOTID motId = CharMotionCreate(slot, Mp5MotDataNum(slot, dataNum));
    s16 nowStart;
    s16 nowEnd;

    if (motId >= 0 && motId < HU3D_MOTION_MAX) {
        if (Mp5NowWindowFind(kind, file, &nowStart, &nowEnd)) {
            mp5MotNowStart[motId] = nowStart;
            mp5MotNowEnd[motId] = nowEnd;
        }
        else {
            mp5MotNowStart[motId] = -1;
            mp5MotNowEnd[motId] = -1;
        }
    }
    return motId;
}

HU3DMODELID Mp5CharModelMotListCreate(s16 charNo, s16 model, unsigned int *motDataNum, HU3DMOTID *motId)
{
    HU3DMODELID mdlId = Mp5CharModelCreate(charNo, model);
    s16 no;

    if (motDataNum != NULL && motId != NULL) {
        for (no = 0; motDataNum[no] != 0; no++) {
            motId[no] = Mp5CharMotionCreate(charNo, motDataNum[no]);
        }
    }
    Mp5CharMotionDataClose(charNo);
    return mdlId;
}

void Mp5CharMotionKill(s16 charNo, unsigned int motId)
{
    if ((s32)motId >= 0 && (s32)motId < HU3D_MOTION_MAX) {
        mp5MotNowStart[motId] = -1;
        mp5MotNowEnd[motId] = -1;
    }
    CharMotionKill(ENG(charNo), motId);
}

void Mp5CharMotionDataClose(s16 charNo)
{
    CharMotionDataClose(ENG(charNo));
}

void Mp5CharModelDataClose(s16 charNo)
{
    CharModelDataClose(ENG(charNo));
}

void Mp5CharModelKill(s16 charNo)
{
    s16 slot = ENG(charNo);

    if (charNo < 0) {
        CharModelKill(charNo); /* -1: every character */
        for (slot = 0; slot < 8; slot++) {
            mp5ChrModel[slot] = HU3D_MODELID_NONE;
        }
        return;
    }
    CharModelKill(slot);
    if (slot >= 0 && slot < 8) {
        mp5ChrModel[slot] = HU3D_MODELID_NONE;
    }
}

void Mp5CharMotionSet(s16 charNo, HU3DMOTID motId)
{
    CharMotionSet(ENG(charNo), motId);
}

char **Mp5CharModelEyeBmpGet(s16 charNo, s16 model)
{
    return CharModelEyeBmpGet(ENG(charNo), model);
}

/* Cross-rig character bone hook helpers (game/charhook.h) so guests and N64 skins
 * hold props and report bone positions/matrices accurately in all 76 MP5 minigames. */
static s16 Mp5CharSlotOfModel(HU3DMODELID modelId)
{
    s16 i;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return -1;
    }
    for (i = 0; i < CHARNO_MAX; i++) {
        if (mp5ChrModel[i] == modelId || CharModelIdGet(i) == modelId) {
            return i;
        }
    }
    return -1;
}

static BOOL Mp5ModelHasObj(HU3DMODELID modelId, const char *objName)
{
    char targetName[0x100];
    const char *made;
    HSFDATA *hsf;
    HSFOBJECT *obj;
    s16 i;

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

static BOOL Mp5StrHas(const char *hay, const char *needle)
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

static s32 Mp5CharHookSlotFromName(const char *objName)
{
    const char *base;

    if (objName == NULL) {
        return -1;
    }
    base = MakeObjectName((char *)objName);
    if (base == NULL) {
        base = objName;
    }
    /* Check feet (-fr/-fl) before hands (-r/-l) to avoid substring collisions */
    if (Mp5StrHas(base, "itemhook-fr") || Mp5StrHas(base, "itemhook_fr")
        || Mp5StrHas(base, "itemhook_FR") || Mp5StrHas(base, "ske_R_shoe")
        || Mp5StrHas(base, "ske_r_shoe") || Mp5StrHas(base, "ske_R_foot")
        || strcmp(base, "Foot_R") == 0 || strcmp(base, "RFoot") == 0) {
        return CHAR_HOOK_FOOT_R;
    }
    if (Mp5StrHas(base, "itemhook-fl") || Mp5StrHas(base, "itemhook_fl")
        || Mp5StrHas(base, "itemhook_FL") || Mp5StrHas(base, "ske_L_shoe")
        || Mp5StrHas(base, "ske_l_shoe") || Mp5StrHas(base, "ske_L_foot")
        || strcmp(base, "Foot_L") == 0 || strcmp(base, "LFoot") == 0) {
        return CHAR_HOOK_FOOT_L;
    }
    if (Mp5StrHas(base, "itemhook-r") || Mp5StrHas(base, "itemhook_r")
        || Mp5StrHas(base, "itemhook_R") || Mp5StrHas(base, "ske_R_hand")
        || Mp5StrHas(base, "ske_r_hand") || strcmp(base, "Hand_R") == 0
        || strcmp(base, "RHand") == 0 || strcmp(base, "Sword_Point_R") == 0) {
        return CHAR_HOOK_HAND_R;
    }
    if (Mp5StrHas(base, "itemhook-l") || Mp5StrHas(base, "itemhook_l")
        || Mp5StrHas(base, "itemhook_L") || Mp5StrHas(base, "ske_L_hand")
        || Mp5StrHas(base, "ske_l_hand") || strcmp(base, "Hand_L") == 0
        || strcmp(base, "LHand") == 0 || strcmp(base, "Sword_Point_L") == 0) {
        return CHAR_HOOK_HAND_L;
    }
    if (Mp5StrHas(base, "itemhook-body") || Mp5StrHas(base, "itemhook_body")
        || Mp5StrHas(base, "itemhook_C") || Mp5StrHas(base, "itemhook_c")
        || Mp5StrHas(base, "ske_body") || Mp5StrHas(base, "root_body")
        || Mp5StrHas(base, "ske_hip")) {
        return CHAR_HOOK_BODY;
    }
    if (Mp5StrHas(base, "itemhook_M") || Mp5StrHas(base, "itemhook_m")
        || Mp5StrHas(base, "ske_mouth") || Mp5StrHas(base, "mouth_")) {
        return CHAR_HOOK_MOUTH;
    }
    if (Mp5StrHas(base, "ske_head") || Mp5StrHas(base, "obj_head")
        || Mp5StrHas(base, "root_head") || Mp5StrHas(base, "eff_head")
        || Mp5StrHas(base, "root_hair1") || strcmp(base, "hair1") == 0
        || Mp5StrHas(base, "-head")
        || strcmp(base, "head") == 0 || strcmp(base, "Head") == 0) {
        return CHAR_HOOK_HEAD;
    }
    return -1;
}

/* MP5 hook names resolved via cross-rig game/charhook.h for every hero, guest, and N64 skin. */
char *Mp5CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo)
{
    s16 slot = ENG(charNo);
    const char *hookName;

    if (slot >= 0 && slot < CHARNO_MAX && hookNo >= 0 && hookNo < CHAR_HOOK_MAX) {
        hookName = CharHookNameGet(slot, hookNo);
        if (hookName != NULL) {
            return (char *)hookName;
        }
    }
    return CharModelItemHookGet(slot, model, hookNo);
}

void Mp5ModelHookSet(HU3DMODELID modelId, char *objName, HU3DMODELID hookMdlId)
{
    s16 slot;
    s32 hookSlot;
    Vec posOfs;
    Vec rotOfs;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || objName == NULL
        || hookMdlId < 0 || hookMdlId >= HU3D_MODEL_MAX) {
        return;
    }
    slot = Mp5CharSlotOfModel(modelId);
    if (slot >= 0 && (CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0 || !Mp5ModelHasObj(modelId, objName))) {
        hookSlot = Mp5CharHookSlotFromName(objName);
        if (hookSlot >= 0) {
            posOfs = Hu3DData[hookMdlId].pos;
            rotOfs = Hu3DData[hookMdlId].rot;
            if (CharHookAttach(slot, hookSlot, hookMdlId, &posOfs, &rotOfs)) {
                return;
            }
        }
    }
    if (Hu3DData[modelId].hsf == NULL) {
        return;
    }
    Hu3DModelHookSet(modelId, objName, hookMdlId);
}

void Mp5ModelHookObjReset(HU3DMODELID modelId, char *objName)
{
    s16 slot;
    s32 hookSlot;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || objName == NULL) {
        return;
    }
    slot = Mp5CharSlotOfModel(modelId);
    if (slot >= 0 && (CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0 || !Mp5ModelHasObj(modelId, objName))) {
        hookSlot = Mp5CharHookSlotFromName(objName);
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

void Mp5ModelObjPosGet(HU3DMODELID modelId, char *objName, Vec *pos)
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
    slot = Mp5CharSlotOfModel(modelId);
    if (slot >= 0 && (CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0 || !Mp5ModelHasObj(modelId, objName))) {
        hookSlot = Mp5CharHookSlotFromName(objName);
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

void Mp5ModelObjMtxGet(HU3DMODELID modelId, char *objName, Mtx mtx)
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
    slot = Mp5CharSlotOfModel(modelId);
    if (slot >= 0 && (CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0 || !Mp5ModelHasObj(modelId, objName))) {
        hookSlot = Mp5CharHookSlotFromName(objName);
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

/* Guard raw Euler bone force overrides (e.g. Leaf Leap ske_head pitch) on guest and N64 rigs
 * whose bone axes differ from Mario/Luigi's MP4 hero skeleton. */
void Mp5MotionForceSet(s16 modelId, char *objName, u32 attr, float val)
{
    s16 slot;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || objName == NULL || Hu3DData[modelId].hsf == NULL) {
        return;
    }
    slot = Mp5CharSlotOfModel(modelId);
    if (slot >= 0 && (CharGuestGet(slot) >= 0 || CharSkinGet(slot) != 0)) {
        return;
    }
    Hu3DMotionForceSet(modelId, objName, attr, val);
}

void Mp5CharMotionTimeSet(s16 charNo, float time)
{
    CharMotionTimeSet(ENG(charNo), time);
}

float Mp5CharMotionTimeGet(s16 charNo)
{
    return CharMotionTimeGet(ENG(charNo));
}

float Mp5CharMotionMaxTimeGet(s16 charNo)
{
    return CharMotionMaxTimeGet(ENG(charNo));
}

/* MP5's end check (end frame, like Hu3DMotionEndCheck, lib/mp5engine.c) */
BOOL Mp5CharMotionEndCheck(s16 charNo)
{
    HU3DMODELID mdlId = Mp5CharModelGet(charNo);

    if (mdlId >= 0) {
        return Mp5MotionEndCheck(mdlId);
    }
    return CharMotionEndCheck(ENG(charNo));
}

HU3DMOTID Mp5CharMotionShiftIDGet(s16 charNo)
{
    return CharMotionShiftIDGet(ENG(charNo));
}

void Mp5CharMotionShiftSet(s16 charNo, HU3DMOTID motId, float start, float end, u32 attr)
{
    CharMotionShiftSet(ENG(charNo), motId, start, end, attr);
}

float Mp5CharMotionShiftTimeGet(s16 charNo)
{
    return CharMotionShiftTimeGet(ENG(charNo));
}

void Mp5CharMotionSpeedSet(s16 charNo, float speed)
{
    CharMotionSpeedSet(ENG(charNo), speed);
}

void Mp5CharMotionStartEndSet(s16 charNo, float start, float end)
{
    HU3DMODELID mdlId = Mp5CharModelGet(charNo);

    if (mdlId >= 0) {
        Hu3DMotionStartEndSet(mdlId, start, end);
    }
}

void Mp5CharModelAttrSet(s16 charNo, u32 attr)
{
    HU3DMODELID mdlId = Mp5CharModelGet(charNo);

    if (mdlId >= 0) {
        Hu3DModelAttrSet(mdlId, attr);
    }
}

void Mp5CharModelAttrReset(s16 charNo, u32 attr)
{
    HU3DMODELID mdlId = Mp5CharModelGet(charNo);

    if (mdlId >= 0) {
        Hu3DModelAttrReset(mdlId, attr);
    }
}

/* MP5 charHeightTbl by MP5 number; characters MP5 lacks: guest/hero height */
float Mp5CharModelHeightGet(s16 charNo)
{
    static const float heightTbl[MP5_CHARNO_MAX] = { 150, 170, 188, 169, 164, 180, 210, 120, 150, 150, 150, 150, 150 };
    s16 slot = ENG(charNo);
    s16 own = Mp5ChrOwn(slot);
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
        if (guest == CHAR_GUEST_TOADETTE) {
            return 120.0f;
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
    if (charNo >= 0 && charNo < MP5_CHARNO_MAX) {
        return heightTbl[charNo];
    }
    return 150.0f;
}

/* 0 no mark of the move was passed lately, 1 the first frame of one, 2 later frames. A move without a mark (an MP4
   stand-in on a guest's or Donkey Kong's body) counts as passing one when it ends: the games wait for it. */
s32 Mp5CharModelTimingHookNoGet(s16 charNo)
{
    s16 slot = ENG(charNo);
    HU3DMOTID motId;
    float time, last;

    if (slot < 0 || slot >= 8) {
        return 0;
    }
    if (mp5ChrTiming[slot] != 0) {
        return mp5ChrTiming[slot] == 1 ? 1 : 2;
    }
    if (Mp5CharMoveGet(slot, &motId, &time, &last) && time >= last && !(mp5ChrMarkF[slot] && mp5ChrMarkMot[slot] == motId)) {
        return 1;
    }
    return 0;
}

void Mp5CharModelHookDustCreate(s16 charNo, char *objName)
{
    CharModelHookDustCreate(ENG(charNo), objName);
}

void Mp5CharModelHitCreate(s16 charNo)
{
    CharModelHitCreate(ENG(charNo));
}

void Mp5CharModelShoeHitCreate(s16 charNo)
{
    CharModelShoeHitCreate(ENG(charNo));
}

void Mp5CharMotionVoiceOnSet(s16 charNo, s16 motNo, BOOL voiceOn)
{
    CharMotionVoiceOnSet(ENG(charNo), motNo, voiceOn);
}

void Mp5CharModelVoicePanAutoSet(s16 charNo, BOOL voicePanAuto)
{
    CharModelVoicePanAutoSet(ENG(charNo), voicePanAuto);
}

void Mp5CharModelFxFlagSet(s16 charNo, BOOL fxFlag)
{
    CharModelFxFlagSet(ENG(charNo), fxFlag);
}

/* MP5 keeps a hidden character's move running when asked; MP4 always does */
void Mp5CharMotionUpdateSet(s16 charNo, unsigned int dataNum, BOOL updateF)
{
}

void Mp5CharModelStepFxSet(s16 charNo, s16 stepFx)
{
    CharModelStepFxSet(ENG(charNo), stepFx);
}

void Mp5CharModelLandDustCreate(s16 charNo, HuVecF *pos)
{
    HU3DMODELID mdlId = Mp5CharModelGet(charNo);

    if (mdlId >= 0 && mdlId < HU3D_MODEL_MAX && pos != NULL) {
        CharEffectSmokeCreate(Hu3DData[mdlId].cameraBit, pos);
    }
}

/* ---- MP5's crying tears ---- */
#define MPCRY_ANIM_READ() Mp5DataSelHeapReadNum(DATA_effect + 9, HU_MEMNUM_OVL, HEAP_MODEL)
#include "mp5/mpcry_body.h"

void Mp5CharModelCryCreate(s16 charNo, float yOfs, float ofsY)
{
    static char *headName[7] = { "root_head", "root_head", "root_hair1", "ske_head", "eff_head", "hair1", "eff_head" };

    MpCryModelCreate(Mp5CharModelGet(charNo), (charNo >= 0 && charNo < 7) ? headName[charNo] : NULL, yOfs, ofsY);
}

void Mp5CharModelVoicePanSet(s16 charNo, s16 pan)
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
    mp5ChrVoicePan[slot] = pan;
}

void Mp5CharModelVoiceVolSet(s16 charNo, s16 vol)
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
    mp5ChrVoiceVol[slot] = vol;
}

/* ---- volume and side of a character's sounds ----
 * MP5 charman.c keeps a volume and a pan per character and starts every sound of its moves (steps, jumps, voice lines)
 * with them. MP4's chrman.c starts the same sounds itself, at full volume in the middle. Mp5CharSndUpdate runs right
 * after it in the same frame, finds the sounds that began since the last frame and gives them their volume and side.
 * Sounds the game asks for by name (CharFXPlay...) bring their own and are left alone, as in MP5. */
static BOOL Mp5SndDoneCheck(int handle)
{
    s16 i;

    for (i = 0; i < MP5_SND_DONE_MAX; i++) {
        if (mp5SndDone[i] == handle) {
            return TRUE;
        }
    }
    return FALSE;
}

static void Mp5SndDoneSet(int handle)
{
    mp5SndDone[mp5SndDonePos] = handle;
    mp5SndDonePos = (mp5SndDonePos + 1) % MP5_SND_DONE_MAX;
}

void Mp5CharSndUpdate(void)
{
    s16 slot, j;
    int h, maxH;

    for (slot = 0; slot < 8; slot++) {
        if (mp5ChrModel[slot] < 0 || (mp5ChrVoiceVol[slot] == MSM_VOL_MAX && mp5ChrVoicePan[slot] == MSM_PAN_CENTER)) {
            continue;
        }
        maxH = mp5CharLastHandle[slot];
        for (j = 0; j < 8; j++) {
            h = CharFXPlay(slot, (s16)(-1 - j));
            if (h <= mp5CharLastHandle[slot]) {
                continue;
            }
            if (h > maxH) {
                maxH = h;
            }
            if (!Mp5SndDoneCheck(h)) {
                if (msmSeGetStatus(h) != MSM_SE_DONE) {
                    Mp5SndVolPanSet(h, mp5ChrVoiceVol[slot], mp5ChrVoicePan[slot]);
                }
                Mp5SndDoneSet(h);
            }
        }
        mp5CharLastHandle[slot] = maxH;
    }
}

/* ---- voices ----
 * MP5 plays character sounds with Mario's numbers: CHARVOICEID(k) = MSM_SE_VOICE_MARIO + k (the character's own
 * voice set), CHARSEID(k) = MSM_SE_MARIO + k (the character's effects). MP5's voice lines keep MP4's order
 * (MP4 CharFXPlay voice 0x120 + k = the same line), so voice k plays the player's MP4 voice 0x120 + k. Guests and
 * own-body characters answer with their own voice: MP4 swaps the slot's sound group, the numbers stay. */
/* the character's effects by their place in MP5's list (charman.c, same move and frame in both games): walk steps on four
   grounds, run steps, landing steps, 16 jump, 17 and 18 = moves 8 and 10, 19 = moves 22 and 23, 24 = 0x100. -1: MP4 has no
   such sound (20-23: ground pound and newer) */
static const s16 mp5EffectMp4[25] = {
    0x101, 0x102, 0x103, 0x104, 0x105, 0x106, 0x107, 0x108, 0x10D, 0x10E, 0x10F, 0x110, -1, -1, -1, -1,
    0x115, 0x118, 0x119, 0x11A, -1, -1, -1, -1, 0x100
};

static s32 Mp5CharSeMp4(s32 seId)
{
    if (seId >= MSM_SE_VOICE_MARIO && seId < MSM_SE_VOICE_MARIO + 16) {
        return 0x120 + (seId - MSM_SE_VOICE_MARIO);
    }
    if (seId >= MSM_SE_MARIO && seId < MSM_SE_MARIO + 25) {
        return mp5EffectMp4[seId - MSM_SE_MARIO];
    }
    return -1;
}

s32 Mp5CharFXPlayVolPan(s16 charNo, s16 seId, s16 vol, s16 pan)
{
    s32 id = Mp5CharSeMp4(seId);
    s16 slot = ENG(charNo);
    int handle;

    if (id < 0 || slot < 0 || slot >= 8) {
        return -1;
    }
    handle = CharFXPlay(slot, id);
    Mp5SndVolPanSet(handle, vol, pan);
    Mp5SndDoneSet(handle);
    return handle;
}

s32 Mp5CharFXPlay(s16 charNo, s16 seId)
{
    return Mp5CharFXPlayVolPan(charNo, seId, MSM_VOL_MAX, MSM_PAN_CENTER);
}

s32 Mp5CharFXPlayPan(s16 charNo, s16 seId, s16 pan)
{
    return Mp5CharFXPlayVolPan(charNo, seId, MSM_VOL_MAX, pan);
}

/* Translate direct HuAudFXPlay*(MSM_SE_VOICE_* + line) calls (e.g. m540 voice table
 * 445..685) into the active MP4/guest character's own voice via Mp5CharFXPlayVolPan.
 * Returns -2 if seId is not an MP5 character voice ID. */
s32 Mp5CharVoiceSePlay(s32 seId, s16 vol, s16 pan)
{
    static const s8 voiceCharTbl[13] = {
        MP5_CHARNO_DAISY,      /* 442 */
        MP5_CHARNO_KINOPIO,    /* 462 */
        MP5_CHARNO_LUIGI,      /* 482 */
        MP5_CHARNO_MARIO,      /* 502 */
        CHARNO_MINIKOOPAB,     /* 522 */
        CHARNO_MINIKOOPAG,     /* 542 */
        CHARNO_MINIKOOPAR,     /* 562 */
        MP5_CHARNO_MINIKOOPA,  /* 582 */
        MP5_CHARNO_PEACH,      /* 602 */
        MP5_CHARNO_TERESA,     /* 622 */
        MP5_CHARNO_WARIO,      /* 642 */
        MP5_CHARNO_WALUIGI,    /* 662 */
        MP5_CHARNO_YOSHI       /* 682 */
    };
    s32 idx;
    s32 line;
    s16 mp5Char;

    if (seId < MSM_SE_VOICE_DAISY || seId >= MSM_SE_VOICE_YOSHI + 20) {
        return -2;
    }
    idx = (seId - MSM_SE_VOICE_DAISY) / 20;
    line = (seId - MSM_SE_VOICE_DAISY) % 20;
    if (idx < 0 || idx >= 13 || line >= 16) {
        return -2;
    }
    mp5Char = voiceCharTbl[idx];
    if (mp5Char >= CHARNO_MINIKOOPAR && mp5ChrEngine[mp5Char] < 0 && mp5ChrEngine[MP5_CHARNO_MINIKOOPA] >= 0) {
        mp5Char = MP5_CHARNO_MINIKOOPA;
    }
    return Mp5CharFXPlayVolPan(mp5Char, (s16)CHARVOICEID(line), vol, pan);
}

/* MP5 CharLoseVoicePlay: every given character says voice line 10 */
void Mp5CharLoseVoicePlay(s16 charNo1, s16 charNo2, s16 charNo3, s16 charNo4)
{
    Mp5CharFXPlay(charNo1, CHARVOICEID(10));
    Mp5CharFXPlay(charNo2, CHARVOICEID(10));
    Mp5CharFXPlay(charNo3, CHARVOICEID(10));
    Mp5CharFXPlay(charNo4, CHARVOICEID(10));
}

/* MP5 winAnimLen / okAnimLen / holdUpAnimLen / loseAnimLen (MP5 charman.c), by MP5 number: frames into the win or
   lose move at which the voice comes */
static const u8 mp5WinAnimLen[MP5_CHARNO_MAX] = { 18, 0, 30, 106, 0, 0, 24, 24, 90, 60, 60, 60, 60 };
static const u8 mp5OkAnimLen[MP5_CHARNO_MAX] = { 0, 0, 24, 90, 30, 0, 18, 42, 96, 30, 30, 30, 30 };
static const u8 mp5HoldUpAnimLen[MP5_CHARNO_MAX] = { 0, 6, 0, 78, 0, 16, 50, 0, 54, 38, 38, 38, 38 };
static const u8 mp5LoseAnimLen[MP5_CHARNO_MAX] = { 18, 0, 36, 106, 0, 0, 24, 24, 90, 60, 60, 60, 60 };

s16 Mp5CharMotionTotalTimeGet(s16 charNo, int motNo)
{
    if (charNo < 0 || charNo >= MP5_CHARNO_MAX) {
        return 0;
    }
    switch (motNo) {
        case 6:  /* c000m1_306 win */
        case 59: /* c000m1_359 win 2 */
            return mp5WinAnimLen[charNo];
        case 58: /* c000m1_358 ok */
            return mp5OkAnimLen[charNo];
        case 80: /* c000m1_380 hold up */
            return mp5HoldUpAnimLen[charNo];
        case 61: /* c000m1_361 lose */
            return mp5LoseAnimLen[charNo];
        default:
            return 0;
    }
}

s16 Mp5CharMotionExtraTimeGet(s16 charNo, int motNo)
{
    return 0;
}

typedef struct {
    s16 charNo;
    s16 seId;
    s16 wait;
} MP5WINLOSEVOICE;

static void Mp5WinLoseVoiceProc(void)
{
    MP5WINLOSEVOICE *work = HuPrcCurrentGet()->user_data;

    if (work != NULL) {
        if (work->wait > 0) {
            HuPrcSleep(work->wait);
        }
        Mp5CharFXPlay(work->charNo, work->seId);
        HuMemDirectFree(work);
    }
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* MP5 CharWinLoseVoicePlay: the voice when the win/lose move gets to its line. MP4 does not know which MP5 move the
   motion id is, so the wait is the character's win length */
void Mp5CharWinLoseVoicePlay(s16 charNo, unsigned int motId, s16 seId)
{
    HUPROCESS *process = HuPrcChildCreate(Mp5WinLoseVoiceProc, 100, 0x2000, 0, omwatchproc);
    MP5WINLOSEVOICE *work;
    s16 slot;
    s16 own;

    if (process == NULL) {
        Mp5CharFXPlay(charNo, seId);
        return;
    }
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MP5WINLOSEVOICE), HU_MEMNUM_OVL);
    if (work == NULL) {
        HuPrcKill(process);
        Mp5CharFXPlay(charNo, seId);
        return;
    }
    work->charNo = charNo;
    work->seId = seId;
    slot = ENG(charNo);
    own = Mp5ChrOwn(slot);
    if (own >= 0 && own < MP5_CHARNO_MAX) {
        work->wait = mp5WinAnimLen[own];
    }
    else {
        work->wait = 18;
    }
    process->user_data = work;
}

/* ---- character effects (camera bit first, no character) ---- */

void Mp5CharEffectDustCreate(s16 cameraBit, float scale, HuVecF *pos)
{
    CharEffectSmokeCreate(cameraBit, pos);
}

void Mp5CharEffectCryCreate(s16 cameraBit, HuVecF *pos, HuVecF *offset, float scale)
{
    MpCryEffectCreate(cameraBit, pos, offset, scale);
}
