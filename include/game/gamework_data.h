#ifndef _GAMEWORK_DATA_H
#define _GAMEWORK_DATA_H

#include "dolphin.h"
#include "game/flag.h"
#include "version.h"

// HACK: to prevent prototype errors
extern void
HuPadRumbleAllStop(void);

typedef struct player_config {
    s16 character;
    s16 pad_idx;
    s16 diff;
    s16 group;
    s16 iscom;
} PlayerConfig;

typedef struct system_state {
    /* 0x00 */ struct {
#ifdef TARGET_PC
        u8 PC_PADDING_00 : 6;
        u8 team : 1;
        u8 party : 1;
#else
        u8 party : 1;
        u8 team : 1;
#endif
    };
    /* 0x01 */ u8 diff_story;
    /* 0x02 */ union {
        struct {
#ifdef TARGET_PC
            u16 PC_PADDING_02 : 7;
            u16 save_mode : 2;
            u16 mess_speed : 2;
            u16 mg_list : 2;
            u16 show_com_mg : 1;
            u16 explain_mg : 1;
            u16 bonus_star : 1;
#else
            u16 bonus_star : 1;
            u16 explain_mg : 1;
            u16 show_com_mg : 1;
            u16 mg_list : 2;
            u16 mess_speed : 2;
            u16 save_mode : 2;
#endif
        };
        u16 bitfield2;
    };
    /* 0x04 */ u8 turn;
    /* 0x05 */ u8 max_turn;
    /* 0x06 */ u8 star_flag;
    /* 0x07 */ u8 star_total;
    /* 0x08 */ struct {
#ifdef TARGET_PC
        u8 board : 5;
        u8 star_pos : 3;
#else
        u8 star_pos : 3;
        u8 board : 5;
#endif
    };
    /* 0x09 */ s8 last5_effect;
    /* 0x0A */ s8 player_curr;
    /* 0x0B */ u8 storyCharBit;
    /* 0x0C */ s8 storyChar;
    /* 0x0E */ s16 block_pos;
    /* 0x10 */ u8 ATTRIBUTE_ALIGN(4) board_data[32];
    /* 0x30 */ u8 mess_delay;
    /* 0x31 */ struct {
#ifdef TARGET_PC
        u8 bowser_event : 4;
        u8 bowser_loss : 4;
#else
        u8 bowser_loss : 4;
        u8 bowser_event : 4;
#endif
    };
    /* 0x32 */ s8 lucky_value;
    /* 0x34 */ u16 mg_next;
    /* 0x36 */ s16 mg_type;
    /* 0x38 */ u16 unk_38;
    /* 0x3A */ u8 flag[3][16];
    /* 0x6A */ u8 unk_6A[0x72];
} SystemState; // 8018fcf8, sizeof 0xDC

typedef struct player_state {
    /* 0x00 */ union {
        struct {
#ifdef TARGET_PC
            u16 ticket_player : 6;
            u16 draw_ticket : 1;
            u16 auto_size : 2;
            u16 character : 4;
            u16 com : 1;
            u16 diff : 2;
#else
            u16 diff : 2;
            u16 com : 1;
            u16 character : 4;
            u16 auto_size : 2;
            u16 draw_ticket : 1;
            u16 ticket_player : 6;
#endif
        };
        u16 bitfield1;
    };
    /* 0x02 */ struct {
#ifdef TARGET_PC
        u8 PC_PADDING_02 : 4;
        u8 player_idx : 2;
        u8 spark : 1;
        u8 team : 1;
#else
        u8 team : 1;
        u8 spark : 1;
        u8 player_idx : 2;
#endif
    };
    /* 0x03 */ s8 handicap;
    /* 0x04 */ s8 port;
    /* 0x05 */ s8 items[3];
    /* 0x08 */ union {
        struct {
#ifdef TARGET_PC
            u16 PC_PADDING_08 : 3;
            u16 team_backup : 1;
            u16 bowser_suit : 1;
            u16 rank : 2;
            u16 num_dice : 2;
            u16 size : 2;
            u16 show_next : 1;
            u16 jump : 1;
            u16 moving : 1;
            u16 color : 2;
#else
            u16 color : 2;
            u16 moving : 1;
            u16 jump : 1;
            u16 show_next : 1;
            u16 size : 2;
            u16 num_dice : 2;
            u16 rank : 2;
            u16 bowser_suit : 1;
            u16 team_backup : 1;
#endif
        };
        u16 bitfield3;
    };
    /* 0x0A */ s8 roll;
    /* 0x0C */ s16 space_curr;
    /* 0x0E */ s16 space_prev;
    /* 0x10 */ s16 space_next;
    /* 0x12 */ s16 space_shock;
    /* 0x14 */ s8 blue_count;
    /* 0x15 */ s8 red_count;
    /* 0x16 */ s8 question_count;
    /* 0x17 */ s8 fortune_count;
    /* 0x18 */ s8 bowser_count;
    /* 0x19 */ s8 battle_count;
    /* 0x1A */ s8 mushroom_count;
    /* 0x1B */ s8 warp_count;
    /* 0x1C */ s16 coins;
    /* 0x1E */ s16 coins_mg;
    /* 0x20 */ s16 coins_total;
    /* 0x22 */ s16 coins_max;
    /* 0x24 */ s16 coins_battle;
    /* 0x26 */ s16 coin_collect;
    /* 0x28 */ s16 coin_win;
    /* 0x2A */ s16 stars;
    /* 0x2C */ s16 stars_max;
    /* 0x2E */ char unk_2E[2];
} PlayerState; // size of 0x30

