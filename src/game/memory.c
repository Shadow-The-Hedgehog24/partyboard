#include "game/memory.h"
#include "dolphin/os.h"

#ifdef SKIP_HU_ALLOC
#include <stdlib.h>
#endif

#if INTPTR_MAX == INT32_MAX
#define MEM_ALLOC_SIZE(size) (((size) + 63) & ~0x1F)
#define DATA_GET_BLOCK(ptr) ((struct memory_block*)(((char*)(ptr)) - 32))
#define BLOCK_GET_DATA(block) (((char*)(block)) + 32)
#define BLOCK_ALIGNMENT 32u
#else
#define MEM_ALLOC_SIZE(size) ((((size) + 31u) & ~(size_t)31u) + 64u)
#define DATA_GET_BLOCK(ptr) ((struct memory_block*)(((char*)(ptr)) - 64))
#define BLOCK_GET_DATA(block) (((char*)(block)) + 64)
#define BLOCK_ALIGNMENT 64u
#endif

struct memory_block {
    s32 size;
    u8 magic;
    u8 flag;
    struct memory_block* prev;
    struct memory_block* next;
    uintptr_t num;
    uintptr_t retaddr;
};

static s32 huMemQuietAlloc;

void
HuMemQuietAllocSet(BOOL quiet)
{
    if (quiet) {
        huMemQuietAlloc++;
    }
    else if (huMemQuietAlloc > 0) {
        huMemQuietAlloc--;
    }
}

static void*
HuMemMemoryAlloc2(void* heap_ptr, size_t size, uintptr_t num, uintptr_t retaddr);

void*
HuMemHeapInit(void* ptr, size_t size)
{
    struct memory_block* block = ptr;
    if (!ptr || size < BLOCK_ALIGNMENT) {
        return NULL;
    }
    block->size = (s32)size;
    block->magic = 205;
    block->flag = 0;
    block->prev = block;
    block->next = block;
    block->num = -256;
    block->retaddr = 0xCDCDCDCD;
    return block;
}

void*
HuMemMemoryAllocNum(void* heap_ptr, size_t size, uintptr_t num, uintptr_t retaddr)
{
    return HuMemMemoryAlloc2(heap_ptr, size, num, retaddr);
}

void*
HuMemMemoryAlloc(void* heap_ptr, size_t size, uintptr_t retaddr)
{
    return HuMemMemoryAlloc2(heap_ptr, size, -256, retaddr);
}

static void*
HuMemMemoryAlloc2(void* heap_ptr, size_t size, uintptr_t num, uintptr_t retaddr)
{
    s32 alloc_size = (s32)MEM_ALLOC_SIZE(size);
#ifdef SKIP_HU_ALLOC
    return malloc(alloc_size);
#endif
    struct memory_block* block = heap_ptr;
    if (!heap_ptr || size < 0 || size > 0x7FFFFFC0) {
        OSReport("HuMem>memory alloc bad size %08x(%08X): Call %08x\n", size, num, retaddr);
        return NULL;
    }
    alloc_size = (s32)MEM_ALLOC_SIZE(size);
    do {
        if (!block->flag && block->size >= alloc_size) {
            if (block->size - alloc_size > BLOCK_ALIGNMENT) {
#ifdef TARGET_PC
                struct memory_block* new_block = (struct memory_block*)((char*)block + alloc_size);
#else
                struct memory_block* new_block = (struct memory_block*)(((u32)block) + alloc_size);
#endif
                new_block->size = block->size - alloc_size;
                new_block->magic = 205;
                new_block->flag = 0;
                new_block->retaddr = retaddr;
                block->next->prev = new_block;
                new_block->next = block->next;
                block->next = new_block;
                new_block->prev = block;
                block->size = alloc_size;
            }
            block->flag = 1;
            block->magic = 165;
            block->num = num;
            block->retaddr = retaddr;
            return BLOCK_GET_DATA(block);
        }
        block = block->next;
    } while (block != heap_ptr);
    if (!huMemQuietAlloc) {
        OSReport("HuMem>memory alloc error %08x(%08X): Call %08x\n", size, num, retaddr);
        HuMemHeapDump(heap_ptr, -1);
    }
    return NULL;
}

void
HuMemMemoryFreeNum(void* heap_ptr, uintptr_t num, uintptr_t retaddr)
{
    struct memory_block* block = heap_ptr;
    if (!heap_ptr) {
        return;
    }
    do {
        struct memory_block* block_next = block->next;
        if (block->flag && block->num == num) {
            HuMemMemoryFree(BLOCK_GET_DATA(block), retaddr);
        }
        block = block_next;
    } while (block != heap_ptr);
}

static void
HuMemTailMemoryAlloc2() // Required for string literal
{
    OSReport("memory allocation(tail) error.\n");
}

