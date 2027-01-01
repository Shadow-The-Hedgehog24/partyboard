#ifndef MP7_ACTMAN_H
#define MP7_ACTMAN_H

#include "game/object.h"
#include "game/hu3d.h"
#include "game/pad.h"
#include "mp7/mp7base.h"
#include "mp7/colman.h"

typedef struct MgPlayer_s MGPLAYER;
typedef struct MgActor_s MGACTOR;

typedef void (*MGPLAYER_MODE_FUNC)(MGPLAYER *playerP);
typedef void (*MGACTOR_CORRECT_HOOK)(MGACTOR *actorP, int param);

#define MGPLAYER_ATTR_COMSTK (1 << 0)
#define MGPLAYER_ATTR_HEADJUMP_OFF (1 << 1)
#define MGPLAYER_ATTR_STUNOFF (1 << 2)

#define MGPLAYER_ATTR_ANGLELOCK (1 << 8)
#define MGPLAYER_ATTR_MOVEOFF (1 << 9)
#define MGPLAYER_ATTR_PAUSE (1 << 10)
#define MGPLAYER_ATTR_VIBKILL (1 << 11)

#define MGPLAYER_VIBATTR_SQUISH (1 << 0)
#define MGPLAYER_VIBATTR_HEADJUMP (1 << 1)
#define MGPLAYER_VIBATTR_SQUISH_FAST (1 << 2)
#define MGPLAYER_VIBATTR_HIT_SRC (1 << 3)
#define MGPLAYER_VIBATTR_KNOCKBACK_SRC (1 << 4)
#define MGPLAYER_VIBATTR_SQUISH_HARD_SRC (1 << 5)
#define MGPLAYER_VIBATTR_HIT (1 << 6)
#define MGPLAYER_VIBATTR_KNOCKBACK (1 << 7)
#define MGPLAYER_VIBATTR_SQUISH_HARD (1 << 8)

#define MGPLAYER_MODEATTR_SQUISH (1 << 0)
#define MGPLAYER_MODEATTR_SQUISH_HARD (1 << 1)
#define MGPLAYER_MODEATTR_HIPDROP_OFF (1 << 2)
#define MGPLAYER_MODEATTR_STKLOCK (1 << 3)
#define MGPLAYER_MODEATTR_HEADJUMP (MGPLAYER_MODEATTR_HIPDROP_OFF|MGPLAYER_MODEATTR_STKLOCK)
#define MGPLAYER_MODEATTR_AIR (1 << 4)

#define MGPLAYER_ACTFLAG_WALK (1 << 0)
#define MGPLAYER_ACTFLAG_JUMP (1 << 1)
#define MGPLAYER_ACTFLAG_PUNCH (1 << 2)
#define MGPLAYER_ACTFLAG_KICK (1 << 3)
#define MGPLAYER_ACTFLAG_HIPDROP (1 << 4)
#define MGPLAYER_ACTFLAG_STUN (1 << 5)

#define MGPLAYER_MODE_WALK 0
#define MGPLAYER_MODE_JUMP 1
#define MGPLAYER_MODE_FALL 2
#define MGPLAYER_MODE_PUNCH 3
#define MGPLAYER_MODE_KICK 4
#define MGPLAYER_MODE_HIPDROP 5
#define MGPLAYER_MODE_HIT 6
#define MGPLAYER_MODE_KNOCKBACK 7
#define MGPLAYER_MODE_SQUISH 8
#define MGPLAYER_MODE_SQUISH_HARD 9

#define MGPLAYER_MODE_MAX 18

#define MGPLAYER_STUN_NONE 0
#define MGPLAYER_STUN_HIT 1
#define MGPLAYER_STUN_KNOCKBACK 2
#define MGPLAYER_STUN_SQUISH 3
#define MGPLAYER_STUN_SQUISH_HARD 4

#define MGPLAYER_STUN_BLINK 5
#define MGPLAYER_STUN_FREEZE 6

#define MGPLAYER_MOT_IDLE 0
#define MGPLAYER_MOT_WALK 1
#define MGPLAYER_MOT_RUN 2
#define MGPLAYER_MOT_JUMP 3
#define MGPLAYER_MOT_LAND 4
#define MGPLAYER_MOT_PUNCH 5
#define MGPLAYER_MOT_KICK 6
#define MGPLAYER_MOT_HIPDROP 7
#define MGPLAYER_MOT_HIPDROP_LAND 8
#define MGPLAYER_MOT_HIPDROP_END 9
#define MGPLAYER_MOT_HIT_BACK 10
#define MGPLAYER_MOT_HIT_FRONT 11
#define MGPLAYER_MOT_KNOCKBACK_BACK 12
#define MGPLAYER_MOT_KNOCKBACK_FRONT 13
#define MGPLAYER_MOT_KNOCKBACK_BACK_END 14
#define MGPLAYER_MOT_KNOCKBACK_FRONT_END 15
#define MGPLAYER_MOT_NUM 16

