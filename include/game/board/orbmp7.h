#ifndef _BOARD_ORBMP7_H
#define _BOARD_ORBMP7_H
#include "version.h"

/* Mario Party 7's orb engine (board/capsule.c, capmain.c, capselect.c, capitem.c, capmasu.c, captrap.c,
 * capspecial.c of MP7 USA main.dol), ported to Mario Party 4's board by reading MP7's code (m2c output in
 * /mnt/project-files/mp7-orbs/decomp). Kyle 2026-12-11: every orb works and looks exactly like MP7.
 * MP7 names are kept (Orb7 prefix for what other files call) so each piece can be checked against MP7. */

#include "dolphin.h"
#include "game/object.h"

s32 Orb7FXPlay(s32 mp7Id);
BOOL Orb7FileHas(s32 file); /* orb.bin has this file (not an empty stand-in) */
s32 Orb7FXPlay3D(s32 mp7Id, Vec *pos);

/* ---- MP7 effect objects (capmain.c MBCapsule*Eff*) ---- */
typedef OMOBJ ORB7EFF;

ORB7EFF *Orb7GlowEffCreate(void);
ORB7EFF *Orb7GlowFireEffCreate(void);
ORB7EFF *Orb7GlowEffCreate2(void);
void Orb7GlowEffKill(ORB7EFF *obj);
s32 Orb7GlowEffDispGet(ORB7EFF *obj);
void Orb7GlowEffPatSet(ORB7EFF *obj, u8 pat);
void Orb7GlowEffBlendModeSet(ORB7EFF *obj, u8 mode);
void Orb7GlowEffAnimSet2(ORB7EFF *obj, s32 file, s32 w, s32 h);
s32 Orb7GlowEffAdd(ORB7EFF *obj, Vec *pos, Vec *vel, s32 life, GXColor *color, float scale, float rotSpeed, float gravity);
void Orb7GlowEffColorSet(ORB7EFF *obj, s32 no, GXColor *color);
void Orb7GlowEffSzeSet(ORB7EFF *obj, s32 no, s32 pat);

ORB7EFF *Orb7StarEffCreate(float base, float spread);
void Orb7StarEffKill(ORB7EFF *obj);
s32 Orb7StarEffAdd(ORB7EFF *obj, Vec *pos, Vec *rotStart, Vec *rotEnd, s32 time, float scale);
void Orb7StarEffAlphaSet(ORB7EFF *obj, float alpha);
void Orb7StarEffTransformSet(ORB7EFF *obj, Vec *pos, Vec *rot, Mtx *mtx);

ORB7EFF *Orb7ShootEffCreate(void);
ORB7EFF *Orb7ShootEffCreate2(void);
void Orb7ShootEffKill(ORB7EFF *obj);
s32 Orb7ShootEffAdd(ORB7EFF *obj, Vec *pos, Vec *rotStart, Vec *rotEnd, s32 time, float radius, float scale);
void Orb7ShootEffTransformSet(ORB7EFF *obj, Vec *pos, Vec *rot, Mtx *mtx);

void Orb7EffColorSet(GXColor *color, s32 no);
float Orb7AngleSumLerp(float t, float from, float to);
void Orb7ColorLerp(GXColor *from, GXColor *to, GXColor *out, float t);
void Orb7MtxRotXDeg(Mtx m, float deg);
void Orb7MtxRotYDeg(Mtx m, float deg);
void Orb7MtxRotZDeg(Mtx m, float deg);

/* ---- orb models (capsule.c MBCapsuleMdlCreate: the capsule with its coloured border) ---- */
s16 Orb7MdlCreate(s32 orb);
void Orb7CapsulePlayerTake(s32 player, s32 orb); /* MP7 MBCapsulePlayerTake: Orb Space pickup */
void Orb7MiniKoopaOrb(s32 player); /* MP7 MasuCapsuleMinikoopaEvent: Koopa Kid throws his orb onto a space */
void Orb7MdlKill(s16 mdl);

/* ---- the orb cracking open when it is used (capsule.c MBCapsuleUseEffCreate, CapsuleUseEffMain) ---- */
void Orb7SelResultSet(s32 player, s32 mdl, s32 slot);
void Orb7SelResultGet(s32 player, s32 *mdl, s32 *slot);
void Orb7SelResultReset(s32 player);
s32 Orb7UseEffCreate(s32 player, s32 orb);
s32 Orb7UseEffCreate2(s32 player, s32 orb, Vec *pos);
s32 Orb7UseEffModeGet(s32 player);
s32 Orb6UseEffCreate(s32 player, s32 orb); /* v17z316 MP6 mbCapEffUseCreate */
s32 Orb6UseEffCreate2(s32 player, s32 orb, Vec *pos); /* MP6 mbCapEffUseWanWanCreate (REL: force_active) */
s32 Orb6UseEffModeGet(s32 player); /* MP6: 1 sparkling, 2 burst */
BOOL Orb6SelShrinkCheck(s32 player); /* v17z316: the MP6 ring has closed (mbCapSelectShrinkCheck) */
s32 Orb7UseEffPosGet(s32 player, Vec *pos);

