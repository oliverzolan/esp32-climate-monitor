#include "humidifier.h"
#include "humidifier_policy.h"
#include "shelly_config.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "cJSON.h"

static const char *TAG = "humidifier";
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static float latest_humidity;
static bool latest_valid;
static int64_t latest_time;
static TaskHandle_t worker;

typedef struct {
    char text[1024];
    size_t length;
    bool overflow;
} response_t;

static esp_err_t collect_response(esp_http_client_event_t *event)
{
    response_t *response = event->user_data;
    if (event->event_id == HTTP_EVENT_ON_DATA) {
        if (event->data_len < 0 || response->length + event->data_len >= sizeof(response->text)) {
            response->overflow = true;
            return ESP_FAIL;
        }
        memcpy(response->text + response->length, event->data, event->data_len);
        response->length += event->data_len;
        response->text[response->length] = '\0';
    }
    // Digest authentication can perform another response on the same client.
    if (event->event_id == HTTP_EVENT_ON_HEADER &&
        strcasecmp(event->header_key, "Content-Type") == 0) {
        response->length = 0;
        response->text[0] = '\0';
    }
    return ESP_OK;
}

static cJSON *rpc(const char *method)
{
    char url[256];
    int length = snprintf(url, sizeof(url), "%s/rpc/%s", SHELLY_URL, method);
    if (length < 0 || length >= sizeof(url)) return NULL;
    response_t response = {0};
    esp_http_client_config_t config = {
        .url = url,
        .timeout_ms = 2000,
        .event_handler = collect_response,
        .user_data = &response,
        .username = SHELLY_PASSWORD[0] ? "admin" : NULL,
        .password = SHELLY_PASSWORD[0] ? SHELLY_PASSWORD : NULL,
        .auth_type = SHELLY_PASSWORD[0] ? HTTP_AUTH_TYPE_DIGEST : HTTP_AUTH_TYPE_NONE,
        .disable_auto_redirect = true,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) return NULL;
    esp_err_t error = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    if (error != ESP_OK || status != 200 || response.overflow) {
        ESP_LOGW(TAG, "Plug request failed: %s, HTTP %d; output state unknown",
                 esp_err_to_name(error), status);
        return NULL;
    }
    cJSON *json = cJSON_Parse(response.text);
    if (json && cJSON_GetObjectItemCaseSensitive(json, "error")) {
        cJSON_Delete(json);
        return NULL;
    }
    return json;
}

static bool command(bool on)
{
    // An ON command expires after 30 seconds unless the worker renews it.
    cJSON *reply = rpc(on ? "Switch.Set?id=0&on=true&toggle_after=30"
                          : "Switch.Set?id=0&on=false");
    if (!reply) return false;
    bool accepted = cJSON_IsBool(cJSON_GetObjectItemCaseSensitive(reply, "was_on"));
    cJSON_Delete(reply);
    if (!accepted) return false;
    reply = rpc("Switch.GetStatus?id=0");
    if (!reply) return false;
    cJSON *output = cJSON_GetObjectItemCaseSensitive(reply, "output");
    bool confirmed = cJSON_IsBool(output) && (cJSON_IsTrue(output) == on);
    cJSON_Delete(reply);
    if (confirmed) ESP_LOGI(TAG, "Plug reports %s", on ? "ON" : "OFF");
    else ESP_LOGW(TAG, "Requested state was not confirmed");
    return confirmed;
}

static void control_task(void *arg)
{
    bool desired = false;
    bool initialized = false;
    bool confirmed = false;
    bool last_command = false;
    int64_t last_attempt = 0;
    while (true) {
        portENTER_CRITICAL(&lock);
        float humidity = latest_humidity;
        bool valid = latest_valid;
        int64_t timestamp = latest_time;
        portEXIT_CRITICAL(&lock);
        int64_t now = esp_timer_get_time();
        valid = valid && timestamp > 0 && now - timestamp < 10000000LL;
        desired = initialized && humidifier_demand(humidity, valid, desired,
                               HUMIDIFIER_ON_BELOW, HUMIDIFIER_OFF_AT);
        if (!confirmed || desired != last_command || now - last_attempt >= 10000000LL) {
            last_attempt = now;
            last_command = desired;
            confirmed = command(desired);
            // First establish OFF before allowing automatic ON.
            if (confirmed && !desired) initialized = true;
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void humidifier_start(void)
{
    if (worker) return;
    if (!SHELLY_URL[0]) {
        ESP_LOGW(TAG, "Control disabled: set SHELLY_URL in shelly_config.h");
        return;
    }
    configASSERT(xTaskCreate(control_task, "humidifier", 8192, NULL, 4, &worker) == pdPASS);
}

void humidifier_update(float humidity, bool valid)
{
    int64_t now = esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    latest_humidity = humidity;
    latest_valid = valid;
    latest_time = now;
    portEXIT_CRITICAL(&lock);
}
