#include "ext_math.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/hu3d.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

#include "REL/mpexDll.h"

#ifdef TARGET_PC
// arm64 passes variadic arguments on the stack but the handlers read them from registers
typedef void (*MpexDllUnkFunc2)(omObjData *, void *);
#else
typedef void (*MpexDllUnkFunc2)(omObjData *, ...);
#endif

typedef struct MpexDllUnkStruct4 {
    /* 0x00 */ omObjData *unk_00;
    /* 0x04 */ MpexDllUnkFunc2 unk_04;
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ s32 unk_14;
    /* 0x18 */ char pad_18[0x10]; /* maybe part of unk_14[5]? */
    /* 0x28 */ s32 unk_28;
    /* 0x2C */ s32 unk_2C;
    /* 0x30 */ s32 unk_30;
    /* 0x34 */ s32 unk_34;
    /* 0x38 */ char pad_38[0x10]; /* maybe part of unk_34[5]? */
    /* 0x48 */ s32 unk_48;
    /* 0x4C */ s32 unk_4C;
    /* 0x50 */ s32 unk_50;
    /* 0x54 */ s32 unk_54;
    /* 0x58 */ s32 unk_58;
    /* 0x5C */ s32 unk_5C;
} MpexDllUnkStruct4; /* size = 0x60 */

void fn_1_1490C(void);
void fn_1_14B28(void);
void fn_1_14E54(void);
void fn_1_14EF0(void);
void fn_1_151C8(void);
void fn_1_154A4(void);
void fn_1_15774(void);
void fn_1_157C4(void);
void fn_1_15D48(void);
void fn_1_16320(void);
void fn_1_16600(s32 arg0);
void fn_1_16874(s32);
void fn_1_168F0(s32 arg0, s32 arg1);
void fn_1_16D3C(s32 arg0);
void fn_1_17170(s32);
void fn_1_17374(void);
void fn_1_17B04(omObjData *arg0, MpexDllUnkStruct4 *arg1);
void fn_1_18610(MpexDllUnkStruct4 *arg0);
void fn_1_18D30(MpexDllUnkStruct4 *arg0);
void fn_1_18DCC(omObjData *arg0, MpexDllUnkStruct4 *arg1);
s32 fn_1_19A98(MpexDllUnkStruct4 *arg0);
void fn_1_1A3BC(void);
void fn_1_1A5A4(s32 arg0);
void fn_1_1AEFC(s32);
void fn_1_1AF78(s32 arg0);
void fn_1_1B0DC(s32);
void fn_1_1B294(void);
void fn_1_1B338(void);
s32 fn_1_1B42C(s32 arg0);
s32 fn_1_1B4AC(s32 arg0);
float fn_1_1B52C(float, float, float, float); // seems implicit in main.c
float fn_1_1B554(float, float, float); // seems implicit in main.c
float fn_1_1B574(float, float, float, float); // seems implicit in main.c
float fn_1_1B64C(float, float, float, float); // seems implcit in main.c
void fn_1_1B834(void);
void fn_1_1B9F4(void);
void fn_1_1BA78(u32 arg0, s32 arg1, s32 arg2);
void fn_1_1BB4C(u32 arg0, s32 arg1);
void fn_1_1BF1C(u32 arg0);
void fn_1_1C120(void);
void fn_1_1C174(void);
void fn_1_1C478(void);
void fn_1_1C77C(void);
void fn_1_1CABC(s32 arg0);

static void ExSelSubTick(void);
static s32 ExSelSubHolds(void);
static void ExSelSubReset(void);
static void ExSelUnpick(MpexDllUnkStruct4 *who);
static s32 ExSelHumanCount(void);
static void ExSelCommitCfg(s32 arg0);
static void ExSelResumeCfg(void);
ANIMDATA *ExSelPlayerFaceGet(s32 player);

u8 lbl_1_bss_6AC;
s32 lbl_1_bss_63C[0x1C];
MpexDllUnkStruct4 lbl_1_bss_5DC;
MpexDllUnkStruct4 lbl_1_bss_45C[4];
s32 lbl_1_bss_448[5];
s32 lbl_1_bss_444;
Process *lbl_1_bss_440;

void fn_1_1264C(Process *arg0)
{
    s32 var_r31;

    lbl_1_bss_440 = arg0;
    fn_1_1490C();
    fn_1_16320();
    fn_1_1A3BC();
    HuPrcChildCreate(fn_1_1B294, 0x3E8, 0x2000, 0, lbl_1_bss_440);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        HuPrcChildCreate(fn_1_1B338, 0x3E8, 0x2000, 0, lbl_1_bss_440);
    }
}

s32 fn_1_126EC(s32 arg0)
{
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;

    var_r29 = -1;
    fn_1_14EF0();
    fn_1_1B834();
    fn_1_1BA78(0x1A0005, -1, -1);
    fn_1_1B7D0(1);
    fn_1_1BF1C(0x330091);
    lbl_1_bss_5DC.unk_04 = (MpexDllUnkFunc2)fn_1_157C4;
    var_r29 = -1;
    while (TRUE) {
        fn_1_1B7D0(1);
        var_r30 = 0;
        for (var_r31 = 0; var_r31 < 4; var_r31++) {
            if (lbl_1_bss_45C[var_r31].unk_14 == 0) {
                var_r30++;
            }
        }
        if (var_r29 != var_r30) {
            var_r29 = var_r30;
            fn_1_1BA78(var_r30 + 0x1A001B, -1, 1);
        }
        if (lbl_1_bss_5DC.unk_28 != 0) {
            continue;
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            HuAudFXPlay(2);
            var_r28 = 1;
            break;
        }
        else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
            HuAudFXPlay(3);
            var_r28 = 0;
            break;
        }
    }
    fn_1_15774();
    lbl_1_bss_5DC.unk_04 = NULL;
    fn_1_1C120();
    if (var_r28 == 1) {
        var_r27 = 0;
        var_r26 = 0;
        for (var_r31 = 0; var_r31 < 4; var_r31++) {
            if (lbl_1_bss_45C[var_r31].unk_50 == 0) {
                var_r27++;
            }
        }
        for (var_r31 = 0; var_r31 < 4; var_r31++) {
            if (var_r26 < var_r27) {
                if (HuPadStatGet(var_r31) != -1) {
                    lbl_1_bss_45C[var_r31].unk_50 = 0;
                    var_r26++;
                }
                else {
                    lbl_1_bss_45C[var_r31].unk_50 = 1;
                }
            }
            else {
                lbl_1_bss_45C[var_r31].unk_50 = 1;
            }
        }
    }
    fn_1_1B9F4();
    fn_1_154A4();
    return var_r28;
}

s32 fn_1_12910(s32 arg0, s32 arg1)
{
    s32 sp10;
    s32 spC;

    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r27;

    sp10 = 0;
    spC = 0;
    var_r30 = 0;
    if (arg1 == 1) {
        var_r30 = 1;
        for (var_r31 = 1; var_r31 < 4; var_r31++) {
            lbl_1_bss_45C[var_r31].unk_50 = 1;
        }
    }
    else {
        var_r30 = 4;
    }
    fn_1_17374();
    if (arg0 == 0) {
        fn_1_16D3C(0);
    }
    fn_1_1B834();
    fn_1_1B7D0(1);
    if (arg1 == 1) {
        fn_1_1BA78(0x1E005E, -1, -1);
    }
    else {
        fn_1_1BA78(0x1A0009, -1, -1);
    }
    fn_1_1BF1C(0x330092);
    for (var_r31 = 0; var_r31 < var_r30; var_r31++) {
        if (lbl_1_bss_45C[var_r31].unk_50 == 0) {
            lbl_1_bss_45C[var_r31].unk_04 = (MpexDllUnkFunc2)fn_1_17B04;
        }
    }
    if (ExSelHumanCount() >= 3) {
        HuAudP3JokePreload();
    }
    while (TRUE) {
        fn_1_1B7D0(1);
        ExSelSubTick();
        if ((lbl_1_bss_45C->unk_08 == 0) && ((*HuPadBtnDown & 0x200) != 0) && !ExSelSubHolds()) {
            HuAudFXPlay(3);
            if (lbl_1_bss_5DC.unk_10 == 1) {
                lbl_1_bss_5DC.unk_10 = 0;
                continue;
            }
            var_r27 = 0;
            break;
        }
        else {
            for (var_r31 = 0; var_r31 < var_r30; var_r31++) {
                if (lbl_1_bss_45C[var_r31].unk_50 == 0 && lbl_1_bss_45C[var_r31].unk_08 != 1) {
                    break;
                }
            }
            if (var_r31 == var_r30) {
                var_r27 = 2;
                break;
            }
        }
    }
    for (var_r31 = 0; var_r31 < var_r30; var_r31++) {
        lbl_1_bss_45C[var_r31].unk_04 = NULL;
    }
    fn_1_1C120();
    fn_1_1B9F4();
    if (var_r27 == 0) {
        ExSelSubReset();
        fn_1_17170(0);
        return 0;
    }
    var_r29 = 0;
    for (var_r31 = 0; var_r31 < var_r30; var_r31++) {
        if (lbl_1_bss_45C[var_r31].unk_50 != 0) {
            lbl_1_bss_45C[var_r31].unk_5C = 0;
            var_r29++;
        }
    }
    if ((var_r29 == 0) || ((arg1 == 2) && (var_r29 == 2))) {
        fn_1_17170(0);
        return 2;
    }
    if (arg1 == 2) {
        lbl_1_bss_45C[1].unk_4C = 0;
    }
    return 1;
}

void fn_1_12BEC(s32 arg0)
{
    fn_1_12910(arg0, 4);
}

s32 fn_1_12C18(s32 arg0, s32 arg1)
{
    s32 spC;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r27;
    s32 var_r26;
    s32 var_r25;
    s32 var_r24;

    var_r30 = -1;
    var_r27 = -1;
    var_r26 = -1;
    var_r24 = -1;
    spC = 0;
    if (arg0 != 0) {
        if (arg1 == 2) {
            fn_1_168F0(0, 2);
        }
        else {
            fn_1_168F0(0, 1);
        }
    }
    fn_1_1B834();
    while (TRUE) {
        fn_1_1B7D0(1);
        var_r25 = 0;
        for (var_r31 = 0; var_r31 < arg1; var_r31++) {
            if ((lbl_1_bss_45C[var_r31].unk_50 != 0) && (lbl_1_bss_45C[var_r31].unk_08 == 0)) {
                var_r25++;
            }
        }
        if (var_r26 == -1) {
            fn_1_1BB4C(var_r25 + 0x1A0023, 1);
            fn_1_1BA78(0x1A0028, -1, var_r26);
        }
        else {
            fn_1_1BB4C(var_r25 + 0x1A0023, 1);
            fn_1_1BA78(0x1A0028, -1, var_r26);
        }
        var_r26 = 1;
        fn_1_1BF1C(0x330092);
        for (var_r31 = 0; var_r31 < arg1; var_r31++) {
            if ((lbl_1_bss_45C[var_r31].unk_50 != 0) && (lbl_1_bss_45C[var_r31].unk_08 == 0)) {
                var_r30 = var_r31;
                lbl_1_bss_45C[var_r31].unk_0C = var_r27;
                fn_1_18610(&lbl_1_bss_45C[var_r31]);
                lbl_1_bss_45C[var_r31].unk_04 = (MpexDllUnkFunc2)fn_1_18DCC;
                break;
            }
        }
        while (TRUE) {
            fn_1_1B7D0(1);
            ExSelSubTick();
            if (((HuPadBtnDown[lbl_1_bss_45C->unk_58] & 0x200) != 0) && (lbl_1_bss_45C[var_r30].unk_08 == 0) && (lbl_1_bss_5DC.unk_30 == 0) && !ExSelSubHolds()) {
                HuAudFXPlay(3);
                if (var_r27 == -1) {
                    var_r29 = 0;
                }
                else {
                    var_r29 = 1;
                }
                break;
            }
            else if (lbl_1_bss_45C[var_r30].unk_08 == 1) {
                for (var_r31 = 0; var_r31 < arg1; var_r31++) {
                    if (lbl_1_bss_45C[var_r31].unk_08 == 0) {
                        lbl_1_bss_45C[var_r31].unk_5C = 0;
                    }
                }
                lbl_1_bss_45C[var_r30].unk_04 = NULL;
                fn_1_1BA78(0x1A0022, -1, 1);
                fn_1_1B7D0(1);
                fn_1_1BF1C(0x330093);
                var_r29 = fn_1_19A98(&lbl_1_bss_45C[var_r30]);
                if (var_r29 == 1) {
                    HuAudFXPlay(2);
                    lbl_1_bss_45C[var_r30].unk_10 = 1;
                    var_r29 = 4;
                    var_r27 = var_r30;
                }
                else {
                    HuAudFXPlay(3);
                    lbl_1_bss_45C[var_r30].unk_10 = 0;
                    var_r29 = 4;
                    lbl_1_bss_45C[var_r30].unk_08 = 0;
                    ExSelUnpick(&lbl_1_bss_45C[var_r30]);
                    fn_1_18D30(&lbl_1_bss_45C[var_r30]);
                    fn_1_18610(&lbl_1_bss_45C[var_r30]);
                }
                break;
            }
        }
        for (var_r31 = 0; var_r31 < arg1; var_r31++) {
            lbl_1_bss_45C[var_r31].unk_04 = NULL;
        }
        for (var_r31 = 0; var_r31 < arg1; var_r31++) {
            if (lbl_1_bss_45C[var_r31].unk_08 == 0) {
                break;
            }
        }
        if (var_r31 == arg1) {
            var_r29 = 3;
            break;
        }
        else {
            if (var_r29 == 1) {
                fn_1_18610(&lbl_1_bss_45C[var_r30]);
                fn_1_18D30(&lbl_1_bss_45C[var_r30]);
                ExSelUnpick(&lbl_1_bss_45C[lbl_1_bss_45C[var_r30].unk_0C]);
                fn_1_18610(&lbl_1_bss_45C[lbl_1_bss_45C[var_r30].unk_0C]);
                var_r27 = lbl_1_bss_45C[lbl_1_bss_45C[var_r30].unk_0C].unk_0C;
                lbl_1_bss_45C[lbl_1_bss_45C[var_r30].unk_0C].unk_08 = 0;
            }
            else if (var_r29 != 4) {
                if (var_r29 == 0) {
                    fn_1_18D30(&lbl_1_bss_45C[var_r30]);
                }
                break;
            }
        }
        var_r24 = -1;
    }
    fn_1_1C120();
    fn_1_1B9F4();
    if (var_r29 != 0) {
        fn_1_17170(0);
    }
    return var_r29;
}

void fn_1_13130(s32 arg0)
{
    fn_1_12C18(arg0, 4);
}

void fn_1_1315C(void)
{
    fn_1_12910(0, 1);
}

s32 fn_1_13184(void)
{
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;

    var_r26 = -1;
    fn_1_151C8();
    fn_1_1B834();
    fn_1_1BA78(0x1A0005, -1, -1);
    fn_1_1B7D0(1);
    fn_1_1BF1C(0x330091);
    lbl_1_bss_5DC.unk_04 = (MpexDllUnkFunc2)fn_1_15D48;

    while (TRUE) {
        fn_1_1B7D0(1);
        var_r30 = 0;
        for (var_r31 = 0; var_r31 < 2; var_r31++) {
            if (lbl_1_bss_45C[var_r31].unk_14 == 0) {
                var_r30++;
            }
        }
        if (var_r26 != var_r30) {
            var_r26 = var_r30;
            fn_1_1BA78(var_r30 + 0x330093, -1, 1);
        }
        if (lbl_1_bss_5DC.unk_28 != 0) {
            continue;
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            HuAudFXPlay(2);
            var_r28 = 1;
            break;
        }
        else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
            HuAudFXPlay(3);
            var_r28 = 0;
            break;
        }
    }
    fn_1_15774();
    lbl_1_bss_5DC.unk_04 = NULL;
    fn_1_1C120();
    if (var_r28 == 1) {
        var_r29 = 0;
        var_r27 = 0;
        for (var_r31 = 0; var_r31 < 4; var_r31++) {
            if (lbl_1_bss_45C[var_r31].unk_50 == 0) {
                var_r29++;
            }
        }
        if (var_r29 >= 2) {
            var_r29 = 2;
        }
        for (var_r31 = 0; var_r31 < 4; var_r31++) {
            if (var_r27 < var_r29) {
                if (HuPadStatGet(var_r31) != -1) {
                    lbl_1_bss_45C[var_r31].unk_50 = 0;
                    lbl_1_bss_45C[var_r31].unk_4C = 0;
                    var_r27++;
                }
                else {
                    lbl_1_bss_45C[var_r31].unk_50 = 1;
                    lbl_1_bss_45C[var_r31].unk_4C = 1;
                }
            }
            else {
                lbl_1_bss_45C[var_r31].unk_50 = 1;
                lbl_1_bss_45C[var_r31].unk_4C = 1;
            }
        }
    }
    fn_1_1B9F4();
    fn_1_154A4();
    return var_r28;
}

void fn_1_133F8(s32 arg0)
{
    fn_1_12910(arg0, 2);
}

void fn_1_13424(s32 arg0)
{
    fn_1_12C18(arg0, 2);
}

void fn_1_13450(void)
{
    fn_1_126EC(0);
}

s32 fn_1_13474(s32 arg0)
{
    s32 spC[2];
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;

    spC[1] = 0;
    spC[0] = 0;
    var_r30 = 4;
    var_r28 = 4;
    if (var_r28 == 1) {
        var_r30 = 1;
        for (var_r31 = 1; var_r31 < 4; var_r31++) {
            lbl_1_bss_45C[var_r31].unk_50 = 1;
        }
    }
    else {
        var_r30 = 4;
    }
    fn_1_17374();
    if (arg0 == 0) {
        fn_1_16D3C(3);
    }
    fn_1_1B834();
    fn_1_1B7D0(1);
    fn_1_1BA78(0x1A0009, -1, -1);
    fn_1_1BF1C(0x330092);
    for (var_r31 = 0; var_r31 < var_r30; var_r31++) {
        if (lbl_1_bss_45C[var_r31].unk_50 == 0) {
            lbl_1_bss_45C[var_r31].unk_04 = (MpexDllUnkFunc2)fn_1_17B04;
        }
    }
    if (ExSelHumanCount() >= 3) {
        HuAudP3JokePreload();
    }
    while (TRUE) {
        fn_1_1B7D0(1);
        if ((lbl_1_bss_45C->unk_08 == 0) && (HuPadBtnDown[0] & PAD_BUTTON_B)) {
            HuAudFXPlay(3);
            if (lbl_1_bss_5DC.unk_10 == 1) {
                lbl_1_bss_5DC.unk_10 = 0;
                continue;
            }
            var_r27 = 0;
            break;
        }
        else {
            for (var_r31 = 0; var_r31 < var_r30; var_r31++) {
                if (lbl_1_bss_45C[var_r31].unk_50 == 0 && lbl_1_bss_45C[var_r31].unk_08 != 1) {
                    break;
                }
            }
            if (var_r31 == var_r30) {
                var_r27 = 2;
                break;
            }
        }
    }
    for (var_r31 = 0; var_r31 < var_r30; var_r31++) {
        lbl_1_bss_45C[var_r31].unk_04 = NULL;
    }
    fn_1_1C120();
    fn_1_1B9F4();
    if (var_r27 == 0) {
        ExSelSubReset();
        fn_1_17170(0);
        return 0;
    }
    var_r29 = 0;
    for (var_r31 = 0; var_r31 < var_r30; var_r31++) {
        if (lbl_1_bss_45C[var_r31].unk_50 != 0) {
            lbl_1_bss_45C[var_r31].unk_5C = 1;
            var_r29++;
        }
    }
    if ((var_r29 == 0) || ((var_r28 == 2) && (var_r29 == 2))) {
        fn_1_17170(3);
        return 2;
    }
    if (var_r28 == 2) {
        lbl_1_bss_45C[1].unk_4C = 0;
    }
    return 1;
}

