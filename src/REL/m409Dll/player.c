#include "game/audio.h"
#include "game/chrman.h"
#include "game/frand.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/sprite.h"
#include "ext_math.h"

#include "REL/m409Dll.h"
#include "game/data.h"
#include "game/bowser_mode.h"

#ifndef __MWERKS__
#include "game/esprite.h"
#endif

// bss
omObjData *lbl_1_bss_3A0[4];
omObjData *lbl_1_bss_39C;
s32 lbl_1_bss_38C[4];
unkStruct10 lbl_1_bss_10C[8];
s16 lbl_1_bss_108;
s16 lbl_1_bss_106;
s16 lbl_1_bss_104;
unkStruct9 lbl_1_bss_F0;

/* ---- Bowser Mode: Toad's Quick Draw as 4 heroes vs Bowser (Kyle, v17z13) --
 * Bowser stands where Toad stands and picks the object the heroes must
 * shoot (app live slot 0, 0xFF = random). Every round all 8 objects fly.
 * Each hero has M409_LIVES lives: shooting a wrong object costs one, and so
 * does letting the target get away (every hero still in). A hero with no
 * lives left is out; Bowser wins the game only if all 4 are out by the end
 * of the 12 rounds. Bowser's tricks: late switch (slot 1 = the new target,
 * once a round, while the objects fly) and fast toss (slot 2 = 1, the next
 * round's objects fly faster, M409_FAST_USES per game) and smoke screen
 * (slot 3 = 1, v17z14 (Kyle): his fire breath fills the air with smoke for
 * a moment while the objects fly; computer heroes hold their fire in it).
 * Status for the app: info 0 round, 1 target + 1, 2 fast tosses left +
 * 16 x smoke screens left, 3 heroes still in. */
#define M409_LIVES 3
#define M409_FAST_USES 3
#define M409_FAST_SPEED 2.4f
#define M409_BOWSER_SCALE 0.6f  /* a guess: Bowser in Toad's spot */
#define M409_BOWSER_DROP 0.0f   /* lower him if he floats */
#define M409_SIGN_HEIGHT 260.0f /* the picture floats this high over his spot */
s32 m409Bowser;
s32 m409Lives[4];
static s32 m409Switched;
static s32 m409FastUses;
static s32 m409Fast;
static s32 m409Escaped;
static s32 m409SmokeUses;
static s32 m409Smoke; /* frames into the smoke screen, 0 = none */
#define M409_SMOKE_USES 3
/* v17z19 (Kyle): Bowser breathes real flames toward the balloons, the smoke
 * builds up slowly, only dims the balloons (never hides them), lasts for
 * the rest of that round and thins out as the target nears the top. */
#define M409_FIRE_FROM 10      /* frames into his fire motion when the flames start */
#define M409_FIRE_TO 70        /* ... and stop */
#define M409_SMOKE_RISE 40.0f  /* frames for the smoke to build up (v17z44: was 120) */
#define M409_SMOKE_FALL 45.0f  /* frames for it to clear */
#define M409_SMOKE_MAX 1800    /* safety: never longer than 30 seconds */
static f32 m409SmokeLvl;       /* 0 none .. 1 full */
static s32 m409SmokeRound;     /* used in this round already */
static s16 m409FireMan = -1;   /* the flames (particles) */
static s16 m409SmokeMan = -1;  /* v17z44: the smoke puffs (particles) */
static s32 m409FireBoard; /* 1 = the board's fire sprite, 0 = tinted glow */
static Vec m409PuffQ[8];
static s32 m409PuffQN;
static s16 m409CursorTop = -1;
/* v17z44: computer Bowser (only when no controller is synced to the app,
 * BowserModePadSynced, decided at the start) and the fast-toss answer */
static s32 m409Com;
static s32 m409FlyT;       /* frames the objects have been flying this round */
static s32 m409ComSmokeAt; /* COM: frame of the flight to breathe fire, 0 = not this round */
static s32 m409ComSwitchAt;
static s32 m409FastAck;    /* the queued fast toss got its laugh */
static s16 m409BowserMdl = -1;
static s16 m409BowserMot[3] = { -1, -1, -1 }; /* idle, laugh, fire */
static s32 m409BowserMotCur;

static void M409BowserMotion(s32 which)
{
    if (m409BowserMdl == -1 || m409BowserMot[which] == -1) {
        return;
    }
    Hu3DMotionShiftSet(m409BowserMdl, m409BowserMot[which], 0.0f, 8.0f, which == 0 ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
    m409BowserMotCur = which;
}

static s32 M409Standing(void)
{
    s32 i, n = 0;

    for (i = 0; i < 4; i++) {
        if (m409Lives[i] > 0) {
            n++;
        }
    }
    return n;
}

static void M409LoseLife(s32 player)
{
    unkStruct7 *hero;

    if (!m409Bowser || player < 0 || player >= 4 || m409Lives[player] <= 0) {
        return;
    }
    m409Lives[player]--;
    hero = (unkStruct7 *)lbl_1_bss_3A0[player]->data;
    omVibrate(player, 0xC, 6, 6);
    M409BowserMotion(1);
    if (m409Lives[player] == 0) {
        BowserModeHeroOut(player);
        hero->unk1C = 6;
        /* v17z54 (Kyle): play the loss motion (and its voice) once and hold
         * the last frame, not on a loop until the game ends */
        CharMotionShiftSet(hero->unk1, lbl_1_bss_3A0[player]->mtnId[6], 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        if (M409Standing() == 0) {
            lbl_1_bss_104 = -1; /* all 4 out: the game ends after this round */
        }
    }
    BowserModeLiveInfo(3, M409Standing());
}

// data
u32 lbl_1_data_138 = 0xFFFF0000;
s32 lbl_1_data_13C[7] = { 0x30, 0x2D, 0x3A, 0x2E, DATA_MAKE_NUM(DATADIR_M409, 0x32), 0x17, 0x18 };
GXColor lbl_1_data_158[8] = { { 0xFF, 0x00, 0x00, 0xFF }, { 0x00, 0x00, 0xFF, 0xFF }, { 0xFF, 0x80, 0x80, 0xFF }, { 0x00, 0xFF, 0x00, 0xFF },
    { 0x80, 0x00, 0xC0, 0xFF }, { 0x90, 0x30, 0x00, 0xFF }, { 0xFF, 0xFF, 0x00, 0xFF }, { 0x00, 0x00, 0x00, 0xFF } };
HuVec2f lbl_1_data_178[4] = {
    { 72.0f, 80.0f },
    { 504.0f, 80.0f },
    { 72.0f, 400.0f },
    { 504.0f, 400.0f },
};
GXColor lbl_1_data_198[8] = { { 0xD0, 0x00, 0x00, 0xFF }, { 0x00, 0x00, 0xFF, 0xFF }, { 0x00, 0xA0, 0x00, 0xFF }, { 0xFF, 0xFF, 0x00, 0xFF },
    { 0xA0, 0x00, 0xFF, 0xFF }, { 0xFF, 0x80, 0x40, 0xFF }, { 0xFF, 0xA0, 0xF0, 0xFF }, { 0x00, 0xFF, 0x40, 0xFF } };

void fn_1_67E0(Process *arg0)
{
    s32 var_r31;
    s32 temp_r28;
    omObjData *var_r30;

    omMakeGroupEx(arg0, 0, 4);
    omGetGroupMemberListEx(arg0, 0);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        m409Lives[var_r31] = M409_LIVES;
    }
    m409Switched = 0;
    m409FastUses = M409_FAST_USES;
    m409Fast = 0;
    m409Escaped = 0;
    m409SmokeUses = M409_SMOKE_USES;
    m409Smoke = 0;
    m409SmokeLvl = 0.0f;
    m409SmokeRound = 0;
    m409FireMan = -1;
    m409SmokeMan = -1;
    m409CursorTop = -1;
    m409CursorSplit = 0;
    m409PuffQN = 0;
    m409Com = m409Bowser && !BowserModePadSynced();
    m409FlyT = 0;
    m409ComSmokeAt = 0;
    m409ComSwitchAt = 0;
    m409FastAck = 0;
    m409BowserMdl = -1;
    if (m409Bowser) {
        BowserModeLiveInfo(0, 0);
        BowserModeLiveInfo(1, 0);
        BowserModeLiveInfo(2, M409_FAST_USES | (M409_SMOKE_USES << 4));
        BowserModeLiveInfo(3, 4);
    }

    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        lbl_1_bss_3A0[var_r31] = var_r30 = omAddObjEx(arg0, 0x30, 3, 7, 0, fn_1_6928);
        var_r30->work[0] = var_r31;
    }
    lbl_1_bss_39C = var_r30 = omAddObjEx(arg0, 0x40, 8, 0xA, 4, fn_1_91C0);
    fn_1_BF88(0x40, 0x40);
    fn_1_DF20(DATA_MAKE_NUM(DATADIR_M409, 0x2C), 0x40, 0x40);
    temp_r28 = (u8)frand();

    for (var_r31 = 0; var_r31 < (temp_r28 + 1); var_r31++) {
        fn_1_ABB4();
    }
}

void fn_1_6900(void)
{
    if (m409Smoke > 0) {
        m409Smoke = 0;
        Hu3DFogClear(); /* v17z14: never leave the smoke behind */
    }
    if (m409CursorTop != -1) {
        Hu3DModelKill(m409CursorTop); /* v17z44: the crosshair pass */
        m409CursorTop = -1;
    }
    m409CursorSplit = 0;
    CharModelKill(-1);
    fn_1_C0C0();
}

