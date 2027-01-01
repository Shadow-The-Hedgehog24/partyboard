/* Mario Party 2 (N64) minigame compatibility shim on top of shared n64lib.
 *
 * Include this header in MP2 minigame ports (4P, 1v3, 2v2, Battle, Duel, Item).
 * Provides F3DEX2 GBI macros, MP2 GwPlayer/object/camera/pad/audio aliases,
 * shared MP2 minigame flow state machine, and result return.
 */
#ifndef MP2_GAME_H
#define MP2_GAME_H

#include "n64mg/n64lib.h"
#include "game/frand.h"
#include "stdio.h"

#undef ABS
#define ABS(x) ((x) > 0 ? (x) : -(x))

/* ---- F3DEX2 N64 display lists (MP2 uses F3DEX2) ---- */
#define _LANGUAGE_C
#ifndef F3DEX_GBI_2
#define F3DEX_GBI_2
#endif
#include "mp3/PR/gbi.h"

#define gMainGfxPos (*(Gfx **)(void *)&N64GfxPos)

/* ---- MP2 minigame kinds ---- */
#define MP2_KIND_4P     0
#define MP2_KIND_1V3    1
#define MP2_KIND_2V2    2
#define MP2_KIND_BATTLE 3
#define MP2_KIND_DUEL   4
#define MP2_KIND_ITEM   5

/* ---- MP2 types ---- */
#define omObjData N64Obj
typedef HU3DMODEL HmfModel;
#define HmfModelData Hu3DData

/* ---- MP2 GwPlayer view ---- */
typedef struct {
    s8 group;
    u8 cpu_difficulty;
    u8 stat;
    s16 chr;
    s16 pad;
    s16 bonusCoin;
    s16 coin;
    s16 itemWon; /* MP2 Item minigame reward, -1 = none */
} Mp2GwPlayer;

#define PLAYER_IS_CPU 1
extern Mp2GwPlayer Mp2GwPlayerTbl[4];
#define GwPlayer Mp2GwPlayerTbl

/* ---- MP2 engine aliases ---- */
#define omInitObjMan(n, m)  N64InitObjMan(n)
#define omAddObj            N64AddObj
#define omDelObj            N64DelObj
#define omSetStatBit        N64SetStatBit
#define omResetStatBit      N64ResetStatBit
#define omOvlReturnEx(n)    Mp2OvlReturnEx()
#define omOutView           Mp2OutView
#define omOutViewMulti      Mp2OutViewMulti
void Mp2OutView(omObjData *obj);
void Mp2OutViewMulti(omObjData *obj);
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

/* ---- transforms & wipes ---- */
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

/* ---- MP2 shared minigame flow (4P / 1v3 / 2v2 / Battle / Duel / Item) ---- */
#define MP2_FLOW_WIPE   0
#define MP2_FLOW_START  1
#define MP2_FLOW_PLAY   2
#define MP2_FLOW_FINISH 3
#define MP2_FLOW_RESULT 4
#define MP2_FLOW_END    5

#define MP2_RESULT_WIN1   0
#define MP2_RESULT_WIN2   1
#define MP2_RESULT_WIN3   2
#define MP2_RESULT_WIN4   3
#define MP2_RESULT_DRAW   4
#define MP2_RESULT_CLEAR  5
#define MP2_RESULT_MISS   6

typedef struct {
    u8 state;
    s8 kind;       /* MP2_KIND_* */
    s8 timeDir;    /* 0 = count up, 1 = count down */
    s8 timeMode;   /* 0 = hidden, 1 = record, 2 = shown from start */
    s8 result;     /* MP2_RESULT_* */
    s8 winners[4]; /* GWPlayer indices */
    s16 startWait;
    s16 time;
    s16 timeMax;
    s16 finishWait;
    s16 endWait;
    s16 startSeq;
    s16 startSeqDelay;
    s16 winJingle;
    s16 drawJingle;
} Mp2MgFlow;

void Mp2MgFlowInit(Mp2MgFlow *flow);
u8 Mp2MgFlowStateGet(void);
void Mp2MgFlowNext(void);
void Mp2MgFlowResultDelaySet(s16 frames);
u8 Mp2MgFlowMain(void);

/* ---- MP2 setup & result API (mp2compat.c) ---- */
void Mp2GameSetup(s32 kind, s32 dataDir, const s32 *mp2Nums, s32 count);
void Mp2BattleRankCoinsSet(const s16 *coins);
void Mp2ItemRewardSet(s32 player, s32 itemId);
void Mp2OvlReturnEx(void);

#endif
