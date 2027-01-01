#include "game/object.h"
#include "game/gamework_data.h"
#include "game/gamework.h"
#include "game/minigame_seq.h"
#include "game/wipe.h"
#include "game/audio.h"
#include "game/hu3d.h"
#include "ext_math.h"
#include "game/frand.h"
#include "game/pad.h"
#include "game/bowser_mode.h"
#include "game/data.h"

#include "REL/m407dll.h"

typedef struct unkDominationData5 {
/* 0x00 */ u32 unk_00;
/* 0x04 */ s16 unk_04;
/* 0x06 */ s16 unk_06;
/* 0x08 */ s16 unk_08;
/* 0x0A */ char unk_0A[6];
/* 0x10 */ s16 unk_10;
/* 0x12 */ char unk_12[10];
/* 0x1C */ s16 unk_1C[4];
/* 0x24 */ s16 unk_24;
/* 0x26 */ char unk_26[2];
/* 0x28 */ Vec unk_28;
/* 0x34 */ Vec unk_34;
/* 0x40 */ f32 unk_40;
/* 0x44 */ s32 unk_44;
} unkDominationData5; //sizeof 0x48

//function signatures
void fn_1_4B7C(void);
void fn_1_4C3C(s32);
void fn_1_4C6C(omObjData*);
void fn_1_4D0C(void);
void fn_1_4D54(void);
void fn_1_4E8C(void);
void fn_1_4FAC(void);
void fn_1_50E8(void);
void fn_1_51E4(void);
void fn_1_52AC(void);
void fn_1_53B8(void);
void fn_1_5574(void);
void fn_1_5630(void);
s16 fn_1_5804(void); 
void fn_1_5A80(void);
void fn_1_5BB0(void);
static void M407BowserSetup(void);
static void M407Flush(void);
static s16 M407Result(void);
static void M407BowserMotion(s32 n);
static void M407BowserEnd(s32 step);
static s32 m407Win;

//bss
Process* lbl_1_bss_3980;
omObjData* lbl_1_bss_397C;
s16 lbl_1_bss_3978;

//data
VoidFuncs lbl_1_data_2A8[] = {
    fn_1_4D0C,
    fn_1_4D54,
    fn_1_4E8C,
    fn_1_4FAC,
    fn_1_50E8,
    fn_1_51E4,
    fn_1_52AC,
    fn_1_53B8,
    fn_1_5574,
    fn_1_5630,
    fn_1_5A80,
    fn_1_5BB0,
    fn_1_4B7C
};

f32 lbl_1_data_2DC[4] = {850.0f, 900.0f, 1300.0f, 1500.0f};
Vec lbl_1_data_2EC = {540.0f, 0.0f, 10000.0f};
Vec lbl_1_data_2F8 = {-50.0f, -360.0f, 0.0f};
f32 lbl_1_data_304 = 2670.0f;
Vec lbl_1_data_308 = {437.0f, 0.0f, 5000.0f};
Vec lbl_1_data_314 = {-50.0f, -360.0f, 0.0f};
f32 lbl_1_data_320 = 2290.0f;
Vec lbl_1_data_324 = {0.0f, 0.0f, 100.0f};
Vec lbl_1_data_330 = {-45.0f, -540.0f, 0.0f};
f32 lbl_1_data_33C = 1910.0f;
Vec lbl_1_data_340 = {0.0f, 0.0f, 100.0f};
Vec lbl_1_data_34C = {-53.0f, -680.0f, 0.0f};
f32 lbl_1_data_358 = 1900.0f;

void fn_1_4980(Process* arg0) {
    s32 i;
    unkDominationData5* temp_r31;

    lbl_1_bss_3980 = arg0;
    lbl_1_bss_397C = omAddObjEx(lbl_1_bss_3980, 0x40, 0, 0, 0, fn_1_4C6C);
    lbl_1_bss_397C->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(unkDominationData5), MEMORY_DEFAULT_NUM);
    temp_r31 = lbl_1_bss_397C->data;
    Hu3DShadowCreate(45.0f, 10.0f, 10000.0f);
    Hu3DShadowTPLvlSet(0.6f);
    fn_1_1B1C(lbl_1_bss_3980);
    lbl_1_bss_3978 = GWMGRecordGet(1);
    
    if (lbl_1_bss_3978 == 0) {
        lbl_1_bss_3978 = 0x96;
    }
    
    fn_1_14F0(lbl_1_bss_3980, lbl_1_bss_3978);
    fn_1_F4(lbl_1_bss_3980);
    fn_1_2354(lbl_1_bss_3980);
    fn_1_3AC8(lbl_1_bss_3980);
    fn_1_41CC(lbl_1_bss_3980);
    fn_1_5C5C(lbl_1_bss_3980, lbl_1_bss_3978);
    m407Win = 0;
    if (m407Bowser) {
        M407BowserSetup();
    }
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 60);
    temp_r31->unk_06 = -1;
    temp_r31->unk_08 = -1;
    temp_r31->unk_24 = 0;
    
    for (i = 0; i < ARRAY_COUNT(temp_r31->unk_1C); i++) {
        temp_r31->unk_1C[i] = -1;
    }
    
    fn_1_5F40(0);
    fn_1_4C3C(0);
}

