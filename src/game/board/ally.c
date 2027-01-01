#include "game/board/ally.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/roll.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/window.h"
#include "game/board/com.h"
#include "game/board/orb.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/dvd.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "game/hsfload.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"
#include "game/wipe.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define ALLY_MAX_PER_PLAYER 3
#define ALLY_TRAIL_LEN      48
#define ALLY_DEF_COUNT      20

typedef struct {
    const char *mdlArchive;
    s16 mdlFile;
    const char *motArchive;
    s16 motIdle;
    s16 motWalk;
    s16 motJump;
    float scale;
    float yOfs;
    const char *name;
    s8 charId;
} AllyDef;

typedef struct {
    u8 allyId;
    u8 motState;
    s8 rollVal;
    u8 pad3;
    s16 mdlId;
    s16 motIdle;
    s16 motWalk;
    s16 motJump;
    s16 diceMdl;
    s16 numMdl;
    s16 diceTimer;
    s16 numTimer;
    float scale;
    float yOfs;
    Vec pos;
    float rotY;
} AllyVisSlot;

static const AllyDef allyDefs[ALLY_DEF_COUNT] = {
    { DATADIR_PREFIX "/mariomdl1.bin",    2,   DATADIR_PREFIX "/mariomot.bin",    0,   3,  47, 0.88f,  0.0f, "Mario",         0 },
    { DATADIR_PREFIX "/luigimdl1.bin",    2,   DATADIR_PREFIX "/luigimot.bin",    0,   3,  47, 0.88f,  0.0f, "Luigi",         1 },
    { DATADIR_PREFIX "/peachmdl1.bin",    2,   DATADIR_PREFIX "/peachmot.bin",    0,   3,  47, 0.88f,  0.0f, "Peach",         2 },
    { DATADIR_PREFIX "/yoshimdl1.bin",    2,   DATADIR_PREFIX "/yoshimot.bin",    0,   3,  47, 0.88f,  0.0f, "Yoshi",         3 },
    { DATADIR_PREFIX "/wariomdl1.bin",    2,   DATADIR_PREFIX "/wariomot.bin",    0,   3,  47, 0.88f,  0.0f, "Wario",         4 },
    { DATADIR_PREFIX "/donkeymdl1.bin",   2,   DATADIR_PREFIX "/donkeymot.bin",   0,   3,  47, 0.86f,  0.0f, "Donkey Kong",   5 },
    { DATADIR_PREFIX "/daisymdl1.bin",    2,   DATADIR_PREFIX "/daisymot.bin",    0,   3,  47, 0.88f,  0.0f, "Daisy",         6 },
    { DATADIR_PREFIX "/waluigimdl1.bin",  2,   DATADIR_PREFIX "/waluigimot.bin",  0,   3,  47, 0.88f,  0.0f, "Waluigi",       7 },
    { DATADIR_PREFIX "/toadmdl1.bin",     2,   DATADIR_PREFIX "/toadmot.bin",     0,   3,  47, 0.88f,  0.0f, "Toad",          8 },
    { DATADIR_PREFIX "/boomdl1.bin",      2,   DATADIR_PREFIX "/boomot.bin",      0,   3,  47, 0.88f, 42.0f, "Boo",           9 },
    { DATADIR_PREFIX "/koopakidmdl1.bin", 2,   DATADIR_PREFIX "/koopakidmot.bin", 0,   3,  47, 0.88f,  0.0f, "Koopa Kid",    10 },
    { DATADIR_PREFIX "/koopamdl1.bin",    2,   DATADIR_PREFIX "/drybonesmot.bin", 0,   3,  47, 0.88f,  0.0f, "Koopa Troopa", 11 },
    { DATADIR_PREFIX "/drybonesmdl1.bin", 2,   DATADIR_PREFIX "/drybonesmot.bin", 0,   3,  47, 0.88f,  0.0f, "Dry Bones",    12 },
    { DATADIR_PREFIX "/birdomdl1.bin",    2,   DATADIR_PREFIX "/birdomot.bin",    0,   3,  47, 0.88f,  0.0f, "Birdo",        13 },
    { DATADIR_PREFIX "/bguest.bin",       5,   DATADIR_PREFIX "/bguest.bin",      9,  10,  12, 0.90f,  0.0f, "Goomba",       -1 },
    { DATADIR_PREFIX "/bguest.bin",      13,   DATADIR_PREFIX "/bguest.bin",     14,  15,  17, 0.88f,  0.0f, "Shy Guy",      -1 },
    { DATADIR_PREFIX "/w34.bin",        100,   DATADIR_PREFIX "/w34.bin",       101, 102, 106, 0.92f, 60.0f, "Monty Mole",   -1 },
    { DATADIR_PREFIX "/bowsermdl1.bin",   2,   DATADIR_PREFIX "/bowsermot.bin",   0,   3,  47, 0.82f,  0.0f, "Bowser",       15 },
    { DATADIR_PREFIX "/shadowmdl1.bin",   2,   DATADIR_PREFIX "/lancelotmot.bin", 0,   3,  47, 0.88f,  0.0f, "Shadow",       16 },
    { DATADIR_PREFIX "/pangoromdl1.bin",  2,   DATADIR_PREFIX "/pangoromot.bin",  0,   3,  47, 0.85f,  0.0f, "Pangoro",      17 },
};

