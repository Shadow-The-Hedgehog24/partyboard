/* MP3 Duel Mode: spaces, chains, events, owned spaces, COM trees (MP3 ovl 0x81 "MBD" layer). */
#include "duel.h"

DSPACE duelSpace[DUEL_SPACE_MAX];
s32 duelSpaceNum;
s16 duelChain[DUEL_CHAIN_MAX][48];
s16 duelChainLen[DUEL_CHAIN_MAX];
s32 duelChainNum;
const DBOARD *duelBoard;
s32 duelWalkNum;
s8 duelRevTurn;
s8 duelPiranhaForce;
s32 duelEventFlag; /* D_80105490: what the last events asked for (bit 0 more events on duelEventSpace, bit 1 stop walking) */
s16 duelEventSpace;

static void *duelSpaceData;

/* ---- spaces ---------------------------------------------------------------------------------- */

void DuelSpacesLoad(s32 board)
{
    u8 *data;
    u8 *sp;
    u8 *ch;
    s32 i, k;

    if (duelSpaceData != NULL) {
        HuMemDirectFree(duelSpaceData);
        duelSpaceData = NULL;
    }
    duelSpaceData = data = HuDataSelHeapReadNum(MP3D_FILE_SPACE(board), HU_MEMNUM_OVL, HEAP_MODEL);
    duelSpaceNum = 0;
    duelChainNum = 0;
    if (data == NULL || data[0] != 'M' || data[3] != 'D') {
        OSReport("mp3duel: no space data for board %d\n", board);
        return;
    }
    duelSpaceNum = *(u16 *)(data + 4);
    duelChainNum = *(u16 *)(data + 6);
    if (duelSpaceNum > DUEL_SPACE_MAX) {
        duelSpaceNum = DUEL_SPACE_MAX;
    }
    if (duelChainNum > DUEL_CHAIN_MAX) {
        duelChainNum = DUEL_CHAIN_MAX;
    }
    sp = data + *(u32 *)(data + 8);
    for (i = 0; i < duelSpaceNum; i++, sp += 16) {
        DSPACE *s = &duelSpace[i];

        memset(s, 0, sizeof(*s));
        memcpy(&s->pos, sp, sizeof(Vec));
        s->type = s->type0 = sp[12];
        s->w0[0] = sp[13];
        s->w0[1] = sp[14];
    }
    ch = data + *(u32 *)(data + 12);
    for (i = 0; i < duelChainNum; i++) {
        s32 n = *(u16 *)ch;

        ch += 2;
        duelChainLen[i] = (n > 48) ? 48 : n;
        for (k = 0; k < n; k++, ch += 2) {
            if (k < 48) {
                duelChain[i][k] = *(u16 *)ch;
            }
        }
    }
    /* the board's events, by space */
    if (duelBoard != NULL) {
        for (i = 0; i < duelBoard->eventNum; i++) {
            const DEVENT *ev = &duelBoard->event[i];

            if (ev->space >= 0 && ev->space < duelSpaceNum && duelSpace[ev->space].evNum < 4) {
                duelSpace[ev->space].ev[duelSpace[ev->space].evNum++] = ev;
            }
        }
    }
    DuelOwnApply();
}

void DuelSpacePos(s32 space, Vec *pos)
{
    if (space < 0 || space >= duelSpaceNum) {
        pos->x = pos->y = pos->z = 0.0f;
        return;
    }
    *pos = duelSpace[space].pos;
}

/* MBDMasuLinkMasuIdGet. MP3 reads past the chain ends without a check (every end has a pass event that turns the
   walker); here an index outside the chain gives -1 */
s32 DuelSpaceGet(s32 chain, s32 idx)
{
    if (chain < 0 || chain >= duelChainNum || idx < 0 || idx >= duelChainLen[chain]) {
        return -1;
    }
    return duelChain[chain][idx];
}

/* func_800E9F4C: the chain position of a space (first chain that has it) */
void DuelSpaceFind(s32 space, s8 *chain, s8 *idx)
{
    s32 c, i;

    for (c = 0; c < duelChainNum; c++) {
        for (i = 0; i < duelChainLen[c]; i++) {
            if (duelChain[c][i] == space) {
                *chain = c;
                *idx = i;
                return;
            }
        }
    }
    *chain = 0;
    *idx = 0;
}

s32 DuelPlayerSpace(s32 player)
{
    return DuelSpaceGet(DP(player)->clink, DP(player)->cidx);
}

