/* Mario Party 5 minigame port: MP5 data numbers and messages on MP4's disc.
 *
 * MP5 code names its files with MP5 data numbers (mp5/datadir5.h: dir << 16 | file). Every read from MP5 code
 * comes here (mp5recomp.h / mp5compat.h rename the calls) and gets the MP4 number of the same file:
 *   the game's own folder and every other MP5 minigame folder -> DATADIR_M5NN (data/m5NN.bin, MP5's archive repacked
 *     with the same file numbers, tools/mp5mg/make_m5data.py)
 *   MP5's shared minigame archives -> DATADIR_MP5INSTPIC / MGCONST / GAMEMES / EFFECT / MGSHARE / MES
 *   MP5 character folders -> MP4's character folders (models are the player's MP4 character, lib/mp5char.c)
 *   MP5's copies of MP4 minigame folders (m401 ...) -> MP4's own
 * Anything else is reported once and read as nothing (NULL), never as an unrelated MP4 file.
 *
 * Reads are file by file (HuDataReadNumHeapShortForce): MP5 archives are big and the DVD heap is 5.5 MB. */
#define MP5_NO_REDIRECT
#include "mp5/mp5compat.h"
#include "mp5/mp5mg_list.h"
#include "game/hsfformat.h"

#define MP5_DIR(dataNum) (((u32)(dataNum) >> 16) & 0xFFFF)

typedef struct mp5_esprite_s {
    s16 memberNo;
    s16 animNo;
} MP5_ESPRITE;

typedef struct mp5_espanim_s {
    u32 dataNum;
    u16 useCnt;
    ANIMDATA *anim;
} MP5_ESPANIM;

SHARED_SYM extern MP5_ESPRITE esprite[HUSPR_MAX];
SHARED_SYM extern MP5_ESPANIM espanim[HUSPR_MAX];

typedef struct {
    u16 mp5Dir;
    s32 mp4Dir;
} MP5DIRMAP;

static const MP5DIRMAP mp5DirMap[] = {
    { DATA_instpic >> 16, DATADIR_MP5INSTPIC },
    { DATA_mgconst >> 16, DATADIR_MP5MGCONST },
    { DATA_gamemes >> 16, DATADIR_MP5GAMEMES },
    { DATA_effect >> 16, DATADIR_MP5EFFECT },
    { DATA_mgshare >> 16, DATADIR_MP5MGSHARE },
    { DATA_m401 >> 16, DATADIR_M401 },
    { DATA_m416 >> 16, DATADIR_M416 },
    { DATA_m425 >> 16, DATADIR_M425 },
    { DATA_m433 >> 16, DATADIR_M433 },
    { DATA_m435 >> 16, DATADIR_M435 },
    { DATA_m438 >> 16, DATADIR_M438 },
    { DATA_m444 >> 16, DATADIR_M444 },
};

/* MP5 minigame folders, in MP5's dir order (m501 = 59 ... m580 = 134, no m556-m558 / m578 folders on the list) */
#define MP5MG(no, mp4Type, instPic, mp5Type, name) { DATA_m##no >> 16, DATADIR_M##no },
static const MP5DIRMAP mp5GameDirMap[] = { MP5MG_LIST };
#undef MP5MG

static u16 mp5BadDir[8];

static const s32 mp5MdlDirTbl[8] = {
    DATADIR_MARIOMDL1, DATADIR_LUIGIMDL1, DATADIR_PEACHMDL1, DATADIR_YOSHIMDL1,
    DATADIR_WARIOMDL1, DATADIR_DONKEYMDL1, DATADIR_DAISYMDL1, DATADIR_WALUIGIMDL1
};

static s16 Mp5ActiveSlotForCharNo(s16 charNo)
{
    s32 i;
    s16 slot;

    if (charNo < 0 || charNo >= MP5_CHARNO_NUM) {
        return -1;
    }
    for (i = 0; i < 4; i++) {
        slot = GWPlayerCfg[i].character;
        if (slot >= 0 && slot < 8 && Mp5ChrToGame(slot) == charNo) {
            return slot;
        }
    }
    return -1;
}

/* Scale an unloaded ANIMDATA (offsets, before HuSprAnimRead) so its quad renders at
 * targetSize x targetSize while sampling the full underlying bitmap (e.g. 64x64 -> 32x32/24x24). */
