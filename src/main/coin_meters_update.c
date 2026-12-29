#include "coin.h"

void coin_meters_update(void)
{
    coin_meter_update(0);
    if (!coin_state.common)
        coin_meter_update(1);
}
