/* Mario Party 6 minigame port: MP6 data numbers and messages on MP4's disc.
 *
 * MP6 code names its files with MP6 data numbers (mp6/datadir6.h: dir << 16 | file). Every read from MP6 code
 * comes here (mp6recomp.h renames the calls) and gets the MP4 number of the same file:
 *   the game's own folder and every other MP6 minigame folder -> DATADIR_M6NN (data/m6NN.bin, MP6's archive repacked
 *     with the same file numbers, tools/mp6mg/make_m5data.py)
 *   MP6's shared minigame archives -> DATADIR_MP6INSTPIC / MGCONST / GAMEMES / EFFECT / MES (MP6 has no mgshare.bin)
 *   MP6 character folders -> MP4's character folders (models are the player's MP4 character, lib/mp6char.c)
 * Anything else is reported once and read as nothing (NULL), never as an unrelated MP4 file.
 *
 * Reads are file by file (HuDataReadNumHeapShortForce): MP6 archives are big and the DVD heap is 5.5 MB. */
#include "mp6/mp6compat.h"
#include "mp6/mp6mg_list.h"
#include "game/hsfformat.h"

#define MP6_DIR(dataNum) (((u32)(dataNum) >> 16) & 0xFFFF)

typedef struct mp6_esprite_s {
    s16 memberNo;
    s16 animNo;
} MP6_ESPRITE;

typedef struct mp6_espanim_s {
    u32 dataNum;
    u16 useCnt;
    ANIMDATA *anim;
} MP6_ESPANIM;

SHARED_SYM extern MP6_ESPRITE esprite[HUSPR_MAX];
SHARED_SYM extern MP6_ESPANIM espanim[HUSPR_MAX];

typedef struct {
    u16 mp6Dir;
    s32 mp4Dir;
} MP6DIRMAP;

static const MP6DIRMAP mp6DirMap[] = {
    { MP6DATA_instpic >> 16, DATADIR_MP6INSTPIC },
    { MP6DATA_mgconst >> 16, DATADIR_MP6MGCONST },
    { MP6DATA_gamemes >> 16, DATADIR_MP6GAMEMES },
    { MP6DATA_effect >> 16, DATADIR_MP6EFFECT },
};

/* MP6 minigame folders */
#define MP6MG(no, mp4Type, dayPic, nightPic, mp6Ovl, flags, name) { MP6DATA_m##no >> 16, DATADIR_M##no },
static const MP6DIRMAP mp6GameDirMap[] = { MP6MG_LIST };
#undef MP6MG

static u16 mp6BadDir[8];

static const s32 mp6MdlDirTbl[8] = {
    DATADIR_MARIOMDL1, DATADIR_LUIGIMDL1, DATADIR_PEACHMDL1, DATADIR_YOSHIMDL1,
    DATADIR_WARIOMDL1, DATADIR_DONKEYMDL1, DATADIR_DAISYMDL1, DATADIR_WALUIGIMDL1
};

static s16 Mp6ActiveSlotForCharNo(s16 charNo)
{
    s32 i;
    s16 slot;

    if (charNo < 0 || charNo >= MP6_CHARNO_NUM) {
        return -1;
    }
    for (i = 0; i < 4; i++) {
        slot = GWPlayerCfg[i].character;
        if (slot >= 0 && slot < 8 && Mp6ChrToGame(slot) == charNo) {
            return slot;
        }
    }
    return -1;
}

/* Normalize and scale an unloaded ANIMDATA (offsets, before HuSprAnimRead):
 * 1) Crop 3-frame vertical portrait sheets (board.bin[0x2E..0x35] / *art.bin[2]: 64x192, patNum=3)
 *    to frame 0 (64x64, patNum=1) so games that bind bmp0 via HuSprTexLoad (m639/m603/m655) do not
 *    stretch guest/N64/DK portraits 3x vertically.
 * 2) Scale its quad to targetSize x targetSize (e.g. 64x64 -> 32x32/24x24). */