static AllyVisSlot allyVis[4][ALLY_MAX_PER_PLAYER];
static AllyVisSlot allyBoardStand;
static s32 allyTrailCount[4];
static s32 allyTrailHead[4];
static Vec allyTrailPos[4][ALLY_TRAIL_LEN];
static u8 allyList[4][ALLY_MAX_PER_PLAYER];
static char allyWinText[256];

static OMOBJ *allyObj = NULL;
static u32 allyTick = 0;
static u8 allyRollReady[4];
static s8 allyRollSum[4];
static u8 allyWasRolling[4];
static s16 allyLastSpace[4];
static u16 allyTurnSeen = 0;
static s8 buddyRespawnWait = 0;
static s8 buddyBoardTurns = 0;
static s16 buddyBoardSpace = 0;
static s8 buddyTurnsLeft = 0;
static s8 buddyOwner = -1;
static u8 buddyId = 0;
static u8 smpAllyRespawnWait = 0;
static s16 smpAllyBoardSpace = 0;
static u8 smpAllyBoardId = 0;

static s32 AllyRulesMode(void)
{
    s32 r = GWRulesGet();
    return (r != 0) ? r : 4;
}

static BOOL AllyIsNativeSmpBoard(void)
{
    s32 c = GWBoardCustomGet();
    return (c >= 41 && c <= 44);
}

static BOOL AllyIsClassicFlatStarBoard(void)
{
    s32 c = GWBoardCustomGet();
    return (c >= 13 && c <= 18) || c == 33 || (c >= 19 && c <= 26) || (c >= 27 && c <= 32);
}

static void AllySayText(const char *msg)
{
    strcpy(allyWinText, "\x0B");
    OrbTextCat(allyWinText, 216, msg);
    OrbTextCat(allyWinText, 220, "\xFF");
    BoardWinCreate(0, (uintptr_t)allyWinText, -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static void AllyVisSlotClear(AllyVisSlot *slot)
{
    if (slot->diceMdl >= 0) {
        BoardModelKill(slot->diceMdl);
        slot->diceMdl = -1;
    }
    if (slot->numMdl >= 0) {
        BoardModelKill(slot->numMdl);
        slot->numMdl = -1;
    }
    if (slot->mdlId >= 0) {
        Hu3DMotionSet(slot->mdlId, -1);
        if (slot->motJump >= 0 && slot->motJump != slot->motWalk && slot->motJump != slot->motIdle) {
            Hu3DMotionKill(slot->motJump);
        }
        if (slot->motWalk >= 0 && slot->motWalk != slot->motIdle) {
            Hu3DMotionKill(slot->motWalk);
        }
        if (slot->motIdle >= 0) {
            Hu3DMotionKill(slot->motIdle);
        }
        Hu3DModelKill(slot->mdlId);
    }
    memset(slot, 0, sizeof(*slot));
    slot->mdlId = -1;
    slot->motIdle = -1;
    slot->motWalk = -1;
    slot->motJump = -1;
    slot->diceMdl = -1;
    slot->numMdl = -1;
}

static void *AllyArchiveFileRead(const char *arcPath, s16 fileIdx)
{
    s32 savedEntry;
    const char *savedName;
    void *data = NULL;

    if (!arcPath || DVDConvertPathToEntrynum((char *)arcPath) == -1) {
        return NULL;
    }
    (void)savedEntry;
    (void)savedName;
    if (!HuDataDirAliasSet(DATADIR_E3SETUP, (char *)arcPath)) {
        return NULL;
    }
    data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_E3SETUP, fileIdx), HU_MEMNUM_OVL, HEAP_MODEL);
    HuDataDirAliasSet(DATADIR_E3SETUP, NULL);
    return data;
}

