#include "REL/executor.h"
#include "game/chrman.h"
#include "game/disp.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/minigame_seq.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/wipe.h"

#include "game/gamework_data.h"

#include "game/mapspace.h"
#include "game/pad.h"
#include "game/printfunc.h"

#include "game/hu3d.h"

#include "game/esprite.h"
#include "game/window.h"
#include "game/bowser_mode.h"
#include "game/sprite.h"

#include "ext_math.h"
#include "version.h"

#ifndef __MWERKS__
#include "game/audio.h"
#endif

#undef ABS
#define ABS(x) ((0 > (x)) ? -(x) : (x))

typedef struct unk_bss_358_struct {
    /* 0x00 */ u16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ struct unk_bss_358_struct *unk04;
    /* 0x08 */ struct unk_bss_358_struct *unk08;
} UnkBss254Struct; // Size 0xC

typedef struct unk_bss_340_struct {
    /* 0x00 */ HU3DPARMANPARAM *unk00;
    /* 0x04 */ s32 *unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ struct unk_bss_340_struct *unk10;
    /* 0x14 */ struct unk_bss_340_struct *unk14;
} UnkBss23CStruct; // Size 0x18

typedef struct {
    /* 0x00 */ u32 unk00;
    /* 0x04 */ s16 unk04;
} UnkBssACStruct; // Size 8

UnkBss254Struct lbl_1_bss_254;
UnkBss23CStruct lbl_1_bss_23C;
Process *lbl_1_bss_238;
Vec lbl_1_bss_22C;
Vec lbl_1_bss_220;
Vec lbl_1_bss_214;
Vec lbl_1_bss_208;
u32 lbl_1_bss_204;
s32 lbl_1_bss_200;
u32 lbl_1_bss_1FC;
s16 lbl_1_bss_1FA;
s16 lbl_1_bss_1F8;
s32 lbl_1_bss_1F4;
s32 lbl_1_bss_1F0;
float lbl_1_bss_1EC;
s32 lbl_1_bss_1AC[16];
UnkBssACStruct lbl_1_bss_AC[32];

void fn_1_0(void)
{
    lbl_1_bss_254.unk04 = NULL;
    lbl_1_bss_254.unk08 = NULL;
}

void fn_1_24(u16 arg0, s16 arg1)
{
    UnkBss254Struct *temp_r31;
    UnkBss254Struct *temp_r30;
    UnkBss254Struct *temp_r29;

    temp_r31 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(*temp_r31), MEMORY_DEFAULT_NUM);
    temp_r31->unk00 = arg0;
    temp_r31->unk02 = arg1;
    temp_r30 = &lbl_1_bss_254;
    temp_r29 = temp_r30->unk08;
    temp_r30->unk08 = temp_r31;
    if (NULL != temp_r29) {
        temp_r29->unk04 = temp_r31;
    }
    temp_r31->unk04 = temp_r30;
    temp_r31->unk08 = temp_r29;
}

s16 fn_1_AC(s16 arg0)
{
    UnkBss254Struct *var_r31;
    UnkBss254Struct *temp_r29;
    UnkBss254Struct *temp_r30;
    s16 temp_r28;

    var_r31 = lbl_1_bss_254.unk08;
    while (NULL != var_r31) {
        if (arg0 == var_r31->unk00) {
            temp_r28 = var_r31->unk02;
            temp_r29 = var_r31->unk04;
            temp_r30 = var_r31->unk08;
            temp_r29->unk08 = temp_r30;
            if (NULL != temp_r30) {
                temp_r30->unk04 = temp_r29;
            }
            HuMemDirectFree(var_r31);
            return temp_r28;
        }
        var_r31 = var_r31->unk08;
    }
    return -1;
}

void fn_1_150(void)
{
    lbl_1_bss_23C.unk10 = NULL;
    lbl_1_bss_23C.unk14 = NULL;
}

void fn_1_174(s16 arg0, HU3DPARMANPARAM *arg1, s32 arg2, s32 arg3, s32 arg4, Vec *arg5, u8 arg6)
{
    UnkBss23CStruct *temp_r27;
    UnkBss23CStruct *var_r31;
    UnkBss23CStruct *temp_r28;
    s32 i;

    var_r31 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(*var_r31), MEMORY_DEFAULT_NUM);
    var_r31->unk00 = arg1;
    var_r31->unk08 = arg3;
    var_r31->unk0C = arg4;
    var_r31->unk04 = HuMemDirectMallocNum(HEAP_SYSTEM, arg4 * sizeof(*var_r31->unk04), MEMORY_DEFAULT_NUM);
    for (i = 0; i < arg4; i++, arg5++) {
        var_r31->unk04[i] = Hu3DParManLink(arg0, arg1);
        if (var_r31->unk04[i] >= 0) {
            Hu3DParManAttrReset(var_r31->unk04[i], 1);
            Hu3DParManPosSet(var_r31->unk04[i], arg5->x, arg5->y, arg5->z);
            Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(var_r31->unk04[i]), arg6);
            Hu3DModelLayerSet(Hu3DParManModelIDGet(var_r31->unk04[i]), arg2);
        }
    }
    temp_r28 = &lbl_1_bss_23C;
    temp_r27 = temp_r28->unk14;
    temp_r28->unk14 = var_r31;
    if (NULL != temp_r27) {
        temp_r27->unk10 = var_r31;
    }
    var_r31->unk10 = temp_r28;
    var_r31->unk14 = temp_r27;
}

void fn_1_2D8(void)
{
    UnkBss23CStruct *var_r31;
    UnkBss23CStruct *temp_r28;
    UnkBss23CStruct *temp_r29;
    s32 i;

    var_r31 = lbl_1_bss_23C.unk14;
    while (NULL != var_r31) {
        var_r31->unk08--;
        if (var_r31->unk08 == 0) {
            for (i = 0; i < var_r31->unk0C; i++) {
                if (var_r31->unk04[i] >= 0) {
                    Hu3DParManAttrSet(var_r31->unk04[i], 1);
                }
            }
        }
        temp_r28 = var_r31->unk10;
        temp_r29 = var_r31->unk14;
        if (-var_r31->unk00->maxTime > var_r31->unk08) {
            for (i = 0; i < var_r31->unk0C; i++) {
                if (var_r31->unk04[i] >= 0) {
                    Hu3DParManKill(var_r31->unk04[i]);
                }
            }
            temp_r28->unk14 = temp_r29;
            if (NULL != temp_r29) {
                temp_r29->unk10 = temp_r28;
            }
            HuMemDirectFree(var_r31->unk04);
            HuMemDirectFree(var_r31);
        }
        var_r31 = temp_r29;
    }
}

void fn_1_414(void)
{
    s32 i;

    for (i = 0; i < 32; i++) {
        lbl_1_bss_AC[i].unk00 = 0;
        lbl_1_bss_AC[i].unk04 = -1;
    }
}

s16 fn_1_46C(s32 arg0)
{
    s32 i;

    for (i = 0; i < 32; i++) {
        if (arg0 == lbl_1_bss_AC[i].unk00) {
            return Hu3DModelLink(lbl_1_bss_AC[i].unk04);
        }
    }
    for (i = 0; i < 32; i++) {
        if (lbl_1_bss_AC[i].unk00 == 0) {
            lbl_1_bss_AC[i].unk00 = arg0;
            lbl_1_bss_AC[i].unk04 = Hu3DModelCreateFile(arg0);
            return lbl_1_bss_AC[i].unk04;
        }
    }
    return Hu3DModelCreateFile(arg0);
}

void fn_1_580(s32 *arg0, s32 arg1, s32 arg2)
{
    s32 var_r30;

    espBankSet(arg0[arg1 + 1], 10);
    espBankSet(arg0[arg1 + 4], 11);
    if (600 * REFRESH_RATE <= arg2) {
        arg2 = 600 * REFRESH_RATE - 1;
    }
    var_r30 = arg2 / (60 * REFRESH_RATE);
    arg2 -= var_r30 * (60 * REFRESH_RATE);
    if (var_r30 > 9) {
        var_r30 = 9;
    }
    espBankSet(arg0[arg1], var_r30);
    var_r30 = arg2 / REFRESH_RATE;
    arg2 -= var_r30 * REFRESH_RATE;
    espBankSet(arg0[arg1 + 2], var_r30 / 10);
    espBankSet(arg0[arg1 + 3], var_r30 % 10);
    var_r30 = 101.5f * arg2 / REFRESH_RATE;
    espBankSet(arg0[arg1 + 5], var_r30 / 10);
    espBankSet(arg0[arg1 + 6], var_r30 % 10);
}

void fn_1_798(s32 arg0)
{
    lbl_1_bss_1EC = 0.0f;
    lbl_1_bss_1FC = lbl_1_bss_200;
    GWMGRecordSet(arg0, lbl_1_bss_1FC);
    fn_1_580(lbl_1_bss_1AC, 7, lbl_1_bss_200);
}

void fn_1_9EC(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        espDispOn(lbl_1_bss_1AC[i]);
    }
}

void fn_1_A40(void)
{
    float temp_f31;
    s32 i;

    if (0.0f <= lbl_1_bss_1EC) {
        lbl_1_bss_1EC += 16.0f;
        temp_f31 = 1.0 + 0.2f * sind(lbl_1_bss_1EC);
        for (i = 7; i <= 14; i++) {
            espScaleSet(lbl_1_bss_1AC[i], temp_f31, temp_f31);
        }
    }
}

void fn_1_B4C(float arg0, s32 arg1)
{
    float temp_f30;
    float temp_f31;
    s32 i;

    temp_f31 = 288.0f;
    temp_f30 = arg0;
    lbl_1_bss_1AC[15] = espEntry(arg1, 0, 0);
    espTPLvlSet(lbl_1_bss_1AC[15], 0.5f);
    espColorSet(lbl_1_bss_1AC[15], 0, 0, 0);
    espPosSet(lbl_1_bss_1AC[15], temp_f31, temp_f30);
    temp_f31 = 248.0f;
    temp_f30 = arg0 - 8.0f;
    lbl_1_bss_1AC[14] = espEntry(DATA_MAKE_NUM(DATADIR_MGCONST, 55), 0, 0);
    espPosSet(lbl_1_bss_1AC[14], temp_f31 - 18.0f, temp_f30);
    for (i = 7; i <= 13; i++) {
        lbl_1_bss_1AC[i] = espEntry(DATA_MAKE_NUM(DATADIR_MGCONST, 48), 0, 0);
        espPosSet(lbl_1_bss_1AC[i], temp_f31, temp_f30);
        temp_f31 += 16.0f;
    }
    fn_1_580(lbl_1_bss_1AC, 7, lbl_1_bss_1FC);
    temp_f31 = 248.0f;
    temp_f30 = arg0 + 8.0f;
    for (i = 0; i <= 6; i++) {
        lbl_1_bss_1AC[i] = espEntry(DATA_MAKE_NUM(DATADIR_MGCONST, 49), 0, 0);
        espPosSet(lbl_1_bss_1AC[i], temp_f31, temp_f30);
        temp_f31 += 16.0f;
    }
    fn_1_580(lbl_1_bss_1AC, 0, 0);
    for (i = 0; i < 16; i++) {
        espDrawNoSet(lbl_1_bss_1AC[i], 0);
        espDispOff(lbl_1_bss_1AC[i]);
        espAttrSet(lbl_1_bss_1AC[i], HUSPR_ATTR_NOANIM);
        espPriSet(lbl_1_bss_1AC[i], 0x80 + i);
    }
}

void fn_1_11F4(float arg0, Vec *arg1, Vec *arg2, Vec *arg3)
{
    float temp_f31;

    if (1.0f < arg0) {
        arg0 = 1.0f;
    }
    temp_f31 = sind(90.0f * arg0) * sind(90.0f * arg0);
    arg3->x = arg1->x + temp_f31 * (arg2->x - arg1->x);
    arg3->y = arg1->y + temp_f31 * (arg2->y - arg1->y);
    arg3->z = arg1->z + temp_f31 * (arg2->z - arg1->z);
}

void fn_1_1350(Vec *arg0, Vec *arg1, Vec *arg2)
{
    Hu3DCameraPosSetV(1, arg0, arg1, arg2);
    lbl_1_bss_22C = *arg0;
    lbl_1_bss_214 = *arg2;
}

s32 fn_1_13DC(float arg0, Vec *arg1)
{
    Vec sp18;
    Vec spC;

    fn_1_11F4(arg0, &lbl_1_bss_22C, &lbl_1_bss_220, &sp18);
    fn_1_11F4(arg0, &lbl_1_bss_214, &lbl_1_bss_208, &spC);
    Hu3DCameraPosSetV(1, &sp18, arg1, &spC);
    if (1.0f <= arg0) {
        return 1;
    }
    else {
        lbl_1_bss_1F0 = 1;
        return 0;
    }
}

void fn_1_1710(float arg0, Vec *arg1)
{
    Vec sp18;
    Vec spC;

    fn_1_11F4(arg0, &lbl_1_bss_22C, &lbl_1_bss_220, &sp18);
    fn_1_11F4(arg0, &lbl_1_bss_214, &lbl_1_bss_208, &spC);
    fn_1_1350(&sp18, arg1, &spC);
    lbl_1_bss_1F0 = 1;
}

void fn_1_1A60(Vec *arg0, s16 arg1, Vec *arg2)
{
    Mtx sp1C;
    Vec sp10;
    float temp_f30;
    float temp_f29;
    float temp_f28;
    float temp_f31;
    HU3DCAMERA *temp_r31;
    s32 i;

    for (i = 0; i < 16; i++) {
        if (arg1 & (1 << i)) {
            break;
        }
    }
    temp_r31 = &Hu3DCamera[i];
    MTXLookAt(sp1C, &temp_r31->pos, &temp_r31->up, &temp_r31->target);
    MTXMultVec(sp1C, arg0, &sp10);
    temp_f30 = sp10.z * (sind(temp_r31->fov / 2) / cosd(temp_r31->fov / 2)) * temp_r31->aspect;
    temp_f29 = sp10.z * (sind(temp_r31->fov / 2) / cosd(temp_r31->fov / 2));
    temp_f28 = 0.9f * temp_r31->viewportX;
    temp_f31 = 0.9f * temp_r31->viewportW;
    arg2->x = temp_f31 / 2 + sp10.x * ((temp_f31 / 2) / -temp_f30) + temp_f28;
    arg2->y = temp_r31->viewportH / 2 + sp10.y * ((temp_r31->viewportH / 2) / temp_f29) + temp_r31->viewportY;
    arg2->z = 0.0f;
}

