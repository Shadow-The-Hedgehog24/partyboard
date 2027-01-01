/* v17z228: MP7's motion end check, for recompiled MP7 code and the MP7 library.
 *
 * MP7 (like MP6, decomp hsfmotion.c) answers Hu3DMotionEndCheck with the motion's END FRAME:
 *     forward:  motWork.end   <= time + 0.0001
 *     reverse:  time <= motWork.start + 0.0001
 * MP4 compares the time with the motion's full length (and 0 when reversed). MP7 games often play
 * only a part of a motion (Hu3DMotionStartEndSet / Hu3DMotionShiftStartEndSet) and then wait for
 * it to end: in MP4 the time stops at the part's end and never reaches the full length, so the
 * game waits forever (Bumper Crop players stuck bending over the crop, Wheel of Woe's wheel and
 * Chain Chomps never moving on). mp7base.h sends every Hu3DMotionEndCheck of MP7 code here;
 * lib/mp7charmap.c does the same for CharMotionEndCheck. */
#define MP7_MOTEND_MP4 /* this file calls MP4's own Hu3DMotionEndCheck */
#include "mp7/mp7compat.h"

s32 Mp7MotionEndCheck(s16 modelId)
{
    HU3DMODEL *modelP;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return 1;
    }
    modelP = &Hu3DData[modelId];
    if (modelP->hsf == NULL) {
        return 1; /* dead model */
    }
    if (modelP->motId == HU3D_MOTID_NONE) {
        return Hu3DMotionEndCheck(modelId);
    }
    if (!(modelP->motAttr & HU3D_MOTATTR_REV)) {
        return modelP->motWork.end <= modelP->motWork.time + 0.0001f;
    }
    return modelP->motWork.time <= modelP->motWork.start + 0.0001f;
}
