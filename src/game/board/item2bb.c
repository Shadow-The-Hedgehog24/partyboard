/* Mario Party 2's Baby Bowser and Bowser Bomb on Mario Party 4's own boards (Items rule 2).
 *
 * Kyle 2026-12-16 (card "Add Baby Bowser (MP2 way)"): the Bowser Bomb only works the MP2 way, so under MP2 items
 * MP4's boards get MP2's Baby Bowser:
 *   - he stands at a Star spot that is not the Star's (MP2: one of Toad's spots); every time the Star moves on
 *     he goes to the spot it left (MP2: "each time a Star is bought, Baby Bowser moves to Toad's old spot")
 *   - passing him costs 5 coins (MP2 0x421 + 0x423; fewer than 5: all of them, 0x425; none: 0x422), and once in a
 *     while he hands over 5 by mistake (0x424)
 *   - a Bowser Bomb (MP2: an Item minigame prize; here MP4's item minigames, for MP4's Chomp Call / Sparky Sticker
 *     prize, item2.c) goes off at the end of the turn it was got: Baby Bowser becomes Bowser, who rolls three
 *     Dice Blocks (1-10 each), walks that many spaces taking junctions at random, takes ALL coins of everyone he
 *     meets on the way (Bowser Land's lines 0x357-0x35F) and leaves; Baby Bowser comes back.
 * Models are MP4's own: the Koopa Kid (bguest 0x21, MP4 board art) and the board's Bowser (bkoopa 7).
 * Saved with the game: unk_6A[0x67] = Baby Bowser's Star spot + 1, [0x68] = the Star spot he last saw + 1,
 * [0x69] = board + 1 (a party on another board starts him afresh). */
#include "game/board/item2.h"
#include "game/audio.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/window.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/objsub.h"
#include "game/process.h"
#include "game/bowser_mode.h"
#include "ext_math.h"

void OrbTextNumCat(char *dst, s32 size, s32 value);

#define BB_SPOT (GWSystem.unk_6A[0x67])
#define BB_STAR (GWSystem.unk_6A[0x68])
#define BB_BOARD (GWSystem.unk_6A[0x69])

#define BB_PATH_SKIP 0x06000000 /* host / decoration spaces beside the path (player.c skips them too) */

static s32 bbMot[] = { DATA_MAKE_NUM(DATADIR_BGUEST, 0x22), DATA_MAKE_NUM(DATADIR_BGUEST, 0x23), -1 };
static const s32 bowserMot[] = {
    DATA_MAKE_NUM(DATADIR_BKOOPA, 8), /* 1 idle */
    DATA_MAKE_NUM(DATADIR_BKOOPA, 10),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 11),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 12),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 13), /* 5 */
    DATA_MAKE_NUM(DATADIR_BKOOPA, 9), /* 6 walk (bowser_mode_board.c) */
    DATA_NUM_LISTEND
};
static s16 bbMdl = -1;
static char bbNumText[8];

BOOL Item2BabyBowserOn(void)
{
    return Item2On() && GWBoardCustomGet() == GW_BOARD_CUSTOM_NONE && GWBoardGet() >= BOARD_ID_MAIN1
        && GWBoardGet() <= BOARD_ID_MAIN6;
}

static BOOL Item2BbSpotOk(s32 k)
{
    return k >= 0 && k < 8 && k != GWSystem.star_pos && BoardSpaceStarGet(k) > 0
        && BoardSpaceTypeGet(0, BoardSpaceStarGet(k)) != 10;
}

/* where he stands: the host spot beside his Star space (where Toad stands at the Star), else the space */
static void Item2BbPosGet(Vec *pos, float *rotY)
{
    s32 space = BoardSpaceStarGet(BB_SPOT - 1);
    s32 host = BoardSpaceLinkFlagSearch(0, space, 0x04000000);
    Vec at;

    BoardSpacePosGet(0, space, &at);
    if (host > 0) {
        BoardSpacePosGet(0, host, pos);
    }
    else {
        *pos = at;
        pos->z -= 80.0f;
    }
    *rotY = atan2d(at.x - pos->x, at.z - pos->z);
}

static void Item2BbPlace(void)
{
    Vec pos;
    float rotY;

    if (bbMdl < 0 || BB_SPOT == 0) {
        return;
    }
    Item2BbPosGet(&pos, &rotY);
    BoardModelPosSetV(bbMdl, &pos);
    BoardModelRotYSet(bbMdl, rotY);
}

