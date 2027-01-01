#ifndef _GAME_BOWSER_MODE_H
#define _GAME_BOWSER_MODE_H
#include "version.h"

/*
 * Bowser Mode (proof of concept)
 * ------------------------------
 * Bowser is a 5th player. The rest of the game still thinks there are
 * exactly 4 players (GWPlayer[4] is used in ~2,000 places), so Bowser does
 * NOT live in GWPlayer. Instead he has his own record, BowserModeWork, which
 * lives in the main game executable (main.dol) so it survives the board and
 * minigame overlays being swapped in and out.
 *
 * The same record doubles as the "mailbox" for the companion app:
 *   - the game writes Bowser's state, the heroes' positions and what it is
 *     waiting for (phase + choices);
 *   - the companion bridge (bowser_mode/companion/bridge.py) finds the record
 *     in Dolphin's emulated RAM by its magic "BWSRMODE", reads it, and writes
 *     commands into cmd_* then bumps cmd_seq;
 *   - the game consumes a command by copying cmd_seq into cmd_ack.
 *
 * All multi-byte values are big-endian (GameCube). Offsets are fixed and
 * mirrored in bridge.py; bump BOWSER_MODE_VERSION if you change the layout.
 */

#include "dolphin.h"

/* v17z57: voice clips (global sound ids, read from vanilla code).
 * 0x3E/0x3F are the Koopa Kid's (board bowser.c mini Bowser balloon,
 * window.c winVoiceTbl); Bowser's own are 0x3A-0x3D (board bowser.c,
 * w06 bowser.c, m450/m460/m463). Toad's is 0x37 (window.c winVoiceTbl,
 * the centre host voice in mentDll's ending). */
#define BOWSER_SE_LAUGH 0x3A /* "Gwahaha", goes with his laugh pose */
#define BOWSER_SE_UPSET 0x3B /* grumbles when things go wrong */
#define BOWSER_SE_ROAR 0x3C  /* roar, goes with fire breath / power-up */
#define BOWSER_SE_GRUNT 0x3D /* jump / stomp effort */
#define BOWSER_SE_KID_LAUGH 0x3E /* Koopa Kid only (the toll Kid) */
#define BOWSER_SE_TOAD 0x37

#define BOWSER_MODE_VERSION 8
#define BOWSER_MODE_VERSION_SAVE_OK(v) ((v) >= 5 && (v) <= 8) /* the saved part (first 0xA0 bytes) is the same in 5, 6 and 7 */

/* Master switch: Bowser Mode turns on automatically for (non-team) Party
 * Mode games on the six main boards. Set to 0 to build an otherwise-unchanged
 * game. */
#ifndef BOWSER_MODE_ENABLE
#define BOWSER_MODE_ENABLE 1
#endif

#define BOWSER_HERO_MAX 4
#define BOWSER_TRAP_MAX 3
#define BOWSER_CHOICE_MAX 4

/* What the game is currently waiting for (BowserModeWork.phase) */
#define BOWSER_PHASE_IDLE 0      /* heroes' turns / cutscenes */
#define BOWSER_PHASE_PLAN 1      /* Bowser's turn: spend BP, then end plan */
#define BOWSER_PHASE_ROLL 2      /* waiting for Bowser to hit the dice */
#define BOWSER_PHASE_JUNCTION 3  /* pick a path: choice_space[0..choice_count-1] */
#define BOWSER_PHASE_MOVING 4    /* Bowser is walking, nothing to do */
#define BOWSER_PHASE_MG_CANNON 5 /* Hide and Go BOOM!: pick a cannon 0-3 */
#define BOWSER_PHASE_MG_WAIT 6   /* minigame running, nothing to do */
#define BOWSER_PHASE_GAME_OVER 7 /* winner decided, see winner */
#define BOWSER_PHASE_REROLL 8    /* keep the roll or pay for a reroll */
#define BOWSER_PHASE_GIFT 9      /* Bowser's Gift: pick an effect for gift_hero */
#define BOWSER_PHASE_MG_BOMB 10  /* Bowser's Bigger Blast: pick the bomb plunger */
#define BOWSER_PHASE_PICK_HERO 11 /* v15e: several heroes on his space: choice_space = hero indices */
#define BOWSER_PHASE_MG_LIVE 12  /* v17: a hazard minigame mg_no is running: Bowser steers its danger
                                  * live from the app (BOWSER_CMD_MG_LIVE), mg_info has its status */
#define BOWSER_PHASE_MG_PLAN 13  /* v16: pick an option for minigame mg_no: choice_count options,
                                  * mg_plan_step says which question (see the app) */
#define BOWSER_PHASE_DOOM_PICK 14 /* Bowser space: pick one of BOWSER_GIFT_COUNT presents (v17e: no Doom games here) */

/* Commands the app can send (BowserModeWork.cmd_type) */
/* v17z37: the Start menu in the app. Not commands: their own bytes
 * (pause_req, taunt_req), so they never wait behind a command or get
 * eaten by a wait loop that doesn't expect them. */
#define BOWSER_PAUSE_NONE 0
#define BOWSER_PAUSE_OPEN 1     /* open the board's pause screen */
#define BOWSER_PAUSE_CLOSE 2    /* close it */
#define BOWSER_REQ_TIMEOUT 120  /* frames a request waits for a moment it can be done */

