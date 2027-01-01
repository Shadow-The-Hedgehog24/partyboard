/* Mario Party 5 capsules: what each capsule does (Kyle 2026-12-16), see include/game/board/item5.h.
 *
 * Rules 1:1 from the MP5 decomp (src/game/board/capmain.c MBCapsule*Exec), words from MP5's English text
 * (messdata_eng.bin banks 52-57, read from Kyle's disc). The scenes are MP4's own board pieces (windows, coin
 * counting, the star scene, MP4's Bowser space, the MP7 duel games) instead of MP5's capsule characters; the
 * roulettes pick at random with no wheel. MBCapsuleExec runs a capsule for the player who used it on
 * themselves, landed on it or (Bob-omb, Koopa Bank) passed it: in every case the effect is that player's.
 * Item5Exec returns FALSE when the player was moved (MP5 capsuleFlags.moveF: the space's own event is skipped). */
#include "game/board/item5.h"
#include "game/board/item2.h"
#include "game/board/orb.h"
#include "game/audio.h"
#include "game/board/com.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/window.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/objsub.h"
#include "game/wipe.h"
#include "dolphin/os.h"

#define ITEM5_BLUE 1
#define ITEM5_RED 2
#define ITEM5_BOWSER 3
#define ITEM5_STAR 8

static s32 item5Space = -1;  /* the capsule's space (-1 = used on oneself) */
static BOOL item5Moved;      /* capsuleFlags.moveF */
static char item5UseText[512];
static char item5NumText[3][12];

/* the Duel Capsule's stakes, kept over the minigame (main.dol stays loaded) */
static s8 item5DuelOn;
static s8 item5DuelResume;  /* used on oneself before the roll: the turn goes on */
static s16 item5DuelCoins[2];
static s8 item5DuelStars[2];

void Item5ExecSpaceSet(s32 space)
{
    item5Space = space;
}

/* ---- words ---------------------------------------------------------------------------------------- */

static u32 U5Num(s32 slot, s32 value)
{
    item5NumText[slot][0] = 0;
    OrbTextNumCat(item5NumText[slot], sizeof(item5NumText[0]), value);
    return PPC_MES_PTR(item5NumText[slot]);
}

static u32 U5Name(s32 player)
{
    return (u32)GWPlayer[player & 3].character;
}

static void U5Say3(const char *text, u32 i0, u32 i1, u32 i2)
{
    item5UseText[0] = 0;
    OrbTextCat(item5UseText, sizeof(item5UseText), text);
    OrbTextCat(item5UseText, sizeof(item5UseText), "\xFF");
    BoardWinCreate(2, (uintptr_t)item5UseText, -1);
    if (i0 != ITEM5_NOINS) {
        BoardWinInsertMesSet(i0, 0);
    }
    if (i1 != ITEM5_NOINS) {
        BoardWinInsertMesSet(i1, 1);
    }
    if (i2 != ITEM5_NOINS) {
        BoardWinInsertMesSet(i2, 2);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static void U5Say(const char *text)
{
    U5Say3(text, ITEM5_NOINS, ITEM5_NOINS, ITEM5_NOINS);
}

/* a choice window: rows set off with 0x0F, inserts 0-2, 'off' = rows that can't be picked (bits) */
static s32 U5Choice(const char *text, const u32 *ins, s32 insNum, s32 player, s32 comRow, u32 off)
{
    s32 i;

    item5UseText[0] = 0;
    OrbTextCat(item5UseText, sizeof(item5UseText), text);
    BoardWinCreateChoice(2, (uintptr_t)item5UseText, -1, (comRow >= 0 && GWPlayer[player].com) ? comRow : 0);
    for (i = 0; i < insNum; i++) {
        BoardWinInsertMesSet(ins[i], i);
    }
    for (i = 0; i < 8; i++) {
        if (off & (1 << i)) {
            BoardWinChoiceDisable(i);
        }
    }
    if (GWPlayer[player].com) {
        BoardComKeySetUp();
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    return BoardWinChoiceGet();
}

/* ---- helpers -------------------------------------------------------------------------------------- */

static BOOL U5SameTeam(s32 a, s32 b)
{
    return GWTeamGet() && a != b && GWPlayerTeamGet(a) == GWPlayerTeamGet(b);
}

/* the others, in player order (MP5 lists the three others); returns how many */
static s32 U5Others(s32 player, s32 *list)
{
    s32 n = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != player) {
            list[n++] = i;
        }
    }
    return n;
}

#define U5NEED_NONE 0
#define U5NEED_COIN 1
#define U5NEED_STAR 2
#define U5NEED_CAPSULE 3

static BOOL U5Has(s32 p, s32 need)
{
    switch (need) {
        case U5NEED_COIN:
            return BoardPlayerCoinsGet(p) > 0;
        case U5NEED_STAR:
            return GWStarsGet(p) > 0;
        case U5NEED_CAPSULE:
            return OrbCount(p) > 0;
    }
    return TRUE;
}

/* MBCapsulePlayerRandGet / MBRouletteCreate: a random rival (not a team mate), one with something to take
   first; -1 if there is nobody */
static s32 U5RandomRival(s32 player, s32 need)
{
    s32 list[4];
    s32 n = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != player && !U5SameTeam(player, i) && U5Has(i, need)) {
            list[n++] = i;
        }
    }
    if (n == 0 && need != U5NEED_NONE) {
        return U5RandomRival(player, U5NEED_NONE);
    }
    if (n == 0) {
        return -1;
    }
    return list[BoardRandMod(n)];
}

/* Goomba, Magikoopa: MP5's wheel; in a team party there is no wheel, the first of the other team it is */
static s32 U5WheelRival(s32 player)
{
    s32 i;

    if (!GWTeamGet()) {
        return Item5WheelExec(player);
    }
    for (i = 0; i < 4; i++) {
        if (i != player && !U5SameTeam(player, i)) {
            return i;
        }
    }
    return -1;
}

