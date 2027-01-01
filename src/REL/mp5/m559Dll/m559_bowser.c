#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Rain of Fire (m559). Bowser breathes fire at the tower, and the player steers it.
 *
 *  - Left stick moves a big target over the field, all the time. The debris falls thicker inside it: about one piece in
 *    three that lets go does so there. The rest rains as in Mario Party 5.
 *  - A: one big fireball in each of the two waves, at the target's spot. Its shadow grows for more than a second first.
 *    It is not saved up for the next wave.
 *  - Time and everything else is Mario Party 5's. Bowser wins the round when at most one hero is left.
 *
 * Read from the recompiled code (m559_recomp.c), s6 = m559_s6:
 *  +0x9AC list of the four heroes, data at +92: +18 the model of the hit, +20 player, +32 state (2 plays, 3 is hit),
 *   +40 .. +48 position, +104 out, +108 how good a computer is, +112 what it does (1 walks), +116 .. +124 where to;
 *  +0x9A8 Bowser, data at +92: +32 state (0 stands, 1 breathes fire for 100 frames);
 *  a piece's data: +4 .. +12 position, +64 state (1 waits, 2 falls, 3 lies there), +68 time; lists +0x814 (100 of
 *   wave 1) and +0x754 (48 of wave 2).
 * Hooks in m559_recomp.c: m559_BowserRun (f1_32D0, Bowser's object, each frame) and m559_BowserDrop (f1_4504 and
 * f1_4C3C, when a piece lets go). */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"

/* tuning (Kyle can change these after playtesting) */
#define M559_FIELD 585.0f  /* the round field */
#define M559_AIM 230.0f    /* the target's size */
#define M559_SHARE 35      /* of 100 pieces that let go fall inside it */
#define M559_SPEED 13.0f
#define M559_BALL 130.0f   /* the big fireball hits this far */
#define M559_WARN 75       /* frames from the shadow to the hit */
#define M559_WAVE2 200     /* the second wave starts here (MP5) */
#define M559_END 330       /* the game ends here (MP5) */

extern int Mp5HuAudFXPlay(int seId);
extern void omVibrate(s16 player, s16 time, s16 on, s16 off);
extern u32 MgSeqFrameNoGet(void);

static s32 m559Made;
static f32 m559X;       /* the target */
static f32 m559Z;
static s32 m559Used;    /* bit 0 / 1: the fireball of wave 1 / 2 is gone */
static s32 m559Ball;    /* > 0: frames since it was sent */
static f32 m559BallX;
static f32 m559BallZ;
static s32 m559Boom;    /* the flames where it hit */
static s32 m559Time;
static s32 m559ComT;
static f32 m559ComX;
static f32 m559ComZ;
static s32 m559ComBall; /* the computer's fireball: at this frame */
static u32 m559S6;

static u32 m559Hero(s32 i)
{
    return U32AT(U32AT(U32AT(m559S6, 0x9AC), i * 4), 92);
}

/* keep a spot on the field */
static void m559Clip(f32 *x, f32 *z, f32 r)
{
    f32 d = bpDist(*x, *z);

    if (d > r) {
        *x *= r / d;
        *z *= r / d;
    }
}

static void m559Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 mode = MgSeqModeGet();
    f32 k;

    if (mode < BP_SEQ_START || mode > BP_SEQ_FINISH) {
        return;
    }
    if (m559Ball > 0) {
        k = m559Ball / (f32)M559_WARN;
        bdBegin(mtx, 0);
        bdColor(0, 0, 0, (s32)(80 + 110 * k));
        bdDisc(m559BallX, 3.0f, m559BallZ, M559_BALL * (0.35f + 0.65f * k), 0.0f);
        bdColor(255, 70, 20, 220);
        bdRing(m559BallX, 4.0f, m559BallZ, M559_BALL - 8.0f, M559_BALL);
        bdBegin(mtx, 1);
        bdFireball(mtx, m559BallX, 60.0f + 1300.0f * (1.0f - k), m559BallZ - 500.0f * (1.0f - k), M559_BALL * 0.75f, m559Time);
    }
    if (m559Boom > 0) {
        bdBegin(mtx, 1);
        bdFlames(m559BallX, 4.0f, m559BallZ, M559_BALL, 220.0f * m559Boom / 40.0f, m559Time);
    }
    if (mode <= BP_SEQ_MAIN) {
        bdBegin(mtx, 0);
        bdColor(255, 120, 20, 40);
        bdDisc(m559X, 2.0f, m559Z, M559_AIM, 0.0f);
        bdColor(255, 120, 20, 200);
        bdRing(m559X, 2.5f, m559Z, M559_AIM - 10.0f, M559_AIM);
        if (m559Ball == 0 && !(m559Used & (mode == BP_SEQ_MAIN && MgSeqFrameNoGet() >= M559_WAVE2 ? 2 : 1))) {
            bdColor(255, 230, 60, 230);
            bdRing(m559X, 2.6f, m559Z, 40.0f, 52.0f);
        }
    }
}

