/* Mario Party 3 Duel Mode (dll/mp3dueldll.rel). Ported from MP3's duel engine (overlay 0x81) and its six duel
 * maps (overlays 0x5B-0x60 "duel01".."duel06"); research notes: mp3-port/duel/notes/RESEARCH.md.
 * main.dol keeps the whole duel (Mp3DuelWork, include/mp3/mp3duel.h) so this program can leave for a Mini-Game. */
#ifndef DUEL_H
#define DUEL_H

#include "dolphin.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/disp.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "game/hsfex.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"
#include "ext_math.h"
#include "string.h"
#include "mp3/mp3duel.h"

/* ---- data/mp3duel.bin (tools: mp3-port/duel/tools/make_mp3duel.py) ---- */
#define MP3D_FILE(n) DATA_MAKE_NUM(DATADIR_MP3DUEL, (n))
#define MP3D_FILE_PIC(b) MP3D_FILE(0 + (b))
#define MP3D_FILE_SPACE(b) MP3D_FILE(6 + (b))
#define MP3D_FILE_ICON MP3D_FILE(12)
#define MP3D_FILE_PARTNER(p) MP3D_FILE(13 + (p))
#define MP3D_FILE_PMOT(p, k) MP3D_FILE(25 + (p) * 4 + (k))
#define MP3D_FILE_PATK(p, k) MP3D_FILE(((k) < 2) ? (73 + (p) * 2 + (k)) : (97 + (k) - 2))
#define MP3D_FILE_OBJ(n) MP3D_FILE(99 + (n))

/* board objects (make_mp3duel.py OBJ, in this order) */
#define MP3D_OBJ_GATE 0                 /* Gate Guy (ovl 0x81 model 0x2D), its motion = opening */
#define MP3D_OBJ_BELL 1                 /* Belltop (model 0x34) */
#define MP3D_OBJ_BELL_IDLE(k) (2 + (k)) /* standing, the count dial at k (0-5), wind-up key at 3 degrees a frame */
#define MP3D_OBJ_BELL_HIT(k) (7 + (k))  /* hit at k (1-5): motion 0x121, then the dial turns to k - 1 */
#define MP3D_OBJ_BELL_RING(k) (12 + (k)) /* ringing at k (1-4): motion 0x11D */
#define MP3D_OBJ_BELL_LAST 17           /* the last ring: motion 0x11E */
#define MP3D_OBJ_ARROW 18               /* Arrowhead: the arrow sign (model 0x2E), its motion = the flip */
#define MP3D_OBJ_PIPE(k) (19 + (k))    /* Pipesqueak: pipe k (models 0x40-0x43) */
#define MP3D_OBJ_WHIRL 23              /* Blowhard: the whirlwind (model 0x2F), its motion = one turn (loop) */
#define MP3D_OBJ_BELT_EVEN 24          /* Mr. Mover: the conveyor belt on even turns (model 0x31, 0x13/0x152) */
#define MP3D_OBJ_BELT_ODD 25           /* ... on odd turns (model 0x30, 0x13/0x151) */
#define MP3D_OBJ_LEVER 26              /* Backtrack: a lever (0x13/0x153), static mesh */
#define MP3D_OBJ_LEVER_VANM 27         /* its pull: MP3 vertex animation 0x154 baked ('VANM', back.c) */

