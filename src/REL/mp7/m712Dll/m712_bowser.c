#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Pokey Pummel (m712) with Bowser at the edge of the arena.
 *
 * The four heroes punch their Pokeys down as in Mario Party 7 (5 hits a segment). Kyle's design:
 *  - every Pokey has twice MP7's segments (26); only the lower 13 are built, which already reach past the
 *    top of the screen, so the rest comes in from above as the column sinks;
 *  - Bowser stands at the edge of the arena. Stick left / right picks a Pokey, which turns red and sways
 *    faster, and mashing A grows it back: 2 presses push a new segment out of the ground. A Pokey never gets
 *    taller than it was at the start;
 *  - 30 seconds. The heroes win if one of them finishes a Pokey, Bowser wins if nobody does.
 * With no controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m712_recomp.c):
 *  controller = the r3 of m712_f1_16D8 (+0 object, +37 countdown on), m712_s6 +4 = the 30 s countdown timer
 *   (MP7 only starts it after 4.5 minutes: m712_f1_1AC4 waits for frame 0x3F48), m712_s6 +56 = the 4 Pokeys;
 *  Pokey: +40 13 models (s16, 0 = the head on top), +92 position, +104 height offset of the whole column,
 *   +108 segments left (the one at the bottom is the next to go), +116 sway angle; segment i at +120 + 64 i:
 *   +0 state (0 rest, 1 dropping, 2 punched away, 3 gone), +4 x y z, +16 sway, +20 the height it drops to
 *   (90 a segment), +24 speed, +36 rotation, +48 time, +52 what it does (a member function pointer).
 *  Segments punched away are used again for the ones that come in. */
#include "dolphin.h"
#include "game/audio.h"
#include "game/bowser_mode.h"
#include "game/data.h"
#include "game/hu3d.h"
#include "mp7/mp7compat.h"
#include "string.h"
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

#define SEG(p, i) ((p) + 120 + (i) * 64)

/* tuning (Kyle can change these after playtesting) */
#define M712_SEGMENTS 26   /* a Pokey's segments at the start, and its limit (MP7: 13) */
#define M712_TAPS 2        /* A presses for one new segment */
#define M712_GROW_COOL 20  /* frames a new segment needs to come out */
#define M712_BOWSER_X 850.0f
#define M712_BOWSER_Z -120.0f
#define M712_BOWSER_ROT -50.0f
#define M712_BOWSER_SCALE 1.0f

#define M712_BUILT 13
#define M712_SEG_H 90.0f

extern void *m712_DataSelHeapReadNum(s32 num, s32 mallocNo, HeapID heap);

static s32 m712State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m712Com;   /* the computer plays Bowser */
static s32 m712Target;
static s32 m712Tap;
static s32 m712Cool;
static s32 m712StickOld;
static s32 m712ComT;
static s32 m712ComTap;
static s32 m712LogT;
static s32 m712Red; /* the Pokey that wears the red models, -1 none */
static s16 m712Left[4];  /* segments a Pokey really has left */
static s16 m712Last[4];  /* how many were built last frame */
static s16 m712RedMdl[M712_BUILT];
static s16 m712RedSrc[2];
static s16 m712BowserMdl = -1;
static s16 m712BowserMot[2] = { -1, -1 };
static s32 m712Made;
static u32 m712Rest[3]; /* what a segment at rest does */

s32 m712_BowserOn(void)
{
    if (m712State == 0) {
        m712State = BowserModeMp7Take(712) ? 1 : -1;
    }
    return m712State > 0;
}

/* m712_f1_1AC4: the frame the 30 s countdown starts at (MP7: 0x3F48) */
u32 m712_BowserFrameNo(u32 frame)
{
    if (!m712_BowserOn()) {
        return frame;
    }
    return frame == 1 ? 0x3F48 : 0;
}

