#include "version.h"
#include "game/disp.h"
#define HUSPR_USE_OLD_DEFS
#include "dolphin/gx/GXEnum.h"
#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXVert.h"
#include "ext_math.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/minigame_seq.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/sprite.h"
#include "game/wipe.h"
#include "math.h"
#include "string.h"

#include "REL/m425Dll.h"
#include "game/bowser_mode.h"

SHARED_SYM extern u8 texMtxTbl[]; // TODO maybe put in hsfdraw.h?

typedef struct M425DllWork {
    u8 unk_00;
    u8 unk_01;
    u8 unk_02;
    u8 unk_03;
    u8 unk_04;
    u8 unk_05;
    u8 unk_06;
    char unk07[2];
    u8 unk_09;
    u8 unk_0A;
    u8 unk_0B;
    u8 unk_0C;
    char unk0D;
    s16 unk_0E;
    float unk_10;
    float unk_14;
    Vec unk_18;
    Vec unk_24;
    Vec unk_30;
    float unk_3C[8];
    s32 unk_5C;
    float unk_60;
    s32 unk_64;
    s32 unk_68;
} M425DllWork; /* size = 0x6C */

typedef struct M425DllWork2 {
    char unk00[4];
    Vec unk_04;
    Vec unk_10;
    Vec unk_1C;
    Vec unk_28;
    float unk_34;
    float unk_38;
    float unk_3C;
    float unk_40;
    float unk_44;
    float unk_48;
    char unk4C[0x18];
    float unk_64;
    float unk_68;
    float unk_6C;
    char unk70[4];
    s16 unk_74;
    s16 unk_76;
} M425DllWork2; /* size = 0x78 */

typedef struct M425DllUnkStruct {
    s16 unk_00;
    s16 unk_02;
    s16 unk_04;
    char unk06[0x42];
} M425DllUnkStruct; /* size = 0x48 */

typedef struct M425DllUnkStruct2 {
    ANIMDATA *unk_00;
    s16 unk_04;
    Vec unk_08;
    Mtx unk_14;
    Vec2f *unk_44;
    s16 unk_48;
} M425DllUnkStruct2; /* size = 0x4C */

typedef struct M425DllUnkStruct3 {
    char unk00[0xC];
    s16 unk_0C;
    void *unk_10;
    Vec *unk_14;
    GXColor *unk_18;
    Vec *unk_1C;
    GXColor unk_20;
    GXColor unk_24;
    s16 unk_28;
    s16 unk_2A;
    M425DllUnkStruct2 *unk_2C;
} M425DllUnkStruct3; /* size = 0x30 */

typedef struct M425DllUnkBss10Struct {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ char pad_01[1];
    /* 0x02 */ u8 unk_02;
    /* 0x03 */ u8 unk_03;
    /* 0x04 */ float unk_04;
    /* 0x08 */ Vec unk_08;
    /* 0x14 */ float unk_14;
    /* 0x18 */ float unk_18;
    /* 0x1C */ float unk_1C;
    /* 0x20 */ float unk_20;
    /* 0x24 */ float unk_24;
    /* 0x28 */ float unk_28;
    /* 0x2C */ float unk_2C;
    /* 0x30 */ float unk_30;
    /* 0x34 */ float unk_34;
    /* 0x38 */ float unk_38;
    /* 0x3C */ float unk_3C;
    /* 0x40 */ float unk_40;
    union {
        /* 0x44 */ s16 unk_44[0x20];
        struct {
            float unk_44f;
            float unk_48;
            char unk4C[4];
            float unk_50;
            char unk54[0x30];
        };
    };
} M425DllUnkBss10Struct; /* size = 0x84 */

void fn_1_1B40(omObjData *object);
void fn_1_2784(omObjData *object);
void fn_1_2870(omObjData *object);
void fn_1_2A94(s16 arg0, Vec *arg1, Vec *arg2, float arg8);
void fn_1_2B2C(omObjData *object);
void fn_1_2E78(omObjData *object);
void fn_1_33E0(omObjData *object);
void fn_1_3764(omObjData *object);
s16 fn_1_3ED0(s32 arg0, s16 arg1, HU3DPARTICLEHOOK arg2);
void fn_1_3F80(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix);
void fn_1_460(omObjData *object);
void fn_1_480(omObjData *object);
void fn_1_4A88(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix);
void fn_1_5044(s16 arg0);
void fn_1_573C(Vec2f **arg0, s16 arg1, Vec2f *arg2);
void fn_1_57D4(HU3DMODEL *model, Mtx matrix);
void fn_1_5C20(HU3DMODEL *model, Mtx matrix);
s32 fn_1_64D4(void);
void fn_1_8E4(omObjData *object);
void fn_1_F48(omObjData *object);
void fn_1_FA8(omObjData *object);

s16 lbl_1_data_0 = -1;
Vec lbl_1_data_4 = { -200.0f, 2500.0f, 1200.0f };
Vec lbl_1_data_10 = { 0.2f, -0.8f, -0.2f };
float lbl_1_data_1C[9] = { 0.0f, 2500.0f, 1500.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f };
GXColor lbl_1_data_40 = { 0xFF, 0xFF, 0xFF, 0xFF };

omObjData *lbl_1_bss_668;
omObjData *lbl_1_bss_664;
// M425DllWork2
omObjData *lbl_1_bss_660;
omObjData *lbl_1_bss_65C;
// M425DllWork
OMOBJ *lbl_1_bss_64C[5]; /* v17z32: [4] = Bowser */
u16 lbl_1_bss_648;
s16 lbl_1_bss_646;
s16 lbl_1_bss_644;
s16 lbl_1_bss_642;
s16 lbl_1_bss_640;
M425DllUnkBss10Struct lbl_1_bss_10[0xC];
float lbl_1_bss_C;
float lbl_1_bss_8;
float lbl_1_bss_4;
char lbl_1_bss_0[4];

/* ---- v17z32 Bowser Mode: The Great Deflate ----
 * The 4 heroes stand on the left inflatable (made bigger) and Bowser on the
 * right one. Bowser is player object 4: a hidden spare character runs the
 * jump and ground-pound moves, and Bowser's model follows it. His ground
 * pound counts as 2 characters pounding together. */
s32 m425Bowser;
static OMOBJ *m425BowserObj;
static s16 m425BowserMdl = -1;
static s16 m425BowserMot[7];
static s32 m425BowserMotCur;
static s32 m425BowserState; /* the hidden character's last move (unk_0E) */
static s32 m425Idle;
static s32 m425BowserCom;
static s32 m425FreeChr;
static u16 m425BBtn;
static u16 m425BBtnDown;
static const Vec m425HeroPos[4] = {
    { -465.0f, 800.0f, 70.0f },
    { -355.0f, 1000.0f, -10.0f },
    { -245.0f, 1200.0f, 70.0f },
    { -135.0f, 1400.0f, -10.0f },
};
/* v17z51 (Kyle): Bowser is the Beach Volley Folly Bowser now (m433 extra
 * character 0, model DATADIR_M433 97) so he has a real jump. The m433
 * motions only fit this model, never BKOOPA's skeleton. */
#define M425_BOWSER_SCALE 1.2f /* heroes are 1.0; guess, tune on the TV */
#define M425_BMOT_IDLE 0 /* m433 slot 0: idle, loops */
#define M425_BMOT_WALK 1 /* m433 slot 1: walk, loops */
#define M425_BMOT_RUN 2  /* m433 slot 2: run, loops */
#define M425_BMOT_JUMP 3 /* m433 slot 12: the spike jump (leap straight up) */
#define M425_BMOT_SLAM 4 /* m433 slot 8: the spike hit, both arms smash down */
#define M425_BMOT_WIN 5  /* m433 slot 15: match won */
#define M425_BMOT_LOSE 6 /* m433 slot 16: match lost */
#define M425_BMOT_FLOP 7 /* v17z92 (Kyle): the Bowser Suit's flatten, his ground pound now */
#define M425_BMOT_MAX 8
static const s32 m425BowserMotFile[M425_BMOT_MAX] = {
    DATA_MAKE_NUM(DATADIR_M433, 0x67), DATA_MAKE_NUM(DATADIR_M433, 0x6D), DATA_MAKE_NUM(DATADIR_M433, 0x73),
    DATA_MAKE_NUM(DATADIR_M433, 0xAF), DATA_MAKE_NUM(DATADIR_M433, 0x97), DATA_MAKE_NUM(DATADIR_M433, 0xBB),
    DATA_MAKE_NUM(DATADIR_M433, 0xC7), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1E),
};
/* where each motion starts (frames), as Beach Volley Folly plays them:
 * the spike jump skips its 22-frame wind-up (the hidden character has
 * already left the ground), the smash starts 12 frames in */
static const float m425BowserMotStart[M425_BMOT_MAX] = { 0.0f, 0.0f, 0.0f, 22.0f, 12.0f, 0.0f, 0.0f, 0.0f };
/* v17z92 (Kyle: "use the bowser suit flatten animation when doing a ground
 * pound"). The Suit's flatten (BKOOPASUIT 0x1E, measured on the Deck for
 * v17z74) is 215 frames: he rears up at 65-75, tips over at 85-105, lies
 * flat on his belly at 117, bounces and is back on his feet by 214. The
 * board plays it at double speed and lands him at the flat frame. Here the
 * pound has two parts of unknown length (the hidden character's wind-up in
 * the air, then the fall), so the frames are set by hand: rear up and tip
 * while he hangs, the rest of the tip while he falls, flat on the frame he
 * lands, and from there the motion runs on at the board's double speed
 * (bounce, push up). A new jump cuts the get-up short. */
#define M425_FLOP_START 62.0f /* the rear-up, where the board's version is at the top of its arc */
#define M425_FLOP_HANG 92.0f  /* as far as the tip goes before he starts to fall */
#define M425_FLOP_FALL 114.0f /* as far as it goes before he lands */
#define M425_FLOP_FLAT 115.0f /* on landing: two frames before the flat pose */
#define M425_FLOP_SPEED 2.0f  /* the game's own speed for this motion */
static s32 m425Flop; /* 0 no pound, 1 hanging and falling (frames set by hand), 2 landed (plays on) */
static float m425FlopTime;

static u16 *M425Down(M425DllWork *w)
{
    return (w->unk_00 == 4) ? &m425BBtnDown : &HuPadBtnDown[w->unk_04];
}

static u16 *M425Held(M425DllWork *w)
{
    return (w->unk_00 == 4) ? &m425BBtn : &HuPadBtn[w->unk_04];
}

static s32 M425FreeChar(void)
{
    s32 c, i, used;

    for (c = 0; c < 8; c++) {
        for (used = 0, i = 0; i < 4; i++) {
            if (GWPlayerCfg[i].character == c) {
                used = 1;
            }
        }
        if (!used) {
            return c;
        }
    }
    return 0;
}