/* the partner roulette booths and the Game Guy games (tools/duelpolish.py FILES, in this order) */
#define MP3D_FILE_BOOTH(p) MP3D_FILE(127 + (p)) /* the player's booth (models 0x32 / 0x33), its motion = opening */
#define MP3D_FILE_PUFF MP3D_FILE(129)           /* smoke and stars (model 0x35) */
#define MP3D_FILE_PUFF_GO MP3D_FILE(130)        /* a partner leaves (model 0x4E) */
#define MP3D_FILE_ROUL_FRAME MP3D_FILE(131)     /* banks: blue, red */
#define MP3D_FILE_ROUL_NAME MP3D_FILE(132)      /* banks: blue, red */
#define MP3D_FILE_ROUL_FACE MP3D_FILE(133)      /* banks: the twelve partners */
#define MP3D_FILE_GG MP3D_FILE(134)             /* Game Guy */
#define MP3D_FILE_GG_MOT(k) MP3D_FILE(135 + (k)) /* GGM_* */
#define GGM_IDLE 0
#define GGM_65 1
#define GGM_66 2
#define GGM_67 3
#define GGM_68 4
#define GGM_69 5
#define GGM_6A 6
#define GGM_6B 7
#define GGM_6C 8
#define GGM_6D 9
#define GGM_6E 10
#define GGM_6F 11
#define GGM_70 12
#define GGM_71 13
#define GGM_73 14
#define GGM_74 15
#define GGM_NUM 16
#define MP3D_FILE_SHADOW MP3D_FILE(151)
#define MP3D_FILE_GG_COIN MP3D_FILE(152)        /* banks: coin, x */
#define MP3D_FILE_GG_DIGIT MP3D_FILE(153)
#define MP3D_FILE_GG_HAND MP3D_FILE(154)        /* banks: MP3 character order */
#define MP3D_FILE_GR_BG MP3D_FILE(155)          /* Game Guy's Roulette */
#define MP3D_FILE_GR_LIGHT MP3D_FILE(156)
#define MP3D_FILE_GR_TABLE MP3D_FILE(157)
#define MP3D_FILE_GR_ICON MP3D_FILE(158)
#define MP3D_FILE_GR_WHEEL MP3D_FILE(159)
#define MP3D_FILE_GR_FIELD(k) MP3D_FILE(160 + (k)) /* lit fields: Koopa Bob-omb Goomba Boo Toad Game Guy */
#define MP3D_FILE_GR_SHELL MP3D_FILE(166)
#define MP3D_FILE_GR_SHELL_SHADOW MP3D_FILE(167)
#define MP3D_FILE_GR_FLOOR MP3D_FILE(168)
#define MP3D_FILE_CHIP(c) MP3D_FILE(169 + (c))  /* the players' chips, MP3 character order */
#define MP3D_FILE_GL_BG MP3D_FILE(177)          /* Game Guy's Lucky 7 */
#define MP3D_FILE_GL_LIGHT MP3D_FILE(178)
#define MP3D_FILE_GL_NUM MP3D_FILE(179)
#define MP3D_FILE_GL_DICE MP3D_FILE(180)
#define MP3D_FILE_GL_ROLL(n) MP3D_FILE(180 + (n)) /* 1-6 */
#define MP3D_FILE_GL_DIZZY MP3D_FILE(187)
#define MP3D_FILE_GM_BG MP3D_FILE(188)          /* Game Guy's Magic Boxes */
#define MP3D_FILE_GM_FRAME MP3D_FILE(189)
#define MP3D_FILE_GM_LIGHT MP3D_FILE(190)
#define MP3D_FILE_GM_TABLE MP3D_FILE(191)
#define MP3D_FILE_GM_CURTAIN MP3D_FILE(192)
#define MP3D_FILE_GM_CURTAIN2 MP3D_FILE(193)
#define MP3D_FILE_GM_CHEST MP3D_FILE(194)       /* its motion = opening */
#define MP3D_FILE_GM_PLINTH MP3D_FILE(195)
#define MP3D_FILE_GM_TOAD MP3D_FILE(196)
#define MP3D_FILE_GM_TOAD_MOT(k) MP3D_FILE(197 + (k))
#define MP3D_FILE_GM_BBOW MP3D_FILE(202)
#define MP3D_FILE_GM_BBOW_MOT(k) MP3D_FILE(203 + (k))
#define MP3D_FILE_GS_BG MP3D_FILE(208)          /* Game Guy's Sweet Surprise */
#define MP3D_FILE_GS_LIGHT MP3D_FILE(209)
#define MP3D_FILE_GS_TABLE MP3D_FILE(210)
#define MP3D_FILE_GS_ICON MP3D_FILE(211)
#define MP3D_FILE_GS_MUL MP3D_FILE(212)         /* banks: x4 x8 x16 x32 x64 */
#define MP3D_FILE_GS_CAKE MP3D_FILE(213)        /* banks: bites 0-5 */
#define MP3D_FILE_GS_CHOMP MP3D_FILE(214)
#define MP3D_FILE_GS_CHOMP_MOT(k) MP3D_FILE(215 + (k))
#define MP3D_FILE_GS_LINK MP3D_FILE(219)
#define MP3D_FILE_GS_GONG MP3D_FILE(220)
#define MP3D_FILE_GS_CRUMB MP3D_FILE(221)

#define MP3D_MDL_SCALE (0.1f * MP3D_UNIT) /* MP3 model scale 1.0 in MP4 units */