s32 DuelNextSpace(s32 player)
{
    return DuelSpaceGet(DP(player)->nlink, DP(player)->nidx);
}

s32 DuelBackSpace(s32 player)
{
    return DuelSpaceGet(DP(player)->blink, DP(player)->bidx);
}

/* func_800ECD0C: stand at (chain, idx), facing along the chain (rev: backward) */
void DuelPosSet(s32 player, s32 chain, s32 idx)
{
    MP3DUELPLAYER *p = DP(player);
    s32 d = (p->rev & 1) ? -1 : 1;

    p->clink = p->nlink = p->blink = chain;
    p->cidx = idx;
    p->nidx = idx + d;
    p->bidx = idx - d;
    p->nnlink = -1;
}

/* func_800ECD88: the next space (chain or index < 0: keep) */
void DuelNextSet(s32 player, s32 chain, s32 idx)
{
    MP3DUELPLAYER *p = DP(player);

    if (chain >= 0) {
        p->nlink = chain;
    }
    if (idx >= 0) {
        p->nidx = idx;
    }
}

void DuelNextSpaceSet(s32 player, s32 space)
{
    DuelSpaceFind(space, &DP(player)->nlink, &DP(player)->nidx);
}

void DuelNextNextSpaceSet(s32 player, s32 space)
{
    DuelSpaceFind(space, &DP(player)->nnlink, &DP(player)->nnidx);
}

/* func_800EA4D4: run the events of a space for an act (space -5: every turn's start). Returns the flags */
s32 DuelEventRun(s32 space, s32 act)
{
    s32 i;

    duelEventFlag = 0;
    if (duelBoard == NULL) {
        return 0;
    }
    for (i = 0; i < duelBoard->eventNum; i++) {
        const DEVENT *ev = &duelBoard->event[i];

        if (ev->space == space && ev->act == act && ev->func != NULL) {
            duelEventSpace = space;
            ev->func();
        }
    }
    return duelEventFlag;
}

/* ---- random ---------------------------------------------------------------------------------- */

s32 DuelRand(s32 range)
{
    if (range <= 1) {
        return 0;
    }
    return frandmod(range);
}

/* func_800EB9D4 */
s32 DuelChance(s32 pct)
{
    return DuelRand(100) < pct;
}

/* ---- owned Basic Spaces (MP3 GwSystem.unk17 / unk2A) -------------------------------------------- */

void DuelOwnClear(void)
{
    memset(DW->ownSpace, 0, sizeof(DW->ownSpace));
    memset(DW->ownBy, 0, sizeof(DW->ownBy));
}

s32 DuelOwnerGet(s32 space)
{
    s32 i;

    for (i = 0; i < MP3DUEL_OWN_MAX; i++) {
        if (DW->ownBy[i] != 0 && DW->ownSpace[i] == space) {
            return DW->ownBy[i] - 1;
        }
    }
    return -1;
}

/* func_800EA788: the space becomes the player's (a free slot; MP3 keeps at most 19) */
void DuelOwnSet(s32 space, s32 player)
{
    s32 i;

    for (i = 0; i < MP3DUEL_OWN_MAX; i++) {
        if (DW->ownBy[i] != 0 && DW->ownSpace[i] == space) {
            DW->ownBy[i] = player + 1;
            return;
        }
    }
    for (i = 0; i < MP3DUEL_OWN_MAX; i++) {
        if (DW->ownBy[i] == 0) {
            DW->ownSpace[i] = space;
            DW->ownBy[i] = player + 1;
            return;
        }
    }
}

/* func_800EA7D4: runtime types from the list */
void DuelOwnApply(void)
{
    s32 i;

    for (i = 0; i < duelSpaceNum; i++) {
        if (duelSpace[i].type0 == DT_BASIC) {
            duelSpace[i].type = DT_BASIC;
        }
    }
    for (i = 0; i < MP3DUEL_OWN_MAX; i++) {
        if (DW->ownBy[i] != 0 && DW->ownSpace[i] < duelSpaceNum) {
            duelSpace[DW->ownSpace[i]].type = DT_OWNED + DP(DW->ownBy[i] - 1)->mp3chr;
        }
    }
}

s32 DuelOwnCount(s32 player)
{
    s32 i, n = 0;

    for (i = 0; i < MP3DUEL_OWN_MAX; i++) {
        if (DW->ownBy[i] == player + 1) {
            n++;
        }
    }
    return n;
}

