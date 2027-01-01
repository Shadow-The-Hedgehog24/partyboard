#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15/16): Funderwall! (m764) with Bowser at the controls.
 *
 * The heroes climb the wall as in Mario Party 7. The three Koopa Kids on their hovercrafts are Bowser's:
 *  - left stick moves the LEFT Kid's cursor on the wall, left trigger (or L) fires its flamethrower;
 *  - right stick moves the RIGHT Kid's cursor, right trigger (or R) fires;
 *  - the MIDDLE Kid copies his brothers: half a second after one of them fires, he fires at the same spot,
 *    moved up or down toward the side of the wall more heroes can still escape to (the computer picks);
 *  - Z (or both triggers together, for pads whose right bumper is R in minigames): all three Kids line up one
 *    above the other and fire together (5 second cooldown).
 * A burst lasts as long as MP7's own (game +44, 90 frames); a Kid can fire again 0.5 s after his burst ends.
 * While no controller is synced to the app (BowserModePadSynced, asked every frame), MP7's own script plays the
 * Kids.
 *
 * Read from the recompiled code (m764_recomp.c):
 *  m764_f1_1EBC = the Kids' script, once a frame; controller struct = its r31, Kids at +56 + i * 356.
 *  m764_f1_8388 = one Kid's update: state (+4) 0-6 runs a script move, anything else none; the hovercraft
 *  (+20) chases the target (+44) (+56 = 0: at most +72 units a frame), turns to face the aim point (+60, on the
 *  wall at z 0) at +80 a frame, casts a ray to put the cursor model (+312, position +316) on the wall; while
 *  +88 (fire) and +104 (burst timer, set on +88's rising edge by m764_f1_B0DC) are on, the flame burns the
 *  heroes near the cursor. Game struct = controller +0: +8 mode (4 = playing), +24 the wall height in view,
 *  +44 burst length, heroes at +40 + i * 184 (+108 = he fell, +112 = he made it, +52 position).
 * Hooks in m764_recomp.c: m764_BowserKids at L_2728 (after the script, before the Kids' updates) and
 * m764_BowserKidsPost after the updates (keeps Bowser's cursors on screen between bursts). */
#include "dolphin.h"
#include "game/bowser_mode.h"
#include "../m757Dll/bowser_out.h"
#include "game/hu3d.h"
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

#define KID_SIZE 356
#define KID_BASE 56
#define KIDF(p, o) F32AT(p, o)
#define KIDW(p, o) S32AT(p, o)
#define KIDH(p, o) S16AT(p, o)

/* tuning (Kyle can change these after playtesting) */
#define M764_CURSOR_SPEED 14.0f   /* wall units a frame at full stick */
#define M764_CURSOR_X 620.0f      /* cursor reach left/right of the wall's middle */
#define M764_VIEW_LOW -750.0f     /* cursor reach below / above the game's view height (game +24) */
#define M764_VIEW_HIGH 350.0f
#define M764_KID_X_SCALE 1.5f     /* the hovercraft sits this far out from its cursor's x */
#define M764_KID_Z -900.0f
#define M764_KID_SPEED 24.0f
#define M764_REFIRE 30            /* frames after a burst before the Kid fires again */
#define M764_COPY_DELAY 30        /* middle Kid: 0.5 s after his brother */
#define M764_COPY_OFFSET 300.0f   /* middle Kid: this far above or below his brother's spot */
#define M764_TRIPLE_COOLDOWN 300  /* Z: 5 s */
#define M764_TRIPLE_GAP 330.0f    /* Z: the three cursors this far apart, one above the other */

static s32 m764BowserState; /* 0 not checked yet, 1 Bowser Mode, -1 MP7's game */
static s32 m764Pad;          /* the player has the Kids */
static s32 m764PlayT;        /* frames played, for the script's place when it takes over */
static f32 m764Cur[3][2];    /* each Kid's cursor on the wall (x, y) */
static s32 m764Cool[3];      /* frames until a Kid may fire again */
static s32 m764Burst[3];     /* 1 while a Kid's burst is on */
static s32 m764CopyT;        /* middle Kid: frames until he copies, 0 = nothing waiting */
static f32 m764CopyAt[2];
static s32 m764TripleCool;
static s32 m764Triple;       /* frames left of a Z attack's line-up, 0 = none */
static s32 m764Line;         /* 1 from Z until the three bursts are over: the left stick moves the whole line */
static u16 m764PrevBtn;
static u8 m764PrevTrig[2];
static s32 m764LogT;
static s32 m764Pend[2];      /* frames a trigger press waits for the other one (both together = Z's attack) */
#define M764_BOTH_WINDOW 5

static f32 m764Clamp(f32 v, f32 lo, f32 hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

/* a stick (-72..72) as cursor speed; a stick at rest (drift) moves nothing */
static f32 m764Stick(s32 v)
{
    if (v > -8 && v < 8) {
        return 0.0f;
    }
    return M764_CURSOR_SPEED * m764Clamp(v / 72.0f, -1.0f, 1.0f);
}

/* 1 while Bowser plays the Kids */
static s32 m764BowserOn(void)
{
    if (m764BowserState == 0) {
        m764BowserState = BowserModeMp7Take(764) ? 1 : -1;
        OSReport("m764 bowser: %s\n", m764BowserState > 0 && BowserModePadSynced() ? "Bowser plays the Koopa Kids" : "MP7 script");
    }
    return m764BowserState > 0 && BowserModePadSynced(); /* QA4: may drop and come back */
}

/* the middle Kid copies: up or down from his brother's spot, toward the side with more room (fewer burning
 * cursors and more of the view left), kept in view */
static void m764CopyPick(f32 x, f32 y, f32 viewY, f32 *outY)
{
    f32 lo = viewY + M764_VIEW_LOW;
    f32 hi = viewY + M764_VIEW_HIGH;
    f32 up = y + M764_COPY_OFFSET;
    f32 down = y - M764_COPY_OFFSET;
    f32 roomUp = hi - y;
    f32 roomDown = y - lo;
    s32 i;

    for (i = 0; i < 3; i += 2) {
        if (m764Burst[i]) {
            /* a brother already burning near one side takes that side's room */
            if (m764Cur[i][1] > y) {
                roomUp -= M764_COPY_OFFSET;
            }
            else {
                roomDown -= M764_COPY_OFFSET;
            }
        }
    }
    (void)x;
    *outY = m764Clamp(roomUp >= roomDown ? up : down, lo, hi);
}

static void m764KidAim(u32 kid, s32 i, f32 viewY)
{
    f32 x = m764Cur[i][0];
    f32 y = m764Cur[i][1];

    KIDH(kid, 4) = 7; /* no script move (m764_f1_8388 runs states 0-6 only) */
    KIDH(kid, 56) = 0;
    KIDF(kid, 72) = M764_KID_SPEED;
    KIDF(kid, 80) = 0.15f;
    KIDF(kid, 44) = m764Clamp(x * M764_KID_X_SCALE, -1000.0f, 1000.0f);
    KIDF(kid, 48) = y; /* level with the cursor: the flame goes straight at the wall */
    KIDF(kid, 52) = M764_KID_Z;
    KIDF(kid, 60) = x;
    KIDF(kid, 64) = y;
    KIDF(kid, 68) = 0.0f;
    (void)viewY;
}

static void m764KidFire(u32 kid, s32 i, s32 want)
{
    if (m764Cool[i] > 0) {
        m764Cool[i]--;
    }
    if (m764Burst[i]) {
        if (KIDW(kid, 92) && KIDW(kid, 104) == 0) {
            /* the burst is over */
            m764Burst[i] = 0;
            m764Cool[i] = M764_REFIRE;
            KIDW(kid, 88) = 0;
        }
        else {
            KIDW(kid, 88) = 1;
        }
        return;
    }
    KIDW(kid, 88) = 0;
    if (want && m764Cool[i] == 0 && KIDW(kid, 92) == 0 && KIDW(kid, 104) == 0) {
        KIDW(kid, 88) = 1; /* rising edge: m764_f1_B0DC starts a burst of game +44 frames */
        m764Burst[i] = 1;
    }
}

/* who is out first pays Loser's Penalty, also while MP7's own Kids play. Heroes: game + 40 + i * 184, +108 = he is out */
static void m764FirstOut(u32 game)
{
    s32 i, out = 0;

    if (!BowserModeMp7On(764) || S16AT(game + 8, 0) != 4) {
        return;
    }
    for (i = 0; i < 4; i++) {
        out |= (S32AT(game + 40 + i * 184 + 108, 0) != 0) << i;
    }
    boOut(out);
}

/* QA4: the Kids' cursors start from where the Kids are */
static void m764CurTake(u32 ctrl)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        u32 kid = ctrl + KID_BASE + i * KID_SIZE;
        m764Cur[i][0] = KIDF(kid, 20) / M764_KID_X_SCALE;
        m764Cur[i][1] = KIDF(kid, 24);
        m764Burst[i] = 0;
        m764Cool[i] = 0;
    }
}

/* QA4: the controller dropped or came back while the heroes climb. MP7's script (controller +12 step, +16 its frames)
 * waits in step 1 as long as the player has the Kids. When he drops, it goes on at the step it would be in by now
 * (from = that step's first frame), with that step's move for the Kids (+4) and burst length (controller +44). */
static void m764SeatFollow(u32 ctrl, s32 pad)
{
    static const s16 from[9] = { 0, 0, 380, 500, 1200, 1560, 2210, 2550, 3600 };
    static const s16 move[9] = { 1, 1, 0, 2, 4, 2, 5, 3, 6 };
    static const s16 burst[9] = { 90, 90, 90, 60, 150, 90, 150, 100, 100 };
    s32 i, step;

    if (pad == m764Pad) {
        return;
    }
    m764Pad = pad;
    OSReport("m764 bowser: %s at %d\n", pad ? "the player has the Kids" : "MP7 script", m764PlayT);
    if (pad) {
        KIDH(ctrl, 12) = 1;
        KIDW(ctrl, 16) = 1000;
        KIDW(ctrl, 44) = 90;
        m764CurTake(ctrl);
        m764CopyT = m764Triple = m764Line = 0;
        m764Pend[0] = m764Pend[1] = 0;
        return;
    }
    for (step = 1; step < 8 && m764PlayT >= from[step + 1]; step++) {
    }
    KIDH(ctrl, 12) = (s16)step;
    KIDW(ctrl, 16) = m764PlayT - from[step];
    KIDW(ctrl, 44) = burst[step];
    for (i = 0; i < 3; i++) {
        u32 kid = ctrl + KID_BASE + i * KID_SIZE;
        KIDH(kid, 4) = move[step]; /* started as m764_f1_1EBC does */
        KIDW(kid, 8) = 0;
        KIDH(kid, 6) = 0;
        KIDW(kid, 12) = 0;
        KIDF(kid, 76) = 0.0f;
        KIDW(kid, 88) = 0;
    }
}

void m764_BowserKids(u32 ctrl)
{
    u32 game = U32AT(ctrl, 0);
    f32 viewY;
    s32 fire[3];
    s32 i;
    u16 btn;
    u16 down;
    s32 trigL, trigR, pad;

    pad = m764BowserOn();
    if (m764BowserState > 0 && S16AT(game + 8, 0) == 4) {
        if (m764PlayT == 0) {
            m764Pad = pad; /* the script starts by itself */
        }
        m764PlayT++;
        m764SeatFollow(ctrl, pad);
    }
    if (!pad) {
        m764FirstOut(game);
        return;
    }
    m764FirstOut(game);
    if (S16AT(game + 8, 0) != 4) {
        /* not playing yet (or over): the script brings the Kids in; Bowser takes them from where they are */
        m764CurTake(ctrl);
        return;
    }
    BowserModePadUpdate();
    btn = bowserPadBtn;
    down = bowserPadBtnDown;
    viewY = F32AT(game + 24, 0);
    trigL = (btn & PAD_TRIGGER_L) || bowserPadTrigL > 100;
    trigR = (btn & PAD_TRIGGER_R) || bowserPadTrigR > 100;

    /* the two sticks move the outer Kids' cursors */
    if (!m764Line) {
        m764Cur[0][0] += m764Stick(bowserPadStkX);
        m764Cur[0][1] += m764Stick(bowserPadStkY);
        m764Cur[2][0] += m764Stick(bowserPadSubX);
        m764Cur[2][1] += m764Stick(bowserPadSubY);
    }

    /* a trigger press fires a moment later, unless the other trigger joins it (Z's attack) */
    if (trigL && !m764PrevTrig[0]) {
        m764Pend[0] = M764_BOTH_WINDOW;
    }
    if (trigR && !m764PrevTrig[1]) {
        m764Pend[1] = M764_BOTH_WINDOW;
    }
    m764PrevTrig[0] = (u8)trigL;
    m764PrevTrig[1] = (u8)trigR;
    fire[0] = fire[1] = fire[2] = 0;
    if (m764TripleCool > 0) {
        m764TripleCool--;
    }
    if (m764Pend[0] > 0 && m764Pend[1] > 0 && m764TripleCool == 0 && !m764Triple) {
        m764Pend[0] = m764Pend[1] = 0;
        down |= PAD_TRIGGER_Z;
    }
    for (i = 0; i < 2; i++) {
        if (m764Pend[i] > 0 && --m764Pend[i] == 0) {
            fire[i * 2] = 1;
        }
    }
    if ((down & PAD_TRIGGER_Z) && m764TripleCool == 0 && !m764Triple) {
        /* Z: the three Kids one above the other, at the middle of the two cursors */
        f32 x = (m764Cur[0][0] + m764Cur[2][0]) * 0.5f;
        for (i = 0; i < 3; i++) {
            m764Cur[i][0] = x;
            m764Cur[i][1] = viewY - 250.0f + (1 - i) * M764_TRIPLE_GAP;
            m764Cool[i] = 0;
        }
        m764Triple = 20; /* let them line up, then all fire */
        m764Line = 1;
        m764TripleCool = M764_TRIPLE_COOLDOWN;
        m764CopyT = 0;
    }
    if (m764Line) {
        /* the left stick slides the line left and right, also while it burns */
        f32 dx = m764Stick(bowserPadStkX);
        for (i = 0; i < 3; i++) {
            m764Cur[i][0] += dx;
        }
        fire[0] = fire[2] = 0;
        if (m764Triple > 0) {
            if (--m764Triple == 0) {
                fire[0] = fire[1] = fire[2] = 1;
            }
        }
        else if (!m764Burst[0] && !m764Burst[1] && !m764Burst[2]) {
            m764Line = 0;
        }
    }
    else {
        /* the middle Kid copies the last brother who fired */
        for (i = 0; i < 3; i += 2) {
            if (fire[i] && m764Cool[i] == 0 && !m764Burst[i]) {
                m764CopyT = M764_COPY_DELAY;
                m764CopyAt[0] = m764Cur[i][0];
                m764CopyAt[1] = m764Cur[i][1];
            }
        }
        if (m764CopyT > 0 && --m764CopyT == 0) {
            m764Cur[1][0] = m764CopyAt[0];
            m764CopyPick(m764CopyAt[0], m764CopyAt[1], viewY, &m764Cur[1][1]);
            fire[1] = 1;
        }
        else if (!m764Burst[1] && m764CopyT == 0) {
            /* idle: hover between his brothers */
            m764Cur[1][0] += ((m764Cur[0][0] + m764Cur[2][0]) * 0.5f - m764Cur[1][0]) * 0.05f;
            m764Cur[1][1] += (viewY - 250.0f - m764Cur[1][1]) * 0.05f;
        }
    }

    for (i = 0; i < 3; i++) {
        u32 kid = ctrl + KID_BASE + i * KID_SIZE;
        m764Cur[i][0] = m764Clamp(m764Cur[i][0], -M764_CURSOR_X, M764_CURSOR_X);
        m764Cur[i][1] = m764Clamp(m764Cur[i][1], viewY + M764_VIEW_LOW, viewY + M764_VIEW_HIGH);
        m764KidAim(kid, i, viewY);
        m764KidFire(kid, i, fire[i]);
    }
    m764PrevBtn = btn;

    /* the app: Z ready in (seconds), left/right Kid ready, heroes still climbing */
    {
        s32 left = 0;
        for (i = 0; i < 4; i++) {
            if (S32AT(game + 40 + i * 184 + 108, 0) == 0) {
                left++;
            }
        }
        BowserModeLiveInfo(0, (m764TripleCool + 59) / 60);
        BowserModeLiveInfo(1, !m764Burst[0] && m764Cool[0] == 0);
        BowserModeLiveInfo(2, !m764Burst[2] && m764Cool[2] == 0);
        BowserModeLiveInfo(3, left);
        if (++m764LogT >= 120) {
            /* positions for tuning the cursor's reach (Dolphin log) */
            m764LogT = 0;
            OSReport("m764 bowser: view %d cursors %d,%d %d,%d %d,%d heroes y %d %d %d %d\n", (s32)viewY,
                (s32)m764Cur[0][0], (s32)m764Cur[0][1], (s32)m764Cur[1][0], (s32)m764Cur[1][1], (s32)m764Cur[2][0],
                (s32)m764Cur[2][1], (s32)F32AT(game + 40 + 52 + 4, 0), (s32)F32AT(game + 40 + 184 + 52 + 4, 0),
                (s32)F32AT(game + 40 + 368 + 52 + 4, 0), (s32)F32AT(game + 40 + 552 + 52 + 4, 0));
        }
    }
}

/* after the Kids' updates: m764_f1_8388 hides a cursor when its Kid isn't firing; Bowser needs to see where he
 * aims, so his cursors stay on screen (the burning one is the one MP7 shows) */
void m764_BowserKidsPost(u32 ctrl)
{
    u32 game = U32AT(ctrl, 0);
    s32 i;

    if (m764BowserState <= 0 || !m764Pad || S16AT(game + 8, 0) != 4) {
        return;
    }
    for (i = 0; i < 3; i += 2) {
        u32 kid = ctrl + KID_BASE + i * KID_SIZE;
        if (!m764Triple && !m764Burst[i]) {
            Hu3DModelAttrReset(KIDH(kid, 312), 0x40000004);
        }
    }
}

#ifdef __cplusplus
}
#endif
