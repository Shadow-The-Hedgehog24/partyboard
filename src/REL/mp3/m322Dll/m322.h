/* MP3 port: Toadstool Titan (Mario Party 3 USA overlay 0x16, "m222").
 * 4-Player minigame (MP3_KIND_4P = 0).
 * Assets in data/m322.bin (DATADIR_M322), indices 0..13 matching tools/n64mg/_work/m322/assets.json.
 */
#ifndef M322_H
#define M322_H

#include "mp3/mp3game.h"
#include "game/data.h"

/* Exact 14 entries packed into data/m322.bin (DATADIR_M322):
 *  0: 0x370000 - power_kinoko2-h_block (3D ? block)
 *  1: 0x370001 - power_kinoko4-h_block_kage (block floor shadow)
 *  2: 0x370002 - m222_07x (Power Mushroom item)
 *  3: 0x370003 - 222star_x (growth swirl & flash star)
 *  4: 0x370004 - bx_1 (block shatter debris 1)
 *  5: 0x370005 - bx_2 (block shatter debris 2)
 *  6: 0x370006 - bx_3 (block shatter debris 3)
 *  7: 0x370007 - bx_4 (block shatter debris 4)
 *  8: 0x370008 - bx_5 (block shatter debris 5)
 *  9: 0x370009 - bx_6 (block shatter debris 6)
 * 10: 0x37000A - m146-e146p000 (block/mushroom puff effect, mot_max_time=78)
 * 11: 0x37000B - m178-e178p001 (block shatter burst effect, mot_max_time=178)
 * 12: 0x37000C - ATB 320x240 pre-rendered arena background
 * 13: 0x000000 - SHADOW (player, mushroom, and debris ground shadow)
 */
#define M322_MP3_DATA \
    0x370000, 0x370001, 0x370002, 0x370003, \
    0x370004, 0x370005, 0x370006, 0x370007, \
    0x370008, 0x370009, 0x37000A, 0x37000B, \
    0x37000C, 0x000000

#define M322_PLAYER_NUM   4
#define M322_BLOCK_NUM    9
#define M322_DEBRIS_NUM   14
#define M322_STAR_NUM     6
#define M322_PUFF_NUM     10
#define M322_BURST_NUM    9

/* Arena floor and wall bounds (from m322 disasm) */
#define M322_FLOOR_X      475.0f
#define M322_FLOOR_Z      425.0f
#define M322_WALL_X       400.0f
#define M322_WALL_Z       350.0f
#define M322_MUSH_WALL_X  450.0f
#define M322_MUSH_WALL_Z  400.0f

/* Block layout & physics */
#define M322_BLOCK_Y      375.0f
#define M322_BLOCK_SCALE  0.6666667f
#define M322_BLOCK_HALF   60.0f

/* Player physics (30 Hz MP3 ticks) */
#define M322_SPEED_NORMAL   15.0f
#define M322_SPEED_TITAN    30.0f
#define M322_GRAV_NORMAL    3.3333333f
#define M322_GRAV_TITAN     1.6666667f
#define M322_JUMP_VEL       48.0f
#define M322_TITAN_HIT_DSQ  22500.0f /* 150^2 */
#define M322_TITAN_DODGE_Y  270.0f

/* Player motion state slots registered via Mp3PlayerMotionRegister */
enum {
    M322_MOT_IDLE = 0,
    M322_MOT_WALK = 1,
    M322_MOT_RUN = 2,
    M322_MOT_JUMP = 6,
    M322_MOT_PUNCH = 8,
    M322_MOT_TAUNT = 12,
    M322_MOT_WIN1 = 13,
    M322_MOT_LOSE = 14,
    M322_MOT_WIN2 = 15,
    M322_MOT_KNOCKED = 18,
    M322_MOT_LAND = 21,
    M322_MOT_RECOIL = 30
};

/* Main flow states (func_80105E50 / func_801060AC) */
enum {
    M322_MAIN_WAIT_WIPE = 0,
    M322_MAIN_START = 1,
    M322_MAIN_PLAY = 2,
    M322_MAIN_WIN_TRANS = 3,
    M322_MAIN_WIN_CELEB = 4,
    M322_MAIN_DRAW_CELEB = 5,
    M322_MAIN_DRAW_TRANS = 6,
    M322_MAIN_EXIT = 7
};

/* Stage sub-states (func_80107360) */
enum {
    M322_SUB_INTRO = 0,
    M322_SUB_BLOCK_HUNT = 1,
    M322_SUB_MUSHROOM = 2,
    M322_SUB_TAUNT = 3,
    M322_SUB_GROW = 4,
    M322_SUB_RAMPAGE = 5,
    M322_SUB_SHRINK = 6,
    M322_SUB_RESPAWN = 7,
    M322_SUB_END = 9
};

/* Block states */
enum {
    M322_BLK_GONE = 0,
    M322_BLK_EMPTY = 1,
    M322_BLK_MUSHROOM = 2,
    M322_BLK_HIT_MUSH = 3
};

/* MP3 SE IDs from m322 disasm + MP3 player jump/land character SFX */
#define M322_SE_CHAR_LAND  0x31  /* Mp3CharFX: 0x32..0x39 per-character land/stomp */
#define M322_SE_CHAR_JUMP  0x3A  /* Mp3CharFX: 0x3B..0x42 per-character jump */
#define M322_SE_SHRINK     0x3A4
#define M322_SE_SHATTER    0x3A5
#define M322_SE_KO_HIT     0x3A6
#define M322_SE_GROW       0x3A7
#define M322_SE_MUSH_POP   0x3A8
#define M322_SE_PUFF       0x3A9
#define M322_SE_WALL_CRASH 0x3AA
#define M322_SE_MUSH_GRAB  0x3AB

/* MP3 BGM sequence IDs from m322 disasm */
#define M322_BGM_NORMAL    0x38
#define M322_BGM_TITAN     0x45
#define M322_BGM_MUSH_GRAB 0x5A

#endif