static void U5CameraOn(s32 player)
{
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

/* coins from one to another (from -1 = out of nowhere, to -1 = gone), counted like MP4 */
void Item5CoinsMove(s32 from, s32 to, s32 coins)
{
    s32 i;

    if (from >= 0 && coins > BoardPlayerCoinsGet(from)) {
        coins = BoardPlayerCoinsGet(from);
    }
    for (i = 0; i < coins; i++) {
        if (from >= 0) {
            BoardPlayerCoinsAdd(from, -1);
        }
        if (to >= 0 && to < 4) {
            BoardPlayerCoinsAdd(to, 1);
        }
        HuAudFXPlay((to >= 0) ? 7 : 0xE);
        HuPrcSleep((coins >= 20) ? 1 : 3);
    }
    if (coins > 0) {
        HuAudFXPlay(0xF);
    }
}

static void U5StarsMove(s32 from, s32 to, s32 stars)
{
    if (from >= 0 && stars > GWStarsGet(from)) {
        stars = GWStarsGet(from);
    }
    if (stars <= 0) {
        return;
    }
    if (from >= 0) {
        BoardPlayerStarsAdd(from, -stars);
    }
    if (to >= 0) {
        BoardPlayerStarsAdd(to, stars);
    }
    HuAudFXPlay(8);
    HuPrcSleep(30);
}

/* the player is carried to a space (MP5's capsule characters carry them; here a fade) */
static void U5Teleport(s32 player, s32 space)
{
    Vec pos;

    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    BoardSpacePosGet(0, space, &pos);
    GWPlayer[player].space_prev = -1;
    GWPlayer[player].space_curr = space;
    BoardPlayerPosSetV(player, &pos);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    item5Moved = TRUE;
}

static void U5Swap(s32 a, s32 b)
{
    s32 sa = GWPlayer[a].space_curr;
    s32 sb = GWPlayer[b].space_curr;
    Vec pos;

    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    GWPlayer[a].space_prev = -1;
    GWPlayer[b].space_prev = -1;
    GWPlayer[a].space_curr = sb;
    GWPlayer[b].space_curr = sa;
    BoardSpacePosGet(0, sb, &pos);
    BoardPlayerPosSetV(a, &pos);
    BoardSpacePosGet(0, sa, &pos);
    BoardPlayerPosSetV(b, &pos);
    BoardCameraTargetPlayerSet(a);
    BoardCameraMotionWait();
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    item5Moved = TRUE;
}

/* a capsule picked for this player at random from the ones they hold, -1 if none */
static s32 U5RandomSlot(s32 p)
{
    s32 list[ORB_HOLD_MAX];
    s32 n = 0;
    s32 i;

    for (i = 0; i < ORB_HOLD_MAX; i++) {
        if (OrbGetSlot(p, i) != ORB_NONE) {
            list[n++] = i;
        }
    }
    return (n > 0) ? list[BoardRandMod(n)] : -1;
}

static void U5Hit(s32 player)
{
    omVibrate(player, 12, 4, 2);
    HuAudFXPlay(0x33F);
}

/* ---- the capsules --------------------------------------------------------------------------------- */

/* Warp Pipe (EX01 1/2/0): swap places with a rival from the roulette */
static void U5Dokan(s32 player)
{
    s32 rival;

    U5Say("Get ready to switch places\nwith another player!");
    rival = Item5WheelExec(player);
    if (rival < 0 || GWPlayer[rival].space_curr == GWPlayer[player].space_curr) {
        U5Say("Nothing happened...");
        return;
    }
    HuAudFXPlay(0x318);
    U5Swap(player, rival);
}

/* Klepto (EX01 4/5/3): carried to a rival's space */
static void U5Jango(s32 player)
{
    s32 rival;

    U5Say("Klepto's here to take you to an\nopponent's space.");
    rival = Item5WheelExec(player);
    if (rival < 0 || GWPlayer[rival].space_curr == GWPlayer[player].space_curr) {
        U5Say("Nothing happened...");
        return;
    }
    U5Teleport(player, GWPlayer[rival].space_curr);
}

/* Bubble (EX01 6): 10 spaces ahead along the first link (path and star spaces don't count), every capsule
   held is burned */
static void U5Boble(s32 player)
{
    s32 space = GWPlayer[player].space_curr;
    s32 dist = 10;
    s32 steps = 0;
    s32 next;
    s32 type;
    BoardSpace *sp;
    BOOL lost = OrbCount(player) > 0;

    while (dist > 0 && steps < 200) {
        sp = BoardSpaceGet(0, space);
        if (sp == NULL || sp->link_cnt == 0) {
            break;
        }
        next = sp->link[0];
        if (next <= 0 || BoardSpaceGet(0, next) == NULL || BoardSpaceGet(0, next)->link_cnt == 0) {
            break;
        }
        space = next;
        type = BoardSpaceTypeGet(0, space);
        if (type != 0 && type != ITEM5_STAR && type != 10) {
            dist--;
        }
        steps++;
    }
    if (steps > 0) {
        U5Teleport(player, space);
    }
    OrbRemoveAll(player);
    if (lost) {
        U5Hit(player);
        U5Say("You just got burned!");
    }
}

/* Wiggler (EX01 7-11): 20 coins for a star, then off to the Star */
static void U5Hanachan(s32 player)
{
    s32 star = BoardSpaceStarGetCurr();
    s32 row;

    row = U5Choice("Hi, I'm Wiggler!\nWould you like to trade \x1E\x05" "20 coins\x1E\x08\nfor a \x1E\x07star\x1E\x08?\n\x0FYes\n\x0FNo",
        NULL, 0, player, (BoardPlayerCoinsGet(player) >= 20) ? 0 : 1, 0);
    if (row != 0) {
        U5Say("OK! Good luck then!");
        return;
    }
    if (GWStarsGet(player) >= 999) {
        U5Say("Too bad, but you can't\nhold any more \x1E\x07stars\x1E\x08.\nSorry!");
        return;
    }
    if (BoardPlayerCoinsGet(player) < 20) {
        U5Say("Too bad, but you don't\nhave enough \x1E\x05" "coins\x1E\x08.\nSorry!");
        return;
    }
    if (star <= 0) {
        U5Say("Nothing happened...");
        return;
    }
    U5Say("Hee hee! Are you surprised?\nOK! Let's go!");
    U5Teleport(player, star);
    BoardStarExec(player, star); /* MP4's star scene: 20 coins for the Star */
}

/* Hammer Bro (EX02 0/1): 10 coins gone (5 outside a party) */
static void U5HammerBro(s32 player)
{
    s32 coins = 10;

    if (BoardPlayerCoinsGet(player) <= 0) {
        U5Say("You didn't have any \x1E\x05" "coins\x1E\x08,\nso none were taken.");
        return;
    }
    U5Hit(player);
    Item5CoinsMove(player, -1, coins);
    U5Say("The Hammer Bro took some of\nyour \x1E\x05" "coins\x1E\x08!");
}

/* Coin Block (EX02 2): 10 coins */
static void U5CoinBlock(s32 player)
{
    HuAudFXPlay(0x34A);
    U5Say("You found a Coin Block!");
    Item5CoinsMove(-1, player, 10);
}

/* Spiny (EX02 3/4): 10 coins from a rival from the roulette to you */
static void U5Togezo(s32 player)
{
    s32 rival;

    U5Say("Use the roulette wheel to select\nwhich opponent to attack!");
    rival = Item5WheelExec(player);
    if (rival < 0) {
        U5Say("Nothing happened...");
        return;
    }
    U5CameraOn(rival);
    U5Say3("Send Spiny into \x1E\x05\x1F\x01\x1E\x08!", U5Name(rival), ITEM5_NOINS, ITEM5_NOINS);
    U5Hit(rival);
    Item5CoinsMove(rival, player, 10);
    U5CameraOn(player);
}

/* Paratroopa (EX02 6-9): a weighted number (chanceTbl1 in the first half, chanceTbl2 later); every rival loses
   that many coins, gone */
static void U5Patapata(s32 player)
{
    static const s8 num[7] = { 1, 3, 5, 10, 15, 20, 25 };
    static const s8 tbl1[8] = { 10, 20, 30, 25, 10, 5, 0, 0 };
    static const s8 tbl2[8] = { 10, 10, 20, 20, 20, 15, 5, 0 };
    const s8 *tbl = ((s32)GWSystem.turn <= (s32)GWSystem.max_turn / 2) ? tbl1 : tbl2;
    s32 total = 0;
    s32 r;
    s32 coins = 1;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != player && !U5SameTeam(player, i)) {
            total += BoardPlayerCoinsGet(i);
        }
    }
    if (total <= 0) {
        U5Say("Determine the amount of \x1E\x05" "coins\x1E\x08\nthat everyone will lose...\nNow that I think about it,\n"
              "nobody has any \x1E\x05" "coins\x1E\x08!\nOh well, too bad.");
        return;
    }
    U5Say("Determine the amount of \x1E\x05" "coins\x1E\x08\nthat everyone will lose.");
    r = BoardRandMod(100);
    for (i = 0; i < 7; i++) {
        if (r < tbl[i]) {
            coins = num[i];
            break;
        }
        r -= tbl[i];
    }
    HuAudFXPlay(0x34A);
    U5Say3((coins == 1) ? "And so... \x1E\x05\x1F\x01 coin\x1E\x08\nare gone!" : "And so... \x1E\x05\x1F\x01 coins\x1E\x08\nare gone!",
        U5Num(0, coins), ITEM5_NOINS, ITEM5_NOINS);
    for (i = 0; i < 4; i++) {
        if (i == player || U5SameTeam(player, i) || BoardPlayerCoinsGet(i) <= 0) {
            continue;
        }
        U5Hit(i);
        Item5CoinsMove(i, -1, coins);
    }
    U5Say("Some \x1E\x05" "coins\x1E\x08 have been taken!");
}

