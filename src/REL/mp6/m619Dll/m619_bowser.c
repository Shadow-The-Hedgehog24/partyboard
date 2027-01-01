#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Blooper Scooper (m619).
 *
 * Bowser rides on the Giant Blooper in the middle of the whirlpool:
 *  - L and R choose which way the water turns. It takes a moment to turn round.
 *  - The left stick moves a target over the water. A: a tentacle comes up there, its bubbles show the place for 1.5
 *    seconds first; two at once at most. B: he throws a barrel there.
 *  - X: the whirlpool pulls harder for 2 seconds, then it needs 10 to recharge.
 *  - The swimming, the stun and the 30 seconds are Mario Party 6's own. He wins when all four are gone.
 *
 * Read from the recompiled code (m619_recomp.c), w = the game's memory: +0 the four heroes (+276 place, +336 1 =
 *  gone), +20 the Blooper = b (b + 1376 its model, b + 176 four tentacles of 252 bytes, b + 1384 which of Mario Party
 *  6's own tentacle waves comes next), +1432 the barrels (24 of 232 bytes from + 44 on), +7286 1 = the water turns.
 *  A tentacle: +200 place, +224 what it does (102 = nothing, 0 bubbles .. 4 stands, 100 goes down), +228 frames of
 *  that, +232 kind (0 follows a hero, 1 and 2 circle; ours is 3), +236 how thick, +248 1 = it shall go.
 *  A barrel: +0 place, +100 its body for the collisions, +184 how thick, +204 in use, +224 / +228 models. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M619_SCALE 0.8f
#define M619_AIM 11.0f       /* the target's speed */
#define M619_TENTACLES 2     /* up at once */
#define M619_STAND 100       /* frames a tentacle stays up */
#define M619_BARREL 120      /* frames between two barrels */
#define M619_FLY 40          /* frames a barrel flies */
#define M619_PULL 1.6f       /* X: so much more pull a frame (the water itself pulls 2) */
#define M619_PULL_TIME 120
#define M619_PULL_WAIT 600
#define M619_TURN 0.03f      /* how fast the water turns round (from 1 to -1) */
#define M619_BLOOPER 330.0f  /* the Blooper's height, if its model can't tell */

extern int Mp6HuAudFXPlay(int seId);

static u32 m619Work;
static f32 m619AimX;
static f32 m619AimZ = 400.0f;
static f32 m619Dir = 1.0f;    /* the water: 1 as in Mario Party 6, -1 the other way */
static f32 m619Want = 1.0f;
static f32 m619Top;
static s32 m619Pull;          /* frames of X left */
static s32 m619PullWait;
static s32 m619BarrelWait;
static s32 m619Next;          /* frames until the next tentacle */
static s32 m619Throw;         /* 1 = B was pressed */
static u32 m619Fly;           /* the barrel in the air */
static s32 m619FlyT;
static f32 m619FlyX;
static f32 m619FlyZ;
static s32 m619Used;
static s32 m619Time;
static s32 m619ComT;
static s32 m619ComHero;
static f32 m619Spin;
static s32 m619End;

s32 m619_BowserOn(void)
{
    return bpOn(619);
}

/* where he aims, arrows for the way the water turns, and the strong pull */
static void m619Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i;
    f32 a, r, y = 6.0f, s, c, d;

    if (MgSeqModeGet() != BP_SEQ_MAIN) {
        return;
    }
    bdBegin(mtx, 0);
    d = m619Dir < 0.0f ? 14.0f : -14.0f;
    bdColor(255, 255, 255, (s32)(m619Dir * m619Dir * 110.0f));
    GXBegin(GX_TRIANGLES, GX_VTXFMT0, 24);
    for (i = 0; i < 8; i++) {
        a = m619Spin + i * 0.785398f;
        s = (f32)sin(a);
        c = (f32)cos(a);
        r = 590.0f;
        GXPosition3f32((r - 16.0f) * s, y, (r - 16.0f) * c);
        GXPosition3f32((r + 16.0f) * s, y, (r + 16.0f) * c);
        GXPosition3f32(r * (f32)sin(a + d * 0.006f), y, r * (f32)cos(a + d * 0.006f));
    }
    GXEnd();
    if (m619Pull > 0) {
        bdColor(255, 60, 30, 90);
        for (i = 0; i < 3; i++) {
            r = 560.0f - (f32)((m619Time * 6 + i * 120) % 360);
            bdRing(0.0f, y, 0.0f, r, r + 14.0f);
        }
    }
    bdColor(230, 40, 20, 200);
    bdRing(m619AimX, y + 2.0f, m619AimZ, 44.0f, 54.0f);
    bdDisc(m619AimX, y + 2.0f, m619AimZ, 10.0f, 0.0f);
}

