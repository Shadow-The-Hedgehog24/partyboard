#include "game/data.h"
#include "game/armem.h"
#include "game/process.h"
#include "dolphin/dvd.h"
static void
DataBoardWholeLog(s32 dataNum); /* v17z413 */

#ifdef BYTESWAPPING
#include "port/byteswap.h"
#endif

#define STAT_ID_ARAM 0x10000

#define PTR_OFFSET(ptr, offset) (void*)(((u8*)(ptr) + (u32)(offset)))
#define DATA_EFF_SIZE(size) (((size) + 1) & ~0x1)

void**
HuDataReadMultiSub(s32* dataNum, BOOL use_num, s32 num);

#define DATA_MAX_READSTAT 128

#define DATADIR(name, path) { path, -1 },

static FileListEntry DataDirStat[] = {
#include "datadir_table.h"
    { NULL, -1 }
};

#undef DATADIR

u32 DirDataSize;
static u32 DataDirMax;
static s32 shortAccessSleep;
static ATTRIBUTE_ALIGN(32) HUDATASTAT
#if TARGET_PC
  ReadDataStat[DATA_MAX_READSTAT + 1]; // to avoid bug
#else
  ReadDataStat[DATA_MAX_READSTAT];
#endif

void
HuDataInit(void)
{
    s32 i = 0;
    FileListEntry* dir_stat = DataDirStat;
    HUDATASTAT* read_stat;
    while (dir_stat->name) {
        if ((dir_stat->entryNum = DVDConvertPathToEntrynum(dir_stat->name)) == -1) {
            /* v17z121: the guests' art archives are optional (no file = the borrowed character's art) */
            if (i < (DATADIR_GUESTART0 >> 16)) {
                OSReport("data.c: Data File Error(%s)\n", dir_stat->name);
                OSPanic("data.c", 65, "\n");
            }
        }
        i++;
        dir_stat++;
    }
    DataDirMax = i;
    for (i = 0, read_stat = ReadDataStat; i < DATA_MAX_READSTAT; i++, read_stat++) {
        read_stat->dirId = -1;
        read_stat->used = FALSE;
        read_stat->status = 0;
    }
}

static s32
HuDataReadStatusGet(void)
{
    s32 i;
    for (i = 0; i < DATA_MAX_READSTAT; i++) {
        if (ReadDataStat[i].dirId == -1) {
            break;
        }
    }
    if (i >= DATA_MAX_READSTAT) {
        i = -1;
    }
    return i;
}

s32
HuDataReadChk(s32 dirNum)
{
    s32 i;
    dirNum >>= 16;
    for (i = 0; i < DATA_MAX_READSTAT; i++) {
        if (ReadDataStat[i].dirId == dirNum && ReadDataStat[i].status != 1) {
            break;
        }
    }
    if (i >= DATA_MAX_READSTAT) {
        i = HU_DATA_STAT_NONE;
    }
    return i;
}

HUDATASTAT*
HuDataGetStatus(void* dirP)
{
    s32 i;
    for (i = 0; i < DATA_MAX_READSTAT; i++) {
        if (ReadDataStat[i].dirP == dirP) {
            break;
        }
    }
    if (i >= DATA_MAX_READSTAT) {
        return NULL;
    }
    return &ReadDataStat[i];
}

void*
HuDataGetDirPtr(s32 dirNum)
{
    s32 status = HuDataReadChk(dirNum);
    if (status < 0) {
        return NULL;
    }
    return ReadDataStat[status].dirP;
}

HUDATASTAT*
HuDataDirRead(s32 dataNum)
{
    HUDATASTAT* readStat;
    s32 statId;
    s32 dirId;
    dirId = dataNum >> 16;
    if (DataDirMax <= dirId) {
        OSReport("data.c: Data Number Error(%d)\n", dataNum);
        return NULL;
    }

    if ((statId = HuDataReadChk(dataNum)) < 0) {
        AMEM_PTR dirAMemP;
        if (dirAMemP = HuARDirCheck(dataNum)) {
            DataBoardWholeLog(dataNum); /* v17z413 */
            HuAR_ARAMtoMRAM(dirAMemP);
            while (HuARDMACheck())
                ;
            statId = HuDataReadChk(dataNum);
            if (statId < 0) {
                return NULL;
            }
            readStat = &ReadDataStat[statId];
        }
        else {
            if ((statId = HuDataReadStatusGet()) == -1) {
                OSReport("data.c: Data Work Max Error\n");
                return NULL;
            }
            readStat = &ReadDataStat[statId];
            readStat->dirP = HuDvdDataFastRead(DataDirStat[dirId].entryNum);
            if (readStat->dirP) {
                readStat->dirId = dirId;
            }
        }
    }
    else {
        readStat = &ReadDataStat[statId];
    }
    return readStat;
}

static HUDATASTAT*
HuDataDirReadNum(s32 dataNum, s32 num)
{
    HUDATASTAT* readStat;
    s32 statId;
    s32 dirId;
    dirId = dataNum >> 16;
    if (DataDirMax <= dirId) {
        OSReport("data.c: Data Number Error(%d)\n", dataNum);
        return NULL;
    }

    if ((statId = HuDataReadChk(dataNum)) < 0) {
        u32 dir_aram;
        if ((dir_aram = HuARDirCheck(dataNum))) {
#ifdef DEBUG_DATA_LOG
            OSReport("ARAM data num %x\n", dataNum);
#endif
            DataBoardWholeLog(dataNum); /* v17z413 */
            HuAR_ARAMtoMRAMNum(dir_aram, num);
            while (HuARDMACheck())
                ;
            statId = HuDataReadChk(dataNum);
            if (statId < 0) {
                return NULL;
            }
            readStat = &ReadDataStat[statId];
            readStat->used = TRUE;
            readStat->num = num;
        }
        else {
#ifdef DEBUG_DATA_LOG
            OSReport("data num %x\n", dataNum);
#endif
            if ((statId = HuDataReadStatusGet()) == -1) {
                OSReport("data.c: Data Work Max Error\n");
                return NULL;
            }
            readStat = &ReadDataStat[statId];
            readStat->dirP = HuDvdDataFastReadNum(DataDirStat[dirId].entryNum, num);
            if (readStat->dirP) {
                readStat->dirId = dirId;
                readStat->used = TRUE;
                readStat->num = num;
            }
        }
    }
    else {
        readStat = &ReadDataStat[statId];
    }
    return readStat;
}

HUDATASTAT*
HuDataDirSet(void* dirP, s32 dataNum)
{
    HUDATASTAT* readStat = HuDataGetStatus(dirP);
    s32 statId;
    if (readStat != NULL && (statId = HuDataReadChk(readStat->dirId << 16)) >= 0) {
        HuDataDirClose(dataNum);
    }
    if ((statId = HuDataReadStatusGet()) == -1) {
        OSReport("data.c: Data Work Max Error\n");
        return NULL;
    }
    else {
        readStat = &ReadDataStat[statId];
        readStat->dirP = dirP;
        readStat->dirId = dataNum >> 16;
        return readStat;
    }
}

void
HuDataDirReadAsyncCallBack(s32 result, DVDFileInfo* fileInfo)
{
    HUDATASTAT* readStat;
    s32 i;
    for (i = 0; i < DATA_MAX_READSTAT; i++) {
        if (ReadDataStat[i].status == 1 && ReadDataStat[i].dvdFile.startAddr == fileInfo->startAddr) {
            break;
        }
    }
    if (i >= DATA_MAX_READSTAT) {
        OSPanic("data.c", 358, "dvd.c AsyncCallBack Error");
    }
    readStat = &ReadDataStat[i];
    readStat->status = 0;
    DVDClose(&readStat->dvdFile);
}

