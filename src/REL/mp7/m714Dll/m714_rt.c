/* Engine glue for the recompiled MP7 game m714 (generated from tools/mp7/mp7rt_template.c).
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
#include "port/ppc_thunks.h"

double m714_RecompF1;

/* MP7 keeps a pointer to its model table; MP4 has the array itself. Model structs differ
   in size (MP7 0x134, MP4 0x124, same field offsets up to 0x120); the recompiler rewrites
   the index stride in code that touches Hu3DData. */
u32 m714_Hu3DDataP;

/* MP7 GwPlayer[4] (0x110 each). The game only writes the minigame prize (s16 at +0x32),
   paid out through Mp7CoinWinAdd when the game ends. */
u8 m714_GwPlayer7[4 * 0x110] ATTRIBUTE_ALIGN(32);

static const MP7SNDMAP m714_fxMap[] = {

    { -1, -1 }
};

static const MP7SNDMAP m714_bgmMap[] = {

    { -1, -1 }
};

/* MP7 effect handles can be -1 when an id is not mapped; MP4 must not see those. */
void m714_FXStop(s32 handle)
{
    if (handle >= 0) {
        HuAudFXStop(handle);
    }
}

void m714_FXVolSet(s32 handle, s16 vol)
{
    if (handle >= 0) {
        HuAudFXVolSet(handle, vol);
    }
}

void m714_FXPanning(s32 handle, s16 pan)
{
    if (handle >= 0) {
        HuAudFXPanning(handle, pan);
    }
}

void m714_BGMFadeOut(s32 handle, s32 ms)
{
    if (handle >= 0) {
        Mp7HuAudBGMFadeOut(handle, ms); /* stream or sequence, whichever was started */
    }
}

/* MP7 jingle numbers 104 (win) and 105 (draw) -> MP4's jingle streams 1 and 4. */
s32 m714_JinglePlay(s16 id)
{
    return Mp7HuAudJinglePlay(id == 105 ? 4 : 1);
}

/* MP7's frandom(seed): Park-Miller step on the seed (seed 0 = from the clock). */
u32 m714_frandom(u32 seed)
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
void m714_ShadowMultiSizeSet(u16 size, s16 bits)
{
    Hu3DShadowSizeSet(size);
}

/* MP7 flag 0x10010 guards the coin prize (practice); Mp7CoinWinAdd checks MP4's own flag. */
s32 m714_CheckFlag(u32 flag)
{
    return 0;
}

void m714_OvlReturnEx(s16 level, s16 changeHis)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        s16 coins = (s16)PpcLha(PPC_ADDR_Mp7GwPlayer7 + (uint32_t)i * 0x110u + 0x32u);
        if (coins) {
            Mp7CoinWinAdd(i, coins);
        }
    }
    HuAudSStreamAllStop();
    HuAudSeqAllStop();
    omOvlReturnEx(level, changeHis);
}

/* Translated code keeps every register in locals, so processes get bigger stacks. */
HUPROCESS *m714_PrcChildCreate(void (*func)(void), u16 prio, u32 stack, s32 extra, HUPROCESS *parent)
{
    return HuPrcChildCreate(func, prio, stack * 4, extra, parent);
}

HUPROCESS *m714_PrcCreate(void (*func)(void), u16 prio, u32 stack, s32 extra)
{
    return HuPrcCreate(func, prio, stack * 4, extra);
}

/* MP7 data numbers: directory 0x5D is this game's own archive. */
static s32 m714_DataNum(s32 num)
{
    if (((u32)num >> 16) == 0x5D) {
        return DATA_MAKE_NUM(DATADIR_M714, num & 0xFFFF);
    }
    return Mp7GameDataNum(num); /* shared MP7 archives, other games, characters */
}

void *m714_DataSelHeapReadNum(s32 num, s32 mallocNo, HeapID heap)
{
    return HuDataSelHeapReadNum(m714_DataNum(num), mallocNo, heap);
}

void *m714_DataReadNum(s32 num, s32 mallocNo)
{
    return HuDataReadNum(m714_DataNum(num), mallocNo);
}

extern void m714_RecompInit(void);
extern u32 m714_f1_0(u32, u32, u32, u32, u32, u32, u32, u32, f64, f64, f64, f64, f64, f64, f64, f64);

void ObjectSetup(void)
{
    s32 i;
    m714_Hu3DDataP = PPC_ADDR_Hu3DData;
    for (i = 0; i < (s32)sizeof(m714_GwPlayer7); i++) {
        m714_GwPlayer7[i] = 0;
    }
    Mp7SndMapSet(m714_fxMap, m714_bgmMap);

    m714_RecompInit();
    m714_f1_0(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}