static void M425BowserMotion(s32 n, s32 restart)
{
    s32 loop;

    if (m425BowserMdl == -1 || m425BowserMot[n] == -1) {
        return;
    }
    if (m425BowserMotCur == n && !restart) {
        return;
    }
    m425BowserMotCur = n;
    m425Flop = 0;
    loop = (n == M425_BMOT_IDLE || n == M425_BMOT_WALK || n == M425_BMOT_RUN);
    Hu3DMotionShiftSet(m425BowserMdl, m425BowserMot[n], m425BowserMotStart[n], (n == M425_BMOT_SLAM) ? 4.0f : 8.0f,
        loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
    if (n == M425_BMOT_WIN) {
        HuAudFXPlay(BOWSER_SE_LAUGH); /* Bowser's own voice (v17z57) */
    }
    else if (n == M425_BMOT_LOSE) {
        HuAudFXPlay(BOWSER_SE_UPSET);
    }
}

/* v17z92: the flatten's frame and speed, wherever the motion is (still
 * blending in, or playing). Held frames use speed 0, never the pause flag:
 * a paused model's skin is not worked out again. */
static void M425FlopTimeSet(float time, float speed)
{
    HU3DMODEL *model = &Hu3DData[m425BowserMdl];

    if (model->motIdShift == m425BowserMot[M425_BMOT_FLOP]) {
        model->motShiftWork.time = time;
        model->motShiftWork.speed = speed;
    }
    else if (model->motId == m425BowserMot[M425_BMOT_FLOP]) {
        model->motWork.time = time;
        model->motWork.speed = speed;
    }
}

/* the pound begins: he rears up, held on frames this file sets */
static void M425FlopStart(void)
{
    if (m425BowserMdl == -1 || m425BowserMot[M425_BMOT_FLOP] == -1) {
        M425BowserMotion(M425_BMOT_SLAM, 1); /* no Suit motion: the volleyball smash, as before */
        return;
    }
    m425BowserMotCur = M425_BMOT_FLOP;
    m425Flop = 1;
    m425FlopTime = M425_FLOP_START;
    Hu3DMotionShiftSet(m425BowserMdl, m425BowserMot[M425_BMOT_FLOP], m425FlopTime, 4.0f, HU3D_MOTATTR_NONE);
    M425FlopTimeSet(m425FlopTime, 0.0f);
    HuAudFXPlay(BOWSER_SE_GRUNT);
}

/* every frame of a pound. falling: the hidden character has finished its
 * wind-up and drops; landed: it hit the inflatable. */
static void M425FlopUpdate(s32 falling, s32 landed)
{
    float cap;

    if (m425Flop == 0 || m425BowserMotCur != M425_BMOT_FLOP) {
        return;
    }
    if (m425Flop == 1) {
        if (landed) {
            m425Flop = 2;
            if (m425FlopTime < M425_FLOP_FLAT) {
                m425FlopTime = M425_FLOP_FLAT;
            }
            M425FlopTimeSet(m425FlopTime, M425_FLOP_SPEED);
            return;
        }
        cap = falling ? M425_FLOP_FALL : M425_FLOP_HANG;
        m425FlopTime += M425_FLOP_SPEED;
        if (m425FlopTime > cap) {
            m425FlopTime = cap;
        }
        M425FlopTimeSet(m425FlopTime, 0.0f);
    }
}

/* v17z45: the game reads whole folders from the disc into a small "DVD"
 * memory area. Loading the entire Bowser folder plus a 5th character's
 * folders filled it up and crashed (OSPanic dvd.c:75). Bowser's 3 files
 * are now read one by one, and the spare character's folders are closed
 * straight after use. */
static const s32 m425CharMdlDir[8] = {
    DATADIR_MARIOMDL1, DATADIR_LUIGIMDL1, DATADIR_PEACHMDL1, DATADIR_YOSHIMDL1,
    DATADIR_WARIOMDL1, DATADIR_DONKEYMDL1, DATADIR_DAISYMDL1, DATADIR_WALUIGIMDL1,
};

static void *M425BowserFile(s32 file)
{
    return HuDataReadNumHeapShortForce(file, HU_MEMNUM_OVL, HEAP_MODEL);
}

static void M425BowserCreate(void)
{
    void *data;
    s32 i;

    for (i = 0; i < M425_BMOT_MAX; i++) {
        m425BowserMot[i] = -1;
    }
    data = M425BowserFile(DATA_MAKE_NUM(DATADIR_M433, 97));
    if (data == NULL) {
        return;
    }
    m425BowserMdl = Hu3DModelCreate(data);
    if (m425BowserMdl == -1) {
        return;
    }
    for (i = 0; i < M425_BMOT_MAX; i++) {
        data = M425BowserFile(m425BowserMotFile[i]);
        if (data != NULL) {
            m425BowserMot[i] = Hu3DJointMotion(m425BowserMdl, data);
        }
    }
    if (m425BowserMot[M425_BMOT_FLOP] != -1) {
        /* a motion made for the Suit's model: only its joint tracks fit
         * this one (the bones have the same names); a material or texture
         * track would index the wrong model (as board/model.c does it) */
        HSFMOTION *mot = Hu3DMotion[m425BowserMot[M425_BMOT_FLOP]].hsf->motion;
        HSFTRACK *track = mot->track;

        for (i = 0; i < mot->numTracks; i++, track++) {
            if (track->type != HSF_TRACK_TRANSFORM) {
                track->type = 0;
            }
        }
    }
    m425Flop = 0;
    if (m425BowserMot[M425_BMOT_IDLE] != -1) {
        Hu3DMotionSet(m425BowserMdl, m425BowserMot[M425_BMOT_IDLE]);
        Hu3DModelAttrSet(m425BowserMdl, HU3D_MOTATTR_LOOP);
    }
    m425BowserMotCur = M425_BMOT_IDLE;
    m425BowserState = 0;
    Hu3DModelScaleSet(m425BowserMdl, M425_BOWSER_SCALE, M425_BOWSER_SCALE, M425_BOWSER_SCALE);
    Hu3DModelShadowSet(m425BowserMdl);
    Hu3DModelAttrSet(m425BowserMdl, HU3D_ATTR_DISPOFF);
}

/* Bowser's controller: A jumps, A or B in the air ground-pounds.
 * no controller synced to the app and the computer plays for him (v17z40). */
static void M425BowserInput(M425DllWork *w)
{
    BowserModePadUpdate();
    /* v17z40 (Kyle): the computer plays Bowser only while no controller is
     * synced to the companion app; with one synced he is never taken over */
    m425Idle = 0;
    m425BowserCom = !BowserModePadSynced();
    w->unk_05 = m425BowserCom;
    m425BBtn = m425BBtnDown = 0;
    if (!m425BowserCom) {
        if (bowserPadBtn & PAD_BUTTON_A) {
            m425BBtn |= 0x100;
        }
        if (bowserPadBtnDown & PAD_BUTTON_A) {
            m425BBtnDown |= 0x100;
        }
        if (bowserPadBtnDown & PAD_BUTTON_B) {
            m425BBtnDown |= 0x40;
        }
    }
}

/* Bowser's model follows the hidden character and copies its moves.
 * The hidden character's move numbers (unk_0E): 0 stand, 1 walk, 2 run,
 * 3 jump, 4 falling from a jump, 5 ground pound, 6 bounced back up off
 * the pound, 7 landing, 8 won, 9 lost. */
static void M425BowserFollow(OMOBJ *object, M425DllWork *w)
{
    s32 st, prev;

    Hu3DModelAttrSet(object->mdlId[0], HU3D_ATTR_DISPOFF);
    if (m425BowserMdl == -1) {
        return;
    }
    Hu3DModelAttrReset(m425BowserMdl, HU3D_ATTR_DISPOFF);
    Hu3DModelPosSet(m425BowserMdl, w->unk_18.x, w->unk_18.y, w->unk_18.z);
    Hu3DModelRotSet(m425BowserMdl, 0.0f, w->unk_10, 0.0f); /* the smash motion leans him in itself */
    st = w->unk_0E;
    if (st != m425BowserState) {
        prev = m425BowserState;
        m425BowserState = st;
        switch (st) {
            case 0:
            case 7:
                /* v17z92: after a pound he lies flat and gets up; the
                 * get-up plays on through the landing */
                if (m425Flop == 0) {
                    M425BowserMotion(M425_BMOT_IDLE, 0);
                }
                break;
            case 1:
                M425BowserMotion(M425_BMOT_WALK, 0);
                break;
            case 2:
                M425BowserMotion(M425_BMOT_RUN, 0);
                break;
            case 3:
                M425BowserMotion(M425_BMOT_JUMP, 1);
                break;
            case 6:
                /* bounced up off his pound: flat on his belly in the air
                 * (v17z92). Without the Suit's motion, the jump as before. */
                if (m425Flop == 0) {
                    M425BowserMotion(M425_BMOT_JUMP, 1);
                }
                break;
            case 4:
                break; /* falling: let the jump motion play out */
            case 5:
                M425FlopStart();
                break;
            case 8:
                M425BowserMotion(M425_BMOT_WIN, 0);
                break;
            case 9:
                M425BowserMotion(M425_BMOT_LOSE, 0);
                break;
        }
        if (prev == 5 && st != 5) {
            M425FlopUpdate(1, 1); /* the pound ended: he is down */
        }
    }
    if (st == 5) {
        M425FlopUpdate(w->unk_24.y < 0.0f, 0);
    }
    else if (m425Flop == 2 && (st == 0 || st == 7) && m425BowserMotCur == M425_BMOT_FLOP && Hu3DMotionShiftIDGet(m425BowserMdl) < 0
        && Hu3DMotionEndCheck(m425BowserMdl)) {
        M425BowserMotion(M425_BMOT_IDLE, 0); /* back on his feet */
    }
}

void ObjectSetup(void)
{
    s32 var_r31;
    Process *process;
    omObjData *object;
    s32 var_r28;
    HU3DLIGHT *var_r27;
    HU3DCAMERA *var_r26;
    s32 var_r25;
    s32 var_r24;
    s32 sp8[4] = { 0, 0, 0, 0 };

    OSReport("******* M425ObjectSetup *********\n");
    m425Bowser = BowserModeMGTake(BOWSER_MG_HAZARD) && bowserModeWork.mg_no == 425;
    m425BowserObj = NULL;
    m425BowserMdl = -1;
    m425BowserMotCur = 0;
    m425BowserState = 0;
    m425Idle = 0;
    m425BowserCom = 0;
    m425BBtn = m425BBtnDown = 0;
    lbl_1_bss_64C[4] = NULL;
    if (m425Bowser) {
        BowserModePadLive(1); /* Bowser's controller streams in from the app */
        m425FreeChr = M425FreeChar();
        /* v17z45: put the spare character's moves in ARAM now, while the
         * DVD memory is still empty, so they are read one file at a time */
        CharMotionInit(m425FreeChr);
    }
    Hu3DLighInit();
    var_r24 = Hu3DGLightCreateV(&lbl_1_data_4, &lbl_1_data_10, &lbl_1_data_40);
    Hu3DGLightInfinitytSet(var_r24);
    var_r27 = Hu3DGlobalLight;
    var_r27->type |= 0x8000;
    process = omInitObjMan(0x32, 0x2000);
    var_r25 = frand() & 0x1F;
    for (var_r31 = 0; var_r31 < var_r25; var_r31++) {
        fn_1_64D4();
    }
    CRot.x = 8.0f;
    CRot.y = 0.0f;
    CRot.z = 0.0f;
    Center.x = 0.0f;
    Center.y = 430.0f;
    Center.z = -400.0f;
    CZoom = 1650.0f;
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 100.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, HU_FB_WIDTHF, HU_FB_HEIGHTF, 0.0f, 1.0f);
    lbl_1_bss_664 = omAddObjEx(process, 0x7FDA, 0, 0, -1, omOutView);
    var_r26 = Hu3DCamera;
    var_r26->fov = -1.0f;
    lbl_1_bss_668 = omAddObjEx(process, 0x10, 8, 0, -1, fn_1_460);
    lbl_1_bss_65C = omAddObjEx(process, 0x20, 0x10, 0, -1, fn_1_FA8);
    lbl_1_bss_660 = omAddObjEx(process, 0x50, 0x10, 0, -1, fn_1_2784);
    fn_1_6A0C(process, 0x40);
    omMakeGroupEx(process, 0, 4);
    omGetGroupMemberListEx(process, 0);
    for (var_r31 = 0; var_r31 < 4; var_r31++) {
        object = omAddObjEx(process, 0x30, 2, 0xA, 0, fn_1_2B2C);
        lbl_1_bss_64C[var_r31] = object;
        object->work[0] = var_r31;
        object->work[1] = GWPlayerCfg[var_r31].group;
        if (m425Bowser) {
            object->work[1] = var_r31; /* v17z32: all 4 heroes on the left */
            continue;
        }
        for (var_r28 = object->work[1] * 2; var_r28 < 4; var_r28++) {
            if (sp8[var_r28] == 0) {
                object->work[1] = var_r28;
                sp8[var_r28]++;
                break;
            }
        }
    }
    if (m425Bowser) {
        /* v17z32: Bowser is player object 4, on the right inflatable */
        object = omAddObjEx(process, 0x30, 2, 0xA, -1, fn_1_2B2C);
        m425BowserObj = object;
        lbl_1_bss_64C[4] = object;
        object->work[0] = 4;
        object->work[1] = 0;
    }
    omGameSysInit(process);
    HuAudSndGrpSet(0x32);
}

