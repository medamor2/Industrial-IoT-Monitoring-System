/*
 * ESP32 UART to MQTT bridge example for ESP-IDF.
 *
 * Drop this file into the `main/` folder of an ESP-IDF project.
 * It receives newline-delimited JSON from the STM32 over UART,
 * publishes the payload to MQTT, and sends a simple ACK back.
 */

#include <stdio.h>
#include <string.h>

#include "esp_err.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_mqtt_client.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASS               "YOUR_WIFI_PASSWORD"
#define MQTT_BROKER_URI         "mqtt://192.168.1.10"
#define MQTT_TOPIC              "factory/line1/monitoring"
#define UART_PORT               UART_NUM_1
#define UART_RX_PIN             GPIO_NUM_16
#define UART_TX_PIN             GPIO_NUM_17
#define UART_BAUD_RATE          115200
#define UART_LINE_MAX           256

static const char *TAG = "uart_mqtt_bridge";
static esp_mqtt_client_handle_t s_mqtt_client;
static bool s_wifi_connected;

static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    (void)arg;
    (void)event_data;

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        s_wifi_connected = false;
        ESP_LOGW(TAG, "Wi-Fi disconnected, retrying");
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        s_wifi_connected = true;
        ESP_LOGI(TAG, "Wi-Fi connected");
    }
}

static void wifi_init_sta(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));

    wifi_config_t wifi_config = {0};
    strncpy((char *)wifi_config.sta.ssid, WIFI_SSID, sizeof(wifi_config.sta.ssid));
    strncpy((char *)wifi_config.sta.password, WIFI_PASS, sizeof(wifi_config.sta.password));
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    wifi_config.sta.pmf_cfg.capable = true;
    wifi_config.sta.pmf_cfg.required = false;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

static esp_err_t mqtt_event_handler_cb(esp_mqtt_event_handle_t event)
{
    switch (event->event_id)
    {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "MQTT connected");
            break;
        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGW(TAG, "MQTT disconnected");
            break;
        default:
            break;
    }

    return ESP_OK;
}

static void mqtt_init(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
    };

    s_mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(s_mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler_cb, NULL);
    ESP_ERROR_CHECK(esp_mqtt_client_start(s_mqtt_client));
}

static void uart_init(void)
{
    const uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_driver_install(UART_PORT, 2048, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_PORT, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_PORT, UART_TX_PIN, UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
}

static void uart_reader_task(void *arg)
{
    (void)arg;

    char line[UART_LINE_MAX];
    size_t index = 0;
    uint8_t byte = 0;

    while (1)
    {
        int received = uart_read_bytes(UART_PORT, &byte, 1, pdMS_TO_TICKS(20));
        if (received <= 0)
        {
            continue;
        }

        if ((byte == '\n') || (index >= sizeof(line) - 1U))
        {
            line[index] = '\0';

            if (index > 0U)
            {
                ESP_LOGI(TAG, "RX: %s", line);

                if (s_mqtt_client != NULL)
                {
                    esp_mqtt_client_publish(s_mqtt_client, MQTT_TOPIC, line, 0, 1, 0);
                }

                const char *ack = "ACK\r\n";
                uart_write_bytes(UART_PORT, ack, strlen(ack));
            }

            index = 0U;
            continue;
        }

        if (byte != '\r')
        {
            line[index++] = (char)byte;
        }
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    wifi_init_sta();
    mqtt_init();
    uart_init();

    xTaskCreate(uart_reader_task, "uart_reader_task", 4096, NULL, 10, NULL);
}