#define BOWSER_CMD_NONE 0
#define BOWSER_CMD_END_PLAN 1    /* finish planning, go to the roll */
#define BOWSER_CMD_ROLL 2        /* hit the dice block */
#define BOWSER_CMD_CHOOSE 3      /* arg0 = index into choice_space */
#define BOWSER_CMD_PLACE_TRAP 4  /* arg1 = space index, arg0 = trap type */
#define BOWSER_CMD_DICE_PLUS 5   /* buy +1 die for this turn */
#define BOWSER_CMD_PICK_CANNON 6 /* arg0 = cannon 0-3 / bomb plunger 0-4 */
#define BOWSER_CMD_REROLL 7      /* pay for a reroll (REROLL phase) */
#define BOWSER_CMD_KEEP 8        /* keep the roll (REROLL phase) */
#define BOWSER_CMD_STAR_TAX 9    /* star costs 30 until the next star is bought */
#define BOWSER_CMD_STAR_SHUFFLE 10 /* arg0 = star slot 0-7 (see star_cand) */
#define BOWSER_CMD_THWOMP 11     /* arg1 = space for the Thwomp toll */
#define BOWSER_CMD_PEEK 12       /* arg0 = 0 hero items, 1 hidden block */
#define BOWSER_CMD_MG_PICK 13    /* arg0 = BOWSER_MG_BOOM / _BLAST, or a minigame number - 400 (v16) */
#define BOWSER_CMD_MG_LIVE 14    /* v17: arg0 = control slot 0-7, arg1 = value (0-254, 255 = let the game pick) */
#define BOWSER_CMD_HOP 15        /* v17: Goomba's Greedy Gala only: arg1 = space Bowser jumps to */
#define BOWSER_CMD_PENALTY 16    /* v17j: Loser's Penalty, arg0 = 0 all coins, 1 half the coins, 2 all items */
#define BOWSER_CMD_SINK 17       /* v17z105: Bowser's Enchanted Inferno only: sink island arg0 (0 north, 1 west, 2 east, 3 south) */

/* Trap types */
#define BOWSER_TRAP_COIN_SNATCH 0 /* hero loses 10 coins, Bowser gains BP */
#define BOWSER_TRAP_ITEM_THIEF 1  /* hero loses one item */
#define BOWSER_TRAP_TYPES 2

/* Bowser's Gift effects (hero landed on a Bowser space) */
#define BOWSER_GIFT_COINS 0  /* take 10 coins */
#define BOWSER_GIFT_SWAP 1   /* swap places with Bowser */
#define BOWSER_GIFT_ITEM 2   /* destroy one item */
#define BOWSER_GIFT_HOME 3   /* v17e: send the hero back to the start space */
#define BOWSER_GIFT_TAX 4    /* v17e: every hero pays Bowser BOWSER_GIFT_TAX_AMOUNT coins */
#define BOWSER_GIFT_CHARGE 5 /* v17e: Bowser gets BOWSER_GIFT_CHARGE_BP points */
#define BOWSER_GIFT_COUNT 6
#define BOWSER_GIFT_TAX_AMOUNT 5
#define BOWSER_GIFT_CHARGE_BP 8

/* 4v1 minigames */
#define BOWSER_MG_RANDOM 0
#define BOWSER_MG_BOOM 1     /* Hide and Go BOOM! (m418) */
#define BOWSER_MG_BLAST 2    /* Bowser's Bigger Blast (m440), Bowser picks the bomb */
#define BOWSER_MG_BATTLE 3   /* 1v1 Bowser Battle (m445-m449, story type 6 games) */
#define BOWSER_MG_BOSS 4     /* Final Boss fight (m450), triggered on last turn */
#define BOWSER_MG_HAZARD 5   /* v17: all 4 heroes play a 4-player game, Bowser steers its hazard */
#define BOWSER_MG_DOOM 6     /* v17e: a Doom minigame (m435-m437) as the round game */
#define BOWSER_MG_REVO 7     /* v16: Reversal of Fortune (m444) from a Bowser space */
#define BOWSER_MG_NUMBERED 100 /* v17d: mg_next >= this: minigame number mg_next + 300. v16/v17
                                * used minigame - 400 from 10 up, so Booksquirm (403) came out as 3,
                                * which is BOWSER_MG_BATTLE, and Minigame Pick refused it */
#define BOWSER_MG_BYNO 255   /* MP7 port: mg_next says "the game in mg_next_no" (a minigame number too big for
                              * mg_next, Mario Party 7's 7NN). Minigame Pick sends it as arg0 with the number in arg1. */
#define BOWSER_MG_ID(no) ((no) - 300)   /* minigame number -> mg_next id */
#define BOWSER_MG_NO(id) ((id) + 300)   /* mg_next id -> minigame number */

/* How Bowser takes part in the minigame now running (BowserModeWork.mg_style) */
#define BOWSER_STYLE_NONE 0
#define BOWSER_STYLE_HAZARD 1 /* v17: all 4 heroes play, Bowser steers the danger from the app.
                               * Heroes still standing at the end get the game's own coins;
                               * Bowser wins the round if 1 hero or none is left standing. */
#define BOWSER_STYLE_DOOM 4  /* Doom minigame: Bowser set the penalty and twist, the loser pays */
#define BOWSER_STYLE_REVO 5  /* Reversal of Fortune */
#define BOWSER_STYLE_DUEL 6  /* v17z22: a 1v1 battle where Bowser steers the game from the app (Mushroom Medic),
                              * live slots and status like a hazard game, scored as a battle */

