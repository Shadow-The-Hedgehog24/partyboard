/* MP3 Duel Mode rules: partners (MP3 ovl 0x81 DFD60.c: func_800F8418 new, func_800F85A4 leave, power up / down,
 * swap, salary), battles (func_800F924C + func_800F8EB8 damage), the lap event (duel0N func_80110068), the
 * turn start (func_80110C3C: Snifit coins, salaries), the way a new partner comes
 * (its roulette: booth.c). */
#include "duel.h"

/* PartnersBaseStats 0x8010186C: hp, power, cost */
const s8 duelPartnerStat[MP3DUEL_PARTNERS][3] = {
    { 2, 1, 1 }, /* Koopa Troopa */
    { 1, 2, 2 }, /* Goomba */
    { 1, 1, 1 }, /* Toad */
    { 1, 1, 3 }, /* Bob-omb */
    { 1, 2, 3 }, /* Boo */
    { 4, 0, 3 }, /* Whomp */
    { 2, 2, 5 }, /* Snifit */
    { 1, 3, 5 }, /* Piranha Plant */
    { 2, 1, 6 }, /* Chain Chomp */
    { 2, 0, 4 }, /* Thwomp */
    { 3, 1, 2 }, /* Mr. Blizzard */
    { 1, 1, 3 }, /* Baby Bowser */
};

#define P_KOOPA 0
#define P_TOAD 2
#define P_BOBOMB 3
#define P_BOO 4
#define P_WHOMP 5
#define P_SNIFIT 6
#define P_PIRANHA 7
#define P_CHOMP 8
#define P_THWOMP 9
#define P_BLIZZARD 10
#define P_BBOWSER 11
#define UP_NONE 1
#define UP_ON 2

#define COMBO_FLAG(player) (0x12 + (player)) /* GWBoardFlag 0x12 / 0x13: same partner front and back */

BOOL DuelFlagGet(s32 flag)
{
    return (DW->flag[(flag >> 3) & 15] >> (flag & 7)) & 1;
}

void DuelFlagSet(s32 flag, BOOL on)
{
    if (on) {
        DW->flag[(flag >> 3) & 15] |= 1 << (flag & 7);
    } else {
        DW->flag[(flag >> 3) & 15] &= ~(1 << (flag & 7));
    }
}

/* func_800F8418 */
void DuelPartnerNew(s32 player, s32 slot, s32 id)
{
    MP3DUELPARTNERS *p = &DP(player)->p;
    s32 k;

    p->id[slot] = id;
    p->up[slot] = UP_NONE;
    p->hp[slot] = duelPartnerStat[id][0];
    p->cost[slot] = duelPartnerStat[id][2];
    p->power[slot] = duelPartnerStat[id][1];
    for (k = 0; k < 2; k++) {
        if (p->id[k] >= 0) {
            p->power[k] = duelPartnerStat[p->id[k]][1];
            p->cost[k] = duelPartnerStat[p->id[k]][2];
        }
    }
    DuelFlagSet(COMBO_FLAG(player), FALSE);
}

/* func_800F85A4 */
void DuelPartnerRemove(s32 player, s32 slot)
{
    MP3DUELPARTNERS *p = &DP(player)->p;
    s32 k;

    p->id[slot] = -1;
    p->up[slot] = 0;
    p->hp[slot] = 0;
    p->cost[slot] = 0;
    p->power[slot] = 0;
    for (k = 0; k < 2; k++) {
        if (p->id[k] >= 0) {
            p->power[k] = duelPartnerStat[p->id[k]][1] * p->up[k];
            p->cost[k] = duelPartnerStat[p->id[k]][2] * p->up[k];
        }
    }
    DuelFlagSet(COMBO_FLAG(player), FALSE);
}

void DuelPartnersSwap(s32 player)
{
    MP3DUELPARTNERS *p = &DP(player)->p;
    s8 t;

#define SWP(f) t = p->f[0]; p->f[0] = p->f[1]; p->f[1] = t
    SWP(id);
    SWP(hp);
    SWP(up);
    SWP(cost);
    SWP(power);
#undef SWP
    DuelPartnersRefresh(player);
    DuelStatusUpdate();
}

