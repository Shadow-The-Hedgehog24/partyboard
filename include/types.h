#ifndef _TYPES_H_
#define _TYPES_H_

#define ARRAY_COUNT(arr) (s32)(sizeof(arr) / sizeof(arr[0]))

//a bit of a hack to get the size of a member from a struct type
#define MEMBER_SIZE(type, member) sizeof(((type *)0)->member)

//a bit of a hack to get the array count of a member from a struct type
#define ARRAY_COUNT_OF_MEMBER(type, member) \
    (sizeof(((type *)0)->member) / sizeof(((type *)0)->member[0]))

#include "dolphin/types.h"

#ifdef TARGET_PC
#include <stdint.h>
#include <string.h>
#include "version.h"
#ifdef __cplusplus
extern "C" {
#endif
SHARED_SYM extern u8 *g_ppcArenaBase;
void PpcArenaInit(void);
void *PpcArenaAllocHeap(u32 size);
u32 PpcArenaAllocHigh(u32 size, u32 align);
u32 PpcHostToAddr(const void *ptr);
u32 PpcHostToBe32(const void *ptr);
void *PpcAddrToHost(u32 addr);
void *PpcResolvePtrOrHost(uintptr_t val);
SHARED_SYM u32 PpcMesPtr(const void *str);
SHARED_SYM u32 PpcInternMesPtr(const void *str);
BOOL PpcPtrValidAlign(const void *ptr, u32 align);
#ifdef __cplusplus
}
#endif
static inline u16 PpcLoadBe16(const void *p)
{
    const u8 *b = (const u8 *)p;
    return (u16)(((u16)b[0] << 8) | (u16)b[1]);
}
static inline u32 PpcLoadBe32(const void *p)
{
    const u8 *b = (const u8 *)p;
    return ((u32)b[0] << 24) | ((u32)b[1] << 16) | ((u32)b[2] << 8) | (u32)b[3];
}
static inline float PpcLoadBeF32(const void *p)
{
    u32 bits = PpcLoadBe32(p);
    float f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}
static inline void PpcStoreBe16(void *p, u16 v)
{
    u8 *b = (u8 *)p;
    b[0] = (u8)(v >> 8);
    b[1] = (u8)(v & 0xFF);
}
static inline void PpcStoreBe32(void *p, u32 v)
{
    u8 *b = (u8 *)p;
    b[0] = (u8)(v >> 24);
    b[1] = (u8)(v >> 16);
    b[2] = (u8)(v >> 8);
    b[3] = (u8)(v & 0xFF);
}
static inline void PpcStoreBeF32(void *p, float f)
{
    u32 bits;
    memcpy(&bits, &f, sizeof(bits));
    PpcStoreBe32(p, bits);
}
#define PPC_MES_PTR(p) PpcMesPtr(p)
#define PPC_INTERN_MES_PTR(p) PpcInternMesPtr(p)
#define PPC_MES_STR(v) ((char *)PpcAddrToHost((u32)(v)))
#else
#define PPC_MES_PTR(p) ((u32)(p))
#define PPC_INTERN_MES_PTR(p) ((u32)(p))
#define PPC_MES_STR(v) ((char *)(v))
static inline u16 PpcLoadBe16(const void *p) { return *(const u16 *)p; }
static inline u32 PpcLoadBe32(const void *p) { return *(const u32 *)p; }
static inline float PpcLoadBeF32(const void *p) { return *(const float *)p; }
static inline void PpcStoreBe16(void *p, u16 v) { *(u16 *)p = v; }
static inline void PpcStoreBe32(void *p, u32 v) { *(u32 *)p = v; }
static inline void PpcStoreBeF32(void *p, float f) { *(float *)p = f; }
#endif

#endif
