/* Mario Party 5 capsules: the computer players (Kyle 2026-12-16), see include/game/board/item5.h.
 * capsule.c MBComCapsuleSelGet (which capsule to use at the Dice Block), MBCapsulePosAutoSelCheck (on oneself or
 * thrown) and CapsuleComUseCheck, with MP5's capsuleComData table (code1 / code2 per character, forced reject,
 * minimum coins) as it is. MP4 characters read MP5's column of the same character (Donkey Kong reads Mario's,
 * the guests Koopa Kid's). */
#include "game/board/item5.h"
#include "game/board/orb.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/com_path.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/flag.h"

/* capsuleComData[capsule].charData[MP5 character 0-9]: code1 = how much it wants to use it ('A' 50, 'B' 30,
   'C' 10, 'D' 20 or 50 when a rival is near the Star, other = 5 or 30 when full), code2 = on itself ('a' 90 %,
   'b' 50 %, 'c' 25 %, 'd' never) */
static const char item5ComCode1[ITEM5_MAX][11] = {
    "AABADACABC",
    "AABACACABC",
    "BDCBACACCB",
    "DDCABCBDAD",
    "AABABCBBAC",
    "AACBACCCCC",
    "ABBABACDCB",
    "EEEEEEEEEE",
    "EEEEEEEEEE",
    "EEEEEEEEEE",
    "CABCABBBBB",
    "ACABACBAAB",
    "CBAAABCBAA",
    "CBABCBADBC",
    "BCCBBCACBA",
    "CBABCCABAB",
    "CCBCBBCCBC",
    "BCABCBBCAB",
    "EEEEEEEEEE",
    "EEEEEEEEEE",
    "BCCBCAACAB",
    "CCBCBABCCB",
    "BCBCCBBBBA",
    "BCCCAACCBA",
    "CBBBABBAAA",
    "CBBBAABACA",
    "EEEEEEEEEE",
    "EEEEEEEEEE",
    "EEEEEEEEEE",
    "EEEEEEEEEE",
    "DDDACBADAB",
    "ABCBACADBA",
    "BAABBABACB",
    "EEEEEEEEEE",
    "EEEEEEEEEE",
    "BBAABBABCC",
    "EEEEEEEEEE",
    "EEEEEEEEEE",
    "EEEEEEEEEE"
};
static const char item5ComCode2[ITEM5_MAX][11] = {
    "aabacacaab",
    "aabbbabaca",
    "dddccccdcc",
    "aaaaabaaab",
    "aadaabbccb",
    "bbcaccbccc",
    "baababaaba",
    "dddddddddd",
    "dddddddddd",
    "dddddddddd",
    "dddddddddd",
    "baadbbcaac",
    "caacabcaca",
    "ccabcbaacc",
    "bacbabacca",
    "bcabcbaaac",
    "dddddddddd",
    "cbccccbccc",
    "dddddddddd",
    "dddddddddd",
    "cacbbaacab",
    "dddddddddd",
    "dddddddddd",
    "dcdbaaadab",
    "cbbcbcacbb",
    "ccbbaabcba",
    "dddddddddd",
    "dddddddddd",
    "dddddddddd",
    "dddddddddd",
    "aaacbdaaab",
    "accbacaacc",
    "cbbcacbbcb",
    "dddddddddd",
    "dddddddddd",
    "ccabbcbaaa",
    "dddddddddd",
    "dddddddddd",
    "dddddddddd"
};
static const s16 item5ComReject[ITEM5_MAX] = { 0, 0, 0, 128, 0, 0, 134, 0, 0, 0, 0, 0, 0, 0, 0, 132, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; /* forceRejectF bit per character */
static const s8 item5ComMinCoin[ITEM5_MAX] = { 0, 0, 0, 30, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, -10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* MP4 character -> MP5 column (Mario Luigi Peach Yoshi Wario Daisy Waluigi Toad Boo KoopaKid) */
static s32 Item5ComChar(s32 player)
{
    static const s8 tbl[8] = { 0, 1, 2, 3, 4, 0, 5, 6 };
    s32 c = GWPlayer[player].character;

    return (c >= 0 && c < 8) ? tbl[c] : 9;
}

/* ---- the spaces a capsule can go on (capsule.c CapsuleMasuListGet: blue/red spaces up to 10 ahead) ------ */

#define ITEM5_COM_SPACE_MAX 64

static s32 item5ComList[ITEM5_COM_SPACE_MAX];
static s32 item5ComListNum;

static void Item5ComWalk(s32 space, s32 left, s32 depth)
{
    BoardSpace *sp = BoardSpaceGet(0, space);
    s32 next;
    s32 type;
    s32 i;
    s32 k;

    if (sp == NULL || depth > 40) {
        return;
    }
    for (i = 0; i < sp->link_cnt && i < BOARD_SPACE_LINKMAX; i++) {
        next = sp->link[i];
        if (next <= 0 || BoardSpaceGet(0, next) == NULL) {
            continue;
        }
        type = BoardSpaceTypeGet(0, next);
        if (type == 1 || type == 2) {
            for (k = 0; k < item5ComListNum; k++) {
                if (item5ComList[k] == next) {
                    break;
                }
            }
            if (k >= item5ComListNum && item5ComListNum < ITEM5_COM_SPACE_MAX) {
                item5ComList[item5ComListNum++] = next;
            }
        }
        if (type == 0 || type == 8 || type == 10) {
            Item5ComWalk(next, left, depth + 1); /* path spaces and the Star don't count */
        }
        else if (left > 1) {
            Item5ComWalk(next, left - 1, depth + 1);
        }
    }
}

static s32 Item5ComListGet(s32 player)
{
    item5ComListNum = 0;
    Item5ComWalk(GWPlayer[player].space_curr, 10, 0);
    return item5ComListNum;
}

/* CapsuleComUseCheck */
static BOOL Item5ComUseCheck(s32 player, s32 capsule)
{
    const ITEM5DATA *data = Item5DataGet(capsule);
    s32 chr = Item5ComChar(player);
    s32 coins = BoardPlayerCoinsGet(player);
    s32 min = item5ComMinCoin[capsule];
    BOOL valid = FALSE;

    if (data == NULL || data->cost < 0) {
        return FALSE;
    }
    if (coins < data->cost) {
        return FALSE;
    }
    if (capsule != ITEM5_KURIBO && coins < data->cost + 10) {
        return FALSE;
    }
    if (capsule == ITEM5_BANK && Item5BankGet() <= 5) {
        return FALSE;
    }
    if (item5ComCode2[capsule][chr] == 'd') {
        return FALSE;
    }
    if (min > 0 && coins >= min) {
        valid = TRUE; /* (MP5's negative minimum is never reached: its test sits inside min > 0) */
    }
    if ((item5ComReject[capsule] & (1 << chr)) && !valid) {
        return FALSE;
    }
    return TRUE;
}

/* MBCapsulePosAutoSelCheck: TRUE = use it on oneself */
static BOOL Item5ComSelf(s32 player, s32 capsule)
{
    s32 chr = Item5ComChar(player);
    float r;

    if (!Item5ComUseCheck(player, capsule)) {
        return FALSE;
    }
    if (Item5ComListGet(player) <= 0) {
        return TRUE;
    }
    r = BoardRandFloat();
    switch (item5ComCode2[capsule][chr]) {
        case 'a':
            return r < 0.9f;
        case 'b':
            return r < 0.5f;
        case 'c':
            return r < 0.25f;
    }
    return FALSE;
}

/* the space a CPU sends the capsule to: its own (= use it), else a random blue/red space ahead with no capsule
   on it yet (any if all have one); -1 = keep it */
s32 Item5ComPosGet(s32 player, s32 capsule)
{
    s32 free[ITEM5_COM_SPACE_MAX];
    s32 n = 0;
    s32 num;
    s32 i;

    if (Item5ComSelf(player, capsule)) {
        return GWPlayer[player].space_curr;
    }
    num = Item5ComListGet(player);
    for (i = 0; i < num; i++) {
        if (item5ComList[i] != GWPlayer[player].space_curr && OrbMasuGet(item5ComList[i]) == ORB_NONE) {
            free[n++] = item5ComList[i];
        }
    }
    if (n == 0) {
        for (i = 0; i < num; i++) {
            if (item5ComList[i] != GWPlayer[player].space_curr) {
                free[n++] = item5ComList[i];
            }
        }
    }
    if (n == 0) {
        return -1;
    }
    return free[BoardRandMod(n)];
}

/* code1 weight */
static s32 Item5ComWeight(s32 player, s32 capsule, s32 held)
{
    s32 chr = Item5ComChar(player);
    s32 star = BoardSpaceStarGetCurr();
    s32 len;
    s32 i;

    switch (item5ComCode1[capsule][chr]) {
        case 'A':
            return 50;
        case 'B':
            return 30;
        case 'C':
            return 10;
        case 'D':
            /* a rival within 10 spaces of the Star: hurry (MBMasuPathTypeLenGet; here: on the Star's way) */
            for (i = 0; i < 4; i++) {
                if (i == player || (GWTeamGet() && GWPlayerTeamGet(i) == GWPlayerTeamGet(player))) {
                    continue;
                }
                len = (star > 0) ? BoardComPathLenGet(GWPlayer[i].space_curr, star) : -1;
                if (len >= 0 && len <= 10) {
                    return 50;
                }
            }
            return 20;
    }
    return (held >= ORB_HOLD_MAX) ? 30 : 5;
}

/* MBComCapsuleSelGet: "none" weighs 30, each capsule held its code1 weight; the item value or -1 */
s32 Item5ComUseGet(s32 player)
{
    s32 slot[ORB_HOLD_MAX + 1];
    s32 caps[ORB_HOLD_MAX + 1];
    s32 acc[ORB_HOLD_MAX + 1];
    s32 n = 1;
    s32 total = 30;
    s32 held = OrbCount(player);
    s32 capsule;
    s32 pick;
    s32 i;

    if (held <= 0) {
        return -1;
    }
    caps[0] = ORB_NONE;
    slot[0] = -1;
    acc[0] = total;
    for (i = 0; i < ORB_HOLD_MAX; i++) {
        capsule = OrbGetSlot(player, i);
        if (capsule == ORB_NONE || Item5DataGet(capsule) == NULL) {
            continue;
        }
        total += Item5ComWeight(player, capsule, held);
        caps[n] = capsule;
        slot[n] = i;
        acc[n] = total;
        n++;
    }
    pick = BoardRandMod(total);
    for (i = 0; i < n; i++) {
        if (pick < acc[i]) {
            break;
        }
    }
    if (i >= n || caps[i] == ORB_NONE) {
        return -1;
    }
    if (Item5ComListGet(player) <= 0 && !Item5ComUseCheck(player, caps[i])) {
        return -1;
    }
    return GWPlayer[player].items[slot[i]];
}

/* how much a CPU wants a capsule in a shop list: its code1 weight */
s32 Item5ComValue(s32 player, s32 capsule)
{
    const ITEM5DATA *data = Item5DataGet(capsule);

    if (data == NULL || data->cls == 'Z') {
        return 0;
    }
    return Item5ComWeight(player, capsule, OrbCount(player));
}

/* a shop list under MP5 capsules with Item Style Shop: different capsules drawn like the Capsule Machine */
s32 Item5StockGet(s32 player, s32 *out, s32 max)
{
    s32 n = 0;
    s32 tries;
    s32 capsule;
    s32 i;

    for (tries = 0; tries < 64 && n < max; tries++) {
        capsule = Item5ForPlayer(player);
        if (capsule == ITEM5_KOOPA || Item5DataGet(capsule) == NULL) {
            continue;
        }
        for (i = 0; i < n; i++) {
            if (out[i] == capsule) {
                break;
            }
        }
        if (i >= n) {
            out[n++] = capsule;
        }
    }
    return n;
}
