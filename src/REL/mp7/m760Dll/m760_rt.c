/* Engine glue for the recompiled MP7 game m760 (generated from tools/mp7/mp7rt_template.c).
   Only what the shared MP7 library (src/REL/mp7/lib) does not already provide under MP7's
   own name, or provides with a different meaning than MP7's binary needs. */
#include "mp7/mp7compat.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/process.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "math.h"
#include "port/ppc_thunks.h"

double m760_RecompF1;

/* MP7 keeps a pointer to its model table; MP4 has the array itself. Model structs differ
   in size (MP7 0x134, MP4 0x124, same field offsets up to 0x120); the recompiler rewrites
   the index stride in code that touches Hu3DData. */
u32 m760_Hu3DDataP;

/* MP7 GwPlayer[4] (0x110 each). The game only writes the minigame prize (s16 at +0x32),
   paid out through Mp7CoinWinAdd when the game ends. */
u8 ATTRIBUTE_ALIGN(32) m760_GwPlayer7[4 * 0x110];

static const MP7SNDMAP m760_fxMap[] = {

    { -1, -1 }
};

static const MP7SNDMAP m760_bgmMap[] = {

    { -1, -1 }
};

/* MP7 effect handles can be -1 when an id is not mapped; MP4 must not see those. */
void m760_FXStop(s32 handle)
{
    if (handle >= 0) {
        HuAudFXStop(handle);
    }
}

void m760_FXVolSet(s32 handle, s16 vol)
{
    if (handle >= 0) {
        HuAudFXVolSet(handle, vol);
    }
}

void m760_FXPanning(s32 handle, s16 pan)
{
    if (handle >= 0) {
        HuAudFXPanning(handle, pan);
    }
}

void m760_BGMFadeOut(s32 handle, s32 ms)
{
    Mp7HuAudBGMFadeOut(handle, ms);
}

/* MP7 jingle numbers 104 (win) and 105 (draw) -> MP4's jingle streams 1 and 4. */
s32 m760_JinglePlay(s16 id)
{
    return Mp7HuAudJinglePlay(id == 105 ? 4 : 1);
}

/* MP7's frandom(seed): Park-Miller step on the seed (seed 0 = from the clock). */
u32 m760_frandom(u32 seed)
{
    u32 hi, lo;
    if (seed == 0) {
        seed = (u32)OSGetTime() ^ 0xD826BC89;
    }
    hi = seed / 127773;
    lo = seed - hi * 127773;
    return hi * 2836 - lo * 16807;
}

/* MP7's Hu3DShadowMultiSizeSet(u16 size, s16 cameraBit); MP4 has one shadow. */
void m760_ShadowMultiSizeSet(u16 size, s16 bits)
{
    Hu3DShadowSizeSet(size);
}

/* MP7 flag 0x10010 guards the coin prize (practice); Mp7CoinWinAdd checks MP4's own flag. */
s32 m760_CheckFlag(u32 flag)
{
    return 0;
}

void m760_OvlReturnEx(s16 level, s16 changeHis)
{
    s32 i;
    s32 winner = -1;
    for (i = 0; i < 4; i++) {
        if ((s16)PpcLha(PPC_ADDR_Mp7GwPlayer7 + (uint32_t)i * 0x110u + 0x32u) > 0) {
            winner = i;
        }
    }
    if (!_CheckFlag(FLAG_MG_PRACTICE)) {
        Mp7DuelResultSet(winner);
    }
    HuAudSStreamAllStop();
    HuAudSeqAllStop();
    omOvlReturnEx(level, changeHis);
}

/* Translated code keeps every register in locals, so processes get bigger stacks. */
HUPROCESS *m760_PrcChildCreate(void (*func)(void), u16 prio, u32 stack, s32 extra, HUPROCESS *parent)
{
    return HuPrcChildCreate(func, prio, stack * 4, extra, parent);
}

HUPROCESS *m760_PrcCreate(void (*func)(void), u16 prio, u32 stack, s32 extra)
{
    return HuPrcCreate(func, prio, stack * 4, extra);
}