void
HuMemMemoryFree(void* ptr, uintptr_t retaddr)
{
#ifdef SKIP_HU_ALLOC
    free(ptr);
    return;
#endif
    struct memory_block* block;
    if (!ptr) {
        return;
    }
    block = DATA_GET_BLOCK(ptr);
    if (block->magic != 165 || block->flag != 1) {
        OSReport("HuMem>memory free error. %08x( call %08x)\n", ptr, retaddr);
        return;
    }
    if (block->prev < block && !block->prev->flag) {
        block->flag = 0;
        block->magic = 205;
        block->next->prev = block->prev;
        block->prev->next = block->next;
        block->prev->size += block->size;
        block = block->prev;
    }
    if (block->next > block && !block->next->flag) {
        block->next->next->prev = block;
        block->size += block->next->size;
        block->next = block->next->next;
    }
    block->flag = 0;
    block->magic = 205;
    block->retaddr = retaddr;
}

size_t
HuMemUsedMemorySizeGet(void* heap_ptr)
{
    struct memory_block* block = heap_ptr;
    size_t size = 0;
    if (!heap_ptr) {
        return 0;
    }
    do {
        if (block->flag == 1) {
            size += block->size;
        }
        block = block->next;
    } while (block != heap_ptr);
    return size;
}

s32
HuMemUsedMemoryBlockGet(void* heap_ptr)
{
    struct memory_block* block = heap_ptr;
    s32 num_blocks = 0;
    if (!heap_ptr) {
        return 0;
    }
    do {
        if (block->flag == 1) {
            num_blocks++;
        }
        block = block->next;
    } while (block != heap_ptr);
    return num_blocks;
}

size_t
HuMemMemoryAllocSizeGet(size_t size)
{
    return MEM_ALLOC_SIZE(size);
}

void
HuMemHeapDump(void* heap_ptr, s16 status)
{
#ifdef DEBUG_MEM_AUDIT
    struct memory_block* block = heap_ptr;
    size_t size = 0;
    size_t inactive_size = 0;
    s32 num_blocks = 0;
    s32 num_unused_blocks = 0;
    u8 dump_type;

    if (!heap_ptr) {
        return;
    }

    if (status < 0) {
        dump_type = 10;
    }
    else if (status == 0) {
        dump_type = 0;
    }
    else {
        dump_type = 1;
    }
    OSReport("======== HuMem heap dump %08x ========\n", heap_ptr);
    OSReport("MCB-----+Size----+MG+FL+Prev----+Next----+UNum----+Body----+Call----\n");
    do {
        if (dump_type == 10 || block->flag == dump_type) {
            OSReport("%08x %08x %02x %02x %08x %08x %08x %08x %08x\n", block, block->size, block->magic, block->flag, block->prev, block->next, block->num, BLOCK_GET_DATA(block), block->retaddr);
        }
        if (block->flag == 1) {
            size += block->size;
            num_blocks++;
        }
        else {
            inactive_size += block->size;
            num_unused_blocks++;
        }

        block = block->next;
    } while (block != heap_ptr);
    OSReport("MCB:%d(%d/%d) MEM:%08x(%08x/%08x)\n", num_blocks + num_unused_blocks, num_blocks, num_unused_blocks, size + inactive_size, size, inactive_size);
    OSReport("======== HuMem heap dump %08x end =====\n", heap_ptr);
#else
    (void)heap_ptr;
    (void)status;
#endif
}

/* all-in-one v17z381 (diagnostic): walk a heap's block list; on the first bad header (magic not a5/cd, outside the
 * heap, or links that do not agree) report it and the last good block before it: that block's owner (Call =
 * return address of its malloc, Body = its data) is what wrote past its end. Returns 1 when the heap is fine. */
s32
HuMemHeapCheck(void* heap_ptr, s32 heap_size, const char* name, const char* tag)
{
#ifdef DEBUG_MEM_AUDIT
    struct memory_block* block = heap_ptr;
    struct memory_block* good = NULL;
    u32 lo = (u32)heap_ptr;
    u32 hi = lo + (u32)heap_size;
    s32 n = 0;

    if (!heap_ptr || heap_size < 32) {
        return 0;
    }
    do {
        if ((u32)block < lo || (u32)block >= hi || ((u32)block & 31) || (block->magic != 0xA5 && block->magic != 0xCD) || block->size < 32 || (u32)block + (u32)block->size > hi || (u32)block->next < lo || (u32)block->next >= hi || block->next->prev != block) {
            OSReport("heapchk %s %s: BAD block %08x (size %08x MG %02x FL %02x next %08x)\n", tag, name, block, ((u32)block >= lo && (u32)block < hi) ? block->size : 0, ((u32)block >= lo && (u32)block < hi) ? block->magic : 0, ((u32)block >= lo && (u32)block < hi) ? block->flag : 0, ((u32)block >= lo && (u32)block < hi) ? (u32)block->next : 0);
            if (good) {
                OSReport("heapchk %s %s: last good %08x size %08x FL %02x num %08x body %08x call %08x\n", tag, name, good, good->size, good->flag, good->num, BLOCK_GET_DATA(good), good->retaddr);
            }
            return 0;
        }
        good = block;
        block = block->next;
    } while (block != heap_ptr && ++n < 200000);
    return 1;
#else
    (void)heap_ptr;
    (void)heap_size;
    (void)name;
    (void)tag;
    return 1;
#endif
}

