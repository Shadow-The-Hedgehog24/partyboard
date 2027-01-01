/* MP3 port: MP3 engine names for minigame code taken from the mariopartyrd/marioparty3 decompilation
 * (or m2c output of its assembly). Include this in place of MP3's headers: MP3's own names then reach
 * the MP3 library (include/mp3/mp3lib.h), so a game's code stays as in MP3. What cannot be a plain name
 * (HmfModel fields MP4 has no copy of, MP3 data numbers) is changed in the game file and marked "MP4:". */
#ifndef MP3_GAME_H
#define MP3_GAME_H

#include "mp3/mp3lib.h"
#include "game/hsfman.h"
#include "game/wipe.h"
#include "string.h"
#include "stdio.h"

#undef ABS
#define ABS(x) ((x) > 0 ? (x) : -(x))

/* ---- N64 display lists (src/REL/mp3/lib/mp3gfx.c draws them with GX) ---- */
#define _LANGUAGE_C
#define F3DEX_GBI_2
#include "mp3/PR/gbi.h"
extern Gfx *Mp3GfxPos;
#define gMainGfxPos Mp3GfxPos
#define func_8001AC8C_main(a, fn, flags) Mp3GfxHookCreate((void *)(fn), (flags))

/* ---- types ---- */
#define omObjData Mp3Obj
typedef HU3DMODEL HmfModel;
#define HmfModelData Hu3DData

/* ---- objects (MP3 omMain at 30 Hz) ---- */
#define omInitObjMan(n, m) Mp3InitObjMan(n)
#define omAddObj Mp3AddObj
#define omDelObj Mp3DelObj
#define omSetStatBit Mp3SetStatBit
#define omOvlReturnEx(n) Mp3OvlReturnEx()
#define omOutView Mp3OutView           /* the camera object: the library keeps the cameras */
#define omOutViewMulti Mp3OutViewMulti
void Mp3OutView(omObjData *obj);
void Mp3OutViewMulti(omObjData *obj);
#define osViBlack(n) ((void)0)
extern u8 D_800CD280_main; /* MP3 engine flag the game sets (unused by the library) */
#define osSyncPrintf OSReport

/* ---- memory: MP3 tag 31000 = freed with the overlay ---- */
#define HuMemAllocTag(size, tag) HuMemDirectMallocNum(HEAP_HEAP, (size), HU_MEMNUM_OVL)

/* ---- maths ---- */
#define sindf Mp3Sind
#define cosdf Mp3Cosd
#define atan2df Mp3Atan2d
#define rand16 Mp3Rand16
#include "game/frand.h"
#define rand8 frandu8

/* ---- cameras (omOutView / omOutViewMulti) ---- */
#define Center Mp3Center
#define CRot Mp3CRot
#define CZoom Mp3CZoom
#define CenterM Mp3CenterM
#define CRotM Mp3CRotM
#define CZoomM Mp3CZoomM
#define Hu3DCamSetPerspective Mp3CamPerspectiveSet
#define ScissorSet Mp3ScissorSet
#define ViewportSet Mp3ViewportSet

/* ---- lights, engine setup MP4 does itself ---- */
#define HmfLightColorSet(n, r, g, b) ((void)0) /* MP3 minigame lights are white (Mp3LightSet) */
#define HmfLightDirSet(n, x, y, z) Mp3LightSet((x), (y), (z))
#define Hu3DAnimInit(n) ((void)0)
#define func_800142A0_main(n) ((void)0)
#define func_8004A208_main() ((void)0)
#define func_8000B5F0_main(n) ((void)0)
#define func_8000B710_main(n) ((void)0)
#define func_80045010_main(str, n) ((void)0) /* preloads message font glyphs */