/* Messages shown in the app's log (BowserModeWork.last_event) */
#define BOWSER_EVT_NONE 0
#define BOWSER_EVT_TURN_START 1
#define BOWSER_EVT_ROLLED 2         /* arg = total */
#define BOWSER_EVT_TRAP_PLACED 3    /* arg = space */
#define BOWSER_EVT_TRAP_SPRUNG 4    /* arg = hero index */
#define BOWSER_EVT_AMBUSH_STAR 5    /* arg = hero index */
#define BOWSER_EVT_AMBUSH_COINS 6   /* arg = hero index */
#define BOWSER_EVT_MG_BOWSER_WIN 7
#define BOWSER_EVT_MG_HEROES_WIN 8
#define BOWSER_EVT_HEROES_WIN_GAME 9
#define BOWSER_EVT_BOWSER_WIN_GAME 10
#define BOWSER_EVT_NOT_ENOUGH_BP 11
#define BOWSER_EVT_STAR_TAX 12      /* arg = new price */
#define BOWSER_EVT_STAR_MOVED 13    /* arg = space */
#define BOWSER_EVT_THWOMP_PLACED 14 /* arg = space */
#define BOWSER_EVT_THWOMP_TOLL 15   /* arg = hero index */
#define BOWSER_EVT_GIFT 16          /* arg = hero index */
#define BOWSER_EVT_VAULT_KEY 17     /* arg = hero index */
#define BOWSER_EVT_REROLLED 18      /* arg = new total */
#define BOWSER_EVT_ITEM_STOLEN 19   /* arg = hero index */
#define BOWSER_EVT_TIME_UP 20       /* last turn over, team short of the goal */
#define BOWSER_EVT_ARRIVED 21       /* Bowser's crash-in intro at game start */
#define BOWSER_EVT_BATTLE_WIN 22    /* arg = hero index, hero won Bowser Battle */
#define BOWSER_EVT_BATTLE_LOSE 23   /* arg = hero index, Bowser won, stole a star */
#define BOWSER_EVT_BOSS_WIN 24      /* heroes beat the final boss, earned 2 stars */
#define BOWSER_EVT_BOSS_FAIL 25     /* heroes lost the final boss fight */
#define BOWSER_EVT_MG_DRAW 26       /* v16: nobody won the minigame */
#define BOWSER_EVT_DOOM_WIN 27      /* v16: arg = hero index, Bowser won his Doom minigame */
#define BOWSER_EVT_DOOM_LOSE 28     /* v16: arg = hero index, the hero beat Bowser's Doom minigame */
#define BOWSER_EVT_BAD_SPACE 29     /* v16: arg = space, not a real space (path point) */
#define BOWSER_EVT_HAZARD_END 30    /* v17: arg = heroes still standing at the end of a hazard game */
#define BOWSER_EVT_HOP 31           /* v17: arg = space, Bowser leapt there (Goomba Hop) */
#define BOWSER_EVT_MEGA_WRESTLE 32  /* v17i: arg = hero, a Mega hero wrestles Bowser (m457), his controller plays him */
#define BOWSER_EVT_MEGA_SHOVE 33    /* v17i: arg = hero, the same with the m458 match */
#define BOWSER_EVT_DOOM_FREE 34     /* v17j: arg = hero, lost the Doom minigame but no Loser's Penalty was bought */
#define BOWSER_EVT_PENALTY 35       /* v17j: arg = bit mask of the heroes who pay Bowser's Loser's Penalty */
#define BOWSER_EVT_HOP_WAIT 36      /* v17z9: arg = turns until Goomba Hop can be used again */
#define BOWSER_EVT_HOP_NEAR 37      /* v17z9: arg = space, too close to a hero for Goomba Hop */
#define BOWSER_EVT_SINK 38          /* v17z105: arg = island 0-3 Bowser marked (Sink Island): it sinks at his next turn */
#define BOWSER_EVT_BOWSER_TIME 39   /* v17z105: arg = island 0-3 sunk at Bowser Time (every 7 turns) */
#define BOWSER_EVT_SHUFFLE_NEAR 40  /* v17z118: arg = hero 0-3 too close to the star for Star Shuffle */
#define BOWSER_EVT_REFUSED 41       /* QA8: arg = command << 8 | BOWSER_WHY_*: why it was refused (the app only, never the TV).
                                     * BOWSER_EVT_NOT_ENOUGH_BP is only about BP now */
#define BOWSER_WHY_NO_CHARGES 1     /* no trap charges left */
#define BOWSER_WHY_HAS_TRAP 2       /* that space has a trap */
#define BOWSER_WHY_TRAPS_FULL 3     /* BOWSER_TRAP_MAX traps are out */
#define BOWSER_WHY_SPACE_TYPE 4     /* traps go on blue and red spaces only */
#define BOWSER_WHY_SPACE_GONE 5     /* the space is under the lava or closed now */
#define BOWSER_WHY_NO_STAR 6        /* no Star for sale on this board */
#define BOWSER_WHY_STAR_FIXED 7     /* the Star has its own price and place here */
#define BOWSER_WHY_TAXED 8          /* the tax is on already */
#define BOWSER_WHY_COOLDOWN 9       /* cd_shuffle / cd_mg_pick is still counting */
#define BOWSER_WHY_SAME_SPOT 10     /* the Star is there already */
#define BOWSER_WHY_KID_SPOT 11      /* the board's own Koopa Kid stands on that Star spot */
#define BOWSER_WHY_SPOT_CLOSED 12   /* no Star spot, or not one that can be used now */
#define BOWSER_WHY_KID_OUT 13       /* a toll keeper is on the board already */
#define BOWSER_WHY_ON_STAR 14       /* that is the Star's space */
#define BOWSER_WHY_ON_HERO 15       /* a hero stands there */
#define BOWSER_WHY_ON_BOWSER 16     /* Bowser stands there */
#define BOWSER_WHY_USED 17          /* used already, once per turn or round */
#define BOWSER_WHY_NOT_HERE 18      /* not on this board, or not from this part of it */
#define BOWSER_WHY_SUNK 19          /* that island is under the lava already */
#define BOWSER_WHY_SINK_PENDING 20  /* an island is marked already */
#define BOWSER_WHY_GAME_OFF 21      /* the minigame is off in the settings, not on the disc or no Bowser game */
#define BOWSER_WHY_PENALTY_SET 22   /* a Loser's Penalty is on already */
#define BOWSER_WHY_MAX_DICE 23      /* no more dice this turn */
#define BOWSER_WHY_NOT_NOW 24       /* wrong part of the turn */
#define BOWSER_WHY_NO_SPACE 25      /* no such space, island or penalty */