/* Goomba (EX02 11-16): coins swapped with a rival from the roulette */
static void U5Kuribo(s32 player)
{
    s32 rival;
    s32 a;
    s32 b;

    U5Say("Hey! I'm Goomba!\nExchange \x1E\x05" "coins\x1E\x08 with who?");
    rival = U5WheelRival(player);
    if (rival < 0) {
        return;
    }
    a = BoardPlayerCoinsGet(player);
    b = BoardPlayerCoinsGet(rival);
    if (a <= 0 && b <= 0) {
        U5Say("Huh?\nNeither of you has \x1E\x05" "coins\x1E\x08.\nSo much for exchanging...");
        return;
    }
    U5Say3("Well then... I'll swap\n\x1E\x05\x1F\x01\x1E\x08's coins!", U5Name(rival), ITEM5_NOINS, ITEM5_NOINS);
    BoardPlayerCoinsSet(player, b);
    BoardPlayerCoinsSet(rival, a);
    HuAudFXPlay(0xF);
    HuPrcSleep(30);
    U5Say("Exchange complete!\nGood luck!");
}

/* Bob-omb: thrown it counts 3; each landing or pass takes one off, at 0 it blows: everyone on the space loses
   20 coins (gone). Used on oneself it blows at once (MBCapsuleBomheiExec) */
static void U5Bomhei(s32 player)
{
    s32 space = (item5Space > 0) ? item5Space : GWPlayer[player].space_curr;
    s32 num;
    s32 i;

    if (item5Space > 0) {
        num = OrbMasuOwnerGet(space);
        if (num < 0 || num > 3) {
            num = 3;
        }
        num--;
        if (num > 0) {
            OrbMasuSet(space, ITEM5_BOMHEI, num);
            HuAudFXPlay(0x34A);
            U5Say3((num == 1) ? "The Bob-omb counts down...\n\x1E\x05\x1F\x01\x1E\x08 more to go!"
                              : "The Bob-omb counts down...\n\x1E\x05\x1F\x01\x1E\x08 more to go!",
                U5Num(0, num), ITEM5_NOINS, ITEM5_NOINS);
            return;
        }
        OrbMasuClear(space);
    }
    HuAudFXPlay(0x2C1);
    omVibrate(player, 12, 12, 0);
    HuPrcSleep(30);
    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].space_curr != space || BoardPlayerCoinsGet(i) <= 0) {
            continue;
        }
        U5Hit(i);
        Item5CoinsMove(i, -1, 20);
    }
    U5Say("The Bob-omb exploded!");
}

/* Koopa Bank (EX02 17-22): passing pays 5 into the bank, landing (or using it) takes all of it */
static void U5Bank(s32 player, BOOL passing)
{
    s32 bank = Item5BankGet();

    if (passing) {
        if (BoardPlayerCoinsGet(player) <= 0) {
            U5Say("It's the Koopa Bank.\nPlease pay \x1E\x05" "5 coins\x1E\x08.");
            U5Say("You don't have any \x1E\x05" "coins\x1E\x08!\nGuess that means you can't pay.");
            return;
        }
        U5Say("It's the Koopa Bank.\nPlease pay \x1E\x05" "5 coins\x1E\x08.");
        bank += (BoardPlayerCoinsGet(player) < 5) ? BoardPlayerCoinsGet(player) : 5;
        Item5CoinsMove(player, -1, 5);
        if (bank > 999) {
            bank = 999;
        }
        Item5BankSet(bank);
        U5Say3("Thank you very much.\nThe bank now holds\n\x1E\x05\x1F\x01 coins\x1E\x08.", U5Num(0, bank), ITEM5_NOINS,
            ITEM5_NOINS);
        return;
    }
    U5Say("Congratulations!\nI'll give you all the \x1E\x05" "coins\x1E\x08\nin the bank!");
    if (bank > 0) {
        Item5CoinsMove(-1, player, bank);
    }
    else {
        U5Say("Oh, wait... The bank\ndoesn't have any \x1E\x05" "coins\x1E\x08.\nSorry about that.");
    }
    Item5BankSet(0);
    U5Say("Thank you!\nCome back anytime!");
}