void fn_1_1D18(s16 arg0, char *arg1, Vec *arg2)
{
    Mtx sp10;

    Hu3DModelObjMtxGet(arg0, arg1, sp10);
    arg2->x = sp10[0][3];
    arg2->y = sp10[1][3];
    arg2->z = sp10[2][3];
}

void fn_1_1D70(s16 arg0, char *arg1, Vec *arg2, Mtx arg3)
{
    Mtx spC;
    HU3DMODEL *var_r30;

    var_r30 = &Hu3DData[arg0];
    Hu3DModelObjMtxGet(arg0, arg1, spC);
    MTXConcat(var_r30->mtx, spC, spC);
    if (NULL != arg3) {
        MTXCopy(spC, arg3);
    }
    arg2->x = spC[0][3];
    arg2->y = spC[1][3];
    arg2->z = spC[2][3];
}

float fn_1_1E20(float arg0, float arg1, float arg2)
{
    float var_f31;
    float var_f30;

    var_f31 = fmod(arg1 - arg0, 360.0);
    if (0.0f > var_f31) {
        var_f31 += 360.0f;
    }
    if (180.0f < var_f31) {
        var_f31 -= 360.0f;
    }
    var_f30 = fmod(arg0 + var_f31 * arg2, 360.0);
    if (0.0f > var_f30) {
        var_f30 += 360.0f;
    }
    return var_f30;
}

void fn_1_1F24(s32 arg0)
{
    lbl_1_bss_1F4 = HuAudSeqPlay((s32)arg0);
}

void fn_1_1F58(s32 arg0)
{
    if (lbl_1_bss_1F4 >= 0) {
        if (arg0 < 0) {
            arg0 = 1000;
        }
        HuAudSeqFadeOut(lbl_1_bss_1F4, arg0);
    }
    lbl_1_bss_1F4 = -1;
}

void fn_1_1FC4(Vec *arg0, float *arg1, s32 arg2, s32 arg3)
{
    Vec sp18;
    float var_f28;
    s32 var_r30;

    sp18.x = 0.0f;
    sp18.y = 0.0f;
    sp18.z = 0.0f;
    sp18.x = arg2 / 4.0f;
    sp18.z = -(float)arg3 / 4.0f;
    var_r30 = 0;
    var_f28 = VECMagXZ(&sp18);
    if (0.5f <= var_f28) {
        if (10.0f <= var_f28) {
            sp18.x /= var_f28;
            sp18.z /= var_f28;
            var_f28 = 10.0f;
            sp18.x = 10.0f * sp18.x;
            sp18.z = 10.0f * sp18.z;
        }
        *arg1 = fn_1_1E20(*arg1, atan2d(sp18.x, sp18.z), 0.4f);
        if (8.0f <= var_f28) {
            var_r30 = 2;
        }
        else {
            var_r30 = 1;
        }
    }
    VECAdd((Vec *)&arg0, &sp18, (Vec *)&arg0);
}

typedef void (*PlayerOldHook)(omObjData *obj);
typedef Vec *(*PlayerOldPosHook)(omObjData *obj);

typedef struct work_playerold {
    omObjData *unk0;
    PlayerOldHook unk4;
    PlayerOldPosHook unk8;
    PlayerOldHook unkC;
    PlayerOldHook unk10;
    s32 *unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    s32 unk28;
    s32 unk2C;
    s32 unk30;
    s32 unk34;
    s32 unk38;
    s32 unk3C;
    s32 unk40;
    s32 unk44;
    s32 unk48;
    s32 unk4C;
    Vec *unk50;
    Vec unk54;
    float unk60;
    s32 unk64;
    Vec *unk68;
    Vec unk6C;
    Vec unk78;
    Vec unk84;
    Vec unk90;
    float unk9C;
    float unkA0;
    float unkA4;
    float unkA8;
    Vec unkAC;
    float unkB8;
    float unkBC;
    float unkC0;
} WorkPlayerOld;

typedef WorkPlayerOld *(*PlayerOldFind)(int no);

PlayerOldFind lbl_1_bss_A8;
float lbl_1_bss_A4;
OMOBJ *lbl_1_bss_A0;
OMOBJ *lbl_1_bss_9C;
/* v17z55 (Kyle): room for twice as many Bob-ombs in Bowser Mode */
#define M461_BOMB_MAX 40
OMOBJ *lbl_1_bss_4C[M461_BOMB_MAX];
int lbl_1_bss_48;
int lbl_1_bss_3C[3];
int lbl_1_bss_2C[4];
s32 lbl_1_bss_28;
s32 lbl_1_bss_24;
s32 lbl_1_bss_20;
float lbl_1_bss_1C;
BOOL lbl_1_bss_18;
BOOL lbl_1_bss_14;
s32 lbl_1_bss_10;
s32 lbl_1_bss_C;
float lbl_1_bss_8;
float lbl_1_bss_4;
float lbl_1_bss_0;

s16 lbl_1_data_0[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };

s32 lbl_1_data_10[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };

float lbl_1_data_30[10] = { 70, 70, 70, 70, 70, 70, 70, 70, 70, 100 };

float lbl_1_data_58[10] = { 150, 170, 190, 170, 160, 150, 180, 200, 150, 200 };

void fn_1_23B4(WorkPlayerOld *player)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        if (player->unk44 == player->unk14[i]) {
            player->unk40 = lbl_1_data_10[i];
            return;
        }
    }
    player->unk40 = -1;
}

void fn_1_2418(float *minDist, s32 *state, s32 stateNew, Vec *posA, float aYOfs, Vec *posB, float bYOfs)
{
    Vec pointA = *posA;
    Vec pointB = *posB;
    float dist;
    pointA.y += aYOfs;
    pointB.y += bYOfs;
    dist = VECDistance(&pointA, &pointB);
    if (*minDist > dist) {
        *minDist = dist;
        *state = stateNew;
    }
}

void fn_1_24F8(WorkPlayerOld *player1, WorkPlayerOld *player2, float *minDist, s32 *state)
{
    *minDist = 10 * (player1->unkBC + player2->unkBC);
    fn_1_2418(minDist, state, 0, &player1->unk6C, player1->unkBC, &player2->unk6C, player2->unkBC);
    fn_1_2418(minDist, state, 1, &player1->unk6C, player1->unkC0 - player1->unkBC, &player2->unk6C, player2->unkC0 - player2->unkBC);
    fn_1_2418(minDist, state, 2, &player1->unk6C, player1->unkBC, &player2->unk6C, player2->unkC0 - player2->unkBC);
    fn_1_2418(minDist, state, 3, &player1->unk6C, player1->unkC0 - player1->unkBC, &player2->unk6C, player2->unkBC);
}

s32 fn_1_2824(WorkPlayerOld *player, WorkPlayerOld *player2)
{
    Vec dir;
    Vec dir2;
    float dist;

    player->unk3C |= 0x1;
    player->unk90.x = player->unk20 / 4.0f;
    player->unk90.z = -(float)player->unk24 / 4.0f;
    if (player->unk90.x != 0.0f || player->unk90.z != 0.0f) {
#ifdef NON_MATCHING
        return (s32)(uintptr_t)player;
#else
        return;
#endif
    }
    VECSubtract(&player->unk6C, &player2->unk6C, &dir);
    dist = VECMagXZ(&dir);
    if (0.0f == dist) {
        dir.x = 0;
        dir.z = -1;
    }
    else {
        dir.x /= dist;
        dir.z /= dist;
    }
    VECSubtract(&player->unk6C, &player->unk78, &dir2);
    dist = VECMagXZ(&dir2);
    if (5 > dist) {
        dist = 5;
    }
    player->unk90.x = dir.x * dist;
    player->unk90.z = dir.z * dist;
}

void fn_1_2BD0(WorkPlayerOld *player, float arg1, float arg2)
{
    player->unk38 = 1;
    player->unk84.y = arg1;
    player->unkA4 = arg2;
    if (player->unk3C & 0x2) {
        player->unk3C &= ~0x2;
    }
}

void fn_1_2C00(PlayerOldFind find, float yDist)
{
    lbl_1_bss_A8 = find;
    lbl_1_bss_A4 = yDist;
}

void fn_1_2C1C(WorkPlayerOld *player, omObjData *obj, s32 arg2, s32 arg3, s32 *arg4, s32 arg5, Vec *pos, float arg7)
{
    player->unk0 = obj;
    player->unk18 = arg2;
    player->unk1C = arg3;
    player->unk14 = arg4;
    player->unk4 = NULL;
    player->unk8 = NULL;
    player->unkC = NULL;
    player->unk10 = NULL;
    player->unk50 = NULL;
    player->unk64 = 0;
    player->unk68 = 0;
    player->unk38 = 0;
    player->unk3C = 0;
    player->unk44 = arg5;
    player->unk48 = 0;
    player->unk4C = 0;
    fn_1_23B4(player);
    player->unk9C = arg7;
    player->unk6C = *pos;
    player->unk78 = *pos;
    player->unk84.x = 0;
    player->unk84.y = 0;
    player->unk84.z = 0;
    player->unkB8 = 1;
    player->unkA8 = 0;
    player->unkBC = lbl_1_data_30[player->unk1C];
    player->unkC0 = lbl_1_data_58[player->unk1C];
}

void fn_1_2DA8(WorkPlayerOld *player, PlayerOldHook func)
{
    player->unk4 = func;
}

void fn_1_2DB0(WorkPlayerOld *player, PlayerOldPosHook func)
{
    player->unk8 = func;
}

void fn_1_2DB8(WorkPlayerOld *player, PlayerOldHook func)
{
    player->unkC = func;
}

void fn_1_2DC0(WorkPlayerOld *player, PlayerOldHook func)
{
    player->unk10 = func;
}

void fn_1_2DC8(WorkPlayerOld *player, s32 count, Vec *data)
{
    player->unk64 = count;
    player->unk68 = data;
}

void fn_1_2DD4(WorkPlayerOld *player)
{
    omSetTra(player->unk0, player->unk6C.x, player->unk6C.y, player->unk6C.z);
    omSetRot(player->unk0, 0.0f, player->unk9C, 0.0f);
}

void fn_1_2E34(WorkPlayerOld *player)
{
    BOOL addTime;
    s32 i;
    player->unk3C &= ~0x100;
    if (player->unk3C & 0x8) {
        return;
    }
    if (NULL == lbl_1_bss_A8) {
        return;
    }
    addTime = FALSE;
    for (i = 0; i < 4; i++) {
        WorkPlayerOld *player2 = lbl_1_bss_A8(i);
        BOOL fixPos;
        float minDist;
        s32 state;
        if (player == player2) {
            continue;
        }
        if (player2->unk3C & 0x8) {
            continue;
        }
        fixPos = FALSE;
        fn_1_24F8(player, player2, &minDist, &state);
        if (minDist < player->unkBC + player2->unkBC) {
            if (state < 2) {
                fixPos = TRUE;
                if (player->unk38 == 1) {
                    fn_1_2824(player, player2);
                }
            }
            else {
                if (state == 2 && player->unk38 == 1) {
                    fn_1_2824(player, player2);
                    player->unk3C |= 0x100;
                    player->unkA4 = 0;
                    if (!(player2->unk3C & 0x100)) {
                        player->unk84.y = (VERSION_PAL) ? 32.120003f : 26.766666f;
                    }
                }
                if (state == 3) {
                    fixPos = TRUE;
                    if (player->unk38 == 1) {
                        if (0.0f < player->unk84.y) {
                            player->unk84.y = 0.0f;
                        }
                        player->unkA4 = 0;
                    }
                }
            }
        }
        if (fixPos) {
            Vec dir;
            addTime = TRUE;
            VECSubtract(&player->unk6C, &player2->unk6C, &dir);
            if (0.0f == minDist) {
                dir.x = 0;
                dir.z = -1;
            }
            else {
                dir.x /= minDist;
                dir.z /= minDist;
            }
            player->unk6C.x = player2->unk6C.x + (dir.x * (player->unkBC + player2->unkBC));
            player->unk6C.z = player2->unk6C.z + (dir.z * (player->unkBC + player2->unkBC));
        }
    }
    if (addTime) {
        player->unk4C++;
    }
    else {
        player->unk4C = 0;
    }
}

float fn_1_39C4(WorkPlayerOld *player, float arg2)
{
    Vec *pos;
    s32 i;
    AddX = 0;
    AddZ = 0;
    if (NULL != player->unk68) {
        for (pos = player->unk68, i = 0; i < player->unk64; i++, pos += 2) {
            int num = 0;
            if (pos[0].x == pos[1].x || pos[0].x > player->unk6C.x || pos[1].x < player->unk6C.x) {
                num++;
            }
            if (pos[0].y == pos[1].y || pos[0].y > player->unk6C.y || pos[1].y < player->unk6C.y) {
                num++;
            }
            if (pos[0].z == pos[1].z || pos[0].z > player->unk6C.z || pos[1].z < player->unk6C.z) {
                num++;
            }
            if (num == 3) {
                if (pos[0].x != pos[1].x) {
                    if (pos[0].x > player->unk6C.x) {
                        player->unk6C.x = pos[0].x + player->unkBC;
                    }
                    if (pos[1].x < player->unk6C.x) {
                        player->unk6C.x = pos[1].x - player->unkBC;
                    }
                }
                if (pos[0].y != pos[1].y) {
                    if (pos[0].y > player->unk6C.y) {
                        player->unk6C.y = pos[0].y;
                    }
                    if (pos[1].y < player->unk6C.y) {
                        player->unk6C.y = pos[1].y;
                    }
                }
                if (pos[0].z != pos[1].z) {
                    if (pos[0].z > player->unk6C.z) {
                        player->unk6C.z = pos[0].z + player->unkBC;
                    }
                    if (pos[1].z < player->unk6C.z) {
                        player->unk6C.z = pos[1].z - player->unkBC;
                    }
                }
            }
        }
    }
    return ABS(AddX) + ABS(AddZ);
}

