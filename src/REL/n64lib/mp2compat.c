/* Mario Party 2 (N64) compatibility layer & minigame flow on top of shared n64lib.
 * Supports 4P, 1v3, 2v2, Battle, Duel, and Item minigames. */
#include "n64mg/mp2game.h"

Mp2GwPlayer Mp2GwPlayerTbl[4];

static s32 mp2GameKind;
static s32 mp2GameEnded;
static s16 mp2BattleCoins[4];
static s32 mp2BattleCoinsSet;

static Mp2MgFlow *mp2Flow;
static u16 mp2FlowStartTime;
static u16 mp2FlowPlayTime;
static u16 mp2FlowFinishTime;
static u16 mp2FlowResultTime;
static u16 mp2FlowResultDelay;
static s32 mp2FlowTimerShown;

void Mp2GameSetup(s32 kind, s32 dataDir, const s32 *mp2Nums, s32 count)
{
    s32 i;

    N64GameStart(N64_GAME_MP2);
    N64DataSetup(dataDir, mp2Nums, count);
    mp2GameKind = kind;
    mp2GameEnded = FALSE;
    mp2BattleCoinsSet = FALSE;
    mp2Flow = NULL;
    for (i = 0; i < 4; i++) {
        Mp2GwPlayerTbl[i].group = GWPlayerCfg[i].group;
        Mp2GwPlayerTbl[i].chr = GWPlayerCfg[i].character;
        Mp2GwPlayerTbl[i].pad = GWPlayerCfg[i].pad_idx;
        Mp2GwPlayerTbl[i].stat = GWPlayerCfg[i].iscom ? PLAYER_IS_CPU : 0;
        Mp2GwPlayerTbl[i].cpu_difficulty = GWPlayerCfg[i].diff;
        Mp2GwPlayerTbl[i].bonusCoin = 0;
        Mp2GwPlayerTbl[i].coin = GWPlayer[i].coins;
        Mp2GwPlayerTbl[i].itemWon = -1;
        mp2BattleCoins[i] = 0;
    }
}

void Mp2BattleRankCoinsSet(const s16 *coins)
{
    s32 i;

    if (coins == NULL) {
        return;
    }
    for (i = 0; i < 4; i++) {
        mp2BattleCoins[i] = coins[i];
    }
    mp2BattleCoinsSet = TRUE;
}

void Mp2ItemRewardSet(s32 player, s32 itemId)
{
    if (player < 0 || player >= 4) {
        return;
    }
    Mp2GwPlayerTbl[player].itemWon = (s16)itemId;
}

void Mp2OutView(omObjData *obj)
{
    (void)obj;
}

void Mp2OutViewMulti(omObjData *obj)
{
    (void)obj;
}

/* ---- MP2 shared minigame flow ---- */
void Mp2MgFlowInit(Mp2MgFlow *flow)
{
    mp2Flow = flow;
    if (flow == NULL) {
        return;
    }
    flow->state = MP2_FLOW_WIPE;
    mp2FlowStartTime = 0;
    mp2FlowPlayTime = 0;
    mp2FlowFinishTime = 0;
    mp2FlowResultTime = 0;
    mp2FlowResultDelay = 0;
    mp2FlowTimerShown = 0;
}

u8 Mp2MgFlowStateGet(void)
{
    return (mp2Flow != NULL) ? mp2Flow->state : MP2_FLOW_END;
}

void Mp2MgFlowNext(void)
{
    if (mp2Flow != NULL) {
        mp2Flow->state++;
    }
}

void Mp2MgFlowResultDelaySet(s16 frames)
{
    mp2FlowResultDelay = (u16)(frames > 0 ? frames : 0);
}

static s32 Mp2FlowChr(s8 player)
{
    if (player >= 0 && player < 4) {
        return Mp2GwPlayerTbl[player].chr;
    }
    return 0;
}

