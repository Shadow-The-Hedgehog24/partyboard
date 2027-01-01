/*
 * btl1_telemetry_patch.c - Drop-in BTL1 Telemetry Implementation for main.dol
 *
 * INTEGRATION INSTRUCTIONS FOR LEADER:
 * 1. Copy docs/btl1_telemetry_patch.h -> marioparty4-agy/include/game/bowser_telemetry.h
 * 2. Append this file's contents to marioparty4-agy/src/game/bowser_work.c
 *    (add #include "game/bowser_telemetry.h" and #include "game/board/main.h",
 *     "game/board/space.h", "game/board/star.h", "game/object.h").
 * 3. In marioparty4-agy/src/game/board/bowser_mode_board.c, inside BowserModeBoardSync()
 *    (and/or the per-frame board update hook), call:
 *        BowserLiveTelemetryBoardTick(
 *            bbs ? bbs->pieceMdl : -1,
 *            bbs ? bbs->walking : 0,
 *            (bbs && bbs->diceMdl[0] != -1) ? 1 : 0
 *        );
 * 4. Optional (for future Bowser-POV 3D minigames): call BowserLiveTelemetryMgSet()
 *    and BowserLiveTelemetryMgHeroSet() from each minigame's per-frame update!
 *
 * ZERO changes to BowserModeWork (0x00-0xDC) — 100% save-file and v2-compatible!
 */

#include "game/bowser_telemetry.h"
#include "game/bowser_mode.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/object.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include <string.h>

BowserLiveTelemetry bowserLiveTelemetry = {
    { 'B', 'T', 'L', '1' },
    BTL_VERSION,
    BTL_SIZE,
};

typedef char btlPlayerSizeCheck[(sizeof(BtlPlayer) == 0x30) ? 1 : -1];
typedef char btlHotspotSizeCheck[(sizeof(BtlHotspot) == 0x10) ? 1 : -1];
typedef char btlTotalSizeCheck[(sizeof(BowserLiveTelemetry) == BTL_SIZE) ? 1 : -1];

static Vec prevHeroPos[4];
static Vec prevBowserPos;

