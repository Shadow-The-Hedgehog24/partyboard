#include "../../../../include/mp6recomp.h"
extern void m632_SubMotionSet(s16 modelId, s16 motId, float weight);
extern void m632_SubMotionReset(s16 modelId);
extern void m632_SubMotionTimeSet(s16 modelId, float weight);
static inline uint32_t m632Thunk_SubMotionSet(RARGS) { m632_SubMotionSet((s16)a3, (s16)a4, (float)b1); return 0u; }
static inline uint32_t m632Thunk_SubMotionReset(RARGS) { m632_SubMotionReset((s16)a3); return 0u; }
static inline uint32_t m632Thunk_SubMotionTimeSet(RARGS) { m632_SubMotionTimeSet((s16)a3, (float)b1); return 0u; }
#undef Hu3DSubMotionSet
#undef Hu3DSubMotionReset
#undef Hu3DSubMotionTimeSet
#define Hu3DSubMotionSet m632Thunk_SubMotionSet
#define Hu3DSubMotionReset m632Thunk_SubMotionReset
#define Hu3DSubMotionTimeSet m632Thunk_SubMotionTimeSet
