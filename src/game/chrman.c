#include "types.h"
#include "game/chrman.h"
#include "game/charhook.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/EnvelopeExec.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/hsfex.h"
#include "game/hu3d.h"
#include "game/humath.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/board/model.h"

#include "ext_math.h"
#include <string.h>

#ifndef __MWERKS__
#include "game/frand.h"
#else
/* MWCC sees no prototype for these two (called as int functions, like before) */
extern int frandmod(int range);
extern int strstr(const char *str, const char *sub);
#endif

#include "data_num/effect.h"

typedef struct CharWork_s {
    /* 0x00 */ HU3DMODELID modelId;
    /* 0x02 */ s16 model;
    /* 0x04 */ s16 motNoCurr;
    /* 0x06 */ s16 motNoShiftCurr;
    /* 0x08 */ s16 motNoPrev;
    /* 0x0A */ s16 motNoShiftPrev;
    /* 0x0C */ HU3DMOTID motId[CHAR_MOT_MAX];
    /* 0x4C */ s16 motNoTbl[CHAR_MOT_MAX];
    /* 0x8C */ u8 voiceFlag[CHAR_MOT_MAX];
    /* 0xAC */ u32 attr;
    /* 0xB0 */ s8 stepFx;
    /* 0xB4 */ HuVecF pos;
    /* 0xC0 */ AMEM_PTR motAMemP;
    /* 0xC4 */ Process *process;
} CHARWORK; // Size 0xC8

typedef struct EffectData_s {
    /* 0x00 */ s32 dataNum;
    /* 0x04 */ s16 maxCnt;
    /* 0x06 */ s16 blendMode;
    /* 0x08 */ s32 motCnt;
} EFFECTDATA; // Size 0xC

typedef struct EffectParam_s {
    /* 0x00 */ u32 attr;
    /* 0x04 */ GXColor colorBegin;
    /* 0x08 */ GXColor colorEnd;
    /* 0x0C */ HuVecF vel;
    /* 0x18 */ HuVecF velDecay;
    /* 0x24 */ float gravity;
    /* 0x28 */ u32 zero;
    /* 0x2C */ float scaleVel;
    /* 0x30 */ float alphaBase;
    /* 0x34 */ float colorWeight;
} EFFECTPARAM; // Size 0x38

static void UpdateChar(void);
static void UpdateCharAnim(s16 charNo, HU3DMODELID modelId, s16 motNo, u8 voiceFlag, s16 frameNo, HuVecF *ofs);
static s32 _CharFXPlay(s16 charNo, s16 seNo, u8 voiceFlag);
static void EffectInit(void);
static s16 EffectDustCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param);
static s16 EffectSmokeCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param);
static s16 EffectDotCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param);
static s16 EffectStarCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param);
static s16 EffectWarnCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param);
static s16 EffectBirdCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param);
static s16 EffectCreate(s16 type, s16 cameraBit, float posX, float posY, float posZ, float scale, EFFECTPARAM *param);
static void UpdateEffect(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix);
static void RotateEffect(HU3DPARTICLEDATA *particleDataP);
static void PlayEffectSound(HU3DPARTICLEDATA *particleDataP);
static void CreateHookDust(void);
static void UpdateModelEffect(HU3DPARTICLEDATA *particleDataP);
static void UpdateNpcDust(void);
static s32 PlayStepVoice(s16 charNo, s16 seId, u8 voiceFlag);

static CHARWORK charWork[CHARNO_MAX];
static HU3DMOTID charDefMotId[CHARNO_MAX]; /* default idle pose for mot=0 skins (Lancelot/Shadow/Pangoro/Koopa/N64) */
static s16 charMp7MotNo[CHARNO_MAX][CHAR_MOT_MAX]; /* v17z288: MP7 mario.bin file of a motion, -1 none */
static s16 charMp7VoiceFrame[CHARNO_MAX][CHAR_MOT_MAX];
static u16 charMp7VoiceTick[CHARNO_MAX][CHAR_MOT_MAX];
static u16 charMp7Tick[CHARNO_MAX];
static void UpdateCharMp7Voice(s16 charNo, s16 slot, s16 frameNo);
extern BOOL omMp7OvlNow(void); /* batch-1214, objmain.c */
extern char *Hu3DMp7HookAlias(s16 modelId, char *objName, BOOL forHook); /* hsfman.c */
static s16 effectMdl[CHAR_EFFECT_AND_PARTICLE_MAX];
static EFFECTPARAM *particleData[CHAR_EFFECT_AND_PARTICLE_MAX];
static Process *itemHookProcess[CHAR_MOT_MAX];
//holds normal characters 0-7, then more characters 8-14
static u16 dustFlags[CHARNO_MAX  + CHAR_NPC_MAX];
static u8 lbl_801975CE[0x82]; // Unused?

static s32 skipAnimUpdate;
static void *effectAMemP;

static u8 lbl_801D35F0[8] = { 0x0C, 0x00, 0x17, 0x75, 0x1E, 0x1E, 0x1D, 0x18 };
static u8 lbl_801D35F8[8] = { 0x0D, 0x00, 0x17, 0x54, 0x1E, 0x00, 0x00, 0x23 };
static u8 lbl_801D3600[8] = { 0x0A, 0x00, 0x19, 0x63, 0x26, 0x00, 0x10, 0x0F };
static u8 lbl_801D3608[8] = { 0x0D, 0x00, 0x17, 0x69, 0x0D, 0x1E, 0x1D, 0x14 };
static u8 lbl_801D3610[8] = { 0x15, 0x1E, 0x16, 0x54, 0x0F, 0x62, 0x39, 0x0A };

static EFFECTDATA effectDataTbl[8] = {
    { EFFECT_ANM_danger, 10, 0, 2 },
    { EFFECT_ANM_hatena, 10, 0, 2 },
    { EFFECT_ANM_dust, 150, 1, 0 },
    { EFFECT_ANM_smoke, 70, 0, 0 },
    { EFFECT_ANM_star, 300, 1, 0 },
    { EFFECT_ANM_glow, 300, 1, 0 },
    { EFFECT_ANM_circle, 200, 1, 0 },
    { EFFECT_ANM_bird, 12, 0, 2 },
};

static s32 charDirTbl[CHARNO_MAX][3] = {
    { DATADIR_MARIOMDL0, DATADIR_MARIOMDL1, DATADIR_MARIOMOT },
    { DATADIR_LUIGIMDL0, DATADIR_LUIGIMDL1, DATADIR_LUIGIMOT },
    { DATADIR_PEACHMDL0, DATADIR_PEACHMDL1, DATADIR_PEACHMOT },
    { DATADIR_YOSHIMDL0, DATADIR_YOSHIMDL1, DATADIR_YOSHIMOT },
    { DATADIR_WARIOMDL0, DATADIR_WARIOMDL1, DATADIR_WARIOMOT },
    { DATADIR_DONKEYMDL0, DATADIR_DONKEYMDL1, DATADIR_DONKEYMOT },
    { DATADIR_DAISYMDL0, DATADIR_DAISYMDL1, DATADIR_DAISYMOT },
    { DATADIR_WALUIGIMDL0, DATADIR_WALUIGIMDL1, DATADIR_WALUIGIMOT },
};

/* Guest characters (v17z107).
 *
 * A guest (Toad, Toadette, Boo, Birdo, Dry Bones, Koopa Kid, Bowser) never gets a character number of
 * its own: the rest of the game only knows numbers 0-7. A guest borrows the number of an original
 * character that nobody picked in this game, and that character's three archives (MDL0, MDL1, MOT) are
 * served from the guest's files through the data directory alias. Every reader of those archives gets
 * the guest without knowing it, and no table sized for eight characters is ever indexed past its end.
 *
 * Who borrows what is kept in the last eight spare bytes of GWSystem (one per original character:
 * 0 = itself, guest + 1 otherwise), so it survives overlay changes and goes into the board save.
 * The aliases follow those bytes lazily: CharGuestSync runs before a character's model or motion
 * archive is opened.
 *
 * A guest's archives must be in Mario Party 4's format and motion numbering:
 *   mdl0: file 0 the high model; mdl1: files 0, 1, 2 the three lower models; mot: MP4's motion list. */
#define CHAR_GUEST_SAVE(charNo) GWSystem.unk_6A[sizeof(GWSystem.unk_6A) - CHARNO_MAX + (charNo)]

static char *charGuestFile[CHAR_GUEST_MAX][3] = {
    { "data/toadmdl0.bin", "data/toadmdl1.bin", "data/toadmot.bin" },
    { "data/toadettemdl0.bin", "data/toadettemdl1.bin", "data/toadettemot.bin" },
    { "data/boomdl0.bin", "data/boomdl1.bin", "data/boomot.bin" },
    { "data/birdomdl0.bin", "data/birdomdl1.bin", "data/birdomot.bin" },
    { "data/drybonesmdl0.bin", "data/drybonesmdl1.bin", "data/drybonesmot.bin" },
    { "data/koopakidmdl0.bin", "data/koopakidmdl1.bin", "data/koopakidmot.bin" },
    { "data/bowsermdl0.bin", "data/bowsermdl1.bin", "data/bowsermot.bin" },
};

/* Lancelot (separate Lancelot build): a skin of the Bowser guest. Holding Z while picking Bowser
 * stores character CHARNO_MAX + CHAR_GUEST_LANCELOT; CharGuestCfgAssign keeps the guest = Bowser (so the
 * voice, art, Bowser Suit head lookup and every guest table stay Bowser's) and sets CHAR_GUEST_SKIN_LANCELOT
 * in the guest byte, which swaps only the model, motion and move archives for his own. */
#define CHAR_GUEST_SKIN_LANCELOT 0x40
/* Shadow (Kyle 2026-12-13): a skin of Lancelot. The guest byte keeps CHAR_GUEST_SKIN_LANCELOT (so his model,
 * moves, voice, orb and COM rows stay Lancelot's) and adds this bit: only the name and the pictures change
 * (data/shadowart.bin = lancelotart.bin with Shadow's pictures; data/shadowsel.bin for the select screens). */
#define CHAR_GUEST_SKIN_SHADOW 0x80
#define CHAR_SHADOW_ART_FILE "data/shadowart.bin"
/* v17z266: Shadow's own body (shadow-test2.zip, tools/mkshadowmdl.py). His model has Lancelot's exact skeleton,
 * so Lancelot's moves (lancelotmot.bin, lancelotmg.bin, mp7mot_lancelot.bin) play on him unchanged. */
static char *charShadowFile[2] = { "data/shadowmdl0.bin", "data/shadowmdl1.bin" };
#define CHAR_GUEST_ID(save) ((save) & 0x0F)
/* Koopa Kid colours (Kyle 2026-12-11): bits 4-5 of Koopa Kid's guest byte hold his colour (0 Normal, 1 Red,
 * 2 Green, 3 Blue). Guest numbers only reach 7, so the guest id needs four bits. */
#define CHAR_GUEST_COLOR(save) (((save) >> 4) & 3)
static char *charKoopaKidColorFile[KOOPA_KID_COLOR_MAX - 1][2] = {
    { "data/koopakidrmdl0.bin", "data/koopakidrmdl1.bin" },
    { "data/koopakidgmdl0.bin", "data/koopakidgmdl1.bin" },
    { "data/koopakidbmdl0.bin", "data/koopakidbmdl1.bin" },
};
static char *charKoopaKidColorArt[KOOPA_KID_COLOR_MAX - 1] = {
    "data/koopakidrart.bin", "data/koopakidgart.bin", "data/koopakidbart.bin",
};
static char *charLancelotFile[3] = { "data/lancelotmdl0.bin", "data/lancelotmdl1.bin", "data/lancelotmot.bin" };
#define CHAR_LANCELOT_MG_FILE "data/lancelotmg.bin"
#define CHAR_LANCELOT_MP7MOT_FILE "data/mp7mot_lancelot.bin"
#define CHAR_LANCELOT_ART_FILE "data/lancelotart.bin"
/* Pangoro (Kyle 2026-12-13): hidden behind Dry Bones's select slot (hold Z when picking Dry Bones). He wears
 * Dry Bones's guest place the way Lancelot wears Bowser's: this bit in Dry Bones's guest byte swaps the
 * model, motion, minigame-move, MP7-move and picture archives for his own. Bits 4-5 are Koopa Kid's colour
 * in HIS guest byte only, so 0x10 is free in Dry Bones's. Only one of the two can play (one select slot). */
#define CHAR_GUEST_SKIN_PANGORO 0x10
/* v17z416: bits 4-5 of Dry Bones's byte are one number now: 1 Pangoro, 2 and 3 his Koopa Troopa bodies (below) */
#define CHAR_GUEST_IS_PANGORO(save) (CHAR_GUEST_ID(save) - 1 == CHAR_GUEST_DRYBONES && ((save) & 0x30) == CHAR_GUEST_SKIN_PANGORO)
static char *charPangoroFile[3] = { "data/pangoromdl0.bin", "data/pangoromdl1.bin", "data/pangoromot.bin" };
#define CHAR_PANGORO_MG_FILE "data/pangoromg.bin"
#define CHAR_PANGORO_MP7MOT_FILE "data/mp7mot_pangoro.bin"
#define CHAR_PANGORO_ART_FILE "data/pangoroart.bin"

/* N64 skins (Kyle 2026-12-20): each of the eight heroes can wear his or her Mario Party 3 (Nintendo 64) body.
 * It is the hero's own skeleton with the N64 body parts on its bones (n64-skins/tools/n64skin.py), so every
 * move of that hero plays on it unchanged: only the two model archives are swapped (data/<hero>n64mdl0.bin,
 * data/<hero>n64mdl1.bin), the motion archive, voice, pictures and everything else stay the hero's.
 * The skin is bit CHAR_SKIN_N64 in the hero's OWN guest byte with guest id 0 (CharGuestGet stays
 * CHAR_GUEST_NONE, so the rest of the game sees the plain hero). Bits 4-5 mean a Koopa Kid colour only in a
 * byte whose guest id is Koopa Kid's, and 0x10 Pangoro only with Dry Bones's, so 0x20 is free with id 0. */
#define CHAR_SKIN_N64 0x20
#define CHAR_SAVE_IS_N64(save) (CHAR_GUEST_ID(save) == 0 && ((save) & CHAR_SKIN_N64))
static char *charN64File[CHARNO_MAX][2] = {
    { "data/marion64mdl0.bin", "data/marion64mdl1.bin" },
    { "data/luigin64mdl0.bin", "data/luigin64mdl1.bin" },
    { "data/peachn64mdl0.bin", "data/peachn64mdl1.bin" },
    { "data/yoshin64mdl0.bin", "data/yoshin64mdl1.bin" },
    { "data/warion64mdl0.bin", "data/warion64mdl1.bin" },
    { "data/donkeyn64mdl0.bin", "data/donkeyn64mdl1.bin" },
    { "data/daisyn64mdl0.bin", "data/daisyn64mdl1.bin" },
    { "data/waluigin64mdl0.bin", "data/waluigin64mdl1.bin" },
};
/* v17z416 (Kyle 2026-12-20): the guests' other bodies. Toad, Boo and Bowser wear their Mario Party 3 bodies,
 * Koopa Kid wears MP3's Baby Bowser, and Dry Bones can be a Koopa Troopa: skin 1 = Mario Party 4's own
 * Koopa Troopa (the board host, bguest.bin), skin 2 = MP3's. Each is the guest's own skeleton with the other
 * body on its bones (n64-skins/tools/guestskin.py), so only the two model archives change (file 3 of the
 * mdl1 archive is still the guest's Bowser Suit head); moves, voice, pictures, name stay the guest's.
 * In the guest byte: Toad, Boo, Bowser bit 0x20; Dry Bones bits 4-5 = 2 (MP4 Koopa Troopa) or 3 (N64 one),
 * 1 stays Pangoro; Koopa Kid bit 0x80 (bits 4-5 are his colour; 0x80 means Shadow only next to Lancelot's
 * 0x40, which only Bowser's byte ever has). Select slots: 0-7 the heroes, 8 + guest the guests. */
#define CHAR_SKIN_SLOT_MAX (CHARNO_MAX + CHAR_GUEST_MAX)
#define CHAR_GUEST_SKIN_MAX 2
#define CHAR_GUEST_SKIN_KK_N64 0x80
static char *charGuestSkinFile[CHAR_GUEST_MAX][CHAR_GUEST_SKIN_MAX][2] = {
    { { "data/toadn64mdl0.bin", "data/toadn64mdl1.bin" }, { NULL, NULL } },
    { { NULL, NULL }, { NULL, NULL } },
    { { "data/boon64mdl0.bin", "data/boon64mdl1.bin" }, { NULL, NULL } },
    { { NULL, NULL }, { NULL, NULL } },
    { { "data/koopamdl0.bin", "data/koopamdl1.bin" }, { "data/koopan64mdl0.bin", "data/koopan64mdl1.bin" } },
    { { "data/koopakidn64mdl0.bin", "data/koopakidn64mdl1.bin" }, { NULL, NULL } },
    { { "data/bowsern64mdl0.bin", "data/bowsern64mdl1.bin" }, { NULL, NULL } },
};
/* v17z420 (Kyle 2026-12-20): the N64 bodies play their own Mario Party 3 standing, walking and running
 * moves. data/<name>n64mot.bin is the character's whole motion archive with those moves swapped in (made on
 * the build machine by n64-skins/tools/mkn64mot.py from the character's own archive + a small overlay), so
 * it is the third archive of the skin. Missing on the disc = the character's own moves, as before. */
static char *charN64MotFile[CHARNO_MAX] = {
    "data/marion64mot.bin", "data/luigin64mot.bin", "data/peachn64mot.bin", "data/yoshin64mot.bin",
    "data/warion64mot.bin", "data/donkeyn64mot.bin", "data/daisyn64mot.bin", "data/waluigin64mot.bin",
};
static char *charGuestSkinMotFile[CHAR_GUEST_MAX][CHAR_GUEST_SKIN_MAX] = {
    { "data/toadn64mot.bin", NULL },
    { NULL, NULL },
    { "data/boon64mot.bin", NULL }, /* 2026-12-21: MP3 Boo's own float, bob and sway */
    { NULL, NULL },
    { NULL, "data/koopan64mot.bin" },
    { "data/koopakidn64mot.bin", NULL },
    { "data/bowsern64mot.bin", NULL },
};
/* v17z420: the N64 bodies' own pictures (board icon with its three faces, roulette head, turn emblem,
 * results faces), in the guests' art archive layout (CharGuestArtSync). A guest's is its whole art archive
 * with those pictures swapped (so its minigame moves stay), read through the guest's own art folder number.
 * A hero's holds only the pictures and is read through the art folder number of a guest nobody plays
 * (four players, seven folders: one is always free). Missing on the disc = the usual pictures. */
static char *charN64ArtFile[CHARNO_MAX] = {
    "data/marion64art.bin", "data/luigin64art.bin", "data/peachn64art.bin", "data/yoshin64art.bin",
    "data/warion64art.bin", "data/donkeyn64art.bin", "data/daisyn64art.bin", "data/waluigin64art.bin",
};
static char *charGuestSkinArtFile[CHAR_GUEST_MAX][CHAR_GUEST_SKIN_MAX] = {
    { "data/toadn64art.bin", NULL },
    { NULL, NULL },
    { "data/boon64art.bin", NULL },
    { NULL, NULL },
    { "data/koopaart.bin", "data/koopan64art.bin" },
    { "data/koopakidn64art.bin", NULL },
    { "data/bowsern64art.bin", NULL },
};
static u8 charSkinPick[CHAR_SKIN_SLOT_MAX]; /* select screen: the skin picked for each slot (CharSkinPickSet) */

/* the skin number in a guest byte: 0 = the guest's own body */
static s16 CharGuestSkinOf(s16 want)
{
    if (want & CHAR_GUEST_SKIN_LANCELOT) {
        return 0;
    }
    switch (CHAR_GUEST_ID(want) - 1) {
        case CHAR_GUEST_TOAD:
        case CHAR_GUEST_BOO:
        case CHAR_GUEST_BOWSER:
            return (want & CHAR_SKIN_N64) ? 1 : 0;
        case CHAR_GUEST_DRYBONES:
            return ((want & 0x30) == 0x20) ? 1 : ((want & 0x30) == 0x30) ? 2 : 0;
        case CHAR_GUEST_KOOPAKID:
            return (want & CHAR_GUEST_SKIN_KK_N64) ? 1 : 0;
    }
    return 0;
}

/* the bits that put this skin in the guest's byte */
static s16 CharGuestSkinBits(s16 guest, s16 skin)
{
    if (skin <= 0) {
        return 0;
    }
    if (guest == CHAR_GUEST_KOOPAKID) {
        return CHAR_GUEST_SKIN_KK_N64;
    }
    if (guest == CHAR_GUEST_DRYBONES) {
        return (skin == 2) ? 0x30 : 0x20;
    }
    return CHAR_SKIN_N64;
}

static s8 charGuestAvailCache[12];
static s8 charGuestSkinAvailCache[CHAR_GUEST_MAX][CHAR_GUEST_SKIN_MAX];
static s8 charSkinN64AvailCache[CHAR_SKIN_SLOT_MAX];
static s8 charGuestArtDefer;
static s8 charGuestArtDirty;

static BOOL CharGuestSkinAvailable(s16 guest, s16 skin)
{
    BOOL ok;

    if (guest < 0 || guest >= CHAR_GUEST_MAX || skin < 1 || skin > CHAR_GUEST_SKIN_MAX || charGuestSkinFile[guest][skin - 1][0] == NULL) {
        return FALSE;
    }
    if (charGuestSkinAvailCache[guest][skin - 1] != 0) {
        return charGuestSkinAvailCache[guest][skin - 1] > 0;
    }
    ok = DVDConvertPathToEntrynum(charGuestSkinFile[guest][skin - 1][0]) != -1
        && DVDConvertPathToEntrynum(charGuestSkinFile[guest][skin - 1][1]) != -1 && CharGuestAvailable(guest);
    charGuestSkinAvailCache[guest][skin - 1] = ok ? 1 : -1;
    return ok;
}