static void Mp6AnimScale(void *buf, s16 targetSize)
{
    s16 i, j, half, bankNum, patNum, bmpNum, layerNum;
    u32 bankOff, patOff, bmpOff, layerOff;
    u8 *base = (u8 *)buf;

    if (buf == NULL || targetSize <= 0) {
        return;
    }
    bankNum = (s16)PpcLoadBe16(base + 0);
    patNum = (s16)PpcLoadBe16(base + 2);
    bmpNum = (s16)PpcLoadBe16(base + 4);
    bankOff = PpcLoadBe32(base + 8);
    patOff = PpcLoadBe32(base + 12);
    bmpOff = PpcLoadBe32(base + 16);
    if ((bankOff & 0xFFFF0000u) != 0 || patNum <= 0 || patNum > 32) {
        return;
    }
    if (bmpNum > 0 && patNum > 1 && (bmpOff & 0xFFFF0000u) == 0) {
        u8 *bmp = base + bmpOff;
        s16 sizeX = (s16)PpcLoadBe16(bmp + 4);
        s16 sizeY = (s16)PpcLoadBe16(bmp + 6);
        u32 dataSize = PpcLoadBe32(bmp + 8);
        if (sizeX > 0 && sizeY == sizeX * patNum) {
            PpcStoreBe32(bmp + 8, dataSize / (u32)patNum);
            PpcStoreBe16(bmp + 6, (u16)sizeX);
            sizeY = sizeX;
            patNum = 1;
            PpcStoreBe16(base + 2, 1);
            if (bankNum > 1) {
                PpcStoreBe16(base + 0, 1);
            }
            u8 *pat0 = base + patOff;
            layerNum = (s16)PpcLoadBe16(pat0 + 0);
            if (layerNum > 0 && layerNum <= 16) {
                layerOff = PpcLoadBe32(pat0 + 12);
                for (j = 0; j < layerNum; j++) {
                    u8 *layer = base + layerOff + (u32)j * (u32)sizeof(ANIMLAYER);
                    PpcStoreBe16(layer + 6, 0);
                    PpcStoreBe16(layer + 10, (u16)sizeY);
                }
            }
        }
    }
    if (targetSize == 64) {
        return;
    }
    half = (s16)(targetSize / 2);
    for (i = 0; i < patNum; i++) {
        u8 *pat = base + patOff + (u32)i * 16u;
        layerNum = (s16)PpcLoadBe16(pat + 0);
        PpcStoreBe16(pat + 2, (u16)half);
        PpcStoreBe16(pat + 4, (u16)half);
        PpcStoreBe16(pat + 6, (u16)targetSize);
        PpcStoreBe16(pat + 8, (u16)targetSize);
        if (layerNum <= 0 || layerNum > 16) {
            continue;
        }
        layerOff = PpcLoadBe32(pat + 12);
        for (j = 0; j < layerNum; j++) {
            u8 *layer = base + layerOff + (u32)j * (u32)sizeof(ANIMLAYER);
            PpcStoreBe16(layer + 16, 0);
            PpcStoreBe16(layer + 18, 0);
            PpcStoreBe16(layer + 20, (u16)targetSize);
            PpcStoreBe16(layer + 22, 0);
            PpcStoreBe16(layer + 24, (u16)targetSize);
            PpcStoreBe16(layer + 26, (u16)targetSize);
            PpcStoreBe16(layer + 28, 0);
            PpcStoreBe16(layer + 30, (u16)targetSize);
        }
    }
}

/* Note: MP5/MP6/MP7 HSF UV scale+trans ordering (u' = (u - trans) / scale) is now handled
 * globally in src/game/hsfdraw.c via omMp7OvlNow() for both static and animated attributes. */

/* Custom/N64 *mdl1.bin files have motionNum == 0 and all-zero HSFMATRIX buffers; when loaded
 * directly via Hu3DModelCreate without a motion (m610/m614/m653), fill with identity so hsfdraw.c
 * renders their upright bind-pose vertices instead of collapsing to origin. */