void fn_1_6928(omObjData *arg0)
{
    Vec sp8[4] = { { -185.0f, 35.0f, 100.0f }, { -62.5f, 35.0f, 100.0f }, { 62.5f, 35.0f, 100.0f }, { 185.0f, 35.0f, 100.0f } };
    s8 sp38[8][32] = { "test11_tex_we-itemhook-r", "test11_tex_we-itemhook-r", "test11_tex_we-itemhook-r", "test11_tex_we-itemhook-r",
        "test11_tex_we-itemhook-r", "test11_tex_we-itemhook-r", "test11_tex_we-itemhook-r", "test11_tex_we-itemhook-r" };
    unkStruct7 *var_r31;
    s32 var_r30;
    s32 var_r28;

    var_r31 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(unkStruct7), MEMORY_DEFAULT_NUM);
    arg0->data = var_r31;
    var_r31->unk0 = arg0->work[0];
    var_r31->unk1 = GWPlayerCfg[var_r31->unk0].character;
    var_r31->unk2 = (var_r31->unk0 >> 1);
    var_r31->unk3 = (var_r31->unk0 & 1);
    var_r31->unk4 = GWPlayerCfg[var_r31->unk0].pad_idx;
    var_r31->unk5 = GWPlayerCfg[var_r31->unk0].iscom;
    var_r31->unk6 = GWPlayerCfg[var_r31->unk0].diff;
    var_r31->unk1C = 0;
    var_r31->unk13 = 1;
    var_r31->unk14 = 0;
    var_r31->unk61 = fn_1_ABB4() & 0x1;
    var_r31->unk64 = var_r31->unk63 = 0;
    var_r31->unk18 = -1;
    var_r31->unk24.x = sp8[var_r31->unk0].x;
    var_r31->unk24.y = sp8[var_r31->unk0].y;
    var_r31->unk24.z = sp8[var_r31->unk0].z;
    var_r31->unk30.x = var_r31->unk30.y = var_r31->unk30.z = 0.0f;
    var_r31->unk3C.y = 180.0f;
    var_r31->unk3C.x = var_r31->unk3C.z = 0.0f;
    var_r30 = CharModelCreate(var_r31->unk1, 4);
    arg0->model[0] = var_r30;
    Hu3DModelAttrSet(var_r30, HU3D_MOTATTR_LOOP);

    for (var_r28 = 0; var_r28 < 7; var_r28++) {
        if ((lbl_1_data_13C[var_r28] & 0xFFFF0000) != 0) {
            arg0->motion[var_r28] = CharMotionCreate(var_r31->unk1, var_r31->unk1 + lbl_1_data_13C[var_r28]);
        }
        else {
            arg0->motion[var_r28] = CharMotionCreate(var_r31->unk1, lbl_1_data_13C[var_r28]);
        }
    }
    CharMotionDataClose(var_r31->unk1);
    CharMotionSet(var_r31->unk1, arg0->motion[var_r31->unk1C]);
    omSetTra(arg0, var_r31->unk24.x, var_r31->unk24.y, var_r31->unk24.z);
    Hu3DModelPosSet(var_r30, var_r31->unk24.x, var_r31->unk24.y, var_r31->unk24.z);
    Hu3DModelRotSet(var_r30, 0.0f, 30.0f, 0.0f);
    CharModelStepFxSet(var_r31->unk1, 0);
    arg0->model[1] = var_r30 = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_M409, 0x12));
    Hu3DModelHookSet(arg0->model[0], (char *)sp38[var_r31->unk1], arg0->model[1]);
    var_r30 = fn_1_DA48(2, 1);
    var_r31->unk57 = var_r30;
    lbl_1_bss_F0.unk10[var_r30].unk30 = fn_1_8838;
    fn_1_E2A8(var_r30, 0, DATA_MAKE_NUM(DATADIR_M409, 0x2B), 0x40, 0x40);
    fn_1_F098(
        var_r30, lbl_1_data_158[var_r31->unk1].r, lbl_1_data_158[var_r31->unk1].g, lbl_1_data_158[var_r31->unk1].b, lbl_1_data_158[var_r31->unk1].a);
    fn_1_F024(var_r30, 1, lbl_1_data_158[var_r31->unk1].r, lbl_1_data_158[var_r31->unk1].g, lbl_1_data_158[var_r31->unk1].b, 0x98);
    fn_1_E85C(var_r30, 0, var_r31->unk24.x, 100.0f + var_r31->unk24.y, -1200.0f);
    fn_1_ED44(var_r30, 0, 0x10);
    fn_1_EC1C(var_r30, 0, 2.0f, 2.0f, 1.0f);
    fn_1_EC1C(var_r30, 1, 2.5f, 2.5f, 1.0f);
    fn_1_ED44(var_r30, 1, 0x14);
    fn_1_F408(var_r30, 1, 1);
    var_r30 = fn_1_DA48(1, 1);
    fn_1_DEF4(var_r30, 0, 0);
    fn_1_E7C8(lbl_1_bss_F0.unk6, 0, DATA_MAKE_NUM(DATADIR_M409, 0x2D));
    var_r31->unk58 = var_r30;
    lbl_1_bss_F0.unk10[var_r30].unk30 = &fn_1_8D6C;
    fn_1_ED44(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 4);
    lbl_1_bss_F0.unk10[lbl_1_bss_F0.unk6].unk3C[lbl_1_bss_F0.unk8].unk70[0] = var_r31->unk0;
    lbl_1_bss_F0.unk10[lbl_1_bss_F0.unk6].unk3C[lbl_1_bss_F0.unk8].unk70[1] = -1;
    fn_1_EC1C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 0.5f, 0.5f, 1.0f);
    var_r31->unk59 = 0;
    var_r31->unk60 = 0;
    var_r30 = espEntry(DATA_MAKE_NUM(DATADIR_M409, 0x31), 1, 0);
    var_r31->unk55 = var_r30;
    espColorSet(var_r30, 0, 0, 0);
    espTPLvlSet(var_r30, 0.5);
    espPosSet(var_r30, lbl_1_data_178[var_r31->unk0].x, lbl_1_data_178[var_r31->unk0].y);
    espAttrSet(var_r30, HUSPR_ATTR_DISPOFF);
    var_r30 = espEntry(DATA_MAKE_NUM(DATADIR_M409, 0x30), 1, 0);
    var_r31->unk54 = var_r30;
    espPosSet(var_r30, lbl_1_data_178[var_r31->unk0].x, lbl_1_data_178[var_r31->unk0].y);
    espAttrSet(var_r30, HUSPR_ATTR_DISPOFF);
    var_r30 = espEntry(var_r31->unk1 + DATA_MAKE_NUM(DATADIR_MGCONST, 0x00), 1, 0);
    var_r31->unk56 = var_r30;
    espPosSet(var_r30, lbl_1_data_178[var_r31->unk0].x - 27.0f, lbl_1_data_178[var_r31->unk0].y - 20.0f);
    espAttrSet(var_r30, HUSPR_ATTR_DISPOFF);

    for (var_r28 = 0; var_r28 < 3; var_r28++) {
        var_r30 = espEntry(DATA_MAKE_NUM(DATADIR_MGCONST, 0x0A), 0, 0);
        var_r31->unk5A[var_r28][0] = var_r30;
        espAttrSet(var_r30, HUSPR_ATTR_DISPOFF);
        espPosSet(var_r30, lbl_1_data_178[var_r31->unk0].x - 32.0f + (var_r28 * 0x1E), 16.0f + lbl_1_data_178[var_r31->unk0].y);
        var_r30 = espEntry(DATA_MAKE_NUM(DATADIR_MGCONST, 0x0B), 0, 0);
        var_r31->unk5A[var_r28][1] = var_r30;
        espAttrSet(var_r30, HUSPR_ATTR_DISPOFF);
        espPosSet(var_r30, lbl_1_data_178[var_r31->unk0].x - 32.0f + (var_r28 * 0x1E), 16.0f + lbl_1_data_178[var_r31->unk0].y);
    }
    arg0->func = fn_1_7344;
}

void fn_1_7344(omObjData *arg0)
{
    s16 sp8;
    f32 temp_f28;
    f32 temp_f29;
    f32 temp_f30;
    f32 var_f31;
    s32 temp_r19;
    s16 temp_r22;
    s16 temp_r26;
    s16 temp_r25;
    s16 var_r27;
    s16 var_r28;
    s32 var_r24;
    s32 temp_r23;
    unkStruct8Sub *temp_r30;
    unkStruct7 *temp_r31;

    var_f31 = 0.0f;
    temp_r31 = (unkStruct7 *)arg0->data;
    temp_r19 = arg0->model[0];
    temp_r31->unk48 = temp_r31->unk24;
    var_r28 = temp_r31->unk1C;
    if (temp_r31->unk5 != 0) {
        fn_1_7FE8(arg0);
    }
    else {
        temp_r31->unkA = HuPadStkX[temp_r31->unk4];
        temp_r31->unkC = HuPadStkY[temp_r31->unk4];
        temp_r31->unkE = HuPadBtnDown[temp_r31->unk4];
        temp_r31->unk10 = HuPadBtn[temp_r31->unk4];
    }
    temp_r26 = temp_r31->unkA;
    temp_r25 = temp_r31->unkC;
    temp_r22 = temp_r31->unkE;
    sp8 = temp_r31->unk10;
    fn_1_DEF4(temp_r31->unk57, 0, 0);
    fn_1_F478(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, lbl_1_bss_F0.unkA, 2);
    temp_r30 = fn_1_CCCC(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8);
    if (fn_1_2454(7) != 3) {
        fn_1_ED00(temp_r31->unk57, 4);
    }
    else {
        espAttrReset(temp_r31->unk54, HUSPR_ATTR_DISPOFF);
        espAttrReset(temp_r31->unk55, HUSPR_ATTR_DISPOFF);

        for (var_r24 = 0; var_r24 < 3; var_r24++) {
            espAttrReset(temp_r31->unk5A[var_r24][0], HUSPR_ATTR_DISPOFF);
            if (m409Bowser) {
                /* Bowser Mode: the 3 marks are the hero's lives */
                if (var_r24 < m409Lives[temp_r31->unk0]) {
                    espAttrReset(temp_r31->unk5A[var_r24][1], HUSPR_ATTR_DISPOFF);
                }
                else {
                    espAttrSet(temp_r31->unk5A[var_r24][1], HUSPR_ATTR_DISPOFF);
                }
            }
        }
        espAttrReset(temp_r31->unk56, HUSPR_ATTR_DISPOFF);
        fn_1_EE24(temp_r31->unk57, 4);
        temp_f28 = (ABS(temp_r26) + ABS(temp_r25));
        temp_f30 = 0.008f * (temp_f28 * temp_r26);
        temp_f29 = 0.008f * (temp_f28 * temp_r25);
        fn_1_E99C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, temp_f30, temp_f29, 0.0f);
    }
    if (m409Bowser && m409SmokeLvl > 0.5f && temp_r31->unk5 != 0) {
        temp_r22 = 0; /* computer heroes can't see through the smoke */
    }
    if (m409Bowser && m409Lives[temp_r31->unk0] <= 0) {
        /* out: no crosshair, no shots, always counted as ready */
        fn_1_ED00(temp_r31->unk57, 4);
        lbl_1_bss_38C[arg0->work[0]] = 1;
        temp_r22 = 0;
    }
    switch (lbl_1_bss_108) {
        case 4:
            if (temp_r31->unk1C == 2) {
                fn_1_F478(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, lbl_1_bss_F0.unkA, 0);
                if ((temp_r22 & 0x100) != 0) {
                    temp_r23 = fn_1_8D08(temp_r31->unk0);
                    fn_1_DEF4(temp_r31->unk58, 0, 0);
                    fn_1_EE68(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 4);
                    lbl_1_bss_F0.unk10[lbl_1_bss_F0.unk6].unk3C[lbl_1_bss_F0.unk8].unk70[1] = temp_r23;
                    lbl_1_bss_F0.unk10[lbl_1_bss_F0.unk6].unk3C[lbl_1_bss_F0.unk8].unk70[2] = 0;
                    lbl_1_bss_F0.unk10[lbl_1_bss_F0.unk6].unk3C[lbl_1_bss_F0.unk8].unk70[3] = 0;
                    fn_1_E85C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, temp_r31->unk24.x, 100.0f + temp_r31->unk24.y, temp_r31->unk24.z);
                    if (temp_r23 == -1) {
                        lbl_1_bss_F0.unk10[temp_r31->unk58].unk3C[0].unk58.x = temp_r30->unk0.x;
                        lbl_1_bss_F0.unk10[temp_r31->unk58].unk3C[0].unk58.y = temp_r30->unk0.y;
                        lbl_1_bss_F0.unk10[temp_r31->unk58].unk3C[0].unk58.z = temp_r30->unk0.z;
                    }
                }
            }
        case 0:
        case 1:
        case 2:
        case 3:
        case 5:
            if (!m409Bowser && temp_r31->unk59 >= 3) {
                lbl_1_bss_104 = temp_r31->unk0 + 1;
            }
            if (temp_r31->unk60 == 0) {
                temp_f29 = atan2d(temp_r30->unk0.x - temp_r31->unk24.x, temp_r30->unk0.z - temp_r31->unk24.z);
                temp_f30 = atan2d(temp_r31->unk24.y - temp_r30->unk0.y, temp_r31->unk24.z - temp_r30->unk0.z);
                temp_f30 *= (1.0f - (0.015f * ABS(temp_f30)));
                temp_r31->unk3C.x = fn_1_AD40(temp_r31->unk3C.x, temp_f30, 0.5f);
                temp_r31->unk3C.y = fn_1_AD40(temp_r31->unk3C.y, temp_f29, 0.5f);
            }
            break;
        case 6:
            fn_1_ED44(temp_r31->unk57, 0, 4);
            Hu3DModelHookReset(temp_r19);
            Hu3DModelAttrSet(arg0->model[1], HU3D_ATTR_DISPOFF);
            temp_r23 = fn_1_DA48(1, 1);
            fn_1_DEF4(temp_r23, 0, 0);
            fn_1_E7C8(lbl_1_bss_F0.unk6, 0, DATA_MAKE_NUM(DATADIR_M409, 0x2C));
            fn_1_E85C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 20.0f + temp_r31->unk24.x, 100.0f + temp_r31->unk24.y, temp_r31->unk24.z - 25.0f);
            fn_1_EC1C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 2.0f, 2.0f, 1.0f);
            fn_1_ED44(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 0x80000000);
            fn_1_F024(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 0xFF, 0xFF, 0xFF, 0xFF);
            fn_1_F17C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, lbl_1_bss_F0.unkA, 0x11);
            fn_1_F2F8(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, lbl_1_bss_F0.unkA, 0.5f);
        case 7:
            temp_r31->unk3C.y = fn_1_AD40(temp_r31->unk3C.y, 0.0f, 0.8f);
            temp_r31->unk3C.x = 0.0f;
            if (fn_1_2454(0x80) == 0x80) {
                if (m409Bowser ? (m409Lives[temp_r31->unk0] > 0) : (temp_r31->unk59 >= 3)) {
                    var_r28 = 5;
                }
                else {
                    var_r28 = 6;
                }
                var_r27 = 0;
                var_f31 = 0.0f;
            }
            break;
    }
    switch (temp_r31->unk1C) {
        case 0:
            if ((lbl_1_bss_108 != 0) && (lbl_1_bss_108 < 6)) {
                var_r28 = 1;
                var_r27 = 0;
                var_f31 = 0.0f;
                temp_r31->unk62 = (s8)(8.0f * (fn_1_ABB4() / 65536.0f));
            }
            break;
        case 2:
            if (lbl_1_bss_108 == 0) {
                var_r28 = 1;
                var_r27 = 4;
                var_f31 = fn_1_BF38(arg0->motion[1]);
                lbl_1_bss_38C[arg0->work[0]] = 1;
            }
            if ((lbl_1_bss_108 == 4) && ((temp_r22 & 0x100) != 0)) {
                HuAudFXPlay(0x556);
                var_r28 = 3;
                var_r27 = 0;
                var_f31 = 0.0f;
            }
            break;
        case 1:
            if (CharMotionEndCheck(temp_r31->unk1) != 0) {
                if (CharMotionTimeGet(temp_r31->unk1) <= 0.0f) {
                    var_r28 = 0;
                }
                else {
                    var_r28 = 2;
                }
                var_r27 = 1;
                var_f31 = 0.0f;
            }
            break;
        case 3:
            if (temp_r31->unk60 != 0) {
                temp_r31->unk3C.x = fn_1_AD40(temp_r31->unk3C.x, 0.0f, 0.8f);
                temp_r31->unk3C.y = fn_1_AD40(temp_r31->unk3C.y, 0.0f, 0.8f);
                if (ABS(temp_r31->unk3C.y) < 10.0f) {
                    temp_r31->unk3C.y = 0.0f;
                    var_r28 = 4;
                    var_r27 = 0;
                    var_f31 = 0.0f;
                }
            }
            else if (CharMotionEndCheck(temp_r31->unk1) != 0) {
                var_r28 = 2;
                var_r27 = 1;
                var_f31 = 0.0f;
            }
            break;
        case 4:
            if (temp_r31->unk18 < 0) {
                temp_r31->unk18 = CharFXPlay(temp_r31->unk1, 0x125);
            }
            if (CharMotionEndCheck(temp_r31->unk1) != 0) {
                temp_r31->unk3C.y = fn_1_AD40(temp_r31->unk3C.y, 180.0f, 0.8f);
                if (ABS(temp_r31->unk3C.y) > 170.0f) {
                    var_r28 = 2;
                    var_r27 = 1;
                    var_f31 = 0.0f;
                    temp_r31->unk60 = 0;
                    temp_r31->unk18 = -1;
                }
            }
            else {
                temp_r31->unk3C.y = 0.0f;
            }
            break;
        case 5:
        case 6:
            break;
    }
    if (var_r28 != temp_r31->unk1C) {
        temp_r31->unk1C = var_r28;
        CharMotionShiftSet(temp_r31->unk1, arg0->motion[temp_r31->unk1C], var_f31, 8.0f, var_r27);
    }
    omSetTra(arg0, temp_r31->unk24.x, temp_r31->unk24.y, temp_r31->unk24.z);
    omSetRot(arg0, temp_r31->unk3C.x, temp_r31->unk3C.y, temp_r31->unk3C.z);
}

