import sys
import time
import machine
from hardware.keyboard import KeyboardI2C, KeyEvent
from hardware import MatrixKeyboard

def _irq_handler(self, pin):
    events = bytearray()
    if self._tca.key_int:
        while self._tca.events_count:
            events.append(self._tca.next_event)
    self._tca.key_int = True
    if events:
        self._tick_handler(events)

def _ascii_handler(self, events):
    count = len(events)
    if count == 0:
        return
    for i in range(count):
        self._keyevent_converter.decode(events[i])
        self._update_modifier_mask(self._keyevent_converter)
        keyevent = KeyEvent(
            self._keyevent_converter, self._modifier_mask, self._fn_state, self._is_caps_locked
        )
        position = (keyevent.row, keyevent.col)
        if keyevent.state:
            self._pressed_keys[position] = keyevent.keycode
        else:
            self._pressed_keys.pop(position, None)
        if self._keyevent_callback and keyevent.state:
            keyevent.state and self._keyevents.append(keyevent)
            try:
                self._keyevent_callback(self)
            except Exception as e:
                sys.print_exception(e)
        else:
            keyevent.state and self._keyevents.append(keyevent)

KeyboardI2C._irq_handler = _irq_handler
KeyboardI2C._ascii_handler = _ascii_handler
print("PROBE_PATCHED_P2_START")
kb = MatrixKeyboard()
got = []

def cb(k):
    key = kb.get_key()
    got.append(key)
    print("CB_START", len(got), key)
    time.sleep_ms(1500)
    print("CB_END", len(got), key)

kb.set_callback(cb)
print("PROBE_READY")
t0 = time.ticks_ms()
while time.ticks_diff(time.ticks_ms(), t0) < 18000:
    time.sleep_ms(20)
print("PHASE2_SLOW", len(got), got)
t1 = time.ticks_ms()
while time.ticks_diff(time.ticks_ms(), t1) < 4000:
    time.sleep_ms(20)
print("PROBE_DONE", len(got), got)
kb.set_callback(None)
kb.deinit()
print("PROBE_CLEAN")
