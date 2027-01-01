#ifndef MP7_MGSCORE_H
#define MP7_MGSCORE_H

#include "dolphin/types.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "mp7/mp7base.h"
#include "mp7/mp7base.h"

#define MGSCORE_DIGIT_MAX 7

typedef struct MgScore_s {
    int mode;
    int prevMode;
    HuVec2f pos;
    HuVec2f scale;
    HuVec2f digitScale;
    HuVec2f unitOfs;
    float zRot;
    float digitW;
    float tpLvl;
    u8 r;
    u8 g;
    u8 b;
    int value;
    int maxDigit;
    int unk40; /* v17z200: MP7 has a field here (0x40), so sprId 0x44, digitAnim 0x58,
                  proc 0x5C like MP7's MgScoreInit. Ice Moves reads digitAnim at 0x58. */
    HUSPRID *sprId;
    HUSPRGRPID grpId;
    s16 prio;
    BOOL dispF;
    BOOL validF;
    BOOL dispLeadZeroF;
    ANIMDATA *digitAnim;
    HUPROCESS * proc;
} MGSCORE;


MGSCORE *MgScoreCreate(int digitFile, int unitFile, BOOL dispLeadZeroF);
MGSCORE *MgScoreInit(int digitFile);
void MgScoreKill(MGSCORE *score);
int MgScoreModeGet(MGSCORE *score);
void MgScoreValueSet(MGSCORE *score, float value); /* MP7: float */
float MgScoreValueGet(MGSCORE *score);
void MgScoreValueIntSet(MGSCORE *score, int value);
int MgScoreValueIntGet(MGSCORE *score);
void MgScoreValueNowSet(MGSCORE *score, int value);
void MgScoreSpeedSet(MGSCORE *score, int speed);
void MgScoreUnitSet(MGSCORE *score, s16 bank);
void MgScoreDigitNumSet(MGSCORE *score, int digitNum);
void MgScoreDigitNumGet(MGSCORE *score, int *digitNum);
void MgScorePosSet(MGSCORE *score, float posX, float posY);
void MgScorePosGet(MGSCORE *score, float *posX, float *posY);
void MgScoreScaleSet(MGSCORE *score, float scaleX, float scaleY);
void MgScoreScaleGet(MGSCORE *score, float *scaleX, float *scaleY);
void MgScoreDigitScaleSet(MGSCORE *score, float scaleX, float scaleY);
void MgScoreZRotSet(MGSCORE *score, float zRot);
void MgScoreZRotGet(MGSCORE *score, float *zRot);
void MgScoreTPLvlSet(MGSCORE *score, float tpLvl);
void MgScoreTPLvlGet(MGSCORE *score, float *tpLvl);
void MgScoreColorSet(MGSCORE *score, u8 r, u8 g, u8 b);
void MgScoreMaxDigitSet(MGSCORE *score, int maxDigit);
void MgScoreMaxDigitGet(MGSCORE *score, int *maxDigit);
void MgScoreDigitWidthSet(MGSCORE *score, float digitW);
void MgScoreDigitWidthGet(MGSCORE *score, float *digitW);
void MgScoreDispOn(MGSCORE *score);
void MgScoreDispOff(MGSCORE *score);
void MgScorePriSet(MGSCORE *score, s16 arg1);
void MgScoreModeDefaultSet(MGSCORE *score);

#endif