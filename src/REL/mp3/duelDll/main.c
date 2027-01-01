/* Mario Party 3's Duel Mode, on its own ticket in Mario Party 4's mode select (Kyle 12-20). Two players (or one
 * and the computer) on one of MP3's six Duel Maps, with partners, heart pieces and coins, Tumble's rules and
 * text. Flow (MP3 duelcall / opduel / ovl 0x81 func_800FD6F4 / duelresult):
 *   setup (24xx) -> opening (27xx: who goes first, partners, 10 coins) -> turns -> results (2000-2006, 28xx).
 * Mini-Game Spaces and the Belltop's bonus game leave for a duel minigame through instdll and come back here
 * (resultdll returns at once for duel types); Mp3DuelWork (main.dol) remembers everything. */
#include "duel.h"
#include "game/gamework.h"

#define DUEL_BGM_MENU 44 /* MP4 Mini-Game Mode music, while MP3's songs are not on the disc */
#define DUEL_BGM_BOARD 0x0D

#define DUEL_RESUME_NONE 0
#define DUEL_RESUME_LAND 1  /* after a Mini-Game Space: the turn's last part */
#define DUEL_RESUME_WALK 2  /* after the Belltop's bonus game: walk on */

static HUPROCESS *duelObjManProc;
HUPROCESS *duelObjMan;
static s16 duelLight = -1;

static const DBOARD *const duelBoards[MP3DUEL_BOARDS] = { &duelBoardGateGuy, &duelBoardArrowhead, &duelBoardPipesqueak, &duelBoardBlowhard, &duelBoardMrMover, &duelBoardBacktrack };
static const char *const duelBoardName[MP3DUEL_BOARDS] = { "Gate Guy", "Arrowhead", "Pipesqueak", "Blowhard", "Mr. Mover",
    "Backtrack" };

/* MP4 character -> MP3 character order (MP3 enums.h: Waluigi 6, Daisy 7) and the MP3 default partner (2407-240E) */
static const s8 duelMp3Chr[8] = { 0, 1, 2, 3, 4, 5, 7, 6 };
static const s8 duelDefaultPartner[8] = { 0, 1, 2, 4, 3, 5, 6, 7 }; /* Koopa Goomba Toad Boo Bob-omb Whomp Snifit Piranha */

BOOL DuelIsCom(s32 player)
{
    return DP(player)->com != 0;
}

/* ---- minigames ------------------------------------------------------------------------------------------ */

static void CfgApply(void)
{
    s32 i, k, other = 0;

    for (i = 0; i < 2; i++) {
        GWPlayerCfg[i].character = DP(i)->character;
        GWPlayerCfg[i].pad_idx = DP(i)->pad;
        GWPlayerCfg[i].diff = DP(i)->diff;
        GWPlayerCfg[i].group = i;
        GWPlayerCfg[i].iscom = DP(i)->com;
    }
    for (i = 2; i < 4; i++) {
        for (k = other; k < 8; k++) {
            if (k != DP(0)->character && k != DP(1)->character) {
                break;
            }
        }
        other = k + 1;
        GWPlayerCfg[i].character = k & 7;
        GWPlayerCfg[i].pad_idx = (DP(0)->pad != i && DP(1)->pad != i) ? i : (i ^ 1);
        GWPlayerCfg[i].diff = 0;
        GWPlayerCfg[i].group = i;
        GWPlayerCfg[i].iscom = 1;
    }
    for (i = 0; i < 4; i++) {
        GWPlayer[i].coin_win = 0;
    }
}

/* leave for a duel minigame; ObjectSetup comes back with phase MG */
void DuelMgStart(s32 kind, s32 coins)
{
    s32 idx = Mp3DuelMgPick(DW->easy);

    if (idx < 0) {
        OSReport("mp3duel: no duel minigame installed\n");
        DW->mgWinner = -1;
        return;
    }
    DW->mgKind = kind;
    DW->mgIdx = idx;
    DW->mgCoins = coins;
    DW->mgWinner = -1;
    DW->walkLeft = duelWalkNum;
    DW->phase = MP3DUEL_PHASE_MG;
    CfgApply();
    Mp7DuelResultSet(-1);
    GWMGAvailSet(idx + 401);
    GWSystem.mg_next = idx;
    _ClearFlag(FLAG_ID_MAKE(1, 0)); /* resultdll: straight back here */
    DuelSeqStop();
    WipeColorSet(0xFF, 0xFF, 0xFF);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    HuAudFXAllStop();
    omOvlCallEx(DLL_instdll, 1, 0, 0);
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* back from the minigame: who won, the coins (MP3 mgresultduel) */
static void DuelMgResult(void)
{
    s32 w = Mp3DuelMgWinnerGet(DW->mgIdx);
    s32 coins = (DW->mgKind == MP3DUEL_MG_BONUS) ? DW->mgCoins : 10;
    static char buf[128];

    DW->mgWinner = w;
    if (DW->mgKind == MP3DUEL_MG_BONUS) {
        DuelBellReset();
    }
    DuelViewFocusPlayer(DCUR());
    if (w < 0) {
        DuelSay(-1, "It's a draw!");
        return;
    }
    buf[0] = 0x0B;
    buf[1] = 0;
    DuelCatRaw(buf, DuelCharName(w));
    DuelCat(buf, " wins!\n");
    DuelCatNum(buf, coins);
    DuelCat(buf, " coins!\xFF");
    DuelMesText(-1, buf, NULL, NULL);
    DuelPlayerWin(w);
    DuelCoinAdd(w, coins);
    DP(w)->mgCoin += coins;
}

/* ---- the turn (ovl 0x81 func_800FD6F4) -------------------------------------------------------------------- */

static BOOL DuelOver(void)
{
    return DP(0)->star <= 0 || DP(1)->star <= 0;
}

static BOOL StepCounts(s32 type)
{
    switch (type) {
        case DT_HAPPEN:
        case DT_GAMEGUY:
        case DT_BACK:
        case DT_BASIC:
        case DT_MG:
        case DT_POWER:
            return TRUE;
    }
    return type >= DT_OWNED && type < DT_OWNED + 8;
}

/* the walk: returns FALSE when the duel ended on the way (a battle took the last heart) */
static BOOL DuelWalk(void)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s32 space, flags;

    space = DuelPlayerSpace(cur);
    while (duelWalkNum > 0) {
        DuelEventRun(space, EV_STEP);
        if (duelBoard->battle != NULL) {
            s32 kind = duelBoard->battle();

            if (kind != -1) {
                DuelStepCountShow(cur, -1);
                DuelBattle(kind);
                if (DuelOver()) {
                    return FALSE;
                }
                DuelViewZoomMot(1.7f);
            }
        }
        DuelStep(cur, 5.0f);
        p->blink = p->clink;
        p->bidx = p->cidx;
        p->clink = p->nlink;
        p->cidx = p->nidx;
        p->nidx += (p->rev & 1) ? -1 : 1;
        if (p->nnlink >= 0) {
            /* the way after was decided before (a junction event): now it is next */
            p->nlink = p->nnlink;
            p->nidx = p->nnidx;
            p->nnlink = -1;
        }
        space = DuelPlayerSpace(cur);
        if (StepCounts(duelSpace[space].type)) {
            duelWalkNum--;
            HuAudFXPlay(1);
        }
        DuelStepCountShow(cur, duelWalkNum);
        flags = DuelEventRun(space, EV_PASS);
        if (flags & DEV_MORE) {
            flags = DuelEventRun(duelEventSpace, 2);
        }
        if (flags & DEV_STOP) {
            duelWalkNum = 0;
        }
        space = DuelPlayerSpace(cur);
    }
    DuelStepCountShow(cur, -1);
    DuelPlayerPlace(cur);
    DuelPlayerPlace(cur ^ 1);
    return TRUE;
}

