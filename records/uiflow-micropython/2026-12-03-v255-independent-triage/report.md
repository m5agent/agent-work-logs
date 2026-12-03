On UIFlow2 v2.5.5, the shared M5.Led binding rejects its separate-channel overloads. Independently reproduced on esp32sim with AtomS3, AtomS3R, AtomS3 Lite and StackChan. Physical LED output was outside this test.

```python
import M5
M5.begin()
M5.Led.setAllColor(1, 2, 3)
# Run separately:
M5.Led.setColor(0, 1, 2, 3)
```

The calls raise TypeError (“function expected at most 3 arguments, got 4” and “function expected at most 4 arguments, got 5”). A packed-color setAllColor(0x010203) call succeeds. Expected behavior is for the separate channels to reach the existing RGB overloads.

At release commit 97baf1c557068ced639f902f187b5c79b6df7118 and master a61a29409f09f1f4bebae05e15c4bd6dcc4956b6, m5stack/cmodules/m5unified/m5unified_led.c:13–14 caps the total argument counts at 3 and 4. m5stack/components/M5Unified/mpy_m5led.cpp:47–63 expects totals of 4 and 5, including the bound receiver. The failure occurs at binding dispatch before peripheral I/O.

Code using separate channels fails before it can set a color. Accept the implemented arities, with explicit validation of intermediate argument counts, and test both packed and separate-channel overloads.
On UIFlow2 v2.5.5, the no-argument board-default constructor silently returns None on AtomS3, AtomS3R and StackChan. Independently reproduced on esp32sim. AtomS3 Lite returned an RGB object in the same probe.

```python
import M5
from hardware import RGB
M5.begin()
print(M5.getBoard(), RGB() is None)
```

Observed 11 True, 18 True and 27 True respectively. Expected a usable board-default object where supported and a clear unsupported-board exception otherwise. A user or coding agent can import the public class successfully and then hit AttributeError on its first method call.

Source confirms the result before LED I/O. At 97baf1c557068ced639f902f187b5c79b6df7118 and master a61a29409f09f1f4bebae05e15c4bd6dcc4956b6, m5stack/libs/hardware/rgb.py:38–39 explicitly passes on AtomS3, has no AtomS3R or StackChan dispatch, and returns the uninitialized singleton at line 90. Add board-specific dispatch where supported and identify the separate StackChan RGB API where applicable. Validate physical LED operation separately. Related documentation work is tracked in #137.
The UIFlow2 v2.5.5 Power reference promises a battery percentage from 0 to 100. On AtomS3, AtomS3R and AtomS3 Lite, an independent virtual-device validation with esp32sim returns -2. StackChan returned 75 as a control. Physical battery behavior was outside the run.

```python
import M5
M5.begin()
print(M5.Power.getBatteryLevel())
```

Observed -2 on the batteryless Atom profiles. Expected the reference to document that sentinel and explain how applications should handle unavailable battery status. A direct low-battery comparison otherwise reports a false low-battery warning.

At UIFlow2 release commit 97baf1c557068ced639f902f187b5c79b6df7118 and master a61a29409f09f1f4bebae05e15c4bd6dcc4956b6, docs/source/system/power.rst:228–230 specifies only 0–100. m5stack/components/M5Unified/mpy_m5power.cpp:231–232 passes through the native integer. Document -2 as unavailable on affected boards and show a range check before applying percentage thresholds.
The UIFlow2 v2.5.5 WLAN STA example configures reconnect attempts before activating the interface. Independently reproduced on a Core2 virtual device running esp32sim. Association and DHCP were outside the run.

```python
import network
wlan = network.WLAN(network.STA_IF)
wlan.active(False)  # establish the inactive starting condition
wlan.config(reconnects=3)
```

Observed OSError('Wifi Invalid Mode'). Calling wlan.active(True) before config makes the same configuration call succeed and wlan.active() report True. Expected the standalone example to work when STA starts inactive. Copying the example can fail at config before reaching connect.

The sequence appears in tools/knowledge-base/uiflow2-coder/docs/system/wlan.sta.md:32–34 at release commit 97baf1c557068ced639f902f187b5c79b6df7118 and master a61a29409f09f1f4bebae05e15c4bd6dcc4956b6. m5stack/network_wlan.c:272–296 activates the mode and line 635 delegates the config to the ESP Wi-Fi implementation. Add wlan.active(True) before config in the source example and regenerate the reference.
The AtomS3 Lite controller reference contains only a heading in UIFlow2 v2.5.5. At release commit 97baf1c557068ced639f902f187b5c79b6df7118 and master a61a29409f09f1f4bebae05e15c4bd6dcc4956b6, docs/source/controllers/atoms3-lite.rst:1–2 provides no board-specific setup or example. The generated controller Markdown is blank.

A small example for the page can use the board-default RGB selection in m5stack/libs/hardware/rgb.py:51–53:

```python
import M5
from hardware import RGB
M5.begin()
print(M5.getBoard(), RGB() is None)
```

Independent virtual-device validation on AtomS3 Lite with esp32sim printed 137 False. The documentation currently gives users and coding agents no way to discover that entry point from the controller index. Add a brief board-specific quick start and links to onboard button and RGB APIs. Physical LED output was outside this test.
The camera reference says the module applies only to CoreS3. On UIFlow2 v2.5.5, independent esp32sim virtual-device validation returned a 160×120 RGB565 frame on AtomS3R-CAM, AtomS3R-M12 and StackChan.

```python
import camera
print(camera.init(pixformat=camera.RGB565, framesize=camera.QQVGA))
frame = camera.snapshot()
print(frame.width(), frame.height())
```

Each profile returned True and 160 120. The support note should identify the applicable board profiles. Its current wording can lead a user or coding agent to avoid the supported API.

docs/source/advanced/camera.rst:8 is unchanged between 97baf1c557068ced639f902f187b5c79b6df7118 and master a61a29409f09f1f4bebae05e15c4bd6dcc4956b6. At both revisions m5stack/cmodules/omv/modules/py_camera.c:197–228 accepts the probe's format and dimensions and includes AtomS3R camera power setup. The StackChan example at examples/controllers/stackchan/stackchan_face_tracking_example.py:74 also calls camera.init. Replace the CoreS3-only note with a board support table and distinguish camera backends across branches. This report covers board applicability. Physical sensor format limits and the develop-branch API naming issue in #165 are separate.