/* Kamek (EX03 0-2): everyone's capsules shuffled, each keeps their count */
static void U5Kamekku(s32 player)
{
    s32 pool[4 * ORB_HOLD_MAX];
    s32 count[4];
    s32 n = 0;
    s32 i;
    s32 k;
    s32 j;
    s32 t;

    (void)player;
    U5Say("I'm Kamek, and I'm here\nto shuffle everyone's\ncapsules around!");
    for (i = 0; i < 4; i++) {
        count[i] = 0;
        for (k = 0; k < ORB_HOLD_MAX; k++) {
            if (OrbGetSlot(i, k) != ORB_NONE) {
                pool[n++] = OrbGetSlot(i, k);
                count[i]++;
            }
        }
    }
    if (n == 0) {
        U5Say("Nobody has any capsules?\nWell then... no shuffle!");
        return;
    }
    for (i = n - 1; i > 0; i--) {
        j = BoardRandMod(i + 1);
        t = pool[i];
        pool[i] = pool[j];
        pool[j] = t;
    }
    HuAudFXPlay(0x34A);
    for (i = 0, k = 0; i < 4; i++) {
        OrbRemoveAll(i);
        for (j = 0; j < count[i]; j++) {
            OrbAdd(i, pool[k++]);
        }
    }
    HuPrcSleep(30);
    U5Say("Don't you guys just love\nthe shuffle?!");
    for (i = 0; i < 4; i++) {
        Item5MiracleCheck(i);
    }
}

/* Mr. Blizzard (EX03 3-5): every capsule held is lost */
static void U5Throwman(s32 player)
{
    U5Say("Is this... Mr. Blizzard?");
    if (OrbCount(player) <= 0) {
        U5Say("Nothing happened...");
        return;
    }
    U5Hit(player);
    OrbRemoveAll(player);
    U5Say("All capsules are lost.");
}

/* Piranha Plant (EX03 6-8): half your coins, gone */
static void U5Pakkun(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);

    U5Say("It's a Piranha Plant.");
    if (coins <= 1) {
        U5Say("You didn't have any \x1E\x05" "coins\x1E\x08,\nso nothing happened.");
        return;
    }
    U5Hit(player);
    Item5CoinsMove(player, -1, coins / 2);
    U5Say("Half of your \x1E\x05" "coins\x1E\x08\nwere taken!");
}

/* Magikoopa (EX03 9-13): all capsules swapped with a rival from the roulette */
static void U5Kokamekku(s32 player)
{
    s32 a[ORB_HOLD_MAX];
    s32 b[ORB_HOLD_MAX];
    s32 rival;
    s32 total = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        total += OrbCount(i);
    }
    U5Say("I'm Magikoopa!\nExchange all capsules!");
    if (total <= 0) {
        U5Say("Hey, you don't have any \x1E\x05" "capsules\x1E\x08,\nso you can't exchange.");
        return;
    }
    U5Say("Determine who you\nwill exchange with!");
    rival = U5WheelRival(player);
    if (rival < 0) {
        return;
    }
    for (i = 0; i < ORB_HOLD_MAX; i++) {
        a[i] = OrbGetSlot(player, i);
        b[i] = OrbGetSlot(rival, i);
    }
    OrbRemoveAll(player);
    OrbRemoveAll(rival);
    for (i = 0; i < ORB_HOLD_MAX; i++) {
        if (b[i] != ORB_NONE) {
            OrbAdd(player, b[i]);
        }
        if (a[i] != ORB_NONE) {
            OrbAdd(rival, a[i]);
        }
    }
    HuAudFXPlay(0x34A);
    U5Say3("Swapped capsules with \x1E\x05\x1F\x01\x1E\x08!", U5Name(rival), ITEM5_NOINS, ITEM5_NOINS);
    U5Say("Capsule exchange is complete.");
    Item5MiracleCheck(player);
    Item5MiracleCheck(rival);
}

/* the three rivals' names for the choice windows, rows off for those that have nothing (or team mates) */
static u32 U5RivalRows(s32 player, s32 *list, u32 *ins, s32 need)
{
    u32 off = 0;
    s32 i;

    U5Others(player, list);
    for (i = 0; i < 3; i++) {
        ins[i] = U5Name(list[i]);
        if (!U5Has(list[i], need) || U5SameTeam(player, list[i])) {
            off |= 1 << i;
        }
    }
    return off;
}

/* a CPU's pick among the rows that are on: the first, or a random one */
static s32 U5ComRow(u32 off, s32 rows, BOOL random)
{
    s32 list[8];
    s32 n = 0;
    s32 i;

    for (i = 0; i < rows; i++) {
        if (!(off & (1 << i))) {
            list[n++] = i;
        }
    }
    if (n == 0) {
        return rows;
    }
    return random ? list[BoardRandMod(n)] : list[0];
}

/* Ukiki (EX03 14-19): the rival picked has all of their capsules thrown onto random blue/red spaces */
static void U5Ukki(s32 player)
{
    s32 list[3];
    u32 ins[3];
    u32 off = U5RivalRows(player, list, ins, U5NEED_CAPSULE);
    s32 rival;
    s32 row;
    s32 slot;
    s32 capsule;
    s32 space;
    s32 tries;
    s32 count = BoardSpaceCountGet(0);
    s32 type;

    if (off == 7) {
        U5Say("Ookkii! Ook!\n(If nobody has any capsules,\nall I can do is leave!)");
        return;
    }
    row = U5Choice("Oookki, ookiki?\n(Whose capsules\nshould I use?)\n\x1E\x05\x0F\x1F\x01\n\x0F\x1F\x02\n\x0F\x1F\x03\n\x0FRandom\x1E\x08",
        ins, 3, player, U5ComRow(off, 3, TRUE), off);
    if (row >= 0 && row < 3) {
        rival = list[row];
    }
    else {
        rival = U5RandomRival(player, U5NEED_CAPSULE);
    }
    U5Say("Ookii!\n(Here I go!)");
    U5CameraOn(rival);
    for (slot = ORB_HOLD_MAX - 1; slot >= 0; slot--) {
        capsule = OrbGetSlot(rival, slot);
        if (capsule == ORB_NONE) {
            continue;
        }
        OrbRemoveSlot(rival, slot);
        for (tries = 0; tries < 500; tries++) {
            space = BoardRandMod(count) + 1;
            type = BoardSpaceTypeGet(0, space);
            if ((type == ITEM5_BLUE || type == ITEM5_RED) && space != GWPlayer[player].space_curr
                && OrbMasuGet(space) == ORB_NONE) {
                OrbMasuSet(space, capsule, (capsule == ITEM5_BOMHEI) ? 3 : 0);
                break;
            }
        }
        HuAudFXPlay(0x34A);
        HuPrcSleep(20);
    }
    U5Say("Ook... oookki!\n(I used your capsules!)");
    U5CameraOn(player);
    U5Say("Oo... ookikii!\n(I'll be back!)");
}

