#include "leds.h"

#include <stdint.h>
#include <stdio.h>
#include "driver/gpio.h"

#define GREEN_LED GPIO_NUM_23
#define YELLOW_LED GPIO_NUM_22
#define RED_LED GPIO_NUM_2

void leds_init(void){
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

void update_leds(climate_status_t status) {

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
            printf("Unknown climate status\n");
            break;
    }
}