s32 fn_1_13730(s32 arg0)
{
    s32 spC;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;
    s32 var_r25;
    s32 var_r24;

    var_r30 = -1;
    var_r27 = -1;
    var_r26 = -1;
    var_r28 = 4;
    var_r24 = -1;
    spC = 0;
    if (arg0 != 0) {
        fn_1_168F0(3, 3);
    }
    fn_1_1B834();
    while (TRUE) {
        fn_1_1B7D0(1);
        var_r25 = 0;
        for (var_r31 = 0; var_r31 < var_r28; var_r31++) {
            if ((lbl_1_bss_45C[var_r31].unk_50 != 0) && (lbl_1_bss_45C[var_r31].unk_08 == 0)) {
                var_r25++;
            }
        }
        if (var_r26 == -1) {
            fn_1_1BB4C(var_r25 + 0x1A0023, 1);
            fn_1_1BA78(0x1A0028, -1, var_r26);
        }
        else {
            fn_1_1BB4C(var_r25 + 0x1A0023, 1);
            fn_1_1BA78(0x1A0028, -1, var_r26);
        }
        var_r26 = 1;
        fn_1_1BF1C(0x330092);
        for (var_r31 = 0; var_r31 < var_r28; var_r31++) {
            if ((lbl_1_bss_45C[var_r31].unk_50 != 0) && (lbl_1_bss_45C[var_r31].unk_08 == 0)) {
                var_r30 = var_r31;
                lbl_1_bss_45C[var_r31].unk_0C = var_r27;
                fn_1_18610(&lbl_1_bss_45C[var_r31]);
                lbl_1_bss_45C[var_r31].unk_04 = (MpexDllUnkFunc2)fn_1_18DCC;
                break;
            }
        }
        while (TRUE) {
            fn_1_1B7D0(1);
            if (((HuPadBtnDown[lbl_1_bss_45C->unk_58] & PAD_BUTTON_B) != 0) && (lbl_1_bss_45C[var_r30].unk_08 == 0) && (lbl_1_bss_5DC.unk_30 == 0)) {
                HuAudFXPlay(3);
                if (var_r27 == -1) {
                    var_r29 = 0;
                }
                else {
                    var_r29 = 1;
                }
                break;
            }
            else if (lbl_1_bss_45C[var_r30].unk_08 == 1) {
                for (var_r31 = 0; var_r31 < var_r28; var_r31++) {
                    if (lbl_1_bss_45C[var_r31].unk_08 == 0) {
                        lbl_1_bss_45C[var_r31].unk_5C = 1;
                    }
                }
                lbl_1_bss_45C[var_r30].unk_04 = NULL;
                fn_1_1BA78(0x1A0022, -1, 1);
                fn_1_1B7D0(1);
                fn_1_1BF1C(0x330093);
                var_r29 = fn_1_19A98(&lbl_1_bss_45C[var_r30]);
                if (var_r29 == 1) {
                    HuAudFXPlay(2);
                    lbl_1_bss_45C[var_r30].unk_10 = 1;
                    var_r29 = 4;
                    var_r27 = var_r30;
                }
                else {
                    HuAudFXPlay(3);
                    lbl_1_bss_45C[var_r30].unk_10 = 0;
                    var_r29 = 4;
                    lbl_1_bss_45C[var_r30].unk_08 = 0;
                    fn_1_18D30(&lbl_1_bss_45C[var_r30]);
                    fn_1_18610(&lbl_1_bss_45C[var_r30]);
                }
                break;
            }
        }
        for (var_r31 = 0; var_r31 < var_r28; var_r31++) {
            lbl_1_bss_45C[var_r31].unk_04 = NULL;
        }
        for (var_r31 = 0; var_r31 < var_r28; var_r31++) {
            if (lbl_1_bss_45C[var_r31].unk_08 == 0) {
                break;
            }
        }
        if (var_r31 == var_r28) {
            var_r29 = 3;
            break;
        }
        else {
            if (var_r29 == 1) {
                fn_1_18610(&lbl_1_bss_45C[var_r30]);
                fn_1_18D30(&lbl_1_bss_45C[var_r30]);
                fn_1_18610(&lbl_1_bss_45C[lbl_1_bss_45C[var_r30].unk_0C]);
                var_r27 = lbl_1_bss_45C[lbl_1_bss_45C[var_r30].unk_0C].unk_0C;
                lbl_1_bss_45C[lbl_1_bss_45C[var_r30].unk_0C].unk_08 = 0;
            }
            else if (var_r29 != 4) {
                if (var_r29 == 0) {
                    fn_1_18D30(&lbl_1_bss_45C[var_r30]);
                }
                break;
            }
            var_r24 = -1;
        }
    }
    fn_1_1C120();
    fn_1_1B9F4();
    if (var_r29 != 0) {
        fn_1_17170(3);
    }
    return var_r29;
}

void fn_1_13C30(s32 arg0)
{
    s32 var_r31;

    if (lbl_1_bss_444 == 0) {
        ExSelCommitCfg(arg0);
    }
    else {
        CharGuestReset();
        for (var_r31 = 0; var_r31 < 4; var_r31++) {
            GWPlayer[var_r31].team = GWPlayerCfg[var_r31].group = lbl_1_bss_45C[var_r31].unk_4C;
            GWPlayer[var_r31].com = GWPlayerCfg[var_r31].iscom = lbl_1_bss_45C[var_r31].unk_50;
            GWPlayer[var_r31].diff = GWPlayerCfg[var_r31].diff = lbl_1_bss_45C[var_r31].unk_54;
            if (lbl_1_bss_45C[var_r31].unk_5C <= 5) {
                GWPlayer[var_r31].character = GWPlayerCfg[var_r31].character = lbl_1_bss_45C[var_r31].unk_5C - 1;
            }
            else if (lbl_1_bss_45C[var_r31].unk_5C <= 0xB) {
                GWPlayer[var_r31].character = GWPlayerCfg[var_r31].character = lbl_1_bss_45C[var_r31].unk_5C - 3;
            }
            else {
                GWPlayer[var_r31].character = GWPlayerCfg[var_r31].character = fn_1_1B4AC(lbl_1_bss_45C[var_r31].unk_5C - 4);
            }
            GWPlayer[var_r31].port = GWPlayerCfg[var_r31].pad_idx = lbl_1_bss_45C[var_r31].unk_58;
        }
    }
    OSReport("\n\n#################### SET PLAYERDATA ####################\n");
    OSReport("ID) GRP:COM:DIF:CHR:PAD\n");
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        OSReport("%2d) %3d:%3d:%3d:%3d:%3d\n", var_r31, GWPlayerCfg[var_r31].group, GWPlayerCfg[var_r31].iscom, GWPlayerCfg[var_r31].diff,
            GWPlayerCfg[var_r31].character, GWPlayerCfg[var_r31].pad_idx);
    }
    OSReport("########################################################\n");
}

s32 fn_1_140B0(s32 arg0, s32 arg1)
{
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;
    s32 var_r24;
    s32 var_r23;
    s32 var_r22;
    s32 var_r21;
    s32 var_r20;
    s32 var_r19;
    s32 var_r18;

    var_r30 = 0;
    var_r27 = 0;
    var_r26 = 0;
    var_r29 = arg0;
    if (arg0 == 3) {
        lbl_1_bss_444 = 1;
    }
    else {
        lbl_1_bss_444 = 0;
    }
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        lbl_1_bss_45C[var_r31].unk_48 = var_r31;
        lbl_1_bss_45C[var_r31].unk_4C = 0;
        lbl_1_bss_45C[var_r31].unk_50 = 0;
        lbl_1_bss_45C[var_r31].unk_54 = 0;
        if (lbl_1_bss_444 != 0) {
            lbl_1_bss_45C[var_r31].unk_5C = var_r31 + 1;
        }
        else {
            lbl_1_bss_45C[var_r31].unk_5C = var_r31;
        }
        lbl_1_bss_45C[var_r31].unk_58 = var_r31;
    }
    if (arg1 == 1) {
        for (var_r31 = 0; var_r31 < 4; var_r31++) {
            lbl_1_bss_45C[var_r31].unk_48 = var_r31;
            lbl_1_bss_45C[var_r31].unk_4C = GWPlayerCfg[var_r31].group;
            lbl_1_bss_45C[var_r31].unk_50 = GWPlayerCfg[var_r31].iscom;
            lbl_1_bss_45C[var_r31].unk_54 = GWPlayerCfg[var_r31].diff;
            lbl_1_bss_45C[var_r31].unk_5C = GWPlayerCfg[var_r31].character;
            lbl_1_bss_45C[var_r31].unk_58 = GWPlayerCfg[var_r31].pad_idx;
            lbl_1_bss_45C[var_r31].unk_08 = lbl_1_bss_45C[var_r31].unk_0C = lbl_1_bss_45C[var_r31].unk_10 = lbl_1_bss_45C[var_r31].unk_14 = 0;
            lbl_1_bss_45C[var_r31].unk_28 = lbl_1_bss_45C[var_r31].unk_2C = lbl_1_bss_45C[var_r31].unk_30 = lbl_1_bss_45C[var_r31].unk_34 = 0;

            switch (arg0) {
                case 0:
                    if (lbl_1_bss_45C[var_r31].unk_50 == 0) {
                        lbl_1_bss_45C[var_r31].unk_08 = 1;
                    }
                    else {
                        var_r27 = 1;
                    }
                    break;
                case 2:
                    if (lbl_1_bss_45C[var_r31].unk_50 == 0) {
                        lbl_1_bss_45C[var_r31].unk_08 = 1;
                        var_r26++;
                    }
                    else {
                        var_r27 = 1;
                    }
                    break;
                case 3:
                    if (lbl_1_bss_45C[var_r31].unk_50 == 0) {
                        lbl_1_bss_45C[var_r31].unk_08 = 1;
                        var_r26++;
                    }
                    else {
                        var_r27 = 1;
                    }
                    if (lbl_1_bss_45C[var_r31].unk_5C <= 3) {
                        lbl_1_bss_45C[var_r31].unk_5C += 1;
                    }
                    else if (lbl_1_bss_45C[var_r31].unk_5C <= 7) {
                        lbl_1_bss_45C[var_r31].unk_5C += 3;
                    }
                    else {
                        lbl_1_bss_45C[var_r31].unk_5C = fn_1_1B42C(lbl_1_bss_45C[var_r31].unk_5C) + 4;
                    }
                    break;
            }
        }
        if (arg0 != 3) {
            ExSelResumeCfg();
        }
        switch (arg0) {
            case 0:
                if (var_r27 == 1) {
                    var_r29 = 0x66;
                    var_r30 = 1;
                }
                else {
                    var_r29 = 0x65;
                    var_r30 = 0;
                }
                break;
            case 1:
                var_r29 = 0xC8;
                break;
            case 2:
                if ((var_r27 == 1) && (var_r26 == 1)) {
                    var_r29 = 0x12E;
                    var_r30 = 1;
                }
                else {
                    var_r29 = 0x12D;
                    var_r30 = 0;
                }
                break;
            case 3:
                if (var_r27 == 1) {
                    var_r29 = 0x192;
                    var_r30 = 1;
                }
                else {
                    var_r29 = 0x191;
                    var_r30 = 0;
                }
                break;
        }
    }
    while (TRUE) {
        fn_1_1B7D0(1);
        if (var_r28 == 0x3E7) {
            break;
        }
        switch (var_r29) {
            case 0x0:
                var_r29 = 0x64;
                break;
            case 0x1:
                var_r29 = 0xC8;
                break;
            case 0x2:
                var_r29 = 0x12C;
                break;
            case 0x3:
                var_r29 = 0x190;
                break;
            case 0x64:
                var_r28 = fn_1_126EC(var_r30);
                if (var_r28 != 0) {
                    var_r29 = 0x65;
                    var_r30 = 0;
                }
                else {
                    var_r29 = 0x385;
                    var_r30 = 1;
                }
                break;
            case 0x65:
                var_r23 = fn_1_12910(var_r30, 4);
                var_r28 = var_r23;
                if (var_r28 == 1) {
                    var_r29 = 0x66;
                    var_r30 = 0;
                }
                else if (var_r28 == 2) {
                    var_r29 = 0x384;
                    var_r30 = 0;
                }
                else {
                    var_r29 = 0x64;
                    var_r30 = 1;
                }
                break;
            case 0x66:
                var_r22 = fn_1_12C18(var_r30, 4);
                var_r28 = var_r22;
                if (var_r28 != 0) {
                    var_r29 = 0x384;
                    var_r30 = 0;
                }
                else {
                    var_r29 = 0x65;
                    var_r30 = 1;
                }
                break;
            case 0xC8:
                var_r21 = fn_1_12910(0, 1);
                var_r28 = var_r21;
                if (var_r28 != 0) {
                    var_r29 = 0x384;
                    var_r30 = 0;
                }
                else {
                    var_r29 = 0x385;
                    var_r30 = 1;
                }
                break;
            case 0x12C:
                var_r28 = fn_1_13184();
                if (var_r28 != 0) {
                    var_r29 = 0x12D;
                    var_r30 = 0;
                }
                else {
                    var_r29 = 0x385;
                    var_r30 = 1;
                }
                break;
            case 0x12D:
                var_r20 = fn_1_12910(var_r30, 2);
                var_r28 = var_r20;
                if (var_r28 == 1) {
                    var_r29 = 0x12E;
                    var_r30 = 0;
                }
                else if (var_r28 == 2) {
                    var_r29 = 0x384;
                    var_r30 = 0;
                }
                else {
                    var_r29 = 0x12C;
                    var_r30 = 1;
                }
                break;
            case 0x12E:
                var_r19 = fn_1_12C18(var_r30, 2);
                var_r28 = var_r19;
                if (var_r28 != 0) {
                    var_r29 = 0x384;
                    var_r30 = 0;
                }
                else {
                    var_r29 = 0x12D;
                    var_r30 = 1;
                }
                break;
            case 0x190:
                var_r18 = fn_1_126EC(0);
                var_r28 = var_r18;
                if (var_r28 != 0) {
                    var_r29 = 0x191;
                    var_r30 = 0;
                }
                else {
                    var_r29 = 0x385;
                    var_r30 = 1;
                }
                break;
            case 0x191:
                var_r28 = fn_1_13474(var_r30);
                if (var_r28 == 1) {
                    var_r29 = 0x192;
                    var_r30 = 0;
                }
                else if (var_r28 == 2) {
                    var_r29 = 0x384;
                    var_r30 = 0;
                }
                else {
                    var_r29 = 0x190;
                    var_r30 = 1;
                }
                break;
            case 0x192:
                var_r28 = fn_1_13730(var_r30);
                if (var_r28 != 0) {
                    var_r29 = 0x384;
                    var_r30 = 0;
                }
                else {
                    var_r29 = 0x191;
                    var_r30 = 1;
                }
                break;
            case 0x384:
                fn_1_13C30(arg0);
                var_r24 = 1;
                var_r28 = 0x3E7;
                break;
            case 0x385:
                var_r24 = 0;
                var_r28 = 0x3E7;
                break;
        }
    }
    return var_r24;
}

void fn_1_148BC(s32 arg0)
{
    fn_1_1AF78(arg0);
}

void fn_1_148E4(s32 arg0)
{
    fn_1_1B0DC(arg0);
}

s32 lbl_1_data_5C4[4][2] = { { -0x69, 0 }, { -0x23, 0 }, { 0x23, 0 }, { 0x69, 0 } };
s32 lbl_1_data_5E4[8][2] = {
    { -0x7B, -0x34 },
    { -0x29, -0x34 },
    { 0x29, -0x34 },
    { 0x7B, -0x34 },
    { -0x7B, 0x34 },
    { -0x29, 0x34 },
    { 0x29, 0x34 },
    { 0x7B, 0x34 },
};
s32 lbl_1_data_624[0xE][2] = {
    { -0x7B, -0x66 },
    { -0x29, -0x66 },
    { 0x29, -0x66 },
    { 0x7B, -0x66 },
    { -0x7B, 0 },
    { -0x29, 0 },
    { 0x29, 0 },
    { 0x7B, 0 },
    { -0xCD, 0x66 },
    { -0x7B, 0x66 },
    { -0x29, 0x66 },
    { 0x29, 0x66 },
    { 0x7B, 0x66 },
    { 0xCD, 0x66 },
};
s32 lbl_1_data_694[0x12][2] = {
    { 0, 0 },
    { -0x7B, -0x66 },
    { -0x29, -0x66 },
    { 0x29, -0x66 },
    { 0x7B, -0x66 },
    { 0, 0 },
    { 0, 0 },
    { -0x7B, 0 },
    { -0x29, 0 },
    { 0x29, 0 },
    { 0x7B, 0 },
    { 0, 0 },
    { -0xCD, 0x66 },
    { -0x7B, 0x66 },
    { -0x29, 0x66 },
    { 0x29, 0x66 },
    { 0x7B, 0x66 },
    { 0xCD, 0x66 },
};
s32 lbl_1_data_724[4][2] = { { -0x45, -8 }, { -0x17, -8 }, { 0x17, -8 }, { 0x45, -8 } };
s32 lbl_1_data_744[2] = { 0x00, 0xFFFFFFF8 };
s32 lbl_1_data_74C[2][2] = { { -0x17, -8 }, { 0x17, -8 } };
s32 lbl_1_data_75C[4][2] = { { -0x59, -8 }, { -0x2B, -8 }, { 0x2B, -8 }, { 0x59, -8 } };
s32 lbl_1_data_77C = -1;
s32 lbl_1_data_780[2] = {-1, 0};

void fn_1_1490C(void)
{
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    ANIMDATA *var_r28;

    var_r30 = HuSprGrpCreate(0xB);
    *lbl_1_bss_63C = var_r30;
    var_r29 = HuSprCreate(HuSprAnimReadFile(0x640046), 0xBB8, 0);
    HuSprGrpMemberSet(var_r30, 0, var_r29);
    HuSprPosSet(var_r30, 0, 0.0f, 0.0f);
    var_r28 = HuSprAnimReadFile(0x640047);
    for (var_r31 = 0; var_r31 < 2; var_r31++) {
        var_r29 = HuSprCreate(var_r28, 0x3E8, 0);
        HuSprGrpMemberSet(var_r30, var_r31 + 1, var_r29);
        HuSprBankSet(var_r30, var_r31 + 1, var_r31);
    }
    var_r28 = HuSprAnimReadFile(0x640048);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        var_r29 = HuSprCreate(var_r28, 0x76C, 0);
        HuSprGrpMemberSet(var_r30, var_r31 + 3, var_r29);
        HuSprPosSet(var_r30, var_r31 + 3, lbl_1_data_5C4[var_r31 % 4][0], lbl_1_data_5C4[0][1]);
        HuSprBankSet(var_r30, var_r31 + 3, 0);
    }
    fn_1_14B28();
    fn_1_14E54();
}

void fn_1_14B28(void)
{
    s32 var_r31;
    s32 var_r30;

    var_r30 = *lbl_1_bss_63C;
    for (var_r31 = 0; var_r31 < 0xB; var_r31++) {
        HuSprAttrSet(var_r30, var_r31, 4);
    }
    HuSprAttrReset(var_r30, 0, 4);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        HuSprAttrReset(var_r30, var_r31 + 3, 4);
        HuSprPosSet(var_r30, var_r31 + 3, lbl_1_data_5C4[var_r31 % 4][0], lbl_1_data_5C4[0][1]);
        HuSprBankSet(var_r30, var_r31 + 3, 0);
    }
    HuSprGrpPosSet(var_r30, 288.0f, -390.0f);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        lbl_1_bss_45C[var_r31].unk_14 = lbl_1_bss_45C[var_r31].unk_50 = 0;
    }
}

void fn_1_14CBC(void)
{
    s32 var_r31;
    s32 var_r30;

    var_r30 = *lbl_1_bss_63C;
    for (var_r31 = 0; var_r31 < 0xB; var_r31++) {
        HuSprAttrSet(var_r30, var_r31, 4);
    }
    HuSprAttrReset(var_r30, 0, 4);
    for (var_r31 = 0; var_r31 < 2; var_r31++) {
        HuSprAttrReset(var_r30, var_r31 + 3, 4);
        HuSprPosSet(var_r30, var_r31 + 3, lbl_1_data_5C4[var_r31 % 4 + 1][0], lbl_1_data_5C4[0][1]);
        HuSprBankSet(var_r30, var_r31 + 3, 0);
    }
    HuSprGrpPosSet(var_r30, 288.0f, -390.0f);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        lbl_1_bss_45C[var_r31].unk_14 = lbl_1_bss_45C[var_r31].unk_50 = 0;
    }
}

void fn_1_14E54(void)
{
    s32 var_r31;
    s32 var_r30;

    var_r30 = *lbl_1_bss_63C;
    for (var_r31 = 0; var_r31 < 0xB; var_r31++) {
        HuSprAttrSet(var_r30, var_r31, 4);
    }
    HuSprGrpPosSet(var_r30, 288.0f, 110.0f);
    HuSprGrpScaleSet(var_r30, 1.0f, 1.0f);
}

void fn_1_14EF0(void)
{
    float var_f31;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    var_r28 = *lbl_1_bss_63C;
    var_r29 = *lbl_1_bss_63C;
    for (var_r31 = 0; var_r31 < 0xB; var_r31++) {
        HuSprAttrSet(var_r29, var_r31, 4);
    }
    HuSprAttrReset(var_r29, 0, 4);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        HuSprAttrReset(var_r29, var_r31 + 3, 4);
        HuSprPosSet(var_r29, var_r31 + 3, lbl_1_data_5C4[var_r31 % 4][0], lbl_1_data_5C4[0][1]);
        HuSprBankSet(var_r29, var_r31 + 3, 0);
    }
    HuSprGrpPosSet(var_r29, 288.0f, -390.0f);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        lbl_1_bss_45C[var_r31].unk_14 = lbl_1_bss_45C[var_r31].unk_50 = 0;
    }
    for (var_r30 = 0; var_r30 <= 0x3C; var_r30++) {
        fn_1_1B7D0(1);
        if (var_r30 <= 0x32) {
            var_f31 = fn_1_1B64C(-500.0f, 10.0f, var_r30, 50.0f);
        }
        else {
            var_f31 = fn_1_1B574(10.0f, 0.0f, var_r30 - 0x32, 10.0f);
        }
        HuSprGrpPosSet(var_r28, 288.0f, 110.0f + var_f31);
    }
    HuSprGrpPosSet(var_r28, 288.0f, 110.0f);
    fn_1_1B7D0(0xA);
}

