#include "port/ppcrecomp64.h"

double w01smj_RecompF1;

extern void w01smj_RecompInit(void);
extern u32 w01smj_f1_30(RARGS);

void ObjectSetup(void)
{
    w01smj_RecompInit();
    w01smj_f1_30(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}