void DuelPartnersPowerUp(s32 player)
{
    MP3DUELPARTNERS *p = &DP(player)->p;
    s32 k;

    for (k = 0; k < 2; k++) {
        if (p->id[k] >= 0 && p->up[k] == UP_NONE) {
            p->up[k] = UP_ON;
            p->hp[k] *= 2;
            p->cost[k] *= 2;
            p->power[k] *= 2;
        }
    }
    DuelStatusUpdate();
}

void DuelPartnersPowerDown(s32 player)
{
    MP3DUELPARTNERS *p = &DP(player)->p;
    s32 k;

    for (k = 0; k < 2; k++) {
        if (p->id[k] >= 0 && p->up[k] == UP_ON) {
            p->up[k] = UP_NONE;
            p->hp[k] = (p->hp[k] + 1) / 2;
            p->cost[k] /= 2;
            p->power[k] /= 2;
        }
    }
    DuelStatusUpdate();
}

s32 DuelSalary(s32 player)
{
    MP3DUELPARTNERS *p = &DP(player)->p;
    s32 n = 0;

    if (p->id[0] >= 0) {
        n = p->cost[0];
    }
    if (p->id[1] >= 0) {
        n += p->cost[1];
    }
    return n;
}

BOOL DuelHasPartner(s32 player, s32 id)
{
    return DP(player)->p.id[0] == id || DP(player)->p.id[1] == id;
}

void DuelPartnerResetAll(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        DP(i)->p.id[0] = DP(i)->p.id[1] = -1;
        DuelPartnerRemove(i, 0);
        DuelPartnerRemove(i, 1);
    }
}

/* ---- battle ------------------------------------------------------------------------------------- */

#define DMG_MISS 0x12C
#define DMG_CHOMP1 0xC8
#define DMG_CHOMP2 0xC9
#define DMG_CHOMP4 0xCA
#define DMG_THWOMP 100

/* func_800F8EB8: attacker's damage against the target partner (-1 none); counter = what a Boo sends back */
static void Damage(s32 attacker, s32 target, s32 *dmg, s32 *counter)
{
    *counter = 0;
    switch (attacker) {
        case P_BOBOMB:
            *dmg = -*dmg;
            break;
        case P_THWOMP:
            *dmg = (target != -1) ? DMG_THWOMP : 0;
            break;
        case P_BBOWSER:
            if (DuelRand(100) < 40) {
                *dmg *= 3;
            } else {
                *dmg = 0;
            }
            break;
        case P_CHOMP:
            *dmg = (*dmg == 4) ? DMG_CHOMP4 : (*dmg == 2) ? DMG_CHOMP2 : DMG_CHOMP1;
            break;
    }
    if (*dmg > 0 && (*dmg < DMG_CHOMP1 || *dmg >= DMG_CHOMP4) && *dmg != DMG_CHOMP4 && target != -1) {
        if (DuelRand(10) == 0) {
            *dmg = DMG_MISS;
        }
    }
    if (target == P_BOO) {
        if (*dmg == DMG_CHOMP1) {
            *counter = 1;
        } else if (*dmg == DMG_CHOMP2) {
            *counter = 2;
        } else if (*dmg == DMG_CHOMP4) {
            *counter = 4;
        } else if (*dmg > 0 && *dmg != DMG_THWOMP && *dmg != DMG_MISS) {
            *counter = *dmg;
        }
    } else if (target == -1) {
        if (*dmg > 0 && (*dmg < DMG_CHOMP1 || *dmg >= DMG_CHOMP4) && *dmg != DMG_CHOMP4) {
            *dmg = -*dmg;
        }
    }
    if (*counter > 0 && (*counter < DMG_CHOMP1 || *counter >= DMG_CHOMP4) && *counter != DMG_CHOMP4 && DuelRand(10) == 0) {
        *counter = DMG_MISS;
    }
}

