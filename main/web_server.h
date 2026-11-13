#pragma once

#include <stdbool.h>
#include "climate.h"

void web_server_start(void);
void web_server_update(float temperature_c, float humidity, climate_status_t status, bool valid);
