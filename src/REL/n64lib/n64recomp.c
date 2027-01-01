/* Static MIPS R4300i-to-C recompiler runtime implementation for N64 overlays.
 *
 * Pure C89, 7-bit ASCII, MWCC 1.3.2 compatible (-O2,p / -O4,p).
 * Dynamic N64 RAM buffers (ovl RAM, stack, 1.5MB heap, scratch) are allocated from
 * HEAP_MODEL with HU_MEMNUM_OVL so they never exhaust the 2.3MB program HEAP_HEAP
 * and are freed automatically when the minigame overlay exits.
 */
#include "n64mg/n64recomp.h"

/* ---- Heap allocator block header (16 bytes, lives inside heap_host) ---- */
#define N64_HEAP_HDR_SIZE   16U
#define N64_HEAP_FLAG_USED  1U
#define N64_HEAP_END        0xFFFFFFFFU

typedef struct n64_heap_blk {
    u32 size;       /* total block size including header (16-byte aligned) */
    u32 flags;      /* 0 = free, 1 = used */
    u32 tag;        /* user tag (for HuMemFreeTag) */
    u32 next_free;  /* byte offset of next free block, or N64_HEAP_END */
} N64HeapBlk;

static N64RecompCtx *n64ActiveMem;
static N64CpuCtx *n64ActiveCpu;
static s32 n64DescDataDir = -1;
static const s32 *n64DescDataNums;
static s32 n64DescDataCount;

void N64RecompDataApply(void)
{
    if (n64DescDataDir >= 0) {
        N64DataSetup(n64DescDataDir, n64DescDataNums, n64DescDataCount);
    }
}

/* ---- Active context accessors ---- */
N64RecompCtx *N64RecompCtxGet(void)
{
    return n64ActiveMem;
}

N64CpuCtx *N64CpuCtxGet(void)
{
    return n64ActiveCpu;
}

/* ---- Heap helpers ---- */
static N64HeapBlk *n64_heap_blk(N64RecompCtx *mem, u32 ofs)
{
    return (N64HeapBlk *)(void *)(mem->heap_host + ofs);
}

static void n64_heap_rebuild_free_list(N64RecompCtx *mem)
{
    u32 ofs;
    u32 prev_free;
    u32 used;

    ofs = 0U;
    prev_free = N64_HEAP_END;
    used = 0U;
    mem->heap_free_head = N64_HEAP_END;

    while (ofs < N64_HEAP_SIZE) {
        N64HeapBlk *blk = n64_heap_blk(mem, ofs);
        if (blk->size < N64_HEAP_HDR_SIZE || (ofs + blk->size) > N64_HEAP_SIZE) {
            OSReport("n64recomp: heap corrupt at ofs=%u size=0x%X\n",
                (unsigned)ofs, (unsigned)blk->size);
            break;
        }
        if (blk->flags == 0U) {
            /* Coalesce with immediately following free blocks */
            while ((ofs + blk->size) < N64_HEAP_SIZE) {
                N64HeapBlk *nxt = n64_heap_blk(mem, ofs + blk->size);
                if (nxt->flags != 0U || nxt->size < N64_HEAP_HDR_SIZE) {
                    break;
                }
                blk->size += nxt->size;
            }
            blk->next_free = N64_HEAP_END;
            if (prev_free == N64_HEAP_END) {
                mem->heap_free_head = ofs;
            } else {
                n64_heap_blk(mem, prev_free)->next_free = ofs;
            }
            prev_free = ofs;
        } else {
            used += blk->size;
        }
        ofs += blk->size;
    }
    mem->heap_used_bytes = used;
}

static void n64_heap_init(N64RecompCtx *mem)
{
    N64HeapBlk *root;

    memset(mem->heap_host, 0, N64_HEAP_SIZE);
    root = n64_heap_blk(mem, 0U);
    root->size = N64_HEAP_SIZE;
    root->flags = 0U;
    root->tag = 0U;
    root->next_free = N64_HEAP_END;
    mem->heap_free_head = 0U;
    mem->heap_used_bytes = 0U;
}

