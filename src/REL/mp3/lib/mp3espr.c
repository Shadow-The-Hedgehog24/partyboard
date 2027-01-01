/* MP3 port: MP3 sprites a game reads itself (MP3 esprite.c / sprite.c), for games whose N64 display lists
 * draw sprite pictures with their own commands (lib/mp3gfx.c draws those lists).
 *
 * MP3 func_8000B838(data) reads an ImgPack sprite file, InitEspriteSlot makes a sprite of it and the game
 * then takes the picture data with HuSprGet(D_800CD1DC_main[slot].unk04, 0): unk_84 -> the picture table
 * (unk00: per picture its pixels, width, height, origin; unk0C: the palette), unk_90 = the picture shown.
 * The file is kept as MP3 has it (make_m3mg.py r: spec): N64 pixels and palette the display list loads as
 * they are. The sprites here are never drawn as sprites: MP4 shows nothing of them by itself. */
#include "mp3/mp3game.h"

#define MP3_ESPR_ANM_MAX 32
#define MP3_ESPR_MAX 32

static Mp3SprAnm mp3SprAnm[MP3_ESPR_ANM_MAX];
static void *mp3SprFile[MP3_ESPR_ANM_MAX];
static s32 mp3SprAnmNum;

static Mp3HuSprite mp3Espr[MP3_ESPR_MAX];
static D_800CD1DC_main_Struct mp3EsprSlot[MP3_ESPR_MAX];
static s32 mp3EsprNum;
D_800CD1DC_main_Struct *D_800CD1DC_main = mp3EsprSlot;

void Mp3EsprReset(void)
{
    /* the files are overlay memory (HU_MEMNUM_OVL): freed with the game */
    memset(mp3SprFile, 0, sizeof(mp3SprFile));
    mp3SprAnmNum = 0;
    mp3EsprNum = 0;
}

/* MP3 func_8000B838 (DataRead + func_80055810): the sprite file of MP3 data mp3Num */
s16 Mp3EsprRead(s32 mp3Num)
{
    u8 *file;
    u32 *hdr;
    Mp3SprPic *pic;
    Mp3SprAnm *anm;
    s32 i, n;

    if (mp3SprAnmNum >= MP3_ESPR_ANM_MAX) {
        OSReport("mp3 espr: too many sprites\n");
        return -1;
    }
    file = HuDataSelHeapReadNum(Mp3ModelDataNum(mp3Num), HU_MEMNUM_OVL, HEAP_MODEL);
    if (file == NULL) {
        return -1;
    }
    DCFlushRange(file, HuDataGetSize(Mp3ModelDataNum(mp3Num)));
    (void)hdr;
    n = (s32)(((u32)file[16] << 8) | (u32)file[17]);
    pic = HuMemDirectMallocNum(HEAP_HEAP, n * (s32)sizeof(Mp3SprPic), HU_MEMNUM_OVL);
    if (pic == NULL) {
        return -1;
    }
    {
        u32 picOff = ((u32)file[0] << 24) | ((u32)file[1] << 16) | ((u32)file[2] << 8) | (u32)file[3];
        u32 palOff = ((u32)file[12] << 24) | ((u32)file[13] << 16) | ((u32)file[14] << 8) | (u32)file[15];
        for (i = 0; i < n; i++) {
            const u8 *pe = file + picOff + (u32)i * 12U;
            u32 poff = ((u32)pe[0] << 24) | ((u32)pe[1] << 16) | ((u32)pe[2] << 8) | (u32)pe[3];
            memset(&pic[i], 0, sizeof(Mp3SprPic));
            pic[i].unk00 = file + poff;
            pic[i].unk04 = (u16)(((u16)pe[4] << 8) | pe[5]);
            pic[i].unk06 = (u16)(((u16)pe[6] << 8) | pe[7]);
        }
        anm = &mp3SprAnm[mp3SprAnmNum];
        memset(anm, 0, sizeof(Mp3SprAnm));
        anm->unk00 = pic;
        anm->unk0C = (palOff != 0) ? file + palOff : NULL;
    }
    anm->unk10 = n;
    anm->unk18 = file[25]; /* bits per pixel */
    mp3SprFile[mp3SprAnmNum] = file;
    return mp3SprAnmNum++;
}

/* MP3 InitEspriteSlot(sprite, prio, attr): a sprite slot; D_800CD1DC_main[slot].unk04 = its HuSprGet id */
s16 Mp3EsprCreate(s16 anmId, s32 prio, s32 attr)
{
    Mp3HuSprite *spr;
    s16 slot;

    (void)prio;
    (void)attr;
    if (anmId < 0 || mp3EsprNum >= MP3_ESPR_MAX) {
        return -1;
    }
    slot = mp3EsprNum++;
    spr = &mp3Espr[slot];
    memset(spr, 0, sizeof(Mp3HuSprite));
    spr->unk_84 = &mp3SprAnm[anmId];
    spr->unk_8C = 1.0f;
    spr->unk_90 = 0;
    memset(&mp3EsprSlot[slot], 0, sizeof(D_800CD1DC_main_Struct));
    mp3EsprSlot[slot].unk04 = slot;
    return slot;
}

/* MP3 HuSprGet(group, member) */
Mp3HuSprite *Mp3HuSprGet(s16 grp, s32 member)
{
    (void)member;
    if (grp < 0 || grp >= mp3EsprNum) {
        return &mp3Espr[0];
    }
    return &mp3Espr[grp];
}
