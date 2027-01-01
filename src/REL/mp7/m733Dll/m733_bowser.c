#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Pogo-a-Go-Go (m733), Bowser spins the platform.
 *
 * Bowser has the solo seat in the middle, and all four heroes hop on the platform. Kyle's design:
 *  - L and R spin the platform as in Mario Party 7; Bowser sits in the middle and turns with it;
 *  - hold A: he breathes fire out to the edge, straight ahead of him. It is a wall across the platform, so the
 *    heroes have to move along with the spin. Touching it is a knockout. It lasts 4 seconds and takes as long to
 *    come back (A let go early = the rest is kept);
 *  - Bowser wins when all four are out, the heroes win when one still hops at the end of the time.
 * With no controller synced to the app the computer spins (MP7's own) and breathes fire.
 *
 * The fourth hero (bowser_seat.h): MP7 keeps its data for three hoppers, so he is played here with the same
 * collision, the same hop and the same steps. A computer hero there only steps away from the fire and the holes.
 *
 * Read from the recompiled code (m733_recomp.c), s6 = m733_s6:
 *  s6 +1136 how far the platform has turned, +64 / +68 its speed left / right, +1148 the solo's seat, +1640 solo is a
 *   computer, +1724 the solo won, +1748 solo character, +1800 his six moves, +1916 his model, +1928 + 4 i the three
 *   actors (out below y -40), +0x702 + 2 i their pogo sticks, +324 + 12 i their first spots, +0x708 + 12 (i + 1) moves.
 * Hooks in m733_recomp.c: m733_BowserFourth (m733_f1_3E4 after the third actor), m733_BowserIn / m733_BowserOut round
 * m733_f1_7458 (every frame) and m733_f1_228C (play), m733_BowserStands (228C, "all three are out"),
 * m733_BowserLineup (63E4), m733_BowserPrize (7124). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_seat.h"

#define ACTOR(s6, i) (PpcEraActorToNative(U32AT(s6, 1928 + (i) * 4)))

/* tuning (Kyle can change these after playtesting) */
#define M733_FIRE 240        /* 4 seconds of fire, and as long to come back */
#define M733_FIRE_IN 130.0f  /* from here ... */
#define M733_FIRE_OUT 640.0f /* ... to the edge */
#define M733_FIRE_W 55.0f    /* half its width */
#define M733_FIRE_H 260.0f
#define M733_EDGE 620.0f
#define M733_HOP 10.0f       /* MP7's step, a frame in the air */
#define M733_HOPD 7.1f

extern void *m733_DataSelHeapReadNum(s32 num, s32 mallocNo, HeapID heap);
extern u8 m733_GwPlayer7[];

static s32 m733State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m733Depth;
static MGACTOR *m733Four;
static s16 m733Pogo = -1;  /* the fourth's pogo stick */
static s16 m733Char = -1;  /* his model */
static s16 m733CharNo;
static s32 m733Step;       /* 0 in the air, 1 on the ground: the stick bends, 2 jumping off */
static f32 m733DirX;
static f32 m733DirZ;
static f32 m733MotT;
static s32 m733Placed;
static s32 m733Fly[4];     /* > 0: thrown by the fire */
static HuVecF m733FlyV[4];
static s32 m733Fuel = M733_FIRE;
static s32 m733Empty;
static s32 m733Fire;       /* frames the fire is on */
static s32 m733ComT;
static s32 m733End;
static s32 m733LogT;
static s32 m733S6;

static s32 m733BowserOn(void)
{
    if (m733State == 0) {
        m733State = BowserModeMp7Take(733) ? 1 : -1;
        if (m733State > 0) {
            bsInit();
        }
    }
    return m733State > 0;
}

/* the fire: rows of flames, drawn in the platform's turn */
static void m733FireDraw(HU3DMODEL *model, Mtx mtx)
{
    f32 s, c, r, w, y, len;
    s32 i, k;

    if (m733Fire <= 0 || bb.mdl < 0) {
        return;
    }
    len = m733Fire < 14 ? m733Fire / 14.0f : 1.0f;
    s = (f32)sin(bb.rot * 0.0174533f);
    c = (f32)cos(bb.rot * 0.0174533f);
    bdBegin(mtx, 1);
    bdColor(255, 90, 10, 110);
    bdRect(s * (M733_FIRE_IN + (M733_FIRE_OUT - M733_FIRE_IN) * len * 0.5f), 56.0f,
        c * (M733_FIRE_IN + (M733_FIRE_OUT - M733_FIRE_IN) * len * 0.5f), M733_FIRE_W, (M733_FIRE_OUT - M733_FIRE_IN) * len * 0.5f, bb.rot);
    for (i = 0; i < 22; i++) {
        r = M733_FIRE_IN + (M733_FIRE_OUT - M733_FIRE_IN) * len * ((i + (m733Fire % 6) / 6.0f) / 22.0f);
        for (k = 0; k < 3; k++) {
            w = M733_FIRE_W * (k == 0 ? 1.0f : (k == 1 ? 0.7f : 0.38f)) * (0.55f + 0.45f * i / 22.0f);
            y = (90.0f + frandmod(100)) * (k == 0 ? 1.0f : (k == 1 ? 0.75f : 0.5f)) * (0.6f + 0.5f * i / 22.0f);
            bdColor(255, k == 0 ? 60 : (k == 1 ? 140 : 235), k == 2 ? 120 : 10, k == 0 ? 90 : 120);
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
            GXPosition3f32(s * r + c * w, 55.0f, c * r - s * w);
            GXPosition3f32(s * r - c * w, 55.0f, c * r + s * w);
            GXPosition3f32(s * (r + 25.0f), 55.0f + y, c * (r + 25.0f));
            GXEnd();
        }
    }
}

/* m733_f1_3E4, after MP7 made its three hoppers; param = the one it used (radius, height, collision number) */
void m733_BowserFourth(u32 s6, u32 param, u32 names)
{
    MGACTOR_PARAM own;
    void *data;
    s32 last;

    if (!m733BowserOn()) {
        return;
    }
    m733S6 = s6;
    memset(&own, 0, sizeof(own));
    own.height = F32AT(param, 0); own.radius = F32AT(param, 4); own.param = S32AT(param, 8); own.type = S32AT(param, 12); own.attr = U32AT(param, 20); own.correctHookParam = S32AT(param, 24);
    own.param++;
    own.type++;
    own.narrowHook = NULL;
    m733CharNo = S16AT(s6, 1748);
    last = m733CharNo == 7 || m733CharNo == 9 || m733CharNo == 11;
    data = m733_DataSelHeapReadNum(last ? 7274509 : 7274508, HU_MEMNUM_OVL, HEAP_MODEL);
    m733Pogo = data ? Hu3DModelCreate(data) : -1;
    m733Char = S16AT(s6, 1916);
    if (m733Pogo >= 0) {
        m733Four = MgActorCreate(&own, m733Pogo);
        MgPlayerDespawnSet(m733Four);
        Hu3DModelHookSet(m733Pogo, (char *)PpcMemPtr(U32AT(names, last ? 4 : 0), 1u), m733Char);
        Hu3DModelLayerSet(m733Pogo, 5);
        Hu3DModelShadowSet(m733Pogo);
        Hu3DModelAttrSet(m733Pogo, HU3D_ATTR_DISPOFF);
        CharMotionSet(m733CharNo, S16AT(s6, 0x708));
        Hu3DModelAttrReset(m733Char, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(m733Char, HU3D_MOTATTR_LOOP);
        Hu3DModelRotSet(m733Char, 0.0f, 0.0f, 0.0f);
        Hu3DModelPosSet(m733Char, 0.0f, 0.0f, 0.0f);
    }
    /* from here the game moves Bowser's model where it means the solo's */
    bbCreate(1.0f, 0.0f, 0);
    if (bb.mdl >= 0) {
        bbStepSet(BBS_OFF);
        S16AT(s6, 1916) = bb.mdl;
        bb.pos.y = 50.0f;
        bbPut();
    }
    bdCreate(m733FireDraw, 6, 1);
}

static s32 m733Floor(f32 x, f32 z)
{
    MGACTOR_COLMAP_POLY poly;
    HuVecF top, bottom;

    top.x = bottom.x = x;
    top.z = bottom.z = z;
    top.y = 120.0f;
    bottom.y = -300.0f;
    return MgActorColMapPolyGet(&top, &bottom, 0xFFFFFFFF, &poly) != 0;
}

/* solid ground for a hop's landing, with room round it */
static s32 m733FloorSafe(f32 x, f32 z)
{
    return m733Floor(x, z) && m733Floor(x + 45.0f, z) && m733Floor(x - 45.0f, z) && m733Floor(x, z + 45.0f) && m733Floor(x, z - 45.0f);
}

/* the fourth starts on solid floor, as far from the others as there is */
static void m733Place(u32 s6)
{
    HuVecF pos;
    f32 a, r, d, near, best = -1.0f;
    s32 i, k, n;

    pos.x = pos.z = 0.0f;
    pos.y = F32AT(s6, 324 + 4);
    for (i = 0; i < 24; i++) {
        for (k = 0; k < 2; k++) {
            a = i * 15.0f * 0.0174533f;
            r = k ? 430.0f : 340.0f;
            if (!m733FloorSafe((f32)sin(a) * r, (f32)cos(a) * r)) {
                continue;
            }
            near = 100000.0f;
            for (n = 0; n < 3; n++) {
                d = bbDist((f32)sin(a) * r - ACTOR(s6, n)->pos.x, (f32)cos(a) * r - ACTOR(s6, n)->pos.z);
                near = d < near ? d : near;
            }
            if (near > best) {
                best = near;
                pos.x = (f32)sin(a) * r;
                pos.z = (f32)cos(a) * r;
            }
        }
    }
    if (best < 0.0f) {
        pos.x = 0.0f;
        pos.z = 400.0f;
    }
    MgPlayerSpawnSet(m733Four, &pos);
    MgActorPosSet(m733Four, &pos);
    Hu3DModelAttrReset(m733Pogo, HU3D_ATTR_DISPOFF);
    m733Placed = 1;
    OSReport("m733 bowser: fourth hero at %d %d %d (free %d)\n", (s32)pos.x, (s32)pos.y, (s32)pos.z, (s32)best);
}

/* TRUE = this spot will be in the fire soon */
static s32 m733InFire(f32 x, f32 z, f32 more)
{
    f32 s = (f32)sin(bb.rot * 0.0174533f), c = (f32)cos(bb.rot * 0.0174533f);
    f32 ahead = x * s + z * c, side = x * c - z * s;

    return ahead > M733_FIRE_IN - 40.0f && ahead < M733_FIRE_OUT + 40.0f && side < M733_FIRE_W + more && side > -M733_FIRE_W - more;
}

static void m733FourSteer(void)
{
    static const f32 dirX[8] = { 0.0f, 1.0f, 0.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f };
    static const f32 dirZ[8] = { 1.0f, 0.0f, -1.0f, 0.0f, 1.0f, -1.0f, 1.0f, -1.0f };
    s32 i, k, x = 0, z = 0, p = bs.port;
    f32 nx, nz, d, score, best;

    if (!bs.com) {
        x = HuPadStkX[p] > 28 || (HuPadBtn[p] & PAD_BUTTON_RIGHT) ? 1 : (HuPadStkX[p] < -28 || (HuPadBtn[p] & PAD_BUTTON_LEFT) ? -1 : 0);
        z = HuPadStkY[p] > 28 || (HuPadBtn[p] & PAD_BUTTON_UP) ? -1 : (HuPadStkY[p] < -28 || (HuPadBtn[p] & PAD_BUTTON_DOWN) ? 1 : 0);
    }
    else {
        /* the computer: the neighbouring spot that is solid, out of the fire and near the middle ring */
        best = -100000.0f;
        for (k = -1; k < 8; k++) {
            nx = m733Four->pos.x + (k < 0 ? 0.0f : dirX[k] * (k < 4 ? 250.0f : 180.0f));
            nz = m733Four->pos.z + (k < 0 ? 0.0f : dirZ[k] * (k < 4 ? 250.0f : 180.0f));
            d = bbDist(nx, nz);
            score = (f32)frandmod(60) - (d > 420.0f ? d - 420.0f : 420.0f - d) * 0.3f;
            score -= m733FloorSafe(nx, nz) ? 0.0f : 500.0f;
            score -= d < 220.0f || d > 580.0f ? 400.0f : 0.0f;
            score -= m733InFire(nx, nz, 90.0f) ? 800.0f : 0.0f;
            for (i = 0; i < 3; i++) {
                if (bbDist(ACTOR(m733S6, i)->pos.x - nx, ACTOR(m733S6, i)->pos.z - nz) < 110.0f) {
                    score -= 150.0f;
                }
            }
            if (score > best) {
                best = score;
                x = k < 0 ? 0 : (s32)dirX[k];
                z = k < 0 ? 0 : (s32)dirZ[k];
            }
        }
    }
    m733DirX = x * (z ? M733_HOPD : M733_HOP);
    m733DirZ = z * (x ? M733_HOPD : M733_HOP);
    if (x || z) {
        MgActorRotYSet(m733Four, bbAngle((f32)x, (f32)z));
    }
}

/* the fourth's hop: MP7's own bend, jump and step (m733_f1_84E4 and 228C) */
static void m733FourRun(s32 play)
{
    HuVecF pos;
    f32 g, v, d;

    if (m733Four == NULL || m733Fly[3] > 0 || m733Four->pos.y < -40.0f) {
        return;
    }
    if (m733Step == 2 && m733Four->pos.y > 40.002f) {
        m733Step = 0;
    }
    if (m733Step == 0 && m733Four->pos.y <= 40.002f && m733Four->colMesh <= 1) {
        m733Step = 1;
        Hu3DModelAttrReset(m733Pogo, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(m733Pogo, HU3D_MOTATTR_LOOP);
        Hu3DMotionTimeSet(m733Pogo, 30.0f);
        m733DirX = m733DirZ = 0.0f;
        CharModelLandDustCreate(m733CharNo, &m733Four->pos);
    }
    else if (m733Step == 1 && Hu3DMotionEndCheck(m733Pogo)) {
        g = m733Four->gravity;
        v = 0.0f;
        if (g != 0.0f) {
            v = g + g * (-1.0f + sqrtf(1.0f + 8.0f * (17000.0f / g))) * 0.5f;
        }
        MgActorVelYSet(m733Four, v);
        m733Step = 2;
        if (play) {
            m733FourSteer();
        }
    }
    if (m733Step != 1 && (m733DirX != 0.0f || m733DirZ != 0.0f)) {
        MgActorPosGet(m733Four, &pos);
        pos.x += m733DirX;
        pos.z += m733DirZ;
        d = bbDist(pos.x, pos.z);
        if (d > M733_EDGE || d < 165.0f) { /* the railing, and Bowser in the middle */
            m733DirX = -m733DirX;
            m733DirZ = -m733DirZ;
            pos.x += m733DirX * 2.0f;
            pos.z += m733DirZ * 2.0f;
        }
        MgActorPosSetRaw(m733Four, &pos);
    }
}

static MGACTOR *m733Actor(s32 i)
{
    return i < 3 ? ACTOR(m733S6, i) : m733Four;
}

static s32 m733Stands(s32 i)
{
    MGACTOR *actor = m733Actor(i);

    return actor != NULL && m733Fly[i] == 0 && actor->pos.y >= -40.0f;
}

static void m733FireRun(u32 s6)
{
    s32 i, hold = 0;
    MGACTOR *actor;

    if (bb.com) {
        /* the computer: fire when somebody is just ahead of him, in turns */
        if (m733ComT > 0) {
            m733ComT--;
        }
        if (m733Fire > 0) {
            hold = m733ComT > 0;
            if (!hold) {
                m733ComT = 200;
            }
        }
        else if (m733ComT == 0 && !m733Empty) {
            for (i = 0; i < 4; i++) {
                if (m733Stands(i) && m733InFire(m733Actor(i)->pos.x, m733Actor(i)->pos.z, 150.0f)) {
                    hold = 1;
                    m733ComT = 90 + frandmod(130);
                    break;
                }
            }
        }
    }
    else {
        hold = (bs.btn & PAD_BUTTON_A) != 0;
    }
    if (hold && !m733Empty && m733Fuel > 0) {
        if (m733Fire == 0) {
            HuAudFXPlay(1469);
            bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 20.0f, 1.0f);
        }
        m733Fire++;
        if (--m733Fuel == 0) {
            m733Empty = 1;
        }
    }
    else {
        if (m733Fire > 0) {
            m733Fire = 0;
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
        if (m733Fuel < M733_FIRE) {
            m733Fuel++;
        }
        if (m733Empty && m733Fuel >= M733_FIRE) {
            m733Empty = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        actor = m733Actor(i);
        if (m733Fire < 10 || !m733Stands(i) || actor->pos.y > 50.0f + M733_FIRE_H || !m733InFire(actor->pos.x, actor->pos.z, 0.0f)) {
            continue;
        }
        m733Fly[i] = 1;
        m733FlyV[i].x = actor->pos.x / bbDist(actor->pos.x, actor->pos.z) * 9.0f;
        m733FlyV[i].z = actor->pos.z / bbDist(actor->pos.x, actor->pos.z) * 9.0f;
        m733FlyV[i].y = 24.0f;
        OSReport("m733 bowser: burnt %d\n", i);
    }
}

/* a burnt hero flies off the platform */
static void m733FlyRun(void)
{
    s32 i;
    HuVecF pos;
    MGACTOR *actor;

    for (i = 0; i < 4; i++) {
        actor = m733Actor(i);
        if (m733Fly[i] == 0 || actor == NULL) {
            continue;
        }
        if (++m733Fly[i] < 90) {
            MgActorPosGet(actor, &pos);
            pos.x += m733FlyV[i].x;
            pos.y += m733FlyV[i].y;
            pos.z += m733FlyV[i].z;
            m733FlyV[i].y -= 1.2f;
            MgActorPosSetRaw(actor, &pos);
            MgActorVelYSet(actor, 0.0f);
            MgActorRotYSet(actor, m733Fly[i] * 24.0f);
        }
    }
}

/* start of m733_f1_7458 (every frame) and of 228C (play) */
void m733_BowserIn(u32 s6, s32 main)
{
    if (!m733BowserOn() || bb.mdl < 0) {
        return;
    }
    if (main && m733Four != NULL) {
        bsPadRead();
        if (MgSeqModeGet() != 5) {
            bs.btn = bs.down = 0;
        }
    }
    if (m733Depth++ == 0) {
        bsPadIn();
    }
    if (!main) {
        U32AT(s6, 1640) = bb.com; /* the computer spins when Bowser has no controller */
    }
}

/* and their end */
void m733_BowserOut(u32 s6, s32 main)
{
    s32 mode, i, seat, alive = 0;

    if (!m733BowserOn() || m733Depth == 0) {
        return;
    }
    if (--m733Depth == 0) {
        bsPadOut();
    }
    if (!main || m733Four == NULL || bb.mdl < 0) {
        return;
    }
    mode = MgSeqModeGet();
    if (!m733Placed && m733Actor(0)->pos.y != 0.0f && F32AT(s6, 324) != 0.0f) {
        m733Place(s6);
    }
    if (m733Char >= 0) {
        /* his model was made for the solo's lean: keep his own move going */
        m733MotT += 1.0f;
        if (m733MotT >= Hu3DMotionMaxTimeGet(m733Char)) {
            m733MotT = 0.0f;
        }
        if (mode < 7) {
            Hu3DMotionTimeSet(m733Char, m733MotT);
        }
    }
    if (mode >= 7) {
        return;
    }
    if (m733Placed) {
        m733FourRun(mode == 5);
    }
    bb.rot = F32AT(s6, 1136);
    while (bb.rot >= 360.0f) {
        bb.rot -= 360.0f;
    }
    Hu3DMotionSpeedSet(bb.mdl, 1.0f);
    if (mode == 5) {
        m733FireRun(s6);
    }
    else if (mode > 5) {
        m733Fire = 0;
    }
    m733FlyRun();
    bb.pos.x = bb.pos.z = 0.0f;
    bb.pos.y = 50.0f;
    bbPut();
    for (i = 0; i < 4; i++) {
        /* the seats' bits: the first three actors are MP7's team, which skips the solo's seat */
        seat = i < 3 ? S32AT(s6, 0x47C + (i + 1) * 4) & 3 : bs.seat;
        alive |= m733Stands(i) << seat;
    }
    if (mode == 5 && m733Placed) {
        boOut(~alive);
    }
    if (mode == 5) {
        BowserModeLiveInfo(0, m733Fuel * 100 / M733_FIRE);
        BowserModeLiveInfo(1, (m733Fire > 0 ? 1 : 0) | (m733Empty ? 2 : 0));
        BowserModeLiveInfo(2, alive);
        BowserModeLiveInfo(3, (s32)(bb.rot / 2.0f));
        if (++m733LogT >= 120) {
            m733LogT = 0;
            OSReport("m733 bowser: turn %d fuel %d alive %x fourth %d %d %d\n", (s32)bb.rot, m733Fuel, alive, (s32)m733Four->pos.x,
                (s32)m733Four->pos.y, (s32)m733Four->pos.z);
        }
    }
}

/* m733_f1_228C: MP7's three are out; TRUE = the fourth isn't */
s32 m733_BowserStands(void)
{
    return m733BowserOn() && m733Four != NULL && m733Four->pos.y >= -40.0f;
}

/* m733_f1_63E4 at the lineup: the fourth beside the three; Bowser is where the solo stands */
void m733_BowserLineup(u32 s6, s32 frame)
{
    s32 won = S32AT(s6, 1724);

    if (!m733BowserOn() || bb.mdl < 0 || frame != 60) {
        return;
    }
    m733End = 1;
    if (m733Pogo >= 0) {
        Hu3DModelHookReset(m733Pogo);
        Hu3DModelAttrSet(m733Pogo, HU3D_ATTR_DISPOFF);
    }
    Hu3DModelPosSet(m733Char, 330.0f, 50.0f, 60.0f);
    Hu3DModelRotSet(m733Char, 0.0f, -20.0f, 0.0f);
    if (won) {
        Hu3DModelAttrSet(m733Char, HU3D_ATTR_DISPOFF); /* the three float past in bubbles; he fell */
    }
    bb.rot = 0.0f;
    Hu3DModelRotSet(bb.mdl, 0.0f, 0.0f, 0.0f);
    Hu3DMotionSpeedSet(bb.mdl, 1.0f);
    bbMotSet(won ? BBM_LAUGH : BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
}

/* m733_f1_7124, the winners: TRUE = done here (MP7 pays the solo or the three) */
s32 m733_BowserPrize(u32 s6)
{
    s32 i, won = S32AT(s6, 1724);

    if (!m733BowserOn()) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = won ? 0 : 10;
    }
    if (won) {
        MgSeqDrawSet();
    }
    else {
        MgSeqWinnerSet(GWPlayerCfg[0].character, GWPlayerCfg[1].character, GWPlayerCfg[2].character, GWPlayerCfg[3].character);
        for (i = 0; i < 3; i++) {
            CharMotionShiftSet(S16AT(s6, 0x6D4 + (i + 1) * 2), S16AT(s6, 0x708 + (i + 1) * 12 + 6), 0.0f, 8.0f, 0);
        }
        CharMotionShiftSet(m733CharNo, S16AT(s6, 0x708 + 6), 0.0f, 8.0f, 0);
    }
    return 1;
}

#ifdef __cplusplus
}
#endif
