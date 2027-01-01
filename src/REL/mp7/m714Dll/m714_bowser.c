#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Kart Wheeled (m714) with Bowser in his Clown Car.
 *
 * The four heroes race as in Mario Party 7: five laps, tap A to drive. Kyle's design: nobody is knocked out.
 *  - Bowser hovers over the track in the Koopa Clown Car. The stick flies it, its shadow shows the spot, and A
 *    drops an oil slick there. Three slicks at most: a fourth one dries the oldest;
 *  - a kart that drives into a slick spins around for a second and loses its speed.
 * Laps and time are MP7's. The winner is safe from Bowser, and so is every hero who was on the last lap by
 * then (M714_SAFE_LAPS). With no controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m714_recomp.c), s6 = m714_s6:
 *  karts at s6 +56 + 4 i: +2 player, +112 laps driven, +152 heading (radians, 0 = +x), +160 push,
 *   +164 x y z, +176 / +184 speed x / z, +188 speed (38 at most), +208 actor, +216 next track point;
 *  track points at s6 +0x467C (x y z), their number at s6 +18644; s6 +72 (s16) the winner, -1 = none.
 * Hooks in m714_recomp.c: m714_BowserMain in the game's main process (m714_f1_204), m714_BowserKart at the
 * start of a kart's drive (m714_f1_7D20; r4 = who drives: 0 player, 1 computer, 3 = rolls out). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"

#define KART(s6, i) U32AT(s6, 56 + (i) * 4)

/* tuning (Kyle can change these after playtesting) */
#define M714_SLICKS 3
#define M714_SLICK_R 150.0f
#define M714_SPIN 60        /* a spin: 1 second */
#define M714_SAFE 75        /* no new spin this long after one */
#define M714_COOL 90        /* between two drops */
#define M714_FALL 24        /* a drop's fall */
#define M714_CAR_SPEED 34.0f /* a kart does 38 */
#define M714_CAR_Y 420.0f
#define M714_CAR_SCALE 2.6f
#define M714_SAFE_LAPS 4    /* laps a hero needs when the winner is home (MP7: only the winner) */

extern u8 m714_GwPlayer7[];
extern int Mp7HuAudFXPlay(int seId);

static s32 m714State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m714Made;
static s16 m714Car;
static s16 m714Mot[2];
static s16 m714Draw;
static HuVecF m714Slick[M714_SLICKS];
static s32 m714SlickAge[M714_SLICKS]; /* 0 none, else frames it is there */
static HuVecF m714Drop;
static s32 m714Fall; /* frames until the drop lands, 0 none */
static s32 m714Cool;
static s32 m714Throw;
static s32 m714Spin[4];
static s32 m714Safe[4];
static f32 m714TrackY;
static f32 m714VX, m714VZ;
static s32 m714ComT;
static s32 m714End;
static s32 m714Spins;
static s32 m714Time;

static s32 m714BowserOn(void)
{
    if (m714State == 0) {
        m714State = BowserModeMp7Take(714) ? 1 : -1;
    }
    return m714State > 0;
}

/* m714_f1_7D20: a kart drives; the answer is who drives it */
u32 m714_BowserKart(u32 kart, u32 how)
{
    s32 i, k;

    if (!m714BowserOn() || !m714Made || how > 1) {
        return how;
    }
    i = S16AT(kart, 2) & 3;
    if (m714Spin[i] > 0) {
        m714Spin[i]--;
        F32AT(kart, 152) += 12.0f / 57.29578f; /* two turns a second */
        F32AT(kart, 160) = 0.0f;
        F32AT(kart, 176) *= 0.965f;
        F32AT(kart, 184) *= 0.965f;
        return 3;
    }
    if (m714Safe[i] > 0) {
        m714Safe[i]--;
        return how;
    }
    for (k = 0; k < M714_SLICKS; k++) {
        if (m714SlickAge[k] > 0
            && bbDist(F32AT(kart, 164) - m714Slick[k].x, F32AT(kart, 172) - m714Slick[k].z) < M714_SLICK_R) {
            m714Spin[i] = M714_SPIN;
            m714Safe[i] = M714_SAFE;
            m714Spins++;
            Mp7HuAudFXPlay(1395); /* the karts' own bump */
            omVibrate((s16)i, 20, 4, 4);
            OSReport("m714 bowser: player %d slipped\n", i);
            break;
        }
    }
    return how;
}