typedef struct pause_backup_config {
#ifdef TARGET_PC
    u8 save_mode : 2;
    u8 mess_speed : 2;
    u8 mg_list : 2;
    u8 show_com_mg : 1;
    u8 explain_mg : 1;
#else
    u8 explain_mg : 1;
    u8 show_com_mg : 1;
    u8 mg_list : 2;
    u8 mess_speed : 2;
    u8 save_mode : 2;
#endif
} PauseBackupConfig;

typedef struct game_stat {
    /* 0x0 */ s16 unk_00;
    /* 0x2 */ u8 language;
    /* 0x3 */ u8 sound_mode;
    /* 0x4 */ s8 rumble;
    /* 0x5 */ u8 announcer;
    /* 0x6 */ u16 total_stars;
    /* 0x8 */ OSTime create_time;
    /* 0x10 */ u32 mg_custom[2];
    /* 0x18 */ u32 mg_avail[2];
    /* 0x20 */ u32 mg_record[15];
    /* 0x5C */ u8 board_win_count[9][8];
    /* 0xA4 */ u8 board_play_count[9];
    /* 0xAE */ u16 board_max_stars[9];
    /* 0xC0 */ u16 board_max_coins[9];
    /* 0xD2 */ u8 present[60];
    /* 0x10E */ struct {
#ifdef TARGET_PC
        u8 PC_PADDING_10E : 2;
        u8 musicAllF : 1;
        u8 customPackEnable : 1;
        u8 veryHardUnlock : 1;
        u8 open_w06 : 1;
        u8 party_continue : 1;
        u8 story_continue : 1;
#else
        u8 story_continue : 1;
        u8 party_continue : 1;
        u8 open_w06 : 1;
        u8 veryHardUnlock : 1;
        u8 customPackEnable : 1;
        u8 musicAllF : 1;
#endif
    };
    /* 0x10F */ PauseBackupConfig story_pause;
    /* 0x110 */ PauseBackupConfig party_pause;
} GameStat;

SHARED_SYM extern s16 GwLanguage;
SHARED_SYM extern s16 GwLanguageSave;

SHARED_SYM extern PlayerConfig GWPlayerCfg[4];
SHARED_SYM extern PlayerState GWPlayer[4];
SHARED_SYM extern SystemState GWSystem;
SHARED_SYM extern GameStat GWGameStat;

static inline s32
GWPlayerCfgGroupGet(s32 player)
{
    return GWPlayerCfg[player].group;
}

static inline s32
GWTeamGet(void)
{
    return GWSystem.team;
}

static inline s32
GWMGTypeGet(void)
{
    return GWSystem.mg_type;
}

static inline void
GWMGTypeSet(s32 type)
{
    GWSystem.mg_type = type;
}

static inline s32
GWPartyGet(void)
{
    return GWSystem.party;
}

static inline void
GWLanguageSet(s16 language)
{
    GWGameStat.language = language;
}

static inline s32
GWLanguageGet(void)
{
    return GWGameStat.language;
}

#define GW_ANNOUNCER_DEFAULT 0
#define GW_ANNOUNCER_MP1 1
#define GW_ANNOUNCER_MP2 2
#define GW_ANNOUNCER_MP3 3
#define GW_ANNOUNCER_MP4 4
#define GW_ANNOUNCER_MP5 5
#define GW_ANNOUNCER_MP6 6
#define GW_ANNOUNCER_MP7 7
#define GW_ANNOUNCER_ULTIMATE 8
#define GW_ANNOUNCER_MAX 9

s32
GWAnnouncerGet(void);
void
GWAnnouncerSet(s32 value);

static inline s32
GWRumbleGet(void)
{
    return GWGameStat.rumble;
}

static inline void
GWRumbleSet(s32 value)
{
    GWGameStat.rumble = value;
    if (value == 0) {
        HuPadRumbleAllStop();
    }
}

static inline s32
GWBonusStarGet(void)
{
    return GWSystem.bonus_star;
}

static inline s32
GWMGExplainGet(void)
{
    return GWSystem.explain_mg;
}

static inline void
GWMGExplainSet(s32 value)
{
    GWSystem.explain_mg = value;
}

static inline s32
GWMGShowComGet(void)
{
    return GWSystem.show_com_mg;
}