static void Mp6HsfMatrixInit(void *buf)
{
    HSFHEADER *hdr;
    u8 *mtxHdr;
    u8 *mtxData;
    s32 motCnt, mtxCnt, mtxOfs;
    u32 total, i, r, c;

    if (buf == NULL) {
        return;
    }
    hdr = (HSFHEADER *)buf;
    if (hdr->magic[0] != 'H' || hdr->magic[1] != 'S' || hdr->magic[2] != 'F' || hdr->magic[3] != 'V') {
        return;
    }
    motCnt = (s32)PpcLoadBe32(&hdr->motion.count);
    mtxCnt = (s32)PpcLoadBe32(&hdr->matrix.count);
    mtxOfs = (s32)PpcLoadBe32(&hdr->matrix.ofs);
    if (motCnt != 0 || mtxCnt <= 0 || mtxOfs <= 0) {
        return;
    }
    mtxHdr = (u8 *)buf + mtxOfs;
    mtxData = mtxHdr + 12; /* sizeof(HsfMatrix32b) == 12 on disk */
    total = PpcLoadBe32(mtxHdr + 0) + PpcLoadBe32(mtxHdr + 4);
    if (total > 2048) {
        return;
    }
    for (i = 0; i < total; i++) {
        u8 *m = mtxData + i * 48u;
        memset(m, 0, 48u);
        for (r = 0; r < 3; r++) {
            for (c = 0; c < 4; c++) {
                if (r == c) {
                    PpcStoreBeF32(m + (r * 4u + c) * 4u, 1.0f);
                }
            }
        }
    }
}

/* Resolve guest / DK / N64-skin / Koopa-Kid-color overrides for MP6 HUD portraits
 * (mgconst + m603/m639/m655) and embedded static 3D character models (m610/m614/m653).
 * Returns: 0 = no override, 1 = native redirect, 2 = DATADIR_BOARD icon (scaled), 3 = MP4 mdl1[2]. */
static s32 Mp6CharAssetResolve(u32 dataNum, u32 *outNum, s16 *outAnimSize)
{
    u32 dir = MP6_DIR(dataNum);
    u32 file = FILENUM(dataNum);
    u32 blockBase = 0;
    s32 mp4Dir = 0;
    s16 animSize = 0;
    BOOL isMgconst = FALSE;
    BOOL isMdl = FALSE;
    s16 charNo;
    s16 slot;
    s16 guest;
    s32 skin;
    s32 kkColor;

    if ((s32)dataNum < 0) {
        return 0;
    }
    if (dir == (MP6DATA_mgconst >> 16)) {
        if (file <= 13) {
            blockBase = 0;
            animSize = 32;
            isMgconst = TRUE;
            mp4Dir = DATADIR_MP6MGCONST;
        }
        else if (file >= 14 && file <= 27) {
            blockBase = 14;
            animSize = 32;
            isMgconst = TRUE;
            mp4Dir = DATADIR_MP6MGCONST;
        }
        else if (file >= 32 && file <= 45) {
            blockBase = 32;
            animSize = 24;
            isMgconst = TRUE;
            mp4Dir = DATADIR_MP6MGCONST;
        }
        else {
            return 0;
        }
    }
    else if (dir == (MP6DATA_m603 >> 16) && file >= 38 && file <= 51) {
        blockBase = 38;
        animSize = 64;
        mp4Dir = DATADIR_M603;
    }
    else if (dir == (MP6DATA_m639 >> 16) && file >= 19 && file <= 32) {
        blockBase = 19;
        animSize = 64;
        mp4Dir = DATADIR_M639;
    }
    else if (dir == (MP6DATA_m655 >> 16) && file >= 15 && file <= 28) {
        blockBase = 15;
        animSize = 64;
        mp4Dir = DATADIR_M655;
    }
    else if (dir == (MP6DATA_m610 >> 16) && file >= 31 && file <= 44) {
        blockBase = 31;
        isMdl = TRUE;
        mp4Dir = DATADIR_M610;
    }
    else if (dir == (MP6DATA_m614 >> 16) && file >= 37 && file <= 50) {
        blockBase = 37;
        isMdl = TRUE;
        mp4Dir = DATADIR_M614;
    }
    else if (dir == (MP6DATA_m653 >> 16) && file >= 18 && file <= 31) {
        blockBase = 18;
        isMdl = TRUE;
        mp4Dir = DATADIR_M653;
    }
    else {
        return 0;
    }

    charNo = (s16)(file - blockBase);
    slot = Mp6ActiveSlotForCharNo(charNo);
    if (slot < 0) {
        return 0;
    }
    guest = CharGuestGet(slot);
    skin = CharSkinGet(slot);

    if (guest < 0 && skin == 0) {
        if (slot != 5) {
            return 0;
        }
        if (!isMdl && isMgconst) {
            /* MP5's mgconst has native 32x32, 32x32-outline, and 24x24 DK icons at blockBase + 5 */
            *outNum = DATA_MAKE_NUM(DATADIR_MP5MGCONST, blockBase + 5);
            return 1;
        }
    }
    else if (guest >= 0 && skin == 0) {
        if (guest == CHAR_GUEST_TOAD || guest == CHAR_GUEST_BOO) {
            return 0;
        }
        if (guest == CHAR_GUEST_TOADETTE) {
            /* Vanilla mp6mgconst[24] (outline slot 10) is a duplicate Koopa Kid outline; use Toadette art */
            if (!(!isMdl && isMgconst && blockBase == 14)) {
                return 0;
            }
        }
        else if (guest == CHAR_GUEST_KOOPAKID) {
            kkColor = KoopaKidColorPlayerGet();
            if (kkColor <= KOOPA_KID_COLOR_NORMAL || kkColor >= KOOPA_KID_COLOR_MAX) {
                return 0;
            }
            *outNum = DATA_MAKE_NUM(mp4Dir, blockBase + 10 + (u32)kkColor);
            return 1;
        }
    }

    (void)CharGuestHeadDataNum(slot);
    if (isMdl) {
        *outNum = DATA_MAKE_NUM(mp6MdlDirTbl[slot & 7], 2);
        return 3;
    }
    *outNum = DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (u32)slot);
    *outAnimSize = animSize;
    return 2;
}

