#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15/16): Magmagical Journey! (m765) with Bowser at the controls.
 *
 * The heroes hop across the sinking rocks to Bowser as in Mario Party 7. The Koopa Kids riding the rails over
 * the lava are Bowser's:
 *  - left stick slides the Kid on the LEFT of the screen along his rail, left trigger (or L) makes him fire;
 *  - right stick / right trigger (or R) does the same for the Kid on the RIGHT of the screen.
 * Left and right are picked again every frame from where the Kids are on screen, so the left stick always
 * moves the Kid on the screen's left, also after the Kids swap sides (Kyle 11:10Z). With only one Kid on screen,
 * both sticks and both triggers drive him. A Kid that isn't on screen (or a third one) plays as in MP7.
 * The Kid's cannon still turns toward the nearest hero by itself (MP7's aim, with its ground marker); Bowser picks
 * where the Kid rides and when he shoots. A shot takes MP7's own 10 frame wind-up and 90 frame reload.
 * While no controller is synced to the app (BowserModePadSynced, asked every frame), MP7's own Kids play.
 *
 * Read from the recompiled code (m765_recomp.c):
 *  m765_f1_2AA4 = the course's update, once a frame; its r30 = controller, game = controller +0
 *  (+8 mode, 4 = playing; camera struct at game +6068, +4 = camera bit). Kids at controller +32 + i * 144,
 *  each updated by m765_f1_A308:
 *   +4 state: 0 gone, 20 coming in, 30 riding (MP7 fires after 30/60 frames in it (+8) or 300 visible frames
 *      (+16)), 40 wind-up (10 frames, then a shot from the 9 at controller +464), 41 reload (90 frames, back to 30);
 *   +22 rail model (motion = the rail; -1 none), +48 place on the rail 0..1 (wraps), +76 rail speed a frame,
 *   +80 MP7's wanted direction, +52 position, +84 aimed-at hero (0 none), +136 on-screen count 0..20.
 *  Kid 0 and Kid 2 change rails when the camera passes z 500/700 and -2400/-2200: they swap sides there.
 * Hooks in m765_recomp.c around the Kids' loop at L_46E0: m765_BowserKidsPre before, m765_BowserKidsPost after. */
#include "dolphin.h"
#include "game/bowser_mode.h"
#include "../m757Dll/bowser_out.h"
#include "game/hsfex.h"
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

#define KID_SIZE 144
#define KID_BASE 32
#define KIDF(p, o) F32AT(p, o)
#define KIDW(p, o) S32AT(p, o)
#define KIDH(p, o) S16AT(p, o)

/* tuning (Kyle can change these after playtesting) */
#define M765_RAIL_SPEED 0.0025f /* rail per frame at full stick (MP7's Kids top out at 0.002) */
#define M765_DEAD 12            /* stick dead zone */
#define M765_SCR_L 40.0f        /* a Kid can't be pushed past these screen edges (576 x 480) */
#define M765_SCR_R 536.0f
#define M765_SCR_T 40.0f
#define M765_SCR_B 440.0f

static s32 m765BowserState; /* 0 not checked yet, 1 Bowser Mode, -1 MP7's game */
static s32 m765Pad;         /* the player has the Kids this frame (m765_BowserKidsPre, then Post) */
static f32 m765T[3];        /* each Kid's rail place before MP7's update this frame */
static f32 m765Dir[3][2];   /* screen direction a Kid moves when his rail place grows */
static f32 m765PrevT[3];
static f32 m765PrevS[3][2];
static s32 m765PrevOk[3];
static s16 m765PrevRail[3];
static s32 m765LogT;

/* 1 while Bowser plays the Kids */
static s32 m765BowserOn(void)
{
    if (m765BowserState == 0) {
        m765BowserState = BowserModeMp7Take(765) ? 1 : -1;
        OSReport("m765 bowser: %s\n", m765BowserState > 0 && BowserModePadSynced() ? "Bowser plays the Koopa Kids" : "MP7 Kids");
    }
    m765Pad = m765BowserState > 0 && BowserModePadSynced(); /* QA4: may drop and come back */
    return m765Pad;
}

static f32 m765Sqrt(f32 v)
{
    f32 r = v > 1.0f ? v : 1.0f;
    s32 i;

    if (v <= 0.0f) {
        return 0.0f;
    }
    for (i = 0; i < 12; i++) {
        r = 0.5f * (r + v / r);
    }
    return r;
}

