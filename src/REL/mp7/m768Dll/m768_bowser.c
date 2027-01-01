#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode: Slot-O-Whirl! (m768) as a Bowser Battle, one hero against Bowser.
 *
 * The hero stops the three reels one after the other on the right face within 30 seconds. Bowser:
 *  - left stick left / right: the reel that spins now turns slower / faster;
 *  - A: a jolt, the reel skips one face ahead (3 s between). Never once the hero has hit the reel: from then
 *    on it comes to rest as in MP7, so what he hit is what he gets.
 * While no controller is synced to the app (BowserModePadSynced, asked every frame), the reels spin as in MP7.
 *
 * Read from the recompiled code (m768_recomp.c):
 *  m768_f1_96C4 = the slot machine, once a frame; slot = its argument, game = slot +0 (+8 mode, 4 = playing,
 *   +712 play frame). Reels i = 0-2: state s16 at +12 + 2 i (20 speeds up, 40 spins, 60 hit and slowing,
 *   80 wrong face, 100-103 right face), position s32 at +32 + 4 i (100 a frame; a turn is 30 / 20 / 10
 *   frames, four faces a turn, the last one is right), speed f32 at +76 + 4 i.
 * Hook in m768_recomp.c: m768_BowserReels at L_9EA4, before the reels move (m768_f1_9FA0). */
#include "dolphin.h"
#include "game/bowser_mode.h"
#include "port/ppc_thunks.h"
struct MgPlayer_s; struct MgActor_s; struct MgScore_s;
extern struct MgPlayer_s *PpcEraPlayerToNative(uint32_t addr);
extern uint32_t           PpcEraPlayerFromNative(struct MgPlayer_s *p);
extern struct MgActor_s  *PpcEraActorToNative(uint32_t addr);
extern uint32_t           PpcEraActorFromNative(struct MgActor_s *a);
extern struct MgScore_s  *PpcEraScoreToNative(uint32_t addr);
extern uint32_t           PpcEraScoreFromNative(struct MgScore_s *s);
#ifdef __cplusplus
#define S32AT(p, o) (PpcBeS32{ PpcChkAddr((p), (int32_t)(o)) })
#define U32AT(p, o) (PpcBeU32{ PpcChkAddr((p), (int32_t)(o)) })
#define S16AT(p, o) (PpcBeS16{ PpcChkAddr((p), (int32_t)(o)) })
#define U16AT(p, o) (PpcBeU16{ PpcChkAddr((p), (int32_t)(o)) })
#define U8AT(p, o)  (PpcBeU8{  PpcChkAddr((p), (int32_t)(o)) })
#define S8AT(p, o)  (PpcBeS8{  PpcChkAddr((p), (int32_t)(o)) })
#define F32AT(p, o) (PpcBeF32{ PpcChkAddr((p), (int32_t)(o)) })
#define VECAT(p, o) (PpcBeVec{ PpcChkAddr((p), (int32_t)(o)) })
#endif


#define M768_SLOWER 35      /* percent slower at full stick left */
#define M768_FASTER 45      /* percent faster at full stick right */
#define M768_JOLT_COOL 180

extern int Mp7HuAudFXPlay(int seId);

static s32 m768State; /* 0 not checked yet, 1 Bowser Mode, -1 MP7's game */
static s32 m768Cool;
static s32 m768LogT;

void m768_BowserReels(u32 slot)
{
    static const s16 turn[3] = { 3000, 2000, 1000 };
    u32 game = U32AT(slot, 0);
    s32 i, reel, locked, add, canJolt, sx;

    if (m768State == 0) {
        m768State = BowserModeMp7Take(768) ? 1 : -1;
        OSReport("m768 bowser: %s\n", m768State > 0 && BowserModePadSynced() ? "Bowser turns the reels" : "MP7 reels");
    }
    if (m768State < 0) {
        return;
    }
    BowserModePadUpdate();
    if (S16AT(game, 8) != 4 || !BowserModePadSynced()) { /* QA4: no controller (any more): the reels turn by themselves */
        BowserModeLiveInfo(3, 0);
        return;
    }
    if (m768Cool > 0) {
        m768Cool--;
    }
    sx = bowserPadStkX;
    if (sx > -15 && sx < 15) {
        sx = 0;
    }
    if (sx > 72) {
        sx = 72;
    }
    if (sx < -72) {
        sx = -72;
    }
    locked = 0;
    reel = -1;
    for (i = 0; i < 3; i++) {
        if (S16AT(slot, 12 + i * 2) >= 100) {
            locked++;
        }
        else if (reel < 0) {
            reel = i;
        }
    }
    canJolt = 0;
    if (reel >= 0 && S16AT(slot, 12 + reel * 2) == 40) {
        add = sx > 0 ? sx * M768_FASTER / 72 : sx * M768_SLOWER / 72;
        canJolt = m768Cool == 0;
        if ((bowserPadBtnDown & PAD_BUTTON_A) && canJolt) {
            add += turn[reel] / 4;
            m768Cool = M768_JOLT_COOL;
            canJolt = 0;
            Mp7HuAudFXPlay(1794);
        }
        S32AT(slot, 32 + reel * 4) = (S32AT(slot, 32 + reel * 4) + add + turn[reel]) % turn[reel];
    }
    BowserModeLiveInfo(0, reel >= 0 ? reel : 3);
    BowserModeLiveInfo(1, locked);
    BowserModeLiveInfo(2, (m768Cool + 59) / 60);
    BowserModeLiveInfo(3, 1 | (canJolt ? 2 : 0) | (reel >= 0 && S16AT(slot, 12 + reel * 2) >= 60 ? 4 : 0));
    if (++m768LogT >= 120) {
        m768LogT = 0;
        OSReport("m768 bowser: frame %d reel %d state %d pos %d stick %d cool %d\n", S32AT(game, 712), reel,
            reel >= 0 ? S16AT(slot, 12 + reel * 2) : -1, reel >= 0 ? S32AT(slot, 32 + reel * 4) : -1, sx, m768Cool);
    }
}

#ifdef __cplusplus
}
#endif