void fn_1_4B7C(void) {
    unkDominationData5* temp_r31;

    temp_r31 = lbl_1_bss_397C->data;
    if (temp_r31->unk_04 == 0) {
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
        temp_r31->unk_04++;
    }
    if (WipeStatGet() == 0) {
        if (m407Bowser) {
            BowserModePadLive(0);
        }
        HuAudFadeOut(100);
        
        if (temp_r31->unk_06 != -1) {
            MGSeqKill(temp_r31->unk_06);
        }
        
        if (temp_r31->unk_08 != -1) {
            MGSeqKill(temp_r31->unk_08);
        }
        
        fn_1_194();
        fn_1_1CA8();
        fn_1_15D8();
        fn_1_3B68();
        fn_1_44F4();
        fn_1_5ECC();
        omOvlReturnEx(1, 1);
    }
}

void fn_1_4C3C(s32 arg0) {
    unkDominationData5* temp_r31;

    temp_r31 = lbl_1_bss_397C->data;
    temp_r31->unk_00 = arg0;
    temp_r31->unk_04 = 0;
}

void fn_1_4C6C(omObjData* obj) {
    unkDominationData5* temp_r30;
    
    temp_r30 = lbl_1_bss_397C->data;
    lbl_1_data_2A8[temp_r30->unk_00]();

    if (omSysExitReq != 0) {
        fn_1_4C3C(12);
        omSysExitReq = 0;
    }
}

void fn_1_4D0C(void) {
    unkDominationData5* sp8;

    sp8 = lbl_1_bss_397C->data;
    fn_1_4C3C(1);
}

void fn_1_4D54(void) {
    unkDominationData5* temp_r31;

    temp_r31 = lbl_1_bss_397C->data;
    switch (temp_r31->unk_04) {
    case 0:
        HuAudFXPlay(0x545);
        fn_1_1DB0(&lbl_1_data_2EC, &lbl_1_data_2F8, &lbl_1_data_304, 0, 0);
        temp_r31->unk_04 = 1;
        break;
    case 1:
        fn_1_1DB0(&lbl_1_data_308, &lbl_1_data_314, &lbl_1_data_320, 0x64, 1);
        temp_r31->unk_04 = 2;
        break;
    case 2:
        if (fn_1_1D88() == 0) {
            fn_1_1DB0(&lbl_1_data_324, &lbl_1_data_330, &lbl_1_data_33C, 0x6E, 2);
            temp_r31->unk_04 = 3;
        case 3:
            if (fn_1_1D88() == 0) {
                fn_1_4C3C(2);
                return;
            }
        }
    }
}

void fn_1_4E8C(void) {
    s32 i;
    unkDominationData5* temp_r31;

    temp_r31 = lbl_1_bss_397C->data;
    if (temp_r31->unk_06 == -1) {
        temp_r31->unk_06 = MGSeqStartCreate();
        temp_r31->unk_44 = HuAudSeqPlay(0x46);
        fn_1_2564();
        for (i = 0; i < 4; i++) {
            fn_1_568(i, 1, 0x3C);
        }
    }
    if (MGSeqStatGet(temp_r31->unk_06) == 0) {
        MGSeqKill(temp_r31->unk_06);
        temp_r31->unk_06 = -1;
        temp_r31->unk_10 = REFRESH_RATE*10;
        temp_r31->unk_08 = MGSeqTimerCreate(temp_r31->unk_10 / REFRESH_RATE);
        fn_1_1E4();
        fn_1_4C3C(3);
    }
}

