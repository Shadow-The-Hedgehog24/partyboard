/* The Game Guy games (MP3 overlays 0x42-0x45), played on the map's own screen with camera 2: gameguy.c has what
 * they share, one file each for the games. Everything counts MP3 frames (30 a second); GGFrame draws the halfway
 * point in between, so the games move at 60. */
#ifndef GAMEGUY_H
#define GAMEGUY_H

#include "duel.h"

#define GG_CAM 2
#define GGX(x) ((x) * 1.8f) /* MP3's 320 x 240 -> MP4's 576 x 480 sprite screen */
#define GGY(y) ((y) * 2.0f)
#define GG_MOT_SPEED 2.0f   /* MP3 steps its motions two keys a frame; ours have a key every two time units */
#define GG_TIME(key) ((key) * 2.0f)

typedef struct {
    s16 mdl;
    Vec pos, rot, scl;    /* where it is now (MP3 units, degrees) */
    Vec pos0, rot0, scl0; /* ... and a frame ago */
} GGACT;

typedef struct {
    s32 player;
    s32 coin;       /* the count at the top */
    GGACT *guy;     /* Game Guy */
    GGACT *hero;    /* the duelist (Lucky 7) */
    void (*tick)(void); /* also runs every MP3 frame */
} GGWORK;

extern GGWORK gg;

/* models: every one is an actor, killed by itself at the end */
GGACT *GGModel(s32 file, float x, float y, float z, float scale, s32 layer);
GGACT *GGLink(GGACT *of, float x, float y, float z, float scale, s32 layer);
void GGPos(GGACT *a, float x, float y, float z);
void GGRot(GGACT *a, float x, float y, float z);
void GGScale(GGACT *a, float s);
void GGSnap(GGACT *a);                  /* jumped there: nothing in between */
void GGShow(GGACT *a, BOOL on);
s16 GGMotLoad(s32 file);                /* a motion, killed at the end */
void GGMot(GGACT *a, s16 mot, s32 shift, BOOL loop);
void GGMotSpeed(GGACT *a, float speed); /* MP3's speed; 0 stops it, below 0 plays backward */
void GGMotTime(GGACT *a, float key);
void GGOnce(GGACT *a);                  /* show it and play its own motion once from the start */
GGACT *GGHero(float x, float y, float z, s32 layer);
void GGGuyCreate(float x, float y, float z, s32 mot);
void GGGuyMot(s32 mot, s32 shift, BOOL loop); /* GGM_* */

/* pictures: MP3 screen positions of the middle */
s16 GGSpr(s32 file, s32 bank, s32 prio, float x, float y, BOOL behind);
void GGSprShow(s16 grp, BOOL on);
void GGSprPos(s16 grp, float x, float y);
void GGSprScale(s16 grp, float s);
void GGLights(s32 file, float x, float y, BOOL behind, s32 period); /* bulbs: off, bank 0, bank 1 */
void GGHand(float x, float y);          /* the player's hand pops up there, or moves */
void GGHandOff(void);

void GGCamera(float fov, float nearZ, float farZ, float zoom, float rotX, float x, float y, float z);
void GGFrame(void);
void GGFrames(s32 n);
void GGOpen(void);                      /* the scene is ready: fade in */
void GGStart(void);                     /* START */
void GGFinish(void);                    /* FINISH */
void GGTimerOn(void);                   /* ten counts of a second */
BOOL GGTimerStep(void);                 /* each frame; TRUE when it is up */
void GGTimerOff(void);
BOOL GGButton(void);
s32 GGStickX(void);                     /* -1, 0, 1 */
s32 GGStickY(void);                     /* 1 = up */
void GGIntro(s32 hello, s32 ask, s32 rules, s32 go);
void GGMes(s32 id, const char *a0);
BOOL GGYes(s32 id);
const char *GGName(s32 id);             /* a message used as a word */
s32 GGRand(s32 range);

s32 GGRoulette(void);                   /* each returns the prize multiplier, 0 = lost */
s32 GGLucky7(void);
s32 GGMagicBoxes(void);
s32 GGSweetSurprise(void);
#endif