static BOOL
DataMp7FileWise(s32 dataNum);

s32
HuDataDirReadAsync(s32 dataNum)
{
    HUDATASTAT* readstat;
    s32 statId;
    s32 dirId;
    if (DataMp7FileWise(dataNum)) { /* v17z192: read file by file when used */
        return -1;
    }
    dirId = dataNum >> 16;
    if (DataDirMax <= dirId) {
        OSReport("data.c: Data Number Error(%d)\n", dataNum);
        return -1;
    }
    if ((statId = HuDataReadChk(dataNum)) < 0) {
        u32 dir_aram;
        if (dir_aram = HuARDirCheck(dataNum)) {
#ifdef DEBUG_DATA_LOG
            OSReport("ARAM data num %x\n", dataNum);
#endif
            DataBoardWholeLog(dataNum); /* v17z413 */
            HuAR_ARAMtoMRAM(dir_aram);
            statId = 0x10000;
        }
        else {
            statId = HuDataReadStatusGet();
            if (statId == -1) {
                OSReport("data.c: Data Work Max Error\n");
                return -1;
            }
            readstat = &ReadDataStat[statId];
            readstat->status = 1;
            readstat->dirId = dirId;
            readstat->dirP = HuDvdDataFastReadAsync(DataDirStat[dirId].entryNum, readstat);
        }
    }
    else {
        statId = -1;
    }
    return statId;
}

s32
HuDataDirReadNumAsync(s32 dataNum, s32 num)
{
    HUDATASTAT* readStat;
    s32 statId;
    s32 dirId;
    if (DataMp7FileWise(dataNum)) { /* v17z192: read file by file when used */
        return -1;
    }
    dirId = dataNum >> 16;
    if (DataDirMax <= dirId) {
        OSReport("data.c: Data Number Error(%d)\n", dataNum);
        return -1;
    }
    if ((statId = HuDataReadChk(dataNum)) < 0) {
        if ((statId = HuDataReadStatusGet()) == -1) {
            OSReport("data.c: Data Work Max Error\n");
            return -1;
        }
        ReadDataStat[statId].status = TRUE;
        ReadDataStat[statId].dirId = dirId;
        readStat = &ReadDataStat[statId];
        readStat->used = TRUE;
        readStat->num = num;
        readStat->dirP = HuDvdDataFastReadAsync(DataDirStat[dirId].entryNum, readStat);
    }
    else {
        statId = -1;
    }
    return statId;
}

BOOL
HuDataGetAsyncStat(s32 statId)
{
    if (statId == STAT_ID_ARAM) {
        return HuARDMACheck() == 0;
    }
    else if (statId < 0 || statId >= DATA_MAX_READSTAT) {
        return TRUE;
    }
    else {
        return ReadDataStat[statId].status == 0;
    }
}

/* v17z121: art that the game keeps as one file per original character (turn emblem = board file
 * 67 + character, and so on) is served from the guest's own archive while a guest borrows that
 * character number. chrman.c fills this list from each art archive's file 0. */
#define DATA_REDIRECT_MAX 512 /* v17z210: minigame moves per guest */
#define DATA_REDIRECT_BUCKETS 256
static s32 dataRedirectFrom[DATA_REDIRECT_MAX];
static s32 dataRedirectTo[DATA_REDIRECT_MAX];
static s16 dataRedirectHead[DATA_REDIRECT_BUCKETS];
static s16 dataRedirectNext[DATA_REDIRECT_MAX];
static s32 dataRedirectNum;

static u32
DataRedirectHash(s32 key)
{
    u32 u = (u32)key;
    return (u ^ (u >> 8) ^ (u >> 16)) & (DATA_REDIRECT_BUCKETS - 1);
}

void
HuDataRedirectClear(void)
{
    dataRedirectNum = 0;
}

void
HuDataRedirectSet(s32 from, s32 to)
{
    s32 toDir = to >> 16;
    if (dataRedirectNum < DATA_REDIRECT_MAX && toDir >= 0 && toDir < (s32)DataDirMax && DataDirStat[toDir].entryNum != -1) {
        u32 h;
        s32 idx;
        if (dataRedirectNum == 0) {
            s32 i;
            for (i = 0; i < DATA_REDIRECT_BUCKETS; i++) {
                dataRedirectHead[i] = -1;
            }
        }
        idx = dataRedirectNum++;
        dataRedirectFrom[idx] = from;
        dataRedirectTo[idx] = to;
        dataRedirectNext[idx] = -1;
        h = DataRedirectHash(from);
        if (dataRedirectHead[h] == -1) {
            dataRedirectHead[h] = (s16)idx;
        }
        else {
            s32 tail = dataRedirectHead[h];
            while (dataRedirectNext[tail] != -1) {
                tail = dataRedirectNext[tail];
            }
            dataRedirectNext[tail] = (s16)idx;
        }
    }
}

/* v17z425: does a redirect answer this data number? (the N64 bodies' Bowser Suit body is a number with
 * no file of its own, so the board asks before it uses it) */
BOOL
HuDataRedirectHas(s32 dataNum)
{
    if (dataRedirectNum != 0) {
        s32 idx = dataRedirectHead[DataRedirectHash(dataNum)];
        while (idx != -1) {
            if (dataRedirectFrom[idx] == dataNum) {
                return TRUE;
            }
            idx = dataRedirectNext[idx];
        }
    }
    return FALSE;
}

static s32
DataRedirect(s32 dataNum)
{
    extern s32 CharN64HostNum(s32 dataNum);
    if (dataRedirectNum != 0) {
        s32 idx = dataRedirectHead[DataRedirectHash(dataNum)];
        while (idx != -1) {
            if (dataRedirectFrom[idx] == dataNum) {
                return dataRedirectTo[idx];
            }
            idx = dataRedirectNext[idx];
        }
    }
    if (dataNum == DATA_MAKE_NUM(DATADIR_BKOOPA, 7)) {
        return CharN64HostNum(dataNum);
    }
    return dataNum;
}

/* v17z192: MP7 archives (m7NN, mp7instpic, mp7mgconst, mp7effect) are up to 3.4 MB. Loaded whole
 * into the DVD heap they leave no room for four character archives (Snow Ride OSPanic). Unless the
 * archive is already in memory, read only the one file asked for. */