void fn_1_3C74(WorkPlayerOld *player, s32 *state, u32 *motAttr)
{
    *motAttr = HU3D_MOTATTR_LOOP;
    *state = 0;
    if (0.5f <= player->unkA0) {
        if (7.0f <= player->unkA0) {
            *state = 2;
        }
        else {
            *state = 1;
        }
    }

    if (player->unk14[3] >= 0 && (player->unk28 & 0x100)) {
        fn_1_2BD0(player, (VERSION_PAL) ? 32.120003f : 26.766666f, 1.0f);
        *motAttr = HU3D_MOTATTR_NONE;
        *state = 3;
    }
}

void fn_1_3D4C(WorkPlayerOld *player, s32 *state, u32 *motAttr)
{
    if (0.0f < player->unkA4) {
        if (player->unk2C & 0x100) {
            player->unkA4++;
            if (4.0f < player->unkA4) {
                player->unkA4 = 0;
            }
            else {
                player->unk84.y += 219.0f / REFRESH_RATE_F;
            }
        }
        else {
            player->unkA4 = 0;
        }
    }
    player->unk84.y += -146.0f / REFRESH_RATE_F;
    if (player->unk14[5] >= 0 && (player->unk28 & 0x140)) {
        player->unk38 = 3;
        player->unk84.y = 0.0f;
        player->unk3C &= ~0x3;
        player->unk3C |= 0x4;
        *motAttr = HU3D_MOTATTR_NONE;
        *state = 5;
    }
}

void fn_1_3E60(WorkPlayerOld *player, s32 *state, u32 *motAttr)
{
    if ((player->unk3C & 0x1000) || Hu3DMotionEndCheck(player->unk0->model[0])) {
        player->unk3C &= ~0x3;
        if (player->unk40 == 6) {
            player->unk38 = 4;
            *motAttr = HU3D_MOTATTR_NONE;
            *state = 7;
        }
        else {
            player->unk38 = 0;
            *motAttr = HU3D_MOTATTR_LOOP;
            *state = 0;
        }
    }
}

void fn_1_3F18(WorkPlayerOld *player, s32 *state, u32 *motAttr)
{
    if (Hu3DMotionShiftIDGet(player->unk0->model[0]) < 0 && Hu3DMotionEndCheck(player->unk0->model[0])) {
        fn_1_2BD0(player, 0.0f, 0.0f);
    }
}

void fn_1_3FB8(WorkPlayerOld *player, s32 *state, u32 *motAttr)
{
    if (Hu3DMotionShiftIDGet(player->unk0->model[0]) < 0 && Hu3DMotionEndCheck(player->unk0->model[0])) {
        player->unk3C &= ~0x4;
        player->unk38 = 0;
        *motAttr = HU3D_MOTATTR_LOOP;
        *state = 0;
    }
}

void fn_1_4054(WorkPlayerOld *player)
{
    u32 motAttr = HU3D_MOTATTR_NONE;
    s32 state = -1;
    float temp_f28;
    float temp_f23;
    float temp_f22;
    Vec *pos;
    BOOL temp_r27;
    if (player->unk3C & 0x1) {
        player->unk84.x = player->unk90.x;
        player->unk84.z = player->unk90.z;
    }
    else {
        player->unk84.x = player->unk20 / 4.0f;
        player->unk84.z = -(float)player->unk24 / 4.0f;
        if (player->unk38 == 1 && 0.0f == player->unk84.x && 0.0f == player->unk84.z) {
            player->unk84.x = 0.98f * (player->unk6C.x - player->unk78.x);
            player->unk84.z = 0.98f * (player->unk6C.z - player->unk78.z);
        }
        if (player->unk3C & 0x14) {
            player->unk84.x = 0;
            player->unk84.z = 0;
            player->unk28 = 0;
        }
    }
    player->unk78 = player->unk6C;
    player->unkA0 = VECMagXZ(&player->unk84);
    if (0.5f <= player->unkA0) {
        if (10.0f <= player->unkA0) {
            player->unk84.x /= player->unkA0;
            player->unk84.z /= player->unkA0;
            player->unkA0 = 10;
            player->unk84.x = 10 * player->unk84.x;
            player->unk84.z = 10 * player->unk84.z;
        }
    }
    else {
        player->unk84.x = 0;
        player->unk84.z = 0;
        player->unkA0 = 0;
    }
    player->unk84.x *= player->unkB8;
    player->unk84.z *= player->unkB8;
    player->unkA0 *= player->unkB8;
    if (player->unk3C & 0x800) {
        player->unk28 |= 0x100;
        player->unk2C |= 0x100;
        if (player->unk38 == 1) {
            if (0.0f == player->unkA4) {
                player->unk3C &= ~0x800;
            }
        }
    }
    switch (player->unk38) {
        case 0:
            fn_1_3C74(player, &state, &motAttr);
            break;

        case 1:
            fn_1_3D4C(player, &state, &motAttr);
            break;

        case 2:
            fn_1_3E60(player, &state, &motAttr);
            break;

        case 3:
            fn_1_3F18(player, &state, &motAttr);
            break;

        case 4:
            fn_1_3FB8(player, &state, &motAttr);
            break;

        default:
            OSReport("*** player action error(%d)!!\n", player->unk38);
            break;
    }
    if (player->unk3C & 0x2000) {
        player->unk84.y = 0;
    }
    temp_f28 = 0;
    if (50.0f < ABS(player->unk84.y)) {
        player->unk84.y = 50.0f * ((0.0f > player->unk84.y) ? -1 : 1);
    }
    if (player->unk3C & 0x2) {
        Mtx rotMtx;
        MTXRotDeg(rotMtx, 'y', player->unk50[2].x - player->unk60);
        MTXMultVec(rotMtx, &player->unk54, &player->unk54);
        VECAdd(&player->unk54, &player->unk50[0], &player->unk6C);
        player->unk9C += player->unk50[2].x - player->unk60;
    }
    temp_f22 = player->unk6C.y;
    VECAdd(&player->unk6C, &player->unk84, &player->unk6C);
    if ((player->unk3C & 0x1) == 0 && (0.0f != player->unk84.x || 0.0f != player->unk84.z)) {
        player->unk9C = fn_1_1E20(player->unk9C, atan2d(player->unk84.x, player->unk84.z), 0.4f * player->unkB8);
    }
    temp_f28 += fn_1_39C4(player, temp_f22);
    if (nMap == 0) {
        player->unkA8 = lbl_1_bss_A4;
    }
    else {
        player->unkA8 = MapPos(player->unk6C.x, player->unk6C.y, player->unk6C.z, player->unkC0, &player->unkAC);
    }
    temp_r27 = FALSE;
    if (NULL != player->unk8) {
        pos = player->unk8(player->unk0);
        if (NULL != pos) {
            if (player->unkA8 < pos[1].y) {
                temp_r27 = TRUE;
                player->unk50 = pos;
                player->unkA8 = pos[1].y;
            }
        }
    }
    if (!temp_r27 && (player->unk3C & 0x2)) {
        player->unk3C &= ~0x2;
    }
    if (player->unk38 == 1 && player->unkA8 >= player->unk6C.y) {
        player->unk38 = 2;
        player->unk3C &= ~0x3;
        player->unk6C.y = player->unkA8;
        player->unk84.y = 0;
        motAttr = HU3D_MOTATTR_NONE;
        state = 4;
        if (player->unk40 == 5) {
            state = 6;
            if (NULL != player->unk10) {
                player->unk10(player->unk0);
            }
            if (player->unk18 < 4) {
                omVibrate(player->unk18, 12, 4, 2);
            }
        }
        if (player->unk3C & 0x200) {
            state = -1;
            if (NULL != player->unkC) {
                player->unkC(player->unk0);
            }
        }
        if (temp_r27) {
            player->unk3C |= 0x2;
        }
    }
    temp_f23 = player->unk6C.y - player->unkA8;
    if (player->unk38 == 0 && 10.0f < temp_f23) {
        if (!(player->unk3C & 0x2000) && (player->unk3C & 0x400)) {
            player->unk3C |= 0x800;
        }
    }
    else if (temp_r27) {
        if (!(player->unk3C & 0x2)) {
            player->unk6C.y = player->unkA8;
            player->unk3C |= 0x2;
        }
    }
    fn_1_2E34(player);
    if (NULL != player->unk4) {
        player->unk4(player->unk0);
    }
    temp_f28 += fn_1_39C4(player, player->unk6C.y);
    if (player->unk3C & 0x2) {
        player->unk60 = player->unk50[2].x;
        VECSubtract(&player->unk6C, &player->unk50[0], &player->unk54);
    }
    if (0.0f != temp_f28) {
        player->unk48++;
    }
    else {
        player->unk48 = 0;
    }
    if (state >= 0 && player->unk40 != state) {
        player->unk40 = state;
        player->unk44 = player->unk14[player->unk40];
        if (player->unk44 >= 0 && !(player->unk3C & 0x20)) {
            Hu3DMotionShiftSet(player->unk0->model[0], player->unk0->motion[player->unk44], 0, 8, motAttr);
        }
    }
}

void fn_1_4E1C(WorkPlayerOld *player, s32 motNo)
{
    s32 i;
    player->unk44 = motNo;
    player->unk38 = 0;
    player->unk3C &= 0x1400;
    player->unk78 = player->unk6C;
    player->unk84.x = 0;
    player->unk84.y = 0;
    player->unk84.z = 0;
    fn_1_23B4(player);
    if (player->unk40 == 3) {
        Hu3DModelAttrReset(player->unk0->model[0], HU3D_MOTATTR_LOOP | HU3D_MOTATTR_PAUSE);
        Hu3DMotionSet(player->unk0->model[0], player->unk0->motion[player->unk44]);
        Hu3DMotionTimeSet(player->unk0->model[0], Hu3DMotionMaxTimeGet(player->unk0->model[0]) - 1);
    }
    else if (player->unk40 == 5) {
        player->unk38 = 3;
        player->unk3C |= 0x4;
        Hu3DModelAttrReset(player->unk0->model[0], HU3D_MOTATTR_LOOP | HU3D_MOTATTR_PAUSE);
        Hu3DMotionSet(player->unk0->model[0], player->unk0->motion[player->unk44]);
        Hu3DMotionTimeSet(player->unk0->model[0], Hu3DMotionMaxTimeGet(player->unk0->model[0]) - 1);
    }
    else {
        Hu3DModelAttrReset(player->unk0->model[0], HU3D_MOTATTR_PAUSE);
        Hu3DMotionShiftSet(player->unk0->model[0], player->unk0->motion[player->unk44], 0, 8, HU3D_MOTATTR_LOOP);
    }
}

void fn_1_506C(WorkPlayerOld *player, s32 attr)
{
    player->unk3C |= attr;
}

void fn_1_507C(WorkPlayerOld *player, s32 attr)
{
    player->unk3C &= ~attr;
}

#ifdef __MWERKS__
#include "src/REL/executor.c"
#endif

Vec lbl_1_data_A0 = { 0, 600, 600 };
Vec lbl_1_data_AC = { 0, 1, 0 };
Vec lbl_1_data_B8 = { 0, 100, 0 };

Vec lbl_1_data_C4 = { 0, 2300, 2200 };
Vec lbl_1_data_D0 = { 0, 1, 0 };
Vec lbl_1_data_DC = { 0, 0, 0 };

Vec lbl_1_data_E8 = { -1500, 4000, 1500 };
Vec lbl_1_data_F4 = { 1.5, -4, -1.5 };
GXColor lbl_1_data_100 = { 255, 255, 255, 255 };

Vec lbl_1_data_104 = { -1500, 4000, 1500 };
Vec lbl_1_data_110 = { 0, 0, 0 };
Vec lbl_1_data_11C = { 0, 1, 0 };

s32 lbl_1_data_128[8][5] = {
    DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x00),
    DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x02),
    DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x03),
    DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x14),
    DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x17),
    DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x00),
    DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x02),
    DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x03),
    DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x14),
    DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x17),
    DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x00),
    DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x02),
    DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x03),
    DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x14),
    DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x17),
    DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x00),
    DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x02),
    DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x03),
    DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x14),
    DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x17),
    DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x00),
    DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x02),
    DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x03),
    DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x14),
    DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x17),
    DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x00),
    DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x02),
    DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x03),
    DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x14),
    DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x17),
    DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x00),
    DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x02),
    DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x03),
    DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x14),
    DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x17),
    DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x00),
    DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x02),
    DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x03),
    DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x14),
    DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x17),
};

s32 lbl_1_data_1C8[3] = { DATA_MAKE_NUM(DATADIR_M461, 0x02), DATA_MAKE_NUM(DATADIR_M461, 0x03), DATA_MAKE_NUM(DATADIR_M461, 0x08) };

s32 lbl_1_data_1D4[4]
    = { DATA_MAKE_NUM(DATADIR_M461, 0x04), DATA_MAKE_NUM(DATADIR_M461, 0x05), DATA_MAKE_NUM(DATADIR_M461, 0x06), DATA_MAKE_NUM(DATADIR_M461, 0x07) };

float lbl_1_data_1E4[3] = { 0.3f, 0.5f, 0.9f };

float lbl_1_data_1F0[10][2] = {
    0, 60,
    31 * REFRESH_RATE_F, 60,
    61 * REFRESH_RATE_F, 50,
    91 * REFRESH_RATE_F, 50,
    121 * REFRESH_RATE_F, 40,
    151 * REFRESH_RATE_F, 40,
    181 * REFRESH_RATE_F, 30,
    211 * REFRESH_RATE_F, 20,
    241 * REFRESH_RATE_F, 10,
    -1, 10
};

Vec lbl_1_data_240[3] = { { 0, 0, 2800 }, { 2800, 0, 0 }, { -2800, 0, 0 } };

s32 lbl_1_data_264[3] = { 70, 30, 0 };

typedef struct data270_struct {
    Vec unk0;
    float unkC;
} Data270Struct;

Data270Struct lbl_1_data_270[8] = { { { 200, 0, 1400 }, 180 }, { { -200, 0, 1400 }, 180 }, { { 200, 0, -1400 }, 0 }, { { -200, 0, -1400 }, 0 },
    { { 1400, 0, 200 }, 270 }, { { 1400, 0, -200 }, 270 }, { { -1400, 0, 200 }, 90 }, { { -1400, 0, -200 }, 90 } };

Vec lbl_1_data_2F0[4] = { { 600, 0, 600 }, { 600, 0, -600 }, { -600, 0, 600 }, { -600, 0, -600 } };

