#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif

#include <dolphin.h>
#include "types.h"
#include "version.h"

#define MEM_SIZE (64 * 1024 * 1024)

/*
 * Unified 320 MB PPC-addressable arena for 64-bit PC port:
 *   0x80000000..0x80FFFFFF ( 16 MB): main.dol PPC global shadows + PpcOmObj32 shadows
 *   0x81000000..0x8FFFFFFF (240 MB): HuMem heaps (HEAP_SYSTEM, HEAP_SOUND, HEAP_MODEL, HEAP_DVD, HEAP_SPACE)
 *   0x90000000..0x93FFFFFF ( 64 MB): ppcrecomp64 simulated PPC stacks & REL data/bss sections
 * Mapped above 4 GB (hint 0x200000000) so (host_ptr >> 32) != 0 unambiguously distinguishes
 * 64-bit host pointers from 32-bit PPC virtual addresses (0x80000000..0x93FFFFFF) and message IDs (< 0x10000000).
 */
#define PPC_ARENA_TOTAL_SIZE 0x14000000ULL /* 320 MB */
#define PPC_ARENA_HEAP_BASE  0x01000000U   /* offset for 0x81000000 */
#define PPC_ARENA_HEAP_END   0x10000000U   /* offset for 0x90000000 */
#define PPC_ARENA_HIGH_BASE  0x10000000U   /* offset for 0x90000000 */
#define PPC_ARENA_HIGH_END   0x14000000U   /* offset for 0x94000000 */

SHARED_SYM u8 *g_ppcArenaBase = NULL;
static u32 g_ppcHeapCursor = PPC_ARENA_HEAP_BASE;
static u32 g_ppcHighCursor = PPC_ARENA_HIGH_BASE;