void fn_1_460(omObjData *object)
{
    lbl_1_bss_648 = 0;
    object->func = fn_1_480;
}

void fn_1_480(omObjData *object)
{
    Vec sp14;
    Vec sp8;
    float var_f31;
    HU3DCAMERA *var_r30;

    switch (lbl_1_bss_648) {
        case 0:
            sp14.x = -250.0f;
            sp14.y = 225.0f;
            sp14.z = 200.0f;
            sp8.x = 22.0f;
            sp8.y = 10.0f;
            sp8.z = 0.0f;
            var_f31 = 500.0f;
            fn_1_2A94(1, &sp14, &sp8, var_f31);
            lbl_1_bss_C = -292.0f / REFRESH_RATE_F;
            lbl_1_bss_8 = 600.0f;
            sp14.x = -300.0f;
            sp14.y = lbl_1_bss_8;
            sp14.z = 0.0f;
            fn_1_6CD0(0, &sp14);
            sp14.x = 300.0f;
            fn_1_6CD0(1, &sp14);
            var_r30 = Hu3DCamera;
            var_r30->fov = 45.0f;
            WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 60);
            lbl_1_bss_648++;
            break;
        case 1:
            lbl_1_bss_8 += lbl_1_bss_C;
            lbl_1_bss_C += -146.0f / REFRESH_RATE_F;
            if (lbl_1_bss_8 < 0.0f) {
                lbl_1_bss_8 = 0.0f;
                lbl_1_bss_648++;
                lbl_1_bss_640 = REFRESH_RATE;
                fn_1_10DB4(0);
                fn_1_10DB4(1);
                fn_1_10E3C(0);
            }
            sp14.x = -300.0f;
            sp14.y = lbl_1_bss_8;
            sp14.z = 0.0f;
            fn_1_6CD0(0, &sp14);
            sp14.x = 300.0f;
            fn_1_6CD0(1, &sp14);
            break;
        case 2:
            if (--lbl_1_bss_640 == 0) {
                sp14.x = 0.0f;
                sp14.y = 430.0f;
                sp14.z = -400.0f;
                sp8.x = 8.0f;
                sp8.y = 0.0f;
                sp8.z = 0.0f;
                var_f31 = 1650.0f;
                lbl_1_bss_640 = REFRESH_RATE * 1.2;
                fn_1_2A94(REFRESH_RATE, &sp14, &sp8, var_f31);
                lbl_1_bss_648++;
            }
            break;
        case 3:
            if (--lbl_1_bss_640 == 0) {
                lbl_1_bss_648 = 4;
                object->func = fn_1_8E4;
                lbl_1_bss_646 = lbl_1_bss_644 = -1;
            }
            break;
    }
    if ((omSysExitReq != 0) && (WipeStatGet() == 0)) {
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
        object->func = fn_1_F48;
    }
}

s32 lbl_1_data_68 = -1;
s32 lbl_1_data_6C[0xA] = { 0, 2, 3, 5, 6, 8, 0xA, 9, 0x17, 0x18 };
Vec lbl_1_data_94[4] = {
    { -350.0f, 800.0f, 100.0f },
    { -200.0f, 1000.0f, 0.0f },
    { 200.0f, 1200.0f, 0.0f },
    { 350.0f, 1400.0f, 100.0f },
};

void fn_1_8E4(omObjData *object)
{
    s16 sp8[2];
    float var_f31;
    s32 var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    switch (lbl_1_bss_648) {
        case 4:
            if (lbl_1_bss_644 == -1) {
                lbl_1_bss_642 = REFRESH_RATE * 30;
                lbl_1_bss_644 = MGSeqCreate(3, 0);
                MGSeqPosSet(lbl_1_bss_644, 320.0f, 240.0f);
            }
            else {
                if (MGSeqStatGet(lbl_1_bss_644) == 0) {
                    lbl_1_bss_644 = -1;
                    lbl_1_bss_648++;
                    lbl_1_bss_646 = MGSeqCreate(1, lbl_1_bss_642 / REFRESH_RATE, -1, -1);
                }
            }
            if ((lbl_1_data_68 == -1) && ((MGSeqStatGet(lbl_1_bss_644) & 0x10) != 0)) {
                lbl_1_data_68 = HuAudSeqPlay(0x48);
            }
            break;
        case 5:
            var_r30 = 0;
            lbl_1_bss_642--;
            var_r28 = (lbl_1_bss_642 + REFRESH_RATE - 1) / REFRESH_RATE;
            if (var_r28 < 0) {
                var_r28 = 0;
            }
            MGSeqParamSet(lbl_1_bss_646, 1, var_r28);
            if (m425Bowser) {
                BowserModeLiveInfo(0, var_r28);
                BowserModeLiveInfo(1, (u8)(fn_1_10CF4(0) / 10.0f));
                BowserModeLiveInfo(2, (u8)(fn_1_10CF4(1) / 10.0f));
            }
            if (lbl_1_bss_642 < -1) {
                var_r30++;
                if ((fn_1_10CF4(0) == 1000.0f) && (fn_1_10CF4(1) == 1000.0f)) {
                    lbl_1_data_0 = -1;
                }
                else {
                    var_f31 = fn_1_10CF4(1);
                    if (fn_1_10CF4(0) <= var_f31) {
                        lbl_1_data_0 = 0;
                    }
                    else {
                        lbl_1_data_0 = 1;
                    }
                }
            }
            for (var_r31 = 0; var_r31 < 2; var_r31++) {
                if (!(fn_1_10CF4(var_r31) > 0.0f)) {
                    lbl_1_data_0 = var_r31;
                    var_r30++;
                }
            }
            if (var_r30 != 0) {
                lbl_1_bss_648++;
            }
            break;
        case 6:
            if (lbl_1_bss_644 == -1) {
                lbl_1_bss_644 = MGSeqCreate(3, 1);
                MGSeqPosSet(lbl_1_bss_644, 320.0f, 240.0f);
                MGSeqParamSet(lbl_1_bss_646, 2, -1);
                HuAudSeqFadeOut(lbl_1_data_68, 0x64);
            }
            else if (MGSeqStatGet(lbl_1_bss_644) == 0) {
                lbl_1_bss_644 = -1;
                lbl_1_bss_640 = 1;
                lbl_1_bss_648++;
            }
            break;
        case 7:
            if (--lbl_1_bss_640 <= 0) {
                lbl_1_bss_644 = -1;
                lbl_1_bss_648++;
            }
            break;
        case 8:
            if (m425Bowser) {
                /* v17z32: heroes' inflatable flat first (or lower at the
                 * time-up) = Heroes Win; otherwise Bowser Wins */
                if (lbl_1_data_0 == 0) {
                    s16 c[4];
                    for (var_r31 = 0; var_r31 < 4; var_r31++) {
                        c[var_r31] = omObjGetDataAs(lbl_1_bss_64C[var_r31], M425DllWork)->unk_01;
                        GWPlayerCoinWinAdd(var_r31, 10);
                    }
                    lbl_1_bss_644 = MGSeqCreate(5, 3, c[0], c[1], c[2], c[3]);
                    HuAudSStreamPlay(1);
                }
                else {
                    lbl_1_bss_644 = MGSeqCreate(5, 3, 8, -1, -1, -1);
                    HuAudSStreamPlay(4);
                }
            }
            else if (lbl_1_data_0 != -1) {
                for (var_r31 = 0, var_r29 = 0; var_r31 < 4; var_r31++) {
                    if (lbl_1_data_0 == OM_GET_DATA_PTR(lbl_1_bss_64C[var_r31], M425DllWork)->unk_02) {
                        sp8[var_r29] = OM_GET_DATA_PTR(lbl_1_bss_64C[var_r31], M425DllWork)->unk_01;
                        var_r29++;
                        GWPlayerCoinWinAdd(var_r31, 10);
                    }
                }
                lbl_1_bss_644 = MGSeqCreate(5, 3, sp8[0], sp8[1], -1, -1);
                HuAudSStreamPlay(1);
            }
            else {
                lbl_1_bss_644 = MGSeqCreate(3, 2);
                HuAudSStreamPlay(4);
            }
            lbl_1_bss_640 = REFRESH_RATE * 3.5;
            lbl_1_bss_648++;
            break;
        case 9:
            if (--lbl_1_bss_640 <= 0) {
                WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
                object->func = fn_1_F48;
            }
            break;
    }
    if ((omSysExitReq != 0) && (WipeStatGet() == 0)) {
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
        object->func = fn_1_F48;
    }
}

void fn_1_F48(omObjData *object)
{
    if (WipeStatGet() == 0) {
        if (m425Bowser) {
            BowserModePadLive(0);
        }
        CharModelKill(-1);
        if (m425Bowser) {
            CharDataClose(m425FreeChr); /* v17z45: free the spare character */
        }
        MGSeqKill(lbl_1_bss_646);
        MGSeqKillAll();
        fn_1_6C08();
        HuAudFadeOut(1);
        omOvlReturnEx(1, 1);
    }
}