#ifdef TARGET_PC
#include "port/byteswap.h"
#endif

static void Mp5AnimScale(void *buf, s16 targetSize)
{
    s16 i, j, half, patNum, layerNum;
    u32 bankOff, patOff, layerOff;
    u8 *base = (u8 *)buf;

    if (buf == NULL || targetSize <= 0) {
        return;
    }
    patNum = (s16)PpcLoadBe16(base + 2);
    bankOff = PpcLoadBe32(base + 8);
    patOff = PpcLoadBe32(base + 12);
    if ((bankOff & 0xFFFF0000u) != 0 || patNum <= 0 || patNum > 32) {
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

/* Custom/N64 *mdl1.bin files have motionNum == 0 and all-zero HSFMATRIX buffers; when loaded
 * directly via Hu3DModelCreate without a motion (m511/m519), fill with identity so hsfdraw.c
 * renders their upright bind-pose vertices instead of collapsing to origin. */
static void Mp5HsfMatrixInit(void *buf)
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

/* Resolve guest / DK / N64-skin / Koopa-Kid-color overrides for MP5 HUD portraits
 * (mgconst + m508/m509/m540/m566/m576) and embedded static 3D character models (m511/m519).
 * Returns: 0 = no override, 1 = native MP5 redirect, 2 = DATADIR_BOARD icon (scaled), 3 = MP4 mdl1[2]. */
static s32 Mp5CharAssetResolve(u32 dataNum, u32 *outNum, s16 *outAnimSize)
{
    u32 dir = MP5_DIR(dataNum);
    u32 file = FILENUM(dataNum);
    u32 blockBase = 0;
    s32 mp4Dir = 0;
    s16 animSize = 0;
    BOOL hasDK = FALSE;
    BOOL isMdl = FALSE;
    s32 k;
    s16 charNo;
    s16 slot;
    s16 guest;
    s32 skin;
    s32 kkColor;

    if ((s32)dataNum < 0) {
        return 0;
    }
    if (dir == (DATA_mgconst >> 16)) {
        if (file <= 13) {
            blockBase = 0;
            animSize = 32;
            hasDK = TRUE;
            mp4Dir = DATADIR_MP5MGCONST;
        }
        else if (file >= 14 && file <= 27) {
            blockBase = 14;
            animSize = 32;
            hasDK = TRUE;
            mp4Dir = DATADIR_MP5MGCONST;
        }
        else if (file >= 32 && file <= 45) {
            blockBase = 32;
            animSize = 24;
            hasDK = TRUE;
            mp4Dir = DATADIR_MP5MGCONST;
        }
        else {
            return 0;
        }
    }
    else if (dir == (DATA_m508 >> 16) && file >= 33 && file <= 46) {
        blockBase = 33;
        animSize = 32;
        hasDK = TRUE;
        mp4Dir = DATADIR_M508;
    }
    else if (dir == (DATA_m509 >> 16) && file >= 10 && file <= 22) {
        blockBase = 10;
        animSize = 64;
        mp4Dir = DATADIR_M509;
    }
    else if (dir == (DATA_m535 >> 16) && file >= 37 && file <= 49) {
        blockBase = 37;
        animSize = 64;
        mp4Dir = DATADIR_M535;
    }
    else if (dir == (DATA_m540 >> 16) && file >= 122 && file <= 134) {
        blockBase = 122;
        animSize = 32;
        mp4Dir = DATADIR_M540;
    }
    else if (dir == (DATA_m566 >> 16) && file >= 15 && file <= 27) {
        blockBase = 15;
        animSize = 24;
        mp4Dir = DATADIR_M566;
    }
    else if (dir == (DATA_m576 >> 16) && file >= 17 && file <= 29) {
        blockBase = 17;
        animSize = 32;
        mp4Dir = DATADIR_M576;
    }
    else if (dir == (DATA_m511 >> 16) && file <= 12) {
        blockBase = 0;
        isMdl = TRUE;
        mp4Dir = DATADIR_M511;
    }
    else if (dir == (DATA_m519 >> 16) && file >= 93 && file <= 105) {
        blockBase = 93;
        isMdl = TRUE;
        mp4Dir = DATADIR_M519;
    }
    else {
        return 0;
    }

    k = (s32)(file - blockBase);
    if (hasDK) {
        if (k == 5) {
            return 0;
        }
        charNo = (s16)((k < 5) ? k : (k - 1));
    }
    else {
        charNo = (s16)k;
    }

    slot = Mp5ActiveSlotForCharNo(charNo);
    if (slot < 0) {
        return 0;
    }
    guest = CharGuestGet(slot);
    skin = CharSkinGet(slot);

    if (guest < 0 && skin == 0) {
        if (slot != 5) {
            return 0;
        }
        if (!isMdl && hasDK) {
            *outNum = DATA_MAKE_NUM(mp4Dir, blockBase + 5);
            return 1;
        }
    }
    else if (guest >= 0 && skin == 0) {
        if (guest == CHAR_GUEST_TOAD || guest == CHAR_GUEST_BOO) {
            return 0;
        }
        if (guest == CHAR_GUEST_KOOPAKID) {
            kkColor = KoopaKidColorPlayerGet();
            if (kkColor <= KOOPA_KID_COLOR_NORMAL || kkColor >= KOOPA_KID_COLOR_MAX) {
                return 0;
            }
            *outNum = DATA_MAKE_NUM(mp4Dir, blockBase + (hasDK ? 10 : 9) + (u32)kkColor);
            return 1;
        }
    }

    (void)CharGuestHeadDataNum(slot);
    if (isMdl) {
        *outNum = DATA_MAKE_NUM(mp5MdlDirTbl[slot & 7], 2);
        return 3;
    }
    *outNum = DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (u32)slot);
    *outAnimSize = animSize;
    return 2;
}

static s16 Mp5EspEntryBoard(u32 boardNum, s16 targetSize, s16 prio)
{
    s16 gid = espGrpIDGet();
    u32 cacheKey;
    MP5_ESPRITE *esp;
    MP5_ESPANIM *anim;
    MP5_ESPANIM *animFree;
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
        if (targetSize != 64) {
            Mp5AnimScale(data, targetSize);
        }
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

u32 Mp5DataNum(u32 dataNum)
{
    u32 dir = MP5_DIR(dataNum);
    u32 file = FILENUM(dataNum);
    u32 ovNum = 0;
    s16 ovSize = 0;
    s32 i;

    if ((s32)dataNum < 0) {
        return dataNum;
    }
    if (Mp5CharAssetResolve(dataNum, &ovNum, &ovSize) != 0) {
        return ovNum;
    }
    for (i = 0; i < (s32)(sizeof(mp5GameDirMap) / sizeof(mp5GameDirMap[0])); i++) {
        if (mp5GameDirMap[i].mp5Dir == dir) {
            return DATA_MAKE_NUM(mp5GameDirMap[i].mp4Dir, file);
        }
    }
    for (i = 0; i < (s32)(sizeof(mp5DirMap) / sizeof(mp5DirMap[0])); i++) {
        if (mp5DirMap[i].mp5Dir == dir) {
            return DATA_MAKE_NUM(mp5DirMap[i].mp4Dir, file);
        }
    }
    if (Mp5CharDirCheck(dataNum)) {
        return Mp5CharDataNum(dataNum); /* lib/mp5char.c */
    }
    for (i = 0; i < 8; i++) {
        if (mp5BadDir[i] == dir) {
            return (u32)-1;
        }
        if (mp5BadDir[i] == 0) {
            mp5BadDir[i] = dir;
            break;
        }
    }
    OSReport("mp5data: MP5 data %08X has no MP4 file (MP5 dir %d)\n", dataNum, dir);
    return (u32)-1;
}

void *Mp5DataSelHeapReadNum(s32 dataNum, s32 memNum, HeapID heap)
{
    u32 ovNum = 0;
    s16 ovSize = 0;
    s32 ovKind;
    s32 num;
    void *buf;

    ovKind = Mp5CharAssetResolve((u32)dataNum, &ovNum, &ovSize);
    if (ovKind == 2) {
        buf = HuDataSelHeapReadNum((s32)ovNum, memNum, heap);
        if (buf != NULL && ovSize != 64) {
            Mp5AnimScale(buf, ovSize);
        }
        return buf;
    }
    if (ovKind == 3) {
        buf = HuDataReadNumHeapShortForce((s32)ovNum, memNum, heap);
        if (buf != NULL) {
            Mp5HsfMatrixInit(buf);
        }
        return buf;
    }
    num = (ovKind == 1) ? (s32)ovNum : (s32)Mp5DataNum((u32)dataNum);
    if (num < 0) {
        return NULL;
    }
    {
        u32 mp4Dir = ((u32)num >> 16) & 0xFFFFu;
        if ((mp4Dir >= ((u32)DATADIR_M501 >> 16) && mp4Dir <= ((u32)DATADIR_MP5MES >> 16))
            || (mp4Dir >= ((u32)DATADIR_MP5MOT0 >> 16) && mp4Dir <= ((u32)DATADIR_MP5MOT7 >> 16))) {
            /* MP5 archives are registered as file-wise in data.c (DataMp7FileWise),
             * so HuDataSelHeapReadNum uses dataMp7Cache and avoids repeated DVD stutter. */
            return HuDataSelHeapReadNum(num, memNum, heap);
        }
    }
    return HuDataReadNumHeapShortForce(num, memNum, heap);
}

/* Swap the texture on a 3D character icon quad (e.g. m540 progress board models 135..144)
 * to the picked character's DATADIR_BOARD portrait for DK, guests, N64 skins, and colored Koopa Kid. */
void Mp5CharBoardIconApply(HU3DMODELID mdlId, s16 charNo)
{
    s16 slot;
    s16 guest;
    s32 skin;
    s32 kkColor;
    HSFDATA *hsf;
    char *bmpName;
    void *dataP;
    HU3DANIMID animId;

    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX) {
        return;
    }
    slot = Mp5ActiveSlotForCharNo(charNo);
    if (slot < 0) {
        return;
    }
    guest = CharGuestGet(slot);
    skin = CharSkinGet(slot);
    if (guest < 0 && skin == 0 && slot != 5) {
        return;
    }
    if (guest >= 0 && skin == 0) {
        if (guest == CHAR_GUEST_TOAD || guest == CHAR_GUEST_BOO) {
            return;
        }
        if (guest == CHAR_GUEST_KOOPAKID) {
            kkColor = KoopaKidColorPlayerGet();
            if (kkColor <= KOOPA_KID_COLOR_NORMAL || kkColor >= KOOPA_KID_COLOR_MAX) {
                return;
            }
        }
    }
    hsf = Hu3DData[mdlId].hsf;
    if (hsf == NULL || hsf->attributeNum <= 0 || hsf->attribute == NULL
        || hsf->attribute[0].bitmap == NULL || hsf->attribute[0].bitmap->name == NULL) {
        return;
    }
    bmpName = hsf->attribute[0].bitmap->name;
    (void)CharGuestHeadDataNum(slot);
    dataP = HuDataSelHeapReadNum((s32)DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (u32)slot), HU_MEMNUM_OVL, HEAP_MODEL);
    if (dataP == NULL) {
        return;
    }
    animId = Hu3DAnimCreate(dataP, mdlId, bmpName);
    if (animId != HU3D_ANIMID_NONE) {
        Hu3DAnimSpeedSet(animId, 0.0f);
    }
}