/* The other bodies on the disc for a select slot (0-7 a hero, 8 + guest a guest): bit 0 = skin 1, bit 1 =
 * skin 2; 0 = none. (A hero has only skin 1, the N64 body.) */
BOOL CharSkinN64Available(s16 charNo)
{
    s32 mask = 0;
    s16 skin;

    if (charNo < 0 || charNo >= CHAR_SKIN_SLOT_MAX) {
        return FALSE;
    }
    if (charSkinN64AvailCache[charNo] != 0) {
        return charSkinN64AvailCache[charNo] - 1;
    }
    if (charNo < CHARNO_MAX) {
        mask = (DVDConvertPathToEntrynum(charN64File[charNo][0]) != -1 && DVDConvertPathToEntrynum(charN64File[charNo][1]) != -1) ? 1 : 0;
    } else {
        for (skin = 1; skin <= CHAR_GUEST_SKIN_MAX; skin++) {
            if (CharGuestSkinAvailable(charNo - CHARNO_MAX, skin)) {
                mask |= 1 << (skin - 1);
            }
        }
    }
    charSkinN64AvailCache[charNo] = (s8)(mask + 1);
    return mask;
}

/* select screen: skin 0 = the usual body, 1 (2) = the other ones; kept for CharGuestCfgAssign */
void CharSkinPickSet(s16 charNo, s32 skin)
{
    if (charNo >= 0 && charNo < CHAR_SKIN_SLOT_MAX) {
        charSkinPick[charNo] = (skin >= 1 && skin <= CHAR_GUEST_SKIN_MAX && (CharSkinN64Available(charNo) & (1 << (skin - 1)))) ? skin : 0;
    }
}

s32 CharSkinPickGet(s16 charNo)
{
    return (charNo >= 0 && charNo < CHAR_SKIN_SLOT_MAX) ? charSkinPick[charNo] : 0;
}

/* guest + 1 whose files each original character's archives are served from right now
 * (Lancelot build: plus CHAR_GUEST_SKIN_LANCELOT while he wears Bowser's place) */
static u8 charGuestNow[CHARNO_MAX]; /* Shadow: u8, bit 0x80 is used now */

static char *CharGuestFileName(s16 want, s16 i)
{
    if (want & CHAR_GUEST_SKIN_LANCELOT) {
        if ((want & CHAR_GUEST_SKIN_SHADOW) && i < 2) {
            return charShadowFile[i]; /* v17z266: Shadow's own body on Lancelot's skeleton */
        }
        return charLancelotFile[i];
    }
    if (CHAR_GUEST_IS_PANGORO(want)) {
        return charPangoroFile[i];
    }
    /* Koopa Kid in a colour: the same models with that colour's textures (motions are shared) */
    if (CHAR_GUEST_ID(want) - 1 == CHAR_GUEST_KOOPAKID && CHAR_GUEST_COLOR(want) != 0 && i < 2
        && DVDConvertPathToEntrynum(charKoopaKidColorFile[CHAR_GUEST_COLOR(want) - 1][i]) != -1) {
        return charKoopaKidColorFile[CHAR_GUEST_COLOR(want) - 1][i];
    }
    /* v17z416: the guest in another body: its two model archives (the moves are the guest's own) */
    if (i < 2 && CharGuestSkinOf(want) != 0 && charGuestSkinFile[CHAR_GUEST_ID(want) - 1][CharGuestSkinOf(want) - 1][i] != NULL) {
        return charGuestSkinFile[CHAR_GUEST_ID(want) - 1][CharGuestSkinOf(want) - 1][i];
    }
    /* v17z420: and its N64 moves when that archive is on the disc */
    if (i == 2 && CharGuestSkinOf(want) != 0 && charGuestSkinMotFile[CHAR_GUEST_ID(want) - 1][CharGuestSkinOf(want) - 1] != NULL
        && DVDConvertPathToEntrynum(charGuestSkinMotFile[CHAR_GUEST_ID(want) - 1][CharGuestSkinOf(want) - 1]) != -1) {
        return charGuestSkinMotFile[CHAR_GUEST_ID(want) - 1][CharGuestSkinOf(want) - 1];
    }
    return charGuestFile[CHAR_GUEST_ID(want) - 1][i];
}

/* TRUE when all three archives of the guest are on the disc */
BOOL CharGuestAvailable(s16 guest)
{
    s16 i;
    BOOL ok;

    if (guest >= 0 && guest < 12 && charGuestAvailCache[guest] != 0) {
        return charGuestAvailCache[guest] > 0;
    }
    if (guest == CHAR_GUEST_SHADOW) { /* Shadow: Lancelot's files + his own pictures */
        ok = DVDConvertPathToEntrynum(CHAR_SHADOW_ART_FILE) != -1 && DVDConvertPathToEntrynum(charShadowFile[0]) != -1
            && DVDConvertPathToEntrynum(charShadowFile[1]) != -1 && CharGuestAvailable(CHAR_GUEST_LANCELOT);
        charGuestAvailCache[guest] = ok ? 1 : -1;
        return ok;
    }
    if (guest == CHAR_GUEST_PANGORO) { /* Pangoro: his own three archives and his pictures; Dry Bones's slot */
        ok = TRUE;
        for (i = 0; i < 3; i++) {
            if (DVDConvertPathToEntrynum(charPangoroFile[i]) == -1) {
                ok = FALSE;
                break;
            }
        }
        if (ok) {
            ok = DVDConvertPathToEntrynum(CHAR_PANGORO_ART_FILE) != -1 && CharGuestAvailable(CHAR_GUEST_DRYBONES);
        }
        charGuestAvailCache[guest] = ok ? 1 : -1;
        return ok;
    }
    if (guest == CHAR_GUEST_LANCELOT) { /* Lancelot build: his files and Bowser's (he borrows Bowser's voice and art) */
        ok = TRUE;
        for (i = 0; i < 3; i++) {
            if (DVDConvertPathToEntrynum(charLancelotFile[i]) == -1) {
                ok = FALSE;
                break;
            }
        }
        if (ok) {
            ok = CharGuestAvailable(CHAR_GUEST_BOWSER);
        }
        charGuestAvailCache[guest] = ok ? 1 : -1;
        return ok;
    }
    if (guest < 0 || guest >= CHAR_GUEST_MAX) {
        return FALSE;
    }
    ok = TRUE;
    for (i = 0; i < 3; i++) {
        if (DVDConvertPathToEntrynum(charGuestFile[guest][i]) == -1) {
            ok = FALSE;
            break;
        }
    }
    charGuestAvailCache[guest] = ok ? 1 : -1;
    return ok;
}

/* v17z233: the guest whose character model is this model, or CHAR_GUEST_NONE */
s16 CharGuestOfModel(s16 modelId)
{
    s16 i;

    for (i = 0; i < CHARNO_MAX; i++) {
        if (charWork[i].modelId == modelId && modelId != HU3D_MODELID_NONE) {
            return CharGuestGet(i);
        }
    }
    return CHAR_GUEST_NONE;
}

HU3DMODELID CharModelIdGet(s16 charNo)
{
    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return HU3D_MODELID_NONE;
    }
    return charWork[charNo].modelId;
}

/* the skin this character number wears in this game: 0 = Mario Party 4 body, 1 = N64 body */
s32 CharSkinGet(s16 charNo)
{
    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return 0;
    }
    if (CHAR_GUEST_ID(CHAR_GUEST_SAVE(charNo)) != 0) {
        return CharGuestSkinOf(CHAR_GUEST_SAVE(charNo)); /* v17z421: a guest's other body (1, 2); Dry Bones: Koopa Troopa */
    }
    return CHAR_SAVE_IS_N64(CHAR_GUEST_SAVE(charNo)) ? 1 : 0;
}

/* The guest wearing this character number, or CHAR_GUEST_NONE */
s16 CharGuestGet(s16 charNo)
{
    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return CHAR_GUEST_NONE;
    }
    return CHAR_GUEST_ID(CHAR_GUEST_SAVE(charNo)) - 1;
}

/* Lancelot build: TRUE when this character number is Bowser's guest place worn by Lancelot */
BOOL CharGuestIsLancelot(s16 charNo)
{
    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return FALSE;
    }
    return (CHAR_GUEST_SAVE(charNo) & CHAR_GUEST_SKIN_LANCELOT) != 0;
}

/* Shadow: TRUE when Lancelot's place is worn by Shadow */
BOOL CharGuestIsShadow(s16 charNo)
{
    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return FALSE;
    }
    return (CHAR_GUEST_SAVE(charNo) & (CHAR_GUEST_SKIN_LANCELOT | CHAR_GUEST_SKIN_SHADOW)) == (CHAR_GUEST_SKIN_LANCELOT | CHAR_GUEST_SKIN_SHADOW);
}

/* Pangoro: TRUE when this character number is Dry Bones's guest place worn by Pangoro */
BOOL CharGuestIsPangoro(s16 charNo)
{
    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return FALSE;
    }
    return CHAR_GUEST_IS_PANGORO(CHAR_GUEST_SAVE(charNo)) != 0;
}

/* The name a text box should print for this character number: the guest's own (Lancelot when he wears
 * Bowser's guest place), or NULL when no guest wears it (window.c HuWinInsertMesSet) */
char *CharGuestNameGet(s16 charNo)
{
    static char *names[CHAR_GUEST_MAX] = { "Toad", "Toadette", "Boo", "Birdo", "Dry Bones", "Koopa Kid", "Bowser" };
    s16 guest = CharGuestGet(charNo);

    if (guest < 0 || guest >= CHAR_GUEST_MAX) {
        return NULL;
    }
    if (guest == CHAR_GUEST_BOWSER && CharGuestIsShadow(charNo)) {
        return "Shadow";
    }
    if (guest == CHAR_GUEST_BOWSER && CharGuestIsLancelot(charNo)) {
        return "Lancelot";
    }
    if (guest == CHAR_GUEST_DRYBONES && CharGuestIsPangoro(charNo)) {
        return "Pangoro";
    }
    if (guest == CHAR_GUEST_DRYBONES && CharSkinGet(charNo) != 0) {
        return "Koopa Troopa"; /* v17z421 (Kyle 2026-12-20): Dry Bones in a Koopa Troopa body is Koopa Troopa */
    }
    return names[guest];
}

static char *charGuestArtFile[CHAR_GUEST_MAX] = {
    "data/toadart.bin", "data/toadetteart.bin", "data/booart.bin", "data/birdoart.bin",
    "data/drybonesart.bin", "data/koopakidart.bin", "data/bowserart.bin",
};
static void CharGuestArtSync(void);
static void CharGuestMgCacheWarm(s16 want);

static void CharGuestArtSyncMaybe(void)
{
    if (charGuestArtDefer) {
        charGuestArtDirty = 1;
    } else {
        CharGuestArtSync();
    }
}
static s32 charN64HostDir = -1; /* v17z425 */
/* v17z210: a guest's own Mario Party 7 moves for the MP7 minigames (tools/mp7/make_mp7mot.py; Bowser's
 * come with the guest data). Served in place of the borrowed hero's data/mp7mot_<hero>.bin. Optional. */
static char *charGuestMp7MotFile[CHAR_GUEST_MAX] = {
    "data/mp7mot_toad.bin", "data/mp7mot_toadette.bin", "data/mp7mot_boo.bin", "data/mp7mot_birdo.bin",
    "data/mp7mot_drybones.bin", "data/mp7mot_koopakid.bin", "data/mp7mot_bowser.bin",
};

static void CharGuestMp7MotSync(s16 charNo, s16 want)
{
    s32 dir = DATADIR_MP7MOT0 + (charNo << 16);

    HuDataDirAliasSet(dir, NULL);
    /* v17z233: Koopa Kid only hosts in MP7; MP7's minikoopa.bin has host numbering, so its "moves"
     * were other files (4-byte stubs) = Koopa Kid T-posed in Royal Rumpus. He uses MP4's idle for
     * MP7-only moves now, like Donkey Kong (lib mp7data.c Mp7MotArcPresent). */
    if (want & CHAR_GUEST_SKIN_LANCELOT) {
        if (DVDConvertPathToEntrynum(CHAR_LANCELOT_MP7MOT_FILE) != -1) {
            HuDataDirAliasSet(dir, CHAR_LANCELOT_MP7MOT_FILE);
        }
        return;
    }
    if (CHAR_GUEST_IS_PANGORO(want)) {
        /* Pangoro: his MP7 moves when made; without them the borrowed hero's moves (other joint names) leave him
         * standing in his bind pose, so Dry Bones's are no better: nothing is aliased */
        if (DVDConvertPathToEntrynum(CHAR_PANGORO_MP7MOT_FILE) != -1) {
            HuDataDirAliasSet(dir, CHAR_PANGORO_MP7MOT_FILE);
        }
        return;
    }
    if (CHAR_GUEST_ID(want) - 1 == CHAR_GUEST_KOOPAKID) {
        /* v17z288: MP7's character moves fitted to Koopa Kid's own skeleton (Mario numbering, made from
         * MP7 Luigi in world space, new-characters/src/fitkk.py): his Bubble Brawl punch and the other
         * MP7-only moves. The old mp7mot_koopakid.bin (host numbering) stays ignored. */
        if (DVDConvertPathToEntrynum("data/mp7mot_koopakid2.bin") != -1) {
            HuDataDirAliasSet(dir, "data/mp7mot_koopakid2.bin");
        }
        return;
    }
    if (CHAR_GUEST_ID(want) > 0 && CHAR_GUEST_ID(want) <= CHAR_GUEST_MAX
        && DVDConvertPathToEntrynum(charGuestMp7MotFile[CHAR_GUEST_ID(want) - 1]) != -1) {
        HuDataDirAliasSet(dir, charGuestMp7MotFile[CHAR_GUEST_ID(want) - 1]);
    }
}

/* Retargeted N64 (MP1/MP2/MP3) motion archives for heroes, guests, and custom characters. */
static const char *charHeroN64MotFile[3][CHARNO_MAX] = {
    {
        "data/mp1mot_mario.bin", "data/mp1mot_luigi.bin", "data/mp1mot_peach.bin", "data/mp1mot_yoshi.bin",
        "data/mp1mot_wario.bin", "data/mp1mot_donkey.bin", "data/mp1mot_daisy.bin", "data/mp1mot_waluigi.bin"
    },
    {
        "data/mp2mot_mario.bin", "data/mp2mot_luigi.bin", "data/mp2mot_peach.bin", "data/mp2mot_yoshi.bin",
        "data/mp2mot_wario.bin", "data/mp2mot_donkey.bin", "data/mp2mot_daisy.bin", "data/mp2mot_waluigi.bin"
    },
    {
        "data/mp3mot_mario.bin", "data/mp3mot_luigi.bin", "data/mp3mot_peach.bin", "data/mp3mot_yoshi.bin",
        "data/mp3mot_wario.bin", "data/mp3mot_donkey.bin", "data/mp3mot_daisy.bin", "data/mp3mot_waluigi.bin"
    }
};

static const char *charGuestN64MotFile[3][CHAR_GUEST_MAX] = {
    {
        "data/mp1mot_toad.bin", "data/mp1mot_toadette.bin", "data/mp1mot_boo.bin", "data/mp1mot_birdo.bin",
        "data/mp1mot_drybones.bin", "data/mp1mot_koopakid.bin", "data/mp1mot_bowser.bin"
    },
    {
        "data/mp2mot_toad.bin", "data/mp2mot_toadette.bin", "data/mp2mot_boo.bin", "data/mp2mot_birdo.bin",
        "data/mp2mot_drybones.bin", "data/mp2mot_koopakid.bin", "data/mp2mot_bowser.bin"
    },
    {
        "data/mp3mot_toad.bin", "data/mp3mot_toadette.bin", "data/mp3mot_boo.bin", "data/mp3mot_birdo.bin",
        "data/mp3mot_drybones.bin", "data/mp3mot_koopakid.bin", "data/mp3mot_bowser.bin"
    }
};

static const char *charLancelotN64MotFile[3] = {
    "data/mp1mot_lancelot.bin", "data/mp2mot_lancelot.bin", "data/mp3mot_lancelot.bin"
};

static const char *charPangoroN64MotFile[3] = {
    "data/mp1mot_pangoro.bin", "data/mp2mot_pangoro.bin", "data/mp3mot_pangoro.bin"
};

static const char *CharGuestN64MotPathGet(s16 want, s32 game)
{
    s16 guestId;

    if (game < 1 || game > 3) {
        return NULL;
    }
    if (want & CHAR_GUEST_SKIN_LANCELOT) {
        return charLancelotN64MotFile[game - 1];
    }
    if (CHAR_GUEST_IS_PANGORO(want)) {
        return charPangoroN64MotFile[game - 1];
    }
    guestId = CHAR_GUEST_ID(want);
    if (guestId > 0 && guestId <= CHAR_GUEST_MAX) {
        return charGuestN64MotFile[game - 1][guestId - 1];
    }
    return NULL;
}

static void CharGuestN64MotSyncOne(s32 baseDir, s16 charNo, s16 want, s32 game)
{
    s32 dir;
    const char *path;

    dir = baseDir + (charNo << 16);
    HuDataDirAliasSet(dir, NULL);
    if (want == 0 || want == CHAR_SKIN_N64) {
        return;
    }
    path = CharGuestN64MotPathGet(want, game);
    if (path != NULL && DVDConvertPathToEntrynum((char *)path) != -1) {
        HuDataDirAliasSet(dir, (char *)path);
    }
}

static void CharGuestN64MotSync(s16 charNo, s16 want)
{
    CharGuestN64MotSyncOne(DATADIR_MP1MOT0, charNo, want, 1);
    CharGuestN64MotSyncOne(DATADIR_MP2MOT0, charNo, want, 2);
    CharGuestN64MotSyncOne(DATADIR_MP3MOT0, charNo, want, 3);
}

static void CharGuestSync(s16 charNo);

const char *CharN64MotFileGet(s32 charNo, s32 game)
{
    s16 want;
    const char *path;

    if (charNo < 0 || charNo >= CHARNO_MAX || game < 1 || game > 3) {
        return NULL;
    }
    CharGuestSync((s16)charNo);
    want = CHAR_GUEST_SAVE(charNo);
    if (CHAR_GUEST_ID(want) == 0) {
        path = charHeroN64MotFile[game - 1][charNo];
    } else {
        path = CharGuestN64MotPathGet(want, game);
    }
    if (path != NULL && DVDConvertPathToEntrynum((char *)path) != -1) {
        return path;
    }
    return NULL;
}

static void CharGuestSync(s16 charNo)
{
    s16 want;
    s16 i;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    want = CHAR_GUEST_SAVE(charNo);
    if (want == charGuestNow[charNo]) {
        return;
    }
    if (want & CHAR_GUEST_SKIN_LANCELOT) {
        if (CHAR_GUEST_ID(want) - 1 != CHAR_GUEST_BOWSER || !CharGuestAvailable(CHAR_GUEST_LANCELOT)) {
            want = CHAR_GUEST_ID(want); /* no Lancelot files: plain Bowser */
            CHAR_GUEST_SAVE(charNo) = want;
        }
        else if ((want & CHAR_GUEST_SKIN_SHADOW) && !CharGuestAvailable(CHAR_GUEST_SHADOW)) {
            want &= ~CHAR_GUEST_SKIN_SHADOW; /* no Shadow pictures: plain Lancelot */
            CHAR_GUEST_SAVE(charNo) = want;
        }
    }
    else if ((want & CHAR_GUEST_SKIN_SHADOW) && CHAR_GUEST_ID(want) - 1 != CHAR_GUEST_KOOPAKID) {
        want &= ~CHAR_GUEST_SKIN_SHADOW; /* Shadow only ever rides on Lancelot (v17z416: in Koopa Kid's byte the bit is his N64 body) */
        CHAR_GUEST_SAVE(charNo) = want;
    }
    if (CHAR_GUEST_IS_PANGORO(want) && !CharGuestAvailable(CHAR_GUEST_PANGORO)) {
        want &= ~CHAR_GUEST_SKIN_PANGORO; /* no Pangoro files: plain Dry Bones */
        CHAR_GUEST_SAVE(charNo) = want;
    }
    if (CHAR_GUEST_ID(want) == 0) {
        /* no guest in this number: the hero, in the MP4 body or (N64 skins) the N64 one */
        want = ((want & CHAR_SKIN_N64) && CharSkinN64Available(charNo)) ? CHAR_SKIN_N64 : 0;
        CHAR_GUEST_SAVE(charNo) = want;
    }
    else if (CHAR_GUEST_ID(want) > CHAR_GUEST_MAX || !CharGuestAvailable(CHAR_GUEST_ID(want) - 1)) {
        want = 0;
        CHAR_GUEST_SAVE(charNo) = 0;
    }
    else if (CharGuestSkinOf(want) != 0 && !CharGuestSkinAvailable(CHAR_GUEST_ID(want) - 1, CharGuestSkinOf(want))) {
        /* v17z416: the other body's files are gone: the guest's own body */
        want &= ~CharGuestSkinBits(CHAR_GUEST_ID(want) - 1, CharGuestSkinOf(want));
        CHAR_GUEST_SAVE(charNo) = want;
    }
    if (want == charGuestNow[charNo]) {
        return;
    }
    CharDataClose(charNo);
    if (want == CHAR_SKIN_N64) {
        /* N64 skins: only the two model archives change; the hero keeps the motion archive, MP7 moves and art */
        if (HuDataDirAliasSet(charDirTbl[charNo][0], charN64File[charNo][0])
            && HuDataDirAliasSet(charDirTbl[charNo][1], charN64File[charNo][1])) {
            /* v17z420: the hero's motion archive with the N64 stand/walk/run, when it is on the disc */
            if (DVDConvertPathToEntrynum(charN64MotFile[charNo]) == -1 || !HuDataDirAliasSet(charDirTbl[charNo][2], charN64MotFile[charNo])) {
                HuDataDirAliasSet(charDirTbl[charNo][2], NULL);
                OSReport("n64 skin: character %d keeps its own moves (no %s)\n", charNo, charN64MotFile[charNo]);
            }
            CharGuestMp7MotSync(charNo, 0);
            CharGuestN64MotSync(charNo, 0);
            charGuestNow[charNo] = want;
            CharGuestArtSyncMaybe();
            OSReport("n64 skin: character %d wears the N64 body\n", charNo);
            return;
        }
        HuDataDirAliasSet(charDirTbl[charNo][0], NULL);
        HuDataDirAliasSet(charDirTbl[charNo][1], NULL);
        want = 0; /* table full or archive busy: the MP4 body */
        CHAR_GUEST_SAVE(charNo) = 0;
        OSReport("n64 skin: character %d could not switch archives, MP4 body\n", charNo);
    }
    for (i = 0; i < 3; i++) {
        if (!HuDataDirAliasSet(charDirTbl[charNo][i], (want != 0) ? CharGuestFileName(want, i) : NULL)) {
            /* table full or archive busy: the character plays as itself */
            while (i >= 0) {
                HuDataDirAliasSet(charDirTbl[charNo][i], NULL);
                i--;
            }
            CHAR_GUEST_SAVE(charNo) = 0;
            charGuestNow[charNo] = 0;
            CharGuestMp7MotSync(charNo, 0);
            CharGuestN64MotSync(charNo, 0);
            CharGuestArtSyncMaybe();
            return;
        }
    }
    CharGuestMp7MotSync(charNo, want);
    CharGuestN64MotSync(charNo, want);
    charGuestNow[charNo] = want;
    if (want != 0) {
        CharGuestMgCacheWarm(want);
    }
    CharGuestArtSyncMaybe(); /* v17z121 */
    if (want != 0 && CharGuestSkinOf(want) != 0) {
        OSReport("guest skin: character %d (guest %d) wears body %d\n", charNo, CHAR_GUEST_ID(want) - 1, CharGuestSkinOf(want));
    }
}

