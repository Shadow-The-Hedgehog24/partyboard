/* Mario Party 1 (N64) minigame compatibility shim on top of shared n64lib.
 *
 * Include this header in MP1 minigame ports (1-player Mini-Game Space games,
 * Bowser Space games, and 4P/1v3/2v2 party minigames). Provides F3DEX1 GBI
 * macros, MP1 GwPlayer/object/camera/pad/audio aliases, and dual-mode result
 * return (board space via mp1MgState OR party roulette / free play via
 * GWPlayerCoinWinAdd).
 */
#ifndef MP1_GAME_H
#define MP1_GAME_H

#include "n64mg/n64lib.h"
#include "game/board/mp1mg.h"
#include "game/frand.h"
#include "stdio.h"

#undef ABS
#define ABS(x) ((x) > 0 ? (x) : -(x))

/* ---- F3DEX1 N64 display lists (MP1 uses F3DEX1, NOT F3DEX2) ---- */
#define _LANGUAGE_C
#undef F3DEX_GBI_2
#ifndef F3DEX_GBI
#define F3DEX_GBI
#endif
#include "mp3/PR/gbi.h"

#define gMainGfxPos (*(Gfx **)(void *)&N64GfxPos)

/* ---- MP1 minigame kinds ---- */
#define MP1_KIND_4P     0
#define MP1_KIND_1V3    1
#define MP1_KIND_2V2    2
#define MP1_KIND_1P     3
#define MP1_KIND_BOWSER 4

/* ---- MP1 types ---- */
#define omObjData N64Obj
typedef HU3DMODEL HmfModel;
#define HmfModelData Hu3DData

/* ---- MP1 GwPlayer view ---- */
typedef struct {
    s8 group;
    u8 cpu_difficulty;
    u8 stat;
    s16 chr;
    s16 pad;
    s16 bonusCoin;
    s16 coin;
    s16 coinDelta; /* signed delta for MP1 1P/Bowser board space games */
} Mp1GwPlayer;

#define PLAYER_IS_CPU 1
extern Mp1GwPlayer Mp1GwPlayerTbl[4];
#define GwPlayer Mp1GwPlayerTbl

/* ---- MP1 engine aliases ---- */
#define omInitObjMan(n, m)  N64InitObjMan(n)
#define omAddObj            N64AddObj
#define omDelObj            N64DelObj
#define omSetStatBit        N64SetStatBit
#define omResetStatBit      N64ResetStatBit
#define omOvlReturnEx(n)    Mp1OvlReturnEx()
#define omOutView           Mp1OutView
#define omOutViewMulti      Mp1OutViewMulti
void Mp1OutView(omObjData *obj);
void Mp1OutViewMulti(omObjData *obj);
#define osViBlack(n)        ((void)0)
#define osSyncPrintf        OSReport
#define HuMemAllocTag(sz, t) HuMemDirectMallocNum(HEAP_HEAP, (sz), HU_MEMNUM_OVL)

/* ---- math ---- */
#define sindf   N64Sind
#define cosdf   N64Cosd
#define atan2df N64Atan2d
#define rand16  N64Rand16
#define rand8   N64Rand8
#define HuSqrtf sqrtf
#define bzero(p, n) memset((p), 0, (n))

/* ---- cameras ---- */
#define Center      N64Center
#define CRot        N64CRot
#define CZoom       N64CZoom
#define CenterM     N64CenterM
#define CRotM       N64CRotM
#define CZoomM      N64CZoomM
#define Hu3DCamSetPerspective N64CamPerspectiveSet
#define ScissorSet  N64ScissorSet
#define ViewportSet N64ViewportSet
#define HmfLightColorSet(n, r, g, b) ((void)0)
#define HmfLightDirSet(n, x, y, z)   N64LightSet((x), (y), (z))
#define HmfLightMaxSet(n)            ((void)0)

/* ---- pads ---- */
#define A_BUTTON     N64_A_BUTTON
#define B_BUTTON     N64_B_BUTTON
#define Z_TRIG       N64_Z_TRIG
#define START_BUTTON N64_START_BUTTON
#define U_JPAD       N64_U_JPAD
#define D_JPAD       N64_D_JPAD
#define L_JPAD       N64_L_JPAD
#define R_JPAD       N64_R_JPAD
#define L_TRIG       N64_L_TRIG
#define R_TRIG       N64_R_TRIG
#define U_CBUTTONS   N64_U_CBUTTONS
#define D_CBUTTONS   N64_D_CBUTTONS
#define L_CBUTTONS   N64_L_CBUTTONS
#define R_CBUTTONS   N64_R_CBUTTONS

/* ---- transforms & wipes (30 Hz frames -> 60 Hz MP4 frames) ---- */
#undef WipeCreateIn
#undef WipeCreateOut
#define WipeCreateOut(type, frames) WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, (frames) * N64TickDivGet())
#define WipeCreateIn(type, frames)  WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, (frames) * N64TickDivGet())
#define omVibrate(player, dur, off, on) omVibrate((player), (dur) * 2, (off) * 2, (on) * 2)
#define omSetTra(o, a, b, c) ((o)->trans.x = (a), (o)->trans.y = (b), (o)->trans.z = (c))
#define omSetRot(o, a, b, c) ((o)->rot.x = (a), (o)->rot.y = (b), (o)->rot.z = (c))
#define omSetSca(o, a, b, c) ((o)->scale.x = (a), (o)->scale.y = (b), (o)->scale.z = (c))

/* ---- sprites (raw ImgPack) ---- */
#define HuSprite N64HuSprite
#define HuSprGet N64HuSprGet

/* ---- sound ---- */
#define HuAudFXPlay     N64FXPlay
#define HuAudFXStop     N64FXStop
#define HuAudFXPitchSet N64FXPitchSet
#define HuAudSeqPlay    N64SeqPlay
#define HuAudSeqFadeOut N64SeqFadeOut
#define CharFXPlay      N64CharFXChr

/* ---- messages ---- */
#define GMesCreate   N64GMesCreate
#define GMesStatGet  N64GMesStatGet

/* ---- MP1 setup & result API (mp1compat.c) ---- */
void Mp1GameSetup(s32 kind, s32 dataDir, const s32 *mp1Nums, s32 count);
s32 Mp1IsBoardSpaceLaunch(void);
s32 Mp1SpacePlayerGet(void);
void Mp1CoinDeltaSet(s32 player, s32 delta);
void Mp1CoinDeltaAdd(s32 player, s32 delta);
void Mp1OvlReturnEx(void);

#endif
