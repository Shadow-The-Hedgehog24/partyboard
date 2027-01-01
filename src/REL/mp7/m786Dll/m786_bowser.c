#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode: Bowser's Lovely Lift! (m786) as the MP7 finale, four heroes against Bowser.
 *
 * Kyle's plan (2026-12-15 12:14Z / 12:29Z):
 *  - all four heroes ride the lift together and hit the four number blocks; 200 floors up they win;
 *  - one hit and a hero is out, and one number block is switched off with him (its number is gone and it adds
 *    nothing). Whoever is left may hit any block that still turns. Everyone out: Bowser wins;
 *  - five minutes, then Bowser wins too (the last minute is shown on screen);
 *  - Bowser flies his own ship: left stick moves, A = fireballs, B = missiles, Z = Koopa Kid joins in for 20 s
 *    (20 s until he can come again), X = the big laser, only while Koopa Kid is there (as in MP7).
 * While no controller is synced to the app (BowserModePadSynced, asked every frame), MP7 plays Bowser; the four
 * heroes stay.
 *
 * MP7's game knows one hero, G = m786_s6 + 0x20: hero at +332..+415 (+0 MGPLAYER, +4 player, +6 character, +12
 * model, +16 motions, +24 has won, +28 out, +32 flies off (2, 3 = gone)), his 9 motions at +172, his CPU at
 * +3864..+4611. Each of our heroes has a copy of those three pieces; the one in G is "loaded". MP7's code runs
 * for each hero in turn (m786_BowserHeroExec), and before a shot looks for its target or for a hit, the hero
 * closest to it is loaded (m786_BowserNear), so everything else in the game stays as it is.
 *  G +2232 + i * 84 = number blocks (+4 number models, +64 state: 1 done, 2 turns, 3 was hit, +72 number, +76
 *   number before, +80 sound); +2600 the lift moves, +2604 floor, +2608 height (400 a floor), +2612 where it
 *   goes; +2700 the height gauge (sprite 1 = lift, 2 = after this turn).
 *  G +416 + i * 284 = ships (0 Bowser, 1 Koopa Kid): +20 state (0 not there, 1 waits, 2 flies about, 10 leaves),
 *   +24 step, +32 x, +232 leave timer, +252 direction, +256 speed.
 *  G +3816 = Bowser's plan: +0 state (0 none, 2 fireballs, 3 missiles, 4 laser), +4 step, +8 timer, +12 ships
 *   busy, +16 ships missing, +20 wait before the next, +36 / +40 / +44 a ship comes in (1, which, step).
 * The tower looks the same every 10 floors, so the second 100 floors are the first ones again: past floor 60
 * the lift is put 20 floors lower, five times (MP7's own code stops at 100). */
#include "dolphin.h"
#include "game/bowser_mode.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/sprite.h"
#include "game/chrman.h"
#include "mp7/actman.h"
#include "mp7/mgtimer.h"
#include "mp7/mp7charmap.h"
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
#define M786_LAPS 5             /* times 20 floors on top of MP7's 100 (5 = 200 floors) */
#define M786_TIME 18000         /* 5 minutes */
#define M786_SPEED 6.6f         /* Bowser's ship at full stick (MP7: 6.67) */
#define M786_COOL_FIRE 60       /* after an attack has ended */
#define M786_COOL_LASER 300
#define M786_KID_TIME 1200
#define M786_KID_COOL 1200

#define HERO_NUM 4
#define LAP_FLOORS 20
#define KID (416 + 284)
#define BRAIN 3816

typedef struct {
    s16 mot[9];
    u32 hero[84 / 4];
    u32 com[748 / 4];
    s32 here;
} M786HERO;

extern u32 MgSeqModeNext(void);
extern void m786_FXStop(s32 handle);
extern void m786_BwHeroExec(u32 g);   /* m786_recomp.c: MP7's m786_f1_CA08 (hero, once a frame) */
extern void m786_BwHeroCreate(u32 g); /* m786_recomp.c: MP7's m786_f1_C594 */

static M786HERO m786Hero[HERO_NUM];
static s32 m786Cur;    /* the hero in G */
static s32 m786On;     /* 0 not checked yet, 1 Bowser Mode's finale, -1 MP7's game */
static s32 m786Pad;    /* 1 = the Bowser player flies, looked at every frame (m786SeatFollow) */
static s32 m786Ended;
static s32 m786Laps;   /* 20-floor steps already put on top */
static s32 m786Frame;
static s32 m786Cool;
static s32 m786KidTime;
static s32 m786KidCool;
static s32 m786KidLeaves;
static u32 m786KidHide; /* which of his parts were hidden when he left */
static MGTIMER *m786Timer;

s32 m786_BowserOn(void)
{
    if (m786On == 0) {
        m786On = BowserModeMp7Take(786) ? 1 : -1;
        m786Pad = m786On > 0 && BowserModePadSynced();
        OSReport("m786 bowser: %s, %s\n", m786On > 0 ? "finale with four heroes" : "MP7 game",
            m786Pad ? "Bowser plays" : "MP7 Bowser");
    }
    return m786On > 0;
}

static void m786Copy(u32 *dst, u32 *src, s32 num)
{
    while (num-- > 0) {
        *dst++ = *src++;
    }
}

static void m786Save(u32 g)
{
    M786HERO *h = &m786Hero[m786Cur];
    s32 i;

    for (i = 0; i < 9; i++) {
        h->mot[i] = S16AT(g, 172 + i * 2);
    }
    memcpy(h->hero, PpcMemPtr(g + 332u, 84u), 84u);
    memcpy(h->com, PpcMemPtr(g + 3864u, 748u), 748u);
}

static void m786Load(u32 g, s32 no)
{
    M786HERO *h = &m786Hero[no];
    s32 i;

    if (no == m786Cur) {
        return;
    }
    m786Save(g);
    m786Cur = no;
    for (i = 0; i < 9; i++) {
        S16AT(g, 172 + i * 2) = h->mot[i];
    }
    memcpy(PpcMemPtr(g + 332u, 84u), h->hero, 84u);
    memcpy(PpcMemPtr(g + 3864u, 748u), h->com, 748u);
}

/* one hero's own numbers, wherever they are now */
static u32 m786Of(u32 g, s32 no)
{
    { static u32 s_[8]; if (no == m786Cur) return g + 332u; uint32_t a_ = PpcBufAddr(&s_[no & 7], 84u); memcpy(PpcMemPtr(a_, 84u), m786Hero[no].hero, 84u); return a_; }
}

static s32 m786Alive(u32 g, s32 no)
{
    return m786Hero[no].here && S32AT(m786Of(g, no), 28) == 0 && S32AT(m786Of(g, no), 32) == 0;
}

static s32 m786AliveNum(u32 g)
{
    s32 i, n = 0;

    for (i = 0; i < HERO_NUM; i++) {
        if (m786Alive(g, i)) {
            n++;
        }
    }
    return n;
}

static HuVecF *m786PosOf(u32 g, s32 no)
{
    return &(PpcEraPlayerToNative(U32AT(m786Of(g, no), 0)))->actor->pos;
}

/* load the living hero closest to pos (and box: to the box there, for the laser) */
static void m786NearLoad(u32 g, u32 pos, u32 box)
{
    f32 best = 1.0e10f;
    f32 d, sum, lo, hi, v;
    s32 i, k, no = -1;

    for (i = 0; i < HERO_NUM; i++) {
        f32 *p;
        if (!m786Alive(g, i)) {
            continue;
        }
        p = (f32 *)m786PosOf(g, i);
        sum = 0.0f;
        for (k = 0; k < 3; k++) {
            v = p[k];
            if (box != 0) {
                f32 bk0_ = F32AT(box, k * 4), bk1_ = F32AT(box, (k + 3) * 4);
                lo = bk0_ < bk1_ ? bk0_ : bk1_;
                hi = bk0_ < bk1_ ? bk1_ : bk0_;
                d = v < lo ? lo - v : v > hi ? v - hi : 0.0f;
            }
            else {
                d = v - F32AT(pos, k * 4);
            }
            sum += d * d;
        }
        if (sum < best) {
            best = sum;
            no = i;
        }
    }
    if (no >= 0) {
        m786Load(g, no);
    }
}

void m786_BowserNear(u32 g, u32 shot)
{
    if (m786On > 0 && !m786Ended) {
        m786NearLoad(g, shot + 24u, 0u);
    }
}

void m786_BowserNearBeam(u32 g, u32 beam)
{
    if (m786On > 0 && !m786Ended) {
        m786NearLoad(g, beam + 24u, S32AT(beam, 72) < 82 ? 0u : (beam + 76u));
    }
}

/* after MP7 made hero 1: the other three, side by side */
void m786_BowserHeroes(u32 g)
{
    PlayerConfig cfg, cfg7;
    HuVecF pos;
    s32 i;

    if (!m786_BowserOn()) {
        return;
    }
    m786Cur = 0;
    m786Ended = m786Laps = m786Frame = m786Cool = 0;
    m786KidTime = m786KidLeaves = 0;
    m786KidCool = M786_KID_COOL;
    m786Timer = NULL;
    cfg = GWPlayerCfg[0];
    cfg7 = Mp7GwPlayerCfg[0];
    m786Hero[0].here = 1;
    for (i = 0; i < HERO_NUM; i++) {
        MGPLAYER *player;
        if (i > 0) {
            m786Save(g);
            m786Cur = i;
            GWPlayerCfg[0] = GWPlayerCfg[i];
            Mp7GwPlayerCfg[0] = Mp7GwPlayerCfg[i];
            m786_BwHeroCreate(g);
            m786Hero[i].here = 1;
        }
        player = PpcEraPlayerToNative(U32AT(g, 332));
        player->playerNo = (s16)i;
        S16AT(g, 336) = (s16)i;
        pos.x = i * 110.0f - 165.0f;
        pos.y = 0.0f;
        pos.z = 400.0f;
        MgActorPosSet(player->actor, &pos);
        GWPlayerCfg[0] = cfg;
        Mp7GwPlayerCfg[0] = cfg7;
    }
    m786Load(g, 0);
}

/* the opening (mode 0: MP7's m786_f1_E33C, mode 1: m786_f1_274) for the heroes that are not loaded */
void m786_BowserOpening(u32 g, s32 frame, s32 mode)
{
    s32 i;

    if (m786On <= 0) {
        return;
    }
    frame = (s16)frame;
    for (i = 0; i < HERO_NUM; i++) {
        s16 chr;
        if (i == m786Cur || !m786Hero[i].here) {
            continue;
        }
        chr = Mp7ChrToEngine((s16)S16AT(m786Of(g, i), 6));
        if (mode == 0 && frame == 30) {
            CharMotionShiftSet(chr, m786Hero[i].mot[3], 0.0f, 8.0f, 0);
        }
        if (mode == 1 && frame == 0) {
            MgPlayerAttrReset(PpcEraPlayerToNative(U32AT(m786Of(g, i), 0)), 1);
        }
        if (mode == 1 && frame == 60) {
            CharMotionShiftSet(chr, m786Hero[i].mot[0], 0.0f, 16.0f, HU3D_MOTATTR_LOOP);
        }
    }
}

/* the game is over (MP7's m786_f1_4BC): everybody stops, a hero who is still there plays the end */
void m786_BowserEnd(u32 g)
{
    s32 i, no = -1;

    if (m786On <= 0) {
        return;
    }
    m786Ended = 1;
    for (i = 0; i < HERO_NUM; i++) {
        if (m786Alive(g, i)) {
            if (no < 0) {
                no = i;
            }
            MgPlayerAttrSet(PpcEraPlayerToNative(U32AT(m786Of(g, i), 0)), 1);
        }
    }
    if (no >= 0) {
        m786Load(g, no);
    }
    if (m786Timer != NULL) {
        MgTimerDispOff(m786Timer);
    }
    OSReport("m786 bowser: end at floor %d, hero %d, won %d\n", S32AT(g, 2604) + m786Laps * LAP_FLOORS, no,
        S32AT(g, 328));
}

/* number blocks: one is off for every hero who is out (its number disappears; a number that was hit before
 * still counts for this turn) */
static void m786BlocksOff(u32 g)
{
    static const s16 order[HERO_NUM] = { 3, 0, 2, 1 };
    s32 off = HERO_NUM - m786AliveNum(g);
    s32 i, k;

    for (i = 0; i < off && i < HERO_NUM - 1; i++) {
        u32 b = g + 2232 + order[i] * 84;
        if (S32AT(b, 64) != 2) {
            continue;
        }
        for (k = 0; k < 10; k++) {
            Hu3DModelAttrSet(S16AT(b, 4 + k * 2), HU3D_ATTR_DISPOFF);
        }
        S32AT(b, 64) = 1;
        S32AT(b, 72) = 0;
        S32AT(b, 76) = 0;
        if (S32AT(b, 80) != -1) {
            m786_FXStop(S32AT(b, 80));
            S32AT(b, 80) = -1;
        }
    }
}

/* the second 100 floors (see the top of this file) */
static void m786LapsAdd(u32 g)
{
    f32 down = LAP_FLOORS * 400.0f;

    if (m786Laps >= M786_LAPS || S32AT(g, 2600) == 0 || F32AT(g, 2608) < 24000.0f) {
        return;
    }
    m786Laps++;
    F32AT(g, 2608) -= down;
    F32AT(g, 2612) -= down;
    F32AT(g, 2716) -= down;
    F32AT(g, 2720) -= down;
    S32AT(g, 2604) = (s32)(F32AT(g, 2608) / 400.0f);
}

/* the gauge at the left shows the whole way, not MP7's 100 floors */
static void m786Gauge(u32 g)
{
    f32 done = m786Laps * LAP_FLOORS * 400.0f;
    f32 scale = 350.0f / ((100 + M786_LAPS * LAP_FLOORS) * 400.0f);
    f32 next = F32AT(g, 2720) > F32AT(g, 2716) ? F32AT(g, 2720) : F32AT(g, 2716);

    HuSprPosSet(S16AT(g, 2700), 1, 41.0f, 420.0f - scale * (done + F32AT(g, 2608)));
    if (S32AT(g, 2712) != 0) {
        HuSprPosSet(S16AT(g, 2700), 2, 41.0f, 420.0f - scale * (done + next));
    }
}

static void m786KidExec(u32 g)
{
    u32 kid = g + KID;
    u32 br = g + BRAIN;
    s32 i;

    if (m786KidLeaves) {
        if (S32AT(kid, 20) == 10 && S32AT(kid, 24) != 0) {
            S32AT(kid, 20) = 0;
            S32AT(kid, 24) = 0;
            m786KidLeaves = 0;
            m786KidCool = M786_KID_COOL;
        }
        return;
    }
    if (S32AT(kid, 20) == 0) {
        if (m786KidCool > 0 && S32AT(br, 36) != 1) {
            m786KidCool--;
        }
        m786KidTime = 0;
        return;
    }
    if (S32AT(br, 36) == 1) {
        /* he comes back in the shape he left in */
        if (S32AT(kid, 20) == 8 && S32AT(kid, 24) == 1 && S32AT(kid, 228) == 1) {
            for (i = 2; i < 4; i++) {
                if (m786KidHide != 0 && !(m786KidHide & (1 << i))) {
                    Hu3DModelAttrReset(S16AT(kid, 4 + i * 2), HU3D_ATTR_DISPOFF);
                }
            }
        }
        return;
    }
    if (!m786Pad) {
        return; /* MP7's Bowser keeps him for as long as MP7 does */
    }
    m786KidTime++;
    if (m786KidTime >= M786_KID_TIME && S32AT(br, 0) == 0 && (S32AT(kid, 20) == 2 || S32AT(kid, 20) == 1)) {
        m786KidHide = 0x100;
        for (i = 0; i < 4; i++) {
            if (Hu3DData[S16AT(kid, 4 + i * 2)].attr & HU3D_ATTR_DISPOFF) {
                m786KidHide |= 1 << i;
            }
        }
        S32AT(kid, 232) = 0;
        S32AT(kid, 24) = 0;
        S32AT(kid, 20) = 10;
        m786KidLeaves = 1;
    }
}

/* QA4: the controller drops: MP7's own Bowser flies on from where the ship is. It comes back: the player has him again */
static void m786SeatFollow(u32 g)
{
    s32 pad = BowserModePadSynced();
    u32 br = g + BRAIN;

    if (pad == m786Pad) {
        return;
    }
    m786Pad = pad;
    if (!pad) {
        S32AT(br, 8) = 0;
        S32AT(br, 20) = 90 + m786Frame % 90; /* MP7's wait before an attack: 90-179 frames */
        if (S32AT(br, 36) == 2) {
            S32AT(br, 36) = 0; /* MP7 may call Koopa Kid (floor 50) again */
            S32AT(br, 44) = 0;
        }
        BowserModeLiveInfo(3, 0);
    }
    OSReport("m786 bowser: %s\n", pad ? "the player has Bowser" : "MP7 plays Bowser");
}

/* Bowser's ship and his attacks */
static void m786Bowser(u32 g)
{
    u32 ship = g + 416;
    u32 br = g + BRAIN;
    s32 sx = bowserPadStkX;
    s32 ready, kidReady, kidHere;
    u16 down = bowserPadBtnDown;

    if (sx > -12 && sx < 12) {
        sx = 0;
    }
    if (sx > 72) {
        sx = 72;
    }
    if (sx < -72) {
        sx = -72;
    }
    if (S32AT(ship, 20) == 2 && S32AT(ship, 24) == 0) {
        /* m786_f1_429C adds 0.22 to the speed, then moves; at +-400 it turns the ship round */
        if (sx == 0) {
            S32AT(ship, 252) = -S32AT(ship, 252);
            F32AT(ship, 256) = 0.0f;
        }
        else {
            S32AT(ship, 252) = sx > 0 ? 1 : -1;
            F32AT(ship, 256) = M786_SPEED * (sx > 0 ? sx : -sx) / 72.0f;
            if ((sx > 0 && F32AT(ship, 32) > 390.0f) || (sx < 0 && F32AT(ship, 32) < -390.0f)) {
                F32AT(ship, 256) = 0.0f;
            }
        }
    }

    /* MP7 never picks an attack itself, nor calls Koopa Kid at floor 50 */
    if (S32AT(br, 0) == 0) {
        S32AT(br, 8) = 0;
        S32AT(br, 20) = 100000;
        if (m786Cool > 0) {
            m786Cool--;
        }
    }
    if (S32AT(br, 36) == 0) {
        S32AT(br, 36) = 2;
        S32AT(br, 44) = 5;
    }
    kidHere = S32AT(g + KID, 20) != 0 && !m786KidLeaves && S32AT(br, 36) != 1;
    ready = S32AT(br, 0) == 0 && m786Cool == 0 && S32AT(br, 36) != 1 && S32AT(ship, 20) == 2;
    kidReady = S32AT(g + KID, 20) == 0 && m786KidCool == 0 && S32AT(br, 0) == 0 && S32AT(br, 36) != 1;
    if (ready && (down & (PAD_BUTTON_A | PAD_BUTTON_B))) {
        S32AT(br, 0) = (down & PAD_BUTTON_A) ? 2 : 3;
        S32AT(br, 4) = 0;
        m786Cool = M786_COOL_FIRE;
        ready = 0;
    }
    else if (ready && kidHere && (down & PAD_BUTTON_X)) {
        S32AT(br, 0) = 4;
        S32AT(br, 4) = 0;
        m786Cool = M786_COOL_LASER;
        ready = 0;
    }
    else if (kidReady && ((down & (PAD_TRIGGER_Z | PAD_TRIGGER_L | PAD_TRIGGER_R)) || bowserPadTrigL > 100 || bowserPadTrigR > 100)) {
        /* L and R too: a controller in the app has no Z in minigames (its right bumper is R) */
        S32AT(br, 36) = 1;
        S32AT(br, 40) = 1;
        S32AT(br, 44) = 0;
        kidReady = 0;
    }
    BowserModeLiveInfo(3, (ready ? 1 : 0) | (ready && kidHere ? 2 : 0) | (kidReady ? 4 : 0) | (kidHere ? 8 : 0));
}

/* once a frame while the game runs, before anything moves (m786_f1_3F4) */
void m786_BowserPlay(u32 g)
{
    s32 i, mask = 0, left;

    if (m786On <= 0 || m786Ended) {
        return;
    }
    for (i = 0; i < HERO_NUM; i++) {
        if (m786Alive(g, i)) {
            mask |= 1 << i;
        }
    }
    if (mask != 0 && !m786Alive(g, m786Cur)) {
        m786NearLoad(g, g + 416u + 32u, 0u);
    }
    m786Frame++;
    left = M786_TIME - m786Frame;
    if (left == 3600) {
        m786Timer = MgTimerCreate(0);
        if (m786Timer != NULL) {
            MgTimerParamSet(m786Timer, 3600, 0, 0);
            MgTimerPosSet(m786Timer, 525.0f, 64.0f);
            MgTimerModeOnSet(m786Timer, MGTIMER_OFFTYPE_FADEOUT);
            MgTimerDispOn(m786Timer);
        }
    }
    if (left == 0) {
        OSReport("m786 bowser: time is up\n");
        MgSeqModeNext();
    }
    m786BlocksOff(g);
    m786LapsAdd(g);
    BowserModePadUpdate();
    m786SeatFollow(g);
    if (m786Pad) {
        m786Bowser(g);
    }
    m786KidExec(g);
    BowserModeLiveInfo(0, S32AT(g, 2604) + m786Laps * LAP_FLOORS);
    BowserModeLiveInfo(1, mask);
    BowserModeLiveInfo(2, left > 0 ? left / 120 : 0);
    if (m786Frame % 300 == 0) {
        OSReport("m786 bowser: floor %d+%d heroes %x ship %d/%d x %d plan %d/%d kid %d t %d c %d\n", S32AT(g, 2604),
            m786Laps * LAP_FLOORS, mask, S32AT(g, 436), S32AT(g, 440), (s32)F32AT(g, 448), S32AT(g, BRAIN),
            S32AT(g, BRAIN + 4), S32AT(g + KID, 20), m786KidTime, m786KidCool);
    }
}

/* in place of MP7's hero step (m786_f1_CA08): every hero */
void m786_BowserHeroExec(u32 g)
{
    s32 i, was;

    if (m786On <= 0) {
        m786_BwHeroExec(g);
        return;
    }
    was = m786Cur;
    for (i = 0; i < HERO_NUM; i++) {
        s32 no = (was + 1 + i) & (HERO_NUM - 1); /* the one that was loaded comes last and stays */
        if (!m786Hero[no].here) {
            continue;
        }
        m786Load(g, no);
        if (S32AT(g, 360) != 0 && m786Hero[no].here == 1) {
            m786Hero[no].here = 2;
            BowserModeHeroOut(no);
            OSReport("m786 bowser: hero %d is out\n", no);
        }
        m786_BwHeroExec(g);
    }
    m786Gauge(g);
}

#ifdef __cplusplus
}
#endif