/* the end of the setup */
void m619_BowserMake(u32 w)
{
    if (!bpOn(619)) {
        return;
    }
    m619Work = w;
    S32AT(w, 20 + 1384) = 2; /* no waves of its own: Bowser calls the tentacles */
    m619Top = pbTopGet(S16AT(w, 20 + 1376), M619_BLOOPER);
    pbCreate(M619_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 3);
    }
    pbShow(0);
    bdCreate(m619Draw, 4, 1);
}

/* the water's push on something at pos, after Mario Party 6's own: the other way round, and the strong pull */
void m619_BowserFlow(u32 pos)
{
    f32 x = F32AT(pos, 0), z = F32AT(pos, 8), r, t, pull;

    if (!bpOn(619)) {
        return;
    }
    r = bpDist(x, z);
    if (r < 1.0f) {
        return;
    }
    x /= r;
    z /= r;
    t = (1.0f - m619Dir) * 6.28319f * r / 600.0f;
    pull = m619Pull > 0 ? M619_PULL : 0.0f;
    F32AT(pos, 0) += t * z - pull * x;
    F32AT(pos, 8) -= t * x + pull * z;
}

static s32 m619Alive(void)
{
    s32 i, alive = 0;

    for (i = 0; i < 4; i++) {
        if (U32AT(m619Work, i * 4) != 0 && S32AT(U32AT(m619Work, i * 4), 336) == 0) {
            alive |= 1 << i;
        }
        else {
            BowserModeHeroOut(i);
        }
    }
    return alive;
}

/* the computer: follows somebody with the target and uses what is ready */
static void m619Com(s32 alive, s32 free)
{
    u32 hero;
    f32 x, z, r;

    if (alive == 0) {
        return;
    }
    m619ComT--;
    if (m619ComT <= 0 || !(alive & (1 << m619ComHero))) {
        m619ComT = 90 + frandmod(60);
        do {
            m619ComHero = frandmod(4);
        } while (!(alive & (1 << m619ComHero)));
        if (frandmod(3) == 0) {
            bp.down |= m619Want > 0.0f ? PAD_TRIGGER_L : PAD_TRIGGER_R;
        }
    }
    hero = U32AT(m619Work, m619ComHero * 4);
    x = F32AT(hero, 276) - m619AimX;
    z = F32AT(hero, 284) - m619AimZ;
    r = bpDist(x, z);
    if (r > 20.0f) {
        bp.sx = x / r * 0.7f;
        bp.sz = z / r * 0.7f;
    }
    if (r < 90.0f && m619ComT < 60 && frandmod(20) == 0) {
        bp.down |= (free && frandmod(3) != 0) ? PAD_BUTTON_A : PAD_BUTTON_B;
    }
    if (m619PullWait <= 0 && r < 140.0f && frandmod(150) == 0) {
        bp.down |= PAD_BUTTON_X;
    }
}