void fn_1_FA8(omObjData *object)
{
    M425DllUnkBss10Struct *var_r31;
    s32 var_r30;
    s16 *var_r28;
    s32 var_r27;
    s32 var_r26;
    Vec sp8[] = {
        { 475.0f, 800.0f, -1400.0f },
        { -300.0f, 900.0f, -1400.0f },
        { 300.0f, 875.0f, -1450.0f },
        { -575.0f, 850.0f, -1550.0f },
        { 350.0f, 750.0f, -1500.0f },
        { -450.0f, 775.0f, -1550.0f },
        { 325.0f, 725.0f, -1450.0f },
        { -525.0f, 725.0f, -1500.0f },
        { 575.0f, 850.0f, -1550.0f },
        { -350.0f, 750.0f, -1500.0f },
        { 450.0f, 775.0f, -1550.0f },
        { -325.0f, 725.0f, -1450.0f },
        { 525.0f, 725.0f, -1500.0f },
        { -475.0f, 800.0f, -1400.0f },
        { 300.0f, 900.0f, -1400.0f },
        { -300.0f, 875.0f, -1450.0f },
    };

    var_r30 = Hu3DModelCreateFile(0x380000);
    object->model[0] = var_r30;
    var_r30 = Hu3DModelCreateFile(0x380001);
    object->model[1] = var_r30;
    Hu3DModelAttrSet(var_r30, HU3D_MOTATTR_LOOP);
    var_r30 = Hu3DHookFuncCreate(fn_1_57D4);
    object->model[2] = var_r30;
    fn_1_5044(var_r30);
    var_r30 = fn_1_3ED0(0x1E0020, 0xC8, fn_1_4A88);
    object->model[3] = var_r30;
    Hu3DParticleBlendModeSet(var_r30, 1);
    var_r30 = fn_1_3ED0(0x380005, 1, fn_1_3F80);
    object->model[5] = var_r30;
    Hu3DParticleBlendModeSet(var_r30, 1);
    Hu3DModelLayerSet(var_r30, 6);
    var_r28 = ((HU3DPARTICLE *)Hu3DData[var_r30].hookData)->work;
    var_r28[1] = 0;
    var_r30 = fn_1_3ED0(0x380008, 0xA, fn_1_3F80);
    object->model[6] = var_r30;
    Hu3DParticleBlendModeSet(var_r30, 1);
    Hu3DModelLayerSet(var_r30, 6);
    var_r28 = ((HU3DPARTICLE *)Hu3DData[var_r30].hookData)->work;
    var_r28[1] = 1;
    var_r30 = fn_1_3ED0(0x380007, 4, fn_1_3F80);
    object->model[7] = var_r30;
    Hu3DParticleBlendModeSet(var_r30, 1);
    Hu3DModelLayerSet(var_r30, 6);
    var_r28 = ((HU3DPARTICLE *)Hu3DData[var_r30].hookData)->work;
    var_r28[1] = 2;
    var_r30 = fn_1_3ED0(0x380006, 6, fn_1_3F80);
    object->model[8] = var_r30;
    Hu3DParticleBlendModeSet(var_r30, 1);
    Hu3DModelLayerSet(var_r30, 6);
    var_r28 = ((HU3DPARTICLE *)Hu3DData[var_r30].hookData)->work;
    var_r28[1] = 3;
    for (var_r27 = 0; var_r27 < 0xC; var_r27++) {
        var_r31 = &lbl_1_bss_10[var_r27];
        var_r30 = Hu3DModelCreateFile(0x380002);
        var_r31->unk_00 = var_r30;
        var_r31->unk_08.x = sp8[var_r27].x;
        var_r31->unk_08.y = sp8[var_r27].y;
        var_r31->unk_08.z = sp8[var_r27].z;
        Hu3DModelPosSet(var_r30, var_r31->unk_08.x, var_r31->unk_08.y, var_r31->unk_08.z);
        Hu3DMotionSpeedSet(var_r30, 6.0f);
        var_r31->unk_02 = var_r31->unk_03 = 0;
        var_r31->unk_14 = var_r31->unk_18 = var_r31->unk_1C = 0.0f;
        var_r31->unk_20 = var_r31->unk_24 = var_r31->unk_28 = 1.0f;
        var_r31->unk_38 = var_r31->unk_3C = var_r31->unk_40 = 0.0f;
        var_r31->unk_2C = var_r31->unk_08.x;
        var_r31->unk_30 = var_r31->unk_08.y;
        var_r31->unk_34 = var_r31->unk_08.z;
        if ((var_r27 & 1) != 0) {
            var_r31->unk_18 = 90.0f;
            var_r31->unk_08.y += 650.0;
            var_r31->unk_08.x -= 1400.0;
        }
        else {
            var_r31->unk_18 = 90.0f;
        }
        var_r31->unk_18 += 10.0 * (3.0517578125e-05 * (float)((u16)frand() - 0x8000));
        var_r31->unk_08.z -= 400.0;
        var_r31->unk_04 = 100.0 * (0.10000000149011612 + (0.019999999552965164 * (1.52587890625e-05 * (float)(s32)(u16)frand())));
        for (var_r26 = 0; var_r26 < 0x20; var_r26++) {
            var_r31->unk_44[var_r26] = 0;
        }
        var_r31->unk_50 = var_r31->unk_04;
    }
    HuAudFXPlay(0x633);
    HuAudFXPlay(0x635);
    object->func = fn_1_1B40;
}

void fn_1_14CC(Mtx arg0, float arg8, float arg9, float argA)
{
    Mtx sp38;
    Mtx sp8;
    if (argA != 0.0f) {
        MTXRotRad(arg0, 0x5A, MTXDegToRad(argA));
    }
    else {
        MTXIdentity(arg0);
    }
    if (arg8 != 0.0f) {
        MTXRotRad(sp38, 0x58, MTXDegToRad(arg8));
        MTXConcat(sp38, arg0, arg0);
    }
    if (arg9 != 0.0f) {
        MTXRotRad(sp8, 0x59, MTXDegToRad(arg9));
        MTXConcat(sp8, arg0, arg0);
    }
}

float fn_1_15EC(float arg8, float arg9)
{
    float var_f30 = 360.0f;
    float var_f31 = 180.0 * (atan2f(arg9, arg8) / M_PI);
    if (var_f31 < 0.0f) {
        var_f31 += var_f30;
    }
    else if (var_f31 >= var_f30) {
        var_f31 -= var_f30;
    }
    return var_f31;
}

void fn_1_16B0(Mtx var_r30, Vec *var_r31)
{
    float var_f29;
    float var_f25;

    var_r31->x = fn_1_15EC(var_r30[2][2], var_r30[1][2]);
    var_r31->z = fn_1_15EC(var_r30[0][0], var_r30[0][1]);
    var_f29 = -var_r30[0][2];
    var_f25 = sqrtf((1.0 - (var_f29 * var_f29)) < 0.0 ? (-1.0 - (var_f29 * var_f29)) : (1.0 - (var_f29 * var_f29)));
    if ((var_r31->x > 90.0f) && (var_r31->x < 270.0f) && (var_r31->z > 90.0f) && (var_r31->z < 270.0f)) {
        var_r31->x = fmod(180.0f + var_r31->x, 360.0);
        var_r31->z = fmod(180.0f + var_r31->z, 360.0);
        var_f25 = -var_f25;
    }
    var_r31->y = fn_1_15EC(var_f25, var_f29);
}

void fn_1_1B40(omObjData *object)
{
    Mtx spCC;
    Mtx sp9C;
    Mtx sp6C;
    Vec sp60;
    M425DllUnkBss10Struct *var_r31;
    s32 var_r27;

    for (var_r27 = 0; var_r27 < 0xC; var_r27++) {
        var_r31 = &lbl_1_bss_10[var_r27];
        switch (var_r31->unk_03) {
            case 0:
                if (var_r31->unk_04 < var_r31->unk_50) {
                    var_r31->unk_04 += 0.4f;
                }
                if ((s32)(64.0 * (1.52587890625e-05 * (float)fn_1_64D4())) == 0) {
                    Hu3DMotionTimeSet(var_r31->unk_00, 0.0f);
                }
                if (Hu3DMotionEndCheck(var_r31->unk_00) != 0) {
                    var_r31->unk_3C = (VERSION_PAL) ? -3.5040002f : -2.92f; // −876.0f / (REFRESH_RATE_F * 5)
                }
                else {
                    var_r31->unk_3C = (VERSION_PAL) ? -0.58400005f : -0.48666668f;
                }
                var_r31->unk_44f += 0.10000000149011612 * (3.0517578125e-05 * (float)((u16)frand() - 0x8000));
                var_r31->unk_48 += var_r31->unk_44f;
                if (var_r31->unk_48 > 180.0f) {
                    var_r31->unk_48 -= 180.0f;
                }
                if (var_r31->unk_48 < -180.0f) {
                    var_r31->unk_48 += 180.0f;
                }
                var_r31->unk_14 = -30.0 * sind(var_r31->unk_48) * sind(var_r31->unk_18);
                var_r31->unk_1C = -30.0 * sind(var_r31->unk_48) * cosd(var_r31->unk_18);
                if ((var_r31->unk_08.y <= 700.0f) || (fabs(var_r31->unk_08.x) > 2000.0)) {
                    var_r31->unk_3C = 0.0f;
                    var_r31->unk_44[6] = (s32)(20.0 * (3.0517578125e-05 * (float)(fn_1_64D4() - 0x8000))) + 0xB4;
                    var_r31->unk_04 *= 0.75f;
                    var_r31->unk_03++;
                }
                break;
            case 1:
                var_r31->unk_18 += 1.0f;
                var_r31->unk_14 = 0.0f;
                var_r31->unk_1C = 60.0 * sind(var_r31->unk_44[6]) * cosd(var_r31->unk_18);
                if (--var_r31->unk_44[6] == 0) {
                    Hu3DModelAttrSet(var_r31->unk_00, HU3D_MOTATTR_LOOP);
                    Hu3DMotionSpeedSet(var_r31->unk_00, 6.0f);
                    var_r31->unk_3C = 321.2f / REFRESH_RATE_F;
                    var_r31->unk_03++;
                }
                break;
            case 2:
                if (var_r31->unk_04 > 4.0f) {
                    var_r31->unk_04 -= 0.1f;
                    var_r31->unk_3C += (VERSION_PAL) ? 0.87600005f : 0.73f;
                }
                var_r31->unk_3C += (VERSION_PAL) ? -0.657f : -0.5475f;
                if (var_r31->unk_3C < 0.0f) {
                    Hu3DModelAttrReset(var_r31->unk_00, HU3D_MOTATTR_LOOP);
                    Hu3DMotionSpeedSet(var_r31->unk_00, 2.0f);
                    var_r31->unk_50 = 100.0 * (0.10000000149011612 + (0.019999999552965164 * (1.52587890625e-05 * (float)(s32)(u16)frand())));
                    var_r31->unk_03 = 0;
                }
                break;
        }
        if (0) {
            s32 var_r31;
            s32 var_r30;
            s32 var_r29;
            float var_f31;
            float var_f20;
            float var_f19;
            float var_f18;

            (void)object;
            (void)object;
            (void)var_r31;
            (void)var_r31;
            (void)var_r31;
            (void)var_r31;
            (void)var_r31;
            (void)var_r31;
            (void)var_r30;
            (void)var_r30;
            (void)var_r30;
            (void)var_r30;
            (void)var_r30;
            (void)var_r30;
            (void)var_r29;
            (void)var_r29;
            (void)var_r29;
            (void)var_r29;
            (void)var_r29;
            (void)var_r29;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f31;
            (void)var_f20;
            (void)var_f20;
            (void)var_f20;
            (void)var_f19;
            (void)var_f19;
            (void)var_f19;
            (void)var_f18;
            (void)var_f18;
            (void)var_f18;
        }
        var_r31->unk_38 = var_r31->unk_04 * sind(var_r31->unk_18);
        var_r31->unk_40 = var_r31->unk_04 * cosd(var_r31->unk_18);
        var_r31->unk_08.x += var_r31->unk_38;
        var_r31->unk_08.y += var_r31->unk_3C;
        var_r31->unk_08.z += var_r31->unk_40;
        Hu3DModelPosSet(var_r31->unk_00, var_r31->unk_08.x, var_r31->unk_08.y, var_r31->unk_08.z);
        fn_1_14CC(spCC, var_r31->unk_14, -var_r31->unk_18, var_r31->unk_1C);
        fn_1_16B0(spCC, &sp60);
        Hu3DModelRotSetV(var_r31->unk_00, &sp60);
    }
}

void fn_1_2784(omObjData *object)
{
    M425DllWork2 *work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M425DllWork2), MEMORY_DEFAULT_NUM);
    object->data = work;
    work->unk_76 = work->unk_74 = 0;
    work->unk_10.x = work->unk_28.x = 8.0f;
    work->unk_10.y = work->unk_28.y = 0.0f;
    work->unk_10.z = work->unk_28.z = 0.0f;
    work->unk_04.x = work->unk_1C.x = 0.0f;
    work->unk_04.y = work->unk_1C.y = 430.0f;
    work->unk_04.z = work->unk_1C.z = -400.0f;
    work->unk_64 = work->unk_68 = 1650.0f;
    object->func = fn_1_2870;
}