u32 N64HeapAlloc(N64RecompCtx *mem, u32 size, u32 tag)
{
    u32 need;
    u32 cur;
    u32 prev;

    if (mem == NULL || mem->heap_host == NULL) {
        return 0U;
    }
    if (size == 0U) {
        size = 16U;
    }
    need = ((size + 15U) & ~15U) + N64_HEAP_HDR_SIZE;
    prev = N64_HEAP_END;
    cur = mem->heap_free_head;

    while (cur != N64_HEAP_END) {
        N64HeapBlk *blk = n64_heap_blk(mem, cur);
        if (blk->size >= need) {
            u32 rem = blk->size - need;
            if (rem >= (N64_HEAP_HDR_SIZE + 16U)) {
                u32 split_ofs = cur + need;
                N64HeapBlk *split = n64_heap_blk(mem, split_ofs);
                split->size = rem;
                split->flags = 0U;
                split->tag = 0U;
                split->next_free = blk->next_free;
                blk->size = need;
                if (prev == N64_HEAP_END) {
                    mem->heap_free_head = split_ofs;
                } else {
                    n64_heap_blk(mem, prev)->next_free = split_ofs;
                }
            } else {
                if (prev == N64_HEAP_END) {
                    mem->heap_free_head = blk->next_free;
                } else {
                    n64_heap_blk(mem, prev)->next_free = blk->next_free;
                }
            }
            blk->flags = N64_HEAP_FLAG_USED;
            blk->tag = tag;
            blk->next_free = N64_HEAP_END;
            mem->heap_used_bytes += blk->size;
            memset(mem->heap_host + cur + N64_HEAP_HDR_SIZE, 0, blk->size - N64_HEAP_HDR_SIZE);
            return N64_HEAP_VADDR + cur + N64_HEAP_HDR_SIZE;
        }
        prev = cur;
        cur = blk->next_free;
    }

    OSReport("n64recomp: heap OOM (req=%u used=%u/%u)\n",
        (unsigned int)size, (unsigned int)mem->heap_used_bytes, (unsigned int)N64_HEAP_SIZE);
    return 0U;
}

void N64HeapFree(N64RecompCtx *mem, u32 vaddr)
{
    u32 ofs;
    N64HeapBlk *blk;

    if (mem == NULL || mem->heap_host == NULL) {
        return;
    }
    if (vaddr < (N64_HEAP_VADDR + N64_HEAP_HDR_SIZE) || vaddr >= (N64_HEAP_VADDR + N64_HEAP_SIZE)) {
        return;
    }
    ofs = (vaddr - N64_HEAP_VADDR) - N64_HEAP_HDR_SIZE;
    if ((ofs & 15U) != 0U) {
        return;
    }
    blk = n64_heap_blk(mem, ofs);
    if (blk->flags != N64_HEAP_FLAG_USED) {
        return;
    }
    blk->flags = 0U;
    blk->tag = 0U;
    n64_heap_rebuild_free_list(mem);
}

void N64HeapFreeTag(N64RecompCtx *mem, u32 tag)
{
    u32 ofs;
    s32 freed;

    if (mem == NULL || mem->heap_host == NULL) {
        return;
    }
    ofs = 0U;
    freed = 0;
    while (ofs < N64_HEAP_SIZE) {
        N64HeapBlk *blk = n64_heap_blk(mem, ofs);
        if (blk->size < N64_HEAP_HDR_SIZE || (ofs + blk->size) > N64_HEAP_SIZE) {
            OSReport("n64recomp: heap corrupt at ofs=%u size=0x%X\n",
                (unsigned)ofs, (unsigned)blk->size);
            break;
        }
        if (blk->flags == N64_HEAP_FLAG_USED && blk->tag == tag) {
            blk->flags = 0U;
            blk->tag = 0U;
            freed = 1;
        }
        ofs += blk->size;
    }
    if (freed) {
        n64_heap_rebuild_free_list(mem);
    }
}

u32 N64HeapUsedGet(const N64RecompCtx *mem)
{
    if (mem == NULL) {
        return 0U;
    }
    return mem->heap_used_bytes;
}