void PpcArenaInit(void)
{
    if (g_ppcArenaBase != NULL) {
        return;
    }
#ifdef _WIN32
    {
        uintptr_t hint;
        for (hint = 0x200000000ULL; hint <= 0x2000000000ULL && g_ppcArenaBase == NULL; hint += 0x40000000ULL) {
            g_ppcArenaBase = (u8 *)VirtualAlloc((LPVOID)hint, (SIZE_T)PPC_ARENA_TOTAL_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        }
        if (g_ppcArenaBase == NULL) {
            g_ppcArenaBase = (u8 *)VirtualAlloc(NULL, (SIZE_T)PPC_ARENA_TOTAL_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        }
    }
#else
    {
        void *p = mmap((void *)0x200000000ULL, (size_t)PPC_ARENA_TOTAL_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (p != MAP_FAILED) {
            g_ppcArenaBase = (u8 *)p;
        }
    }
#endif
    if (g_ppcArenaBase == NULL) {
        g_ppcArenaBase = (u8 *)calloc(1, (size_t)PPC_ARENA_TOTAL_SIZE);
    }
    g_ppcHeapCursor = PPC_ARENA_HEAP_BASE;
    g_ppcHighCursor = PPC_ARENA_HIGH_BASE;
}

void *PpcArenaAllocHeap(u32 size)
{
    u32 aligned;
    void *out;
    PpcArenaInit();
    if (g_ppcArenaBase == NULL) {
        return malloc(size);
    }
    aligned = (size + 63U) & ~63U;
    if (g_ppcHeapCursor + aligned > PPC_ARENA_HEAP_END) {
        return malloc(size);
    }
    out = g_ppcArenaBase + g_ppcHeapCursor;
    g_ppcHeapCursor += aligned;
    return out;
}

u32 PpcArenaAllocHigh(u32 size, u32 align)
{
    u32 cur, aligned_size;
    PpcArenaInit();
    if (align < 16U) {
        align = 16U;
    }
    cur = (g_ppcHighCursor + (align - 1U)) & ~(align - 1U);
    aligned_size = (size + 15U) & ~15U;
    if (cur + aligned_size > PPC_ARENA_HIGH_END) {
        OSReport("PpcArenaAllocHigh: out of high arena memory (req=%u)\n", size);
        return 0;
    }
    g_ppcHighCursor = cur + aligned_size;
    return 0x80000000U + cur;
}

u32 PpcHostToAddr(const void *ptr)
{
    uintptr_t p, base;
    if (ptr == NULL) {
        return 0;
    }
    PpcArenaInit();
    p = (uintptr_t)ptr;
    base = (uintptr_t)g_ppcArenaBase;
    if (base != 0 && p >= base && p < base + PPC_ARENA_TOTAL_SIZE) {
        return 0x80000000U + (u32)(p - base);
    }
    if (p >= 0x80000000ULL && p < 0x94000000ULL) {
        return (u32)p;
    }
    return 0;
}

u32 PpcHostToBe32(const void *ptr)
{
    u32 a = PpcHostToAddr(ptr);
    return ((a & 0x000000FFU) << 24) |
           ((a & 0x0000FF00U) << 8)  |
           ((a & 0x00FF0000U) >> 8)  |
           ((a & 0xFF000000U) >> 24);
}

void *PpcAddrToHost(u32 addr)
{
    if (addr == 0) {
        return NULL;
    }
    PpcArenaInit();
    if (addr >= 0x80000000U && addr < 0x94000000U && g_ppcArenaBase != NULL) {
        return (void *)(g_ppcArenaBase + (addr - 0x80000000U));
    }
    return NULL;
}

void *PpcResolvePtrOrHost(uintptr_t val)
{
    if (val == 0) {
        return NULL;
    }
    if (val >= 0x80000000ULL && val < 0x94000000ULL) {
        return PpcAddrToHost((u32)val);
    }
    return (void *)val;
}

#define PPC_INTERN_BASE 0x00A00000U /* 0x80A00000..0x80AFFFFF (1 MB permanent table) */
#define PPC_INTERN_SIZE 0x00100000U
#define PPC_RING_BASE   0x00B00000U /* 0x80B00000..0x80EFFFFF (4 MB ring buffer) */
#define PPC_RING_SIZE   0x00400000U
#define PPC_INTERN_SLOTS 4096U

typedef struct {
    const void *host;
    u32 addr;
} PpcInternEntry;

static PpcInternEntry g_ppcInternTbl[PPC_INTERN_SLOTS];
static u32 g_ppcInternCursor = 0;
static u32 g_ppcRingCursor = 0;

u32 PpcInternMesPtr(const void *str)
{
    u32 existing;
    uintptr_t h;
    u32 slot, probes;
    size_t len;

    if (str == NULL) {
        return 0;
    }
    existing = PpcHostToAddr(str);
    if (existing != 0) {
        return existing;
    }
    PpcArenaInit();
    if (g_ppcArenaBase == NULL) {
        return 0;
    }
    h = (uintptr_t)str;
    slot = (u32)(((h >> 3) ^ (h >> 17)) & (PPC_INTERN_SLOTS - 1U));
    for (probes = 0; probes < PPC_INTERN_SLOTS; probes++) {
        if (g_ppcInternTbl[slot].host == str) {
            return g_ppcInternTbl[slot].addr;
        }
        if (g_ppcInternTbl[slot].host == NULL) {
            break;
        }
        slot = (slot + 1U) & (PPC_INTERN_SLOTS - 1U);
    }
    len = strlen((const char *)str) + 1U;
    if (len > 4096U) {
        len = 4096U;
    }
    if (g_ppcInternCursor + (u32)len > PPC_INTERN_SIZE) {
        return PpcMesPtr(str);
    }
    memcpy(g_ppcArenaBase + PPC_INTERN_BASE + g_ppcInternCursor, str, len);
    g_ppcArenaBase[PPC_INTERN_BASE + g_ppcInternCursor + len - 1U] = 0;
    existing = 0x80000000U + PPC_INTERN_BASE + g_ppcInternCursor;
    g_ppcInternCursor = (g_ppcInternCursor + (u32)len + 3U) & ~3U;
    if (g_ppcInternTbl[slot].host == NULL) {
        g_ppcInternTbl[slot].host = str;
        g_ppcInternTbl[slot].addr = existing;
    }
    return existing;
}

u32 PpcMesPtr(const void *str)
{
    u32 existing;
    size_t len;
    u32 off;

    if (str == NULL) {
        return 0;
    }
    existing = PpcHostToAddr(str);
    if (existing != 0) {
        return existing;
    }
    PpcArenaInit();
    if (g_ppcArenaBase == NULL) {
        return 0;
    }
    len = strlen((const char *)str) + 1U;
    if (len > 4096U) {
        len = 4096U;
    }
    if (g_ppcRingCursor + (u32)len > PPC_RING_SIZE) {
        g_ppcRingCursor = 0;
    }
    off = g_ppcRingCursor;
    memcpy(g_ppcArenaBase + PPC_RING_BASE + off, str, len);
    g_ppcArenaBase[PPC_RING_BASE + off + len - 1U] = 0;
    g_ppcRingCursor = (off + (u32)len + 3U) & ~3U;
    return 0x80000000U + PPC_RING_BASE + off;
}

BOOL PpcPtrValidAlign(const void *ptr, u32 align)
{
    uintptr_t p = (uintptr_t)ptr;
    if (p < 0x10000ULL || p == (uintptr_t)-1) {
        return FALSE;
    }
    if ((p >> 32) == 0xFFFFFFFFULL || ((p >> 32) == 0ULL && (p < 0x80000000ULL || p >= 0x94000000ULL))) {
        return FALSE;
    }
    if (align > 1U && (p & (uintptr_t)(align - 1U)) != 0) {
        return FALSE;
    }
    return TRUE;
}

u8 LC_CACHE_BASE[4096];

u32 OSGetConsoleSimulatedMemSize(void)
{
    return 0x02000000U;
}


#define ALIGNMENT 32

#define InRange(cell, arenaStart, arenaEnd) ((uintptr_t)arenaStart <= (uintptr_t)cell) && ((uintptr_t)cell < (uintptr_t)arenaEnd)

#define HEADERSIZE 32u
#define MINOBJSIZE 64u

struct Cell {
    struct Cell *prev;
    struct Cell *next;
    long size;
};

struct HeapDesc {
    long size;
    struct Cell *free;
    struct Cell *allocated;
};

volatile int __OSCurrHeap = -1;

static struct HeapDesc *HeapArray;
static int NumHeaps;
static void *ArenaStart;
static void *ArenaEnd;

// functions
static struct Cell *DLAddFront(struct Cell *list, struct Cell *cell);
static struct Cell *DLLookup(struct Cell *list, struct Cell *cell);
static struct Cell *DLExtract(struct Cell *list, struct Cell *cell);
static struct Cell *DLInsert(struct Cell *list, struct Cell *cell);
static int DLOverlap(struct Cell *list, void *start, void *end);
static long DLSize(struct Cell *list);

static struct Cell *DLAddFront(struct Cell *list, struct Cell *cell)
{
    cell->next = list;
    cell->prev = 0;
    if (list) {
        list->prev = cell;
    }
    return cell;
}

static struct Cell *DLLookup(struct Cell *list, struct Cell *cell)
{
    for (; list; list = list->next) {
        if (list == cell) {
            return list;
        }
    }
    return NULL;
}

static struct Cell *DLExtract(struct Cell *list, struct Cell *cell)
{
    if (cell->next) {
        cell->next->prev = cell->prev;
    }
    if (cell->prev == NULL) {
        return cell->next;
    }
    cell->prev->next = cell->next;
    return list;
}

static struct Cell *DLInsert(struct Cell *list, struct Cell *cell)
{
    struct Cell *prev;
    struct Cell *next;

    for (next = list, prev = NULL; next != 0; prev = next, next = next->next) {
        if (cell <= next) {
            break;
        }
    }

    cell->next = next;
    cell->prev = prev;
    if (next) {
        next->prev = cell;
        if ((u8 *)cell + cell->size == (u8 *)next) {
            cell->size += next->size;
            next = next->next;
            cell->next = next;
            if (next) {
                next->prev = cell;
            }
        }
    }
    if (prev) {
        prev->next = cell;
        if ((u8 *)prev + prev->size == (u8 *)cell) {
            prev->size += cell->size;
            prev->next = next;
            if (next) {
                next->prev = prev;
            }
        }
        return list;
    }
    return cell;
}

static int DLOverlap(struct Cell *list, void *start, void *end)
{
    struct Cell *cell = list;

    while (cell) {
        if ((((struct Cell*)start <= cell) && (cell < (struct Cell*)end)) || ((start < (void *)((u8 *)cell + cell->size)) && ((void *)((u8 *)cell + cell->size) <= end))) {
            return 1;
        }
        cell = cell->next;
    }
    return 0;
}

static long DLSize(struct Cell *list)
{
    struct Cell *cell;
    long size;

    size = 0;
    cell = list;

    while (cell) {
        size += cell->size;
        cell = cell->next;
    }

    return size;
}

void *OSAllocFromHeap(int heap, u32 size)
{
#ifdef TARGET_PC
    return malloc(size);
#endif
    struct HeapDesc *hd;
    struct Cell *cell;
    struct Cell *newCell;
    long leftoverSize;
    long requested;

    requested = size;

    hd = &HeapArray[heap];
    size += 0x20;
    size = (size + 0x1F) & ~0x1F;

    for (cell = hd->free; cell != NULL; cell = cell->next) {
        if ((signed)size <= (signed)cell->size) {
            break;
        }
    }

    if (cell == NULL) {
        return NULL;
    }

    leftoverSize = cell->size - size;
    if (leftoverSize < 0x40U) {
        hd->free = DLExtract(hd->free, cell);
    }
    else {
        cell->size = size;
        newCell = (void *)((u8 *)cell + size);
        newCell->size = leftoverSize;
        newCell->prev = cell->prev;
        newCell->next = cell->next;
        if (newCell->next != NULL) {
            newCell->next->prev = newCell;
        }
        if (newCell->prev != NULL) {
            newCell->prev->next = newCell;
        }
        else {
            hd->free = newCell;
        }
    }

    hd->allocated = DLAddFront(hd->allocated, cell);
    return (u8 *)cell + 0x20;
}

void *OSAllocFixed(void *rstart, void *rend)
{
    int i;
    struct Cell *cell;
    struct Cell *newCell;
    struct HeapDesc *hd;
    void *start;
    void *end;
    void *cellEnd;

    start = (void *)((*(uintptr_t *)rstart) & ~((32) - 1));
    end = (void *)((*(uintptr_t *)rend + 0x1FU) & ~((32) - 1));

    for (i = 0; i < NumHeaps; i++) {
        hd = &HeapArray[i];
        if (hd->size >= 0) {
            if (DLOverlap(hd->allocated, start, end)) {
                return NULL;
            }
        }
    }

    for (i = 0; i < NumHeaps; i++) {
        hd = &HeapArray[i];
        if (hd->size >= 0) {
            for (cell = hd->free; cell; cell = cell->next) {
                cellEnd = ((u8 *)cell + cell->size);
                if (cellEnd > start) {
                    if (end <= (void*)cell) {
                        break;
                    }
                    if ((char *)start - 0x20 <= (char *)cell && (void*)cell < end && (start <= cellEnd) && ((char*)cellEnd < ((char *)end + 0x40))) {
                        if ((void*)cell < start) {
                            start = cell;
                        }
                        if (end < cellEnd) {
                            end = cellEnd;
                        }
                        hd->free = DLExtract(hd->free, cell);
                        hd->size -= cell->size;
                    }
                    else if ((char *)start - 0x20 <= (char *)cell && (void*)cell < end) {
                        if ((void*)cell < start) {
                            start = cell;
                        }
                        newCell = (struct Cell *)end;

                        newCell->size = (uintptr_t)((char *)cellEnd - (char *)end);
                        newCell->next = cell->next;
                        if (newCell->next) {
                            newCell->next->prev = newCell;
                        }
                        newCell->prev = cell->prev;
                        if (newCell->prev) {
                            newCell->prev->next = newCell;
                        }
                        else {
                            hd->free = newCell;
                        }
                        hd->size -= ((char *)end - (char *)cell);
                        break;
                    }
                    else {
                        if ((start <= cellEnd) && ((char*)cellEnd < ((char *)end + 0x40U))) {
                            if (end < cellEnd) {
                                end = cellEnd;
                            }
                            hd->size -= ((char *)cellEnd - (char *)start);
                            cell->size = ((char *)start - (char *)cell);
                        }
                        else {
                            newCell = (struct Cell *)end;
                            newCell->size = ((char *)cellEnd - (char *)end);
                            newCell->next = cell->next;
                            if (newCell->next) {
                                newCell->next->prev = newCell;
                            }
                            newCell->prev = cell;
                            cell->next = newCell;
                            cell->size = ((char *)start - (char *)cell);
                            hd->size -= ((char *)end - (char *)start);
                            break;
                        }
                    }
                }
            }
        }
    }
    *(uintptr_t *)rstart = (uintptr_t)start;
    *(uintptr_t *)rend = (uintptr_t)end;
    return (void *)*(uintptr_t *)rstart;
}

void OSFreeToHeap(int heap, void *ptr)
{
    free(ptr);
}

int OSSetCurrentHeap(int heap)
{
    int prev;

    prev = __OSCurrHeap;
    __OSCurrHeap = heap;
    return prev;
}

void *OSInitAlloc(void *arenaStart, void *arenaEnd, int maxHeaps)
{
    unsigned long arraySize;
    int i;
    struct HeapDesc *hd;

    arraySize = maxHeaps * sizeof(struct HeapDesc);
    HeapArray = arenaStart;
    NumHeaps = maxHeaps;

    for (i = 0; i < NumHeaps; i++) {
        hd = &HeapArray[i];
        hd->size = -1;
        hd->free = hd->allocated = 0;
    }
    __OSCurrHeap = -1;
    arenaStart = (void *)((uintptr_t)((char *)HeapArray + arraySize));
    arenaStart = (void *)(((uintptr_t)arenaStart + 0x1F) & ~0x1F);
    ArenaStart = arenaStart;
    ArenaEnd = (void *)((uintptr_t)arenaEnd & ~0x1F);
    return arenaStart;
}

s32 OSCreateHeap(void *start, void *end)
{
    s32 heap;
    struct HeapDesc *hd;
    struct Cell *cell;

    start = (void *)(((uintptr_t)start + 0x1FU) & ~((32) - 1));
    end = (void *)(((uintptr_t)end) & ~((32) - 1));

    for (heap = 0; heap < NumHeaps; heap++) {
        hd = &HeapArray[heap];
        if (hd->size < 0) {
            hd->size = (uintptr_t)end - (uintptr_t)start;
            cell = start;
            cell->prev = 0;
            cell->next = 0;
            cell->size = hd->size;
            hd->free = cell;
            hd->allocated = 0;
            return heap;
        }
    }
    return -1;
}

void OSDestroyHeap(int heap)
{
    struct HeapDesc *hd;
    long size;

    hd = &HeapArray[heap];
    hd->size = -1;
}

void OSAddToHeap(int heap, void *start, void *end)
{
    struct HeapDesc *hd;
    struct Cell *cell;
    int i;

    hd = &HeapArray[heap];

    start = (void *)(((uintptr_t)start + 0x1F) & ~((32) - 1));
    end = (void *)(((uintptr_t)end) & ~((32) - 1));

    cell = (struct Cell *)start;
    cell->size = ((char *)end - (char *)start);
    hd->size += cell->size;
    hd->free = DLInsert(hd->free, cell);
}

// custom macro for OSCheckHeap
#define ASSERTREPORT(line, cond)                                                                                                                     \
    if (!(cond)) {                                                                                                                                   \
        OSReport("OSCheckHeap: Failed " #cond " in %d", line);                                                                                       \
        return -1;                                                                                                                                   \
    }

s32 OSCheckHeap(int heap)
{
    struct HeapDesc *hd;
    struct Cell *cell;
    long total = 0;
    long free = 0;

    hd = &HeapArray[heap];

    for (cell = hd->allocated; cell; cell = cell->next) {
        total += cell->size;
    }

    for (cell = hd->free; cell; cell = cell->next) {
        total += cell->size;
        free = (cell->size + free);
        free -= HEADERSIZE;
    }
    return free;
}

u32 OSReferentSize(void *ptr)
{
    struct Cell *cell;

    cell = (void *)((uintptr_t)ptr - HEADERSIZE);
    return (long)((uintptr_t)cell->size - HEADERSIZE);
}

void OSDumpHeap(int heap)
{
    struct HeapDesc *hd;
    struct Cell *cell;

    OSReport("\nOSDumpHeap(%d):\n", heap);
    hd = &HeapArray[heap];
    if (hd->size < 0) {
        OSReport("--------Inactive\n");
        return;
    }
    OSReport("addr	size		end	prev	next\n");
    OSReport("--------Allocated\n");

    for (cell = hd->allocated; cell; cell = cell->next) {
        OSReport("%x	%d	%x	%x	%x\n", cell, cell->size, (char *)cell + cell->size, cell->prev, cell->next);
    }
    OSReport("--------Free\n");
    for (cell = hd->free; cell; cell = cell->next) {
        OSReport("%x	%d	%x	%x	%x\n", cell, cell->size, (char *)cell + cell->size, cell->prev, cell->next);
    }
}

void OSVisitAllocated(void (*visitor)(void *, u32))
{
    unsigned long heap;
    struct Cell *cell;

    for (heap = 0; heap < NumHeaps; heap++) {
        if (HeapArray[heap].size >= 0) {
            for (cell = HeapArray[heap].allocated; cell; cell = cell->next) {
                visitor((char *)cell + HEADERSIZE, cell->size);
            }
        }
    }
}


void OSInitStopwatch(struct OSStopwatch *sw, char *name)
{
    sw->name = name;
    sw->total = 0;
    sw->hits = 0;
    sw->min = 0x00000000FFFFFFFF;
    sw->max = 0;
}

void OSStartStopwatch(struct OSStopwatch *sw)
{
    sw->running = 1;
    sw->last = OSGetTime();
}

void OSStopStopwatch(struct OSStopwatch *sw)
{
    long long interval;

    if (sw->running != 0) {
        interval = OSGetTime() - sw->last;
        sw->total += interval;
        sw->running = 0;
        sw->hits++;
        if (sw->max < interval) {
            sw->max = interval;
        }
        if (interval < sw->min) {
            sw->min = interval;
        }
    }
}

OSTime OSCheckStopwatch(OSStopwatch *sw)
{
    long long currTotal;

    currTotal = sw->total;
    if (sw->running != 0) {
        currTotal += OSGetTime() - sw->last;
    }
    return currTotal;
}

void OSResetStopwatch(struct OSStopwatch *sw)
{
    OSInitStopwatch(sw, sw->name);
}

void OSDumpStopwatch(struct OSStopwatch *sw)
{
    OSReport("Stopwatch [%s]	:\n", sw->name);
    OSReport("\tTotal= %lld us\n", OSTicksToMicroseconds(sw->total));
    OSReport("\tHits = %d \n", sw->hits);
    OSReport("\tMin  = %lld us\n", OSTicksToMicroseconds(sw->min));
    OSReport("\tMax  = %lld us\n", OSTicksToMicroseconds(sw->max));
    OSReport("\tMean = %lld us\n", OSTicksToMicroseconds(sw->total / sw->hits));
}