void fn_1_151C8(void)
{
    float var_f31;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    var_r28 = *lbl_1_bss_63C;
    var_r29 = *lbl_1_bss_63C;
    for (var_r31 = 0; var_r31 < 0xB; var_r31++) {
        HuSprAttrSet(var_r29, var_r31, 4);
    }
    HuSprAttrReset(var_r29, 0, 4);
    for (var_r31 = 0; var_r31 < 2; var_r31++) {
        HuSprAttrReset(var_r29, var_r31 + 3, 4);
        HuSprPosSet(var_r29, var_r31 + 3, lbl_1_data_5C4[var_r31 % 4 + 1][0], lbl_1_data_5C4[0][1]);
        HuSprBankSet(var_r29, var_r31 + 3, 0);
    }
    HuSprGrpPosSet(var_r29, 288.0f, -390.0f);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        lbl_1_bss_45C[var_r31].unk_14 = lbl_1_bss_45C[var_r31].unk_50 = 0;
    }
    for (var_r30 = 0; var_r30 <= 0x3C; var_r30++) {
        fn_1_1B7D0(1);
        if (var_r30 <= 0x32) {
            var_f31 = fn_1_1B64C(-500.0f, 10.0f, var_r30, 50.0f);
        }
        else {
            var_f31 = fn_1_1B574(10.0f, 0.0f, var_r30 - 0x32, 10.0f);
        }
        HuSprGrpPosSet(var_r28, 288.0f, 110.0f + var_f31);
    }
    HuSprGrpPosSet(var_r28, 288.0f, 110.0f);
    fn_1_1B7D0(0xA);
}

void fn_1_154A4(void)
{
    float var_f31;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28 = *lbl_1_bss_63C;

    fn_1_1B7D0(0xA);
    for (var_r31 = 0; var_r31 <= 0x3C; var_r31++) {
        fn_1_1B7D0(1);
        if (var_r31 <= 0xA) {
            var_f31 = fn_1_1B64C(0.0f, 10.0f, var_r31, 10.0f);
        }
        else {
            var_f31 = fn_1_1B574(10.0f, -500.0f, var_r31 - 0xA, 50.0f);
        }
        HuSprGrpPosSet(var_r28, 288.0f, 110.0f + var_f31);
    }
    HuSprGrpPosSet(var_r28, 288.0f, -390.0f);
    var_r29 = *lbl_1_bss_63C;
    for (var_r30 = 0; var_r30 < 0xB; var_r30++) {
        HuSprAttrSet(var_r29, var_r30, 4);
    }
    HuSprGrpPosSet(var_r29, 288.0f, 110.0f);
    HuSprGrpScaleSet(var_r29, 1.0f, 1.0f);
}

void fn_1_15684(s32 arg0)
{
    s32 var_r31;

    var_r31 = *lbl_1_bss_63C;
    HuSprAttrReset(var_r31, 1, 4);
    HuSprAttrReset(var_r31, 2, 4);
    HuSprPosSet(var_r31, 1, -155.0f, 0.0f);
    HuSprPosSet(var_r31, 2, 155.0f, 0.0f);
    if (arg0 == 2) {
        HuSprPosSet(var_r31, 1, -80.0f, 0.0f);
        HuSprPosSet(var_r31, 2, 80.0f, 0.0f);
    }
}

void fn_1_15774(void)
{
    s32 var_r31;

    var_r31 = *lbl_1_bss_63C;
    HuSprAttrSet(var_r31, 1, 4);
    HuSprAttrSet(var_r31, 2, 4);
}

void fn_1_157C4(void)
{
    float var_f31;
    float var_f30;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;
    s32 var_r25;
    s32 var_r24;
    s32 var_r23;

    var_r27 = lbl_1_bss_63C[0];
    var_r29 = var_r28 = var_r26 = var_r24 = 0;
    lbl_1_bss_5DC.unk_28 = 0;
    var_r29 = 1;
    for (var_r31 = 1; var_r31 < 4; var_r31++) {
        if (lbl_1_bss_45C[var_r31].unk_50 == 0) {
            var_r29++;
        }
    }
    var_r28 = 1;
    for (var_r31 = 1; var_r31 < 4; var_r31++) {
        if (HuPadStatGet(var_r31) != -1) {
            var_r28++;
        }
    }
    if (var_r28 >= 2) {
        var_r25 = lbl_1_bss_63C[0];
        HuSprAttrReset(var_r25, 1, 4);
        HuSprAttrReset(var_r25, 2, 4);
        HuSprPosSet(var_r25, 1, -155.0f, 0.0f);
        HuSprPosSet(var_r25, 2, 155.0f, 0.0f);
        if (*HuPadStkX >= 5) {
            var_r29++;
            var_r26 = 1;
        }
        else if (*HuPadStkX <= -5) {
            var_r29--;
            var_r26 = -1;
        }
    }
    else {
        var_r23 = lbl_1_bss_63C[0];
        HuSprAttrSet(var_r23, 1, 4);
        HuSprAttrSet(var_r23, 2, 4);
    }
    if (var_r29 < 1) {
        var_r29 = var_r28;
    }
    else if (var_r29 > var_r28) {
        if (var_r26 == 0) {
            var_r29 = var_r28;
            var_r24 = 1;
        }
        else {
            var_r29 = 1;
        }
    }
    if ((var_r26 != 0) || (var_r24 != 0)) {
        lbl_1_bss_5DC.unk_28 = 1;
        HuAudFXPlay(0);
        for (var_r31 = 0; var_r31 <= 0xA; var_r31++) {
            if (var_r31 <= 5) {
                var_f31 = fn_1_1B64C(0.0f, 10.0f, var_r31, 5.0f);
                var_f30 = fn_1_1B64C(1.0f, 0.0f, var_r31, 5.0f);
            }
            else {
                var_f31 = fn_1_1B64C(10.0f, 0.0f, var_r31 - 5, 5.0f);
                var_f30 = fn_1_1B64C(0.0f, 1.0f, var_r31 - 5, 5.0f);
            }
            if (var_r26 == 1) {
                HuSprPosSet(var_r27, 2, 3.0f + (155.0f + var_f31), 0.0f);
            }
            else if (var_r26 == -1) {
                HuSprPosSet(var_r27, 1, (-155.0f - var_f31) - 3.0f, 0.0f);
            }
            for (var_r30 = 0; var_r30 < 4; var_r30++) {
                if ((var_r30 < var_r29) && (lbl_1_bss_45C[var_r30].unk_50 == 1)) {
                    lbl_1_bss_45C[var_r30].unk_14 = 0;
                    HuSprScaleSet(var_r27, var_r30 + 3, var_f30, 1.0f);
                    if (var_r31 == 5) {
                        HuSprBankSet(var_r27, var_r30 + 3, 0);
                    }
                }
                else if ((var_r30 >= var_r29) && (lbl_1_bss_45C[var_r30].unk_50 == 0)) {
                    lbl_1_bss_45C[var_r30].unk_14 = 1;
                    HuSprScaleSet(var_r27, var_r30 + 3, var_f30, 1.0f);
                    if (var_r31 == 5) {
                        HuSprBankSet(var_r27, var_r30 + 3, 1);
                    }
                }
            }
            fn_1_1B7D0(1);
        }
        for (var_r30 = 0; var_r30 < 4; var_r30++) {
            if (var_r30 < var_r29) {
                lbl_1_bss_45C[var_r30].unk_50 = 0;
            }
            else {
                lbl_1_bss_45C[var_r30].unk_50 = 1;
            }
        }
    }
    lbl_1_bss_5DC.unk_28 = 0;
}

void fn_1_15D48(void)
{
    float var_f31;
    float var_f30;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;
    s32 var_r25;
    s32 var_r24;
    s32 var_r23;

    var_r27 = lbl_1_bss_63C[0];
    var_r29 = var_r28 = var_r26 = var_r24 = 0;
    lbl_1_bss_5DC.unk_28 = 0;
    var_r29 = 1;
    for (var_r31 = 1; var_r31 < 2; var_r31++) {
        if (lbl_1_bss_45C[var_r31].unk_50 == 0) {
            var_r29++;
        }
    }
    var_r28 = 1;
    for (var_r31 = 1; var_r31 < 4; var_r31++) {
        if (HuPadStatGet(var_r31) != -1) {
            var_r28++;
        }
    }
    if (var_r28 > 2) {
        var_r28 = 2;
    }
    if (var_r28 >= 2) {
        var_r25 = lbl_1_bss_63C[0];
        HuSprAttrReset(var_r25, 1, 4);
        HuSprAttrReset(var_r25, 2, 4);
        HuSprPosSet(var_r25, 1, -155.0f, 0.0f);
        HuSprPosSet(var_r25, 2, 155.0f, 0.0f);
        HuSprPosSet(var_r25, 1, -80.0f, 0.0f);
        HuSprPosSet(var_r25, 2, 80.0f, 0.0f);
        if (*HuPadStkX >= 5) {
            var_r29++;
            var_r26 = 1;
        }
        else if (*HuPadStkX <= -5) {
            var_r29--;
            var_r26 = -1;
        }
    }
    else {
        var_r23 = lbl_1_bss_63C[0];
        HuSprAttrSet(var_r23, 1, 4);
        HuSprAttrSet(var_r23, 2, 4);
    }
    if (var_r29 < 1) {
        var_r29 = var_r28;
    }
    else if (var_r29 > var_r28) {
        if (var_r26 == 0) {
            var_r29 = var_r28;
            var_r24 = 1;
        }
        else {
            var_r29 = 1;
        }
    }
    if ((var_r26 != 0) || (var_r24 != 0)) {
        lbl_1_bss_5DC.unk_28 = 1;
        HuAudFXPlay(0);
        for (var_r31 = 0; var_r31 <= 0xA; var_r31++) {
            if (var_r31 <= 5) {
                var_f31 = fn_1_1B64C(0.0f, 10.0f, var_r31, 5.0f);
                var_f30 = fn_1_1B64C(1.0f, 0.0f, var_r31, 5.0f);
            }
            else {
                var_f31 = fn_1_1B64C(10.0f, 0.0f, var_r31 - 5, 5.0f);
                var_f30 = fn_1_1B64C(0.0f, 1.0f, var_r31 - 5, 5.0f);
            }
            if (var_r26 == 1) {
                HuSprPosSet(var_r27, 2, 3.0f + (77.0f + var_f31), 0.0f);
            }
            else if (var_r26 == -1) {
                HuSprPosSet(var_r27, 1, (-77.0f - var_f31) - 3.0f, 0.0f);
            }
            for (var_r30 = 0; var_r30 < 4; var_r30++) {
                if ((var_r30 < var_r29) && (lbl_1_bss_45C[var_r30].unk_50 == 1)) {
                    lbl_1_bss_45C[var_r30].unk_14 = 0;
                    HuSprScaleSet(var_r27, var_r30 + 3, var_f30, 1.0f);
                    if (var_r31 == 5) {
                        HuSprBankSet(var_r27, var_r30 + 3, 0);
                    }
                }
                else if ((var_r30 >= var_r29) && (lbl_1_bss_45C[var_r30].unk_50 == 0)) {
                    lbl_1_bss_45C[var_r30].unk_14 = 1;
                    HuSprScaleSet(var_r27, var_r30 + 3, var_f30, 1.0f);
                    if (var_r31 == 5) {
                        HuSprBankSet(var_r27, var_r30 + 3, 1);
                    }
                }
            }
            fn_1_1B7D0(1);
        }
        for (var_r30 = 0; var_r30 < 4; var_r30++) {
            if (var_r30 < var_r29) {
                lbl_1_bss_45C[var_r30].unk_50 = 0;
            }
            else {
                lbl_1_bss_45C[var_r30].unk_50 = 1;
            }
        }
    }
    lbl_1_bss_5DC.unk_28 = 0;
}

#define EXSEL_COLS 5
#define EXSEL_ROWS 3
#define EXSEL_NUM 15
#define EXSEL_PLAYABLE 8
#define EXSEL_DRYBONES (EXSEL_PLAYABLE + CHAR_GUEST_DRYBONES)
#define EXSEL_KOOPAKID (EXSEL_PLAYABLE + CHAR_GUEST_KOOPAKID)
#define EXSEL_BOWSER (EXSEL_PLAYABLE + CHAR_GUEST_BOWSER)
#define EXSEL_EXTRA_SPR(slot) (0x36 + ((slot) - 8))
#define EXSEL_SPR(slot) (((slot) < 8) ? ((slot) + 2) : EXSEL_EXTRA_SPR(slot))
#define EXSEL_KK_ARROW (0x36 + 7)
#define EXSEL_LN_ARROW (EXSEL_KK_ARROW + 2)
#define EXSEL_N64_ARROW (EXSEL_LN_ARROW + 2)
#define EXSEL_SPR_NUM (EXSEL_N64_ARROW + 8)
#define EXSEL_ARROW_DX 44.0f
#define EXSEL_FLIP_TIME 7
#define EXSEL_SKIN_MAX 2
#define EXSEL_N64_PIC(slot, skin) (((slot) < 8) ? (slot) : (8 + ((slot) - 8) * 2 + ((skin) - 1)))
#define EXSEL_N64_PIC_MAX 22
#define EXSEL_N64_FACE(pic, k) (EXSEL_N64_PIC_MAX + (pic) * 2 + (k))

#define EXSEL_CHARSEL_FILE "data/charsel.bin"
#define EXSEL_LANCELOT_FILE "data/lancelotsel.bin"
#define EXSEL_SHADOW_FILE "data/shadowsel.bin"
#define EXSEL_PANGORO_FILE "data/pangorosel.bin"
#define EXSEL_KK_FILE "data/koopakidsel.bin"
#define EXSEL_N64_FILE "data/n64sel.bin"

static s32 exSelX[EXSEL_COLS] = { -160, -80, 0, 80, 160 };
static s32 exSelY[EXSEL_ROWS] = { -88, -6, 76 };
static s32 exSelGuestF;
static ANIMDATA *exSelGuestFace[CHAR_GUEST_MAX];
static ANIMDATA *exTopOrigFace[8];

static u8 exSelLancelot[4];
static ANIMDATA *exSelLnAnim[2];
static ANIMDATA *exSelShAnim[2];
static ANIMDATA *exSelBwAnim;
static s16 exSelPortGrp = -1;
static u8 exSelLnShown;
static s16 exLnGrp = -1;
static s8 exLnSkin = 1;
static s8 exLnMode[4];
static s8 exLnBHold;

static u8 exSelPangoro[4];
static ANIMDATA *exSelPgAnim[2];
static ANIMDATA *exSelDbAnim;
static u8 exSelPgShown;

static ANIMDATA *exKKAnim[KOOPA_KID_COLOR_MAX][2];
static ANIMDATA *exKKOrig;
static ANIMDATA *exKKN64;
static ANIMDATA *exKKN64Face;
static s16 exKKGrp = -1;
static s8 exKKColor;
static s8 exKKMode[4];
static s8 exKKBHold;

static ANIMDATA *exN64Anim[EXSEL_NUM][EXSEL_SKIN_MAX];
static ANIMDATA *exN64Face[EXSEL_NUM][EXSEL_SKIN_MAX];
static ANIMDATA *exN64Orig[EXSEL_NUM];
static s16 exN64Grp = -1;
static s8 exN64Skin[EXSEL_NUM];
static u8 exN64Mask[EXSEL_NUM];
static s8 exN64Mode[4];
static s8 exN64BHold;

static s32 ExSelCols(void)
{
    return exSelGuestF ? EXSEL_COLS : 4;
}

static s32 ExSelRows(void)
{
    return exSelGuestF ? EXSEL_ROWS : 2;
}

static s32 ExSelMaxSlots(void)
{
    return exSelGuestF ? EXSEL_NUM : 8;
}

static s32 ExSelPosX(s32 slot)
{
    if (slot < 0) {
        slot = 0;
    }
    if (exSelGuestF) {
        if (slot >= EXSEL_NUM) {
            slot = EXSEL_NUM - 1;
        }
        return exSelX[slot % EXSEL_COLS];
    }
    if (slot >= 8) {
        slot = 7;
    }
    return lbl_1_data_5E4[slot % 4][0];
}

static s32 ExSelPosY(s32 slot)
{
    if (slot < 0) {
        slot = 0;
    }
    if (exSelGuestF) {
        if (slot >= EXSEL_NUM) {
            slot = EXSEL_NUM - 1;
        }
        return exSelY[slot / EXSEL_COLS];
    }
    if (slot >= 8) {
        slot = 7;
    }
    return lbl_1_data_5E4[(slot / 4) * 4][1];
}

static s32 ExSelLocked(s32 slot)
{
    if (slot < 0) {
        return TRUE;
    }
    if (slot < EXSEL_PLAYABLE) {
        return FALSE;
    }
    if (slot >= EXSEL_NUM || !exSelGuestF) {
        return TRUE;
    }
    return !CharGuestAvailable(slot - EXSEL_PLAYABLE);
}

static ANIMDATA *ExSelAnimReadSafe(s32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
    ANIMDATA *anim;

    if (data == NULL) {
        OSReport("mpexDll: no room for picture %08x\n", dataNum);
        return NULL;
    }
    anim = HuSprAnimRead(data);
    if (anim != NULL) {
        HuSprAnimLock(anim);
    }
    return anim;
}

static void ExSelAnimSwap(s16 grp, s16 member, ANIMDATA *anim)
{
    HUSPRITE *spr;
    s16 bank;

    if (grp < 0 || anim == NULL || HuSprGrpData[grp].members[member] < 0) {
        return;
    }
    spr = &HuSprData[HuSprGrpData[grp].members[member]];
    if (spr->data == anim) {
        return;
    }
    HuSprAnimLock(anim);
    if (spr->data != NULL && spr->data->useNum > 1) {
        spr->data->useNum--;
    }
    bank = spr->bank;
    if (bank >= anim->bankNum) {
        bank = 0;
    }
    spr->data = anim;
    spr->animNo = 0;
    spr->bank = 0;
    HuSprBankSet(grp, member, bank);
}

static void ExSelVoicePlay(s32 slot)
{
    static const s16 hostClip[7] = { 0x36, 2, 0x4B, 2, 2, 0x3E, 0x3A };

    if (slot < EXSEL_PLAYABLE) {
        HuAudFXPlay(slot + 0x6D);
    }
    else if (slot == EXSEL_DRYBONES && exN64Skin[EXSEL_DRYBONES] != 0) {
        if (HuAudGuestSelVoicePlay(CHAR_GUEST_KOOPA) < 0) {
            HuAudFXPlay(0x47);
        }
    }
    else if (slot - EXSEL_PLAYABLE < 7 && HuAudGuestSelVoicePlay(slot - EXSEL_PLAYABLE) < 0) {
        HuAudFXPlay(hostClip[slot - EXSEL_PLAYABLE]);
    }
}

static void ExSelComDiffShow(MpexDllUnkStruct4 *who)
{
    s32 grp = lbl_1_bss_63C[1];

    who->unk_54 = 0;
    HuSprBankSet(grp, who->unk_48 + 0x2E, who->unk_54);
    HuSprPosSet(grp, who->unk_48 + 0x2E, ExSelPosX(who->unk_5C), ExSelPosY(who->unk_5C) + 0x23);
    HuSprAttrReset(grp, who->unk_48 + 0x2E, 4);
}

static void ExSelN64Show(s32 slot)
{
    s32 skin;

    if (exN64Grp < 0 || slot < 0 || slot >= EXSEL_NUM || exN64Mask[slot] == 0 || exN64Orig[slot] == NULL) {
        return;
    }
    skin = exN64Skin[slot];
    if (skin < 1 || skin > EXSEL_SKIN_MAX || exN64Anim[slot][skin - 1] == NULL) {
        skin = 0;
    }
    ExSelAnimSwap(exN64Grp, EXSEL_SPR(slot), skin ? exN64Anim[slot][skin - 1] : exN64Orig[slot]);
}

static void ExSelKKShow(void)
{
    ANIMDATA *pic = NULL;

    if (exKKGrp < 0 || exKKOrig == NULL) {
        return;
    }
    if (exKKColor >= KOOPA_KID_COLOR_MAX) {
        pic = exKKN64;
    }
    else if (exKKColor > 0 && exKKAnim[exKKColor][0] != NULL) {
        pic = exKKAnim[exKKColor][0];
    }
    ExSelAnimSwap(exKKGrp, EXSEL_SPR(EXSEL_KOOPAKID), (pic != NULL) ? pic : exKKOrig);
}

static void ExSelLancelotShow(s32 flip)
{
    s32 on = exSelLancelot[0] | exSelLancelot[1] | exSelLancelot[2] | exSelLancelot[3];
    ANIMDATA *target;
    s32 t;
    float sc;

    if (exSelPortGrp < 0 || exSelLnAnim[0] == NULL) {
        return;
    }
    if (on > 2) {
        on = 1;
    }
    if (on == 2 && exSelShAnim[0] == NULL) {
        on = 1;
    }
    if (on == exSelLnShown) {
        return;
    }
    for (t = 1; flip && t <= EXSEL_FLIP_TIME; t++) {
        sc = cosd(90.0f * t / EXSEL_FLIP_TIME);
        HuSprScaleSet(exSelPortGrp, EXSEL_SPR(EXSEL_BOWSER), sc, 1.0f);
        fn_1_1B7D0(1);
    }
    exSelLnShown = on;
    if (on == 2) {
        target = exSelShAnim[0];
    }
    else if (on == 1) {
        target = exSelLnAnim[0];
    }
    else if (exN64Skin[EXSEL_BOWSER] > 0 && exN64Skin[EXSEL_BOWSER] <= EXSEL_SKIN_MAX && exN64Anim[EXSEL_BOWSER][exN64Skin[EXSEL_BOWSER] - 1] != NULL) {
        target = exN64Anim[EXSEL_BOWSER][exN64Skin[EXSEL_BOWSER] - 1];
    }
    else {
        target = exSelBwAnim;
    }
    ExSelAnimSwap(exSelPortGrp, EXSEL_SPR(EXSEL_BOWSER), target);
    for (t = EXSEL_FLIP_TIME - 1; flip && t >= 0; t--) {
        sc = cosd(90.0f * t / EXSEL_FLIP_TIME);
        HuSprScaleSet(exSelPortGrp, EXSEL_SPR(EXSEL_BOWSER), sc, 1.0f);
        fn_1_1B7D0(1);
    }
    HuSprScaleSet(exSelPortGrp, EXSEL_SPR(EXSEL_BOWSER), 1.0f, 1.0f);
}