/* v17z410: biggest free block (what one allocation can really get; the total free can be split up) */
s32
HuMemLargestFreeGet(void* heap_ptr)
{
    struct memory_block* block = heap_ptr;
    s32 best = 0;
    s32 n = 0;

    if (!heap_ptr) {
        return 0;
    }
    do {
        if (!block->flag && block->size > best) {
            best = block->size;
        }
        block = block->next;
    } while (block != heap_ptr && ++n < 200000);
    return best > (s32)BLOCK_ALIGNMENT ? best - (s32)BLOCK_ALIGNMENT : 0;
}

/* v17z411 memory report (Kyle 12-19: what fills the memory). One line per heap: size, used, free, biggest free
   piece; then the 6 callers that hold the most (call = address that asked, name it with addr2sym.py). */
void
HuMemReportHeap(void* heap_ptr, s32 heap_size, const char* name, const char* tag)
{
#ifdef DEBUG_MEM_AUDIT
    struct memory_block* block = heap_ptr;
    u32 call[6];
    s32 sum[6];
    s32 cnt[6];
    s32 used = 0, usedN = 0, freeS = 0, freeN = 0, best = 0;
    s32 n = 0;
    s32 i, j;

    if (heap_ptr == NULL) {
        return;
    }
    for (i = 0; i < 6; i++) {
        call[i] = 0;
        sum[i] = 0;
        cnt[i] = 0;
    }
    do {
        if (block->flag) {
            used += block->size;
            usedN++;
        }
        else {
            freeS += block->size;
            freeN++;
            if (block->size > best) {
                best = block->size;
            }
        }
        block = block->next;
    } while (block != heap_ptr && ++n < 200000);
    OSReport("memrep %s %s: %dKB, used %dKB in %d, free %dKB in %d pieces, biggest %dKB\n", tag, name, heap_size / 1024, used / 1024, usedN, freeS / 1024, freeN, best / 1024);
    if (best < 0x80000) {
        /* v17z413 memory guard: below 512 KB in one piece, the next big read on this screen may not fit */
        OSReport("memwarn %s %s: only %dKB in one piece\n", tag, name, best / 1024);
    }
    /* top callers: sum the used blocks per call address (6 biggest kept, simple replace-smallest) */
    block = heap_ptr;
    n = 0;
    do {
        if (block->flag) {
            u32 a = block->retaddr;
            s32 s = 0;

            for (i = 0; i < 6; i++) {
                if (call[i] == a && cnt[i] > 0) {
                    break;
                }
            }
            if (i == 6) {
                /* sum this caller over the whole heap, once (first time seen) */
                struct memory_block* b = block;
                s32 c = 0;
                s32 m = 0;
                BOOL seen = FALSE;

                {
                    struct memory_block* e = heap_ptr;
                    while (e != block) {
                        if (e->flag && e->retaddr == a) {
                            seen = TRUE;
                            break;
                        }
                        e = e->next;
                    }
                }
                if (!seen) {
                    do {
                        if (b->flag && b->retaddr == a) {
                            s += b->size;
                            c++;
                        }
                        b = b->next;
                    } while (b != heap_ptr && ++m < 200000);
                    j = 0;
                    for (i = 1; i < 6; i++) {
                        if (sum[i] < sum[j]) {
                            j = i;
                        }
                    }
                    if (s > sum[j]) {
                        call[j] = a;
                        sum[j] = s;
                        cnt[j] = c;
                    }
                }
            }
        }
        block = block->next;
    } while (block != heap_ptr && ++n < 4000);
    for (i = 0; i < 6; i++) {
        if (sum[i] > 0) {
            OSReport("memrep %s %s:   call %08x holds %dKB in %d\n", tag, name, call[i], sum[i] / 1024, cnt[i]);
        }
    }
#else
    (void)heap_ptr;
    (void)heap_size;
    (void)name;
    (void)tag;
#endif
}

size_t
HuMemMemorySizeGet(void* ptr)
{
    struct memory_block* block;
    if (!ptr) {
        return 0;
    }
    block = DATA_GET_BLOCK(ptr);
    if (block->flag == 1 && block->magic == 165) {
        return block->size - BLOCK_ALIGNMENT;
    }
    else {
        return 0;
    }
}
