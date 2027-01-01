#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): The Final Countdown (m757) with Bowser on the panels.
 *
 * The four heroes play as in Mario Party 7: nine panels count down and drop, 30 seconds. Kyle's design:
 *  - Bowser walks on the panels with them, a little slower than a hero;
 *  - B: a punch, stronger than a hero's: it knocks everyone in front of him back;
 *  - A: jump, and A again in the air: a belly flop that takes 2 off the panel he lands on (and flattens a
 *    hero under him);
 *  - when he falls he is not out: after 3 seconds he leaps back up onto a panel. The heroes' punches and
 *    kicks shove him, so they can drop him.
 * A hero who falls is out. Every hero still standing when the time is up beats him; Bowser wins when all
 * four are out (MP7 stops at the last one standing, here the game goes on).
 * With no controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m757_recomp.c), s6 = m757_s6:
 *  +20 players left, +24 play frame, +32 result step; the 9 panels at +36 + 32 i: +12 +16 frames left (the
 *   number shown is frames / unit), +20 state (0 stands, 1 down below), +24 unit (80, 60 from frame 640, 40
 *   from 1240), +28 dropped (0 = heroes can stand on it); panel i is at x = (i % 3 - 1) * 300, z = (i / 3
 *   - 1) * 300, y = 0; players at +516 + 132 i: +0 MGPLAYER, +24 rank, +28 fallen (0 = no).
 * Hooks in m757_recomp.c: m757_BowserInit (end of the setup), m757_BowserMain (once a frame before MP7's
 * own code: 0 = "start" is shown, 1 = playing, 2 = results), m757_BowserLeft (how many are left, for the
 * end of the game) and m757_BowserPrize (what a hero is paid). */
#include "dolphin.h"
#include "ext_math.h"
#include "game/bowser_mode.h"
#include "game/data.h"
#include "game/hu3d.h"
#include "mp7/mp7compat.h"
#include "mp7/actman.h"
#include "../m757Dll/bowser_out.h"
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

#define PANEL(s6, i) ((s6) + 36 + (i) * 32)
#define PLAYER(s6, i) ((s6) + 516 + (i) * 132)
#define HERO(s6, i) (PpcEraPlayerToNative(U32AT(PLAYER(s6, i), 0)))
#define HEROOUT(s6, i) (S32AT(PLAYER(s6, i), 28) != 0)

/* tuning (Kyle can change these after playtesting) */
#define M757_SCALE 0.8f
#define M757_SPEED 9.5f        /* a hero runs 12.9 */
#define M757_JUMP 21.0f
#define M757_GRAVITY 1.0f
#define M757_FLOP_WAIT 10      /* frames he hangs in the air before the belly flop */
#define M757_FLOP_SPEED 34.0f
#define M757_FLOP_DOWN 36      /* frames he lies there */
#define M757_FLOP_COUNT 2      /* what a belly flop takes off the panel's number */
#define M757_FLOP_REACH 130.0f
#define M757_PUNCH_TIME 34
#define M757_PUNCH_FROM 7
#define M757_PUNCH_TO 15
#define M757_PUNCH_REACH 240.0f
#define M757_PUNCH_COOL 40
#define M757_BODY 105.0f       /* heroes can't walk through him */
#define M757_SHOVE 15.0f       /* a hero's punch or kick */
#define M757_SHOVE_REACH 190.0f
#define M757_BACK_TIME 180     /* 3 seconds until he leaps back up */
#define M757_LEAP_TIME 50

#define STATE_WALK 0
#define STATE_JUMP 1
#define STATE_FLOPWAIT 2
#define STATE_FLOP 3
#define STATE_FLOPDOWN 4
#define STATE_PUNCH 5
#define STATE_FALL 6
#define STATE_LEAP 7
#define STATE_END 8

#define MOT_IDLE 0
#define MOT_WALK 1
#define MOT_LAUGH 2
#define MOT_FLOP 3
#define MOT_PUNCH 4
#define MOT_NUM 5

static const s32 m757MotFile[MOT_NUM] = {
    DATA_MAKE_NUM(DATADIR_BKOOPA, 8),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1A), /* the Bowser Suit's walk (the same skeleton) */
    DATA_MAKE_NUM(DATADIR_BKOOPA, 11),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1E), /* the Suit's flatten: rears up 60-72 (his pose in the air: the Suit's
                                              * own jump moves up by itself), tips 85-105, flat at 117, up by 214 */
    DATA_MAKE_NUM(DATADIR_M458, 42),         /* his hit from Panel Panic (as on the board, v17z80) */
};

