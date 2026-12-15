#include "humidifier.h"
#include <stdint.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "esp_event_base.h"
#include "esp_wifi_types_generic.h"
#include "freertos/FreeRTOS.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "dht.h"
#include "esp_err.h"
#include "soc/gpio_num.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "wifi_credentials.h"

#define GREEN_LED GPIO_NUM_23
#define YELLOW_LED GPIO_NUM_22
#define RED_LED GPIO_NUM_2
#define WIFI_MAX_RETRIES 5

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

static void wifi_init(void) {
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_t *station = esp_netif_create_default_wifi_sta();
    if (station == NULL) {
        printf("Failed to create Wi-Fi network interface\n");
        return;
    }

    printf("Network initialization complete\n");
}

static unsigned int wifi_retry_count = 0;

static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        printf("Wi-Fi started. Connecting...\n");
        ESP_ERROR_CHECK(esp_wifi_connect());  
        wifi_retry_count = 0;  

    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (wifi_retry_count < WIFI_MAX_RETRIES) {
            wifi_retry_count++;
            printf("Attempt: %u\n", wifi_retry_count);
            esp_wifi_connect();
        } else{
            printf("Wi-Fi disconnected. Check network settings.\n");
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = event_data;
        wifi_retry_count = 0;  
        printf("Wi-Fi connected! IP: " IPSTR "\n", IP2STR(&event->ip_info.ip));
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
    wifi_init();
    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&config));

    ESP_ERROR_CHECK(esp_event_handler_register(
    WIFI_EVENT,
    ESP_EVENT_ANY_ID,
    wifi_event_handler,
    NULL));

    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        wifi_event_handler,
        NULL));

        wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    humidifier_start();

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
            status = classify_humidity(humidity, (int)status);
            printf("Temperature: %.1f F | Humidity: %.1f %%RH | Status: %d\n",
            temperature * 9.0f / 5.0f + 32.0f, humidity, status);

        } else {
            printf("DHT11 read failed: %s\n", esp_err_to_name(result));
            status = SENSOR_FAULT;
        }

        humidifier_update(humidity, result == ESP_OK);
        update_leds(status);
        counter++;
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