/* ---- Context initialization & segment registration ---- */
s32 N64RecompInit(N64RecompCtx *mem, N64CpuCtx *cpu, const N64OvlDesc *desc, N64SysCallFn sys_call)
{
    u32 ovl_ram_size;
    u32 copy_size;

    if (mem == NULL || cpu == NULL || desc == NULL) {
        return -1;
    }

    memset(mem, 0, sizeof(N64RecompCtx));
    memset(cpu, 0, sizeof(N64CpuCtx));

    mem->ovl_text_start = desc->text_start;
    mem->ovl_text_end = desc->text_end;
    mem->ovl_vaddr = desc->data_start;
    if (desc->bss_end > desc->data_start) {
        ovl_ram_size = desc->bss_end - desc->data_start;
    } else if (desc->data_end > desc->data_start) {
        ovl_ram_size = desc->data_end - desc->data_start;
    } else {
        ovl_ram_size = 0U;
    }
    /* Round up to 32-byte multiple for safe alignment */
    if (ovl_ram_size > 0U) {
        ovl_ram_size = (ovl_ram_size + 31U) & ~31U;
        mem->ovl_host = (u8 *)HuMemDirectMallocNum(HEAP_MODEL, (s32)ovl_ram_size, HU_MEMNUM_OVL);
        if (mem->ovl_host == NULL) {
            OSReport("n64recomp: failed to alloc ovl RAM (%u bytes)\n", (unsigned int)ovl_ram_size);
            return -1;
        }
        memset(mem->ovl_host, 0, ovl_ram_size);
        copy_size = desc->data_img_size;
        if (copy_size > ovl_ram_size) {
            copy_size = ovl_ram_size;
        }
        if (desc->data_img != NULL && copy_size > 0U) {
            memcpy(mem->ovl_host, desc->data_img, copy_size);
        }
        mem->ovl_size = ovl_ram_size;
    }

    mem->stack_host = (u8 *)HuMemDirectMallocNum(HEAP_MODEL, (s32)N64_STACK_SIZE, HU_MEMNUM_OVL);
    mem->heap_host = (u8 *)HuMemDirectMallocNum(HEAP_MODEL, (s32)N64_HEAP_SIZE, HU_MEMNUM_OVL);
    mem->scratch = (u8 *)HuMemDirectMallocNum(HEAP_MODEL, (s32)N64_SCRATCH_SIZE, HU_MEMNUM_OVL);
    if (mem->stack_host == NULL || mem->heap_host == NULL || mem->scratch == NULL) {
        OSReport("n64recomp: failed to alloc stack/heap/scratch\n");
        return -1;
    }
    memset(mem->stack_host, 0, N64_STACK_SIZE);
    memset(mem->scratch, 0, N64_SCRATCH_SIZE);
    n64_heap_init(mem);

    mem->ovl_dispatch = desc->dispatch;
    mem->sys_call = sys_call;
    mem->game = desc->game;
    mem->ovl_id = desc->ovl_id;
    mem->entry_addr = desc->entry_addr;

    cpu->r[29] = N64_STACK_INIT_SP;
    cpu->mem = mem;

    n64ActiveMem = mem;
    n64ActiveCpu = cpu;
    n64DescDataDir = desc->data_dir;
    n64DescDataNums = desc->data_nums;
    n64DescDataCount = desc->data_count;
    return 0;
}

void N64RecompReset(N64RecompCtx *mem, N64CpuCtx *cpu)
{
    if (n64ActiveMem == mem) {
        n64ActiveMem = NULL;
        n64DescDataDir = -1;
        n64DescDataNums = NULL;
        n64DescDataCount = 0;
    }
    if (n64ActiveCpu == cpu) {
        n64ActiveCpu = NULL;
    }
    if (mem != NULL) {
        memset(mem, 0, sizeof(N64RecompCtx));
    }
    if (cpu != NULL) {
        memset(cpu, 0, sizeof(N64CpuCtx));
    }
}

void N64RecompSysCallSet(N64RecompCtx *mem, N64SysCallFn sys_call)
{
    if (mem != NULL) {
        mem->sys_call = sys_call;
    }
}