void fn_1_4FAC(void) {
    unkDominationData5* temp_r31;
    
    temp_r31 = lbl_1_bss_397C->data;
    if (temp_r31->unk_10 > 0) {
        if ((--temp_r31->unk_10 % REFRESH_RATE) == 0) {
            MGSeqParamSet(temp_r31->unk_08, 1, (temp_r31->unk_10 / REFRESH_RATE));
        }
        return;
    }
    
    MGSeqParamSet(temp_r31->unk_08, 2, -1);
    temp_r31->unk_08 = -1;
    HuAudSeqFadeOut(temp_r31->unk_44, 0x64);
    fn_1_238();
    if (m407Bowser) {
        M407Flush(); /* Whomps from a pound still in the air */
    }
    fn_1_5804();
    
    if (temp_r31->unk_24 > 0 || m407Win == 2) {
        fn_1_4C3C(4);
        return;
    }

    fn_1_4C3C(6);
}

void fn_1_50E8(void) {
    unkDominationData5* temp_r31;

    temp_r31 = lbl_1_bss_397C->data;
    switch (temp_r31->unk_04++) {
    case 0xA:
        fn_1_1DB0(&lbl_1_data_340, &lbl_1_data_34C, &lbl_1_data_358, 0xB4, 4);
        return;
    case 0x32:
        fn_1_28C();
        return;
    case 0x78:
        fn_1_2E0();
        M407BowserEnd(1); /* v17z50: Bowser hops up with the heroes */
        return;
    case 0x9A:
        fn_1_334();
        M407BowserEnd(2); /* v17z50: and shoves his first Whomp over */
        return;
    case 0xBE:
        temp_r31->unk_44 = HuAudSeqPlay(0x3A);
        fn_1_25C0();
        fn_1_4C3C(5);
        return;
    }
}

void fn_1_51E4(void) {
    Vec sp8;
    unkDominationData5* temp_r30;

    temp_r30 = lbl_1_bss_397C->data;
    if ((temp_r30->unk_04++ >= 15) || (fn_1_2880() != 0)) {
        if (fn_1_2880() == 0) {
            fn_1_1CD4(&sp8.z, &sp8.y, &sp8.x);
            sp8.x += 33.5f;
            fn_1_1CAC(sp8.z, sp8.y, sp8.x);
            return;
        }
        fn_1_4C3C(6);
    }
}

void fn_1_52AC(void) {
    unkDominationData5* temp_r31;

    temp_r31 = lbl_1_bss_397C->data;
    if (temp_r31->unk_04 == 0) {
        temp_r31->unk_06 = MGSeqFinishCreate();
        temp_r31->unk_04++;
        HuAudSeqFadeOut(temp_r31->unk_44, 100);
    }
    if (MGSeqStatGet(temp_r31->unk_06) == 0) {
        MGSeqKill(temp_r31->unk_06);
        temp_r31->unk_06 = -1;

        if (temp_r31->unk_08 != 0) {
            MGSeqKill(temp_r31->unk_08);
            temp_r31->unk_08 = -1;
        }
        
        if (temp_r31->unk_24 > 0 || m407Win == 2) {
            fn_1_4C3C(7);
            return;
        }
        fn_1_4C3C(10);
    }
}

void fn_1_53B8(void) {
    s32 i;
    unkDominationData5* temp_r31;
    
    temp_r31 = lbl_1_bss_397C->data;
    if (temp_r31->unk_04 == 0) {
        fn_1_1DB0(&temp_r31->unk_28, &temp_r31->unk_34, &temp_r31->unk_40, 60, 4);
        temp_r31->unk_04++;
        for (i = 0; i < 4; i++) {
            if ((fn_1_508(i) == 0) && (fn_1_28B8(i) >= 100)) {
                GWGameStat.present[56] = 1;
            }
        }
    }

    if (temp_r31->unk_04 == 40) {
        fn_1_404();
        for (i = 0; i < temp_r31->unk_24; i++) {
            fn_1_2770(temp_r31->unk_1C[i]);
            fn_1_568(temp_r31->unk_1C[i], 2, 60);
        }
        if (m407Win == 2) {
            fn_1_2770(4); /* Bowser's lane gets the top Whomp */
            M407BowserEnd(3); /* v17z50: he rides it up in his win pose */
        }
        else if (m407Bowser) {
            M407BowserEnd(4); /* v17z50: lose pose */
        }
    }

    if (temp_r31->unk_04 == 70) {
       for (i = 0; i < temp_r31->unk_24; i++) {
            if (!m407Bowser && !(fn_1_508(temp_r31->unk_1C[i])) && (lbl_1_bss_3978 < fn_1_28D4())) {
                fn_1_4C3C(8);
                return;
            }
        }
        fn_1_4C3C(9);
    } else {
        temp_r31->unk_04++;
    }
}

