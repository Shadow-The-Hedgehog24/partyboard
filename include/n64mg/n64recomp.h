/* Static MIPS R4300i-to-C recompiler runtime for N64 Mario Party 1/2/3 overlays.
 *
 * Provides:
 *  - Virtual N64 big-endian memory model (overlay .rodata/.data/.bss, 32 KB stack,
 *    512 KB dynamic heap, up to 8 mapped system/engine RAM segments, safe 1 KB fallback)
 *  - Fast inline big-endian memory loads/stores + unaligned lwl/lwr/swl/swr helpers
 *  - MIPS32/64 multiply/divide and COP1 FPU (FR=0 big-endian pairs) helpers
 *  - Overlay function dispatch, system ABI bridge, and safe C-to-MIPS invocation
 *
 * All dynamic buffers are allocated via HuMemDirectMallocNum(..., HU_MEMNUM_OVL)
 * so every byte is released automatically on overlay exit.
 */
#ifndef N64_RECOMP_H
#define N64_RECOMP_H

#include "n64mg/n64lib.h"

#if defined(__MWERKS__) || defined(__cplusplus) || (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L)
#define N64_INLINE static inline
#elif defined(__GNUC__)
#define N64_INLINE static __inline__
#else
#define N64_INLINE static
#endif

/* ---- Virtual N64 memory map constants ---- */
#define N64_MEM_SEG_MAX    8
#define N64_STACK_VADDR    0x803F0000U
#define N64_STACK_SIZE     0x00008000U /* 32 KB */
#define N64_STACK_INIT_SP  0x803F7F00U
#define N64_HEAP_VADDR     0x80400000U
#define N64_HEAP_SIZE      0x00180000U /* 1.5 MB */
#define N64_SCRATCH_SIZE   0x00000400U /* 1 KB safe unmapped fallback */

/* ---- Forward declarations ---- */
struct n64_recomp_ctx;
struct n64_cpu_ctx;

typedef struct n64_recomp_ctx N64RecompCtx;
typedef struct n64_cpu_ctx N64CpuCtx;

typedef int (*N64DispatchFn)(N64CpuCtx *ctx, u32 addr);
typedef void (*N64SysCallFn)(N64CpuCtx *ctx, u32 addr);

/* ---- Mapped N64 system/engine memory segment ---- */
typedef struct n64_mem_seg {
    u32 vaddr;
    u32 size;
    u8 *host;
} N64MemSeg;

/* ---- Static descriptor emitted by mips_recomp.py for each overlay ---- */
typedef struct n64_ovl_desc {
    s32 game;               /* N64_GAME_MP1 / N64_GAME_MP2 / N64_GAME_MP3 */
    s32 ovl_id;             /* N64 ROM overlay table index */
    s32 game_no;            /* MP4 minigame slot number (e.g. 101, 201, 301) */
    s32 data_dir;           /* MP4 DATADIR_* for mNNN.bin (or -1 if unused) */
    const s32 *data_nums;   /* N64 MainFS IDs mapped to mNNN.bin entries */
    s32 data_count;
    u32 text_start;         /* N64 VRAM .text start */
    u32 text_end;           /* N64 VRAM .text end */
    u32 data_start;         /* N64 VRAM .rodata + .data start */
    u32 data_end;           /* N64 VRAM .data end */
    u32 bss_start;          /* N64 VRAM .bss start */
    u32 bss_end;            /* N64 VRAM .bss end */
    u32 entry_addr;         /* N64 overlay entry function VRAM address */
    const u8 *data_img;     /* embedded .rodata + .data snapshot */
    u32 data_img_size;
    N64DispatchFn dispatch; /* generated overlay function dispatcher */
} N64OvlDesc;

/* ---- Virtual memory & runtime context ---- */
struct n64_recomp_ctx {
    /* Overlay RAM: [data_start .. bss_end) */
    u32 ovl_text_start;
    u32 ovl_text_end;
    u32 ovl_vaddr;
    u32 ovl_size;
    u8 *ovl_host;

    /* Simulated N64 stack: [N64_STACK_VADDR .. +N64_STACK_SIZE) */
    u8 *stack_host;

    /* Simulated N64 dynamic heap: [N64_HEAP_VADDR .. +N64_HEAP_SIZE) */
    u8 *heap_host;
    u32 heap_free_head;
    u32 heap_used_bytes;

    /* Registered system/engine segments (GwPlayer, Pads, Cameras, etc.) */
    N64MemSeg segs[N64_MEM_SEG_MAX];
    s32 seg_count;

    /* Function dispatch hooks */
    N64DispatchFn ovl_dispatch;
    N64SysCallFn sys_call;

    /* Overlay identity */
    s32 game;
    s32 ovl_id;
    u32 entry_addr;

    /* Safe fallback page for unmapped accesses */
    u8 *scratch;
    u32 unmapped_log_cnt;
    u32 unmapped_last_addr;
    u32 break_log_cnt;
};

