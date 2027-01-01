/* MP2 port: Totem Pole Pound (Mario Party 2 overlay 0x29, "m241", 4-Player).
 * Faithful 1-to-1 port from MP2 USA overlay 0x29 disassembly and data tables.
 */
#ifndef M241_H
#define M241_H

#include "n64mg/mp2game.h"
#include "game/data.h"

#define M241_PLAYERS 4
#define M241_FPS 30
#define M241_TIME_SEC 30
#define M241_TOTEM_HEIGHT 600.0f
#define M241_TOTEM_DEPTH_MAX 15
#define M241_DUST_TIERS 4
#define M241_DUST_FRAMES 16
#define M241_DUST_SLOTS (M241_DUST_TIERS * M241_PLAYERS)

/* data/m241.bin (DATADIR_M241): 9 entries (indices 0..8) */
#define M241_DATA(n) DATA_MAKE_NUM(DATADIR_M241, (n))
#define M241_SPR_BG         M241_DATA(0) /* 0x390000: 320x240 sky backdrop ATB */
#define M241_MDL_STAGE      M241_DATA(1) /* 0x390001: mp2_151 ground & grass HSF */
#define M241_TEX_TOTEM_FACE M241_DATA(2) /* 0x390002: 4-frame 16x16 c171t000_DEF ATB */
#define M241_SPR_DUST0      M241_DATA(3) /* 0x390003: 16-frame 64x16 rise dust ATB */
#define M241_SPR_DUST1      M241_DATA(4) /* 0x390004: 16-frame 64x16 weak pound dust ATB */
#define M241_SPR_DUST2      M241_DATA(5) /* 0x390005: 16-frame 64x16 med pound dust ATB */
#define M241_SPR_DUST3      M241_DATA(6) /* 0x390006: 16-frame 64x16 strong pound dust ATB */
#define M241_MDL_TOTEM      M241_DATA(7) /* 0x390007: c171_000 totem pole HSF */
#define M241_MDL_SHADOW     M241_DATA(8) /* 0x000000: circular shadow HSF */

#define M241_MP2_DATA \
    0x390000, 0x390001, 0x390002, 0x390003, \
    0x390004, 0x390005, 0x390006, 0x390007, 0x000000

/* Intro sub-states inside MP2_FLOW_WIPE */
enum {
    M241_INTRO_WAIT = 0,
    M241_INTRO_RUMBLE = 1,
    M241_INTRO_RISE = 2,
    M241_INTRO_SETTLE = 3,
    M241_INTRO_DONE = 4
};

/* Totem pole states (matches MP2 func_80103424) */
enum {
    M241_TOTEM_BURIED = 0,
    M241_TOTEM_RISING = 1,
    M241_TOTEM_READY = 2,
    M241_TOTEM_POUNDED = 3
};

/* Player states (matches MP2 func_80104B98 jump table 1..11) */
enum {
    M241_PL_WAIT = 0,
    M241_PL_RUMBLE_START = 1,
    M241_PL_RUMBLE_HOLD = 2,
    M241_PL_RIDE_TOTEM = 3,
    M241_PL_SETTLE_START = 4,
    M241_PL_READY = 5,
    M241_PL_JUMP = 6,
    M241_PL_POUND_DIVE = 7,
    M241_PL_POUND_REBOUND = 8,
    M241_PL_TRANSITION = 9,
    M241_PL_RESULT_START = 10,
    M241_PL_IDLE_WAIT = 11
};

/* Player transition sub-states inside M241_PL_TRANSITION (0x28) */
enum {
    M241_TRANS_NONE = 0,
    M241_TRANS_SETTLE = 1,
    M241_TRANS_LAND_WAIT = 2,
    M241_TRANS_LAND_BLEND = 3,
    M241_TRANS_POUND_RECOVER = 5
};

/* Player motion slots (matches MP2 0x80106D38 slots 0..7) */
enum {
    M241_MOT_IDLE = 0,
    M241_MOT_JUMP = 1,
    M241_MOT_POUND = 2,
    M241_MOT_POUND_LAND = 3,
    M241_MOT_LAND = 4,
    M241_MOT_WIN = 5,
    M241_MOT_LOSE = 6,
    M241_MOT_RUMBLE = 7
};

/* MP2 sound IDs referenced in ovl 0x29 */
#define M241_SE_RUMBLE      0x283
#define M241_SE_POUND_HIT   0x284
#define M241_SE_TOTEM_DONE  0x285
#define M241_SE_TOTEM_RISE  0x286
#define M241_SE_TOTEM_LOCK  0x287
#define M241_SE_AMBIENT     0x4B0

#define M241_SEQ_BGM        0x1D
#define M241_SEQ_WIN        0x51
#define M241_SEQ_DRAW       0x57

typedef struct {
    s16 mdlId;
    s16 frame;
    u8 active;
    Vec pos;
    float scale;
} M241DustSlot;

typedef struct {
    u32 state;
    u32 totalDepth;
    u32 hitPower;
    float targetY;
    float velY;
    float accelY;
    u32 shakeIdx;
    u32 shakeTimer;
    float spinTotal;
    float spinVel;
    float spinAccel;
    s16 texAnimId;
    omObjData *obj;
} M241Totem;

typedef struct {
    u32 state;
    s32 chr;
    u32 isWinner;
    float jumpHeight;
    float maxJumpHeight;
    float jumpT;
    float jumpStep;
    float poundStep;
    u32 releasedA;
    u32 poundLevel;
    u32 transSub;
    u32 transTimer;
    u32 flipTimer;
    float recoverTime;
    float recoverSpeed;
    u32 isCpu;
    u32 cpuDiff;
    u32 cpuPoundProb[3];
    u32 cpuHoldAProb;
    u32 cpuEarlyRelProb;
    u32 cpuHoldAFull;
    u32 cpuJumpWait;
    u16 btnHeld;
    u16 btnDown;
    omObjData *obj;
} M241Player;

typedef struct {
    Mp2MgFlow flow;
    s32 introState;
    u32 frameTimer;
    u32 gameOver;
    u32 winnerCount;
    u32 winners[M241_PLAYERS];
    s32 bgmStarted;
    s32 bgmIsStream;
    s32 bgmHandle;
    s32 resultShown;
    s32 finishTriggered;
    s32 exiting;
    s32 playStarted;
    s16 bgSprGrp;
    s16 stageMdlId;
    ANIMDATA *dustAnim[M241_DUST_TIERS];
    M241DustSlot dust[M241_DUST_SLOTS];
    M241Totem totem[M241_PLAYERS];
    M241Player player[M241_PLAYERS];
    s16 totemTexAnim0;
} M241Game;

#endif