static void HitShow(s32 player, s32 slot, s32 amount)
{
    Vec pos;

    if (slot >= 0 && DuelPartnerMdl(player, slot) >= 0) {
        DuelPartnerPosGet(player, slot, &pos);
        DuelPartnerMot(player, slot, 3, FALSE);
    } else {
        DuelPlayerPosGet(player, &pos);
        DuelPlayerMot(player, DUEL_MOT_LOSE, FALSE);
    }
    CharEffectHitCreate(1, &pos, NULL);
    DuelFX(0x1CC, 0x316);
    DuelViewQuake(10, 8.0f);
    HuPrcSleep(20);
    DuelStatusUpdate();
}

/* the attack: the partner runs to its target and plays its attack motion */
static void AttackShow(s32 me, s32 slot, s32 opp, s32 tslot)
{
    Vec from, to;

    if (DuelPartnerMdl(me, slot) < 0) {
        return;
    }
    DuelPartnerPosGet(me, slot, &from);
    if (tslot >= 0 && DuelPartnerMdl(opp, tslot) >= 0) {
        DuelPartnerPosGet(opp, tslot, &to);
    } else {
        DuelPlayerPosGet(opp, &to);
    }
    DuelViewTarget(&to);
    DuelPartnerFace(me, slot, &to);
    DuelPartnerMot(me, slot, 4, FALSE);
    {
        Vec mid;
        s32 t;

        for (t = 1; t <= 20; t++) {
            mid.x = from.x + (to.x - from.x) * t / 24.0f;
            mid.z = from.z + (to.z - from.z) * t / 24.0f;
            mid.y = from.y + sinf(t * M_PI / 20.0f) * 80.0f;
            DuelPartnerPosSet(me, slot, &mid);
            HuPrcVSleep();
        }
    }
    HuPrcSleep(10);
    DuelPartnerPosSet(me, slot, &from);
    DuelPartnerMot(me, slot, 0, TRUE);
}

/* one side's damage: dmg on the target partner (tslot, -1 none), overflow to the player */
static void DamageApply(s32 opp, s32 tslot, s32 second, s32 dmg)
{
    MP3DUELPLAYER *o = DP(opp);
    s32 guard = 0;

    while (dmg != 0 && o->star > 0 && guard++ < 4) {
        if (dmg == DMG_MISS) {
            DuelSay(-1, "It missed!");
            return;
        }
        if (dmg == DMG_CHOMP1 || dmg == DMG_CHOMP2 || dmg == DMG_CHOMP4) {
            s32 n = (dmg == DMG_CHOMP1) ? 1 : (dmg == DMG_CHOMP2) ? 2 : 4;

            DuelHeartAdd(opp, -n);
            if (tslot >= 0) {
                o->p.hp[tslot] -= n;
                if (o->p.hp[tslot] < 0) {
                    o->p.hp[tslot] = 0;
                }
            }
            if (second >= 0) {
                o->p.hp[second] -= n;
                if (o->p.hp[second] < 0) {
                    o->p.hp[second] = 0;
                }
            }
            HitShow(opp, tslot, n);
            return;
        }
        if (dmg < 0) {
            DuelHeartAdd(opp, dmg);
            HitShow(opp, -1, -dmg);
            return;
        }
        if (tslot < 0) {
            return;
        }
        /* a partner takes it; what is more than its stamina goes on to the player (not Thwomp's) */
        o->p.hp[tslot] -= dmg;
        HitShow(opp, tslot, dmg);
        if (o->p.hp[tslot] < 0) {
            dmg = (dmg == DMG_THWOMP) ? 0 : o->p.hp[tslot];
            o->p.hp[tslot] = 0;
        } else {
            dmg = 0;
        }
    }
}

static void PartnerGone(s32 player, s32 slot)
{
    MP3DUELPLAYER *p = DP(player);

    if (p->p.id[slot] >= 0 && p->p.hp[slot] <= 0) {
        p->p.id[slot] = -1;
        p->p.hp[slot] = 0;
        DuelPartnerRemove(player, slot);
        DuelFX(0x1CB, 0x363);
        DuelPartnersRefresh(player);
    }
}