/* Tuning table (design doc section 2). All first guesses. */
#define BOWSER_BP_START 10
#define BOWSER_BP_MAX 50
#define BOWSER_BP_ROUND 3
#define BOWSER_BP_LAND_BLUE 1
#define BOWSER_BP_LAND_RED 3
#define BOWSER_BP_LAND_BOWSER 5
#define BOWSER_BP_HERO_RED 2
#define BOWSER_BP_HERO_BOWSER 5
#define BOWSER_BP_MG_WIN 10
#define BOWSER_BP_MG_LOSE 2
#define BOWSER_COST_TRAP 3
#define BOWSER_COST_DICE_PLUS 6
#define BOWSER_TRAP_CHARGES_START 2
#define BOWSER_TRAP_CHARGES_MAX 4
#define BOWSER_TRAP_COINS 10
#define BOWSER_AMBUSH_COINS 20
#define BOWSER_SURVIVE_COINS 5     /* v17v: each hero still standing after a minigame */
#define BOWSER_BOUNTY_COINS 10     /* v17v: hero beats Bowser in a battle (+ BP he spent this round) */
#define BOWSER_RESCUE_COINS 5      /* v17v: each, when a hero lands on a broke hero's space */
#define BOWSER_VENDOR_COINS 8      /* v17v: the Toad vendor's gift */
#define BOWSER_VENDOR_EVERY 3      /* v17v: he shows up every 3 rounds */
#define BOWSER_STREAK_COINS 5      /* v17x: second minigame win in a row */
#define BOWSER_LUCKY_MAX 4         /* v17x: lucky spaces per board */
#define BOWSER_LUCKY_MIN 5         /* v17x: a lucky space pays 5-10 coins */
#define BOWSER_LUCKY_RANGE 6
#define BOWSER_DICE 2
#define BOWSER_DICE_FINAL_PUSH 3   /* last 5 turns */
#define BOWSER_DICE_MAX 4          /* v17z18: Final Push + Extra Die */
#define BOWSER_COST_REROLL 5
#define BOWSER_COST_THWOMP 8
#define BOWSER_COST_STAR_TAX 10
#define BOWSER_COST_STAR_SHUFFLE 15
#define BOWSER_COST_PEEK 2
#define BOWSER_COST_MG_PICK 8
#define BOWSER_COST_PENALTY 10     /* v17j: Loser's Penalty, for the round's minigame */
#define BOWSER_COST_HOP 12         /* v17: Goomba Hop, once every 3 turns (5 in a game over 20). Goomba's Greedy Gala, and the ported boards while the paths cut Bowser off. Costly on purpose (Kyle): no hopping round the areas every turn */
#define BOWSER_COST_SINK 50        /* v17z105 (Kyle): Sink Island on Bowser's Enchanted Inferno costs all 50 BP */
#define BOWSER_STAR_PRICE 20
#define BOWSER_STAR_PRICE_TAXED 30
#define BOWSER_THWOMP_TOLL 10
#define BOWSER_GIFT_COIN_AMOUNT 10
#define BOWSER_MG_LOSS_COINS 5     /* each hero pays this when Bowser wins a 4v1 */
#define BOWSER_SHUFFLE_COOLDOWN 3  /* rounds */
#define BOWSER_MG_PICK_COOLDOWN 2  /* rounds */
#define BOWSER_SHUFFLE_SAFE_DIST 5 /* no shuffle with a hero this close to the star */
#define BOWSER_VAULT_KEY_CHANCE 30 /* % chance a hidden block holds a Vault Key */

/* App wait limits, in frames (60 = 1 second). If the app is not connected
 * the game never hangs: Bowser plays himself after the timeout. */
#define BOWSER_WAIT_PLAN (60 * 45)
#define BOWSER_WAIT_ROLL (60 * 20)
#define BOWSER_WAIT_JUNCTION (60 * 15)
#define BOWSER_WAIT_CANNON (60 * 4) /* must stay under the 300-frame pick window */
#define BOWSER_WAIT_REROLL (60 * 8)
#define BOWSER_WAIT_GIFT (60 * 10)
#define BOWSER_WAIT_BOMB (60 * 6)
#define BOWSER_WAIT_PICK_HERO (60 * 15)
#define BOWSER_WAIT_MG_PLAN (60 * 12)  /* v16: each question before a Bowser minigame */
#define BOWSER_WAIT_DOOM (60 * 12)     /* v16: gift or Doom minigame */