/* a red copy of a segment model: its own materials, so the other Pokeys keep their colour */
static s16 m712RedCreate(u32 dataNum)
{
    HSFDATA *hsf;
    s16 mdl;
    s32 i;
    void *data = m712_DataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);

    mdl = data == NULL ? -1 : Hu3DModelCreate(data);
    if (mdl < 0) {
        return -1;
    }
    hsf = Hu3DData[mdl].hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        HSFMATERIAL *mat = &hsf->material[i];
        mat->litColor[1] /= 4;
        mat->litColor[2] /= 4;
        mat->color[1] /= 4;
        mat->color[2] /= 4;
    }
    Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
    return mdl;
}

static void m712Create(u32 s6)
{
    u32 pokey = U32AT(s6, 56);
    s32 i;
    void *data;

    m712Made = 1;
    m712Target = 1;
    m712Red = -1;
    m712Com = !BowserModePadSynced();
    for (i = 0; i < 4; i++) {
        m712Left[i] = M712_SEGMENTS;
        m712Last[i] = M712_BUILT;
    }
    for (i = 0; i < 3; i++) {
        m712Rest[i] = U32AT(SEG(pokey, 0), 52 + i * 4);
    }
    m712RedSrc[0] = m712RedCreate(0x5B0007); /* m712.bin 7 the head, 8 a body segment */
    m712RedSrc[1] = m712RedCreate(0x5B0008);
    for (i = 0; i < M712_BUILT; i++) {
        s16 src = m712RedSrc[i ? 1 : 0];
        m712RedMdl[i] = src < 0 ? -1 : Hu3DModelLink(src);
        if (m712RedMdl[i] >= 0) {
            Hu3DModelAttrSet(m712RedMdl[i], HU3D_ATTR_DISPOFF);
            Hu3DModelAttrSet(m712RedMdl[i], HU3D_MOTATTR_LOOP);
            Hu3DModelLayerSet(m712RedMdl[i], 0);
        }
    }
    data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_BKOOPA, 7), HU_MEMNUM_OVL, HEAP_MODEL);
    m712BowserMdl = data == NULL ? -1 : Hu3DModelCreate(data);
    if (m712BowserMdl >= 0) {
        for (i = 0; i < 2; i++) {
            data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_BKOOPA, i ? 11 : 8), HU_MEMNUM_OVL, HEAP_MODEL);
            m712BowserMot[i] = data == NULL ? -1 : Hu3DJointMotion(m712BowserMdl, data);
        }
        if (m712BowserMot[0] >= 0) {
            Hu3DMotionSet(m712BowserMdl, m712BowserMot[0]);
            Hu3DModelAttrSet(m712BowserMdl, HU3D_MOTATTR_LOOP);
        }
        Hu3DModelPosSet(m712BowserMdl, M712_BOWSER_X, 0.0f, M712_BOWSER_Z);
        Hu3DModelRotSet(m712BowserMdl, 0.0f, M712_BOWSER_ROT, 0.0f);
        Hu3DModelScaleSet(m712BowserMdl, M712_BOWSER_SCALE, M712_BOWSER_SCALE, M712_BOWSER_SCALE);
        Hu3DModelShadowSet(m712BowserMdl);
    }
    HuDataDirClose(DATADIR_BKOOPA);
    OSReport("m712 bowser: %s\n", m712Com ? "the computer plays Bowser" : "Bowser plays");
}

static void m712SegSwap(u32 pokey, s32 a, s32 b)
{
    u32 tmp[16];
    s16 mdl;

    if (a == b) {
        return;
    }
    memcpy(tmp, PpcMemPtr(SEG(pokey, a), 64u), 64u);
    memcpy(PpcMemPtr(SEG(pokey, a), 64u), PpcMemPtr(SEG(pokey, b), 64u), 64u);
    memcpy(PpcMemPtr(SEG(pokey, b), 64u), tmp, 64u);
    mdl = S16AT(pokey, 40 + a * 2);
    S16AT(pokey, 40 + a * 2) = S16AT(pokey, 40 + b * 2);
    S16AT(pokey, 40 + b * 2) = mdl;
}