void fn_1_5574(void) {
    unkDominationData5* temp_r31;
    
    temp_r31 = lbl_1_bss_397C->data;
    if (temp_r31->unk_04 == 0) {
        GWMGRecordSet(1, fn_1_28D4());
        temp_r31->unk_06 = MGSeqRecordCreate(fn_1_28D4());
        fn_1_5F40(1);
        temp_r31->unk_04++;
        return;
    }
    if (MGSeqStatGet(temp_r31->unk_06) == 0) {
        fn_1_4C3C(9);
    }
}

void fn_1_5630(void) {
    unkDominationData5* temp_r31;
    s32 i;

    temp_r31 = lbl_1_bss_397C->data;
    if (temp_r31->unk_04 == 0) {
        for (i = 0; i < 4; i++) {
            if (fn_1_53C(i) == 0) {
                return;
            }
        }
        if (m407Bowser && m407Win == 2) {
            temp_r31->unk_06 = MGSeqCreate(5, 3, 8, -1, -1, -1); /* Bowser Wins */
            HuAudSStreamPlay(4);
        } else if (m407Bowser) {
            temp_r31->unk_06 = MGSeqCreate(5, 3, fn_1_4C0(0), fn_1_4C0(1), fn_1_4C0(2), fn_1_4C0(3));
            for (i = 0; i < 4; i++) {
                fn_1_3C4(i);
                GWPlayerCoinWinAdd(i, 10);
            }
            HuAudSStreamPlay(1);
        } else if (temp_r31->unk_24 == 0) {
            temp_r31->unk_06 = MGSeqDrawCreate();
            HuAudSStreamPlay(4);
        } else {
            temp_r31->unk_06 = MGSeqWinCreate(fn_1_4C0(temp_r31->unk_1C[0]), fn_1_4C0(temp_r31->unk_1C[1]), fn_1_4C0(temp_r31->unk_1C[2]), fn_1_4C0(temp_r31->unk_1C[3]));
            for (i = 0; i < ARRAY_COUNT(temp_r31->unk_1C); i++) {
                if (temp_r31->unk_1C[i] != -1) {
                    fn_1_3C4(temp_r31->unk_1C[i]);
                    GWPlayerCoinWinAdd(temp_r31->unk_1C[i], 10);
                }
            }
            HuAudSStreamPlay(1);
        }
        
    }
    if (temp_r31->unk_04++ >= 210) {
        MGSeqKill(temp_r31->unk_06);
        temp_r31->unk_06 = -1;
        fn_1_4C3C(12);
    }
}

s16 fn_1_5804(void) {
    f32 var_f31;
    f32 var_f30;
    s16 temp_r28;
    s16 temp_r3;
    s16 var_r29;
    s32 i;
    s32 var_r27;
    s32 var_r26;
    s32 var_r30;
    unkDominationData5* temp_r31;

    var_r27 = 0;
    var_r26 = 0;
    temp_r31 = lbl_1_bss_397C->data;
    var_r29 = 0;
    if (m407Bowser) {
        return M407Result();
    }

    for (i = 0; i < 4; i++) {
        temp_r28 = fn_1_28B8(i);
        if (temp_r28 > var_r29) {
            var_r29 = temp_r28;
        }
    }

    for (i = 0; i < 4; i++) {
        temp_r28 = fn_1_28B8(i);
        if (var_r29 == temp_r28) {
            if (var_r29 > 0) {
                temp_r31->unk_1C[temp_r31->unk_24++] = i;
                fn_1_388(i, 1);
            }
            if (var_r27 == 0) {
                var_r27 = 1;
                var_f31 = 400.0f * i;
            } else {
                var_r26 = 1;
                var_f30 = 400.0f * i;
            }
        } else {
            fn_1_388(i, 2);
        }        
    }

    if (var_r26 == 0) {
        var_f30 = var_f31;
    }

    temp_r31->unk_28.x = (600.0f - (0.5f * (var_f30 + var_f31)));
    temp_r31->unk_28.y = 250.0f;
    temp_r31->unk_28.z = (200.0f * ((s16) var_r29 + 2));
    temp_r31->unk_34.x = -42.0f;
    temp_r31->unk_34.y = -720.0f;
    temp_r31->unk_34.z = 0.0f;
    temp_r31->unk_40 = lbl_1_data_2DC[(s32) ((var_f30 - var_f31) / 400.0f)];
    return var_r29;
}