static void ExSelPangoroShow(s32 flip)
{
    s32 on = (exSelPangoro[0] | exSelPangoro[1] | exSelPangoro[2] | exSelPangoro[3]) != 0;
    ANIMDATA *target;
    s32 t;
    float sc;

    if (exSelPortGrp < 0 || exSelPgAnim[0] == NULL || exSelDbAnim == NULL) {
        return;
    }
    if (on == exSelPgShown) {
        return;
    }
    for (t = 1; flip && t <= EXSEL_FLIP_TIME; t++) {
        sc = cosd(90.0f * t / EXSEL_FLIP_TIME);
        HuSprScaleSet(exSelPortGrp, EXSEL_SPR(EXSEL_DRYBONES), sc, 1.0f);
        fn_1_1B7D0(1);
    }
    exSelPgShown = on;
    if (on) {
        target = exSelPgAnim[0];
    }
    else if (exN64Skin[EXSEL_DRYBONES] > 0 && exN64Skin[EXSEL_DRYBONES] <= EXSEL_SKIN_MAX && exN64Anim[EXSEL_DRYBONES][exN64Skin[EXSEL_DRYBONES] - 1] != NULL) {
        target = exN64Anim[EXSEL_DRYBONES][exN64Skin[EXSEL_DRYBONES] - 1];
    }
    else {
        target = exSelDbAnim;
    }
    ExSelAnimSwap(exSelPortGrp, EXSEL_SPR(EXSEL_DRYBONES), target);
    for (t = EXSEL_FLIP_TIME - 1; flip && t >= 0; t--) {
        sc = cosd(90.0f * t / EXSEL_FLIP_TIME);
        HuSprScaleSet(exSelPortGrp, EXSEL_SPR(EXSEL_DRYBONES), sc, 1.0f);
        fn_1_1B7D0(1);
    }
    HuSprScaleSet(exSelPortGrp, EXSEL_SPR(EXSEL_DRYBONES), 1.0f, 1.0f);
}

static void ExSelKKArrows(s32 on)
{
    s32 i;

    if (exKKGrp < 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (HuSprGrpData[exKKGrp].members[EXSEL_KK_ARROW + i] < 0) {
            continue;
        }
        if (on) {
            HuSprAttrReset(exKKGrp, EXSEL_KK_ARROW + i, 4);
        }
        else {
            HuSprAttrSet(exKKGrp, EXSEL_KK_ARROW + i, 4);
        }
    }
}

static void ExSelLnArrows(s32 on)
{
    s32 i;

    if (exLnGrp < 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (HuSprGrpData[exLnGrp].members[EXSEL_LN_ARROW + i] < 0) {
            continue;
        }
        if (on) {
            HuSprAttrReset(exLnGrp, EXSEL_LN_ARROW + i, 4);
        }
        else {
            HuSprAttrSet(exLnGrp, EXSEL_LN_ARROW + i, 4);
        }
    }
}

static void ExSelN64Arrows(s32 p, s32 slot, s32 on)
{
    s32 i;
    s32 member;

    if (exN64Grp < 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        member = EXSEL_N64_ARROW + p * 2 + i;
        if (HuSprGrpData[exN64Grp].members[member] < 0) {
            continue;
        }
        if (on) {
            HuSprPosSet(exN64Grp, member, ExSelPosX(slot) + (i ? EXSEL_ARROW_DX : -EXSEL_ARROW_DX), ExSelPosY(slot));
            HuSprAttrReset(exN64Grp, member, 4);
        }
        else {
            HuSprAttrSet(exN64Grp, member, 4);
        }
    }
}

static void ExSelSubReset(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        exKKMode[i] = 0;
        exLnMode[i] = 0;
        exN64Mode[i] = 0;
        ExSelN64Arrows(i, 0, FALSE);
    }
    exKKBHold = 0;
    exLnBHold = 0;
    exN64BHold = 0;
    ExSelKKArrows(FALSE);
    ExSelLnArrows(FALSE);
}

static void ExSelSubTick(void)
{
    if (exKKBHold > 0) {
        exKKBHold--;
    }
    if (exLnBHold > 0) {
        exLnBHold--;
    }
    if (exN64BHold > 0) {
        exN64BHold--;
    }
}

static s32 ExSelSubHolds(void)
{
    s32 i;

    if (exKKBHold > 0 || exLnBHold > 0 || exN64BHold > 0) {
        return TRUE;
    }
    for (i = 0; i < 4; i++) {
        if (exKKMode[i] || exLnMode[i] || exN64Mode[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

static void ExSelLancelotLoad(s32 grp)
{
    HUDATASTAT *stat;
    s32 num;

    exSelPortGrp = grp;
    exSelLnShown = 0;
    exSelLnAnim[0] = exSelLnAnim[1] = NULL;
    exSelShAnim[0] = exSelShAnim[1] = NULL;
    exSelBwAnim = NULL;
    if (HuSprGrpData[grp].members[EXSEL_SPR(EXSEL_BOWSER)] < 0) {
        return;
    }
    exSelBwAnim = HuSprData[HuSprGrpData[grp].members[EXSEL_SPR(EXSEL_BOWSER)]].data;
    if (CharGuestAvailable(CHAR_GUEST_LANCELOT) && DVDConvertPathToEntrynum(EXSEL_LANCELOT_FILE) != -1
        && HuDataDirAliasSet(DATADIR_W01, EXSEL_LANCELOT_FILE)) {
        stat = HuDataDirRead(DATADIR_W01);
        num = (stat != NULL && stat->dirP != NULL) ? *(s32 *)stat->dirP : 0;
        if (num >= 2) {
            exSelLnAnim[0] = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, 0));
            exSelLnAnim[1] = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, 1));
            if (exSelLnAnim[1] == NULL) {
                exSelLnAnim[0] = NULL;
            }
        }
        HuDataDirClose(DATADIR_W01);
        HuDataDirAliasSet(DATADIR_W01, NULL);
    }
    if (exSelLnAnim[0] != NULL && CharGuestAvailable(CHAR_GUEST_SHADOW) && DVDConvertPathToEntrynum(EXSEL_SHADOW_FILE) != -1
        && HuDataDirAliasSet(DATADIR_W01, EXSEL_SHADOW_FILE)) {
        stat = HuDataDirRead(DATADIR_W01);
        num = (stat != NULL && stat->dirP != NULL) ? *(s32 *)stat->dirP : 0;
        if (num >= 2) {
            exSelShAnim[0] = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, 0));
            exSelShAnim[1] = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, 1));
            if (exSelShAnim[1] == NULL) {
                exSelShAnim[0] = NULL;
            }
        }
        HuDataDirClose(DATADIR_W01);
        HuDataDirAliasSet(DATADIR_W01, NULL);
    }
}

static void ExSelPangoroLoad(s32 grp)
{
    HUDATASTAT *stat;
    s32 num;

    exSelPgShown = 0;
    exSelPgAnim[0] = exSelPgAnim[1] = NULL;
    exSelDbAnim = NULL;
    if (HuSprGrpData[grp].members[EXSEL_SPR(EXSEL_DRYBONES)] < 0) {
        return;
    }
    exSelDbAnim = HuSprData[HuSprGrpData[grp].members[EXSEL_SPR(EXSEL_DRYBONES)]].data;
    if (CharGuestAvailable(CHAR_GUEST_PANGORO) && DVDConvertPathToEntrynum(EXSEL_PANGORO_FILE) != -1
        && HuDataDirAliasSet(DATADIR_W01, EXSEL_PANGORO_FILE)) {
        stat = HuDataDirRead(DATADIR_W01);
        num = (stat != NULL && stat->dirP != NULL) ? *(s32 *)stat->dirP : 0;
        if (num >= 2) {
            exSelPgAnim[0] = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, 0));
            exSelPgAnim[1] = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, 1));
            if (exSelPgAnim[1] == NULL) {
                exSelPgAnim[0] = NULL;
            }
        }
        HuDataDirClose(DATADIR_W01);
        HuDataDirAliasSet(DATADIR_W01, NULL);
    }
}

static void ExSelKKLoad(s32 grp)
{
    HUDATASTAT *stat;
    ANIMDATA *arrow;
    s32 num;
    s32 spr;
    s32 c;
    s32 k;
    s32 i;

    exKKGrp = -1;
    exKKBHold = 0;
    exKKOrig = NULL;
    exKKN64 = NULL;
    exKKN64Face = NULL;
    for (i = 0; i < 4; i++) {
        exKKMode[i] = 0;
    }
    for (c = 0; c < KOOPA_KID_COLOR_MAX; c++) {
        exKKAnim[c][0] = exKKAnim[c][1] = NULL;
    }
    if (HuSprGrpData[grp].members[EXSEL_SPR(EXSEL_KOOPAKID)] < 0 || !CharGuestAvailable(CHAR_GUEST_KOOPAKID)
        || DVDConvertPathToEntrynum(EXSEL_KK_FILE) == -1 || !HuDataDirAliasSet(DATADIR_W01, EXSEL_KK_FILE)) {
        return;
    }
    exKKOrig = HuSprData[HuSprGrpData[grp].members[EXSEL_SPR(EXSEL_KOOPAKID)]].data;
    stat = HuDataDirRead(DATADIR_W01);
    num = (stat != NULL && stat->dirP != NULL) ? *(s32 *)stat->dirP : 0;
    for (c = 1; c < KOOPA_KID_COLOR_MAX; c++) {
        for (k = 0; k < 2; k++) {
            exKKAnim[c][k] = (c * 3 + k < num) ? ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, c * 3 + k)) : NULL;
        }
    }
    HuDataDirClose(DATADIR_W01);
    HuDataDirAliasSet(DATADIR_W01, NULL);
    if (exKKAnim[1][0] == NULL) {
        return;
    }
    arrow = HuSprAnimReadFile(0x640047);
    for (i = 0; i < 2; i++) {
        spr = HuSprCreate(arrow, 0x300, 0);
        if (spr == HUSPR_NONE) {
            return;
        }
        HuSprGrpMemberSet(grp, EXSEL_KK_ARROW + i, spr);
        HuSprBankSet(grp, EXSEL_KK_ARROW + i, i);
        HuSprScaleSet(grp, EXSEL_KK_ARROW + i, 0.7f, 0.7f);
        HuSprPosSet(grp, EXSEL_KK_ARROW + i, ExSelPosX(EXSEL_KOOPAKID) + (i ? EXSEL_ARROW_DX : -EXSEL_ARROW_DX), ExSelPosY(EXSEL_KOOPAKID));
        HuSprAttrSet(grp, EXSEL_KK_ARROW + i, 4);
    }
    exKKGrp = grp;
    exKKColor = KoopaKidColorPickGet();
    ExSelKKShow();
}

static void ExSelLnLoad(s32 grp)
{
    ANIMDATA *arrow;
    s32 spr;
    s32 i;

    exLnGrp = -1;
    exLnBHold = 0;
    for (i = 0; i < 4; i++) {
        exLnMode[i] = 0;
    }
    if (exSelPortGrp != grp || exSelLnAnim[0] == NULL || exSelShAnim[0] == NULL) {
        return;
    }
    arrow = HuSprAnimReadFile(0x640047);
    for (i = 0; i < 2; i++) {
        spr = HuSprCreate(arrow, 0x300, 0);
        if (spr == HUSPR_NONE) {
            return;
        }
        HuSprGrpMemberSet(grp, EXSEL_LN_ARROW + i, spr);
        HuSprBankSet(grp, EXSEL_LN_ARROW + i, i);
        HuSprScaleSet(grp, EXSEL_LN_ARROW + i, 0.7f, 0.7f);
        HuSprPosSet(grp, EXSEL_LN_ARROW + i, ExSelPosX(EXSEL_BOWSER) + (i ? EXSEL_ARROW_DX : -EXSEL_ARROW_DX), ExSelPosY(EXSEL_BOWSER));
        HuSprAttrSet(grp, EXSEL_LN_ARROW + i, 4);
    }
    exLnGrp = grp;
}

static void ExSelN64Load(s32 grp)
{
    HUDATASTAT *stat;
    ANIMDATA *arrow;
    ANIMDATA *pic;
    s32 num;
    s32 spr;
    s32 any = 0;
    s32 mask;
    s32 skin;
    s32 c;
    s32 i;

    exN64Grp = -1;
    exN64BHold = 0;
    exKKN64 = NULL;
    exKKN64Face = NULL;
    for (i = 0; i < 4; i++) {
        exN64Mode[i] = 0;
    }
    for (c = 0; c < EXSEL_NUM; c++) {
        for (skin = 0; skin < EXSEL_SKIN_MAX; skin++) {
            exN64Anim[c][skin] = NULL;
            exN64Face[c][skin] = NULL;
        }
        exN64Orig[c] = NULL;
        exN64Skin[c] = 0;
        exN64Mask[c] = 0;
    }
    if (DVDConvertPathToEntrynum(EXSEL_N64_FILE) == -1 || !HuDataDirAliasSet(DATADIR_W01, EXSEL_N64_FILE)) {
        return;
    }
    stat = HuDataDirRead(DATADIR_W01);
    num = (stat != NULL && stat->dirP != NULL) ? *(s32 *)stat->dirP : 0;
    for (c = 0; c < EXSEL_NUM; c++) {
        if (c >= EXSEL_PLAYABLE && !exSelGuestF) {
            continue;
        }
        mask = CharSkinN64Available(c);
        if (c < EXSEL_PLAYABLE && mask) {
            mask = 1;
        }
        if (mask == 0 || HuSprGrpData[grp].members[EXSEL_SPR(c)] < 0) {
            continue;
        }
        for (skin = 1; skin <= EXSEL_SKIN_MAX; skin++) {
            if (!(mask & (1 << (skin - 1))) || EXSEL_N64_PIC(c, skin) >= num) {
                continue;
            }
            pic = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, EXSEL_N64_PIC(c, skin)));
            if (pic == NULL) {
                continue;
            }
            if (c == EXSEL_KOOPAKID && exKKGrp >= 0) {
                exKKN64 = pic;
                if (EXSEL_N64_FACE(EXSEL_N64_PIC(c, skin), 0) < num) {
                    exKKN64Face = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, EXSEL_N64_FACE(EXSEL_N64_PIC(c, skin), 0)));
                }
                any++;
                continue;
            }
            if (EXSEL_N64_FACE(EXSEL_N64_PIC(c, skin), 0) < num) {
                exN64Face[c][skin - 1] = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, EXSEL_N64_FACE(EXSEL_N64_PIC(c, skin), 0)));
            }
            exN64Anim[c][skin - 1] = pic;
            exN64Mask[c] |= 1 << (skin - 1);
        }
        if (exN64Mask[c]) {
            exN64Orig[c] = HuSprData[HuSprGrpData[grp].members[EXSEL_SPR(c)]].data;
            any++;
        }
    }
    HuDataDirClose(DATADIR_W01);
    HuDataDirAliasSet(DATADIR_W01, NULL);
    if (exKKN64 != NULL && CharSkinPickGet(EXSEL_KOOPAKID)) {
        exKKColor = KOOPA_KID_COLOR_MAX;
        ExSelKKShow();
    }
    if (any == 0) {
        return;
    }
    exN64Grp = grp;
    arrow = HuSprAnimReadFile(0x640047);
    for (i = 0; i < 8; i++) {
        spr = HuSprCreate(arrow, 0x300, 0);
        if (spr == HUSPR_NONE) {
            break;
        }
        HuSprGrpMemberSet(grp, EXSEL_N64_ARROW + i, spr);
        HuSprBankSet(grp, EXSEL_N64_ARROW + i, i & 1);
        HuSprScaleSet(grp, EXSEL_N64_ARROW + i, 0.7f, 0.7f);
        HuSprAttrSet(grp, EXSEL_N64_ARROW + i, 4);
    }
    for (c = 0; c < EXSEL_NUM; c++) {
        if (exN64Mask[c]) {
            exN64Skin[c] = CharSkinPickGet(c);
            if (exN64Skin[c] < 0 || exN64Skin[c] > EXSEL_SKIN_MAX || (exN64Skin[c] && !(exN64Mask[c] & (1 << (exN64Skin[c] - 1))))) {
                exN64Skin[c] = 0;
            }
            ExSelN64Show(c);
        }
    }
}

static void ExSelGuestCreate(s32 grp)
{
    HUDATASTAT *stat;
    ANIMDATA *port[CHAR_GUEST_MAX];
    ANIMDATA *face[CHAR_GUEST_MAX];
    s32 slot;
    s32 ok = FALSE;
    s32 spr;

    exSelGuestF = 0;
    for (slot = 0; slot < CHAR_GUEST_MAX; slot++) {
        exSelGuestFace[slot] = NULL;
    }
    if (DVDConvertPathToEntrynum(EXSEL_CHARSEL_FILE) != -1 && HuDataDirAliasSet(DATADIR_W01, EXSEL_CHARSEL_FILE)) {
        stat = HuDataDirRead(DATADIR_W01);
        if (stat != NULL && stat->dirP != NULL && *(s32 *)stat->dirP >= 14) {
            ok = TRUE;
            for (slot = 0; slot < CHAR_GUEST_MAX; slot++) {
                port[slot] = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, slot));
                face[slot] = ExSelAnimReadSafe(DATA_MAKE_NUM(DATADIR_W01, slot + 7));
                if (port[slot] == NULL || face[slot] == NULL) {
                    ok = FALSE;
                    break;
                }
            }
        }
        if (ok) {
            for (slot = 0; slot < CHAR_GUEST_MAX; slot++) {
                spr = HuSprCreate(port[slot], 0x76C, 0);
                if (spr == HUSPR_NONE) {
                    ok = FALSE;
                    break;
                }
                HuSprGrpMemberSet(grp, EXSEL_EXTRA_SPR(EXSEL_PLAYABLE + slot), spr);
                exSelGuestFace[slot] = face[slot];
            }
            if (ok) {
                exSelGuestF = 1;
            }
        }
        HuDataDirClose(DATADIR_W01);
        HuDataDirAliasSet(DATADIR_W01, NULL);
    }
    if (exSelGuestF) {
        ExSelLancelotLoad(grp);
        ExSelPangoroLoad(grp);
        ExSelKKLoad(grp);
        ExSelLnLoad(grp);
    }
    ExSelN64Load(grp);
}

static void ExSelGuestShow(s32 grp)
{
    s32 slot;

    if (!exSelGuestF) {
        return;
    }
    for (slot = EXSEL_PLAYABLE; slot < EXSEL_NUM; slot++) {
        HuSprBankSet(grp, EXSEL_SPR(slot), 0);
        HuSprPosSet(grp, EXSEL_SPR(slot), ExSelPosX(slot), ExSelPosY(slot));
        if (!ExSelLocked(slot)) {
            HuSprAttrReset(grp, EXSEL_SPR(slot), 4);
        }
        else {
            HuSprAttrSet(grp, EXSEL_SPR(slot), 4);
        }
    }
    for (slot = 0; slot < EXSEL_NUM; slot++) {
        if (exN64Mask[slot]) {
            ExSelN64Show(slot);
        }
    }
    ExSelKKShow();
    ExSelLancelotShow(FALSE);
    ExSelPangoroShow(FALSE);
}

static void ExSelClearAllPicks(void)
{
    s32 i;

    ExSelSubReset();
    for (i = 0; i < 4; i++) {
        exSelLancelot[i] = 0;
        exSelPangoro[i] = 0;
    }
    ExSelLancelotShow(FALSE);
    ExSelPangoroShow(FALSE);
}

static s32 ExSelHumanCount(void)
{
    s32 i;
    s32 n = 0;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_45C[i].unk_50 == 0) {
            n++;
        }
    }
    return n;
}

static s32 ExSelP3JokeTry(MpexDllUnkStruct4 *who)
{
    if (who != NULL && (who->unk_48 & 3) == 2 && who->unk_50 == 0 && ExSelHumanCount() >= 3) {
        if (HuAudP3JokePlay() >= 0) {
            HuAudFXPlay(2);
            return TRUE;
        }
    }
    return FALSE;
}

