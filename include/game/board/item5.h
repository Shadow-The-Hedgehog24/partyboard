#ifndef _BOARD_ITEM5_H
#define _BOARD_ITEM5_H
#include "dolphin.h"
/* Mario Party 5 capsules as Items rule 5 (Kyle 2026-12-16). The capsules run on the MP7 orb engine (orb.c,
 * orbmp7.c, orbuse.c: MP7's orbs are MP5's capsules grown up), in MP5 mode: Item5On(). A capsule is kept in
 * GWPlayer.items[] as ORB_ITEM(MP5 capsule number), so the orb ring, the throw picker, the throw scene and the
 * thrown-capsule list (OrbMasu*) all work unchanged; everything MP5 does differently is here (item5*.c):
 *   - MP5's capsule table (capsule.c capsuleTbl, capmain.c capsuleData): name, cost, class A-E, colour
 *   - use: the picker covers your own space (= use it yourself) and blue/red spaces up to 10 ahead (MP5
 *     CapsuleMasuListGet); a thrown capsule stays on its space for the rest of the game and goes off on
 *     whoever lands there (MBMasuWalkEndExec); Bob-omb and Koopa Bank also go off on whoever passes
 *   - the Capsule Machine (capmachine.c): under Item Style Capsule Machine the shops hand out a free capsule
 *     to whoever passes, drawn by MBCapsuleNextGet (game part x rank x class)
 *   - every capsule's effect (capmain.c MBCapsule*Exec), rules 1:1, words from MP5's English text
 * Models and pictures: data/mp5cap.bin (DATADIR_MP5CAP), made on the Deck from Kyle's MP5 disc by
 * mp5-port/tools/make_mp5cap.py: files 0-77 = MP5 data/capsule.bin as it is, then board.bin's capsule
 * pictures and Capsule Machine, then capsulechar0-4 (the capsule characters). Nothing of MP5 is shipped. */

/* MP5 capsule numbers (capsule.h) */
#define ITEM5_KINOKO 0     /* Mushroom */
#define ITEM5_SKINOKO 1    /* Super Mushroom */
#define ITEM5_NKINOKO 2    /* Cursed Mushroom */
#define ITEM5_DOKAN 3      /* Warp Pipe */
#define ITEM5_JANGO 4      /* Klepto */
#define ITEM5_BOBLE 5      /* Bubble */
#define ITEM5_HANACHAN 6   /* Wiggler */
#define ITEM5_HAMMERBRO 10 /* Hammer Bro */
#define ITEM5_COINBLOCK 11 /* Coin Block */
#define ITEM5_TOGEZO 12    /* Spiny */
#define ITEM5_PATAPATA 13  /* Paratroopa */
#define ITEM5_KILLER 14    /* Bullet Bill */
#define ITEM5_KURIBO 15    /* Goomba */
#define ITEM5_BOMHEI 16    /* Bob-omb */
#define ITEM5_BANK 17      /* Koopa Bank */
#define ITEM5_KAMEKKU 20   /* Kamek */
#define ITEM5_THROWMAN 21  /* Mr. Blizzard */
#define ITEM5_PAKKUN 22    /* Piranha Plant */
#define ITEM5_KOKAMEKKU 23 /* Magikoopa */
#define ITEM5_UKKI 24      /* Ukiki */
#define ITEM5_JUGEM 25     /* Lakitu */
#define ITEM5_TUMUJIKUN 30 /* Tweester */
#define ITEM5_DUEL 31      /* Duel */
#define ITEM5_WANWAN 32    /* Chain Chomp */
#define ITEM5_HONE 33      /* Bone */
#define ITEM5_KOOPA 34     /* Bowser */
#define ITEM5_CHANCE 35    /* Chance */
#define ITEM5_MIRACLE 36   /* Miracle */
#define ITEM5_DONKEY 37    /* Donkey Kong (board only) */
#define ITEM5_VS 38        /* VS (board only) */
#define ITEM5_MAX 39

#define ITEM5_COLOR_GREEN 0
#define ITEM5_COLOR_YELLOW 1
#define ITEM5_COLOR_RED 2
#define ITEM5_COLOR_BLUE 3

/* data/mp5cap.bin files (make_mp5cap.py) */
#define ITEM5_DATA_FILE "data/mp5cap.bin"
#define ITEM5_FILE_SHELL 28          /* capsule.bin capsuleGreen..capsuleBlue (+ colour), 32 = Bowser's */
#define ITEM5_FILE_SHELL_KOOPA 32
#define ITEM5_FILE_STATUS 78         /* board.bin 54 statusCapsule: one bank per colour */
#define ITEM5_FILE_MASU 79           /* board.bin 40 masuCapsule: the capsule space patterns */
#define ITEM5_FILE_MACHINE 80        /* board.bin 33 capMachine, 34 its mouth, 35 the stirrer */
#define ITEM5_FILE_CHAR0 83          /* capsulechar0 (29 files), then char1 37, char2 20, char3 19, char4 39 */
#define ITEM5_FILE_WHEEL_BORDER 227  /* board.bin 83, 85-87: the player roulette wheel (make_mp5cap.py from 12-22) */
#define ITEM5_FILE_WHEEL_SEG 228
#define ITEM5_FILE_WHEEL_SHADOW 229
#define ITEM5_FILE_WHEEL_CURSOR 230
#define ITEM5_FILE_NUM 231
#define ITEM5_FILE_CHAR(n, f) (ITEM5_FILE_CHAR0 + ((n) > 0 ? 29 : 0) + ((n) > 1 ? 37 : 0) + ((n) > 2 ? 20 : 0) \
    + ((n) > 3 ? 19 : 0) + (f))

