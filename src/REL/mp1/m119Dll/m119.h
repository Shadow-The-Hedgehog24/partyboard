/* Mario Party 1 (N64) port: Balloon Burst (MP1 USA ovl 0x13 -> m119Dll).
 * 1-to-1 port of MP1 Balloon Burst gameplay, physics, hose kinematics,
 * balloon wobble/burst, explosion smoke, camera choreography, CPU AI,
 * and dual-mode scoring (4P Party/Free Play + MP1 Bowser Space).
 */
#ifndef M119_H
#define M119_H

#include "n64mg/mp1game.h"
#include "game/hsfex.h"

/* MP1 MainFS IDs packed into data/m119.bin (indices 0..11, matching assets.json) */
#define M119_DATA_STAGE      0x250000 /* idx  0: stage room + scrolling sky (m119_00) */
#define M119_DATA_BALLOON    0x250001 /* idx  1: Bowser balloon + 200f inflation mot (m119_01) */
#define M119_DATA_PUMP       0x250002 /* idx  2: air pump + 34f handle mot (m119_02) */
#define M119_DATA_HOSE       0x250003 /* idx  3: hose segment quad (m119_03) */
#define M119_DATA_FACE1      0x250004 /* idx  4: Bowser strain face/teeth stage 1 (m119_04) */
#define M119_DATA_FACE2      0x250005 /* idx  5: Bowser strain face/teeth stage 2 (m119_05) */
#define M119_DATA_FACE3      0x250006 /* idx  6: Bowser strain face/teeth stage 3 (m119_06) */
#define M119_DATA_FACE4      0x250007 /* idx  7: Bowser strain face/teeth stage 4 (m119_07) */
#define M119_DATA_EXTRA_MOT  0x250008 /* idx  8: extra MTNX in dir 0x25 (keeps slot alignment) */
#define M119_DATA_PUMP_ATB   0x250009 /* idx  9: 9-frame pump gauge ATB (32x32 x 9) */
#define M119_DATA_BOOM_ATB   0x25000A /* idx 10: 12-frame explosion smoke ATB (64x64 x 12) */
#define M119_DATA_SHADOW     0x000000 /* idx 11: round shadow HSF */

#define M119_MP1_DATA \
    M119_DATA_STAGE,     \
    M119_DATA_BALLOON,   \
    M119_DATA_PUMP,      \
    M119_DATA_HOSE,      \
    M119_DATA_FACE1,     \
    M119_DATA_FACE2,     \
    M119_DATA_FACE3,     \
    M119_DATA_FACE4,     \
    M119_DATA_EXTRA_MOT, \
    M119_DATA_PUMP_ATB,  \
    M119_DATA_BOOM_ATB,  \
    M119_DATA_SHADOW

#define M119_PLAYER_COUNT    4
#define M119_HOSE_SEG_COUNT  5
#define M119_SEG_SLOTS       7 /* 0 = pump, 1..5 = hose segments, 6 = balloon */
#define M119_BOOM_SPR_COUNT  9
#define M119_FACE_STAGES     5 /* 0 = normal, 1..4 = straining red stages */

/* Player animation state slots registered with N64PlayerMotionRegister */
#define M119_MOT_PUMP        0
#define M119_MOT_WIN         1
#define M119_MOT_LOSE        2
#define M119_MOT_DRAW        3
#define M119_MOT_PULL        4
#define M119_MOT_PUSH        5

/* Main game phases (matches BSS 0x800FB10C) */
#define M119_PHASE_INTRO     0
#define M119_PHASE_PLAY      1
#define M119_PHASE_END       2

/* MP1 Sound IDs (played via Mp7SndSeGet if loaded, else crisp MP4 native SE) */
#define M119_SE_PUMP_UP      0x26B
#define M119_SE_PUMP_DOWN    0x26C
#define M119_SE_BALLOON_POP  0x26D