/* ---- models ---- */
#define func_8000B108_main(num, attr) Mp3ModelLoad(num) /* MP3 data number -> the game's MP4 archive */
#define Hu3DModelLink Mp3ModelLink
#define func_8001C258_main(mdl, mask, val) Mp3ModelAttrSet((mdl), (mask), (val)) /* mask 4: 4 hides, 0 shows */
#define func_8001C8A8_main Mp3ModelCamSet
#define func_80017790_main(mdl, a, chr, num) (0) /* MP3 face texture swap: MP4 moves carry their faces */

/* ---- MP3 minigame player library (overlay 0x82) ---- */
extern omObjData *D_800EC598_minigame[4];
extern s16 D_800EC280_minigame;
extern s16 D_800EC1B8_minigame;
extern s16 D_800EBE28_minigame;
#define func_800E18D8_minigame() ((void)0)
#define func_800E19F0_minigame(n) ((void)0)
#define func_800E1BA8_minigame(obj, dir, b, player, attr1, attr2) Mp3PlayerCreate((obj), (player), Mp3ModelDataNum(0x000000))
#define func_80017BB8_main(chr, mot) (mot) /* MP3 character motion file -> MP3 motion number */
#define func_80017AD8_main(num) (0)                 /* MP3 face texture set */
#define func_80017954_main(mdl, a, chr, tex) ((void)0) /* MP3 face texture swap */
#define func_8001C8E4_main(mdl, mode) ((void)0)     /* MP3 render mode bits 0x1C00 (hmf unk00) */ /* MP3 character motion file -> MP3 motion number */
#define func_800E5A00_minigame(obj, state, mot, a, loopStart) Mp3PlayerMotionRegister((obj), (state), (mot), (loopStart))
#define func_800E5690_minigame Mp3PlayerMotionSet
#define func_800E4E30_minigame Mp3PlayerUpdate
#define func_80045F1C_main(num, a, player) Mp3PlayerVoice((player), 0x290) /* cheer that goes with the win move */
extern s32 D_800A178C_main[][6]; /* only passed on to the calls above */

/* ---- GwPlayer: MP3's view of the players (chr = MP4 character) ---- */
typedef struct {
    s8 group;
    u8 cpu_difficulty;
    u8 stat;
    s16 chr;
    s16 pad;      /* MP4: pad number (MP3 GwPlayer.pad) */
    s16 bonusCoin;
    s16 coin;
} Mp3GwPlayer;
#define PLAYER_IS_CPU 1
extern Mp3GwPlayer GwPlayer[4];

/* ---- pads ---- */
#define D_800CDA7C_main Mp3PadBtn
#define D_800D5558_main Mp3PadBtnDown
#define D_800CBB6E_main Mp3PadStkX
#define D_800D20A1_main Mp3PadStkY
#define A_BUTTON MP3_A_BUTTON
#define B_BUTTON MP3_B_BUTTON
#define Z_TRIG MP3_Z_TRIG
#define START_BUTTON MP3_START_BUTTON
#define R_TRIG 0x0010
#define L_TRIG 0x0020
#define U_JPAD 0x0800
#define D_JPAD 0x0400
#define L_JPAD 0x0200
#define R_JPAD 0x0100
#define U_CBUTTONS 0x0008
#define D_CBUTTONS 0x0004
#define L_CBUTTONS 0x0002
#define R_CBUTTONS 0x0001

/* ---- overlay ---- */
#define D_800D530C_main (Mp3ExitRequested() ? 1 : 0)
/* MP4: MP3 counts wipes in 30 Hz frames */
#undef WipeCreateIn
#undef WipeCreateOut
#define WipeCreateOut(type, frames) WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, (frames) * 2)
#define WipeCreateIn(type, frames) WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, (frames) * 2)

/* ---- messages ---- */
#define GMesCreate Mp3GMesCreate
#define GMesStatGet Mp3GMesStatGet
#define func_8003F578_main Mp3GMesTimerSet
#define func_8003F5C0_main Mp3GMesTimerKill
#define print8(x, y, s) ((void)0) /* debug text */
extern char D_800D5218_main[256];

