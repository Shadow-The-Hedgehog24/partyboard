#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Ball Dozers (m627).
 *
 * Mario Party 6's own game with one more hero: all four are on the wide course with the big ball, Bowser is alone on
 * the left course with the small one.
 *  - The left stick walks, A punches a block to pieces. He is as fast as a hero and breaks the same blocks.
 *  - Bowser wins when his ball is down first. The heroes win when theirs is, or when time runs out.
 *
 * Read from the recompiled code (m627_recomp.c, .bss = s6): +0x08 the two balls (+0 actor), +0x10 the side that won
 *  (0 Bowser's, 1 the heroes', -1 nobody yet), +0x18 the four players, +0x2C the course (+0 how many blocks, +4 the
 *  blocks, 24 bytes each: +0 sides it still stands on, +2 its collision map, +4 place, +16 model, +20 / +22 the pieces
 *  for each side; +12 the pieces' model). A player: +0 MGPLAYER, +4 place, +16 1 = won, +20 start place (1..4),
 *  +22 side. Actor: +80 place, +100 speed ahead, +104 rotation, +108 gravity. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M627_SCALE 0.75f
#define M627_SPEED 12.8f     /* a hero's */
#define M627_COM_SPEED 9.5f
#define M627_WIDE 42.0f      /* half of him, for the walls (a hero: 40) */
#define M627_HIT_AT 18       /* frames after A, as the heroes' hammers */
#define M627_HIT_TIME 40     /* then he can walk again */
#define M627_REACH 80.0f     /* so far ahead of him */
#define M627_HIT_R2 5625.0f

typedef struct {
    f32 height;
    f32 radius;
    s32 param;
    s32 type;
    void *narrow;
    u32 attr;
    s32 hookParam;
    void *hook;
} M627PARAM;

extern s16 GwPlayerConf[];
extern s32 Mp6HuAudFXPlayVolPan(s32 seId, s16 vol, s16 pan);

static u32 m627S5;
static u32 m627S6;
static u32 m627Body;
static s32 m627Hit;
static s32 m627End;
static s32 m627Mode;

s32 m627_BowserOn(void)
{
    return bpOn(627);
}

/* 798, before the players: all four are on the team */
void m627_BowserInit(u32 s5, u32 s6)
{
    s32 i;

    if (!bpOn(627)) {
        return;
    }
    m627S5 = s5;
    m627S6 = s6;
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
    }
}

/* 39A8, a hero stands on his place: MP6 has places for three on the team */
void m627_BowserHero(u32 work)
{
    HuVecF pos;

    if (!bpOn(627) || S16AT(work, 20) < 4) {
        return;
    }
    pos.x = 300.0f;
    pos.y = 1.0f;
    pos.z = 0.0f;
    MgActorPosSet(U32AT(U32AT(work, 0), 60), &pos);
    F32AT(work, 4) = pos.x;
    F32AT(work, 8) = pos.y;
    F32AT(work, 12) = pos.z;
}

/* 49B8, the same for the winners' picture */
void m627_BowserPose(u32 work)
{
    HuVecF pos;

    if (!bpOn(627) || S16AT(work, 20) < 4) {
        return;
    }
    pos.x = 0.0f;
    pos.y = 1.0f;
    pos.z = 1560.0f;
    MgActorPosSet(U32AT(U32AT(work, 0), 60), &pos);
}

/* 92C, the game is over: time ran out = he did not make it */
void m627_BowserPay(void)
{
    s32 i;

    if (!bpOn(627) || S16AT(m627S6, 0x10) != -1) {
        return;
    }
    for (i = 0; i < 4; i++) {
        S16AT(U32AT(m627S6, 0x18 + i * 4), 16) = 1;
    }
}

/* 6CE0, the balls are made: so is the course */
void m627_BowserMake(void)
{
    M627PARAM own;
    HuVecF pos;

    if (!bpOn(627) || m627Body) {
        return;
    }
    pbCreate(M627_SCALE, 0, 1);
    if (pb.mdl < 0) {
        return;
    }
    Hu3DModelShadowSet(pb.mdl);
    pbShow(0);
    memset(&own, 0, sizeof(own));
    own.height = 150.0f;
    own.radius = M627_WIDE;
    m627Body = MgActorCreate(&own, pb.mdl);
    if (!m627Body) {
        return;
    }
    MgActorColMaskSet(m627Body, 1);
    MgActorColAttrSet(m627Body, 6);
    pos.x = -300.0f;
    pos.y = 1.0f;
    pos.z = 0.0f;
    MgActorPosSet(m627Body, &pos);
    F32AT(m627Body, 108) = 0.0f;
    pb.pos = pos;
}

