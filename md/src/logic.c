#include "logic.h"

void tickerInit(Ticker *k, u16 period)
{
    k->t = 0;
    k->period = period;
}

bool tickerStep(Ticker *k)
{
    if (++k->t < k->period) return false;
    k->t = 0;
    return true;
}
