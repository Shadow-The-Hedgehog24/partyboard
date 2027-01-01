/* Using a Mario Party 7 orb on Mario Party 4's boards (Kyle 2026-12-11), see include/game/board/orb.h.
 *
 * MP4's own item flow is kept: the player opens the item pick at the Dice Block (ui.c ExecItemPick shows
 * the orbs with their MP7 shells, names and descriptions), the picked orb leaves the inventory there,
 * and ui.c ItemUseProc hands it to OrbUseExec instead of item.c (item.c and player.c stay untouched:
 * Bowser Mode patches calls inside them by fixed offsets, so their code must not move).
 *
 * Done so far (MP7 capitem.c MBCapsuleKinoko / SKinoko / PKinoko):
 *   Mushroom        2 Dice Blocks        (roll.c, from BoardItemPrevGet)
 *   Super 'Shroom   3 Dice Blocks
 *   Slow 'Shroom    the Dice Block counts up slowly, 1 to 10 in order
 * Every other orb is put back with a note until its MP7 code is ported (next steps: throwing on
 * spaces, roadblocks, character orbs, Flutter, Cannon, Snack, Metal 'Shroom).
 * Still to read from MP7: the coins sometimes found inside a used orb (MBCapsuleBonusCoinGet). */
#include "game/board/orb.h"
#include "game/board/item5.h"
#include "game/board/mp3board.h"
#include "game/board/orbmp7.h"
#include "game/board/mp6hook.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/window.h"
#include "game/board/com.h"
#include "game/board/com_char.h"
#include "game/gamework_data.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/model.h"
#include "game/board/audio.h"
#include "game/audio.h"
#include "game/gamework.h"
#include "game/pad.h"
#include "game/flag.h"
#include "game/process.h"
#include "ext_math.h"
#include "game/hu3d.h"
#include "game/chrman.h"
#include "game/sprite.h"
#include "game/data.h"
#include "game/objsub.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "string.h"

#define SFX_WARP_PIPE 0x318 /* item.c ExecItemPipe */
#define SFX_BOOM 0x30C      /* the Chain Chomp crash of Pyramid Park */

static char orbUseText[256];

BOOL OrbThrowExec(s32 player, s32 orb);
static void OrbBowserFireExec(s32 player);
static void OrbKoopaCrewExec(s32 player);
static void OrbKoopaKidExec(s32 player);
static void OrbSayf(const char *a, s32 num, const char *b);
static void OrbCoinsMove(s32 from, s32 to, s32 coins);
static void OrbAnimUpdate(void);
static void OrbAnimReset(void);
static void OrbBananaSpawn(s32 player, s32 roll);
static BOOL OrbBananaTake(s32 space);
static void OrbBananaClear(void);
static void OrbFlyStart(s32 player);
static void OrbFlyLand(s32 player);
static BOOL OrbSnapStep(s32 player, s32 space);
static void OrbPlayMotion(s32 player, s32 slot, BOOL wait);
static void OrbSnapAppear(s32 player);
static BOOL orbSnapHidden;
static s32 orbSnapTarget;
static void OrbSwordCheck(s32 player, s32 space, s32 left);
static void OrbCircleThrowCheck(s32 player, s32 space);
static void OrbKoopaCrewShow(s32 player, s32 *rivals, s32 *orbs, s32 num);
static BOOL OrbSpaceCounts(s32 space);
static void OrbThrowWalk(s32 space, s32 left, s32 dir, s32 dist, s32 depth);
static s32 orbThrowNum;
static BOOL OrbSelfUseExec(s32 player, s32 orb);
static void OrbBonusCoins(s32 player, s32 orb);
static void OrbBonusCoinGive(s32 player, s32 coins);
static void OrbCoinsMove(s32 from, s32 to, s32 coins);
static void OrbSayf(const char *a, s32 num, const char *b);
static void OrbPoof(Vec *pos);
static void OrbHitVoice(s32 player);
static BOOL OrbPassTrapSafe(s32 player, s32 space, s32 orb);
static void OrbPassFireball(s32 player, s32 space);
static void OrbPassEgg(s32 player, s32 space);
static void OrbMagicUpdate(void);
static u8 orbTurnFlag[4];
static s8 orbEggGot[4][3]; /* orbs eaten this move (MP7 TamagoCharCreate: up to 3 eggs) */
static u8 orbEggNum[4];
static void OrbEggEnd(s32 player);
static u8 orbMagicMoving; /* MP7 BikkuriOnF: see-through only from MBBikkuriBegin to MBBikkuriEnd (the move) */
static u8 orbFireHit[4];
static s16 orbTurnStart[4]; /* the space this turn's move began on (MP7 Warp Pipe sends walkers back to it) */
static s16 orbMovedTo[4];   /* a roadblock moved the walker here mid-move (player.c still holds the old space) */
static u8 orbCtDone; /* rivals Pangoro already threw this move */

/* Lancelot's own orb lines (Kyle 12-11, his recording clips 201 / 202 / 182 in voices-lancelot3.bin) */
#define ORB_LN_LINE_USE 0x34    /* clip 201: he uses his orb */
#define ORB_LN_LINE_ATTACK 0x35 /* clip 202: he attacks a rival */
#define ORB_LN_LINE_END 0x36    /* clip 182: the orb is over */
#define ORB_LN_LINE_TELEPORT 0x37 /* Kyle 12-13: Arondight's teleport sound (voices-pangoro2.bin, mklancelotvox5.py) */
#define ORB_LN_SE_SWORD_HIT 0x3B /* Kyle 12-13: his sword hit = Black Knight's boost_moving (SE_SRT2B_PLAYER2_SD 011) */

static void OrbLancelotLine(s32 player, s32 slot)
{
    s16 chr = GWPlayer[player].character;

    if (CharGuestIsLancelot(chr)) {
        HuAudGuestLinePlay(chr, slot);
    }
}

/* v17z326 (Kyle 12-15): the end line (clip 182, "...and I even went easy on you", 3.05 s) was played after the
   landing, and the landing space's own event cut it off. On the last move of the orb it now starts when he
   reaches his second-to-last space (or as the landing starts on a 1-space move), and the landing waits until
   it has been said before the space's event runs. */
#define ORB_LN_END_LINE_VI 186 /* clip 182 is 3.05 s */
static BOOL orbLnEndSaid;
static u32 orbLnEndAt;

static void OrbLnEndLineStart(s32 player)
{
    if (!orbLnEndSaid && OrbEffectGet(player) == ORB_EFFECT_SWORD && OrbEffectTurnsGet(player) <= 1
        && CharGuestIsLancelot(GWPlayer[player].character)) {
        orbLnEndSaid = TRUE;
        orbLnEndAt = VIGetRetraceCount();
        OrbLancelotLine(player, ORB_LN_LINE_END);
    }
}

static void OrbLnEndLineWait(void)
{
    s32 guard;

    for (guard = 0; orbLnEndSaid && guard < ORB_LN_END_LINE_VI; guard++) {
        if (VIGetRetraceCount() - orbLnEndAt >= ORB_LN_END_LINE_VI) {
            break;
        }
        HuPrcVSleep();
    }
}

static void OrbUseSay(const char *text);

