#include "ext_math.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/minigame_seq.h"
#include "game/memory.h"
#include "game/msm.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/thpmain.h"
#include "game/window.h"
#include "game/wipe.h"
#include "math.h"
#include <string.h>

#include "data_num/title.h"
#ifdef TARGET_PC
#include "REL/modeseldll.h"
#include "port/byteswap.h"
#include "port/settings.h"
#endif

#define HU_PAD_BTN_ALL (HuPadBtn[0] | HuPadBtn[1] | HuPadBtn[2] | HuPadBtn[3])
#define HU_PAD_BTNDOWN_ALL (HuPadBtnDown[0] | HuPadBtnDown[1] | HuPadBtnDown[2] | HuPadBtnDown[3])
#define HU_PAD_DSTK_ALL (HuPadDStkRep[0] | HuPadDStkRep[1] | HuPadDStkRep[2] | HuPadDStkRep[3])

SHARED_SYM extern int SystemInitF;

static OMOBJ *debugOutView;
HUPROCESS *objman;
Vec debugCamRot[2];
Vec debugCamPos[2];
float debugCamZoom[2];

Vec lbl_1_bss_10;

static s16 demoWinId;

static s16 titleMdlId[3];
static s16 bootGrpId;

/* Randomized playable character carousel for the 8 present-holding title slots */
#define TITLE_CHAR_SLOTS 8
#define TITLE_CHAR_GROUPS 19

/* Present anchor modes for custom personality poses */
#define PRES_MODE_BODY    0 /* offset in character-facing local space */
#define PRES_MODE_RHAND   1 /* anchored to itemhook-r + local offset */
#define PRES_MODE_LHAND   2 /* anchored to itemhook-l + local offset */
#define PRES_MODE_MIDHAND 3 /* centered between itemhook-l & itemhook-r + local offset */

typedef struct TitleCharEntry_s {
    u8 group;
    s8 vanillaSlot; /* 0..7 = keep native TITLE_CHAR_HSF sculpted pose, -1 = custom model + pose */
    char *mdlFile;
    char *motFile;
    s16 motIdx;
    s16 ovlMotIdx;
    float poseFrac; /* 0.0..1.0 keyframe along motIdx (frozen figurine pose matching vanilla) */
    float yOfs;
    float rotX;
    float rotYOfs;
    float rotZ;
    u8 presMode;
    float presOfsX;
    float presOfsY;
    float presOfsZ;
    float presRotX;
    float presRotY;
    float presRotZ;
    float presScale;
} TITLE_CHAR_ENTRY;

static const TITLE_CHAR_ENTRY titleCharPool[] = {
    /* 8 Original MP4 Heroes: keep their authentic Nintendo sculpted poses & presents in TITLE_CHAR_HSF */
    { 0,  0, NULL, NULL, 0, -1, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, PRES_MODE_BODY, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f },
    { 1,  1, NULL, NULL, 0, -1, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, PRES_MODE_BODY, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f },
    { 2,  2, NULL, NULL, 0, -1, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, PRES_MODE_BODY, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f },
    { 3,  3, NULL, NULL, 0, -1, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, PRES_MODE_BODY, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f },
    { 4,  4, NULL, NULL, 0, -1, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, PRES_MODE_BODY, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f },
    { 5,  5, NULL, NULL, 0, -1, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, PRES_MODE_BODY, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f },
    { 6,  6, NULL, NULL, 0, -1, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, PRES_MODE_BODY, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f },
    { 7,  7, NULL, NULL, 0, -1, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, PRES_MODE_BODY, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f },

    /* 8 N64 Hero Skins: classic heroic/playful poses with personality-matched present placements */
    /* Mario N64: triumphant victory cheer, present proudly in front-right */
    { 0, -1, "data/marion64mdl0.bin",   "data/marion64mot.bin",   23, -1, 0.90f, -20.0f,  4.0f,  14.0f,  0.0f, PRES_MODE_BODY,    26.0f,  26.0f, 36.0f,  14.0f,  16.0f,  -8.0f, 15.0f },
    /* Luigi N64: energetic mid-jump float, clutching present enthusiastically */
    { 1, -1, "data/luigin64mdl0.bin",   "data/luigin64mot.bin",    5, -1, 0.55f, -22.0f,  8.0f, -16.0f, -5.0f, PRES_MODE_BODY,   -20.0f,  34.0f, 38.0f,  12.0f, -12.0f,   8.0f, 15.0f },
    /* Peach N64: graceful victory pose, present poised neatly at her side */
    { 2, -1, "data/peachn64mdl0.bin",   "data/peachn64mot.bin",   23, -1, 0.90f, -30.0f,  0.0f,  26.0f,  0.0f, PRES_MODE_BODY,   -32.0f,  34.0f, 28.0f,  10.0f,  20.0f,   6.0f, 14.5f },
    /* Yoshi N64: joyful leap cheer, present held happily below his grin */
    { 3, -1, "data/yoshin64mdl0.bin",   "data/yoshin64mot.bin",   72, -1, 0.55f, -20.0f, 10.0f,  20.0f,  6.0f, PRES_MODE_BODY,     0.0f,  24.0f, 44.0f,  18.0f,  12.0f,  -4.0f, 14.5f },
    /* Wario N64: boastful victory stance, present tucked confidently at his hip */
    { 4, -1, "data/warion64mdl0.bin",   "data/warion64mot.bin",   23, -1, 0.88f, -18.0f,  0.0f, -26.0f,  0.0f, PRES_MODE_BODY,    36.0f,  22.0f, 32.0f,  14.0f, -20.0f,  -8.0f, 15.5f },
    /* DK N64: mighty arms-up hoist, holding present high overhead */
    { 5, -1, "data/donkeyn64mdl0.bin",  "data/donkeyn64mot.bin",  92, -1, 0.72f, -44.0f,  0.0f,  14.0f, -4.0f, PRES_MODE_BODY,    -8.0f, 186.0f, 24.0f,  18.0f,   8.0f,  10.0f, 17.5f },
    /* Daisy N64: upbeat sassy victory cheer, present held out cleanly at her side */
    { 6, -1, "data/daisyn64mdl0.bin",   "data/daisyn64mot.bin",   23, -1, 0.90f, -30.0f,  0.0f, -22.0f,  0.0f, PRES_MODE_BODY,    32.0f,  32.0f, 28.0f,  12.0f, -18.0f,  -6.0f, 14.5f },
    /* Waluigi N64: theatrical angled victory pose, present held high-side */
    { 7, -1, "data/waluigin64mdl0.bin", "data/waluigin64mot.bin", 23, -1, 0.90f, -36.0f,  4.0f,  28.0f,  0.0f, PRES_MODE_RHAND,    6.0f, -18.0f, 14.0f,  16.0f,  18.0f,  10.0f, 15.0f },

    /* Guests, Colors, N64 Guest Skins & Bonus Characters */
    /* Toad & Toad N64: joyful bouncy cheer, hoisting a cute present proudly overhead */
    { 8, -1, "data/toadmdl0.bin",       "data/toadmot.bin",       92, -1, 0.72f, -16.0f,  0.0f,  10.0f,  0.0f, PRES_MODE_BODY,     0.0f, 118.0f, 14.0f,  12.0f,   8.0f,  -6.0f, 13.5f },
    { 8, -1, "data/toadn64mdl0.bin",    "data/toadn64mot.bin",    92, -1, 0.72f, -16.0f,  0.0f, -10.0f,  0.0f, PRES_MODE_BODY,     0.0f, 122.0f, 14.0f,  12.0f,  -8.0f,   6.0f, 13.5f },
    /* Toadette: bubbly victory twirl/cheer, cute present perched to her right */
    { 9, -1, "data/toadettemdl0.bin",   "data/toadettemot.bin",   23, -1, 0.90f, -16.0f,  0.0f, -16.0f,  4.0f, PRES_MODE_BODY,    34.0f,  22.0f, 26.0f,  14.0f, -14.0f,  -8.0f, 13.5f },
    /* Boo & Boo N64: mischievous spooky-playful tilted hover, cradling present low in front */
    {10, -1, "data/boomdl0.bin",        "data/boomot.bin",        23, -1, 0.85f,   4.0f, 10.0f, -18.0f, 10.0f, PRES_MODE_BODY,     0.0f,  -6.0f, 44.0f,  16.0f, -12.0f,   8.0f, 13.5f },
    {10, -1, "data/boon64mdl0.bin",     "data/boon64mot.bin",     23, -1, 0.85f,   4.0f, 10.0f,  18.0f,-10.0f, PRES_MODE_BODY,     0.0f,  -6.0f, 44.0f,  16.0f,  12.0f,  -8.0f, 13.5f },
    /* Birdo: glamorous diva victory pose, present showcased stylishly at her side */
    {11, -1, "data/birdomdl0.bin",      "data/birdomot.bin",      23, -1, 0.90f, -26.0f,  0.0f,  22.0f,  0.0f, PRES_MODE_BODY,   -34.0f,  28.0f, 34.0f,  12.0f,  18.0f,   8.0f, 14.5f },
    /* Dry Bones: quirky rattled cheer, playful tilt with present clutched to his side */
    {12, -1, "data/drybonesmdl0.bin",   "data/drybonesmot.bin",   72, -1, 0.55f, -14.0f,  6.0f, -18.0f, -6.0f, PRES_MODE_BODY,   -32.0f,  22.0f, 30.0f,  14.0f, -14.0f,   8.0f, 14.0f },
    /* Koopa Troopa (MP4 & N64): friendly upbeat cheer, present held cleanly at waist */
    {13, -1, "data/koopamdl0.bin",      "data/drybonesmot.bin",   23, -1, 0.88f, -14.0f,  0.0f,  16.0f,  0.0f, PRES_MODE_BODY,    30.0f,  20.0f, 30.0f,  14.0f,  12.0f,  -6.0f, 14.0f },
    {13, -1, "data/koopan64mdl0.bin",   "data/koopan64mot.bin",   23, -1, 0.88f, -14.0f,  0.0f, -16.0f,  0.0f, PRES_MODE_BODY,   -30.0f,  20.0f, 30.0f,  14.0f, -12.0f,   6.0f, 14.0f },
    /* Koopa Kid (all 4 colors + N64): cheeky mischievous rascal hoisting present high on one side */
    {14, -1, "data/koopakidmdl0.bin",   "data/koopakidmot.bin",   23, -1, 0.85f, -14.0f,  4.0f, -18.0f, -6.0f, PRES_MODE_RHAND,    4.0f, -14.0f, 14.0f,  16.0f, -18.0f,  12.0f, 13.5f },
    {14, -1, "data/koopakidrmdl0.bin",  "data/koopakidmot.bin",   23, -1, 0.85f, -14.0f,  4.0f, -18.0f, -6.0f, PRES_MODE_RHAND,    4.0f, -14.0f, 14.0f,  16.0f, -18.0f,  12.0f, 13.5f },
    {14, -1, "data/koopakidgmdl0.bin",  "data/koopakidmot.bin",   23, -1, 0.85f, -14.0f,  4.0f,  18.0f,  6.0f, PRES_MODE_LHAND,   -4.0f, -14.0f, 14.0f,  16.0f,  18.0f, -12.0f, 13.5f },
    {14, -1, "data/koopakidbmdl0.bin",  "data/koopakidmot.bin",   23, -1, 0.85f, -14.0f,  4.0f,  18.0f,  6.0f, PRES_MODE_LHAND,   -4.0f, -14.0f, 14.0f,  16.0f,  18.0f, -12.0f, 13.5f },
    {14, -1, "data/koopakidn64mdl0.bin","data/koopakidn64mot.bin",23, -1, 0.85f, -14.0f,  4.0f, -18.0f, -6.0f, PRES_MODE_RHAND,    4.0f, -14.0f, 14.0f,  16.0f, -18.0f,  12.0f, 13.5f },
    /* Bowser & Bowser N64: intimidating King of the Koopas hoisting a big present overhead */
    {15, -1, "data/bowsermdl0.bin",     "data/bowsermot.bin",     92, -1, 0.72f, -40.0f,  0.0f, -14.0f,  0.0f, PRES_MODE_BODY,    12.0f, 178.0f, 22.0f,  16.0f, -14.0f,  -8.0f, 17.5f },
    {15, -1, "data/bowsern64mdl0.bin",  "data/bowsern64mot.bin",  92, -1, 0.72f, -40.0f,  0.0f,  14.0f,  0.0f, PRES_MODE_BODY,   -12.0f, 184.0f, 22.0f,  16.0f,  14.0f,   8.0f, 17.5f },
    /* Lancelot: stoic, noble armored knight stance, present held coolly at his side */
    {16, -1, "data/lancelotmdl0.bin",   "data/lancelotmot.bin",    0, -1, 0.30f, -24.0f,  0.0f,  24.0f,  0.0f, PRES_MODE_BODY,    36.0f,  34.0f, 22.0f,  10.0f,  20.0f,  -6.0f, 14.5f },
    /* Shadow: edgy, cool stoic 3/4 stance, present tucked effortlessly by his side */
    {17, -1, "data/shadowmdl0.bin",     "data/lancelotmot.bin",   23, -1, 0.90f, -24.0f,  0.0f, -26.0f,  0.0f, PRES_MODE_BODY,   -36.0f,  32.0f, 22.0f,  10.0f, -22.0f,   6.0f, 14.0f },
    /* Pangoro: tough powerhouse brawler hoisting a hefty present effortlessly overhead */
    {18, -1, "data/pangoromdl0.bin",    "data/pangoromot.bin",    92, -1, 0.72f, -42.0f,  0.0f,  16.0f,  0.0f, PRES_MODE_BODY,    -8.0f, 196.0f, 20.0f,  16.0f,  12.0f,   8.0f, 17.0f },
};