/* MP7 layout (size 0x9C, checked against MP7 main.dol CreateActor/MgActorExec). MP5 names,
 * MP7 order: MP7 games and recompiled code may use the offsets directly. */
struct MgActor_s {
    s8 no;                  /* 0x00 */
    int mdlId;              /* 0x04 */
    u8 attr;                /* 0x08: bit 0 = despawned */
    int param;              /* 0x0C */
    int type;               /* 0x10 */
    HuVecF oldPos;          /* 0x14 */
    HuVecF forceA;          /* 0x20: slope slide */
    HuVecF forceB;          /* 0x2C: head-jump push */
    float terminalVelY;     /* 0x38 */
    int correctHookParam;   /* 0x3C */
    MGACTOR_CORRECT_HOOK correctHook; /* 0x40 */
    HuVecF vel;             /* 0x44: local move (MgActorPushSet) */
    HuVecF pos;             /* 0x50 */
    HuVecF forceC;          /* 0x5C: MP7 only, world move (MgActorVelSet) */
    float rotY;             /* 0x68 */
    float gravity;          /* 0x6C */
    float velY;             /* 0x70 */
    u16 colMesh;            /* 0x74 */
    HuVecF moveDir;         /* 0x78: MP7 = offset of the last collision point */
    HuVecF colNorm;         /* 0x84 */
    u32 colGroundAttr;      /* 0x90 */
    HSFOBJECT *colObj;      /* 0x94 */
    s16 colFace;            /* 0x98 */
};

struct MgPlayer_s {
    s16 playerNo;
    s16 charNo;
    s8 padNo;
    s8 camBit;
    OMOBJ *omObj;
    u32 actionFlag;
    u16 motNo;
    s8 stunType;
    float stunAngle;
    float stunTime;
    float squishTime;
    u16 attr;
    u16 modeAttr;
    u16 vibAttr;
    s16 subMode;
    int mode;
    float timer;
    float squishOldHeight;
    s16 work[4];
    MGACTOR *actor;
    MGPLAYER_MODE_FUNC modeFunc[MGPLAYER_MODE_MAX];
};

typedef struct MgActorParam_s {
    float height;
    float radius;
    int param;
    int type;
    COL_NARROW_HOOK narrowHook;
    u32 attr;
    int correctHookParam;
    MGACTOR_CORRECT_HOOK correctHook; 
} MGACTOR_PARAM;

typedef struct MgActorColMapPoly_s {
    HuVecF pos;
    u32 code;
    int mdlNo;
    HSFOBJECT *obj;
    int triNo;
} MGACTOR_COLMAP_POLY;