/* MP7's "{1E:5}<name> Orb{1E:8}" inside a line, shown in a window */
static void OrbSayOrb(const char *pre, s32 orb, const char *post)
{
    orbUseText[0] = 0;
    OrbTextCat(orbUseText, sizeof(orbUseText), pre);
    OrbTextCat(orbUseText, sizeof(orbUseText), "\x1E\x05");
    OrbTextCat(orbUseText, sizeof(orbUseText), OrbNameText(orb));
    OrbTextCat(orbUseText, sizeof(orbUseText), "\x1E\x08");
    OrbTextCat(orbUseText, sizeof(orbUseText), post);
    OrbTextCat(orbUseText, sizeof(orbUseText), "\xFF"); /* v17z247: wait for A, like MP4 message data */
    BoardWinCreate(2, (uintptr_t)orbUseText, -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* the orb whose lasting effect is on (MP7 0x1B002C names it) */
static s32 OrbEffectOrb(s32 player)
{
    switch (OrbEffectGet(player)) {
        case ORB_EFFECT_SNACK:
            return ORB_SNACK;
        case ORB_EFFECT_FIREBALL:
            return ORB_FIREBALL;
        case ORB_EFFECT_MAGIC:
            return ORB_MAGIC;
        case ORB_EFFECT_TRIPLE:
            return ORB_TRIPLE_SHROOM;
        case ORB_EFFECT_BANANA:
            return ORB_CHAR_DK;
        case ORB_EFFECT_SWORD:
            return ORB_CHAR_LANCELOT;
        case ORB_EFFECT_THROW:
            return ORB_CHAR_PANGORO;
        default:
            return ORB_NONE;
    }
}

/* MP7 0x1B002C "You can't use that right now! The X Orb is still in effect." */
static void OrbStillInEffectSay(s32 player)
{
    s32 on = OrbEffectOrb(player);

    if (on == ORB_NONE) {
        OrbUseSay("You can't use that right now!");
        return;
    }
    OrbSayOrb("You can't use that right now!\nThe ", on, "\nis still in effect.");
}

static void OrbUseSay(const char *text)
{
    orbUseText[0] = 0;
    OrbTextCat(orbUseText, sizeof(orbUseText), text);
    OrbTextCat(orbUseText, sizeof(orbUseText), "\xFF"); /* v17z247: wait for A, like MP4 message data */
    BoardWinCreate(2, (uintptr_t)orbUseText, -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

OrbBoardOrbFunc orbBoardOrbHook;

/* step -1: does this board play this orb (1) or not (0) */
BOOL OrbBoardOrbUsable(s32 orb)
{
    return orbBoardOrbHook != NULL && orbBoardOrbHook(-1, orb, -1, -1) > 0;
}

BOOL OrbUseDone(s32 orb)
{
    /* every orb works except the two board-only ones, which MP4 boards never hand out (Kyle 2026-12-11) */
    if ((orb == ORB_LAKITU || orb == ORB_BANDIT) && !OrbBoardOrbUsable(orb)) {
        return FALSE;
    }
    return orb >= 0 && orb < ORB_MAX && OrbKindGet(orb) != ORB_NONE && orb != ORB_KOOPA_KID;
}

/* Lakitu (Neon Heights) and Bandit (Windmillville): the board REL registers its part at board start
   and clears it at board end (MP7 MBCapsuleFuncSet) */
void OrbBoardOrbHookSet(OrbBoardOrbFunc func)
{
    orbBoardOrbHook = func;
}

/* MP7 MBCapsuleUse checks, before "Use the X Orb?": a character orb of someone else (0x1B002B, naming a
   player who has that character) and any orb while an orb's effect or the curse is on (CapsuleStatusEffTbl:
   0x1B002C naming the orb, 0x1B002D for the curse). TRUE = refused (said so; the ring opens again). */
BOOL OrbUseRefused(s32 player, s32 orb)
{
    s32 eff;
    s32 who = -1;
    s32 i;

    if (!OrbCharOrbUsable(player, orb)) {
        for (i = 0; i < 4 && who < 0; i++) {
            if (OrbCharOrbUsable(i, orb)) {
                who = i;
            }
        }
        if (who < 0) {
            who = 0;
        }
        orbUseText[0] = 0;
        OrbTextCat(orbUseText, sizeof(orbUseText), "You can't use the \x1E\x05");
        OrbTextCat(orbUseText, sizeof(orbUseText), OrbNameGet(orb));
        OrbTextCat(orbUseText, sizeof(orbUseText), " Orb\x1E\x08!\nIt's \x1E\x06only for\x1E\x08 \x1E\x05\x1F\x01\x1E\x08.");
        OrbTextCat(orbUseText, sizeof(orbUseText), "\xFF"); /* v17z247: wait for A, like MP4 message data */
        BoardWinCreate(2, (uintptr_t)orbUseText, -1);
        BoardWinInsertMesSet(GWPlayer[who].character, 0);
        BoardWinWait();
        BoardWinKill();
        return TRUE;
    }
    eff = OrbStatusEffGet(player);
    if (eff != 0 && eff != 1 && eff != 2 && eff != 3) { /* 1-3: this turn's Dice Block orb, already used */
        if (eff == 6) {
            OrbUseSay("You can't use that right now!\nYou're still suffering from the effects\nof the \x1E\x04" "Curse 'Shroom\x1E\x08."); /* 0x1B002D */
        }
        else {
            OrbStillInEffectSay(player); /* 0x1B002C */
        }
        return TRUE;
    }
    return FALSE;
}

/* v17z255: after any orb scene the camera is fully back on the player before the Dice Block (MP7's
   scenes end with MBCameraPlayerViewNextSnapSet + MBCameraMotionWait); roll.c freezes the camera target
   where it is (BoardCameraTargetModelSet(-1)), so a target still easing back would stay off the player */
static void OrbCameraPlayerBack(s32 player)
{
    Vec offset;

    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    BoardCameraMotionStartEx(BoardPlayerModelGet(player), NULL, &offset, -1.0f, -1.0f, 15);
    BoardCameraMotionWait();
    BoardCameraTargetPlayerSet(player);
}

BOOL OrbUseExec(s32 player, s32 orb)
{
    BOOL coinsDone = FALSE;

    if (Item5On()) {
        /* MP5 capsules: MP5's own use (item5.c): your own space = use it, else thrown */
        if (!Item5UseExec(player, orb)) {
            OrbAdd(player, orb);
            return FALSE;
        }
        OrbCameraPlayerBack(player);
        return TRUE;
    }
    if (Orb6On()) {
        /* v17z316: the Mario Party 6 orbs (orbmp6.c, bonus coins inside each scene) */
        if (OrbKindGet(orb) == ORB_KIND_SPACE || OrbKindGet(orb) == ORB_KIND_ROADBLOCK) {
            if (!OrbThrowExec(player, orb)) {
                OrbAdd(player, orb); /* B: kept */
                return FALSE;
            }
            return TRUE;
        }
        if (!Orb6UseExec(player, orb)) {
            OrbAdd(player, orb);
            OrbUseSay("You can't use that Orb here!");
            return FALSE;
        }
        OrbCameraPlayerBack(player);
        return TRUE;
    }

    if (!OrbCharOrbUsable(player, orb)) {
        /* MP7 0x1B002B: "You can't use the X Orb! It's only for Y..." (MP7 then offers to throw it away) */
        OrbAdd(player, orb);
        OrbSayOrb("You can't use the ", orb, "!");
        return FALSE;
    }
    if (OrbEffectGet(player) != ORB_EFFECT_NONE && OrbEffectGet(player) != ORB_EFFECT_CURSE
        && OrbKindGet(orb) == ORB_KIND_CHAR) {
        OrbAdd(player, orb); /* MP7 0x1B002C: one lasting orb at a time */
        OrbStillInEffectSay(player);
        return FALSE;
    }
    if (!OrbUseDone(orb)) {
        OrbAdd(player, orb);
        OrbUseSay("You can't use that Orb here!");
        return FALSE;
    }
    switch (OrbKindGet(orb)) {
        case ORB_KIND_SPACE:
        case ORB_KIND_ROADBLOCK:
            if (!OrbThrowStyleOn()) {
                /* v17z330 (Kyle 12-16): Item Style Shop throws nothing; the orb hits a rival picked here */
                if (!OrbRivalUseExec(player, orb)) {
                    OrbAdd(player, orb); /* Cancel: kept */
                    return FALSE;
                }
                break;
            }
            if (!OrbThrowExec(player, orb)) {
                OrbAdd(player, orb); /* B: kept */
                return FALSE;
            }
            break;
        default:
            if (OrbKindGet(orb) == ORB_KIND_CHAR) {
                /* MP7 capspecial.c: the crack scene and the item spiralling into the player, bonus coins */
                Orb7CharUse(player, orb, OrbBonusCoins);
                coinsDone = TRUE;
            }
            switch (orb) {
                case ORB_CHAR_DK:
                    OrbUseSay("Bananas appear on the spaces ahead!");
                    OrbEffectSet(player, ORB_EFFECT_BANANA, 3);
                    break;
                case ORB_CHAR_LANCELOT:
                    OrbLancelotLine(player, ORB_LN_LINE_USE);
                    OrbUseSay(CharGuestIsShadow(GWPlayer[player].character) ? "Shadow draws Arondight!" : "Lancelot draws Arondight!");
                    OrbEffectSet(player, ORB_EFFECT_SWORD, 2);
                    break;
                case ORB_CHAR_PANGORO:
                    OrbUseSay("Pangoro gets ready to grab for 3 turns!\nAny rival he passes gets thrown!");
                    OrbEffectSet(player, ORB_EFFECT_THROW, 3); /* Kyle 12-15: 3 turns (OrbLandExec counts moves down) */
                    break;
                case ORB_CHAR_BOWSER:
                    OrbBowserFireExec(player);
                    break;
                case ORB_CHAR_KOOPAKID:
                    OrbKoopaCrewExec(player);
                    break;
                case ORB_LAKITU:
                    /* MP7 w04Dll fn_1_20798: Lakitu brings a treasure chest (Neon Heights registers the hook) */
                    Orb7Jugem(player, orbBoardOrbHook);
                    break;
                default:
                    if (orb >= ORB_MUSHROOM && orb <= ORB_METAL_MUSHROOM) {
                        /* MP7 MBCapsuleKinoko..MKinoko: crack scene, mushroom, bonus coins, into the player */
                        Orb7Kinoko(player, orb, OrbBonusCoins);
                        coinsDone = TRUE;
                    }
                    if (orb == ORB_SNACK) {
                        if (OrbEffectGet(player) != ORB_EFFECT_NONE && OrbEffectGet(player) != ORB_EFFECT_CURSE) {
                            OrbStillInEffectSay(player);
                            OrbAdd(player, orb);
                            return FALSE;
                        }
                        /* MP7 MBCapsuleHone: crack scene, the bone, bonus coins, into the player */
                        Orb7Hone(player, orb, OrbBonusCoins);
                        coinsDone = TRUE;
                    }
                    if (!OrbSelfUseExec(player, orb)) {
                        OrbAdd(player, orb);
                        return FALSE;
                    }
                    break;
            }
            /* Mushroom, Super 'Shroom, Slow 'Shroom: the Dice Block changes (roll.c reads BoardItemPrevGet) */
            break;
    }
    if (((OrbKindGet(orb) != ORB_KIND_SPACE && OrbKindGet(orb) != ORB_KIND_ROADBLOCK) || !OrbThrowStyleOn()) && !coinsDone) {
        OrbBonusCoins(player, orb); /* a thrown orb's coins come out of its space (Orb7Throw) */
    }
    OrbCameraPlayerBack(player);
    return TRUE;
}

/* dice of a used orb (roll.c): number of Dice Blocks, 0 = MP4 decides */
s32 OrbUseDiceNum(s32 item)
{
    switch (ORB_OF_ITEM(item)) {
        case ORB_MUSHROOM:
            return 2;
        case ORB_SUPER_SHROOM:
            return 3;
        case ORB_SLOW_SHROOM:
            return 1;
        default:
            return 0;
    }
}

BOOL OrbUseDiceSlow(s32 item)
{
    return ORB_OF_ITEM(item) == ORB_SLOW_SHROOM;
}

/* ---- throwing (MP7 capsule.c MBCapsuleThrow*, captrap.c) --------------------------------------------
   MP7: a space or roadblock orb is thrown up to ORB_THROW_RANGE spaces ahead or behind
   (MBCapsuleValidFront/BackMasuNumGet). Kyle 2026-12-11: only onto red or blue spaces, or a space that
   already holds an orb (the new one replaces it). The pick: the camera on the space, left/right (or
   up/down) to move, A throws, B keeps the orb. */

#define ORB_THROW_MAX 24

static s16 orbThrowList[ORB_THROW_MAX];
static s8 orbThrowDist[ORB_THROW_MAX]; /* + ahead, - behind */
static s32 orbThrowNum;

static BOOL OrbSpaceCounts(s32 space)
{
    return BoardSpaceTypeGet(0, space) != 0;
}

static BOOL orbThrowAll; /* collect every counted space (Fire Breath), not only throw targets */

static void OrbThrowAdd(s32 space, s32 dist)
{
    s32 i;

    for (i = 0; i < orbThrowNum; i++) {
        if (orbThrowList[i] == space) {
            return;
        }
    }
    if (orbThrowNum < ORB_THROW_MAX && (orbThrowAll || OrbThrowTargetOk(space))) {
        orbThrowList[orbThrowNum] = space;
        orbThrowDist[orbThrowNum] = dist;
        orbThrowNum++;
    }
}

/* every space up to 'left' counted spaces from 'space' along the links (dir 1) or against them (dir -1) */
static void OrbThrowWalk(s32 space, s32 left, s32 dir, s32 dist, s32 depth)
{
    BoardSpace *data;
    s16 back[BOARD_SPACE_LINKMAX * 4];
    s32 num;
    s32 next;
    s32 i;

    if (left <= 0 || depth > 40) {
        return;
    }
    if (dir > 0) {
        data = BoardSpaceGet(0, space);
        if (data == NULL) {
            return;
        }
        num = data->link_cnt;
        for (i = 0; i < num; i++) {
            back[i] = data->link[i];
        }
    } else {
        num = BoardSpaceLinkTargetListGet(0, space, back);
    }
    for (i = 0; i < num; i++) {
        next = back[i];
        if (next <= 0 || next > BoardSpaceCountGet(0)) {
            continue;
        }
        if (OrbSpaceCounts(next)) {
            OrbThrowAdd(next, dist + dir);
            OrbThrowWalk(next, left - 1, dir, dist + dir, depth + 1);
        } else {
            OrbThrowWalk(next, left, dir, dist, depth + 1);
        }
    }
}

/* v17z316: MP6 board hook (include/game/board/mp6hook.h) */
void (*orbThrowHook)(s32 on) = NULL;

BOOL OrbThrowExec(s32 player, s32 orb)
{
    s32 space;

    if (Orb7PosTargetNum(player) == 0) {
        OrbUseSay("There's nowhere to throw the Orb!");
        return FALSE;
    }
    if (orbThrowHook != NULL) {
        orbThrowHook(1);
    }
    /* MP7 MBCapsuleUse: MBCapsulePosSet (B = back to the ring), then MBCapsuleThrow sets the orb on the
       space and MBCapsuleCoinGive pays the bonus coins */
    space = Orb7PosSet(player, orb);
    OSReport("orb throw: player %d orb 0x%x to space %d\n", player, orb, space); /* v17z247 */
    if (space < 0) {
        if (Orb6On()) {
            Hu3DLayerHookSet(6, NULL); /* v17z396: back to the ring: the aimed orb's depth clear (Orb6PosMain) ends */
        }
        if (orbThrowHook != NULL) {
            orbThrowHook(0);
        }
        return FALSE;
    }
    if (Orb6On()) {
        Orb6BonusCoinGive(player, Orb7Throw(player, space, orb), TRUE, 1); /* MP6 mbev_CapBonusCoinCall(.., 1) */
    }
    else {
        OrbBonusCoinGive(player, Orb7Throw(player, space, orb));
    }
    if (Orb6On()) {
        Hu3DLayerHookSet(6, NULL); /* v17z396: the thrown orb's depth clear (Orb6PosMain) ends with the throw */
    }
    if (orbThrowHook != NULL) {
        orbThrowHook(0);
    }
    OSReport("orb throw: done, orb on space %d\n", space);
    return TRUE;
}

/* ---- Item Style Shop (v17z330, Kyle 2026-12-16: each style uses items the way its game did) ----------
   Mario Party 4's shops have nothing to throw onto spaces, so under Item Style Shop a space or roadblock orb
   is used at once on a rival the player picks: the camera goes to the rival, who gets the orb's own MP7 scene
   as if they had landed on the user's space (space orbs, Orb7MasuExec) or walked into it (roadblocks,
   Orb7TrapExec; a Zap stays on for the rival's next move, a Warp Pipe sends them back to where their last
   turn began). Orb Hut (and later Capsule Machine) keep MP7's throw. */
BOOL OrbThrowStyleOn(void)
{
    return GWItemStyleGet() != GW_ITEM_STYLE_SHOP;
}

static char orbRivalText[256];

/* the CPU's rival: the most Stars, then the most coins */
static s32 OrbRivalComPick(s32 player)
{
    s32 best = -1;
    s32 bestValue = -1;
    s32 value;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i == player || (GWTeamGet() && GWPlayerTeamGet(i) == GWPlayerTeamGet(player))) {
            continue;
        }
        value = GWPlayer[i].stars * 1000 + BoardPlayerCoinsGet(i);
        if (value > bestValue) {
            bestValue = value;
            best = i;
        }
    }
    return best;
}

/* which rival: a choice of their names, then Cancel; the player, or -1 */
static s32 OrbRivalPick(s32 player, s32 orb)
{
    s32 rivals[4];
    s32 num = 0;
    s32 com = -1;
    s32 choice;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i == player || (GWTeamGet() && GWPlayerTeamGet(i) == GWPlayerTeamGet(player))) {
            continue;
        }
        rivals[num++] = i;
    }
    if (num == 0) {
        return -1;
    }
    orbRivalText[0] = 0;
    OrbTextCat(orbRivalText, sizeof(orbRivalText), "Use the \x1E\x05");
    OrbTextCat(orbRivalText, sizeof(orbRivalText), OrbNameGet(orb));
    OrbTextCat(orbRivalText, sizeof(orbRivalText), " Orb\x1E\x08 on which rival?");
    for (i = 0; i < num; i++) {
        char row[4];

        row[0] = 0x0F;
        row[1] = 0x1F;
        row[2] = (char)(i + 1);
        row[3] = 0;
        OrbTextCat(orbRivalText, sizeof(orbRivalText), "\n");
        OrbTextCat(orbRivalText, sizeof(orbRivalText), row);
    }
    OrbTextCat(orbRivalText, sizeof(orbRivalText), "\n\x0F" "Cancel");
    choice = 0;
    if (GWPlayer[player].com) {
        com = OrbRivalComPick(player);
        for (i = 0; i < num; i++) {
            if (rivals[i] == com) {
                choice = i;
            }
        }
    }
    BoardWinCreateChoice(2, (uintptr_t)orbRivalText, -1, choice);
    for (i = 0; i < num; i++) {
        BoardWinInsertMesSet(GWPlayer[rivals[i]].character, i);
    }
    if (GWPlayer[player].com) {
        BoardComKeySetUp(); /* the cursor already sits on its pick: only A */
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    choice = BoardWinChoiceGet();
    if (choice < 0 || choice >= num) {
        return -1;
    }
    return rivals[choice];
}

BOOL OrbRivalUseExec(s32 player, s32 orb)
{
    s32 rival = OrbRivalPick(player, orb);
    s32 space;

    if (rival < 0) {
        return FALSE;
    }
    OSReport("orb rival use: player %d orb 0x%x on player %d\n", player, orb, rival);
    space = GWPlayer[rival].space_curr;
    BoardCameraTargetPlayerSet(rival);
    BoardCameraMotionWait();
    if (OrbKindGet(orb) == ORB_KIND_SPACE) {
        Orb7MasuExec(rival, player, orb);
    }
    else if (!OrbPassTrapSafe(rival, space, orb)) {
        Orb7TrapExec(rival, orb, space, orbTurnStart[rival & 3]);
    }
    BoardPlayerIdleSet(rival);
    return TRUE;
}

/* ---- CPU orb choice: MP7 capsule.c MBCapsuleSelectComGet + MBCapsuleSelectComResultGet (mode 0) +
   CapsuleComPathCheck + MBMasuTypeSearch, 1:1 where MP4 has the same thing.
   Weights and condition bytes per character: com.c comOrbPreferTbl (MP7 CapsuleComSelData).
   MP7's board hooks (CapsuleSelectComGetHook, bits for Cannon/Snack/Lakitu/Bob-omb) exist only on MP7's
   own boards; with no hook MP7 keeps the table weight, and so does this port. Snack is only kept on
   Pyramid Park (the only board where it does anything), Lakitu/Bandit are not ported (weight 0).
   capsuleSearchBackF (Tweester/Thwomp/Warp Pipe thrown behind) is written to player 0's slot only in
   MP7 (stw to the array base), so it never reaches PosSetComMain for CPUs in slots 2-4: not ported. */

static BOOL OrbComRival(s32 player, s32 other)
{
    if (other < 0 || other >= 4) {
        return FALSE;
    }
    if (GWTeamGet()) {
        return GWPlayerCfg[other].group != GWPlayerCfg[player].group;
    }
    return other != player;
}

/* CapsuleComPathCheck: up to 'len' counted spaces ahead along every branch (MP7 walks the branches
   one by one with its own stack; so does this, no recursion, small stacks on the board processes).
   type 0 = a rival's Thwomp, 1 = any rival roadblock, 2 = a rival roadblock or space orb,
   3 = a rival standing on the path. TRUE = found. */
static s16 orbComStackSpace[256];
static s8 orbComStackLeft[256];
static u8 orbComSeen[256];

static BOOL OrbComPathFound(s32 player, s32 space, s32 type)
{
    s32 orb = OrbMasuGet(space);
    s32 owner = OrbMasuOwnerGet(space);
    s32 kind = (orb == ORB_NONE) ? -1 : OrbKindGet(orb);
    s32 p;

    if (Orb6On()) { /* MP6 CapCheckComPath: no owner check; type 2 = anyone else standing there */
        switch (type) {
            case 0:
                return kind == ORB_KIND_ROADBLOCK && orb == ORB6_THWOMP;
            case 1:
                return kind == ORB_KIND_ROADBLOCK;
            case 2:
                for (p = 0; p < 4; p++) {
                    if (p != player && GWPlayer[p].space_curr == space) {
                        return TRUE;
                    }
                }
                return FALSE;
            default:
                return FALSE;
        }
    }
    switch (type) {
        case 0:
            return kind == ORB_KIND_ROADBLOCK && orb == ORB_THWOMP && OrbComRival(player, owner);
        case 1:
            return kind == ORB_KIND_ROADBLOCK && OrbComRival(player, owner);
        case 2:
            return (kind == ORB_KIND_ROADBLOCK || kind == ORB_KIND_SPACE) && OrbComRival(player, owner);
        default:
            for (p = 0; p < 4; p++) {
                if (OrbComRival(player, p) && GWPlayer[p].space_curr == space) {
                    return TRUE;
                }
            }
            return FALSE;
    }
}

static BOOL OrbComPathCheck(s32 player, s32 len, s32 type)
{
    s32 sp = 0;
    s32 count = BoardSpaceCountGet(0);
    s32 space;
    s32 left;
    s32 next;
    s32 i;
    BoardSpace *data;

    memset(orbComSeen, 0, sizeof(orbComSeen));
    space = GWPlayer[player].space_curr;
    if (space <= 0 || space >= 256) {
        return FALSE;
    }
    orbComSeen[space] = 1;
    orbComStackSpace[sp] = space;
    orbComStackLeft[sp] = len;
    sp++;
    while (sp > 0) {
        sp--;
        space = orbComStackSpace[sp];
        left = orbComStackLeft[sp];
        if (left <= 0) {
            continue;
        }
        data = BoardSpaceGet(0, space);
        if (data == NULL) {
            continue;
        }
        for (i = 0; i < data->link_cnt; i++) {
            next = data->link[i];
            if (next <= 0 || next > count || next >= 256 || orbComSeen[next]) {
                continue;
            }
            orbComSeen[next] = 1;
            if (OrbComPathFound(player, next, type)) {
                return TRUE;
            }
            if (sp < 256) {
                orbComStackSpace[sp] = next;
                orbComStackLeft[sp] = OrbSpaceCounts(next) ? left - 1 : left;
                sp++;
            }
        }
    }
    return FALSE;
}

/* MBMasuTypeSearch: counted spaces forward to the nearest wanted space (shortest way), -1 = none.
   want 7 = the Star (MP4: the current Star space), want 3 = "?" Happening (MP4 type 6). */
static s32 OrbComTypeSearch(s32 from, s32 want)
{
    static s16 queue[256];
    static s16 dist[256];
    s32 head = 0;
    s32 tail = 0;
    s32 star = -1;
    s32 count = BoardSpaceCountGet(0);
    BoardSpace *data;
    s32 cur;
    s32 next;
    s32 i;

    if (want == 7) {
        if (GWBoardStarHiddenCheck()) {
            return -1;
        }
        star = BoardSpaceStarGetCurr();
        if (star <= 0) {
            return -1;
        }
    }
    for (i = 0; i < 256; i++) {
        dist[i] = -1;
    }
    if (from <= 0 || from >= 256) {
        return -1;
    }
    dist[from] = 0;
    queue[tail++] = from;
    while (head < tail) {
        cur = queue[head++];
        data = BoardSpaceGet(0, cur);
        if (data == NULL) {
            continue;
        }
        for (i = 0; i < data->link_cnt; i++) {
            next = data->link[i];
            if (next <= 0 || next > count || next >= 256 || dist[next] >= 0) {
                continue;
            }
            dist[next] = dist[cur] + (OrbSpaceCounts(next) ? 1 : 0);
            if (want == 7 ? next == star
                          : (Orb6MasuTypeGet(next) >= 0 ? Orb6MasuTypeGet(next) == want /* v17z316 MP6 board: MP6 types */
                                                       : (want == 3 && BoardSpaceTypeGet(0, next) == 6))) {
                return dist[next];
            }
            if (tail < 256) {
                queue[tail++] = next;
            }
        }
    }
    return -1;
}

static s32 OrbComHeldNum(s32 player)
{
    s32 n = 0;
    s32 i;

    for (i = 0; i < 3; i++) {
        if (ORB_OF_ITEM(GWPlayer[player].items[i]) != ORB_NONE) {
            n++;
        }
    }
    return n;
}

/* MBCapsuleSelectComResultGet(orb, player, 0) */
static s32 OrbComResultGet(s32 player, s32 orb)
{
    s32 weight = BoardComOrbWeightGet(player, orb);
    s32 cond = BoardComOrbCondGet(player, orb);
    s32 starDist;
    s32 d;
    s32 p;

    if (weight < 0) {
        return 0;
    }
    starDist = OrbComTypeSearch(GWPlayer[player].space_curr, 7);
    switch (orb) {
        case ORB_SUPER_SHROOM:
            if (cond == 0x2A && OrbComPathCheck(player, 15, 0)) {
                weight = 0;
            }
            break;
        case ORB_SLOW_SHROOM:
            d = OrbComTypeSearch(GWPlayer[player].space_curr, 3);
            if (d >= 1 && d <= 10) {
                if (cond == 0x61) {
                    weight = 80;
                }
                else if (cond == 0x62) {
                    weight = 50;
                }
            }
            break;
        case ORB_METAL_MUSHROOM:
            if (cond == 0x2A && OrbComPathCheck(player, 10, 1)) {
                weight = 80;
            }
            break;
        case ORB_FLUTTER:
            /* MP7 board 5 = Bowser's Enchanted Inferno; the 10-coin case (GwSystem+9 == 4) has no MP4 twin */
            if (!GWTeamGet() && GWBoardCustomGet() == GW_BOARD_CUSTOM_INFERNO && GWPlayer[player].stars >= 1) {
                weight = 0;
                break;
            }
            if (BoardPlayerCoinsGet(player) < 20) {
                weight = 0;
                break;
            }
            if (cond == 0x61) {
                if (GWSystem.turn >= GWSystem.max_turn - 5) {
                    weight = 80;
                }
            }
            else if (cond == 0x62) {
                for (p = 0; p < 4; p++) {
                    d = OrbComTypeSearch(GWPlayer[p].space_curr, 7);
                    if (d >= 1 && d <= 5) {
                        weight = 80;
                    }
                }
            }
            break;
        case ORB_SNACK:
            if (GWPlayer[player].stars <= 0) {
                weight = 0;
            }
            else if (GWBoardCustomGet() != GW_BOARD_CUSTOM_PYRAMID) {
                weight = 0; /* MP4 boards: the Snack does nothing (see above) */
            }
            break;
        case ORB_LAKITU:
        case ORB_BANDIT:
            /* MP7: Lakitu 80 with the board hook's bit 4 (Neon Heights), Bandit the table weight; here both
               only where the board plays them (Neon Heights / Windmillville, MP7 star style) */
            if (!OrbBoardOrbUsable(orb)) {
                weight = 0;
            }
            else if (orb == ORB_LAKITU && orbBoardOrbHook(player, ORB_LAKITU, 0, -1) < 0) {
                weight = 0; /* no chest left to take */
            }
            break;
        case ORB_CHAR_PANGORO:
            /* Circle Throw: only with a rival standing up to 6 spaces ahead (a roll of 1-10 reaches) */
            {
                s32 k;
                s32 r;
                BOOL ahead = FALSE;

                orbThrowAll = TRUE;
                orbThrowNum = 0;
                OrbThrowWalk(GWPlayer[player].space_curr, 6, 1, 0, 0);
                orbThrowAll = FALSE;
                for (k = 0; k < orbThrowNum; k++) {
                    for (r = 0; r < 4; r++) {
                        if (r != player && GWPlayer[r].space_curr == orbThrowList[k]) {
                            ahead = TRUE;
                        }
                    }
                }
                if (!ahead) {
                    weight = 0;
                }
            }
            break;
        case ORB_KAMEK:
            if (cond == 0x2A && GWSystem.turn >= 10) {
                weight = 50;
            }
            break;
        case ORB_TOADY:
            if (cond == 0x2A) {
                for (p = 0; p < 4; p++) {
                    if (OrbComHeldNum(p) > 0) { /* MP7 counts the user too */
                        weight = 80;
                    }
                }
            }
            break;
        case ORB_PINK_BOO:
            if (cond == 0x2A) {
                for (p = 0; p < 4; p++) {
                    if (GWPlayer[p].stars > 0) {
                        weight = 80;
                    }
                }
            }
            break;
        case ORB_TWEESTER:
        case ORB_THWOMP:
        case ORB_WARP_PIPE:
            if (cond == 0x2A && starDist >= 1 && starDist <= 5) {
                weight = 80;
            }
            break;
        case ORB_FIREBALL:
            if (cond == 0x2A && OrbComPathCheck(player, 10, 3)) {
                weight = 100;
            }
            break;
        case ORB_FLOWER:
            if (cond == 0x2A && OrbComPathCheck(player, 10, 1)) {
                weight = 80;
            }
            break;
        case ORB_EGG:
            if (cond == 0x2A && OrbComPathCheck(player, 10, 2)) {
                weight = 80;
            }
            break;
        case ORB_MAGIC:
            if (cond == 0x2A && OrbComPathCheck(player, 20, 1)) {
                weight = 80;
            }
            break;
        case ORB_TRIPLE_SHROOM:
            if (cond == 0x2A && starDist >= 20) {
                weight = 80;
            }
            break;
        default:
            break;
    }
    return weight;
}

/* MP6 capsuleChanceTbl (capsule.s): per orb, for MP6 characters 0-10 (GwPlayer char, 10 and up = 10), the chance and
   the condition byte (0x20 plain, 0x2A, 0x61, 0x62) */
typedef struct orb6_com_chance {
    s16 orb;
    s16 chance[11];
    u8 cond[11];
} ORB6COMCHANCE;

static const ORB6COMCHANCE orb6ComChanceTbl[] = {
    { 0x00, { 50, 50, 30, 50, 10, 30, 30, 30, 10, 50, 50 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x01, { 50, 50, 10, 30, 30, 30, 10, 30, 30, 30, 30 }, { 42, 42, 42, 42, 32, 42, 32, 42, 32, 32, 42 } },
    { 0x02, { 5, 5, 10, 10, 10, 5, 10, 5, 30, 10, 5 }, { 98, 98, 98, 98, 32, 97, 32, 97, 32, 32, 97 } },
    { 0x03, { 0, 0, 0, 0, 0, 0, 30, 0, 0, 30, 0 }, { 42, 42, 42, 42, 42, 42, 32, 42, 42, 32, 42 } },
    { 0x04, { 10, 30, 30, 10, 50, 10, 50, 50, 30, 50, 30 }, { 32, 42, 42, 32, 32, 42, 32, 42, 42, 32, 42 } },
    { 0x05, { 30, 30, 10, 50, 10, 30, 10, 10, 50, 10, 10 }, { 32, 42, 32, 32, 32, 32, 32, 42, 32, 32, 42 } },
    { 0x06, { 30, 50, 30, 50, 30, 30, 10, 50, 10, 10, 30 }, { 42, 42, 42, 42, 42, 42, 32, 42, 42, 42, 42 } },
    { 0x0A, { 10, 30, 50, 10, 30, 10, 30, 50, 10, 30, 30 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x0B, { 10, 30, 30, 30, 10, 10, 50, 30, 50, 50, 50 }, { 32, 42, 42, 42, 32, 32, 32, 42, 32, 32, 42 } },
    { 0x0C, { 10, 30, 50, 10, 30, 10, 30, 30, 10, 50, 30 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x0D, { 30, 10, 10, 50, 10, 30, 50, 10, 30, 10, 10 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x0F, { 10, 10, 30, 10, 10, 50, 50, 10, 10, 30, 10 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x10, { 10, 10, 10, 10, 30, 50, 30, 10, 50, 10, 10 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x11, { 30, 10, 10, 30, 10, 50, 30, 30, 10, 10, 30 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x14, { 50, 30, 50, 10, 50, 10, 10, 10, 10, 50, 50 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x15, { 10, 30, 50, 10, 30, 50, 30, 10, 10, 50, 50 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x16, { 50, 10, 10, 30, 50, 30, 10, 10, 50, 30, 10 }, { 32, 42, 32, 32, 32, 42, 32, 42, 32, 32, 42 } },
    { 0x17, { 30, 50, 10, 30, 50, 10, 10, 10, 30, 30, 10 }, { 32, 42, 42, 32, 32, 32, 32, 42, 32, 32, 42 } },
    { 0x18, { 30, 30, 10, 30, 50, 10, 10, 30, 30, 10, 10 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x19, { 30, 10, 10, 50, 10, 10, 50, 10, 30, 10, 10 }, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } },
    { 0x1E, { 30, 50, 30, 30, 30, 50, 10, 50, 30, 10, 50 }, { 42, 32, 42, 32, 42, 42, 32, 32, 32, 32, 32 } },
    { 0x1F, { 10, 50, 30, 30, 10, 30, 10, 50, 0, 10, 50 }, { 42, 32, 42, 32, 42, 42, 32, 32, 32, 32, 32 } },
    { -1 }
};

/* MP6's character number for the chance table (MP4 heroes / guests; DK and the rest use the last column, as MP6
   clamps anything past 10) */
static s32 Orb6ComCharGet(s32 player)
{
    static const s8 heroes[8] = { 0, 1, 2, 3, 4, 10, 5, 6 };
    s32 c = GWPlayer[player].character;

    switch (CharGuestGet(c)) {
        case CHAR_GUEST_NONE:
            return (c >= 0 && c < 8) ? heroes[c] : 10;
        case CHAR_GUEST_TOAD:
            return 7;
        case CHAR_GUEST_BOO:
            return 8;
        case CHAR_GUEST_KOOPAKID:
            return 9;
        default:
            return 10;
    }
}

/* MP6 mbCapSelectMasuBackNum: throw targets behind the player */
static s32 Orb6ComBackNum(s32 player)
{
    return Orb7PosBackNum(player);
}

/* MP6 mbCapComChanceGet(orb, player, mode): mode 0 the chance, 1 the table's, 2 100 - the chance; -1 not in the
   table. Sets the CPU's "throw behind" flag for Tweester / Thwomp (capsuleSelectComBack). */
static s32 Orb6ComChanceGet(s32 player, s32 orb, s32 mode)
{
    const ORB6COMCHANCE *row;
    s32 c = Orb6ComCharGet(player);
    s32 chance;
    s32 cond;
    s32 star;
    s32 d1;
    s32 d2;
    s32 d3;
    s32 p;

    Orb7PosSetComBackSet(player, FALSE);
    for (row = orb6ComChanceTbl; row->orb != -1 && row->orb != orb; row++) {
    }
    if (row->orb < 0) {
        return -1;
    }
    chance = row->chance[c];
    cond = row->cond[c];
    star = OrbComTypeSearch(GWPlayer[player].space_curr, 7);
    switch (orb) {
        case ORB6_SUPER_SHROOM:
            if (cond == 0x2A && OrbComPathCheck(player, 15, 0)) {
                chance = 0;
            }
            break;
        case ORB6_SLUGGISH_SHROOM:
            /* the nearest "?" (MP6 type 3), Duel (5) or Chance Time (4) space 1-10 ahead (MP6 node types on the MP6
               boards; elsewhere only MP4's Happening stands for "?") */
            d1 = OrbComTypeSearch(GWPlayer[player].space_curr, 3);
            d2 = OrbComTypeSearch(GWPlayer[player].space_curr, 5);
            d3 = OrbComTypeSearch(GWPlayer[player].space_curr, 4);
            if ((d1 >= 1 && d1 <= 10) || (d2 >= 1 && d2 <= 10) || (d3 >= 1 && d3 <= 10)) {
                if (cond == 0x61) {
                    chance = 80;
                }
                else if (cond == 0x62) {
                    chance = 50;
                }
            }
            break;
        case ORB6_METAL_MUSHROOM:
            if (cond == 0x2A && OrbComPathCheck(player, 10, 1)) {
                chance = 80;
            }
            break;
        case ORB6_BULLET_BILL:
            if (cond == 0x2A) {
                for (p = 0; p < 4; p++) {
                    if (p != player && GWPlayer[p].space_curr == GWPlayer[player].space_curr) {
                        break;
                    }
                }
                if (p >= 4 && !OrbComPathCheck(player, 10, 2)) {
                    chance = 0;
                }
            }
            if (star >= 1 && star <= 10) {
                chance = 0;
            }
            break;
        case ORB6_WARP_PIPE:
            if (cond == 0x2A) {
                for (p = 0; p < 4; p++) {
                    if (p != player) {
                        d1 = OrbComTypeSearch(GWPlayer[p].space_curr, 7);
                        if (d1 >= 1 && d1 <= 10) {
                            break;
                        }
                    }
                }
                if (p < 4) {
                    chance = 80;
                }
            }
            break;
        case ORB6_FLUTTER:
            if (cond == 0x2A && BoardPlayerCoinsGet(player) <= 20) {
                chance = 0;
            }
            break;
        case ORB6_GOOMBA:
            if (cond == 0x2A && BoardPlayerCoinsGet(player) < 10) {
                chance = 0;
            }
            break;
        case ORB6_TWEESTER:
        case ORB6_THWOMP:
            if (cond == 0x2A && star >= 0 && star <= 5 && Orb6ComBackNum(player) > 0) {
                chance = 80;
                Orb7PosSetComBackSet(player, TRUE);
            }
            break;
        case ORB6_SNACK:
        case ORB6_BOO_AWAY:
            if (cond == 0x2A && OrbCount(player) >= ORB_HOLD_MAX) {
                chance = 30;
            }
            if (mode == 0 && OrbCount(player) < ORB_HOLD_MAX) {
                chance = 0;
            }
            if (mode == 2 && OrbCount(player) < ORB_HOLD_MAX) {
                chance = 100;
            }
            break;
        default:
            break;
    }
    switch (mode) {
        case 0:
            return chance;
        case 1:
            return row->chance[c];
        case 2:
            return 100 - chance;
        default:
            return 0;
    }
}

/* MP6 mbCapSelectComGet(player, orbs, num): the slot a CPU uses at the Dice Block, -1 = roll without one */
static s32 Orb6ComUseGet(s32 player)
{
    s32 slotTbl[3];
    s32 orbTbl[3];
    s32 weightTbl[3];
    BOOL backTbl[3];
    s32 num = 0;
    s32 total = 0;
    s32 count = 0;
    s32 kind;
    s32 i;
    s32 j;
    s32 t;
    float pick;

    for (i = 0; i < 3; i++) {
        t = ORB_OF_ITEM(GWPlayer[player].items[i]);
        if (t != ORB_NONE) {
            slotTbl[num] = i;
            orbTbl[num] = t;
            num++;
        }
    }
    if (num <= 0) {
        return -1;
    }
    /* last turn, 20 coins or more: the Flutter */
    if (GWSystem.turn >= GWSystem.max_turn && BoardPlayerCoinsGet(player) >= 20) {
        for (i = 0; i < num; i++) {
            if (orbTbl[i] == ORB6_FLUTTER) {
                return GWPlayer[player].items[slotTbl[i]];
            }
        }
    }
    if (OrbCount(player) < ORB_HOLD_MAX && 100.0f * BoardRandFloat() < 30.0f) {
        return -1;
    }
    for (i = 0; i < num; i++) {
        weightTbl[i] = Orb6ComChanceGet(player, orbTbl[i], 0);
        backTbl[i] = Orb7PosComBackGet(player);
        kind = OrbKindGet(orbTbl[i]);
        if ((kind == ORB_KIND_SPACE || kind == ORB_KIND_ROADBLOCK) && Orb7PosTargetNum(player) <= 0) {
            weightTbl[i] = 0;
        }
        if (!Orb6Ported(orbTbl[i]) || kind == ORB_KIND_PASSIVE) {
            weightTbl[i] = 0; /* project safety: a scene not in yet; Snack / Boo-away work by themselves */
        }
    }
    for (i = 0; i < num; i++) {
        for (j = i + 1; j < num; j++) {
            if (weightTbl[i] < weightTbl[j]) {
                t = weightTbl[i]; weightTbl[i] = weightTbl[j]; weightTbl[j] = t;
                t = orbTbl[i]; orbTbl[i] = orbTbl[j]; orbTbl[j] = t;
                t = slotTbl[i]; slotTbl[i] = slotTbl[j]; slotTbl[j] = t;
                t = backTbl[i]; backTbl[i] = backTbl[j]; backTbl[j] = t;
            }
        }
    }
    for (i = 0; i < num; i++) {
        if (weightTbl[i] > 0) {
            total += weightTbl[i];
            count++;
        }
    }
    if (count <= 0) {
        return -1;
    }
    pick = total * BoardRandFloat();
    for (i = 0; i < count; i++) {
        pick -= weightTbl[i];
        if (pick <= 0.0f) {
            break;
        }
    }
    if (i >= count) {
        return -1;
    }
    Orb7PosSetComBackSet(player, backTbl[i]);
    return GWPlayer[player].items[slotTbl[i]];
}

/* MBCapsuleSelectComGet: the orb item a CPU uses at the Dice Block, -1 = roll without one */
s32 OrbComUseGet(s32 player)
{
    s32 slotTbl[3];
    s32 orbTbl[3];
    s32 weightTbl[3];
    s32 num = 0;
    s32 total;
    s32 count;
    s32 kind;
    s32 i;
    s32 j;
    s32 t;
    float pick;

    if (Item5On()) {
        return Item5ComUseGet(player); /* MP5 capsules (item5com.c) */
    }
    if (Orb6On()) {
        return Orb6ComUseGet(player); /* v17z316 */
    }

    for (i = 0; i < 3; i++) {
        t = ORB_OF_ITEM(GWPlayer[player].items[i]);
        if (t != ORB_NONE) {
            slotTbl[num] = i;
            orbTbl[num] = t;
            num++;
        }
    }
    if (num <= 0) {
        return -1;
    }
    /* last turn, 20 coins or more: the Flutter Orb */
    if (GWSystem.turn >= GWSystem.max_turn && BoardPlayerCoinsGet(player) >= 20) {
        for (i = 0; i < num; i++) {
            if (orbTbl[i] == ORB_FLUTTER) {
                return GWPlayer[player].items[slotTbl[i]];
            }
        }
    }
    if (num < ORB_HOLD_MAX && 100.0f * BoardRandFloat() < 30.0f) {
        return -1;
    }
    for (i = 0; i < num; i++) {
        weightTbl[i] = OrbComResultGet(player, orbTbl[i]);
        kind = OrbKindGet(orbTbl[i]);
        if (OrbEffectGet(player) != ORB_EFFECT_NONE && kind == ORB_KIND_SELF) {
            weightTbl[i] = 0;
        }
        if ((kind == ORB_KIND_SPACE || kind == ORB_KIND_ROADBLOCK) && OrbThrowStyleOn() && Orb7PosTargetNum(player) <= 0) {
            weightTbl[i] = 0;
        }
        if (orbTbl[i] == ORB_KOOPA_KID || (kind == ORB_KIND_CHAR && OrbEffectGet(player) != ORB_EFFECT_NONE)) {
            weightTbl[i] = 0; /* project safety: one lasting effect at a time, Koopa Kid orb not in MP7's table */
        }
    }
    /* MP7 sorts by weight, highest first (plain exchange sort) */
    for (i = 0; i < num; i++) {
        for (j = i + 1; j < num; j++) {
            if (weightTbl[i] < weightTbl[j]) {
                t = weightTbl[i]; weightTbl[i] = weightTbl[j]; weightTbl[j] = t;
                t = orbTbl[i]; orbTbl[i] = orbTbl[j]; orbTbl[j] = t;
                t = slotTbl[i]; slotTbl[i] = slotTbl[j]; slotTbl[j] = t;
            }
        }
    }
    total = 0;
    count = 0;
    for (i = 0; i < num; i++) {
        if (weightTbl[i] > 0) {
            total += weightTbl[i];
            count++;
        }
    }
    if (count <= 0) {
        return -1;
    }
    pick = total * BoardRandFloat();
    for (i = 0; i < count; i++) {
        pick -= weightTbl[i];
        if (pick <= 0.0f) {
            break;
        }
    }
    if (i >= count || weightTbl[i] <= 0) {
        return -1;
    }
    return GWPlayer[player].items[slotTbl[i]];
}

/* ---- orbs on the board ------------------------------------------------------------------------- */

static void OrbCoinsMove(s32 from, s32 to, s32 coins)
{
    s32 i;

    if (coins > BoardPlayerCoinsGet(from)) {
        coins = BoardPlayerCoinsGet(from);
    }
    for (i = 0; i < coins; i++) {
        BoardPlayerCoinsAdd(from, -1);
        if (to >= 0 && to < 4) {
            BoardPlayerCoinsAdd(to, 1);
        }
        HuAudFXPlay(0xE);
        HuPrcSleep(3);
    }
    HuAudFXPlay(0xF);
}

static void OrbSayf(const char *a, s32 num, const char *b)
{
    orbUseText[0] = 0;
    OrbTextCat(orbUseText, sizeof(orbUseText), a);
    if (num >= 0) {
        OrbTextNumCat(orbUseText, sizeof(orbUseText), num);
    }
    OrbTextCat(orbUseText, sizeof(orbUseText), b);
    OrbTextCat(orbUseText, sizeof(orbUseText), "\xFF"); /* v17z247: wait for A, like MP4 message data */
    BoardWinCreate(2, (uintptr_t)orbUseText, -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* Landing (space.c BowserHook_SpaceLand, before MP4's own space event). TRUE = the orb's event
   replaced the space's own one (MP7 MBMasuWalkEndEvent: the owner's own space pays 5 coins instead). */
/* MP5 boards thread 12-21: a board's own landing (MP5 MBMasuWalkEndExec under MP5 rules), before everything below;
   TRUE = it ran the space's events. NULL at board end */
static BOOL (*boardLandPreHook)(s32 player, s32 space);

void BoardLandPreHookSet(BOOL (*func)(s32 player, s32 space))
{
    boardLandPreHook = func;
}

BOOL OrbLandExec(s32 player, s32 space)
{
    s32 orb = OrbMasuGet(space);
    s32 owner = OrbMasuOwnerGet(space);
    s32 i;

    if (boardLandPreHook != NULL && boardLandPreHook(player, space)) {
        return TRUE;
    }

    if (!OrbItemsOn()) {
        return Mp3LandExec(player, space); /* Mario Party 3 boards: their own space events (mp3board.c) */
    }
    if (Item5On()) {
        return Item5LandExec(player, space); /* MP5 capsule spaces (item5.c) */
    }
    if (orbTurnFlag[player & 3] & ORB_TURN_FLOWER) {
        Orb7FlowerEnd(player); /* MP7 MBFlowerMain */
    }
    OrbEggEnd(player);
    if (orbMagicMoving & (1 << (player & 3))) {
        orbMagicMoving &= ~(1 << (player & 3)); /* MP7 MBBikkuriEnd */
        Orb7BikkuriEnd(player);
    }
    if (OrbEffectGet(player) == ORB_EFFECT_FIREBALL) {
        /* MP7: the landing space is shot too, then MBSpFireEnd pays the walker */
        Orb7SpFireMain(player, GWPlayer[player].space_curr);
        Orb7SpFireEnd(player);
    }
    if (orbMovedTo[player & 3] > 0) {
        s32 moved = orbMovedTo[player & 3];

        orbMovedTo[player & 3] = 0;
        if (moved == GWPlayer[player].space_curr && moved != space) {
            BoardSpaceLandExec(player, moved); /* MP7 MBCapsuleEventSet: the event of the space they were moved to */
            return TRUE;
        }
    }
    if (OrbEffectGet(player) == ORB_EFFECT_BANANA) {
        OrbBananaClear();
    }
    if (OrbEffectGet(player) == ORB_EFFECT_SWORD) {
        OrbLnEndLineStart(player); /* v17z326: a 1-space last move says it as he lands */
        OrbFlyLand(player);
        OrbLnEndLineWait(); /* ...and the space's event waits until he has said it */
        orbLnEndSaid = FALSE;
    }
    if (OrbEffectGet(player) != ORB_EFFECT_NONE && OrbEffectGet(player) != ORB_EFFECT_CURSE) {
        OrbEffectTurnEnd(player); /* the move of one of its turns is over (MP7 counts lasting orbs per move) */
        /* Kyle 12-11 end line: v17z326 plays it before the landing (OrbLnEndLineStart) */
    }
    if (orbTurnFlag[player & 3] & ORB_TURN_METAL) {
        Orb7PlayerMetalSet(player, FALSE); /* MP7: the metal look fades out */
    }
    orbTurnFlag[player & 3] = 0; /* Metal, Flower, Egg: this move only */
    Orb7ZapEnd(player);
    if (Orb6On()) {
        Orb6MoveEnd(player); /* MP6 PlayerTurn after PlayerMoveCall: mbPlayerMetalSet / mbPlayerBiriQSet(player, 0) */
    }
    if (OrbSpaceIs(space)) {
        return TRUE; /* MP7 type 8: landing on an Orb Space does nothing (MBMasuWalkEndEvent) */
    }
    if (orb == ORB_KOOPA_KID) {
        OrbKoopaKidExec(player);
        return TRUE;
    }
    if (orb == ORB_NONE || OrbKindGet(orb) != ORB_KIND_SPACE) {
        return Mp3LandExec(player, space);
    }
    if (Orb6On()) {
        /* MP6 mbev_CapCall: one's own (in tag matches the team's) space orb does nothing (mbev_CapPlayerCheck) */
        if (owner == player || (GWTeamGet() && owner >= 0 && GWPlayerTeamGet(owner) == GWPlayerTeamGet(player))) {
            return FALSE;
        }
        return Orb6MasuExec(player, owner, orb);
    }
    if (owner == player) {
        OrbSayf("It's your own space! You get ", ORB_CHAR_SPACE_COINS, " coins!");
        for (i = 0; i < ORB_CHAR_SPACE_COINS; i++) {
            BoardPlayerCoinsAdd(player, 1);
            HuAudFXPlay(7);
            HuPrcSleep(3);
        }
        return TRUE;
    }
    /* MP7 MBMasuWalkEndEvent: the orb's own scene (orbmp7.c, capmasu.c port) */
    return Orb7MasuExec(player, owner, orb);
}

/* Passing (space.c BoardSpaceWalkExec, every step): a rival's roadblock fires and is used up (MP7
   MBCapsuleTrapCall), and an Orb Space hands out an orb (MP7 MBMasuCapsuleEvent). */
/* MBCapsuleRemoveComGet: the CPU throws away the orb it would least like to use
   (MBCapsuleSelectComResultGet mode 2 = 100 - the use weight; 0 for an orb not in the table), the first
   of the best */
static s32 OrbComRemoveGet(s32 player, s32 orb)
{
    s32 list[ORB_HOLD_MAX + 1];
    s32 val;
    s32 best = -1;
    s32 bestVal = -1;
    s32 n = 0;
    s32 i;

    for (i = 0; i < ORB_HOLD_MAX; i++) {
        if (OrbGetSlot(player, i) != ORB_NONE) {
            list[n++] = OrbGetSlot(player, i);
        }
    }
    list[n++] = orb;
    for (i = 0; i < n; i++) {
        if (Orb6On()) { /* MP6 mbCapSelectDeleteComGet: the highest 100 - chance */
            val = Orb6ComChanceGet(player, list[i], 2);
        }
        else {
            val = (BoardComOrbWeightGet(player, list[i]) < 0) ? 0 : 100 - OrbComResultGet(player, list[i]);
        }
        if (val > bestVal) {
            bestVal = val;
            best = i;
        }
    }
    return best;
}

/* MBMasuCapsuleEvent / MBTamagoMain with full hands: 0x1B0039, 0x1B003A, the MBCapsuleRemove ring;
   one held thrown away = the new one is added (happy move, 0x1B003C), else 0x1B003D */
static void OrbGetFull(s32 player, s32 orb)
{
    s32 slot;
    s32 old;
    s32 held = OrbCount(player);

    OrbSayOrb("You got the ", orb, "."); /* 0x1B0039 */
    OrbUseSay("You have too many \x1E\x05Orbs\x1E\x08 to carry.\nYou'll have to throw one away."); /* 0x1B003A */
    slot = Orb7Remove(player, orb, GWPlayer[player].com ? OrbComRemoveGet(player, orb) : -1);
    if (slot >= 0 && slot < held && OrbGetSlot(player, slot) != orb) {
        old = OrbRemoveSlot(player, slot);
        OrbAdd(player, orb);
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        orbUseText[0] = 0;
        OrbTextCat(orbUseText, sizeof(orbUseText), "You chucked the \x1E\x05");
        OrbTextCat(orbUseText, sizeof(orbUseText), OrbNameGet(old));
        OrbTextCat(orbUseText, sizeof(orbUseText), " Orb\x1E\x08\nand got the \x1E\x05");
        OrbTextCat(orbUseText, sizeof(orbUseText), OrbNameGet(orb));
        OrbTextCat(orbUseText, sizeof(orbUseText), " Orb\x1E\x08."); /* 0x1B003C */
        OrbTextCat(orbUseText, sizeof(orbUseText), "\xFF"); /* v17z247: wait for A, like MP4 message data */
        BoardWinCreate(2, (uintptr_t)orbUseText, -1);
        BoardWinWait();
        BoardWinKill();
        BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    else {
        OrbSayOrb("You tossed the ", orb, "."); /* 0x1B003D */
    }
}

/* v17z316: MP6 orbs (orbmp6.c) set and read the move-long flags too (Metal Mushroom: GwPlayer +2 bit 0x4) */
void OrbTurnFlagAdd(s32 player, s32 flag)
{
    orbTurnFlag[player & 3] |= flag;
}

BOOL OrbTurnFlagCheck(s32 player, s32 flag)
{
    return (orbTurnFlag[player & 3] & flag) != 0;
}

/* MP6 boards (w01Dll Clockwork Castle fishing): an orb won with full hands, same remove ring */
void OrbGiveFull(s32 player, s32 orb)
{
    OrbGetFull(player, orb);
}

void OrbWalkExec(s32 player, s32 space)
{
    s32 orb;
    s32 owner;

    if (Orb6On() && Orb6KillerLandStep(player, space)) {
        return; /* MP6 Bullet Bill: the flight already passed everything, this is the landing step */
    }
    if (!OrbItemsOn()) {
        return;
    }
    if (Item5On()) {
        Item5WalkExec(player, space); /* MP5: Bob-omb, Koopa Bank, Bullet Bill */
        return;
    }
    orb = OrbMasuGet(space);
    owner = OrbMasuOwnerGet(space);
    if (OrbEffectGet(player) == ORB_EFFECT_BANANA && OrbSpaceCounts(space)) {
        OrbBananaTake(space);
        BoardPlayerCoinsAdd(player, 1); /* DK grabs the bananas on this space: a coin */
        HuAudFXPlay(7);
    }
    if (OrbEffectGet(player) == ORB_EFFECT_SWORD) {
        /* still to go after this space (player.c counts it down after this call) */
        /* back out of the warp here, unless he finds the next target from this space: then he goes
           straight on to it without showing up in between */
        s32 target = orbSnapTarget;
        BOOL appear = OrbSnapStep(player, space);

        OrbSwordCheck(player, space, GWPlayer[player].roll - (OrbSpaceCounts(space) ? 1 : 0));
        if (appear && orbSnapHidden && orbSnapTarget == target) {
            OrbSnapAppear(player);
        }
        if (GWPlayer[player].roll - (OrbSpaceCounts(space) ? 1 : 0) <= 1) {
            OrbLnEndLineStart(player); /* v17z326: one space to go on the orb's last move */
        }
    }
    if (OrbEffectGet(player) == ORB_EFFECT_THROW && OrbSpaceCounts(space)) {
        OrbCircleThrowCheck(player, space); /* Pangoro: Circle Throw */
    }
    OrbPassFireball(player, space);
    if (orbMagicMoving & (1 << (player & 3))) {
        Orb7BikkuriMain(player, space); /* MP7 MBBikkuriMain */
    }
    if (orbTurnFlag[player & 3] & ORB_TURN_FLOWER) {
        Orb7FlowerStep(player, space); /* MP7 FlowerWalk: on a flower, its coins */
    }
    if (OrbSpaceCounts(space)) {
        Orb7ZapStep(player); /* MP7 MBBiriQShock: a Zap-shocked walker loses 3 coins on every space */
    }
    if (orb != ORB_NONE && (orbTurnFlag[player & 3] & ORB_TURN_EGG)
        && (BoardSpaceTypeGet(0, space) == 1 || BoardSpaceTypeGet(0, space) == 2)) {
        /* MP7 MBTamagoBegin: any orb (his own too) on a blue or red space is eaten */
        OrbPassEgg(player, space); /* eaten before it can do anything */
        orb = OrbMasuGet(space);
    }
    if (Orb6On()) {
        s32 moved = Orb6WalkExec(player, space, OrbSpaceCounts(space)); /* MP6 PlayerMove after each step: Zap shock, roadblocks */

        if (moved > 0) {
            orbMovedTo[player & 3] = moved; /* as MP7's Tweester: player.c still holds the old space */
        }
    }
    else if (orb != ORB_NONE && OrbKindGet(orb) == ORB_KIND_ROADBLOCK && owner != player) {
        BoardPlayerIdleSet(player);
        if (OrbPassTrapSafe(player, space, orb)) {
            return;
        }
        /* MP7 MBCapsuleTrapCall: the roadblock's own scene (orbmp7.c, captrap.c port); it is used up */
        OrbMasuClear(space);
        switch (Orb7TrapExec(player, orb, space, orbTurnStart[player & 3])) {
            case 1:
                GWPlayer[player].roll = 1; /* Thwomp: player.c ends the move on this space */
                return;
            case 2:
                /* moved to another space: the walk goes on from there (ExecJunction reads space_curr), but
                   player.c lands on its own copy of the old space if this was the last step: see OrbLandExec */
                orbMovedTo[player & 3] = GWPlayer[player].space_curr;
                return;
            default:
                return;
        }
    }
    if (OrbSpaceIs(space) && GWSystem.turn < GWSystem.max_turn) {
        orb = OrbSpaceDraw(player);
        if (orb == ORB_NONE) {
            return;
        }
        if (Orb6On()) { /* MP6 mbCapMasuExec */
            OrbStandTake(space);
            Orb6CapMasuExec(player, orb, GWPlayer[player].com ? OrbComRemoveGet(player, orb) : -1);
            return;
        }
        /* MP7 MBMasuCapsuleEvent: the orb on the stand goes, the walker stops, turns to the camera
           (15 frames) and the drawn orb comes down into them (MBCapsulePlayerTake) */
        OrbStandTake(space);
        BoardPlayerIdleSet(player);
        Orb7PlayerRotate(player, 0.0f, 15);
        Orb7CapsulePlayerTake(player, orb);
        if (orb == ORB_KOOPA_KID) { /* 0x28 goes to its own event (MasuCapsuleMinikoopaEvent) */
            Orb7MiniKoopaOrb(player);
            return;
        }
        if (BoardPlayerItemCount(player) >= ORB_HOLD_MAX) {
            OrbGetFull(player, orb); /* MP7 0x1B0039 / 3A, the throw-away ring, 3C / 3D */
            return;
        }
        OrbAdd(player, orb);
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP7 move 9 + voice 0x201 */
        OrbSayOrb("You got the ", orb, "."); /* MP7 0x1B0039 */
        {
            s32 guard;

            for (guard = 0; guard < 300 && !BoardPlayerMotionEndCheck(player); guard++) {
                HuPrcVSleep();
            }
        }
        BoardPlayerIdleSet(player);
    }
}

/* the orbs lying on spaces: their shells, kept in step with the saved list once a frame (ui.c) */
static s16 orbMasuMdl[ORB_MASU_MAX];
static u8 orbMasuMdlSpace[ORB_MASU_MAX];
static s8 orbMasuMdlOrb[ORB_MASU_MAX];
static BOOL orbMasuMdlInit;
static s16 orbStandMdl[ORB_SPACE_MAX];
static s16 orbStandAngle[ORB_SPACE_MAX]; /* MP7 CapsuleMasuObj work 0xC: bob phase, 2 deg a frame */
static u8 orbStandHide[ORB_SPACE_MAX];   /* work 0x14: shrunk away */
static float orbStandSize[ORB_SPACE_MAX]; /* work 0x18: scale, also scales the 100 lift */

/* MBMasuCapsuleEvent: the orb on this Orb Space was just taken (shrunk away at once, grows back later) */
void OrbStandTake(s32 space)
{
    s32 i;

    for (i = 0; i < ORB_SPACE_MAX; i++) {
        if (OrbSpaceGet(i) == space) {
            orbStandHide[i] = TRUE;
            orbStandSize[i] = 0.0f;
            if (orbStandMdl[i] != -1) {
                BoardModelVisibilitySet(orbStandMdl[i], 0);
            }
        }
    }
}

void OrbMasuDispUpdate(void)
{
    Vec pos;
    s32 row;
    s32 i;
    s32 space;
    s32 orb;

    if (!orbMasuMdlInit) {
        for (i = 0; i < ORB_MASU_MAX; i++) {
            orbMasuMdl[i] = -1;
        }
        for (i = 0; i < ORB_SPACE_MAX; i++) {
            orbStandMdl[i] = -1;
        }
        orbMasuMdlInit = TRUE;
    }
    if (Orb6On()) {
        Orb6WalkWatch(); /* MP6 PlayerMove: a rival's roadblock opens as the step to it starts */
    }
    /* the "?" orb floating over every Orb Space = MP7 MBCapsuleMasuObjCreate + CapsuleMasuObjUpdate 1:1:
       capsule.bin 0x26 (a ball centred on its origin), layer 3, looping spin, 100 above the space plus a
       10 bob (2 deg a frame), all times its size; grows in (1/30 a frame) while nobody stands on the
       space, shrinks away (1/15) while another player stands there and on the last turn */
    for (i = 0; i < ORB_SPACE_MAX; i++) {
        space = OrbSpaceGet(i);
        if (space > 0 && OrbItemsOn()) {
            s32 on = FALSE;
            s32 onOther = FALSE;
            s32 j;
            for (j = 0; j < 4; j++) {
                if (GWPlayer[j].space_curr == space) {
                    on = TRUE;
                    if (j != GWSystem.player_curr) {
                        onOther = TRUE;
                    }
                }
            }
            if (orbStandMdl[i] == -1) {
                orbStandMdl[i] = BoardModelCreate(OrbDataNum(Orb6On() ? 0x21 : ORB_FILE_STAND), NULL, 0); /* MP6 mbCapMasuObjCreate: capsule.bin 0x21 */
                BoardModelLayerSet(orbStandMdl[i], 3);
                BoardModelAttrSet(orbStandMdl[i], 0x40000001);
                orbStandAngle[i] = BoardRandMod(360);
                orbStandHide[i] = FALSE;
                orbStandSize[i] = 1.0f;
                if (on || GWSystem.turn >= GWSystem.max_turn) {
                    orbStandHide[i] = TRUE;
                    orbStandSize[i] = 0.0f;
                    BoardModelVisibilitySet(orbStandMdl[i], 0);
                }
            }
            if (orbStandHide[i] && !on && GWSystem.turn < GWSystem.max_turn) {
                BoardModelVisibilitySet(orbStandMdl[i], 1);
                orbStandSize[i] += 1.0f / 30.0f;
                if (orbStandSize[i] >= 1.0f) {
                    orbStandHide[i] = FALSE;
                    orbStandSize[i] = 1.0f;
                }
            }
            if (onOther || GWSystem.turn >= GWSystem.max_turn) {
                orbStandSize[i] -= 1.0f / 15.0f;
                if (orbStandSize[i] <= 0.0f) {
                    BoardModelVisibilitySet(orbStandMdl[i], 0);
                    orbStandHide[i] = TRUE;
                    orbStandSize[i] = 0.0f;
                }
            }
            BoardSpacePosGet(0, space, &pos);
            pos.y += orbStandSize[i] * 100.0f + orbStandSize[i] * (10.0f * sind(orbStandAngle[i]));
            BoardModelPosSetV(orbStandMdl[i], &pos);
            BoardModelScaleSet(orbStandMdl[i], orbStandSize[i], orbStandSize[i], orbStandSize[i]);
            orbStandAngle[i] += 2;
            if (orbStandAngle[i] > 360) {
                orbStandAngle[i] -= 360;
            }
        } else if (orbStandMdl[i] != -1) {
            BoardModelKill(orbStandMdl[i]);
            orbStandMdl[i] = -1;
        }
    }
    for (i = 0; i < ORB_MASU_MAX; i++) {
        space = GWOrbMasuSpace(i);
        orb = (space != 0) ? (GWOrbMasuInfo(i) & 0x3F) : ORB_NONE;
        if (orb != ORB_NONE && OrbMasuImageGet(space, &row) != 0) {
            orb = ORB_NONE; /* MP7: the space itself shows it (OrbMasuImageGet), no shell */
            space = 0;
        }
        if (orbMasuMdl[i] != -1 && (orbMasuMdlSpace[i] != space || orbMasuMdlOrb[i] != orb)) {
            BoardModelKill(orbMasuMdl[i]);
            orbMasuMdl[i] = -1;
        }
        if (orbMasuMdl[i] == -1 && space != 0 && OrbItemsOn()) {
            orbMasuMdl[i] = BoardModelCreate(OrbDataNum(OrbShellFile(orb)), NULL, 0);
            BoardSpacePosGet(0, space, &pos);
            BoardModelPosSet(orbMasuMdl[i], pos.x, pos.y + 40.0f, pos.z);
            orbMasuMdlSpace[i] = space;
            orbMasuMdlOrb[i] = orb;
        }
    }
    if (OrbItemsOn()) {
        OrbAnimUpdate();
    }
}

/* ---- MP7 masu.c MasuDraw / MasuTrapEffDraw: how a space holding a thrown orb looks (Kyle 2026-12-12:
   "use character logos like in mp7 so you can tell who owns the space, and a slight aura on the ones that
   activate by just passing over"). MP7 draws no orb model there: a Space orb (use mode 1, and Koopa Kid's
   0x28) turns the Blue/Red Space into the owner's character space (bmasu.bin 1); a roadblock (use mode 2)
   keeps the space and adds the owner's crest on top (bmasu.bin 2, TEV: colour + crest), and three copies
   of a rounded square (bmasu.bin 9) rise 100 off it every second, red to blue, fading in and out, and
   fading out near the player whose turn it is (MasuTrapColor, MBSinDeg(180 t)). Not ported: MP7's team
   mode pictures (bmasu 3/4); MP4's team battles use the character rows. Without orb.bin 0x71-0x73
   (an orb.bin older than orb-test9) the orb shells float over the spaces as before. ---- */
static ANIMDATA *orbMasuAnim[3]; /* ORB_FILE_MASU_SPACE, _CREST, _TRAP */
static s8 orbMasuAnimState; /* 0 not read yet, 1 ready, -1 missing */
#define ORB_MASU_TRAP_MAX 16
static Mtx orbMasuTrapMtx[ORB_MASU_TRAP_MAX];
static Vec orbMasuTrapPos[ORB_MASU_TRAP_MAX];
static s32 orbMasuTrapNum;
static s16 orbMasuTrapTime;
static s8 orbMasuTrapRow[ORB_MASU_TRAP_MAX]; /* MP6: the owner's row */
static s32 orbMasuLastRow; /* the row OrbMasuImageGet gave last: OrbMasuSpaceTexSet loads its picture */
#define ORB6_MASU_ROWS 13 /* MP6 bmasu.bin 3 */
#define ORB6_FILE_SIL 0x68 /* orb6.bin: new MP6-style silhouettes, 64 x 64 rows (DK Birdo Bowser DryBones Lancelot Pangoro Shadow) */
enum { ORB6_SIL_DK = ORB6_MASU_ROWS, ORB6_SIL_BIRDO, ORB6_SIL_BOWSER, ORB6_SIL_DRYBONES, ORB6_SIL_LANCELOT, ORB6_SIL_PANGORO, ORB6_SIL_SHADOW };

static ANIMDATA *OrbMasuAnimRead(s32 file)
{
    u32 *data = HuDataSelHeapReadNum(OrbDataNum(file), HU_MEMNUM_OVL, HEAP_MODEL);
    s32 i;

    if (data == NULL) {
        return NULL;
    }
    for (i = 0; i < 4 && data[i] == 0; i++) {
    }
    if (i == 4) { /* an orb.bin made before orb-test9: an empty 32-byte file */
        HuMemDirectFree(data);
        return NULL;
    }
    return HuSprAnimRead(data);
}

static BOOL OrbMasuAnimReady(void)
{
    s32 i;

    if (orbMasuAnimState == 0) {
        orbMasuAnimState = -1;
        if (Orb6On()) {
            /* MP6 MasuDispInit (party): masuFileTbl[1] = bmasu.bin 3, the owners' spaces, 13 rows (mp6rt 2048+3) */
            u8 *data = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_MP6RT, 2048 + 3), HU_MEMNUM_OVL, HEAP_MODEL);

            if (data != NULL && data[0] == 0 && data[1] == 0 && data[2] == 0 && data[3] == 0) {
                HuMemDirectFree(data); /* the 4-byte stub: no bmasu.bin in the Deck's MP6 extract */
                data = NULL;
            }
            orbMasuAnim[0] = (data != NULL) ? HuSprAnimRead(data) : NULL;
            orbMasuAnim[1] = OrbMasuAnimRead(ORB6_FILE_SIL); /* NULL in an orb6.bin before test3 (zero stub) */
            orbMasuAnim[2] = NULL;
            if (orbMasuAnim[0] != NULL) {
                orbMasuAnimState = 1;
            }
            else {
                OSReport("orb: mp6rt.bin has no MP6 bmasu.bin 3: MP6 orb shells over the spaces\n");
            }
        }
        else if (OrbItemsOn()) {
            for (i = 0; i < 3; i++) {
                orbMasuAnim[i] = OrbMasuAnimRead(ORB_FILE_MASU_SPACE + i);
            }
            if (orbMasuAnim[0] != NULL && orbMasuAnim[1] != NULL && orbMasuAnim[2] != NULL) {
                orbMasuAnimState = 1;
            }
            else {
                OSReport("orb: orb.bin 0x71-0x73 (MP7 bmasu.bin pictures) missing: orb shells over the spaces\n");
            }
        }
    }
    return orbMasuAnimState == 1;
}

/* v17z261: columns of 16 rows in orb.bin 0x71 (1 before orb-test11, 2 from it) */
static s32 OrbMasuColumns(void)
{
    if (orbMasuAnim[0] == NULL || orbMasuAnim[0]->bmp == NULL || orbMasuAnim[0]->bmp->sizeX < 128) {
        return 1;
    }
    return orbMasuAnim[0]->bmp->sizeX / 64;
}

/* MP6: rows 0-12 are MP6's own picture (orbMasuAnim[0]), 13 on the new silhouettes (orbMasuAnim[1]).
   Turns *row into the row inside its picture and returns that picture's row count. */
static s32 Orb6MasuRowPic(s32 *row)
{
    if (*row >= ORB6_MASU_ROWS && orbMasuAnim[1] != NULL && orbMasuAnim[1]->bmp != NULL) {
        *row -= ORB6_MASU_ROWS;
        return orbMasuAnim[1]->bmp->sizeY / 64;
    }
    return ORB6_MASU_ROWS;
}

static void Orb6MasuTexLoad(s32 row)
{
    HuSprTexLoad(orbMasuAnim[(row >= ORB6_MASU_ROWS && orbMasuAnim[1] != NULL) ? 1 : 0], 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
}

/* TRUE when the new silhouette picture has this row */
static BOOL Orb6SilHas(s32 row)
{
    return orbMasuAnim[1] != NULL && orbMasuAnim[1]->bmp != NULL && row - ORB6_MASU_ROWS < orbMasuAnim[1]->bmp->sizeY / 64;
}

/* texture cell of a row: u0/uw across, v0/vh down (half-texel inset like before) */
void OrbMasuUvGet(s32 row, float *u0, float *uw, float *v0, float *vh)
{
    s32 cols;

    if (Orb6On()) { /* MP6 MasuDraw: texture matrix scale (1, 1/13), moved down row / 13 */
        s32 rows = Orb6MasuRowPic(&row);

        *u0 = 0.0f;
        *uw = 1.0f;
        *v0 = (float)row / rows;
        *vh = 1.0f / rows;
        return;
    }
    cols = OrbMasuColumns();

    *u0 = (float)(row / ORB_MASU_ROWS) / cols;
    *uw = 1.0f / cols;
    if (cols > 1) { /* keep linear filtering off the next column */
        *u0 += 0.5f / (64.0f * cols);
        *uw -= 1.0f / (64.0f * cols);
    }
    *v0 = (float)(row % ORB_MASU_ROWS) / ORB_MASU_ROWS + 0.5f / (64.0f * ORB_MASU_ROWS);
    *vh = 1.0f / ORB_MASU_ROWS - 1.0f / (64.0f * ORB_MASU_ROWS);
}

/* Shadow (Kyle 2026-12-13): TRUE when the space strip has a picture in this row (orb-test12 adds row 19,
 * Shadow's emblem on black; older strips leave it empty). Reads the middle texel of the row (RGB5A3, 4x4 tiles). */
static s32 OrbMasuRowPresent(s32 row)
{
    ANIMBMP *bmp;
    s32 x, y;
    u16 *pix;

    if (orbMasuAnim[0] == NULL || (bmp = orbMasuAnim[0]->bmp) == NULL || bmp->data == NULL || (bmp->dataFmt != ANIM_BMP_RGB5A3 && bmp->dataFmt != ANIM_BMP_RGB5A3_DUPE)) {
        return FALSE;
    }
    x = (row / ORB_MASU_ROWS) * 64 + 32;
    y = (row % ORB_MASU_ROWS) * 64 + 32;
    if (x >= bmp->sizeX || y >= bmp->sizeY) {
        return FALSE;
    }
    pix = (u16 *)bmp->data;
    return pix[((y >> 2) * (bmp->sizeX >> 2) + (x >> 2)) * 16 + (y & 3) * 4 + (x & 3)] != 0;
}

/* ---- MP6 (Items rule "Mario Party 6"): MP6 masu.c MasuDraw. A Space orb's Blue/Red Space shows the owner's
   space (bmasu.bin 3, 13 rows: the character's own row, 11 + team in tag matches). A roadblock leaves the space
   and stands the owner's picture up on it (MasuDisplayListKao: 200 x 200, upright, alpha 0xE0 x the picture's);
   when a player comes within 250 (largest of |dx| |dy| |dz|, nearest by their sum) it grows to 1.5 and fades to
   0xA0 from 150 in. ---- */
static s32 Orb6MasuRowGet(s32 owner)
{
    /* MP4 character -> MP6 row (bmasu.bin 3, checked 12-14): 0 Mario 1 Luigi 2 Peach 3 Yoshi 4 Wario 5 Daisy 6 Waluigi
       7 Toad 8 Boo 9 Koopa Kid 10 Toadette, 11/12 sun/moon (tag teams). MP6 has no picture for DK, Birdo, Dry Bones,
       Bowser, Lancelot, Pangoro, Shadow: new MP6-style silhouettes in orb6.bin 0x68 (rows 13+, Kyle 2026-12-14);
       an older orb6.bin without them borrows the rows below */
    static const s8 mp4Tbl[8] = { 0, 1, 2, 3, 4, 4, 5, 6 };
    static const s8 guestTbl[CHAR_GUEST_MAX] = { 7, 10, 8, 3, 8, 9, 4 }; /* Toad Toadette Boo Birdo DryBones KoopaKid Bowser */
    s32 chr;
    s32 guest;

    if (owner < 0 || owner >= 4) {
        return 9; /* Koopa Kid's MP6 row */
    }
    if (GWTeamGet()) {
        return 11 + GWPlayerTeamGet(owner);
    }
    chr = GWPlayer[owner].character;
    if (chr < 0 || chr >= 8) {
        return 0;
    }
    guest = CharGuestGet(chr);
    if (Orb6SilHas(ORB6_SIL_SHADOW)) {
        if (guest == CHAR_GUEST_BOWSER) {
            return CharGuestIsShadow(chr) ? ORB6_SIL_SHADOW : CharGuestIsLancelot(chr) ? ORB6_SIL_LANCELOT : ORB6_SIL_BOWSER;
        }
        if (guest == CHAR_GUEST_DRYBONES) {
            return CharGuestIsPangoro(chr) ? ORB6_SIL_PANGORO : ORB6_SIL_DRYBONES;
        }
        if (guest == CHAR_GUEST_BIRDO) {
            return ORB6_SIL_BIRDO;
        }
        if (guest < 0 && chr == 5) {
            return ORB6_SIL_DK;
        }
    }
    if (guest >= 0 && guest < CHAR_GUEST_MAX) {
        return guestTbl[guest];
    }
    return mp4Tbl[chr];
}

static void Orb6MasuPanelDraw(void)
{
    GXColor color = { 0xFF, 0xFF, 0xFF, 0xE0 };
    Mtx sc;
    Mtx m;
    Vec pp;
    float best;
    float near;
    float d;
    float size;
    float dx, dy, dz;
    s32 i;
    s32 k;
    s32 who;
    s32 row;
    s32 rows;

    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    for (i = 0; i < orbMasuTrapNum; i++) {
        best = 100000.0f;
        who = -1;
        for (k = 0; k < 4; k++) {
            BoardPlayerPosGet(k, &pp);
            dx = (s32)fabs((s32)(pp.x - orbMasuTrapPos[i].x));
            dy = (s32)fabs((s32)(pp.y - orbMasuTrapPos[i].y));
            dz = (s32)fabs((s32)(pp.z - orbMasuTrapPos[i].z));
            if (dx + dy + dz < best) {
                best = dx + dy + dz;
                near = (dx > dy) ? dx : dy;
                near = (near > dz) ? near : dz;
                who = k;
            }
        }
        color.a = 0xE0;
        size = 1.0f;
        if (who >= 0 && near < 250.0f) {
            d = near - 150.0f;
            if (d < 0.0f) {
                d = 0.0f;
            }
            d /= 100.0f;
            color.a = (u8)(s32)(224.0f - 64.0f * (1.0f - d));
            size = 1.0f + 0.5f * (1.0f - d);
        }
        GXSetTevColor(GX_TEVREG1, color);
        Orb6MasuTexLoad(orbMasuTrapRow[i]);
        row = orbMasuTrapRow[i];
        rows = Orb6MasuRowPic(&row);
        MTXScale(sc, size, size, size);
        MTXConcat(orbMasuTrapMtx[i], sc, m);
        GXLoadPosMtxImm(m, GX_PNMTX0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4); /* MP6 (x, y up, z 0) = MP4 space local (x, 0, -up) */
        GXPosition3f32(-100, 0, -200);
        GXTexCoord2f32(0.0f, (float)row / rows);
        GXPosition3f32(100, 0, -200);
        GXTexCoord2f32(1.0f, (float)row / rows);
        GXPosition3f32(100, 0, 0);
        GXTexCoord2f32(1.0f, (float)(row + 1) / rows);
        GXPosition3f32(-100, 0, 0);
        GXTexCoord2f32(0.0f, (float)(row + 1) / rows);
        GXEnd();
    }
    orbMasuTrapNum = 0;
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetCullMode(GX_CULL_BACK);
}

/* the picture row of a space's owner (make_masu_rows.py order) */
static s32 OrbMasuRowGet(s32 owner)
{
    static const s8 mp4Tbl[8] = { 0, 1, 2, 3, 4, 13, 5, 6 }; /* MP4 Mario..Waluigi, DK = 13 */
    static const s8 guestTbl[CHAR_GUEST_MAX] = { 7, 9, 8, 10, 11, 12, 14 }; /* Toad Toadette Boo Birdo DryBones KoopaKid Bowser */
    s32 chr;
    s32 guest;

    if (Orb6On()) {
        return Orb6MasuRowGet(owner);
    }
    if (owner < 0 || owner >= 4) {
        return 12; /* Koopa Kid Spaces (MP7 owner 8) */
    }
    chr = GWPlayer[owner].character;
    if (chr < 0 || chr >= 8) {
        return 0;
    }
    guest = CharGuestGet(chr);
    if (guest == CHAR_GUEST_BOWSER && CharGuestIsShadow(chr) && OrbMasuRowPresent(ORB_MASU_ROW_SHADOW)) {
        return ORB_MASU_ROW_SHADOW; /* Shadow: his emblem on black (orb-test12) */
    }
    if (guest == CHAR_GUEST_BOWSER && CharGuestIsLancelot(chr)) {
        return 15;
    }
    if (guest == CHAR_GUEST_DRYBONES && CharGuestIsPangoro(chr) && OrbMasuRowPresent(ORB_MASU_ROW_PANGORO)) {
        return ORB_MASU_ROW_PANGORO; /* Pangoro: his own emblem */
    }
    /* v17z261 (Kyle 2026-12-12): the playable Koopa Kid's spaces must not look like the board's own
       Koopa Kid Spaces (row 12, MP7's green): his picked colour, purple for Classic/Green */
    if (guest == CHAR_GUEST_KOOPAKID && OrbMasuColumns() > 1) {
        switch (KoopaKidColorGet(owner)) {
            case KOOPA_KID_COLOR_RED:
                return 16;
            case KOOPA_KID_COLOR_BLUE:
                return 17;
            default:
                return 18;
        }
    }
    if (guest >= 0 && guest < CHAR_GUEST_MAX) {
        return guestTbl[guest];
    }
    return mp4Tbl[chr];
}

/* MP7 MBCapsuleImageTypeGet: only Blue and Red Spaces change; 1 = Space orb (owner's space), 2 = others */
s32 OrbMasuImageGet(s32 space, s32 *row)
{
    s32 orb;
    s32 type;

    if (!OrbItemsOn() || Item5On() || (orb = OrbMasuGet(space)) == ORB_NONE) {
        return 0; /* MP5 capsules float over their space as their shell */
    }
    type = BoardSpaceTypeGet(0, space);
    if (type != 1 && type != 2) {
        return 0;
    }
    if (!OrbMasuAnimReady()) {
        return 0;
    }
    if (Orb6On() && OrbMasuOwnerGet(space) < 0) {
        return 0; /* MP6 mbCapMasuPlayerGet < 0: drawn as it is */
    }
    *row = OrbMasuRowGet(OrbMasuOwnerGet(space));
    orbMasuLastRow = *row;
    return (orb == ORB_KOOPA_KID || OrbKindGet(orb) == ORB_KIND_SPACE) ? 1 : 2;
}

void OrbMasuSpaceTexSet(void)
{
    if (Orb6On()) { /* space.c asks right after OrbMasuImageGet */
        Orb6MasuTexLoad(orbMasuLastRow);
        return;
    }
    HuSprTexLoad(orbMasuAnim[0], 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
}

/* the space's own quad was just drawn with `mtx`: add the crest (MP7 TEV stage 1, CPREV + TEXA), keep the
   matrix for the glow (MasuTrapEffMtxPush). Leaves TEXMAP0 = the crest picture; space.c loads its own again. */
void OrbMasuCrestDraw(s32 row, Mtx mtx, Vec *pos)
{
    float u0, uw, v0, v1;

    if (Orb6On()) { /* MP6: no crest; the owner's panel stands on the space, drawn after all spaces */
        if (orbMasuTrapNum < ORB_MASU_TRAP_MAX) {
            Mtx down;

            MTXTrans(down, 0.0f, 0.0f, 3.0f); /* MP6 draws the panel without the space's 3 up */
            MTXConcat(mtx, down, orbMasuTrapMtx[orbMasuTrapNum]);
            orbMasuTrapPos[orbMasuTrapNum] = *pos;
            orbMasuTrapRow[orbMasuTrapNum] = row;
            orbMasuTrapNum++;
        }
        return;
    }

    OrbMasuUvGet(row, &u0, &uw, &v0, &v1);
    v1 += v0;

    HuSprTexLoad(orbMasuAnim[1], 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-100, -100, 0);
    GXTexCoord2f32(u0, v0);
    GXPosition3f32(100, -100, 0);
    GXTexCoord2f32(u0 + uw, v0);
    GXPosition3f32(100, 100, 0);
    GXTexCoord2f32(u0 + uw, v1);
    GXPosition3f32(-100, 100, 0);
    GXTexCoord2f32(u0, v1);
    GXEnd();
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    if (orbMasuTrapNum < ORB_MASU_TRAP_MAX) {
        MTXCopy(mtx, orbMasuTrapMtx[orbMasuTrapNum]);
        orbMasuTrapPos[orbMasuTrapNum] = *pos;
        orbMasuTrapNum++;
    }
}

/* MP7 MasuTrapEffDraw, after all spaces. The space quad lies in its local x/y; local -z points up. */
void OrbMasuTrapDraw(Vec *playerPos)
{
    static const GXColor from = { 0xFF, 0x00, 0x00, 0xFF }; /* MasuTrapColor */
    static const GXColor to = { 0x00, 0x00, 0xFF, 0xFF };
    GXColor color;
    Mtx up;
    Mtx m;
    float base;
    float t;
    float dist;
    float alpha;
    float dx;
    float dz;
    s32 i;
    s32 k;

    if (orbMasuTrapNum == 0) {
        return;
    }
    if (Orb6On()) {
        Orb6MasuPanelDraw();
        return;
    }
    base = orbMasuTrapTime / 60.0f;
    if (++orbMasuTrapTime >= 60) {
        orbMasuTrapTime = 0;
    }
    HuSprTexLoad(orbMasuAnim[2], 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_NONE);
    for (i = 0; i < orbMasuTrapNum; i++) {
        dx = playerPos->x - orbMasuTrapPos[i].x;
        dz = playerPos->z - orbMasuTrapPos[i].z;
        dist = sqrtf(dx * dx + dz * dz);
        for (k = 0; k < 3; k++) {
            t = base + k / 3.0f;
            if (t >= 1.0f) {
                t -= 1.0f;
            }
            color.r = from.r + t * (to.r - from.r);
            color.g = from.g + t * (to.g - from.g);
            color.b = from.b + t * (to.b - from.b);
            alpha = 255.0f * sind(180.0f * t);
            if (dist < 200.0f) {
                alpha *= dist / 200.0f;
            }
            color.a = (alpha < 0.0f) ? 0 : (alpha > 255.0f) ? 255 : (u8)alpha;
            GXSetTevColor(GX_TEVREG0, color);
            MTXTrans(up, 0.0f, 0.0f, -100.0f * t);
            MTXConcat(orbMasuTrapMtx[i], up, m);
            GXLoadPosMtxImm(m, GX_PNMTX0);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition3f32(-100, -100, 0);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(100, -100, 0);
            GXTexCoord2f32(1.0f, 0.0f);
            GXPosition3f32(100, 100, 0);
            GXTexCoord2f32(1.0f, 1.0f);
            GXPosition3f32(-100, 100, 0);
            GXTexCoord2f32(0.0f, 1.0f);
            GXEnd();
        }
    }
    orbMasuTrapNum = 0;
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetCullMode(GX_CULL_BACK);
}

/* board end: models are freed with the board, forget them */
void OrbMasuDispReset(void)
{
    s32 i;

    for (i = 0; i < ORB_MASU_MAX; i++) {
        orbMasuMdl[i] = -1;
    }
    for (i = 0; i < ORB_SPACE_MAX; i++) {
        orbStandMdl[i] = -1;
    }
    orbMasuMdlInit = TRUE;
    for (i = 0; i < 3; i++) {
        orbMasuAnim[i] = NULL; /* HU_MEMNUM_OVL: freed with the board's overlay */
    }
    orbMasuAnimState = 0;
    Orb6PlayerMotionReset();
    Orb7BoardReset(); /* v17z427: every model and object number of the orb scenes */
    Orb6BoardReset();
    Orb6WalkReset();
    orbMasuTrapNum = 0;
    OrbAnimReset();
}

/* ---- Koopa Kid Spaces (MP7 capevent.c MBCapsuleMiniKoopa, capselect.c MasuCapsuleMinikoopaEvent) ----
   The Koopa Kid orb (0x28) is never sold; an Orb Space can hand it out, and then Koopa Kid takes it
   and puts a Koopa Kid Space on the board himself (MP7 0x1B003E-0x1B0040). Landing on one: Koopa Kid
   shows up (0x190004/5) and does one of his tricks, then leaves (0x190006). Tricks done so far: the
   cursed mushroom (next roll 1-5), swapping coins with a rival, shuffling everyone's orbs, splitting
   everyone's coins evenly. Still to come: the Bowser Pipe and position swaps (they move players). */

static void OrbKoopaSay(const char *text)
{
    orbUseText[0] = 0;
    OrbTextCat(orbUseText, sizeof(orbUseText), text);
    OrbTextCat(orbUseText, sizeof(orbUseText), "\xFF"); /* v17z247: wait for A, like MP4 message data */
    BoardWinCreate(2, (uintptr_t)orbUseText, -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* a red or blue space nobody stands on and no orb lies on, -1 if none */
s32 OrbKoopaKidSpacePick(void)
{
    s32 num = BoardSpaceCountGet(0);
    s32 tries;
    s32 space;
    s32 i;

    for (tries = 0; tries < 200; tries++) {
        space = BoardRandMod(num) + 1;
        if (OrbMasuGet(space) != ORB_NONE || !OrbThrowTargetOk(space)) {
            continue;
        }
        for (i = 0; i < 4; i++) {
            if (GWPlayer[i].space_curr == space) {
                break;
            }
        }
        if (i == 4) {
            return space;
        }
    }
    return -1;
}

BOOL OrbKoopaKidSpacePlace(void)
{
    s32 space = OrbKoopaKidSpacePick();

    if (space < 0) {
        return FALSE;
    }
    return OrbMasuSet(space, ORB_KOOPA_KID, 0);
}

static void OrbKoopaKidExec(s32 player)
{
    s32 trick;
    s32 rival;
    s32 coins;
    s32 total;
    s32 held[4 * ORB_HOLD_MAX];
    s32 n;
    s32 i;
    s32 j;
    s32 t;

    BoardPlayerIdleSet(player);
    OrbKoopaSay("Gwa ha ha! It's me! Koopa Kid!\nHappy to see me? I thought so!");
    OrbKoopaSay("Let's see how I can make your\nlife miserable this time... Hmm.........\nOh, I know!");
    trick = BoardRandMod(4);
    switch (trick) {
        case 0:
            OrbKoopaSay("This time, I'm gonna give you a\ncursed mushroom!");
            if (GWSystem.turn >= GWSystem.max_turn) {
                OrbKoopaSay("Then again, you have no more\nturns left... So no worries!");
            } else {
                OrbKoopaSay("You can only roll 1 to 5\non the next turn!");
                OrbEffectSet(player, ORB_EFFECT_CURSE, 1);
            }
            break;
        case 1:
            OrbKoopaSay("I'll swap your coins with an opponent's!");
            do {
                rival = BoardRandMod(4);
            } while (rival == player);
            coins = BoardPlayerCoinsGet(rival) - BoardPlayerCoinsGet(player);
            BoardPlayerCoinsAdd(player, coins);
            BoardPlayerCoinsAdd(rival, -coins);
            HuAudFXPlay(0xF);
            break;
        case 2:
            OrbKoopaSay("This time, I'm gonna shuffle\neveryone's Orbs!");
            n = 0;
            for (i = 0; i < 4; i++) {
                for (j = ORB_HOLD_MAX - 1; j >= 0; j--) {
                    if (OrbGetSlot(i, j) != ORB_NONE) {
                        held[n++] = OrbRemoveSlot(i, j);
                    }
                }
            }
            for (i = n - 1; i > 0; i--) {
                j = BoardRandMod(i + 1);
                t = held[i];
                held[i] = held[j];
                held[j] = t;
            }
            for (i = 0, j = 0; i < n; i++) {
                while (BoardPlayerItemCount(j) >= ORB_HOLD_MAX) {
                    j = (j + 1) & 3;
                }
                OrbAdd(j, held[i]);
                j = (j + 1) & 3;
            }
            HuAudFXPlay(0x30D);
            break;
        default:
            OrbKoopaSay("I feel generous! I'm gonna divide\neveryone's coins equally!");
            total = 0;
            for (i = 0; i < 4; i++) {
                total += BoardPlayerCoinsGet(i);
            }
            for (i = 0; i < 4; i++) {
                BoardPlayerCoinsAdd(i, total / 4 - BoardPlayerCoinsGet(i));
            }
            HuAudFXPlay(0xF);
            break;
    }
    OrbKoopaSay("Gwa ha! Another job well done!\nI bet Mr. Bowser will totally\ngive me a raise after this!");
}

/* the cursed mushroom (roll.c): highest face of this player's next roll, 0 = normal */
s32 OrbRollMaxGet(s32 player)
{
    return (OrbEffectGet(player) == ORB_EFFECT_CURSE) ? 5 : 0;
}

void OrbRollDone(s32 player)
{
    if (OrbEffectGet(player) == ORB_EFFECT_CURSE) {
        OrbEffectSet(player, ORB_EFFECT_NONE, 0);
    }
    orbFireHit[player & 3] = 0;
    orbEggNum[player & 3] = 0;
    orbCtDone = 0; /* Circle Throw: nobody thrown yet this move */
    orbTurnStart[player & 3] = GWPlayer[player].space_curr;
    orbMovedTo[player & 3] = 0;
    if (!OrbItemsOn() || GWPlayer[player].roll <= 0) {
        return;
    }
    if (OrbEffectGet(player) == ORB_EFFECT_FIREBALL) {
        Orb7SpFireStart(player); /* MP7 MBSpFireStart: the flames circle the walker during the move */
    }
    if (OrbEffectGet(player) == ORB_EFFECT_MAGIC) {
        /* MP7 MBBikkuriBegin: the wand scene, see-through for the move, the roll counts double */
        Orb7BikkuriBegin(player);
        orbMagicMoving |= 1 << (player & 3);
        GWPlayer[player].roll *= 2; /* no line in MP7 */
    }
    if (OrbEffectGet(player) == ORB_EFFECT_BANANA) {
        OrbBananaSpawn(player, GWPlayer[player].roll);
    }
    if (OrbEffectGet(player) == ORB_EFFECT_SWORD) {
        OrbFlyStart(player);
        HuPrcSleep(20);
        OrbSwordCheck(player, GWPlayer[player].space_curr, GWPlayer[player].roll);
    }
    if (Orb6On()) {
        Orb6KillerMoveExec(player); /* MP6 mbev_CapKillerMove: Bullet Bill flies the whole roll */
    }
}

/* ---- the new character orbs (Kyle 2026-12-11) -------------------------------------------------- */

/* ---- the new character orbs: animations (Kyle 2026-12-11) ------------------------------------------
 * Props and moves live in data/orb.bin after the icons (orb.h ORB_FILE_BANANA ...). Everything here
 * is made when it is needed and freed again; OrbAnimUpdate runs every frame from OrbMasuDispUpdate
 * (ui.c UpdateBoardStatus) for the parts that go on while player.c moves the player (bananas bobbing,
 * Lancelot's hover). Sound ids are borrowed from MP4 items that do something similar (item.c). */

#define ORB_BANANA_MAX 24
#define ORB_BANANA_Y 48.0f
#define ORB_FLY_HEIGHT 34.0f
#define ORB_FLY_FRAMES 17.0f   /* take-off and landing moves are 17 frames */
#define ORB_SNAP_RANGE 2       /* Chaos Snap: from two spaces away */
#define ORB_SNAP_MAX 8
#define ORB_FIRE_SPACES 5
#define ORB_FIRE_SPEED 9.0f    /* how fast the front of the fire travels, units per frame */
#define ORB_FIRE_PATCH_MAX 12
#define ORB_KID_MAX 3
#define SFX_ORB_USE 0x350      /* item.c: every item starts with it */
#define SFX_WARP 0x318         /* item.c ExecItemPipe */
#define SFX_SWING 0x315        /* item.c ExecItemHammer */
#define SFX_HIT 0x316
#define SFX_BURN 846           /* bowser.c: Bowser's fire breath (a loop: faded out) */
#define SFX_POOF 0x34F         /* item.c ExecItemBooBall */
#define SFX_STEAL 0x319        /* item.c ExecItemSwap */

static s16 orbBananaMdl[ORB_BANANA_MAX];
static s16 orbBananaSpace[ORB_BANANA_MAX];
static s16 orbBananaTime[ORB_BANANA_MAX];  /* < 0: waiting to pop up, then counts up */
static s8 orbBananaState[ORB_BANANA_MAX];  /* 0 none, 1 on its space, 2 picked up, 3 going away */
static s16 orbBananaPick[ORB_BANANA_MAX];

static s32 orbFlyPlayer = -1;
static float orbFlyH;
static float orbFlyWant;
static s32 orbFlySlot = -1;
/* v17z326: one Arondight per player. With a single sword, a Lancelot whose orb still lasted kept it, and a
   Shadow (or second Lancelot) using his orb in the same game flew with an empty hand (Kyle 12-15) */
static s16 orbSwordMdl[4] = { -1, -1, -1, -1 };
static s32 orbFlyTime;
static s32 orbSnapPlayers;                 /* rivals Lancelot already struck this move */
static s16 orbSnapSpaces[ORB_SNAP_MAX];    /* spaces he already cut down this move */
static s32 orbSnapSpaceNum;
static BOOL orbSnapHidden;                 /* in the Chaos Snap warp: player.c walks him on unseen */
static s32 orbSnapTarget;                  /* ...until the space after this one */
static BOOL orbSnapPassed;
/* Kyle 12-13: "the camera needs adjustment, it's hard to tell on maps that have verticality what is happening
   when he moves and teleports". While he flies the camera tilts down to ORB_LN_CAM_PITCH (the walk view is -33)
   so paths above and below each other read apart; every Chaos Snap glides the camera to the target BEFORE he
   comes out of the warp, and back to where he walked to BEFORE he comes out again, so he never pops up off
   screen or behind scenery. The walk view is put back when he lands. */
#define ORB_LN_CAM_PITCH -52.0f
#define ORB_LN_CAM_SNAP_TIME 20
static s16 orbLnCamMdl = -1;   /* unseen marker: the camera's target between a strike and his coming out */
static BOOL orbLnCamSaved;
static s16 orbFlyStartSpace;
static BOOL orbFlyTakeoff;     /* OrbFlyStart's take-off runs: hover 0 does not mean he landed */
static BOOL orbFlyLaunch;      /* take-off: he has left the ground (jets on before the hover starts) */
#define ORB_LN_TAKEOFF_JETS 5.0f   /* ln_takeoff: B1_START launches at frame 5 */
#define ORB_LN_TAKEOFF_LIFT0 33.0f /* ...is cut at frame 33, before his second thrust (Kyle 12-13), then the settle: */
#define ORB_LN_TAKEOFF_TAIL 14.0f  /* 14 frames */
#define ORB_LN_LAND_HOLD 12.0f     /* ln_land: flight pose eases into B1_END for 12 frames, still hovering */
#define ORB_LN_LAND_DROP 4.0f      /* then the hover is gone after 4 more frames (B1_END slams down) */
static float orbLnCamPitch0;
static float orbLnCamZoom0;

static BOOL orbAnimInit;

static float OrbYawTo(Vec *from, Vec *to)
{
    return atan2d(to->x - from->x, to->z - from->z);
}

static void OrbPoof(Vec *pos)
{
    CharEffectLayerSet(2);
    CharEffectSmokeCreate(1, pos);
}

static void OrbHitVoice(s32 player)
{
    s32 chr = GWPlayer[player].character;

    if (chr >= 0 && chr < 8) {
        HuAudFXPlay((chr << 6) + 0x123); /* battle.c bombFXTbl: the character's "ouch" */
    }
}

/* ---- DK: Banana Bushel ---- */

static void OrbBananaKillAll(void)
{
    s32 i;

    for (i = 0; i < ORB_BANANA_MAX; i++) {
        if (orbBananaState[i] != 0 && orbBananaMdl[i] != -1) {
            BoardModelKill(orbBananaMdl[i]);
        }
        orbBananaMdl[i] = -1;
        orbBananaState[i] = 0;
    }
}

/* after DK's roll: a bunch of bananas pops up on every counted space he can reach (each branch) */
static void OrbBananaSpawn(s32 player, s32 roll)
{
    Vec pos;
    s32 i;
    s32 n;

    OrbBananaKillAll();
    orbThrowAll = TRUE;
    orbThrowNum = 0;
    OrbThrowWalk(GWPlayer[player].space_curr, roll, 1, 0, 0);
    orbThrowAll = FALSE;
    for (i = 0, n = 0; i < orbThrowNum && n < ORB_BANANA_MAX; i++) {
        orbBananaMdl[n] = BoardModelCreate(OrbDataNum(ORB_FILE_BANANA), NULL, 0);
        if (orbBananaMdl[n] == -1) {
            continue;
        }
        BoardSpacePosGet(0, orbThrowList[i], &pos);
        BoardModelPosSet(orbBananaMdl[n], pos.x, pos.y + ORB_BANANA_Y, pos.z);
        BoardModelScaleSet(orbBananaMdl[n], 0.0f, 0.0f, 0.0f);
        BoardModelRotYSet(orbBananaMdl[n], BoardRandFloat() * 360.0f);
        orbBananaSpace[n] = orbThrowList[i];
        orbBananaTime[n] = -6 * orbThrowDist[i]; /* nearest first */
        orbBananaState[n] = 1;
        n++;
    }
}

/* DK passes 'space': the bananas there jump up into his hands */
static BOOL OrbBananaTake(s32 space)
{
    Vec pos;
    BOOL got = FALSE;
    s32 i;

    for (i = 0; i < ORB_BANANA_MAX; i++) {
        if (orbBananaState[i] == 1 && orbBananaSpace[i] == space) {
            orbBananaState[i] = 2;
            orbBananaPick[i] = 0;
            BoardModelPosGet(orbBananaMdl[i], &pos);
            CharEffectLayerSet(2);
            CharEffectCoinGlowCreate(1, &pos);
            got = TRUE;
        }
    }
    return got;
}

/* the move is over: the bananas he did not reach shrink away */
static void OrbBananaClear(void)
{
    s32 i;

    for (i = 0; i < ORB_BANANA_MAX; i++) {
        if (orbBananaState[i] == 1) {
            orbBananaState[i] = 3;
            orbBananaPick[i] = 0;
        }
    }
}

static void OrbBananaUpdate(void)
{
    Vec pos;
    float s;
    float t;
    s32 i;

    for (i = 0; i < ORB_BANANA_MAX; i++) {
        if (orbBananaState[i] == 0) {
            continue;
        }
        orbBananaTime[i]++;
        BoardSpacePosGet(0, orbBananaSpace[i], &pos);
        switch (orbBananaState[i]) {
            case 1:
                if (orbBananaTime[i] < 0) {
                    break;
                }
                if (orbBananaTime[i] == 0) {
                    HuAudFXPlay(0x30D);
                }
                t = orbBananaTime[i];
                if (t < 10.0f) {
                    s = 1.25f * t / 10.0f; /* pops up a little too big, */
                } else if (t < 18.0f) {
                    s = 1.25f - 0.25f * (t - 10.0f) / 8.0f; /* then settles */
                } else {
                    s = 1.0f;
                }
                BoardModelScaleSet(orbBananaMdl[i], s, s, s);
                BoardModelRotYSet(orbBananaMdl[i], BoardModelRotYGet(orbBananaMdl[i]) + 2.0f);
                BoardModelPosSet(orbBananaMdl[i], pos.x, pos.y + ORB_BANANA_Y + 6.0f * sind(t * 5.0f), pos.z);
                break;
            case 2: /* picked: up, spinning, gone in 16 frames */
            case 3: /* not reached: shrinks where it is */
                orbBananaPick[i]++;
                t = orbBananaPick[i] / 16.0f;
                s = 1.0f - t;
                if (orbBananaState[i] == 2) {
                    BoardModelPosSet(orbBananaMdl[i], pos.x, pos.y + ORB_BANANA_Y + 70.0f * t, pos.z);
                    BoardModelRotYSet(orbBananaMdl[i], BoardModelRotYGet(orbBananaMdl[i]) + 24.0f);
                    s = (t < 0.5f) ? 1.0f + 0.4f * t : 1.2f * (1.0f - t) * 2.0f;
                }
                if (orbBananaPick[i] >= 16) {
                    BoardModelKill(orbBananaMdl[i]);
                    orbBananaMdl[i] = -1;
                    orbBananaState[i] = 0;
                    break;
                }
                BoardModelScaleSet(orbBananaMdl[i], s, s, s);
                break;
        }
    }
}

/* ---- Lancelot: Arondight (flight, Chaos Snap, combo) ---- */

static void OrbSwordShow(s32 player, BOOL on)
{
    player &= 3;
    if (on && orbSwordMdl[player] == -1) {
        orbSwordMdl[player] = BoardModelCreate(OrbDataNum(ORB_FILE_SWORD), NULL, 0);
        if (orbSwordMdl[player] != -1) {
            BoardModelHookSet(BoardPlayerModelGet(player), "Sword_Point_R", orbSwordMdl[player]);
        }
    } else if (!on && orbSwordMdl[player] != -1) {
        BoardModelHookObjReset(BoardPlayerModelGet(player), "Sword_Point_R");
        BoardModelKill(orbSwordMdl[player]);
        orbSwordMdl[player] = -1;
    }
}

/* Kyle 12-13: every Chaos Snap warp (out and in) plays Arondight's teleport sound for Lancelot and Shadow;
   the Warp Pipe sound only if his voice data has no slot 0x37 loaded */
static void OrbSnapSound(s32 player)
{
    s16 chr = GWPlayer[player].character;

    if (!CharGuestIsLancelot(chr) || HuAudGuestLinePlay(chr, ORB_LN_LINE_TELEPORT) < 0) {
        HuAudFXPlay(SFX_WARP);
    }
}

/* the view to put back when he lands = player.c's walk view (main.c camViewTbl[1]: -33 degrees, zoom 3200);
   not read from the camera, a strike right after the roll happens before player.c sets that view */
static void OrbLnCamSave(void)
{
    if (!orbLnCamSaved) {
        orbLnCamPitch0 = -33.0f;
        orbLnCamZoom0 = 3200.0f;
        orbLnCamSaved = TRUE;
    }
}

/* glide the camera to a spot (the unseen marker stands there), tilted down, framing a and b, and wait */
static void OrbLnCamShot(Vec *a, Vec *b)
{
    Vec mid;
    Vec rot;
    Vec offset;
    float d;
    float zoom;

    OrbLnCamSave();
    if (orbLnCamMdl < 0 || BoardModelIDGet(orbLnCamMdl) < 0) {
        orbLnCamMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 10), NULL, 1);
        BoardModelVisibilitySet(orbLnCamMdl, 0);
    }
    mid.x = (a->x + b->x) * 0.5f;
    mid.y = (a->y + b->y) * 0.5f;
    mid.z = (a->z + b->z) * 0.5f;
    BoardModelPosSetV(orbLnCamMdl, &mid);
    d = VECDistance(a, b);
    zoom = 2000.0f + d * 1.2f; /* both in the picture; close enough to see the combo */
    if (zoom < 2300.0f) {
        zoom = 2300.0f;
    } else if (zoom > 4000.0f) {
        zoom = 4000.0f;
    }
    BoardCameraRotGet(&rot);
    rot.x = ORB_LN_CAM_PITCH;
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    BoardCameraMoveSet(1);
    BoardCameraMotionStartEx(orbLnCamMdl, &rot, &offset, zoom, -1.0f, ORB_LN_CAM_SNAP_TIME);
    BoardCameraMotionWait();
}

/* glide back onto him (flight tilt, walk zoom) and wait; the marker goes */
static void OrbLnCamPlayer(s32 player)
{
    Vec rot;
    Vec offset;

    OrbLnCamSave();
    BoardCameraRotGet(&rot);
    rot.x = (orbFlyWant > 0.0f) ? ORB_LN_CAM_PITCH : orbLnCamPitch0;
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    BoardCameraMoveSet(1);
    BoardCameraMotionStartEx(BoardPlayerModelGet(player), &rot, &offset, orbLnCamZoom0, -1.0f, ORB_LN_CAM_SNAP_TIME);
    BoardCameraMotionWait();
    BoardCameraTargetPlayerSet(player);
    if (orbLnCamMdl >= 0) {
        BoardModelKill(orbLnCamMdl);
        orbLnCamMdl = -1;
    }
}


/* ---- v17z327 (Kyle 12-15): Arondight camera = ideas 3 + 6 of the camera renders ----
 * From the take-off to the landing the orb drives the board camera itself (BoardCameraPosCalcFuncSet):
 *  - follow (idea 3): framing him AND his next target (a rival on his way, or a rival's Space orb) with the zoom
 *    fitting both; every value eases toward its goal a little each frame, so nothing jumps. It follows where
 *    player.c walks him also while he is unseen in the Chaos Snap warp.
 *  - close-up (idea 6): the one cut. When he warps in to strike, the camera cuts to a low view from the side of
 *    the strike. Before cutting it checks the line from the strike to the camera against every board model's
 *    meshes (map, buildings, props: their triangles in world space) and picks the first side that is clear;
 *    if none is, it rises higher and closer, and last a steep view from above.
 *  - after the strike it eases back to the follow view (no cut), and at the landing into the walk view
 *    (main.c camViewTbl[1]) before the normal camera takes over at exactly that spot. */
#define ORB_CAM_EASE 0.06f
#define ORB_CAM_FOLLOW_PITCH -42.0f
#define ORB_CAM_SEARCH 4          /* spaces ahead that can hold his next target */
#define ORB_CAM_CLOSE_SKIP 90.0f  /* the line test starts this far out of the strike (the two of them stand there) */
enum { ORB_CAM_OFF, ORB_CAM_FOLLOW, ORB_CAM_CLOSE, ORB_CAM_WALK };
static s32 orbCamMode = ORB_CAM_OFF;
static s32 orbCamPlayer = -1;
static Vec orbCamTgt;
static float orbCamPitch;
static float orbCamYaw;
static float orbCamZoom;
static float orbCamYaw0;          /* the board camera's own yaw (the follow view keeps it) */
static Vec orbCamCloseTgt;
static float orbCamClosePitch;
static float orbCamCloseYaw;
static float orbCamCloseZoom;
static s32 orbCamKeySpace = -1;   /* the next-target search is made again when one of these changes */
static s32 orbCamKeyHit = -1;
static s32 orbCamKeyRoll = -1;
static BOOL orbCamHasNext;
static Vec orbCamNext;

static float OrbCamWrap(float a)
{
    while (a > 180.0f) {
        a -= 360.0f;
    }
    while (a < -180.0f) {
        a += 360.0f;
    }
    return a;
}

/* his next target ahead (process-safe: the shared throw list is saved and put back around the search) */
static void OrbCamNextFind(s32 player)
{
    s16 saveList[ORB_THROW_MAX];
    s8 saveDist[ORB_THROW_MAX];
    s32 saveNum = orbThrowNum;
    BOOL saveAll = orbThrowAll;
    s32 range = GWPlayer[player].roll;
    s32 i;
    s32 j;
    s32 owner;

    memcpy(saveList, orbThrowList, sizeof(saveList));
    memcpy(saveDist, orbThrowDist, sizeof(saveDist));
    orbCamHasNext = FALSE;
    if (range > ORB_CAM_SEARCH) {
        range = ORB_CAM_SEARCH;
    }
    if (range > 0) {
        orbThrowAll = TRUE;
        orbThrowNum = 0;
        OrbThrowWalk(GWPlayer[player].space_curr, range, 1, 0, 0);
        for (i = 0; i < orbThrowNum && !orbCamHasNext; i++) {
            s32 sp = orbThrowList[i];

            for (j = 0; j < 4; j++) {
                if (j != player && GWPlayer[j].space_curr == sp && !(orbSnapPlayers & (1 << j))) {
                    BoardPlayerPosGet(j, &orbCamNext);
                    orbCamHasNext = TRUE;
                    break;
                }
            }
            owner = OrbMasuOwnerGet(sp);
            if (!orbCamHasNext && owner >= 0 && owner < 4 && owner != player && OrbKindGet(OrbMasuGet(sp)) == ORB_KIND_SPACE) {
                BOOL done = FALSE;

                for (j = 0; j < orbSnapSpaceNum; j++) {
                    if (orbSnapSpaces[j] == sp) {
                        done = TRUE;
                    }
                }
                if (!done) {
                    BoardSpacePosGet(0, sp, &orbCamNext);
                    orbCamHasNext = TRUE;
                }
            }
        }
    }
    memcpy(orbThrowList, saveList, sizeof(saveList));
    memcpy(orbThrowDist, saveDist, sizeof(saveDist));
    orbThrowNum = saveNum;
    orbThrowAll = saveAll;
}

/* where the follow view wants to be this frame */
static void OrbCamFollowGoal(Vec *tgt, float *pitch, float *zoom)
{
    s32 player = orbCamPlayer;
    s32 key = GWPlayer[player].space_curr;
    Vec him;
    float d;

    BoardPlayerPosGet(player, &him);
    him.y += orbFlyH;
    if (key != orbCamKeySpace || (s32)orbSnapPlayers + orbSnapSpaceNum * 16 != orbCamKeyHit || GWPlayer[player].roll != orbCamKeyRoll) {
        orbCamKeySpace = key;
        orbCamKeyHit = (s32)orbSnapPlayers + orbSnapSpaceNum * 16;
        orbCamKeyRoll = GWPlayer[player].roll;
        OrbCamNextFind(player);
    }
    *pitch = ORB_CAM_FOLLOW_PITCH;
    if (orbCamMode == ORB_CAM_WALK || !orbCamHasNext) {
        *tgt = him;
        tgt->y += 100.0f;
        *zoom = 3200.0f;
        if (orbCamMode == ORB_CAM_WALK) {
            *pitch = -33.0f; /* main.c camViewTbl[1], the walk view */
        }
        return;
    }
    tgt->x = (him.x + orbCamNext.x) * 0.5f;
    tgt->y = (him.y + orbCamNext.y) * 0.5f + 100.0f;
    tgt->z = (him.z + orbCamNext.z) * 0.5f;
    d = VECDistance(&him, &orbCamNext);
    *zoom = 2200.0f + d * 1.6f;
    if (*zoom < 3000.0f) {
        *zoom = 3000.0f;
    } else if (*zoom > 5000.0f) {
        *zoom = 5000.0f;
    }
}

static void OrbCamCalc(BoardCameraData *camera)
{
    Vec goal;
    float pitch;
    float zoom;
    float x;
    float y;

    if (orbCamMode == ORB_CAM_CLOSE) {
        orbCamTgt = orbCamCloseTgt;
        orbCamPitch = orbCamClosePitch;
        orbCamYaw = orbCamCloseYaw;
        orbCamZoom = orbCamCloseZoom;
    } else if (orbCamPlayer >= 0) {
        OrbCamFollowGoal(&goal, &pitch, &zoom);
        orbCamTgt.x += (goal.x - orbCamTgt.x) * ORB_CAM_EASE;
        orbCamTgt.y += (goal.y - orbCamTgt.y) * ORB_CAM_EASE;
        orbCamTgt.z += (goal.z - orbCamTgt.z) * ORB_CAM_EASE;
        orbCamPitch += (pitch - orbCamPitch) * ORB_CAM_EASE;
        orbCamZoom += (zoom - orbCamZoom) * ORB_CAM_EASE;
        orbCamYaw += OrbCamWrap(orbCamYaw0 - orbCamYaw) * ORB_CAM_EASE;
    }
    /* the same view as main.c UpdateCamera, from our values; the board's own ones are kept equal to them so
       the normal camera takes over without a jump */
    camera->target = orbCamTgt;
    camera->rot.x = orbCamPitch;
    camera->rot.y = orbCamYaw;
    camera->zoom = orbCamZoom;
    x = orbCamPitch;
    y = orbCamYaw;
    camera->pos.x = orbCamTgt.x + sind(y) * cosd(x) * orbCamZoom;
    camera->pos.y = orbCamTgt.y + -sind(x) * orbCamZoom;
    camera->pos.z = orbCamTgt.z + cosd(y) * cosd(x) * orbCamZoom;
    camera->up.x = sind(y) * sind(x);
    camera->up.y = cosd(x);
    camera->up.z = cosd(y) * sind(x);
}

static void OrbCamStart(s32 player)
{
    Vec rot;

    if (orbCamMode != ORB_CAM_OFF) {
        orbCamPlayer = player;
        orbCamMode = ORB_CAM_FOLLOW;
        return;
    }
    BoardCameraTargetGet(&orbCamTgt);
    BoardCameraRotGet(&rot);
    orbCamPitch = rot.x;
    orbCamYaw = orbCamYaw0 = rot.y;
    orbCamZoom = BoardCameraZoomGet();
    orbCamPlayer = player;
    orbCamKeySpace = -1;
    orbCamMode = ORB_CAM_FOLLOW;
    BoardCameraPosCalcFuncSet(OrbCamCalc);
}

/* the board's camera goes on from exactly where ours is */
static void OrbCamRelease(s32 player)
{
    BoardCameraPosCalcFuncSet(NULL);
    BoardCameraTargetSet(orbCamTgt.x, orbCamTgt.y, orbCamTgt.z);
    BoardCameraRotSet(orbCamPitch, orbCamYaw);
    BoardCameraZoomSet(orbCamZoom);
    if (player >= 0) {
        BoardCameraTargetPlayerSet(player);
    }
    BoardCameraMoveSet(1);
    orbCamMode = ORB_CAM_OFF;
    orbCamPlayer = -1;
}

/* the landing: ease into the walk view on him, then the board's camera goes on from exactly there */
static void OrbCamEnd(s32 player)
{
    s32 guard;
    Vec him;

    if (orbCamMode == ORB_CAM_OFF) {
        return;
    }
    orbCamMode = ORB_CAM_WALK;
    for (guard = 0; guard < 90 && orbCamMode == ORB_CAM_WALK; guard++) {
        BoardPlayerPosGet(player, &him);
        him.y += 100.0f;
        if (VECDistance(&him, &orbCamTgt) < 6.0f && fabs(orbCamPitch + 33.0f) < 0.5f && fabs(orbCamZoom - 3200.0f) < 15.0f
            && fabs(OrbCamWrap(orbCamYaw0 - orbCamYaw)) < 0.5f) {
            break;
        }
        HuPrcVSleep();
    }
    OrbCamRelease(player);
}

/* ---- is the line a-b clear of the board's models? (their mesh triangles in world space) ---- */
static BOOL orbCamHit;

static BOOL OrbCamSegTri(Vec *o, Vec *d, Vec *v0, Vec *v1, Vec *v2)
{
    Vec e1;
    Vec e2;
    Vec pv;
    Vec tv;
    Vec qv;
    float det;
    float u;
    float v;
    float t;

    VECSubtract(v1, v0, &e1);
    VECSubtract(v2, v0, &e2);
    VECCrossProduct(d, &e2, &pv);
    det = VECDotProduct(&e1, &pv);
    if (det > -1e-6f && det < 1e-6f) {
        return FALSE;
    }
    VECSubtract(o, v0, &tv);
    u = VECDotProduct(&tv, &pv) / det;
    if (u < 0.0f || u > 1.0f) {
        return FALSE;
    }
    VECCrossProduct(&tv, &e1, &qv);
    v = VECDotProduct(d, &qv) / det;
    if (v < 0.0f || u + v > 1.0f) {
        return FALSE;
    }
    t = VECDotProduct(&e2, &qv) / det;
    return t >= 0.0f && t <= 1.0f;
}

/* the segment in the object's own space (o + t*d, t 0..1) against its bounding box, then its faces */
static void OrbCamObjTest(HSFOBJECT *obj, Mtx parent, Vec *a, Vec *b)
{
    Mtx local;
    Mtx world;
    Mtx inv;
    Mtx sc;
    Vec o;
    Vec e;
    Vec d;
    HSFTRANSFORM *tr;
    u32 i;

    if (orbCamHit || obj == NULL) {
        return;
    }
    if (obj->type == HSF_OBJ_CAMERA || obj->type == HSF_OBJ_LIGHT || obj->type == HSF_OBJ_REPLICA) {
        return;
    }
    tr = &obj->mesh.curr;
    mtxRot(local, tr->rot.x, tr->rot.y, tr->rot.z);
    PSMTXScale(sc, tr->scale.x, tr->scale.y, tr->scale.z);
    PSMTXConcat(local, sc, local);
    local[0][3] = tr->pos.x;
    local[1][3] = tr->pos.y;
    local[2][3] = tr->pos.z;
    PSMTXConcat(parent, local, world);
    if (obj->type == HSF_OBJ_MESH && obj->mesh.vertex != NULL && obj->mesh.face != NULL && obj->mesh.cenvNum == 0
        && PSMTXInverse(world, inv)) {
        float t0 = 0.0f;
        float t1 = 1.0f;
        float lo[3];
        float hi[3];
        float oo[3];
        float dd[3];
        s32 k;
        BOOL box = TRUE;

        PSMTXMultVec(inv, a, &o);
        PSMTXMultVec(inv, b, &e);
        VECSubtract(&e, &o, &d);
        lo[0] = obj->mesh.mesh.min.x; lo[1] = obj->mesh.mesh.min.y; lo[2] = obj->mesh.mesh.min.z;
        hi[0] = obj->mesh.mesh.max.x; hi[1] = obj->mesh.mesh.max.y; hi[2] = obj->mesh.mesh.max.z;
        oo[0] = o.x; oo[1] = o.y; oo[2] = o.z;
        dd[0] = d.x; dd[1] = d.y; dd[2] = d.z;
        for (k = 0; k < 3 && box; k++) {
            if (dd[k] > -1e-6f && dd[k] < 1e-6f) {
                if (oo[k] < lo[k] || oo[k] > hi[k]) {
                    box = FALSE;
                }
            } else {
                float ta = (lo[k] - oo[k]) / dd[k];
                float tb = (hi[k] - oo[k]) / dd[k];

                if (ta > tb) {
                    float tt = ta;
                    ta = tb;
                    tb = tt;
                }
                if (ta > t0) {
                    t0 = ta;
                }
                if (tb < t1) {
                    t1 = tb;
                }
                if (t0 > t1) {
                    box = FALSE;
                }
            }
        }
        if (box) {
            Vec *vtx = (Vec *)obj->mesh.vertex->data;
            s32 vnum = obj->mesh.vertex->count;
            HSFFACE *f = (HSFFACE *)obj->mesh.face->data;
            s32 fnum = obj->mesh.face->count;
            s32 n;

#define ORB_CAM_V(ix) (((ix) >= 0 && (ix) < vnum) ? &vtx[(ix)] : NULL)
#define ORB_CAM_TRI(i0, i1, i2)                                                          \
    {                                                                                    \
        Vec *p0 = ORB_CAM_V(i0);                                                         \
        Vec *p1 = ORB_CAM_V(i1);                                                         \
        Vec *p2 = ORB_CAM_V(i2);                                                         \
        if (p0 && p1 && p2 && OrbCamSegTri(&o, &d, p0, p1, p2)) {                        \
            orbCamHit = TRUE;                                                            \
        }                                                                                \
    }
            for (n = 0; n < fnum && !orbCamHit; n++, f++) {
                switch (f->type & HSF_FACE_MASK) {
                    case HSF_FACE_TRI:
                        ORB_CAM_TRI(f->indices[0][0], f->indices[1][0], f->indices[2][0]);
                        break;
                    case HSF_FACE_QUAD:
                        ORB_CAM_TRI(f->indices[0][0], f->indices[1][0], f->indices[2][0]);
                        ORB_CAM_TRI(f->indices[1][0], f->indices[3][0], f->indices[2][0]);
                        break;
                    case HSF_FACE_TRISTRIP: {
                        s16 s0 = f->strip.indices[0][0];
                        s16 s1 = f->strip.indices[2][0];
                        s16 s2 = f->strip.indices[1][0];
                        s16 *sp = f->strip.data;
                        u32 m;

                        ORB_CAM_TRI(s0, s1, s2);
                        for (m = 0; m < f->strip.count && !orbCamHit; m++, sp += 4) {
                            s0 = s1;
                            s1 = s2;
                            s2 = sp[0];
                            ORB_CAM_TRI(s0, s1, s2);
                        }
                        break;
                    }
                    default:
                        break;
                }
            }
#undef ORB_CAM_TRI
#undef ORB_CAM_V
        }
    }
    if (obj->type != HSF_OBJ_CAMERA && obj->type != HSF_OBJ_LIGHT) {
        for (i = 0; i < obj->mesh.childrenCount && !orbCamHit; i++) {
            OrbCamObjTest(obj->mesh.children[i], world, a, b);
        }
    }
}

static BOOL OrbCamLineClear(Vec *from, Vec *to)
{
    s32 i;
    s32 p;
    Mtx mm;
    Mtx sc;
    Vec a;
    Vec dir;
    float len;
    s16 skip[6];
    HU3DMODEL *m;

    VECSubtract(to, from, &dir);
    len = VECMag(&dir);
    if (len <= ORB_CAM_CLOSE_SKIP + 1.0f) {
        return TRUE;
    }
    VECScale(&dir, &dir, ORB_CAM_CLOSE_SKIP / len);
    VECAdd(from, &dir, &a);
    for (p = 0; p < 4; p++) {
        skip[p] = BoardModelIDGet(BoardPlayerModelGet(p));
    }
    skip[4] = (orbCamPlayer >= 0 && orbSwordMdl[orbCamPlayer & 3] != -1) ? BoardModelIDGet(orbSwordMdl[orbCamPlayer & 3]) : -1;
    skip[5] = (orbLnCamMdl >= 0) ? BoardModelIDGet(orbLnCamMdl) : -1;
    orbCamHit = FALSE;
    for (i = 0; i < HU3D_MODEL_MAX && !orbCamHit; i++) {
        m = &Hu3DData[i];
        if (m->hsf == NULL || (m->attr & (HU3D_ATTR_DISPOFF | HU3D_ATTR_HOOKFUNC | HU3D_ATTR_HOOK))) {
            continue;
        }
        if (m->hsf->cenvNum != 0 || m->hsf->root == NULL) {
            continue; /* characters and other skinned models (Chomps, hosts) move: not scenery */
        }
        for (p = 0; p < 6; p++) {
            if (skip[p] == i) {
                break;
            }
        }
        if (p < 6) {
            continue;
        }
        mtxRot(mm, m->rot.x, m->rot.y, m->rot.z);
        PSMTXScale(sc, m->scale.x, m->scale.y, m->scale.z);
        PSMTXConcat(mm, sc, mm);
        mm[0][3] = m->pos.x;
        mm[1][3] = m->pos.y;
        mm[2][3] = m->pos.z;
        PSMTXConcat(mm, m->mtx, mm);
        OrbCamObjTest(m->hsf->root, mm, &a, to);
    }
    return !orbCamHit;
}

/* the cut: a low view from the side of the strike, the first one whose line of sight is clear */
static void OrbCamCloseUp(Vec *spot, Vec *target)
{
    static const float sideTbl[] = { 70.0f, -70.0f, 110.0f, -110.0f, 40.0f, -40.0f, 150.0f, -150.0f };
    static const float pitchTbl[] = { -18.0f, -35.0f, -55.0f };
    static const float zoomTbl[] = { 1250.0f, 1100.0f, 950.0f };
    Vec centre;
    Vec eye;
    float yaw = OrbYawTo(spot, target);
    s32 i;
    s32 k;

    centre.x = (spot->x + target->x) * 0.5f;
    centre.y = (spot->y + target->y) * 0.5f + 70.0f;
    centre.z = (spot->z + target->z) * 0.5f;
    for (k = 0; k < 3; k++) {
        for (i = 0; i < (s32)(sizeof(sideTbl) / sizeof(sideTbl[0])); i++) {
            float y = yaw + sideTbl[i];

            eye.x = centre.x + sind(y) * cosd(pitchTbl[k]) * zoomTbl[k];
            eye.y = centre.y - sind(pitchTbl[k]) * zoomTbl[k];
            eye.z = centre.z + cosd(y) * cosd(pitchTbl[k]) * zoomTbl[k];
            if (OrbCamLineClear(&centre, &eye)) {
                orbCamCloseTgt = centre;
                orbCamClosePitch = pitchTbl[k];
                orbCamCloseYaw = OrbCamWrap(y);
                orbCamCloseZoom = zoomTbl[k];
                orbCamYaw = orbCamCloseYaw; /* (the ease back turns from here the short way) */
                orbCamMode = ORB_CAM_CLOSE;
                OSReport("orb cam: close-up side %d pitch %d\n", i, (s32)pitchTbl[k]);
                return;
            }
        }
    }
    /* walled in on every side: straight down from above */
    orbCamCloseTgt = centre;
    orbCamClosePitch = -80.0f;
    orbCamCloseYaw = orbCamYaw0;
    orbCamCloseZoom = 900.0f;
    orbCamYaw = orbCamCloseYaw;
    orbCamMode = ORB_CAM_CLOSE;
    OSReport("orb cam: close-up from above (no clear side)\n");
}

/* Kyle 12-13: "let him idle on the board with his sword while it's active instead of it disappearing between
   turns". Every frame (OrbAnimUpdate): while a Lancelot/Shadow has the Arondight effect and is not flying,
   Arondight stays in his hand (made again after a minigame rebuilt the board) and his idle (slot 1) is swapped
   for his own sword-stance idle, SH_SWD_IDLE as it is in Black Knight (the board idle has the sword arm
   mirrored to look empty-handed). When the effect is over the sword goes and the normal idle comes back. */
static s32 orbSwordIdleSlot[4] = { -1, -1, -1, -1 }; /* v17z326: per player (was one Lancelot at a time) */
static BOOL orbSwordIdleOn[4];

/* v17z328 (Kyle 12-15: "Arondight sword is floating in the spawn point when I have the orb active"): an MP7 orb
   held in his hand hooks onto Sword_Point_R too (Orb7HandHookGet: his hand IS that point), and its HookObjReset
   afterwards (or any HookReset on the player, e.g. a Boo) unhooks the sword, which then stays drawn at 0,0,0.
   Every frame: sword hooked = fine; point busy with something else = hide the sword; point free = hook it back. */
extern char *MakeObjectName(char *name);
static BOOL orbSwordAway[4];

static HSFCONSTDATA *OrbSwordPointGet(s16 mdlId)
{
    HU3DMODEL *model;
    HSFOBJECT *obj;
    char want[64];
    s32 j;

    if (mdlId < 0) {
        return NULL;
    }
    model = &Hu3DData[mdlId];
    if (model->hsf == NULL) {
        return NULL;
    }
    strncpy(want, MakeObjectName("Sword_Point_R"), sizeof(want) - 1);
    want[sizeof(want) - 1] = 0;
    for (j = 0, obj = model->hsf->object; j < model->hsf->objectNum; j++, obj++) {
        if (obj->constData != NULL && strcmp(obj->name, want) == 0) {
            return (HSFCONSTDATA *)obj->constData;
        }
    }
    return NULL;
}

static void OrbSwordKeep(s32 p)
{
    s16 sw = orbSwordMdl[p];
    s16 swId;
    s16 plMdl;
    HSFCONSTDATA *point;

    if (sw == -1) {
        orbSwordAway[p] = FALSE;
        return;
    }
    swId = BoardModelIDGet(sw);
    if (swId < 0) {
        return;
    }
    plMdl = BoardPlayerModelGet(p);
    point = OrbSwordPointGet(BoardModelIDGet(plMdl));
    if (point != NULL && point->hookMdlId == swId && (Hu3DData[swId].attr & HU3D_ATTR_HOOK)) {
        if (orbSwordAway[p]) {
            BoardModelVisibilitySet(sw, 1);
            orbSwordAway[p] = FALSE;
        }
        return;
    }
    if (point == NULL || (point->hookMdlId != -1 && point->hookMdlId != swId)) {
        /* his hand holds something else (an orb), or no hand point: never let it float on its own */
        Hu3DData[swId].attr &= ~HU3D_ATTR_HOOK;
        BoardModelVisibilitySet(sw, 0);
        orbSwordAway[p] = TRUE;
        return;
    }
    OSReport("orb sword: player %d hooked again\n", p);
    BoardModelHookSet(plMdl, "Sword_Point_R", sw);
    if (orbSwordAway[p] || !(Hu3DData[swId].attr & HU3D_ATTR_HOOK)) {
        BoardModelVisibilitySet(sw, (Hu3DData[swId].attr & HU3D_ATTR_HOOK) ? 1 : 0);
        orbSwordAway[p] = !(Hu3DData[swId].attr & HU3D_ATTR_HOOK);
    }
}

static void OrbSwordIdleUpdate(void)
{
    s32 p;
    s16 mdl;
    BOOL want;

    for (p = 0; p < 4; p++) {
        if (p == orbFlyPlayer) {
            continue; /* the flight has the sword and his moves */
        }
        want = OrbEffectGet(p) == ORB_EFFECT_SWORD && CharGuestIsLancelot(GWPlayer[p].character);
        mdl = BoardPlayerModelGet(p);
        if (!want) {
            if (orbSwordIdleOn[p]) {
                if (orbSwordIdleSlot[p] > 0) {
                    if (BoardModelMotionCurrGet(mdl) == orbSwordIdleSlot[p]) {
                        BoardPlayerIdleSet(p);
                    }
                    BoardPlayerMotionKill(p, orbSwordIdleSlot[p]);
                }
                OrbSwordShow(p, FALSE);
                orbSwordIdleOn[p] = FALSE;
                orbSwordIdleSlot[p] = -1;
            }
            continue;
        }
        if (!orbSwordIdleOn[p]) {
            orbSwordIdleOn[p] = TRUE;
            if (orbSwordIdleSlot[p] <= 0) {
                orbSwordIdleSlot[p] = BoardPlayerMotionCreate(p, OrbDataNum(ORB_FILE_LN_SWDIDLE));
            }
        }
        OrbSwordShow(p, TRUE);
        if (orbSwordIdleSlot[p] > 0 && BoardModelMotionCurrGet(mdl) == 1) {
            BoardModelMotionShiftSet(mdl, orbSwordIdleSlot[p], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
    }
    for (p = 0; p < 4; p++) {
        OrbSwordKeep(p); /* v17z328 */
    }
}

/* the air shoes (Kyle 12-11): Bowser's fire (board.bin 106, the sprite of his fire breath) shrunk down,
   puffing out of the soles of both shoes while he flies */
static s16 orbJetPar = -1;
static Vec orbJetPos[2];
static Vec orbJetDir;                       /* his facing, the flames blow out behind it */
static BOOL orbJetOn;

static void OrbJetHook(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix)
{
    HU3DPARTICLEDATA *p;
    s32 i;
    s32 k;
    s32 foot;

    if (particle->count == 0) {
        p = particle->data;
        for (i = 0; i < particle->maxCnt; i++, p++) {
            p->scale = 0.0f;
        }
        particle->count = 1;
        particle->dataCnt = 0;
    }
    /* Kyle 12-11: the flames must read clearly. Two per sole per frame, blown out behind and under him
       (in the Jump Dush pose his soles face back) */
    for (k = 0; orbJetOn && k < 4; k++) {
        foot = k & 1;
        p = particle->data;
        for (i = 0; i < particle->maxCnt; i++, p++) {
            if (p->scale == 0.0f) {
                p->pos = orbJetPos[foot];
                p->vel.x = -orbJetDir.x * 3.0f + (BoardRandFloat() - 0.5f) * 1.0f;
                p->vel.y = -1.8f - BoardRandFloat();
                p->vel.z = -orbJetDir.z * 3.0f + (BoardRandFloat() - 0.5f) * 1.0f;
                p->color.r = p->color.g = p->color.b = 255;
                p->color.a = 255;
                p->scale = 36.0f + BoardRandFloat() * 8.0f;
                particle->dataCnt++;
                break;
            }
        }
    }
    p = particle->data;
    for (i = 0; i < particle->maxCnt; i++, p++) {
        if (p->scale == 0.0f) {
            continue;
        }
        p->pos.x += p->vel.x;
        p->pos.y += p->vel.y;
        p->pos.z += p->vel.z;
        p->scale *= 0.92f;
        if (p->color.a <= 20 || p->scale < 1.0f) {
            p->color.a = 0;
            p->scale = 0.0f;
            particle->dataCnt--;
            continue;
        }
        p->color.a -= 20;
    }
}

static void OrbJetCreate(void)
{
    ANIMDATA *anim;
    void *data;

    if (orbJetPar != -1) {
        return;
    }
    data = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_BOARD, 106), HU_MEMNUM_OVL, HEAP_MODEL);
    anim = (data != NULL) ? HuSprAnimRead(data) : NULL;
    if (anim != NULL) {
        orbJetPar = Hu3DParticleCreate(anim, 64);
        Hu3DParticleColSet(orbJetPar, 255, 255, 255);
        Hu3DParticleHookSet(orbJetPar, OrbJetHook);
        Hu3DParticleBlendModeSet(orbJetPar, 1);
        Hu3DModelLayerSet(orbJetPar, 2);
    }
}

/* the soles: between Foot_ and Toe_, a little under them; the hover is added (ObjPosGet skips the model matrix) */
static void OrbJetPosUpdate(s32 player, float h)
{
    static char *bones[2][2] = { { "Foot_L", "Toe_L" }, { "Foot_R", "Toe_R" } };
    s16 id = BoardModelIDGet(BoardPlayerModelGet(player));
    Vec a;
    Vec b;
    s32 k;
    float rot = BoardPlayerRotYGet(player);

    orbJetDir.x = sind(rot);
    orbJetDir.z = cosd(rot);
    for (k = 0; k < 2; k++) {
        Hu3DModelObjPosGet(id, bones[k][0], &a);
        Hu3DModelObjPosGet(id, bones[k][1], &b);
        orbJetPos[k].x = (a.x + b.x) * 0.5f;
        orbJetPos[k].y = (a.y + b.y) * 0.5f + h - 4.0f;
        orbJetPos[k].z = (a.z + b.z) * 0.5f;
    }
}

/* the roll is done: he rises off the ground on his air shoes, Arondight in hand */
static void OrbFlyStart(s32 player)
{
    Vec pos;
    s32 slot;

    if (orbFlyPlayer >= 0 && orbFlyPlayer != player) {
        return;
    }
    orbFlyPlayer = player;
    orbFlyStartSpace = GWPlayer[player].space_curr;
    orbLnEndSaid = FALSE;
    OrbCamStart(player); /* v17z327: the orb's own smooth camera until the landing */
    orbLnCamSaved = FALSE;
    orbFlyTime = 0;
    orbSnapPlayers = 0;
    orbSnapSpaceNum = 0;
    if (orbFlySlot < 0) {
        orbFlySlot = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_LN_FLY));
    }
    OrbSwordShow(player, TRUE);
    OrbJetCreate();
    BoardPlayerPosGet(player, &pos);
    OrbPoof(&pos);
    HuAudFXPlay(SFX_ORB_USE);
    /* take-off (Kyle 12-13): his SH_SWD_B1_START lift-off (frames 0-33: Kyle cut it before the second thrust in the air), then a
       settle into the flight pose (mklnfly3.py). The move carries his height itself; the hover stays 0 until
       frame ORB_LN_TAKEOFF_LIFT0 and then follows the motion time up to ORB_FLY_HEIGHT over the settle (the
       move has exactly that taken out of its hips). The air-shoe jets burn from his launch on. */
    slot = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_LN_TAKEOFF));
    if (slot > 0) {
        s16 mdl = BoardPlayerModelGet(player);
        s32 guard;
        float t;
        float h;

        orbFlyH = orbFlyWant = 0.0f;
        orbFlyTakeoff = TRUE;
        BoardModelMotionShiftSet(mdl, slot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
        for (guard = 0; guard < 600; guard++) {
            t = BoardModelMotionTimeGet(mdl);
            orbFlyLaunch = (t >= ORB_LN_TAKEOFF_JETS);
            h = (t - ORB_LN_TAKEOFF_LIFT0) * ORB_FLY_HEIGHT / ORB_LN_TAKEOFF_TAIL;
            if (h < 0.0f) {
                h = 0.0f;
            } else if (h > ORB_FLY_HEIGHT) {
                h = ORB_FLY_HEIGHT;
            }
            orbFlyH = orbFlyWant = h;
            if (guard >= 5 && BoardModelMotionEndCheck(mdl)) {
                break;
            }
            HuPrcVSleep();
        }
        orbFlyLaunch = FALSE;
    }
    orbFlyWant = ORB_FLY_HEIGHT;
    orbFlyTakeoff = FALSE;
    if (slot > 0) {
        orbFlyH = ORB_FLY_HEIGHT;
    }
    if (orbFlySlot > 0) {
        BoardModelMotionShiftSet(BoardPlayerModelGet(player), orbFlySlot, 0.0f, 1.0f, HU3D_MOTATTR_LOOP); /* take-off ends on flight frame 0 */
    }
    if (slot > 0) {
        BoardPlayerMotionKill(player, slot);
    }
}

/* he reached the end of his move: back down on the ground */
static void OrbSnapAppear(s32 player);

static void OrbFlyLand(s32 player)
{
    s32 slot;

    if (orbFlyPlayer == player) {
        OrbSnapAppear(player); /* the move ended inside the warp: out on the space he stopped on */
        /* landing (Kyle 12-13): SH_SWD_B1_END from frame 4 (out of the flight pose) to 26 (before its run),
           settling into his sword idle (mklnfly3.py, landing v5). The hover stays until motion frame
           ORB_LN_LAND_HOLD (flight pose easing into B1_END), then goes 34 -> 0 over ORB_LN_LAND_DROP frames, following the motion time (the move has that taken out of its hips) */
        if (orbCamMode != ORB_CAM_OFF) {
            orbCamMode = ORB_CAM_WALK; /* v17z327: eases into the walk view while he lands */
        } else if (orbLnCamSaved) { /* Kyle 12-13: the walk view comes back while he lands */
            Vec rot;
            Vec offset;

            BoardCameraRotGet(&rot);
            rot.x = orbLnCamPitch0;
            offset.x = 0.0f;
            offset.y = 100.0f;
            offset.z = 0.0f;
            BoardCameraMotionStartEx(BoardPlayerModelGet(player), &rot, &offset, orbLnCamZoom0, -1.0f, 17);
        }
        slot = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_LN_LAND));
        if (slot > 0) {
            s16 mdl = BoardPlayerModelGet(player);
            s32 guard;
            float h;

            orbFlyTakeoff = TRUE; /* hover 0 mid-landing is not "landed" yet */
            BoardModelMotionShiftSet(mdl, slot, 0.0f, 4.0f, HU3D_MOTATTR_NONE); /* Kyle 12-13: smooth out of flight */
            for (guard = 0; guard < 600; guard++) {
                h = ORB_FLY_HEIGHT * (1.0f - (BoardModelMotionTimeGet(mdl) - ORB_LN_LAND_HOLD) / ORB_LN_LAND_DROP);
                if (h < 0.0f) {
                    h = 0.0f;
                } else if (h > ORB_FLY_HEIGHT) {
                    h = ORB_FLY_HEIGHT;
                }
                orbFlyH = orbFlyWant = h;
                if (guard >= 3 && BoardModelMotionEndCheck(mdl)) {
                    break;
                }
                HuPrcVSleep();
            }
            orbFlyH = orbFlyWant = 0.0f;
            orbFlyTakeoff = FALSE;
            if (OrbEffectGet(player) == ORB_EFFECT_SWORD) {
                /* the orb lasts: straight into his sword idle (the landing ends on its first frame) */
                if (!orbSwordIdleOn[player & 3]) {
                    orbSwordIdleOn[player & 3] = TRUE;
                    if (orbSwordIdleSlot[player & 3] <= 0) {
                        orbSwordIdleSlot[player & 3] = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_LN_SWDIDLE));
                    }
                }
                if (orbSwordIdleSlot[player & 3] > 0) {
                    BoardModelMotionShiftSet(mdl, orbSwordIdleSlot[player & 3], 0.0f, 2.0f, HU3D_MOTATTR_LOOP);
                } else {
                    BoardPlayerIdleSet(player);
                }
            } else {
                BoardPlayerIdleSet(player);
            }
            BoardPlayerMotionKill(player, slot);
        } else {
            orbFlyWant = 0.0f;
        }
        if (orbCamMode != ORB_CAM_OFF) {
            OrbCamEnd(player);
            orbLnCamSaved = FALSE;
        } else if (orbLnCamSaved) {
            BoardCameraMotionWait();
            BoardCameraTargetPlayerSet(player);
            orbLnCamSaved = FALSE;
        }
    }
}

static void OrbFlyUpdate(void)
{
    Mtx mtx;
    Vec scale;
    s16 mdl;
    float h;

    if (orbFlyPlayer < 0) {
        return;
    }
    mdl = BoardPlayerModelGet(orbFlyPlayer);
    orbFlyTime++;
    /* straight up/down in the ORB_FLY_FRAMES of the take-off and landing moves */
    if (orbFlyH < orbFlyWant) {
        orbFlyH += ORB_FLY_HEIGHT / ORB_FLY_FRAMES;
        if (orbFlyH > orbFlyWant) {
            orbFlyH = orbFlyWant;
        }
    } else if (orbFlyH > orbFlyWant) {
        orbFlyH -= ORB_FLY_HEIGHT / ORB_FLY_FRAMES;
        if (orbFlyH < orbFlyWant) {
            orbFlyH = orbFlyWant;
        }
    }
    h = orbFlyH + 3.0f * sind(orbFlyTime * 6.0f) * (orbFlyH / ORB_FLY_HEIGHT);
    BoardModelScaleGet(mdl, &scale);
    PSMTXTrans(mtx, 0.0f, (scale.y > 0.01f) ? h / scale.y : h, 0.0f); /* the model matrix is applied before
                                                                       pos/rot/scale (hsfman.c) */
    BoardModelMtxSet(mdl, &mtx);
    orbJetOn = ((orbFlyWant > 0.0f && orbFlyH > 4.0f) || orbFlyLaunch) && !orbSnapHidden;
    /* Kyle 12-13: while he flies (and the camera is not in a glide of its own) it tilts down 1 degree a frame
       to ORB_LN_CAM_PITCH. Not before the walk view of the move is set (player.c BoardCameraViewSet(1) runs
       after the roll): only once he has left his start space */
    if (orbCamMode == ORB_CAM_OFF && orbFlyWant > 0.0f && !orbSnapHidden && orbFlyH >= ORB_FLY_HEIGHT && BoardCameraMotionIsDone()
        && GWPlayer[orbFlyPlayer].space_curr != orbFlyStartSpace) {
        Vec rot;

        OrbLnCamSave();
        BoardCameraRotGet(&rot);
        if (rot.x > ORB_LN_CAM_PITCH + 1.0f) {
            BoardCameraRotSet(rot.x - 1.0f, rot.y);
        } else if (rot.x > ORB_LN_CAM_PITCH) {
            BoardCameraRotSet(ORB_LN_CAM_PITCH, rot.y);
        }
    }
    if (orbJetOn) {
        OrbJetPosUpdate(orbFlyPlayer, h);
    }
    /* player.c starts the run (slot 3) at every step: while he is up, his air-shoe dash plays instead */
    if (orbFlySlot > 0 && orbFlyWant > 0.0f && BoardModelMotionCurrGet(mdl) == 3) {
        BoardModelMotionShiftSet(mdl, orbFlySlot, 0.0f, 6.0f, HU3D_MOTATTR_LOOP);
    }
    if (orbFlyWant == 0.0f && orbFlyH < 0.5f && !orbFlyTakeoff) { /* landed (not: still on the ground in the take-off) */
        PSMTXIdentity(mtx);
        BoardModelMtxSet(mdl, &mtx);
        if (BoardModelMotionCurrGet(mdl) == orbFlySlot) {
            BoardPlayerIdleSet(orbFlyPlayer);
        }
        if (orbFlySlot > 0) {
            BoardPlayerMotionKill(orbFlyPlayer, orbFlySlot);
            orbFlySlot = -1;
        }
        if (OrbEffectGet(orbFlyPlayer) != ORB_EFFECT_SWORD) { /* Kyle 12-13: still his orb: the sword stays out */
            OrbSwordShow(orbFlyPlayer, FALSE);
        }
        if (orbJetPar != -1) {
            Hu3DModelKill(orbJetPar);
            orbJetPar = -1;
        }
        orbJetOn = FALSE;
        orbFlyPlayer = -1;
    }
}

static void OrbPlayMotion(s32 player, s32 slot, BOOL wait)
{
    s16 mdl = BoardPlayerModelGet(player);

    BoardModelMotionShiftSet(mdl, slot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    if (wait) {
        HuPrcSleep(5);
        {
            s32 waitGuard = 0; /* audit 12-11: never wait forever */
            while ((!BoardModelMotionEndCheck(mdl)) && waitGuard++ < 600) {
                HuPrcVSleep();
            }
        }
    }
}

/* Chaos Snap: out from where he flies, in right in front of the target, Arondight combo, back out
   and in again where he left off. victim = rival player, or -1 for a rival's character space (it is
   cut down, no coins) */
/* Kyle 12-13: "for his attack use a random sequential order of b1_kamae01-03 for any foe or character space in
   his way. Don't repeat them until all have been gone through but they can be used in any order". A shuffled bag
   of the three; a new bag never starts with the one that just played. Each KAMAE starts in the warp (he grows in
   from nothing, dropping in from above) and lands in his stance. */
/* Kyle 12-13: then B1_ATK0N with the same N, the actual slash (KAMAE only poises him); the ATK file
   carries his Chaos Snap out from where the slash ends */
#define ORB_LN_ATK_SWING 5.0f /* ATK motion frame: the slash comes down */
#define ORB_LN_ATK_HIT 7.0f   /* ...and connects */
#define ORB_LN_ATK_WARP 51.0f /* the warp out starts (BOOSTWARP) */
static u8 orbKamaeBag[3];
static s8 orbKamaeLeft;
static s8 orbKamaeLast = -1;

static s32 OrbKamaeNext(void)
{
    s32 i;
    s32 j;
    u8 tmp;

    if (orbKamaeLeft <= 0) {
        for (i = 0; i < 3; i++) {
            orbKamaeBag[i] = i;
        }
        for (i = 2; i > 0; i--) {
            j = BoardRandMod(i + 1);
            tmp = orbKamaeBag[i];
            orbKamaeBag[i] = orbKamaeBag[j];
            orbKamaeBag[j] = tmp;
        }
        if (orbKamaeBag[0] == orbKamaeLast) {
            j = 1 + BoardRandMod(2);
            tmp = orbKamaeBag[0];
            orbKamaeBag[0] = orbKamaeBag[j];
            orbKamaeBag[j] = tmp;
        }
        orbKamaeLeft = 3;
    }
    i = orbKamaeBag[3 - orbKamaeLeft];
    orbKamaeLeft--;
    orbKamaeLast = i;
    return ORB_FILE_LN_KAMAE1 + i;
}

static void OrbSnapAttack(s32 player, s32 victim, s32 space)
{
    Vec here;
    Vec target;
    Vec spot;
    float rot;
    float d;
    s16 mdl = BoardPlayerModelGet(player);
    s32 outSlot = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_LN_WARPOUT));
    s32 kamaeFile = OrbKamaeNext();
    s32 kamaeSlot = BoardPlayerMotionCreate(player, OrbDataNum(kamaeFile));
    s32 atkSlot = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_LN_ATK1 + (kamaeFile - ORB_FILE_LN_KAMAE1)));
    BOOL inAtk = FALSE;
    BOOL warped = FALSE;
    s32 t;
    float mt;
    BOOL swung = FALSE;
    BOOL struck = FALSE;

    BoardPlayerPosGet(player, &here);
    rot = BoardPlayerRotYGet(player);
    if (victim >= 0) {
        BoardPlayerPosGet(victim, &target);
    } else {
        BoardSpacePosGet(0, space, &target);
    }
    /* out (unless he is still in the warp from the last strike) */
    if (!orbSnapHidden) {
        OrbSnapSound(player);
        if (outSlot > 0) {
            OrbPlayMotion(player, outSlot, TRUE);
        }
        OrbPoof(&here);
    }
    BoardModelVisibilitySet(mdl, 0);
    if (orbSwordMdl[player & 3] != -1) {
        BoardModelVisibilitySet(orbSwordMdl[player & 3], 0);
    }
    /* Kyle 12-13: the camera glides over to the target first (tilted down: upper and lower paths read apart),
       so he comes out of the warp in the picture */
    if (orbCamMode == ORB_CAM_OFF) {
        OrbLnCamShot(&here, &target);
    }
    /* in, 100 units in front of the target, facing it */
    d = VECDistance(&here, &target);
    spot = target;
    if (d > 1.0f) {
        spot.x = target.x + (here.x - target.x) * 100.0f / d;
        spot.z = target.z + (here.z - target.z) * 100.0f / d;
    } else {
        spot.x += 100.0f;
    }
    if (orbCamMode != ORB_CAM_OFF) {
        OrbCamCloseUp(&spot, &target); /* v17z327: the one cut, to the strike close-up */
        HuPrcSleep(6);
    }
    BoardPlayerPosSetV(player, &spot);
    BoardPlayerRotYSet(player, OrbYawTo(&spot, &target));
    if (victim >= 0) {
        BoardPlayerRotYSet(victim, OrbYawTo(&target, &spot));
    }
    OrbPoof(&spot);
    OrbSnapSound(player);
    BoardModelVisibilitySet(mdl, 1);
    if (orbSwordMdl[player & 3] != -1) {
        BoardModelVisibilitySet(orbSwordMdl[player & 3], 1);
    }
    /* the strike: one of his B1_KAMAE moves (it carries his warp-in) */
    if (victim >= 0) {
        OrbLancelotLine(player, ORB_LN_LINE_ATTACK); /* Kyle 12-11: only when he attacks a rival */
    }
    if (kamaeSlot > 0) {
        BoardModelMotionShiftSet(mdl, kamaeSlot, 0.0f, 2.0f, HU3D_MOTATTR_NONE);
    }
    for (t = 0; t < 300; t++) {
        if (!inAtk) {
            /* KAMAE0N: warp-in from above into his stance */
            if (kamaeSlot <= 0 || (t >= 4 && BoardModelMotionEndCheck(mdl))) {
                inAtk = TRUE;
                if (atkSlot > 0) {
                    BoardModelMotionShiftSet(mdl, atkSlot, 0.0f, 1.0f, HU3D_MOTATTR_NONE); /* starts on KAMAE's last frame */
                }
                t = 0;
            }
            HuPrcVSleep();
            continue;
        }
        mt = (atkSlot > 0) ? BoardModelMotionTimeGet(mdl) : (float)t;
        if (!swung && mt >= ORB_LN_ATK_SWING) {
            swung = TRUE;
            if (!CharGuestIsLancelot(GWPlayer[player].character)) {
                HuAudFXPlay(SFX_SWING);
            }
        }
        if (!struck && mt >= ORB_LN_ATK_HIT) {
            Vec hit = target;
            Vec hitRot = { 0.0f, 0.0f, 0.0f };

            struck = TRUE;
            hit.y += 60.0f;
            if (!CharGuestIsLancelot(GWPlayer[player].character) || HuAudGuestLinePlay(GWPlayer[player].character, ORB_LN_SE_SWORD_HIT) < 0) {
                HuAudFXPlay(SFX_HIT);
            }
            CharEffectLayerSet(2);
            CharEffectHitCreate(1, &hit, &hitRot);
            if (victim >= 0) {
                BoardPlayerMotionShiftSet(victim, 6, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
                OrbHitVoice(victim);
            } else {
                OrbPoof(&target);
                OrbMasuClear(space);
            }
        }
        if (!warped && mt >= ORB_LN_ATK_WARP) {
            /* back out of the picture where the slash ended */
            warped = TRUE;
            if (victim >= 0) {
                OrbCoinsMove(victim, player, 10);
                BoardPlayerIdleSet(victim);
            }
            OrbSnapSound(player);
            OrbPoof(&spot);
        }
        HuPrcVSleep();
        if (atkSlot > 0 ? (t >= 4 && BoardModelMotionEndCheck(mdl)) : t >= 70) {
            break;
        }
    }
    if (!warped) {
        if (victim >= 0) {
            OrbCoinsMove(victim, player, 10);
            BoardPlayerIdleSet(victim);
        }
        OrbSnapSound(player);
        if (outSlot > 0) {
            OrbPlayMotion(player, outSlot, TRUE);
        }
        OrbPoof(&spot);
    }
    BoardModelVisibilitySet(mdl, 0);
    if (orbSwordMdl[player & 3] != -1) {
        BoardModelVisibilitySet(orbSwordMdl[player & 3], 0);
    }
    /* Kyle 12-11: he comes out again on the space AFTER what he struck. player.c still walks him there
       space by space (so every space counts as usual), unseen, and OrbSnapAppear shows him there */
    BoardPlayerPosSetV(player, &here);
    BoardPlayerRotYSet(player, rot);
    /* the camera stays on what he struck (the marker of OrbLnCamShot) while he is unseen
       (v17z327: the orb's camera eases from the close-up back to following him, unseen too) */
    if (orbCamMode == ORB_CAM_CLOSE) {
        orbCamMode = ORB_CAM_FOLLOW;
    }
    orbSnapHidden = TRUE;
    orbSnapTarget = space;
    orbSnapPassed = FALSE;
    if (atkSlot > 0) {
        BoardPlayerMotionKill(player, atkSlot);
    }
    if (kamaeSlot > 0) {
        BoardPlayerMotionKill(player, kamaeSlot);
    }
    if (outSlot > 0) {
        BoardPlayerMotionKill(player, outSlot);
    }
}

/* back out of the Chaos Snap warp where player.c has walked him to */
static void OrbSnapAppear(s32 player)
{
    Vec pos;
    s16 mdl = BoardPlayerModelGet(player);
    s32 inSlot;

    if (!orbSnapHidden) {
        return;
    }
    orbSnapHidden = FALSE;
    if (orbCamMode == ORB_CAM_OFF) {
        OrbLnCamPlayer(player); /* Kyle 12-13: the camera is on him before he comes out */
    }
    inSlot = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_LN_WARPIN));
    BoardPlayerPosGet(player, &pos);
    OrbPoof(&pos);
    OrbSnapSound(player);
    BoardModelVisibilitySet(mdl, 1);
    if (orbSwordMdl[player & 3] != -1) {
        BoardModelVisibilitySet(orbSwordMdl[player & 3], 1);
    }
    if (inSlot > 0) {
        OrbPlayMotion(player, inSlot, TRUE);
    }
    if (orbFlySlot > 0 && orbFlyWant > 0.0f) {
        BoardModelMotionShiftSet(mdl, orbFlySlot, 0.0f, 6.0f, HU3D_MOTATTR_LOOP);
    }
    if (inSlot > 0) {
        BoardPlayerMotionKill(player, inSlot);
    }
}

/* each step while he is in the warp: out again on the space after the target (or at a fork, where the
   player has to pick a way) */
/* hidden after a Chaos Snap: TRUE once he has passed the space he cut down (or reaches a fork),
   so he comes out of the warp on the space after his target */
static BOOL OrbSnapStep(s32 player, s32 space)
{
    BoardSpace *data = BoardSpaceGet(0, space);

    if (!orbSnapHidden) {
        return FALSE;
    }
    if (orbSnapPassed || (data != NULL && data->link_cnt > 1)) {
        return TRUE;
    }
    if (space == orbSnapTarget) {
        orbSnapPassed = TRUE;
    }
    return FALSE;
}

/* every step of the flight (and right after the roll): a rival, or a rival's character space, up to two
   spaces ahead that he will still pass gets the Chaos Snap. 'left' = counted spaces still to go. */
static void OrbSwordCheck(s32 player, s32 space, s32 left)
{
    s32 range = (left < ORB_SNAP_RANGE) ? left : ORB_SNAP_RANGE;
    s32 owner;
    s32 i;
    s32 j;
    s32 k;
    BOOL done;

    if (range <= 0) {
        return;
    }
    orbThrowAll = TRUE;
    orbThrowNum = 0;
    OrbThrowWalk(space, range, 1, 0, 0);
    orbThrowAll = FALSE;
    for (i = 0; i < orbThrowNum; i++) {
        s32 s = orbThrowList[i];

        for (j = 0; j < 4; j++) {
            if (j != player && GWPlayer[j].space_curr == s && !(orbSnapPlayers & (1 << j))) {
                orbSnapPlayers |= 1 << j;
                OrbSnapAttack(player, j, s);
            }
        }
        owner = OrbMasuOwnerGet(s);
        if (owner >= 0 && owner < 4 && owner != player && OrbKindGet(OrbMasuGet(s)) == ORB_KIND_SPACE) {
            done = FALSE;
            for (k = 0; k < orbSnapSpaceNum; k++) {
                if (orbSnapSpaces[k] == s) {
                    done = TRUE;
                }
            }
            if (!done && orbSnapSpaceNum < ORB_SNAP_MAX) {
                orbSnapSpaces[orbSnapSpaceNum++] = s;
                OrbSnapAttack(player, -1, s);
            }
        }
    }
}

/* ---- Pangoro: Circle Throw (Kyle 2026-12-14) ----
 * Used before the roll, it lasts 3 turns (Kyle 12-15; was this move only). On each of those moves, every
 * rival standing on a space he walks onto (the last one too) is grabbed. v17z281 (Kyle's round 4): they turn to face him, he goes for his punch (his own MP4
 * punch wind-up) but the punching right arm wraps round them instead (ORB_FILE_PG_GRAB ends in his idle
 * with that arm IK'd round a rival at ORB_CT_HOLD_*); as it closes they throw their hands up (MP4 move
 * 0x46). He spins stepping round on his walk legs (ORB_FILE_PG_SPIN loop, faster with the spin); in the
 * throw they ride his paw until he lets go, screaming (their 0x128 voice).
 * He whirls round faster and faster, winds up and lets go on the swing across his front (ORB_FILE_PG_THROW,
 * into his own Physical attack 1). They fly off curled up as if shot from a cannon (MP4 move 0x08), drop
 * onto a random space (Kyle's pick; red/blue spaces first, as the Tweester) behind a cloud of smoke, and
 * sit there dizzy (0x0A) before getting up (0x09). No coins change hands. */
#define ORB_CT_SPIN_FRAMES 80
#define ORB_CT_SPIN_MAX 26.0f   /* degrees a frame at full speed */
#define ORB_CT_RELEASE 27.0f    /* v17z281: throw move frame where his right paw whips forward */
#define ORB_CT_HUG_FRAME 36.0f  /* v17z281: grab move frame where his punching arm closes round them */
#define ORB_CT_LIFT 0.5f        /* v17z280: how far off the ground the spin swings them (of the hold height) */
/* where he holds the rival's waist, in his own frame (x his left, z ahead): pangoro/tools/ctmot2.py HOLD_C */
#define ORB_CT_HOLD_X -38.0f /* v17z281: held in his right (punching) arm, ctmot4.py HOLD_C */
#define ORB_CT_HOLD_Y 118.0f
#define ORB_CT_HOLD_Z 60.0f
#define ORB_CT_WAIST 70.0f      /* a character's feet to waist */
#define ORB_CT_MOT_HANDSUP 0x46 /* MP4 character moves (every character and guest has them) */
#define ORB_CT_MOT_CANNON 0x08
#define ORB_CT_MOT_SIT 0x0A
#define ORB_CT_MOT_GETUP 0x09

/* the held rival's feet, from his position and facing */
static void OrbCtHoldPos(Vec *here, float yaw, float lift, Vec *out)
{
    out->x = here->x + ORB_CT_HOLD_X * cosd(yaw) + ORB_CT_HOLD_Z * sind(yaw);
    out->z = here->z - ORB_CT_HOLD_X * sind(yaw) + ORB_CT_HOLD_Z * cosd(yaw);
    out->y = here->y + (ORB_CT_HOLD_Y - ORB_CT_WAIST) * lift;
}

static void OrbCtSmoke(Vec *at, s32 n)
{
    Vec p;
    s32 i;

    CharEffectLayerSet(2);
    for (i = 0; i < n; i++) {
        p = *at;
        p.x += 45.0f * cosd(i * 360.0f / n);
        p.z += 45.0f * sind(i * 360.0f / n);
        p.y += 20.0f + 25.0f * (i & 1);
        CharEffectSmokeCreate(1, &p);
    }
    p = *at;
    p.y += 50.0f;
    CharEffectSmokeCreate(1, &p);
}

static void OrbCircleThrow(s32 player, s32 victim, s32 space)
{
    s16 mdl = BoardPlayerModelGet(player);
    s16 vmdl = BoardPlayerModelGet(victim);
    s32 chr = GWPlayer[player].character;
    s32 grabSlot = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_PG_GRAB));
    s32 throwSlot = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_PG_THROW));
    s32 spinSlot = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_PG_SPIN)); /* orb-test21 and later */
    Vec paw;
    Vec pawPrev;
    s32 upMot = BoardPlayerMotionCreate(victim, DATA_MAKE_NUM(DATADIR_MARIOMOT, ORB_CT_MOT_HANDSUP));
    s32 ballMot = BoardPlayerMotionCreate(victim, DATA_MAKE_NUM(DATADIR_MARIOMOT, ORB_CT_MOT_CANNON));
    s32 sitMot = BoardPlayerMotionCreate(victim, DATA_MAKE_NUM(DATADIR_MARIOMOT, ORB_CT_MOT_SIT));
    s32 upAgainMot = BoardPlayerMotionCreate(victim, DATA_MAKE_NUM(DATADIR_MARIOMOT, ORB_CT_MOT_GETUP));
    s32 dest = Orb7ThrowSpaceGet(player, space);
    s32 se = -1;
    s32 t;
    s32 guard;
    BOOL hugged = FALSE;
    float yaw0 = BoardPlayerRotYGet(player);
    float yaw;
    float speed = 0.0f;
    float mt;
    Vec base;
    Vec here;
    Vec there;
    Vec hold;
    Vec vel;
    Vec p;
    Vec from;

    OSReport("circle throw: player %d grabs %d on space %d -> space %d (mots %d %d / %d %d %d %d)\n", player, victim,
        space, dest, grabSlot, throwSlot, upMot, ballMot, sitMot, upAgainMot);
    BoardSpacePosGet(0, space, &base);
    /* step apart: Pangoro 60 behind the space's middle, the rival on the ground under where he will hold them */
    here = base;
    here.x -= sind(yaw0) * 60.0f;
    here.z -= cosd(yaw0) * 60.0f;
    OrbCtHoldPos(&here, yaw0, 0.0f, &there);
    BoardPlayerIdleSet(victim);
    {
        Vec a;
        Vec b;

        BoardPlayerPosGet(player, &a);
        BoardPlayerPosGet(victim, &b);
        for (t = 1; t <= 10; t++) {
            float k = t / 10.0f;

            p.x = a.x + (here.x - a.x) * k;
            p.y = a.y + (here.y - a.y) * k;
            p.z = a.z + (here.z - a.z) * k;
            BoardPlayerPosSetV(player, &p);
            p.x = b.x + (there.x - b.x) * k;
            p.y = b.y + (there.y - b.y) * k;
            p.z = b.z + (there.z - b.z) * k;
            BoardPlayerPosSetV(victim, &p);
            BoardPlayerRotYSet(victim, yaw0 + 180.0f);
            HuPrcVSleep();
        }
    }
    /* the grab: his arm swings out and round them; as it closes they throw their hands up */
    CharFXPlay(chr, 0x124);
    if (grabSlot > 0) {
        BoardModelMotionShiftSet(mdl, grabSlot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    }
    for (guard = 0; guard < 120; guard++) {
        HuPrcVSleep();
        mt = (grabSlot > 0) ? BoardModelMotionTimeGet(mdl) : ORB_CT_HUG_FRAME + guard;
        if (!hugged && mt >= ORB_CT_HUG_FRAME) {
            hugged = TRUE;
            HuAudFXPlay(SFX_HIT);
            CharFXPlay(GWPlayer[victim].character, 0x128); /* v17z286 (Kyle 12-14): the squash yell when grabbed */
            omVibrate(victim, 12, 4, 2);
            if (upMot > 0) {
                BoardPlayerMotionShiftSet(victim, upMot, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            }
        }
        if (grabSlot <= 0 ? guard >= 22 : BoardModelMotionEndCheck(mdl)) {
            break;
        }
    }
    if (!hugged && upMot > 0) {
        BoardPlayerMotionShiftSet(victim, upMot, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
    }
    HuPrcSleep(6);
    /* the whirl: faster and faster, the rival hugged to his chest */
    se = Orb7FXPlay(0x372);
    yaw = yaw0;
    if (spinSlot > 0) {
        BoardModelMotionShiftSet(mdl, spinSlot, 0.0f, 6.0f, HU3D_MOTATTR_LOOP); /* stepping round */
    }
    for (t = 0; t < ORB_CT_SPIN_FRAMES; t++) {
        float k = (float)t / ORB_CT_SPIN_FRAMES;

        speed = ORB_CT_SPIN_MAX * ((k < 0.6f) ? k / 0.6f : 1.0f);
        yaw += speed;
        BoardPlayerRotYSet(player, yaw);
        if (spinSlot > 0) {
            BoardModelMotionSpeedSet(mdl, 0.7f + 1.5f * speed / ORB_CT_SPIN_MAX);
        }
        /* v17z280: face to face in his arm, swung up off the ground as he speeds up */
        OrbCtHoldPos(&here, yaw, ORB_CT_LIFT * ((t < 40) ? t / 40.0f : 1.0f), &hold);
        BoardPlayerPosSetV(victim, &hold);
        BoardPlayerRotYSet(victim, yaw + 180.0f);
        if ((t % 20) == 0) {
            omVibrate(victim, 12, 4, 2);
        }
        HuPrcVSleep();
    }
    /* the wind-up and release: he keeps turning while the throw move swings across */
    CharFXPlay(chr, 0x125);
    if (spinSlot > 0) {
        BoardModelMotionSpeedSet(mdl, 1.0f);
    }
    if (throwSlot > 0) {
        BoardModelMotionShiftSet(mdl, throwSlot, 0.0f, 2.0f, HU3D_MOTATTR_NONE);
    }
    pawPrev = hold;
    for (t = 0; t < 120; t++) {
        mt = (throwSlot > 0) ? BoardModelMotionTimeGet(mdl) : (float)t;
        if (mt >= ORB_CT_RELEASE) {
            break;
        }
        speed *= 0.9f;
        yaw += speed;
        BoardPlayerRotYSet(player, yaw);
        if (throwSlot > 0 && t >= 2) {
            /* v17z281: they ride his right paw through the wind-up and the swing (drawn last frame) */
            Hu3DModelObjPosGet(BoardModelIDGet(mdl), "RHand", &paw);
            paw.y -= ORB_CT_WAIST;
            if (paw.y < here.y) {
                paw.y = here.y;
            }
            pawPrev = hold;
            hold = paw;
        }
        else {
            OrbCtHoldPos(&here, yaw, ORB_CT_LIFT, &hold);
            pawPrev = hold;
        }
        BoardPlayerPosSetV(victim, &hold);
        BoardPlayerRotYSet(victim, yaw + 180.0f);
        HuPrcVSleep();
    }
    /* let go: off they fly curled up like a cannon shot, along the swing (his right) and up */
    HuAudFXPlay(SFX_SWING);
    CharFXPlay(GWPlayer[victim].character, 0x123); /* v17z286 (Kyle 12-14): their "ouch" as they are thrown */
    if (ballMot > 0) {
        BoardPlayerMotionShiftSet(victim, ballMot, 0.0f, 3.0f, HU3D_MOTATTR_LOOP);
    }
    vel.x = hold.x - pawPrev.x;
    vel.z = hold.z - pawPrev.z;
    {
        float len = sqrtf(vel.x * vel.x + vel.z * vel.z);

        if (len < 1.0f) {
            /* no paw reading: along the spin, as v17z279 */
            vel.x = cosd(yaw);
            vel.z = -sind(yaw);
            len = 1.0f;
        }
        vel.x = vel.x / len * 24.0f;
        vel.z = vel.z / len * 24.0f;
    }
    vel.y = 24.0f;
    p = hold;
    for (t = 0; t < 50; t++) {
        p.x += vel.x;
        p.y += vel.y;
        p.z += vel.z;
        vel.y -= 0.35f;
        BoardPlayerPosSetV(victim, &p);
        BoardPlayerRotYSet(victim, yaw + t * 12.0f);
        HuPrcVSleep();
    }
    if (se >= 0) {
        HuAudFXStop(se);
        se = -1;
    }
    for (guard = 0; throwSlot > 0 && !BoardModelMotionEndCheck(mdl) && guard < 150; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerIdleSet(player);
    /* the landing: a cut to the space they drop on; a smoke cloud hides the impact */
    Orb7WipeSet(TRUE);
    BoardModelVisibilitySet(vmdl, 1);
    GWPlayer[victim].space_curr = dest;
    BoardSpacePosGet(0, dest, &base);
    from = base;
    from.y += 700.0f;
    BoardPlayerPosSetV(victim, &from);
    BoardPlayerRotSet(victim, 0.0f, 0.0f, 0.0f);
    Orb7CameraSnapTo(victim);
    Orb7WipeSet(FALSE);
    for (t = 1; t <= 40; t++) {
        float k = (float)t / 40.0f;

        p.x = base.x;
        p.z = base.z;
        p.y = from.y + (base.y - from.y) * (k * k);
        BoardPlayerPosSetV(victim, &p);
        BoardPlayerRotYSet(victim, 25.0f * (40 - t));
        if (t == 34) {
            OrbCtSmoke(&base, 6); /* up before they touch down */
        }
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(victim, &base);
    BoardPlayerRotSet(victim, 0.0f, 0.0f, 0.0f);
    Orb7FXPlay(0x323); /* MP7 cannon landing thud */
    HuAudFXPlay(SFX_HIT);
    omVibrate(victim, 20, 7, 3);
    if (sitMot > 0) {
        BoardPlayerMotionShiftSet(victim, sitMot, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    }
    OrbCtSmoke(&base, 8);
    HuPrcSleep(80); /* the cloud clears: sitting there, dizzy */
    if (upAgainMot > 0) {
        BoardPlayerMotionShiftSet(victim, upAgainMot, 0.0f, 6.0f, HU3D_MOTATTR_NONE);
        for (guard = 0; !BoardModelMotionEndCheck(vmdl) && guard < 90; guard++) {
            HuPrcVSleep();
        }
    }
    BoardPlayerIdleSet(victim);
    HuPrcSleep(10);
    /* back to Pangoro, on his space again, facing the way he walks */
    Orb7WipeSet(TRUE);
    BoardSpacePosGet(0, space, &base);
    BoardPlayerPosSetV(player, &base);
    BoardPlayerRotYSet(player, yaw0);
    Orb7CameraSnapTo(player);
    Orb7WipeSet(FALSE);
    if (grabSlot > 0) {
        BoardPlayerMotionKill(player, grabSlot);
    }
    if (throwSlot > 0) {
        BoardPlayerMotionKill(player, throwSlot);
    }
    if (spinSlot > 0) {
        BoardPlayerMotionKill(player, spinSlot);
    }
    if (upMot > 0) {
        BoardPlayerMotionKill(victim, upMot);
    }
    if (ballMot > 0) {
        BoardPlayerMotionKill(victim, ballMot);
    }
    if (sitMot > 0) {
        BoardPlayerMotionKill(victim, sitMot);
    }
    if (upAgainMot > 0) {
        BoardPlayerMotionKill(victim, upAgainMot);
    }
}

/* each space Pangoro walks onto under Circle Throw */
static void OrbCircleThrowCheck(s32 player, s32 space)
{
    s32 j;

    for (j = 0; j < 4; j++) {
        if (j == player || (orbCtDone & (1 << j)) || GWPlayer[j].space_curr != space) {
            continue;
        }
        if (GWPlayer[j].bowser_suit || BoardPlayerSizeGet(j) == 2) {
            continue; /* a Bowser Suit or a giant is too big to throw */
        }
        orbCtDone |= 1 << j;
        OrbCircleThrow(player, j, space);
    }
}

/* ---- Bowser: Fire Breath ---- */

static Vec orbFirePath[ORB_FIRE_SPACES + 2];
static float orbFireLen[ORB_FIRE_SPACES + 2]; /* path length up to each point */
static s32 orbFirePathNum;
static float orbFireFront;
static BOOL orbFireEmit;
static s16 orbFirePar = -1;

static void OrbFirePathPos(float s, Vec *out)
{
    s32 i;
    float u;

    if (orbFirePathNum < 2 || s <= 0.0f) {
        *out = orbFirePath[0];
        return;
    }
    for (i = 1; i < orbFirePathNum; i++) {
        if (s <= orbFireLen[i] || i == orbFirePathNum - 1) {
            u = (s - orbFireLen[i - 1]) / (orbFireLen[i] - orbFireLen[i - 1] + 0.001f);
            if (u > 1.0f) {
                u = 1.0f;
            }
            out->x = orbFirePath[i - 1].x + (orbFirePath[i].x - orbFirePath[i - 1].x) * u;
            out->y = orbFirePath[i - 1].y + (orbFirePath[i].y - orbFirePath[i - 1].y) * u;
            out->z = orbFirePath[i - 1].z + (orbFirePath[i].z - orbFirePath[i - 1].z) * u;
            return;
        }
    }
}

/* the flames follow the board path (it can bend), like bowser.c BowserFireHook otherwise:
   vel.x = distance along the path, vel.y/vel.z = sideways drift, accel.x = speed */
static void OrbFireHook(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix)
{
    HU3DPARTICLEDATA *p;
    Vec pos;
    s32 i;
    s32 n;

    if (particle->count == 0) {
        p = particle->data;
        for (i = 0; i < particle->maxCnt; i++, p++) {
            p->scale = 0.0f;
        }
        particle->count = 1;
        particle->dataCnt = 0;
    }
    for (n = 0; orbFireEmit && n < 2; n++) { /* two new flames a frame */
        p = particle->data;
        for (i = 0; i < particle->maxCnt; i++, p++) {
            if (p->scale == 0.0f) {
                p->vel.x = 0.0f;
                p->vel.y = (BoardRandFloat() - 0.5f) * 1.6f;
                p->vel.z = (BoardRandFloat() - 0.5f) * 1.6f;
                p->accel.x = 13.0f + 4.0f * BoardRandFloat();
                p->accel.y = 0.0f;
                p->accel.z = 0.0f;
                p->color.r = p->color.g = p->color.b = 255;
                p->color.a = 250;
                p->scale = 40.0f;
                p->pos = orbFirePath[0];
                particle->dataCnt++;
                break;
            }
        }
    }
    p = particle->data;
    for (i = 0; i < particle->maxCnt; i++, p++) {
        if (p->scale == 0.0f) {
            continue;
        }
        p->vel.x += p->accel.x;
        if (p->vel.x > orbFireFront) {
            p->vel.x = orbFireFront;
        }
        OrbFirePathPos(p->vel.x, &pos);
        p->accel.y += p->vel.y;
        p->accel.z += p->vel.z;
        p->pos.x = pos.x + p->accel.y;
        p->pos.y = pos.y + 0.4f * (p->accel.y + p->accel.z);
        p->pos.z = pos.z + p->accel.z;
        p->scale *= 1.035f;
        if (p->color.a <= 9 || p->vel.x >= orbFirePathNum * 1000.0f) {
            p->color.a = 0;
            p->scale = 0.0f;
            particle->dataCnt--;
            continue;
        }
        p->color.a -= (p->vel.x >= orbFireFront - 1.0f) ? 9 : 4;
    }
}

/* Fire Breath: 5 spaces ahead or behind (the player picks), every orb lying there that is not his
   burns up, every rival standing there loses 10 coins */
static void OrbBowserFireExec(s32 player)
{
    Vec pos;
    Vec mouth;
    s16 mdl = BoardPlayerModelGet(player);
    s16 patch[ORB_FIRE_PATCH_MAX];
    s16 patchSpace[ORB_FIRE_PATCH_MAX];
    s32 patchNum = 0;
    s32 hitMask = 0;
    s32 burnt[ORB_THROW_MAX];
    s32 slot;
    s32 fx;
    s32 dir;
    s32 ahead;
    s32 behind;
    s32 space;
    s32 orb;
    s32 t;
    s32 i;
    s32 j;
    ANIMDATA *anim;
    void *data;

    if (GWPlayer[player].com) {
        ahead = behind = 0;
        orbThrowAll = TRUE;
        for (dir = 1; dir >= -1; dir -= 2) {
            orbThrowNum = 0;
            OrbThrowWalk(GWPlayer[player].space_curr, ORB_FIRE_SPACES, dir, 0, 0);
            for (i = 0; i < orbThrowNum; i++) {
                for (j = 0; j < 4; j++) {
                    if (j != player && GWPlayer[j].space_curr == orbThrowList[i]) {
                        if (dir > 0) {
                            ahead++;
                        } else {
                            behind++;
                        }
                    }
                }
            }
        }
        dir = (behind > ahead) ? -1 : 1;
    } else {
        orbUseText[0] = 0;
        OrbTextCat(orbUseText, sizeof(orbUseText), "Which way do you breathe fire?\n\x0F""Ahead  \x0F""Behind");
        BoardWinCreateChoice(2, (uintptr_t)orbUseText, -1, 0);
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        dir = (BoardWinChoiceGet() == 1) ? -1 : 1;
    }
    orbThrowAll = TRUE;
    orbThrowNum = 0;
    OrbThrowWalk(GWPlayer[player].space_curr, ORB_FIRE_SPACES, dir, 0, 0);
    orbThrowAll = FALSE;
    /* the path the flames follow: the mouth, then one space per step (the first branch at a fork) */
    BoardPlayerPosGet(player, &pos);
    orbFirePathNum = 1;
    for (t = 1; t <= ORB_FIRE_SPACES; t++) {
        for (i = 0; i < orbThrowNum; i++) {
            if (orbThrowDist[i] * dir == t) {
                BoardSpacePosGet(0, orbThrowList[i], &orbFirePath[orbFirePathNum]);
                orbFirePath[orbFirePathNum].y += 25.0f;
                orbFirePathNum++;
                break;
            }
        }
    }
    if (orbFirePathNum > 1) {
        BoardPlayerRotYSet(player, OrbYawTo(&pos, &orbFirePath[1]));
    }
    for (i = 0; i < orbThrowNum; i++) {
        burnt[i] = 0;
    }
    BoardPlayerIdleSet(player);
    HuPrcSleep(10);
    slot = BoardPlayerMotionCreate(player, OrbDataNum(ORB_FILE_BW_FIRE));
    if (slot > 0) {
        BoardModelMotionShiftSet(mdl, slot, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        HuPrcSleep(8);
        {
            s32 waitGuard = 0; /* audit 12-11: never wait forever */
            while ((BoardModelMotionTimeGet(mdl) < 28.0f && !BoardModelMotionEndCheck(mdl)) && waitGuard++ < 600) {
                HuPrcVSleep();
            }
        }
    }
    Hu3DModelObjPosGet(BoardModelIDGet(mdl), "itemhook_M", &mouth);
    if (mouth.x == 0.0f && mouth.y == 0.0f && mouth.z == 0.0f) {
        mouth = pos;
        mouth.y += 110.0f;
        mouth.x += 60.0f * sind(BoardPlayerRotYGet(player));
        mouth.z += 60.0f * cosd(BoardPlayerRotYGet(player));
    }
    orbFirePath[0] = mouth;
    orbFireLen[0] = 0.0f;
    for (i = 1; i < orbFirePathNum; i++) {
        orbFireLen[i] = orbFireLen[i - 1] + VECDistance(&orbFirePath[i - 1], &orbFirePath[i]);
    }
    orbFireFront = 0.0f;
    orbFireEmit = TRUE;
    data = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_BOARD, 106), HU_MEMNUM_OVL, HEAP_MODEL);
    anim = (data != NULL) ? HuSprAnimRead(data) : NULL;
    orbFirePar = -1;
    if (anim != NULL) {
        orbFirePar = Hu3DParticleCreate(anim, 120);
        Hu3DParticleColSet(orbFirePar, 255, 255, 255);
        Hu3DParticleHookSet(orbFirePar, OrbFireHook);
        Hu3DParticleBlendModeSet(orbFirePar, 1);
        Hu3DModelLayerSet(orbFirePar, 2);
    }
    fx = HuAudFXPlay(SFX_BURN);
    omVibrate(player, 12, 6, 6);
    for (t = 0; t < 100; t++) {
        if (orbFirePathNum > 1) {
            orbFireFront += ORB_FIRE_SPEED;
        }
        /* the front reaches a space: its orbs burn, rivals there are hit, a flame stays on it a while */
        for (i = 0; i < orbThrowNum; i++) {
            s32 step = orbThrowDist[i] * dir;

            if (burnt[i] || step < 1 || step >= orbFirePathNum || orbFireFront < orbFireLen[step]) {
                continue;
            }
            burnt[i] = 1;
            space = orbThrowList[i];
            BoardSpacePosGet(0, space, &pos);
            if (patchNum < ORB_FIRE_PATCH_MAX) {
                patch[patchNum] = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 102), NULL, 0);
                if (patch[patchNum] != -1) {
                    BoardModelPosSetV(patch[patchNum], &pos);
                    BoardModelScaleSet(patch[patchNum], 1.0f, 1.0f, 1.0f);
                    BoardModelLayerSet(patch[patchNum], 2);
                    patchSpace[patchNum] = space;
                    patchNum++;
                }
            }
            orb = OrbMasuGet(space);
            if (orb != ORB_NONE && OrbMasuOwnerGet(space) != player) {
                pos.y += 40.0f;
                OrbPoof(&pos);
                OrbMasuClear(space);
            }
            for (j = 0; j < 4; j++) {
                if (j != player && GWPlayer[j].space_curr == space && !(hitMask & (1 << j))) {
                    hitMask |= 1 << j;
                    BoardPlayerMotionShiftSet(j, 6, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
                    OrbHitVoice(j);
                }
            }
        }
        if (t == 70) {
            orbFireEmit = FALSE;
        }
        HuPrcVSleep();
    }
    HuAudFXFadeOut(fx, 500);
    if (slot > 0) {
        {
            s32 waitGuard = 0; /* audit 12-11: never wait forever */
            while ((!BoardModelMotionEndCheck(mdl)) && waitGuard++ < 600) {
                HuPrcVSleep();
            }
        }
    }
    BoardPlayerIdleSet(player);
    HuPrcSleep(20);
    for (i = 0; i < patchNum; i++) {
        BoardSpacePosGet(0, patchSpace[i], &pos);
        OrbPoof(&pos);
        BoardModelKill(patch[i]);
    }
    if (orbFirePar != -1) {
        Hu3DModelKill(orbFirePar);
        orbFirePar = -1;
    }
    if (slot > 0) {
        BoardPlayerMotionKill(player, slot);
    }
    for (j = 0; j < 4; j++) {
        if (hitMask & (1 << j)) {
            OrbSayf("Burned! ", -1, "");
            OrbCoinsMove(j, -1, 10);
            BoardPlayerIdleSet(j);
        }
    }
    if (hitMask == 0) {
        OrbUseSay("Nobody was caught in the flames...");
    }
}

/* ---- Koopa Kid: Koopa Kid Crew ---- */

typedef struct {
    s16 mdl;
    s16 shell;
    s32 rival;
    s32 orb;
    Vec home;
    Vec at;
    s32 color; /* Koopa Kid colour (when the colour picker is in) */
} OrbKid;

static s32 orbKidMot[] = { DATA_MAKE_NUM(DATADIR_BGUEST, 0x22), DATA_MAKE_NUM(DATADIR_BGUEST, 0x23), -1 };

static void OrbKidHop(OrbKid *kid, s32 num, BOOL back, s32 frames)
{
    Vec from;
    Vec to;
    Vec p;
    float u;
    s32 t;
    s32 k;

    for (k = 0; k < num; k++) {
        from = back ? kid[k].at : kid[k].home;
        to = back ? kid[k].home : kid[k].at;
        BoardModelRotYSet(kid[k].mdl, OrbYawTo(&from, &to));
        BoardModelMotionStart(kid[k].mdl, 2, HU3D_MOTATTR_LOOP);
    }
    for (t = 1; t <= frames; t++) {
        u = (float)t / frames;
        for (k = 0; k < num; k++) {
            from = back ? kid[k].at : kid[k].home;
            to = back ? kid[k].home : kid[k].at;
            p.x = from.x + (to.x - from.x) * u;
            p.z = from.z + (to.z - from.z) * u;
            p.y = from.y + (to.y - from.y) * u + 40.0f * fabs(sind(u * 540.0f)); /* three hops */
            BoardModelPosSetV(kid[k].mdl, &p);
            if (back && kid[k].shell != -1) {
                BoardModelPosSet(kid[k].shell, p.x, p.y + 80.0f, p.z);
            }
        }
        HuPrcVSleep();
    }
    for (k = 0; k < num; k++) {
        BoardModelMotionStart(kid[k].mdl, 1, HU3D_MOTATTR_LOOP);
    }
}

/* the brothers run over, each takes an orb out of a rival's hands and carries it back */
static void OrbKoopaCrewShow(s32 player, s32 *rivals, s32 *orbs, s32 num)
{
    OrbKid kid[ORB_KID_MAX];
#ifdef KOOPA_KID_COLOR_MAX
    s32 cols[ORB_KID_MAX];
#endif
    Vec pos;
    Vec me;
    float a;
    s32 n = 0;
    s32 t;
    s32 k;

    BoardPlayerPosGet(player, &me);
    for (k = 0; k < num && n < ORB_KID_MAX; k++) {
        kid[n].mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BGUEST, 0x21), orbKidMot, 0);
        if (kid[n].mdl == -1) {
            continue;
        }
#ifdef KOOPA_KID_COLOR_MAX
        /* Kyle 12-11: every Koopa Kid that is not a board host wears a random colour that is not the one
           the Koopa Kid player picked; the brothers also differ from each other while there are enough */
        if (n == 0) {
            KoopaKidColorRandomSet(cols, ORB_KID_MAX);
        }
        kid[n].color = cols[n];
        KoopaKidColorModelSet(kid[n].mdl, kid[n].color);
#endif
        a = BoardPlayerRotYGet(player) + 90.0f + 60.0f * (n - 1);
        kid[n].home.x = me.x + 80.0f * sind(a);
        kid[n].home.y = me.y;
        kid[n].home.z = me.z + 80.0f * cosd(a);
        BoardPlayerPosGet(rivals[k], &pos);
        kid[n].at.x = pos.x + (kid[n].home.x - pos.x) * 60.0f / (VECDistance(&pos, &kid[n].home) + 0.01f);
        kid[n].at.y = pos.y;
        kid[n].at.z = pos.z + (kid[n].home.z - pos.z) * 60.0f / (VECDistance(&pos, &kid[n].home) + 0.01f);
        kid[n].rival = rivals[k];
        kid[n].orb = orbs[k];
        kid[n].shell = -1;
        BoardModelScaleSet(kid[n].mdl, 0.8f, 0.8f, 0.8f); /* little brothers */
        BoardModelPosSetV(kid[n].mdl, &kid[n].home);
        BoardModelRotYSet(kid[n].mdl, OrbYawTo(&kid[n].home, &pos));
        BoardModelMotionStart(kid[n].mdl, 1, HU3D_MOTATTR_LOOP);
        OrbPoof(&kid[n].home);
        n++;
    }
    if (n == 0) {
        return;
    }
    HuAudFXPlay(SFX_POOF);
    HuPrcSleep(30);
    OrbKidHop(kid, n, FALSE, 50);
    /* the orb pops out of the rival's hands into the kid's */
    HuAudFXPlay(SFX_STEAL);
    for (k = 0; k < n; k++) {
        BoardPlayerMotionShiftSet(kid[k].rival, 6, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
        kid[k].shell = BoardModelCreate(OrbDataNum(OrbShellFile(kid[k].orb)), NULL, 0);
    }
    for (t = 0; t <= 24; t++) {
        for (k = 0; k < n; k++) {
            if (kid[k].shell == -1) {
                continue;
            }
            BoardPlayerPosGet(kid[k].rival, &pos);
            a = t / 24.0f;
            BoardModelPosSet(kid[k].shell, pos.x + (kid[k].at.x - pos.x) * a, pos.y + 80.0f + 60.0f * sind(a * 180.0f) + 15.0f * a,
                kid[k].at.z + (pos.z - kid[k].at.z) * (1.0f - a));
        }
        HuPrcVSleep();
    }
    BoardModelMotionStart(kid[0].mdl, 1, HU3D_MOTATTR_LOOP);
    for (k = 0; k < n; k++) {
        BoardPlayerIdleSet(kid[k].rival);
    }
    OrbKidHop(kid, n, TRUE, 50);
    /* into Koopa Kid's hands, and the brothers are gone */
    for (t = 0; t <= 16; t++) {
        for (k = 0; k < n; k++) {
            if (kid[k].shell != -1) {
                a = t / 16.0f;
                BoardModelPosSet(kid[k].shell, kid[k].home.x + (me.x - kid[k].home.x) * a, kid[k].home.y + 80.0f - 20.0f * a,
                    kid[k].home.z + (me.z - kid[k].home.z) * a);
                BoardModelScaleSet(kid[k].shell, 1.0f - a, 1.0f - a, 1.0f - a);
            }
        }
        HuPrcVSleep();
    }
    HuAudFXPlay(0x30D);
    HuPrcSleep(10);
    HuAudFXPlay(SFX_POOF);
    for (k = 0; k < n; k++) {
        OrbPoof(&kid[k].home);
        if (kid[k].shell != -1) {
            BoardModelKill(kid[k].shell);
        }
        BoardModelKill(kid[k].mdl);
    }
    HuPrcSleep(20);
}

/* ---- every frame (OrbMasuDispUpdate) ---- */

static void OrbAnimUpdate(void)
{
    if (!orbAnimInit) {
        OrbAnimReset();
    }
    OrbBananaUpdate();
    OrbFlyUpdate();
    if (orbCamMode != ORB_CAM_OFF && orbCamMode != ORB_CAM_WALK && orbFlyPlayer < 0) {
        OrbCamRelease(-1); /* v17z327: never leave the orb's camera on once nobody flies */
    }
    OrbSwordIdleUpdate();
    OrbMagicUpdate();
}

/* board made anew (after a minigame): its models are gone, so is every animation */
static void OrbAnimReset(void)
{
    s32 i;

    for (i = 0; i < ORB_BANANA_MAX; i++) {
        orbBananaMdl[i] = -1;
        orbBananaState[i] = 0;
    }
    orbFlyPlayer = -1;
    orbFlyH = 0.0f;
    orbFlyWant = 0.0f;
    orbFlySlot = -1;
    for (i = 0; i < 4; i++) {
        orbSwordMdl[i] = -1;
        orbSwordIdleSlot[i] = -1; /* the board's models (and their motions, the sword) are new */
        orbSwordIdleOn[i] = FALSE;
        orbSwordAway[i] = FALSE;
    }
    orbFirePar = -1;
    orbSnapHidden = FALSE;
    orbLnCamMdl = -1;
    orbLnCamSaved = FALSE;
    orbCamMode = ORB_CAM_OFF; /* v17z327 (the new board's camera has no pos_calc) */
    orbCamPlayer = -1;
    orbFlyLaunch = FALSE;
    orbFlyTakeoff = FALSE;
    orbJetPar = -1;
    orbJetOn = FALSE;
    orbAnimInit = TRUE;
}

/* Koopa Kid Crew: one random orb from each rival; if they do not all fit, Koopa Kid keeps the ones he
   picks (a Bowser Suit he holds stays where it is) */
static void OrbKoopaCrewExec(s32 player)
{
    s32 pool[ORB_HOLD_MAX + 3];
    s32 num = 0;
    s32 room;
    s32 slot;
    s32 keep;
    s32 best;
    s32 i;
    s32 j;

    s32 rivals[3];

    OrbUseSay("Koopa Kid calls his brothers!");
    for (i = 0; i < 4; i++) {
        if (i == player || OrbCount(i) == 0) {
            continue;
        }
        do {
            slot = BoardRandMod(ORB_HOLD_MAX);
        } while (OrbGetSlot(i, slot) == ORB_NONE);
        rivals[num] = i;
        pool[num++] = OrbRemoveSlot(i, slot);
    }
    if (num == 0) {
        OrbUseSay("Nobody had any Orbs...");
        return;
    }
    OrbKoopaCrewShow(player, rivals, pool, num);
    for (i = ORB_HOLD_MAX - 1; i >= 0; i--) {
        if (OrbGetSlot(player, i) != ORB_NONE) {
            pool[num++] = OrbRemoveSlot(player, i);
        }
    }
    room = ORB_HOLD_MAX - BoardPlayerItemCount(player);
    if (num <= room) {
        for (i = 0; i < num; i++) {
            OrbAdd(player, pool[i]);
        }
        OrbUseSay("The brothers bring back their Orbs!");
        return;
    }
    for (keep = 0; keep < room; keep++) {
        if (GWPlayer[player].com) {
            best = 0;
            for (i = 1; i < num; i++) {
                if (OrbComValue(player, pool[i]) > OrbComValue(player, pool[best])) {
                    best = i;
                }
            }
        } else {
            orbUseText[0] = 0;
            OrbTextCat(orbUseText, sizeof(orbUseText), "Which Orb do you keep?");
            for (i = 0; i < num; i++) {
                OrbTextCat(orbUseText, sizeof(orbUseText), "\n\x0F");
                OrbTextCat(orbUseText, sizeof(orbUseText), OrbNameGet(pool[i]));
                OrbTextCat(orbUseText, sizeof(orbUseText), " Orb");
            }
            BoardWinCreateChoice(2, (uintptr_t)orbUseText, -1, 0);
            BoardWinAttrSet(0x10); /* B off: a pick is needed */
            BoardWinWait();
            BoardWinKill();
            HuPrcVSleep();
            best = BoardWinChoiceGet();
            if (best < 0 || best >= num) {
                best = 0;
            }
        }
        OrbAdd(player, pool[best]);
        for (j = best; j < num - 1; j++) {
            pool[j] = pool[j + 1];
        }
        num--;
    }
}

/* ---- the rest of MP7's orbs (Kyle 2026-12-11 "finish the orbs") -----------------------------------
 * Read from MP7 capitem.c, captrap.c, capspecial.c, capmasu.c and capsule.c (main.dol). Where MP7 runs
 * its own scene (Flutter's flight, the cannon, the Vacuum wheel) MP4 gets a short stand-in with MP4's own
 * effects; the outcome is MP7's. Where the outcome itself could not be read from the code it is marked. */

/* passing a rival's roadblock: Metal breaks it (MP7 MBCapsule*Metal), Flower walks over it */
static BOOL OrbPassTrapSafe(s32 player, s32 space, s32 orb)
{
    u8 flag = orbTurnFlag[player & 3];

    if (flag & ORB_TURN_METAL) {
        /* MP7 captrap.c *Metal scenes: the roadblock is smashed, nothing is taken, the walk goes on */
        OrbMasuClear(space);
        BoardPlayerIdleSet(player);
        Orb7TrapMetalExec(player, orb, space);
        return TRUE;
    }
    if (flag & ORB_TURN_FLOWER) {
        return TRUE; /* a flower space: the trap is ignored and stays */
    }
    if ((flag & ORB_TURN_EGG) || (orbMagicMoving & (1 << (player & 3)))) {
        return TRUE; /* MP7 MBCapsuleCall: no roadblock under the Egg or the Magic Orb, it stays */
    }
    return FALSE;
}

/* Fireball (MP7 MBSpFireMain): rivals on a space passed are shot with a fireball and lose up to 10 coins;
   the walker gets them at the end of the move (orbmp7.c Orb7SpFire*) */
static void OrbPassFireball(s32 player, s32 space)
{
    if (OrbEffectGet(player) != ORB_EFFECT_FIREBALL) {
        return;
    }
    Orb7SpFireMain(player, space);
}

/* Egg (MP7 MBCapsuleTamago): an orb on the way is eaten; it becomes his own while he has room */
static void OrbPassEgg(s32 player, s32 space)
{
    s32 orb = OrbMasuGet(space);
    Vec pos;

    if (orb == ORB_NONE) {
        return;
    }
    BoardPlayerIdleSet(player);
    if (Orb7TamagoEat(player, space, orb) < 0) { /* MP7 TamagoWalk: eaten, an egg follows */
        BoardSpacePosGet(0, space, &pos);
        OrbPoof(&pos);
        HuAudFXPlay(SFX_STEAL);
        OrbMasuClear(space);
    }
    /* MP7 TamagoWalk: the orb is eaten on the way and becomes an egg that follows; MBTamagoMain hands the
       eggs over when the move ends (OrbEggEnd) */
    if (orbEggNum[player & 3] < 3) {
        orbEggGot[player & 3][orbEggNum[player & 3]++] = orb;
    }
}

/* MP7 MBTamagoMain: at the end of the move the walker faces the camera and gets each eaten orb (happy move
   9 = MP4 12 with the voice, 0x1B0039); with full hands 0x1B0039, 0x1B003A and (MP7's swap menu is not
   ported: the new one goes) 0x1B003D */
static void OrbEggEnd(s32 player)
{
    s32 i;
    s32 orb;
    s32 n = orbEggNum[player & 3];

    orbEggNum[player & 3] = 0;
    if (n <= 0) {
        Orb7TamagoEnd();
        return;
    }
    BoardPlayerIdleSet(player);
    Orb7PlayerRotate(player, 0.0f, 15);
    for (i = 0; i < n; i++) {
        orb = orbEggGot[player & 3][i];
        if (orb != ORB_KOOPA_KID) {
            Orb7TamagoOrbGet(); /* TamagoCapsuleGet: its egg shrinks away */
        }
        if (orb != ORB_KOOPA_KID && OrbCount(player) < ORB_HOLD_MAX && BoardPlayerItemCount(player) < ORB_HOLD_MAX) {
            OrbAdd(player, orb);
            BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            OrbSayOrb("You got the ", orb, ".");
            BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        } else if (orb != ORB_KOOPA_KID) {
            OrbGetFull(player, orb); /* MBTamagoMain: the same throw-away ring as an Orb Space */
        }
    }
    Orb7TamagoEnd(); /* TamagoObjKill */
}

/* self and MP7 character orbs. FALSE = not used (it is given back) */
static BOOL OrbSelfUseExec(s32 player, s32 orb)
{
    s32 space;

    switch (orb) {
        case ORB_METAL_MUSHROOM:
            orbTurnFlag[player & 3] |= ORB_TURN_METAL; /* MP7 MBPlayerMetalSet (MP7 says nothing) */
            Orb7PlayerMetalSet(player, TRUE); /* MP7 metal look, fades in over 20 frames */
            return TRUE;
        case ORB_FLUTTER:
            /* MP7 MBCapsuleHanachan: Flutter flies him to the Star space (MBMasuStarExec), the turn goes on */
            space = BoardSpaceStarGetCurr();
            if (GWBoardStarHiddenCheck() || space <= 0) {
                OrbUseSay("Flutter can't find the Star...");
                return FALSE;
            }
            Orb7Flutter(player); /* MP7 MBCapsuleHanachan: the whole flight, 1:1 */
            BoardStarExec(player, space);
            return TRUE;
        case ORB_CANNON:
            /* MP7 MBCapsuleTaihou: shot to a space nobody can tell beforehand */
            Orb7Taihou(player); /* MP7 MBCapsuleTaihou 1:1: 10-15 spaces ahead, in front of the cannon */
            return TRUE;
        case ORB_SNACK:
            if (OrbEffectGet(player) != ORB_EFFECT_NONE && OrbEffectGet(player) != ORB_EFFECT_CURSE) {
                OrbStillInEffectSay(player);
                return FALSE;
            }
            OrbEffectSet(player, ORB_EFFECT_SNACK, 3); /* MP7 MBPlayerStatusEffSet(7) + count 3 (after Orb7Hone) */
            return TRUE;
        case ORB_FIREBALL:
            OrbEffectSet(player, ORB_EFFECT_FIREBALL, 3);
            return TRUE;
        case ORB_FLOWER:
            orbTurnFlag[player & 3] |= ORB_TURN_FLOWER;
            Orb7FlowerStart(player); /* MP7 FlowerObjCreate: flowers spring up on the spaces ahead */
            return TRUE;
        case ORB_EGG:
            orbTurnFlag[player & 3] |= ORB_TURN_EGG;
            Orb7TamagoStart(player); /* MP7 TamagoObjCreate: the eggs will follow him */
            return TRUE;
        case ORB_VACUUM:
            return TRUE; /* Orb7CharUse ran MP7's whole MBCapsuleVaccum */
        case ORB_MAGIC:
            OrbEffectSet(player, ORB_EFFECT_MAGIC, 2);
            return TRUE;
        case ORB_TRIPLE_SHROOM:
            OrbEffectSet(player, ORB_EFFECT_TRIPLE, 3);
            return TRUE;
        default:
            return TRUE;
    }
}

/* roll.c: Triple 'Shroom doubles the Dice Blocks (MP7 MBSaiRepeat): 2 = double, 0 = nothing */
s32 OrbEffectDiceNum(s32 player)
{
    if (!OrbItemsOn()) {
        return 0;
    }
    return (OrbEffectGet(player) == ORB_EFFECT_TRIPLE) ? 2 : 0;
}

/* Pyramid Park's Chain Chomp is about to take a Star from this player */
/* v17z316: MP6's Snack is a kept orb (0x1E in the bag, used up by the Chain Chomp), MP7's an effect */
BOOL OrbSnackHas(s32 player)
{
    if (Orb6On()) {
        return OrbFind(player, ORB6_SNACK) != -1;
    }
    return OrbItemsOn() && OrbEffectGet(player) == ORB_EFFECT_SNACK;
}

BOOL OrbSnackUse(s32 player)
{
    if (!OrbSnackHas(player)) {
        return FALSE;
    }
    if (Orb6On()) {
        OrbRemoveSlot(player, OrbFind(player, ORB6_SNACK));
        return TRUE;
    }
    OrbEffectSet(player, ORB_EFFECT_NONE, 0);
    return TRUE;
}

/* Magic: see-through while it lasts */

static void OrbMagicUpdate(void)
{
    /* MP7's ghost look is drawn by orbmp7.c (Orb7PlayerGhostSet, from Orb7BikkuriBegin / Main / End) */
}

/* MP7 MBCapsuleCoinGive: coins found in a used orb (Orb7BonusCoinGet, MP7 MBCapsuleBonusCoinGet), with
   MP7's line 0x1B0038 "You found N coin(s) in the Orb!" */
static void OrbBonusCoinGive(s32 player, s32 coins)
{
    s32 i;

    if (coins <= 0) {
        return;
    }
    OrbSayf("You found \x1E\x05", coins, " coin\x1E\x08 in the \x1E\x05Orb\x1E\x08!"); /* MP7 0x1B0038 as written */
    for (i = 0; i < coins; i++) {
        BoardPlayerCoinsAdd(player, 1);
        HuAudFXPlay(7);
        HuPrcSleep(3);
    }
}

static void OrbBonusCoins(s32 player, s32 orb)
{
    OrbBonusCoinGive(player, Orb7BonusCoinGet(player, orb));
}

/* MP7 MBPlayerStatusEffGet (status.c shows it in the status box, StatusEffBankTbl): 1 Mushroom, 2 Super,
   3 Slow, 4 Metal, 6 Koopa Kid's curse, 7 Snack, 8 Fireball, 9 Flower, 0xA Egg, 0xB Magic, 0xC Triple.
   The new character orbs have no MP7 icon. */
s32 OrbStatusEffGet(s32 player)
{
    s32 item;

    if (player < 0 || player > 3) {
        return 0;
    }
    switch (OrbEffectGet(player)) {
        case ORB_EFFECT_SNACK:
            return 7;
        case ORB_EFFECT_FIREBALL:
            return 8;
        case ORB_EFFECT_MAGIC:
            return 0xB;
        case ORB_EFFECT_TRIPLE:
            return 0xC;
        case ORB_EFFECT_CURSE:
            return 6;
        default:
            break;
    }
    if (orbTurnFlag[player] & ORB_TURN_FLOWER) {
        return 9;
    }
    if (orbTurnFlag[player] & ORB_TURN_EGG) {
        return 0xA;
    }
    if (orbTurnFlag[player] & ORB_TURN_METAL) {
        return 4;
    }
    if (player == GWSystem.player_curr) {
        item = BoardItemPrevGet();
        if (ORB_ITEM_IS_ORB(item)) {
            switch (ORB_OF_ITEM(item)) {
                case ORB_MUSHROOM:
                    return 1;
                case ORB_SUPER_SHROOM:
                    return 2;
                case ORB_SLOW_SHROOM:
                    return 3;
                case ORB_METAL_MUSHROOM:
                    return 4;
                default:
                    break;
            }
        }
    }
    return 0;
}