static BOOL
DataMp7FileWise(s32 dataNum)
{
    s32 dir = (dataNum >> 16) & 0xFFFF;
    if (dir == (DATADIR_W10 >> 16) && HuDataDirAliasCheck(dataNum)) {
        /* v17z243: data/orb.bin (MP7 orbs, ~3.3 MB) is served through DATADIR_W10. Read whole it would take
           most of the DVD heap; read it file by file like the MP7 archives. */
        const char* n = DataDirStat[dir].name;
        const char* o = "data/orb.bin";
        while (*n && *n == *o) {
            n++;
            o++;
        }
        if (*n != *o) {
            return FALSE;
        }
    }
    else if (dir == (DATADIR_W01 >> 16) && HuDataDirAliasCheck(dataNum)) {
        /* Mario Party 3 boards (board/mp3board.c): data/w3N.bin holds a 2 MB picture, read file by file.
           v17z289: the Mario Party 6 boards (data/w81.bin - w86.bin, 2-3 MB with day and night) too.
           v17z436: the Mario Party 1 & 2 boards (data/w41.bin - w48.bin, w51.bin - w56.bin, up to 4.4 MB with HD
           board textures, ceremony images, title cards, and hosts) MUST also be read file by file - loading a
           whole w4N/w5N archive into the DVD heap overflows it (data num 750063, 0x434180 OOM). */
        const char* n = DataDirStat[dir].name;
        if (n[0] != 'd' || n[1] != 'a' || n[2] != 't' || n[3] != 'a' || n[4] != '/' || n[5] != 'w' || (n[6] != '3' && n[6] != '4' && n[6] != '5' && n[6] != '6' && n[6] != '7' && n[6] != '8' && n[6] != '9')) {
            return FALSE;
        }
    }
    else if (dir == (DATADIR_MP5CAP >> 16)) {
        /* MP5 capsules (board/item5.c): data/mp5cap.bin holds MP5's capsule.bin and capsule characters (~MBs) */
    }
    else if (dir == (DATADIR_MP5RT >> 16)) {
        /* MP5 boards runtime archive (26 MB), read file by file */
    }
    else if (dir == (DATADIR_MP6RT >> 16)) {
        /* v17z305: data/mp6rt.bin, the Mario Party 6 board runtime's files (board.bin, character moves), file by file */
    }
    else if (dir == (DATADIR_MP3DUEL >> 16)) {
        /* MP3 Duel boards archive (5.4 MB), read file by file */
    }
    else if (dir == (DATADIR_MP3INSTPIC >> 16) || dir == (DATADIR_MP1INSTPIC >> 16) || dir == (DATADIR_MP2INSTPIC >> 16) || dir == (DATADIR_MP5INSTPIC >> 16) || dir == (DATADIR_MP6INSTPIC >> 16)) {
        /* Minigame instruction pictures (1-3.8 MB each): read one picture at a time */
    }
    else if ((dir >= (DATADIR_MP3MOT0 >> 16) && dir <= (DATADIR_MP3MOT7 >> 16)) || (dir >= (DATADIR_MP1MOT0 >> 16) && dir <= (DATADIR_MP1MOT7 >> 16)) || (dir >= (DATADIR_MP2MOT0 >> 16) && dir <= (DATADIR_MP2MOT7 >> 16)) || (dir >= (DATADIR_MP5MOT0 >> 16) && dir <= (DATADIR_MP5MOT7 >> 16)) || (dir >= (DATADIR_MP6MOT0 >> 16) && dir <= (DATADIR_MP6MOT7 >> 16))) {
        /* Character motion archives (0.5-4.9 MB each): 4 players loaded whole would overflow the 5.5 MB DVD heap */
    }
    else if (dir >= (DATADIR_M501 >> 16) && dir <= (DATADIR_MP5MES >> 16)) {
        /* MP5 minigame archives and shared MP5 minigame data: read file by file */
    }
    else if (dir >= (DATADIR_M601 >> 16) && dir <= (DATADIR_MP6MES >> 16)) {
        /* MP6 minigame archives and shared MP6 minigame data: read file by file */
    }
    else if (dir < (DATADIR_M701 >> 16) || dir > (DATADIR_MP7EFFECT >> 16)) {
        return FALSE;
    }
    /* v17z219: the MP7 motion archives too. tools/mp7/make_mp7mot.py now really makes them (1-2 MB per
       character): four players' archives held whole would empty the DVD heap. Guest stand-ins (alias)
       read the same way, through DataDirStat's entry number. */
    if (HuDataReadChk(dataNum) != -1 || HuARDirCheck(dataNum)) {
        return FALSE;
    }
    return TRUE;
}

/* v17z216 (Kyle: OSPanic "dvd.c: Memory Allocation Error (Length 100344)" loading Windmillville and Neon Heights with four
 * guests): a redirected read used to load the guest's whole art archive into the DVD heap and keep it there. Since
 * guests-test25 each archive is about 1 MB (toadetteart.bin 0x100344), and four of them on top of the board's own archive
 * overflow the 5.5 MB DVD heap. A redirected read whose archive is not open now reads only that one file from the disc,
 * staged in the DVD heap and freed at once. NULL = not redirected, archive already open, or no room: the normal read. */
static void*
DataShortRead(s32 dataNum, s32 num, HeapID heap, HeapID tmpHeap);
static void*
DataMp7Read(s32 dataNum, s32 num, HeapID heap);

/* v17z413 (Kyle 12-19 memory cleanup, v411 log): board.bin (1.5 MB) sits in ARAM for the whole party (mentDll), and
   the first board read copied all of it into the disc heap until the board ended (call 80131888 = 1578 KB on every
   board; Castaway had 0.45 MB left). Read just the one file from ARAM instead. Whole reads that are still asked for
   (a folder read, async reads) are logged as "data: board.bin copied whole". */
static void*
DataBoardAramRead(s32 dataNum, s32 num, HeapID heap)
{
    if (((dataNum >> 16) & 0xFFFF) != (DATADIR_BOARD >> 16) || HuDataReadChk(dataNum) >= 0 || !HuARDirCheck(dataNum)) {
        return NULL;
    }
    return HuAR_ARAMtoMRAMFileRead(dataNum, num, heap);
}

static void
DataBoardWholeLog(s32 dataNum)
{
    if (((dataNum >> 16) & 0xFFFF) == (DATADIR_BOARD >> 16)) {
        OSReport("data: board.bin copied whole for 0x%08x\n", dataNum);
    }
}

static void*
DataRedirectRead(s32 orgNum, s32 dataNum, s32 num, HeapID heap)
{
    s32 dir;
    if (dataNum == orgNum || HuDataReadChk(dataNum) >= 0) {
        return NULL;
    }
    dir = (dataNum >> 16) & 0xFFFF;
    if ((dir >= (DATADIR_GUESTART0 >> 16) && dir <= (DATADIR_GUESTART6 >> 16)) || DataMp7FileWise(dataNum)) {
        return DataMp7Read(dataNum, num, heap);
    }
    return DataShortRead(dataNum, num, heap, HEAP_DVD);
}

static void
GetFileInfo(HUDATASTAT* readStat, s32 fileNum)
{
    u32* temp_ptr = (u32*)PTR_OFFSET(readStat->dirP, (fileNum * 4)) + 1;
#ifdef BYTESWAPPING
    u32 ofs = *temp_ptr;
    byteswap_u32(&ofs);
    temp_ptr = &ofs;
#endif
    readStat->fileDataP = PTR_OFFSET(readStat->dirP, *temp_ptr);
    temp_ptr = readStat->fileDataP;
    readStat->rawLen = *temp_ptr++;
    readStat->decodeType = *temp_ptr++;
    readStat->fileDataP = temp_ptr;
#ifdef BYTESWAPPING
    byteswap_u32(&readStat->rawLen);
    byteswap_u32(&readStat->decodeType);
#endif
}

void*
HuDataRead(s32 dataNum)
{
    HUDATASTAT* readStat;
    s32 statId;
    void* buf;
    s32 orgNum = dataNum;
    dataNum = DataRedirect(dataNum);                                  /* v17z121 */
    if ((buf = DataRedirectRead(orgNum, dataNum, -256, HEAP_HEAP))) { /* v17z216 */
        return buf;
    }
    if ((buf = DataBoardAramRead(dataNum, -256, HEAP_HEAP))) { /* v17z413 */
        return buf;
    }
    if (!HuDataDirRead(dataNum)) {
        (void)dataNum;
        return NULL;
    }
    if ((statId = HuDataReadChk(dataNum)) == -1) {
        return NULL;
    }
    readStat = &ReadDataStat[statId];
    GetFileInfo(readStat, dataNum & 0xFFFF);
    buf = HuMemDirectMalloc(0, DATA_EFF_SIZE(readStat->rawLen));
    if (buf) {
        HuDecodeData(readStat->fileDataP, buf, readStat->rawLen, readStat->decodeType);
    }
    return buf;
}

