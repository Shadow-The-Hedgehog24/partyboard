#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15/16): Funstacle Course! (m763) with Bowser at the controls.
 *
 * The heroes run the obstacle course as in Mario Party 7; the three Koopa Kids chasing them are Bowser's
 * (Kyle 11:40Z / 11:46Z):
 *  - left stick up / down: the Kids chase closer / hang back (kept near MP7's own distance for each part of the
 *    course, so they can't catch the heroes right away; where MP7 keeps them away they stay away, and at the
 *    end they close in as in MP7);
 *  - left stick left / right: which cannons the next A volley uses (left: left two, right: right two, middle:
 *    the outer two);
 *  - A: the Kids' cannons fire (at most every 50 frames, MP7's quickest; not in the last part);
 *  - B: the end of the course: all Kids breathe their fireballs for 2 s (4 s between);
 *  - Y: in the spiked-roller part of the course, send a roller at the heroes (MP7's 5 at most, at least 1 s
 *    between). A Y button in the corner of the screen (with a sound when it first comes up) and the app show
 *    when a roller can be sent.
 * While no controller is synced to the app (BowserModePadSynced, asked every frame), MP7's own Kids play.
 *
 * Read from the recompiled code (m763_recomp.c):
 *  m763_f1_2314 = the course, once a frame; its r31 = controller, game = controller +0 (+8 mode, 4 = playing).
 *   controller +16 = how far the course has scrolled (0..16500 over 60 s once playing);
 *   +20 rollers sent (MP7: 5), +24 scroll at which the next roller comes (11500 + 300 n + up to 150),
 *   rollers (m763_f1_E608) only while the scroll is 10500..14000; the Kids' group at controller +508.
 *  Kids' group (m763_f1_BB0C): +24 how close MP7 wants them (0 = far back, 1 = closest, set per course part),
 *   +28 how close they are (moves to +24 by +32 a frame), x = scroll - 300 - 1200 * (1 - closeness);
 *   +36 x, +60 end part (the Kids' fireballs), +1028 frames to the next cannon volley (MP7: 50-70);
 *   cannon shots: 9 at +596 + i * 48 (+12 on, +20 cannon 0-2, +4 state), started like m763_f1_CB50;
 *   Kids at +68 + i * 176: +8 frames before MP7 picks again, +12 frames of fireballs, +16 breathing, +20 there.
 * Hook in m763_recomp.c: m763_BowserKids at L_2834, before the Kids' group update. */
#include "dolphin.h"
#include "game/audio.h"
#include "game/bowser_mode.h"
#include "../m757Dll/bowser_out.h"
#include "game/memory.h"
#include "game/sprite.h"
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

#define GRP 508

/* tuning (Kyle can change these after playtesting) */
#define M763_CLOSER 0.25f      /* stick up: this much closer than MP7 at most */
#define M763_BACK 0.4f         /* stick down: this much further back than MP7 at most */
#define M763_CLOSE_MAX 0.9f    /* never closer than this (1 = MP7's closest) */
#define M763_VOLLEY_COOL 50
#define M763_FIRE_TIME 120     /* B: fireballs for 2 s */
#define M763_FIRE_COOL 240     /* B: 4 s from one B to the next */
#define M763_ROLLER_COOL 60
#define M763_ICON_X 512.0f     /* the Y button on screen (576 x 480) */
#define M763_ICON_Y 400.0f
#define M763_ICON_SE 2         /* the menu's own OK sound, loaded in every game */

static s32 m763BowserState; /* 0 not checked yet, 1 Bowser Mode, -1 MP7's game */
static s32 m763VolleyCool;
static s32 m763FireCool;
static s32 m763RollerCool;
static s32 m763LogT;
static s16 m763Icon = -1; /* sprite group of the Y button, -1 not made yet, -2 no memory */
static s32 m763IconT;     /* frames it has been up, 0 = hidden */

static s32 m763BowserOn(void)
{
    if (m763BowserState == 0) {
        m763BowserState = BowserModeMp7Take(763) ? 1 : -1;
        OSReport("m763 bowser: %s\n", m763BowserState > 0 && BowserModePadSynced() ? "Bowser plays the Koopa Kids" : "MP7 Kids");
    }
    return m763BowserState > 0 && BowserModePadSynced(); /* QA4: may drop and come back */
}

/* one cannon shot, like m763_f1_CB50 */
static void m763Shot(u32 grp, s32 lane)
{
    s32 i;

    for (i = 0; i < 9; i++) {
        u32 s = grp + 596 + i * 48;
        if (S32AT(s, 12) == 0) {
            S16AT(s, 20) = (s16)lane;
            S32AT(s, 12) = 1;
            S16AT(s, 4) = 0;
            S32AT(s, 8) = 0;
            return;
        }
    }
}

/* ---- the Y button in the corner: drawn in code (48 x 48, RGB5A3), like the Bowser Mode crest --------- */
#define ICON_SIZE 48

/* distance squared from (x, y) to the line a - b */
static f32 m763Line(f32 x, f32 y, f32 ax, f32 ay, f32 bx, f32 by)
{
    f32 dx = bx - ax;
    f32 dy = by - ay;
    f32 t = ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy);

    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    dx = ax + t * dx - x;
    dy = ay + t * dy - y;
    return dx * dx + dy * dy;
}

