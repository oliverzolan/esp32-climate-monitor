#include "climate.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    assert(classify_humidity(60.0f, SENSOR_FAULT) == HUMIDITY_MIDDLE);
    assert(classify_humidity(40.0f, SENSOR_FAULT) == HUMIDITY_LOW);
    assert(classify_humidity(80.0f, SENSOR_FAULT) == HUMIDITY_HIGH);

    assert(classify_humidity(0.0f, SENSOR_FAULT) == HUMIDITY_LOW);
    assert(classify_humidity(49.99f, HUMIDITY_LOW) == HUMIDITY_LOW);
    assert(classify_humidity(50.0f, HUMIDITY_LOW) == HUMIDITY_MIDDLE);
    assert(classify_humidity(74.99f, HUMIDITY_MIDDLE) == HUMIDITY_MIDDLE);
    assert(classify_humidity(75.0f, HUMIDITY_MIDDLE) == HUMIDITY_HIGH);
    assert(classify_humidity(100.0f, SENSOR_FAULT) == HUMIDITY_HIGH);

    assert(classify_humidity(74.0f, HUMIDITY_HIGH) == HUMIDITY_HIGH);
    assert(classify_humidity(72.0f, HUMIDITY_HIGH) == HUMIDITY_HIGH);
    assert(classify_humidity(71.0f, HUMIDITY_HIGH) == HUMIDITY_MIDDLE);

    assert(classify_humidity(49.0f, HUMIDITY_MIDDLE) == HUMIDITY_MIDDLE);
    assert(classify_humidity(47.0f, HUMIDITY_MIDDLE) == HUMIDITY_MIDDLE);
    assert(classify_humidity(46.0f, HUMIDITY_MIDDLE) == HUMIDITY_LOW);

    assert(classify_humidity(40.0f, HUMIDITY_HIGH) == HUMIDITY_LOW);
    assert(classify_humidity(80.0f, HUMIDITY_LOW) == HUMIDITY_HIGH);

    assert(classify_humidity(-1.0f, HUMIDITY_LOW) == SENSOR_FAULT);
    assert(classify_humidity(101.0f, HUMIDITY_HIGH) == SENSOR_FAULT);
    assert(classify_humidity(NAN, HUMIDITY_MIDDLE) == SENSOR_FAULT);

    climate_status_t status = SENSOR_FAULT;
    status = classify_humidity(70.0f, status);
    assert(status == HUMIDITY_MIDDLE);
    status = classify_humidity(75.0f, status);
    assert(status == HUMIDITY_HIGH);
    status = classify_humidity(74.0f, status);
    assert(status == HUMIDITY_HIGH);
    status = classify_humidity(71.0f, status);
    assert(status == HUMIDITY_MIDDLE);

    printf("All climate tests passed\n");
    return 0;
}