static void AllyVisSlotLoad(AllyVisSlot *slot, u8 id, const Vec *initPos, float initRotY)
{
    const AllyDef *def;
    void *mdlData;
    void *motData;

    AllyVisSlotClear(slot);
    if (id == 0 || id > ALLY_DEF_COUNT) {
        return;
    }
    def = &allyDefs[id - 1];
    mdlData = AllyArchiveFileRead(def->mdlArchive, def->mdlFile);
    if (!mdlData) {
        return;
    }
    slot->mdlId = Hu3DModelCreate(mdlData);
    HuMemDirectFree(mdlData);
    if (slot->mdlId < 0) {
        slot->mdlId = -1;
        return;
    }
    slot->allyId = id;
    slot->scale = def->scale;
    slot->yOfs = def->yOfs;
    if (initPos) {
        slot->pos = *initPos;
    }
    slot->rotY = initRotY;

    motData = AllyArchiveFileRead(def->motArchive, def->motIdle);
    if (motData) {
        slot->motIdle = Hu3DJointMotion(slot->mdlId, motData);
        HuMemDirectFree(motData);
    }
    if (def->motWalk == def->motIdle) {
        slot->motWalk = slot->motIdle;
    } else {
        motData = AllyArchiveFileRead(def->motArchive, def->motWalk);
        if (motData) {
            slot->motWalk = Hu3DJointMotion(slot->mdlId, motData);
            HuMemDirectFree(motData);
        }
    }
    if (def->motJump == def->motIdle) {
        slot->motJump = slot->motIdle;
    } else if (def->motJump == def->motWalk) {
        slot->motJump = slot->motWalk;
    } else {
        motData = AllyArchiveFileRead(def->motArchive, def->motJump);
        if (motData) {
            slot->motJump = Hu3DJointMotion(slot->mdlId, motData);
            HuMemDirectFree(motData);
        }
    }

    Hu3DModelScaleSet(slot->mdlId, slot->scale, slot->scale, slot->scale);
    Hu3DModelPosSet(slot->mdlId, slot->pos.x, slot->pos.y + slot->yOfs, slot->pos.z);
    Hu3DModelRotSet(slot->mdlId, 0.0f, slot->rotY, 0.0f);
    Hu3DModelCameraSet(slot->mdlId, 1);
    Hu3DModelLayerSet(slot->mdlId, 1);
    if (slot->motIdle >= 0) {
        Hu3DMotionSet(slot->mdlId, slot->motIdle);
        Hu3DModelAttrSet(slot->mdlId, HU3D_MOTATTR_LOOP);
    }
    slot->motState = 0;
}

static s16 AllyPickBoardSpace(void)
{
    s32 cnt = BoardSpaceCountGet(0);
    s16 cands[256];
    s32 n = 0;
    s32 i, p;

    for (i = 1; i <= cnt && n < 256; i++) {
        BoardSpace *sp = BoardSpaceGet(0, i);
        u16 t;
        BOOL occupied = FALSE;
        if (!sp || sp->link_cnt == 0) {
            continue;
        }
        t = sp->type;
        if (t != 1 && t != 2 && t != 3 && t != 5 && t != 6) {
            continue;
        }
        for (p = 0; p < 4; p++) {
            if (GWPlayer[p].space_curr == i) {
                occupied = TRUE;
                break;
            }
        }
        if (!occupied) {
            cands[n++] = (s16)i;
        }
    }
    if (n <= 0) {
        return 0;
    }
    return cands[BoardRandMod(n)];
}

static u8 AllyPickRandomId(void)
{
    u8 cands[ALLY_DEF_COUNT];
    s32 n = 0;
    s32 id, p, s;

    for (id = 1; id <= ALLY_DEF_COUNT; id++) {
        const AllyDef *def = &allyDefs[id - 1];
        BOOL taken = FALSE;
        if (DVDConvertPathToEntrynum((char *)def->mdlArchive) == -1 ||
            DVDConvertPathToEntrynum((char *)def->motArchive) == -1) {
            continue;
        }
        for (p = 0; p < 4 && !taken; p++) {
            if (def->charId >= 0 && (s32)GWPlayer[p].character == (s32)def->charId) {
                taken = TRUE;
            }
            for (s = 0; s < ALLY_MAX_PER_PLAYER; s++) {
                if (allyList[p][s] == (u8)id) {
                    taken = TRUE;
                }
            }
        }
        if (buddyId == (u8)id || smpAllyBoardId == (u8)id) {
            taken = TRUE;
        }
        if (!taken) {
            cands[n++] = (u8)id;
        }
    }
    if (n > 0) {
        return cands[BoardRandMod(n)];
    }
    return (u8)(BoardRandMod(8) + 1);
}

void BoardAllyReset(void)
{
    memset(allyList, 0, sizeof(allyList));
    smpAllyBoardId = 0;
    smpAllyBoardSpace = 0;
    smpAllyRespawnWait = 0;
    buddyId = 0;
    buddyOwner = -1;
    buddyTurnsLeft = 0;
    buddyBoardSpace = 0;
    buddyBoardTurns = 0;
    buddyRespawnWait = 0;
    allyTurnSeen = 0;
    memset(allyLastSpace, 0, sizeof(allyLastSpace));
    GWSystem.unk_6A[0x68] = 0;
}