/* ---- MIPS R4300i CPU state (O32, FR=0 big-endian FPR pairs) ---- */
struct n64_cpu_ctx {
    u32 r[32];      /* GPRs $zero..$ra (r[0] always 0) */
    u32 f[32];      /* FPRs $f0..$f31 (FR=0 BE: double $f(2n) has hi=f[2n+1], lo=f[2n]) */
    u32 hi;         /* mult/div HI */
    u32 lo;         /* mult/div LO */
    u32 fcr31;      /* COP1 control/status (bit 23 = FCC) */
    s32 fcc;        /* cached COP1 condition flag (0 or 1) */
    u32 pc;         /* diagnostic PC */
    N64RecompCtx *mem;
};

/* ---- Lifecycle, segment registration, and heap API (n64recomp.c) ---- */
s32 N64RecompInit(N64RecompCtx *mem, N64CpuCtx *cpu, const N64OvlDesc *desc, N64SysCallFn sys_call);
void N64RecompReset(N64RecompCtx *mem, N64CpuCtx *cpu);
void N64RecompSysCallSet(N64RecompCtx *mem, N64SysCallFn sys_call);
s32 N64RecompMapSeg(N64RecompCtx *mem, u32 vaddr, u32 size, void *host_ptr);

N64RecompCtx *N64RecompCtxGet(void);
N64CpuCtx *N64CpuCtxGet(void);

u8 *n64_ptr_slow(N64RecompCtx *mem, u32 addr);
u8 *N64RecompPtr(N64RecompCtx *mem, u32 addr);
u8 *N64RecompTryPtr(N64RecompCtx *mem, u32 addr);
u32 N64RecompHostToVaddr(N64RecompCtx *mem, const void *host_ptr);

u32 N64HeapAlloc(N64RecompCtx *mem, u32 size, u32 tag);
void N64HeapFree(N64RecompCtx *mem, u32 vaddr);
void N64HeapFreeTag(N64RecompCtx *mem, u32 tag);
u32 N64HeapUsedGet(const N64RecompCtx *mem);

/* ---- Dispatch & ABI bridge (n64recomp.c + Subagent 3's n64abi.c) ---- */
void n64_call_addr(N64CpuCtx *ctx, u32 addr);
void n64_call_sys(N64CpuCtx *ctx, u32 addr);
u32 n64_invoke(N64CpuCtx *ctx, u32 addr, u32 a0, u32 a1, u32 a2, u32 a3);
void n64_break(N64CpuCtx *ctx, u32 code, u32 pc);

/* Provided by the N64 ABI layer (n64abi.c) */
extern void N64AbiRun(s32 game, s32 ovl_id, u32 entry_addr);

/* ---- Fast inline memory translation & big-endian accessors ---- */
N64_INLINE u8 *n64_ptr(N64CpuCtx *ctx, u32 addr)
{
    N64RecompCtx *mem;
    u32 ofs;

    mem = ctx->mem;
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
    return n64_ptr_slow(mem, addr);
}

#define N64_PTR(ctx, addr) n64_ptr((ctx), (addr))

N64_INLINE u32 n64_rd8u(N64CpuCtx *ctx, u32 addr)
{
    return (u32)(*(const u8 *)n64_ptr(ctx, addr));
}

N64_INLINE u32 n64_rd8s(N64CpuCtx *ctx, u32 addr)
{
    return (u32)(s32)(*(const s8 *)n64_ptr(ctx, addr));
}

N64_INLINE u32 n64_rd16u(N64CpuCtx *ctx, u32 addr)
{
#ifdef BYTESWAPPING
    const u8 *p = n64_ptr(ctx, addr);
    return ((u32)p[0] << 8) | (u32)p[1];
#else
    return (u32)(*(const u16 *)n64_ptr(ctx, addr));
#endif
}

N64_INLINE u32 n64_rd16s(N64CpuCtx *ctx, u32 addr)
{
#ifdef BYTESWAPPING
    return (u32)(s32)(s16)n64_rd16u(ctx, addr);
#else
    return (u32)(s32)(*(const s16 *)n64_ptr(ctx, addr));
#endif
}

N64_INLINE u32 n64_rd32(N64CpuCtx *ctx, u32 addr)
{
#ifdef BYTESWAPPING
    const u8 *p = n64_ptr(ctx, addr);
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
#else
    return *(const u32 *)n64_ptr(ctx, addr);
#endif
}

N64_INLINE void n64_wr8(N64CpuCtx *ctx, u32 addr, u32 val)
{
    *(u8 *)n64_ptr(ctx, addr) = (u8)val;
}

N64_INLINE void n64_wr16(N64CpuCtx *ctx, u32 addr, u32 val)
{
#ifdef BYTESWAPPING
    u8 *p = n64_ptr(ctx, addr);
    p[0] = (u8)(val >> 8);
    p[1] = (u8)val;
#else
    *(u16 *)n64_ptr(ctx, addr) = (u16)val;
#endif
}

