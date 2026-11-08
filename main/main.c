#include <stdint.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "dht.h"
#include "esp_err.h"
#include "soc/gpio_num.h"

#define GREEN_LED GPIO_NUM_23
#define YELLOW_LED GPIO_NUM_22
#define RED_LED GPIO_NUM_2

typedef enum {
    HUMIDITY_LOW,
    HUMIDITY_MIDDLE,
    HUMIDITY_HIGH,
    SENSOR_FAULT,
} climate_status_t;

static climate_status_t classify_humidity(float humidity, climate_status_t previous_status) {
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

static void update_leds(climate_status_t status) {

    switch (status) {
        case HUMIDITY_HIGH:
            gpio_set_level(GREEN_LED, 1);
            gpio_set_level(YELLOW_LED, 0);
            gpio_set_level(RED_LED, 0);
            break;
        
        case HUMIDITY_MIDDLE:
            gpio_set_level(YELLOW_LED, 1);
            gpio_set_level(RED_LED, 0);
            gpio_set_level(GREEN_LED, 0);
            break;

        case HUMIDITY_LOW:
            gpio_set_level(RED_LED, 1);
            gpio_set_level(YELLOW_LED, 0);
            gpio_set_level(GREEN_LED, 0);
            break;
        
        case SENSOR_FAULT:
            gpio_set_level(RED_LED, 1);
            gpio_set_level(YELLOW_LED, 1);
            gpio_set_level(GREEN_LED, 1);
            break;
        
        default:
            printf("something is wong :(");
            break;
    }
}

void LED_INIT_OUTPUTS(void){
    uint64_t pin_mask = ((1ULL << GREEN_LED) | (1ULL << YELLOW_LED) | (1ULL << RED_LED));

    gpio_config_t io_conf = {
        .pin_bit_mask = pin_mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&io_conf);
}

void app_main(void)
{
    unsigned int counter = 0;
    LED_INIT_OUTPUTS();
    climate_status_t status = SENSOR_FAULT;

    // settle the sensor
    vTaskDelay(pdMS_TO_TICKS(1500));

    while(1) {
        float humidity = 0.0f;
        float temperature = 0.0f;
        esp_err_t result = dht_read_float_data(
            DHT_TYPE_DHT11, GPIO_NUM_15, &humidity, &temperature);

        long long uptime_ms = esp_timer_get_time() / 1000;
        printf("Counter: %u | Uptime: %lld ms\n", counter, uptime_ms);

        if (result == ESP_OK) {
            printf("Temperature: %.1f F | Humidity: %.1f %%RH | Status: %d\n",
            temperature * 9.0f / 5.0f + 32.0f, humidity, status);
            status = classify_humidity(humidity, (int)status);
        } else {
            printf("DHT11 read failed: %s\n", esp_err_to_name(result));
            status = SENSOR_FAULT;
        }

        update_leds(status);
        counter++;
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
