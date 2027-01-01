#include "version.h"
/* MP5 and MP6 games in Bowser Mode: what every m5NN_bowser.c / m6NN_bowser.c shares. Include it once in a game's
 * glue file (everything is static). It does not need the MP5 or MP6 headers: the game itself is recompiled code,
 * the glue reads and writes its memory by offset (s6 = the game's .bss, handed over by the hook lines).
 *
 *   bpOn(559)   1 when this run is Bowser Mode's round game (takes the round once), 0 = the game as it always was
 *   bpPad()     Bowser's controller, once a frame; bp.com = no controller: the computer plays Bowser
 */
#ifndef BOWSER_PORT_H
#define BOWSER_PORT_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif
#include "dolphin.h"
#include "ext_math.h"
#include "game/audio.h"
#include "game/bowser_mode.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/pad.h"
#ifdef __cplusplus
}
#endif

#include "port/ppc_thunks.h"

#ifdef __cplusplus
extern "C" {
struct MgPlayer_s;
struct MgActor_s;
struct MgScore_s;
extern struct MgPlayer_s *PpcEraPlayerToNative(uint32_t addr);
extern uint32_t           PpcEraPlayerFromNative(struct MgPlayer_s *p);
extern struct MgActor_s  *PpcEraActorToNative(uint32_t addr);
extern uint32_t           PpcEraActorFromNative(struct MgActor_s *a);
extern struct MgScore_s  *PpcEraScoreToNative(uint32_t addr);
extern uint32_t           PpcEraScoreFromNative(struct MgScore_s *s);
}
#define S32AT(p, o) (PpcBeS32{ PpcChkAddr((p), (int32_t)(o)) })
#define U32AT(p, o) (PpcBeU32{ PpcChkAddr((p), (int32_t)(o)) })
#define S16AT(p, o) (PpcBeS16{ PpcChkAddr((p), (int32_t)(o)) })
#define U16AT(p, o) (PpcBeU16{ PpcChkAddr((p), (int32_t)(o)) })
#define S8AT(p, o)  (PpcBeS8{  PpcChkAddr((p), (int32_t)(o)) })
#define U8AT(p, o)  (PpcBeU8{  PpcChkAddr((p), (int32_t)(o)) })
#define F32AT(p, o) (PpcBeF32{ PpcChkAddr((p), (int32_t)(o)) })
#define VECAT(p, o) (PpcBeVec{ PpcChkAddr((p), (int32_t)(o)) })
#else
#define S32AT(p, o) ((s32)PpcLwz((uint32_t)(p) + (uint32_t)(o)))
#define U32AT(p, o) (PpcLwz((uint32_t)(p) + (uint32_t)(o)))
#define S16AT(p, o) ((s16)PpcLha((uint32_t)(p) + (uint32_t)(o)))
#define U16AT(p, o) ((u16)PpcLhz((uint32_t)(p) + (uint32_t)(o)))
#define S8AT(p, o)  ((s8)PpcLbz((uint32_t)(p) + (uint32_t)(o)))
#define U8AT(p, o)  ((u8)PpcLbz((uint32_t)(p) + (uint32_t)(o)))
#define F32AT(p, o) ((f32)PpcLfs((uint32_t)(p) + (uint32_t)(o)))
#endif

/* MgSeqModeGet, the same numbers in MP5 and MP6 */
#define BP_SEQ_START 3
#define BP_SEQ_PREMAIN 4
#define BP_SEQ_MAIN 5
#define BP_SEQ_FINISH 6
#define BP_SEQ_WINNER 8

#ifdef MP6_BOWSER_PORT
#include "mp6/mp6mglib.h"
#define MgSeqModeGet           Mp6Nat_MgSeqModeGet
#define MgSeqWinnerSet         Mp6Nat_MgSeqWinnerSet
#define MgScoreBoxPosSet       Mp6Nat_MgScoreBoxPosSet
#define MgActorCreate          Mp6Nat_MgActorCreate
#define MgActorPosSet          Mp6Nat_MgActorPosSet
#define MgActorColMaskSet      Mp6Nat_MgActorColMaskSet
#define MgActorColAttrSet      Mp6Nat_MgActorColAttrSet
#define MgActorColAttrReset    Mp6Nat_MgActorColAttrReset
#define MgActorColMapMaskGet   Mp6Nat_MgActorColMapMaskGet
#define MgActorColMapMaskSet   Mp6Nat_MgActorColMapMaskSet
#define MgActorColMapPolyGet   Mp6Nat_MgActorColMapPolyGet
#define MgPlayerModeSet        Mp6Nat_MgPlayerModeSet
#define MgPlayerPadSet         Mp6Nat_MgPlayerPadSet
#define MgPlayerDespawn        Mp6Nat_MgPlayerDespawn
#define MgPlayerSpawn          Mp6Nat_MgPlayerSpawn
#define MgPlayerAttrSet        Mp6Nat_MgPlayerAttrSet
#define MgPlayerAttrReset      Mp6Nat_MgPlayerAttrReset
#else
#ifdef __cplusplus
extern "C" {
#endif
extern s32 MgSeqModeGet(void);
#ifdef __cplusplus
}
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif
extern u32 frandmod(u32 max);
SHARED_SYM extern u16 Mp7PadBtn[4]; /* the MP5 / MP6 games read these: a trigger counts from 105 on */
SHARED_SYM extern u16 Mp7PadBtnDown[4];
#ifdef __cplusplus
}
#endif