#define MP3D_UNIT 5.0f       /* MP4 units per MP3 space unit */
#define DUEL_PIC_W 896
#define DUEL_PIC_H 672
#define DUEL_EYE (2100.0f * MP3D_UNIT) /* HVQ dirs 24-29 file 0: eye (0, 210, 210) at scale 0.1 */
#define DUEL_FOV 15.0f

#define DUEL_SPACE_MAX 64
#define DUEL_CHAIN_MAX 16

/* MP3 duel space types (space files 577-582) and the runtime ones */
#define DT_OTHER 1
#define DT_HAPPEN 2
#define DT_GAMEGUY 3
#define DT_EVENT 4
#define DT_BACK 5
#define DT_BASIC 6
#define DT_START_RED 7
#define DT_MG 8
#define DT_START_BLUE 9
#define DT_POWER 10
#define DT_OWNED 11 /* 11 + MP3 character: a Basic Space owned by that character */

/* event acts (MP3 event lists) */
#define EV_PASS 1
#define EV_LAND 3
#define EV_AFTER 5
#define EV_TURN 7  /* on space -5: every turn's start */
#define EV_STEP 8  /* before each step off the space */
#define EV_SPACE_TURN -5
#define EV_SPACE_TURN0 -2 /* act 7 on space -2: every turn, before -5 (ovl 0x81 D_80105490) */

typedef struct {
    s16 space;
    s16 act;
    void (*func)(void);
} DEVENT;

/* COM decision tree node (MP3 ovl 0x81 func_800D97B0) */
typedef struct DTREE_s {
    u8 type;
    u32 arg;
    u32 next;
    const struct DTREE_s *jump;
    s32 (*func)(void);
} DTREE;

typedef struct {
    const char *name;
    const DEVENT *event;
    s32 eventNum;
    void (*create)(void);          /* models, state; after the spaces */
    void (*kill)(void);
    s32 (*battle)(void);           /* D_80101A94: before each step, battle kind or -1 */
    void (*happen)(s32 kind);      /* the Happening roulette's result 0-10 (1F20-1F2A) */
    void (*bonusEnd)(void);        /* after the Belltop's bonus Mini-Game (Gate Guy: the other player to the bell) */
    s16 startRed, startBlue;       /* start spaces (red corner = player 1, blue = player 0) */
    const s8 *happenList;          /* this board's roulette (indices into 1F20-1F2A), -1 ends */
    s16 bellSpace;                 /* the Belltop's event space (pass: hit it; act 8: way after the bonus game) */
    s16 bellMdlSpace;              /* where the Belltop stands (func_8010DCA8 MBDMasuGet) */
    s16 bellWay[2];                /* func_80118530 D_80118DE4: the two ways from bellSpace (1 = turn round) */
    const struct DTREE_s *bellTree; /* COM: which way (D_80118CF0) */
    s8 bellEndMark;                /* func_80118414: nn of the waiting player (-2 = choose the way, -1 none) */
    float bellEndOfs[2][2];        /* its partners' x / z offsets (MP3 units) from the waiting spot */
    void (*resumeWalk)(void);      /* ovl 0x81 D_80101A98: after the bonus game, before walking on (Blowhard) */
} DBOARD;

/* ---- spaces (board.c) ---- */
typedef struct {
    Vec pos;  /* MP4 units */
    u8 type;  /* runtime type (owned: 11 + chr) */
    u8 type0; /* the file's type */
    u8 w0[2];
    const DEVENT *ev[4]; /* this space's events */
    s8 evNum;
} DSPACE;

extern DSPACE duelSpace[DUEL_SPACE_MAX];
extern s32 duelSpaceNum;
extern s16 duelChain[DUEL_CHAIN_MAX][48];
extern s16 duelChainLen[DUEL_CHAIN_MAX];
extern s32 duelChainNum;
extern const DBOARD *duelBoard;
extern s32 duelWalkNum;   /* mbWalkNum: steps left */
extern s8 duelPiranhaForce; /* D_80101A50: 1 = the Piranha Plant's extra die for sure, -1 = none, 0 = 50 % */
extern s8 duelRevTurn;    /* D_800CE1D0: the Back Space turned the player this turn */
extern HUPROCESS *duelObjMan;
extern s16 duelPlayerMdl[2];

#define DW (&Mp3DuelWork)
#define DP(i) (&Mp3DuelWork.player[(i)])
#define DCUR() (Mp3DuelWork.cur)
#define DOPP() (Mp3DuelWork.cur ^ 1)

