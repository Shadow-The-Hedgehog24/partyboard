/* Bowser games thread (2026-12-08): Funderwall (m764) copies MP7's HuPadDStkDown (d-pad pressed this frame)
 * into its per-player pad snapshot every frame but never reads that byte back. MP4's pad.c has no such
 * array, so the REL carries a zeroed one of its own. */
#include "dolphin/types.h"

u8 HuPadDStkDown[4];