/* func_800F924C: kind 0 my front vs opponent's back (catching up), 1 my back vs front, 2 back vs back,
   3 front vs front (head on). Mr. Blizzard hits the farthest */
void DuelBattle(s32 kind)
{
    s32 me = DCUR(), opp = DOPP();
    MP3DUELPLAYER *m = DP(me), *o = DP(opp);
    s32 slot, tslot, second, att, target, dmg, counter;

    slot = (kind == 0 || kind == 3) ? 0 : 1;
    if (m->p.id[slot] == P_BLIZZARD) {
        static const s8 far[4] = { 3, 2, 1, 0 };

        kind = far[kind];
        slot = (kind == 0 || kind == 3) ? 0 : 1;
    }
    tslot = (kind == 0 || kind == 2) ? 1 : 0;
    second = tslot ^ 1;
    att = m->p.id[slot];
    if (att < 0) {
        DuelViewZoomMot(1.0f);
        DuelMesId(me, 0x1E00, NULL, NULL);
        DuelViewZoomMot(1.7f);
        return;
    }
    DuelSeqPlay(0x17, 0x2E);
    DuelViewZoomMot(3.0f);
    target = o->p.id[tslot];
    dmg = m->p.power[slot];
    Damage(att, target, &dmg, &counter);
    AttackShow(me, slot, opp, (target >= 0) ? tslot : -1);
    DamageApply(opp, (target >= 0) ? tslot : -1, (o->p.id[second] >= 0) ? second : -1, dmg);
    if (att == P_BOBOMB) {
        m->p.hp[slot] = 0; /* PartnersBaseStats func3: Bob-omb blows up */
    }
    if (counter != 0 && o->star > 0 && m->star > 0) {
        /* Boo sends it back to the attacker */
        AttackShow(opp, tslot, me, slot);
        DamageApply(me, slot, -1, counter);
    }
    PartnerGone(me, slot);
    PartnerGone(opp, tslot);
    PartnerGone(opp, second);
    DuelStatusUpdate();
    DuelSeqPlay(0x1E, 0x0D);
    DuelViewFocusPlayer(me);
    DuelViewZoomMot(1.7f);
}

/* ---- the lap (func_80110068): 10 coins from the Millennium Star, then a new partner -------------------- */

/* where a COM puts its new partner (0 front, 1 behind): func_8010EC78 with a partner already (1F03) */
static s32 ComSlotSwap(s32 player)
{
    static const s8 behind[MP3DUEL_PARTNERS] = { 40, 90, 30, 50, 90, 10, 80, 15, 60, 80, 70, 90 };
    MP3DUELPLAYER *p = DP(player);

    if (p->p.id[1] < 0 || p->p.id[0] < 0) {
        return (p->p.id[1] < 0) ? 1 : 0;
    }
    return (behind[p->p.id[0]] >= DuelRand(100)) ? 1 : 0;
}

/* ... and func_8010EB88 / func_8010ED20 with none (1F05): few hearts left, the opponent within reach on its own
   way home, what the partner is good at */
static s32 ComSlotNew(s32 player, s32 id)
{
    static const s8 behind[MP3DUEL_PARTNERS] = { 70, 10, 50, 20, 30, 90, 10, 10, 20, 80, 60, 30 };
    MP3DUELPLAYER *o = DP(player ^ 1);
    s32 pct = (MP3DUEL_HEARTS - DP(player)->star) * 10;

    if (duelWalkNum < 4 && o->clink == player) {
        s32 d = o->cidx - 8;

        if (d == duelWalkNum) {
            pct = 0;
        }
        if (d < duelWalkNum) {
            pct += 20;
        }
    }
    return (pct >= DuelRand(100) || behind[id] >= DuelRand(100)) ? 1 : 0;
}