/* Lakitu (EX03 20-29): one random capsule from the rival picked; if you are full Lakitu keeps it */
static void U5Jugem(s32 player)
{
    s32 list[3];
    u32 ins[3];
    u32 off = U5RivalRows(player, list, ins, U5NEED_CAPSULE);
    s32 rival;
    s32 row;
    s32 slot;
    s32 capsule;

    if (off == 7) {
        U5Say("Hey, I'm Lakitu.\nWhose capsules should\nI go take?");
        U5Say("Uhh... come to think of it,\nnobody has any \x1E\x05" "capsules\x1E\x08!\nI better go then! Bye!");
        return;
    }
    row = U5Choice("Hey, I'm Lakitu!\nI'll take a capsule from\nsomeone! Who will it be?\n\x1E\x05\x0F\x1F\x01\n\x0F\x1F\x02\n\x0F\x1F\x03\n\x0FRandom\x1E\x08",
        ins, 3, player, U5ComRow(off, 3, TRUE), off);
    if (row >= 0 && row < 3) {
        rival = list[row];
    }
    else {
        rival = U5RandomRival(player, U5NEED_CAPSULE);
    }
    U5Say("Well, I'll be back!");
    U5CameraOn(rival);
    slot = U5RandomSlot(rival);
    if (slot < 0) {
        U5CameraOn(player);
        U5Say("There weren't any capsules\nto take! Too bad...");
        return;
    }
    capsule = OrbRemoveSlot(rival, slot);
    HuAudFXPlay(0x34A);
    HuPrcSleep(30);
    U5CameraOn(player);
    U5Say("Look, I brought back\na capsule!");
    if (OrbCount(player) >= ORB_HOLD_MAX) {
        U5Say("You can't hold any more capsules,\nso I'll keep this one.\nGood-bye.");
        return;
    }
    OrbAdd(player, capsule);
    HuAudFXPlay(0x19);
    Item5GotSay(capsule);
    Item5MiracleCheck(player);
}

/* Tweester (EX04 0/1): the star moves to another star space */
static void U5Tumujikun(s32 player)
{
    s32 star = BoardSpaceStarGetCurr();

    if (star <= 0) {
        U5Say("Nothing happened...");
        return;
    }
    BoardCameraTargetSpaceSet(star);
    BoardCameraMotionWait();
    U5Say("Tweester appeared on\nthe star space!");
    HuAudFXPlay(0x34A);
    BoardSpaceStarSetIndex(BoardSpaceStarGetRandom(GWSystem.star_pos));
    BoardStarShowNext(player);
    U5CameraOn(player);
    U5Say("Oh, wow!\nTweester changed the location\nof the star space.");
}

/* Chain Chomp (EX04 27-37): coins or a star (30 coins) from the rival picked; a Bone held stops it; the rival
   mashes A to fight back (fewer coins) */
static void U5Wanwan(s32 player)
{
    static const s8 coinTbl[6] = { 15, 25, 27, 30, 32, 35 };
    s32 list[3];
    u32 ins[3];
    u32 off;
    s32 kind;
    s32 rival;
    s32 row;
    s32 coins;
    s32 turn = GWSystem.turn;
    s32 bone;
    s32 mash = 0;
    s32 i;
    float t;
    BOOL anyCoin = FALSE;
    BOOL anyStar = FALSE;

    U5Say("Chomp chomp chomp!\n(I'm gonna steal \x1E\x05" "coins\x1E\x08 or a \x1E\x07star\x1E\x08\nfor you!)");
    U5Others(player, list);
    for (i = 0; i < 3; i++) {
        if (U5SameTeam(player, list[i])) {
            continue;
        }
        anyCoin |= BoardPlayerCoinsGet(list[i]) > 0;
        anyStar |= GWStarsGet(list[i]) > 0;
    }
    if (!anyCoin && !anyStar) {
        U5Say("Chomp chomp chomp!\n(What?! Nobody has any coins\nor stars?)");
        return;
    }
    off = 0;
    if (!anyCoin) {
        off |= 1;
    }
    if (!anyStar || BoardPlayerCoinsGet(player) < 30) {
        off |= 2;
    }
    kind = U5Choice("What shall I steal for you?\n\x1E\x05\x0F" "Coins\n\x0FStar \x1E\x08(30 coins)\x1E\x05\n\x0FNothing\x1E\x08", NULL, 0,
        player, (off & 2) ? ((off & 1) ? 2 : 0) : 1, off);
    if (kind != 0 && kind != 1) {
        U5Say("Chomp chomp chomp!\n(Cheapskate!)");
        return;
    }
    off = U5RivalRows(player, list, ins, (kind == 0) ? U5NEED_COIN : U5NEED_STAR);
    row = U5Choice("Who shall I steal from?\n\x1E\x05\x0F\x1F\x01\n\x0F\x1F\x02\n\x0F\x1F\x03\n\x0FRandom\x1E\x08", ins, 3, player,
        U5ComRow(off, 3, TRUE), off);
    if (row >= 0 && row < 3) {
        rival = list[row];
    }
    else {
        rival = U5RandomRival(player, (kind == 0) ? U5NEED_COIN : U5NEED_STAR);
    }
    if (rival < 0) {
        return;
    }
    if (kind == 1) {
        Item5CoinsMove(player, -1, 30);
    }
    U5CameraOn(rival);
    bone = OrbFind(rival, ITEM5_HONE);
    if (bone >= 0) {
        OrbRemoveSlot(rival, bone);
        HuAudFXPlay(0x34A);
        U5Say("Chomp chomp chomp...\n(Sorry. A bone distracted me.)");
        U5CameraOn(player);
        return;
    }
    if (kind == 0) {
        U5Say3("\x1F\x01! Here comes a Chain Chomp!\nPress A repeatedly to fight back!", U5Name(rival), ITEM5_NOINS, ITEM5_NOINS);
        for (i = 0; i < 120; i++) {
            if (!GWPlayer[rival].com && (HuPadBtnDown[GWPlayer[rival].port] & PAD_BUTTON_A)) {
                mash++;
                omVibrate(rival, 12, 2, 0);
            }
            HuPrcVSleep();
        }
        coins = coinTbl[(turn <= 5) ? 0 : (turn <= 15) ? 1 : (turn <= 25) ? 2 : (turn <= 35) ? 3 : (turn <= 45) ? 4 : 5];
        if (!GWPlayer[rival].com) {
            t = mash / 32.0f;
        }
        else {
            t = 0.2f * GWPlayer[rival].diff + BoardRandFloat() * 0.4f;
        }
        if (t > 1.0f) {
            t = 1.0f;
        }
        coins = (s32)((1.0f - t) * coins);
        if (coins < 3) {
            coins = 3;
        }
        U5Hit(rival);
        if (coins > BoardPlayerCoinsGet(rival)) {
            coins = BoardPlayerCoinsGet(rival);
        }
        Item5CoinsMove(rival, player, coins);
        U5CameraOn(player);
        U5Say3((coins == 1) ? "Chomp chomp chomp!\n(I stole \x1E\x05\x1F\x01 coin\x1E\x08.)" : "Chomp chomp chomp!\n(I stole \x1E\x05\x1F\x01 coins\x1E\x08.)",
            U5Num(0, coins), ITEM5_NOINS, ITEM5_NOINS);
    }
    else {
        U5Hit(rival);
        U5StarsMove(rival, player, 1);
        U5CameraOn(player);
        U5Say("Chomp chomp chomp!\n(I stole a \x1E\x07star\x1E\x08.)");
    }
    U5Say("Chomp chomp chomp!\n(Call me back anytime!)");
}