s32 BoardJamboreeBuddyHas(s32 player)
{
    if (AllyRulesMode() != 10 || player < 0 || player >= 4) {
        return 0;
    }
    if (buddyOwner != player || buddyTurnsLeft <= 0 || buddyId == 0) {
        return 0;
    }
    return 1;
}

s32 BoardAllyCountGet(s32 player)
{
    s32 i, cnt = 0;
    if (player < 0 || player >= 4) {
        return 0;
    }
    for (i = 0; i < ALLY_MAX_PER_PLAYER; i++) {
        if (allyList[player][i] != 0) {
            cnt++;
        }
    }
    return cnt;
}

static void AllyPreRollTrigger(s32 player)
{
    s32 rules = AllyRulesMode();
    s32 sum = 0;
    s32 s;

    for (s = 0; s < ALLY_MAX_PER_PLAYER; s++) {
        u8 id = 0;
        AllyVisSlot *slot = &allyVis[player][s];
        s32 roll;
        if (rules == 10) {
            if (s == 0 && BoardJamboreeBuddyHas(player)) {
                id = buddyId;
            }
        } else if (rules == 9 && !AllyIsNativeSmpBoard()) {
            id = allyList[player][s];
        }
        if (id == 0) {
            continue;
        }
        roll = BoardRandMod(2) + 1;
        sum += roll;
        slot->rollVal = (s8)roll;
        slot->diceTimer = 26;
        if (slot->diceMdl >= 0) {
            BoardModelKill(slot->diceMdl);
            slot->diceMdl = -1;
        }
        if (slot->numMdl >= 0) {
            BoardModelKill(slot->numMdl);
            slot->numMdl = -1;
        }
        slot->diceMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 24), NULL, 0);
        if (slot->diceMdl >= 0) {
            BoardModelMotionStart(slot->diceMdl, 0, 0);
            BoardModelMotionSpeedSet(slot->diceMdl, 0.0f);
            BoardModelMotionTimeSet(slot->diceMdl, (float)roll - 0.5f);
            BoardModelScaleSet(slot->diceMdl, 0.42f, 0.42f, 0.42f);
            BoardModelPosSet(slot->diceMdl, slot->pos.x, slot->pos.y + 185.0f, slot->pos.z);
        }
        if (slot->mdlId >= 0 && slot->motJump >= 0) {
            Hu3DMotionShiftSet(slot->mdlId, slot->motJump, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            slot->motState = 2;
        }
    }
    allyRollSum[player] = (s8)sum;
    allyRollReady[player] = 1;
}

void BoardAllyRollAdd(s32 player)
{
    s32 rules = AllyRulesMode();
    s32 bonus = 0;
    char msg[128];

    if (player < 0 || player >= 4) {
        return;
    }
    if (rules == 9 && !AllyIsNativeSmpBoard()) {
        s32 cnt = BoardAllyCountGet(player);
        s32 i;
        if (cnt <= 0) {
            return;
        }
        if (allyRollReady[player]) {
            bonus = allyRollSum[player];
            allyRollReady[player] = 0;
        } else {
            for (i = 0; i < cnt; i++) {
                bonus += BoardRandMod(2) + 1;
            }
        }
        if (bonus <= 0) {
            return;
        }
        GWPlayer[player].roll += (s8)bonus;
        BoardRollUpdateSet(player);
        HuAudFXPlay(839);
        snprintf(msg, sizeof(msg), "Ally Dice Bonus! +%d to %s's roll!", bonus, BoardPlayerGetCharName(player));
        AllySayText(msg);
    } else if (rules == 10 && BoardJamboreeBuddyHas(player)) {
        if (allyRollReady[player]) {
            bonus = allyRollSum[player];
            allyRollReady[player] = 0;
        } else {
            bonus = BoardRandMod(2) + 1;
        }
        if (bonus <= 0) {
            return;
        }
        GWPlayer[player].roll += (s8)bonus;
        BoardRollUpdateSet(player);
        HuAudFXPlay(839);
        snprintf(msg, sizeof(msg), "Jamboree Buddy %s adds +%d to your roll!",
                 allyDefs[(buddyId > 0 && buddyId <= ALLY_DEF_COUNT) ? (buddyId - 1) : 0].name, bonus);
        AllySayText(msg);
    }
}

