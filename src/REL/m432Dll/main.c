#include "REL/executor.h"
#include "game/chrman.h"
#include "game/disp.h"
#include "game/frand.h"
#include "game/memory.h"
#include "game/minigame_seq.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/wipe.h"
#include "game/bowser_mode.h"

#include "game/gamework.h"
#include "game/gamework_data.h"

#include "game/mapspace.h"
#include "game/pad.h"
#include "game/printfunc.h"

#include "game/hu3d.h"
#include "game/EnvelopeExec.h"
#include "game/ClusterExec.h"
#include "game/ShapeExec.h"

#include "game/esprite.h"
#include "game/sprite.h"

#include "ext_math.h"

#include "string.h"
#include "version.h"

#ifndef __MWERKS__
#include "game/audio.h"
#include "game/hsfex.h"

void HuSysVWaitSet(s16 vcount);
#endif

#undef ABS
#define ABS(x) ((0 > (x)) ? -(x) : (x))

typedef struct unk_bss_5D0_struct {
    /* 0x00 */ u16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ struct unk_bss_5D0_struct *unk04;
    /* 0x08 */ struct unk_bss_5D0_struct *unk08;
} UnkBss5D0Struct; // Size 0xC

typedef struct unk_bss_5B8_struct {
    /* 0x00 */ HU3DPARMANPARAM *unk00;
    /* 0x04 */ s32 *unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ struct unk_bss_5B8_struct *unk10;
    /* 0x14 */ struct unk_bss_5B8_struct *unk14;
} UnkBss5B8Struct; // Size 0x18

typedef struct {
    /* 0x00 */ u32 unk00;
    /* 0x04 */ s16 unk04;
} UnkBss428Struct; // Size 8

UnkBss5D0Struct lbl_1_bss_5D0;
UnkBss5B8Struct lbl_1_bss_5B8;
Process *lbl_1_bss_5B4;
Vec lbl_1_bss_5A8;
Vec lbl_1_bss_59C;
Vec lbl_1_bss_590;
Vec lbl_1_bss_584;
u32 lbl_1_bss_580;
s32 lbl_1_bss_57C;
u32 lbl_1_bss_578; // TODO maybe array?
s16 lbl_1_bss_576;
s16 lbl_1_bss_574;
s32 lbl_1_bss_570;
s32 lbl_1_bss_56C;
float lbl_1_bss_568;
s32 lbl_1_bss_528[16];
UnkBss428Struct lbl_1_bss_428[32];

void fn_1_0(void)
{
    lbl_1_bss_5D0.unk04 = NULL;
    lbl_1_bss_5D0.unk08 = NULL;
}

void fn_1_24(u16 arg0, s16 arg1)
{
    UnkBss5D0Struct *temp_r31;
    UnkBss5D0Struct *temp_r30;
    UnkBss5D0Struct *temp_r29;

    temp_r31 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(*temp_r31), MEMORY_DEFAULT_NUM);
    temp_r31->unk00 = arg0;
    temp_r31->unk02 = arg1;
    temp_r30 = &lbl_1_bss_5D0;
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
    UnkBss5D0Struct *var_r31;
    UnkBss5D0Struct *temp_r29;
    UnkBss5D0Struct *temp_r30;
    s16 temp_r28;

    var_r31 = lbl_1_bss_5D0.unk08;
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
    lbl_1_bss_5B8.unk10 = NULL;
    lbl_1_bss_5B8.unk14 = NULL;
}

void fn_1_174(s16 arg0, HU3DPARMANPARAM *arg1, s32 arg2, s32 arg3, s32 arg4, Vec *arg5, u8 arg6)
{
    UnkBss5B8Struct *temp_r27;
    UnkBss5B8Struct *var_r31;
    UnkBss5B8Struct *temp_r28;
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
    temp_r28 = &lbl_1_bss_5B8;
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
    UnkBss5B8Struct *var_r31;
    UnkBss5B8Struct *temp_r28;
    UnkBss5B8Struct *temp_r29;
    s32 i;

    var_r31 = lbl_1_bss_5B8.unk14;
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
        lbl_1_bss_428[i].unk00 = 0;
        lbl_1_bss_428[i].unk04 = -1;
    }
}

