#include "web_server.h"

#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "esp_timer.h"
#include "esp_err.h"
#include "esp_http_server.h"

typedef struct {
    float temperature_c;
    float humidity;
    climate_status_t status;
    bool valid;
    bool received;
    int64_t timestamp_us;
} climate_snapshot_t;

static climate_snapshot_t latest;
static portMUX_TYPE snapshot_lock = portMUX_INITIALIZER_UNLOCKED;

void web_server_update(float temperature_c, float humidity,
                       climate_status_t status, bool valid)
{
    climate_snapshot_t snapshot = {
        .temperature_c = temperature_c,
        .humidity = humidity,
        .status = status,
        .valid = valid,
        .received = true,
        .timestamp_us = esp_timer_get_time(),
    };

    portENTER_CRITICAL(&snapshot_lock);
    latest = snapshot;
    portEXIT_CRITICAL(&snapshot_lock);
}

static esp_err_t home_handler(httpd_req_t *request)
{
    climate_snapshot_t snapshot;
    portENTER_CRITICAL(&snapshot_lock);
    snapshot = latest;
    portEXIT_CRITICAL(&snapshot_lock);

    char readings[256];
    if (!snapshot.received) {
        snprintf(readings, sizeof(readings), "<p>Waiting for the first sensor reading.</p>");
    } else if (!snapshot.valid) {
        snprintf(readings, sizeof(readings),
                 "<p>Sensor read failed. Temperature and humidity unavailable.</p>"
                 "<p>Status: %d (sensor fault)</p>", (int)snapshot.status);
    } else if (esp_timer_get_time() - snapshot.timestamp_us > 10000000LL) {
        snprintf(readings, sizeof(readings),
                 "<p>Readings are stale. Waiting for a sensor update.</p>");
    } else {
        snprintf(readings, sizeof(readings),
                 "<p>Temperature: %.1f &deg;F</p>"
                 "<p>Humidity: %.1f %%RH</p><p>Status: %d</p>",
                 snapshot.temperature_c * 9.0f / 5.0f + 32.0f,
                 snapshot.humidity, (int)snapshot.status);
    }

    char page[1024];
    int length = snprintf(page, sizeof(page),
        "<!doctype html><html lang=\"en\"><head>"
        "<meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
        "<meta http-equiv=\"refresh\" content=\"2\">"
        "<title>ESP32 Climate Monitor</title></head><body>"
        "<h1>ESP32 Climate Monitor</h1>%s"
        "<p>Status key: 0 = LOW, 1 = MIDDLE, 2 = HIGH, 3 = SENSOR FAULT</p>"
        "<p>Refreshes every 2 seconds.</p></body></html>", readings);
    if (length < 0 || length >= sizeof(page)) {
        return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR,
                                   "Unable to create response");
    }

    esp_err_t result = httpd_resp_set_type(request, "text/html; charset=utf-8");
    if (result != ESP_OK) {
        return result;
    }
    result = httpd_resp_set_hdr(request, "Cache-Control", "no-store");
    if (result != ESP_OK) {
        return result;
    }
    return httpd_resp_send(request, page, length);
}

void web_server_start(void)
{
    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    ESP_ERROR_CHECK(httpd_start(&server, &config));

    const httpd_uri_t home = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = home_handler,
        .user_ctx = NULL,
    };

    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &home));
    printf("HTTP server started\n");
}