void fn_1_2870(omObjData *object)
{
    float var_f31;
    M425DllWork2 *work;

    work = object->data;
    if (work->unk_76 != 0) {
        work->unk_76--;
        var_f31 = (float)(work->unk_74 - work->unk_76) / work->unk_74;
        var_f31 = sind((90.0f * var_f31));
        work->unk_04.x = work->unk_1C.x + (var_f31 * (work->unk_34 - work->unk_1C.x));
        work->unk_04.y = work->unk_1C.y + (var_f31 * (work->unk_38 - work->unk_1C.y));
        work->unk_04.z = work->unk_1C.z + (var_f31 * (work->unk_3C - work->unk_1C.z));
        work->unk_10.x = work->unk_28.x + (var_f31 * (work->unk_40 - work->unk_28.x));
        work->unk_10.y = work->unk_28.y + (var_f31 * (work->unk_44 - work->unk_28.y));
        work->unk_10.z = work->unk_28.z + (var_f31 * (work->unk_48 - work->unk_28.z));
        work->unk_64 = work->unk_68 + (var_f31 * (work->unk_6C - work->unk_68));
    }
    CRot.x = work->unk_10.x;
    CRot.y = work->unk_10.y;
    CRot.z = work->unk_10.z;
    Center.x = work->unk_04.x;
    Center.y = work->unk_04.y;
    Center.z = work->unk_04.z;
    CZoom = work->unk_64;
}

void fn_1_2A94(s16 arg0, Vec *arg1, Vec *arg2, float arg8)
{
    M425DllWork2 *work = lbl_1_bss_660->data;
    work->unk_74 = arg0;
    work->unk_76 = arg0;
    work->unk_1C = work->unk_04;
    work->unk_34 = arg1->x;
    work->unk_38 = arg1->y;
    work->unk_3C = arg1->z;
    work->unk_28 = work->unk_10;
    work->unk_40 = arg2->x;
    work->unk_44 = arg2->y;
    work->unk_48 = arg2->z;
    work->unk_68 = work->unk_64;
    work->unk_6C = arg8;
}

void fn_1_2B2C(omObjData *object)
{
    s32 sp8; // ! - uninitialized
    M425DllWork *var_r31;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;

    var_r31 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M425DllWork), MEMORY_DEFAULT_NUM);
    object->data = var_r31;
    var_r31->unk_00 = object->work[0];
    if (var_r31->unk_00 == 4) {
        /* v17z32: Bowser (a hidden spare character does his moves) */
        var_r31->unk_01 = m425FreeChr;
        var_r31->unk_02 = 1;
        var_r31->unk_03 = 0;
        var_r31->unk_04 = 0;
        var_r31->unk_05 = 0;
        var_r31->unk_06 = 2;
    }
    else {
        var_r31->unk_01 = GWPlayerCfg[var_r31->unk_00].character;
        var_r31->unk_02 = GWPlayerCfg[var_r31->unk_00].group;
        var_r31->unk_03 = object->work[1] & 1;
        var_r31->unk_04 = GWPlayerCfg[var_r31->unk_00].pad_idx;
        var_r31->unk_05 = GWPlayerCfg[var_r31->unk_00].iscom;
        var_r31->unk_06 = GWPlayerCfg[var_r31->unk_00].diff;
    }
    if (m425Bowser && (var_r31->unk_00 < 4)) {
        /* v17z32: every hero is on team 0. Each needs its own spot number
         * on the inflatable; spot 2 is the game's own, so they use 0, 1, 3, 4 */
        var_r31->unk_02 = 0;
        var_r31->unk_03 = (var_r31->unk_00 < 2) ? var_r31->unk_00 : (var_r31->unk_00 + 1);
    }
    var_r31->unk_0E = 0;
    var_r31->unk_0B = 1;
    var_r31->unk_0C = 0;
    memset(var_r31->unk_3C, 0, sizeof(var_r31->unk_3C));
    var_r31->unk_5C = 0;
    var_r31->unk_60 = 1.0f;
    var_r31->unk_64 = 0;
    var_r31->unk_68 = 0;
    for (var_r29 = 0; var_r29 < 4; var_r29++) {
        if ((var_r29 != var_r31->unk_00) && (var_r31->unk_02 == GWPlayerCfg[var_r29].group)) {
            var_r31->unk_09 = var_r29;
            break;
        }
    }
    var_r27 = object->work[1];
    var_r31->unk_18.x = lbl_1_data_94[var_r27].x;
    var_r31->unk_18.y = lbl_1_data_94[var_r27].y;
    var_r31->unk_18.z = lbl_1_data_94[var_r27].z;
    if (m425Bowser) {
        /* v17z32: the computer heroes time their pounds with the first
         * human hero (or hero 1); Bowser's computer only watches himself */
        if (var_r31->unk_00 == 4) {
            var_r31->unk_09 = 4;
            var_r31->unk_18.x = 300.0f;
            var_r31->unk_18.y = 1100.0f;
            var_r31->unk_18.z = 0.0f;
        }
        else {
            for (var_r29 = 0; var_r29 < 4; var_r29++) {
                if (!GWPlayerCfg[var_r29].iscom) {
                    break;
                }
            }
            if (var_r29 >= 4) {
                var_r29 = 0;
            }
            var_r31->unk_09 = (var_r31->unk_00 == var_r29) ? ((var_r29 + 1) & 3) : var_r29;
            var_r31->unk_18 = m425HeroPos[var_r31->unk_00];
        }
    }
    var_r31->unk_24.x = var_r31->unk_24.y = var_r31->unk_24.z = 0.0f;
    if (var_r31->unk_02 == 0) {
        var_r31->unk_10 = 30.0f;
    }
    else {
        var_r31->unk_10 = -30.0f;
    }
    var_r28 = CharModelCreate(var_r31->unk_01, 4);
    object->model[0] = var_r28;
    Hu3DModelAttrSet(var_r28, HU3D_MOTATTR_LOOP);
    if (var_r31->unk_00 == 4) {
        Hu3DModelAttrSet(var_r28, HU3D_ATTR_DISPOFF);
        HuDataDirClose(m425CharMdlDir[m425FreeChr & 7]); /* v17z45 */
        M425BowserCreate();
    }
    else {
        CharModelStepFxSet(var_r31->unk_01, 1);
    }
    for (var_r29 = 0; var_r29 < 0xA; var_r29++) {
        object->motion[var_r29] = CharMotionCreate(var_r31->unk_01, lbl_1_data_6C[var_r29]);
        if (var_r29 == 5) {
            CharMotionVoiceOnSet(var_r31->unk_01, object->motion[var_r29], 0);
        }
    }
    CharMotionDataClose(var_r31->unk_01);
    CharMotionSet(var_r31->unk_01, object->motion[var_r31->unk_0E]);
    omSetTra(object, var_r31->unk_18.x, var_r31->unk_18.y, var_r31->unk_18.z);
    Hu3DModelPosSet(var_r28, var_r31->unk_18.x, var_r31->unk_18.y, var_r31->unk_18.z);
    Hu3DModelRotSet(var_r28, 0.0f, 30.0f, 0.0f);
#ifndef NON_MATCHING
    HuDataDirClose(sp8);
#endif
    object->func = fn_1_2E78;
}

void fn_1_2E78(omObjData *object)
{
    float spC[8];
    s32 sp8;
    M425DllWork *var_r31;
    s32 var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;

    var_r26 = 0;
    sp8 = object->model[0];
    var_r31 = object->data;
    var_r31->unk_30 = var_r31->unk_18;
    if (var_r31->unk_00 == 4) {
        M425BowserInput(var_r31);
    }
    if ((lbl_1_bss_648 == 5) && (var_r31->unk_05 != 0)) {
        fn_1_33E0(object);
    }
    fn_1_3764(object);
    switch (lbl_1_bss_648) {
        case 2:
            if (lbl_1_bss_640 == 1) {
                var_r31->unk_0E = 5;
                CharMotionShiftSet(var_r31->unk_01, object->motion[var_r31->unk_0E], 0.0f, 8.0f, 0);
                var_r31->unk_24.y = 0.0f;
                var_r31->unk_0B = 0;
            }
            var_r31->unk_68 = 0;
            break;
        case 3:
            if (var_r31->unk_64 != 0) {
                var_r31->unk_18.y = fn_1_10EF8(var_r31->unk_02, var_r31->unk_03, var_r31->unk_18.x, var_r31->unk_18.z);
                var_r31->unk_18.y -= 10.0f;
            }
            else if (fn_1_109EC(var_r31->unk_02, var_r31->unk_03, &var_r31->unk_30, &var_r31->unk_24, &var_r31->unk_18, 0) != 0) {
                if (var_r31->unk_0B == 0) {
                    HuAudFXPlay(0x62F);
                }
                if (var_r31->unk_00 != 4) { /* no spare-character voice for Bowser */
                    CharMotionVoiceOnSet(var_r31->unk_01, object->mtnId[5], 1);
                }
                var_r31->unk_0B = 1;
            }
            break;
        case 5:
            if ((var_r31->unk_0E == 5) && (var_r31->unk_0C == 0)) {
                var_r26 = (var_r31->unk_00 == 4) ? 2 : 1; /* v17z32: Bowser's pound counts double */
            }

        case 4:
        case 6:
        case 7:
            if (var_r31->unk_64 != 0) {
                var_r31->unk_18.y = fn_1_10EF8(var_r31->unk_02, var_r31->unk_03, var_r31->unk_18.x, var_r31->unk_18.z);
                var_r31->unk_18.y -= 10.0f;
            }
            else if (fn_1_109EC(var_r31->unk_02, var_r31->unk_03, &var_r31->unk_30, &var_r31->unk_24, &var_r31->unk_18, var_r26) != 0) {
                var_r31->unk_0B = 1;
            }
            break;
        case 8:
            if (var_r31->unk_64 != 0) {
                var_r31->unk_18.y = fn_1_10EF8(var_r31->unk_02, var_r31->unk_03, var_r31->unk_18.x, var_r31->unk_18.z);
                var_r31->unk_18.y -= 10.0f;
                var_r31->unk_0B = 1;
            }
            else if (fn_1_109EC(var_r31->unk_02, var_r31->unk_03, &var_r31->unk_30, &var_r31->unk_24, &var_r31->unk_18, 0) != 0) {
                var_r31->unk_0B = 1;
            }
            if ((var_r31->unk_0B != 0) && (var_r31->unk_0E != 8) && (var_r31->unk_0E != 9)) {
                if (var_r31->unk_02 == lbl_1_data_0) {
                    var_r31->unk_0E = 8;
                }
                else {
                    var_r31->unk_0E = 9;
                }
                CharMotionShiftSet(var_r31->unk_01, object->motion[var_r31->unk_0E], 0.0f, 8.0f, 0);
            }
            break;
        case 9:
            if (var_r31->unk_64 != 0) {
                var_r31->unk_18.y = fn_1_10EF8(var_r31->unk_02, var_r31->unk_03, var_r31->unk_18.x, var_r31->unk_18.z);
                var_r31->unk_18.y -= 10.0f;
            }
            else if (fn_1_109EC(var_r31->unk_02, var_r31->unk_03, &var_r31->unk_30, &var_r31->unk_24, &var_r31->unk_18, 0) != 0) {
                var_r31->unk_0B = 1;
            }
            break;
    }
    if (var_r31->unk_18.y < 0.0f) {
        var_r31->unk_18.y = 0.0f;
        var_r31->unk_0B = 1;
    }
    var_r27 = var_r31->unk_5C % 8;
    var_r31->unk_3C[var_r27] = var_r31->unk_18.y;
    if (++var_r31->unk_5C > 8) {
        for (var_r29 = 0; var_r29 < 8; var_r29++) {
            var_r28 = var_r27 - var_r29;
            if (var_r28 < 0) {
                var_r28 += 8;
            }
            spC[var_r29] = var_r31->unk_3C[var_r28];
        }
        for (var_r29 = 1; var_r29 < 8; var_r29++) {
            if (fabs(spC[var_r29] - spC[0]) > 25.0) {
                break;
            }
        }
        if (((var_r31->unk_0E == 0) || (var_r31->unk_0E == 8) || (var_r31->unk_0E == 9)) && (var_r29 >= 8)) {
            var_r31->unk_60 = var_r31->unk_60 - 0.05f;
            if (var_r31->unk_60 < 0.75f) {
                var_r31->unk_60 = 0.75f;
            }
        }
        else {
            var_r31->unk_60 = 1.0f;
        }
    }
    omSetTra(object, var_r31->unk_18.x, var_r31->unk_18.y, var_r31->unk_18.z);
    if (var_r31->unk_00 == 4) {
        M425BowserFollow(object, var_r31);
    }
}

