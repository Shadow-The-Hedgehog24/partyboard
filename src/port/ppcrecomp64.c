#include "types.h"
#include "dolphin.h"
#include "port/ppcrecomp64.h"
#include "game/process.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Fallback scratch page when a recompiled instruction touches an out-of-arena address */
SHARED_SYM uint8_t g_ppcFallbackPage[65536];

/* Shared PPC EABI cross-call registers */
SHARED_SYM double   g_ppcRecompF1  = 0.0;
SHARED_SYM uint32_t g_ppcRecompR12 = 0;
SHARED_SYM uint32_t g_ppcRecompR4  = 0;
SHARED_SYM uint32_t g_ppcHasR4     = 0;
SHARED_SYM uint32_t g_ppcCallSp    = 0;

/* Optional era-specific global sync callbacks (MP5 / MP6 / MP7) */
static PpcEraSyncFn s_eraToPpc   = NULL;
static PpcEraSyncFn s_eraFromPpc = NULL;

void PpcRegisterEraSync(PpcEraSyncFn toPpc, PpcEraSyncFn fromPpc)
{
    s_eraToPpc   = toPpc;
    s_eraFromPpc = fromPpc;
}

/* --------------------------------------------------------------------------
 * Coroutine-safe simulated PPC stack allocator (keyed by HuPrcCurrentGet())
 * Each active HUPROCESS coroutine gets a dedicated 64 KB stack region in
 * g_ppcArenaBase (0x90000000+), plus slot 0 for non-process setup calls.
 * -------------------------------------------------------------------------- */
#define PPC_STACK_SLOTS     128
#define PPC_STACK_SLOT_SIZE 0x10000u /* 64 KB per coroutine */

typedef struct {
    void    *proc;
    uint32_t base;
    uint32_t top;
    uint32_t sp;
} PpcStackSlot;

static uint32_t     s_stackPoolBase = 0;
static PpcStackSlot s_stackSlots[PPC_STACK_SLOTS];

/* --------------------------------------------------------------------------
 * Function handle table (0x7E000001..0x7E00FFFF)
 * -------------------------------------------------------------------------- */
#define PPC_FN_MAX 32768
static RecompFn s_fnTable[PPC_FN_MAX];
static uint8_t  s_fnIsFloat[PPC_FN_MAX];
static uint32_t s_fnCount = 1;

static int s_runtimeInited = 0;

void PpcRecompRuntimeInit(void)
{
    int i;
    if (s_runtimeInited) {
        return;
    }
    PpcArenaInit();
    s_stackPoolBase = PpcArenaAllocHigh(PPC_STACK_SLOTS * PPC_STACK_SLOT_SIZE, 32);
    for (i = 0; i < PPC_STACK_SLOTS; i++) {
        s_stackSlots[i].proc = NULL;
        s_stackSlots[i].base = s_stackPoolBase + (uint32_t)i * PPC_STACK_SLOT_SIZE;
        s_stackSlots[i].top  = s_stackSlots[i].base + PPC_STACK_SLOT_SIZE - 32u;
        s_stackSlots[i].sp   = s_stackSlots[i].top;
    }
    s_runtimeInited = 1;
}

void PpcStackResetOverlay(void)
{
    int i;
    PpcRecompRuntimeInit();
    for (i = 0; i < PPC_STACK_SLOTS; i++) {
        s_stackSlots[i].proc = NULL;
        s_stackSlots[i].sp   = s_stackSlots[i].top;
    }
    s_eraToPpc   = NULL;
    s_eraFromPpc = NULL;
}

static PpcStackSlot *PpcGetStackSlot(void)
{
    void *cur;
    int i, freeIdx = -1;

    if (!s_runtimeInited) {
        PpcRecompRuntimeInit();
    }
    cur = (void *)HuPrcCurrentGet();
    if (cur == NULL) {
        return &s_stackSlots[0];
    }
    for (i = 1; i < PPC_STACK_SLOTS; i++) {
        if (s_stackSlots[i].proc == cur) {
            return &s_stackSlots[i];
        }
        if (freeIdx < 0 && (s_stackSlots[i].proc == NULL || s_stackSlots[i].sp == s_stackSlots[i].top)) {
            freeIdx = i;
        }
    }
    if (freeIdx < 0) {
        freeIdx = 1 + (int)(((uintptr_t)cur >> 6) % (PPC_STACK_SLOTS - 1));
    }
    s_stackSlots[freeIdx].proc = cur;
    s_stackSlots[freeIdx].sp   = s_stackSlots[freeIdx].top;
    return &s_stackSlots[freeIdx];
}