void fn_1_7FE8(omObjData *arg0)
{
    Vec sp20;
    Vec sp14;
    unkStruct10 *var_r30;
    unkStruct8Sub *temp_r29;
    f32 temp_f29;
    f32 temp_f30;
    s32 var_r28;

    unkStruct7 *temp_r31 = (unkStruct7 *)arg0->data;
    s32 sp10 = arg0->model[0];
    s16 sp8 = temp_r31->unk1C;
    temp_r31->unkE = temp_r31->unk10 = 0;
    temp_r29 = fn_1_CCCC(temp_r31->unk57, 0);
    sp20.x = sp20.y = sp20.z = 0.0f;
    switch (lbl_1_bss_108) { /* irregular */
        case 2:
            if (temp_r31->unk61 == 0) {
                var_r30 = &lbl_1_bss_10C[0];

                for (var_r28 = 0; var_r28 < 8; var_r28++, var_r30++) {
                    if (var_r30->unk2 == 0)
                        break;
                    sp20.x += var_r30->unkC.x;
                    sp20.y += var_r30->unkC.y;
                    sp20.z += var_r30->unkC.z;
                }
                sp20.x /= var_r28;
                sp20.y /= var_r28;
                sp20.z /= var_r28;
            }
            else {
                var_r30 = &lbl_1_bss_10C[temp_r31->unk62];
                if (var_r30->unk2 != 0) {
                    sp20.x = var_r30->unkC.x;
                    sp20.y = var_r30->unkC.y;
                    sp20.z = var_r30->unkC.z;
                }
                else {
                    sp20.x = 0.0f;
                    sp20.y = 800.0f;
                    sp20.z = -1200.0f;
                }
            }
            break;
        case 3:
            temp_r31->unk62 = 0xFF;
            temp_r31->unk64 = (0x28 - (temp_r31->unk6 * 10));
        case 4:
            sp20.x = temp_r29->unk0.x;
            sp20.y = temp_r29->unk0.y;
            sp20.z = temp_r29->unk0.z;
            if (temp_r31->unk64 != 0) {
                temp_r31->unk64--;
            }
            if ((temp_r31->unk64 == 0)) {
                if (((s32)((0x30 - (temp_r31->unk6 * 8)) * (fn_1_ABB4() / 65536.0f)) == 0)) {
                    temp_r31->unk62 = lbl_1_bss_106;
                }
            }
            if (temp_r31->unk62 != 0xFF) {
                var_r30 = &lbl_1_bss_10C[temp_r31->unk62];
                sp20.x = var_r30->unkC.x;
                sp20.y = var_r30->unkC.y;
                sp20.z = var_r30->unkC.z;
                temp_f29 = 100.0f * (0.5f * (4 - temp_r31->unk6));
                temp_f29 = 20.0f + (temp_f29 * (fn_1_ABB4() / 65536.0f));
                temp_f30 = ((var_r30->unkC.z - temp_r29->unk0.z) * (var_r30->unkC.z - temp_r29->unk0.z))
                    + (((var_r30->unkC.x - temp_r29->unk0.x) * (var_r30->unkC.x - temp_r29->unk0.x))
                        + ((var_r30->unkC.y - temp_r29->unk0.y) * (var_r30->unkC.y - temp_r29->unk0.y)));
                if ((sqrtf(temp_f30) < temp_f29) && ((s32)((0x20 - (temp_r31->unk6 * 8)) * (fn_1_ABB4() / 65536.0f)) == 0)) {
                    temp_r31->unkE = (temp_r31->unkE | 0x100);
                }
            }
            break;
        default:
            sp20.x = 0.0f;
            sp20.y = 800.0f;
            sp20.z = -1200.0f;
            break;
    }
    if (temp_r31->unk63 == 0) {
        temp_f29 = 100.0f * (0.5f * (4 - temp_r31->unk6));
        sp20.x += (temp_f29 * ((fn_1_ABB4() - 0x8000) / 32768.0f));
        sp20.y += (temp_f29 * ((fn_1_ABB4() - 0x8000) / 32768.0f));
        temp_r31->unk68.x = sp20.x;
        temp_r31->unk68.y = sp20.y;
        temp_r31->unk68.z = sp20.z;
        sp14.x = temp_r31->unk68.x - temp_r29->unk0.x;
        sp14.y = temp_r31->unk68.y - temp_r29->unk0.y;
        sp14.z = temp_r31->unk68.z - temp_r29->unk0.z;
        fn_1_B378(&sp14);
        temp_r31->unkA = (sp14.x * ((temp_r31->unk6 * 6) + 0x18));
        temp_r31->unkC = (sp14.y * ((temp_r31->unk6 * 6) + 0x18));
        temp_r31->unk63 = ((s32)(((4 - temp_r31->unk6) * 8) * (fn_1_ABB4() / 65536.0f)) + 8);
    }
    temp_r31->unk63--;
}

void fn_1_8838(unkStruct8 *arg0)
{
    Vec sp18;
    Vec spC;
    f32 sp8;
    f32 temp_f30;
    f32 temp_f31;
    unkStruct8Sub *temp_r30;
    Vec *var_r26;
    s32 var_r28;
    unkStruct10 *temp_r29;
    unkStruct8Sub *temp_r31;

    temp_r30 = &arg0->unk3C[0];
    if (temp_r30->unk0.x < -600.0f) {
        temp_r30->unk0.x = -600.0f;
    }
    if (temp_r30->unk0.x > 600.0f) {
        temp_r30->unk0.x = 600.0f;
    }
    if (temp_r30->unk0.y < 350.0f) {
        temp_r30->unk0.y = 350.0f;
    }
    if (temp_r30->unk0.y > 1200.0f) {
        temp_r30->unk0.y = 1200.0f;
    }
    sp8 = 75.0f;
    spC = temp_r30->unk0;
    var_r26 = &spC;
    var_r28 = fn_1_A9C0(var_r26, &sp8);
    temp_r31 = &arg0->unk3C[1];
    if (var_r28 == -1) {
        if (temp_r31->unk70[0] != -1) {
            temp_r31->unk70[0] = -1;
            temp_r31->unk74 = 0.0f;
            temp_r31->unk58.x = temp_r31->unk0.x;
            temp_r31->unk58.y = temp_r31->unk0.y;
            temp_r31->unk58.z = temp_r31->unk0.z;
            temp_r31->unk78 = temp_r31->unk18.x;
        }
        if (temp_r31->unk74 < 90.0f) {
            temp_r31->unk74 += 9.0f;
            if (temp_r31->unk74 > 90.0f) {
                temp_r31->unk74 = 90.0f;
            }
            temp_f31 = sind(temp_r31->unk74);
            temp_f30 = cosd(temp_r31->unk74);
            sp18.x = temp_r30->unk0.x - temp_r31->unk58.x;
            sp18.y = temp_r30->unk0.y - temp_r31->unk58.y;
            sp18.z = temp_r30->unk0.z - temp_r31->unk58.z;
            temp_r31->unk0.x = (temp_r31->unk58.x + (sp18.x * temp_f31));
            temp_r31->unk0.y = (temp_r31->unk58.y + (sp18.y * temp_f31));
            temp_r31->unk0.z = (temp_r31->unk58.z + (sp18.z * temp_f31));
            temp_r31->unk18.x = (0.001f + (temp_r31->unk78 * temp_f30));
            temp_r31->unk18.y = (0.001f + (temp_r31->unk78 * temp_f30));
            temp_r31->unk18.z = 1.0f;
            return;
        }
        temp_r31->unk34 |= 4;
        temp_r31->unk0.x = temp_r30->unk0.x;
        temp_r31->unk0.y = temp_r30->unk0.y;
        temp_r31->unk0.z = temp_r30->unk0.z;
        return;
    }
    temp_r29 = &lbl_1_bss_10C[var_r28];
    if (temp_r31->unk70[0] != var_r28) {
        temp_r31->unk70[0] = var_r28;
        temp_r31->unk74 = 0.0f;
        temp_r31->unk58.x = temp_r31->unk0.x;
        temp_r31->unk58.y = temp_r31->unk0.y;
        temp_r31->unk58.z = temp_r31->unk0.z;
        temp_r31->unk78 = temp_r31->unk18.x;
        temp_r31->unk7C = (2.5f - temp_r31->unk18.x);
    }
    if (temp_r31->unk74 < 90.0f) {
        temp_r31->unk74 += 9.0f;
        if (temp_r31->unk74 > 90.0f) {
            temp_r31->unk74 = 90.0f;
        }
        temp_f31 = sind(temp_r31->unk74);
        sp18.x = temp_r29->unkC.x - temp_r31->unk58.x;
        sp18.y = temp_r29->unkC.y - temp_r31->unk58.y;
        sp18.z = temp_r29->unkC.z - temp_r31->unk58.z;
        temp_r31->unk0.x = (temp_r31->unk58.x + (sp18.x * temp_f31));
        temp_r31->unk0.y = (temp_r31->unk58.y + (sp18.y * temp_f31));
        temp_r31->unk0.z = (temp_r31->unk58.z + (sp18.z * temp_f31));
        temp_r31->unk18.x = (temp_r31->unk78 + (temp_r31->unk7C * temp_f31));
        temp_r31->unk18.y = (temp_r31->unk78 + (temp_r31->unk7C * temp_f31));
        temp_r31->unk18.z = 1.0f;
    }
    else {
        temp_r31->unk0.x = temp_r29->unkC.x;
        temp_r31->unk0.y = temp_r29->unkC.y;
        temp_r31->unk0.z = temp_r29->unkC.z;
    }
    temp_r31->unk34 &= ~4;
}