/* v17z119: the guest's head-only model for the Bowser Suit: file 3 of its board model archive
 * (guests-test2.zip on). -1 when this character number is not a guest. */
s32 CharGuestHeadDataNum(s16 charNo)
{
    CharGuestSync(charNo);
    if (CharGuestGet(charNo) == CHAR_GUEST_NONE) {
        return -1;
    }
    if (charGuestNow[charNo] == 0) {
        return -1;
    }
    return charDirTbl[charNo][1] | 3;
}

/* v17z121: rebuild data.c's redirect list: for every character number a guest wears now, each set
 * its art archive lists (file 0: count, then base data number, first file, stride, files per
 * character) answers reads of "base + character * stride + n" with the guest's own picture. */
static void CharGuestArtSync(void)
{
    s16 charNo;
    u32 *index;
    u32 i, j;
    s32 dir;
    s32 guestUsed = 0;
    s16 skin;
    char *slotFile[CHAR_GUEST_MAX];

    HuDataRedirectClear();
    /* v17z420: every art folder back to its own file (Lancelot, Pangoro, Koopa Kid colours, N64 bodies) */
    for (i = 0; i < CHAR_GUEST_MAX; i++) {
        HuDataDirAliasSet(DATADIR_GUESTART0 + (i << 16), NULL);
        slotFile[i] = NULL;
    }
    for (charNo = 0; charNo < CHARNO_MAX; charNo++) {
        char *artFile = NULL;
        s16 prefSlot = -1;
        s16 slot = -1;

        if (CHAR_GUEST_ID(charGuestNow[charNo]) == 0) {
            /* the hero itself. v17z420: in the N64 body, the N64 body's pictures through a free art folder */
            if (charGuestNow[charNo] != CHAR_SKIN_N64 || DVDConvertPathToEntrynum(charN64ArtFile[charNo]) == -1) {
                continue;
            }
            artFile = charN64ArtFile[charNo];
        }
        else {
            s16 guest = CHAR_GUEST_ID(charGuestNow[charNo]) - 1;
            prefSlot = guest;
            skin = CharGuestSkinOf(charGuestNow[charNo]);
            if (skin != 0 && charGuestSkinArtFile[guest][skin - 1] != NULL
                && DVDConvertPathToEntrynum(charGuestSkinArtFile[guest][skin - 1]) != -1) {
                /* v17z420: the guest in another body: its art archive with that body's pictures */
                artFile = charGuestSkinArtFile[guest][skin - 1];
            }
            else if ((charGuestNow[charNo] & CHAR_GUEST_SKIN_LANCELOT) && DVDConvertPathToEntrynum(CHAR_LANCELOT_ART_FILE) != -1) {
                /* Lancelot / Shadow: their own pictures and minigame moves (same archive layout) */
                artFile = ((charGuestNow[charNo] & CHAR_GUEST_SKIN_SHADOW) && DVDConvertPathToEntrynum(CHAR_SHADOW_ART_FILE) != -1)
                    ? CHAR_SHADOW_ART_FILE : CHAR_LANCELOT_ART_FILE;
            }
            else if (CHAR_GUEST_IS_PANGORO(charGuestNow[charNo]) && DVDConvertPathToEntrynum(CHAR_PANGORO_ART_FILE) != -1) {
                /* Pangoro: his pictures and minigame-art moves */
                artFile = CHAR_PANGORO_ART_FILE;
            }
            else if (guest == CHAR_GUEST_KOOPAKID && CHAR_GUEST_COLOR(charGuestNow[charNo]) != 0
                && DVDConvertPathToEntrynum(charKoopaKidColorArt[CHAR_GUEST_COLOR(charGuestNow[charNo]) - 1]) != -1) {
                /* Koopa Kid colours: his pictures in his colour */
                artFile = charKoopaKidColorArt[CHAR_GUEST_COLOR(charGuestNow[charNo]) - 1];
            }
            else if (DVDConvertPathToEntrynum(charGuestArtFile[guest]) != -1) {
                artFile = charGuestArtFile[guest];
            }
            else {
                continue;
            }
        }
        /* Allocate a non-colliding DATADIR_GUESTART slot per distinct art archive so characters
         * sharing a base guest ID (Bowser + Lancelot + Shadow, Dry Bones + Pangoro + Koopa, or
         * multiple Koopa Kid colors / N64 skins) never overwrite each other's motion redirects. */
        for (i = 0; i < CHAR_GUEST_MAX; i++) {
            if (slotFile[i] != NULL && strcmp(slotFile[i], artFile) == 0) {
                slot = i;
                break;
            }
        }
        if (slot < 0) {
            if (prefSlot >= 0 && prefSlot < CHAR_GUEST_MAX && !(guestUsed & (1 << prefSlot))) {
                slot = prefSlot;
            }
            else {
                for (i = 0; i < CHAR_GUEST_MAX; i++) {
                    if (!(guestUsed & (1 << i))) {
                        slot = i;
                        break;
                    }
                }
            }
            if (slot < 0) {
                continue;
            }
            dir = DATADIR_GUESTART0 + (slot << 16);
            if (strcmp(artFile, charGuestArtFile[slot]) != 0 && !HuDataDirAliasSet(dir, artFile)) {
                continue;
            }
            guestUsed |= 1 << slot;
            slotFile[slot] = artFile;
        }
        else {
            dir = DATADIR_GUESTART0 + (slot << 16);
        }
        index = HuDataReadNumHeapShortForce(dir, HU_MEMNUM_OVL, HEAP_MODEL);
        if (!index) {
            continue;
        }
        for (i = 0; i < index[0]; i++) {
            u32 *e = &index[1 + i * 4];
            /* v17z414 (Kyle 12-20, Team Treasure Trek crash with guests): the guests' art lists 4 m429 rows
               (files 0x11/0x19/0x21/0x29 + character) found by scanmg as character move runs, but those are
               m429's stage models (0x10-0x30: chests 0x24-0x2B, 0x22/0x23...). A guest in Yoshi's place made
               chest 0x24 one of his moves = Hu3DModelCreate on a motion file, root NULL, crash in MDObjCall.
               m429's character moves are files 0x00-0x0F (its own table), so these rows are skipped. */
            if ((e[0] & 0xFFFF0000) == DATADIR_M429) {
                continue;
            }
            for (j = 0; j < e[3]; j++) {
                HuDataRedirectSet(e[0] + charNo * e[2] + j, dir | (e[1] + j));
            }
        }
        HuMemDirectFree(index);
    }
    /* v17z425: the board hosts' and Bowser's N64 bodies (data/n64host.bin) through an art folder nobody uses */
    charN64HostDir = -1;
    if (DVDConvertPathToEntrynum("data/n64host.bin") != -1) {
        for (i = 0; i < CHAR_GUEST_MAX; i++) {
            if (!(guestUsed & (1 << i))) {
                if (HuDataDirAliasSet(DATADIR_GUESTART0 + (i << 16), "data/n64host.bin")) {
                    charN64HostDir = DATADIR_GUESTART0 + (i << 16);
                }
                break;
            }
        }
    }
}

/* v17z425 (Kyle 2026-12-20: "there should also be a rule somewhere that can enable n64 board hosts and bowser on
 * the bowser spaces", "something more tied to characters", card: "Half or more players are N64"). */
BOOL CharN64BodyIs(s16 charNo)
{
    s16 save;
    s16 skin;
    char *name;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return FALSE;
    }
    save = CHAR_GUEST_SAVE(charNo);
    if (CHAR_GUEST_ID(save) == 0) {
        return CHAR_SAVE_IS_N64(save) ? TRUE : FALSE;
    }
    skin = CharGuestSkinOf(save);
    if (skin <= 0 || charGuestSkinFile[CHAR_GUEST_ID(save) - 1][skin - 1][0] == NULL) {
        return FALSE;
    }
    for (name = charGuestSkinFile[CHAR_GUEST_ID(save) - 1][skin - 1][0]; name[0] != 0; name++) {
        if (name[0] == 'n' && name[1] == '6' && name[2] == '4') {
            return TRUE;
        }
    }
    return FALSE; /* the MP4 Koopa Troopa */
}

BOOL CharN64HostsOn(void)
{
    s32 i;
    s32 n = 0;

    for (i = 0; i < 4; i++) {
        if (CharN64BodyIs(GWPlayerCfg[i].character)) {
            n++;
        }
    }
    return n >= 2;
}

/* The board model to make for this data number: the host's or Bowser's N64 body while half or more of the four
 * players wear N64 bodies (n64-skins tools/mkn64host.py: Toad, Goomba, Boo, Koopa, Koopa Kid, Bowser, each on the
 * MP4 model's own bones so every motion made for the MP4 model plays on it). MP3 has no Shy Guy: he stays. */
s32 CharN64HostNum(s32 dataNum)
{
    static const s32 tbl[6] = {
        DATA_MAKE_NUM(DATADIR_BGUEST, 0), DATA_MAKE_NUM(DATADIR_BGUEST, 5), DATA_MAKE_NUM(DATADIR_BGUEST, 18),
        DATA_MAKE_NUM(DATADIR_BGUEST, 28), DATA_MAKE_NUM(DATADIR_BGUEST, 33), DATA_MAKE_NUM(DATADIR_BKOOPA, 7),
    };
    static s8 said;
    s32 i;

    if (charN64HostDir < 0) {
        return dataNum;
    }
    for (i = 0; i < 6; i++) {
        if (tbl[i] == dataNum) {
            if (!CharN64HostsOn()) {
                return dataNum;
            }
            if (!said) {
                said = 1;
                OSReport("n64 hosts: half or more players wear N64 bodies, hosts and Bowser are N64\n");
            }
            return charN64HostDir | i;
        }
    }
    return dataNum;
}

/* v17z120: moves that live in a minigame's own archive, one file per original character (the duck in
 * Bowser's Bigger Blast is m440 file 12 + character). A guest would play the borrowed character's
 * file on its own, different body. data/<guest>mg.bin holds those moves refitted to the guest
 * (new-characters/src/mkguestmg.py): file 0 is a list of pairs (Mario's data number, file in this
 * archive), big endian, after a count. The archive is read through the E3 demo menu's folder
 * number, which the game never opens. NULL = no refit on the disc, the caller reads the original. */
static char *charGuestMgFile[CHAR_GUEST_MAX] = {
    "data/toadmg.bin", "data/toadettemg.bin", "data/boomg.bin", "data/birdomg.bin",
    "data/drybonesmg.bin", "data/koopakidmg.bin", "data/bowsermg.bin",
};

#define CHAR_MG_CACHE_SLOTS 4
#define CHAR_MG_IDX_MAX_PAIRS 128

typedef struct {
    char *mgFile;
    s32 entryNum;
    s8 state; /* 0 = empty, 1 = cached index, -1 = missing on disc */
    u32 count;
    u32 pairs[CHAR_MG_IDX_MAX_PAIRS * 2];
} CharMgCacheSlot;

static CharMgCacheSlot charMgCache[CHAR_MG_CACHE_SLOTS];
static u32 charMgCacheNext;

static char *CharGuestMgFileGet(s16 want)
{
    s16 guest = CHAR_GUEST_ID(want) - 1;
    if (guest < 0 || guest >= CHAR_GUEST_MAX) {
        return NULL;
    }
    if (want & CHAR_GUEST_SKIN_LANCELOT) {
        return CHAR_LANCELOT_MG_FILE;
    }
    if (CHAR_GUEST_IS_PANGORO(want)) {
        return CHAR_PANGORO_MG_FILE;
    }
    return charGuestMgFile[guest];
}

static CharMgCacheSlot *CharGuestMgCacheGet(char *mgFile)
{
    s32 i;
    s32 entryNum;
    u32 *index;
    CharMgCacheSlot *slot = NULL;

    if (mgFile == NULL) {
        return NULL;
    }
    for (i = 0; i < CHAR_MG_CACHE_SLOTS; i++) {
        if (charMgCache[i].state != 0 && charMgCache[i].mgFile == mgFile) {
            return &charMgCache[i];
        }
    }
    for (i = 0; i < CHAR_MG_CACHE_SLOTS; i++) {
        if (charMgCache[i].state == 0) {
            slot = &charMgCache[i];
            break;
        }
    }
    if (slot == NULL) {
        slot = &charMgCache[charMgCacheNext % CHAR_MG_CACHE_SLOTS];
        charMgCacheNext++;
    }
    entryNum = DVDConvertPathToEntrynum(mgFile);
    if (entryNum == -1) {
        slot->mgFile = mgFile;
        slot->entryNum = -1;
        slot->state = -1;
        slot->count = 0;
        return slot;
    }
    if (HuMemHeapPtrGet(HEAP_MODEL) == NULL) {
        return NULL;
    }
    if (!HuDataDirAliasSet(DATADIR_E3SETUP, mgFile)) {
        return NULL;
    }
    index = HuDataReadNumHeapShortForce(DATADIR_E3SETUP, HU_MEMNUM_OVL, HEAP_MODEL);
    HuDataDirAliasSet(DATADIR_E3SETUP, NULL);
    if (index == NULL) {
        return NULL;
    }
    if (index[0] <= CHAR_MG_IDX_MAX_PAIRS) {
        slot->mgFile = mgFile;
        slot->entryNum = entryNum;
        slot->count = index[0];
        memcpy(slot->pairs, &index[1], index[0] * 2 * sizeof(u32));
        slot->state = 1;
        HuMemDirectFree(index);
        return slot;
    }
    HuMemDirectFree(index);
    return NULL;
}

static void CharGuestMgCacheWarm(s16 want)
{
    char *mgFile = CharGuestMgFileGet(want);
    if (mgFile != NULL) {
        CharGuestMgCacheGet(mgFile);
    }
}

static void *CharGuestMgMotionRead(s16 charNo, s32 data_num)
{
    s16 guest = CharGuestGet(charNo);
    char *mgFile;
    CharMgCacheSlot *slot;
    u32 *index;
    u32 key;
    u32 i;
    s32 file = -1;
    void *data = NULL;

    if (guest < 0 || guest >= CHAR_GUEST_MAX || charGuestNow[charNo] == 0 || (data_num & 0xFFFF) < charNo) {
        return NULL;
    }
    if (HuDataDirAliasCheck(data_num & 0xFFFF0000)) {
        return NULL;
    }
    mgFile = CharGuestMgFileGet(charGuestNow[charNo]);
    if (mgFile == NULL) {
        return NULL;
    }
    key = data_num - charNo; /* every such table is "Mario's file + character number" */
    slot = CharGuestMgCacheGet(mgFile);
    if (slot != NULL) {
        if (slot->state < 0) {
            return NULL;
        }
        for (i = 0; i < slot->count; i++) {
            if (slot->pairs[i * 2] == key) {
                file = (s32)slot->pairs[i * 2 + 1];
                break;
            }
        }
        if (file <= 0) {
            return NULL;
        }
        if (!HuDataDirAliasSet(DATADIR_E3SETUP, mgFile)) {
            return NULL;
        }
        data = HuDataReadNumHeapShortForce(DATADIR_E3SETUP | file, HU_MEMNUM_OVL, HEAP_MODEL);
        HuDataDirAliasSet(DATADIR_E3SETUP, NULL);
        return data;
    }
    /* Fallback if index exceeded static cache or heap was momentarily busy */
    if (DVDConvertPathToEntrynum(mgFile) == -1 || !HuDataDirAliasSet(DATADIR_E3SETUP, mgFile)) {
        return NULL;
    }
    index = HuDataReadNumHeapShortForce(DATADIR_E3SETUP, HU_MEMNUM_OVL, HEAP_MODEL);
    if (index) {
        for (i = 0; i < index[0]; i++) {
            if (index[1 + i * 2] == key) {
                file = index[2 + i * 2];
                break;
            }
        }
        HuMemDirectFree(index);
    }
    if (file > 0) {
        data = HuDataReadNumHeapShortForce(DATADIR_E3SETUP | file, HU_MEMNUM_OVL, HEAP_MODEL);
    }
    HuDataDirAliasSet(DATADIR_E3SETUP, NULL);
    return data;
}

static void *CharGuestMgMotionReadModel(s16 modelId, s32 data_num)
{
    s16 i;

    if (modelId == HU3D_MODELID_NONE) {
        return NULL;
    }
    for (i = 0; i < CHARNO_MAX; i++) {
        if (charWork[i].modelId == modelId) {
            return CharGuestMgMotionRead(i, data_num);
        }
    }
    return NULL;
}

static void *CharIdleMotionDataRead(s16 charNo)
{
    void *data;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return NULL;
    }
    if (!HuARDirCheck(charDirTbl[charNo][2])) {
        data = HuDataReadNumHeapShortForce(charDirTbl[charNo][2], HU_MEMNUM_OVL, HEAP_MODEL);
    }
    else {
        data = HuAR_ARAMtoMRAMFileRead(charDirTbl[charNo][2], HU_MEMNUM_OVL, HEAP_MODEL);
    }
    if (!data) {
        data = HuDataSelHeapReadNum(charDirTbl[charNo][2], HU_MEMNUM_OVL, HEAP_MODEL);
    }
    return data;
}

/* Systemic T-pose safety net (called from Hu3DJointMotion in hsfmotion.c):
 * if a full-body motion binds onto a playable character model with 0 matched bones,
 * playing it would reset every bone to bind T-pose. Substitute the character's own idle motion. */
s16 CharMotionZeroMatchFallback(s16 modelId, s16 motId)
{
    static s8 inFallback;
    s16 charNo;
    void *idleData;
    s16 fallbackId;

    if (inFallback || modelId == HU3D_MODELID_NONE) {
        return motId;
    }
    for (charNo = 0; charNo < CHARNO_MAX; charNo++) {
        if (charWork[charNo].modelId == modelId) {
            break;
        }
    }
    if (charNo >= CHARNO_MAX) {
        return motId;
    }
    OSReport("chrman: 0-bone match on char %d (guest %d) model %d mot %d -> idle fallback\n",
        charNo, CharGuestGet(charNo), modelId, motId);
    idleData = CharIdleMotionDataRead(charNo);
    if (!idleData) {
        return motId;
    }
    inFallback = 1;
    fallbackId = Hu3DJointMotion(modelId, idleData);
    inFallback = 0;
    if (fallbackId >= 0) {
        Hu3DMotionKill(motId);
        return fallbackId;
    }
    HuMemDirectFree(idleData);
    return motId;
}

s16 Hu3DJointMotionFileFunc(s16 model, s32 data_id)
{
    void *data = CharGuestMgMotionReadModel(model, data_id);

    if (!data) {
        data = HuDataSelHeapReadNum(data_id, HU_MEMNUM_OVL, HEAP_MODEL);
    }
    return Hu3DJointMotion(model, data);
}

/* Nobody is a guest (story mode, minigame mode, a new setup) */
void CharGuestReset(void)
{
    s16 i;

    charGuestArtDefer = 1;
    charGuestArtDirty = 0;
    for (i = 0; i < CHARNO_MAX; i++) {
        CHAR_GUEST_SAVE(i) = 0;
        CharGuestSync(i);
    }
    charGuestArtDefer = 0;
    if (charGuestArtDirty) {
        charGuestArtDirty = 0;
        CharGuestArtSync();
    }
    for (i = 0; i < CHAR_SKIN_SLOT_MAX; i++) {
        charSkinPick[i] = 0; /* N64 skins: and everybody in the usual body */
    }
}

/* Called once the four players are chosen: GWPlayerCfg[].character holds 0-7 for an original character
 * and 8 + guest for a guest. Each guest gets the lowest character number none of the four uses. */