static u16 m763IconPixel(s32 px, s32 py)
{
    f32 x = px + 0.5f;
    f32 y = py + 0.5f;
    f32 ex = (x - 24.0f) / 22.0f;
    f32 ey = (y - 24.0f) / 18.0f;
    f32 d = ex * ex + ey * ey;
    s32 c;

    if (d > 1.0f) {
        return 0;
    }
    if (d > 0.80f) {
        return 0x8000 | (6 << 10) | (6 << 5) | 8; /* dark rim */
    }
    if (m763Line(x, y, 17.0f, 14.0f, 24.0f, 24.0f) < 6.5f || m763Line(x, y, 31.0f, 14.0f, 24.0f, 24.0f) < 6.5f
        || m763Line(x, y, 24.0f, 24.0f, 24.0f, 34.0f) < 6.5f) {
        return 0x8000 | (7 << 10) | (7 << 5) | 10; /* the letter */
    }
    c = 29 - py / 5; /* a grey button, lighter at the top */
    return (u16)(0x8000 | (c << 10) | (c << 5) | c);
}

static void m763IconMake(void)
{
    ANIMDATA *anim = HuSprAnimMake(ICON_SIZE, ICON_SIZE, ANIM_BMP_RGB5A3);
    u16 *pix = (u16 *)HuMemDirectMallocNum(HEAP_MODEL, ICON_SIZE * ICON_SIZE * 2, HU_MEMNUM_OVL);
    s16 sprite;
    s32 x, y;

    if (anim == NULL || pix == NULL) {
        m763Icon = -2;
        return;
    }
    for (y = 0; y < ICON_SIZE; y++) {
        for (x = 0; x < ICON_SIZE; x++) {
            pix[((y / 4) * (ICON_SIZE / 4) + x / 4) * 16 + (y % 4) * 4 + (x % 4)] = m763IconPixel(x, y);
        }
    }
    DCStoreRange(pix, ICON_SIZE * ICON_SIZE * 2);
    anim->bmp->data = pix;
    sprite = HuSprCreate(anim, 10, 0);
    m763Icon = HuSprGrpCreate(1);
    HuSprGrpMemberSet(m763Icon, 0, sprite);
    HuSprGrpPosSet(m763Icon, M763_ICON_X, M763_ICON_Y);
    HuSprAttrSet(m763Icon, 0, HUSPR_ATTR_DISPOFF);
}

/* up while a roller can be sent; it pops up and then beats slowly */
static void m763IconExec(s32 show, s32 firstTime)
{
    f32 scale;
    s32 t;

    if (m763Icon < 0) {
        return;
    }
    if (!show) {
        if (m763IconT > 0) {
            m763IconT = 0;
            HuSprAttrSet(m763Icon, 0, HUSPR_ATTR_DISPOFF);
        }
        return;
    }
    if (m763IconT == 0) {
        HuSprAttrReset(m763Icon, 0, HUSPR_ATTR_DISPOFF);
        if (firstTime) {
            HuAudFXPlay(M763_ICON_SE);
        }
    }
    m763IconT++;
    if (m763IconT < 8) {
        scale = m763IconT / 8.0f * 1.25f;
    }
    else {
        t = m763IconT % 40;
        scale = 1.0f + (t < 20 ? t : 40 - t) * 0.0075f;
    }
    HuSprScaleSet(m763Icon, 0, scale, scale);
}

/* who is out first pays Loser's Penalty, also while MP7's own Kids play. Heroes: game + 40 + i * 208, +100 = he is out */
static void m763FirstOut(u32 game)
{
    s32 i, out = 0;

    if (!BowserModeMp7On(763) || S16AT(game + 8, 0) != 4) {
        return;
    }
    for (i = 0; i < 4; i++) {
        out |= (S32AT(game + 40 + i * 208 + 100, 0) != 0) << i;
    }
    boOut(out);
}