/* Variant for 3D character icon quads whose HSF uses a 2x2 expression sheet (UVs in [0..0.5]):
 * replaces the sheet with the character's single-frame DATADIR_BOARD portrait, scales the quad UVs
 * by 2x into [0..1], and returns TRUE when overridden so callers can skip 2x2 texture scrolling. */
BOOL Mp5CharBoardIconApplySheet(HU3DMODELID mdlId, s16 charNo)
{
    s16 slot;
    s16 guest;
    s32 skin;
    s32 kkColor;
    HSFDATA *hsf;
    char *bmpName;
    void *dataP;
    HU3DANIMID animId;
    s32 i, j;

    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX) {
        return FALSE;
    }
    slot = Mp5ActiveSlotForCharNo(charNo);
    if (slot < 0) {
        return FALSE;
    }
    guest = CharGuestGet(slot);
    skin = CharSkinGet(slot);
    if (guest < 0 && skin == 0 && slot != 5) {
        return FALSE;
    }
    if (guest >= 0 && skin == 0) {
        if (guest == CHAR_GUEST_TOAD || guest == CHAR_GUEST_BOO) {
            return FALSE;
        }
        if (guest == CHAR_GUEST_KOOPAKID) {
            kkColor = KoopaKidColorPlayerGet();
            if (kkColor <= KOOPA_KID_COLOR_NORMAL || kkColor >= KOOPA_KID_COLOR_MAX) {
                return FALSE;
            }
        }
    }
    hsf = Hu3DData[mdlId].hsf;
    if (hsf == NULL || hsf->attributeNum <= 0 || hsf->attribute == NULL
        || hsf->attribute[0].bitmap == NULL || hsf->attribute[0].bitmap->name == NULL) {
        return FALSE;
    }
    bmpName = hsf->attribute[0].bitmap->name;
    (void)CharGuestHeadDataNum(slot);
    dataP = HuDataSelHeapReadNum((s32)DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (u32)slot), HU_MEMNUM_OVL, HEAP_MODEL);
    if (dataP == NULL) {
        return FALSE;
    }
    animId = Hu3DAnimCreate(dataP, mdlId, bmpName);
    if (animId != HU3D_ANIMID_NONE) {
        Hu3DAnimSpeedSet(animId, 0.0f);
    }
    if (hsf->st != NULL) {
        for (i = 0; i < hsf->stNum; i++) {
            float *uv = (float *)hsf->st[i].data;
            s32 cnt = hsf->st[i].count;
            BOOL isHalf = TRUE;
            if (uv == NULL || cnt <= 0) {
                continue;
            }
            for (j = 0; j < cnt * 2; j++) {
                if (uv[j] > 0.55f) {
                    isHalf = FALSE;
                    break;
                }
            }
            if (isHalf) {
                for (j = 0; j < cnt * 2; j++) {
                    float v = uv[j] * 2.0f;
                    if (v < 0.0f) {
                        v = 0.0f;
                    } else if (v > 1.0f) {
                        v = 1.0f;
                    }
                    uv[j] = v;
                }
                DCStoreRange(uv, (u32)(cnt * 2 * (s32)sizeof(float)));
            }
        }
    }
    return TRUE;
}

