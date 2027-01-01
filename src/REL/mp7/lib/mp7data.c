/* MP7 port (SHARED): data numbers, character motions, sound redirection and the small engine
 * functions MP7 has and Mario Party 4 lacks. Every function here is a real exported function so
 * code translated straight from MP7's binaries can call it by name (list in SHARED.md). */
#define MP7_NO_REDIRECT
#include "mp7/mp7compat.h"
#include "mp7/mp7charmap.h"
#include "dolphin/dvd.h"
#include "game/esprite.h"
#include "mp7mot_tbl.h"

/* ---- data numbers ---- */

u32 Mp7DataNum(u32 dataNum)
{
    /* Shared MP7 archives repacked to data/mp7<name>.bin by make_m7.py (same file numbers).
     * Everything else (MP4 numbers, DATADIR_M7NN, ...) passes through unchanged. */
    switch (dataNum >> 16) {
        case MP7_DIR_MGCONST:
            return DATA_MAKE_NUM(DATADIR_MP7MGCONST, dataNum & 0xFFFF);
        case MP7_DIR_EFFECT:
            return DATA_MAKE_NUM(DATADIR_MP7EFFECT, dataNum & 0xFFFF);
    }
    return dataNum;
}

/* ---- data numbers read by translated MP7 code (v17z164) ---- */

/* MP7 directory of each ported game -> its repacked MP4 archive */
static const struct { u16 dir7; u32 dir4; } mp7GameDirTbl[] = {
    { 0x50, DATADIR_M701 },
    { 0x51, DATADIR_M702 },
    { 0x52, DATADIR_M703 },
    { 0x53, DATADIR_M704 },
    { 0x54, DATADIR_M705 },
    { 0x55, DATADIR_M706 },
    { 0x56, DATADIR_M707 },
    { 0x57, DATADIR_M708 },
    { 0x58, DATADIR_M709 },
    { 0x59, DATADIR_M710 },
    { 0x5A, DATADIR_M711 },
    { 0x5B, DATADIR_M712 },
    { 0x5C, DATADIR_M713 },
    { 0x5D, DATADIR_M714 },
    { 0x5E, DATADIR_M715 },
    { 0x5F, DATADIR_M716 },
    { 0x60, DATADIR_M717 },
    { 0x61, DATADIR_M719 },
    { 0x62, DATADIR_M720 },
    { 0x63, DATADIR_M721 },
    { 0x64, DATADIR_M722 },
    { 0x65, DATADIR_M723 },
    { 0x66, DATADIR_M724 },
    { 0x67, DATADIR_M725 },
    { 0x68, DATADIR_M726 },
    { 0x69, DATADIR_M727 },
    { 0x6A, DATADIR_M728 },
    { 0x6B, DATADIR_M729 },
    { 0x6C, DATADIR_M730 },
    { 0x6D, DATADIR_M731 },
    { 0x6E, DATADIR_M732 },
    { 0x6F, DATADIR_M733 },
    { 0x70, DATADIR_M734 },
    { 0x71, DATADIR_M735 },
    { 0x72, DATADIR_M736 },
    { 0x73, DATADIR_M737 },
    { 0x74, DATADIR_M738 },
    { 0x75, DATADIR_M739 },
    { 0x76, DATADIR_M740 },
    { 0x77, DATADIR_M741 },
    { 0x78, DATADIR_M742 },
    { 0x79, DATADIR_M743 },
    { 0x7A, DATADIR_M744 },
    { 0x7B, DATADIR_M745 },
    { 0x7C, DATADIR_M746 },
    { 0x7D, DATADIR_M747 },
    { 0x7E, DATADIR_M748 },
    { 0x7F, DATADIR_M749 },
    { 0x80, DATADIR_M750 },
    { 0x81, DATADIR_M751 },
    { 0x82, DATADIR_M752 },
    { 0x83, DATADIR_M753 },
    { 0x84, DATADIR_M754 },
    { 0x85, DATADIR_M755 },
    { 0x86, DATADIR_M756 },
    { 0x87, DATADIR_M757 },
    { 0x88, DATADIR_M758 },
    { 0x89, DATADIR_M759 },
    { 0x8A, DATADIR_M760 },
    { 0x8B, DATADIR_M761 },
    { 0x8D, DATADIR_M763 },
    { 0x8E, DATADIR_M764 },
    { 0x8F, DATADIR_M765 },
    { 0x90, DATADIR_M766 },
    { 0x91, DATADIR_M767 },
    { 0x92, DATADIR_M768 },
    { 0x93, DATADIR_M769 },
    { 0x94, DATADIR_M770 },
    { 0x95, DATADIR_M771 },
    { 0x96, DATADIR_M772 },
    { 0x97, DATADIR_M773 },
    { 0x98, DATADIR_M774 },
    { 0x99, DATADIR_M775 },
    { 0x9A, DATADIR_M776 },
    { 0x9B, DATADIR_M777 },
    { 0x9C, DATADIR_M778 },
    { 0x9D, DATADIR_M779 },
    { 0x9E, DATADIR_M780 },
    { 0x9F, DATADIR_M781 },
    { 0xA0, DATADIR_M782 },
    { 0xA1, DATADIR_M783 },
    { 0xA2, DATADIR_M784 },
    { 0xA4, DATADIR_M786 },
    { 0xA6, DATADIR_M788 },
    { 0xA7, DATADIR_M789 },
    { 0xA8, DATADIR_M790 },
    { 0xA9, DATADIR_M791 }
};

