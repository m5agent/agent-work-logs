# Local virtual-device capability for StackChan

- Device Service profile: `stackchan` exists and is listed by `/api/v1/devices`
- Runtime: `esp32sim` (`m5stack-stackchan`), display 320x240 ILI9342C/E, touch true
- Status: `simulated`, `creatable: true`, `backend_ready: true`
- Service features include display/network/state/stackchan IR/touch and
  `atom-stackchan-microphone-load`; no power-rail fault injection feature

## Power model constants (esp-emulator source)

`STACKCHAN_UNIFIED_QOM` in `platform/tools/device_service.py` fixes:

```text
/machine/axp2101 vbat-mv = 4000
/machine/axp2101 vin-mv  = 5000
/machine/axp2101 charging = True
/machine/ina226 bus-voltage-mv = 4000
/machine/ina226 current-ma = 250
```

The simulator exposes battery inputs (mv/percent/charging/vbus) but does not model:

- SY7088 boost enable (`AW9523 P1_7` / `BOOST_EN`) inrush into output capacitors
- battery internal resistance / rail droop under startup inrush
- AXP2101 DCDC under-voltage latch-off / power-off triggered by that droop

Therefore running the StackChan firmware on the virtual device cannot reproduce a
battery-only cold-boot power-off, and no session was created.