s8 fn_1_8D08(u8 arg0)
{
    unkStruct7 *data;
    unkStruct8Sub *var_r30;

    data = (unkStruct7 *)lbl_1_bss_3A0[arg0]->data;
    var_r30 = fn_1_CCCC(data->unk57, 1);
    return var_r30->unk70[0];
}

void fn_1_8D6C(unkStruct8 *arg0)
{
    Vec sp20;
    Vec sp14;
    Vec sp8;
    s32 temp_r28;
    s32 var_r27;
    f32 var_f31;
    unkStruct10 *var_r29;
    unkStruct7 *temp_r30;
    unkStruct8Sub *temp_r31;

    temp_r31 = &arg0->unk3C[0];
    if ((temp_r31->unk34 & 4) == 0) {
        temp_r28 = temp_r31->unk70[1];
        if (temp_r31->unk70[2] == 0) {
            if (temp_r28 == -1) {
                sp8.x = temp_r31->unk58.x - temp_r31->unk0.x;
                sp8.y = temp_r31->unk58.y - temp_r31->unk0.y;
                sp8.z = temp_r31->unk58.z - temp_r31->unk0.z;
                fn_1_B378(&sp8);
                temp_r31->unk64.x = sp8.x;
                temp_r31->unk64.y = sp8.y;
                temp_r31->unk64.z = sp8.z;
            }
            temp_r31->unk70[2] = 0x10;
        }
        if (temp_r31->unk70[3] == 0) {
            if (temp_r28 != -1) {
                var_r29 = &lbl_1_bss_10C[temp_r28];
                if ((var_r29->unk2 != 0) && (var_r29->unk2 <= 4)) {
                    sp8.x = var_r29->unkC.x - temp_r31->unk0.x;
                    sp8.y = var_r29->unkC.y - temp_r31->unk0.y;
                    sp8.z = var_r29->unkC.z - temp_r31->unk0.z;
                    fn_1_B378(&sp8);
                    temp_r31->unk64.x = sp8.x;
                    temp_r31->unk64.y = sp8.y;
                    temp_r31->unk64.z = sp8.z;
                }
            }
            sp8.x = 100.0f * (2.0f * temp_r31->unk64.x);
            sp8.y = 100.0f * (2.0f * temp_r31->unk64.y);
            sp8.z = 100.0f * (2.0f * temp_r31->unk64.z);
            for (var_r29 = &lbl_1_bss_10C[0], var_r27 = 0; var_r27 < 8; var_r27++, var_r29++) {
                if ((Hu3DModelAttrGet(var_r29->unk0) & 1) == 0) {
                    var_f31 = fn_1_B6A4(&var_r29->unkC, &temp_r31->unk0, &sp8);
                    if (!(var_f31 >= 2250.0f) && (var_r29->unk2 == 3)) {
                        var_r29->unk2 = 4;
                        temp_r31->unk34 |= 4;
                        temp_r30 = (unkStruct7 *)lbl_1_bss_3A0[temp_r31->unk70[0]]->data;
                        if (m409Bowser) {
                            /* Bowser Mode: the target is a save, anything else costs a life */
                            if (var_r29->unk48 == lbl_1_bss_106) {
                                HuAudFXPlay(9);
                                temp_r30->unk60++;
                            }
                            else {
                                M409LoseLife(temp_r30->unk0);
                            }
                        }
                        else if (var_r29->unk48 == lbl_1_bss_106) {
                            espAttrSet(temp_r30->unk5A[temp_r30->unk59][0], HUSPR_ATTR_DISPOFF);
                            espAttrReset(temp_r30->unk5A[temp_r30->unk59][1], HUSPR_ATTR_DISPOFF);
                            HuAudFXPlay(9);
                            temp_r30->unk59++;
                            omVibrate(temp_r30->unk0, 0xC, 6, 6);
                            if (temp_r30->unk59 < 3) {
                                temp_r30->unk60++;
                            }
                        }
                        else if (temp_r30->unk59 != 0) {
                            espAttrReset(temp_r30->unk5A[temp_r30->unk59][0], HUSPR_ATTR_DISPOFF);
                            espAttrSet(temp_r30->unk5A[temp_r30->unk59][1], HUSPR_ATTR_DISPOFF);
                        }
                    }
                }
            }
            sp20.x = -290.0f;
            sp20.y = 350.0f;
            sp20.z = -1200.0f;
            var_f31 = fn_1_B9E0(&sp20, &temp_r31->unk0, &sp8, &sp14, &sp8);
            if (var_f31 <= 100.0f) {
                if (m409Bowser) {
                    /* v17z19 (Kyle): a shot that hits no balloon costs a life */
                    M409LoseLife(((unkStruct7 *)lbl_1_bss_3A0[temp_r31->unk70[0]]->data)->unk0);
                }
                temp_r31->unk0.x = sp14.x;
                temp_r31->unk0.y = sp14.y;
                temp_r31->unk0.z = sp14.z;
                temp_r31->unk64.x = sp8.x;
                temp_r31->unk64.y = sp8.y;
                temp_r31->unk64.z = sp8.z;
                temp_r31->unk70[3] = 1;
                return;
            }
        }
        temp_r31->unk0.x = (temp_r31->unk0.x + (200.0f * temp_r31->unk64.x));
        temp_r31->unk0.y = (temp_r31->unk0.y + (200.0f * temp_r31->unk64.y));
        temp_r31->unk0.z = (temp_r31->unk0.z + (200.0f * temp_r31->unk64.z));
        if (--temp_r31->unk70[2] == 0) {
            temp_r31->unk34 |= 4;
            if (m409Bowser && temp_r31->unk70[3] == 0) {
                /* v17z19: gone without reaching the wall: a miss too */
                M409LoseLife(((unkStruct7 *)lbl_1_bss_3A0[temp_r31->unk70[0]]->data)->unk0);
            }
        }
    }
}

/* Bowser Mode: the target's picture floats over Bowser (Toad holds it in
 * his hand; Bowser's model has no known hand hook) */
static void M409SignShow(OMOBJ *arg0, s32 target)
{
    s16 mdl = arg0->mdlId[target + 1];

    Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelPosSet(mdl, 419.99997f, 250.0f + M409_SIGN_HEIGHT, -180.0f);
    Hu3DModelRotSet(mdl, 0.0f, -30.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 1.5f, 1.5f, 1.5f);
}

/* v17z44 (Kyle: the fire breath showed stars and hid nothing): real fire
 * and thick smoke. The flames use the board's own Bowser fire sprite
 * (DATADIR_BOARD 106, the one his board event breathes), read as a single
 * file so the whole board folder isn't loaded; the smoke uses the game's
 * smoke sprite (EFFECT_ANM_smoke). Flames fly from his mouth (itemhook_M_1)
 * toward the balloon field and turn into smoke puffs in front of it
 * (z M409_PUFF_Z, the balloons fly at z -1200). Both are drawn in layer 5,
 * after the balloons and their pictures (the picture system is moved to
 * layer 4 in Bowser mode), so the smoke really covers them. Only the
 * heroes' crosshairs are drawn after the smoke (layer 6, see cursor.c
 * M409CursorTopDraw), so the heroes can still see where they aim. */
/* v17z54 (Kyle: the fire and smoke still don't look right or hide the
 * balloons): a real flamethrower. 3 big flames a frame sweep across the field
 * (right, left, right) instead of random sparks; each flame starts as a
 * small white-hot core at his mouth, grows to ~5x as it flies, goes
 * yellow -> orange -> red, wobbles and billows out where it hits the field
 * instead of vanishing early (the old ones faded out before they arrived,
 * so almost none of them turned into smoke). Smoke puffs are ~2x bigger,
 * denser, start sooty orange where a flame hit and turn dark grey, keep
 * swelling, and the field is kept full (30 puffs). Fog is thicker too. */
#define M409_FIRE_MAX 150
#define M409_FIRE_SPEED 36.0f  /* + up to 8 */
#define M409_FIRE_GROW 420.0f  /* flame size when it reaches the field */
#define M409_FIRE_BLOOM 0.4f   /* extra life (of its flight time) billowing at the field */
#define M409_PUFF_MAX 56
#define M409_PUFF_KEEP 30      /* puffs kept over the field while the smoke is thick */
#define M409_PUFF_Z -1000.0f   /* in front of the balloons (z -1200) */
#define M409_PUFF_ALPHA 0xF0   /* how thick one puff is */
#define M409_PUFF_SIZE 340.0f  /* + up to 200 more */

static f32 M409Rand(void)
{
    return fn_1_ABB4() / 65536.0f; /* 0 .. 1 */
}

static void M409PuffQueue(Vec *at)
{
    if (m409PuffQN < 8) {
        m409PuffQ[m409PuffQN++] = *at;
    }
}

/* flame colour over its life u (0 mouth .. 1 field .. 1+BLOOM gone).
 * The board sprite is already fire coloured (the vertex colour multiplies
 * it), so it gets a lighter ramp than the plain glow fallback. */
static const u8 m409FireRamp[2][4][3] = {
    { { 0xFF, 0xFF, 0xE0 }, { 0xFF, 0xD8, 0x50 }, { 0xFF, 0x78, 0x18 }, { 0xC8, 0x28, 0x08 } }, /* glow */
    { { 0xFF, 0xFF, 0xFF }, { 0xFF, 0xF0, 0xB0 }, { 0xFF, 0xB0, 0x70 }, { 0xE0, 0x60, 0x38 } }, /* board fire */
};

static void M409FireColor(HU3DPARTICLEDATA *p, f32 u)
{
    const u8(*ramp)[3] = m409FireRamp[m409FireBoard ? 1 : 0];
    s32 k, c;
    f32 f, a;

    if (u < 0.12f) {
        k = 0;
        f = u / 0.12f;
    }
    else if (u < 0.55f) {
        k = 1;
        f = (u - 0.12f) / 0.43f;
    }
    else {
        k = 2;
        f = (u - 0.55f) / 0.45f;
    }
    if (f > 1.0f) {
        f = 1.0f;
    }
    for (c = 0; c < 3; c++) {
        (&p->color.r)[c] = (u8)(ramp[k][c] + f * (ramp[k + 1][c] - ramp[k][c]));
    }
    /* full while it flies, fades out while it billows at the field */
    a = 0xF0;
    if (u < 0.06f) {
        a *= 0.4f + 10.0f * u; /* a quick flare at the mouth */
    }
    if (u > 0.85f) {
        a *= 1.0f - (u - 0.85f) / (1.0f - 0.85f + M409_FIRE_BLOOM);
    }
    if (a < 0.0f) {
        a = 0.0f;
    }
    p->color.a = (u8)a;
}

