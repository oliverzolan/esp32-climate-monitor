#pragma once
#include <stdbool.h>

bool humidifier_demand(float humidity, bool valid, bool previous_on,
                       float on_below, float off_at);
