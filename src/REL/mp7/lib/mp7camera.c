/* MP7 port (SHARED), v17z196: Mario Party 7's Hu3DCameraCreate defaults.
 *
 * Both games copy a default camera into each new camera. MP7's default (0x80254218 in MP7's
 * main.dol) has aspect 1.2 and upRot 0; MP4's defCamera has aspect 0.0 (MP4 games always call
 * Hu3DCameraPerspectiveSet afterwards). MP7 games that never set the perspective (Pogo-a-Go-Go,
 * Spray Anything and 16 more) got a projection with aspect 0 and drew no 3D at all, only the
 * sprites. mp7recomp.h maps Hu3DCameraCreate here. */
#define MP7_NO_REDIRECT
#include "game/hu3d.h"

void Mp7CameraCreate(s32 camBit)
{
    s16 i;

    Hu3DCameraCreate(camBit);
    for (i = 0; i < HU3D_CAM_MAX; i++) {
        if (camBit & (1 << i)) {
            Hu3DCamera[i].aspect = 1.2f;
            Hu3DCamera[i].upRot = 0.0f;
        }
    }
}