static void m714DrawFunc(HU3DMODEL *model, Mtx mtx)
{
    s32 i;
    f32 r;

    if (MgSeqModeGet() != 5) {
        return;
    }
    bdBegin(mtx, 0);
    for (i = 0; i < M714_SLICKS; i++) {
        if (m714SlickAge[i] > 0) {
            r = m714SlickAge[i] < 12 ? m714SlickAge[i] / 12.0f : 1.0f;
            bdColor(18, 8, 28, 225);
            bdDisc(m714Slick[i].x, m714TrackY + 6.0f, m714Slick[i].z, M714_SLICK_R * r, 0.07f);
            bdColor(120, 70, 190, 110);
            bdDisc(m714Slick[i].x - 30.0f, m714TrackY + 9.0f, m714Slick[i].z - 25.0f, M714_SLICK_R * 0.5f * r, 0.1f);
            bdColor(230, 210, 255, 130);
            bdDisc(m714Slick[i].x - 45.0f, m714TrackY + 12.0f, m714Slick[i].z - 45.0f, M714_SLICK_R * 0.16f * r, 0.0f);
        }
    }
    bdColor(0, 0, 0, m714Cool > 0 ? 70 : 120);
    bdDisc(bb.pos.x, m714TrackY + 14.0f, bb.pos.z, 120.0f, 0.0f);
    if (m714Cool == 0) {
        bdColor(255, 60, 40, 200);
        bdRing(bb.pos.x, m714TrackY + 16.0f, bb.pos.z, 128.0f, 144.0f);
    }
    if (m714Fall > 0) {
        r = m714Fall / (f32)M714_FALL;
        bdColor(18, 8, 28, 255);
        bdDisc(m714Drop.x, m714TrackY + M714_CAR_Y * r * r, m714Drop.z, 55.0f, 0.12f);
    }
}

static void m714CarCreate(void)
{
    static const s32 file[2] = { DATA_MAKE_NUM(DATADIR_M450, 0x35), DATA_MAKE_NUM(DATADIR_M450, 0x36) }; /* sits; throws */
    s32 i;
    void *data;

    memset(&bb, 0, sizeof(bb));
    bb.boltMdl = -1;
    bb.com = !BowserModePadSynced();
    m714Mot[0] = m714Mot[1] = -1;
    data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_M450, 0x2C), HU_MEMNUM_OVL, HEAP_MODEL);
    bb.mdl = data == NULL ? -1 : Hu3DModelCreate(data);
    data = bb.mdl < 0 ? NULL : HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_M450, 0x2D), HU_MEMNUM_OVL, HEAP_MODEL);
    m714Car = data == NULL ? -1 : Hu3DModelCreate(data);
    if (m714Car < 0) {
        /* no memory: the shadow, the ring and the oil are drawn by the game itself, so he still plays */
        OSReport("m714 bowser: no Clown Car model\n");
        if (bb.mdl >= 0) {
            Hu3DModelKill(bb.mdl);
        }
        bb.mdl = bbNoModel();
        m714Car = bbNoModel();
        HuDataDirClose(DATADIR_M450);
        return;
    }
    for (i = 0; i < 2; i++) {
        data = HuDataReadNumHeapShortForce(file[i], HU_MEMNUM_OVL, HEAP_MODEL);
        m714Mot[i] = data == NULL ? -1 : Hu3DJointMotion(bb.mdl, data);
    }
    if (m714Mot[0] >= 0) {
        Hu3DMotionSet(bb.mdl, m714Mot[0]);
        Hu3DModelAttrSet(bb.mdl, HU3D_MOTATTR_LOOP);
    }
    Hu3DModelAttrSet(m714Car, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(m714Car, HU3D_ATTR_NOCULL);
    Hu3DModelScaleSet(m714Car, M714_CAR_SCALE, M714_CAR_SCALE, M714_CAR_SCALE);
    Hu3DModelHookSet(m714Car, (char *)"g000i00-itemhook_A", bb.mdl);
    Hu3DModelLayerSet(m714Car, 3);
    Hu3DModelLayerSet(bb.mdl, 3);
    HuDataDirClose(DATADIR_M450);
}

/* the computer flies ahead of the leader and drops where the kart will be */
static void m714ComPlay(u32 s6)
{
    s32 i, who = 0, n = S32AT(s6, 18644), pt;
    f32 best = -1.0f, d;
    u32 way;

    for (i = 0; i < 4; i++) {
        d = S32AT(KART(s6, i), 112) * 1000.0f + S32AT(KART(s6, i), 216);
        if (d > best) {
            best = d;
            who = i;
        }
    }
    pt = n > 0 ? (S32AT(KART(s6, who), 216) + 2) % n : 0;
    way = s6 + 0x467C + pt * 12;
    d = bbComGo(F32AT(way, 0), F32AT(way, 8), 60.0f);
    if (m714ComT > 0) {
        m714ComT--;
    }
    else if (d < 160.0f && m714Cool == 0) {
        bb.btn |= PAD_BUTTON_A;
        m714ComT = 180 + frandmod(240);
    }
}