/* ---- sound ---- */
#define HuAudFXPlay Mp3FXPlay
#define HuAudFXStop Mp3FXStop
#define HuAudFXPitchSet Mp3FXPitchSet
#define HuAudSeqPlay Mp3SeqPlay
#define HuAudSeqFadeOut Mp3SeqFadeOut
#define CharFXPlay Mp3CharFXChr
#define func_8004AC5C_main Mp3FXPlayerPlay
#define func_8004AC98_main Mp3FXPlayerPlay
#define func_8004AAD0_main Mp3FXVolSet
#define func_8004AEF0_main Mp3FXFadeOut
#define func_8004AB0C_main Mp3FXAllFadeOut
#define func_8004ACE0_main(se, player) Mp3CharFX((player), (se)) /* CharFXPlay for a player: se + chr + 1 */
#define func_80049F98_main() 0 /* MP3 pause menu open: the MP3 objects do not run while MP4 is paused */
/* MP4: MP3 rumble times are 30 Hz frames */
#define omVibrate(player, dur, off, on) omVibrate((player), (dur) * 2, (off) * 2, (on) * 2)
#define omSetTra(o, a, b, c) ((o)->trans.x = (a), (o)->trans.y = (b), (o)->trans.z = (c))
#define omSetRot(o, a, b, c) ((o)->rot.x = (a), (o)->rot.y = (b), (o)->rot.z = (c))
#define omSetSca(o, a, b, c) ((o)->scale.x = (a), (o)->scale.y = (b), (o)->scale.z = (c))

/* ---- library calls behind the names above ---- */
#define MP3_KIND_4P 0
#define MP3_KIND_DUEL 4
void Mp3GameSetup(s32 kind, s32 dataDir, const s32 *mp3Nums, s32 n); /* call first in ObjectSetup */
s32 Mp3ModelDataNum(s32 mp3Num);   /* MP3 data number -> MP4 data number (the game's file list) */
s16 Mp3ModelLoad(s32 mp3Num);
s16 Mp3ModelLink(s16 mdlId);
void Mp3ModelAttrSet(s16 mdlId, s32 mask, s32 val);
s16 Mp3CharFXChr(s32 mp3Fx, s32 mp4Chr); /* MP3 CharFXPlay(se, chr): se + MP3 character + 1 */
void Mp3OvlReturnEx(void);          /* prizes (GwPlayer bonusCoin), duel result, back to the board */

/* ---- MP3 hmfman calls on a character model the game drives itself (lib/mp3hmf.c) ---- */
#define func_8001C5B4_main Mp3HmfMotionSet
#define func_8000B460_main Mp3ObjMotionLoad
#define func_80016784_main Mp3MotCacheCreate
#define func_80016FB4_main Mp3MotCachePose
#define func_80017320_main(cache) ((void)0)
#define func_8001FDE8_main(mdl) ((void)0) /* drops the model's own motion: the next set replaces it */
#define func_8001C624_main Mp3HmfMotionShift
#define func_8001C6A8_main Mp3HmfMotionTimeSet
#define func_8001C814_main Mp3HmfMotionFlagSet
#define func_8001C514_main(mdl) ((void)0)       /* frees the model's file copy */
#define func_8001ACDC_main(mot) ((void)0)       /* frees a motion's holder model: MP4 keeps motions by id */
#define func_8001C2FC_main(mdl, mask, val) ((void)0) /* MP3 per-object render flags (0x400: no fog) */
#define HmfLightMaxSet(n) ((void)0)
#define HuSqrtf sqrtf
#define bzero(p, n) memset((p), 0, (n))