static s32 m757State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m757Com;
static s32 m757Laugh;
static s16 m757Mdl = -1;
static s16 m757Mot[MOT_NUM];
static s16 m757MotNow;
static s32 m757Step;
static s32 m757Time;
static s32 m757PunchCool;
static s32 m757PunchHit; /* heroes this punch already hit */
static s32 m757ShoveCool;
static HuVecF m757Pos;
static HuVecF m757From;
static HuVecF m757Goal;
static f32 m757VelY;
static f32 m757ShoveX;
static f32 m757ShoveZ;
static f32 m757Rot;
static s32 m757Flopped; /* panels a belly flop put out of step with MP7's speed-ups */
static s32 m757ComT;
static s32 m757ComJump;
static s32 m757ComPanel;
static s32 m757LogT;

s32 m757_BowserOn(void)
{
    if (m757State == 0) {
        m757State = BowserModeMp7Take(757) ? 1 : -1;
    }
    return m757State > 0;
}

static void m757MotSet(s32 mot, s32 attr, f32 time, f32 speed)
{
    if (m757Mdl < 0) {
        return;
    }
    if (m757Mot[mot] < 0) {
        mot = MOT_IDLE;
        attr = HU3D_MOTATTR_LOOP;
        time = 0.0f;
        speed = 1.0f;
    }
    if (m757Mot[mot] < 0 || (m757MotNow == mot && (attr & HU3D_MOTATTR_LOOP))) {
        return;
    }
    m757MotNow = (s16)mot;
    Hu3DModelAttrReset(m757Mdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSet(m757Mdl, m757Mot[mot], time, 6.0f, attr);
    Hu3DMotionSpeedSet(m757Mdl, speed);
}

static void m757NoDraw(HU3DMODEL *model, Mtx mtx)
{
}

void m757_BowserInit(void)
{
    s32 i;
    void *data;

    if (!m757_BowserOn()) {
        return;
    }
    m757Com = !BowserModePadSynced();
    m757MotNow = -1;
    m757ComPanel = 4;
    data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_BKOOPA, 7), HU_MEMNUM_OVL, HEAP_MODEL);
    m757Mdl = data == NULL ? -1 : Hu3DModelCreate(data);
    if (m757Mdl >= 0) {
        for (i = 0; i < MOT_NUM; i++) {
            data = HuDataReadNumHeapShortForce(m757MotFile[i], HU_MEMNUM_OVL, HEAP_MODEL);
            m757Mot[i] = data == NULL ? -1 : Hu3DJointMotion(m757Mdl, data);
            if (m757Mot[i] < 0) {
                OSReport("m757 bowser: motion %x not loaded\n", m757MotFile[i]);
            }
        }
        Hu3DModelScaleSet(m757Mdl, M757_SCALE, M757_SCALE, M757_SCALE);
        Hu3DModelShadowSet(m757Mdl);
        Hu3DModelAttrSet(m757Mdl, HU3D_ATTR_DISPOFF);
    }
    else {
        /* no memory: a model that draws nothing, so the game's rules go on without the picture */
        OSReport("m757 bowser: no memory for the model\n");
        for (i = 0; i < MOT_NUM; i++) {
            m757Mot[i] = -1;
        }
        m757Mdl = Hu3DHookFuncCreate(m757NoDraw);
    }
    HuDataDirClose(DATADIR_BKOOPA);
    OSReport("m757 bowser: %s\n", m757Com ? "the computer plays Bowser" : "Bowser plays");
}

/* the panel under a spot, -1 = beside the platform */
static s32 m757PanelAt(f32 x, f32 z)
{
    s32 col, row;

    if (x < -450.0f || x > 450.0f || z < -450.0f || z > 450.0f) {
        return -1;
    }
    col = x < -150.0f ? 0 : (x > 150.0f ? 2 : 1);
    row = z < -150.0f ? 0 : (z > 150.0f ? 2 : 1);
    return row * 3 + col;
}

static s32 m757Solid(u32 s6, s32 panel)
{
    return panel >= 0 && S32AT(PANEL(s6, panel), 20) == 0 && S32AT(PANEL(s6, panel), 28) == 0;
}