void*
HuDataReadNum(s32 dataNum, s32 num)
{
    HUDATASTAT* readStat;
    s32 statId;
    void* buf;
    s32 orgNum = dataNum;
    dataNum = DataRedirect(dataNum);                                 /* v17z121 */
    if ((buf = DataRedirectRead(orgNum, dataNum, num, HEAP_HEAP))) { /* v17z216 */
        return buf;
    }
    if (DataMp7FileWise(dataNum) && (buf = DataMp7Read(dataNum, num, HEAP_HEAP)) != NULL) {
        return buf; /* falls back to the whole archive if the read buffer did not fit */
    }
    if ((buf = DataBoardAramRead(dataNum, num, HEAP_HEAP))) { /* v17z413 */
        return buf;
    }
    if (!HuDataDirReadNum(dataNum, num)) {
        return NULL;
    }
    if ((statId = HuDataReadChk(dataNum)) == -1) {
        return NULL;
    }
    readStat = &ReadDataStat[statId];
    GetFileInfo(readStat, dataNum & 0xFFFF);
#ifdef TARGET_PC
    // TODO PC why is the allocation invalid if we use HEAP_SYSTEM?
    buf = HuMemDirectMallocNum(HEAP_DATA, DATA_EFF_SIZE(readStat->rawLen), num);
#else
    buf = HuMemDirectMallocNum(HEAP_SYSTEM, DATA_EFF_SIZE(readStat->rawLen), num);
#endif
    if (buf) {
        HuDecodeData(readStat->fileDataP, buf, readStat->rawLen, readStat->decodeType);
    }
    return buf;
}

void*
HuDataSelHeapRead(s32 dataNum, HeapID heap)
{
    HUDATASTAT* readStat;
    s32 statId;
    void* buf;
    s32 orgNum = dataNum;
    dataNum = DataRedirect(dataNum);                             /* v17z121 */
    if ((buf = DataRedirectRead(orgNum, dataNum, -256, heap))) { /* v17z216 */
        return buf;
    }
    if ((buf = DataBoardAramRead(dataNum, -256, heap))) { /* v17z413 */
        return buf;
    }
    if (!HuDataDirRead(dataNum)) {
        return NULL;
    }
    if ((statId = HuDataReadChk(dataNum)) == -1) {
        return NULL;
    }
    readStat = &ReadDataStat[statId];
    GetFileInfo(readStat, dataNum & 0xFFFF);
    switch (heap) {
        case HEAP_SOUND:
            buf = HuMemDirectMalloc(HEAP_SOUND, DATA_EFF_SIZE(readStat->rawLen));
            break;

        case HEAP_MODEL:
            buf = HuMemDirectMalloc(HEAP_MODEL, DATA_EFF_SIZE(readStat->rawLen));
            break;

        case HEAP_DVD:
            buf = HuMemDirectMalloc(HEAP_DVD, DATA_EFF_SIZE(readStat->rawLen));
            break;

        default:
            buf = HuMemDirectMalloc(HEAP_HEAP, DATA_EFF_SIZE(readStat->rawLen));
            break;
    }
    if (buf) {
        HuDecodeData(readStat->fileDataP, buf, readStat->rawLen, readStat->decodeType);
    }
    return buf;
}

void*
HuDataSelHeapReadNum(s32 dataNum, s32 num, HeapID heap)
{
    HUDATASTAT* readStat;
    s32 statId;
    void* buf;
    s32 orgNum = dataNum;
    dataNum = DataRedirect(dataNum);                            /* v17z121 */
    if ((buf = DataRedirectRead(orgNum, dataNum, num, heap))) { /* v17z216 */
        return buf;
    }
    if (DataMp7FileWise(dataNum) && (buf = DataMp7Read(dataNum, num, heap)) != NULL) {
        return buf; /* falls back to the whole archive if the read buffer did not fit */
    }
    if ((buf = DataBoardAramRead(dataNum, num, heap))) { /* v17z413 */
        return buf;
    }
    if (!HuDataDirReadNum(dataNum, num)) {
        return NULL;
    }
    if ((statId = HuDataReadChk(dataNum)) == -1) {
        return NULL;
    }
    readStat = &ReadDataStat[statId];
    GetFileInfo(readStat, dataNum & 0xFFFF);
    switch (heap) {
        case HEAP_SOUND:
            buf = HuMemDirectMalloc(HEAP_SOUND, DATA_EFF_SIZE(readStat->rawLen));
            break;

        case HEAP_MODEL:
            buf = HuMemDirectMallocNum(HEAP_MODEL, DATA_EFF_SIZE(readStat->rawLen), num);
            break;

        case HEAP_DVD:
            buf = HuMemDirectMallocNum(HEAP_DVD, DATA_EFF_SIZE(readStat->rawLen), num);
            break;

        default:
            buf = HuMemDirectMallocNum(HEAP_HEAP, DATA_EFF_SIZE(readStat->rawLen), num);
            break;
    }
    if (buf) {
        HuDecodeData(readStat->fileDataP, buf, readStat->rawLen, readStat->decodeType);
    }
    return buf;
}

void**
HuDataReadMulti(s32* dataNum)
{
    return HuDataReadMultiSub(dataNum, FALSE, 0);
}

void**
HuDataReadMultiSub(s32* dataNum, BOOL use_num, s32 num)
{
    s32* dirIds;
    char** pathTbl;
    void** dirP;
    void** outList;
    s32 i, count, numFiles;
    u32 dirId;
    for (i = 0, count = 0; dataNum[i] != HU_DATANUM_NONE; i++) {
        dirId = dataNum[i] >> 16;
        if (DataDirMax <= dirId) {
            OSReport("data.c: Data Number Error(%d)\n", dataNum[i]);
            return NULL;
        }
        if (HuDataReadChk(dataNum[i]) < 0) {
            count++;
        }
    }
    numFiles = i;
    dirIds = HuMemDirectMalloc(HEAP_HEAP, (count + 1) * sizeof(s32));
    for (i = 0; i < count + 1; i++) {
        dirIds[i] = HU_DATANUM_NONE;
    }
    pathTbl = HuMemDirectMalloc(HEAP_HEAP, (count + 1) * sizeof(char*));
    for (i = 0, count = 0; dataNum[i] != HU_DATANUM_NONE; i++) {
        dirId = dataNum[i] >> 16;
        if (HuDataReadChk(dataNum[i]) < 0) {
            s32 j;
            for (j = 0; dirIds[j] != HU_DATANUM_NONE; j++) {
                if (dirIds[j] == dirId) {
                    break;
                }
            }
            if (dirIds[j] == HU_DATANUM_NONE) {
                dirIds[j] = dirId;
                pathTbl[count++] = DataDirStat[dirId].name;
            }
        }
    }
    dirP = HuDvdDataReadMulti(pathTbl);
    for (i = 0; dirIds[i] != HU_DATANUM_NONE; i++) {
        s32 status;
        if ((status = HuDataReadStatusGet()) == HU_DATA_STAT_NONE) {
            OSReport("data.c: Data Work Max Error\n");
            (void)count; // HACK to match HuDataReadMultiSub
            HuMemDirectFree(dirIds);
            HuMemDirectFree(pathTbl);
            return NULL;
        }
        else {
            ReadDataStat[status].dirP = dirP[i];
            ReadDataStat[status].dirId = dirIds[i];
        }
    }
    HuMemDirectFree(dirIds);
    HuMemDirectFree(pathTbl);
    HuMemDirectFree(dirP);
    if (use_num) {
        outList = HuMemDirectMallocNum(HEAP_HEAP, (numFiles + 1) * sizeof(void*), num);
    }
    else {
        outList = HuMemDirectMalloc(HEAP_HEAP, (numFiles + 1) * sizeof(void*));
    }
    for (i = 0; dataNum[i] != HU_DATANUM_NONE; i++) {
        if (use_num) {
            outList[i] = HuDataReadNum(dataNum[i], num);
        }
        else {
            outList[i] = HuDataRead(dataNum[i]);
        }
    }
    outList[i] = NULL;
    return outList;
}