/* MP7 character archives: <name>.bin uses mario.bin's file numbers, <name>mot.bin mariomot.bin's.
 * mp4Char is the matching MP4 character, -1 when MP4 has none (Mario's motion is used). */
static const struct { u16 dir; u16 motDir; s16 mp4Char; } mp7CharDirTbl[] = {
    { 0xAA, 0xB0, 0 }, /* mario */
    { 0x49, 0x4F, 1 }, /* luigi */
    { 0xDB, 0xE1, 2 }, /* peach */
    { 0x107, 0x10D, 3 }, /* yoshi */
    { 0xFF, 0x105, 4 }, /* wario */
    { 0x25, 0x2A, 5 }, /* donkey */
    { 0x1E, 0x24, 6 }, /* daisy */
    { 0xF8, 0xFE, 7 }, /* waluigi */
    { 0x42, 0x48, -1 }, /* kinopio */
    { 0xE8, 0xEE, -1 }, /* teresa */
    { 0x3B, 0x41, -1 }, /* kinopiko */
    { 0x17, 0x1D, -1 }, /* catherine */
    { 0x34, 0x3A, -1 }, /* karon */
    { 0xC2, 0xDA, -1 }, /* minikoopa */
};

/* v17z223: the MP4 character a character folder stands for. MP7 code picks the folder by the
 * MP7 number it sees (mp7charmap.h), so it belongs to whoever has that number in this game:
 * a guest's own moves, Donkey Kong's for the number he was given. */
static s16 Mp7CharDirMp4(s32 i)
{
    static const s8 mp7No[14] = { 0, 1, 2, 3, 4, -1, 5, 6, 7, 8, 9, 10, 11, 12 };

    if (i < 0 || i >= 14) {
        return -1;
    }
    if (Mp7CharMapOn() && mp7No[i] >= 0) {
        return Mp7ChrToEngine(mp7No[i]);
    }
    return mp7CharDirTbl[i].mp4Char;
}

/* ---- character motions ---- */

/* v17z219: checked per character. A guest's own file (chrman.c alias) counts as present. Donkey Kong
 * has no MP7 moves (tools/mp7/make_mp7mot.py makes no mp7mot_donkey.bin): his MP4 idle stands in. */
static const char *mp7MotArcName[8] = {
    "data/mp7mot_mario.bin", "data/mp7mot_luigi.bin", "data/mp7mot_peach.bin", "data/mp7mot_yoshi.bin",
    "data/mp7mot_wario.bin", "data/mp7mot_donkey.bin", "data/mp7mot_daisy.bin", "data/mp7mot_waluigi.bin",
};
static s8 mp7MotArcState[8]; /* 0 unknown, 1 on the disc, 2 missing */

static BOOL Mp7MotArcPresent(s16 charNo)
{
    if (charNo < 0 || charNo >= 8) {
        return FALSE;
    }
    if (HuDataDirAliasCheck(DATADIR_MP7MOT0 + (charNo << 16))) {
        return TRUE;
    }
    /* v17z223: a guest without its own MP7 moves must not get the lender's (a hero skeleton's
     * moves on Bowser's model = T-pose and a vanishing Bowser, Royal Rumpus): MP4 idle instead */
    if (CharGuestGet(charNo) >= 0 && CharGuestGet(charNo) < CHAR_GUEST_MAX) {
        return FALSE;
    }
    if (mp7MotArcState[charNo] == 0) {
        mp7MotArcState[charNo] = (DVDConvertPathToEntrynum((char *)mp7MotArcName[charNo]) >= 0) ? 1 : 2;
    }
    return mp7MotArcState[charNo] == 1;
}