void fn_1_512C(void)
{
    if (HuPadBtn[0] & PAD_BUTTON_X) {
        lbl_1_bss_200 = REFRESH_RATE * 600 - 1;
    }
    print8(24, 32, 1.5f, "COUNT:%d MODE:%d MES:%d %d/%d %02x", lbl_1_bss_204, lbl_1_bss_A0->work[0], lbl_1_bss_1FA, lbl_1_bss_20, lbl_1_bss_24,
        lbl_1_bss_28);
    print8(24, 48, 1.5f, "%f %f %f", lbl_1_bss_0, lbl_1_bss_8, lbl_1_bss_4);
    print8(24, 64, 1.5f, "%x %x", HuMemHeapSizeGet(HEAP_SYSTEM) - HuMemUsedMallocSizeGet(HEAP_SYSTEM),
        HuMemHeapSizeGet(HEAP_DATA) - HuMemUsedMallocSizeGet(HEAP_DATA));
    lbl_1_bss_4 -= HuPadSubStkX[0] / 59.0f;
    lbl_1_bss_8 -= 4.0f * (HuPadSubStkY[0] / 59.0f);
    lbl_1_bss_0 -= (HuPadTrigL[0] / 150.0f) * 4.0f;
    lbl_1_bss_0 += (HuPadTrigR[0] / 150.0f) * 4.0f;
}

typedef struct work_player {
    Vec unk0;
    Vec unkC;
    Vec unk18;
    Vec unk24;
    Vec unk30;
    Vec unk3C;
    float unk48;
    s32 unk4C;
    s32 unk50;
    s32 unk54;
    s32 unk58;
    s32 unk5C;
    s32 unk60;
} WorkPlayer;

typedef struct work_bomhei {
    Vec unk0;
    Vec unkC;
    Vec unk18;
    float unk24;
    s32 unk28;
    s32 unk2C;
    s32 unk30;
    s32 unk34;
} WorkBomhei;

/* v17z25: Bob-omb X-ing in Bowser Mode. All 4 heroes dodge together; a
 * hero caught in a blast flies off and is out. The heroes win if 1 or
 * more last M461_SECONDS. Bowser stands on the back left street corner.
 * v17z55 (Kyle's controls): L / R (or D-pad left / right) pick who the
 * chasing Bob-ombs go after. A sends Bowser's own big Bob-omb, which he
 * steers with the stick; A again blows it up. B lights every fuse (twice a
 * game). X sends a walker Bob-omb, Y a runner. The app has the same buttons
 * (live slots: 0 target, 1 big bomb / blow up, 2 fuses, 3 walker, 4
 * runner counters, 5 steer direction 0-7 or 0xFF). */
void fn_1_75B0(WorkBomhei *bomhei, OMOBJ *obj);
void fn_1_956C(Vec *pos, float rotY, s32 type, s32 mode, s32 time);
#define M461_SECONDS 60
#define M461_FUSES 2
#define M461_WALK_WAIT (1 * REFRESH_RATE)   /* X: walker Bob-omb */
#define M461_RUN_WAIT (2 * REFRESH_RATE)    /* Y: runner Bob-omb */
#define M461_BIG_WAIT (2 * REFRESH_RATE)    /* after the big one is gone */
#define M461_BIG_FUSE (8 * REFRESH_RATE)    /* it blows up by itself after this */
#define M461_BIG_POP 12                     /* frames from A (blow up) to the blast */
#define M461_BIG_SPEED 11.0f                /* heroes run at 10, walkers 3, runners 9 */
#define M461_BIG_SCALE 1.35f
#define M461_BIG_BLAST 240.0f               /* the others blast 200 */
#define M461_BOWSER_SCALE 1.5f
#define M461_BOWSER_X -680.0f               /* v17z55: on the back left street corner (was -1050) */
#define M461_BOWSER_Z -680.0f
static s32 m461Bowser;
static OMOBJ *m461Players[4];
static s32 m461Hit[4];
static s32 m461Out;        /* bit per GWPlayer index: blasted */
static s32 m461Target = -1;
static s32 m461Fuses;
static s32 m461WalkWait, m461RunWait, m461BigWait;
static OMOBJ *m461Big;     /* Bowser's big Bob-omb, until it is gone */
static OMOBJ *m461LastSpawn;
static s32 m461App[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
static s32 m461AppUsed;    /* the app sent something: no Bowser AI */
static s32 m461AppIdle;    /* QA3: frames since the app last sent something */
#define M461_APP_GONE (12 * 60) /* this long without a word (and no controller): the computer takes over again */
static float m461SteerX, m461SteerY; /* stick -72..72, up = + */
static s32 m461AiWalk, m461AiRun, m461AiBig, m461AiFuse;
static s16 m461BowserMdl = -1;
static s16 m461BowserMot[3] = { -1, -1, -1 }; /* idle, laugh, fire */
static s32 m461BowserMotCur;
static s16 m461Win = -1;
static s32 m461WinTime;

static void M461BowserMotion(s32 which)
{
    if (m461BowserMdl == -1 || m461BowserMot[which] == -1) {
        return;
    }
    Hu3DMotionShiftSet(m461BowserMdl, m461BowserMot[which], 0.0f, 8.0f, which == 0 ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
    m461BowserMotCur = which;
}

static void M461BowserCreate(void)
{
    /* DATADIR_BKOOPA 7 is Bowser as m418 loads him; motions 8 idle, 11
     * laugh, 13 fire breath */
    m461BowserMdl = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_BKOOPA, 7));
    if (m461BowserMdl == -1) {
        return;
    }
    m461BowserMot[0] = Hu3DJointMotionFile(m461BowserMdl, DATA_MAKE_NUM(DATADIR_BKOOPA, 8));
    m461BowserMot[1] = Hu3DJointMotionFile(m461BowserMdl, DATA_MAKE_NUM(DATADIR_BKOOPA, 11));
    m461BowserMot[2] = Hu3DJointMotionFile(m461BowserMdl, DATA_MAKE_NUM(DATADIR_BKOOPA, 13));
    Hu3DMotionSet(m461BowserMdl, m461BowserMot[0]);
    Hu3DModelAttrSet(m461BowserMdl, HU3D_MOTATTR_LOOP);
    m461BowserMotCur = 0;
    Hu3DModelPosSet(m461BowserMdl, M461_BOWSER_X, 0.0f, M461_BOWSER_Z);
    Hu3DModelRotSet(m461BowserMdl, 0.0f, 45.0f, 0.0f); /* facing the middle */
    Hu3DModelScaleSet(m461BowserMdl, M461_BOWSER_SCALE, M461_BOWSER_SCALE, M461_BOWSER_SCALE);
    Hu3DModelLayerSet(m461BowserMdl, 2);
    Hu3DModelShadowSet(m461BowserMdl);
}

static s16 M461Text(const char *text)
{
    static char buf[200]; /* QA8: static, the window draws it a frame later */
    float size[2];
    s16 win;

    BowserModeText(buf, text, sizeof(buf));
    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(buf));
    win = HuWinCreate(-10000.0f, 330.0f, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, PPC_MES_PTR(buf));
    return win;
}

static s32 M461Alive(s32 i)
{
    return m461Players[i] != NULL && m461Players[i]->data != NULL && !(m461Out & (1 << i)) && !m461Hit[i];
}

/* the hero a chasing Bob-omb goes after: Bowser's pick, else the nearest */
static Vec *M461TargetPos(Vec *from)
{
    static Vec zero = { 0.0f, 0.0f, 0.0f };
    Vec *best = &zero;
    float d, bestD = 1e9f;
    s32 i;

    if (!m461Bowser) {
        return &((WorkPlayer *)lbl_1_bss_9C->data)->unk0;
    }
    if (m461Target >= 0 && M461Alive(m461Target)) {
        return &((WorkPlayer *)m461Players[m461Target]->data)->unk0;
    }
    for (i = 0; i < 4; i++) {
        if (M461Alive(i)) {
            d = VECDistance(from, &((WorkPlayer *)m461Players[i]->data)->unk0);
            if (d < bestD) {
                bestD = d;
                best = &((WorkPlayer *)m461Players[i]->data)->unk0;
            }
        }
    }
    return best;
}

/* a COM hero (v17z27, Kyle: the COMs didn't know how to play).
 * A lit Bob-omb blasts everything within 200, so a lit or blasting one is
 * the first thing to run from, at full speed, sideways along a wall if a
 * wall is behind. Walking Bob-ombs (Bowser's chasers most of all) are kept
 * at a distance so they don't light up next to the hero. Otherwise the
 * hero keeps to open ground away from the walls and the other heroes.
 * Weaker COMs see lit Bob-ombs later and react a little late. */
static s32 m461ComWait[4];
static float m461ComX[4], m461ComZ[4];

static void M461ComStick(WorkPlayer *player, s32 idx)
{
    float vx, vz, dx, dz, d, w, r, px, pz, mag;
    s32 i, diff, danger;

    diff = GWPlayerCfg[idx].diff & 3;
    px = player->unk0.x;
    pz = player->unk0.z;
    if (m461ComWait[idx] > 0) {
        /* still reacting: keep the last direction */
        m461ComWait[idx]--;
        player->unk4C = (s32)m461ComX[idx];
        player->unk50 = (s32)m461ComZ[idx];
        return;
    }
    vx = 0.0f;
    vz = 0.0f;
    danger = 0;
    for (i = 0; i < M461_BOMB_MAX; i++) {
        WorkBomhei *b;
        if (lbl_1_bss_4C[i] == NULL) {
            continue;
        }
        b = lbl_1_bss_4C[i]->data;
        if (b == NULL || b->unk34 == 3005) {
            continue;
        }
        dx = px - b->unk0.x;
        dz = pz - b->unk0.z;
        d = sqrtf(dx * dx + dz * dz);
        if (d < 1.0f) {
            dx = 1.0f;
            dz = 0.0f;
            d = 1.0f;
        }
        if (b->unk34 == 3003 || b->unk34 == 3004) {
            w = 280.0f + 30.0f * diff; /* the blast is 200 */
            if (lbl_1_bss_4C[i] == m461Big) {
                w += M461_BIG_BLAST - 200.0f;
            }
            if (d < w) {
                vx += (dx / d) * (1.0f + 4.0f * (w - d) / w);
                vz += (dz / d) * (1.0f + 4.0f * (w - d) / w);
                danger = 1;
            }
        }
        else {
            w = (b->unk30 != 0) ? 260.0f : 180.0f; /* chasers come at you */
            if (lbl_1_bss_4C[i] == m461Big) {
                w = 340.0f; /* Bowser's big one: keep well away */
            }
            if (d < w) {
                vx += (dx / d) * (w - d) / w * 1.5f;
                vz += (dz / d) * (w - d) / w * 1.5f;
            }
        }
    }
    /* the other heroes: a little room (a blast takes everyone near) */
    for (i = 0; i < 4; i++) {
        WorkPlayer *o;
        if (i == idx || !M461Alive(i)) {
            continue;
        }
        o = m461Players[i]->data;
        dx = px - o->unk0.x;
        dz = pz - o->unk0.z;
        d = sqrtf(dx * dx + dz * dz);
        if (d > 1.0f && d < 200.0f) {
            vx += (dx / d) * (200.0f - d) / 200.0f * 0.4f;
            vz += (dz / d) * (200.0f - d) / 200.0f * 0.4f;
        }
    }
    /* the walls: the floor is an octagon, about 630 to a side */
    r = sqrtf(px * px + pz * pz);
    if (r > 380.0f) {
        w = (r - 380.0f) / 200.0f * (danger ? 2.0f : 1.0f);
        vx -= px / r * w;
        vz -= pz / r * w;
        if (danger && r > 480.0f) {
            /* cornered: slide along the wall instead of into it */
            float t = vx * (-pz / r) + vz * (px / r);
            float s = (t >= 0.0f) ? 1.0f : -1.0f;
            vx += -pz / r * s * 1.5f;
            vz += px / r * s * 1.5f;
        }
    }
    mag = sqrtf(vx * vx + vz * vz);
    if (danger || mag > 0.35f) {
        /* run: full speed (stick 40 is the top speed) */
        if (mag > 0.001f) {
            vx = vx / mag * 40.0f;
            vz = vz / mag * 40.0f;
        }
    }
    else if (r > 120.0f) {
        /* nothing close: walk back toward the open middle */
        vx = -px / r * 22.0f + vx * 20.0f;
        vz = -pz / r * 22.0f + vz * 20.0f;
    }
    else {
        vx *= 20.0f;
        vz *= 20.0f;
    }
    m461ComX[idx] = vx;
    m461ComZ[idx] = -vz;
    if (danger) {
        /* weaker COMs commit to a direction a little longer */
        m461ComWait[idx] = (3 - diff) * 3 + frandmod(3);
    }
    player->unk4C = (s32)m461ComX[idx];
    player->unk50 = (s32)m461ComZ[idx];
}

/* v17z55: Bowser sends a Bob-omb (X walker type 0, Y runner type 2).
 * v17z56 (Kyle: X and Y did nothing): they used to walk in from a street
 * gate, off screen, and took about 4 seconds to show up, so a press looked
 * like nothing. Now they pop out of Bowser's corner at once, spread along
 * its edge, already in the square, and Bowser laughs. */
static s32 M461SendBomb(s32 type)
{
    Vec pos;
    float t;
    WorkBomhei *b;

    if (lbl_1_bss_20 >= M461_BOMB_MAX) {
        return 0;
    }
    t = frandf() * 300.0f - 150.0f;
    pos.x = -470.0f + t * 0.7071f;
    pos.y = 0.0f;
    pos.z = -470.0f - t * 0.7071f;
    m461LastSpawn = NULL;
    fn_1_956C(&pos, 45.0f, type, 3002, -1);
    if (m461LastSpawn != NULL && m461LastSpawn->data != NULL) {
        b = m461LastSpawn->data;
        b->unkC.z = 45.0f + frandf() * 60.0f - 30.0f; /* a walker heads out into the square first */
        b->unk18.z = REFRESH_RATE;
    }
    HuAudFXPlay(0x3E);
    M461BowserMotion(1);
    return 1;
}

/* v17z55: Bowser's big Bob-omb walks out of his corner, already in the
 * square. He steers it (fn_1_7AD8) until he blows it up or its fuse runs out. */
