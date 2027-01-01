#include "port/ppcrecomp64.h"

double mstory3_RecompF1;

extern void mstory3_RecompInit(void);
extern u32 mstory3_f1_36C(RARGS);

void ObjectSetup(void)
{
    mstory3_RecompInit();
    mstory3_f1_36C(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}