/* every frame. Returns the tentacle that starts now (the game puts it among the bodies that collide), 0 = none */
u32 m619_BowserFrame(u32 b)
{
    s32 i, alive, up = 0, mode = MgSeqModeGet();
    u32 t, idle = 0, start = 0;
    f32 r;

    if (!bpOn(619)) {
        return 0;
    }
    bpPad();
    m619Time++;
    alive = m619Alive();
    for (i = 0; i < 4; i++) {
        t = b + 176 + i * 252;
        if (S32AT(t, 224) == 102) {
            idle = t;
        }
        else {
            up++;
            if (S32AT(t, 224) == 4 && S32AT(t, 228) >= M619_STAND) {
                S32AT(t, 224) = 100;
            }
        }
    }
    if (mode == BP_SEQ_MAIN) {
        if (bp.com) {
            m619Com(alive, idle != 0 && up < M619_TENTACLES);
        }
        r = bpDist(bp.sx, bp.sz);
        r = r > 1.0f ? 1.0f / r : 1.0f;
        m619AimX += bp.sx * r * M619_AIM;
        m619AimZ += bp.sz * r * M619_AIM;
        r = bpDist(m619AimX, m619AimZ);
        if (r > 550.0f || (r < 230.0f && r > 1.0f)) {
            r = (r > 550.0f ? 550.0f : 230.0f) / r;
            m619AimX *= r;
            m619AimZ *= r;
        }
        if (bp.down & PAD_TRIGGER_R) {
            m619Want = 1.0f;
        }
        if (bp.down & PAD_TRIGGER_L) {
            m619Want = -1.0f;
        }
        if (m619Next > 0) {
            m619Next--;
        }
        if ((bp.down & PAD_BUTTON_A) && idle != 0 && up < M619_TENTACLES && m619Next == 0) {
            start = idle;
            m619Next = 20;
            S32AT(start, 224) = 0;
            S32AT(start, 232) = 3;
            F32AT(start, 200) = m619AimX;
            F32AT(start, 204) = -130.0f;
            F32AT(start, 208) = m619AimZ;
            up++;
            pbAct(BPM_PUNCH, 40, 10.0f, 1.0f);
        }
        if (m619BarrelWait > 0) {
            m619BarrelWait--;
        }
        if ((bp.down & PAD_BUTTON_B) && m619BarrelWait == 0 && m619Fly == 0) {
            m619Throw = 1;
            m619BarrelWait = M619_BARREL;
            pbAct(BPM_PUNCH, 40, 10.0f, 1.3f);
        }
        if (m619PullWait > 0) {
            m619PullWait--;
        }
        if ((bp.down & PAD_BUTTON_X) && m619PullWait == 0) {
            m619Pull = M619_PULL_TIME;
            m619PullWait = M619_PULL_TIME + M619_PULL_WAIT;
            pbAct(BPM_LAUGH, 100, 0.0f, 1.0f);
            Mp6HuAudFXPlay(1767);
        }
    }
    if (m619Pull > 0) {
        m619Pull = mode == BP_SEQ_MAIN ? m619Pull - 1 : 0;
    }
    m619Dir += bpClamp(m619Want - m619Dir, -M619_TURN, M619_TURN);
    m619Spin -= m619Dir * 0.02f;
    /* he stands on the Blooper, which goes up and down */
    pb.pos.x = pb.pos.z = 0.0f;
    pb.pos.y = Hu3DData[S16AT(b, 1376)].pos.y + m619Top * Hu3DData[S16AT(b, 1376)].scale.y - 15.0f;
    pb.rot += bpDiff(mode == BP_SEQ_MAIN ? bpAngle(m619AimX, m619AimZ) : 0.0f, pb.rot) * 0.12f;
    pbShow(!(Hu3DData[S16AT(b, 1376)].attr & HU3D_ATTR_DISPOFF));
    if (mode >= BP_SEQ_FINISH && !m619End) {
        m619End = 1;
        pbAct(alive == 0 ? BPM_LAUGH : BPM_HIT, 100, 0.0f, 1.0f);
    }
    pbPut();
    BowserModeLiveInfo(0, alive);
    BowserModeLiveInfo(1, (M619_TENTACLES - up > 0 ? M619_TENTACLES - up : 0) + (m619Want > 0.0f ? 4 : 0) + (m619Pull > 0 ? 8 : 0));
    BowserModeLiveInfo(2, 100 - m619PullWait * 100 / (M619_PULL_TIME + M619_PULL_WAIT));
    BowserModeLiveInfo(3, 100 - m619BarrelWait * 100 / M619_BARREL);
    return start;
}

/* every frame in place of the barrels that float in by themselves. 0 = the normal game, 1 = nothing to do,
 * 2 = make a barrel, then m619_BowserThrown says which, 3 = *barrel has landed */
s32 m619_BowserBarrel(u32 list, u32 *barrel)
{
    s32 i;
    f32 t;

    if (!bpOn(619)) {
        return 0;
    }
    if (m619Throw) {
        m619Throw = 0;
        m619Used = 0;
        for (i = 0; i < 24; i++) {
            if (S32AT(list + 44 + i * 232, 204) != 0) {
                m619Used |= 1 << i;
            }
        }
        return 2;
    }
    if (m619Fly == 0) {
        return 1;
    }
    m619FlyT++;
    if (m619FlyT < M619_FLY) {
        t = (f32)m619FlyT / M619_FLY;
        Hu3DModelPosSet(S16AT(m619Fly, 224), m619FlyX * t, pb.pos.y * (1.0f - t) + 700.0f * t * (1.0f - t) + 60.0f * (1.0f - t),
            m619FlyZ * t);
        Hu3DModelRotSet(S16AT(m619Fly, 224), m619FlyT * 14.0f, F32AT(m619Fly, 16), 0.0f);
        return 1;
    }
    *barrel = m619Fly;
    m619Fly = 0;
    return 3;
}

/* the new barrel, taken out of the bodies that collide until it lands. 0 = there was no room for one */
u32 m619_BowserThrown(u32 list)
{
    s32 i;
    u32 b;

    for (i = 0; i < 24; i++) {
        b = list + 44 + i * 232;
        if (S32AT(b, 204) != 0 && !(m619Used & (1 << i))) {
            m619Fly = b;
            m619FlyT = 0;
            m619FlyX = m619AimX;
            m619FlyZ = m619AimZ;
            F32AT(b, 0) = m619AimX;
            F32AT(b, 4) = 0.0f;
            F32AT(b, 8) = m619AimZ;
            Hu3DModelAttrSet(S16AT(b, 228), HU3D_ATTR_DISPOFF);
            Hu3DModelPosSet(S16AT(b, 224), 0.0f, pb.pos.y + 60.0f, 0.0f);
            return b;
        }
    }
    return 0;
}

/* the game takes all barrels away: one in the air has no body to take out */
void m619_BowserClear(void)
{
    if (bpOn(619) && m619Fly != 0) {
        S32AT(m619Fly, 204) = 0;
        Hu3DModelAttrSet(S16AT(m619Fly, 224), HU3D_ATTR_DISPOFF);
        m619Fly = 0;
    }
}

#ifdef __cplusplus
}
#endif