static void M461BigSend(void)
{
    Vec pos;
    WorkBomhei *b;

    if (m461Big != NULL || m461BigWait > 0 || lbl_1_bss_20 >= M461_BOMB_MAX) {
        return;
    }
    pos.x = -460.0f;
    pos.y = 0.0f;
    pos.z = -460.0f;
    m461LastSpawn = NULL;
    fn_1_956C(&pos, 45.0f, 2, 3002, -1);
    if (m461LastSpawn == NULL) {
        return;
    }
    m461Big = m461LastSpawn;
    b = m461Big->data;
    b->unk24 = M461_BIG_FUSE;
    M461BowserMotion(1);
}

static void M461BigPop(void)
{
    WorkBomhei *b;

    if (m461Big == NULL || m461Big->data == NULL) {
        return;
    }
    b = m461Big->data;
    if (b->unk34 == 3002) {
        fn_1_75B0(b, m461Big);
        b->unk24 = M461_BIG_POP;
    }
}

static s32 M461BigSteering(void)
{
    return m461Big != NULL && m461Big->data != NULL && ((WorkBomhei *)m461Big->data)->unk34 == 3002;
}

/* v17z55: Bowser's computer, only while no controller is synced to the app
 * and the app hasn't been used this game (Kyle 2026-11-27 rule) */
static void M461BowserAi(void)
{
    s32 left = M461_SECONDS - lbl_1_bss_200 / REFRESH_RATE;

    if (--m461AiWalk <= 0) {
        m461AiWalk = 4 * REFRESH_RATE + frandmod(3 * REFRESH_RATE);
        M461SendBomb(0);
    }
    if (--m461AiRun <= 0) {
        m461AiRun = 7 * REFRESH_RATE + frandmod(4 * REFRESH_RATE);
        M461SendBomb(2);
    }
    if (m461Big == NULL && --m461AiBig <= 0) {
        m461AiBig = 6 * REFRESH_RATE + frandmod(4 * REFRESH_RATE);
        M461BigSend();
    }
    if (M461BigSteering()) {
        /* walk it at the target hero a little slower than a person would,
         * and blow it up when it gets close */
        WorkBomhei *b = m461Big->data;
        Vec *t = M461TargetPos(&b->unk0);
        float dx = t->x - b->unk0.x, dz = t->z - b->unk0.z;
        float d = sqrtf(dx * dx + dz * dz);
        if (d > 1.0f) {
            m461SteerX = dx / d * 56.0f;
            m461SteerY = -dz / d * 56.0f;
        }
        if (d < 150.0f) {
            M461BigPop();
        }
    }
    if (m461Fuses > 0 && (left == 35 || left == 12) && m461AiFuse != left) {
        s32 i;
        m461AiFuse = left;
        m461Fuses--;
        for (i = 0; i < M461_BOMB_MAX; i++) {
            if (lbl_1_bss_4C[i] != NULL && lbl_1_bss_4C[i]->data != NULL
                && ((WorkBomhei *)lbl_1_bss_4C[i]->data)->unk34 == 3002) {
                fn_1_75B0(lbl_1_bss_4C[i]->data, lbl_1_bss_4C[i]);
            }
        }
        M461BowserMotion(2);
    }
}

/* a live slot used as a press counter: 1 = it changed (pressed in the app) */
static s32 M461AppPress(s32 slot)
{
    s32 v = BowserModeLive(slot, 0xFF);
    s32 hit = 0;

    if (v != m461App[slot]) {
        if (m461App[slot] != 0xFF || v != 0xFF) {
            hit = 1;
            m461AppUsed = 1;
            m461AppIdle = 0;
        }
        m461App[slot] = v;
    }
    return hit;
}

static void M461BowserUpdate(void)
{
    s32 v, i, n, ready;
    s32 big, fuse, walk, run;
    u16 down;

    if (m461BowserMotCur != 0 && m461BowserMdl != -1 && Hu3DMotionEndCheck(m461BowserMdl)) {
        M461BowserMotion(0);
    }
    if (m461WalkWait > 0) {
        m461WalkWait--;
    }
    if (m461RunWait > 0) {
        m461RunWait--;
    }
    if (m461BigWait > 0 && m461Big == NULL) {
        m461BigWait--;
    }
    v = BowserModeLive(0, 0xFF);
    if (v != m461App[0]) {
        m461App[0] = v;
        m461Target = (v < 4) ? v : -1;
        m461AppUsed = 1;
        m461AppIdle = 0;
    }
    BowserModePadUpdate();
    down = bowserPadBtnDown;
    /* L / R (bumpers or triggers) or the D-pad pick the target */
    if (down & (PAD_TRIGGER_R | PAD_BUTTON_RIGHT)) {
        m461Target = (m461Target >= 3) ? -1 : m461Target + 1;
    }
    if (down & (PAD_TRIGGER_L | PAD_BUTTON_LEFT)) {
        m461Target = (m461Target < 0) ? 3 : m461Target - 1;
    }
    /* the stick steers the big Bob-omb; the app's arrows too */
    m461SteerX = bowserPadStkX;
    m461SteerY = bowserPadStkY;
    v = BowserModeLive(5, 0xFF);
    if (v != m461App[5]) {
        m461App[5] = v;
        if (v != 0xFF) {
            m461AppUsed = 1;
            m461AppIdle = 0;
        }
    }
    if (v < 8 && m461SteerX * m461SteerX + m461SteerY * m461SteerY < 20.0f * 20.0f) {
        m461SteerX = 72.0f * sind(45.0f * v);
        m461SteerY = 72.0f * cosd(45.0f * v);
    }
    if (lbl_1_bss_A0 != NULL && lbl_1_bss_A0->work[0] == 1004) {
        big = (down & PAD_BUTTON_A) != 0;
        fuse = (down & PAD_BUTTON_B) != 0;
        walk = (down & PAD_BUTTON_X) != 0;
        run = (down & PAD_BUTTON_Y) != 0;
        big |= M461AppPress(1);
        fuse |= M461AppPress(2);
        walk |= M461AppPress(3);
        run |= M461AppPress(4);
        if (m461AppUsed && ++m461AppIdle > M461_APP_GONE) {
            m461AppUsed = 0;
        }
        if (!m461AppUsed && !BowserModePadSynced()) {
            M461BowserAi();
        }
        if (big) {
            if (M461BigSteering()) {
                M461BigPop();
            }
            else {
                M461BigSend();
            }
        }
        if (walk && m461WalkWait == 0 && M461SendBomb(0)) {
            m461WalkWait = M461_WALK_WAIT;
        }
        if (run && m461RunWait == 0 && M461SendBomb(2)) {
            m461RunWait = M461_RUN_WAIT;
        }
        if (fuse && m461Fuses > 0) {
            m461Fuses--;
            for (i = 0; i < M461_BOMB_MAX; i++) {
                WorkBomhei *b;
                if (lbl_1_bss_4C[i] == NULL) {
                    continue;
                }
                b = lbl_1_bss_4C[i]->data;
                if (b->unk34 == 3002) {
                    fn_1_75B0(b, lbl_1_bss_4C[i]);
                }
            }
            M461BowserMotion(2);
        }
    }
    n = M461_SECONDS - lbl_1_bss_200 / REFRESH_RATE;
    ready = (m461Big == NULL && m461BigWait == 0 && lbl_1_bss_20 < M461_BOMB_MAX) ? 0x10 : 0;
    ready |= M461BigSteering() ? 0x20 : 0;
    ready |= (m461WalkWait == 0) ? 0x40 : 0;
    ready |= (m461RunWait == 0) ? 0x80 : 0;
    BowserModeLiveInfo(0, n < 0 ? 0 : n);
    BowserModeLiveInfo(1, (m461Out & 15) | (m461Fuses << 4));
    BowserModeLiveInfo(2, (m461Target + 1) | ready);
    BowserModeLiveInfo(3, lbl_1_bss_20 & 0xFF);
    if (m461Win >= 0 && lbl_1_bss_204 - m461WinTime > 5 * REFRESH_RATE) {
        HuWinKill(m461Win);
        m461Win = -1;
    }
}

void fn_1_5438(Vec *pos)
{
    float dist;
    if (m461Bowser) {
        s32 i;
        for (i = 0; i < 4; i++) {
            if (!M461Alive(i) || GWPlayerCfg[i].iscom) {
                continue;
            }
            dist = VECDistance(pos, &((WorkPlayer *)m461Players[i]->data)->unk0);
            if (dist <= 300) {
                omVibrate(i, 12, 12, 0);
            }
            else if (dist <= 1000) {
                omVibrate(i, 12, 4, 2);
            }
        }
        return;
    }
    dist = VECDistance(pos, &((WorkPlayer *)lbl_1_bss_9C->data)->unk0);
    if (2000 < dist) {
        return;
    }
    if (1000 < dist) {
        omVibrate(lbl_1_bss_18, 12, 6, 6);
    }
    else if (300 < dist) {
        omVibrate(lbl_1_bss_18, 12, 4, 2);
    }
    else {
        omVibrate(lbl_1_bss_18, 12, 12, 0);
    }
}

BOOL fn_1_5528(Vec *pos, float offset)
{
    BOOL result = FALSE;
    float ofs = 700 - offset;
    Mtx rotMtx;

    if (ofs < pos->x) {
        pos->x = ofs;
    }
    if (ofs < pos->z) {
        pos->z = ofs;
    }
    if (-ofs > pos->x) {
        pos->x = -ofs;
    }
    if (-ofs > pos->z) {
        pos->z = -ofs;
    }
    if (ofs == ABS(pos->x) || ofs == ABS(pos->z)) {
        result = TRUE;
    }
    MTXRotDeg(rotMtx, 'Y', 45);
    MTXMultVec(rotMtx, pos, pos);
    ofs = (550 * sqrtf(2)) - offset;
    if (ofs < pos->x) {
        pos->x = ofs;
    }
    if (ofs < pos->z) {
        pos->z = ofs;
    }
    if (-ofs > pos->x) {
        pos->x = -ofs;
    }
    if (-ofs > pos->z) {
        pos->z = -ofs;
    }
    if (ofs == ABS(pos->x) || ofs == ABS(pos->z)) {
        result = TRUE;
    }
    MTXRotDeg(rotMtx, 'Y', -45);
    MTXMultVec(rotMtx, pos, pos);
    return result;
}

void fn_1_5894(Vec *pos1, Vec *pos2, float radius1, float radius2)
{
    float dx = pos1->x - pos2->x;
    float dz = pos1->z - pos2->z;
    float dist = sqrtf((dx * dx) + (dz * dz));
    if (radius1 + radius2 > dist) {
        if (0.0f == dist) {
            dx = 0;
            dz = -1;
        }
        else {
            dx /= dist;
            dz /= dist;
        }
        pos1->x = pos2->x + (dx * (radius1 + radius2));
        pos1->z = pos2->z + (dz * (radius1 + radius2));
    }
}

void fn_1_5A7C(WorkPlayer *player, omObjData *obj)
{
    float distMin;
    s32 i;
    player->unk58 = 2002;
    Hu3DMotionShiftSet(obj->model[0], obj->motion[3], 0, 8, HU3D_MOTATTR_NONE);
    distMin = 100000;
    for (i = 0; i < 3; i++) {
        float dist = VECDistance(&lbl_1_data_240[i], &player->unk0);
        if (distMin > dist) {
            distMin = dist;
            player->unk3C = lbl_1_data_240[i];
        }
    }
    player->unk24 = player->unk0;
    player->unk30 = player->unk0;
    player->unk48 = 15;
    lbl_1_bss_10 = HuAudFXEmiterPlay(2084, &player->unk0);
    lbl_1_bss_C = CharFXPlayPos(player->unk5C, 291, &player->unk0);
}

void fn_1_5BF4(WorkPlayer *player, omObjData *obj)
{
    s32 i;
    s32 action;
    player->unkC.x = 0;
    player->unkC.y = 0;
    player->unkC.z = 0;
    player->unkC.x = player->unk4C / 4.0f;
    player->unkC.z = -(float)player->unk50 / 4.0f;
    action = 0;
    player->unk18.z = VECMagXZ(&player->unkC);
    if (0.5f <= player->unk18.z) {
        if (10.0f <= player->unk18.z) {
            player->unkC.x /= player->unk18.z;
            player->unkC.z /= player->unk18.z;
            player->unk18.z = 10;
            player->unkC.x = 10 * player->unkC.x;
            player->unkC.z = 10 * player->unkC.z;
        }
        player->unk18.y = fn_1_1E20(player->unk18.y, atan2d(player->unkC.x, player->unkC.z), 0.4f);
        if (7.0f <= player->unk18.z) {
            action = 2;
        }
        else {
            action = 1;
        }
    }
    VECAdd(&player->unk0, &player->unkC, &player->unk0);
    fn_1_5528(&player->unk0, 70);
    for (i = 0; i < M461_BOMB_MAX; i++) {
        WorkBomhei *bomhei;
        if (NULL == lbl_1_bss_4C[i]) {
            continue;
        }
        bomhei = lbl_1_bss_4C[i]->data;
        if (bomhei->unk34 == 3004 && 30 > Hu3DMotionTimeGet(lbl_1_bss_4C[i]->model[2])) {
            float dx = player->unk0.x - bomhei->unk0.x;
            float dz = player->unk0.z - bomhei->unk0.z;
            if ((lbl_1_bss_4C[i] == m461Big ? M461_BIG_BLAST : 200) > sqrtf((dx * dx) + (dz * dz))) {
                if (m461Bowser) {
                    m461Hit[obj->work[0] & 3] = 1;
                }
                else {
                    lbl_1_bss_14 = 1;
                }
            }
        }
        else {
            fn_1_5894(&player->unk0, &bomhei->unk0, 70, 70);
        }
    }
    if (m461Bowser) {
        for (i = 0; i < 4; i++) {
            if (i != (obj->work[0] & 3) && M461Alive(i)) {
                fn_1_5894(&player->unk0, &((WorkPlayer *)m461Players[i]->data)->unk0, 70, 70);
            }
        }
    }
    fn_1_5528(&player->unk0, 70);
    if (player->unk54 != action) {
        player->unk54 = action;
        Hu3DMotionShiftSet(obj->model[0], obj->motion[player->unk54], 0, 8, HU3D_MOTATTR_LOOP);
    }
}

