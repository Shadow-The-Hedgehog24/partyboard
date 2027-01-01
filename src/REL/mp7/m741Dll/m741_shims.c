/* 2v2 thread: stand-ins for MP7 main.dol functions that MP4 lacks (game m741). */
#include "game/hu3d.h"
#include "game/disp.h"
#include "dolphin.h"
#include "math.h"

void m741_MotionAttrSet(s16 motId, u16 attr)
{
    if (motId < 0 || motId >= HU3D_MOTION_MAX) {
        return;
    }
    Hu3DMotion[motId].attr |= attr;
}
