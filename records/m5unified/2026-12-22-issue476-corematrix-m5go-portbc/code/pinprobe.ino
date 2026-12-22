#include <M5Unified.h>

void setup() {
  Serial.begin(115200);
  delay(500);
  M5.begin();
  Serial.printf("BOARD %d\n", (int)M5.getBoard());
  Serial.printf("PORTB in=%d out=%d PORTC rxd=%d txd=%d\n",
    (int)M5.getPin(m5::pin_name_t::port_b_in),
    (int)M5.getPin(m5::pin_name_t::port_b_out),
    (int)M5.getPin(m5::pin_name_t::port_c_rxd),
    (int)M5.getPin(m5::pin_name_t::port_c_txd));
  Serial.printf("MBUS 4=%d 10=%d 15=%d 16=%d\n",
    (int)M5.getPin(m5::pin_name_t::mbus_pin4),
    (int)M5.getPin(m5::pin_name_t::mbus_pin10),
    (int)M5.getPin(m5::pin_name_t::mbus_pin15),
    (int)M5.getPin(m5::pin_name_t::mbus_pin16));
}

void loop() {
  delay(1000);
}