static void ExSelPick(MpexDllUnkStruct4 *who, s32 pad)
{
    s32 p = who->unk_48 & 3;
    s32 handle;

    exSelPangoro[p] = 0;
    if (who->unk_5C == EXSEL_DRYBONES && (HuPadBtn[pad] & PAD_TRIGGER_Z) && CharGuestAvailable(CHAR_GUEST_PANGORO)) {
        exSelPangoro[p] = 1;
        exN64Skin[EXSEL_DRYBONES] = 0;
        ExSelPangoroShow(TRUE);
        if (ExSelP3JokeTry(who)) {
            return;
        }
        if (HuAudGuestSelVoicePlay(CHAR_GUEST_PANGORO) < 0) {
            ExSelVoicePlay(who->unk_5C);
        }
        return;
    }
    exSelLancelot[p] = 0;
    if (who->unk_5C == EXSEL_BOWSER && (HuPadBtn[pad] & PAD_TRIGGER_Z) && CharGuestAvailable(CHAR_GUEST_LANCELOT)) {
        exSelLancelot[p] = 1;
        exN64Skin[EXSEL_BOWSER] = 0;
        ExSelLancelotShow(TRUE);
        if (ExSelP3JokeTry(who)) {
            return;
        }
        if (HuAudGuestSelVoicePlay(CHAR_GUEST_LANCELOT) < 0) {
            handle = HuAudFXPlay(0x3C);
            if (handle >= 0) {
                HuAudFXPitchSet(handle, -4096);
            }
        }
        return;
    }
    if (ExSelP3JokeTry(who)) {
        return;
    }
    ExSelVoicePlay(who->unk_5C);
}

static void ExSelUnpick(MpexDllUnkStruct4 *who)
{
    s32 p = who->unk_48 & 3;

    if (exSelPangoro[p]) {
        exSelPangoro[p] = 0;
        ExSelPangoroShow(TRUE);
    }
    if (exSelLancelot[p]) {
        exSelLancelot[p] = 0;
        ExSelLancelotShow(TRUE);
    }
}

static s32 ExSelLnUpdate(MpexDllUnkStruct4 *who, s32 pad, s32 cur1, s32 cur2, s32 com)
{
    s32 p = who->unk_48 & 3;
    s32 grp = lbl_1_bss_63C[1];
    u16 dir;
    s32 handle;

    if (exLnGrp < 0) {
        return FALSE;
    }
    if (!exLnMode[p]) {
        if (who->unk_08 == 0 && who->unk_5C == EXSEL_BOWSER && (HuPadBtnDown[pad] & PAD_BUTTON_A) && (HuPadBtn[pad] & PAD_TRIGGER_Z)
            && CharGuestAvailable(CHAR_GUEST_LANCELOT)) {
            exLnMode[p] = 1;
            exN64Skin[EXSEL_BOWSER] = 0;
            CharSkinPickSet(EXSEL_BOWSER, 0);
            if (exLnSkin != 2) {
                exLnSkin = 1;
            }
            HuAudFXPlay(2);
            ExSelLnArrows(TRUE);
            exSelLancelot[p] = exLnSkin;
            ExSelLancelotShow(TRUE);
            return TRUE;
        }
        return FALSE;
    }
    dir = HuPadDStkRep[pad] | HuPadBtnRep[pad];
    if (dir & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
        exLnSkin = (exLnSkin == 2) ? 1 : 2;
        exSelLancelot[p] = exLnSkin;
        HuAudFXPlay(0);
        ExSelLancelotShow(TRUE);
    }
    else if (HuPadBtnDown[pad] & PAD_BUTTON_A) {
        exLnMode[p] = 0;
        ExSelLnArrows(FALSE);
        exSelLancelot[p] = exLnSkin;
        who->unk_08 = 1;
        HuSprBankSet(grp, EXSEL_SPR(who->unk_5C), 1);
        HuSprBankSet(grp, who->unk_48 + cur1, 1);
        HuSprBankSet(grp, who->unk_48 + cur2, 1);
        if (!ExSelP3JokeTry(who)) {
            if (HuAudGuestSelVoicePlay((exLnSkin == 2) ? CHAR_GUEST_SHADOW : CHAR_GUEST_LANCELOT) < 0) {
                handle = HuAudFXPlay(0x3C);
                if (handle >= 0) {
                    HuAudFXPitchSet(handle, -4096);
                }
            }
        }
        if (com) {
            ExSelComDiffShow(who);
        }
    }
    else if (HuPadBtnDown[pad] & PAD_BUTTON_B) {
        exLnMode[p] = 0;
        exLnBHold = 2;
        ExSelLnArrows(FALSE);
        exSelLancelot[p] = 0;
        HuAudFXPlay(3);
        ExSelLancelotShow(TRUE);
    }
    return TRUE;
}

static s32 ExSelKKUpdate(MpexDllUnkStruct4 *who, s32 pad, s32 cur1, s32 cur2, s32 com)
{
    s32 p = who->unk_48 & 3;
    s32 grp = lbl_1_bss_63C[1];
    u16 dir;
    s32 num;

    if (exKKGrp < 0) {
        return FALSE;
    }
    if (!exKKMode[p]) {
        if (who->unk_08 == 0 && who->unk_5C == EXSEL_KOOPAKID && (HuPadBtnDown[pad] & PAD_BUTTON_A)) {
            exKKMode[p] = 1;
            ExSelKKArrows(TRUE);
            HuAudFXPlay(2);
            return TRUE;
        }
        return FALSE;
    }
    dir = HuPadDStkRep[pad] | HuPadBtnRep[pad];
    if (dir & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
        num = KOOPA_KID_COLOR_MAX + (exKKN64 != NULL ? 1 : 0);
        exKKColor = (exKKColor + ((dir & PAD_BUTTON_RIGHT) ? 1 : num - 1)) % num;
        ExSelKKShow();
        HuAudFXPlay(0);
    }
    else if (HuPadBtnDown[pad] & PAD_BUTTON_A) {
        exKKMode[p] = 0;
        ExSelKKArrows(FALSE);
        KoopaKidColorPickSet((exKKColor >= KOOPA_KID_COLOR_MAX) ? 0 : exKKColor);
        CharSkinPickSet(EXSEL_KOOPAKID, (exKKColor >= KOOPA_KID_COLOR_MAX) ? 1 : 0);
        who->unk_08 = 1;
        HuSprBankSet(grp, EXSEL_SPR(who->unk_5C), 1);
        HuSprBankSet(grp, who->unk_48 + cur1, 1);
        HuSprBankSet(grp, who->unk_48 + cur2, 1);
        ExSelPick(who, pad);
        if (com) {
            ExSelComDiffShow(who);
        }
    }
    else if (HuPadBtnDown[pad] & PAD_BUTTON_B) {
        exKKMode[p] = 0;
        exKKBHold = 2;
        ExSelKKArrows(FALSE);
        exKKColor = (exKKN64 != NULL && CharSkinPickGet(EXSEL_KOOPAKID)) ? KOOPA_KID_COLOR_MAX : KoopaKidColorPickGet();
        ExSelKKShow();
        HuAudFXPlay(3);
    }
    return TRUE;
}

static s32 ExSelN64Update(MpexDllUnkStruct4 *who, s32 pad, s32 cur1, s32 cur2, s32 com)
{
    s32 p = who->unk_48 & 3;
    s32 grp = lbl_1_bss_63C[1];
    s32 slot = who->unk_5C;
    u16 dir;
    s32 skin;
    s32 i;

    if (exN64Grp < 0) {
        return FALSE;
    }
    if (!exN64Mode[p]) {
        if (who->unk_08 == 0 && slot >= 0 && slot < EXSEL_NUM && exN64Mask[slot] != 0 && (HuPadBtnDown[pad] & PAD_BUTTON_A)) {
            if ((slot == EXSEL_DRYBONES || slot == EXSEL_BOWSER) && (HuPadBtn[pad] & PAD_TRIGGER_Z)) {
                exN64Skin[slot] = 0;
                CharSkinPickSet(slot, 0);
                ExSelN64Show(slot);
                return FALSE;
            }
            exN64Mode[p] = 1;
            ExSelN64Show(slot);
            ExSelN64Arrows(p, slot, TRUE);
            HuAudFXPlay(2);
            return TRUE;
        }
        return FALSE;
    }
    if (slot < 0 || slot >= EXSEL_NUM || exN64Mask[slot] == 0) {
        exN64Mode[p] = 0;
        ExSelN64Arrows(p, 0, FALSE);
        return FALSE;
    }
    dir = HuPadDStkRep[pad] | HuPadBtnRep[pad];
    if (dir & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
        skin = exN64Skin[slot];
        for (i = 0; i < EXSEL_SKIN_MAX + 1; i++) {
            skin = (skin + ((dir & PAD_BUTTON_RIGHT) ? 1 : EXSEL_SKIN_MAX)) % (EXSEL_SKIN_MAX + 1);
            if (skin == 0 || (exN64Mask[slot] & (1 << (skin - 1)))) {
                break;
            }
        }
        exN64Skin[slot] = skin;
        ExSelN64Show(slot);
        HuAudFXPlay(0);
    }
    else if (HuPadBtnDown[pad] & PAD_BUTTON_A) {
        exN64Mode[p] = 0;
        ExSelN64Arrows(p, slot, FALSE);
        if ((slot == EXSEL_DRYBONES || slot == EXSEL_BOWSER) && (HuPadBtn[pad] & PAD_TRIGGER_Z)) {
            exN64Skin[slot] = 0;
            ExSelN64Show(slot);
        }
        CharSkinPickSet(slot, exN64Skin[slot]);
        who->unk_08 = 1;
        HuSprBankSet(grp, EXSEL_SPR(slot), 1);
        HuSprBankSet(grp, who->unk_48 + cur1, 1);
        HuSprBankSet(grp, who->unk_48 + cur2, 1);
        ExSelPick(who, pad);
        if (com) {
            ExSelComDiffShow(who);
        }
    }
    else if (HuPadBtnDown[pad] & PAD_BUTTON_B) {
        exN64Mode[p] = 0;
        exN64BHold = 2;
        ExSelN64Arrows(p, slot, FALSE);
        exN64Skin[slot] = CharSkinPickGet(slot);
        if (exN64Skin[slot] < 0 || exN64Skin[slot] > EXSEL_SKIN_MAX
            || (exN64Skin[slot] && !(exN64Mask[slot] & (1 << (exN64Skin[slot] - 1))))) {
            exN64Skin[slot] = 0;
        }
        ExSelN64Show(slot);
        HuAudFXPlay(3);
    }
    return TRUE;
}

static void ExSelQuickSkin(MpexDllUnkStruct4 *who, s32 pad)
{
    s32 slot = who->unk_5C;
    u16 trig = HuPadBtnDown[pad] & (PAD_TRIGGER_L | PAD_TRIGGER_R);
    s32 dir;
    s32 num;
    s32 skin;
    s32 i;

    if (who->unk_08 != 0 || trig == 0 || slot < 0 || slot >= EXSEL_NUM) {
        return;
    }
    dir = (trig & PAD_TRIGGER_R) ? 1 : -1;
    if (slot == EXSEL_KOOPAKID && exKKGrp >= 0) {
        num = KOOPA_KID_COLOR_MAX + (exKKN64 != NULL ? 1 : 0);
        exKKColor = (exKKColor + ((dir > 0) ? 1 : num - 1)) % num;
        ExSelKKShow();
        HuAudFXPlay(0);
    }
    else if (exN64Grp >= 0 && exN64Mask[slot] != 0) {
        skin = exN64Skin[slot];
        for (i = 0; i < EXSEL_SKIN_MAX + 1; i++) {
            skin = (skin + ((dir > 0) ? 1 : EXSEL_SKIN_MAX)) % (EXSEL_SKIN_MAX + 1);
            if (skin == 0 || (exN64Mask[slot] & (1 << (skin - 1)))) {
                break;
            }
        }
        exN64Skin[slot] = skin;
        ExSelN64Show(slot);
        HuAudFXPlay(0);
    }
}

static void ExSelCommitCfg(s32 arg0)
{
    s32 i;
    s32 p;
    s32 slot;
    s32 ch;
    s32 nextHero;

    for (i = 0; i < 4; i++) {
        GWPlayer[i].team = GWPlayerCfg[i].group = lbl_1_bss_45C[i].unk_4C;
        GWPlayer[i].com = GWPlayerCfg[i].iscom = lbl_1_bss_45C[i].unk_50;
        GWPlayer[i].diff = GWPlayerCfg[i].diff = lbl_1_bss_45C[i].unk_54;
        GWPlayer[i].port = GWPlayerCfg[i].pad_idx = lbl_1_bss_45C[i].unk_58;
    }
    if (arg0 == 1) {
        nextHero = 0;
        for (i = 1; i < 4; i++) {
            if (nextHero == lbl_1_bss_45C[0].unk_5C) {
                nextHero++;
            }
            lbl_1_bss_45C[i].unk_5C = nextHero++;
            exSelLancelot[i] = 0;
            exSelPangoro[i] = 0;
        }
    }
    CharGuestReset();
    for (i = 0; i < 4; i++) {
        p = lbl_1_bss_45C[i].unk_48 & 3;
        slot = lbl_1_bss_45C[i].unk_5C;
        if (arg0 == 1 && i != 0) {
            GWPlayerCfg[i].character = slot;
            continue;
        }
        if (slot == EXSEL_BOWSER && exSelLancelot[p]) {
            ch = CHARNO_MAX + ((exSelLancelot[p] == 2) ? CHAR_GUEST_SHADOW : CHAR_GUEST_LANCELOT);
        }
        else if (slot == EXSEL_DRYBONES && exSelPangoro[p]) {
            ch = CHARNO_MAX + CHAR_GUEST_PANGORO;
        }
        else {
            ch = slot;
            if (slot == EXSEL_KOOPAKID) {
                if (exKKColor >= KOOPA_KID_COLOR_MAX && exKKN64 != NULL) {
                    KoopaKidColorPickSet(0);
                    CharSkinPickSet(EXSEL_KOOPAKID, 1);
                }
                else {
                    KoopaKidColorPickSet(exKKColor);
                    CharSkinPickSet(EXSEL_KOOPAKID, 0);
                }
            }
            else if (slot >= 0 && slot < EXSEL_NUM) {
                CharSkinPickSet(slot, exN64Skin[slot]);
            }
        }
        GWPlayerCfg[i].character = ch;
    }
    CharGuestCfgAssign();
    for (i = 0; i < 4; i++) {
        GWPlayer[i].character = GWPlayerCfg[i].character;
    }
}

static void ExSelResumeCfg(void)
{
    s32 i;
    s16 charNo;
    s16 guest;
    s32 p;

    for (i = 0; i < 4; i++) {
        p = lbl_1_bss_45C[i].unk_48 & 3;
        exSelLancelot[p] = 0;
        exSelPangoro[p] = 0;
        charNo = GWPlayerCfg[i].character;
        guest = CharGuestGet(charNo);
        if (guest >= 0 && guest < CHAR_GUEST_MAX) {
            lbl_1_bss_45C[i].unk_5C = CHARNO_MAX + guest;
            if (lbl_1_bss_45C[i].unk_08 != 0) {
                if (guest == CHAR_GUEST_BOWSER) {
                    if (CharGuestIsShadow(charNo)) {
                        exSelLancelot[p] = 2;
                    }
                    else if (CharGuestIsLancelot(charNo)) {
                        exSelLancelot[p] = 1;
                    }
                }
                else if (guest == CHAR_GUEST_DRYBONES && CharGuestIsPangoro(charNo)) {
                    exSelPangoro[p] = 1;
                }
            }
        }
    }
}

ANIMDATA *ExSelPlayerFaceGet(s32 player)
{
    s16 charNo;
    s16 guest;
    s32 skin;
    s32 color;

    if (player < 0 || player >= 4) {
        return NULL;
    }
    charNo = GWPlayerCfg[player].character;
    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return NULL;
    }
    guest = CharGuestGet(charNo);
    if (guest == CHAR_GUEST_NONE) {
        skin = CharSkinGet(charNo);
        if (skin >= 1 && skin <= EXSEL_SKIN_MAX && exN64Face[charNo][skin - 1] != NULL) {
            return exN64Face[charNo][skin - 1];
        }
        return NULL;
    }
    if (guest == CHAR_GUEST_BOWSER) {
        if (CharGuestIsShadow(charNo) && exSelShAnim[1] != NULL) {
            return exSelShAnim[1];
        }
        if (CharGuestIsLancelot(charNo) && exSelLnAnim[1] != NULL) {
            return exSelLnAnim[1];
        }
    }
    if (guest == CHAR_GUEST_DRYBONES && CharGuestIsPangoro(charNo) && exSelPgAnim[1] != NULL) {
        return exSelPgAnim[1];
    }
    if (guest == CHAR_GUEST_KOOPAKID) {
        if (CharSkinGet(charNo) != 0 && exKKN64Face != NULL) {
            return exKKN64Face;
        }
        color = KoopaKidColorGet(player);
        if (color > 0 && color < KOOPA_KID_COLOR_MAX && exKKAnim[color][1] != NULL) {
            return exKKAnim[color][1];
        }
        return exSelGuestFace[CHAR_GUEST_KOOPAKID];
    }
    if (guest >= 0 && guest < CHAR_GUEST_MAX) {
        skin = CharSkinGet(charNo);
        if (skin >= 1 && skin <= EXSEL_SKIN_MAX && exN64Face[CHARNO_MAX + guest][skin - 1] != NULL) {
            return exN64Face[CHARNO_MAX + guest][skin - 1];
        }
        return exSelGuestFace[guest];
    }
    return NULL;
}

void fn_1_16320(void)
{
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    ANIMDATA *var_r28;
    ANIMDATA *var_r27;

    var_r29 = HuSprGrpCreate(EXSEL_SPR_NUM);
    lbl_1_bss_63C[1] = var_r29;
    var_r30 = HuSprCreate(HuSprAnimReadFile(0x64004A), 0xBB8, 0);
    HuSprGrpMemberSet(var_r29, 0, var_r30);
    HuSprPosSet(var_r29, 0, 0.0f, 0.0f);
    var_r28 = HuSprAnimReadFile(0x64005A);
    for (var_r31 = 0; var_r31 < 8; var_r31++) {
        var_r30 = HuSprCreate(HuSprAnimReadFile(var_r31 + 0x64004C), 0x76C, 0);
        HuSprGrpMemberSet(var_r29, var_r31 + 2, var_r30);
    }
    ExSelGuestCreate(var_r29);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        var_r30 = HuSprCreate(HuSprAnimReadFile(var_r31 + 0x64005B), 0x384, 0);
        HuSprGrpMemberSet(var_r29, var_r31 + 0x1E, var_r30);
        var_r30 = HuSprCreate(HuSprAnimReadFile(var_r31 + 0x640060), 0x3E8, 0);
        HuSprGrpMemberSet(var_r29, var_r31 + 0x22, var_r30);
    }
    var_r28 = HuSprAnimReadFile(0x64005F);
    var_r27 = HuSprAnimReadFile(0x640064);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        var_r30 = HuSprCreate(var_r28, 0x384, 0);
        HuSprGrpMemberSet(var_r29, var_r31 + 0x26, var_r30);
        var_r30 = HuSprCreate(var_r27, 0x3E8, 0);
        HuSprGrpMemberSet(var_r29, var_r31 + 0x2A, var_r30);
    }
    var_r28 = HuSprAnimReadFile(0x640065);
    var_r27 = HuSprAnimReadFile(0x640066);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        var_r30 = HuSprCreate(var_r28, 0x384, 0);
        HuSprGrpMemberSet(var_r29, var_r31 + 0x2E, var_r30);
        var_r30 = HuSprCreate(var_r27, 0x320, 0);
        HuSprGrpMemberSet(var_r29, var_r31 + 0x32, var_r30);
    }
    fn_1_16600(0);
    fn_1_16874(0);
}

void fn_1_16600(s32 arg0)
{
    s32 var_r31;
    s32 var_r30;

    var_r30 = lbl_1_bss_63C[1];
    for (var_r31 = 0; var_r31 < EXSEL_SPR_NUM; var_r31++) {
        if (HuSprGrpData[var_r30].members[var_r31] >= 0) {
            HuSprAttrSet(var_r30, var_r31, 4);
        }
    }
    if (arg0 != 3) {
        HuSprAttrReset(var_r30, 0, 4);
        if (exSelGuestF) {
            HuSprPosSet(var_r30, 0, 0.0f, -4.0f);
            HuSprScaleSet(var_r30, 0, 1.24f, 1.28f);
        }
        else {
            HuSprPosSet(var_r30, 0, 0.0f, 0.0f);
            HuSprScaleSet(var_r30, 0, 1.0f, 1.0f);
        }
        for (var_r31 = 0; var_r31 < 8; var_r31++) {
            HuSprBankSet(var_r30, var_r31 + 2, 0);
            HuSprAttrReset(var_r30, var_r31 + 2, 4);
            HuSprPosSet(var_r30, var_r31 + 2, ExSelPosX(var_r31), ExSelPosY(var_r31));
            HuSprBankSet(var_r30, var_r31 + 2, 0);
        }
        ExSelGuestShow(var_r30);
    }
    else {
        HuSprAttrReset(var_r30, 1, 4);
        HuSprPosSet(var_r30, 1, 2.0f, 0.0f);
        for (var_r31 = 0; var_r31 < 0xE; var_r31++) {
            HuSprBankSet(var_r30, var_r31 + 2, 0);
            HuSprAttrReset(var_r30, var_r31 + 2, 4);
            HuSprPosSet(var_r30, var_r31 + 2, lbl_1_data_624[var_r31][0], lbl_1_data_624[var_r31][1]);
            HuSprBankSet(var_r30, var_r31 + 2, 0);
        }
    }
    HuSprGrpPosSet(var_r30, 288.0f, -331.0f);
}

