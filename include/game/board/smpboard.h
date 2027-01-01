#ifndef _BOARD_SMPBOARD_H
#define _BOARD_SMPBOARD_H
#include "version.h"

/* The four Super Mario Party boards (GW_BOARD_CUSTOM 41-44, data/w91.bin - w94.bin). Same plan as the Mario Party 5
 * boards: the MP4 board engine runs them (rules, items, guests and Bowser Mode keep working) and Super Mario Party's
 * own board rules sit on top, written from the game's code (smp-extract/out/boards/<board>/events.md has every value
 * with its address).
 *
 * Board program: dll/w01smpdll.rel (W01_PART 8), files src/REL/w01Dll/smp*.c:
 *   smpboards.c  shared part: space table, icons, texts, the rules all four boards share
 *   smpparts.c   moving parts, camera clips, signs;  smpactor.c   characters;  smpstandin.c   items and allies
 *   smpwhomp.c   Whomp's Domino Ruins (Map11, 4-player Party Mode)
 *   smppowder.c  King Bob-omb's Powderkeg Mine (Map21)
 *   smpmega.c    Megafruit Paradise (Map31)
 *   smptower.c   Kamek's Tantalizing Tower (Map41)
 * Data: smp-boards/tools/make_w9n.py */

#include "dolphin.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/board/mp6hook.h" /* the hooks in the shared files */
#include "game/board/space.h"
#include "game/board/smpsnd_id.h" /* smp-boards/tools/mk_smpsnd.py */
#include "game/hsfformat.h"

/* gamework_data.h gets these (smp-boards/MERGE-MANIFEST.md); here until then */
#ifndef GW_BOARD_CUSTOM_SMP_FIRST
#define GW_BOARD_CUSTOM_SMP_FIRST 41
#define GW_BOARD_CUSTOM_WHOMPRUINS 41    /* Whomp's Domino Ruins (Super Mario Party Map11), data/w91.bin */
#define GW_BOARD_CUSTOM_POWDERKEG 42     /* King Bob-omb's Powderkeg Mine (Map21), data/w92.bin */
#define GW_BOARD_CUSTOM_MEGAFRUIT 43     /* Megafruit Paradise (Map31), data/w93.bin */
#define GW_BOARD_CUSTOM_TANTALIZING 44   /* Kamek's Tantalizing Tower (Map41), data/w94.bin */
#define GW_BOARD_CUSTOM_SMP_LAST 44
#define GWBoardCustomIsSMP() (GWBoardCustomGet() >= GW_BOARD_CUSTOM_SMP_FIRST && GWBoardCustomGet() <= GW_BOARD_CUSTOM_SMP_LAST)
#define GWBoardCustomSmpIndex() (GWBoardCustomGet() - GW_BOARD_CUSTOM_SMP_FIRST)
#endif

#define W9_SPACES 0
#define W9_SMPTBL 2
#define W9_ICONS 3
#define W9_FILE0 100
#define W9_FILE(k) DATA_MAKE_NUM(DATADIR_W01, W9_FILE0 + (k))

/* the game's space types (smp-extract/out/decomp/boards/_attr.txt) */
#define SMP_SP_DONT_ENTRY 0x02
#define SMP_SP_ITEM 0x08
#define SMP_SP_VS 0x0C        /* JOYCON */
#define SMP_SP_BADLUCK 0x0D   /* HAPPENING */
#define SMP_SP_LUCKY 0x0F
#define SMP_SP_LUCKY_2 0x10
#define SMP_SP_BATTAN 0x15
#define SMP_SP_EVENT1 0x17    /* HATENA_1 */
#define SMP_SP_EVENT2 0x18
#define SMP_SP_EVENT3 0x19
#define SMP_SP_EVENT4 0x1A
#define SMP_SP_TURNOUT 0x1E   /* TURNOUT_SWITCH: the board decides the way */
#define SMP_SP_PRESENT 0x20   /* PRESENT_BOX */
#define SMP_SP_ICECREAM 0x22  /* ICECREAM_SHOP */
#define SMP_SP_START 0x29
#define SMP_SP_BLUE 0x2A
#define SMP_SP_RED 0x2B
#define SMP_SP_ALLY 0x2C      /* SUPPORT */
#define SMP_SP_SHOP_A 0x2D
#define SMP_SP_SHOP_B 0x2E
#define SMP_SP_SHOP_C 0x2F
#define SMP_SP_SHOP_SHADY 0x30 /* HARD_SHOP */
#define SMP_SP_LAKITU 0x32    /* JUGEMU */
#define SMP_SP_PARATROOPA 0x34 /* PATAPATA */
#define SMP_SP_BOMB 0x4E      /* NPC_BOMBHEI */
#define SMP_SP_STAR 0x53

