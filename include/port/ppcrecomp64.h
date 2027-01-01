#ifndef PORT_PPCRECOMP64_H
#define PORT_PPCRECOMP64_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
#include "version.h"

#ifdef __cplusplus
extern "C" {
#endif

#if !defined(TYPES_H) && !defined(_DOLPHIN_TYPES_H) && !defined(DOLPHIN_TYPES_H)
typedef uint8_t  u8;
typedef int8_t   s8;
typedef uint16_t u16;
typedef int16_t  s16;
typedef uint32_t u32;
typedef int32_t  s32;
typedef uint64_t u64;
typedef int64_t  s64;
typedef float    f32;
typedef double   f64;
#ifndef BOOL
typedef int32_t  BOOL;
#endif
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#endif

#ifndef ATTRIBUTE_ALIGN
#if defined(_MSC_VER)
#define ATTRIBUTE_ALIGN(n) __declspec(align(n))
#elif defined(__GNUC__) || defined(__clang__)
#define ATTRIBUTE_ALIGN(n) __attribute__((aligned(n)))
#else
#define ATTRIBUTE_ALIGN(n)
#endif
#endif

#define RARGS uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, \
              double b1, double b2, double b3, double b4, double b5, double b6, double b7, double b8
typedef uint32_t (*RecompFn)(RARGS);
typedef double   (*RecompFnF)(RARGS);

/* Unified PPC arena (0x80000000..0x93FFFFFF = 320 MB) mapped in src/port/OS.c */
SHARED_SYM extern uint8_t *g_ppcArenaBase;
SHARED_SYM extern uint8_t  g_ppcFallbackPage[65536];

/* Cross-call registers for PPC EABI emulation */
SHARED_SYM extern double   g_ppcRecompF1;
SHARED_SYM extern uint32_t g_ppcRecompR12;
SHARED_SYM extern uint32_t g_ppcRecompR4;
SHARED_SYM extern uint32_t g_ppcHasR4;
SHARED_SYM extern uint32_t g_ppcCallSp;

#undef Mp7RecompF1
#define Mp7RecompF1  g_ppcRecompF1
#define rc_f1        g_ppcRecompF1
#define Mp7RecompR12 g_ppcRecompR12

/* Coroutine-safe simulated PPC stack & resettable data/bss sections */
SHARED_SYM void     PpcRecompRuntimeInit(void);
SHARED_SYM void     PpcStackResetOverlay(void);
SHARED_SYM uint32_t PpcStackAlloc(uint32_t *outSavedSp, uint32_t frameBytes);
SHARED_SYM void     PpcStackFree(uint32_t savedSp);
SHARED_SYM uint32_t PpcSectionInit(uint32_t *addrSlot, const void *initData, uint32_t size);

/* Function handle registry (0x7E000001..0x7E00FFFF) & indirect dispatcher */
SHARED_SYM uint32_t PpcFnRegister(RecompFn fn, int isFloatRet);
SHARED_SYM uint32_t PpcCallIndirect(uint32_t handle, RARGS);
SHARED_SYM double   PpcCallIndirectF(uint32_t handle, RARGS);

/* Global shadow synchronization between native 64-bit dol state and 32-bit big-endian PPC RAM */
SHARED_SYM void     PpcSyncDolToPpc(void);
SHARED_SYM void     PpcSyncDolFromPpc(void);
SHARED_SYM uint32_t PpcGlobalAddr(int globalId);

/* Optional era-specific sync hook (registered by mp5lib / mp6lib / mp7lib on game start) */
typedef void (*PpcEraSyncFn)(void);
SHARED_SYM void     PpcRegisterEraSync(PpcEraSyncFn toPpc, PpcEraSyncFn fromPpc);
SHARED_SYM void     PpcRunToPpcSync(void);
SHARED_SYM void     PpcRunFromPpcSync(void);

#if defined(_MSC_VER)
#include <stdlib.h>
static inline uint16_t PpcBswap16(uint16_t v) { return _byteswap_ushort(v); }
static inline uint32_t PpcBswap32(uint32_t v) { return _byteswap_ulong(v); }
static inline uint64_t PpcBswap64(uint64_t v) { return _byteswap_uint64(v); }
#else
static inline uint16_t PpcBswap16(uint16_t v) { return __builtin_bswap16(v); }
static inline uint32_t PpcBswap32(uint32_t v) { return __builtin_bswap32(v); }
static inline uint64_t PpcBswap64(uint64_t v) { return __builtin_bswap64(v); }
#endif

static inline uint8_t *PpcMemPtr(uint32_t addr, uint32_t bytes)
{
    uint32_t off = addr - 0x80000000u;
#if defined(__GNUC__) || defined(__clang__)
    if (__builtin_expect(g_ppcArenaBase != NULL && off <= (0x14000000u - bytes), 1)) {
        return g_ppcArenaBase + off;
    }
#else
    if (g_ppcArenaBase != NULL && off <= (0x14000000u - bytes)) {
        return g_ppcArenaBase + off;
    }
#endif
    return g_ppcFallbackPage + (addr & 0xFFF0u);
}

static inline uint32_t PpcLwz(uint32_t addr)
{
    uint32_t raw;
    memcpy(&raw, PpcMemPtr(addr, 4), 4);
    return PpcBswap32(raw);
}

static inline uint32_t PpcLhz(uint32_t addr)
{
    uint16_t raw;
    memcpy(&raw, PpcMemPtr(addr, 2), 2);
    return (uint32_t)PpcBswap16(raw);
}

static inline uint32_t PpcLha(uint32_t addr)
{
    uint16_t raw;
    memcpy(&raw, PpcMemPtr(addr, 2), 2);
    return (uint32_t)(int32_t)(int16_t)PpcBswap16(raw);
}

static inline uint32_t PpcLbz(uint32_t addr)
{
    return (uint32_t)(*PpcMemPtr(addr, 1));
}

static inline double PpcLfs(uint32_t addr)
{
    uint32_t bits = PpcLwz(addr);
    float f;
    memcpy(&f, &bits, 4);
    return (double)f;
}

static inline double PpcLfd(uint32_t addr)
{
    uint64_t raw, bits;
    double d;
    memcpy(&raw, PpcMemPtr(addr, 8), 8);
    bits = PpcBswap64(raw);
    memcpy(&d, &bits, 8);
    return d;
}

static inline void PpcStw(uint32_t addr, uint32_t v)
{
    uint32_t raw = PpcBswap32(v);
    memcpy(PpcMemPtr(addr, 4), &raw, 4);
}

static inline void PpcSth(uint32_t addr, uint32_t v)
{
    uint16_t raw = PpcBswap16((uint16_t)v);
    memcpy(PpcMemPtr(addr, 2), &raw, 2);
}

static inline void PpcStb(uint32_t addr, uint32_t v)
{
    *PpcMemPtr(addr, 1) = (uint8_t)v;
}

static inline void PpcStfs(uint32_t addr, double v)
{
    float f = (float)v;
    uint32_t bits;
    memcpy(&bits, &f, 4);
    PpcStw(addr, bits);
}

static inline void PpcStfd(uint32_t addr, double v)
{
    uint64_t bits, raw;
    memcpy(&bits, &v, 8);
    raw = PpcBswap64(bits);
    memcpy(PpcMemPtr(addr, 8), &raw, 8);
}

static inline void PpcDcbz(uint32_t addr)
{
    memset(PpcMemPtr(addr & ~31u, 32), 0, 32);
}

#define LWZ(a)       PpcLwz((uint32_t)(a))
#define LHZ(a)       PpcLhz((uint32_t)(a))
#define LHA(a)       PpcLha((uint32_t)(a))
#define LBZ(a)       PpcLbz((uint32_t)(a))
#define LFS(a)       PpcLfs((uint32_t)(a))
#define LFD(a)       PpcLfd((uint32_t)(a))
#define STW(a, v)    PpcStw((uint32_t)(a), (uint32_t)(v))
#define STH(a, v)    PpcSth((uint32_t)(a), (uint32_t)(v))
#define STB(a, v)    PpcStb((uint32_t)(a), (uint32_t)(v))
#define STFS(a, v)   PpcStfs((uint32_t)(a), (double)(v))
#define STFD(a, v)   PpcStfd((uint32_t)(a), (double)(v))
#define DCBZ(a)      PpcDcbz((uint32_t)(a))

#define RLOCALS                                                                                    \
    uint32_t ppc_sp_save_ = 0;                                                                     \
    uint32_t r0 = 0, r1 = 0, r2 = 0, r3 = a3, r4 = a4, r5 = a5, r6 = a6, r7 = a7, r8 = a8, r9 = a9, r10 = a10, \
             r11 = 0, r12 = g_ppcRecompR12, r13 = 0, r14 = 0, r15 = 0, r16 = 0, r17 = 0, r18 = 0, r19 = 0, r20 = 0, \
             r21 = 0, r22 = 0, r23 = 0, r24 = 0, r25 = 0, r26 = 0, r27 = 0, r28 = 0, r29 = 0, r30 = 0, \
             r31 = 0;                                                                              \
    double   f0 = 0, f1 = b1, f2 = b2, f3 = b3, f4 = b4, f5 = b5, f6 = b6, f7 = b7, f8 = b8, f9 = 0, \
             f10 = 0, f11 = 0, f12 = 0, f13 = 0, f14 = 0, f15 = 0, f16 = 0, f17 = 0, f18 = 0, f19 = 0, \
             f20 = 0, f21 = 0, f22 = 0, f23 = 0, f24 = 0, f25 = 0, f26 = 0, f27 = 0, f28 = 0, f29 = 0, \
             f30 = 0, f31 = 0;                                                                     \
    uint32_t c0 = 0, c1 = 0, c2 = 0, c3 = 0, c4 = 0, c5 = 0, c6 = 0, c7 = 0, ctr = 0, ca = 0, rc_t = 0; \
    double   rc_tf = 0.0

#define PSLOCALS                                                                                   \
    double p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, p8 = 0, p9 = 0, p10 = 0, \
           p11 = 0, p12 = 0, p13 = 0, p14 = 0, p15 = 0, p16 = 0, p17 = 0, p18 = 0, p19 = 0, p20 = 0, \
           p21 = 0, p22 = 0, p23 = 0, p24 = 0, p25 = 0, p26 = 0, p27 = 0, p28 = 0, p29 = 0, p30 = 0, \
           p31 = 0

#define PPC_STACK_FRAME(nwords, off) (r1 = PpcStackAlloc(&ppc_sp_save_, (uint32_t)((nwords) * 8u)) + (uint32_t)(off))

#define RET                                    \
    do {                                       \
        if (ppc_sp_save_ != 0) {               \
            PpcStackFree(ppc_sp_save_);        \
        }                                      \
        g_ppcRecompF1 = f1;                    \
        return r3;                             \
    } while (0)

#define CALLARGS r3, r4, r5, r6, r7, r8, r9, r10, f1, f2, f3, f4, f5, f6, f7, f8
#define MP7_CALLDONE ((g_ppcHasR4 ? (r4 = g_ppcRecompR4, g_ppcHasR4 = 0) : 0u), r5 = r6 = r7 = r8 = r9 = r10 = 0, f2 = f3 = f4 = f5 = f6 = f7 = f8 = 0.0)

#define CALL(addr)   (g_ppcRecompR12 = r12, g_ppcCallSp = r1, rc_t  = PpcCallIndirect((uint32_t)(addr), CALLARGS), MP7_CALLDONE, rc_t)
#define CALLF(addr)  (g_ppcRecompR12 = r12, g_ppcCallSp = r1, rc_tf = PpcCallIndirectF((uint32_t)(addr), CALLARGS), MP7_CALLDONE, rc_tf)
#define CALLD(fn)    (g_ppcRecompR12 = r12, g_ppcCallSp = r1, rc_t  = (fn)(CALLARGS), MP7_CALLDONE, rc_t)
#define CALLFD(fn)   (g_ppcRecompR12 = r12, g_ppcCallSp = r1, (void)(fn)(CALLARGS), rc_tf = g_ppcRecompF1, MP7_CALLDONE, rc_tf)
#define CALLSTK(fn)  (g_ppcRecompR12 = r12, g_ppcCallSp = r1, rc_t  = (fn)(CALLARGS, r1 + 8u), MP7_CALLDONE, rc_t)

SHARED_SYM uint32_t Mp7StkHu3DCameraPosSet(RARGS, uint32_t sp8);
SHARED_SYM uint32_t Mp7StkGXInitTexObjCI(RARGS, uint32_t sp8);

#define CALLCTR         \
    do {                \
        r3 = CALL(ctr); \
        f1 = rc_f1;     \
    } while (0)

#define HA(x) ((((uint32_t)(x)) + 0x8000u) & 0xFFFF0000u)
#define HI(x) (((uint32_t)(x)) & 0xFFFF0000u)
#define LO(x) ((uint32_t)(int32_t)(int16_t)(((uint32_t)(x)) & 0xFFFFu))

#define CMPS(a, b) (((int32_t)(a) < (int32_t)(b)) ? 8u : ((int32_t)(a) > (int32_t)(b)) ? 4u : 2u)
#define CMPU(a, b) (((uint32_t)(a) < (uint32_t)(b)) ? 8u : ((uint32_t)(a) > (uint32_t)(b)) ? 4u : 2u)
#define CMPF(a, b) (((a) < (b)) ? 8u : ((a) > (b)) ? 4u : ((a) == (b)) ? 2u : 1u)

#define ROTL(x, n) ((((uint32_t)(n)) & 31u) ? ((((uint32_t)(x)) << ((n) & 31u)) | (((uint32_t)(x)) >> (32u - ((n) & 31u)))) : (uint32_t)(x))

#define ADDX(d, a, b, c)                                           \
    do {                                                           \
        uint64_t t_ = (uint64_t)(uint32_t)(a) + (uint64_t)(uint32_t)(b) + (uint64_t)(c); \
        d = (uint32_t)t_;                                          \
        ca = (uint32_t)(t_ >> 32);                                 \
    } while (0)

#define SRAW(d, s, n)                                                                \
    do {                                                                             \
        int32_t  v_ = (int32_t)(s);                                                  \
        uint32_t n_ = (uint32_t)(n);                                                 \
        if (n_ & 32u) {                                                              \
            d = (v_ < 0) ? 0xFFFFFFFFu : 0u;                                         \
            ca = (v_ < 0);                                                           \
        } else {                                                                     \
            ca = (v_ < 0) && n_ && (((uint32_t)v_) & ((1u << n_) - 1u));             \
            d = (uint32_t)(v_ >> n_);                                                \
        }                                                                            \
    } while (0)

#define PS(n, e0, e1)               \
    do {                            \
        double t0_ = (float)(e0);   \
        double t1_ = (float)(e1);   \
        f##n = t0_;                 \
        p##n = t1_;                 \
    } while (0)

#define FABS(x) (((x) < 0.0) ? -(x) : (x))

static inline uint32_t CNTLZW(uint32_t x)
{
    if (x == 0) {
        return 32u;
    }
#if defined(__GNUC__) || defined(__clang__)
    return (uint32_t)__builtin_clz(x);
#else
    uint32_t n = 0;
    while (!(x & 0x80000000u)) {
        x <<= 1;
        n++;
    }
    return n;
#endif
}

typedef union {
    double   d;
    uint64_t u;
} Mp7RecompBits;

/* Little-endian safe FCTIWZ: high 32 bits of IEEE-754 double = 0xFFF80000, low 32 bits = (u32)i,
 * so big-endian STFD writes 0xFFF80000 at ea+0 and (u32)i at ea+4 for LWZ(ea+4)! */
static inline double FCTIWZ(double x)
{
    Mp7RecompBits b;
    int32_t i;
    if (x != x) i = (int32_t)0x80000000u;
    else if (x >= 2147483647.0) i = 0x7FFFFFFF;
    else if (x <= -2147483648.0) i = (int32_t)0x80000000u;
    else i = (int32_t)x;
    b.u = 0xFFF8000000000000ULL | (uint64_t)(uint32_t)i;
    return b.d;
}

static inline double FCTIW(double x)
{
    double r = (x >= 0.0) ? x + 0.5 : x - 0.5;
    int32_t i = (int32_t)r;
    if ((double)i - r == 0.0 && ((i & 1) != 0) && ((r - x) == 0.5 || (x - r) == 0.5)) {
        i += (x >= 0.0) ? -1 : 1;
    }
    return FCTIWZ((double)i);
}

static inline double FRSQRTE(double x)
{
    return 1.0 / sqrt(x);
}

#define CR_GET() ((c0 << 28) | (c1 << 24) | (c2 << 20) | (c3 << 16) | (c4 << 12) | (c5 << 8) | (c6 << 4) | c7)
#define CR_SET(v, m)                              \
    do {                                          \
        uint32_t v_ = (uint32_t)(v);              \
        if ((m) & 0x80) c0 = (v_ >> 28) & 15u;    \
        if ((m) & 0x40) c1 = (v_ >> 24) & 15u;    \
        if ((m) & 0x20) c2 = (v_ >> 20) & 15u;    \
        if ((m) & 0x10) c3 = (v_ >> 16) & 15u;    \
        if ((m) & 0x08) c4 = (v_ >> 12) & 15u;    \
        if ((m) & 0x04) c5 = (v_ >> 8) & 15u;     \
        if ((m) & 0x02) c6 = (v_ >> 4) & 15u;     \
        if ((m) & 0x01) c7 = v_ & 15u;            \
    } while (0)
#define XER_GET() (ca << 29)
#define XER_SET(v) (ca = (((uint32_t)(v)) >> 29) & 1u)

#ifdef __cplusplus
}