void fn_1_16874(s32 arg0)
{
    s32 var_r31;
    s32 var_r30;

    var_r30 = lbl_1_bss_63C[1];
    for (var_r31 = 0; var_r31 < EXSEL_SPR_NUM; var_r31++) {
        if (HuSprGrpData[var_r30].members[var_r31] >= 0) {
            HuSprAttrSet(var_r30, var_r31, 4);
        }
    }
    HuSprGrpPosSet(var_r30, 288.0f, -331.0f);
}

void fn_1_168F0(s32 arg0, s32 arg1)
{
    float var_f31;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    var_r28 = lbl_1_bss_63C[1];
    var_r30 = lbl_1_bss_63C[1];
    for (var_r31 = 0; var_r31 < EXSEL_SPR_NUM; var_r31++) {
        if (HuSprGrpData[var_r30].members[var_r31] >= 0) {
            HuSprAttrSet(var_r30, var_r31, 4);
        }
    }
    if (arg0 != 3) {
        HuSprAttrReset(var_r30, 0, 4);
        if (exSelGuestF) {
            HuSprPosSet(var_r30, 0, 0.0f, -4.0f);
            HuSprScaleSet(var_r30, 0, 1.24f, 1.28f);
        }
        else {
            HuSprPosSet(var_r30, 0, 0.0f, 0.0f);
            HuSprScaleSet(var_r30, 0, 1.0f, 1.0f);
        }
        for (var_r31 = 0; var_r31 < 8; var_r31++) {
            HuSprBankSet(var_r30, var_r31 + 2, 0);
            HuSprAttrReset(var_r30, var_r31 + 2, 4);
            HuSprPosSet(var_r30, var_r31 + 2, ExSelPosX(var_r31), ExSelPosY(var_r31));
            HuSprBankSet(var_r30, var_r31 + 2, 0);
        }
        ExSelGuestShow(var_r30);
    }
    else {
        HuSprAttrReset(var_r30, 1, 4);
        HuSprPosSet(var_r30, 1, 2.0f, 0.0f);
        for (var_r31 = 0; var_r31 < 0xE; var_r31++) {
            HuSprBankSet(var_r30, var_r31 + 2, 0);
            HuSprAttrReset(var_r30, var_r31 + 2, 4);
            HuSprPosSet(var_r30, var_r31 + 2, lbl_1_data_624[var_r31][0], lbl_1_data_624[var_r31][1]);
            HuSprBankSet(var_r30, var_r31 + 2, 0);
        }
    }
    HuSprGrpPosSet(var_r30, 288.0f, -331.0f);
    if (arg1 == 1) {
        fn_1_1C174();
    }
    if (arg1 == 2) {
        fn_1_1C478();
    }
    if (arg1 == 3) {
        fn_1_1C77C();
    }
    for (var_r29 = 0; var_r29 <= 0x3C; var_r29++) {
        fn_1_1B7D0(1);
        if (var_r29 <= 0x32) {
            var_f31 = fn_1_1B64C(-500.0f, 10.0f, var_r29, 50.0f);
        }
        else {
            var_f31 = fn_1_1B574(10.0f, 0.0f, var_r29 - 0x32, 10.0f);
        }
        if (lbl_1_bss_444 != 0) {
            HuSprGrpPosSet(var_r28, 288.0f, 20.0f + (169.0f + var_f31));
        }
        else {
            HuSprGrpPosSet(var_r28, 288.0f, 169.0f + var_f31);
        }
    }
    if (lbl_1_bss_444 != 0) {
        HuSprGrpPosSet(var_r28, 288.0f, 189.0f);
        return;
    }
    HuSprGrpPosSet(var_r28, 288.0f, 169.0f);
}

void fn_1_16D3C(s32 arg0)
{
    float var_f31;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    var_r28 = lbl_1_bss_63C[1];
    var_r30 = lbl_1_bss_63C[1];
    for (var_r31 = 0; var_r31 < EXSEL_SPR_NUM; var_r31++) {
        if (HuSprGrpData[var_r30].members[var_r31] >= 0) {
            HuSprAttrSet(var_r30, var_r31, 4);
        }
    }
    if (arg0 != 3) {
        HuSprAttrReset(var_r30, 0, 4);
        if (exSelGuestF) {
            HuSprPosSet(var_r30, 0, 0.0f, -4.0f);
            HuSprScaleSet(var_r30, 0, 1.24f, 1.28f);
        }
        else {
            HuSprPosSet(var_r30, 0, 0.0f, 0.0f);
            HuSprScaleSet(var_r30, 0, 1.0f, 1.0f);
        }
        for (var_r31 = 0; var_r31 < 8; var_r31++) {
            HuSprBankSet(var_r30, var_r31 + 2, 0);
            HuSprAttrReset(var_r30, var_r31 + 2, 4);
            HuSprPosSet(var_r30, var_r31 + 2, ExSelPosX(var_r31), ExSelPosY(var_r31));
            HuSprBankSet(var_r30, var_r31 + 2, 0);
        }
        ExSelGuestShow(var_r30);
    }
    else {
        HuSprAttrReset(var_r30, 1, 4);
        HuSprPosSet(var_r30, 1, 2.0f, 0.0f);
        for (var_r31 = 0; var_r31 < 0xE; var_r31++) {
            HuSprBankSet(var_r30, var_r31 + 2, 0);
            HuSprAttrReset(var_r30, var_r31 + 2, 4);
            HuSprPosSet(var_r30, var_r31 + 2, lbl_1_data_624[var_r31][0], lbl_1_data_624[var_r31][1]);
            HuSprBankSet(var_r30, var_r31 + 2, 0);
        }
    }
    HuSprGrpPosSet(var_r30, 288.0f, -331.0f);
    for (var_r29 = 0; var_r29 <= 0x3C; var_r29++) {
        fn_1_1B7D0(1);
        if (var_r29 <= 0x32) {
            var_f31 = fn_1_1B64C(-500.0f, 10.0f, var_r29, 50.0f);
        }
        else {
            var_f31 = fn_1_1B574(10.0f, 0.0f, var_r29 - 0x32, 10.0f);
        }
        if (lbl_1_bss_444 != 0) {
            HuSprGrpPosSet(var_r28, 288.0f, 20.0f + (169.0f + var_f31));
        }
        else {
            HuSprGrpPosSet(var_r28, 288.0f, 169.0f + var_f31);
        }
    }
    if (lbl_1_bss_444 != 0) {
        HuSprGrpPosSet(var_r28, 288.0f, 189.0f);
        return;
    }
    HuSprGrpPosSet(var_r28, 288.0f, 169.0f);
}

void fn_1_17170(s32 arg0)
{
    float var_f31;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    var_r29 = lbl_1_bss_63C[1];
    for (var_r31 = 0; var_r31 <= 0x3C; var_r31++) {
        fn_1_1B7D0(1);
        if (var_r31 <= 0xA) {
            var_f31 = fn_1_1B64C(0.0f, 10.0f, var_r31, 10.0f);
        }
        else {
            var_f31 = fn_1_1B574(10.0f, -500.0f, var_r31 - 0xA, 50.0f);
        }
        if (lbl_1_bss_444 != 0) {
            HuSprGrpPosSet(var_r29, 288.0f, 20.0f + (169.0f + var_f31));
        }
        else {
            HuSprGrpPosSet(var_r29, 288.0f, 169.0f + var_f31);
        }
    }
    HuSprGrpPosSet(var_r29, 288.0f, -331.0f);
    var_r28 = lbl_1_bss_63C[1];
    for (var_r30 = 0; var_r30 < EXSEL_SPR_NUM; var_r30++) {
        if (HuSprGrpData[var_r28].members[var_r30] >= 0) {
            HuSprAttrSet(var_r28, var_r30, 4);
        }
    }
    HuSprGrpPosSet(var_r28, 288.0f, -331.0f);
}

void fn_1_17374(void)
{
    float var_f31;
    float var_f30;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;

    var_r30 = lbl_1_bss_63C[1];
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        HuSprBankSet(var_r30, var_r31 + 0x1E, 0);
        HuSprBankSet(var_r30, var_r31 + 0x22, 0);
        HuSprBankSet(var_r30, var_r31 + 0x26, 0);
        HuSprBankSet(var_r30, var_r31 + 0x2A, 0);
        HuSprBankSet(var_r30, var_r31 + 0x2E, 0);
        HuSprBankSet(var_r30, var_r31 + 0x32, 0);
    }
    if (lbl_1_bss_444 != 0) {
        for (var_r31 = 0; var_r31 < 0xE; var_r31++) {
            HuSprBankSet(var_r30, var_r31 + 2, 0);
        }
    }
    else {
        ExSelClearAllPicks();
        for (var_r31 = 0; var_r31 < ExSelMaxSlots(); var_r31++) {
            HuSprBankSet(var_r30, EXSEL_SPR(var_r31), 0);
        }
    }
    for (var_r31 = 0; var_r31 <= 0xA; var_r31++) {
        fn_1_1B7D0(1);
        for (var_r29 = 0; var_r29 < 4; var_r29++) {
            if (lbl_1_bss_444 != 0) {
                var_f31 = fn_1_1B64C(lbl_1_data_694[lbl_1_bss_45C[var_r29].unk_5C][0], lbl_1_data_694[var_r29 + 1][0], var_r31, 10.0f);
                var_f30 = fn_1_1B64C(lbl_1_data_694[lbl_1_bss_45C[var_r29].unk_5C][1], lbl_1_data_694[1][1], var_r31, 10.0f);
            }
            else {
                var_f31 = fn_1_1B64C(ExSelPosX(lbl_1_bss_45C[var_r29].unk_5C), ExSelPosX(var_r29), var_r31, 10.0f);
                var_f30 = fn_1_1B64C(ExSelPosY(lbl_1_bss_45C[var_r29].unk_5C), ExSelPosY(var_r29), var_r31, 10.0f);
            }
            HuSprPosSet(var_r30, var_r29 + 0x1E, var_f31, var_f30);
            HuSprPosSet(var_r30, var_r29 + 0x22, var_f31, var_f30);
        }
    }
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        if (lbl_1_bss_444 != 0) {
            HuSprPosSet(var_r30, var_r31 + 0x1E, lbl_1_data_694[var_r31 + 1][0], lbl_1_data_694[var_r31 + 1][1]);
            HuSprPosSet(var_r30, var_r31 + 0x22, lbl_1_data_694[var_r31 + 1][0], lbl_1_data_694[var_r31 + 1][1]);
            lbl_1_bss_45C[var_r31].unk_5C = var_r31 + 1;
            lbl_1_bss_45C[var_r31].unk_48 = var_r31;
            lbl_1_bss_45C[var_r31].unk_08 = 0;
        }
        else {
            HuSprPosSet(var_r30, var_r31 + 0x1E, ExSelPosX(var_r31), ExSelPosY(var_r31));
            HuSprPosSet(var_r30, var_r31 + 0x22, ExSelPosX(var_r31), ExSelPosY(var_r31));
            lbl_1_bss_45C[var_r31].unk_48 = var_r31;
            lbl_1_bss_45C[var_r31].unk_5C = var_r31;
            lbl_1_bss_45C[var_r31].unk_08 = 0;
        }
    }
}

void fn_1_17B04(omObjData *arg0, MpexDllUnkStruct4 *arg1)
{
    float var_f31;
    float var_f30;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;
    s32 var_r25;
    s32 var_r24;
    s32 var_r23;
    s32 var_r22;
    s32 var_r21;
    s32 var_r20;
    s32 var_r19;
    s32 cols;
    s32 rows;
    s32 guard;

    var_r24 = lbl_1_bss_63C[1];
    var_r27 = 0;
    var_r26 = 0;
    HuSprAttrReset(var_r24, arg1->unk_48 + 0x1E, 4);
    HuSprAttrReset(var_r24, arg1->unk_48 + 0x22, 4);
    if (lbl_1_bss_444 == 0) {
        if (ExSelLnUpdate(arg1, arg1->unk_48, 0x1E, 0x22, FALSE)) {
            return;
        }
        if (ExSelKKUpdate(arg1, arg1->unk_48, 0x1E, 0x22, FALSE)) {
            return;
        }
        if (ExSelN64Update(arg1, arg1->unk_48, 0x1E, 0x22, FALSE)) {
            return;
        }
        ExSelQuickSkin(arg1, arg1->unk_48);
    }
    cols = ExSelCols();
    rows = ExSelRows();
    if (lbl_1_bss_444 != 0) {
        var_r30 = arg1->unk_5C % 6;
        var_r23 = var_r30;
        var_r29 = arg1->unk_5C / 6;
        var_r22 = var_r29;
    }
    else {
        var_r30 = arg1->unk_5C % cols;
        var_r23 = var_r30;
        var_r29 = arg1->unk_5C / cols;
        var_r22 = var_r29;
    }
    if (arg1->unk_08 == 0) {
        if (HuPadBtnDown[arg1->unk_48] & PAD_BUTTON_A) {
            arg1->unk_08 = 1;
            if (lbl_1_bss_444 != 0) {
                var_r21 = 0;
                if (arg1->unk_5C <= 5) {
                    var_r21 = arg1->unk_5C - 1;
                }
                else if (arg1->unk_5C <= 0xB) {
                    var_r21 = arg1->unk_5C - 3;
                }
                else {
                    var_r21 = arg1->unk_5C - 4;
                }
                fn_1_1CABC(var_r21);
                HuSprBankSet(var_r24, var_r21 + 2, 1);
            }
            else {
                HuSprBankSet(var_r24, EXSEL_SPR(arg1->unk_5C), 1);
                ExSelPick(arg1, arg1->unk_48);
            }
            HuSprBankSet(var_r24, arg1->unk_48 + 0x1E, 1);
            HuSprBankSet(var_r24, arg1->unk_48 + 0x22, 1);
        }
        else if (lbl_1_bss_444 != 0) {
            if (HuPadStkX[arg1->unk_48] >= 5) {
                var_r30++;
                var_r27 = 1;
                if (var_r30 > 5) {
                    var_r30 = 5;
                }
            }
            else if (HuPadStkX[arg1->unk_48] <= -5) {
                var_r30--;
                var_r27 = -1;
                if (var_r30 < 0) {
                    var_r30 = 0;
                }
            }
            if (HuPadStkY[arg1->unk_48] <= -5) {
                var_r29++;
                var_r26 = 1;
                if (var_r29 > 2) {
                    var_r29 = 2;
                }
            }
            else if (HuPadStkY[arg1->unk_48] >= 5) {
                var_r29--;
                var_r26 = -1;
                if (var_r29 < 0) {
                    var_r29 = 0;
                }
            }
        }
        else {
            if (HuPadStkX[arg1->unk_48] >= 5 || (HuPadBtn[arg1->unk_48] & PAD_BUTTON_RIGHT)) {
                var_r30++;
                var_r27 = 1;
                if (var_r30 > cols - 1) {
                    var_r30 = cols - 1;
                }
            }
            else if (HuPadStkX[arg1->unk_48] <= -5 || (HuPadBtn[arg1->unk_48] & PAD_BUTTON_LEFT)) {
                var_r30--;
                var_r27 = -1;
                if (var_r30 < 0) {
                    var_r30 = 0;
                }
            }
            if (HuPadStkY[arg1->unk_48] <= -5 || (HuPadBtn[arg1->unk_48] & PAD_BUTTON_DOWN)) {
                var_r29++;
                var_r26 = 1;
                if (var_r29 > rows - 1) {
                    var_r29 = rows - 1;
                }
            }
            else if (HuPadStkY[arg1->unk_48] >= 5 || (HuPadBtn[arg1->unk_48] & PAD_BUTTON_UP)) {
                var_r29--;
                var_r26 = -1;
                if (var_r29 < 0) {
                    var_r29 = 0;
                }
            }
        }
    }
    else if (HuPadBtnDown[arg1->unk_48] & PAD_BUTTON_B) {
        arg1->unk_08 = 0;
        lbl_1_bss_5DC.unk_10 = 1;
        HuAudFXPlay(3);
        if (lbl_1_bss_444 != 0) {
            var_r20 = 0;
            if (arg1->unk_5C <= 5) {
                var_r20 = arg1->unk_5C - 1;
            }
            else if (arg1->unk_5C <= 0xB) {
                var_r20 = arg1->unk_5C - 3;
            }
            else {
                var_r20 = arg1->unk_5C - 4;
            }
            HuSprBankSet(var_r24, var_r20 + 2, 0);
        }
        else {
            ExSelUnpick(arg1);
            HuSprBankSet(var_r24, EXSEL_SPR(arg1->unk_5C), 0);
        }
        HuSprBankSet(var_r24, arg1->unk_48 + 0x1E, 0);
        HuSprBankSet(var_r24, arg1->unk_48 + 0x22, 0);
    }
    if (lbl_1_bss_444 != 0) {
        var_r25 = var_r30 + (var_r29 * 6);
    }
    else {
        var_r25 = var_r30 + (var_r29 * cols);
    }
    if (arg1->unk_5C != var_r25) {
        if (lbl_1_bss_444 != 0) {
            while (TRUE) {
                var_r25 = var_r30 + (var_r29 * 6);
                for (var_r28 = 0; var_r28 < 4; var_r28++) {
                    if (((var_r28 != arg1->unk_48) && (lbl_1_bss_45C[var_r28].unk_50 == 0) && (var_r25 == lbl_1_bss_45C[var_r28].unk_5C))
                        || (var_r25 == 0) || (var_r25 == 5) || (var_r25 == 6) || (var_r25 == 0xB)) {
                        if ((var_r27 == 0) || (var_r26 == 0)) {
                            if (((var_r30 + var_r27) > 5) || ((var_r30 + var_r27) < 0)) {
                                var_r30 = var_r23;
                            }
                            else {
                                var_r30 += var_r27;
                            }
                            if (((var_r29 + var_r26) > 2) || ((var_r29 + var_r26) < 0)) {
                                var_r29 = var_r22;
                            }
                            else {
                                var_r29 += var_r26;
                            }
                        }
                        else if (((var_r30 + var_r27) <= 5) && ((var_r30 + var_r27) >= 0)) {
                            var_r30 += var_r27;
                        }
                        else if (((var_r29 + var_r26) <= 2) && ((var_r29 + var_r26) >= 0)) {
                            var_r29 += var_r26;
                        }
                        else {
                            var_r30 = var_r23;
                            var_r29 = var_r22;
                        }
                        break;
                    }
                }
                if (var_r28 == 4) {
                    break;
                }
            }
        }
        else {
            guard = 0;
            do {
                var_r25 = var_r30 + (var_r29 * cols);
                for (var_r28 = 0; var_r28 < 4; var_r28++) {
                    if (ExSelLocked(var_r25) || ((var_r28 != arg1->unk_48) && (lbl_1_bss_45C[var_r28].unk_50 == 0) && (var_r25 == lbl_1_bss_45C[var_r28].unk_5C))) {
                        if ((var_r27 == 0) || (var_r26 == 0)) {
                            if (((var_r30 + var_r27) > cols - 1) || ((var_r30 + var_r27) < 0)) {
                                var_r30 = var_r23;
                            }
                            else {
                                var_r30 += var_r27;
                            }
                            if (((var_r29 + var_r26) > rows - 1) || ((var_r29 + var_r26) < 0)) {
                                var_r29 = var_r22;
                            }
                            else {
                                var_r29 += var_r26;
                            }
                        }
                        else if (((var_r30 + var_r27) <= cols - 1) && ((var_r30 + var_r27) >= 0)) {
                            var_r30 += var_r27;
                        }
                        else if (((var_r29 + var_r26) <= rows - 1) && ((var_r29 + var_r26) >= 0)) {
                            var_r29 += var_r26;
                        }
                        else {
                            var_r30 = var_r23;
                            var_r29 = var_r22;
                        }
                        break;
                    }
                }
                if (++guard > 32) {
                    var_r30 = var_r23;
                    var_r29 = var_r22;
                    break;
                }
            } while (var_r28 != 4);
        }
        if (lbl_1_bss_444 != 0) {
            var_r25 = var_r30 + (var_r29 * 6);
        }
        else {
            var_r25 = var_r30 + (var_r29 * cols);
        }
        if (arg1->unk_5C != var_r25) {
            HuAudFXPlay(0);
            var_r19 = arg1->unk_5C;
            arg1->unk_5C = var_r25;
            if (lbl_1_bss_444 != 0) {
                for (var_r28 = 0; var_r28 <= 0xA; var_r28++) {
                    fn_1_1B7D0(1);
                    var_f31 = fn_1_1B64C(lbl_1_data_694[var_r19][0], lbl_1_data_694[var_r25][0], var_r28, 10.0f);
                    var_f30 = fn_1_1B64C(lbl_1_data_694[var_r19][1], lbl_1_data_694[var_r25][1], var_r28, 10.0f);
                    HuSprPosSet(var_r24, arg1->unk_48 + 0x1E, var_f31, var_f30);
                    HuSprPosSet(var_r24, arg1->unk_48 + 0x22, var_f31, var_f30);
                }
                return;
            }
            for (var_r28 = 0; var_r28 <= 0xA; var_r28++) {
                fn_1_1B7D0(1);
                var_f31 = fn_1_1B64C(ExSelPosX(var_r19), ExSelPosX(var_r25), var_r28, 10.0f);
                var_f30 = fn_1_1B64C(ExSelPosY(var_r19), ExSelPosY(var_r25), var_r28, 10.0f);
                HuSprPosSet(var_r24, arg1->unk_48 + 0x1E, var_f31, var_f30);
                HuSprPosSet(var_r24, arg1->unk_48 + 0x22, var_f31, var_f30);
            }
        }
    }
}