/* MP4 space types of the kinds MP4 has no type for (make_w9n.py TYPES); never drawn by space.c (SMP_SPACE_OWNDRAW) */
#define SMP_MP4TYPE_ITEM 12
#define SMP_MP4TYPE_ALLY 16
#define SMP_MP4TYPE_LUCKY 17
#define SMP_MP4TYPE_BADLUCK 19
#define SMP_SPACE_OWNDRAW 0x8000

enum {
    SMP_ICON_BLUE, SMP_ICON_RED, SMP_ICON_ITEM, SMP_ICON_LUCKY, SMP_ICON_VS, SMP_ICON_EVENT, SMP_ICON_ALLY,
    SMP_ICON_START, SMP_ICON_BADLUCK, SMP_ICON_BADLUCK2, SMP_ICON_STAR, SMP_ICON_MAX
};

#define SMP_SPACE_MAX 256

typedef struct {
    u16 node; /* the game's space number */
    u8 type;  /* SMP_SP_* */
    u8 pad;
    s16 aux;  /* the game's ground attribute */
    s16 aux2;
} SmpSpaceInfo;

/* GWSystem.board_data (32 bytes, saved with the game, 0 in a new one) */
#define SMP_SAVE_FLAGS (GWSystem.board_data[0])
#define SMP_SAVE_CHEST (GWSystem.board_data[1])     /* chest contents: order 0-5, + 1 (0 = not drawn yet) */
#define SMP_SAVE_STARLAST (GWSystem.board_data[2])  /* the star slot before this one, + 1 */
#define SMP_SAVE_ALLY(player, i) (GWSystem.board_data[8 + (player) * 4 + (i)]) /* ally character + 1, 0 = none */
#define SMP_ALLY_MAX 4
#define SMP_BLOCK_MAX 3
#define SMP_SAVE_BLOCK(i) (GWSystem.board_data[3 + (i)])     /* the hidden blocks: MP4 space ids, 0 = none */
#define SMP_SAVE_BLOCKSTAR (GWSystem.board_data[6])          /* bit per player: had a Star from a hidden block */
#define SMP_SAVE_BLOCKTURN (GWSystem.board_data[7])          /* bit 0: the blocks have been placed (turn 2), bit 1: the game has begun */
/* board_data[24-31]: GWSmpStat (gamework_data.h), counted for the bonus Stars */
#define SMP_FLAG_STARX2 0x01   /* Kamek doubled the star price */
#define SMP_FLAG_BOARD(n) (0x02 << (n)) /* the board's own flags, n = 0-6 */

/* w01Dll main.c calls these for GWBoardCustomIsSMP() */
void SmpBoardsCreate(void);
void SmpBoardsDestroy(void);

/* ---- shared part (smpboards.c) ---- */
s32 SmpSpaceNum(void);
SmpSpaceInfo *SmpSpaceInfoGet(s32 space);  /* 1-based MP4 space id, NULL if out of range */
s32 SmpSpaceId(s32 node);                  /* the game's space number -> MP4 space id, 0 = none */
void SmpLinkForce(s32 space, s32 next);    /* the only way on from this space until SmpLinkRestore */
void SmpLinkRestore(void);
void SmpMoveEnd(s32 player, s32 space);    /* from a walk hook: the move is over on this space, which does nothing */

BOOL SmpSecondHalf(void);                  /* turns / 2 < current turn */
BOOL SmpLastThree(void);                   /* current turn >= turns - 2 */
BOOL SmpLastTurn(void);
s32 SmpStarPrice(void);
s32 SmpStarBuy(s32 player, const Vec *from); /* a star space with a scene of its own: words, question, coins, the Stars given; how many */