s32 DuelSpaceGet(s32 chain, s32 idx);             /* MBDMasuLinkMasuIdGet (-1 outside) */
void DuelSpaceFind(s32 space, s8 *chain, s8 *idx); /* func_800E9F4C */
s32 DuelPlayerSpace(s32 player);                  /* current space */
s32 DuelNextSpace(s32 player);
s32 DuelBackSpace(s32 player);
void DuelPosSet(s32 player, s32 chain, s32 idx);  /* func_800ECD0C: c = n = b chain, n = idx + 1, b = idx - 1 */
void DuelNextSet(s32 player, s32 chain, s32 idx); /* func_800ECD88 (chain / idx < 0: keep) */
void DuelNextSpaceSet(s32 player, s32 space);     /* func_800E9F4C(space, &nlink, &nidx) */
void DuelNextNextSpaceSet(s32 player, s32 space); /* ... &nnlink, &nnidx */
void DuelSpacesLoad(s32 board);
void DuelSpacePos(s32 space, Vec *pos);
s32 DuelEventRun(s32 space, s32 act);
s32 DuelTreeRun(const DTREE *tree);               /* func_800D97B0: 0 / 1 */
s32 DuelRand(s32 range);                          /* MP3 rand8-style: 0 .. range-1 */
s32 DuelChance(s32 pct);                          /* func_800EB9D4: TRUE pct % of the time */
extern s32 duelEventFlag;                         /* D_80105490 */
extern s16 duelEventSpace;
#define DEV_MORE 1                                /* event flag: run act + 1 at duelEventSpace */
#define DEV_STOP 2                                /* event flag: the walk ends here */

/* the owned Basic Spaces (MP3 GwSystem.unk17 / unk2A) */
void DuelOwnSet(s32 space, s32 player);   /* func_800EA788 */
s32 DuelOwnerGet(s32 space);              /* func_800EA848: -1 = nobody */
void DuelOwnApply(void);                  /* func_800EA7D4: runtime types from the list */
s32 DuelOwnCount(s32 player);             /* func_800EA940 */
void DuelOwnClear(void);
void DuelOwnSwap(s32 from, s32 to);       /* Get Opponent Spaces: every space of `from` becomes `to`'s */

/* ---- view (view.c) ---- */
void DuelViewCreate(s32 board);
void DuelViewKill(void);
void DuelViewTarget(Vec *pos);           /* MBDCameraPos3DSet: the picture scrolls to it */
void DuelViewTargetNow(Vec *pos);
void DuelViewMap(s32 player);            /* View Map until B */
void DuelViewFocusPlayer(s32 player);
void DuelViewZoomSet(float zoom);        /* MBDCameraZoomSet (1.0 = picture 1:1 on 320 x 240 x 2) */
void DuelViewZoomMot(float zoom);        /* MBDCameraZoomMotStart + wait */
void DuelView3Dto2D(Vec *in, Vec *out);
void DuelViewSpacesOn(BOOL on);
void DuelViewMapMode(BOOL on);           /* View Map: the whole picture */
void DuelViewQuake(s32 time, float power);
void DuelViewShow(BOOL on);              /* FALSE: the map goes away (camera 1 too) for a Game Guy game */

/* ---- players, partners, walking (player.c / partner.c) ---- */
void DuelPlayerCreate(s32 player);
void DuelPlayerKill(s32 player);
void DuelPlayersSwap(void);
void DuelPlayerPlace(s32 player);        /* stand on the current space, partners around */
void DuelPlayerMot(s32 player, s32 mot, BOOL loop); /* DUEL_MOT_* */
void DuelPlayerFace(s32 player, Vec *to);
void DuelPlayerFaceCam(s32 player);
void DuelPlayerRot(s32 player, float rotY);
void DuelPlayerPosGet(s32 player, Vec *pos);
void DuelPlayerPosSet(s32 player, Vec *pos);
void DuelPlayerJumpTo(s32 player, Vec *to, s32 time);
void DuelPlayerWalkTo(s32 player, Vec *to, float speed);
void DuelStep(s32 player, float speed);   /* func_800ECC34: one step to (nlink, nidx), partners along */
void DuelPlayerWin(s32 player);           /* happy motion */
void DuelPlayerLose(s32 player);
void DuelWarp(s32 player, s32 space);     /* warp to a space (chain position from the space), partners along */
s32 DuelJunction(s32 player, s32 num, s16 *space, const DTREE *tree, s32 cancelOk); /* choose a way: index */
#define DUEL_MOT_IDLE 0
#define DUEL_MOT_WALK 1
#define DUEL_MOT_RUN 2
#define DUEL_MOT_JUMP 3
#define DUEL_MOT_WIN 4
#define DUEL_MOT_LOSE 5
#define DUEL_MOT_NUM 6