static s32 m765KidRiding(u32 kid)
{
    s16 st = KIDH(kid, 4);
    return KIDH(kid, 22) >= 0 && (st == 30 || st == 40 || st == 41);
}

/* who is out first pays Loser's Penalty, also while MP7's own Kids play. Heroes: game + 40 + i * 228, +116 = he is out */
static void m765FirstOut(u32 game)
{
    s32 i, out = 0;

    if (!BowserModeMp7On(765) || S16AT(game + 8, 0) != 4) {
        return;
    }
    for (i = 0; i < 4; i++) {
        out |= (S32AT(game + 40 + i * 228 + 116, 0) != 0) << i;
    }
    boOut(out);
}

void m765_BowserKidsPre(u32 ctrl)
{
    s32 i;

    if (!m765BowserOn()) {
        m765FirstOut(U32AT(ctrl, 0));
        return;
    }
    m765FirstOut(U32AT(ctrl, 0));
    for (i = 0; i < 3; i++) {
        m765T[i] = KIDF(ctrl + KID_BASE + i * KID_SIZE, 48);
    }
}

/* one Kid driven by one stick (sx, sy -72..72, up = +) and trigger */
static void m765KidDrive(u32 kid, s32 i, s32 sx, s32 sy, s32 fire, f32 scrX, f32 scrY)
{
    f32 v = 0.0f;
    f32 t;

    if (sx > -M765_DEAD && sx < M765_DEAD) {
        sx = 0;
    }
    if (sy > -M765_DEAD && sy < M765_DEAD) {
        sy = 0;
    }
    if (KIDH(kid, 4) == 30) {
        /* stick on screen: x right, y down */
        f32 wx = sx / 72.0f; /* a full GameCube stick is 72, not 127 */
        f32 wy = -sy / 72.0f;
        f32 dx = m765Dir[i][0];
        f32 dy = m765Dir[i][1];
        f32 d;

        if (dx == 0.0f && dy == 0.0f) {
            dx = 1.0f; /* not learnt yet: guess, the next frames tell */
        }
        d = wx * dx + wy * dy;
        /* keep the Kid on screen: no push further past an edge */
        if ((scrX < M765_SCR_L && d * dx < 0.0f) || (scrX > M765_SCR_R && d * dx > 0.0f)
            || (scrY < M765_SCR_T && d * dy < 0.0f) || (scrY > M765_SCR_B && d * dy > 0.0f)) {
            d = 0.0f;
        }
        if (d > 1.0f) {
            d = 1.0f;
        }
        if (d < -1.0f) {
            d = -1.0f;
        }
        v = d * M765_RAIL_SPEED;
        /* Bowser fires, not MP7's timers */
        KIDW(kid, 8) = 0;
        KIDW(kid, 16) = 0;
        if (fire && KIDH(kid, 136) >= 20 && KIDW(kid, 84) != 0) {
            KIDH(kid, 4) = 40; /* wind-up, then m765_f1_A308 fires one of the 9 shots */
        }
    }
    t = m765T[i] + v;
    if (t >= 1.0f) {
        t -= 1.0f;
    }
    if (t < 0.0f) {
        t += 1.0f;
    }
    KIDF(kid, 48) = t;
    KIDF(kid, 76) = v;
}