static void LandCount(s32 player, s32 type)
{
    MP3DUELPLAYER *p = DP(player);

    switch (type) {
        case DT_HAPPEN:
            DW->halfWord[2 + player]++;
            p->land[MP3DUEL_LAND_HAPPEN]++;
            break;
        case DT_GAMEGUY:
            DW->halfWord[4 + player]++;
            p->land[MP3DUEL_LAND_GAMEGUY]++;
            break;
        case DT_BACK:
            DW->halfWord[6 + player]++;
            p->land[MP3DUEL_LAND_BACK]++;
            break;
        case DT_MG:
            DW->halfWord[8 + player]++;
            p->land[MP3DUEL_LAND_MG]++;
            break;
        case DT_POWER:
            p->land[MP3DUEL_LAND_POWER]++;
            break;
        default:
            if (type == DT_BASIC || (type >= DT_OWNED && type < DT_OWNED + 8)) {
                p->land[MP3DUEL_LAND_BASIC]++;
            }
            break;
    }
}

/* the space's effect (switch 4). Returns FALSE when the player rolls again (Back Space) */
static BOOL DuelLand(s32 space)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s32 type = duelSpace[space].type;
    s32 coins, owner;

    if (type >= DT_OWNED && type < DT_OWNED + 8) {
        coins = DuelBasicCoins();
        owner = DuelOwnerGet(space);
        if (owner == cur || owner < 0) {
            DuelPlayerWin(cur);
            DuelCoinAdd(cur, coins);
            return TRUE;
        }
        if (DuelHasPartner(cur, 2)) {
            s32 slot = (p->p.id[0] == 2) ? 0 : 1;

            DuelViewZoomMot(2.0f);
            DuelPartnerMot(cur, slot, 4, FALSE);
            DuelFX(0x298, 0x360);
            HuPrcSleep(30);
            DuelPartnerMot(cur, slot, 0, TRUE);
            DuelMesId(cur, 0x1F1C, NULL, NULL);
            DuelViewZoomMot(1.7f);
            return TRUE;
        }
        if (p->coin == 0) {
            DuelMesId(cur, 0x1F1B, NULL, NULL);
            return TRUE;
        }
        if (p->coin < coins) {
            coins = p->coin;
        }
        DuelPlayerLose(cur);
        DuelCoinAdd(cur, -coins);
        HuPrcSleep(30);
        DuelCoinAdd(owner, coins);
        return TRUE;
    }
    switch (type) {
        case DT_BASIC:
            HuPrcSleep(8);
            DuelOwnSet(space, cur);
            DuelOwnApply();
            DuelFX(0x201, 0x30D);
            break;
        case DT_HAPPEN:
            if (duelBoard->happen != NULL) {
                DuelHappenRoulette();
            }
            break;
        case DT_GAMEGUY:
            DuelGameGuySpace(cur);
            break;
        case DT_MG:
            HuPrcSleep(8);
            DuelFX(0x2A7, 0x34A);
            DuelMesId(-1, 0x1F2F, NULL, NULL);
            DW->resume = DUEL_RESUME_LAND;
            DuelMgStart(MP3DUEL_MG_SPACE, 10);
            break;
        case DT_POWER:
            DuelPowerUpSpace(cur);
            break;
        case DT_BACK:
            if (DW->board == 5) {
                break;
            }
            DuelMesId(cur, 0x2300, NULL, NULL);
            if (!duelRevTurn) {
                s8 l = p->nlink, i = p->nidx;

                p->nlink = p->blink;
                p->nidx = p->bidx;
                p->blink = l;
                p->bidx = i;
            }
            p->rev = 7;
            duelRevTurn = 1;
            return FALSE;
    }
    return TRUE;
}

/* the end of the turn (events act 5) */
static void DuelTurnEnd(void)
{
    s32 space = DuelPlayerSpace(DCUR());

    DuelEventRun(space, EV_AFTER);
    HuPrcSleep(30);
}

static void DuelResults(void);

static void DuelGameOver(void)
{
    DuelFX(0x20C, 0x34A);
    DuelFX(0x2A6, -1);
    DuelMesId(-1, 0x2000, NULL, NULL);
    DW->halfWord[0] = DuelOwnCount(0);
    DW->halfWord[1] = DuelOwnCount(1);
    DW->phase = MP3DUEL_PHASE_END;
    DuelResults();
}