s32 Mp7MotDataNum(s16 charNo, u32 dataNum)
{
    u32 dir = dataNum >> 16;
    s32 file = dataNum & 0xFFFF;
    s32 mp4No;
    s32 i;

    /* other characters' archives use Mario's file numbers */
    for (i = 0; i < (s32)(sizeof(mp7CharDirTbl) / sizeof(mp7CharDirTbl[0])); i++) {
        if (dir == mp7CharDirTbl[i].dir) {
            dir = MP7_DIR_MARIO;
            break;
        }
        if (dir == mp7CharDirTbl[i].motDir) {
            dir = MP7_DIR_MARIOMOT;
            break;
        }
    }
    if (dir == MP7_DIR_MARIOMOT) {
        if (file >= (s32)(sizeof(mp7MotCommonTbl) / sizeof(mp7MotCommonTbl[0]))) {
            return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
        }
        file = mp7MotCommonTbl[file];
        dir = MP7_DIR_MARIO;
    }
    if (dir != MP7_DIR_MARIO) {
        return dataNum;
    }
    if (file >= (s32)(sizeof(mp7MotMp4Tbl) / sizeof(mp7MotMp4Tbl[0]))) {
        return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
    }
    mp4No = mp7MotMp4Tbl[file];
    if (mp4No >= 0) {
        /* MP4 has the same move: use the character's own MP4 motion (looks like MP4) */
        return DATA_MAKE_NUM(DATADIR_MARIOMOT, mp4No);
    }
    if (charNo >= 0 && charNo < 8 && Mp7MotArcPresent(charNo)) {
        /* MP7's move refitted to this MP4 character (tools/mp7/make_mp7mot.py), same file number */
        return DATA_MAKE_NUM(DATADIR_MP7MOT0, file) + (charNo << 16);
    }
    return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0); /* stand-in: idle */
}

/* v17z288: MP7 mario.bin file number of a character motion data number, -1 if it is not one */
static s32 Mp7MotMarioFile(u32 dataNum)
{
    u32 dir = dataNum >> 16;
    s32 file = dataNum & 0xFFFF;
    s32 i;

    for (i = 0; i < (s32)(sizeof(mp7CharDirTbl) / sizeof(mp7CharDirTbl[0])); i++) {
        if (dir == mp7CharDirTbl[i].dir) {
            dir = MP7_DIR_MARIO;
            break;
        }
        if (dir == mp7CharDirTbl[i].motDir) {
            dir = MP7_DIR_MARIOMOT;
            break;
        }
    }
    if (dir == MP7_DIR_MARIOMOT) {
        if (file >= (s32)(sizeof(mp7MotCommonTbl) / sizeof(mp7MotCommonTbl[0]))) {
            return -1;
        }
        return mp7MotCommonTbl[file];
    }
    return (dir == MP7_DIR_MARIO) ? file : -1;
}

extern void CharMotionMp7NoSet(s16 charNo, HU3DMOTID motId, s32 mp7No);

HU3DMOTID Mp7CharMotionCreate(s16 charNo, u32 dataNum)
{
    HU3DMOTID motId = CharMotionCreate(charNo, Mp7MotDataNum(charNo, dataNum));

    if (motId >= 0) {
        CharMotionMp7NoSet(charNo, motId, Mp7MotMarioFile(dataNum)); /* motion voices (chrman.c) */
    }
    return motId;
}

HU3DMODELID CharModelMotListCreate(s16 charNo, s16 model, unsigned int *motDataNum, HU3DMOTID *motId)
{
    HU3DMODELID mdlId;
    s32 i;

    mdlId = Mp7CharModelCreate(charNo, model);
    if (motDataNum != NULL && motId != NULL) {
        for (i = 0; motDataNum[i] != 0; i++) {
            motId[i] = Mp7CharMotionCreate(charNo, motDataNum[i]);
        }
    }
    return mdlId;
}

void CharModelLandDustCreate(s16 charNo, HuVecF *pos)
{
    HU3DMODELID mdlId = Mp7CharModelGet(charNo);

    if (mdlId >= 0 && mdlId < HU3D_MODEL_MAX && pos != NULL) {
        CharEffectSmokeCreate(Hu3DData[mdlId].cameraBit, pos);
    }
}