void fn_1_33E0(omObjData *object)
{
    s32 spC;
    s16 sp8;
    M425DllWork *var_r31;
    M425DllWork *var_r30;

    var_r31 = object->data;
    var_r30 = lbl_1_bss_64C[var_r31->unk_09]->data;
    spC = object->model[0];
    sp8 = var_r31->unk_0E;
    switch (var_r31->unk_0E) {
        case 4:
        case 7:
        case 0:
            if (var_r30->unk_0E == 3) {
                if ((var_r30->unk_05 == 0) || ((s32)((0x18 - (var_r31->unk_06 * 3)) * (1.52587890625e-05 * (float)fn_1_64D4())) == 0)) {
                    (*M425Down(var_r31)) |= 0x100;
                    break;
                }
            }
            else {
                if ((s32)((0x30 - (var_r31->unk_06 * 4)) * (1.52587890625e-05 * (float)fn_1_64D4())) == 0) {
                    (*M425Down(var_r31)) |= 0x100;
                    break;
                }
                break;
            }
            break;
        case 3:
            if ((s32)(4.0 * (1.52587890625e-05 * (float)fn_1_64D4())) != 0) {
                (*M425Held(var_r31)) |= 0x100;
            }
            if ((var_r30->unk_05 == 0) && (var_r30->unk_0E == 5)) {
                (*M425Down(var_r31)) |= 0x100;
                break;
            }
            if ((var_r31->unk_24.y < ((VERSION_PAL) ? 6.42400016784668 : 5.353333473205566)) && ((s32)((0xE - (var_r31->unk_06 * 2)) * (1.52587890625e-05 * (float)fn_1_64D4())) == 0)) {
                (*M425Down(var_r31)) |= 0x100;
            }
            break;
    }
}

void fn_1_3764(omObjData *object)
{
    float var_f30;
    float var_f29;

    M425DllWork *var_r31;
    s16 var_r30;
    s16 var_r29;
    s16 var_r27;
    s16 var_r26;
    s16 var_r25;
    s16 var_r24;
    s32 var_r23;

    var_r31 = object->data;
    var_r23 = object->model[0];
    var_r30 = var_r31->unk_0E;
    if (lbl_1_bss_648 == 5) {
        var_r26 = 0;
        var_r25 = 0;
        var_r27 = (*M425Down(var_r31));
        var_r24 = (*M425Held(var_r31));
    }
    else {
        var_r26 = 0;
        var_r25 = 0;
        var_r27 = 0;
        var_r24 = 0;
    }
    var_r31->unk_64 = 0;
    switch (var_r31->unk_0E) {
        case 4:
        case 7:
            if (CharMotionEndCheck(var_r31->unk_01) != 0) {
                var_r30 = 0;
                var_r29 = 1;
            }

        case 0:
        case 1:
        case 2:
            var_r31->unk_24.x = 0.25f * var_r26;
            var_r31->unk_24.z = 0.25f * -var_r25;
            var_r31->unk_14 = sqrtf((var_r31->unk_24.x * var_r31->unk_24.x) + (var_r31->unk_24.z * var_r31->unk_24.z));
            var_r31->unk_64 = 1;
            if (var_r31->unk_14 > 0.1f) {
                if (var_r31->unk_14 >= 8.0f) {
                    var_r30 = 2;
                    var_r29 = 1;
                }
                else {
                    var_r30 = 1;
                    var_r29 = 1;
                }
                var_f30 = atan2d(var_r31->unk_24.x, var_r31->unk_24.z);
                if (var_f30 >= 180.0f) {
                    var_f30 = var_f30 - 360.0f;
                }
                else if (var_f30 < -180.0f) {
                    var_f30 += 360.0f;
                }
                var_f29 = var_r31->unk_10 - var_f30;
                if (var_f29 >= 180.0f) {
                    var_f29 -= 360.0f;
                }
                else if (var_f29 < -180.0f) {
                    var_f29 += 360.0f;
                }
                var_r31->unk_10 = var_f30 + (0.5f * var_f29);
                if (var_r31->unk_10 >= 180.0f) {
                    var_r31->unk_10 = var_r31->unk_10 - 360.0f;
                }
                else if (var_r31->unk_10 < -180.0f) {
                    var_r31->unk_10 += 360.0f;
                }
            }
            else {
                var_r30 = 0;
                var_r29 = 1;
            }
            var_r31->unk_24.y = 0.0f;
            var_r31->unk_24.y += -146.0f / REFRESH_RATE_F * var_r31->unk_60;
            if ((var_r27 & 0x100) != 0) {
                var_r31->unk_0B = 0;
                var_r31->unk_0A = 1;
                var_r31->unk_24.y = (VERSION_PAL) ? 32.120003f : 26.766666f;
                var_r30 = 3;
                var_r29 = 0;
            }
            break;
        case 3:
            if (var_r31->unk_0A != 0) {
                if ((var_r24 & 0x100) != 0) {
                    if (++var_r31->unk_0A > 4) {
                        var_r31->unk_0A = 0;
                    }
                    else {
                        var_r31->unk_24.y += 292.0f / REFRESH_RATE_F;
                    }
                }
                else {
                    var_r31->unk_0A = 0;
                }
            }
            var_r31->unk_24.y += -146.0f / REFRESH_RATE_F;
            if (var_r31->unk_0B != 0) {
                var_r31->unk_0B = 1;
                var_r30 = 4;
                var_r29 = 0;
                var_r31->unk_24.y = 0.0f;
            }
            if (((var_r27 & 0x100) != 0) || ((var_r27 & 0x40) != 0)) {
                var_r31->unk_24.y = 0.0f;
                var_r31->unk_0C = 0;
                var_r30 = 5;
                var_r29 = 0;
            }
            break;
        case 5:
            if ((Hu3DData[var_r23].motIdShift == -1) && (CharMotionEndCheck(var_r31->unk_01) != 0)) {
                var_r31->unk_24.y += -146.0f / REFRESH_RATE_F;
            }
            else {
                var_r31->unk_24.y = 0.0f;
            }
            if (var_r31->unk_0B != 0) {
                if (var_r31->unk_0C != 0) {
                    var_r31->unk_24.y = 0.0f;
                    var_r31->unk_0C = 0;
                    var_r30 = 7;
                    var_r29 = 0;
                }
                else {
                    var_r31->unk_24.y = 584.0f / REFRESH_RATE_F;
                    var_r31->unk_0B = 0;
                    var_r30 = 6;
                    var_r29 = 0;
                }
            }
            break;
        case 6:
            var_r31->unk_24.y += -146.0f / REFRESH_RATE_F;
            if ((var_r31->unk_0B != 0) && (CharMotionEndCheck(var_r31->unk_01) != 0)) {
                var_r30 = 7;
                var_r29 = 0;
            }
            break;
        case 8:
        case 9:
            var_r31->unk_24.y = -146.0f / REFRESH_RATE_F * var_r31->unk_60;
            var_r31->unk_64 = 1;
            break;
    }
    var_r31->unk_18.x += var_r31->unk_24.x;
    if (var_r31->unk_0B == 0) {
        var_r31->unk_18.y += var_r31->unk_24.y;
    }
    var_r31->unk_18.z += var_r31->unk_24.z;
    if (var_r30 != var_r31->unk_0E) {
        var_r31->unk_0E = var_r30;
        CharMotionShiftSet(var_r31->unk_01, object->motion[var_r31->unk_0E], 0.0f, 8.0f, var_r29);
    }
    omSetTra(object, var_r31->unk_18.x, var_r31->unk_18.y, var_r31->unk_18.z);
    omSetRot(object, 0.0f, var_r31->unk_10, 0.0f);
}

s16 fn_1_3ED0(s32 arg0, s16 arg1, HU3DPARTICLEHOOK arg2)
{
    s32 var_r31;
    M425DllUnkStruct *var_r30;
    HU3DPARTICLE *var_r29;
    ANIMDATA *var_r28;

    var_r28 = HuSprAnimRead(HuDataReadNum(arg0, MEMORY_DEFAULT_NUM));
    var_r31 = Hu3DParticleCreate(var_r28, arg1);
    Hu3DParticleHookSet(var_r31, arg2);
    var_r29 = Hu3DData[var_r31].hookData;
    var_r30 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M425DllUnkStruct), MEMORY_DEFAULT_NUM);
    var_r29->work = var_r30;
    var_r30->unk_04 = 0;
    return var_r31;
}

void fn_1_3F80(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix)
{
    float var_f29;
    float var_f28;
    float var_f26;
    float var_f25;
    float var_f24;

    HU3DPARTICLEDATA *var_r31;
    M425DllUnkStruct *var_r29;
    s32 var_r28;

    float sp54[4] = { 1000.0f, 200.0f, 600.0f, 1200.0f };
    float sp44[4] = { 1.0f, 0.6f, 0.3f, 0.425f };
    Vec sp38;
    Vec sp2C;
    Vec sp20;
    Vec sp14;
    s16 sp8 = 0;

    var_r29 = particle->work;
    switch (var_r29->unk_04) {
        case 0:
            var_r31 = particle->data;
            if (var_r29->unk_02 != 0) {
                sp14.x = 0.0f;
                sp14.y = -3600.0f;
                sp14.z = 6250.0f;
                var_f28 = (sp14.z * sp14.z) + ((sp14.x * sp14.x) + (sp14.y * sp14.y));
                var_f29 = 1.0f / sqrtf(var_f28);
                sp14.x *= var_f29;
                sp14.y *= var_f29;
                sp14.z *= var_f29;
                var_f24 = 6000.0f / particle->maxCnt;
                for (var_r28 = 0; var_r28 < particle->maxCnt; var_r28++, var_r31++) {
                    var_f26 = 500.0 + ((var_f24 * var_r28) + ((0.25f * var_f24) * (1.52587890625e-05 * (float)(s32)(u16)frand())));
                    var_f25 = var_f26 / 6000.0f;
                    var_r31->accel.x = var_f26;
                    var_r31->pos.x = var_f26 * sp14.x;
                    var_r31->pos.y = 4000.0f + (var_f26 * sp14.y);
                    var_r31->pos.z = -6750.0f + (var_f26 * sp14.z);
                    var_r31->scale = (0.3f + (0.7f * (var_f25 * var_f25)))
                        * (sp54[var_r29->unk_02] * (0.699999988079071 + (0.30000001192092896 * (1.52587890625e-05 * (float)(s32)(u16)frand()))));
                    var_r31->color.r = (s32)(160.0 * (1.52587890625e-05 * (float)fn_1_64D4())) + 0x20;
                    var_r31->color.g = (s32)(96.0 * (1.52587890625e-05 * (float)fn_1_64D4())) + 0x20;
                    var_r31->color.b = (s32)(128.0 * (1.52587890625e-05 * (float)fn_1_64D4())) + 0x20;
                    var_r31->color.a
                        = ((1.0 - (0.4 * var_f25)) * (255.0f * sp44[var_r29->unk_02])) - (s32)(16.0 * (1.52587890625e-05 * (float)fn_1_64D4()));
                }
                var_r29->unk_04++;
            }
            else {
                var_r31->pos.x = 0.0f;
                var_r31->pos.y = 4000.0f;
                var_r31->pos.z = -6750.0f;
                var_r31->scale = 1000.0f;
            }
            break;
        case 1:
            sp38.x = sind(CRot.y) * cosd(CRot.x);
            sp38.y = -sind(CRot.x);
            sp38.z = cosd(CRot.y) * cosd(CRot.x);
            sp2C.x = -(Center.x + (1.25f * (sp38.x * CZoom)));
            sp2C.y = 4000.0f - (Center.y + (sp38.y * CZoom));
            sp2C.z = -6750.0f - (Center.z + (1.25f * (sp38.z * CZoom)));
            var_f29 = 1.0f / sqrtf((sp2C.z * sp2C.z) + ((sp2C.x * sp2C.x) + (sp2C.y * sp2C.y)));
            sp2C.x *= var_f29;
            sp2C.y *= var_f29;
            sp2C.z *= var_f29;
            var_f29 = -((-sp2C.z * -sp38.z) + ((-sp2C.x * -sp38.x) + (-sp2C.y * -sp38.y)));
            sp20.x = -sp38.x + (-2.0f * sp2C.x * var_f29);
            sp20.y = -sp38.y + (-2.0f * sp2C.y * var_f29);
            sp20.z = -sp38.z + (-2.0f * sp2C.z * var_f29);
            for (var_r31 = particle->data, var_r28 = 0; var_r28 < particle->maxCnt; var_r28++, var_r31++) {
                var_r31->pos.x = sp20.x * var_r31->accel.x;
                var_r31->pos.y = 4000.0f + (sp20.y * var_r31->accel.x);
                var_r31->pos.z = -6750.0f + (sp20.z * var_r31->accel.x);
            }
            break;
    }
    DCFlushRange(particle->data, particle->maxCnt * sizeof(HU3DPARTICLEDATA));
}

