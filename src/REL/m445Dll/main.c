#include "REL/executor.h"
#include "game/bowser_mode.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/disp.h"
#include "game/frand.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/mapspace.h"
#include "game/minigame_seq.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

#include "ext_math.h"

typedef struct {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02[3];
    /* 0x08 */ char unk08[4];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ char unk12[2];
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20[2];
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50[2];
    /* 0x58 */ float unk58[2];
} UnkM445Struct_00; // Size 0x60

typedef struct {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s16 unk08[16];
    /* 0x28 */ s16 unk28;
    /* 0x2A */ char unk2A[2];
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
} UnkM445Struct_01; // Size 0x38

typedef struct {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s16 unk08[8];
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50;
    /* 0x54 */ float unk54;
    /* 0x58 */ float unk58;
    /* 0x5C */ float unk5C;
    /* 0x60 */ float unk60;
    /* 0x64 */ char unk64[0xC];
    /* 0x70 */ Vec unk70;
    /* 0x7C */ s8 unk7C;
    /* 0x7D */ s8 unk7D;
    /* 0x7E */ s8 unk7E;
    /* 0x7F */ s8 unk7F;
    /* 0x80 */ u16 unk80;
    /* 0x82 */ u16 unk82;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ char unk8C[4];
    /* 0x90 */ s32 unk90;
    /* 0x94 */ char unk94[4];
    /* 0x98 */ s32 unk98;
} UnkM445Struct_02; // Size 0x9C

typedef struct {
    /* 0x00 */ char unk00[0x18];
    /* 0x18 */ float unk18;
    /* 0x1C */ char unk1C[4];
    /* 0x20 */ float unk20;
} UnkM445Struct_03; // Size unknown

typedef struct {
    /* 0x00 */ UnkM445Struct_03 *unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
} UnkM445Struct_04; // Size unknown

void ObjectSetup(void);
void fn_1_4B8(float arg0, float arg1, s32 arg2);
void fn_1_50C(omObjData *arg0);
void fn_1_510(omObjData *arg0);
BOOL fn_1_520(s32 arg0);
void fn_1_550(void);
float fn_1_1858(float arg0);
UnkM445Struct_01 *fn_1_18D8(void);
void fn_1_1934(void);
void fn_1_1968(void);
s32 fn_1_1AD0(s32 arg0);
void fn_1_1B0C(void);
void fn_1_1C64(void);
s8 fn_1_2BF4(s32 arg0, s32 arg1);
void fn_1_2CAC(Vec *arg0, float arg1, float arg2);
s8 fn_1_2E68(s32 arg0, s32 arg1);
u8 fn_1_2F38(s32 arg0, s32 arg1);
u16 fn_1_3010(s32 arg0);
u16 fn_1_3094(s32 arg0);
s32 fn_1_3114(UnkM445Struct_02 *arg0, float arg1, float arg2, float arg3);
s32 fn_1_3334(UnkM445Struct_02 *arg0, s32 *arg1);
void fn_1_3548(UnkM445Struct_02 *arg0);
float fn_1_42A0(float arg0, float arg1, float arg2);
BOOL fn_1_43A4(UnkM445Struct_02 *arg0, float arg1, float arg2);
void fn_1_45D0(UnkM445Struct_02 *arg0);
void fn_1_557C(void);
void fn_1_55F0(void);
void fn_1_5664(UnkM445Struct_02 *arg0, s32 arg1);
void fn_1_5700(UnkM445Struct_02 *arg0);
void fn_1_6268(void);
void fn_1_7FC0(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix);
void fn_1_8320(void);
void fn_1_8938(void);
void fn_1_89B8(void);
void fn_1_8A18(void);

s16 lbl_1_bss_6E6;
char lbl_1_bss_6E4_pad[2]; // Unused.
s16 lbl_1_bss_6E2;
s16 lbl_1_bss_6E0;
s32 lbl_1_bss_6DC;
s32 lbl_1_bss_6D8;
s32 lbl_1_bss_6CC[3];
s32 lbl_1_bss_6C8;
s32 lbl_1_bss_6C4;
char lbl_1_bss_6C0_pad[4]; // Unused.
UnkM445Struct_02 lbl_1_bss_588[2];
UnkM445Struct_00 lbl_1_bss_288[8];
UnkM445Struct_01 lbl_1_bss_58[10];
Process *lbl_1_bss_54;
char lbl_1_bss_30_pad[0x24]; // Unused.
omObjData *lbl_1_bss_2C;
Vec lbl_1_bss_20;
Vec lbl_1_bss_14;
Vec lbl_1_bss_8;
s32 lbl_1_bss_4;
float lbl_1_bss_0;

s32 lbl_1_data_0[] = { 0, 1, 2, 3, 4, 5, 6, 7 };

// Unused.
s32 lbl_1_data_20[] = { DATADIR_MARIOMOT, DATADIR_LUIGIMOT, DATADIR_PEACHMOT, DATADIR_YOSHIMOT, DATADIR_WARIOMOT, DATADIR_DONKEYMOT, DATADIR_DAISYMOT,
    DATADIR_WALUIGIMOT };

s32 lbl_1_data_40[]
    = { DATA_MAKE_NUM(DATADIR_MARIOMOT, 0), DATA_MAKE_NUM(DATADIR_MARIOMOT, 2), DATA_MAKE_NUM(DATADIR_MARIOMOT, 3), DATA_MAKE_NUM(DATADIR_M445, 0),
          DATA_MAKE_NUM(DATADIR_M445, 8), DATA_MAKE_NUM(DATADIR_M445, 16), DATA_MAKE_NUM(DATADIR_MARIOMOT, 75), DATA_MAKE_NUM(DATADIR_MARIOMOT, 24) };

Vec lbl_1_data_60[] = { { -100.0f, 75.0f, 60.0f }, { 100.0f, 75.0f, -60.0f } };

/* v17z96 (Kyle: "Bowser should also be added into all the story mode 1v1
 * games he plays"): in a Bowser battle the Koopa Kid stays, hidden, and
 * Bowser is drawn in his place (BowserModeDuelCover). The Kid's seven
 * moves: stand, walk, run, take the hammer, swing it, won, lost. The
 * hammer goes into Bowser's right hand. */
#define M445_BOWSER_SCALE 0.7f
static const BowserCoverMove m445BowserMove[7] = {
    { BOWSER_COVER_IDLE, BOWSER_COVER_LOOP, 0, 0 },
    { BOWSER_COVER_WALK, BOWSER_COVER_LOOP, 0, 15 },
    { BOWSER_COVER_RUN, BOWSER_COVER_LOOP, 0, 0 },
    { BOWSER_COVER_DIG, 0, 0, 0 },    /* bends down for the hammer */
    { BOWSER_COVER_SWING, 0, 12, 0 }, /* the spike hit, without its wind-up: the game counts the hit 15 frames in */
    { BOWSER_COVER_WIN, 0, 0, 0 },
    { BOWSER_COVER_LOSE, 0, 0, 0 },
};

Vec lbl_1_data_78[] = { { 0.0f, 0.0f, -79.5f }, { 180.0f, 0.0f, -100.5f } };

float lbl_1_data_90[][2] = { { 471.0f, 280.0f }, { -461.5f, 299.5f }, { 271.7f, -482.6f }, { -373.1f, -457.1f }, { 462.8f, -128.5f },
    { 0.0f, -495.4f }, { -40.8f, 632.3f }, { -477.7f, -110.0f } };

float lbl_1_data_D0[][2] = { { 467.0f, 393.0f }, { -461.5f, 395.5f }, { 367.7f, -492.1f }, { -268.9f, -467.0f }, { 462.8f, -128.5f },
    { 0.0f, -495.4f }, { -40.8f, 632.3f }, { -477.7f, -110.0f } };

s32 lbl_1_data_110[][2] = { { 360, 306 }, { -360, 341 }, { 326, -360 }, { -326, -360 }, { 321, -122 }, { 0, -332 }, { -50, 500 }, { -334, -110 } };

char *lbl_1_data_220[][2] = { { "tansu_w_itemhook1", "tansu_w_itemhook2" }, { "sidebord_itemhook1", "sidebord_itemhook2" },
    { "pinkshelf_itemhook1", "pinkshelf_itemhook2" }, { "green_itemhook1", "green_itemhook2" }, { "bookshelf_itemhook", "bookshelf_itemhook" },
    { "clock_itemhook", "clock_itemhook" }, { "book_itemhook", "book_itemhook" }, { "tv_itemhook", "tv_itemhook" } };

s32 lbl_1_data_260[] = { 2, 2, 2, 2, 1, 1, 1, 1 };

void UkikiObjectSetup(void); /* Camp Ukiki, at the end of this file */

void ObjectSetup(void)
{
    /* Bowser Mode: when this slot's data is pointed at Camp Ukiki's file, that game is played here instead */
    if (HuDataDirAliasCheck(DATADIR_M445)) {
        if (BowserModeIsActive()) {
            UkikiObjectSetup();
            return;
        }
        /* left set by a reset in the middle of a battle: Bowser Bop reads its own file again */
        HuDataDirAliasSet(DATADIR_M445, NULL);
    }
    lbl_1_bss_54 = omInitObjMan(50, 0x2000);
    omGameSysInit(lbl_1_bss_54);
    HuWinInit(1);
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 40.0f, 20.0f, 25000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, HU_FB_WIDTHF, HU_FB_HEIGHTF, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, HU_FB_WIDTH, HU_FB_HEIGHT);
    lbl_1_bss_2C = omAddObjEx(lbl_1_bss_54, 32730, 0, 0, -1, omOutViewMulti);
    lbl_1_bss_2C->work[0] = 1;
    CRotM[0].x = -12.5f;
    CRotM[0].y = 0.0f;
    CRotM[0].z = 0.0f;
    CenterM[0].x = 0.0f;
    CenterM[0].y = 345.0f;
    CenterM[0].z = -250.0f;
    CZoomM[0] = 520.0f;
    Hu3DLighInit();
    lbl_1_bss_6E6 = Hu3DGLightCreate(10000.0f, 0.0f, 10000.0f, -1.0f, 0.0f, -1.0f, 0xFF, 0xFF, 0xFF);
    Hu3DGLightPosAimSet(lbl_1_bss_6E6, 0.0f, 4330.13f, 2500.0f, 0.0f, 0.0f, 0.0f);
    Hu3DGLightInfinitytSet(lbl_1_bss_6E6);
    lbl_1_bss_20.x = -200.0f;
    lbl_1_bss_20.y = 4000.0f;
    lbl_1_bss_20.z = 0.0f;
    lbl_1_bss_14.x = lbl_1_bss_14.z = 0.0f;
    lbl_1_bss_14.y = 1.0f;
    lbl_1_bss_8.x = 0.0f;
    lbl_1_bss_8.y = 0.0f;
    lbl_1_bss_8.z = 0.0f;
    Hu3DShadowCreate(30.0f, 20.0f, 10000.0f);
    Hu3DShadowTPLvlSet(0.3f);
    Hu3DShadowPosSet(&lbl_1_bss_20, &lbl_1_bss_14, &lbl_1_bss_8);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_550();
    HuPrcChildCreate(fn_1_8A18, 0x1000, 0x2000, 0, HuPrcCurrentGet());
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, -1);
}

void fn_1_4B8(float arg0, float arg1, s32 arg2)
{
    Vec sp14;

    sp14.x = arg0;
    sp14.y = 0.0f;
    sp14.z = arg1;
    HuAudFXEmiterPlay(arg2, &sp14);
}

void fn_1_50C(omObjData *arg0) { }

void fn_1_510(omObjData *arg0)
{
    arg0->func = fn_1_50C;
}

BOOL fn_1_520(s32 arg0)
{
    return (GWPlayerCfg[arg0].character == 9);
}

static s16 m445SwingLen[2]; /* QA11: frames of the hero's hammer swing, 0 = this player swings it himself */

/* QA11: a guest (Toad, Boo, Bowser, Lancelot, Koopa Troopa...) wears a hero's number, but his skeleton has other joint names:
 * this game's own moves (one file per hero in m445.bin) leave most of his joints in the bind pose (T-pose).
 * He plays the closest move of his own folder instead. Heroes and their N64 bodies (same joint names) keep the
 * game's moves, and so does a guest whose art archive brings a refit of the file. */
static s32 M445GuestMot(s16 charNo, s32 dataNum, s16 modelId, s16 *heroLen)
{
    s32 file = dataNum & 0xFFFF;

    if ((dataNum & 0xFFFF0000) != DATADIR_M445 || CharGuestGet(charNo) < 0 || HuDataRedirectHas(dataNum)) {
        return dataNum;
    }
    if (heroLen != NULL) { /* how long the hero's move is: the game waits for its end, so the stand-in takes as long */
        s16 motId = Hu3DJointMotionFile(modelId, dataNum);

        *heroLen = Hu3DMotionMotionMaxTimeGet(motId);
        Hu3DMotionKill(motId);
    }
    switch (file >> 3) { /* eight files per move, one for each hero */
        case 0: /* gets the hammer */
            return DATA_MAKE_NUM(DATADIR_MARIOMOT, 90);
        case 1: /* holds the hammer (arms only) */
            return DATA_MAKE_NUM(DATADIR_MARIOMOT, 88);
        case 2: /* swings the hammer */
            return DATA_MAKE_NUM(DATADIR_MARIOMOT, 7);
        default:
            return DATA_MAKE_NUM(DATADIR_MARIOMOT, 0);
    }
}