static void M409FireSpawn(HU3DPARTICLEDATA *p, Vec *from)
{
    Vec dir;
    f32 len, u, speed;

    /* the breath sweeps right -> left -> right across the field over the
     * fire motion, with some spread around the sweep */
    u = (f32)(m409Smoke - M409_FIRE_FROM) / (f32)(M409_FIRE_TO - M409_FIRE_FROM);
    dir.x = (480.0f * cosd(360.0f * u) + 360.0f * (M409Rand() - 0.5f)) - from->x;
    dir.y = (720.0f + 300.0f * sind(540.0f * u) + 300.0f * (M409Rand() - 0.5f)) - from->y;
    dir.z = M409_PUFF_Z - from->z;
    len = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (len < 1.0f) {
        len = 1.0f;
    }
    speed = M409_FIRE_SPEED + 8.0f * M409Rand();
    p->pos = *from;
    p->vel.x = speed * dir.x / len;
    p->vel.y = speed * dir.y / len;
    p->vel.z = speed * dir.z / len;
    p->accel.x = p->accel.z = 0.0f;
    p->accel.y = 0.0f;
    p->time = 0;
    p->scaleBase = len / speed; /* frames to reach the field */
    if (p->scaleBase < 4.0f) {
        p->scaleBase = 4.0f;
    }
    p->scale = 60.0f + 30.0f * M409Rand();
    p->colorIdx = (M409_FIRE_GROW * (0.8f + 0.4f * M409Rand()) - p->scale) / p->scaleBase; /* growth a frame */
    p->speedDecay = (M409Rand() - 0.5f) * 0.12f; /* spin */
    p->zRot = 6.2831855f * M409Rand();
    M409FireColor(p, 0.0f);
}

static void M409FireHook(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix)
{
    HU3DPARTICLEDATA *p;
    s32 i, k;
    f32 u;
    Vec from;

    if (particle->count == 0) {
        for (p = particle->data, i = 0; i < particle->maxCnt; i++, p++) {
            p->scale = 0.0f;
        }
        particle->count = 1;
        particle->dataCnt = 0;
    }
    if (m409Smoke >= M409_FIRE_FROM && m409Smoke <= M409_FIRE_TO && m409BowserMdl != -1) {
        Hu3DModelObjPosGet(m409BowserMdl, "itemhook_M_1", &from);
        if (from.x == 0.0f && from.y == 0.0f && from.z == 0.0f) {
            /* no mouth hook found: about where his mouth is */
            from.x = 419.99997f - 40.0f;
            from.y = 250.0f + 170.0f * M409_BOWSER_SCALE / 0.6f;
            from.z = -180.0f - 60.0f;
        }
        for (k = 0; k < 3; k++) { /* 3 a frame (they are much bigger now) */
            for (p = particle->data, i = 0; i < particle->maxCnt; i++, p++) {
                if (p->scale == 0.0f) {
                    break;
                }
            }
            if (i < particle->maxCnt) {
                M409FireSpawn(p, &from);
                particle->dataCnt++;
            }
        }
    }
    for (p = particle->data, i = 0; i < particle->maxCnt; i++, p++) {
        if (p->scale == 0.0f) {
            continue;
        }
        p->time++;
        u = p->time / p->scaleBase;
        if (u >= 1.0f + M409_FIRE_BLOOM) {
            p->color.a = 0;
            p->scale = 0.0f;
            particle->dataCnt--;
            continue;
        }
        p->pos.x += p->vel.x;
        p->pos.y += p->vel.y;
        p->pos.z += p->vel.z;
        /* flicker: a little wobble, and heat rises */
        p->vel.x += 1.6f * (M409Rand() - 0.5f);
        p->vel.y += 1.6f * (M409Rand() - 0.5f) + 0.25f;
        if (u < 1.0f) {
            p->scale += p->colorIdx;
        }
        else {
            /* reached the field: it slows down and billows out, and some
             * of it turns into smoke right there */
            if (p->time == (s16)p->scaleBase + 1 && (fn_1_ABB4() & 1) == 0) {
                M409PuffQueue(&p->pos);
            }
            p->vel.x *= 0.82f;
            p->vel.y = p->vel.y * 0.82f + 0.6f;
            p->vel.z *= 0.6f;
            p->scale += 0.6f * p->colorIdx + 4.0f;
        }
        p->zRot += p->speedDecay;
        M409FireColor(p, u);
    }
}

/* smoke puff: accel.x = its grey, accel.y = 1 while it is still sooty
 * orange from the flame that made it */
static void M409PuffSpawn(HU3DPARTICLEDATA *p, Vec *at, s32 hot)
{
    f32 grey = 0x38 + 0x30 * M409Rand();

    p->pos = *at;
    p->pos.z = M409_PUFF_Z + 120.0f * (M409Rand() - 0.5f);
    p->vel.x = 1.2f * (M409Rand() - 0.5f);
    p->vel.y = 0.2f + 0.5f * M409Rand();
    p->vel.z = 0.0f;
    p->scaleBase = M409_PUFF_SIZE + 200.0f * M409Rand(); /* full size */
    p->scale = 0.3f * p->scaleBase;
    p->zRot = 6.2831855f * M409Rand();
    p->speedDecay = 0.008f * (M409Rand() - 0.5f); /* slow turn */
    p->time = 0;
    p->accel.x = grey;
    p->accel.y = hot ? 1.0f : 0.0f;
    p->color.r = (u8)grey;
    p->color.g = (u8)grey;
    p->color.b = (u8)(grey + 6);
    p->color.a = 1;
}

static void M409SmokeHook(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix)
{
    HU3DPARTICLEDATA *p;
    s32 i, q, live, hot;
    f32 thick, a, f, grey;
    Vec at;

    if (particle->count == 0) {
        for (p = particle->data, i = 0; i < particle->maxCnt; i++, p++) {
            p->scale = 0.0f;
        }
        particle->count = 1;
        particle->dataCnt = 0;
        m409PuffQN = 0;
    }
    /* how thick the smoke is now: m409SmokeLvl (builds up, thins out as the
     * target balloon nears the top, clears when the round ends) */
    thick = m409SmokeLvl * 1.5f;
    if (thick > 1.0f) {
        thick = 1.0f;
    }
    if (m409Smoke <= 0) {
        thick = 0.0f;
        m409PuffQN = 0;
    }
    live = 0;
    for (p = particle->data, i = 0; i < particle->maxCnt; i++, p++) {
        if (p->scale != 0.0f) {
            live++;
        }
    }
    hot = m409PuffQN; /* queued by flames: these start sooty orange */
    /* keep the field covered once the flames have reached it (faster
     * while it is still thin) */
    if (m409Smoke > M409_FIRE_FROM + 20 && thick > 0.25f && live + m409PuffQN < M409_PUFF_KEEP
        && (live < M409_PUFF_KEEP / 2 || (fn_1_ABB4() & 3) == 0)) {
        at.x = 1200.0f * (M409Rand() - 0.5f);
        at.y = 250.0f + 1000.0f * M409Rand();
        at.z = M409_PUFF_Z;
        M409PuffQueue(&at);
    }
    for (q = 0; q < m409PuffQN; q++) {
        for (p = particle->data, i = 0; i < particle->maxCnt; i++, p++) {
            if (p->scale == 0.0f) {
                break;
            }
        }
        if (i >= particle->maxCnt) {
            break;
        }
        M409PuffSpawn(p, &m409PuffQ[q], q < hot);
        particle->dataCnt++;
    }
    m409PuffQN = 0;
    for (p = particle->data, i = 0; i < particle->maxCnt; i++, p++) {
        if (p->scale == 0.0f) {
            continue;
        }
        p->time++;
        p->pos.x += p->vel.x;
        p->pos.y += p->vel.y;
        p->vel.x *= 0.995f;
        p->zRot += p->speedDecay;
        if (p->scale < p->scaleBase) {
            p->scale += 0.04f * (p->scaleBase - p->scale) + 0.6f;
        }
        else {
            p->scale += 0.25f; /* keeps swelling slowly */
        }
        /* sooty orange where a flame hit, dark grey after ~40 frames */
        grey = p->accel.x;
        if (p->accel.y > 0.0f && p->time < 40) {
            f = 1.0f - p->time / 40.0f;
            p->color.r = (u8)(grey + f * (0xC0 - grey));
            p->color.g = (u8)(grey + f * (0x70 - grey));
            p->color.b = (u8)(grey + f * (0x38 - grey));
        }
        else {
            p->color.r = (u8)grey;
            p->color.g = (u8)grey;
            p->color.b = (u8)(grey + 6);
        }
        /* fade in over 15 frames, then follow the smoke's thickness */
        a = M409_PUFF_ALPHA * thick;
        if (p->time < 15) {
            a *= p->time / 15.0f;
        }
        if (a > p->color.a + 10.0f) {
            a = p->color.a + 10.0f;
        }
        if (a < 1.0f) {
            if (thick <= 0.0f || p->time > 15) {
                p->color.a = 0;
                p->scale = 0.0f;
                particle->dataCnt--;
                continue;
            }
            a = 1.0f;
        }
        p->color.a = (u8)a;
    }
}

static void M409FireCreate(void)
{
    ANIMDATA *anim;
    void *data;
    s32 board = 1;

    /* layers: balloons 3, their pictures 4 (was 6), fire + smoke 5,
     * crosshairs 6 */
    Hu3DModelLayerSet(lbl_1_bss_F0.unk4, 4);
    m409CursorTop = Hu3DHookFuncCreate(M409CursorTopDraw);
    if (m409CursorTop != -1) {
        Hu3DModelLayerSet(m409CursorTop, 6);
        m409CursorSplit = 1;
    }

    /* v17z54: smoke first, so the flames (additive) are drawn over it and
     * glow through the smoke instead of being covered by it */
    anim = HuSprAnimRead(HuDataReadNum(DATA_MAKE_NUM(DATADIR_EFFECT, 3), HU_MEMNUM_OVL)); /* EFFECT_ANM_smoke */
    if (anim != NULL) {
        m409SmokeMan = Hu3DParticleCreate(anim, M409_PUFF_MAX);
        if (m409SmokeMan != -1) {
            Hu3DModelPosSet(m409SmokeMan, 0.0f, 0.0f, 0.0f);
            Hu3DModelScaleSet(m409SmokeMan, 1.0f, 1.0f, 1.0f);
            Hu3DParticleScaleSet(m409SmokeMan, 1.0f);
            Hu3DParticleBlendModeSet(m409SmokeMan, 0); /* normal: it hides what is behind */
            Hu3DParticleHookSet(m409SmokeMan, M409SmokeHook);
            Hu3DModelLayerSet(m409SmokeMan, 5);
        }
    }

    data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_BOARD, 106), HU_MEMNUM_OVL, HEAP_MODEL);
    if (data == NULL) {
        /* no board fire file: the glow sprite tinted orange */
        board = 0;
        data = HuDataReadNum(DATA_MAKE_NUM(DATADIR_EFFECT, 1), HU_MEMNUM_OVL);
    }
    m409FireBoard = board;
    anim = data ? HuSprAnimRead(data) : NULL;
    HuDataDirClose(DATADIR_EFFECT);
    if (anim != NULL) {
        m409FireMan = Hu3DParticleCreate(anim, M409_FIRE_MAX);
        if (m409FireMan != -1) {
            Hu3DModelPosSet(m409FireMan, 0.0f, 0.0f, 0.0f);
            Hu3DModelScaleSet(m409FireMan, 1.0f, 1.0f, 1.0f);
            Hu3DParticleColSet(m409FireMan, 0xFF, 0xFF, 0xFF);
            Hu3DParticleScaleSet(m409FireMan, 1.0f);
            Hu3DParticleBlendModeSet(m409FireMan, 1); /* additive, like the board's */
            Hu3DParticleHookSet(m409FireMan, M409FireHook);
            Hu3DModelLayerSet(m409FireMan, 5);
        }
    }
}