/* the number a panel shows, 0 = about to drop, -1 = gone */
static s32 m757Number(u32 s6, s32 panel)
{
    s32 unit = S32AT(PANEL(s6, panel), 24);
    s32 count = S32AT(PANEL(s6, panel), 16);

    if (!m757Solid(s6, panel)) {
        return -1;
    }
    return (count <= 0 || unit <= 0) ? 0 : (count + unit - 1) / unit;
}

static s32 m757Unit(u32 s6)
{
    s32 frame = S32AT(s6, 24);

    return frame > 1240 ? 40 : (frame > 640 ? 60 : 80);
}

/* MP7 speeds the numbers up at frames 640 and 1240, but only the panels that change their number on that
 * frame. The ones Bowser flopped on are out of step, so they follow here. */
static void m757PanelSync(u32 s6)
{
    s32 unit = m757Unit(s6);
    s32 i;

    for (i = 0; i < 9; i++) {
        if ((m757Flopped & (1 << i)) && S32AT(PANEL(s6, i), 24) > unit && m757Number(s6, i) > 0) {
            S32AT(PANEL(s6, i), 16) = m757Number(s6, i) * unit;
            S32AT(PANEL(s6, i), 24) = unit;
        }
    }
}

static f32 m757Angle(f32 x, f32 z)
{
    return (f32)(atan2(x, z) * 180.0 / 3.14159265);
}

static f32 m757Dist(f32 x, f32 z)
{
    return sqrtf(x * x + z * z);
}

static f32 m757AngleDiff(f32 a, f32 b)
{
    f32 d = a - b;

    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    return d;
}

static void m757StepSet(s32 step)
{
    m757Step = step;
    m757Time = 0;
}

static void m757FlopLand(u32 s6, s32 panel)
{
    s32 unit = m757Unit(s6);
    s32 n = m757Number(s6, panel) - M757_FLOP_COUNT;
    s32 i;

    if (S32AT(PANEL(s6, panel), 16) > 0) {
        S32AT(PANEL(s6, panel), 16) = (n > 0 ? n : 0) * unit; /* a full number: MP7 changes the picture now */
        S32AT(PANEL(s6, panel), 24) = unit;
        m757Flopped |= 1 << panel;
    }
    for (i = 0; i < 4; i++) {
        MGPLAYER *hero = HERO(s6, i);

        if (HEROOUT(s6, i) || hero->actor->pos.y > 60.0f) {
            continue;
        }
        if (m757Dist(hero->actor->pos.x - m757Pos.x, hero->actor->pos.z - m757Pos.z) < M757_FLOP_REACH
            && MgPlayerStunSet(hero, MGPLAYER_STUN_SQUISH, 0.0f, -1)) {
            MgPlayerVibAttrSet(hero, MGPLAYER_VIBATTR_SQUISH);
        }
    }
    OSReport("m757 bowser: belly flop on panel %d, %d left\n", panel, n > 0 ? n : 0);
}

static void m757PunchCheck(u32 s6)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        MGPLAYER *hero = HERO(s6, i);
        f32 dx = hero->actor->pos.x - m757Pos.x;
        f32 dz = hero->actor->pos.z - m757Pos.z;
        f32 dist = m757Dist(dx, dz);
        f32 angle = m757Angle(dx, dz);
        f32 diff = m757AngleDiff(angle, m757Rot);

        if (HEROOUT(s6, i) || (m757PunchHit & (1 << i)) || hero->actor->pos.y > 160.0f || hero->actor->pos.y < -40.0f) {
            continue;
        }
        if (dist > M757_PUNCH_REACH || (dist > M757_BODY && (diff > 65.0f || diff < -65.0f))) {
            continue;
        }
        if (MgPlayerStunSet(hero, MGPLAYER_STUN_KNOCKBACK, angle, -1)) {
            MgPlayerVibAttrSet(hero, MGPLAYER_VIBATTR_KNOCKBACK);
            m757PunchHit |= 1 << i;
        }
    }
}