typedef struct bowser_mode_work {
/* 0x00 */ char magic[8];            /* "BWSRMODE" */
/* 0x08 */ u16 version;              /* BOWSER_MODE_VERSION */
/* 0x0A */ u8 active;                /* 1 = Bowser Mode game in progress */
/* 0x0B */ u8 phase;                 /* BOWSER_PHASE_* */
/* 0x0C */ s16 space;                /* Bowser's board space (1-based) */
/* 0x0E */ s16 bp;                   /* Bowser Points */
/* 0x10 */ u8 trap_charges;
/* 0x11 */ u8 vault_stars;           /* stars Bowser has stolen */
/* 0x12 */ u8 team_stars;            /* stars the heroes hold right now */
/* 0x13 */ u8 star_goal;             /* team needs this many to win */
/* 0x14 */ s16 trap_space[BOWSER_TRAP_MAX]; /* 0 = empty slot */
/* 0x1A */ u8 trap_type[BOWSER_TRAP_MAX];
/* 0x1D */ u8 dice_count;            /* dice Bowser rolls this turn */
/* 0x1E */ u8 dice[3];               /* last roll, 0 = unused die */
/* 0x21 */ u8 roll_left;             /* steps left while moving */
/* 0x22 */ u8 choice_count;          /* valid entries in choice_space */
/* 0x23 */ u8 winner;                /* 0 none, 1 heroes, 2 Bowser */
/* 0x24 */ s16 choice_space[BOWSER_CHOICE_MAX];
/* 0x2C */ u32 cmd_seq;              /* app: increment after writing cmd */
/* 0x30 */ u32 cmd_ack;              /* game: last cmd_seq consumed */
/* 0x34 */ u8 cmd_type;              /* BOWSER_CMD_* */
/* 0x35 */ u8 cmd_arg0;
/* 0x36 */ s16 cmd_arg1;
/* 0x38 */ u32 frame;                /* heartbeat, counts up while waiting */
/* 0x3C */ s16 hero_space[BOWSER_HERO_MAX];
/* 0x44 */ s16 hero_coins[BOWSER_HERO_MAX];
/* 0x4C */ s8 hero_stars[BOWSER_HERO_MAX];
/* 0x50 */ u8 hero_char[BOWSER_HERO_MAX]; /* bits 0-3 the character number, bits 4-7 the guest who wears it, 0 = none */
/* 0x54 */ s16 last_event;           /* BOWSER_EVT_* */
/* 0x56 */ s16 last_event_arg;
/* 0x58 */ u32 event_seq;            /* increments with every event */
/* 0x5C */ u8 turn;
/* 0x5D */ u8 max_turn;
/* 0x5E */ s16 star_space;           /* 0 = no Star to tax or move (hidden, or sold another way) */
/* 0x60 */ u32 space_table;          /* address of the board's space array */
/* 0x64 */ s16 space_count;
/* 0x66 */ u16 space_stride;         /* sizeof(BoardSpace) */
/* 0x68 */ u8 mg_cannon;             /* Hide and Go BOOM! last cannon pick */
/* 0x69 */ u8 mg_pending;            /* BOWSER_MG_* launched from the board, 0 = none */
/* 0x6A */ u8 board;                 /* GWSystem.board */
/* 0x6B */ u8 star_price;            /* 20, or 30 under Star Tax */
/* --- version 2 --- */
/* 0x6C */ s16 star_cand[8];         /* the board's possible star spaces: 0 = the Star can't move to this slot,
                                    * -1 (all) = it stands still and has its own price (no tax either) */
/* 0x7C */ u8 cd_shuffle;            /* rounds until Star Shuffle is ready */
/* 0x7D */ u8 cd_mg_pick;            /* rounds until Minigame Pick is ready */
/* 0x7E */ u8 mg_next;               /* BOWSER_MG_* chosen for the next round */
/* 0x7F */ u8 peek;                  /* bit0 hero items, bit1 hidden block */
/* 0x80 */ s16 thwomp_space;         /* 0 = none */
/* 0x82 */ u8 gift_hero;             /* hero on the Bowser space (GIFT phase) */
/* 0x83 */ u8 rerolled;              /* reroll used this turn */
/* 0x84 */ s8 hero_items[BOWSER_HERO_MAX][3]; /* only filled after a Peek */
/* 0x90 */ s16 block_space;          /* hidden block, only after a Peek */
/* 0x92 */ u8 round;                 /* rounds played in this Bowser game */
/* 0x93 */ u8 app_link;              /* game clears it, the bridge sets it to 1 while the
                                    * app is open: "the app is paired" */
/* --- version 3: Bowser's live controller ("virtual pad") ---
 * The app streams the controller while pad_live is set: it writes the pad
 * fields, then bumps pad_seq. Same button bits as a GameCube pad (PAD_BUTTON_*),
 * stick -72..72 with up = positive. If pad_seq stops changing for half a
 * second (app closed, Wi-Fi drop), the game treats the pad as released. */
/* 0x94 */ u32 pad_seq;
/* 0x98 */ u16 pad_btn;
/* 0x9A */ s8 pad_stk_x;
/* 0x9B */ s8 pad_stk_y;
/* 0x9C */ u8 pad_trig_l;
/* 0x9D */ u8 pad_trig_r;
/* 0x9E */ u8 pad_live;              /* game: 1 = stream the controller now */
/* 0x9F */ u8 wanted;                /* game: 1 = player said Yes to "Play Bowser Mode"
                                    * on the Party Mode menu (kept until the next ask) */
#ifdef TARGET_PC
/* 0xA0 */ u32 _board_state_pad;     /* keeps sizeof(BowserModeWork) == 0xDC on 64-bit PC */
#else
/* 0xA0 */ void *_board_state;       /* heap-allocated BowserBoardState (board side) */
#endif
/* --- version 4: Bowser's controller is a real GameCube port ---
 * The app sets which port is Bowser's (pad_port, 1-4, 0 = none). Either a
 * controller plugged into that port in Dolphin plays Bowser, or the app
 * streams its own gamepad into that port (pad_inject = 1, using the
 * version 3 pad fields above). Not saved: the app writes them every poll. */
/* --- version 5: no port needed ---
 * pad_port 0 is now the normal setting: Bowser's gamepad on the app's
 * device is read straight from the pad fields above, without taking one of
 * the 4 GameCube ports, so 4 people can play the heroes. Only Bowser's 1v1
 * battle needs him on a real port (the Koopa Kid is player 2 of the duel);
 * the game then lends him one for the duel (inject_port) and the app's
 * pad is fed into it until the duel is over. */
/* 0xA4 */ u8 pad_port;              /* app: a fixed port 1-4 for Bowser, 0 = none (normal) */
/* 0xA5 */ u8 pad_inject;            /* app: 1 = the app's gamepad is Bowser's controller */
/* 0xA6 */ u8 human_ports;           /* game: bit n set = a human hero uses port n+1 */
/* 0xA7 */ u8 inject_port;           /* game: 1-4 = port lent to Bowser for a duel, 0 = none */
/* --- version 6 (v16) / 7 (v17): Bowser in the minigames. Not saved (the
 * save keeps the first 0xA0 bytes, the same in versions 5 to 7). ---
 * While a Bowser minigame runs, mg_no is its number (401-463) and mg_style
 * says how Bowser plays it. In a hazard game (v17) the app writes Bowser's
 * live controls into mg_plan[] with BOWSER_CMD_MG_LIVE, and the game shows
 * its status in mg_info[] (what each byte means depends on the game, see
 * bridge.py MG_INFO). */
/* 0xA8 */ u16 mg_no;                /* game: minigame number now running or being set up, 0 = none */
/* 0xAA */ u8 mg_style;              /* game: BOWSER_STYLE_* */
/* 0xAB */ u8 mg_info[4];            /* game: hazard game status for the app */
/* 0xAF */ u8 mg_plan_step;          /* game: which question MG_PLAN asks (per minigame) */
/* 0xB0 */ u8 mg_plan[8];            /* Bowser's answers / live controls for the minigame, 0xFF = none */
/* 0xB8 */ u16 mg_last[2];           /* game: last two round minigames (no repeats) */
/* 0xBC */ u32 app_beat;             /* bridge: counts up on every poll (the game only shows it) */
/* --- version 8 (v17h): board memory and hero model readout for the app's
 * debug box (the round 1 pause bug). Not saved. --- */
/* 0xC0 */ u32 dbg_heap_free;        /* game: free bytes in the model heap now */
/* 0xC4 */ u32 dbg_heap_low;         /* game: lowest free bytes seen since the board loaded */
/* 0xC8 */ u8 dbg_hero_shown;        /* game: bit i = hero i's board model is set visible */
/* 0xC9 */ u8 dbg_hero_drawn;        /* game: bit i = hero i's 3D model is not switched off */
/* 0xCA */ u8 dbg_pause;             /* game: 1 = the board's pause menu is open */
/* 0xCB */ u8 mg_penalty;            /* v17j: Loser's Penalty bought for this round's minigame: 0 all coins,
                                    * 1 half the coins, 2 all items, 0xFF = none */
/* 0xCC */ u8 dice4;                 /* v17z18: the 4th die of the last roll (Final Push + Extra Die), 0 = unused */
/* 0xCD */ u8 pause_req;             /* v17z37: app: BOWSER_PAUSE_* request, game clears it when it acts
                                    * (or after BOWSER_REQ_TIMEOUT frames when it can't) */
/* 0xCE */ u8 taunt_req;             /* v17z37: app: 1 = Bowser laughs on the board (Z / right bumper) */
/* 0xCF */ u8 pad_synced;            /* v17z40: bridge: 1 = a controller is synced to the app as Bowser's
                                    * (rewritten with app_beat every half second). Bowser's computer
                                    * plays only while this is off (Kyle 2026-11-27) */
/* --- v17z105: the ported boards (not saved) --- */
/* 0xD0 */ u8 board_custom;          /* game: GW_BOARD_CUSTOM_* (1 Grand Canal, 2 Bowser's Enchanted Inferno, 3 Pagoda Peak) */
/* 0xD1 */ u8 sunk_island;           /* game: Inferno island under the lava 0-3, 0xFF = none */
/* 0xD2 */ u8 sink_pending;          /* game: island Bowser paid to sink at his next turn, 0xFF = none */
/* 0xD3 */ u8 ext;                  /* MP7 port: game: 1 = the fields below are there (the bridge writes
                                    * pad_sub_x/y only then, so an older build's memory after 0xD4 is safe) */
/* --- MP7 port (MP7 games in Bowser Mode): not saved --- */
/* 0xD4 */ s8 pad_sub_x;             /* app: Bowser's right stick (C-stick), -72..72, up = positive */
/* 0xD5 */ s8 pad_sub_y;
/* 0xD6 */ u16 mg_next_no;           /* game: minigame number of a Minigame Pick of a 7NN game (mg_next = BOWSER_MG_BYNO) */
/* 0xD8 */ u8 mg_pages;              /* game: Minigame Pick pages the Minigames setting allows: bit 0 MP4, bit 1 MP7, bit 2 MP5, bit 3 MP6 */
/* 0xD9 */ u8 mg_filter;             /* game: the Minigames setting (MP7MG_FILTER_*) */
/* 0xDA */ u16 mp7_ok;               /* game: bit i = the i-th MP7 Bowser game (BowserMp7Games order) is on the disc */
} BowserModeWork; /* sizeof 0xDC */

