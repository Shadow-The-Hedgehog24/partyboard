/* MP3 port: the shared minigame flow of Mario Party 3's "minigame" overlay (MP3 B8A20.c,
 * func_800E5EA0 .. func_800E6F40, from m2c output of its assembly): wait for the wipe, START,
 * the game with its timer, FINISH, the winner message with its jingle, and the end count.
 * A game fills an Mp3MgFlow, calls Mp3MgFlowInit once and Mp3MgFlowMain every MP3 frame. */
#include "mp3/mp3game.h"

/* readable names for the fields of MP3's flow struct (decomp names unkNN, kept for the games) */
#define state unk00
#define kind unk01
#define timeDir unk02
#define timeMode unk03
#define newRecord unk04
#define scoreBox unk05
#define result unk06
#define startWait unk1C
#define time unk1E
#define timeMax unk20
#define finishWait unk22
#define endWait unk24

static Mp3MgFlow *mgFlow;           /* D_800EBDE0 */
static u16 mgFlowWait;              /* D_800EB910: frames waited in state 0 */
static u16 mgFlowStartTime;         /* D_800EB912 */
static u16 mgFlowPlayTime;          /* D_800EB914 */
static u16 mgFlowFinishTime;        /* D_800EB916 */
static u16 mgFlowResultTime;        /* D_800EB918 */
static u16 mgFlowResultDelay;       /* D_800EB91A: frames before the winner message */
static s16 mgFlowRecord;            /* D_800EB92A: record read in record mode (unk03 == 1) */
static s16 mgFlowRecordNo;          /* D_800EB92E */
static s16 mgFlowStartSeq = -1;     /* D_800EB930: song that starts with START */
static s16 mgFlowStartSeqTime;      /* D_800EB932 */
static s16 mgFlowResultShown;       /* D_800EB934 */
static s32 mgFlowTimerShown;        /* D_800EB93C */
static s32 mgFlowNewRecord;         /* D_800EB940 */

static void MgFlowStateSet(s8 state) /* func_800E6F0C */
{
    mgFlow->state = state;
}

/* func_800E5EA0 */
void Mp3MgFlowInit(Mp3MgFlow *flow)
{
    flow->state = 0;
    mgFlow = flow;
    if (flow->timeMode == 1) {
        /* MP4: record mode (the minigame overlay's record display, func_800E6300 ..) is not used
         * by the ported games yet */
        OSReport("mp3 mgflow: record mode not ported\n");
    }
    if ((mgFlow->scoreBox & 0xF0) != 0) {
        /* MP4: score boxes (func_800E9C20 ..) are not used by the ported games yet */
        OSReport("mp3 mgflow: score boxes %02x not ported\n", mgFlow->scoreBox);
    }
    mgFlowWait = 0;
    mgFlowStartTime = 0;
    mgFlowPlayTime = 0;
    mgFlowFinishTime = 0;
    mgFlowResultTime = 0;
    mgFlowResultDelay = 0;
    mgFlowStartSeq = -1;
    mgFlowStartSeqTime = 0;
    mgFlowResultShown = 0;
    mgFlowTimerShown = 0;
    mgFlowNewRecord = 0;
}

u8 Mp3MgFlowStateGet(void) /* func_800E6E8C */
{
    if (mgFlow == NULL) {
        return 5;
    }
    return mgFlow->state;
}

void Mp3MgFlowNext(void) /* func_800E6F1C */
{
    if (mgFlow != NULL) {
        mgFlow->state++;
    }
}

void Mp3MgFlowResultDelaySet(s16 frames) /* func_800E6F34 */
{
    mgFlowResultDelay = frames;
}

void Mp3MgFlowStartSeqSet(s16 seq, s16 time) /* func_800E6E5C / func_800E6E6C: D_800EB930/2 */
{
    mgFlowStartSeq = seq;
    mgFlowStartSeqTime = time;
}

static s16 MgFlowChr(s8 player)
{
    if (player < 0 || player >= 4) {
        return 0;
    }
    return GwPlayer[player].chr;
}