static char *titleSlotNames[TITLE_CHAR_SLOTS] = {
    "mario", "luigi", "Peach", "yoshi", "wario", "Donki", "Daisy", "Waluigi"
};

static HSFOBJECT *titleSlotObj[TITLE_CHAR_SLOTS];
static HSFOBJECT *titlePresentRoot[TITLE_CHAR_SLOTS];
static BOOL titleOrigSaved = FALSE;
static HuVecF titleOrigSlotRot[TITLE_CHAR_SLOTS];
static HuVecF titleOrigPresPos[TITLE_CHAR_SLOTS];
static HuVecF titleOrigPresRot[TITLE_CHAR_SLOTS];
static HuVecF titleOrigPresScl[TITLE_CHAR_SLOTS];
static s16 titleCharMdl[TITLE_CHAR_SLOTS] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static s16 titleCharMotIdle[TITLE_CHAR_SLOTS] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static s16 titleCharMotHold[TITLE_CHAR_SLOTS] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static const TITLE_CHAR_ENTRY *titleSlotEnt[TITLE_CHAR_SLOTS];
static OMOBJ *titleCharObj = NULL;
static BOOL titleCharsReady = FALSE;
static s32 titleWelcomeHnd = -1;
static u32 titleRngState = 0;
static u32 titleSpinCount = 0;

static void BootTitleCharsKill(void);
static void BootTitleCharsSetup(BOOL startHidden);
static void BootTitleCharsShow(BOOL show);
static void BootTitleCharsSync(void);
static void BootTitleCharsUpdate(OMOBJ *obj);

s16 lbl_1_bss_4;
#if VERSION_PAL || defined(TARGET_PC)
static BOOL initLanguageF;
#endif
s32 debugCamOnF;

void BootExec(void);
static void UpdateDemoMess(void);
#if VERSION_NTSC
void BootProgExec(void);
#endif
void BootTitleCreate(void);
BOOL BootTitleExec(void);

void *NintendoDataDecode(void);

void ObjectSetup(void)
{
    OMOVLHIS *history;
    OSReport("******* Boot ObjectSetup *********\n");
    objman = omInitObjMan(50, 8192);
    debugCamRot[0].x = -67;
    debugCamRot[0].y = 40;
    debugCamRot[0].z = 0;
    debugCamPos[0].x = 260;
    debugCamPos[0].y = -103;
    debugCamPos[0].z = -18;
    debugCamZoom[0] = 2885;
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 30, 20, 15000, 1.2);
    Hu3DCameraViewportSet(1, 0, 0, 640, 480, 0, 1);
    HuPrcCreate(BootExec, 100, 12288, 0);
    Hu3DBGColorSet(0, 0, 0);
    history = omOvlHisGet(0);
    omOvlHisChg(0, history->ovl, 1, history->stat);
    #if VERSION_PAL || defined(TARGET_PC)
    if(SystemInitF == FALSE) {
        initLanguageF = FALSE;
    } else {
        initLanguageF = TRUE;
    }
    #endif
}

#if VERSION_PAL || defined(TARGET_PC)
s32 LanguageBootGet(void);
BOOL LanguageMenuExec(void);
#endif

#ifdef TARGET_PC
static void BootInitForSkippedSequence(void)
{
    if (!SystemInitF) {
        void *group_samp;
        CharInit();
        HuWindowInit();
        MGSeqInit();
        HuWinInit(1);
        group_samp = HuMemDirectMalloc(HEAP_MODEL, msmSysGetSampSize(0));
        if (group_samp) {
            msmSysLoadGroup(0, group_samp, 0);
            HuMemDirectFree(group_samp);
        }
        HuAudSndGrpSetSet(0);
        HuAudMp3BoardBankSet(901);
        SystemInitF = 1;
    }
}
#endif