/* heroes don't walk through him, and their punches and kicks shove him */
static void m757HeroTouch(u32 s6)
{
    s32 i;

    if (m757ShoveCool > 0) {
        m757ShoveCool--;
    }
    if (m757Pos.y < -20.0f || m757Pos.y > 120.0f) {
        return;
    }
    for (i = 0; i < 4; i++) {
        MGPLAYER *hero = HERO(s6, i);
        f32 dx = hero->actor->pos.x - m757Pos.x;
        f32 dz = hero->actor->pos.z - m757Pos.z;
        f32 dist = m757Dist(dx, dz);

        if (HEROOUT(s6, i) || hero->actor->pos.y < -40.0f || hero->actor->pos.y > 200.0f) {
            continue;
        }
        if (dist < 1.0f) {
            dx = 1.0f;
            dz = 0.0f;
            dist = 1.0f;
        }
        if (dist < M757_SHOVE_REACH && m757ShoveCool == 0
            && (hero->mode == MGPLAYER_MODE_PUNCH || hero->mode == MGPLAYER_MODE_KICK)
            && m757AngleDiff(m757Angle(-dx, -dz), hero->actor->rotY) < 60.0f
            && m757AngleDiff(m757Angle(-dx, -dz), hero->actor->rotY) > -60.0f) {
            m757ShoveX = -dx / dist * M757_SHOVE;
            m757ShoveZ = -dz / dist * M757_SHOVE;
            m757ShoveCool = 30;
        }
        if (dist < M757_BODY) {
            /* eased, so a hero is pushed aside and not thrown */
            hero->actor->pos.x += dx / dist * (M757_BODY - dist) * 0.5f;
            hero->actor->pos.z += dz / dist * (M757_BODY - dist) * 0.5f;
        }
    }
}

/* a good panel to stand on: a high number, close to a spot */
static s32 m757PanelBest(u32 s6, f32 x, f32 z)
{
    s32 i, best = -1;
    f32 score, bestScore = -100000.0f;

    for (i = 0; i < 9; i++) {
        s32 n = m757Number(s6, i);
        if (n < 1) {
            continue;
        }
        if (n > 4) {
            n = 4;
        }
        score = n * 220.0f - m757Dist((i % 3 - 1) * 300.0f - x, (i / 3 - 1) * 300.0f - z);
        if (score > bestScore) {
            bestScore = score;
            best = i;
        }
    }
    return best;
}

/* the computer's Bowser: goes for the closest hero, keeps off panels that are about to drop */
static void m757ComPlay(u32 s6, f32 *sx, f32 *sz, u16 *btn)
{
    s32 here = m757PanelAt(m757Pos.x, m757Pos.z);
    s32 i, who = -1;
    f32 dx, dz, dist, best = 100000.0f, gx, gz;

    for (i = 0; i < 4; i++) {
        MGPLAYER *hero = HERO(s6, i);
        if (HEROOUT(s6, i) || hero->actor->pos.y < -20.0f) {
            continue;
        }
        dist = m757Dist(hero->actor->pos.x - m757Pos.x, hero->actor->pos.z - m757Pos.z);
        if (dist < best) {
            best = dist;
            who = i;
        }
    }
    if (m757Step == STATE_JUMP) {
        if (m757ComJump == 2 && m757VelY < 2.0f && m757Solid(s6, here)) {
            *btn |= PAD_BUTTON_A; /* the belly flop */
            m757ComJump = 0;
        }
        gx = (m757ComPanel % 3 - 1) * 300.0f;
        gz = (m757ComPanel / 3 - 1) * 300.0f;
        dx = gx - m757Pos.x;
        dz = gz - m757Pos.z;
        dist = m757Dist(dx, dz);
        if (dist > 20.0f) {
            *sx = dx / dist;
            *sz = dz / dist;
        }
        return;
    }
    if (--m757ComT <= 0) {
        m757ComT = 20 + frandmod(20);
        m757ComPanel = m757PanelBest(s6, m757Pos.x, m757Pos.z);
        if (who >= 0 && best < 170.0f && here >= 0 && m757Number(s6, here) > 0 && frandmod(10) < 3) {
            m757ComJump = 2;
            m757ComPanel = here;
            *btn |= PAD_BUTTON_A;
            return;
        }
    }
    if (m757ComPanel < 0) {
        return;
    }
    if (who >= 0 && best < 200.0f && m757PunchCool == 0 && frandmod(12) == 0) {
        m757Rot = m757Angle(HERO(s6, who)->actor->pos.x - m757Pos.x, HERO(s6, who)->actor->pos.z - m757Pos.z);
        *btn |= PAD_BUTTON_B;
        return;
    }
    if (who >= 0 && here >= 0 && m757Number(s6, here) >= 2) {
        gx = HERO(s6, who)->actor->pos.x;
        gz = HERO(s6, who)->actor->pos.z;
        if (m757Number(s6, m757PanelAt(gx, gz) < 0 ? here : m757PanelAt(gx, gz)) < 2) {
            gx = (m757ComPanel % 3 - 1) * 300.0f;
            gz = (m757ComPanel / 3 - 1) * 300.0f;
        }
    }
    else {
        gx = (m757ComPanel % 3 - 1) * 300.0f;
        gz = (m757ComPanel / 3 - 1) * 300.0f;
    }
    dx = gx - m757Pos.x;
    dz = gz - m757Pos.z;
    dist = m757Dist(dx, dz);
    if (dist < 60.0f) {
        return;
    }
    *sx = dx / dist;
    *sz = dz / dist;
    if (!m757Solid(s6, m757PanelAt(m757Pos.x + *sx * 90.0f, m757Pos.z + *sz * 90.0f))) {
        m757ComJump = 1; /* over the hole */
        *btn |= PAD_BUTTON_A;
    }
}