/* the orb engine's file numbers at and above this one are mp5cap.bin's (OrbDataNum) */
#define ITEM5_ORB_FILE_BASE 0x1000

#define ITEM5_NOINS ((u32)-1) /* Item5Say: no insert */

typedef struct {
    s8 sel;      /* capsule.bin model of what is inside (-1 = none) */
    s8 color;    /* ITEM5_COLOR_* */
    s8 cost;     /* coins it costs to use (-1 = can't be used) */
    char cls;    /* 'A'-'E': how often the Capsule Machine hands it out ('Z' never) */
    s8 partyOnly; /* listFlag: only in a party */
    s8 masuF;    /* goes off on whoever passes the space too */
    char *name;  /* MP5's capsule name */
    char *desc;  /* MP5's description */
} ITEM5DATA;

BOOL Item5On(void); /* this party plays with MP5 capsules */
const ITEM5DATA *Item5DataGet(s32 capsule); /* NULL for an empty number */
s32 Item5DataNum(s32 file);                 /* DATA_MAKE_NUM in data/mp5cap.bin */
void Item5BoardDataOpen(void);
s32 Item5ModelFile(s32 capsule); /* for the orb engine: ITEM5_ORB_FILE_BASE + file, or -1 */
s32 Item5ShellFile(s32 capsule);
s32 Item5IconBank(s32 capsule); /* bank of ITEM5_FILE_STATUS: the capsule's colour */

/* MBCapsuleNextGet: a capsule for a player of this rank (0-3), or any (rank < 0) */
s32 Item5NextGet(s32 rank);
s32 Item5ForPlayer(s32 player); /* Item5NextGet(the player's rank) */

/* the orb engine's entry points in MP5 mode */
BOOL Item5UseExec(s32 player, s32 capsule); /* the capsule left the inventory; FALSE = put back */
BOOL Item5LandExec(s32 player, s32 space);  /* TRUE = the space's own event is done */
void Item5WalkExec(s32 player, s32 space);  /* passing a space */
s32 Item5ComUseGet(s32 player);             /* capsule item a CPU uses at the Dice Block, -1 = none */
/* the Capsule Machine (a shop under Item Style Capsule Machine). shopModel: the board's shop building it stands in
   for and its scale, -1 on the picture boards */
BOOL Item5MachineExec(s32 player, s16 shopModel, float scale);
s32 Item5UseDiceNum(s32 item);              /* Mushroom 2, Super 3, Cursed 1 Dice Block (roll.c) */
BOOL Item5UseDiceSlow(s32 item);

/* shared by item5*.c */
s32 Item5BankGet(void);              /* Koopa Bank coins (GwSystem.bankCoin) */
void Item5BankSet(s32 coins);
s32 Item5SaiModeGet(s32 player);     /* next roll: 0 normal, 1 Mushroom, 2 Super, 3 Cursed, 4 Bullet Bill */
void Item5SaiModeSet(s32 player, s32 mode);
s32 Item5RollDice(s32 player, s32 *max); /* roll.c: Dice Blocks for this roll (0 = MP4 decides), consumes the mode */
void Item5Say(const char *text, u32 insert0, u32 insert1); /* ASCII; inserts = MP4 name messages, text pointers or ITEM5_NOINS */
void Item5SayNum(const char *a, s32 num, const char *b);
s32 Item5Choice(const char *text, const s32 *names, s32 nameNum, s32 comChoice, s32 player);
void Item5GotSay(s32 capsule);
void Item5CoinsMove(s32 from, s32 to, s32 coins); /* to -1 = the coins are gone; from -1 = out of nowhere */
void Item5MiracleCheck(s32 player);               /* three Miracle Capsules held */
s32 Item5ComPosGet(s32 player, s32 capsule);      /* item5com.c: the CPU's space (its own = use it) */
s32 Item5ComValue(s32 player, s32 capsule);       /* how much a CPU wants it (shops) */
s32 Item5StockGet(s32 player, s32 *out, s32 max); /* different capsules for a shop list */

/* item5scene.c: MP5's roulette wheel (the picked player) and the Capsule Machine's scene around the draw */
s32 Item5WheelExec(s32 player);
BOOL Item5MachineOpen(s32 player, s16 shopModel, float scale); /* FALSE = no machine here, leave the other two out */
void Item5MachineBallGive(s32 player, s32 capsule);
void Item5MachineClose(s32 player, BOOL walkF);

/* item5use.c: MBCapsuleExec: the capsule's own scene for 'player' (used, landed on or passed) */
BOOL Item5Exec(s32 player, s32 capsule, BOOL passing); /* FALSE = the player was moved */
void Item5ExecSpaceSet(s32 space);   /* the space the capsule is on (-1 = used on oneself) */
BOOL Item5DuelResult(s32 player, s32 rival, s32 winner); /* battle.c: back from a Duel Capsule duel; TRUE = the turn goes on */
void Orb7PosMp5Set(BOOL on);         /* orbmp7.c: the picker in MP5 mode (own space + 10 ahead) */

#endif