void *Mp5DataReadNum(s32 dataNum, s32 memNum)
{
    return Mp5DataSelHeapReadNum(dataNum, memNum, HEAP_DATA);
}

void *Mp5DataReadNumHeapShortForce(s32 dataNum, s32 memNum, HeapID heap)
{
    return Mp5DataSelHeapReadNum(dataNum, memNum, heap);
}

/* nothing is kept open: every MP5 read is one file */
void Mp5DataDirClose(s32 dataNum)
{
}

s32 Mp5DataDirReadAsync(s32 dataNum)
{
    return -1; /* MP5 checks the handle only to wait for it: -1 = done */
}

s32 Mp5DataDirReadNumAsync(s32 dataNum, s32 num)
{
    return -1;
}

/* MP5 reads character moves from ARAM first; MP4's ARAM holds MP4 character folders only */
void *Mp5ARAMtoMRAMFileRead(unsigned int dataNum, u32 memNum, HeapID heap)
{
    return Mp5DataSelHeapReadNum(dataNum, memNum, heap);
}

s16 Mp5EspEntry(unsigned int dataNum, s16 prio, s16 bank)
{
    u32 ovNum = 0;
    s16 ovSize = 0;
    s32 ovKind;
    s32 num;

    ovKind = Mp5CharAssetResolve(dataNum, &ovNum, &ovSize);
    if (ovKind == 2) {
        return Mp5EspEntryBoard(ovNum, ovSize, prio);
    }
    num = (ovKind == 1) ? (s32)ovNum : (s32)Mp5DataNum(dataNum);
    if (num < 0) {
        return -1;
    }
    return espEntry(num, prio, bank);
}