void CharGuestCfgAssign(void)
{
    s16 pick[GW_PLAYER_MAX];
    s16 i;
    s16 charNo;
    u32 used = 0;

    for (i = 0; i < CHARNO_MAX; i++) {
        CHAR_GUEST_SAVE(i) = 0;
    }
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        pick[i] = GWPlayerCfg[i].character;
        if (pick[i] >= 0 && pick[i] < CHARNO_MAX) {
            used |= 1 << pick[i];
            if (charSkinPick[pick[i]] && CharSkinN64Available(pick[i])) {
                CHAR_GUEST_SAVE(pick[i]) = CHAR_SKIN_N64; /* N64 skins: this hero plays in the N64 body */
                OSReport("n64 skin: player %d character %d picked the N64 body\n", i, pick[i]);
            }
        }
    }
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        if (pick[i] < CHARNO_MAX || pick[i] > CHARNO_MAX + CHAR_GUEST_PANGORO) {
            continue;
        }
        for (charNo = 0; charNo < CHARNO_MAX; charNo++) {
            if (!(used & (1 << charNo))) {
                break;
            }
        }
        if (charNo >= CHARNO_MAX) {
            charNo = 0;
        }
        else if (pick[i] == CHARNO_MAX + CHAR_GUEST_LANCELOT || pick[i] == CHARNO_MAX + CHAR_GUEST_SHADOW) {
            /* Lancelot build: Bowser's guest place with Lancelot's body, or plain Bowser without his files.
             * Shadow: the same plus CHAR_GUEST_SKIN_SHADOW (plain Lancelot without Shadow's pictures) */
            if (CharGuestAvailable(CHAR_GUEST_LANCELOT)) {
                CHAR_GUEST_SAVE(charNo) = (CHAR_GUEST_BOWSER + 1) | CHAR_GUEST_SKIN_LANCELOT;
                if (pick[i] == CHARNO_MAX + CHAR_GUEST_SHADOW && CharGuestAvailable(CHAR_GUEST_SHADOW)) {
                    CHAR_GUEST_SAVE(charNo) |= CHAR_GUEST_SKIN_SHADOW;
                }
            }
            else if (CharGuestAvailable(CHAR_GUEST_BOWSER)) {
                CHAR_GUEST_SAVE(charNo) = CHAR_GUEST_BOWSER + 1;
            }
        }
        else if (pick[i] == CHARNO_MAX + CHAR_GUEST_PANGORO) {
            /* Pangoro: Dry Bones's guest place with his own files, or plain Dry Bones without them */
            if (CharGuestAvailable(CHAR_GUEST_PANGORO)) {
                CHAR_GUEST_SAVE(charNo) = (CHAR_GUEST_DRYBONES + 1) | CHAR_GUEST_SKIN_PANGORO;
            }
            else if (CharGuestAvailable(CHAR_GUEST_DRYBONES)) {
                CHAR_GUEST_SAVE(charNo) = CHAR_GUEST_DRYBONES + 1;
            }
            OSReport("guest skin: player %d pick %d (Pangoro) -> character %d byte 0x%02X\n", i, pick[i], charNo, CHAR_GUEST_SAVE(charNo));
        }
        else if (CharGuestAvailable(pick[i] - CHARNO_MAX)) {
            CHAR_GUEST_SAVE(charNo) = pick[i] - CHARNO_MAX + 1;
            if (pick[i] - CHARNO_MAX == CHAR_GUEST_KOOPAKID) {
                CHAR_GUEST_SAVE(charNo) |= (KoopaKidColorPickGet() & 3) << 4; /* Koopa Kid colours */
            }
            if (charSkinPick[pick[i]] && CharGuestSkinAvailable(pick[i] - CHARNO_MAX, charSkinPick[pick[i]])) {
                /* v17z416: the guest's other body (Koopa Kid's N64 body has one colour) */
                CHAR_GUEST_SAVE(charNo) = (pick[i] - CHARNO_MAX + 1) | CharGuestSkinBits(pick[i] - CHARNO_MAX, charSkinPick[pick[i]]);
                OSReport("guest skin: player %d guest %d picked body %d -> character %d byte 0x%02X\n", i, pick[i] - CHARNO_MAX,
                    charSkinPick[pick[i]], charNo, CHAR_GUEST_SAVE(charNo));
            }
        }
        if (pick[i] == CHARNO_MAX + CHAR_GUEST_LANCELOT || pick[i] == CHARNO_MAX + CHAR_GUEST_SHADOW) {
            OSReport("guest skin: player %d pick %d -> character %d byte 0x%02X (Shadow files %d)\n", i, pick[i], charNo,
                CHAR_GUEST_SAVE(charNo), CharGuestAvailable(CHAR_GUEST_SHADOW));
        }
        used |= 1 << charNo;
        GWPlayerCfg[i].character = charNo;
    }
    charGuestArtDefer = 1;
    charGuestArtDirty = 0;
    for (i = 0; i < CHARNO_MAX; i++) {
        CharGuestSync(i);
    }
    charGuestArtDefer = 0;
    if (charGuestArtDirty) {
        charGuestArtDirty = 0;
        CharGuestArtSync();
    }
}

static EFFECTPARAM dustEffParam
    = { 0, 0x80, 0x80, 0x80, 0xFF, 0x40, 0x20, 0x00, 0xFF, { 0.0f, 2.0f, 1.0f }, 0.95f, 0.95f, 0.95f, 0.0f, 0x00000000, 1.0f, -5.0f, 0.02f };

static EFFECTPARAM effectDotParam
    = { 0, 0xFF, 0x40, 0x40, 0x80, 0xFF, 0x40, 0x40, 0x80, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, 0.0f, 0.0f, 0x00000000, -5.0f, 0.0f, 0.0f };

static EFFECTPARAM effectStarParam
    = { 0, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xFF, { 0.0f, 0.0f, 0.0f }, 0.95f, 0.95f, 0.95f, 0.0f, 0x00000000, -0.5f, -10.0f, 0.0f };

static EFFECTPARAM effectWarnParam
    = { 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, { 0.0f, 20.0f, 0.0f }, 0.95f, 0.85f, 0.95f, 0.0f, 0x00000000, 1.0f, -5.0f, 0.0f };

static EFFECTPARAM effectSmokeParam
    = { 0, 0x80, 0x20, 0x20, 0xFF, 0x00, 0x00, 0x00, 0xFF, { 0.0f, 10.0f, 0.0f }, 1.0f, 0.95f, 1.0f, 0.0f, 0x00000000, 5.0f, -13.0f, 0.1f };

static s8 lbl_801309A0[32]
    = { 10, 32, -1, -1, 20, 40, -1, -1, 12, 37, -1, -1, 4, 25, -1, -1, 5, 30, -1, -1, 16, 1, 24, 39, 23, 50, -1, -1, 19, 39, -1, -1 };

static s8 lbl_801309C0[32]
    = { 15, 29, -1, -1, 5, 19, -1, -1, 5, 22, -1, -1, 12, 28, -1, -1, 18, 35, -1, -1, 1, 8, 12, -1, 0, 16, -1, -1, 12, 28, -1, -1 };

static s8 lbl_801309E0[16] = { 5, 7, 6, 9, 10, 11, 9, -1, 9, 11, 9, -1, 8, -1, 10, -1 };

void CharInit(void)
{
    s16 i;
    s16 j;
    
    for (i = 0; i < CHARNO_MAX; i++) {
        CHARWORK *workP = &charWork[i];
        workP->motAMemP = 0;
        for (j = 0; j < ARRAY_COUNT(workP->motId); j++) {
            workP->motId[j] = HU3D_MOTID_NONE;
        }
        workP->modelId = HU3D_MODELID_NONE;
        workP->process = NULL;
        charDefMotId[i] = HU3D_MOTID_NONE;
    }
    if (!effectAMemP) {
        effectAMemP = (void *)HuAR_DVDtoARAM(0x120000);
    }
    for (i = 0; i < CHAR_EFFECT_AND_PARTICLE_MAX; i++) {
        effectMdl[i] = -1;
        particleData[i] = NULL;
    }
    for (i = 0; i < ARRAY_COUNT(itemHookProcess); i++) {
        itemHookProcess[i] = NULL;
    }
}

AMEM_PTR CharMotionAMemPGet(s16 charNo)
{
    return charWork[charNo].motAMemP;
}

void CharMotionInit(s16 charNo)
{
    if (charNo >= CHARNO_MAX  || charNo < 0 || charNo == 0xFF) {
        return;
    } else {
        CHARWORK *workP = &charWork[charNo];
        CharGuestSync(charNo);
        if (!workP->motAMemP) {
            workP->motAMemP = HuAR_DVDtoARAM(charDirTbl[charNo][2]);
        }
    }
}

void CharMotionClose(s16 charNo)
{
    CHARWORK *workP = &charWork[charNo];
    if (workP->motAMemP) {
        HuARFree(workP->motAMemP);
        workP->motAMemP = 0;
    }
}

void CharDataClose(s16 charNo)
{
    s16 i;

    if (charNo == CHARNO_NONE) {
        for (i = 0; i < CHARNO_MAX; i++) {
            CharDataClose(i);
        }
    }
    else {
        HuDataDirClose(charDirTbl[charNo][0]);
        HuDataDirClose(charDirTbl[charNo][1]);
        HuDataDirClose(charDirTbl[charNo][2]);
        CharMotionClose(charNo);
    }
}

void CharClose(void)
{
    CharModelKill(CHARNO_NONE);
    CharDataClose(CHARNO_NONE);
    HuARFree((uintptr_t)effectAMemP);
    effectAMemP = NULL;
}

/* Bowser mode (v17z60): while set, CharModelCreate and CharMotionCreate read
 * a character's files one at a time (HuDataReadNumHeapShortForce) instead of
 * pulling the character's whole folder into the small DVD heap. Used for the
 * hidden spare characters some Bowser minigames need (OSPanic dvd.c:75). */
static BOOL charShortForce;

void CharDataShortForceSet(BOOL on)
{
    charShortForce = on;
}

static BOOL CharPrcValid(HUPROCESS *process, s32 slot);

HU3DMODELID CharModelCreate(s16 charNo, s16 model)
{
    s16 sp8 = 0;
    CHARWORK *workP;
    void *dataP;
    s16 *property;
    s16 modelId;
    s32 dataNum;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return HU3D_MODELID_NONE;
    }
    workP = &charWork[charNo];
    if (workP->modelId != HU3D_MODELID_NONE) {
        Hu3DModelKill(workP->modelId);
        if (charDefMotId[charNo] != HU3D_MOTID_NONE) {
            Hu3DMotionKill(charDefMotId[charNo]);
        }
    }
    if (workP->process != NULL) {
        if (CharPrcValid(workP->process, charNo)) {
            if (workP->process->user_data != NULL) {
                HuMemDirectFree(workP->process->user_data);
            }
            HuPrcKill(workP->process);
        }
        workP->process = NULL;
    }
    charDefMotId[charNo] = HU3D_MOTID_NONE;
    CharGuestSync(charNo);
    if (model & CHAR_MODEL0) {
        dataNum = charDirTbl[charNo][0];
    }
    else if (model & CHAR_MODEL1) {
        dataNum = charDirTbl[charNo][1];
    }
    else if (model & CHAR_MODEL2) {
        dataNum = charDirTbl[charNo][1] | 1;
    }
    else {
        dataNum = charDirTbl[charNo][1] | 2;
    }
    /* v17z273 (Kyle 12-14, Team Treasure Trek crash with Pangoro): a plain read keeps the character's whole
       mdl1 archive in the disc heap for the minigame (3 full bodies + head: Pangoro 1.5 MB, a hero ~0.65 MB),
       so with Pangoro and Shadow in one game m429's stage read no longer fit and Hu3DModelCreate got a bad
       file (crash in MakeDisplayList). The big own-body guests read just the one file, like charShortForce. */
    if (charShortForce || CharGuestIsPangoro(charNo) || CharGuestIsLancelot(charNo)) {
        dataP = HuDataReadNumHeapShortForce(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
    }
    else {
        dataP = HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
    }
    workP->modelId = modelId = Hu3DModelCreate(dataP);
    if (modelId == HU3D_MODELID_NONE) {
        return HU3D_MODELID_NONE;
    }
    /* Custom/N64 skins (Lancelot, Shadow, Pangoro, Koopa Troopa, and all 13 N64 skins)
     * carry no embedded resting pose in mdl0/mdl1 (motId == -1). Bind their own idle motion
     * and skin frame 0 immediately so they match vanilla MP4 models (board mot_id[0],
     * overlay-first setups, and delayed motion shifts never render a frame of T-pose). */
    if (Hu3DData[modelId].motId == -1) {
        void *idleData = CharIdleMotionDataRead(charNo);
        if (idleData) {
            HU3DMOTID idleMot = Hu3DJointMotion(modelId, idleData);
            if (idleMot != HU3D_MOTID_NONE) {
                charDefMotId[charNo] = idleMot;
                Hu3DMotionSet(modelId, idleMot);
                if (Hu3DData[modelId].hsf != NULL && Hu3DData[modelId].hsf->cenvNum != 0) {
                    Hu3DMotionExec(modelId, idleMot, 0.0f, 0);
                    EnvelopeProc(Hu3DData[modelId].hsf);
                    PPCSync();
                }
            }
            else {
                HuMemDirectFree(idleData);
            }
        }
    }
    workP->process = HuPrcCreate(UpdateChar, 100, 16384, 0);
    workP->process->user_data = property = HuMemDirectMalloc(HEAP_HEAP, sizeof(s16));
    workP->model = model;
    workP->attr = 0;
    *property = charNo;
    workP->stepFx = 0;
    EffectInit();
    return modelId;
}

static void EyeBmpUpdate(s16 charNo);

static void UpdateChar(void)
{
    HuVecF sp8;
    s16 *property = HuPrcCurrentGet()->user_data;
    CHARWORK *workP = &charWork[*property];
    HU3DMODEL *modelP = &Hu3DData[workP->modelId];
    s16 updateBmpF = FALSE;
    s16 i;

    while (1) {
        charMp7Tick[*property]++;
        for (i = 0; i < CHAR_MOT_MAX; i++) {
            if (workP->motId[i] == modelP->motId) {
                break;
            }
        }
        skipAnimUpdate = 0;
        if (i != CHAR_MOT_MAX) {
            workP->motNoCurr = workP->motNoTbl[i];
            UpdateCharAnim(*property, workP->modelId, workP->motNoTbl[i], workP->voiceFlag[i], modelP->motWork.time, &sp8);
            workP->motNoPrev = workP->motNoTbl[i];
            UpdateCharMp7Voice(*property, i, modelP->motWork.time);
        }
        else {
            workP->motNoCurr = -1;
        }
        if (modelP->motIdShift != -1) {
            for (i = 0; i < CHAR_MOT_MAX; i++) {
                if (workP->motId[i] == modelP->motIdShift) {
                    break;
                }
            }
            skipAnimUpdate = 1;
            updateBmpF = TRUE;
            if (i != CHAR_MOT_MAX) {
                workP->motNoShiftCurr = workP->motNoTbl[i];
                UpdateCharAnim(*property, workP->modelId, workP->motNoTbl[i], workP->voiceFlag[i], modelP->motShiftWork.time, &sp8);
                workP->motNoShiftPrev = workP->motNoTbl[i];
                UpdateCharMp7Voice(*property, i, modelP->motShiftWork.time);
            }
            else {
                workP->motNoShiftCurr = -1;
            }
        }
        else if (updateBmpF) {
            EyeBmpUpdate(*property);
            updateBmpF = FALSE;
        }
        workP->pos = modelP->pos;
        HuPrcVSleep();
    }
}

