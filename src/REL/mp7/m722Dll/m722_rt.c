/* Engine glue for the recompiled MP7 game m722 (generated from tools/mp7/mp7rt_template.c).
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

double m722_RecompF1;

/* MP7 keeps a pointer to its model table; MP4 has the array itself. Model structs differ
   in size (MP7 0x134, MP4 0x124, same field offsets up to 0x120); the recompiler rewrites
   the index stride in code that touches Hu3DData. */
u32 m722_Hu3DDataP;

/* MP7 GwPlayer[4] (0x110 each). The game only writes the minigame prize (s16 at +0x32),
   paid out through Mp7CoinWinAdd when the game ends. */
u8 ATTRIBUTE_ALIGN(32) m722_GwPlayer7[4 * 0x110];

static const MP7SNDMAP m722_fxMap[] = {

    { -1, -1 }
};

static const MP7SNDMAP m722_bgmMap[] = {

    { -1, -1 }
};

/* MP7 effect handles can be -1 when an id is not mapped; MP4 must not see those. */
void m722_FXStop(s32 handle)
{
    if (handle >= 0) {
        HuAudFXStop(handle);
    }
}

void m722_FXVolSet(s32 handle, s16 vol)
{
    if (handle >= 0) {
        HuAudFXVolSet(handle, vol);
    }
}

void m722_FXPanning(s32 handle, s16 pan)
{
    if (handle >= 0) {
        HuAudFXPanning(handle, pan);
    }
}

void m722_BGMFadeOut(s32 handle, s32 ms)
{
    if (handle >= 0) {
        Mp7HuAudBGMFadeOut(handle, ms);
    }
}

/* MP7 jingle numbers 104 (win) and 105 (draw) -> MP4's jingle streams 1 and 4. */
s32 m722_JinglePlay(s16 id)
{
    return Mp7HuAudJinglePlay(id == 105 ? 4 : 1);
}

/* MP7's frandom(seed): Park-Miller step on the seed (seed 0 = from the clock). */
u32 m722_frandom(u32 seed)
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
void m722_ShadowMultiSizeSet(u16 size, s16 bits)
{
    Hu3DShadowSizeSet(size);
}

/* Dolphin SDK GXGetTexObj* (MP4's SDK build has no getters; same GXTexObj layout). */
void *m722_GXGetTexObjData(GXTexObj *obj)
{
    return GXGetTexObjData(obj);
}
u16 m722_GXGetTexObjWidth(GXTexObj *obj)
{
    return GXGetTexObjWidth(obj);
}
u16 m722_GXGetTexObjHeight(GXTexObj *obj)
{
    return GXGetTexObjHeight(obj);
}
/* MP7 main.dol 0x800A7FB0: paired-single normalize; vectors shorter than sqrt(1e-5) become
   zero. Like the original it also scales the float after the vector (psq_st of z,w). */
void m722_VECNormalizeSafe(f32 *src, f32 *dst)
{
    f32 len2 = src[0] * src[0] + src[1] * src[1] + src[2] * src[2];
    f32 scale = (len2 - 1e-5f >= 0.0f) ? 1.0f / sqrtf(len2) : 0.0f;
    f32 w = src[3];
    dst[0] = src[0] * scale;
    dst[1] = src[1] * scale;
    dst[2] = src[2] * scale;
    dst[3] = w * scale;
}
/* MP7 flag 0x10010 guards the coin prize (practice); Mp7CoinWinAdd checks MP4's own flag. */
s32 m722_CheckFlag(u32 flag)
{
    return 0;
}

void m722_OvlReturnEx(s16 level, s16 changeHis)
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
HUPROCESS *m722_PrcChildCreate(void (*func)(void), u16 prio, u32 stack, s32 extra, HUPROCESS *parent)
{
    return HuPrcChildCreate(func, prio, stack * 4, extra, parent);
}

HUPROCESS *m722_PrcCreate(void (*func)(void), u16 prio, u32 stack, s32 extra)
{
    return HuPrcCreate(func, prio, stack * 4, extra);
}

/* MP7 data numbers: directory 0x64 is this game's own archive. */
static s32 m722_DataNum(s32 num)
{
    if (((u32)num >> 16) == 0x64) {
        return DATA_MAKE_NUM(DATADIR_M722, num & 0xFFFF);
    }
    return Mp7GameDataNum(num); /* shared MP7 archives, other games, characters */
}

void *m722_DataSelHeapReadNum(s32 num, s32 mallocNo, HeapID heap)
{
    return HuDataSelHeapReadNum(m722_DataNum(num), mallocNo, heap);
}

void *m722_DataReadNum(s32 num, s32 mallocNo)
{
    return HuDataReadNum(m722_DataNum(num), mallocNo);
}

extern void m722_RecompInit(void);
extern void m722_Prolog(void);
extern u32 m722_f1_0(u32, u32, u32, u32, u32, u32, u32, u32, f64, f64, f64, f64, f64, f64, f64, f64);

/* v17z184: ObjectSetup runs in the overlay watcher process, whose stack is 8 KB
   (objmain.c omWatchOverlayProc). Translated functions use 550-1100 bytes of stack each, and this
   game's setup can go deeper than 8 KB (static estimate on the Deck), which runs into the process
   block and the HEAP_HEAP headers under it (Air Farce crash, v17z183). The setup now runs on a
   64 KB stack of its own, same as m756. */
static u8 ATTRIBUTE_ALIGN(32) m722_SetupStack[0x10000];

#ifdef __MWERKS__
/* call func with r1 at stackTop; the old r1 and the return address are kept on the new stack */
static asm void m722_CallOnStack(register void (*func)(void), register void *stackTop)
{
    // clang-format off
    nofralloc
    mflr r0
    stw r0, -4(r4)
    stw r1, -8(r4)
    stw r1, -16(r4)
    addi r1, r4, -16
    mtctr r3
    bctrl
    lwz r0, 12(r1)
    lwz r1, 8(r1)
    mtlr r0
    blr
    // clang-format on
}
#else
static void m722_CallOnStack(void (*func)(void), void *stackTop)
{
    func();
}
#endif

static void m722_Setup(void)
{
    m722_RecompInit();
    m722_Prolog(); /* MP7 _prolog: constructors, then m722_f1_0 */
}

void ObjectSetup(void)
{
    s32 i;
    m722_Hu3DDataP = PPC_ADDR_Hu3DData;
    for (i = 0; i < (s32)sizeof(m722_GwPlayer7); i++) {
        m722_GwPlayer7[i] = 0;
    }
    Mp7SndMapSet(m722_fxMap, m722_bgmMap);

    m722_CallOnStack(m722_Setup, m722_SetupStack + sizeof(m722_SetupStack) - 32);
}
