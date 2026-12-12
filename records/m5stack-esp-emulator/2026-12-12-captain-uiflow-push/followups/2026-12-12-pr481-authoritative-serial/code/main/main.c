#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "driver/usb_serial_jtag.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "lwip/sockets.h"
#include "nvs_flash.h"

static EventGroupHandle_t events;
static char split[4301];
static char edge[4096];
static char exact[4097];

static void usb_write(const char *text)
{
    size_t size = strlen(text);
    assert(usb_serial_jtag_write_bytes(text, size, pdMS_TO_TICKS(1000)) == size);
}

static void uart_write(const char *text)
{
    fputs(text, stdout);
    fflush(stdout);
}

static void wifi_event(void *context, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        ESP_ERROR_CHECK(esp_wifi_connect());
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(events, BIT0);
    }
}

void app_main(void)
{
    usb_serial_jtag_driver_config_t usb = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
    usb_write("REVIEW_USB_JTAG_APP_ONLY\n");
    uart_write("REVIEW_REPEAT\n");
    vTaskDelay(pdMS_TO_TICKS(150));
    usb_write("REVIEW_REPEAT\r\n");
    memset(split, 'U', sizeof(split) - 1);
    memcpy(split + sizeof(split) - sizeof("REVIEW_SPLIT"), "REVIEW_SPLIT", sizeof("REVIEW_SPLIT"));
    uart_write(split);
    vTaskDelay(pdMS_TO_TICKS(200));
    usb_write("REVIEW_OTHER_USB\n");
    vTaskDelay(pdMS_TO_TICKS(200));
    uart_write("_UART_SUFFIX\n");

    memset(edge, 'F', sizeof(edge) - 1);
    memcpy(edge + sizeof(edge) - sizeof("REVIEW_EDGE_PREFIX"),
           "REVIEW_EDGE_PREFIX", sizeof("REVIEW_EDGE_PREFIX"));
    uart_write(edge);
    vTaskDelay(pdMS_TO_TICKS(200));
    usb_write("REVIEW_EDGE_USB\n");
    vTaskDelay(pdMS_TO_TICKS(200));
    uart_write("_4095_SUFFIX\n");

    memset(exact, 'G', sizeof(exact) - 1);
    memcpy(exact + sizeof(exact) - sizeof("REVIEW_EXACT_PREFIX"),
           "REVIEW_EXACT_PREFIX", sizeof("REVIEW_EXACT_PREFIX"));
    uart_write(exact);
    vTaskDelay(pdMS_TO_TICKS(200));
    usb_write("REVIEW_EXACT_USB\n");
    vTaskDelay(pdMS_TO_TICKS(200));
    uart_write("_4096_SUFFIX\n");

    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    events = xEventGroupCreate();
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_START, wifi_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event, NULL));
    wifi_config_t config = {.sta = {.ssid = REVIEW_NETWORK_NAME, .password = REVIEW_NETWORK_KEY}};
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
    xEventGroupWaitBits(events, BIT0, pdFALSE, pdTRUE, portMAX_DELAY);

    const struct sockaddr_in endpoint = {
        .sin_family = AF_INET, .sin_port = htons(443),
        .sin_addr.s_addr = inet_addr(REVIEW_DENIED_ADDRESS),
    };
    int fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    assert(fd >= 0);
    int status = connect(fd, (const struct sockaddr *)&endpoint, sizeof(endpoint));
    int failure = errno;
    close(fd);
    if (status != -1 || (failure != ECONNREFUSED && failure != ECONNRESET)) {
        printf("REVIEW_TCP_UNEXPECTED status=%d errno=%d\n", status, failure);
        return;
    }
    esp_log_level_set("*", ESP_LOG_NONE);
    uart_write("REVIEW_AUDIT_READY\n");
    uart_write("REVIEW_UART_PROMPT> ");
    vTaskDelay(pdMS_TO_TICKS(200));
    usb_write("REVIEW_LIVE_USB\r\n");
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