static void UpdateCharAnim(s16 charNo, HU3DMODELID modelId, s16 motNo, u8 voiceFlag, s16 frameNo, HuVecF *ofs)
{
    HuVecF pos;
    HuVecF hitPos;
    HU3DMODEL *modelP;
    s16 var_r19;
    HU3DPARTICLE *var_r18;
    HU3DMODEL *var_r17;
    HU3DPARTICLEDATA *var_r27;
    CHARWORK *workP;
    Mtx hitMtx;
    u32 attrOld;
    s16 var_r20;
    s16 i;
    
    modelP = &Hu3DData[modelId];
    workP = &charWork[charNo];
    attrOld = 0;
    if (skipAnimUpdate == 0 && (modelP->motAttr & HU3D_MOTATTR_PAUSE)) {
        return;
    }
    switch (motNo) {
        case 2:
            if (skipAnimUpdate == 0 && modelP->motWork.speed <= 0.5) {
                break;
            }
            if (skipAnimUpdate != 0 && modelP->motShiftWork.speed <= 0.5) {
                break;
            }
            if (!(frameNo & 0xF) && !(workP->attr & 0x10)) {
                dustEffParam.vel.x = 2.0 * -sind(modelP->rot.y);
                dustEffParam.vel.y = 1.0 + 0.1 * frandmod(10);
                dustEffParam.vel.z = 2.0 * -cosd(modelP->rot.y);
                pos.x = modelP->pos.x + modelP->scale.x * (frandmod(50) - 25);
                pos.y = modelP->pos.y;
                pos.z = modelP->pos.z + modelP->scale.x * (frandmod(50) - 25);
                EffectDustCreate(modelId, pos.x, pos.y, pos.z, frandmod(10) + 30, &dustEffParam);
            }
            for (i = 0; i < 4; i++) {
                if (lbl_801309A0[charNo * 4 + i] == frameNo) {
                    PlayStepVoice(charNo, 0x101, voiceFlag);
                    break;
                }
            }
            break;
        case 3:
            if (skipAnimUpdate == 0 && modelP->motWork.speed <= 0.5) {
                break;
            }
            if (skipAnimUpdate != 0 && modelP->motShiftWork.speed <= 0.5) {
                break;
            }
            if (!(frameNo & 3) && !(workP->attr & 0x10)) {
                dustEffParam.vel.x = 4.0 * -sind(modelP->rot.y);
                dustEffParam.vel.y = 2.0 + 0.1 * frandmod(10);
                dustEffParam.vel.z = 4.0 * -cosd(modelP->rot.y);
                pos.x = modelP->pos.x + modelP->scale.x * (frandmod(50) - 25);
                pos.y = modelP->pos.y;
                pos.z = modelP->pos.z + modelP->scale.x * (frandmod(50) - 25);
                EffectDustCreate(modelId, pos.x, pos.y, pos.z, frandmod(10) + 30, &dustEffParam);
            }
            for (i = 0; i < 4; i++) {
                if (lbl_801309C0[charNo * 4 + i] == frameNo) {
                    PlayStepVoice(charNo, 0x105, voiceFlag);
                    break;
                }
            }
            break;
        case 4:
            if (frameNo < 5 && !(workP->attr & 0x10)) {
                dustEffParam.vel.x = 6.0 * sind(modelP->rot.y);
                dustEffParam.vel.z = 6.0 * cosd(modelP->rot.y);
                for (i = 0; i < 5; i++) {
                    dustEffParam.vel.y = 2.0 + 0.1 * frandmod(10);
                    pos.x = modelP->pos.x + modelP->scale.x * (frandmod(50) - 25);
                    pos.y = modelP->pos.y;
                    pos.z = modelP->pos.z + modelP->scale.x * (frandmod(50) - 25);
                    EffectDustCreate(modelId, pos.x, pos.y, pos.z, 20.0f, &dustEffParam);
                }
            }
            if (frameNo == 0) {
                PlayStepVoice(charNo, 0x10D, voiceFlag);
            }
            break;
        case 6:
            if (frameNo == 5 && !(workP->attr & 0x10)) {
                for (i = 0; i < 8; i++) {
                    dustEffParam.vel.x = 4.0 * sind(45.0f * i) * modelP->scale.x;
                    dustEffParam.vel.y = 0.0f;
                    dustEffParam.vel.z = 4.0 * cosd(45.0f * i) * modelP->scale.x;
                    EffectDustCreate(modelId, modelP->pos.x, modelP->pos.y + 10.0f * modelP->scale.x, modelP->pos.z, 20.0f, &dustEffParam);
                }
                for (i = 0; i < 8; i++) {
                    dustEffParam.vel.x = 2.0 * sind(45.0f * i + 22.5) * modelP->scale.x;
                    dustEffParam.vel.y = 0.0f;
                    dustEffParam.vel.z = 2.0 * cosd(45.0f * i + 22.5) * modelP->scale.x;
                    EffectDustCreate(modelId, modelP->pos.x, modelP->pos.y + 10.0f * modelP->scale.x, modelP->pos.z, 20.0f, &dustEffParam);
                }
            }
            for (i = 0; i < 2; i++) {
                if (lbl_801309E0[charNo * 2 + i] == frameNo) {
                    PlayStepVoice(charNo, 0x10D, voiceFlag);
                    break;
                }
            }
            break;
        case 7:
            if (motNo == 7) {
                Hu3DModelObjMtxGet(modelId, CharModelItemHookGet(charNo, workP->model, 0), hitMtx);
                var_r20 = 10;
            }
            else {
                Hu3DModelObjMtxGet(modelId, CharModelItemHookGet(charNo, workP->model, 1), hitMtx);
                var_r20 = 13;
            }
            if (frameNo <= var_r20 && !(workP->attr & 0x10)) {
                effectDotParam.vel.x = 0.0f;
                effectDotParam.vel.y = 0.0f;
                effectDotParam.vel.z = 0.0f;
                effectDotParam.scaleVel = -5.0f;
                pos.x = hitMtx[0][3];
                pos.y = hitMtx[1][3];
                pos.z = hitMtx[2][3];
                if (frameNo != 0) {
                    VECSubtract(&pos, ofs, &hitPos);
                    var_r20 = 0.2 * sqrtf(hitPos.x * hitPos.x + hitPos.y * hitPos.y + hitPos.z * hitPos.z);
                    if (var_r20 > 5) {
                        var_r20 = 5;
                    }
                    if (var_r20 < 1) {
                        var_r20 = 1;
                    }
                    for (i = 1; i <= var_r20; i++) {
                        hitPos.x = ofs->x + (pos.x - ofs->x) * ((float)i / var_r20);
                        hitPos.y = ofs->y + (pos.y - ofs->y) * ((float)i / var_r20);
                        hitPos.z = ofs->z + (pos.z - ofs->z) * ((float)i / var_r20);
                        EffectDotCreate(modelId, hitPos.x, hitPos.y, hitPos.z, 50.0f, &effectDotParam);
                    }
                }
                else {
                    EffectDotCreate(modelId, pos.x, pos.y, pos.z, 40.0f, &effectDotParam);
                }
                *ofs = pos;
            }
            break;
        case 0xA:
            if (frameNo == 0) {
                if (!(workP->attr & 0x10)) {
                    for (i = 0; i < 8; i++) {
                        effectStarParam.vel.x = 10.0 * sind(45.0f * i) * modelP->scale.x;
                        effectStarParam.vel.y = 0.0f;
                        effectStarParam.vel.z = 10.0 * cosd(45.0f * i) * modelP->scale.x;
                        EffectStarCreate(
                            modelId, modelP->pos.x, modelP->pos.y + 10.0f * modelP->scale.x, modelP->pos.z, 40.0f, &effectStarParam);
                    }
                    for (i = 0; i < 8; i++) {
                        dustEffParam.vel.x = 4.0 * sind(45.0f * i + 22.5) * modelP->scale.x;
                        dustEffParam.vel.y = 0.0f;
                        dustEffParam.vel.z = 4.0 * cosd(45.0f * i + 22.5) * modelP->scale.x;
                        EffectDustCreate(
                            modelId, modelP->pos.x, modelP->pos.y + 10.0f * modelP->scale.x, modelP->pos.z, 20.0f, &dustEffParam);
                    }
                }
                _CharFXPlay(charNo, 0x119, voiceFlag);
            }
            break;
        case 0x1B:
            if (modelP->motIdShift != -1 && skipAnimUpdate == 0) {
                break;
            }
            if (!(workP->attr & 0x10)) {
                if (frameNo == 10) {
                    var_r19 = EffectWarnCreate(modelId, modelP->pos.x, modelP->pos.y + 100.0f, modelP->pos.z, 20.0f, &effectWarnParam);
                    if (var_r19 == -1) {
                        break;
                    }
                    var_r17 = &Hu3DData[effectMdl[0]];
                    var_r18 = var_r17->hookData;
                    var_r27 = &var_r18->data[var_r19];
                    var_r27->parManId = 0;
                    var_r27->vel.x = modelId;
                    if (charNo == 7) {
                        var_r27->vel.y = 190.0f;
                    }
                    else if (charNo == 2 || charNo == 5 || charNo == 6) {
                        var_r27->vel.y = 140.0f;
                    }
                    else {
                        var_r27->vel.y = 120.0f;
                    }
                    var_r27->accel.x = var_r27->accel.z = 0.0f;
                    var_r27->accel.y = 100.0f;
                }
                if (frameNo == 30) {
                    for (i = 0; i < 8; i++) {
                        dustEffParam.vel.x = 4.0 * sind(45.0f * i + 22.5) * modelP->scale.x;
                        dustEffParam.vel.y = 0.0f;
                        dustEffParam.vel.z = 4.0 * cosd(45.0f * i + 22.5) * modelP->scale.x;
                        EffectDustCreate(
                            modelId, modelP->pos.x, modelP->pos.y + 10.0f * modelP->scale.x, modelP->pos.z, 20.0f, &dustEffParam);
                    }
                }
            }
            break;
        case 0x1C:
            if (modelP->motIdShift != -1 && skipAnimUpdate == 0) {
                break;
            }
            if (!(workP->attr & 0x10) && frameNo == 0) {
                var_r19 = EffectWarnCreate(modelId, modelP->pos.x, modelP->pos.y + 100.0f, modelP->pos.z, 20.0f, &effectWarnParam);
                if (var_r19 == -1) {
                    break;
                }
                var_r17 = &Hu3DData[effectMdl[0]];
                var_r18 = var_r17->hookData;
                var_r27 = &var_r18->data[var_r19];
                var_r27->parManId = 0;
                var_r27->vel.x = modelId;
                if (charNo == 7) {
                    var_r27->vel.y = 150.0f;
                }
                else if (charNo == 2 || charNo == 5 || charNo == 6) {
                    var_r27->vel.y = 120.0f;
                }
                else {
                    var_r27->vel.y = 100.0f;
                }
                var_r27->accel.x = var_r27->accel.z = 0.0f;
                var_r27->accel.y = 100.0f;
            }
            break;
        case 0x15:
        case 0x16:
        case 0x79:
            if (!(workP->attr & 1) && !(workP->attr & 0x10)) {
                _CharFXPlay(charNo, 0x11A, voiceFlag);
                for (i = 0; i < 3; i++) {
                    var_r19 = EffectBirdCreate(
                        modelId, modelP->pos.x, modelP->pos.y + 100.0f * modelP->scale.x, modelP->pos.z, 1.0f, &effectWarnParam);
                    if (var_r19 == -1) {
                        break;
                    }
                    var_r17 = &Hu3DData[effectMdl[7]];
                    var_r18 = var_r17->hookData;
                    var_r27 = &var_r18->data[var_r19];
                    var_r27->parManId = 1;
                    var_r27->time = 0;
                    var_r27->vel.x = charNo;
                    var_r27->vel.y = i * 0x78;
                    workP->attr |= 1;
                }
            }
            break;
        case 0x13:
            if ((frameNo & 1) && !(workP->attr & 0x10)) {
                Hu3DModelObjMtxGet(modelId, CharModelItemHookGet(charNo, workP->model, 4), hitMtx);
                pos.x = hitMtx[0][3];
                pos.y = hitMtx[1][3];
                pos.z = hitMtx[2][3];
                EffectSmokeCreate(modelId, pos.x, pos.y, pos.z, 20.0f, &effectSmokeParam);
            }
            break;
        case 5:
            if (frameNo == 0) {
                if (workP->stepFx == 4) {
                    _CharFXPlay(charNo, 0x10A, voiceFlag);
                }
                else if (workP->stepFx == 5) {
                    _CharFXPlay(charNo, 0x10C, voiceFlag);
                }
                else {
                    _CharFXPlay(charNo, 0x115, voiceFlag);
                }
            }
            break;
        case 8:
            if (frameNo == 0) {
                _CharFXPlay(charNo, 0x118, voiceFlag);
            }
            break;
        case 0x14:
        case 0x50:
            if (frameNo == 0 && !(workP->attr & 0x14)) {
                _CharFXPlay(charNo, 0x123, voiceFlag);
            }
            if (omMp7OvlNow()) {
                /* batch-1214: MP7 games loop this scream move (La Bomba blown away): once per move */
                workP->attr |= 4;
                attrOld |= 4;
            }
            break;
        case 0x3B:
        case 0x48:
            if (frameNo == 0 && !(workP->attr & 0x12)) {
                _CharFXPlay(charNo, 0x122, voiceFlag);
            }
            break;
        case 0x3F:
        case 0x53:
        case 0x57:
            if (frameNo == 0 && !(workP->attr & 0x12)) {
                _CharFXPlay(charNo, 0x124, voiceFlag);
            }
            workP->attr |= 2;
            attrOld |= 2;
            break;
        case 0x4B:
            if (frameNo == lbl_801D3600[charNo] && !(workP->attr & 0x12)) {
                _CharFXPlay(charNo, 0x124, voiceFlag);
                workP->attr |= 2;
                attrOld |= 2;
            }
            break;
        case 0x4C:
            if (frameNo == lbl_801D3608[charNo] && !(workP->attr & 0x12)) {
                _CharFXPlay(charNo, 0x124, voiceFlag);
                workP->attr |= 2;
                attrOld |= 2;
            }
            break;
        case 0x17:
            if (!(workP->attr & 0x12)) {
                if (omcurovl < DLL_w01dll && frameNo == lbl_801D35F0[charNo]) {
                    _CharFXPlay(charNo, 0x124, voiceFlag);
                    workP->attr |= 2;
                    attrOld |= 2;
                }
                else if (omcurovl >= DLL_w01dll && frameNo == lbl_801D35F8[charNo]) {
                    _CharFXPlay(charNo, 0x122, voiceFlag);
                    workP->attr |= 2;
                    attrOld |= 2;
                }
            }
            break;
        case 0x18:
            if (frameNo == lbl_801D3610[charNo] && !(workP->attr & 0x14)) {
                _CharFXPlay(charNo, 0x121, voiceFlag);
                workP->attr |= 4;
                attrOld |= 4;
            }
            break;
        case 0x2A:
        case 0x72:
            if (frameNo == 0 && !(workP->attr & 0x14)) {
                _CharFXPlay(charNo, 0x121, voiceFlag);
            }
            workP->attr |= 4;
            attrOld |= 4;
            break;
        case 0x49:
        case 0x4E:
            if (frameNo == 0 && !(workP->attr & 0x14)) {
                _CharFXPlay(charNo, 0x12E, voiceFlag);
            }
            workP->attr |= 4;
            attrOld |= 4;
            break;
    }
    if (skipAnimUpdate == 0) {
        if (!(attrOld & 4)) {
            workP->attr &= ~4;
        }
        if (!(attrOld & 2)) {
            workP->attr &= ~2;
        }
    }
}

static s32 _CharFXPlay(s16 charNo, s16 seNo, u8 voiceFlag)
{
    CHARWORK *workP = &charWork[charNo];
    HU3DMODEL *modelP = &Hu3DData[workP->modelId];
    if (voiceFlag & 1) {
#ifdef NON_MATCHING
        return 0;
#else
        return;
#endif
    }
    if (workP->attr & 8) {
        return CharFXPlayPos(charNo, seNo, &modelP->pos);
    }
    else {
        return CharFXPlay(charNo, seNo);
    }
}

static void EffectInit(void)
{
    HU3DPARTICLEDATA *particleDataP;
    HU3DPARTICLE *particleP;
    void *data;
    ANIMDATA *anim;
    s16 effInitF;
    s16 i;
    s16 j;

    effInitF = FALSE;
    for (i = 0; i < CHAR_EFFECT_AND_PARTICLE_MAX; i++) {
        if (effectMdl[i] == -1) {
            data = HuDataSelHeapReadNum(effectDataTbl[i].dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
            anim = HuSprAnimRead(data);
            effectMdl[i] = Hu3DParticleCreate(anim, effectDataTbl[i].maxCnt);
            if (i == CHAR_EFFECT_AND_PARTICLE_MAX - 1) {
                Hu3DParticleAnimModeSet(effectMdl[i], 0);
            }
            Hu3DParticleHookSet(effectMdl[i], UpdateEffect);
            if (!particleData[i]) {
                particleData[i] = HuMemDirectMalloc(HEAP_HEAP, effectDataTbl[i].maxCnt * sizeof(EFFECTPARAM));
            }
            Hu3DParticleBlendModeSet(effectMdl[i], effectDataTbl[i].blendMode);
            particleP = Hu3DData[effectMdl[i]].hookData;
            particleP->emitCnt = 0;
            particleP->work = particleData[i];
            particleP->count = 1;
            particleDataP = particleP->data;
            for (j = 0; j < particleP->maxCnt; j++, particleDataP++) {
                particleDataP->scale = 0.0f;
            }
            effInitF = TRUE;
        }
    }
    if (effInitF != 0) {
        HuDataDirClose(DATADIR_EFFECT);
    }
}

static s16 EffectDustCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param)
{
    HU3DMODEL *modelP = &Hu3DData[modelId];
    if (effectMdl[2] == -1) {
        return -1;
    }
    scale *= modelP->scale.x;
    return EffectCreate(effectMdl[2], modelP->cameraBit, posX, posY, posZ, scale, param);
}

static s16 EffectSmokeCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param)
{
    HU3DMODEL *modelP = &Hu3DData[modelId];
    if (effectMdl[3] == -1) {
        return -1;
    }
    scale *= modelP->scale.x;
    return EffectCreate(effectMdl[3], modelP->cameraBit, posX, posY, posZ, scale, param);
}

static s16 EffectDotCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param)
{
    HU3DMODEL *modelP = &Hu3DData[modelId];
    if (effectMdl[6] == -1) {
        return -1;
    }
    scale *= modelP->scale.x;
    return EffectCreate(effectMdl[6], modelP->cameraBit, posX, posY, posZ, scale, param);
}

static s16 EffectStarCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param)
{
    HU3DMODEL *modelP = &Hu3DData[modelId];
    if (effectMdl[4] == -1) {
        return -1;
    }
    scale *= modelP->scale.x;
    return EffectCreate(effectMdl[4], modelP->cameraBit, posX, posY, posZ, scale, param);
}

static s16 EffectWarnCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param)
{
    HU3DMODEL *modelP = &Hu3DData[modelId];
    if (effectMdl[0] == -1) {
        return -1;
    }
    scale *= modelP->scale.x;
    return EffectCreate(effectMdl[0], modelP->cameraBit, posX, posY, posZ, scale, param);
}

static s16 EffectBirdCreate(s16 modelId, float posX, float posY, float posZ, float scale, EFFECTPARAM *param)
{
    HU3DMODEL *modelP = &Hu3DData[modelId];
    if (effectMdl[7] == -1) {
        return -1;
    }
    scale *= modelP->scale.x;
    return EffectCreate(effectMdl[7], modelP->cameraBit, posX, posY, posZ, scale, param);
}

static s16 EffectCreate(s16 type, s16 cameraBit, float posX, float posY, float posZ, float scale, EFFECTPARAM *param)
{
    HU3DMODEL *modelP;
    HU3DPARTICLE *particleP;
    EFFECTPARAM *effParam;
    HU3DPARTICLEDATA *particleDataP;
    s16 i;

    if (type < 0 || type >= HU3D_MODEL_MAX) {
        return -1;
    }
    modelP = &Hu3DData[type];
    particleP = modelP->hookData;
    if (particleP == NULL || particleP->work == NULL || particleP->data == NULL) {
        return -1;
    }
    effParam = particleP->work;
    particleDataP = &particleP->data[particleP->emitCnt];
    for (i = particleP->emitCnt; i < particleP->maxCnt; i++, particleDataP++) {
        if (!particleDataP->scale) {
            break;
        }
    }
    if (i >= particleP->maxCnt) {
        particleDataP = particleP->data;
        for (i = 0; i < particleP->maxCnt; i++, particleDataP++) {
            if (!particleDataP->scale) {
                break;
            }
        }
    }
    if (i != particleP->maxCnt) {
        effParam[i] = *param;
        particleDataP->cameraBit = cameraBit;
        particleDataP->pos.x = posX;
        particleDataP->pos.y = posY;
        particleDataP->pos.z = posZ;
        particleDataP->vel = param->vel;
        particleDataP->color.r = param->colorBegin.r;
        particleDataP->color.g = param->colorBegin.g;
        particleDataP->color.b = param->colorBegin.b;
        particleDataP->color.a = param->colorBegin.a;
        particleDataP->scaleBase = scale;
        particleDataP->scale = scale;
        particleDataP->time = 0;
        particleDataP->parManId = HU3D_PARMANID_NONE;
        particleP->emitCnt = i;
    }
    else {
        return -1;
    }
    return i;
}

static void UpdateEffect(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix)
{
    EFFECTPARAM *effParam = particle->work;
    HU3DPARTICLEDATA *particleDataP;
    s16 var_r28;
    s16 i;

    if (particle->count == 0) {
        particleDataP = particle->data;
        for (i = 0; i < particle->maxCnt; i++, particleDataP++) {
            particleDataP->scale = 0.0f;
        }
    }
    particleDataP = particle->data;
    for (i = 0; i < particle->maxCnt; i++, particleDataP++) {
        if (particleDataP->scale) {
            if (particleDataP->parManId == -1) {
                particleDataP->vel.x *= effParam[i].velDecay.x;
                particleDataP->vel.y *= effParam[i].velDecay.y;
                particleDataP->vel.z *= effParam[i].velDecay.z;
                VECAdd(&particleDataP->vel, &particleDataP->pos, &particleDataP->pos);
                particleDataP->vel.y += effParam[i].gravity;
                var_r28 = particleDataP->color.r + effParam[i].colorWeight * (effParam[i].colorEnd.r - effParam[i].colorBegin.r);
                if (var_r28 < 0) {
                    var_r28 = 0;
                }
                else if (var_r28 > 0xFF) {
                    var_r28 = 0xFF;
                }
                particleDataP->color.r = var_r28;
                var_r28 = particleDataP->color.g + effParam[i].colorWeight * (effParam[i].colorEnd.g - effParam[i].colorBegin.g);
                if (var_r28 < 0) {
                    var_r28 = 0;
                }
                else if (var_r28 > 0xFF) {
                    var_r28 = 0xFF;
                }
                particleDataP->color.g = var_r28;
                var_r28 = particleDataP->color.b + effParam[i].colorWeight * (effParam[i].colorEnd.b - effParam[i].colorBegin.b);
                if (var_r28 < 0) {
                    var_r28 = 0;
                }
                else if (var_r28 > 0xFF) {
                    var_r28 = 0xFF;
                }
                particleDataP->color.b = var_r28;
                var_r28 = particleDataP->color.a + effParam[i].alphaBase;
                if (var_r28 < 1) {
                    particleDataP->scale = 0.0f;
                }
                particleDataP->color.a = var_r28;
                if (particleDataP->scale) {
                    if (effParam[i].attr & 1) {
                        particleDataP->scale = particleDataP->scaleBase * (((particleDataP->time + i) & 1) ? 1.0 : 0.5);
                    }
                    else {
                        particleDataP->scale = particleDataP->scaleBase;
                    }
                    particleDataP->scaleBase += effParam[i].scaleVel;
                    if (particleDataP->scaleBase <= 0.01f) {
                        particleDataP->scale = 0.0f;
                    }
                }
                particleDataP->time++;
            }
            else {
                switch (particleDataP->parManId) {
                    case 0:
                        RotateEffect(particleDataP);
                        break;
                    case 1:
                        PlayEffectSound(particleDataP);
                        break;
                    case 2:
                        UpdateModelEffect(particleDataP);
                        break;
                }
            }
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3DPARTICLEDATA));
}

static void RotateEffect(HU3DPARTICLEDATA *particleDataP)
{
    HU3DMODEL *modelP = &Hu3DData[(s32)particleDataP->vel.x];
    float var_f31;

    if (particleDataP->time < 8) {
        var_f31 = 0.3 + sind(40.0f + 10.0f * (particleDataP->time + 1));
        particleDataP->scale = 50.0f * var_f31 * modelP->scale.x;
        particleDataP->color.a = 0xFF;
        var_f31 = 0.3 + sind(15.0f * (particleDataP->time + 1));
    }
    else {
        var_f31 = 0.3 + sind(135);
    }
    var_f31 *= modelP->scale.x;
    particleDataP->pos.x = modelP->pos.x + particleDataP->accel.x * var_f31;
    particleDataP->pos.y = modelP->pos.y + particleDataP->vel.y * modelP->scale.x + particleDataP->accel.y * var_f31;
    particleDataP->pos.z = modelP->pos.z + particleDataP->accel.z * var_f31;
    if (particleDataP->time > 20) {
        particleDataP->color.a -= 32;
        particleDataP->scale -= 8.0f * modelP->scale.x;
        if (particleDataP->scale < 0.0f) {
            particleDataP->scale = 0.0f;
        }
    }
    particleDataP->time++;
}

static float voiceParam[16]
    = { 110.0f, 160.0f, 110.0f, 160.0f, 150.0f, 180.0f, 130.0f, 160.0f, 130.0f, 160.0f, 150.0f, 160.0f, 150.0f, 180.0f, 120.0f, 210.0f };

static void PlayEffectSound(HU3DPARTICLEDATA *particleDataP)
{
    HU3DMODEL *modelP;
    CHARWORK *workP;
    s16 temp_r26;
    s16 temp_r28;
    s16 var_r25;

    temp_r28 = particleDataP->vel.x;
    workP = &charWork[temp_r28];
    modelP = &Hu3DData[workP->modelId];
    if (particleDataP->time < 0x14 && particleDataP->scale < 40.0f * modelP->scale.x) {
        particleDataP->scale += 4.0f * modelP->scale.x;
    }
    particleDataP->color.a = 0xFF;
    if (workP->motNoCurr == 0x16 || workP->motNoShiftCurr == 0x16) {
        var_r25 = voiceParam[temp_r28 * 2];
    }
    else {
        var_r25 = voiceParam[temp_r28 * 2 + 1];
    }
    temp_r26 = (particleDataP->time * 5) % 360;
    particleDataP->pos.x = modelP->pos.x + 40.0 * sind(particleDataP->vel.y + temp_r26) * modelP->scale.x;
    particleDataP->pos.y = modelP->pos.y + var_r25 * modelP->scale.x;
    particleDataP->pos.z = modelP->pos.z + 40.0 * cosd(particleDataP->vel.y + temp_r26) * modelP->scale.x;
    particleDataP->time++;
    if (particleDataP->time >= 0x8F) {
        particleDataP->time = 0x48;
    }
    if (workP->motNoCurr != 0x15 && workP->motNoCurr != 0x16 && workP->motNoCurr != 0x79 && particleDataP->time > 0x1E) {
        particleDataP->scale -= 4.0f * modelP->scale.x;
        if (particleDataP->scale < 0.0f) {
            particleDataP->scale = 0.0f;
            workP->attr &= ~1;
            if (particleDataP->vel.y == 0.0) {
                _CharFXPlay(temp_r28, 0x100, workP->attr);
            }
        }
    }
}