/* returns when the duel is over */
static void DuelTurnLoop(s32 resume)
{
    s32 cur, space;
    BOOL piranha;

    while (TRUE) {
        cur = DCUR();
        if (resume == DUEL_RESUME_NONE) {
            static char buf[64];

            DuelPlayerPlace(0);
            DuelPlayerPlace(1);
            DuelViewFocusPlayer(cur);
            DuelViewZoomMot(1.4f);
            buf[0] = 0x0B;
            buf[1] = 0;
            DuelCat(buf, "Turn ");
            DuelCatNum(buf, DW->turn);
            DuelCat(buf, "\n");
            DuelCatRaw(buf, DuelCharName(cur));
            DuelCat(buf, "'s turn");
            DuelBanner(buf, 60);
            DuelEventRun(EV_SPACE_TURN0, EV_TURN);
            DuelEventRun(EV_SPACE_TURN, EV_TURN);
            DuelTurnStart();
            duelRevTurn = 0;
            piranha = FALSE;
        roll:
            DuelViewZoomMot(1.7f);
            duelWalkNum = DuelDiceRoll(cur, piranha ? 3 : 10);
            if (DP(cur)->rev & 2) {
                DuelMesId(cur, 0x2300, NULL, NULL);
            }
        walk:
            DuelStepCountShow(cur, duelWalkNum);
            if (!DuelWalk()) {
                DuelGameOver();
                return;
            }
            /* the Piranha Plant's extra Dice Block (flag 0x11), not after a Back Space */
            /* D_80101A50: a board may have rolled it already (Mr. Mover's space 8 sets the way first) */
            if (!piranha && !duelRevTurn && DuelHasPartner(cur, 7)
                && (duelPiranhaForce == 1 || (duelPiranhaForce == 0 && DuelChance(50)))) {
                duelPiranhaForce = 0;
                piranha = TRUE;
                DuelFlagSet(0x11, TRUE);
                DuelMesId(cur, 0x4F0D, NULL, NULL);
                goto roll;
            }
            duelPiranhaForce = 0;
            DuelFlagSet(0x11, FALSE);
            if (duelRevTurn) {
                MP3DUELPLAYER *p = DP(cur);
                s8 l = p->nlink, i = p->nidx;

                p->nlink = p->blink;
                p->nidx = p->bidx;
                p->blink = l;
                p->bidx = i;
                p->rev = 0;
                duelRevTurn = 0;
            }
            space = DuelPlayerSpace(cur);
            LandCount(cur, duelSpace[space].type);
            if (DuelEventRun(space, EV_LAND) & DEV_MORE) {
                DuelEventRun(duelEventSpace, 4);
            }
            if (!DuelLand(space)) {
                piranha = TRUE; /* no Piranha die after the Back Space's roll */
                goto roll;
            }
            DuelTurnEnd();
        } else if (resume == DUEL_RESUME_LAND) {
            resume = DUEL_RESUME_NONE;
            DuelMgResult();
            DuelTurnEnd();
        } else {
            resume = DUEL_RESUME_NONE;
            DuelMgResult();
            if (duelBoard->bonusEnd != NULL) {
                duelBoard->bonusEnd();
            }
            duelWalkNum = DW->walkLeft;
            piranha = TRUE;
            if (duelBoard->resumeWalk != NULL) {
                DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
                HuPrcSleep(60);
                duelBoard->resumeWalk();
            }
            goto walk;
        }
        if (DuelOver()) {
            DuelGameOver();
            return;
        }
        if (cur == 1) {
            if (DW->maxTurn >= 0 && DW->turn >= DW->maxTurn) {
                DuelGameOver();
                return;
            }
            DW->turn++;
        }
        DW->cur ^= 1;
    }
}

/* ---- the Happening Space (func_8011390C): banner + the board's roulette (1F20-1F2A) ---------------------- */

void DuelHappenRoulette(void)
{
    const char *items[11];
    const s8 *list = duelBoard->happenList;
    s32 n = 0, pick;

    DuelFX(0x159, 0x307);
    while (list != NULL && list[n] >= 0 && n < 11) {
        const char *t = DuelMesGet(0x1F20 + list[n]);

        items[n] = (t[0] == 0x0B) ? t + 1 : t;
        n++;
    }
    if (n == 0) {
        return;
    }
    pick = DuelRoulette(DCUR(), items, n, 4, -1);
    duelBoard->happen(list[pick]);
    DuelStatusUpdate();
}

/* the common happenings (1F20-1F2A), for the boards' happen() */
void DuelHappenCommon(s32 kind)
{
    s32 cur = DCUR(), opp = DOPP();

    switch (kind) {
        case 0: /* Restore Heart Pieces: back to 5 (MP3: at least) */
            if (DP(cur)->star < MP3DUEL_HEARTS) {
                DuelHeartAdd(cur, MP3DUEL_HEARTS - DP(cur)->star);
            }
            DuelPlayerWin(cur);
            break;
        case 1: { /* Switch Places */
            MP3DUELPLAYER t = *DP(cur);
            MP3DUELPLAYER *a = DP(cur), *b = DP(opp);

            a->clink = b->clink;
            a->cidx = b->cidx;
            a->nlink = b->nlink;
            a->nidx = b->nidx;
            a->blink = b->blink;
            a->bidx = b->bidx;
            a->rev = b->rev;
            b->clink = t.clink;
            b->cidx = t.cidx;
            b->nlink = t.nlink;
            b->nidx = t.nidx;
            b->blink = t.blink;
            b->bidx = t.bidx;
            b->rev = t.rev;
            DuelPlayerPlace(cur);
            DuelPlayerPlace(opp);
            DuelMesId(cur, 0x1F2E, NULL, NULL);
            break;
        }
        case 2:
            DuelPlayerLose(cur);
            DuelCoinAdd(cur, -10);
            break;
        case 3:
            DuelPlayerWin(cur);
            DuelCoinAdd(cur, 10);
            break;
        case 4: /* Return to Start: your own start space */
            DuelWarp(cur, (cur == 0) ? duelBoard->startBlue : duelBoard->startRed);
            DuelViewFocusPlayer(cur);
            break;
        case 5:
            DuelOwnSwap(opp, cur);
            DuelMesId(cur, 0x1F2B, DuelCharName(opp), NULL);
            break;
        case 6:
            DuelPowerUpSpace(cur);
            break;
        case 7:
            DuelPartnersPowerDown(cur);
            DuelPartnersRefresh(cur);
            break;
        case 8:
            DuelPartnersSwap(cur);
            DuelMesId(cur, 0x1F2C, NULL, NULL);
            break;
        case 9:
            DuelOwnClear();
            DuelOwnApply();
            DuelMesId(cur, 0x1F2D, NULL, NULL);
            break;
        case 10:
            DuelPlayerWin(cur);
            DuelCoinAdd(cur, 20);
            break;
    }
}

/* ---- setup (MP3 duelcall 2402-241D) ---------------------------------------------------------------------- */

#define DUEL_PAGE_HEROES 0
#define DUEL_PAGE_GUESTS 1
#define DUEL_PAGE_BONUS 2

#define DUEL_ACT_CHAR 0
#define DUEL_ACT_KOOPA 1
#define DUEL_ACT_PAGE 2
#define DUEL_ACT_RANDOM 3

static const char *const duelRawCharName[CHARNO_MAX + CHAR_GUEST_PANGORO + 1] = {
    "Mario", "Luigi", "Peach", "Yoshi", "Wario", "DK", "Daisy", "Waluigi",
    "Toad", "Toadette", "Boo", "Birdo", "Dry Bones", "Koopa Kid", "Bowser",
    "Lancelot", "Shadow", "Pangoro"
};

