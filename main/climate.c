#include "climate.h"

climate_status_t classify_humidity(float humidity, climate_status_t previous_status) {
    if (previous_status == HUMIDITY_HIGH &&
        humidity >= 72.0f && humidity <= 100.0f) {
        return HUMIDITY_HIGH;
    }

    if (previous_status == HUMIDITY_MIDDLE &&
        humidity >= 47.0f && humidity < 75.0f) {
        return HUMIDITY_MIDDLE;
    }

    if (humidity >= 75.0f && humidity <= 100.0f) {
        return HUMIDITY_HIGH;
    }

    if (humidity >= 50.0f && humidity < 75.0f) {
        return HUMIDITY_MIDDLE;
    }

    if (humidity >= 0.0f && humidity < 50.0f) {
        return HUMIDITY_LOW;
    }

    return SENSOR_FAULT;
}