HU3DMOTID CharMotionCreate(s16 charNo, s32 data_num)
{
    CHARWORK *workP;
    s16 i;
    s16 motNo;
    u32 dir;
    void *data;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return -1;
    }
    workP = &charWork[charNo];
    if (workP->modelId == -1) {
        return -1;
    }
    for (motNo = 0; motNo < 32; motNo++) {
        if (workP->motId[motNo] == -1) {
            break;
        }
    }
    if (motNo == CHAR_MOT_MAX) {
        return HU3D_MOTID_NONE;
    }
    dir = data_num & 0xFFFF0000;
    for (i = 0; i < CHARNO_MAX; i++) {
        if (dir == charDirTbl[i][2]) {
            break;
        }
    }
    if (i != CHARNO_MAX  || dir == 0) {
        data_num &= 0xFFFF;
        /* v17z113: whenever the character's moves are not in ARAM (always on a board), read the one
         * file off the disc. The old fallback pulled the whole folder (1.3 MB) into the small DVD heap
         * for a single move: on the heavy ported boards that can run it dry (OSPanic dvd.c:75, a
         * freeze with the music still playing, seen with a guest on the Inferno's Warp space). */
        if (!HuARDirCheck(charDirTbl[charNo][2])) {
            data = HuDataReadNumHeapShortForce(data_num | charDirTbl[charNo][2], HU_MEMNUM_OVL, HEAP_MODEL);
        }
        else {
            data = HuAR_ARAMtoMRAMFileRead(data_num | charDirTbl[charNo][2], HU_MEMNUM_OVL, HEAP_MODEL);
        }
        if (!data) {
            data = HuDataSelHeapReadNum(data_num | charDirTbl[charNo][2], HU_MEMNUM_OVL, HEAP_MODEL);
        }
        workP->motNoTbl[motNo] = data_num;
    }
    else {
        data = CharGuestMgMotionRead(charNo, data_num); /* v17z120: a guest's own fit of this move */
        if (!data) {
            data = HuDataSelHeapReadNum(data_num, HU_MEMNUM_OVL, HEAP_MODEL);
        }
        workP->motNoTbl[motNo] = HU3D_MOTID_NONE;
    }
    workP->motId[motNo] = Hu3DJointMotion(workP->modelId, data);
    workP->voiceFlag[motNo] = 0;
    charMp7MotNo[charNo][motNo] = -1;
    return workP->motId[motNo];
}

/* v17z288: MP7 motion voices. MP7's chrman plays a character's voice from the motion itself (like MP4
 * does for MP4 motion numbers): win pose, shock... MP7 games never call a voice for those, so with
 * MP7 moves the characters stayed silent (Take Me Ohm: no voice when zapped or winning). MP7 code
 * tags its motions with the MP7 mario.bin file number (lib Mp7CharMotionCreate); UpdateChar plays the
 * MP4 voice at the MP7 frame. Only moves whose MP4 stand-in has no voice of its own are listed. */
void CharMotionMp7NoSet(s16 charNo, HU3DMOTID motId, s32 mp7No)
{
    CHARWORK *workP;
    s16 i;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    workP = &charWork[charNo];
    for (i = 0; i < CHAR_MOT_MAX; i++) {
        if (workP->motId[i] == motId) {
            charMp7MotNo[charNo][i] = mp7No;
            charMp7VoiceFrame[charNo][i] = -1;
            return;
        }
    }
}

static const u8 mp7WinVoiceFrame[8] = { 18, 0, 30, 106, 0, 18, 0, 24 }; /* MP6/MP7 winAnimLen, MP4 order */

static void UpdateCharMp7Voice(s16 charNo, s16 slot, s16 frameNo)
{
    CHARWORK *workP = &charWork[charNo];
    s16 last = charMp7VoiceFrame[charNo][slot];
    s16 trig;
    s16 seNo;

    if ((u16)(charMp7Tick[charNo] - charMp7VoiceTick[charNo][slot]) > 1) {
        last = -1; /* the motion was not playing last frame: a new start */
    }
    charMp7VoiceTick[charNo][slot] = charMp7Tick[charNo];
    if (last == 0x7FFF) {
        return; /* played once already while this motion keeps looping */
    }
    charMp7VoiceFrame[charNo][slot] = frameNo;
    switch (charMp7MotNo[charNo][slot]) {
        case 11: /* win (MP6 c000m1_306) */
            trig = (charNo < 8) ? mp7WinVoiceFrame[charNo] : 18;
            seNo = 0x124;
            break;
        case 24: /* burnt / zapped, MP4 0x13 stand-in has smoke only (MP6 c000m1_321) */
            trig = 0;
            seNo = 0x123;
            break;
        default:
            return;
    }
    if (workP->attr & 0x10) {
        return;
    }
    if (frameNo >= trig && last < trig) {
        _CharFXPlay(charNo, seNo, workP->voiceFlag[slot]);
        charMp7VoiceFrame[charNo][slot] = 0x7FFF;
    }
}

void CharMotionNoSet(s16 charNo, HU3DMOTID motId, s32 motNo)
{
    CHARWORK *workP;
    s16 i;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    workP = &charWork[charNo];
    for (i = 0; i < ARRAY_COUNT(workP->motId); i++) {
        if (workP->motId[i] == motId) {
            break;
        }
    }
    if (i != ARRAY_COUNT(workP->motId)) {
        workP->motNoTbl[i] = motNo;
    }
}

void CharMotionKill(s16 charNo, u32 motId)
{
    CHARWORK *workP;
    s16 i;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    workP = &charWork[charNo];
    for (i = 0; i < ARRAY_COUNT(workP->motId); i++) {
        if (workP->motId[i] == motId) {
            workP->motId[i] = -1;
            charMp7MotNo[charNo][i] = -1;
            break;
        }
    }
    Hu3DMotionKill(motId);
}

void CharMotionDataClose(s16 charNo)
{
    s16 i;

    if (charNo == CHARNO_NONE) {
        for (i = 0; i < CHARNO_MAX; i++) {
            CharMotionDataClose(i);
        }
    }
    else {
        HuDataDirClose(charDirTbl[charNo][2]);
    }
}

void CharModelDataClose(s16 charNo)
{
    s16 i;

    if (charNo == CHARNO_NONE) {
        for (i = 0; i < CHARNO_MAX; i++) {
            CharModelDataClose(i);
            // Required to match.
            (void)i;
            (void)charNo;
        }
    }
    else {
        HuDataDirClose(charDirTbl[charNo][0]);
        HuDataDirClose(charDirTbl[charNo][1]);
        HuDataDirClose(charDirTbl[charNo][2]);
    }
}

/* v17z232: Wingin' It and Picture This crashed in the very last CharModelKill(-1) of the game:
   HuPrcKill got the process pointer 0xFFFF0000 (a character or item-hook process slot written over
   while an MP7 game ran; v17z227 removes the likely writer, MP7 tables read with Koopa Kid's
   number 12). A slot that does not hold a main-memory address is logged and left alone instead. */
static BOOL CharPrcValid(HUPROCESS *process, s32 slot)
{
#ifdef TARGET_PC
    if (PpcPtrValidAlign(process, 4)) {
        return TRUE;
    }
    OSReport("chrman: process slot %d holds %p, not killed\n", slot, (void *)process);
    return FALSE;
#else
    u32 addr = (u32)process;

    if (addr >= 0x80000000 && addr < 0x81800000 && (addr & 3) == 0) {
        return TRUE;
    }
    OSReport("chrman: process slot %d holds %08x, not killed\n", slot, addr);
    return FALSE;
#endif
}

void CharModelKill(s16 charNo)
{
    CHARWORK *workP;
    s16 i;

    if (charNo == CHARNO_NONE) {
        for (i = 0; i < CHARNO_MAX; i++) {
            CharModelKill(i);
        }
        for (i = 0; i < ARRAY_COUNT(dustFlags); i++) {
            dustFlags[i] = 0;
        }
        return;
    }
    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    CharMotionDataClose(charNo);
    workP = &charWork[charNo];
    for (i = 0; i < ARRAY_COUNT(workP->motId); i++) {
        if (workP->motId[i] != HU3D_MOTID_NONE) {
            Hu3DMotionKill(workP->motId[i]);
        }
        workP->motId[i] = HU3D_MOTID_NONE;
    }
    if (workP->modelId != HU3D_MODELID_NONE) {
        Hu3DModelKill(workP->modelId);
        if (charDefMotId[charNo] != HU3D_MOTID_NONE) {
            Hu3DMotionKill(charDefMotId[charNo]);
        }
    }
    charDefMotId[charNo] = HU3D_MOTID_NONE;
    workP->modelId = HU3D_MODELID_NONE;
    for (i = 0; i < CHARNO_MAX; i++) {
        if (charWork[i].modelId != HU3D_MODELID_NONE) {
            break;
        }
    }
    if (i == CHARNO_MAX) {
        for (i = 0; i < CHAR_EFFECT_AND_PARTICLE_MAX; i++) {
            if (effectMdl[i] != HU3D_MODELID_NONE) {
                Hu3DModelKill(effectMdl[i]);
            }
            effectMdl[i] = HU3D_MODELID_NONE;
        }
    }
    if (workP->process && !CharPrcValid(workP->process, charNo)) {
        workP->process = NULL;
    }
    if (workP->process) {
        if (workP->process->user_data != NULL) {
            HuMemDirectFree(workP->process->user_data);
        }
        HuPrcKill(workP->process);
        for (i = 0; i < ARRAY_COUNT(itemHookProcess); i++) {
            if (itemHookProcess[i] && CharPrcValid(itemHookProcess[i], 100 + i)) {
                HuPrcKill(itemHookProcess[i]);
            }
            itemHookProcess[i] = NULL;
        }
        workP->process = NULL;
    }
}

void CharMotionSet(s16 charNo, HU3DMOTID motId)
{
    CHARWORK *workP;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    workP = &charWork[charNo];
    EyeBmpUpdate(charNo);
    Hu3DMotionSet(workP->modelId, motId);
}

static void EyeBmpUpdate(s16 charNo)
{
    CHARWORK *workP;
    HU3DMODEL *modelP;
    HSFATTRIBUTE *attrP;
    s16 modelBit;
    s16 i;
    char **eyeBmp;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    workP = &charWork[charNo];
    if (workP->modelId < 0 || workP->modelId >= HU3D_MODEL_MAX) {
        return;
    }
    modelP = &Hu3DData[workP->modelId];
    if (modelP->hsf == NULL || modelP->hsf->attribute == NULL) {
        return;
    }
    attrP = modelP->hsf->attribute;
    for (i = 0, modelBit = 1; i < 4; i++, modelBit <<= 1) {
        if (modelBit & workP->model) {
            break;
        }
    }
    if (i < 4) {
        eyeBmp = CharModelEyeBmpGet(charNo, workP->model);
        for (i = 0; i < modelP->hsf->attributeNum; i++, attrP++) {
            if (attrP->bitmap == NULL || attrP->bitmap->name == NULL) {
                continue;
            }
            if ((attrP->bitmap->name[0] == eyeBmp[0][0] && strcmp(attrP->bitmap->name, eyeBmp[0]) == 0)
            || (attrP->bitmap->name[0] == eyeBmp[1][0] && strcmp(attrP->bitmap->name, eyeBmp[1]) == 0)) {
                if (attrP->animWorkP) {
                    HU3DATTRANIM *particleDataP = attrP->animWorkP;
                    particleDataP->trans3D.x = particleDataP->trans3D.y = particleDataP->trans3D.z = 0.0f;
                    particleDataP->rot.x = particleDataP->rot.y = particleDataP->rot.z = 0.0f;
                }
            }
        }
    }
}

char *charEyeBmpNameTbl[64] = { "s3c000m1_eyes", "s3c000m1_eyes", "s3c000m1_eyes", "s3c000m1_eyes", "s3c000m2_eyes", "s3c000m2_eyes", "s3c000m3_eyes",
    "s3c000m3_eyes", "S3c001m0_eye", "S3c001m0_eye", "S3c001m1_eye", "S3c001m1_eye", "c001m3_eye", "c001m3_eye", "c001m3_eye", "c001m3_eye",
    "s3c002m0_r_eye", "s3c002m0_l_eye", "s3c002m1_r_eye", "s3c002m1_l_eye", "s3c002m2_r_eye", "s3c002m2_l_eye", "", "", "eye1", "eye2", "S3c003m1",
    "S3c003m1", "eye1", "eye2", "eye1", "eye2", "GC-eyes", "GC-eyes", "s3c004m1_eye", "s3c004m1_eye", "Clswario_eye_l1_AUTO12",
    "Clswario_eye_l1_AUTO13", "", "", "m_donkey_eye4", "m_donkey_eye5", "S3donkey_eye", "S3donkey_eye", "m_donkey_eye1", "m_donkey_eye2", "", "",
    "GC-eyes", "GC-eyes", "s3c007m1_Eye_L", "s3c007m1_Eye_R", "mat87", "mat89", "", "", "clswaluigi_eye_l1_AUTO1", "clswaluigi_eye_l1_AUTO2",
    "s3c007_m1_eye", "s3c007_m1_eye", "clswaluigi_eye_l1_AUTO9", "clswaluigi_eye_l1_AUTO10", "", "" };

char **CharModelEyeBmpGet(s16 charNo, s16 model)
{
    s16 bit;
    s16 i;

    for (i = 0, bit = 1; i < 3; i++, bit <<= 1) {
        if (bit & model) {
            break;
        }
    }
    return &charEyeBmpNameTbl[charNo * (CHAR_MODEL_MAX * 2) + i * 2];
}

static char *hookNameTbl[CHARNO_MAX * 5]
    = { "a-itemhook-r", "a-itemhook-l", "a-itemhook-fr", "a-itemhook-fl", "a-itemhook-body", "a-itemhook-r", "a-itemhook-l", "a-itemhook-fr",
          "a-itemhook-fl", "a-itemhook-body", "a-itemhook-r", "a-itemhook-l", "a-itemhook-fr", "a-itemhook-fl", "a-itemhook-body", "a-itemhook-r",
          "a-itemhook-l", "a-itemhook-fr", "a-itemhook-fl", "a-itemhook-body", "a-itemhook-r", "a-itemhook-l", "a-itemhook-fr", "a-itemhook-fl",
          "a-itemhook-body", "a-itemhook-r", "a-itemhook-l", "a-itemhook-fr", "a-itemhook-fl", "a-itemhook-body", "a-itemhook-r", "a-itemhook-l",
          "a-itemhook-fr", "a-itemhook-fl", "a-itemhook-body", "a-itemhook-r", "a-itemhook-l", "a-itemhook-fr", "a-itemhook-fl", "a-itemhook-body" };

char *CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo)
{
    s16 i;
    s16 bit;

    for (i = 0, bit = 1; i < 3; i++, bit <<= 1) {
        if (bit & model) {
            break;
        }
    }
    return hookNameTbl[charNo * 5 + hookNo];
}

void CharMotionTimeSet(s16 charNo, float time)
{
    CHARWORK *workP = &charWork[charNo];

    Hu3DMotionTimeSet(workP->modelId, time);
}

float CharMotionTimeGet(s16 charNo)
{
    CHARWORK *workP = &charWork[charNo];

    return Hu3DMotionTimeGet(workP->modelId);
}

float CharMotionMaxTimeGet(s16 charNo)
{
    CHARWORK *workP = &charWork[charNo];

    return Hu3DMotionMaxTimeGet(workP->modelId);
}

s32 CharMotionEndCheck(s16 charNo)
{
    CHARWORK *workP = &charWork[charNo];

    return Hu3DMotionEndCheck(workP->modelId);
}

s16 CharMotionShiftIDGet(s16 charNo)
{
    CHARWORK *workP = &charWork[charNo];

    return Hu3DMotionShiftIDGet(workP->modelId);
}

void CharMotionShiftSet(s16 charNo, HU3DMOTID motId, float start, float end, u32 attr)
{
    CHARWORK *workP;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    workP = &charWork[charNo];
    Hu3DMotionShiftSet(workP->modelId, motId, start, end, attr);
}

float CharMotionShiftTimeGet(s16 charNo)
{
    CHARWORK *workP = &charWork[charNo];

    return Hu3DMotionShiftTimeGet(workP->modelId);
}

void CharMotionSpeedSet(s16 charNo, float speed)
{
    CHARWORK *workP = &charWork[charNo];

    Hu3DMotionSpeedSet(workP->modelId, speed);
}

void CharEffectLayerSet(s16 layerNo)
{
    s16 i;

    for (i = 0; i < CHAR_EFFECT_AND_PARTICLE_MAX; i++) {
        if (effectMdl[i] != HU3D_MODELID_NONE) {
            Hu3DModelLayerSet(effectMdl[i], layerNo);
        }
    }
}

static inline Process *CharModelItemHookCreateInlineFunc(void)
{
    s16 i;

    for (i = 0; i < ARRAY_COUNT(itemHookProcess); i++) {
        if (!itemHookProcess[i]) {
            break;
        }
    }
    if (i == ARRAY_COUNT(itemHookProcess)) {
        return NULL;
    }
    else {
        itemHookProcess[i] = HuPrcCreate(CreateHookDust, 0x64, 0x2000, 0);
        return itemHookProcess[i];
    }
}

typedef struct HookDustWork_s {
    u16 cameraBit;
    HU3DMODELID modelId;
} HOOKDUSTWORK; // Size 4

void CharModelHookDustCreate(s16 charNo, char *objName)
{
    CHARWORK *workP;
    HU3DMODEL *modelP;
    HSFOBJECT *objPtr;
    HSFCONSTDATA *constData;
    Process *process;
    HOOKDUSTWORK *hookDustWork;
    s16 hookMdlId;
    Mtx hookMtx;
    HuVecF temp;
    char *alias;

    if (charNo < 0 || charNo >= CHARNO_MAX || objName == NULL) {
        return;
    }
    workP = &charWork[charNo];
    if (workP->modelId < 0 || workP->modelId >= HU3D_MODEL_MAX) {
        return;
    }
    objPtr = Hu3DModelObjPtrGet(workP->modelId, objName);
    if (objPtr == NULL) {
        alias = Hu3DMp7HookAlias(workP->modelId, objName, TRUE);
        if (alias != NULL) {
            objName = alias;
            objPtr = Hu3DModelObjPtrGet(workP->modelId, objName);
        }
    }
    if (objPtr == NULL || objPtr->constData == NULL) {
        return;
    }
    Hu3DModelObjMtxGet(workP->modelId, objName, hookMtx);
    constData = objPtr->constData;
    hookMdlId = constData->hookMdlId;
    if (hookMdlId >= 0 && hookMdlId < HU3D_MODEL_MAX) {
        Hu3DModelHookObjReset(workP->modelId, objName);
        process = CharModelItemHookCreateInlineFunc();
        if (!process) {
            Hu3DModelAttrSet(hookMdlId, HU3D_ATTR_DISPOFF);
            return;
        }
        hookDustWork = HuMemDirectMallocNum(HEAP_HEAP, sizeof(HOOKDUSTWORK), HU_MEMNUM_OVL);
        if (hookDustWork == NULL) {
            s16 j;
            for (j = 0; j < ARRAY_COUNT(itemHookProcess); j++) {
                if (itemHookProcess[j] == process) {
                    itemHookProcess[j] = NULL;
                }
            }
            HuPrcKill(process);
            Hu3DModelAttrSet(hookMdlId, HU3D_ATTR_DISPOFF);
            return;
        }
        process->user_data = hookDustWork;
        modelP = &Hu3DData[hookMdlId];
        Hu3DMtxTransGet(hookMtx, &temp);
        Hu3DModelPosSetV(hookMdlId, &temp);
        Hu3DMtxRotGet(hookMtx, &temp);
        mtxRot(modelP->mtx, temp.x, temp.y, temp.z);
        Hu3DMtxScaleGet(hookMtx, &temp);
        Hu3DModelScaleSetV(hookMdlId, &temp);
        hookDustWork->modelId = hookMdlId;
        hookDustWork->cameraBit = modelP->cameraBit;
    }
}

static void CreateHookDust(void)
{
    Mtx rootMtx;
    HuVecF pos;
    Process *process;
    s16 j;
    s16 i;
    HOOKDUSTWORK *hookDustWork = HuPrcCurrentGet()->user_data;
    HU3DMODEL *modelP = &Hu3DData[hookDustWork->modelId];
    Hu3DModelObjMtxGet(hookDustWork->modelId, "", rootMtx);
    pos.x = PGMinPos.x + (PGMaxPos.x - PGMinPos.x) / 2;
    pos.y = PGMinPos.y + (PGMaxPos.y - PGMinPos.y) / 2;
    pos.z = PGMinPos.z + (PGMaxPos.z - PGMinPos.z) / 2;
    for (i = 0; i < 40; i++) {
        modelP->pos.y += 4.0f;
        mtxRotCat(modelP->mtx, 24.0f, 0.0f, 0.0f);
        modelP->scale.x *= 0.95f;
        modelP->scale.y *= 0.95f;
        modelP->scale.z *= 0.95f;
        HuPrcVSleep();
    }
    Hu3DModelObjMtxGet(hookDustWork->modelId, "", rootMtx);
    pos.x = PGMinPos.x + (PGMaxPos.x - PGMinPos.x) / 2;
    pos.y = PGMinPos.y + (PGMaxPos.y - PGMinPos.y) / 2;
    pos.z = PGMinPos.z + (PGMaxPos.z - PGMinPos.z) / 2;
    Hu3DModelAttrSet(hookDustWork->modelId, HU3D_ATTR_DISPOFF);
    dustEffParam.vel.x = 0.0f;
    dustEffParam.vel.y = 0.0f;
    dustEffParam.vel.z = 0.0f;
    EffectDustCreate(hookDustWork->modelId, pos.x, pos.y, pos.z, 40.0f, &dustEffParam);
    for (i = 0; i < 8; i++) {
        dustEffParam.vel.x = frandmod(10) - 5;
        dustEffParam.vel.y = frandmod(10) - 5;
        dustEffParam.vel.z = frandmod(10) - 5;
        EffectDustCreate(hookDustWork->modelId, pos.x, pos.y, pos.z, 20.0f, &dustEffParam);
    }
    MTXIdentity(modelP->mtx);
    process = HuPrcCurrentGet();
    for (j = 0; j < ARRAY_COUNT(itemHookProcess); j++) {
        if (itemHookProcess[j] == process) {
            HuPrcKill(process);
            itemHookProcess[j] = NULL;
        }
    }
    while (1) {
        HuPrcVSleep();
    }
}