void fn_1_5A80(void) {
    s32 sp20;
    s32 sp1C;
    Vec sp18 = {0.0f, 0.0f, -300.0f};
    Vec spC = {-40.0f, -720.0f, 0.0f};
    f32 sp8;
    s16 temp_r0;
    s16 temp_r3;
    unkDominationData5* temp_r31;

    sp8 = 1420.0f;
    temp_r31 = lbl_1_bss_397C->data;
    switch (temp_r31->unk_04++) {
    case 0:
        MGSeqKill(temp_r31->unk_08);
        temp_r31->unk_08 = -1;
        fn_1_1DB0(&sp18, &spC, &sp8, 0x78, 4);
        return;
    case 10:
        fn_1_5F40(0);
        fn_1_28C();
        return;
    case 120:
        fn_1_404();
        fn_1_4C3C(9);
        return;
        /* fallthrough */
    case 0x3C:
        break;
    }
    
}

void fn_1_5BB0(void) {
    unkDominationData5* temp_r31;

    temp_r31 = lbl_1_bss_397C->data;
    if (temp_r31->unk_04 == 0) {
        temp_r31->unk_06 = MGSeqDrawCreate();
        temp_r31->unk_04++;
    }
    if (MGSeqStatGet(temp_r31->unk_06) == 0) {
        MGSeqKill(temp_r31->unk_06);
        temp_r31->unk_06 = -1;
        fn_1_4C3C(12);
    }
}

/* ---- v17z35 Bowser Mode: Domination ----
 * Bowser has the middle lane (lane 4), 2 heroes on each side of him.
 * Every A press is counted; he does a full ground pound, and the Whomps
 * for all the presses since his last landing pop up together when he
 * lands. Heroes win if their Whomps together are at least 4 times his. */
#define M407_POUND_LEN 30   /* frames of one ground pound */
#define M407_POUND_LAND 25  /* he hits the ground on this frame */
#define M407_POUND_TOP 220.0f
#define M407_BOWSER_Z -330.0f
/* v17z50 (Kyle): Bowser is the Beach Volley Folly Bowser now (m433 extra
 * character 0, model DATADIR_M433 97), so the pound uses a real jump and
 * the end-of-game Whomp shove has its own swing. The m433 motions only fit
 * this model (not BKOOPA's skeleton). */
#define M407_BOWSER_SCALE 1.3f  /* guess: Fish n' Drips uses 1.45, GOOOOOOOAL!! 0.85 */
#define M407_BMOT_IDLE 0 /* m433 slot 0: idle, loops */
#define M407_BMOT_JUMP 1 /* m433 slot 12: the spike/block jump off both feet */
#define M407_BMOT_SWING 2 /* m433 slot 8: the spike, a big overarm swing */
#define M407_BMOT_WIN 3  /* m433 slot 15: match won */
#define M407_BMOT_LOSE 4 /* m433 slot 16: match lost */
#define M407_BMOT_MAX 5
/* m433's jump is about 1 s in the air; the pound lands after 25 frames */
#define M407_JUMP_SPEED 2.2f
#define M407_SWING_SPEED 1.4f
/* end of the game: hop with the heroes, then shove the first Whomp */
#define M407_HOP_LEN 22
#define M407_HOP_TOP 120.0f
#define M407_HOP_FWD 40.0f  /* heroes land about here, so he lines up with them */

s32 m407Bowser;
s32 m407Lanes = 4;
extern s32 lbl_1_data_198[];
void fn_1_26CC(u8 arg0);
void fn_1_4544(s32, s32, f32, f32, f32);
s16 fn_1_28E4(u8 arg0);
static const s32 m407BowserMotFile[M407_BMOT_MAX] = {
    DATA_MAKE_NUM(DATADIR_M433, 0x67), DATA_MAKE_NUM(DATADIR_M433, 0xAF), DATA_MAKE_NUM(DATADIR_M433, 0x97),
    DATA_MAKE_NUM(DATADIR_M433, 0xBB), DATA_MAKE_NUM(DATADIR_M433, 0xC7),
};
static OMOBJ *m407BowserObj;
static s16 m407BowserMdl = -1;
static s16 m407PadMdl = -1;
static s16 m407BowserMot[M407_BMOT_MAX];
static s32 m407MotCur;
static s32 m407Pound;   /* frames into a pound, 0 = standing */
static s32 m407Again;   /* still mashing: pound again after landing */
static s32 m407Pend;    /* presses whose Whomps wait for the landing */
static s32 m407Idle;
static s32 m407Com;
static float m407ComTick;
static float m407ComGap;
static s32 m407EndStep; /* 0 playing, 1 hop, 2 shove, 3 riding his Whomp (won), 4 lost */
static s32 m407EndT;
static float m407BowserZ = M407_BOWSER_Z;

