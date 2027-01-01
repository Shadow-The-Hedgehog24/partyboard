/*
 * bowser_telemetry.h - Read-Only Live 3D Telemetry Block ("BTL1", 512 bytes)
 *
 * Drop-in header for marioparty4-agy/include/game/bowser_telemetry.h
 * NEVER modifies BowserModeWork (0x00-0xDC)!
 * Lives as its own fixed-layout global in main.dol so Bowser GamePad v3 can
 * scan for magic "BTL1" and stream 30-60Hz live 3D board & minigame POV data
 * (hero world XYZ, yaw, jump arc, dice spin/hit, Star, Bowser, camera, hazards)
 * with zero write-back or memory risk.
 */
#ifndef _GAME_BOWSER_TELEMETRY_H
#define _GAME_BOWSER_TELEMETRY_H

#include "dolphin.h"

#define BTL_VERSION 1
#define BTL_SIZE 0x200
#define BTL_HOTSPOT_MAX 12

/* Game modes (BowserLiveTelemetry.game_mode) */
#define BTL_MODE_MENU     0
#define BTL_MODE_BOARD    1
#define BTL_MODE_MINIGAME 2
#define BTL_MODE_CEREMONY 3

/* Entity action states */
#define BTL_ACT_IDLE          0
#define BTL_ACT_WALKING       1
#define BTL_ACT_JUMPING       2
#define BTL_ACT_DICE_SPINNING 3
#define BTL_ACT_DICE_HIT      4
#define BTL_ACT_LANDING       5
#define BTL_ACT_CELEBRATING   6
#define BTL_ACT_OUT           7

/* Hero flags */
#define BTL_PFLAG_VISIBLE     0x01
#define BTL_PFLAG_ALIVE       0x02
#define BTL_PFLAG_MEGA        0x04
#define BTL_PFLAG_MINI        0x08
#define BTL_PFLAG_BOWSER_SUIT 0x10

/* Bowser flags */
#define BTL_BFLAG_VISIBLE     0x01
#define BTL_BFLAG_AIMING      0x02
#define BTL_BFLAG_ATTACKING   0x04

/* Hotspot kinds */
#define BTL_HOT_NONE   0
#define BTL_HOT_SPACE  1
#define BTL_HOT_TRAP   2
#define BTL_HOT_THWOMP 3
#define BTL_HOT_HAZARD 4
#define BTL_HOT_TARGET 5

typedef struct {
    float pos[3];       /* +0x00: world XYZ */
    float yaw;          /* +0x0C: facing yaw (degrees) */
    float vel_y;        /* +0x10: vertical offset / height above space ground */
    float ground_y;     /* +0x14: current space ground Y */
    u8    char_id;      /* +0x18: same char+guest encoding as BowserModeWork.hero_char */
    u8    action;       /* +0x19: BTL_ACT_* */
    u8    dice_val;     /* +0x1A: 0..30 rolled / spinning dice value */
    u8    spaces_left;  /* +0x1B: remaining roll steps */
    s16   space_curr;   /* +0x1C: current space index */
    s16   space_next;   /* +0x1E: next space index */
    u8    flags;        /* +0x20: BTL_PFLAG_* */
    u8    dice_count;   /* +0x21: active floating dice count (1..3) */
    u16   anim_frame;   /* +0x22: motion frame counter */
    float scale;        /* +0x24: model scale */
    u32   _res[2];      /* +0x28..+0x2F */
} BtlPlayer;            /* sizeof == 0x30 (48 bytes) */

typedef struct {
    s16   id;           /* +0x00: space id or minigame object id */
    u8    kind;         /* +0x02: BTL_HOT_* */
    u8    flags;        /* +0x03: subtype / active */
    float pos[3];       /* +0x04: world XYZ */
} BtlHotspot;           /* sizeof == 0x10 (16 bytes) */

typedef struct {
    /* 0x000..0x02F: Header & active camera (48 bytes) */
    char  magic[4];         /* 0x000: {'B','T','L','1'} */
    u16   version;          /* 0x004: BTL_VERSION (1) */
    u16   size;             /* 0x006: BTL_SIZE (0x200) */
    u32   frame;            /* 0x008: increments every frame */
    u16   overlay_id;       /* 0x00C: omcurovl */
    u8    game_mode;        /* 0x00E: BTL_MODE_* */
    u8    active_player;    /* 0x00F: 0..3 hero, 4=Bowser, 0xFF=none */
    u8    board_id;         /* 0x010: GWSystem.board */
    u8    board_custom;     /* 0x011: GWBoardCustomGet() */
    u16   mg_no;            /* 0x012: active minigame number */
    float cam_pos[3];       /* 0x014: active camera eye XYZ */
    float cam_target[3];    /* 0x020: active camera look-at XYZ */
    float cam_fov;          /* 0x02C: active camera vertical FOV */

    /* 0x030..0x03F: Star (16 bytes) */
    float star_pos[3];      /* 0x030 */
    s16   star_space;       /* 0x03C */
    u8    star_visible;     /* 0x03E */
    u8    _pad_star;        /* 0x03F */

    /* 0x040..0x06F: Bowser (48 bytes) */
    float bowser_pos[3];    /* 0x040 */
    float bowser_yaw;       /* 0x04C */
    float bowser_target[3]; /* 0x050 */
    u8    bowser_action;    /* 0x05C */
    u8    bowser_dice_val;  /* 0x05D */
    u8    bowser_steps_left;/* 0x05E */
    u8    bowser_flags;     /* 0x05F */
    float bowser_aim[3];    /* 0x060: minigame POV aim/reticle XYZ */
    u32   bowser_anim_frame;/* 0x06C */

    /* 0x070..0x12F: 4 Heroes (192 bytes) */
    BtlPlayer players[4];

    /* 0x130..0x13F: Minigame POV Arena (16 bytes) */
    float mg_arena_center[3];
    float mg_arena_radius;

    /* 0x140..0x1FF: Dynamic Hotspots / Traps / Hazards (192 bytes) */
    BtlHotspot hotspots[BTL_HOTSPOT_MAX];
} BowserLiveTelemetry; /* sizeof == 0x200 (512 bytes) */

extern BowserLiveTelemetry bowserLiveTelemetry;

/* Called once per frame from board/minigame main loop (read-only telemetry publisher). */
void BowserLiveTelemetryBoardTick(s16 bowserPieceMdl, s32 bowserWalking, s32 bowserDiceActive);
void BowserLiveTelemetryMgSet(u16 mgNo, const Vec *arenaCenter, float arenaRadius,
    const Vec *bowserPos, float bowserYaw, const Vec *bowserAim, u8 bowserFlags);
void BowserLiveTelemetryMgHeroSet(s32 idx, const Vec *pos, float yaw, u8 alive, u8 action);
void BowserLiveTelemetryHotspotSet(s32 slot, s16 id, u8 kind, u8 flags, const Vec *pos);

#endif
