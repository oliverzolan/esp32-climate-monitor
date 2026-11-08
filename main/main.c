#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "dht.h"
#include "esp_err.h"

void app_main(void)
{
    printf("ESP32 Climate Monitor v.0.3\n"); // added sensor readings
    unsigned int counter = 0;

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
            printf("Temperature: %.1f F | Humidity: %.1f %%RH\n",
                   temperature * 9.0f / 5.0f + 32.0f, humidity);
        } else {
            printf("DHT11 read failed: %s\n", esp_err_to_name(result));
        }

        counter++;
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