static s16 Mp6EspEntryBoard(u32 boardNum, s16 targetSize, s16 prio)
{
    s16 gid = espGrpIDGet();
    u32 cacheKey;
    MP6_ESPRITE *esp;
    MP6_ESPANIM *anim;
    MP6_ESPANIM *animFree;
    void *data;
    s16 sprNo;
    s16 i;
    s32 animIdx;

    if (gid == HUSPR_GRP_NONE) {
        return -1;
    }
    esp = esprite;
    for (i = 0; i < HUSPR_MAX; esp++, i++) {
        if (esp->animNo == -1) {
            break;
        }
    }
    if (i == HUSPR_MAX) {
        return -1;
    }
    cacheKey = 0x80000000u | (((u32)targetSize & 0x7FFFu) << 16) | (boardNum & 0xFFFFu);
    anim = espanim;
    animFree = NULL;
    for (animIdx = 0; animIdx < HUSPR_MAX; anim++, animIdx++) {
        if (anim->useCnt != 0) {
            if (anim->dataNum == cacheKey) {
                animFree = NULL;
                break;
            }
        }
        else if (animFree == NULL) {
            animFree = anim;
        }
    }
    if (animIdx == HUSPR_MAX) {
        if (animFree == NULL) {
            return -1;
        }
        data = HuDataSelHeapReadNum((s32)boardNum, HU_MEMNUM_OVL, HEAP_MODEL);
        if (data == NULL) {
            return -1;
        }
        Mp6AnimScale(data, targetSize);
        animFree->dataNum = cacheKey;
        animFree->anim = HuSprAnimRead(data);
        if (animFree->anim == NULL) {
            return -1;
        }
        anim = animFree;
    }
    sprNo = HuSprCreate(anim->anim, prio, 0);
    if (sprNo == -1) {
        if (animFree != NULL) {
            HuSprAnimKill(anim->anim);
            anim->anim = NULL;
        }
        return -1;
    }
    anim->useCnt++;
    esp->animNo = (s16)(anim - espanim);
    HuSprGrpMemberSet(gid, esp->memberNo, sprNo);
    if (targetSize < 64) {
        HuSprAttrSet(gid, esp->memberNo, HUSPR_ATTR_LINEAR);
    }
    return i;
}

