#include "port/ppcrecomp64.h"

double result_RecompF1;

extern void result_RecompInit(void);
extern u32 result_f1_0(RARGS);

void ObjectSetup(void)
{
    result_RecompInit();
    result_f1_0(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}