extern "C++" {
#include "dolphin/mtx.h"
#ifndef HUVECF_DEFINED_FALLBACK
typedef Vec PpcHuVec3_;
#endif

/* C++ big-endian memory reference proxies for *_bowser.c S32AT/U32AT/S16AT/U16AT/F32AT/S8AT/U8AT */
struct PpcBeS32 {
    uint32_t addr;
    operator int32_t() const { return (int32_t)PpcLwz(addr); }
    PpcBeS32 &operator=(int32_t v) { PpcStw(addr, (uint32_t)v); return *this; }
    PpcBeS32 &operator=(const PpcBeS32 &o) { return (*this = (int32_t)o); }
    PpcBeS32 &operator+=(int32_t v) { return (*this = (int32_t)*this + v); }
    PpcBeS32 &operator-=(int32_t v) { return (*this = (int32_t)*this - v); }
    PpcBeS32 &operator*=(int32_t v) { return (*this = (int32_t)*this * v); }
    PpcBeS32 &operator/=(int32_t v) { return (*this = (int32_t)*this / v); }
    PpcBeS32 &operator|=(int32_t v) { return (*this = (int32_t)*this | v); }
    PpcBeS32 &operator&=(int32_t v) { return (*this = (int32_t)*this & v); }
    PpcBeS32 &operator^=(int32_t v) { return (*this = (int32_t)*this ^ v); }
    int32_t operator++() { int32_t v = (int32_t)*this + 1; *this = v; return v; }
    int32_t operator++(int) { int32_t o = (int32_t)*this; *this = o + 1; return o; }
    int32_t operator--() { int32_t v = (int32_t)*this - 1; *this = v; return v; }
    int32_t operator--(int) { int32_t o = (int32_t)*this; *this = o - 1; return o; }
};

struct PpcBeU32 {
    uint32_t addr;
    operator uint32_t() const { return PpcLwz(addr); }
    PpcBeU32 &operator=(uint32_t v) { PpcStw(addr, v); return *this; }
    PpcBeU32 &operator=(const PpcBeU32 &o) { return (*this = (uint32_t)o); }
    PpcBeU32 &operator+=(uint32_t v) { return (*this = (uint32_t)*this + v); }
    PpcBeU32 &operator-=(uint32_t v) { return (*this = (uint32_t)*this - v); }
    PpcBeU32 &operator|=(uint32_t v) { return (*this = (uint32_t)*this | v); }
    PpcBeU32 &operator&=(uint32_t v) { return (*this = (uint32_t)*this & v); }
    PpcBeU32 &operator^=(uint32_t v) { return (*this = (uint32_t)*this ^ v); }
    uint32_t operator++() { uint32_t v = (uint32_t)*this + 1u; *this = v; return v; }
    uint32_t operator++(int) { uint32_t o = (uint32_t)*this; *this = o + 1u; return o; }
    uint32_t operator--() { uint32_t v = (uint32_t)*this - 1u; *this = v; return v; }
    uint32_t operator--(int) { uint32_t o = (uint32_t)*this; *this = o - 1u; return o; }
};

struct PpcBeS16 {
    uint32_t addr;
    operator int16_t() const { return (int16_t)PpcLha(addr); }
    PpcBeS16 &operator=(int16_t v) { PpcSth(addr, (uint16_t)v); return *this; }
    PpcBeS16 &operator=(const PpcBeS16 &o) { return (*this = (int16_t)o); }
    PpcBeS16 &operator+=(int32_t v) { return (*this = (int16_t)((int32_t)(int16_t)*this + v)); }
    PpcBeS16 &operator-=(int32_t v) { return (*this = (int16_t)((int32_t)(int16_t)*this - v)); }
    PpcBeS16 &operator|=(int32_t v) { return (*this = (int16_t)((int32_t)(int16_t)*this | v)); }
    PpcBeS16 &operator&=(int32_t v) { return (*this = (int16_t)((int32_t)(int16_t)*this & v)); }
    PpcBeS16 &operator^=(int32_t v) { return (*this = (int16_t)((int32_t)(int16_t)*this ^ v)); }
    int16_t operator++() { int16_t v = (int16_t)((int16_t)*this + 1); *this = v; return v; }
    int16_t operator++(int) { int16_t o = (int16_t)*this; *this = (int16_t)(o + 1); return o; }
    int16_t operator--() { int16_t v = (int16_t)((int16_t)*this - 1); *this = v; return v; }
    int16_t operator--(int) { int16_t o = (int16_t)*this; *this = (int16_t)(o - 1); return o; }
};

struct PpcBeU16 {
    uint32_t addr;
    operator uint16_t() const { return (uint16_t)PpcLhz(addr); }
    PpcBeU16 &operator=(uint16_t v) { PpcSth(addr, v); return *this; }
    PpcBeU16 &operator=(const PpcBeU16 &o) { return (*this = (uint16_t)o); }
    PpcBeU16 &operator+=(uint32_t v) { return (*this = (uint16_t)((uint16_t)*this + v)); }
    PpcBeU16 &operator-=(uint32_t v) { return (*this = (uint16_t)((uint16_t)*this - v)); }
    PpcBeU16 &operator|=(uint32_t v) { return (*this = (uint16_t)((uint16_t)*this | v)); }
    PpcBeU16 &operator&=(uint32_t v) { return (*this = (uint16_t)((uint16_t)*this & v)); }
    PpcBeU16 &operator^=(uint32_t v) { return (*this = (uint16_t)((uint16_t)*this ^ v)); }
    uint16_t operator++() { uint16_t v = (uint16_t)((uint16_t)*this + 1u); *this = v; return v; }
    uint16_t operator++(int) { uint16_t o = (uint16_t)*this; *this = (uint16_t)(o + 1u); return o; }
    uint16_t operator--() { uint16_t v = (uint16_t)((uint16_t)*this - 1u); *this = v; return v; }
    uint16_t operator--(int) { uint16_t o = (uint16_t)*this; *this = (uint16_t)(o - 1u); return o; }
};

struct PpcBeF32 {
    uint32_t addr;
    operator float() const { return (float)PpcLfs(addr); }
    PpcBeF32 &operator=(float v) { PpcStfs(addr, (double)v); return *this; }
    PpcBeF32 &operator=(const PpcBeF32 &o) { return (*this = (float)o); }
    PpcBeF32 &operator+=(float v) { return (*this = (float)*this + v); }
    PpcBeF32 &operator-=(float v) { return (*this = (float)*this - v); }
    PpcBeF32 &operator*=(float v) { return (*this = (float)*this * v); }
    PpcBeF32 &operator/=(float v) { return (*this = (float)*this / v); }
};

struct PpcBeS8 {
    uint32_t addr;
    operator int8_t() const { return (int8_t)PpcLbz(addr); }
    PpcBeS8 &operator=(int8_t v) { PpcStb(addr, (uint8_t)v); return *this; }
    PpcBeS8 &operator=(const PpcBeS8 &o) { return (*this = (int8_t)o); }
    PpcBeS8 &operator+=(int32_t v) { return (*this = (int8_t)((int32_t)(int8_t)*this + v)); }
    PpcBeS8 &operator-=(int32_t v) { return (*this = (int8_t)((int32_t)(int8_t)*this - v)); }
    PpcBeS8 &operator|=(int32_t v) { return (*this = (int8_t)((int32_t)(int8_t)*this | v)); }
    PpcBeS8 &operator&=(int32_t v) { return (*this = (int8_t)((int32_t)(int8_t)*this & v)); }
    PpcBeS8 &operator^=(int32_t v) { return (*this = (int8_t)((int32_t)(int8_t)*this ^ v)); }
    int8_t operator++() { int8_t v = (int8_t)((int8_t)*this + 1); *this = v; return v; }
    int8_t operator++(int) { int8_t o = (int8_t)*this; *this = (int8_t)(o + 1); return o; }
    int8_t operator--() { int8_t v = (int8_t)((int8_t)*this - 1); *this = v; return v; }
    int8_t operator--(int) { int8_t o = (int8_t)*this; *this = (int8_t)(o - 1); return o; }
};

struct PpcBeU8 {
    uint32_t addr;
    operator uint8_t() const { return (uint8_t)PpcLbz(addr); }
    PpcBeU8 &operator=(uint8_t v) { PpcStb(addr, v); return *this; }
    PpcBeU8 &operator=(const PpcBeU8 &o) { return (*this = (uint8_t)o); }
    PpcBeU8 &operator+=(uint32_t v) { return (*this = (uint8_t)((uint8_t)*this + v)); }
    PpcBeU8 &operator-=(uint32_t v) { return (*this = (uint8_t)((uint8_t)*this - v)); }
    PpcBeU8 &operator|=(uint32_t v) { return (*this = (uint8_t)((uint8_t)*this | v)); }
    PpcBeU8 &operator&=(uint32_t v) { return (*this = (uint8_t)((uint8_t)*this & v)); }
    PpcBeU8 &operator^=(uint32_t v) { return (*this = (uint8_t)((uint8_t)*this ^ v)); }
    uint8_t operator++() { uint8_t v = (uint8_t)((uint8_t)*this + 1u); *this = v; return v; }
    uint8_t operator++(int) { uint8_t o = (uint8_t)*this; *this = (uint8_t)(o + 1u); return o; }
    uint8_t operator--() { uint8_t v = (uint8_t)((uint8_t)*this - 1u); *this = v; return v; }
    uint8_t operator--(int) { uint8_t o = (uint8_t)*this; *this = (uint8_t)(o - 1u); return o; }
};

struct PpcBeVec {
    uint32_t addr;
    operator PpcHuVec3_() const {
        PpcHuVec3_ v;
        v.x = (float)PpcLfs(addr + 0u);
        v.y = (float)PpcLfs(addr + 4u);
        v.z = (float)PpcLfs(addr + 8u);
        return v;
    }
    PpcBeVec &operator=(const PpcHuVec3_ &v) {
        PpcStfs(addr + 0u, v.x);
        PpcStfs(addr + 4u, v.y);
        PpcStfs(addr + 8u, v.z);
        return *this;
    }
    PpcBeVec &operator=(const PpcBeVec &o) { return (*this = (PpcHuVec3_)o); }
};

static inline uint32_t PpcChkAddr(uint32_t a, int32_t o) { return a + (uint32_t)o; }
static inline uint32_t PpcChkAddr(int32_t a, int32_t o) { return (uint32_t)a + (uint32_t)o; }
template <typename T> uint32_t PpcChkAddr(T *, int32_t) = delete;

static inline uint32_t PpcBufAddr(uint32_t *slot, uint32_t bytes) {
    return PpcSectionInit(slot, NULL, bytes);
}
static inline uint32_t PpcSyncVec(uint32_t *slot, const PpcHuVec3_ *v) {
    uint32_t a = PpcSectionInit(slot, NULL, 12u);
    PpcStfs(a + 0u, v->x);
    PpcStfs(a + 4u, v->y);
    PpcStfs(a + 8u, v->z);
    return a;
}
static inline uint32_t PpcSyncF32Array(uint32_t *slot, const float *arr, uint32_t count) {
    uint32_t a = PpcSectionInit(slot, NULL, count * 4u);
    for (uint32_t i = 0; i < count; i++) PpcStfs(a + i * 4u, arr[i]);
    return a;
}
static inline uint32_t PpcSyncS16Array(uint32_t *slot, const int16_t *arr, uint32_t count) {
    uint32_t a = PpcSectionInit(slot, NULL, count * 2u);
    for (uint32_t i = 0; i < count; i++) PpcSth(a + i * 2u, (uint16_t)arr[i]);
    return a;
}
static inline uint32_t PpcSyncU32Array(uint32_t *slot, const uint32_t *arr, uint32_t count) {
    uint32_t a = PpcSectionInit(slot, NULL, count * 4u);
    for (uint32_t i = 0; i < count; i++) PpcStw(a + i * 4u, arr[i]);
    return a;
}
} /* extern "C++" */
#endif

#endif /* PORT_PPCRECOMP64_H */