SHARED_SYM extern BowserModeWork bowserModeWork;

/* gamework side (always in main.dol) */
s32 BowserModeIsActive(void);
s32 BowserModeBoardWanted(void);     /* board REL setup: Bowser Mode is (or is about to be) on */
void BowserModeWantedSet(s32 on);    /* Party Mode menu: Yes / No to Bowser Mode */
void BowserModeMenuIcon(void);         /* setup menus: Bowser Mode crest in the corner */
void BowserModeSaveWrite(u8 *dst);     /* saveload.c: board save / load hooks */
void BowserModeSaveRead(const u8 *src);
void BowserModeIntroExec(void);        /* board: Bowser's crash-in at game start */
void BowserModeResumePair(void);       /* board: after loading a save, wait for the app */
s32 BowserModeResumePendingTake(void);
#define BOWSER_SAVE_SIZE 0x200 /* the Bowser game's block, the last bytes of the save file: "BWSV" + mailbox (0xA0) + board state + sum */
s32 BowserModeCmdPoll(void);          /* returns BOWSER_CMD_* or NONE; consumes it */
SHARED_SYM extern u8 bowserCmdArg0;               /* arguments of the command CmdPoll just returned */
SHARED_SYM extern s16 bowserCmdArg1;
void BowserModeEventSet(s32 event, s32 arg);
void BowserModeBPAdd(s32 amount);
void BowserModeSync(void);             /* mirror hero state into the mailbox */
/* v17z105: Bowser's Enchanted Inferno (w01Dll) registers its island sinking for Bowser's
 * Sink Island (NULL when the board goes); the board moves Bowser's piece off a sinking island. */
void BowserModeSinkHookSet(void (*sink)(s32 island)); /* island 0-3: mark it, -1: sink the marked one */
void BowserModePieceRelocate(s32 space);
/* QA5, for the ported boards (w01Dll) */
void BowserModeSpaceOkHookSet(s32 (*ok)(s32 space)); /* 0 = nobody can stand there now (a sunk island); NULL when the board goes */
void BowserModeBoardRecheck(void);     /* the board just changed its spaces or ways: traps, toll, vendor and Bowser move off what is gone */
void BowserModePieceHide(s32 hide);    /* a board scene with its own Bowser: 1 before, 0 after (one Bowser on screen) */
void BowserModeStarTaken(void);        /* the board's own Bowser took a hero's Star: it goes in Bowser's vault */

