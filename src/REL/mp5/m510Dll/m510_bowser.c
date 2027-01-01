#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Dinger Derby (m510).
 *
 * Bowser is the pitcher. The four pitching machines are gone, he stands on a mound in the middle, far enough back
 * for all four batters to read his wind-up, and throws one ball into each lane at the same time.
 *  - A normal, B fast, X slow, Y screwball. A quick wind-up is a slow ball, a long one a fast ball, as in Mario Party 5.
 *  - He has Mario Party 5's own 30 pitches (15 normal, 8 fast, 5 slow, 2 screwballs). How many of each are left is only
 *    in the companion app. After about a second the game throws one of the rest for him.
 *  - Every hit is a point for the heroes, every ball that is not hit a point for Bowser. Most points win; the heroes
 *    win a tie (60 to 60).
 *
 * Read from the recompiled code (m510_recomp.c): W = the game's memory block. W+12 the sequence step (4 = the game runs),
 *  W+9480 pitches left, W+9516 the record. Player i at W+28+i*2176: +280 his pitching machine (+4 state, 1 = a pitch
 *  starts, 2 = wind-up, 3 = the ball leaves, +6 frames in it, +8 / +12 models, +32 kind of ball, +40 where the ball is,
 *  +36 a pitch is asked for), +340 three balls of 592
 *  bytes (from +4: +4 state, 3 = he has hit it, +12 in use), +268 he has won, +2164 his points. Kinds: 0 screwball, 1 slow, 2 normal, 3 fast. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/window.h"
#include "stdio.h"

/* tuning (Kyle can change these after playtesting) */
#define M510_SCALE 1.4f
#define M510_X 400.0f
#define M510_Z -420.0f      /* the machines stood at -250 */
#define M510_MOUND 34.0f    /* how high the mound is */
#define M510_AUTO_TIME 60   /* frames until the game throws for him */
#define M510_SPREAD_Z 900.0f /* here every ball is in the middle of its lane */
#define M510_AI_MIN 8
#define M510_AI_MAX 40

#define M510_MOTFIST 34.0f /* the frame of the punch where the arm is out */

typedef struct {
    s16 left[4]; /* of each kind */
    s16 total;
    s16 time;
    s16 ai;
    s16 state;  /* the first machine's state in the last frame */
    s16 thrown; /* balls thrown so far (four per pitch) */
    s16 heroes;
    s16 bowser;
    s16 end;
    s16 win;
    HuVecF hand;
} M510BOWSER;

static M510BOWSER m510B;
static char m510Text[64];

static const u16 m510Btn[4] = { PAD_BUTTON_Y, PAD_BUTTON_X, PAD_BUTTON_A, PAD_BUTTON_B };
static const s16 m510Wind[4] = { 60, 20, 30, 40 }; /* the game's own wind-ups */

#define M510_P(w, i) ((w) + 28 + (i) * 2176)

s32 m510_BowserOn(void)
{
    return bpOn(510);
}

static void m510MoundDraw(HU3DMODEL *model, Mtx mtx)
{
    s32 i;

    bdBegin(mtx, 0);
    for (i = 0; i < 6; i++) {
        bdColor(150 + i * 8, 96 + i * 6, 56 + i * 4, 255);
        bdDisc(M510_X, 2.0f + M510_MOUND * i / 5.0f, M510_Z, 230.0f - i * 16.0f, 0.0f);
    }
    bdColor(240, 240, 232, 255);
    bdRect(M510_X, M510_MOUND + 4.0f, M510_Z + 60.0f, 44.0f, 8.0f, 0.0f);
}

static void m510Score(void)
{
    f32 size[2];
    s32 h = m510B.heroes, b = m510B.bowser;

    if (m510B.win < 0) {
        HuWinMesMaxSizeGet(1, size, PPC_INTERN_MES_PTR("Heroes 000   Bowser 000"));
        m510B.win = HuWinCreate(-10000.0f, 28.0f, size[0], size[1], 0);
        if (m510B.win < 0) {
            return;
        }
        HuWinMesSpeedSet(m510B.win, 0);
    }
    sprintf(m510Text, "Heroes %d   Bowser %d", h, b);
    HuWinMesSet(m510B.win, PPC_INTERN_MES_PTR(m510Text));
}