/* Characters sharing one guest art/skin slot cannot both be in the same duel. */
static s32 DuelCharBaseSlot(s32 rawPick)
{
    if (rawPick == CHARNO_MAX + CHAR_GUEST_LANCELOT || rawPick == CHARNO_MAX + CHAR_GUEST_SHADOW) {
        return CHARNO_MAX + CHAR_GUEST_BOWSER;
    }
    if (rawPick == CHARNO_MAX + CHAR_GUEST_PANGORO) {
        return CHARNO_MAX + CHAR_GUEST_DRYBONES;
    }
    return rawPick;
}

static BOOL PickCharSkin(s32 ctl, s32 rawPick, BOOL koopaShortcut, s32 *outSkin, s32 *outKKColor)
{
    static char buf[320];
    s32 c;

    *outSkin = 0;
    *outKKColor = KOOPA_KID_COLOR_NORMAL;
    if (rawPick == CHARNO_MAX + CHAR_GUEST_KOOPAKID) {
        s32 optSkin[6];
        s32 optColor[6];
        s32 optNum = 0;
        BOOL hasColors = KoopaKidColorAvailable();
        BOOL hasN64 = (CharSkinN64Available((s16)rawPick) & 1) != 0;

        optSkin[optNum] = 0;
        optColor[optNum++] = KOOPA_KID_COLOR_NORMAL;
        if (hasColors) {
            optSkin[optNum] = 0;
            optColor[optNum++] = KOOPA_KID_COLOR_RED;
            optSkin[optNum] = 0;
            optColor[optNum++] = KOOPA_KID_COLOR_GREEN;
            optSkin[optNum] = 0;
            optColor[optNum++] = KOOPA_KID_COLOR_BLUE;
        }
        if (hasN64) {
            optSkin[optNum] = 1;
            optColor[optNum++] = KOOPA_KID_COLOR_NORMAL;
        }
        if (optNum <= 1) {
            return TRUE;
        }
        buf[0] = 0x0B;
        buf[1] = 0;
        DuelCat(buf, "Koopa Kid: Choose style\n\x0FNormal");
        if (hasColors) {
            DuelCat(buf, "  \x0FRed  \x0FGreen  \x0F""Blue");
        }
        if (hasN64) {
            DuelCat(buf, "\n\x0FN64 Baby Bowser");
        }
        c = DuelChoiceText(ctl, buf, 0, NULL, NULL);
        if (c < 0 || c >= optNum) {
            return FALSE;
        }
        *outSkin = optSkin[c];
        *outKKColor = optColor[c];
        return TRUE;
    }
    if (rawPick == CHARNO_MAX + CHAR_GUEST_DRYBONES) {
        s32 mask = CharSkinN64Available((s16)rawPick);
        s32 optSkin[3];
        s32 optNum = 0;

        if (koopaShortcut) {
            if (mask & 1) {
                optSkin[optNum++] = 1;
            }
            if (mask & 2) {
                optSkin[optNum++] = 2;
            }
            if (optNum == 0) {
                return FALSE;
            }
            if (optNum == 1) {
                *outSkin = optSkin[0];
                return TRUE;
            }
            buf[0] = 0x0B;
            buf[1] = 0;
            DuelCat(buf, "Koopa Troopa: Choose style\n\x0FMP4  \x0FN64");
            c = DuelChoiceText(ctl, buf, 0, NULL, NULL);
            if (c < 0 || c >= optNum) {
                return FALSE;
            }
            *outSkin = optSkin[c];
            return TRUE;
        }
        if (mask == 0) {
            return TRUE;
        }
        optSkin[optNum++] = 0;
        buf[0] = 0x0B;
        buf[1] = 0;
        DuelCat(buf, "Dry Bones: Choose style\n\x0F""Dry Bones");
        if (mask & 1) {
            optSkin[optNum++] = 1;
            DuelCat(buf, "  \x0FKoopa Troopa (MP4)");
        }
        if (mask & 2) {
            optSkin[optNum++] = 2;
            DuelCat(buf, "\n\x0FKoopa Troopa (N64)");
        }
        c = DuelChoiceText(ctl, buf, 0, NULL, NULL);
        if (c < 0 || c >= optNum) {
            return FALSE;
        }
        *outSkin = optSkin[c];
        return TRUE;
    }
    if (rawPick >= 0 && rawPick < CHARNO_MAX + CHAR_GUEST_MAX) {
        if (!(CharSkinN64Available((s16)rawPick) & 1)) {
            return TRUE;
        }
        buf[0] = 0x0B;
        buf[1] = 0;
        DuelCat(buf, duelRawCharName[rawPick]);
        DuelCat(buf, ": Choose style\n\x0FMP4  \x0FN64");
        c = DuelChoiceText(ctl, buf, 0, NULL, NULL);
        if (c < 0 || c > 1) {
            return FALSE;
        }
        *outSkin = c;
        return TRUE;
    }
    return TRUE;
}

static void PickRandomChar(s32 takenBase, s32 *outRaw, s32 *outSkin, s32 *outKKColor)
{
    static const s16 bonusGuest[3] = { CHAR_GUEST_LANCELOT, CHAR_GUEST_SHADOW, CHAR_GUEST_PANGORO };
    s32 cand[20];
    s32 candNum = 0;
    s32 i, raw;
    s32 skin = 0;
    s32 kkColor = KOOPA_KID_COLOR_NORMAL;

    for (i = 0; i < CHARNO_MAX; i++) {
        if (DuelCharBaseSlot(i) != takenBase) {
            cand[candNum++] = i;
        }
    }
    for (i = 0; i < CHAR_GUEST_MAX; i++) {
        if (CharGuestAvailable((s16)i) && DuelCharBaseSlot(CHARNO_MAX + i) != takenBase) {
            cand[candNum++] = CHARNO_MAX + i;
        }
    }
    for (i = 0; i < 3; i++) {
        if (CharGuestAvailable(bonusGuest[i]) && DuelCharBaseSlot(CHARNO_MAX + bonusGuest[i]) != takenBase) {
            cand[candNum++] = CHARNO_MAX + bonusGuest[i];
        }
    }
    raw = (candNum > 0) ? cand[DuelRand(candNum)] : 0;
    if (raw == CHARNO_MAX + CHAR_GUEST_KOOPAKID) {
        s32 optSkin[6];
        s32 optColor[6];
        s32 n = 0;
        s32 r;

        optSkin[n] = 0;
        optColor[n++] = KOOPA_KID_COLOR_NORMAL;
        if (KoopaKidColorAvailable()) {
            optSkin[n] = 0;
            optColor[n++] = KOOPA_KID_COLOR_RED;
            optSkin[n] = 0;
            optColor[n++] = KOOPA_KID_COLOR_GREEN;
            optSkin[n] = 0;
            optColor[n++] = KOOPA_KID_COLOR_BLUE;
        }
        if (CharSkinN64Available((s16)raw) & 1) {
            optSkin[n] = 1;
            optColor[n++] = KOOPA_KID_COLOR_NORMAL;
        }
        r = DuelRand(n);
        skin = optSkin[r];
        kkColor = optColor[r];
    } else if (raw == CHARNO_MAX + CHAR_GUEST_DRYBONES) {
        s32 mask = CharSkinN64Available((s16)raw);
        s32 optSkin[3];
        s32 n = 0;

        optSkin[n++] = 0;
        if (mask & 1) {
            optSkin[n++] = 1;
        }
        if (mask & 2) {
            optSkin[n++] = 2;
        }
        skin = optSkin[DuelRand(n)];
    } else if (raw >= 0 && raw < CHARNO_MAX + CHAR_GUEST_MAX) {
        if (CharSkinN64Available((s16)raw) & 1) {
            skin = DuelRand(2);
        }
    }
    *outRaw = raw;
    *outSkin = skin;
    *outKKColor = kkColor;
}

