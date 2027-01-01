/* What the ten converted Bowser minigames of Mario Party 10 share (src/REL/mp10/lib/mp10mg.c): the run of a game from
 * fade in to results, heroes, Bowser, hearts, camera moves, effects and sounds. A game (src/REL/mp10/m10NNDll) fills a
 * MG10DEF and hands it to Mg10Start in its ObjectSetup.
 *
 * Units: one metre of MP10 is 100 units here, a hero is about 150 high. Time is counted in frames (60 a second). */
#ifndef MP10MG_H
#define MP10MG_H

#include "dolphin.h"
#include "ext_math.h"
#include "game/audio.h"
#include "game/bowser_mode.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/frand.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/hsfex.h"
#include "game/memory.h"
#include "game/minigame_seq.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"
#include "string.h"
#include "stdio.h"
#include "mp10/mp10mot.h"
#include "mp10/mp10snd_id.h"
#include "mp10/mp10mgcmn_data.h"

#define MG10_M 100.0f          /* one metre */
#define MG10_SEC(s) ((s32)((s) * 60.0f + 0.5f))
#define MG10_HERO_MOT 24       /* moves a hero of one game can have */
#define MG10_BK_MOT 40         /* moves of Bowser in one game */
#define MG10_HEARTS 6          /* what a hero starts with */
#define MG10_FX_MAX 128        /* particles of one effect */
#define MG10_BK_HIGH 245.0f    /* Bowser's model, not scaled */
#define MG10_SCALE_GIANT 5.3f  /* his scale where MP10 has 5: MP10's model is a little higher */

typedef struct {
    s16 no;                    /* the game's number in MP10, 1-10: DLL m10NNdll, minigame number 1000 + no */
    s16 music;                 /* MP10MUS_..., -1 none */
    s16 amb;                   /* a sound that runs through the whole game, -1 none */
    const s16 *cues;           /* the sounds in Bowser's moves, MP10CUE_ order */
    void (*setup)(void);       /* load everything (in ObjectSetup, the screen is black) */
    void (*opening)(void);     /* from the fade in on; may sleep. Can be NULL, like all below */
    void (*play)(void);        /* from START to FINISH; may sleep */
    void (*ending)(void);      /* after FINISH, before the winners are called; may sleep */
    void (*frame)(void);       /* every frame from the setup to the end */
} MG10DEF;

/* moves on a wall for guests without MP10 moves: Cliffhangers' (m428) as each guest's art archive has them. Lancelot, Shadow
 * and Pangoro have none there; they get MP7's wall climb, also where they should only hang (Mg10HeroHangs tells) */
#define MG10_WALL_CLIMB 1000
#define MG10_WALL_HANG 1001
#define MG10_WALL_LOOK_UP 1002
#define MG10_WALL_SLIP 1003

typedef struct {
    s16 move;                  /* MP10MOT_... */
    s16 mp4;                   /* mariomot number for a guest without MP10 moves, or MG10_WALL_... */
    s16 blend;                 /* frames the move before it fades over */
    s16 loop;
} MG10MOVE;

typedef struct {
    s16 no;                    /* player 0-3 */
    s16 charNo;
    s16 mdl;
    s16 light;
    s16 mot[MG10_HERO_MOT];
    s16 now;                   /* move he is in: a row of the game's table */
    s16 next;                  /* move that follows when it is over, -1 none */
    s16 com;                   /* the computer plays this seat */
    s16 level;                 /* how well, 0-3 */
    s16 hearts;
    s16 out;                   /* no hearts left */
    s16 guest;                 /* has no moves of MP10 */
    s16 state;                 /* free for the game, from here on */
    s32 time;                  /* frames in this state: the library counts */
    s32 wait;
    s32 blink;                 /* frames he still blinks */
    f32 motTime;
    f32 motSpeed;
    f32 squash;                /* 1 = as he is, small = flat on the ground (guests only) */
    f32 bright;                /* light on him, 1 = normal */
    HuVecF pos;
    HuVecF rot;
    HuVecF from;
    HuVecF to;
    f32 yaw;                   /* where he turns to */
    f32 f[4];
    s32 n[4];
} MG10HERO;