void fn_1_4A88(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix)
{
    float var_f31;
    HU3DPARTICLEDATA *var_r31;
    M425DllUnkStruct *var_r29;
    s32 var_r28;
    s16 var_r27;

    var_r27 = 0;
    var_r29 = particle->work;
    switch (var_r29->unk_04) {
        case 0:
            for (var_r31 = particle->data, var_r28 = 0; var_r28 < particle->maxCnt; var_r28++, var_r31++) {
                var_r31->time = var_r31->parManId = 0;
            }
            var_r29->unk_04++;
            break;
        case 1:
            for (var_r31 = particle->data, var_r28 = 0; var_r28 < particle->maxCnt; var_r28++, var_r31++) {
                if (var_r31->time != 0) {
                    var_r31->time--;
                }
                else {
                    if (var_r31->parManId == 0) {
                        var_f31 = 180.0 * (1.52587890625e-05 * (float)(s32)(u16)frand());
                        var_f31 = var_f31;
                        if ((s32)(4.0 * (1.52587890625e-05 * (float)fn_1_64D4())) != 0) {
                            var_r31->pos.x = 100.0 * (4.0 * (1.52587890625e-05 * (float)(s32)(u16)frand())) * cosd(var_f31);
                        }
                        else {
                            var_r31->pos.x = 100.0 * (2.0 * (1.52587890625e-05 * (float)(s32)(u16)frand())) * cosd(var_f31);
                        }
                        var_r31->pos.y = -10.0f;
                        var_r31->pos.z = -7000.0 + (100.0 * (40.0 * (1.52587890625e-05 * (float)(s32)(u16)frand())) * sind(var_f31));
                        var_r31->zRot = 1.5707964f;
                        var_r31->color.r = var_r31->color.g = var_r31->color.b = var_r31->color.a = 0xC0;
                        var_r31->color.b = 0xA0;
                        var_r31->scale = 0.0f;
                        var_r31->time = (s32)(90.0 * (1.52587890625e-05 * (float)fn_1_64D4()));
                        var_r31->parManId = 0x3C;
                        var_r31->color.r = 0xC0;
                        var_r31->color.g = 0xE0;
                        var_r31->color.b = 0xE0;
                        var_r31->vel.z = 0.01f * (0.05f * (3000.0f + -var_r31->pos.z));
                        var_r31->vel.z *= var_r31->vel.z;
                        var_r31->vel.z *= 0.125f;
                    }
                    var_r31->color.a = 248.0 * sind((var_r31->parManId * 3));
                    var_r31->scale = (30.0f * var_r31->vel.z) * sind((var_r31->parManId * 3));
                    var_r31->parManId--;
                }
            }
            if (particle->maxCnt == var_r27) {
                Hu3DModelAttrReset(var_r29->unk_00, HU3D_ATTR_PARTICLE_KILL);
                Hu3DModelKill(var_r29->unk_00);
                return;
            }
    }
    DCFlushRange(particle->data, particle->maxCnt * sizeof(HU3DPARTICLEDATA));
}

void fn_1_5044(s16 sp8)
{
    M425DllUnkStruct3 *var_r31;
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;
    HU3DMODEL *var_r27;
    void *var_r26;

    Vec2f spC[4] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
    var_r27 = &Hu3DData[sp8];
    var_r31 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M425DllUnkStruct3), MEMORY_DEFAULT_NUM);
    var_r27->hookData = var_r31;
    var_r31->unk_2A = 1;
    var_r31->unk_20.r = var_r31->unk_20.g = var_r31->unk_20.b = 0x40;
    var_r31->unk_20.a = 0xFF;
    var_r31->unk_24.a = var_r31->unk_24.g = var_r31->unk_24.b = 0xFF;
    var_r31->unk_24.r = var_r31->unk_24.b = 0;
    // maybe Mtx?
    var_r31->unk_14 = HuMemDirectMallocNum(HEAP_SYSTEM, var_r31->unk_2A * (4 * sizeof(Vec)), MEMORY_DEFAULT_NUM);
    var_r31->unk_14[0].x = -4500.0f;
    var_r31->unk_14[0].y = 0.0f;
    var_r31->unk_14[0].z = -7000.0f;
    var_r31->unk_14[1].x = 4500.0f;
    var_r31->unk_14[1].y = 0.0f;
    var_r31->unk_14[1].z = -7000.0f;
    var_r31->unk_14[2].x = 3000.0f;
    var_r31->unk_14[2].y = -200.0f;
    var_r31->unk_14[2].z = 0.0f;
    var_r31->unk_14[3].x = -3000.0f;
    var_r31->unk_14[3].y = -200.0f;
    var_r31->unk_14[3].z = 0.0f;
    var_r31->unk_18 = HuMemDirectMallocNum(HEAP_SYSTEM, var_r31->unk_2A * (4 * sizeof(GXColor)), MEMORY_DEFAULT_NUM);
    var_r31->unk_18[0].r = 0xFF;
    var_r31->unk_18[0].g = 0xFF;
    var_r31->unk_18[0].b = 0xFF;
    var_r31->unk_18[0].a = 0xFF;
    var_r31->unk_18[1].r = 0xFF;
    var_r31->unk_18[1].g = 0xFF;
    var_r31->unk_18[1].b = 0xFF;
    var_r31->unk_18[1].a = 0xFF;
    var_r31->unk_18[2].r = 0xFF;
    var_r31->unk_18[2].g = 0xFF;
    var_r31->unk_18[2].b = 0xFF;
    var_r31->unk_18[2].a = 0xFF;
    var_r31->unk_18[3].r = 0xFF;
    var_r31->unk_18[3].g = 0xFF;
    var_r31->unk_18[3].b = 0xFF;
    var_r31->unk_18[3].a = 0xFF;
    var_r31->unk_1C = HuMemDirectMallocNum(HEAP_SYSTEM, var_r31->unk_2A * sizeof(Vec), MEMORY_DEFAULT_NUM);
    var_r31->unk_1C->x = 0.0f;
    var_r31->unk_1C->y = 1.0f;
    var_r31->unk_1C->z = 0.0f;
    var_r31->unk_28 = 2;
    var_r31->unk_2C = HuMemDirectMallocNum(HEAP_SYSTEM, var_r31->unk_2A * (var_r31->unk_28 * sizeof(M425DllUnkStruct2)), MEMORY_DEFAULT_NUM);
    var_r31->unk_2C[0].unk_00 = HuSprAnimReadFile(0x380003);
    var_r31->unk_2C[0].unk_04 = 0;
    var_r31->unk_2C[1].unk_00 = HuSprAnimReadFile(0x380004);
    var_r31->unk_2C[1].unk_04 = 0;
    var_r31->unk_2C[1].unk_48 = 0x80;
    for (var_r30 = 0; var_r30 < (var_r31->unk_28 * var_r31->unk_2A); var_r30++) {
        MTXIdentity(var_r31->unk_2C[var_r30].unk_14);
        var_r31->unk_2C[var_r30].unk_08.x = var_r31->unk_2C[var_r30].unk_08.y = var_r31->unk_2C[var_r30].unk_08.z = 0.0f;
    }
    for (var_r30 = 0; var_r30 < var_r31->unk_28; var_r30++) {
        fn_1_573C(&var_r31->unk_2C[var_r30].unk_44, var_r31->unk_2A, spC);
    }
    var_r26 = HuMemDirectMallocNum(HEAP_SYSTEM, 0x20000, MEMORY_DEFAULT_NUM);
    var_r31->unk_10 = var_r26;
    DCFlushRange(var_r31->unk_10, 0x20000);
    GXBeginDisplayList(var_r26, 0x20000);
    GXBegin(GX_QUADS, GX_VTXFMT0, var_r31->unk_2A * 4);
    for (var_r30 = 0; var_r30 < var_r31->unk_2A; var_r30++) {
        for (var_r29 = 0; var_r29 < 4; var_r29++) {
            GXPosition1x16(var_r29 + (var_r30 * 4));
            GXColor1x16(var_r30);
            GXTexCoord1x16(var_r29 + (var_r30 * 4));
            for (var_r28 = 0; var_r28 < var_r31->unk_28; var_r28++) {
                GXNormal1x16(var_r29 + (var_r30 * 4));
            }
        }
    }
    GXEnd();
    var_r31->unk_0C = GXEndDisplayList();
}

void fn_1_5568(Vec **arg0, s16 arg1, Vec *arg2)
{
    Vec *var_r31;
    s32 var_r29;
    s32 var_r28;

    var_r31 = *arg0 = HuMemDirectMallocNum(HEAP_SYSTEM, arg1 * (4 * sizeof(Vec)), MEMORY_DEFAULT_NUM);
    for (var_r29 = 0; var_r29 < arg1; var_r29++) {
        for (var_r28 = 0; var_r28 < 4; var_r31++, arg2++, var_r28++) {
            var_r31->x = arg2->x;
            var_r31->y = arg2->y;
            var_r31->z = arg2->z;
        }
    }
}

void fn_1_5608(GXColor **arg0, s16 arg1, GXColor *arg2)
{
    GXColor *var_r31;
    s32 var_r29;
    s32 var_r28;

    var_r31 = *arg0 = HuMemDirectMallocNum(HEAP_SYSTEM, arg1 * (4 * sizeof(GXColor)), MEMORY_DEFAULT_NUM);
    for (var_r29 = 0; var_r29 < arg1; var_r29++) {
        for (var_r28 = 0; var_r28 < 4; var_r31++, arg2++, var_r28++) {
            var_r31->r = arg2->r;
            var_r31->g = arg2->g;
            var_r31->b = arg2->b;
            var_r31->a = arg2->a;
        }
    }
}