void DuelOwnSwap(s32 from, s32 to)
{
    s32 i;

    for (i = 0; i < MP3DUEL_OWN_MAX; i++) {
        if (DW->ownBy[i] == from + 1) {
            DW->ownBy[i] = to + 1;
        }
    }
    DuelOwnApply();
}

/* ---- COM decision trees (func_800D97B0) ------------------------------------------------------- */

static s32 DuelRankGet(s32 player) /* func_800EFB3C: players ahead (hearts x 1000 + coins) */
{
    s32 me = DP(player)->star * 1000 + DP(player)->coin;
    s32 opp = DP(player ^ 1)->star * 1000 + DP(player ^ 1)->coin;

    return (me < opp) ? 1 : 0;
}

static BOOL TreeCond(const DTREE *n)
{
    MP3DUELPLAYER *me = DP(DCUR());
    MP3DUELPLAYER *opp = DP(DOPP());
    MP3DUELPLAYER *who;
    u32 arg = n->arg;
    s32 b5 = (arg >> 16) & 0xFF;
    s32 b6 = (arg >> 8) & 0xFF;
    s32 b7 = arg & 0xFF;
    s32 v, sal;

    switch (n->type) {
        case 1:
            return me->coin >= (s32)arg;
        case 2:
            return (duelWalkNum > 0 && duelWalkNum <= 32) ? ((1u << (duelWalkNum - 1)) & arg) != 0 : FALSE;
        case 3: {
            s32 op = (arg >> 16) & 0xF;
            s32 idx = (arg >> 20) & 0xFF;
            s32 a = (s16)(arg & 0xFFFF);

            v = (idx < 10) ? DW->halfWord[idx] : 0;
            switch (op) {
                case 0: return v == a;
                case 1: return v != a;
                case 2: return v < a;
                case 3: return v <= a;
                case 4: return v > a;
                case 5: return v >= a;
            }
            return TRUE;
        }
        case 4:
            return ((1u << DuelRankGet(DCUR())) & arg) != 0;
        case 5:
            return (n->func != NULL) ? n->func() != 0 : FALSE;
        case 6:
            if (DW->maxTurn < 0) {
                return TRUE; /* no turn limit: MP3 compares unsigned */
            }
            return (u32)(DW->maxTurn - DW->turn + 1) >= arg;
        case 7:
            return duelWalkNum >= (s32)arg;
        case 8:
        case 9:
            who = (n->type == 8) ? me : opp;
            return who->clink == b6 && who->cidx == (s8)b7;
        case 10:
        case 11:
        case 14:
            who = (n->type == 10) ? me : (n->type == 11) ? opp : DP((arg >> 24) & 1);
            return who->clink == b5 && who->cidx >= b6 && who->cidx <= b7;
        case 12:
            return me->coin < (s32)arg;
        case 13:
            return me->mp3chr == (s32)arg;
        case 15:
        case 16:
            v = (n->type == 15) ? DCUR() : DOPP();
            sal = DuelSalary(v);
            return sal == 0 || DP(v)->coin / sal >= (s32)arg;
        case 17:
            return me->p.power[0] >= (s16)arg;
        case 18:
            return opp->p.power[0] >= (s16)arg;
        case 19:
            return me->star >= (s16)arg;
        case 20:
            return opp->star >= (s16)arg;
        case 21:
            return DCUR() == (s32)arg;
        case 22:
            return me->diff == (s32)arg;
        case 23:
            return ((1u << (me->p.id[0] + 1)) & arg) != 0;
        case 24:
            return ((1u << (opp->p.id[0] + 1)) & arg) != 0;
        case 25:
        case 26:
            return ((1u << (me->p.id[1] + 1)) & arg) != 0;
    }
    return TRUE;
}

s32 DuelTreeRun(const DTREE *tree)
{
    const DTREE *n = tree;
    s32 pct, guard = 0;

    while (n != NULL && guard++ < 256) {
        if (!TreeCond(n)) {
            n++;
            continue;
        }
        if (n->jump != NULL) {
            n = n->jump;
            continue;
        }
        switch (DP(DCUR())->diff) {
            case 0: pct = n->next & 0x7F; break;
            case 1: pct = (n->next >> 7) & 0x7F; break;
            case 2: pct = (n->next >> 14) & 0x7F; break;
            case 3: pct = (n->next >> 21) & 0x7F; break;
            default: pct = 0; break;
        }
        return DuelChance(pct) ? ((n->next >> 28) & 1) : (((n->next >> 28) & 1) ^ 1);
    }
    return 0;
}