/* ---- players ---- */

s16 Mp7TeamGet(s32 player)
{
    if (player < 0 || player >= 4) {
        return 0;
    }
    return GWPlayerCfg[player].group;
}

void Mp7CoinWinAdd(s32 player, s32 coins)
{
    if (player < 0 || player >= 4) {
        return;
    }
    if (!_CheckFlag(FLAG_MG_PRACTICE)) {
        GWPlayerCoinWinAdd(player, coins);
    }
}

void Mp7CoinWinSet(s32 player, s32 coins)
{
    if (player < 0 || player >= 4) {
        return;
    }
    if (!_CheckFlag(FLAG_MG_PRACTICE)) {
        GWPlayerCoinWinSet(player, coins);
    }
}

float Mp7PadStkXf(s32 pad)
{
    return HuPadStkX[pad & 3] / 72.0f;
}

float Mp7PadStkYf(s32 pad)
{
    return HuPadStkY[pad & 3] / 72.0f;
}

/* MP7 frandom: one step of the Park-Miller generator from seed (0 = seed from the clock) */
u32 frandom(u32 seed)
{
    u32 hi, lo;

    if (seed == 0) {
        seed = (u32)OSGetTime() ^ 0xD826BC89;
    }
    hi = seed / 127773;
    lo = seed - hi * 127773;
    return hi * 2836 - lo * 16807;
}

/* ---- 3D ---- */

void Mp7CameraPosGet(s16 camBit, HuVecF *pos, HuVecF *up, HuVecF *target)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        if (camBit & (1 << i)) {
            break;
        }
    }
    if (i == 16) {
        i = 0;
    }
    if (pos) {
        *pos = Hu3DCamera[i].pos;
    }
    if (up) {
        *up = Hu3DCamera[i].up;
    }
    if (target) {
        *target = Hu3DCamera[i].target;
    }
}

void Mp7ModelPosGet(s16 mdlId, HuVecF *pos)
{
    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX || pos == NULL) {
        return;
    }
    *pos = Hu3DData[mdlId].pos;
}

void Mp7ModelRotGet(s16 mdlId, HuVecF *rot)
{
    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX || rot == NULL) {
        return;
    }
    *rot = Hu3DData[mdlId].rot;
}

/* MP7 keeps one shadow camera per screen (camera bit). v17z219: main.dol has per-camera
   shadows now (hsfman.c Hu3DShadowCam*), so split screens no longer show every player's shadow. */
void Hu3DShadowMultiCreate(float fov, float nearZ, float farZ, s32 camBit)
{
    Hu3DShadowCamCreate(fov, nearZ, farZ, camBit);
}

void Hu3DShadowMultiColSet(u8 r, u8 g, u8 b, s32 camBit)
{
}

void Hu3DShadowMultiPosSet(HuVecF *pos, HuVecF *up, HuVecF *target, s32 camBit)
{
    if (pos == NULL || up == NULL || target == NULL) {
        return;
    }
    Hu3DShadowCamPosSet(pos, up, target, camBit);
}

void Hu3DShadowMultiTPLvlSet(float tpLvl, s32 camBit)
{
    Hu3DShadowCamTPLvlSet(tpLvl, camBit);
}

/* ---- sound ---- */

static const MP7SNDMAP *mp7FxMap;
static const MP7SNDMAP *mp7BgmMap;

void Mp7SndMapSet(const MP7SNDMAP *fx, const MP7SNDMAP *bgm)
{
    mp7FxMap = fx;
    mp7BgmMap = bgm;
    Mp7GameStart();
}

static s32 Mp7SndMapFind(const MP7SNDMAP *map, s32 mp7Id)
{
    if (map == NULL) {
        return -1;
    }
    for (; map->mp7Id != -1; map++) {
        if (map->mp7Id == mp7Id) {
            return map->mp4Id;
        }
    }
    return -1;
}

/* MP7 sound effect -> MP4 sound id: the game's own map first, then the game's MP7 sound bank
 * (audio.c loads it when the overlay starts, from the block tools/mp7/mk_mp7snd.py appends to
 * mpgcsnd.msm). -1 = silent. */
static s32 Mp7FxId(s32 seId)
{
    s32 id = Mp7SndMapFind(mp7FxMap, seId);

    if (id < 0) {
        id = Mp7SndSeGet(seId);
    }
    return id;
}

int Mp7HuAudFXPlay(int seId)
{
    s32 id = Mp7FxId(seId);

    if (id < 0) {
        return -1;
    }
    return HuAudFXPlay(id);
}

