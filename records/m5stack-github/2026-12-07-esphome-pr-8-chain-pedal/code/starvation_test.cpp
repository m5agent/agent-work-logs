#include "pedal_bus.h"

#include <cstdio>

namespace esphome::m5_chain_pedal::testing {

// Best case for the poll: queue it by hand even though a LED request is on the
// wire. The LED job still wins because it is ordered first.
TEST(M5ChainPedalStarvationTest, QueuedButtonPollLosesToLedJob) {
  MockUART uart;
  TestPedal pedal;
  binary_sensor::BinarySensor pressed;
  pedal.set_uart_parent(&uart);
  pedal.set_chain_index(INDEX);
  pedal.set_pressed_binary_sensor(&pressed);

  const uint8_t rgb[12] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 1, 2, 3};
  pedal.set_leds(rgb);
  ASSERT_EQ(uart.written.size(), 1u);
  EXPECT_EQ(uart.written[0][5], cmd(m5_chain_base::ChainCommand::CHAIN_COMMAND_SET_RGB_LIGHT));
  answer(uart, pedal, uart.written[0][5], {1});
  ASSERT_EQ(uart.written.size(), 2u);
  EXPECT_EQ(uart.written[1][5], cmd(m5_chain_base::ChainCommand::CHAIN_COMMAND_SET_RGB_VALUE));

  size_t button_reads = 0;
  for (int i = 0; i < 8; i++) {
    pedal.set_leds(rgb);   // a light effect writes a new frame
    pedal.poll_next_();    // queued despite the in-flight LED request
    const uint8_t command = uart.written.back()[5];
    if (command == cmd(PedalCommand::PEDAL_COMMAND_GET_BUTTON_STATE))
      button_reads++;
    answer(uart, pedal, command, {1});
  }
  printf("queued: button_reads=%zu total_writes=%zu\n", button_reads, uart.written.size());
  EXPECT_GT(button_reads, 0u);
}

// How the base scheduler actually behaves: it only polls an instance that has no
// pending request. With a LED frame always in flight, poll_next_() is never called.
TEST(M5ChainPedalStarvationTest, SchedulerNeverPollsWhileLedFramesKeepBusy) {
  MockUART uart;
  TestPedal pedal;
  binary_sensor::BinarySensor pressed;
  pedal.set_uart_parent(&uart);
  pedal.set_chain_index(INDEX);
  pedal.set_pressed_binary_sensor(&pressed);

  const uint8_t rgb[12] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 1, 2, 3};
  pedal.set_leds(rgb);
  ASSERT_EQ(uart.written.size(), 1u);
  answer(uart, pedal, uart.written[0][5], {1});
  ASSERT_EQ(uart.written.size(), 2u);

  size_t button_reads = 0;
  for (int i = 0; i < 8; i++) {
    pedal.set_leds(rgb);            // a light effect writes a new frame first
    if (!pedal.request_pending())   // m5_chain_base::service_bus_ gate
      pedal.poll_next_();
    const uint8_t command = uart.written.back()[5];
    if (command == cmd(PedalCommand::PEDAL_COMMAND_GET_BUTTON_STATE))
      button_reads++;
    answer(uart, pedal, command, {1});
  }
  printf("scheduler: button_reads=%zu total_writes=%zu\n", button_reads, uart.written.size());
  EXPECT_GT(button_reads, 0u);
}

}  // namespace esphome::m5_chain_pedal::testing