void fn_1_18610(MpexDllUnkStruct4 *arg0)
{
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 maxSlots;
    s32 guard;

    var_r30 = lbl_1_bss_63C[1];
    maxSlots = ExSelMaxSlots();
    guard = 0;
    do {
        for (var_r29 = 0; var_r29 < 4; var_r29++) {
            if ((lbl_1_bss_444 == 0 && ExSelLocked(arg0->unk_5C))
                || ((var_r29 != arg0->unk_48) && (lbl_1_bss_45C[var_r29].unk_08 == 1) && (arg0->unk_5C == lbl_1_bss_45C[var_r29].unk_5C))) {
                if (lbl_1_bss_444 == 0) {
                    arg0->unk_5C = (arg0->unk_5C + 1) % maxSlots;
                }
                else {
                    arg0->unk_5C += 1;
                }
                break;
            }
        }
        if (++guard > 32) {
            break;
        }
    } while (var_r29 != 4);
    arg0->unk_54 = 0;
    if (lbl_1_bss_444 != 0) {
        var_r28 = 0;
        if (arg0->unk_5C <= 5) {
            var_r28 = arg0->unk_5C - 1;
        }
        else if (arg0->unk_5C <= 0xB) {
            var_r28 = arg0->unk_5C - 3;
        }
        else {
            var_r28 = arg0->unk_5C - 4;
        }
        HuSprBankSet(var_r30, var_r28 + 2, 0);
    }
    else {
        HuSprBankSet(var_r30, EXSEL_SPR(arg0->unk_5C), 0);
    }
    HuSprBankSet(var_r30, arg0->unk_48 + 0x26, 0);
    HuSprBankSet(var_r30, arg0->unk_48 + 0x2A, 0);
    HuSprBankSet(var_r30, arg0->unk_48 + 0x2E, arg0->unk_54);
    HuSprBankSet(var_r30, arg0->unk_48 + 0x32, arg0->unk_54);
    if (lbl_1_bss_444 != 0) {
        HuSprPosSet(var_r30, arg0->unk_48 + 0x26, *lbl_1_data_694[arg0->unk_5C], lbl_1_data_694[arg0->unk_5C][1]);
        HuSprPosSet(var_r30, arg0->unk_48 + 0x2A, *lbl_1_data_694[arg0->unk_5C], lbl_1_data_694[arg0->unk_5C][1]);
        HuSprPosSet(var_r30, arg0->unk_48 + 0x2E, *lbl_1_data_694[arg0->unk_5C], lbl_1_data_694[arg0->unk_5C][1] + 0x23);
        HuSprPosSet(var_r30, arg0->unk_48 + 0x32, *lbl_1_data_694[arg0->unk_5C], lbl_1_data_694[arg0->unk_5C][1] + 0x23);
    }
    else {
        HuSprPosSet(var_r30, arg0->unk_48 + 0x26, ExSelPosX(arg0->unk_5C), ExSelPosY(arg0->unk_5C));
        HuSprPosSet(var_r30, arg0->unk_48 + 0x2A, ExSelPosX(arg0->unk_5C), ExSelPosY(arg0->unk_5C));
        HuSprPosSet(var_r30, arg0->unk_48 + 0x2E, ExSelPosX(arg0->unk_5C), ExSelPosY(arg0->unk_5C) + 0x23);
        HuSprPosSet(var_r30, arg0->unk_48 + 0x32, ExSelPosX(arg0->unk_5C), ExSelPosY(arg0->unk_5C) + 0x23);
    }
    arg0->unk_10 = 0;
    HuSprAttrReset(var_r30, arg0->unk_48 + 0x26, 4);
    HuSprAttrReset(var_r30, arg0->unk_48 + 0x2A, 4);
    HuSprAttrSet(var_r30, arg0->unk_48 + 0x2E, 4);
    HuSprAttrSet(var_r30, arg0->unk_48 + 0x32, 4);
}

void fn_1_18D30(struct MpexDllUnkStruct4 *arg0)
{
    s32 var_r30;

    var_r30 = lbl_1_bss_63C[1];
    HuSprAttrSet(var_r30, arg0->unk_48 + 0x26, 4);
    HuSprAttrSet(var_r30, arg0->unk_48 + 0x2A, 4);
    HuSprAttrSet(var_r30, arg0->unk_48 + 0x2E, 4);
    HuSprAttrSet(var_r30, arg0->unk_48 + 0x32, 4);
}

void fn_1_18DCC(omObjData *arg0, MpexDllUnkStruct4 *arg1)
{
    s32 sp8;
    float var_f31;
    float var_f30;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;
    s32 var_r25;
    s32 var_r24;
    s32 var_r23;
    s32 var_r22;
    s32 var_r21;
    s32 var_r20;
    s32 var_r19;
    s32 cols;
    s32 rows;
    s32 pad;
    s32 guard;

    var_r27 = lbl_1_bss_63C[1];
    var_r26 = 0;
    var_r25 = 0;
    sp8 = arg1->unk_54;
    lbl_1_bss_5DC.unk_30 = 0;
    pad = lbl_1_bss_45C->unk_58;
    if (lbl_1_bss_444 == 0) {
        if (ExSelLnUpdate(arg1, pad, 0x26, 0x2A, TRUE)) {
            return;
        }
        if (ExSelKKUpdate(arg1, pad, 0x26, 0x2A, TRUE)) {
            return;
        }
        if (ExSelN64Update(arg1, pad, 0x26, 0x2A, TRUE)) {
            return;
        }
        ExSelQuickSkin(arg1, pad);
    }
    cols = ExSelCols();
    rows = ExSelRows();
    if (lbl_1_bss_444 != 0) {
        var_r30 = arg1->unk_5C % 6;
        var_r23 = var_r30;
        var_r29 = arg1->unk_5C / 6;
        var_r22 = var_r29;
    }
    else {
        var_r30 = arg1->unk_5C % cols;
        var_r23 = var_r30;
        var_r29 = arg1->unk_5C / cols;
        var_r22 = var_r29;
    }
    if (arg1->unk_08 == 0) {
        if (HuPadBtnDown[pad] & PAD_BUTTON_A) {
            arg1->unk_08 = 1;
            HuSprBankSet(var_r27, arg1->unk_48 + 0x26, 1);
            HuSprBankSet(var_r27, arg1->unk_48 + 0x2A, 1);
            if (lbl_1_bss_444 != 0) {
                var_r21 = 0;
                if (arg1->unk_5C <= 5) {
                    var_r21 = arg1->unk_5C - 1;
                }
                else if (arg1->unk_5C <= 0xB) {
                    var_r21 = arg1->unk_5C - 3;
                }
                else {
                    var_r21 = arg1->unk_5C - 4;
                }
                HuSprBankSet(var_r27, var_r21 + 2, 1);
                fn_1_1CABC(var_r21);
                arg1->unk_54 = 0;
                HuSprBankSet(var_r27, arg1->unk_48 + 0x2E, arg1->unk_54);
                HuSprPosSet(var_r27, arg1->unk_48 + 0x2E, lbl_1_data_694[arg1->unk_5C][0], lbl_1_data_694[arg1->unk_5C][1] + 0x23);
                HuSprAttrReset(var_r27, arg1->unk_48 + 0x2E, 4);
            }
            else {
                HuSprBankSet(var_r27, EXSEL_SPR(arg1->unk_5C), 1);
                ExSelPick(arg1, pad);
                ExSelComDiffShow(arg1);
            }
        }
        else if (lbl_1_bss_444 != 0) {
            if (HuPadStkX[0] >= 5) {
                var_r30++;
                var_r26 = 1;
                if (var_r30 > 5) {
                    var_r30 = 5;
                }
            }
            else if (HuPadStkX[0] <= -5) {
                var_r30--;
                var_r26 = -1;
                if (var_r30 < 0) {
                    var_r30 = 0;
                }
            }
            if (HuPadStkY[0] <= -5) {
                var_r29++;
                var_r25 = 1;
                if (var_r29 > 2) {
                    var_r29 = 2;
                }
            }
            else if (HuPadStkY[0] >= 5) {
                var_r29--;
                var_r25 = -1;
                if (var_r29 < 0) {
                    var_r29 = 0;
                }
            }
        }
        else {
            if (HuPadStkX[pad] >= 5 || (HuPadBtn[pad] & PAD_BUTTON_RIGHT)) {
                var_r30++;
                var_r26 = 1;
                if (var_r30 > cols - 1) {
                    var_r30 = cols - 1;
                }
            }
            else if (HuPadStkX[pad] <= -5 || (HuPadBtn[pad] & PAD_BUTTON_LEFT)) {
                var_r30--;
                var_r26 = -1;
                if (var_r30 < 0) {
                    var_r30 = 0;
                }
            }
            if (HuPadStkY[pad] <= -5 || (HuPadBtn[pad] & PAD_BUTTON_DOWN)) {
                var_r29++;
                var_r25 = 1;
                if (var_r29 > rows - 1) {
                    var_r29 = rows - 1;
                }
            }
            else if (HuPadStkY[pad] >= 5 || (HuPadBtn[pad] & PAD_BUTTON_UP)) {
                var_r29--;
                var_r25 = -1;
                if (var_r29 < 0) {
                    var_r29 = 0;
                }
            }
        }
    }
    else if (HuPadBtnDown[pad] & PAD_BUTTON_B) {
        arg1->unk_08 = arg1->unk_10 = 0;
        if (lbl_1_bss_444 != 0) {
            var_r20 = 0;
            if (arg1->unk_5C <= 5) {
                var_r20 = arg1->unk_5C - 1;
            }
            else if (arg1->unk_5C <= 0xB) {
                var_r20 = arg1->unk_5C - 3;
            }
            else {
                var_r20 = arg1->unk_5C - 4;
            }
            HuSprBankSet(var_r27, var_r20 + 2, 0);
        }
        else {
            ExSelUnpick(arg1);
            HuSprBankSet(var_r27, EXSEL_SPR(arg1->unk_5C), 0);
        }
        HuSprBankSet(var_r27, arg1->unk_48 + 0x26, 0);
        HuSprBankSet(var_r27, arg1->unk_48 + 0x2A, 0);
        HuSprAttrSet(var_r27, arg1->unk_48 + 0x2E, 4);
        HuAudFXPlay(3);
    }
    if (lbl_1_bss_444 != 0) {
        var_r24 = var_r30 + (var_r29 * 6);
    }
    else {
        var_r24 = var_r30 + (var_r29 * cols);
    }
    if (arg1->unk_5C != var_r24) {
        if (lbl_1_bss_444 != 0) {
            while (TRUE) {
                fn_1_1B7D0(1);
                var_r24 = var_r30 + (var_r29 * 6);
                for (var_r28 = 0; var_r28 < 4; var_r28++) {
                    if (((var_r28 != arg1->unk_48) && (lbl_1_bss_45C[var_r28].unk_08 == 1) && (var_r24 == lbl_1_bss_45C[var_r28].unk_5C))
                        || (var_r24 == 0) || (var_r24 == 5) || (var_r24 == 6) || (var_r24 == 0xB)) {
                        if ((var_r26 == 0) || (var_r25 == 0)) {
                            if (((var_r30 + var_r26) > 5) || ((var_r30 + var_r26) < 0)) {
                                var_r30 = var_r23;
                            }
                            else {
                                var_r30 += var_r26;
                            }
                            if (((var_r29 + var_r25) > 2) || ((var_r29 + var_r25) < 0)) {
                                var_r29 = var_r22;
                            }
                            else {
                                var_r29 += var_r25;
                            }
                        }
                        else if (((var_r30 + var_r26) <= 5) && ((var_r30 + var_r26) >= 0)) {
                            var_r30 += var_r26;
                        }
                        else if (((var_r29 + var_r25) <= 2) && ((var_r29 + var_r25) >= 0)) {
                            var_r29 += var_r25;
                        }
                        else {
                            var_r30 = var_r23;
                            var_r29 = var_r22;
                        }
                        break;
                    }
                }
                if (var_r28 == 4) {
                    break;
                }
            }
        }
        else {
            guard = 0;
            do {
                var_r24 = var_r30 + (var_r29 * cols);
                for (var_r28 = 0; var_r28 < 4; var_r28++) {
                    if (ExSelLocked(var_r24) || ((var_r28 != arg1->unk_48) && (lbl_1_bss_45C[var_r28].unk_08 == 1) && (var_r24 == lbl_1_bss_45C[var_r28].unk_5C))) {
                        if ((var_r26 == 0) || (var_r25 == 0)) {
                            if (((var_r30 + var_r26) > cols - 1) || ((var_r30 + var_r26) < 0)) {
                                var_r30 = var_r23;
                            }
                            else {
                                var_r30 += var_r26;
                            }
                            if (((var_r29 + var_r25) > rows - 1) || ((var_r29 + var_r25) < 0)) {
                                var_r29 = var_r22;
                            }
                            else {
                                var_r29 += var_r25;
                            }
                        }
                        else if (((var_r30 + var_r26) <= cols - 1) && ((var_r30 + var_r26) >= 0)) {
                            var_r30 += var_r26;
                        }
                        else if (((var_r29 + var_r25) <= rows - 1) && ((var_r29 + var_r25) >= 0)) {
                            var_r29 += var_r25;
                        }
                        else {
                            var_r30 = var_r23;
                            var_r29 = var_r22;
                        }
                        break;
                    }
                }
                if (++guard > 32) {
                    var_r30 = var_r23;
                    var_r29 = var_r22;
                    break;
                }
            } while (var_r28 != 4);
        }
        if (lbl_1_bss_444 != 0) {
            var_r24 = var_r30 + (var_r29 * 6);
        }
        else {
            var_r24 = var_r30 + (var_r29 * cols);
        }
        if (arg1->unk_5C != var_r24) {
            var_r19 = arg1->unk_5C;
            arg1->unk_5C = var_r24;
            HuAudFXPlay(0);
            if (lbl_1_bss_444 != 0) {
                for (var_r28 = 0; var_r28 <= 0xA; var_r28++) {
                    fn_1_1B7D0(1);
                    var_f31 = fn_1_1B64C(lbl_1_data_694[var_r19][0], lbl_1_data_694[var_r24][0], var_r28, 10.0f);
                    var_f30 = fn_1_1B64C(lbl_1_data_694[var_r19][1], lbl_1_data_694[var_r24][1], var_r28, 10.0f);
                    HuSprPosSet(var_r27, arg1->unk_48 + 0x26, var_f31, var_f30);
                    HuSprPosSet(var_r27, arg1->unk_48 + 0x2A, var_f31, var_f30);
                    HuSprPosSet(var_r27, arg1->unk_48 + 0x2E, var_f31, 35.0f + var_f30);
                }
            }
            else {
                for (var_r28 = 0; var_r28 <= 0xA; var_r28++) {
                    fn_1_1B7D0(1);
                    var_f31 = fn_1_1B64C(ExSelPosX(var_r19), ExSelPosX(var_r24), var_r28, 10.0f);
                    var_f30 = fn_1_1B64C(ExSelPosY(var_r19), ExSelPosY(var_r24), var_r28, 10.0f);
                    HuSprPosSet(var_r27, arg1->unk_48 + 0x26, var_f31, var_f30);
                    HuSprPosSet(var_r27, arg1->unk_48 + 0x2A, var_f31, var_f30);
                    HuSprPosSet(var_r27, arg1->unk_48 + 0x2E, var_f31, 35.0f + var_f30);
                }
            }
        }
    }
    lbl_1_bss_5DC.unk_30 = 0;
}

s32 fn_1_19A98(MpexDllUnkStruct4 *arg0)
{
    float var_f31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;

    var_r28 = 0;
    var_r29 = lbl_1_bss_63C[1];
    while (TRUE) {
        fn_1_1B7D0(1);
        var_r28 = 0;
        var_r26 = arg0->unk_54;
        if (HuPadStkX[lbl_1_bss_45C->unk_58] < 5) {
            if ((HuPadBtn[lbl_1_bss_45C->unk_58] & PAD_BUTTON_RIGHT) == 0) {
                // TODO remove gotos
                goto block_2;
            }
        }
        if (GWGameStat.veryHardUnlock == 1) {
            arg0->unk_54++;
            var_r28 = 1;
            if (arg0->unk_54 > 3) {
                arg0->unk_54 = 0;
            }
        }
        else {
            arg0->unk_54++;
            var_r28 = 1;
            if (arg0->unk_54 > 2) {
                arg0->unk_54 = 0;
            }
            goto block_1;
        block_2:
            if (HuPadStkX[lbl_1_bss_45C->unk_58] <= -5 || HuPadBtn[lbl_1_bss_45C->unk_58] & PAD_BUTTON_LEFT) {
                if (GWGameStat.veryHardUnlock == 1) {
                    arg0->unk_54--;
                    var_r28 = -1;
                    if (arg0->unk_54 < 0) {
                        arg0->unk_54 = 3;
                    }
                }
                else {
                    arg0->unk_54--;
                    var_r28 = -1;
                    if (arg0->unk_54 < 0) {
                        arg0->unk_54 = 2;
                    }
                }
            }
            else if (HuPadBtnDown[lbl_1_bss_45C->unk_58] & PAD_BUTTON_A) {
                var_r27 = 1;
                break;
            }
            else if (HuPadBtnDown[lbl_1_bss_45C->unk_58] & PAD_BUTTON_B) {
                var_r27 = 0;
                HuAudFXPlay(3);
                break;
            }
        }
    block_1:
        if (arg0->unk_54 != var_r26) {
            HuAudFXPlay(0);
            for (var_r30 = 0; var_r30 <= 5; var_r30++) {
                fn_1_1B7D0(1);
                if (lbl_1_bss_444 != 0) {
                    var_f31 = fn_1_1B64C(lbl_1_data_694[arg0->unk_5C][0], lbl_1_data_694[arg0->unk_5C][0] + (var_r28 * 0xA), var_r30, 5.0f);
                    HuSprPosSet(var_r29, arg0->unk_48 + 0x2E, var_f31, lbl_1_data_694[arg0->unk_5C][1] + 0x23);
                }
                else {
                    var_f31 = fn_1_1B64C(ExSelPosX(arg0->unk_5C), ExSelPosX(arg0->unk_5C) + (var_r28 * 0xA), var_r30, 5.0f);
                    HuSprPosSet(var_r29, arg0->unk_48 + 0x2E, var_f31, ExSelPosY(arg0->unk_5C) + 0x23);
                }
            }
            HuSprBankSet(var_r29, arg0->unk_48 + 0x2E, arg0->unk_54);
            for (var_r30 = 0; var_r30 <= 5; var_r30++) {
                fn_1_1B7D0(1);
                if (lbl_1_bss_444 != 0) {
                    var_f31 = fn_1_1B64C(lbl_1_data_694[arg0->unk_5C][0] + (var_r28 * 0xA), lbl_1_data_694[arg0->unk_5C][0], var_r30, 5.0f);
                    HuSprPosSet(var_r29, arg0->unk_48 + 0x2E, var_f31, lbl_1_data_694[arg0->unk_5C][1] + 0x23);
                }
                else {
                    var_f31 = fn_1_1B64C(ExSelPosX(arg0->unk_5C) + (var_r28 * 0xA), ExSelPosX(arg0->unk_5C), var_r30, 5.0f);
                    HuSprPosSet(var_r29, arg0->unk_48 + 0x2E, var_f31, ExSelPosY(arg0->unk_5C) + 0x23);
                }
            }
        }
    }
    if (var_r27 == 1) {
        if (lbl_1_bss_444 != 0) {
            HuSprPosSet(var_r29, arg0->unk_48 + 0x32, lbl_1_data_694[arg0->unk_5C][0], lbl_1_data_694[arg0->unk_5C][1] + 0x23);
        }
        else {
            HuSprPosSet(var_r29, arg0->unk_48 + 0x32, ExSelPosX(arg0->unk_5C), ExSelPosY(arg0->unk_5C) + 0x23);
        }
        HuSprBankSet(var_r29, arg0->unk_48 + 0x32, arg0->unk_54);
        HuSprAttrReset(var_r29, arg0->unk_48 + 0x32, 4);
        HuSprAttrSet(var_r29, arg0->unk_48 + 0x2E, 4);
    }
    return var_r27;
}

void fn_1_1A3BC(void)
{
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    ANIMDATA *var_r28;
    ANIMDATA *var_r27;

    var_r29 = HuSprGrpCreate(0x1B);
    lbl_1_bss_63C[2] = var_r29;
    var_r30 = HuSprCreate(HuSprAnimReadFile(0x640067), 0x64, 0);
    HuSprGrpMemberSet(var_r29, 0, var_r30);
    var_r30 = HuSprCreate(HuSprAnimReadFile(0x640069), 0x64, 0);
    HuSprGrpMemberSet(var_r29, 2, var_r30);
    for (var_r31 = 0; var_r31 < 8; var_r31++) {
        exTopOrigFace[var_r31] = HuSprAnimReadFile(var_r31 + 0x64006B);
        var_r30 = HuSprCreate(exTopOrigFace[var_r31], 0x5A, 0);
        HuSprGrpMemberSet(var_r29, var_r31 + 4, var_r30);
    }
    var_r28 = HuSprAnimReadFile(0x640079);
    var_r27 = HuSprAnimReadFile(0x64007A);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        var_r30 = HuSprCreate(var_r28, 0x50, 0);
        HuSprGrpMemberSet(var_r29, var_r31 + 0x12, var_r30);
        var_r30 = HuSprCreate(var_r27, 0x50, 0);
        HuSprGrpMemberSet(var_r29, var_r31 + 0x16, var_r30);
    }
    var_r30 = HuSprCreate(HuSprAnimReadFile(0x64007B), 0x46, 0);
    HuSprGrpMemberSet(var_r29, 0x1A, var_r30);
    fn_1_1A5A4(0);
    fn_1_1AEFC(0);
}

