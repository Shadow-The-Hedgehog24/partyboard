#ifndef _GAME_CHARHOOK_H
#define _GAME_CHARHOOK_H

#include "dolphin.h"
#include "game/hu3d.h"

/* Canonical cross-rig character bone hook slots */
#define CHAR_HOOK_HAND_R 0
#define CHAR_HOOK_HAND_L 1
#define CHAR_HOOK_FOOT_R 2
#define CHAR_HOOK_FOOT_L 3
#define CHAR_HOOK_BODY   4
#define CHAR_HOOK_HEAD   5
#define CHAR_HOOK_MOUTH  6
#define CHAR_HOOK_MAX    7

/* Accessor for active character model ID (implemented in chrman.c) */
HU3DMODELID CharModelIdGet(s16 charNo);

/* Universal cross-rig bone-hook API (implemented in charhook.c) */
const char *CharHookNameGet(s32 charNo, s32 slot);
s32 CharHookAttach(s32 charNo, s32 slot, s16 propMdlId, Vec *posOfs, Vec *rotOfs);
void CharHookDetach(s32 charNo, s32 slot);
s32 CharHookMtxGet(s32 charNo, s32 slot, Mtx outMtx);
s32 CharHookPosGet(s32 charNo, s32 slot, Vec *outPos);

/* Query retargeted N64 minigame motion archive on disc (game = 1, 2, or 3; implemented in chrman.c) */
const char *CharN64MotFileGet(s32 charNo, s32 game);

#endif