s32
HuDataGetSize(s32 dataNum)
{
    HUDATASTAT* readStat;
    s32 statId;
    dataNum = DataRedirect(dataNum); /* v17z121 */
    if ((statId = HuDataReadChk(dataNum)) == HU_DATA_STAT_NONE) {
        return -1;
    }
    readStat = &ReadDataStat[statId];
    GetFileInfo(readStat, dataNum & 0xFFFF);
    return DATA_EFF_SIZE(readStat->rawLen);
}

void
HuDataClose(void* ptr)
{
    if (ptr) {
        HuMemDirectFree(ptr);
    }
}

void
HuDataCloseMulti(void** ptrs)
{
    s32 i;
    if (!ptrs) {
        return;
    }
    for (i = 0; ptrs[i]; i++) {
        void* ptr = ptrs[i];
        if (ptr) {
            HuMemDirectFree(ptr);
        }
    }
    if (ptrs) {
        HuMemDirectFree(ptrs);
    }
}

void
HuDataDirClose(s32 dataNum)
{
    HUDATASTAT* readStat;
    s32 i;
    s32 dirId = dataNum >> 16;
    for (i = 0; i < DATA_MAX_READSTAT; i++) {
        if (ReadDataStat[i].dirId == dirId) {
            break;
        }
    }
    if (i >= DATA_MAX_READSTAT) {
        return;
    }
    readStat = &ReadDataStat[i];
    if (readStat->status == 1) {
        OSPanic("data.c", 812, "data.c: Async Close Error\n");
    }
    readStat->dirId = HU_DATANUM_NONE;
    HuDvdDataClose(readStat->dirP);
    readStat->dirP = NULL;
    readStat->used = FALSE;
    readStat->status = 0;
}

/* Ported Mario Party 7 content (Grand Canal, Camp Ukiki): serves a data directory from another
   archive on the disc. While it is set, every read of that directory comes from the stand-in file,
   so ported content can reuse an existing slot (a board, a minigame) without a new directory entry.
   path NULL puts the directory's own file back. Up to DATA_ALIAS_MAX directories can be redirected
   at the same time (a ported board and a ported minigame). Returns FALSE and changes nothing when
   the file is not on the disc, the table is full or the directory is being read at this moment. */
/* v17z107: 4 slots for ported boards and minigames plus 3 per guest character, up to 4 guests in a game */
/* v17z210: one more per guest (its Mario Party 7 moves) */
/* N64 port: 4 guests can alias mdl0/mdl1/mot + mp7mot + mp1/2/3mot + guestart simultaneously */
#define DATA_ALIAS_MAX 64
static s32 dirAliasId[DATA_ALIAS_MAX] = {
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1
};
static char* dirAliasName[DATA_ALIAS_MAX];

BOOL
HuDataDirAliasSet(s32 dataNum, char* path)
{
    s32 dirId = dataNum >> 16;
    s32 entryNum;
    s32 slot;
    s32 i;
    char* name;

    if (dirId < 0 || dirId >= (s32)DataDirMax) {
        return FALSE;
    }
    for (slot = 0; slot < DATA_ALIAS_MAX; slot++) {
        if (dirAliasId[slot] == dirId) {
            break;
        }
    }
    if (path == NULL) {
        if (slot >= DATA_ALIAS_MAX) {
            return TRUE;
        }
        name = dirAliasName[slot];
    }
    else {
        if (slot >= DATA_ALIAS_MAX) {
            for (slot = 0; slot < DATA_ALIAS_MAX; slot++) {
                if (dirAliasId[slot] == -1) {
                    break;
                }
            }
            if (slot >= DATA_ALIAS_MAX) {
                return FALSE;
            }
        }
        name = path;
    }
    entryNum = DVDConvertPathToEntrynum(name);
    if (path != NULL && entryNum == -1) {
        return FALSE;
    }
    if (entryNum != DataDirStat[dirId].entryNum) {
        for (i = 0; i < DATA_MAX_READSTAT; i++) {
            if (ReadDataStat[i].dirId == dirId) {
                if (ReadDataStat[i].status == 1) {
                    return FALSE;
                }
                HuDataDirClose(dataNum);
                break;
            }
        }
    }
    if (path == NULL) {
        dirAliasId[slot] = -1;
    }
    else if (dirAliasId[slot] == -1) {
        dirAliasId[slot] = dirId;
        dirAliasName[slot] = DataDirStat[dirId].name;
    }
    DataDirStat[dirId].name = name;
    DataDirStat[dirId].entryNum = entryNum;
    return TRUE;
}

/* TRUE while the directory is served from a stand-in file */
BOOL
HuDataDirAliasCheck(s32 dataNum)
{
    s32 dirId = dataNum >> 16;
    s32 slot;

    for (slot = 0; slot < DATA_ALIAS_MAX; slot++) {
        if (dirAliasId[slot] == dirId) {
            return TRUE;
        }
    }
    return FALSE;
}

void
HuDataDirCloseNum(s32 num)
{
    s32 i;
    for (i = 0; i < DATA_MAX_READSTAT; i++) {
        if (ReadDataStat[i].used == TRUE && ReadDataStat[i].num == num) {
            HuDataDirClose(ReadDataStat[i].dirId << 16);
        }
    }
}

static s32
HuDataDVDdirDirectOpen(s32 dataNum, DVDFileInfo* fileInfo)
{
    s32 dir = dataNum >> 16;
    if (dir < 0 || dir >= (s32)DataDirMax) {
        OSReport("data.c: Data Number Error(0x%08x)\n", dataNum);
        return 0;
    }
    if (!DVDFastOpen(DataDirStat[dir].entryNum, fileInfo)) {
        char panic_str[48];
        sprintf(panic_str, "HuDataDVDdirDirectOpen: File Open Error(%08x)", dataNum);
        OSPanic("data.c", 895, panic_str);
    }
    return 1;
}

static s32
HuDataDVDdirDirectRead(DVDFileInfo* fileInfo, void* dest, s32 len, s32 offset);
static s32*
DataShortDirLookup(DVDFileInfo* fileInfo, s32 entryNum);
static void
DataMp7CacheMakeRoom(s32 readLen, BOOL wantCacheSlot);

/* v17z412 (Kyle's v411 log: every first MP3 shop stand of a board took 1.5 s): the number of files in a data folder
   without reading the folder. The stand check read the whole w3N.bin (3.5 MB with the HD picture) to look at its
   first word, which did not fit the disc heap. Now: the folder's table if it is in memory, else 32 bytes from disc. */
s32
HuDataDirFileCountGet(s32 dataNum)
{
    static ATTRIBUTE_ALIGN(32) u32 head[8];
    u32* dir = HuDataGetDirPtr(dataNum);
    s32* cached;
    DVDFileInfo file;
    s32 d = (dataNum >> 16) & 0xFFFF;

    if (dir != NULL) {
        u32 cnt = dir[0];
#ifdef BYTESWAPPING
        byteswap_u32(&cnt);
#endif
        return (s32)cnt;
    }
    if (d >= (s32)DataDirMax || DataDirStat[d].entryNum == -1 || !DVDFastOpen(DataDirStat[d].entryNum, &file)) {
        return 0;
    }
    cached = DataShortDirLookup(&file, DataDirStat[d].entryNum);
    if (cached != NULL) {
        s32 cnt = cached[0];
        DVDClose(&file);
#ifdef BYTESWAPPING
        byteswap_s32(&cnt);
#endif
        return cnt;
    }
    HuDataDVDdirDirectRead(&file, head, 32, 0);
    DVDClose(&file);
    {
        u32 cnt = head[0];
#ifdef BYTESWAPPING
        byteswap_u32(&cnt);
#endif
        return (s32)cnt;
    }
}