/* func_800E6F40 */
u8 Mp3MgFlowMain(void)
{
    s16 mes = 0;

    if (mgFlow == NULL) {
        return 5;
    }

    if (D_800D530C_main == 1) {
        MgFlowStateSet(5);
    }
    switch (mgFlow->state) {
        case 0:
            if (WipeStatGet() == 0) {
                if (mgFlow->startWait == 0) {
                    MgFlowStateSet(1);
                } else if (mgFlow->startWait != -1) {
                    mgFlow->startWait--;
                }
                mgFlowWait++;
            }
            break;
        case 1:
            if (mgFlowStartTime == 0) {
                switch (mgFlow->kind) {
                    case 0: mes = 3; break;
                    case 1: mes = 5; break;
                    case 2: mes = 4; break;
                    case 3: mes = 8; break;
                    case 4: mes = 6; break;
                    case 6: mes = 9; break;
                    case 5:
                    case 7: mes = 7; break;
                }
                GMesCreate(mes);
            } else if (mgFlowStartTime == 75) {
                MgFlowStateSet(2);
            }
            if (mgFlowStartSeqTime == (s16)mgFlowStartTime && mgFlowStartSeq != -1) {
                HuAudSeqPlay(mgFlowStartSeq);
            }
            mgFlowStartTime++;
            break;
        case 2:
            if (mgFlowPlayTime == 0 && mgFlow->timeMode == 2) {
                GMesCreate(GMES_MES_TIMER, 30, 160, 24);
            }
            switch (mgFlow->timeMode) {
                case 1:
                    if (mgFlow->timeMax == (s16)mgFlowPlayTime) {
                        MgFlowStateSet(3);
                    }
                    break;
                case 2:
                    func_8003F578_main((s16)(mgFlow->time / 30 + 1));
                    break;
            }
            if (mgFlow->timeMax != -1) {
                if (mgFlow->timeMax - 900 == (s16)mgFlowPlayTime) {
                    GMesCreate(GMES_MES_TIMER, 30, 160, 24);
                    mgFlowTimerShown = 1;
                } else if (mgFlow->timeMax - 900 < (s32)mgFlowPlayTime) {
                    func_8003F578_main((s16)((mgFlow->timeMax - mgFlowPlayTime) / 30 + 1));
                }
            }
            if (mgFlow->time != -1) {
                if (mgFlow->timeDir == 1) {
                    if (mgFlow->time == 0) {
                        MgFlowStateSet(3);
                        func_8003F578_main(0);
                    } else {
                        mgFlow->time--;
                    }
                } else if (mgFlow->timeDir == 0) {
                    if (mgFlow->time >= mgFlow->timeMax) {
                        MgFlowStateSet(3);
                    } else {
                        mgFlow->time++;
                    }
                }
            }
            mgFlowPlayTime++;
            break;
        case 3:
            if (mgFlowFinishTime == 0) {
                mgFlowPlayTime--;
                if ((s32)(mgFlowPlayTime * 2) < mgFlowRecord) {
                    mgFlow->newRecord = 1;
                    /* MP4: MP3 GWMgRecordSet(mgFlowRecordNo, time * 2): no MP3 records kept yet */
                    mgFlow->endWait = mgFlow->endWait + 75;
                    mgFlowNewRecord = 1;
                }
                if (mgFlow->timeMode == 2 || mgFlowTimerShown != 0) {
                    func_8003F5C0_main();
                }
                switch (mgFlow->kind) {
                    case 0: mes = 0x0E; break;
                    case 1: mes = 0x10; break;
                    case 2: mes = 0x0F; break;
                    case 3: mes = 0x13; break;
                    case 4: mes = 0x11; break;
                    case 6: mes = 0x14; break;
                    case 5:
                    case 7: mes = 0x12; break;
                }
                GMesCreate(mes);
                HuAudSeqFadeOut(120);
            }
            if (mgFlow->finishWait == 0) {
                MgFlowStateSet(4);
            } else if (mgFlow->finishWait != -1) {
                mgFlow->finishWait--;
            }
            mgFlowFinishTime++;
            break;
        case 4:
            mgFlowResultShown = 0;
            if (mgFlowResultTime == 0 && mgFlow->newRecord == 1) {
                mgFlowResultDelay = 75;
                GMesCreate(0x1B);
            }
            if (mgFlowResultTime == mgFlowResultDelay) {
                switch (mgFlow->result) {
                    case 0:
                        GMesCreate(GMES_MES_MG_WINNER, MgFlowChr(mgFlow->unk18));
                        if (mgFlow->newRecord == 1) {
                            HuAudSeqPlay(0x6A);
                        } else if (mgFlow->kind == 4) {
                            HuAudSeqPlay(0x67);
                        } else {
                            HuAudSeqPlay(0x65);
                        }
                        break;
                    case 1:
                        GMesCreate(GMES_MES_MG_WINNERS_2, MgFlowChr(mgFlow->unk18), MgFlowChr(mgFlow->unk19));
                        HuAudSeqPlay(mgFlow->newRecord == 1 ? 0x6A : 0x66);
                        break;
                    case 2:
                        GMesCreate(0x22, MgFlowChr(mgFlow->unk18), MgFlowChr(mgFlow->unk19), MgFlowChr(mgFlow->unk1A));
                        HuAudSeqPlay(0x66);
                        break;
                    case 3:
                        GMesCreate(0x23, MgFlowChr(mgFlow->unk18), MgFlowChr(mgFlow->unk19), MgFlowChr(mgFlow->unk1A),
                            MgFlowChr(mgFlow->unk1B));
                        HuAudSeqPlay(0x66);
                        break;
                    case 4:
                        GMesCreate(GMES_MES_MG_DRAW);
                        HuAudSeqPlay(0x6C);
                        break;
                    case 5:
                        GMesCreate(0x24);
                        HuAudSeqPlay(0x68);
                        break;
                    case 6:
                        GMesCreate(0x25);
                        HuAudSeqPlay(0x6C);
                        break;
                    case 7:
                        GMesCreate(0x1D);
                        HuAudSeqPlay(0x6B);
                        break;
                    case 8:
                        GMesCreate(0x17);
                        break;
                }
                mgFlowResultShown = 1;
            }
            if (mgFlow->endWait == 0) {
                MgFlowStateSet(5);
            } else if (mgFlow->endWait != -1) {
                mgFlow->endWait--;
            }
            mgFlowResultTime++;
            break;
    }
    return mgFlow->state;
}