static inline void
GWMGShowComSet(s32 value)
{
    GWSystem.show_com_mg = value;
}

static inline s32
GWMGListGet(void)
{
    if (GWSystem.mg_list == 3) {
        GWSystem.mg_list = 0;
    }
    return GWSystem.mg_list;
}

static inline void
GWMGListSet(s32 value)
{
    GWSystem.mg_list = value;
}

static inline s32
GWMessSpeedGet(void)
{
    if (GWSystem.mess_speed == 3) {
        GWSystem.mess_speed = 1;
    }
    return GWSystem.mess_speed;
}

static inline void
GWMessSpeedSet(s32 value)
{
#if VERSION_NTSC
    GWSystem.mess_speed = value;
    switch (value) {
        case 0:
            GWSystem.mess_delay = 16;
            break;

        case 2:
            GWSystem.mess_delay = 48;
            break;

        default:
            GWSystem.mess_delay = 32;
            break;
    }
#else
    GWSystem.mess_speed = value;
    switch (value) {
        case 0:
            GWSystem.mess_delay = 32;
            break;

        case 2:
            GWSystem.mess_delay = 64;
            break;

        case 1:
            GWSystem.mess_delay = 48;
            break;

        default:
            GWSystem.mess_delay = 120;
            break;
    }
#endif
}

static inline void
GWSaveModeSet(s32 value)
{
    GWSystem.save_mode = value;
}

static inline s32
GWSaveModeGet(void)
{
    if (GWSystem.save_mode == 3) {
        GWSaveModeSet(1);
    }
    return GWSystem.save_mode;
}

static inline s32
GWBoardGet(void)
{
    return GWSystem.board;
}

/* Grand Canal: a ported board plays in an existing board's slot (GWSystem.board keeps that board's id,
   so every per-board table, the save file and Bowser Mode work unchanged). This spare save byte says
   which ported board, if any, is in the slot. It is saved with the game, so Continue works. */
#define GW_BOARD_CUSTOM_NONE 0
#define GW_BOARD_CUSTOM_GCANAL 1   /* Grand Canal (Mario Party 7 w01) in Toad's Midway Madness' slot */
#define GW_BOARD_CUSTOM_INFERNO 2  /* Bowser's Enchanted Inferno (Mario Party 7 w06), same slot, data/w76.bin (v17z98) */
#define GW_BOARD_CUSTOM_PAGODA 3   /* Pagoda Peak (Mario Party 7 w02), same slot, data/w72.bin (v17z110) */
#define GW_BOARD_CUSTOM_WINDMILL 4 /* Windmillville (Mario Party 7 w05), same slot, data/w73.bin (v17z124) */
#define GW_BOARD_CUSTOM_NEON 5     /* Neon Heights (Mario Party 7 w04), same slot, data/w74.bin (v17z124) */
#define GW_BOARD_CUSTOM_PYRAMID 6  /* Pyramid Park (Mario Party 7 w03), same slot, data/w75.bin (v17z124) */
/* v17z289: the six Mario Party 6 boards, same slot, data/w81.bin - w86.bin (tools make_w8x.py, MP6 w01-w06).
   Each archive holds day and night (W8_DAY / W8_NIGHT in w01Dll), so the time of day never swaps files. */
#define GW_BOARD_CUSTOM_TREETOP 7    /* Towering Treetop (Mario Party 6 w01), data/w81.bin */
#define GW_BOARD_CUSTOM_GADD 8       /* E. Gadd's Garage (Mario Party 6 w02), data/w82.bin */
#define GW_BOARD_CUSTOM_FAIRE 9      /* Faire Square (Mario Party 6 w03), data/w83.bin */
#define GW_BOARD_CUSTOM_SNOWFLAKE 10 /* Snowflake Lake (Mario Party 6 w04), data/w84.bin */
#define GW_BOARD_CUSTOM_CASTAWAY 11  /* Castaway Bay (Mario Party 6 w05), data/w85.bin */
#define GW_BOARD_CUSTOM_CLOCKWORK 12 /* Clockwork Castle (Mario Party 6 w06), data/w86.bin */
#define GW_BOARD_CUSTOM_MP6_FIRST GW_BOARD_CUSTOM_TREETOP
#define GW_BOARD_CUSTOM_MP6_LAST GW_BOARD_CUSTOM_CLOCKWORK
/* v17z124: was unk_6A[0x70], which is also the guest byte of character 6 (CHAR_GUEST_SAVE in chrman.c
   uses the last eight bytes), so the two overwrote each other */
#define GWBoardCustomGet() (GWSystem.unk_6A[0x61])
#define GWBoardCustomSet(value) (GWSystem.unk_6A[0x61] = (value))
/* any ported board in the slot, Mario Party 7 or 6 (v17z124: for the checks every port shares: CPU forks
   and shortest way to the Star, no MP4 orb spaces, star platform and shop scale from the node) */
