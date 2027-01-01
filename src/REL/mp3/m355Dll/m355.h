/* MP3 port: Silly Screws (Mario Party 3 overlay 0x37, "m255"), from the mariopartyrd/marioparty3
 * decompilation (src/overlays/ovl_37_silly_screws, include/overlays/ovl_37.h). The game logic is MP3's,
 * line for line; engine calls reach the MP3 library through include/mp3/mp3game.h. */
#ifndef M355_H
#define M355_H

#include "mp3/mp3game.h"
#include "game/data.h"

/* data/m355.bin (tools/make_m3mg.py): MP3 MainFS dir 0x58 files 0-0xF, then the shadow (dir 0 file 0) */
#define M355_MP3_DATA \
    0x580000, 0x580001, 0x580002, 0x580003, 0x580004, 0x580005, 0x580006, 0x580007, \
    0x580008, 0x580009, 0x58000A, 0x58000B, 0x58000C, 0x58000D, 0x58000E, 0x58000F, 0x000000

typedef struct {
    /* 0x00 */ s8 s8[16];
    /* 0x10 */ s16 s16[8];
    /* 0x20 */ f32 f32[4];
} Work; // Size 0x30

typedef struct func_context {
    /* 0x00 */ s8 set;
    /* 0x02 */ s16 id;
    /* 0x04 */ s8 state;
    /* 0x06 */ s16 param;
    /* 0x08 */ s8 prio;
    /* 0x09 */ s8 next;
    /* 0x0C */ Work work;
    /* 0x3C */ void *data;
    /* 0x40 */ void (*func)(struct func_context *);
} FuncContext; // Size 0x44

void m255_CreateSystem(void);

FuncContext *m255_SetFunc(s8 groupId, s8 prio, s16 param, void *data, void (*func)(FuncContext *), u8 sort, s8 execFunc);
void m255_ResetFunc(s8 groupId, FuncContext *ctx);
void m255_ResetFuncGroup(s8 groupId);
void m255_UpdateFuncGroup(s8 groupId);

s16 m255_SetSprite(s32 dir, s32 file, u16 arg2, s32 attr);
void m255_SetSpriteDispOn(s16 spriteId, s32 x, s32 y);
void m255_SetSpriteDispOff(s16 spriteId);
void m255_UpdateSprites(void);

u8 m255_CalcLerp(f32 *out, u8 *timer, f32 start, f32 end, f32 duration);
f32 m255_CalcQuadraticBezier(f32 t, f32 p0, f32 p1, f32 p2);
void m255_SyncWithModel(omObjData *object);

#endif