static BOOL PickChar(s32 player, s32 takenBase, BOOL com, s32 *outRaw, s32 *outSkin, s32 *outKKColor)
{
    static char buf[384];
    s32 page = DUEL_PAGE_HEROES;
    s32 ctl = com ? 0 : player;
    BOOL hasGuests = FALSE;
    BOOL hasBonus = FALSE;
    s32 i;

    for (i = 0; i < CHAR_GUEST_MAX; i++) {
        if (CharGuestAvailable((s16)i)) {
            hasGuests = TRUE;
            break;
        }
    }
    if (CharGuestAvailable(CHAR_GUEST_LANCELOT) || CharGuestAvailable(CHAR_GUEST_SHADOW)
        || CharGuestAvailable(CHAR_GUEST_PANGORO)
        || CharSkinN64Available(CHARNO_MAX + CHAR_GUEST_DRYBONES) != 0) {
        hasBonus = TRUE;
    }
    while (TRUE) {
        s32 actType[16];
        s32 actVal[16];
        const char *labels[16];
        s32 charCount = 0;
        s32 choiceNum = 0;
        s32 perRow = 4;
        s32 tabCount = 0;
        s32 c;

        if (page == DUEL_PAGE_HEROES) {
            perRow = 4;
            for (i = 0; i < CHARNO_MAX; i++) {
                actType[charCount] = DUEL_ACT_CHAR;
                actVal[charCount] = i;
                labels[charCount] = duelRawCharName[i];
                charCount++;
            }
        } else if (page == DUEL_PAGE_GUESTS) {
            perRow = 4;
            for (i = 0; i < CHAR_GUEST_MAX; i++) {
                if (CharGuestAvailable((s16)i)) {
                    actType[charCount] = DUEL_ACT_CHAR;
                    actVal[charCount] = CHARNO_MAX + i;
                    labels[charCount] = duelRawCharName[CHARNO_MAX + i];
                    charCount++;
                }
            }
        } else {
            perRow = 3;
            if (CharGuestAvailable(CHAR_GUEST_LANCELOT)) {
                actType[charCount] = DUEL_ACT_CHAR;
                actVal[charCount] = CHARNO_MAX + CHAR_GUEST_LANCELOT;
                labels[charCount] = duelRawCharName[CHARNO_MAX + CHAR_GUEST_LANCELOT];
                charCount++;
            }
            if (CharGuestAvailable(CHAR_GUEST_SHADOW)) {
                actType[charCount] = DUEL_ACT_CHAR;
                actVal[charCount] = CHARNO_MAX + CHAR_GUEST_SHADOW;
                labels[charCount] = duelRawCharName[CHARNO_MAX + CHAR_GUEST_SHADOW];
                charCount++;
            }
            if (CharGuestAvailable(CHAR_GUEST_PANGORO)) {
                actType[charCount] = DUEL_ACT_CHAR;
                actVal[charCount] = CHARNO_MAX + CHAR_GUEST_PANGORO;
                labels[charCount] = duelRawCharName[CHARNO_MAX + CHAR_GUEST_PANGORO];
                charCount++;
            }
            if (CharSkinN64Available(CHARNO_MAX + CHAR_GUEST_DRYBONES) != 0) {
                actType[charCount] = DUEL_ACT_KOOPA;
                actVal[charCount] = CHARNO_MAX + CHAR_GUEST_DRYBONES;
                labels[charCount] = "Koopa Troopa";
                charCount++;
            }
        }
        choiceNum = charCount;
        buf[0] = 0x0B;
        buf[1] = 0;
        if (com) {
            DuelCat(buf, "COM: ");
        } else {
            DuelCat(buf, (player == 0) ? "Player 1: " : "Player 2: ");
        }
        DuelCat(buf, (page == DUEL_PAGE_HEROES) ? "Heroes\n"
            : (page == DUEL_PAGE_GUESTS) ? "Guests\n" : "Bonus\n");
        for (i = 0; i < charCount; i++) {
            BOOL isTaken = (takenBase >= 0 && DuelCharBaseSlot(actVal[i]) == takenBase);

            DuelCat(buf, "\x0F");
            if (isTaken) {
                DuelCat(buf, "\x1E\x03");
            }
            DuelCat(buf, labels[i]);
            if (isTaken) {
                DuelCat(buf, "\x1E\x08");
            }
            if (i + 1 < charCount) {
                DuelCat(buf, (((i + 1) % perRow) == 0) ? "\n" : "  ");
            }
        }
        DuelCat(buf, "\n\x1E\x07");
        if (page != DUEL_PAGE_HEROES) {
            actType[choiceNum] = DUEL_ACT_PAGE;
            actVal[choiceNum++] = DUEL_PAGE_HEROES;
            DuelCat(buf, "\x0FHeroes");
            tabCount++;
        }
        if (page != DUEL_PAGE_GUESTS && hasGuests) {
            if (tabCount > 0) {
                DuelCat(buf, "  ");
            }
            actType[choiceNum] = DUEL_ACT_PAGE;
            actVal[choiceNum++] = DUEL_PAGE_GUESTS;
            DuelCat(buf, "\x0FGuests");
            tabCount++;
        }
        if (page != DUEL_PAGE_BONUS && hasBonus) {
            if (tabCount > 0) {
                DuelCat(buf, "  ");
            }
            actType[choiceNum] = DUEL_ACT_PAGE;
            actVal[choiceNum++] = DUEL_PAGE_BONUS;
            DuelCat(buf, "\x0F""Bonus");
            tabCount++;
        }
        if (tabCount > 0) {
            DuelCat(buf, "  ");
        }
        actType[choiceNum] = DUEL_ACT_RANDOM;
        actVal[choiceNum++] = 0;
        DuelCat(buf, "\x0FRandom\x1E\x08");
        c = DuelChoiceText(ctl, buf, 0, NULL, NULL);
        if (c < 0) {
            if (page != DUEL_PAGE_HEROES) {
                page = DUEL_PAGE_HEROES;
                continue;
            }
            return FALSE;
        }
        if (c >= choiceNum) {
            continue;
        }
        if (actType[c] == DUEL_ACT_PAGE) {
            page = actVal[c];
            continue;
        }
        if (actType[c] == DUEL_ACT_RANDOM) {
            PickRandomChar(takenBase, outRaw, outSkin, outKKColor);
            return TRUE;
        }
        if (takenBase >= 0 && DuelCharBaseSlot(actVal[c]) == takenBase) {
            HuAudFXPlay(4);
            continue;
        }
        if (PickCharSkin(ctl, actVal[c], (actType[c] == DUEL_ACT_KOOPA), outSkin, outKKColor)) {
            *outRaw = actVal[c];
            return TRUE;
        }
    }
}

