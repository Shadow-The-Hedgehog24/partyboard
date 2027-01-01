#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode: Tunnel of Lava! (m766) as a Bowser Battle, one hero against Bowser.
 *
 * The hero has 30 seconds to stomp the Mechakoopa that hides the key and to leave with it. The ring of 16
 * Mechakoopas is Bowser's (Kyle 2026-12-15 11:56Z / 12:00Z):
 *  - before the start he picks which Mechakoopa hides the key, on the app (or stick left / right); nobody
 *    else sees it. MP7's random pick stays when he does not choose;
 *  - L / R (or stick left / right) turn the whole ring;
 *  - A: all Mechakoopas breathe fire (75 frames, 200 frames between);
 *  - Z, once: the stomped Mechakoopas come running back in from the doors (never the one with the key).
 * While no controller is synced to the app (BowserModePadSynced, asked every frame), MP7's own patterns play.
 *
 * Read from the recompiled code (m766_recomp.c):
 *  m766_f1_213C = the Mechakoopas, once a frame; mgr = its argument, game = mgr +0 (+8 mode, 4 = playing;
 *   +3920 play frame, +44 what the hero is doing (10 = picks up the key), +144 / +148 hero burnt / out,
 *   +152 the key was found).
 *  mgr: +12 MP7's pattern, +20 how far the ring is turned (480 = once around), +3328 which one has the key,
 *   +3332 the fire sound; Mechakoopas at +84 + i * 120: +4 state (10 walks in the ring, 40 stomped, 50 runs
 *   to its place from outside), +8 timer, +20 there, +48 arrived, +52 position, +104 breathe fire.
 * Hook in m766_recomp.c: m766_BowserRing at the start of m766_f1_213C; 1 = MP7's pattern is skipped. */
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


/* tuning (Kyle can change these after playtesting) */
#define M766_NUM 16
#define M766_TURN 2         /* ring speed at full stick / trigger (MP7: 1) */
#define M766_FIRE_TIME 75   /* MP7: 60-89 */
#define M766_FIRE_COOL 200  /* MP7: 240-359 */
#define M766_FIRE_FROM 120  /* no fire in the first two seconds, nor in the last two (MP7) */
#define M766_FIRE_TO 1680
#define M766_DOOR_X 550.0f

extern int Mp7HuAudFXPlay(int seId);
extern void m766_FXStop(s32 handle);

static s32 m766State; /* 0 not checked yet, 1 Bowser Mode, -1 MP7's game */
static s32 m766Pad;   /* the player had the ring last frame */
static s32 m766Fire;
static s32 m766Cool;
static s32 m766WaveUsed;
static s16 m766BothOld;
static s32 m766Pick;
static s32 m766StickOld;
static s32 m766LogT;

static void m766FireSet(u32 mgr, s32 on)
{
    s32 i;

    for (i = 0; i < M766_NUM; i++) {
        u32 k = mgr + 84 + i * 120;
        S32AT(k, 104) = (on && S32AT(k, 20) != 0 && S16AT(k, 4) == 10) ? 1 : 0;
    }
}

static void m766FireEnd(u32 mgr)
{
    m766Fire = 0;
    m766Cool = M766_FIRE_COOL;
    m766FireSet(mgr, 0);
    if (S32AT(mgr, 3332) >= 0) {
        m766_FXStop(S32AT(mgr, 3332));
        S32AT(mgr, 3332) = -1;
    }
}

/* the stomped ones run back in from the two doors, like MP7's own late arrivals (state 50) */
static s32 m766Wave(u32 mgr)
{
    s32 key = S16AT(mgr, 3328);
    s32 i, n = 0;

    for (i = 0; i < M766_NUM; i++) {
        u32 k = mgr + 84 + i * 120;
        if (i == key || S32AT(k, 20) != 0) {
            continue;
        }
        F32AT(k, 52) = (n & 1) ? M766_DOOR_X : -M766_DOOR_X;
        F32AT(k, 56) = 0.0f;
        F32AT(k, 60) = (f32)((n >> 1) & 3) * 50.0f - 75.0f;
        S32AT(k, 48) = 0;
        S32AT(k, 104) = 0;
        S16AT(k, 4) = 50;
        S32AT(k, 8) = 0;
        S32AT(k, 20) = 1;
        n++;
    }
    return n;
}

/* they walk in the ring (MP7's state 10); newcomers join when they have reached their place */
static void m766Join(u32 mgr, s32 all)
{
    s32 i;

    for (i = 0; i < M766_NUM; i++) {
        u32 k = mgr + 84 + i * 120;
        if (S32AT(k, 20) != 0 && ((all && S16AT(k, 4) < 40) || (S16AT(k, 4) == 50 && S32AT(k, 48) != 0))) {
            S16AT(k, 4) = 10;
            S32AT(k, 48) = 0;
        }
    }
}

/* QA4: the controller dropped: MP7's plain ring pattern (steps 0-2) goes on from where the ring stands */
static void m766Leave(u32 mgr)
{
    m766FireEnd(mgr);
    m766Join(mgr, 1);
    S16AT(mgr, 12) = 1;
    S32AT(mgr, 16) = 0;
    S16AT(mgr, 28) = (S32AT(mgr, 20) & 1) ? 1 : -1; /* the way round */
    S16AT(mgr, 36) = 2;                             /* fire: MP7's wait first */
    S32AT(mgr, 40) = 0;
    S32AT(mgr, 44) = M766_FIRE_COOL;
    BowserModeLiveInfo(3, 0);
}