/* everything of the game is there */
void m510_BowserMake(u32 w)
{
    s32 i;

    if (!bpOn(510)) {
        return;
    }
    memset(&m510B, 0, sizeof(m510B));
    m510B.win = -1;
    m510B.left[0] = 2;
    m510B.left[1] = 5;
    m510B.left[2] = 15;
    m510B.left[3] = 8;
    m510B.total = 30;
    m510B.time = M510_AUTO_TIME;
    m510B.ai = M510_AI_MAX;
    for (i = 0; i < 4; i++) {
        Hu3DModelAttrSet(S16AT(M510_P(w, i), 288), HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(S16AT(M510_P(w, i), 292), HU3D_ATTR_DISPOFF);
    }
    S32AT(w, 9516) = 9999; /* no new record here */
    bdCreate(m510MoundDraw, 0, 1);
    pbCreate(M510_SCALE, 0, 1);
    pb.pos.x = M510_X;
    pb.pos.y = M510_MOUND + 4.0f;
    pb.pos.z = M510_Z;
    if (pb.mdl >= 0) {
        Hu3DModelShadowSet(pb.mdl);
    }
    m510B.hand.x = M510_X - 30.0f * M510_SCALE;
    m510B.hand.y = pb.pos.y + 190.0f * M510_SCALE;
    m510B.hand.z = M510_Z + 90.0f * M510_SCALE;
}

/* one of the pitches that are left */
static s32 m510Random(void)
{
    s32 i, n = m510B.total > 0 ? frandmod(m510B.total) : 0;

    for (i = 0; i < 4; i++) {
        if (n < m510B.left[i]) {
            return i;
        }
        n -= m510B.left[i];
    }
    return 2;
}

/* all four lanes are ready: which ball comes next? -1 = he has not picked one yet */
s32 m510_BowserPick(void)
{
    s32 i, kind = -1;

    if (bp.com) {
        if (--m510B.ai <= 0) {
            kind = m510Random();
        }
    }
    else {
        for (i = 0; i < 4; i++) {
            if ((bp.down & m510Btn[i]) && m510B.left[i] > 0) {
                kind = i;
                break;
            }
        }
    }
    if (--m510B.time <= 0 && kind < 0) {
        kind = m510Random();
    }
    if (kind >= 0) {
        if (m510B.left[kind] > 0) {
            m510B.left[kind]--;
        }
        if (m510B.total > 0) {
            m510B.total--;
        }
        m510B.thrown += 4;
        m510B.time = M510_AUTO_TIME;
        m510B.ai = M510_AI_MIN + frandmod(M510_AI_MAX - M510_AI_MIN);
    }
    return kind;
}

/* a point of a ball's way from the machine to the batter: it starts in his hand and is in its lane at M510_SPREAD_Z */
void m510_BowserPath(u32 pos)
{
        f32 t;

    if (!bpOn(510)) {
        return;
    }
    t = bpClamp((F32AT(pos, 8) + 250.0f) / (M510_SPREAD_Z + 250.0f), 0.0f, 1.0f);
    F32AT(pos, 0) = m510B.hand.x + (F32AT(pos, 0) - m510B.hand.x) * t;
    F32AT(pos, 4) = m510B.hand.y + (F32AT(pos, 4) - m510B.hand.y) * t;
    F32AT(pos, 8) += (m510B.hand.z + 250.0f) * (1.0f - t);
}

/* a machine has moved: the ball waits in Bowser's hand */
void m510_BowserHand(u32 machine)
{
    if (!bpOn(510)) {
        return;
    }
    F32AT(machine, 40) = m510B.hand.x;
    F32AT(machine, 44) = m510B.hand.y;
    F32AT(machine, 48) = m510B.hand.z;
}

/* who has won: all four heroes or nobody */
void m510_BowserResult(u32 w)
{
    s32 i, win;

    if (!bpOn(510)) {
        return;
    }
    win = m510B.heroes >= m510B.bowser;
    for (i = 0; i < 4; i++) {
        S32AT(M510_P(w, i), 268) = win;
    }
}

/* every frame */
void m510_BowserFrame(u32 w)
{
    s32 i, k, open, state, kind, sum, miss, mode = MgSeqModeGet();
    u32 p;

    if (!bpOn(510)) {
        return;
    }
    bpPad();
    state = S16AT(M510_P(w, 0), 284);
    kind = S16AT(M510_P(w, 0), 312) & 3;
    if (state == 2 && m510B.state != 2) {
        pbAct(BPM_PUNCH, m510Wind[kind] + 40, 0.0f, M510_MOTFIST / (m510Wind[kind] + 3));
    }
    else if (state >= 3 && m510B.state == 2) {
        HuAudFXPlay(BOWSER_SE_GRUNT);
        if (pb.mdl >= 0) {
            Hu3DMotionSpeedSet(pb.mdl, 1.0f);
        }
    }
    m510B.state = state;
    if (mode >= BP_SEQ_START && mode <= BP_SEQ_FINISH) {
        sum = 0;
        open = 0;
        for (i = 0; i < 4; i++) {
            p = M510_P(w, i);
            sum += S16AT(p, 2164);
            open += S32AT(p, 316) != 0 || S16AT(p, 284) == 1;
            for (k = 0; k < 3; k++) {
                open += S32AT(p, 356 + k * 592) != 0 && S16AT(p, 348 + k * 592) != 3;
            }
        }
        miss = m510B.thrown - sum - open;
        if (miss < 0) {
            miss = 0;
        }
        if (m510B.win < 0 || sum != m510B.heroes || miss != m510B.bowser) {
            m510B.heroes = sum;
            m510B.bowser = miss;
            m510Score();
        }
    }
    if (mode >= BP_SEQ_FINISH && !m510B.end) {
        m510B.end = 1;
        m510B.bowser = m510B.thrown - m510B.heroes;
        m510Score();
        pbAct(m510B.heroes >= m510B.bowser ? BPM_HIT : BPM_LAUGH, 110, 0.0f, 1.0f);
        HuAudFXPlay(m510B.heroes >= m510B.bowser ? BOWSER_SE_UPSET : BOWSER_SE_LAUGH);
    }
    if (mode >= BP_SEQ_WINNER && m510B.win >= 0 && m510B.end == 1) {
        m510B.end = 2;
        HuWinKill(m510B.win);
    }
    pb.rot = 0.0f;
    pbPut();
    BowserModeLiveInfo(0, m510B.left[2] << 4 | m510B.left[3]);
    BowserModeLiveInfo(1, m510B.left[1] << 4 | m510B.left[0]);
    BowserModeLiveInfo(2, mode == BP_SEQ_MAIN ? m510B.time * 255 / M510_AUTO_TIME : 0);
    BowserModeLiveInfo(3, m510B.bowser);
}

#ifdef __cplusplus
}
#endif