static void AllyCheckStepPickupOrSteal(s32 player, s32 space)
{
    s32 rules = AllyRulesMode();
    char msg[160];

    if (player < 0 || player >= 4 || space <= 0 || !_CheckFlag(FLAG_ID_MAKE(1, 1))) {
        return;
    }
    if (rules == 10) {
        if (buddyOwner < 0 && buddyBoardSpace > 0 && space == buddyBoardSpace && buddyId != 0) {
            buddyOwner = (s8)player;
            buddyTurnsLeft = 3;
            buddyBoardSpace = 0;
            buddyBoardTurns = 0;
            AllyVisSlotClear(&allyBoardStand);
            HuAudFXPlay(839);
            snprintf(msg, sizeof(msg),
                     "Jamboree Buddy! %s teamed up with %s for 3 turns!\n(+1/+2 roll & 2x board/Star power!)",
                     allyDefs[buddyId - 1].name, BoardPlayerGetCharName(player));
            AllySayText(msg);
        } else if (buddyOwner >= 0 && buddyOwner != player && buddyTurnsLeft > 0 &&
                   space == GWPlayer[buddyOwner].space_curr && GWPlayer[player].moving) {
            s32 prevOwner = buddyOwner;
            buddyOwner = (s8)player;
            HuAudFXPlay(839);
            snprintf(msg, sizeof(msg), "Buddy Steal! %s passed %s and won over %s!",
                     BoardPlayerGetCharName(player), BoardPlayerGetCharName(prevOwner), allyDefs[buddyId - 1].name);
            AllySayText(msg);
        }
    } else if (rules == 9 && !AllyIsNativeSmpBoard()) {
        if (smpAllyBoardSpace > 0 && space == smpAllyBoardSpace && smpAllyBoardId != 0) {
            s32 cnt = BoardAllyCountGet(player);
            if (cnt < ALLY_MAX_PER_PLAYER) {
                u8 gained = smpAllyBoardId;
                allyList[player][cnt] = gained;
                smpAllyBoardId = 0;
                smpAllyBoardSpace = 0;
                smpAllyRespawnWait = 1;
                AllyVisSlotClear(&allyBoardStand);
                HuAudFXPlay(839);
                snprintf(msg, sizeof(msg), "%s joined %s as an Ally!",
                         allyDefs[gained - 1].name, BoardPlayerGetCharName(player));
                AllySayText(msg);
            }
        }
    }
}

void BoardJamboreeBuddySecondStar(s32 player, s32 space)
{
    char prompt[192];
    s32 choice;
    s32 i;
    Vec pos;

    (void)space;
    if (!BoardJamboreeBuddyHas(player) || GWBoardCustomIsSMJ()) {
        return;
    }
    if (BoardPlayerCoinsGet(player) < 20) {
        return;
    }
    strcpy(prompt, "\x0B");
    OrbTextCat(prompt, 176, "Your Jamboree Buddy lets you get a 2nd Star!\n\x0FBuy 2nd Star (20 Coins)\n\x0FNo Thanks");
    BoardWinCreateChoice(1, (uintptr_t)prompt, -1, 0);
    if (GWPlayer[player].com) {
        BoardComKeySetUp();
    }
    BoardWinWait();
    choice = GWPlayer[player].com ? 0 : BoardWinChoiceGet();
    BoardWinKill();
    HuPrcVSleep();
    if (choice != 0 || BoardPlayerCoinsGet(player) < 20) {
        return;
    }
    for (i = 0; i < 20; i++) {
        BoardPlayerCoinsAdd(player, -1);
        if ((i & 3) == 0) {
            HuAudFXPlay(14);
        }
        HuPrcVSleep();
    }
    BoardPlayerPosGet(player, &pos);
    pos.y += 200.0f;
    if (AllyIsClassicFlatStarBoard()) {
        HuAudFXPlay(8);
        BoardPlayerStarsAdd(player, 1);
        HuPrcSleep(50);
    } else {
        BoardStarGive(player, &pos);
    }
    AllySayText("Two Stars at once thanks to your Jamboree Buddy!");
}

static void AllyTurnTick(void)
{
    s32 rules = AllyRulesMode();

    if (!_CheckFlag(FLAG_ID_MAKE(1, 1)) || GWSystem.turn == allyTurnSeen) {
        return;
    }
    allyTurnSeen = GWSystem.turn;
    if (rules == 10) {
        if (buddyOwner >= 0) {
            buddyTurnsLeft--;
            if (buddyTurnsLeft <= 0) {
                buddyOwner = -1;
                buddyId = 0;
                buddyRespawnWait = 1;
            }
        } else if (buddyBoardSpace > 0) {
            buddyBoardTurns--;
            if (buddyBoardTurns <= 0) {
                buddyBoardSpace = 0;
                buddyId = 0;
                buddyRespawnWait = 1;
                AllyVisSlotClear(&allyBoardStand);
            }
        } else if (GWSystem.turn >= 2) {
            if (buddyRespawnWait > 0) {
                buddyRespawnWait--;
            }
            if (buddyRespawnWait <= 0) {
                s16 sp = AllyPickBoardSpace();
                if (sp > 0) {
                    buddyId = AllyPickRandomId();
                    buddyBoardSpace = sp;
                    buddyBoardTurns = 3;
                }
            }
        }
    } else if (rules == 9 && !AllyIsNativeSmpBoard()) {
        if (smpAllyBoardSpace == 0) {
            if (smpAllyRespawnWait > 0) {
                smpAllyRespawnWait--;
            }
            if (smpAllyRespawnWait == 0) {
                s16 sp = AllyPickBoardSpace();
                if (sp > 0) {
                    smpAllyBoardId = AllyPickRandomId();
                    smpAllyBoardSpace = sp;
                }
            }
        }
    }
}