u8 Mp2MgFlowMain(void)
{
    s32 fps;

    if (mp2Flow == NULL) {
        return MP2_FLOW_END;
    }
    if (N64ExitRequested()) {
        mp2Flow->state = MP2_FLOW_END;
    }
    fps = (N64TickDivGet() == 1) ? 60 : 30;

    switch (mp2Flow->state) {
    case MP2_FLOW_WIPE:
        if (WipeStatGet() == 0) {
            if (mp2Flow->startWait == 0) {
                mp2Flow->state = MP2_FLOW_START;
            } else if (mp2Flow->startWait > 0) {
                mp2Flow->startWait--;
            }
        }
        break;
    case MP2_FLOW_START:
        if (mp2FlowStartTime == 0) {
            N64GMesCreate(N64_GMES_MG_START);
        } else if (mp2FlowStartTime >= 75) {
            mp2Flow->state = MP2_FLOW_PLAY;
        }
        if (mp2Flow->startSeq >= 0 && mp2Flow->startSeqDelay == (s16)mp2FlowStartTime) {
            N64SeqPlay(mp2Flow->startSeq);
        }
        mp2FlowStartTime++;
        break;
    case MP2_FLOW_PLAY:
        if (mp2FlowPlayTime == 0 && mp2Flow->timeMode == 2) {
            N64GMesCreate(N64_GMES_TIMER, mp2Flow->time / fps + 1);
            mp2FlowTimerShown = 1;
        }
        if (mp2Flow->timeMode == 2 && mp2FlowTimerShown) {
            N64GMesTimerSet(mp2Flow->time / fps + 1);
        }
        if (mp2Flow->timeMax > 0) {
            s32 warnFrames = 30 * fps;
            if (mp2Flow->timeMax - warnFrames == (s32)mp2FlowPlayTime && !mp2FlowTimerShown) {
                N64GMesCreate(N64_GMES_TIMER, 30);
                mp2FlowTimerShown = 1;
            } else if (mp2FlowTimerShown && mp2Flow->timeMode != 2) {
                s32 rem = mp2Flow->timeMax - (s32)mp2FlowPlayTime;
                N64GMesTimerSet(rem > 0 ? (rem / fps + 1) : 0);
            }
        }
        if (mp2Flow->time >= 0) {
            if (mp2Flow->timeDir == 1) {
                if (mp2Flow->time == 0) {
                    N64GMesTimerSet(0);
                    mp2Flow->state = MP2_FLOW_FINISH;
                } else {
                    mp2Flow->time--;
                }
            } else {
                if (mp2Flow->timeMax > 0 && mp2Flow->time >= mp2Flow->timeMax) {
                    mp2Flow->state = MP2_FLOW_FINISH;
                } else {
                    mp2Flow->time++;
                }
            }
        }
        mp2FlowPlayTime++;
        break;
    case MP2_FLOW_FINISH:
        if (mp2FlowFinishTime == 0) {
            if (mp2FlowTimerShown) {
                N64GMesTimerKill();
                mp2FlowTimerShown = 0;
            }
            N64GMesCreate(N64_GMES_MG_FINISH);
            N64SeqFadeOut(120);
        }
        if (mp2Flow->finishWait == 0) {
            mp2Flow->state = MP2_FLOW_RESULT;
        } else if (mp2Flow->finishWait > 0) {
            mp2Flow->finishWait--;
        }
        mp2FlowFinishTime++;
        break;
    case MP2_FLOW_RESULT:
        if (mp2FlowResultTime == mp2FlowResultDelay) {
            switch (mp2Flow->result) {
            case MP2_RESULT_WIN1:
                N64GMesCreate(N64_GMES_MG_WINNER, Mp2FlowChr(mp2Flow->winners[0]));
                if (mp2Flow->winJingle >= 0) N64JinglePlay(mp2Flow->winJingle);
                break;
            case MP2_RESULT_WIN2:
                N64GMesCreate(N64_GMES_MG_WINNERS_2, Mp2FlowChr(mp2Flow->winners[0]),
                    Mp2FlowChr(mp2Flow->winners[1]));
                if (mp2Flow->winJingle >= 0) N64JinglePlay(mp2Flow->winJingle);
                break;
            case MP2_RESULT_WIN3:
                N64GMesCreate(N64_GMES_MG_WINNERS_3, Mp2FlowChr(mp2Flow->winners[0]),
                    Mp2FlowChr(mp2Flow->winners[1]), Mp2FlowChr(mp2Flow->winners[2]));
                if (mp2Flow->winJingle >= 0) N64JinglePlay(mp2Flow->winJingle);
                break;
            case MP2_RESULT_WIN4:
                N64GMesCreate(N64_GMES_MG_WINNERS_4, Mp2FlowChr(mp2Flow->winners[0]),
                    Mp2FlowChr(mp2Flow->winners[1]), Mp2FlowChr(mp2Flow->winners[2]),
                    Mp2FlowChr(mp2Flow->winners[3]));
                if (mp2Flow->winJingle >= 0) N64JinglePlay(mp2Flow->winJingle);
                break;
            case MP2_RESULT_DRAW:
                N64GMesCreate(N64_GMES_MG_DRAW);
                if (mp2Flow->drawJingle >= 0) N64JinglePlay(mp2Flow->drawJingle);
                break;
            case MP2_RESULT_CLEAR:
                N64GMesCreate(N64_GMES_MG_CLEAR);
                if (mp2Flow->winJingle >= 0) N64JinglePlay(mp2Flow->winJingle);
                break;
            case MP2_RESULT_MISS:
                N64GMesCreate(N64_GMES_MG_MISS);
                if (mp2Flow->drawJingle >= 0) N64JinglePlay(mp2Flow->drawJingle);
                break;
            default:
                break;
            }
        }
        if (mp2Flow->endWait == 0) {
            mp2Flow->state = MP2_FLOW_END;
        } else if (mp2Flow->endWait > 0) {
            mp2Flow->endWait--;
        }
        mp2FlowResultTime++;
        break;
    default:
        break;
    }
    return mp2Flow->state;
}

void Mp2OvlReturnEx(void)
{
    s32 i, winner = -1, winners = 0;

    if (mp2GameEnded) {
        return;
    }
    mp2GameEnded = TRUE;

    if (mp2GameKind == MP2_KIND_BATTLE && mp2BattleCoinsSet) {
        for (i = 0; i < 4; i++) {
            if (mp2BattleCoins[i] > 0) {
                N64BonusCoinAdd(i, mp2BattleCoins[i]);
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (Mp2GwPlayerTbl[i].bonusCoin > 0) {
                N64BonusCoinAdd(i, Mp2GwPlayerTbl[i].bonusCoin);
                winner = i;
                winners++;
            }
        }
        if (mp2GameKind == MP2_KIND_DUEL) {
            N64DuelResultSet(winners == 1 ? winner : -1);
        }
    }
    N64OvlReturn();
}
