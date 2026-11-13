#pragma once

typedef enum {
    HUMIDITY_LOW,
    HUMIDITY_MIDDLE,
    HUMIDITY_HIGH,
    SENSOR_FAULT,
} climate_status_t;

climate_status_t classify_humidity(float humidity, climate_status_t previous_status);