s32 N64RecompMapSeg(N64RecompCtx *mem, u32 vaddr, u32 size, void *host_ptr)
{
    s32 i;

    if (mem == NULL || host_ptr == NULL || size == 0U) {
        return -1;
    }
    if ((vaddr & 0xE0000000U) == 0xA0000000U) {
        vaddr -= 0x20000000U;
    }
    for (i = 0; i < mem->seg_count; i++) {
        if (mem->segs[i].vaddr == vaddr) {
            mem->segs[i].size = size;
            mem->segs[i].host = (u8 *)host_ptr;
            return i;
        }
    }
    if (mem->seg_count >= N64_MEM_SEG_MAX) {
        OSReport("n64recomp: segment table full (max %d)\n", N64_MEM_SEG_MAX);
        return -1;
    }
    i = mem->seg_count++;
    mem->segs[i].vaddr = vaddr;
    mem->segs[i].size = size;
    mem->segs[i].host = (u8 *)host_ptr;
    return i;
}

/* ---- Slow-path memory lookup & reverse translation ---- */
static u8 n64FallbackScratch[16];

u8 *n64_ptr_slow(N64RecompCtx *mem, u32 addr)
{
    s32 i;
    u32 ofs;

    if (mem == NULL) {
        return n64FallbackScratch;
    }
    for (i = 0; i < mem->seg_count; i++) {
        ofs = addr - mem->segs[i].vaddr;
        if (ofs < mem->segs[i].size) {
            return mem->segs[i].host + ofs;
        }
    }

    if (mem->unmapped_log_cnt < 32U && addr != mem->unmapped_last_addr) {
        mem->unmapped_log_cnt++;
        mem->unmapped_last_addr = addr;
        OSReport("n64recomp: unmapped addr 0x%08X (ovl=%d)\n",
            (unsigned int)addr, (int)mem->ovl_id);
    }
    if (mem->scratch == NULL) {
        return n64FallbackScratch;
    }
    /* Return an 8-byte-safe offset inside the 1 KB scratch page */
    return mem->scratch + (addr & (N64_SCRATCH_SIZE - 8U));
}

u8 *N64RecompPtr(N64RecompCtx *mem, u32 addr)
{
    u32 ofs;

    if (mem == NULL) {
        return n64FallbackScratch;
    }
    if ((addr & 0xE0000000U) == 0xA0000000U) {
        addr -= 0x20000000U;
    }
    ofs = addr - N64_STACK_VADDR;
    if (ofs < N64_STACK_SIZE && mem->stack_host != NULL) {
        return mem->stack_host + ofs;
    }
    ofs = addr - mem->ovl_vaddr;
    if (ofs < mem->ovl_size && mem->ovl_host != NULL) {
        return mem->ovl_host + ofs;
    }
    ofs = addr - N64_HEAP_VADDR;
    if (ofs < N64_HEAP_SIZE && mem->heap_host != NULL) {
        return mem->heap_host + ofs;
    }
    return n64_ptr_slow(mem, addr);
}

u8 *N64RecompTryPtr(N64RecompCtx *mem, u32 addr)
{
    s32 i;
    u32 ofs;

    if (mem == NULL) {
        return NULL;
    }
    if ((addr & 0xE0000000U) == 0xA0000000U) {
        addr -= 0x20000000U;
    }
    ofs = addr - N64_STACK_VADDR;
    if (ofs < N64_STACK_SIZE) {
        return mem->stack_host + ofs;
    }
    ofs = addr - mem->ovl_vaddr;
    if (ofs < mem->ovl_size) {
        return mem->ovl_host + ofs;
    }
    ofs = addr - N64_HEAP_VADDR;
    if (ofs < N64_HEAP_SIZE) {
        return mem->heap_host + ofs;
    }
    for (i = 0; i < mem->seg_count; i++) {
        ofs = addr - mem->segs[i].vaddr;
        if (ofs < mem->segs[i].size) {
            return mem->segs[i].host + ofs;
        }
    }
    return NULL;
}