int Mp7HuAudFXPlayVolPan(int seId, s16 vol, s16 pan)
{
    s32 id = Mp7FxId(seId);

    if (id < 0) {
        return -1;
    }
    return HuAudFXPlayVolPan(id, vol, pan);
}

/* MP7 HuAudSndGrpSet(MP7 group): audio.c already loaded the game's MP7 bank */
void Mp7HuAudSndGrpSet(s16 grpId)
{
}

/* MP7 music ids (sequence or stream) -> MP4: a map entry >= MP7SND_STREAM is an MP4 stream */
/* MP7's minigame music is in MP7's stream file as streams 51-73 (MP7 HuAudBGMPlay(id) plays
 * stream id). The rebuild line appends the ones the party minigames use to MP4's
 * mpgcstr.pdt after the board streams (make_pdt.py ... 12 13 14 15 then this list), so MP7
 * stream mp7MusStream[i] is MP4 stream 30 + i. A game's own bgm map entry wins. */
static const s16 mp7MusStream[] = { 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 64, 65, 72, 73, 68, 69, 66, 67, 70, 71 }; /* 68, 69: DK games (duel/battle thread); 66, 67: Bowser games, 70, 71: Bowser's Lovely Lift (Bowser games thread) */
#define MP7_MUS_STREAM_FIRST 30

s32 Mp7MusicStreamGet(s32 mp7Stream)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(mp7MusStream) / sizeof(mp7MusStream[0])); i++) {
        if (mp7MusStream[i] == mp7Stream) {
            return MP7_MUS_STREAM_FIRST + i;
        }
    }
    return -1;
}

static BOOL mp7MusicStreamF; /* what the last Mp7MusicPlay started */

static s32 Mp7MusicPlay(s32 mp7Id)
{
    s32 id = Mp7SndMapFind(mp7BgmMap, mp7Id);
    s32 stream, ret;

    if (id < 0) {
        /* no map entry: MP7's own music from the stream file, else an MP4 minigame tune */
        stream = Mp7MusicStreamGet(mp7Id >= MP7SND_STREAM ? mp7Id - MP7SND_STREAM : mp7Id);
        if (stream < 0) {
            return -1;
        }
        mp7MusicStreamF = TRUE;
        ret = HuAudSStreamPlay(stream);
        if (ret < 0) {
            mp7MusicStreamF = FALSE;
            ret = HuAudSeqPlay(0x48);
        }
        return ret;
    }
    if (id >= MP7SND_STREAM) {
        mp7MusicStreamF = TRUE;
        return HuAudSStreamPlay(id - MP7SND_STREAM);
    }
    mp7MusicStreamF = FALSE;
    return HuAudSeqPlay(id);
}

/* Fade out the music Mp7HuAudBGMPlay/SeqPlay/SStreamPlay started (stream or sequence) */
void Mp7HuAudBGMFadeOut(s32 handle, s32 speed)
{
    if (handle < 0) {
        return;
    }
    if (mp7MusicStreamF) {
        HuAudSStreamFadeOut(handle, speed);
    }
    else {
        HuAudSeqFadeOut(handle, speed);
    }
}

s32 Mp7HuAudBGMPlay(s32 musId)
{
    return Mp7MusicPlay(musId);
}

s32 Mp7HuAudSeqPlay(s16 musId)
{
    return Mp7MusicPlay(musId);
}

s32 Mp7HuAudSStreamPlay(s16 streamId)
{
    return Mp7MusicPlay(MP7SND_STREAM + streamId);
}

/* ---- character ids ----
 * MP7: 0 Mario, 1 Luigi, 2 Peach, 3 Yoshi, 4 Wario, 5 Daisy, 6 Waluigi, 7 Toad, 8 Boo,
 * 9 Toadette, 10 Birdo, 11 Dry Bones, 12 Koopa Kid (main.dol CharDataDirTbl).
 * MP4: 0 Mario, 1 Luigi, 2 Peach, 3 Yoshi, 4 Wario, 5 DK, 6 Daisy, 7 Waluigi; guests borrow a
 * number (CharGuestGet). DK and Bowser have no MP7 files: Mario's are used. */