void fn_1_550(void)
{
    float var_f31;
    float var_f30;
    float var_f29;
    UnkM445Struct_00 *temp_r26;
    UnkM445Struct_01 *temp_r25;
    UnkM445Struct_02 *temp_r31;
    omObjData *temp_r24;
    Process *var_r22;
    ANIMDATA *var_r20;
    ANIMDATA *sp38[4];
    void *var_r29;
    s16 var_r30;
    s32 var_r23;
    s32 var_r21;
    Vec sp2C;
    Vec sp20;
    s32 i;
    s32 j;

    nMap = 0;
    HuAudSndGrpSet(0x47);
    sp2C.x = 0.0f;
    sp2C.y = 998.0f;
    sp2C.z = 1551.0f;
    sp20.x = 0.0f;
    sp20.y = -0.5f;
    sp20.z = -1.0f;
    HuAudFXListnerSetEX(&sp2C, &sp20, 10000.0f, 34.0f*(1.0f/REFRESH_RATE), 0.0f, 300.0f, 300.0f);
    var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 24), MEMORY_DEFAULT_NUM, HEAP_DATA);
    var_r30 = Hu3DModelCreate(var_r29);
    Hu3DModelLayerSet(var_r30, 0);
    Hu3DModelShadowMapSet(var_r30);
    var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 25), MEMORY_DEFAULT_NUM, HEAP_DATA);
    var_r30 = Hu3DModelCreate(var_r29);
    Hu3DModelAttrSet(var_r30, HU3D_ATTR_DISPOFF);
    temp_r24 = omAddObjEx(lbl_1_bss_54, 0x100, 1, 0, -1, fn_1_510);
    MapObject[nMap++] = temp_r24;
    temp_r24->model[0] = var_r30;
    var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 26), MEMORY_DEFAULT_NUM, HEAP_DATA);
    var_r30 = Hu3DModelCreate(var_r29);
    Hu3DModelLayerSet(var_r30, 0);
    Hu3DModelShadowSet(var_r30);
    var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 27), MEMORY_DEFAULT_NUM, HEAP_DATA);
    var_r30 = Hu3DModelCreate(var_r29);
    Hu3DModelLayerSet(var_r30, 0);
    Hu3DModelShadowMapSet(var_r30);
    var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 28), MEMORY_DEFAULT_NUM, HEAP_DATA);
    var_r30 = Hu3DModelCreate(var_r29);
    Hu3DModelAttrSet(var_r30, HU3D_ATTR_DISPOFF);
    temp_r24 = omAddObjEx(lbl_1_bss_54, 0x100, 1, 0, -1, fn_1_510);
    MapObject[nMap++] = temp_r24;
    temp_r24->model[0] = var_r30;
    var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 100), MEMORY_DEFAULT_NUM, HEAP_DATA);
    lbl_1_bss_6E0 = Hu3DModelCreate(var_r29);
    Hu3DModelAttrSet(lbl_1_bss_6E0, HU3D_ATTR_DISPOFF);
    for (i = 0; i < 8; i++) {
        temp_r26 = &lbl_1_bss_288[i];
        temp_r26->unk14 = i;
        temp_r26->unk30 = 0;
        var_r23 = DATA_MAKE_NUM(DATADIR_M445, 38 + i * 5);
        var_r29 = HuDataSelHeapReadNum(var_r23, MEMORY_DEFAULT_NUM, HEAP_DATA);
        var_r30 = Hu3DModelCreate(var_r29);
        temp_r26->unk00 = var_r30;
        for (j = 0, var_r23++; j < 3; j++) {
            var_r29 = HuDataSelHeapReadNum(var_r23++, MEMORY_DEFAULT_NUM, HEAP_DATA);
            temp_r26->unk02[j] = Hu3DJointMotion(var_r30, var_r29);
        }
        Hu3DModelShadowSet(var_r30);
        Hu3DMotionSet(var_r30, temp_r26->unk02[0]);
        Hu3DModelAttrSet(var_r30, HU3D_MOTATTR_LOOP);
        temp_r26->unk48 = lbl_1_data_110[i][0];
        temp_r26->unk4C = lbl_1_data_110[i][1];
        temp_r26->unk50[0] = lbl_1_data_90[i][0];
        temp_r26->unk58[0] = lbl_1_data_90[i][1];
        temp_r26->unk50[1] = lbl_1_data_D0[i][0];
        temp_r26->unk58[1] = lbl_1_data_D0[i][1];
        if (i == 5) {
            var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 81), MEMORY_DEFAULT_NUM, HEAP_DATA);
            lbl_1_bss_6E2 = Hu3DJointMotion(var_r30, var_r29);
            Hu3DMotionSet(var_r30, lbl_1_bss_6E2);
            Hu3DMotionTimeSet(var_r30, 61.0f);
            Hu3DModelAttrSet(var_r30, HU3D_MOTATTR_PAUSE);
        }
        if (i == 6) {
            var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 78), MEMORY_DEFAULT_NUM, HEAP_DATA);
            temp_r26->unk0E = Hu3DJointMotion(var_r30, var_r29);
        }
        if (i == 7) {
            var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 79), MEMORY_DEFAULT_NUM, HEAP_DATA);
            temp_r26->unk0E = Hu3DJointMotion(var_r30, var_r29);
            var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 80), MEMORY_DEFAULT_NUM, HEAP_DATA);
            temp_r26->unk10 = Hu3DJointMotion(var_r30, var_r29);
        }
        temp_r26->unk18 = nMap;
        var_r29 = HuDataSelHeapReadNum(var_r23, MEMORY_DEFAULT_NUM, HEAP_DATA);
        var_r30 = Hu3DModelCreate(var_r29);
        Hu3DModelAttrSet(var_r30, HU3D_ATTR_DISPOFF);
        temp_r24 = MapObject[nMap++] = omAddObjEx(lbl_1_bss_54, 0x100, 1, 0, -1, fn_1_510);
        temp_r24->model[0] = var_r30;
        temp_r24->trans.x = temp_r26->unk48;
        temp_r24->trans.y = 0.0f;
        temp_r24->trans.z = temp_r26->unk4C;
        var_r22 = HuPrcChildCreate(fn_1_1C64, 0x2000, 0x2000, 0, HuPrcCurrentGet());
        var_r22->user_data = temp_r26;
    }
    HuPrcChildCreate(fn_1_1B0C, 0x2000, 0x2000, 0, HuPrcCurrentGet());
    for (i = 0; i < 10; i++) {
        temp_r25 = &lbl_1_bss_58[i];
        temp_r25->unk2C = i;
        temp_r25->unk30 = -1;
        var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 82), MEMORY_DEFAULT_NUM, HEAP_DATA);
        var_r30 = Hu3DModelCreate(var_r29);
        temp_r25->unk00 = var_r30;
        for (j = 0; j < 4; j++) {
            var_r29 = HuDataSelHeapReadNum(j + DATA_MAKE_NUM(DATADIR_M445, 83), MEMORY_DEFAULT_NUM, HEAP_DATA);
            temp_r25->unk08[j] = Hu3DJointMotion(var_r30, var_r29);
        }
        Hu3DModelAttrSet(var_r30, HU3D_ATTR_DISPOFF);
        var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 82), MEMORY_DEFAULT_NUM, HEAP_DATA);
        var_r30 = Hu3DModelCreate(var_r29);
        temp_r25->unk04 = var_r30;
        for (j = 0; j < 4; j++) {
            var_r29 = HuDataSelHeapReadNum(j + DATA_MAKE_NUM(DATADIR_M445, 87), MEMORY_DEFAULT_NUM, HEAP_DATA);
            temp_r25->unk08[j + 4] = Hu3DJointMotion(var_r30, var_r29);
        }
        Hu3DModelAttrSet(var_r30, HU3D_ATTR_DISPOFF);
        var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 91), MEMORY_DEFAULT_NUM, HEAP_DATA);
        var_r30 = Hu3DModelCreate(var_r29);
        temp_r25->unk02 = var_r30;
        for (j = 0; j < 4; j++) {
            var_r29 = HuDataSelHeapReadNum(j + DATA_MAKE_NUM(DATADIR_M445, 92), MEMORY_DEFAULT_NUM, HEAP_DATA);
            temp_r25->unk08[j + 8] = Hu3DJointMotion(var_r30, var_r29);
        }
        Hu3DModelAttrSet(var_r30, HU3D_ATTR_DISPOFF);
        var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 91), MEMORY_DEFAULT_NUM, HEAP_DATA);
        var_r30 = Hu3DModelCreate(var_r29);
        temp_r25->unk06 = var_r30;
        for (j = 0; j < 4; j++) {
            var_r29 = HuDataSelHeapReadNum(j + DATA_MAKE_NUM(DATADIR_M445, 96), MEMORY_DEFAULT_NUM, HEAP_DATA);
            temp_r25->unk08[j + 12] = Hu3DJointMotion(var_r30, var_r29);
        }
        Hu3DModelAttrSet(var_r30, HU3D_ATTR_DISPOFF);
    }
    for (i = 0; i < 2; i++) {
        temp_r31 = &lbl_1_bss_588[i];
        temp_r31->unk18 = i;
        temp_r31->unk1C = i;
        temp_r31->unk20 = GWPlayerCfg[i].pad_idx;
        if (fn_1_520(temp_r31->unk18) == FALSE) {
            temp_r31->unk00 = CharModelCreate(lbl_1_data_0[GWPlayerCfg[i].character], 2);
        }
        else {
            var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 29), MEMORY_DEFAULT_NUM, HEAP_DATA);
            temp_r31->unk00 = Hu3DModelCreate(var_r29);
        }
        Hu3DModelLayerSet(temp_r31->unk00, 0);
        CharModelStepFxSet(lbl_1_data_0[GWPlayerCfg[i].character], 1);
        CharEffectLayerSet(3);
        temp_r31->unk48 = temp_r31->unk50 = 0.0f;
        if (i != 0) {
            var_f31 = temp_r31->unk4C = fn_1_1858(-90.0f);
        }
        else {
            temp_r31->unk4C = var_f31 = 90.0f;
        }
        temp_r31->unk60 = temp_r31->unk4C;
        if (i != 0) {
            var_f30 = temp_r31->unk34 = 160.0f;
        }
        else {
            var_f30 = temp_r31->unk34 = -160.0f;
        }
        temp_r31->unk38 = 0.0f;
        if (i != 0) {
            var_f29 = temp_r31->unk3C = -45.0f;
        }
        else {
            var_f29 = temp_r31->unk3C = 45.0f;
        }
        temp_r31->unk54 = 50.0f;
        temp_r31->unk5C = temp_r31->unk58 = 0.0f;
        HuSetVecF(&temp_r31->unk70, 0.0, 0.0, 0.0);
        Hu3DModelPosSet(temp_r31->unk00, temp_r31->unk34, temp_r31->unk38, temp_r31->unk3C);
        Hu3DModelRotSet(temp_r31->unk00, temp_r31->unk48, temp_r31->unk4C, temp_r31->unk50);
        Hu3DModelShadowSet(temp_r31->unk00);
        var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 37), MEMORY_DEFAULT_NUM, HEAP_DATA);
        var_r30 = Hu3DModelCreate(var_r29);
        temp_r31->unk06 = var_r30;
        Hu3DModelLayerSet(var_r30, 0);
        Hu3DModelShadowSet(var_r30);
        Hu3DModelPosSet(var_r30, lbl_1_data_60[i].x, lbl_1_data_60[i].y, lbl_1_data_60[i].z);
        Hu3DModelRotSet(var_r30, lbl_1_data_78[i].x, lbl_1_data_78[i].y, lbl_1_data_78[i].z);
        var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 101), MEMORY_DEFAULT_NUM, HEAP_DATA);
        var_r30 = Hu3DModelCreate(var_r29);
        temp_r31->unk02 = var_r30;
        Hu3DMotionSpeedSet(var_r30, 1.4f);
        Hu3DModelLayerSet(var_r30, 1);
        Hu3DModelAttrSet(var_r30, HU3D_ATTR_DISPOFF);
        if (fn_1_520(temp_r31->unk18) == FALSE) {
            m445SwingLen[i] = 0;
            for (j = 0; j < 8; j++) {
                var_r21 = lbl_1_data_40[j];
                if ((var_r21 & ~0xFFFF) == DATADIR_M445) {
                    var_r21 += GWPlayerCfg[i].character;
                }
                temp_r31->unk08[j] = CharMotionCreate(lbl_1_data_0[GWPlayerCfg[i].character],
                    M445GuestMot(lbl_1_data_0[GWPlayerCfg[i].character], var_r21, temp_r31->unk00, (j == 5) ? &m445SwingLen[i] : NULL));
            }
            CharMotionSet(lbl_1_data_0[GWPlayerCfg[i].character], temp_r31->unk08[0]);
            if (m445SwingLen[i] > 0
                && (CharGuestGet(GWPlayerCfg[i].character) == CHAR_GUEST_BOWSER || CharGuestIsPangoro(GWPlayerCfg[i].character))) {
                temp_r31->unk08[4] = HU3D_MOTID_NONE; /* QA11: their move 88 holds the legs too, they would slide: no overlay */
            }
        }
        else {
            for (j = 0; j < 7; j++) {
                var_r29 = HuDataSelHeapReadNum(j + DATA_MAKE_NUM(DATADIR_M445, 30), MEMORY_DEFAULT_NUM, HEAP_DATA);
                temp_r31->unk08[j] = Hu3DJointMotion(temp_r31->unk00, var_r29);
            }
            Hu3DMotionSet(temp_r31->unk00, temp_r31->unk08[0]);
            CharNpcDustSet(temp_r31->unk00, temp_r31->unk08[1], 0, 9);
            CharNpcDustSet(temp_r31->unk00, temp_r31->unk08[2], 1, 9);
            if (BowserModeDuelCover(temp_r31->unk00, m445BowserMove, 7, M445_BOWSER_SCALE, 0.0f)) {
                BowserModeDuelCoverMove(0); /* v17z96: Bowser stands in the Koopa Kid's place */
            }
        }
        Hu3DModelAttrSet(temp_r31->unk00, HU3D_MOTATTR_LOOP);
        if (i == 0) {
            var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_MGCONST, 22), MEMORY_DEFAULT_NUM, HEAP_DATA);
            sp38[0] = HuSprAnimRead(var_r29);
            var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_MGCONST, 23), MEMORY_DEFAULT_NUM, HEAP_DATA);
            sp38[1] = HuSprAnimRead(var_r29);
            var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_MGCONST, 51), MEMORY_DEFAULT_NUM, HEAP_DATA);
            sp38[3] = HuSprAnimRead(var_r29);
        }
        if (fn_1_520(temp_r31->unk18) == FALSE) {
            var_r29 = HuDataSelHeapReadNum(GWPlayerCfg[i].character + DATADIR_MGCONST, MEMORY_DEFAULT_NUM, HEAP_DATA);
        }
        else {
            var_r29 = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_M445, 102), MEMORY_DEFAULT_NUM, HEAP_DATA);
        }
        sp38[2] = HuSprAnimRead(var_r29);
        temp_r31->unk04 = HuSprGrpCreate(5);
        var_r30 = HuSprCreate(sp38[0], 0x1000, 0);
        HuSprGrpMemberSet(temp_r31->unk04, 0, var_r30);
        HuSprPosSet(temp_r31->unk04, 0, 0.0f, 0.0f);
        var_r30 = HuSprCreate(sp38[1], 0x1001, 0);
        HuSprGrpMemberSet(temp_r31->unk04, 1, var_r30);
        HuSprPosSet(temp_r31->unk04, 1, 0.0f, 0.0f);
        HuSprTPLvlSet(temp_r31->unk04, 1, 0.5f);
        HuSprColorSet(temp_r31->unk04, 1, 0, 0, 0);
        var_r30 = HuSprCreate(sp38[2], 0x1000, 0);
        HuSprGrpMemberSet(temp_r31->unk04, 2, var_r30);
        HuSprPosSet(temp_r31->unk04, 2, -36.0f, -2.0f);
        var_r30 = HuSprCreate(sp38[3], 0x1000, 0);
        HuSprGrpMemberSet(temp_r31->unk04, 3, var_r30);
        HuSprPosSet(temp_r31->unk04, 3, 16.0f, 2.0f);
        var_r30 = HuSprCreate(sp38[3], 0x1000, 0);
        HuSprGrpMemberSet(temp_r31->unk04, 4, var_r30);
        HuSprPosSet(temp_r31->unk04, 4, -4.0f, 2.0f);
        HuSprAttrSet(temp_r31->unk04, 4, 4);
        HuSprGrpPosSet(temp_r31->unk04, i * 438 + 73, 61.0f);
        temp_r31->unk30 = 0;
        fn_1_5664(temp_r31, temp_r31->unk30);
        fn_1_55F0();
        CharMotionDataClose(lbl_1_data_0[GWPlayerCfg[i].character]);
        var_r22 = HuPrcChildCreate(fn_1_6268, 0x2000, 0x3000, 0, HuPrcCurrentGet());
        var_r22->user_data = temp_r31;
    }
    var_r20 = HuSprAnimRead(HuDataReadNum(DATA_MAKE_NUM(DATADIR_EFFECT, 3), MEMORY_DEFAULT_NUM));
    var_r30 = Hu3DParticleCreate(var_r20, 3);
    Hu3DModelPosSet(var_r30, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(var_r30, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(var_r30, 4);
    Hu3DParticleColSet(var_r30, 0xFF, 0xFF, 0xFF);
    Hu3DParticleScaleSet(var_r30, 0.0f);
    Hu3DParticleHookSet(var_r30, fn_1_7FC0);
    HuDataDirClose(DATADIR_EFFECT);
    lbl_1_bss_6C8 = 0;
    lbl_1_bss_6CC[0] = frandmod(25);
    lbl_1_bss_6CC[1] = frandmod(25) + 30;
    lbl_1_bss_6CC[2] = 1000;
    HuPrcChildCreate(fn_1_89B8, 0x1000, 0x1000, 0, HuPrcCurrentGet());
}

float fn_1_1858(float arg0)
{
    while (arg0 >= 360.0f || arg0 < 0.0f) {
        if (arg0 >= 360.0f) {
            arg0 -= 360.0f;
        }
        if (arg0 < 0.0f) {
            arg0 += 360.0f;
        }
    }
    return arg0;
}

UnkM445Struct_01 *fn_1_18D8(void)
{
    UnkM445Struct_01 *var_r30;
    s32 i;

    for (i = 0; i < 10; i++) {
        var_r30 = &lbl_1_bss_58[i];
        if (var_r30->unk30 == -1) {
            break;
        }
    }
    if (i >= 10) {
        var_r30 = NULL;
    }
    return var_r30;
}

void fn_1_1934(void)
{
    UnkM445Struct_04 *var_r31;

    var_r31 = HuPrcCurrentGet()->user_data;
    HuMemDirectFree(var_r31);
}

void fn_1_1968(void)
{
    float var_f31;
    float var_f30;
    UnkM445Struct_04 *temp_r31;
    s32 i;

    temp_r31 = HuPrcCurrentGet()->user_data;
    HuPrcDestructorSet(fn_1_1934);
    switch (temp_r31->unk04) {
        case 0:
            var_f31 = -140.0f / temp_r31->unk0C;
            var_f30 = 0.0f / temp_r31->unk0C;
            break;
        default:
            var_f31 = 0.0f;
            var_f30 = 0.0f;
            break;
    }
    for (i = temp_r31->unk0C; i != 0; i--) {
        temp_r31->unk00->unk18 += var_f31;
        temp_r31->unk00->unk20 += var_f30;
        HuPrcVSleep();
    }
    while (temp_r31->unk08 == 0) {
        HuPrcVSleep();
    }
    for (i = temp_r31->unk0C; i != 0; i--) {
        temp_r31->unk00->unk18 -= var_f31;
        temp_r31->unk00->unk20 -= var_f30;
        HuPrcVSleep();
    }
    HuPrcKill(HuPrcCurrentGet());
    while (TRUE) {
        HuPrcVSleep();
    }
}

s32 fn_1_1AD0(s32 arg0)
{
    s32 var_r31;

    if (arg0 < 20) {
        var_r31 = 3;
    }
    else if (arg0 < 40) {
        var_r31 = 4;
    }
    else {
        var_r31 = 5;
    }
    return var_r31;
}

void fn_1_1B0C(void)
{
    UnkM445Struct_00 *temp_r30;
    s32 spC;
    s32 sp8;
    s32 var_r29;
    s32 var_r28;
    s32 i;

    spC = -1;
    sp8 = 0;
    while (lbl_1_bss_6DC < 3) {
        HuPrcVSleep();
    }
    while (TRUE) {
        if (lbl_1_bss_6DC >= 4) {
            break;
        }
        for (i = 0, var_r28 = 0; i < 8; i++) {
            temp_r30 = &lbl_1_bss_288[i];
            if (temp_r30->unk34 != 0) {
                var_r28++;
            }
        }
        if (var_r28 < fn_1_1AD0(lbl_1_bss_6D8 / REFRESH_RATE)) {
            var_r29 = frandmod(8) + 1;
            i = 0;
            while (TRUE) {
                temp_r30 = &lbl_1_bss_288[i];
                if (temp_r30->unk34 == 0) {
                    var_r29--;
                }
                if (var_r29 == 0) {
                    break;
                }
                i++;
                if (i >= 8) {
                    i = 0;
                }
            }
            temp_r30->unk34 = 1;
            HuPrcSleep(60);
        }
        HuPrcVSleep();
    }
    HuPrcKill(HuPrcCurrentGet());
    while (TRUE) {
        HuPrcVSleep();
    }
}

void fn_1_1C64(void)
{
    UnkM445Struct_00 *temp_r31;
    UnkM445Struct_01 *var_r25;
    UnkM445Struct_01 *var_r29;
    s32 var_r23;
    s32 var_r26;

    temp_r31 = HuPrcCurrentGet()->user_data;
    temp_r31->unk1C = 0;
    temp_r31->unk34 = 0;
    while (TRUE) {
        while (temp_r31->unk34 == 0) {
            HuPrcVSleep();
        }
        temp_r31->unk20[0] = temp_r31->unk20[1] = 0;
        temp_r31->unk0C = 0;
        if (temp_r31->unk14 == 5 || temp_r31->unk14 == 7) {
            temp_r31->unk0C = 4;
        }
        var_r25 = fn_1_18D8();
        var_r25->unk30 = temp_r31->unk14;
        var_r25->unk34 = 0;
        temp_r31->unk3C = var_r25->unk2C;
        temp_r31->unk40 = -1;
        if (lbl_1_bss_6CC[lbl_1_bss_6C8] < lbl_1_bss_6D8 / REFRESH_RATE) {
            temp_r31->unk38 = 1;
            if (lbl_1_data_260[temp_r31->unk14] == 1) {
                lbl_1_bss_6C8++;
            }
            if (temp_r31->unk14 == 5 || temp_r31->unk14 == 7) {
                var_r25->unk28 = var_r25->unk04;
            }
            else {
                var_r25->unk28 = var_r25->unk00;
            }
        }
        else {
            temp_r31->unk38 = 0;
            if (temp_r31->unk14 == 5 || temp_r31->unk14 == 7) {
                var_r25->unk28 = var_r25->unk06;
            }
            else {
                var_r25->unk28 = var_r25->unk02;
            }
            temp_r31->unk0C += 8;
        }
        Hu3DModelAttrReset(var_r25->unk28, HU3D_ATTR_DISPOFF);
        Hu3DModelHookSet(temp_r31->unk00, lbl_1_data_220[temp_r31->unk14][0], var_r25->unk28);
        Hu3DMotionSet(var_r25->unk28, var_r25->unk08[temp_r31->unk0C]);
        if (lbl_1_data_260[temp_r31->unk14] > 1) {
            var_r29 = fn_1_18D8();
            var_r29->unk30 = temp_r31->unk14;
            var_r29->unk34 = 0;
            temp_r31->unk40 = var_r29->unk2C;
            if (lbl_1_bss_6CC[lbl_1_bss_6C8] < lbl_1_bss_6D8 / REFRESH_RATE) {
                lbl_1_bss_6C8++;
                if (temp_r31->unk14 == 5 || temp_r31->unk14 == 7) {
                    var_r29->unk28 = var_r29->unk04;
                }
                else {
                    var_r29->unk28 = var_r29->unk00;
                }
            }
            else {
                if (temp_r31->unk14 == 5 || temp_r31->unk14 == 7) {
                    var_r29->unk28 = var_r29->unk06;
                }
                else {
                    var_r29->unk28 = var_r29->unk02;
                }
            }
            Hu3DModelAttrReset(var_r29->unk28, HU3D_ATTR_DISPOFF);
            Hu3DModelHookSet(temp_r31->unk00, lbl_1_data_220[temp_r31->unk14][1], var_r29->unk28);
            Hu3DMotionSet(var_r29->unk28, var_r29->unk08[temp_r31->unk0C]);
        }
        temp_r31->unk1C = 1;
        temp_r31->unk44 = 0;
        switch (temp_r31->unk14) {
            case 0:
            case 1:
            case 3:
                fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x751);
                break;
            case 6:
                fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x753);
                break;
            default:
                fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x752);
                break;
        }
        if (temp_r31->unk14 == 7 && temp_r31->unk38 == 0) {
            Hu3DMotionSet(temp_r31->unk00, temp_r31->unk0E);
        }
        else {
            Hu3DMotionSet(temp_r31->unk00, temp_r31->unk02[1]);
        }
        Hu3DModelAttrReset(temp_r31->unk00, HU3D_MOTATTR_LOOP | HU3D_MOTATTR_REV);
        while (!Hu3DMotionEndCheck(temp_r31->unk00)) {
            temp_r31->unk44++;
            HuPrcVSleep();
        }
        if (lbl_1_bss_6DC >= 4) {
            break;
        }
        if (temp_r31->unk14 == 7 && temp_r31->unk38 == 0) {
            Hu3DMotionSet(temp_r31->unk00, temp_r31->unk10);
        }
        else if (temp_r31->unk14 == 6 && temp_r31->unk38 == 0) {
            Hu3DMotionSet(temp_r31->unk00, temp_r31->unk0E);
        }
        else {
            Hu3DMotionSet(temp_r31->unk00, temp_r31->unk02[2]);
        }
        var_r23 = REFRESH_RATE*2.5f;
        Hu3DMotionSet(var_r25->unk28, var_r25->unk08[temp_r31->unk0C + 1]);
        Hu3DModelAttrSet(var_r25->unk28, HU3D_MOTATTR_PAUSE);
        if (temp_r31->unk14 == 6) {
            HuPrcSleep(12);
            Hu3DModelAttrReset(var_r25->unk28, HU3D_MOTATTR_PAUSE | HU3D_MOTATTR_REV);
            if (temp_r31->unk38 != 0) {
                fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x758);
            }
            else {
                fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x757);
            }
        }
        if (temp_r31->unk14 == 7) {
            HuPrcSleep(11);
            Hu3DModelAttrReset(var_r25->unk28, HU3D_MOTATTR_PAUSE | HU3D_MOTATTR_REV);
            fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x754);
            Hu3DModelAttrReset(lbl_1_bss_6E0, HU3D_ATTR_DISPOFF);
            Hu3DMotionTimeSet(lbl_1_bss_6E0, 0.0f);
        }
        while (!Hu3DMotionEndCheck(temp_r31->unk00)) {
            temp_r31->unk44++;
            HuPrcVSleep();
        }
        if (temp_r31->unk14 != 6) {
            if (temp_r31->unk38 != 0) {
                fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x758);
            }
            else {
                fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x757);
            }
            Hu3DModelAttrReset(var_r25->unk28, HU3D_MOTATTR_PAUSE | HU3D_MOTATTR_REV);
            if (lbl_1_data_260[temp_r31->unk14] > 1) {
                Hu3DMotionSet(var_r29->unk28, var_r29->unk08[temp_r31->unk0C + 1]);
                Hu3DModelAttrReset(var_r29->unk28, HU3D_MOTATTR_PAUSE | HU3D_MOTATTR_REV);
            }
        }
        while (!Hu3DMotionEndCheck(var_r25->unk28)) {
            HuPrcVSleep();
        }
        var_r25->unk34 = 1;
        Hu3DMotionSet(var_r25->unk28, var_r25->unk08[temp_r31->unk0C + 2]);
        Hu3DModelAttrSet(var_r25->unk28, HU3D_MOTATTR_LOOP);
        if (lbl_1_data_260[temp_r31->unk14] > 1) {
            var_r29->unk34 = 1;
            Hu3DMotionSet(var_r29->unk28, var_r29->unk08[temp_r31->unk0C + 2]);
            Hu3DModelAttrSet(var_r29->unk28, HU3D_MOTATTR_LOOP);
        }
        temp_r31->unk1C = 2;
        var_r26 = var_r23;
        while (TRUE) {
            if (temp_r31->unk20[0] == 1) {
                temp_r31->unk20[0] = 2;
                Hu3DMotionSet(var_r25->unk28, var_r25->unk08[temp_r31->unk0C + 3]);
                Hu3DModelAttrReset(var_r25->unk28, HU3D_MOTATTR_LOOP);
                if (temp_r31->unk38 != 0) {
                    if (temp_r31->unk28 != 0) {
                        fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x75C);
                    }
                    else {
                        fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x75A);
                    }
                }
                else {
                    if (temp_r31->unk28 != 0) {
                        fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x75B);
                    }
                    else {
                        fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x759);
                    }
                }
            }
            if (temp_r31->unk20[1] == 1) {
                temp_r31->unk20[1] = 2;
                Hu3DMotionSet(var_r29->unk28, var_r29->unk08[temp_r31->unk0C + 3]);
                Hu3DModelAttrReset(var_r29->unk28, HU3D_MOTATTR_LOOP);
                if (temp_r31->unk38 != 0) {
                    if (temp_r31->unk2C != 0) {
                        fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x75C);
                    }
                    else {
                        fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x75A);
                    }
                }
                else {
                    if (temp_r31->unk2C != 0) {
                        fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x75B);
                    }
                    else {
                        fn_1_4B8(temp_r31->unk48, temp_r31->unk4C, 0x759);
                    }
                }
            }
            if (temp_r31->unk14 == 6 && temp_r31->unk20[0] == 2 && Hu3DMotionTimeGet(var_r25->unk28) == 12.0f) {
                break;
            }
            if (lbl_1_data_260[temp_r31->unk14] > 1) {
                if (var_r26 <= 0) {
                    break;
                }
                if (Hu3DMotionEndCheck(var_r25->unk28) && Hu3DMotionEndCheck(var_r29->unk28)) {
                    break;
                }
            }
            else {
                if (var_r26 <= 0) {
                    break;
                }
                if (Hu3DMotionEndCheck(var_r25->unk28)) {
                    break;
                }
            }
            HuPrcVSleep();
            var_r26--;
        }
        temp_r31->unk1C = 0;
        var_r25->unk34 = 0;
        if (temp_r31->unk14 != 6) {
            if (temp_r31->unk20[0] == 0) {
                Hu3DMotionSet(var_r25->unk28, var_r25->unk08[temp_r31->unk0C + 1]);
                Hu3DMotionTimeSet(var_r25->unk28, Hu3DMotionMaxTimeGet(var_r25->unk28));
                Hu3DMotionSpeedSet(var_r25->unk28, 2.0f);
                Hu3DModelAttrSet(var_r25->unk28, HU3D_MOTATTR_REV);
                Hu3DModelAttrReset(var_r25->unk28, HU3D_MOTATTR_LOOP);
            }
            if (lbl_1_data_260[temp_r31->unk14] > 1 && temp_r31->unk20[1] == 0) {
                var_r29->unk34 = 0;
                Hu3DMotionSet(var_r29->unk28, var_r29->unk08[temp_r31->unk0C + 1]);
                Hu3DMotionTimeSet(var_r29->unk28, Hu3DMotionMaxTimeGet(var_r29->unk28));
                Hu3DMotionSpeedSet(var_r29->unk28, 2.0f);
                Hu3DModelAttrSet(var_r29->unk28, HU3D_MOTATTR_REV);
                Hu3DModelAttrReset(var_r29->unk28, HU3D_MOTATTR_LOOP);
            }
            if (lbl_1_data_260[temp_r31->unk14] > 1) {
                while (!Hu3DMotionEndCheck(var_r25->unk28) || !Hu3DMotionEndCheck(var_r29->unk28)) {
                    HuPrcVSleep();
                }
            }
            else {
                while (!Hu3DMotionEndCheck(var_r25->unk28)) {
                    HuPrcVSleep();
                }
            }
        }
        Hu3DMotionSpeedSet(var_r25->unk28, 1.0f);
        if (lbl_1_data_260[temp_r31->unk14] > 1) {
            Hu3DMotionSpeedSet(var_r29->unk28, 1.0f);
        }
        Hu3DModelAttrSet(temp_r31->unk00, HU3D_MOTATTR_REV);
        if (temp_r31->unk14 == 6 && temp_r31->unk20[0] == 0) {
            HuPrcSleep(26);
            Hu3DMotionSet(var_r25->unk28, var_r25->unk08[temp_r31->unk0C + 1]);
            Hu3DMotionTimeSet(var_r25->unk28, Hu3DMotionMaxTimeGet(var_r25->unk28));
            Hu3DMotionSpeedSet(var_r25->unk28, 2.0f);
            Hu3DModelAttrSet(var_r25->unk28, HU3D_MOTATTR_REV);
            Hu3DModelAttrReset(var_r25->unk28, HU3D_MOTATTR_LOOP);
        }
        while (!Hu3DMotionEndCheck(temp_r31->unk00)) {
            HuPrcVSleep();
        }
        var_r25->unk30 = -1;
        Hu3DModelAttrSet(var_r25->unk28, HU3D_ATTR_DISPOFF);
        if (lbl_1_data_260[temp_r31->unk14] > 1) {
            var_r29->unk30 = -1;
            Hu3DModelAttrSet(var_r29->unk28, HU3D_ATTR_DISPOFF);
        }
        Hu3DModelHookReset(temp_r31->unk00);
        Hu3DMotionSet(temp_r31->unk00, temp_r31->unk02[0]);
        Hu3DModelAttrSet(temp_r31->unk00, HU3D_MOTATTR_LOOP);
        temp_r31->unk34 = 0;
        HuPrcVSleep();
    }
}

// identical to m411Dll/main.c::fn_1_5D58
s8 fn_1_2BF4(s32 arg0, s32 arg1)
{
    UnkM445Struct_02 *temp_r31;
    s8 var_r30;

    temp_r31 = &lbl_1_bss_588[arg0];
    if (!GWPlayerCfg[arg0].iscom) {
        (arg1 != 0) ? (var_r30 = HuPadStkY[temp_r31->unk20]) : (var_r30 = HuPadStkX[temp_r31->unk20]);
    }
    else {
        (arg1 != 0) ? (var_r30 = temp_r31->unk7D) : (var_r30 = temp_r31->unk7C);
    }
    return var_r30;
}

void fn_1_2CAC(Vec *arg0, float arg1, float arg2)
{
    float temp_f29;

    temp_f29 = sqrtf(arg0->x * arg0->x + arg0->z * arg0->z);
    temp_f29 *= arg2;
    arg0->x = temp_f29 * sind(arg1);
    arg0->z = temp_f29 * cosd(arg1);
}

// similar to m414Dll/main.c::fn_1_5554
// TODO: update other files (m414 and m411).
s8 fn_1_2E68(s32 arg0, s32 arg1)
{
    UnkM445Struct_02 *temp_r31;
    s8 var_r30;

    temp_r31 = &lbl_1_bss_588[arg0];
    var_r30 = 0;
    if (!GWPlayerCfg[arg0].iscom && lbl_1_bss_6DC < 4) {
        (arg1 != 0) ? (var_r30 = HuPadStkY[temp_r31->unk20]) : (var_r30 = HuPadStkX[temp_r31->unk20]);
    }
    else {
        (arg1 != 0) ? (var_r30 = temp_r31->unk7D) : (var_r30 = temp_r31->unk7C);
    }
    return var_r30;
}

u8 fn_1_2F38(s32 arg0, s32 arg1)
{
    UnkM445Struct_02 *temp_r31;
    s8 var_r30;

    temp_r31 = &lbl_1_bss_588[arg0];
    var_r30 = 0;
    if (lbl_1_bss_6DC < 4) {
        if (!GWPlayerCfg[arg0].iscom) {
            (arg1 != 0) ? (var_r30 = HuPadTrigR[temp_r31->unk20]) : (var_r30 = HuPadTrigL[temp_r31->unk20]);
        }
        else {
            (arg1 != 0) ? (var_r30 = temp_r31->unk7E) : (var_r30 = temp_r31->unk7F);
        }
    }
    return var_r30;
}

u16 fn_1_3010(s32 arg0)
{
    UnkM445Struct_02 *temp_r31;
    u16 var_r30;

    temp_r31 = &lbl_1_bss_588[arg0];
    var_r30 = 0;
    if (lbl_1_bss_6DC < 4) {
        if (!GWPlayerCfg[arg0].iscom) {
            var_r30 = HuPadBtnDown[temp_r31->unk20];
        }
        else {
            var_r30 = temp_r31->unk82;
        }
    }
    return var_r30;
}

u16 fn_1_3094(s32 arg0)
{
    UnkM445Struct_02 *temp_r31;
    u16 var_r30;

    temp_r31 = &lbl_1_bss_588[arg0];
    if (lbl_1_bss_6DC < 4) {
        if (!GWPlayerCfg[arg0].iscom) {
            var_r30 = HuPadBtn[temp_r31->unk20];
        }
        else {
            var_r30 = temp_r31->unk80;
        }
    }
    return var_r30;
}

s32 fn_1_3114(UnkM445Struct_02 *arg0, float arg1, float arg2, float arg3)
{
    Vec sp30;
    Vec sp24;
    Vec sp18;
    s32 var_r28;
    float var_f27;
    float var_f28;
    UnkM445Struct_02 *temp_r31;
    s32 i;

    var_r28 = -1;
    for (i = 0, var_f28 = 10000.0f; i < 2; i++) {
        if (i == arg0->unk18) {
            continue;
        }
        temp_r31 = &lbl_1_bss_588[i];
        HuSetVecF(&sp30, arg1, arg2, arg3);
        HuSetVecF(&sp24, temp_r31->unk34, temp_r31->unk38, temp_r31->unk3C);
        HuSubVecF(&sp18, &sp30, &sp24);
        if ((var_f27 = sqrtf(sp18.x * sp18.x + sp18.y * sp18.y + sp18.z * sp18.z)) < arg0->unk54 + temp_r31->unk54 && var_f27 < var_f28) {
            var_f28 = var_f27;
            var_r28 = i;
        }
    }
    return var_r28;
}

s32 fn_1_3334(UnkM445Struct_02 *arg0, s32 *arg1)
{
    Vec sp30;
    Vec sp24;
    Vec sp18;
    float var_f27;
    float var_f28;
    UnkM445Struct_02 *temp_r31;
    s32 var_r27;
    s32 var_r28;
    s32 i;

    var_r27 = -1;
    for (i = 0, var_f28 = 10000.0f, var_r28 = 0; i < 2; i++) {
        if (i == arg0->unk18) {
            continue;
        }
        temp_r31 = &lbl_1_bss_588[i];
        HuSetVecF(&sp30, arg0->unk34, arg0->unk38, arg0->unk3C);
        HuSetVecF(&sp24, temp_r31->unk34, temp_r31->unk38, temp_r31->unk3C);
        HuSubVecF(&sp18, &sp30, &sp24);
        if ((var_f27 = sqrtf(sp18.x * sp18.x + sp18.y * sp18.y + sp18.z * sp18.z)) < arg0->unk54 + temp_r31->unk54) {
            var_r28++;
            if (var_f27 < var_f28) {
                var_f28 = var_f27;
                var_r27 = i;
            }
        }
    }
    *arg1 = var_r28;
    return var_r27;
}