/* ---- MP3 sprites read by the game's own display lists (lib/mp3espr.c) ---- */
typedef struct {
    /* 0x00 */ void *unk00; /* pixels */
    /* 0x04 */ u16 unk04;   /* width */
    /* 0x06 */ u16 unk06;   /* height */
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 unk0A;
} Mp3SprPic;
typedef struct {
    /* 0x00 */ Mp3SprPic *unk00;
    /* 0x04 */ void **unk04;
    /* 0x08 */ void *unk08;
    /* 0x0C */ void *unk0C; /* palette */
    /* 0x10 */ u16 unk10;
    /* 0x12 */ u16 unk12;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ u16 unk18;
    /* 0x1A */ u16 unk1A;
} Mp3SprAnm;
typedef struct {
    /* 0x00 */ u8 unk_00[0x84];
    /* 0x84 */ Mp3SprAnm *unk_84;
    /* 0x88 */ s8 unk_88;
    /* 0x8C */ f32 unk_8C;
    /* 0x90 */ s16 unk_90;
} Mp3HuSprite;
typedef struct {
    /* 0x00 */ char unk00[4];
    /* 0x04 */ s16 unk04;
    /* 0x06 */ char unk06[0x1E];
} D_800CD1DC_main_Struct; /* MP3 esprite slot */
extern D_800CD1DC_main_Struct *D_800CD1DC_main;
void Mp3EsprReset(void);
s16 Mp3EsprRead(s32 mp3Num);
s16 Mp3EsprCreate(s16 anmId, s32 prio, s32 attr);
Mp3HuSprite *Mp3HuSprGet(s16 grp, s32 member);
#define HuSprite Mp3HuSprite
#define HuSprite_Unk84_Struct Mp3SprAnm
#define HuSprite_Unk84_Unk00_Struct Mp3SprPic
#define HuSprGet Mp3HuSprGet
#define func_8000B838_main Mp3EsprRead
#define InitEspriteSlot Mp3EsprCreate
#define func_8000BB94_main(slot) ((void)0) /* hides the sprite: these are only drawn by the game's lists */

/* ---- shared minigame flow (MP3 minigame overlay B8A20.c, lib/mp3mgflow.c) ---- */
typedef struct {
    /* 0x00 */ u8 unk00;  /* state: 0 wipe, 1 START, 2 play, 3 FINISH, 4 result, 5 end */
    /* 0x01 */ s8 unk01;  /* kind: 0 4P, 1 1v3, 2 2v2, 3 battle, 4 duel, 5/7 item, 6 GameGuy */
    /* 0x02 */ s8 unk02;  /* timer counts 0 up, 1 down */
    /* 0x03 */ s8 unk03;  /* 1 record time, 2 timer shown from the start */
    /* 0x04 */ s8 unk04;  /* new record */
    /* 0x05 */ s8 unk05;  /* score boxes */
    /* 0x06 */ s8 unk06;  /* result message */
    /* 0x07 */ char unk07[0x11];
    /* 0x18 */ s8 unk18;  /* winners */
    /* 0x19 */ s8 unk19;
    /* 0x1A */ s8 unk1A;
    /* 0x1B */ s8 unk1B;
    /* 0x1C */ s16 unk1C; /* wait before START */
    /* 0x1E */ s16 unk1E; /* time */
    /* 0x20 */ s16 unk20; /* time limit */
    /* 0x22 */ s16 unk22; /* FINISH wait */
    /* 0x24 */ s16 unk24; /* result wait */
} Mp3MgFlow;
void Mp3MgFlowInit(Mp3MgFlow *flow);
u8 Mp3MgFlowStateGet(void);
void Mp3MgFlowNext(void);
void Mp3MgFlowResultDelaySet(s16 frames);
void Mp3MgFlowStartSeqSet(s16 seq, s16 time);
u8 Mp3MgFlowMain(void);
#define D_80111B50_vine_with_me_Struct Mp3MgFlow /* decomp name of the flow struct */
#define func_800E5EA0_minigame Mp3MgFlowInit
#define func_800E6E8C_minigame Mp3MgFlowStateGet
#define func_800E6F1C_minigame Mp3MgFlowNext
#define func_800E6F34_minigame Mp3MgFlowResultDelaySet
#define func_800E6F40_minigame Mp3MgFlowMain

#endif