void SmpSay(const char *text);
void SmpTitle(const char *text);           /* the game's headline over an event: a second, then it goes */
void SmpTitleShow(const char *text);       /* the same, stays until BoardWinKill */
void SmpSayName(const char *text, s32 player); /* "%s" in the text */
s32 SmpPickRandom(const u8 *weight, s32 num);  /* 0 .. num - 1 by weight, -1 = all 0 */
void SmpSayNum(const char *text, s32 num); /* "%d" in the text */
s32 SmpAsk(const char *text, const char *const *choice, s32 num, s32 comChoice); /* -1 = backed out */
s32 SmpRivalPick(s32 player, const char *text, s32 comChoice, u32 mask);
void SmpPlayerStop(s32 player);
void SmpWipe(s32 mode, s32 shade);         /* WIPE_MODE_IN / _OUT, a third of a second; shade 0 black - 255 white */
s32 SmpFX(s32 id, s32 mp4);                /* the game's own sound SMPSE_*, else MP4's (-1 = none); for HuAudFXStop */
void SmpMusEvent(s32 stream, s32 seq);     /* an event's own song SMPMUS_*, else MP4's sequence; the board's song waits */
void SmpMusEventEnd(void);
s32 SmpCoins(s32 player, s32 coins);       /* + or -, never below 0; the coins really moved */
void SmpCoinsShow(s32 player, s32 coins);  /* the same with MP4's coin number and win / lose move */
void SmpLuckyExec(s32 player);
void SmpBadLuckExec(s32 player);
void SmpParatroopaExec(s32 player);
void SmpLakituExec(s32 player);

/* ---- items and allies: STAND-INS (smpstandin.c), the real system replaces that file ---- */
BOOL SmpItemGive(s32 player);              /* one item, FALSE = no room or no items in this party */
void SmpItemSpaceExec(s32 player);
void SmpShopExec(s32 player);
void SmpShopSpecialExec(s32 player);       /* the ice-cream shop's goods, 5 coins and more */
BOOL SmpShopForcedOpen(s32 player);        /* the Shady Shop: is there something to sell to this player? */
void SmpShopForcedExec(s32 player, s32 coins); /* one of its goods for this many coins, no way out */
s32 SmpAllyCount(s32 player);
void SmpAllyExec(s32 player);              /* the Ally Space */
s32 SmpAllyRollGet(s32 player);            /* what they add to a roll */
void SmpAllyMove(s32 from, s32 to);
/* the mine's Bob-omb forces his way in: a die of 0 0 0 -1 -1 -1 for the owner's next three turns, then he blows up */
s32 SmpAllyBombNum(void);                  /* how many of them all players have together */
void SmpAllyBombJoin(s32 player);
s32 SmpAllyBombTurn(s32 player);           /* at the end of the owner's move: how many blow up now (they are gone) */

/* ---- moving parts (smpparts.c) ---- */
#define SMP_CLIP_NODEMAX 32
typedef struct {            /* a clip of the game's own bones (.fskb -> 'SANM', switch-mp-tools/hsf/fmdl.py motion()) */
    s16 mdl;
    u8 *data;
    HSFOBJECT *obj[SMP_CLIP_NODEMAX];
    s32 nodeNum;
    s32 keyNum;
    s32 frames;
    s32 step;
    s32 loop;               /* starts again at the end */
    float time;             /* frame, 60 a second */
    BOOL on;
} SmpClip;

s16 SmpModelCreate(s32 file, const s32 *motFile, s32 motNum); /* W9_FILE(file); clip k (from 1) = motFile[k - 1] */
void SmpModelKill(s16 *mdl);
HSFOBJECT *SmpNodeGet(s16 mdl, const char *name);
void SmpNodeShow(s16 mdl, const char *name, BOOL on);
BOOL SmpClipOpen(SmpClip *clip, s16 mdl, s32 file);
void SmpClipClose(SmpClip *clip);
void SmpClipKey(SmpClip *clip, const char *node, float time, Vec *pos, Vec *rot); /* place and turn of a node of the clip */
void SmpClipPoseSet(SmpClip *clip, float time);
void SmpClipPlay(SmpClip *clip);    /* from the first frame, moved by SmpPartsUpdate's caller with SmpClipStep */
void SmpClipStep(SmpClip *clip);
void SmpCamPlay(s32 file);          /* a camera clip (.fsnb -> 'SCAM') takes the board camera over */
BOOL SmpCamDone(void);
void SmpCamStop(void);
void SmpCamView(const Vec *at, float px, float py, float pz, float lx, float ly, float lz, s32 frames); /* a row of bds001_camera.csv, metres */
void SmpCamViewEnd(s32 player, BOOL atOnce);
s16 SmpStaticCreate(s32 file);      /* a model that stands where it was made */
void SmpRivalsShow(s32 player, BOOL on);
void SmpPlayerView(s32 player, s32 frames); /* the game's STOPEVENT camera */
void SmpPlayerGlide(s32 player, const Vec *from, const Vec *to, float high, s32 frames); /* a jump: high = above the straight line */
void SmpPuffCreate(void);           /* smoke, fire, sparks */
void SmpPuffKill(void);
void SmpPuffAdd(const Vec *pos, const Vec *vel, float fall, float size, float grow, s32 time, GXColor color);
void SmpPuffBurst(const Vec *pos, s32 num, float speed, float size, float grow, s32 time, GXColor color);

