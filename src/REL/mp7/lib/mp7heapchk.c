/* MP7 port (SHARED), v17z164: heap checker for hunting translated code that writes past a
 * block. A game folder turns it on by defining MP7_HEAPCHECK before mp7recomp.h; every CALL in
 * that game then walks the system and model heaps and the first broken block is reported once
 * with the source line of the call it broke under (lines of <game>_recomp.c, rt.c lines < 0).
 * Stops after a few seconds' worth of calls so the game keeps its speed. */
#define MP7_NO_REDIRECT
#include "mp7/mp7compat.h"
#include "game/memory.h"

typedef struct Mp7HeapBlk_s {
    s32 size;
    u8 magic;
    u8 flag;
    struct Mp7HeapBlk_s *prev;
    struct Mp7HeapBlk_s *next;
    u32 num;
    u32 retaddr;
} MP7HEAPBLK;

static s32 mp7HeapChkLeft = 60000;
static s32 mp7HeapChkLine;
static BOOL mp7HeapChkBroken;

static BOOL Mp7HeapWalk(HeapID heap, s32 line)
{
    u8 *base = HuMemHeapPtrGet(heap);
    u8 *end = base + HuMemHeapSizeGet(heap);
    MP7HEAPBLK *blk = (MP7HEAPBLK *)base;
    s32 n = 0;

    if (base == NULL) {
        return TRUE;
    }
    do {
        if ((u8 *)blk < base || (u8 *)blk >= end || ((uintptr_t)blk & 3) || (blk->magic != 0xA5 && blk->magic != 0xCD)
            || blk->size <= 0 || (u8 *)blk->next < base || (u8 *)blk->next >= end || ((uintptr_t)blk->next & 3)
            || blk->next->prev != blk) {
            OSReport("MP7 HEAPCHECK: heap %d broken by the call at line %d (last good check line %d)\n", heap, line,
                mp7HeapChkLine);
            OSReport("MP7 HEAPCHECK: block %08x size %08x magic %02x flag %02x prev %08x next %08x caller %08x\n",
                (u32)(uintptr_t)blk, blk->size, blk->magic, blk->flag, (u32)(uintptr_t)blk->prev, (u32)(uintptr_t)blk->next, blk->retaddr);
            if (blk->prev != NULL && (u8 *)blk->prev >= base && (u8 *)blk->prev < end) {
                OSReport("MP7 HEAPCHECK: block before %08x size %08x body %08x caller %08x\n", (u32)(uintptr_t)blk->prev,
                    blk->prev->size, (u32)(uintptr_t)blk->prev + 32, blk->prev->retaddr);
            }
            return FALSE;
        }
        blk = blk->next;
    } while (blk != (MP7HEAPBLK *)base && ++n < 8192);
    return TRUE;
}

void Mp7HeapCheck(s32 line)
{
    if (mp7HeapChkBroken || mp7HeapChkLeft <= 0) {
        return;
    }
    mp7HeapChkLeft--;
    if (!Mp7HeapWalk(HEAP_HEAP, line) || !Mp7HeapWalk(HEAP_MODEL, line)) {
        mp7HeapChkBroken = TRUE;
        return;
    }
    mp7HeapChkLine = line;
    if (mp7HeapChkLeft == 0) {
        OSReport("MP7 HEAPCHECK: no damage found, checks stopped at line %d\n", line);
    }
}
