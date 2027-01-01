#include "game/memory.h"
#include "game/armem.h"
#include "game/init.h"
#include "dolphin/os.h"

#ifdef TARGET_PC
extern void *PpcArenaAllocHeap(u32 size);
static u32 HeapSizeTbl[HEAP_MAX] = {
    0x01000000, /* HEAP_SYSTEM / HEAP_HEAP:  16 MB */
    0x00800000, /* HEAP_MUSIC  / HEAP_SOUND:  8 MB */
    0x04000000, /* HEAP_DATA   / HEAP_MODEL: 64 MB */
    0x02000000, /* HEAP_DVD:                 32 MB */
    0x01000000  /* HEAP_MISC   / HEAP_SPACE: 16 MB */
};
#else
static u32 HeapSizeTbl[HEAP_MAX] = { 0x240000, 0x140000, 0xA80000, 0x580000, 0 };
#endif
static void *HeapTbl[HEAP_MAX];

void HuMemInitAll(void)
{
    s32 i;
    void *ptr;
#ifdef TARGET_PC
    for (i = 0; i < HEAP_MAX; i++) {
        ptr = PpcArenaAllocHeap(HeapSizeTbl[i]);
        if (ptr == NULL) {
            OSReport("HuMem> Failed PpcArenaAllocHeap Size:%u\n", HeapSizeTbl[i]);
            return;
        }
        HeapTbl[i] = HuMemInit(ptr, HeapSizeTbl[i]);
    }
    OSReport("HuMem> PC unified arena heaps initialized (model=%uMB, dvd=%uMB)\n",
             HeapSizeTbl[HEAP_MODEL] >> 20, HeapSizeTbl[HEAP_DVD] >> 20);
#else
    u32 free_size;
    for (i = 0; i < 4; i++) {
        ptr = OSAlloc(HeapSizeTbl[i]);
        if (ptr == NULL) {
            OSReport("HuMem> Failed OSAlloc Size:%d\n", HeapSizeTbl[i]);
            return;
        }
        HeapTbl[i] = HuMemInit(ptr, HeapSizeTbl[i]);
    }
    free_size = OSCheckHeap(currentHeapHandle);
    ptr = OSAlloc(free_size);
    if (ptr == NULL) {
        return;
    }
    HeapTbl[4] = HuMemInit(ptr, free_size);
    HeapSizeTbl[4] = free_size;
#endif
}

void HuMemHeapCheckAll(const char *tag)
{
    (void)tag;
}

void HuMemReport(const char *tag)
{
    (void)tag;
}

void *HuMemInit(void *ptr, size_t size)
{
    return HuMemHeapInit(ptr, size);
}

void HuMemDCFlushAll(void)
{
    HuMemDCFlush(2);
    HuMemDCFlush(0);
}

void HuMemDCFlush(HeapID heap)
{
    DCFlushRangeNoSync(HeapTbl[heap], HeapSizeTbl[heap]);
}

void *HuMemDirectMalloc(HeapID heap, size_t size)
{
    u32 retaddr = 0;
    size = (size + 31) & ~(size_t)0x1F;
    return HuMemMemoryAlloc(HeapTbl[heap], size, retaddr);
}

void *HuMemDirectMallocNum(HeapID heap, size_t size, uintptr_t num)
{
    u32 retaddr = 0;
    size = (size + 31) & ~(size_t)0x1F;
    return HuMemMemoryAllocNum(HeapTbl[heap], size, num, retaddr);
}

void HuMemDirectFree(void *ptr)
{
    u32 retaddr = 0;
    HuMemMemoryFree(ptr, retaddr);
}

void HuMemDirectFreeNum(HeapID heap, uintptr_t num)
{
    u32 retaddr = 0;
    HuMemMemoryFreeNum(HeapTbl[heap], num, retaddr);
}

size_t HuMemUsedMallocSizeGet(HeapID heap)
{
    return HuMemUsedMemorySizeGet(HeapTbl[heap]);
}

size_t HuMemUsedMallocBlockGet(HeapID heap)
{
    return HuMemUsedMemoryBlockGet(HeapTbl[heap]);
}

size_t HuMemHeapSizeGet(HeapID heap)
{
    return HeapSizeTbl[heap];
}

void *HuMemHeapPtrGet(HeapID heap)
{
    return HeapTbl[heap];
}