/* ---- part 2: the throw and its effects ---- */
ORB7EFF *Orb7RingEffCreate(void);
ORB7EFF *Orb7RingHitEffCreate(void); /* MBCapsuleRingHitEffCreate */
void Orb7RingEffKill(ORB7EFF *obj);
s32 Orb7RingEffDispGet(ORB7EFF *obj);
s32 Orb7RingEffAdd(ORB7EFF *obj, Vec *pos, Vec *rot, Vec *scale, s32 inTime, s32 outTime, s32 type, GXColor *color);

ORB7EFF *Orb7CoinEffCreate(void);
void Orb7CoinEffKill(ORB7EFF *obj);
s32 Orb7CoinEffNumGet(ORB7EFF *obj);
s32 Orb7CoinEffAdd(ORB7EFF *obj, Vec *pos, Vec *vel, s32 life, s32 mode, float scale, float gravity);
void Orb7CoinEffMaxYSet(ORB7EFF *obj, s32 no, float y);
void Orb7CoinGlowSet(ORB7EFF *obj, ORB7EFF *glow);
void Orb7CoinShardEffAdd(ORB7EFF *obj, Vec *pos, s32 num);

void Orb7CrackEffCreate(void);
void Orb7CrackEffKill(void);
void Orb7CrackEffAdd(Vec *pos, Vec *rot);

void Orb7TrailEffCreate(void);
void Orb7TrailEffKill(void);
void Orb7TrailEffAdd(Vec *pos, s32 orb);
void Orb7TrailEffPosSet(Vec *pos);

s32 Orb7MotDataNum(s32 player, s32 n); /* MP7 board common move n -> data number for this player */
s32 Orb7PlayerMotionCreate(s32 player, s32 n);
s32 Orb6PlayerMotionCreate(s32 player, s32 num, s32 mp7n); /* v17z316 MP6 0x9300kk move (mp6rt.bin), else MP7 move mp7n */
void Orb6PlayerMotionReset(void);
void Orb7BoardReset(void); /* v17z427: forget the last board's orb models and objects */
s32 Orb6PlayerMotionTry(s32 player, s32 num); /* MP6 move or -1 */
s32 Orb6StdMotion(s32 player, s32 std); /* MP6 standard move 1-15 (mbPlayerMotionShiftSet numbers) */
char *Orb6PlayerHandHookGet(s32 player); /* MP6 CharModelItemHookGet(char, 4, 0) */
s32 Orb6HangMotionCreate(s32 player); /* MP6 move 0x93003F, else MP7's hanging move */
void Orb6DissolveOut(void); /* MP6 mbWipeDissolveFadeOutTime(1) */
void Orb6DissolveIn(s32 time);
void Orb7VecChase(Vec *a, Vec *b, Vec *out, float t);
void Orb7CameraPlayerSnap(s32 player); /* mbCameraPlayerViewSetFast + mbCameraMoveWait */
void Orb7CoinGlowEffAdd(ORB7EFF *glow, Vec *pos, Vec *rot); /* MP6 mbev_CapEffGlowCoinAdd */
ORB7EFF *Orb7ExplodeEffCreate(void); /* MP6 mbev_CapEffExplodeCreate (picture 0x2F) */
ORB7EFF *Orb7ExhaustEffCreate(void);
ORB7EFF *Orb6BoostEffCreate(void); /* v17z316 MP6 mbev_CapEffBoost* (Bullet Bill) */
void Orb6BoostEffBlendModeSet(ORB7EFF *obj, u8 mode);
void Orb6BoostEffKill(ORB7EFF *obj);
s32 Orb6BoostEffAdd(ORB7EFF *obj, Vec *pos, Vec *vel, float scale, float rotSpeed, s32 life, GXColor *color);
void Orb7ExplodeEffKill(ORB7EFF *obj);
s32 Orb7ExplodeEffAnimGet(ORB7EFF *obj);
s32 Orb7ExplodeEffAdd(ORB7EFF *obj, Vec *pos, Vec *vel, GXColor *color, float scale, float rotSpeed, float step);
void Orb7ExplodeEffScaleSet(ORB7EFF *obj, s32 no, float drag);
void Orb7DustHeavyAdd(ORB7EFF *obj, Vec *at);
void Orb7DustHeavyAdd2(ORB7EFF *obj, Vec *at, Vec *rot, s32 num);
s32 Orb7Mp7MotionCreate(s32 player, s32 mp7Data); /* v17z267 */
void Orb7PlayerRotate(s32 player, float deg, s32 time);
s32 Orb7BonusCoinGet(s32 player, s32 orb);
s32 Orb7Throw(s32 player, s32 space, s32 orb); /* blocks; sets the orb on the space; returns bonus coins */
s32 Orb7Select(s32 player, s32 pre, s32 comSlot); /* MP7 select ring; returns slot or -1 */
s32 Orb6Remove(s32 player, s32 orb, s32 comSlot); /* MP6 mbCapDelete */
s16 Orb6DescWinMake(s32 orb, char *buf, s32 size, float *x, float *y); /* v17z316 mbCapDescWinCreate */
SHARED_SYM extern BOOL orb6DeleteMode; /* v17z316: mbCapDelete with no new orb */
#define ORB7_SEL_MAP -3  /* Orb7Select: X, the map (MP7 CapsuleSelValue -3) */
#define ORB7_SEL_VIEW -4 /* Y, view the board (-4) */
BOOL Orb7UseWin(s32 player, s32 orb); /* "Use the X Orb?" You bet!/Not now */
void Orb7SelDrop(s32 player);
s32 Orb7PosSet(s32 player, s32 orb); /* MP7 throw target picker: space or -1 */
s32 Orb7PosTargetNum(s32 player);
void Orb7PosSetComBackSet(s32 player, BOOL back);
BOOL Orb7PosComBackGet(s32 player);
s32 Orb7PosBackNum(s32 player); /* v17z316 MP6 mbCapSelectMasuBackNum */
void Orb7PlayerMetalSet(s32 player, BOOL on);
void Orb7Hone(s32 player, s32 orb, void (*coinGive)(s32 player, s32 orb));
void Orb7Kinoko(s32 player, s32 orb, void (*coinGive)(s32 player, s32 orb)); /* Mushroom, Super, Slow, Metal scene */
s32 Orb7KinokoGlowEffAdd(ORB7EFF *obj, Vec *pos, s32 life, s32 type, GXColor *color, float scale, float sx, float sy, float sz);
void Orb7KinokoGlowEffTimeSet(ORB7EFF *obj, s32 no, s32 mode, s32 peak);
s32 Orb7CharDataNum(s32 mp7Num); /* MP7 capsule/capsulechar data number -> orb.bin */
BOOL Orb7Flutter(s32 player); /* Flutter carries the player to the Star space; TRUE if moved */
s32 Orb7Taihou(s32 player); /* Cannon: shoots the player 10-15 spaces ahead; returns the space */