/* Bowser (EX04 39-42): a random red space becomes a Bowser space (MP4's Bowser lives there) */
static void U5Koopa(s32 player)
{
    s32 count = BoardSpaceCountGet(0);
    s32 reds[256];
    s32 n = 0;
    s32 space;
    s32 i;

    (void)player;
    HuAudFXPlay(0x34A);
    U5Say("Gasp!\nIt's a Bowser Capsule!");
    U5Say("Bwah ha ha!\nDon't look so sad! It's only\none more Bowser space!");
    for (i = 1; i <= count && n < 256; i++) {
        if (BoardSpaceTypeGet(0, i) == ITEM5_RED) {
            reds[n++] = i;
        }
    }
    if (n > 0) {
        U5Say("Bwah ha ha!\nWhere should I put the new\nBowser space...");
        space = reds[BoardRandMod(n)];
        BoardCameraTargetSpaceSet(space);
        BoardCameraMotionWait();
        BoardSpaceTypeSet(0, space, ITEM5_BOWSER);
        HuAudFXPlay(0x2C1);
        HuPrcSleep(60);
        U5CameraOn(GWSystem.player_curr >= 0 ? GWSystem.player_curr : 0);
    }
    U5Say("We'll meet again!\nBwah ha ha!");
}

/* Chance (EX04 43-57): two players at random, then one of seven trades (rouletteTbl weights) */
static void U5Chance(s32 player)
{
    static const s8 rouletteTbl[16] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 4, 4, 5, 5, 6 };
    s32 p1;
    s32 p2;
    s32 list[4];
    s32 n;
    s32 i;
    s32 result;
    s32 a;
    s32 b;
    u32 coinWord = PPC_INTERN_MES_PTR("\x1E\x05" "coins\x1E\x08");
    u32 starWord = PPC_INTERN_MES_PTR("\x1E\x07stars\x1E\x08");

    (void)player;
    U5Say("What will happen? Nobody knows!\nIt's Chance Roulette!");
    U5Say("We need to decide who it\nwill happen to!");
    p1 = BoardRandMod(4);
    U5CameraOn(p1);
    U5Say("Well then, let's decide who\nelse it will happen to.");
    for (i = 0, n = 0; i < 4; i++) {
        if (i != p1) {
            list[n++] = i;
        }
    }
    p2 = list[BoardRandMod(n)];
    if (U5SameTeam(p1, p2)) {
        U5Say("The event can't occur to\nmembers of the same team.\nAnd that means that the Chance\nRoulette is done... for now!");
        return;
    }
    U5Say("Finally, we'll decide what will happen!\nThis is what it's all about!\nTake your best shot!");
    result = rouletteTbl[BoardRandMod(16)];
    U5Say("The results are in!");
    switch (result) {
        case 0: /* p1 gets p2's coins (up to 20) */
        case 1: /* p2 gets p1's coins (up to 20) */
            a = (result == 0) ? p1 : p2;
            b = (result == 0) ? p2 : p1;
            U5Say3("\x1E\x05\x1F\x03\x1E\x08 gets \x1E\x05\x1F\x01\x1E\x08's \x1F\x02!", U5Name(b), coinWord, U5Name(a));
            if (BoardPlayerCoinsGet(b) <= 0) {
                U5Say3("Hey! \x1E\x05\x1F\x01\x1E\x08 has no \x1F\x02!\nToo bad!", U5Name(b), coinWord, ITEM5_NOINS);
                break;
            }
            Item5CoinsMove(b, a, 20);
            break;
        case 2: /* coins swapped */
            U5Say3("\x1E\x05\x1F\x01\x1E\x08 and \x1E\x05\x1F\x02\x1E\x08\nexchange \x1F\x03!", U5Name(p1), U5Name(p2), coinWord);
            a = BoardPlayerCoinsGet(p1);
            b = BoardPlayerCoinsGet(p2);
            if (a <= 0 && b <= 0) {
                U5Say3("Huh? No \x1F\x01?!\nThen there's no exchange.", coinWord, ITEM5_NOINS, ITEM5_NOINS);
                break;
            }
            BoardPlayerCoinsSet(p1, b);
            BoardPlayerCoinsSet(p2, a);
            HuAudFXPlay(0xF);
            HuPrcSleep(30);
            break;
        case 3: /* p1 gets one of p2's stars */
        case 4: /* p1 gets up to two of p2's stars */
            U5Say3("\x1E\x05\x1F\x03\x1E\x08 gets \x1E\x05\x1F\x01\x1E\x08's \x1F\x02!", U5Name(p2), starWord, U5Name(p1));
            if (GWStarsGet(p2) <= 0) {
                U5Say3("Hey! \x1E\x05\x1F\x01\x1E\x08 has no \x1F\x02!\nToo bad!", U5Name(p2), starWord, ITEM5_NOINS);
                break;
            }
            U5StarsMove(p2, p1, (result == 3) ? 1 : 2);
            break;
        case 5: /* stars swapped */
        case 6: /* stars and coins swapped */
            U5Say3("\x1E\x05\x1F\x01\x1E\x08 and \x1E\x05\x1F\x02\x1E\x08\nexchange \x1F\x03!", U5Name(p1), U5Name(p2),
                (result == 5) ? starWord : PPC_INTERN_MES_PTR("\x1E\x07stars\x1E\x08 and \x1E\x05" "coins\x1E\x08"));
            a = GWStarsGet(p1);
            b = GWStarsGet(p2);
            if (a <= 0 && b <= 0 && (result == 5 || (BoardPlayerCoinsGet(p1) <= 0 && BoardPlayerCoinsGet(p2) <= 0))) {
                U5Say3("Huh? No \x1F\x01?!\nThen there's no exchange.", (result == 5) ? starWord : coinWord, ITEM5_NOINS,
                    ITEM5_NOINS);
                break;
            }
            if (result == 6) {
                s32 ca = BoardPlayerCoinsGet(p1);

                BoardPlayerCoinsSet(p1, BoardPlayerCoinsGet(p2));
                BoardPlayerCoinsSet(p2, ca);
                HuAudFXPlay(0xF);
            }
            BoardPlayerStarsAdd(p1, b - a);
            BoardPlayerStarsAdd(p2, a - b);
            HuAudFXPlay(8);
            HuPrcSleep(30);
            break;
    }
    U5Say("That's all for\nChance Roulette.");
}