static void AllyFollowOffsetCalc(s32 player, s32 slotIdx, Vec *outPos, float *outRotY)
{
    s32 count = allyTrailCount[player];
    s32 stepsBack = (slotIdx + 1) * 10;
    Vec pPos;
    float pRotY;
    float backDist, sideDist, rad, sn, cs;

    if (count > stepsBack) {
        s32 idx = (allyTrailHead[player] - stepsBack + ALLY_TRAIL_LEN) % ALLY_TRAIL_LEN;
        s32 prevIdx = (idx + 1) % ALLY_TRAIL_LEN;
        Vec cur = allyTrailPos[player][idx];
        Vec nxt = allyTrailPos[player][prevIdx];
        float dx = nxt.x - cur.x;
        float dz = nxt.z - cur.z;
        *outPos = cur;
        if (dx * dx + dz * dz > 0.01f) {
            *outRotY = (float)(atan2(dx, dz) * (180.0 / M_PI));
        } else {
            *outRotY = BoardPlayerRotYGet(player);
        }
        return;
    }
    pRotY = BoardPlayerRotYGet(player);
    BoardPlayerPosGet(player, &pPos);
    backDist = 78.0f + 44.0f * (float)(slotIdx / 2);
    sideDist = (52.0f + 18.0f * (float)(slotIdx / 2)) * ((slotIdx & 1) ? 1.0f : -1.0f);
    rad = (float)(pRotY * (M_PI / 180.0));
    sn = (float)sin(rad);
    cs = (float)cos(rad);
    outPos->x = pPos.x - sn * backDist + cs * sideDist;
    outPos->y = pPos.y;
    outPos->z = pPos.z - cs * backDist - sn * sideDist;
    *outRotY = pRotY;
}