static void m559Out(s32 i)
{
    u32 h = m559Hero(i);

    if (S32AT(h, 104) != 0) {
        return;
    }
    /* what a piece of debris does to him */
    S32AT(h, 32) = 3;
    S32AT(h, 104) = 1;
    Hu3DModelAttrReset(S16AT(h, 18), HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(S16AT(h, 18), HU3D_MOTATTR_PAUSE);
    omVibrate((s16)S32AT(h, 20), 30, 12, 0);
    Mp5HuAudFXPlay(2435);
}

/* m559_f1_4504 / 4C3C: a piece lets go now */
void m559_BowserDrop(u32 piece)
{
    f32 a, r, x, z;

    if (!bpOn(559) || !m559Made || (s32)frandmod(100) >= M559_SHARE) {
        return;
    }
    a = (f32)frandmod(3600) * 0.00174533f;
    r = M559_AIM * sqrtf((f32)frandmod(1000) / 1000.0f);
    x = m559X + r * (f32)sin(a);
    z = m559Z + r * (f32)cos(a);
    m559Clip(&x, &z, M559_FIELD);
    F32AT(piece, 4) = x;
    F32AT(piece, 12) = z;
}

/* TRUE = something comes down there */
static s32 m559Danger(f32 x, f32 z, f32 r)
{
    static const s32 list[2] = { 0x814, 0x754 };
    static const s32 num[2] = { 100, 48 };
    s32 i, k, state;
    u32 obj, d;

    if (m559Ball > 0 && bpDist(m559BallX - x, m559BallZ - z) < M559_BALL + r * 0.5f) {
        return 1;
    }
    for (k = 0; k < 2; k++) {
        for (i = 0; i < num[k]; i++) {
            obj = U32AT(m559S6, list[k] + i * 4);
            if (obj == 0) {
                continue;
            }
            d = U32AT(obj, 92);
            state = S32AT(d, 64);
            if ((state == 2 || state == 3) && bpDist(F32AT(d, 4) - x, F32AT(d, 12) - z) < r) {
                return 1;
            }
        }
    }
    return 0;
}

/* MP5's computer heroes choose a free spot once in a wave, from where the debris would have come down. Now that it
 * moves they look again from time to time; good ones more often. */
static void m559Heroes(void)
{
    static const s32 chance[4] = { 12, 22, 40, 60 };
    s32 i, k;
    u32 h;
    f32 x, z, a;

    for (i = 0; i < 4; i++) {
        h = m559Hero(i);
        if (!GWPlayerCfg[S32AT(h, 20)].iscom || S32AT(h, 104) != 0 || S32AT(h, 32) != 2 || (m559Time + i * 4) % 15 != 0
            || (s32)frandmod(100) >= chance[S32AT(h, 108) & 3]) {
            continue;
        }
        x = F32AT(h, 40);
        z = F32AT(h, 48);
        if (F32AT(h, 116) != 0.0f || F32AT(h, 124) != 0.0f) {
            x = F32AT(h, 116);
            z = F32AT(h, 124);
        }
        if (!m559Danger(x, z, 75.0f)) {
            continue;
        }
        for (k = 0; k < 24; k++) {
            a = (f32)frandmod(360) * 0.0174533f;
            x = F32AT(h, 40) + (90.0f + k * 9.0f) * (f32)sin(a);
            z = F32AT(h, 48) + (90.0f + k * 9.0f) * (f32)cos(a);
            if (bpDist(x, z) < M559_FIELD - 20.0f && !m559Danger(x, z, 75.0f)) {
                F32AT(h, 116) = x;
                F32AT(h, 120) = 0.0f;
                F32AT(h, 124) = z;
                S32AT(h, 112) = 1;
                S32AT(h, 128) = 0;
                break;
            }
        }
    }
}

static void m559Com(s32 frame)
{
    s32 i, n = 0, pick[4];
    f32 x, z, d;

    if (--m559ComT <= 0) {
        for (i = 0; i < 4; i++) {
            if (S32AT(m559Hero(i), 104) == 0) {
                pick[n++] = i;
            }
        }
        if (n > 0) {
            i = pick[frandmod(n)];
            m559ComX = F32AT(m559Hero(i), 40) + (f32)frandmod(160) - 80.0f;
            m559ComZ = F32AT(m559Hero(i), 48) + (f32)frandmod(160) - 80.0f;
        }
        m559ComT = 35 + frandmod(40);
    }
    x = m559ComX - m559X;
    z = m559ComZ - m559Z;
    d = bpDist(x, z);
    if (d > 15.0f) {
        bp.sx = x / d * 0.8f;
        bp.sz = z / d * 0.8f;
    }
    if (frame == 1) {
        m559ComBall = 50 + frandmod(60);
    }
    else if (frame == M559_WAVE2) {
        m559ComBall = 205 + frandmod(40);
    }
    if (frame == m559ComBall) {
        bp.down |= PAD_BUTTON_A;
    }
}

/* the start of m559_f1_32D0, Bowser's object */
void m559_BowserRun(u32 s6)
{
    s32 mode, frame, i, wave, alive = 0;
    u32 king;

    if (!bpOn(559)) {
        return;
    }
    mode = MgSeqModeGet();
    if (mode < BP_SEQ_START) {
        return;
    }
    m559S6 = s6;
    if (!m559Made) {
        m559Made = 1;
        bdCreate(m559Draw, 6, 1);
    }
    m559Time++;
    bpPad();
    frame = mode == BP_SEQ_MAIN ? (s32)MgSeqFrameNoGet() : 0;
    wave = frame >= M559_WAVE2;
    if (mode <= BP_SEQ_MAIN) {
        if (bp.com && mode == BP_SEQ_MAIN) {
            m559Com(frame);
        }
        m559X += bp.sx * M559_SPEED;
        m559Z += bp.sz * M559_SPEED;
        m559Clip(&m559X, &m559Z, M559_FIELD - 40.0f);
    }
    if (mode == BP_SEQ_MAIN) {
        if ((bp.down & PAD_BUTTON_A) && m559Ball == 0 && !(m559Used & (1 << wave)) && frame > 0 && frame < M559_END - M559_WARN) {
            m559Used |= 1 << wave;
            m559Ball = 1;
            m559BallX = m559X;
            m559BallZ = m559Z;
            king = U32AT(U32AT(U32AT(s6, 0x9A8), 0), 92);
            if (S32AT(king, 32) == 0) {
                S32AT(king, 36) = 0;
                S32AT(king, 32) = 1; /* he breathes fire */
            }
            OSReport("m559 bowser: fireball %d %d at %d\n", (s32)m559X, (s32)m559Z, frame);
        }
        m559Heroes();
    }
    if (m559Ball > 0 && ++m559Ball > M559_WARN) {
        m559Ball = 0;
        m559Boom = 40;
        Mp5HuAudFXPlay(2434);
        for (i = 0; i < 4; i++) {
            if (bpDist(F32AT(m559Hero(i), 40) - m559BallX, F32AT(m559Hero(i), 48) - m559BallZ) < M559_BALL) {
                m559Out(i);
            }
        }
    }
    m559Boom -= m559Boom > 0;
    for (i = 0; i < 4; i++) {
        if (S32AT(m559Hero(i), 104) == 0) {
            alive |= 1 << i;
        }
        else {
            BowserModeHeroOut(i);
        }
    }
    BowserModeLiveInfo(0, m559Ball > 0 ? 2 : !(m559Used & (1 << wave)));
    BowserModeLiveInfo(1, wave + 1);
    BowserModeLiveInfo(2, alive);
    BowserModeLiveInfo(3, mode == BP_SEQ_MAIN && frame < M559_END ? (M559_END - frame + 59) / 60 : 0);
}

#ifdef __cplusplus
}
#endif