#define GWBoardCustomIsPort() (GWBoardCustomGet() != GW_BOARD_CUSTOM_NONE)
/* v17z289: a Mario Party 7 board / a Mario Party 6 board in the slot */
#define GWBoardCustomIsMP7() (GWBoardCustomGet() >= GW_BOARD_CUSTOM_GCANAL && GWBoardCustomGet() <= GW_BOARD_CUSTOM_PYRAMID)
#define GWBoardCustomIsMP6() (GWBoardCustomGet() >= GW_BOARD_CUSTOM_MP6_FIRST && GWBoardCustomGet() <= GW_BOARD_CUSTOM_MP6_LAST)
/* the ports whose host uses Pagoda Peak's file layout (29 model, 30-34 idle, walk, talk, big, small gesture).
   v17z289: was ">= WINDMILL", which took in the Mario Party 6 boards too */
#define GWBoardCustomHostIsMP7() (GWBoardCustomGet() == GW_BOARD_CUSTOM_PAGODA || (GWBoardCustomGet() >= GW_BOARD_CUSTOM_WINDMILL && GWBoardCustomGet() <= GW_BOARD_CUSTOM_PYRAMID))

/* v17z289: Mario Party 6's time of day on a Mario Party 6 board (w01Dll Mp6Time*). Bit 7 = night,
   bits 0-6 = the turn whose start was last checked (so a board reloaded after a minigame or a Continue
   does not change the time twice). Saved with the game; the board select clears it (a new game starts by day). */
#define GW_MP6_TIME_NIGHT 0x80
#define GWMp6TimeGet() (GWSystem.unk_6A[0x65])
#define GWMp6TimeSet(value) (GWSystem.unk_6A[0x65] = (u8)(value))
#define GWMp6NightGet() ((GWSystem.unk_6A[0x65] & GW_MP6_TIME_NIGHT) != 0)
/* Mario Party 3 boards (Kyle 2026-12-16), same slot: 13-18 (7-12 are the Mario Party 6 boards'). The archive is
   data/w3N.bin (N = 1 + custom - 13), a picture board (board/mp3board.c) */
#define GW_BOARD_CUSTOM_MP3_FIRST 13
#define GW_BOARD_CUSTOM_CHILLY 13      /* Chilly Waters (Mario Party 3 board 1, ROM overlay 0x48), data/w31.bin */
#define GW_BOARD_CUSTOM_DEEPBLOOBER 14 /* Deep Bloober Sea (Mario Party 3 board 2, ROM overlay 0x49), data/w32.bin */
#define GW_BOARD_CUSTOM_SPINY 15       /* Spiny Desert (Mario Party 3 board 3, ROM overlay 0x4A), data/w33.bin */
#define GW_BOARD_CUSTOM_WOODY 16       /* Woody Woods (Mario Party 3 board 4, ROM overlay 0x4B), data/w34.bin */
#define GW_BOARD_CUSTOM_CREEPY 17      /* Creepy Cavern (Mario Party 3 board 5, ROM overlay 0x4C), data/w35.bin */
#define GW_BOARD_CUSTOM_WALUIGI 18     /* Waluigi's Island (Mario Party 3 board 6, ROM overlay 0x4D), data/w36.bin */
#define GW_BOARD_CUSTOM_MP3_LAST 18
/* Kyle 12-20: Mario Party 3's tutorial board as a seventh MP3 board, data/w37.bin (w01Dll mp3tut.c). 19-26 are the
   Mario Party 1 boards' and 27-32 the Mario Party 2 boards' (their threads), so it takes 33. Index 6 in every
   per-MP3-board table (GWBoardCustomMp3Index) */
#define GW_BOARD_CUSTOM_MP3_TUTORIAL 33
#define GW_BOARD_CUSTOM_MP3_NUM 7
#define GWBoardCustomMp3Index() (GWBoardCustomGet() == GW_BOARD_CUSTOM_MP3_TUTORIAL ? 6 : GWBoardCustomGet() - GW_BOARD_CUSTOM_MP3_FIRST)
#ifndef GWBoardCustomIsMP3 /* item3.h has the same one for when it comes first */
#define GWBoardCustomIsMP3() ((GWBoardCustomGet() >= GW_BOARD_CUSTOM_MP3_FIRST && GWBoardCustomGet() <= GW_BOARD_CUSTOM_MP3_LAST) || GWBoardCustomGet() == 33)
#endif
/* Mario Party 1 boards (MP1 boards thread 12-20), same slot: 19-26 (MP2 boards: 27-32). The archive is data/w4N.bin
   (N = 1 + custom - 19), a picture board like Mario Party 3's (board/mp3board.c, w01Dll mp1*.c) */