void fn_1_6A00(omObjData *obj)
{
    WorkPlayer *player = obj->data;
    float dx;
    float dz;
    float dist;
    switch (player->unk58) {
        case 2000:
            if (lbl_1_bss_A0->work[0] >= 1004) {
                player->unk58++;
            }
            break;

        case 2001:
            if (m461Bowser && GWPlayerCfg[obj->work[0] & 3].iscom) {
                M461ComStick(player, obj->work[0] & 3);
            }
            else {
                player->unk4C = HuPadStkX[player->unk60];
                player->unk50 = HuPadStkY[player->unk60];
            }
            fn_1_5BF4(player, obj);
            if (m461Bowser && m461Hit[obj->work[0] & 3]) {
                /* v17z25: blasted, this hero is out */
                m461Out |= 1 << (obj->work[0] & 3);
                BowserModeHeroOut(obj->work[0] & 3);
                M461BowserMotion(1);
                fn_1_5A7C(player, obj);
                break;
            }
            if (lbl_1_bss_A0->work[0] >= 1005) {
                if (lbl_1_bss_14) {
                    fn_1_5A7C(player, obj);
                }
                else {
                    player->unk58 = 2003;
                    Hu3DMotionShiftSet(obj->model[0], obj->motion[0], 0, 8, HU3D_MOTATTR_LOOP);
                }
            }
            break;

        case 2002:
            dx = player->unk3C.x - player->unk0.x;
            dz = player->unk3C.z - player->unk0.z;
            dist = sqrtf((dx * dx) + (dz * dz));
            if (player->unk48 < dist) {
                dx = player->unk48 * (dx / dist);
                dz = player->unk48 * (dz / dist);
            }
            player->unk18.x -= player->unk48;
            if (0.0f > player->unk18.x) {
                player->unk18.x += 360;
            }
            player->unk18.y = fn_1_1E20(player->unk18.y, atan2d(dx, dz) + 180.0, 0.4f);
            player->unk0.x += dx;
            player->unk0.z += dz;
            dist = VECDistance(&player->unk3C, &player->unk0) / VECDistance(&player->unk3C, &player->unk30);
            player->unk0.y = 500 * sind(dist * 180);
            player->unk48 *= 1.05f;
            if (lbl_1_bss_10 >= 0) {
                HuAudFXEmiterUpDate(lbl_1_bss_10, &player->unk0);
            }
            if (lbl_1_bss_C >= 0) {
                HuAudFXEmiterUpDate(lbl_1_bss_C, &player->unk0);
            }
            fn_1_5438(&player->unk24);
            if (lbl_1_bss_A0->work[0] >= 1007) {
                player->unk58 = 2005;
                if (!m461Bowser) {
                    HuAudSStreamPlay(4);
                }
            }
            break;

        case 2003:
            if (lbl_1_bss_A0->work[0] >= 1007) {
                player->unk58 = 2004;
                if (!m461Bowser) {
                    HuAudSStreamPlay(1);
                }
                Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[4], 0, 8, HU3D_MOTATTR_NONE);
            }
            break;

        case 2004:
            player->unk18.y = fn_1_1E20(player->unk18.y, 0, 0.4f);
            break;

        case 2005:
            break;

        default:
            OSReport("*** player mode error(%d)!!\n", player->unk58);
            break;
    }
    omSetTra(obj, player->unk0.x, player->unk0.y, player->unk0.z);
    omSetRot(obj, player->unk18.x, player->unk18.y, 0);
}