static void m627Break(void)
{
    u32 course = U32AT(m627S6, 0x2C), b = 0;
    f32 a = F32AT(m627Body, 104) * 0.0174533f;
    f32 x = F32AT(m627Body, 80) + M627_REACH * (f32)sin(a), z = F32AT(m627Body, 88) + M627_REACH * (f32)cos(a), dx, dz;
    s32 i;

    for (i = 0; i < S16AT(course, 0); i++) {
        b = U32AT(course, 4) + i * 24;
        dx = x - F32AT(b, 4);
        dz = z - F32AT(b, 12);
        if ((U16AT(b, 0) & 1) && dx * dx + dz * dz < M627_HIT_R2) {
            break;
        }
    }
    if (i >= S16AT(course, 0)) {
        return;
    }
    S16AT(b, 20) = Hu3DModelLink(S16AT(course, 12));
    Hu3DModelPosSet(S16AT(b, 20), F32AT(b, 4), F32AT(b, 8), F32AT(b, 12));
    Hu3DModelAttrReset(S16AT(b, 20), HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(S16AT(b, 20), HU3D_ATTR_DISPOFF);
    Hu3DMotionSet(S16AT(b, 20), 0);
    Hu3DMotionCalc(S16AT(b, 20));
    Hu3DModelCameraSet(S16AT(b, 20), 1);
    U16AT(b, 0) &= ~1;
    MgActorColMapMaskSet(S16AT(b, 2), MgActorColMapMaskGet(S16AT(b, 2)) & ~1);
    if (U16AT(b, 0) == 0) {
        Hu3DModelAttrSet(S16AT(b, 16), HU3D_ATTR_DISPOFF);
    }
    else {
        Hu3DModelCameraSet(S16AT(b, 16), U16AT(b, 0));
    }
    Mp6HuAudFXPlayVolPan(1808, 127, 48);
}

/* the computer: the next block below the ball, the nearest to the ball's line first */
static s32 m627Com(f32 *sx, f32 *sz)
{
    u32 course = U32AT(m627S6, 0x2C), ball = U32AT(U32AT(m627S6, 8), 0), b;
    f32 bx = F32AT(ball, 80), bz = F32AT(ball, 88), x, z, d, best = 100000.0f, gx = 0.0f, gz = 0.0f;
    s32 i, found = 0;

    for (i = 0; i < S16AT(course, 0); i++) {
        b = U32AT(course, 4) + i * 24;
        if (!(U16AT(b, 0) & 1) || F32AT(b, 12) < bz + 20.0f) {
            continue;
        }
        x = F32AT(b, 4) - bx;
        d = (F32AT(b, 12) - bz) + 1.5f * (x < 0.0f ? -x : x);
        if (d < best) {
            best = d;
            gx = F32AT(b, 4);
            gz = F32AT(b, 12);
            found = 1;
        }
    }
    *sx = *sz = 0.0f;
    if (!found) {
        return 0;
    }
    x = gx - F32AT(m627Body, 80);
    z = gz - F32AT(m627Body, 88);
    d = bpDist(x, z);
    if (d > 1.0f) {
        F32AT(m627Body, 104) = bpAngle(x, z);
    }
    if (d < 105.0f) {
        return 1;
    }
    *sx = x / d;
    *sz = z / d;
    return 0;
}

/* the computer gets around what it can't break: a step to the side when it does not get on */
static f32 m627OldX, m627OldZ;
static s32 m627Stuck, m627Side;

static void m627Free(f32 *sx, f32 *sz)
{
    f32 x = F32AT(m627Body, 80), z = F32AT(m627Body, 88), t;

    if (m627Side == 0) {
        if (bpDist(x - m627OldX, z - m627OldZ) < 3.0f && bpDist(*sx, *sz) > 0.1f) {
            if (++m627Stuck > 12) {
                m627Stuck = 0;
                m627Side = (frandmod(2) ? 1 : -1) * (25 + (s32)frandmod(25));
            }
        }
        else {
            m627Stuck = 0;
        }
    }
    else {
        t = *sx;
        *sx = m627Side > 0 ? *sz : -*sz;
        *sz = m627Side > 0 ? -t : t;
        m627Side += m627Side > 0 ? -1 : 1;
    }
    m627OldX = x;
    m627OldZ = z;
}

static void m627Play(void)
{
    f32 sx = bp.sx, sz = bp.sz, len, speed = M627_SPEED;
    s32 hit = (bp.down & PAD_BUTTON_A) != 0;

    if (m627Hit > 0) {
        m627Hit++;
        if (m627Hit == M627_HIT_AT) {
            m627Break();
        }
        if (m627Hit > M627_HIT_TIME) {
            m627Hit = 0;
        }
        return;
    }
    if (bp.com) {
        hit = m627Com(&sx, &sz);
        m627Free(&sx, &sz);
        speed = M627_COM_SPEED;
    }
    if (hit) {
        m627Hit = 1;
        pbAct(BPM_PUNCH, M627_HIT_TIME, 12.0f, 1.0f);
        return;
    }
    len = bpDist(sx, sz);
    if (len < 0.05f) {
        pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
        return;
    }
    if (len > 1.0f) {
        len = 1.0f;
    }
    F32AT(m627Body, 104) = bpAngle(sx, sz);
    F32AT(m627Body, 100) = speed * len;
    pbMotSet(BPM_WALK, 1, 0.0f, 1.0f + len);
}

/* 1508: MP6's camera looks for the player of the left side */
void m627_BowserCam(u32 cam)
{
    f32 d;
    HuVecF up;

    if (!bpOn(627) || !m627Body) {
        return;
    }
    /* a bit ahead of him, and it follows softly */
    d = F32AT(m627Body, 88) - F32AT(cam, 32);
    if (F32AT(m627Body, 88) < 0.0f) {
        d = -F32AT(cam, 32);
    }
    d = bpClamp(d * 0.12f, -13.0f, 13.0f);
    F32AT(cam, 32) += d;
    F32AT(cam, 4) = F32AT(m627S5, 0xE08);
    F32AT(cam, 8) = F32AT(cam, 32) + F32AT(m627S5, 0xE0C);
    up = VECAT(m627S5, 0xE10);
    { HuVecF cp_ = VECAT(cam, 0), ct_ = VECAT(cam, 24); Hu3DCameraPosSetV(1, &cp_, &up, &ct_); }
}

/* 2CC, every frame before the actors move */
void m627_BowserFrame(void)
{
    s32 mode;
    HuVecF pos;

    if (!bpOn(627)) {
        return;
    }
    bpPad();
    if (!m627Body) {
        return;
    }
    mode = MgSeqModeGet();
    if (mode != m627Mode) {
        m627Mode = mode;
        m627End = 0;
        if (mode == BP_SEQ_MAIN) {
            MgActorColAttrReset(m627Body, 6);
            F32AT(m627Body, 108) = 150.0f;
        }
        else if (mode == BP_SEQ_FINISH) {
            MgActorColAttrSet(m627Body, 4);
            pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
        }
        else if (mode == BP_SEQ_WINNER) {
            if (S16AT(m627S6, 0x10) == 0) {
                pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
            }
            else {
                pbAct(BPM_HIT, 60, 0.0f, 1.0f);
            }
        }
    }
    m627End++;
    if (mode < BP_SEQ_MAIN) {
        /* he waits where he starts; the camera is there after two seconds */
        if (m627End == 1) {
            pbShow(1);
        }
        F32AT(m627Body, 104) = 0.0f;
    }
    else if (mode == BP_SEQ_MAIN) {
        m627Play();
    }
    else if (mode == 7 && m627End == 140 && S16AT(m627S6, 0x10) != -1) {
        if (S16AT(m627S6, 0x10) == 0) {
            pos.x = 0.0f;
            pos.y = 1.0f;
            pos.z = 1420.0f;
            MgActorPosSet(m627Body, &pos);
            F32AT(m627Body, 104) = 0.0f;
        }
        else {
            pbShow(0);
        }
    }
    /* the actor puts the model on its place, so only the moves are left to do here */
    if (pb.once > 0 && --pb.once == 0 && mode < BP_SEQ_WINNER) {
        pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
    }
}

#ifdef __cplusplus
}
#endif