/* MP1 Sequence / Stream IDs */
#define M119_MUS_BGM         0x26
#define M119_MUS_WIN         0x33
#define M119_MUS_DRAW        0x34

/* Coin awards / penalties */
#define M119_WIN_COINS       10
#define M119_BOWSER_PENALTY  (-20)

/* Per-segment air & transform state (mirrors 0xA8-byte struct at BSS 0x800FB120) */
typedef struct {
    Vec pos;
    Vec rot;
    Vec scale;
    s16 mdlId;
    float motTime;
    float motMax;
    float pushFrames;   /* seg[0]: frames A held on current push (0..5) */
    float charge;       /* seg[0]: pump handle height (0=down .. 5=up) */
    float air;          /* seg[1..5]: air pulse volume; seg[6]: balloon inflation (0..100) */
    float swayPhase;    /* seg[6]: wobble/sway angle in degrees */
    float swaySpeed;    /* seg[6]: wobble/sway angular speed (0.5 deg/tick) */
    float floatPhase;   /* seg[6]: figure-8 float phase in degrees */
    float floatSpeed;   /* seg[6]: figure-8 float speed (0.5 deg/tick) */
    float flowRate;     /* seg[1..5]: air transfer per tick (air / 3.0) */
    u16 flags;          /* bit 0: A push, bit 1: Z/B pull, bit 2: air active, bit 3: new pulse, bit 4/5: balloon wobble */
    s16 animId;         /* seg[0]: Hu3DAnim ID for pump0_DEF gauge */
} M119Seg;

/* Per-player pump/hose/balloon assembly (mirrors 0x498-byte block per player) */
typedef struct {
    M119Seg seg[M119_SEG_SLOTS];
    Vec balloonBasePrev;
    Vec balloonWorldPos;
    s16 eventBit;
    s16 balloonMdl;
    s16 popBalloonMdl;
    s16 shadowMdl;
    s16 flashIdx;       /* index into face flash sequence (-1..7) */
    s16 flashTimer;     /* ticks left on current face flash stage (-1 = idle) */
    s16 faceStage;      /* currently applied face texture stage (0..4) */
    float popVel;       /* pop shatter expansion velocity (starts 0.2) */
    float popScale;     /* pop shatter scale multiplier (starts 1.0) */
    float popTime;      /* pop shatter progress (0.0 -> 1.0 by 0.1/tick) */
    float wobbleOfs;    /* impulse wobble angular offset */
    float wobbleAmp;    /* impulse wobble peak amplitude */
    float wobbleVel;    /* impulse wobble angular velocity */
    u16 wobbleTimer;    /* impulse wobble remaining ticks (5 -> 0) */
} M119Rig;

/* Per-player controller + AI state (mirrors 0x28-byte heap struct per player) */
typedef struct {
    s16 playerIdx;
    s16 padIdx;
    u8 blinkToggle;
    u8 hasMp1Mot;
    s16 curFallbackMot;
    float motTime;
    float motMax;
    /* CPU AI fields (exact match to func_800F6DB8 + func_800FAA6C) */
    u16 aiMinHold;
    u16 aiHoldRand;
    u16 aiPauseMax;
    u16 aiFlags;        /* bit 0: pushing A, bit 1: pulling Z, bit 2: pausing */
    u16 aiTargetHold;
    u16 aiHoldCount;
    u16 aiPauseTimer;
    s32 seHandle;
    u16 hasActed;
    N64Obj *obj;
} M119Player;

/* Explosion smoke sprite particle (mirrors 9 x 0x38-byte table at 0x800FACE8) */
typedef struct {
    s16 sprGrp;
    float frame;
    float angleDeg;
    float speed;
    float x;
    float y;
    float vx;
    float vy;
    float scaleX;
    float scaleY;
    float dScaleX;
    float dScaleY;
    float duration;
    s16 alpha;
    u8 hideDone;
} M119BoomSpr;

#endif /* M119_H */