#define GW_BOARD_CUSTOM_MP1_FIRST 19
#define GW_BOARD_CUSTOM_DK 19      /* DK's Jungle Adventure (Mario Party board 1, ROM overlay 0x36), data/w41.bin */
#define GW_BOARD_CUSTOM_PEACH 20   /* Peach's Birthday Cake (0x37), data/w42.bin */
#define GW_BOARD_CUSTOM_YOSHI 21   /* Yoshi's Tropical Island (0x38), data/w43.bin */
#define GW_BOARD_CUSTOM_WARIO 22   /* Wario's Battle Canyon (0x39), data/w44.bin */
#define GW_BOARD_CUSTOM_LUIGI 23   /* Luigi's Engine Room (0x3A), data/w45.bin */
#define GW_BOARD_CUSTOM_MARIO 24   /* Mario's Rainbow Castle (0x3B), data/w46.bin */
#define GW_BOARD_CUSTOM_MAGMA 25   /* Bowser's Magma Mountain (0x3C), data/w47.bin */
#define GW_BOARD_CUSTOM_ETERNAL 26 /* Eternal Star (0x3D), data/w48.bin */
#define GW_BOARD_CUSTOM_MP1_LAST 26
#define GWBoardCustomIsMP1() (GWBoardCustomGet() >= GW_BOARD_CUSTOM_MP1_FIRST && GWBoardCustomGet() <= GW_BOARD_CUSTOM_MP1_LAST)
/* Mario Party 2 boards (MP2 boards thread 12-20): 27-32, data/w5N.bin (N = 1 + custom - 27), picture boards too
   (w01Dll mp2*.c) */
#define GW_BOARD_CUSTOM_MP2_FIRST 27
#define GW_BOARD_CUSTOM_WESTERN 27    /* Western Land (Mario Party 2, ROM board overlay 0x3E), data/w51.bin */
#define GW_BOARD_CUSTOM_PIRATE 28     /* Pirate Land (0x41), data/w52.bin */
#define GW_BOARD_CUSTOM_HORROR 29     /* Horror Land (0x43), data/w53.bin */
#define GW_BOARD_CUSTOM_SPACE 30      /* Space Land (0x45), data/w54.bin */
#define GW_BOARD_CUSTOM_MYSTERY 31    /* Mystery Land (0x47), data/w55.bin */
#define GW_BOARD_CUSTOM_BOWSERLAND 32 /* Bowser Land (0x49), data/w56.bin */
#define GW_BOARD_CUSTOM_MP2_LAST 32
#define GWBoardCustomIsMP2() (GWBoardCustomGet() >= GW_BOARD_CUSTOM_MP2_FIRST && GWBoardCustomGet() <= GW_BOARD_CUSTOM_MP2_LAST)
/* Mario Party 5 boards (MP5 boards thread 12-21): 34-40, data/w6N.bin (N = 1 + custom - 34, tools/mp5/make_w6n.py from
   MP5's w0N.bin), 3D boards like Mario Party 6's: the MP4 board engine with MP5's own board events on top
   (w01Dll mp5*.c, dll/w01mp5dll.rel) */
#define GW_BOARD_CUSTOM_MP5_FIRST 34
#define GW_BOARD_CUSTOM_TOYDREAM 34        /* Toy Dream (Mario Party 5 w01), data/w61.bin */
#define GW_BOARD_CUSTOM_RAINBOWDREAM 35    /* Rainbow Dream (w02), data/w62.bin */
#define GW_BOARD_CUSTOM_PIRATEDREAM 36     /* Pirate Dream (w03), data/w63.bin */
#define GW_BOARD_CUSTOM_UNDERSEADREAM 37   /* Undersea Dream (w04), data/w64.bin */
#define GW_BOARD_CUSTOM_FUTUREDREAM 38     /* Future Dream (w05), data/w65.bin */
#define GW_BOARD_CUSTOM_SWEETDREAM 39      /* Sweet Dream (w06), data/w66.bin */
#define GW_BOARD_CUSTOM_BOWSERNIGHTMARE 40 /* Bowser's Nightmare (w07), data/w67.bin */
#define GW_BOARD_CUSTOM_MP5_LAST 40
#define GWBoardCustomIsMP5() (GWBoardCustomGet() >= GW_BOARD_CUSTOM_MP5_FIRST && GWBoardCustomGet() <= GW_BOARD_CUSTOM_MP5_LAST)
#define GWBoardCustomMp5Index() (GWBoardCustomGet() - GW_BOARD_CUSTOM_MP5_FIRST)
/* Mario Party Superstars boards (MPS boards thread 12-23): 45-49, data/w9N.bin (N = 5 + custom - 45), real 3D boards
   (board/mpsboard.c, w01Dll mps*.c, dll/w01mpsdll.rel). 41-44 are kept for the Super Mario Party boards. */