s16 Mp7CharNo(s16 mp4CharNo)
{
    static const s8 guestTbl[CHAR_GUEST_MAX] = { 7, 9, 8, 10, 11, 12, 0 };
    static const s8 mp4Tbl[8] = { 0, 1, 2, 3, 4, 0, 5, 6 };
    s16 guest;

    if (mp4CharNo < 0 || mp4CharNo >= 8) {
        return 0;
    }
    guest = CharGuestGet(mp4CharNo);
    if (guest >= 0 && guest < CHAR_GUEST_MAX) {
        return guestTbl[guest];
    }
    return mp4Tbl[mp4CharNo];
}

/* MP7 id -> MP4 id of the base cast, -1 for MP7's own characters */
s16 Mp4CharNo(s16 mp7CharNo)
{
    static const s8 tbl[7] = { 0, 1, 2, 3, 4, 6, 7 };

    if (mp7CharNo < 0 || mp7CharNo >= 7) {
        return -1;
    }
    return tbl[mp7CharNo];
}

extern s32 Mp7CharVoiceMp4(s32 seId);
extern s16 Mp7CharVoicePanGet(s16 charNo);
extern s16 Mp7CharVoiceVolGet(s16 charNo);
extern s32 Mp7CharVoicePlayEx(s16 slot, s32 mp4SeId, s16 vol, s16 pan);

/* MP7 _CharFXPlay(charNo, voice, flag): a character voice. MP7 voice numbers differ from MP4's;
 * a game maps them in its fx table with MP7SND_CHAR | mp7voice -> MP4 voice, or passes MP7's
 * Mario voice id 507..530. */
s32 _CharFXPlay(s16 charNo, s32 seId, u8 flag)
{
    s32 id;

    if (flag & 1) {
        return -1;
    }
    id = Mp7SndMapFind(mp7FxMap, MP7SND_CHAR | seId);
    if (id < 0) {
        id = Mp7CharVoiceMp4(seId);
    }
    if (id < 0) {
        return -1;
    }
    return Mp7CharVoicePlayEx(charNo, id, Mp7CharVoiceVolGet(charNo), Mp7CharVoicePanGet(charNo));
}

s32 Mp7CharFxMapResolve(s32 seId)
{
    s32 id = Mp7CharVoiceMp4(seId);

    if (id < 0) {
        id = Mp7SndMapFind(mp7FxMap, MP7SND_CHAR | seId);
    }
    return id;
}

u32 Mp7GameDataNum(u32 dataNum)
{
    u32 dir = dataNum >> 16;
    u32 file = dataNum & 0xFFFF;
    s32 i;

    switch (dir) {
        case MP7_DIR_MGCONST:
        case MP7_DIR_EFFECT:
            return Mp7DataNum(dataNum);
        case MP7_DIR_INSTPIC:
            return DATA_MAKE_NUM(DATADIR_MP7INSTPIC, file);
    }
    for (i = 0; i < (s32)(sizeof(mp7GameDirTbl) / sizeof(mp7GameDirTbl[0])); i++) {
        if (mp7GameDirTbl[i].dir7 == dir) {
            return DATA_MAKE_NUM(mp7GameDirTbl[i].dir4, file);
        }
    }
    for (i = 0; i < (s32)(sizeof(mp7CharDirTbl) / sizeof(mp7CharDirTbl[0])); i++) {
        if (mp7CharDirTbl[i].motDir == dir) {
            return Mp7MotDataNum(Mp7CharDirMp4(i), MP7_MARIOMOT(file));
        }
        if (mp7CharDirTbl[i].dir == dir && file >= 5) { /* files 0-4 are the models */
            return Mp7MotDataNum(Mp7CharDirMp4(i), MP7_MARIO(file));
        }
    }
    /* MP4 has no copy: the number would load an unrelated MP4 file */
    OSReport("MP7 data %08x has no MP4 copy\n", dataNum);
    return dataNum;
}

/* espEntry with an MP7 data number (m760, m776) */
/* v17z220: MP4's esprite system keeps its sprite group and picture cache from the last overlay
   that called espInit (the Mini-Game mode / character select menus). MP4 games call espInit in
   their setup; MP7's games never do, so Stick and Spin got the menus' cached pictures (1P..COM
   tags, character select faces) and a sprite group that was already freed (freeze at the end).
   The library is linked into each game, so this flag starts at 0 on every load. */
static BOOL mp7EspReady;

s16 Mp7EspEntry(u32 dataNum, s16 prio, s16 bank)
{
    if (!mp7EspReady) {
        espInit();
        mp7EspReady = TRUE;
    }
    return espEntry(Mp7GameDataNum(dataNum), prio, bank);
}