u32 Mp6DataNum(u32 dataNum)
{
    u32 dir = MP6_DIR(dataNum);
    u32 file = FILENUM(dataNum);
    u32 ovNum = 0;
    s16 ovSize = 0;
    s32 i;

    if ((s32)dataNum < 0) {
        return dataNum;
    }
    if (Mp6CharAssetResolve(dataNum, &ovNum, &ovSize) != 0) {
        return ovNum;
    }
    for (i = 0; i < (s32)(sizeof(mp6GameDirMap) / sizeof(mp6GameDirMap[0])); i++) {
        if (mp6GameDirMap[i].mp6Dir == dir) {
            return DATA_MAKE_NUM(mp6GameDirMap[i].mp4Dir, file);
        }
    }
    for (i = 0; i < (s32)(sizeof(mp6DirMap) / sizeof(mp6DirMap[0])); i++) {
        if (mp6DirMap[i].mp6Dir == dir) {
            return DATA_MAKE_NUM(mp6DirMap[i].mp4Dir, file);
        }
    }
    if (Mp6CharDirCheck(dataNum)) {
        return Mp6CharDataNum(dataNum); /* lib/mp6char.c */
    }
    for (i = 0; i < 8; i++) {
        if (mp6BadDir[i] == dir) {
            return (u32)-1;
        }
        if (mp6BadDir[i] == 0) {
            mp6BadDir[i] = dir;
            break;
        }
    }
    OSReport("mp6data: MP6 data %08X has no MP4 file (MP6 dir %d)\n", dataNum, dir);
    return (u32)-1;
}

void *Mp6DataSelHeapReadNum(s32 dataNum, s32 memNum, HeapID heap)
{
    u32 ovNum = 0;
    s16 ovSize = 0;
    s32 ovKind;
    s32 num;
    void *buf;

    ovKind = Mp6CharAssetResolve((u32)dataNum, &ovNum, &ovSize);
    if (ovKind == 2) {
        buf = HuDataSelHeapReadNum((s32)ovNum, memNum, heap);
        if (buf != NULL) {
            Mp6AnimScale(buf, ovSize);
        }
        return buf;
    }
    if (ovKind == 3) {
        buf = HuDataReadNumHeapShortForce((s32)ovNum, memNum, heap);
        if (buf != NULL) {
            Mp6HsfMatrixInit(buf);
        }
        return buf;
    }
    num = (ovKind == 1) ? (s32)ovNum : (s32)Mp6DataNum((u32)dataNum);
    if (num < 0) {
        return NULL;
    }
    buf = HuDataReadNumHeapShortForce(num, memNum, heap);
    return buf;
}

void *Mp6DataReadNum(s32 dataNum, s32 memNum)
{
    return Mp6DataSelHeapReadNum(dataNum, memNum, HEAP_DATA);
}

void *Mp6DataReadNumHeapShortForce(s32 dataNum, s32 memNum, HeapID heap)
{
    return Mp6DataSelHeapReadNum(dataNum, memNum, heap);
}

/* nothing is kept open: every MP6 read is one file */
void Mp6DataDirClose(s32 dataNum)
{
}

s32 Mp6DataDirReadAsync(s32 dataNum)
{
    return -1; /* the games only wait on the handle: -1 = done */
}

s32 Mp6DataDirReadNumAsync(s32 dataNum, s32 num)
{
    return -1;
}

/* MP6 reads character moves from ARAM first; MP4's ARAM holds MP4 character folders only */
void *Mp6ARAMtoMRAMFileRead(unsigned int dataNum, u32 memNum, HeapID heap)
{
    return Mp6DataSelHeapReadNum(dataNum, memNum, heap);
}

s16 Mp6EspEntry(unsigned int dataNum, s16 prio, s16 bank)
{
    u32 ovNum = 0;
    s16 ovSize = 0;
    s32 ovKind;
    s32 num;

    ovKind = Mp6CharAssetResolve(dataNum, &ovNum, &ovSize);
    if (ovKind == 2) {
        return Mp6EspEntryBoard(ovNum, ovSize, prio);
    }
    num = (ovKind == 1) ? (s32)ovNum : (s32)Mp6DataNum(dataNum);
    if (num < 0) {
        return -1;
    }
    return espEntry(num, prio, bank);
}

/* ---- messages ----
 * MP6 message number = dir << 16 | number in messdata_eng.bin. data/mp6mes.bin file k = dir k as MP6 has it (u32 count,
 * u32 offsets from the dir's byte 4, per message a u32 window size word + the text), the four spaces MP6 starts each
 * line with already taken out by make_m5data.py. The codes are MP4's own (0x10 space, 0x0A line, 0xFF wait ...).
 * A dir stays loaded until the game ends (HU_MEMNUM_OVL), so a window may keep the text pointer. */