void BootExec(void)
{
    ANIMDATA *data;
    s16 group;
    s16 sprite_nintendo;
    s16 sprite_hudson;
    s16 i;
    OSTick tick_prev;
    HUPROCESS *curr = HuPrcCurrentGet();
#ifdef TARGET_PC
    if (partyboard_version_is_pal()) {
        if (SystemInitF == FALSE) {
            GwLanguage = LanguageBootGet();
            if (GwLanguage == -1) {
                if (LanguageMenuExec()) {
                    SystemInitF = TRUE;
                }
            } else {
                GWLanguageSet(GwLanguage);
            }
        }
    }
#else
    #if VERSION_NTSC
    if (omovlevtno == 0) {
        BootProgExec();
    }
    #elif VERSION_PAL
    if(SystemInitF == FALSE) {
        GwLanguage = LanguageBootGet();
        if(GwLanguage == -1) {
            if(LanguageMenuExec()) {
                SystemInitF = TRUE;
            }
        } else {
            GWLanguageSet(GwLanguage);
        }
    }
    #endif
#endif
#ifdef TARGET_PC
    if (omovlevtno == 0 && partyboard_settings_skipBootSequence()) {
        for (i = 0; i < 4; i++) {
            GWPlayerCfg[i].pad_idx = i;
        }
        BootInitForSkippedSequence();
        omOvlCallEx(DLL_modeseldll, 1, MODESEL_EVENT_SKIP_BOOT, 0);
        for (i = 0; i < 4; i++) {
            GWPlayerCfg[i].character = -1;
        }
        HuPrcEnd();
        do {
            HuPrcVSleep();
        } while (1);
    }
#endif
    group = HuSprGrpCreate(2);
    data = HuSprAnimRead(NintendoDataDecode());
    sprite_nintendo = HuSprCreate(data, 0, 0);
    HuSprGrpMemberSet(group, 0, sprite_nintendo);
    HuSprPosSet(group, 0, 288, 240);
    HuSprAttrSet(group, 0, HUSPR_ATTR_DISPOFF);
    if (omovlevtno != 0) {
        HuAudSndGrpSetSet(0);
        HuAudMp3BoardBankSet(901);
        data = HuSprAnimReadFile(TITLE_ANM_VER_ADJUSTED(TITLE_HUDSON_ANM));
        sprite_hudson = HuSprCreate(data, 0, 0);
        HuSprGrpMemberSet(group, 1, sprite_hudson);
        HuSprPosSet(group, 1, 288, 240);
        HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
        HuWinInit(1);
        BootTitleCreate();
        SystemInitF = 1;
    }
    else {
        s16 group_thp;
        BOOL skip_wait;
        float win_size[2];
        s16 sprite_thp;
        for (i = 0; i < 4; i++) {
            GWPlayerCfg[i].pad_idx = i;
        }
        #if VERSION_PAL
        if(SystemInitF) {
            data = HuSprAnimReadFile(TITLE_ANM_VER_ADJUSTED(TITLE_HUDSON_ANM));
            sprite_hudson = HuSprCreate(data, 0, 0);
            HuSprGrpMemberSet(group, 1, sprite_hudson);
            HuSprPosSet(group, 1, 288, 240);
            HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
            HuAudSndGrpSetSet(0);
            BootTitleCreate();
            HuWinInit(1);
        }
        #endif
    repeat:
        HuSprAttrReset(group, 0, HUSPR_ATTR_DISPOFF);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        WipeColorSet(255, 255, 255);
        if (!SystemInitF) {
            tick_prev = OSGetTick();
            CharInit();
            HuWindowInit();
            MGSeqInit();
            HuWinInit(1);
            BootTitleCreate();
            data = HuSprAnimReadFile(TITLE_ANM_VER_ADJUSTED(TITLE_HUDSON_ANM));
            sprite_hudson = HuSprCreate(data, 0, 0);
            HuSprGrpMemberSet(group, 1, sprite_hudson);
            HuSprPosSet(group, 1, 288, 240);
            HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
            while (OSTicksToMilliseconds(OSGetTick() - tick_prev) < 3000) {
                HuPrcVSleep();
            }
        }
        else {
            for (i = 0; i < 180; i++) {
#ifdef TARGET_PC
                if (partyboard_version_is_ntsc()) {
                    if (HuPadBtnDown[0] & (PAD_BUTTON_START | PAD_BUTTON_A)) {
                        break;
                    }
                } else {
                    if (initLanguageF && (HuPadBtnDown[0] & (PAD_BUTTON_START | PAD_BUTTON_A))) {
                        break;
                    }
                }
#else
                #if VERSION_NTSC
                if (HuPadBtnDown[0] & (PAD_BUTTON_START | PAD_BUTTON_A)) {
                    break;
                }
                #else
                if (initLanguageF && (HuPadBtnDown[0] & (PAD_BUTTON_START | PAD_BUTTON_A))) {
                    break;
                } 
                #endif
#endif
                HuPrcVSleep();
            }
        }
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        HuSprAttrSet(group, 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(group, 1, HUSPR_ATTR_DISPOFF);
        HuPrcSleep(60);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        if (!SystemInitF) {
            void *group_samp;
            tick_prev = OSGetTick();
            group_samp = HuMemDirectMalloc(HEAP_MODEL, msmSysGetSampSize(0));
            if (group_samp) {
                msmSysLoadGroup(0, group_samp, 0);
                HuMemDirectFree(group_samp);
            }
            while (OSTicksToMilliseconds(OSGetTick() - tick_prev) < 3000) {
                HuPrcVSleep();
            }
        }
        else {
            for (i = 0; i < 180; i++) {
#ifdef TARGET_PC
                if (partyboard_version_is_ntsc()) {
                    if (HuPadBtnDown[0] & (PAD_BUTTON_START | PAD_BUTTON_A)) {
                        break;
                    }
                } else {
                    if (initLanguageF && (HuPadBtnDown[0] & (PAD_BUTTON_START | PAD_BUTTON_A))) {
                        break;
                    }
                }
#else
                #if VERSION_NTSC
                if (HuPadBtnDown[0] & (PAD_BUTTON_START | PAD_BUTTON_A)) {
                    break;
                }
                #else
                if (initLanguageF && (HuPadBtnDown[0] & (PAD_BUTTON_START | PAD_BUTTON_A))) {
                    break;
                } 
                #endif
#endif
                HuPrcVSleep();
            }
        }
        #if VERSION_PAL || defined(TARGET_PC)
        initLanguageF = TRUE;
        #endif
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        tick_prev = OSGetTick();
        if (!SystemInitF) {
            HuAudSndGrpSetSet(0);
            HuAudMp3BoardBankSet(901);
            SystemInitF = 1;
        }
        while (OSTicksToMilliseconds(OSGetTick() - tick_prev) < 1000) {
            HuPrcVSleep();
        }
        HuSprAttrSet(group, 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
        group_thp = HuSprGrpCreate(1);
#ifndef TARGET_PC
        sprite_thp = HuTHPSprCreateVol("movie/opmov_a00.thp", 0, 100, 122);
        HuSprGrpMemberSet(group_thp, 0, sprite_thp);
        HuSprPosSet(group_thp, 0, 288, 240);
        HuWinMesMaxSizeBetGet(win_size, MAKE_MESSID(54, 0), MAKE_MESSID(54, 4));
        demoWinId = HuWinCreate(-10000, 448 - win_size[1], win_size[0], win_size[1], 0);
        HuWinMesSpeedSet(demoWinId, 0);
        HuWinBGTPLvlSet(demoWinId, 0);
        HuWinPriSet(demoWinId, 10);
        HuWinAttrSet(demoWinId, 0x800);
        HuPrcSleep(5);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 10);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        skip_wait = FALSE;
        while (!HuTHPEndCheck()) {
            UpdateDemoMess();
            if (HuPadBtnDown[0] & (PAD_BUTTON_START | PAD_BUTTON_A)) {
                skip_wait = TRUE;
                break;
            }
            HuPrcVSleep();
        }
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        HuWinKill(demoWinId);
        HuTHPClose();
        HuPrcVSleep();
#else
        skip_wait = TRUE;
#endif
        HuSprGrpKill(group_thp);
        if (!skip_wait) {
            HuPrcSleep(60);
        }
        skip_wait = FALSE;
    }
    if (!BootTitleExec()) {
        BootTitleCharsSetup(TRUE);
        HuPrcSleep(30);
        goto repeat;
    }
    WipeColorSet(255, 255, 255);
    /* Play "Welcome to Mario Party!" over the title music without fading out the voice clip;
       only fade out the background title music as we transition into Mode Select. */
    HuPrcSleep(45);
    HuAudSStreamAllFadeOut(1500);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    HuPrcVSleep();
    if (omSysExitReq) {
        omOvlReturnEx(1, 1);
    }
    else {
        omOvlCallEx(DLL_modeseldll, 1, 0, 0);
    }
    for (i = 0; i < 4; i++) {
        GWPlayerCfg[i].character = -1;
    }
    HuPrcEnd();
    do {
        HuPrcVSleep();
    } while (1);
}

static s16 demoMessTimeTbl[] = {
    1686,
    1785,
    1850,
    1936,
    1993,
    2097,
    2135,
    2245,
    2258,
    2320,
    -1,
    -1,
};

static void UpdateDemoMess(void)
{
    int frame = HuTHPFrameGet();
    int i;
    for (i = 0; demoMessTimeTbl[i * 2] != -1; i++) {
        if (frame == demoMessTimeTbl[i * 2]) {
            HuWinMesSet(demoWinId, MAKE_MESSID(54, i));
        }
        if (frame == demoMessTimeTbl[(i * 2) + 1]) {
            HuWinHomeClear(demoWinId);
        }
    }
}

#if VERSION_NTSC

static u16 progPosTbl[] = { 236, 313, 353, 313 };

void BootProgExec(void)
{
#ifdef TARGET_PC
    return;
#else
    s16 i;
    s16 option;
    s16 group;
    s16 sprite;
    ANIMDATA *data;
    option = 0;
    if (OSGetResetCode() != OS_RESET_RESTART) {
        return;
    }
    if (VIGetDTVStatus() != VI_NON_INTERLACE) {
        OSSetProgressiveMode(OS_PROGRESSIVE_MODE_OFF);
        return;
    }
    if (OSGetProgressiveMode() == OS_PROGRESSIVE_MODE_OFF && !(HU_PAD_BTN_ALL & PAD_BUTTON_B)) {
        return;
    }
    if (OSGetProgressiveMode() == OS_PROGRESSIVE_MODE_ON) {
        VIConfigure(&GXNtsc480IntDf);
        VIFlush();
    }
    group = HuSprGrpCreate(3);
    data = HuSprAnimReadFile(TITLE_PROGRESSIVE_CHOOSE_ANM);
    sprite = HuSprCreate(data, 0, 0);
    HuSprGrpMemberSet(group, 0, sprite);
    HuSprPosSet(group, 0, 288, 240);
    data = HuSprAnimReadFile(TITLE_PROGRESSIVE_CURSOR_ON_ANM);
    sprite = HuSprCreate(data, 0, 0);
    HuSprGrpMemberSet(group, 1, sprite);
    HuSprPosSet(group, 1, progPosTbl[option * 2], progPosTbl[(option * 2) + 1]);
    data = HuSprAnimReadFile(TITLE_PROGRESSIVE_CURSOR_OFF_ANM);
    sprite = HuSprCreate(data, 0, 0);
    HuSprGrpMemberSet(group, 2, sprite);
    HuSprPosSet(group, 2, progPosTbl[option * 2], progPosTbl[(option * 2) + 1]);
    HuSprAttrSet(group, 2, HUSPR_ATTR_DISPOFF);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    for (i = 0; i < 600; i++) {
        if (HU_PAD_DSTK_ALL & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
            option ^= 1;
            HuSprPosSet(group, 1, progPosTbl[option * 2], progPosTbl[(option * 2) + 1]);
            i = 0;
        }
        if (HU_PAD_BTNDOWN_ALL & PAD_BUTTON_A) {
            HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
            HuSprPosSet(group, 2, progPosTbl[option * 2], progPosTbl[(option * 2) + 1]);
            HuSprAttrReset(group, 2, HUSPR_ATTR_DISPOFF);
            break;
        }
        HuPrcVSleep();
    }
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    if (!option) {
        OSSetProgressiveMode(OS_PROGRESSIVE_MODE_ON);
        VIConfigure(&GXNtsc480Prog);
        VIFlush();
        HuPrcSleep(100);
    }
    else {
        OSSetProgressiveMode(OS_PROGRESSIVE_MODE_OFF);
    }
    HuSprGrpKill(group);
    group = HuSprGrpCreate(1);
    if (!option) {
        data = HuSprAnimReadFile(TITLE_PROGRESSIVE_ON_ANM);
    }
    else {
        data = HuSprAnimReadFile(TITLE_PROGRESSIVE_OFF_ANM);
    }
    sprite = HuSprCreate(data, 0, 0);
    HuSprGrpMemberSet(group, 0, sprite);
    HuSprPosSet(group, 0, 288, 240);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    HuPrcSleep(60);
    for (i = 0; i < 180; i++) {
        if (HU_PAD_BTNDOWN_ALL & PAD_BUTTON_A) {
            break;
        }
        HuPrcVSleep();
    }
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    HuSprGrpKill(group);
    HuPrcSleep(30);
#endif
}

#endif

static u16 debugCamTbl[] = { 1, 2 };

void DebugCamOutView(OMOBJ *obj)
{
    s16 i;
    for (i = 0; i < 1; i++) {
        Vec pos, target, up;
        float x, y, z;

        x = debugCamRot[i].x;
        y = debugCamRot[i].y;
        z = debugCamRot[i].z;

        pos.x = (((sind(y) * cosd(x)) * debugCamZoom[i]) + debugCamPos[i].x);
        pos.y = (-sind(x) * debugCamZoom[i]) + debugCamPos[i].y;
        pos.z = ((cosd(y) * cosd(x)) * debugCamZoom[i]) + debugCamPos[i].z;
        target.x = debugCamPos[i].x;
        target.y = debugCamPos[i].y;
        target.z = debugCamPos[i].z;
        up.x = sind(y) * sind(x);
        up.y = cosd(x);
        up.z = cosd(y) * sind(x);
        Hu3DCameraPosSet(debugCamTbl[i], pos.x, pos.y, pos.z, up.x, up.y, up.z, target.x, target.y, target.z);
    }
}

void DebugCamUpdate(OMOBJ *obj)
{
    Vec pos;
    Vec offset;
    Vec dir;
    Vec y_offset;

    f32 z_rot;
    s8 stick_pos;
    
    #if VERSION_NTSC
    if ((HuPadBtnDown[0] & 0x800)) {
        debugCamOnF = (debugCamOnF) ? 0 : 1;
    }
    #endif
    if (debugCamOnF != 0) {
        debugCamRot[0].y += 0.1f * HuPadStkX[0];
        debugCamRot[0].x += 0.1f * HuPadStkY[0];
        debugCamZoom[0] += HuPadTrigL[0] / 2;
        debugCamZoom[0] -= HuPadTrigR[0] / 2;
        if (debugCamZoom[0] < 100.0f) {
            debugCamZoom[0] = 100.0f;
        }
        pos.x = debugCamPos[0].x + (debugCamZoom[0] * (sind(debugCamRot[0].y) * cosd(debugCamRot[0].x)));
        pos.y = (debugCamPos[0].y + (debugCamZoom[0] * -sind(debugCamRot[0].x)));
        pos.z = (debugCamPos[0].z + (debugCamZoom[0] * (cosd(debugCamRot[0].y) * cosd(debugCamRot[0].x))));
        offset.x = debugCamPos[0].x - pos.x;
        offset.y = debugCamPos[0].y - pos.y;
        offset.z = debugCamPos[0].z - pos.z;
        dir.x = (sind(debugCamRot[0].y) * sind(debugCamRot[0].x));
        dir.y = cosd(debugCamRot[0].x);
        dir.z = (cosd(debugCamRot[0].y) * sind(debugCamRot[0].x));
        z_rot = debugCamRot[0].z;
        y_offset.x = dir.x * (offset.x * offset.x + (1.0f - offset.x * offset.x) * cosd(z_rot))
            + dir.y * (offset.x * offset.y * (1.0f - cosd(z_rot)) - offset.z * sind(z_rot))
            + dir.z * (offset.x * offset.z * (1.0f - cosd(z_rot)) + offset.y * sind(z_rot));

        y_offset.y = dir.y * (offset.y * offset.y + (1.0f - offset.y * offset.y) * cosd(z_rot))
            + dir.x * (offset.x * offset.y * (1.0f - cosd(z_rot)) + offset.z * sind(z_rot))
            + dir.z * (offset.y * offset.z * (1.0f - cosd(z_rot)) - offset.x * sind(z_rot));

        y_offset.z = dir.z * (offset.z * offset.z + (1.0f - offset.z * offset.z) * cosd(z_rot))
            + (dir.x * (offset.x * offset.z * (1.0 - cosd(z_rot)) - offset.y * sind(z_rot))
                + dir.y * (offset.y * offset.z * (1.0 - cosd(z_rot)) + offset.x * sind(z_rot)));

        VECCrossProduct(&dir, &offset, &offset);
        VECNormalize(&offset, &offset);
        stick_pos = (HuPadSubStkX[0] & 0xF8);
        if (stick_pos != 0) {
            debugCamPos[0].x += 0.05f * (offset.x * stick_pos);
            debugCamPos[0].y += 0.05f * (offset.y * stick_pos);
            debugCamPos[0].z += 0.05f * (offset.z * stick_pos);
        }
        VECNormalize(&y_offset, &offset);
        stick_pos = -(HuPadSubStkY[0] & 0xF8);
        if (stick_pos != 0) {
            debugCamPos[0].x += 0.05f * (offset.x * stick_pos);
            debugCamPos[0].y += 0.05f * (offset.y * stick_pos);
            debugCamPos[0].z += 0.05f * (offset.z * stick_pos);
        }
    }
}

void BootTitleCreate(void)
{
    s16 model;
    s16 sprite;
    ANIMDATA *sprite_data;
    s16 i;
    titleMdlId[0] = model = Hu3DModelCreateFile(TITLE_ANM_VER_ADJUSTED(TITLE_CHAR_HSF));
    Hu3DModelAttrSet(model, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(model, HU3D_MOTATTR_LOOP);
    titleMdlId[1] = model = Hu3DModelCreateFile(TITLE_ANM_VER_ADJUSTED(TITLE_CUBE_HSF));
    Hu3DModelAttrSet(model, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(model, HU3D_MOTATTR_LOOP);
    titleMdlId[2] = model = Hu3DModelCreateFile(TITLE_ANM_VER_ADJUSTED(TITLE_SKY_HSF));
    Hu3DModelAttrSet(model, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(model, HU3D_MOTATTR_LOOP);
    Hu3DModelCameraInfoSet(model, 1);
    Hu3DModelLightInfoSet(model, 1);
#ifdef TARGET_PC
    if (partyboard_version_is_ntsc()) {
        bootGrpId = HuSprGrpCreate(4);
    } else {
        bootGrpId = HuSprGrpCreate(13);
    }
#else
    #if VERSION_NTSC
    bootGrpId = HuSprGrpCreate(4);
    #else
    bootGrpId = HuSprGrpCreate(13);
    #endif
#endif
    sprite_data = HuSprAnimReadFile(TITLE_ANM_VER_ADJUSTED(TITLE_BG_ANM));
    sprite = HuSprCreate(sprite_data, 0, 0);
    HuSprGrpMemberSet(bootGrpId, 0, sprite);
    HuSprAttrSet(bootGrpId, 0, HUSPR_ATTR_DISPOFF);
    HuSprDrawNoSet(bootGrpId, 0, 127);
    HuSprPosSet(bootGrpId, 0, 288, 240);
    sprite_data = HuSprAnimReadFile(TITLE_ANM_VER_ADJUSTED(TITLE_COPYRIGHT_ANM));
    sprite = HuSprCreate(sprite_data, 1, 0);
    HuSprGrpMemberSet(bootGrpId, 1, sprite);
    HuSprAttrSet(bootGrpId, 1, HUSPR_ATTR_DISPOFF);
    HuSprPosSet(bootGrpId, 1, 288, 420);
#ifdef TARGET_PC
    if (partyboard_version_is_ntsc()) {
        sprite_data = HuSprAnimReadFile(TITLE_ANM_VER_ADJUSTED(TITLE_PRESS_START_ANM));
        sprite = HuSprCreate(sprite_data, 2, 0);
        HuSprGrpMemberSet(bootGrpId, 2, sprite);
        HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
        HuSprPosSet(bootGrpId, 2, 288, 380);
        sprite_data = HuSprAnimReadFile(TITLE_ANM_VER_ADJUSTED(TITLE_LOGO_ANM));
        sprite = HuSprCreate(sprite_data, 0, 0);
        HuSprGrpMemberSet(bootGrpId, 3, sprite);
        HuSprAttrSet(bootGrpId, 3, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
        HuSprPosSet(bootGrpId, 3, 288, 200);
    } else {
        sprite_data = HuSprAnimReadFile(TITLE_ANM_VER_ADJUSTED(TITLE_LOGO_ANM));
        sprite = HuSprCreate(sprite_data, 0, 0);
        HuSprGrpMemberSet(bootGrpId, 2, sprite);
        HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
        HuSprPosSet(bootGrpId, 2, 288, 200);
        for(i=0; i<5; i++) {
            sprite_data = HuSprAnimReadFile(TITLE_ANM_VER_ADJUSTED(TITLE_PRESS_START_EN_ANM+i));
            sprite = HuSprCreate(sprite_data, 3+i, 0);
            HuSprGrpMemberSet(bootGrpId, 3+i, sprite);
            HuSprAttrSet(bootGrpId, 3+i, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
            HuSprPosSet(bootGrpId, 3+i, 288, 340);
        }
        for(i=0; i<5; i++) {
            sprite_data = HuSprAnimReadFile(TITLE_ANM_VER_ADJUSTED(TITLE_LANGUAGE_EN_ANM+i));
            sprite = HuSprCreate(sprite_data, 8+i, 0);
            HuSprGrpMemberSet(bootGrpId, 8+i, sprite);
            HuSprAttrSet(bootGrpId, 8+i, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
            HuSprPosSet(bootGrpId, 8+i, 288, 380);
        }
    }
#else
    #if VERSION_NTSC
    sprite_data = HuSprAnimReadFile(TITLE_PRESS_START_ANM);
    sprite = HuSprCreate(sprite_data, 2, 0);
    HuSprGrpMemberSet(bootGrpId, 2, sprite);
    HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
    HuSprPosSet(bootGrpId, 2, 288, 380);
    sprite_data = HuSprAnimReadFile(TITLE_LOGO_ANM);
    sprite = HuSprCreate(sprite_data, 0, 0);
    HuSprGrpMemberSet(bootGrpId, 3, sprite);
    HuSprAttrSet(bootGrpId, 3, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
    HuSprPosSet(bootGrpId, 3, 288, 200);
    #else
    sprite_data = HuSprAnimReadFile(TITLE_LOGO_ANM);
    sprite = HuSprCreate(sprite_data, 0, 0);
    HuSprGrpMemberSet(bootGrpId, 2, sprite);
    HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
    HuSprPosSet(bootGrpId, 2, 288, 200);
    for(i=0; i<5; i++) {
        sprite_data = HuSprAnimReadFile(TITLE_PRESS_START_EN_ANM+i);
        sprite = HuSprCreate(sprite_data, 3+i, 0);
        HuSprGrpMemberSet(bootGrpId, 3+i, sprite);
        HuSprAttrSet(bootGrpId, 3+i, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
        HuSprPosSet(bootGrpId, 3+i, 288, 340);
    }
    for(i=0; i<5; i++) {
        sprite_data = HuSprAnimReadFile(TITLE_LANGUAGE_EN_ANM+i);
        sprite = HuSprCreate(sprite_data, 8+i, 0);
        HuSprGrpMemberSet(bootGrpId, 8+i, sprite);
        HuSprAttrSet(bootGrpId, 8+i, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
        HuSprPosSet(bootGrpId, 8+i, 288, 380);
    }
    #endif
#endif
    /* Preload the 8 randomized title characters during the boot logo wait so title entry is instant */
    BootTitleCharsSetup(TRUE);
}

static u32 BootTitleRand(void)
{
    u32 x;
    if (titleRngState == 0) {
        OSTime t = OSGetTime();
        titleRngState = (u32)t ^ (u32)(t >> 32) ^ (u32)OSGetTick() ^ 0xA511E9B3U;
        if (titleRngState == 0) {
            titleRngState = 0x13579BDFU;
        }
    }
    x = titleRngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    titleRngState = x;
    return x;
}

static void *BootTitleReadArchiveFile(char *path, s32 fileIdx)
{
    void *data;
    if (path == NULL || DVDConvertPathToEntrynum(path) == -1) {
        return NULL;
    }
    if (!HuDataDirAliasSet(DATADIR_E3SETUP, path)) {
        return NULL;
    }
    data = HuDataReadNumHeapShortForce(DATADIR_E3SETUP | fileIdx, HU_MEMNUM_OVL, HEAP_MODEL);
    HuDataDirAliasSet(DATADIR_E3SETUP, NULL);
    return data;
}

static void BootTitleSetSlotRotTrack(s16 slotIdx, float rx, float ry, float rz)
{
    HSFDATA *ths;
    HSFMOTION *mot;
    u16 objIdx;
    s32 t;

    if (titleMdlId[0] < 0 || titleSlotObj[slotIdx] == NULL) {
        return;
    }
    ths = Hu3DData[titleMdlId[0]].hsf;
    if (ths == NULL || ths->motion == NULL || ths->motionNum <= 0) {
        return;
    }
    objIdx = (u16)(titleSlotObj[slotIdx] - ths->object);
    mot = &ths->motion[0];
    for (t = 0; t < mot->numTracks; t++) {
        HSFTRACK *tr = &mot->track[t];
        if (tr->type == HSF_TRACK_TRANSFORM && tr->target == objIdx && tr->curveType == HSF_CURVE_CONST) {
            if (tr->channel == 28) {
                tr->value = rx;
            }
            else if (tr->channel == 29) {
                tr->value = ry;
            }
            else if (tr->channel == 30) {
                tr->value = rz;
            }
        }
    }
    titleSlotObj[slotIdx]->mesh.base.rot.x = rx;
    titleSlotObj[slotIdx]->mesh.base.rot.y = ry;
    titleSlotObj[slotIdx]->mesh.base.rot.z = rz;
    titleSlotObj[slotIdx]->mesh.curr.rot.x = rx;
    titleSlotObj[slotIdx]->mesh.curr.rot.y = ry;
    titleSlotObj[slotIdx]->mesh.curr.rot.z = rz;
}

static void BootTitleCharsSync(void)
{
    s16 k;
    for (k = 0; k < TITLE_CHAR_SLOTS; k++) {
        const TITLE_CHAR_ENTRY *ent = titleSlotEnt[k];
        HuVecF slotPos;
        HuVecF handR;
        HuVecF handL;
        float camYaw, charYaw;
        float sinY, cosY;
        float dx, dy, dz;
        float dL, dR;

        if (titleCharMdl[k] < 0 || titleSlotObj[k] == NULL || ent == NULL) {
            continue;
        }
        slotPos = titleSlotObj[k]->mesh.curr.pos;
        camYaw = atan2d(9.1f - slotPos.x, 832.3f - slotPos.z);
        charYaw = camYaw + ent->rotYOfs;

        Hu3DModelPosSet(titleCharMdl[k], slotPos.x, slotPos.y + ent->yOfs, slotPos.z);
        Hu3DModelRotSet(titleCharMdl[k], ent->rotX, charYaw, ent->rotZ);

        if (titlePresentRoot[k] != NULL) {
            sinY = sind(charYaw);
            cosY = cosd(charYaw);
            if (ent->presMode == PRES_MODE_BODY) {
                /* Rotate local (presOfsX=right, presOfsZ=forward) into world frame */
                dx = cosY * ent->presOfsX + sinY * ent->presOfsZ;
                dy = ent->yOfs + ent->presOfsY;
                dz = -sinY * ent->presOfsX + cosY * ent->presOfsZ;
            }
            else if (ent->presMode == PRES_MODE_RHAND) {
                Hu3DModelObjPosGet(titleCharMdl[k], "a-itemhook-r", &handR);
                dx = handR.x - slotPos.x;
                dy = handR.y - slotPos.y;
                dz = handR.z - slotPos.z;
                dR = dx * dx + dy * dy + dz * dz;
                if ((handR.x != 0.0f || handR.y != 0.0f || handR.z != 0.0f) && dR < 60000.0f) {
                    dx += cosY * ent->presOfsX + sinY * ent->presOfsZ;
                    dy += ent->presOfsY;
                    dz += -sinY * ent->presOfsX + cosY * ent->presOfsZ;
                }
                else {
                    dx = cosY * 32.0f + sinY * 32.0f;
                    dy = ent->yOfs + 40.0f;
                    dz = -sinY * 32.0f + cosY * 32.0f;
                }
            }
            else if (ent->presMode == PRES_MODE_LHAND) {
                Hu3DModelObjPosGet(titleCharMdl[k], "a-itemhook-l", &handL);
                dx = handL.x - slotPos.x;
                dy = handL.y - slotPos.y;
                dz = handL.z - slotPos.z;
                dL = dx * dx + dy * dy + dz * dz;
                if ((handL.x != 0.0f || handL.y != 0.0f || handL.z != 0.0f) && dL < 60000.0f) {
                    dx += cosY * ent->presOfsX + sinY * ent->presOfsZ;
                    dy += ent->presOfsY;
                    dz += -sinY * ent->presOfsX + cosY * ent->presOfsZ;
                }
                else {
                    dx = cosY * -32.0f + sinY * 32.0f;
                    dy = ent->yOfs + 40.0f;
                    dz = -sinY * -32.0f + cosY * 32.0f;
                }
            }
            else {
                Hu3DModelObjPosGet(titleCharMdl[k], "a-itemhook-r", &handR);
                Hu3DModelObjPosGet(titleCharMdl[k], "a-itemhook-l", &handL);
                dx = handR.x - slotPos.x;
                dy = handR.y - slotPos.y;
                dz = handR.z - slotPos.z;
                dR = dx * dx + dy * dy + dz * dz;
                dx = handL.x - slotPos.x;
                dy = handL.y - slotPos.y;
                dz = handL.z - slotPos.z;
                dL = dx * dx + dy * dy + dz * dz;
                if ((handR.x != 0.0f || handR.y != 0.0f || handR.z != 0.0f)
                    && (handL.x != 0.0f || handL.y != 0.0f || handL.z != 0.0f)
                    && dR < 60000.0f && dL < 60000.0f) {
                    dx = ((handR.x + handL.x) * 0.5f) - slotPos.x + cosY * ent->presOfsX + sinY * ent->presOfsZ;
                    dy = ((handR.y + handL.y) * 0.5f) - slotPos.y + ent->presOfsY;
                    dz = ((handR.z + handL.z) * 0.5f) - slotPos.z - sinY * ent->presOfsX + cosY * ent->presOfsZ;
                }
                else {
                    dx = sinY * 40.0f;
                    dy = ent->yOfs + 30.0f;
                    dz = cosY * 40.0f;
                }
            }
            titlePresentRoot[k]->mesh.base.pos.x = dx;
            titlePresentRoot[k]->mesh.base.pos.y = dy;
            titlePresentRoot[k]->mesh.base.pos.z = dz;
            titlePresentRoot[k]->mesh.curr.pos.x = dx;
            titlePresentRoot[k]->mesh.curr.pos.y = dy;
            titlePresentRoot[k]->mesh.curr.pos.z = dz;
            titlePresentRoot[k]->mesh.base.rot.x = ent->presRotX;
            titlePresentRoot[k]->mesh.base.rot.y = camYaw + ent->presRotY;
            titlePresentRoot[k]->mesh.base.rot.z = ent->presRotZ;
            titlePresentRoot[k]->mesh.curr.rot.x = ent->presRotX;
            titlePresentRoot[k]->mesh.curr.rot.y = camYaw + ent->presRotY;
            titlePresentRoot[k]->mesh.curr.rot.z = ent->presRotZ;
            titlePresentRoot[k]->mesh.base.scale.x = ent->presScale;
            titlePresentRoot[k]->mesh.base.scale.y = ent->presScale;
            titlePresentRoot[k]->mesh.base.scale.z = ent->presScale;
            titlePresentRoot[k]->mesh.curr.scale.x = ent->presScale;
            titlePresentRoot[k]->mesh.curr.scale.y = ent->presScale;
            titlePresentRoot[k]->mesh.curr.scale.z = ent->presScale;
        }
    }
}

static void BootTitleCharsUpdate(OMOBJ *obj)
{
    (void)obj;
    BootTitleCharsSync();
}

static void BootTitleCharsShow(BOOL show)
{
    s16 k;
    for (k = 0; k < TITLE_CHAR_SLOTS; k++) {
        if (titleCharMdl[k] >= 0) {
            if (show) {
                Hu3DModelAttrReset(titleCharMdl[k], HU3D_ATTR_DISPOFF);
            }
            else {
                Hu3DModelAttrSet(titleCharMdl[k], HU3D_ATTR_DISPOFF);
            }
        }
    }
    if (show) {
        if (titleMdlId[0] >= 0) {
            Hu3DMotionCalc(titleMdlId[0]);
        }
        BootTitleCharsSync();
        if (titleCharObj == NULL) {
            titleCharObj = omAddObjEx(objman, 100, 0, 0, -1, BootTitleCharsUpdate);
        }
    }
    else if (titleCharObj != NULL) {
        omDelObjEx(objman, titleCharObj);
        titleCharObj = NULL;
    }
}

static void BootTitleCharsKill(void)
{
    s16 k;
    titleCharsReady = FALSE;
    if (titleCharObj != NULL) {
        omDelObjEx(objman, titleCharObj);
        titleCharObj = NULL;
    }
    for (k = 0; k < TITLE_CHAR_SLOTS; k++) {
        titleSlotEnt[k] = NULL;
        if (titleCharMdl[k] >= 0) {
            Hu3DModelKill(titleCharMdl[k]);
            titleCharMdl[k] = -1;
        }
        if (titleCharMotIdle[k] >= 0) {
            Hu3DMotionKill(titleCharMotIdle[k]);
            titleCharMotIdle[k] = -1;
        }
        if (titleCharMotHold[k] >= 0) {
            Hu3DMotionKill(titleCharMotHold[k]);
            titleCharMotHold[k] = -1;
        }
    }
}

static BOOL BootTitleEntryAvail(const TITLE_CHAR_ENTRY *ent)
{
    if (ent->vanillaSlot >= 0) {
        return TRUE;
    }
    return ent->mdlFile != NULL && ent->motFile != NULL
        && DVDConvertPathToEntrynum(ent->mdlFile) != -1
        && DVDConvertPathToEntrynum(ent->motFile) != -1;
}

static void BootTitleCharsSetup(BOOL startHidden)
{
    s16 poolCnt = (s16)(sizeof(titleCharPool) / sizeof(titleCharPool[0]));
    s16 grpList[TITLE_CHAR_GROUPS];
    s16 grpCnt = 0;
    s16 pickedIdx[TITLE_CHAR_SLOTS];
    s16 slotAssign[TITLE_CHAR_SLOTS];
    s16 freeSlots[TITLE_CHAR_SLOTS];
    s16 freeCnt = 0;
    s16 g, i, j, k;
    s16 variants[8];
    s16 varCnt;
    u32 c;

    BootTitleCharsKill();
    if (titleMdlId[0] < 0) {
        return;
    }

    /* Locate the 8 slot nodes and save their original Nintendo sculpted state once */
    for (k = 0; k < TITLE_CHAR_SLOTS; k++) {
        HSFOBJECT *slotObj = Hu3DModelObjPtrGet(titleMdlId[0], titleSlotNames[k]);
        titleSlotObj[k] = slotObj;
        titlePresentRoot[k] = NULL;
        if (slotObj == NULL) {
            continue;
        }
        for (c = 0; c < slotObj->mesh.childrenCount; c++) {
            HSFOBJECT *child = slotObj->mesh.children[c];
            if (child != NULL && child->type == HSF_OBJ_NULL1 && strcmp(child->name, "root") == 0) {
                titlePresentRoot[k] = child;
            }
        }
        if (!titleOrigSaved) {
            titleOrigSlotRot[k] = slotObj->mesh.base.rot;
            if (titlePresentRoot[k] != NULL) {
                titleOrigPresPos[k] = titlePresentRoot[k]->mesh.base.pos;
                titleOrigPresRot[k] = titlePresentRoot[k]->mesh.base.rot;
                titleOrigPresScl[k] = titlePresentRoot[k]->mesh.base.scale;
            }
        }
    }
    titleOrigSaved = TRUE;

    /* Restore all 8 slots to clean vanilla state before applying this spin's random cast */
    for (k = 0; k < TITLE_CHAR_SLOTS; k++) {
        slotAssign[k] = -1;
        if (titleSlotObj[k] == NULL) {
            continue;
        }
        BootTitleSetSlotRotTrack(k, titleOrigSlotRot[k].x, titleOrigSlotRot[k].y, titleOrigSlotRot[k].z);
        for (c = 0; c < titleSlotObj[k]->mesh.childrenCount; c++) {
            HSFOBJECT *child = titleSlotObj[k]->mesh.children[c];
            if (child != NULL && child->type == HSF_OBJ_MESH && child->constData != NULL) {
                ((HSFCONSTDATA *)child->constData)->attr &= ~HU3D_CONST_DISPOFF;
            }
        }
        if (titlePresentRoot[k] != NULL) {
            titlePresentRoot[k]->mesh.base.pos = titleOrigPresPos[k];
            titlePresentRoot[k]->mesh.curr.pos = titleOrigPresPos[k];
            titlePresentRoot[k]->mesh.base.rot = titleOrigPresRot[k];
            titlePresentRoot[k]->mesh.curr.rot = titleOrigPresRot[k];
            titlePresentRoot[k]->mesh.base.scale = titleOrigPresScl[k];
            titlePresentRoot[k]->mesh.curr.scale = titleOrigPresScl[k];
        }
    }

    /* Mix RTC + spin counter so every boot and every title loop picks a fresh cast */
    titleSpinCount++;
    titleRngState ^= (u32)OSGetTick() ^ (titleSpinCount * 0x9E3779B9U);
    if (titleRngState == 0) {
        titleRngState = 0x2468ACE1U;
    }

    /* Collect all distinct character groups with at least one available entry */
    for (g = 0; g < TITLE_CHAR_GROUPS; g++) {
        for (i = 0; i < poolCnt; i++) {
            if (titleCharPool[i].group == (u8)g && BootTitleEntryAvail(&titleCharPool[i])) {
                grpList[grpCnt++] = g;
                break;
            }
        }
    }
    if (grpCnt == 0) {
        return;
    }

    /* Fisher-Yates shuffle groups so all 8 slots show distinct characters */
    for (i = grpCnt - 1; i > 0; i--) {
        j = (s16)(BootTitleRand() % (u32)(i + 1));
        g = grpList[i];
        grpList[i] = grpList[j];
        grpList[j] = g;
    }

    /* Pick 1 random skin/variant for each of the 8 chosen character groups */
    for (k = 0; k < TITLE_CHAR_SLOTS; k++) {
        s16 targetGrp = grpList[k % grpCnt];
        pickedIdx[k] = -1;
        varCnt = 0;
        for (i = 0; i < poolCnt && varCnt < 8; i++) {
            if (titleCharPool[i].group == (u8)targetGrp && BootTitleEntryAvail(&titleCharPool[i])) {
                variants[varCnt++] = i;
            }
        }
        if (varCnt > 0) {
            pickedIdx[k] = variants[BootTitleRand() % (u32)varCnt];
        }
    }

    /* Pass 1: Place any rolled original MP4 hero into their own native TITLE_CHAR_HSF slot */
    for (k = 0; k < TITLE_CHAR_SLOTS; k++) {
        if (pickedIdx[k] >= 0 && titleCharPool[pickedIdx[k]].vanillaSlot >= 0) {
            s8 vs = titleCharPool[pickedIdx[k]].vanillaSlot;
            if (vs < TITLE_CHAR_SLOTS && slotAssign[vs] < 0) {
                slotAssign[vs] = pickedIdx[k];
                pickedIdx[k] = -1;
            }
        }
    }
    /* Collect remaining unoccupied slots and shuffle them */
    for (k = 0; k < TITLE_CHAR_SLOTS; k++) {
        if (slotAssign[k] < 0) {
            freeSlots[freeCnt++] = k;
        }
    }
    for (i = freeCnt - 1; i > 0; i--) {
        j = (s16)(BootTitleRand() % (u32)(i + 1));
        g = freeSlots[i];
        freeSlots[i] = freeSlots[j];
        freeSlots[j] = g;
    }
    /* Pass 2: Assign remaining custom characters to the free slots */
    j = 0;
    for (k = 0; k < TITLE_CHAR_SLOTS && j < freeCnt; k++) {
        if (pickedIdx[k] >= 0) {
            slotAssign[freeSlots[j++]] = pickedIdx[k];
        }
    }

    /* Load custom models & personality poses for all non-vanilla slots */
    for (k = 0; k < TITLE_CHAR_SLOTS; k++) {
        const TITLE_CHAR_ENTRY *ent;
        void *rawMdl;
        void *rawMot;
        void *rawOvl;
        s16 mdlId;
        float maxT;

        if (slotAssign[k] < 0 || titleSlotObj[k] == NULL) {
            continue;
        }
        ent = &titleCharPool[slotAssign[k]];
        if (ent->vanillaSlot >= 0) {
            /* Keep authentic vanilla Nintendo sculpted pose & present untouched */
            continue;
        }

        rawMdl = BootTitleReadArchiveFile(ent->mdlFile, 0);
        if (rawMdl == NULL) {
            continue;
        }
        mdlId = Hu3DModelCreate(rawMdl);
        if (mdlId < 0) {
            HuMemDirectFree(rawMdl);
            continue;
        }
        titleCharMdl[k] = mdlId;
        titleSlotEnt[k] = ent;
        if (startHidden) {
            Hu3DModelAttrSet(mdlId, HU3D_ATTR_DISPOFF);
        }
        Hu3DModelScaleSet(mdlId, 1.0f, 1.0f, 1.0f);

        rawMot = BootTitleReadArchiveFile(ent->motFile, ent->motIdx);
        if (rawMot != NULL) {
            titleCharMotIdle[k] = Hu3DJointMotion(mdlId, rawMot);
            if (titleCharMotIdle[k] >= 0) {
                Hu3DMotionSet(mdlId, titleCharMotIdle[k]);
                maxT = Hu3DMotionMaxTimeGet(mdlId);
                Hu3DMotionTimeSet(mdlId, maxT * ent->poseFrac);
                Hu3DMotionSpeedSet(mdlId, 0.0f);
            }
            else {
                HuMemDirectFree(rawMot);
            }
        }
        if (ent->ovlMotIdx >= 0) {
            rawOvl = BootTitleReadArchiveFile(ent->motFile, ent->ovlMotIdx);
            if (rawOvl != NULL) {
                titleCharMotHold[k] = Hu3DJointMotion(mdlId, rawOvl);
                if (titleCharMotHold[k] >= 0) {
                    Hu3DMotionOverlaySet(mdlId, titleCharMotHold[k]);
                    Hu3DMotionOverlaySpeedSet(mdlId, 0.0f);
                }
                else {
                    HuMemDirectFree(rawOvl);
                }
            }
        }
        Hu3DMotionCalc(mdlId);

        /* Zero only this custom slot's constant rotation tracks so its present box aligns cleanly */
        BootTitleSetSlotRotTrack(k, 0.0f, 0.0f, 0.0f);

        /* Hide only the baked MP4 character mesh(es) in this slot, leaving its present box visible */
        for (c = 0; c < titleSlotObj[k]->mesh.childrenCount; c++) {
            HSFOBJECT *child = titleSlotObj[k]->mesh.children[c];
            if (child != NULL && child->type == HSF_OBJ_MESH && child->constData != NULL) {
                ((HSFCONSTDATA *)child->constData)->attr |= HU3D_CONST_DISPOFF;
            }
        }
    }

    titleCharsReady = TRUE;
    if (!startHidden) {
        BootTitleCharsShow(TRUE);
    }
}

static s32 BootTitlePlayWelcome(void)
{
    s32 seId = Mp7SndSeGet(1);
    if (seId >= 0) {
        return HuAudFXPlay(seId);
    }
    return HuAudFXPlay(2092);
}

BOOL BootTitleExec(void)
{
    float scale;
    float scale_time;
    int seNo[32];
    s16 pressStartMemberNo;
    s16 languageMemberNo;
    s16 i;
    s16 choice;
    float temp;
    repeat:
    titleWelcomeHnd = -1;
    HuAudMp3BoardBankSet(901);
    Hu3DModelAttrReset(titleMdlId[0], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(titleMdlId[1], HU3D_ATTR_DISPOFF);
    if (!titleCharsReady) {
        BootTitleCharsSetup(FALSE);
    }
    else {
        BootTitleCharsShow(TRUE);
    }
    HuSprAttrReset(bootGrpId, 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(bootGrpId, 1, HUSPR_ATTR_DISPOFF);
    OSReport(">>>>>>>>MSM_SE_SEL_01 %d\n", msmSeGetEntryID(2092, seNo));
    OSReport(">>>>>>>>SE Num %d\n", msmSeGetNumPlay(0));
    HuAudSStreamPlay(20);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
#ifdef TARGET_PC
    if (partyboard_version_is_ntsc()) {
        /* Stream 20 starts at 1.88s of the track: 30f wipe (0.50s) flows straight into
           the 0.70s rising swell during the 50f Mario Party Ultimate logo fly-in, so
           the title card slams into place right on the beat drop at 1.32s (frame 80). */
        HuSprAttrReset(bootGrpId, 3, HUSPR_ATTR_DISPOFF);
        for (i = 1; i <= 50; i++) {
            scale = (cosd(i * 1.8) * 10.0) + 1.0;
            HuSprScaleSet(bootGrpId, 3, scale, scale);
            HuSprTPLvlSet(bootGrpId, 3, i / 50.0);
            HuPrcVSleep();
        }
        HuSprAttrReset(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
    } else {
        HuSprAttrReset(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
        for (i = 1; i <= 50; i++) {
            scale = (cosd(i * 1.8) * 10.0) + 1.0;
            HuSprScaleSet(bootGrpId, 2, scale, scale);
            HuSprTPLvlSet(bootGrpId, 2, i / 50.0);
            HuPrcVSleep();
        }
        if(GwLanguage == -1) {
            pressStartMemberNo = 3;
            languageMemberNo = 8;
        } else {
            pressStartMemberNo = GwLanguage+3-1;
            languageMemberNo = GwLanguage+8-1;
        }
        HuSprAttrReset(bootGrpId, pressStartMemberNo, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(bootGrpId, languageMemberNo, HUSPR_ATTR_DISPOFF);
        for(i=1; i<=20; i++) {
            scale = sind(i*4.5);
            HuSprScaleSet(bootGrpId, pressStartMemberNo, scale, scale);
            HuSprScaleSet(bootGrpId, languageMemberNo, scale*0.7, scale*0.7);
            HuPrcVSleep();
        }
        choice = 0;
        scale_time = 0;
    }
#else
    #if VERSION_NTSC
    /* Stream 20 starts at 1.88s of the track: 30f wipe (0.50s) flows straight into
       the 0.70s rising swell during the 50f Mario Party Ultimate logo fly-in, so
       the title card slams into place right on the beat drop at 1.32s (frame 80). */
    HuSprAttrReset(bootGrpId, 3, HUSPR_ATTR_DISPOFF);
    for (i = 1; i <= 50; i++) {
        scale = (cosd(i * 1.8) * 10.0) + 1.0;
        HuSprScaleSet(bootGrpId, 3, scale, scale);
        HuSprTPLvlSet(bootGrpId, 3, i / 50.0);
        HuPrcVSleep();
    }
    HuSprAttrReset(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
    #else
    HuSprAttrReset(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
    for (i = 1; i <= 50; i++) {
        scale = (cosd(i * 1.8) * 10.0) + 1.0;
        HuSprScaleSet(bootGrpId, 2, scale, scale);
        HuSprTPLvlSet(bootGrpId, 2, i / 50.0);
        HuPrcVSleep();
    }
    if(GwLanguage == -1) {
        pressStartMemberNo = 3;
        languageMemberNo = 8;
    } else {
        pressStartMemberNo = GwLanguage+3-1;
        languageMemberNo = GwLanguage+8-1;
    }
    HuSprAttrReset(bootGrpId, pressStartMemberNo, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(bootGrpId, languageMemberNo, HUSPR_ATTR_DISPOFF);
    for(i=1; i<=20; i++) {
        scale = sind(i*4.5);
        HuSprScaleSet(bootGrpId, pressStartMemberNo, scale, scale);
        HuSprScaleSet(bootGrpId, languageMemberNo, scale*0.7, scale*0.7);
        HuPrcVSleep();
    }
    choice = 0;
    scale_time = 0;
    #endif
#endif

#ifdef TARGET_PC
    temp = 0;
#endif
    #if VERSION_NTSC
    for (i = scale_time = 0; i < 2400; i++) {
    #else
    for (i = temp = 0; i < 2400; i++) { 
    #endif
#ifdef TARGET_PC
        if (partyboard_version_is_pal()) {
            if((choice == 0 && (HuPadDStkRep[0] & PAD_BUTTON_DOWN)) || (choice != 0 && (HuPadDStkRep[0] & PAD_BUTTON_UP))) {
                HuAudFXPlay(0);
                for(i=1; i<=10; i++) {
                    scale = ((1-(i/10.0))*(((cosd(scale_time)*0.1)+0.9)-0.7))+0.7;
                    if(choice == 0) {
                        HuSprScaleSet(bootGrpId, pressStartMemberNo, scale, scale);
                    } else {
                        HuSprScaleSet(bootGrpId, languageMemberNo, scale, scale);
                    }
                    scale = ((1-(i/10.0))*(((cosd(scale_time/3.0)*0.05)+0.65)-1.0))+1.0;
                    if(choice == 0) {
                        HuSprScaleSet(bootGrpId, languageMemberNo, scale, scale);
                    } else {
                        HuSprScaleSet(bootGrpId, pressStartMemberNo, scale, scale);
                    }
                    HuPrcVSleep();
                }
                choice ^= 1;
                scale_time = 0;
            }
            if (HuPadBtnDown[0] & (PAD_BUTTON_START|PAD_BUTTON_A)) {
                if(choice == 0) {
                    titleWelcomeHnd = BootTitlePlayWelcome();
                    HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
                    return 1;
                } else {
                    HuAudFXPlay(1);
                    HuAudSStreamAllFadeOut(500);
                    WipeColorSet(255, 255, 255);
                    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
                    while (WipeStatGet()) {
                        HuPrcVSleep();
                    }
                    BootTitleCharsKill();
                    Hu3DModelAttrSet(titleMdlId[0], HU3D_ATTR_DISPOFF);
                    Hu3DModelAttrSet(titleMdlId[1], HU3D_ATTR_DISPOFF);
                    Hu3DModelAttrSet(titleMdlId[2], HU3D_ATTR_DISPOFF);
                    HuSprAttrSet(bootGrpId, 0, HUSPR_ATTR_DISPOFF);
                    HuSprAttrSet(bootGrpId, 1, HUSPR_ATTR_DISPOFF);
                    HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
                    HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
                    for(i=0; i<5; i++) {
                        HuSprAttrSet(bootGrpId, i+3, HUSPR_ATTR_DISPOFF);
                    }
                    for(i=0; i<5; i++) {
                        HuSprAttrSet(bootGrpId, i+8, HUSPR_ATTR_DISPOFF);
                    }
                    LanguageMenuExec();
                    Hu3DModelCameraInfoSet(titleMdlId[2], 1);
                    Hu3DModelLightInfoSet(titleMdlId[2], 1);
                    HuWinInit(1);
                    goto repeat;
                }
            }
            scale = (cosd(scale_time) * 0.1) + 0.9;
            if(choice == 0) {
                HuSprScaleSet(bootGrpId, pressStartMemberNo, scale, scale);
            } else {
                HuSprScaleSet(bootGrpId, languageMemberNo, scale, scale);
            }
            scale = (cosd(scale_time/3.0) * 0.05) + 0.65;
            if(choice == 0) {
                HuSprScaleSet(bootGrpId, languageMemberNo, scale, scale);
            } else {
                HuSprScaleSet(bootGrpId, pressStartMemberNo, scale, scale);
            }
            scale_time += 5;
            HuPrcVSleep();
        } else {
            if (i <= 10) {
                HuSprTPLvlSet(bootGrpId, 2, i / 10.0);
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_START) {
                titleWelcomeHnd = BootTitlePlayWelcome();
                HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
                return 1;
            }
            scale = (sind(i * scale_time) * 0.1) + 0.9;
            scale_time += 0.05;
            if (scale_time > 5) {
                scale_time = 5;
            }
            HuSprScaleSet(bootGrpId, 2, scale, scale);
            HuPrcVSleep();
        }
#else
        #if VERSION_PAL
        if((choice == 0 && (HuPadDStkRep[0] & PAD_BUTTON_DOWN)) || (choice != 0 && (HuPadDStkRep[0] & PAD_BUTTON_UP))) {
            HuAudFXPlay(0);
            for(i=1; i<=10; i++) {
                scale = ((1-(i/10.0))*(((cosd(scale_time)*0.1)+0.9)-0.7))+0.7;
                if(choice == 0) {
                    HuSprScaleSet(bootGrpId, pressStartMemberNo, scale, scale);
                } else {
                    HuSprScaleSet(bootGrpId, languageMemberNo, scale, scale);
                }
                scale = ((1-(i/10.0))*(((cosd(scale_time/3.0)*0.05)+0.65)-1.0))+1.0;
                if(choice == 0) {
                    HuSprScaleSet(bootGrpId, languageMemberNo, scale, scale);
                } else {
                    HuSprScaleSet(bootGrpId, pressStartMemberNo, scale, scale);
                }
                HuPrcVSleep();
            }
            choice ^= 1;
            scale_time = 0;
        }
        if (HuPadBtnDown[0] & (PAD_BUTTON_START|PAD_BUTTON_A)) {
            if(choice == 0) {
                titleWelcomeHnd = BootTitlePlayWelcome();
                HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
                return 1;
            } else {
                HuAudFXPlay(1);
                HuAudSStreamAllFadeOut(500);
                WipeColorSet(255, 255, 255);
                WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
                while (WipeStatGet()) {
                    HuPrcVSleep();
                }
                BootTitleCharsKill();
                Hu3DModelAttrSet(titleMdlId[0], HU3D_ATTR_DISPOFF);
                Hu3DModelAttrSet(titleMdlId[1], HU3D_ATTR_DISPOFF);
                Hu3DModelAttrSet(titleMdlId[2], HU3D_ATTR_DISPOFF);
                HuSprAttrSet(bootGrpId, 0, HUSPR_ATTR_DISPOFF);
                HuSprAttrSet(bootGrpId, 1, HUSPR_ATTR_DISPOFF);
                HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
                HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
                for(i=0; i<5; i++) {
                    HuSprAttrSet(bootGrpId, i+3, HUSPR_ATTR_DISPOFF);
                }
                for(i=0; i<5; i++) {
                    HuSprAttrSet(bootGrpId, i+8, HUSPR_ATTR_DISPOFF);
                }
                LanguageMenuExec();
                Hu3DModelCameraInfoSet(titleMdlId[2], 1);
                Hu3DModelLightInfoSet(titleMdlId[2], 1);
                HuWinInit(1);
                goto repeat;
            }
        }
        scale = (cosd(scale_time) * 0.1) + 0.9;
        if(choice == 0) {
            HuSprScaleSet(bootGrpId, pressStartMemberNo, scale, scale);
        } else {
            HuSprScaleSet(bootGrpId, languageMemberNo, scale, scale);
        }
        scale = (cosd(scale_time/3.0) * 0.05) + 0.65;
        if(choice == 0) {
            HuSprScaleSet(bootGrpId, languageMemberNo, scale, scale);
        } else {
            HuSprScaleSet(bootGrpId, pressStartMemberNo, scale, scale);
        }
        scale_time += 5;
        HuPrcVSleep();
        #else
        if (i <= 10) {
            HuSprTPLvlSet(bootGrpId, 2, i / 10.0);
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_START) {
            titleWelcomeHnd = BootTitlePlayWelcome();
            HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
            return 1;
        }
        scale = (sind(i * scale_time) * 0.1) + 0.9;
        scale_time += 0.05;
        if (scale_time > 5) {
            scale_time = 5;
        }
        HuSprScaleSet(bootGrpId, 2, scale, scale);
        HuPrcVSleep();
        #endif
#endif
        
    }
    HuAudSStreamAllFadeOut(500);
    WipeColorSet(255, 255, 255);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    BootTitleCharsKill();
    Hu3DModelAttrSet(titleMdlId[0], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(titleMdlId[1], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(titleMdlId[2], HU3D_ATTR_DISPOFF);
#ifdef TARGET_PC
    if (partyboard_version_is_ntsc()) {
        HuSprAttrSet(bootGrpId, 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(bootGrpId, 1, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(bootGrpId, 3, HUSPR_ATTR_DISPOFF);
    } else {
        HuSprAttrSet(bootGrpId, 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(bootGrpId, 1, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
        for(i=0; i<5; i++) {
            HuSprAttrSet(bootGrpId, i+3, HUSPR_ATTR_DISPOFF);
        }
        for(i=0; i<5; i++) {
            HuSprAttrSet(bootGrpId, i+8, HUSPR_ATTR_DISPOFF);
        }
    }
#else
    #if VERSION_NTSC
    HuSprAttrSet(bootGrpId, 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(bootGrpId, 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(bootGrpId, 3, HUSPR_ATTR_DISPOFF);
    #else
    HuSprAttrSet(bootGrpId, 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(bootGrpId, 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(bootGrpId, 2, HUSPR_ATTR_DISPOFF);
    for(i=0; i<5; i++) {
        HuSprAttrSet(bootGrpId, i+3, HUSPR_ATTR_DISPOFF);
    }
    for(i=0; i<5; i++) {
        HuSprAttrSet(bootGrpId, i+8, HUSPR_ATTR_DISPOFF);
    }
    #endif
#endif
    return 0;
}

#ifdef TARGET_PC
#include "port/dolassets.h"
#else
#include "nintendoData.inc"
#endif

void *NintendoDataDecode(void)
{
    void *raw = (void *)nintendoData;
    u32 *src = (u32 *)raw;
    u32 size;
    void *dst;
    s32 decode_type;
    if (!src) {
        return NULL;
    }
    size = *src++;
#ifdef TARGET_PC
    byteswap_u32(&size);
#endif
    dst = HuMemDirectMalloc(HEAP_MODEL, size);
    decode_type = (s32)(*src++);
#ifdef TARGET_PC
    byteswap_s32(&decode_type);
#endif
    if(dst) {
        HuDecodeData(src, dst, size, decode_type);
    }
#ifdef TARGET_PC
    HuMemDirectFree(raw);
#endif
    return dst;
}