void fn_1_7328(omObjData *obj)
{
    WorkPlayer *player;
    s32 i;
    obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(WorkPlayer), MEMORY_DEFAULT_NUM);
    player = obj->data;
    player->unk5C = GWPlayerCfg[m461Bowser ? (obj->work[0] & 3) : lbl_1_bss_18].character;
    player->unk60 = GWPlayerCfg[m461Bowser ? (obj->work[0] & 3) : lbl_1_bss_18].pad_idx;
    player->unk58 = 2000;
    player->unk54 = 0;
    obj->model[0] = CharModelCreate(lbl_1_data_0[player->unk5C], 2);
    CharModelStepFxSet(lbl_1_data_0[player->unk5C], 0);
    for (i = 0; i < 5; i++) {
        obj->motion[i] = CharMotionCreate(lbl_1_data_0[player->unk5C], lbl_1_data_128[player->unk5C][i]);
        CharMotionSet(lbl_1_data_0[player->unk5C], obj->motion[i]);
    }
    Hu3DModelAttrSet(obj->model[0], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(obj->model[0], HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(obj->model[0], 2);
    Hu3DMotionSet(obj->model[0], obj->motion[0]);
    Hu3DModelShadowSet(obj->model[0]);
    player->unk18.x = 0;
    player->unk18.y = 0;
    player->unk0.x = 0;
    player->unk0.y = 0;
    player->unk0.z = 0;
    if (m461Bowser) {
        /* v17z25: the 4 heroes start around the middle */
        player->unk0.x = (obj->work[0] & 1) ? 110.0f : -110.0f;
        player->unk0.z = (obj->work[0] & 2) ? 110.0f : -110.0f;
        player->unk18.y = atan2d(-player->unk0.x, -player->unk0.z) + 180.0f;
    }
    omSetTra(obj, player->unk0.x, player->unk0.y, player->unk0.z);
    omSetRot(obj, player->unk18.x, player->unk18.y, 0);
    Hu3DModelAttrReset(obj->model[0], HU3D_ATTR_DISPOFF);
    CharModelLayerSetAll2(6);
    CharMotionDataClose(lbl_1_data_0[player->unk5C]);
    obj->func = fn_1_6A00;
}

void fn_1_75B0(WorkBomhei *bomhei, omObjData *obj)
{
    float *data1F0;
    bomhei->unk34 = 3003;
    bomhei->unk24 = 10;
    for (data1F0 = &lbl_1_data_1F0[0][0]; 0.0f <= data1F0[0]; data1F0 += 2) {
        if (data1F0[0] <= lbl_1_bss_200) {
            bomhei->unk24 = data1F0[1];
        }
    }
    Hu3DModelAttrSet(obj->model[1], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(obj->model[1], HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(obj->model[1], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(obj->model[0], HU3D_ATTR_DISPOFF);
    HuAudFXEmiterPlay(2087, &bomhei->unk0);
}

BOOL fn_1_76CC(WorkBomhei *bomhei)
{
    if (bomhei->unk34 == 3002) {
        if (fn_1_5528(&bomhei->unk0, 70)) {
            return TRUE;
        }
    }
    else {
        float ofs = 700 - 70;

        if (ofs > bomhei->unk0.x && -ofs < bomhei->unk0.x) {
            if (ofs > bomhei->unk0.z && -ofs < bomhei->unk0.z) {
                if (bomhei->unk28 >= 0) {
                    lbl_1_bss_28 = lbl_1_bss_28 & ~(u32)(1 << bomhei->unk28);
                    bomhei->unk28 = -1;
                }
            }
        }
    }
    return FALSE;
}

void fn_1_7AD8(WorkBomhei *bomhei, omObjData *obj)
{
    float radius = 10 * lbl_1_data_1E4[bomhei->unk30];
    Vec playerOfs;
    Vec angle;

    s32 i;
    s32 state;
    BOOL temp_r25;

    float turn = 0.05f;

    angle.x = bomhei->unkC.y;
    if (obj == m461Big && bomhei->unk34 == 3002) {
        /* v17z55: Bowser steers his big Bob-omb with the stick */
        float mag = sqrtf(m461SteerX * m461SteerX + m461SteerY * m461SteerY);
        radius = 0;
        if (mag > 12.0f) {
            angle.x = atan2d(m461SteerX, -m461SteerY);
            radius = M461_BIG_SPEED * (mag > 60.0f ? 1.0f : mag / 60.0f);
            turn = 0.3f;
        }
    }
    else if (bomhei->unk34 == 3002) {
        switch (bomhei->unk30) {
            case 0:
                bomhei->unk18.x--;
                if (0.0f > bomhei->unk18.x) {
                    radius = 0;
                    if (-bomhei->unk18.y > bomhei->unk18.x) {
                        bomhei->unk18.y = frandmod(REFRESH_RATE * 2) + REFRESH_RATE * 2;
                        bomhei->unk18.x = frandmod(REFRESH_RATE * 2) + REFRESH_RATE * 2;
                    }
                }
                else {
                    bomhei->unk18.z--;
                    if (0.0f > bomhei->unk18.z) {
                        bomhei->unk18.z = frandmod(REFRESH_RATE * 2) + REFRESH_RATE * 2;
                        bomhei->unkC.z = frandf() * 360;
                    }
                }
                angle.x = bomhei->unkC.z;
                break;

            case 1:
            case 2:
                VECSubtract(M461TargetPos(&bomhei->unk0), &bomhei->unk0, &playerOfs);
                angle.x = atan2d(playerOfs.x, playerOfs.z);
                break;
        }
    }
    bomhei->unkC.y = fn_1_1E20(bomhei->unkC.y, angle.x, turn);
    angle.z = radius * sind(bomhei->unkC.y);
    angle.y = radius * cosd(bomhei->unkC.y);
    bomhei->unk0.x += angle.z;
    bomhei->unk0.z += angle.y;
    if (0.0f < radius) {
        bomhei->unkC.x = fn_1_1E20(bomhei->unkC.x, atan2d(angle.z, angle.y), 0.2f);
    }
    state = 0;
    if (0.5f <= radius) {
        if (7.0f <= radius) {
            state = 2;
        }
        else {
            state = 1;
        }
    }
    temp_r25 = FALSE;
    if (fn_1_76CC(bomhei)) {
        temp_r25 = TRUE;
    }
    if (m461Bowser) {
        for (i = 0; i < 4; i++) {
            if (M461Alive(i)) {
                fn_1_5894(&bomhei->unk0, &((WorkPlayer *)m461Players[i]->data)->unk0, 70, 70);
            }
        }
    }
    else {
        fn_1_5894(&bomhei->unk0, &((WorkPlayer *)lbl_1_bss_9C->data)->unk0, 70, 70);
    }
    for (i = 0; i < M461_BOMB_MAX; i++) {
        WorkBomhei *bomhei2;
        if (NULL == lbl_1_bss_4C[i]) {
            continue;
        }
        if (obj == lbl_1_bss_4C[i]) {
            continue;
        }
        bomhei2 = lbl_1_bss_4C[i]->data;
        if (bomhei2->unk34 != 3004) {
            fn_1_5894(&bomhei->unk0, &bomhei2->unk0, 70, 70);
        }
    }
    if (fn_1_76CC(bomhei)) {
        temp_r25 = TRUE;
    }
    if (temp_r25 && bomhei->unk30 == 0) {
        float radius = frandf() * 350;
        float angle2 = frandf() * 360;
        bomhei->unkC.z = atan2d((radius * sind(angle2)) - bomhei->unk0.x, (radius * cosd(angle2)) - bomhei->unk0.z);
        bomhei->unk18.z = frandmod(REFRESH_RATE * 2) + REFRESH_RATE * 2;
    }
    if (bomhei->unk2C != state) {
        bomhei->unk2C = state;
        Hu3DMotionShiftSet(obj->model[0], obj->motion[bomhei->unk2C], 0, 8, HU3D_MOTATTR_LOOP);
    }
}

void fn_1_9724(omObjData *obj);

void fn_1_8D08(omObjData *obj)
{
    WorkBomhei *bomhei = obj->data;
    s32 i;
    switch (bomhei->unk34) {
        case 3000:
            if (lbl_1_bss_A0->work[0] >= 1004) {
                bomhei->unk34 = 3002;
            }
            break;

        case 3001:
            fn_1_7AD8(bomhei, obj);
            if (bomhei->unk28 < 0) {
                bomhei->unk34 = 3002;
            }
            break;

        case 3002:
            fn_1_7AD8(bomhei, obj);
            bomhei->unk24--;
            if (0.0f > bomhei->unk24) {
                fn_1_75B0(bomhei, obj);
            }
            break;

        case 3003:
            bomhei->unk24--;
            if (0.0f > bomhei->unk24) {
                bomhei->unk34++;
                Hu3DModelAttrSet(obj->model[1], HU3D_ATTR_DISPOFF);
                Hu3DModelAttrReset(obj->model[2], HU3D_MOTATTR_PAUSE | HU3D_MOTATTR_LOOP);
                Hu3DModelAttrReset(obj->model[2], HU3D_ATTR_DISPOFF);
                HuAudFXEmiterPlay(2082, &bomhei->unk0);
                fn_1_5438(&bomhei->unk0);
            }
            break;

        case 3004:
            if (Hu3DMotionEndCheck(obj->model[2])) {
                fn_1_9724(obj);
                return;
            }
            break;

        case 3005:
            break;

        default:
            OSReport("*** bomhei mode error(%d)!!\n", bomhei->unk34);
            break;
    }
    if (bomhei->unk34 != 3004 && lbl_1_bss_A0->work[0] >= 1005) {
        bomhei->unk34 = 3005;
        Hu3DMotionShiftSet(obj->model[0], obj->motion[0], 0, 8, HU3D_MOTATTR_LOOP);
    }
    omSetTra(obj, bomhei->unk0.x, bomhei->unk0.y, bomhei->unk0.z);
    omSetRot(obj, 0, bomhei->unkC.x, 0);
    for (i = 0; i < 3; i++) {
        Hu3DModelPosSet(obj->mdlId[i], bomhei->unk0.x, bomhei->unk0.y, bomhei->unk0.z);
        Hu3DModelRotSet(obj->mdlId[i], 0, bomhei->unkC.x, 0);
        if (obj == m461Big) {
            /* v17z55: Bowser's big one, and its bigger blast */
            float sc = (i == 2) ? M461_BIG_BLAST / 200.0f : M461_BIG_SCALE;
            Hu3DModelScaleSet(obj->mdlId[i], sc, sc, sc);
        }
    }
}

void fn_1_9164(omObjData *obj)
{
    WorkBomhei *bomhei = obj->data;
    s32 modelId;
    s32 i;
    omSetTra(obj, bomhei->unk0.x, bomhei->unk0.y, bomhei->unk0.z);
    omSetRot(obj, 0, bomhei->unkC.x, 0);
    modelId = fn_1_AC(0x1000);
    if (modelId < 0) {
        obj->model[0] = Hu3DModelLink(lbl_1_bss_3C[0]);
    }
    else {
        obj->model[0] = modelId;
    }
    modelId = fn_1_AC(0x2000);
    if (modelId < 0) {
        obj->model[1] = Hu3DModelLink(lbl_1_bss_3C[1]);
    }
    else {
        obj->model[1] = modelId;
    }
    modelId = fn_1_AC(0x3000);
    if (modelId < 0) {
        obj->model[2] = Hu3DModelLink(lbl_1_bss_3C[2]);
    }
    else {
        obj->model[2] = modelId;
    }
    for (i = 0; i < 4; i++) {
        obj->motion[i] = lbl_1_bss_2C[i];
    }
    for (i = 0; i < 3; i++) {
        Hu3DModelAttrSet(obj->mdlId[i], HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(obj->mdlId[i], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(obj->mdlId[i], HU3D_MOTATTR_PAUSE);
        Hu3DModelLayerSet(obj->mdlId[i], 3);
        Hu3DMotionTimeSet(obj->mdlId[i], 0);
        Hu3DModelPosSet(obj->mdlId[i], bomhei->unk0.x, bomhei->unk0.y, bomhei->unk0.z);
        Hu3DModelRotSet(obj->mdlId[i], 0, bomhei->unkC.x, 0);
    }
    Hu3DModelLayerSet(obj->mdlId[2], 4);
    Hu3DModelShadowSet(obj->mdlId[0]);
    Hu3DModelShadowSet(obj->mdlId[1]);
    for (i = 0; i < M461_BOMB_MAX; i++) {
        if (NULL == lbl_1_bss_4C[i]) {
            lbl_1_bss_4C[i] = obj;
            break;
        }
    }
    Hu3DMotionSet(obj->model[0], obj->motion[0]);
    Hu3DModelAttrSet(obj->model[2], HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(obj->model[0], HU3D_ATTR_DISPOFF);
    obj->func = fn_1_8D08;
}

void fn_1_956C(Vec *pos, float rotY, s32 type, s32 mode, s32 time)
{
    WorkBomhei *bomhei;
    omObjData *obj;
    lbl_1_bss_20++;
    obj = omAddObjEx(lbl_1_bss_238, 101, 3, 4, -1, fn_1_9164);
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(WorkBomhei), HU_MEMNUM_OVL);
    m461LastSpawn = obj;
    bomhei = obj->data;
    bomhei->unk0 = *pos;
    bomhei->unkC.x = rotY;
    bomhei->unk30 = type;
    bomhei->unk34 = mode;
    bomhei->unk28 = time;
    bomhei->unkC.y = bomhei->unkC.x;
    bomhei->unkC.z = bomhei->unkC.x;
    bomhei->unk18.x = frandmod(REFRESH_RATE * 2) + REFRESH_RATE * 2;
    bomhei->unk18.y = frandmod(REFRESH_RATE * 2) + REFRESH_RATE * 2;
    bomhei->unk18.z = frandmod(REFRESH_RATE * 2) + REFRESH_RATE * 2;
    bomhei->unk24 = frandmod(REFRESH_RATE * 5) + REFRESH_RATE * 3;
    bomhei->unk2C = 0;
}

void fn_1_9724(omObjData *obj)
{
    s32 i;
    lbl_1_bss_20--;
    if (obj == m461Big) {
        m461Big = NULL;
        m461BigWait = M461_BIG_WAIT;
    }
    for (i = 0; i < 3; i++) {
        Hu3DModelScaleSet(obj->mdlId[i], 1.0f, 1.0f, 1.0f); /* pooled: Bowser's big one was scaled up */
    }
    for (i = 0; i < M461_BOMB_MAX; i++) {
        if (obj == lbl_1_bss_4C[i]) {
            lbl_1_bss_4C[i] = NULL;
            break;
        }
    }
    for (i = 0; i < 3; i++) {
        Hu3DModelAttrSet(obj->model[i], HU3D_ATTR_DISPOFF);
        fn_1_24((i * 4096) + 4096, obj->model[i]);
    }
    omDelObjEx(lbl_1_bss_238, obj);
}

typedef struct work_bomhei2 {
    omObjData *unk0;
    omObjData *unk4;
    Vec unk8;
    Vec unk14;
    Vec unk20;
    float unk2C;
    float unk30;
    float unk34;
    BOOL unk38;
    s32 unk3C;
    s32 unk40;
    s32 unk44;
    float unk48;
} WorkBomhei2;

void fn_1_9854(void)
{
    if (lbl_1_bss_200 % (REFRESH_RATE * 15) == 0) {
        if (++lbl_1_bss_24 >= 20) {
            lbl_1_bss_24 = 20;
        }
    }
    if (lbl_1_bss_200 % (REFRESH_RATE * 30) == 0) {
        if (lbl_1_data_264[2] < 40) {
            lbl_1_data_264[2] += 10;
            if (lbl_1_data_264[2] > 100) {
                lbl_1_data_264[2] = 100;
            }
            lbl_1_data_264[1] -= 5;
            if (lbl_1_data_264[1] < 0) {
                lbl_1_data_264[1] = 0;
                lbl_1_data_264[0] -= 5;
            }
            lbl_1_data_264[0] -= 5;
            if (lbl_1_data_264[0] < 0) {
                lbl_1_data_264[0] = 0;
            }
        }
    }
    if (lbl_1_bss_24 > lbl_1_bss_20) {
        Data270Struct *data270 = NULL;
        s32 bitNum = frandmod(8);
        s32 i;
        for (i = 0; i < 8; i++) {
            if (((1 << bitNum) & lbl_1_bss_28) == 0) {
                data270 = &lbl_1_data_270[bitNum];
                lbl_1_bss_28 |= (1 << bitNum);
                (void)i;
                break;
            }
            bitNum++;
            if (bitNum >= 8) {
                bitNum -= 8;
            }
        }
        if (NULL != data270) {
            s32 type = 2;
            s32 chance = frandmod(100);
            Vec pos;
            for (i = 0; i < 3; i++) {
                if (lbl_1_data_264[i] > chance) {
                    type = i;
                    break;
                }
                chance -= lbl_1_data_264[i];
            }
            pos.x = data270->unk0.x;
            pos.y = data270->unk0.y;
            pos.z = data270->unk0.z;
            fn_1_956C(&pos, data270->unkC, type, 3001, bitNum);
        }
    }
}

WorkBomhei2 *fn_1_9CAC(omObjFunc func, s32 prio)
{
    omObjData *obj = omAddObjEx(lbl_1_bss_238, prio, 1, 4, -1, func);
    WorkBomhei2 *bomhei;
    s32 i;
    s32 modelId;
    obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(WorkBomhei2), MEMORY_DEFAULT_NUM);
    bomhei = obj->data;
    bomhei->unk38 = 1;
    bomhei->unk3C = 0;
    bomhei->unk0 = obj;
    bomhei->unk4 = NULL;
    bomhei->unk2C = 0;
    bomhei->unk8.x = 0;
    bomhei->unk8.y = 10;
    bomhei->unk8.z = 0;
    modelId = fn_1_AC(0x1000);
    if (modelId < 0) {
        obj->model[0] = Hu3DModelLink(lbl_1_bss_3C[0]);
    }
    else {
        obj->model[0] = modelId;
    }
    for (i = 0; i < 4; i++) {
        obj->motion[i] = lbl_1_bss_2C[i];
    }
    omSetTra(obj, bomhei->unk8.x, bomhei->unk8.y, bomhei->unk8.z);
    omSetRot(obj, 0, bomhei->unk2C, 0);
    Hu3DModelAttrSet(obj->model[0], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(obj->model[0], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(obj->model[0], HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(obj->model[0], 3);
    Hu3DMotionSet(obj->model[0], obj->motion[0]);
    Hu3DModelShadowSet(obj->model[0]);
    return bomhei;
}

void fn_1_9EF4(omObjData *obj)
{
    float dist;
    WorkBomhei2 *bomhei = obj->data;
    WorkBomhei2 *parent = bomhei->unk4->data;
    float vel = 3;
    float dx;
    float dz;

    s32 state;
    switch (bomhei->unk44) {
        case 0:
            if (bomhei->unk3C != 1) {
                bomhei->unk3C = 1;
                Hu3DMotionShiftSet(obj->model[0], obj->motion[bomhei->unk3C], 0, 8, HU3D_MOTATTR_LOOP);
            }
            dx = bomhei->unk14.x - bomhei->unk8.x;
            dz = bomhei->unk14.z - bomhei->unk8.z;
            dist = sqrtf((dx * dx) + (dz * dz));
            if (vel < dist) {
                dx = vel * (dx / dist);
                dz = vel * (dz / dist);
            }
            bomhei->unk8.x += dx;
            bomhei->unk8.z += dz;
            bomhei->unk2C = fn_1_1E20(bomhei->unk2C, atan2d(dx, dz), 0.4f);
            bomhei->unk30 = bomhei->unk2C;
            if (vel > dist) {
                switch (bomhei->unk40) {
                    case 1:
                    case 2:
                        bomhei->unk44 = 1;
                        bomhei->unk34 = 0;
                        bomhei->unk3C = 0;
                        Hu3DMotionShiftSet(obj->model[0], obj->motion[bomhei->unk3C], 0, 8, HU3D_MOTATTR_LOOP);
                        break;

                    default:
                        bomhei->unk44 = 3;
                        break;
                }
            }
            break;

        case 1:
            bomhei->unk2C = fn_1_1E20(bomhei->unk2C, atan2d(parent->unk8.x - bomhei->unk8.x, parent->unk8.z - bomhei->unk8.z), 0.05f);
            bomhei->unk30 = bomhei->unk2C;
            parent->unk2C = fn_1_1E20(parent->unk2C, atan2d(bomhei->unk8.x - parent->unk8.x, bomhei->unk8.z - parent->unk8.z), 0.05f);
            parent->unk30 = parent->unk2C;
            bomhei->unk34++;
            if (REFRESH_RATE_F * 3 < bomhei->unk34) {
                bomhei->unk44 = 3;
                if (bomhei->unk40 == 2) {
                    bomhei->unk44 = 2;
                }
            }
            break;

        case 2: {
            Vec temp = parent->unk8;
            float tempAngle = parent->unk2C;
            parent->unk20 = parent->unk8;
            parent->unk8 = bomhei->unk8;
            parent->unk2C = bomhei->unk2C;
            bomhei->unk8 = temp;
            bomhei->unk2C = tempAngle;
            bomhei->unk30 = tempAngle;
            bomhei->unk34 = 0;
            bomhei->unk44 = 3;
        } break;

        case 3:
            bomhei->unk30 = fn_1_1E20(bomhei->unk30, atan2d(bomhei->unk20.x - bomhei->unk14.x, bomhei->unk20.z - bomhei->unk14.z), 0.2f);
            bomhei->unk2C = bomhei->unk30;
            bomhei->unk8.x += vel * sind(bomhei->unk30);
            bomhei->unk8.z += vel * cosd(bomhei->unk30);
            if (bomhei->unk3C != 1) {
                bomhei->unk3C = 1;
                Hu3DMotionShiftSet(obj->model[0], obj->motion[bomhei->unk3C], 0, 8, HU3D_MOTATTR_LOOP);
            }
            parent->unk2C = fn_1_1E20(parent->unk2C, atan2d(-parent->unk8.x, -parent->unk8.z), 0.05f);
            bomhei->unk34++;
            if (bomhei->unk40 == 2 && 60.0f < bomhei->unk34) {
                dx = parent->unk20.x - parent->unk8.x;
                dz = parent->unk20.z - parent->unk8.z;
                dist = sqrtf((dx * dx) + (dz * dz));
                if (vel < dist) {
                    dx = vel * (dx / dist);
                    dz = vel * (dz / dist);
                }
                parent->unk8.x += dx;
                parent->unk8.z += dz;
                state = 0;
                if (0.0f < dist) {
                    state = 1;
                }
                if (state != parent->unk3C) {
                    parent->unk3C = state;
                    Hu3DMotionShiftSet(parent->unk0->model[0], parent->unk0->motion[parent->unk3C], 0, 8, HU3D_MOTATTR_LOOP);
                }
            }
            if (1750 < VECMagXZ(&bomhei->unk8)) {
                parent->unk4 = NULL;
                Hu3DModelAttrSet(obj->model[0], HU3D_ATTR_DISPOFF);
                fn_1_24(0x1000, obj->model[0]);
                omDelObjEx(lbl_1_bss_238, obj);
                return;
            }
            break;
    }
    omSetTra(obj, bomhei->unk8.x, bomhei->unk8.y, bomhei->unk8.z);
    omSetRot(obj, 0, bomhei->unk2C, 0);
    if (bomhei->unk38) {
        bomhei->unk38 = 0;
        Hu3DMotionTimeSet(obj->model[0], Hu3DMotionMaxTimeGet(obj->model[0]) * frandf());
        Hu3DModelAttrReset(obj->model[0], HU3D_ATTR_DISPOFF);
    }
}

s32 fn_1_ADDC(WorkBomhei2 *parent, WorkBomhei2 *bomhei)
{
    parent->unk4 = bomhei->unk0;
    bomhei->unk4 = parent->unk0;
    bomhei->unk40 = frandmod(3);
    bomhei->unk44 = 0;
    bomhei->unk14.x = 750.0f * ((0 > parent->unk8.x) ? -1 : 1);
    bomhei->unk14.z = 750.0f * ((0 > parent->unk8.z) ? -1 : 1);
    if (lbl_1_bss_204 & 0x1) {
        bomhei->unk8.x = 1400.0f * ((0 > parent->unk8.x) ? -1 : 1);
        bomhei->unk8.z = 750.0f * ((0 > parent->unk8.z) ? -1 : 1);
        bomhei->unk20.x = 750.0f * ((0 > parent->unk8.x) ? -1 : 1);
        bomhei->unk20.z = 1400.0f * ((0 > parent->unk8.z) ? -1 : 1);
    }
    else {
        bomhei->unk8.x = 750.0f * ((0 > parent->unk8.x) ? -1 : 1);
        bomhei->unk8.z = 1400.0f * ((0 > parent->unk8.z) ? -1 : 1);
        bomhei->unk20.x = 1400.0f * ((0 > parent->unk8.x) ? -1 : 1);
        bomhei->unk20.z = 750.0f * ((0 > parent->unk8.z) ? -1 : 1);
    }
    bomhei->unk2C = atan2d(bomhei->unk14.x - bomhei->unk8.x, bomhei->unk14.z - bomhei->unk8.z);
    bomhei->unk30 = bomhei->unk2C;

#ifdef NON_MATCHING
    return 0;
#endif
}

void fn_1_B234(omObjData *obj)
{
    WorkBomhei2 *bomhei = obj->data;
    if (NULL == bomhei->unk4) {
        bomhei->unk2C = atan2d(-bomhei->unk8.x, -bomhei->unk8.z);
        bomhei->unk48--;
        if (0.0f > bomhei->unk48) {
            WorkBomhei2 *bomheiNew;
            bomhei->unk48 = frandmod(REFRESH_RATE * 20) + REFRESH_RATE * 5;
            bomheiNew = fn_1_9CAC(fn_1_9EF4, 102);
            fn_1_ADDC(bomhei, bomheiNew);
        }
    }
    omSetTra(obj, bomhei->unk8.x, bomhei->unk8.y, bomhei->unk8.z);
    omSetRot(obj, 0, bomhei->unk2C, 0);
    if (bomhei->unk38) {
        bomhei->unk38 = 0;
        Hu3DMotionTimeSet(obj->model[0], Hu3DMotionMaxTimeGet(obj->model[0]) * frandf());
        Hu3DModelAttrReset(obj->model[0], HU3D_ATTR_DISPOFF);
    }
}

void fn_1_D70C(omObjData *obj);

void fn_1_BA2C(omObjData *obj)
{
    s32 i;
    if (omSysExitReq) {
        fn_1_1F58(-1);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
        obj->func = fn_1_D70C;
    }
    lbl_1_bss_204++;
    if (m461Bowser) {
        M461BowserUpdate();
    }
    switch (obj->work[0]) {
        case 1000:
            if (!WipeStatGet()) {
                Vec dir;
                obj->work[0]++;
                lbl_1_bss_1C = 0;
                lbl_1_bss_220 = lbl_1_data_C4;
                lbl_1_bss_208 = lbl_1_data_DC;
                VECSubtract(&lbl_1_bss_208, &lbl_1_bss_220, &dir);
                VECNormalize(&dir, &dir);
                HuAudFXListnerSetEX(&lbl_1_bss_220, &dir, 14000.0, 36000.0, 1000.0, 300.0, 300.0);
            }

            break;

        case 1001:
            lbl_1_bss_1C++;
            if (30.0f < lbl_1_bss_1C) {
                obj->work[0]++;
                lbl_1_bss_1C = 0;
            }
            break;

        case 1002:
            lbl_1_bss_1C++;
            fn_1_13DC(lbl_1_bss_1C / (REFRESH_RATE_F * 2), &lbl_1_data_D0);
            if ((REFRESH_RATE_F * 2) <= lbl_1_bss_1C) {
                obj->work[0]++;
                lbl_1_bss_1C = 0;
                fn_1_1350(&lbl_1_data_C4, &lbl_1_data_D0, &lbl_1_data_DC);
            }
            break;

        case 1003:
            if (lbl_1_bss_1FA < 0) {
                lbl_1_bss_1FA = MGSeqStartCreate();
                if (m461Bowser && m461Win < 0) {
                    m461Win = M461Text("Dodge the blasts! A blasted hero is out.\nBowser sends Bob-ombs and steers a big one.\nOne hero left after 60 seconds is enough.");
                    m461WinTime = lbl_1_bss_204;
                }
            }
            else {
                if (lbl_1_bss_1F4 < 0 && (MGSeqStatGet(lbl_1_bss_1FA) & 0x10)) {
                    fn_1_1F24(70);
                }
                if (MGSeqStatGet(lbl_1_bss_1FA) == 0) {
                    obj->work[0]++;
                    lbl_1_bss_1FA = -1;
                }
            }
            break;

        case 1004:
            lbl_1_bss_200++;
            fn_1_580(lbl_1_bss_1AC, 0, lbl_1_bss_200);
            if (m461Bowser) {
                if ((m461Out & 15) == 15 || M461_SECONDS * REFRESH_RATE <= lbl_1_bss_200) {
                    obj->work[0] = 1005;
                    lbl_1_bss_1C = 0;
                }
            }
            else if (lbl_1_bss_14 || (REFRESH_RATE * 600 - 1) <= lbl_1_bss_200) {
                obj->work[0] = 1005;
                lbl_1_bss_1C = 0;
            }
            fn_1_9854();
            break;

        case 1005:
            if (lbl_1_bss_1FA < 0) {
                lbl_1_bss_1FA = MGSeqFinishCreate();
                fn_1_1F58(100);
                if (m461Bowser) {
                    for (i = 0; i < 4; i++) {
                        GWPlayerCoinWinSet(i, (m461Out & (1 << i)) ? 0 : 10);
                    }
                }
                else {
                    mgRecordExtra = lbl_1_bss_200;
                }
            }
            else {
                lbl_1_bss_1C++;
                if (60.0f < lbl_1_bss_1C && !MGSeqStatGet(lbl_1_bss_1FA)) {
                    obj->work[0] = 1007;
                    if (m461Bowser) {
                        /* v17z25: no record; the heroes or Bowser celebrate */
                        if ((m461Out & 15) == 15) {
                            HuAudSStreamPlay(4);
                            M461BowserMotion(2);
                            HuAudFXPlay(BOWSER_SE_LAUGH);
                        }
                        else {
                            HuAudSStreamPlay(1);
                            HuAudFXPlay(BOWSER_SE_UPSET); /* v17z57 */
                        }
                        if (m461Win >= 0) {
                            HuWinKill(m461Win);
                        }
                        m461Win = M461Text((m461Out & 15) == 15 ? "Bowser blasted every hero!" : "The heroes made it!");
                        m461WinTime = lbl_1_bss_204;
                    }
                    else if (lbl_1_bss_1FC < lbl_1_bss_200) {
                        obj->work[0] = 1006;
                        fn_1_798(13);
                    }
                    lbl_1_bss_1FA = -1;
                    lbl_1_bss_1C = 0;
                }
            }
            break;

        case 1006:
            if (lbl_1_bss_1FA < 0) {
                lbl_1_bss_1FA = MGSeqRecordCreate(lbl_1_bss_1FC);
            }
            else {
                if (!MGSeqStatGet(lbl_1_bss_1FA)) {
                    obj->work[0]++;
                    lbl_1_bss_1C = 0;
                    lbl_1_bss_1FA = -1;
                }
            }
            break;

        case 1007:
            lbl_1_bss_1C++;
            if (210.0f < lbl_1_bss_1C) {
                if (m461Win >= 0) {
                    HuWinKill(m461Win);
                    m461Win = -1;
                }
                fn_1_1F58(-1);
                lbl_1_bss_1FA = -1;
                WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
                obj->func = fn_1_D70C;
            }
            break;

        default:
            OSReport("*** main mode error(%d)!!\n", obj->work[0]);
            break;
    }
    fn_1_A40();
}

void fn_1_C970(omObjData *obj)
{
    s32 i;
    obj->model[0] = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_M461, 0x00));
    Hu3DModelAttrSet(obj->model[0], HU3D_ATTR_NOCULL | HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(obj->model[0], HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(obj->model[0], 0);
    Hu3DModelShadowMapSet(obj->model[0]);
    omSetTra(obj, 0, 0, 0);
    omSetRot(obj, 0, 0, 0);
    obj->model[1] = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_M461, 0x01));
    Hu3DModelAttrSet(obj->model[1], HU3D_ATTR_NOCULL | HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(obj->model[1], HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(obj->model[1], 1);
    Hu3DModelShadowSet(obj->model[1]);
    Hu3DModelPosSet(obj->model[1], 0, 0, 0);
    Hu3DModelRotSet(obj->model[1], 0, 0, 0);
    fn_1_B4C(64, DATA_MAKE_NUM(DATADIR_M461, 0x09));
    fn_1_9EC();
    for (i = 0; i < 2; i++) {
        Hu3DModelAttrReset(obj->model[i], HU3D_ATTR_DISPOFF);
    }
    HuAudFXPlay(2085);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 60);
    obj->func = fn_1_BA2C;
}

void ObjectSetup(void)
{
    s32 i;
    s32 light;
    float angle;
    float radius;
    float radiusPrev;
    OSReport("******* M461 ObjectSetup *********\n");
    lbl_1_bss_238 = omInitObjMan(200, 8192);
    omGameSysInit(lbl_1_bss_238);
    lbl_1_bss_14 = FALSE;
    lbl_1_bss_18 = FALSE;
    lbl_1_bss_204 = 0;
    lbl_1_bss_1FA = -1;
    lbl_1_bss_1F8 = -1;
    lbl_1_bss_1F4 = -1;
    lbl_1_bss_10 = -1;
    lbl_1_bss_C = -1;
    lbl_1_bss_4 = 0;
    lbl_1_bss_8 = 2200;
    lbl_1_bss_0 = 2300;
    lbl_1_bss_200 = 0;
    lbl_1_bss_1FC = GWMGRecordGet(13);
    m461Bowser = BowserModeMGTake(BOWSER_MG_HAZARD) && bowserModeWork.mg_no == 461;
    m461Out = 0;
    m461Target = -1;
    m461Fuses = M461_FUSES;
    m461WalkWait = m461RunWait = m461BigWait = 0;
    m461Big = NULL;
    m461LastSpawn = NULL;
    m461AppUsed = 0;
    m461AppIdle = 0;
    m461SteerX = m461SteerY = 0.0f;
    m461AiWalk = 5 * REFRESH_RATE;
    m461AiRun = 9 * REFRESH_RATE;
    m461AiBig = 4 * REFRESH_RATE;
    m461AiFuse = -1;
    for (i = 0; i < 6; i++) {
        m461App[i] = 0xFF;
    }
    m461BowserMdl = -1;
    m461BowserMot[0] = m461BowserMot[1] = m461BowserMot[2] = -1;
    m461Win = -1;
    for (i = 0; i < 4; i++) {
        m461Players[i] = NULL;
        m461Hit[i] = 0;
        m461ComWait[i] = 0;
    }
    if (m461Bowser) {
        lbl_1_bss_1FC = M461_SECONDS * REFRESH_RATE; /* the top counter shows the goal */
        BowserModePadLive(1);
    }
    lbl_1_bss_1EC = -1;
    Hu3DCameraViewportSet(HU3D_CAM0, 0, 0, HU_FB_WIDTHF, HU_FB_HEIGHTF, 0, 1);
    Hu3DCameraPerspectiveSet(HU3D_CAM0, 30, 20, 30000, 1.2f);
    fn_1_1350(&lbl_1_data_A0, &lbl_1_data_AC, &lbl_1_data_B8);
    light = Hu3DGLightCreateV(&lbl_1_data_E8, &lbl_1_data_F4, &lbl_1_data_100);
    Hu3DGLightStaticSet(light, 1);
    Hu3DGLightInfinitytSet(light);
    Hu3DShadowCreate(30, 20, 30000);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowPosSet(&lbl_1_data_104, &lbl_1_data_11C, &lbl_1_data_110);
    fn_1_0();
    for (i = 0; i < M461_BOMB_MAX; i++) {
        lbl_1_bss_4C[i] = NULL;
    }
    for (i = 0; i < 20; i++) {
        s32 modelId;
        modelId = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_M461, 0x08));
        Hu3DModelAttrSet(modelId, HU3D_ATTR_DISPOFF);
        fn_1_24(12288, modelId);
    }
    for (i = 0; i < 3; i++) {
        lbl_1_bss_3C[i] = Hu3DModelCreateFile(lbl_1_data_1C8[i]);
        Hu3DModelAttrSet(lbl_1_bss_3C[i], HU3D_ATTR_NOCULL | HU3D_ATTR_DISPOFF);
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_2C[i] = Hu3DJointMotionFile(lbl_1_bss_3C[0], lbl_1_data_1D4[i]);
    }
    lbl_1_bss_28 = 0;
    lbl_1_bss_20 = 0;
    lbl_1_bss_24 = 10;
    angle = 360.0f * frandf();
    radiusPrev = -1;
    for (i = 0; i < lbl_1_bss_24; i++) {
        Vec pos;
        do {
            radius = frandmod(5);
        } while (radiusPrev == radius);
        radiusPrev = radius;
        pos.x = (200 + (100 * radius)) * sind(angle);
        pos.y = 0;
        pos.z = (200 + (100 * radius)) * cosd(angle);
        fn_1_956C(&pos, 360.0f * frandf(), (i == 0) ? 1 : 0, 3000, -1);
        angle += 36;
        if (360.0f <= angle) {
            angle -= 360.0f;
        }
    }
    for (i = 0; i < 4; i++) {
        WorkBomhei2 *bomhei2;
        if (m461Bowser && i == 3) {
            continue; /* v17z55: Bowser stands on that corner (-600, -600) */
        }
        bomhei2 = fn_1_9CAC(fn_1_B234, 103);
        bomhei2->unk8 = lbl_1_data_2F0[i];
        bomhei2->unk2C = atan2d(-bomhei2->unk8.x, -bomhei2->unk8.z);
        bomhei2->unk48 = frandmod(REFRESH_RATE * 20) + REFRESH_RATE * 5;
    }
    lbl_1_bss_9C = omAddObjEx(lbl_1_bss_238, 100, 1, 5, -1, fn_1_7328);
    lbl_1_bss_9C->work[0] = 0;
    if (m461Bowser) {
        lbl_1_bss_9C->data = NULL; /* M461Alive: not set up until its first frame */
        m461Players[0] = lbl_1_bss_9C;
        for (i = 1; i < 4; i++) {
            m461Players[i] = omAddObjEx(lbl_1_bss_238, 100, 1, 5, -1, fn_1_7328);
            m461Players[i]->work[0] = i;
            m461Players[i]->data = NULL;
        }
        M461BowserCreate();
    }
    lbl_1_bss_A0 = omAddObjEx(lbl_1_bss_238, 104, 2, 0, -1, fn_1_C970);
    lbl_1_bss_A0->work[0] = 1000;
    lbl_1_bss_1C = 0;
}

void fn_1_D70C(omObjData *obj)
{
    s32 i;
    if (WipeStatGet()) {
        return;
    }
    if (lbl_1_bss_1FA >= 0) {
        MGSeqKill(lbl_1_bss_1FA);
    }
    if (lbl_1_bss_1F8 >= 0) {
        MGSeqKill(lbl_1_bss_1F8);
    }
    MGSeqKillAll();
    HuAudAllStop();
    for (i = 0; i < 4; i++) {
        CharModelKill(lbl_1_data_0[GWPlayerCfg[i].character]);
    }
    omOvlReturnEx(1, 1);
}