void m765_BowserKidsPost(u32 ctrl)
{
    u32 game = U32AT(ctrl, 0);
    s16 cam;
    f32 scr[3][2];
    s32 on[3];
    s32 left = -1, right = -1;
    s32 i;
    s32 trigL, trigR;
    u16 btn;

    if (!m765Pad) {
        for (i = 0; i < 3; i++) {
            m765PrevOk[i] = 0; /* learn the rails again when he is back */
        }
        return;
    }
    cam = (s16)S32AT(game + 6068 + 4, 0);
    for (i = 0; i < 3; i++) {
        u32 kid = ctrl + KID_BASE + i * KID_SIZE;
        Vec out;

        { Vec kv_ = { F32AT(kid, 52), F32AT(kid, 56), F32AT(kid, 60) }; Hu3D3Dto2D(&kv_, cam, &out); }
        scr[i][0] = out.x;
        scr[i][1] = out.y;
        on[i] = m765KidRiding(kid) && KIDH(kid, 136) > 0 && out.x > -40.0f && out.x < 616.0f && out.y > -40.0f
            && out.y < 520.0f;
        /* learn which way on screen the rail runs here (rails curve, and the camera moves) */
        if (m765PrevOk[i] && KIDH(kid, 22) != m765PrevRail[i]) {
            /* new rail (the swap): learn its direction again */
            m765Dir[i][0] = 0.0f;
            m765Dir[i][1] = 0.0f;
        }
        else if (m765PrevOk[i] && KIDH(kid, 22) >= 0) {
            f32 dt = KIDF(kid, 48) - m765PrevT[i];
            f32 mx = out.x - m765PrevS[i][0];
            f32 my = out.y - m765PrevS[i][1];
            if (dt > -0.5f && dt < 0.5f && (dt > 0.000001f || dt < -0.000001f) && mx * mx + my * my > 0.04f) {
                f32 nx = mx / dt;
                f32 ny = my / dt;
                f32 n = m765Sqrt(nx * nx + ny * ny);
                nx = 0.7f * m765Dir[i][0] + 0.3f * nx / n;
                ny = 0.7f * m765Dir[i][1] + 0.3f * ny / n;
                if (m765Dir[i][0] == 0.0f && m765Dir[i][1] == 0.0f) {
                    nx = mx / dt;
                    ny = my / dt;
                }
                n = m765Sqrt(nx * nx + ny * ny);
                if (n > 0.001f) {
                    m765Dir[i][0] = nx / n;
                    m765Dir[i][1] = ny / n;
                }
            }
        }
        m765PrevT[i] = KIDF(kid, 48);
        m765PrevS[i][0] = out.x;
        m765PrevS[i][1] = out.y;
        m765PrevRail[i] = KIDH(kid, 22);
        m765PrevOk[i] = 1;
    }
    if (S16AT(game + 8, 0) != 4) {
        return; /* not playing yet (or over): MP7 brings the Kids in */
    }
    for (i = 0; i < 3; i++) {
        if (!on[i]) {
            continue;
        }
        if (left < 0 || scr[i][0] < scr[left][0]) {
            left = i;
        }
        if (right < 0 || scr[i][0] > scr[right][0]) {
            right = i;
        }
    }
    BowserModePadUpdate();
    btn = bowserPadBtn;
    trigL = (btn & PAD_TRIGGER_L) || bowserPadTrigL > 100;
    trigR = (btn & PAD_TRIGGER_R) || bowserPadTrigR > 100;
    if (left >= 0 && left == right) {
        /* one Kid on screen: both sides drive him */
        s32 sx = bowserPadStkX + bowserPadSubX;
        s32 sy = bowserPadStkY + bowserPadSubY;
        sx = sx > 72 ? 72 : sx < -72 ? -72 : sx;
        sy = sy > 72 ? 72 : sy < -72 ? -72 : sy;
        m765KidDrive(ctrl + KID_BASE + left * KID_SIZE, left, sx, sy, trigL || trigR, scr[left][0], scr[left][1]);
    }
    else {
        if (left >= 0) {
            m765KidDrive(ctrl + KID_BASE + left * KID_SIZE, left, bowserPadStkX, bowserPadStkY, trigL, scr[left][0],
                scr[left][1]);
        }
        if (right >= 0) {
            m765KidDrive(ctrl + KID_BASE + right * KID_SIZE, right, bowserPadSubX, bowserPadSubY, trigR,
                scr[right][0], scr[right][1]);
        }
    }

    /* the app: left / right Kid ready to fire */
    BowserModeLiveInfo(0, left >= 0 && KIDH(ctrl + KID_BASE + left * KID_SIZE, 4) == 30);
    BowserModeLiveInfo(1, right >= 0 && KIDH(ctrl + KID_BASE + right * KID_SIZE, 4) == 30);
    if (++m765LogT >= 120) {
        /* for tuning (Dolphin log): per Kid state, rail model, rail place x1000, screen x,y, learnt direction */
        m765LogT = 0;
        for (i = 0; i < 3; i++) {
            u32 kid = ctrl + KID_BASE + i * KID_SIZE;
            OSReport("m765 bowser: kid %d st %d rail %d t %d scr %d,%d dir %d,%d %s\n", i, KIDH(kid, 4),
                KIDH(kid, 22), (s32)(KIDF(kid, 48) * 1000.0f), (s32)scr[i][0], (s32)scr[i][1],
                (s32)(m765Dir[i][0] * 100.0f), (s32)(m765Dir[i][1] * 100.0f),
                i == left ? (i == right ? "both" : "left") : i == right ? "right" : "mp7");
        }
    }
}

#ifdef __cplusplus
}
#endif