static void m714Play(u32 s6)
{
    s32 i, old = 0;

    m714Time++;
    bbPadRead();
    if (bb.com) {
        m714ComPlay(s6);
    }
    m714VX += (bb.sx * M714_CAR_SPEED - m714VX) * 0.12f;
    m714VZ += (bb.sz * M714_CAR_SPEED - m714VZ) * 0.12f;
    bb.pos.x += m714VX;
    bb.pos.z += m714VZ;
    if (bb.pos.x < -2300.0f) bb.pos.x = -2300.0f;
    if (bb.pos.x > 2300.0f) bb.pos.x = 2300.0f;
    if (bb.pos.z < -1900.0f) bb.pos.z = -1900.0f;
    if (bb.pos.z > 1900.0f) bb.pos.z = 1900.0f;
    if (m714Cool > 0) {
        m714Cool--;
    }
    if ((bb.btn & PAD_BUTTON_A) && m714Cool == 0) {
        m714Cool = M714_COOL;
        m714Fall = M714_FALL;
        m714Drop = bb.pos;
        m714Throw = 40;
        if (m714Mot[1] >= 0) {
            Hu3DModelAttrReset(bb.mdl, HU3D_MOTATTR_LOOP);
            Hu3DMotionShiftSet(bb.mdl, m714Mot[1], 0.0f, 6.0f, HU3D_MOTATTR_NONE);
        }
    }
    if (m714Throw > 0 && --m714Throw == 0 && m714Mot[0] >= 0) {
        Hu3DMotionShiftSet(bb.mdl, m714Mot[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    for (i = 0; i < M714_SLICKS; i++) {
        if (m714SlickAge[i] > 0) {
            m714SlickAge[i]++;
        }
        if (m714SlickAge[i] == 0 || (m714SlickAge[old] != 0 && m714SlickAge[i] > m714SlickAge[old])) {
            old = i;
        }
    }
    if (m714Fall > 0 && --m714Fall == 0) {
        m714Slick[old] = m714Drop;
        m714SlickAge[old] = 1;
        Mp7HuAudFXPlay(1395);
    }
    BowserModeLiveInfo(0, (m714Cool + 59) / 60);
    for (i = 0, old = 0; i < M714_SLICKS; i++) {
        old += m714SlickAge[i] > 0;
    }
    BowserModeLiveInfo(1, old);
    BowserModeLiveInfo(2, m714Spins);
    for (i = 0, old = 0; i < 4; i++) {
        if (S32AT(KART(s6, i), 112) > old) {
            old = S32AT(KART(s6, i), 112);
        }
    }
    BowserModeLiveInfo(3, old);
}

/* the race is over: MP7 pays the winner; who was on the last lap is safe too */
static void m714Finish(u32 s6)
{
    s32 i, slot;

    if (S16AT(s6, 72) == -1) {
        return; /* time over: nobody is safe */
    }
    for (i = 0; i < 4; i++) {
        slot = S16AT(KART(s6, i), 2) & 3;
        OSReport("m714 bowser: player %d laps %d\n", slot, S32AT(KART(s6, i), 112));
        if (S32AT(KART(s6, i), 112) >= M714_SAFE_LAPS && !_CheckFlag(FLAG_ID_MAKE(1, 12))) {
            *(s16 *)&m714_GwPlayer7[slot * 0x110 + 0x32] = 10;
        }
    }
}

/* m714_f1_204, once a frame */
void m714_BowserMain(u32 s6)
{
    s32 i, mode;
    f32 hover;

    if (!m714BowserOn()) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (KART(s6, i) == 0) {
            return;
        }
    }
    if (S32AT(s6, 18644) <= 0) {
        return;
    }
    if (!m714Made) {
        m714Made = 1;
        m714CarCreate();
        m714Draw = bdCreate(m714DrawFunc, 2, 1);
        m714ComT = 240;
        m714TrackY = F32AT(s6, 0x467C + 4);
        bb.pos.z = -300.0f;
    }
    if (bb.mdl < 0 || m714Car < 0) {
        return;
    }
    mode = MgSeqModeGet();
    if (mode == 5) {
        m714Play(s6);
    }
    else if (mode > 5 && !m714End) {
        m714End = 1;
        m714Finish(s6);
    }
    if (mode >= 7) {
        Hu3DModelAttrSet(m714Car, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(bb.mdl, HU3D_ATTR_DISPOFF);
        return;
    }
    hover = 25.0f * bdSin(m714Time % 90, 90);
    Hu3DModelPosSet(m714Car, bb.pos.x, m714TrackY + M714_CAR_Y + hover, bb.pos.z);
    Hu3DModelRotSet(m714Car, m714VZ * 0.5f, 0.0f, -m714VX * 0.5f);
}

#ifdef __cplusplus
}
#endif