/* the Star moved on: he takes the spot it left */
static void Item2BbSync(void)
{
    if (!Item2BabyBowserOn() || BB_SPOT == 0) {
        return;
    }
    if (BB_STAR != GWSystem.star_pos + 1) {
        if (BB_STAR != 0 && Item2BbSpotOk(BB_STAR - 1)) {
            BB_SPOT = BB_STAR;
        }
        BB_STAR = GWSystem.star_pos + 1;
        Item2BbPlace();
    }
}

/* QA7, bowser_mode_board.c: Bowser's Star Shuffle may put the Star on Baby Bowser's spot. He moves over at once, not
   only when the next hero walks */
void Item2BabyBowserStarMoved(void)
{
    Item2BbSync();
}

/* orb.c OrbBoardSpacesFix: once per board start (after every minigame too) */
void Item2BabyBowserCreate(void)
{
    s32 k;
    s32 tries;

    bbMdl = -1;
    if (!Item2BabyBowserOn()) {
        return;
    }
    if (BB_BOARD != GWBoardGet() + 1 || !Item2BbSpotOk((s32)BB_SPOT - 1)) {
        BB_BOARD = GWBoardGet() + 1;
        BB_SPOT = 0;
        for (tries = 0; tries < 64; tries++) {
            k = BoardRandMod(8);
            if (Item2BbSpotOk(k)) {
                BB_SPOT = k + 1;
                break;
            }
        }
        BB_STAR = GWSystem.star_pos + 1;
        if (BB_SPOT == 0) {
            return;
        }
    }
    bbMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BGUEST, 0x21), bbMot, 0);
    if (bbMdl < 0) {
        return;
    }
    BoardModelMotionStart(bbMdl, 1, HU3D_MOTATTR_LOOP);
    Item2BbSync();
    Item2BbPlace();
}

/* item2.c Item2BoardDataOpen: the board's models are made anew */
void Item2BabyBowserReset(void)
{
    bbMdl = -1;
}