void fn_1_1A5A4(s32 arg0)
{
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;
    s32 var_r25;
    s32 var_r24;
    s32 var_r23;
    s32 var_r22;

    var_r30 = lbl_1_bss_63C[2];
    for (var_r31 = 0; var_r31 < 0x1B; var_r31++) {
        HuSprAttrSet(var_r30, var_r31, 4);
    }
    for (var_r31 = 0; var_r31 < 8; var_r31++) {
        if (exTopOrigFace[var_r31] != NULL) {
            ExSelAnimSwap(var_r30, var_r31 + 4, exTopOrigFace[var_r31]);
        }
    }
    switch (arg0) {
        case 0:
            HuSprAttrReset(var_r30, 2, 4);
            for (var_r31 = 0; var_r31 < 4; var_r31++) {
                ANIMDATA *face = ExSelPlayerFaceGet(var_r31);
                var_r28 = GWPlayerCfg[var_r31].character;
                var_r25 = GWPlayerCfg[var_r31].diff;
                if (face != NULL) {
                    ExSelAnimSwap(var_r30, var_r28 + 4, face);
                }
                HuSprAttrReset(var_r30, var_r28 + 4, 4);
                HuSprPosSet(var_r30, var_r28 + 4, lbl_1_data_724[var_r31][0], lbl_1_data_724[var_r31][1]);
                if (GWPlayerCfg[var_r31].iscom != 0) {
                    HuSprAttrReset(var_r30, var_r31 + 0x16, 4);
                    HuSprBankSet(var_r30, var_r31 + 0x16, var_r25);
                    HuSprPosSet(var_r30, var_r31 + 0x16, lbl_1_data_724[var_r31][0], lbl_1_data_724[var_r31][1] + 0x14);
                }
                else {
                    HuSprAttrReset(var_r30, var_r31 + 0x12, 4);
                    HuSprBankSet(var_r30, var_r31 + 0x12, var_r31);
                    HuSprPosSet(var_r30, var_r31 + 0x12, lbl_1_data_724[var_r31][0], lbl_1_data_724[var_r31][1] + 0x14);
                }
            }
            break;
        case 1:
            HuSprAttrReset(var_r30, 0, 4);
            var_r27 = GWPlayerCfg->character;
            var_r24 = GWPlayerCfg->diff;
            {
                ANIMDATA *face = ExSelPlayerFaceGet(0);
                if (face != NULL) {
                    ExSelAnimSwap(var_r30, var_r27 + 4, face);
                }
            }
            HuSprAttrReset(var_r30, var_r27 + 4, 4);
            HuSprPosSet(var_r30, var_r27 + 4, 0.0f, lbl_1_data_744[1]);
            if (GWPlayerCfg->iscom != 0) {
                HuSprAttrReset(var_r30, 0x16, 4);
                HuSprBankSet(var_r30, 0x16, var_r24);
                HuSprPosSet(var_r30, 0x16, 0.0f, lbl_1_data_744[1] + 0x14);
            }
            else {
                HuSprAttrReset(var_r30, 0x12, 4);
                HuSprBankSet(var_r30, 0x12, 0);
                HuSprPosSet(var_r30, 0x12, 0.0f, lbl_1_data_744[1] + 0x14);
            }
            break;
        case 2:
            HuSprAttrReset(var_r30, 1, 4);
            for (var_r31 = 0; var_r31 < 2; var_r31++) {
                ANIMDATA *face = ExSelPlayerFaceGet(var_r31);
                var_r26 = GWPlayerCfg[var_r31].character;
                var_r23 = GWPlayerCfg[var_r31].diff;
                if (face != NULL) {
                    ExSelAnimSwap(var_r30, var_r26 + 4, face);
                }
                HuSprAttrReset(var_r30, var_r26 + 4, 4);
                HuSprPosSet(var_r30, var_r26 + 4, lbl_1_data_74C[var_r31][0], lbl_1_data_74C[var_r31][1]);
                if (GWPlayerCfg[var_r31].iscom != 0) {
                    HuSprAttrReset(var_r30, var_r31 + 0x16, 4);
                    HuSprBankSet(var_r30, var_r31 + 0x16, var_r23);
                    HuSprPosSet(var_r30, var_r31 + 0x16, lbl_1_data_74C[var_r31][0], lbl_1_data_74C[var_r31][1] + 0x19);
                }
                else {
                    HuSprAttrReset(var_r30, var_r31 + 0x12, 4);
                    HuSprBankSet(var_r30, var_r31 + 0x12, var_r31);
                    HuSprPosSet(var_r30, var_r31 + 0x12, lbl_1_data_74C[var_r31][0], lbl_1_data_74C[var_r31][1] + 0x19);
                }
            }
            break;
        case 3:
            HuSprAttrReset(var_r30, 1, 4);
            for (var_r31 = 0; var_r31 < 4; var_r31++) {
                var_r29 = GWPlayerCfg[var_r31].character;
                var_r22 = GWPlayerCfg[var_r31].diff;
                var_r29 = fn_1_1B42C(var_r29);
                HuSprAttrReset(var_r30, var_r29 + 4, 4);
                HuSprPosSet(var_r30, var_r29 + 4, lbl_1_data_75C[var_r31][0], lbl_1_data_75C[var_r31][1]);
                if (GWPlayerCfg[var_r31].iscom != 0) {
                    HuSprAttrReset(var_r30, var_r31 + 0x16, 4);
                    HuSprBankSet(var_r30, var_r31 + 0x16, var_r22);
                    HuSprPosSet(var_r30, var_r31 + 0x16, lbl_1_data_75C[var_r31][0], lbl_1_data_75C[var_r31][1] + 0x19);
                }
                else {
                    HuSprAttrReset(var_r30, var_r31 + 0x12, 4);
                    HuSprBankSet(var_r30, var_r31 + 0x12, var_r31);
                    HuSprPosSet(var_r30, var_r31 + 0x12, lbl_1_data_75C[var_r31][0], lbl_1_data_75C[var_r31][1] + 0x19);
                }
            }
            HuSprAttrReset(var_r30, 0x1A, 4);
            break;
    }
    HuSprGrpPosSet(var_r30, 112.0f, -428.0f);
}

void fn_1_1AEFC(s32 arg0)
{
    s32 var_r31;
    s32 var_r30;

    var_r30 = lbl_1_bss_63C[2];
    for (var_r31 = 0; var_r31 < 0x1B; var_r31++) {
        HuSprAttrSet(var_r30, var_r31, 4);
    }
    HuSprGrpPosSet(var_r30, 112.0f, -428.0f);
}

void fn_1_1AF78(s32 arg0)
{
    float var_f31;
    s32 var_r31;
    s32 var_r30;

    var_r30 = lbl_1_bss_63C[2];
    fn_1_1A5A4(arg0);
    for (var_r31 = 0; var_r31 <= 0x3C; var_r31++) {
        fn_1_1B7D0(1);
        if (var_r31 <= 0x32) {
            var_f31 = fn_1_1B64C(-500.0f, 10.0f, var_r31, 50.0f);
        }
        else {
            var_f31 = fn_1_1B574(10.0f, 0.0f, var_r31 - 0x32, 10.0f);
        }
        HuSprGrpPosSet(var_r30, 112.0f, 72.0f + var_f31);
    }
    HuSprGrpPosSet(var_r30, 112.0f, 72.0f);
}

void fn_1_1B0DC(s32 arg0)
{
    float var_f31;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    var_r29 = lbl_1_bss_63C[2];
    for (var_r31 = 0; var_r31 <= 0x3C; var_r31++) {
        fn_1_1B7D0(1);
        if (var_r31 <= 0xA) {
            var_f31 = fn_1_1B64C(0.0f, 10.0f, var_r31, 10.0f);
        }
        else {
            var_f31 = fn_1_1B574(10.0f, -500.0f, var_r31 - 0xA, 50.0f);
        }
        HuSprGrpPosSet(var_r29, 112.0f, 72.0f + var_f31);
    }
    HuSprGrpPosSet(var_r29, 112.0f, -428.0f);
    var_r28 = lbl_1_bss_63C[2];
    for (var_r30 = 0; var_r30 < 0x1B; var_r30++) {
        HuSprAttrSet(var_r28, var_r30, 4);
    }
    HuSprGrpPosSet(var_r28, 112.0f, -428.0f);
}

void fn_1_1B294(void)
{
    omObjData *var_r31;

    var_r31 = NULL;
    var_r31 = omAddObjEx(lbl_1_bss_440, 0x1000, 8, 8, -1, NULL);
    lbl_1_bss_5DC.unk_00 = var_r31;
    lbl_1_bss_5DC.unk_04 = NULL;
    while (TRUE) {
        HuPrcVSleep();
        if (lbl_1_bss_5DC.unk_04 == NULL) {
            continue;
        }
        lbl_1_bss_5DC.unk_04(lbl_1_bss_5DC.unk_00, &lbl_1_bss_5DC);
    }
}

void fn_1_1B338(void)
{
    s32 var_r31;
    omObjData *var_r30;

    var_r31 = lbl_1_bss_448[0];
    lbl_1_bss_448[0] = var_r31 + 1;
    var_r30 = NULL;
    var_r30 = omAddObjEx(lbl_1_bss_440, 0x1000, 8, 8, -1, NULL);
    lbl_1_bss_45C[var_r31].unk_00 = var_r30;
    lbl_1_bss_45C[var_r31].unk_04 = NULL;

    while (TRUE) {
        HuPrcVSleep();
        if (lbl_1_bss_45C[var_r31].unk_04 == NULL) {
            continue;
        }
        lbl_1_bss_45C[var_r31].unk_04(lbl_1_bss_45C[var_r31].unk_00, &lbl_1_bss_45C[var_r31]);
    }
}

s32 fn_1_1B42C(s32 arg0)
{
    s32 var_r31;

    switch (arg0) {
        case 9:
            var_r31 = 8;
            break;
        case 10:
            var_r31 = 9;
            break;
        case 11:
            var_r31 = 0xA;
            break;
        case 12:
            var_r31 = 0xB;
            break;
        case 13:
            var_r31 = 0xC;
            break;
        case 8:
            var_r31 = 0xD;
            break;
        default:
            var_r31 = -1;
            break;
    }
    return var_r31;
}

s32 fn_1_1B4AC(s32 arg0)
{
    s32 var_r31;

    switch (arg0) {
        case 8:
            var_r31 = 9;
            break;
        case 9:
            var_r31 = 0xA;
            break;
        case 10:
            var_r31 = 0xB;
            break;
        case 11:
            var_r31 = 0xC;
            break;
        case 12:
            var_r31 = 0xD;
            break;
        case 13:
            var_r31 = 8;
            break;
        default:
            var_r31 = -1;
            break;
    }
    return var_r31;
}

float fn_1_1B52C(float arg8, float arg9, float argA, float argB)
{
    if (argB <= argA) {
        return arg9;
    }
    return arg8 + ((argA / argB) * (arg9 - arg8));
}

float fn_1_1B554(float arg0, float arg1, float arg2)
{
    return (arg1 + (arg0 * (arg2 - 1.0f))) / arg2;
}

float fn_1_1B574(float arg0, float arg1, float arg2, float arg3)
{
    if (arg2 >= arg3) {
        return arg1;
    }
    return arg0 + ((arg1 - arg0) * (1.0 - cosd(((90.0f / arg3) * arg2))));
}

float fn_1_1B64C(float arg0, float arg1, float arg2, float arg3)
{
    if (arg2 >= arg3) {
        return arg1;
    }
    return arg0 + ((arg1 - arg0) * sind(((90.0f / arg3) * arg2)));
}

float fn_1_1B714(float arg8, float arg9, float argA, float argB)
{
    if (argA >= argB) {
        return arg8;
    }
    return arg8 + ((arg9 - arg8) * sind(((360.0f / argB) * argA)));
}

void fn_1_1B7D0(s32 arg0)
{
    if (arg0 <= 1) {
        HuPrcVSleep();
        return;
    }
    HuPrcSleep(arg0);
}

void fn_1_1B810(void)
{
    HuWinInit(1);
}

void fn_1_1B834(void)
{
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    if (lbl_1_data_77C == -1) {
        var_r31 = 0x1C9;
        var_r30 = 0x44;
        var_r29 = 1.0f + ((576.0f - var_r31) / 2);
        var_r28 = 445.0f - var_r30;
        lbl_1_data_77C = HuWinExCreateStyled(var_r29, var_r28, var_r31, var_r30, -1, 1);
        winData[lbl_1_data_77C].active_pad = 1;
        HuWinMesPalSet(lbl_1_data_77C, 7, 0, 0, 0);
        HuWinExAnimIn(lbl_1_data_77C);
    }
}

void fn_1_1B9F4(void)
{
    if (lbl_1_data_77C != -1) {
        HuWinMesSet(lbl_1_data_77C, MAKE_MESSID(0x25, 0x04));
        HuWinExAnimOut(lbl_1_data_77C);
        HuWinExCleanup(lbl_1_data_77C);
        lbl_1_data_77C = -1;
    }
}

void fn_1_1BA78(u32 arg0, s32 arg1, s32 arg2)
{
    if (lbl_1_data_77C != -1) {
        if (arg2 == 1) {
            HuWinMesSpeedSet(lbl_1_data_77C, 0);
        }
        else {
            HuWinMesSpeedSet(lbl_1_data_77C, 1);
        }
        HuWinMesSet(lbl_1_data_77C, arg0);
        if (arg1 <= 0) {
            HuWinMesWait(lbl_1_data_77C);
            return;
        }
        if (arg1 <= 1) {
            HuPrcVSleep();
            return;
        }
        HuPrcSleep(arg1);
    }
}

// TODO PC this function can get both a ptr and a message id
void fn_1_1BB4C(u32 arg0, s32 arg1)
{
    if (lbl_1_data_77C != -1) {
        HuWinInsertMesSet(lbl_1_data_77C, arg0, arg1);
    }
}

s32 fn_1_1BBA4(s32 arg0)
{
    float spC[2];
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;

    HuWinMesMaxSizeGet(1, spC, 0x1E0035);
    var_r30 = spC[0];
    var_r29 = spC[1];
    var_r27 = 0x22C - var_r30;
    var_r26 = 0x1BD - var_r29;
    var_r31 = HuWinExCreateStyled(var_r27, var_r26, var_r30, var_r29, -1, 1);
    winData[var_r31].active_pad = 1;
    HuWinMesPalSet(var_r31, 7, 0, 0, 0);
    HuWinExAnimIn(var_r31);
    HuWinMesSpeedSet(var_r31, 0);
    HuWinMesSet(var_r31, 0x1E0035);
    var_r28 = HuWinChoiceGet(var_r31, arg0);
    HuWinMesSet(var_r31, MAKE_MESSID(0x25, 0x4));
    HuWinExAnimOut(var_r31);
    HuWinExCleanup(var_r31);
    return var_r28;
}

void fn_1_1BD00(u32 arg0, s32 arg1)
{
    float spC[2];
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    HuWinMesMaxSizeGet(1, spC, arg0);
    var_r29 = spC[0];
    var_r31 = spC[1];
    var_r28 = (0x240 - var_r29) / 2.0f;
    if (arg1 == 1) {
        var_r30 = 0x1BD - var_r31;
    }
    else {
        var_r30 = 0x181 - var_r31;
    }
    if (lbl_1_data_780[0] != -1) {
        fn_1_1C120();
        lbl_1_data_780[0] = HuWinExCreateStyled(var_r28, var_r30, var_r29, var_r31, -1, 1);
    }
    else {
        lbl_1_data_780[0] = HuWinExCreateStyled(var_r28, var_r30, var_r29, var_r31, -1, 1);
    }
    HuWinBGTPLvlSet(lbl_1_data_780[0], 0.0f);
    HuWinDispOn(lbl_1_data_780[0]);
    HuWinMesSet(lbl_1_data_780[0], arg0);
    HuWinMesSpeedSet(lbl_1_data_780[0], 0);
}

void fn_1_1BF1C(u32 arg0)
{
    float sp8[2];
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    HuWinMesMaxSizeGet(1, sp8, arg0);
    var_r30 = sp8[0];
    var_r31 = sp8[1];
    var_r28 = (0x240 - var_r30) / 2.0f;
    var_r29 = 0x181 - var_r31;
    if (lbl_1_data_780[0] != -1) {
        fn_1_1C120();
        lbl_1_data_780[0] = HuWinExCreateStyled(var_r28, var_r29, var_r30, var_r31, -1, 1);
    }
    else {
        lbl_1_data_780[0] = HuWinExCreateStyled(var_r28, var_r29, var_r30, var_r31, -1, 1);
    }
    HuWinBGTPLvlSet(lbl_1_data_780[0], 0.0f);
    HuWinDispOn(lbl_1_data_780[0]);
    HuWinMesSet(lbl_1_data_780[0], arg0);
    HuWinMesSpeedSet(lbl_1_data_780[0], 0);
}

void fn_1_1C120(void)
{
    if (lbl_1_data_780[0] != -1) {
        HuWinExCleanup(lbl_1_data_780[0]);
        lbl_1_data_780[0] = -1;
    }
}

void fn_1_1C174(void)
{
    s32 var_r30;
    s32 var_r31;

    var_r30 = lbl_1_bss_63C[1];
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        if (lbl_1_bss_45C[var_r31].unk_08 == 1) {
            HuSprBankSet(var_r30, EXSEL_SPR(lbl_1_bss_45C[var_r31].unk_5C), 1);
            HuSprBankSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x1E, 1);
            HuSprBankSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x22, 1);
            HuSprAttrReset(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x1E, 4);
            HuSprAttrReset(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x22, 4);
            HuSprPosSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x1E, ExSelPosX(lbl_1_bss_45C[var_r31].unk_5C),
                ExSelPosY(lbl_1_bss_45C[var_r31].unk_5C));
            HuSprPosSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x22, ExSelPosX(lbl_1_bss_45C[var_r31].unk_5C),
                ExSelPosY(lbl_1_bss_45C[var_r31].unk_5C));
        }
        else {
            lbl_1_bss_45C[var_r31].unk_5C = 0;
        }
    }
}

void fn_1_1C478(void)
{
    s32 var_r30;
    s32 var_r31;

    var_r30 = lbl_1_bss_63C[1];
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        if (lbl_1_bss_45C[var_r31].unk_08 == 1) {
            HuSprBankSet(var_r30, EXSEL_SPR(lbl_1_bss_45C[var_r31].unk_5C), 1);
            HuSprBankSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x1E, 1);
            HuSprBankSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x22, 1);
            HuSprAttrReset(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x1E, 4);
            HuSprAttrReset(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x22, 4);
            HuSprPosSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x1E, ExSelPosX(lbl_1_bss_45C[var_r31].unk_5C),
                ExSelPosY(lbl_1_bss_45C[var_r31].unk_5C));
            HuSprPosSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x22, ExSelPosX(lbl_1_bss_45C[var_r31].unk_5C),
                ExSelPosY(lbl_1_bss_45C[var_r31].unk_5C));
        }
        else {
            lbl_1_bss_45C[var_r31].unk_5C = 0;
        }
    }
}

void fn_1_1C77C(void)
{
    s32 var_r29;
    s32 var_r30;
    s32 var_r31;

    var_r30 = lbl_1_bss_63C[1];
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        if (lbl_1_bss_45C[var_r31].unk_08 == 1) {
            if (lbl_1_bss_45C[var_r31].unk_5C <= 5) {
                var_r29 = lbl_1_bss_45C[var_r31].unk_5C - 1;
            }
            else if (lbl_1_bss_45C[var_r31].unk_5C <= 0xB) {
                var_r29 = lbl_1_bss_45C[var_r31].unk_5C - 3;
            }
            else {
                var_r29 = lbl_1_bss_45C[var_r31].unk_5C - 4;
            }
            HuSprBankSet(var_r30, var_r29 + 2, 1);
            HuSprBankSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x1E, 1);
            HuSprBankSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x22, 1);
            HuSprAttrReset(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x1E, 4);
            HuSprAttrReset(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x22, 4);
            HuSprPosSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x1E, lbl_1_data_694[lbl_1_bss_45C[var_r31].unk_5C][0],
                lbl_1_data_694[lbl_1_bss_45C[var_r31].unk_5C][1]);
            HuSprPosSet(var_r30, lbl_1_bss_45C[var_r31].unk_48 + 0x22, lbl_1_data_694[lbl_1_bss_45C[var_r31].unk_5C][0],
                lbl_1_data_694[lbl_1_bss_45C[var_r31].unk_5C][1]);
        }
        else {
            lbl_1_bss_45C[var_r31].unk_5C = 1;
        }
    }
}

void fn_1_1CABC(s32 arg0)
{
    s32 sp8[] = { 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73, 0x74, 0x39, 0x40, 0x4B, 0x46, 0x3E, 0x3A };

    if ((arg0 < 0) || (arg0 > 0xD)) {
        return;
    }
    HuAudFXPlay(sp8[arg0]);
}