void DuelPartnerCreate(s32 player, s32 slot);   /* model of P.id[slot] */
void DuelPartnerKill(s32 player, s32 slot);
void DuelPartnersPlace(s32 player);
void DuelPartnerStep(s32 player, float speed);   /* during DuelStep */
void DuelPartnerMot(s32 player, s32 slot, s32 mot, BOOL loop); /* 0-3 = motions, 4+ = attack motions */
void DuelMotStart(s16 mdl, s16 mot, float shift, BOOL loop); /* a converted MP3 motion at MP3's speed 1 */
s16 DuelPartnerMdl(s32 player, s32 slot);
void DuelPartnerPosGet(s32 player, s32 slot, Vec *pos);
void DuelPartnerPosSet(s32 player, s32 slot, Vec *pos);
void DuelPartnerFace(s32 player, s32 slot, Vec *to);
void DuelPartnersRefresh(s32 player);   /* models again after the ids changed */
void DuelPartnerNew(s32 player, s32 slot, s32 id); /* func_800F8418: stats from the table, power level 1 */
void DuelPartnerRemove(s32 player, s32 slot);
void DuelPartnersPowerUp(s32 player);             /* Duel_PowerUpPartners */
void DuelPartnersPowerDown(s32 player);           /* Duel_PowerDownPartners */
void DuelPartnersSwap(s32 player);                /* Duel_SwapPartnerPositions */
void DuelPartnerSpotGet(s32 player, s32 slot, Vec *pos); /* where that partner stands around the duelist */
float DuelPartnerScale(s32 id);
float DuelPlayerRotGet(s32 player);
float DuelAngleTo(Vec *from, Vec *to);            /* rotY from one point toward another */
s32 DuelSalary(s32 player);                       /* func_800F8980 */
BOOL DuelHasPartner(s32 player, s32 id);
void DuelBattle(s32 kind);                        /* func_800F924C */
void DuelLap(s32 player);                         /* func_80110068: passing your own start */
void DuelTurnStart(void);                         /* func_80110C3C */
/* booth.c: the partner roulette booths */
void DuelBoothCreate(void);                       /* both booths, with the board */
s32 DuelPartnerRoulette(s32 player, BOOL lucky);  /* func_8010F99C: the booth's roulette; the partner id. The new
                                                     partner has jumped out in front of the booth */
void DuelBoothJoin(s32 player, s32 slot);         /* ... and walks over to its place */
void DuelBoothLeave(s32 player, s32 slot);        /* the partner standing there leaves in a puff of smoke */
/* gameguy.c: the four Game Guy games, played by hand. The prize multiplier (0 = lost) */
s32 DuelGameGuyPlay(s32 player);
void DuelPartnerView(s32 player);                 /* View Partners */
BOOL DuelFlagGet(s32 flag);                       /* MP3 GWBoardFlag (Mp3DuelWork.flag) */
void DuelFlagSet(s32 flag, BOOL on);
s32 DuelBasicCoins(void);                         /* func_800FD498: 3 / 5 / 8 / 10 by turn */
void DuelPowerUpSpace(s32 player);
void DuelGameGuySpace(s32 player);
void DuelPartnerResetAll(void);
extern const s8 duelPartnerStat[MP3DUEL_PARTNERS][3]; /* hp, power, cost */
extern const char *duelPartnerName[MP3DUEL_PARTNERS];

