#pragma once
#include <stdbool.h>

void humidifier_start(void);
void humidifier_update(float humidity, bool valid);
