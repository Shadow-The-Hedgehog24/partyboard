#ifndef _GAME_CHRMAN_H
#define _GAME_CHRMAN_H

#include "dolphin.h"
#include "game/armem.h"
#include "game/hu3d.h"
#include "game/humath.h"
#include "game/process.h"

#define CHARNO_NONE -1
#define CHARNO_MAX  8

#define CHAR_MODEL0 (1 << 0)
#define CHAR_MODEL1 (1 << 1)
#define CHAR_MODEL2 (1 << 2)
#define CHAR_MODEL3 (1 << 3)
#define CHAR_MODEL_MAX 4

#define CHAR_MOT_MAX 32

#define CHAR_NPC_MAX 7
#define CHAR_NPC_NONE -1

#define CHAR_EFFECT_AND_PARTICLE_MAX 8

/* Guest characters (v17z107), see chrman.c */
#define CHAR_GUEST_NONE -1
#define CHAR_GUEST_TOAD 0
#define CHAR_GUEST_TOADETTE 1
#define CHAR_GUEST_BOO 2
#define CHAR_GUEST_BIRDO 3
#define CHAR_GUEST_DRYBONES 4
#define CHAR_GUEST_KOOPAKID 5
#define CHAR_GUEST_BOWSER 6
#define CHAR_GUEST_MAX 7
#define CHAR_GUEST_LANCELOT 7 /* Lancelot build: hidden skin of Bowser (hold Z), not a guest slot of its own */
#define CHAR_GUEST_PANGORO 9 /* Pangoro (Kyle 2026-12-13): hidden behind Dry Bones (hold Z when picking Dry Bones); his own body,
   moves, pictures, name and voice, wearing Dry Bones's guest place like Lancelot wears Bowser's */
#define CHAR_GUEST_KOOPA 10 /* v17z421 (Kyle 2026-12-20): Dry Bones in a Koopa Troopa body (skin 1 or 2, CharSkinGet): his own
                             * name and voice; this number only names his voice for HuAudGuestSelVoicePlay */
#define CHAR_GUEST_SHADOW 8 /* Shadow (Kyle 2026-12-13): skin of Lancelot (hold Z + L or Z + Y on Bowser): his body,
                              * moves and voice, his own name and pictures (data/shadowart.bin, data/shadowsel.bin) */

BOOL CharGuestAvailable(s16 guest);
s16 CharGuestGet(s16 charNo);
BOOL CharGuestIsLancelot(s16 charNo); /* Lancelot build */
BOOL CharGuestIsShadow(s16 charNo); /* Shadow: Lancelot's place worn by Shadow (CharGuestIsLancelot is TRUE too) */
BOOL CharGuestIsPangoro(s16 charNo); /* Pangoro: Dry Bones's guest place worn by Pangoro */
char *CharGuestNameGet(s16 charNo); /* guest's own name for text boxes, NULL = not a guest */
s16 CharGuestOfModel(s16 modelId); /* v17z233 */
s32 CharGuestHeadDataNum(s16 charNo);
void CharGuestReset(void);
void CharGuestCfgAssign(void);

/* Koopa Kid colours (Kyle 2026-12-11), see chrman.c. The player picks a colour for Koopa Kid on the select
 * screen; every other Koopa Kid (not the board hosts) wears a random colour that is not that one.
 * Data: data/koopakidcolor.bin and data/koopakid{r,g,b}{mdl0,mdl1,art}.bin; without them nothing changes. */
#define KOOPA_KID_COLOR_MAX 4
#define KOOPA_KID_COLOR_NORMAL 0 /* Mario Party 4's own Koopa Kid: Bowser's colours, green shell, red hair */
#define KOOPA_KID_COLOR_RED 1
#define KOOPA_KID_COLOR_GREEN 2
#define KOOPA_KID_COLOR_BLUE 3
BOOL KoopaKidColorAvailable(void);               /* the colour data is on the disc */
void KoopaKidColorPickSet(s32 color);            /* select screen: the colour the Koopa Kid player picked */
s32 KoopaKidColorPickGet(void);
s32 KoopaKidColorGet(s32 player);                /* GWPlayer index: that player's colour, -1 if not Koopa Kid */
s32 KoopaKidColorPlayerGet(void);                /* colour of whoever plays Koopa Kid this game, -1 nobody */
s32 KoopaKidColorRandom(void);                   /* a colour that is not the Koopa Kid player's */
void KoopaKidColorRandomSet(s32 *out, s32 n);    /* n of them, different from each other while there are enough */
void KoopaKidColorHu3DSet(s16 modelId, s32 color);   /* recolour a Koopa Kid Hu3D model (no-op on other models) */
void KoopaKidColorModelSet(s16 boardModel, s32 color); /* same for a BoardModelCreate'd model */
void KoopaKidColorAuto(s16 modelId);             /* hsfman.c Hu3DModelCreate: minigame Koopa Kids */
void KoopaKidColorDealReset(void);               /* hsfman.c Hu3DAllKill */