#define GW_BOARD_CUSTOM_MPS_FIRST 45
#define GW_BOARD_CUSTOM_MPS_YOSHI 45  /* Yoshi's Tropical Island (Superstars bd04), data/w95.bin */
#define GW_BOARD_CUSTOM_MPS_PEACH 46  /* Peach's Birthday Cake (bd01), data/w96.bin */
#define GW_BOARD_CUSTOM_MPS_SPACE 47  /* Space Land (bd02), data/w97.bin */
#define GW_BOARD_CUSTOM_MPS_HORROR 48 /* Horror Land (bd05), data/w98.bin */
#define GW_BOARD_CUSTOM_MPS_WOODY 49  /* Woody Woods (bd03), data/w99.bin */
#define GW_BOARD_CUSTOM_MPS_LAST 49
#define GWBoardCustomIsMPS() (GWBoardCustomGet() >= GW_BOARD_CUSTOM_MPS_FIRST && GWBoardCustomGet() <= GW_BOARD_CUSTOM_MPS_LAST)
#define GWBoardCustomMpsIndex() (GWBoardCustomGet() - GW_BOARD_CUSTOM_MPS_FIRST)
/* Super Mario Party boards (12-23): 41-44, data/w9N.bin, 3D boards on the MP4 board engine (w01Dll smp*.c,
   dll/w01smpdll.rel, game/board/smpboard.h) */
#define GW_BOARD_CUSTOM_SMP_FIRST 41
#define GW_BOARD_CUSTOM_WHOMPRUINS 41  /* Whomp's Domino Ruins (Super Mario Party Map11), data/w91.bin */
#define GW_BOARD_CUSTOM_POWDERKEG 42   /* King Bob-omb's Powderkeg Mine (Map21), data/w92.bin */
#define GW_BOARD_CUSTOM_MEGAFRUIT 43   /* Megafruit Paradise (Map31), data/w93.bin */
#define GW_BOARD_CUSTOM_TANTALIZING 44 /* Kamek's Tantalizing Tower (Map41), data/w94.bin */
#define GW_BOARD_CUSTOM_SMP_LAST 44
#define GWBoardCustomIsSMP() (GWBoardCustomGet() >= GW_BOARD_CUSTOM_SMP_FIRST && GWBoardCustomGet() <= GW_BOARD_CUSTOM_SMP_LAST)
#define GWBoardCustomSmpIndex() (GWBoardCustomGet() - GW_BOARD_CUSTOM_SMP_FIRST)
/* Super Mario Party Jamboree boards (Dec 30 build): 50-56, data/wa1.bin - wa7.bin, dll/w01smjdll.rel */
#define GW_BOARD_CUSTOM_SMJ_FIRST 50
#define GW_BOARD_CUSTOM_SMJ_GOOMBA 50   /* Goomba Lagoon, data/wa1.bin */
#define GW_BOARD_CUSTOM_SMJ_WESTERN 51  /* Western Land (Jamboree), data/wa2.bin */
#define GW_BOARD_CUSTOM_SMJ_CASTLE 52   /* Mario's Rainbow Castle (Jamboree), data/wa3.bin */
#define GW_BOARD_CUSTOM_SMJ_RACEWAY 53  /* Roll 'em Raceway, data/wa4.bin */
#define GW_BOARD_CUSTOM_SMJ_GALLERIA 54 /* Rainbow Galleria, data/wa5.bin */
#define GW_BOARD_CUSTOM_SMJ_KEEP 55     /* King Bowser's Keep, data/wa6.bin */
#define GW_BOARD_CUSTOM_SMJ_WIGGLER 56  /* Mega Wiggler's Tree Party, data/wa7.bin */
#define GW_BOARD_CUSTOM_SMJ_LAST 56
#define GWBoardCustomIsSMJ() (GWBoardCustomGet() >= GW_BOARD_CUSTOM_SMJ_FIRST && GWBoardCustomGet() <= GW_BOARD_CUSTOM_SMJ_LAST)
#define GWBoardCustomSmjIndex() (GWBoardCustomGet() - GW_BOARD_CUSTOM_SMJ_FIRST)
SHARED_SYM extern s32 partyVictoryCeremonyFlag;
/* counted for their bonus Stars (mstory3Dll/smp_bonus.c), saved in board_data[24-31]: spaces moved * 64 + minigames won */
#define GWSMPSTAT_MOVEMAX 1023
#define GWSmpStat(player) (((u16*)&GWSystem.board_data[24])[(player)])
#define GWSmpStatMoves(player) (GWSmpStat(player) >> 6)
#define GWSmpStatWins(player) (GWSmpStat(player) & 0x3F)
static inline void
GWSmpStatAdd(s32 player, s32 moves, s32 wins)
{
    moves += GWSmpStatMoves(player);
    wins += GWSmpStatWins(player);
    if (moves > GWSMPSTAT_MOVEMAX) {
        moves = GWSMPSTAT_MOVEMAX;
    }
    if (wins > 0x3F) {
        wins = 0x3F;
    }
    GWSmpStat(player) = (moves << 6) | wins;
}
/* a picture board (Mario Party 1, 2 or 3): no MP4 shop / Lottery / Boo house, the board's own events */
#define GWBoardCustomIsPic() (GWBoardCustomIsMP3() || GWBoardCustomIsMP1() || GWBoardCustomIsMP2())

