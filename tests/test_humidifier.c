#include "humidifier_policy.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    assert(humidifier_demand(44, true, false, 45, 50));
    assert(!humidifier_demand(45, true, false, 45, 50));
    assert(humidifier_demand(49, true, true, 45, 50));
    assert(!humidifier_demand(50, true, true, 45, 50));
    assert(!humidifier_demand(40, false, true, 45, 50));
    assert(!humidifier_demand(NAN, true, true, 45, 50));
    assert(!humidifier_demand(-1, true, true, 45, 50));
    assert(!humidifier_demand(101, true, true, 45, 50));
    assert(!humidifier_demand(40, true, true, 50, 45));
    puts("Humidifier policy tests passed");
}