/* v17z19 smoke: builds up over M409_SMOKE_RISE frames once the flames reach
 * the balloons, stays for the rest of the round, thins out as the target
 * balloon nears the top and clears when the round ends. Only dims: at full
 * smoke the balloons (~2300 away) are about half grey. */
static void M409SmokeUpdate(void)
{
    f32 want = 0.0f;
    unkStruct10 *t;

    if (m409Smoke <= 0) {
        return;
    }
    m409Smoke++;
    if (lbl_1_bss_108 == 4 && m409Smoke >= M409_FIRE_FROM + 25 && lbl_1_bss_106 >= 0 && lbl_1_bss_106 < 8) {
        t = &lbl_1_bss_10C[lbl_1_bss_106];
        if (t->unk2 == 3) {
            want = (1250.0f - t->unkC.y) / 350.0f; /* thins out over the last 350 of its climb */
            if (want > 1.0f) {
                want = 1.0f;
            }
            if (want < 0.0f) {
                want = 0.0f;
            }
        }
    }
    if (m409SmokeLvl < want) {
        m409SmokeLvl += 1.0f / M409_SMOKE_RISE;
        if (m409SmokeLvl > want) {
            m409SmokeLvl = want;
        }
    }
    else if (m409SmokeLvl > want) {
        m409SmokeLvl -= 1.0f / M409_SMOKE_FALL;
        if (m409SmokeLvl < want) {
            m409SmokeLvl = want;
        }
    }
    if ((m409Smoke > M409_FIRE_TO + 30 && m409SmokeLvl <= 0.0f) || m409Smoke > M409_SMOKE_MAX) {
        m409Smoke = 0;
        m409SmokeLvl = 0.0f;
        Hu3DFogClear();
        return;
    }
    /* v17z54: thicker (balloons ~2300 away are ~80% grey at full smoke) */
    Hu3DFogSet(300.0f + (1.0f - m409SmokeLvl) * 20000.0f, 2800.0f + (1.0f - m409SmokeLvl) * 20000.0f, 0x5C, 0x58, 0x54);
}

/* Bowser Mode, every frame: Bowser back to idle after a laugh or fire, and
 * his late switch while the objects fly (once a round, to an object still
 * in the air) */
static void M409BowserLive(OMOBJ *arg0)
{
    s32 want, old;

    if (m409BowserMdl != -1 && m409BowserMotCur != 0 && Hu3DMotionEndCheck(m409BowserMdl)) {
        M409BowserMotion(0);
    }
    M409SmokeUpdate();
    /* QA3: asked every frame, not once at the start: a controller synced (or lost) during the game hands Bowser over */
    m409Com = !BowserModePadSynced();
    if (lbl_1_bss_108 == 4) {
        m409FlyT++;
    }
    if (!m409FastAck && m409FastUses > 0 && BowserModeLive(2, 0) == 1) {
        /* v17z44: a fast toss is queued for the next round: Bowser laughs
         * so his player knows the L press got through */
        m409FastAck = 1;
        HuAudFXPlay(0x558);
        M409BowserMotion(1);
    }
    if (m409Com && lbl_1_bss_108 == 4 && m409ComSmokeAt > 0 && m409FlyT == m409ComSmokeAt) {
        bowserModeWork.mg_plan[3] = 1; /* COM: fire breath */
    }
    if (m409Com && lbl_1_bss_108 == 4 && m409ComSwitchAt > 0 && m409FlyT >= m409ComSwitchAt && !m409Switched) {
        s32 k, pick = fn_1_ABB4() & 7;
        for (k = 0; k < 8; k++, pick = (pick + 1) & 7) {
            if (pick != lbl_1_bss_106 && lbl_1_bss_10C[pick].unk2 == 3 && lbl_1_bss_10C[pick].unkC.y < 900.0f) {
                bowserModeWork.mg_plan[1] = pick; /* COM: late switch */
                break;
            }
        }
        m409ComSwitchAt = 0;
    }
    if (lbl_1_bss_108 == 4 && m409Smoke == 0 && !m409SmokeRound && m409SmokeUses > 0 && BowserModeLive(3, 0) == 1) {
        bowserModeWork.mg_plan[3] = 0xFF;
        m409SmokeUses--;
        m409SmokeRound = 1;
        m409Smoke = 1;
        m409SmokeLvl = 0.0f;
        HuAudFXPlay(BOWSER_SE_ROAR); /* Bowser's roar, as on the board */
        M409BowserMotion(2); /* the fire breath that makes the smoke */
        BowserModeLiveInfo(2, m409FastUses | (m409SmokeUses << 4));
    }
    if (lbl_1_bss_108 != 4 || m409Switched) {
        return;
    }
    want = BowserModeLive(1, 0xFF);
    if (want >= 8) {
        return;
    }
    bowserModeWork.mg_plan[1] = 0xFF;
    old = lbl_1_bss_106;
    if (want == old || lbl_1_bss_10C[want].unk2 != 3) {
        return; /* already the target, or not in the air any more */
    }
    m409Switched = 1;
    arg0->work[1] = lbl_1_bss_106 = want;
    Hu3DModelAttrSet(arg0->mdlId[old + 1], HU3D_ATTR_DISPOFF);
    if (m409BowserMdl != -1) {
        M409SignShow(arg0, want);
    }
    else {
        Hu3DModelHookReset(arg0->mdlId[0]);
        Hu3DModelAttrReset(arg0->mdlId[want + 1], HU3D_ATTR_DISPOFF);
        Hu3DModelHookSet(arg0->mdlId[0], "g001mk-itemhook_r", arg0->mdlId[want + 1]);
    }
    HuAudFXPlay(0x558);
    M409BowserMotion(1);
    BowserModeLiveInfo(1, want + 1);
}

void fn_1_91C0(omObjData *arg0)
{
    s32 var_r28;
    s32 var_r30;
    unkStruct10 *var_r31;

    lbl_1_bss_108 = 0;
    var_r28 = Hu3DModelCreateFile(0x20000);
    arg0->model[0] = var_r28;
    Hu3DModelAttrSet(var_r28, HU3D_MOTATTR_LOOP);

    for (var_r30 = 0; var_r30 < 3; var_r30++) {
        arg0->motion[var_r30]
            = Hu3DJointMotion(var_r28, HuDataSelHeapReadNum(var_r30 + DATA_MAKE_NUM(DATADIR_M409, 0x0F), MEMORY_DEFAULT_NUM, HEAP_DATA));
    }
    Hu3DMotionSet(var_r28, arg0->motion[0]);
    omSetTra(arg0, 419.99997f, 250.0f, -180.0f);
    omSetRot(arg0, 0.0f, -30.0f, 0.0f);
    if (m409Bowser) {
        /* Bowser takes Toad's spot (Toad stays, hidden, for the game's own
         * motion calls). DATADIR_BKOOPA 7 is Bowser as m418 loads him;
         * motions 8 idle, 11 laugh, 13 fire breath. */
        m409BowserMdl = Hu3DModelCreateFile(DATA_MAKE_NUM(DATADIR_BKOOPA, 7));
        if (m409BowserMdl != -1) {
            m409BowserMot[0] = Hu3DJointMotionFile(m409BowserMdl, DATA_MAKE_NUM(DATADIR_BKOOPA, 8));
            m409BowserMot[1] = Hu3DJointMotionFile(m409BowserMdl, DATA_MAKE_NUM(DATADIR_BKOOPA, 11));
            m409BowserMot[2] = Hu3DJointMotionFile(m409BowserMdl, DATA_MAKE_NUM(DATADIR_BKOOPA, 13));
            Hu3DMotionSet(m409BowserMdl, m409BowserMot[0]);
            Hu3DModelAttrSet(m409BowserMdl, HU3D_MOTATTR_LOOP);
            m409BowserMotCur = 0;
            Hu3DModelPosSet(m409BowserMdl, 419.99997f, 250.0f - M409_BOWSER_DROP, -180.0f);
            Hu3DModelRotSet(m409BowserMdl, 0.0f, -30.0f, 0.0f);
            Hu3DModelScaleSet(m409BowserMdl, M409_BOWSER_SCALE, M409_BOWSER_SCALE, M409_BOWSER_SCALE);
            Hu3DModelShadowSet(m409BowserMdl);
            Hu3DModelAttrSet(arg0->mdlId[0], HU3D_ATTR_DISPOFF);
            M409FireCreate();
        }
    }

    for (var_r30 = 0; var_r30 < 4; var_r30++) {
        arg0->work[var_r30] = 0;
    }

    for (var_r30 = 0; var_r30 < 8; var_r30++) {
        var_r28 = Hu3DModelCreateFile(var_r30 + DATA_MAKE_NUM(DATADIR_M409, 0x1B));
        arg0->model[var_r30 + 1] = var_r28;
        Hu3DModelAttrSet(var_r28, HU3D_ATTR_DISPOFF);
    }
    lbl_1_bss_104 = 0;

    for (var_r31 = lbl_1_bss_10C, var_r30 = 0; var_r30 < 8; var_r30++, var_r31++) {
        var_r28 = Hu3DModelCreateFile(var_r30 + DATA_MAKE_NUM(DATADIR_M409, 0x13));
        var_r31->unk0 = var_r28;
        Hu3DModelLayerSet(var_r28, 3);
        var_r31->unkC.x = -400.0f + (100.0f * var_r30);
        var_r31->unkC.y = 300.0f + (100.0f * var_r30);
        var_r31->unkC.z = -1200.0f;
        Hu3DModelPosSet(var_r28, var_r31->unkC.x, var_r31->unkC.y, var_r31->unkC.z);
        var_r31->unk2 = var_r31->unk3 = 0;
        var_r31->unk18.x = var_r31->unk18.y = var_r31->unk18.z = 0.0f;
        var_r31->unk24.x = var_r31->unk24.y = var_r31->unk24.z = 1.0f;
        var_r31->unk3C.x = var_r31->unk3C.y = var_r31->unk3C.z = 0.0f;
        var_r31->unk30.x = var_r31->unkC.x;
        var_r31->unk30.y = var_r31->unkC.y;
        var_r31->unk30.z = var_r31->unkC.z;
        var_r31->unk48 = var_r30;
        fn_1_DEF4((var_r31->unk1 = fn_1_DA48(1, 1)), 0, 0);
        fn_1_E2A8(lbl_1_bss_F0.unk6, 0, var_r30 + DATA_MAKE_NUM(DATADIR_M409, 0x23), 0x40, 0x40);
        fn_1_EC1C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 2.0f, 2.0f, 1.0f);
        fn_1_F024(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 0xFF, 0xFF, 0xFF, 0xA0);
        fn_1_ED44(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 0x40000004);
        fn_1_F17C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, lbl_1_bss_F0.unkA, 0x11);
        fn_1_F2F8(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, lbl_1_bss_F0.unkA, 1.0f);
    }
    arg0->func = fn_1_962C;
}