static void AllyObjExec(OMOBJ *obj)
{
    s32 rules = AllyRulesMode();
    BOOL visible;
    u8 standId = 0;
    s16 standSpace = 0;
    s32 p, s;

    if (BoardIsKill()) {
        for (p = 0; p < 4; p++) {
            for (s = 0; s < ALLY_MAX_PER_PLAYER; s++) {
                AllyVisSlotClear(&allyVis[p][s]);
            }
        }
        AllyVisSlotClear(&allyBoardStand);
        allyObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }

    allyTick++;
    visible = (!BoardIsKill() && WipeStatGet() == 0 && !_CheckFlag(FLAG_ID_MAKE(1, 11)) && _CheckFlag(FLAG_ID_MAKE(1, 1)));
    AllyTurnTick();

    if (rules == 10 && buddyOwner < 0 && buddyBoardSpace > 0) {
        standId = buddyId;
        standSpace = buddyBoardSpace;
    } else if (rules == 9 && !AllyIsNativeSmpBoard() && smpAllyBoardSpace > 0) {
        standId = smpAllyBoardId;
        standSpace = smpAllyBoardSpace;
    }

    if (standId != allyBoardStand.allyId || (standId != 0 && allyBoardStand.mdlId < 0 && (allyTick & 31) == 0)) {
        if (standId != 0 && standSpace > 0) {
            Vec spPos;
            BoardSpacePosGet(0, standSpace, &spPos);
            AllyVisSlotLoad(&allyBoardStand, standId, &spPos, 0.0f);
        } else {
            AllyVisSlotClear(&allyBoardStand);
        }
    }
    if (allyBoardStand.mdlId >= 0 && standSpace > 0) {
        if (!visible || AllyIsClassicFlatStarBoard()) {
            Hu3DModelAttrSet(allyBoardStand.mdlId, HU3D_ATTR_DISPOFF);
        } else {
            Vec spPos;
            float hop = (float)fabs(sin(((allyTick * 5) % 180) * (M_PI / 180.0))) * 14.0f;
            float sway = (float)sin((allyTick * 3) * (M_PI / 180.0)) * 20.0f;
            BoardSpacePosGet(0, standSpace, &spPos);
            Hu3DModelAttrReset(allyBoardStand.mdlId, HU3D_ATTR_DISPOFF);
            Hu3DModelPosSet(allyBoardStand.mdlId, spPos.x + 52.0f, spPos.y + allyBoardStand.yOfs + hop, spPos.z - 28.0f);
            Hu3DModelRotSet(allyBoardStand.mdlId, 0.0f, sway, 0.0f);
        }
    }

    for (p = 0; p < 4; p++) {
        BOOL isRolling = ((GWPlayer[p].show_next & 1) != 0);
        Vec pPos, headPos;
        float dx, dy, dz, distSq;

        if (GWPlayer[p].space_curr != allyLastSpace[p]) {
            allyLastSpace[p] = GWPlayer[p].space_curr;
            if (GWPlayer[p].moving && visible) {
                AllyCheckStepPickupOrSteal(p, GWPlayer[p].space_curr);
            }
        }

        BoardPlayerPosGet(p, &pPos);
        headPos = allyTrailPos[p][allyTrailHead[p]];
        dx = pPos.x - headPos.x;
        dy = pPos.y - headPos.y;
        dz = pPos.z - headPos.z;
        distSq = dx * dx + dy * dy + dz * dz;

        if (distSq > 90000.0f) {
            allyTrailHead[p] = 0;
            allyTrailCount[p] = 1;
            allyTrailPos[p][0] = pPos;
            for (s = 0; s < ALLY_MAX_PER_PLAYER; s++) {
                if (allyVis[p][s].mdlId >= 0) {
                    AllyFollowOffsetCalc(p, s, &allyVis[p][s].pos, &allyVis[p][s].rotY);
                }
            }
        } else if (distSq >= 64.0f) {
            allyTrailHead[p] = (allyTrailHead[p] + 1) % ALLY_TRAIL_LEN;
            allyTrailPos[p][allyTrailHead[p]] = pPos;
            if (allyTrailCount[p] < ALLY_TRAIL_LEN) {
                allyTrailCount[p]++;
            }
        }

        if (visible && GWSystem.player_curr == p && isRolling && !allyWasRolling[p] &&
            !GWPlayer[p].moving && !allyRollReady[p]) {
            u8 hasAny = 0;
            if (rules == 10 && BoardJamboreeBuddyHas(p)) {
                hasAny = buddyId;
            } else if (rules == 9 && !AllyIsNativeSmpBoard()) {
                hasAny = allyList[p][0];
            }
            if (hasAny != 0) {
                AllyPreRollTrigger(p);
            }
        }
        allyWasRolling[p] = (u8)isRolling;

        for (s = 0; s < ALLY_MAX_PER_PLAYER; s++) {
            AllyVisSlot *slot = &allyVis[p][s];
            u8 wantId = 0;
            Vec targetPos;
            float targetRotY, dRot, hopY = 0.0f, horizDist;

            if (rules == 10) {
                if (s == 0 && BoardJamboreeBuddyHas(p)) {
                    wantId = buddyId;
                }
            } else if (rules == 9 && !AllyIsNativeSmpBoard()) {
                wantId = allyList[p][s];
            }

            if (wantId != slot->allyId || (wantId != 0 && slot->mdlId < 0 && (allyTick & 31) == 0)) {
                if (wantId != 0) {
                    AllyFollowOffsetCalc(p, s, &targetPos, &targetRotY);
                    AllyVisSlotLoad(slot, wantId, &targetPos, targetRotY);
                } else {
                    AllyVisSlotClear(slot);
                }
            }
            if (slot->mdlId < 0) {
                continue;
            }
            if (!visible) {
                Hu3DModelAttrSet(slot->mdlId, HU3D_ATTR_DISPOFF);
                if (slot->diceMdl >= 0) {
                    BoardModelVisibilitySet(slot->diceMdl, 0);
                }
                if (slot->numMdl >= 0) {
                    BoardModelVisibilitySet(slot->numMdl, 0);
                }
                continue;
            }
            Hu3DModelAttrReset(slot->mdlId, HU3D_ATTR_DISPOFF);
            AllyFollowOffsetCalc(p, s, &targetPos, &targetRotY);

            dx = targetPos.x - slot->pos.x;
            dy = targetPos.y - slot->pos.y;
            dz = targetPos.z - slot->pos.z;
            horizDist = (float)sqrt(dx * dx + dz * dz);
            if (horizDist > 2.5f && GWPlayer[p].moving) {
                targetRotY = (float)(atan2(dx, dz) * (180.0 / M_PI));
            }
            slot->pos.x += dx * 0.22f;
            slot->pos.y += dy * 0.28f;
            slot->pos.z += dz * 0.22f;
            dRot = targetRotY - slot->rotY;
            while (dRot > 180.0f) dRot -= 360.0f;
            while (dRot < -180.0f) dRot += 360.0f;
            slot->rotY += dRot * 0.25f;

            if (slot->diceTimer > 0) {
                float t = 1.0f - (float)slot->diceTimer / 26.0f;
                hopY = (float)sin(t * M_PI) * 54.0f;
                if (slot->diceMdl >= 0) {
                    float popY = (slot->diceTimer < 14) ? ((float)(14 - slot->diceTimer) * 2.5f) : 0.0f;
                    BoardModelVisibilitySet(slot->diceMdl, 1);
                    BoardModelPosSet(slot->diceMdl, slot->pos.x, slot->pos.y + 182.0f + popY, slot->pos.z);
                    BoardModelRotYSet(slot->diceMdl, (float)(slot->diceTimer * 22));
                }
                if (slot->diceTimer == 14) {
                    s32 dVal = slot->rollVal;
                    if (dVal < 1) dVal = 1;
                    if (dVal > 9) dVal = 9;
                    if (slot->diceMdl >= 0) {
                        BoardModelKill(slot->diceMdl);
                        slot->diceMdl = -1;
                    }
                    slot->numMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 12 + dVal), NULL, 0);
                    if (slot->numMdl >= 0) {
                        BoardModelMotionStart(slot->numMdl, 0, 0);
                        BoardModelMotionSpeedSet(slot->numMdl, 0.0f);
                        BoardModelScaleSet(slot->numMdl, 0.65f, 0.65f, 0.65f);
                        BoardModelPosSet(slot->numMdl, slot->pos.x, slot->pos.y + 185.0f, slot->pos.z);
                        slot->numTimer = 46;
                    }
                }
                slot->diceTimer--;
                if (slot->diceTimer == 0 && slot->diceMdl >= 0) {
                    BoardModelKill(slot->diceMdl);
                    slot->diceMdl = -1;
                }
            } else {
                u8 wantMot = (GWPlayer[p].moving || horizDist > 8.0f) ? 1 : 0;
                if (wantMot != slot->motState) {
                    s16 mot = (wantMot == 1) ? slot->motWalk : slot->motIdle;
                    slot->motState = wantMot;
                    if (mot >= 0) {
                        Hu3DMotionShiftSet(slot->mdlId, mot, 0.0f, 6.0f, HU3D_MOTATTR_LOOP);
                    }
                }
            }

            if (slot->numTimer > 0) {
                slot->numTimer--;
                if (slot->numMdl >= 0) {
                    if (slot->numTimer == 0) {
                        BoardModelKill(slot->numMdl);
                        slot->numMdl = -1;
                    } else {
                        float rise = (float)(46 - slot->numTimer) * 0.8f;
                        BoardModelVisibilitySet(slot->numMdl, 1);
                        BoardModelPosSet(slot->numMdl, slot->pos.x, slot->pos.y + 185.0f + rise, slot->pos.z);
                    }
                }
            }

            Hu3DModelPosSet(slot->mdlId, slot->pos.x, slot->pos.y + slot->yOfs + hopY, slot->pos.z);
            Hu3DModelRotSet(slot->mdlId, 0.0f, slot->rotY, 0.0f);
        }
    }
}