/* Miracle x3 (EX04 58-62): the stars of first place and last place are exchanged */
void Item5MiracleCheck(s32 player)
{
    s32 n = 0;
    s32 first = -1;
    s32 last = -1;
    s32 i;
    s32 a;
    s32 b;
    s32 any = 0;

    for (i = 0; i < ORB_HOLD_MAX; i++) {
        if (OrbGetSlot(player, i) == ITEM5_MIRACLE) {
            n++;
        }
    }
    if (n < 3) {
        return;
    }
    for (i = ORB_HOLD_MAX - 1; i >= 0; i--) {
        if (OrbGetSlot(player, i) == ITEM5_MIRACLE) {
            OrbRemoveSlot(player, i);
        }
    }
    HuAudFXPlay(0x34A);
    U5Say("This is very rare!\nYou got three Miracle Capsules!");
    for (i = 0; i < 4; i++) {
        any += GWStarsGet(i);
        if (BoardPlayerRankCalc(i) == 0 && first < 0) {
            first = i;
        }
    }
    for (i = 0; i < 4; i++) {
        if (last < 0 || BoardPlayerRankCalc(i) > BoardPlayerRankCalc(last)) {
            last = i;
        }
    }
    if (any <= 0 || first < 0 || last < 0 || first == last) {
        U5Say("But... no one has\nany stars!\nThat's too bad!");
        return;
    }
    if (first == player) {
        U5Say3("Hold on!\n\x1E\x05\x1F\x01\x1E\x08, you're in first place!\nI won't give away your stars.", U5Name(player),
            ITEM5_NOINS, ITEM5_NOINS);
        return;
    }
    U5Say3("Watch as all of the stars from\n\x1E\x05\x1F\x01\x1E\x08, in first place...\nare given to \x1E\x05\x1F\x02\x1E\x08,\nwho is in last place!",
        U5Name(first), U5Name(last), ITEM5_NOINS);
    a = GWStarsGet(first);
    b = GWStarsGet(last);
    BoardPlayerStarsAdd(first, b - a);
    BoardPlayerStarsAdd(last, a - b);
    HuAudFXPlay(8);
    HuPrcSleep(30);
    U5Say("There! You've exchanged all of\nyour stars!");
}

/* ---- Duel (EX04 2-26): pick a rival, stake coins or a star, an MP7 duel game decides ------------------ */

static s32 U5DuelCoinPick(s32 player, s32 max)
{
    static const s8 steps[3] = { 5, 10, 20 };
    s32 vals[4];
    char text[160];
    s32 n = 0;
    s32 i;
    s32 row;

    for (i = 0; i < 3; i++) {
        if (steps[i] < max) {
            vals[n++] = steps[i];
        }
    }
    vals[n++] = max;
    text[0] = 0;
    OrbTextCat(text, sizeof(text), "Set the number of coins.\n\x1E\x05");
    for (i = 0; i < n; i++) {
        OrbTextCat(text, sizeof(text), "\x0F");
        OrbTextNumCat(text, sizeof(text), vals[i]);
        OrbTextCat(text, sizeof(text), (i + 1 < n) ? "\n" : "\x1E\x08");
    }
    row = U5Choice(text, NULL, 0, player, (n > 1) ? BoardRandMod(n) : 0, 0);
    if (row < 0 || row >= n) {
        row = 0;
    }
    return vals[row];
}

static void U5Kettou(s32 player)
{
    s32 list[3];
    u32 ins[3];
    u32 off = 0;
    s32 rival;
    s32 row;
    s32 coins;
    s32 i;
    BOOL starOk = GWStarsGet(player) > 0 || BoardPlayerCoinsGet(player) >= 50;
    BOOL coinOk = BoardPlayerCoinsGet(player) > 0;

    U5Say("It's time for a duel!");
    if (!Mp7GloveDuelExists() || (!starOk && !coinOk)) {
        U5Say("You don't have enough stars\nor coins to duel.\nThat's too bad...");
        return;
    }
    U5Others(player, list);
    for (i = 0; i < 3; i++) {
        ins[i] = U5Name(list[i]);
        if (U5SameTeam(player, list[i]) || (!(coinOk && BoardPlayerCoinsGet(list[i]) > 0) && !(starOk && GWStarsGet(list[i]) > 0))) {
            off |= 1 << i;
        }
    }
    if (off == 7) {
        U5Say("You don't have enough stars\nor coins to duel.\nThat's too bad...");
        return;
    }
    row = U5Choice("Select your opponent.\n\x1E\x05\x0F\x1F\x01\n\x0F\x1F\x02\n\x0F\x1F\x03\n\x0FRandom\x1E\x08", ins, 3, player,
        U5ComRow(off, 3, TRUE), off);
    if (row >= 0 && row < 3) {
        rival = list[row];
    }
    else {
        rival = list[U5ComRow(off, 3, TRUE)];
    }
    off = 0;
    if (!coinOk || BoardPlayerCoinsGet(rival) <= 0) {
        off |= 1;
    }
    if (!starOk || GWStarsGet(rival) <= 0) {
        off |= 2;
    }
    row = U5Choice("What do you want from your opponent?\n\x1E\x05\x0F" "Coins\n\x0FStar\x1E\x08", NULL, 0, player,
        (off & 1) ? 1 : ((off & 2) ? 0 : (s32)BoardRandMod(2)), off);
    item5DuelCoins[0] = item5DuelCoins[1] = 0;
    item5DuelStars[0] = item5DuelStars[1] = 0;
    if (row != 1) {
        coins = BoardPlayerCoinsGet(player);
        if (coins > BoardPlayerCoinsGet(rival)) {
            coins = BoardPlayerCoinsGet(rival);
        }
        if (coins > 99) {
            coins = 99;
        }
        coins = U5DuelCoinPick(player, coins);
        U5Say3((coins == 1) ? "All right! I'll collect\n\x1E\x05\x1F\x01 coin\x1E\x08 apiece." : "All right! I'll collect\n\x1E\x05\x1F\x01 coins\x1E\x08 apiece.",
            U5Num(0, coins), ITEM5_NOINS, ITEM5_NOINS);
        Item5CoinsMove(player, -1, coins);
        Item5CoinsMove(rival, -1, coins);
        item5DuelCoins[0] = item5DuelCoins[1] = coins;
        U5Say3("The total comes to \x1E\x05\x1F\x01 coins\x1E\x08.", U5Num(0, coins * 2), ITEM5_NOINS, ITEM5_NOINS);
    }
    else {
        s32 pay = 1;

        if (GWStarsGet(player) <= 0) {
            pay = 0;
        }
        else if (BoardPlayerCoinsGet(player) >= 50) {
            pay = U5Choice("What will it cost you?\n\x1E\x05\x0F" "Coins (50)\n\x0FStar\x1E\x08", NULL, 0, player, 0, 0);
        }
        if (pay == 0) {
            U5Say("Then I'll collect 50 coins and a star.");
            Item5CoinsMove(player, -1, 50);
            item5DuelCoins[0] = 50;
            BoardPlayerStarsAdd(rival, -1);
            item5DuelStars[1] = 1;
            U5Say("I collected a star\nand 50 coins.");
        }
        else {
            U5Say("Then I'll collect the stars.");
            BoardPlayerStarsAdd(player, -1);
            BoardPlayerStarsAdd(rival, -1);
            item5DuelStars[0] = item5DuelStars[1] = 1;
            HuAudFXPlay(8);
            U5Say("Who will win these stars?");
        }
    }
    U5Say("Well, good luck.");
    item5DuelOn = 1;
    item5DuelResume = (item5Space < 0);
    Mp7GloveDuelStart(player, rival, Mp7GloveDuelRow());
    while (1) {
        HuPrcVSleep(); /* the board is being left for the duel */
    }
}