void fn_1_962C(omObjData *arg0)
{
    s32 sp8[8];
    unkStruct10 *var_r31;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;
    f32 var_f31;

    var_r27 = 0;
    var_r31 = &lbl_1_bss_10C[0];

    switch (lbl_1_bss_108) {
        case 0:
            if (fn_1_2454(0x18) == 8) {
                lbl_1_bss_108++;
            }
            for (var_r29 = 0; var_r29 < 4; var_r29++) {
                if (lbl_1_bss_38C[var_r29] == 0)
                    break;
            }
            if (var_r29 < 4)
                break;
            if (lbl_1_bss_104 == 0)
                break;

            lbl_1_bss_108 = 6;
            break;
        case 1:
            arg0->work[0] = (s32)((fn_1_ABB4() / 65536.0f) * 3.0f) + 6;
            arg0->work[1] = lbl_1_bss_106 = (u16)((fn_1_ABB4() / 65536.0f) * *arg0->work);
            if (m409Bowser) {
                /* all 8 objects fly; Bowser's pick is the target */
                s32 want = BowserModeLive(0, 0xFF);
                arg0->work[0] = 8;
                if (want < 8) {
                    arg0->work[1] = lbl_1_bss_106 = want;
                }
                m409Switched = 0;
                m409Escaped = 0;
                m409Fast = 0;
                m409SmokeRound = 0;
                if (BowserModeLive(2, 0) == 1 && m409FastUses > 0) {
                    m409Fast = 1;
                    m409FastUses--;
                }
                else if (m409Com && m409FastUses > 0 && arg0->work[2] >= 2 && (fn_1_ABB4() & 3) == 0) {
                    m409Fast = 1; /* v17z44 COM: a fast toss now and then */
                    m409FastUses--;
                }
                m409FastAck = 0;
                m409FlyT = 0;
                m409ComSmokeAt = 0;
                m409ComSwitchAt = 0;
                if (m409Com) {
                    /* v17z44 COM: fire breath in about 1 round of 3 (more
                     * often late in the game), late switch in 1 of 4 */
                    if (m409SmokeUses > 0 && ((fn_1_ABB4() % 3) == 0 || arg0->work[2] >= 12 - 2 * m409SmokeUses)) {
                        m409ComSmokeAt = 20 + (fn_1_ABB4() % 40);
                    }
                    if ((fn_1_ABB4() & 3) == 0) {
                        m409ComSwitchAt = 70 + (fn_1_ABB4() % 60);
                    }
                }
                bowserModeWork.mg_plan[1] = 0xFF;
                bowserModeWork.mg_plan[2] = 0xFF;
                bowserModeWork.mg_plan[3] = 0xFF;
                BowserModeLiveInfo(0, arg0->work[2] + 1);
                BowserModeLiveInfo(1, lbl_1_bss_106 + 1);
                BowserModeLiveInfo(2, m409FastUses | (m409SmokeUses << 4));
                BowserModeLiveInfo(3, M409Standing());
            }
            arg0->work[2]++;
            if (arg0->work[2] >= 12) {
                lbl_1_bss_104 = -1;
            }
            arg0->work[3] = 0;
            for (var_r29 = 0; var_r29 < arg0->work[0]; var_r29++, var_r31++) {
                var_r31->unk2 = 1;
            }
            lbl_1_bss_108++;
            break;
        case 3:
            Hu3DModelAttrReset(var_r26 = arg0->mdlId[lbl_1_bss_106 + 1], HU3D_ATTR_DISPOFF);
            if (m409BowserMdl != -1) {
                M409SignShow(arg0, lbl_1_bss_106);
                M409BowserMotion(2); /* fire breath: shoot now */
            }
            else {
                Hu3DModelHookSet(arg0->mdlId[0], "g001mk-itemhook_r", var_r26);
            }
            Hu3DMotionShiftSet(arg0->mdlId[0], arg0->mtnId[1], 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            HuAudFXPlay(0x558);
            lbl_1_bss_108++;
            for (var_r29 = 0; var_r29 < 4; var_r29++) {
                lbl_1_bss_38C[var_r29] = 0;
            }
            fn_1_2414(0x18, 0x10);
            break;
        case 5:
            if (arg0->work[3] == 0) {
                if (m409Bowser && m409Escaped) {
                    /* the target got away: every hero still in loses a life */
                    for (var_r29 = 0; var_r29 < 4; var_r29++) {
                        M409LoseLife(var_r29);
                    }
                    m409Escaped = 0;
                }
                fn_1_AC08(sp8, arg0->work[0]);
                for (var_r29 = 0, var_r28 = 1; var_r29 < arg0->work[0]; var_r29++) {
                    var_r31 = &lbl_1_bss_10C[sp8[var_r29]];
                    if (var_r31->unk2 == 3) {
                        var_r31->unk2 = 4;
                        var_r31->unk4 = var_r28 * 10;
                        var_r28++;
                    }
                }
                arg0->work[3] = var_r28 * 10 + 10;
                Hu3DMotionShiftSet(arg0->model[0], arg0->motion[2], 0.0f, 8.0f, HU3D_MOTATTR_NONE);
                if (lbl_1_bss_104 == 0) {
                    fn_1_3840();
                }
                break;
            }
            if (--arg0->work[3] == 0) {
                lbl_1_bss_108 = 0;
                Hu3DModelHookReset(arg0->model[0]);
                Hu3DMotionShiftSet(arg0->model[0], arg0->motion[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                Hu3DModelAttrSet(arg0->model[lbl_1_bss_106 + 1], HU3D_ATTR_DISPOFF);
            }
            break;
        case 6:
            fn_1_2414(7, 4);
            fn_1_23EC(lbl_1_bss_104 - 1);
            lbl_1_bss_108++;
            break;
        case 7:
            break;
    }

    if (m409Bowser) {
        M409BowserLive(arg0);
    }
    var_r31 = &lbl_1_bss_10C[0];
    for (var_r29 = 0; var_r29 < 8; var_r29++, var_r31++) {
        fn_1_DEF4(var_r31->unk1, 0, 0);

        switch (var_r31->unk2) {
            case 0:
                Hu3DModelAttrSet(var_r31->unk0, HU3D_ATTR_DISPOFF);
                var_r31->unkC.x = var_r31->unkC.y = var_r31->unkC.z = 0.0f;
                continue;
            case 1:
                var_r31->unkC.x = ((fn_1_ABB4() - 0x8000) / 32768.0f) * 150.0f;
                var_r31->unkC.y = (fn_1_ABB4() / 65536.0f) * 100.0f;
                var_r31->unkC.z = -1200.0f;
                Hu3DModelPosSet(var_r31->unk0, var_r31->unkC.x, var_r31->unkC.y, var_r31->unkC.z);
                Hu3DModelAttrSet(var_r31->unk0, HU3D_ATTR_DISPOFF);
                fn_1_EC1C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 2.0f, 2.0f, 1.0f);
                var_r31->unk18.z = ((fn_1_ABB4() - 0x8000) / 32768.0f) * 60.0f;
                var_r31->unk4 = ((100.0f - var_r31->unkC.y) * 0.5f);
                var_r31->unk8 = 100.0f * ((((fn_1_ABB4() / 65536.0f) * 0.006f) + 0.0128f) + (0.000035f * var_r31->unk4));
                if (m409Fast) {
                    var_r31->unk8 *= M409_FAST_SPEED; /* Bowser's fast toss */
                }
                var_r31->unk4C = ((fn_1_ABB4() - 0x8000) / 32768.0f) * 360.0f;
                var_r31->unk2++;
            case 2:
                if (--var_r31->unk4 != 0)
                    break;
                var_r31->unk4 = 1;
                var_r31->unk2++;
            case 3:
                if (var_r31->unk18.z < 0.0f) {
                    var_r31->unk18.z += 0.08f;
                    if (var_r31->unk18.z >= 0.0f) {
                        var_r31->unk18.z = 0.0f;
                    }
                }
                else {
                    var_r31->unk18.z -= 0.08f;
                    if (var_r31->unk18.z <= 0.0f) {
                        var_r31->unk18.z = 0.0f;
                    }
                }
                if (var_r31->unkC.y >= 375.0f) {
                    var_r31->unk8 -= 0.000001f * var_r31->unkC.y;
                }
                var_r31->unkC.x += sind(var_r31->unk18.z) * var_r31->unk8;
                var_r31->unkC.y += cosd(var_r31->unk18.z) * var_r31->unk8;
                if (var_r31->unkC.y >= 200.0) {
                    Hu3DModelAttrReset(var_r31->unk0, HU3D_ATTR_DISPOFF);
                }
                if (var_r31->unkC.x >= 550.0f) {
                    var_r31->unk18.z = -((fn_1_ABB4() / 65536.0f) * 20.0f);
                }
                if (var_r31->unkC.x <= -550.0f) {
                    var_r31->unk18.z = ((fn_1_ABB4() / 65536.0f) * 20.0f);
                }
                if (var_r31->unkC.y >= 1250.0f) {
                    var_r31->unk2 = 4;
                    if (m409Bowser && var_r31->unk48 == lbl_1_bss_106) {
                        m409Escaped = 1; /* nobody hit the target */
                    }
                }
                break;
            case 4:
                if (--var_r31->unk4 != 0)
                    break;
                Hu3DModelAttrSet(var_r31->unk0, HU3D_ATTR_DISPOFF);
                fn_1_E85C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, var_r31->unkC.x, var_r31->unkC.y, var_r31->unkC.z);
                fn_1_EE68(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 4);
                if (lbl_1_bss_106 == var_r31->unk48) {
                    HuAudFXPlay(0x557);
                }
                else {
                    HuAudFXPlay(0x55A);
                }
                if (var_r31->unk48 == arg0->work[1]) {
                    lbl_1_bss_108 = 5;
                }
                var_r26 = fn_1_DA48(1, 1);
                fn_1_DEF4(var_r26, 0, 0);
                fn_1_E7C8(lbl_1_bss_F0.unk6, 0, DATA_MAKE_NUM(DATADIR_M409, 0x2C));
                fn_1_E85C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, var_r31->unkC.x, var_r31->unkC.y, var_r31->unkC.z);
                fn_1_EC1C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 4.0f, 4.0f, 1.0f);
                fn_1_ED44(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 0x80000000);
                fn_1_F024(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, 0xFF, 0xFF, 0xFF, 0x60);
                fn_1_F17C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, lbl_1_bss_F0.unkA, 0x11);
                fn_1_F2F8(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, lbl_1_bss_F0.unkA, 0.5f);
                var_r31->unk2++;
                break;
            case 5:
                var_r31->unk4++;
                fn_1_EC1C(lbl_1_bss_F0.unk6, lbl_1_bss_F0.unk8, (var_r31->unk4 * 0.1f) + 2.0f, (var_r31->unk4 * 0.1f) + 2.0f, 1.0f);
                var_r31->unkC.x = var_r31->unkC.y = var_r31->unkC.z = 0.0f;
                break;
        }
        if (var_r31->unkC.y <= 375.0f) {
            if (var_r31->unkC.x >= 150.0f) {
                var_r31->unkC.x = 150.0f;
            }
            if (var_r31->unkC.x <= -150.0f) {
                var_r31->unkC.x = -150.0f;
            }
        }
        else {
            var_r27++;
        }

        fn_1_A584(var_r31);
        Hu3DModelPosSet(var_r31->unk0, var_r31->unkC.x, var_r31->unkC.y, var_r31->unkC.z);
        var_f31 = sind(var_r31->unk4C);
        var_r31->unk4C += 3.0f;
        Hu3DModelRotSet(
            var_r31->unk0, 8.0 * sind(var_r31->unk4C * 0.3), var_r31->unk4C * 0.05f, (-var_r31->unk18.z * 0.25f) + (var_f31 * 8.0f));
    }

    if (lbl_1_bss_108 == 2 && var_r27 >= arg0->work[0]) {
        lbl_1_bss_108++;
    }
}