/* ---- characters (smpactor.c): the game's own models with its own clips; -1 = none ---- */
#define SMP_ACTOR_MAX 12
s32 SmpActorCreate(s32 file, float x, float y, float z, float rotY, float scale); /* model = file, moves = file + 1; plays clip 0 */
void SmpActorKill(s32 id);
void SmpActorKillAll(void);
void SmpActorUpdateAll(void);                   /* once a frame */
void SmpActorPlay(s32 id, s32 clip);            /* as the clip asks: loop, or once and stand on its last frame */
void SmpActorPlayThen(s32 id, s32 clip, s32 next);
void SmpActorTimeSet(s32 id, float time);
float SmpActorTimeGet(s32 id);
void SmpActorSpeedSet(s32 id, float speed);
s32 SmpActorClipGet(s32 id);
BOOL SmpActorDone(s32 id);                      /* a once clip is over */
void SmpActorWait(s32 id, float time);          /* sleeps until the clip has reached time (or is over) */
void SmpActorShow(s32 id, BOOL on);
void SmpActorAlpha(s32 id, s32 alpha);
void SmpActorPos(s32 id, float x, float y, float z);
void SmpActorPosV(s32 id, const Vec *pos);
void SmpActorPosGet(s32 id, Vec *pos);
void SmpActorRotY(s32 id, float rot);
void SmpActorFace(s32 id, const Vec *at);
void SmpActorScale(s32 id, float scale);
s16 SmpActorModel(s32 id);                      /* board model */

/* somebody who is only there for the player who stops: a sign floats on the place, he comes when it goes (b2c90) */
#define SMP_NPC_MAX 6
void SmpNpcSignAt(s32 stopNode, const Vec *pos);  /* his sign floats here, not on the sign's node */
void SmpNpcSignOff(s32 stopNode);                 /* no sign and nobody any more */
void SmpNpcCallAt(s32 actor, const Vec *pos, float face); /* somebody without a stop of his own */
void SmpNpcAdd(s32 stopNode, s32 objNode, s32 signNode, s32 actor, s16 signMdl); /* an actor may stand at several places */
void SmpNpcCall(s32 stopNode);
void SmpNpcLeave(void);
void SmpNpcTalk(BOOL on);           /* the one who is there: clip 1 while a text is up, else clip 0 */
s32 SmpNpcActor(void);              /* the one who is there, -1 = nobody */
void SmpNpcHomeGet(Vec *pos);       /* his place */
float SmpNpcFaceGet(void);
void SmpNpcCarry(Vec *player);      /* the one who is there flies above this place */
void SmpNpcStep(void);
void SmpNpcKill(void);

/* one board's own part */
typedef struct {
    const char *name;
    void (*create)(void);
    void (*destroy)(void);
    s32 (*walk)(s32 player, s32 space, SmpSpaceInfo *info);  /* on every step; not 0 = the step is used up */
    BOOL (*event)(s32 player, s32 space, SmpSpaceInfo *info); /* landing on an Event Space */
    const char *(*intro)(s16 focusMdl); /* what is said about the board at the start of a game; returns the last text */
    void (*moved)(s32 player);          /* the move is over, before what the space does; may be NULL */
    void (*landed)(s32 player);         /* after what the space did, and before a move; may be NULL */
    u32 firstStars;                     /* bit per star place: the first Star is only here; 0 = anywhere */
    BOOL (*expert)(const char *name, s32 how); /* the last three turns' guest: how sure he is, 0 - 2; FALSE = Lakitu comes */
    const char *welcome;                /* the first line of the opening, NULL = the first board's */
    void (*start)(s32 player);          /* a move begins, the first way is not picked yet; may be NULL */
    s32 (*price)(void);                 /* coins for a Star, NULL = 10, 20 after Kamek's spell */
    void (*star)(s32 player);           /* reaching the Star is a scene of the board's own (it never moves); may be NULL */
    BOOL tower;                         /* Kamek's Tantalizing Tower: 6 / 10 coins on blue and red, a Star more at once, its own lists */
} SmpBoardDef;

SHARED_SYM extern s32 smpLakitu; /* a board with a Lakitu: his actor (smpboards.c) */
SHARED_SYM extern const SmpBoardDef smpWhompDef;  /* smpwhomp.c */
SHARED_SYM extern const SmpBoardDef smpPowderDef; /* smppowder.c */
SHARED_SYM extern const SmpBoardDef smpMegaDef;   /* smpmega.c */
SHARED_SYM extern const SmpBoardDef smpTowerDef;  /* smptower.c */

#endif