s32 m766_BowserRing(u32 mgr)
{
    u32 game = U32AT(mgr, 0);
    s32 playing = S16AT(game, 8) == 4;
    s32 i, turn, alive, gone, canFire, canWave, key;
    s32 sx;
    u16 down;

    if (m766State == 0) {
        m766State = BowserModeMp7Take(766) ? 1 : -1;
        m766Pick = -1;
        OSReport("m766 bowser: %s\n", m766State > 0 && BowserModePadSynced() ? "Bowser plays the Mechakoopas" : "MP7 patterns");
    }
    if (m766State < 0) {
        return 0;
    }
    BowserModePadUpdate();
    down = bowserPadBtnDown;
    sx = bowserPadStkX;
    if (sx > -20 && sx < 20) {
        sx = 0;
    }
    if (!BowserModePadSynced()) {
        if (m766Pad && playing) {
            m766Leave(mgr);
            OSReport("m766 bowser: MP7 patterns\n");
        }
        if (playing) {
            m766Pad = 0;
            m766Join(mgr, 0); /* those he called back in */
        }
        return 0;
    }
    if (playing) {
        m766Pad = 1;
    }

    if (!playing) {
        if (m766Fire > 0) {
            m766FireEnd(mgr);
        }
        if (S32AT(game, 3920) == 0) {
            /* before the start: which one hides the key. The app sets slot 0, the stick steps through them */
            i = BowserModeLive(0, 255);
            if (i < M766_NUM && i != m766Pick) {
                m766Pick = i;
                S16AT(mgr, 3328) = (s16)i;
            }
            i = sx > 60 ? 1 : sx < -60 ? -1 : 0;
            if (i != 0 && m766StickOld == 0) {
                S16AT(mgr, 3328) = (s16)((S16AT(mgr, 3328) + i) & (M766_NUM - 1));
            }
            m766StickOld = i;
            BowserModeLiveInfo(0, S16AT(mgr, 3328));
            BowserModeLiveInfo(1, 255);
            BowserModeLiveInfo(2, 255);
            BowserModeLiveInfo(3, 4);
        }
        else {
            BowserModeLiveInfo(3, 0);
        }
        return 0;
    }

    alive = gone = 0;
    key = S16AT(mgr, 3328);
    for (i = 0; i < M766_NUM; i++) {
        u32 k = mgr + 84 + i * 120;
        if (S32AT(k, 20) == 0) {
            if (i != key) {
                gone++;
            }
            continue;
        }
        alive |= 1 << i;
    }
    m766Join(mgr, 1);
    /* a controller in the app has no Z in minigames (its right bumper is R): L and R together do the same */
    i = (bowserPadTrigL > 100 || (bowserPadBtn & PAD_TRIGGER_L)) && (bowserPadTrigR > 100 || (bowserPadBtn & PAD_TRIGGER_R));
    if (i && !m766BothOld) {
        down |= PAD_TRIGGER_Z;
    }
    m766BothOld = i;
    turn = 0;
    if (bowserPadTrigL > 60 || (bowserPadBtn & PAD_TRIGGER_L)) {
        turn -= M766_TURN;
    }
    if (bowserPadTrigR > 60 || (bowserPadBtn & PAD_TRIGGER_R)) {
        turn += M766_TURN;
    }
    if (turn == 0 && sx != 0) {
        turn = sx > 0 ? 1 : -1;
        if (sx > 60 || sx < -60) {
            turn *= M766_TURN;
        }
    }
    S32AT(mgr, 20) = (S32AT(mgr, 20) + turn + 480) % 480;

    /* fire: not while the hero picks up the key, nor once he is burnt (MP7) */
    i = S32AT(game, 3920) >= M766_FIRE_FROM && S32AT(game, 3920) < M766_FIRE_TO && S16AT(game, 144) == 0
        && S16AT(game, 44) != 10;
    if (m766Fire > 0) {
        m766FireSet(mgr, 1);
        if (--m766Fire == 0 || S32AT(game, 3920) >= 1770) {
            m766FireEnd(mgr);
        }
    }
    else if (m766Cool > 0) {
        m766Cool--;
    }
    canFire = i && m766Fire == 0 && m766Cool == 0 && alive != 0;
    if ((down & PAD_BUTTON_A) && canFire) {
        m766Fire = M766_FIRE_TIME;
        m766FireSet(mgr, 1);
        if (S32AT(mgr, 3332) < 0) {
            S32AT(mgr, 3332) = Mp7HuAudFXPlay(1776);
        }
        canFire = 0;
    }

    canWave = !m766WaveUsed && gone > 0;
    if ((down & PAD_TRIGGER_Z) && canWave) {
        m766WaveUsed = 1;
        canWave = 0;
        OSReport("m766 bowser: %d Mechakoopas come back\n", m766Wave(mgr));
    }

    BowserModeLiveInfo(0, key);
    BowserModeLiveInfo(1, alive & 0xFF);
    BowserModeLiveInfo(2, (alive >> 8) & 0xFF);
    BowserModeLiveInfo(3, (canFire ? 1 : 0) | (canWave ? 2 : 0) | (m766WaveUsed ? 8 : 0) | (S32AT(game, 152) ? 16 : 0));
    if (++m766LogT >= 120) {
        m766LogT = 0;
        OSReport("m766 bowser: frame %d ring %d alive %04x key %d fire %d/%d\n", S32AT(game, 3920), S32AT(mgr, 20),
            alive, key, m766Fire, m766Cool);
    }
    return 1;
}

#ifdef __cplusplus
}
#endif