/* a segment that is gone, put right below the column's last one; FALSE = none yet */
static s32 m712SegTake(u32 pokey, s32 force)
{
    s32 count = S16AT(pokey, 108);
    s32 i;

    if (count >= M712_BUILT) {
        return 0;
    }
    for (i = count; i < M712_BUILT; i++) {
        if (S16AT(SEG(pokey, i), 0) == 3) {
            break;
        }
    }
    if (i >= M712_BUILT) {
        if (!force) {
            return 0;
        }
        i = count;
    }
    m712SegSwap(pokey, count, i);
    memset(PpcMemPtr(SEG(pokey, count), 64u), 0, 64u);
    for (i = 0; i < 3; i++) {
        U32AT(SEG(pokey, count), 52 + i * 4) = m712Rest[i];
    }
    Hu3DModelAttrReset(S16AT(pokey, 40 + count * 2), HU3D_ATTR_DISPOFF);
    return 1;
}

/* one more segment under the head, off the top of the screen */
static void m712GrowTop(u32 pokey)
{
    s32 count = S16AT(pokey, 108);
    s32 i;

    if (!m712SegTake(pokey, count <= 2)) {
        return;
    }
    for (i = count; i > 1; i--) {
        m712SegSwap(pokey, i, i - 1);
    }
    if (count > 0) {
        /* it takes the head's place and moves on the same way, and the head goes up one */
        memcpy(PpcMemPtr(SEG(pokey, 1), 64u), PpcMemPtr(SEG(pokey, 0), 64u), 64u);
        F32AT(SEG(pokey, 0), 8) += M712_SEG_H;
        F32AT(SEG(pokey, 0), 20) += M712_SEG_H;
    }
    S16AT(pokey, 108) = (s16)(count + 1);
}

/* one more segment out of the ground: everything above it goes up one, and the column rises from below */
static void m712GrowBottom(u32 pokey)
{
    s32 count = S16AT(pokey, 108);
    s32 i;

    if (count > 0 && m712SegTake(pokey, 0)) {
        for (i = 0; i < count; i++) {
            F32AT(SEG(pokey, i), 8) += M712_SEG_H;
            F32AT(SEG(pokey, i), 20) += M712_SEG_H;
        }
        S16AT(pokey, 108) = (s16)(count + 1);
    }
    /* a full column (the new one joins at the top) rises just the same */
    F32AT(pokey, 104) = -M712_SEG_H;
    Mp7HuAudFXPlay(1369); /* the Pokeys' own sound when they come out */
}