N64_INLINE void n64_wr32(N64CpuCtx *ctx, u32 addr, u32 val)
{
#ifdef BYTESWAPPING
    u8 *p = n64_ptr(ctx, addr);
    p[0] = (u8)(val >> 24);
    p[1] = (u8)(val >> 16);
    p[2] = (u8)(val >> 8);
    p[3] = (u8)val;
#else
    *(u32 *)n64_ptr(ctx, addr) = val;
#endif
}

/* ---- Unaligned MIPS loads/stores (n64recomp.c) ---- */
u32 n64_lwl(N64CpuCtx *ctx, u32 addr, u32 orig_rt);
u32 n64_lwr(N64CpuCtx *ctx, u32 addr, u32 orig_rt);
void n64_swl(N64CpuCtx *ctx, u32 addr, u32 val);
void n64_swr(N64CpuCtx *ctx, u32 addr, u32 val);

/* ---- Integer multiply/divide helpers (n64recomp.c) ---- */
void n64_mult(N64CpuCtx *ctx, u32 a, u32 b);
void n64_multu(N64CpuCtx *ctx, u32 a, u32 b);
void n64_div(N64CpuCtx *ctx, u32 a, u32 b);
void n64_divu(N64CpuCtx *ctx, u32 a, u32 b);

/* ---- COP1 FPU register helpers (FR=0 Big-Endian: hi=f[r+1], lo=f[r]) ---- */
typedef union n64_f32_bits {
    f32 s;
    u32 u;
} N64F32Bits;

typedef union n64_f64_bits {
    f64 d;
    struct {
#if defined(__MWERKS__) || defined(__BIG_ENDIAN__) || \
    (defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
        u32 hi;
        u32 lo;
#else
        u32 lo;
        u32 hi;
#endif
    } w;
} N64F64Bits;

N64_INLINE f32 n64_get_f32(const N64CpuCtx *ctx, s32 reg)
{
    N64F32Bits u;

    u.u = ctx->f[reg];
    return u.s;
}

N64_INLINE void n64_set_f32(N64CpuCtx *ctx, s32 reg, f32 val)
{
    N64F32Bits u;

    u.s = val;
    ctx->f[reg] = u.u;
}

N64_INLINE f64 n64_get_f64(const N64CpuCtx *ctx, s32 reg)
{
    N64F64Bits u;

    u.w.hi = ctx->f[reg + 1];
    u.w.lo = ctx->f[reg];
    return u.d;
}

N64_INLINE void n64_set_f64(N64CpuCtx *ctx, s32 reg, f64 val)
{
    N64F64Bits u;

    u.d = val;
    ctx->f[reg + 1] = u.w.hi;
    ctx->f[reg] = u.w.lo;
}

N64_INLINE void n64_lwc1(N64CpuCtx *ctx, s32 ft, u32 addr)
{
    ctx->f[ft] = n64_rd32(ctx, addr);
}

N64_INLINE void n64_swc1(N64CpuCtx *ctx, s32 ft, u32 addr)
{
    n64_wr32(ctx, addr, ctx->f[ft]);
}

N64_INLINE void n64_ldc1(N64CpuCtx *ctx, s32 ft, u32 addr)
{
    ctx->f[ft + 1] = n64_rd32(ctx, addr);
    ctx->f[ft] = n64_rd32(ctx, addr + 4U);
}

N64_INLINE void n64_sdc1(N64CpuCtx *ctx, s32 ft, u32 addr)
{
    n64_wr32(ctx, addr, ctx->f[ft + 1]);
    n64_wr32(ctx, addr + 4U, ctx->f[ft]);
}

/* ---- COP1 FPU math, rounding, conversion & compare helpers (n64recomp.c) ---- */
f32 n64_sqrt_s(f32 x);
f64 n64_sqrt_d(f64 x);
s32 n64_trunc_w_s(f32 x);
s32 n64_trunc_w_d(f64 x);
s32 n64_round_w_s(f32 x);
s32 n64_round_w_d(f64 x);
s32 n64_ceil_w_s(f32 x);
s32 n64_ceil_w_d(f64 x);
s32 n64_floor_w_s(f32 x);
s32 n64_floor_w_d(f64 x);
s32 n64_cvt_w_s(const N64CpuCtx *ctx, f32 x);
s32 n64_cvt_w_d(const N64CpuCtx *ctx, f64 x);
void n64_cmp_s(N64CpuCtx *ctx, s32 cond, f32 a, f32 b);
void n64_cmp_d(N64CpuCtx *ctx, s32 cond, f64 a, f64 b);
u32 n64_cfc1(const N64CpuCtx *ctx, s32 fs);
void n64_ctc1(N64CpuCtx *ctx, s32 fs, u32 val);
f32 n64_rd_f32(N64CpuCtx *ctx, u32 addr);
void n64_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val);

#endif /* N64_RECOMP_H */