/* battle.c Mp7GloveReturnExec: back on the board; the winner takes the stakes, a tie gives them back */
BOOL Item5DuelResult(s32 player, s32 rival, s32 winner)
{
    s32 coins = item5DuelCoins[0] + item5DuelCoins[1];
    s32 stars = item5DuelStars[0] + item5DuelStars[1];
    BOOL resume = item5DuelResume;

    if (!item5DuelOn) {
        return TRUE;
    }
    item5DuelOn = 0;
    if (winner < 0) {
        if (coins > 0 && stars > 0) {
            U5Say("Because of the tie, you keep your\noriginal amount of \x1E\x05" "coins\x1E\x08 and \x1E\x07stars\x1E\x08.");
        }
        else if (stars > 0) {
            U5Say("Because of the tie, you keep your\noriginal amount of \x1E\x07stars\x1E\x08.");
        }
        else {
            U5Say("Because of the tie, you keep your\noriginal amount of \x1E\x05" "coins\x1E\x08.");
        }
        Item5CoinsMove(-1, player, item5DuelCoins[0]);
        Item5CoinsMove(-1, rival, item5DuelCoins[1]);
        if (item5DuelStars[0] > 0) {
            BoardPlayerStarsAdd(player, item5DuelStars[0]);
        }
        if (item5DuelStars[1] > 0) {
            BoardPlayerStarsAdd(rival, item5DuelStars[1]);
        }
    }
    else {
        if (coins > 0 && stars > 0) {
            U5Say3("\x1F\x01 gets \x1E\x05" "50 coins\x1E\x08 and a \x1E\x07star\x1E\x08.", U5Name(winner), ITEM5_NOINS, ITEM5_NOINS);
        }
        else if (stars > 0) {
            U5Say3("\x1F\x01 gets a \x1E\x05star\x1E\x08.", U5Name(winner), ITEM5_NOINS, ITEM5_NOINS);
        }
        else {
            U5Say3("\x1F\x01 gets \x1E\x05\x1F\x02 coins\x1E\x08.", U5Name(winner), U5Num(0, coins), ITEM5_NOINS);
        }
        Item5CoinsMove(-1, winner, coins);
        if (stars > 0) {
            BoardPlayerStarsAdd(winner, stars);
            HuAudFXPlay(8);
        }
    }
    item5DuelCoins[0] = item5DuelCoins[1] = 0;
    item5DuelStars[0] = item5DuelStars[1] = 0;
    U5Say("That's the end of the duel!");
    return resume;
}

/* ---- MBCapsuleExec ------------------------------------------------------------------------------- */

static const char *U5EventName(s32 capsule)
{
    const ITEM5DATA *data = Item5DataGet(capsule);

    return (data != NULL) ? data->name : "";
}

BOOL Item5Exec(s32 player, s32 capsule, BOOL passing)
{
    char text[96];

    item5Moved = FALSE;
    if (Item5DataGet(capsule) == NULL) {
        return TRUE;
    }
    OSReport("item5 exec: player %d capsule %d space %d passing %d\n", player, capsule, item5Space, passing);
    U5CameraOn(player);
    if (item5Space >= 0 && !passing) {
        text[0] = 0;
        OrbTextCat(text, sizeof(text), "It's the \x1E\x05");
        OrbTextCat(text, sizeof(text), U5EventName(capsule));
        OrbTextCat(text, sizeof(text), "\x1E\x08 event.");
        HuAudFXPlay(0x34A);
        U5Say(text); /* EX98 31 */
    }
    switch (capsule) {
        case ITEM5_KINOKO:
            Item5SaiModeSet(player, 1);
            HuAudFXPlay(0x19);
            break;
        case ITEM5_SKINOKO:
            Item5SaiModeSet(player, 2);
            HuAudFXPlay(0x19);
            break;
        case ITEM5_NKINOKO:
            Item5SaiModeSet(player, 3);
            U5Hit(player);
            break;
        case ITEM5_KILLER:
            Item5SaiModeSet(player, 4);
            HuAudFXPlay(0x34A);
            break;
        case ITEM5_DOKAN:
            U5Dokan(player);
            break;
        case ITEM5_JANGO:
            U5Jango(player);
            break;
        case ITEM5_BOBLE:
            U5Boble(player);
            break;
        case ITEM5_HANACHAN:
            U5Hanachan(player);
            break;
        case ITEM5_HAMMERBRO:
            U5HammerBro(player);
            break;
        case ITEM5_COINBLOCK:
            U5CoinBlock(player);
            break;
        case ITEM5_TOGEZO:
            U5Togezo(player);
            break;
        case ITEM5_PATAPATA:
            U5Patapata(player);
            break;
        case ITEM5_KURIBO:
            U5Kuribo(player);
            break;
        case ITEM5_BOMHEI:
            U5Bomhei(player);
            break;
        case ITEM5_BANK:
            U5Bank(player, passing);
            break;
        case ITEM5_KAMEKKU:
            U5Kamekku(player);
            break;
        case ITEM5_THROWMAN:
            U5Throwman(player);
            break;
        case ITEM5_PAKKUN:
            U5Pakkun(player);
            break;
        case ITEM5_KOKAMEKKU:
            U5Kokamekku(player);
            break;
        case ITEM5_UKKI:
            U5Ukki(player);
            break;
        case ITEM5_JUGEM:
            U5Jugem(player);
            break;
        case ITEM5_TUMUJIKUN:
            U5Tumujikun(player);
            break;
        case ITEM5_DUEL:
            U5Kettou(player);
            break;
        case ITEM5_WANWAN:
            U5Wanwan(player);
            break;
        case ITEM5_HONE:
            U5Say("Nothing really happened...");
            break;
        case ITEM5_KOOPA:
            U5Koopa(player);
            break;
        case ITEM5_CHANCE:
            U5Chance(player);
            break;
        default: /* Miracle: nothing until three are held; DK / VS are MP5 board capsules */
            U5Say("Nothing happened...");
            break;
    }
    if (GWPlayer[player].com) {
        HuPrcSleep(20);
    }
    U5CameraOn(player);
    return !item5Moved;
}
