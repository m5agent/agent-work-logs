UIFlow2 v2.5.5 rejects the minimum signed 32-bit integer before writing NVS. Independent virtual-device validation on AtomS3 with esp32sim reproduced the conversion error, and the maximum signed value round-tripped in the same session.

```python
import esp32
nvs = esp32.NVS("review")
nvs.set_i32("edge", -2147483648)
```

Observed OverflowError('overflow converting long int to machine word'). Expected the signed 32-bit lower bound to be accepted by set_i32. The positive control set and read back 2147483647. Code using the lower bound as a sentinel can fail on startup.

In release commit 97baf1c557068ced639f902f187b5c79b6df7118 and master a61a29409f09f1f4bebae05e15c4bd6dcc4956b6, m5stack/esp32_nvs.c:132–137 uses mp_obj_get_int before calling nvs_set_i32. Convert with explicit signed 32-bit bounds, including INT32_MIN, and regress both boundaries plus out-of-range values.