s32 fn_1_A584(unkStruct10 *arg0)
{
    s32 sp20[8];
    Vec sp14;
    Vec sp8;
    f32 temp_f29;
    f32 temp_f30;
    f32 var_f31;
    s32 var_r28;
    s32 var_r29;
    unkStruct10 *var_r31;

    if ((arg0->unk2 == 0) || (arg0->unk2 >= 4U)) {
        return 0;
    }
    temp_f29 = 100.0f;
    var_r28 = 0;
    sp14.x = sp14.y = sp14.z = 0.0f;
    var_r31 = lbl_1_bss_10C;

    for (var_r29 = 0; var_r29 < 8; var_r29++, var_r31++) {
        if ((var_r31->unk2 != 0) && (var_r31->unk2 < 4U) && (var_r31 != arg0)) {
            sp8.x = arg0->unkC.x - var_r31->unkC.x;
            sp8.y = arg0->unkC.y - var_r31->unkC.y;
            sp8.z = arg0->unkC.z - var_r31->unkC.z;
            temp_f30 = fn_1_B378(&sp8);
            if (!(temp_f30 > temp_f29)) {
                sp20[var_r28] = var_r29;
                var_r28 += 1;
                sp14.x += 0.5f * (sp8.x * (temp_f29 - temp_f30));
                sp14.y += 0.5f * (sp8.y * (temp_f29 - temp_f30));
                sp14.z += 0.5f * (sp8.z * (temp_f29 - temp_f30));
            }
        }
    }
    if (var_r28 == 0) {
        return 0;
    }
    arg0->unkC.x += sp14.x;
    arg0->unkC.y += sp14.y;
    arg0->unkC.z += sp14.z;
    var_f31 = atan2d(sp14.x, sp14.y);
    if (var_f31 > 180.0f) {
        var_f31 -= 360.0f;
    }
    if (var_f31 > 60.0f) {
        var_f31 = 60.0f;
    }
    if (var_f31 < -60.0f) {
        var_f31 = -60.0f;
    }
    arg0->unk18.z = var_f31 = fn_1_AD40(arg0->unk18.z, var_f31, 0.5f);
    var_r31 = lbl_1_bss_10C;

    for (var_r29 = 0; var_r29 < 8; var_r29++, var_r31++) {
        if ((var_r31 != arg0) && (var_r31->unk2 != 0) && (var_r31->unk2 < 4U)) {
            sp8.x = var_r31->unkC.x - arg0->unkC.x;
            sp8.y = var_r31->unkC.y - arg0->unkC.y;
            sp8.z = var_r31->unkC.z - arg0->unkC.z;
            temp_f30 = fn_1_B378(&sp8);
            if (!(temp_f30 > temp_f29)) {
                var_r31->unkC.x += sp8.x * (temp_f29 - temp_f30);
                var_r31->unkC.y += sp8.y * (temp_f29 - temp_f30);
                var_r31->unkC.z += sp8.z * (temp_f29 - temp_f30);
                var_f31 = atan2d(sp8.x, sp8.y);
                if (var_f31 > 180.0f) {
                    var_f31 -= 360.0f;
                }
                if (var_f31 > 60.0f) {
                    var_f31 = 60.0f;
                }
                if (var_f31 < -60.0f) {
                    var_f31 = -60.0f;
                }
                var_r31->unk18.z = var_f31 = fn_1_AD40(var_r31->unk18.z, var_f31, 0.5f);
            }
        }
    }
    return 1;
}

s8 fn_1_A9C0(Vec *arg0, f32 *arg1)
{
    f32 temp_f29;
    f32 var_f30;
    s32 var_r27;
    s32 var_r29;
    unkStruct10 *var_r31;

    var_r27 = -1;
    var_r31 = lbl_1_bss_10C;
    var_f30 = *arg1;
    var_f30 *= var_f30;

    for (var_r29 = 0; var_r29 < 8; var_r29++, var_r31++) {
        if (((Hu3DModelAttrGet(var_r31->unk0) & 1) == 0) && !(var_r31->unkC.y < 300.0f)) {
            temp_f29 = ((arg0->z - var_r31->unkC.z) * (arg0->z - var_r31->unkC.z))
                + (((arg0->x - var_r31->unkC.x) * (arg0->x - var_r31->unkC.x)) + ((arg0->y - var_r31->unkC.y) * (arg0->y - var_r31->unkC.y)));
            if (!(temp_f29 > var_f30)) {
                var_r27 = var_r29;
                var_f30 = temp_f29;
            }
        }
    }
    *arg1 = sqrtf(var_f30);
    return var_r27;
}

u32 lbl_1_data_1EC = 0x41C64E6D;

s32 fn_1_ABB4(void)
{
    lbl_1_data_1EC *= 0x41C64E6D;
    lbl_1_data_1EC += 0x3039;
    return (lbl_1_data_1EC >> 0x10);
}

void fn_1_AC08(s32 *arg0, s32 arg1)
{
    s32 temp_r29;
    s32 temp_r30;
    s32 var_r31;

    for (var_r31 = 0; var_r31 < arg1; var_r31++) {
        arg0[var_r31] = var_r31;
    }

    for (var_r31 = 0; var_r31 < arg1; var_r31++) {
        temp_r30 = (arg1 * (fn_1_ABB4() / 65536.0f));
        temp_r29 = arg0[var_r31];
        arg0[var_r31] = arg0[temp_r30];
        arg0[temp_r30] = temp_r29;
    }
}

f32 fn_1_AD40(f32 arg0, f32 arg1, f32 arg2)
{
    f32 var_f31;

    var_f31 = fmodf(arg1 - arg0, 360.0);
    if (var_f31 < 0.0f) {
        var_f31 += 360.0f;
    }
    if (var_f31 > 180.0f) {
        var_f31 -= 360.0f;
    }
    var_f31 = fmodf(arg0 + ((1.0f - arg2) * var_f31), 360.0);
    if (var_f31 < 0.0f) {
        var_f31 += 360.0f;
    }
    if (var_f31 >= 180.0f) {
        var_f31 -= 360.0f;
    }
    return var_f31;
}

f32 fn_1_AE94(f32 arg8, f32 arg9, f32 argA, f32 argB)
{
    f32 temp_f31;
    f32 var_f30;

    temp_f31 = (1.0 - arg8);
    var_f30 = ((argB * (arg8 * arg8)) + ((arg9 * (temp_f31 * temp_f31)) + (2.0 * (argA * (temp_f31 * arg8)))));
    return var_f30;
}

void fn_1_AF0C(f32 *arg0, f32 *arg1, f32 *arg2, f32 *arg3, f32 arg8)
{
    s32 var_r31;

    for (var_r31 = 0; var_r31 < 3; var_r31++) {
        *arg3 = fn_1_AE94(arg8, *arg0++, *arg1++, *arg2++);
        arg3++;
    }
}

f32 fn_1_B028(f32 arg8, f32 arg9, f32 argA, f32 argB)
{
    f32 var_f31;

    var_f31 = (2.0 * ((arg8 * argB) + (((arg8 - 1.0) * arg9) + ((1.0 - (2.0 * arg8)) * argA))));
    return var_f31;
}

void fn_1_B0A0(f32 *arg0, f32 *arg1, f32 *arg2, f32 *arg3, f32 arg8)
{
    f32 spC[3];
    f32 var_f29;
    s32 var_r31;

    for (var_r31 = 0; var_r31 < 3; var_r31++) {
        spC[var_r31] = fn_1_B028(arg8, *arg0++, *arg1++, *arg2++);
    }

    var_f29 = sqrtf((spC[2] * spC[2]) + ((spC[0] * spC[0]) + (spC[1] * spC[1])));

    if (var_f29) {
        var_f29 = (1.0 / var_f29);
        for (var_r31 = 0; var_r31 < 3; var_r31++) {
            *arg3++ = var_f29 * spC[var_r31];
        }
    }
    else {
        *arg3++ = 0.0f;
        *arg3++ = 0.0f;
        *arg3++ = 1.0f;
    }
}

f32 fn_1_B378(Vec *arg0)
{
    f32 var_f30;
    f32 var_f29;

    var_f30 = (arg0->z * arg0->z) + ((arg0->x * arg0->x) + (arg0->y * arg0->y));
    var_f30 = sqrtf(var_f30);
    if (var_f30 != 0) {
        var_f29 = 1.0f / var_f30;
        arg0->x *= var_f29;
        arg0->y *= var_f29;
        arg0->z *= var_f29;
    }
    else {
        arg0->x = arg0->y = arg0->z = 0.0f;
    }
    return var_f30;
}

f32 fn_1_B510(Vec arg0, Vec arg1, Vec *arg2, f32 arg8)
{
    if (arg8 <= 0.0f) {
        arg2->x = arg0.x;
        arg2->y = arg0.y;
        arg2->z = arg0.z;
        arg8 = 0.0f;
    }
    else if (arg8 >= 1.0f) {
        arg2->x = (arg0.x + arg1.x);
        arg2->y = (arg0.y + arg1.y);
        arg2->z = (arg0.z + arg1.z);
        arg8 = 1.0f;
    }
    else {
        arg2->x = (arg0.x + (arg8 * arg1.x));
        arg2->y = (arg0.y + (arg8 * arg1.y));
        arg2->z = (arg0.z + (arg8 * arg1.z));
    }
    return arg8;
}

f32 fn_1_B5E8(Vec arg0, Vec arg1, Vec arg2)
{
    f32 temp_f30;
    f32 var_f31;

    var_f31 = (arg2.z * (arg1.z - arg0.z)) + ((arg2.x * (arg1.x - arg0.x)) + (arg2.y * (arg1.y - arg0.y)));
    temp_f30 = -((arg2.z * arg2.z) + ((arg2.x * arg2.x) + (arg2.y * arg2.y)));
    if (temp_f30 != 0.0f) {
        var_f31 /= temp_f30;
    }
    return var_f31;
}

f32 fn_1_B6A4(Vec *arg0, Vec *arg1, Vec *arg2)
{
    Vec sp44;
    f32 var_f31;

    if (((arg2->z * arg2->z) + ((arg2->x * arg2->x) + (arg2->y * arg2->y))) == 0.0f) {
        return ((arg0->z - arg1->z) * (arg0->z - arg1->z))
            + (((arg0->x - arg1->x) * (arg0->x - arg1->x)) + ((arg0->y - arg1->y) * (arg0->y - arg1->y)));
    }
    else {
        var_f31 = fn_1_B5E8(*arg0, *arg1, *arg2);
        fn_1_B510(*arg1, *arg2, &sp44, var_f31);
        return ((arg0->z - sp44.z) * (arg0->z - sp44.z)) + (((arg0->x - sp44.x) * (arg0->x - sp44.x)) + ((arg0->y - sp44.y) * (arg0->y - sp44.y)));
    }
}

f32 fn_1_B9E0(Vec *arg0, Vec *arg1, Vec *arg2, Vec *arg3, Vec *arg4)
{
    f32 var_f31;

    if (((arg2->z * arg2->z) + ((arg2->x * arg2->x) + (arg2->y * arg2->y))) == 0.0f) {
        return ((arg0->z - arg1->z) * (arg0->z - arg1->z))
            + (((arg0->x - arg1->x) * (arg0->x - arg1->x)) + ((arg0->y - arg1->y) * (arg0->y - arg1->y)));
    }
    else {
        var_f31 = fn_1_B5E8(*arg0, *arg1, *arg2);
        fn_1_B510(*arg1, *arg2, arg3, var_f31);
    }
    arg4->x = arg3->x - arg0->x;
    arg4->y = arg3->y - arg0->y;
    arg4->z = arg3->z - arg0->z;
    return fn_1_B378(arg4);
}

void fn_1_BE90(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix)
{
    s32 var_r29;
    HU3DPARTICLEDATA *var_r31;

    var_r31 = particle->data;
    for (var_r29 = 0; var_r29 < particle->maxCnt; var_r29++, var_r31++) {
        var_r31->pos.x = 0.0f;
        var_r31->pos.y = 200.0f;
        var_r31->pos.z = -500.0f;
        var_r31->scale = 80.0f;
    }
    DCFlushRange(particle->data, particle->maxCnt * 0x44);
}

f32 fn_1_BF38(s16 arg0)
{
    HU3DMOTION *motionData;
    HSFMOTION *hsfMotionData;
    f32 length;

    motionData = &Hu3DMotion[arg0];
    hsfMotionData = motionData->hsf->motion;
    length = hsfMotionData->maxTime;
    return length;
}