static s32
HuDataDVDdirDirectRead(DVDFileInfo* fileInfo, void* dest, s32 len, s32 offset)
{
    s32 result = DVDReadAsync(fileInfo, dest, len, offset, NULL);
    if (result != 1) {
        OSPanic("data.c", 904, "HuDataDVDdirDirectRead: File Read Error");
    }
    while (DVDGetCommandBlockStatus(&fileInfo->cb)) {
        if (shortAccessSleep) {
            HuPrcVSleep();
        }
    }
    return result;
}

static void*
HuDataDecodeIt(void* bufP, s32 bufOfs, s32 num, HeapID heap)
{
    void* dataStart;
    s32* buf;
    s32 rawLen, decodeType;

    void* dest;
    buf = (s32*)((u8*)bufP + bufOfs);
    if ((uintptr_t)buf & 0x3) {
        u8* data = (u8*)buf;
        rawLen = *data++ << 24;
        rawLen += *data++ << 16;
        rawLen += *data++ << 8;
        rawLen += *data++;
        decodeType = *data++ << 24;
        decodeType += *data++ << 16;
        decodeType += *data++ << 8;
        decodeType += *data++;
        dataStart = data;
    }
    else {
        s32* data = buf;
        rawLen = *data++;
        decodeType = *data++;
        dataStart = data;
#ifdef TARGET_PC
        byteswap_s32(&rawLen);
        byteswap_s32(&decodeType);
#endif
    }
    switch (heap) {
        case HEAP_SOUND:
            dest = HuMemDirectMalloc(HEAP_SOUND, DATA_EFF_SIZE(rawLen));
            break;

        case HEAP_MODEL:
            dest = HuMemDirectMallocNum(HEAP_MODEL, DATA_EFF_SIZE(rawLen), num);
            break;

        case HEAP_DVD:
            dest = HuMemDirectMallocNum(HEAP_DVD, DATA_EFF_SIZE(rawLen), num);
            break;

        default:
            dest = HuMemDirectMallocNum(HEAP_HEAP, DATA_EFF_SIZE(rawLen), num);
            break;
    }
    if (dest) {
        HuDecodeData(dataStart, dest, rawLen, decodeType);
    }
    return dest;
}

/* v17z222 (Kyle: many MP7 games load slowly): file-wise reads (v17z192) read the archive's file table
 * from the disc for every file, then the file: two seeks each, and an MP7 game reads a few hundred
 * files. Two-tier static cache keyed by the archive's disc address/length (or entryNum on PC where
 * Aurora sets DVDFileInfo.startAddr = 0 for all files):
 *  - 1 large slot (6144 files, ~24 KB) for mp5rt.bin (5226 files) & mp6rt.bin (2061 files)
 *  - 8 LRU small slots (1024 files each, ~32 KB total) for boards, orbs, motions, minigames, guestart
 * NULL = busy, table too big for the cache, or read error: the caller reads the entries itself. */
#define SHORT_DIR_LARGE_MAX 6144
#define SHORT_DIR_SMALL_MAX 1024
#define SHORT_DIR_SMALL_SLOTS 8

static ATTRIBUTE_ALIGN(32) s32 shortDirHeadBuf[8];
static ATTRIBUTE_ALIGN(32) s32 shortDirLargeBuf[SHORT_DIR_LARGE_MAX + 8];
static u32 shortDirLargeAddr;
static u32 shortDirLargeLen;

static ATTRIBUTE_ALIGN(32) s32 shortDirSmallBuf[SHORT_DIR_SMALL_SLOTS][SHORT_DIR_SMALL_MAX + 8];
static u32 shortDirSmallAddr[SHORT_DIR_SMALL_SLOTS];
static u32 shortDirSmallLen[SHORT_DIR_SMALL_SLOTS];
static u32 shortDirSmallUse[SHORT_DIR_SMALL_SLOTS];
static u32 shortDirSmallTick;
static BOOL shortDirCacheBusy;

static inline u32
DataShortDirKey(DVDFileInfo* fileInfo, s32 entryNum)
{
#ifdef TARGET_PC
    return (u32)entryNum;
#else
    (void)entryNum;
    return fileInfo->startAddr;
#endif
}

static s32*
DataShortDirLookup(DVDFileInfo* fileInfo, s32 entryNum)
{
    s32 i;
    u32 key = DataShortDirKey(fileInfo, entryNum);
    if (shortDirCacheBusy) {
        return NULL;
    }
    if (shortDirLargeLen != 0 && key == shortDirLargeAddr && fileInfo->length == shortDirLargeLen) {
        return shortDirLargeBuf;
    }
    for (i = 0; i < SHORT_DIR_SMALL_SLOTS; i++) {
        if (shortDirSmallLen[i] != 0 && key == shortDirSmallAddr[i] && fileInfo->length == shortDirSmallLen[i]) {
            shortDirSmallUse[i] = ++shortDirSmallTick;
            return shortDirSmallBuf[i];
        }
    }
    return NULL;
}

static s32*
DataShortDirGet(DVDFileInfo* fileInfo, s32 entryNum, s32 fileNum)
{
    s32* cached;
    s32* dst;
    s32 fileCount;
    s32 len;
    s32 i;
    u32 key = DataShortDirKey(fileInfo, entryNum);

    if (shortDirCacheBusy) {
        return NULL; /* another process is filling it (reads can sleep): read the table the old way */
    }
    cached = DataShortDirLookup(fileInfo, entryNum);
    if (cached != NULL) {
        return cached; /* the caller takes its two entries before it can sleep */
    }
    shortDirCacheBusy = TRUE;
    if (!HuDataDVDdirDirectRead(fileInfo, shortDirHeadBuf, 32, 0)) {
        shortDirCacheBusy = FALSE;
        return NULL;
    }
    fileCount = shortDirHeadBuf[0];
#ifdef BYTESWAPPING
    byteswap_s32(&fileCount);
#endif
    if (fileCount <= fileNum || fileCount <= 0 || fileCount > SHORT_DIR_LARGE_MAX) {
        shortDirCacheBusy = FALSE;
        return NULL;
    }
    len = OSRoundUp32B((fileCount + 1) * 4);
    if (fileCount > SHORT_DIR_SMALL_MAX) {
        shortDirLargeLen = 0;
        dst = shortDirLargeBuf;
        if (!HuDataDVDdirDirectRead(fileInfo, dst, len, 0)) {
            shortDirCacheBusy = FALSE;
            return NULL;
        }
        shortDirLargeAddr = key;
        shortDirLargeLen = fileInfo->length;
    }
    else {
        s32 victim = 0;
        for (i = 0; i < SHORT_DIR_SMALL_SLOTS; i++) {
            if (shortDirSmallLen[i] == 0) {
                victim = i;
                break;
            }
            if (shortDirSmallUse[i] < shortDirSmallUse[victim]) {
                victim = i;
            }
        }
        shortDirSmallLen[victim] = 0;
        dst = shortDirSmallBuf[victim];
        if (len <= 32) {
            for (i = 0; i < 8; i++) {
                dst[i] = shortDirHeadBuf[i];
            }
        }
        else if (!HuDataDVDdirDirectRead(fileInfo, dst, len, 0)) {
            shortDirCacheBusy = FALSE;
            return NULL;
        }
        shortDirSmallAddr[victim] = key;
        shortDirSmallLen[victim] = fileInfo->length;
        shortDirSmallUse[victim] = ++shortDirSmallTick;
    }
    shortDirCacheBusy = FALSE;
    return dst;
}

