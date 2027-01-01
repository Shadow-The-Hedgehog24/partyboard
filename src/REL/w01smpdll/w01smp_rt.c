#include "port/ppcrecomp64.h"

double w01smp_RecompF1;

extern void w01smp_RecompInit(void);
extern u32 w01smp_f1_30(RARGS);

void ObjectSetup(void)
{
    w01smp_RecompInit();
    w01smp_f1_30(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}