void BowserLiveTelemetryBoardTick(s16 bowserPieceMdl, s32 bowserWalking, s32 bowserDiceActive)
{
    BowserLiveTelemetry *t = &bowserLiveTelemetry;
    BowserModeWork *w = &bowserModeWork;
    Vec pos, spPos;
    s32 i, hSlot = 0;

    t->magic[0] = 'B';
    t->magic[1] = 'T';
    t->magic[2] = 'L';
    t->magic[3] = '1';
    t->version = BTL_VERSION;
    t->size = BTL_SIZE;
    t->frame++;
    t->overlay_id = (u16)omcurovl;
    t->board_id = GWSystem.board;
    t->board_custom = (u8)GWBoardCustomGet();
    t->mg_no = w->mg_no;

    if (w->phase == BOWSER_PHASE_MG_LIVE || w->phase == BOWSER_PHASE_MG_CANNON
        || w->phase == BOWSER_PHASE_MG_BOMB || w->phase == BOWSER_PHASE_MG_WAIT) {
        t->game_mode = BTL_MODE_MINIGAME;
    } else if (w->active || BoardSpaceCountGet(0) > 0) {
        t->game_mode = BTL_MODE_BOARD;
    } else {
        t->game_mode = BTL_MODE_MENU;
    }

    if (w->phase >= BOWSER_PHASE_PLAN && w->phase <= BOWSER_PHASE_MOVING) {
        t->active_player = 4; /* Bowser's turn */
    } else if (GWSystem.player_curr >= 0 && GWSystem.player_curr < 4) {
        t->active_player = (u8)GWSystem.player_curr;
    } else {
        t->active_player = 0xFF;
    }

    /* Active board camera */
    t->cam_pos[0] = boardCamera.pos.x;
    t->cam_pos[1] = boardCamera.pos.y;
    t->cam_pos[2] = boardCamera.pos.z;
    t->cam_target[0] = boardCamera.target.x;
    t->cam_target[1] = boardCamera.target.y;
    t->cam_target[2] = boardCamera.target.z;
    t->cam_fov = boardCamera.fov > 1.0f ? boardCamera.fov : 35.0f;

    /* Star position */
    t->star_space = w->star_space;
    if (w->star_space > 0 && BoardSpacePosGet(0, w->star_space, &spPos) == 0) {
        t->star_pos[0] = spPos.x;
        t->star_pos[1] = spPos.y + 110.0f;
        t->star_pos[2] = spPos.z;
        t->star_visible = 1;
    } else {
        t->star_visible = 0;
    }

    /* Bowser piece position & state */
    if (bowserPieceMdl >= 0) {
        Vec rot;
        BoardModelPosGet(bowserPieceMdl, &pos);
        BoardModelRotGet(bowserPieceMdl, &rot);
        t->bowser_pos[0] = pos.x;
        t->bowser_pos[1] = pos.y;
        t->bowser_pos[2] = pos.z;
        t->bowser_yaw = rot.y;
        t->bowser_flags = BTL_BFLAG_VISIBLE;
        if (bowserDiceActive) {
            t->bowser_action = (w->phase == BOWSER_PHASE_ROLL) ? BTL_ACT_DICE_SPINNING : BTL_ACT_DICE_HIT;
        } else if (bowserWalking || w->phase == BOWSER_PHASE_MOVING) {
            t->bowser_action = BTL_ACT_WALKING;
        } else if (pos.y > prevBowserPos.y + 6.0f) {
            t->bowser_action = BTL_ACT_JUMPING;
        } else {
            t->bowser_action = BTL_ACT_IDLE;
        }
        prevBowserPos = pos;
    } else if (w->space > 0 && BoardSpacePosGet(0, w->space, &spPos) == 0) {
        t->bowser_pos[0] = spPos.x;
        t->bowser_pos[1] = spPos.y;
        t->bowser_pos[2] = spPos.z;
        t->bowser_flags = BTL_BFLAG_VISIBLE;
        t->bowser_action = BTL_ACT_IDLE;
    } else {
        t->bowser_flags = 0;
    }
    t->bowser_dice_val = (u8)(w->dice[0] + w->dice[1] + w->dice[2] + w->dice4);
    t->bowser_steps_left = w->roll_left;
    t->bowser_anim_frame = t->frame;

    /* 4 Heroes: live world XYZ, facing yaw, jump height, dice state, walk steps */
    for (i = 0; i < 4; i++) {
        BtlPlayer *p = &t->players[i];
        PlayerState *gw = &GWPlayer[i];
        float dx, dz, dy;

        memset(p, 0, sizeof(*p));
        p->char_id = w->hero_char[i];
        p->space_curr = gw->space_curr;
        p->space_next = gw->space_next;
        p->spaces_left = (u8)(gw->roll > 0 ? gw->roll : 0);
        p->dice_val = p->spaces_left;
        p->dice_count = (gw->size == 2) ? 2 : 1;
        p->scale = (gw->size == 1) ? 0.55f : (gw->size == 2) ? 1.85f : 1.0f;

        if (BoardSpacePosGet(0, gw->space_curr, &spPos) == 0) {
            p->ground_y = spPos.y;
        }

        if (boardPlayerMdl[i] >= 0) {
            BoardPlayerPosGet(i, &pos);
            p->pos[0] = pos.x;
            p->pos[1] = pos.y;
            p->pos[2] = pos.z;
            p->yaw = BoardPlayerRotYGet(i);
            p->vel_y = pos.y - p->ground_y;
            p->flags = BTL_PFLAG_VISIBLE | BTL_PFLAG_ALIVE;
            if (gw->size == 2) {
                p->flags |= BTL_PFLAG_MEGA;
            } else if (gw->size == 1) {
                p->flags |= BTL_PFLAG_MINI;
            }
            if (gw->bowser_suit) {
                p->flags |= BTL_PFLAG_BOWSER_SUIT;
            }

            dx = pos.x - prevHeroPos[i].x;
            dz = pos.z - prevHeroPos[i].z;
            dy = pos.y - p->ground_y;
            if (BoardPlayerDiceJumpCheck(i)) {
                p->action = BTL_ACT_DICE_HIT;
            } else if (dy > 18.0f) {
                p->action = BTL_ACT_JUMPING;
            } else if (dx * dx + dz * dz > 1.5f) {
                p->action = BTL_ACT_WALKING;
            } else if (t->active_player == i && gw->roll == 0 && w->phase == BOWSER_PHASE_IDLE) {
                p->action = BTL_ACT_DICE_SPINNING;
            } else {
                p->action = BTL_ACT_IDLE;
            }
            p->anim_frame = (u16)(BoardPlayerMotionTimeGet(i) * 10.0f);
            prevHeroPos[i] = pos;
        } else if (BoardSpacePosGet(0, gw->space_curr, &spPos) == 0) {
            p->pos[0] = spPos.x;
            p->pos[1] = spPos.y;
            p->pos[2] = spPos.z;
            p->flags = BTL_PFLAG_VISIBLE | BTL_PFLAG_ALIVE;
        }
    }

    /* Publish secret traps & Thwomp as dynamic hotspots */
    memset(t->hotspots, 0, sizeof(t->hotspots));
    for (i = 0; i < BOWSER_TRAP_MAX && hSlot < BTL_HOTSPOT_MAX; i++) {
        if (w->trap_space[i] > 0 && BoardSpacePosGet(0, w->trap_space[i], &spPos) == 0) {
            t->hotspots[hSlot].id = w->trap_space[i];
            t->hotspots[hSlot].kind = BTL_HOT_TRAP;
            t->hotspots[hSlot].flags = w->trap_type[i];
            t->hotspots[hSlot].pos[0] = spPos.x;
            t->hotspots[hSlot].pos[1] = spPos.y;
            t->hotspots[hSlot].pos[2] = spPos.z;
            hSlot++;
        }
    }
    if (w->thwomp_space > 0 && hSlot < BTL_HOTSPOT_MAX
        && BoardSpacePosGet(0, w->thwomp_space, &spPos) == 0) {
        t->hotspots[hSlot].id = w->thwomp_space;
        t->hotspots[hSlot].kind = BTL_HOT_THWOMP;
        t->hotspots[hSlot].flags = 1;
        t->hotspots[hSlot].pos[0] = spPos.x;
        t->hotspots[hSlot].pos[1] = spPos.y;
        t->hotspots[hSlot].pos[2] = spPos.z;
        hSlot++;
    }
}