static EFFECTPARAM modelSmokeEffParam
    = { 0, 0xFF, 0xFF, 0xFF, 0xFF, 0x40, 0x20, 0x00, 0xFF, { 0.0f, 2.0f, 1.0f }, 0.95f, 0.95f, 0.95f, 0.0f, 0x00000000, 1.0f, -5.0f, 0.02f };

void CharEffectSmokeCreate(s16 cameraBit, HuVecF *pos)
{
    s16 effectNo;
    s16 i;
    HU3DPARTICLEDATA *particleDataP;
    HU3DPARTICLE *particleP;
    HU3DMODEL *modelP;

    for (i = 0; i < CHAR_EFFECT_AND_PARTICLE_MAX; i++) {
        effectNo = EffectCreate(effectMdl[3], cameraBit, pos->x, pos->y, pos->z, 20.0f, &modelSmokeEffParam);
        if (effectNo == -1) {
            break;
        }
        modelP = &Hu3DData[effectMdl[3]];
        particleP = modelP->hookData;
        particleDataP = &particleP->data[effectNo];
        particleDataP->parManId = 2;
        particleDataP->vel.x = 30.0 * sind(i * 45);
        particleDataP->vel.y = 30.0 * cosd(i * 45);
        particleDataP->vel.z = 0.0f;
        particleDataP->accel = *pos;
        particleDataP->speedDecay = 1.15f;
        particleDataP->colorIdx = 0.1f * (frandmod(20) - 10);
        particleDataP->color.a = 0xFF - frandmod(3) * 16;
    }
    for (i = 0; i < CHAR_EFFECT_AND_PARTICLE_MAX; i++) {
        effectNo = EffectCreate(effectMdl[3], cameraBit, pos->x, pos->y, pos->z, 10.0f, &modelSmokeEffParam);
        if (effectNo == -1) {
            break;
        }
        modelP = &Hu3DData[effectMdl[3]];
        particleP = modelP->hookData;
        particleDataP = &particleP->data[effectNo];
        particleDataP->parManId = 2;
        particleDataP->vel.x = frandmod(100) - 50;
        particleDataP->vel.y = frandmod(100) - 50;
        particleDataP->vel.z = frandmod(100) - 50;
        particleDataP->accel = *pos;
        particleDataP->speedDecay = 1.15f;
        particleDataP->colorIdx = 0.1f * (frandmod(20) - 10);
        particleDataP->color.a = 0xFF - frandmod(3) * 16;
    }
    effectNo = EffectCreate(effectMdl[3], cameraBit, pos->x, pos->y, pos->z, 10.0f, &modelSmokeEffParam);
    if (effectNo != -1) {
        modelP = &Hu3DData[effectMdl[3]];
        particleP = modelP->hookData;
        particleDataP = &particleP->data[effectNo];
        particleDataP->parManId = 2;
        particleDataP->vel.x = 0.0f;
        particleDataP->vel.y = 0.0f;
        particleDataP->vel.z = 0.0f;
        particleDataP->accel = *pos;
        particleDataP->colorIdx = 0.0f;
        particleDataP->speedDecay = 1.15f;
        particleDataP->color.a = 0xFF;
    }
}

static void UpdateModelEffect(HU3DPARTICLEDATA *particleDataP)
{
    float speed;
    float angle;
    s16 alpha;

    angle = 20.0f + 3.75f * particleDataP->time;
    if (angle > 90.0f) {
        angle = 90.0f;
    }
    speed = sind(angle);
    particleDataP->pos.x = particleDataP->accel.x + particleDataP->vel.x * speed;
    particleDataP->pos.y = particleDataP->accel.y + particleDataP->vel.y * speed;
    particleDataP->pos.z = particleDataP->accel.z + particleDataP->vel.z * speed;
    particleDataP->scale *= particleDataP->speedDecay;
    particleDataP->speedDecay -= 0.01;
    if (particleDataP->speedDecay < 1.0f) {
        particleDataP->speedDecay = 1.0f;
    }
    if (particleDataP->time > 8) {
        alpha = particleDataP->color.a;
        alpha -= 8;
        if (alpha < 0) {
            particleDataP->color.a = 0;
            particleDataP->scale = 0.0f;
        }
        else {
            particleDataP->color.a = alpha;
        }
    }
    particleDataP->time++;
}

static EFFECTPARAM coinEffParam
    = { 1, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xFF, { 0.0f, 2.0f, 1.0f }, 0.95f, 1.0f, 0.95f, -0.1f, 0x00000000, -0.2f, -8.0f, 0.0f };

void CharEffectCoinGlowCreate(s16 cameraBit, HuVecF *pos)
{
    s16 i;
    for (i = 0; i < 16; i++) {
        s16 angle = i * (360.0f / 16.0f);
        s16 effectNo;
        coinEffParam.vel.x = 5.0 * sind(angle);
        coinEffParam.vel.y = 0.1f * (frandmod(100) - 50);
        coinEffParam.vel.z = 5.0 * cosd(angle);
        effectNo = EffectCreate(effectMdl[5], cameraBit, pos->x, pos->y, pos->z, 30.0f, &coinEffParam);
        if (effectNo == -1) {
            break;
        }
    }
}

static EFFECTPARAM modelHitEffParam
    = { 0, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0x80, 0x00, 0xFF, { 0.0f, 2.0f, 1.0f }, 0.95f, 0.95f, 0.95f, 0.0f, 0x00000000, -0.2f, -16.0f, 0.05f };

static EFFECTPARAM hitGlowEffParam
    = { 0, 0xE0, 0x20, 0x20, 0xFF, 0xE0, 0x20, 0x20, 0xFF, { 0.0f, 2.0f, 1.0f }, 1.0f, 1.0f, 1.0f, 0.0f, 0x00000000, -0.2f, -12.0f, 0.05f };

void CharModelHitCreate(s16 charNo)
{
    CHARWORK *workP;
    HU3DMODEL *modelP;
    s16 motNo;
    Mtx mtx;
    HuVecF pos;
    HuVecF radius;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    workP = &charWork[charNo];
    if (workP->modelId < 0 || workP->modelId >= HU3D_MODEL_MAX) {
        return;
    }
    modelP = &Hu3DData[workP->modelId];

    for (motNo = 0; motNo < ARRAY_COUNT(workP->motId); motNo++) {
        if (workP->motId[motNo] == modelP->motId) {
            break;
        }
    }
    if (motNo != ARRAY_COUNT(workP->motId)) {
        Hu3DModelObjMtxGet(workP->modelId, "test11_tex_we-itemhook-r", mtx);
        pos.x = mtx[0][3];
        pos.y = mtx[1][3];
        pos.z = mtx[2][3];
        mtxRot(mtx, modelP->rot.x, modelP->rot.y, modelP->rot.z);
        radius.x = mtx[0][2];
        radius.y = mtx[1][2];
        radius.z = mtx[2][2];
        VECScale(&radius, &radius, 20.0f);
        VECAdd(&pos, &radius, &pos);
        CharEffectHitCreate(modelP->cameraBit, &pos, &modelP->rot);
    }
}

void CharEffectHitCreate(s16 cameraBit, HuVecF *pos, HuVecF *rot)
{
    Mtx mtx;
    HuVecF radius;
    HuVecF dir;
    HuVecF vel;
    s16 effectNo;
    s16 i;
    
    mtxRot(mtx, rot->x, rot->y, rot->z);
    radius.x = mtx[0][2];
    radius.y = mtx[1][2];
    radius.z = mtx[2][2];
    for (i = 0; i < 8; i++) {
        float angle = i * 45;
        dir.x = radius.x * radius.y * (1.0 - cosd(angle)) - radius.z * sind(angle);
        dir.y = radius.y * radius.y + (1.0f - radius.y * radius.y) * cosd(angle);
        dir.z = radius.y * radius.z * (1.0 - cosd(angle)) + radius.x * sind(angle);
        VECNormalize(&dir, &dir);
        VECScale(&dir, &modelHitEffParam.vel, 10.0f);
        effectNo = EffectCreate(effectMdl[4], cameraBit, pos->x, pos->y, pos->z, 20.0f, &modelHitEffParam);
        if (effectNo == -1) {
            break;
        }
        VECScale(&radius, &vel, -2.0 - 0.1 * frandmod(20));
        VECScale(&dir, &dir, 2.0f);
        VECAdd(&dir, &vel, &hitGlowEffParam.vel);
        effectNo = EffectCreate(effectMdl[6], cameraBit, pos->x, pos->y, pos->z, 20.0f, &hitGlowEffParam);
        if (effectNo == -1) {
            break;
        }
    }
}

static EFFECTPARAM shoeHitEffParam
    = { 0, 0x20, 0x20, 0xFF, 0xFF, 0x80, 0xFF, 0x20, 0xFF, 0.0f, 2.0f, 1.0f, 0.95f, 0.95f, 0.95f, 0.0f, 0x00000000, -0.2f, -16.0f, 0.06f };

static EFFECTPARAM shoeHitGlowEffParam
    = { 0, 0x20, 0xE0, 0x20, 0xFF, 0x20, 0xE0, 0x20, 0xFF, 0.0f, 2.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0x00000000, -0.2f, -12.0f, 0.05f };

void CharModelShoeHitCreate(s16 charNo)
{
    Mtx mtx;
    HuVecF pos;
    HuVecF radius;
    CHARWORK *workP;
    HU3DMODEL *modelP;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return;
    }
    workP = &charWork[charNo];
    if (workP->modelId < 0 || workP->modelId >= HU3D_MODEL_MAX) {
        return;
    }
    modelP = &Hu3DData[workP->modelId];

    Hu3DModelObjMtxGet(workP->modelId, "test11_tex_we-ske_R_shoe1", mtx);
    pos.x = mtx[0][3];
    pos.y = mtx[1][3];
    pos.z = mtx[2][3];
    mtxRot(mtx, modelP->rot.x, modelP->rot.y, modelP->rot.z);
    radius.x = mtx[0][2];
    radius.y = mtx[1][2];
    radius.z = mtx[2][2];
    VECScale(&radius, &radius, 30.0f);
    VECAdd(&pos, &radius, &pos);
    CharEffectShoeHitCreate(modelP->cameraBit, &pos, &modelP->rot);
}

void CharEffectShoeHitCreate(s16 cameraBit, HuVecF *pos, HuVecF *rot)
{
    Mtx mtx;
    HuVecF radius;
    HuVecF dir;
    HuVecF vel;
    s16 effectNo;
    s16 i;
    
    mtxRot(mtx, rot->x, rot->y, rot->z);
    radius.x = mtx[0][2];
    radius.y = mtx[1][2];
    radius.z = mtx[2][2];
    for (i = 0; i < 8; i++) {
        float angle = i * 45;
        dir.x = radius.x * radius.y * (1.0 - cosd(angle)) - radius.z * sind(angle);
        dir.y = radius.y * radius.y + (1.0f - radius.y * radius.y) * cosd(angle);
        dir.z = radius.y * radius.z * (1.0 - cosd(angle)) + radius.x * sind(angle);
        VECNormalize(&dir, &dir);
        VECScale(&dir, &shoeHitEffParam.vel, 10.0f);
        effectNo = EffectCreate(effectMdl[4], cameraBit, pos->x, pos->y, pos->z, 20.0f, &shoeHitEffParam);
        if (effectNo == -1) {
            break;
        }
        VECScale(&radius, &vel, -2.0 - 0.1 * frandmod(20));
        VECScale(&dir, &dir, 2.0f);
        VECAdd(&dir, &vel, &shoeHitGlowEffParam.vel);
        effectNo = EffectCreate(effectMdl[6], cameraBit, pos->x, pos->y, pos->z, 20.0f, &shoeHitGlowEffParam);
        if (effectNo == -1) {
            break;
        }
    }
}

void CharModelLayerSetAll2(s16 layerNo)
{
    CharEffectLayerSet(layerNo);
}

void CharMotionVoiceOnSet(s16 charNo, s16 motion, BOOL voiceOn)
{
    CHARWORK *workP = &charWork[charNo];
    s16 i;

    if (workP->modelId == HU3D_MODELID_NONE) {
        return;
    }
    for (i = 0; i < ARRAY_COUNT(workP->motId); i++) {
        if (workP->motId[i] == motion) {
            break;
        }
    }
    if (i != ARRAY_COUNT(workP->motId)) {
        if (!voiceOn) {
            workP->voiceFlag[i] |= 1;
        }
        else {
            workP->voiceFlag[i] &= ~1;
        }
    }
}

void CharModelVoicePanAutoSet(s16 charNo, BOOL voicePanAuto)
{
    CHARWORK *workP = &charWork[charNo];
    if (voicePanAuto) {
        workP->attr |= 8;
    }
    else {
        workP->attr &= ~8;
    }
}

void CharModelFxFlagSet(s16 charNo, BOOL fxFlag)
{
    CHARWORK *workP;

    if (charNo < 0 || charNo >= (s16)ARRAY_COUNT(dustFlags)) {
        return;
    }
    if (charNo >= CHARNO_MAX) {
        if (!fxFlag) {
            dustFlags[charNo] |= 0x10;
        }
        else {
            dustFlags[charNo] &= ~0x10;
        }
        return;
    }
    workP = &charWork[charNo];
    if (!fxFlag) {
        workP->attr |= 0x10;
    }
    else {
        workP->attr &= ~0x10;
    }
}

typedef struct NpcDustWork_s {
    HU3DMODELID modelId;
    HU3DMOTID motId;
    s16 type;
    s16 npcNo;
} NPCDUSTWORK;

Process *CharNpcDustSet(HU3DMODELID modelId, HU3DMOTID motId, s16 type, s16 npcNo)
{
    Process *parent = HuPrcCurrentGet();
    Process *process = HuPrcChildCreate(UpdateNpcDust, 0x64, 0x2000, 0, parent);
    
    if (process) {
        NPCDUSTWORK *work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(NPCDUSTWORK), HU_MEMNUM_OVL);
        process->user_data = work;
        work->modelId = modelId;
        work->motId = motId;
        work->type = type;
        work->npcNo = npcNo;
        EffectInit();
    }
#ifdef NON_MATCHING
    return process;
#endif
}

s32 CharNpcDustVoiceOffSet(HU3DMODELID modelId, HU3DMOTID motId, s16 type)
{
    s32 ret; // ! - uninitialized
#ifdef NON_MATCHING
    ret = 0;
#endif

    CharNpcDustSet(modelId, motId, type, CHAR_NPC_NONE);
    return ret;
}

static s8 npcSeTimeTbl[] = { 0x07, 0x20, 0x10, 0x28, 0x01, 0x1E, 0xE7, 0xE7, 0x01, 0x1E, 0x01, 0x1A, 0x01, 0x14, 0x13, 0x20, 0x02, 0x13 };

static u16 lbl_80131158[] = {
    0x0051,
    0x0053,
    0x0057,
    0x0101,
    0x0059,
    0x005B,
    0x0055,
    0x0069,
    0x006A,
};

// Unused?
static s8 lbl_8013116A[] = { 0x01, 0x20, 0x01, 0x15, 0x0A, 0x1E, 0xE7, 0xE7, 0x01, 0x1E, 0x01, 0x10, 0x01, 0x11, 0xE7, 0xE7, 0xE7, 0xE7 };

static u16 lbl_8013117C[] = { 0x0052, 0x0054, 0x0058, 0x0101, 0x005A, 0x005C, 0x0056, 0x0069, 0x006A };

static s8 lbl_8013118E[] = { 0x03, 0x37, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0x01, 0x1A, 0xE7, 0xE7 };

static u16 lbl_8013119C[] = { 0x0051, 0x0053, 0x0057, 0x0101, 0x0059, 0x0068, 0x0055 };

static s8 lbl_801311AA[] = { 0x04, 0x11, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0x01, 0x10, 0xE7, 0xE7 };

static u16 lbl_801311B8[] = { 0x0052, 0x0054, 0x0058, 0x0101, 0x005A, 0x0067, 0x0056 };

static s8 lbl_801311C6[] = { 0x01, 0x17, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7, 0xE7 };

static u16 lbl_801311D4[] = { 0x0051, 0x0053, 0x0057, 0x0101, 0x0059, 0x005B, 0x0055 };

static void UpdateNpcDust(void)
{
    HuVecF pos;
    HU3DMODEL *modelP;
    NPCDUSTWORK *work;
    s16 modelId;
    s16 time;
    s16 npcNo;
    s16 i;
    BOOL dustOff;

    work = HuPrcCurrentGet()->user_data;
    modelId = work->modelId;
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        HuPrcEnd();
    }
    time = 0;
    modelP = &Hu3DData[work->modelId];
    npcNo = work->npcNo - 8;
    while (1) {
        HuPrcVSleep();
        if (work->motId != Hu3DMotionIDGet(modelId)) {
            continue;
        }
        if (modelP->attr & 1) {
            continue;
        }
        time = Hu3DMotionTimeGet(modelId);
        dustOff = (npcNo >= 0 && npcNo < (s16)ARRAY_COUNT(dustFlags) && (dustFlags[npcNo] & 0x10)) ? TRUE : FALSE;
        switch (work->type) {
            case 0:
                if (!(time & 0xF) && !dustOff) {
                    dustEffParam.vel.x = 2.0 * -sind(modelP->rot.y);
                    dustEffParam.vel.y = 1.0 + 0.1 * frandmod(10);
                    dustEffParam.vel.z = 2.0 * -cosd(modelP->rot.y);
                    pos.x = modelP->pos.x + (frandmod(50) - 25);
                    pos.y = modelP->pos.y;
                    pos.z = modelP->pos.z + (frandmod(50) - 25);
                    EffectDustCreate(modelId, pos.x, pos.y, pos.z, frandmod(10) + 30, &dustEffParam);
                }
                if (work->npcNo != CHAR_NPC_NONE && npcNo >= 0 && npcNo < 9) {
                    for (i = 0; i < 2; i++) {
                        if (npcSeTimeTbl[npcNo * 2 + i] == time * 2) {
                            HuAudFXPlay(lbl_80131158[npcNo]);
                            break;
                        }
                    }
                }
                break;
            case 1:
                if (!(time & 3) && !dustOff) {
                    dustEffParam.vel.x = 4.0 * -sind(modelP->rot.y);
                    dustEffParam.vel.y = 2.0 + 0.1 * frandmod(10);
                    dustEffParam.vel.z = 4.0 * -cosd(modelP->rot.y);
                    pos.x = modelP->pos.x + (frandmod(50) - 25);
                    pos.y = modelP->pos.y;
                    pos.z = modelP->pos.z + (frandmod(50) - 25);
                    EffectDustCreate(modelId, pos.x, pos.y, pos.z, frandmod(10) + 30, &dustEffParam);
                }
                if (work->npcNo != CHAR_NPC_NONE && npcNo >= 0 && npcNo < 9) {
                    for (i = 0; i < 2; i++) {
                        if (npcSeTimeTbl[npcNo * 2 + i] == time * 2) {
                            HuAudFXPlay(lbl_8013117C[npcNo]);
                            break;
                        }
                    }
                }
                break;
            case 2:
                if (work->npcNo != CHAR_NPC_NONE && npcNo >= 0 && npcNo < 7) {
                    if (!(time & 0x1F) && !dustOff) {
                        dustEffParam.vel.x = 2.0 * -sind(modelP->rot.y);
                        dustEffParam.vel.y = 1.0 + 0.1 * frandmod(10);
                        dustEffParam.vel.z = 2.0 * -cosd(modelP->rot.y);
                        pos.x = modelP->pos.x + (frandmod(50) - 25);
                        pos.y = modelP->pos.y;
                        pos.z = modelP->pos.z + (frandmod(50) - 25);
                        EffectDustCreate(modelId, pos.x, pos.y, pos.z, frandmod(10) + 30, &dustEffParam);
                    }
                    for (i = 0; i < 2; i++) {
                        if (lbl_8013118E[npcNo * 2 + i] == time * 2) {
                            HuAudFXPlay(lbl_8013119C[npcNo]);
                            break;
                        }
                    }
                }
                break;
            case 3:
                if (work->npcNo != CHAR_NPC_NONE && npcNo >= 0 && npcNo < 7) {
                    if (!(time & 3) && !dustOff) {
                        dustEffParam.vel.x = 2.0 * -sind(modelP->rot.y);
                        dustEffParam.vel.y = 1.0 + 0.1 * frandmod(10);
                        dustEffParam.vel.z = 2.0 * -cosd(modelP->rot.y);
                        pos.x = modelP->pos.x + (frandmod(50) - 25);
                        pos.y = modelP->pos.y;
                        pos.z = modelP->pos.z + (frandmod(50) - 25);
                        EffectDustCreate(modelId, pos.x, pos.y, pos.z, frandmod(10) + 30, &dustEffParam);
                    }
                    for (i = 0; i < 2; i++) {
                        if (lbl_801311AA[npcNo * 2 + i] == time * 2) {
                            HuAudFXPlay(lbl_801311B8[npcNo]);
                            break;
                        }
                    }
                }
                break;
            case 4:
                if (work->npcNo != CHAR_NPC_NONE && npcNo >= 0 && npcNo < 7) {
                    if (!(time & 7) && !dustOff) {
                        dustEffParam.vel.x = 2.0 * -sind(modelP->rot.y);
                        dustEffParam.vel.y = 1.0 + 0.1 * frandmod(10);
                        dustEffParam.vel.z = 2.0 * -cosd(modelP->rot.y);
                        pos.x = modelP->pos.x + (frandmod(50) - 25);
                        pos.y = modelP->pos.y;
                        pos.z = modelP->pos.z + (frandmod(50) - 25);
                        EffectDustCreate(modelId, pos.x, pos.y, pos.z, frandmod(10) + 30, &dustEffParam);
                    }
                    for (i = 0; i < 2; i++) {
                        if (lbl_801311C6[npcNo * 2 + i] == time * 2) {
                            HuAudFXPlay(lbl_801311D4[npcNo]);
                            break;
                        }
                    }
                }
                break;
            case 5:
                if (time != 0) {
                    break;
                }
                if (dustOff) {
                    break;
                }
                for (i = 0; i < CHAR_EFFECT_AND_PARTICLE_MAX; i++) {
                    effectStarParam.vel.x = 10.0 * sind(45.0f * i) * modelP->scale.x;
                    effectStarParam.vel.y = 0.0f;
                    effectStarParam.vel.z = 10.0 * cosd(45.0f * i) * modelP->scale.x;
                    EffectStarCreate(
                        modelId, modelP->pos.x, modelP->pos.y + 10.0f * modelP->scale.x, modelP->pos.z, 40.0f, &effectStarParam);
                }
                for (i = 0; i < CHAR_EFFECT_AND_PARTICLE_MAX; i++) {
                    dustEffParam.vel.x = 4.0 * sind(45.0f * i + 22.5) * modelP->scale.x;
                    dustEffParam.vel.y = 0.0f;
                    dustEffParam.vel.z = 4.0 * cosd(45.0f * i + 22.5) * modelP->scale.x;
                    EffectDustCreate(
                        modelId, modelP->pos.x, modelP->pos.y + 10.0f * modelP->scale.x, modelP->pos.z, 20.0f, &dustEffParam);
                }
                if (work->npcNo != CHAR_NPC_NONE) {
                    HuAudFXPlay(0x61);
                }
                break;
        }
    }
}