/* v17z216: the reading of one file straight from the disc, with its staging buffers in tmpHeap */
/* v17z219: DataShortRead split in two: DataShortReadRaw leaves the file's packed bytes in a buffer of
   tmpHeap (*bufOfs = where the file's header starts in it), so a copy can be kept. */
static void*
DataShortReadRaw(s32 dataNum, HeapID tmpHeap, s32* bufOfs, s32* bufLen, BOOL forMp7Cache)
{
    DVDFileInfo fileInfo;
    s32* dataHdr;
    s32* fileData;
    void* fileBuf;
    s32 readLen;
    s32 fileNum;
    s32 fileOfs;
    s32 readOfs;
    s32 dataOfs;
    s32 dvdLen;
    s32 fileNumMax;
    BOOL dirFromCache;
    s32 dirId = (dataNum >> 16) & 0xFFFF;

    if (!HuDataDVDdirDirectOpen(dataNum, &fileInfo)) {
        return NULL;
    }
    fileNum = dataNum & 0xFFFF;
    fileData = DataShortDirGet(&fileInfo, DataDirStat[dirId].entryNum, fileNum); /* v17z222: one disc read per file, not two */
    if (fileData != NULL) {
        dirFromCache = TRUE;
    }
    else {
        dirFromCache = FALSE;
        fileOfs = (fileNum * 4) + 4;
        dvdLen = OSRoundUp32B(fileOfs + 8);
        if (tmpHeap == HEAP_DVD) {
            DataMp7CacheMakeRoom(dvdLen, FALSE);
        }
        fileData = HuMemDirectMalloc(tmpHeap, dvdLen);
        if (fileData == NULL) {
            DVDClose(&fileInfo);
            return NULL;
        }
        if (!HuDataDVDdirDirectRead(&fileInfo, fileData, dvdLen, 0)) {
            HuMemDirectFree(fileData);
            DVDClose(&fileInfo);
            return NULL;
        }
    }
    fileNumMax = *fileData;
#ifdef TARGET_PC
    byteswap_s32(&fileNumMax);
#endif
    if (fileNumMax <= fileNum) {
        if (!dirFromCache) {
            HuMemDirectFree(fileData);
        }
        OSReport("data.c%d: Data Number Error(0x%08x)\n", 1005, dataNum);
        DVDClose(&fileInfo);
        return NULL;
    }
    dataHdr = fileData;
    dataHdr += fileNum + 1;
    fileOfs = *dataHdr;
#ifdef TARGET_PC
    byteswap_s32(&fileOfs);
#endif
    readOfs = OSRoundDown32B(fileOfs);
    if (fileNumMax <= fileNum + 1) {
        readLen = fileInfo.length;
        dataOfs = readLen - readOfs;
    }
    else {
        dataHdr++;
#ifdef TARGET_PC
        dataOfs = *dataHdr;
        byteswap_s32(&dataOfs);
        dataOfs -= readOfs;
#else
        dataOfs = (*dataHdr) - readOfs;
#endif
        readLen = fileInfo.length;
    }
    readLen = OSRoundUp32B(dataOfs);
    if (!dirFromCache) {
        HuMemDirectFree(fileData);
    }
    if (tmpHeap == HEAP_DVD) {
        DataMp7CacheMakeRoom(readLen, forMp7Cache);
    }
    if (tmpHeap != HEAP_MODEL) {
        HuMemQuietAllocSet(TRUE);
    }
    fileBuf = HuMemDirectMalloc(tmpHeap, (readLen + 4) & ~0x3);
    if (tmpHeap != HEAP_MODEL) {
        HuMemQuietAllocSet(FALSE);
    }
    if (fileBuf == NULL && tmpHeap != HEAP_MODEL) {
        /* v17z397 (Kyle 12-18, Castaway Bay turn 4): the night map (674 KB packed) did not fit the disc heap,
           which holds the 2.9 MB board program; the board turned night without its map. Like dvd.c (v17z389),
           stage the read in the model heap instead. */
        fileBuf = HuMemDirectMalloc(HEAP_MODEL, (readLen + 4) & ~0x3);
        if (fileBuf != NULL) {
            OSReport("data.c: read buffer for 0x%08x (%x bytes) did not fit heap %d: staged in the model heap\n", dataNum, readLen, tmpHeap);
        }
    }
    if (fileBuf == NULL) {
        OSReport("data.c: couldn't allocate read buffer(0x%08x)\n", dataNum);
        DVDClose(&fileInfo);
        return NULL;
    }
    if (!HuDataDVDdirDirectRead(&fileInfo, fileBuf, readLen, readOfs)) {
        HuMemDirectFree(fileBuf);
        DVDClose(&fileInfo);
        return NULL;
    }
    DVDClose(&fileInfo);
    *bufOfs = fileOfs - readOfs;
    *bufLen = readLen;
    return fileBuf;
}

static void*
DataShortRead(s32 dataNum, s32 num, HeapID heap, HeapID tmpHeap)
{
    void* fileBuf;
    void* ret;
    s32 bufOfs;
    s32 bufLen;

    fileBuf = DataShortReadRaw(dataNum, tmpHeap, &bufOfs, &bufLen, FALSE);
    if (fileBuf == NULL) {
        return NULL;
    }
    ret = HuDataDecodeIt(fileBuf, bufOfs, num, heap);
    HuMemDirectFree(fileBuf);
    return ret;
}

/* v17z219: the MP7 games read their files one at a time off the disc (v17z192: their archives do not
   fit in the DVD heap), and many read the same small file again each time something appears: a coin,
   an explosion, a bubble, a ground pound effect. Each read waited for two disc reads, a lag spike
   every time (Coin-op Bop, Think Tank, Boxing Day, Bubble Brawl, Cointagious). The packed bytes of
   small files are kept in the DVD heap until the overlay ends (omOvlKill), scaling up on 32 MB MEM1. */
#define DATA_MP7_CACHE_MAX_24M 48
#define DATA_MP7_CACHE_BYTES_24M 0xC0000
#define DATA_MP7_CACHE_FILE_24M 0x20000

#define DATA_MP7_CACHE_MAX_32M 128
#define DATA_MP7_CACHE_BYTES_32M 0x200000
#define DATA_MP7_CACHE_FILE_32M 0x80000

typedef struct {
    s32 dataNum;
    s32 entryNum;
    void* buf;
    s32 ofs;
    s32 len;
    u32 use;
} DATAMP7CACHE;

static DATAMP7CACHE dataMp7Cache[DATA_MP7_CACHE_MAX_32M];
static s32 dataMp7CacheBytes;
static s32 dataMp7CacheCount;
static u32 dataMp7CacheTick;

static void
DataMp7CacheLimitsGet(s32* maxEntries, s32* maxBytes, s32* maxFile)
{
    if (HuMemHeapSizeGet(HEAP_DVD) > 0x600000) {
        *maxEntries = DATA_MP7_CACHE_MAX_32M;
        *maxBytes = DATA_MP7_CACHE_BYTES_32M;
        *maxFile = DATA_MP7_CACHE_FILE_32M;
    }
    else {
        *maxEntries = DATA_MP7_CACHE_MAX_24M;
        *maxBytes = DATA_MP7_CACHE_BYTES_24M;
        *maxFile = DATA_MP7_CACHE_FILE_24M;
    }
}