float M407LaneX(s32 lane)
{
    static const float x[5] = { 800.0f, 400.0f, -400.0f, -800.0f, 0.0f };

    if (!m407Bowser || lane < 0 || lane > 4) {
        return 600.0f - 400.0f * lane;
    }
    return x[lane];
}

static void M407Flush(void)
{
    while (m407Pend > 0) {
        fn_1_26CC(4);
        m407Pend--;
    }
}

static s16 M407Result(void)
{
    unkDominationData5 *m = lbl_1_bss_397C->data;
    s32 i, c, b, h, top;

    b = fn_1_28B8(4);
    h = 0;
    top = b;
    for (i = 0; i < 4; i++) {
        c = fn_1_28B8(i);
        h += c;
        if (c > top) {
            top = c;
        }
    }
    m407Win = (h > 0 && h >= 4 * b) ? 1 : 2;
    m->unk_24 = 0;
    for (i = 0; i < 4; i++) {
        if (m407Win == 1) {
            m->unk_1C[m->unk_24++] = i;
            fn_1_388(i, 1);
        }
        else {
            fn_1_388(i, 2);
        }
    }
    m->unk_28.x = 0.0f;
    m->unk_28.y = 250.0f;
    m->unk_28.z = 200.0f * (((m407Win == 1) ? top : b) + 2);
    m->unk_34.x = -42.0f;
    m->unk_34.y = -720.0f;
    m->unk_34.z = 0.0f;
    m->unk_40 = (m407Win == 1) ? 1550.0f : 850.0f;
    return top;
}

/* one m433 file, read straight off the disc so the whole m433 archive
 * never has to sit in memory (same as Fish n' Drips and GOOOOOOOAL!!) */
static void *M407BowserRead(s32 file)
{
    return HuDataReadNumHeapShortForce(file, HU_MEMNUM_OVL, HEAP_MODEL);
}