uint32_t PpcStackAlloc(uint32_t *outSavedSp, uint32_t frameBytes)
{
    PpcStackSlot *slot = PpcGetStackSlot();
    uint32_t aligned = (frameBytes + 31u) & ~15u;
    uint32_t oldSp = slot->sp;
    uint32_t newSp;

    if (oldSp < slot->base + aligned + 64u) {
        /* Guard against stack underflow if a coroutine exited without unwinding via RET */
        oldSp = slot->top;
    }
    newSp = (oldSp - aligned) & ~15u;
    slot->sp = newSp;
    *outSavedSp = oldSp;
    /* Write PPC EABI back-chain word at sp + 0 */
    PpcStw(newSp, oldSp);
    return newSp;
}

void PpcStackFree(uint32_t savedSp)
{
    PpcStackSlot *slot;
    int i;

    if (!s_runtimeInited || savedSp == 0) {
        return;
    }
    slot = PpcGetStackSlot();
    if (savedSp >= slot->base && savedSp <= slot->top) {
        slot->sp = savedSp;
        return;
    }
    for (i = 0; i < PPC_STACK_SLOTS; i++) {
        if (savedSp >= s_stackSlots[i].base && savedSp <= s_stackSlots[i].top) {
            s_stackSlots[i].sp = savedSp;
            return;
        }
    }
}

uint32_t PpcSectionInit(uint32_t *addrSlot, const void *initData, uint32_t size)
{
    uint32_t allocSize = (size > 0) ? size : 32u;
    uint8_t *dst;

    if (!s_runtimeInited) {
        PpcRecompRuntimeInit();
    }
    if (*addrSlot == 0) {
        *addrSlot = PpcArenaAllocHigh(allocSize, 32);
    }
    dst = (uint8_t *)PpcAddrToHost(*addrSlot);
    if (dst != NULL && size > 0) {
        if (initData != NULL) {
            memcpy(dst, initData, size);
        } else {
            memset(dst, 0, size);
        }
    }
    return *addrSlot;
}

uint32_t PpcFnRegister(RecompFn fn, int isFloatRet)
{
    uint32_t i;

    if (fn == NULL) {
        return 0;
    }
    for (i = 1; i < s_fnCount; i++) {
        if (s_fnTable[i] == fn) {
            return 0x7E000000u | i;
        }
    }
    if (s_fnCount >= PPC_FN_MAX) {
        OSReport("ppcrecomp64: PpcFnRegister table full (%u)!\n", s_fnCount);
        return 0;
    }
    i = s_fnCount++;
    s_fnTable[i]   = fn;
    s_fnIsFloat[i] = (uint8_t)(isFloatRet ? 1 : 0);
    return 0x7E000000u | i;
}

uint32_t PpcCallIndirect(uint32_t handle, RARGS)
{
    uint32_t idx;
    if (handle == 0) {
        return 0;
    }
    if ((handle & 0xFF000000u) == 0x7E000000u) {
        idx = handle & 0x00FFFFFFu;
        if (idx > 0 && idx < s_fnCount && s_fnTable[idx] != NULL) {
            if (s_fnIsFloat[idx]) {
                RecompFnF fnf = (RecompFnF)(void *)s_fnTable[idx];
                g_ppcRecompF1 = fnf(a3, a4, a5, a6, a7, a8, a9, a10, b1, b2, b3, b4, b5, b6, b7, b8);
                return 0;
            }
            return s_fnTable[idx](a3, a4, a5, a6, a7, a8, a9, a10, b1, b2, b3, b4, b5, b6, b7, b8);
        }
    }
    OSReport("ppcrecomp64: invalid indirect call target 0x%08X\n", handle);
    return 0;
}

double PpcCallIndirectF(uint32_t handle, RARGS)
{
    (void)PpcCallIndirect(handle, a3, a4, a5, a6, a7, a8, a9, a10, b1, b2, b3, b4, b5, b6, b7, b8);
    return g_ppcRecompF1;
}

void PpcRunToPpcSync(void)
{
    PpcSyncDolToPpc();
    if (s_eraToPpc != NULL) {
        s_eraToPpc();
    }
}

void PpcRunFromPpcSync(void)
{
    PpcSyncDolFromPpc();
    if (s_eraFromPpc != NULL) {
        s_eraFromPpc();
    }
}