s16 fn_1_46C(s32 arg0)
{
    s32 i;

    for (i = 0; i < 32; i++) {
        if (arg0 == lbl_1_bss_428[i].unk00) {
            return Hu3DModelLink(lbl_1_bss_428[i].unk04);
        }
    }
    for (i = 0; i < 32; i++) {
        if (lbl_1_bss_428[i].unk00 == 0) {
            lbl_1_bss_428[i].unk00 = arg0;
            lbl_1_bss_428[i].unk04 = Hu3DModelCreateFile(arg0);
            return lbl_1_bss_428[i].unk04;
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
    lbl_1_bss_568 = 0.0f;
    lbl_1_bss_578 = lbl_1_bss_57C;
    GWMGRecordSet(arg0, lbl_1_bss_578);
    fn_1_580(lbl_1_bss_528, 7, lbl_1_bss_57C);
}

void fn_1_9EC(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        espDispOn(lbl_1_bss_528[i]);
    }
}

void fn_1_A40(void)
{
    float temp_f31;
    s32 i;

    if (0.0f <= lbl_1_bss_568) {
        lbl_1_bss_568 += 16.0f;
        temp_f31 = 1.0 + 0.2f * sind(lbl_1_bss_568);
        for (i = 7; i <= 14; i++) {
            espScaleSet(lbl_1_bss_528[i], temp_f31, temp_f31);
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
    lbl_1_bss_528[15] = espEntry(arg1, 0, 0);
    espTPLvlSet(lbl_1_bss_528[15], 0.5f);
    espColorSet(lbl_1_bss_528[15], 0, 0, 0);
    espPosSet(lbl_1_bss_528[15], temp_f31, temp_f30);
    temp_f31 = 248.0f;
    temp_f30 = arg0 - 8.0f;
    lbl_1_bss_528[14] = espEntry(DATA_MAKE_NUM(DATADIR_MGCONST, 55), 0, 0);
    espPosSet(lbl_1_bss_528[14], temp_f31 - 18.0f, temp_f30);
    for (i = 7; i <= 13; i++) {
        lbl_1_bss_528[i] = espEntry(DATA_MAKE_NUM(DATADIR_MGCONST, 48), 0, 0);
        espPosSet(lbl_1_bss_528[i], temp_f31, temp_f30);
        temp_f31 += 16.0f;
    }
    fn_1_580(lbl_1_bss_528, 7, lbl_1_bss_578);
    temp_f31 = 248.0f;
    temp_f30 = arg0 + 8.0f;
    for (i = 0; i <= 6; i++) {
        lbl_1_bss_528[i] = espEntry(DATA_MAKE_NUM(DATADIR_MGCONST, 49), 0, 0);
        espPosSet(lbl_1_bss_528[i], temp_f31, temp_f30);
        temp_f31 += 16.0f;
    }
    fn_1_580(lbl_1_bss_528, 0, 0);
    for (i = 0; i < 16; i++) {
        espDrawNoSet(lbl_1_bss_528[i], 0);
        espDispOff(lbl_1_bss_528[i]);
        espAttrSet(lbl_1_bss_528[i], HUSPR_ATTR_NOANIM);
        espPriSet(lbl_1_bss_528[i], 0x80 + i);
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
    lbl_1_bss_5A8 = *arg0;
    lbl_1_bss_590 = *arg2;
}

s32 fn_1_13DC(float arg0, Vec *arg1)
{
    Vec sp18;
    Vec spC;

    fn_1_11F4(arg0, &lbl_1_bss_5A8, &lbl_1_bss_59C, &sp18);
    fn_1_11F4(arg0, &lbl_1_bss_590, &lbl_1_bss_584, &spC);
    Hu3DCameraPosSetV(1, &sp18, arg1, &spC);
    if (1.0f <= arg0) {
        return 1;
    }
    else {
        lbl_1_bss_56C = 1;
        return 0;
    }
}

void fn_1_1710(float arg0, Vec *arg1)
{
    Vec sp18;
    Vec spC;

    fn_1_11F4(arg0, &lbl_1_bss_5A8, &lbl_1_bss_59C, &sp18);
    fn_1_11F4(arg0, &lbl_1_bss_590, &lbl_1_bss_584, &spC);
    fn_1_1350(&sp18, arg1, &spC);
    lbl_1_bss_56C = 1;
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
    lbl_1_bss_570 = HuAudSeqPlay(arg0);
}

void fn_1_1F58(s32 arg0)
{
    if (lbl_1_bss_570 >= 0) {
        if (arg0 < 0) {
            arg0 = 1000;
        }
        HuAudSeqFadeOut(lbl_1_bss_570, arg0);
    }
    lbl_1_bss_570 = -1;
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

/* v17z30: Dungeon Duos in Bowser Mode has 6 player objects (see below) */
s32 m432Bowser;
static s32 m432BowserCom;
#define M432_OBJ (m432Bowser ? 6 : 4)

s16 lbl_1_data_0[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
s32 lbl_1_data_10[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
float lbl_1_data_30[0xA] = { 70.0f, 70.0f, 70.0f, 70.0f, 70.0f, 70.0f, 70.0f, 70.0f, 70.0f, 100.0f };
float lbl_1_data_58[0xA] = {
    150.0f,
    170.0f,
    190.0f,
    170.0f,
    160.0f,
    150.0f,
    180.0f,
    200.0f,
    150.0f,
    200.0f,
};

// these are copied from m461Dll/main.c
typedef void (*PlayerOldHook)(omObjData *obj);
typedef Vec *(*PlayerOldPosHook)(omObjData *obj);

typedef struct work_playerold {
    omObjData *unk_00;
    PlayerOldHook unk_04;
    PlayerOldPosHook unk_08;
    PlayerOldHook unk_0C;
    PlayerOldHook unk_10;
    s32 *unk_14;
    s32 unk_18;
    s32 unk_1C;
    s32 unk_20;
    s32 unk_24;
    s32 unk_28;
    s32 unk_2C;
    s32 unk_30;
    s32 unk_34;
    s32 unk_38;
    s32 unk_3C;
    s32 unk_40;
    s32 unk_44;
    s32 unk_48;
    s32 unk_4C;
    Vec *unk_50;
    Vec unk_54;
    float unk_60;
    s32 unk_64;
    Vec *unk_68;
    Vec unk_6C;
    Vec unk_78;
    Vec unk_84;
    Vec unk_90;
    float unk_9C;
    float unk_A0;
    float unk_A4;
    float unk_A8;
    Vec unk_AC;
    float unk_B8;
    float unk_BC;
    float unk_C0;
} WorkPlayerOld;

typedef WorkPlayerOld *(*PlayerOldFind)(int no);

PlayerOldFind lbl_1_bss_424;
float lbl_1_bss_420;

void fn_1_23B4(WorkPlayerOld *player)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        if (player->unk_44 == player->unk_14[i]) {
            player->unk_40 = lbl_1_data_10[i];
            return;
        }
    }
    player->unk_40 = -1;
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
    *minDist = 10 * (player1->unk_BC + player2->unk_BC);
    fn_1_2418(minDist, state, 0, &player1->unk_6C, player1->unk_BC, &player2->unk_6C, player2->unk_BC);
    fn_1_2418(minDist, state, 1, &player1->unk_6C, player1->unk_C0 - player1->unk_BC, &player2->unk_6C, player2->unk_C0 - player2->unk_BC);
    fn_1_2418(minDist, state, 2, &player1->unk_6C, player1->unk_BC, &player2->unk_6C, player2->unk_C0 - player2->unk_BC);
    fn_1_2418(minDist, state, 3, &player1->unk_6C, player1->unk_C0 - player1->unk_BC, &player2->unk_6C, player2->unk_BC);
}

s32 fn_1_2824(WorkPlayerOld *player, WorkPlayerOld *player2)
{
    Vec dir;
    Vec dir2;
    float dist;

    player->unk_3C |= 0x1;
    player->unk_90.x = player->unk_20 / 4.0f;
    player->unk_90.z = -(float)player->unk_24 / 4.0f;
    if (player->unk_90.x != 0.0f || player->unk_90.z != 0.0f) {
#ifdef NON_MATCHING
        return (s32)(uintptr_t)player;
#else
        return;
#endif
    }
    VECSubtract(&player->unk_6C, &player2->unk_6C, &dir);
    dist = VECMagXZ(&dir);
    if (0.0f == dist) {
        dir.x = 0;
        dir.z = -1;
    }
    else {
        dir.x /= dist;
        dir.z /= dist;
    }
    VECSubtract(&player->unk_6C, &player->unk_78, &dir2);
    dist = VECMagXZ(&dir2);
    if (5 > dist) {
        dist = 5;
    }
    player->unk_90.x = dir.x * dist;
    player->unk_90.z = dir.z * dist;
}

void fn_1_2BD0(WorkPlayerOld *player, float arg1, float arg2)
{
    player->unk_38 = 1;
    player->unk_84.y = arg1;
    player->unk_A4 = arg2;
    if (player->unk_3C & 0x2) {
        player->unk_3C &= ~0x2;
    }
}

void fn_1_2C00(PlayerOldFind find, float yDist)
{
    lbl_1_bss_424 = find;
    lbl_1_bss_420 = yDist;
}

void fn_1_2C1C(WorkPlayerOld *player, omObjData *obj, s32 arg2, s32 arg3, s32 *arg4, s32 arg5, Vec *pos, float arg7)
{
    player->unk_00 = obj;
    player->unk_18 = arg2;
    player->unk_1C = arg3;
    player->unk_14 = arg4;
    player->unk_04 = NULL;
    player->unk_08 = NULL;
    player->unk_0C = NULL;
    player->unk_10 = NULL;
    player->unk_50 = NULL;
    player->unk_64 = 0;
    player->unk_68 = 0;
    player->unk_38 = 0;
    player->unk_3C = 0;
    player->unk_44 = arg5;
    player->unk_48 = 0;
    player->unk_4C = 0;
    fn_1_23B4(player);
    player->unk_9C = arg7;
    player->unk_6C = *pos;
    player->unk_78 = *pos;
    player->unk_84.x = 0;
    player->unk_84.y = 0;
    player->unk_84.z = 0;
    player->unk_B8 = 1;
    player->unk_A8 = 0;
    player->unk_BC = lbl_1_data_30[player->unk_1C];
    player->unk_C0 = lbl_1_data_58[player->unk_1C];
}

void fn_1_2DA8(WorkPlayerOld *player, PlayerOldHook func)
{
    player->unk_04 = func;
}

void fn_1_2DB0(WorkPlayerOld *player, PlayerOldPosHook func)
{
    player->unk_08 = func;
}

void fn_1_2DB8(WorkPlayerOld *player, PlayerOldHook func)
{
    player->unk_0C = func;
}

void fn_1_2DC0(WorkPlayerOld *player, PlayerOldHook func)
{
    player->unk_10 = func;
}

void fn_1_2DC8(WorkPlayerOld *player, s32 count, Vec *data)
{
    player->unk_64 = count;
    player->unk_68 = data;
}

void fn_1_2DD4(WorkPlayerOld *player)
{
    omSetTra(player->unk_00, player->unk_6C.x, player->unk_6C.y, player->unk_6C.z);
    omSetRot(player->unk_00, 0.0f, player->unk_9C, 0.0f);
}

/* v17z87 (Kyle: the invisible partner knocks Bowser off platforms): the
 * hidden partner never bumps into anyone and nobody bumps into him */
static WorkPlayerOld *m432NoBump;

void fn_1_2E34(WorkPlayerOld *player)
{
    BOOL addTime;
    s32 i;
    player->unk_3C &= ~0x100;
    if (player->unk_3C & 0x8) {
        return;
    }
    if ((m432NoBump != NULL) && (player == m432NoBump)) {
        return;
    }
    if (NULL == lbl_1_bss_424) {
        return;
    }
    addTime = FALSE;
    for (i = 0; i < M432_OBJ; i++) {
        WorkPlayerOld *player2 = lbl_1_bss_424(i);
        BOOL fixPos;
        float minDist;
        s32 state;
        if (player == player2) {
            continue;
        }
        if (player2->unk_3C & 0x8) {
            continue;
        }
        if ((m432NoBump != NULL) && (player2 == m432NoBump)) {
            continue;
        }
        fixPos = FALSE;
        fn_1_24F8(player, player2, &minDist, &state);
        if (minDist < player->unk_BC + player2->unk_BC) {
            if (state < 2) {
                fixPos = TRUE;
                if (player->unk_38 == 1) {
                    fn_1_2824(player, player2);
                }
            }
            else {
                if (state == 2 && player->unk_38 == 1) {
                    fn_1_2824(player, player2);
                    player->unk_3C |= 0x100;
                    player->unk_A4 = 0;
                    if (!(player2->unk_3C & 0x100)) {
                        player->unk_84.y = (20.0f*(80.3f/REFRESH_RATE));
                    }
                }
                if (state == 3) {
                    fixPos = TRUE;
                    if (player->unk_38 == 1) {
                        if (0.0f < player->unk_84.y) {
                            player->unk_84.y = 0.0f;
                        }
                        player->unk_A4 = 0;
                    }
                }
            }
        }
        if (fixPos) {
            Vec dir;
            addTime = TRUE;
            VECSubtract(&player->unk_6C, &player2->unk_6C, &dir);
            if (0.0f == minDist) {
                dir.x = 0;
                dir.z = -1;
            }
            else {
                dir.x /= minDist;
                dir.z /= minDist;
            }
            player->unk_6C.x = player2->unk_6C.x + (dir.x * (player->unk_BC + player2->unk_BC));
            player->unk_6C.z = player2->unk_6C.z + (dir.z * (player->unk_BC + player2->unk_BC));
        }
    }
    if (addTime) {
        player->unk_4C++;
    }
    else {
        player->unk_4C = 0;
    }
}

float fn_1_39C4(WorkPlayerOld *player, float arg2)
{
    Vec *pos;
    s32 i;
    AddX = 0.0f;
    AddZ = 0.0f;
    MapWall(player->unk_BC, player->unk_6C.x, arg2 + player->unk_BC, player->unk_6C.z);
    player->unk_6C.x += AddX;
    player->unk_6C.z += AddZ;
    if (NULL != player->unk_68) {
        for (pos = player->unk_68, i = 0; i < player->unk_64; i++, pos += 2) {
            int num = 0;
            if (pos[0].x == pos[1].x || pos[0].x > player->unk_6C.x || pos[1].x < player->unk_6C.x) {
                num++;
            }
            if (pos[0].y == pos[1].y || pos[0].y > player->unk_6C.y || pos[1].y < player->unk_6C.y) {
                num++;
            }
            if (pos[0].z == pos[1].z || pos[0].z > player->unk_6C.z || pos[1].z < player->unk_6C.z) {
                num++;
            }
            if (num == 3) {
                if (pos[0].x != pos[1].x) {
                    if (pos[0].x > player->unk_6C.x) {
                        player->unk_6C.x = pos[0].x + player->unk_BC;
                    }
                    if (pos[1].x < player->unk_6C.x) {
                        player->unk_6C.x = pos[1].x - player->unk_BC;
                    }
                }
                if (pos[0].y != pos[1].y) {
                    if (pos[0].y > player->unk_6C.y) {
                        player->unk_6C.y = pos[0].y;
                    }
                    if (pos[1].y < player->unk_6C.y) {
                        player->unk_6C.y = pos[1].y;
                    }
                }
                if (pos[0].z != pos[1].z) {
                    if (pos[0].z > player->unk_6C.z) {
                        player->unk_6C.z = pos[0].z + player->unk_BC;
                    }
                    if (pos[1].z < player->unk_6C.z) {
                        player->unk_6C.z = pos[1].z - player->unk_BC;
                    }
                }
            }
        }
    }
    return ABS(AddX) + ABS(AddZ);
}

void fn_1_3CE0(WorkPlayerOld *player, s32 *state, u32 *motAttr)
{
    *motAttr = HU3D_MOTATTR_LOOP;
    *state = 0;
    if (0.5f <= player->unk_A0) {
        if (7.0f <= player->unk_A0) {
            *state = 2;
        }
        else {
            *state = 1;
        }
    }

    if (player->unk_14[3] >= 0 && (player->unk_28 & 0x100)) {
        fn_1_2BD0(player, (20.0f*(80.3f/REFRESH_RATE)), 1);
        *motAttr = HU3D_MOTATTR_NONE;
        *state = 3;
    }
}

void fn_1_3DB8(WorkPlayerOld *player, s32 *state, u32 *motAttr)
{
    if (0.0f < player->unk_A4) {
        if (player->unk_2C & 0x100) {
            player->unk_A4++;
            if (4.0f < player->unk_A4) {
                player->unk_A4 = 0;
            }
            else {
                player->unk_84.y += 219.0f / REFRESH_RATE;
            }
        }
        else {
            player->unk_A4 = 0;
        }
    }
    player->unk_84.y += -146.0f / REFRESH_RATE;
    if (player->unk_14[5] >= 0 && (player->unk_28 & 0x140)) {
        player->unk_38 = 3;
        player->unk_84.y = 0;
        player->unk_3C &= ~0x3;
        player->unk_3C |= 0x4;
        *motAttr = HU3D_MOTATTR_NONE;
        *state = 5;
    }
}

void fn_1_3ECC(WorkPlayerOld *player, s32 *state, u32 *motAttr)
{
    if ((player->unk_3C & 0x1000) || Hu3DMotionEndCheck(player->unk_00->model[0])) {
        player->unk_3C &= ~0x3;
        if (player->unk_40 == 6) {
            player->unk_38 = 4;
            *motAttr = HU3D_MOTATTR_NONE;
            *state = 7;
        }
        else {
            player->unk_38 = 0;
            *motAttr = HU3D_MOTATTR_LOOP;
            *state = 0;
        }
    }
}

void fn_1_3F84(WorkPlayerOld *player, s32 *state, u32 *motAttr)
{
    if (Hu3DMotionShiftIDGet(player->unk_00->model[0]) < 0 && Hu3DMotionEndCheck(player->unk_00->model[0])) {
        fn_1_2BD0(player, 0.0f, 0.0f);
    }
}

void fn_1_4024(WorkPlayerOld *player, s32 *state, u32 *motAttr)
{
    if (Hu3DMotionShiftIDGet(player->unk_00->model[0]) < 0 && Hu3DMotionEndCheck(player->unk_00->model[0])) {
        player->unk_3C &= ~0x4;
        player->unk_38 = 0;
        *motAttr = HU3D_MOTATTR_LOOP;
        *state = 0;
    }
}

void fn_1_40C0(WorkPlayerOld *player)
{
    u32 motAttr = HU3D_MOTATTR_NONE;
    s32 state = -1;
    float temp_f28;
    float temp_f23;
    float temp_f22;
    Vec *pos;
    BOOL temp_r27;
    if (player->unk_3C & 0x1) {
        player->unk_84.x = player->unk_90.x;
        player->unk_84.z = player->unk_90.z;
    }
    else {
        player->unk_84.x = player->unk_20 / 4.0f;
        player->unk_84.z = -(float)player->unk_24 / 4.0f;
        if (player->unk_38 == 1 && 0.0f == player->unk_84.x && 0.0f == player->unk_84.z) {
            player->unk_84.x = 0.98f * (player->unk_6C.x - player->unk_78.x);
            player->unk_84.z = 0.98f * (player->unk_6C.z - player->unk_78.z);
        }
        if (player->unk_3C & 0x14) {
            player->unk_84.x = 0;
            player->unk_84.z = 0;
            player->unk_28 = 0;
        }
    }
    player->unk_78 = player->unk_6C;
    player->unk_A0 = VECMagXZ(&player->unk_84);
    if (0.5f <= player->unk_A0) {
        if (10.0f <= player->unk_A0) {
            player->unk_84.x /= player->unk_A0;
            player->unk_84.z /= player->unk_A0;
            player->unk_A0 = 10;
            player->unk_84.x = 10 * player->unk_84.x;
            player->unk_84.z = 10 * player->unk_84.z;
        }
    }
    else {
        player->unk_84.x = 0;
        player->unk_84.z = 0;
        player->unk_A0 = 0;
    }
    player->unk_84.x *= player->unk_B8;
    player->unk_84.z *= player->unk_B8;
    player->unk_A0 *= player->unk_B8;
    if (player->unk_3C & 0x800) {
        player->unk_28 |= 0x100;
        player->unk_2C |= 0x100;
        if (player->unk_38 == 1) {
            if (0.0f == player->unk_A4) {
                player->unk_3C &= ~0x800;
            }
        }
    }
    switch (player->unk_38) {
        case 0:
            fn_1_3CE0(player, &state, &motAttr);
            break;

        case 1:
            fn_1_3DB8(player, &state, &motAttr);
            break;

        case 2:
            fn_1_3ECC(player, &state, &motAttr);
            break;

        case 3:
            fn_1_3F84(player, &state, &motAttr);
            break;

        case 4:
            fn_1_4024(player, &state, &motAttr);
            break;

        default:
            OSReport("*** player action error(%d)!!\n", player->unk_38);
            break;
    }
    if (player->unk_3C & 0x2000) {
        player->unk_84.y = 0;
    }
    temp_f28 = 0;
    if (50.0f < ABS(player->unk_84.y)) {
        player->unk_84.y = 50.0f * ((0.0f > player->unk_84.y) ? -1 : 1);
    }
    if (player->unk_3C & 0x2) {
        Mtx rotMtx;
        MTXRotDeg(rotMtx, 'y', player->unk_50[2].x - player->unk_60);
        MTXMultVec(rotMtx, &player->unk_54, &player->unk_54);
        VECAdd(&player->unk_54, &player->unk_50[0], &player->unk_6C);
        player->unk_9C += player->unk_50[2].x - player->unk_60;
    }
    temp_f22 = player->unk_6C.y;
    VECAdd(&player->unk_6C, &player->unk_84, &player->unk_6C);
    if ((player->unk_3C & 0x1) == 0 && (0.0f != player->unk_84.x || 0.0f != player->unk_84.z)) {
        player->unk_9C = fn_1_1E20(player->unk_9C, atan2d(player->unk_84.x, player->unk_84.z), 0.4f * player->unk_B8);
    }
    temp_f28 += fn_1_39C4(player, temp_f22);
    if (nMap == 0) {
        player->unk_A8 = lbl_1_bss_420;
    }
    else {
        player->unk_A8 = MapPos(player->unk_6C.x, player->unk_6C.y, player->unk_6C.z, player->unk_C0, &player->unk_AC);
    }
    temp_r27 = FALSE;
    if (NULL != player->unk_08) {
        pos = player->unk_08(player->unk_00);
        if (NULL != pos) {
            if (player->unk_A8 < pos[1].y) {
                temp_r27 = TRUE;
                player->unk_50 = pos;
                player->unk_A8 = pos[1].y;
            }
        }
    }
    if (!temp_r27 && (player->unk_3C & 0x2)) {
        player->unk_3C &= ~0x2;
    }
    if (player->unk_38 == 1 && player->unk_A8 >= player->unk_6C.y) {
        player->unk_38 = 2;
        player->unk_3C &= ~0x3;
        player->unk_6C.y = player->unk_A8;
        player->unk_84.y = 0;
        motAttr = HU3D_MOTATTR_NONE;
        state = 4;
        if (player->unk_40 == 5) {
            state = 6;
            if (NULL != player->unk_10) {
                player->unk_10(player->unk_00);
            }
            if (player->unk_18 < 4) {
                omVibrate(player->unk_18, 12, 4, 2);
            }
        }
        if (player->unk_3C & 0x200) {
            state = -1;
            if (NULL != player->unk_0C) {
                player->unk_0C(player->unk_00);
            }
        }
        if (temp_r27) {
            player->unk_3C |= 0x2;
        }
    }
    temp_f23 = player->unk_6C.y - player->unk_A8;
    if (player->unk_38 == 0 && 10.0f < temp_f23) {
        if ((player->unk_3C & 0x2000) == 0) {
            if ((player->unk_3C & 0x400) != 0) {
                player->unk_3C |= 0x800;
            }
            else {
                fn_1_2BD0(player, 0.0f, 0.0f);
                motAttr = HU3D_MOTATTR_NONE;
                state = 3;
            }
        }
    }
    else if (temp_r27) {
        if (!(player->unk_3C & 0x2)) {
            player->unk_6C.y = player->unk_A8;
            player->unk_3C |= 0x2;
        }
    }
    fn_1_2E34(player);
    if (NULL != player->unk_04) {
        player->unk_04(player->unk_00);
    }
    temp_f28 += fn_1_39C4(player, player->unk_6C.y);
    if (player->unk_3C & 0x2) {
        player->unk_60 = player->unk_50[2].x;
        VECSubtract(&player->unk_6C, &player->unk_50[0], &player->unk_54);
    }
    if (0.0f != temp_f28) {
        player->unk_48++;
    }
    else {
        player->unk_48 = 0;
    }
    if (state >= 0 && player->unk_40 != state) {
        player->unk_40 = state;
        player->unk_44 = player->unk_14[player->unk_40];
        if (player->unk_44 >= 0 && !(player->unk_3C & 0x20)) {
            Hu3DMotionShiftSet(player->unk_00->model[0], player->unk_00->motion[player->unk_44], 0, 8, motAttr);
        }
    }
}

void fn_1_4ED8(WorkPlayerOld *player, s32 motNo)
{
    s32 i;
    player->unk_44 = motNo;
    player->unk_38 = 0;
    player->unk_3C &= 0x1400;
    player->unk_78 = player->unk_6C;
    player->unk_84.x = 0;
    player->unk_84.y = 0;
    player->unk_84.z = 0;
    fn_1_23B4(player);
    if (player->unk_40 == 3) {
        Hu3DModelAttrReset(player->unk_00->model[0], HU3D_MOTATTR_LOOP | HU3D_MOTATTR_PAUSE);
        Hu3DMotionSet(player->unk_00->model[0], player->unk_00->motion[player->unk_44]);
        Hu3DMotionTimeSet(player->unk_00->model[0], Hu3DMotionMaxTimeGet(player->unk_00->model[0]) - 1);
    }
    else if (player->unk_40 == 5) {
        player->unk_38 = 3;
        player->unk_3C |= 0x4;
        Hu3DModelAttrReset(player->unk_00->model[0], HU3D_MOTATTR_LOOP | HU3D_MOTATTR_PAUSE);
        Hu3DMotionSet(player->unk_00->model[0], player->unk_00->motion[player->unk_44]);
        Hu3DMotionTimeSet(player->unk_00->model[0], Hu3DMotionMaxTimeGet(player->unk_00->model[0]) - 1);
    }
    else {
        Hu3DModelAttrReset(player->unk_00->model[0], HU3D_MOTATTR_PAUSE);
        Hu3DMotionShiftSet(player->unk_00->model[0], player->unk_00->motion[player->unk_44], 0, 8, HU3D_MOTATTR_LOOP);
    }
}

void fn_1_5128(WorkPlayerOld *player, s32 attr)
{
    player->unk_3C |= attr;
}

void fn_1_5138(WorkPlayerOld *player, s32 attr)
{
    player->unk_3C &= ~attr;
}

#include "REL/m432data.h"

typedef struct UnkBss0Struct {
    /* 0x000 */ omObjData *unk_00;
    /* 0x004 */ omObjData *unk_04;
    /* 0x008 */ omObjData *unk_08;
    /* 0x00C */ omObjData *unk_0C;
    /* 0x010 */ UnkM432DllBss0SubStruct *unk_10[2];
    /* 0x018 */ s32 unk_18;
    /* 0x01C */ Vec unk_1C;
    /* 0x028 */ Vec unk_28;
    /* 0x034 */ Vec unk_34;
    /* 0x040 */ Vec unk_40;
    /* 0x04C */ Vec unk_4C;
    /* 0x058 */ Vec unk_58;
    /* 0x064 */ float unk_64;
    /* 0x068 */ float unk_68;
    /* 0x06C */ float unk_6C;
    /* 0x070 */ float unk_70;
    /* 0x074 */ float unk_74;
    /* 0x078 */ float unk_78;
    /* 0x07C */ float unk_7C;
    /* 0x080 */ float unk_80;
    /* 0x084 */ float unk_84;
    /* 0x088 */ Vec unk_88[4][3];
    /* 0x118 */ Vec unk_118;
    /* 0x124 */ float unk_124;
    /* 0x128 */ float unk_128;
    /* 0x12C */ float unk_12C;
    /* 0x130 */ Vec unk_130[8];
    /* 0x190 */ Vec unk_190;
    /* 0x19C */ Vec unk_19C;
    /* 0x1A8 */ Vec unk_1A8;
    /* 0x1B4 */ s32 unk_1B4;
    /* 0x1B8 */ s32 unk_1B8;
    /* 0x1BC */ s32 unk_1BC;
    /* 0x1C0 */ Vec unk_1C0;
    /* 0x1CC */ s32 unk_1CC;
    /* 0x1D0 */ s32 unk_1D0;
    /* 0x1D4 */ float unk_1D4;
    /* 0x1D8 */ s32 unk_1D8;
    /* 0x1DC */ float unk_1DC;
    /* 0x1E0 */ float unk_1E0;
    /* 0x1E4 */ float unk_1E4;
    /* 0x1E8 */ float unk_1E8;
    /* 0x1EC */ float unk_1EC;
    /* 0x1F0 */ float unk_1F0[2];
} UnkBss0Struct; /* size = 0x1F8 */

typedef struct UnkM432DllStruct {
    WorkPlayerOld unk_00;
    s32 *unk_C4;
    UnkM432DllBss0SubStruct *unk_C8;
    UnkM432DllData1794Struct *unk_CC;
    UnkM432DllBss0SubStruct *unk_D0;
    s32 unk_D4[10];
    s32 unk_FC;
    s32 unk_100;
    float unk_104;
    float unk_108;
    float unk_10C;
    float unk_110;
    float unk_114;
    s32 unk_118[9];
    Vec unk_13C;
    float unk_148;
    float unk_14C;
    float unk_150;
    float unk_154;
    float unk_158;
    float unk_15C;
    float unk_160;
    float unk_164;
    s32 unk_168;
    s32 unk_16C;
    s32 unk_170;
    s32 unk_174;
    s32 unk_178;
    s32 unk_17C;
    s32 unk_180;
    s32 unk_184;
    s32 unk_188;
    s32 unk_18C;
    s32 unk_190;
    s32 unk_194;
    s32 unk_198; /* v17z30: 0 = racing, 1 = waiting to take over, 2 = handed over */
} UnkM432DllStruct;

typedef struct UnkM432DllStruct2 {
    Vec unk_00;
    float unk_0C;
    float unk_10;
    float unk_14;
    float unk_18;
} UnkM432DllStruct2; /* size = 0x1C */

void fn_1_10250(omObjData *object);
void fn_1_153BC(void);
void fn_1_1615C(omObjData *object);
void fn_1_6F28(UnkBss0Struct *arg0);
void fn_1_93BC(UnkM432DllStruct *arg0);

omObjData *lbl_1_bss_41C;
omObjData **lbl_1_bss_418;
omObjData *lbl_1_bss_414;
// data UnkM432DllStruct
omObjData **lbl_1_bss_410;
s32 lbl_1_bss_40C;
ANIMDATA *lbl_1_bss_408;
s16 lbl_1_bss_404;
s16 lbl_1_bss_402;
s16 lbl_1_bss_400;
s32 lbl_1_bss_3FC;
s32 lbl_1_bss_3F8;
s32 lbl_1_bss_3F4;
float lbl_1_bss_3F0;
UnkBss0Struct lbl_1_bss_0[2];

/* ---- v17z30: Dungeon Duos, Bowser Mode -------------------------------------
 * A relay race against Bowser. Left side: the heroes. Two of them start and
 * open the doors and turn the platforms for each other; the other two wait
 * just past the platforms, take over when their partner reaches them and do
 * the warp pipes and the balloon pump. Right side: Bowser runs track A from
 * his controller and an invisible minion (a COM) runs track B. Bowser opens
 * his own doors by mashing B in front of them (v17z30b, Kyle's ask); the
 * minion's doors open on their own and Bowser's platforms turn by themselves. Objects 4 and 5 are Bowser and the minion: players 4 and 5,
 * characters no hero plays, never used to index GWPlayerCfg. */
#define M432_BOWSER 4
#define M432_MINION 5
#define M432_BOWSER_PUMP 1.5f  /* v17z90: Bowser's pump strokes against a hero's */
#define M432_BOWSER_SCALE 0.8f /* a guess, to be tuned on Kyle's TV */
#define M432_DOOR_AUTO 0.25f   /* a minion's door opens in about 2 seconds */
#define M432_LEVER_PRESS 0.625f /* Bowser's door: 40 presses of B (v17z30c, Kyle: twice the heroes' 20) */
#define M432_LEVER_COM 0.1f    /* the computer playing Bowser: about 4 seconds */
#define M432_LEVER_REACH 450.0f
#define M432_SPIN_AUTO 0.3f    /* v17z61 (Kyle: too fast): each platform turns 0.3 degrees a frame, one full turn in 20 s.
                                * Was 0.5 on every panel, and both of Bowser's lanes have a panel per platform, so 1.0 */
#define M432_PARK_Z -10900.0f  /* where the second pair waits, past the platforms */
static s32 m432FreeChr[2];
static s32 m432Order[4];
static s32 m432Swapped[2];
static s32 m432Idle;
/* v17z92 (Kyle: "switch to the volleyball Bowser, he needs the volleyball
 * jump animations, and a pump animation"). Bowser is the Beach Volley Folly
 * model (m433 file 97) now, as in The Great Deflate and Hop or Pop, with
 * its idle, walk, run, spike jump, match won and match lost. His model
 * copies whichever of its 11 motions the hidden character is showing
 * (m432MotMap), so he jumps when it jumps and celebrates when it does.
 * The pump is a stand-in: the first quarter second of his volleyball dig
 * (m433 slot 5), moved back and forth by the pump stroke the way the game
 * moves a hero's pump motion. A pose fitted to the handle, as Fish n' Drips
 * has, needs measuring on the Deck. */
#define M432_BMOT_IDLE 0
#define M432_BMOT_WALK 1
#define M432_BMOT_RUN 2
#define M432_BMOT_JUMP 3
#define M432_BMOT_PUMP 4
#define M432_BMOT_WIN 5
#define M432_BMOT_LOSE 6
#define M432_BMOT_MAX 7
#define M432_JUMP_START 22.0f /* the spike jump without its wind-up, as The Great Deflate plays it */
#define M432_JUMP_HANG 30.0f  /* the frame he is held on while Lakitu carries him */
/* v17z97: only if the fitted pump pose (m432PoseOk) cannot be used */
#define M432_PUMP_F0 0.0f     /* the dig: arms low ... */
#define M432_PUMP_F1 15.0f    /* ... to arms up */
#define M432_RUN_SPEED 1.3f   /* his run cycle against 10 units a frame; a guess */
static s16 m432BowserMdl = -1;
static s16 m432BowserMot[M432_BMOT_MAX];
static s32 m432BowserMotCur;
static s32 m432BowserHid; /* the hidden character's motion last frame */
/* the hidden character's motions (lbl_1_data_108): idle, walk, run, jump,
 * landing, door lever, carried by Lakitu, crank, pump, won, lost */
static const s8 m432MotMap[0xB] = {
    M432_BMOT_IDLE, M432_BMOT_WALK, M432_BMOT_RUN, M432_BMOT_JUMP, -1, M432_BMOT_IDLE,
    M432_BMOT_JUMP, M432_BMOT_IDLE, M432_BMOT_PUMP, M432_BMOT_WIN, M432_BMOT_LOSE,
};
static s32 m432ParkInit[6];
static s32 m432ParkEnd[6];
static Vec m432ParkPos[6];
static s32 m432CoinsDone;

static s32 M432IsCom(UnkM432DllStruct *p)
{
    if (p->unk_188 == M432_BOWSER) {
        return m432BowserCom;
    }
    if (p->unk_188 >= 4) {
        return 1;
    }
    return GWPlayerCfg[p->unk_188].iscom;
}

static s32 M432Diff(UnkM432DllStruct *p)
{
    if (p->unk_188 == M432_BOWSER) {
        return 2;
    }
    if (p->unk_188 >= 4) {
        return 3;
    }
    return GWPlayerCfg[p->unk_188].diff;
}

static s32 M432Hidden(UnkM432DllStruct *p)
{
    return m432Bowser && p->unk_188 >= 4;
}

void fn_1_5148(UnkM432DllStruct *arg0)
{
    s32 var_r31;

    arg0->unk_D0 = 0;
    arg0->unk_FC = 0;
    arg0->unk_100 = 0;
    arg0->unk_10C = 0.0f;
    for (var_r31 = 0; var_r31 < 0xA; var_r31++) {
        arg0->unk_D4[var_r31] = -1;
    }
}

UnkM432DllStruct *fn_1_51A8(s32 arg0)
{
    s32 var_r31;
    UnkM432DllStruct *var_r30;

    for (var_r31 = 0; var_r31 < M432_OBJ; var_r31++) {
        var_r30 = lbl_1_bss_410[var_r31]->data;
        if (var_r30->unk_198 != 0) {
            continue; /* v17z30: waiting or handed over */
        }
        if (arg0 == var_r30->unk_184) {
            return var_r30;
        }
    }
    return NULL;
}

UnkM432DllBss0SubStruct *fn_1_5208(s32 arg0, UnkM432DllBss0SubStruct *arg1)
{
    UnkM432DllBss0SubStruct *var_r31;
    s32 var_r30;
    s32 var_r29;

    for (var_r30 = 0; var_r30 < 2; var_r30++) {
        var_r31 = lbl_1_bss_0[arg0].unk_10[var_r30];
        for (var_r29 = 0; var_r29 < 0x1F; var_r29++, var_r31++) {
            if (strcmp(arg1->unk_04, var_r31->unk_00) == 0) {
                return var_r31;
            }
        }
    }
    return NULL;
}

static inline void fn_1_52B8_inline(Vec *arg0, float arg8, float arg9, float argA)
{
    arg0->x = arg8;
    arg0->y = arg9;
    arg0->z = argA;
}

void fn_1_52B8(UnkM432DllBss0SubStruct *arg0, Vec *arg1)
{
    Mtx sp8;

    fn_1_52B8_inline(arg1, 0.0f, 0.0f, arg0->unk_1C);
    MTXRotRad(sp8, 0x79, 0.017453292f * arg0->unk_18);
    MTXMultVec(sp8, arg1, arg1);
    VECAdd(&arg0->unk_2C, arg1, arg1);
}

void fn_1_5364(s32 arg0, omObjData *object)
{
    if (lbl_1_bss_0[arg0].unk_1D8 >= 0) {
        lbl_1_bss_0[arg0].unk_1DC -= 1.0f / REFRESH_RATE;
        if (0.0f >= lbl_1_bss_0[arg0].unk_1DC) {
            HuAudFXStop(lbl_1_bss_0[arg0].unk_1D8);
            lbl_1_bss_0[arg0].unk_1D8 = -1;
        }
        else {
            HuAudFXPitchSet(lbl_1_bss_0[arg0].unk_1D8, (s32)(8191.0f * lbl_1_bss_0[arg0].unk_1DC));
            HuAudFXVolSet(lbl_1_bss_0[arg0].unk_1D8, (s32)(127.0f * lbl_1_bss_0[arg0].unk_1DC));
        }
    }
    lbl_1_bss_0[arg0].unk_88[0][2].x = lbl_1_bss_0[arg0].unk_80;
    lbl_1_bss_0[arg0].unk_88[1][2].x = lbl_1_bss_0[arg0].unk_80;
    Hu3DModelRotSet(object->model[20], 0.0f, lbl_1_bss_0[arg0].unk_80, 0.0f);
    fn_1_1D18(object->model[20], "m432_13-player2A", &lbl_1_bss_0[arg0].unk_88[0][1]);
    fn_1_1D18(object->model[20], "m432_13-player2B", &lbl_1_bss_0[arg0].unk_88[1][1]);
    lbl_1_bss_0[arg0].unk_88[2][2].x = lbl_1_bss_0[arg0].unk_84;
    lbl_1_bss_0[arg0].unk_88[3][2].x = lbl_1_bss_0[arg0].unk_84;
    Hu3DModelRotSet(object->model[21], 0.0f, lbl_1_bss_0[arg0].unk_84, 0.0f);
    fn_1_1D18(object->model[21], "m432_13-player2C", &lbl_1_bss_0[arg0].unk_88[2][1]);
    fn_1_1D18(object->model[21], "m432_13-player2C", &lbl_1_bss_0[arg0].unk_88[3][1]);
}

void fn_1_576C(s32 arg0, omObjData *arg1)
{
    float var_f31 = lbl_1_bss_0[arg0].unk_124 * (Hu3DMotionMaxTimeGet(arg1->model[22]) / 1000.0f);
    lbl_1_bss_0[arg0].unk_128 += 0.02f * (var_f31 - lbl_1_bss_0[arg0].unk_128);
    Hu3DMotionTimeSet(arg1->model[22], lbl_1_bss_0[arg0].unk_128);
}

void fn_1_5848(UnkM432DllStruct *var_r28, UnkM432DllBss0SubStruct *var_r31)
{
    s32 sp20;
    float var_f31;
    float var_f30;

    s32 var_r30;
    s32 var_r27;
    UnkM432DllStruct *var_r26;
    UnkM432DllBss0SubStruct *var_r25;
    UnkBss0Struct *var_r24;
    s32 var_r21;
    s32 var_r20;
    char **var_r19;
    u8 *var_r18;

    var_r20 = var_r31->unk_1C;
    var_r26 = fn_1_51A8(var_r28->unk_184 ^ 1);
    var_r24 = &lbl_1_bss_0[var_r28->unk_184 >> 1];
    sp20 = var_r24->unk_1B8;
    var_r27 = 6;
    var_r18 = lbl_1_data_4F0;
    var_r19 = lbl_1_data_440;
    if ((var_r31->unk_14 & 4) != 0) {
        sp20 = var_r24->unk_1BC;
        var_r27 = 0xA;
        var_r18 = lbl_1_data_504;
        var_r19 = lbl_1_data_4C8;
    }
    var_r30 = frandmod(var_r27 - 1);
    for (var_r21 = 0; var_r21 < (var_r27 - 1); var_r21++) {
        var_r30 = (var_r30 + 1) % (var_r27 - 1);
        if ((var_r20 != var_r30) && (sp20 != var_r30) && (var_r30 != var_r18[var_r20])) {
            var_r31->unk_04 = var_r19[var_r30];
            var_r25 = fn_1_5208(var_r28->unk_184 >> 1, var_r31);
            var_f31 = var_r26->unk_00.unk_6C.x - var_r25->unk_2C.x;
            var_f30 = var_r26->unk_00.unk_6C.z - var_r25->unk_2C.z;
            if (200.0f < sqrtf((var_f31 * var_f31) + (var_f30 * var_f30))) {
                break;
            }
        }
    }
    (void)var_r31;
    (void)var_r31;
    (void)var_r31;
}

void fn_1_5BAC(UnkM432DllStruct *arg0, omObjData *object, UnkM432DllBss0SubStruct *arg2, UnkM432DllBss0SubStruct *arg3)
{
    Vec sp8[2];
    float var_f31;

    var_f31 = arg2->unk_20.y;
    if (25.0f <= arg3->unk_38) {
        var_f31 -= 400.0f;
    }
    else {
        var_f31 -= 8.0f * arg3->unk_38;
    }
    if ((arg2->unk_20.y == var_f31) && (0.0f > arg2->unk_2C.y) && (-1.0f < arg2->unk_2C.y)) {
        arg2->unk_2C.y = 0.0f;
        HuAudFXPlay(0x699);
    }
    arg2->unk_2C.y += 0.25f * (var_f31 - arg2->unk_2C.y);
    if ((arg2->unk_40 < 0) && ((arg2->unk_20.y - 200.0f) > arg2->unk_2C.y)) {
        fn_1_52B8_inline(&sp8[0], arg2->unk_2C.x - 80.0f, arg2->unk_20.y, arg2->unk_2C.z);
        fn_1_52B8_inline(&sp8[1], 80.0f + arg2->unk_2C.x, arg2->unk_20.y, arg2->unk_2C.z);
        fn_1_174(lbl_1_bss_404, &lbl_1_data_1814, 4, 4, 2, sp8, 0);
        HuAudFXPlay(0x69A);
    }
    Hu3DModelPosSet(object->model[arg2->unk_08], arg2->unk_2C.x, arg2->unk_2C.y, arg2->unk_2C.z);
    if ((arg2->unk_20.y - 399.0f) > arg2->unk_2C.y) {
        arg0->unk_17C++;
        arg2->unk_14 = 0;
    }
}

void fn_1_5F2C(UnkM432DllStruct *arg0, UnkM432DllBss0SubStruct *arg1)
{
    float var_f31;
    float var_f30;
    UnkBss0Struct *var_r28;
    s32 var_r25;
    s32 var_r22;
    char *var_r24;

    if ((arg0->unk_180 == 0x7D3) && !(arg1->unk_2C.y <= arg0->unk_00.unk_6C.y)) {
        var_r28 = &lbl_1_bss_0[arg0->unk_184 >> 1];
        var_f31 = arg0->unk_00.unk_6C.x - arg1->unk_2C.x;
        var_f30 = arg0->unk_00.unk_6C.z - arg1->unk_2C.z;
        if (sqrtf((var_f31 * var_f31) + (var_f30 * var_f30)) < 100.0f) {
            arg0->unk_00.unk_3C |= 0x18;
            arg0->unk_180 = 0x7D7;
            arg0->unk_C4 = NULL;
            var_r22 = arg1->unk_1C;
            var_r25 = var_r28->unk_1B8;
            var_r24 = lbl_1_data_440[5];
            if (arg1->unk_14 & 4) {
                var_r25 = var_r28->unk_1BC;
                var_r24 = lbl_1_data_4C8[9];
            }
            if (var_r22 == var_r25) {
                arg1->unk_04 = var_r24;
            }
            else {
                fn_1_5848(arg0, arg1);
            }
            arg0->unk_C8 = fn_1_5208(arg0->unk_184 >> 1, arg1);
            arg0->unk_D4[arg0->unk_FC] = arg1->unk_44 - arg0->unk_17C;
            arg0->unk_FC = (arg0->unk_FC + 1) % 10;
        }
    }
}

void fn_1_623C(UnkBss0Struct *arg0, s32 arg1, UnkM432DllStruct *arg2, UnkM432DllStruct *arg3)
{
    UnkM432DllBss0SubStruct *sp3C;
    float var_f29;
    float var_f28;
    float var_f27;
    float var_f23;
    UnkM432DllBss0SubStruct *var_r31;
    UnkM432DllStruct *var_r29;
    omObjData *var_r28;
    s32 var_r26;
    s32 var_r19;

    var_f29 = 0.0f;
    var_f28 = 0.0f;
    var_f27 = 0.0f;
    var_r28 = arg0->unk_04;
    for (var_r26 = 0; var_r26 < 2; var_r26++) {
        var_r29 = fn_1_51A8((var_r26 + (arg1 * 2)));
        for (var_r31 = arg0->unk_10[var_r26], var_r19 = 0; var_r19 < 0x1F; var_r19++, var_r31++) {
            if (var_r31->unk_14 & 0x600) {
                if (1.0f < var_r31->unk_3C) {
                    var_r31->unk_3C = 1.0f;
                }
                var_r31->unk_38 = var_r31->unk_38 + var_r31->unk_3C;
                var_r31->unk_3C = var_r31->unk_3C - 0.05f;
                if (0.0f > var_r31->unk_3C) {
                    var_r31->unk_3C = 0.0f;
                }
                if (var_r31->unk_14 & 0x400) {
                    var_f29 += var_r31->unk_38;
                }
                if (var_r31->unk_14 & 0x200) {
                    var_f28 += var_r31->unk_38;
                }
            }
            if (var_r31->unk_14 & 0x800) {
                var_f27 += var_r31->unk_38;
            }
            if (NULL != var_r31->unk_04) {
                sp3C = fn_1_5208(arg1, var_r31);
                switch (var_r31->unk_14) {
                    case 3:
                        break;
                    case 1:
                        fn_1_5BAC(var_r29, var_r28, var_r31, sp3C);
                        break;
                    case 2:
                    case 4:
                        fn_1_5F2C(var_r29, var_r31);
                        break;
                }
            }
        }
    }
    arg0->unk_80 = 80.0f + -var_f29;
    arg0->unk_84 = 160.0f + -var_f28;
    fn_1_5364(arg1, var_r28);
    arg0->unk_124 = var_f27;
    if (1000.0f <= arg0->unk_124) {
        arg0->unk_124 = 1000.0f;
    }
    var_f23 = lbl_1_bss_0[arg1].unk_124 * (Hu3DMotionMaxTimeGet(var_r28->model[22]) / 1000.0f);
    lbl_1_bss_0[arg1].unk_128 += 0.02f * (var_f23 - lbl_1_bss_0[arg1].unk_128);
    Hu3DMotionTimeSet(var_r28->model[22], lbl_1_bss_0[arg1].unk_128);
    if ((lbl_1_bss_3FC < 0) && (1000.0f <= arg0->unk_124)) {
        lbl_1_bss_3FC = arg2->unk_184 & 2;
        arg2->unk_17C += 4;
        arg3->unk_17C += 4;
    }
}

void fn_1_6D34(UnkBss0Struct *arg0, UnkM432DllStruct *arg1, Vec *arg2)
{
    float var_f31;
    float var_f30;
    float var_f28;
    float var_f27;
    s32 var_r31;

    var_f27 = 100000.0f;
    for (var_r31 = 0; var_r31 < 8; var_r31++) {
        var_f31 = arg1->unk_00.unk_6C.x - arg0->unk_130[var_r31].x;
        var_f30 = arg1->unk_00.unk_6C.z - arg0->unk_130[var_r31].z;
        var_f28 = sqrtf((var_f31 * var_f31) + (var_f30 * var_f30));
        if (var_f27 > var_f28) {
            var_f27 = var_f28;
            *arg2 = arg0->unk_130[var_r31];
        }
    }
}

void fn_1_6F28(UnkBss0Struct *arg0)
{
    float var_f31;
    float var_f30;
    float var_f26;
    float var_f23;

    UnkM432DllStruct *var_r30 = arg0->unk_08->data;

    if (arg0->unk_1B4 < 0) {
        fn_1_6D34(arg0, var_r30, &arg0->unk_190);
        var_r30->unk_00.unk_3C |= 8;
        var_r30->unk_180 = 0x7D9;
        arg0->unk_190.y = 3000.0f;
        arg0->unk_19C = arg0->unk_190;
        arg0->unk_1B4 = 0;
        Hu3DModelRotSet(arg0->unk_04->model[25], 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrReset(arg0->unk_04->model[25], HU3D_ATTR_DISPOFF);
    }
    if (m432Bowser && (arg0->unk_08 != NULL)) {
        /* v17z90 (Kyle): Lakitu is not seen while he fishes out Bowser's
         * hidden partner; he shows again for anyone else */
        if (((UnkM432DllStruct *)arg0->unk_08->data)->unk_188 > M432_BOWSER) {
            Hu3DModelAttrSet(arg0->unk_04->mdlId[25], HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrReset(arg0->unk_04->mdlId[25], HU3D_ATTR_DISPOFF);
        }
    }
    switch (arg0->unk_1B4) {
        case 0:
            fn_1_40C0(&var_r30->unk_00);
            var_f23 = var_r30->unk_00.unk_6C.y - arg0->unk_19C.y;
            arg0->unk_190.y += 0.03f * var_f23;
            if (50.0f > ABS(var_f23)) {
                arg0->unk_1B4++;
                arg0->unk_1A8 = arg0->unk_1C0;
                arg0->unk_1A8.y += 900.0f;
                arg0->unk_1A8.z -= 150.0f;
                var_r30->unk_00.unk_6C = arg0->unk_19C;
                var_r30->unk_00.unk_9C = 0.0f;
                Hu3DMotionShiftSet(arg0->unk_08->model[0], arg0->unk_08->motion[6], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            }
            break;
        case 1:
            if (50.0f > (0.0f > (arg0->unk_1A8.y - arg0->unk_190.y) ? -(arg0->unk_1A8.y - arg0->unk_190.y) : arg0->unk_1A8.y - arg0->unk_190.y)) {
                arg0->unk_1B4++;
            }
            break;
        case 2:
            arg0->unk_1A8.y += 0.1f * (((900.0f + arg0->unk_1C0.y) - 200.0f) - arg0->unk_1A8.y);
            if (((900.0f + arg0->unk_1C0.y) - 190.0f) > arg0->unk_1A8.y) {
                arg0->unk_1B4++;
                var_r30->unk_16C = 1;
                var_r30->unk_180 = 0x7D3;
                fn_1_4ED8(&var_r30->unk_00, 0);
                var_r30->unk_00.unk_3C |= 0x210;
                if (NULL != arg0->unk_0C) {
                    arg0->unk_1B4 = 4;
                    arg0->unk_08 = arg0->unk_0C;
                    var_r30 = arg0->unk_08->data;
                    fn_1_6D34(arg0, var_r30, &arg0->unk_1A8);
                    var_r30->unk_00.unk_3C |= 8;
                    var_r30->unk_180 = 0x7D9;
                }
            }
            break;
        case 3:
            arg0->unk_1A8.y += 10.0f;
            if ((2000.0f + arg0->unk_1C0.y) < arg0->unk_1A8.y) {
                arg0->unk_08 = NULL;
                Hu3DModelAttrSet(arg0->unk_04->model[25], HU3D_ATTR_DISPOFF);
                return;
            }
            break;
        case 4:
            fn_1_40C0(&var_r30->unk_00);
            var_f31 = arg0->unk_1A8.x - arg0->unk_190.x;
            var_f30 = arg0->unk_1A8.z - arg0->unk_190.z;
            arg0->unk_190.x += 0.05f * var_f31;
            arg0->unk_190.y += 0.01f * (arg0->unk_1A8.y - arg0->unk_190.y);
            arg0->unk_190.z += 0.05f * var_f30;
            if (20.0f > sqrtf((var_f31 * var_f31) + (var_f30 * var_f30))) {
                arg0->unk_19C = arg0->unk_190;
                arg0->unk_1B4 = 0;
            }
            break;
    }
    if ((arg0->unk_1B4 > 0) && (arg0->unk_1B4 < 4)) {
        if (arg0->unk_1B4 < 3) {
            var_r30->unk_00.unk_6C = arg0->unk_19C;
            fn_1_2DD4(&var_r30->unk_00);
        }
        var_f23 = 0.03f * (arg0->unk_1A8.y - arg0->unk_190.y);
        arg0->unk_190.y += var_f23;
        if (arg0->unk_1C0.y < arg0->unk_190.y) {
            var_f26 = (arg0->unk_1A8.y - arg0->unk_190.y) / 900.0f;
            if (0.1f > var_f26) {
                var_f26 = 0.1f;
            }
            if (1.0f < var_f26) {
                var_f26 = 1.0f;
            }
            var_f26 = 1.0f - var_f26;
            arg0->unk_190.x += 0.03f * var_f26 * (arg0->unk_1A8.x - arg0->unk_190.x);
            arg0->unk_190.z += 0.03f * var_f26 * (arg0->unk_1A8.z - arg0->unk_190.z);
        }
    }
    Hu3DModelPosSet(arg0->unk_04->model[25], arg0->unk_190.x, arg0->unk_190.y, arg0->unk_190.z);
    fn_1_1D18(arg0->unk_04->model[25], "g008m2_000-itemhook_sao", &arg0->unk_19C);
}

void fn_1_7C1C(UnkBss0Struct *var_r31, UnkM432DllStruct *var_r30, UnkM432DllStruct *var_r29)
{
    float var_f31;
    float var_f30;
    /* v17z82 (Kyle: Bowser still stuck, held back by his invisible partner):
     * on Bowser's side only Bowser counts. Every "both of you" check for
     * moving to the next room looks at Bowser twice instead. */
    UnkM432DllStruct *c30 = var_r30;
    UnkM432DllStruct *c29 = var_r29;
    float z0 = var_r31->unk_1F0[0];
    float z1 = var_r31->unk_1F0[1];

    if (m432Bowser && (var_r31 == &lbl_1_bss_0[1])) {
        c30 = fn_1_51A8(2);
        if (c30 != NULL) {
            c29 = c30;
            z0 = z1 = c30->unk_00.unk_6C.z;
        }
        else {
            c30 = var_r30;
        }
    }

    if ((var_r31->unk_7C == 0.0f) && ((0.0f < var_r31->unk_70) || (0.0f > var_r31->unk_74))) {
        if (0.0f < var_r31->unk_70) {
            var_r31->unk_28.y += 0.05f * (var_r31->unk_70 - var_r31->unk_28.y);
            if (2.0f
                > (0.0f > (var_r31->unk_70 - var_r31->unk_28.y) ? -(var_r31->unk_70 - var_r31->unk_28.y) : var_r31->unk_70 - var_r31->unk_28.y)) {
                var_r31->unk_28.y = var_r31->unk_70;
                var_r31->unk_70 = 0.0f;
            }
        }
        if (0.0f > var_r31->unk_74) {
            var_r31->unk_28.z += 0.05f * (var_r31->unk_74 - var_r31->unk_28.z);
            if (2.0f
                > (0.0f > (var_r31->unk_74 - var_r31->unk_28.z) ? -(var_r31->unk_74 - var_r31->unk_28.z) : var_r31->unk_74 - var_r31->unk_28.z)) {
                var_r31->unk_28.z = var_r31->unk_74;
                var_r31->unk_74 = 0.0f;
            }
        }
    }
    else {
        var_f30 = var_r31->unk_1EC / var_r31->unk_1E8;
        if (265.0f > var_f30) {
            var_f31 = 0.2f * (265.0f - var_f30);
            if (1.0f <= ABS(var_f31)) {
                var_r31->unk_28.z -= var_f31;
            }
        }
        switch (var_r31->unk_18) {
            case 0:
                if ((-7100.0f > var_r31->unk_28.z) && ((-7750.0f < z0) || (-7750.0f < z1))) {
                    var_r31->unk_28.z = -7100.0f;
                }
                if ((-7750.0f >= z0) && (-7750.0f >= z1)) {
                    var_r31->unk_18++;
                    var_r31->unk_74 = -8700.0f;
                    var_r30->unk_17C += 3;
                    var_r30->unk_15C = -7750.0f;
                    var_r29->unk_17C += 3;
                    var_r29->unk_15C = -7750.0f;
                    fn_1_1D18(var_r31->unk_04->model[3], "m432_00-n1", &var_r31->unk_1C0);
                    return;
                }
                break;
            case 1:
                if ((-9500.0f > var_r31->unk_28.z) && ((-10200.0f < z0) || (-10200.0f < z1))) {
                    var_r31->unk_28.z = -9500.0f;
                }
                if ((-10200.0f >= z0) && (-10200.0f >= z1)) {
                    var_r31->unk_18++;
                    var_r31->unk_74 = -11100.0f;
                    var_r30->unk_17C += 3;
                    var_r30->unk_15C = -10200.0f;
                    var_r29->unk_17C += 3;
                    var_r29->unk_15C = -10200.0f;
                    return;
                }
                break;
            case 2:
                if ((-11500.0f > var_r31->unk_28.z) && ((-12300.0f < z0) || (-12300.0f < z1))) {
                    var_r31->unk_28.z = -11500.0f;
                }
                if ((NULL != c30->unk_C8) && (c30->unk_C8->unk_14 & 8) && (NULL != c29->unk_C8) && ((c29->unk_C8->unk_14 & 8) != 0)
                    && (c30->unk_00.unk_38 == 0) && (c29->unk_00.unk_38 == 0)) {
                    var_r31->unk_18++;
                    var_r31->unk_1E4 = c30->unk_C8->unk_2C.y;
                    var_r31->unk_74 = -13500.0f;
                    var_r31->unk_70 = c30->unk_C8->unk_2C.y;
                    var_r30->unk_17C += 6;
                    var_r29->unk_17C += 6;
                    return;
                }
                break;
            case 3:
                if ((-13700.0f > var_r31->unk_28.z) && ((-14400.0f < z0) || (-14400.0f < z1))) {
                    var_r31->unk_28.z = -13700.0f;
                }
                if ((NULL != c30->unk_C8) && (c30->unk_C8->unk_14 & 0x10) && (NULL != c29->unk_C8) && (c29->unk_C8->unk_14 & 0x10)
                    && (c30->unk_00.unk_38 == 0) && (c29->unk_00.unk_38 == 0)) {
                    var_r31->unk_18++;
                    var_r31->unk_1E4 = c30->unk_C8->unk_2C.y;
                    var_r31->unk_74 = -15700.0f;
                    var_r31->unk_78 = 0.0f;
                    var_r31->unk_7C = 120.0f;
                    var_r31->unk_4C = var_r31->unk_28;
                    var_r31->unk_34 = var_r31->unk_1C;
                    var_r31->unk_58.x = var_r31->unk_28.x;
                    var_r31->unk_58.y = 400.0f + c30->unk_C8->unk_2C.y;
                    var_r31->unk_58.z = -15700.0f;
                    var_r31->unk_40 = var_r31->unk_58;
                    var_r31->unk_40.y = 800.0f + c30->unk_C8->unk_2C.y;
                    var_r31->unk_40.z += 3800.0f;
                    var_r30->unk_17C += 0xA;
                    var_r30->unk_148 = 0.0f;
                    fn_1_52B8(&lbl_1_bss_0[var_r30->unk_184 >> 1].unk_10[var_r30->unk_184 & 1][0x1B], &var_r30->unk_13C);
                    var_r29->unk_17C += 0xA;
                    var_r29->unk_148 = 0.0f;
                    fn_1_52B8(&lbl_1_bss_0[var_r29->unk_184 >> 1].unk_10[var_r29->unk_184 & 1][0x1B], &var_r29->unk_13C);
                }
                break;
        }
    }
}

s32 fn_1_8540(UnkM432DllStruct *arg0)
{
    if (arg0->unk_17C >= 0x1F) {
        return -1;
    }
    if (arg0->unk_17C >= 0x1B) {
        return 3;
    }
    if (arg0->unk_17C >= 0xB) {
        return 2;
    }
    if (arg0->unk_17C >= 5) {
        return 1;
    }
    if (arg0->unk_17C >= 1) {
        return 0;
    }
    return -1;
}

UnkM432DllBss0SubStruct *fn_1_85AC(UnkM432DllStruct *arg0, UnkBss0Struct *arg1)
{
    UnkM432DllBss0SubStruct *var_r31 = arg1->unk_10[arg0->unk_184 & 1];
    s32 var_r30;
    for (var_r30 = 0; var_r30 < 0x1F; var_r30++, var_r31++) {
        if ((arg0->unk_17C <= var_r30) && (var_r31->unk_14 & 0xF00)) {
            return var_r31;
        }
    }
    return NULL;
}

float fn_1_861C(UnkM432DllStruct *arg0, UnkBss0Struct *arg1, Vec *arg2)
{
    float var_f31;
    float var_f30;
    float var_f27;
    float var_f28;
    s32 var_r31;

    var_f28 = 100000.0f;
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        var_f31 = arg0->unk_00.unk_6C.x - arg1->unk_88[var_r31][1].x;
        var_f30 = arg0->unk_00.unk_6C.z - arg1->unk_88[var_r31][1].z;
        var_f27 = sqrtf((var_f31 * var_f31) + (var_f30 * var_f30));
        if (var_f28 > var_f27) {
            var_f28 = var_f27;
            *arg2 = arg1->unk_88[var_r31][1];
        }
    }
    return var_f28;
}

void fn_1_8814(UnkM432DllStruct *arg0, s32 arg1, Vec *arg2)
{
    float var_f31;
    float var_f30;
    float var_f28;
    float var_f27;

    var_f27 = 72.0f * arg0->unk_CC->unk_04;
    var_f31 = arg2->x - arg0->unk_00.unk_6C.x;
    var_f30 = arg2->z - arg0->unk_00.unk_6C.z;
    var_f31 *= 4.0f;
    var_f30 *= 4.0f;
    var_f28 = sqrtf((var_f31 * var_f31) + (var_f30 * var_f30));
    if (var_f27 < var_f28) {
        var_f31 = var_f27 * (var_f31 / var_f28);
        var_f30 = var_f27 * (var_f30 / var_f28);
    }
    arg0->unk_00.unk_20 = var_f31;
    arg0->unk_00.unk_24 = -var_f30;
}

void fn_1_8A14(UnkM432DllStruct *arg0, s32 arg1, UnkM432DllBss0SubStruct *arg2)
{
    Vec spC;

    if (NULL != arg2) {
        spC = arg2->unk_2C;
        if (arg2->unk_14 & 0xF00) {
            fn_1_52B8(arg2, &spC);
        }
        fn_1_8814(arg0, 0, &spC);
    }
}

UnkM432DllBss0SubStruct *fn_1_8CB4(UnkM432DllStruct *arg0, UnkM432DllStruct *arg1, UnkBss0Struct *arg2)
{
    s32 var_r30;
    UnkM432DllBss0SubStruct *var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;
    s32 var_r25;
    s32 var_r24;
    s32 var_r21;
    s32 var_r20;
    s32 var_r19;

    var_r29 = NULL;
    if (arg0->unk_17C < 0x1F) {
        var_r29 = &arg2->unk_10[arg0->unk_184 & 1][arg0->unk_17C];
    }
    if (NULL == var_r29) {
        return NULL;
    }
    if (var_r29->unk_14 & 2) {
        var_r28 = 5;
        var_r27 = arg2->unk_1B8;
        var_r26 = 0;
        var_r25 = 5;
    }
    else {
        var_r28 = 9;
        var_r27 = arg2->unk_1BC;
        var_r26 = 0;
        var_r25 = 9;
        if (-14100.0f < arg0->unk_00.unk_6C.z) {
            var_r26 = 3;
            var_r25 = 9;
        }
        if (-13700.0f < arg0->unk_00.unk_6C.z) {
            var_r26 = 0;
            var_r25 = 6;
        }
        if (-13300.0f < arg0->unk_00.unk_6C.z) {
            var_r26 = 0;
            var_r25 = 3;
        }
    }
    var_r30 = frandmod(var_r28);
    for (var_r21 = 0; var_r21 < var_r28; var_r21++) {
        var_r30 = (var_r30 + 1) % var_r28;
        if ((var_r26 <= var_r30) && (var_r25 > var_r30)
            && ((arg0->unk_100 != 0) || ((var_r27 != var_r30) && (((var_r29->unk_14 & 4) == 0) || (var_r30 <= 3))))) {
            var_r24 = arg0->unk_FC;
            var_r19 = 0;
            for (var_r20 = 0; var_r20 < arg0->unk_CC->unk_18; var_r20++) {
                var_r24--;
                if (var_r24 < 0) {
                    var_r24 += 0xA;
                }
                if (var_r30 == arg0->unk_D4[var_r24]) {
                    var_r19 = 1;
                }
            }
            if (var_r19 == 0) {
                break;
            }
        }
    }
    if ((var_r21 == var_r28) || (var_r27 == var_r30)) {
        var_r30 = frandmod(var_r28);
        while (var_r30 == var_r27) {
            var_r30 = (var_r30 + 1) % var_r28;
        }
    }
    if (arg0->unk_CC->unk_1C < arg0->unk_100) {
        var_r30 = var_r27;
    }
    if (NULL != arg1->unk_C8) {
        if (var_r29->unk_14 & 2) {
            if (arg1->unk_C8->unk_14 & 8) {
                var_r30 = var_r27;
            }
        }
        else if (arg1->unk_C8->unk_14 & 0x10) {
            var_r30 = var_r27;
        }
    }
    arg0->unk_100++;
    (void)var_r26;
    (void)var_r25;
    return &var_r29[var_r30];
}

void fn_1_8F3C(UnkM432DllStruct *arg0, UnkBss0Struct *arg1, UnkM432DllBss0SubStruct *arg2, Vec *arg3)
{
    *arg3 = arg2->unk_2C;
    if (arg0->unk_00.unk_48 >= 0x14) {
        if (-12200.0f < arg0->unk_00.unk_6C.z) {
            arg3->x = arg1->unk_28.x;
        }
        else if ((-13300.0f < arg0->unk_00.unk_6C.z) && (-13400.0f > arg2->unk_2C.z)) {
            arg3->x = arg1->unk_28.x - 500.0f;
        }
        else if ((-13700.0f < arg0->unk_00.unk_6C.z) && (-13800.0f > arg2->unk_2C.z)) {
            arg3->x = 500.0f + arg1->unk_28.x;
        }
        else if ((-13500.0f > arg0->unk_00.unk_6C.z) && (-13400.0f < arg2->unk_2C.z)) {
            arg3->x = 500.0f + arg1->unk_28.x;
            return;
        }
    }
}

void fn_1_906C(UnkM432DllStruct *var_r31, UnkM432DllBss0SubStruct *var_r27)
{
    float var_f31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    var_r30 = 0;
    var_r29 = 0;
    var_r28 = 0;
    switch (var_r27->unk_14 & 0xF00) {
        case 0x100:
            var_r30 = 0x200;
            var_r29 = 0x200;
            break;
        case 0x400:
            var_r30 = 0x800;
            var_r29 = 0x800;
            var_r28 = 1;
            break;
        case 0x200:
            var_r30 = 0x400;
            var_r29 = 0x400;
            var_r28 = 1;
            break;
        case 0x800:
            if ((var_r31->unk_CC->unk_14 >= var_r31->unk_154) && (var_r31->unk_CC->unk_10 > var_r31->unk_158)) {
                var_r31->unk_00.unk_34 = 0x96;
            }
            else if ((var_r31->unk_CC->unk_10 <= var_r31->unk_154) && (var_r31->unk_CC->unk_14 >= var_r31->unk_158)) {
                var_r31->unk_00.unk_34 = 0x96;
            }
            else {
                var_r31->unk_00.unk_30 = 0x96;
            }
            if (var_r31->unk_CC->unk_0C < frandf()) {
                var_r31->unk_104 *= 0.99f;
            }
            if (var_r31->unk_CC->unk_00 > lbl_1_bss_57C) {
                var_r31->unk_104 *= 0.99f;
            }
            else {
                var_r31->unk_104 *= 1.01f;
            }
            if (0.5f > var_r31->unk_104) {
                var_r31->unk_104 = 0.5f;
            }
            if (1.0f < var_r31->unk_104) {
                var_r31->unk_104 = 1.0f;
            }
            var_r31->unk_00.unk_30 = var_r31->unk_00.unk_30 * var_r31->unk_104;
            var_r31->unk_00.unk_34 = var_r31->unk_00.unk_34 * var_r31->unk_104;
            break;
    }
    if ((var_r28 != 0) && M432Hidden(var_r31)) {
        return; /* v17z61: the hidden partner never turns platforms, they turn on their own */
    }
    var_r31->unk_108 -= 1.0f;
    if (0.0f > var_r31->unk_108) {
        var_f31 = var_r31->unk_CC->unk_08;
        if ((var_r28 != 0) && (M432Diff(var_r31) == 3)) {
            var_f31 = lbl_1_data_17D4.unk_08;
        }
        var_r31->unk_108 = var_f31 * (0.9f + (frandf() / 2));
        var_r31->unk_00.unk_28 |= var_r30;
        var_r31->unk_00.unk_2C |= var_r29;
    }
}

void fn_1_93BC(UnkM432DllStruct *arg0)
{
    Vec spF8;
    float spD0;

    float var_f31;
    float var_f30;

    UnkM432DllBss0SubStruct *var_r30;
    UnkBss0Struct *var_r29;
    UnkM432DllBss0SubStruct *var_r28;
    UnkM432DllStruct *var_r27;
    s32 var_r20;

#ifdef NON_MATCHING
    var_r30 = NULL;
#endif

    if (NULL != arg0->unk_CC) {
        var_r27 = fn_1_51A8(arg0->unk_184 ^ 1);
        var_r29 = &lbl_1_bss_0[arg0->unk_184 >> 1];
        var_r20 = 1;
        switch (fn_1_8540(arg0)) {
            case 0:
                var_r30 = fn_1_85AC(arg0, var_r29);
                fn_1_8A14(arg0, 0, var_r30);
                break;
            case 1:
                var_r28 = fn_1_85AC(arg0, var_r29);
                if (NULL != var_r28) {
                    var_r30 = var_r28;
                    if (((NULL == arg0->unk_C8) && (NULL != var_r27->unk_C8)) || ((var_r28->unk_2C.z - 400.0f) > arg0->unk_00.unk_6C.z)) {
                        var_r30++;
                    }
                    else if ((var_r28->unk_2C.z - 1350.0f) > var_r27->unk_00.unk_6C.z) {
                        var_r30++;
                        var_r20 = 0;
                    }
                    if ((1400.0f < (var_r28->unk_2C.z - arg0->unk_00.unk_6C.z)) && (1400.0f < (var_r28->unk_2C.z - var_r27->unk_00.unk_6C.z))) {
                        var_r20 = 0;
                        arg0->unk_00.unk_24 = 0x48;
                    }
                    else {
                        if (((var_r28->unk_2C.z - 175.0f) > arg0->unk_00.unk_6C.z) && ((var_r28->unk_2C.z - 1350.0f) < arg0->unk_00.unk_6C.z)) {
                            if (((var_r29->unk_28.x - 20.0f) < arg0->unk_00.unk_6C.x) && ((20.0f + var_r29->unk_28.x) > arg0->unk_00.unk_6C.x)
                                && ((var_r28->unk_2C.z - 1000.0f) > arg0->unk_00.unk_6C.z)) {
                                arg0->unk_00.unk_24 = 0x48;
                            }
                            if ((var_r28->unk_2C.z - 1100.0f) > arg0->unk_00.unk_6C.z) {
                                arg0->unk_00.unk_28 |= 0x100;
                                arg0->unk_00.unk_2C |= 0x100;
                                fn_1_8A14(arg0, 0, var_r30);
                            }
                            else {
                                spD0 = fn_1_861C(arg0, var_r29, &spF8);
                                if ((arg0->unk_00.unk_BC < spD0) && (400.0f > spD0)) {
                                    arg0->unk_00.unk_28 |= 0x100;
                                    arg0->unk_00.unk_2C |= 0x100;
                                    fn_1_8814(arg0, 0, &spF8);
                                }
                            }
                        }
                        else {
                            fn_1_8A14(arg0, 0, var_r30);
                        }
                        if (((var_r28->unk_2C.z - 175.0f) < arg0->unk_00.unk_6C.z) && (arg0->unk_00.unk_A8 < arg0->unk_00.unk_6C.y)) {
                            arg0->unk_00.unk_20 = 0;
                            arg0->unk_00.unk_24 = 0;
                        }
                    }
                }
                break;
            case 2:
                var_r20 = 0;
                arg0->unk_10C -= 1.0f;
                if (NULL == arg0->unk_D0) {
                    arg0->unk_D0 = fn_1_8CB4(arg0, var_r27, var_r29);
                }
                if (arg0->unk_10C == 1.0f) {
                    arg0->unk_D0 = fn_1_8CB4(arg0, var_r27, var_r29);
                }
                if (NULL != arg0->unk_D0) {
                    fn_1_8F3C(arg0, var_r29, arg0->unk_D0, &spF8);
                    fn_1_8814(arg0, 0, &spF8);
                    if (arg0->unk_00.unk_3C & 1) {
                        arg0->unk_10C = 20.0f + (20.0f * (arg0->unk_184 & 1));
                    }
                    var_f31 = arg0->unk_00.unk_6C.x - arg0->unk_D0->unk_2C.x;
                    var_f30 = arg0->unk_00.unk_6C.z - arg0->unk_D0->unk_2C.z;
                    spD0 = sqrtf((var_f31 * var_f31) + (var_f30 * var_f30));
                    if ((200.0f > spD0) || (arg0->unk_00.unk_4C > 0x14) || (arg0->unk_00.unk_48 > 0xC8)) {
                        arg0->unk_00.unk_28 |= 0x100;
                        arg0->unk_00.unk_2C |= 0x100;
                    }
                    if (50.0f > spD0) {
                        arg0->unk_00.unk_20 = 0;
                        arg0->unk_00.unk_24 = 0;
                    }
                    if (0.0f < arg0->unk_10C) {
                        arg0->unk_00.unk_20 = 0;
                        arg0->unk_00.unk_24 = 0;
                        arg0->unk_00.unk_28 &= 0xFFFFFEFF;
                        arg0->unk_00.unk_2C &= 0xFFFFFEFF;
                    }
                }
                break;
            case 3:
                var_r30 = fn_1_85AC(arg0, var_r29);
                break;
        }
        if ((var_r20 != 0) && (NULL != var_r30)) {
            fn_1_906C(arg0, var_r30);
        }
    }
}

float fn_1_A974(UnkM432DllStruct *var_r31)
{
    Vec sp14;
    Vec sp8;

    sp14 = var_r31->unk_00.unk_6C;
    sp14.y = lbl_1_bss_0[var_r31->unk_184 >> 1].unk_28.y;
    Hu3D3Dto2D(&sp14, lbl_1_data_A0[var_r31->unk_184 >> 1], &sp8);
    return sp8.y;
}

WorkPlayerOld *fn_1_AA00(int no)
{
    return &((UnkM432DllStruct *)lbl_1_bss_410[no]->data)->unk_00;
}

void fn_1_AA1C(omObjData *object)
{
    float var_f31;
    UnkM432DllStruct *var_r31;
    UnkM432DllBss0SubStruct *var_r30;
    s32 var_r29;

    var_r31 = object->data;
    var_f31 = lbl_1_bss_0[var_r31->unk_184 >> 1].unk_28.z - 750.0f;
    if (var_f31 > var_r31->unk_00.unk_6C.z) {
        var_r31->unk_00.unk_6C.z = var_f31;
    }
    var_f31 = 900.0f + lbl_1_bss_0[var_r31->unk_184 >> 1].unk_28.z;
    if (var_f31 < var_r31->unk_00.unk_6C.z) {
        var_r31->unk_00.unk_6C.z = var_f31;
    }
    if (var_r31->unk_15C < var_r31->unk_00.unk_6C.z) {
        var_r31->unk_00.unk_6C.z = var_r31->unk_15C;
    }
    var_r30 = lbl_1_bss_0[var_r31->unk_184 >> 1].unk_10[var_r31->unk_184 & 1];
    if ((var_r31->unk_184 & 1) != 0) {
        lbl_1_bss_0[var_r31->unk_184 >> 1].unk_1E0 = 0.0f;
    }
    for (var_r29 = 0; var_r29 < 0x1F; var_r29++, var_r30++) {
        if ((var_r31->unk_17C <= var_r29) && ((var_r30->unk_14 & 1) != 0)) {
            var_f31 = 170.0f + var_r30->unk_2C.z;
            if (var_f31 > var_r31->unk_00.unk_6C.z) {
                var_r31->unk_00.unk_6C.z = var_f31;
            }
            if ((var_r31->unk_184 & 1) && (lbl_1_bss_0[var_r31->unk_184 >> 1].unk_1E0 > (var_r30->unk_2C.z - 170.0f))) {
                lbl_1_bss_0[var_r31->unk_184 >> 1].unk_1E0 = var_r30->unk_2C.z - 170.0f;
            }
        }
    }
    if (((var_r31->unk_184 & 1) == 0) && (lbl_1_bss_0[var_r31->unk_184 >> 1].unk_28.x < var_r31->unk_00.unk_6C.x)
        && (0.0f > lbl_1_bss_0[var_r31->unk_184 >> 1].unk_1E0) && (lbl_1_bss_0[var_r31->unk_184 >> 1].unk_1E0 < var_r31->unk_00.unk_6C.z)) {
        var_r31->unk_00.unk_6C.z = lbl_1_bss_0[var_r31->unk_184 >> 1].unk_1E0;
    }
}

Vec *fn_1_ACC8(omObjData *object)
{
    float var_f31;
    float var_f30;
    float var_f27;

    UnkM432DllStruct *var_r31;
    UnkBss0Struct *var_r30;
    s32 var_r29;
    UnkM432DllStruct *var_r28;

    var_r28 = object->data;
    var_r31 = var_r28;
    var_r30 = &lbl_1_bss_0[var_r28->unk_184 >> 1];
    for (var_r29 = 0; var_r29 < 4; var_r29++) {
        if ((var_r31->unk_00.unk_6C.y <= var_r30->unk_88[var_r29][1].y)
            && ((var_r31->unk_00.unk_6C.y + (var_r31->unk_00.unk_BC / 2)) >= var_r30->unk_88[var_r29][1].y)) {
            var_f31 = var_r31->unk_00.unk_6C.x - var_r30->unk_88[var_r29][1].x;
            var_f30 = var_r31->unk_00.unk_6C.z - var_r30->unk_88[var_r29][1].z;
            var_f27 = sqrtf((var_f31 * var_f31) + (var_f30 * var_f30));
            if (var_f27 < (var_r31->unk_00.unk_BC + var_r30->unk_88[var_r29][2].y)) {
                return &var_r30->unk_88[var_r29][0];
            }
        }
    }
    return NULL;
}

void fn_1_AF28(omObjData *object)
{
    UnkM432DllStruct *var_r31 = object->data;
    var_r31->unk_16C = 0;
    var_r31->unk_00.unk_3C &= 0xFFFFFFEF;
    fn_1_4ED8(&var_r31->unk_00, 0);
}

#ifdef __MWERKS__
#include "src/REL/executor.c"
#endif

void fn_1_B234(void)
{
    UnkM432DllStruct *var_r31;
    s32 var_r30;

    if (HuPadBtn[0] & 2) {
        lbl_1_bss_57C = 300 * REFRESH_RATE;
    }
    print8(0x18, 0x20, 1.5f, "COUNT:%d MODE:%d MES:%d", lbl_1_bss_580, lbl_1_bss_41C->work[0], lbl_1_bss_576);
    print8(0x18, 0x30, 1.5f, "%f %f %f %f", lbl_1_bss_0[0].unk_64, lbl_1_bss_0[0].unk_68, lbl_1_bss_0[0].unk_6C, lbl_1_bss_0[0].unk_28.z);
    print8(0x18, 0x40, 1.5f, "%f %f %f %f", lbl_1_bss_0[1].unk_64, lbl_1_bss_0[1].unk_68, lbl_1_bss_0[1].unk_6C, lbl_1_bss_0[0].unk_28.z);
    print8(0x18, 0x50, 1.5f, "%x %x", HuMemHeapSizeGet(HEAP_SYSTEM) - HuMemUsedMallocSizeGet(HEAP_SYSTEM),
        HuMemHeapSizeGet(HEAP_DATA) - HuMemUsedMallocSizeGet(HEAP_DATA));
    for (var_r30 = 0; var_r30 < 4; var_r30++) {
        var_r31 = lbl_1_bss_410[var_r30]->data;
        print8(0x18, (var_r30 * 0x10) + 0x70, 1.5f, "%d %d %04x %.3f (%.3f %.3f %.3f)", var_r31->unk_180, var_r31->unk_00.unk_38,
            var_r31->unk_00.unk_3C, var_r31->unk_00.unk_A8, var_r31->unk_00.unk_6C.x, var_r31->unk_00.unk_6C.y, var_r31->unk_00.unk_6C.z);
    }
}

void fn_1_B458(omObjData *object)
{
    Hu3DModelAttrSet(object->model[0], HU3D_ATTR_DISPOFF);
    fn_1_24(0x1000, object->model[0]);
    omDelObjEx(lbl_1_bss_5B4, object);
    lbl_1_bss_402--;
}

void fn_1_B518(omObjData *object)
{
    float var_f31;
    float var_f30;
    float var_f29;
    float var_f28;

    UnkM432DllStruct2 *var_r31;

    var_r31 = object->data;
    var_r31->unk_10 += 1.0f;
    if (30.0f <= var_r31->unk_10) {
        fn_1_B458(object);
        return;
    }
    if (10.0f > var_r31->unk_10) {
        var_f31 = var_r31->unk_10 / 10.0f;
        var_f30 = 0.0f;
    }
    else {
        var_f31 = 1.0f;
        var_f30 = (var_r31->unk_10 - 10.0f) / 20.0f;
    }
    var_f29 = sind((90.0f * var_f31)) * sind((90.0f * var_f31));
    var_f28 = sind((90.0f * var_f30)) * sind((90.0f * var_f30));
    omSetTra(object, var_r31->unk_00.x + (var_r31->unk_14 * var_f29), var_r31->unk_00.y, var_r31->unk_00.z + (var_r31->unk_18 * var_f28));
}

void fn_1_B7E4(omObjData *object)
{
    UnkM432DllStruct2 *var_r30;
    s16 var_r26;

    var_r26 = fn_1_AC(0x1000);
    if (var_r26 < 0) {
        object->model[0] = Hu3DModelLink(lbl_1_bss_400);
    }
    else {
        object->model[0] = var_r26;
    }
    var_r30 = object->data;
    var_r30->unk_10 = 0.0f;
    Hu3DModelAttrSet(object->model[0], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(object->model[0], HU3D_MOTATTR_LOOP | HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(object->model[0], 3);
    omSetTra(object, var_r30->unk_00.x, var_r30->unk_00.y, var_r30->unk_00.z);
    omSetRot(object, 0.0f, 0.0f, 0.0f);
    omSetSca(object, var_r30->unk_0C, var_r30->unk_0C, var_r30->unk_0C);
    Hu3DModelAttrReset(object->model[0], HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(object->model[0], HU3D_ATTR_DISPOFF);
    object->func = fn_1_B518;
}

void fn_1_B974(Vec *arg0, float arg8, float arg9)
{
    UnkM432DllStruct2 *var_r31;
    omObjData *var_r30;

    if (lbl_1_bss_402 < 0xF0) {
        lbl_1_bss_402++;
        var_r30 = omAddObjEx(lbl_1_bss_5B4, 0x67, 1, 0, 3, fn_1_B7E4);
        var_r30->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(UnkM432DllStruct2), MEMORY_DEFAULT_NUM);
        var_r31 = var_r30->data;
        var_r31->unk_00 = *arg0;
        var_r31->unk_00.x += 30.0f * arg9;
        var_r31->unk_0C = 1.0f + arg8;
        var_r31->unk_14 = 70.0f * arg9;
        var_r31->unk_18 = -675.0f;
    }
}

void fn_1_BAA8(UnkM432DllStruct *arg0)
{
    Vec sp20;
    Vec sp14;
    float var_f31;
    float var_f30;

    s32 *var_r29;
    s32 var_r27;

    sp20 = arg0->unk_00.unk_6C;
    sp20.y += 220.0f;
    fn_1_1A60(&sp20, lbl_1_data_A0[arg0->unk_184 >> 1], &sp14);

    arg0->unk_110 = sp14.x;
    arg0->unk_114 = sp14.y;
    if (NULL != arg0->unk_C4) {
        var_f31 = 0.0f;
        var_f30 = 0.0f;
        for (var_r29 = arg0->unk_C4, var_r27 = 1; var_r29[0] >= 0; var_r29 += 3) {
            espPosSet(arg0->unk_118[var_r29[0]], var_r29[1] + (arg0->unk_110 + var_f31), var_r29[2] + (arg0->unk_114 + var_f30));
            espDispOn(arg0->unk_118[var_r29[0]]);
            if (var_r27 != 0) {
                var_r27 = 0;
                var_f31 = var_r29[1];
                var_f30 = var_r29[2];
            }
        }
    }
}

s32 fn_1_BF08(UnkM432DllStruct *arg0)
{
    switch (arg0->unk_C8->unk_14 & 0xF00) {
        case 0x100:
            if (arg0->unk_00.unk_28 & 0x200) {
                return 0x7D4;
            }
            break;
        case 0x400:
            if (arg0->unk_00.unk_28 & 0x800) {
                return 0x7D5;
            }
            break;
        case 0x200:
            if (arg0->unk_00.unk_28 & 0x400) {
                return 0x7D5;
            }
            break;
        case 0x800:
            return 0x7D6;
    }
    return 0x7D3;
}

void fn_1_BF9C(UnkM432DllStruct *arg0)
{
    Vec spC;
    float var_f31;
    float var_f30;
    float var_f26;

    UnkM432DllStruct *var_r31;

    var_r31 = arg0;
    var_r31->unk_00.unk_9C = fn_1_1E20(var_r31->unk_00.unk_9C, 180.0f + arg0->unk_C8->unk_18, 0.4f);
    fn_1_52B8(arg0->unk_C8, &spC);
    var_f31 = spC.x - var_r31->unk_00.unk_6C.x;
    var_f30 = spC.z - var_r31->unk_00.unk_6C.z;
    var_f26 = sqrtf((var_f31 * var_f31) + (var_f30 * var_f30));
    if (10.0f <= var_f26) {
        var_f31 = 10.0f * (var_f31 / var_f26);
        var_f30 = 10.0f * (var_f30 / var_f26);
    }
    var_r31->unk_00.unk_6C.x += var_f31;
    var_r31->unk_00.unk_6C.z += var_f30;
}

void fn_1_C33C(UnkM432DllStruct *arg0)
{
    Vec spC;
    float sp8;
    float var_f31;
    float var_f30;
    float var_f27;
    UnkM432DllBss0SubStruct *var_r30;
    s32 var_r29;
    s32 *var_r28;
    UnkM432DllStruct *var_r27;

    var_r28 = NULL;
    if (arg0->unk_00.unk_38 == 0) {
        for (var_r30 = lbl_1_bss_0[arg0->unk_184 >> 1].unk_10[arg0->unk_184 & 1], var_r29 = 0; var_r29 < 0x1F; var_r29++, var_r30++)
            if ((arg0->unk_17C <= var_r29) && (var_r30->unk_14 & 0xF00) && (((var_r30->unk_14 & 0x700) == 0) || !(20.0f < arg0->unk_00.unk_6C.y))) {
                fn_1_52B8(var_r30, &spC);
                var_f31 = spC.x - arg0->unk_00.unk_6C.x;
                var_f30 = spC.z - arg0->unk_00.unk_6C.z;
                var_f27 = sqrtf((var_f31 * var_f31) + (var_f30 * var_f30));
                if (arg0->unk_00.unk_BC > var_f27) {
                    var_r27 = fn_1_51A8(arg0->unk_184 ^ 1);
                    if ((NULL == var_r27->unk_C8) || (var_r30->unk_08 != var_r27->unk_C8->unk_08)) {
                        arg0->unk_C8 = var_r30;
                        switch (var_r30->unk_14 & 0xF00) {
                            case 0x100:
                                var_r28 = lbl_1_data_2AC;
                                break;
                            case 0x200:
                                var_r28 = lbl_1_data_2D0;
                                break;
                            case 0x400:
                                var_r28 = lbl_1_data_2F4;
                                break;
                            case 0x800:
                                var_r28 = lbl_1_data_318;
                                break;
                        }
                        break;
                    }
                }
            }
    }

    if (arg0->unk_C4 != var_r28) {
        arg0->unk_C4 = var_r28;
        if (NULL == var_r28) {
            arg0->unk_C8 = NULL;
        }
        for (var_r29 = 0; var_r29 < 9; var_r29++) {
            espDispOff(arg0->unk_118[var_r29]);
        }
    }
}

void fn_1_C724(UnkM432DllStruct *var_r31, omObjData *var_r25, omObjData *var_r24)
{
    float var_f25;

    UnkBss0Struct *var_r30 = &lbl_1_bss_0[var_r31->unk_184 >> 1];
    fn_1_BF9C(var_r31);
    if (fn_1_BF08(var_r31) == 0x7D4) {
        var_r30->unk_1D4 += 1.0f - (2.0f * (var_r31->unk_14C / REFRESH_RATE));
        if (0.0f > var_r30->unk_1D4) {
            var_r30->unk_1D4 = 0.0f;
        }
        if (1.0f < var_r30->unk_1D4) {
            var_r30->unk_1D4 = 1.0f;
        }
        var_r31->unk_14C = 0.0f;
        if (25.0f <= (var_r31->unk_C8->unk_38 += 1.0f)) {
            var_r31->unk_C8->unk_38 = 25.0f;
        }
        if (var_r31->unk_188 < 4) {
            omVibrate(var_r31->unk_188, 0xC, 6, 6);
        }
    }
    else {
        var_r31->unk_14C += 1.0f;
        var_r30->unk_1D4 -= 1.0f / REFRESH_RATE;
        if (0.0f > var_r30->unk_1D4) {
            var_r30->unk_1D4 = 0.0f;
        }
        if (20.0f <= var_r31->unk_14C) {
            var_r31->unk_14C = 0.0f;
            if (0.0f >= (var_r31->unk_C8->unk_38 -= 1.0f)) {
                var_r31->unk_C8->unk_38 = 0.0f;
            }
        }
    }
    HuAudFXPitchSet(var_r30->unk_1CC, (s32)(8191.0f * var_r30->unk_1D4));
    HuAudFXPitchSet(var_r30->unk_1D0, (s32)(8191.0f * (1.0f - (var_r31->unk_C8->unk_38 / 25.0f))));
    if (Hu3DMotionShiftIDGet(var_r25->model[0]) < 0) {
        var_f25 = var_r31->unk_C8->unk_38 * (Hu3DMotionMaxTimeGet(var_r25->model[0]) / 25.0f);
        Hu3DMotionTimeSet(var_r25->model[0], var_f25);
        var_f25 = var_r31->unk_C8->unk_38 * (Hu3DMotionMaxTimeGet((var_r24->model[var_r31->unk_C8->unk_08])) / 25.0f);
        Hu3DMotionTimeSet(var_r24->model[var_r31->unk_C8->unk_08], var_f25);
    }
    if ((25.0f <= var_r31->unk_C8->unk_38) || (var_r31->unk_C8->unk_38 == 0.0f)) {
        if (25.0f <= var_r31->unk_C8->unk_38) {
            var_r31->unk_17C++;
        }
        var_r31->unk_180 = 0x7D3;
        fn_1_4ED8(&var_r31->unk_00, 0);
        HuAudFXStop(var_r30->unk_1CC);
        HuAudFXStop(var_r30->unk_1D0);
        var_r30->unk_1CC = -1;
        var_r30->unk_1D0 = -1;
    }
}

void fn_1_D0E0(UnkM432DllStruct *arg0, omObjData *arg1, omObjData *arg2)
{
    fn_1_BF9C(arg0);
    if (fn_1_BF08(arg0) == 0x7D5) {
        lbl_1_bss_0[arg0->unk_184 >> 1].unk_1DC += 1.0f - (2.0f * (arg0->unk_14C / REFRESH_RATE));
        if (0.0f > lbl_1_bss_0[arg0->unk_184 >> 1].unk_1DC) {
            lbl_1_bss_0[arg0->unk_184 >> 1].unk_1DC = 0.0f;
        }
        if (1.0f < lbl_1_bss_0[arg0->unk_184 >> 1].unk_1DC) {
            lbl_1_bss_0[arg0->unk_184 >> 1].unk_1DC = 1.0f;
        }
        arg0->unk_14C = 0.0f;
        arg0->unk_C8->unk_3C += 3.0f;
        if (arg0->unk_188 < 4) {
            omVibrate(arg0->unk_188, 0xC, 6, 6);
        }
    }
    else {
        arg0->unk_14C += 1.0f;
    }
    if (Hu3DMotionShiftIDGet(arg1->model[0]) < 0) {
        Hu3DMotionTimeSet(arg1->model[0], 120.0 * (fmod(arg0->unk_C8->unk_38, 360.0) / 360.0));
        Hu3DMotionTimeSet(
            arg2->model[arg0->unk_C8->unk_08], Hu3DMotionMaxTimeGet(arg2->model[arg0->unk_C8->unk_08]) * (fmod(arg0->unk_C8->unk_38, 360.0) / 360.0));
    }
    if (20.0f <= arg0->unk_14C) {
        arg0->unk_180 = 0x7D3;
        fn_1_4ED8(&arg0->unk_00, 0);
    }
    else if (lbl_1_bss_0[arg0->unk_184 >> 1].unk_1D8 < 0) {
        lbl_1_bss_0[arg0->unk_184 >> 1].unk_1DC = 0.5f;
        lbl_1_bss_0[arg0->unk_184 >> 1].unk_1D8 = HuAudFXPlay((arg0->unk_184 & 2) == 0 ? 0x68E : 0x68F);
    }
}

void fn_1_D9EC(UnkM432DllStruct *arg0, omObjData *arg1, omObjData *arg2)
{
    float var_f28;
    float var_f27;
    float var_f23;

    fn_1_BF9C(arg0);
    if ((arg0->unk_00.unk_30 <= 0) || (arg0->unk_00.unk_34 <= 0)) {
        var_f27 = 0.0f;
        if (arg0->unk_00.unk_30 > 0) {
            var_f27 = -(arg0->unk_00.unk_30 / 150.0f);
        }
        if (arg0->unk_00.unk_34 > 0) {
            var_f27 = arg0->unk_00.unk_34 / 150.0f;
        }
        if (var_f27 != 0.0f) {
            if ((0.0f > var_f27 ? -1 : 1) != (0.0f > arg0->unk_150 ? -1 : 1)) {
                var_f28 = arg0->unk_158 - arg0->unk_154;
                if (0.0f < var_f28) {
                    if (0.98f < var_f28) {
                        var_f28 += 0.6f;
                        if ((arg0->unk_184 & 2) == 0) {
                            HuAudFXPlay(0x692);
                        }
                        else {
                            HuAudFXPlay(0x693);
                        }
                    }
                    /* v17z90 (Kyle: Bowser pumps about 1.5 times as fast as
                     * one hero, not quite two heroes): his strokes count
                     * 1.5 and his hidden partner's count nothing */
                    if (m432Bowser && (arg0->unk_188 == M432_BOWSER)) {
                        arg0->unk_C8->unk_38 += 10.0f * var_f28 * M432_BOWSER_PUMP;
                    }
                    else if (!M432Hidden(arg0)) {
                        arg0->unk_C8->unk_38 += 10.0f * var_f28;
                    }
                    var_f23 = var_f28;
                    if (0.5f > var_f23) {
                        var_f23 = 0.0f;
                    }
                    if (!m432Bowser || !M432Hidden(arg0) || (arg0->unk_188 == M432_BOWSER)) {
                        fn_1_B974(&arg0->unk_C8->unk_2C, var_f23 / 2, (arg0->unk_184 & 1) ? -1.0f : 1.0f);
                    }
                }
                arg0->unk_154 = arg0->unk_158;
            }
            arg0->unk_150 = var_f27;
            arg0->unk_158 = arg0->unk_158 + (0.1f * arg0->unk_150);
            if (0.0f > arg0->unk_158) {
                arg0->unk_158 = 0.0f;
            }
            if (1.0f < arg0->unk_158) {
                arg0->unk_158 = 1.0f;
            }
        }
    }
    if (Hu3DMotionShiftIDGet(arg1->model[0]) < 0) {
        Hu3DMotionTimeSet(arg1->model[0], arg0->unk_158 * Hu3DMotionMaxTimeGet(arg1->model[0]));
        Hu3DMotionTimeSet(arg2->model[arg0->unk_C8->unk_08], arg0->unk_158 * Hu3DMotionMaxTimeGet(arg2->model[arg0->unk_C8->unk_08]));
    }
    if (1000.0f <= lbl_1_bss_0[arg0->unk_184 >> 1].unk_124) {
        arg0->unk_180 = 0x7D3;
        fn_1_4ED8(&arg0->unk_00, 0);
    }
}

void fn_1_E3B4(UnkM432DllStruct *arg0, omObjData *arg1)
{
    float var_f31;
    float var_f30;
    s32 var_r28;

    if (arg0->unk_00.unk_38 != 0) {
        fn_1_40C0(&arg0->unk_00);
        return;
    }
    if (arg0->unk_C8->unk_14 & 0x18) {
        if (((arg0->unk_C8->unk_14 & 8) && (arg0->unk_178 <= 0)) || ((arg0->unk_C8->unk_14 & 0x10) && (arg0->unk_178 <= 1))) {
            arg0->unk_178++;
            if (arg0->unk_188 < 4) {
                omVibrate(arg0->unk_188, 0xC, 4, 2);
            }
            if ((arg0->unk_184 & 2) == 0) {
                HuAudFXPlay(0x690);
            }
            else {
                HuAudFXPlay(0x691);
            }
        }
        if ((arg0->unk_184 & 1) != 0) {
            var_r28 = 1;
        }
        else {
            var_r28 = -1;
        }
        arg0->unk_170 = var_r28 * 0x18;
        arg0->unk_174 = 0x48;
        arg0->unk_00.unk_9C = 180.0f;
        if ((((arg0->unk_C8->unk_14 & 8) == 0) || !(-11100.0f < lbl_1_bss_0[arg0->unk_184 >> 1].unk_28.z))
            && (((arg0->unk_C8->unk_14 & 0x10) == 0) || !(-13500.0f < lbl_1_bss_0[arg0->unk_184 >> 1].unk_28.z))) {
            var_f30 = 800.0f - (400.0f * (arg0->unk_184 & 1));
            if (0.0f > (lbl_1_bss_0[arg0->unk_184 >> 1].unk_74 - lbl_1_bss_0[arg0->unk_184 >> 1].unk_28.z)) {
                var_f31 = -(lbl_1_bss_0[arg0->unk_184 >> 1].unk_74 - lbl_1_bss_0[arg0->unk_184 >> 1].unk_28.z);
            }
            else {
                var_f31 = lbl_1_bss_0[arg0->unk_184 >> 1].unk_74 - lbl_1_bss_0[arg0->unk_184 >> 1].unk_28.z;
            }
            if (!(var_f30 < var_f31)) {
                fn_1_5148(arg0);
                if (!M432Hidden(arg0)) {
                    CharFXPlay(arg0->unk_18C, 0x122);
                }
                goto block_26;
            }
        }
    }
    else {
        arg0->unk_170 = 0;
        arg0->unk_174 = -0x48;
        arg0->unk_00.unk_9C = 0.0f;
    block_26:
        arg0->unk_D0 = 0;
        arg0->unk_D4[arg0->unk_FC] = arg0->unk_C8->unk_44 - arg0->unk_17C;
        arg0->unk_FC = (arg0->unk_FC + 1) % 10;
        arg0->unk_180 = 0x7D8;
        arg0->unk_00.unk_6C = arg0->unk_C8->unk_2C;
        arg0->unk_00.unk_6C.y -= 200.0f;
        fn_1_4ED8(&arg0->unk_00, 3);
        arg0->unk_00.unk_3C |= 8;
    }
}

void fn_1_E9E4(UnkM432DllStruct *arg0)
{
    float var_f31;
    float var_f30;
    float var_f28;

    arg0->unk_00.unk_20 = arg0->unk_170;
    arg0->unk_00.unk_24 = arg0->unk_174;
    arg0->unk_00.unk_28 = 0x100;
    arg0->unk_00.unk_2C = 0x100;
    fn_1_40C0(&arg0->unk_00);
    var_f31 = arg0->unk_C8->unk_2C.x - arg0->unk_00.unk_6C.x;
    var_f30 = arg0->unk_C8->unk_2C.z - arg0->unk_00.unk_6C.z;
    if (sqrtf((var_f31 * var_f31) + (var_f30 * var_f30)) < 100.0f) {
        var_f28 = 0.0f;
        if (arg0->unk_174 > 0) {
            var_f28 = 100.0f;
        }
        if ((arg0->unk_C8->unk_2C.y + var_f28) > arg0->unk_00.unk_6C.y) {
            arg0->unk_00.unk_84.y = (20.0f*(80.3f/REFRESH_RATE));
            arg0->unk_00.unk_A4 = 1.0f;
            return;
        }
        arg0->unk_00.unk_3C &= 0xFFFFFFF7;
        return;
    }
    if ((0.0f > arg0->unk_00.unk_84.y) && ((100.0f + arg0->unk_C8->unk_2C.y) > arg0->unk_00.unk_6C.y)) {
        arg0->unk_180 = 0x7D3;
        if (!M432Hidden(arg0)) {
            CharFXPlay(arg0->unk_18C, 0x10D);
        }
    }
}

void fn_1_EC7C(UnkM432DllStruct *arg0, omObjData *arg1)
{
    if ((lbl_1_bss_0[arg0->unk_184 >> 1].unk_1E4 - (arg0->unk_00.unk_BC / 2)) > arg0->unk_00.unk_6C.y) {
        Hu3DModelShadowDispOff(arg1->model[0]);
        return;
    }
    Hu3DModelShadowDispOn(arg1->model[0]);
}

void fn_1_ED0C(OMOBJ *object);

static s32 M432FreeChar(s32 skip)
{
    s32 c, i, used;

    for (c = 0; c < 8; c++) {
        for (used = 0, i = 0; i < 4; i++) {
            if (GWPlayerCfg[i].character == c) {
                used = 1;
            }
        }
        if (!used && c != skip) {
            return c;
        }
    }
    return skip == 0 ? 1 : 0;
}

/* the player object made for player n (0-5) */
static OMOBJ *M432Obj(s32 n)
{
    s32 i;

    for (i = 0; i < M432_OBJ; i++) {
        if (lbl_1_bss_410[i]->work[0] == n) {
            return lbl_1_bss_410[i];
        }
    }
    return lbl_1_bss_410[0];
}

/* ObjectSetup: who runs where. Two random heroes start on tracks A and B,
 * the other two wait for them; Bowser and the minion are team 1. */
static void M432SlotsSet(void)
{
    UnkM432DllStruct *p;
    s32 i, j, t;

    for (i = 0; i < 4; i++) {
        m432Order[i] = i;
    }
    for (i = 3; i > 0; i--) {
        j = frandmod(i + 1);
        t = m432Order[i];
        m432Order[i] = m432Order[j];
        m432Order[j] = t;
    }
    for (i = 0; i < 4; i++) {
        p = M432Obj(m432Order[i])->data;
        p->unk_184 = i & 1;
        p->unk_198 = (i >= 2) ? 1 : 0;
    }
    ((UnkM432DllStruct *)M432Obj(M432_BOWSER)->data)->unk_184 = 2;
    ((UnkM432DllStruct *)M432Obj(M432_MINION)->data)->unk_184 = 3;
}

static s32 M432Chr(s32 player)
{
    if (player >= 4) {
        return m432FreeChr[player - 4];
    }
    return GWPlayerCfg[player].character;
}

static void M432BowserMotion(s32 n)
{
    if (m432BowserMdl == -1 || m432BowserMotCur == n) {
        return;
    }
    m432BowserMotCur = n;
    Hu3DMotionShiftSet(m432BowserMdl, m432BowserMot[n], (n == M432_BMOT_JUMP) ? M432_JUMP_START : 0.0f, 8.0f,
        (n <= M432_BMOT_RUN) ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
    if (n == M432_BMOT_RUN) {
        Hu3DMotionShiftSpeedSet(m432BowserMdl, M432_RUN_SPEED);
    }
    else if (n == M432_BMOT_WIN) {
        HuAudFXPlay(BOWSER_SE_LAUGH); /* Bowser's own voice (v17z57) */
    }
    else if (n == M432_BMOT_LOSE) {
        HuAudFXPlay(BOWSER_SE_UPSET);
    }
}

/* v17z92: hold motion n on one frame, wherever it is (still blending in,
 * or playing). Speed 0, never the pause flag: a paused model's skin is not
 * worked out again. */
static void M432BowserFrameSet(s32 n, float time)
{
    HU3DMODEL *model = &Hu3DData[m432BowserMdl];

    if (model->motIdShift == m432BowserMot[n]) {
        model->motShiftWork.time = time;
        model->motShiftWork.speed = 0.0f;
    }
    else if (model->motId == m432BowserMot[n]) {
        model->motWork.time = time;
        model->motWork.speed = 0.0f;
    }
}

/* ---- v17z97 (Kyle: "Bowser needs a pump animation for dungeon duos") ----
 * No motion the volleyball Bowser owns puts his hands on this pump's
 * handle (v17z92 scrubbed his dig as a stand-in). So his pump is a set of
 * poses solved on Kyle's Steam Deck from the pump's real handle path and
 * compared with the heroes' own pump motion (xxxMOT 0x38), the way Fish n'
 * Drips got its pump (v17z77, m420dll/player.c). Each frame of his pumping
 * the game poses him itself: the idle he is in, then by a weight that eases
 * in and out the pump pose over it (the table's joints from the table, every
 * other joint as on frame 0 of his idle, which is what the poses were solved
 * against; his tail, jaw and hair are left to the motion), then the skin,
 * and the draw loop is told it is done (HU3D_ATTR_MOT_EXEC). His hands
 * follow the pump model's own motion time, so they are on the handle
 * wherever it is. */
#define M432_POSE_IN 16.0f   /* frames to get down to the handle */
#define M432_POSE_OUT 12.0f  /* and to let go of it */
#define M432_POSE_NEAR 30.0f /* he reaches for it once he is this near his spot */
#define M432_POSE_OBJ_MAX 96
#define M432_POSE_HOLD -1    /* joint is held as on idle frame 0 */
#define M432_POSE_FREE -2    /* joint is left to the motion */
/* Generated on Kyle's Steam Deck from the game's files (~/bowser-anim-tools/
 * pump_pose_m432). Key k = 0..6 is pump stroke k/6 (unk_158, which is also
 * the pump model's motion time over its length): k = 0 handle up, k = 6
 * handle down, 25.5 lower. Absolute local channel values for mesh.curr (rot
 * in degrees, as the motion tracks store them). Solved for m433 model 97 at
 * the size and spot below only: both hand hooks on the grip bar 24 either
 * side of its middle at every key (within 0.04 in between), soles on the
 * floor as on his idle, hips at standing height like the heroes on their
 * own stroke, belly 3.0 and snout 3.7 clear of the bar at worst, head level
 * (8 degrees up at handle up to clear the bar).
 * He stands 70 from the pump: M432_POSE_BACK further away than the game's
 * own spot for a pumper (120 from it), so 50 nearer. */
#define M432_POSE_KEYS 7
#define M432_POSE_NBONES 14
#define M432_POSE_NPOS 1
#define M432_POSE_BACK -50.00f
#define M432_POSE_SCALE 0.80f
static const char *const m432PoseBone[M432_POSE_NBONES] = { "jnt_body1", "ns_hed", "jnt_Lleg1", "jnt_Lleg2", "ns_Lft1", "jnt_Rleg1",
    "jnt_Rleg2", "ns_Rft1", "jnt_Larm1", "jnt_Larm2", "ns_Lhand", "jnt_Rarm1", "jnt_Rarm2", "ns_Rhand" };
static const float m432PoseRot[M432_POSE_KEYS][M432_POSE_NBONES][3] = {
    { /* stroke 0/6 handle up */
        { 0.000f, 0.000f, -5.000f }, /* jnt_body1 */
        { 0.000f, 0.000f, -3.000f }, /* ns_hed */
        { -7.339f, 14.708f, 32.681f }, /* jnt_Lleg1 */
        { 0.000f, 0.000f, -76.236f }, /* jnt_Lleg2 */
        { -0.646f, -8.132f, 41.617f }, /* ns_Lft1 */
        { 6.332f, -15.886f, 32.736f }, /* jnt_Rleg1 */
        { 0.000f, 0.000f, -75.833f }, /* jnt_Rleg2 */
        { 1.130f, 10.306f, 41.137f }, /* ns_Rft1 */
        { -33.571f, -26.273f, 85.605f }, /* jnt_Larm1 */
        { 0.000f, 0.000f, 74.056f }, /* jnt_Larm2 */
        { 60.075f, 48.027f, -16.967f }, /* ns_Lhand */
        { 33.874f, 26.411f, 85.708f }, /* jnt_Rarm1 */
        { 0.000f, 0.000f, 74.056f }, /* jnt_Rarm2 */
        { -60.491f, -47.902f, -16.657f }, /* ns_Rhand */
    },
    { /* stroke 1/6 */
        { 0.000f, 0.000f, -2.500f }, /* jnt_body1 */
        { 0.000f, 0.000f, -2.500f }, /* ns_hed */
        { -7.021f, 14.535f, 34.411f }, /* jnt_Lleg1 */
        { 0.000f, 0.000f, -76.539f }, /* jnt_Lleg2 */
        { -0.771f, -7.753f, 40.298f }, /* ns_Lft1 */
        { 6.014f, -15.718f, 34.466f }, /* jnt_Rleg1 */
        { 0.000f, 0.000f, -76.137f }, /* jnt_Rleg2 */
        { 1.207f, 9.935f, 39.817f }, /* ns_Rft1 */
        { -32.430f, -27.850f, 85.115f }, /* jnt_Larm1 */
        { 0.000f, 0.000f, 74.518f }, /* jnt_Larm2 */
        { 60.832f, 49.430f, -15.577f }, /* ns_Lhand */
        { 32.794f, 28.019f, 85.238f }, /* jnt_Rarm1 */
        { 0.000f, 0.000f, 74.518f }, /* jnt_Rarm2 */
        { -61.338f, -49.270f, -15.193f }, /* ns_Rhand */
    },
    { /* stroke 2/6 */
        { 0.000f, 0.000f, 0.000f }, /* jnt_body1 */
        { 0.000f, 0.000f, -2.000f }, /* ns_hed */
        { -6.724f, 14.352f, 36.092f }, /* jnt_Lleg1 */
        { 0.000f, 0.000f, -76.737f }, /* jnt_Lleg2 */
        { -0.901f, -7.379f, 38.919f }, /* ns_Lft1 */
        { 5.713f, -15.535f, 36.146f }, /* jnt_Rleg1 */
        { 0.000f, 0.000f, -76.335f }, /* jnt_Rleg2 */
        { 1.297f, 9.567f, 38.440f }, /* ns_Rft1 */
        { -31.365f, -28.885f, 84.517f }, /* jnt_Larm1 */
        { 0.000f, 0.000f, 75.750f }, /* jnt_Larm2 */
        { 56.925f, 48.293f, -21.067f }, /* ns_Lhand */
        { 31.582f, 28.988f, 84.590f }, /* jnt_Rarm1 */
        { 0.000f, 0.000f, 75.750f }, /* jnt_Rarm2 */
        { -57.232f, -48.214f, -20.838f }, /* ns_Rhand */
    },
    { /* stroke 3/6 */
        { 0.000f, 0.000f, 2.500f }, /* jnt_body1 */
        { 0.000f, 0.000f, -2.500f }, /* ns_hed */
        { -6.446f, 14.159f, 37.719f }, /* jnt_Lleg1 */
        { 0.000f, 0.000f, -76.829f }, /* jnt_Lleg2 */
        { -1.038f, -7.011f, 37.483f }, /* ns_Lft1 */
        { 5.428f, -15.339f, 37.773f }, /* jnt_Rleg1 */
        { 0.000f, 0.000f, -76.428f }, /* jnt_Rleg2 */
        { 1.400f, 9.203f, 37.007f }, /* ns_Rft1 */
        { -30.476f, -29.434f, 84.054f }, /* jnt_Larm1 */
        { 0.000f, 0.000f, 76.608f }, /* jnt_Larm2 */
        { 52.144f, 46.015f, -27.623f }, /* ns_Lhand */
        { 30.273f, 29.335f, 83.987f }, /* jnt_Rarm1 */
        { 0.000f, 0.000f, 76.608f }, /* jnt_Rarm2 */
        { -51.858f, -46.067f, -27.829f }, /* ns_Rhand */
    },
    { /* stroke 4/6 */
        { 0.000f, 0.000f, 5.000f }, /* jnt_body1 */
        { 0.000f, 0.000f, -5.000f }, /* ns_hed */
        { -6.586f, 14.264f, 39.257f }, /* jnt_Lleg1 */
        { 0.000f, 0.000f, -76.817f }, /* jnt_Lleg2 */
        { -0.682f, -6.628f, 35.935f }, /* ns_Lft1 */
        { 5.562f, -15.439f, 39.315f }, /* jnt_Rleg1 */
        { 0.000f, 0.000f, -76.416f }, /* jnt_Rleg2 */
        { 1.007f, 8.819f, 35.444f }, /* ns_Rft1 */
        { -29.687f, -29.388f, 83.703f }, /* jnt_Larm1 */
        { 0.000f, 0.000f, 77.088f }, /* jnt_Larm2 */
        { 46.835f, 42.353f, -34.884f }, /* ns_Lhand */
        { 29.511f, 29.300f, 83.646f }, /* jnt_Rarm1 */
        { 0.000f, 0.000f, 77.088f }, /* jnt_Rarm2 */
        { -46.595f, -42.377f, -35.046f }, /* ns_Rhand */
    },
    { /* stroke 5/6 */
        { 0.000f, 0.000f, 7.500f }, /* jnt_body1 */
        { 0.000f, 0.000f, -7.500f }, /* ns_hed */
        { -6.341f, 14.051f, 40.775f }, /* jnt_Lleg1 */
        { 0.000f, 0.000f, -76.699f }, /* jnt_Lleg2 */
        { -0.839f, -6.262f, 34.397f }, /* ns_Lft1 */
        { 5.315f, -15.223f, 40.831f }, /* jnt_Rleg1 */
        { 0.000f, 0.000f, -76.298f }, /* jnt_Rleg2 */
        { 1.129f, 8.454f, 33.910f }, /* ns_Rft1 */
        { -29.245f, -28.981f, 83.621f }, /* jnt_Larm1 */
        { 0.000f, 0.000f, 76.773f }, /* jnt_Larm2 */
        { 42.748f, 38.327f, -40.357f }, /* ns_Lhand */
        { 29.023f, 28.869f, 83.550f }, /* jnt_Rarm1 */
        { 0.000f, 0.000f, 76.772f }, /* jnt_Rarm2 */
        { -42.459f, -38.335f, -40.536f }, /* ns_Rhand */
    },
    { /* stroke 6/6 handle down */
        { 0.000f, 0.000f, 10.000f }, /* jnt_body1 */
        { 0.000f, 0.000f, -10.000f }, /* ns_hed */
        { -6.110f, 13.827f, 42.235f }, /* jnt_Lleg1 */
        { 0.000f, 0.000f, -76.476f }, /* jnt_Lleg2 */
        { -1.008f, -5.905f, 32.808f }, /* ns_Lft1 */
        { 5.088f, -15.001f, 42.287f }, /* jnt_Rleg1 */
        { 0.000f, 0.000f, -76.075f }, /* jnt_Rleg2 */
        { 1.257f, 8.095f, 32.325f }, /* ns_Rft1 */
        { -28.715f, -28.353f, 83.747f }, /* jnt_Larm1 */
        { 0.000f, 0.000f, 75.249f }, /* jnt_Larm2 */
        { 40.371f, 36.161f, -42.151f }, /* ns_Lhand */
        { 28.693f, 28.342f, 83.740f }, /* jnt_Rarm1 */
        { 0.000f, 0.000f, 75.249f }, /* jnt_Rarm2 */
        { -40.343f, -36.161f, -42.168f }, /* ns_Rhand */
    },
};
/* bones whose local position changes (mesh.curr.pos, model units) */
static const char *const m432PosePosBone[M432_POSE_NPOS] = { "chn_body" };
static const float m432PosePos[M432_POSE_KEYS][M432_POSE_NPOS][3] = {
    { { 0.000f, 66.739f, -3.745f } }, /* stroke 0/6 */
    { { 0.000f, 66.739f, -5.411f } }, /* stroke 1/6 */
    { { 0.000f, 66.739f, -7.078f } }, /* stroke 2/6 */
    { { 0.000f, 66.739f, -8.745f } }, /* stroke 3/6 */
    { { 0.000f, 66.739f, -10.411f } }, /* stroke 4/6 */
    { { 0.000f, 66.739f, -12.078f } }, /* stroke 5/6 */
    { { 0.000f, 66.739f, -13.745f } }, /* stroke 6/6 */
};
static s8 m432PoseMap[M432_POSE_OBJ_MAX];    /* per object: row of m432PoseRot, or HOLD / FREE */
static s8 m432PosePMap[M432_POSE_OBJ_MAX];   /* per object: row of m432PosePos, or HOLD */
static Vec m432PoseBaseRot[M432_POSE_OBJ_MAX]; /* idle frame 0 */
static Vec m432PoseBasePos[M432_POSE_OBJ_MAX];
static s32 m432PoseOk;     /* the table fits this model */
static float m432PoseW;    /* how much of the pump pose he is in, 0..1 */
static float m432PoseS;    /* where the handle is, 0..1 */
static float m432PoseYaw;  /* the way he faces at the pump */
static Vec m432PoseSpot;   /* and where he stands there */

/* the short way round from one angle to another, by a weight */
static float M432AngTo(float cur, float to, float w)
{
    float d = to - cur;

    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    return cur + d * w;
}

static s32 M432NameIs(char *name, char *prefix)
{
    if (name == NULL) {
        return 0;
    }
    while (*prefix != 0) {
        if (*name++ != *prefix++) {
            return 0;
        }
    }
    return 1;
}

/* once, at load, standing on frame 0 of his idle: note every joint as it is
 * there and find the table's joints. Leaves m432PoseOk 0 (the dig stroke of
 * v17z92) if the table doesn't fit. */
static void M432BowserPoseInit(void)
{
    HSFDATA *hsf;
    HSFOBJECT *obj;
    s32 i, j;

    m432PoseOk = 0;
    m432PoseW = 0.0f;
    m432PoseS = 0.0f;
    if (m432BowserMdl == -1) {
        return;
    }
    hsf = Hu3DData[m432BowserMdl].hsf;
    if (hsf->objectNum > M432_POSE_OBJ_MAX) {
        return;
    }
    Hu3DMotionExec(m432BowserMdl, m432BowserMot[M432_BMOT_IDLE], 0.0f, 0);
    for (j = 0, obj = hsf->object; j < hsf->objectNum; j++, obj++) {
        m432PoseMap[j] = M432_POSE_HOLD;
        m432PosePMap[j] = M432_POSE_HOLD;
        if (obj->type == HSF_OBJ_CAMERA || obj->type == HSF_OBJ_LIGHT) {
            m432PoseMap[j] = M432_POSE_FREE;
            continue;
        }
        m432PoseBaseRot[j] = obj->mesh.curr.rot;
        m432PoseBasePos[j] = obj->mesh.curr.pos;
        if (M432NameIs(obj->name, "ns_sippo") || M432NameIs(obj->name, "ns_ago") || M432NameIs(obj->name, "ns_kami")) {
            m432PoseMap[j] = M432_POSE_FREE; /* tail, jaw, hair: nothing hangs off them */
        }
    }
    for (i = 0; i < M432_POSE_NBONES; i++) {
        obj = Hu3DModelObjPtrGet(m432BowserMdl, (char *)m432PoseBone[i]);
        if (obj == NULL) {
            OSReport("m432 Bowser: joint %s not on the model, old pump\n", m432PoseBone[i]);
            return;
        }
        m432PoseMap[obj - hsf->object] = i;
    }
    for (i = 0; i < M432_POSE_NPOS; i++) {
        obj = Hu3DModelObjPtrGet(m432BowserMdl, (char *)m432PosePosBone[i]);
        if (obj == NULL) {
            OSReport("m432 Bowser: joint %s not on the model, old pump\n", m432PosePosBone[i]);
            return;
        }
        m432PosePMap[obj - hsf->object] = i;
    }
    m432PoseOk = 1;
}

/* one frame of his body: the motion he is in, the pump pose over it by
 * weight w with the handle at key position m (0 to M432_POSE_KEYS - 1),
 * then the skin (the same steps as Fish n' Drips' M420BowserPoseExec) */
static void M432BowserPoseExec(float m, float w)
{
    HU3DMODEL *md = &Hu3DData[m432BowserMdl];
    HSFDATA *hsf = md->hsf;
    HSFOBJECT *obj;
    Vec to;
    float t;
    s32 k, j, r;

    k = (s32)m;
    if (k > M432_POSE_KEYS - 2) {
        k = M432_POSE_KEYS - 2;
    }
    if (k < 0) {
        k = 0;
    }
    t = m - k;
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    md->motAttr &= ~HU3D_MOTATTR;
    if (md->motId != -1) {
        Hu3DMotionExec(m432BowserMdl, md->motId, md->motWork.time, 0);
    }
    if (md->motIdShift != -1) {
        Hu3DSubMotionExec(m432BowserMdl);
    }
    if (md->motIdOvl != -1) {
        Hu3DMotionExec(m432BowserMdl, md->motIdOvl, md->motOvlWork.time, 1);
    }
    if (md->attr & HU3D_ATTR_CLUSTER_ON) {
        ClusterMotionExec(md);
    }
    if (md->motIdShape != -1) {
        Hu3DMotionExec(m432BowserMdl, md->motIdShape, md->motShapeWork.time, md->motId == -1 ? 0 : 1);
    }
    for (j = 0, obj = hsf->object; j < hsf->objectNum; j++, obj++) {
        r = m432PoseMap[j];
        if (r == M432_POSE_FREE) {
            continue;
        }
        if (r >= 0) {
            to.x = M432AngTo(m432PoseRot[k][r][0], m432PoseRot[k + 1][r][0], t);
            to.y = M432AngTo(m432PoseRot[k][r][1], m432PoseRot[k + 1][r][1], t);
            to.z = M432AngTo(m432PoseRot[k][r][2], m432PoseRot[k + 1][r][2], t);
        }
        else {
            to = m432PoseBaseRot[j];
        }
        obj->mesh.curr.rot.x = M432AngTo(obj->mesh.curr.rot.x, to.x, w);
        obj->mesh.curr.rot.y = M432AngTo(obj->mesh.curr.rot.y, to.y, w);
        obj->mesh.curr.rot.z = M432AngTo(obj->mesh.curr.rot.z, to.z, w);
        r = m432PosePMap[j];
        if (r >= 0) {
            to.x = m432PosePos[k][r][0] + t * (m432PosePos[k + 1][r][0] - m432PosePos[k][r][0]);
            to.y = m432PosePos[k][r][1] + t * (m432PosePos[k + 1][r][1] - m432PosePos[k][r][1]);
            to.z = m432PosePos[k][r][2] + t * (m432PosePos[k + 1][r][2] - m432PosePos[k][r][2]);
        }
        else {
            to = m432PoseBasePos[j];
        }
        obj->mesh.curr.pos.x += (to.x - obj->mesh.curr.pos.x) * w;
        obj->mesh.curr.pos.y += (to.y - obj->mesh.curr.pos.y) * w;
        obj->mesh.curr.pos.z += (to.z - obj->mesh.curr.pos.z) * w;
    }
    /* the skin, as the draw loop does it (hsfman.c Hu3DExec) */
    InitVtxParm(hsf);
    if (md->motIdShape != -1) {
        ShapeProc(hsf);
    }
    if (md->attr & HU3D_ATTR_CLUSTER_ON) {
        ClusterProc(md);
    }
    if (hsf->cenvNum != 0) {
        EnvelopeProc(hsf);
    }
    PPCSync();
    GXInvalidateVtxCache();
    md->attr |= HU3D_ATTR_MOT_EXEC;
}

/* every frame, after his model was put on the hidden character: while that
 * one pumps (mode 0x7D6) and has reached the pump, ease into the pump pose,
 * his hands at the handle's own height; out of it otherwise */
static void M432BowserPoseFrame(OMOBJ *obj, UnkM432DllStruct *p)
{
    Vec spot;
    float w, dx, dz, max;
    s16 pump;
    s32 on;

    if (!m432PoseOk || m432BowserMdl == -1) {
        return;
    }
    on = 0;
    if ((p->unk_180 == 0x7D6) && (p->unk_C8 != NULL) && (p->unk_C8->unk_08 > 0)) {
        fn_1_52B8(p->unk_C8, &spot);
        dx = spot.x - obj->trans.x;
        dz = spot.z - obj->trans.z;
        /* once the hidden pumper is at its spot, or its own pump motion has
         * blended in (which is when the game starts to move the handle) */
        if (((dx * dx + dz * dz) < (M432_POSE_NEAR * M432_POSE_NEAR)) || (Hu3DMotionShiftIDGet(obj->mdlId[0]) < 0)) {
            on = (m432BowserMotCur == M432_BMOT_IDLE);
            /* the poses were solved for one place in front of the pump,
             * measured from the pump itself and square to it; it does not
             * depend on where the hidden pumper stands */
            m432PoseYaw = 180.0f + p->unk_C8->unk_18;
            m432PoseSpot.x = spot.x - (M432_POSE_BACK * sind(m432PoseYaw));
            m432PoseSpot.z = spot.z - (M432_POSE_BACK * cosd(m432PoseYaw));
            pump = lbl_1_bss_0[p->unk_184 >> 1].unk_04->mdlId[p->unk_C8->unk_08];
            max = Hu3DMotionMaxTimeGet(pump);
            if (max > 0.0f) {
                m432PoseS = Hu3DMotionTimeGet(pump) / max;
            }
        }
    }
    if (on) {
        m432PoseW += 1.0f / M432_POSE_IN;
        if (m432PoseW > 1.0f) {
            m432PoseW = 1.0f;
        }
    }
    else if (m432PoseW > 0.0f) {
        m432PoseW -= 1.0f / M432_POSE_OUT;
        if (m432PoseW < 0.0f) {
            m432PoseW = 0.0f;
        }
    }
    if (m432PoseW <= 0.0f) {
        return; /* the draw loop poses him as usual */
    }
    w = m432PoseW * m432PoseW * (3.0f - 2.0f * m432PoseW); /* ease in and out */
    if (m432PoseS < 0.0f) {
        m432PoseS = 0.0f;
    }
    if (m432PoseS > 1.0f) {
        m432PoseS = 1.0f;
    }
    Hu3DModelPosSet(m432BowserMdl, obj->trans.x + ((m432PoseSpot.x - obj->trans.x) * w), obj->trans.y,
        obj->trans.z + ((m432PoseSpot.z - obj->trans.z) * w));
    Hu3DModelRotSet(m432BowserMdl, 0.0f, M432AngTo(obj->rot.y, m432PoseYaw, w), 0.0f);
    M432BowserPoseExec(m432PoseS * (M432_POSE_KEYS - 1), w);
}

/* which of its 11 motions the hidden character shows, or is turning to */
static s32 M432HiddenMotion(OMOBJ *obj)
{
    s16 id = Hu3DMotionShiftIDGet(obj->mdlId[0]);
    s32 i;

    if (id < 0) {
        id = Hu3DMotionIDGet(obj->mdlId[0]);
    }
    for (i = 0; i < 0xB; i++) {
        if (obj->mtnId[i] == id) {
            return i;
        }
    }
    return 0;
}

/* v17z53 (Kyle: OSPanic dvd.c:75 loading Dungeon Duos): the game reads
 * whole folders from the disc into a small "DVD" memory area. The whole
 * Bowser folder plus two spare characters' model and move folders filled it
 * up. Same fix as The Great Deflate (v17z45): Bowser's 4 files are read one
 * by one, the spares' moves go to ARAM (CharMotionInit at setup), their
 * model folders are closed straight after use, and everything is freed on
 * exit. */
static const s32 m432CharMdlDir[8] = {
    DATADIR_MARIOMDL1, DATADIR_LUIGIMDL1, DATADIR_PEACHMDL1, DATADIR_YOSHIMDL1,
    DATADIR_WARIOMDL1, DATADIR_DONKEYMDL1, DATADIR_DAISYMDL1, DATADIR_WALUIGIMDL1,
};

static void *M432BowserFile(s32 file)
{
    return HuDataReadNumHeapShortForce(file, HU_MEMNUM_OVL, HEAP_MODEL);
}

static void M432BowserCreate(void)
{
    void *data;
    s32 i;
    static const s32 motFile[M432_BMOT_MAX] = {
        DATA_MAKE_NUM(DATADIR_M433, 0x67), /* idle */
        DATA_MAKE_NUM(DATADIR_M433, 0x6D), /* walk */
        DATA_MAKE_NUM(DATADIR_M433, 0x73), /* run */
        DATA_MAKE_NUM(DATADIR_M433, 0xAF), /* the spike jump */
        DATA_MAKE_NUM(DATADIR_M433, 0x85), /* the dig: his pump stroke */
        DATA_MAKE_NUM(DATADIR_M433, 0xBB), /* match won */
        DATA_MAKE_NUM(DATADIR_M433, 0xC7), /* match lost */
    };

    m432BowserMdl = -1;
    data = M432BowserFile(DATA_MAKE_NUM(DATADIR_M433, 97));
    if (data == NULL) {
        return;
    }
    m432BowserMdl = Hu3DModelCreate(data);
    if (m432BowserMdl == -1) {
        return;
    }
    for (i = 0; i < M432_BMOT_MAX; i++) {
        data = M432BowserFile(motFile[i]);
        m432BowserMot[i] = (data != NULL) ? Hu3DJointMotion(m432BowserMdl, data) : -1;
    }
    if (m432BowserMot[0] == -1) {
        Hu3DModelAttrSet(m432BowserMdl, HU3D_ATTR_DISPOFF);
        m432BowserMdl = -1; /* no idle: leave him out rather than crash */
        return;
    }
    for (i = 1; i < M432_BMOT_MAX; i++) {
        if (m432BowserMot[i] == -1) {
            m432BowserMot[i] = m432BowserMot[0];
        }
    }
    Hu3DMotionSet(m432BowserMdl, m432BowserMot[0]);
    Hu3DModelAttrSet(m432BowserMdl, HU3D_MOTATTR_LOOP);
    m432BowserMotCur = 0;
    m432BowserHid = 0;
    Hu3DModelCameraSet(m432BowserMdl, lbl_1_data_A0[1]);
    Hu3DModelLayerSet(m432BowserMdl, 2);
    Hu3DModelShadowSet(m432BowserMdl);
    Hu3DModelScaleSet(m432BowserMdl, M432_BOWSER_SCALE, M432_BOWSER_SCALE, M432_BOWSER_SCALE);
    Hu3DModelAttrSet(m432BowserMdl, HU3D_ATTR_DISPOFF);
    M432BowserPoseInit(); /* v17z97 */
    if (M432_BOWSER_SCALE != M432_POSE_SCALE) {
        m432PoseOk = 0; /* the poses fit one size only */
    }
}

/* where a waiting hero stands: the middle of the room past the platforms,
 * on the floor under the warp pipes' height */
static void M432ParkPosGet(UnkM432DllStruct *p, Vec *out)
{
    UnkM432DllBss0SubStruct *e = lbl_1_bss_0[0].unk_10[p->unk_184 & 1];
    float top, y, side;
    Vec n;
    s32 j;

    top = e[11].unk_2C.y;
    for (j = 12; j <= 15; j++) {
        if (e[j].unk_2C.y > top) {
            top = e[j].unk_2C.y;
        }
    }
    side = (e[0].unk_2C.x < lbl_1_bss_0[0].unk_28.x) ? -1.0f : 1.0f;
    out->x = lbl_1_bss_0[0].unk_28.x + (120.0f * side);
    out->z = M432_PARK_Z;
    y = MapPos(out->x, top + 50.0f, out->z, 0.0f, &n);
    if ((y < (top - 1500.0f)) || (y > (top + 60.0f))) {
        y = top;
    }
    out->y = y + 20.0f;
}

/* a hero who is waiting for the hand-off, or who handed over */
static void M432ParkFunc(OMOBJ *object)
{
    UnkM432DllStruct *p = object->data;
    s32 i = object->work[0];

    if (!m432ParkInit[i]) {
        m432ParkInit[i] = 1;
        M432ParkPosGet(p, &m432ParkPos[i]);
        p->unk_00.unk_6C = m432ParkPos[i];
        p->unk_00.unk_78 = m432ParkPos[i];
        p->unk_00.unk_9C = 0.0f; /* facing back, toward the partner coming */
        p->unk_00.unk_04 = NULL; /* no camera fence while waiting */
        p->unk_00.unk_3C |= 8;   /* nobody bumps into them */
    }
    if (lbl_1_bss_41C->work[0] >= 0x3E9) {
        Hu3DModelAttrReset(object->mdlId[0], HU3D_ATTR_DISPOFF);
    }
    if (lbl_1_bss_41C->work[0] >= 0x3EC) {
        if (!m432ParkEnd[i]) {
            m432ParkEnd[i] = 1;
            Hu3DModelAttrReset(object->mdlId[0], HU3D_MOTATTR_PAUSE);
            if (lbl_1_bss_3FC == 0) {
                Hu3DMotionShiftSet(object->mdlId[0], object->mtnId[9], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            }
            else {
                Hu3DMotionShiftSet(object->mdlId[0], object->mtnId[10], 0.0f, 8.0f, HU3D_ATTR_NONE);
            }
        }
        fn_1_2DD4(&p->unk_00);
        return;
    }
    p->unk_00.unk_20 = 0;
    p->unk_00.unk_24 = 0;
    p->unk_00.unk_28 = 0;
    p->unk_00.unk_2C = 0;
    p->unk_00.unk_30 = 0;
    p->unk_00.unk_34 = 0;
    fn_1_40C0(&p->unk_00);
    if (-800.0f > p->unk_00.unk_6C.y) {
        /* fell (no floor where we guessed): back to the spot */
        p->unk_00.unk_6C = m432ParkPos[i];
        p->unk_00.unk_78 = m432ParkPos[i];
        p->unk_00.unk_84.x = p->unk_00.unk_84.y = p->unk_00.unk_84.z = 0.0f;
    }
    fn_1_2DD4(&p->unk_00);
}

/* the runner on track t reached the hero waiting there: tag, you're it */
static void M432Swap(s32 t)
{
    UnkM432DllStruct *old, *nw, *q;
    OMOBJ *oo, *no;
    s32 i;

    old = fn_1_51A8(t);
    oo = no = NULL;
    nw = NULL;
    for (i = 0; i < M432_OBJ; i++) {
        q = lbl_1_bss_410[i]->data;
        if (q == old) {
            oo = lbl_1_bss_410[i];
        }
        if ((q->unk_198 == 1) && (q->unk_184 == t)) {
            nw = q;
            no = lbl_1_bss_410[i];
        }
    }
    m432Swapped[t] = 1;
    if ((old == NULL) || (oo == NULL) || (nw == NULL) || (no == NULL)) {
        return;
    }
    nw->unk_198 = 0;
    nw->unk_17C = old->unk_17C;
    nw->unk_15C = old->unk_15C;
    nw->unk_178 = old->unk_178;
    nw->unk_16C = 0;
    nw->unk_C4 = NULL;
    nw->unk_C8 = NULL;
    nw->unk_148 = old->unk_148;
    nw->unk_14C = 0.0f;
    nw->unk_150 = 0.0f;
    nw->unk_154 = 0.0f;
    nw->unk_158 = 0.0f;
    nw->unk_13C.x = nw->unk_13C.y = nw->unk_13C.z = 0.0f;
    fn_1_5148(nw);
    nw->unk_180 = 0x7D3;
    nw->unk_00.unk_04 = fn_1_AA1C;
    nw->unk_00.unk_3C &= ~8;
    nw->unk_00.unk_9C = 180.0f;
    no->objFunc = fn_1_ED0C;
    CharFXPlay(nw->unk_18C, 0x125);

    old->unk_198 = 2;
    old->unk_C4 = NULL;
    old->unk_C8 = NULL;
    for (i = 0; i < 9; i++) {
        espDispOff(old->unk_118[i]);
    }
    m432ParkInit[oo->work[0]] = 1;
    m432ParkPos[oo->work[0]] = old->unk_00.unk_6C;
    old->unk_00.unk_04 = NULL;
    old->unk_00.unk_3C |= 8;
    oo->objFunc = M432ParkFunc;
}

/* v17z61: put the hidden partner at pos, standing, with no panel */
#define M432_PLATFORM_DONE_Z -10210.0f /* the room moves on at -10200 */
static void M432HiddenWarp(UnkM432DllStruct *q, Vec *pos)
{
    s32 i;

    if (q->unk_180 != 0x7D3) {
        q->unk_180 = 0x7D3;
        fn_1_4ED8(&q->unk_00, 0);
    }
    q->unk_00.unk_6C = *pos;
    q->unk_00.unk_78 = *pos;
    q->unk_00.unk_84.x = q->unk_00.unk_84.y = q->unk_00.unk_84.z = 0.0f;
    q->unk_00.unk_3C |= 8; /* Bowser doesn't bump into him */
    q->unk_C4 = NULL;
    q->unk_C8 = NULL;
    q->unk_D0 = NULL;
    for (i = 0; i < 9; i++) {
        espDispOff(q->unk_118[i]);
    }
    lbl_1_bss_0[q->unk_184 >> 1].unk_1F0[q->unk_184 & 1] = pos->z;
}

/* every frame, before the course update */
static void M432Frame(void)
{
    UnkBss0Struct *b;
    UnkM432DllBss0SubStruct *e, *sw;
    UnkM432DllStruct *p, *old;
    OMOBJ *obj;
    s32 t, j, secs;
    s32 spun;
    float dx, dz;

    if (!m432Bowser) {
        return;
    }
    /* Bowser's controller; with none synced to the app the computer runs for him (v17z40) */
    BowserModePadUpdate();
    /* v17z40 (Kyle): the computer plays Bowser only while no controller is
     * synced to the companion app; with one synced he is never taken over */
    m432Idle = 0;
    m432BowserCom = !BowserModePadSynced();
    if (lbl_1_bss_41C->work[0] < 0x3E9) {
        return; /* the players set up on the first frame */
    }
    m432NoBump = &((UnkM432DllStruct *)M432Obj(M432_MINION)->data)->unk_00;
    /* the hidden characters stay hidden */
    for (j = M432_BOWSER; j <= M432_MINION; j++) {
        Hu3DModelAttrSet(M432Obj(j)->mdlId[0], HU3D_ATTR_DISPOFF);
    }
    if ((lbl_1_bss_41C->work[0] >= 0x3EB) && (lbl_1_bss_3FC < 0)) {
        /* Bowser's side: doors open by themselves, platforms turn */
        b = &lbl_1_bss_0[1];
        spun = 0;
        for (t = 0; t < 2; t++) {
            p = fn_1_51A8(2 + t);
            /* a switch that is already done is skipped, so the computer
             * never walks back to one */
            if ((p != NULL) && (p->unk_180 == 0x7D3) && (p->unk_17C < 0x1F) && (b->unk_10[t][p->unk_17C].unk_14 & 0x100)
                && (25.0f <= b->unk_10[t][p->unk_17C].unk_38)) {
                p->unk_17C++;
            }
            for (e = b->unk_10[t], j = 0; j < 0x1F; j++, e++) {
                if (e->unk_14 & 0x600) {
                    /* v17z61: one auto-turning panel per platform (the
                     * platform adds up every panel of its kind), and the
                     * hidden partner no longer adds turns of his own */
                    if (!(spun & (e->unk_14 & 0x600))) {
                        spun |= e->unk_14 & 0x600;
                        if (e->unk_3C < M432_SPIN_AUTO) {
                            e->unk_3C = M432_SPIN_AUTO;
                        }
                    }
                    else if (e->unk_3C > 0.0f) {
                        e->unk_3C = 0.0f;
                    }
                }
                if ((t == 1) && (e->unk_14 & 0x100)) {
                    /* v17z30b: the minion's levers for Bowser's doors are
                     * gone: Bowser works his own doors */
                    e->unk_14 &= ~0x100;
                }
                if ((p != NULL) && (e->unk_14 == 1) && (e->unk_04 != NULL)) {
                    dz = p->unk_00.unk_6C.z - e->unk_2C.z;
                    sw = fn_1_5208(1, e);
                    if (sw == NULL) {
                        continue;
                    }
                    if (t == 1) {
                        /* the invisible minion's doors open on their own */
                        if ((dz < 700.0f) && (dz > -700.0f) && ((sw->unk_38 += M432_DOOR_AUTO) > 25.0f)) {
                            sw->unk_38 = 25.0f;
                        }
                    }
                    else if ((dz > 0.0f) && (dz < M432_LEVER_REACH) && (p->unk_00.unk_38 == 0)) {
                        /* Bowser's lever is at his door: mash B in front of it */
                        if (m432BowserCom) {
                            sw->unk_38 += M432_LEVER_COM;
                        }
                        else if (p->unk_00.unk_28 & PAD_BUTTON_B) {
                            sw->unk_38 += M432_LEVER_PRESS;
                        }
                        if (sw->unk_38 > 25.0f) {
                            sw->unk_38 = 25.0f;
                        }
                    }
                }
            }
        }
        /* v17z61 (Kyle: Bowser stuck at the first platform): the room only
         * moves on once both of Bowser's lanes are past the platforms, and
         * the hidden partner could never cross by himself. Once Bowser is
         * across and on the ground, the hidden partner is put next to him. */
        if (b->unk_18 == 1) {
            p = M432Obj(M432_BOWSER)->data;
            old = M432Obj(M432_MINION)->data;
            if ((p->unk_00.unk_6C.z <= M432_PLATFORM_DONE_Z) && (p->unk_00.unk_38 == 0)
                && (old->unk_00.unk_6C.z > M432_PLATFORM_DONE_Z)) {
                M432HiddenWarp(old, &p->unk_00.unk_6C);
            }
        }
        /* v17z82: in every room the hidden partner is kept close behind
         * Bowser. He no longer counts for moving on; this keeps him near
         * the last crank so he still helps turn it. */
        if (b->unk_18 < 3) {
            p = M432Obj(M432_BOWSER)->data;
            old = M432Obj(M432_MINION)->data;
            if ((p->unk_00.unk_38 == 0) && (old->unk_00.unk_6C.z > (p->unk_00.unk_6C.z + 600.0f))) {
                M432HiddenWarp(old, &p->unk_00.unk_6C);
            }
        }
        /* heroes' side: the hand-off past the platforms */
        b = &lbl_1_bss_0[0];
        if (b->unk_18 >= 2) {
            for (t = 0; t < 2; t++) {
                if (m432Swapped[t]) {
                    continue;
                }
                old = fn_1_51A8(t);
                if ((old == NULL) || (old->unk_180 != 0x7D3) || (old->unk_00.unk_38 != 0)) {
                    continue;
                }
                if ((b->unk_08 != NULL) && (b->unk_08->data == old)) {
                    continue;
                }
                if ((b->unk_0C != NULL) && (b->unk_0C->data == old)) {
                    continue;
                }
                for (j = 0; j < M432_OBJ; j++) {
                    p = lbl_1_bss_410[j]->data;
                    if ((p->unk_198 == 1) && (p->unk_184 == t)) {
                        dx = old->unk_00.unk_6C.x - p->unk_00.unk_6C.x;
                        dz = old->unk_00.unk_6C.z - p->unk_00.unk_6C.z;
                        if ((((dx * dx) + (dz * dz)) < (300.0f * 300.0f)) || (old->unk_00.unk_6C.z < (p->unk_00.unk_6C.z + 100.0f))) {
                            M432Swap(t);
                        }
                        break;
                    }
                }
            }
        }
    }
    /* Bowser's model takes the place of his hidden character */
    if (m432BowserMdl != -1) {
        obj = M432Obj(M432_BOWSER);
        p = obj->data;
        if (lbl_1_bss_41C->work[0] >= 0x3E9) {
            Hu3DModelAttrReset(m432BowserMdl, HU3D_ATTR_DISPOFF);
        }
        Hu3DModelPosSet(m432BowserMdl, obj->trans.x, obj->trans.y, obj->trans.z);
        Hu3DModelRotSet(m432BowserMdl, 0.0f, obj->rot.y, 0.0f);
        /* v17z92: he does what the hidden character does */
        j = M432HiddenMotion(obj);
        t = m432MotMap[j];
        if ((t == M432_BMOT_PUMP) && m432PoseOk) {
            t = M432_BMOT_IDLE; /* v17z97: the fitted pump pose is laid over his idle */
        }
        if (j != m432BowserHid) {
            m432BowserHid = j;
            if ((t == M432_BMOT_JUMP) && (m432BowserMotCur == M432_BMOT_JUMP)) {
                m432BowserMotCur = -1; /* a new jump starts the motion over */
            }
        }
        if (t >= 0) {
            M432BowserMotion(t);
        }
        else if (m432BowserMotCur != M432_BMOT_JUMP) {
            M432BowserMotion(M432_BMOT_IDLE); /* landing: a jump plays out, anything else stands */
        }
        if ((m432BowserMotCur == M432_BMOT_PUMP) && (m432BowserMot[M432_BMOT_PUMP] != m432BowserMot[M432_BMOT_IDLE])) {
            /* the pump stroke (0 to 1) picks the frame, as the game does for a hero */
            M432BowserFrameSet(M432_BMOT_PUMP, M432_PUMP_F0 + ((M432_PUMP_F1 - M432_PUMP_F0) * p->unk_158));
        }
        else if ((j == 6) && (m432BowserMotCur == M432_BMOT_JUMP) && (m432BowserMot[M432_BMOT_JUMP] != m432BowserMot[M432_BMOT_IDLE])) {
            M432BowserFrameSet(M432_BMOT_JUMP, M432_JUMP_HANG); /* on Lakitu's line: held in the air */
        }
        M432BowserPoseFrame(obj, p); /* v17z97: after this frame's motion changes */
    }
    /* the app: time left, and which room each side is in (1-5) */
    secs = (300 * REFRESH_RATE - lbl_1_bss_57C + REFRESH_RATE - 1) / REFRESH_RATE;
    if (secs < 0) {
        secs = 0;
    }
    if (lbl_1_bss_41C->work[0] < 0x3EB) {
        secs = 300;
    }
    BowserModeLiveInfo(0, secs / 60);
    BowserModeLiveInfo(1, secs % 60);
    BowserModeLiveInfo(2, lbl_1_bss_0[0].unk_18 + 1);
    BowserModeLiveInfo(3, lbl_1_bss_0[1].unk_18 + 1);
}

void fn_1_ED0C(OMOBJ *object)
{
    float var_f31;
    float var_f30;
    float var_f26;
    UnkBss0Struct *var_r28;
    UnkM432DllStruct *var_r31;
    s32 var_r26;
    s32 var_r22;

    var_r31 = object->data;
    var_r28 = &lbl_1_bss_0[var_r31->unk_184 >> 1];
    if (lbl_1_bss_41C->work[0] >= 0x3EC) {
        if (lbl_1_bss_3FC != (var_r31->unk_184 & 2)) {
            var_r26 = 1;
            if (var_r31->unk_00.unk_A8 < var_r31->unk_00.unk_6C.y) {
                var_r26 = 0;
            }
            if (var_r31->unk_180 == 0x7D7) {
                var_r26 = 0;
            }
            if (var_r31->unk_180 == 0x7D8) {
                var_r26 = 0;
            }
            if (var_r31->unk_180 == 0x7D9) {
                var_r26 = 0;
            }
            if ((var_r31->unk_180 == 0x7D3) && (var_r31->unk_00.unk_38 == 1)) {
                var_r26 = 0;
            }
            if (var_r26 != 0) {
                var_r31->unk_180 = 0x7DA;
                if (lbl_1_bss_3FC >= 0) {
                    Hu3DModelAttrReset(object->model[0], HU3D_MOTATTR_PAUSE);
                    Hu3DMotionShiftSet(object->model[0], object->motion[10], 0.0f, 8.0f, HU3D_ATTR_NONE);
                }
                else {
                    var_r31->unk_168 = 1;
                    Hu3DModelAttrReset(object->model[0], HU3D_MOTATTR_PAUSE);
                    Hu3DMotionShiftSet(object->model[0], object->motion[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                }
            }
        }
        else {
            var_r31->unk_180 = 0x7DB;
            var_r31->unk_13C.x += 100.0f * (var_r31->unk_184 & 1 ? -1.0f : 1.0f);
            var_r31->unk_13C.z += -475.0f;
            Hu3DModelAttrReset(object->model[0], HU3D_MOTATTR_PAUSE);
            Hu3DMotionShiftSet(object->model[0], object->motion[2], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
        if (var_r31->unk_180 >= 0x7DA) {
            for (var_r22 = 0; var_r22 < 9; var_r22++) {
                espDispOff(var_r31->unk_118[var_r22]);
            }
            if ((lbl_1_bss_3FC == (var_r31->unk_184 & 2)) && !m432Bowser) {
                GWPlayerCoinWinSet(var_r31->unk_188, 10);
            }
            object->func = fn_1_10250;
            return;
        }
    }
    if (M432IsCom(var_r31) != 0) {
        var_r31->unk_00.unk_20 = 0;
        var_r31->unk_00.unk_24 = 0;
        var_r31->unk_00.unk_28 = 0;
        var_r31->unk_00.unk_2C = 0;
        var_r31->unk_00.unk_30 = 0;
        var_r31->unk_00.unk_34 = 0;
        fn_1_93BC(var_r31);
    }
    else if (var_r31->unk_188 == M432_BOWSER) {
        /* v17z30: Bowser's controller. L and R pump the balloon. */
        var_r31->unk_00.unk_20 = bowserPadStkX;
        var_r31->unk_00.unk_24 = bowserPadStkY;
        var_r31->unk_00.unk_28 = bowserPadBtnDown;
        var_r31->unk_00.unk_2C = bowserPadBtn;
        var_r31->unk_00.unk_30 = (bowserPadBtn & PAD_TRIGGER_L) ? 150 : 0;
        var_r31->unk_00.unk_34 = (bowserPadBtn & PAD_TRIGGER_R) ? 150 : 0;
    }
    else {
        var_r31->unk_00.unk_20 = HuPadStkX[var_r31->unk_190];
        var_r31->unk_00.unk_24 = HuPadStkY[var_r31->unk_190];
        var_r31->unk_00.unk_28 = HuPadBtnDown[var_r31->unk_190];
        var_r31->unk_00.unk_2C = HuPadBtn[var_r31->unk_190];
        var_r31->unk_00.unk_30 = HuPadTrigL[var_r31->unk_190];
        var_r31->unk_00.unk_34 = HuPadTrigR[var_r31->unk_190];
    }
    if ((var_r31->unk_180 == 0x7D3) && ((var_r31->unk_13C.x != 0.0f) || (var_r31->unk_13C.z != 0.0f))) {
        var_f30 = var_r31->unk_13C.x - var_r31->unk_00.unk_6C.x;
        var_f31 = var_r31->unk_13C.z - var_r31->unk_00.unk_6C.z;
        if (var_r31->unk_00.unk_BC < ABS(var_f31)) {
            var_f30 = 0.0f;
        }
        var_f26 = sqrtf((var_f30 * var_f30) + (var_f31 * var_f31));
        if (10.0f <= var_f26) {
            var_f30 /= var_f26;
            var_f31 /= var_f26;
        }
        else {
            var_f30 = 0.0f;
            var_f31 = 0.0f;
            var_r31->unk_00.unk_9C = var_r31->unk_148;
        }
        var_r31->unk_00.unk_20 = 72.0f * var_f30;
        var_r31->unk_00.unk_24 = 72.0f * -var_f31;
        var_r31->unk_00.unk_28 = 0;
        var_r31->unk_00.unk_2C = 0;
        var_r31->unk_00.unk_30 = 0;
        var_r31->unk_00.unk_34 = 0;
    }
    switch (var_r31->unk_180) {
        case 0x7D3:
            if ((var_r31->unk_16C != 0) && ((var_r31->unk_00.unk_3C & 0x101) != 0)) {
                var_r31->unk_16C = 0;
                var_r31->unk_00.unk_3C &= 0xFFFFFFEF;
                fn_1_4ED8(&var_r31->unk_00, 0);
            }
            fn_1_40C0(&var_r31->unk_00);
            fn_1_C33C(var_r31);
            if ((NULL != var_r31->unk_C4) && (NULL != var_r31->unk_C8)) {
                var_r31->unk_180 = fn_1_BF08(var_r31);
                switch (var_r31->unk_180) {
                    case 0x7D4:
                        var_r31->unk_14C = 0.0f;
                        var_r31->unk_C8->unk_38 = 1.0f;
                        var_r28->unk_1D4 = 0.5f;
                        if (var_r28->unk_1CC < 0) {
                            var_r28->unk_1CC = HuAudFXPlay((var_r31->unk_184 & 2) == 0 ? 0x68C : 0x68D);
                        }
                        if (var_r28->unk_1D0 < 0) {
                            var_r28->unk_1D0 = HuAudFXPlay((var_r31->unk_184 & 2) == 0 ? 0x695 : 0x696);
                        }
                        Hu3DMotionShiftSet(object->model[0], object->motion[5], 0.0f, 8.0f, HU3D_MOTATTR_PAUSE);
                        break;
                    case 0x7D5:
                        var_r31->unk_14C = 0.0f;
                        var_r31->unk_C8->unk_3C += 3.0f;
                        if (var_r28->unk_1D8 < 0) {
                            var_r28->unk_1DC = 0.5f;
                            var_r28->unk_1D8 = HuAudFXPlay((var_r31->unk_184 & 2) == 0 ? 0x68E : 0x68F);
                        }
                        Hu3DMotionShiftSet(
                            object->model[0], object->motion[7], 120.0 * (fmod(var_r31->unk_C8->unk_38, 360.0) / 360.0), 8.0f, HU3D_MOTATTR_PAUSE);
                        break;
                    case 0x7D6:
                        var_r31->unk_14C = 0.0f;
                        var_r31->unk_150 = -1.0f;
                        var_r31->unk_158 = 0.0f;
                        var_r31->unk_154 = 0.0f;
                        Hu3DMotionShiftSet(object->model[0], object->motion[8], 0.0f, 8.0f, HU3D_MOTATTR_PAUSE);
                        break;
                }
            }
            else if (-800.0f > var_r31->unk_00.unk_6C.y) {
                var_r31->unk_00.unk_3C |= 0x10;
                if (NULL == lbl_1_bss_0[var_r31->unk_184 >> 1].unk_08) {
                    lbl_1_bss_0[var_r31->unk_184 >> 1].unk_08 = object;
                    lbl_1_bss_0[var_r31->unk_184 >> 1].unk_1B4 = -1;
                }
                else {
                    lbl_1_bss_0[var_r31->unk_184 >> 1].unk_0C = object;
                }
            }
            break;
        case 0x7D4:
            fn_1_C724(var_r31, object, lbl_1_bss_0[var_r31->unk_184 >> 1].unk_04);
            break;
        case 0x7D5:
            fn_1_D0E0(var_r31, object, lbl_1_bss_0[var_r31->unk_184 >> 1].unk_04);
            break;
        case 0x7D6:
            fn_1_D9EC(var_r31, object, lbl_1_bss_0[var_r31->unk_184 >> 1].unk_04);
            break;
        case 0x7D7:
            fn_1_E3B4(var_r31, object);
            break;
        case 0x7D8:
            fn_1_E9E4(var_r31);
            break;
        case 0x7D9:
            break;
        default:
            OSReport("*** player mode error(%d)!!\n", var_r31->unk_180);
            break;
    }
    fn_1_EC7C(var_r31, object);
    fn_1_BAA8(var_r31);

    lbl_1_bss_0[var_r31->unk_184 >> 1].unk_1E8 += 1.0f;

    lbl_1_bss_0[var_r31->unk_184 >> 1].unk_1EC += fn_1_A974(var_r31);
    lbl_1_bss_0[var_r31->unk_184 >> 1].unk_1F0[var_r31->unk_184 & 1] = var_r31->unk_00.unk_6C.z;
    fn_1_2DD4(&var_r31->unk_00);
}

void fn_1_10250(omObjData *object)
{
    float var_f31;
    float var_f30;
    float var_f24;
    UnkM432DllStruct *var_r31;
    omObjData *var_r29;

    var_r31 = object->data;
    var_r29 = lbl_1_bss_0[var_r31->unk_184 >> 1].unk_04;
    switch (var_r31->unk_180) {
        case 0x7D0:
            if (lbl_1_bss_41C->work[0] >= 0x3E9) {
                var_r31->unk_180++;
                if (!M432Hidden(var_r31)) {
                    Hu3DModelAttrReset(object->mdlId[0], HU3D_ATTR_DISPOFF);
                    CharFXPlay(var_r31->unk_18C, 0x125);
                }
            }
            break;
        case 0x7D1:
            var_r31->unk_00.unk_20 = 0;
            var_r31->unk_00.unk_24 = 0x48;
            var_r31->unk_00.unk_28 = 0x100;
            var_r31->unk_00.unk_2C = 0x100;
            fn_1_40C0(&var_r31->unk_00);
            if (200.0f > var_r31->unk_00.unk_6C.y) {
                var_r31->unk_00.unk_84.y = (20.0f*(80.3f/REFRESH_RATE));
                var_r31->unk_00.unk_A4 = 1.0f;
            }
            else {
                var_r31->unk_180++;
            }
            break;
        case 0x7D2:
            var_r31->unk_00.unk_20 = 0;
            var_r31->unk_00.unk_24 = 0;
            var_r31->unk_00.unk_28 = 0;
            var_r31->unk_00.unk_2C = 0;
            if (var_r31->unk_00.unk_38 == 1) {
                var_r31->unk_00.unk_24 = 0x48;
            }
            fn_1_40C0(&var_r31->unk_00);
            if ((var_r31->unk_00.unk_38 == 0) && (lbl_1_bss_41C->work[0] >= 0x3EB)) {
                var_r31->unk_180++;
                object->func = fn_1_ED0C;
            }
            break;
        case 0x7DA:
            if ((var_r31->unk_168 != 0) && (lbl_1_bss_3FC < 0) && (lbl_1_bss_41C->work[0] >= 0x3F1)) {
                var_r31->unk_168 = 0;
                Hu3DModelAttrReset(object->model[0], HU3D_MOTATTR_PAUSE);
                Hu3DMotionShiftSet(object->model[0], object->motion[10], 0.0f, 8.0f, HU3D_ATTR_NONE);
            }
            break;
        case 0x7DB:
            var_f31 = var_r31->unk_13C.x - var_r31->unk_00.unk_6C.x;
            var_f30 = var_r31->unk_13C.z - var_r31->unk_00.unk_6C.z;
            if (1.0f > ABS(var_f31)) {
                if (1.0f > ABS(var_f30)) {
                    var_r31->unk_180++;
                    var_r31->unk_160 = 0.0f;
                    var_r31->unk_164 = var_r31->unk_00.unk_6C.y;
                    Hu3DMotionShiftSet(object->model[0], object->motion[3], 0.0f, 8.0f, HU3D_ATTR_NONE);
                    break;
                }
            }
            if (1.0f < ABS(var_f31)) {
                var_f30 = 0.0f;
            }
            var_f24 = sqrtf((var_f31 * var_f31) + (var_f30 * var_f30));
            if (10.0f < var_f24) {
                var_f31 = 10.0f * (var_f31 / var_f24);
                var_f30 = 10.0f * (var_f30 / var_f24);
            }
            var_r31->unk_00.unk_6C.x += var_f31;
            var_r31->unk_00.unk_6C.z += var_f30;

            var_r31->unk_00.unk_9C = fn_1_1E20(var_r31->unk_00.unk_9C, atan2d(var_f31, var_f30), 0.4f);
            break;
        case 0x7DC:
            var_r31->unk_160 += 5.0f;
            var_r31->unk_00.unk_6C.z -= 10.0f;
            var_r31->unk_00.unk_6C.y = lbl_1_bss_0[var_r31->unk_184 >> 1].unk_118.y + (120.0 * sind(var_r31->unk_160));
            if (180.0f <= var_r31->unk_160) {
                var_r31->unk_180++;
                Hu3DMotionShiftSet(object->model[0], object->motion[4], 0.0f, 8.0f, HU3D_ATTR_NONE);
            }
            break;
        case 0x7DD:
            if ((Hu3DMotionShiftIDGet(object->model[0]) < 0) && (Hu3DMotionEndCheck(object->model[0]) != 0)) {
                var_r31->unk_180++;
                Hu3DMotionShiftSet(object->model[0], object->motion[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                Hu3DModelAttrReset(var_r29->model[9], HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrReset(var_r29->model[15], HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrReset(var_r29->model[23], HU3D_MOTATTR_PAUSE);
                HuAudFXPlay(0x694);
            }
            break;
        case 0x7DE:
            var_r31->unk_00.unk_9C = fn_1_1E20(var_r31->unk_00.unk_9C, 0.0f, 0.4f);
            if ((Hu3DMotionEndCheck(var_r29->model[9]) != 0) && (Hu3DMotionEndCheck(var_r29->model[15]) != 0)) {
                var_r31->unk_180++;
            }
            break;
        case 0x7DF:
            var_r31->unk_00.unk_6C.y = lbl_1_bss_0[var_r31->unk_184 >> 1].unk_118.y;
            if (lbl_1_bss_41C->work[0] >= 0x3F1) {
                var_r31->unk_180++;
                Hu3DMotionShiftSet(object->mdlId[0], object->mtnId[9], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                if (!M432Hidden(var_r31)) {
                    CharFXPlay(var_r31->unk_18C, 0x125);
                }
            }
            break;
        case 0x7E0:
            var_r31->unk_00.unk_6C.y = lbl_1_bss_0[var_r31->unk_184 >> 1].unk_118.y;
            break;
        case 0x7D3:
        case 0x7D4:
        case 0x7D5:
        case 0x7D6:
        case 0x7D7:
        case 0x7D8:
        case 0x7D9:
        default:
            OSReport("*** player mode error(%d)!!\n", var_r31->unk_180);
            break;
    }
    fn_1_EC7C(var_r31, object);
    fn_1_2DD4(&var_r31->unk_00);
}

void fn_1_10CCC(omObjData *object)
{
    Vec sp8;

    UnkM432DllStruct *var_r31;
    s32 var_r29;
    UnkM432DllBss0SubStruct *var_r26;

    var_r31 = object->data;
    var_r26 = lbl_1_bss_0[var_r31->unk_184 >> 1].unk_10[var_r31->unk_184 & 1];
    var_r31->unk_18C = M432Chr(var_r31->unk_188);
    var_r31->unk_190 = (var_r31->unk_188 < 4) ? GWPlayerCfg[var_r31->unk_188].pad_idx : 0;
    var_r31->unk_180 = 0x7D0;
    var_r31->unk_168 = 0;
    var_r31->unk_CC = NULL;
    var_r31->unk_C4 = NULL;
    var_r31->unk_C8 = NULL;
    var_r31->unk_150 = 0.0f;
    var_r31->unk_158 = 0.0f;
    var_r31->unk_154 = 0.0f;
    var_r31->unk_17C = 0;
    var_r31->unk_15C = 10000.0f;
    var_r31->unk_178 = 0;
    var_r31->unk_16C = 0;
    var_r31->unk_104 = 0.5f;
    var_r31->unk_108 = 0.0f;
    fn_1_5148(var_r31);
    sp8 = var_r26[var_r31->unk_17C++].unk_2C;
    sp8.y -= 200.0f;
    fn_1_2C1C(&var_r31->unk_00, object, var_r31->unk_188, var_r31->unk_18C, lbl_1_data_268, 0, &sp8, 180.0f);
    var_r31->unk_00.unk_04 = fn_1_AA1C;
    var_r31->unk_00.unk_08 = fn_1_ACC8;
    fn_1_2DC8(&var_r31->unk_00, 1, (var_r31->unk_184 & 2) == 0 ? lbl_1_data_354 : lbl_1_data_36C);
    var_r31->unk_00.unk_0C = fn_1_AF28;
    var_r31->unk_13C.x = 0.0f;
    var_r31->unk_13C.y = 0.0f;
    var_r31->unk_13C.z = 0.0f;
    if (M432Hidden(var_r31)) {
        /* v17z60: a hidden spare reads its model and its 11 moves one file
         * at a time, so none of its folders ever lands in the DVD memory */
        CharDataShortForceSet(TRUE);
    }
    object->mdlId[0] = CharModelCreate(lbl_1_data_0[var_r31->unk_18C], 4);
    CharModelStepFxSet(lbl_1_data_0[var_r31->unk_18C], 0);
    /* v17z90 (Kyle: the invisible partner left a smoke trail): no dust or
     * smoke from Bowser's hidden partner. Bowser's own hidden runner keeps
     * his, it is Bowser's dust. */
    CharModelFxFlagSet(lbl_1_data_0[var_r31->unk_18C], (m432Bowser && (var_r31->unk_188 > M432_BOWSER)) ? FALSE : TRUE);
    for (var_r29 = 0; var_r29 < 0xB; var_r29++) {
        object->mtnId[var_r29] = CharMotionCreate(lbl_1_data_0[var_r31->unk_18C], lbl_1_data_108[var_r31->unk_18C][var_r29]);
        CharMotionSet(lbl_1_data_0[var_r31->unk_18C], object->mtnId[var_r29]);
    }
    if (M432Hidden(var_r31)) {
        CharDataShortForceSet(FALSE);
        /* belt and braces: nothing should be open, but close it if it is */
        HuDataDirClose(m432CharMdlDir[lbl_1_data_0[var_r31->unk_18C] & 7]);
        CharMotionDataClose(lbl_1_data_0[var_r31->unk_18C]);
    }
    Hu3DModelCameraSet(object->mdlId[0], lbl_1_data_A0[var_r31->unk_184 >> 1]);
    Hu3DModelAttrSet(object->mdlId[0], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(object->mdlId[0], HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(object->mdlId[0], 2);
    Hu3DMotionSet(object->mdlId[0], object->mtnId[0]);
    Hu3DModelShadowSet(object->mdlId[0]);
    fn_1_2DD4(&var_r31->unk_00);
    for (var_r29 = 0; var_r29 < 9; var_r29++) {
        var_r31->unk_118[var_r29] = espEntry(lbl_1_data_288[var_r29], 0, 0);
        espDrawNoSet(var_r31->unk_118[var_r29], 0);
        espDispOff(var_r31->unk_118[var_r29]);
        espAttrSet(var_r31->unk_118[var_r29], HUSPR_ATTR_NOANIM);
        espBankSet(var_r31->unk_118[var_r29], 0);
        espPriSet(var_r31->unk_118[var_r29], 0x80 - var_r29);
    }
    espTPLvlSet(var_r31->unk_118[0], 0.9f);
    espTPLvlSet(var_r31->unk_118[1], 0.9f);
    if ((M432IsCom(var_r31) != 0) || (var_r31->unk_188 >= 4)) {
        /* v17z30: Bowser gets a COM brain too, for when he leaves the pad */
        switch (M432Diff(var_r31)) {
            case 0:
                var_r31->unk_CC = &lbl_1_data_1794;
                break;
            case 1:
                var_r31->unk_CC = &lbl_1_data_17B4;
                break;
            case 2:
                var_r31->unk_CC = &lbl_1_data_17D4;
                break;
            case 3:
            default:
                var_r31->unk_CC = &lbl_1_data_17F4;
                break;
        }
    }
    CharModelLayerSetAll2(5);
    CharMotionDataClose(lbl_1_data_0[var_r31->unk_18C]);
    object->objFunc = fn_1_10250;
    if (var_r31->unk_198 != 0) {
        object->objFunc = M432ParkFunc; /* v17z30: waits past the platforms */
    }
}

void fn_1_113F0(omObjData *object) { }

void fn_1_113F4(omObjData *var_r31)
{
    s32 sp48;

    UnkM432DllBss0SubStruct *var_r30;
    s32 var_r28;
    UnkBss0Struct *var_r22;

    var_r22 = &lbl_1_bss_0[var_r31->work[0]];
    var_r31->model[0] = fn_1_46C(DATA_MAKE_NUM(DATADIR_M432, 0x02));
    Hu3DModelCameraSet(var_r31->model[0], lbl_1_data_A0[var_r31->work[0]]);
    Hu3DModelAttrSet(var_r31->model[0], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(var_r31->model[0], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(var_r31->model[0], HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(var_r31->model[0], 0);

    var_r31->model[1] = fn_1_46C(DATA_MAKE_NUM(DATADIR_M432, 0x04));
    Hu3DModelCameraSet(var_r31->model[1], lbl_1_data_A0[var_r31->work[0]]);
    Hu3DModelAttrSet(var_r31->model[1], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(var_r31->model[1], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(var_r31->model[1], HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(var_r31->model[1], 0);

    var_r31->model[2] = fn_1_46C(lbl_1_data_528[var_r31->work[0]]);
    Hu3DModelCameraSet(var_r31->model[2], lbl_1_data_A0[var_r31->work[0]]);
    Hu3DModelAttrSet(var_r31->model[2], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(var_r31->model[2], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(var_r31->model[2], HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(var_r31->model[2], 1);

    var_r31->model[3] = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_M432, 0x01));
    Hu3DModelCameraSet(var_r31->model[3], lbl_1_data_A0[var_r31->work[0]]);
    Hu3DModelAttrSet(var_r31->model[3], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(var_r31->model[3], HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(var_r31->model[3], HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(var_r31->model[3], 0);

    var_r31->model[24] = fn_1_46C(DATA_MAKE_NUM(DATADIR_M432, 0x03));
    Hu3DModelCameraSet(var_r31->model[24], lbl_1_data_A0[var_r31->work[0]]);
    Hu3DModelLayerSet(var_r31->model[24], 0);
    Hu3DModelPosSet(var_r31->model[24], 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(var_r31->model[24], 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrSet(var_r31->model[24], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(var_r31->model[24], HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(var_r31->model[24], HU3D_MOTATTR_LOOP);

    var_r31->model[25] = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_M432, 0x07));
    Hu3DMotionSet(var_r31->model[25], Hu3DJointMotionFile(var_r31->model[25], DATA_MAKE_NUM(DATADIR_M432, 0x08)));
    Hu3DModelCameraSet(var_r31->model[25], lbl_1_data_A0[var_r31->work[0]]);
    Hu3DModelAttrSet(var_r31->model[25], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(var_r31->model[25], HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(var_r31->model[25], HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(var_r31->model[25], 2);
    Hu3DModelShadowSet(var_r31->model[25]);
    omSetTra(var_r31, var_r22->unk_28.x, 0.0f, 0.0f);
    omSetRot(var_r31, 0.0f, 0.0f, 0.0f);
    for (var_r28 = 0; var_r28 < 0x1A; var_r28++) {
        Hu3DModelPosSet(var_r31->model[var_r28], var_r22->unk_28.x, 0.0f, 0.0f);
        Hu3DModelRotSet(var_r31->model[var_r28], 0.0f, 0.0f, 0.0f);
    }
    for (var_r28 = 0; var_r28 < 2; var_r28++) {
        var_r22->unk_10[var_r28] = HuMemDirectMallocNum(HEAP_SYSTEM, 31 * sizeof(UnkM432DllBss0SubStruct), MEMORY_DEFAULT_NUM);
        memcpy(var_r22->unk_10[var_r28], var_r28 == 0 ? &lbl_1_data_5EC : &lbl_1_data_EDC, 31 * sizeof(UnkM432DllBss0SubStruct));
        for (var_r30 = var_r22->unk_10[var_r28], sp48 = 0; sp48 < 0x1F; sp48++, var_r30++) {
            fn_1_1D18(var_r31->model[3], var_r30->unk_00, &var_r30->unk_20);
            var_r30->unk_2C = var_r30->unk_20;
            var_r30->unk_38 = 0.0f;
            var_r30->unk_3C = 0.0f;
            var_r30->unk_40 = -1;
            var_r30->unk_44 = sp48;
            if ((var_r30->unk_08 > 0) && (var_r30->unk_0C[var_r31->work[0]] != 0)) {
                var_r31->model[var_r30->unk_08] = fn_1_46C(var_r30->unk_0C[var_r31->work[0]]);
                Hu3DModelCameraSet(var_r31->model[var_r30->unk_08], lbl_1_data_A0[var_r31->work[0]]);
                Hu3DModelLayerSet(var_r31->model[var_r30->unk_08], 0);
                Hu3DModelPosSet(var_r31->model[var_r30->unk_08], var_r30->unk_2C.x, var_r30->unk_2C.y, var_r30->unk_2C.z);
                Hu3DModelRotSet(var_r31->model[var_r30->unk_08], 0.0f, var_r30->unk_18, 0.0f);
                Hu3DModelAttrSet(var_r31->model[var_r30->unk_08], HU3D_ATTR_DISPOFF | HU3D_ATTR_NOCULL);
                Hu3DModelAttrSet(var_r31->model[var_r30->unk_08], HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrReset(var_r31->model[var_r30->unk_08], HU3D_MOTATTR_LOOP);
                Hu3DModelAttrReset(var_r31->model[var_r30->unk_08], HU3D_ATTR_DISPOFF);
            }
        }
    }
    for (var_r28 = 0; var_r28 < 4; var_r28++) {
        lbl_1_bss_0[var_r31->work[0]].unk_88[var_r28][2].y = 35.0f;
    }
    fn_1_1D18(var_r31->model[3], "m432_00-d0", &lbl_1_bss_0[var_r31->work[0]].unk_88[0][0]);
    fn_1_1D18(var_r31->model[3], "m432_00-d0", &lbl_1_bss_0[var_r31->work[0]].unk_88[1][0]);
    fn_1_1D18(var_r31->model[3], "m432_00-d1", &lbl_1_bss_0[var_r31->work[0]].unk_88[2][0]);
    fn_1_1D18(var_r31->model[3], "m432_00-d1", &lbl_1_bss_0[var_r31->work[0]].unk_88[3][0]);

    fn_1_5364(var_r31->work[0], var_r31);

    fn_1_1D18(var_r31->model[3], "m432_00-h0", &lbl_1_bss_0[var_r31->work[0]].unk_118);
    for (var_r28 = 0; var_r28 < 8; var_r28++) {
        fn_1_1D18(var_r31->model[3], lbl_1_data_3DC[var_r28], &lbl_1_bss_0[var_r31->work[0]].unk_130[var_r28]);
        if ((var_r28 % 4) < 2) {
            lbl_1_bss_0[var_r31->work[0]].unk_130[var_r28].z -= 150.0f;
        }
    }
    fn_1_1D18(var_r31->model[3], "m432_00-n0", &lbl_1_bss_0[var_r31->work[0]].unk_1C0);
    Hu3DModelShadowMapSet(var_r31->model[0]);
    Hu3DModelShadowMapSet(var_r31->model[20]);
    Hu3DModelShadowMapSet(var_r31->model[21]);
    Hu3DModelAttrReset(var_r31->model[0], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(var_r31->model[1], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(var_r31->model[2], HU3D_ATTR_DISPOFF);
    var_r31->func = fn_1_113F0;
}

void fn_1_12800(omObjData *object) { }

void fn_1_12804(omObjData *object)
{
    object->model[0] = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_M432, 0x00));
    Hu3DModelAttrSet(object->model[0], HU3D_ATTR_DISPOFF);
    omSetTra(object, lbl_1_bss_0[object->work[0]].unk_28.x, 0.0f, 0.0f);
    omSetRot(object, 0.0f, 0.0f, 0.0f);
    object->func = fn_1_12800;
}

void fn_1_128C8(omObjData *object)
{
    s32 var_r31;
    UnkM432DllStruct *var_r30;
    UnkM432DllStruct *var_r29;
    omObjData *var_r24;

    if (lbl_1_bss_41C->work[0] >= 0x3EB) {
        for (var_r31 = 0; var_r31 < 2; var_r31++) {
            var_r24 = lbl_1_bss_0[var_r31].unk_04;
            var_r30 = fn_1_51A8(var_r31 * 2);
            var_r29 = fn_1_51A8(var_r31 * 2 + 1);
            if ((var_r30->unk_180 == 0x7DF) && (var_r29->unk_180 == 0x7DF)) {
                lbl_1_bss_0[var_r31].unk_12C += 0.05f;
                if (12.0f < lbl_1_bss_0[var_r31].unk_12C) {
                    lbl_1_bss_0[var_r31].unk_12C = 12.0f;
                }
                lbl_1_bss_0[var_r31].unk_118.y += lbl_1_bss_0[var_r31].unk_12C;
                Hu3DModelPosSet(var_r24->model[22], lbl_1_bss_0[var_r31].unk_118.x, lbl_1_bss_0[var_r31].unk_118.y, lbl_1_bss_0[var_r31].unk_118.z);
                lbl_1_bss_0[var_r31].unk_28.y += 0.1f * ((500.0f + lbl_1_bss_0[var_r31].unk_118.y) - lbl_1_bss_0[var_r31].unk_28.y);
                lbl_1_bss_0[var_r31].unk_1C.y += 0.01f * (1000.0f - lbl_1_bss_0[var_r31].unk_1C.y);
                lbl_1_bss_0[var_r31].unk_1C.z += 0.002f * ((4000.0f + lbl_1_bss_0[var_r31].unk_118.z) - lbl_1_bss_0[var_r31].unk_1C.z);
                Hu3DCameraPosSetV(lbl_1_data_A0[var_r31], &lbl_1_bss_0[var_r31].unk_1C, &lbl_1_data_C8, &lbl_1_bss_0[var_r31].unk_28);
            }
            else {
                fn_1_623C(&lbl_1_bss_0[var_r31], var_r31, var_r30, var_r29);
                if (NULL != lbl_1_bss_0[var_r31].unk_08) {
                    fn_1_6F28(&lbl_1_bss_0[var_r31]);
                }
                if ((2.0f <= lbl_1_bss_0[var_r31].unk_1E8) && (lbl_1_bss_0[var_r31].unk_1EC != 0.0f)) {
                    fn_1_7C1C(&lbl_1_bss_0[var_r31], var_r30, var_r29);
                }
                lbl_1_bss_0[var_r31].unk_0C = NULL;
                lbl_1_bss_0[var_r31].unk_1E8 = 0.0f;
                lbl_1_bss_0[var_r31].unk_1EC = 0.0f;
                lbl_1_bss_0[var_r31].unk_1F0[0] = 0.0f;
                lbl_1_bss_0[var_r31].unk_1F0[1] = 0.0f;
            }
        }
#if VERSION_NTSC
        if (lbl_1_bss_41C->work[0] >= 0x3EC) {
            for (var_r31 = 0; var_r31 < 2; var_r31++) {
                if (lbl_1_bss_0[var_r31].unk_1CC >= 0) {
                    HuAudFXStop(lbl_1_bss_0[var_r31].unk_1CC);
                }
                if (lbl_1_bss_0[var_r31].unk_1D0 >= 0) {
                    HuAudFXStop(lbl_1_bss_0[var_r31].unk_1D0);
                }
                if (lbl_1_bss_0[var_r31].unk_1D8 >= 0) {
                    HuAudFXStop(lbl_1_bss_0[var_r31].unk_1D8);
                }
                lbl_1_bss_0[var_r31].unk_1CC = -1;
                lbl_1_bss_0[var_r31].unk_1D0 = -1;
                lbl_1_bss_0[var_r31].unk_1D8 = -1;
            }
        }
#endif
    }
}

void fn_1_12EA8(void)
{
    float var_f31;
    float var_f30;

    UnkBss0Struct *var_r31;
    s32 var_r30;

    for (var_r30 = 0; var_r30 < 2; var_r30++) {
        var_r31 = &lbl_1_bss_0[var_r30];
        if (var_r31->unk_7C == 0.0f) {
            var_r31->unk_1C = var_r31->unk_28;
            var_r31->unk_1C.x = var_r31->unk_1C.x + (var_r31->unk_68 * sind(var_r31->unk_64));
            var_r31->unk_1C.y += var_r31->unk_6C;
            var_r31->unk_1C.z = var_r31->unk_1C.z + (var_r31->unk_68 * cosd(var_r31->unk_64));
        }
        else {
            var_r31->unk_78 += 1.0f;
            var_f30 = var_r31->unk_78 / var_r31->unk_7C;
            var_f31 = sind((90.0f * var_f30)) * sind((90.0f * var_f30));

            var_r31->unk_1C.x = var_r31->unk_34.x + (var_f31 * (var_r31->unk_40.x - var_r31->unk_34.x));
            var_r31->unk_1C.y = var_r31->unk_34.y + (var_f31 * (var_r31->unk_40.y - var_r31->unk_34.y));
            var_r31->unk_1C.z = var_r31->unk_34.z + (var_f31 * (var_r31->unk_40.z - var_r31->unk_34.z));
            var_r31->unk_28.x = var_r31->unk_4C.x + (var_f31 * (var_r31->unk_58.x - var_r31->unk_4C.x));
            var_r31->unk_28.y = var_r31->unk_4C.y + (var_f31 * (var_r31->unk_58.y - var_r31->unk_4C.y));
            var_r31->unk_28.z = var_r31->unk_4C.z + (var_f31 * (var_r31->unk_58.z - var_r31->unk_4C.z));
            if (var_r31->unk_7C <= var_r31->unk_78) {
                var_r31->unk_68 = var_r31->unk_1C.z - var_r31->unk_28.z;
                var_r31->unk_6C = var_r31->unk_1C.y - var_r31->unk_28.y;
                var_r31->unk_78 = 0.0f;
                var_r31->unk_7C = 0.0f;
            }
        }
        Hu3DCameraPosSetV(lbl_1_data_A0[var_r30], &var_r31->unk_1C, &lbl_1_data_C8, &var_r31->unk_28);
    }
}

#if VERSION_NTSC
#define PRESENT_RECORD 5400
#else
#define PRESENT_RECORD 5250
#endif

void fn_1_131A8(omObjData *var_r28)
{
    Vec sp98;
    Vec sp8C;
    Vec sp80;
    UnkM432DllStruct *sp7C[1];

    float var_f31;
    float var_f30;
    float var_f27;
    float var_f26;

    UnkBss0Struct *var_r29;
    s32 var_r26;
    s32 var_r17;

    if (omSysExitReq != 0) {
        fn_1_1F58(-1);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 0x3C);
        var_r28->func = fn_1_1615C;
    }
    lbl_1_bss_580++;
    M432Frame(); /* v17z30: here, as the course object is gone in the balloon scene */
    switch (var_r28->work[0]) {
        case 0x3E8:
            if (WipeStatGet() == 0) {
                var_r28->work[0]++;
                lbl_1_bss_3F0 = 0.0f;
            }
            break;
        case 0x3E9:
            lbl_1_bss_3F0 += 1.0f;
            var_f31 = lbl_1_bss_3F0 / 60.0f;
            var_f30 = sind((90.0f * var_f31)) * sind((90.0f * var_f31));
            for (var_r26 = 0; var_r26 < 2; var_r26++) {
                lbl_1_bss_0[var_r26].unk_28.z = -300.0f + (-400.0f * var_f30);
            }
            fn_1_12EA8();
            if (60.0f <= lbl_1_bss_3F0) {
                var_r28->work[0]++;
                lbl_1_bss_3F0 = 0.0f;
            }
            break;
        case 0x3EA:
            if (lbl_1_bss_576 < 0) {
                lbl_1_bss_576 = MGSeqCreate(3, 0);
            }
            else {
                if ((lbl_1_bss_570 < 0) && ((MGSeqStatGet(lbl_1_bss_576) & 0x10) != 0)) {
                    fn_1_1F24(0x46);
                }
                if (MGSeqStatGet(lbl_1_bss_576) == 0) {
                    var_r28->work[0]++;
                    lbl_1_bss_57C = 0;
                    lbl_1_bss_576 = -1;
                    lbl_1_bss_3F0 = 0.0f;
                }
            }
            break;
        case 0x3EB:
            lbl_1_bss_57C++;
            if (lbl_1_bss_574 >= 0) {
                MGSeqParamSet(lbl_1_bss_574, 1, (300 * REFRESH_RATE + REFRESH_RATE - 1 - lbl_1_bss_57C) / REFRESH_RATE);
            }
            else if (lbl_1_bss_57C > 270 * REFRESH_RATE) {
                lbl_1_bss_574 = MGSeqCreate(1, (300 * REFRESH_RATE + REFRESH_RATE - 1 - lbl_1_bss_57C) / REFRESH_RATE, -1, -1);
                MGSeqPosSet(lbl_1_bss_574, 288.0f, 400.0f);
            }
            fn_1_580(lbl_1_bss_528, 0, lbl_1_bss_57C);

            fn_1_12EA8();
            if ((lbl_1_bss_57C >= 300 * REFRESH_RATE) || (lbl_1_bss_3FC >= 0)) {
                var_r28->work[0] = 0x3EC;
                lbl_1_bss_3F0 = 0.0f;
            }
            break;
        case 0x3EC:
            if (lbl_1_bss_576 < 0) {
                if (lbl_1_bss_574 >= 0) {
                    MGSeqParamSet(lbl_1_bss_574, 2, -1);
                }
                lbl_1_bss_574 = -1;
                lbl_1_bss_3F8 = 0;
                lbl_1_bss_576 = MGSeqCreate(3, 1);
                fn_1_1F58(0x64);
            }
            else {
                var_r17 = 0;
                for (var_r26 = 0; var_r26 < M432_OBJ; var_r26++) {
                    if (((UnkM432DllStruct *)lbl_1_bss_410[var_r26]->data)->unk_198 != 0) {
                        continue; /* v17z30: not racing */
                    }
                    if (((UnkM432DllStruct *)lbl_1_bss_410[var_r26]->data)->unk_180 >= 0x7DA) {
                        var_r17++;
                    }
                }
                if (++lbl_1_bss_3F8 > 0x78) {
                    var_r17 = 4;
                }
                lbl_1_bss_3F0 += 1.0f;
                if ((var_r17 >= 4) && (60.0f <= lbl_1_bss_3F0) && (MGSeqStatGet(lbl_1_bss_576) == 0)) {
                    var_r28->work[0] = 0x3EE;
                    if (m432Bowser) {
                        /* v17z30: no record or present for a Bowser game */
                    }
                    else if ((lbl_1_bss_3FC >= 0) && (lbl_1_bss_57C < PRESENT_RECORD)) {
                        if (GWPlayerCfg[fn_1_51A8(lbl_1_bss_3FC)->unk_188].iscom != 0) {
                            if (GWPlayerCfg[fn_1_51A8(lbl_1_bss_3FC + 1)->unk_188].iscom == 0) {
                                goto block_81;
                            }
                        }
                        else {
                        block_81:
                            GWGameStat.present[0x32] = 1;
                        }
                    }
                    if (!m432Bowser && (lbl_1_bss_3FC >= 0) && (lbl_1_bss_578 > lbl_1_bss_57C)) {
                        if (GWPlayerCfg[fn_1_51A8(lbl_1_bss_3FC)->unk_188].iscom != 0) {
                            if (GWPlayerCfg[fn_1_51A8(lbl_1_bss_3FC + 1)->unk_188].iscom == 0) {
                                goto block_98;
                            }
                        }
                        else {
                        block_98:
                            var_r28->work[0] = 0x3ED;
                            fn_1_798(3);
                        }
                    }
                    lbl_1_bss_576 = -1;
                    lbl_1_bss_3F0 = 0.0f;
                }
            }
            break;
        case 0x3ED:
            if (lbl_1_bss_576 < 0) {
                lbl_1_bss_576 = MGSeqCreate(0xE, lbl_1_bss_578);
            }
            else if (MGSeqStatGet(lbl_1_bss_576) == 0) {
                var_r28->work[0]++;
                lbl_1_bss_3F0 = 0.0f;
                lbl_1_bss_576 = -1;
            }
            break;
        case 0x3EE:
            if (lbl_1_bss_3FC < 0) {
                var_r28->work[0] = 0x3F1;
                lbl_1_bss_3F0 = 0.0f;
            }
            else if (2000.0f < lbl_1_bss_0[lbl_1_bss_3FC >> 1].unk_118.y) {
                var_r28->work[0]++;
                WipeColorSet(0xFF, 0xFF, 0xFF);
                WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
            }
            break;
        case 0x3EF:
            if (WipeStatGet() == 0) {
                var_r28->work[0]++;
                lbl_1_bss_3F0 = 0.0f;
                omDelObjEx(lbl_1_bss_5B4, lbl_1_bss_414);
                Hu3DCameraKill(lbl_1_data_A0[(lbl_1_bss_3FC >> 1) ^ 1]);
                Hu3DCameraPerspectiveSet(lbl_1_data_A0[lbl_1_bss_3FC >> 1], 20.0f, 20.0f, 20000.0f, 1.2f);
                Hu3DCameraViewportSet(lbl_1_data_A0[lbl_1_bss_3FC >> 1], 0.0f, 0.0f, HU_FB_WIDTHF, HU_FB_HEIGHTF, 0.0f, 1.0f);
                Hu3DCameraScissorSet(lbl_1_data_A0[lbl_1_bss_3FC >> 1], 0, 0, HU_FB_WIDTH, HU_FB_HEIGHT);
                var_r29 = &lbl_1_bss_0[lbl_1_bss_3FC >> 1];
                var_r29->unk_118.y = 5000.0f;
                Hu3DModelPosSet(var_r29->unk_04->model[22], var_r29->unk_118.x, var_r29->unk_118.y, var_r29->unk_118.z);
                Hu3DModelPosSet(var_r29->unk_04->model[24], var_r29->unk_118.x, var_r29->unk_118.y, var_r29->unk_118.z);
                Hu3DModelAttrReset(var_r29->unk_04->model[24], HU3D_ATTR_DISPOFF);
                Hu3DModelAttrReset(var_r29->unk_04->model[24], HU3D_MOTATTR_PAUSE);
                var_r29->unk_28.y = 8000.0f;
                var_r29->unk_1C.y = 8000.0f;
                var_r29->unk_1C.z = 5000.0f + var_r29->unk_118.z;
                Hu3DCameraPosSetV(lbl_1_data_A0[lbl_1_bss_3FC >> 1], &var_r29->unk_1C, &lbl_1_data_C8, &var_r29->unk_28);
                var_r29->unk_4C = var_r29->unk_28;
                var_r29->unk_58 = var_r29->unk_28;
                var_r29->unk_34 = var_r29->unk_1C;
                var_r29->unk_40 = var_r29->unk_1C;
                var_r29->unk_58.y = 5200.0f;
                var_r29->unk_40.y = 5200.0f;
                var_r29->unk_40.z = 2000.0f + var_r29->unk_118.z;
                WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 0x3C);
                lbl_1_bss_3F4 = HuAudFXPlay(0x69B);
            }
            break;
        case 0x3F0:
            var_r29 = &lbl_1_bss_0[lbl_1_bss_3FC >> 1];
            lbl_1_bss_3F0 += 1.0f;
            var_f31 = lbl_1_bss_3F0 / (3.0f * REFRESH_RATE);
            var_f30 = sind((90.0f * var_f31)) * sind((90.0f * var_f31));
            var_r29->unk_28.y = var_r29->unk_4C.y + (var_f30 * (var_r29->unk_58.y - var_r29->unk_4C.y));
            var_r29->unk_1C.y = var_r29->unk_34.y + (var_f30 * (var_r29->unk_40.y - var_r29->unk_34.y));
            if ((1.5f * REFRESH_RATE) < lbl_1_bss_3F0) {
                var_f31 = (lbl_1_bss_3F0 - 1.5f * REFRESH_RATE) / (1.5f * REFRESH_RATE);
                var_f30 = sind((90.0f * var_f31)) * sind((90.0f * var_f31));
                var_r29->unk_1C.z = var_r29->unk_34.z + (var_f30 * (var_r29->unk_40.z - var_r29->unk_34.z));
            }
            Hu3DCameraPosSetV(lbl_1_data_A0[lbl_1_bss_3FC >> 1], &var_r29->unk_1C, &lbl_1_data_C8, &var_r29->unk_28);
            if ((3 * REFRESH_RATE) <= lbl_1_bss_3F0) {
                var_r28->work[0]++;
                lbl_1_bss_3F0 = 0.0f;
            }
            break;
        case 0x3F1:
            if (lbl_1_bss_576 < 0) {
                if (m432Bowser) {
                    /* v17z30: the heroes' balloon first, or Bowser wins
                     * (also when time runs out) */
                    if (lbl_1_bss_3FC == 0) {
                        if (!m432CoinsDone) {
                            m432CoinsDone = 1;
                            for (var_r26 = 0; var_r26 < 4; var_r26++) {
                                GWPlayerCoinWinSet(var_r26, 10);
                            }
                        }
                        lbl_1_bss_576 = MGSeqCreate(5, 3, GWPlayerCfg[0].character, GWPlayerCfg[1].character, GWPlayerCfg[2].character,
                            GWPlayerCfg[3].character);
                        HuAudSStreamPlay(1);
                    }
                    else {
                        lbl_1_bss_576 = MGSeqCreate(5, 3, 8, -1, -1, -1);
                        HuAudSStreamPlay(4);
                    }
                }
                else if (lbl_1_bss_3FC < 0) {
                    lbl_1_bss_576 = MGSeqCreate(3, 2);
                    HuAudSStreamPlay(4);
                }
                else {
                    lbl_1_bss_576 = MGSeqCreate(5, 3, fn_1_51A8(lbl_1_bss_3FC)->unk_18C, fn_1_51A8(lbl_1_bss_3FC + 1)->unk_18C, -1, -1);
                    HuAudSStreamPlay(1);
                }
            }
            else {
                lbl_1_bss_3F0 += 1.0f;
                if (0 <= lbl_1_bss_3FC) { }
                if ((210.0f < lbl_1_bss_3F0) && (MGSeqStatGet(lbl_1_bss_576) == 0)) {
                    fn_1_1F58(-1);
                    lbl_1_bss_576 = -1;
                    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 0x3C);
                    var_r28->func = fn_1_1615C;
                }
            }
            break;
        default:
            OSReport("*** main mode error(%d)!!\n", var_r28->work[0]);
            break;
    }
    fn_1_A40();
    if ((lbl_1_bss_3FC >= 0) && (var_r28->work[0] >= 0x3F0)) {
        var_r29 = &lbl_1_bss_0[lbl_1_bss_3FC >> 1];
        var_r29->unk_118.y = 5000.0 + (10.0 * sind((lbl_1_bss_580 * 4)));
        Hu3DModelPosSet(var_r29->unk_04->model[22], var_r29->unk_118.x, var_r29->unk_118.y, var_r29->unk_118.z);
    }
    sp98.x = 0.0f;
    sp98.y = 0.0f;
    sp98.z = 0.0f;
    for (var_r26 = 0; var_r26 < M432_OBJ; var_r26++) {
        sp7C[0] = lbl_1_bss_410[var_r26]->data;
        if (sp7C[0]->unk_198 != 0) {
            continue; /* v17z30: waiting heroes are far away */
        }
        sp98.x += sp7C[0]->unk_00.unk_6C.x;
        sp98.z += sp7C[0]->unk_00.unk_6C.z;
    }
    sp98.x *= 0.25f;
    sp98.z *= 0.25f;
    var_f27 = 0.0f;
    for (var_r26 = 0; var_r26 < M432_OBJ; var_r26++) {
        if (((UnkM432DllStruct *)lbl_1_bss_410[var_r26]->data)->unk_198 != 0) {
            continue;
        }
        var_f26 = VECDistance(&sp98, &((UnkM432DllStruct *)lbl_1_bss_410[var_r26]->data)->unk_00.unk_6C);
        if (var_f27 < var_f26) {
            var_f27 = var_f26;
        }
    }

    fn_1_52B8_inline(&sp80, sp98.x, 0.0f, sp98.z);

    sp98.y = 6.0f * var_f27;
    sp98.z += 1000.0f;
    VECNormalize(&sp98, &sp8C);
    Hu3DShadowPosSet(&sp98, &sp8C, &sp80);
    fn_1_2D8();
}

void fn_1_15320(omObjData *object)
{
    object->work[0] = 0x3E8;
    fn_1_B4C(80.0f, DATA_MAKE_NUM(DATADIR_M432, 0x1E));
    fn_1_9EC();
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 60);
    object->func = fn_1_131A8;
}

void ObjectSetup(void)
{
    Vec sp8;

    s32 var_r30;
    float *var_r29;
    UnkM432DllStruct *var_r28;
    omObjData *var_r27;
    s32 var_r26;
    s32 var_r23;
    s32 var_r22;
    s32 var_r21;
    s32 var_r20;

    OSReport("******* M432 ObjectSetup *********\n");
    lbl_1_bss_5B4 = omInitObjMan(0x258, 0x2000);
    omGameSysInit(lbl_1_bss_5B4);
    nMap = 0;
    nChar = 0;
    lbl_1_bss_580 = 0;
    lbl_1_bss_576 = -1;
    lbl_1_bss_574 = -1;
    lbl_1_bss_3FC = -1;
    lbl_1_bss_3F8 = 0;
    lbl_1_bss_570 = -1;
    lbl_1_bss_3F4 = -1;
    lbl_1_bss_57C = 0;
    lbl_1_bss_578 = GWMGRecordGet(3);
    m432Bowser = BowserModeMGTake(BOWSER_MG_HAZARD) && bowserModeWork.mg_no == 432;
    m432BowserCom = 0;
    m432Idle = 0;
    m432CoinsDone = 0;
    m432BowserMdl = -1;
    m432BowserMotCur = 0;
    m432NoBump = NULL;
    m432Swapped[0] = m432Swapped[1] = 0;
    for (var_r30 = 0; var_r30 < 6; var_r30++) {
        m432ParkInit[var_r30] = 0;
        m432ParkEnd[var_r30] = 0;
    }
    m432FreeChr[0] = M432FreeChar(-1);
    m432FreeChr[1] = M432FreeChar(m432FreeChr[0]);
    if (m432Bowser) {
        BowserModePadLive(1); /* Bowser's controller streams in from the app */
        /* v17z60: no CharMotionInit for the spares any more. It reads the
         * spare's whole move folder into the DVD memory first, and if ARAM
         * is full that folder is never freed (dvd.c:75 again in v17z59).
         * The spares now read each file on its own, see M432 object setup. */
    }
    lbl_1_bss_568 = -1.0f;
    if (lbl_1_bss_578 == 0) {
        lbl_1_bss_578 = 120 * REFRESH_RATE;
    }
    fn_1_414();
    for (var_r30 = 0; var_r30 < 2; var_r30++) {
        lbl_1_bss_0[var_r30].unk_08 = NULL;
        lbl_1_bss_0[var_r30].unk_18 = 0;
        lbl_1_bss_0[var_r30].unk_28.x = -800.0f + (1600.0f * var_r30);
        lbl_1_bss_0[var_r30].unk_28.y = 0.0f;
        lbl_1_bss_0[var_r30].unk_28.z = -300.0f;
        lbl_1_bss_0[var_r30].unk_1E4 = 0.0f;
        lbl_1_bss_0[var_r30].unk_64 = 0.0f;
        lbl_1_bss_0[var_r30].unk_68 = 3900.0f;
        lbl_1_bss_0[var_r30].unk_6C = 3250.0f;
        lbl_1_bss_0[var_r30].unk_1E8 = 0.0f;
        lbl_1_bss_0[var_r30].unk_70 = 0.0f;
        lbl_1_bss_0[var_r30].unk_74 = 0.0f;
        lbl_1_bss_0[var_r30].unk_78 = 0.0f;
        lbl_1_bss_0[var_r30].unk_7C = 0.0f;
        lbl_1_bss_0[var_r30].unk_80 = 0.0f;
        lbl_1_bss_0[var_r30].unk_84 = 0.0f;
        lbl_1_bss_0[var_r30].unk_124 = 0.0f;
        lbl_1_bss_0[var_r30].unk_128 = 0.0f;
        lbl_1_bss_0[var_r30].unk_12C = 0.0f;
        lbl_1_bss_0[var_r30].unk_1B8 = frandmod(5);
        lbl_1_bss_0[var_r30].unk_1BC = frandmod(9);
        lbl_1_bss_0[var_r30].unk_1CC = -1;
        lbl_1_bss_0[var_r30].unk_1D0 = -1;
        lbl_1_bss_0[var_r30].unk_1D4 = 0.0f;
        lbl_1_bss_0[var_r30].unk_1D8 = -1;
        lbl_1_bss_0[var_r30].unk_1DC = 0.0f;
    }
    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 20.0f, 20.0f, 20000.0f, 0.6f);
    fn_1_12EA8();
    for (var_r29 = lbl_1_data_A8, var_r30 = 0; var_r30 < 2; var_r30++, var_r29 += 4) {
        Hu3DCameraViewportSet(lbl_1_data_A0[var_r30], var_r29[0], var_r29[1], var_r29[2], var_r29[3], 0.0f, 1.0f);
        Hu3DCameraScissorSet(lbl_1_data_A0[var_r30], var_r29[0], var_r29[1], var_r29[2], var_r29[3]);
    }
    var_r20 = Hu3DGLightCreateV(&lbl_1_data_D4, &lbl_1_data_E0, &lbl_1_data_EC);
    Hu3DGLightStaticSet(var_r20, 0);
    Hu3DGLightInfinitytSet(var_r20);
    Hu3DShadowCreate(30.0f, 20.0f, 20000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    VECNormalize(&lbl_1_data_F0, &sp8);
    Hu3DShadowPosSet(&lbl_1_data_F0, &sp8, &lbl_1_data_FC);
    fn_1_2C00(fn_1_AA00, 0.0f);
    omMakeGroupEx(lbl_1_bss_5B4, 2, M432_OBJ);
    lbl_1_bss_410 = omGetGroupMemberListEx(lbl_1_bss_5B4, 2);
    for (var_r30 = 0; var_r30 < M432_OBJ; var_r30++) {
        var_r27 = omAddObjEx(lbl_1_bss_5B4, 0x68, 1, 0xB, 2, fn_1_10CCC);
        var_r27->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(UnkM432DllStruct), MEMORY_DEFAULT_NUM);
        var_r27->work[0] = var_r30;
        var_r28 = var_r27->data;
        var_r28->unk_184 = -1;
        var_r28->unk_188 = var_r27->work[0];
        var_r28->unk_198 = 0;
        var_r28->unk_194 = (var_r28->unk_188 < 4) ? GWPlayerCfg[var_r28->unk_188].group : 0;
    }
    if (m432Bowser) {
        M432SlotsSet();
    }
    for (var_r30 = 0; var_r30 < 4 && !m432Bowser; var_r30++) {
        var_r22 = -1;
        var_r21 = 0x28;
        for (var_r26 = 0; var_r26 < 4; var_r26++) {
            var_r28 = lbl_1_bss_410[var_r26]->data;
            if (var_r28->unk_184 < 0) {
                var_r23 = var_r28->unk_188 + (var_r28->unk_194 * 4);
                if (var_r21 > var_r23) {
                    var_r21 = var_r23;
                    var_r22 = var_r26;
                }
            }
        }
        ((UnkM432DllStruct *)lbl_1_bss_410[var_r22]->data)->unk_184 = var_r30;
    }
    for (var_r30 = 0; var_r30 < 2; var_r30++) {
        lbl_1_bss_0[var_r30].unk_04 = omAddObjEx(lbl_1_bss_5B4, 0x64, 0x1A, 0, 0, fn_1_113F4);
        lbl_1_bss_0[var_r30].unk_04->work[0] = var_r30;
        lbl_1_bss_0[var_r30].unk_00 = omAddObjEx(lbl_1_bss_5B4, 0x65, 1, 0, 1, fn_1_12804);
        lbl_1_bss_0[var_r30].unk_00->work[0] = var_r30;
        MapObject[nMap++] = lbl_1_bss_0[var_r30].unk_00;
    }
    fn_1_150();
    lbl_1_bss_408 = HuSprAnimReadFile(DATA_MAKE_NUM(DATADIR_M432, 0x28));
    HuSprAnimLock(lbl_1_bss_408);
    lbl_1_bss_404 = Hu3DParManCreate(lbl_1_bss_408, 0x1F4, &lbl_1_data_1814);
    Hu3DParManAttrSet(lbl_1_bss_404, 1);
    lbl_1_bss_402 = 0;
    fn_1_0();
    omMakeGroupEx(lbl_1_bss_5B4, 3, 0xF0);
    lbl_1_bss_418 = omGetGroupMemberListEx(lbl_1_bss_5B4, 3);
    lbl_1_bss_400 = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_M432, 0x09));
    Hu3DModelAttrSet(lbl_1_bss_400, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(lbl_1_bss_400, HU3D_MOTATTR_LOOP | HU3D_MOTATTR_PAUSE);
    lbl_1_bss_414 = omAddObjEx(lbl_1_bss_5B4, 0x66, 0, 0, -1, fn_1_128C8);
    lbl_1_bss_41C = omAddObjEx(lbl_1_bss_5B4, 0x69, 0x1A, 0, -1, fn_1_15320);
    if (m432Bowser) {
        M432BowserCreate();
    }
    lbl_1_bss_41C->work[0] = 0x3E8;
}

void fn_1_1615C(omObjData *arg0)
{
    s32 var_r31;

    if (lbl_1_bss_3F4 >= 0) {
        lbl_1_bss_3F4 = -1;
        HuAudFXStop(lbl_1_bss_3F4);
    }
    if (WipeStatGet() == 0) {
        if (lbl_1_bss_576 >= 0) {
            MGSeqKill(lbl_1_bss_576);
        }
        if (lbl_1_bss_574 >= 0) {
            MGSeqKill(lbl_1_bss_574);
        }
        MGSeqKillAll();
        HuAudAllStop();
        for (var_r31 = 0; var_r31 < 4; var_r31++) {
            CharModelKill(lbl_1_data_0[GWPlayerCfg[var_r31].character]);
        }
        if (m432Bowser) {
            CharModelKill(lbl_1_data_0[m432FreeChr[0]]);
            CharModelKill(lbl_1_data_0[m432FreeChr[1]]);
            CharDataClose(lbl_1_data_0[m432FreeChr[0]]); /* v17z53: free the spares' ARAM */
            CharDataClose(lbl_1_data_0[m432FreeChr[1]]);
            BowserModePadLive(0);
        }
        omOvlReturnEx(1, 1);
    }
}