static void
DataMp7CacheDrop(DATAMP7CACHE* entry)
{
    if (entry->buf) {
        HuMemDirectFree(entry->buf);
        dataMp7CacheBytes -= entry->len;
        if (dataMp7CacheCount > 0) {
            dataMp7CacheCount--;
        }
    }
    entry->buf = NULL;
    entry->dataNum = -1;
}

static BOOL
DataMp7CacheDropOldest(s32 maxEntries)
{
    DATAMP7CACHE* old = NULL;
    s32 i;
    for (i = 0; i < maxEntries; i++) {
        if (dataMp7Cache[i].buf != NULL) {
            if (old == NULL || dataMp7Cache[i].use < old->use) {
                old = &dataMp7Cache[i];
            }
        }
    }
    if (old == NULL) {
        return FALSE;
    }
    DataMp7CacheDrop(old);
    return TRUE;
}

static void
DataMp7CacheMakeRoom(s32 readLen, BOOL wantCacheSlot)
{
    s32 maxEntries;
    s32 maxBytes;
    s32 maxFile;
    s32 needContig;
    void* dvdHeap;

    if (dataMp7CacheCount <= 0) {
        return;
    }
    DataMp7CacheLimitsGet(&maxEntries, &maxBytes, &maxFile);
    if (wantCacheSlot && readLen <= maxFile) {
        while ((dataMp7CacheCount >= maxEntries || dataMp7CacheBytes + readLen > maxBytes) && DataMp7CacheDropOldest(maxEntries)) {
        }
    }
    dvdHeap = HuMemHeapPtrGet(HEAP_DVD);
    needContig = (s32)OSRoundUp32B((readLen + 4) & ~0x3);
    while (dataMp7CacheCount > 0 && HuMemLargestFreeGet(dvdHeap) < needContig) {
        if (!DataMp7CacheDropOldest(maxEntries)) {
            break;
        }
    }
}

void
HuDataMp7CacheClear(void)
{
    s32 i;
    for (i = 0; i < DATA_MP7_CACHE_MAX_32M; i++) {
        DataMp7CacheDrop(&dataMp7Cache[i]);
    }
    dataMp7CacheBytes = 0;
    dataMp7CacheCount = 0;
}

static void*
DataMp7Read(s32 dataNum, s32 num, HeapID heap)
{
    DATAMP7CACHE* entry;
    void* fileBuf;
    void* dvdHeap;
    u32 dvdSize;
    s32 dir;
    s32 entryNum;
    s32 bufOfs;
    s32 bufLen;
    s32 maxEntries;
    s32 maxBytes;
    s32 maxFile;
    s32 i;
    BOOL inDvdHeap;

    dir = (dataNum >> 16) & 0xFFFF;
    if (dir >= (s32)DataDirMax) {
        return NULL;
    }
    entryNum = DataDirStat[dir].entryNum;
    if (entryNum == -1) {
        return NULL;
    }
    DataMp7CacheLimitsGet(&maxEntries, &maxBytes, &maxFile);
    dataMp7CacheTick++;
    for (i = 0; i < maxEntries; i++) {
        entry = &dataMp7Cache[i];
        if (entry->buf && entry->dataNum == dataNum && entry->entryNum == entryNum) {
            entry->use = dataMp7CacheTick;
            return HuDataDecodeIt(entry->buf, entry->ofs, num, heap);
        }
    }
    fileBuf = DataShortReadRaw(dataNum, HEAP_DVD, &bufOfs, &bufLen, TRUE);
    if (fileBuf == NULL) {
        return HuDataReadNumHeapShortForce(dataNum, num, heap);
    }
    dvdHeap = HuMemHeapPtrGet(HEAP_DVD);
    dvdSize = HuMemHeapSizeGet(HEAP_DVD);
    inDvdHeap = ((uintptr_t)fileBuf >= (uintptr_t)dvdHeap && (uintptr_t)fileBuf < (uintptr_t)dvdHeap + dvdSize);
    if (!inDvdHeap || bufLen > maxFile) {
        void* ret = HuDataDecodeIt(fileBuf, bufOfs, num, heap);
        HuMemDirectFree(fileBuf);
        return ret;
    }
    for (i = 0; i < maxEntries; i++) {
        entry = &dataMp7Cache[i];
        if (entry->buf && entry->dataNum == dataNum && entry->entryNum == entryNum) {
            void* ret;
            entry->use = dataMp7CacheTick;
            ret = HuDataDecodeIt(fileBuf, bufOfs, num, heap);
            HuMemDirectFree(fileBuf);
            return ret;
        }
    }
    while ((dataMp7CacheCount >= maxEntries || dataMp7CacheBytes + bufLen > maxBytes) && DataMp7CacheDropOldest(maxEntries)) {
    }
    entry = NULL;
    for (i = 0; i < maxEntries; i++) {
        if (dataMp7Cache[i].buf == NULL) {
            entry = &dataMp7Cache[i];
            break;
        }
    }
    if (entry == NULL || dataMp7CacheBytes + bufLen > maxBytes) {
        void* ret = HuDataDecodeIt(fileBuf, bufOfs, num, heap);
        HuMemDirectFree(fileBuf);
        return ret;
    }
    entry->dataNum = dataNum;
    entry->entryNum = entryNum;
    entry->buf = fileBuf;
    entry->ofs = bufOfs;
    entry->len = bufLen;
    entry->use = dataMp7CacheTick;
    dataMp7CacheBytes += bufLen;
    dataMp7CacheCount++;
    return HuDataDecodeIt(fileBuf, bufOfs, num, heap);
}

/* v17z289: the packed size of one file of an archive (its 8-byte header and its data), from the archive's
   file table on the disc, without reading the file; -1 if the table cannot be read. The Mario Party 6
   boards keep a 4-byte stub (12 bytes packed) where a night file is the same as the day file. */
s32
HuDataPackedSizeGet(s32 dataNum)
{
    DVDFileInfo fileInfo;
    s32* tbl;
    s32 dirId = (dataNum >> 16) & 0xFFFF;
    s32 fileNum = dataNum & 0xFFFF;
    s32 size = -1;

    if (dirId >= (s32)DataDirMax || !HuDataDVDdirDirectOpen(dataNum, &fileInfo)) {
        return -1;
    }
    tbl = DataShortDirGet(&fileInfo, DataDirStat[dirId].entryNum, fileNum);
    if (tbl != NULL) {
        s32 cnt = tbl[0];
#ifdef BYTESWAPPING
        byteswap_s32(&cnt);
#endif
        if (fileNum < cnt) {
            s32 curOfs = tbl[fileNum + 1];
            s32 nextOfs = (fileNum + 1 < cnt) ? tbl[fileNum + 2] : (s32)fileInfo.length;
#ifdef BYTESWAPPING
            byteswap_s32(&curOfs);
            if (fileNum + 1 < cnt) {
                byteswap_s32(&nextOfs);
            }
#endif
            size = nextOfs - curOfs;
        }
    }
    DVDClose(&fileInfo);
    return size;
}

void*
HuDataReadNumHeapShortForce(s32 dataNum, s32 num, HeapID heap)
{
    if (dataNum == DATA_MAKE_NUM(DATADIR_BKOOPA, 7)) {
        dataNum = DataRedirect(dataNum);
    }
    return DataShortRead(dataNum, num, heap, HEAP_HEAP);
}

char lbl_8011FDA6[] = "** dcnt %d tmp %08x sp1 %08x\n";
char lbl_8011FDC4[] = "** dcnt %d lastNum %08x\n";
