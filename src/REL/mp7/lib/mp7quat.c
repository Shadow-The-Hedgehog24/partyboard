/* v17z229: MP7 main.dol 0x800A7FB0 is PSQUATNormalize (four floats): every call in the ported games
 * normalizes a quaternion straight after PSQUATMultiply (Mad Props m751, m747, Spray Anything m722,
 * Bumper Crop m739, m742, m781). The duel/battle and 1v3 glue took it for a 3D vector normalize, so
 * x, y, z were scaled to length 1 while w stayed: every turn tipped the rotation by up to 180
 * degrees (Mad Props: the craft stands perpendicular to the water and steers badly).
 * Same as the Dolphin SDK: below the epsilon the result is all zero. */
#include "dolphin.h"
#include "math.h"

void Mp7QuatNormalize(f32 *src, f32 *dst)
{
    f32 mag;

    if (src == NULL || dst == NULL) {
        return;
    }
    mag = src[0] * src[0] + src[1] * src[1] + src[2] * src[2] + src[3] * src[3];

    if (mag < 0.00001f) {
        dst[0] = dst[1] = dst[2] = dst[3] = 0.0f;
    }
    else {
        mag = 1.0f / sqrtf(mag);
        dst[0] = src[0] * mag;
        dst[1] = src[1] * mag;
        dst[2] = src[2] * mag;
        dst[3] = src[3] * mag;
    }
}