void BowserLiveTelemetryMgSet(u16 mgNo, const Vec *arenaCenter, float arenaRadius,
    const Vec *bowserPos, float bowserYaw, const Vec *bowserAim, u8 bowserFlags)
{
    BowserLiveTelemetry *t = &bowserLiveTelemetry;
    t->frame++;
    t->game_mode = BTL_MODE_MINIGAME;
    t->mg_no = mgNo;
    t->active_player = 4;
    if (arenaCenter) {
        t->mg_arena_center[0] = arenaCenter->x;
        t->mg_arena_center[1] = arenaCenter->y;
        t->mg_arena_center[2] = arenaCenter->z;
    }
    t->mg_arena_radius = arenaRadius > 10.0f ? arenaRadius : 900.0f;
    if (bowserPos) {
        t->bowser_pos[0] = bowserPos->x;
        t->bowser_pos[1] = bowserPos->y;
        t->bowser_pos[2] = bowserPos->z;
    }
    t->bowser_yaw = bowserYaw;
    if (bowserAim) {
        t->bowser_aim[0] = bowserAim->x;
        t->bowser_aim[1] = bowserAim->y;
        t->bowser_aim[2] = bowserAim->z;
    }
    t->bowser_flags = bowserFlags | BTL_BFLAG_VISIBLE;
    t->bowser_action = BTL_ACT_CELEBRATING;
}

void BowserLiveTelemetryMgHeroSet(s32 idx, const Vec *pos, float yaw, u8 alive, u8 action)
{
    BtlPlayer *p;
    if (idx < 0 || idx >= 4) {
        return;
    }
    p = &bowserLiveTelemetry.players[idx];
    if (pos) {
        p->pos[0] = pos->x;
        p->pos[1] = pos->y;
        p->pos[2] = pos->z;
    }
    p->yaw = yaw;
    p->flags = (u8)(BTL_PFLAG_VISIBLE | (alive ? BTL_PFLAG_ALIVE : 0));
    p->action = action;
    p->scale = 1.0f;
}

void BowserLiveTelemetryHotspotSet(s32 slot, s16 id, u8 kind, u8 flags, const Vec *pos)
{
    BtlHotspot *h;
    if (slot < 0 || slot >= BTL_HOTSPOT_MAX) {
        return;
    }
    h = &bowserLiveTelemetry.hotspots[slot];
    h->id = id;
    h->kind = kind;
    h->flags = flags;
    if (pos) {
        h->pos[0] = pos->x;
        h->pos[1] = pos->y;
        h->pos[2] = pos->z;
    }
}