static void DuelAssignChars(const s32 rawPick[2], const s32 skinPick[2], const s32 kkColor[2])
{
    s32 i, k, other = 0;
    s32 color = KOOPA_KID_COLOR_NORMAL;

    CharGuestReset();
    for (i = 0; i < 2; i++) {
        if (rawPick[i] == CHARNO_MAX + CHAR_GUEST_KOOPAKID) {
            color = kkColor[i];
        }
    }
    KoopaKidColorPickSet(color);
    for (i = 0; i < 2; i++) {
        if (rawPick[i] >= 0 && rawPick[i] < CHARNO_MAX + CHAR_GUEST_MAX) {
            CharSkinPickSet((s16)rawPick[i], skinPick[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        GWPlayerCfg[i].character = (s16)rawPick[i];
        GWPlayerCfg[i].pad_idx = DP(i)->pad;
        GWPlayerCfg[i].diff = DP(i)->diff;
        GWPlayerCfg[i].group = i;
        GWPlayerCfg[i].iscom = DP(i)->com;
    }
    for (i = 2; i < 4; i++) {
        for (k = other; k < CHARNO_MAX; k++) {
            if (k != rawPick[0] && k != rawPick[1]) {
                break;
            }
        }
        other = k + 1;
        GWPlayerCfg[i].character = (s16)(k & 7);
        GWPlayerCfg[i].pad_idx = (DP(0)->pad != i && DP(1)->pad != i) ? i : (i ^ 1);
        GWPlayerCfg[i].diff = 0;
        GWPlayerCfg[i].group = i;
        GWPlayerCfg[i].iscom = 1;
    }
    CharGuestCfgAssign();
    for (i = 0; i < 2; i++) {
        DP(i)->character = GWPlayerCfg[i].character & 7;
        DP(i)->mp3chr = duelMp3Chr[DP(i)->character & 7];
    }
}

static s32 Ask(const char *ascii, s32 start)
{
    static char buf[320];

    buf[0] = 0x0B;
    buf[1] = 0;
    DuelCat(buf, ascii);
    return DuelChoiceText(0, buf, start, NULL, NULL);
}

static s32 AskMes(s32 id, const char *choices)
{
    static char buf[320];

    buf[0] = 0;
    DuelCatRaw(buf, DuelMesGet(id));
    while (strlen(buf) && buf[strlen(buf) - 1] == (char)0xFF) {
        buf[strlen(buf) - 1] = 0;
    }
    DuelCat(buf, "\n");
    DuelCat(buf, choices);
    return DuelChoiceText(0, buf, 0, NULL, NULL);
}

static s32 PickPartner(s32 player)
{
    static char buf[320];
    s32 i, c;

    buf[0] = 0x0B;
    buf[1] = 0;
    DuelCatRaw(buf, DuelCharName(player));
    DuelCat(buf, ", choose your partner!\n");
    for (i = 0; i < 8; i++) {
        const char *n = DuelMesGet(0x2426 + i);

        DuelCat(buf, "\x0F");
        DuelCatRaw(buf, n + ((n[0] == 0x0B) ? 1 : 0));
        DuelCat(buf, "\x1E\x08");
        DuelCat(buf, (i & 1) ? "\n" : "  ");
    }
    c = DuelChoiceText(player, buf, duelDefaultPartner[DP(player)->character & 7] == 0 ? 0 : 0, NULL, NULL);
    return (c < 0) ? -1 : c;
}

static const s8 duelPartnerOfChoice[8] = { 0, 1, 2, 3, 4, 5, 6, 7 }; /* 2426-242D: Koopa .. Piranha */

/* returns FALSE to leave */
static BOOL DuelSetup(void)
{
    s32 c, i, board;
    s32 human = 1;
    s32 rawPick[2];
    s32 skinPick[2];
    s32 kkColor[2];

    DuelMesId(0, 0x2400, NULL, NULL);
again:
    CharGuestReset();
    KoopaKidColorPickSet(KOOPA_KID_COLOR_NORMAL);
    DuelMesId(0, 0x2402, NULL, NULL);
    c = Ask("How many will play this time?\n\x0F""1 Player and 1 Computer\n\x0F""2 Players\n\x0F""Leave Duel Mode", 0);
    if (c < 0 || c == 2) {
        return FALSE;
    }
    human = (c == 1) ? 2 : 1;
    memset(DW->player, 0, sizeof(DW->player));
    for (i = 0; i < 2; i++) {
        DP(i)->com = (i >= human);
        DP(i)->pad = i;
        DP(i)->diff = 1;
        DP(i)->character = -1;
        rawPick[i] = -1;
        skinPick[i] = 0;
        kkColor[i] = KOOPA_KID_COLOR_NORMAL;
    }
    for (i = 0; i < 2; i++) {
        s32 takenBase = (i == 0) ? -1 : DuelCharBaseSlot(rawPick[0]);

        if (!PickChar(i, takenBase, DP(i)->com, &rawPick[i], &skinPick[i], &kkColor[i])) {
            if (i == 0) {
                goto again;
            }
            i -= 2;
            continue;
        }
    }
    DuelAssignChars(rawPick, skinPick, kkColor);
    for (i = 0; i < 2; i++) {
        if (!DP(i)->com) {
            continue;
        }
        {
            static char buf[256];

            buf[0] = 0x0B;
            buf[1] = 0;
            DuelCat(buf, "Set the skill level for ");
            DuelCatRaw(buf, DuelCharName(i));
            DuelCat(buf, ".\n\x0F""Easy  \x0FNormal  \x0FHard  \x0FVery Hard");
            c = DuelChoiceText(0, buf, 1, NULL, NULL);
            DP(i)->diff = (c < 0) ? 1 : c;
        }
    }
    for (i = 0; i < 2; i++) {
        if (DP(i)->com) {
            DP(i)->p.id[0] = duelDefaultPartner[DP(i)->character & 7];
        } else {
            c = PickPartner(i);
            DP(i)->p.id[0] = duelPartnerOfChoice[(c < 0) ? 0 : c];
        }
    }
    DuelMesId(0, 0x2414, NULL, NULL);
    while (TRUE) {
        static char buf[320];

        buf[0] = 0x0B;
        buf[1] = 0;
        DuelCat(buf, "Choose a board map.\n");
        for (i = 0; i < MP3DUEL_BOARDS; i++) {
            if (duelBoards[i] == NULL) {
                continue;
            }
            DuelCat(buf, "\x0F");
            DuelCat(buf, duelBoardName[i]);
            DuelCat(buf, "  ");
        }
        c = DuelChoiceText(0, buf, 0, NULL, NULL);
        if (c < 0) {
            goto again;
        }
        for (board = 0, i = 0; board < MP3DUEL_BOARDS; board++) {
            if (duelBoards[board] != NULL && i++ == c) {
                break;
            }
        }
        if (board < MP3DUEL_BOARDS) {
            DuelMesId(0, 0x2415 + board, NULL, NULL);
            break;
        }
    }
    DW->board = board;
    c = AskMes(0x242E, "\x0FLite Mode (20 turns)\n\x0F""Full Mode (no turn limit)");
    DW->lite = (c != 1);
    DW->maxTurn = DW->lite ? 20 : -1;
    c = AskMes(0x2431, "\x0F""ALL  Any Mini-Game may appear.\n\x0F""EASY  Only simple Mini-Games.");
    DW->easy = (c == 1);
    c = DuelChoiceId(0, 0x241B, 0, NULL, NULL);
    if (c != 0) {
        goto again;
    }
    DuelMesId(0, 0x241D, NULL, NULL);
    DuelWinClose();
    return TRUE;
}

/* ---- opening (MP3 opduel 2700-2711) -------------------------------------------------------------------- */

static void DuelStartSpaces(void);

static void DuelOpening(void)
{
    static char board[32];
    s32 first, i;

    board[0] = 0;
    DuelCatRaw(board, DuelMesGet(0x2701 + DW->board) + 1);
    DuelSeqPlay(0x0D, DUEL_BGM_BOARD);
    DuelMesId(-1, 0x2700, board, NULL);
    DuelMesId(-1, 0x2707, DuelCharName(0), NULL);
    DuelMesId(-1, 0x2708, DuelCharName(1), NULL);
    DuelMesId(-1, 0x2709, NULL, NULL);
    DuelSeqPlay(0x6E, -1);
    {
        const char *side[2] = { "\x1E\x07Heads\x1E\x08", "\x1E\x07Tails\x1E\x08" };

        first = DuelRoulette(DuelIsCom(0) ? 1 : 0, side, 2, 3, -1);
    }
    DuelMesId(-1, 0x270B, NULL, NULL);
    if (first == 1) {
        /* tails: the second one goes first (the blue corner) */
        MP3DUELPLAYER t = *DP(0);

        *DP(0) = *DP(1);
        *DP(1) = t;
        DuelPlayersSwap();
        DuelStartSpaces();
        DuelStatusUpdate();
    }
    DuelMesId(-1, 0x270C, DuelCharName(0), NULL);
    DuelMesId(-1, 0x270D, DuelCharName(1), NULL);
    DuelSeqPlay(0x0D, DUEL_BGM_BOARD);
    DuelMesId(-1, 0x270E, NULL, NULL);
    for (i = 0; i < 2; i++) {
        s32 c;
        s32 id = DP(i)->p.id[0];

        DuelViewFocusPlayer(i);
        c = DuelChoiceText(i, "\x0BWhere will your partner walk?\n\x0F""Front  \x0F""Rear", DuelChance(70) ? 0 : 1, NULL, NULL);
        DP(i)->p.id[0] = DP(i)->p.id[1] = -1;
        DuelPartnerNew(i, (c == 1) ? 1 : 0, id);
        DuelPartnersRefresh(i);
        DuelStatusUpdate();
    }
    DuelMesId(-1, 0x2710, NULL, NULL);
    for (i = 0; i < 2; i++) {
        DuelCoinAdd(i, 10);
    }
    DuelMesId(-1, 0x2711, NULL, NULL);
    DuelWinClose();
}

/* ---- results (MP3 duelresult: 2001-2006, stats 2800-2809) ---------------------------------------------- */

static void StatLine(char *buf, const char *name, s32 a, s32 b)
{
    DuelCat(buf, name);
    DuelCat(buf, "  ");
    DuelCatNum(buf, a);
    DuelCat(buf, " / ");
    DuelCatNum(buf, b);
    DuelCat(buf, "\n");
}

static void DuelResults(void)
{
    s32 w;
    static char buf[640];

    DuelSeqPlay(0x0F, DUEL_BGM_MENU);
    DuelMesId(-1, 0x2001, NULL, NULL);
    buf[0] = 0x0B;
    buf[1] = 0;
    DuelCatRaw(buf, DuelCharName(0));
    DuelCat(buf, " / ");
    DuelCatRaw(buf, DuelCharName(1));
    DuelCat(buf, "\n");
    StatLine(buf, "Heart pieces", DP(0)->star, DP(1)->star);
    StatLine(buf, "Coins", DP(0)->coin, DP(1)->coin);
    StatLine(buf, "Mini-Game coins", DP(0)->mgCoin, DP(1)->mgCoin);
    StatLine(buf, "Most coins", DP(0)->maxCoin, DP(1)->maxCoin);
    DuelCat(buf, "\xFF\x0B");
    StatLine(buf, "Basic Spaces", DP(0)->land[MP3DUEL_LAND_BASIC], DP(1)->land[MP3DUEL_LAND_BASIC]);
    StatLine(buf, "Happening Spaces", DP(0)->land[MP3DUEL_LAND_HAPPEN], DP(1)->land[MP3DUEL_LAND_HAPPEN]);
    StatLine(buf, "Mini-Game Spaces", DP(0)->land[MP3DUEL_LAND_MG], DP(1)->land[MP3DUEL_LAND_MG]);
    StatLine(buf, "Power Up Spaces", DP(0)->land[MP3DUEL_LAND_POWER], DP(1)->land[MP3DUEL_LAND_POWER]);
    StatLine(buf, "Game Guy Spaces", DP(0)->land[MP3DUEL_LAND_GAMEGUY], DP(1)->land[MP3DUEL_LAND_GAMEGUY]);
    StatLine(buf, "Reverse Spaces", DP(0)->land[MP3DUEL_LAND_BACK], DP(1)->land[MP3DUEL_LAND_BACK]);
    DuelCat(buf, "\xFF");
    DuelMesText(-1, buf, NULL, NULL);
    DuelMesId(-1, 0x2002, NULL, NULL);
    if (DP(0)->star != DP(1)->star) {
        w = (DP(0)->star > DP(1)->star) ? 0 : 1;
    } else {
        DuelMesId(-1, 0x2003, NULL, NULL);
        if (DP(0)->coin != DP(1)->coin) {
            w = (DP(0)->coin > DP(1)->coin) ? 0 : 1;
        } else {
            DuelMesId(-1, 0x2004, NULL, NULL);
            w = -1;
        }
    }
    if (w >= 0) {
        DuelMesId(-1, 0x2005, NULL, NULL);
        DuelMesId(-1, 0x2006, DuelCharName(w), NULL);
        DuelViewFocusPlayer(w);
        DuelViewZoomMot(2.0f);
        DuelPlayerWin(w);
        DuelPlayerLose(w ^ 1);
    }
    DuelWinClose();
}

/* ---- the program ----------------------------------------------------------------------------------------- */

static void DuelBoardCreate(void)
{
    s32 i;

    duelBoard = duelBoards[DW->board];
    DuelSpacesLoad(DW->board);
    DuelViewCreate(DW->board);
    if (duelBoard->create != NULL) {
        duelBoard->create();
    }
    DuelBellCreate();
    DuelBoothCreate();
    for (i = 0; i < 2; i++) {
        DuelPlayerCreate(i);
    }
    DuelStatusCreate();
    {
        Vec v;

        DuelPlayerPosGet(DCUR(), &v);
        DuelViewTargetNow(&v);
    }
}

static void DuelExit(void)
{
    DW->phase = MP3DUEL_PHASE_NONE;
    CharGuestReset();
    KoopaKidColorPickSet(KOOPA_KID_COLOR_NORMAL);
    DuelWinClose();
    DuelSeqStop();
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    omOvlReturnEx(1, 1);
    while (TRUE) {
        HuPrcVSleep();
    }
}

static void DuelNewGame(void)
{
    s32 i;

    DW->phase = MP3DUEL_PHASE_OPENING;
    DW->turn = 1;
    DW->cur = 0;
    DW->bell = 5;
    DW->rouletteNo = 0;
    memset(DW->halfWord, 0, sizeof(DW->halfWord));
    memset(DW->flag, 0, sizeof(DW->flag));
    memset(DW->boardVar, 0, sizeof(DW->boardVar));
    DuelOwnClear();
    for (i = 0; i < 2; i++) {
        MP3DUELPLAYER *p = DP(i);
        s8 id = p->p.id[0];

        p->star = MP3DUEL_HEARTS;
        p->coin = 0;
        p->rev = 0;
        p->roulette = 0;
        p->mgCoin = p->maxCoin = 0;
        memset(p->land, 0, sizeof(p->land));
        p->p.id[0] = p->p.id[1] = -1;
        DuelPartnerRemove(i, 0);
        DuelPartnerRemove(i, 1);
        p->p.id[0] = id; /* the chosen partner joins at the opening */
    }
}

static void DuelStartSpaces(void)
{
    /* blue corner (first) at the board's blue start, red corner at the red one */
    DuelWarp(0, duelBoard->startBlue);
    DuelWarp(1, duelBoard->startRed);
}

static void DuelMain(void)
{
    s32 phase = DW->phase;

    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    if (phase == MP3DUEL_PHASE_MG) {
        DuelBoardCreate();
        DuelSeqPlay(0x1E, DUEL_BGM_BOARD);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        DW->phase = MP3DUEL_PHASE_TURN;
        DuelTurnLoop(DW->resume);
    } else {
        DuelSeqPlay(-1, DUEL_BGM_MENU);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        memset(DW, 0, sizeof(*DW));
        DW->phase = MP3DUEL_PHASE_SETUP;
        if (!DuelSetup()) {
            DuelExit();
        }
        DuelNewGame();
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        duelBoard = duelBoards[DW->board];
        {
            /* the start spaces first: the partners' spots need the chain positions */
            s32 i;
            s8 id[2];

            for (i = 0; i < 2; i++) {
                id[i] = DP(i)->p.id[0];
                DP(i)->p.id[0] = -1;
            }
            DuelSpacesLoad(DW->board);
            DuelStartSpaces();
            DuelBoardCreate();
            for (i = 0; i < 2; i++) {
                DP(i)->p.id[0] = id[i];
            }
        }
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        DuelOpening();
        DW->phase = MP3DUEL_PHASE_TURN;
        DuelSeqPlay(0x1E, DUEL_BGM_BOARD);
        DuelTurnLoop(DUEL_RESUME_NONE);
    }
    /* game over */
    {
        s32 c = Ask("Thank you for playing!\n\x0FPlay again  \x0FLeave Duel Mode", 1);

        if (c == 0) {
            DW->phase = MP3DUEL_PHASE_NONE;
            DuelWinClose();
            DuelSeqStop();
            WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
            while (WipeStatGet()) {
                HuPrcVSleep();
            }
            HuAudFXAllStop();
            omOvlGotoEx(DLL_mp3dueldll, 1, 0, 0);
            while (TRUE) {
                HuPrcVSleep();
            }
        }
    }
    DuelExit();
}

void ObjectSetup(void)
{
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, DUEL_FOV, 100.0f, 60000.0f, 4.0f / 3.0f);
    Hu3DCameraViewportSet(1, 0, 0, 640, 480, 0, 1);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    Hu3DBGColorSet(0, 0, 0);
    mgPracticeEnableF = 0;
    if (DW->phase != MP3DUEL_PHASE_MG) {
        CharGuestReset();
        KoopaKidColorPickSet(KOOPA_KID_COLOR_NORMAL);
    }
    duelObjMan = omInitObjMan(64, 0x2000);
    omGameSysInit(duelObjMan);
    HuWinInit(1);
    espInit();
    duelLight = Hu3DGLightCreate(0.0f, 10000.0f, 10000.0f, 0.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);
    Hu3DGLightInfinitytSet(duelLight);
    HuPrcChildCreate(DuelMain, 100, 0x8000, 0, duelObjMan);
}
