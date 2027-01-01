/* Data of the translated MP6 minigame library (src/REL/mp6/lib/m6_*.c) on 64-bit PC. */
#ifndef MP6MGLIB_H
#define MP6MGLIB_H

#include "port/ppcrecomp64.h"

#ifdef __cplusplus
extern "C" {
#endif

extern u32 m6_actman_s2_addr;
extern u32 m6_actman_s4_addr;
extern u32 m6_colman_s2_addr;
extern u32 m6_colman_s5_addr;
extern u32 m6_gamemes_s2_addr;
extern u32 m6_gamemes_s3_addr;
extern u32 m6_gamemes_s4_addr;
extern u32 m6_gamemes_s5_addr;
extern u32 m6_gamemes_s6_addr;
extern u32 m6_mgdata_s2_addr;
extern u32 m6_mgdata_s3_addr;
extern u32 m6_mgdata_s4_addr;
extern u32 m6_mgdata_s5_addr;
extern u32 m6_mgdata_s6_addr;
extern u32 m6_mggamemes_s2_addr;
extern u32 m6_mggamemes_s3_addr;
extern u32 m6_mggamemes_s4_addr;
extern u32 m6_mggamemes_s5_addr;
extern u32 m6_mggamemes_s6_addr;
extern u32 m6_mgscore_s3_addr;
extern u32 m6_mgscore_s4_addr;
extern u32 m6_mgtimer_s4_addr;
extern u32 m6_seqman_s4_addr;
extern u32 m6_seqman_s5_addr;

#define MgExitReqGet()      ((BOOL)PpcLwz(m6_mgdata_s5_addr + 0xCu))
#define MgExitReqSet(v)     PpcStw(m6_mgdata_s5_addr + 0xCu, (uint32_t)(v))
#define MgPauseExitFSet(v)  PpcStw(m6_mgdata_s5_addr + 0x8u, (uint32_t)(v))
#define MgInstExitFSet(v)   PpcStw(m6_mgdata_s5_addr + 0x4u, (uint32_t)(v))
#define MgBoardE3FSet(v)    PpcStw(m6_mgdata_s5_addr + 0x0u, (uint32_t)(v))
#define MgSubModeSet(v)     PpcStw(m6_mgdata_s5_addr + 0x14u, (uint32_t)(v))
#define MgGameNoSet(v)      PpcSth(m6_mgdata_s5_addr + 0x22u, (uint16_t)(v))
#define MgModeSubModeSet(v) PpcStw(m6_mgdata_s5_addr + 0x2Cu, (uint32_t)(v))

extern void m6_mgtimer_RecompInit(void);
extern void m6_mgscore_RecompInit(void);
extern void m6_seqman_RecompInit(void);
extern void m6_colman_RecompInit(void);
extern void m6_actman_RecompInit(void);
extern void m6_mggamemes_RecompInit(void);
extern void m6_gamemes_RecompInit(void);
extern void m6_mgdata_RecompInit(void);
extern void Mp6PpcRuntimeStart(void);

#define MP6MGLIB_INIT() do { \
    Mp6PpcRuntimeStart(); \
    m6_mgtimer_RecompInit(); \
    m6_mgscore_RecompInit(); \
    m6_seqman_RecompInit(); \
    m6_colman_RecompInit(); \
    m6_actman_RecompInit(); \
    m6_mggamemes_RecompInit(); \
    m6_gamemes_RecompInit(); \
    m6_mgdata_RecompInit(); \
} while (0)

/* Native C -> m6_*.c (RARGS) Reverse Wrappers */
void Mp6Nat_GameMesInit(void);
void Mp6Nat_GameMesExec(void);
s32  Mp6Nat_MgNoGet(s32 ovlNo);
void Mp6Nat_MgScoreBoxInit(void);
void Mp6Nat_MgScoreBoxPosSet(s16 id, f32 x, f32 y);
s32  Mp6Nat_MgSeqModeGet(void);
s16  Mp6Nat_MgSeqWinnerSet(s16 n1, s16 n2, s16 n3, s16 n4);
u32  Mp6Nat_MgActorCreate(const void *param, s32 mdl);
void Mp6Nat_MgActorPosSet(u32 actorAddr, const void *pos);
void Mp6Nat_MgActorColMaskSet(u32 actorAddr, u32 mask);
void Mp6Nat_MgActorColAttrSet(u32 actorAddr, u32 mask);
void Mp6Nat_MgActorColAttrReset(u32 actorAddr, u32 mask);
u32  Mp6Nat_MgActorColMapMaskGet(s32 no);
void Mp6Nat_MgActorColMapMaskSet(s32 no, u32 mask);
s32  Mp6Nat_MgActorColMapPolyGet(const void *p1, const void *p2, u32 mask, void *out);
s32  Mp6Nat_MgPlayerModeSet(u32 playerAddr, int mode);
void Mp6Nat_MgPlayerPadSet(u32 playerAddr, int sx, int sy, int down, int btn);
void Mp6Nat_MgPlayerDespawn(u32 playerAddr);
void Mp6Nat_MgPlayerSpawn(u32 playerAddr, const void *pos);
void Mp6Nat_MgPlayerAttrSet(u32 playerAddr, u32 attr);
void Mp6Nat_MgPlayerAttrReset(u32 playerAddr, u32 attr);

#ifdef __cplusplus
}
#endif

#endif