static void m712RedShow(u32 s6, s32 target)
{
    u32 pokey;
    s32 i, on;

    for (i = 0; i < M712_BUILT; i++) {
        if (m712RedMdl[i] < 0) {
            return; /* not a whole red Pokey: the arrow in the app has to do */
        }
    }
    if (m712Red != target && m712Red >= 0) {
        pokey = U32AT(s6, 56 + m712Red * 4);
        for (i = 0; i < M712_BUILT; i++) {
            Hu3DModelAttrSet(m712RedMdl[i], HU3D_ATTR_DISPOFF);
            if (S16AT(SEG(pokey, i), 0) != 3) {
                Hu3DModelAttrReset(S16AT(pokey, 40 + i * 2), HU3D_ATTR_DISPOFF);
            }
        }
    }
    m712Red = target;
    if (target < 0) {
        return;
    }
    pokey = U32AT(s6, 56 + target * 4);
    for (i = 0; i < M712_BUILT; i++) {
        HU3DMODEL *src = &Hu3DData[S16AT(pokey, 40 + i * 2)];

        on = S16AT(SEG(pokey, i), 0) != 3;
        Hu3DModelAttrSet(S16AT(pokey, 40 + i * 2), HU3D_ATTR_DISPOFF);
        if (on) {
            Hu3DModelPosSetV(m712RedMdl[i], &src->pos);
            Hu3DModelRotSetV(m712RedMdl[i], &src->rot);
            Hu3DModelAttrReset(m712RedMdl[i], HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrSet(m712RedMdl[i], HU3D_ATTR_DISPOFF);
        }
    }
}

/* the computer's Bowser: about 5 presses a second, mostly on the Pokey closest to the end */
static s32 m712ComPlay(void)
{
    s32 i, best = 0;

    if (--m712ComT <= 0) {
        m712ComT = 60 + frandmod(60);
        for (i = 1; i < 4; i++) {
            if (m712Left[i] < m712Left[best]) {
                best = i;
            }
        }
        m712Target = frandmod(10) < 7 ? best : frandmod(4);
    }
    if (--m712ComTap <= 0) {
        m712ComTap = 9 + frandmod(7);
        return 1;
    }
    return 0;
}

/* m712_f1_16D8, every frame: ctrl = the game's controller, s6 = m712_s6 */
void m712_BowserMain(u32 ctrl, u32 s6)
{
    s32 mode = MgSeqModeGet();
    s32 i, step, tap, v;
    u32 pokey;

    if (!m712_BowserOn() || U8AT(ctrl, 24) != 0) {
        return;
    }
    if (!m712Made) {
        m712Create(s6);
    }
    if (m712BowserMdl >= 0 && m712BowserMot[1] >= 0 && mode > 5 && S16AT(ctrl, 30) < 0 && m712LogT >= 0) {
        m712LogT = -1; /* nobody made it: he laughs */
        Hu3DMotionShiftSet(m712BowserMdl, m712BowserMot[1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    if (mode != 5) {
        if (m712Red >= 0) {
            m712RedShow(s6, -1);
        }
        return;
    }

    /* the heroes' punches since the last frame, and the segments that come in from above */
    for (i = 0; i < 4; i++) {
        pokey = U32AT(s6, 56 + i * 4);
        m712Left[i] -= m712Last[i] - S16AT(pokey, 108);
        if (S16AT(pokey, 108) < M712_BUILT && S16AT(pokey, 108) < m712Left[i]) {
            m712GrowTop(pokey);
        }
        if (F32AT(pokey, 104) < 0.0f) {
            F32AT(pokey, 104) += M712_SEG_H / 10.0f;
            if (F32AT(pokey, 104) > 0.0f) {
                F32AT(pokey, 104) = 0.0f;
            }
        }
    }

    /* Bowser */
    tap = 0;
    if (m712Com) {
        tap = m712ComPlay();
    }
    else {
        BowserModePadUpdate();
        step = bowserPadStkX > 40 ? 1 : (bowserPadStkX < -40 ? -1 : 0);
        if (step != 0 && step != m712StickOld) {
            m712Target += step;
            if (m712Target < 0) {
                m712Target = 0;
            }
            if (m712Target > 3) {
                m712Target = 3;
            }
            m712Tap = 0;
        }
        m712StickOld = step;
        v = BowserModeLive(0, 255);
        if (v < 4) {
            bowserModeWork.mg_plan[0] = 0xFF; /* taken, so the same one can be tapped again */
            m712Target = v;
            m712Tap = 0;
        }
        if (bowserPadBtnDown & PAD_BUTTON_A) {
            tap = 1;
        }
    }
    if (tap && m712Tap < M712_TAPS * 2) {
        m712Tap++;
    }
    pokey = U32AT(s6, 56 + m712Target * 4);
    if (m712Cool > 0) {
        m712Cool--;
    }
    else if (m712Tap >= M712_TAPS && m712Left[m712Target] > 0 && m712Left[m712Target] < M712_SEGMENTS) {
        m712Tap -= M712_TAPS;
        m712Left[m712Target]++;
        m712GrowBottom(pokey);
        m712Cool = M712_GROW_COOL;
    }
    F32AT(pokey, 116) += 6.0f; /* his Pokey sways three times as fast */
    m712RedShow(s6, m712Target);

    for (i = 0; i < 4; i++) {
        m712Last[i] = S16AT(U32AT(s6, 56 + i * 4), 108);
        BowserModeLiveInfo(i, (m712Left[i] > 0 ? m712Left[i] : 0) | (i == m712Target ? 0x80 : 0));
    }
    if (++m712LogT >= 120) {
        m712LogT = 0;
        OSReport("m712 bowser: left %d %d %d %d target %d built %d\n", m712Left[0], m712Left[1], m712Left[2], m712Left[3],
            m712Target, S16AT(pokey, 108));
    }
}

#ifdef __cplusplus
}
#endif