/* v17z405: Kyle's MP3 title cards (384x204) for the board intro and the pause screen, w3N.bin file 108
   (add_mp3select.py); v17z406: all six have one (Creepy Cavern's came); v17z430: all six MP2 boards too;
   v17z431: all eight MP1 boards too (full composited logo in 99/108 + separate intro layers in 113/114). */
#define BOARD_MP3_CARD_FILE 108
#define BOARD_MP1_LOGO_BG_FILE 113
#define BOARD_MP1_LOGO_FG_FILE 114
#define BoardMp3CardHas() (GWBoardCustomIsMP3() || GWBoardCustomIsMP2() || GWBoardCustomIsMP1() || GWBoardCustomIsMPS() || GWBoardCustomIsSMJ())

/* v17z124 (Kyle): the star style picked in the board select for a Mario Party 7 board.
   MP4: the star costs 20 coins at one of the board's star spaces and moves when bought (Mario Party 4's rule).
   MP7: the board's own rule from Mario Party 7. Saved with the game; a new game starts as MP4. */
#define GW_STAR_STYLE_MP4 0
#define GW_STAR_STYLE_MP7 1
#define GWStarStyleGet() (GWSystem.unk_6A[0x60])
#define GWStarStyleSet(value) (GWSystem.unk_6A[0x60] = (value))
/* v17z126: a board played without Mario Party 4's star (no star to show, buy or move): Pyramid Park in the MP7 style */
#define GWBoardStarHiddenCheck() (((GWBoardCustomGet() == GW_BOARD_CUSTOM_PYRAMID || GWBoardCustomGet() == GW_BOARD_CUSTOM_NEON) && GWStarStyleGet() == GW_STAR_STYLE_MP7) || GWBoardCustomGet() == GW_BOARD_CUSTOM_SNOWFLAKE || GWBoardCustomGet() == GW_BOARD_CUSTOM_CASTAWAY /* v17z293: DK sells the Star */ || GWBoardCustomGet() == GW_BOARD_CUSTOM_CLOCKWORK /* v17z294: DK by day, Bowser by night */ || GWBoardCustomGet() == GW_BOARD_CUSTOM_FAIRE /* v17z296: the Star Exchange */ || GWBoardCustomGet() == GW_BOARD_CUSTOM_ETERNAL /* MP1 thread 12-21: seven Baby Bowsers hold the Stars */) /* v17z127: Neon Heights MP7 style too (the Star is in a chest) */

/* Minigame filter (Kyle): MP4 only / MP7 only / All, picked on the game settings card. Saved with the
   game as value + 1, so 0 (a new or older save, Story Mode) means All. The roulette reads the copy in
   RAM (Mp7MgFilterGet, objsub.c); board start copies this byte there. */
#define GWMgFilterGet() (GWSystem.unk_6A[0x62] ? (s32)GWSystem.unk_6A[0x62] - 1 : MP7MG_FILTER_ALL)
#define GWMgFilterSet(value) (GWSystem.unk_6A[0x62] = (u8)((value) + 1))
#define GWMgFilterClear() (GWSystem.unk_6A[0x62] = 0)
/* Rules (Kyle): which game's board rules every board plays by, picked on settings page 2: 4 = Mario Party 4,
   7 = Mario Party 7 (more games slot in by their number). Saved with the game; 0 (new or older save,
   Story Mode) reads as 4. */
#define GWRulesGet() (GWSystem.unk_6A[0x63] ? (s32)GWSystem.unk_6A[0x63] : 4)
#define GWRulesSet(game) (GWSystem.unk_6A[0x63] = (u8)(game))
#define GWRulesClear() (GWSystem.unk_6A[0x63] = 0)
/* Items (Kyle 2026-12-11): which game's items a party plays with, picked on settings page 2: 4 = Mario Party 4
   items, 7 = Mario Party 7 orbs (board/orb.c). Same numbering as Rules so other games can slot in. Saved with
   the game; 0 (new or older save, Story Mode) reads as 4. */
#define GW_ITEMS_MP4 4
#define GW_ITEMS_MP6 6 /* v17z316 Mario Party 6 orbs */
#define GW_ITEMS_MP7 7
#define GWItemsGet() (GWSystem.unk_6A[0x64] ? (s32)GWSystem.unk_6A[0x64] : GW_ITEMS_MP4)
#define GWItemsSet(game) (GWSystem.unk_6A[0x64] = (u8)(game))
#define GWItemsClear() (GWSystem.unk_6A[0x64] = 0)
/* v17z330: more games' items (Kyle 2026-12-16), same numbering; 8 = Mario Party 4 Deluxe */
#define GW_ITEMS_MP3 3
#define GW_ITEMS_MP6 6
#define GW_ITEMS_MP4DX 8
/* Item Style (Kyle 2026-12-16, settings page 2): how players get their items, apart from which items they are.
   Shop: buy from the shop's list (Mario Party 4). Orb Hut: pick one of three (Mario Party 7). Capsule Machine:
   handed out at random (Mario Party 5). Saved with the game in unk_6A[0x66] (0x65 is the Mario Party 6 boards'
   day/night byte); 0 (new or older save, Story Mode) reads as the style the items came with: Orb Hut for
   Mario Party 6 and 7 orbs, Capsule Machine for Mario Party 5 capsules, Shop for the rest. */
