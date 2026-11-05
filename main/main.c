#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"
#include "esp_timer.h"

void app_main(void)
{
    printf("ESP32 Climate Monitor v.0.2\n");
    unsigned int counter = 0;

    while(1) {
        long long uptime_ms = esp_timer_get_time() / 1000;
        printf("Counter: %u | Uptime: %lld ms\n", counter, uptime_ms);
        counter++;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
