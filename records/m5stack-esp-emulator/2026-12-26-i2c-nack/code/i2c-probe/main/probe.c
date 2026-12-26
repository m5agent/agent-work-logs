#include <stdio.h>

#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static void poll_port_a(void *arg)
{
    i2c_master_bus_handle_t bus = arg;
    int nack = 0, ack = 0, other = 0;
    printf("PROBE caller_core=%d\n", xPortGetCoreID());
    for (int i = 0; i < 100; ++i) {
        esp_err_t result = i2c_master_probe(bus, 0x08, 100);
        if (result == ESP_ERR_NOT_FOUND) {
            ++nack;
        } else if (result == ESP_OK) {
            ++ack;
        } else {
            ++other;
        }
        vTaskDelay(10);
    }
    printf("PROBE empty_addr=0x08 not_found=%d ack=%d other=%d\n", nack, ack, other);

    const i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = 0x08,
        .scl_speed_hz = 100000,
    };
    i2c_master_dev_handle_t dev;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &cfg, &dev));
    uint8_t data = 0xa5;
    esp_err_t rx = i2c_master_receive(dev, &data, 1, 100);
    printf("PROBE absent_rx=0x%x data=0x%02x\n", rx, data);
    ESP_ERROR_CHECK(i2c_master_bus_rm_device(dev));
    vTaskDelay(10);
    esp_err_t next = i2c_master_probe(bus, 0x08, 100);
    printf("PROBE after_rx=0x%x\n", next);

    // Positive control when a CardKB with A, B is attached to Port A.
    esp_err_t kbd = i2c_master_probe(bus, 0x5f, 100);
    printf("PROBE cardkb_probe=0x%x\n", kbd);
    if (kbd == ESP_OK) {
        i2c_device_config_t keyboard = cfg;
        keyboard.device_address = 0x5f;
        ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &keyboard, &dev));
        for (int i = 0; i < 3; ++i) {
            data = 0xa5;
            esp_err_t rc = i2c_master_receive(dev, &data, 1, 100);
            printf("PROBE cardkb_read[%d]=0x%x data=0x%02x\n", i, rc, data);
        }
        ESP_ERROR_CHECK(i2c_master_bus_rm_device(dev));
    }
    puts("PROBE complete");
    vTaskDelete(NULL);
}

void app_main(void)
{
    const i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = 2, .scl_io_num = 1,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    printf("PROBE init_core=%d\n", xPortGetCoreID());
    ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &bus));
    BaseType_t rc = xTaskCreatePinnedToCore(poll_port_a, "poll", 4096, bus, 5, NULL, 1);
    configASSERT(rc == pdPASS);
}