typedef struct {
    s16 mdl;
    s16 light;
    s16 mot[MG10_BK_MOT];      /* in the order of the game's list */
    const s16 *list;           /* MP10BK_... */
    s16 num;
    s16 now;                   /* MP10BK_..., -1 none */
    s16 next;                  /* the same: what follows when it is over */
    s16 loop;
    s16 mute;                  /* 1 = the sounds in his moves stay silent */
    f32 motTime;
    f32 motSpeed;
    f32 scale;
    HuVecF pos;
    HuVecF rot;
    /* his player */
    s16 com;                   /* no controller and no taps: the computer plays him */
    u16 btn;
    u16 down;
    f32 sx;                    /* left stick -1..1 */
    f32 sy;                    /* up = 1 */
    f32 cx;                    /* right stick */
    f32 cy;
    s16 tap[8];                /* the app: value of control n, -1 = never touched */
    s16 tapNew[8];             /* 1 in the frame it changed */
    s32 tapAge;                /* frames since the last touch */
} MG10BOWSER;

typedef struct {
    s16 mdl;
    HU3DPARTICLE *par;
    s16 num;
    HuVecF vel[MG10_FX_MAX];
    s16 life[MG10_FX_MAX];
    s16 age[MG10_FX_MAX];
    f32 size[MG10_FX_MAX];
    f32 grow[MG10_FX_MAX];
    f32 spin[MG10_FX_MAX];
    u8 alpha[MG10_FX_MAX];
    f32 drag;
    f32 fall;                  /* added to the speed upwards every frame */
} MG10FX;

typedef struct {
    s16 mdl;                   /* place and turn it with the Hu3DModel... calls */
    s16 posNum;
    s16 frameNum;
    s16 groupNum;
    s16 step;
    u8 *data;
    s16 *work;                 /* the corners as they are now */
    ANIMDATA *tex[4];
    f32 time;                  /* frame of the move */
} MG10MORPH;

typedef struct {
    const MG10DEF *def;
    HUPROCESS *om;
    HUPROCESS *proc;
    s16 mode;                  /* 1 = Bowser Mode's round game */
    s16 step;                  /* MG10_STEP_... */
    s16 timerId;
    s16 leave;
    s32 timer;                 /* frames left, -1 = no timer */
    s32 count;                 /* frames since the start */
    s32 music;
    s32 amb;
} MG10WORK;

#define MG10_STEP_LOAD 0
#define MG10_STEP_OPENING 1
#define MG10_STEP_START 2
#define MG10_STEP_PLAY 3
#define MG10_STEP_FINISH 4
#define MG10_STEP_RESULT 5
#define MG10_STEP_OUT 6

extern MG10WORK mg10;
extern MG10HERO mg10Hero[4];
extern MG10BOWSER mg10Bk;

void Mg10Start(const MG10DEF *def);

/* A model that bends (Bowser's big arms): a file of conv/morph.py, then texNum texture files right behind it. */
MG10MORPH *Mg10MorphCreate(s32 dataNum, s32 texNum);
void Mg10MorphFrame(MG10MORPH *m, f32 time);      /* shows this frame of the move */
f32 Mg10MorphMax(MG10MORPH *m);                   /* its last frame */

