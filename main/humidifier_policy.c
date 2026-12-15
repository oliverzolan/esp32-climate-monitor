#include "humidifier_policy.h"
#include <math.h>

bool humidifier_demand(float humidity, bool valid, bool previous_on,
                       float on_below, float off_at)
{
    if (!valid || !isfinite(humidity) || humidity < 0 || humidity > 100 ||
        !isfinite(on_below) || !isfinite(off_at) ||
        on_below < 0 || off_at > 100 || on_below >= off_at) {
        return false;
    }
    return previous_on ? humidity < off_at : humidity < on_below;
}