/* MP7 data numbers: directory 0x8A is this game's own archive. */
static s32 m760_DataNum(s32 num)
{
    if (((u32)num >> 16) == 0x8A) {
        return DATA_MAKE_NUM(DATADIR_M760, num & 0xFFFF);
    }
    return Mp7GameDataNum(num); /* shared MP7 archives, other games, characters */
}

void *m760_DataSelHeapReadNum(s32 num, s32 mallocNo, HeapID heap)
{
    return HuDataSelHeapReadNum(m760_DataNum(num), mallocNo, heap);
}

void *m760_DataReadNum(s32 num, s32 mallocNo)
{
    return HuDataReadNum(m760_DataNum(num), mallocNo);
}

/* ---- duel/battle thread: MP7 main.dol functions these games call that MP4 lacks ---- */

/* MP7 sets one global ambient colour; MP4 models keep their own (Hu3DModelAmbSet). */
void m760_AmbColorSet(f32 r, f32 g, f32 b)
{
}

/* MP4 draws its one shadow in a fixed colour. */
void m760_ShadowColSet(u8 r, u8 g, u8 b)
{
}

void m760_MotionAttrSet(s16 motId, u16 attr)
{
    if (motId < 0 || motId >= HU3D_MOTION_MAX) {
        return;
    }
    Hu3DMotion[motId].attr |= attr;
}

/* MP7's paired-single VECNormalize (0x800A7FB0): a zero vector stays zero. */
void m760_VECNormalize(Vec *src, Vec *dst)
{
    f32 mag = src->x * src->x + src->y * src->y + src->z * src->z;
    if (mag > 0.0f) {
        mag = 1.0f / sqrtf(mag);
        dst->x = src->x * mag;
        dst->y = src->y * mag;
        dst->z = src->z * mag;
    } else {
        dst->x = dst->y = dst->z = 0.0f;
    }
}

/* MP7 CharFXPlayVolPan: MP4 voices have no volume/pan here; the base maps the voice. */
s32 m760_CharFXPlayVolPan(s16 charNo, s32 seId, s16 vol, s16 pan)
{
    return CharFXPlayPan(charNo, seId, pan);
}

/* MP7 HuAudFXPlayDelayVolPan(se, vol, pan, delay): played at once (no delayed start in MP4) */
s32 m760_FXPlayDelayVolPan(s32 seId, s16 vol, s16 pan, u16 delay)
{
    return Mp7HuAudFXPlayVolPan(seId, vol, pan);
}

/* MP7's "!" warning mark over a character: MP4 has no such effect. */
s32 m760_CharEffectWarnCreate(s16 charNo, f32 height)
{
    return -1;
}

/* MP7 0x800A7A8C: 4x4 matrix times (x, y, z, 1) with the divide by w (PSMTX44MultVec). */
void m760_MTX44MultVec(f32 m[4][4], Vec *src, Vec *dst)
{
    f32 w = m[3][0] * src->x + m[3][1] * src->y + m[3][2] * src->z + m[3][3];
    f32 x = m[0][0] * src->x + m[0][1] * src->y + m[0][2] * src->z + m[0][3];
    f32 y = m[1][0] * src->x + m[1][1] * src->y + m[1][2] * src->z + m[1][3];
    f32 z = m[2][0] * src->x + m[2][1] * src->y + m[2][2] * src->z + m[2][3];
    w = 1.0f / w;
    dst->x = x * w;
    dst->y = y * w;
    dst->z = z * w;
}

extern void m760_RecompInit(void);
extern u32 m760_f1_0(u32, u32, u32, u32, u32, u32, u32, u32, f64, f64, f64, f64, f64, f64, f64, f64);

void ObjectSetup(void)
{
    s32 i;
    m760_Hu3DDataP = PPC_ADDR_Hu3DData;
    for (i = 0; i < (s32)sizeof(m760_GwPlayer7); i++) {
        m760_GwPlayer7[i] = 0;
    }
    Mp7SndMapSet(m760_fxMap, m760_bgmMap);

    m760_RecompInit();
    m760_f1_0(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}