void DuelLap(s32 player)
{
    MP3DUELPLAYER *p = DP(player);
    s32 slot, id, c;
    BOOL lucky;

    DuelViewFocusPlayer(player);
    DuelViewZoomMot(2.0f);
    if ((p->p.id[0] >= 0 && p->p.up[0] == UP_ON) || (p->p.id[1] >= 0 && p->p.up[1] == UP_ON)) {
        DuelMesId(player, 0x1F00, NULL, NULL);
        DuelPartnersPowerDown(player);
    }
    DuelFX(0x159, 0x307);
    DuelMesId(player, 0x1F01, NULL, NULL);
    DuelPlayerWin(player);
    DuelCoinAdd(player, 10);
    p->roulette++;
    lucky = (p->roulette % 3) == 0;
    if (p->p.id[0] < 0 && p->p.id[1] < 0) {
        DuelMesId(player, 0x1F04, NULL, NULL);
        id = DuelPartnerRoulette(player, lucky);
        while (TRUE) {
            c = DuelChoiceId(player, 0x1F05, DuelIsCom(player) ? ComSlotNew(player, id) : 0, NULL, NULL);
            if (c == 2) {
                DuelViewMap(player);
                continue;
            }
            if (c == 3) {
                DuelPartnerView(player);
                continue;
            }
            break;
        }
        slot = (c == 1) ? 1 : 0;
    } else {
        DuelMesId(player, 0x1F02, NULL, NULL);
        while (TRUE) {
            c = DuelChoiceId(player, 0x1F03, DuelIsCom(player) ? ComSlotSwap(player) : 0, NULL, NULL);
            if (c == 2) {
                DuelViewMap(player);
                continue;
            }
            if (c == 3) {
                DuelPartnerView(player);
                continue;
            }
            break;
        }
        slot = (c == 1) ? 1 : 0;
        if (p->p.id[slot] >= 0) {
            DuelWinClose();
            DuelBoothLeave(player, slot);
        }
        id = DuelPartnerRoulette(player, lucky);
    }
    DuelWinClose();
    DuelBoothJoin(player, slot);
    DuelPartnerNew(player, slot, id);
    DuelPartnersRefresh(player);
    DuelStatusUpdate();
    if (p->p.id[0] == p->p.id[1]) {
        /* the same partner front and back: Whomp / Thwomp (no attack) work for less, the others hit harder */
        static char nm[48];

        nm[0] = 0;
        DuelCatRaw(nm, DuelPartnerNameGet(p->p.id[0]));
        if (p->p.id[0] == P_WHOMP || p->p.id[0] == P_THWOMP) {
            DuelMesId(player, 0x1F09, nm, NULL);
            p->p.cost[0]--;
            p->p.cost[1]--;
        } else {
            DuelMesId(player, 0x1F08, nm, NULL);
            p->p.power[0]++;
            p->p.power[1]++;
        }
        DuelFX(0x205, 0x360);
        DuelFlagSet(COMBO_FLAG(player), TRUE);
        DuelStatusUpdate();
    }
    DuelMesId(player, 0x1F06, NULL, NULL);
    DuelViewZoomMot(1.7f);
}

/* View Partners: the twelve partners' ratings (4F00-4F0B) */
void DuelPartnerView(s32 player)
{
    s32 i = 0;

    while (TRUE) {
        static char buf[400];

        buf[0] = 0;
        DuelCatRaw(buf, DuelMesGet(0x4F00 + i));
        DuelCat(buf, "\n\x0F""Next \x0F""Back");
        if (DuelChoiceText(player, buf, 1, NULL, NULL) != 0) {
            return;
        }
        i = (i + 1) % MP3DUEL_PARTNERS;
    }
}

/* ---- the turn start (func_80110C3C) ------------------------------------------------------------------- */

void DuelTurnStart(void)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s32 sal;

    if (DuelHasPartner(cur, P_SNIFIT) && DuelRand(100) < 34) {
        s32 n = DuelRand(3) + 2;
        s32 slot = (p->p.id[1] == P_SNIFIT) ? 1 : 0;
        static char num[8];

        DuelViewZoomMot(2.0f);
        DuelPartnerMot(cur, slot, 4, FALSE);
        HuPrcSleep(30);
        DuelCoinAdd(cur, n);
        num[0] = 0;
        DuelCatNum(num, n);
        DuelMesId(cur, 0x4F0C, num, NULL);
        DuelPartnerMot(cur, slot, 0, TRUE);
    }
    if (DW->turn != 1) {
        sal = DuelSalary(cur);
        if (p->coin < sal) {
            DuelCoinAdd(cur, -p->coin);
            HuPrcSleep(30);
            DuelFX(0x1CB, 0x363);
            DuelPartnerRemove(cur, 0);
            DuelPartnerRemove(cur, 1);
            DuelPartnersRefresh(cur);
            DuelMesId(cur, 0x1E01, NULL, NULL);
        } else if (sal != 0) {
            DuelCoinAdd(cur, -sal);
            HuPrcSleep(30);
        }
    }
    DuelStatusUpdate();
}