void fn_1_3548(UnkM445Struct_02 *arg0)
{
    Vec spA8;
    Vec sp9C;
    Vec sp90;
    s32 sp68;
    s32 var_r25;
    s32 temp_r24;
    float sp64;
    float sp60;
    float sp5C;
    float sp58;
    float sp54;
    float sp50;
    float sp4C;
    float var_f20;
    float var_f27;
    float var_f26;
    float var_f25;
    UnkM445Struct_02 *var_r30;
    UnkM445Struct_02 *temp_r27;
    s32 i;

    temp_r24 = fn_1_3334(arg0, &sp68);
    if (temp_r24 == -1) {
        return;
    }
    var_f20 = fn_1_1858(atan2d(arg0->unk34 - arg0->unk40, arg0->unk3C - arg0->unk44));
    sp58 = var_f27 = arg0->unk40;
    sp54 = var_f26 = arg0->unk44;
    sp4C = 1.0f;
    var_r25 = 1.0f + 10.0f / sp4C;
    while (var_r25 != 0) {
        var_f27 += sp4C * sind(var_f20);
        var_f26 += sp4C * cosd(var_f20);
        HuSetVecF(&spA8, var_f27, arg0->unk38, var_f26);
        for (i = 0; i < 2; i++) {
            if (i != arg0->unk18) {
                var_r30 = &lbl_1_bss_588[i];
                HuSetVecF(&sp9C, var_r30->unk34, var_r30->unk38, var_r30->unk3C);
                HuSubVecF(&sp90, &spA8, &sp9C);
                if (sqrtf(sp90.x * sp90.x + sp90.y * sp90.y + sp90.z * sp90.z) < arg0->unk54 + var_r30->unk54) {
                    break;
                }
            }
        }
        if (i < 2) {
            break;
        }
        AddX = 0.0f;
        AddZ = 0.0f;
        MapWall(arg0->unk54, var_f27, arg0->unk38 + arg0->unk54, var_f26);
        if (AddX + AddZ != 0.0f) {
            goto block_end;
        }
        sp58 = var_f27;
        sp54 = var_f26;
        var_r25--;
    }
    var_f20 = fn_1_1858(atan2d(arg0->unk34 - arg0->unk40, arg0->unk3C - arg0->unk44));
    var_f25 = fn_1_1858(atan2d(var_r30->unk34 - arg0->unk40, var_r30->unk3C - arg0->unk44));
    sp60 = var_f20 - var_f25;
    if (sp60 > 0.0f) {
        sp5C = -0.5f;
    }
    else {
        sp5C = 0.5f;
    }
    if (ABS_INV(var_f20 - var_f25) > 180.0f) {
        sp5C = -sp5C;
    }
    var_f25 = fn_1_1858(atan2d(arg0->unk40 - var_r30->unk34, arg0->unk44 - var_r30->unk3C));
    sp50 = 0.8f * arg0->unk58;
    temp_r24 = var_r30->unk18;
    sp64 = arg0->unk54 + var_r30->unk54 + 1.0f;
    while (TRUE) {
        var_f27 = var_r30->unk34 + sp64 * sind(var_f25);
        var_f26 = var_r30->unk3C + sp64 * cosd(var_f25);
        HuSetVecF(&spA8, var_f27, 0.0, var_f26);
        for (i = 0; i < 2; i++) {
            if (i != arg0->unk18 && i != temp_r24) {
                temp_r27 = &lbl_1_bss_588[i];
                HuSetVecF(&sp9C, temp_r27->unk34, 0.0, temp_r27->unk3C);
                HuSubVecF(&sp90, &spA8, &sp9C);
                if (sqrtf(sp90.x * sp90.x + sp90.z * sp90.z) < arg0->unk54 + temp_r27->unk54) {
                    break;
                }
            }
        }
        if (i < 2) {
            break;
        }
        AddX = 0.0f;
        AddZ = 0.0f;
        MapWall(arg0->unk54, var_f27, arg0->unk38 + arg0->unk54, var_f26);
        if (AddX + AddZ >= 5.0f) {
            break;
        }
        sp58 = var_f27;
        sp54 = var_f26;
        HuSetVecF(&spA8, arg0->unk40, 0.0, arg0->unk44);
        HuSetVecF(&sp9C, var_f27, 0.0, var_f26);
        HuSubVecF(&sp90, &spA8, &sp9C);
        if (sqrtf(sp90.x * sp90.x + sp90.z * sp90.z) > sp50) {
            break;
        }
        var_f25 += sp5C;
    }
block_end:
    arg0->unk34 = sp58;
    arg0->unk3C = sp54;
}

float fn_1_42A0(float arg0, float arg1, float arg2)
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

BOOL fn_1_43A4(UnkM445Struct_02 *arg0, float arg1, float arg2)
{
    Vec sp2C;
    Vec sp20;
    Vec sp14;
    BOOL var_r30;

    var_r30 = FALSE;
    HuSetVecF(&sp2C, arg0->unk34 + 120.0 * sind(arg0->unk4C), 0.0, arg0->unk3C + 120.0 * cosd(arg0->unk4C));
    HuSetVecF(&sp20, arg1, 0.0, arg2);
    HuSubVecF(&sp14, &sp2C, &sp20);
    if (sqrtf(sp14.x * sp14.x + sp14.z * sp14.z) < 80.0f) {
        var_r30 = TRUE;
    }
    return var_r30;
}

void fn_1_45D0(UnkM445Struct_02 *arg0)
{
    Vec spC8;
    Vec spBC;
    Vec spB0;
    float sp64;
    float sp60;
    float sp5C;
    float sp58;
    float sp54;
    float var_f24;
    UnkM445Struct_00 *temp_r30;
    UnkM445Struct_02 *var_r28;
    u32 var_r27;
    s32 i;

    arg0->unk7C = arg0->unk7D = 0;
    arg0->unk7F = arg0->unk7E = 0;
    arg0->unk80 = arg0->unk82 = 0;
    if (arg0->unk18 != 0) {
        var_r28 = &lbl_1_bss_588[0];
    }
    else {
        var_r28 = &lbl_1_bss_588[1];
    }
    switch (GWPlayerCfg[arg0->unk18].diff) {
        case 0:
            var_r27 = 90;
            sp58 = 90.0f;
            sp54 = 0.4f;
            break;
        case 1:
            var_r27 = 95;
            sp58 = 60.0f;
            sp54 = 0.6f;
            break;
        case 2:
            var_r27 = 99;
            sp58 = 30.0f;
            sp54 = 0.8f;
            break;
        default:
            var_r27 = 100;
            sp58 = 10.0f;
            sp54 = 1.0f;
            break;
    }
    for (i = 0, sp5C = 10000.0f; i < 8; i++) {
        temp_r30 = &lbl_1_bss_288[i];
        if (temp_r30->unk1C >= 1 && !(temp_r30->unk44 < sp58)) {
            HuSetVecF(&spC8, arg0->unk34, 0.0, arg0->unk3C);
            HuSetVecF(&spBC, temp_r30->unk48, 0.0, temp_r30->unk4C);
            HuSubVecF(&spB0, &spC8, &spBC);
            var_f24 = sqrtf(spB0.x * spB0.x + spB0.z * spB0.z);
            sp60 = sqrtf(arg0->unk34 * arg0->unk34 + arg0->unk3C * arg0->unk3C);
            if (sp60 < 200.0f) {
                sp60 = 400.0f;
            }
            else {
                sp60 = 600.0f;
            }
            if (sp5C > var_f24 && var_f24 < sp60) {
                HuSetVecF(&spC8, var_r28->unk34, 0.0, var_r28->unk3C);
                HuSetVecF(&spBC, temp_r30->unk48, 0.0, temp_r30->unk4C);
                HuSubVecF(&spB0, &spC8, &spBC);
                if (sqrtf(spB0.x * spB0.x + spB0.z * spB0.z) > 50.0f) {
                    arg0->unk98 = i;
                    sp5C = var_f24;
                }
            }
        }
    }
    if (arg0->unk98 == -1) {
        for (i = 0, sp5C = 10000.0f; i < 8; i++) {
            temp_r30 = &lbl_1_bss_288[i];
            HuSetVecF(&spC8, arg0->unk34, 0.0, arg0->unk3C);
            HuSetVecF(&spBC, temp_r30->unk48, 0.0, temp_r30->unk4C);
            HuSubVecF(&spB0, &spC8, &spBC);
            var_f24 = sqrtf(spB0.x * spB0.x + spB0.z * spB0.z);
            if (sp5C > var_f24 && var_f24 > 200.0f) {
                arg0->unk98 = i;
                sp5C = var_f24;
                sp54 = 0.3f;
            }
        }
    }
    if (arg0->unk98 != -1) {
        temp_r30 = &lbl_1_bss_288[arg0->unk98];
        arg0->unk84 = temp_r30->unk48;
        arg0->unk88 = temp_r30->unk4C;
        HuSetVecF(&spC8, arg0->unk34, 0.0, arg0->unk3C);
        HuSetVecF(&spBC, arg0->unk84, 0.0, arg0->unk88);
        HuSubVecF(&spB0, &spC8, &spBC);
        var_f24 = sqrtf(spB0.x * spB0.x + spB0.z * spB0.z);
        if (var_f24 > 20.0f) {
            sp64 = atan2d(arg0->unk84 - arg0->unk34, arg0->unk88 - arg0->unk3C);
            arg0->unk7C = 50.0 * sind(sp64) * sp54;
            arg0->unk7D = -50.0 * cosd(sp64) * sp54;
        }
        else {
            if (temp_r30->unk1C == 2) {
                for (i = 0; i < lbl_1_data_260[temp_r30->unk14]; i++) {
                    if (temp_r30->unk20[i] == 0) {
                        sp64 = atan2d(temp_r30->unk50[i] - arg0->unk34, temp_r30->unk58[i] - arg0->unk3C);
                        arg0->unk7C = 15.0 * sind(sp64);
                        arg0->unk7D = -15.0 * cosd(sp64);
                    }
                }
            }
            if (frandmod(100) > var_r27) {
                arg0->unk82 |= 0x100;
            }
            arg0->unk98 = -1;
        }
        if (temp_r30->unk1C == 2) {
            if (fn_1_43A4(arg0, temp_r30->unk50[0], temp_r30->unk58[0]) && temp_r30->unk20[0] == 0) {
                arg0->unk82 |= 0x100;
            }
            if (lbl_1_data_260[temp_r30->unk14] > 1 && fn_1_43A4(arg0, temp_r30->unk50[1], temp_r30->unk58[1]) && temp_r30->unk20[1] == 0) {
                arg0->unk82 |= 0x100;
            }
        }
    }
}

void fn_1_557C(void)
{
    s32 j;
    s32 i;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 5; j++) {
            HuSprAttrReset(lbl_1_bss_588[i].unk04, j, HUSPR_ATTR_DISPOFF);
        }
    }
}

void fn_1_55F0(void)
{
    s32 j;
    s32 i;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 5; j++) {
            HuSprAttrSet(lbl_1_bss_588[i].unk04, j, HUSPR_ATTR_DISPOFF);
        }
    }
}

void fn_1_5664(UnkM445Struct_02 *arg0, s32 arg1)
{
    HuSprBankSet(arg0->unk04, 3, arg1 % 10);
    HuSprBankSet(arg0->unk04, 4, arg1 / 10);
    HuSprAttrReset(arg0->unk04, 4, HUSPR_ATTR_DISPOFF);
}

void fn_1_5700(UnkM445Struct_02 *arg0)
{
    Vec sp38;
    Vec sp2C;
    Vec sp20;
    float temp_f27;
    float var_f26;
    float var_f21;
    float var_f20;
    UnkM445Struct_02 *var_r27;
    s32 i;
    s32 var_r28;

    if (lbl_1_bss_6DC == 4) {
        arg0->unk28 = 1;
        for (i = 10, var_f21 = 1.0f; i != 0; i--, var_f21 -= 0.1f) {
            Hu3DModelScaleSet(arg0->unk06, var_f21, var_f21, var_f21);
            HuPrcVSleep();
        }
        Hu3DModelAttrSet(arg0->unk06, HU3D_ATTR_DISPOFF);
        arg0->unk06 = -1;
        Hu3DMotionOverlayReset(arg0->unk00);
        if (lbl_1_bss_588[0].unk06 == -1 && lbl_1_bss_588[1].unk06 == -1) {
            lbl_1_bss_6DC = 5;
        }
        return;
    }
    Hu3DMotionOverlayReset(arg0->unk00);
    arg0->unk7C = arg0->unk7D = 0;
    arg0->unk7F = arg0->unk7E = 0;
    arg0->unk80 = arg0->unk82 = 0;
    var_r28 = 0;
    if (arg0->unk18 == 0) {
        if (arg0->unk34 <= -152.0f) {
            arg0->unk84 = -230.0f;
            arg0->unk88 = 45.0f;
            var_r28 = 1;
        }
        else if (arg0->unk3C > 203.0f || arg0->unk3C < -203.0f) {
            arg0->unk84 = -170.0f;
            arg0->unk88 = arg0->unk3C;
        }
        else {
            arg0->unk84 = arg0->unk34;
            if (arg0->unk3C > 0.0f) {
                arg0->unk88 = 210.0f;
            }
            else {
                arg0->unk88 = -210.0f;
            }
        }
    }
    else {
        if (arg0->unk34 >= 152.0f) {
            arg0->unk84 = 230.0f;
            arg0->unk88 = -45.0f;
            var_r28 = 1;
        }
        else if (arg0->unk3C > 203.0f || arg0->unk3C < -203.0f) {
            arg0->unk84 = 170.0f;
            arg0->unk88 = arg0->unk3C;
        }
        else {
            arg0->unk84 = arg0->unk34;
            if (arg0->unk3C > 0.0f) {
                arg0->unk88 = 210.0f;
            }
            else {
                arg0->unk88 = -210.0f;
            }
        }
    }
    var_r27 = (arg0->unk18 != 0) ? &lbl_1_bss_588[0] : &lbl_1_bss_588[1];
    HuSetVecF(&sp38, arg0->unk34, 0.0, arg0->unk3C);
    HuSetVecF(&sp2C, var_r27->unk34, 0.0, var_r27->unk3C);
    HuSubVecF(&sp20, &sp38, &sp2C);
    var_f26 = sqrtf(sp20.x * sp20.x + sp20.z * sp20.z);
    if (var_f26 <= 110.0f) {
        var_f26 = sqrtf(arg0->unk34 * arg0->unk34 + arg0->unk3C * arg0->unk3C);
        var_f20 = sqrtf(var_r27->unk34 * var_r27->unk34 + var_r27->unk3C * var_r27->unk3C);
        if (lbl_1_bss_4 == -1) {
            temp_f27 = atan2d(arg0->unk34, arg0->unk3C);
            if (var_f26 < 400.0f) {
                if (var_f26 > var_f20) {
                    lbl_1_bss_4 = arg0->unk18;
                    lbl_1_bss_0 = temp_f27;
                    arg0->unk84 = arg0->unk34 + 100.0 * sind(temp_f27);
                    arg0->unk88 = arg0->unk3C + 100.0 * cosd(temp_f27);
                }
            }
            else {
                if (var_f26 < var_f20) {
                    temp_f27 += 180.0f;
                    lbl_1_bss_4 = arg0->unk18;
                    lbl_1_bss_0 = temp_f27;
                    arg0->unk84 = arg0->unk34 + 100.0 * sind(temp_f27);
                    arg0->unk88 = arg0->unk3C + 100.0 * cosd(temp_f27);
                }
            }
        }
        else if (arg0->unk18 == lbl_1_bss_4) {
            OSReport("pno %d dir %f\n", arg0->unk18, lbl_1_bss_0);
            arg0->unk84 = arg0->unk34 + 100.0 * sind(lbl_1_bss_0);
            arg0->unk88 = arg0->unk3C + 100.0 * cosd(lbl_1_bss_0);
        }
    }
    HuSetVecF(&sp38, arg0->unk34, 0.0, arg0->unk3C);
    HuSetVecF(&sp2C, arg0->unk84, 0.0, arg0->unk88);
    HuSubVecF(&sp20, &sp38, &sp2C);
    var_f26 = sqrtf(sp20.x * sp20.x + sp20.z * sp20.z);
    if (var_f26 < 20.0f && var_r28 != 0) {
        arg0->unk24 = 4;
    }
    temp_f27 = atan2d(arg0->unk84 - arg0->unk34, arg0->unk88 - arg0->unk3C);
    arg0->unk7C = 50.0 * sind(temp_f27);
    arg0->unk7D = -50.0 * cosd(temp_f27);
}