/* ---- messages ----
 * MP5 message number = dir << 16 | number in messdata_eng.bin. data/mp5mes.bin file k = dir k as MP5 has it (u32 count,
 * u32 offsets from the dir's byte 4, per message a u32 window size word + the text), the four spaces MP5 starts each
 * line with already taken out by make_m5data.py. The codes are MP4's own (0x10 space, 0x0A line, 0xFF wait ...).
 * A dir stays loaded until the game ends (HU_MEMNUM_OVL), so a window may keep the text pointer. */
#define MP5_MESDIR_MAX 80
static u8 *mp5MesDir[MP5_MESDIR_MAX];
static char mp5MesEmpty[] = "";
extern const char *Mp5ChrCustomNameGet(s16 charNo);

char *Mp5MesPtrGet(u32 mess)
{
    u32 dir = mess >> 16;
    u32 no = mess & 0xFFFF;
    u8 *data;
    const char *customName;

    if ((mess & 0x80000000) != 0) {
        return PPC_MES_STR(mess); /* already text */
    }
    if (dir == 0 && no < MP5_CHARNO_MAX) {
        customName = Mp5ChrCustomNameGet((s16)no);
        if (customName != NULL) {
            return (char *)customName;
        }
    }
    if (dir >= MP5_MESDIR_MAX) {
        return mp5MesEmpty;
    }
    if (mp5MesDir[dir] == NULL) {
        mp5MesDir[dir] = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_MP5MES, dir), HU_MEMNUM_OVL, HEAP_DATA);
        if (mp5MesDir[dir] == NULL) {
            OSReport("mp5mes: no message dir %d (data/mp5mes.bin)\n", dir);
            return mp5MesEmpty;
        }
    }
    data = mp5MesDir[dir];
    if (no >= PpcLoadBe32(data)) {
        OSReport("mp5mes: no MP5 message %08X\n", mess);
        return mp5MesEmpty;
    }
    return (char *)(data + 4 + PpcLoadBe32(data + 4 + no * 4) + 4);
}

