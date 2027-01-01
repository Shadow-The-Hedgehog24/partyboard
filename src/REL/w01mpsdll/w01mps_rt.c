#include "port/ppcrecomp64.h"

double w01mps_RecompF1;

extern void w01mps_RecompInit(void);
extern u32 w01mps_f1_30(RARGS);

void ObjectSetup(void)
{
    w01mps_RecompInit();
    w01mps_f1_30(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}