/* ---- ui.c ---- */
const char *DuelMesGet(s32 id);                        /* MP3's own duel text (duelmes.inc), MP4 encoding */
char *DuelCat(char *dst, const char *ascii);           /* ASCII -> MP4 text, appended */
char *DuelCatRaw(char *dst, const char *text);
char *DuelCatNum(char *dst, s32 num);
void DuelMesText(s32 player, const char *text, const char *a0, const char *a1); /* {0} {1} inserts; player -1 both */
void DuelMesId(s32 player, s32 id, const char *a0, const char *a1);
s32 DuelChoiceText(s32 player, const char *text, s32 comPick, const char *a0, const char *a1);
s32 DuelChoiceId(s32 player, s32 id, s32 comPick, const char *a0, const char *a1);
void DuelSay(s32 player, const char *ascii);
void DuelWinClose(void);
const char *DuelPartnerNameGet(s32 id);                /* 1F0A-1F15 */
void DuelStepCountMove(s32 player);
void DuelTextInit(void);
void DuelMes(s32 portrait, const char *text);          /* one message, waits for A (COM: by itself) */
s32 DuelChoice(s32 player, s32 portrait, const char *text, s32 comPick); /* choices: '\x0F'; -1 = B */
char *DuelFmt(const char *text, const char *a0, const char *a1);  /* {0} {1} inserts */
const char *DuelCharName(s32 player);
void DuelStatusCreate(void);
void DuelStatusKill(void);
void DuelStatusUpdate(void);
void DuelStatusShow(BOOL on);
void DuelCoinAdd(s32 player, s32 coins);  /* func_800E14D8 + func_800F7378: count + coin effect */
void DuelHeartAdd(s32 player, s32 hearts);
s32 DuelDiceRoll(s32 player, s32 maxRoll);   /* hit the Dice Block: 1-10 */
void DuelStepCountShow(s32 player, s32 num); /* moves left over the player (-1: off) */
void DuelBanner(const char *text, s32 time);
s32 DuelRoulette(s32 player, const char **items, s32 num, s32 speed, s32 comPick); /* text roulette, A stops */
s32 DuelArrowPick(s32 player, s32 num, Vec *to, s32 comPick, BOOL cancelOk);   /* junction arrows */
void DuelSeqPlay(s32 song, s32 mp4Song);
void DuelSeqStop(void);
s32 DuelFX(s32 mp3Id, s32 mp4Id);       /* an MP3 sound if a loaded MP3 bank has it, else MP4's (-1: none) */
#define DUEL_PORTRAIT_NONE -1
#define DUEL_PORTRAIT_TUMBLE 7          /* the duel host (Tumble): MP4 window portrait */

/* ---- boards ---- */
extern const DBOARD duelBoardGateGuy;
extern const DBOARD duelBoardArrowhead;
extern const DBOARD duelBoardPipesqueak;
extern const DBOARD duelBoardBlowhard;
extern const DBOARD duelBoardMrMover;
extern const DBOARD duelBoardBacktrack;
extern const DBOARD duelBoardMrMover;
extern const DBOARD duelBoardBacktrack;
extern const DBOARD duelBoardBacktrack;

/* main.c */
void DuelMgStart(s32 kind, s32 coins);  /* leave for a Mini-Game (does not return) */
BOOL DuelIsCom(s32 player);
void DuelHappenRoulette(void);           /* func_8011390C: the Happening Space */
s32 DuelBattleCheck(void);               /* the common battle check (func_80118328 family) */
/* bell.c: the Belltop (every duel map has one; duel01 func_8010DCA8 / 80111DFC / 80118414 / 80118530) */
void DuelBellCreate(void);
void DuelBellKill(void);
void DuelBellPass(void);                 /* pass event on bellSpace */
void DuelBellWay(void);                  /* act 8 on bellSpace */
void DuelBellBonusEnd(void);             /* the other player to the bell (before / after the bonus game) */
void DuelBellReset(void);                /* after the bonus game: count back to 5 (mgresultduel func_80106744) */
#define DUEL_SLEEP(mp3Frames) HuPrcSleep((mp3Frames) * 2) /* MP3 runs at 30 frames a second */
void DuelLapEvent0(void);                /* func_80110B7C: player 0 passes the blue corner (startBlue) */
void DuelLapEvent1(void);                /* func_80110BD8: player 1 passes the red corner */
/* the duel maps' junctions (duel02 func_80115A54 ...): coming from skipFrom nothing happens, from backFrom the next
   space is (chain, 0); else the player picks ways[0] (= (chain, 0)) or ways[1] (-> next alt, next next altNN) */
void DuelWayPick(s16 skipFrom, s16 backFrom, s32 chain, const s16 *ways, const struct DTREE_s *tree, s16 alt,
    s16 altNN);
BOOL DuelCameForward(s32 player);        /* came from (clink, cidx + 1): walking the chain backward */
void DuelTurnEvent(void);
void DuelHappenCommon(s32 kind);         /* the shared happenings 1F20-1F2A */
#endif