/* restart: play it again from the top even if it is already playing */
static void M407BowserMotionEx(s32 n, s32 restart)
{
    float speed = 1.0f;

    if (m407BowserMdl == -1 || m407BowserMot[n] == -1) {
        return;
    }
    if (m407MotCur == n && !restart) {
        return;
    }
    m407MotCur = n;
    Hu3DMotionShiftSet(m407BowserMdl, m407BowserMot[n], 0.0f, (n == M407_BMOT_JUMP) ? 3.0f : 8.0f,
        (n == M407_BMOT_IDLE) ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
    if (n == M407_BMOT_JUMP) {
        speed = M407_JUMP_SPEED;
    }
    else if (n == M407_BMOT_SWING) {
        speed = M407_SWING_SPEED;
    }
    Hu3DMotionShiftSpeedSet(m407BowserMdl, speed);
    if (n == M407_BMOT_WIN) {
        HuAudFXPlay(0x3A); /* Bowser's happy voice (m433's) */
    }
    else if (n == M407_BMOT_LOSE) {
        HuAudFXPlay(0x3B); /* and his upset one */
    }
}

static void M407BowserMotion(s32 n)
{
    M407BowserMotionEx(n, 0);
}

/* the end-of-game steps, from the game's own sequence (fn_1_50E8, fn_1_53B8) */
static void M407BowserEnd(s32 step)
{
    s16 whomp;

    if (!m407Bowser) {
        return;
    }
    m407EndStep = step;
    m407EndT = 0;
    m407Pound = 0;
    m407Again = 0;
    if (m407BowserMdl == -1) {
        return;
    }
    switch (step) {
        case 1:
            M407BowserMotionEx(M407_BMOT_JUMP, 1);
            break;
        case 2:
            M407BowserMotionEx(M407_BMOT_SWING, 1);
            HuAudFXPlay(BOWSER_SE_ROAR); /* his roar as the row goes over */
            break;
        case 3:
            /* stand on his top Whomp like the winning heroes do on theirs */
            whomp = fn_1_28E4(4);
            if (whomp != -1) {
                Hu3DModelPosSet(m407BowserMdl, 0.0f, 0.0f, 0.0f);
                Hu3DModelRotSet(m407BowserMdl, 0.0f, 0.0f, 0.0f);
                Hu3DModelHookSet(whomp, "itemhook_c", m407BowserMdl);
            }
            else {
                m407EndStep = 4; /* no Whomp to stand on: pose where he is */
            }
            M407BowserMotion(M407_BMOT_WIN);
            break;
        case 4:
            M407BowserMotion(M407_BMOT_LOSE);
            break;
    }
}

static void M407BowserMain(OMOBJ *object);

static void M407BowserInit(OMOBJ *object)
{
    void *data;
    s32 i, c, used;

    m407BowserMdl = -1;
    for (i = 0; i < M407_BMOT_MAX; i++) {
        m407BowserMot[i] = -1;
    }
    data = M407BowserRead(DATA_MAKE_NUM(DATADIR_M433, 97));
    if (data != NULL) {
        m407BowserMdl = Hu3DModelCreate(data);
    }
    if (m407BowserMdl != -1) {
        for (i = 0; i < M407_BMOT_MAX; i++) {
            data = M407BowserRead(m407BowserMotFile[i]);
            if (data != NULL) {
                m407BowserMot[i] = Hu3DJointMotion(m407BowserMdl, data);
            }
        }
        if (m407BowserMot[M407_BMOT_IDLE] != -1) {
            Hu3DMotionSet(m407BowserMdl, m407BowserMot[M407_BMOT_IDLE]);
            Hu3DModelAttrSet(m407BowserMdl, HU3D_MOTATTR_LOOP);
        }
        m407MotCur = M407_BMOT_IDLE;
        Hu3DModelScaleSet(m407BowserMdl, M407_BOWSER_SCALE, M407_BOWSER_SCALE, M407_BOWSER_SCALE);
        Hu3DModelAmbSet(m407BowserMdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelShadowSet(m407BowserMdl);
        Hu3DModelPosSet(m407BowserMdl, 0.0f, 3.0f, M407_BOWSER_Z);
    }
    /* his switch: the pad of a character nobody is playing, made bigger */
    for (c = 0; c < 8; c++) {
        used = 0;
        for (i = 0; i < 4; i++) {
            if (GWPlayerCfg[i].character == c) {
                used = 1;
            }
        }
        if (!used) {
            break;
        }
    }
    if (c < 8) {
        m407PadMdl = Hu3DModelCreateFile(lbl_1_data_198[c + 4]);
        if (m407PadMdl != -1) {
            Hu3DModelAmbSet(m407PadMdl, 1.0f, 1.0f, 1.0f);
            Hu3DModelShadowMapSet(m407PadMdl);
            Hu3DModelScaleSet(m407PadMdl, 1.6f, 1.0f, 1.6f);
            Hu3DModelPosSet(m407PadMdl, 0.0f, 3.0f, M407_BOWSER_Z);
        }
    }
    object->objFunc = M407BowserMain;
}

/* the end-of-game hop and shove; returns the height off the ground */
static float M407BowserEndFrame(void)
{
    float y = 0.0f, f;

    if (m407EndStep == 1) {
        if (m407EndT < M407_HOP_LEN) {
            f = (float)m407EndT / M407_HOP_LEN;
            y = M407_HOP_TOP * sind(180.0f * f);
            m407BowserZ = M407_BOWSER_Z + M407_HOP_FWD * f;
            m407EndT++;
            if (m407EndT == M407_HOP_LEN) {
                m407BowserZ = M407_BOWSER_Z + M407_HOP_FWD;
                HuAudFXPlay(0x543);
            }
        }
        else if (m407MotCur == M407_BMOT_JUMP && Hu3DMotionEndCheck(m407BowserMdl)) {
            M407BowserMotion(M407_BMOT_IDLE);
        }
    }
    else if (m407EndStep == 2) {
        if (m407MotCur == M407_BMOT_SWING && Hu3DMotionEndCheck(m407BowserMdl)) {
            M407BowserMotion(M407_BMOT_IDLE);
        }
    }
    return y;
}

static void M407BowserMain(OMOBJ *object)
{
    unkDominationData5 *m = lbl_1_bss_397C->data;
    s32 phase = m->unk_00;
    s32 press = 0;
    s32 i, h, k;
    float y = 0.0f, sy = 1.0f, sxz = 1.0f, f;

    BowserModePadUpdate();
    /* v17z40 (Kyle): the computer mashes for Bowser only while no
     * controller is synced to the companion app */
    m407Idle = 0;
    m407Com = !BowserModePadSynced();
    if (phase == 3) {
        if (m407Com) {
            m407ComTick += 1.0f;
            if (m407ComTick >= m407ComGap) {
                m407ComTick -= m407ComGap;
                m407ComGap = 5.5f + 3.0f * ((frand() & 0xFFFF) / 65536.0f);
                press = 1;
            }
        }
        else {
            press = (bowserPadBtnDown & PAD_BUTTON_A) != 0;
        }
    }
    if (press) {
        m407Pend++;
        if (m407Pound == 0) {
            m407Pound = 1;
        }
        else if (m407Pound >= 18) {
            m407Again = 1;
        }
    }
    if (m407Pound > 0) {
        if (m407Pound == 1) {
            /* v17z50: the real jump, sped up to fit the pound */
            M407BowserMotionEx(M407_BMOT_JUMP, 1);
        }
        if (m407Pound < 5) {
            /* crouch */
            sy = 1.0f - 0.03f * m407Pound;
            sxz = 1.0f + 0.015f * m407Pound;
        }
        else if (m407Pound < 17) {
            /* jump up */
            f = (m407Pound - 5) / 12.0f;
            y = M407_POUND_TOP * sind(90.0f * f);
        }
        else if (m407Pound < 21) {
            /* hang */
            y = M407_POUND_TOP;
        }
        else if (m407Pound < M407_POUND_LAND) {
            /* slam down */
            f = (m407Pound - 21) / 4.0f;
            y = M407_POUND_TOP * (1.0f - f * f);
        }
        else {
            /* squash on landing */
            k = m407Pound - M407_POUND_LAND;
            sy = 0.85f + 0.03f * k;
            sxz = 1.08f - 0.016f * k;
        }
        if (m407Pound == M407_POUND_LAND) {
            fn_1_4544(4, 0x10, 0.0f, -20.0f, M407_BOWSER_Z + 60.0f);
            HuAudFXPlay(0x543);
            M407Flush(); /* all his Whomps since the last landing pop up at once */
        }
        if (++m407Pound > M407_POUND_LEN) {
            m407Pound = m407Again ? 1 : 0;
            m407Again = 0;
            if (m407Pound == 0) {
                M407BowserMotion(M407_BMOT_IDLE);
            }
        }
    }
    if (m407EndStep != 0) {
        y = M407BowserEndFrame();
    }
    if (m407BowserMdl != -1 && m407EndStep != 3) {
        Hu3DModelPosSet(m407BowserMdl, 0.0f, 3.0f + y, m407BowserZ);
        Hu3DModelScaleSet(m407BowserMdl, M407_BOWSER_SCALE * sxz, M407_BOWSER_SCALE * sy, M407_BOWSER_SCALE * sxz);
    }
    if (m407PadMdl != -1) {
        Hu3DModelScaleSet(m407PadMdl, 1.6f, (m407Pound >= M407_POUND_LAND && m407Pound < M407_POUND_LAND + 3) ? 0.5f : 1.0f, 1.6f);
    }
    if (phase >= 2 && phase <= 3) {
        h = 0;
        for (i = 0; i < 4; i++) {
            h += fn_1_28B8(i);
        }
        BowserModeLiveInfo(0, (phase == 2) ? 10 : (m->unk_10 + REFRESH_RATE - 1) / REFRESH_RATE);
        BowserModeLiveInfo(1, fn_1_28B8(4) + m407Pend);
        BowserModeLiveInfo(2, h / 4); /* heroes win if this reaches Bowser's count */
        BowserModeLiveInfo(3, m407Com);
    }
}

static void M407BowserSetup(void)
{
    m407BowserMdl = -1;
    m407PadMdl = -1;
    m407MotCur = -1;
    m407Pound = m407Again = m407Pend = 0;
    m407EndStep = m407EndT = 0;
    m407BowserZ = M407_BOWSER_Z;
    m407Idle = m407Com = 0;
    m407ComTick = 0.0f;
    m407ComGap = 6.0f;
    BowserModePadLive(1); /* Bowser's controller streams in from the app */
    m407BowserObj = omAddObjEx(lbl_1_bss_3980, 0x100, 0, 0, -1, M407BowserInit);
}