void fn_1_6268(void)
{
    Vec sp1D8;
    s32 sp120;
    float sp11C;
    float var_f19;
    UnkM445Struct_02 *temp_r31;
    UnkM445Struct_00 *temp_r30;
    u32 var_r24;
    s32 var_r26;
    s32 var_r28;
    s32 i;

    temp_r31 = HuPrcCurrentGet()->user_data;
    temp_r31->unk24 = 0;
    temp_r31->unk90 = 0;
    temp_r31->unk98 = -1;
    temp_r31->unk28 = 1;
    lbl_1_bss_4 = -1;
    while (lbl_1_bss_6DC == 0) {
        HuPrcVSleep();
    }
    lbl_1_bss_6DC = 2;
    while (lbl_1_bss_6DC == 2) {
        HuPrcVSleep();
    }
    while (TRUE) {
        temp_r31->unk40 = temp_r31->unk34;
        temp_r31->unk44 = temp_r31->unk3C;
        if (temp_r31->unk18 == 1 && BowserModeDuelSeat() != BOWSER_SEAT_NONE) {
            GWPlayerCfg[1].iscom = BowserModeDuelSeat() == BOWSER_SEAT_COM; /* QA4: a controller can drop and come back */
        }
        if (GWPlayerCfg[temp_r31->unk18].iscom == 1) {
            fn_1_45D0(temp_r31);
        }
        if (lbl_1_bss_6DC >= 4) {
            fn_1_5700(temp_r31);
        }
        switch (temp_r31->unk24) {
            case 4:
                goto block_exit_loop;
        }
        if (fn_1_3010(temp_r31->unk18) & 0x100) {
            if (fn_1_520(temp_r31->unk18) == FALSE) {
                Hu3DMotionOverlayReset(temp_r31->unk00);
                CharMotionSet(lbl_1_data_0[GWPlayerCfg[temp_r31->unk18].character], temp_r31->unk08[5]);
                if (m445SwingLen[temp_r31->unk18] > 0) { /* QA11: a guest's stand-in swing lasts as long as a hero's */
                    Hu3DMotionSpeedSet(temp_r31->unk00, Hu3DMotionMaxTimeGet(temp_r31->unk00) / m445SwingLen[temp_r31->unk18]);
                }
            }
            else {
                Hu3DMotionSet(temp_r31->unk00, temp_r31->unk08[4]);
                BowserModeDuelCoverMove(4); /* v17z96 */
                Hu3DMotionSpeedSet(temp_r31->unk00, 1.0f);
            }
            Hu3DModelAttrReset(temp_r31->unk00, HU3D_MOTATTR_LOOP);
            HuPrcSleep(15);
            if (temp_r31->unk18 != 0) {
                fn_1_4B8(temp_r31->unk34, temp_r31->unk3C, 0x75F);
            }
            else {
                fn_1_4B8(temp_r31->unk34, temp_r31->unk3C, 0x75E);
            }
            HuPrcSleep(15);
            HuSetVecF(&sp1D8, temp_r31->unk34 + 120.0 * sind(temp_r31->unk4C), 0.0, temp_r31->unk3C + 120.0 * cosd(temp_r31->unk4C));
            for (i = 0; i < 8; i++) {
                temp_r30 = &lbl_1_bss_288[i];
                if (temp_r30->unk1C == 2) {
                    sp120 = 0;
                    if (fn_1_43A4(temp_r31, temp_r30->unk50[0], temp_r30->unk58[0]) && temp_r30->unk20[0] == 0) {
                        sp120 = 1;
                        temp_r30->unk20[0] = 1;
                        temp_r30->unk28 = temp_r31->unk18;
                        if (temp_r31->unk18 != 0) {
                            fn_1_4B8(temp_r30->unk48, temp_r30->unk4C, 0x75D);
                        }
                        else {
                            fn_1_4B8(temp_r30->unk48, temp_r30->unk4C, 0x750);
                        }
                        Hu3DModelAttrReset(temp_r31->unk02, HU3D_ATTR_DISPOFF);
                        Hu3DMotionTimeSet(temp_r31->unk02, 0.0f);
                        Hu3DModelPosSet(temp_r31->unk02, sp1D8.x, 160.0f, sp1D8.z + 100.0f);
                        if (temp_r30->unk38 != 0) {
                            temp_r31->unk30 += 2;
                        }
                        else {
                            temp_r31->unk30++;
                        }
                        fn_1_5664(temp_r31, temp_r31->unk30);
                    }
                    if (lbl_1_data_260[temp_r30->unk14] > 1 && fn_1_43A4(temp_r31, temp_r30->unk50[1], temp_r30->unk58[1])
                        && temp_r30->unk20[1] == 0) {
                        temp_r30->unk20[1] = 1;
                        temp_r30->unk2C = temp_r31->unk18;
                        if (temp_r31->unk18 != 0) {
                            fn_1_4B8(temp_r30->unk48, temp_r30->unk4C, 0x75D);
                        }
                        else {
                            fn_1_4B8(temp_r30->unk48, temp_r30->unk4C, 0x750);
                        }
                        Hu3DModelAttrReset(temp_r31->unk02, HU3D_ATTR_DISPOFF);
                        Hu3DMotionTimeSet(temp_r31->unk02, 0.0f);
                        Hu3DModelPosSet(temp_r31->unk02, sp1D8.x, 160.0f, sp1D8.z + 100.0f);
                        if (temp_r30->unk38 != 0) {
                            temp_r31->unk30 += 2;
                        }
                        else {
                            temp_r31->unk30++;
                        }
                        fn_1_5664(temp_r31, temp_r31->unk30);
                    }
                }
            }
            while (!Hu3DMotionEndCheck(temp_r31->unk00)) {
                HuPrcVSleep();
            }
            temp_r31->unk24 = 0;
            if (fn_1_520(temp_r31->unk18) == FALSE) {
                CharMotionSet(lbl_1_data_0[GWPlayerCfg[temp_r31->unk18].character], temp_r31->unk08[0]);
                if (m445SwingLen[temp_r31->unk18] > 0) {
                    Hu3DMotionSpeedSet(temp_r31->unk00, 1.0f);
                }
                Hu3DModelAttrSet(temp_r31->unk00, HU3D_MOTATTR_OVL_LOOP);
                if (lbl_1_bss_6DC < 5) {
                    Hu3DMotionOverlaySet(temp_r31->unk00, temp_r31->unk08[4]);
                    Hu3DModelAttrSet(temp_r31->unk00, HU3D_MOTATTR_OVL_LOOP);
                }
            }
            else {
                Hu3DMotionShiftSet(temp_r31->unk00, temp_r31->unk08[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                BowserModeDuelCoverMove(0); /* v17z96 */
                Hu3DMotionShiftSpeedSet(temp_r31->unk00, 1.0f);
            }
        }
        else {
            HuSetVecF(&sp1D8, fn_1_2E68(temp_r31->unk18, 0) / 4.0f, 0.0, -fn_1_2E68(temp_r31->unk18, 1) / 4.0f);
            temp_r31->unk5C = sqrtf(sp1D8.x * sp1D8.x + sp1D8.y * sp1D8.y + sp1D8.z * sp1D8.z);
            if (temp_r31->unk5C >= 0.5f) {
                if (temp_r31->unk5C >= 10.0f) {
                    sp1D8.x /= temp_r31->unk5C;
                    sp1D8.z /= temp_r31->unk5C;
                    temp_r31->unk5C = 10.0f;
                    sp1D8.x = 10.0f * sp1D8.x;
                    sp1D8.z = 10.0f * sp1D8.z;
                }
                temp_r31->unk4C = fn_1_1858(fn_1_42A0(temp_r31->unk4C, atan2d(sp1D8.x, sp1D8.z), 0.4f));
                if (temp_r31->unk5C >= 8.0f) {
                    if (temp_r31->unk24 != 2) {
                        temp_r31->unk24 = 2;
                        if (fn_1_520(temp_r31->unk18) == FALSE) {
                            CharMotionShiftSet(
                                lbl_1_data_0[GWPlayerCfg[temp_r31->unk18].character], temp_r31->unk08[2], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                            if (lbl_1_bss_6DC < 5) {
                                Hu3DMotionOverlaySet(temp_r31->unk00, temp_r31->unk08[4]);
                                Hu3DModelAttrSet(temp_r31->unk00, HU3D_MOTATTR_OVL_LOOP);
                            }
                        }
                        else {
                            Hu3DMotionShiftSet(temp_r31->unk00, temp_r31->unk08[2], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                            BowserModeDuelCoverMove(2); /* v17z96 */
                            Hu3DMotionShiftSpeedSet(temp_r31->unk00, 2.0f);
                        }
                    }
                }
                else if (temp_r31->unk24 != 1) {
                    temp_r31->unk24 = 1;
                    if (fn_1_520(temp_r31->unk18) == FALSE) {
                        CharMotionShiftSet(
                            lbl_1_data_0[GWPlayerCfg[temp_r31->unk18].character], temp_r31->unk08[1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                        if (lbl_1_bss_6DC < 5) {
                            Hu3DMotionOverlaySet(temp_r31->unk00, temp_r31->unk08[4]);
                            Hu3DModelAttrSet(temp_r31->unk00, HU3D_MOTATTR_OVL_LOOP);
                        }
                    }
                    else {
                        Hu3DMotionShiftSet(temp_r31->unk00, temp_r31->unk08[1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                        BowserModeDuelCoverMove(1); /* v17z96 */
                        Hu3DMotionShiftSpeedSet(temp_r31->unk00, 2.0f);
                    }
                }
            }
            else if (temp_r31->unk24 != 0) {
                temp_r31->unk24 = 0;
                if (fn_1_520(temp_r31->unk18) == FALSE) {
                    CharMotionShiftSet(lbl_1_data_0[GWPlayerCfg[temp_r31->unk18].character], temp_r31->unk08[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
                    if (lbl_1_bss_6DC < 5) {
                        Hu3DMotionOverlaySet(temp_r31->unk00, temp_r31->unk08[4]);
                        Hu3DModelAttrSet(temp_r31->unk00, HU3D_MOTATTR_OVL_LOOP);
                    }
                }
                else {
                    Hu3DMotionShiftSet(temp_r31->unk00, temp_r31->unk08[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
                    BowserModeDuelCoverMove(0); /* v17z96 */
                    Hu3DMotionShiftSpeedSet(temp_r31->unk00, 1.0f);
                }
            }
            temp_r31->unk70.x = sp1D8.x;
            temp_r31->unk70.z = sp1D8.z;
            temp_r31->unk58 = temp_r31->unk5C;
            temp_r31->unk34 += temp_r31->unk70.x;
            temp_r31->unk3C += temp_r31->unk70.z;
        }
        if ((temp_r31->unk2C = fn_1_3114(temp_r31, temp_r31->unk34, temp_r31->unk38, temp_r31->unk3C)) != -1) {
            fn_1_3548(temp_r31);
        }
        AddX = 0.0f;
        AddZ = 0.0f;
        MapWall(temp_r31->unk54, temp_r31->unk34, temp_r31->unk38 + temp_r31->unk54, temp_r31->unk3C);
        temp_r31->unk34 += AddX;
        temp_r31->unk3C += AddZ;
        Hu3DModelPosSet(temp_r31->unk00, temp_r31->unk34, temp_r31->unk38, temp_r31->unk3C);
        Hu3DModelRotSet(temp_r31->unk00, temp_r31->unk48, temp_r31->unk4C, temp_r31->unk50);
        HuPrcVSleep();
    }
block_exit_loop:
    lbl_1_bss_6DC = 6;
    if (fn_1_520(temp_r31->unk18) == FALSE) {
        CharMotionShiftSet(lbl_1_data_0[GWPlayerCfg[temp_r31->unk18].character], temp_r31->unk08[0], 0.0f, 2.0f, HU3D_MOTATTR_LOOP);
    }
    else {
        Hu3DMotionShiftSet(temp_r31->unk00, temp_r31->unk08[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        BowserModeDuelCoverMove(0); /* v17z96 */
        Hu3DMotionShiftSpeedSet(temp_r31->unk00, 1.0f);
    }
    var_f19 = 10.0f;
    i = (360.0f - fn_1_1858(temp_r31->unk4C)) / var_f19;
    if (temp_r31->unk4C < 180.0f) {
        i = fn_1_1858(temp_r31->unk4C) / var_f19;
        var_f19 = -var_f19;
    }
    for (; i != 0; i--) {
        temp_r31->unk4C += var_f19;
        Hu3DModelRotSet(temp_r31->unk00, temp_r31->unk48, temp_r31->unk4C, temp_r31->unk50);
        HuPrcVSleep();
    }
    Hu3DModelRotSet(temp_r31->unk00, temp_r31->unk48, 0.0f, temp_r31->unk50);
    while (lbl_1_bss_6DC < 7) {
        HuPrcVSleep();
    }
    if (lbl_1_bss_588->unk30 == lbl_1_bss_588[1].unk30) {
        var_r26 = -1;
    }
    if (lbl_1_bss_588->unk30 < lbl_1_bss_588[1].unk30) {
        var_r26 = 1;
    }
    if (lbl_1_bss_588->unk30 > lbl_1_bss_588[1].unk30) {
        var_r26 = 0;
    }
    var_r24 = HU3D_MOTATTR_NONE;
    if (temp_r31->unk18 != 0) {
        if (fn_1_520(1) == FALSE) {
            if (var_r26 != -1) {
                HuAudSStreamPlay(1);
            }
            else {
                HuAudSStreamPlay(4);
            }
        }
        else {
            if (var_r26 == 0) {
                HuAudSStreamPlay(1);
            }
            else {
                HuAudSStreamPlay(3);
            }
        }
    }
    if (var_r26 == -1) {
        if (fn_1_520(temp_r31->unk18) == FALSE) {
            var_r28 = 7;
        }
        else {
            var_r28 = 6;
        }
    }
    else {
        GWPlayerCoinWinSet(var_r26, 10);
        if (var_r26 == temp_r31->unk18) {
            var_r28 = 6;
        }
        else {
            var_r28 = 7;
        }
    }
    if (fn_1_520(temp_r31->unk18) == FALSE) {
        CharMotionShiftSet(lbl_1_data_0[GWPlayerCfg[temp_r31->unk18].character], temp_r31->unk08[var_r28], 0.0f, 8.0f, var_r24);
    }
    else {
        if (var_r28 == 6) {
            var_r28 = 5;
            var_r24 = HU3D_MOTATTR_LOOP;
        }
        else {
            var_r28 = 6;
            var_r24 = HU3D_MOTATTR_NONE;
        }
        Hu3DMotionShiftSet(temp_r31->unk00, temp_r31->unk08[var_r28], 0.0f, 8.0f, var_r24);
        BowserModeDuelCoverMove(var_r28); /* v17z96 */
        if (var_r28 == 6) {
            for (i = 10, sp11C = 30.0f / i; i != 0; i--) {
                temp_r31->unk4C += sp11C;
                Hu3DModelRotSet(temp_r31->unk00, 0.0f, temp_r31->unk4C, 0.0f);
                HuPrcVSleep();
            }
        }
    }
    while (TRUE) {
        HuPrcVSleep();
    }
}

void fn_1_7FC0(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix)
{
    HU3DPARTICLEDATA *var_r31;
    UnkM445Struct_02 *temp_r29;
    float var_f31;
    s16 var_r27;
    s16 var_r28;

    if (particle->count == 0) {
        var_r31 = particle->data;
        for (var_r28 = 0; var_r28 < particle->maxCnt; var_r28++, var_r31++) {
            var_r31->accel.x = var_r31->scale = 0.0f;
        }
    }
    var_r31 = particle->data;
    for (var_r27 = 0; var_r27 < 2; var_r27++) {
        temp_r29 = &lbl_1_bss_588[var_r27];
        if (temp_r29->unk28 != 0) {
            for (var_r28 = 0; var_r28 < particle->maxCnt; var_r28++, var_r31++) {
                if (var_r31->accel.x == 0.0f) {
                    break;
                }
            }
            if (var_r28 == particle->maxCnt) {
                break;
            }
            var_r31->pos.x = temp_r29->unk34 + 50.0 * sind(temp_r29->unk4C - 90.0f);
            var_r31->pos.y = temp_r29->unk38 + 98.0f;
            var_r31->pos.z = temp_r29->unk3C + 50.0 * cosd(temp_r29->unk4C - 90.0f);
            var_r31->accel.x = 30.0f;
            var_r31->scale = 100.0f;
            var_r31->accel.y = 10.0f;
            var_r31->color.a = 200;
            var_r31->accel.z = 17.0f;
            temp_r29->unk28 = 0;
        }
    }
    var_r31 = particle->data;
    for (var_r28 = 0; var_r28 < particle->maxCnt; var_r28++, var_r31++) {
        if (0.0f != var_r31->accel.x) {
            var_r31->scale += var_r31->accel.y;
            if (var_r31->accel.y > 2.0f) {
                var_r31->accel.y -= 0.2f;
            }
            var_f31 = var_r31->color.a;
            var_f31 -= var_r31->accel.z;
            if (var_r31->accel.z > 3.0f) {
                var_r31->accel.z -= 1.0f;
            }
            if (var_f31 < 0.0f) {
                var_f31 = 0.0f;
                var_r31->accel.x = 0.0f;
            }
            var_r31->color.a = var_f31;
            if (0.0f == var_r31->accel.x) {
                var_r31->scale = 0.0f;
            }
        }
    }
}

void fn_1_8320(void)
{
    float sp20[2];
    GXColor sp1C;
    WindowData *var_r26;
    UnkM445Struct_02 *temp_r31;
    s16 temp_r25;
    s16 var_r29;
    u32 var_r27;
    s32 temp_r28;
    s32 var_r24;
    s32 i;

    HuPrcSleep(30);
    HuAudFXPlay(0x755);
    temp_r28 = lbl_1_bss_288[5].unk00;
    Hu3DModelAttrReset(temp_r28, HU3D_MOTATTR_LOOP | HU3D_MOTATTR_PAUSE);
    while (!Hu3DMotionEndCheck(temp_r28)) {
        HuPrcVSleep();
    }
    HuAudFXPlay(0x756);
    Hu3DMotionSet(temp_r28, lbl_1_bss_288[5].unk02[0]);
    Hu3DModelAttrSet(temp_r28, HU3D_MOTATTR_LOOP);
    HuPrcSleep(30);
    for (i = 30; i != 0; i--) {
        CRotM[0].x += -0.55f;
        CenterM[0].y += -11.5f;
        CZoomM[0] += 51.333332f;
        HuPrcVSleep();
    }
    if (fn_1_520(1) == TRUE) {
        temp_r25 = HuAudSeqPlay(0x3D);
        HuWinMesMaxSizeGet(8, sp20, MAKE_MESSID(41, 1), MAKE_MESSID(41, 2), MAKE_MESSID(41, 3), MAKE_MESSID(41, 4), MAKE_MESSID(41, 5),
            MAKE_MESSID(41, 6), MAKE_MESSID(41, 7), MAKE_MESSID(41, 8));
        var_r29 = HuWinCreate(-10000.0f, 40.0f, sp20[0], sp20[1], 1);
        HuWinPriSet(var_r29, 0x100);
        sp1C.r = sp1C.g = sp1C.b = 0xFF;
        HuWinBGColSet(var_r29, &sp1C);
        HuWinBGTPLvlSet(var_r29, 0.9f);
        HuWinMesColSet(var_r29, 0);
        var_r26 = &winData[var_r29];
        var_r26->mess_shadow_color = 9;
        HuWinMesSpeedSet(var_r29, 0);
        HuWinDisablePlayerSet(var_r29, BowserModeDuelPadMask(1 << GWPlayerCfg->pad_idx) ^ 0xF); /* Bowser Mode */
        HuWinExAnimIn(var_r29);
        HuWinMesSet(var_r29, MAKE_MESSID(41, 1));
        if (BowserModeDuelAuto()) { /* v17z39: COM hero, the text moves on by itself */
            HuWinComKeyReset();
            HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, REFRESH_RATE);
        }
        HuWinMesWait(var_r29);
        HuWinMesColSet(var_r29, 0);
        HuWinMesSet(var_r29, MAKE_MESSID(41, 2));
        if (BowserModeDuelAuto()) { /* v17z39: rules skipped, as for a COM */
            HuPrcSleep(REFRESH_RATE);
            var_r24 = 1;
        }
        else {
            var_r24 = HuWinChoiceGet(var_r29, 0);
        }
        if (var_r24 == 0) {
            i = 5;
            var_r27 = MAKE_MESSID(41, 3);
        }
        else {
            i = 1;
            var_r27 = MAKE_MESSID(41, 8);
        }
        for (; i != 0; i--) {
            HuWinMesColSet(var_r29, 0);
            HuWinMesSet(var_r29, var_r27++);
            if (BowserModeDuelAuto()) { /* v17z39 */
                HuWinComKeyReset();
                HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, REFRESH_RATE);
            }
            HuWinMesWait(var_r29);
        }
        HuAudSeqFadeOut(temp_r25, 1000);
        HuWinExAnimOut(var_r29);
        HuWinAllKill();
    }
    for (i = 0; i < 2; i++) {
        temp_r31 = &lbl_1_bss_588[i];
        if (fn_1_520(temp_r31->unk18) == FALSE) {
            CharMotionSet(lbl_1_data_0[GWPlayerCfg[i].character], temp_r31->unk08[3]);
        }
        else {
            Hu3DMotionSet(temp_r31->unk00, temp_r31->unk08[3]);
            BowserModeDuelCoverMove(3); /* v17z96 */
        }
        Hu3DModelAttrReset(temp_r31->unk00, HU3D_MOTATTR_LOOP);
    }
    HuPrcSleep(20);
    for (i = 0; i < 2; i++) {
        temp_r31 = &lbl_1_bss_588[i];
        Hu3DModelPosSet(temp_r31->unk06, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(temp_r31->unk06, 0.0f, 0.0f, 0.0f);
        if (fn_1_520(temp_r31->unk18) == FALSE) {
            Hu3DModelHookSet(temp_r31->unk00, CharModelItemHookGet(GWPlayerCfg[i].character, 2, 0), temp_r31->unk06);
        }
        else {
            if (!BowserModeDuelCoverHold(temp_r31->unk06)) { /* v17z96: the hammer goes into Bowser's hand; the Kid is not drawn */
                Hu3DModelHookSet(temp_r31->unk00, "itemhook_r", temp_r31->unk06);
            }
        }
    }
    HuPrcSleep(20);
    for (i = 0; i < 2; i++) {
        temp_r31 = &lbl_1_bss_588[i];
        if (fn_1_520(temp_r31->unk18) == FALSE) {
            CharMotionShiftSet(lbl_1_data_0[GWPlayerCfg[temp_r31->unk18].character], temp_r31->unk08[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            Hu3DMotionOverlaySet(temp_r31->unk00, temp_r31->unk08[4]);
        }
        else {
            Hu3DMotionShiftSet(temp_r31->unk00, temp_r31->unk08[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            BowserModeDuelCoverMove(0); /* v17z96 */
        }
    }
}

void fn_1_8938(void)
{
    s32 i;

    while (lbl_1_bss_6DC < 6) {
        HuPrcVSleep();
    }
    for (i = 30; i != 0; i--) {
        CZoomM[0] += -27.7f;
        HuPrcVSleep();
    }
}

void fn_1_89B8(void)
{
    while (TRUE) {
        if (omSysExitReq == 1) {
            WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
            HuAudFadeOut(1000);
            HuPrcSleep(60);
            MGSeqKillAll();
            omOvlReturnEx(1, 1);
            while (TRUE) {
                HuPrcVSleep();
            }
        }
        HuPrcVSleep();
    }
}

void fn_1_8A18(void)
{
    s16 temp_r28;
    s16 var_r31;
    s16 temp_r26;
    s32 var_r25;
    s32 i;

    lbl_1_bss_6DC = 0;
    fn_1_8320();
    HuPrcSleep(30);
    lbl_1_bss_6DC = 1;
    while (lbl_1_bss_6DC == 1) {
        HuPrcVSleep();
    }
    var_r25 = HuAudSeqPlay(0x3E);
    temp_r28 = MGSeqStartCreate();
    while (MGSeqStatGet(temp_r28) != 0) {
        HuPrcVSleep();
    }
    fn_1_557C();
    var_r31 = (REFRESH_RATE*61)-1;
    temp_r26 = MGSeqTimerCreate(var_r31 / REFRESH_RATE);
    lbl_1_bss_6DC = 3;
    while (TRUE) {
        if (var_r31 < (REFRESH_RATE-1)) {
            break;
        }
        MGSeqParamSet(temp_r26, 1, var_r31-- / REFRESH_RATE);
        lbl_1_bss_6D8++;
        HuPrcVSleep();
    }
    lbl_1_bss_6C4 = -1;
    if (lbl_1_bss_588->unk30 != lbl_1_bss_588[1].unk30) {
        lbl_1_bss_6C4 = 0;
        if (lbl_1_bss_588->unk30 < lbl_1_bss_588[1].unk30) {
            lbl_1_bss_6C4 = 1;
        }
    }
    lbl_1_bss_6DC = 4;
    HuAudSeqFadeOut(var_r25, 100);
    MGSeqParamSet(temp_r26, 2, -1);
    temp_r28 = MGSeqFinishCreate();
    while (MGSeqStatGet(temp_r28) != 0) {
        HuPrcVSleep();
    }
    while (lbl_1_bss_588->unk24 != 4 || lbl_1_bss_588[1].unk24 != 4) {
        HuPrcVSleep();
    }
    while (lbl_1_bss_6DC < 6) {
        HuPrcVSleep();
    }
    for (i = 30; i != 0; i--) {
        CZoomM[0] += -27.7f;
        HuPrcVSleep();
    }
    lbl_1_bss_6DC = 7;
    HuPrcSleep(210);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    HuPrcSleep(60);
    HuAudFadeOut(1);
    MGSeqKillAll();
    omOvlReturnEx(1, 1);
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* ==== CAMP UKIKI: BEGIN (pasted by camp-ukiki/src/assemble.py, do not edit here) ==== */
#include "game/memory.h"
#include "game/msm.h"
/*
 * Camp Ukiki: the obstacle course race from Mario Party 7 (minigame m762), rebuilt for
 * Mario Party 4 as a Bowser Mode battle. Bowser races the hero he caught, each on his own
 * half of the screen; the hero wins the battle by reaching the goal first.
 *
 * It is played in Bowser Bop's slot (m445Dll). Bowser Mode points DATADIR_M445 at
 * data/m762.bin before the game loads (HuDataDirAliasSet); m445's ObjectSetup sees that and
 * calls UkikiObjectSetup() instead of setting up Bowser Bop. Player 0 (GWPlayerCfg[0]) is the
 * hero, player 1 is Bowser: on his own controller when Bowser Mode lent him a port, else the
 * computer. The hero winning is reported the way the story duels do it: 10 coins to player 0.
 *
 * This text lives in three files outside the repository (the project's camp-ukiki/src folder:
 * ukiki.c, ukiki_core.h, ukiki_data.h) and assemble.py pastes them, in one piece, at the end of
 * src/REL/m445Dll/main.c. One file on purpose: a patch that adds no new files needs no extra
 * "git clean" in anybody's rebuild line. Change the three files and run assemble.py again
 * rather than editing the pasted copy.
 *
 * data/m762.bin is Mario Party 7's own m762.bin repacked for this game (make_m762.py in the
 * same folder), file numbers unchanged:
 *    0-3    scenery around the course      4-8    the five stretches of the course
 *    9-13   what is under them (11 has the rope and its 309 frame swing)
 *    15     gate (29 frame motion: it shuts)      21, 22  Lakitu and his motion
 *    23     stump shadow     24-26  stumps        27, 28-30  Ukiki and three motions
 * The race itself (running, jumping, falling, the rope, the computer player) is ukiki_core.h,
 * which also builds on a PC for testing (sim.c, monkey.c); the course's floors and walls are
 * in ukiki_data.h, written by bake.py from the collision models in the data file.
 *
 * Each racer has a round shadow on the ground under him (the stumps' shadow model again), and
 * Bowser never runs faster than the hero he races (see UkikiObjectSetup).
 * Not in this version: the sounds of the original (only music and jingles play), the monkeys'
 * cheering, and the original's hanging and carried poses (the jump pose stands in, except
 * for Bowser on the rope: he hangs by both hands, see UK_MOT_HANG).
 */


#define UK_SQRT(x) sqrtf(x)
#define UK_SIND(x) ((float)sind(x))
#define UK_ATAN2D(y, x) ((float)atan2d((y), (x)))

/* Camp Ukiki (Mario Party 7, m762) course tables for the Mario Party 4 port.
 * Generated by bake.py from the measurements of the game's own collision models. Do not edit by hand. */
#ifndef UKIKI_DATA_H
#define UKIKI_DATA_H

#define UK_FLOOR_NUM 106
#define UK_WALL_NUM 230
#define UK_HOOK_NUM 310

/* floor triangles: x0, z0, x1, z1, x2, z2, y0, y1, y2 (course runs from z 9384 down to z -9800) */
static const float ukFloor[UK_FLOOR_NUM][9] = {
    { -350.0f, 8700.0f, -350.0f, 9384.0f, 350.0f, 8700.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 9384.0f, 350.0f, 9384.0f, 350.0f, 8700.0f, 0.0f, 0.0f, 0.0f },
    { -100.0f, 8500.0f, -100.0f, 8700.0f, 100.0f, 8500.0f, 0.0f, 0.0f, 0.0f },
    { -100.0f, 8700.0f, 100.0f, 8700.0f, 100.0f, 8500.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 5500.0f, -350.0f, 8500.0f, 350.0f, 5500.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 8500.0f, 350.0f, 8500.0f, 350.0f, 5500.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 5300.0f, -350.0f, 5500.0f, 350.0f, 5300.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 5500.0f, 350.0f, 5500.0f, 350.0f, 5300.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 5100.0f, -350.0f, 5300.0f, 350.0f, 5100.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 5300.0f, 350.0f, 5300.0f, 350.0f, 5100.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 5100.0f, -350.0f, 5300.0f, -350.0f, 5100.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 5300.0f, -350.0f, 5300.0f, -350.0f, 5100.0f, 0.0f, 0.0f, 0.0f },
    { 350.0f, 5100.0f, -350.0f, 5100.0f, 350.0f, 5100.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 5100.0f, -350.0f, 5100.0f, 350.0f, 5100.0f, 0.0f, 0.0f, 0.0f },
    { -200.0f, 4750.0f, -200.0f, 4900.0f, 200.0f, 4750.0f, 0.0f, 0.0f, 0.0f },
    { -200.0f, 4900.0f, 200.0f, 4900.0f, 200.0f, 4750.0f, 0.0f, 0.0f, 0.0f },
    { -200.0f, 4400.0f, -200.0f, 4550.0f, 200.0f, 4400.0f, 0.0f, 0.0f, 0.0f },
    { -200.0f, 4550.0f, 200.0f, 4550.0f, 200.0f, 4400.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 3900.0f, -350.0f, 4200.0f, 350.0f, 3900.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 4200.0f, 350.0f, 4200.0f, 350.0f, 3900.0f, 0.0f, 0.0f, 0.0f },
    { -50.0f, 3550.0f, -50.0f, 3700.0f, 250.0f, 3550.0f, 0.0f, 0.0f, 0.0f },
    { -50.0f, 3700.0f, 250.0f, 3700.0f, 250.0f, 3550.0f, 0.0f, 0.0f, 0.0f },
    { -250.0f, 3200.0f, -250.0f, 3350.0f, 50.0f, 3200.0f, 0.0f, 0.0f, 0.0f },
    { -250.0f, 3350.0f, 50.0f, 3350.0f, 50.0f, 3200.0f, 0.0f, 0.0f, 0.0f },
    { -50.0f, 2850.0f, -50.0f, 3000.0f, 250.0f, 2850.0f, 0.0f, 0.0f, 0.0f },
    { -50.0f, 3000.0f, 250.0f, 3000.0f, 250.0f, 2850.0f, 0.0f, 0.0f, 0.0f },
    { -250.0f, 2500.0f, -250.0f, 2650.0f, 50.0f, 2500.0f, 0.0f, 0.0f, 0.0f },
    { -250.0f, 2650.0f, 50.0f, 2650.0f, 50.0f, 2500.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 2000.0f, -350.0f, 2300.0f, 350.0f, 2000.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 2300.0f, 350.0f, 2300.0f, 350.0f, 2000.0f, 0.0f, 0.0f, 0.0f },
    { 350.0f, 2000.0f, 350.0f, 1133.49f, -350.0f, 2000.0f, 0.0f, 0.0f, 0.0f },
    { 350.0f, 1133.49f, -350.0f, 1133.49f, -350.0f, 2000.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, 1733.49f, -350.0f, 1833.49f, 350.0f, 1733.49f, 100.0f, 100.0f, 100.0f },
    { -350.0f, 1833.49f, 350.0f, 1833.49f, 350.0f, 1733.49f, 100.0f, 100.0f, 100.0f },
    { -350.0f, 1633.49f, -350.0f, 1733.49f, 350.0f, 1633.49f, 200.0f, 200.0f, 200.0f },
    { -350.0f, 1733.49f, 350.0f, 1733.49f, 350.0f, 1633.49f, 200.0f, 200.0f, 200.0f },
    { -350.0f, 1533.49f, -350.0f, 1633.49f, 350.0f, 1533.49f, 300.0f, 300.0f, 300.0f },
    { -350.0f, 1633.49f, 350.0f, 1633.49f, 350.0f, 1533.49f, 300.0f, 300.0f, 300.0f },
    { -350.0f, 1149.57f, -350.0f, 1533.49f, 350.0f, 1149.57f, 400.0f, 400.0f, 400.0f },
    { -350.0f, 1533.49f, 350.0f, 1533.49f, 350.0f, 1149.57f, 400.0f, 400.0f, 400.0f },
    { -350.0f, -2100.0f, -350.0f, -1700.0f, 350.0f, -2100.0f, -100.0f, -100.0f, -100.0f },
    { -350.0f, -1700.0f, 350.0f, -1700.0f, 350.0f, -2100.0f, -100.0f, -100.0f, -100.0f },
    { 350.0f, -2100.0f, 350.0f, -2300.0f, -350.0f, -2100.0f, -100.0f, 0.0f, -100.0f },
    { 350.0f, -2300.0f, -350.0f, -2300.0f, -350.0f, -2100.0f, 0.0f, 0.0f, -100.0f },
    { -350.0f, -2650.0f, -350.0f, -2300.0f, 350.0f, -2650.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -2300.0f, 350.0f, -2300.0f, 350.0f, -2650.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -5500.0f, -350.0f, -2650.0f, 350.0f, -5500.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -2650.0f, 350.0f, -2650.0f, 350.0f, -5500.0f, 0.0f, 0.0f, 0.0f },
    { 350.0f, -3200.0f, 350.0f, -3300.0f, -350.0f, -3200.0f, 100.0f, 100.0f, 100.0f },
    { 350.0f, -3300.0f, -350.0f, -3300.0f, -350.0f, -3200.0f, 100.0f, 100.0f, 100.0f },
    { 350.0f, -3300.0f, 350.0f, -3400.0f, -350.0f, -3300.0f, 200.0f, 200.0f, 200.0f },
    { 350.0f, -3400.0f, -350.0f, -3400.0f, -350.0f, -3300.0f, 200.0f, 200.0f, 200.0f },
    { -350.0f, -3400.0f, 350.0f, -3400.0f, -350.0f, -3487.5f, 200.0f, 200.0f, 0.0f },
    { 350.0f, -3400.0f, 350.0f, -3487.5f, -350.0f, -3487.5f, 200.0f, 0.0f, 0.0f },
    { 350.0f, -3900.0f, 350.0f, -4000.0f, -350.0f, -3900.0f, 100.0f, 100.0f, 100.0f },
    { 350.0f, -4000.0f, -350.0f, -4000.0f, -350.0f, -3900.0f, 100.0f, 100.0f, 100.0f },
    { 350.0f, -4000.0f, 350.0f, -4100.0f, -350.0f, -4000.0f, 200.0f, 200.0f, 200.0f },
    { 350.0f, -4100.0f, -350.0f, -4100.0f, -350.0f, -4000.0f, 200.0f, 200.0f, 200.0f },
    { 350.0f, -4100.0f, 350.0f, -4200.0f, -350.0f, -4100.0f, 300.0f, 300.0f, 300.0f },
    { 350.0f, -4200.0f, -350.0f, -4200.0f, -350.0f, -4100.0f, 300.0f, 300.0f, 300.0f },
    { -350.0f, -4200.0f, 350.0f, -4200.0f, -350.0f, -4300.0f, 300.0f, 300.0f, 0.0f },
    { 350.0f, -4200.0f, 350.0f, -4300.0f, -350.0f, -4300.0f, 300.0f, 0.0f, 0.0f },
    { 350.0f, -4800.0f, 350.0f, -4900.0f, -350.0f, -4800.0f, 100.0f, 100.0f, 100.0f },
    { 350.0f, -4900.0f, -350.0f, -4900.0f, -350.0f, -4800.0f, 100.0f, 100.0f, 100.0f },
    { 350.0f, -4900.0f, 350.0f, -5000.0f, -350.0f, -4900.0f, 200.0f, 200.0f, 200.0f },
    { 350.0f, -5000.0f, -350.0f, -5000.0f, -350.0f, -4900.0f, 200.0f, 200.0f, 200.0f },
    { 350.0f, -5000.0f, 350.0f, -5100.0f, -350.0f, -5000.0f, 300.0f, 300.0f, 300.0f },
    { 350.0f, -5100.0f, -350.0f, -5100.0f, -350.0f, -5000.0f, 300.0f, 300.0f, 300.0f },
    { 350.0f, -5100.0f, 350.0f, -5200.0f, -350.0f, -5100.0f, 400.0f, 400.0f, 400.0f },
    { 350.0f, -5200.0f, -350.0f, -5200.0f, -350.0f, -5100.0f, 400.0f, 400.0f, 400.0f },
    { 350.0f, -5300.0f, -350.0f, -5300.0f, 350.0f, -5200.0f, 0.0f, 0.0f, 400.0f },
    { -350.0f, -5300.0f, -350.0f, -5200.0f, 350.0f, -5200.0f, 0.0f, 400.0f, 400.0f },
    { 350.0f, -5500.0f, 350.0f, -5850.0f, -350.0f, -5500.0f, 0.0f, 0.0f, 0.0f },
    { 350.0f, -5850.0f, -350.0f, -5850.0f, -350.0f, -5500.0f, 0.0f, 0.0f, 0.0f },
    { 350.0f, -5850.0f, 350.0f, -6000.0f, -350.0f, -5850.0f, 0.0f, 0.0f, 0.0f },
    { 350.0f, -6000.0f, -350.0f, -6000.0f, -350.0f, -5850.0f, 0.0f, 0.0f, 0.0f },
    { 100.0f, -6525.0f, 100.0f, -6000.0f, 350.0f, -6525.0f, 150.0f, 0.0f, 150.0f },
    { 100.0f, -6000.0f, 350.0f, -6000.0f, 350.0f, -6525.0f, 0.0f, 0.0f, 150.0f },
    { -350.0f, -6400.0f, -350.0f, -6250.0f, -100.0f, -6400.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -6250.0f, -100.0f, -6250.0f, -100.0f, -6400.0f, 0.0f, 0.0f, 0.0f },
    { 350.0f, -6525.0f, 350.0f, -7050.0f, 100.0f, -6525.0f, 150.0f, 0.0f, 150.0f },
    { 350.0f, -7050.0f, 100.0f, -7050.0f, 100.0f, -6525.0f, 0.0f, 0.0f, 150.0f },
    { -350.0f, -6800.0f, -350.0f, -6650.0f, -100.0f, -6800.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -6650.0f, -100.0f, -6650.0f, -100.0f, -6800.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -7350.0f, -350.0f, -7050.0f, 350.0f, -7350.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -7050.0f, 350.0f, -7050.0f, 350.0f, -7350.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -7875.0f, -350.0f, -7350.0f, -100.0f, -7875.0f, 150.0f, 0.0f, 150.0f },
    { -350.0f, -7350.0f, -100.0f, -7350.0f, -100.0f, -7875.0f, 0.0f, 0.0f, 150.0f },
    { 100.0f, -7750.0f, 100.0f, -7600.0f, 350.0f, -7750.0f, 0.0f, 0.0f, 0.0f },
    { 100.0f, -7600.0f, 350.0f, -7600.0f, 350.0f, -7750.0f, 0.0f, 0.0f, 0.0f },
    { -100.0f, -7875.0f, -100.0f, -8400.0f, -350.0f, -7875.0f, 150.0f, 0.0f, 150.0f },
    { -100.0f, -8400.0f, -350.0f, -8400.0f, -350.0f, -7875.0f, 0.0f, 0.0f, 150.0f },
    { 100.0f, -8150.0f, 100.0f, -8000.0f, 350.0f, -8150.0f, 0.0f, 0.0f, 0.0f },
    { 100.0f, -8000.0f, 350.0f, -8000.0f, 350.0f, -8150.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -8700.0f, -350.0f, -8400.0f, 350.0f, -8700.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -8400.0f, 350.0f, -8400.0f, 350.0f, -8700.0f, 0.0f, 0.0f, 0.0f },
    { 350.0f, -8700.0f, 350.0f, -8850.0f, -350.0f, -8700.0f, 0.0f, 0.0f, 0.0f },
    { 350.0f, -8850.0f, -350.0f, -8850.0f, -350.0f, -8700.0f, 0.0f, 0.0f, 0.0f },
    { -100.0f, -9100.0f, -100.0f, -8850.0f, 100.0f, -9100.0f, 0.0f, 0.0f, 0.0f },
    { -100.0f, -8850.0f, 100.0f, -8850.0f, 100.0f, -9100.0f, 0.0f, 0.0f, 0.0f },
    { -144.87f, -9100.0f, -349.75f, -9594.62f, -144.87f, -9799.5f, 0.0f, 0.0f, 0.0f },
    { 144.87f, -9100.0f, -144.87f, -9100.0f, -144.87f, -9799.5f, 0.0f, 0.0f, 0.0f },
    { 349.75f, -9304.87f, 144.87f, -9100.0f, 144.87f, -9799.5f, 0.0f, 0.0f, 0.0f },
    { -144.87f, -9100.0f, -349.75f, -9304.87f, -349.75f, -9594.62f, 0.0f, 0.0f, 0.0f },
    { 144.87f, -9100.0f, -144.87f, -9799.5f, 144.87f, -9799.5f, 0.0f, 0.0f, 0.0f },
    { 144.87f, -9799.5f, 349.75f, -9594.62f, 349.75f, -9304.87f, 0.0f, 0.0f, 0.0f },
};
/* floor codes: 1, 2, 4, 8, 0x10, 0x20 checkpoints, 0x40 goal, 0x80 steep slope (no footing) */
static const unsigned char ukFloorCode[UK_FLOOR_NUM] = {
    0x01, 0x01, 0x01, 0x01, 0x02, 0x02, 0x02, 0x02, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x01, 0x01,
    0x01, 0x01, 0x08, 0x08, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x10, 0x10,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x04, 0x04,
    0x04, 0x04, 0x04, 0x04, 0x80, 0x80, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x80, 0x80, 0x04, 0x04,
    0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x80, 0x80, 0x04, 0x04, 0x08, 0x08, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x10, 0x10, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x20, 0x20,
    0x40, 0x40, 0x40, 0x40, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
};

/* upright walls: x0, z0, x1, z1 on the ground, then bottom and top height at each end */
static const float ukWall[UK_WALL_NUM][8] = {
    { 350.0f, 8700.0f, 350.0f, 9384.0f, -1999.34f, 0.0f, -1999.34f, 0.0f },
    { -350.0f, 8700.0f, -350.0f, 9384.0f, -1999.34f, 0.0f, -1999.34f, 0.0f },
    { -350.0f, 9384.0f, 350.0f, 9384.0f, -1999.34f, 0.0f, -1999.34f, 0.0f },
    { -100.0f, 8500.0f, -100.0f, 8700.0f, -1999.34f, 0.0f, -1999.34f, 0.0f },
    { -100.0f, 8700.0f, 100.0f, 8700.0f, -1999.34f, 0.0f, -1999.34f, 0.0f },
    { 100.0f, 8500.0f, 100.0f, 8700.0f, -1999.34f, 0.0f, -1999.34f, 0.0f },
    { -350.0f, 8700.0f, 350.0f, 8700.0f, -1999.34f, 0.0f, -1999.34f, 0.0f },
    { -350.0f, 5100.0f, -350.0f, 8500.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, 8500.0f, 350.0f, 8500.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 350.0f, 5100.0f, 350.0f, 8500.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -77.0f, 5365.94f, -77.0f, 5534.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -127.0f, 5434.06f, -127.0f, 5534.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -127.0f, 5534.06f, -77.0f, 5534.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 77.0f, 5365.94f, 77.0f, 5534.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 127.0f, 5434.06f, 127.0f, 5534.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 77.0f, 5534.06f, 127.0f, 5534.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, 5365.94f, -414.07f, 5434.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, 5434.06f, -127.0f, 5434.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 414.07f, 5365.94f, 414.07f, 5434.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 127.0f, 5434.06f, 414.07f, 5434.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, 5365.94f, -77.0f, 5365.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 77.0f, 5365.94f, 414.07f, 5365.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -350.0f, 5100.0f, 350.0f, 5100.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -200.0f, 4750.0f, -200.0f, 4900.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 200.0f, 4750.0f, 200.0f, 4900.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -200.0f, 4900.0f, 200.0f, 4900.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -200.0f, 4750.0f, 200.0f, 4750.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -200.0f, 4400.0f, -200.0f, 4550.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 200.0f, 4400.0f, 200.0f, 4550.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -200.0f, 4550.0f, 200.0f, 4550.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -200.0f, 4400.0f, 200.0f, 4400.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, 4200.0f, 350.0f, 4200.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 350.0f, 3900.0f, 350.0f, 4200.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, 3900.0f, -350.0f, 4200.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, 3900.0f, 350.0f, 3900.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -50.0f, 3550.0f, -50.0f, 3700.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 250.0f, 3550.0f, 250.0f, 3700.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -50.0f, 3700.0f, 250.0f, 3700.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -50.0f, 3550.0f, 250.0f, 3550.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -250.0f, 3200.0f, -250.0f, 3350.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 50.0f, 3200.0f, 50.0f, 3350.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -250.0f, 3350.0f, 50.0f, 3350.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -250.0f, 3200.0f, 50.0f, 3200.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -50.0f, 2850.0f, -50.0f, 3000.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 250.0f, 2850.0f, 250.0f, 3000.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -50.0f, 3000.0f, 250.0f, 3000.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -50.0f, 2850.0f, 250.0f, 2850.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -250.0f, 2500.0f, -250.0f, 2650.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 50.0f, 2500.0f, 50.0f, 2650.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -250.0f, 2650.0f, 50.0f, 2650.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -250.0f, 2500.0f, 50.0f, 2500.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, 2300.0f, 350.0f, 2300.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, 1133.49f, -350.0f, 2300.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 350.0f, 1133.49f, 350.0f, 2300.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 77.0f, 2065.94f, 77.0f, 2234.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 127.0f, 2134.06f, 127.0f, 2234.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 77.0f, 2234.06f, 127.0f, 2234.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -77.0f, 2065.94f, -77.0f, 2234.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -127.0f, 2134.06f, -127.0f, 2234.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -127.0f, 2234.06f, -77.0f, 2234.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 414.07f, 2065.94f, 414.07f, 2134.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 127.0f, 2134.06f, 414.07f, 2134.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, 2065.94f, -414.07f, 2134.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, 2134.06f, -127.0f, 2134.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 77.0f, 2065.94f, 414.07f, 2065.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, 2065.94f, -77.0f, 2065.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -350.0f, 1833.49f, 350.0f, 1833.49f, 0.0f, 100.0f, 0.0f, 100.0f },
    { -350.0f, 1733.49f, 350.0f, 1733.49f, 100.0f, 200.0f, 100.0f, 200.0f },
    { -350.0f, 1633.49f, 350.0f, 1633.49f, 200.0f, 300.0f, 200.0f, 300.0f },
    { -350.0f, 1533.49f, 350.0f, 1533.49f, 300.0f, 400.0f, 300.0f, 400.0f },
    { -350.0f, 1133.49f, 350.0f, 1133.49f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -1700.0f, 350.0f, -1700.0f, -2000.0f, -100.0f, -2000.0f, -100.0f },
    { -350.0f, -1700.0f, -350.0f, -2100.0f, -2000.0f, -100.0f, -100.0f, -100.0f },
    { 350.0f, -2100.0f, 350.0f, -1700.0f, -100.0f, -100.0f, -2000.0f, -100.0f },
    { 350.0f, -2100.0f, 350.0f, -1700.0f, -666.67f, -100.0f, -2000.0f, -2000.0f },
    { -350.0f, -1700.0f, -350.0f, -2100.0f, -2000.0f, -2000.0f, -666.67f, -100.0f },
    { 350.0f, -1700.0f, 350.0f, -2300.0f, -2000.0f, -2000.0f, -2000.0f, 0.0f },
    { -350.0f, -2300.0f, -350.0f, -1700.0f, -1720.93f, 0.0f, -2000.0f, -2000.0f },
    { -350.0f, -6000.0f, -350.0f, -1700.0f, -2000.0f, 0.0f, -2000.0f, -2000.0f },
    { -300.0f, -1847.78f, -220.42f, -1886.1f, -100.0f, 400.0f, -100.0f, 400.0f },
    { -379.58f, -1886.1f, -300.0f, -1847.78f, -100.0f, 400.0f, -100.0f, 400.0f },
    { 300.0f, -1847.78f, 379.58f, -1886.1f, -100.0f, 400.0f, -100.0f, 400.0f },
    { 220.42f, -1886.1f, 300.0f, -1847.78f, -100.0f, 400.0f, -100.0f, 400.0f },
    { -220.42f, -1886.1f, -200.76f, -1972.22f, -100.0f, 400.0f, -100.0f, 400.0f },
    { -399.24f, -1972.22f, -379.58f, -1886.1f, -100.0f, 400.0f, -100.0f, 400.0f },
    { 379.58f, -1886.1f, 399.24f, -1972.22f, -100.0f, 400.0f, -100.0f, 400.0f },
    { 200.76f, -1972.22f, 220.42f, -1886.1f, -100.0f, 400.0f, -100.0f, 400.0f },
    { -255.83f, -2041.28f, -200.76f, -1972.22f, -100.0f, 400.0f, -100.0f, 400.0f },
    { -399.24f, -1972.22f, -344.17f, -2041.28f, -100.0f, 400.0f, -100.0f, 400.0f },
    { 344.17f, -2041.28f, 399.24f, -1972.22f, -100.0f, 400.0f, -100.0f, 400.0f },
    { 200.76f, -1972.22f, 255.84f, -2041.28f, -100.0f, 400.0f, -100.0f, 400.0f },
    { -344.17f, -2041.28f, -255.83f, -2041.28f, -100.0f, 400.0f, -100.0f, 400.0f },
    { 255.84f, -2041.28f, 344.17f, -2041.28f, -100.0f, 400.0f, -100.0f, 400.0f },
    { 350.0f, -2300.0f, 350.0f, -2100.0f, 0.0f, 0.0f, -666.67f, -100.0f },
    { -350.0f, -2100.0f, -350.0f, -2300.0f, -666.67f, -100.0f, 0.0f, 0.0f },
    { 350.0f, -2300.0f, 350.0f, -6000.0f, -2000.0f, 0.0f, -2000.0f, -2000.0f },
    { 350.0f, -6000.0f, 350.0f, -2300.0f, -2000.0f, 0.0f, 0.0f, 0.0f },
    { -350.0f, -6000.0f, -350.0f, -2300.0f, 0.0f, 0.0f, -1720.93f, 0.0f },
    { 77.0f, -2584.06f, 77.0f, -2415.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 127.0f, -2515.94f, 127.0f, -2415.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 77.0f, -2415.94f, 127.0f, -2415.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -77.0f, -2584.06f, -77.0f, -2415.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -127.0f, -2515.94f, -127.0f, -2415.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -127.0f, -2415.94f, -77.0f, -2415.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 414.07f, -2584.06f, 414.07f, -2515.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 127.0f, -2515.94f, 414.07f, -2515.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, -2584.06f, -414.07f, -2515.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, -2515.94f, -127.0f, -2515.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 77.0f, -2584.06f, 414.07f, -2584.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, -2584.06f, -77.0f, -2584.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -350.0f, -3200.0f, 350.0f, -3200.0f, 0.0f, 100.0f, 0.0f, 100.0f },
    { 350.0f, -3200.0f, 350.0f, -3300.0f, 0.0f, 0.0f, 0.0f, 100.0f },
    { -350.0f, -3200.0f, -350.0f, -3300.0f, 0.0f, 100.0f, 100.0f, 100.0f },
    { 350.0f, -3300.0f, 350.0f, -3200.0f, 100.0f, 100.0f, 0.0f, 100.0f },
    { -350.0f, -3300.0f, -350.0f, -3200.0f, 0.0f, 100.0f, 0.0f, 0.0f },
    { -350.0f, -3300.0f, 350.0f, -3300.0f, 100.0f, 200.0f, 100.0f, 200.0f },
    { 350.0f, -3300.0f, 350.0f, -3487.5f, 0.0f, 100.0f, 0.0f, 0.0f },
    { -350.0f, -3300.0f, -350.0f, -3400.0f, 100.0f, 200.0f, 200.0f, 200.0f },
    { 350.0f, -3400.0f, 350.0f, -3300.0f, 200.0f, 200.0f, 100.0f, 200.0f },
    { -350.0f, -3300.0f, -350.0f, -3400.0f, 100.0f, 100.0f, 46.67f, 200.0f },
    { 350.0f, -3400.0f, 350.0f, -3300.0f, 46.67f, 200.0f, 100.0f, 100.0f },
    { -350.0f, -3487.5f, -350.0f, -3300.0f, 0.0f, 0.0f, 0.0f, 100.0f },
    { -350.0f, -3400.0f, -350.0f, -3487.5f, 46.67f, 200.0f, 0.0f, 0.0f },
    { 350.0f, -3487.5f, 350.0f, -3400.0f, 0.0f, 0.0f, 46.67f, 200.0f },
    { -350.0f, -3900.0f, 350.0f, -3900.0f, 0.0f, 100.0f, 0.0f, 100.0f },
    { 350.0f, -3900.0f, 350.0f, -4000.0f, 0.0f, 0.0f, 0.0f, 100.0f },
    { -350.0f, -3900.0f, -350.0f, -4000.0f, 0.0f, 100.0f, 100.0f, 100.0f },
    { 350.0f, -4000.0f, 350.0f, -3900.0f, 100.0f, 100.0f, 0.0f, 100.0f },
    { -350.0f, -4000.0f, -350.0f, -3900.0f, 0.0f, 100.0f, 0.0f, 0.0f },
    { -350.0f, -4000.0f, 350.0f, -4000.0f, 100.0f, 200.0f, 100.0f, 200.0f },
    { 350.0f, -4000.0f, 350.0f, -4300.0f, 0.0f, 100.0f, 0.0f, 0.0f },
    { -350.0f, -4000.0f, -350.0f, -4100.0f, 100.0f, 200.0f, 200.0f, 200.0f },
    { 350.0f, -4100.0f, 350.0f, -4000.0f, 200.0f, 200.0f, 100.0f, 200.0f },
    { -350.0f, -4300.0f, -350.0f, -4000.0f, 0.0f, 0.0f, 0.0f, 100.0f },
    { 350.0f, -4100.0f, 350.0f, -4000.0f, 66.67f, 200.0f, 100.0f, 100.0f },
    { -350.0f, -4000.0f, -350.0f, -4100.0f, 100.0f, 100.0f, 66.67f, 200.0f },
    { -350.0f, -4100.0f, 350.0f, -4100.0f, 200.0f, 300.0f, 200.0f, 300.0f },
    { -350.0f, -4100.0f, -350.0f, -4200.0f, 200.0f, 300.0f, 300.0f, 300.0f },
    { 350.0f, -4200.0f, 350.0f, -4100.0f, 300.0f, 300.0f, 200.0f, 300.0f },
    { 350.0f, -4200.0f, 350.0f, -4100.0f, 100.0f, 300.0f, 200.0f, 200.0f },
    { 350.0f, -4300.0f, 350.0f, -4100.0f, 0.0f, 0.0f, 66.67f, 200.0f },
    { -350.0f, -4100.0f, -350.0f, -4200.0f, 200.0f, 200.0f, 100.0f, 300.0f },
    { -350.0f, -4100.0f, -350.0f, -4300.0f, 66.67f, 200.0f, 0.0f, 0.0f },
    { 350.0f, -4300.0f, 350.0f, -4200.0f, 0.0f, 0.0f, 100.0f, 300.0f },
    { -350.0f, -4200.0f, -350.0f, -4300.0f, 100.0f, 300.0f, 0.0f, 0.0f },
    { -350.0f, -4800.0f, 350.0f, -4800.0f, 0.0f, 100.0f, 0.0f, 100.0f },
    { 350.0f, -4800.0f, 350.0f, -4900.0f, 0.0f, 0.0f, 0.0f, 100.0f },
    { -350.0f, -4800.0f, -350.0f, -4900.0f, 0.0f, 100.0f, 100.0f, 100.0f },
    { 350.0f, -4900.0f, 350.0f, -4800.0f, 100.0f, 100.0f, 0.0f, 100.0f },
    { -350.0f, -4900.0f, -350.0f, -4800.0f, 0.0f, 100.0f, 0.0f, 0.0f },
    { -350.0f, -4900.0f, 350.0f, -4900.0f, 100.0f, 200.0f, 100.0f, 200.0f },
    { 350.0f, -4900.0f, 350.0f, -5300.0f, 0.0f, 100.0f, 0.0f, 0.0f },
    { -350.0f, -4900.0f, -350.0f, -5000.0f, 100.0f, 200.0f, 200.0f, 200.0f },
    { 350.0f, -5000.0f, 350.0f, -4900.0f, 200.0f, 200.0f, 100.0f, 200.0f },
    { -350.0f, -5300.0f, -350.0f, -4900.0f, 0.0f, 0.0f, 0.0f, 100.0f },
    { -350.0f, -4900.0f, -350.0f, -5000.0f, 100.0f, 100.0f, 75.0f, 200.0f },
    { 350.0f, -5000.0f, 350.0f, -4900.0f, 75.0f, 200.0f, 100.0f, 100.0f },
    { -350.0f, -5000.0f, 350.0f, -5000.0f, 200.0f, 300.0f, 200.0f, 300.0f },
    { -350.0f, -5000.0f, -350.0f, -5100.0f, 200.0f, 300.0f, 300.0f, 300.0f },
    { 350.0f, -5100.0f, 350.0f, -5000.0f, 300.0f, 300.0f, 200.0f, 300.0f },
    { -350.0f, -5000.0f, -350.0f, -5100.0f, 200.0f, 200.0f, 133.33f, 300.0f },
    { -350.0f, -5000.0f, -350.0f, -5300.0f, 75.0f, 200.0f, 0.0f, 0.0f },
    { 350.0f, -5100.0f, 350.0f, -5000.0f, 133.33f, 300.0f, 200.0f, 200.0f },
    { 350.0f, -5300.0f, 350.0f, -5000.0f, 0.0f, 0.0f, 75.0f, 200.0f },
    { -350.0f, -5100.0f, 350.0f, -5100.0f, 300.0f, 400.0f, 300.0f, 400.0f },
    { -350.0f, -5100.0f, -350.0f, -5200.0f, 300.0f, 400.0f, 400.0f, 400.0f },
    { 350.0f, -5200.0f, 350.0f, -5100.0f, 400.0f, 400.0f, 300.0f, 400.0f },
    { -350.0f, -5100.0f, -350.0f, -5200.0f, 300.0f, 300.0f, 150.0f, 400.0f },
    { -350.0f, -5100.0f, -350.0f, -5300.0f, 133.33f, 300.0f, 0.0f, 0.0f },
    { 350.0f, -5200.0f, 350.0f, -5100.0f, 150.0f, 400.0f, 300.0f, 300.0f },
    { 350.0f, -5300.0f, 350.0f, -5100.0f, 0.0f, 0.0f, 133.33f, 300.0f },
    { -350.0f, -5200.0f, -350.0f, -5300.0f, 150.0f, 400.0f, 0.0f, 0.0f },
    { 350.0f, -5300.0f, 350.0f, -5200.0f, 0.0f, 0.0f, 150.0f, 400.0f },
    { -127.0f, -5615.94f, -77.0f, -5615.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 77.0f, -5784.06f, 77.0f, -5615.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 127.0f, -5715.94f, 127.0f, -5615.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 77.0f, -5615.94f, 127.0f, -5615.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -77.0f, -5784.06f, -77.0f, -5615.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -127.0f, -5715.94f, -127.0f, -5615.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 414.07f, -5784.06f, 414.07f, -5715.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 127.0f, -5715.94f, 414.07f, -5715.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, -5784.06f, -414.07f, -5715.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, -5715.94f, -127.0f, -5715.94f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 77.0f, -5784.06f, 414.07f, -5784.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { -414.07f, -5784.06f, -77.0f, -5784.06f, 0.0f, 400.0f, 0.0f, 400.0f },
    { 100.0f, -7050.0f, 100.0f, -6000.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 350.0f, -7050.0f, 350.0f, -6000.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -6000.0f, 350.0f, -6000.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 100.0f, -6000.0f, 100.0f, -6525.0f, 0.0f, 0.0f, 0.0f, 150.0f },
    { 350.0f, -6525.0f, 350.0f, -6000.0f, 0.0f, 150.0f, 0.0f, 0.0f },
    { -350.0f, -6400.0f, -350.0f, -6250.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -100.0f, -6400.0f, -100.0f, -6250.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -6250.0f, -100.0f, -6250.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -6400.0f, -100.0f, -6400.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 100.0f, -6525.0f, 100.0f, -7050.0f, 0.0f, 150.0f, 0.0f, 0.0f },
    { 350.0f, -7050.0f, 350.0f, -6525.0f, 0.0f, 0.0f, 0.0f, 150.0f },
    { -350.0f, -6800.0f, -350.0f, -6650.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -100.0f, -6800.0f, -100.0f, -6650.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -6650.0f, -100.0f, -6650.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -6800.0f, -100.0f, -6800.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -7050.0f, 350.0f, -7050.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -7350.0f, -350.0f, -7050.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 350.0f, -7350.0f, 350.0f, -7050.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -8400.0f, -350.0f, -7350.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -100.0f, -8400.0f, -100.0f, -7350.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -7350.0f, 350.0f, -7350.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -7875.0f, -350.0f, -7350.0f, 0.0f, 150.0f, 0.0f, 0.0f },
    { -100.0f, -7350.0f, -100.0f, -7875.0f, 0.0f, 0.0f, 0.0f, 150.0f },
    { 100.0f, -7750.0f, 100.0f, -7600.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 350.0f, -7750.0f, 350.0f, -7600.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 100.0f, -7600.0f, 350.0f, -7600.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 100.0f, -7750.0f, 350.0f, -7750.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -8400.0f, -350.0f, -7875.0f, 0.0f, 0.0f, 0.0f, 150.0f },
    { -100.0f, -7875.0f, -100.0f, -8400.0f, 0.0f, 150.0f, 0.0f, 0.0f },
    { 100.0f, -8150.0f, 100.0f, -8000.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 350.0f, -8150.0f, 350.0f, -8000.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 100.0f, -8000.0f, 350.0f, -8000.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 100.0f, -8150.0f, 350.0f, -8150.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -8400.0f, 350.0f, -8400.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -350.0f, -8850.0f, -350.0f, -8400.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { 350.0f, -8850.0f, 350.0f, -8400.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
    { -415.0f, -8570.0f, -315.0f, -8570.0f, 0.0f, 700.0f, 0.0f, 700.0f },
    { 315.0f, -8810.0f, 315.0f, -8570.0f, 0.0f, 700.0f, 0.0f, 700.0f },
    { 315.0f, -8570.0f, 410.0f, -8570.0f, 0.0f, 700.0f, 0.0f, 700.0f },
    { -315.0f, -8810.0f, -315.0f, -8570.0f, 0.0f, 700.0f, 0.0f, 700.0f },
    { -315.0f, -8810.0f, -100.0f, -8810.0f, 0.0f, 700.0f, 0.0f, 700.0f },
    { 100.0f, -8810.0f, 315.0f, -8810.0f, 0.0f, 700.0f, 0.0f, 700.0f },
    { 100.0f, -9100.0f, 100.0f, -8810.0f, 0.0f, 700.0f, 0.0f, 700.0f },
    { -100.0f, -9100.0f, -100.0f, -8810.0f, 0.0f, 700.0f, 0.0f, 700.0f },
    { -350.0f, -8850.0f, 350.0f, -8850.0f, -2000.0f, 0.0f, -2000.0f, 0.0f },
};

/* the rope hook for each frame of the rope's 309 frame swing: height, z, pitch in degrees (x is 0) */
static const float ukHook[UK_HOOK_NUM][3] = {
    { 400.0f, 1260.2f, 0.0f },
    { 478.3f, 1260.2f, 0.0f },
    { 549.75f, 1260.2f, 0.0f },
    { 614.03f, 1260.2f, 0.0f },
    { 670.81f, 1260.2f, 0.0f },
    { 719.75f, 1260.2f, 0.0f },
    { 760.53f, 1260.2f, 0.0f },
    { 792.82f, 1260.2f, 0.0f },
    { 816.3f, 1260.2f, 0.0f },
    { 830.62f, 1260.2f, 0.0f },
    { 835.47f, 1260.2f, 0.0f },
    { 835.3f, 1259.81f, -0.82f },
    { 835.14f, 1259.41f, -1.65f },
    { 834.97f, 1259.0f, -2.47f },
    { 834.8f, 1258.58f, -3.29f },
    { 834.62f, 1258.14f, -4.12f },
    { 834.43f, 1257.69f, -4.94f },
    { 834.25f, 1257.22f, -5.76f },
    { 834.07f, 1256.73f, -6.58f },
    { 833.88f, 1256.22f, -7.41f },
    { 833.7f, 1255.7f, -8.23f },
    { 833.51f, 1255.15f, -9.05f },
    { 833.32f, 1254.59f, -9.88f },
    { 833.12f, 1254.0f, -10.7f },
    { 832.92f, 1253.39f, -11.52f },
    { 832.72f, 1252.77f, -12.35f },
    { 832.51f, 1252.12f, -13.17f },
    { 832.29f, 1251.43f, -13.99f },
    { 832.07f, 1250.73f, -14.82f },
    { 831.84f, 1250.01f, -15.64f },
    { 831.6f, 1249.25f, -16.46f },
    { 831.35f, 1248.47f, -17.29f },
    { 831.1f, 1247.66f, -18.11f },
    { 830.85f, 1246.82f, -18.93f },
    { 830.6f, 1245.94f, -19.76f },
    { 830.34f, 1245.04f, -20.58f },
    { 830.07f, 1244.1f, -21.4f },
    { 829.78f, 1243.12f, -22.22f },
    { 829.5f, 1242.11f, -23.05f },
    { 829.22f, 1241.08f, -23.87f },
    { 828.93f, 1240.0f, -24.69f },
    { 828.63f, 1238.88f, -25.52f },
    { 828.31f, 1237.74f, -26.34f },
    { 827.98f, 1236.56f, -27.16f },
    { 827.65f, 1235.34f, -27.99f },
    { 827.31f, 1234.07f, -28.81f },
    { 826.96f, 1232.75f, -29.63f },
    { 826.6f, 1231.39f, -30.45f },
    { 826.25f, 1230.01f, -31.28f },
    { 825.88f, 1228.58f, -32.1f },
    { 825.49f, 1227.08f, -32.0f },
    { 825.09f, 1225.56f, -31.91f },
    { 824.7f, 1224.01f, -31.81f },
    { 824.29f, 1222.39f, -31.72f },
    { 823.85f, 1220.71f, -31.62f },
    { 823.42f, 1219.0f, -31.53f },
    { 822.98f, 1217.25f, -31.43f },
    { 822.53f, 1215.44f, -31.33f },
    { 822.07f, 1213.57f, -31.24f },
    { 821.59f, 1211.65f, -31.14f },
    { 821.1f, 1209.69f, -31.04f },
    { 820.58f, 1207.65f, -30.95f },
    { 820.08f, 1205.59f, -30.85f },
    { 819.56f, 1203.45f, -30.76f },
    { 819.02f, 1201.25f, -30.66f },
    { 818.45f, 1199.02f, -30.56f },
    { 817.88f, 1196.7f, -30.47f },
    { 817.3f, 1194.34f, -30.37f },
    { 816.71f, 1191.94f, -30.28f },
    { 816.11f, 1189.44f, -30.18f },
    { 815.49f, 1186.89f, -30.09f },
    { 814.86f, 1184.29f, -29.99f },
    { 814.21f, 1181.61f, -29.9f },
    { 813.54f, 1178.88f, -29.8f },
    { 812.86f, 1176.08f, -29.71f },
    { 812.17f, 1173.22f, -29.62f },
    { 811.46f, 1170.27f, -29.52f },
    { 810.74f, 1167.29f, -29.43f },
    { 810.0f, 1164.21f, -29.34f },
    { 809.25f, 1161.08f, -29.24f },
    { 808.37f, 1157.62f, -29.15f },
    { 807.47f, 1154.07f, -29.05f },
    { 806.56f, 1150.48f, -28.96f },
    { 805.63f, 1146.79f, -28.86f },
    { 804.69f, 1143.04f, -28.77f },
    { 803.73f, 1139.2f, -28.67f },
    { 802.72f, 1135.29f, -28.58f },
    { 801.71f, 1131.32f, -28.48f },
    { 800.68f, 1127.26f, -28.39f },
    { 799.63f, 1123.13f, -28.29f },
    { 798.58f, 1118.92f, -28.2f },
    { 797.5f, 1114.62f, -28.1f },
    { 796.4f, 1110.25f, -28.01f },
    { 795.29f, 1105.8f, -27.91f },
    { 794.15f, 1101.27f, -27.82f },
    { 792.98f, 1096.66f, -27.72f },
    { 791.78f, 1091.97f, -27.63f },
    { 790.57f, 1087.2f, -27.54f },
    { 789.34f, 1082.31f, -27.44f },
    { 788.09f, 1077.36f, -27.35f },
    { 786.84f, 1072.33f, -27.25f },
    { 785.55f, 1067.21f, -27.15f },
    { 784.23f, 1061.99f, -27.06f },
    { 782.89f, 1056.66f, -26.96f },
    { 781.53f, 1051.26f, -26.87f },
    { 780.15f, 1045.78f, -26.77f },
    { 778.74f, 1040.19f, -26.68f },
    { 777.32f, 1034.53f, -26.58f },
    { 775.87f, 1028.76f, -26.48f },
    { 774.41f, 1022.89f, -26.39f },
    { 772.94f, 1016.92f, -26.29f },
    { 771.43f, 1010.87f, -26.19f },
    { 769.89f, 1004.71f, -26.09f },
    { 768.34f, 998.47f, -26.0f },
    { 766.75f, 992.1f, -25.9f },
    { 765.16f, 985.66f, -25.81f },
    { 763.53f, 979.09f, -25.71f },
    { 761.85f, 972.43f, -25.62f },
    { 760.18f, 965.69f, -25.52f },
    { 758.47f, 958.8f, -25.43f },
    { 756.75f, 951.84f, -25.33f },
    { 755.0f, 944.76f, -25.23f },
    { 753.21f, 937.56f, -25.14f },
    { 751.42f, 930.27f, -25.04f },
    { 749.59f, 922.86f, -24.95f },
    { 747.75f, 915.35f, -24.85f },
    { 745.88f, 907.75f, -24.76f },
    { 743.98f, 900.0f, -24.66f },
    { 742.06f, 892.16f, -24.56f },
    { 740.11f, 884.19f, -24.47f },
    { 738.12f, 876.12f, -24.37f },
    { 736.12f, 867.94f, -24.28f },
    { 734.09f, 859.62f, -24.18f },
    { 732.03f, 851.2f, -24.08f },
    { 729.96f, 842.66f, -23.99f },
    { 727.87f, 833.99f, -23.89f },
    { 725.75f, 825.19f, -23.8f },
    { 723.6f, 816.29f, -23.7f },
    { 721.43f, 807.26f, -23.61f },
    { 719.22f, 798.11f, -23.51f },
    { 716.99f, 788.82f, -23.42f },
    { 714.74f, 779.41f, -23.32f },
    { 712.46f, 769.87f, -23.22f },
    { 710.17f, 760.23f, -23.13f },
    { 707.84f, 750.44f, -23.03f },
    { 705.49f, 740.53f, -22.94f },
    { 703.11f, 730.46f, -22.84f },
    { 700.72f, 720.3f, -22.75f },
    { 698.29f, 709.96f, -22.66f },
    { 695.84f, 699.52f, -22.56f },
    { 693.35f, 688.93f, -22.47f },
    { 690.85f, 678.22f, -22.37f },
    { 688.35f, 667.36f, -22.28f },
    { 685.8f, 656.35f, -22.18f },
    { 683.23f, 645.23f, -22.09f },
    { 680.64f, 633.94f, -22.0f },
    { 678.03f, 622.53f, -21.9f },
    { 675.38f, 610.96f, -21.81f },
    { 672.71f, 599.25f, -21.71f },
    { 670.04f, 587.39f, -21.61f },
    { 667.33f, 575.38f, -21.52f },
    { 664.59f, 563.24f, -21.42f },
    { 661.84f, 550.96f, -21.33f },
    { 659.09f, 538.51f, -21.23f },
    { 656.3f, 525.91f, -21.14f },
    { 653.48f, 513.16f, -21.04f },
    { 650.64f, 500.26f, -20.95f },
    { 647.79f, 487.2f, -20.85f },
    { 644.93f, 473.98f, -20.76f },
    { 642.04f, 460.61f, -20.66f },
    { 639.12f, 447.07f, -20.57f },
    { 636.2f, 433.39f, -20.47f },
    { 633.25f, 419.54f, -20.38f },
    { 630.28f, 405.52f, -20.28f },
    { 627.3f, 391.35f, -20.19f },
    { 624.32f, 377.0f, -20.09f },
    { 621.31f, 362.49f, -19.99f },
    { 618.29f, 347.83f, -19.9f },
    { 615.26f, 333.0f, -19.8f },
    { 612.2f, 318.0f, -19.71f },
    { 609.13f, 302.81f, -19.61f },
    { 606.06f, 287.46f, -19.52f },
    { 602.97f, 271.92f, -19.42f },
    { 599.86f, 256.21f, -19.33f },
    { 596.75f, 240.34f, -19.23f },
    { 593.62f, 224.31f, -19.14f },
    { 590.49f, 208.09f, -19.04f },
    { 587.37f, 191.66f, -18.95f },
    { 584.22f, 175.06f, -18.85f },
    { 581.08f, 158.31f, -18.76f },
    { 577.92f, 141.36f, -18.66f },
    { 574.76f, 124.23f, -18.56f },
    { 571.59f, 106.91f, -18.47f },
    { 568.42f, 89.41f, -18.37f },
    { 565.26f, 71.73f, -18.28f },
    { 562.09f, 53.87f, -18.18f },
    { 558.9f, 35.82f, -18.09f },
    { 555.72f, 17.59f, -17.99f },
    { 552.55f, -0.85f, -17.9f },
    { 549.37f, -19.46f, -17.8f },
    { 546.18f, -38.27f, -17.71f },
    { 542.99f, -57.27f, -17.61f },
    { 539.81f, -76.44f, -17.52f },
    { 536.64f, -95.82f, -17.42f },
    { 533.45f, -115.4f, -17.33f },
    { 530.27f, -135.16f, -17.23f },
    { 527.08f, -155.15f, -17.13f },
    { 523.89f, -175.3f, -17.04f },
    { 520.71f, -195.66f, -16.94f },
    { 517.52f, -216.22f, -16.85f },
    { 514.34f, -236.98f, -16.75f },
    { 511.18f, -257.96f, -16.66f },
    { 508.01f, -279.12f, -16.56f },
    { 504.84f, -300.5f, -16.47f },
    { 501.67f, -322.05f, -16.37f },
    { 498.54f, -343.86f, -16.28f },
    { 495.4f, -365.83f, -16.18f },
    { 492.26f, -388.02f, -16.09f },
    { 489.13f, -410.44f, -15.99f },
    { 486.0f, -433.04f, -15.9f },
    { 482.89f, -455.89f, -15.8f },
    { 479.78f, -478.94f, -15.71f },
    { 476.69f, -502.19f, -15.61f },
    { 473.62f, -525.65f, -15.51f },
    { 470.56f, -549.35f, -15.42f },
    { 467.51f, -573.26f, -15.32f },
    { 464.48f, -597.38f, -15.23f },
    { 461.47f, -621.74f, -15.13f },
    { 458.47f, -646.34f, -15.04f },
    { 455.48f, -671.14f, -14.94f },
    { 452.53f, -696.16f, -14.85f },
    { 449.6f, -721.42f, -14.75f },
    { 446.69f, -746.9f, -14.66f },
    { 443.81f, -772.62f, -14.56f },
    { 440.97f, -798.57f, -14.47f },
    { 438.15f, -824.74f, -14.37f },
    { 435.37f, -851.18f, -14.28f },
    { 432.62f, -877.83f, -14.18f },
    { 429.93f, -904.73f, -14.08f },
    { 427.27f, -931.86f, -13.99f },
    { 424.65f, -959.26f, -13.89f },
    { 422.09f, -986.89f, -13.8f },
    { 419.59f, -1014.78f, -13.7f },
    { 417.15f, -1042.91f, -13.61f },
    { 414.78f, -1071.3f, -13.51f },
    { 412.48f, -1099.95f, -13.42f },
    { 410.24f, -1128.85f, -13.32f },
    { 408.09f, -1157.98f, -13.23f },
    { 406.02f, -1187.38f, -13.13f },
    { 404.05f, -1217.02f, -13.04f },
    { 402.15f, -1246.92f, -12.94f },
    { 400.35f, -1277.06f, -12.85f },
    { 398.65f, -1307.46f, -12.75f },
    { 397.04f, -1338.11f, -12.65f },
    { 395.53f, -1368.99f, -12.56f },
    { 394.12f, -1400.13f, -12.46f },
    { 392.81f, -1431.53f, -12.37f },
    { 391.6f, -1463.14f, -12.27f },
    { 390.51f, -1495.01f, -12.18f },
    { 389.52f, -1527.11f, -12.08f },
    { 388.63f, -1559.44f, -11.99f },
    { 387.82f, -1591.99f, -11.89f },
    { 387.11f, -1624.77f, -11.8f },
    { 386.48f, -1657.76f, -11.7f },
    { 385.92f, -1690.99f, -11.61f },
    { 385.44f, -1724.41f, -11.51f },
    { 385.0f, -1758.06f, -11.42f },
    { 384.61f, -1791.91f, -11.32f },
    { 384.24f, -1825.96f, -11.23f },
    { 383.89f, -1860.21f, -11.13f },
    { 383.97f, -1864.36f, -4.94f },
    { 384.4f, -1868.48f, 1.24f },
    { 385.17f, -1872.56f, 7.43f },
    { 386.28f, -1876.56f, 13.62f },
    { 387.73f, -1880.44f, 19.8f },
    { 389.48f, -1884.19f, 25.99f },
    { 391.54f, -1887.79f, 32.19f },
    { 389.44f, -1884.11f, 27.32f },
    { 387.66f, -1880.27f, 22.44f },
    { 386.21f, -1876.3f, 17.57f },
    { 385.1f, -1872.21f, 12.7f },
    { 384.34f, -1868.05f, 7.83f },
    { 383.95f, -1863.84f, 2.95f },
    { 383.9f, -1859.6f, -1.91f },
    { 384.22f, -1855.38f, -6.78f },
    { 384.89f, -1851.2f, -11.65f },
    { 385.92f, -1847.09f, -16.52f },
    { 385.27f, -1849.53f, -13.61f },
    { 384.73f, -1852.0f, -10.7f },
    { 384.33f, -1854.49f, -7.79f },
    { 384.04f, -1857.0f, -4.89f },
    { 383.89f, -1859.52f, -1.98f },
    { 383.87f, -1862.05f, 0.93f },
    { 383.98f, -1864.57f, 3.84f },
    { 384.22f, -1867.08f, 6.75f },
    { 384.08f, -1865.75f, 5.4f },
    { 383.98f, -1864.42f, 4.05f },
    { 383.91f, -1863.08f, 2.7f },
    { 383.88f, -1861.74f, 1.35f },
    { 383.88f, -1860.4f, 0.0f },
    { 373.13f, -1860.22f, 0.0f },
    { 343.96f, -1859.74f, 0.0f },
    { 300.96f, -1859.04f, 0.0f },
    { 248.75f, -1858.18f, 0.0f },
    { 191.94f, -1857.25f, 0.0f },
    { 135.14f, -1856.32f, 0.0f },
    { 82.93f, -1855.47f, 0.0f },
    { 39.94f, -1854.76f, 0.0f },
    { 10.77f, -1854.29f, 0.0f },
    { 0.02f, -1854.12f, 0.0f },
};

#endif
/* Camp Ukiki (Mario Party 7 minigame m762) rebuilt for Mario Party 4.
 *
 * This half is the race itself and knows nothing about the console: how a racer
 * runs, jumps, falls and is fished out, the stairs and the rope, the gates that
 * shut behind you, the goal, and the computer player. It is written so the same
 * text builds with the game (ukiki.c includes it) and on a PC (the test in
 * tools/ukiki runs whole races without the game).
 *
 * Numbers marked "MP7" are the original's, read out of its code and its
 * collision models; the course tables are in ukiki_data.h.
 *
 * The course runs along z from the start (z 9300) down to the goal (z -8700).
 * A racer's position is the point between its feet.
 */
#ifndef UKIKI_CORE_H
#define UKIKI_CORE_H

#define UK_RADIUS 40.0f       /* MP7: actor radius */
#define UK_HEIGHT 150.0f      /* MP7: actor height */
#define UK_GRAVITY 150.0f     /* MP7: taken off the fall speed every frame (speed is in 1/100 units) */
#define UK_JUMP_VEL 2814.6f   /* MP7: start speed of a jump, it tops out 250 above the ground */
#define UK_HOP_VEL 1172.9f    /* MP7: speed left when the button is let go within 10 frames */
#define UK_STICK_DIV 5.6f     /* MP7: stick units to speed, a full stick (72) runs 12.9 a frame */
#define UK_STEP 20.0f         /* how far below a floor the feet may be and still step onto it */
#define UK_FOOT 8.0f          /* walls lower than this above the feet do not stop you */
#define UK_STUMP_R 58.0f      /* MP7: the stumps' collision is 57 to 58 from their middle */
#define UK_NOFLOOR (-100000.0f)

#define UK_ANIM_IDLE 0
#define UK_ANIM_WALK 1
#define UK_ANIM_RUN 2
#define UK_ANIM_JUMP 3
#define UK_ANIM_HANG 4   /* on the rope */
#define UK_ANIM_CARRY 5  /* on Lakitu's line */

#define UK_EV_JUMP 0x01
#define UK_EV_LAND 0x02
#define UK_EV_FALL 0x04      /* fell off the course this frame */
#define UK_EV_GATE 0x08      /* gate number racer->gate starts to shut behind the racer */
#define UK_EV_ROPE 0x10      /* the rope starts to move */
#define UK_EV_ROPE_END 0x20  /* let go of the rope */
#define UK_EV_BACK 0x40      /* set down by Lakitu */
#define UK_EV_GOAL 0x80

/* fall: 0 racing, 1 falling, 2 Lakitu comes down, 3 lifts, 4 carries, 5 flies off while the racer drops */
/* rope: -1 not there yet, 0-3 climbing the four steps, 4 walking to the rope, 5 on it, 6 done */

typedef struct UkPad {
    float sx, sy; /* stick, -72..72; sy up = away from the camera = down the course */
    s32 a;        /* jump button held */
    s32 aDown;    /* jump button pressed this frame */
} UkPad;

typedef struct UkRacer {
    float x, y, z;
    float rotY;      /* 0 faces +z (toward the camera), 180 down the course */
    float pitch;     /* lean on the rope */
    float hang;      /* on the rope: how far the feet are below the hands */
    float velY;
    float gx, gz;    /* slope of the floor under the feet */
    s32 ground;      /* floor code under the feet, 0 in the air */
    s32 onSlide;     /* on one of the steep backs of the stair hurdles */
    s32 jump;        /* 0 no, 1 rising with the button held, 2 let go */
    s32 jumpTimer;
    s32 progress;    /* MP7: 0x10 start, 0x20, 0x21, 0x30, 0x31, 0x40, 0x50, 0x51, 0x52 */
    s32 gate;        /* gates shut behind this racer */
    s32 fall;
    s32 fallTimer;
    s32 rope;
    s32 ropeTimer;
    s32 ropeAt;
    s32 goal;
    s32 anim;
    s32 ev;
    s32 falls;       /* how often this racer fell (for the test and the computer player) */
    float speed;     /* ground speed this frame */
    float lakX, lakY, lakZ;
    float tgtX, tgtY, tgtZ;
    s32 lakShow;
    /* computer player */
    s32 aiDiff;
    s32 aiWp;        /* next waypoint, -1 while in the stump field */
    s32 aiRow;
    float aiLaneX;
    s32 aiHold;
    s32 aiLaneA, aiLaneB;
    s32 aiStuck;
    float aiLastZ;
    float aiWobble;
} UkRacer;

static u32 ukSeed = 12345;

static s32 UkRand(s32 n)
{
    ukSeed = ukSeed * 1103515245 + 12345;
    return (s32)((ukSeed >> 16) % (u32)n);
}

/* ---- course tables (MP7) ---------------------------------------------------- */

/* gates, by z. A racer cannot go back past a gate that has shut. */
static const float ukGateZ[5] = { 8750.0f, 5400.0f, 2100.0f, -2550.0f, -5750.0f };

/* where Lakitu sets a racer down, by progress */
static const s16 ukBackProgress[9] = { 0x10, 0x20, 0x21, 0x30, 0x31, 0x40, 0x50, 0x51, 0x52 };
static const float ukBackPos[9][3] = {
    { 0.0f, 0.0f, 8350.0f },
    { 0.0f, 0.0f, 5100.0f },
    { 0.0f, 0.0f, 3950.0f },
    { 0.0f, 0.0f, 1850.0f },
    { -100.0f, -100.0f, -1950.0f },
    { 0.0f, 0.0f, -2850.0f },
    { 0.0f, 0.0f, -6050.0f },
    { 0.0f, 0.0f, -7300.0f },
    { 0.0f, 0.0f, -8600.0f },
};

/* the four steps up to the rope and the spot where it is taken */
static const float ukStair[5][3] = {
    { 0.0f, 100.0f, 1780.0f },
    { 0.0f, 200.0f, 1680.0f },
    { 0.0f, 300.0f, 1580.0f },
    { 0.0f, 400.0f, 1480.0f },
    { 0.0f, 400.0f, 1260.2f },
};

/* over the pits Lakitu comes down in the gap the racer fell into: from, to, Lakitu's z */
static const float ukLakituGap[14][3] = {
    { 5100.0f, 4900.0f, 4950.0f },
    { 4750.0f, 4550.0f, 4600.0f },
    { 4400.0f, 4200.0f, 4250.0f },
    { 3900.0f, 3700.0f, 3750.0f },
    { 3550.0f, 3350.0f, 3400.0f },
    { 3200.0f, 3000.0f, 3050.0f },
    { 2850.0f, 2650.0f, 2700.0f },
    { 2500.0f, 2300.0f, 2350.0f },
    { -6000.0f, -6250.0f, -6150.0f },
    { -6400.0f, -6650.0f, -6550.0f },
    { -6800.0f, -7050.0f, -6950.0f },
    { -7350.0f, -7600.0f, -7500.0f },
    { -7750.0f, -8000.0f, -7900.0f },
    { -8150.0f, -8400.0f, -8300.0f },
};

/* the 28 stumps of the first field: x, z. The models stand here. */
#define UK_STUMP_NUM 28
static const float ukStumpPos[UK_STUMP_NUM][2] = {
    { -300.0f, 7950.0f }, { 0.0f, 7950.0f }, { 300.0f, 7950.0f },
    { -150.0f, 7750.0f }, { 150.0f, 7750.0f },
    { -300.0f, 7550.0f }, { 0.0f, 7550.0f }, { 300.0f, 7550.0f },
    { -150.0f, 7350.0f }, { 150.0f, 7350.0f },
    { -300.0f, 7150.0f }, { 0.0f, 7150.0f }, { 300.0f, 7150.0f },
    { -75.0f, 6750.0f }, { 75.0f, 6750.0f },
    { -300.0f, 6500.0f }, { -150.0f, 6500.0f }, { 150.0f, 6500.0f },
    { -150.0f, 6250.0f }, { 150.0f, 6250.0f }, { 300.0f, 6250.0f },
    { -150.0f, 6000.0f }, { 0.0f, 6000.0f }, { 150.0f, 6000.0f },
    { -300.0f, 5750.0f }, { -150.0f, 5750.0f }, { 0.0f, 5750.0f }, { 300.0f, 5750.0f },
};
/* what stops a racer there: single stumps, and stumps standing shoulder to shoulder as one wall: x from, x to, z */
#define UK_STUMPCOL_NUM 21
static const float ukStumpCol[UK_STUMPCOL_NUM][3] = {
    { -300.0f, -300.0f, 7950.0f }, { 0.0f, 0.0f, 7950.0f }, { 300.0f, 300.0f, 7950.0f },
    { -150.0f, -150.0f, 7750.0f }, { 150.0f, 150.0f, 7750.0f },
    { -300.0f, -300.0f, 7550.0f }, { 0.0f, 0.0f, 7550.0f }, { 300.0f, 300.0f, 7550.0f },
    { -150.0f, -150.0f, 7350.0f }, { 150.0f, 150.0f, 7350.0f },
    { -300.0f, -300.0f, 7150.0f }, { 0.0f, 0.0f, 7150.0f }, { 300.0f, 300.0f, 7150.0f },
    { -89.0f, 89.0f, 6750.0f },
    { -314.0f, -136.0f, 6500.0f }, { 150.0f, 150.0f, 6500.0f },
    { -150.0f, -150.0f, 6250.0f }, { 136.0f, 314.0f, 6250.0f },
    { -164.0f, 164.0f, 6000.0f },
    { -314.0f, 14.0f, 5750.0f }, { 300.0f, 300.0f, 5750.0f },
};

/* ---- floors and walls --------------------------------------------------------- */

/* Height of the highest floor at (x, z) that is not above yMax. UK_NOFLOOR if
 * there is none. code and the floor's slope come back when asked for. */
static float UkFloor(float x, float z, float yMax, s32 *code, float *gx, float *gz)
{
    float best = UK_NOFLOOR;
    s32 i;

    for (i = 0; i < UK_FLOOR_NUM; i++) {
        const float *f = ukFloor[i];
        float d, a, b, c, y;

        if ((z > f[1] && z > f[3] && z > f[5]) || (z < f[1] && z < f[3] && z < f[5])) {
            continue;
        }
        if ((x > f[0] && x > f[2] && x > f[4]) || (x < f[0] && x < f[2] && x < f[4])) {
            continue;
        }
        d = (f[3] - f[5]) * (f[0] - f[4]) + (f[4] - f[2]) * (f[1] - f[5]);
        if (d > -0.5f && d < 0.5f) {
            continue;
        }
        a = ((f[3] - f[5]) * (x - f[4]) + (f[4] - f[2]) * (z - f[5])) / d;
        b = ((f[5] - f[1]) * (x - f[4]) + (f[0] - f[4]) * (z - f[5])) / d;
        c = 1.0f - a - b;
        if (a < -0.0005f || b < -0.0005f || c < -0.0005f) {
            continue;
        }
        y = a * f[6] + b * f[7] + c * f[8];
        if (y > yMax || y <= best) {
            continue;
        }
        best = y;
        if (code) {
            *code = ukFloorCode[i];
        }
        if (gx) {
            *gx = ((f[6] - f[8]) * (f[3] - f[5]) + (f[7] - f[8]) * (f[5] - f[1])) / d;
            *gz = ((f[6] - f[8]) * (f[4] - f[2]) + (f[7] - f[8]) * (f[0] - f[4])) / d;
        }
    }
    return best;
}

/* Push the point (x, z) of a racer whose feet are at y out of the walls and stumps. */
static void UkWalls(float *px, float *pz, float y)
{
    s32 pass, i, hit;

    for (pass = 0; pass < 3; pass++) {
        hit = 0;
        for (i = 0; i < UK_WALL_NUM; i++) {
            const float *w = ukWall[i];
            float dx, dz, t, cx, cz, ex, ez, d2, lo, hi, d;

            if ((*pz > w[1] + UK_RADIUS && *pz > w[3] + UK_RADIUS) || (*pz < w[1] - UK_RADIUS && *pz < w[3] - UK_RADIUS)) {
                continue;
            }
            dx = w[2] - w[0];
            dz = w[3] - w[1];
            t = ((*px - w[0]) * dx + (*pz - w[1]) * dz) / (dx * dx + dz * dz);
            if (t < 0.0f) {
                t = 0.0f;
            }
            if (t > 1.0f) {
                t = 1.0f;
            }
            cx = w[0] + dx * t;
            cz = w[1] + dz * t;
            ex = *px - cx;
            ez = *pz - cz;
            d2 = ex * ex + ez * ez;
            if (d2 >= UK_RADIUS * UK_RADIUS) {
                continue;
            }
            lo = w[4] + (w[6] - w[4]) * t;
            hi = w[5] + (w[7] - w[5]) * t;
            if (hi <= y + UK_FOOT || lo >= y + UK_HEIGHT) {
                continue;
            }
            d = UK_SQRT(d2);
            if (d < 0.01f) {
                /* right on the wall's line: step off it sideways */
                d = UK_SQRT(dx * dx + dz * dz);
                *px = cx + dz / d * UK_RADIUS;
                *pz = cz - dx / d * UK_RADIUS;
            }
            else {
                *px = cx + ex / d * UK_RADIUS;
                *pz = cz + ez / d * UK_RADIUS;
            }
            hit = 1;
        }
        if (y < 400.0f && y > -UK_HEIGHT && *pz > 5600.0f && *pz < 8100.0f) {
            for (i = 0; i < UK_STUMPCOL_NUM; i++) {
                const float *s = ukStumpCol[i];
                float cx, ex, ez, d2, d, r;

                r = UK_RADIUS + UK_STUMP_R;
                ez = *pz - s[2];
                if (ez > r || ez < -r) {
                    continue;
                }
                cx = *px;
                if (cx < s[0]) {
                    cx = s[0];
                }
                if (cx > s[1]) {
                    cx = s[1];
                }
                ex = *px - cx;
                d2 = ex * ex + ez * ez;
                if (d2 >= r * r) {
                    continue;
                }
                d = UK_SQRT(d2);
                if (d < 0.01f) {
                    *pz = s[2] + r;
                }
                else {
                    *px = cx + ex / d * r;
                    *pz = s[2] + ez / d * r;
                }
                hit = 1;
            }
        }
        if (!hit) {
            break;
        }
    }
}

/* ---- one racer ---------------------------------------------------------------- */

static void UkRacerInit(UkRacer *r, s32 aiDiff)
{
    r->x = 0.0f;
    r->y = 0.0f;
    r->z = 9300.0f;
    r->rotY = 180.0f;
    r->pitch = 0.0f;
    r->hang = 0.0f;
    r->velY = 0.0f;
    r->gx = r->gz = 0.0f;
    r->ground = 1;
    r->onSlide = 0;
    r->jump = 0;
    r->jumpTimer = 0;
    r->progress = 0x10;
    r->gate = 0;
    r->fall = 0;
    r->fallTimer = 0;
    r->rope = -1;
    r->ropeTimer = 0;
    r->ropeAt = 0;
    r->goal = 0;
    r->anim = UK_ANIM_IDLE;
    r->ev = 0;
    r->falls = 0;
    r->speed = 0.0f;
    r->lakX = 0.0f;
    r->lakY = 2000.0f;
    r->lakZ = 9300.0f;
    r->tgtX = r->tgtY = r->tgtZ = 0.0f;
    r->lakShow = 0;
    r->aiDiff = aiDiff;
    r->aiWp = -1;
    r->aiRow = 0;
    r->aiLaneX = 9999.0f;
    r->aiHold = 0;
    r->aiLaneA = UkRand(2);
    r->aiLaneB = UkRand(2);
    r->aiStuck = 0;
    r->aiLastZ = 9300.0f;
    r->aiWobble = 0.0f;
}

/* Gravity, the move (vx, vz) and the ground and walls: one frame. */
static void UkPhysics(UkRacer *r, float vx, float vz)
{
    float oldY = r->y;
    float h, gx, gz, k, wallY;
    s32 code;
    s32 stood = r->ground && r->velY < 0.001f;

    if (r->ground && !r->onSlide && (vx != 0.0f || vz != 0.0f)) {
        /* a hill costs speed on the way up and gives a little on the way down */
        k = vx * r->gx + vz * r->gz;
        if (k > 0.5f) {
            vx *= 0.8f;
            vz *= 0.8f;
        }
        else if (k < -0.5f) {
            vx *= 1.1f;
            vz *= 1.1f;
        }
    }
    if (r->onSlide) {
        /* no footing: slide down faster than anyone can run up */
        k = UK_SQRT(r->gx * r->gx + r->gz * r->gz);
        if (k > 0.01f) {
            vx -= r->gx / k * 14.0f;
            vz -= r->gz / k * 14.0f;
        }
    }
    if (r->ground && r->velY < 0.001f) {
        r->velY = -UK_GRAVITY * 5.0f; /* MP7: keeps the feet pressed to the ground */
    }
    r->velY -= UK_GRAVITY;
    if (r->velY < -6000.0f) {
        r->velY = -6000.0f;
    }
    r->x += vx;
    r->z += vz;
    r->y += r->velY / 100.0f;
    /* feet on the ground stay at its height for the walls: the press-down above is not a real drop */
    wallY = (stood || oldY < r->y) ? oldY : r->y;
    UkWalls(&r->x, &r->z, wallY);
    r->speed = UK_SQRT(vx * vx + vz * vz);
    code = 0;
    gx = gz = 0.0f;
    h = UkFloor(r->x, r->z, oldY + UK_STEP, &code, &gx, &gz);
    r->onSlide = 0;
    if (h > UK_NOFLOOR && r->velY <= 0.0f && r->y <= h) {
        r->y = h;
        r->gx = gx;
        r->gz = gz;
        if (code & 0x7F) {
            if (!r->ground) {
                r->ev |= UK_EV_LAND;
            }
            r->ground = code;
            r->velY = 0.0f;
        }
        else {
            r->ground = 0;
            r->onSlide = 1;
            if (r->velY < -900.0f) {
                r->velY = -900.0f;
            }
        }
    }
    else {
        r->ground = 0;
    }
}

/* A racer steered by the pad: MP7's walk and jump. */
static void UkControl(UkRacer *r, const UkPad *pad)
{
    float vx = pad->sx / UK_STICK_DIV;
    float vz = -pad->sy / UK_STICK_DIV;
    float sp2 = vx * vx + vz * vz;

    if (sp2 >= 0.000001f) {
        r->rotY = UK_ATAN2D(vx, vz);
    }
    switch (r->jump) {
        case 0:
            if (r->ground && pad->aDown) {
                r->jump = 1;
                r->jumpTimer = 1;
                r->velY = UK_JUMP_VEL;
                r->ev |= UK_EV_JUMP;
            }
            break;
        case 1:
            if (r->jumpTimer >= 10) {
                r->jump = 2;
            }
            else if (r->ground && r->velY < 0.001f) {
                r->jump = 0;
            }
            else if (!pad->a) {
                r->velY = UK_HOP_VEL;
                r->jump = 2;
            }
            r->jumpTimer++;
            break;
        default:
            if (r->ground && r->velY < 0.001f) {
                r->jump = 0;
            }
            break;
    }
    UkPhysics(r, vx, vz);
    if (r->ground) {
        r->anim = sp2 > 25.0f ? UK_ANIM_RUN : (sp2 > 0.001f ? UK_ANIM_WALK : UK_ANIM_IDLE);
    }
    else if (r->jump || r->velY < -1500.0f || r->onSlide) {
        r->anim = UK_ANIM_JUMP;
    }
}

/* A racer walked by the game toward (tx, tz). TRUE once there. (MP7: MgActorVecChase) */
static s32 UkChase(UkRacer *r, float tx, float tz, float speed, float radius)
{
    float dx = tx - r->x;
    float dz = tz - r->z;
    float d2 = dx * dx + dz * dz;
    float d;

    if (d2 < radius * radius + 0.001f) {
        UkPhysics(r, 0.0f, 0.0f);
        if (r->ground) {
            r->anim = UK_ANIM_IDLE;
        }
        return 1;
    }
    d = UK_SQRT(d2);
    r->rotY = UK_ATAN2D(dx, dz);
    UkPhysics(r, dx / d * speed, dz / d * speed);
    if (r->ground) {
        r->anim = speed > 5.0f ? UK_ANIM_RUN : UK_ANIM_WALK;
    }
    return 0;
}

/* ---- the computer player ---------------------------------------------------- */

/* gaps between the stumps, row by row (MP7's own table) */
static const float ukAiRowZ[11] = { 7950.0f, 7750.0f, 7550.0f, 7350.0f, 7150.0f, 6750.0f, 6500.0f, 6250.0f, 6000.0f, 5750.0f, 5500.0f };
static const s8 ukAiRowNum[11] = { 2, 3, 2, 3, 2, 2, 2, 2, 2, 1, 1 };
static const float ukAiRowX[11][3] = {
    { -150.0f, 150.0f, 0.0f },
    { -300.0f, 0.0f, 300.0f },
    { -150.0f, 150.0f, 0.0f },
    { -300.0f, 0.0f, 300.0f },
    { -150.0f, 150.0f, 0.0f },
    { -225.0f, 225.0f, 0.0f },
    { 0.0f, 300.0f, 0.0f },
    { -300.0f, 0.0f, 0.0f },
    { -300.0f, 300.0f, 0.0f },
    { 150.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
};

/* the rest of the way: x, z. x 1000 = the side picked for the first half of the
 * last stretch (pads on the left, the hill on the right), 2000 = for its second
 * half (hill on the left, pads on the right). */
#define UK_AI_WP_NUM 36
static const float ukAiWp[UK_AI_WP_NUM][2] = {
    { 0.0f, 5160.0f }, { 0.0f, 4825.0f }, { 0.0f, 4475.0f }, { 0.0f, 4150.0f }, { 0.0f, 3950.0f },
    { 0.0f, 3625.0f }, { 0.0f, 3275.0f }, { 0.0f, 2925.0f }, { 0.0f, 2575.0f }, { 0.0f, 2250.0f },
    { 0.0f, 1850.0f },
    { 0.0f, -2090.0f }, { 0.0f, -2400.0f }, { 0.0f, -3100.0f }, { 0.0f, -3350.0f }, { 0.0f, -3800.0f },
    { 0.0f, -4050.0f }, { 0.0f, -4350.0f }, { 0.0f, -4700.0f }, { 0.0f, -4950.0f }, { 0.0f, -5150.0f },
    { 0.0f, -5700.0f },
    { 1000.0f, -5970.0f }, { 1000.0f, -6325.0f }, { 1000.0f, -6725.0f }, { 1000.0f, -7020.0f },
    { 2000.0f, -7300.0f }, { 2000.0f, -7675.0f }, { 2000.0f, -8075.0f }, { 2000.0f, -8430.0f },
    { 0.0f, -8600.0f }, { 0.0f, -8800.0f }, { 0.0f, -9000.0f }, { 0.0f, -9050.0f }, { 0.0f, -9060.0f }, { 0.0f, -9070.0f },
};

/* frames in the air for a jump with the button held 1 to 10 frames, landing at the height it started from */
static const float ukAiAir[10] = { 17.4f, 20.1f, 22.4f, 24.5f, 26.5f, 28.4f, 30.2f, 31.8f, 33.4f, 37.0f };

/* Lakitu has set the racer down somewhere behind: pick the way up again from there. */
static void UkAiBack(UkRacer *r)
{
    s32 i;

    r->aiHold = 0;
    if (r->z > 5480.0f) {
        r->aiWp = -1;
        r->aiRow = 0;
        r->aiLaneX = 9999.0f;
        return;
    }
    for (i = 0; i < UK_AI_WP_NUM - 1; i++) {
        if (ukAiWp[i][1] <= r->z + 60.0f) {
            break;
        }
    }
    r->aiWp = i;
    /* fell off the pads: take the hill this time */
    if (r->progress == 0x50) {
        r->aiLaneA = 1;
    }
    if (r->progress == 0x51) {
        r->aiLaneB = 0;
    }
}

/* MP7: the computer runs 8 a frame, the good ones 10 (a full stick is 12.9) */
static float UkAiSpeed(s32 aiDiff)
{
    return aiDiff >= 3 ? 10.0f : (aiDiff == 2 ? 9.5f : 8.0f);
}

static void UkAiPad(UkRacer *r, UkPad *pad)
{
    float tx = 0.0f, tz = 0.0f;
    float dx, dz, d, speed, ux, uz, look, fy, t;
    s32 i, n, best;

    pad->sx = pad->sy = 0.0f;
    pad->a = pad->aDown = 0;
    speed = UkAiSpeed(r->aiDiff);
#ifdef UKIKI_TEST
    if (ukTestSpeed > 0.0f) {
        speed = ukTestSpeed;
    }
#endif
    if (r->z > 5480.0f && r->aiWp < 0) {
        /* the stump field: head for a gap of the next row */
        while (r->aiRow < 11 && r->z < ukAiRowZ[r->aiRow] + 15.0f) {
            r->aiRow++;
            r->aiLaneX = 9999.0f;
        }
        if (r->aiRow >= 11) {
            r->aiWp = 0;
        }
        else {
            if (r->aiLaneX > 9000.0f) {
                n = ukAiRowNum[r->aiRow];
                best = 0;
                for (i = 1; i < n; i++) {
                    float a = ukAiRowX[r->aiRow][i] - r->x;
                    float b = ukAiRowX[r->aiRow][best] - r->x;
                    if (a * a < b * b) {
                        best = i;
                    }
                }
                if (r->aiDiff < 2 && UkRand(4) == 0) {
                    best = UkRand(n); /* the weaker ones sometimes take the long way round */
                }
                r->aiLaneX = ukAiRowX[r->aiRow][best];
            }
            tx = r->aiLaneX;
            tz = ukAiRowZ[r->aiRow];
        }
    }
    if (r->aiWp < 0 && r->z <= 5480.0f) {
        r->aiWp = 0;
    }
    if (r->aiWp >= 0) {
        while (1) {
            tx = ukAiWp[r->aiWp][0];
            tz = ukAiWp[r->aiWp][1];
            if (tx == 1000.0f) {
                tx = r->aiLaneA ? 225.0f : -225.0f;
            }
            else if (tx == 2000.0f) {
                tx = r->aiLaneB ? 225.0f : -225.0f;
            }
            dx = tx - r->x;
            dz = tz - r->z;
            if (r->aiWp < UK_AI_WP_NUM - 1 && (dx * dx + dz * dz < 30.0f * 30.0f || (r->z < tz + 10.0f && dx > -60.0f && dx < 60.0f))) {
                r->aiWp++;
                continue;
            }
            break;
        }
    }
    dx = tx - r->x;
    dz = tz - r->z;
    d = UK_SQRT(dx * dx + dz * dz);
    if (d < 1.0f) {
        return;
    }
    ux = dx / d;
    uz = dz / d;
    pad->sx = ux * speed * UK_STICK_DIV;
    pad->sy = -uz * speed * UK_STICK_DIV;
    if (r->aiHold > 0) {
        r->aiHold--;
        pad->a = 1;
    }
    if (r->ground && !r->jump && r->aiHold <= 0) {
        /* a step in the way? */
        fy = UkFloor(r->x + ux * 50.0f, r->z + uz * 50.0f, r->y + 240.0f, 0, 0, 0);
        if (fy > r->y + UK_STEP + 30.0f) {
            pad->a = pad->aDown = 1;
            r->aiHold = 10;
            return;
        }
        /* a pit ahead? Then find its far side and jump for the middle of what comes after. */
        look = speed + 6.0f;
        fy = UkFloor(r->x + ux * look, r->z + uz * look, r->y + UK_STEP, 0, 0, 0);
        if (fy <= UK_NOFLOOR) {
            float end = -1.0f, len = 0.0f, want;
            for (t = look; t < 700.0f; t += 10.0f) {
                fy = UkFloor(r->x + ux * t, r->z + uz * t, r->y + UK_STEP, 0, 0, 0);
                if (end < 0.0f) {
                    if (fy > UK_NOFLOOR) {
                        end = t;
                    }
                }
                else {
                    if (fy <= UK_NOFLOOR || len >= 160.0f) {
                        break;
                    }
                    len += 10.0f;
                }
            }
            if (end < 0.0f) {
                return; /* nothing to jump to: stay put */
            }
            want = end + (len < 160.0f ? len * 0.5f : 80.0f);
            n = 10;
            for (i = 0; i < 10; i++) {
                if (ukAiAir[i] * speed >= want) {
                    n = i + 1;
                    break;
                }
            }
            if (r->aiDiff < 2 && UkRand(8) == 0) {
                n += UkRand(5) - 2; /* the weaker ones misjudge a jump now and then */
                if (n < 1) {
                    n = 1;
                }
                if (n > 10) {
                    n = 10;
                }
            }
            pad->a = pad->aDown = 1;
            r->aiHold = n;
        }
    }
}

/* ---- the race, one frame of one racer --------------------------------------- */

/* pad: the player's or the computer's; ignored while the game moves the racer. */
static void UkRacerStep(UkRacer *r, const UkPad *padIn)
{
    UkPad pad;
    float lim, d, dx, dz;
    s32 lock = 0;
    s32 i;

    pad = *padIn;
    r->ev = 0;
    /* MP7: progress from the floor underfoot and from z */
    if (r->ground & 2) {
        if (r->z < 0.0f && r->progress == 0x30) {
            r->progress = 0x31;
        }
    }
    else if (r->ground & 4) {
        if (r->z >= 0.0f) {
            if (r->progress == 0x10) {
                r->progress = 0x20;
            }
        }
        else if (r->progress == 0x31) {
            r->progress = 0x40;
        }
    }
    else if (r->ground & 8) {
        if (r->z >= 0.0f) {
            if (r->progress == 0x20) {
                r->progress = 0x21;
            }
        }
        else if (r->progress == 0x40) {
            r->progress = 0x50;
        }
    }
    else if (r->ground & 0x10) {
        if (r->z >= 0.0f) {
            if (r->progress == 0x21) {
                r->progress = 0x30;
            }
        }
        else if (r->progress == 0x50) {
            r->progress = 0x51;
        }
    }
    else if ((r->ground & 0x20) && r->z < 0.0f && r->progress == 0x51) {
        r->progress = 0x52;
    }
    if (r->gate == 0 && r->z < ukGateZ[1] - 100.0f && r->progress == 0x10) {
        r->progress = 0x20;
    }
    else if (r->gate == 1 && r->z < ukGateZ[2] - 100.0f && r->progress == 0x21) {
        r->progress = 0x30;
    }
    else if (r->gate == 2 && r->z < ukGateZ[3] - 100.0f && r->progress == 0x31) {
        r->progress = 0x40;
    }
    else if (r->gate == 3 && r->z < ukGateZ[4] - 100.0f && r->progress == 0x40) {
        r->progress = 0x50;
    }
    /* MP7: the gate behind shuts */
    if ((r->gate == 0 && r->progress == 0x20) || (r->gate == 1 && r->progress == 0x30) || (r->gate == 2 && r->progress == 0x40)
        || (r->gate == 3 && r->progress == 0x50)) {
        r->gate++;
        r->ev |= UK_EV_GATE;
    }
    if (r->fall < 2 && r->rope != 5) {
        lim = ukGateZ[r->gate] - 100.0f;
        if (r->gate == 0) {
            lim -= 180.0f;
        }
        if (r->z > lim) {
            r->z = lim;
        }
        if ((r->x < -350.0f || r->x > 350.0f) && r->z < -8650.0f) {
            r->z = -8650.0f;
        }
        if (!r->goal && ((r->ground & 0x40) || r->z < -8700.0f)) {
            r->goal = 1;
            r->ev |= UK_EV_GOAL;
        }
    }
    /* MP7: falling off and Lakitu */
    switch (r->fall) {
        case 0:
            r->lakX = r->x;
            r->lakZ = r->z;
            r->lakY = 2000.0f;
            if (r->rope != 5 && r->y < (r->progress == 0x31 ? -200.0f : -100.0f)) {
                r->fall = 1;
                r->falls++;
                r->ev |= UK_EV_FALL;
            }
            break;
        case 1:
            lock = 1;
            if (r->y < -1000.0f) {
                r->fall = 2;
                r->fallTimer = 0;
                r->lakShow = 1;
                r->lakX = r->x;
                r->lakZ = r->z;
                for (i = 0; i < 14; i++) {
                    if (r->z <= ukLakituGap[i][0] && r->z >= ukLakituGap[i][1]) {
                        r->lakZ = ukLakituGap[i][2];
                    }
                }
                r->lakY = 2000.0f;
                r->jump = 0;
                r->velY = 0.0f;
                r->ground = 0;
            }
            break;
        case 2:
            r->lakY = 2000.0f - 3000.0f * UK_SIND((float)r->fallTimer);
            if (++r->fallTimer >= 90) {
                r->fall = 3;
                r->fallTimer = 0;
            }
            break;
        case 3:
            r->lakY = -1000.0f + 1550.0f * UK_SIND((float)r->fallTimer);
            if (++r->fallTimer >= 90) {
                r->fall = 4;
                r->fallTimer = 0;
                for (i = 0; i < 9; i++) {
                    if (ukBackProgress[i] == r->progress) {
                        r->tgtX = ukBackPos[i][0];
                        r->tgtY = ukBackPos[i][1];
                        r->tgtZ = ukBackPos[i][2];
                    }
                }
            }
            break;
        case 4:
            dx = r->tgtX - r->lakX;
            dz = r->tgtZ - r->lakZ;
            d = UK_SQRT(dx * dx + dz * dz);
            r->lakX += dx / 15.0f;
            r->lakZ += dz / 15.0f;
            if (d < 1.0f) {
                /* let go: the racer drops to the ground, Lakitu flies off to the side */
                r->fall = 5;
                r->fallTimer = 0;
                r->x = r->tgtX;
                r->y = r->lakY - 110.0f;
                r->z = r->lakZ + 100.0f;
                r->rotY = 180.0f;
                r->velY = 0.0f;
                r->ground = 0;
                r->jump = 0;
                r->tgtX = r->lakX - 900.0f;
                r->anim = UK_ANIM_JUMP;
                UkAiBack(r);
                break;
            }
            r->x = r->lakX;
            r->y = r->lakY - 110.0f;
            r->z = r->lakZ + 100.0f;
            r->rotY = 180.0f;
            r->anim = UK_ANIM_CARRY;
            r->pitch = 0.0f;
            return;
        default:
            dx = r->tgtX - r->lakX;
            r->lakX += dx / 15.0f;
            if (!r->fallTimer) {
                if (r->ground) {
                    r->fallTimer = 1;
                    r->ev |= UK_EV_BACK;
                }
                else {
                    lock = 1;
                }
            }
            if (dx > -100.0f && dx < 100.0f) {
                r->fall = 0;
                r->fallTimer = 0;
                r->lakShow = 0;
            }
            break;
    }
    if (r->fall == 2 || r->fall == 3) {
        /* on Lakitu's line: MP7 hangs the racer 100 in front of him */
        if (r->fall == 3) {
            r->x = r->lakX;
            r->y = r->lakY - 110.0f;
            r->z = r->lakZ + 100.0f;
            r->rotY = 180.0f;
            r->anim = UK_ANIM_CARRY;
        }
        r->pitch = 0.0f;
        return;
    }
    /* MP7: the steps and the rope */
    if (r->fall == 0 && r->rope <= 5) {
        if (r->rope == -1) {
            if (r->y >= 0.0f && r->z < 1900.0f && r->progress == 0x30) {
                r->rope = 0;
                r->ropeAt = 0;
            }
        }
        else if (r->rope < 4) {
            /* up the steps by itself: a jump whenever the feet are down, steering for the middle of the next step */
            pad.sx = pad.sy = 0.0f;
            pad.aDown = 0;
            pad.a = 1;
            if (!r->ropeAt) {
                dx = ukStair[r->rope][0] - r->x;
                dz = ukStair[r->rope][2] - r->z;
                d = UK_SQRT(dx * dx + dz * dz);
                if (d > 6.0f) {
                    pad.sx = dx / d * 35.0f;
                    pad.sy = -dz / d * 35.0f;
                }
                else {
                    r->ropeAt = 1;
                }
            }
            if (r->ground) {
                pad.aDown = 1;
                if (r->y < 500.0f) {
                    r->rope = 4;
                }
                if (r->y < 399.0f) {
                    r->rope = 3;
                }
                if (r->y < 299.0f) {
                    r->rope = 2;
                }
                if (r->y < 199.0f) {
                    r->rope = 1;
                }
                if (r->y < 99.0f) {
                    r->rope = 0;
                }
                r->ropeAt = 0;
                if (r->rope == 4) {
                    pad.aDown = 0;
                    pad.a = 0;
                }
            }
        }
        if (r->rope == 4) {
            if (UkChase(r, ukStair[4][0], ukStair[4][2], 8.0f, 6.0f)) {
                r->x = ukStair[4][0];
                r->y = ukStair[4][1];
                r->z = ukStair[4][2];
                r->rope = 5;
                r->ropeTimer = -15;
                r->rotY = 180.0f;
            }
            return;
        }
        if (r->rope == 5) {
            s32 f;
            float drop;

            r->ropeTimer++;
            if (r->ropeTimer == 5) {
                r->ev |= UK_EV_ROPE;
            }
            f = r->ropeTimer - 5;
            if (f < 0) {
                f = 0;
            }
            if (f > UK_HOOK_NUM - 1) {
                f = UK_HOOK_NUM - 1;
            }
            /* the racer holds on with the hands: the feet hang below the hook while it is in the air */
            drop = 120.0f;
            if (f < 40 && ukHook[f][0] - 400.0f < drop) {
                drop = ukHook[f][0] - 400.0f; /* still on the platform, pulled up by the arms */
            }
            if (f > 300) {
                drop = 120.0f * (float)(UK_HOOK_NUM - 1 - f) / 9.0f;
            }
            if (f > 0) {
                r->anim = UK_ANIM_HANG;
            }
            r->x = 0.0f;
            r->y = ukHook[f][0] - drop;
            r->z = ukHook[f][1];
            r->pitch = ukHook[f][2];
            r->hang = drop;
            r->rotY = 180.0f;
            r->ground = 0;
            r->jump = 0;
            if (r->ropeTimer >= 314) {
                r->rope = 6;
                r->pitch = 0.0f;
                r->hang = 0.0f;
                r->velY = 0.0f;
                r->ev |= UK_EV_ROPE_END;
            }
            return;
        }
    }
    if (lock || r->goal) {
        pad.sx = pad.sy = 0.0f;
        pad.a = pad.aDown = 0;
    }
    UkControl(r, &pad);
}

#endif

#define UKF(n) DATA_MAKE_NUM(DATADIR_M445, (n))

#define UK_BOWSER_SCALE 0.65f /* the volleyball Bowser, brought down to a racer the gates and pads fit (a guess) */
#define UK_TIME_LIMIT 18000   /* MP7: five minutes */
#define UK_TIME_SHOW 16200    /* MP7: the last 30 seconds are counted down on screen */

enum { UK_MOT_IDLE, UK_MOT_WALK, UK_MOT_RUN, UK_MOT_JUMP, UK_MOT_WIN, UK_MOT_LOSE, UK_MOT_HANG, UK_MOT_MAX };
/* Bowser on the rope (Kyle: "he needs an animation for hanging from the zip line"): the volleyball
 * Bowser's overhead set (m433 slot 11, file 0xA9) lifts both hands over his head in its first 0.4
 * seconds, the move Fish n' Drips used for grabbing its handles. He is held on the frame where the
 * hands are up, and hung lower than a hero so the hands, not the head, are at the hook. */
#define UK_HANG_FRAME 24.0f  /* hands up (0.4 seconds in); a guess */
#define UK_HANG_BOWSER 185.0f /* his feet below the hook, at UK_BOWSER_SCALE (a hero's are 120); a guess */
#define UK_HANG_LOWER 30      /* frames to let him down from 120 to that */

/* hero motions: the game's own idle, walk, run, jump, win and lose */
static s32 ukHeroMotFile[UK_MOT_HANG] = {
    DATA_MAKE_NUM(DATADIR_MARIOMOT, 0), DATA_MAKE_NUM(DATADIR_MARIOMOT, 2), DATA_MAKE_NUM(DATADIR_MARIOMOT, 3),
    DATA_MAKE_NUM(DATADIR_MARIOMOT, 5), DATA_MAKE_NUM(DATADIR_MARIOMOT, 23), DATA_MAKE_NUM(DATADIR_MARIOMOT, 24),
};
/* Bowser: the Beach Volley Folly model (m433 file 97) and its idle, walk, run, jump, win and sad motions,
 * and the overhead set he hangs from the rope with */
static s32 ukBowserMotFile[UK_MOT_MAX] = {
    DATA_MAKE_NUM(DATADIR_M433, 0x67), DATA_MAKE_NUM(DATADIR_M433, 0x6D), DATA_MAKE_NUM(DATADIR_M433, 0x73),
    DATA_MAKE_NUM(DATADIR_M433, 0x79), DATA_MAKE_NUM(DATADIR_M433, 0xBB), DATA_MAKE_NUM(DATADIR_M433, 0xC1),
    DATA_MAKE_NUM(DATADIR_M433, 0xA9),
};

typedef struct UkView {
    Vec tgt;     /* what the camera looks at; the eye is 4000 above and 5000 behind it */
    float lastY;
    s32 mode;    /* 0 follows the racer, 1 holds still, 2 glides to "to" */
    s32 timer;
    Vec from;
    Vec to;
} UkView;

static HUPROCESS *ukObjman;
static UkRacer ukRacer[2];
static UkView ukView[2];
static s16 ukMdl[2];
static s16 ukMot[2][UK_MOT_MAX];
static s32 ukMotNow[2];
static s32 ukHangLow; /* Bowser on the rope: frames (0 to UK_HANG_LOWER) into being let down to his hands */
static s16 ukLakitu[2];
static s16 ukGate[2][5];
static s16 ukRope[2];
static s16 ukMonkey[3];
static s32 ukCom[2];
static s32 ukPad[2];
static float ukStickMax[2]; /* how far a racer's stick counts (72 is a full stick) */
static s16 ukShade[2];      /* the round shadow on the ground under each racer */
static float ukShadeSize[2] = { 0.75f, 1.0f };
static s32 ukHeroChar;
static s32 ukBgm = -1;
/* v17z104: Mario Party 7's own Camp Ukiki music, streamed (its stream 60, appended to
   sound/mpgcstr.pdt by make_pdt.py); Bowser Bop's music when the stream file lacks it */
#define UK_STREAM_BGM 25
static s32 ukBgmStream = 0;

/* ---- models ----------------------------------------------------------------- */

static s16 UkikiScenery(s32 file)
{
    s16 mdl = Hu3DModelCreateFile(UKF(file));

    Hu3DModelCameraSet(mdl, 3);
    return mdl;
}

static void UkikiCourseCreate(void)
{
    s16 stump[3];
    s16 shade = -1;
    s16 mdl;
    s32 i, p, kind;

    for (i = 0; i <= 13; i++) {
        if (i != 11) {
            UkikiScenery(i);
        }
    }
    /* everything that moves for one racer only exists twice, each copy on its racer's half of the screen */
    for (p = 0; p < 2; p++) {
        ukRope[p] = (p == 0) ? Hu3DModelCreateFile(UKF(11)) : Hu3DModelLink(ukRope[0]);
        Hu3DModelCameraSet(ukRope[p], 1 << p);
        for (i = 0; i < 5; i++) {
            ukGate[p][i] = (p == 0 && i == 0) ? Hu3DModelCreateFile(UKF(15)) : Hu3DModelLink(ukGate[0][0]);
            Hu3DModelCameraSet(ukGate[p][i], 1 << p);
            Hu3DModelPosSet(ukGate[p][i], 0.0f, 0.0f, ukGateZ[i]);
        }
    }
    for (p = 0; p < 2; p++) {
        Hu3DModelAttrSet(ukRope[p], HU3D_MOTATTR_PAUSE);
        for (i = 0; i < 5; i++) {
            Hu3DModelAttrSet(ukGate[p][i], HU3D_MOTATTR_PAUSE);
        }
    }
    /* MP7: each stump is one of three looks, turned at random, 0.7 high */
    stump[0] = stump[1] = stump[2] = -1;
    for (i = 0; i < UK_STUMP_NUM; i++) {
        kind = frandmod(3);
        if (stump[kind] == -1) {
            mdl = stump[kind] = Hu3DModelCreateFile(UKF(24 + kind));
        }
        else {
            mdl = Hu3DModelLink(stump[kind]);
        }
        Hu3DModelCameraSet(mdl, 3);
        Hu3DModelPosSet(mdl, ukStumpPos[i][0], 0.0f, ukStumpPos[i][1]);
        Hu3DModelRotSet(mdl, 0.0f, (float)frandmod(360), 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 0.7f, 1.0f);
        if (shade == -1) {
            mdl = shade = Hu3DModelCreateFile(UKF(23));
        }
        else {
            mdl = Hu3DModelLink(shade);
        }
        Hu3DModelCameraSet(mdl, 3);
        Hu3DModelPosSet(mdl, ukStumpPos[i][0], 0.3f, ukStumpPos[i][1]);
        Hu3DModelScaleSet(mdl, 0.93f, 1.0f, 0.93f);
        Hu3DModelLayerSet(mdl, 1);
    }
    /* the racers' shadows: the stumps' round shadow again, each on its racer's half of the screen */
    for (p = 0; p < 2; p++) {
        if (shade == -1) {
            mdl = shade = Hu3DModelCreateFile(UKF(23));
        }
        else {
            mdl = Hu3DModelLink(shade);
        }
        ukShade[p] = mdl;
        Hu3DModelCameraSet(mdl, 1 << p);
        Hu3DModelLayerSet(mdl, 1);
        Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
    }
    /* the three Ukikis at the goal */
    for (i = 0; i < 3; i++) {
        static const float pos[3][3] = { { -250.0f, 0.0f, -9500.0f }, { 250.0f, 0.0f, -9500.0f }, { 115.0f, 350.0f, -9665.0f } };
        s16 mot;

        ukMonkey[i] = Hu3DModelCreateFile(UKF(27));
        Hu3DModelCameraSet(ukMonkey[i], 3);
        Hu3DModelPosSet(ukMonkey[i], pos[i][0], pos[i][1], pos[i][2]);
        mot = Hu3DJointMotionFile(ukMonkey[i], UKF(28 + i));
        Hu3DMotionSet(ukMonkey[i], mot);
        Hu3DModelAttrSet(ukMonkey[i], HU3D_MOTATTR_LOOP);
    }
    /* Lakitu, who fishes out whoever falls */
    ukLakitu[0] = Hu3DModelCreateFile(UKF(21));
    Hu3DMotionSet(ukLakitu[0], Hu3DJointMotionFile(ukLakitu[0], UKF(22)));
    Hu3DModelAttrSet(ukLakitu[0], HU3D_MOTATTR_LOOP);
    ukLakitu[1] = Hu3DModelLink(ukLakitu[0]);
    Hu3DModelAttrSet(ukLakitu[1], HU3D_MOTATTR_LOOP);
    for (p = 0; p < 2; p++) {
        Hu3DModelCameraSet(ukLakitu[p], 1 << p);
        Hu3DModelLayerSet(ukLakitu[p], 2);
        Hu3DModelAttrSet(ukLakitu[p], HU3D_ATTR_DISPOFF);
    }
}

static void UkikiRacersCreate(void)
{
    void *data;
    s32 i;

    /* the hero */
    ukMdl[0] = CharModelCreate(ukHeroChar, CHAR_MODEL1);
    CharModelStepFxSet(ukHeroChar, 0);
    for (i = 0; i < UK_MOT_HANG; i++) {
        ukMot[0][i] = CharMotionCreate(ukHeroChar, ukHeroMotFile[i]);
    }
    ukMot[0][UK_MOT_HANG] = ukMot[0][UK_MOT_JUMP]; /* the hero keeps the jump pose on the rope */
    CharMotionDataClose(ukHeroChar);
    CharMotionSet(ukHeroChar, ukMot[0][UK_MOT_IDLE]);
    Hu3DModelAttrSet(ukMdl[0], HU3D_MOTATTR_LOOP);
    /* Bowser: his files are read one by one off the disc, so the volleyball game's archive never has to be in memory */
    ukMdl[1] = -1;
    for (i = 0; i < UK_MOT_MAX; i++) {
        ukMot[1][i] = -1;
    }
    data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_M433, 97), HU_MEMNUM_OVL, HEAP_MODEL);
    if (data != NULL) {
        ukMdl[1] = Hu3DModelCreate(data);
    }
    if (ukMdl[1] != -1) {
        for (i = 0; i < UK_MOT_MAX; i++) {
            data = HuDataReadNumHeapShortForce(ukBowserMotFile[i], HU_MEMNUM_OVL, HEAP_MODEL);
            if (data != NULL) {
                ukMot[1][i] = Hu3DJointMotion(ukMdl[1], data);
            }
        }
        if (ukMot[1][UK_MOT_IDLE] != -1) {
            Hu3DMotionSet(ukMdl[1], ukMot[1][UK_MOT_IDLE]);
            Hu3DModelAttrSet(ukMdl[1], HU3D_MOTATTR_LOOP);
        }
        Hu3DModelScaleSet(ukMdl[1], UK_BOWSER_SCALE, UK_BOWSER_SCALE, UK_BOWSER_SCALE);
    }
    for (i = 0; i < 2; i++) {
        ukMotNow[i] = UK_MOT_IDLE;
        if (ukMdl[i] != -1) {
            Hu3DModelCameraSet(ukMdl[i], 1 << i);
            Hu3DModelLayerSet(ukMdl[i], 1);
        }
    }
}

static void UkikiMotion(s32 p, s32 mot)
{
    u32 attr = (mot == UK_MOT_IDLE || mot == UK_MOT_WALK || mot == UK_MOT_RUN) ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE;

    if (ukMotNow[p] == mot || ukMdl[p] == -1 || ukMot[p][mot] == -1) {
        return;
    }
    ukMotNow[p] = mot;
    if (p == 0) {
        CharMotionShiftSet(ukHeroChar, ukMot[0][mot], 0.0f, 8.0f, attr);
    }
    else if (mot == UK_MOT_HANG) {
        /* held on one frame: speed 0, not the pause flag (a paused model's skin is not worked out again) */
        Hu3DMotionShiftSet(ukMdl[1], ukMot[1][mot], UK_HANG_FRAME, 8.0f, attr);
        Hu3DMotionShiftSpeedSet(ukMdl[1], 0.0f);
    }
    else {
        Hu3DMotionShiftSet(ukMdl[1], ukMot[1][mot], 0.0f, 8.0f, attr);
    }
}

/* The shadow lies on the highest floor under the racer's feet and follows its slope. Over a pit there is none. */
static void UkikiShadeShow(s32 p)
{
    UkRacer *r = &ukRacer[p];
    float gx = 0.0f;
    float gz = 0.0f;
    float h, up, size;

    if (ukShade[p] == -1) {
        return;
    }
    h = UkFloor(r->x, r->z, r->y + UK_STEP, 0, &gx, &gz);
    up = r->y - h;
    if (h <= UK_NOFLOOR || up > 1500.0f) {
        Hu3DModelAttrSet(ukShade[p], HU3D_ATTR_DISPOFF);
        return;
    }
    if (up < 0.0f) {
        up = 0.0f;
    }
    if (up > 600.0f) {
        up = 600.0f;
    }
    /* a little smaller the higher the racer is above it */
    size = ukShadeSize[p] * (1.0f - up / 1500.0f);
    Hu3DModelAttrReset(ukShade[p], HU3D_ATTR_DISPOFF);
    Hu3DModelPosSet(ukShade[p], r->x, h + 1.0f, r->z);
    Hu3DModelRotSet(ukShade[p], -UK_ATAN2D(gz, 1.0f), 0.0f, UK_ATAN2D(gx, 1.0f));
    Hu3DModelScaleSet(ukShade[p], size, 1.0f, size);
}

/* Put a racer's model, and his Lakitu, where the race has them. */
static void UkikiRacerShow(s32 p)
{
    UkRacer *r = &ukRacer[p];
    float y = r->y;
    float z = r->z;
    float rx = 0.0f;
    float len;
    s32 mot;

    if (r->rope == 5 && r->hang > 0.0f) {
        /* hanging from the hook by the hands: the body swings about them */
        len = r->hang;
        if (p == 1 && ukMot[1][UK_MOT_HANG] != -1) {
            /* Bowser's raised hands are higher above his feet than a hero's. His feet stay on
             * the platform while the hook pulls him up (hang under 120, as for a hero); once he
             * is off it he is let down, over half a second, until his hands are at the hook. At
             * the far end the race shortens the hang to nothing and his extra length goes with it. */
            if (r->hang >= 120.0f && ukHangLow < UK_HANG_LOWER) {
                ukHangLow++;
            }
            len += (r->hang / 120.0f) * (UK_HANG_BOWSER - 120.0f) * ukHangLow / UK_HANG_LOWER;
        }
        y = (r->y + r->hang) - len * (float)cosd(r->pitch);
        z = r->z - len * (float)sind(r->pitch);
        rx = -r->pitch;
    }
    else if (p == 1) {
        ukHangLow = 0;
    }
    if (ukMdl[p] != -1) {
        Hu3DModelPosSet(ukMdl[p], r->x, y, z);
        Hu3DModelRotSet(ukMdl[p], rx, r->rotY, 0.0f);
    }
    switch (r->anim) {
        case UK_ANIM_WALK:
            mot = UK_MOT_WALK;
            break;
        case UK_ANIM_RUN:
            mot = UK_MOT_RUN;
            break;
        case UK_ANIM_HANG:
            /* Bowser hangs by his hands; the hero keeps the jump pose, as before */
            mot = (p == 1 && ukMot[1][UK_MOT_HANG] != -1) ? UK_MOT_HANG : UK_MOT_JUMP;
            break;
        case UK_ANIM_JUMP:
        case UK_ANIM_CARRY:
            mot = UK_MOT_JUMP;
            break;
        default:
            mot = UK_MOT_IDLE;
            break;
    }
    UkikiMotion(p, mot);
    UkikiShadeShow(p);
    if (r->lakShow) {
        Hu3DModelAttrReset(ukLakitu[p], HU3D_ATTR_DISPOFF);
        Hu3DModelPosSet(ukLakitu[p], r->lakX, r->lakY, r->lakZ);
    }
    else {
        Hu3DModelAttrSet(ukLakitu[p], HU3D_ATTR_DISPOFF);
    }
}

/* ---- cameras ---------------------------------------------------------------- */

static void UkikiCamLook(s32 bit, float tx, float ty, float tz, float ex, float ey, float ez)
{
    Vec eye, up, tgt;

    eye.x = ex;
    eye.y = ey;
    eye.z = ez;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    tgt.x = tx;
    tgt.y = ty;
    tgt.z = tz;
    Hu3DCameraPosSetV(bit, &eye, &up, &tgt);
}

/* MP7: the screen goes from one picture (t 0) to two halves (t 60) */
static void UkikiSplit(float t)
{
    float w = 640.0f - (16.0f / 3.0f) * t;

    Hu3DCameraPerspectiveSet(1, 10.0f, 20.0f, 30000.0f, 1.2f * w / 640.0f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, w, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, (s32)w - (t > 0.0f ? 2 : 0), 480);
    if (t >= 6.0f) {
        Hu3DCameraPerspectiveSet(2, 10.0f, 20.0f, 30000.0f, 1.2f * (640.0f - w) / 640.0f);
        Hu3DCameraViewportSet(2, w, 0.0f, 640.0f - w, 480.0f, 0.0f, 1.0f);
        Hu3DCameraScissorSet(2, (s32)w + 2, 0, (s32)(640.0f - w) - 2, 480);
    }
}

/* MP7: the camera trails its racer; it waits while he falls and goes ahead to where Lakitu will set him down */
static void UkikiViewUpdate(s32 p)
{
    UkRacer *r = &ukRacer[p];
    UkView *v = &ukView[p];
    float y, k;

    if (r->fall >= 1 && r->fall <= 3) {
        v->mode = 1;
    }
    else if (r->fall == 4) {
        if (v->mode != 2 && v->mode != 3) {
            v->mode = 2;
            v->timer = 0;
            v->from = v->tgt;
            v->to.x = r->tgtX;
            v->to.y = 200.0f;
            v->to.z = r->tgtZ + 100.0f;
        }
    }
    else if (r->fall == 5 && !r->fallTimer) {
        if (v->mode == 0) {
            v->mode = 1;
        }
    }
    else if (v->mode != 0) {
        v->mode = 0;
        v->lastY = v->tgt.y;
    }
    y = r->y + 200.0f;
    if (y < 200.0f) {
        y = 200.0f;
    }
    switch (v->mode) {
        case 0:
            v->tgt.x += (r->x - v->tgt.x) / 12.0f;
            v->tgt.z += (r->z - v->tgt.z) / 12.0f;
            v->tgt.y += (y - v->lastY) * 0.25f;
            v->lastY = y;
            break;
        case 2:
            v->timer++;
            k = (float)v->timer / 60.0f;
            v->tgt.x = v->from.x + (v->to.x - v->from.x) * k;
            v->tgt.y = v->from.y + (v->to.y - v->from.y) * k;
            v->tgt.z = v->from.z + (v->to.z - v->from.z) * k;
            if (v->timer >= 60) {
                v->mode = 3;
            }
            break;
        default:
            break;
    }
    if (v->mode != 0) {
        v->lastY = 200.0f;
    }
    UkikiCamLook(1 << p, v->tgt.x, v->tgt.y, v->tgt.z, v->tgt.x, v->tgt.y + 4000.0f, v->tgt.z + 5000.0f);
}

/* ---- the game ---------------------------------------------------------------- */

static void UkikiExit(void)
{
    static s32 leaving = 0;

    while (leaving) {
        HuPrcVSleep(); /* QA3: the quit watch and the race's own end can both get here; leaving twice goes back too far */
    }
    leaving = 1;
    MGSeqKillAll();
    /* this slot gets its own file back (Bowser Mode does the same when the battle returns) */
    HuDataDirAliasSet(DATADIR_M445, NULL);
    omOvlReturnEx(1, 1);
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* "Quit" from the pause menu */
static void UkikiExitWatch(void)
{
    while (TRUE) {
        if (omSysExitReq == 1) {
            WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
            HuAudFadeOut(1000);
            HuPrcSleep(60);
            UkikiExit();
        }
        HuPrcVSleep();
    }
}

static void UkikiPadRead(s32 p, UkPad *pad)
{
    float x, y, ax, ay, k;

    if (p == 1 && BowserModeDuelSeat() != BOWSER_SEAT_NONE && (BowserModeDuelSeat() == BOWSER_SEAT_COM) != ukCom[1]) {
        /* QA4: Bowser's controller dropped or came back: the computer finds its way on from where he is */
        ukCom[1] = !ukCom[1];
        UkAiBack(&ukRacer[1]);
        OSReport("ukiki: %s\n", ukCom[1] ? "the computer has Bowser" : "the player has Bowser");
    }
    if (ukCom[p]) {
        UkAiPad(&ukRacer[p], pad);
        return;
    }
    x = (float)HuPadStkX[ukPad[p]];
    y = (float)HuPadStkY[ukPad[p]];
    /* The eight-sided limit the game puts on a GameCube stick (72 straight, 40 and 40 on a diagonal).
       The app's controller does not pass through it on the way here, so its diagonals ran faster. */
    ax = x < 0.0f ? -x : x;
    ay = y < 0.0f ? -y : y;
    k = ax > ay ? ax + 0.8f * ay : ay + 0.8f * ax;
    if (k > 72.0f) {
        x *= 72.0f / k;
        y *= 72.0f / k;
    }
    k = UK_SQRT(x * x + y * y);
    if (k > ukStickMax[p]) {
        x *= ukStickMax[p] / k;
        y *= ukStickMax[p] / k;
    }
    pad->sx = x;
    pad->sy = y;
    pad->a = (HuPadBtn[ukPad[p]] & PAD_BUTTON_A) ? 1 : 0;
    pad->aDown = (HuPadBtnDown[ukPad[p]] & PAD_BUTTON_A) ? 1 : 0;
}

/* One frame of the race for both. control 0: nobody steers (the end of the race). */
static void UkikiRaceFrame(s32 control)
{
    UkPad pad;
    s32 p;

    for (p = 0; p < 2; p++) {
        UkRacer *r = &ukRacer[p];

        pad.sx = pad.sy = 0.0f;
        pad.a = pad.aDown = 0;
        if (control) {
            UkikiPadRead(p, &pad);
        }
        UkRacerStep(r, &pad);
        if ((r->ev & UK_EV_GATE) && r->gate >= 1 && r->gate <= 4) {
            Hu3DModelAttrReset(ukGate[p][r->gate], HU3D_MOTATTR_PAUSE);
        }
        if (r->ev & UK_EV_ROPE) {
            Hu3DModelAttrReset(ukRope[p], HU3D_MOTATTR_PAUSE);
        }
        if ((r->ev & UK_EV_FALL) && p == 0 && !ukCom[0]) {
            omVibrate(0, 20, 7, 3); /* the hero's own controller only: Bowser's port is a borrowed one */
        }
        UkikiRacerShow(p);
        UkikiViewUpdate(p);
    }
}

static void UkikiMain(void)
{
    s16 seq, timerSeq = -1;
    s32 i, p, frame, winner, done;
    float k;

    /* MP7: the camera comes back up the course from the goal to the start */
    UkikiRacerShow(0);
    UkikiRacerShow(1);
    UkikiCamLook(1, 0.0f, 200.0f, -9250.0f, 0.0f, 4700.0f, -3750.0f);
    HuPrcSleep(60);
    for (i = 1; i <= 330; i++) {
        float tz, up, back;

        k = (float)i / 330.0f;
        k = k * k * (3.0f - 2.0f * k);
        tz = -9250.0f + (8450.0f + 9250.0f) * k;
        up = 4500.0f - 500.0f * k;
        back = 5500.0f - 500.0f * k;
        UkikiCamLook(1, 0.0f, 200.0f, tz, 0.0f, 200.0f + up, tz + back);
        HuPrcVSleep();
    }
    /* the screen splits */
    for (p = 0; p < 2; p++) {
        ukView[p].tgt.x = 0.0f;
        ukView[p].tgt.y = 200.0f;
        ukView[p].tgt.z = 8450.0f;
        ukView[p].lastY = 200.0f;
        ukView[p].mode = 0;
        ukView[p].timer = 0;
    }
    for (i = 1; i <= 60; i++) {
        if (i == 6) {
            Hu3DCameraCreate(2);
        }
        UkikiSplit((float)i);
        UkikiCamLook(1, 0.0f, 200.0f, 8450.0f, 0.0f, 4200.0f, 13450.0f);
        if (i >= 6) {
            UkikiCamLook(2, 0.0f, 200.0f, 8450.0f, 0.0f, 4200.0f, 13450.0f);
        }
        HuPrcVSleep();
    }
    /* both walk in to the line, and the first gate shuts behind them */
    done = 0;
    for (i = 0; i < 600 && done != 3; i++) {
        for (p = 0; p < 2; p++) {
            ukRacer[p].ev = 0;
            if (UkChase(&ukRacer[p], 0.0f, 8450.0f, 8.0f, 3.0f)) {
                done |= 1 << p;
            }
            UkikiRacerShow(p);
        }
        HuPrcVSleep();
    }
    for (p = 0; p < 2; p++) {
        ukRacer[p].x = 0.0f;
        ukRacer[p].z = 8450.0f;
        ukRacer[p].rotY = 180.0f;
        ukRacer[p].anim = UK_ANIM_IDLE;
        UkikiRacerShow(p);
        Hu3DModelAttrReset(ukGate[p][0], HU3D_MOTATTR_PAUSE);
    }
    ukBgm = -1;
    ukBgmStream = 0;
    if (!musicOffF && !omSysExitReq) {
        ukBgm = msmStreamPlay(UK_STREAM_BGM, NULL);
    }
    if (ukBgm >= 0) {
        ukBgmStream = 1;
    }
    else {
        ukBgm = HuAudSeqPlay(0x3E);
    }
    seq = MGSeqStartCreate();
    while (MGSeqStatGet(seq) != 0) {
        HuPrcVSleep();
    }
    /* the race */
    winner = -1;
    for (frame = 0; frame < UK_TIME_LIMIT; frame++) {
        UkikiRaceFrame(1);
        if (ukRacer[0].goal && ukRacer[1].goal) {
            winner = frandmod(2); /* MP7: a dead heat is settled by chance */
        }
        else if (ukRacer[0].goal) {
            winner = 0;
        }
        else if (ukRacer[1].goal) {
            winner = 1;
        }
        if (winner != -1) {
            break;
        }
        if (frame == UK_TIME_SHOW) {
            timerSeq = MGSeqTimerCreate(30);
        }
        else if (timerSeq != -1 && (frame - UK_TIME_SHOW) % 60 == 0) {
            MGSeqParamSet(timerSeq, 1, 30 - (frame - UK_TIME_SHOW) / 60);
        }
        HuPrcVSleep();
    }
    if (ukBgmStream) {
        HuAudSStreamFadeOut(ukBgm, 100);
    }
    else {
        HuAudSeqFadeOut(ukBgm, 100);
    }
    if (timerSeq != -1) {
        MGSeqParamSet(timerSeq, 2, -1);
    }
    seq = MGSeqFinishCreate();
    while (MGSeqStatGet(seq) != 0) {
        UkikiRaceFrame(0);
        HuPrcVSleep();
    }
    if (winner == -1) {
        /* out of time: nobody wins, which leaves the hero caught */
        UkikiMotion(0, UK_MOT_LOSE);
        UkikiMotion(1, UK_MOT_LOSE);
        HuAudSStreamPlay(4);
        seq = MGSeqDrawCreate();
        HuPrcSleep(210);
    }
    else {
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
        for (i = 0; i < 62; i++) {
            UkikiRaceFrame(0);
            HuPrcVSleep();
        }
        /* MP7: the winner alone, on the goal's platform between the Ukikis */
        Hu3DCameraKill(1 << (winner ^ 1));
        Hu3DCameraPerspectiveSet(1 << winner, 20.0f, 20.0f, 30000.0f, 1.2f);
        Hu3DCameraViewportSet(1 << winner, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
        Hu3DCameraScissorSet(1 << winner, 0, 0, 640, 480);
        UkikiCamLook(1 << winner, 0.0f, 159.18f, -9529.265f, 0.0f, 632.423f, -7227.925f);
        Hu3DModelAttrSet(ukLakitu[winner], HU3D_ATTR_DISPOFF);
        if (ukMdl[winner] != -1) {
            Hu3DModelPosSet(ukMdl[winner], 0.0f, 40.0f, -9450.0f);
            Hu3DModelRotSet(ukMdl[winner], 0.0f, 0.0f, 0.0f);
        }
        ukMotNow[winner] = -1;
        UkikiMotion(winner, UK_MOT_IDLE);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 60);
        HuPrcSleep(62);
        UkikiMotion(winner, UK_MOT_WIN);
        GWPlayerCoinWinSet(winner, 10);
        if (winner == 0) {
            HuAudSStreamPlay(1);
            seq = MGSeqWinCreate(ukHeroChar, -1, -1, -1);
        }
        else {
            HuAudSStreamPlay(3);
            seq = MGSeqWinCreate(8, -1, -1, -1); /* "BOWSER WON!" */
        }
        HuPrcSleep(210);
    }
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    HuPrcSleep(60);
    HuAudFadeOut(1);
    UkikiExit();
}

void UkikiObjectSetup(void)
{
    static Vec lightPos = { 0.0f, 3000.0f, 0.1f };
    static Vec lightDir = { 0.0f, -1.0f, -0.7f };
    static GXColor lightCol = { 0xFF, 0xFF, 0xFF, 0xFF };
    s16 light;
    s32 p;
    s32 diff[2];

    ukObjman = omInitObjMan(50, 0x2000);
    omGameSysInit(ukObjman);
    Hu3DCameraCreate(1);
    UkikiSplit(0.0f);
    Hu3DLighInit();
    light = Hu3DGLightCreateV(&lightPos, &lightDir, &lightCol);
    Hu3DGLightStaticSet(light, 1);
    Hu3DGLightInfinitytSet(light);
    Hu3DBGColorSet(0, 0, 0);
    ukSeed = frand();
    ukHeroChar = GWPlayerCfg[0].character;
    if (ukHeroChar < 0 || ukHeroChar >= CHARNO_MAX) {
        ukHeroChar = 0;
    }
    for (p = 0; p < 2; p++) {
        ukCom[p] = GWPlayerCfg[p].iscom ? 1 : 0;
        ukPad[p] = GWPlayerCfg[p].pad_idx & 3;
        ukStickMax[p] = 72.0f;
        diff[p] = GWPlayerCfg[p].diff;
    }
    /* Bowser never runs faster than the hero he races. MP7's computer players run slower than a full
       stick (see UkAiSpeed): against one of them a computer Bowser plays at the hero's own level, and a
       Bowser on a controller is held to the hero's running speed. */
    if (ukCom[0]) {
        diff[1] = diff[0];
        ukStickMax[1] = UkAiSpeed(diff[0]) * UK_STICK_DIV; /* QA4: both, his controller may drop or come back */
    }
    for (p = 0; p < 2; p++) {
        UkRacerInit(&ukRacer[p], diff[p]);
    }
    UkikiCourseCreate();
    UkikiRacersCreate();
    HuPrcChildCreate(UkikiMain, 0x1000, 0x3000, 0, HuPrcCurrentGet());
    HuPrcChildCreate(UkikiExitWatch, 0x1001, 0x1000, 0, HuPrcCurrentGet());
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 60);
}
/* ==== CAMP UKIKI: END ==== */