/* ---- the space effects ------------------------------------------------------------------------------- */

/* func_800FD498: what a Basic Space gives / takes by turn (MP3 2512: 3 / 5 / 8 / 10) */
s32 DuelBasicCoins(void)
{
    if (DW->turn <= 5) {
        return 3;
    }
    if (DW->turn <= 10) {
        return 5;
    }
    if (DW->turn <= 15) {
        return 8;
    }
    return 10;
}

/* Power Up Space (func_800FD6F4 case 10) */
void DuelPowerUpSpace(s32 player)
{
    MP3DUELPLAYER *p = DP(player);

    if (p->p.id[0] < 0 && p->p.id[1] < 0) {
        DuelMesId(player, 0x1F1E, NULL, NULL);
        return;
    }
    if ((p->p.id[0] >= 0 && p->p.up[0] == UP_ON) || (p->p.id[1] >= 0 && p->p.up[1] == UP_ON)) {
        DuelMesId(player, 0x1F1F, NULL, NULL);
        return;
    }
    DuelFX(0x159, 0x307);
    DuelMesId(player, 0x1F1D, NULL, NULL);
    DuelFX(0x1FA, 0x312);
    DuelPartnersPowerUp(player);
    {
        s32 k;

        for (k = 0; k < 2; k++) {
            if (DuelPartnerMdl(player, k) >= 0) {
                Vec pos;

                DuelPartnerPosGet(player, k, &pos);
                CharEffectCoinGlowCreate(1, &pos);
                DuelPartnerMot(player, k, 2, FALSE);
            }
        }
    }
    HuPrcSleep(40);
    DuelPartnersRefresh(player);
}

/* Game Guy Space (case 3): every coin is the bet. MP3's COM odds per 1000 decide the prize multiplier
   (< 500 x0, < 870 x2, < 950 x4, < 985 x8, < 995 x16, < 999 x32, else x64) */
void DuelGameGuySpace(s32 player)
{
    MP3DUELPLAYER *p = DP(player);
    s32 r, win;
    static char num[8];

    if (p->coin == 0) {
        DuelMesId(player, 0x2F01, NULL, NULL);
        return;
    }
    DuelFX(0x2A1, 0x34A);
    DuelMesId(player, 0x2F00, NULL, NULL);
    p->gameCoin = p->coin;
    DuelCoinAdd(player, -p->coin);
    HuPrcSleep(30);
    DuelMesId(player, 0x2F02, NULL, NULL);
    if (!DuelIsCom(player)) {
        p->bonusCoin = DuelGameGuyPlay(player);
    } else {
        /* a COM's game is not shown: its odds as a player who picks at random */
        r = DuelRand(1000);
        p->bonusCoin = (r < 500) ? 0 : (r < 870) ? 2 : (r < 950) ? 4 : (r < 985) ? 8 : (r < 995) ? 16 : (r < 999) ? 32 : 64;
        WipeColorSet(0, 0, 0);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 16);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
        HuPrcSleep(20);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 16);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
    }
    win = p->gameCoin * p->bonusCoin;
    if (win > 999) {
        win = 999;
    }
    if (win != 0) {
        num[0] = 0;
        DuelCatNum(num, win);
        DuelMesId(player, 0x2F03, num, NULL);
        DuelCoinAdd(player, win);
        DuelPlayerWin(player);
    } else {
        DuelMesId(player, 0x2F04, NULL, NULL);
        DuelPlayerLose(player);
    }
    p->gameCoin = p->bonusCoin = 0;
}