u32 N64RecompHostToVaddr(N64RecompCtx *mem, const void *host_ptr)
{
    const u8 *p;
    s32 i;

    if (mem == NULL || host_ptr == NULL) {
        return 0U;
    }
    p = (const u8 *)host_ptr;
    if (mem->heap_host != NULL && p >= mem->heap_host && p < (mem->heap_host + N64_HEAP_SIZE)) {
        return N64_HEAP_VADDR + (u32)(p - mem->heap_host);
    }
    if (mem->ovl_host != NULL && p >= mem->ovl_host && p < (mem->ovl_host + mem->ovl_size)) {
        return mem->ovl_vaddr + (u32)(p - mem->ovl_host);
    }
    if (mem->stack_host != NULL && p >= mem->stack_host && p < (mem->stack_host + N64_STACK_SIZE)) {
        return N64_STACK_VADDR + (u32)(p - mem->stack_host);
    }
    for (i = 0; i < mem->seg_count; i++) {
        if (p >= mem->segs[i].host && p < (mem->segs[i].host + mem->segs[i].size)) {
            return mem->segs[i].vaddr + (u32)(p - mem->segs[i].host);
        }
    }
    return 0U;
}

/* ---- Dispatch & C-to-MIPS invocation ---- */
void n64_call_sys(N64CpuCtx *ctx, u32 addr)
{
    N64RecompCtx *mem;

    mem = ctx->mem;
    if (mem != NULL && mem->sys_call != NULL) {
        mem->sys_call(ctx, addr);
    } else {
        OSReport("n64recomp: unhandled syscall 0x%08X\n", (unsigned int)addr);
    }
}

void n64_call_addr(N64CpuCtx *ctx, u32 addr)
{
    N64RecompCtx *mem;

    if (addr == 0U) {
        return;
    }
    mem = ctx->mem;
    if (mem != NULL && mem->ovl_dispatch != NULL &&
        addr >= mem->ovl_text_start && addr < mem->ovl_text_end) {
        if (mem->ovl_dispatch(ctx, addr)) {
            return;
        }
        OSReport("n64recomp: unknown ovl fn 0x%08X\n", (unsigned int)addr);
        return;
    }
    n64_call_sys(ctx, addr);
}

u32 n64_invoke(N64CpuCtx *ctx, u32 addr, u32 a0, u32 a1, u32 a2, u32 a3)
{
    u32 saved_s[8];
    u32 saved_f[12];
    u32 saved_sp;
    u32 saved_fp;
    u32 saved_ra;
    u32 ret;
    s32 sp_valid;
    s32 i;

    if (ctx == NULL || addr == 0U) {
        return 0U;
    }
    for (i = 0; i < 8; i++) {
        saved_s[i] = ctx->r[16 + i];
    }
    for (i = 0; i < 12; i++) {
        saved_f[i] = ctx->f[20 + i];
    }
    saved_sp = ctx->r[29];
    saved_fp = ctx->r[30];
    saved_ra = ctx->r[31];

    /* Allocate O32 16-byte arg home area + 8-byte alignment.
     * Accept both the main N64 stack and heap-allocated child process stacks. */
    sp_valid = ((saved_sp >= N64_STACK_VADDR + 0x100U && saved_sp <= N64_STACK_VADDR + N64_STACK_SIZE) ||
                (saved_sp >= N64_HEAP_VADDR + 0x100U && saved_sp <= N64_HEAP_VADDR + N64_HEAP_SIZE));
    if (!sp_valid) {
        ctx->r[29] = N64_STACK_INIT_SP;
    } else {
        ctx->r[29] = (saved_sp - 24U) & ~7U;
    }
    ctx->r[0] = 0U;
    ctx->r[4] = a0;
    ctx->r[5] = a1;
    ctx->r[6] = a2;
    ctx->r[7] = a3;
    ctx->r[31] = 0x80000000U;

    n64_call_addr(ctx, addr);
    ret = ctx->r[2];

    for (i = 0; i < 8; i++) {
        ctx->r[16 + i] = saved_s[i];
    }
    for (i = 0; i < 12; i++) {
        ctx->f[20 + i] = saved_f[i];
    }
    ctx->r[29] = saved_sp;
    ctx->r[30] = saved_fp;
    ctx->r[31] = saved_ra;
    ctx->r[0] = 0U;
    return ret;
}

