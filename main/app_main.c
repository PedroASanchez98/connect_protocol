#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "mqtt_client.h"

#include "ikos_protocol_core.h"
#include "ikos_protocol_message.h"
#include "ikos_protocol_payloads.h"
#include "ikos_protocol_fields.h"
#include "ikos_protocol_mqtt_legacy.h"

#define WIFI_SSID      "PEDRO 6871"
#define WIFI_PASSWORD  "4X51z901"
#define MQTT_BROKER_URI "mqtt://192.168.137.1"
#define MQTT_TOPIC_SUBSCRIPTION "ikos/node/+/cmd/#"

static const char *TAG = "wifi";
static bool mqtt_started = false;
static esp_mqtt_client_handle_t client = NULL;

static void wifi_init_sta(void);

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    ikp_mqtt_legacy_run_tests();

    wifi_init_sta();

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void mqtt_event_handler(void *handler_args,
                               esp_event_base_t base,
                               int32_t event_id,
                               void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    
    switch ((esp_mqtt_event_id_t)event_id)
    {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI("MQTT", "Conectado");
            esp_mqtt_client_subscribe(event->client, MQTT_TOPIC_SUBSCRIPTION, 0);
            break;

        case MQTT_EVENT_DATA:
        {
            char topic[50] = {0};
            char data[IKP_MAX_PAYLOAD_SIZE - sizeof(topic)] = {0};
            ikp_msg_t msg;

            ESP_LOGI("MQTT", "DATA EVENT received");

            if (event->topic_len >= sizeof(topic))
            {
                ESP_LOGE("MQTT", "Topic demasiado largo");
                break;
            }

            if (event->data_len >= sizeof(data))
            {
                ESP_LOGE("MQTT", "Payload demasiado largo");
                break;
            }

            memcpy(topic, event->topic, event->topic_len);
            memcpy(data, event->data, event->data_len);

            ESP_LOGI("MQTT", "TOPIC=%s", topic);
            ESP_LOGI("MQTT", "DATA=%s", data);

            bool ok = ikp_mqtt_legacy_parse(topic, data, &msg);

            ESP_LOGI("MQTT", "Parse returned: %s", ok ? "true" : "false");

            if (ok)
            {
                ESP_LOGI("IKP", "Class      : %s (%u)", ikp_class_name(msg.obj_class), msg.obj_class);
                ESP_LOGI("IKP", "Op         : %s (%u)", ikp_op_name(msg.op), msg.op);
                ESP_LOGI("IKP", "Target     : %u", msg.target);
                ESP_LOGI("IKP", "Field      : %s (%u)", ikp_field_name(msg.obj_class, msg.field), msg.field);
                ESP_LOGI("IKP", "Payload len: %u", msg.payload_len);

                if (msg.payload_len > 0U)
                {
                    ESP_LOGI("IKP", "Payload[0] : %u", msg.payload[0]);
                }
            }
            break;
        }

        default:
            break;
    }
}

static void mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
    };

    client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client);
}

static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        ESP_LOGI(TAG, "WiFi iniciado, conectando...");
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        ESP_LOGW(TAG, "WiFi desconectado, reintentando...");
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "IP obtenida: " IPSTR, IP2STR(&event->ip_info.ip));
        if (!mqtt_started)
        {
            mqtt_app_start();
            mqtt_started = true;
        }
    }
}

static void wifi_init_sta(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT,
                                               ESP_EVENT_ANY_ID,
                                               &wifi_event_handler,
                                               NULL));

    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT,
                                               IP_EVENT_STA_GOT_IP,
                                               &wifi_event_handler,
                                               NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}