static void m757Move(f32 sx, f32 sz, f32 rate)
{
    f32 mag = m757Dist(sx, sz);

    if (mag > 1.0f) {
        sx /= mag;
        sz /= mag;
    }
    if (mag > 0.05f) {
        m757Rot += m757AngleDiff(m757Angle(sx, sz), m757Rot) * 0.25f;
        m757Pos.x += sx * M757_SPEED * rate;
        m757Pos.z += sz * M757_SPEED * rate;
    }
}

static void m757Play(u32 s6)
{
    f32 sx = 0.0f, sz = 0.0f, t;
    u16 btn = 0;
    s32 panel;

    if (m757Com) {
        m757ComPlay(s6, &sx, &sz, &btn);
    }
    else {
        BowserModePadUpdate();
        btn = bowserPadBtnDown;
        if (bowserPadStkX > 12 || bowserPadStkX < -12 || bowserPadStkY > 12 || bowserPadStkY < -12) {
            sx = bowserPadStkX / 72.0f;
            sz = -bowserPadStkY / 72.0f;
        }
    }
    if (m757PunchCool > 0) {
        m757PunchCool--;
    }
    m757Time++;
    switch (m757Step) {
        case STATE_WALK:
            m757Move(sx, sz, 1.0f);
            if (sx != 0.0f || sz != 0.0f) {
                m757MotSet(MOT_WALK, HU3D_MOTATTR_LOOP, 0.0f, 1.5f);
            }
            else {
                m757MotSet(MOT_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
            }
            if (btn & PAD_BUTTON_A) {
                m757VelY = M757_JUMP;
                m757StepSet(STATE_JUMP);
                m757MotSet(MOT_FLOP, HU3D_MOTATTR_NONE, 58.0f, 0.3f);
            }
            else if ((btn & PAD_BUTTON_B) && m757PunchCool == 0) {
                m757PunchHit = 0;
                m757StepSet(STATE_PUNCH);
                m757MotSet(MOT_PUNCH, HU3D_MOTATTR_NONE, 10.0f, 1.6f);
            }
            break;
        case STATE_JUMP:
            m757Move(sx, sz, 0.9f);
            m757VelY -= M757_GRAVITY;
            m757Pos.y += m757VelY;
            if ((btn & PAD_BUTTON_A) && m757Pos.y > 40.0f) {
                m757StepSet(STATE_FLOPWAIT);
                m757MotSet(MOT_FLOP, HU3D_MOTATTR_NONE, 72.0f, 3.0f);
            }
            break;
        case STATE_FLOPWAIT:
            if (m757Time >= M757_FLOP_WAIT) {
                m757VelY = -M757_FLOP_SPEED;
                m757StepSet(STATE_FLOP);
            }
            break;
        case STATE_FLOP:
            m757Pos.y += m757VelY;
            break;
        case STATE_FLOPDOWN:
            if (m757Time >= M757_FLOP_DOWN) {
                m757StepSet(STATE_WALK);
            }
            break;
        case STATE_PUNCH:
            if (m757Time >= M757_PUNCH_FROM && m757Time <= M757_PUNCH_TO) {
                m757PunchCheck(s6);
            }
            if (m757Time >= M757_PUNCH_TIME) {
                m757PunchCool = M757_PUNCH_COOL;
                m757StepSet(STATE_WALK);
            }
            break;
        case STATE_FALL:
            if (m757Pos.y > -3000.0f) {
                m757VelY -= M757_GRAVITY * 1.5f;
                m757Pos.y += m757VelY;
            }
            else {
                Hu3DModelAttrSet(m757Mdl, HU3D_ATTR_DISPOFF);
            }
            if (m757Time >= M757_BACK_TIME) {
                panel = m757PanelBest(s6, m757From.x, m757From.z);
                if (panel >= 0) {
                    m757Goal.x = (panel % 3 - 1) * 300.0f;
                    m757Goal.z = (panel / 3 - 1) * 300.0f;
                    m757From.x = m757Goal.x * 0.5f + (m757Goal.x < 0.0f ? -700.0f : 700.0f);
                    m757From.z = m757Goal.z;
                    m757Pos = m757From;
                    m757Pos.y = -900.0f;
                    m757Rot = m757Goal.x < 0.0f ? 90.0f : -90.0f;
                    Hu3DModelAttrReset(m757Mdl, HU3D_ATTR_DISPOFF);
                    m757StepSet(STATE_LEAP);
                    m757MotSet(MOT_FLOP, HU3D_MOTATTR_NONE, 58.0f, 0.3f);
                }
            }
            break;
        case STATE_LEAP:
            t = m757Time / (f32)M757_LEAP_TIME;
            m757Pos.x = m757From.x + (m757Goal.x - m757From.x) * t;
            m757Pos.z = m757From.z + (m757Goal.z - m757From.z) * t;
            m757Pos.y = -900.0f * (1.0f - t) * (1.0f - t) + 1300.0f * 2.0f * t * (1.0f - t);
            if (m757Time >= M757_LEAP_TIME) {
                m757Pos.y = 0.0f;
                m757VelY = 0.0f;
                m757StepSet(STATE_WALK);
            }
            break;
    }
    if (m757Step == STATE_LEAP || m757Step == STATE_FALL) {
        return;
    }

    /* a hero shoved him */
    if (m757ShoveX != 0.0f || m757ShoveZ != 0.0f) {
        m757Pos.x += m757ShoveX;
        m757Pos.z += m757ShoveZ;
        m757ShoveX *= 0.88f;
        m757ShoveZ *= 0.88f;
        if (m757Dist(m757ShoveX, m757ShoveZ) < 0.5f) {
            m757ShoveX = m757ShoveZ = 0.0f;
        }
    }
    if (m757Pos.x < -530.0f) {
        m757Pos.x = -530.0f;
    }
    if (m757Pos.x > 530.0f) {
        m757Pos.x = 530.0f;
    }
    if (m757Pos.z < -530.0f) {
        m757Pos.z = -530.0f;
    }
    if (m757Pos.z > 530.0f) {
        m757Pos.z = 530.0f;
    }

    /* the floor */
    panel = m757PanelAt(m757Pos.x, m757Pos.z);
    if (m757Solid(s6, panel)) {
        if (m757Pos.y <= 0.0f) {
            m757Pos.y = 0.0f;
            m757VelY = 0.0f;
            if (m757Step == STATE_FLOP) {
                m757FlopLand(s6, panel);
                m757StepSet(STATE_FLOPDOWN);
                m757MotSet(MOT_FLOP, HU3D_MOTATTR_NONE, 117.0f, 2.7f);
            }
            else if (m757Step == STATE_JUMP) {
                m757StepSet(STATE_WALK);
            }
        }
    }
    else if (m757Pos.y <= 0.0f) {
        m757From = m757Pos;
        if (m757VelY > 0.0f) {
            m757VelY = 0.0f;
        }
        m757ShoveX = m757ShoveZ = 0.0f;
        m757StepSet(STATE_FALL);
        m757MotSet(MOT_FLOP, HU3D_MOTATTR_NONE, 58.0f, 0.3f);
        OSReport("m757 bowser: he fell\n");
    }
}

/* for the app: 2 bits a panel (0 gone, 1 about to drop, 2 low, 3 fine), who is out, where Bowser is */
static void m757Info(u32 s6)
{
    s32 bits = 0, heroes = 0;
    s32 i, n;

    for (i = 0; i < 9; i++) {
        n = m757Number(s6, i);
        bits |= (n < 0 ? 0 : (n < 2 ? 1 : (n < 4 ? 2 : 3))) << (i * 2);
    }
    for (i = 0; i < 4; i++) {
        if (!HEROOUT(s6, i)) {
            heroes |= 1 << i;
        }
    }
    boOut(~heroes);
    n = m757PanelAt(m757Pos.x, m757Pos.z);
    if (n < 0 || m757Step == STATE_FALL) {
        n = 15;
    }
    BowserModeLiveInfo(0, bits & 0xFF);
    BowserModeLiveInfo(1, (bits >> 8) & 0xFF);
    BowserModeLiveInfo(2, ((bits >> 16) & 3) | (heroes << 2));
    BowserModeLiveInfo(3, n | (m757Step == STATE_FALL || m757Step == STATE_LEAP ? 0x10 : 0) | (m757PunchCool == 0 ? 0x20 : 0));
}

void m757_BowserMain(u32 s6, s32 mode)
{
    s32 i, up = 0;

    if (!m757_BowserOn() || m757Mdl < 0) {
        return;
    }
    if (mode == 2) {
        /* results: MP7 puts the winners on the platform. He is only there when nobody is */
        for (i = 0; i < 4; i++) {
            if (S32AT(PLAYER(s6, i), 24) < 2) {
                up++;
            }
        }
        if (m757Step != STATE_END) {
            if (S32AT(s6, 32) < 2) {
                return;
            }
            m757StepSet(STATE_END);
            m757Pos.x = m757Pos.y = m757Pos.z = 0.0f;
            m757Rot = 0.0f;
            if (up > 0) {
                Hu3DModelAttrSet(m757Mdl, HU3D_ATTR_DISPOFF);
            }
            else {
                Hu3DModelAttrReset(m757Mdl, HU3D_ATTR_DISPOFF);
                m757MotSet(MOT_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
            }
        }
    }
    else if (mode == 0) {
        /* "start": he comes down in the middle */
        if (m757Laugh == 0) {
            m757Laugh = 1;
            m757Pos.x = m757Pos.z = 0.0f;
            m757Pos.y = 900.0f;
            Hu3DModelAttrReset(m757Mdl, HU3D_ATTR_DISPOFF);
            m757MotSet(MOT_FLOP, HU3D_MOTATTR_NONE, 58.0f, 0.3f);
        }
        if (m757Pos.y > 0.0f) {
            m757Pos.y -= 30.0f;
            if (m757Pos.y <= 0.0f) {
                m757Pos.y = 0.0f;
                m757MotSet(MOT_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
            }
        }
    }
    else {
        if (m757Laugh < 2) {
            m757Laugh = 2;
            m757Pos.y = 0.0f;
            Hu3DModelAttrReset(m757Mdl, HU3D_ATTR_DISPOFF);
            m757StepSet(STATE_WALK);
        }
        m757PanelSync(s6);
        m757Play(s6);
        if (m757Step != STATE_FALL && m757Step != STATE_LEAP) {
            m757HeroTouch(s6);
        }
        m757Info(s6);
        if (++m757LogT >= 120) {
            m757LogT = 0;
            OSReport("m757 bowser: step %d pos %d %d %d, %d heroes left\n", m757Step, (s32)m757Pos.x, (s32)m757Pos.y,
                (s32)m757Pos.z, S32AT(s6, 20));
        }
    }
    Hu3DModelPosSet(m757Mdl, m757Pos.x, m757Pos.y, m757Pos.z);
    Hu3DModelRotSet(m757Mdl, 0.0f, m757Rot, 0.0f);
}

/* the play frame's end check (MP7: over when fewer than 2 are left). A hero who fell never has rank 1 here:
 * MP7 would show the last one to fall as the winner. */
u32 m757_BowserLeft(u32 s6, u32 left)
{
    s32 i;

    if (!m757_BowserOn()) {
        return left;
    }
    for (i = 0; i < 4; i++) {
        if (HEROOUT(s6, i) && S32AT(PLAYER(s6, i), 24) < 2) {
            S32AT(PLAYER(s6, i), 24) = 2;
        }
    }
    return (s32)left > 0 ? 2 : 0;
}

/* a hero's prize: MP7 writes the place in the battle (0 = first); here 10 coins for everyone still standing */
u32 m757_BowserPrize(u32 place)
{
    if (!m757_BowserOn()) {
        return place;
    }
    return (s32)place == 0 ? 10 : 0;
}

#ifdef __cplusplus
}
#endif