void n64_break(N64CpuCtx *ctx, u32 code, u32 pc)
{
    N64RecompCtx *mem;

    mem = ctx->mem;
    if (mem != NULL && mem->break_log_cnt < 16U) {
        mem->break_log_cnt++;
        OSReport("n64recomp: break 0x%X at 0x%08X\n", (unsigned int)code, (unsigned int)pc);
    }
}

/* ---- Unaligned MIPS big-endian loads/stores ---- */
u32 n64_lwl(N64CpuCtx *ctx, u32 addr, u32 orig_rt)
{
    u32 aligned;
    u32 shift;
    u32 mem_val;
    u32 mask;

    aligned = addr & ~3U;
    shift = (addr & 3U) * 8U;
    mem_val = n64_rd32(ctx, aligned);
    if (shift == 0U) {
        return mem_val;
    }
    mask = 0xFFFFFFFFU >> (32U - shift);
    return (mem_val << shift) | (orig_rt & mask);
}

u32 n64_lwr(N64CpuCtx *ctx, u32 addr, u32 orig_rt)
{
    u32 aligned;
    u32 rshift;
    u32 mem_val;
    u32 mask;

    aligned = addr & ~3U;
    rshift = (3U - (addr & 3U)) * 8U;
    mem_val = n64_rd32(ctx, aligned);
    if (rshift == 0U) {
        return mem_val;
    }
    mask = 0xFFFFFFFFU << (32U - rshift);
    return (orig_rt & mask) | (mem_val >> rshift);
}

void n64_swl(N64CpuCtx *ctx, u32 addr, u32 val)
{
    u32 aligned;
    u32 shift;
    u32 mem_val;
    u32 mask;

    aligned = addr & ~3U;
    shift = (addr & 3U) * 8U;
    if (shift == 0U) {
        n64_wr32(ctx, aligned, val);
        return;
    }
    mem_val = n64_rd32(ctx, aligned);
    mask = 0xFFFFFFFFU << (32U - shift);
    n64_wr32(ctx, aligned, (mem_val & mask) | (val >> shift));
}

void n64_swr(N64CpuCtx *ctx, u32 addr, u32 val)
{
    u32 aligned;
    u32 lshift;
    u32 mem_val;
    u32 mask;

    aligned = addr & ~3U;
    lshift = (3U - (addr & 3U)) * 8U;
    if (lshift == 0U) {
        n64_wr32(ctx, aligned, val);
        return;
    }
    mem_val = n64_rd32(ctx, aligned);
    mask = 0xFFFFFFFFU >> (32U - lshift);
    n64_wr32(ctx, aligned, (mem_val & mask) | (val << lshift));
}

/* ---- 64-bit integer multiply & safe divide ---- */
void n64_mult(N64CpuCtx *ctx, u32 a, u32 b)
{
    s64 prod;

    prod = (s64)(s32)a * (s64)(s32)b;
    ctx->hi = (u32)((u64)prod >> 32);
    ctx->lo = (u32)(u64)prod;
}

void n64_multu(N64CpuCtx *ctx, u32 a, u32 b)
{
    u64 prod;

    prod = (u64)a * (u64)b;
    ctx->hi = (u32)(prod >> 32);
    ctx->lo = (u32)prod;
}

void n64_div(N64CpuCtx *ctx, u32 a, u32 b)
{
    s32 sa;
    s32 sb;

    sb = (s32)b;
    if (sb == 0) {
        return;
    }
    sa = (s32)a;
    if (sa == (-2147483647 - 1) && sb == -1) {
        ctx->lo = 0x80000000U;
        ctx->hi = 0U;
        return;
    }
    ctx->lo = (u32)(sa / sb);
    ctx->hi = (u32)(sa % sb);
}

void n64_divu(N64CpuCtx *ctx, u32 a, u32 b)
{
    if (b == 0U) {
        return;
    }
    ctx->lo = a / b;
    ctx->hi = a % b;
}

/* ---- COP1 FPU math, rounding, conversion & compare helpers ---- */
f32 n64_sqrt_s(f32 x)
{
    if (x <= 0.0f) {
        return 0.0f;
    }
    return sqrtf(x);
}