typedef struct {
    s32 state; /* 0 not asked yet, 1 Bowser Mode, -1 the normal game */
    s32 com;   /* the computer plays Bowser */
    u16 btn;   /* held */
    u16 down;  /* pressed this frame */
    f32 sx;    /* left stick, -1..1, z = down the screen */
    f32 sz;
    f32 cx;    /* right stick */
    f32 cz;
    s8 stk[4]; /* raw: left x, y, right x, y */
    u8 trig[2];
    u16 keep[4]; /* bpSeatIn: what the port had */
    s8 keepStk[4];
    u8 keepTrig[2];
    s32 port;
    s32 in;
} BOWSERPORT;

static BOWSERPORT bp;

static s32 bpOn(s32 no)
{
    if (bp.state == 0) {
        bp.state = BowserModeMp7Take(no) ? 1 : -1;
        if (bp.state > 0) {
            bp.com = !BowserModePadSynced();
            BowserModePadLive(1);
            OSReport("m%d bowser: %s\n", no, bp.com ? "the computer plays Bowser" : "Bowser plays");
        }
    }
    return bp.state > 0;
}

static f32 bpStick(s8 v)
{
    return (v > 12 || v < -12) ? v / 72.0f : 0.0f;
}

static void bpPad(void)
{
    u16 btn;

    bp.com = !BowserModePadSynced();
    BowserModePadUpdate();
    btn = bowserPadBtn;
    bp.down = bowserPadBtnDown;
    bp.trig[0] = bowserPadTrigL;
    bp.trig[1] = bowserPadTrigR;
    if (bp.trig[0] > 105 || (btn & PAD_TRIGGER_L)) {
        btn |= PAD_TRIGGER_L;
        bp.trig[0] = bp.trig[0] > 105 ? bp.trig[0] : 255;
    }
    if (bp.trig[1] > 105 || (btn & PAD_TRIGGER_R)) {
        btn |= PAD_TRIGGER_R;
        bp.trig[1] = bp.trig[1] > 105 ? bp.trig[1] : 255;
    }
    bp.down |= btn & ~bp.btn & (PAD_TRIGGER_L | PAD_TRIGGER_R);
    bp.btn = btn;
    bp.stk[0] = bowserPadStkX;
    bp.stk[1] = bowserPadStkY;
    bp.stk[2] = bowserPadSubX;
    bp.stk[3] = bowserPadSubY;
    if (bp.com) {
        bp.btn = bp.down = 0;
        bp.stk[0] = bp.stk[1] = bp.stk[2] = bp.stk[3] = 0;
        bp.trig[0] = bp.trig[1] = 0;
    }
    bp.sx = bpStick(bp.stk[0]);
    bp.sz = -bpStick(bp.stk[1]);
    bp.cx = bpStick(bp.stk[2]);
    bp.cz = -bpStick(bp.stk[3]);
}

/* the solo seat: between bpSeatIn and bpSeatOut the game finds Bowser's controller in the solo's port */
static void bpSeatPut(const u16 *btn, const s8 *stk, const u8 *trig)
{
    s32 p = bp.port;

    HuPadBtn[p] = btn[0];
    HuPadBtnDown[p] = btn[1];
    Mp7PadBtn[p] = btn[2];
    Mp7PadBtnDown[p] = btn[3];
    HuPadStkX[p] = stk[0];
    HuPadStkY[p] = stk[1];
    HuPadSubStkX[p] = stk[2];
    HuPadSubStkY[p] = stk[3];
    HuPadTrigL[p] = trig[0];
    HuPadTrigR[p] = trig[1];
}

static void bpSeatIn(s32 port)
{
    u16 btn[4];
    s32 p = port & 3;

    if (bp.in) {
        return;
    }
    bp.in = 1;
    bp.port = p;
    bp.keep[0] = HuPadBtn[p];
    bp.keep[1] = HuPadBtnDown[p];
    bp.keep[2] = Mp7PadBtn[p];
    bp.keep[3] = Mp7PadBtnDown[p];
    bp.keepStk[0] = HuPadStkX[p];
    bp.keepStk[1] = HuPadStkY[p];
    bp.keepStk[2] = HuPadSubStkX[p];
    bp.keepStk[3] = HuPadSubStkY[p];
    bp.keepTrig[0] = HuPadTrigL[p];
    bp.keepTrig[1] = HuPadTrigR[p];
    btn[0] = btn[2] = bp.btn;
    btn[1] = btn[3] = bp.down;
    bpSeatPut(btn, bp.stk, bp.trig);
}

static void bpSeatOut(void)
{
    if (bp.in) {
        bp.in = 0;
        bpSeatPut(bp.keep, bp.keepStk, bp.keepTrig);
    }
}

static f32 bpDist(f32 x, f32 z)
{
    return sqrtf(x * x + z * z);
}

static f32 bpAngle(f32 x, f32 z)
{
    return (f32)(atan2(x, z) * 180.0 / 3.14159265);
}

/* a - b, -180..180 */
static f32 bpDiff(f32 a, f32 b)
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

static f32 bpClamp(f32 v, f32 lo, f32 hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

#endif