#define GW_ITEM_STYLE_SHOP 1
#define GW_ITEM_STYLE_ORBHUT 2
#define GW_ITEM_STYLE_CAPSULE 3
#define GWItemStyleGet() (GWSystem.unk_6A[0x66]                                            ? (s32)GWSystem.unk_6A[0x66] \
                          : (GWItemsGet() == GW_ITEMS_MP7 || GWItemsGet() == GW_ITEMS_MP6) ? GW_ITEM_STYLE_ORBHUT       \
                          : (GWItemsGet() == 5)                                            ? GW_ITEM_STYLE_CAPSULE      \
                                                                                           : GW_ITEM_STYLE_SHOP)
#define GWItemStyleSet(style) (GWSystem.unk_6A[0x66] = (u8)(style))
#define GWItemStyleClear() (GWSystem.unk_6A[0x66] = 0)
/* Special Dice (Kyle 2026-12-21, settings page 2): MP1's Mushroom / Poisonous Mushroom Special Dice Block,
   separate from Items so it can be toggled on any board. Saved in unk_6A[0x67]: 0 = default (On on MP1 boards
   or under MP1 items, Off otherwise), 1 = Off, 2 = On. */
#define GW_SPECIAL_DICE_OFF 1
#define GW_SPECIAL_DICE_ON 2
#define GWSpecialDiceGet() (GWSystem.unk_6A[0x67]                         ? (s32)GWSystem.unk_6A[0x67] \
                            : (GWBoardCustomIsMP1() || GWItemsGet() == 1) ? GW_SPECIAL_DICE_ON         \
                                                                          : GW_SPECIAL_DICE_OFF)
#define GWSpecialDiceSet(value) (GWSystem.unk_6A[0x67] = (u8)(value))
#define GWSpecialDiceClear() (GWSystem.unk_6A[0x67] = 0)
/* Orbs thrown on spaces (board/orb.c, ORB_MASU_MAX = 44 entries of 2 bytes in unk_6A[0x00..0x57]): space id
   (1-255, 0 = free) and orb id | owner << 6; then one lasting-effect byte per player (unk_6A[0x58..0x5B]:
   effect << 4 | turns left). unk_6A[0x5C..0x5F] and [0x68..0x69] are still free
   (0x65: the Mario Party 6 boards' day/night byte, 0x66: GWItemStyleGet, 0x67: GWSpecialDiceGet). */
#define GWOrbMasuSpace(i) (GWSystem.unk_6A[(i) * 2])
#define GWOrbMasuInfo(i) (GWSystem.unk_6A[(i) * 2 + 1])
#define GWOrbEffect(player) (GWSystem.unk_6A[0x58 + (player)])

static inline s32
GWPlayerCurrGet(void)
{
    return GWSystem.player_curr;
}

static inline s32
GWStoryCharGet(void)
{
    return GWSystem.storyChar;
}

static inline void
GWStoryCharSet(s32 storyChar)
{
    GWSystem.storyChar = storyChar;
}

static inline s32
GWPlayerTeamGet(s32 player)
{
    return GWPlayer[player].team;
}

static inline s32
GWPlayerHandicapGet(s32 player)
{
    return GWPlayer[player].handicap;
}

static inline s32
GWLuckyValueGet(void)
{
    return GWSystem.lucky_value;
}

static inline void
GWLuckyValueSet(s32 value)
{
    GWSystem.lucky_value = value;
}

static inline s16
GWPlayerCoinBattleGet(s32 player)
{
    return GWPlayer[player].coins_battle;
}

static inline s16
GWPlayerCoinCollectGet(s32 player)
{
    return GWPlayer[player].coin_collect;
}

static inline void
GWPlayerCoinCollectSet(s32 player, s16 value)
{
    GWPlayer[player].coin_collect = value;
}

static inline s16
GWPlayerCoinWinGet(s32 player)
{
    return GWPlayer[player].coin_win;
}

static inline void
GWPlayerCoinWinSet(s32 player, s16 value)
{
    if (_CheckFlag(FLAG_ID_MAKE(1, 12)) == 0) {
        GWPlayer[player].coin_win = value;
    }
}

#define GWPlayerCoinWinAdd(player, value) GWPlayerCoinWinSet((player), GWPlayerCoinWinGet((player)) + (value))
#define GWPlayerCoinCollectAdd(player, value) GWPlayerCoinCollectSet((player), (s32)GWPlayerCoinCollectGet((player)) + (value))

#endif
