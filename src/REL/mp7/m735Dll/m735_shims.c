/* 2v2 thread: stand-ins for MP7 main.dol functions that MP4 lacks (game m735). */
#include "game/hu3d.h"
#include "game/disp.h"
#include "dolphin.h"
#include "math.h"

/* MP7 keeps layer hooks per camera; MP4 has one set, the hook reads Hu3DCameraNo itself. */
void m735_CameraLayerHookSet(s16 camBit, s16 layer, HU3DLAYERHOOK hook)
{
    Hu3DLayerHookSet(layer, hook);
}

void m735_CameraLayerHookReset(s16 camBit, s16 layer)
{
    Hu3DLayerHookSet(layer, NULL);
}
