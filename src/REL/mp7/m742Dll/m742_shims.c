/* 2v2 thread: stand-ins for MP7 main.dol functions that MP4 lacks (game m742). */
#include "game/hu3d.h"
#include "game/disp.h"
#include "dolphin.h"
#include "math.h"

/* MP7 0x800A7FB0 = PSQUATNormalize: 4 floats; below the epsilon the result is all zero. */
void m742_QuatNormalize(f32 *src, f32 *dst)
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
