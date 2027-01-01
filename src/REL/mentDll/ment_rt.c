#include "port/ppcrecomp64.h"

double ment_RecompF1;

extern void ment_RecompInit(void);
extern u32 ment_f1_A4(RARGS);

void ObjectSetup(void)
{
    ment_RecompInit();
    ment_f1_A4(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}