void fn_1_56B0(Vec **arg0, s16 arg1, Vec *arg2)
{
    Vec *var_r31;
    s32 var_r29;

    var_r31 = *arg0 = HuMemDirectMallocNum(HEAP_SYSTEM, arg1 * sizeof(Vec), MEMORY_DEFAULT_NUM);
    for (var_r29 = 0; var_r29 < arg1; var_r31++, arg2++, var_r29++) {
        var_r31->x = arg2->x;
        var_r31->y = arg2->y;
        var_r31->z = arg2->z;
    }
}

void fn_1_573C(Vec2f **arg0, s16 arg1, Vec2f *arg2)
{
    Vec2f *var_r31;
    s32 var_r29;
    s32 var_r28;

    var_r31 = *arg0 = HuMemDirectMallocNum(HEAP_SYSTEM, arg1 * (4 * sizeof(Vec2f)), MEMORY_DEFAULT_NUM);
    for (var_r29 = 0; var_r29 < arg1; var_r29++) {
        for (var_r28 = 0; var_r28 < 4; var_r31++, arg2++, var_r28++) {
            var_r31->x = arg2->x;
            var_r31->y = arg2->y;
        }
    }
}

void fn_1_57D4(HU3DMODEL *model, Mtx matrix)
{
    float var_f31;
    float var_f30;
    s32 var_r31;
    M425DllUnkStruct3 *var_r30;

    var_r30 = model->hookData;
    var_r30->unk_2C[1].unk_08.y -= 0.0005f;
    var_f31 = sind(lbl_1_bss_4);
    var_f30 = cosd(lbl_1_bss_4);
    for (var_r31 = 0; var_r31 < 1; var_r31++) {
        var_r30->unk_2C[var_r31].unk_44[0].x = 0.005f * var_f31 * (var_r31 != 0 ? 10.0f : -1.0f);
        var_r30->unk_2C[var_r31].unk_44[0].y = 0.005f * var_f30 * (var_r31 != 0 ? 1.0f : -1.0f);
        var_r30->unk_2C[var_r31].unk_44[1].x = 1.0f + (0.005f * var_f30 * (var_r31 != 0 ? 10.0f : -1.0f));
        var_r30->unk_2C[var_r31].unk_44[1].y = 0.005f * var_f31 * (var_r31 != 0 ? 1.0f : -1.0f);
        var_r30->unk_2C[var_r31].unk_44[2].x = 1.0f + (0.005f * var_f31 * (var_r31 != 0 ? 10.0f : -1.0f));
        var_r30->unk_2C[var_r31].unk_44[2].y = 1.0f + (0.005f * var_f30 * (var_r31 != 0 ? 1.0f : -1.0f));
        var_r30->unk_2C[var_r31].unk_44[3].x = 0.005f * var_f30 * (var_r31 != 0 ? 10.0f : -1.0f);
        var_r30->unk_2C[var_r31].unk_44[3].y = 1.0f + (0.005f * var_f31 * (var_r31 != 0 ? 1.0f : -1.0f));
    }
    lbl_1_bss_4 += 1.0f;
    fn_1_5C20(model, matrix);
}

void fn_1_5C20(HU3DMODEL *var_r27, Mtx sp8)
{
    Mtx sp5C;
    Mtx sp2C;
    GXColor sp26;
    s16 spC;
    GXTexMapID var_r29;
    M425DllUnkStruct3 *var_r31;
    s16 var_r30;
    s16 var_r28;
    s16 var_r26;
    s32 var_r25;
    s32 var_r24;
    s32 var_r23;

    var_r31 = var_r27->hookData;
    GXSetChanAmbColor(GX_COLOR0A0, var_r31->unk_20);
    GXSetChanMatColor(GX_COLOR0A0, var_r31->unk_24);
    GXLoadPosMtxImm(sp8, 0);
    MTXInverse(sp8, sp5C);
    MTXTranspose(sp5C, sp2C);
    GXLoadNrmMtxImm(sp2C, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZMode(1, GX_LEQUAL, 1);
    var_r30 = 0;
    var_r28 = 0;
    spC = 0;
    for (var_r29 = GX_TEXMAP0; var_r29 < var_r31->unk_28; var_r29++) {
        MTXRotRad(var_r31->unk_2C[var_r29].unk_14, 0x5A, 0.0f);
        mtxTransCat(
            var_r31->unk_2C[var_r29].unk_14, var_r31->unk_2C[var_r29].unk_08.x, var_r31->unk_2C[var_r29].unk_08.y, var_r31->unk_2C[var_r29].unk_08.z);
        switch (var_r31->unk_2C[var_r29].unk_04) {
            case 0:
                GXLoadTexMtxImm(var_r31->unk_2C[var_r29].unk_14, texMtxTbl[var_r28], GX_MTX2x4);
                var_r25 = texMtxTbl[var_r28];
                GXSetTexCoordGen2(var_r28, GX_TG_MTX2x4, var_r29 + 4, var_r25, GX_FALSE, 0x7D);
                GXSetTevOrder(var_r30, var_r28, var_r29, GX_COLOR0A0);
                if (var_r29 == GX_TEXMAP0) {
                    GXSetTevColorIn(var_r30, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
                    GXSetTevAlphaIn(var_r30, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
                }
                else {
                    sp26.a = var_r31->unk_2C[var_r29].unk_48;
                    GXSetTevColor(GX_TEVREG2, sp26);
                    GXSetTevColorIn(var_r30, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, GX_CC_TEXC);
                    GXSetTevAlphaIn(var_r30, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO);
                }
                GXSetTevColorOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                break;
            case 1:
                GXLoadTexMtxImm(var_r31->unk_2C[var_r29].unk_14, texMtxTbl[var_r28], GX_MTX2x4);
                var_r24 = texMtxTbl[var_r28];
                GXSetTexCoordGen2(var_r28, GX_TG_MTX2x4, var_r29 + 4, var_r24, GX_FALSE, 0x7D);
                GXSetTevOrder(var_r30, var_r28, var_r29, GX_COLOR0A0);
                GXSetTevColor(GX_TEVREG2, sp26);
                GXSetTevColorIn(var_r30, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXA, GX_CC_ZERO);
                GXSetTevAlphaIn(var_r30, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO);
                GXSetTevColorOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                break;
            case 2:
                sp26.a = 0xE0;
                GXSetTevColor(GX_TEVREG1, sp26);
                GXSetTexCoordGen2(var_r28 + 1, GX_TG_BUMP0, var_r28, 0x3C, GX_FALSE, 0x7D);
                GXSetTevOrder(var_r30, var_r28, var_r29, GX_COLOR0A0);
                GXSetTevColorIn(var_r30, GX_CC_ZERO, GX_CC_TEXC, GX_CC_A1, GX_CC_RASC);
                GXSetTevColorOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaIn(var_r30, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
                GXSetTevAlphaOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
                var_r30++;
                GXSetTevOrder(var_r30, var_r28 + 1, GX_TEXMAP0, GX_COLOR0A0);
                GXSetTevColorIn(var_r30, GX_CC_ZERO, GX_CC_TEXC, GX_CC_A1, GX_CC_CPREV);
                GXSetTevColorOp(var_r30, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaIn(var_r30, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
                GXSetTevAlphaOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
                break;
            case 3:
                var_r28--;
                GXLoadTexMtxImm(var_r31->unk_2C[var_r29].unk_14, texMtxTbl[var_r28], GX_MTX2x4);
                var_r23 = texMtxTbl[var_r28];
                GXSetTexCoordGen2(var_r28, GX_TG_MTX2x4, var_r29 + 4, var_r23, 0, 0x7D);
                GXSetTevOrder(var_r30, var_r28, var_r29, GX_COLOR0A0);
                GXSetTevColorIn(var_r30, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
                GXSetTevColorOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaIn(var_r30, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
                GXSetTevAlphaOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                var_r28++;
                break;
        }
        var_r30++;
        var_r28++;
        HuSprTexLoad(var_r31->unk_2C[var_r29].unk_00, 0, var_r29, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    }
    sp26.a = var_r31->unk_24.a;
    GXSetTevColor(GX_TEVREG0, sp26);
    GXSetTevOrder(var_r30, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(var_r30, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(var_r30, GX_CA_ZERO, GX_CA_APREV, GX_CA_A0, GX_CA_KONST);
    GXSetTevAlphaOp(var_r30, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    var_r30++;
    GXSetNumTevStages((s32)var_r30);
    GXSetNumTexGens((s32)var_r28);
    var_r26 = Hu3DLightSet(var_r27, &Hu3DCameraMtx, &Hu3DCameraMtxXPose, 0.0f);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, var_r26, GX_DF_CLAMP, GX_AF_SPOT);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSETARRAY(GX_VA_POS, var_r31->unk_14, var_r31->unk_2A * (4 * sizeof(Vec)), sizeof(Vec), TRUE);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSETARRAY(GX_VA_CLR0, var_r31->unk_18, var_r31->unk_2A * (4 * sizeof(GXColor)), sizeof(GXColor), TRUE);
    for (var_r29 = GX_TEXMAP0; var_r29 < (var_r31->unk_28 * var_r31->unk_2A); var_r29++) {
        GXSetVtxDesc(var_r29 + 0xD, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, var_r29 + 0xD, GX_TEX_ST, GX_F32, 0);
        GXSETARRAY(var_r29 + 0xD, var_r31->unk_2C[var_r29].unk_44, var_r31->unk_2A * (4 * sizeof(Vec2f)), sizeof(Vec2f), TRUE);
    }
    GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSETARRAY(GX_VA_NRM, var_r31->unk_1C, var_r31->unk_2A * (4 * sizeof(Vec)), sizeof(Vec), TRUE);
    GXCallDisplayList(var_r31->unk_10, var_r31->unk_0C);
}

u32 lbl_1_data_114 = 0x41C64E6D;

s32 fn_1_64D4(void)
{
    lbl_1_data_114 *= 0x41C64E6D;
    lbl_1_data_114 += 0x3039;
    return lbl_1_data_114 >> 0x10;
}

float fn_1_6528(float arg8, float arg9, float argA, float argB)
{
    float var_f31 = 1.0 - arg8;
    float var_f30 = (argB * (arg8 * arg8)) + ((arg9 * (var_f31 * var_f31)) + (2.0 * (argA * (var_f31 * arg8))));
    return var_f30;
}

void fn_1_65A0(float *arg0, float *arg1, float *arg2, float *arg3, float arg8)
{
    s32 var_r31;

    for (var_r31 = 0; var_r31 < 3; var_r31++) {
        *arg3++ = fn_1_6528(arg8, *arg0++, *arg1++, *arg2++);
    }
}

float fn_1_66BC(float arg8, float arg9, float argA, float argB)
{
    float var_f31 = 2.0 * ((arg8 * argB) + (((arg8 - 1.0) * arg9) + ((1.0 - (2.0 * arg8)) * argA)));
    return var_f31;
}

void fn_1_6734(float *arg0, float *arg1, float *arg2, float *arg3, float arg8)
{
    float spC[3];
    float var_f29;
    s32 var_r31;

    for (var_r31 = 0; var_r31 < 3; var_r31++) {
        spC[var_r31] = fn_1_66BC(arg8, *arg0++, *arg1++, *arg2++);
    }

    var_f29 = sqrtf((spC[2] * spC[2]) + ((spC[0] * spC[0]) + (spC[1] * spC[1])));
    if (var_f29) {
        var_f29 = 1.0 / var_f29;
        var_f29 = var_f29;
        for (var_r31 = 0; var_r31 < 3; var_r31++) {
            *arg3++ = var_f29 * spC[var_r31];
        }
        return;
    }
    *arg3++ = 0.0f;
    *arg3++ = 0.0f;
    *arg3++ = 1.0f;
}
