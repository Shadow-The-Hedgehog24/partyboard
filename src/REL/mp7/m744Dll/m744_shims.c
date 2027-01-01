/* 2v2 thread: stand-ins for MP7 main.dol functions that MP4 lacks (game m744). */
#include "game/hu3d.h"
#include "game/disp.h"
#include "dolphin.h"
#include "math.h"

/* MP7 sets one global ambient colour; MP4 models keep their own. */
void m744_AmbColorSet(f32 r, f32 g, f32 b)
{
}
