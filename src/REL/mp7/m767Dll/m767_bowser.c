#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode: Treasure Dome! (m767) as a Bowser Battle, one hero against Bowser.
 *
 * Five keys fall one after the other; each fits only one of the closed chests, and a wrong try costs the hero
 * time. Bowser (Kyle 2026-12-15 11:56Z / 12:00Z):
 *  - picks which chest the key fits, for every key, until the hero has picked that key up: on the app, or
 *    stick left / right to a chest and A. Nobody else sees it. MP7's random chest stays when he does not choose;
 *  - shakes any closed chest to fool the hero, as often as he likes: on the app, or B on the chosen chest. A
 *    chest the hero is right in front of does not shake, so shaking never keeps him from opening it.
 * While no controller is synced to the app (BowserModePadSynced, asked every frame), it is MP7's game.
 *
 * Read from the recompiled code (m767_recomp.c):
 *  m767_f1_1FEC = keys and chests, once a frame; grp = its argument, game = grp +0 (+8 mode, 4 = playing,
 *   +932 play frame; hero at +40: +4 state (0 free, 10-13 picks up a key, 20 and up at a chest), +164
 *   position, +216 carries a key).
 *  grp: key at +28 (+4 state, +8 which key this is, 0-4), chests at +76 + i * 52: +4 state (0 gone / opened,
 *   20 closed, 30 shakes, 40 opens), +6 timer, +20 position, +48 the key that fits.
 * Hook in m767_recomp.c: m767_BowserChests at the start of m767_f1_1FEC. */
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

#define CHEST(g, i) ((g) + 76 + (i) * 52)

#define M767_NUM 5
#define M767_SHAKE_COOL 45  /* a shake itself is 30 frames */
#define M767_NEAR 170.0f    /* the hero is at this chest */

static s32 m767State; /* 0 not checked yet, 1 Bowser Mode, -1 MP7's game */
static s32 m767Cursor;
static s32 m767Cool;
static s32 m767StickOld;
static s32 m767PickSeen;
static s32 m767ShakeSeen;
static s32 m767LogT;

static s32 m767Closed(u32 grp, s32 i)
{
    s32 st = S16AT(CHEST(grp, i), 4);
    return st == 20 || st == 30;
}

static s32 m767KeyChest(u32 grp)
{
    s32 key = S16AT(grp + 28, 8);
    s32 i;

    for (i = 0; i < M767_NUM; i++) {
        if (m767Closed(grp, i) && S16AT(CHEST(grp, i), 48) == key) {
            return i;
        }
    }
    return -1;
}

/* the chosen chest takes the key that falls now; the chest that had it gets the other one's number */
static void m767Pick(u32 grp, s32 to)
{
    s32 from = m767KeyChest(grp);
    s16 no;

    if (from < 0 || from == to || !m767Closed(grp, to)) {
        return;
    }
    no = S16AT(CHEST(grp, from), 48);
    S16AT(CHEST(grp, from), 48) = S16AT(CHEST(grp, to), 48);
    S16AT(CHEST(grp, to), 48) = no;
    OSReport("m767 bowser: key %d fits chest %d now\n", no, to);
}

static s32 m767HeroAt(u32 game, u32 grp, s32 i)
{
    u32 hero = game + 40;
    f32 dx = F32AT(hero, 164) - F32AT(CHEST(grp, i), 20);
    f32 dz = F32AT(hero, 172) - F32AT(CHEST(grp, i), 28);

    return dx * dx + dz * dz < M767_NEAR * M767_NEAR;
}

static void m767Shake(u32 game, u32 grp, s32 i)
{
    if (m767Cool > 0 || S16AT(CHEST(grp, i), 4) != 20 || m767HeroAt(game, grp, i)) {
        return;
    }
    S16AT(CHEST(grp, i), 6) = 0;
    S16AT(CHEST(grp, i), 4) = 30;
    m767Cool = M767_SHAKE_COOL;
}

void m767_BowserChests(u32 grp)
{
    u32 game = U32AT(grp, 0);
    s32 playing = S16AT(game, 8) == 4;
    s32 i, step, closed, canPick, v, no;
    s32 sx;

    if (m767State == 0) {
        m767State = BowserModeMp7Take(767) ? 1 : -1;
        m767PickSeen = m767ShakeSeen = 255;
        OSReport("m767 bowser: %s\n", m767State > 0 && BowserModePadSynced() ? "Bowser plays the chests" : "MP7 chests");
    }
    if (m767State < 0) {
        return;
    }
    BowserModePadUpdate();
    if (!playing || !BowserModePadSynced()) {
        /* QA4: no controller (any more): MP7's chests, and no pick from before waits for the player's return */
        m767PickSeen = BowserModeLive(0, 255);
        m767ShakeSeen = BowserModeLive(1, 255);
        BowserModeLiveInfo(3, 0);
        return;
    }
    if (m767Cool > 0) {
        m767Cool--;
    }
    closed = 0;
    for (i = 0; i < M767_NUM; i++) {
        if (m767Closed(grp, i)) {
            closed |= 1 << i;
        }
    }
    canPick = S32AT(game + 40, 216) == 0 && S16AT(game + 40, 4) < 10 && m767KeyChest(grp) >= 0;

    /* the stick steps through the closed chests (back row left to right, then the front row) */
    sx = bowserPadStkX;
    step = sx > 50 ? 1 : sx < -50 ? -1 : 0;
    if (closed != 0) {
        if ((step != 0 && m767StickOld == 0) || !(closed & (1 << m767Cursor))) {
            i = step != 0 ? step : 1;
            do {
                m767Cursor = (m767Cursor + i + M767_NUM) % M767_NUM;
            } while (!(closed & (1 << m767Cursor)));
        }
        if ((bowserPadBtnDown & PAD_BUTTON_A) && canPick) {
            m767Pick(grp, m767Cursor);
        }
        if (bowserPadBtnDown & PAD_BUTTON_B) {
            m767Shake(game, grp, m767Cursor);
        }
    }
    m767StickOld = step;

    /* the app: slot 0 / 1 = chest + 8 * a count that goes up with every tap (so the same chest works twice) */
    v = BowserModeLive(0, 255);
    if (v != m767PickSeen) {
        m767PickSeen = v;
        no = v & 7;
        if (v != 255 && no < M767_NUM && canPick) {
            m767Pick(grp, no);
        }
    }
    v = BowserModeLive(1, 255);
    if (v != m767ShakeSeen) {
        m767ShakeSeen = v;
        no = v & 7;
        if (v != 255 && no < M767_NUM) {
            m767Shake(game, grp, no);
        }
    }

    i = m767KeyChest(grp);
    BowserModeLiveInfo(0, i >= 0 ? i : 255);
    BowserModeLiveInfo(1, closed);
    BowserModeLiveInfo(2, m767Cursor);
    BowserModeLiveInfo(3, 1 | (canPick ? 2 : 0) | (m767Cool == 0 ? 4 : 0) | ((S16AT(grp + 28, 8) & 7) << 4));
    if (++m767LogT >= 120) {
        m767LogT = 0;
        OSReport("m767 bowser: frame %d key %d chest %d closed %02x pick %d hero %d\n", S32AT(game, 932),
            S16AT(grp + 28, 8), i, closed, canPick, S16AT(game + 40, 4));
    }
}

#ifdef __cplusplus
}
#endif
