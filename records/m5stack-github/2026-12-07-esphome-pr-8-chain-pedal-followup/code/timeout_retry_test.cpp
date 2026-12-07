#include "pedal_bus.h"

namespace esphome::m5_chain_pedal::testing {

// A missed setting or LED frame is supposed to be re-queued after the last retry and sent on the
// next poll (see on_request_timeout). After the PedalJob reorder, READ_BUTTON sits before the
// light jobs, so the `job < READ_BUTTON` retry predicate no longer covers BRIGHTNESS/LEDS.
TEST(M5ChainPedalTimeoutTest, BrightnessIsRetriedAfterFinalTimeout) {
  MockUART uart;
  M5ChainPedal pedal;
  pedal.set_uart_parent(&uart);
  pedal.set_chain_index(INDEX);

  const uint8_t frame[PEDAL_LED_COUNT * 3]{};
  pedal.set_leds(frame);
  ASSERT_EQ(uart.written.size(), 1u);
  const uint8_t brightness = cmd(m5_chain_base::ChainCommand::CHAIN_COMMAND_SET_RGB_LIGHT);
  EXPECT_EQ(uart.written[0][5], brightness);

  // 250 ms response timeout, two retries with 25 ms and 50 ms backoff, then a poll should resend.
  for (int i = 0; i < 7; i++) {
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    pedal.loop();
  }

  size_t brightness_frames = 0;
  for (const auto &packet : uart.written) {
    if (packet[5] == brightness)
      brightness_frames++;
  }
  EXPECT_GE(brightness_frames, 4u);
}

}  // namespace esphome::m5_chain_pedal::testing
