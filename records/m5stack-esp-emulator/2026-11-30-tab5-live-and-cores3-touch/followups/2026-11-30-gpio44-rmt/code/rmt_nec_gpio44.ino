// GPIO44 NEC fixture using the ESP-IDF RMT transmit driver from Arduino.
#include <Arduino.h>
#include <driver/rmt_tx.h>

static rmt_channel_handle_t channel;
static rmt_encoder_handle_t encoder;

static void set_symbol(rmt_symbol_word_t &symbol, uint16_t mark, uint16_t space) {
    symbol.duration0 = mark;
    symbol.level0 = 1;
    symbol.duration1 = space;
    symbol.level1 = 0;
}

static void send(uint16_t addr, uint8_t cmd) {
    rmt_symbol_word_t buffer[34] = {};
    set_symbol(buffer[0], 9000, 4500);
    const uint8_t bytes[] = {uint8_t(addr), uint8_t(addr >> 8), cmd, uint8_t(~cmd)};
    for (unsigned i = 0; i < sizeof(bytes); ++i) {
        for (unsigned b = 0; b < 8; ++b) {
            set_symbol(buffer[1 + i * 8 + b], 560, ((bytes[i] >> b) & 1) ? 1690 : 560);
        }
    }
    set_symbol(buffer[33], 560, 0);
    rmt_transmit_config_t config = {};
    ESP_ERROR_CHECK(rmt_transmit(channel, encoder, buffer, sizeof(buffer), &config));
    ESP_ERROR_CHECK(rmt_tx_wait_all_done(channel, 1000));
    Serial0.printf("RMT_NEC_SENT %04x %02x\n", addr, cmd);
}

void setup() {
    Serial0.begin(115200);
    rmt_tx_channel_config_t config = {};
    config.gpio_num = GPIO_NUM_44;
    config.clk_src = RMT_CLK_SRC_APB;
    config.resolution_hz = 1000000;
    config.mem_block_symbols = 48;
    config.trans_queue_depth = 1;
    ESP_ERROR_CHECK(rmt_new_tx_channel(&config, &channel));
    rmt_copy_encoder_config_t copy = {};
    ESP_ERROR_CHECK(rmt_new_copy_encoder(&copy, &encoder));
    rmt_carrier_config_t carrier = {};
    carrier.frequency_hz = 38000;
    carrier.duty_cycle = 0.30f;
    ESP_ERROR_CHECK(rmt_apply_carrier(channel, &carrier));
    ESP_ERROR_CHECK(rmt_enable(channel));
    Serial0.println("RMT_NEC_READY");
    delay(1000);
    send(0x1111, 0x34);
    delay(500);
    send(0x1111, 0x35);
}

void loop() { delay(50); }