/* N64 skins (Kyle 2026-12-20), see chrman.c: a hero in his or her Mario Party 3 body on the MP4 skeleton.
 * Data: data/<hero>n64mdl0.bin and data/<hero>n64mdl1.bin; without them the hero has no skin choice. */
BOOL CharSkinN64Available(s16 charNo);   /* this hero's N64 body is on the disc */
void CharSkinPickSet(s16 charNo, s32 skin); /* select screen: 0 = MP4 body, 1 = N64 body */
s32 CharSkinPickGet(s16 charNo);
BOOL CharN64BodyIs(s16 charNo);         /* v17z425: this character number wears an N64 body */
BOOL CharN64HostsOn(void);              /* v17z425: half or more of the four players do */
s32 CharN64HostNum(s32 dataNum);        /* v17z425: a host's / Bowser's board model, N64 while CharN64HostsOn */
s32 CharSkinGet(s16 charNo);             /* the skin this character number wears in this game */

void CharInit(void);
AMEM_PTR CharMotionAMemPGet(s16 charNo);
void CharMotionInit(s16 charNo);
void CharMotionClose(s16 charNo);
void CharDataClose(s16 charNo);
void CharClose(void);
HU3DMODELID CharModelCreate(s16 charNo, s16 model);
void CharDataShortForceSet(BOOL on);
HU3DMOTID CharMotionCreate(s16 charNo, s32 data_num);
void CharMotionNoSet(s16 charNo, HU3DMOTID motId, s32 motNo);
void CharMotionKill(s16 charNo, u32 motId);
void CharMotionDataClose(s16 charNo);
void CharModelDataClose(s16 charNo);
void CharModelKill(s16 charNo);
void CharMotionSet(s16 charNo, HU3DMOTID motId);
char **CharModelEyeBmpGet(s16 charNo, s16 model);
char *CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo);
void CharMotionTimeSet(s16 charNo, float time);
float CharMotionTimeGet(s16 charNo);
float CharMotionMaxTimeGet(s16 charNo);
s32 CharMotionEndCheck(s16 charNo);
s16 CharMotionShiftIDGet(s16 charNo);
void CharMotionShiftSet(s16 charNo, HU3DMOTID motId, float start, float end, u32 attr);
float CharMotionShiftTimeGet(s16 charNo);
void CharMotionSpeedSet(s16 charNo, float speed);
void CharEffectLayerSet(s16 layerNo);
void CharModelHookDustCreate(s16 charNo, char *objName);
void CharEffectSmokeCreate(s16 cameraBit, HuVecF *pos);
void CharEffectCoinGlowCreate(s16 cameraBit, HuVecF *pos);
void CharModelHitCreate(s16 charNo);
void CharEffectHitCreate(s16 cameraBit, HuVecF *pos, HuVecF *rot);
void CharModelShoeHitCreate(s16 charNo);
void CharEffectShoeHitCreate(s16 cameraBit, HuVecF *pos, HuVecF *rot);
void CharModelLayerSetAll2(s16 layerNo);
void CharMotionVoiceOnSet(s16 charNo, s16 motion, BOOL voiceOn);
void CharModelVoicePanAutoSet(s16 charNo, BOOL voicePanAuto);
void CharModelFxFlagSet(s16 charNo, BOOL fxFlag);
Process *CharNpcDustSet(HU3DMODELID modelId, HU3DMOTID motId, s16 type, s16 npcNo);
s32 CharNpcDustVoiceOffSet(HU3DMODELID modelId, HU3DMOTID motId, s16 type);
void CharModelStepFxSet(s16 charNo, s32 stepFx);

#endif