void BoardAllyInit(void)
{
    s32 rules = AllyRulesMode();
    s32 p, s;

    if (GWSystem.unk_6A[0x68] == 0 || (GWSystem.turn <= 1 && !_CheckFlag(FLAG_ID_MAKE(1, 1)))) {
        BoardAllyReset();
        GWSystem.unk_6A[0x68] = 1;
    }
    for (p = 0; p < 4; p++) {
        memset(&allyTrailPos[p][0], 0, sizeof(Vec));
        allyTrailHead[p] = 0;
        allyTrailCount[p] = 1;
        allyWasRolling[p] = 0;
        allyRollSum[p] = 0;
        allyRollReady[p] = 0;
        allyLastSpace[p] = GWPlayer[p].space_curr;
        for (s = 0; s < ALLY_MAX_PER_PLAYER; s++) {
            memset(&allyVis[p][s], 0, sizeof(AllyVisSlot));
            allyVis[p][s].mdlId = -1;
            allyVis[p][s].motIdle = -1;
            allyVis[p][s].motWalk = -1;
            allyVis[p][s].motJump = -1;
            allyVis[p][s].diceMdl = -1;
            allyVis[p][s].numMdl = -1;
        }
    }
    memset(&allyBoardStand, 0, sizeof(AllyVisSlot));
    allyBoardStand.mdlId = -1;
    allyBoardStand.motIdle = -1;
    allyBoardStand.motWalk = -1;
    allyBoardStand.motJump = -1;
    allyBoardStand.diceMdl = -1;
    allyBoardStand.numMdl = -1;
    allyTick = 0;
    allyObj = NULL;

    if (rules == 10 || (rules == 9 && !AllyIsNativeSmpBoard())) {
        if (boardObjMan != NULL) {
            allyObj = omAddObjEx(boardObjMan, 260, 0, 0, -1, AllyObjExec);
        }
    }
}
