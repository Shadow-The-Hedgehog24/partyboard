/* Air Farce (m756) heat haze hook. v17z202/203 skipped the haze screen copy and logged the
   camera to hunt the black screen; the real cause was the camera's far clip, which MP7 sets
   through the camera motion (hsfmotion.c, v17z204). The haze draws again like in MP7. */
#include "dolphin.h"

s32 m756_HazeSkip(void)
{
    return 0;
}
