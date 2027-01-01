/* Engine glue for the recompiled MP7 game m778 (generated from tools/mp7/mp7rt_template.c).
   Only what the shared MP7 library (src/REL/mp7/lib) does not already provide under MP7's
   own name, or provides with a different meaning than MP7's binary needs. */
#include "mp7/mp7compat.h"
#include "mp7/mp7deluxe.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/process.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "math.h"
#include "port/ppc_thunks.h"

double m778_RecompF1;

/* MP7 keeps a pointer to its model table; MP4 has the array itself. Model structs differ
   in size (MP7 0x134, MP4 0x124, same field offsets up to 0x120); the recompiler rewrites
   the index stride in code that touches Hu3DData. */
u32 m778_Hu3DDataP;

/* MP7 GwPlayer[8] (0x110 each). 8-player games index it by player 0-7 and only write the
   minigame prize (s16 at +0x32); Deluxe Cruise pays no coins, so it is never read. */
u8 m778_GwPlayer7[8 * 0x110] ATTRIBUTE_ALIGN(32);

static const MP7SNDMAP m778_fxMap[] = {

    { -1, -1 }
};

static const MP7SNDMAP m778_bgmMap[] = {

    { -1, -1 }
};

/* MP7 effect handles can be -1 when an id is not mapped; MP4 must not see those. */
void m778_FXStop(s32 handle)
{
    if (handle >= 0) {
        HuAudFXStop(handle);
    }
}

void m778_FXVolSet(s32 handle, s16 vol)
{
    if (handle >= 0) {
        HuAudFXVolSet(handle, vol);
    }
}

void m778_FXPanning(s32 handle, s16 pan)
{
    if (handle >= 0) {
        HuAudFXPanning(handle, pan);
    }
}

void m778_BGMFadeOut(s32 handle, s32 ms)
{
    if (handle >= 0) {
        Mp7HuAudBGMFadeOut(handle, ms);
    }
}

/* MP7 jingle numbers 104 (win) and 105 (draw) -> MP4's jingle streams 1 and 4. */
s32 m778_JinglePlay(s16 id)
{
    return Mp7HuAudJinglePlay(id == 105 ? 4 : 1);
}

/* MP7's frandom(seed): Park-Miller step on the seed (seed 0 = from the clock). */
u32 m778_frandom(u32 seed)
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
void m778_ShadowMultiSizeSet(u16 size, s16 bits)
{
    Hu3DShadowSizeSet(size);
}

/* MP7 flag 0x10010 guards the coin prize (practice); Mp7CoinWinAdd checks MP4's own flag. */
s32 m778_CheckFlag(u32 flag)
{
    return 0;
}

/* Deluxe Cruise: winners go to Mp7DeluxeWork (main.dol) before the game returns to the
   Deluxe Cruise menu (dcruisedll), which is the overlay that called it. */
void m778_OvlReturnEx(s16 level, s16 changeHis)
{
    Mp7DeluxeGameEnd();
    HuAudSStreamAllStop();
    HuAudSeqAllStop();
    omOvlReturnEx(level, changeHis);
}

/* MP7 MgSeq8PWinSet(c1..c8) / MgSeqWinSet(c1..c4): winners by character number. Every
   winner is recorded; the on-screen winner message shows the first four. */
static u16 m778_WinShow(s16 *c, s32 n)
{
    s16 show[4];
    s32 i, k;

    Mp7DeluxeWinRecord(c, n);
    show[0] = show[1] = show[2] = show[3] = CHARNO_NONE;
    for (i = 0, k = 0; i < n && k < 4; i++) {
        if (c[i] >= 0) {
            show[k++] = c[i];
        }
    }
    if (k == 0) {
        return MgSeqDrawSet();
    }
    return MgSeqWinnerSet(show[0], show[1], show[2], show[3]);
}

u16 m778_8PWinSet(s16 c1, s16 c2, s16 c3, s16 c4, s16 c5, s16 c6, s16 c7, s16 c8)
{
    s16 c[8];
    c[0] = c1; c[1] = c2; c[2] = c3; c[3] = c4; c[4] = c5; c[5] = c6; c[6] = c7; c[7] = c8;
    return m778_WinShow(c, 8);
}

u16 m778_WinSet(s16 c1, s16 c2, s16 c3, s16 c4)
{
    s16 c[4];
    c[0] = c1; c[1] = c2; c[2] = c3; c[3] = c4;
    return m778_WinShow(c, 4);
}

/* Translated code keeps every register in locals, so processes get bigger stacks. */
HUPROCESS *m778_PrcChildCreate(void (*func)(void), u16 prio, u32 stack, s32 extra, HUPROCESS *parent)
{
    return HuPrcChildCreate(func, prio, stack * 4, extra, parent);
}

HUPROCESS *m778_PrcCreate(void (*func)(void), u16 prio, u32 stack, s32 extra)
{
    return HuPrcCreate(func, prio, stack * 4, extra);
}

/* MP7 data numbers: directory 0x9C is this game's own archive. */
static s32 m778_DataNum(s32 num)
{
    if (((u32)num >> 16) == 0x9C) {
        return DATA_MAKE_NUM(DATADIR_M778, num & 0xFFFF);
    }
    return Mp7GameDataNum(num); /* shared MP7 archives, other games, characters */
}

void *m778_DataSelHeapReadNum(s32 num, s32 mallocNo, HeapID heap)
{
    return HuDataSelHeapReadNum(m778_DataNum(num), mallocNo, heap);
}

void *m778_DataReadNum(s32 num, s32 mallocNo)
{
    return HuDataReadNum(m778_DataNum(num), mallocNo);
}

extern void m778_RecompInit(void);
extern void m778_Prolog(void);
extern u32 m778_f1_0(u32, u32, u32, u32, u32, u32, u32, u32, f64, f64, f64, f64, f64, f64, f64, f64);

/* v17z184: ObjectSetup runs in the overlay watcher process, whose stack is 8 KB
   (objmain.c omWatchOverlayProc). Translated functions use 550-1100 bytes of stack each, and this
   game's setup can go deeper than 8 KB (static estimate on the Deck), which runs into the process
   block and the HEAP_HEAP headers under it (Air Farce crash, v17z183). The setup now runs on a
   64 KB stack of its own, same as m756. */
static u8 m778_SetupStack[0x10000] ATTRIBUTE_ALIGN(32);

#ifdef __MWERKS__
/* call func with r1 at stackTop; the old r1 and the return address are kept on the new stack */
static asm void m778_CallOnStack(register void (*func)(void), register void *stackTop)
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
static void m778_CallOnStack(void (*func)(void), void *stackTop)
{
    func();
}
#endif

static void m778_Setup(void)
{
    m778_RecompInit();
    m778_Prolog(); /* MP7 _prolog: constructors, then m778_f1_4640 */
}

void ObjectSetup(void)
{
    s32 i;
    m778_Hu3DDataP = PPC_ADDR_Hu3DData;
    for (i = 0; i < (s32)sizeof(m778_GwPlayer7); i++) {
        m778_GwPlayer7[i] = 0;
    }
    Mp7SndMapSet(m778_fxMap, m778_bgmMap);
    Mp7DeluxeGameStart();

    m778_CallOnStack(m778_Setup, m778_SetupStack + sizeof(m778_SetupStack) - 32);
}
