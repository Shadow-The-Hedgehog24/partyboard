/*
 * Bowser Mode: Bowser's board turn, toolkit, hooks and 4v1 minigame setup.
 *
 * This is a standalone compilation unit registered as Equivalent in
 * configure.py so the linker places its sections freely.  Being separate
 * from main.c avoids overflowing main.c's tightly-packed sections into
 * player.c's data (which corrupts boardPlayerMdl / character model tables).
 */

#include "game/board/orb.h"
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/board/mp3board.h"
#include "game/bowser_mode.h"
#ifdef TARGET_PC
#include "port/bowser_bridge.h"
#endif
#include "game/bowser_telemetry.h"
#include "mp7/mp7deluxe.h"
#include "mp5/mp5mg_list.h"
#include "mp6/mp6mg_list.h"
#include "mp10/mp10mg_list.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/start.h"
#include "game/board/mg_setup.h"
#include "game/board/window.h"
#include "game/board/ui.h"
#include "game/board/bowser.h"
#include "game/board/item.h"
#include "game/board/com.h"
#include "game/board/roll.h"
#include "game/board/pause.h"
#include "game/board/basic_space.h"
#include "game/sprite.h"
#include "game/disp.h"
#include "game/audio.h"
#include "game/board/audio.h"
#include "game/flag.h"
#include "game/hu3d.h"
#include "game/hsfex.h"
#include "game/chrman.h"
#include "game/memory.h"
#include "game/data.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/wipe.h"
#include "game/window.h"
#include "ext_math.h"
#include "string.h"
#include "stdio.h"

extern void BoardObjectSetup(void (*)(void), void (*)(void));
extern void main(void); /* src/game/main.c: the game's main loop */

/* Space flags that mean "a normal player may not walk this link" (see
 * player.c's path choice: 0x02000000 / 0x04000000 are blocked links and
 * 0x20000000 are mini-mushroom-only links). */
#define BOWSER_LINK_BLOCK_MASK 0x06000000 /* v15f: mini-mushroom links (0x20000000) are allowed: Bowser jumps through them (BowserJumpOver) */

/* Space types that do not use up a step when walked over (player.c). */
#define BOWSER_SPACE_IS_FREE(type) ((type) == 0 || (type) == 8 || (type) == 10)

/* All mutable board-side state lives in one heap-allocated struct so that
 * main.c's BSS/sdata/sbss sections do not grow. The decomp linker uses
 * fixed section addresses from the original ROM, and even a few hundred
 * extra bytes in main.c's BSS overflows into the adjacent player.c
 * sections, corrupting boardPlayerMdl (player 0 = Mario disappears). */
typedef struct {
    s16 pieceMdl;
    s16 thwompMdl;
    s32 walkMot;
    s32 jumpMot;
    s32 stompMot; /* v17z74: the Bowser Suit's flatten motion on the board Bowser */
    s32 hitMot;   /* v17z80: Panel Panic's dice-block hit (M458 42, made for this model) */
    s32 squashMask;                /* v17z75: heroes lying flat under him */
    Vec squashSc[BOWSER_HERO_MAX]; /* and the size each goes back to */
    s32 battleHero;
    s32 bossTriggered;
    s32 suitTurns[BOWSER_HERO_MAX];
    HUPROCESS *startProc;
    char msgBuf[160];
    u8 startDist[256];
    u8 startQueue[256];
    s32 battleCfgBackup[BOWSER_HERO_MAX][5];
    s32 battleState; /* BOWSER_BATTLE_*: launched, then the result */
    s32 walking;     /* walk cycle playing */
    s16 diceMdl[BOWSER_DICE_MAX];  /* dice blocks over Bowser's head while he rolls */
    s16 rollGrp;     /* "steps left" number sprite while he moves, -1 = none */
    s32 rollShown;   /* value the number sprite shows */
    s32 goalRound;   /* last round the team star goal was shown */
    s16 thwompKid;   /* v15: the toll keeper, a Koopa Kid hooked into thwompMdl (his balloon) */
    s16 _pad16;
    s32 doomForce;   /* v16: bowser.c's random picks answer with Bowser's Doom choices */
    s32 hopped;      /* v17: Goomba Hop used this turn */
    s32 winMask;     /* v17r: Doom game winners paid 10 coins back on the board (no results screen) */
    s32 lossMask;    /* v17n: heroes who lose BOWSER_MG_LOSS_COINS when back on the board (bit per hero) */
    s32 penaltyMask; /* v17j: heroes who pay Bowser's Loser's Penalty next round (bit per hero), 0 = none */
    s32 doomPenalty; /* v17e: what they pay (0 all coins, 1 half the coins, 2 all items) */
    s32 winCoins[BOWSER_HERO_MAX]; /* v17v: coins each winMask hero gets back on the board */
    s32 winKind;     /* v17v: BOWSER_WIN_DOOM or BOWSER_WIN_SURVIVE (the message) */
    s32 bpSpent;     /* v17v: BP Bowser spent since the round began (battle bounty) */
    s32 vendorSpace; /* v17v: the Toad vendor's space, 0 = none */
    s32 vendorRound; /* v17v: the round he last appeared */
    s16 vendorMdl;   /* v17v: his model, -1 = not loaded */
    s16 _pad17v;
    s32 streak[BOWSER_HERO_MAX]; /* v17x: minigames won in a row */
    s32 streakMask;  /* v17x: heroes whose winCoins include the streak bonus */
    s32 luckySpace[BOWSER_LUCKY_MAX]; /* v17x: lucky spaces, 0 = not picked yet */
    s32 endTurn;     /* v17y: max_turn before an early win cut it short */
    s32 hopTurn;     /* v17z9: turn of Bowser's last Goomba Hop, 0 = never */
    s32 battleBag;   /* v17z12: 1v1 battles already played this cycle (bit per battle) */
    s32 battleLast;  /* v17z12: last battle played, -1 = none */
} BowserBoardState;

#define BOWSER_BATTLE_NONE 0
#define BOWSER_BATTLE_LAUNCHED 1 /* 1v1 game started, players rearranged */
#define BOWSER_BATTLE_HERO_WON 2 /* back from the game, apply on the board */
#define BOWSER_BATTLE_BOWSER_WON 3

#ifdef TARGET_PC
#define bbs ((BowserBoardState *)bowserBoardStatePtr)
#else
#define bbs ((BowserBoardState *)bowserModeWork._board_state)
#endif

#define BOWSER_WIN_DOOM 0
#define BOWSER_WIN_SURVIVE 1
#define BOWSER_WIN_STREAK 2 /* v17z4: only the win streak bonus */

#define BOWSER_PIECE_SCALE 1.5f   /* Bowser on the board: about 2x a hero */
static s32 BowserHeroOnSpace(s32 space);
static void BowserDiceTick(void);
static void ThwompShow(s32 space);
static void ThwompLoad(void);
static s32 BowserRealSpace(s32 space);
static void BowserItemShow(s32 player, s32 item);
static s32 BowserLaunchMG(s32 faded);
static void BowserRoulette(s32 mg, s32 faded);
static void BowserExtraNamesSet(void);
static void BowserExtraNamesReset(void);
static s32 BowserHazardFind(s32 mgNo);
static s32 BowserBattlePick(void);
static void BowserBattleCfgRestore(void);
static s32 BowserRoundPick(s32 want);
/* v17z59: round games played this bag cycle (bit per entry). MP7 port: a byte array, so the bag holds
 * any number of games (it was a u32: 32 entries at most, 24 used before the MP7 games came in). */
#define BOWSER_BAG_BYTES 32 /* room for 256 entries */
static u8 bowserRoundBag[BOWSER_BAG_BYTES];
#define BOWSER_BAG_BOOM 0 /* the bag's entries: BowserBagNo */
#define BOWSER_BAG_BLAST (BOWSER_HAZARD_GAME_COUNT + 1)
#define BOWSER_BAG_COUNT (BOWSER_HAZARD_GAME_COUNT + 2)
#define BowserBagHas(i) (bowserRoundBag[(i) >> 3] & (1 << ((i) & 7)))
#define BowserBagSet(i) (bowserRoundBag[(i) >> 3] |= (u8)(1 << ((i) & 7)))
static void BowserBagClear(void);
static s32 BowserBagUsable(s32 i);
static s32 BowserMgIsMp7(s32 mgNo);
static s32 BowserMgAllowed(s32 mgNo);
static s32 BowserMp7Launch(s32 idx);
static s32 BowserMp7BattlePick(void);
static void BowserMp7BattleCfgSet(s32 idx, s32 hero);
static s32 BowserMp7BattleLaunch(s32 idx);
static void BowserMp7BattleReturn(void);
static s32 BowserMp7BossPick(void);
static void BowserMgPagesSync(void);
static u8 bowserMp7Beat;     /* MP7 port: bit i = hero i beat the MP7 game (BowserModeMp7Result) */
static u8 bowserMp7Reported;
static void BowserMGLastPush(s32 mgNo);
static void BattleSendHome(s32 heroIdx);
static void BowserSquashReapply(void);
static void BowserPiecePlace(s32 space);
static s32 bowserDoomHooked; /* v16: hooks 20-22 are in place */
static void BowserDoomAsk(s32 which);
static void BowserDoomPay(void);
static void BowserMGLossPay(void);
static void BowserMGWinPay(void);
static void BowserGiveCoins(s32 hero, s32 amount);
static void BowserVendorShow(void);
static void BowserVendorRound(void);
static void BowserVendorCheck(s32 player, s32 space);
static void BowserRescueCheck(s32 player, s32 space);
static void BowserStreakUpdate(s32 mask);
static void BowserLuckyPick(void);
static void BowserLuckyCheck(s32 player, s32 space);
static void BowserSuitVisualSync(void);
static s8 bowserFirstOut = -1; /* v17z10: first hero out in this minigame, -1 = none yet */
/* v17z41 (Kyle): a minigame may set how many coins each losing hero pays
 * (-1 = BOWSER_MG_LOSS_COINS) and who won (0 Bowser, 1 nobody/another player) */
static s8 bowserLossCoins = -1;
static s8 bowserLossWho;
static void BowserSuitVisualKill(s32 i);
static OMOBJ *bowserSuitVisObj;
static OMOBJ *thwompLiftObj;
static OMOBJ *bowserTauntObj; /* v17z37 */
/* where his last walk ended, and the space before it (picture boards: his way on from there) */
static s16 bowserLastSpace;
static s16 bowserLastBack;
static s32 bowserStarPaid;       /* coins of this Star paid so far */
/* v15: 1 = the round's own minigame (the round ends with it), 0 = Bowser's
 * 1v1 battle in the middle of the round. After a battle the board comes
 * back to finish the round: hero 4's slot (player_curr 3) runs first, and
 * hook 6 turns it into the round's minigame. */
static s32 bowserMGRoundEnd = 1;
static const char *BowserHeroName(s32 player);
static s32 BowserPlanAsk(s32 step, s32 count);

/* ==================================================================
 * v17: HAZARD MINIGAMES (replaces v16's "Bowser takes a seat")
 * ==================================================================
 * All 4 heroes play a normal 4-player survival game, exactly as in a
 * normal party, and Bowser steers its danger live from the app, the way he
 * picks the bomb in Bowser's Bigger Blast. The game asks
 * BowserModeLive(slot, fallback) whenever it would have picked at random,
 * and shows its status to the app with BowserModeLiveInfo. Heroes still
 * standing at the end get the game's own coins; Bowser wins the round if he
 * knocks out all 4 heroes (v17z11; BowserModeMGReturn, from resultDll).
 *   Booksquirm (403):            Bowser picks where the holes go on each page.
 *   Toad's Quick Draw (409):     Bowser picks the target; 3 lives per hero.
 *   Mr. Blizzard's Brigade (412): Bowser picks which hero the snowmen throw at.
 *   Blame it on the Crane (424): Bowser runs the crane from his controller.
 *   Money Belts (422):           Bowser drops things on the heroes' belt (v17z21). */
typedef struct {
    u16 no;     /* minigame number */
    u16 dll;    /* overlay */
    u8 style;   /* BOWSER_STYLE_HAZARD or BOWSER_STYLE_DOOM */
} BowserHazardGame;

/* v17e: the Doom minigames are round-end games too (Kyle). All 4 heroes
 * play, Bowser sets the loser's penalty and the game's twist beforehand,
 * and the loser pays at the start of the next round (BowserDoomPay). */
static const BowserHazardGame BowserHazardGames[] = {
    { 403, DLL_m403dll, BOWSER_STYLE_HAZARD }, /* Booksquirm */
    { 409, DLL_m409dll, BOWSER_STYLE_HAZARD }, /* v17z13: Toad's Quick Draw, Bowser in Toad's place */
    { 412, DLL_m412dll, BOWSER_STYLE_HAZARD }, /* Mr. Blizzard's Brigade */
    { 422, DLL_m422dll, BOWSER_STYLE_HAZARD }, /* v17z21: Money Belts, Bowser on the still upper belt */
    { 424, DLL_m424dll, BOWSER_STYLE_HAZARD }, /* v17z6: Blame it on the Crane, Bowser runs the crane */
    { 463, DLL_m463dll, BOWSER_STYLE_HAZARD }, /* v17z24/v17z41: Panel Panic (Extra Room), Bowser plays on the grid */
    { 460, DLL_m460dll, BOWSER_STYLE_HAZARD }, /* v17z25: Doors of Doom (Extra Room) as a relay, Bowser picks the trap door */
    { 461, DLL_m461dll, BOWSER_STYLE_HAZARD }, /* v17z26: Bob-omb X-ing (Extra Room), all 4 dodge, Bowser sends chasers */
    { 438, DLL_m438dll, BOWSER_STYLE_HAZARD }, /* v17z29: Chain Chomp Fever, Bowser steers the Chomp */
    { 420, DLL_m420dll, BOWSER_STYLE_HAZARD }, /* v17z29: Fish n' Drips, Bowser's 8 buttons vs the heroes' line */
    { 421, DLL_m421dll, BOWSER_STYLE_HAZARD }, /* v17z29: Hop or Pop, Bowser rides the spike ball, all 4 hop */
    { 423, DLL_m423dll, BOWSER_STYLE_HAZARD }, /* v17z29: GOOOOOOOAL!!, all 4 kick, Bowser keeps goal (v17z36: Beach Volley Folly Bowser model) */
    { 432, DLL_m432dll, BOWSER_STYLE_HAZARD }, /* v17z30: Dungeon Duos as a hero relay race against Bowser */
    { 431, DLL_m431dll, BOWSER_STYLE_HAZARD }, /* v17z31: Order Up, Bowser calls 4-item orders split over both teams */
    { 425, DLL_m425dll, BOWSER_STYLE_HAZARD }, /* v17z32: The Great Deflate, 4 heroes vs Bowser on 2 inflatables */
    { 416, DLL_m416dll, BOWSER_STYLE_HAZARD }, /* v17z33: Candlelight Flight reversed, Bowser hunts the candle holders */
    { 402, DLL_m402dll, BOWSER_STYLE_HAZARD }, /* v17z34: Slime Time, Bowser fires down the lanes from the center */
    { 407, DLL_m407dll, BOWSER_STYLE_HAZARD }, /* v17z35: Domination, Bowser ground-pounds in a middle lane */
    { 419, DLL_m419dll, BOWSER_STYLE_HAZARD }, /* v17z37: Tree Stomp, Bowser is the stump robot, all 4 heroes run */
    { 435, DLL_m435dll, BOWSER_STYLE_DOOM },   /* Darts of Doom */
    { 436, DLL_m436dll, BOWSER_STYLE_DOOM },   /* Fruits of Doom */
    { 437, DLL_m437dll, BOWSER_STYLE_DOOM },   /* Balloon of Doom */
    /* MP7 port (Kyle 2026-12-16: MP7 minigames in Bowser Mode). Each comes in once its Bowser version is
     * built (src/REL/mp7/m7NNDll/m7NN_bowser.c). They are only in the bag when the game is on the disc
     * (Mp7MgUsable) and the Minigames setting allows Mario Party 7 games (BowserBagUsable). */
    { 764, DLL_m764dll, BOWSER_STYLE_HAZARD }, /* Funderwall!: Bowser drives two Koopa Kids (twin stick), Z all three */
    { 765, DLL_m765dll, BOWSER_STYLE_HAZARD }, /* Magmagical Journey!: Bowser rides two Koopa Kids on their rails */
    { 763, DLL_m763dll, BOWSER_STYLE_HAZARD }, /* Funstacle Course!: Bowser drives the chase, cannons, fireballs, rollers */
    { 712, DLL_m712dll, BOWSER_STYLE_HAZARD }, /* Pokey Pummel: Bowser grows back the Pokey he picks */
    { 757, DLL_m757dll, BOWSER_STYLE_HAZARD }, /* The Final Countdown: Bowser on the panels, punches and belly flops */
    { 713, DLL_m713dll, BOWSER_STYLE_HAZARD }, /* Take Me Ohm: Bowser in the arena, three sparks make him Electro Bowser */
    { 714, DLL_m714dll, BOWSER_STYLE_HAZARD }, /* Kart Wheeled: Bowser drops oil slicks from his Clown Car */
    { 710, DLL_m710dll, BOWSER_STYLE_HAZARD }, /* Big Dripper: Bowser after the honey jars */
    { 703, DLL_m703dll, BOWSER_STYLE_HAZARD }, /* Track & Yield: Bowser hops lanes and shoves */
    { 778, DLL_m778dll, BOWSER_STYLE_HAZARD }, /* Grin and Bar It: Bowser turns the bar */
    { 733, DLL_m733dll, BOWSER_STYLE_HAZARD }, /* Pogo-a-Go-Go: Bowser spins the platform and breathes fire */
    { 791, DLL_m791dll, BOWSER_STYLE_HAZARD }, /* Shock Absorbers: "Bowser says" */
    { 789, DLL_m789dll, BOWSER_STYLE_HAZARD }, /* Bob-ombic Plague: a ring of heroes, Bowser and three Koopa Kids */
    { 790, DLL_m790dll, BOWSER_STYLE_HAZARD }, /* Unhappy Trails: a relay for the jewel, heroes against villains */
    { 779, DLL_m779dll, BOWSER_STYLE_HAZARD }, /* Hammer Spammer: Bowser and three Koopa Kids throw the hammers */
    { 781, DLL_m781dll, BOWSER_STYLE_HAZARD }, /* Bumper to Bumper: four heroes against Bowser and three Koopa Kids */
    { 783, DLL_m783dll, BOWSER_STYLE_HAZARD }, /* Rope a Dope: two roped pairs of heroes against Bowser and his Koopa Kid */
    { 728, DLL_m728dll, BOWSER_STYLE_HAZARD }, /* Easy Pickings: Bowser digs in one mine, four heroes in the other */
    { 721, DLL_m721dll, BOWSER_STYLE_HAZARD }, /* La Bomba: Bowser stamps on the crates, four heroes dodge the Bob-ombs */
    { 724, DLL_m724dll, BOWSER_STYLE_HAZARD }, /* Spinner Cell: Bowser steers both spinners, four heroes in the cell */
    { 723, DLL_m723dll, BOWSER_STYLE_HAZARD }, /* Balloonatic: Bowser swims before the boat, four heroes at the cannons */
    { 722, DLL_m722dll, BOWSER_STYLE_HAZARD }, /* Spray Anything: Bowser on the platform smashes the four cannons around it */
    { 725, DLL_m725dll, BOWSER_STYLE_HAZARD }, /* Think Tank: Bowser's fireballs against four small tanks */
    { 726, DLL_m726dll, BOWSER_STYLE_HAZARD }, /* Flashfright: Bowser catches, a Koopa Kid holds the flashlight */
    { 720, DLL_m720dll, BOWSER_STYLE_HAZARD }, /* Number Crunchers (MP7, 1-vs-3 mic): Bowser calls the Thwomps, fire along the middle row */
    { 730, DLL_m730dll, BOWSER_STYLE_HAZARD }, /* Boxing Day (MP7, 1-vs-3 mic): as in MP7 with a fourth hero, Bowser rides the robot */
    { 729, DLL_m729dll, BOWSER_STYLE_HAZARD }, /* Wheel of Woe (MP7, 1-vs-3 mic): Bowser jumps down on the cog and breathes fire */
    { 731, DLL_m731dll, BOWSER_STYLE_HAZARD }, /* Be My Chum! (MP7, 1-vs-3 mic): Bowser calls the sea creatures, Koopa Kids drop Bob-ombs */
    { 732, DLL_m732dll, BOWSER_STYLE_HAZARD }, /* StratosFEAR! (MP7, 1-vs-3 mic): Bowser moves the platform and spits fireballs from the sky */
    { 735, DLL_m735dll, BOWSER_STYLE_HAZARD }, /* Tile and Error (MP7, 2-vs-2): four heroes against Bowser on 5 by 5 tiles */
    { 742, DLL_m742dll, BOWSER_STYLE_HAZARD }, /* Sphere Factor (MP7, 2-vs-2): four heroes with one ball against Bowser with his */
    { 744, DLL_m744dll, BOWSER_STYLE_HAZARD }, /* Pyramid Scheme (MP7, 2-vs-2): two hero pairs with baskets against Bowser */
    { 749, DLL_m749dll, BOWSER_STYLE_HAZARD }, /* Monty's Revenge (MP7, battle): the hammer moles are Bowser and two Koopa Kids */
    { 750, DLL_m750dll, BOWSER_STYLE_HAZARD }, /* Deck Hands: he deals, and hides Bowser cards */
    { 748, DLL_m748dll, BOWSER_STYLE_HAZARD }, /* Helipopper: his balloons take points away */
    { 701, DLL_m701dll, BOWSER_STYLE_HAZARD }, /* Catchy Tunes: he drops onto the stage on a symbol */
    { 702, DLL_m702dll, BOWSER_STYLE_HAZARD }, /* Bubble Brawl: he stands behind the bubble */
    /* MP5 / MP6 port (Kyle 2026-12-21, batch 1). Their Bowser code: src/REL/mp5/m5NNDll/m5NN_bowser.c and
     * src/REL/mp6/m6NNDll/m6NN_bowser.c. Only in the bag when the game is on the disc and the Minigames
     * setting allows it (BowserMgAllowed). */
    { 671, DLL_m671dll, BOWSER_STYLE_HAZARD }, /* Pit Boss: Bowser flies round the ring and throws three spike balls */
    { 673, DLL_m673dll, BOWSER_STYLE_HAZARD }, /* Dark 'n' Crispy: Bowser hunts in the dark, the app has the map */
    { 559, DLL_m559dll, BOWSER_STYLE_HAZARD }, /* Rain of Fire: Bowser aims the debris and two big fireballs */
    { 565, DLL_m565dll, BOWSER_STYLE_HAZARD }, /* Fish Upon a Star: Bowser sends the Cheep Cheeps */
    { 561, DLL_m561dll, BOWSER_STYLE_HAZARD }, /* Scaldin' Cauldron: like Hide and Go BOOM!, two of three burn */
    { 628, DLL_m628dll, BOWSER_STYLE_HAZARD }, /* Surge and Destroy: Bowser rolls the electric ball */
    { 632, DLL_m632dll, BOWSER_STYLE_HAZARD }, /* Crate and Peril: Bowser tips the box with all four in it */
    { 633, DLL_m633dll, BOWSER_STYLE_HAZARD }, /* Ray of Fright: Bowser in the laser cannon */
    /* batch 2 (Kyle 2026-12-22) */
    { 612, DLL_m612dll, BOWSER_STYLE_HAZARD }, /* Memory Lane: Bowser walks the secret path himself */
    { 665, DLL_m665dll, BOWSER_STYLE_HAZARD }, /* Verbal Assault: Bowser in the craft's cockpit */
    { 672, DLL_m672dll, BOWSER_STYLE_HAZARD }, /* Dizzy Rotisserie: Bowser lights the statues, all four must get out */
    { 619, DLL_m619dll, BOWSER_STYLE_HAZARD }, /* Blooper Scooper: Bowser on the Giant Blooper */
    { 625, DLL_m625dll, BOWSER_STYLE_HAZARD }, /* Sink or Swim: mines, and fire on the water */
    { 568, DLL_m568dll, BOWSER_STYLE_HAZARD }, /* Tube It or Lose It: Bowser drives the spiked machine */
    { 520, DLL_m520dll, BOWSER_STYLE_HAZARD }, /* Revolving Fire: Bowser on the flame machine */
    { 560, DLL_m560dll, BOWSER_STYLE_HAZARD }, /* Cage-in Cookin': a race of buttons, all four must get out */
    { 505, DLL_m505dll, BOWSER_STYLE_HAZARD }, /* Pushy Penguins: Bowser roars at the penguins */
    { 570, DLL_m570dll, BOWSER_STYLE_HAZARD }, /* Fight Cards: Bowser is the lone fighter */
    /* batch 3 (Kyle 2026-12-22) */
    { 626, DLL_m626dll, BOWSER_STYLE_HAZARD }, /* Snow Brawl: Bowser and three Koopa Kids against the four */
    { 631, DLL_m631dll, BOWSER_STYLE_HAZARD }, /* Conveyor Bolt: Bowser's cloud, at night with three Koopa Kids */
    { 666, DLL_m666dll, BOWSER_STYLE_HAZARD }, /* Shoot Yer Mouth Off: Bowser gives the Shy Guys orders */
    { 670, DLL_m670dll, BOWSER_STYLE_HAZARD }, /* Fruit Talktail: Bowser calls the fruit */
    { 669, DLL_m669dll, BOWSER_STYLE_HAZARD }, /* Word Herd: Bowser leads the Goombas */
    { 510, DLL_m510dll, BOWSER_STYLE_HAZARD }, /* Dinger Derby: Bowser is the pitcher */
    { 564, DLL_m564dll, BOWSER_STYLE_HAZARD }, /* Dodge Bomb: Bowser throws the Bob-ombs */
    { 517, DLL_m517dll, BOWSER_STYLE_HAZARD }, /* Flatiator: Bowser himself instead of the ball */
    { 522, DLL_m522dll, BOWSER_STYLE_HAZARD }, /* Heat Stroke: Bowser punches the discs away */
    { 525, DLL_m525dll, BOWSER_STYLE_HAZARD }, /* Big Top Drop: Bowser on the circus swing */
    /* batch 4A (Kyle 2026-12-22) */
    { 664, DLL_m664dll, BOWSER_STYLE_HAZARD }, /* Wrasslin' Rapids: Bowser throws the four off the raft */
    { 609, DLL_m609dll, BOWSER_STYLE_HAZARD }, /* Daft Rafts: Bowser over the waterfall, Spinies and fireballs */
    { 605, DLL_m605dll, BOWSER_STYLE_HAZARD }, /* Granite Getaway: Bowser's shell is the boulder */
    { 630, DLL_m630dll, BOWSER_STYLE_HAZARD }, /* Stage Fright, flipped: three Koopa Kids at the cannons */
    { 627, DLL_m627dll, BOWSER_STYLE_HAZARD }, /* Ball Dozers: Bowser alone with the small ball */
    { 526, DLL_m526dll, BOWSER_STYLE_HAZARD }, /* Defuse or Lose: Bowser speeds up the sparks */
    { 518, DLL_m518dll, BOWSER_STYLE_HAZARD }, /* Squared Away, flipped: three big cubes hunt four small ones */
    /* batch 4B (Kyle 2026-12-22) */
    { 523, DLL_m523dll, BOWSER_STYLE_HAZARD }, /* Beam Team, flipped: Bowser's big UFO hunts all four */
    { 509, DLL_m509dll, BOWSER_STYLE_HAZARD }, /* Mazed & Confused: Bowser hunts them through the electric walls */
    { 576, DLL_m576dll, BOWSER_STYLE_HAZARD }, /* Frozen Frenzy: Bowser fights for five crystals */
    { 536, DLL_m536dll, BOWSER_STYLE_HAZARD }, /* Bill Blasters: Bowser in the middle of the cannons */
    { 580, DLL_m580dll, BOWSER_STYLE_HAZARD }, /* Ice Hockey: Bowser and three Koopa Kids */
    { 519, DLL_m519dll, BOWSER_STYLE_HAZARD }, /* Mario Mechs: giant Bowser is the mech, five views */
    /* MP10 port: the Bowser minigames of Mario Party 10 (src/REL/mp10/m10NNDll) */
#define MP10MG(no, pic, name) { no, DLL_m##no##dll, BOWSER_STYLE_HAZARD },
    MP10MG_LIST
#undef MP10MG
};
#define BOWSER_HAZARD_GAME_COUNT ((s32)(sizeof(BowserHazardGames) / sizeof(BowserHazardGames[0])))

static s16 bowserTypeFixMg = -1; /* minigame whose type BowserHook_CreateBoard puts back */
static u8 bowserTypeFixOld;

/* MP7's 8-player games (Kyle 2026-12-21). They have no row in mgInfoTbl, so the board borrows the row of
 * another MP7 game while one is on (BowserMp7RowTake) and BowserHook_CreateBoard puts it back. The four
 * heroes sit in the places of Mp7PlayerConf8 named here; the game's Bowser code hides the other four. */
typedef struct {
    u16 no;
    u16 dll;
    u32 dataDir;
    u8 pic;       /* its picture in data/mp7instpic.bin */
    u8 villains;  /* 1 = the other four places are Bowser (the first of them) and three Koopa Kids */
    u8 seats[4];  /* hero 0-3 -> place 0-7. Places 2n and 2n+1 share a controller, the game may know them as a pair */
    const char *name; /* in the game's own character codes: 0x10 = space, 0x3D = hyphen */
} Bowser8pGame;

static const Bowser8pGame bowser8pGames[] = {
    { 778, DLL_m778dll, DATADIR_M778, 76, 0, { 0, 2, 5, 7 }, "Grin\x10""and\x10""Bar\x10""It" },
    { 791, DLL_m791dll, DATADIR_M791, 87, 0, { 0, 3, 4, 7 }, "Shock\x10""Absorbers" },
    { 789, DLL_m789dll, DATADIR_M789, 85, 1, { 0, 2, 4, 6 }, "Bob\x3D""ombic\x10""Plague" },
    { 790, DLL_m790dll, DATADIR_M790, 86, 1, { 0, 1, 4, 5 }, "Unhappy\x10""Trails" },
    { 779, DLL_m779dll, DATADIR_M779, 77, 1, { 0, 2, 4, 6 }, "Hammer\x10""Spammer" },
    { 781, DLL_m781dll, DATADIR_M781, 79, 1, { 0, 2, 4, 6 }, "Bumper\x10""to\x10""Bumper" },
    { 783, DLL_m783dll, DATADIR_M783, 81, 1, { 0, 1, 2, 3 }, "Rope\x10""a\x10""Dope" },
};
#define BOWSER_8P_COUNT ((s32)(sizeof(bowser8pGames) / sizeof(bowser8pGames[0])))
#define BOWSER_8P_HOST 713 /* the row they borrow */

static s16 bowserRowMg = -1; /* the borrowed row, -1 = none */
static MgInfo bowserRowOld;

static s32 Bowser8pFind(s32 mgNo)
{
    s32 i;

    for (i = 0; i < BOWSER_8P_COUNT; i++) {
        if (bowser8pGames[i].no == mgNo) {
            return i;
        }
    }
    return -1;
}

/* MP5 / MP6 port: what the board needs to know of those games. It does not use their rows of mgInfoTbl (if there are
 * any): one that is on borrows the same row as MP7's 8-player games, so nothing else has to know about them. */
typedef struct {
    u16 no;
    u16 dll;
    u32 dataDir;
    s8 pic; /* its picture in data/mp5instpic.bin, data/mp6instpic.bin or data/mp10instpic.bin */
    const char *name; /* in the game's own character codes */
} BowserPortGame;

#define MP5MG(no, type, pic, mp5Type, name) { no, DLL_m##no##dll, DATADIR_M##no, pic, name },
#define MP6MG(no, type, dayPic, nightPic, ovl, flags, name) \
    { no, DLL_m##no##dll, DATADIR_M##no, ((flags) & MP6MG_DISABLE_DAY) ? nightPic : dayPic, name },
#define MP10MG(no, pic, name) { no, DLL_m##no##dll, DATADIR_M##no, pic, name },
static const BowserPortGame bowserPortGames[] = {
    MP5MG_LIST
    MP6MG_LIST
    MP10MG_LIST
};
#undef MP5MG
#undef MP6MG
#undef MP10MG
#define BOWSER_PORT_COUNT ((s32)(sizeof(bowserPortGames) / sizeof(bowserPortGames[0])))

/* 5, 6 or 10: a game of Mario Party 5 (5NN), 6 (6NN) or 10 (10NN), else 0 */
static s32 BowserMgPort(s32 mgNo)
{
    return ((mgNo >= 500 && mgNo < 700) || (mgNo > 1000 && mgNo <= 1010)) ? mgNo / 100 : 0;
}

static s32 BowserPortFind(s32 mgNo)
{
    s32 i;

    for (i = 0; i < BOWSER_PORT_COUNT; i++) {
        if (bowserPortGames[i].no == mgNo) {
            return i;
        }
    }
    return -1;
}

/* mgInfoTbl row of MP5, MP6 or MP7 game mgNo as the board plays it, or -1 */
static s32 BowserMp7Row(s32 mgNo)
{
    return Mp7MgIndex(Bowser8pFind(mgNo) >= 0 || BowserMgPort(mgNo) ? BOWSER_8P_HOST : mgNo);
}

/* MP7 port, batch 2 (Kyle 2026-12-21): Mario Party 7 games as Bowser Battles (the caught hero against
 * Bowser). MP7's own solo Bowser games: the hero is player 0 and Bowser runs the game live
 * (src/REL/mp7/m7NNDll/m7NN_bowser.c). MP7's duels: played as they are, the hero against Bowser at a
 * hero's size, on his own controller. A game is only picked when it is on the disc and the Minigames
 * setting allows Mario Party 7 games (BowserMgAllowed).
 * MP5 / MP6 port (Kyle 2026-12-21): all duels of Mario Party 5 and 6 too, just as MP7's. */
typedef struct {
    u16 no;
    u8 duel; /* 1 = a duel, 0 = an MP7 solo Bowser game */
} BowserMp7Battle;

static const BowserMp7Battle bowserMp7Battles[] = {
    { 766, 0 }, /* Tunnel of Lava!: Bowser hides the key, turns the Mechakoopa ring, fires */
    { 767, 0 }, /* Treasure Dome!: Bowser hides the key each turn and shakes chests to trick the hero */
    { 768, 0 }, /* Slot-O-Whirl!: Bowser speeds, slows and jolts the reels */
    { 746, 1 }, /* Warp Pipe Dreams */
    { 747, 1 }, /* Weight for It */
    { 751, 1 }, /* Mad Props */
    { 752, 1 }, /* Gimme a Sign */
    { 753, 1 }, /* Bridge Work */
    { 754, 1 }, /* Spin Doctor */
    { 755, 1 }, /* Hip Hop Drop */
    { 758, 1 }, /* Royal Rumpus */
    { 759, 1 }, /* Light Speed */
    { 760, 1 }, /* Apes of Wrath */
    { 761, 1 }, /* Fish & Cheeps */
    { 776, 1 }, /* Stick and Spin */
    /* Mario Party 5 */
    { 541, 1 }, /* Shock Absorbers */
    { 542, 1 }, /* Countdown Pound */
    { 543, 1 }, /* Whomp Maze */
    { 544, 1 }, /* Shy Guy Showdown */
    { 545, 1 }, /* Button Mashers */
    { 547, 1 }, /* Pump 'n' Jump */
    { 548, 1 }, /* Head Waiter */
    { 549, 1 }, /* Blown Away */
    { 550, 1 }, /* Merry Poppings */
    { 551, 1 }, /* Pound Peril */
    { 553, 1 }, /* Bound of Music */
    { 554, 1 }, /* Wind Wavers */
    { 555, 1 }, /* Sky Survivor */
    /* Mario Party 6 */
    { 617, 1 }, /* Light Up My Night */
    { 624, 1 }, /* Cog Jog */
    { 651, 1 }, /* Black Hole Boogie */
    { 652, 1 }, /* Full Tilt */
    { 653, 1 }, /* Sumo of Doom-o */
    { 654, 1 }, /* O-Zone */
    { 655, 1 }, /* Pitifall */
    { 656, 1 }, /* Mass Meteor */
    { 657, 1 }, /* Lunar-tics */
    { 658, 1 }, /* T Minus Five */
    { 659, 1 }, /* Asteroad Rage */
    { 660, 1 }, /* Boo'd Off the Stage */
    { 661, 1 }, /* Boonanza! */
    { 662, 1 }, /* Trick or Tree */
    { 663, 1 }, /* Something's Amist */
};
#define BOWSER_MP7_BATTLE_COUNT ((s32)(sizeof(bowserMp7Battles) / sizeof(bowserMp7Battles[0])))
#define BOWSER_MP7_BOSS 786 /* Bowser's Lovely Lift!, the other final battle */
#define BOWSER_MP5_BOSS 562 /* Frightmare, MP5's final battle (Kyle 2026-12-22) */
static u8 bowserMp7BattleBag[BOWSER_MP7_BATTLE_COUNT]; /* per row: 1 = played this cycle */
#define BOWSER_BATTLE_BAG_BYTES 16 /* the same in a save, a bit each: room for 128 battles */
static s16 bowserMp7GuestChar[4] = { -1, -1, -1, -1 }; /* character numbers Bowser and his Koopa Kids borrowed, -1 = none */
static u8 bowserMp7GuestOld[4];
#define BOWSER_GUEST_SAVE(charNo) GWSystem.unk_6A[sizeof(GWSystem.unk_6A) - 8 + (charNo)] /* chrman.c CHAR_GUEST_SAVE */

static const s32 bowserBattleDlls[] = {
    DLL_m445dll, DLL_m446dll, DLL_m447dll, DLL_m448dll, DLL_m449dll,
    DLL_m459dll, /* v17z22: Mushroom Medic, Bowser picks the sick patient (Kyle) */
    DLL_m445dll  /* Camp Ukiki from Mario Party 7 (Kyle), played inside Bowser Bop's slot: see BowserBattlePick */
};
#define BOWSER_BATTLE_COUNT 7
#define BOWSER_BATTLE_MEDIC 5 /* index of m459 above */
#define BOWSER_BATTLE_UKIKI 6 /* Camp Ukiki: m445's module with its data served from data/m762.bin */
#define BOWSER_UKIKI_FILE "data/m762.bin"
/* The Koopa Kid opponent each story duel expects in player slot 1 (story
 * mode, mstoryDll/board_clear.c: dlls 53-57 = m445,m448,m447,m446,m449 with
 * characters 9,14,10,11,12). Each game checks for ITS own number (m446 looks
 * for 11, m448 for 14, m449 for 12). Any other number makes the game treat
 * the opponent as a normal hero and index its 8-entry character tables with
 * it, so it never finishes loading: the white-screen freeze. */
static const s32 bowserBattleRival[] = { 9, 11, 10, 14, 12, 9, 9 }; /* m459 has no rival: only cfg[0] plays; Camp Ukiki shows Bowser himself */

#define BOWSER_WALK_FRAMES 50     /* v17z75 (Kyle): the Bowser Suit's pace. The game gives a hero in
                                   * the Suit twice a hero's 25 frames a space (BoardPlayerPosLerpStart) */
#define BOWSER_HOP_FRAMES 25      /* the old hop over a gap (only if the Suit's jump didn't load) */
#define BOWSER_JUMP_HEIGHT 120.0f /* arc height for mini-mushroom leap */
#define BOWSER_WALK_HEIGHT 15.0f  /* subtle bob during normal walk */
#define THWOMP_FLOAT_Y 250.0f    /* toll keeper hovers this high over his space */
#define THWOMP_SKY_Y 900.0f      /* where he floats in from and away to */

/* v15: the toll keeper. The game has no Thwomp that can be loaded on a
 * board (only inside its own minigame's archive, which must never be loaded
 * here), so the toll is kept by a Koopa Kid in his balloon: the same two
 * models from Bowser's own archive that the board's Koopa Kid event uses
 * (bowser.c CreateMiniBowserBalloon). Motions: 1 idle, 2 grab, 3 gloat. */
static const s32 bowserKidMotTbl[] = {
    DATA_MAKE_NUM(DATADIR_BKOOPA, 15),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 16),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 17),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 18),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 19),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 20),
    DATA_NUM_LISTEND
};
#define KID_MOT_IDLE 1
#define KID_MOT_GRAB 2
#define KID_MOT_GLOAT 3

static const s32 bowserPieceMotTbl[] = {
    DATA_MAKE_NUM(DATADIR_BKOOPA, 8),  /* 1: idle (same table as bowser.c) */
    DATA_MAKE_NUM(DATADIR_BKOOPA, 10),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 11),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 12),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 13),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 9),  /* 6: walk cycle (w06Dll/bowser.c uses
                                        * the same file as its motion 6) */
    DATA_NUM_LISTEND
};
#define BOWSER_MOT_IDLE 1
#define BOWSER_MOT_WALK 6
/* v17z75 (Kyle: 3.0 on his own walk at a hero's pace was too fast, try the
 * Bowser Suit's speed): he walks exactly as the Suit does. Its pace (50
 * frames a space), its walk motion (BKOOPASUIT 0x1A) and the speed the game
 * plays that at (player.c: BoardBowserSuitMotionSetWalk, then 1.5). Measured:
 * a step every 16 frames with the feet all but planted. If the Suit's walk
 * doesn't load, his own walk at 3.0 has the same rhythm. */
#define BOWSER_WALK_SPEED 1.5f
#define BOWSER_WALK_SPEED_OWN 3.0f

static s32 BowserModeBoardSupported(s32 board)
{
#if BOWSER_MODE_ENABLE
    return board >= BOARD_ID_MAIN1 && board <= BOARD_ID_MAIN6 && GWPartyGet() && !GWTeamGet()
        && !_CheckFlag(FLAG_ID_MAKE(1, 11)) && bowserModeWork.wanted;
#else
    return 0;
#endif
}

/* v17g: for a board's own setup code. The board REL builds its models
 * (createFunc) BEFORE BowserHook_CreateBoard turns Bowser Mode on for a new
 * game, so BowserModeIsActive() is still 0 there on the first load (the v17d
 * Koopa Kid only appeared after a minigame). For a new game this answers
 * whether Bowser Mode is about to start; afterwards, whether it is on. */
s32 BowserModeBoardWanted(void)
{
    if (_CheckFlag(FLAG_ID_MAKE(1, 1))) {
        return bowserModeWork.active != 0;
    }
    return BowserModeBoardSupported(GWBoardGet());
}

/* v17h: for the app's debug box. pause.c keeps its process private, but the
 * pause screen always fades the board through the board filter. */
s32 BowserModePauseOpen(void)
{
    return BoardPauseActiveCheck() ? 1 : 0;
}

/* QA8: write TV text in plain ASCII. BowserTextFix turns the signs the font has (. , ! ? ' - : ( ) / & +) into its
 * own codes; as ASCII they vanished or showed a wrong sign. Any other sign (= ; % ") has none: don't use it.
 * The box is 504 wide and holds three lines of about 45 letters; tv_text_test.py (QA8 tests) measures them all. */
/* Open the TV window on bbs->msgBuf and keep it open until BoardWinKill.
 * v14: BoardWinCreate alone closes the window the moment the text has
 * finished typing (window.c ExecBoardWindow only waits when winPause or a
 * key wait is set), so v13's messages flashed for a split second.
 * BoardWinPause holds it open. */
/* v15b: close our window and let it really go away.
 * BoardWinKill only marks the window process as killed and clears winProc.
 * The process ends on the next scheduler pass, and its destructor
 * (window.c BoardWinDestroy) then clears windowID, winMess AND winProc.
 * If a new BoardWinCreate comes before that pass (two messages in a row),
 * the old destructor wipes the new window's winProc and winMess: the new
 * process opens message 0 (player 1's character name, the stray "Mario"
 * box), sleeps forever with winPause, and nothing can close it again.
 * Its window then gets shared and freed under other windows, which
 * corrupted memory (the v15 crash). One frame lets the destructor run
 * first, since every other process gets a turn before we wake up. */
static void BowserWinClose(void)
{
    BoardWinKill();
    HuPrcVSleep();
}

static s32 BowserInstChar(s32 c);

/* Turns ASCII into the game's own codes, one for one. Once per text: '+' becomes the byte of an ASCII '?'.
 * v15: the font's ASCII space (32) is 20 pixels wide, so words looked far apart. The game's own messages use
 * byte 16, which is 8 wide. */
static void BowserTextFix(char *text)
{
    s32 c;

    for (; *text; text++) {
        c = (u8)*text;
        if (c == ' ') {
            *text = 0x10;
        }
        else if ((c > ' ' && c < '0') || c == ':' || c == '?') {
            c = BowserInstChar(c);
            *text = c ? c : 0x10;
        }
    }
}

/* The same for the text of a minigame (m459, m460, m461) or a board REL: src to dst, which must stay there as
 * long as its window (the window reads it while it draws). */
void BowserModeText(char *dst, const char *src, s32 size)
{
    strncpy(dst, src, size - 1);
    dst[size - 1] = 0;
    BowserTextFix(dst);
}

static void BowserWinOpen(void)
{
    BowserWinClose();
    BowserTextFix(bbs->msgBuf);
    BoardWinCreate(2, (uintptr_t)bbs->msgBuf, -1);
    BoardWinPause();
}

#define BOWSER_MSG_MIN 150  /* 2.5 s: shortest time a message stays up */
#define BOWSER_MSG_SKIP 45  /* after this, A on any controller moves on */

static void BowserMsg(const char *text, s32 frames)
{
    s32 i, pad, read;

    strncpy(bbs->msgBuf, text, sizeof(bbs->msgBuf) - 1);
    bbs->msgBuf[sizeof(bbs->msgBuf) - 1] = 0;
    BowserWinOpen();
    frames = frames * 2;
    if (frames < BOWSER_MSG_MIN) {
        frames = BOWSER_MSG_MIN;
    }
    /* QA8: long enough to read it all: the letters type in first (4 frames for 3 of them at the slow message
     * speed), then about 25 letters a second */
    read = strlen(bbs->msgBuf);
    read = (GWMessSpeedGet() == 2 ? read * 4 / 3 : read / 3) + 45 + read * 12 / 5;
    if (frames < read) {
        frames = read;
    }
    for (i = 0; i < frames; i++) {
        if (i >= BOWSER_MSG_SKIP) {
            for (pad = 0; pad < 4; pad++) {
                if (HuPadBtnDown[pad] & PAD_BUTTON_A) {
                    i = frames;
                }
            }
        }
        HuPrcVSleep();
    }
    BowserWinClose();
}

/* ---- v15: Bowser's camera and short animations ------------------------
 * The heroes' camera (view 1: zoom 3200, target 100 over the feet) is too
 * close for Bowser, who is 1.5x a hero with dice blocks 520 over his feet.
 * Pull back and aim higher, the way the game does for a Mega hero. */
#define BOWSER_CAM_ZOOM 3600.0f /* v15e: was 4100, Kyle wanted it a bit closer */
#define BOWSER_CAM_LIFT 300.0f

static void BowserCamera(s32 time)
{
    Vec rot;
    Vec ofs;

    if (bbs->pieceMdl == -1) {
        return;
    }
    rot.x = -33.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    ofs.x = 0.0f;
    ofs.y = BOWSER_CAM_LIFT;
    ofs.z = 0.0f;
    BoardCameraMotionStartEx(bbs->pieceMdl, &rot, &ofs, BOWSER_CAM_ZOOM, -1.0f, time);
    BoardCameraMotionWait();
}

/* Play one of Bowser's board motions once (sfx -1 = none), then idle.
 *   3 laugh, 4 evil scheme (with sound 857), 5 fire breath. */
#define BOWSER_MOT_LAUGH 3
#define BOWSER_MOT_SCHEME 4
#define BOWSER_MOT_FIRE 5

static void BowserAct(s32 mot, s32 sfx, s32 maxFrames)
{
    s32 i;

    if (bbs->pieceMdl == -1) {
        return;
    }
    BoardModelMotionShiftSet(bbs->pieceMdl, mot, 0.0f, 6.0f, HU3D_MOTATTR_NONE);
    BoardModelMotionSpeedSet(bbs->pieceMdl, 1.0f);
    if (sfx >= 0) {
        HuAudFXPlay(sfx);
    }
    HuPrcSleep(8);
    for (i = 0; i < maxFrames && !BoardModelMotionEndCheck(bbs->pieceMdl); i++) {
        HuPrcVSleep();
    }
    BoardModelMotionShiftSet(bbs->pieceMdl, BOWSER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
}

/* v17z37: Bowser's taunt. Z / the right bumper in the app sets taunt_req;
 * this board object makes his piece laugh (motion 3, sound 58) without
 * waiting on anything, so it works on the heroes' turns too. He only
 * laughs while he is standing in his idle loop (never over a walk, a jump
 * or one of his scripted scenes), and he goes back to idle afterwards only
 * if nothing else took over his motion in the meantime. Minigames never
 * see it: the board (and this object) isn't there. */
#define BOWSER_TAUNT_COOLDOWN 45 /* frames after a laugh before the next */
static s32 bowserTauntTime;     /* frames into the laugh, 0 = not laughing */
static s32 bowserTauntWait;     /* cooldown frames left */

/* v17z90 (Kyle: he stood inside the heroes on a shared space): during the
 * heroes' turns Bowser steps back off the middle of his space while a hero
 * is on it, and back to the middle when he has it to himself. The heroes
 * keep the middle and the four corners (80 from the middle), he stands
 * BOWSER_ASIDE_DIST behind them. Only while he stands idle on his space:
 * his own turn, the battles, the jumps and the gift swap move him
 * themselves (bowserAsideOn is only set around a hero's turn). */
#define BOWSER_ASIDE_DIST 150.0f
#define BOWSER_ASIDE_STEP 6.0f
static s32 bowserAsideOn;
static s32 bowserAsideHold;

static Vec bowserAsideMid;    /* where his space was in the last frame */
static s32 bowserAsideSpace; /* 0 = not known */

static void BowserAsideUpdate(void)
{
    BowserModeWork *work = &bowserModeWork;
    Vec mid, pos, want;
    float dx, dz, d;
    s32 i, shared, mot;

    if (work->space > 0 && work->phase == BOWSER_PHASE_IDLE && !bbs->walking) {
        /* QA5: a turning or moving piece of the board (E. Gadd's Garage, Future Dream) takes him along */
        BoardSpacePosGet(0, work->space, &mid);
        if (bowserAsideOn && bowserAsideSpace == work->space
            && (mid.x != bowserAsideMid.x || mid.y != bowserAsideMid.y || mid.z != bowserAsideMid.z)) {
            BoardModelPosGet(bbs->pieceMdl, &pos);
            pos.x += mid.x - bowserAsideMid.x;
            pos.y += mid.y - bowserAsideMid.y;
            pos.z += mid.z - bowserAsideMid.z;
            BoardModelPosSetV(bbs->pieceMdl, &pos);
        }
        bowserAsideMid = mid;
        bowserAsideSpace = work->space;
    } else {
        bowserAsideSpace = 0;
    }
    if (bowserAsideHold > 0) {
        bowserAsideHold--;
        return;
    }
    if (!bowserAsideOn || work->space <= 0 || work->phase != BOWSER_PHASE_IDLE || bbs->walking
        || !BoardModelVisibilityGet(bbs->pieceMdl)) {
        return;
    }
    mot = BoardModelMotionCurrGet(bbs->pieceMdl);
    if (mot != BOWSER_MOT_IDLE && mot != BOWSER_MOT_LAUGH) {
        return;
    }
    BoardSpacePosGet(0, work->space, &mid);
    BoardModelPosGet(bbs->pieceMdl, &pos);
    dx = pos.x - mid.x;
    dz = pos.z - mid.z;
    if (pos.y - mid.y > 5.0f || pos.y - mid.y < -5.0f || dx * dx + dz * dz > 220.0f * 220.0f) {
        return; /* he is somewhere else: something is moving him */
    }
    for (i = shared = 0; i < BOWSER_HERO_MAX; i++) {
        if (GWPlayer[i].space_curr == work->space) {
            shared = 1;
        }
    }
    want = mid;
    if (shared) {
        want.z -= BOWSER_ASIDE_DIST;
    }
    dx = want.x - pos.x;
    dz = want.z - pos.z;
    d = sqrtf(dx * dx + dz * dz);
    if (d < 0.5f) {
        return;
    }
    if (d > BOWSER_ASIDE_STEP) {
        dx *= BOWSER_ASIDE_STEP / d;
        dz *= BOWSER_ASIDE_STEP / d;
    }
    pos.x += dx;
    pos.z += dz;
    pos.y = mid.y;
    BoardModelPosSetV(bbs->pieceMdl, &pos);
}

static void BowserTauntUpdate(OMOBJ *obj)
{
    BowserModeWork *work = &bowserModeWork;
    s32 req;

    if (BoardIsKill() || !work->active || bbs == NULL || bbs->pieceMdl == -1) {
        bowserTauntTime = 0;
        bowserTauntObj = NULL;
        bowserAsideOn = 0;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    BowserAsideUpdate();
    req = work->taunt_req;
    work->taunt_req = 0;
    if (bowserTauntTime > 0) {
        bowserTauntTime++;
        if (BoardModelMotionCurrGet(bbs->pieceMdl) != BOWSER_MOT_LAUGH) {
            bowserTauntTime = 0; /* the game moved him on: leave it */
            bowserTauntWait = BOWSER_TAUNT_COOLDOWN;
        }
        else if (bowserTauntTime > 120 || (bowserTauntTime > 8 && BoardModelMotionEndCheck(bbs->pieceMdl))) {
            BoardModelMotionShiftSet(bbs->pieceMdl, BOWSER_MOT_IDLE, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            bowserTauntTime = 0;
            bowserTauntWait = BOWSER_TAUNT_COOLDOWN;
        }
        return;
    }
    if (bowserTauntWait > 0) {
        bowserTauntWait--;
        return;
    }
    if (!req || BoardPauseActiveCheck() || bbs->walking || work->phase == BOWSER_PHASE_MOVING
        || work->phase == BOWSER_PHASE_GAME_OVER || work->phase == BOWSER_PHASE_MG_WAIT
        || work->phase == BOWSER_PHASE_MG_LIVE || work->phase == BOWSER_PHASE_MG_CANNON
        || work->phase == BOWSER_PHASE_MG_BOMB || work->phase == BOWSER_PHASE_MG_PLAN
        || !BoardModelVisibilityGet(bbs->pieceMdl)
        || BoardModelMotionCurrGet(bbs->pieceMdl) != BOWSER_MOT_IDLE) {
        return;
    }
    BoardModelMotionShiftSet(bbs->pieceMdl, BOWSER_MOT_LAUGH, 0.0f, 6.0f, HU3D_MOTATTR_NONE);
    BoardModelMotionSpeedSet(bbs->pieceMdl, 1.0f);
    /* v17z57 (Kyle): more Bowser voice, mostly his laugh, sometimes a roar */
    HuAudFXPlay(BoardRandMod(3) == 0 ? BOWSER_SE_ROAR : BOWSER_SE_LAUGH);
    bowserTauntTime = 1;
}

static void BowserTauntStart(void)
{
    if (bowserTauntObj == NULL && bbs != NULL && bbs->pieceMdl != -1) {
        bowserTauntTime = 0;
        bowserTauntWait = 0;
        bowserTauntObj = omAddObjEx(boardObjMan, 0x103, 0, 0, -1, BowserTauntUpdate);
    }
}

/* ---- the Star on the ported boards -----------------------------------------
 * The app gets the rules of the board's Star with no new fields:
 *   star_space    0 = no Star on the board to tax or to move (GWBoardStarHiddenCheck)
 *   star_cand[i]  0 = the Star can't be moved to slot i,
 *                -1 (all eight) = it stands still and sells at the board's own price: no Star Tax either */
static void (*bowserStarMovedHook)(s32 slot);
static s32 BowserRealSpace(s32 space);

/* A board with its own star order (Mario Party 1 and 2) puts that order right after a Star Shuffle.
   The board REL sets this when it starts and must take it back (NULL) when it ends. */
void BowserModeStarMovedHookSet(void (*moved)(s32 slot))
{
    bowserStarMovedHook = moved;
}

/* QA5: some boards take spaces away for a while (an island under the lava). The board REL answers here. */
static s32 (*bowserSpaceOkHook)(s32 space);

void BowserModeSpaceOkHookSet(s32 (*ok)(s32 space))
{
    bowserSpaceOkHook = ok;
}

static s32 BowserSpaceAllowed(s32 space)
{
    return bowserSpaceOkHook == NULL || space <= 0 || bowserSpaceOkHook(space);
}

/* nobody can stand there now: the board took it away, or no path goes in or out of it (Mario Party 6's night
 * leaves some spaces so). A picture board writes its links as the heroes walk, so there they say nothing. */
static s32 BowserSpaceGone(s32 space)
{
    BoardSpace *sp;
    s32 count = BoardSpaceCountGet(0);
    s32 i, j;

    if (space <= 0 || space > count) {
        return 1;
    }
    if (!BowserSpaceAllowed(space)) {
        return 1;
    }
    if (GWBoardCustomIsPic()) {
        return 0;
    }
    sp = BoardSpaceGet(0, space);
    if (sp == NULL) {
        return 1;
    }
    if (sp->link_cnt > 0) {
        return 0;
    }
    for (i = 1; i <= count; i++) {
        sp = BoardSpaceGet(0, i);
        for (j = 0; sp != NULL && j < sp->link_cnt && j < BOARD_SPACE_LINKMAX; j++) {
            if (sp->link[j] == space) {
                return 0;
            }
        }
    }
    return 1;
}

/* a space to place something on or to send someone to */
static s32 BowserSpaceOpen(s32 space)
{
    return BowserRealSpace(space) && !BowserSpaceGone(space);
}

s32 BowserModeStarSpaceGet(void)
{
    return GWBoardStarHiddenCheck() ? 0 : BoardSpaceStarGetCurr();
}

/* the Star has a price of its own (Pagoda Peak, Windmillville in MP7 style) */
static s32 BowserStarFixed(void)
{
    return (GWBoardCustomGet() == GW_BOARD_CUSTOM_PAGODA || GWBoardCustomGet() == GW_BOARD_CUSTOM_WINDMILL)
        && GWStarStyleGet() == GW_STAR_STYLE_MP7;
}

/* star slots the board's file fills. space.c keeps an earlier board's numbers in the rest of its table. */
static s32 BowserStarSlotNum(void)
{
    s32 custom = GWBoardCustomGet();

    if (custom == GW_BOARD_CUSTOM_PEACH || custom == GW_BOARD_CUSTOM_MARIO || custom == GW_BOARD_CUSTOM_MP3_TUTORIAL
        || custom == GW_BOARD_CUSTOM_YOSHI) {
        return 0; /* one Star that stays; Yoshi's Tropical Island: Toad and Bowser trade places instead */
    }
    if (GWBoardCustomIsMP1() || GWBoardCustomIsMP2()) {
        return 7;
    }
    return GWBoardCustomIsMP5() ? 6 : 8;
}

static void BowserPublishStars(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 num = BowserStarSlotNum();
    s32 cur = BoardSpaceStarGetCurr();
    s32 i, j, space;

    work->star_space = BowserModeStarSpaceGet();
    for (i = 0; i < 8; i++) {
        space = (i < num) ? BoardSpaceStarGet(i) : 0;
        if (space == cur && i != GWSystem.star_pos) {
            space = 0; /* some boards point several slots at one space */
        }
        for (j = 0; j < i && space > 0; j++) {
            if (work->star_cand[j] == space) {
                space = 0;
            }
        }
        if (work->star_space <= 0 || (i != GWSystem.star_pos && !BowserSpaceAllowed(space))) {
            space = 0; /* QA5: also a spot under the lava now (Bowser's Enchanted Inferno) */
        }
        if (space > 0 && !GWBoardCustomIsPort() && BoardSpaceTypeGet(0, space) == 10) {
            space = 0; /* QA7: Bowser's Gnarly Party: the board's own Koopa Kid stands on this Star spot */
        }
        work->star_cand[i] = BowserStarFixed() ? -1 : space;
    }
}

static void BowserPublishSpaces(void)
{
    BowserModeWork *work = &bowserModeWork;
#ifdef TARGET_PC
    work->space_table = BoardSpaceGet(0, 1) ? PpcHostToAddr(BoardSpaceGet(0, 1)) : 0;
    BowserBridgeSetSpaceTable(BoardSpaceGet(0, 1), work->space_count, sizeof(BoardSpace));
#else
    work->space_table = (u32)BoardSpaceGet(0, 1);
#endif
    work->space_count = BoardSpaceCountGet(0);
    work->space_stride = sizeof(BoardSpace);
    work->board = GWBoardGet();
    BowserPublishStars();
}

/* Bowser's start space. v15c: the blue space farthest from the heroes'
 * start in steps, counting BOTH directions along the paths. v15 only
 * walked forward, so on a loop board the farthest space was the one right
 * before the start. Now the distance is the shorter way round, which puts
 * Bowser on the opposite side of the board. Path nodes the heroes never
 * stop on (type 0) count as no step. Star spaces are skipped. Falls back
 * to a random blue space if this finds nothing. */
static s32 BowserStartCandidate(s32 space)
{
    s32 i;
    if (BoardSpaceTypeGet(0, space) != 1 || BowserHeroOnSpace(space) >= 0 || !BowserSpaceOpen(space)) {
        return 0;
    }
    for (i = 0; i < 8; i++) {
        if (BoardSpaceStarGet(i) == space) {
            return 0;
        }
    }
    return 1;
}

/* the open space closest to 'from' in a straight line with no hero on it, 0 = none */
static s32 BowserNearestOpen(s32 from)
{
    s32 count = BoardSpaceCountGet(0);
    s32 best = 0;
    s32 i;
    float dx, dy, dz, d;
    float bestDist = 0.0f;
    Vec at, pos;

    BoardSpacePosGet(0, from, &at);
    for (i = 1; i <= count; i++) {
        if (i == from || i == BoardSpaceStarGetCurr() || BowserHeroOnSpace(i) >= 0 || !BowserSpaceOpen(i)) {
            continue;
        }
        BoardSpacePosGet(0, i, &pos);
        dx = pos.x - at.x;
        dy = pos.y - at.y;
        dz = pos.z - at.z;
        d = dx * dx + dy * dy + dz * dz;
        if (best == 0 || d < bestDist) {
            best = i;
            bestDist = d;
        }
    }
    return best;
}

/* the heroes' start space, or the nearest open one while the board has taken that away. 0 = the board has none */
static s32 BowserHomeSpace(void)
{
    s32 start = BoardSpaceFlagSearch(0, 0x80000000);
    s32 other;

    if (start > 0 && !BowserSpaceAllowed(start)) {
        other = BowserNearestOpen(start);
        if (other > 0) {
            return other;
        }
    }
    return start;
}

static s32 BowserFindStartSpace(void)
{
    s32 count = BoardSpaceCountGet(0);
    s32 start = BoardSpaceFlagSearch(0, 0x80000000); /* heroes' start space */
    s32 best, bestDist, i, j, tries, space, next, changed, sweeps, d;
    BoardSpace *sp;

    best = -1;
    bestDist = -1;
    if (start > 0 && count > 0 && count <= 255) {
        for (i = 0; i <= count; i++) {
            bbs->startDist[i] = 0xFF;
        }
        bbs->startDist[start] = 0;
        /* Relax every link in both directions until nothing changes. */
        for (sweeps = 0, changed = 1; changed && sweeps < 255; sweeps++) {
            changed = 0;
            for (space = 1; space <= count; space++) {
                sp = BoardSpaceGet(0, space);
                if (sp == NULL) {
                    continue;
                }
                for (j = 0; j < sp->link_cnt && j < BOARD_SPACE_LINKMAX; j++) {
                    next = sp->link[j];
                    if (next <= 0 || next > count) {
                        continue;
                    }
                    if (bbs->startDist[space] != 0xFF) {
                        d = bbs->startDist[space] + (BoardSpaceTypeGet(0, next) != 0);
                        if (d > 0xFE) {
                            d = 0xFE;
                        }
                        if (d < bbs->startDist[next]) {
                            bbs->startDist[next] = d;
                            changed = 1;
                        }
                    }
                    if (bbs->startDist[next] != 0xFF) {
                        d = bbs->startDist[next] + (BoardSpaceTypeGet(0, space) != 0);
                        if (d > 0xFE) {
                            d = 0xFE;
                        }
                        if (d < bbs->startDist[space]) {
                            bbs->startDist[space] = d;
                            changed = 1;
                        }
                    }
                }
            }
        }
        for (i = 1; i <= count; i++) {
            if (bbs->startDist[i] != 0xFF && (s32)bbs->startDist[i] > bestDist && BowserStartCandidate(i)) {
                best = i;
                bestDist = bbs->startDist[i];
            }
        }
    }
    if (best > 0) {
        return best;
    }
    for (tries = 0; tries < 200; tries++) {
        space = BoardRandMod(count) + 1;
        if (space != start && BowserStartCandidate(space)) {
            return space;
        }
    }
    return GWPlayer[0].space_curr;
}

void BowserModeBoardReset(s32 board)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;
    volatile void *keep;

    /* Reference functions only called from REL modules so the linker
       does not dead-strip them from main.elf. */
    keep = (void *)BowserModeText;
    keep = (void *)BowserModeMGTake;
    keep = (void *)BowserModeMGResult;
    keep = (void *)BowserModeBattleReturn;
    keep = (void *)BowserModePadUpdate;
    keep = (void *)BowserModeMenuIcon;
    keep = (void *)BowserModeWantedSet;
    keep = (void *)BowserModeResultStyle;
    keep = (void *)BowserModeDuelPadMask;
    keep = (void *)BowserModeDuelAuto;
    keep = (void *)BowserModeStarMovedHookSet;
    keep = (void *)BowserModeStarTaxShow;
    keep = (void *)BowserModeSpaceOkHookSet;
    keep = (void *)BowserModeBoardRecheck;
    keep = (void *)BowserModePieceHide;
    keep = (void *)BowserModeStarTaken;
    keep = (void *)BowserModeBooVault;
    keep = (void *)BowserModeBooVaultSteal;
    (void)keep;

#ifdef TARGET_PC
    if (!bowserBoardStatePtr) {
        bowserBoardStatePtr = HuMemDirectMallocNum(HEAP_HEAP, sizeof(BowserBoardState), 0);
        bowserModeWork._board_state_pad = bowserBoardStatePtr ? 1 : 0;
    }
#else
    if (!bowserModeWork._board_state) {
        bowserModeWork._board_state = HuMemDirectMallocNum(HEAP_HEAP, sizeof(BowserBoardState), 0);
    }
#endif
    bbs->pieceMdl = -1;
    bbs->thwompMdl = -1;
    bbs->thwompKid = -1;
    bbs->penaltyMask = 0;
    bbs->lossMask = 0;
    bbs->winMask = 0;
    bbs->winKind = BOWSER_WIN_DOOM;
    bbs->bpSpent = 0;
    bbs->vendorSpace = 0;
    bbs->vendorRound = 0;
    bbs->vendorMdl = -1;
    bbs->hopped = 0;
    bbs->hopTurn = 0;
    bbs->battleBag = 0;
    memset(bowserMp7BattleBag, 0, sizeof(bowserMp7BattleBag));
    bbs->battleLast = -1;
    bbs->walkMot = -1;
    bbs->jumpMot = -1;
    bbs->stompMot = -1;
    bbs->hitMot = -1;
    bbs->squashMask = 0;
    bbs->battleHero = -1;
    bbs->bossTriggered = 0;
    bbs->battleState = BOWSER_BATTLE_NONE;
    bbs->startProc = NULL;
    bbs->walking = 0;
    bbs->diceMdl[0] = bbs->diceMdl[1] = bbs->diceMdl[2] = bbs->diceMdl[3] = -1;
    bbs->rollGrp = -1;
    bbs->rollShown = -1;
    bbs->goalRound = -1;
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        bbs->suitTurns[i] = 0;
        bbs->winCoins[i] = 0;
        bbs->streak[i] = 0;
    }
    bbs->streakMask = 0;
    bbs->endTurn = 0;
    for (i = 0; i < BOWSER_LUCKY_MAX; i++) {
        bbs->luckySpace[i] = 0;
    }

    /* QA3: nothing left over from an earlier party */
    bbs->doomPenalty = 0;
    bbs->msgBuf[0] = 0;
    bowserFirstOut = -1;
    bowserLossCoins = -1;
    bowserLossWho = 0;
    bowserLastSpace = 0;
    bowserLastBack = 0;
    bowserAsideOn = 0;
    bowserAsideHold = 0;
    bowserStarPaid = 0;
    bowserMp7Beat = 0;
    bowserMp7Reported = 0;
    bowserMGRoundEnd = 1;
    work->inject_port = 0;
    BowserModeResumePendingTake();

    work->active = BowserModeBoardSupported(board);
    work->phase = BOWSER_PHASE_IDLE;
    work->space = 0;
    work->bp = BOWSER_BP_START;
    work->trap_charges = BOWSER_TRAP_CHARGES_START;
    work->vault_stars = 0;
    work->winner = 0;
    work->dice_count = BOWSER_DICE;
    work->mg_pending = 0;
    work->star_price = BOWSER_STAR_PRICE;
    work->cd_shuffle = 0;
    work->cd_mg_pick = 0;
    work->mg_next = BOWSER_MG_RANDOM;
    work->mg_next_no = 0;
    work->peek = 0;
    work->thwomp_space = 0;
    work->gift_hero = 0;
    work->rerolled = 0;
    work->round = 0;
    work->board = board;
    /* v16 */
    work->mg_no = 0;
    work->mg_style = BOWSER_STYLE_NONE;
    for (i = 0; i < 4; i++) {
        work->mg_info[i] = 0;
    }
    work->mg_plan_step = 0;
    for (i = 0; i < 8; i++) {
        work->mg_plan[i] = 0xFF;
    }
    work->mg_last[0] = work->mg_last[1] = 0;
    BowserBagClear(); /* v17z59 */
    work->mg_penalty = 0xFF;
    bbs->doomForce = 0;
    for (i = 0; i < BOWSER_TRAP_MAX; i++) {
        work->trap_space[i] = 0;
        work->trap_type[i] = 0;
    }
    work->cmd_ack = work->cmd_seq;
    BowserModePadLive(0);
    BowserModeEventSet(BOWSER_EVT_NONE, 0);
    {
        s32 dbg = 0xD0;
        if (board >= BOARD_ID_MAIN1 && board <= BOARD_ID_MAIN6) dbg |= 1;
        if (GWPartyGet()) dbg |= 2;
        if (!GWTeamGet()) dbg |= 4;
        if (!_CheckFlag(FLAG_ID_MAKE(1, 11))) dbg |= 8;
        if (bowserModeWork.wanted) dbg |= 0x10;
        work->last_event_arg = (s16)dbg;
    }
}

static s32 BowserSuitMotLoad(s32 file);

/* Bowser's board piece: his own model and motion table (the ones the
 * vanilla Bowser event uses), plus two Bowser Suit motions (v17z74, see
 * BowserSuitMotLoad). v11b loaded whole minigame archives here and broke;
 * nothing here may open an archive other than BKOOPA. */
static void BowserPieceCreate(s32 visible)
{
    BowserModeWork *work = &bowserModeWork;
    Vec pos;
    s32 asyncId;

    if (bbs->pieceMdl != -1) {
        BoardModelVisibilitySet(bbs->pieceMdl, visible);
        return;
    }
    asyncId = BoardDataDirReadAsync(DATADIR_BKOOPA);
    BoardDataAsyncWait(asyncId);
    bbs->pieceMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BKOOPA, 7), (s32 *)bowserPieceMotTbl, 0);
    bbs->walkMot = BOWSER_MOT_WALK;
    bbs->jumpMot = -1;
    bbs->stompMot = -1;
    bbs->hitMot = -1;
    if (bbs->pieceMdl != -1) {
        /* v17z74: the Bowser Suit's jump and flatten motions, on him */
        bbs->walkMot = BowserSuitMotLoad(DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1A)); /* v17z75 */
        if (bbs->walkMot < 0) {
            bbs->walkMot = BOWSER_MOT_WALK;
        }
        bbs->jumpMot = BowserSuitMotLoad(DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1B));
        bbs->stompMot = BowserSuitMotLoad(DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1E));
        /* v17z80 (Kyle): his dice hit from Panel Panic, where the game plays
         * it on this same model (m463 lbl_1_data_90 slot 5) */
        bbs->hitMot = BowserSuitMotLoad(DATA_MAKE_NUM(DATADIR_M458, 42));
    }
    /* v15c: the toll keeper only loads while one is on the board. */
    if (work->thwomp_space > 0) {
        ThwompLoad();
        ThwompShow(work->thwomp_space);
    }
    HuDataDirClose(DATADIR_BKOOPA);
    if (bbs->vendorSpace > 0) {
        BowserVendorShow(); /* v17v */
    }
    if (bbs->pieceMdl == -1) {
        return;
    }
    BoardModelLayerSet(bbs->pieceMdl, 2);
    BoardModelScaleSet(bbs->pieceMdl, BOWSER_PIECE_SCALE, BOWSER_PIECE_SCALE, BOWSER_PIECE_SCALE);
    BoardSpacePosGet(0, work->space, &pos);
    BoardModelPosSetV(bbs->pieceMdl, &pos);
    BoardModelMotionStart(bbs->pieceMdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(bbs->pieceMdl, visible);
    BowserTauntStart(); /* v17z37 */
}

/* Called from CreateBoard (hook at BoardTauntInit). v12: in a brand-new
 * game this no longer creates any model. The vanilla start ceremony runs
 * on exactly the vanilla board, and Bowser's model is made in
 * BowserModeIntroExec right after it. On a board reload (after every
 * minigame) there is no ceremony, so the piece is made here. */
/* QA5: on Pyramid Park (Mario Party 7 star style) and Snowflake Lake every hero starts with 5 Stars and no Star is
 * for sale: Stars only change hands. The usual goal was reached before the first turn there, so the party was over
 * after round 1. On these boards the heroes have to hold on to their Stars instead: they win if the team still has
 * the goal when the last turn is over, never earlier. Kyle: BOWSER_HOLD_TURNS is the balance, the turns that allow
 * the team one more lost Star (Pyramid Park: fewer, its own Bowser Time takes Stars too). */
#define BOWSER_HOLD_STARS 20 /* 4 heroes x 5 */
#define BOWSER_HOLD_TURNS 10
#define BOWSER_HOLD_TURNS_PYRAMID 5

static s32 BowserStarHold(void)
{
    return GWBoardCustomGet() == GW_BOARD_CUSTOM_SNOWFLAKE
        || (GWBoardCustomGet() == GW_BOARD_CUSTOM_PYRAMID && GWStarStyleGet() == GW_STAR_STYLE_MP7);
}

static s32 BowserStarGoalGet(void)
{
    /* the planned length: BowserGameEnd cuts max_turn short, and the end scene still tells the real goal */
    s32 turns = (bbs && bbs->endTurn > 0) ? bbs->endTurn : GWSystem.max_turn;
    s32 goal, lose;

    if (BowserStarHold()) {
        lose = turns / (GWBoardCustomGet() == GW_BOARD_CUSTOM_PYRAMID ? BOWSER_HOLD_TURNS_PYRAMID : BOWSER_HOLD_TURNS);
        goal = BOWSER_HOLD_STARS - (lose < 1 ? 1 : lose);
    } else {
        goal = (turns * 10) / 33; /* about turns / 3.3 (design doc section 3) */
    }
    return goal < 1 ? 1 : goal;
}

/* A board scene with a Bowser of its own: the piece steps out of the picture. */
static s32 bowserPieceHidden;

void BowserModePieceHide(s32 hide)
{
    if (!bowserModeWork.active || bbs == NULL || bbs->pieceMdl == -1) {
        bowserPieceHidden = 0;
        return;
    }
    if (hide && BoardModelVisibilityGet(bbs->pieceMdl)) {
        BoardModelVisibilitySet(bbs->pieceMdl, 0);
        bowserPieceHidden = 1;
    } else if (!hide && bowserPieceHidden) {
        BoardModelVisibilitySet(bbs->pieceMdl, 1);
        bowserPieceHidden = 0;
    }
}

void BowserModeStarTaken(void)
{
    BowserModeWork *work = &bowserModeWork;

    if (!work->active || bbs == NULL) {
        return;
    }
    if (work->vault_stars < 255) {
        work->vault_stars++;
    }
    BowserModeSync();
}

void BowserModeBoardCreate(void)
{
    BowserModeWork *work = &bowserModeWork;

    if (!work->active) {
        return;
    }
    BowserModePadLive(0); /* back on the board: no live controller */
    work->inject_port = 0;
    if (work->mg_style == BOWSER_STYLE_HAZARD) {
        /* v17: a hazard game ended without the results screen (it always
         * shows after a board minigame, so this is only a safety net) */
        work->mg_style = BOWSER_STYLE_NONE;
    }
    if (work->mg_style == BOWSER_STYLE_NONE) {
        work->mg_no = 0;
    }
    work->star_goal = BowserStarGoalGet();
    bowserPieceHidden = 0;
    BowserPublishSpaces();
    if (work->space <= 0) {
        work->space = BowserFindStartSpace();
    }
    if (_CheckFlag(FLAG_ID_MAKE(1, 1))) {
        BowserPieceCreate(1);
        BowserSquashReapply(); /* v17z90 */
    }
    BowserModeSync();
}

/* After "continue" loads a saved Bowser game: show a message and wait until
 * the companion app is open again (the bridge sets app_link while the app is
 * polling). B on any controller plays on without Bowser instead, so a broken
 * PC/phone link can never trap the heroes on this screen. */
/* Start of each Bowser turn: a short board rumble, the controllers buzz, and
 * Bowser laughs (his laugh motion and sound 58), so his turn feels different
 * from a hero's. */
static void BowserTurnRumble(void)
{
    s32 i;

    BoardCameraQuakeSet(30, 200.0f);
    for (i = 0; i < 4; i++) {
        omVibrate(i, 12, 4, 2);
    }
    BoardModelMotionStart(bbs->pieceMdl, 3, 0);
    HuAudFXPlay(58);
    for (i = 0; i < 90 && !BoardModelMotionEndCheck(bbs->pieceMdl); i++) {
        HuPrcVSleep();
    }
    BoardModelMotionStart(bbs->pieceMdl, 1, HU3D_MOTATTR_LOOP);
}

/* New Bowser game only, right after the board's own start intro: the camera
 * swings to Bowser's start space and he drops in with the game's own Bowser
 * entrance; the board shakes and the controllers rumble on landing, then he
 * laughs (829 = his landing thud, 58 = his laugh). */

/* v14: tell the heroes they are one team with one star total. */
static void BowserGoalIntro(void)
{
    BowserModeWork *work = &bowserModeWork;
    char buf[160];

    OSReport("bowser mode: goal %s %d Stars, %d turns\n", BowserStarHold() ? "hold" : "collect", work->star_goal, GWSystem.max_turn);
    if (BowserStarHold()) {
        BowserModeSync();
        sprintf(buf, "Heroes, you are one team this time!\nYou start with %d Stars together.\nStill hold %d of them after %d turns!",
            work->team_stars, work->star_goal, GWSystem.max_turn);
        BowserMsg(buf, 180);
        BowserMsg("No Stars are sold on this board.\nStars Bowser steals are lost to the team.\nHold too few at the end and Bowser wins!", 180);
        bbs->goalRound = GWSystem.turn;
        return;
    }

    sprintf(buf, "Heroes, you are one team this time!\nCollect %d Stars together in %d turns!", work->star_goal,
        GWSystem.max_turn);
    BowserMsg(buf, 150);
    /* v17p: the vault win is gone (v17m), so the intro no longer says so */
    BowserMsg("Every Star a hero buys counts for the team.\nStars Bowser steals are lost to the team.\nFall short at the end and Bowser wins!", 150);
    bbs->goalRound = GWSystem.turn;
}

/* Start of every later round, before hero 1 moves: the team's progress. */
static void BowserGoalRound(void)
{
    BowserModeWork *work = &bowserModeWork;
    char buf[160];
    s32 left;

    if (bbs->goalRound == GWSystem.turn) {
        return;
    }
    bbs->goalRound = GWSystem.turn;
    BowserModeSync();
    left = GWSystem.max_turn - GWSystem.turn + 1;
    if (left < 1) {
        left = 1;
    }
    if (BowserStarHold()) {
        sprintf(buf, "Team Stars: %d (hold on to %d)\n", work->team_stars, work->star_goal);
    } else {
        sprintf(buf, "Team Stars: %d of %d\n", work->team_stars, work->star_goal);
    }
    if (left == 1) {
        sprintf(buf + strlen(buf), "This is the last turn!");
    } else {
        sprintf(buf + strlen(buf), "%d turns left", left);
    }
    sprintf(buf + strlen(buf), "\nStolen by Bowser: %d", work->vault_stars);
    BowserMsg(buf, 120);
}

void BowserModeIntroExec(void)
{
    BowserModeWork *work = &bowserModeWork;
    Vec pos;
    s32 i, j, landed;

    if (!work->active) {
        return;
    }
    BowserPieceCreate(0);
    if (bbs->pieceMdl == -1) {
        return;
    }
    BoardSpacePosGet(0, work->space, &pos);
    BoardCameraMoveSet(1);
    BoardCameraTargetSpaceSet(work->space);
    BoardCameraMotionWait();
    HuPrcSleep(30);
    /* the drop: the game's own Bowser entrance, the same fall motion the
     * board plays when a hero lands on a Bowser space (bowser.c
     * ExecBowserFall: motion 2 from frame 100, touchdown at frame 140) */
    BoardModelPosSetV(bbs->pieceMdl, &pos);
    BoardModelScaleSet(bbs->pieceMdl, BOWSER_PIECE_SCALE, BOWSER_PIECE_SCALE, BOWSER_PIECE_SCALE);
    BoardModelVisibilitySet(bbs->pieceMdl, 1);
    BoardModelMotionStart(bbs->pieceMdl, 2, 0);
    BoardModelMotionTimeSet(bbs->pieceMdl, 100.0f);
    landed = 0;
    for (i = 0; i < 300 && !BoardModelMotionEndCheck(bbs->pieceMdl); i++) {
        if (!landed && BoardModelMotionTimeGet(bbs->pieceMdl) >= 140.0f) {
            landed = 1;
            HuAudFXPlay(829);
            BoardCameraQuakeSet(60, 100.0f);
            for (j = 0; j < 4; j++) {
                omVibrate(j, 12, 4, 2);
            }
        }
        HuPrcVSleep();
    }
    BoardModelMotionStart(bbs->pieceMdl, 1, HU3D_MOTATTR_LOOP);
    HuPrcSleep(40);
    /* the laugh */
    BoardModelMotionStart(bbs->pieceMdl, 3, 0);
    HuAudFXPlay(58);
    BowserModeEventSet(BOWSER_EVT_ARRIVED, 0);
    BowserMsg("Bowser has crashed the party!", 120);
    for (i = 0; i < 120 && !BoardModelMotionEndCheck(bbs->pieceMdl); i++) {
        HuPrcVSleep();
    }
    BoardModelMotionStart(bbs->pieceMdl, 1, HU3D_MOTATTR_LOOP);
    BowserGoalIntro();
    /* back to the heroes: the turn loop moves the camera to hero 1 */
    BoardCameraMoveSet(1);
    BoardCameraTargetPlayerSet(0);
    BoardCameraMotionWait();
}

void BowserModeResumePair(void)
{
    if (!BowserModeResumePendingTake() || !bowserModeWork.active) {
        return;
    }
    /* QA3: no waiting for the app here. Without it the computer plays Bowser, as in any other round, and
     * the app takes over as soon as a controller is synced. */
    BowserModeBoardSync();
    OSReport("bowser mode: party continued, turn %d, Bowser on %d, %d BP, %d Stars in the vault, goal %d\n", GWSystem.turn,
        bowserModeWork.space, bowserModeWork.bp, bowserModeWork.vault_stars, bowserModeWork.star_goal);
    BowserMsg("Bowser is back!", 90);
}

void BowserModeBoardDestroy(void)
{
    bowserModeWork.space_table = 0;
#ifdef TARGET_PC
    BowserBridgeSetSpaceTable(NULL, 0, 0);
#endif
    bowserSpaceOkHook = NULL; /* QA5: its code goes with the board's REL */
    bowserPieceHidden = 0;
    if (!bbs) {
        return;
    }
    if (bbs->thwompMdl != -1) {
        BoardModelKill(bbs->thwompMdl);
        bbs->thwompMdl = -1;
    }
    if (bbs->thwompKid != -1) {
        BoardModelKill(bbs->thwompKid);
        bbs->thwompKid = -1;
    }
    if (bbs->pieceMdl != -1) {
        BoardModelKill(bbs->pieceMdl);
        bbs->pieceMdl = -1;
    }
    if (bbs->vendorMdl != -1) { /* v17v */
        BoardModelKill(bbs->vendorMdl);
        bbs->vendorMdl = -1;
    }
    bbs->walkMot = -1;
    bbs->jumpMot = -1;
    bbs->stompMot = -1;
    bbs->hitMot = -1;
    {
        /* v17q: the suits' models go with the board */
        s32 i;
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            BowserSuitVisualKill(i);
        }
        bowserSuitVisObj = NULL; /* it ends itself (BoardIsKill) with the board */
        thwompLiftObj = NULL; /* v17z16: same */
        bowserTauntObj = NULL; /* v17z37: same */
    }
}

/* ---- small helpers ---------------------------------------------------- */

static s32 BowserFinalPush(void)
{
    return (s32)(GWSystem.max_turn - GWSystem.turn) < 5;
}

static s32 BowserTakeCoins(s32 player, s32 amount)
{
    s32 coins = BoardPlayerCoinsGet(player);
    if (coins > amount) {
        coins = amount;
    }
    BoardPlayerCoinsAdd(player, -coins);
    return coins;
}

static const char *bowserItemNames[] = {
    "Mini Mushroom", "Mega Mushroom", "Super Mini", "Super Mega",
    "Hammer", "Warp Pipe", "Swap Card", "Sparky Sticker",
    "Gaddlight", "Chomp Call", "Bowser Suit", "Boo Crystal Ball",
    "Magic Lamp", "Item Bag"
};

/* Items full when the Bowser Suit is won: the hero picks one item to drop
 * (A, X or Y for slot 1, 2 or 3) or B to keep everything and skip the suit.
 * A COM hero drops its last item. Returns the slot cleared, or -1. */
static s32 BowserItemDropChoice(s32 player)
{
    s32 slot;
    s32 port = GWPlayer[player].port;
    s32 item;
    const char *names[3];
    static const u16 slotBtn[3] = { PAD_BUTTON_A, PAD_BUTTON_X, PAD_BUTTON_Y };

    if (GWPlayer[player].com) {
        GWPlayer[player].items[2] = BOARD_ITEM_NONE;
        return 2;
    }
    for (slot = 0; slot < 3; slot++) {
        item = GWPlayer[player].items[slot];
        names[slot] = (item >= 0 && item <= BOARD_ITEM_ITEM_BAG) ? bowserItemNames[item]
            : ORB_ITEM_IS_ORB(item) ? OrbNameText(ORB_OF_ITEM(item))
            : ITEM3_ITEM_IS(item) ? (char *)Item3NameGet(ITEM3_OF_ITEM(item)) : "Empty"; /* MP7 orbs / MP3 items */
    }
    sprintf(bbs->msgBuf, "Items full! Drop one for the Bowser Suit?\nA: %s   X: %s\nY: %s   B: keep all",
        names[0], names[1], names[2]);
    BowserWinOpen();
    while (1) {
        u16 btn = HuPadBtnDown[port];
        if (btn & PAD_BUTTON_B) {
            break;
        }
        for (slot = 0; slot < 3; slot++) {
            if ((btn & slotBtn[slot]) && GWPlayer[player].items[slot] != BOARD_ITEM_NONE) {
                BowserWinClose();
                GWPlayer[player].items[slot] = BOARD_ITEM_NONE;
                return slot;
            }
        }
        HuPrcVSleep();
    }
    BowserWinClose();
    return -1; /* B: keep all items */
}

/* Remove one item from a hero. Returns 1 if there was one. */
static s32 BowserTakeItem(s32 player)
{
    s32 i;
    for (i = 2; i >= 0; i--) {
        if (GWPlayer[player].items[i] != -1) {
            GWPlayer[player].items[i] = -1;
            return 1;
        }
    }
    return 0;
}

/* Can 'from' reach 'target' in at most max_steps forward moves? */
static s32 BowserWithinSteps(s32 from, s32 target, s32 max_steps)
{
    s16 queue[64];
    s8 depth[64];
    s32 head = 0;
    s32 tail = 0;
    s32 i;
    BoardSpace *space_ptr;

    if (from <= 0 || target <= 0) {
        return 0;
    }
    queue[tail] = from;
    depth[tail++] = 0;
    while (head < tail) {
        s32 cur = queue[head];
        s32 d = depth[head++];
        if (cur == target) {
            return 1;
        }
        if (d >= max_steps) {
            continue;
        }
        space_ptr = BoardSpaceGet(0, cur);
        if (!space_ptr) {
            continue;
        }
        for (i = 0; i < space_ptr->link_cnt && i < BOARD_SPACE_LINKMAX; i++) {
            if (space_ptr->link[i] != 0 && tail < 64) {
                queue[tail] = space_ptr->link[i];
                depth[tail++] = d + 1;
            }
        }
    }
    return 0;
}

static s32 BowserSpend(s32 cost, s32 cmd)
{
    if (bowserModeWork.bp < cost) {
        BowserModeEventSet(BOWSER_EVT_NOT_ENOUGH_BP, cmd);
        return 0;
    }
    BowserModeBPAdd(-cost);
    if (bbs) {
        bbs->bpSpent += cost; /* v17v: battle bounty */
    }
    return 1;
}

/* QA8: tells the app why a command was refused */
static void BowserRefuse(s32 cmd, s32 why)
{
    OSReport("bowser refused: command %d, reason %d (space or number %d / %d)\n", cmd, why, bowserCmdArg0, bowserCmdArg1);
    BowserModeEventSet(BOWSER_EVT_REFUSED, (cmd << 8) | why);
}

/* ---- plan-phase abilities --------------------------------------------- */

static void BowserPlaceTrap(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 space = bowserCmdArg1;
    s32 type = (space > 0 && space <= BoardSpaceCountGet(0)) ? BoardSpaceTypeGet(0, space) : 0;
    s32 slot;
    s32 dupe = 0;

    for (slot = 0; slot < BOWSER_TRAP_MAX; slot++) {
        if (work->trap_space[slot] == space) {
            dupe = 1; /* that space already has a trap */
        }
    }
    for (slot = 0; slot < BOWSER_TRAP_MAX; slot++) {
        if (work->trap_space[slot] == 0) {
            break; /* first free slot */
        }
    }
    if (work->trap_charges == 0) {
        BowserRefuse(BOWSER_CMD_PLACE_TRAP, BOWSER_WHY_NO_CHARGES);
        return;
    }
    if (slot >= BOWSER_TRAP_MAX) {
        BowserRefuse(BOWSER_CMD_PLACE_TRAP, BOWSER_WHY_TRAPS_FULL);
        return;
    }
    if (type != 1 && type != 2) {
        BowserRefuse(BOWSER_CMD_PLACE_TRAP, BOWSER_WHY_SPACE_TYPE);
        return;
    }
    if (dupe) {
        BowserRefuse(BOWSER_CMD_PLACE_TRAP, BOWSER_WHY_HAS_TRAP);
        return;
    }
    if (!BowserSpaceOpen(space)) {
        BowserRefuse(BOWSER_CMD_PLACE_TRAP, BOWSER_WHY_SPACE_GONE);
        return;
    }
    if (!BowserSpend(BOWSER_COST_TRAP, BOWSER_CMD_PLACE_TRAP)) {
        return;
    }
    work->trap_space[slot] = space;
    work->trap_type[slot] = (bowserCmdArg0 < BOWSER_TRAP_TYPES) ? bowserCmdArg0 : BOWSER_TRAP_COIN_SNATCH;
    work->trap_charges--;
    BowserModeEventSet(BOWSER_EVT_TRAP_PLACED, space);
    HuAudFXPlay(0x30C);
}

static void BowserStarTax(void)
{
    BowserModeWork *work = &bowserModeWork;
    /* v17z110: Pagoda Peak sells its Star at its own price (Master Koopa, w01Dll), the tax has nothing to raise */
    if (GWBoardStarHiddenCheck()) { /* v17z126 Pyramid Park MP7 style: no Star */
        BowserRefuse(BOWSER_CMD_STAR_TAX, BOWSER_WHY_NO_STAR);
        return;
    }
    if (BowserStarFixed()) {
        BowserRefuse(BOWSER_CMD_STAR_TAX, BOWSER_WHY_STAR_FIXED);
        return;
    }
    if (work->star_price != BOWSER_STAR_PRICE) {
        BowserRefuse(BOWSER_CMD_STAR_TAX, BOWSER_WHY_TAXED);
        return;
    }
    if (!BowserSpend(BOWSER_COST_STAR_TAX, BOWSER_CMD_STAR_TAX)) {
        return;
    }
    work->star_price = BOWSER_STAR_PRICE_TAXED;
    BowserModeEventSet(BOWSER_EVT_STAR_TAX, work->star_price);
}

/* QA8: why the Star can't be moved to slot (star_cand is 0 there) */
static s32 BowserStarSlotWhy(s32 slot)
{
    s32 space = (slot < BowserStarSlotNum()) ? BoardSpaceStarGet(slot) : 0;

    if (space <= 0) {
        return BOWSER_WHY_SPOT_CLOSED;
    }
    if (!BowserSpaceAllowed(space)) {
        return BOWSER_WHY_SPACE_GONE;
    }
    if (space == BoardSpaceStarGetCurr()) {
        return BOWSER_WHY_SAME_SPOT;
    }
    if (!GWBoardCustomIsPort() && BoardSpaceTypeGet(0, space) == 10) {
        return BOWSER_WHY_KID_SPOT;
    }
    return BOWSER_WHY_SPOT_CLOSED;
}

static void BowserStarShuffle(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 slot = bowserCmdArg0;
    s32 star = BoardSpaceStarGetCurr();
    s32 i;

    /* v17z110: on Pagoda Peak the Star never leaves the summit (all eight slots are there) */
    if (GWBoardStarHiddenCheck()) { /* v17z126 Pyramid Park MP7 style: no Star */
        BowserRefuse(BOWSER_CMD_STAR_SHUFFLE, BOWSER_WHY_NO_STAR);
        return;
    }
    if (BowserStarFixed()) {
        BowserRefuse(BOWSER_CMD_STAR_SHUFFLE, BOWSER_WHY_STAR_FIXED);
        return;
    }
    if (work->cd_shuffle != 0) {
        BowserRefuse(BOWSER_CMD_STAR_SHUFFLE, BOWSER_WHY_COOLDOWN);
        return;
    }
    if (slot > 7) {
        BowserRefuse(BOWSER_CMD_STAR_SHUFFLE, BOWSER_WHY_SPOT_CLOSED);
        return;
    }
    if (slot == GWSystem.star_pos) {
        BowserRefuse(BOWSER_CMD_STAR_SHUFFLE, BOWSER_WHY_SAME_SPOT);
        return;
    }
    if (work->star_cand[slot] <= 0) {
        BowserRefuse(BOWSER_CMD_STAR_SHUFFLE, BowserStarSlotWhy(slot));
        return;
    }
    /* no last-second cruelty: a hero 5 or fewer spaces from the star blocks it */
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (BowserWithinSteps(GWPlayer[i].space_curr, star, BOWSER_SHUFFLE_SAFE_DIST)) {
            BowserModeEventSet(BOWSER_EVT_SHUFFLE_NEAR, i); /* v17z118: say who blocks it (Kyle couldn't move the star on Grand Canal) */
            return;
        }
    }
    if (!BowserSpend(BOWSER_COST_STAR_SHUFFLE, BOWSER_CMD_STAR_SHUFFLE)) {
        return;
    }
    BoardSpaceStarSetIndex(slot);
    if (bowserStarMovedHook != NULL) {
        bowserStarMovedHook(slot);
    }
    Item2BabyBowserStarMoved();
    work->cd_shuffle = BOWSER_SHUFFLE_COOLDOWN;
    work->star_space = BoardSpaceStarGetCurr();
    OSReport("bowser mode: Star Shuffle to slot %d, space %d\n", slot, work->star_space);
    BowserModeEventSet(BOWSER_EVT_STAR_MOVED, work->star_space);
}

/* ---- the toll keeper (v15: a Koopa Kid in his balloon) ------------------ */

static void ThwompVis(s32 on)
{
    if (bbs->thwompMdl != -1) {
        BoardModelVisibilitySet(bbs->thwompMdl, on);
    }
    if (bbs->thwompKid != -1) {
        BoardModelVisibilitySet(bbs->thwompKid, on);
    }
}

/* v17z16 (Kyle): the toll keeper floats up out of the way while a Mega
 * hero is 1 space before his space or on it, and back down once they are
 * past. thwompLift eases 0..1 and is added on top of whatever height the
 * animations ask for. */
#define THWOMP_LIFT_Y 300.0f
#define THWOMP_LIFT_STEP (1.0f / 20.0f)
static float thwompLift;
static float thwompBaseY = THWOMP_FLOAT_Y;
static s32 thwompBaseSpace;
static OMOBJ *thwompLiftObj;

static void ThwompPosSet(s32 space, float height)
{
    Vec pos;
    thwompBaseSpace = space;
    thwompBaseY = height;
    BoardSpacePosGet(0, space, &pos);
    pos.y += height + sind(90.0f * thwompLift) * THWOMP_LIFT_Y;
    BoardModelPosSetV(bbs->thwompMdl, &pos);
}

/* Is 'target' 'from' itself, or 1 real space ahead (path points are free)? */
static s32 ThwompHeroAhead(s32 from, s32 target)
{
    s16 queue[48];
    s8 cost[48];
    s32 head = 0, tail = 0, i, next, c;
    BoardSpace *sp;

    if (from <= 0 || target <= 0) {
        return 0;
    }
    queue[tail] = from;
    cost[tail++] = 0;
    while (head < tail) {
        s32 cur = queue[head];
        s32 d = cost[head++];
        if (cur == target) {
            return 1;
        }
        sp = BoardSpaceGet(0, cur);
        if (sp == NULL) {
            continue;
        }
        for (i = 0; i < sp->link_cnt && i < BOARD_SPACE_LINKMAX; i++) {
            next = sp->link[i];
            if (next <= 0 || tail >= 48) {
                continue;
            }
            c = d + (BowserRealSpace(next) ? 1 : 0);
            if (c <= 1) {
                queue[tail] = next;
                cost[tail++] = c;
            }
        }
    }
    return 0;
}

static void ThwompLiftUpdate(OMOBJ *obj)
{
    s32 i, space, want = 0;
    float old;

    if (BoardIsKill() || !bowserModeWork.active || bbs == NULL || bbs->thwompMdl == -1) {
        thwompLift = 0.0f;
        thwompLiftObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    space = bowserModeWork.thwomp_space;
    if (space > 0) {
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            if (BoardPlayerSizeGet(i) == 2 && ThwompHeroAhead(GWPlayer[i].space_curr, space)) {
                want = 1;
            }
        }
    }
    old = thwompLift;
    if (want && thwompLift < 1.0f) {
        thwompLift += THWOMP_LIFT_STEP;
        if (thwompLift > 1.0f) {
            thwompLift = 1.0f;
        }
    }
    else if (!want && thwompLift > 0.0f) {
        thwompLift -= THWOMP_LIFT_STEP;
        if (thwompLift < 0.0f) {
            thwompLift = 0.0f;
        }
    }
    if (thwompLift != old && thwompBaseSpace > 0) {
        Vec pos;
        BoardSpacePosGet(0, thwompBaseSpace, &pos);
        pos.y += thwompBaseY + sind(90.0f * thwompLift) * THWOMP_LIFT_Y;
        BoardModelPosSetV(bbs->thwompMdl, &pos);
    }
}

static void ThwompKidMot(s32 mot, s32 loop)
{
    if (bbs->thwompKid != -1) {
        BoardModelMotionShiftSet(bbs->thwompKid, mot, 0.0f, 10.0f, loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
    }
}

/* v15c: the Koopa Kid and his balloon stay in the model heap only while a
 * toll is on the board. Kept loaded all game (v15), they left too little
 * room for the turn-change cross fade (see BowserHook_WipeCopyAlloc). */
static void ThwompLoad(void)
{
    s32 asyncId;

    if (bbs->thwompMdl != -1) {
        return;
    }
    asyncId = BoardDataDirReadAsync(DATADIR_BKOOPA);
    BoardDataAsyncWait(asyncId);
    bbs->thwompKid = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BKOOPA, 14), (s32 *)bowserKidMotTbl, 0);
    bbs->thwompMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BKOOPA, 0), NULL, 0);
    if (bbs->thwompMdl != -1 && bbs->thwompKid != -1) {
        BoardModelHookSet(bbs->thwompMdl, "minik01", bbs->thwompKid);
        BoardModelMotionStart(bbs->thwompKid, KID_MOT_IDLE, HU3D_MOTATTR_LOOP);
    }
    else if (bbs->thwompKid != -1) {
        BoardModelKill(bbs->thwompKid);
        bbs->thwompKid = -1;
    }
    HuDataDirClose(DATADIR_BKOOPA);
    ThwompVis(0);
    thwompLift = 0.0f;
    thwompBaseSpace = 0;
    if (bbs->thwompMdl != -1 && thwompLiftObj == NULL) {
        thwompLiftObj = omAddObjEx(boardObjMan, 0x103, 0, 0, -1, ThwompLiftUpdate);
    }
}

static void ThwompUnload(void)
{
    if (bbs->thwompMdl != -1) {
        BoardModelHookReset(bbs->thwompMdl);
        BoardModelKill(bbs->thwompMdl);
        bbs->thwompMdl = -1;
    }
    if (bbs->thwompKid != -1) {
        BoardModelKill(bbs->thwompKid);
        bbs->thwompKid = -1;
    }
}

/* No animation: he is simply there (board reload after a minigame). */
static void ThwompShow(s32 space)
{
    if (bbs->thwompMdl == -1) {
        return;
    }
    if (space <= 0) {
        ThwompVis(0);
        return;
    }
    ThwompPosSet(space, THWOMP_FLOAT_Y);
    ThwompVis(1);
}

/* Placed by Bowser: the camera goes to the space and he floats down. */
static void ThwompSlam(s32 space)
{
    s32 i;
    float y;

    if (bbs->thwompMdl == -1 || space <= 0) {
        return;
    }
    BoardCameraMoveSet(1);
    BoardCameraTargetSpaceSet(space);
    BoardCameraMotionWait();
    ThwompPosSet(space, THWOMP_SKY_Y);
    ThwompVis(1);
    ThwompKidMot(KID_MOT_IDLE, 1);
    for (i = 1; i <= 60; i++) {
        y = THWOMP_SKY_Y + (THWOMP_FLOAT_Y - THWOMP_SKY_Y) * sind(90.0f * i / 60.0f);
        ThwompPosSet(space, y);
        HuPrcVSleep();
    }
    HuAudFXPlay(62); /* the Koopa Kid's laugh, as in his board event */
    ThwompKidMot(KID_MOT_GLOAT, 1);
    HuPrcSleep(50);
    ThwompKidMot(KID_MOT_IDLE, 1);
}

/* A hero walks past: he dips down, grabs, and gloats. */
static void ThwompStomp(void)
{
    s32 space = bowserModeWork.thwomp_space;
    s32 i;

    if (bbs->thwompMdl == -1 || space <= 0) {
        return;
    }
    HuAudFXPlay(62);
    ThwompKidMot(KID_MOT_GRAB, 0);
    for (i = 1; i <= 12; i++) {
        ThwompPosSet(space, THWOMP_FLOAT_Y - 90.0f * sind(180.0f * i / 12.0f));
        HuPrcVSleep();
    }
    ThwompKidMot(KID_MOT_GLOAT, 1);
}

static void ThwompIdle(void)
{
    ThwompKidMot(KID_MOT_IDLE, 1);
}

/* Round over: he floats away. */
static void ThwompVanish(void)
{
    s32 space = bowserModeWork.thwomp_space;
    s32 i;

    if (bbs->thwompMdl == -1) {
        return;
    }
    if (space > 0) {
        for (i = 1; i <= 30; i++) {
            ThwompPosSet(space, THWOMP_FLOAT_Y + (THWOMP_SKY_Y - THWOMP_FLOAT_Y) * i / 30.0f);
            HuPrcVSleep();
        }
    }
    ThwompVis(0);
    ThwompUnload();
}

/* v16: a space a hero can stop on (not a path point the board uses to
 * bend its paths, which the app also shows) */
static s32 BowserRealSpace(s32 space)
{
    s32 type;
    if (space <= 0 || space > BoardSpaceCountGet(0)) {
        return 0;
    }
    type = BoardSpaceTypeGet(0, space);
    return !BOWSER_SPACE_IS_FREE(type);
}

static void BowserThwomp(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 space = bowserCmdArg1;

    if (work->thwomp_space != 0) {
        BowserRefuse(BOWSER_CMD_THWOMP, BOWSER_WHY_KID_OUT);
        return;
    }
    if (space <= 0 || space > BoardSpaceCountGet(0)) {
        BowserRefuse(BOWSER_CMD_THWOMP, BOWSER_WHY_NO_SPACE);
        return;
    }
    if (space == BoardSpaceStarGetCurr()) {
        BowserRefuse(BOWSER_CMD_THWOMP, BOWSER_WHY_ON_STAR);
        return;
    }
    if (BowserRealSpace(space) && !BowserSpaceOpen(space)) {
        BowserRefuse(BOWSER_CMD_THWOMP, BOWSER_WHY_SPACE_GONE);
        return;
    }
    if (!BowserSpaceOpen(space)) {
        /* v16: path points (type 0) and the other "free" points are where
         * the paths bend, not spaces: a hero never stops there */
        BowserModeEventSet(BOWSER_EVT_BAD_SPACE, space);
        return;
    }
    if (!BowserSpend(BOWSER_COST_THWOMP, BOWSER_CMD_THWOMP)) {
        return;
    }
    work->thwomp_space = space;
    ThwompLoad();
    ThwompSlam(space);
    BowserCamera(21); /* back to Bowser: he is still planning */
    BowserModeEventSet(BOWSER_EVT_THWOMP_PLACED, space);
}

/* v17: Goomba Hop. Goomba's Greedy Gala is four areas that the paths don't
 * join: the heroes change area by losing Goomba's dice game (back to the
 * start) or through the happening spaces, and Bowser had no way out of an
 * area except losing a battle. Once per turn he can now leap to any real
 * space on the board (no hero on it, not the star's space), with the same
 * launch and drop as the battle send-home. */
static void BattleLaunch(s32 heroIdx);
static void BattleDropBowser(s32 startSpace);

/* v17z9 (Kyle): Goomba Hop can't land within BOWSER_HOP_SAFE_DIST spaces
 * of a hero (counted like the heroes count steps: path points are free, in
 * either direction along the paths), and it has a cooldown of
 * BOWSER_HOP_EVERY turns, BOWSER_HOP_EVERY_LONG in a game over 20 turns. */
#define BOWSER_HOP_SAFE_DIST 5
#define BOWSER_HOP_EVERY 3
#define BOWSER_HOP_EVERY_LONG 5
static u8 bowserHopDist[256];

static s32 BowserHopNearHero(s32 target)
{
    s32 count = BoardSpaceCountGet(0);
    s32 i, j, space, next, changed, sweeps, d;
    BoardSpace *sp;

    if (count <= 0 || count > 255) {
        return 0;
    }
    for (i = 0; i <= count; i++) {
        bowserHopDist[i] = 0xFF;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        space = GWPlayer[i].space_curr;
        if (space > 0 && space <= count) {
            bowserHopDist[space] = 0;
        }
    }
    for (sweeps = 0, changed = 1; changed && sweeps < 255; sweeps++) {
        changed = 0;
        for (space = 1; space <= count; space++) {
            sp = BoardSpaceGet(0, space);
            if (sp == NULL) {
                continue;
            }
            for (j = 0; j < sp->link_cnt && j < BOARD_SPACE_LINKMAX; j++) {
                next = sp->link[j];
                if (next <= 0 || next > count) {
                    continue;
                }
                if (bowserHopDist[space] != 0xFF) {
                    d = bowserHopDist[space] + (BoardSpaceTypeGet(0, next) != 0);
                    if (d < bowserHopDist[next]) {
                        bowserHopDist[next] = (d > 0xFE) ? 0xFE : d;
                        changed = 1;
                    }
                }
                if (bowserHopDist[next] != 0xFF) {
                    d = bowserHopDist[next] + (BoardSpaceTypeGet(0, space) != 0);
                    if (d < bowserHopDist[space]) {
                        bowserHopDist[space] = (d > 0xFE) ? 0xFE : d;
                        changed = 1;
                    }
                }
            }
        }
    }
    return bowserHopDist[target] <= BOWSER_HOP_SAFE_DIST;
}

static s32 BowserHopWait(void)
{
    s32 every = (GWSystem.max_turn > 20) ? BOWSER_HOP_EVERY_LONG : BOWSER_HOP_EVERY;
    s32 left;

    if (bbs->hopTurn <= 0) {
        return 0;
    }
    left = bbs->hopTurn + every - GWSystem.turn;
    return (left > 0) ? left : 0;
}

/* On the ported boards the leap opens whenever the paths ahead of Bowser reach less than 60 % of the
 * board's spaces: some boards join their parts only through events he takes no part in (Wario's Battle
 * Canyon's cannons, Mystery Land's rides, a pocket behind a gate). bridge.py hop_ready() makes the same
 * count for the app's button. A way that just ends counts as leading to the start: he leaps there. */
#define BOWSER_AREA_PERCENT 60
static s32 BowserWaysGet(s32 space, s32 back, s16 *out);

static s32 BowserAreaCut(void)
{
    s16 ways[BOWSER_CHOICE_MAX];
    s32 count = BoardSpaceCountGet(0);
    s32 start = BoardSpaceFlagSearch(0, 0x80000000);
    s32 head = 0, tail = 0, real = 0, reach = 0;
    s32 i, num;

    if (!GWBoardCustomIsPort() || bowserModeWork.space <= 0 || count <= 0 || count > 255) {
        return 0;
    }
    for (i = 0; i <= count; i++) {
        bowserHopDist[i] = 0;
    }
    bbs->startQueue[tail++] = bowserModeWork.space;
    bowserHopDist[bowserModeWork.space] = 1;
    while (head < tail) {
        num = BowserWaysGet(bbs->startQueue[head++], 0, ways);
        if (num == 0 && start > 0) {
            ways[num++] = start;
        }
        for (i = 0; i < num; i++) {
            if (ways[i] <= count && !bowserHopDist[ways[i]]) {
                bowserHopDist[ways[i]] = 1;
                bbs->startQueue[tail++] = ways[i];
            }
        }
    }
    for (i = 1; i <= count; i++) {
        if (BowserRealSpace(i)) {
            real++;
            reach += bowserHopDist[i];
        }
    }
    return reach * 100 < real * BOWSER_AREA_PERCENT;
}

static s32 BowserHopAllowed(void)
{
    return GWSystem.board == BOARD_ID_MAIN2 || BowserAreaCut();
}

static void BowserHop(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 space = bowserCmdArg1;
    s32 allowed = BowserHopAllowed();

    if (!allowed) {
        BowserRefuse(BOWSER_CMD_HOP, BOWSER_WHY_NOT_HERE);
        return;
    }
    if (BowserHopWait() > 0) {
        BowserModeEventSet(BOWSER_EVT_HOP_WAIT, BowserHopWait());
        return;
    }
    if (bbs->hopped) {
        BowserRefuse(BOWSER_CMD_HOP, BOWSER_WHY_USED);
        return;
    }
    if (bbs->pieceMdl == -1) {
        BowserRefuse(BOWSER_CMD_HOP, BOWSER_WHY_NOT_NOW);
        return;
    }
    if (space <= 0 || space > BoardSpaceCountGet(0)) {
        BowserRefuse(BOWSER_CMD_HOP, BOWSER_WHY_NO_SPACE);
        return;
    }
    if (space == work->space) {
        BowserRefuse(BOWSER_CMD_HOP, BOWSER_WHY_ON_BOWSER);
        return;
    }
    if (space == BoardSpaceStarGetCurr()) {
        BowserRefuse(BOWSER_CMD_HOP, BOWSER_WHY_ON_STAR);
        return;
    }
    if (BowserHeroOnSpace(space) >= 0) {
        BowserRefuse(BOWSER_CMD_HOP, BOWSER_WHY_ON_HERO);
        return;
    }
    if (BowserRealSpace(space) && !BowserSpaceOpen(space)) {
        BowserRefuse(BOWSER_CMD_HOP, BOWSER_WHY_SPACE_GONE);
        return;
    }
    if (BowserHopNearHero(space)) {
        BowserModeEventSet(BOWSER_EVT_HOP_NEAR, space);
        return;
    }
    if (!BowserSpaceOpen(space)) {
        BowserModeEventSet(BOWSER_EVT_BAD_SPACE, space);
        return;
    }
    if (!BowserSpend(BOWSER_COST_HOP, BOWSER_CMD_HOP)) {
        return;
    }
    bbs->hopped = 1;
    bbs->hopTurn = GWSystem.turn;
    BattleLaunch(-1);
    BoardCameraMoveSet(1);
    BoardCameraTargetSpaceSet(space);
    BoardCameraMotionWait();
    BattleDropBowser(space); /* sets work->space */
    BowserModeSync();
    BowserCamera(21); /* back to Bowser: he is still planning */
    BowserModeEventSet(BOWSER_EVT_HOP, space);
}

/* ---- v17z105 (Kyle): Sink Island, Bowser's Enchanted Inferno only ----------
 * All 50 BP: Bowser marks one of the four islands, the heroes are warned, and
 * it sinks into the lava at the start of his next turn (Kyle: the heroes get a
 * turn to escape), as Mario Party 7's Bowser Time does. The board (w01Dll)
 * does it: hook(island) marks, hook(-1) sinks the marked one. It raises the
 * island that was under before, moves the heroes, the star and Bowser's piece
 * off the island and puts the gates up. */
static void (*bowserSinkHook)(s32 island);

void BowserModeSinkHookSet(void (*sink)(s32 island))
{
    bowserSinkHook = sink;
}

void BowserModePieceRelocate(s32 space)
{
    if (!bowserModeWork.active || bbs == NULL || bbs->pieceMdl == -1 || space <= 0) {
        return;
    }
    BattleLaunch(-1);
    BoardCameraMoveSet(1);
    BoardCameraTargetSpaceSet(space);
    BoardCameraMotionWait();
    BattleDropBowser(space); /* sets bowserModeWork.space */
    BowserModeSync();
}

static void BowserSink(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 island = bowserCmdArg0;

    if (bowserSinkHook == NULL || GWBoardCustomGet() != GW_BOARD_CUSTOM_INFERNO) {
        BowserRefuse(BOWSER_CMD_SINK, BOWSER_WHY_NOT_HERE);
        return;
    }
    if (work->sink_pending != 0xFF) {
        BowserRefuse(BOWSER_CMD_SINK, BOWSER_WHY_SINK_PENDING);
        return;
    }
    if (island > 3) {
        BowserRefuse(BOWSER_CMD_SINK, BOWSER_WHY_NO_SPACE);
        return;
    }
    if (island == work->sunk_island) {
        BowserRefuse(BOWSER_CMD_SINK, BOWSER_WHY_SUNK);
        return;
    }
    if (!BowserSpend(BOWSER_COST_SINK, BOWSER_CMD_SINK)) {
        return;
    }
    bowserSinkHook(island);
    BowserModeSync();
    BowserCamera(21); /* back to Bowser: he is still planning */
    BowserModeEventSet(BOWSER_EVT_SINK, island);
}

static void BowserPeek(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 bit = (bowserCmdArg0 == 0) ? 1 : 2;
    if (work->peek & bit) {
        BowserRefuse(BOWSER_CMD_PEEK, BOWSER_WHY_USED); /* already paid this round */
        return;
    }
    if (!BowserSpend(BOWSER_COST_PEEK, BOWSER_CMD_PEEK)) {
        return;
    }
    work->peek |= bit;
    BowserModeSync();
}

static void BowserMGPick(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 no;

    /* the minigame number asked for: arg0 BOWSER_MG_BYNO carries it in arg1 (MP7 port, any number) */
    if (bowserCmdArg0 == BOWSER_MG_BOOM) {
        no = 418;
    }
    else if (bowserCmdArg0 == BOWSER_MG_BLAST) {
        no = 440;
    }
    else if (bowserCmdArg0 == BOWSER_MG_BYNO) {
        no = bowserCmdArg1;
    }
    else if (bowserCmdArg0 >= BOWSER_MG_NUMBERED) {
        no = BOWSER_MG_NO(bowserCmdArg0);
    }
    else {
        no = 0;
    }
    if (work->cd_mg_pick != 0) {
        BowserRefuse(BOWSER_CMD_MG_PICK, BOWSER_WHY_COOLDOWN);
        return;
    }
    if (no == 0 || (no != 418 && no != 440 && BowserHazardFind(no) < 0) || !BowserMgAllowed(no)) {
        BowserRefuse(BOWSER_CMD_MG_PICK, BOWSER_WHY_GAME_OFF);
        return;
    }
    if (!BowserSpend(BOWSER_COST_MG_PICK, BOWSER_CMD_MG_PICK)) {
        return;
    }
    if (no == 418) {
        work->mg_next = BOWSER_MG_BOOM;
    }
    else if (no == 440) {
        work->mg_next = BOWSER_MG_BLAST;
    }
    else if (BOWSER_MG_ID(no) < BOWSER_MG_BYNO) {
        work->mg_next = BOWSER_MG_ID(no);
    }
    else {
        work->mg_next = BOWSER_MG_BYNO;
    }
    work->mg_next_no = no;
    work->cd_mg_pick = BOWSER_MG_PICK_COOLDOWN;
}

/* v17j: Loser's Penalty. Bought during Bowser's turn for this round's
 * minigame (any of them): its losers pay the penalty he picks (arg0: 0 all
 * their coins, 1 half their coins, 2 all their items) next round. */
static void BowserPenaltyBuy(void)
{
    BowserModeWork *work = &bowserModeWork;
    if (work->mg_penalty != 0xFF) {
        BowserRefuse(BOWSER_CMD_PENALTY, BOWSER_WHY_PENALTY_SET);
        return;
    }
    if (bowserCmdArg0 > 2) {
        BowserRefuse(BOWSER_CMD_PENALTY, BOWSER_WHY_NO_SPACE);
        return;
    }
    if (!BowserSpend(BOWSER_COST_PENALTY, BOWSER_CMD_PENALTY)) {
        return;
    }
    work->mg_penalty = bowserCmdArg0;
}

static void BowserDicePlus(void)
{
    BowserModeWork *work = &bowserModeWork;
    /* v17z18 (Kyle): in the Final Push he already rolls 3, so the Extra
     * Die makes it 4 */
    if (work->dice_count >= (BowserFinalPush() ? BOWSER_DICE_MAX : 3)) {
        BowserRefuse(BOWSER_CMD_DICE_PLUS, BOWSER_WHY_MAX_DICE);
        return;
    }
    if (BowserSpend(BOWSER_COST_DICE_PLUS, BOWSER_CMD_DICE_PLUS)) {
        work->dice_count++;
    }
}

/* the commands that spend BP while Bowser plans */
static s32 BowserCmdIsPlan(s32 cmd)
{
    return cmd == BOWSER_CMD_PLACE_TRAP || cmd == BOWSER_CMD_DICE_PLUS || (cmd >= BOWSER_CMD_STAR_TAX && cmd <= BOWSER_CMD_MG_PICK)
        || (cmd >= BOWSER_CMD_HOP && cmd <= BOWSER_CMD_SINK);
}

/* Wait for one app command of the wanted type, handling plan-phase extras.
 * Returns the command, or BOWSER_CMD_NONE on timeout. */
static s32 BowserWaitCmd(s32 phase, s32 want, s32 timeout)
{
    BowserModeWork *work = &bowserModeWork;
    s32 cmd;

    work->phase = phase;
    work->cmd_ack = work->cmd_seq; /* drop anything sent for an earlier prompt */
    BowserMgPagesSync(); /* MP7 port: Minigame Pick's pages */
    while (timeout-- > 0) {
        BowserPublishSpaces();
        BowserModeSync();
        cmd = BowserModeCmdPoll();
        if (cmd != BOWSER_CMD_NONE && (cmd == want || (want == BOWSER_CMD_REROLL && cmd == BOWSER_CMD_KEEP))) {
            return cmd;
        }
        /* v14: Bowser's own controller hits his dice block with A, like a hero */
        BowserModePadUpdate();
        if (want == BOWSER_CMD_ROLL && (bowserPadBtnDown & PAD_BUTTON_A)) {
            return BOWSER_CMD_ROLL;
        }
        if (phase == BOWSER_PHASE_ROLL) {
            BowserDiceTick(); /* the dice blocks spin while he decides */
        }
        if (phase == BOWSER_PHASE_PLAN) {
            switch (cmd) {
                case BOWSER_CMD_PLACE_TRAP:
                    BowserPlaceTrap();
                    break;
                case BOWSER_CMD_DICE_PLUS:
                    BowserDicePlus();
                    break;
                case BOWSER_CMD_STAR_TAX:
                    BowserStarTax();
                    break;
                case BOWSER_CMD_STAR_SHUFFLE:
                    BowserStarShuffle();
                    break;
                case BOWSER_CMD_THWOMP:
                    BowserThwomp();
                    break;
                case BOWSER_CMD_PEEK:
                    BowserPeek();
                    break;
                case BOWSER_CMD_MG_PICK:
                    BowserMGPick();
                    break;
                case BOWSER_CMD_PENALTY:
                    BowserPenaltyBuy();
                    break;
                case BOWSER_CMD_HOP:
                    BowserHop();
                    break;
                case BOWSER_CMD_SINK:
                    BowserSink();
                    break;
            }
        }
        else if (BowserCmdIsPlan(cmd)) {
            BowserRefuse(cmd, BOWSER_WHY_NOT_NOW); /* QA8: a click that came too late */
        }
        HuPrcVSleep();
    }
    return BOWSER_CMD_NONE;
}

/* A point where the path only bends (type 0) with nothing behind it: Mario Party 5 and 6 boards have
 * such side points for their scenery, and Bowser must never turn off to one. */
#define BOWSER_LINK_HOST_FLAG 0x04000000 /* the place a host stands on, linked to its space */
#define BOWSER_DEADWAY_DEPTH 8

static s32 BowserWayDead(s32 space, s32 depth)
{
    BoardSpace *space_ptr = BoardSpaceGet(0, space);
    s32 i;

    if (!space_ptr || space_ptr->type != 0 || depth >= BOWSER_DEADWAY_DEPTH) {
        return 0;
    }
    for (i = 0; i < space_ptr->link_cnt && i < BOARD_SPACE_LINKMAX; i++) {
        if (space_ptr->link[i] != 0 && !(BoardSpaceFlagGet(0, space_ptr->link[i]) & BOWSER_LINK_HOST_FLAG)
            && !BowserWayDead(space_ptr->link[i], depth + 1)) {
            return 0;
        }
    }
    return 1;
}

/* The ways on from 'space' for Bowser coming from 'back' (0 = unknown). On a picture board (Mario Party 1,
 * 2 and 3) where a path leads depends on where you come from: the board writes that into the space's links
 * as each hero steps on it (Mp3NavApply), so what is there now is the last hero's. Bowser asks for his own
 * and leaves the links as they were, because the hero on this space still needs them. Gates and guards
 * a hero has to pay don't hold him. 0 = the path ends here. */
static s32 BowserWaysGet(s32 space, s32 back, s16 *out)
{
    BoardSpace *space_ptr = BoardSpaceGet(0, space);
    u16 link[BOARD_SPACE_LINKMAX];
    u16 old[BOARD_SPACE_LINKMAX];
    s32 link_cnt, old_cnt;
    s32 i;
    s32 count = 0;

    if (!space_ptr) {
        return 0;
    }
    old_cnt = space_ptr->link_cnt;
    for (i = 0; i < BOARD_SPACE_LINKMAX; i++) {
        old[i] = space_ptr->link[i];
    }
    if (GWBoardCustomIsPic()) {
        Mp3NavApply(space, back);
    }
    link_cnt = (space_ptr->link_cnt < BOARD_SPACE_LINKMAX) ? space_ptr->link_cnt : BOARD_SPACE_LINKMAX;
    for (i = 0; i < BOARD_SPACE_LINKMAX; i++) {
        link[i] = space_ptr->link[i];
        space_ptr->link[i] = old[i];
    }
    space_ptr->link_cnt = old_cnt;

    for (i = 0; i < link_cnt && count < BOWSER_CHOICE_MAX; i++) {
        if (link[i] == 0 || (BoardSpaceFlagGet(0, link[i]) & BOWSER_LINK_BLOCK_MASK) || BowserWayDead(link[i], 0)) {
            continue;
        }
        out[count++] = link[i];
    }
    /* every way is shut: he goes through the first one that leads anywhere */
    for (i = 0; i < link_cnt && count == 0; i++) {
        if (link[i] != 0 && !(BoardSpaceFlagGet(0, link[i]) & BOWSER_LINK_HOST_FLAG) && !BowserWayDead(link[i], 0)) {
            out[count++] = link[i];
        }
    }
    return count;
}

static void BowserPiecePlace(s32 space)
{
    Vec pos;
    if (bbs->pieceMdl != -1 && space > 0) {
        BoardSpacePosGet(0, space, &pos);
        BoardModelPosSetV(bbs->pieceMdl, &pos);
    }
}

/* ---- v17z74: walk, jump and flatten on the board Bowser himself ----------
 * Measured from the game's own files on Kyle's Steam Deck: the board Bowser
 * (BKOOPA 7), the volleyball Bowser (m433 97) and the Bowser Suit's body
 * (BKOOPASUIT 0x18) share one skeleton (44 bones, same names, parents and
 * rest pose), so the Suit's motions play on the board Bowser as they are.
 * The old note that they were three skeletons was wrong, and the model swap
 * of v17z70-72 is gone (it also cost the model memory the pause menu needs).
 *  - Walk: the Suit's walk (BKOOPASUIT 0x1A) at the Suit's pace (v17z75).
 *  - Jump over a gap: the Suit's jump (BKOOPASUIT 0x1B, its dice-block
 *    jump). The rise is in the motion: wind-up to frame 15, feet off the
 *    ground 15..43, standing again by 64. Code only carries him across.
 *  - Flatten: what the Suit does to a hero (player.c MegaExecJump): motion
 *    BKOOPASUIT 0x1E (a belly flop) at double speed on the same arc, played
 *    to its end (v17z75, Kyle): he bounces on his belly and pushes himself
 *    back up, with the heroes flat under him until he is on his feet.
 * Only the motions are borrowed; the Suit's model is never shown. Each file
 * is read on its own off the disc (never the archive: dvd.c:75). If one
 * fails to load he uses his old reaction motion and the old arc. */
#define BOWSER_JUMP_TAKEOFF 15 /* Suit jump: frame his feet leave the ground */
#define BOWSER_JUMP_LAND 43    /* frame they are back on it */
#define BOWSER_JUMP_SETTLE 10  /* frames of the landing before he moves on */

static s32 BowserSuitMotLoad(s32 file)
{
    void *data = HuDataReadNumHeapShortForce(file, HU_MEMNUM_OVL, HEAP_MODEL);
    s32 slot;

    if (data == NULL) {
        OSReport("BowserPiece: suit motion %x not loaded\n", file);
        return -1;
    }
    slot = BoardModelMotionCreateData(bbs->pieceMdl, data);
    if (slot < 0) {
        OSReport("BowserPiece: suit motion %x not added\n", file);
        HuMemDirectFree(data);
    }
    return slot;
}

/* Blend the piece into a motion slot at a speed. The speed has to go on the
 * motion being blended in as well (BoardModelMotionSpeedSet does both), or it
 * is back to 1 when the blend ends. */
static void BowserPieceMotion(s32 slot, float shift, float speed, u32 attr)
{
    if (attr != HU3D_MOTATTR_LOOP) {
        BoardModelAttrReset(bbs->pieceMdl, HU3D_MOTATTR_SHIFT_LOOP); /* a stale one would make a jump loop */
    }
    BoardModelMotionShiftSet(bbs->pieceMdl, slot, 0.0f, shift, attr);
    BoardModelMotionSpeedSet(bbs->pieceMdl, speed);
}

/* Walk cycle on/off. Started once when Bowser sets off (restarting it on
 * every space made him stutter) and back to idle when he stops. */
static s32 bowserStepClock; /* v17z90: 1 = the stomp for this footfall was played */
static void BowserWalkMotion(s32 on)
{
    if (bbs->pieceMdl == -1 || bbs->walkMot < 0) {
        return;
    }
    if (on && !bbs->walking) {
        BowserPieceMotion(bbs->walkMot, 6.0f, bbs->walkMot == BOWSER_MOT_WALK ? BOWSER_WALK_SPEED_OWN : BOWSER_WALK_SPEED,
            HU3D_MOTATTR_LOOP);
        bbs->walking = 1;
        bowserStepClock = 0;
    }
    else if (!on && bbs->walking) {
        BowserPieceMotion(BOWSER_MOT_IDLE, 6.0f, 1.0f, HU3D_MOTATTR_LOOP);
        bbs->walking = 0;
    }
}

/* v17z90 (Kyle: he needs sound when he walks): the Bowser Suit's own stomp
 * at each footfall, at the same two moments of the walk motion as the game
 * plays it for a hero in the Suit (player.c UpdateBowserSuit, and
 * BowserSuitVisualFollow below). Only with the Suit's walk motion. */
static void BowserFootstep(s32 frame)
{
    float t;

    (void)frame;
    if (bbs->walkMot < 0 || bbs->walkMot == BOWSER_MOT_WALK || !bbs->walking) {
        return;
    }
    t = BoardModelMotionTimeGet(bbs->pieceMdl);
    if (!bowserStepClock && ((t >= 13.0f && t < 15.0f) || (t >= 38.0f && t < 40.0f))) {
        HuAudFXPlay(0x328);
        bowserStepClock = 1;
    }
    else if (bowserStepClock && ((t >= 20.0f && t < 38.0f) || t >= 49.0f || t < 13.0f)) {
        bowserStepClock = 0;
    }
}

static void BowserWalk(s32 from, s32 to)
{
    Vec start, end, pos;
    s32 i;
    float t;

    BoardSpacePosGet(0, from, &start);
    BoardSpacePosGet(0, to, &end);
    BoardModelRotYSet(bbs->pieceMdl, atan2d(end.x - start.x, end.z - start.z));
    BowserWalkMotion(1);
    for (i = 1; i <= BOWSER_WALK_FRAMES; i++) {
        t = i / (float)BOWSER_WALK_FRAMES;
        pos.x = start.x + (end.x - start.x) * t;
        pos.z = start.z + (end.z - start.z) * t;
        pos.y = start.y + (end.y - start.y) * t;
        if (bbs->walkMot < 0) {
            pos.y += BOWSER_WALK_HEIGHT * sind(360.0f * t);
        }
        BoardModelPosSetV(bbs->pieceMdl, &pos);
        BowserFootstep(i);
        HuPrcVSleep();
    }
}

/* Jump for mini-mushroom obstacle spaces: the Suit's jump, landing with a
 * thud and a small quake. */
static void BowserJumpOver(s32 from, s32 to)
{
    Vec start, end, pos;
    s32 i, n;
    float t;

    BoardSpacePosGet(0, from, &start);
    BoardSpacePosGet(0, to, &end);
    BoardModelRotYSet(bbs->pieceMdl, atan2d(end.x - start.x, end.z - start.z));
    if (bbs->jumpMot >= 0) {
        /* v17z74: he crouches on the spot, and is carried across while the
         * motion has him in the air (it brings its own height) */
        bbs->walking = 0; /* the walk starts again on the next step */
        BowserPieceMotion(bbs->jumpMot, 4.0f, 1.0f, HU3D_MOTATTR_NONE);
        HuPrcSleep(BOWSER_JUMP_TAKEOFF);
        HuAudFXPlay(BOWSER_SE_GRUNT);
        n = BOWSER_JUMP_LAND - BOWSER_JUMP_TAKEOFF;
        for (i = 1; i <= n; i++) {
            t = i / (float)n;
            pos.x = start.x + (end.x - start.x) * t;
            pos.z = start.z + (end.z - start.z) * t;
            pos.y = start.y + (end.y - start.y) * t;
            BoardModelPosSetV(bbs->pieceMdl, &pos);
            HuPrcVSleep();
        }
        HuAudFXPlay(829);
        BoardCameraQuakeSet(15, 50.0f);
        HuPrcSleep(BOWSER_JUMP_SETTLE);
        return;
    }
    BowserWalkMotion(0);
    BoardModelMotionStart(bbs->pieceMdl, 2, 0);
    for (i = 1; i <= BOWSER_HOP_FRAMES; i++) {
        t = i / (float)BOWSER_HOP_FRAMES;
        pos.x = start.x + (end.x - start.x) * t;
        pos.z = start.z + (end.z - start.z) * t;
        pos.y = start.y + (end.y - start.y) * t + BOWSER_JUMP_HEIGHT * sind(180.0f * t);
        BoardModelPosSetV(bbs->pieceMdl, &pos);
        HuPrcVSleep();
    }
    HuAudFXPlay(829);
    BoardCameraQuakeSet(15, 50.0f);
}

/* v17z93, Grand Canal (Kyle: all characters should jump to the floating
 * platforms, and at the ladders): the links Mario Party 7 marks as jumps or
 * ladders (see GCanalMoveFlagSet in w01Dll). Only on Grand Canal: on the
 * other boards the low flag bits mean other things. */
static s32 BowserLinkIsJump(s32 from, s32 to)
{
    u32 flagFrom, flagTo;

    if (!GWBoardCustomIsPort() || from <= 0 || to <= 0) {
        return 0;
    }
    flagFrom = BoardSpaceFlagGet(0, from);
    flagTo = BoardSpaceFlagGet(0, to);
    if ((flagFrom & BOARD_SPACE_MOVE_JUMPFROM) && (flagTo & BOARD_SPACE_MOVE_JUMPTO)) {
        return 1;
    }
    if ((flagFrom & BOARD_SPACE_MOVE_CLIMBFROM) && (flagTo & BOARD_SPACE_MOVE_CLIMBTO)) {
        return 1;
    }
    return 0;
}

/* QA6: the ways that are a flight, a pipe or a warp for a hero (Eternal Star's Warp Machines, Luigi's Engine
 * Room's pipes, Rainbow Castle's top, Western Land's trains, Waluigi's Island's pipe). A step takes the same
 * time however long it is, so he slid thousands of units over the picture in one walked step: he leaps. An
 * ordinary step there is 150 to 300 long, the longest walked one about 800. */
#define BOWSER_FAR_LINK 1200.0f

static s32 BowserLinkIsFar(s32 from, s32 to)
{
    Vec start, end;
    float x, z;

    if (!GWBoardCustomIsPic() || from <= 0 || to <= 0) {
        return 0;
    }
    BoardSpacePosGet(0, from, &start);
    BoardSpacePosGet(0, to, &end);
    x = end.x - start.x;
    z = end.z - start.z;
    return x * x + z * z > BOWSER_FAR_LINK * BOWSER_FAR_LINK;
}

/* The same Suit jump as BowserJumpOver, but as part of his walk: Grand
 * Canal has 45 of these links, so there is no crouch (the motion starts 5
 * frames before his feet leave the ground), no quake, and the landing is
 * one of his footsteps. 37 frames against 50 for a walked step. */
#define BOWSER_LINKJUMP_START 10.0f /* frame of the Suit's jump it starts on */
#define BOWSER_LINKJUMP_SETTLE 4    /* frames on the ground before the next step */

static void BowserJumpLink(s32 from, s32 to)
{
    Vec start, end, pos;
    s32 i, n;
    float t;

    if (bbs->jumpMot < 0) {
        BowserJumpOver(from, to); /* the Suit's jump did not load: the old hop */
        return;
    }
    BoardSpacePosGet(0, from, &start);
    BoardSpacePosGet(0, to, &end);
    BoardModelRotYSet(bbs->pieceMdl, atan2d(end.x - start.x, end.z - start.z));
    bbs->walking = 0; /* the walk starts again on the next step */
    BoardModelAttrReset(bbs->pieceMdl, HU3D_MOTATTR_SHIFT_LOOP);
    BoardModelMotionShiftSet(bbs->pieceMdl, bbs->jumpMot, BOWSER_LINKJUMP_START, 5.0f, HU3D_MOTATTR_NONE);
    BoardModelMotionSpeedSet(bbs->pieceMdl, 1.0f);
    HuPrcSleep(BOWSER_JUMP_TAKEOFF - (s32)BOWSER_LINKJUMP_START);
    n = BOWSER_JUMP_LAND - BOWSER_JUMP_TAKEOFF;
    for (i = 1; i <= n; i++) {
        t = i / (float)n;
        pos.x = start.x + (end.x - start.x) * t;
        pos.z = start.z + (end.z - start.z) * t;
        pos.y = start.y + (end.y - start.y) * t;
        BoardModelPosSetV(bbs->pieceMdl, &pos);
        HuPrcVSleep();
    }
    HuAudFXPlay(0x328);
    HuPrcSleep(BOWSER_LINKJUMP_SETTLE);
}

static s32 BowserHeroOnSpace(s32 space)
{
    s32 i;
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (GWPlayer[i].space_curr == space) {
            return i;
        }
    }
    return -1;
}

/* v15e: Bowser jumps up and lands on the hero he caught, who gets squashed
 * flat and pops back up (no more fire breath). When several heroes share
 * the space, Bowser picks one in the app; if he doesn't, it's random. */
/* v17z18 (Kyle): Bowser jumps from the space before onto the hero's space.
 * v17z74: exactly as the Bowser Suit flattens a hero (player.c
 * MegaExecJump): turn to face, a short wait, the Suit's motion at double
 * speed, then its 60-frame leap (up 200 at once, then 10 a frame less
 * gravity).
 * v17z75 (Kyle): and then the Suit's get-up. v17z74 cut to his idle as he
 * landed. The game does not: its BoardPlayerIdleSet on landing leaves the
 * Suit's motion alone (suitCurrMot is already 0), so the Suit lies on the
 * heroes, bounces and pushes itself up. So does he now. Every hero on the
 * space goes flat as he lands, as with the Suit, and pops back once he is
 * up. */
#define BOWSER_STOMP_FRAMES 60
#define BOWSER_STOMP_HEIGHT 380.0f /* only for the fallback arc */
#define BOWSER_GETUP_SPEED 2.0f    /* v17z76: as the game plays it for the Suit (the whole motion at 2.0) */
#define BOWSER_GETUP_MAX 150       /* frames, if the motion never reports its end */
static s32 bowserStompJumped;

static void BowserSquashHero(s32 hero)
{
    Vec sc;

    if (bbs->squashMask & (1 << hero)) {
        return;
    }
    BoardPlayerScaleGet(hero, &sc);
    bbs->squashSc[hero] = sc;
    bbs->squashMask |= 1 << hero;
    BoardPlayerScaleSet(hero, sc.x * 1.4f, sc.y * 0.2f, sc.z * 1.4f);
}

/* the thud: quake, rumble, and every hero on the space is flat under him */
static void BowserStompImpact(s32 space)
{
    s32 i;

    HuAudFXPlay(829);
    BoardCameraQuakeSet(30, 120.0f);
    for (i = 0; i < 4; i++) {
        omVibrate(i, 12, 4, 2);
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (GWPlayer[i].space_curr == space) {
            BowserSquashHero(i);
        }
    }
}

/* from == to: he is already on the hero's space and flops where he stands */
static void BowserStompJump(s32 from, s32 to)
{
    Vec start, end, pos;
    s32 i, landed;
    float t, dx, dz, prev;

    BoardSpacePosGet(0, from, &start);
    BoardSpacePosGet(0, to, &end);
    if (from != to) {
        BoardModelRotYSet(bbs->pieceMdl, atan2d(end.x - start.x, end.z - start.z));
    }
    BoardModelPosSetV(bbs->pieceMdl, &start);
    BowserWalkMotion(0);
    HuPrcSleep(10);
    if (bbs->stompMot >= 0) {
        BowserPieceMotion(bbs->stompMot, 8.0f, 2.0f, HU3D_MOTATTR_NONE);
    }
    else {
        BoardModelMotionShiftSet(bbs->pieceMdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    }
    HuPrcSleep(8);
    HuAudFXPlay(809);
    HuAudFXPlay(BOWSER_SE_GRUNT); /* v17z57 */
    landed = 0;
    if (bbs->stompMot >= 0) {
        pos = start;
        pos.y += (end.y > start.y) ? 300.0f : 200.0f;
        dx = (end.x - start.x) / BOWSER_STOMP_FRAMES;
        dz = (end.z - start.z) / BOWSER_STOMP_FRAMES;
        for (i = 0; i < BOWSER_STOMP_FRAMES; i++) {
            prev = pos.y;
            pos.x += dx;
            pos.z += dz;
            pos.y += 10.0f + (0.9f * (-0.020416668f * i * i));
            if (pos.y <= end.y && prev > pos.y) {
                pos.y = end.y;
                if (!landed) {
                    landed = 1;
                    /* v17z75: no cut to the idle; the flop plays on into the get-up */
                    BoardModelMotionSpeedSet(bbs->pieceMdl, BOWSER_GETUP_SPEED);
                    HuAudFXPlay(810);
                    BowserStompImpact(to);
                }
            }
            BoardModelPosSetV(bbs->pieceMdl, &pos);
            HuPrcVSleep();
        }
    }
    else {
        for (i = 1; i <= BOWSER_STOMP_FRAMES; i++) {
            t = i / (float)BOWSER_STOMP_FRAMES;
            pos.x = start.x + (end.x - start.x) * t;
            pos.z = start.z + (end.z - start.z) * t;
            pos.y = start.y + (end.y - start.y) * t + BOWSER_STOMP_HEIGHT * sind(180.0f * t);
            BoardModelPosSetV(bbs->pieceMdl, &pos);
            HuPrcVSleep();
        }
    }
    BoardModelPosSetV(bbs->pieceMdl, &end);
    if (!landed) {
        if (bbs->stompMot >= 0) {
            BoardModelMotionSpeedSet(bbs->pieceMdl, BOWSER_GETUP_SPEED);
        }
        BowserStompImpact(to);
    }
    bowserStompJumped = 1;
}

/* After the landing: he gets up, then the heroes he flattened pop back.
 * 'hero' is the one he caught (the battle is with them). */
static void BowserSquash(s32 hero)
{
    Vec sc;
    s32 i, h;
    float t;

    if (!bowserStompJumped) { /* already on the space (no space before): flop on the spot */
        BowserStompJump(GWPlayer[hero].space_curr, GWPlayer[hero].space_curr);
    }
    bowserStompJumped = 0;
    BowserSquashHero(hero);
    if (bbs->stompMot >= 0 && BoardModelMotionCurrGet(bbs->pieceMdl) == bbs->stompMot) {
        /* v17z75: the Suit's get-up, to the end of the motion */
        for (i = 0; i < BOWSER_GETUP_MAX && !BoardModelMotionEndCheck(bbs->pieceMdl); i++) {
            HuPrcVSleep();
        }
        BowserPieceMotion(BOWSER_MOT_IDLE, 8.0f, 1.0f, HU3D_MOTATTR_LOOP);
    }
    else {
        if (BoardModelMotionCurrGet(bbs->pieceMdl) != BOWSER_MOT_IDLE) {
            BowserPieceMotion(BOWSER_MOT_IDLE, 8.0f, 1.0f, HU3D_MOTATTR_LOOP);
        }
        HuPrcSleep(50);
    }
    /* v17z90 (Kyle): they stay flat. They pop back up after the battle,
     * when the loser leaves the space (BowserSquashRelease). */
    (void)sc; (void)h; (void)t;
}

/* v17z90: the heroes he flattened pop back up. */
static void BowserSquashRelease(void)
{
    Vec sc;
    s32 i, h;
    float t;

    if (!bbs->squashMask) {
        return;
    }
    for (i = 1; i <= 10; i++) {
        t = i / 10.0f;
        for (h = 0; h < BOWSER_HERO_MAX; h++) {
            if (bbs->squashMask & (1 << h)) {
                sc = bbs->squashSc[h];
                BoardPlayerScaleSet(h, sc.x * (1.4f - 0.4f * t), sc.y * (0.2f + 0.8f * t + 0.3f * sind(180.0f * t)),
                    sc.z * (1.4f - 0.4f * t));
            }
        }
        HuPrcVSleep();
    }
    for (h = 0; h < BOWSER_HERO_MAX; h++) {
        if (bbs->squashMask & (1 << h)) {
            BoardPlayerScaleSetV(h, &bbs->squashSc[h]);
        }
    }
    bbs->squashMask = 0;
}

/* v17z90: the board was made again after the battle and the heroes came
 * back at full height: the ones he flattened lie flat again before the
 * screen fades in. A hero who is no longer on his space is let go. */
static void BowserSquashReapply(void)
{
    s32 h, mask = bbs->squashMask;

    bbs->squashMask = 0;
    if (bbs->battleState == BOWSER_BATTLE_NONE) {
        return; /* no battle to come back from: nobody stays flat */
    }
    for (h = 0; h < BOWSER_HERO_MAX; h++) {
        if ((mask & (1 << h)) && GWPlayer[h].space_curr == bowserModeWork.space) {
            BowserSquashHero(h);
        }
    }
}

static void BowserAmbush(s32 space)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i, n, cmd;
    s32 here[BOWSER_HERO_MAX];
    s32 caught;

    BoardCameraTargetSpaceSet(space);
    BoardCameraMotionWait();
    /* v17z90 (Kyle: he laughed twice): no laugh here, only the one that
     * goes with his laugh pose once he is back on his feet */
    for (i = n = 0; i < BOWSER_HERO_MAX; i++) {
        if (GWPlayer[i].space_curr == space) {
            here[n++] = i;
        }
    }
    if (n == 0) {
        return;
    }
    caught = here[0];
    if (n > 1) {
        BowserCamera(21);
        strncpy(bbs->msgBuf, "Bowser is choosing a hero...", sizeof(bbs->msgBuf));
        BowserWinOpen();
        work->choice_count = n;
        for (i = 0; i < BOWSER_CHOICE_MAX; i++) {
            work->choice_space[i] = (i < n) ? here[i] : 0;
        }
        cmd = BowserWaitCmd(BOWSER_PHASE_PICK_HERO, BOWSER_CMD_CHOOSE, BOWSER_WAIT_PICK_HERO);
        caught = (cmd == BOWSER_CMD_CHOOSE && bowserCmdArg0 < n) ? here[bowserCmdArg0] : here[BoardRandMod(n)];
        work->choice_count = 0;
        work->phase = BOWSER_PHASE_MOVING;
        BowserWinClose();
        BoardCameraTargetSpaceSet(space);
        BoardCameraMotionWait();
    }
    bbs->battleHero = caught;
    BowserSquash(caught);
    BowserAct(BOWSER_MOT_LAUGH, 58, 90);
    BoardPlayerIdleSet(caught);
    BowserMsg("Bowser caught a hero!\nTime for a battle!", 120);
    BowserModeSync();
}

static void BowserLand(s32 space)
{
    switch (BoardSpaceTypeGet(0, space)) {
        case 1:
            BowserModeBPAdd(BOWSER_BP_LAND_BLUE);
            break;
        case 2:
            BowserModeBPAdd(BOWSER_BP_LAND_RED);
            break;
        case 3:
            BowserModeBPAdd(BOWSER_BP_LAND_BOWSER);
            break;
    }
}

/* ---- winning ------------------------------------------------------------ */

static void BowserGameEnd(s32 winner, s32 event, s32 arg)
{
    BowserModeWork *work = &bowserModeWork;
    work->winner = winner;
    work->phase = BOWSER_PHASE_GAME_OVER;
    BowserModeEventSet(event, arg);
    if (bbs && bbs->endTurn == 0) {
        bbs->endTurn = GWSystem.max_turn; /* v17y: the planned last turn */
    }
    /* Finish the party after this round's minigame. */
    if (GWSystem.max_turn > GWSystem.turn) {
        GWSystem.max_turn = GWSystem.turn;
    }
}

/* Decide a winner if there is one. final_round: the last turn is over. */
static void BowserWinCheck(s32 final_round)
{
    BowserModeWork *work = &bowserModeWork;

    BowserModeSync();
    if (work->winner) {
        return;
    }
    if (BowserStarHold() && !final_round) {
        return; /* QA5: nothing is won before the last turn is over */
    }
    if (work->team_stars >= work->star_goal) {
        BowserGameEnd(1, BOWSER_EVT_HEROES_WIN_GAME, work->team_stars);
    }
    /* v17m (Kyle): no early win for Bowser's vault any more. Stolen stars
     * still count against the heroes, and Bowser wins only when the last
     * turn ends short of the goal. */
    else if (final_round) {
        s32 deficit = work->star_goal - work->team_stars;
        if (deficit >= 1 && deficit <= 2) {
            bbs->bossTriggered = 1;
        } else {
            BowserGameEnd(2, BOWSER_EVT_TIME_UP, work->team_stars);
        }
    }
}

/* v17y (Kyle): the winner is no longer announced the moment it is decided
 * (it came before the last battle and again after it). The result is shown
 * once, by the end scene (BowserHook_TurnNext), after every minigame. Only
 * an early hero win gets a short notice, since the party ends early. */
static void BowserWinAnnounce(void)
{
    BowserModeWork *work = &bowserModeWork;
    if (work->winner == 1 && GWSystem.turn < bbs->endTurn) {
        HuAudFXPlay(0xF);
        BowserMsg("The heroes have enough Stars!\nThe party ends after this round.", 120);
    }
}

void BowserBoardPieceTelemetryGet(s16 *pieceMdl, s32 *walking, s32 *diceActive)
{
    if (bbs != NULL) {
        *pieceMdl = bbs->pieceMdl;
        *walking = bbs->walking;
        *diceActive = (bbs->diceMdl[0] != -1) ? 1 : 0;
    } else {
        *pieceMdl = -1;
        *walking = 0;
        *diceActive = 0;
    }
}

void BowserModeBoardSync(void)
{
    if (bowserModeWork.active) {
        BowserPublishSpaces();
        BowserWinCheck(0);
    }
}

/* ---- Bowser's turn -------------------------------------------------------- */

/* v17z18: dice[3] is full, the 4th die lives in dice4 */
static u8 *BowserDie(s32 i)
{
    return i < 3 ? &bowserModeWork.dice[i] : &bowserModeWork.dice4;
}

static s32 BowserRoll(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;
    s32 total = 0;
    for (i = 0; i < BOWSER_DICE_MAX; i++) {
        *BowserDie(i) = 0;
        if (i < work->dice_count) {
            *BowserDie(i) = BoardRandMod(10) + 1;
            total += *BowserDie(i);
        }
    }
    return total;
}

/* ---- Bowser's dice blocks and steps-left number (v14) -------------------
 * The same models and sprite the heroes get (roll.c / player.c): one dice
 * block (DATADIR_BOARD 0x18, faces 1-10 picked by motion time) per die over
 * his head, spinning until he rolls, then the number of steps left
 * (DATADIR_BOARD 0x2B, bank = digit) in the middle of the screen while he
 * walks. All of it lives only inside his turn. */
/* v17z81: the hit is an uppercut (crouch 5-15, right fist up 20-35, at its
 * highest 26-34, feet stay down, idle again by 60 of 65 frames). Measured
 * on his model: the fist reaches about 405 over his feet at board scale
 * 1.5 and the top of his head 393, so the blocks float with their bottom on
 * his knuckles (was 520 before v17z80, 470 in v17z80: 65 short). */
#define BOWSER_DICE_Y 445.0f
#define BOWSER_HIT_FRAME 27     /* Panel Panic: the block breaks 27 frames into the hit */
#define BOWSER_HIT_MAX 120      /* frames, if the motion never reports its end */
#define BOWSER_DICE_DX 130.0f   /* gap between 2 to 4 blocks */

static s32 bowserDiceFrame;

static void BowserDicePos(s32 i, Vec *out)
{
    BowserModeWork *work = &bowserModeWork;
    s32 n = work->dice_count < 1 ? 1 : (work->dice_count > BOWSER_DICE_MAX ? BOWSER_DICE_MAX : work->dice_count);

    BoardModelPosGet(bbs->pieceMdl, out);
    out->x += BOWSER_DICE_DX * (i - (n - 1) * 0.5f);
    out->y += BOWSER_DICE_Y + 8.0f * sind((float)((bowserDiceFrame * 4 + i * 60) % 360));
}

static void BowserDiceKill(void)
{
    s32 i;
    for (i = 0; i < BOWSER_DICE_MAX; i++) {
        if (bbs->diceMdl[i] != -1) {
            BoardModelKill(bbs->diceMdl[i]);
            bbs->diceMdl[i] = -1;
        }
    }
}

static void BowserDiceShow(void)
{
    BowserModeWork *work = &bowserModeWork;
    Vec pos;
    s32 i;

    BowserDiceKill();
    if (bbs->pieceMdl == -1) {
        return;
    }
    HuAudFXPlay(0x302);
    for (i = 0; i < work->dice_count && i < BOWSER_DICE_MAX; i++) {
        bbs->diceMdl[i] = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x18), NULL, 0);
        if (bbs->diceMdl[i] == -1) {
            continue;
        }
        BoardModelMotionStart(bbs->diceMdl[i], 0, 0);
        BoardModelMotionSpeedSet(bbs->diceMdl[i], 0.0f);
        BoardModelMotionTimeSet(bbs->diceMdl[i], BoardRandMod(10) + 0.5f);
        BowserDicePos(i, &pos);
        BoardModelPosSetV(bbs->diceMdl[i], &pos);
    }
}

/* one frame of spinning: a new random face every 4 frames, slow turn */
static void BowserDiceTick(void)
{
    Vec pos;
    s32 i;

    bowserDiceFrame++;
    for (i = 0; i < BOWSER_DICE_MAX; i++) {
        if (bbs->diceMdl[i] == -1) {
            continue;
        }
        if ((bowserDiceFrame & 3) == 0) {
            BoardModelMotionTimeSet(bbs->diceMdl[i], BoardRandMod(10) + 0.5f);
        }
        BowserDicePos(i, &pos);
        BoardModelPosSetV(bbs->diceMdl[i], &pos);
        BoardModelRotYSet(bbs->diceMdl[i], (float)((bowserDiceFrame * 6) % 360));
    }
}

/* Bowser hits the blocks: each stops on its own die, then they vanish.
 * v17z80 (Kyle): with his hit from Panel Panic, timed as Panel Panic does:
 * the blocks keep spinning while he winds up and stop on his roll at the
 * moment he hits them (BOWSER_HIT_FRAME), then he finishes the motion and
 * goes back to his idle. Without the motion, the old hop. */
static void BowserDiceHitStop(void)
{
    s32 i;

    HuAudFXPlay(0x303);
    HuAudFXPlay(0x30C);
    for (i = 0; i < BOWSER_DICE_MAX; i++) {
        if (bbs->diceMdl[i] != -1 && *BowserDie(i) >= 1 && *BowserDie(i) <= 10) {
            BoardModelMotionTimeSet(bbs->diceMdl[i], *BowserDie(i) - 1 + 0.5f);
            BoardModelRotYSet(bbs->diceMdl[i], 0.0f);
        }
    }
}

/* the blocks jump a little where they were hit (t frames since the hit) */
static void BowserDiceBump(s32 t)
{
    Vec pos;
    s32 i;

    for (i = 0; i < BOWSER_DICE_MAX; i++) {
        if (bbs->diceMdl[i] == -1) {
            continue;
        }
        BowserDicePos(i, &pos);
        if (t < 10) {
            pos.y += 40.0f * sind(18.0f * t);
        }
        BoardModelPosSetV(bbs->diceMdl[i], &pos);
    }
}

static void BowserDiceHit(void)
{
    s32 t;
    Vec base, hop;

    if (bbs->pieceMdl != -1 && bbs->hitMot >= 0) {
        BowserPieceMotion(bbs->hitMot, 8.0f, 1.0f, HU3D_MOTATTR_NONE);
        for (t = 0; t < BOWSER_HIT_FRAME; t++) {
            BowserDiceTick(); /* still spinning while he winds up */
            HuPrcVSleep();
        }
        BowserDiceHitStop();
        for (t = 0; t < 50; t++) {
            BowserDiceBump(t);
            HuPrcVSleep();
        }
        for (t = 0; t < BOWSER_HIT_MAX && !BoardModelMotionEndCheck(bbs->pieceMdl); t++) {
            HuPrcVSleep();
        }
        BowserPieceMotion(BOWSER_MOT_IDLE, 8.0f, 1.0f, HU3D_MOTATTR_LOOP);
        BowserDiceKill();
        return;
    }
    BoardModelPosGet(bbs->pieceMdl, &base);
    BowserDiceHitStop();
    for (t = 0; t < 50; t++) { /* a small hop, then hold so everyone sees it */
        if (t <= 12) {
            /* v15: Bowser jumps into the blocks like a hero does */
            hop = base;
            hop.y += 70.0f * sind(15.0f * t);
            BoardModelPosSetV(bbs->pieceMdl, &hop);
        }
        BowserDiceBump(t);
        HuPrcVSleep();
    }
    BowserDiceKill();
}

static void BowserRollNumKill(void)
{
    if (bbs->rollGrp != -1) {
        HuSprGrpKill(bbs->rollGrp);
        bbs->rollGrp = -1;
    }
    bbs->rollShown = -1;
}

/* steps left, like a hero's number: 1 or 2 digits, centre screen */
static void BowserRollNumSet(s32 value)
{
    s16 spr;
    s32 i;
    s32 digit[2];

    if (value <= 0) {
        BowserRollNumKill();
        return;
    }
    if (value > 99) {
        value = 99;
    }
    if (bbs->rollGrp == -1) {
        bbs->rollGrp = HuSprGrpCreate(2);
        if (bbs->rollGrp == -1) {
            return;
        }
        for (i = 0; i < 2; i++) {
            BoardSpriteCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x2B), 0x4B0, NULL, &spr);
            HuSprGrpMemberSet(bbs->rollGrp, i, spr);
            HuSprAttrSet(bbs->rollGrp, i, 4);
        }
    }
    if (value == bbs->rollShown) {
        return;
    }
    bbs->rollShown = value;
    digit[0] = value % 10;
    digit[1] = value / 10;
    for (i = 0; i < 2; i++) {
        if (i == 1 && digit[1] == 0) {
            HuSprAttrSet(bbs->rollGrp, i, HUSPR_ATTR_DISPOFF);
            continue;
        }
        HuSprAttrReset(bbs->rollGrp, i, HUSPR_ATTR_DISPOFF);
        HuSprBankSet(bbs->rollGrp, i, digit[i]);
        HuSprPosSet(bbs->rollGrp, i, digit[1] == 0 ? HU_DISP_CENTERX : (i == 0 ? HU_DISP_CENTERX + 32 : HU_DISP_CENTERX - 32),
            (HU_DISP_HEIGHTF * 176) / 480);
    }
}

void BowserModeTurnExec(void)
{
    BowserModeWork *work = &bowserModeWork;
    s16 links[BOWSER_CHOICE_MAX];
    s32 link_count;
    s32 next;
    s32 cmd;
    s32 i;
    s32 total;
    s32 hero;
    s32 steps;
    s32 back;  /* the space he came from, 0 = none (he leapt) */
    s32 leapt; /* once a turn */

    if (!work->active) {
        return;
    }
    if (bbs->pieceMdl == -1) {
        /* QA3: no room for his model: he skips the turn, but the party still ends by its rules */
        BowserPublishSpaces();
        BowserWinCheck(GWSystem.turn >= GWSystem.max_turn);
        return;
    }
    BowserModeBoardRecheck(); /* QA5: the heroes' turns may have changed the board */
    BowserPublishSpaces();
    GWSystem.player_curr = -1;
    bowserAsideOn = 0;
    BowserPiecePlace(work->space); /* v17z90: back to the middle of his space */
    BoardCameraMoveSet(0);
    BowserCamera(1);
    BoardCameraMoveSet(1);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 21);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }

    BowserWinCheck(0);
    if (work->winner) {
        /* Decided during the heroes' turns: announce, no Bowser move. */
        BowserWinAnnounce();
        goto turn_end;
    }

    BowserModeEventSet(BOWSER_EVT_TURN_START, GWSystem.turn);
    /* v17z105 (Kyle): an island Bowser paid to sink last turn goes under now, so the heroes
       had one turn to get off it */
    if (bowserSinkHook != NULL && work->sink_pending != 0xFF) {
        bowserSinkHook(-1);
        BowserModeSync();
        BowserCamera(21);
    }
    BowserTurnRumble();
    work->round++;
    if (work->thwomp_space != 0) {
        ThwompVanish();
    }
    work->thwomp_space = 0;
    work->peek = 0;
    work->rerolled = 0;
    bbs->hopped = 0;

    /* v17z90 (Kyle): the suits no longer run out here, at the start of
     * Bowser's turn, but at the end of the wearer's own turn
     * (BowserHook_PostTurn). Same length: the turn it goes on and the next. */

    /* 1. Plan phase. The TV never says what Bowser did, except for the
     * things the heroes are meant to know about (design doc section 2). */
    work->dice_count = BowserFinalPush() ? BOWSER_DICE_FINAL_PUSH : BOWSER_DICE;
    if (BowserFinalPush()) {
        BowserAct(BOWSER_MOT_LAUGH, 58, 90);
        BowserMsg("Final Push!\nBowser rolls 3 dice now.", 120);
    }
    strncpy(bbs->msgBuf, "Bowser is scheming...", sizeof(bbs->msgBuf));
    BowserWinOpen();
    {
        u8 price_before = work->star_price;
        s16 star_before = BoardSpaceStarGetCurr();
        s16 thwomp_before = work->thwomp_space;
        BowserWaitCmd(BOWSER_PHASE_PLAN, BOWSER_CMD_END_PLAN, BOWSER_WAIT_PLAN);
        BowserWinClose();
        if (work->star_price != price_before) {
            BowserAct(BOWSER_MOT_SCHEME, 857, 90);
            BowserMsg("Star Tax!\nBowser raised the price to 30 coins.", 120);
        }
        if (BoardSpaceStarGetCurr() != star_before) {
            BowserAct(BOWSER_MOT_SCHEME, 857, 90);
            BoardCameraTargetSpaceSet(BoardSpaceStarGetCurr());
            BoardCameraMotionWait();
            BowserMsg("Bowser moved the Star!", 120);
            BowserCamera(21);
        }
        if (work->thwomp_space != thwomp_before && work->thwomp_space) {
            BoardCameraTargetSpaceSet(work->thwomp_space);
            BoardCameraMotionWait();
            BowserMsg("A Koopa Kid guards this space.\nPay him 10 coins to pass!", 120);
            BowserCamera(21);
        }
    }

    /* 2. Roll phase: his dice blocks spin over his head until he rolls. */
    BowserDiceShow();
    BowserWaitCmd(BOWSER_PHASE_ROLL, BOWSER_CMD_ROLL, BOWSER_WAIT_ROLL);
    total = BowserRoll();
    BowserDiceHit();
    BowserRollNumSet(total);
    BowserModeEventSet(BOWSER_EVT_ROLLED, total);
    sprintf(bbs->msgBuf, "Bowser rolled %d", total);
    BowserWinOpen();
    HuPrcSleep(90);
    if (work->bp >= BOWSER_COST_REROLL) {
        /* one paid reroll; the new roll replaces the old one */
        cmd = BowserWaitCmd(BOWSER_PHASE_REROLL, BOWSER_CMD_REROLL, BOWSER_WAIT_REROLL);
        if (cmd == BOWSER_CMD_REROLL && BowserSpend(BOWSER_COST_REROLL, BOWSER_CMD_REROLL)) {
            work->rerolled = 1;
            BowserWinClose();
            BowserRollNumKill();
            BowserDiceShow();
            for (i = 0; i < 40; i++) {
                BowserDiceTick();
                HuPrcVSleep();
            }
            total = BowserRoll();
            BowserDiceHit();
            BowserRollNumSet(total);
            BowserModeEventSet(BOWSER_EVT_REROLLED, total);
            sprintf(bbs->msgBuf, "Bowser rerolled %d", total);
            BowserWinOpen();
            HuPrcSleep(90);
        }
    }
    BowserWinClose();

    /* 3. Move. Stops early if he reaches a hero (ambush). */
    work->roll_left = total;
    hero = -1;
    steps = 0;
    leapt = 0;
    back = 0;
    if (work->space == bowserLastSpace) {
        back = bowserLastBack; /* he goes on the way he was going */
    }
    while (work->roll_left > 0 && steps++ < 200) { /* 200: safety cap on odd boards */
        link_count = BowserWaysGet(work->space, back, links);
        if (link_count == 0) {
            /* the path ends (Castaway Bay): the board carries a hero back to the start from here, Bowser leaps */
            next = BowserHomeSpace();
            if (!GWBoardCustomIsPort() || next <= 0 || next == work->space || leapt) {
                break;
            }
            leapt = 1;
            BowserWalkMotion(0);
            BattleSendHome(-1);
            BowserModeSync();
            BowserCamera(21);
            BowserModeEventSet(BOWSER_EVT_HOP, work->space);
            back = 0;
            continue;
        }
        next = links[0];
        if (link_count > 1) {
            work->choice_count = link_count;
            for (i = 0; i < BOWSER_CHOICE_MAX; i++) {
                work->choice_space[i] = (i < link_count) ? links[i] : 0;
            }
            BowserWalkMotion(0); /* v17z90 (Kyle): he stands still while he picks a path */
            cmd = BowserWaitCmd(BOWSER_PHASE_JUNCTION, BOWSER_CMD_CHOOSE, BOWSER_WAIT_JUNCTION);
            if (cmd == BOWSER_CMD_CHOOSE && bowserCmdArg0 < link_count) {
                next = links[bowserCmdArg0];
            }
            else {
                next = links[BoardRandMod(link_count)];
            }
            work->choice_count = 0;
        }
        work->phase = BOWSER_PHASE_MOVING;
        if (BowserHeroOnSpace(next) >= 0 && !BOWSER_SPACE_IS_FREE(BoardSpaceTypeGet(0, next))) {
            BowserStompJump(work->space, next); /* v17z18: leap onto the hero */
        } else if (BoardSpaceFlagGet(0, next) & 0x20000000) {
            BowserJumpOver(work->space, next);
        } else if (BowserLinkIsFar(work->space, next)) {
            BowserJumpOver(work->space, next); /* QA6: a warp or a pipe on a Mario Party 1, 2 or 3 board */
        } else if (BowserLinkIsJump(work->space, next)) {
            BowserJumpLink(work->space, next); /* v17z93: Grand Canal's jumps and ladders */
        } else {
            BowserWalk(work->space, next);
        }
        back = work->space;
        work->space = next;
        BowserModeSync();
        if (!BOWSER_SPACE_IS_FREE(BoardSpaceTypeGet(0, next))) {
            work->roll_left--;
            BowserRollNumSet(work->roll_left);
            HuAudFXPlay(0x301); /* v17z90: the space chime, only when the count goes down */
        }
        hero = BowserHeroOnSpace(next);
        if (hero >= 0) {
            break;
        }
    }
    bowserLastSpace = work->space;
    bowserLastBack = back;
    work->roll_left = 0;
    BowserRollNumKill();
    BowserWalkMotion(0);
    if (BoardModelMotionCurrGet(bbs->pieceMdl) != BOWSER_MOT_IDLE) {
        BowserPieceMotion(BOWSER_MOT_IDLE, 4.0f, 1.0f, HU3D_MOTATTR_LOOP);
    }
    if (hero >= 0) {
        BowserAmbush(work->space);
    }
    else {
        BowserLand(work->space);
    }

    /* 4. End of round. */
    BowserModeBPAdd(BOWSER_BP_ROUND);
    if (work->trap_charges < BOWSER_TRAP_CHARGES_MAX) {
        work->trap_charges++;
    }
    if (work->cd_shuffle) {
        work->cd_shuffle--;
    }
    if (work->cd_mg_pick) {
        work->cd_mg_pick--;
    }
    BowserWinCheck(GWSystem.turn >= GWSystem.max_turn);
    if (work->winner) {
        BowserWinAnnounce();
    }

turn_end:
    work->phase = work->winner ? BOWSER_PHASE_GAME_OVER : BOWSER_PHASE_IDLE;
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 21);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

/* ---- hooks called from the heroes' turns ---------------------------------- */

void BowserModeHeroLand(s32 player, s32 space)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;

    if (!work->active || player < 0 || player >= BOWSER_HERO_MAX) {
        return;
    }
    for (i = 0; i < BOWSER_TRAP_MAX; i++) {
        if (work->trap_space[i] != space) {
            continue;
        }
        if (bbs->suitTurns[player] > 0) {
            work->trap_space[i] = 0;
            BowserMsg("The Bowser Suit blocked a trap!", 60);
            continue;
        }
        work->trap_space[i] = 0;
        HuAudFXPlay(BOWSER_SE_LAUGH); /* v17z57: Bowser laughs as his trap springs */
        if (work->trap_type[i] == BOWSER_TRAP_ITEM_THIEF && BowserTakeItem(player)) {
            BowserModeEventSet(BOWSER_EVT_ITEM_STOLEN, player);
            BowserMsg("A hidden Bowser trap!\nIt stole an item.", 120);
        }
        else {
            /* Coin Snatch (also the fallback when an Item Thief finds no item) */
            char buf[64];
            s32 got = BowserTakeCoins(player, BOWSER_TRAP_COINS);
            BowserModeBPAdd(got);
            BowserModeEventSet(BOWSER_EVT_TRAP_SPRUNG, player);
            if (got > 0) {
                sprintf(buf, "A hidden Bowser trap!\nIt snatched %d coin%s.", got, got == 1 ? "" : "s");
                BowserMsg(buf, 120);
            }
            else {
                BowserMsg("A hidden Bowser trap!\nBut there was nothing to snatch.", 120);
            }
        }
    }
    switch (BoardSpaceTypeGet(0, space)) {
        case 2:
            BowserModeBPAdd(BOWSER_BP_HERO_RED);
            break;
        case 3:
            BowserModeBPAdd(BOWSER_BP_HERO_BOWSER);
            break;
    }
    BowserModeSync();
}

/* ---- v17q: the Bowser Suit you can see ---------------------------------
 * Kyle: a hero who puts on the suit kept looking like themselves. The mode's
 * suit is its own (2 turns, traps and the Toll Kid can't touch them), so it
 * does not use the vanilla one: GWPlayer.bowser_suit would also bring the
 * vanilla suit's coin-stealing stomp and bigger dice block, and that suit
 * has one model for the whole board. Here every suited hero gets the same
 * models the vanilla suit uses (player.c bowserSuitCharMdlTbl and
 * bowserSuitMotTbl): the suit body with the hero's head on its
 * "itemhook_head", which follows the hero each frame (walk or idle) while
 * the hero's own model is hidden. The models belong to the board, so they
 * are made again when the board comes back after a minigame
 * (BowserSuitVisualSync at every hero's turn). */
static const s32 bowserSuitHeadTbl[8] = {
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x00), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x03),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x06), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x09),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x0C), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x0F),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x12), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x15)
};
static s16 bowserSuitVisMdl[BOWSER_HERO_MAX] = { -1, -1, -1, -1 };
static s16 bowserSuitVisHead[BOWSER_HERO_MAX] = { -1, -1, -1, -1 };
/* v17z57 (Kyle: the suit should animate like the vanilla one). All five
 * motions the vanilla suit has (player.c bowserSuitMotTbl): wait, walk,
 * jump (dice hit), win and hit. Which one plays follows the hero's own
 * (hidden) model, the way player.c switches the vanilla suit:
 *   hero walk (3) or moving   -> walk, speed 1.5, stomp sound on each step
 *   dice jump (11) / jump (4) -> jump
 *   cheer (7)                 -> win
 *   shock (6)                 -> hit
 *   anything else             -> wait */
#define BOWSER_SUIT_MOT_WAIT 0
#define BOWSER_SUIT_MOT_WALK 1
#define BOWSER_SUIT_MOT_JUMP 2
#define BOWSER_SUIT_MOT_WIN 3
#define BOWSER_SUIT_MOT_HIT 4
#define BOWSER_SUIT_MOT_MAX 5
static const s32 bowserSuitVisMotTbl[BOWSER_SUIT_MOT_MAX] = {
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x19), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1A),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1B), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1E),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1F)
};
static s16 bowserSuitVisMot[BOWSER_HERO_MAX][BOWSER_SUIT_MOT_MAX];
static s8 bowserSuitVisCur[BOWSER_HERO_MAX];
static s8 bowserSuitVisStep[BOWSER_HERO_MAX]; /* stomp sound played for this step */
static s8 bowserSuitVisIntro[BOWSER_HERO_MAX]; /* put-on scene runs: leave the suit alone */
static s16 bowserSuitVisHeadMot[BOWSER_HERO_MAX]; /* head's put-on pose, held still */
static OMOBJ *bowserSuitVisObj;
/* v17z8: walk detection by movement, held a few frames so the short stop
 * on each space does not restart the walk cycle (Kyle: walk cut short) */
static Vec bowserSuitVisLast[BOWSER_HERO_MAX];
static s8 bowserSuitVisHold[BOWSER_HERO_MAX];
#define BOWSER_SUIT_WALK_HOLD 12
/* the head's own motions per character (item.c suitMotTbl): roar, landing */
static const s32 bowserSuitHeadMotTbl[8][2] = {
    { DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 1), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 2) },
    { DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 4), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 5) },
    { DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 7), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 8) },
    { DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 10), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 11) },
    { DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 13), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 14) },
    { DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 16), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 17) },
    { DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 19), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 20) },
    { DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 22), DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 23) }
};

static s32 BowserSuitWantMot(s32 i, s32 moved)
{
    s32 hm = BoardPlayerCurrMotionGet(i);

    if (hm == 11 || hm == 4) {
        return BOWSER_SUIT_MOT_JUMP;
    }
    if (hm == 6) {
        return BOWSER_SUIT_MOT_HIT;
    }
    if (hm == 7) {
        return BOWSER_SUIT_MOT_WIN;
    }
    if (hm == 3 || moved) {
        return BOWSER_SUIT_MOT_WALK;
    }
    return BOWSER_SUIT_MOT_WAIT;
}

static void BowserSuitMotSet(s32 i, s32 want)
{
    s16 mdl = bowserSuitVisMdl[i];
    s16 mot = bowserSuitVisMot[i][want];

    bowserSuitVisCur[i] = want;
    if (mot < 0) {
        mot = bowserSuitVisMot[i][BOWSER_SUIT_MOT_WAIT];
        if (mot < 0) {
            return;
        }
    }
    switch (want) {
        case BOWSER_SUIT_MOT_WALK:
            /* player.c BoardBowserSuitMotionSetWalk + PlayerPosLerp: 1.5x */
            BoardModelMotionShiftSet(mdl, mot, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            BoardModelMotionSpeedSet(mdl, 1.5f);
            break;
        case BOWSER_SUIT_MOT_WAIT:
            BoardModelMotionShiftSet(mdl, mot, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            BoardModelMotionSpeedSet(mdl, 1.0f);
            break;
        default: /* jump, win, hit: once, then hold the last pose */
            BoardModelMotionShiftSet(mdl, mot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            BoardModelMotionSpeedSet(mdl, 1.0f);
            break;
    }
}

static void BowserSuitVisualFollow(OMOBJ *obj)
{
    s32 i, want;
    Vec pos;

    if (BoardIsKill() || !bowserModeWork.active || bbs == NULL) {
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            bowserSuitVisMdl[i] = bowserSuitVisHead[i] = -1; /* the board took its models with it */
        }
        bowserSuitVisObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        Vec scale;
        f32 dx, dz, t;

        if (bowserSuitVisMdl[i] == -1 || bowserSuitVisIntro[i]) {
            continue;
        }
        if (!BoardModelVisibilityGet(bowserSuitVisMdl[i])) {
            /* v17z210 (Kyle: heroes in the suit are invisible at the lamp genie): a scene hid every
             * board model (BoardModelHideSetAll) and shows the hero's own model for its act, so the
             * hero stays as the scene set it until the suit is shown again */
            continue;
        }
        BoardPlayerPosGet(i, &pos);
        BoardModelPosSetV(bowserSuitVisMdl[i], &pos);
        BoardModelRotYSet(bowserSuitVisMdl[i], BoardPlayerRotYGet(i));
        BoardModelVisibilitySet(BoardPlayerModelGet(i), 0);
        /* v17z8 (Kyle): Mini and Mega Mushrooms resize the hero's own
         * (hidden) model, so the suit copies its size every frame */
        BoardPlayerScaleGet(i, &scale);
        BoardModelScaleSetV(bowserSuitVisMdl[i], &scale);
        dx = pos.x - bowserSuitVisLast[i].x;
        dz = pos.z - bowserSuitVisLast[i].z;
        bowserSuitVisLast[i] = pos;
        if (dx * dx + dz * dz > 0.25f || GWPlayer[i].moving) {
            bowserSuitVisHold[i] = BOWSER_SUIT_WALK_HOLD;
        }
        else if (bowserSuitVisHold[i] > 0) {
            bowserSuitVisHold[i]--;
        }
        want = BowserSuitWantMot(i, bowserSuitVisHold[i] > 0);
        if (bowserSuitVisCur[i] != want) {
            BowserSuitMotSet(i, want);
        }
        if (want == BOWSER_SUIT_MOT_WALK) {
            /* player.c UpdateBowserSuit: a stomp at each footfall */
            t = BoardModelMotionTimeGet(bowserSuitVisMdl[i]);
            if (!bowserSuitVisStep[i] && ((t >= 13.0f && t < 15.0f) || (t >= 38.0f && t < 40.0f))) {
                HuAudFXPlay(0x328);
                bowserSuitVisStep[i] = 1;
            }
            else if (bowserSuitVisStep[i] && ((t >= 20.0f && t < 38.0f) || t >= 49.0f || t < 13.0f)) {
                bowserSuitVisStep[i] = 0;
            }
        }
    }
}

static void BowserSuitVisualKill(s32 i)
{
    if (bowserSuitVisMdl[i] == -1) {
        return;
    }
    BoardModelHookReset(bowserSuitVisMdl[i]);
    if (bowserSuitVisHead[i] != -1) {
        BoardModelKill(bowserSuitVisHead[i]);
    }
    BoardModelKill(bowserSuitVisMdl[i]);
    bowserSuitVisMdl[i] = bowserSuitVisHead[i] = -1;
    bowserSuitVisIntro[i] = 0;
    BoardModelVisibilitySet(BoardPlayerModelGet(i), 1);
    /* the vanilla suit mutes the hero's own footstep voices (BoardBowserSuitKill) */
    BoardModelVoiceEnableSet(BoardPlayerModelGet(i), 3, 1);
    BoardModelVoiceEnableSet(BoardPlayerModelGet(i), 4, 1);
}

static void BowserSuitHeadHold(s32 i)
{
    if (bowserSuitVisHead[i] != -1 && bowserSuitVisHeadMot[i] >= 0) {
        BoardModelMotionStart(bowserSuitVisHead[i], bowserSuitVisHeadMot[i], 0);
        BoardModelMotionSpeedSet(bowserSuitVisHead[i], 0.0f);
    }
}

/* v17z210: a guest's own head comes through the art redirect now (guests-test22: <guest>art.bin
 * answers bkoopasuit.bin's head model and its two motions for the borrowed character number, with
 * the head's place on the hook inside the files), so guests take the same path as the heroes. */
static void BowserSuitVisualCreate(s32 i)
{
    s32 asyncId, c, m;
    Vec pos;

    asyncId = BoardDataDirReadAsync(DATADIR_BKOOPASUIT);
    BoardDataAsyncWait(asyncId);
    bowserSuitVisMdl[i] = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x18), NULL, 0);
    if (bowserSuitVisMdl[i] == -1) {
        return;
    }
    for (m = 0; m < BOWSER_SUIT_MOT_MAX; m++) {
        bowserSuitVisMot[i][m] = BoardModelMotionCreate(bowserSuitVisMdl[i], bowserSuitVisMotTbl[m]);
    }
    c = GWPlayer[i].character;
    bowserSuitVisHead[i] = -1;
    bowserSuitVisHeadMot[i] = -1;
    if ((bowserSuitVisHead[i] = BoardModelCreate(bowserSuitHeadTbl[(c >= 0 && c < 8) ? c : 0], NULL, 0)) != -1) {
        BoardModelHookSet(bowserSuitVisMdl[i], "itemhook_head", bowserSuitVisHead[i]);
        /* player.c BoardBowserSuitPlayerModelKill: the head sits on the
         * first frame of its roar motion, held still, whatever the suit does */
        bowserSuitVisHeadMot[i] = BoardModelMotionCreate(bowserSuitVisHead[i], bowserSuitHeadMotTbl[(c >= 0 && c < 8) ? c : 0][0]);
        BowserSuitHeadHold(i);
    }
    BoardModelScaleSet(bowserSuitVisMdl[i], 1.0f, 1.0f, 1.0f);
    BoardPlayerPosGet(i, &pos);
    BoardModelPosSetV(bowserSuitVisMdl[i], &pos);
    BoardModelRotYSet(bowserSuitVisMdl[i], BoardPlayerRotYGet(i));
    BowserSuitMotSet(i, BOWSER_SUIT_MOT_WAIT);
    bowserSuitVisStep[i] = 0;
    bowserSuitVisIntro[i] = 0;
    bowserSuitVisLast[i] = pos;
    bowserSuitVisHold[i] = 0;
    BoardModelVisibilitySet(BoardPlayerModelGet(i), 0);
    BoardModelVoiceEnableSet(BoardPlayerModelGet(i), 3, 0);
    BoardModelVoiceEnableSet(BoardPlayerModelGet(i), 4, 0);
    if (bowserSuitVisObj == NULL) {
        bowserSuitVisObj = omAddObjEx(boardObjMan, 0x103, 0, 0, -1, BowserSuitVisualFollow);
    }
}

/* v17z57: the vanilla put-on scene (item.c ExecItemBowser): the suit grows
 * over the hero's head, drops onto them, lands with a thud and the hero's
 * head pops out, the suit does its landing and roar poses with the head's
 * own matching motions, and the hero cheers. Called with the suit's
 * models already made (BowserSuitVisualCreate). */

static void BowserSuitPutOn(s32 i)
{
    s16 suit, head;
    s32 introMot[2] = { -1, -1 };
    s32 headMot[2] = { -1, -1 };
    s32 c, n;
    Vec pos, floor, sc, heroSc, rot;
    f32 vy, s;

    BowserSuitVisualCreate(i); /* leaves the suit's data folder open */
    suit = bowserSuitVisMdl[i];
    head = bowserSuitVisHead[i];
    if (suit == -1) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
        return;
    }
    bowserSuitVisIntro[i] = 1;
    BoardModelVisibilitySet(BoardPlayerModelGet(i), 1); /* the hero stays out until the suit lands */
    introMot[0] = BoardModelMotionCreate(suit, DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1C));
    introMot[1] = BoardModelMotionCreate(suit, DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1D));
    c = GWPlayer[i].character;
    if (c < 0 || c >= 8) {
        c = 0;
    }
    if (head != -1) {
        headMot[0] = bowserSuitVisHeadMot[i];
        if (headMot[0] >= 0) { /* v17z119: a guest's head has none of these (it would bend the wrong bones) */
            headMot[1] = BoardModelMotionCreate(head, bowserSuitHeadMotTbl[c][1]);
        }
        BoardModelVisibilitySet(head, 0);
    }
    HuDataDirClose(DATADIR_BKOOPASUIT);

    /* grow 300 above the hero (item.c ItemShowProc) */
    BoardPlayerPosGet(i, &pos);
    BoardPlayerRotGet(i, &rot);
    BoardPlayerScaleGet(i, &heroSc);
    pos.y += 300.0f;
    BoardModelRotSetV(suit, &rot);
    BoardModelPosSetV(suit, &pos);
    HuAudFXPlay(0x350);
    for (n = 0, s = 0.3f; n < 30; n++) {
        s += 0.023333333f;
        sc.x = sc.y = sc.z = s * heroSc.x;
        BoardModelScaleSetV(suit, &sc);
        HuPrcVSleep();
    }
    sc.x = sc.y = sc.z = heroSc.x;
    BoardModelScaleSetV(suit, &sc);

    /* drop onto the hero, squashing them as it comes down */
    HuAudFXPlay(0x325);
    BoardSpacePosGet(0, GWPlayer[i].space_curr, &floor);
    BoardModelPosGet(suit, &pos);
    vy = -4.0f;
    for (n = 0; n < 120; n++) {
        Vec squash;

        pos.y += vy;
        if (pos.y <= floor.y) {
            break;
        }
        if (pos.y <= floor.y + 100.0f) {
            squash = heroSc;
            squash.y = heroSc.y * (pos.y - floor.y) / 100.0f;
            BoardPlayerScaleSetV(i, &squash);
        }
        BoardModelPosSetV(suit, &pos);
        vy *= 1.09f;
        HuPrcVSleep();
    }
    pos.y = floor.y;
    BoardModelPosSetV(suit, &pos);
    BoardModelVisibilitySet(BoardPlayerModelGet(i), 0);
    BoardPlayerScaleSetV(i, &heroSc); /* the suit copies this size from now on */
    omVibrate(i, 12, 4, 2);
    HuAudFXPlay(0x326);

    /* landing pose, then the roar, the head doing the same */
    if (head != -1) {
        BoardModelVisibilitySet(head, 1);
    }
    if (introMot[1] >= 0) {
        BoardModelMotionShiftSet(suit, introMot[1], 0.0f, 5.0f, HU3D_MOTATTR_NONE);
        if (head != -1 && headMot[1] >= 0) {
            BoardModelMotionShiftSet(head, headMot[1], 0.0f, 5.0f, HU3D_MOTATTR_NONE);
        }
        for (n = 0; n < 180 && !BoardModelMotionEndCheck(suit); n++) {
            HuPrcVSleep();
        }
    }
    if (introMot[0] >= 0) {
        BoardModelMotionShiftSet(suit, introMot[0], 0.0f, 5.0f, HU3D_MOTATTR_NONE);
        if (head != -1 && headMot[0] >= 0) {
            BoardModelMotionShiftSet(head, headMot[0], 0.0f, 5.0f, HU3D_MOTATTR_NONE);
        }
    }
    HuPrcSleep(40);
    PlayerFXPlay(i, 0x129);
    omVibrate(i, 12, 4, 2);
    HuPrcSleep(60);

    /* back to the suit's own idle; the head holds its pose like the vanilla
     * suit's (BoardBowserSuitPlayerModelKill) */
    BowserSuitHeadHold(i);
    BoardPlayerPosGet(i, &pos);
    bowserSuitVisLast[i] = pos;
    bowserSuitVisHold[i] = 0;
    BowserSuitMotSet(i, BOWSER_SUIT_MOT_WAIT);
    bowserSuitVisIntro[i] = 0;
}

/* Make the suits on the board match suitTurns. */
static void BowserSuitVisualSync(void)
{
    s32 i, made = 0;

    if (!bowserModeWork.active || bbs == NULL) {
        return;
    }
    if (bowserSuitVisObj == NULL) {
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            bowserSuitVisMdl[i] = bowserSuitVisHead[i] = -1; /* left over from an earlier board */
        }
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (bbs->suitTurns[i] > 0 && bowserSuitVisMdl[i] == -1) {
            BowserSuitVisualCreate(i);
            made = 1;
        }
        else if (bbs->suitTurns[i] <= 0 && bowserSuitVisMdl[i] != -1) {
            BowserSuitVisualKill(i);
        }
    }
    if (made) {
        HuDataDirClose(DATADIR_BKOOPASUIT);
    }
}

/* v17z27 (Kyle: the game crashed when a hero in the Bowser Suit went into
 * the lottery building). The shop, the lottery and Boo's house each load
 * their own big scene on the board, and the suited hero's two extra models
 * (suit body and head) were still in the board's memory and kept forcing the
 * hero's own model hidden while the event moved it around. The suits come
 * off for the event (only the look: suitTurns stays) and go back on after. */
/* v17z57: roll.c puts the dice block higher over a suited hero, like the
 * vanilla suit, so the suit's jump hits it instead of growing through it */
s32 BowserModeSuitWorn(s32 player)
{
    if (!bowserModeWork.active || bbs == NULL || player < 0 || player >= BOWSER_HERO_MAX) {
        return 0;
    }
    return bowserSuitVisMdl[player] != -1;
}

void BowserModeSuitHide(s32 hide)
{
    s32 i;

    if (!bowserModeWork.active || bbs == NULL) {
        return;
    }
    if (hide) {
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            BowserSuitVisualKill(i);
        }
    }
    else {
        BowserSuitVisualSync();
    }
}

void BowserModeSuitActivate(s32 player)
{
    if (!bowserModeWork.active || player < 0 || player >= BOWSER_HERO_MAX) {
        return;
    }
    if (bbs->suitTurns[player] > 0) {
        /* ui.c already took the item out of the slot; hand it back */
        BoardPlayerItemAdd(player, BOARD_ITEM_BOWSER_SUIT);
        BowserMsg("Already wearing a Bowser Suit!\nYou keep this one for later.", 90);
        return;
    }
    bbs->suitTurns[player] = 2;
    BowserItemShow(player, BOARD_ITEM_BOWSER_SUIT);
    if (bowserSuitVisMdl[player] == -1) {
        BowserSuitPutOn(player); /* v17z57: the vanilla suit's put-on scene */
    }
    BowserSuitVisualSync();
    BowserMsg("Bowser Suit on!\nNo traps or tolls this turn and the next.", 90);
    BoardPlayerIdleSet(player);
}

/* QA3: the rest of the party's board state, behind the first 8 bytes. A build with another list of games
 * has other bags: they start over then. */
typedef struct {
    u8 size;         /* sizeof(BowserBoardSave), 0 = not there */
    u8 roundCount;   /* BOWSER_BAG_COUNT of the build that saved */
    u8 battleCount;  /* BOWSER_MP7_BATTLE_COUNT */
    u8 penaltyMask;
    u8 doomPenalty;
    u8 streak;       /* bit i = hero i won the last minigame */
    u8 vendorRound;
    u8 goalRound;
    u8 endTurn;
    u8 pad;
    s16 luckySpace[BOWSER_LUCKY_MAX];
    s16 vendorSpace;
    s16 mgNextNo;
    s16 mgLast[2];
    u8 roundBag[BOWSER_BAG_BYTES];
    u8 battleBag[BOWSER_BATTLE_BAG_BYTES];
} BowserBoardSave;

typedef char bowserBoardSaveCheck[(4 + 0xA0 + 8 + sizeof(BowserBoardSave) + 2 <= BOWSER_SAVE_SIZE
    && BOWSER_MP7_BATTLE_COUNT <= BOWSER_BATTLE_BAG_BYTES * 8) ? 1 : -1];

void BowserModeBoardSaveExtra(u8 *dst)
{
    BowserModeWork *work = &bowserModeWork;
    BowserBoardSave save;
    s32 i;

    if (bbs == NULL) {
        return;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        dst[i] = (u8)bbs->suitTurns[i];
    }
    dst[4] = (u8)(bbs->battleHero + 1);
    /* bit 0 = bossTriggered (0 or 1); bit 1 = the bag's seventh bit (Camp Ukiki), which byte 7 has no room for */
    dst[5] = (u8)((bbs->bossTriggered ? 1 : 0) | (((bbs->battleBag >> 6) & 1) << 1));
    /* v17z22: 6 battles now. Byte 7 = bag (6 bits) + low 2 bits of
     * battleLast + 1, bit 7 of byte 6 = its third bit (hopTurn is a turn
     * number, under 128). */
    dst[6] = (u8)((bbs->hopTurn & 0x7F) | ((((bbs->battleLast + 1) >> 2) & 1) << 7)); /* v17z9 */
    dst[7] = (u8)((bbs->battleBag & 0x3F) | (((bbs->battleLast + 1) & 3) << 6)); /* v17z12 */

    memset(&save, 0, sizeof(save));
    save.size = sizeof(save);
    save.roundCount = (u8)BOWSER_BAG_COUNT;
    save.battleCount = (u8)BOWSER_MP7_BATTLE_COUNT;
    save.penaltyMask = (u8)bbs->penaltyMask;
    save.doomPenalty = (u8)bbs->doomPenalty;
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (bbs->streak[i] > 0) {
            save.streak |= 1 << i;
        }
    }
    save.vendorRound = (u8)bbs->vendorRound;
    save.goalRound = (u8)bbs->goalRound;
    save.endTurn = (u8)bbs->endTurn;
    for (i = 0; i < BOWSER_LUCKY_MAX; i++) {
        save.luckySpace[i] = (s16)bbs->luckySpace[i];
    }
    save.vendorSpace = (s16)bbs->vendorSpace;
    save.mgNextNo = (s16)work->mg_next_no;
    save.mgLast[0] = (s16)work->mg_last[0];
    save.mgLast[1] = (s16)work->mg_last[1];
    memcpy(save.roundBag, bowserRoundBag, sizeof(save.roundBag));
    for (i = 0; i < BOWSER_MP7_BATTLE_COUNT; i++) {
        if (bowserMp7BattleBag[i]) {
            save.battleBag[i >> 3] |= 1 << (i & 7);
        }
    }
    memcpy(dst + 8, &save, sizeof(save));
}

/* After BowserModeBoardReset: everything the save does not hold is as in a new party. */
void BowserModeBoardLoadExtra(const u8 *src)
{
    BowserModeWork *work = &bowserModeWork;
    BowserBoardSave save;
    s32 i;

    if (bbs == NULL) {
        return;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        bbs->suitTurns[i] = src[i] <= 2 ? src[i] : 0;
    }
    bbs->battleHero = src[4] <= BOWSER_HERO_MAX ? (s32)src[4] - 1 : -1;
    bbs->bossTriggered = src[5] & 1;
    bbs->hopTurn = src[6] & 0x7F; /* v17z9 */
    bbs->battleBag = (src[7] & 0x3F) | (((src[5] >> 1) & 1) << 6); /* v17z12, v17z22, Camp Ukiki */
    bbs->battleLast = (s32)(((src[7] >> 6) & 3) | ((src[6] >> 7) << 2)) - 1;
    if (bbs->battleLast >= BOWSER_BATTLE_COUNT) {
        bbs->battleLast = -1;
    }
    memcpy(&save, src + 8, sizeof(save));
    if (save.size != sizeof(save)) {
        return;
    }
    bbs->penaltyMask = save.penaltyMask & ((1 << BOWSER_HERO_MAX) - 1);
    bbs->doomPenalty = save.doomPenalty;
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        bbs->streak[i] = (save.streak >> i) & 1;
    }
    bbs->vendorRound = save.vendorRound;
    bbs->goalRound = save.goalRound;
    bbs->endTurn = save.endTurn;
    for (i = 0; i < BOWSER_LUCKY_MAX; i++) {
        bbs->luckySpace[i] = save.luckySpace[i];
    }
    bbs->vendorSpace = save.vendorSpace;
    work->mg_next_no = save.mgNextNo;
    if (save.roundCount == (u8)BOWSER_BAG_COUNT) {
        work->mg_last[0] = save.mgLast[0];
        work->mg_last[1] = save.mgLast[1];
        memcpy(bowserRoundBag, save.roundBag, sizeof(save.roundBag));
    }
    if (save.battleCount == (u8)BOWSER_MP7_BATTLE_COUNT) {
        for (i = 0; i < BOWSER_MP7_BATTLE_COUNT; i++) {
            bowserMp7BattleBag[i] = (save.battleBag[i >> 3] >> (i & 7)) & 1;
        }
    }
}

void BowserModeHeroPass(s32 player, s32 space)
{
    BowserModeWork *work = &bowserModeWork;
    s32 got;
    char buf[48];

    if (!work->active || player < 0 || player >= BOWSER_HERO_MAX || space != work->thwomp_space || space == 0) {
        return;
    }
    BoardPlayerIdleSet(player); /* v17z16: stand still for the toll */
    if (bbs->suitTurns[player] > 0) {
        BowserMsg("The Bowser Suit scared the Koopa Kid.\nNo toll!", 60);
        BowserModeSync();
        return;
    }
    ThwompStomp();
    HuAudFXPlay(BOWSER_SE_KID_LAUGH); /* the toll is the Koopa Kid's */
    got = BowserTakeCoins(player, BOWSER_THWOMP_TOLL);
    BowserModeBPAdd(got);
    BowserModeEventSet(BOWSER_EVT_THWOMP_TOLL, player);
    if (got > 0) {
        sprintf(buf, "The Koopa Kid takes a toll:\n%d coin%s!", got, got == 1 ? "" : "s");
        BowserMsg(buf, 90);
    }
    else {
        BowserMsg("The Koopa Kid wants a toll,\nbut there are no coins to take.", 90);
    }
    ThwompIdle();
    BowserModeSync();
}

/* Bowser's Gift replaces the normal Bowser space event in Bowser Mode. */
s32 BowserModeBowserSpace(s32 player, s32 space)
{
    BowserModeWork *work = &bowserModeWork;
    s32 cmd;
    s32 effect;
    s32 old;
    Vec pos;

    if (!work->active || player < 0 || player >= BOWSER_HERO_MAX) {
        return 0;
    }
    work->gift_hero = player;
    /* v17e: Bowser picks one of 6 presents. The Doom minigames moved to
     * the round-end rotation (Kyle). */
    strncpy(bbs->msgBuf, "Bowser is deciding your fate...", sizeof(bbs->msgBuf));
    BowserWinOpen();
    work->choice_count = BOWSER_GIFT_COUNT;
    cmd = BowserWaitCmd(BOWSER_PHASE_DOOM_PICK, BOWSER_CMD_CHOOSE, BOWSER_WAIT_DOOM);
    BowserWinClose();
    if (cmd == BOWSER_CMD_CHOOSE && bowserCmdArg0 < work->choice_count) {
        effect = bowserCmdArg0;
    }
    else {
        effect = BoardRandMod(work->choice_count);
    }
    work->choice_count = 0;
    if (effect < 0 || effect >= BOWSER_GIFT_COUNT) {
        effect = BOWSER_GIFT_COINS;
    }
    if (effect == BOWSER_GIFT_HOME && BowserHomeSpace() == space) {
        effect = BOWSER_GIFT_COINS; /* already on the start space */
    }
    /* v15: cut to Bowser cooking up the gift, then back to the hero */
    BoardCameraMoveSet(1);
    BowserCamera(21);
    BowserAct(BOWSER_MOT_SCHEME, 857, 90);
    BoardCameraViewSet(1);
    BoardCameraMotionWait();
    if (effect == BOWSER_GIFT_ITEM && !BowserTakeItem(player)) {
        effect = BOWSER_GIFT_COINS; /* nothing to destroy */
    }
    else if (effect == BOWSER_GIFT_ITEM) {
        BowserMsg("Bowser destroyed one of your items!", 120);
    }
    if (effect == BOWSER_GIFT_SWAP && work->space > 0 && work->space != space) {
        old = GWPlayer[player].space_curr;
        BoardSpacePosGet(0, work->space, &pos);
        BoardPlayerPosSetV(player, &pos);
        GWPlayer[player].space_curr = work->space;
        if (GWBoardCustomIsPic()) {
            /* QA6: where a path leads there depends on where you come from, so they swap that too */
            s32 back = Mp3NavBackGet(player);

            Mp3NavBackSet(player, (bowserLastSpace == work->space) ? bowserLastBack : 0);
            bowserLastSpace = old;
            bowserLastBack = back;
        }
        work->space = old;
        BowserPiecePlace(old);
        BowserMsg("Bowser swapped places with you!", 120);
    }
    else if (effect == BOWSER_GIFT_HOME) {
        BowserMsg("Bowser sends you back to the start!", 90);
        BattleSendHome(player);
    }
    else if (effect == BOWSER_GIFT_TAX) {
        s32 i, got = 0;
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            got += BowserTakeCoins(i, BOWSER_GIFT_TAX_AMOUNT);
        }
        BowserModeBPAdd(got);
        BowserMsg("Bowser Tax!\nEvery hero pays Bowser up to 5 coins.", 120);
    }
    else if (effect == BOWSER_GIFT_CHARGE) {
        BowserModeBPAdd(BOWSER_GIFT_CHARGE_BP);
        BowserMsg("Bowser charges up!\nHe gets 8 extra Bowser Points.", 120);
    }
    else if (effect != BOWSER_GIFT_ITEM) {
        s32 got = BowserTakeCoins(player, BOWSER_GIFT_COIN_AMOUNT);
        char buf[48];

        BowserModeBPAdd(got);
        if (got > 0) {
            sprintf(buf, "Bowser took %d coin%s!", got, got == 1 ? "" : "s");
            BowserMsg(buf, 120);
        }
        else {
            BowserMsg("Bowser wanted coins,\nbut there were none to take.", 120);
        }
    }
    GWPlayer[player].color = 2; /* same marker the normal Bowser event leaves */
    BowserModeEventSet(BOWSER_EVT_GIFT, player);
    work->phase = work->winner ? BOWSER_PHASE_GAME_OVER : BOWSER_PHASE_IDLE;
    BowserModeSync();
    return 1;
}

void BowserModeVaultKey(s32 player)
{
    BowserModeWork *work = &bowserModeWork;
    if (!work->active || player < 0 || player >= BOWSER_HERO_MAX || work->vault_stars == 0) {
        return;
    }
    {
        s32 chance = BOWSER_VAULT_KEY_CHANCE;
        if (bbs->suitTurns[player] > 0) {
            chance = chance * 2;
        }
        if (BoardRandMod(100) >= chance) {
            return;
        }
    }
    work->vault_stars--;
    OSReport("bowser mode: a Vault Key freed a Star, %d left in the vault\n", work->vault_stars);
    BoardPlayerStarsAdd(player, 1);
    BowserModeEventSet(BOWSER_EVT_VAULT_KEY, player);
    BowserMsg("A Vault Key!\nOne stolen Star returns to the team.", 150);
    BowserModeSync();
}

/* ---- v17z90: Boo steals from Bowser's vault ----------------------------
 * Kyle: "the steal star option from Boo's crystal ball should be able to
 * steal stars from Bowser if Bowser has stolen stars". While the vault holds
 * a star, Boo's star steal (his house and the Boo Crystal Ball item, both
 * through boo.c) goes for the vault instead of a team mate. The 50 coins are
 * paid as always; the hero gets the star from the game's own code. */
s32 BowserModeBooVault(void)
{
    if (!bowserModeWork.active || !bbs) {
        return 0;
    }
    return bowserModeWork.vault_stars;
}

/* item.c ExecItemBooBall adds up the other heroes' stars to decide whether
 * "steal a star" can be picked; the stars in the vault count too. */
s32 BowserHook_BooStars(s32 player)
{
    return GWStarsGet(player) + BowserModeBooVault();
}

s32 BowserModeBooVaultView(Vec *at)
{
    if (!bowserModeWork.active || !bbs || bbs->pieceMdl == -1 || !BoardModelVisibilityGet(bbs->pieceMdl)) {
        return 0;
    }
    BoardModelCameraSet(bbs->pieceMdl, 1); /* the crystal ball's camera; boo.c puts every model back after */
    BoardModelPosGet(bbs->pieceMdl, at);
    return 1;
}

void BowserModeBooVaultTake(void)
{
    BowserModeWork *work = &bowserModeWork;

    if (!work->active || !bbs || work->vault_stars == 0) {
        return;
    }
    HuAudFXPlay(0x4C);
    HuPrcSleep(40);
    BowserAct(BOWSER_MOT_FIRE, BOWSER_SE_UPSET, 90);
    HuAudFXPlay(0x361); /* the star coming loose, as when Boo robs a hero */
    work->vault_stars--;
    OSReport("bowser mode: Boo took a Star from the vault, %d left\n", work->vault_stars);
    BowserMsg("Boo stole a Star back\nfrom Bowser!", 120);
    BowserModeSync();
}

/* QA6: the Boos of the Mario Party 1, 2 and 3 boards (and of their items) have no crystal ball: the board camera
 * goes to Bowser and back to the hero, who gets the Star from the caller. */
void BowserModeBooVaultSteal(s32 player)
{
    if (BowserModeBooVault() <= 0) {
        return;
    }
    BoardCameraMoveSet(1);
    BowserCamera(21);
    BowserModeBooVaultTake();
    BoardCameraViewSet(1);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

s32 BowserModeStarPrice(void)
{
    return bowserModeWork.active ? bowserModeWork.star_price : BOWSER_STAR_PRICE;
}

void BowserModeStarBought(void)
{
    if (bowserModeWork.active) {
        bowserModeWork.star_price = BOWSER_STAR_PRICE; /* Star Tax ends */
    }
}

/* ---- v17z96: Bowser himself in the story 1v1 games --------------------------
 * (Kyle: "Bowser should also be added into all the story mode 1v1 games he
 * plays. Find him appropriate animations for the games.")
 *
 * A Bowser battle borrows the story duels, and until now Bowser played them
 * as the game's own opponent: the Koopa Kid, Shy Guy, Boo, Goomba or Koopa.
 * Each game is written around that opponent (his files, his moves, checks of
 * "has his move ended"), so he is not taken out. He stays, hidden, and goes
 * on doing everything the game asks of him. The volleyball Bowser (m433 file
 * 97, the one with the most moves) is drawn where he stands, turned and
 * sized like him, shown and hidden with him. The game tells this code which
 * of its moves the opponent starts (BowserModeDuelCoverMove), and a small
 * table per game says which of Bowser's moves that is.
 *
 * The opponent is hidden with the engine's "drawn by my parent" mark
 * (HU3D_ATTR_HOOK): his moves and his bones are still worked out, so
 * anything the game reads from him stays right, but he and his shadow are
 * not drawn. The game's own show/hide flag is left alone, so it can be
 * copied to Bowser. */
#define BOWSER_COVER_SLOT_MAX 16

static const s32 bowserCoverFile[BOWSER_COVER_KIND_MAX] = {
    DATA_MAKE_NUM(DATADIR_M433, 0x67),       /* IDLE */
    DATA_MAKE_NUM(DATADIR_M433, 0x6D),       /* WALK */
    DATA_MAKE_NUM(DATADIR_M433, 0x73),       /* RUN */
    DATA_MAKE_NUM(DATADIR_M433, 0xAF),       /* JUMP: the spike jump, off the ground from frame 22 */
    DATA_MAKE_NUM(DATADIR_M433, 0x97),       /* SWING: the spike hit */
    DATA_MAKE_NUM(DATADIR_M433, 0x85),       /* DIG: both arms low in front */
    DATA_MAKE_NUM(DATADIR_M433, 0x8B),       /* DIVE */
    DATA_MAKE_NUM(DATADIR_M433, 0xA9),       /* SET: both hands up by frame 24 */
    DATA_MAKE_NUM(DATADIR_M433, 0xB5),       /* CHEER: point won */
    DATA_MAKE_NUM(DATADIR_M433, 0xC1),       /* UPSET: point lost */
    DATA_MAKE_NUM(DATADIR_M433, 0xBB),       /* WIN: match won */
    DATA_MAKE_NUM(DATADIR_M433, 0xC7),       /* LOSE: match lost */
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1E), /* FLAT: the Suit's flatten (rears up 65-75, tips 85-105, flat at 117, up again by 214) */
};

static struct {
    s16 on;
    s16 mdl;   /* Bowser */
    s16 rival; /* the game's own opponent, hidden */
    s16 num;
    s16 slot; /* the game's move he is doing, -1 none yet */
    s16 mot[BOWSER_COVER_KIND_MAX];
    BowserCoverMove map[BOWSER_COVER_SLOT_MAX];
    s16 item;  /* a model carried in his right hand each frame, -1 none */
    float scale;
    float ofsY;
    float itemScale;
    HSFDATA *rivalHsf; /* to notice that the game has removed its opponent */
    HUPROCESS *proc;
} bowserCover;

/* 1 while a Bowser battle's 1v1 game is running */
s32 BowserModeDuelBowser(void)
{
    return (bowserModeWork.active && bbs && bbs->battleState == BOWSER_BATTLE_LAUNCHED) ? 1 : 0;
}

/* Bowser's model in the duel, or -1: for things the game puts in the
 * opponent's hand */
s16 BowserModeDuelCoverModel(void)
{
    return bowserCover.on ? bowserCover.mdl : -1;
}

/* every frame, after the game has moved its opponent */
static void BowserCoverSync(void)
{
    HU3DMODEL *r;
    HU3DMODEL *b;

    if (!bowserCover.on) {
        return;
    }
    r = &Hu3DData[bowserCover.rival];
    b = &Hu3DData[bowserCover.mdl];
    if (b->hsf == NULL) {
        bowserCover.on = 0;
        return;
    }
    if (r->hsf == NULL || r->hsf != bowserCover.rivalHsf) {
        /* the game has removed its opponent (it is closing down) */
        b->attr |= HU3D_ATTR_DISPOFF;
        bowserCover.on = 0;
        return;
    }
    r->attr |= HU3D_ATTR_HOOK;
    if (r->attr & HU3D_ATTR_DISPOFF) {
        b->attr |= HU3D_ATTR_DISPOFF;
    }
    else {
        b->attr &= ~HU3D_ATTR_DISPOFF;
    }
    if ((r->attr & HU3D_ATTR_SHADOW) && !(b->attr & HU3D_ATTR_SHADOW)) {
        Hu3DModelShadowSet(bowserCover.mdl);
    }
    if (b->layerNo != r->layerNo) {
        Hu3DModelLayerSet(bowserCover.mdl, r->layerNo);
    }
    b->cameraBit = r->cameraBit;
    b->ambR = r->ambR;
    b->ambG = r->ambG;
    b->ambB = r->ambB;
    b->pos = r->pos;
    b->pos.y += bowserCover.ofsY;
    b->rot = r->rot;
    b->scale.x = r->scale.x * bowserCover.scale;
    b->scale.y = r->scale.y * bowserCover.scale;
    b->scale.z = r->scale.z * bowserCover.scale;
    if (bowserCover.item != -1) {
        HU3DMODEL *it = &Hu3DData[bowserCover.item];
        Mtx hand;
        Mtx size;

        if (it->hsf == NULL) {
            bowserCover.item = -1;
            return;
        }
        /* where his right hand was drawn last (his pose of the frame before) */
        Hu3DModelObjMtxGet(bowserCover.mdl, "itemhook_R", hand);
        PSMTXScale(size, bowserCover.itemScale, bowserCover.itemScale, bowserCover.itemScale);
        PSMTXConcat(hand, size, it->mtx);
        it->pos.x = it->pos.y = it->pos.z = 0.0f;
        it->rot.x = it->rot.y = it->rot.z = 0.0f;
        it->scale.x = it->scale.y = it->scale.z = 1.0f;
    }
}

static void BowserCoverMain(void)
{
    while (1) {
        BowserCoverSync();
        HuPrcVSleep();
    }
}

static void BowserCoverEnd(void)
{
    bowserCover.on = 0;
    bowserCover.mdl = -1;
    bowserCover.proc = NULL;
}

static s16 BowserCoverMotRead(s32 kind)
{
    void *data = HuDataReadNumHeapShortForce(bowserCoverFile[kind], HU_MEMNUM_OVL, HEAP_MODEL);
    s16 id;

    if (data == NULL) {
        return -1;
    }
    id = Hu3DJointMotion(bowserCover.mdl, data);
    if (id != -1 && kind == BOWSER_COVER_FLAT) {
        /* a motion made for the Suit's model: only its joint tracks fit
         * this one (the bones have the same names); a material or texture
         * track would index the wrong model (as board/model.c does it) */
        HSFMOTION *mot = Hu3DMotion[id].hsf->motion;
        HSFTRACK *track = mot->track;
        s32 i;

        for (i = 0; i < mot->numTracks; i++, track++) {
            if (track->type != HSF_TRACK_TRANSFORM) {
                track->type = 0;
            }
        }
    }
    return id;
}

/* The game's opponent `rivalMdl` has just been made. In a Bowser battle he
 * is hidden from here on and Bowser stands in for him. map[slot] is
 * Bowser's move for the game's move number `slot` (the game's own numbers,
 * handed to BowserModeDuelCoverMove). scale is Bowser's size next to the
 * opponent's own (Bowser is 274 tall at 1, a hero about 170), ofsY lifts
 * or lowers him against the opponent's spot. Returns 1 if Bowser is in.
 * Outside a Bowser battle nothing happens. */
s32 BowserModeDuelCover(s16 rivalMdl, const BowserCoverMove *map, s32 num, float scale, float ofsY)
{
    void *data;
    s32 i;
    s32 kind;

    if (bowserCover.on || !BowserModeDuelBowser()) {
        return 0;
    }
    if (rivalMdl < 0 || Hu3DData[rivalMdl].hsf == NULL || map == NULL || num <= 0) {
        return 0;
    }
    if (num > BOWSER_COVER_SLOT_MAX) {
        num = BOWSER_COVER_SLOT_MAX;
    }
    /* his files are read one by one: the whole volleyball folder would
     * not fit in the game's disc memory (OSPanic dvd.c:75, v17z45) */
    data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_M433, 97), HU_MEMNUM_OVL, HEAP_MODEL);
    if (data == NULL) {
        return 0;
    }
    bowserCover.mdl = Hu3DModelCreate(data);
    if (bowserCover.mdl == -1) {
        return 0;
    }
    for (i = 0; i < BOWSER_COVER_KIND_MAX; i++) {
        bowserCover.mot[i] = -1;
    }
    bowserCover.mot[BOWSER_COVER_IDLE] = BowserCoverMotRead(BOWSER_COVER_IDLE);
    if (bowserCover.mot[BOWSER_COVER_IDLE] == -1) {
        /* no idle: leave him out, the game's own opponent plays on */
        Hu3DModelAttrSet(bowserCover.mdl, HU3D_ATTR_DISPOFF);
        bowserCover.mdl = -1;
        return 0;
    }
    for (i = 0; i < num; i++) {
        bowserCover.map[i] = map[i];
        kind = map[i].kind;
        if (kind < BOWSER_COVER_KIND_MAX && bowserCover.mot[kind] == -1) {
            bowserCover.mot[kind] = BowserCoverMotRead(kind);
        }
    }
    bowserCover.num = num;
    bowserCover.rival = rivalMdl;
    bowserCover.rivalHsf = Hu3DData[rivalMdl].hsf;
    bowserCover.scale = scale;
    bowserCover.ofsY = ofsY;
    bowserCover.slot = -1;
    bowserCover.item = -1;
    Hu3DMotionSet(bowserCover.mdl, bowserCover.mot[BOWSER_COVER_IDLE]);
    Hu3DModelAttrSet(bowserCover.mdl, HU3D_MOTATTR_LOOP);
    bowserCover.on = 1;
    BowserCoverSync();
    /* priority 2: after everything of the game's, so he never trails a
     * frame behind the hidden opponent. It ends with the game. */
    bowserCover.proc = HuPrcChildCreate(BowserCoverMain, 2, 0x3000, 0, omwatchproc);
    if (bowserCover.proc != NULL) {
        HuPrcDestructorSet2(bowserCover.proc, BowserCoverEnd);
    }
    return 1;
}

/* the opponent starts the game's move `slot` */
void BowserModeDuelCoverMove(s32 slot)
{
    const BowserCoverMove *m;
    s16 mot;
    float speed;

    if (!bowserCover.on || slot < 0 || slot >= bowserCover.num) {
        return;
    }
    m = &bowserCover.map[slot];
    if (m->kind >= BOWSER_COVER_KIND_MAX) {
        return; /* BOWSER_COVER_KEEP: he goes on with what he is doing */
    }
    if (slot == bowserCover.slot && (m->flag & BOWSER_COVER_LOOP)) {
        return; /* already walking, running, standing */
    }
    mot = bowserCover.mot[m->kind];
    if (mot == -1) {
        mot = bowserCover.mot[BOWSER_COVER_IDLE];
    }
    bowserCover.slot = slot;
    Hu3DMotionShiftSet(bowserCover.mdl, mot, m->start, 8.0f, (m->flag & BOWSER_COVER_LOOP) ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
    /* a held frame is speed 0, never the pause flag: a paused model's
     * skin is not worked out again */
    speed = (m->flag & BOWSER_COVER_HOLD) ? 0.0f : ((m->speed != 0) ? 0.1f * m->speed : 1.0f);
    Hu3DMotionShiftSpeedSet(bowserCover.mdl, speed);
    if (m->kind == BOWSER_COVER_WIN) {
        HuAudFXPlay(BOWSER_SE_LAUGH);
    }
    else if (m->kind == BOWSER_COVER_LOSE) {
        HuAudFXPlay(BOWSER_SE_UPSET);
    }
}

/* Something the game puts in its opponent's hand (he is not drawn, so it
 * would not be either) goes into Bowser's right hand, at its own size.
 * Returns 0 if Bowser is not in or has no such hand point: the game then
 * hooks it as it always did. */
s32 BowserModeDuelCoverHold(s16 itemMdl)
{
    float k;

    if (!bowserCover.on || itemMdl < 0 || Hu3DData[itemMdl].hsf == NULL) {
        return 0;
    }
    if (Hu3DModelObjPtrGet(bowserCover.mdl, "itemhook_R") == NULL) {
        return 0;
    }
    k = (bowserCover.scale > 0.01f) ? (1.0f / bowserCover.scale) : 1.0f;
    Hu3DModelHookSet(bowserCover.mdl, "itemhook_R", itemMdl);
    if (Hu3DData[itemMdl].attr & HU3D_ATTR_HOOK) {
        /* the engine draws it with his hand from now on */
        Hu3DModelScaleSet(itemMdl, k, k, k);
        return 1;
    }
    /* his hand point cannot take a hook (only drawn parts can): the
     * item is set onto the hand every frame instead */
    bowserCover.item = itemMdl;
    bowserCover.itemScale = k;
    return 1;
}

/* the game sets the frame of his move by hand (a lever, a lean) */
void BowserModeDuelCoverFrame(float time)
{
    HU3DMODEL *b;
    HU3DMOTWORK *work;

    if (!bowserCover.on) {
        return;
    }
    b = &Hu3DData[bowserCover.mdl];
    work = (b->motIdShift != -1) ? &b->motShiftWork : &b->motWork;
    if (time < 0.0f) {
        time = 0.0f;
    }
    if (time > work->end) {
        time = work->end;
    }
    work->time = time;
    work->speed = 0.0f;
}

/* ---- minigames ------------------------------------------------------------ */

s32 BowserModeMGSetup(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 which;
    s32 i;

    if (!work->active) {
        return -1;
    }
    if (bbs->battleHero >= 0) {
        s32 hero = bbs->battleHero;
        s32 mp7 = BowserMp7BattlePick(); /* MP7 port: row of bowserMp7Battles, or -1 */
        s32 mp7Solo = (mp7 >= 0 && !bowserMp7Battles[mp7].duel);
        s32 pick = (mp7 >= 0) ? 0 : BowserBattlePick();
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            bbs->battleCfgBackup[i][0] = GWPlayerCfg[i].character;
            bbs->battleCfgBackup[i][1] = GWPlayerCfg[i].pad_idx;
            bbs->battleCfgBackup[i][2] = GWPlayerCfg[i].group;
            bbs->battleCfgBackup[i][3] = GWPlayerCfg[i].iscom;
            bbs->battleCfgBackup[i][4] = GWPlayerCfg[i].diff;
        }
        GWPlayerCfg[0].character = bbs->battleCfgBackup[hero][0];
        GWPlayerCfg[0].pad_idx = bbs->battleCfgBackup[hero][1];
        GWPlayerCfg[0].group = 0;
        /* v13: keep the caught hero's own COM/human setting. v12 forced 0
         * (human), so a caught COM hero became a "human" on a port with no
         * controller and the duel waited for its input forever. */
        GWPlayerCfg[0].iscom = bbs->battleCfgBackup[hero][3];
        GWPlayerCfg[0].diff = bbs->battleCfgBackup[hero][4];
        GWPlayerCfg[1].character = bowserBattleRival[pick];
        GWPlayerCfg[1].diff = 2; /* hard COM */
        for (i = 1; i < BOWSER_HERO_MAX; i++) {
            /* same as story mode: everyone but the hero is a COM on team 1 */
            GWPlayerCfg[i].iscom = 1;
            GWPlayerCfg[i].group = 1;
        }
        if (mp7 >= 0) {
            BowserMp7BattleCfgSet(mp7, hero); /* MP7 games want four different normal characters */
        }
        {
            /* v14: Bowser plays the Koopa Kid himself on his own port. The
             * duel's text boxes only answer cfg[0]'s port (m445
             * HuWinDisablePlayerSet), so a caught COM hero hands that port
             * to Bowser, or to a human hero if Bowser has no port yet;
             * v13 left it on the COM's empty port: the soft lock. */
            s32 port = BowserModePadPort();
            s32 synced = BowserModePadSynced();
            /* v17z41 (Kyle: Bowser could not play the Boo and Koopa duels):
             * the port was lent only if the app's controller data happened
             * to be arriving at this exact moment. When it wasn't (Firefox
             * behind Dolphin, the bridge between reads), the Koopa Kid's
             * side stayed a COM for the whole duel. Now the v17z40 rule
             * decides: a controller synced to the app = Bowser plays. */
            /* v17z48 (audit): synced only, as in BowserModeLendPort: fresh
             * pad data alone lent the port with nobody holding the controller */
            /* QA4: the port is lent whether or not a controller is synced
             * now, so one that syncs in the middle of the duel is heard;
             * synced or not only decides who starts. */
            if (port < 0 && !mp7Solo) {
                /* v15: Bowser has no port of his own. Lend him one for the
                 * duel: not the caught hero's, and a COM's if there is one,
                 * so no human hero's controller is taken over. */
                s32 p, best = -1;
                for (p = 0; p < 4; p++) {
                    if (!GWPlayerCfg[0].iscom && p == GWPlayerCfg[0].pad_idx) {
                        continue;
                    }
                    if (best < 0) {
                        best = p;
                    }
                    if (!(work->human_ports & (1 << p))) {
                        best = p;
                        break;
                    }
                }
                if (best >= 0) {
                    work->inject_port = best + 1;
                    port = best;
                }
            }
            if (port >= 0 && !mp7Solo) { /* an MP7 solo game has no second player: Bowser runs the game */
                GWPlayerCfg[1].iscom = !synced;
                GWPlayerCfg[1].pad_idx = port;
            }
            if (!synced) {
                port = -1; /* nobody there to answer the text for a COM hero */
            }
            if (GWPlayerCfg[0].iscom) {
                if (port < 0) {
                    for (i = 0; i < BOWSER_HERO_MAX; i++) {
                        if (!bbs->battleCfgBackup[i][3]) {
                            port = bbs->battleCfgBackup[i][1];
                            break;
                        }
                    }
                }
                if (port >= 0 && port < 4) {
                    GWPlayerCfg[0].pad_idx = port;
                }
            }
        }
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            GWPlayer[i].coin_win = 0; /* the winner of the duel gets 10 */
        }
        bbs->battleState = BOWSER_BATTLE_LAUNCHED;
        bowserCover.on = 0; /* v17z96: no stand-in left over from an earlier battle */
        if (mp7 >= 0) {
            return BowserMp7BattleLaunch(mp7);
        }
        _ClearFlag(FLAG_ID_MAKE(0, 11));
        work->phase = BOWSER_PHASE_MG_WAIT;
        work->mg_pending = BOWSER_MG_BATTLE;
        BowserModeDuelSeatSet(pick != BOWSER_BATTLE_MEDIC); /* in Mushroom Medic Bowser is no player */
        work->mg_no = 445 + pick; /* v16: the app shows which game (m445-m449 in table order) */
        if (pick == BOWSER_BATTLE_UKIKI) {
            /* the app knows 445 as a duel and hands Bowser the controller for it; a number
             * it has never heard of would leave him without one */
            work->mg_no = 445;
        }
        work->mg_style = BOWSER_STYLE_NONE;
        if (pick == BOWSER_BATTLE_MEDIC) {
            /* v17z22: Mushroom Medic. Bowser steers it live from the app
             * (BOWSER_STYLE_DUEL), and it is an Extra Room game (type 7)
             * whose results screen a battle must skip like the story duels
             * (type 6). BowserHook_CreateBoard puts the type back. */
            s32 mg = omMgIndexGet(DLL_m459dll);
            work->mg_no = 459;
            work->mg_style = BOWSER_STYLE_DUEL;
            for (i = 0; i < 8; i++) {
                work->mg_plan[i] = 0xFF;
            }
            for (i = 0; i < 4; i++) {
                work->mg_info[i] = 0;
            }
            if (bowserTypeFixMg < 0) {
                bowserTypeFixMg = mg;
                bowserTypeFixOld = mgInfoTbl[mg].type;
            }
            mgInfoTbl[mg].type = 6;
            return mg;
        }
        return omMgIndexGet(bowserBattleDlls[pick]);
    }
    if (bbs->bossTriggered) {
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            bbs->battleCfgBackup[i][0] = GWPlayerCfg[i].character;
            bbs->battleCfgBackup[i][1] = GWPlayerCfg[i].pad_idx;
            bbs->battleCfgBackup[i][2] = GWPlayerCfg[i].group;
            bbs->battleCfgBackup[i][3] = GWPlayerCfg[i].iscom;
            bbs->battleCfgBackup[i][4] = GWPlayerCfg[i].diff;
        }
        _ClearFlag(FLAG_ID_MAKE(0, 11));
        work->phase = BOWSER_PHASE_MG_WAIT;
        work->mg_pending = BOWSER_MG_BOSS;
        i = BowserMp7BossPick();
        if (i >= 0) {
            return i; /* Frightmare or Bowser's Lovely Lift! instead of the MP4 fight */
        }
        work->mg_no = 450;
        work->mg_style = BOWSER_STYLE_NONE;
        return omMgIndexGet(DLL_m450dll);
    }
    which = work->mg_next;
    if (which == BOWSER_MG_BYNO) {
        which = BOWSER_MG_ID(work->mg_next_no); /* MP7 port: a picked 7NN game */
    }
    work->mg_next = BOWSER_MG_RANDOM;
    work->mg_next_no = 0;
    which = BowserRoundPick(which);
    if (which >= BOWSER_MG_NUMBERED) {
        /* v17: a hazard game. The heroes keep their own seats, ports and
         * teams: it is a normal 4-player game for them. */
        s32 mgNo = BOWSER_MG_NO(which);
        s32 idx = BowserHazardFind(mgNo);
        if (idx >= 0 && BowserHazardGames[idx].style == BOWSER_STYLE_DOOM) {
            BowserMGLastPush(mgNo);
            for (i = 0; i < BOWSER_HERO_MAX; i++) {
                GWPlayer[i].coin_win = 0;
                GWPlayer[i].coin_collect = 0;
            }
            /* v17f: Bowser's penalty and twist questions come after the
             * roulette (BowserLaunchMG), so the TV shows the game first */
            work->mg_no = mgNo;
            work->mg_style = BOWSER_STYLE_DOOM;
            for (i = 0; i < 8; i++) {
                work->mg_plan[i] = 0xFF;
            }
            _SetFlag(FLAG_ID_MAKE(0, 11));
            work->mg_pending = BOWSER_MG_DOOM;
            work->phase = BOWSER_PHASE_MG_WAIT;
            BowserModeEventSet(BOWSER_EVT_NONE, mgNo);
            return omMgIndexGet(BowserHazardGames[idx].dll);
        }
        if (idx >= 0 && (BowserMgIsMp7(mgNo) || BowserMgPort(mgNo))) {
            return BowserMp7Launch(idx);
        }
        if (idx >= 0) {
            BowserMGLastPush(mgNo);
            work->mg_no = mgNo;
            work->mg_style = BOWSER_STYLE_HAZARD;
            for (i = 0; i < 8; i++) {
                work->mg_plan[i] = 0xFF; /* nothing picked yet: the game picks */
            }
            for (i = 0; i < 4; i++) {
                work->mg_info[i] = 0;
            }
            for (i = 0; i < BOWSER_HERO_MAX; i++) {
                GWPlayer[i].coin_win = 0;
                GWPlayer[i].coin_collect = 0;
                if (mgNo == 424 || mgNo == 422 || mgNo == 421 || mgNo == 420 || mgNo == 423) {
                    /* v17z6: a 1-vs-3 game; all 4 heroes are on one side
                     * (the crane is Bowser's), as in Hide and Go BOOM! */
                    GWPlayer[i].team_backup = GWPlayerTeamGet(i);
                    GWPlayerCfg[i].group = 1;
                }
                if (mgNo == 463 || mgNo == 460 || mgNo == 461 || mgNo == 438 || mgNo == 432 || mgNo == 431 || mgNo == 425 || mgNo == 416 || mgNo == 419) {
                    /* v17z24: the Extra Room games seat players by group
                     * 0-3 (m463 prints "wrong player group" otherwise) */
                    GWPlayer[i].team_backup = GWPlayerTeamGet(i);
                    GWPlayerCfg[i].group = i;
                }
            }
            if (mgNo == 463 || mgNo == 460 || mgNo == 461 || mgNo == 438 || mgNo == 432 || mgNo == 431 || mgNo == 425 || mgNo == 416 || mgNo == 419) {
                /* v17z29: Chain Chomp Fever (438) is a Battle game (type 4),
                 * whose results screen pays out a battle pot; it is scored
                 * as a normal 4-player game here too.
                 * v17z30: Dungeon Duos (432) is a 2-vs-2 game (type 2);
                 * its how-to-play page shows 2 teams, so it goes this way too.
                 * v17z24: an Extra Room game (type 7) has no proper
                 * how-to-play page (its first page is message 0), so skip
                 * that screen (the board shows our rules after the
                 * roulette) and score it as a normal 4-player game on the
                 * results screen. BowserHook_CreateBoard puts the type back. */
                s32 mg = omMgIndexGet(BowserHazardGames[idx].dll);
                if (bowserTypeFixMg < 0) {
                    bowserTypeFixMg = mg;
                    bowserTypeFixOld = mgInfoTbl[mg].type;
                }
                mgInfoTbl[mg].type = 0;
                BowserExtraNamesSet();
                _ClearFlag(FLAG_ID_MAKE(0, 11));
                work->mg_pending = BOWSER_MG_HAZARD;
                work->phase = BOWSER_PHASE_MG_WAIT;
                BowserModeEventSet(BOWSER_EVT_NONE, mgNo);
                return mg;
            }
            /* the game's own how-to-play screen (a normal 4-player
             * layout). Any player's Start begins, Z is practice. */
            _SetFlag(FLAG_ID_MAKE(0, 11));
            work->mg_pending = BOWSER_MG_HAZARD;
            work->phase = BOWSER_PHASE_MG_WAIT;
            BowserModeEventSet(BOWSER_EVT_NONE, mgNo);
            return omMgIndexGet(BowserHazardGames[idx].dll);
        }
        which = BOWSER_MG_BOOM;
    }
    if (which != BOWSER_MG_BLAST) {
        which = BOWSER_MG_BOOM; /* v17d: never let a stray id reach mg_pending */
    }
    BowserMGLastPush(which == BOWSER_MG_BLAST ? 440 : 418);
    work->mg_no = (which == BOWSER_MG_BLAST) ? 440 : 418;
    work->mg_style = BOWSER_STYLE_NONE;
    if (which == BOWSER_MG_BOOM) {
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            GWPlayer[i].team_backup = GWPlayerTeamGet(i);
            GWPlayerCfg[i].group = 1;
        }
    }
    _ClearFlag(FLAG_ID_MAKE(0, 11));
    work->phase = BOWSER_PHASE_MG_WAIT;
    work->mg_pending = which;
    return omMgIndexGet(which == BOWSER_MG_BLAST ? DLL_m440dll : DLL_m418dll);
}

s32 BowserModeMGTake(s32 which)
{
    if (bowserModeWork.active && (bowserModeWork.mg_pending == which
        || bowserModeWork.mg_pending == BOWSER_MG_BATTLE
        || bowserModeWork.mg_pending == BOWSER_MG_BOSS)) {
        bowserModeWork.mg_pending = 0;
        bowserModeWork.cmd_ack = bowserModeWork.cmd_seq;
        bowserFirstOut = -1; /* v17z10 */
        bowserLossCoins = -1; /* v17z41 */
        bowserLossWho = 0;
        if (which == BOWSER_MG_HAZARD) {
            bowserModeWork.phase = BOWSER_PHASE_MG_LIVE; /* the app shows the game's controls */
        }
        return 1;
    }
    bowserModeWork.mg_pending = 0;
    return 0;
}

/* ---- v17: hazard minigames ------------------------------------------------ */
/* v17z12 (Kyle: some 1v1 games came up far more than others): a shuffle
 * bag. Every battle is played once before any repeats, and a new cycle
 * never starts with the battle that ended the last one. */
static s32 BowserBattlePick(void)
{
    s32 left[BOWSER_BATTLE_COUNT];
    s32 n = 0, i, pick;
    s32 ukiki;

    /* Camp Ukiki plays in Bowser Bop's module with DATADIR_M445 served from its own file.
     * Every pick starts from the module's own data; the file not being on the disc (a build
     * without it) takes Camp Ukiki out of the bag, and the six old battles go on as before. */
    HuDataDirAliasSet(DATADIR_M445, NULL);
    ukiki = HuDataDirAliasSet(DATADIR_M445, BOWSER_UKIKI_FILE);
    HuDataDirAliasSet(DATADIR_M445, NULL);
    if (!ukiki) {
        bbs->battleBag |= 1 << BOWSER_BATTLE_UKIKI;
    }
    if ((bbs->battleBag & ((1 << BOWSER_BATTLE_COUNT) - 1)) == (1 << BOWSER_BATTLE_COUNT) - 1) {
        bbs->battleBag = ukiki ? 0 : (1 << BOWSER_BATTLE_UKIKI);
    }
    for (i = 0; i < BOWSER_BATTLE_COUNT; i++) {
        if (!(bbs->battleBag & (1 << i)) && i != bbs->battleLast) {
            left[n++] = i;
        }
    }
    if (n == 0) {
        for (i = 0; i < BOWSER_BATTLE_COUNT; i++) {
            if (!(bbs->battleBag & (1 << i))) {
                left[n++] = i;
            }
        }
    }
    pick = left[BoardRandMod(n)];
    bbs->battleBag |= 1 << pick;
    bbs->battleLast = pick;
    if (pick == BOWSER_BATTLE_UKIKI) {
        HuDataDirAliasSet(DATADIR_M445, BOWSER_UKIKI_FILE); /* BowserModeBattleReturn puts it back */
    }
    return pick;
}

static s32 BowserHazardFind(s32 mgNo)
{
    s32 i;
    for (i = 0; i < BOWSER_HAZARD_GAME_COUNT; i++) {
        if (BowserHazardGames[i].no == mgNo) {
            return i;
        }
    }
    return -1;
}

static void BowserMGLastPush(s32 mgNo)
{
    bowserModeWork.mg_last[1] = bowserModeWork.mg_last[0];
    bowserModeWork.mg_last[0] = mgNo;
}

/* v17z59 (Kyle: Bigger Blast came up a lot, Dungeon Duos never did): the
 * round games come from a shuffle bag, like the 1v1 battles. The bag holds
 * Hide and Go BOOM!, every hazard and Doom game, and Bowser's Bigger Blast,
 * one entry each. Every game is played once before any repeats, so Bigger
 * Blast shows up at most once per cycle (about once a game) instead of
 * every 5th round, and no game can be skipped for a whole party. The last
 * two games played are still never picked again right away. */
static s32 BowserBagNo(s32 i)
{
    if (i == BOWSER_BAG_BOOM) {
        return 418;
    }
    if (i == BOWSER_BAG_BLAST) {
        return 440;
    }
    return BowserHazardGames[i - 1].no;
}

static void BowserBagClear(void)
{
    s32 i;
    for (i = 0; i < BOWSER_BAG_BYTES; i++) {
        bowserRoundBag[i] = 0;
    }
}

/* MP7 port: a Mario Party 7 game (7NN) */
static s32 BowserMgIsMp7(s32 mgNo)
{
    return mgNo >= 700 && mgNo < 800;
}

/* MP5 / MP6 port: 1 when game mgNo is on the disc: its REL, its data and the picture file */
static s32 BowserPortInstalled(s32 mgNo)
{
    static s8 state[BOWSER_PORT_COUNT]; /* 0 = not looked yet, 1 = on the disc, 2 = not */
    char path[24];
    s32 n = BowserPortFind(mgNo);

    if (n < 0) {
        return 0;
    }
    if (state[n] == 0) {
        state[n] = 1;
        sprintf(path, "dll/m%ddll.rel", mgNo);
        if (DVDConvertPathToEntrynum(path) < 0) {
            state[n] = 2;
        }
        sprintf(path, "data/m%d.bin", mgNo);
        if (DVDConvertPathToEntrynum(path) < 0) {
            state[n] = 2;
        }
        sprintf(path, "data/mp%dinstpic.bin", BowserMgPort(mgNo));
        if (DVDConvertPathToEntrynum(path) < 0) {
            state[n] = 2;
        }
    }
    return state[n] == 1 && Mp7MgIndex(BOWSER_8P_HOST) >= 0;
}

/* MP7 port: 1 when MP7 game mgNo can be played here: its REL and data are on the disc (MP5 and MP6 games too) */
static s32 BowserMp7Installed(s32 mgNo)
{
    static s8 state[BOWSER_8P_COUNT]; /* 0 = not looked yet, 1 = on the disc, 2 = not */
    char path[20];
    s32 n = Bowser8pFind(mgNo);
    s32 idx;

    if (BowserMgPort(mgNo)) {
        return BowserPortInstalled(mgNo);
    }
    if (n >= 0) {
        if (state[n] == 0) {
            state[n] = 1;
            sprintf(path, "dll/m%ddll.rel", mgNo);
            if (DVDConvertPathToEntrynum(path) < 0) {
                state[n] = 2;
            }
            sprintf(path, "data/m%d.bin", mgNo);
            if (DVDConvertPathToEntrynum(path) < 0 || DVDConvertPathToEntrynum("data/mp7instpic.bin") < 0) {
                state[n] = 2;
            }
        }
        return state[n] == 1 && Mp7MgIndex(BOWSER_8P_HOST) >= 0;
    }
    idx = Mp7MgIndex(mgNo);
    return idx >= 0 && Mp7MgUsable(idx);
}

/* MP7 port: 1 when at least one MP7 game of the bag is installed */
static s32 BowserMp7Any(void)
{
    s32 i;
    for (i = 0; i < BOWSER_HAZARD_GAME_COUNT; i++) {
        if (BowserMgIsMp7(BowserHazardGames[i].no) && BowserMp7Installed(BowserHazardGames[i].no)) {
            return 1;
        }
    }
    return 0;
}

/* MP7 port (Kyle 2026-12-16): the Minigames setting applies in Bowser Mode too, to the round games and to
 * Minigame Pick. MP4 only: no MP7 game. MP7 only: only MP7 games (Hide and Go BOOM! and Bowser's Bigger
 * Blast are MP4 games too), unless no MP7 Bowser game is installed, then MP4's as before. All: both.
 * MP3 only: Bowser Mode has no MP3 game yet, so MP4's. */
/* 5 / 6 when the Minigames setting asks for the games of Mario Party 5 / 6 only, else 0 */
static s32 BowserFilterPort(s32 filter)
{
#ifdef MP7MG_FILTER_MP5
    if (filter == MP7MG_FILTER_MP5) {
        return 5;
    }
#endif
#ifdef MP7MG_FILTER_MP6
    if (filter == MP7MG_FILTER_MP6) {
        return 6;
    }
#endif
    return 0;
}

/* 1 when at least one round game of Mario Party `port` is installed */
static s32 BowserPortAny(s32 port)
{
    s32 i;
    for (i = 0; port != 0 && i < BOWSER_HAZARD_GAME_COUNT; i++) {
        if (BowserMgPort(BowserHazardGames[i].no) == port && BowserPortInstalled(BowserHazardGames[i].no)) {
            return 1;
        }
    }
    return 0;
}

/* MP7 port (Kyle 2026-12-16): the Minigames setting applies in Bowser Mode too, to the round games and to
 * Minigame Pick. MP4 only: no MP7 game. MP7 only: only MP7 games (Hide and Go BOOM! and Bowser's Bigger
 * Blast are MP4 games too), unless no MP7 Bowser game is installed, then MP4's as before. All: both.
 * MP1/MP2/MP3 only: Bowser Mode has no N64 game yet, so MP4's.
 * MP5 / MP6 port: the same for their settings (MP7MG_FILTER_MP5 / _MP6, objsub.h). */
static s32 BowserMgAllowed(s32 mgNo)
{
    s32 filter = Mp7MgFilterGet();
    s32 port = BowserMgPort(mgNo);

    if (port) {
        if (filter != MP7MG_FILTER_ALL && BowserFilterPort(filter) != port) {
            return 0;
        }
        return BowserPortInstalled(mgNo);
    }
    if (BowserMgIsMp7(mgNo)) {
        if (filter != MP7MG_FILTER_MP7 && filter != MP7MG_FILTER_ALL) {
            return 0;
        }
        return BowserMp7Installed(mgNo);
    }
    if ((filter == MP7MG_FILTER_MP7 && BowserMp7Any()) || BowserPortAny(BowserFilterPort(filter))) {
        return 0;
    }
    return 1;
}

static s32 BowserBagUsable(s32 i)
{
    return BowserMgAllowed(BowserBagNo(i));
}

/* MP7 port: what the app's Minigame Pick shows (pages, the Minigames setting, installed MP7 games) */
static void BowserMgPagesSync(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i, n = 0;
    u16 ok = 0;

    work->mg_filter = (u8)Mp7MgFilterGet();
    work->mg_pages = 0;
    if (BowserMgAllowed(418)) {
        work->mg_pages |= 1;
    }
    for (i = 0; i < BOWSER_HAZARD_GAME_COUNT; i++) {
        if (BowserMgPort(BowserHazardGames[i].no) && BowserMgAllowed(BowserHazardGames[i].no)) {
            s32 port = BowserMgPort(BowserHazardGames[i].no);

            work->mg_pages |= port == 5 ? 4 : (port == 6 ? 8 : 16); /* bit 4: MP10 */
        }
        if (!BowserMgIsMp7(BowserHazardGames[i].no)) {
            continue;
        }
        /* bit 15 stands for every game from the 16th on: they come with the same port, so they are on the
         * disc together (bridge.py counts the same way) */
        if (BowserMgAllowed(BowserHazardGames[i].no)) {
            ok |= 1 << (n < 15 ? n : 15);
            work->mg_pages |= 2;
        }
        n++;
    }
    work->mp7_ok = ok;
}

/* Marks a game as played this cycle (also Bowser's Minigame Picks). */
static void BowserBagMark(s32 mgNo)
{
    s32 i;
    for (i = 0; i < BOWSER_BAG_COUNT; i++) {
        if (BowserBagNo(i) == mgNo) {
            BowserBagSet(i);
        }
    }
}

/* The round's minigame: Bowser's Minigame Pick if he bought one, otherwise
 * the next one from the shuffle bag.
 * Returns BOWSER_MG_BOOM, BOWSER_MG_BLAST or a numbered hazard game
 * (BOWSER_MG_ID(minigame number); an MP7 game's id is 400 or more). */
static s32 BowserRoundPick(s32 want)
{
    BowserModeWork *work = &bowserModeWork;
    s32 pool[BOWSER_BAG_COUNT];
    s32 count = 0;
    s32 i, no, pass, full;

    if ((want == BOWSER_MG_BOOM || want == BOWSER_MG_BLAST) && BowserMgAllowed(want == BOWSER_MG_BLAST ? 440 : 418)) {
        BowserBagMark(want == BOWSER_MG_BLAST ? 440 : 418);
        return want;
    }
    if (want >= BOWSER_MG_NUMBERED && BowserHazardFind(BOWSER_MG_NO(want)) >= 0 && BowserMgAllowed(BOWSER_MG_NO(want))) {
        BowserBagMark(BOWSER_MG_NO(want));
        return want;
    }
    /* a new cycle once every game the setting allows has been played */
    full = 1;
    for (i = 0; i < BOWSER_BAG_COUNT; i++) {
        if (BowserBagUsable(i) && !BowserBagHas(i)) {
            full = 0;
            break;
        }
    }
    if (full) {
        BowserBagClear();
    }
    /* pass 0: unplayed and not one of the last two; pass 1: unplayed;
     * pass 2: anything but the last two (never empty in practice) */
    for (pass = 0; pass < 3 && count == 0; pass++) {
        for (i = 0; i < BOWSER_BAG_COUNT; i++) {
            no = BowserBagNo(i);
            if (!BowserBagUsable(i)) {
                continue;
            }
            if (pass < 2 && BowserBagHas(i)) {
                continue;
            }
            if (pass != 1 && (no == work->mg_last[0] || no == work->mg_last[1])) {
                continue;
            }
            pool[count++] = i;
        }
    }
    if (count == 0) {
        return BOWSER_MG_BOOM;
    }
    i = pool[BoardRandMod(count)];
    BowserBagSet(i);
    no = BowserBagNo(i);
    if (no == 418) {
        return BOWSER_MG_BOOM;
    }
    if (no == 440) {
        return BOWSER_MG_BLAST;
    }
    return BOWSER_MG_ID(no);
}

s32 BowserModeMGStyle(void)
{
    if (!bowserModeWork.active) {
        return BOWSER_STYLE_NONE;
    }
    return bowserModeWork.mg_style;
}

/* v17, minigame code: Bowser's live control in slot (0-7), or fallback when
 * this is not a Bowser hazard game or he has not picked anything. */
s32 BowserModeLive(s32 slot, s32 fallback)
{
    BowserModeWork *work = &bowserModeWork;

    if (!work->active || (work->mg_style != BOWSER_STYLE_HAZARD && work->mg_style != BOWSER_STYLE_DUEL) || slot < 0 || slot >= 8
        || work->mg_plan[slot] == 0xFF) {
        return fallback;
    }
    return work->mg_plan[slot];
}

/* v17, minigame code: a status byte for the app (meaning per game). */
/* v17z10 (Kyle): Loser's Penalty hits only the first hero out in a
 * multi-hero minigame. The games report each hero who is knocked out
 * (shot, crushed, hit, caught); the first one is kept here until the
 * minigame is scored (BowserModeMGResult). */
void BowserModeHeroOut(s32 player)
{
    if (bowserModeWork.active && bowserFirstOut < 0 && player >= 0 && player < BOWSER_HERO_MAX) {
        bowserFirstOut = player;
    }
}

void BowserModeLiveInfo(s32 i, s32 value)
{
    BowserModeWork *work = &bowserModeWork;

    if (!work->active || (work->mg_style != BOWSER_STYLE_HAZARD && work->mg_style != BOWSER_STYLE_DUEL) || i < 0 || i >= 4) {
        return;
    }
    if (value < 0) {
        value = 0;
    }
    if (value > 255) {
        value = 255;
    }
    work->mg_info[i] = (u8)value;
}

/* ---- MP7 port: Mario Party 7 games as round games (Kyle 2026-12-16) -------------------------------
 * The board launches them like the MP4 hazard games: the heroes keep their seats, ports and teams, and the
 * game's own how-to-play screen comes first. A Bowser game of MP7 (types 12-14) is shown and scored as a
 * normal 4-player game meanwhile (BowserHook_CreateBoard puts the type back), so the results screen pays
 * the heroes who beat it and BowserModeMGReturn sees who is still standing. The game's Bowser code
 * (src/REL/mp7/m7NNDll/m7NN_bowser.c) takes the round with BowserModeMp7Take and reads Bowser's
 * controller (bowserPad*, BowserModePadUpdate). */

/* Ordinary games of MP7: 1 = every hero for himself, 2 = 1-vs-3 (Bowser has the solo seat of one of the heroes,
 * who plays as the fourth of the team: src/REL/mp7/m757Dll/bowser_seat.h), 0 = nothing to set */
static s32 BowserMp7Groups(s32 mgNo)
{
    if (BowserMgPort(mgNo) == 10) {
        return 1; /* MP10 port: four heroes, Bowser is the fifth player */
    }
    switch (mgNo) {
        case 712: case 757: case 713: case 714: case 710: case 703: case 735: case 749: case 750: case 748: case 701: case 702:
        /* MP5 and MP6: the seats, and in a 1-vs-3 game the team, are set by the game's Bowser code */
        case 671: case 673: case 559: case 565: case 561: case 628: case 632: case 633:
        case 612: case 665: case 672: case 619: case 625: case 568: case 520: case 560: case 505: case 570:
        case 626: case 631: case 666: case 670: case 669: case 510: case 564: case 517: case 522: case 525:
        case 664: case 609: case 605: case 630: case 627: case 526: case 518:
        case 523: case 509: case 576: case 536: case 580: case 519:
            return 1;
        case 733: case 728: case 721: case 724: case 723: case 722: case 725: case 726: case 720: case 730: case 729: case 731: case 732:
            return 2;
        case 744:
            return 3;
    }
    return 0;
}

static void BowserMp7GroupsSet(s32 kind)
{
    s32 i, solo = 0;

    if (kind == 0) {
        return;
    }
    for (i = 3; i >= 0; i--) {
        if (!GWPlayerCfg[i].iscom) {
            solo = i; /* the first human hero: his own controller is never the computer's */
        }
    }
    for (i = 0; i < 4; i++) {
        GWPlayer[i].team_backup = GWPlayerTeamGet(i);
        GWPlayerCfg[i].group = kind == 1 ? i : (kind == 3 ? i >> 1 : (i == solo ? 0 : 1));
    }
}

static void BowserMp7GuestTake(s32 c, s32 guest, s32 color);

/* Mp7PlayerConf8 for an 8-player game: the heroes in their places, in the others a character nobody plays (his
 * controller is a hero's, but he is a computer) or Bowser and his Koopa Kids */
static void BowserMp7Conf8Set(const Bowser8pGame *game)
{
    s32 i, seat, hero, used = 0;
    s32 c = 0, n = 0;
    PlayerConfig *conf;

    for (i = 0; i < 4; i++) {
        used |= 1 << GWPlayerCfg[i].character;
    }
    for (seat = 0; seat < 8; seat++) {
        conf = &Mp7PlayerConf8[seat];
        hero = -1;
        for (i = 0; i < 4; i++) {
            if (game->seats[i] == seat) {
                hero = i;
            }
        }
        if (hero >= 0) {
            *conf = GWPlayerCfg[hero];
        }
        else {
            *conf = GWPlayerCfg[seat >> 1];
            for (i = 0; i < 4; i++) {
                if ((game->seats[i] >> 1) == (seat >> 1)) {
                    *conf = GWPlayerCfg[i]; /* the pair's controller */
                }
            }
            while (c < 7 && (used & (1 << c))) {
                c++;
            }
            used |= 1 << c;
            conf->character = c;
            conf->iscom = 1;
            if (game->villains) {
                BowserMp7GuestTake(c, n == 0 ? CHAR_GUEST_BOWSER : CHAR_GUEST_KOOPAKID, n);
            }
            n++;
        }
        conf->group = seat >> 1;
    }
    Mp7DeluxeGameStart();
}

/* The row of the borrowed game shows and starts the 8-player game until BowserMp7RowBack */
static void BowserMp7RowTake(s32 mg, const Bowser8pGame *game)
{
    MgInfo *row = &mgInfoTbl[mg];
    s32 i;

    if (bowserRowMg < 0) {
        bowserRowMg = mg;
        bowserRowOld = *row;
    }
    row->ovl = game->dll;
    row->type = 0;
    row->name_mess = PPC_INTERN_MES_PTR(game->name);
    row->data_dir = game->dataDir;
    for (i = 0; i < 3; i++) {
        row->inst_pic[i] = DATA_MAKE_NUM(DATADIR_MP7INSTPIC, game->pic);
        row->mg_pic[i] = DATA_MAKE_NUM(DATADIR_MP7INSTPIC, game->pic);
    }
}

/* the same for a game of MP5 or MP6. type: 0 round game, 9 duel */
static void BowserPortRowTake(s32 mgNo, s32 type)
{
    const BowserPortGame *game = &bowserPortGames[BowserPortFind(mgNo)];
    s32 mg = BowserMp7Row(mgNo);
    s32 port = BowserMgPort(mgNo);
    s32 pic = port == 5 ? DATADIR_MP5INSTPIC : (port == 6 ? DATADIR_MP6INSTPIC : DATADIR_MP10INSTPIC);
    MgInfo *row = &mgInfoTbl[mg];
    s32 i;

    if (bowserRowMg < 0) {
        bowserRowMg = mg;
        bowserRowOld = *row;
    }
    row->ovl = game->dll;
    row->type = type;
    row->name_mess = PPC_INTERN_MES_PTR(game->name);
    row->data_dir = game->dataDir;
    for (i = 0; i < 3; i++) {
        row->inst_pic[i] = DATA_MAKE_NUM(pic, game->pic);
        row->mg_pic[i] = row->inst_pic[i];
    }
}

static void BowserMp7RowBack(void)
{
    if (bowserRowMg >= 0) {
        mgInfoTbl[bowserRowMg] = bowserRowOld;
        bowserRowMg = -1;
    }
}

static s32 BowserMp7Launch(s32 idx)
{
    BowserModeWork *work = &bowserModeWork;
    s32 mgNo = BowserHazardGames[idx].no;
    s32 mg = BowserMp7Row(mgNo);
    s32 n = Bowser8pFind(mgNo);
    s32 i;

    BowserMGLastPush(mgNo);
    work->mg_no = mgNo;
    work->mg_style = BOWSER_STYLE_HAZARD;
    for (i = 0; i < 8; i++) {
        work->mg_plan[i] = 0xFF;
    }
    for (i = 0; i < 4; i++) {
        work->mg_info[i] = 0;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        GWPlayer[i].coin_win = 0;
        GWPlayer[i].coin_collect = 0;
    }
    BowserMp7GroupsSet(BowserMp7Groups(mgNo));
    if (n >= 0) {
        BowserMp7Conf8Set(&bowser8pGames[n]);
        BowserMp7RowTake(mg, &bowser8pGames[n]);
    }
    if (BowserMgPort(mgNo)) {
        BowserPortRowTake(mgNo, 0);
    }
    bowserMp7Beat = 0;
    bowserMp7Reported = 0;
    if (mgInfoTbl[mg].type != 0) {
        /* shown and paid as a 4-player game: resultDll skips its screen for MP7 Bowser games (the Bowser Space
         * takes instead), pays a battle by its stakes and a team game by teams */
        if (bowserTypeFixMg < 0) {
            bowserTypeFixMg = mg;
            bowserTypeFixOld = mgInfoTbl[mg].type;
        }
        mgInfoTbl[mg].type = 0;
    }
    _SetFlag(FLAG_ID_MAKE(0, 11)); /* the game's own how-to-play screen */
    work->mg_pending = BOWSER_MG_HAZARD;
    work->phase = BOWSER_PHASE_MG_WAIT;
    BowserModeEventSet(BOWSER_EVT_NONE, mgNo);
    return mg;
}

/* ---- MP7 port, batch 2: Mario Party 7 games as Bowser Battles and as the final battle ------------- */

/* The next battle: a row of bowserMp7Battles, or -1 for one of the MP4 battles. Every Mario Party that has
 * battles here (4, 5, 6, 7: on the disc and allowed by the Minigames setting) comes up equally often. Within
 * one, every battle is played once before any repeats. */
static s32 BowserMp7BattlePick(void)
{
    s32 left[BOWSER_MP7_BATTLE_COUNT];
    s32 src[4];
    s32 srcNum = 0, n = 0;
    s32 i, k, party, usable;

    if (BowserMgAllowed(445)) {
        src[srcNum++] = 4;
    }
    for (party = 5; party <= 7; party++) {
        for (i = 0; i < BOWSER_MP7_BATTLE_COUNT; i++) {
            if (bowserMp7Battles[i].no / 100 == party && BowserMgAllowed(bowserMp7Battles[i].no)) {
                src[srcNum++] = party;
                break;
            }
        }
    }
    if (srcNum == 0) {
        return -1;
    }
    party = src[BoardRandMod(srcNum)];
    if (party == 4) {
        return -1;
    }
    for (k = 0; k < 2 && n == 0; k++) {
        usable = 0;
        for (i = 0; i < BOWSER_MP7_BATTLE_COUNT; i++) {
            if (bowserMp7Battles[i].no / 100 != party || !BowserMgAllowed(bowserMp7Battles[i].no)) {
                continue;
            }
            usable++;
            if (k == 1) {
                bowserMp7BattleBag[i] = 0; /* all of them were played: a new cycle */
            }
            if (!bowserMp7BattleBag[i]) {
                left[n++] = i;
            }
        }
        if (usable == 0) {
            return -1;
        }
    }
    i = left[BoardRandMod(n)];
    bowserMp7BattleBag[i] = 1;
    return i;
}

/* Character number c, which nobody plays, becomes guest for one MP7 game. Without the guest data on the disc the
 * normal character stands in. color = Koopa Kid's (0-3). */
static void BowserMp7GuestTake(s32 c, s32 guest, s32 color)
{
    s32 i;
    u8 save;

    if (c < 0 || c >= 8 || !CharGuestAvailable(guest)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (bowserMp7GuestChar[i] < 0) {
            bowserMp7GuestChar[i] = c;
            bowserMp7GuestOld[i] = BOWSER_GUEST_SAVE(c);
            save = (u8)((guest + 1) | (color << 4));
            if (CharN64HostsOn()) {
                if (guest == CHAR_GUEST_BOWSER && (CharSkinN64Available(CHARNO_MAX + CHAR_GUEST_BOWSER) & 1)) {
                    save |= 0x20;
                }
                else if (guest == CHAR_GUEST_KOOPAKID && (CharSkinN64Available(CHARNO_MAX + CHAR_GUEST_KOOPAKID) & 1)) {
                    save |= 0x80;
                }
            }
            BOWSER_GUEST_SAVE(c) = save;
            return;
        }
    }
}

static void BowserMp7GuestsBack(void)
{
    s32 i;

    for (i = 3; i >= 0; i--) {
        if (bowserMp7GuestChar[i] >= 0) {
            BOWSER_GUEST_SAVE(bowserMp7GuestChar[i]) = bowserMp7GuestOld[i];
            bowserMp7GuestChar[i] = -1;
        }
    }
}

/* The seats of an MP7 battle. Slot 0 is the caught hero already. An MP7 game loads its characters by
 * number, so the four slots must hold four different ones: the other heroes fill the rest, and in a duel
 * slot 1 is Bowser, who borrows the number of a character nobody plays (as a guest of the character
 * select does) until BowserMp7BattleReturn gives it back. */
static void BowserMp7BattleCfgSet(s32 idx, s32 hero)
{
    s32 duel = bowserMp7Battles[idx].duel;
    s32 slot = duel ? 2 : 1;
    s32 i, c, used = 0;
    s32 n64Count = 0;

    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (CharN64BodyIs(bbs->battleCfgBackup[i][0])) {
            n64Count++;
        }
        used |= 1 << bbs->battleCfgBackup[i][0];
        if (i != hero && slot < BOWSER_HERO_MAX) {
            GWPlayerCfg[slot].character = bbs->battleCfgBackup[i][0];
            GWPlayerCfg[slot].pad_idx = bbs->battleCfgBackup[i][1];
            slot++;
        }
    }
    if (!duel) {
        return;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        GWPlayerCfg[i].group = i; /* the two duelists are teams 0 and 1, the others only watch */
    }
    for (c = 7; c > 0; c--) {
        if (!(used & (1 << c)) && CharGuestGet(c) == CHAR_GUEST_NONE) {
            break;
        }
    }
    if (used & (1 << c)) {
        /* every free character is a guest of the character select: Bowser takes over one for the duel (it gets its guest back) */
        for (c = 7; c > 0 && (used & (1 << c)); c--) {
        }
    }
    GWPlayerCfg[1].character = c;
    if (!(used & (1 << c))) {
        BowserMp7GuestTake(c, CHAR_GUEST_BOWSER, 0);
        if (n64Count >= 2 && (CharSkinN64Available(CHARNO_MAX + CHAR_GUEST_BOWSER) & 1)) {
            BOWSER_GUEST_SAVE(c) |= 0x20;
        }
    }
}

static void BowserMp7StyleStart(s32 mgNo)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;

    work->mg_no = mgNo;
    work->mg_style = BOWSER_STYLE_DUEL;
    for (i = 0; i < 8; i++) {
        work->mg_plan[i] = 0xFF;
    }
    for (i = 0; i < 4; i++) {
        work->mg_info[i] = 0;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        GWPlayer[i].coin_win = 0;
        GWPlayer[i].coin_collect = 0;
    }
    bowserMp7Beat = 0;
    bowserMp7Reported = 0;
    Mp7DuelResultSet(-1);
}

static s32 BowserMp7BattleLaunch(s32 idx)
{
    BowserModeWork *work = &bowserModeWork;

    BowserMp7StyleStart(bowserMp7Battles[idx].no);
    _SetFlag(FLAG_ID_MAKE(0, 11)); /* MP7's own how-to-play screen (solo or duel box) */
    work->phase = BOWSER_PHASE_MG_WAIT;
    work->mg_pending = BOWSER_MG_BATTLE;
    BowserModeDuelSeatSet(bowserMp7Battles[idx].duel);
    OSReport("bowser mode: battle is m%d\n", work->mg_no);
    if (BowserMgPort(work->mg_no)) {
        BowserPortRowTake(work->mg_no, 9); /* its rules pages: BowserPortInstLoad */
    }
    return BowserMp7Row(work->mg_no);
}

/* BowserModeBattleReturn (resultDll, before it looks at the game's type): pays slot 0 when the hero won,
 * as MP4's story duels do, and gives Bowser's borrowed character number back. A draw is no win. */
static void BowserMp7BattleReturn(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 mg, i, won = 0;

    BowserModeDuelSeatSet(0);
    BowserMp7GuestsBack();
    if (BowserMgPort(work->mg_no)) {
        /* MP5 and MP6 pay the winner of a duel 10 coins, in his own seat (Mp5OvlReturnEx / Mp6OvlReturnEx) */
        won = GWPlayerCoinWinGet(0) > GWPlayerCoinWinGet(1);
    }
    else if (!BowserMgIsMp7(work->mg_no)) {
        return;
    }
    for (i = 0; i < BOWSER_MP7_BATTLE_COUNT && !BowserMgPort(work->mg_no); i++) {
        if (bowserMp7Battles[i].no == work->mg_no) {
            won = bowserMp7Battles[i].duel ? (Mp7DuelResultGet() == 0) : (bowserMp7Beat & 1);
            break;
        }
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        GWPlayer[i].coin_win = 0;
    }
    GWPlayer[0].coin_win = won ? 10 : 0;
    mg = BowserMp7Row(work->mg_no);
    if (mg >= 0 && mgInfoTbl[mg].type == 9) {
        /* a duel's results screen would pay the wrong seats: skip it like a story duel's (type 6).
         * BowserHook_CreateBoard puts the type back. */
        if (bowserTypeFixMg < 0) {
            bowserTypeFixMg = mg;
            bowserTypeFixOld = mgInfoTbl[mg].type;
        }
        mgInfoTbl[mg].type = 6;
    }
    OSReport("bowser mode: battle m%d, hero %s\n", work->mg_no, won ? "won" : "lost");
}

/* The final battle: MP4's own (m450), MP5's Frightmare or MP7's Bowser's Lovely Lift!, each as often as the others.
 * Only games that are on the disc and that the Minigames setting allows; MP4's when there is no other. All four heroes
 * keep their own seats (in m450 and Frightmare they fight one after the other). Returns the game's row, or -1 for m450. */
static s32 BowserMp7BossPick(void)
{
    static const u16 boss[3] = { 450, BOWSER_MP5_BOSS, BOWSER_MP7_BOSS };
    s32 can[3];
    s32 i, no, n = 0;

    for (i = 0; i < 3; i++) {
        if (BowserMgAllowed(boss[i]) && (boss[i] == 450 || BowserMp7Installed(boss[i]))) {
            can[n++] = boss[i];
        }
    }
    no = n > 0 ? can[BoardRandMod(n)] : 450;
    if (no == 450) {
        return -1;
    }
    BowserMp7StyleStart(no);
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        GWPlayerCfg[i].group = i;
    }
    if (BowserMgPort(no)) {
        BowserPortRowTake(no, 14); /* the type of Bowser's Lovely Lift!: no results screen, the board has its own */
    }
    OSReport("bowser mode: finale is m%d\n", no);
    return BowserMp7Row(no);
}

s32 BowserModeMp7Take(s32 mgNo)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;

    if (!BowserModeMp7On(mgNo)) {
        return 0;
    }
    if (work->mg_style == BOWSER_STYLE_DUEL) {
        for (i = 0; i < 8; i++) {
            work->mg_plan[i] = 0xFF; /* nothing kept from a practice run */
        }
    }
    if (work->mg_pending == BOWSER_MG_HAZARD || work->mg_pending == BOWSER_MG_BATTLE || work->mg_pending == BOWSER_MG_BOSS) {
        BowserModeMGTake(BOWSER_MG_HAZARD);
    }
    return 1;
}

s32 BowserModeMp7On(s32 mgNo)
{
    BowserModeWork *work = &bowserModeWork;
    return work->active && work->mg_no == mgNo && (work->mg_style == BOWSER_STYLE_HAZARD || work->mg_style == BOWSER_STYLE_DUEL);
}

/* from Mp7BowserResultSet (board/battle.c): when the game ends, +0x32 of each MP7 GwPlayer = 10 for a
 * hero who beat it. Only the first report counts. */
void BowserModeMp7Result(const u8 *gwPlayer7)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;

    if (!BowserModeMp7On(work->mg_no) || !BowserMgIsMp7(work->mg_no) || bowserMp7Reported) {
        return;
    }
    if (_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        return; /* a practice run from the how-to-play screen does not count */
    }
    bowserMp7Reported = 1;
    bowserMp7Beat = 0;
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (*(const s16 *)&gwPlayer7[i * 0x110 + 0x32] >= 10) {
            bowserMp7Beat |= 1 << i;
        }
    }
    OSReport("bowser mode: MP7 m%d ended, heroes who beat it %02x\n", work->mg_no, bowserMp7Beat);
}

/* v17, called by resultDll (through BowserModeBattleReturn) as soon as a
 * hazard game ends, before the results screen. The heroes the game paid
 * (coin_win > 0) are the ones still standing. 2 or more standing: the
 * heroes win the round. 1 or none: Bowser knocked the rest out and wins. */
void BowserModeMGReturn(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i, standing = 0;
    s32 result, mgNo, caught;

    if (!work->active || bbs == NULL || work->mg_style != BOWSER_STYLE_HAZARD) {
        return;
    }
    if (BowserMgIsMp7(work->mg_no) && bowserMp7Reported) {
        /* MP7 port: an MP7 Bowser game pays nothing itself; each hero who beat it gets 10 coins */
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            GWPlayer[i].coin_win = (bowserMp7Beat & (1 << i)) ? 10 : 0;
        }
        bowserMp7Reported = 0;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (GWPlayerCoinWinGet(i) > 0) {
            standing++;
        }
    }
    mgNo = work->mg_no;
    /* v17z7/v17z11 (Kyle): in every hazard game one hero still standing is
     * enough for the heroes; Bowser must knock out all 4 */
    result = (standing >= 1) ? 0 : 1;
    if (mgNo == 561 || mgNo == 559) {
        /* Scaldin' Cauldron plays by Hide and Go BOOM!'s rule and Rain of Fire is only two waves long: two heroes
         * must be left */
        result = (standing >= 2) ? 0 : 1;
    }
    if (mgNo == 672 || mgNo == 560) {
        /* Dizzy Rotisserie and Cage-in Cookin': everybody has to get out */
        result = (standing >= 4) ? 0 : 1;
    }
    caught = 0;
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (GWPlayerCoinWinGet(i) <= 0) {
            caught |= 1 << i;
        }
    }
    work->mg_style = BOWSER_STYLE_NONE;
    work->mg_pending = 0;
    BowserModeMGResult(result);
    /* v17z6 (Kyle): in Blame it on the Crane every caught hero loses coins,
     * even when the team wins (on the results screen, BowserModeMGLossGet).
     * When Bowser wins, MGResult has already put them in lossMask. */
    if (mgNo == 424 && result == 0) {
        bbs->lossMask = caught & ~bbs->penaltyMask;
    }
    BowserModeEventSet(BOWSER_EVT_HAZARD_END, standing);
}

static const char *bowserHeroNames[] = {
    "Mario", "Luigi", "Peach", "Yoshi", "Wario", "Donkey Kong", "Daisy", "Waluigi"
};

static const char *BowserHeroName(s32 player)
{
    s32 c = GWPlayer[player].character;
    const char *guest = CharGuestNameGet(c);

    if (guest != NULL) {
        return guest; /* Toad, Boo, Lancelot...: not the character whose number they borrowed */
    }
    return (c >= 0 && c < 8) ? bowserHeroNames[c] : "The hero";
}

/* ---- v15: the battle's loser goes back to the start ----------------------
 * There is no trapdoor or hole model in the archives a board may load (the
 * one in v11b came from loading another board's whole archive, which froze
 * the game). So the loser is blasted into the sky, the camera flies to the
 * start space, and they drop in there. Bowser drops in with the game's own
 * Bowser entrance (the fall motion from the crash-in). */
static void BattleLaunch(s32 heroIdx)
{
    Vec pos;
    float vy = 5.0f;
    float rot;
    s32 j;

    if (heroIdx >= 0) {
        BoardPlayerPosGet(heroIdx, &pos);
        rot = BoardPlayerRotYGet(heroIdx);
        omVibrate(heroIdx, 12, 6, 6);
    } else {
        BoardModelPosGet(bbs->pieceMdl, &pos);
        rot = 0.0f;
        BoardModelMotionShiftSet(bbs->pieceMdl, 2, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    }
    BoardCameraQuakeSet(20, 100.0f);
    HuAudFXPlay(829);
    for (j = 0; j < 45; j++) {
        pos.y += vy;
        vy *= 1.09f;
        rot += 25.0f;
        if (heroIdx >= 0) {
            BoardPlayerPosSetV(heroIdx, &pos);
            BoardPlayerRotYSet(heroIdx, rot);
        } else {
            BoardModelPosSetV(bbs->pieceMdl, &pos);
            BoardModelRotYSet(bbs->pieceMdl, rot);
        }
        HuPrcVSleep();
    }
}

static void BattleDropHero(s32 heroIdx, s32 startSpace)
{
    Vec dest, pos;
    float vy = 0.0f;
    s32 bounce;

    BoardSpacePosGet(0, startSpace, &dest);
    pos = dest;
    pos.y += 1400.0f;
    GWPlayer[heroIdx].space_curr = startSpace;
    if (GWBoardCustomIsPic()) {
        Mp3NavBackSet(heroIdx, 0); /* QA6: he didn't walk here */
    }
    BoardPlayerRotYSet(heroIdx, 0.0f);
    BoardPlayerPosSetV(heroIdx, &pos);
    HuPrcSleep(10);
    for (bounce = 0; bounce < 3;) {
        vy -= 2.2f;
        pos.y += vy;
        if (pos.y <= dest.y) {
            pos.y = dest.y;
            vy = -vy * 0.35f;
            bounce++;
            HuAudFXPlay(1068);
            omVibrate(heroIdx, 12, 4, 2);
            if (bounce == 1) {
                BoardCameraQuakeSet(15, 60.0f);
            }
        }
        BoardPlayerPosSetV(heroIdx, &pos);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(heroIdx, &dest);
    /* a dizzy, sad moment, then back to normal */
    BoardPlayerMotionShiftSet(heroIdx, 8, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(60);
    BoardPlayerIdleSet(heroIdx);
}

static void BattleDropBowser(s32 startSpace)
{
    Vec dest;
    s32 i, j, landed;

    BoardSpacePosGet(0, startSpace, &dest);
    bowserModeWork.space = startSpace;
    BoardModelRotYSet(bbs->pieceMdl, 0.0f);
    BoardModelPosSetV(bbs->pieceMdl, &dest);
    BoardModelMotionStart(bbs->pieceMdl, 2, 0);
    BoardModelMotionTimeSet(bbs->pieceMdl, 100.0f);
    landed = 0;
    for (i = 0; i < 300 && !BoardModelMotionEndCheck(bbs->pieceMdl); i++) {
        if (!landed && BoardModelMotionTimeGet(bbs->pieceMdl) >= 140.0f) {
            landed = 1;
            HuAudFXPlay(829);
            BoardCameraQuakeSet(40, 100.0f);
            for (j = 0; j < 4; j++) {
                omVibrate(j, 12, 4, 2);
            }
        }
        HuPrcVSleep();
    }
    BoardModelMotionStart(bbs->pieceMdl, BOWSER_MOT_IDLE, HU3D_MOTATTR_LOOP);
    HuPrcSleep(20);
}

static void BattleSendHome(s32 heroIdx)
{
    s32 startSpace = BowserHomeSpace();

    if (startSpace <= 0) {
        return;
    }
    if (heroIdx < 0 && bbs->pieceMdl == -1) {
        bowserModeWork.space = startSpace; /* no model: just move him */
        return;
    }
    if (heroIdx >= 0) {
        BowserSquashRelease(); /* v17z90: the hero pops up as he is sent off */
    }
    BattleLaunch(heroIdx);
    if (heroIdx < 0) {
        BowserSquashRelease(); /* v17z90: Bowser is gone, the heroes pop back up */
        HuPrcSleep(20);
    }
    BoardCameraMoveSet(1);
    BoardCameraTargetSpaceSet(startSpace);
    BoardCameraMotionWait();
    if (heroIdx >= 0) {
        BattleDropHero(heroIdx, startSpace);
    } else {
        BattleDropBowser(startSpace);
    }
}

/* v15: an item appears over the hero's head, spins, and goes into their
 * pocket while they cheer (motion 12, the pose from buying in a shop). */
static void BowserItemShow(s32 player, s32 item)
{
    Vec base, at;
    s16 mdl;
    s32 i;
    float sc;

    mdl = BoardModelCreate(BoardItemModelGet(item), NULL, 0);
    if (mdl == -1) {
        return;
    }
    BoardModelLayerSet(mdl, 2);
    BoardPlayerPosGet(player, &base);
    HuAudFXPlay(0x350);
    for (i = 0; i <= 40; i++) {
        at = base;
        at.y += 150.0f + 150.0f * sind(90.0f * i / 40.0f);
        BoardModelPosSetV(mdl, &at);
        BoardModelRotYSet(mdl, i * 12.0f);
        HuPrcVSleep();
    }
    HuAudFXPlay(0xF);
    BoardPlayerMotionShiftSet(player, 12, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i < 70; i++) {
        at = base;
        at.y += 300.0f + 10.0f * sind(i * 8.0f);
        BoardModelPosSetV(mdl, &at);
        BoardModelRotYSet(mdl, 480.0f + i * 8.0f);
        HuPrcVSleep();
    }
    for (i = 1; i <= 15; i++) {
        sc = 1.0f - 0.9f * i / 15.0f;
        at = base;
        at.y += 300.0f - 180.0f * i / 15.0f;
        BoardModelPosSetV(mdl, &at);
        BoardModelScaleSet(mdl, sc, sc, sc);
        HuPrcVSleep();
    }
    BoardModelKill(mdl);
    HuAudFXPlay(0x30C);
    HuPrcSleep(20);
    BoardPlayerIdleSet(player);
}

/* v15f: the "BOWSER SUIT" title card from the Bowser space (bowser.c
 * CreateBowserEvent / ShowBowserEvent / HideBowserEvent): the big Bowser
 * (BOARD 101) behind three copies of the title (BKOOPA 4) zooming in one
 * after another, held for a second, then faded out. */
static void BowserSuitTitle(void)
{
    s16 grp, mdl, spr;
    s16 angle[3] = { 0, 0, 0 };
    s16 delay[3] = { 0, 2, 4 };
    Vec pos2d, pos3d;
    s32 i, done, frames, asyncId;
    float a;

    asyncId = BoardDataDirReadAsync(DATADIR_BKOOPA);
    BoardDataAsyncWait(asyncId);
    grp = HuSprGrpCreate(3);
    for (i = 0; i < 3; i++) {
        BoardSpriteCreate(DATA_MAKE_NUM(DATADIR_BKOOPA, 4), 100, NULL, &spr);
        HuSprGrpMemberSet(grp, i, spr);
        HuSprTPLvlSet(grp, i, 0.0f);
        HuSprPosSet(grp, i, 0.0f, 0.0f);
    }
    HuSprGrpPosSet(grp, 288.0f, 240.0f);
    mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 101), NULL, 0);
    HuDataDirClose(DATADIR_BKOOPA);
    if (mdl != -1) {
        pos2d.x = 288.0f;
        pos2d.y = 240.0f;
        pos2d.z = 1000.0f;
        Hu3D2Dto3D(&pos2d, 1, &pos3d);
        BoardModelMotionStart(mdl, 0, 0x40000001);
        BoardModelPosSetV(mdl, &pos3d);
        BoardModelLayerSet(mdl, 2);
    }
    HuAudFXPlay(831);
    HuAudFXPlay(60);
    for (frames = 0; frames < 120; frames++) {
        for (done = i = 0; i < 3; i++) {
            if (delay[i]) {
                delay[i]--;
                continue;
            }
            if (angle[i] > 90) {
                done++;
                continue;
            }
            a = sind((float)angle[i]);
            HuSprTPLvlSet(grp, i, a);
            HuSprScaleSet(grp, i, a, a);
            if (mdl != -1) {
                BoardModelAlphaSet(mdl, 255.0f * a);
            }
            angle[i] += 9;
            if (angle[i] > 90 && i != 0) {
                HuSprAttrSet(grp, i, HUSPR_ATTR_DISPOFF);
            }
        }
        if (done == 3) {
            break;
        }
        HuPrcVSleep();
    }
    HuPrcSleep(60);
    while (angle[0] >= 0) {
        a = sind((float)angle[0]);
        HuSprTPLvlSet(grp, 0, a);
        if (mdl != -1) {
            BoardModelAlphaSet(mdl, 255.0f * a);
        }
        angle[0] -= 10;
        HuPrcVSleep();
    }
    HuSprGrpKill(grp);
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
}

/* v15f: the battle prize, given the way a Bowser space gives a Bowser Suit
 * (bowser.c ExecBowserSuit / SuitGiveMain): Bowser hands it over, the suit
 * drops from the top of the screen to the middle, waits, then flies to the
 * hero's status box and goes in with a puff of smoke. Screen positions are
 * the game's own (288,-64) -> (288,240) -> status box, 30 frames each. */
static void BowserSuitGive(s32 player)
{
    Vec pos, target;
    float x = 288.0f, y = -64.0f, dx, dy;
    s16 mdl;
    s32 i;

    mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 120), NULL, 0);
    if (mdl == -1) {
        return;
    }
    BoardModelLayerSet(mdl, 7);
    BoardModelScaleSet(mdl, 0.16f, 0.16f, 0.16f);
    HuAudFXPlay(857);
    if (bbs->pieceMdl != -1) {
        BoardModelMotionShiftSet(bbs->pieceMdl, BOWSER_MOT_SCHEME, 0.0f, 10.0f, HU3D_MOTATTR_NONE);
    }
    dx = (288.0f - x) / 30.0f;
    dy = (240.0f - y) / 30.0f;
    for (i = 0; i < 90; i++) {
        if (i == 60) {
            BoardStatusPosGet(player, &target);
            dx = (target.x - x) / 30.0f;
            dy = (target.y - y) / 30.0f;
        }
        if (i < 30 || i >= 60) {
            x += dx;
            y += dy;
        }
        pos.x = x;
        pos.y = y;
        pos.z = 300.0f;
        Hu3D2Dto3D(&pos, 1, &pos);
        BoardModelPosSetV(mdl, &pos);
        HuPrcVSleep();
    }
    CharEffectLayerSet(6);
    CharEffectSmokeCreate(1, &pos);
    BoardModelVisibilitySet(mdl, 0);
    HuPrcSleep(6);
    BoardModelKill(mdl);
    if (bbs->pieceMdl != -1) {
        BoardModelMotionShiftSet(bbs->pieceMdl, BOWSER_MOT_IDLE, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    }
}

/* result: 0 heroes won, 1 Bowser won, 2 no winner (Bowser's Bigger Blast) */
/* ---- Bowser Battle: after the duel ------------------------------------- */

static void BowserBattleCfgRestore(void)
{
    s32 i;
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        GWPlayerCfg[i].character = bbs->battleCfgBackup[i][0];
        GWPlayerCfg[i].pad_idx = bbs->battleCfgBackup[i][1];
        GWPlayerCfg[i].group = bbs->battleCfgBackup[i][2];
        GWPlayerCfg[i].iscom = bbs->battleCfgBackup[i][3];
        GWPlayerCfg[i].diff = bbs->battleCfgBackup[i][4];
    }
}

/* Called by resultDll as soon as a minigame ends, BEFORE the board reloads.
 * The story duels (m445-m449) know nothing about Bowser Mode, so this is
 * where the duel is read and the players are put back. It has to happen
 * before the board: CreateBoard builds every hero's model from
 * GWPlayerCfg[i].character, and a Koopa Kid number (9-14) left in slot 1
 * indexes past its 8-entry model table. The duel's winner got coin_win 10;
 * slot 0 was the hero. coin_win is cleared so the board doesn't pay those
 * coins to the wrong players. */
void BowserModeBattleReturn(void)
{
    s32 i;

    BowserModeDuelSeatSet(0);
    BowserModeMGReturn(); /* v16: a seat game (does nothing otherwise) */
    BowserModeDoomReturn(); /* v16: a Bowser space minigame */
    /* v17z25: the Final Boss fight (m450). Its result was never read: the
     * heroes' +2 stars were not paid and the relay's port swap on player 0
     * (GWPlayerCfg[0].pad_idx) stayed. With 2 players on one port and none
     * on port 0, the party's final results screen (mstory3) found no player
     * for port 0, read GWPlayerCfg[4] past the table and crashed (Kyle:
     * crash after the ceremony when the heroes won). m450 gives the hero
     * coin_win 10 when the boss falls. */
    if (bowserModeWork.active && bbs && bbs->bossTriggered
        && (bowserModeWork.mg_no == 450 || bowserModeWork.mg_no == BOWSER_MP7_BOSS || bowserModeWork.mg_no == BOWSER_MP5_BOSS)) {
        s32 heroWon = 0;
        if (bowserModeWork.mg_no == BOWSER_MP5_BOSS) {
            bowserModeWork.mg_style = BOWSER_STYLE_NONE; /* it paid the four itself when they won (Mp5OvlReturnEx) */
        }
        if (bowserModeWork.mg_no == BOWSER_MP7_BOSS) {
            BowserMp7BattleReturn();
            GWPlayer[0].coin_win = bowserMp7Beat ? 10 : 0; /* the four win or lose together */
            bowserModeWork.mg_style = BOWSER_STYLE_NONE;
        }
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            if (GWPlayer[i].coin_win > 0) {
                heroWon = 1;
            }
            GWPlayer[i].coin_win = 0;
        }
        BowserModeMGResult(heroWon ? 0 : 1); /* puts every player's seat and port back */
        bowserModeWork.mg_no = 0;
        bowserModeWork.mg_pending = 0;
        return;
    }
    if (!bowserModeWork.active || !bbs || bbs->battleState != BOWSER_BATTLE_LAUNCHED) {
        return;
    }
    BowserMp7BattleReturn(); /* MP7 port: an MP7 battle's result (does nothing after an MP4 one) */
    bbs->battleState = (GWPlayer[0].coin_win > 0) ? BOWSER_BATTLE_HERO_WON : BOWSER_BATTLE_BOWSER_WON;
    HuDataDirAliasSet(DATADIR_M445, NULL); /* Camp Ukiki: Bowser Bop's slot gets its own data back */
    BowserBattleCfgRestore();
    bowserModeWork.inject_port = 0; /* the lent port goes back */
    bowserModeWork.mg_no = 0;
    bowserModeWork.mg_style = BOWSER_STYLE_NONE; /* v17z22: Mushroom Medic was DUEL */
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        GWPlayer[i].coin_win = 0;
    }
    bowserModeWork.mg_pending = 0;
}

/* Back on the board with the screen faded in, right before the first hero's
 * turn: the loser falls through the trapdoor, stars/coins/suit change hands. */
static void BowserBattleApply(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 hero = bbs->battleHero;
    s32 heroWon = (bbs->battleState == BOWSER_BATTLE_HERO_WON);
    char buf[96];

    bbs->battleState = BOWSER_BATTLE_NONE;
    bbs->battleHero = -1;
    if (hero < 0 || hero >= BOWSER_HERO_MAX) {
        BowserSquashRelease();
        return;
    }
    /* both are on Bowser's space after the catch */
    BoardCameraMoveSet(1);
    BoardCameraTargetSpaceSet(work->space);
    BoardCameraMotionWait();
    if (heroWon) {
        BowserModeBPAdd(BOWSER_BP_MG_LOSE);
        BoardPlayerMotionShiftSet(hero, 7, 0.0f, 4.0f, HU3D_MOTATTR_NONE); /* cheer */
        HuAudFXPlay(0xF);
        HuAudFXPlay(BOWSER_SE_UPSET); /* v17z57: Bowser grumbles */
        sprintf(buf, "%s beat Bowser in the battle!\nBowser goes back to the start.", BowserHeroName(hero));
        BowserMsg(buf, 90);
        BoardPlayerIdleSet(hero);
        BattleSendHome(-1);
        {
            /* v17v (Kyle): battle bounty, 10 victory coins plus every BP
             * Bowser spent this round. */
            s32 bounty = BOWSER_BOUNTY_COINS + bbs->bpSpent;
            if (bbs->bpSpent > 0) {
                sprintf(buf, "Battle bounty: %d coins!\n(10 + %d BP Bowser spent this round)", bounty, bbs->bpSpent);
            } else {
                sprintf(buf, "Battle bounty: %d victory coins!", bounty);
            }
            BowserMsg(buf, 90);
            BowserGiveCoins(hero, bounty);
        }
        /* the prize */
        BoardCameraMoveSet(1);
        BoardCameraTargetPlayerSet(hero);
        BoardCameraMotionWait();
        BowserSuitTitle();
        BowserSuitGive(hero);
        if (BoardPlayerItemAdd(hero, BOARD_ITEM_BOWSER_SUIT) < 0) {
            if (BowserItemDropChoice(hero) >= 0) {
                BoardPlayerItemAdd(hero, BOARD_ITEM_BOWSER_SUIT);
                sprintf(buf, "%s won a Bowser Suit!\nUse it to block traps and tolls.", BowserHeroName(hero));
                BowserMsg(buf, 120);
            } else {
                BowserMsg("Kept all items.\nNo Bowser Suit.", 90);
            }
        } else {
            sprintf(buf, "%s won a Bowser Suit!\nUse it to block traps and tolls.", BowserHeroName(hero));
            BowserMsg(buf, 120);
        }
        BowserModeEventSet(BOWSER_EVT_BATTLE_WIN, hero);
    } else {
        BoardPlayerMotionShiftSet(hero, 6, 0.0f, 4.0f, HU3D_MOTATTR_NONE); /* shock */
        BowserAct(BOWSER_MOT_LAUGH, 58, 90);
        if (GWStarsGet(hero) > 0) {
            BoardPlayerStarsAdd(hero, -1);
            work->vault_stars++;
            sprintf(buf, "Bowser won the battle\nand stole a Star from %s!", BowserHeroName(hero));
        } else {
            s32 got = BowserTakeCoins(hero, BOWSER_AMBUSH_COINS);

            BowserModeBPAdd(got);
            if (got > 0) {
                sprintf(buf, "Bowser won the battle\nand took %d coin%s from %s!", got, got == 1 ? "" : "s", BowserHeroName(hero));
            } else {
                sprintf(buf, "Bowser won the battle!\n%s had nothing to take.", BowserHeroName(hero));
            }
        }
        BowserMsg(buf, 90);
        BattleSendHome(hero);
        BowserModeBPAdd(BOWSER_BP_MG_WIN);
        BowserModeEventSet(BOWSER_EVT_BATTLE_LOSE, hero);
    }
    work->phase = work->winner ? BOWSER_PHASE_GAME_OVER : BOWSER_PHASE_IDLE;
    BowserModePadLive(0);
    BowserModeSync();
    /* v15: the battle now comes before the round's minigame, so on the last
     * turn the final check runs again with the battle's star counted */
    if (GWSystem.turn >= GWSystem.max_turn && !work->winner) {
        bbs->bossTriggered = 0;
        BowserWinCheck(1);
    } else {
        BowserWinCheck(0);
    }
    if (work->winner) {
        BowserWinAnnounce();
    }
}

void BowserModeMGResult(s32 result)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;

    if (!work->active) {
        return;
    }
    if (bbs->bossTriggered) {
        bbs->bossTriggered = 0;
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            GWPlayerCfg[i].character = bbs->battleCfgBackup[i][0];
            GWPlayerCfg[i].pad_idx = bbs->battleCfgBackup[i][1];
            GWPlayerCfg[i].group = bbs->battleCfgBackup[i][2];
            GWPlayerCfg[i].iscom = bbs->battleCfgBackup[i][3];
            GWPlayerCfg[i].diff = bbs->battleCfgBackup[i][4];
        }
        if (result == 0) {
            BoardPlayerStarsAdd(0, 2);
            BowserModeSync();
            BowserModeEventSet(BOWSER_EVT_BOSS_WIN, work->team_stars);
            BowserWinCheck(0);
            if (!work->winner) {
                BowserGameEnd(1, BOWSER_EVT_HEROES_WIN_GAME, work->team_stars);
            }
        } else {
            BowserModeEventSet(BOWSER_EVT_BOSS_FAIL, 0);
            BowserGameEnd(2, BOWSER_EVT_TIME_UP, work->team_stars);
        }
        work->phase = BOWSER_PHASE_GAME_OVER;
        BowserModePadLive(0);
        return;
    }
    /* v17j: Loser's Penalty. The heroes who lost this round's minigame
     * (no coin_win: knocked out, found, the Doom loser; every hero when
     * Bowser won it outright) pay it when the next round starts. Used up by
     * this minigame either way. */
    if (work->mg_penalty < 3 && bbs) {
        s32 anyWin = 0, mask = 0;
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            if (GWPlayer[i].coin_win > 0) {
                anyWin = 1;
            }
        }
        if (anyWin || result == 1) {
            for (i = 0; i < BOWSER_HERO_MAX; i++) {
                if (GWPlayer[i].coin_win <= 0) {
                    mask |= 1 << i;
                }
            }
        }
        /* v17z10 (Kyle): only the first hero out pays it. If the game
         * did not say who that was, one of the losers is picked at random. */
        if (mask & (mask - 1)) {
            if (bowserFirstOut >= 0 && (mask & (1 << bowserFirstOut))) {
                mask = 1 << bowserFirstOut;
            }
            else {
                s32 n = 0, k;
                for (i = 0; i < BOWSER_HERO_MAX; i++) {
                    if (mask & (1 << i)) {
                        n++;
                    }
                }
                k = BoardRandMod(n);
                for (i = 0; i < BOWSER_HERO_MAX; i++) {
                    if ((mask & (1 << i)) && k-- == 0) {
                        mask = 1 << i;
                        break;
                    }
                }
            }
        }
        bbs->penaltyMask = mask;
        bbs->doomPenalty = work->mg_penalty;
        if (mask) {
            BowserModeEventSet(BOWSER_EVT_PENALTY, mask);
        }
    }
    work->mg_penalty = 0xFF;
    bowserFirstOut = -1;
    if (result == 1) {
        /* v17n (Kyle): only the heroes who lost the minigame pay, not one
         * who survived it (coin_win > 0, e.g. the hero left standing in Hide
         * and Go BOOM!). They pay back on the board, with the coin
         * animation, so everyone sees it (BowserMGLossPay). */
        s32 anyWin = 0;
        BowserModeBPAdd(BOWSER_BP_MG_WIN);
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            if (GWPlayer[i].coin_win > 0) {
                anyWin = 1;
            }
        }
        if (bbs) {
            bbs->lossMask = 0;
            for (i = 0; i < BOWSER_HERO_MAX; i++) {
                if (anyWin && GWPlayer[i].coin_win > 0) {
                    continue;
                }
                if (bbs->penaltyMask & (1 << i)) {
                    continue; /* v17j: they pay the bigger Loser's Penalty instead */
                }
                bbs->lossMask |= 1 << i;
            }
        }
        BowserModeEventSet(BOWSER_EVT_MG_BOWSER_WIN, 0);
    }
    else if (result == 0) {
        BowserModeBPAdd(BOWSER_BP_MG_LOSE);
        BowserModeEventSet(BOWSER_EVT_MG_HEROES_WIN, 0);
        /* v17v survival bonus: see below */
    }
    else {
        BowserModeBPAdd(6);
    }
    /* v17z4 (Kyle): a team win pays the game's normal 10 coins on the
     * results screen. When Bowser wins, a hero still standing (the one he
     * never shot in Hide and Go BOOM!) gets only the BOWSER_SURVIVE_COINS
     * survival bonus, also on the results screen (their coin_win is set to
     * it; resultDll pays coin_win after this). The win streak counts team
     * wins: the second in a row pays BOWSER_STREAK_COINS more, on the board. */
    if (bbs && (result == 0 || result == 1)) {
        s32 mask = 0;
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            if (GWPlayer[i].coin_win > 0) {
                mask |= 1 << i;
            }
            bbs->winCoins[i] = 0;
        }
        bbs->winMask = 0;
        if (result == 1) {
            for (i = 0; i < BOWSER_HERO_MAX; i++) {
                if (mask & (1 << i)) {
                    GWPlayer[i].coin_win = BOWSER_SURVIVE_COINS;
                }
            }
            BowserStreakUpdate(0); /* a loss ends every streak */
        } else {
            if (mask == 0) {
                mask = (1 << BOWSER_HERO_MAX) - 1;
            }
            BowserStreakUpdate(mask);
            /* v17z5 (Kyle): on the results screen, with the win's coins */
            for (i = 0; i < BOWSER_HERO_MAX; i++) {
                if (bbs->streakMask & (1 << i)) {
                    if (GWPlayer[i].coin_win <= 0) {
                        GWPlayer[i].coin_win = 0;
                    }
                    GWPlayer[i].coin_win += BOWSER_STREAK_COINS;
                }
            }
            bbs->streakMask = 0;
        }
    }
    work->phase = work->winner ? BOWSER_PHASE_GAME_OVER : BOWSER_PHASE_IDLE;
    work->mg_no = 0;
    BowserModePadLive(0);
}

/* ==================================================================
 * v10 RUNTIME INSTRUCTION PATCHING
 * ==================================================================
 * The decomp linker assigns fixed section addresses from the original
 * ROM (splits.txt). Every file's .text/.data/.bss sits flush against
 * its neighbour, so adding a single instruction to any vanilla file
 * overflows into the next file, corrupting it. The v9b "separate CU"
 * fix removed the large additions but left small call-site edits in
 * main.c that still overflow into player.c.
 *
 * v10 solves this by keeping every original DOL source file BYTE-FOR-
 * BYTE identical to the vanilla ROM. Instead, at runtime we scan the
 * compiled .text of specific vanilla functions for known `bl <target>`
 * instructions and replace them with `bl <our_wrapper>`, then flush
 * the instruction cache. All wrapper code lives here, in a freely-
 * placed Equivalent compilation unit, so it can grow without limit.
 *
 * Hook points (all in main.c's compiled .text, starting at BoardObjectSetup):
 *   1. CreateBoard:  bl BoardTauntInit      -> bl BowserHook_CreateBoard
 *   2. DestroyBoard: bl BoardModelKillAll   -> bl BowserHook_DestroyBoard
 *   3. MainFunc:     bl BoardStartExec      -> bl BowserHook_BoardStart
 *   4. MainFunc:     bl BoardPlayerPostTurnHookExec
 *                                           -> bl BowserHook_PostTurn
 *   5. MainFunc:     bl BoardMGSetupExec    -> bl BowserHook_MGSetup
 * ================================================================== */

static u32 *BowserFindBL(u32 *start, u32 *end, void *target, s32 nth)
{
    u32 *pc;
    for (pc = start; pc < end; pc++) {
        u32 instr = *pc;
        if ((instr & 0xFC000003) == 0x48000001) {
            s32 offset = (s32)(instr & 0x03FFFFFC);
            if (offset & 0x02000000) {
                offset |= (s32)0xFC000000;
            }
            if ((u32)(uintptr_t)pc + offset == (u32)(uintptr_t)target) {
                if (--nth <= 0) {
                    return pc;
                }
            }
        }
    }
    return NULL;
}

static void BowserPatchBL(u32 *addr, void *new_target)
{
    s32 offset = (s32)((uintptr_t)new_target - (uintptr_t)addr);
    *addr = 0x48000001 | (offset & 0x03FFFFFC);
    DCStoreRange(addr, 4);
    ICInvalidateRange(addr, 4);
}

/* Hook wrappers: each replaces one bl in vanilla code, calls the
 * original target plus Bowser mode logic, in the correct order. The
 * wrapper's signature must match the original call site's register
 * convention (the ABI saves/restores around a bl). */


/* v15e: Bowser's Bigger Blast is a Battle minigame, so the game showed its
 * "Battle Game Results" screen. Called by m440 as it ends: for this one
 * result screen it counts as a normal 4-player game, and the survivors
 * (1st place) get the usual 10 coins. BowserHook_CreateBoard puts the
 * minigame's type back. */
void BowserModeResultStyle(void)
{
    s32 mg = GWSystem.mg_next;
    s32 i;

    if (!bowserModeWork.active || mgInfoTbl[mg].type != 4) {
        return;
    }
    bowserTypeFixMg = mg;
    bowserTypeFixOld = mgInfoTbl[mg].type;
    mgInfoTbl[mg].type = 0;
    for (i = 0; i < 4; i++) {
        GWPlayerCoinWinSet(i, GWPlayerCoinWinGet(i) == 0 ? 10 : 0);
        GWPlayerCoinCollectSet(i, 0);
    }
}

/* v15e: which controllers may move a duel's text on. The story duels let
 * only port 1 (m446 Shy Guy, m447 Boo) or only slot 0's port (m445) do it.
 * In a Bowser battle it is the caught hero, or Bowser (the Koopa Kid's
 * port) when the caught hero is a COM. Outside a Bowser battle the game's
 * own mask is kept. Returns a bit mask of pads 0-3. */
s32 BowserModeDuelPadMask(s32 vanilla)
{
    s32 mask = 0;

    if (!bowserModeWork.active || !bbs || bbs->battleState != BOWSER_BATTLE_LAUNCHED) {
        return vanilla;
    }
    if (!GWPlayerCfg[0].iscom) {
        mask |= 1 << (GWPlayerCfg[0].pad_idx & 3);
    }
    else if (!GWPlayerCfg[1].iscom) {
        mask |= 1 << (GWPlayerCfg[1].pad_idx & 3);
    }
    /* v17z39 (Kyle: Archaeologuess stuck on its first text box, neither
     * the COM nor Bowser moved it on): any controller may move the text on
     * in a Bowser battle, so the hero's, Bowser's own port and a lent port
     * all work, whichever one the game ends up reading */
    (void)mask;
    return 0xF;
}

/* v17z39: 1 in a Bowser battle whose caught hero is a COM. The duel's text
 * then moves on by itself after a second and the rules question is skipped,
 * as in a duel between two COMs (vanilla), so the duel can never stall on
 * a text box. Bowser's controller (or any other) can still press A sooner. */
s32 BowserModeDuelAuto(void)
{
    if (!bowserModeWork.active || !bbs || bbs->battleState != BOWSER_BATTLE_LAUNCHED) {
        return 0;
    }
    return GWPlayerCfg[0].iscom != 0;
}

void BowserHook_CreateBoard(void)
{
    BowserExtraNamesReset(); /* v17z27: the game's own Extra Room names back */
    if (bowserTypeFixMg >= 0) {
        mgInfoTbl[bowserTypeFixMg].type = bowserTypeFixOld;
        bowserTypeFixMg = -1;
    }
    BowserModeDuelSeatSet(0);
    BowserMp7RowBack(); /* after the type: the whole row */
    BowserMp7GuestsBack();
    if (bowserModeWork.active && bbs && bbs->battleState != BOWSER_BATTLE_NONE) {
        _ClearFlag(0x10002U); /* see BowserMGTransFunc: a battle, not a round end */
    }
    if (!_CheckFlag(FLAG_ID_MAKE(1, 1))) {
        BowserModeBoardReset(GWSystem.board);
    }
    BoardTauntInit();
    BowserModeBoardCreate();
    /* v17z119 (Kyle: after a minigame you could see the heroes swap into the suit): the suits are
     * made here, while the screen is still dark, not at the first hero's turn */
    if (bowserModeWork.active && bbs && _CheckFlag(FLAG_ID_MAKE(1, 1))) {
        BowserSuitVisualSync();
    }
}

void BowserHook_DestroyBoard(void)
{
    BowserModeBoardDestroy();
    BoardModelKillAll();
}

void BowserHook_BoardStart(void)
{
    /* v12: always the game's own start ceremony. It already handles
     * all-COM games (BoardWinStartComKeySet feeds A to every port). */
    BoardStartExec();
    BowserModeIntroExec();
}

void BowserHook_PostTurn(s32 player)
{
    BoardPlayerPostTurnHookExec(player);
    if (bowserModeWork.active && bbs && player >= 0 && player < BOWSER_HERO_MAX && bbs->suitTurns[player] > 0) {
        /* v17z90 (Kyle): the suit wears off as its wearer's turn ends */
        if (--bbs->suitTurns[player] == 0) {
            BowserSuitVisualSync(); /* back to the hero's own model */
            HuAudFXPlay(0x313);
            BowserMsg("The Bowser Suit wore off.", 60);
        }
    }
    if (bowserModeWork.active) {
        BowserModeBoardSync();
        if (player == 3) {
            BowserModeTurnExec();
        }
    }
}

/* Hook 6: the main boards' "bl BoardPlayerTurnExec" in MainFunc (the 2nd
 * one in main.c; the 1st is the bonus boards' loop). The screen is faded in
 * and the camera is on hero i. */
void BowserHook_PlayerTurn(s32 player)
{
    if (bowserModeWork.active && bbs
        && (bbs->battleState == BOWSER_BATTLE_HERO_WON || bbs->battleState == BOWSER_BATTLE_BOWSER_WON)) {
        /* v15: back from Bowser's battle, which came after every hero and
         * Bowser had moved. Settle it, then play the round's minigame: the
         * battle no longer replaces it. */
        BowserBattleApply();
        HuPrcSleep(30);
        if (!BowserLaunchMG(0)) { /* the hero 4 slot: the screen is showing */
            BoardMGSetupExec(); /* the game's own roulette */
        }
        HuPrcSleep(-1); /* the board is closing; same as MainFunc */
    }
    BowserModeResumePair(); /* QA3: the first turn after loading a saved Bowser game */
    if (bowserModeWork.active && bbs) {
        BowserSuitVisualSync(); /* v17q: suits come back with the board */
    }
    if (bowserModeWork.active && bbs && player == 0 && bbs->winMask) {
        BowserMGWinPay();
    }
    if (bowserModeWork.active && bbs && player == 0 && bbs->lossMask) {
        BowserMGLossPay();
    }
    if (bowserModeWork.active && bbs && player == 0 && bbs->penaltyMask) {
        BowserDoomPay();
    }
    if (bowserModeWork.active && bbs && bbs->pieceMdl != -1 && player == 0 && !bowserModeWork.winner) {
        BowserGoalRound();
    }
    if (bowserModeWork.active && bbs && player == 0 && !bowserModeWork.winner) {
        bbs->bpSpent = 0; /* v17v: a new round; the battle (if any) was settled above */
        BowserLuckyPick(); /* v17x: once, at the first round */
        BowserVendorRound();
    }
    BowserModeBoardRecheck();
    bowserAsideOn = 1; /* v17z90: he makes room on a shared space during the hero's turn */
    BoardPlayerTurnExec(player);
    bowserAsideOn = 0;
}

/* ---- v14: hooks into the heroes' own turn ---------------------------------
 * v10 moved Bowser Mode out of the game's own files, and the calls that
 * v8 had added to space.c, player.c, star.c and item.c went with it. Since
 * then nothing ever called BowserModeHeroLand (hidden traps, BP for red and
 * Bowser spaces), BowserModeHeroPass (Thwomp toll), BowserModeBowserSpace
 * (Bowser's Gift), BowserModeVaultKey, the Star Tax price or the Bowser
 * Suit item. These wrappers put them back the same way as hooks 1-6: one bl
 * each, inside the one vanilla function that should call them. */

/* player.c BoardPlayerTurnMoveExec: the hero stopped on his last space. */
void BowserHook_SpaceLand(s32 player, s32 space)
{
    if (bowserModeWork.active && bbs) {
        BowserVendorCheck(player, space); /* v17v */
        BowserRescueCheck(player, space); /* v17v */
        BowserLuckyCheck(player, space); /* v17x */
        BowserModeHeroLand(player, space);
    }
    BoardSpaceLandExec(player, space);
}

/* player.c BoardPlayerTurnMoveExec: the hero just stepped onto a space
 * (space_curr is already the new one). */
#define BOWSER_MEGA_COINS 5

/* v15f: a hero made big by a Mega Mushroom jumps onto Bowser's space and
 * squashes him flat, the way a Mega hero squashes other heroes (player.c
 * MegaPlayerPassFunc / MegaSquishFunc): the squish sound, Bowser stays
 * flat while the coins come out of him, then pops back up. */
static void BowserMegaSquash(s32 player)
{
    Vec pos;
    s32 i;
    s8 chg;
    char buf[96];

    if (bbs->pieceMdl == -1) {
        return;
    }
    HuAudFXPlay(798);
    HuAudFXPlay(829);
    for (i = 1; i <= 6; i++) {
        float t = i / 6.0f;
        BoardModelScaleSet(bbs->pieceMdl, BOWSER_PIECE_SCALE * (1.0f + 0.35f * t), BOWSER_PIECE_SCALE * (1.0f - 0.9f * t),
            BOWSER_PIECE_SCALE * (1.0f + 0.35f * t));
        HuPrcVSleep();
    }
    HuPrcSleep(20);
    BoardModelPosGet(bbs->pieceMdl, &pos);
    pos.y += 250.0f;
    chg = BoardCoinChgCreate(&pos, -BOWSER_MEGA_COINS);
    for (i = 0; i < BOWSER_MEGA_COINS; i++) {
        BoardPlayerCoinsAdd(player, 1);
        HuAudFXPlay(14);
        HuPrcSleep(4);
    }
    HuAudFXPlay(15);
    for (i = 0; i < 90 && chg >= 0 && !BoardCoinChgKillCheck(chg); i++) {
        HuPrcVSleep();
    }
    for (i = 1; i <= 10; i++) {
        float t = i / 10.0f;
        BoardModelScaleSet(bbs->pieceMdl, BOWSER_PIECE_SCALE * (1.35f - 0.35f * t),
            BOWSER_PIECE_SCALE * (0.1f + 0.9f * t + 0.25f * sind(180.0f * t)), BOWSER_PIECE_SCALE * (1.35f - 0.35f * t));
        HuPrcVSleep();
    }
    BoardModelScaleSet(bbs->pieceMdl, BOWSER_PIECE_SCALE, BOWSER_PIECE_SCALE, BOWSER_PIECE_SCALE);
    /* v17z90 (Kyle): no text box, as when a big hero flattens a hero */
    (void)buf;
    BowserModeSync();
}

/* The Mega hero's jump onto a space, copied from MegaPlayerPassFunc. */
static void BowserMegaJump(s32 player, s32 space)
{
    Vec from, to, step;
    float f, prevY;
    s32 falling = 0;

    BoardPlayerPosGet(player, &from);
    BoardSpacePosGet(0, space, &to);
    from.y += (to.y > from.y) ? 300.0f : 200.0f;
    VECSubtract(&to, &from, &step);
    step.x /= 60.0f;
    step.z /= 60.0f;
    BoardPlayerRotYSet(player, 90.0 - atan2d(step.z, step.x));
    BoardPlayerMotionShiftSet(player, 4, 0, 8, HU3D_MOTATTR_NONE);
    HuPrcSleep(8);
    for (f = 0; f < 60.0f; f++) {
        prevY = from.y;
        from.x += step.x;
        from.z += step.z;
        from.y += 10.0f + (0.9f * (-0.020416668f * f * f));
        if (prevY > from.y) {
            falling = 1;
        }
        if (from.y <= to.y) {
            from.y = to.y;
            BoardPlayerMotionShiftSet(player, 5, 0, 4, HU3D_MOTATTR_NONE);
        }
        BoardPlayerPosSetV(player, &from);
        HuPrcVSleep();
    }
    (void)falling;
    BoardCameraQuakeSet(30, 500.0f);
    omVibrate(0, 12, 4, 2);
    omVibrate(1, 12, 4, 2);
    omVibrate(2, 12, 4, 2);
    omVibrate(3, 12, 4, 2);
    BoardPlayerIdleSet(player);
}

/* Hook 19: player.c BoardPlayerTurnMoveExec, "bl MegaPlayerPassFunc" (the
 * Mega hero's jump onto heroes, before each step). When Bowser is on the
 * next space the Mega hero jumps onto it too and squashes him. Returns
 * nonzero when the hero already got there by jumping. */
s32 (*bowserMegaPassOrig)(s32 player, s32 space) = NULL; /* MegaPlayerPassFunc, set with the hook */
s32 BowserHook_MegaPass(s32 player, s32 space)
{
    s32 (*orig)(s32, s32) = bowserMegaPassOrig;
    s32 heroHere = 0;
    s32 i;

    if (!bowserModeWork.active || !bbs || bbs->pieceMdl == -1 || space != bowserModeWork.space
        || BoardPlayerSizeGet(player) != 2 || GWPlayer[player].bowser_suit) {
        return orig(player, space);
    }
    for (i = 0; i < 4; i++) {
        if (i != player && GWPlayer[i].space_curr == space) {
            heroHere = 1;
        }
    }
    BowserPiecePlace(space); /* v17z90: in the middle of the space for the stomp */
    bowserAsideHold = 30;
    if (heroHere) {
        orig(player, space); /* the game's own jump, squashing those heroes */
    }
    else {
        BowserMegaJump(player, space);
    }
    BowserMegaSquash(player);
    return 1;
}

s32 BowserHook_WalkEvent(void)
{
    s32 player = GWSystem.player_curr;
    if (bowserModeWork.active && bbs && player >= 0 && player < BOWSER_HERO_MAX) {
        BowserModeHeroPass(player, GWPlayer[player].space_curr);
        BowserVendorCheck(player, GWPlayer[player].space_curr); /* v17v */
    }
    return BoardSpaceWalkEventExec();
}

/* space.c BoardSpaceLandExec: a hero landed on a Bowser space. */
void BowserHook_BowserSpace(s32 player, s32 space)
{
    if (bowserModeWork.active && bbs) {
        /* v16: FLAG(1,3) = back from a Bowser space minigame: the game's own
         * Bowser event finishes it (the penalty), no new choice. */
        if (!_CheckFlag(FLAG_ID_MAKE(1, 3)) && BowserModeBowserSpace(player, space)) {
            return; /* Bowser's Gift replaced the vanilla Bowser event */
        }
        if (bbs->pieceMdl != -1) {
            BoardModelVisibilitySet(bbs->pieceMdl, 0); /* one Bowser on screen */
        }
        BoardBowserExec(player, space);
        if (bbs->pieceMdl != -1) {
            BoardModelVisibilitySet(bbs->pieceMdl, 1);
        }
        if (bowserModeWork.mg_style == BOWSER_STYLE_DOOM && !_CheckFlag(FLAG_ID_MAKE(1, 3))) {
            /* the event ended without the minigame (should not happen) */
            bowserModeWork.mg_style = BOWSER_STYLE_NONE;
            bowserModeWork.mg_no = 0;
            bbs->doomForce = 0;
        }
        bowserModeWork.phase = bowserModeWork.winner ? BOWSER_PHASE_GAME_OVER : BOWSER_PHASE_IDLE;
        BowserModeSync();
        return;
    }
    BoardBowserExec(player, space);
}

/* ---- v16: Bowser space minigames (Doom games) ----------------------------
 * The game's own Bowser event (bowser.c) plays them: Bowser appears, picks
 * one of Darts of Doom (m435), Fruits of Doom (m436), Balloon of Doom (m437)
 * and a penalty (all coins, half the coins, all items) at random, and after
 * the minigame the loser pays it. In Bowser Mode those random picks are
 * Bowser's: the BoardRandMod calls in three bowser.c functions are hooked
 * (bl patch, same as the other hooks) and answer with his choices while
 * bbs->doomForce is set. bowser.c builds byte-for-byte, so the functions
 * sit at fixed offsets from BoardBowserExec (symbols.txt):
 *   ExecBowser        +0x144  size 0x28C  (BoardRandMod(100) < 20 = Bowser, not a Koopa Kid)
 *   ExecBowserGame    +0xAE0  size 0x250  (BoardRandMod(3) = which minigame)
 *   ConfigBowserEvent +0x2A74 size 0x160  (BoardRandMod(100) < 70 = minigame, BoardRandMod(3) = penalty) */
#define BOWSER_EXECBOWSER_OFS 0x144
#define BOWSER_EXECBOWSER_SIZE 0x28C
#define BOWSER_EXECGAME_OFS 0xAE0
#define BOWSER_EXECGAME_SIZE 0x250
#define BOWSER_CONFIGEVENT_OFS 0x2A74
#define BOWSER_CONFIGEVENT_SIZE 0x160

static s32 BowserPlanAsk(s32 step, s32 count)
{
    BowserModeWork *work = &bowserModeWork;
    s32 cmd, pick;

    work->mg_plan_step = step;
    work->choice_count = count;
    cmd = BowserWaitCmd(BOWSER_PHASE_MG_PLAN, BOWSER_CMD_CHOOSE, BOWSER_WAIT_MG_PLAN);
    pick = (cmd == BOWSER_CMD_CHOOSE && bowserCmdArg0 < count) ? bowserCmdArg0 : (s32)BoardRandMod(count);
    work->choice_count = 0;
    work->mg_plan_step = 0;
    return pick;
}

/* v17e: the round's Doom game 'which' (0 Darts, 1 Fruits, 2 Balloon).
 * Bowser picks the loser's penalty and the game's twist before it starts. */
static void BowserDoomAsk(s32 which)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;

    for (i = 0; i < 8; i++) {
        work->mg_plan[i] = 0xFF;
    }
    work->mg_no = 435 + which;
    work->mg_style = BOWSER_STYLE_DOOM;
    strncpy(bbs->msgBuf, "Bowser is plotting his minigame...", sizeof(bbs->msgBuf));
    BowserWinOpen();
    /* v17j: no penalty question any more (Kyle): a Doom game in the round
     * rotation is a normal minigame. Only the Loser's Penalty power (any
     * round minigame) makes its loser pay. Bowser still sets the twist. */
    if (which == 1) {
        work->mg_plan[1] = BowserPlanAsk(2, 8); /* Fruits: the fruit he will not eat */
    }
    else if (which == 2) {
        work->mg_plan[1] = BowserPlanAsk(3, 7); /* Balloon: pops at 24 + 4n air (v17k) */
    }
    else {
        work->mg_plan[1] = BowserPlanAsk(4, 3); /* Darts: how fast the targets move */
    }
    BowserWinClose();
}

u32 BowserHook_RandEvent(u32 value)
{
    if (bowserModeWork.active && bbs && bbs->doomForce && value == 100) {
        return 0; /* Bowser himself, not a Koopa Kid */
    }
    return BoardRandMod(value);
}

u32 BowserHook_RandConfig(u32 value)
{
    if (bowserModeWork.active && bbs && bbs->doomForce) {
        if (value == 100) {
            return 0; /* the minigame event (v17e: no longer used, doomForce stays 0) */
        }
        if (value == 3 && bowserModeWork.mg_plan[0] < 3) {
            return bowserModeWork.mg_plan[0]; /* the penalty */
        }
    }
    return BoardRandMod(value);
}

u32 BowserHook_RandGame(u32 value)
{
    if (bowserModeWork.active && bbs && bbs->doomForce && value == 3 && bowserModeWork.mg_no >= 435
        && bowserModeWork.mg_no <= 437) {
        bbs->doomForce = 0;
        bowserModeWork.phase = BOWSER_PHASE_MG_WAIT;
        return bowserModeWork.mg_no - 435;
    }
    return BoardRandMod(value);
}

/* resultDll, after the round's Doom minigame: the game gave its loser
 * coin_win 1. v17j: scored like a normal minigame, the other three heroes
 * win 10 coins each. The loser only pays if Bowser bought the Loser's
 * Penalty (BowserModeMGResult marks them, BowserDoomPay collects). */
void BowserModeDoomReturn(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i, loser = -1;

    if (!work->active || bbs == NULL || work->mg_style != BOWSER_STYLE_DOOM) {
        return;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (GWPlayerCoinWinGet(i) == 1) {
            loser = i;
        }
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        GWPlayer[i].coin_win = (i == loser || loser < 0) ? 0 : 10;
    }
    work->mg_style = BOWSER_STYLE_NONE;
    work->mg_pending = 0;
    BowserModeMGResult(2);
    /* v17z5 (Kyle: every minigame coin on the results screen): a Doom game
     * is a Bowser minigame (type 3), and resultDll skips the results screen
     * for those. In Bowser Mode it now shows it, the way BowserModeResultStyle
     * does for Bowser's Bigger Blast: the type reads as a normal 4-player game
     * until the board is back (BowserHook_CreateBoard puts it back). The
     * winners' 10 coins, the win streak and a coin Loser's Penalty are all
     * paid there. */
    {
        s32 mask = 0;
        s32 mg = GWSystem.mg_next;
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            if (GWPlayer[i].coin_win > 0) {
                mask |= 1 << i;
            }
        }
        BowserStreakUpdate(mask);
        for (i = 0; i < BOWSER_HERO_MAX; i++) {
            if (bbs->streakMask & (1 << i)) {
                GWPlayer[i].coin_win += BOWSER_STREAK_COINS;
            }
            bbs->winCoins[i] = 0;
        }
        bbs->streakMask = 0;
        bbs->winMask = 0;
        if (mgInfoTbl[mg].type == 3 && bowserTypeFixMg < 0) {
            bowserTypeFixMg = mg;
            bowserTypeFixOld = mgInfoTbl[mg].type;
            mgInfoTbl[mg].type = 0;
        }
    }
    if (loser >= 0 && !(bbs->penaltyMask & (1 << loser))) {
        BowserModeEventSet(BOWSER_EVT_DOOM_FREE, loser);
    }
}

static const char *bowserPenaltyText[] = {
    "Coins lost to Bowser: %d (all)", "Coins lost to Bowser: %d (half)", "Bowser destroyed all their items!"
};

/* v17r: back on the board after a minigame: coins the results screen
 * could not pay. Doom game survivors (no results screen) get 10 + the
 * survival bonus; v17v: after a round minigame, every hero still standing
 * gets the survival bonus. Coin pop-up over each hero's head. */
static void BowserGiveCoins(s32 hero, s32 amount)
{
    s32 i;
    s8 chg;
    Vec pos;

    if (hero < 0 || hero >= BOWSER_HERO_MAX || amount <= 0) {
        return;
    }
    BoardCameraMoveSet(1);
    BoardCameraTargetPlayerSet(hero);
    BoardCameraMotionWait();
    BoardPlayerPosGet(hero, &pos);
    pos.y += 250.0f;
    chg = BoardCoinChgCreate(&pos, amount);
    for (i = 0; i < amount; i++) {
        BoardPlayerCoinsAdd(hero, 1);
        HuAudFXPlay(7);
        HuPrcSleep(4);
    }
    HuAudFXPlay(15);
    for (i = 0; i < 90 && chg >= 0 && !BoardCoinChgKillCheck(chg); i++) {
        HuPrcVSleep();
    }
}

static void BowserMGWinPay(void)
{
    s32 mask = bbs->winMask;
    s32 hero;
    char buf[96];

    bbs->winMask = 0;
    if (!mask) {
        return;
    }
    if (bbs->winKind == BOWSER_WIN_STREAK) {
        sprintf(buf, "Win streak!\n%d bonus coins for 2 wins in a row.", BOWSER_STREAK_COINS);
    } else {
        sprintf(buf, "The Doom minigame winners\nget 10 coins each!");
    }
    BowserMsg(buf, 90);
    for (hero = 0; hero < BOWSER_HERO_MAX; hero++) {
        if (!(mask & (1 << hero)) || bbs->winCoins[hero] <= 0) {
            continue;
        }
        BowserGiveCoins(hero, bbs->winCoins[hero]);
        if (bbs->streakMask & (1 << hero)) {
            sprintf(buf, "%s got %d coins!\n(%d for 2 wins in a row)", BowserHeroName(hero), bbs->winCoins[hero],
                BOWSER_STREAK_COINS);
        } else {
            sprintf(buf, "%s got %d coins!", BowserHeroName(hero), bbs->winCoins[hero]);
        }
        BowserMsg(buf, 45);
        bbs->winCoins[hero] = 0;
    }
    bbs->streakMask = 0;
    BowserModeSync();
}

/* ---- v17v: hero coin rewards ---------------------------------------------
 * Rescue reward: a hero who lands on a space where another hero has no
 * coins helps them out, and both get BOWSER_RESCUE_COINS.
 * Toad vendor: every BOWSER_VENDOR_EVERY rounds a Toad (DATADIR_BGUEST 0,
 * the Toad of Toad's Midway Madness, idle motion BGUEST 1) appears on a
 * random blue space. The first hero to pass or land there gets
 * BOWSER_VENDOR_COINS and he leaves. He stays until someone reaches him. */
/* v17x momentum streak: a hero who wins (survives) 2 minigames in a row
 * gets BOWSER_STREAK_COINS more with the second win; the count starts over
 * then. A loss resets it. mask = this minigame's winners, already in
 * winMask/winCoins. */
static void BowserStreakUpdate(s32 mask)
{
    s32 i;

    bbs->streakMask = 0;
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (!(mask & (1 << i))) {
            bbs->streak[i] = 0;
            continue;
        }
        if (++bbs->streak[i] >= 2) {
            bbs->streak[i] = 0;
            bbs->winCoins[i] += BOWSER_STREAK_COINS;
            bbs->streakMask |= 1 << i;
        }
    }
}

/* v17x lucky spaces: BOWSER_LUCKY_MAX blue spaces (never a star space) are
 * picked at the first round. A hero who stops on one gets 5-10 coins on
 * top of the blue space's 3. They stay lucky all game. They have no mark
 * on the board: the heroes find them by landing there. */
static void BowserLuckyPick(void)
{
    s32 i, j, tries, space, count, dupe;

    if (bbs->luckySpace[0] != 0) {
        return;
    }
    count = BoardSpaceCountGet(0);
    for (i = 0; i < BOWSER_LUCKY_MAX; i++) {
        for (tries = 0; tries < 200; tries++) {
            space = 1 + BoardRandMod(count);
            dupe = 0;
            for (j = 0; j < i; j++) {
                if (bbs->luckySpace[j] == space) {
                    dupe = 1;
                }
            }
            if (!dupe && BowserStartCandidate(space) && space != bowserModeWork.space) {
                bbs->luckySpace[i] = space;
                break;
            }
        }
    }
}

static void BowserLuckyCheck(s32 player, s32 space)
{
    s32 i, amount;
    char buf[96];

    if (player < 0 || player >= BOWSER_HERO_MAX || space <= 0) {
        return;
    }
    for (i = 0; i < BOWSER_LUCKY_MAX; i++) {
        if (bbs->luckySpace[i] == space) {
            break;
        }
    }
    if (i >= BOWSER_LUCKY_MAX) {
        return;
    }
    amount = BOWSER_LUCKY_MIN + BoardRandMod(BOWSER_LUCKY_RANGE);
    HuAudFXPlay(0x30C); /* v17z57: the hidden block chime, not the Koopa Kid laugh */
    sprintf(buf, "Lucky space!\n%s finds %d coins.", BowserHeroName(player), amount);
    BowserMsg(buf, 90);
    BowserGiveCoins(player, amount);
    BowserModeSync();
}

static void BowserRescueCheck(s32 player, s32 space)
{
    s32 i, friendHero = -1;
    char buf[96];

    if (player < 0 || player >= BOWSER_HERO_MAX || space <= 0) {
        return;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        if (i != player && GWPlayer[i].space_curr == space && BoardPlayerCoinsGet(i) == 0) {
            friendHero = i;
            break;
        }
    }
    if (friendHero < 0) {
        return;
    }
    sprintf(buf, "%s came to the rescue!\n%s and %s\nget %d coins each.", BowserHeroName(player),
        BowserHeroName(player), BowserHeroName(friendHero), BOWSER_RESCUE_COINS);
    BowserMsg(buf, 90);
    BowserGiveCoins(friendHero, BOWSER_RESCUE_COINS);
    BowserGiveCoins(player, BOWSER_RESCUE_COINS);
    BowserModeSync();
}

/* v17z57 (Kyle): the vendor speaks with Toad's voice. If a board's sound
 * set has no Toad clip the play fails (negative) and he stays quiet, so
 * there is never a Koopa Kid sound for him. */
static void BowserToadVoice(void)
{
    HuAudFXPlay(BOWSER_SE_TOAD);
}

static s32 bowserVendorMotTbl[] = { DATA_MAKE_NUM(DATADIR_BGUEST, 1), -1 };

static void BowserVendorShow(void)
{
    Vec pos;

    if (bbs->vendorSpace <= 0) {
        return;
    }
    if (bbs->vendorMdl == -1) {
        bbs->vendorMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BGUEST, 0), bowserVendorMotTbl, 0);
        if (bbs->vendorMdl == -1) {
            return;
        }
        BoardModelMotionStart(bbs->vendorMdl, 1, HU3D_MOTATTR_LOOP);
    }
    BoardSpacePosGet(0, bbs->vendorSpace, &pos);
    BoardModelPosSetV(bbs->vendorMdl, &pos);
    BoardModelRotSet(bbs->vendorMdl, 0.0f, 0.0f, 0.0f);
    BoardModelScaleSet(bbs->vendorMdl, 1.0f, 1.0f, 1.0f);
    BoardModelVisibilitySet(bbs->vendorMdl, 1);
}

static void BowserVendorKill(void)
{
    bbs->vendorSpace = 0;
    if (bbs->vendorMdl != -1) {
        BoardModelKill(bbs->vendorMdl);
        bbs->vendorMdl = -1;
    }
}

/* Start of a round (first hero's turn). */
static void BowserVendorRound(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 count, space, tries, turn = GWSystem.turn;

    if (bbs->vendorSpace > 0 || turn < BOWSER_VENDOR_EVERY || turn % BOWSER_VENDOR_EVERY != 0
        || bbs->vendorRound == turn) {
        return;
    }
    bbs->vendorRound = turn;
    count = BoardSpaceCountGet(0);
    for (tries = 0; tries < 200; tries++) {
        space = 1 + BoardRandMod(count);
        if (BowserStartCandidate(space) && space != work->space && space != work->thwomp_space) {
            break;
        }
    }
    if (tries >= 200) {
        return;
    }
    bbs->vendorSpace = space;
    BowserVendorShow();
    BoardCameraMoveSet(1);
    BoardCameraTargetSpaceSet(space);
    BoardCameraMotionWait();
    HuAudFXPlay(0x30C); /* v17z57: chime + Toad's voice, not the Koopa Kid laugh */
    BowserToadVoice();
    {
        char buf[96];
        sprintf(buf, "A Toad vendor showed up!\nThe first hero to reach him gets %d coins.", BOWSER_VENDOR_COINS);
        BowserMsg(buf, 120);
    }
    BoardCameraMoveSet(1);
    BoardCameraTargetPlayerSet(0);
    BoardCameraMotionWait();
}

/* QA5: what stands on the board after the board changed it: Mario Party 6's day and night swap space types and
 * ways, Bowser Time and Sink Island take an island away, and Mario Party 5's Bowser Capsule turns a space into a
 * Bowser Space (a trap there would hit the hero twice). Nothing is shown: a trap is secret, and Bowser gets its
 * charge and points back. */
void BowserModeBoardRecheck(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i, type, space;

    if (!work->active || bbs == NULL) {
        return;
    }
    for (i = 0; i < BOWSER_TRAP_MAX; i++) {
        space = work->trap_space[i];
        if (space == 0) {
            continue;
        }
        type = BoardSpaceTypeGet(0, space);
        /* 8 = the Star stands there for now, the space under it comes back */
        if ((type == 1 || type == 2 || type == 8) && !BowserSpaceGone(space)) {
            continue;
        }
        work->trap_space[i] = 0;
        BowserModeBPAdd(BOWSER_COST_TRAP);
        if (work->trap_charges < BOWSER_TRAP_CHARGES_MAX) {
            work->trap_charges++;
        }
    }
    if (work->thwomp_space > 0 && BowserSpaceGone(work->thwomp_space)) {
        work->thwomp_space = 0;
        ThwompVis(0);
        ThwompUnload();
        BowserModeBPAdd(BOWSER_COST_THWOMP);
    }
    if (bbs->vendorSpace > 0 && BowserSpaceGone(bbs->vendorSpace)) {
        BowserVendorKill(); /* another one comes in a later round */
    }
    for (i = 0; i < BOWSER_LUCKY_MAX; i++) {
        if (bbs->luckySpace[i] > 0 && BowserSpaceGone(bbs->luckySpace[i])) {
            bbs->luckySpace[i] = BowserNearestOpen(bbs->luckySpace[i]);
        }
    }
    if (work->space > 0 && work->phase == BOWSER_PHASE_IDLE && BowserSpaceGone(work->space)) {
        space = BowserNearestOpen(work->space);
        if (space > 0) {
            work->space = space;
            BowserPiecePlace(space);
            bowserLastSpace = 0;
            bowserLastBack = 0;
        }
    }
    BowserPublishSpaces();
    BowserModeSync();
}

/* A hero passed or landed on a space. */
static void BowserVendorCheck(s32 player, s32 space)
{
    char buf[96];

    if (bbs->vendorSpace <= 0 || space != bbs->vendorSpace || player < 0 || player >= BOWSER_HERO_MAX) {
        return;
    }
    BoardPlayerIdleSet(player); /* v17z16: stand still for the vendor */
    BowserVendorKill();
    BowserToadVoice(); /* v17z57 */
    sprintf(buf, "The Toad vendor gives\n%s %d coins!", BowserHeroName(player), BOWSER_VENDOR_COINS);
    BowserMsg(buf, 90);
    BowserGiveCoins(player, BOWSER_VENDOR_COINS);
    BowserModeSync();
}

/* v17o, resultDll: the coins hero 'player' loses to Bowser for this
 * minigame (0 if none), so the results screen can show it. */
s32 BowserModeMGLossGet(s32 player)
{
    s32 coins;

    if (!bowserModeWork.active || bbs == NULL || player < 0 || player >= BOWSER_HERO_MAX) {
        return 0;
    }
    coins = GWPlayer[player].coins;
    /* v17z3 (Kyle): a coin Loser's Penalty is paid on the results screen
     * too (all or half of what they hold after the minigame's coins). The
     * item penalty stays on the board. */
    if ((bbs->penaltyMask & (1 << player)) && bbs->doomPenalty < 2) {
        return (bbs->doomPenalty == 1) ? coins / 2 : coins;
    }
    if (!(bbs->lossMask & (1 << player))) {
        return 0;
    }
    {
        s32 lose = (bowserLossCoins >= 0) ? bowserLossCoins : BOWSER_MG_LOSS_COINS;
        return (coins > lose) ? lose : coins;
    }
}

/* v17z41, minigame code: each losing hero pays 'coins' this time (Panel
 * Panic: 10 when Bowser won, 5 when another player won). who: 0 Bowser
 * won, 1 nobody or a non-hero, non-Bowser player won. */
void BowserModeMGLossSet(s32 coins, s32 who)
{
    bowserLossCoins = (coins < 0) ? -1 : (coins > 100 ? 100 : coins);
    bowserLossWho = who;
}

/* v17o, resultDll: the results screen took the coins, so the board must not
 * take them again (BowserMGLossPay stays as the fallback, e.g. when the
 * results screen is skipped). */
void BowserModeMGLossTake(void)
{
    s32 i, loss;

    if (!bowserModeWork.active || bbs == NULL) {
        return;
    }
    for (i = 0; i < BOWSER_HERO_MAX; i++) {
        loss = BowserModeMGLossGet(i);
        GWPlayer[i].coins -= loss;
        if ((bbs->penaltyMask & (1 << i)) && bbs->doomPenalty < 2) {
            BowserModeBPAdd(loss); /* v17z3: Bowser gets them, as on the board */
            bbs->penaltyMask &= ~(1 << i); /* paid: the board must not take it again */
        }
    }
    bbs->lossMask = 0;
    bowserLossCoins = -1; /* v17z41 */
    bowserLossWho = 0;
}

/* v17n: back on the board after Bowser won a round minigame: each hero
 * who lost it pays BOWSER_MG_LOSS_COINS, with the board's coin-loss pop-up
 * over their head so the heroes see it happen. */
static void BowserMGLossPay(void)
{
    s32 mask = bbs->lossMask;
    s32 hero, got, i;
    s32 lose = (bowserLossCoins >= 0) ? bowserLossCoins : BOWSER_MG_LOSS_COINS; /* v17z41 */
    s8 chg;
    Vec pos;
    char buf[96];

    bbs->lossMask = 0;
    bowserLossCoins = -1;
    if (!mask || lose <= 0) {
        bowserLossWho = 0;
        return;
    }
    HuAudFXPlay(BOWSER_SE_LAUGH); /* v17z57: was the Koopa Kid laugh */
    BowserMsg(bowserLossWho ? "No hero won the minigame.\nThe heroes pay up!" : "Bowser won the minigame.\nThe losers pay up!", 90);
    bowserLossWho = 0;
    for (hero = 0; hero < BOWSER_HERO_MAX; hero++) {
        if (!(mask & (1 << hero))) {
            continue;
        }
        got = BoardPlayerCoinsGet(hero);
        if (got > lose) {
            got = lose;
        }
        BoardCameraMoveSet(1);
        BoardCameraTargetPlayerSet(hero);
        BoardCameraMotionWait();
        if (got <= 0) {
            sprintf(buf, "%s had no coins to lose.", BowserHeroName(hero));
            BowserMsg(buf, 60);
            continue;
        }
        BoardPlayerMotionShiftSet(hero, 6, 0.0f, 4.0f, HU3D_MOTATTR_NONE); /* shock */
        BoardPlayerPosGet(hero, &pos);
        pos.y += 250.0f;
        chg = BoardCoinChgCreate(&pos, -got);
        for (i = 0; i < got; i++) {
            BoardPlayerCoinsAdd(hero, -1);
            HuAudFXPlay(14);
            HuPrcSleep(6);
        }
        HuAudFXPlay(15);
        for (i = 0; i < 90 && chg >= 0 && !BoardCoinChgKillCheck(chg); i++) {
            HuPrcVSleep();
        }
        BoardPlayerIdleSet(hero);
        sprintf(buf, "%s lost %d coin%s.", BowserHeroName(hero), got, got == 1 ? "" : "s");
        BowserMsg(buf, 60);
    }
    BowserModeSync();
}

/* v17e/v17j: start of the round after a minigame where Bowser's Loser's
 * Penalty was on: every hero marked in penaltyMask pays it. */
static void BowserDoomPay(void)
{
    s32 mask = bbs->penaltyMask;
    s32 hero, got;
    char buf[128];

    bbs->penaltyMask = 0;
    for (hero = 0; hero < BOWSER_HERO_MAX; hero++) {
        if (!(mask & (1 << hero))) {
            continue;
        }
        got = 0;
        BoardCameraMoveSet(1);
        BoardCameraTargetPlayerSet(hero);
        BoardCameraMotionWait();
        BoardPlayerMotionShiftSet(hero, 6, 0.0f, 4.0f, HU3D_MOTATTR_NONE); /* shock */
        if (bbs->doomPenalty == 2) {
            while (BowserTakeItem(hero)) {
                got++;
            }
            if (got) {
                sprintf(buf, "Loser's Penalty!\n%s lost the minigame.\n%s", BowserHeroName(hero), bowserPenaltyText[2]);
            }
            else {
                sprintf(buf, "Loser's Penalty!\n%s lost the minigame\nbut had no items to lose.", BowserHeroName(hero));
            }
        }
        else {
            s32 coins = BoardPlayerCoinsGet(hero);
            if (bbs->doomPenalty == 1) {
                coins = coins / 2;
            }
            got = BowserTakeCoins(hero, coins);
            BowserModeBPAdd(got);
            if (got > 0) {
                sprintf(buf, "Loser's Penalty!\n%s lost the minigame.\n", BowserHeroName(hero));
                sprintf(buf + strlen(buf), bowserPenaltyText[bbs->doomPenalty == 1 ? 1 : 0], got);
            }
            else {
                sprintf(buf, "Loser's Penalty!\n%s lost the minigame\nbut had no coins to lose.", BowserHeroName(hero));
            }
        }
        BowserMsg(buf, 120);
        BoardPlayerIdleSet(hero);
    }
    BowserModeSync();
}

/* Bowser's answer i for the minigame now running, or fallback. */
s32 BowserModeMGPlan(s32 i, s32 fallback)
{
    BowserModeWork *work = &bowserModeWork;
    if (!work->active || i < 0 || i >= 8 || work->mg_plan[i] == 0xFF
        || work->mg_no != (BowserMgIsMp7(work->mg_no) ? BowserMp7Row(work->mg_no) + 401 : GWSystem.mg_next + 401)
        || (BowserMgIsMp7(work->mg_no) && BowserMp7Row(work->mg_no) != GWSystem.mg_next)) {
        return fallback;
    }
    return work->mg_plan[i];
}

/* space.c BoardSpaceBlockExec: a hero found the hidden block. */
void BowserHook_BlockFound(void)
{
    BoardSpaceBlockPosSet();
    if (bowserModeWork.active && bbs) {
        BowserModeVaultKey(GWSystem.player_curr);
    }
}

/* star.c ExecStar: Star Tax. The game checks "coins < 20" three times and
 * takes the coins one at a time in a loop of 20. Under the tax the checks
 * see the coins minus the extra, and the loop takes the extra on the way. */

static s32 BowserStarExtra(void)
{
    s32 extra = BowserModeStarPrice() - 20;
    return (bowserModeWork.active && extra > 0) ? extra : 0;
}

/* The start of a Star sale: says so when the Star is taxed. Returns its price. The boards that sell the
 * Star in their own scene (Mario Party 1, 2 and 5, w01Dll) call this, take that many coins, and end the tax
 * with BowserModeStarBought. */
s32 BowserModeStarTaxShow(void)
{
    char buf[64];

    if (BowserStarExtra() > 0 && bbs) {
        sprintf(buf, "Star Tax!\nStars cost %d coins now.", BowserModeStarPrice());
        BowserMsg(buf, 120);
    }
    return BowserModeStarPrice();
}

void BowserHook_StarCamWait(void)
{
    BoardCameraMotionWait();
    bowserStarPaid = 0;
    BowserModeStarTaxShow();
}

s32 BowserHook_StarCoinsGet(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);
    coins -= BowserStarExtra();
    return coins < 0 ? 0 : coins;
}

void BowserHook_StarCoinsAdd(s32 player, s32 amount)
{
    s32 extra = BowserStarExtra();

    BoardPlayerCoinsAdd(player, amount);
    if (amount < 0) {
        bowserStarPaid++;
        if (extra > 0 && (bowserStarPaid * extra) / 20 != ((bowserStarPaid - 1) * extra) / 20) {
            BoardPlayerCoinsAdd(player, -1);
        }
        if (bowserStarPaid == 20) {
            BowserModeStarBought(); /* the tax ends with this star */
        }
    }
}

/* item.c ExecItemBowser: a hero uses the Bowser Suit. In Bowser Mode it
 * is the mode's own suit (2 turns, immune to traps and the Thwomp). */
void BowserHook_SuitInit(s32 player)
{
    if (bowserModeWork.active && bbs) {
        BowserModeSuitActivate(player);
        HuPrcEnd(); /* ends the item's process, like v8 did */
        return;
    }
    BoardBowserSuitInit(player);
}

/* item.c RestoreItemBowser: the vanilla suit's clean-up after moving.
 * Nothing to undo in Bowser Mode. */
s16 BowserHook_SuitRestoreModel(s32 data, s32 *mot, s32 link)
{
    if (bowserModeWork.active && bbs) {
        HuPrcEnd();
    }
    return BoardModelCreate(data, mot, link);
}

/* ---- v17y hook 24: the end scene -----------------------------------------
 * main.c ExecTurnStart: back on the board after the last round's minigame,
 * BoardTurnNext says the party is over and the board closes for the
 * game's own ending (the 4 player celebration). In Bowser Mode the board
 * first plays Bowser's result, with the screen still black from the
 * minigame:
 *   Bowser wins: big fanfare (stream 0xA, the lottery jackpot), confetti
 *     over him, he laughs and breathes fire, banner "Bowser Wins".
 *   Heroes win:  sad fanfare (stream 2, the lottery miss). The board files
 *     have no sad Bowser motion, so he slumps: slow idle, head down, he
 *     shrinks a little. Banner "Heroes Win".
 * The banner is a game window scaled up 2.5x over a coloured bar (the
 * roulette's highlight bar, DATADIR_BOARD 0x56). TV text has no "!": the
 * font has no punctuation at ASCII values. */
static void BowserBannerShow(const char *text, u8 r, u8 g, u8 b, s32 frames, s32 sfx)
{
    char buf[48];
    char *c;
    float size[2];
    float t;
    s16 win, grp, spr;
    s32 i, pad;

    strncpy(buf, text, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    for (c = buf; *c; c++) {
        if (*c == ' ') {
            *c = 0x10;
        }
    }
    grp = HuSprGrpCreate(1);
    BoardSpriteCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x56), 0x5DC, NULL, &spr);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprGrpPosSet(grp, 288.0f, 120.0f);
    HuSprAttrSet(grp, 0, HUSPR_ATTR_LINEAR);
    HuSprColorSet(grp, 0, r, g, b);
    HuSprTPLvlSet(grp, 0, 0.75f);
    HuWinMesSizeCancelCRSet(1);
    HuWinMesMaxSizeGet(1, size, (uintptr_t)buf);
    win = HuWinCreate(-10000.0f, 120.0f - (size[1] + 16.0f) / 2, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, (uintptr_t)buf);
    if (sfx >= 0) {
        HuAudFXPlay(sfx); /* v17z57: Bowser laughs or grumbles */
    }
    for (i = 0; i <= 90; i += 3) { /* grows in */
        t = sind((float)i);
        HuWinScaleSet(win, 2.5f * t, 2.5f * t);
        HuSprScaleSet(grp, 0, 40.0f * t, 7.0f * t);
        HuPrcVSleep();
    }
    for (i = 0; i < frames; i++) {
        if (i >= BOWSER_MSG_SKIP) {
            for (pad = 0; pad < 4; pad++) {
                if (HuPadBtnDown[pad] & PAD_BUTTON_A) {
                    i = frames;
                }
            }
        }
        HuPrcVSleep();
    }
    for (i = 90; i >= 0; i -= 6) {
        t = sind((float)i);
        HuWinScaleSet(win, 2.5f * t, 2.5f * t);
        HuSprScaleSet(grp, 0, 40.0f * t, 7.0f * t);
        HuPrcVSleep();
    }
    HuWinKill(win);
    HuSprGrpKill(grp);
}

static void BowserEndScene(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 winner = work->winner;
    s32 i, stream = -1;
    char buf[96];
    Vec pos;

    if (winner == 0) {
        winner = (work->team_stars >= work->star_goal) ? 1 : 2;
        work->winner = winner;
    }
    BowserModeSync();
    if (bbs->pieceMdl == -1) {
        BowserPieceCreate(1); /* v17z25: make sure he is there for his scene */
    }
    if (bbs->pieceMdl == -1) {
        return;
    }
    /* Bowser faces the camera, everything else stays where it is */
    BoardModelVisibilitySet(bbs->pieceMdl, 1);
    BoardModelRotSet(bbs->pieceMdl, 0.0f, 0.0f, 0.0f);
    BoardModelMotionShiftSet(bbs->pieceMdl, BOWSER_MOT_IDLE, 0.0f, 1.0f, HU3D_MOTATTR_LOOP);
    BowserCamera(1);
    BoardAudSeqPause(0, 1, 1);
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    HuPrcSleep(20);
    if (winner == 2) {
        stream = HuAudSStreamPlay(0xA);
        BoardModelPosGet(bbs->pieceMdl, &pos);
        pos.y += 700.0f;
        BoardConfettiCreate(&pos, 100, 600.0f);
        BowserAct(BOWSER_MOT_LAUGH, 58, 90);
        BowserAct(BOWSER_MOT_FIRE, BOWSER_SE_ROAR, 90); /* v17z57: roars with the fire */
        BowserAct(BOWSER_MOT_LAUGH, 58, 90);
        BowserBannerShow("Bowser Wins", 0xE0, 0x20, 0x20, 180, BOWSER_SE_LAUGH);
        sprintf(buf, BowserStarHold() ? "The heroes have %d Stars and needed %d.\nThe party belongs to Bowser!"
                                      : "The heroes got %d of %d Stars.\nThe party belongs to Bowser!", work->team_stars, work->star_goal);
        BowserMsg(buf, 120);
    } else {
        float s;
        stream = HuAudSStreamPlay(2);
        BoardModelMotionShiftSet(bbs->pieceMdl, BOWSER_MOT_IDLE, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        BoardModelMotionSpeedSet(bbs->pieceMdl, 0.35f);
        for (i = 0; i <= 60; i++) { /* slumps: head down, a bit smaller */
            s = BOWSER_PIECE_SCALE * (1.0f - 0.15f * i / 60.0f);
            BoardModelRotSet(bbs->pieceMdl, 25.0f * i / 60.0f, 0.0f, 0.0f);
            BoardModelScaleSet(bbs->pieceMdl, s, s, s);
            HuPrcVSleep();
        }
        BowserBannerShow("Heroes Win", 0x20, 0x60, 0xF0, 180, BOWSER_SE_UPSET);
        sprintf(buf, BowserStarHold() ? "The heroes have %d Stars and needed %d.\nBowser is defeated!"
                                      : "The heroes got %d of %d Stars.\nBowser is defeated!", work->team_stars, work->star_goal);
        BowserMsg(buf, 120);
    }
    for (i = 0; i < 300 && stream >= 0 && HuAudSStreamStatGet(stream) != 0; i++) {
        HuPrcVSleep();
    }
    BoardConfettiStop();
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    BoardConfettiKill();
    BoardModelMotionSpeedSet(bbs->pieceMdl, 1.0f);
}

s32 BowserHook_TurnNext(void)
{
    s32 end = BoardTurnNext();

    if (end && bowserModeWork.active && bbs) {
        BowserEndScene();
    }
    return end;
}

/* The compiler puts BoardTurnNext's body straight into ExecTurnStart, so there is no call to take over.
 * The camera wait right before it is one: after the last turn's minigame the scene plays from there. */
static void BowserHook_TurnEndCamWait(void)
{
    BoardCameraMotionWait();
    if (GWSystem.turn >= GWSystem.max_turn && bowserModeWork.active && bbs) {
        BowserEndScene();
    }
}

/* ---- v17l hook 23: computer heroes use the Bowser Suit ------------------
 * com.c has no use-check for the Bowser Suit (its slot in
 * comItemUseCheckFuncTbl is NULL), so a COM hero never puts it on (Kyle).
 * roll.c GetComBtnRoll asks BoardComUseItemCheck whether to open the item
 * menu; this wrapper says yes for the suit when the vanilla picks say no
 * and the suit would help: Bowser is close, a trap or the Toll Kid is out,
 * or otherwise 1 roll in 3. BoardComUseItemSet makes the item menu
 * (ui.c, BoardComUseItemSlotGet) pick the suit's slot. GetComBtnRoll is
 * local to roll.c and sits 0x88 bytes before BoardRollTutorialSet
 * (symbols.txt); roll.c builds byte-for-byte. */
#define COMROLL_OFS 0x88
#define COMROLL_SIZE 0x88
#define BOWSER_SUIT_NEAR 2500.0f

BOOL BowserHook_ComUseItemCheck(s32 player)
{
    BowserModeWork *work = &bowserModeWork;
    Vec hero, bowser;
    s32 i, want = 0;

    if (BoardComUseItemCheck(player)) {
        return TRUE;
    }
    if (!work->active || bbs == NULL || player < 0 || player >= BOWSER_HERO_MAX
        || bbs->suitTurns[player] > 0 || BoardPlayerItemFind(player, BOARD_ITEM_BOWSER_SUIT) == -1) {
        return FALSE;
    }
    if (work->thwomp_space != 0) {
        want = 1;
    }
    for (i = 0; i < BOWSER_TRAP_MAX; i++) {
        if (work->trap_space[i] != 0) {
            want = 1;
        }
    }
    if (!want && bbs->pieceMdl != -1) {
        BoardPlayerPosGet(player, &hero);
        BoardModelPosGet(bbs->pieceMdl, &bowser);
        if (VECDistance(&hero, &bowser) < BOWSER_SUIT_NEAR) {
            want = 1;
        }
    }
    if (!want && BoardRandMod(3) == 0) {
        want = 1;
    }
    if (!want) {
        return FALSE;
    }
    return BoardComUseItemSet(player, BOARD_ITEM_BOWSER_SUIT) ? TRUE : FALSE;
}

/* Patch every bl to target inside [start, start + size). */
/* Bytes from a function's start to its end (its only blr). player.c and item.c are no longer the retail
 * files, so the sizes in symbols.txt don't hold for them. */
static u32 BowserFuncSize(void *func)
{
    u32 *pc = (u32 *)func;
    u32 n;

    for (n = 0; n < 0x1000 && pc[n] != 0x4E800020; n++) {
    }
    return n * sizeof(u32);
}

/* The function called by the first bl after 'site' (within 16 instructions); *next = that bl. */
static void *BowserNextCall(u32 *site, u32 **next)
{
    s32 i, offset;

    for (i = 1; i <= 16; i++) {
        if ((site[i] & 0xFC000003) == 0x48000001) {
            offset = (s32)(site[i] & 0x03FFFFFC);
            if (offset & 0x02000000) {
                offset |= (s32)0xFC000000;
            }
            *next = &site[i];
            return (void *)((uintptr_t)&site[i] + offset);
        }
    }
    return NULL;
}

static s32 BowserPatchAll(void *base, u32 start, u32 size, void *target, void *hook)
{
    u32 *from = (u32 *)((uintptr_t)base + start);
    u32 *to = (u32 *)((uintptr_t)base + start + size);
    u32 *site;
    s32 n = 0;

    while (n < 8 && (site = BowserFindBL(from, to, target, 1)) != NULL) {
        BowserPatchBL(site, hook);
        n++;
    }
    return n;
}

/* ---- v15c hooks 17-18: the turn-change cross fade ------------------------
 * At the end of every hero's turn the board fades to the next hero with a
 * cross fade (main.c: WipeCreate(OUT, WIPE_TYPE_CROSS)). wipe.c
 * WipeCrossFade first copies the whole screen (640x480, about 600 KB) into
 * a buffer from the model heap. Nothing checks that allocation: when the
 * model heap has no 600 KB block left, the buffer is NULL and GXCopyTex
 * writes the picture over the first 600 KB of memory, which holds the
 * game's own code. That is the v15 crash ("unknown instruction 00000000"
 * inside WipeFrameStill, right after a hero's turn ended). v15 made the
 * model heap fuller (the Koopa Kid toll keeper and his balloon).
 * Hook 17 retries the buffer in the DVD and main heaps (HuMemDirectFree
 * frees a block from any heap), hook 18 skips the copy if all of them
 * fail, so the worst case is one odd-looking fade instead of a crash. */
/* ---- v17z15 hook 25: the Last 5 Turns lottery ---------------------------
 * Kyle: when Bowser stands on the start space, his model blocks the whole
 * lottery scene there. MainFunc (main.c, static) calls BoardLast5Exec once;
 * the hook hides Bowser for the scene and shows him again after it.
 * MainFunc = BoardLast5GfxInit - 0x5524, size 0x7D0 (symbols.txt), both in
 * main.c. */
#define LAST5_MAINFUNC_OFS 0x5524
#define LAST5_MAINFUNC_SIZE 0x7D0
extern void BoardLast5Exec(void);

void BowserHook_Last5(void)
{
    s32 hide = bowserModeWork.active && bbs != NULL && bbs->pieceMdl != -1;

    if (hide) {
        BoardModelVisibilitySet(bbs->pieceMdl, 0);
    }
    BoardLast5Exec();
    if (hide && bbs != NULL && bbs->pieceMdl != -1) {
        BoardModelVisibilitySet(bbs->pieceMdl, 1);
    }
}

#define WIPECROSS_OFS 0x8C0   /* WipeCrossFade - WipeInit (symbols.txt) */
#define WIPECROSS_SIZE 0x184

void *BowserHook_WipeCopyAlloc(s32 heap, size_t size, uintptr_t num)
{
    void *buf = HuMemDirectMallocNum(heap, size, num);
    if (buf == NULL) {
        buf = HuMemDirectMallocNum(HEAP_DVD, size, num);
    }
    if (buf == NULL) {
        buf = HuMemDirectMallocNum(HEAP_HEAP, size, num);
    }
    return buf;
}

void BowserHook_WipeCopyTex(void *dest, GXBool clear)
{
    if (dest == NULL) {
        return;
    }
    GXCopyTex(dest, clear);
}

static HUPROCESS *bowserMGTransProc;

static void BowserMGTransDestroy(void)
{
    GWSystem.player_curr = bowserMGRoundEnd ? 0 : 3;
    bowserMGTransProc = NULL;
}

static void BowserMGTransFunc(void)
{
    s32 boardDirs[9] = {
        DATADIR_W01, DATADIR_W02, DATADIR_W03,
        DATADIR_W04, DATADIR_W05, DATADIR_W06,
        DATADIR_W10, DATADIR_W20, DATADIR_W21
    };
    s32 mg = GWSystem.mg_next;
    s32 asyncHandle;
    s32 i;

    HuDataDirClose(DATADIR_BOARD);
    HuDataDirClose(DATADIR_BGUEST);
    HuDataDirClose(boardDirs[GWBoardGet()]);
    HuPrcSleep(2);
    asyncHandle = BoardDataDirReadAsync(mgInfoTbl[mg].data_dir);
    BoardAudSeqFadeOut(0, 1000);
    _SetFlag(FLAG_ID_MAKE(1, 14));
    WipeColorSet(255, 255, 255);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    HuAudFXAllStop();
    _SetFlag(FLAG_ID_MAKE(1, 28));
    for (i = 0; i < 4; i++) {
        BoardStatusItemHideSet(i, 1);
    }
    BoardDataAsyncWait(asyncHandle);
    GWMGTypeSet(-1);
    GWSystem.mg_next = mg;
    /* FLAG(1,2): "coming back from a minigame". v15 left it off after a
     * battle, but without it CreateBoard thinks a new game is starting and
     * BoardPlayerInit puts every hero on the start space (v15d bug). Now it
     * is always set, and BowserHook_CreateBoard clears it again after a
     * battle, once the heroes are back in place, so the round goes on
     * instead of the next round starting. */
    _SetFlag(0x10002U);
    if (bowserMGRoundEnd && GWSystem.turn == GWSystem.max_turn) {
        _SetFlag(0xAU);
    }
    BoardNextOvlSet(3);
    HuPrcEnd();
}

/* Pick and start the next Bowser Mode minigame: Bowser's battle if he
 * caught someone, else the round's own 4v1 game. Returns 0 if Bowser Mode
 * has none (then the vanilla roulette runs). When it returns 1 the board is
 * already being torn down (BoardNextOvlSet), so the caller must not go on. */
/* v17f: the game's minigame roulette, Bowser Mode style (Kyle). The
 * game's own one (mg_setup.c) builds its list from the player colours, so
 * this one uses the same banner, cursor and highlight sprites and the same
 * name windows and sounds, but lists Bowser Mode games: the game that will
 * be played (Bowser's pick, or the random one) and 3 others. The cursor
 * always stops on the game that will be played. 'faded': the screen is
 * black and must fade in first. */
static const float bowserRouletteCursorY[4] = { 64.0f, 88.0f, 112.0f, 136.0f };
static const float bowserRouletteHiliteY[4] = { 60.0f, 84.0f, 108.0f, 132.0f };

/* v17z27 (Kyle: Bob-omb X-ing was labeled with the wrong name): the game's
 * own table gives every Extra Room game one shared name message, so the
 * roulette and the results screen showed that same name for all of them.
 * Give each its own name (a window takes a string pointer as a message). */
static char bowserExtraName[3][24];

static void BowserExtraNamesSet(void)
{
    static const struct { s16 ovl; const char *name; } names[3] = {
        { DLL_m460dll, "Doors of Doom" },
        { DLL_m461dll, "Bob-omb X-ing" },
        { DLL_m463dll, "Panel Panic" },
    };
    s32 i, mg;
    char *c;

    for (i = 0; i < 3; i++) {
        mg = omMgIndexGet(names[i].ovl);
        if (mg < 0) {
            continue;
        }
        strncpy(bowserExtraName[i], names[i].name, sizeof(bowserExtraName[i]) - 1);
        for (c = bowserExtraName[i]; *c; c++) {
            if (*c == ' ') {
                *c = 0x10;
            }
            else if (*c == '-') {
                *c = 0x3D; /* v17z95: the font's own hyphen (ASCII 0x2D is a control code and showed nothing) */
            }
        }
        mgInfoTbl[mg].name_mess = PPC_INTERN_MES_PTR(bowserExtraName[i]);
    }
}

/* the game's own name message again (it is the same for all three) */
static void BowserExtraNamesReset(void)
{
    static const s16 ovls[3] = { DLL_m460dll, DLL_m461dll, DLL_m463dll };
    s32 i, mg;

    for (i = 0; i < 3; i++) {
        mg = omMgIndexGet(ovls[i]);
        if (mg >= 0 && mgInfoTbl[mg].name_mess == PPC_INTERN_MES_PTR(bowserExtraName[i])) {
            mgInfoTbl[mg].name_mess = MAKE_MESSID(0x17, 0x38);
        }
    }
}

#define BOWSER_ROULETTE_PORT 1000 /* a list entry from here on = bowserPortGames[entry - 1000] */

static void BowserRoulette(s32 mg, s32 faded)
{
    s32 nos[BOWSER_HAZARD_GAME_COUNT + 2];
    s32 list[4];
    s16 win[4];
    s16 grp, spr;
    s32 count = 0, n = 0, i, j, dup, target = 0, cur = -1, timer;
    s32 mgNo = mg; /* MP7 port: the list holds mgInfoTbl rows (an MP7 row is not number - 401) */
    float pos, speed, t, size[2];
    Vec off;

    BowserExtraNamesSet();
    /* MP7 port: only the games the Minigames setting allows */
    if (BowserMgAllowed(418)) {
        nos[count++] = 418 - 401;
        nos[count++] = 440 - 401;
    }
    for (i = 0; i < BOWSER_HAZARD_GAME_COUNT; i++) {
        s32 no = BowserHazardGames[i].no;
        /* the 8-player games share one row: only the one that is really up can be shown */
        if (!BowserMgAllowed(no) || Bowser8pFind(no) >= 0 || no == bowserModeWork.mg_no) {
            continue;
        }
        if (BowserMgPort(no)) {
            nos[count++] = BOWSER_ROULETTE_PORT + BowserPortFind(no); /* it has no row: only its name is needed */
            continue;
        }
        nos[count++] = BowserMgIsMp7(no) ? Mp7MgIndex(no) : no - 401;
    }
    if (count == 0) {
        nos[count++] = mgNo;
    }
    list[n++] = mgNo;
    for (i = 0; n < 4 && i < 200; i++) {
        j = nos[BoardRandMod(count)];
        for (dup = 0, timer = 0; timer < n; timer++) {
            if (list[timer] == j) {
                dup = 1;
            }
        }
        if (!dup) {
            list[n++] = j;
        }
    }
    /* put the real game at a random row */
    target = BoardRandMod(n);
    list[0] = list[target];
    list[target] = mgNo;

    /* the camera on the star, as before the game's own roulette */
    BoardCameraMoveSet(faded ? 0 : 1);
    /* v17z207: MP7 style boards keep the engine's star under the board; look at the start there */
    if (GWBoardStarHiddenCheck() || (GWBoardCustomGet() == GW_BOARD_CUSTOM_WINDMILL && GWStarStyleGet() == GW_STAR_STYLE_MP7)) {
        BoardCameraTargetSpaceSet(BoardSpaceFlagSearch(0, 0x80000000));
    }
    else {
        BoardCameraTargetSpaceSet(BoardSpaceStarGetCurr());
    }
    off.x = 0.0f;
    off.y = 150.0f;
    off.z = 0.0f;
    BoardCameraMotionStartEx(-1, NULL, &off, 1300.0f, -1.0f, 21);
    BoardCameraMotionWait();
    if (faded) {
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 21);
        while (WipeStatGet()) {
            HuPrcVSleep();
        }
    }
    BoardFilterFadeInit(30, 0xA0);

    grp = HuSprGrpCreate(3);
    BoardSpriteCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x52), 0x5DC, NULL, &spr); /* "4 Player Game" banner */
    HuSprGrpMemberSet(grp, 0, spr);
    BoardSpriteCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x55), 0x5DC, NULL, &spr); /* cursor */
    HuSprGrpMemberSet(grp, 1, spr);
    BoardSpriteCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x56), 0x5DC, NULL, &spr); /* highlight bar */
    HuSprGrpMemberSet(grp, 2, spr);
    for (i = 0; i < 3; i++) {
        HuSprAttrSet(grp, i, HUSPR_ATTR_DISPOFF);
    }
    HuSprGrpPosSet(grp, 288.0f, 240.0f);

    for (i = 0; i < n; i++) {
        u32 mess = list[i] >= BOWSER_ROULETTE_PORT ? PPC_INTERN_MES_PTR(bowserPortGames[list[i] - BOWSER_ROULETTE_PORT].name)
                                                   : mgInfoTbl[list[i]].name_mess;
        HuWinMesSizeCancelCRSet(1);
        HuWinMesMaxSizeGet(1, size, mess);
        win[i] = HuWinCreate(152.0f, 280.0f + i * 24, size[0], size[1], 0);
        HuWinBGTPLvlSet(win[i], 0.0f);
        HuWinMesSpeedSet(win[i], 0);
        HuWinDispOff(win[i]);
        HuWinAttrSet(win[i], 0x100);
        HuWinMesSet(win[i], mess);
    }

    /* the banner grows in */
    HuSprAttrSet(grp, 0, HUSPR_ATTR_LINEAR);
    HuSprAttrReset(grp, 0, HUSPR_ATTR_DISPOFF);
    HuSprPosSet(grp, 0, 0.0f, 32.0f);
    for (i = 0; i < 90; i += 3) {
        t = sind((float)i);
        HuSprScaleSet(grp, 0, t, t);
        HuPrcVSleep();
    }
    HuSprScaleSet(grp, 0, 1.0f, 1.0f);
    for (i = 0; i < n; i++) {
        HuWinDispOn(win[i]);
    }
    HuSprAttrSet(grp, 1, HUSPR_ATTR_LINEAR);
    HuSprAttrReset(grp, 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(grp, 2, HUSPR_ATTR_DISPOFF);
    HuSprTPLvlSet(grp, 2, 0.7f);
    HuSprScaleSet(grp, 2, 32.0f, 3.5f);
    HuSprColorSet(grp, 2, 0xF8, 0xF2, 0x13);

    /* spin, slow down, stop on the game */
    pos = 0.0f;
    speed = 0.7f;
    timer = 35 - BoardRandMod(30);
    while (1) {
        pos += speed;
        while (pos >= n) {
            pos -= n;
        }
        i = (s32)pos;
        if (i != cur) {
            cur = i;
            HuAudFXPlay(0x304);
            HuSprPosSet(grp, 1, -148.0f, bowserRouletteCursorY[cur]);
            HuSprPosSet(grp, 2, 0.0f, bowserRouletteHiliteY[cur]);
            if (speed <= 0.05f && cur == target) {
                break;
            }
        }
        else if (n == 1 && speed <= 0.05f) {
            break; /* the only game there is: the cursor has nowhere to go, it would spin forever */
        }
        if (timer > 0) {
            timer--;
        }
        else if (speed > 0.05f) {
            speed *= 0.97f;
        }
        HuPrcVSleep();
    }
    HuAudFXPlay(0x305);
    for (i = 0; i < 120; i++) {
        if (i % 6 == 0) {
            if ((i / 6) & 1) {
                HuSprAttrSet(grp, 2, HUSPR_ATTR_DISPOFF);
            }
            else {
                HuSprAttrReset(grp, 2, HUSPR_ATTR_DISPOFF);
            }
        }
        HuPrcVSleep();
    }
    for (i = 0; i < n; i++) {
        HuWinKill(win[i]);
    }
    HuSprGrpKill(grp);
    BoardFilterFadeOut(30);
    HuPrcSleep(30);
}

/* v17z95 (Kyle: every roulette game gets the game's own how-to-play box, with Bowser Mode's
 * rules on its pages, and no more rule text boxes on the board). instDll asks for the pages:
 *   page 0 "Rules"     what the game is in Bowser Mode, and the Loser's Penalty if it is on
 *   page 1 "Controls"  what the heroes do (NULL here = the game's own controls page)
 *   page 3 "Advice"    what Bowser does
 * The text is plain ASCII here. BowserInstFit turns it into the game's own character codes
 * (the punctuation lives at other byte values, see below), and breaks the lines to the box's
 * width with the font's own width table. v17z100 (Kyle: too much text, it gets jumbled; keep it
 * short like the game's own): every page is 2 lines at most, plus the red penalty line on Rules. */
typedef struct {
    s16 no;
    const char *rules;
    const char *heroes;
    const char *bowser;
} BowserInstText;

static const BowserInstText bowserInstText[] = {
    /* MP10 port */
#include "mp10/mp10mg_text.h"
    /* MP5 / MP6 port */
    { 671, "Dodge Bowser's three spike balls! One hero left is enough.",
        "Run with the Control Stick.",
        "Stick: fly around the ring. A: throw. You have three balls." },
    { 673, "Bowser hunts you in the dark! Hold out for 30 seconds.",
        "Run with the Control Stick.",
        "Stick: walk. A: fire. B: roar and charge. The app is your map." },
    { 559, "Dodge the burning debris! Two of you must be left.",
        "Run with the Control Stick.",
        "Stick: aim. A: a big fireball, one in each wave." },
    { 565, "Stay on the star for 60 seconds! One hero left is enough.",
        "Move with the Control Stick, jump with A.",
        "Stick: aim. A: small Cheep Cheep. B: a big one, every 8 seconds." },
    { 561, "Hide in a cauldron! Bowser burns two of the three.",
        "Pick with B, A or X in 10 seconds. Two of you must be left.",
        "Tap B, A or X: burn that one. Hold: only a trick, twice at most." },
    { 628, "Keep away from the electric ball for 30 seconds!",
        "Move with the Control Stick, jump with A.",
        "Left stick: left and right. Right stick: up and down." },
    { 632, "Dodge the shells in Bowser's box for 30 seconds!",
        "Run with the Control Stick.",
        "Left stick: tip the box." },
    { 633, "Dodge the rays of Bowser's cannon for 30 seconds!",
        "Run with the Control Stick.",
        "L / R: turn the cannon. A: fire out of both ends." },
    { 612, "Watch the path Bowser walks, then walk it! One hero is enough.",
        "Step with the Control Stick. A wrong field breaks. 60 seconds.",
        "Stick: walk the path, field by field. You have 10 seconds." },
    { 665, "Bring down Bowser's craft, or hold out for 5 minutes!",
        "Drive with the Control Stick, shoot with A.",
        "A: flames. B: missiles. X: bombs. Y: lasers. L: Bill. R: Goombas." },
    { 672, "All four of you must get out of the hall in 45 seconds!",
        "Run with the Control Stick. The statues' fire stuns you.",
        "Stick: pick a statue. A: its eyes glow, then it breathes fire." },
    { 619, "Keep swimming! Bowser's Blooper pulls you in for 30 seconds.",
        "Swim with A, steer with the Control Stick.",
        "Stick: aim. A: tentacle. B: barrel. X: pull. L / R: turn water." },
    { 625, "Dodge the mines, and dive when the water burns! 30 seconds.",
        "Swim with the Control Stick and A. Come up for air.",
        "Stick: walk. A: mine. B: fire on the water, every 10 seconds." },
    { 568, "Keep off the spikes until the river ends! One tube is enough.",
        "Steer with the Control Stick.",
        "Stick: steer. A: faster. B: slower." },
    { 520, "Jump over the four flames for 30 seconds!",
        "Run with the Control Stick, jump with A.",
        "L / R: turn the flames. A, A: ground pound, a wave of lava." },
    { 560, "Press your 8 buttons before Bowser has his 10! All must get out.",
        "Press the button you see. A wrong one costs time.",
        "Press the buttons over your head: A, B, X, Y, L, R." },
    { 505, "Don't let the penguins push you into the water! 30 seconds.",
        "Run with the Control Stick.",
        "Stick: walk. A: roar, three rows run. B: a big one slides." },
    { 570, "Don't show the same card as Bowser! Last for 5 rounds.",
        "Pick in 3 seconds. A: punch, B: chop, X: kick.",
        "Pick in 3 seconds. A: punch, B: chop, X: kick." },
    { 626, "Snowball fight! Freeze Bowser, or hold out until time is up.",
        "Stick: walk. B: pack snow. A: throw. Bowser takes 3 hits.",
        "Stick: walk. B: pack snow. A: throw. You take 3 hits." },
    { 631, "Don't let the lightning hit you! One hero left is enough.",
        "Run with the Control Stick.",
        "Stick: fly the cloud. A: drop a bolt." },
    { 666, "Dodge the Bullet Bills and the Bob-ombs for 60 seconds!",
        "Run with the Control Stick.",
        "Stick: pick a lever. A: send a Shy Guy. B: three Thwomps." },
    { 670, "Stand on the fruit Bowser calls! All the others sink.",
        "Run with the Control Stick, jump with A.",
        "A B X Y L R: call a fruit within 2 seconds." },
    { 669, "Knock every Goomba off within 30 seconds!",
        "Run with the Control Stick, punch with B.",
        "Stick: lead the herd. A: scatter. B: Ukiki, 3 times." },
    { 510, "Bat away Bowser's pitches! More hits than misses win.",
        "Swing with A.",
        "A: normal. B: fast. X: slow. Y: screwball." },
    { 564, "Throw the Bob-ombs at Bowser! 5 hits, or outlast him for 60 seconds.",
        "Stick: walk. A: lift a Bob-omb, A again: throw it.",
        "Stick: walk. A: lift a Bob-omb, A again: throw it." },
    { 517, "Don't get flattened! Bowser slides around for 45 seconds.",
        "Run with the Control Stick.",
        "Stick: run and slide. Only a fast hit flattens." },
    { 522, "Jump when Bowser punches the disc away! 30 seconds.",
        "Run with the Control Stick, jump with A.",
        "A: punch the disc away. B: only wind up." },
    { 525, "Stay on the tightrope for 30 seconds!",
        "Walk with the Control Stick, jump with A.",
        "A: drop a ball. B: toss it up. The swing moves by itself." },
    { 664, "Stay on the raft! Two hits make Bowser drop a hero.",
        "The game's own controls: walk, jump, punch and kick.",
        "Stick: walk. A: grab a hero, A again: throw. Carry to the edge." },
    { 609, "Jump from raft to raft until the safe raft comes!",
        "Run with the Control Stick, jump with A.",
        "Stick: move the target. A: throw a Spiny. B: spit a fireball." },
    { 605, "Run! Bowser rolls after you. A clean jump gains ground.",
        "Left and right: Control Stick. Jump with A. No mashing.",
        "Mash A: roll faster. B: bounce, a rock falls. You get slower." },
    { 630, "Dodge the cannonballs on the stage for 30 seconds!",
        "Run with the Control Stick, jump with A.",
        "A: near cannon. B: middle cannon. X: far cannon." },
    { 627, "Get the big ball down before Bowser's small one!",
        "The game's own controls: walk and smash the blocks.",
        "Stick: walk. A: punch a block to pieces." },
    { 526, "Pound out the sparks for 60 seconds! Bowser fans them.",
        "Run with the Control Stick, jump with A, A again: pound.",
        "Stick: walk. A: breathe fire at a spark, never the same twice." },
    { 518, "Don't get squashed! Roll away for 45 seconds.",
        "Roll your cube with the Control Stick.",
        "Stick: roll your cube. Two Koopa Kids hunt with you." },
    { 523, "Don't get beamed up! Keep away from the UFO for 30 seconds.",
        "Run with the Control Stick.",
        "Stick: fly the UFO. A: beam, wide enough for several heroes." },
    { 509, "All four must reach the star within 60 seconds!",
        "Run with the Control Stick. Electric walls shock you.",
        "Stick: walk. Touch a hero: back to his corner. Walls stun you too." },
    { 576, "Hold 3 of the 5 crystals after 45 seconds!",
        "The game's own controls: walk, jump, punch and kick.",
        "B: punch, they drop all. A: jump, A again: belly flop, icicles fall." },
    { 536, "Shoot Bowser with your Bullet Bills! He has 8 lives.",
        "A: shoot when your cannon looks at him. It blocks his fire.",
        "Stick: turn. A: fireball. A cannon that looks at you blocks it." },
    { 580, "Score more goals than Bowser's team in 60 seconds!",
        "The game's own controls. No goalie: one of you guards the net.",
        "B: shoot, or check without the puck. A: pass, or call for a pass." },
    { 519, "Shoot giant Bowser from your scooters!",
        "The game's own controls: drive and shoot with A.",
        "Stick: walk. A: fireball. B: stomp. Hold: stronger. L/R: sidestep." },
    /* MP7 port */
    { 764, "Climb to the top! Bowser aims the Koopa Kids' flamethrowers.",
        "Climb with the Control Stick. Watch the cursors on the wall.",
        "Sticks aim the outer Kids, triggers fire. Z: all three fire." },
    { 765, "Cross the lava to Bowser! The Koopa Kids shoot at you.",
        "Jump from rock to rock with A. The rocks sink!",
        "Sticks slide the left / right Kid, triggers fire." },
    { 763, "Run the course! The Koopa Kids chase you.",
        "Move with the Control Stick, jump with A.",
        "Stick: chase. A: cannons. B: fireballs. Y: roller." },
    { 712, "Smash your Pokey before time runs out! Bowser grows it back.",
        "Tap A to swing your hammer.",
        "Stick: pick a Pokey. Tap A: grow it back." },
    { 757, "Stay on the panels until time runs out! Fall and you are out.",
        "Move with the Control Stick. A: jump. B: punch. A, B: kick.",
        "A: jump. A in the air: belly flop, takes 2 off. B: punch." },
    { 713, "Stay out of the sparks for a minute! Bowser is in there too.",
        "Move with the Control Stick, jump with A.",
        "A: jump, again: flop. Three sparks make you Electro Bowser." },
    { 714, "Five laps! Bowser drops oil slicks. Win or reach the last lap.",
        "Tap A to drive, steer with the Control Stick.",
        "Stick: fly the Clown Car. A: drop oil, three at most." },
    { 710, "Catch honey! Bowser wins if his jar is the fullest.",
        "Hold A: duck from the bees. No jar? B: punch to take one.",
        "B: punch a hero to take the jar. Hold A: duck." },
    { 703, "Don't fall into the pit for 30 seconds! Bowser shoves you.",
        "Stick: run. A: jump. L, R: hop to the next lane.",
        "Stick left, right: hop lanes. Up, down: run." },
    { 778, "Jump over the bar for 45 seconds! Bowser turns it.",
        "Jump with L, R or A.",
        "Rotate the Control Stick to turn the bar, both ways." },
    { 733, "Stay on the platform! Bowser spins it and breathes fire.",
        "Hop with the Control Stick.",
        "L, R: spin the platform. Hold A: breathe fire." },
    { 791, "Repeat Bowser's orders, and duck from the shock! 10 rounds.",
        "Stick left, up, right: punch. Down: duck from the shock.",
        "Stick or +Control Pad: left, up or right, one by one." },
    { 789, "Pass the bomb round the ring! It takes both neighbors with it.",
        "A, L or R: pass the bomb on. The last side standing wins.",
        "You hold it for your Koopa Kids too. A: pass it on." },
    { 790, "Relay race for the jewel! Heroes above, Bowser below.",
        "Run with the Control Stick. Each hero runs one of four legs.",
        "Run every leg with the Stick. First side home wins!" },
    { 779, "Dodge the hammers until time runs out!",
        "Run with the Control Stick. Watch the shadows.",
        "Stick: move. Hold A: throw far. B: giant hammer." },
    { 781, "Four against four! Bump the villains off the edge.",
        "Drive with the Control Stick.",
        "Stick: drive and bump. Your Koopa Kids help you." },
    { 783, "Both hero pairs must beat the roped Bowser pair to the goal!",
        "Run with the Control Stick. Stay close, you share a rope.",
        "Left Stick: run. Right Stick: your Koopa Kid on the rope." },
    { 728, "Two mines! Dig up more gems than the other side.",
        "A: pick. Three hits break a rock. Hit the Koopa Kids too!",
        "A: punch rocks, dark ones 3 times. Z, L or R: Koopa Kids." },
    { 721, "Dodge the Bob-ombs, and mind the crumbling floor!",
        "Walk into a green dud to pick it up, throw it with B.",
        "Stick: move. A: jump, A again: stamp on a crate." },
    { 724, "Stay clear of both spinners!",
        "The spiked one is out, the other one knocks you down.",
        "Left stick: spikes, L: fire. Right stick: the other, R: electric." },
    { 723, "Shoot Bowser, and shoot his fireballs in the air!",
        "Every hit fills the bar over his head: full, and he goes under.",
        "Stick: swim. A: fireball. B: dive. X: around the boat." },
    { 722, "Keep Bowser away from the cannons with water!",
        "Every ball shoves him, and a soaked Bowser is slow.",
        "Stick: walk. A at a cannon: smash it. B: breathe fire to dry off." },
    { 725, "Four tanks against Bowser! Three hits and you're out.",
        "Hit Bowser 15 times, or keep one tank rolling!",
        "Stick: turn and walk. A: fireball where you face. It burns barrel stacks." },
    { 726, "Hide in the dark! Whoever Bowser touches is out.",
        "The Kid's light freezes you. Mash A to get loose! One hero left is enough.",
        "Left stick: Bowser, touch to catch. Right stick: the Kid's flashlight." },
    { 720, "Run and jump between the pillars! Thwomps and fire knock you out.",
        "Get off the middle row when it glows: it burns for 10 seconds. One hero left is enough.",
        "Stick left, up, right: call 1, 2, 3. A: circle. B: square. Z: fire on the middle row." },
    { 730, "Dodge the giant boxing robot! Its fists knock you out.",
        "Keep off the red gloves. If one of you is left at the end, you all win.",
        "R: right punch. L: left punch. A: double. B: rotate. X: rocket punch." },
    { 729, "Stay on the turning cog! A hit or a fall knocks you out.",
        "A shadow shows where Bowser lands. Get away from his fire!",
        "A: Bullet Bill. B: Chain Chomp. Y: Shy Guy. X: jump down, stick aims fire." },
    { 731, "Swim away from the sea creatures! One touch and you're out.",
        "A Bob-omb that flashes red blows up. One hero left is enough.",
        "A: Lakitu. B: Cheep Cheep. X: Blooper. Y: Sushi. L: Koopa Kids." },
    { 732, "Stay on the platform and dodge until the time is up!",
        "Bowser's fireballs land where the platform glows.",
        "D-Pad or stick up/down moves the platform. A: Fireball!" },
    { 735, "Ground-pound to turn the tiles to your color! More tiles than Bowser wins.",
        "Pound where four corners meet to turn four. A punch stuns Bowser.",
        "Stick: walk. A: jump, A again: belly flop. B: punch." },
    { 742, "Push your ball to the end of the course before Bowser gets his there!",
        NULL,
        "Push your own ball! You are as strong as two heroes." },
    { 744, "Catch coins in pairs! Together you need more than Bowser has at the end.",
        NULL,
        "Catch coins! A near a pair: grab five coins out of its basket." },
    { 749, "Pop up as long as you dare! A minute above ground together beats Bowser.",
        NULL,
        "Walk with the stick, A swings the hammer. Whoever you hit is out!" },
    { 750, "Draw 3 cards. One hero with 20 or more wins!",
        NULL,
        "Pick a card, then shuffle for 10 seconds." },
    { 748, "Pop balloons together: 20 points before the time is over!",
        "Red balloons with a -3 are Bowser's: stay away!",
        "Move the crosshair with the stick, A puts a balloon there." },
    { 701, "One hero with all five symbols wins for the team! 60 seconds.",
        "While Bowser is down, his symbol does not fall.",
        "Pick a symbol, A drops you on it. B breathes fire." },
    { 702, "Stay in the bubble for 45 seconds! One hero is enough.",
        "Punch Bob-ombs out before they flash red: at the top they hit Bowser.",
        "A punches, B fire, Y Bob-ombs, X roar. Stick aims." },
    { 562, "One hero at a time, last place first. You share 10 hearts!",
        "The game's own controls: run, jump with A, grab and throw with B.",
        "Stick: aim or walk. A, B, X: attack. L/R: pick a ring." },
    { 786, "Ride the lift 200 floors up in 5 minutes. One hit and you are out!",
        "Move with the Control Stick, jump with A. Hit the number blocks.",
        "Stick: move. A: fireballs. B: missile. Z: call a Koopa Kid." },
    { 418, "Hide in a cannon. 2 or more must survive Bowser's shots.",
        "Pick a cannon with A, B, X or Y.",
        "Bowser picks which cannons fire." },
    { 440, "Push the plungers in turn. Don't set off Bowser's bomb!",
        NULL,
        "Bowser hides the bomb." },
    { 403, "Stand in a hole as the pages fall. Survive 30 pages to win.",
        NULL,
        "Bowser picks where the holes are." },
    { 412, "Dodge the snowballs for 60 seconds.",
        NULL,
        "Bowser picks who the snowmen aim at." },
    { 409, "Shoot the balloon Bowser calls. Last 12 rounds to win.",
        NULL,
        "Bowser calls the targets and can blow fog." },
    { 422, "Collect 30 coins together. Don't fall off the belt!",
        "Run with the Control Stick.",
        "Bowser drops blocks and breathes fire." },
    { 424, "Stay out of Bowser's crane. Anyone free at the end wins it.",
        "Roll your capsule with the Control Stick.",
        "Bowser steers and drops the claw." },
    { 460, "Pick a door in each room. Clear 4 rooms to win.",
        "Pick a door with L or R.",
        "Bowser hides behind one door." },
    { 461, "Dodge the blasts for 60 seconds. Anyone left wins it.",
        "Run with the Control Stick.",
        "Bowser sends Bob-ombs after you." },
    { 438, "Don't get knocked into the lava for 60 seconds.",
        NULL,
        "Bowser steers the Chain Chomp." },
    { 420, "Pump water to soak Bowser before he soaks you.",
        "Press the button shown, then pass it on.",
        "Bowser needs 8 buttons per pump." },
    { 421, "Dodge Bowser's spike ball for 45 seconds.",
        "Hop away with the Control Stick.",
        "Bowser rolls and bounces the ball." },
    { 423, "Score 15 goals past Bowser in 30 seconds.",
        "Kick with A.",
        "Bowser guards the goal." },
    { 432, "Relay race! Pump up your balloon before Bowser does.",
        "Open doors, turn platforms, then pump.",
        "Bowser runs his side alone." },
    { 431, "Find Bowser's orders in time. Survive 6 orders to win.",
        NULL,
        "Bowser calls the orders and hides Bob-ombs." },
    { 425, "Pound your balloon flat before Bowser does.",
        NULL,
        "Bowser pounds his own balloon." },
    { 416, "Keep a candle lit for 60 seconds.",
        "Run with the Control Stick. 3 fire hits put out your candle.",
        "Bowser hunts you with his fire." },
    { 402, "Reach Bowser's platform in 30 seconds to win.",
        "Mash A to wade. Dodge his fire.",
        "Bowser's fire sends you back." },
    { 419, "Dodge Bowser's stomps for 60 seconds.",
        "Run with the Control Stick, jump with A.",
        "Bowser stomps and crushes heroes." },
    { 407, "Mash! The heroes need 4 times Bowser's Whomps to win.",
        NULL,
        "Bowser mashes in the middle lane." },
    { 463, "Stop the roulette on a panel. Be the last one standing.",
        "Stop the roulette with A.",
        "Bowser plays on his own panel." },
    { 435, "Throw at the wheel. Lowest score loses.",
        NULL,
        "Bowser sets the wheel's speed." },
    { 436, "Serve Bowser fruit. Serve the one he hates and you lose.",
        NULL,
        "Bowser secretly picks the fruit he hates." },
    { 437, "Pump in turn. Whoever pops the balloon loses.",
        NULL,
        "Bowser secretly sets how much air pops it." },
};
static const char *bowserPenaltyRule[] = { "all coins", "half coins", "all items" };

#define BOWSER_INST_W 340 /* the box's text area is 404 wide; v17z100 (Kyle: jumbled) keeps a margin */
#define BOWSER_INST_BUF 256
static char bowserInstBuf[3][BOWSER_INST_BUF];
extern u8 charWETbl[];

/* The game's code for an ASCII character, 0 = it has none. Letters and digits are ASCII.
 * Read from Mario Party 7's English text, which uses the same font and codes, and checked
 * against this game's width table (window.c charWETbl). */
static s32 BowserInstChar(s32 c)
{
    if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
        return c;
    }
    switch (c) {
        case '.': return 0x85;
        case ',': return 0x82;
        case '!': return 0xC2;
        case '?': return 0xC3;
        case '\'': return 0x5C;
        case '-': return 0x3D;
        case ':': return 0x7B;
        case '(': return 0x5D;
        case ')': return 0x5E;
        case '/': return 0x5F;
        case '&': return 0x7E;
        case '+': return 0x3F;
    }
    return 0;
}

/* Appends text to dst (at *len, *x = width of the line so far) word by word, with a line
 * break in front of a word that would pass the box's edge. */
static void BowserInstFit(char *dst, s32 *len, s32 *x, const char *text)
{
    char word[40];
    s32 n, w, c, i;

    while (*text) {
        while (*text == ' ') {
            text++;
        }
        n = 0;
        w = 0;
        while (*text && *text != ' ') {
            c = BowserInstChar(*text++);
            if (c && n < (s32)sizeof(word) - 1) {
                word[n++] = c;
                w += charWETbl[c] + 1;
            }
        }
        if (n == 0 || *len + n + 2 >= BOWSER_INST_BUF) {
            continue;
        }
        if (*x > 0) {
            if (*x + charWETbl[0x10] + 1 + w > BOWSER_INST_W) {
                dst[(*len)++] = '\n';
                *x = 0;
            }
            else {
                dst[(*len)++] = 0x10; /* the game's narrow space */
                *x += charWETbl[0x10] + 1;
            }
        }
        for (i = 0; i < n; i++) {
            dst[(*len)++] = word[i];
        }
        *x += w;
        dst[*len] = 0;
    }
}

static const BowserInstText *BowserInstFind(void)
{
    BowserModeWork *work = &bowserModeWork;
    s32 i;

    if (!work->active) {
        return NULL;
    }
    if (work->mg_pending != BOWSER_MG_BOOM && work->mg_pending != BOWSER_MG_BLAST && work->mg_pending != BOWSER_MG_HAZARD
        && work->mg_pending != BOWSER_MG_DOOM && !(work->mg_pending == BOWSER_MG_BOSS && (BowserMgIsMp7(work->mg_no) || BowserMgPort(work->mg_no)))) {
        return NULL;
    }
    for (i = 0; i < (s32)(sizeof(bowserInstText) / sizeof(bowserInstText[0])); i++) {
        if (bowserInstText[i].no == work->mg_no) {
            return &bowserInstText[i];
        }
    }
    return NULL;
}

/* MP5 / MP6 port: a duel shows its own game's pages, as they are. Page 0-3 of MP5's 5NN is message
 * 0x3F0109 + 5 * (NN - 41) + page of data/mp5mes.bin (page 2 is empty there), MP6's are in data/mp6mes.bin (0x41....).
 * A message file: how many, offsets from byte 4, per message a size word and the text (MP4's own codes). Read here,
 * in instDll, where there is room for the file; only the three texts stay. */
#define BOWSER_PORT_PAGE 400
static char bowserPortPage[3][BOWSER_PORT_PAGE];

static void BowserPortInstLoad(void)
{
    static const u8 pages[3] = { 0, 1, 3 };
    BowserModeWork *work = &bowserModeWork;
    s32 port = BowserMgPort(work->mg_no);
    s32 i, j, no, len, x, lines;
    MgInfo *row;
    u8 *data;
    const char *src;
    char c;

    if (!work->active || work->mg_pending != BOWSER_MG_BATTLE || !port || bowserRowMg < 0) {
        return;
    }
    row = &mgInfoTbl[bowserRowMg];
    if (port == 5) {
        no = 0x109 + (work->mg_no - 541) * 5;
        data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_MP5MES, 0x3F), HU_MEMNUM_OVL, HEAP_MODEL);
    }
    else {
        no = work->mg_no == 617 ? 0x12B : (work->mg_no == 624 ? 0x130 : 0x135 + (work->mg_no - 651) * 5);
        data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_MP6MES, 0x41), HU_MEMNUM_OVL, HEAP_MODEL);
    }
    row->inst_mess[2] = 0;
    for (i = 0; i < 3; i++) {
        len = 0;
        x = 0;
        bowserPortPage[i][0] = 0;
        if (data != NULL && (u32)(no + pages[i]) < PpcLoadBe32(data)) {
            src = (const char *)(data + 8 + PpcLoadBe32(data + 4 + (no + pages[i]) * 4));
            lines = 1;
            for (j = 0; src[j] != 0 && len < BOWSER_PORT_PAGE - 2; j++) {
                c = src[j];
                if (c == 0x0A && ++lines > 4) {
                    break; /* the box holds four lines */
                }
                bowserPortPage[i][len++] = c;
                if (c == 0x1E && src[j + 1] != 0) {
                    bowserPortPage[i][len++] = src[++j]; /* a colour */
                }
            }
            bowserPortPage[i][len] = 0;
        }
        if (len == 0) {
            BowserInstFit(bowserPortPage[i], &len, &x, i == 0 ? "A duel against Bowser!" : "Win the duel!");
        }
        row->inst_mess[pages[i]] = (u32)(uintptr_t)bowserPortPage[i];
    }
    if (data != NULL) {
        HuMemDirectFree(data);
    }
}

/* instDll: 1 = the game about to start is a Bowser Mode round game. Its box is then shown
 * whatever the game's type and the "explanations" setting say, with Bowser on it. */
s32 BowserModeInstGame(void)
{
    BowserPortInstLoad();
    return BowserInstFind() != NULL;
}

/* instDll: the text of a page (0 rules, 1 controls, 3 advice) as a window message, or 0 for
 * the game's own page. */
uintptr_t BowserModeInstMess(s32 page)
{
    const BowserInstText *text = BowserInstFind();
    BowserModeWork *work = &bowserModeWork;
    const char *src;
    char *dst;
    s32 len = 0;
    s32 x = 0;

    if (!text) {
        return 0;
    }
    if (page == 0) {
        src = text->rules;
        dst = bowserInstBuf[0];
    }
    else if (page == 1) {
        src = text->heroes;
        dst = bowserInstBuf[1];
    }
    else if (page == 3) {
        src = text->bowser;
        dst = bowserInstBuf[2];
    }
    else {
        return 0;
    }
    if (!src) {
        return 0;
    }
    dst[0] = 0;
    BowserInstFit(dst, &len, &x, src);
    if (page == 0 && work->mg_penalty < 3 && work->mg_pending != BOWSER_MG_BOSS) {
        /* its own line, in red (colour 2; 7 is the window's own) */
        dst[len++] = '\n';
        dst[len++] = 0x1E;
        dst[len++] = 0x03;
        x = 0;
        BowserInstFit(dst, &len, &x, work->mg_pending == BOWSER_MG_DOOM ? "Loser pays" : "First out pays");
        BowserInstFit(dst, &len, &x, bowserPenaltyRule[work->mg_penalty]);
        dst[len++] = 0x1E;
        dst[len++] = 0x08;
        dst[len] = 0;
    }
    /* v17z101: the box holds 4 lines; a 5th starts over at the top and writes over the first
     * (that was the jumble). Cut anything after the 4th line. */
    {
        s32 i, lines = 1;

        for (i = 0; dst[i] != 0; i++) {
            if (dst[i] == '\n' && ++lines > 4) {
                dst[i] = 0;
                break;
            }
        }
    }
    return (uintptr_t)dst;
}

static s32 BowserLaunchMG(s32 faded)
{
    s32 mg;

    if (!bowserModeWork.active) {
        return 0;
    }
    BowserModeBoardSync();
    mg = BowserModeMGSetup();
    if (mg < 0) {
        return 0;
    }
    if (bowserModeWork.mg_pending != BOWSER_MG_BATTLE && bowserModeWork.mg_pending != BOWSER_MG_BOSS) {
        BowserRoulette(mg, faded);
        if (bowserModeWork.mg_pending == BOWSER_MG_DOOM) {
            BowserDoomAsk(bowserModeWork.mg_no - 435);
            bowserModeWork.phase = BOWSER_PHASE_MG_WAIT;
        }
        /* v17z95: no rule text boxes here any more, the game's how-to-play box has them (instDll) */
    }
    /* v17d: ask the battle state, not mg_pending. v17's random Booksquirm
     * came back as id 3 (= BOWSER_MG_BATTLE) and fell through to Hide and Go
     * BOOM! with mg_pending 3, so the board treated the round's minigame as
     * a mid-round battle and came back at hero 4 (only he got a turn). */
    bowserMGRoundEnd = !(bbs && bbs->battleState == BOWSER_BATTLE_LAUNCHED);
    GWSystem.mg_next = mg;
    bowserMGTransProc = HuPrcChildCreate(BowserMGTransFunc, 0x2006, 0x3800, 0, boardMainProc);
    HuPrcDestructorSet2(bowserMGTransProc, BowserMGTransDestroy);
    while (bowserMGTransProc != NULL) {
        HuPrcVSleep();
    }
    return 1;
}

void BowserHook_MGSetup(void)
{
    if (BowserLaunchMG(1)) { /* after the round: MainFunc faded to black */
        return;
    }
    BoardMGSetupExec();
}

static s32 bowserHooksInstalled;

#define BOWSER_ITEM_TEXT 0xA000    /* more than item.c's code */
#define BOWSER_RESTORE_CALLS 0xA0  /* instructions to look back from the suit coming off (it is 0x63) */
void BowserModeInstallHooks(void)
{
#ifdef TARGET_PC
    bowserModeWork.frame = 0xBE7FFFFFU;
    bowserDoomHooked = 1;
    bowserHooksInstalled = 1;
    return;
#else
    u32 *textStart;
    u32 *textEnd;
    u32 *site;
    u32 *next;
    u32 turnMoveSize;
    s32 i;
    u32 found = 0;

    bowserModeWork.frame = 0xBE000000;

    if (bowserHooksInstalled) {
        bowserModeWork.frame |= 0x00800000;
        return;
    }

    textStart = (u32 *)BoardObjectSetup;
    textEnd   = (u32 *)((u32)BoardObjectSetup + 0x6E74);

    site = BowserFindBL(textStart, textEnd, (void *)BoardTauntInit, 1);
    if (site) {
        BowserPatchBL(site, (void *)BowserHook_CreateBoard);
        found |= 1;
    }
    site = BowserFindBL(textStart, textEnd, (void *)BoardModelKillAll, 1);
    if (site) {
        BowserPatchBL(site, (void *)BowserHook_DestroyBoard);
        found |= 2;
    }
    site = BowserFindBL(textStart, textEnd, (void *)BoardStartExec, 1);
    if (site) {
        BowserPatchBL(site, (void *)BowserHook_BoardStart);
        found |= 4;
    }
    site = BowserFindBL(textStart, textEnd, (void *)BoardPlayerPostTurnHookExec, 1);
    if (site) {
        BowserPatchBL(site, (void *)BowserHook_PostTurn);
        found |= 8;
    }
    site = BowserFindBL(textStart, textEnd, (void *)BoardMGSetupExec, 1);
    if (site) {
        BowserPatchBL(site, (void *)BowserHook_MGSetup);
        found |= 16;
    }
    site = BowserFindBL(textStart, textEnd, (void *)BoardPlayerTurnExec, 2);
    if (site) {
        BowserPatchBL(site, (void *)BowserHook_PlayerTurn);
        found |= 32;
    }
    /* v14 hooks 7-15. Ranges come from config/GMPE01_00/symbols.txt: these
     * files build byte-for-byte (Matching), so a static function sits at a
     * fixed distance from a public one in the same file.
     *   BoardSpaceLandExec              size 0x474
     *   BoardSpaceBlockExec             size 0x180
     *   BoardStarExec 0xCC, then ExecStar size 0x8F4
     * BoardPlayerTurnMoveExec and item.c have grown since: their hooks go by the calls themselves (the fixed
     * ranges had stopped matching, so traps, the Mega stomp and the mode's Bowser Suit did nothing). */
    turnMoveSize = BowserFuncSize((void *)BoardPlayerTurnMoveExec);
    if (BowserPatchAll((void *)BoardPlayerTurnMoveExec, 0, turnMoveSize, (void *)BoardSpaceLandExec, (void *)BowserHook_SpaceLand)) {
        found |= 0x40;
    }
    if (BowserPatchAll((void *)BoardPlayerTurnMoveExec, 0, turnMoveSize, (void *)BoardSpaceWalkEventExec, (void *)BowserHook_WalkEvent)) {
        found |= 0x80;
    }
    if (BowserPatchAll((void *)BoardSpaceLandExec, 0, 0x474, (void *)BoardBowserExec, (void *)BowserHook_BowserSpace)) {
        found |= 0x100;
    }
    if (BowserPatchAll((void *)BoardSpaceBlockExec, 0, 0x180, (void *)BoardSpaceBlockPosSet, (void *)BowserHook_BlockFound)) {
        found |= 0x200;
    }
    site = BowserFindBL((u32 *)((u32)BoardStarExec + 0xCC), (u32 *)((u32)BoardStarExec + 0xCC + 0x8F4),
        (void *)BoardCameraMotionWait, 1);
    if (site) {
        BowserPatchBL(site, (void *)BowserHook_StarCamWait);
        found |= 0x400;
    }
    if (BowserPatchAll((void *)BoardStarExec, 0xCC, 0x8F4, (void *)BoardPlayerCoinsGet, (void *)BowserHook_StarCoinsGet)) {
        found |= 0x800;
    }
    if (BowserPatchAll((void *)BoardStarExec, 0xCC, 0x8F4, (void *)BoardPlayerCoinsAdd, (void *)BowserHook_StarCoinsAdd)) {
        found |= 0x1000;
    }
    /* ExecItemBowser: the one place in item.c that puts the suit on */
    if (BowserPatchAll((void *)BoardItemStart, 0, BOWSER_ITEM_TEXT, (void *)BoardBowserSuitInit, (void *)BowserHook_SuitInit)) {
        found |= 0x2000;
    }
    /* RestoreItemBowser: the one place that takes it off; the model it makes first is the last one before that */
    site = BowserFindBL((u32 *)BoardItemStart, (u32 *)((u32)BoardItemStart + BOWSER_ITEM_TEXT), (void *)BoardBowserSuitKill, 1);
    for (i = 0; site && i < BOWSER_RESTORE_CALLS; i++) {
        if (BowserFindBL(site - i, site - i + 1, (void *)BoardModelCreate, 1)) {
            break;
        }
    }
    if (site && i < BOWSER_RESTORE_CALLS) {
        site -= i;
        BowserPatchBL(site, (void *)BowserHook_SuitRestoreModel);
        found |= 0x4000;
    }
    /* v14 hook 16: the game's main loop reads the pads once a frame. */
    site = BowserFindBL((u32 *)main, (u32 *)((u32)main + 0x22C), (void *)HuPadRead, 1);
    if (site) {
        BowserPatchBL(site, (void *)BowserHook_PadRead);
        found |= 0x8000;
    }
    /* v15f hook 19: Mega heroes jump onto Bowser (see BowserHook_MegaPass). */
    /* MegaPlayerPassFunc is static in player.c: it is the call right after Mp3StepExec's. */
    site = BowserFindBL((u32 *)BoardPlayerTurnMoveExec, (u32 *)((u32)BoardPlayerTurnMoveExec + turnMoveSize),
        (void *)Mp3StepExec, 1);
    if (site) {
        bowserMegaPassOrig = (s32 (*)(s32, s32))BowserNextCall(site, &next);
        if (bowserMegaPassOrig != NULL) {
            BowserPatchBL(next, (void *)BowserHook_MegaPass);
            found |= 0x40000;
        }
    }
    /* v16 hooks 20-22: Bowser's choices in the game's Bowser space event
     * (v16; since v17e the Doom games are round games and these stay idle). */
    {
        u32 doom = 0;
        doom += BowserPatchAll((void *)BoardBowserExec, BOWSER_EXECBOWSER_OFS, BOWSER_EXECBOWSER_SIZE,
            (void *)BoardRandMod, (void *)BowserHook_RandEvent) ? 1 : 0;
        doom += BowserPatchAll((void *)BoardBowserExec, BOWSER_EXECGAME_OFS, BOWSER_EXECGAME_SIZE,
            (void *)BoardRandMod, (void *)BowserHook_RandGame) ? 1 : 0;
        doom += BowserPatchAll((void *)BoardBowserExec, BOWSER_CONFIGEVENT_OFS, BOWSER_CONFIGEVENT_SIZE,
            (void *)BoardRandMod, (void *)BowserHook_RandConfig) ? 1 : 0;
        if (doom == 3) {
            found |= 0x80000;
            bowserDoomHooked = 1;
        }
    }
    /* v17z90 hook 26: see BowserHook_BooStars. ExecItemBooBall =
     * BoardItemStart + 0x4888, size 0x1370 (symbols.txt). */
    BowserPatchAll((void *)BoardItemStart, 0x4888, 0x1370, (void *)GWStarsGet, (void *)BowserHook_BooStars);
    /* v17l hook 23: see BowserHook_ComUseItemCheck. */
    if (BowserPatchAll((void *)((u32)BoardRollTutorialSet - COMROLL_OFS), 0, COMROLL_SIZE,
            (void *)BoardComUseItemCheck, (void *)BowserHook_ComUseItemCheck)) {
        found |= 0x100000;
    }
    /* v17y hook 24: see BowserHook_TurnNext. ExecTurnStart = BoardTurnNext
     * + 0x8C, size 0x28C (symbols.txt). */
    if (BowserPatchAll((void *)BoardTurnNext, 0x8C, 0x28C, (void *)BoardTurnNext, (void *)BowserHook_TurnNext)) {
        found |= 0x200000;
    }
    else if (BowserPatchAll((void *)BoardTurnNext, 0x8C, 0x28C, (void *)BoardCameraMotionWait, (void *)BowserHook_TurnEndCamWait)) {
        found |= 0x200000;
    }
    /* v17z15 hook 25: see BowserHook_Last5. */
    if (BowserPatchAll((void *)((u32)BoardLast5GfxInit - LAST5_MAINFUNC_OFS), 0, LAST5_MAINFUNC_SIZE,
            (void *)BoardLast5Exec, (void *)BowserHook_Last5)) {
        found |= 0x400000;
    }
    /* v15c hooks 17-18: see BowserHook_WipeCopyAlloc. */
    if (BowserPatchAll((void *)WipeInit, WIPECROSS_OFS, WIPECROSS_SIZE, (void *)HuMemDirectMallocNum,
            (void *)BowserHook_WipeCopyAlloc)) {
        found |= 0x10000;
    }
    if (BowserPatchAll((void *)WipeInit, WIPECROSS_OFS, WIPECROSS_SIZE, (void *)GXCopyTex,
            (void *)BowserHook_WipeCopyTex)) {
        found |= 0x20000;
    }
    bowserModeWork.frame = 0xBE000000 | found;
    bowserHooksInstalled = 1;
#endif
}