void CharModelStepFxSet(s16 charNo, s32 stepFx)
{
    CHARWORK *workP = &charWork[charNo];

    workP->stepFx = stepFx;
}

static s32 PlayStepVoice(s16 charNo, s16 seId, u8 voiceFlag)
{
    CHARWORK *workP = &charWork[charNo];
    HU3DMODEL *modelP = &Hu3DData[workP->modelId];
    if (voiceFlag & 1) {
#ifdef NON_MATCHING
        return 0;
#else
        return;
#endif
    }
    if (workP->stepFx == 4) {
        seId = 0x109;
    }
    else if (workP->stepFx == 5) {
        seId = 0x10B;
    }
    else {
        seId += workP->stepFx;
    }
    if (workP->attr & 8) {
        return CharFXPlayPos(charNo, seId, &modelP->pos);
    }
    else {
        return CharFXPlay(charNo, seId);
    }
}

/* ---- Koopa Kid colours (Kyle 2026-12-11) --------------------------------------------------------------
 * The player picks Koopa Kid's colour on the select screen: Normal (Mario Party 4's own Koopa Kid, Bowser's
 * colours), Red, Green or Blue (Mario Party 6/7's three). The playable Koopa Kid's archives come in a set per
 * colour (CharGuestFileName); every other Koopa Kid (Bowser minigames, board tolls and events, Koopa Kid
 * Spaces, the Koopa Kid Crew orb) wears a random colour that is not the player's. The board hosts never
 * call this and keep their own colour.
 *
 * Every Koopa Kid model of both games uses one texture atlas layout, so a colour is a texture: the model's
 * own texture is recognised by a fingerprint (sum of all its 32-bit words) and the bytes are replaced in
 * place with the same texture in the other colour, from data/koopakidcolor.bin (made by
 * new-characters/koopa-kid-colors/mkkkcolor.py):
 *   file 0: 'KKC1', slot count, fingerprint count, 0 (unused), then per fingerprint
 *           (fingerprint, width << 16 | height, format << 24 | slot << 16)
 *   file 1 + slot * 4 + colour: that slot's texture in that colour (same size and format as the original)
 * The file is read through the E3 demo menu's folder number (never opened by the game), like CharGuestMgMotionRead.
 * The playable Koopa Kid's own textures never match a fingerprint, so he is never recoloured by this. */
#define KK_COLOR_FILE "data/koopakidcolor.bin"
#define KK_COLOR_IDX_MAX 64
extern BOOL omMp7OvlNow(void);
u32 frand(void);

static u32 kkColorIdx[KK_COLOR_IDX_MAX * 3 + 4];
static s8 kkColorIdxState; /* 0 not read yet, 1 read, -1 no file */
static s8 kkColorPick;
static s8 kkColorDeal[KOOPA_KID_COLOR_MAX];
static s8 kkColorDealNum = -1; /* -1: deal again at the next minigame Koopa Kid */
static s8 kkColorDealPos;
static s32 kkColorEntryNum = -2; /* -2 not queried yet, -1 missing, >=0 FST entry */

BOOL KoopaKidColorAvailable(void)
{
    if (kkColorEntryNum == -2) {
        kkColorEntryNum = DVDConvertPathToEntrynum(KK_COLOR_FILE);
    }
    return kkColorEntryNum != -1;
}

void KoopaKidColorPickSet(s32 color)
{
    kkColorPick = (color >= 0 && color < KOOPA_KID_COLOR_MAX) ? color : KOOPA_KID_COLOR_NORMAL;
}

s32 KoopaKidColorPickGet(void)
{
    return kkColorPick;
}

s32 KoopaKidColorPlayerGet(void)
{
    s16 charNo;

    for (charNo = 0; charNo < CHARNO_MAX; charNo++) {
        if (CharGuestGet(charNo) == CHAR_GUEST_KOOPAKID) {
            return CHAR_GUEST_COLOR(CHAR_GUEST_SAVE(charNo));
        }
    }
    return -1;
}

s32 KoopaKidColorGet(s32 player)
{
    s16 charNo;

    if (player < 0 || player >= GW_PLAYER_MAX) {
        return -1;
    }
    charNo = GWPlayer[player].character;
    if (CharGuestGet(charNo) != CHAR_GUEST_KOOPAKID) {
        return -1;
    }
    return CHAR_GUEST_COLOR(CHAR_GUEST_SAVE(charNo));
}

/* the colours a non-player Koopa Kid may wear, shuffled; returns how many */
static s32 KoopaKidColorFree(s8 *out)
{
    s32 mine = KoopaKidColorPlayerGet();
    s32 n = 0;
    s32 c;
    s32 i;
    s8 t;

    for (c = 0; c < KOOPA_KID_COLOR_MAX; c++) {
        if (c != mine) {
            out[n++] = c;
        }
    }
    for (i = n - 1; i > 0; i--) {
        c = frand() % (i + 1);
        t = out[i];
        out[i] = out[c];
        out[c] = t;
    }
    return n;
}

s32 KoopaKidColorRandom(void)
{
    s8 free[KOOPA_KID_COLOR_MAX];

    if (KoopaKidColorFree(free) == 0) {
        return KOOPA_KID_COLOR_NORMAL;
    }
    return free[0];
}

void KoopaKidColorRandomSet(s32 *out, s32 n)
{
    s8 free[KOOPA_KID_COLOR_MAX];
    s32 num = KoopaKidColorFree(free);
    s32 i;

    for (i = 0; i < n; i++) {
        out[i] = (num > 0) ? free[i % num] : KOOPA_KID_COLOR_NORMAL;
    }
}

static BOOL KoopaKidColorIdxRead(void)
{
    u32 *idx;
    u32 n;

    if (kkColorIdxState != 0) {
        return kkColorIdxState > 0;
    }
    kkColorIdxState = -1;
    if (!KoopaKidColorAvailable() || !HuDataDirAliasSet(DATADIR_E3SETUP, KK_COLOR_FILE)) {
        OSReport("koopa kid colour: %s missing or no alias slot\n", KK_COLOR_FILE);
        return FALSE;
    }
    idx = HuDataReadNumHeapShortForce(DATADIR_E3SETUP, HU_MEMNUM_OVL, HEAP_MODEL);
    HuDataDirAliasSet(DATADIR_E3SETUP, NULL);
    if (idx == NULL) {
        kkColorIdxState = 0; /* heap full now: try again later */
        return FALSE;
    }
    n = PpcLoadBe32(&idx[2]);
    if (PpcLoadBe32(&idx[0]) == 0x4B4B4331 && n <= KK_COLOR_IDX_MAX) { /* 'KKC1' */
        u32 wi;
        for (wi = 0; wi < n * 3 + 4; wi++) {
            kkColorIdx[wi] = PpcLoadBe32(&idx[wi]);
        }
        kkColorIdxState = 1;
    }
    HuMemDirectFree(idx);
    OSReport("koopa kid colour: index %s (slots %d, fingerprints %d)\n", kkColorIdxState > 0 ? "read" : "BAD", kkColorIdx[1], kkColorIdx[2]);
    return kkColorIdxState > 0;
}

/* v17z260 diagnostics (Kyle 12-12: no Koopa Kid ever changes colour): what a model that was asked to be
   recoloured really has, so its textures can be matched against the index. At most 12 lines a scene. */
static s32 kkColorLogNum;

/* v17z265: Mario Party 4's LoadHSF leaves hsf->bitmap pointing one PAST the end of the bitmap table
   (hsfload.c BitmapLoad: Model.bitmap = bitmap_file after the counting loop; the real entries are only
   reached through attribute->bitmap). hsf->bitmap[i] is texel data read as a table: garbage sizes, data
   and name pointers. That is why no Koopa Kid ever matched a fingerprint, and since v17z260 the strstr on
   those "names" crashed the first model of every minigame (DSI reading address ~0x100).
   The real table is hsf->bitmap - bitmapNum; checked against the attributes before it is trusted. */
static HSFBITMAP *KoopaKidColorBitmaps(HSFDATA *hsf)
{
    HSFBITMAP *cand[2];
    HSFBITMAP *b;
    s32 num;
    s32 c;
    s32 i;
    s32 hits;
    BOOL bad;

    if (hsf == NULL || hsf->bitmap == NULL || (num = hsf->bitmapNum) <= 0 || num > 1024) {
        return NULL;
    }
    cand[0] = hsf->bitmap - num; /* Mario Party 4's own loader */
    cand[1] = hsf->bitmap;       /* a loader that keeps the table start */
    for (c = 0; c < 2; c++) {
        hits = 0;
        bad = FALSE;
        for (i = 0; i < hsf->attributeNum && hsf->attribute != NULL; i++) {
            b = hsf->attribute[i].bitmap;
            if (b == NULL) {
                continue;
            }
            if (b < cand[c] || b >= cand[c] + num || ((uintptr_t)b - (uintptr_t)cand[c]) % sizeof(HSFBITMAP) != 0) {
                bad = TRUE;
                break;
            }
            hits++;
        }
        if (!bad && hits > 0) {
            return cand[c];
        }
    }
    return NULL;
}

static u32 KoopaKidColorTexSize(HSFBITMAP *bmp);
static s32 KoopaKidColorSlotOf(HSFBITMAP *bmp);

static void KoopaKidColorLogModel(s16 modelId, const char *why)
{
    HSFDATA *hsf;
    HSFBITMAP *bmp;
    u32 size;
    u32 sum;
    u32 *w;
    u32 k;
    s32 i;

    HSFBITMAP *tbl;

    if (kkColorLogNum >= 12 || modelId < 0 || modelId >= HU3D_MODEL_MAX || (hsf = Hu3DData[modelId].hsf) == NULL) {
        return;
    }
    kkColorLogNum++;
    tbl = KoopaKidColorBitmaps(hsf);
    OSReport("koopa kid colour: %s model %d, %d textures, table %s, index state %d\n", why, modelId, hsf->bitmapNum,
        tbl == NULL ? "NOT FOUND" : (tbl == hsf->bitmap ? "start" : "mp4"), kkColorIdxState);
    for (i = 0; tbl != NULL && i < hsf->bitmapNum && i < 6; i++) {
        bmp = &tbl[i];
        size = KoopaKidColorTexSize(bmp);
        sum = 0;
        if (bmp->data != NULL) {
            w = bmp->data;
            for (k = 0; k < size / 4; k++) {
                sum += PpcLoadBe32(&w[k]);
            }
        }
        OSReport("  tex %d %s %dx%d fmt %d sum %08x slot %d\n", i, bmp->name ? bmp->name : "?", bmp->sizeX, bmp->sizeY,
            bmp->dataFmt, sum, KoopaKidColorSlotOf(bmp));
    }
}

static u32 KoopaKidColorTexSize(HSFBITMAP *bmp)
{
    if (bmp->dataFmt == HSF_BMPFMT_CMPR) {
        return (u32)bmp->sizeX * bmp->sizeY / 2;
    }
    if (bmp->dataFmt == HSF_BMPFMT_RGB565 || bmp->dataFmt == HSF_BMPFMT_RGB5A3) {
        return (u32)bmp->sizeX * bmp->sizeY * 2;
    }
    return 0;
}

/* the slot of a Koopa Kid texture, or -1 */
static s32 KoopaKidColorSlotOf(HSFBITMAP *bmp)
{
    u32 n = kkColorIdx[2];
    u32 size;
    u32 sum;
    u32 *w;
    u32 i;
    BOOL sized = FALSE;

    if (bmp == NULL || bmp->data == NULL) {
        return -1;
    }
    for (i = 0; i < n; i++) {
        u32 *e = &kkColorIdx[4 + i * 3];
        if (e[1] == (((u32)bmp->sizeX << 16) | (u16)bmp->sizeY) && (e[2] >> 24) == bmp->dataFmt) {
            sized = TRUE;
            break;
        }
    }
    if (!sized || (size = KoopaKidColorTexSize(bmp)) == 0) {
        return -1;
    }
    sum = 0;
    w = bmp->data;
    for (i = 0; i < size / 4; i++) {
        sum += PpcLoadBe32(&w[i]);
    }
    for (i = 0; i < n; i++) {
        u32 *e = &kkColorIdx[4 + i * 3];
        if (e[0] == sum && e[1] == (((u32)bmp->sizeX << 16) | (u16)bmp->sizeY) && (e[2] >> 24) == bmp->dataFmt) {
            return (e[2] >> 16) & 0xFF;
        }
    }
    return -1;
}

#define KK_COLOR_BMP_MAX 128

static BOOL KoopaKidHasSubstr(const char *hay, const char *needle)
{
    const char *p;
    const char *a;
    const char *b;

    if (hay == NULL || needle == NULL || needle[0] == '\0') {
        return FALSE;
    }
    for (p = hay; *p != '\0'; p++) {
        a = p;
        b = needle;
        while (*a != '\0' && *b != '\0' && *a == *b) {
            a++;
            b++;
        }
        if (*b == '\0') {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL KoopaKidColorNameMatch(const char *name)
{
    if (name == NULL) {
        return FALSE;
    }
    return KoopaKidHasSubstr(name, "g007") || KoopaKidHasSubstr(name, "c010")
        || KoopaKidHasSubstr(name, "minikoopa") || KoopaKidHasSubstr(name, "koopakid")
        || KoopaKidHasSubstr(name, "koopa") || KoopaKidHasSubstr(name, "kopa")
        || KoopaKidHasSubstr(name, "mk_") || KoopaKidHasSubstr(name, "kk_");
}

static BOOL KoopaKidColorModelHint(HSFDATA *hsf, HSFBITMAP *tbl)
{
    s32 i;
    BOOL hasUnnamed = FALSE;

    if (hsf == NULL || tbl == NULL) {
        return FALSE;
    }
    if (hsf->root != NULL && KoopaKidColorNameMatch(hsf->root->name)) {
        return TRUE;
    }
    for (i = 0; i < hsf->bitmapNum; i++) {
        if (tbl[i].name == NULL || tbl[i].name[0] == '\0') {
            hasUnnamed = TRUE;
        } else if (KoopaKidColorNameMatch(tbl[i].name)) {
            return TRUE;
        }
    }
    /* Allow unnamed skinned models through so nothing is missed */
    return hasUnnamed && (hsf->cenvNum != 0 || hsf->skeletonNum != 0);
}

static s32 KoopaKidColorFindSlots(HSFDATA *hsf, HSFBITMAP *tbl, s8 *slots, s32 maxSlots)
{
    s32 i;
    s32 count = 0;
    s32 limit;
    s32 slot;

    if (hsf == NULL || tbl == NULL) {
        return 0;
    }
    limit = (hsf->bitmapNum < maxSlots) ? hsf->bitmapNum : maxSlots;
    for (i = 0; i < limit; i++) {
        slot = KoopaKidColorSlotOf(&tbl[i]);
        slots[i] = (slot >= 0 && slot < (s32)kkColorIdx[1]) ? (s8)slot : -1;
        if (slots[i] >= 0) {
            count++;
        }
    }
    return count;
}

static void KoopaKidColorApplySlots(s16 modelId, HSFDATA *hsf, HSFBITMAP *tbl, const s8 *slots, s32 limit, s32 color)
{
    HSFBITMAP *bmp;
    void *data;
    s32 i;
    s32 slot;
    BOOL done = FALSE;

    if (color < 0 || color >= KOOPA_KID_COLOR_MAX || hsf == NULL || tbl == NULL) {
        return;
    }
    OSReport("koopa kid colour: model %d -> colour %d\n", modelId, color);
    if (!HuDataDirAliasSet(DATADIR_E3SETUP, KK_COLOR_FILE)) {
        return;
    }
    for (i = 0; i < limit; i++) {
        slot = slots[i];
        if (slot < 0) {
            continue;
        }
        bmp = &tbl[i];
        data = HuDataReadNumHeapShortForce(DATADIR_E3SETUP | (1 + slot * KOOPA_KID_COLOR_MAX + color), HU_MEMNUM_OVL, HEAP_MODEL);
        if (data == NULL) {
            OSReport("koopa kid colour: no room for colour %d of slot %d\n", color, slot);
            continue;
        }
        /* the texture lives in the model's own copy of its file: same size, so it is replaced in place */
        memcpy(bmp->data, data, KoopaKidColorTexSize(bmp));
        DCFlushRange(bmp->data, KoopaKidColorTexSize(bmp));
        HuMemDirectFree(data);
        done = TRUE;
    }
    HuDataDirAliasSet(DATADIR_E3SETUP, NULL);
    if (done) {
        GXInvalidateTexAll();
    }
}

void KoopaKidColorHu3DSet(s16 modelId, s32 color)
{
    HSFDATA *hsf;
    HSFBITMAP *tbl;
    s8 slots[KK_COLOR_BMP_MAX];
    s32 limit;
    s32 matches;

    if (color < 0 || color >= KOOPA_KID_COLOR_MAX || modelId < 0 || modelId >= HU3D_MODEL_MAX
        || (hsf = Hu3DData[modelId].hsf) == NULL || !KoopaKidColorIdxRead()) {
        KoopaKidColorLogModel(modelId, "no match,");
        return;
    }
    tbl = KoopaKidColorBitmaps(hsf);
    if (tbl == NULL) {
        KoopaKidColorLogModel(modelId, "no match,");
        return;
    }
    limit = (hsf->bitmapNum < KK_COLOR_BMP_MAX) ? hsf->bitmapNum : KK_COLOR_BMP_MAX;
    matches = KoopaKidColorFindSlots(hsf, tbl, slots, limit);
    if (matches == 0) {
        KoopaKidColorLogModel(modelId, "no match,");
        return;
    }
    KoopaKidColorApplySlots(modelId, hsf, tbl, slots, limit, color);
}

void KoopaKidColorModelSet(s16 boardModel, s32 color)
{
    s16 id = BoardModelIDGet(boardModel);

    if (id >= 0) {
        KoopaKidColorHu3DSet(id, color);
    }
}

void KoopaKidColorDealReset(void)
{
    kkColorDealNum = -1;
    kkColorLogNum = 0;
}

/* Hu3DModelCreate: a Koopa Kid made during a minigame (Mario Party 4's or 7's) is a Bowser-side Koopa Kid,
 * never a host: he gets the next colour of this minigame's deal (all different while there are enough).
 * Boards and menus are left alone: their hosts keep their colour, and board events colour their own. */
void KoopaKidColorAuto(s16 modelId)
{
    HSFDATA *hsf;
    HSFBITMAP *tbl;
    s8 slots[KK_COLOR_BMP_MAX];
    s32 limit;
    s32 matches;
    s32 i;

    if (kkColorIdxState < 0) {
        return;
    }
    if (!((omcurovl >= DLL_m401dll && omcurovl <= DLL_m463dll) || omMp7OvlNow())) {
        return;
    }
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || (hsf = Hu3DData[modelId].hsf) == NULL || !KoopaKidColorIdxRead()) {
        return;
    }
    tbl = KoopaKidColorBitmaps(hsf);
    if (tbl == NULL || !KoopaKidColorModelHint(hsf, tbl)) {
        return;
    }
    limit = (hsf->bitmapNum < KK_COLOR_BMP_MAX) ? hsf->bitmapNum : KK_COLOR_BMP_MAX;
    matches = KoopaKidColorFindSlots(hsf, tbl, slots, limit);
    if (matches == 0) {
        /* diagnostics: a Koopa Kid look-alike (MP4 g007 / MP7 c010 textures) that did not match */
        for (i = 0; i < hsf->bitmapNum; i++) {
            if (tbl[i].name != NULL && (KoopaKidHasSubstr(tbl[i].name, "g007") || KoopaKidHasSubstr(tbl[i].name, "c010"))) {
                KoopaKidColorLogModel(modelId, "minigame Koopa Kid, no match,");
                break;
            }
        }
        return;
    }
    if (kkColorDealNum < 0) {
        kkColorDealNum = KoopaKidColorFree(kkColorDeal);
        kkColorDealPos = 0;
    }
    if (kkColorDealNum == 0) {
        return;
    }
    KoopaKidColorApplySlots(modelId, hsf, tbl, slots, limit, kkColorDeal[kkColorDealPos % kkColorDealNum]);
    kkColorDealPos++;
}