f64 n64_sqrt_d(f64 x)
{
    if (x <= 0.0) {
        return 0.0;
    }
    return sqrt(x);
}

s32 n64_trunc_w_s(f32 x)
{
    return (s32)x;
}

s32 n64_trunc_w_d(f64 x)
{
    return (s32)x;
}

static s32 n64_floor_d_to_s32(f64 x)
{
    s32 iv;

    iv = (s32)x;
    if ((f64)iv > x) {
        iv--;
    }
    return iv;
}

static s32 n64_ceil_d_to_s32(f64 x)
{
    s32 iv;

    iv = (s32)x;
    if ((f64)iv < x) {
        iv++;
    }
    return iv;
}

static s32 n64_round_even_d(f64 x)
{
    s32 fl;
    f64 frac;

    fl = n64_floor_d_to_s32(x);
    frac = x - (f64)fl;
    if (frac > 0.5) {
        return fl + 1;
    }
    if (frac < 0.5) {
        return fl;
    }
    if ((fl & 1) != 0) {
        return fl + 1;
    }
    return fl;
}

s32 n64_round_w_s(f32 x)
{
    return n64_round_even_d((f64)x);
}

s32 n64_round_w_d(f64 x)
{
    return n64_round_even_d(x);
}

s32 n64_ceil_w_s(f32 x)
{
    return n64_ceil_d_to_s32((f64)x);
}

s32 n64_ceil_w_d(f64 x)
{
    return n64_ceil_d_to_s32(x);
}

s32 n64_floor_w_s(f32 x)
{
    return n64_floor_d_to_s32((f64)x);
}

s32 n64_floor_w_d(f64 x)
{
    return n64_floor_d_to_s32(x);
}

s32 n64_cvt_w_s(const N64CpuCtx *ctx, f32 x)
{
    u32 rm;

    rm = ctx->fcr31 & 3U;
    if (rm == 0U) {
        return n64_round_w_s(x);
    }
    if (rm == 1U) {
        return n64_trunc_w_s(x);
    }
    if (rm == 2U) {
        return n64_ceil_w_s(x);
    }
    return n64_floor_w_s(x);
}

s32 n64_cvt_w_d(const N64CpuCtx *ctx, f64 x)
{
    u32 rm;

    rm = ctx->fcr31 & 3U;
    if (rm == 0U) {
        return n64_round_w_d(x);
    }
    if (rm == 1U) {
        return n64_trunc_w_d(x);
    }
    if (rm == 2U) {
        return n64_ceil_w_d(x);
    }
    return n64_floor_w_d(x);
}

void n64_cmp_s(N64CpuCtx *ctx, s32 cond, f32 a, f32 b)
{
    s32 un;
    s32 eq;
    s32 lt;
    s32 res;

    un = (a != a) || (b != b);
    eq = (!un) && (a == b);
    lt = (!un) && (a < b);
    res = (((cond & 1) && un) || ((cond & 2) && eq) || ((cond & 4) && lt)) ? 1 : 0;
    ctx->fcc = res;
}

void n64_cmp_d(N64CpuCtx *ctx, s32 cond, f64 a, f64 b)
{
    s32 un;
    s32 eq;
    s32 lt;
    s32 res;

    un = (a != a) || (b != b);
    eq = (!un) && (a == b);
    lt = (!un) && (a < b);
    res = (((cond & 1) && un) || ((cond & 2) && eq) || ((cond & 4) && lt)) ? 1 : 0;
    ctx->fcc = res;
}

u32 n64_cfc1(const N64CpuCtx *ctx, s32 fs)
{
    u32 v;

    if (fs == 31) {
        v = ctx->fcr31 & ~0x00800000U;
        if (ctx->fcc) {
            v |= 0x00800000U;
        }
        return v;
    }
    return 0U;
}

void n64_ctc1(N64CpuCtx *ctx, s32 fs, u32 val)
{
    if (fs == 31) {
        ctx->fcr31 = val;
        ctx->fcc = (val & 0x00800000U) ? 1 : 0;
    }
}