#define MP6_MESDIR_MAX 80
static u8 *mp6MesDir[MP6_MESDIR_MAX];
static char mp6MesEmpty[] = "";
extern const char *Mp6ChrCustomNameGet(s16 charNo);

char *Mp6MesPtrGet(u32 mess)
{
    u32 dir = mess >> 16;
    u32 no = mess & 0xFFFF;
    u8 *data;
    const char *customName;

    if ((mess & 0x80000000) != 0) {
        return PPC_MES_STR(mess); /* already text */
    }
    if (dir == 0 && no < MP6_CHARNO_MAX) {
        customName = Mp6ChrCustomNameGet((s16)no);
        if (customName != NULL) {
            return (char *)customName;
        }
    }
    if (dir >= MP6_MESDIR_MAX) {
        return mp6MesEmpty;
    }
    if (mp6MesDir[dir] == NULL) {
        mp6MesDir[dir] = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_MP6MES, dir), HU_MEMNUM_OVL, HEAP_DATA);
        if (mp6MesDir[dir] == NULL) {
            OSReport("mp6mes: no message dir %d (data/mp6mes.bin)\n", dir);
            return mp6MesEmpty;
        }
    }
    data = mp6MesDir[dir];
    if (no >= PpcLoadBe32(data)) {
        OSReport("mp6mes: no MP6 message %08X\n", mess);
        return mp6MesEmpty;
    }
    return (char *)(data + 4 + PpcLoadBe32(data + 4 + no * 4) + 4);
}

/* Mp6GameStart: the previous game's dirs went with its heap */
void Mp6MesReset(void)
{
    s32 i;

    for (i = 0; i < MP6_MESDIR_MAX; i++) {
        mp6MesDir[i] = NULL;
    }
}

static u32 Mp6MesArg(u32 mess)
{
    /* MP4 windows take text pointers too (window.c: mess & 0x80000000) */
    if (mess == (u32)-1 || mess == 0) {
        return mess;
    }
    return PPC_INTERN_MES_PTR(Mp6MesPtrGet(mess));
}

void Mp6WinMesSet(HUWINID winId, u32 mess)
{
    HuWinMesSet(winId, Mp6MesArg(mess));
}

void Mp6WinInsertMesSet(HUWINID winId, u32 mess, s16 insertNo)
{
    /* MESS_CHARANAME | 0 (mess == 0) is MP6 charNo 0 (Mario or borrowed guest/DK): resolve via Mp6MesPtrGet */
    if (mess == (u32)-1) {
        HuWinInsertMesSet(winId, mess, insertNo);
        return;
    }
    HuWinInsertMesSet(winId, PPC_INTERN_MES_PTR(Mp6MesPtrGet(mess)), insertNo);
}

void Mp6WinMesMaxSizeBetGet(HuVec2f *maxSize, u32 messStart, u32 messEnd)
{
    float size[2];
    u32 i;

    if (maxSize == NULL) {
        return;
    }
    HuWinInit(0);
    if (messEnd < messStart) {
        maxSize->x = maxSize->y = 100;
        return;
    }
    maxSize->x = maxSize->y = 0;
    for (i = messStart; i <= messEnd; i++) {
        HuWinMesMaxSizeGet(1, size, Mp6MesArg(i));
        if (size[0] > maxSize->x) {
            maxSize->x = size[0];
        }
        if (size[1] > maxSize->y) {
            maxSize->y = size[1];
        }
    }
}

/* MP6 HuWinMesMaxSizeGet(count, maxSize, mess...): up to six messages (r5-r10 from translated code) */
void Mp6WinMesMaxSizeGet(s16 num, HuVec2f *maxSize, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5)
{
    u32 mess[6];
    float size[2];
    s32 i;

    if (maxSize == NULL) {
        return;
    }
    HuWinInit(0);
    mess[0] = m0;
    mess[1] = m1;
    mess[2] = m2;
    mess[3] = m3;
    mess[4] = m4;
    mess[5] = m5;
    maxSize->x = maxSize->y = 0;
    for (i = 0; i < num && i < 6; i++) {
        HuWinMesMaxSizeGet(1, size, Mp6MesArg(mess[i]));
        if (size[0] > maxSize->x) {
            maxSize->x = size[0];
        }
        if (size[1] > maxSize->y) {
            maxSize->y = size[1];
        }
    }
}
