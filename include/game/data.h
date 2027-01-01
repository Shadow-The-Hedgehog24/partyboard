#ifndef _GAME_DATA_H
#define _GAME_DATA_H
#include "version.h"

#include "game/dvd.h"

#include "datadir_enum.h"

#define DATA_DECODE_NONE 0
#define DATA_DECODE_LZ 1
#define DATA_DECODE_SLIDE 2
#define DATA_DECODE_FSLIDE_ALT 3
#define DATA_DECODE_FSLIDE 4
#define DATA_DECODE_RLE 5

#define DATA_NUM_LISTEND -1U
#define HU_DATANUM_NONE -1
#define HU_DATA_STAT_NONE -1

#include "dolphin/types.h"


struct HuDataStat_s {
    s32 dirId;
    void *dirP;
    void *fileDataP;
    u32 rawLen;
    u32 decodeType;
    BOOL used;
    s32 num;
    u32 status;
    DVDFileInfo dvdFile;
};

void HuDataInit(void);
s32 HuDataReadChk(s32 dirNum);
HUDATASTAT *HuDataGetStatus(void *dirP);
void *HuDataGetDirPtr(s32 dirNum);
s32 HuDataDirFileCountGet(s32 dataNum); /* v17z412: files in a data folder, read from its 32-byte head */
HUDATASTAT *HuDataDirRead(s32 dataNum);
HUDATASTAT *HuDataDirSet(void *dirP, s32 dataNum);
void HuDataDirReadAsyncCallBack(s32 result, DVDFileInfo* fileInfo);
s32 HuDataDirReadAsync(s32 dataNum);
s32 HuDataDirReadNumAsync(s32 dataNum, s32 num);
BOOL HuDataGetAsyncStat(s32 statId);
void *HuDataRead(s32 dataNum);
void *HuDataReadNum(s32 dataNum, s32 num);
void *HuDataSelHeapRead(s32 dataNum, HeapID heap);
void *HuDataSelHeapReadNum(s32 dataNum, s32 num, HeapID heap);
void **HuDataReadMulti(s32 *dataNum);
s32 HuDataGetSize(s32 dataNum);
void HuDataClose(void *ptr);
void HuDataCloseMulti(void **ptrs);
void HuDataDirClose(s32 dataNum);
void HuDataDirCloseNum(s32 num);
void *HuDataReadNumHeapShortForce(s32 dataNum, s32 num, HeapID heap);
BOOL HuDataDirAliasSet(s32 dataNum, char *path);
void HuDataRedirectClear(void);
void HuDataRedirectSet(s32 from, s32 to);
BOOL HuDataRedirectHas(s32 dataNum); /* v17z425 */
BOOL HuDataDirAliasCheck(s32 dataNum);
void HuDataMp7CacheClear(void); /* v17z219: MP7 small-file cache, emptied at overlay end */
s32 HuDataPackedSizeGet(s32 dataNum); /* v17z289: packed size of one archive file from its table, -1 if unknown */

void HuDecodeData(void *src, void *dst, u32 size, s32 decodeType);

SHARED_SYM extern u32 DirDataSize;

#endif