void m763_BowserKids(u32 ctrl)
{
    u32 game = U32AT(ctrl, 0);
    u32 grp = ctrl + GRP;
    f32 scroll = F32AT(ctrl, 16);
    f32 mp7, lo, hi, want;
    s32 playing;
    s32 endPart;
    s32 rollerPart;
    s32 canVolley, canFire, canRoller;
    s32 i;
    s32 sx, sy;
    u16 down;

    if (!m763BowserOn()) {
        m763FirstOut(game);
        if (F32AT(ctrl, 24) > 90000.0f) {
            F32AT(ctrl, 24) = scroll + 150.0f; /* QA4: he dropped among the rollers: MP7 sends the rest */
        }
        m763IconExec(0, 0);
        return;
    }
    m763FirstOut(game);
    playing = S16AT(game + 8, 0) == 4;
    if (m763Icon == -1) {
        m763IconMake(); /* before the start, while nothing moves yet */
    }
    if (!playing) {
        m763IconExec(0, 0);
        return;
    }
    BowserModePadUpdate();
    down = bowserPadBtnDown;
    sx = bowserPadStkX;
    sy = bowserPadStkY;
    if (sy > 72) {
        sy = 72; /* a full GameCube stick */
    }
    if (sy < -72) {
        sy = -72;
    }
    if (sx > -20 && sx < 20) {
        sx = 0;
    }
    if (sy > -12 && sy < 12) {
        sy = 0;
    }
    if (m763VolleyCool > 0) {
        m763VolleyCool--;
    }
    if (m763FireCool > 0) {
        m763FireCool--;
    }
    if (m763RollerCool > 0) {
        m763RollerCool--;
    }

    /* how close the Kids chase: around MP7's own distance for this part of the course */
    mp7 = F32AT(grp, 24);
    /* MP7's end part (1.2) is left alone: m763_f1_2314 shakes the screen whenever it finds the wish at 1 or
     * less there, and the Kids close in at the end anyway */
    if (mp7 > 0.0f && mp7 <= 1.0f) {
        lo = mp7 - M763_BACK;
        hi = mp7 + M763_CLOSER;
        if (lo < 0.0f) {
            lo = 0.0f;
        }
        if (hi > M763_CLOSE_MAX) {
            hi = M763_CLOSE_MAX;
        }
        want = sy > 0 ? mp7 + (hi - mp7) * sy / 72.0f : mp7 + (mp7 - lo) * sy / 72.0f;
        F32AT(grp, 24) = want;
    }

    endPart = S32AT(grp, 60) != 0;
    canVolley = !endPart && F32AT(grp, 36) < 15700.0f && F32AT(grp, 24) > 0.0f && m763VolleyCool == 0;
    canFire = endPart && F32AT(grp, 36) < 15700.0f && m763FireCool == 0;
    rollerPart = scroll >= 10500.0f && scroll < 14000.0f;
    canRoller = rollerPart && S16AT(ctrl, 20) < 5 && m763RollerCool == 0;

    /* A: cannons (MP7's own volleys are off) */
    S32AT(grp, 1028) = 100;
    if ((down & PAD_BUTTON_A) && canVolley) {
        if (sx < 0) {
            m763Shot(grp, 0);
            m763Shot(grp, 1);
        }
        else if (sx > 0) {
            m763Shot(grp, 1);
            m763Shot(grp, 2);
        }
        else {
            m763Shot(grp, 0);
            m763Shot(grp, 2);
        }
        m763VolleyCool = M763_VOLLEY_COOL;
        OSReport("m763 bowser: volley %s\n", sx < 0 ? "0+1" : sx > 0 ? "1+2" : "0+2");
    }

    /* B: the Kids' fireballs at the end (MP7's own picks are off) */
    for (i = 0; i < 3; i++) {
        u32 kid = grp + 68 + i * 176;
        if (S32AT(kid, 12) == 0 && S32AT(kid, 8) < 2) {
            S32AT(kid, 8) = 2;
        }
    }
    if ((down & PAD_BUTTON_B) && canFire) {
        for (i = 0; i < 3; i++) {
            u32 kid = grp + 68 + i * 176;
            S32AT(kid, 8) = 0;
            S32AT(kid, 12) = M763_FIRE_TIME;
        }
        m763FireCool = M763_FIRE_COOL;
    }

    /* Y: a spiked roller now (MP7's own timing is off) */
    if (rollerPart) {
        F32AT(ctrl, 24) = 99999.0f;
        if ((down & PAD_BUTTON_Y) && canRoller) {
            F32AT(ctrl, 24) = 0.0f; /* m763_f1_2314 sends one this frame */
            m763RollerCool = M763_ROLLER_COOL;
            canRoller = 0;
        }
    }
    m763IconExec(canRoller, S16AT(ctrl, 20) == 0);

    /* the app: cannons ready, fireballs ready, rollers left to send (0 outside their part) */
    BowserModeLiveInfo(0, canVolley);
    BowserModeLiveInfo(1, canFire);
    BowserModeLiveInfo(2, rollerPart ? 5 - S16AT(ctrl, 20) : 0);
    BowserModeLiveInfo(3, endPart);
    if (++m763LogT >= 120) {
        m763LogT = 0;
        OSReport("m763 bowser: scroll %d close %d/%d kids x %d end %d rollers %d\n", (s32)scroll,
            (s32)(F32AT(grp, 28) * 100.0f), (s32)(F32AT(grp, 24) * 100.0f), (s32)F32AT(grp, 36), endPart,
            S16AT(ctrl, 20));
    }
}

#ifdef __cplusplus
}
#endif