#ifdef __cplusplus
extern "C" {
#endif


BOOL MgPlayerComStkOn(MGPLAYER *playerP);
void MgPlayerComStkOff(MGPLAYER *playerP);
BOOL MgPlayerVecChase(MGPLAYER *playerP, HuVecF *pos, float velZ, float radius);
BOOL MgActorVecChase(MGPLAYER *playerP, HuVecF *pos, float velZ, float radius); /* MP7: takes the player */
BOOL MgActorVecChaseAlways(MGACTOR *actorP, HuVecF *pos, float velZ, float radius);
void MgPlayerVibrateCreate(MGPLAYER *playerP);
void MgPlayerVibrateKill(MGPLAYER *playerP);
BOOL MgPlayerModeLandSet(MGPLAYER *playerP, int mode);
BOOL MgPlayerModeSet(MGPLAYER *playerP, int mode);

void MgActorInit(void);
void MgActorClose(void);
OMOBJMAN *MgActorObjectSetup(void);
void MgPlayerPadSet(MGPLAYER *playerP, int stkX, int stkY, int btnDown, int btn);
void MgActorColMapInit(HU3DMODELID *mdlId, s16 mdlNum, int bodyMax);
void MgActorColAttrSet(MGACTOR *actorP, u32 mask);
void MgActorColAttrReset(MGACTOR *actorP, u32 mask);
u32 MgActorColAttrGet(MGACTOR *actorP, u32 mask);
void MgPlayerModeFuncSet(MGPLAYER *playerP, MGPLAYER_MODE_FUNC *funcTbl);
MGPLAYER *MgPlayerCreate(s16 playerNo, MGACTOR_PARAM *param, s16 model, s16 camBit, u32 actionFlag, unsigned int *motDataNum);
MGPLAYER *MgPlayerCreateJumpAlt(s16 playerNo, MGACTOR_PARAM *param, s16 model, s16 camBit, u32 actionFlag, unsigned int *motDataNum, unsigned int flag);
MGACTOR *MgActorCreate(MGACTOR_PARAM *param, int mdlId);
void MgActorColMapMaskSet(int mdlNo, u32 mask);
u32 MgActorColMapMaskGet(int mdlNo);
void MgActorColCylReset(void);
void MgActorColCylSet(void);

void MgActorKill(MGACTOR *actorP);

void MgActorExec(void);

BOOL MgActorColMapPolyGet(HuVecF *pos1, HuVecF *pos2, u32 mask, MGACTOR_COLMAP_POLY *outPoly);
void MgActorPosUpdate(MGACTOR *actorP, HuVecF *pos);
void MgActorPosSet(MGACTOR *actorP, HuVecF *pos);

void MgPlayerPauseOn(MGPLAYER *playerP);
void MgPlayerPauseOff(MGPLAYER *playerP, HuVecF *pos);
void MgActorPauseOn(MGACTOR *actorP);
void MgActorPauseOff(MGACTOR *actorP, HuVecF *pos);

void MgActorColAttrParamSet(COL_ATTRPARAM *param, u32 polyAttr);
void MgActorColAttrParamGet(COL_ATTRPARAM *param, u32 polyAttr);

u16 MgPlayerAttrCheck(MGPLAYER *playerP, u16 attr);
void MgPlayerAttrReset(MGPLAYER *playerP, u16 attr);
void MgPlayerAttrSet(MGPLAYER *playerP, u16 attr);

u16 MgPlayerVibAttrCheck(MGPLAYER *playerP, u16 attr);
void MgPlayerVibAttrReset(MGPLAYER *playerP, u16 attr);
void MgPlayerVibAttrSet(MGPLAYER *playerP, u16 attr);

u16 MgPlayerModeAttrCheck(MGPLAYER *playerP, u16 attr);
void MgPlayerModeAttrReset(MGPLAYER *playerP, u16 attr);
void MgPlayerModeAttrSet(MGPLAYER *playerP, u16 attr);

BOOL MgPlayerStunSet(MGPLAYER *playerP, int stunType, float angle, int maxTime);


void MgActorColMaskSet(MGACTOR *actorP, u32 mask);
u32 MgActorColMaskGet(MGACTOR *actorP);
void MgActorBodyColOff(MGACTOR *actorP);
void MgActorBodyColOn(MGACTOR *actorP);
void MgActorPosGet(MGACTOR *actorP, HuVecF *pos);
/* MP7-only (actman.c, from MP7 main.dol) */
void MgActorPosSetRaw(MGACTOR *actorP, HuVecF *pos);
void MgActorPosSetHit(MGPLAYER *playerP, HuVecF *pos);
BOOL MgPlayerHitModeSet(MGPLAYER *playerP);
void MgActorRotYSet(MGACTOR *actorP, float rotY);
void MgActorRotYGet(MGACTOR *actorP, float *rotY);
void MgActorGravitySet(MGACTOR *actorP, float gravity);
void MgActorVelYSet(MGACTOR *actorP, float velY);
void MgActorPushSet(MGACTOR *actorP, HuVecF *vel);
void MgActorVelSet(MGACTOR *actorP, HuVecF *vel);
BOOL MgActorModeSet(MGACTOR *actorP, u32 *colMesh);    /* reads: last ground mesh */
BOOL MgActorColNormalSet(MGACTOR *actorP, HuVecF *normal); /* reads: last ground normal */
BOOL MgActorColCodeSet(MGACTOR *actorP, u32 *code);    /* reads: last ground attr */
void MgPlayerDespawn(MGPLAYER *playerP);
void MgPlayerDespawnSet(MGACTOR *actorP);
void MgPlayerSpawn(MGPLAYER *playerP, HuVecF *pos);
void MgPlayerSpawnSet(MGACTOR *actorP, HuVecF *pos);
void MgPlayerColDisable(MGACTOR *actorP);
void MgActorColMapAttrParamSet(COL_ATTRPARAM *param, u32 polyAttr);
void MgActorColMapAttrParamGet(COL_ATTRPARAM *param, u32 polyAttr);
void MgActorAltColSet(void);
void MgActorAltColReset(void);
void MgPlayerColAttrSet(MGPLAYER *playerP, u16 attr);
u16 MgPlayerColAttrCheck(MGPLAYER *playerP, u16 attr);

#ifdef __cplusplus
};
#endif

#endif