BOOL Orb7MasuExec(s32 lander, s32 owner, s32 orb); /* a rival's character space (capmasu.c) */
s32 Orb7TrapExec(s32 player, s32 orb, s32 space, s32 turnStart); /* 0 walk on, 1 stop here, 2 moved */
void Orb7TrapMetalExec(s32 player, s32 orb, s32 space); /* the metal walker smashes the roadblock */
void Orb7SpFireStart(s32 player);           /* Fireball: the flames come out at the start of the move */
s32 Orb7SpFireMain(s32 player, s32 space); /* rivals on a passed space are shot (coins lost) */
void Orb7SpFireEnd(s32 player);             /* end of the move: the walker gets the coins */
void Orb7BikkuriBegin(s32 player); /* Magic: the wand scene at the start of the move */
void Orb7BikkuriEnd(s32 player);
void Orb7BikkuriMain(s32 player, s32 space); /* Magic: ghost off on Star/Orb/shop spaces, on again after */
void Orb7PlayerGhostSet(s32 player, BOOL on); /* MBPlayerGhostSet: MP7's see-through ghost look */
void Orb7PlayerBiriQSet(s32 player, BOOL on); /* MBPlayerBiriQSet: the Zap electrified look */
void Orb7FlowerStart(s32 player);
void Orb7FlowerStep(s32 player, s32 space);
void Orb7FlowerEnd(s32 player);
s32 Orb7Remove(s32 player, s32 orb, s32 comSlot);
void Orb7TamagoStart(s32 player);
s32 Orb7TamagoEat(s32 player, s32 space, s32 orb);
s32 Orb7TamagoOrbGet(void);
void Orb7TamagoEnd(void);   /* Magic: end of the move */
BOOL Orb7ZapStep(s32 player); /* Zap: 3 coins on each later space of this move */
void Orb7ZapEnd(s32 player);
BOOL Orb7Jugem(s32 player, s32 (*hook)(s32 player, s32 orb, s32 step, s16 mdl));
void Orb7CharUse(s32 player, s32 orb, void (*coinGive)(s32 player, s32 orb)); /* crack scene + item */
/* Pangoro's Circle Throw (orbuse.c): Tweester's landing-space pick, the dissolve wipe, a camera cut to a player */
s32 Orb7ThrowSpaceGet(s32 owner, s32 exclude);
void Orb7WipeSet(BOOL out);
void Orb7CameraSnapTo(s32 player);

void Orb6AutoThrowLand(s32 owner, s32 space, s32 orb);

void Orb7SnowEffCreate(void);
void Orb7SnowEffAdd(Vec *pos, s32 life);
void Orb7SnowEffKill(void);
s32 Orb7LoseEffAdd(s32 player, float radius);
BOOL Orb7LoseEffBusy(void);

ORB7EFF *Orb6ElectricEffCreate(void); /* v17z316: MP6 mbev_CapEffElectric* */
s32 Orb6ElectricEffAdd(ORB7EFF *obj, Vec *pos, s32 count, s32 interval);
void Orb6ElectricEffModelSet(ORB7EFF *obj, s16 mdl, s32 no, Vec *ofs);
void Orb6ElectricEffKill(ORB7EFF *obj);
#endif