static void Item2BbSay(s32 mes, s32 portrait, u32 ins0, u32 ins1, u32 ins2)
{
    BoardWinCreate(2, Item2MesGet(mes), Item2WinPortrait(portrait));
    if (ins0 != 0) {
        BoardWinInsertMesSet(ins0, 0);
    }
    if (ins1 != 0) {
        BoardWinInsertMesSet(ins1, 1);
    }
    if (ins2 != 0) {
        BoardWinInsertMesSet(ins2, 2);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static void Item2BbHop(s16 mdl, Vec *base, s32 frames)
{
    Vec p;
    s32 i;

    for (i = 0; i <= frames; i++) {
        p = *base;
        p.y += 40.0f * sind(180.0f * i / frames);
        BoardModelPosSetV(mdl, &p);
        HuPrcVSleep();
    }
}

/* space.c BoardSpaceWalkExec, every step: passing Baby Bowser */
void Item2BabyBowserWalkExec(s32 player, s32 space)
{
    Vec pos;
    Vec me;
    float rotY;
    s32 coins;
    s32 i;

    Item2BbSync();
    if (bbMdl < 0 || BB_SPOT == 0 || space != BoardSpaceStarGet(BB_SPOT - 1)) {
        return;
    }
    BoardPlayerIdleSet(player);
    Item2BbPosGet(&pos, &rotY);
    BoardPlayerPosGet(player, &me);
    BoardModelRotYSet(bbMdl, atan2d(me.x - pos.x, me.z - pos.z));
    Item2SePlay(ITEM2_SE_BABY_BOWSER);
    Item2BbHop(bbMdl, &pos, 16);
    coins = BoardPlayerCoinsGet(player);
    if (coins <= 0) {
        Item2BbSay(0x422, ITEM2_PORTRAIT_BABY_BOWSER, 0, 0, 0);
    }
    else {
        Item2BbSay(0x421, ITEM2_PORTRAIT_BABY_BOWSER, 0, 0, 0);
        if (BoardRandMod(10) == 0) {
            Item2BbSay(0x424, ITEM2_PORTRAIT_BABY_BOWSER, 0, 0, 0); /* "here are 5 Coins!... Heyyy!" */
            for (i = 0; i < 5; i++) {
                BoardPlayerCoinsAdd(player, 1);
                HuAudFXPlay(7);
                HuPrcSleep(3);
            }
        }
        else {
            if (coins >= 5) {
                coins = 5;
                Item2BbSay(0x423, ITEM2_PORTRAIT_BABY_BOWSER, 0, 0, 0);
            }
            else {
                bbNumText[0] = 0;
                OrbTextNumCat(bbNumText, sizeof(bbNumText), coins);
                Item2BbSay(0x425, ITEM2_PORTRAIT_BABY_BOWSER, PPC_MES_PTR(bbNumText), 0, 0);
            }
            for (i = 0; i < coins; i++) {
                BoardPlayerCoinsAdd(player, -1);
                HuAudFXPlay(0xE);
                HuPrcSleep(3);
            }
        }
        HuAudFXPlay(0xF);
    }
    Item2BbHop(bbMdl, &pos, 16);
    BoardModelRotYSet(bbMdl, rotY);
}

/* ---- the Bowser Bomb -------------------------------------------------------------------------------- */

/* the next space on the path from 'space' (junctions at random, as MP2's Bowser) */
static s32 Item2BbNext(s32 space)
{
    BoardSpace *s = BoardSpaceGet(0, space);
    s32 cand[BOARD_SPACE_LINKMAX + 1];
    BoardSpace *t;
    s32 n = 0;
    s32 i;

    if (s == NULL) {
        return -1;
    }
    for (i = 0; i < s->link_cnt && i < BOARD_SPACE_LINKMAX; i++) {
        t = BoardSpaceGet(0, s->link[i]);
        if (t != NULL && !(t->flag & BB_PATH_SKIP)) {
            cand[n++] = s->link[i];
        }
    }
    return (n > 0) ? cand[BoardRandMod(n)] : -1;
}

/* Bowser's line for the players he caught on one space, and all their coins */
static void Item2BombCatch(s16 mdl, s32 *who, s32 n)
{
    s32 total = 0;
    s32 i;
    s32 k;
    u32 names[3] = { 0, 0, 0 };

    for (i = 0; i < n; i++) {
        total += BoardPlayerCoinsGet(who[i]);
        if (i < 3) {
            names[i] = BoardPlayerGetCharMess(who[i]);
        }
    }
    BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    if (total <= 0) {
        if (n == 1) {
            Item2BbSay(0x35D, ITEM2_PORTRAIT_BOWSER, names[0], 0, 0);
        }
        else {
            Item2BbSay(0x35E, ITEM2_PORTRAIT_BOWSER, 0, 0, 0);
        }
        BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        return;
    }
    Item2BbSay((n >= 4) ? 0x35C : 0x359 + n - 1, ITEM2_PORTRAIT_BOWSER, names[0], names[1], names[2]);
    for (i = 0; i < n; i++) {
        omVibrate(who[i], 12, 6, 6);
        BoardPlayerMotionShiftSet(who[i], 6, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP4: the hurt move */
    }
    for (k = 0; k < 200; k++) {
        BOOL any = FALSE;

        for (i = 0; i < n; i++) {
            if (BoardPlayerCoinsGet(who[i]) > 0) {
                BoardPlayerCoinsAdd(who[i], -1);
                any = TRUE;
            }
        }
        if (!any) {
            break;
        }
        HuAudFXPlay(0xE);
        HuPrcSleep(2);
    }
    HuAudFXPlay(0xF);
    for (i = 0; i < n; i++) {
        BoardPlayerIdleSet(who[i]);
    }
    BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
}

/* MP4's Dice Block model (board 0x18; motion time t + 0.5 shows face t + 1, as roll.c) x3 over Bowser: they spin,
   stop one after the other, stay up a moment and pop. Returns the total. */
s32 Item2BombDice(s16 bowser)
{
    s16 dice[3];
    float face[3];
    Vec base;
    Vec p;
    float sc;
    s32 total = 0;
    s32 stopped = 0;
    s32 t;
    s32 i;

    BoardModelPosGet(bowser, &base);
    for (i = 0; i < 3; i++) {
        dice[i] = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x18), NULL, 0);
        face[i] = BoardRandMod(10) + 0.5f;
        BoardModelMotionStart(dice[i], 0, 0);
        BoardModelMotionSpeedSet(dice[i], 0.0f);
        BoardModelMotionTimeSet(dice[i], face[i]);
        p.x = base.x + (i - 1) * 140.0f;
        p.y = base.y + 600.0f;
        p.z = base.z;
        BoardModelPosSetV(dice[i], &p);
        BoardModelScaleSet(dice[i], 0.001f, 0.001f, 0.001f);
    }
    HuAudFXPlay(0x302);
    for (t = 0; stopped < 3; t++) {
        sc = (t < 20) ? (t + 1) / 20.0f : 1.0f;
        for (i = 0; i < 3; i++) {
            if (i >= stopped) {
                BoardModelScaleSet(dice[i], sc, sc, sc);
                BoardModelRotYSet(dice[i], (t * 25) % 360);
                if (t % 4 == 0) {
                    face[i] = BoardRandMod(10) + 0.5f;
                    BoardModelMotionTimeSet(dice[i], face[i]);
                }
            }
        }
        if (t >= 50 && (t - 50) % 25 == 0) { /* Bowser hits them one by one */
            BoardModelRotYSet(dice[stopped], 0.0f);
            total += (s32)face[stopped] + 1;
            HuAudFXPlay(0x303);
            HuAudFXPlay(0x30C);
            omVibrate(GWSystem.player_curr, 12, 4, 2);
            stopped++;
        }
        HuPrcVSleep();
    }
    HuPrcSleep(45);
    for (t = 0; t < 8; t++) {
        for (i = 0; i < 3; i++) {
            BoardModelAlphaSet(dice[i], 0xFF - (t << 5));
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 3; i++) {
        BoardModelKill(dice[i]);
    }
    return total;
}

static void Item2BombBowser(void)
{
    s16 mdl;
    s32 status;
    s32 steps;
    s32 space;
    s32 next;
    s32 who[4];
    s32 n;
    s32 i;
    s32 t;
    Vec from;
    Vec to;
    Vec p;
    float rotY;

    BowserModePieceHide(1); /* Bowser Mode: one Bowser on the board at a time */
    Item2BbSay(0x357, -1, 0, 0, 0); /* "At the end of this turn, Bowser, King of the Koopas, shall appear." */
    status = BoardDataDirReadAsync(DATADIR_BKOOPA);
    BoardDataAsyncWait(status);
    mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BKOOPA, 7), (s32 *)bowserMot, 0);
    if (mdl < 0) {
        if (!BowserModeIsActive()) {
            HuDataDirClose(DATADIR_BKOOPA);
        }
        BowserModePieceHide(0);
        return;
    }
    BoardModelScaleSet(mdl, 1.5f, 1.5f, 1.5f);
    BoardModelLayerSet(mdl, 2);
    space = BoardSpaceStarGet(BB_SPOT - 1);
    BoardSpacePosGet(0, space, &from);
    BoardModelPosSetV(mdl, &from);
    BoardModelVisibilitySet(mdl, 0);
    BoardCameraTargetModelSet(bbMdl);
    BoardCameraMotionWait();
    /* Baby Bowser turns into Bowser */
    Item2SePlay(ITEM2_SE_SUIT);
    HuPrcSleep(20);
    BoardModelVisibilitySet(bbMdl, 0);
    BoardModelVisibilitySet(mdl, 1);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    BoardCameraTargetModelSet(mdl);
    BoardCameraMotionWait();
    Item2BbSay(0x358, ITEM2_PORTRAIT_BOWSER, 0, 0, 0);
    /* three Dice Blocks, 1-10 each (MP2), shown with MP4's own Dice Block model over his head */
    steps = Item2BombDice(mdl);
    BoardModelMotionShiftSet(mdl, 6, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    while (steps > 0) {
        next = Item2BbNext(space);
        if (next < 0) {
            break;
        }
        BoardSpacePosGet(0, space, &from);
        BoardSpacePosGet(0, next, &to);
        rotY = atan2d(to.x - from.x, to.z - from.z);
        BoardModelRotYSet(mdl, rotY);
        for (t = 1; t <= 20; t++) {
            p.x = from.x + (to.x - from.x) * t / 20.0f;
            p.y = from.y + (to.y - from.y) * t / 20.0f;
            p.z = from.z + (to.z - from.z) * t / 20.0f;
            BoardModelPosSetV(mdl, &p);
            HuPrcVSleep();
        }
        space = next;
        if (BoardSpaceTypeGet(0, space) != 0) {
            steps--;
        }
        for (n = 0, i = 0; i < 4; i++) {
            if (GWPlayer[i].space_curr == space) {
                who[n++] = i;
            }
        }
        if (n > 0) {
            Item2BombCatch(mdl, who, n);
            BoardModelMotionShiftSet(mdl, 6, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
    }
    BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Item2BbSay(0x35F, ITEM2_PORTRAIT_BOWSER, 0, 0, 0);
    Item2SePlay(ITEM2_SE_SUIT);
    HuPrcSleep(20);
    BoardModelKill(mdl);
    if (!BowserModeIsActive()) {
        HuDataDirClose(DATADIR_BKOOPA);
    }
    BoardModelVisibilitySet(bbMdl, 1);
    BoardModelMotionStart(bbMdl, 1, HU3D_MOTATTR_LOOP);
    BowserModePieceHide(0);
}

/* board main.c, after each player's turn: a Bowser Bomb someone got this turn goes off */
void Item2BombTurnEnd(s32 player)
{
    s32 i;
    BOOL bomb = FALSE;

    Item2BbSync();
    if (!Item2BabyBowserOn()) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].items[0] == ITEM2_ITEM(ITEM2_BOWSER_BOMB)) {
            BoardPlayerItemRemove(i, 0);
            bomb = TRUE;
        }
    }
    if (!bomb || bbMdl < 0) {
        return;
    }
    Item2BombBowser();
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}