/* Mp5GameStart: the previous game's dirs went with its heap */
void Mp5MesReset(void)
{
    s32 i;

    for (i = 0; i < MP5_MESDIR_MAX; i++) {
        mp5MesDir[i] = NULL;
    }
}

static u32 Mp5MesArg(u32 mess)
{
    /* MP4 windows take text pointers too (window.c: mess & 0x80000000) */
    if (mess == (u32)-1 || mess == 0) {
        return mess;
    }
    return PPC_INTERN_MES_PTR(Mp5MesPtrGet(mess));
}

void Mp5WinMesSet(HUWINID winId, u32 mess)
{
    HuWinMesSet(winId, Mp5MesArg(mess));
}

void Mp5WinInsertMesSet(HUWINID winId, u32 mess, s16 insertNo)
{
    /* MESS_CHARANAME | 0 (mess == 0) is MP5 charNo 0 (Mario or borrowed guest/DK): resolve via Mp5MesPtrGet */
    if (mess == (u32)-1) {
        HuWinInsertMesSet(winId, mess, insertNo);
        return;
    }
    HuWinInsertMesSet(winId, PPC_INTERN_MES_PTR(Mp5MesPtrGet(mess)), insertNo);
}

void Mp5WinMesMaxSizeBetGet(HuVec2f *maxSize, u32 messStart, u32 messEnd)
{
    float size[2];
    u32 i;

    if (maxSize == NULL) {
        return;
    }
    if (messEnd < messStart) {
        maxSize->x = maxSize->y = 100;
        return;
    }
    maxSize->x = maxSize->y = 0;
    for (i = messStart; i <= messEnd; i++) {
        HuWinMesMaxSizeGet(1, size, Mp5MesArg(i));
        if (size[0] > maxSize->x) {
            maxSize->x = size[0];
        }
        if (size[1] > maxSize->y) {
            maxSize->y = size[1];
        }
    }
}

/* MP5 HuWinMesMaxSizeGet(count, maxSize, mess...): up to six messages (r5-r10 from translated code) */
void Mp5WinMesMaxSizeGet(s16 num, HuVec2f *maxSize, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5)
{
    u32 mess[6];
    float size[2];
    s32 i;

    if (maxSize == NULL) {
        return;
    }
    mess[0] = m0;
    mess[1] = m1;
    mess[2] = m2;
    mess[3] = m3;
    mess[4] = m4;
    mess[5] = m5;
    maxSize->x = maxSize->y = 0;
    for (i = 0; i < num && i < 6; i++) {
        HuWinMesMaxSizeGet(1, size, Mp5MesArg(mess[i]));
        if (size[0] > maxSize->x) {
            maxSize->x = size[0];
        }
        if (size[1] > maxSize->y) {
            maxSize->y = size[1];
        }
    }
}
