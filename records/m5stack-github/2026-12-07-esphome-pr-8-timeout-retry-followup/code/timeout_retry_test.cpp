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

// The LED value frame follows the brightness frame; both are settings that must survive a timeout.
TEST(M5ChainPedalTimeoutTest, LedFrameIsRetriedAfterFinalTimeout) {
  MockUART uart;
  M5ChainPedal pedal;
  pedal.set_uart_parent(&uart);
  pedal.set_chain_index(INDEX);

  const uint8_t rgb[12] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 1, 2, 3};
  pedal.set_leds(rgb);
  ASSERT_EQ(uart.written.size(), 1u);
  answer(uart, pedal, cmd(m5_chain_base::ChainCommand::CHAIN_COMMAND_SET_RGB_LIGHT), {1});

  const uint8_t led_cmd = cmd(m5_chain_base::ChainCommand::CHAIN_COMMAND_SET_RGB_VALUE);
  const auto count_leds = [&uart, led_cmd]() {
    size_t n = 0;
    for (const auto &packet : uart.written)
      if (packet.size() > 5 && packet[5] == led_cmd)
        n++;
    return n;
  };
  EXPECT_GE(count_leds(), 1u);

  // Initial frame, two retries, then the re-queued frame after the final timeout.
  for (int i = 0; i < 10; i++) {
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    pedal.loop();
  }
  EXPECT_GE(count_leds(), 4u);
}

}  // namespace esphome::m5_chain_pedal::testing