/* Bowser's live controller. Call BowserModePadUpdate() once per frame while
 * you read it; bowserPadBtnDown holds buttons pressed since the last update. */
#define BOWSER_PAD_STALE 30            /* frames without news = released */
SHARED_SYM extern u16 bowserPadBtn;
SHARED_SYM extern u16 bowserPadBtnDown;
SHARED_SYM extern s8 bowserPadStkX;
SHARED_SYM extern s8 bowserPadStkY;
SHARED_SYM extern s8 bowserPadSubX; /* MP7 port: Bowser's right stick (BowserModePadUpdate) */
SHARED_SYM extern s8 bowserPadSubY;
SHARED_SYM extern u8 bowserPadTrigL; /* MP7 port: Bowser's analog triggers 0-255 */
SHARED_SYM extern u8 bowserPadTrigR;
void BowserModePadLive(s32 on);        /* ask the app to stream (or stop) */
void BowserModePadUpdate(void);
s32 BowserModePadPort(void);           /* Bowser's fixed GameCube port 0-3, or -1 */
s32 BowserModePadFresh(void);          /* 1 = the app's gamepad is streaming right now */
/* v17z40 (Kyle): 1 = Bowser has a controller (synced to the companion app,
 * or a controller in his fixed Dolphin port). While it is 1 the computer
 * never plays Bowser in a minigame, however long the controller sits idle. */
s32 BowserModePadSynced(void);
/* QA4: Bowser's seat (player 1) in a duel: MP4's m445-m449, and MP5's, MP6's and MP7's (game/bowser_duel.h) */
#define BOWSER_SEAT_NONE 0   /* not such a duel */
#define BOWSER_SEAT_PLAYER 1 /* a controller is synced */
#define BOWSER_SEAT_COM 2    /* Computer Bowser */
#define BOWSER_PORT_GONE 30  /* frames without a controller in Bowser's own port before the COM takes over */
void BowserModeDuelSeatSet(s32 on);
s32 BowserModeDuelSeat(void);
#define BOWSER_SYNC_STALE (3 * 60)     /* frames without the bridge's heartbeat = no app */
s32 BowserModeLendPort(s32 heroPort);  /* v17i: Bowser's port for a 1v1 game the game would play him in, or -1 */
void BowserModePortReturn(void);       /* v17i: give the lent port back */
s32 BowserModeMGLossGet(s32 player);   /* v17o resultDll: coins this hero loses to Bowser, 0 = none */
void BowserModeMGLossTake(void);       /* v17o resultDll: take them now (shown on the results screen) */
void BowserModeMGLossSet(s32 coins, s32 who); /* v17z41 minigame: coins each losing hero pays this time; who 0 Bowser won, 1 someone else */
void BowserHook_PadRead(void);         /* main loop: HuPadRead + Bowser's virtual pad */

/* v10 runtime hooks (src/game/board/bowser_mode_board.c) */
void BowserModeInstallHooks(void);
void BowserHook_CreateBoard(void);
void BowserHook_DestroyBoard(void);
void BowserHook_BoardStart(void);
void BowserHook_PostTurn(s32 player);
void BowserHook_MGSetup(void);
SHARED_SYM extern void *bowserBoardStatePtr;
SHARED_SYM extern s32 (*bowserMegaPassOrig)(s32 player, s32 space);
void BowserHook_PlayerTurn(s32 player);
void BowserHook_SpaceLand(s32 player, s32 space);
s32 BowserHook_MegaPass(s32 player, s32 space);
s32 BowserHook_WalkEvent(void);
void BowserHook_BowserSpace(s32 player, s32 space);
u32 BowserHook_RandEvent(u32 value);
u32 BowserHook_RandConfig(u32 value);
u32 BowserHook_RandGame(u32 value);
void BowserHook_BlockFound(void);
void BowserHook_StarCamWait(void);
s32 BowserHook_StarCoinsGet(s32 player);
void BowserHook_StarCoinsAdd(s32 player, s32 amount);
void BowserHook_SuitInit(s32 player);
s16 BowserHook_SuitRestoreModel(s32 data, s32 *mot, s32 link);
s32 BowserHook_BooStars(s32 player);
s32 BowserHook_TurnNext(void);
BOOL BowserHook_ComUseItemCheck(s32 player);
void BowserHook_Last5(void);
void *BowserHook_WipeCopyAlloc(s32 heap, size_t size, uintptr_t num);
void BowserHook_WipeCopyTex(void *dest, GXBool clear);
uintptr_t BowserModeInstMess(s32 page);

/* board side (src/game/board/bowser_mode_board.c) */
void BowserModeBoardReset(s32 board);
void BowserModeBoardCreate(void);
void BowserModeBattleReturn(void);       /* resultDll: after a Bowser Battle, before the board */
void BowserModeBoardDestroy(void);
void BowserModeTurnExec(void);         /* Bowser's turn, after hero 4 */
void BowserModeBoardSync(void);        /* refresh mailbox incl. star space */
void BowserModeHeroLand(s32 player, s32 space); /* traps + BP on hero landing */
void BowserModeSuitActivate(s32 player);       /* item.c: hero used Bowser Suit */
s32 BowserModeSuitWorn(s32 player);           /* roll.c: v17z57, dice block at the suit's height */
void BowserModeSuitHide(s32 hide);             /* space.c: v17z27, suits off during the shop, lottery, Boo */
void BowserModeBoardSaveExtra(u8 *dst);        /* gamework.c: save board statics */
void BowserModeBoardLoadExtra(const u8 *src);  /* gamework.c: load board statics */
s32 BowserModeMGSetup(void);           /* 4v1 minigame index, or -1 = normal roulette */
void BowserModeMGResult(s32 result);   /* 0 heroes won, 1 Bowser won, 2 no winner */
s32 BowserModeDuelPadMask(s32 vanilla); /* duels: pads that may move the text on */
s32 BowserModeDuelAuto(void); /* v17z39: duel text moves on by itself (COM hero) */