/* small helpers */
f32 Mg10Rand(void);                               /* 0..1 */
f32 Mg10Clamp(f32 v, f32 lo, f32 hi);
f32 Mg10Diff(f32 a, f32 b);                       /* a - b, -180..180 */
f32 Mg10Ease(f32 t);                              /* 0..1, slow at both ends */
f32 Mg10Arc(f32 t, f32 high);                     /* a jump's height, t 0..1 */
f32 Mg10Turn(f32 yaw, f32 to, f32 step);
s16 Mg10Model(s32 dataNum);                       /* a model of the stage */
ANIMDATA *Mg10Anim(s32 dataNum);
s32 Mg10Se(s32 id);                               /* a sound of this game (M10NN_SE_...), its handle or -1 */
void Mg10SeStop(s32 handle);
void Mg10Quake(s32 frames, f32 power);            /* shake the picture */
void Mg10RumbleAll(s32 frames);

/* heroes */
void Mg10HeroCreate(const MG10MOVE *moves, s32 num); /* all four */
void Mg10HeroMot(MG10HERO *h, s32 mot, s32 next, f32 speed);
s32 Mg10HeroMotEnd(MG10HERO *h);                  /* the move is over (a move that repeats never is) */
f32 Mg10HeroMotMax(MG10HERO *h);
void Mg10HeroState(MG10HERO *h, s32 state);
void Mg10HeroShow(MG10HERO *h, s32 on);
s32 Mg10HeroHangs(MG10HERO *h);                   /* 0 = a guest whose hanging move is the climb: hold it still */
s32 Mg10HeroHurt(MG10HERO *h, s32 hearts);        /* takes hearts; 1 = he is out now */
u16 Mg10HeroDown(MG10HERO *h);                    /* buttons pressed this frame, 0 for a computer */
u16 Mg10HeroBtn(MG10HERO *h);
void Mg10HeroStick(MG10HERO *h, f32 *x, f32 *y);  /* -1..1, y up */
f32 Mg10ComCurve(MG10HERO *h);                    /* how good a computer is, 0..1 */
s32 Mg10HeroLevel(MG10HERO *h);                   /* MP10's five computer levels, 0-4 */
void Mg10HeroPush(f32 radius);                    /* heroes who stand in each other are pushed apart */
s32 Mg10HeroAlive(void);
s32 Mg10HeroMask(void);                           /* bit i = hero i is still in */

/* Bowser */
void Mg10BowserCreate(const s16 *list, s32 num, f32 scale);
void Mg10BowserMot(s32 move, s32 next, s32 blend, s32 loop);
f32 Mg10BowserFrame(void);
s32 Mg10BowserIs(s32 move);
s32 Mg10BowserEnd(void);
void Mg10BowserShow(s32 on);
s32 Mg10BowserLevel(void);                        /* how well a computer Bowser plays, 0-4: as well as the best computer hero */
s32 Mg10BowserTap(s32 slot);                      /* the app touched control slot this frame: its value, else -1 */

/* camera moves of MP10 (a CAMERA file of m10NN.bin) */
void Mg10CamFile(s32 dataNum);
void Mg10CamPlay(s32 move, s32 back);             /* back 1 = from the end to the start */
s32 Mg10CamEnd(void);
void Mg10CamHold(s32 move, s32 last);             /* its first or last picture */

extern HuVecF mg10CamTurn;                        /* it looks this far beside its place in the file */
extern HuVecF mg10CamAdd;                         /* the camera stands this far beside the file's place; a game may set it every frame */

/* effects */
MG10FX *Mg10FxCreate(ANIMDATA *anim, s32 bank, s32 max, s32 add);
void Mg10FxEmit(MG10FX *fx, HuVecF *pos, HuVecF *vel, f32 size, f32 grow, s32 life, GXColor *col);
void Mg10Popup(HuVecF *pos, s32 player, s32 value); /* "-2" and a heart over somebody */

/* screen */
void Mg10HudShow(s32 on);
void Mg10Text(const char *text);                  /* a line in the middle, NULL = away */
void Mg10TimerSet(s32 sec);                       /* starts the clock, -1 = takes it away */
s32 Mg10TimerSec(void);

void *Mg10ReadWords32(s32 dataNum);
#define Frame Mg10StepFrame
#endif
