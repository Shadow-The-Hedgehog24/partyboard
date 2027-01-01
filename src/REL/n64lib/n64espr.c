/* Shared N64 raw ImgPack sprite loader for games that draw sprite pictures
 * directly via N64 display lists (n64gfx.c). */
#include "n64mg/n64lib.h"

#define N64_ESPR_ANM_MAX 32
#define N64_ESPR_MAX 32

static N64SprAnm n64SprAnm[N64_ESPR_ANM_MAX];
static void *n64SprFile[N64_ESPR_ANM_MAX];
static s32 n64SprAnmNum;

static N64HuSprite n64Espr[N64_ESPR_MAX];
static N64EsprSlot n64EsprSlot[N64_ESPR_MAX];
static s32 n64EsprNum;
N64EsprSlot *N64EsprSlots = n64EsprSlot;

void N64EsprReset(void)
{
    memset(n64SprFile, 0, sizeof(n64SprFile));
    n64SprAnmNum = 0;
    n64EsprNum = 0;
}

s16 N64EsprRead(s32 n64Num)
{
    u8 *file;
    u32 *hdr;
    N64SprPic *pic;
    N64SprAnm *anm;
    s32 i, n;
    s32 dataNum;
    s32 fsize;
    u32 picOff;

    if (n64SprAnmNum >= N64_ESPR_ANM_MAX) {
        OSReport("n64espr: too many sprites\n");
        return -1;
    }
    dataNum = N64ModelDataNum(n64Num);
    if (dataNum < 0) {
        return -1;
    }
    HuDataDirRead(dataNum);
    fsize = HuDataGetSize(dataNum);
    if (fsize <= 32) {
        return -1;
    }
    file = HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
    if (file == NULL) {
        return -1;
    }
    DCFlushRange(file, fsize);
    (void)hdr;
    picOff = ((u32)file[0] << 24) | ((u32)file[1] << 16) | ((u32)file[2] << 8) | (u32)file[3];
    n = (s32)(((u32)file[16] << 8) | (u32)file[17]);
    if (picOff < 28U || picOff + (u32)n * 12U > (u32)fsize) {
        return -1;
    }
    pic = (N64SprPic *)HuMemDirectMallocNum(HEAP_MODEL, n * (s32)sizeof(N64SprPic), HU_MEMNUM_OVL);
    if (pic == NULL) {
        return -1;
    }
    for (i = 0; i < n; i++) {
        const u8 *pe = file + picOff + (u32)i * 12U;
        u32 poff = ((u32)pe[0] << 24) | ((u32)pe[1] << 16) | ((u32)pe[2] << 8) | (u32)pe[3];
        memset(&pic[i], 0, sizeof(N64SprPic));
        pic[i].unk00 = file + poff;
        pic[i].unk04 = (u16)(((u16)pe[4] << 8) | pe[5]);
        pic[i].unk06 = (u16)(((u16)pe[6] << 8) | pe[7]);
    }
    anm = &n64SprAnm[n64SprAnmNum];
    memset(anm, 0, sizeof(N64SprAnm));
    anm->unk00 = pic;
    {
        u32 palOff = ((u32)file[12] << 24) | ((u32)file[13] << 16) | ((u32)file[14] << 8) | (u32)file[15];
        anm->unk0C = (palOff != 0 && palOff < (u32)fsize) ? file + palOff : NULL;
    }
    anm->unk10 = (u16)n;
    anm->unk18 = file[25]; /* bits per pixel */
    n64SprFile[n64SprAnmNum] = file;
    return (s16)(n64SprAnmNum++);
}

s16 N64EsprCreate(s16 anmId, s32 prio, s32 attr)
{
    N64HuSprite *spr;
    s16 slot;

    (void)prio;
    (void)attr;
    if (anmId < 0 || anmId >= n64SprAnmNum || n64EsprNum >= N64_ESPR_MAX) {
        return -1;
    }
    slot = (s16)(n64EsprNum++);
    spr = &n64Espr[slot];
    memset(spr, 0, sizeof(N64HuSprite));
    spr->unk_84 = &n64SprAnm[anmId];
    spr->unk_8C = 1.0f;
    spr->unk_90 = 0;
    memset(&n64EsprSlot[slot], 0, sizeof(N64EsprSlot));
    n64EsprSlot[slot].unk04 = slot;
    return slot;
}

N64HuSprite *N64HuSprGet(s16 grp, s32 member)
{
    (void)member;
    if (grp < 0 || grp >= n64EsprNum) {
        return &n64Espr[0];
    }
    return &n64Espr[grp];
}