/* v17z96: Bowser himself in the story 1v1 games. The game keeps its own
 * opponent, hidden, and Bowser is drawn in his place (bowser_mode_board.c,
 * "Bowser himself in the story 1v1 games"). */
#define BOWSER_COVER_IDLE 0
#define BOWSER_COVER_WALK 1
#define BOWSER_COVER_RUN 2
#define BOWSER_COVER_JUMP 3  /* the spike jump: off the ground from frame 22 */
#define BOWSER_COVER_SWING 4 /* the spike hit */
#define BOWSER_COVER_DIG 5   /* both arms low in front */
#define BOWSER_COVER_DIVE 6
#define BOWSER_COVER_SET 7   /* both hands up by frame 24 */
#define BOWSER_COVER_CHEER 8 /* point won */
#define BOWSER_COVER_UPSET 9 /* point lost */
#define BOWSER_COVER_WIN 10  /* match won, with his laugh */
#define BOWSER_COVER_LOSE 11 /* match lost, with his grumble */
#define BOWSER_COVER_FLAT 12 /* the Suit's flatten: rears up 65-75, tips 85-105, flat at 117, up by 214 */
#define BOWSER_COVER_KIND_MAX 13
#define BOWSER_COVER_KEEP 0xFF /* this move of the game's changes nothing for him */
#define BOWSER_COVER_LOOP 1    /* flag: the move repeats */
#define BOWSER_COVER_HOLD 2    /* flag: he holds the start frame */
typedef struct BowserCoverMove {
    u8 kind;  /* BOWSER_COVER_* */
    u8 flag;  /* BOWSER_COVER_LOOP, BOWSER_COVER_HOLD */
    u8 start; /* first frame */
    u8 speed; /* tenths of normal speed, 0 = normal */
} BowserCoverMove;
s32 BowserModeDuelBowser(void); /* 1 while a Bowser battle's 1v1 game runs */
s32 BowserModeDuelCover(s16 rivalMdl, const BowserCoverMove *map, s32 num, float scale, float ofsY);
void BowserModeDuelCoverMove(s32 slot);   /* the opponent starts the game's move number slot */
void BowserModeDuelCoverFrame(float time); /* the game sets the frame of his move by hand */
s16 BowserModeDuelCoverModel(void);       /* Bowser's model in the duel, or -1 */
s32 BowserModeDuelCoverHold(s16 itemMdl); /* a model for his right hand; 0 = not taken, hook it as before */
void BowserModeResultStyle(void);      /* m440: normal results screen, not Battle */
s32 BowserModeStarPrice(void);         /* star.c: 20, or 30 under Star Tax */
void BowserModeStarBought(void);       /* star.c: a star was bought, tax ends */
s32 BowserModeStarTaxShow(void);       /* a board's own star sale: shows the tax if there is one, returns the price */
s32 BowserModeStarSpaceGet(void);      /* the Star's space, 0 = no Star on the board to buy */
void BowserModeStarMovedHookSet(void (*moved)(s32 slot)); /* a board with its own star order: called after Star Shuffle */
void BowserModeHeroPass(s32 player, s32 space); /* player.c: Thwomp toll */
s32 BowserModeBowserSpace(s32 player, s32 space); /* 1 = Gift replaced the event */
void BowserModeVaultKey(s32 player);   /* space.c: hidden block found */
s32 BowserModeBooVault(void);          /* boo.c: v17z90, stars Boo can steal back from Bowser (0 = none / mode off) */
s32 BowserModeBooVaultView(Vec *at);   /* boo.c: show Bowser in the crystal ball; his position */
void BowserModeBooVaultTake(void);     /* boo.c: Boo takes one star out of the vault */
void BowserModeBooVaultSteal(s32 player); /* QA6, the N64 boards' Boos: the same with the board camera on Bowser and
                                         * back; the caller gives the hero the Star */
s32 BowserModeMGTake(s32 which);       /* minigame start: 1 if it is ours */
void BowserModeText(char *dst, const char *src, s32 size); /* QA8: ASCII to the font's own codes; dst must outlive the window */

/* v16: Bowser in the minigames (src/game/board/bowser_mode_board.c) */
s32 BowserModeInstGame(void);          /* v17z95 instDll: 1 = a Bowser Mode round game is about to start */
uintptr_t BowserModeInstMess(s32 page);      /* v17z95 instDll: Bowser Mode's text for a how-to-play page, 0 = the game's own */
s32 BowserModeMGStyle(void);           /* minigame code: BOWSER_STYLE_* of the game now running */
s32 BowserModeMGPlan(s32 i, s32 fallback); /* minigame code: Bowser's answer i, or fallback */
void BowserModeMGReturn(void);         /* resultDll: score a hazard game (heroes standing) */
s32 BowserModeLive(s32 slot, s32 fallback); /* hazard game: Bowser's live control slot, or fallback */
void BowserModeLiveInfo(s32 i, s32 value);
s32 BowserModeMp7Take(s32 mgNo);     /* MP7 port, minigame code: 1 when this MP7 game is Bowser Mode's round game
                                        * (takes the round like BowserModeMGTake(BOWSER_MG_HAZARD)) */
s32 BowserModeMp7On(s32 mgNo);       /* MP7 port: 1 while MP7 game mgNo runs as Bowser Mode's round game */
void BowserModeMp7Result(const u8 *gwPlayer7); /* MP7 port: the game's MP7 GwPlayer (+0x32 = 10 for a hero who beat it) */
void BowserModeHeroOut(s32 player);    /* v17z10 minigame code: a hero is out (first one pays Loser's Penalty) */  /* hazard game: status byte i (0-3) for the app */
void BowserModeDoomReturn(void);       /* resultDll: after a Bowser space minigame */

#endif
