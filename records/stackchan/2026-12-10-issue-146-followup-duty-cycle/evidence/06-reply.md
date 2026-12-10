**Conclusion:** This retires my cell-protection hypothesis and shifts the attribution. The servo supply is identical in both of your configurations (`BAT+` -> TPS61088 -> `Q3` -> `VM`), so anything on the battery or servo rail would fail through either port. What your A/B test actually changes is the base's USB path.

On the published StackChan Body schematic, the body USB-C goes through `F1` (2 A/6 V) to `USB_5V`, and the Ring board's four concentric contacts are `TP1=GND`, `TP2=USB_DP`, `TP3=USB_5V`, `TP4=USB_DM` - exactly the USB power/data set. A cable in the body port therefore puts VBUS, D+ and D- through the rotary joint to reach the CoreS3; a cable straight into the CoreS3 does not. That is the only stable difference between your passing and failing cases, and it matches the two severities: a yaw sweep slides the contacts and shows up first as link loss, while a loaded pitch cycle disturbs VBUS/GND enough to take the whole unit down. On the same 1.25 mm 7-pin `CON4`, pins 1-4 are `USB_5V/USB_DM/USB_DP/GND` and pins 5-7 are `Servo_SIG/VM/BAT+`, so the servo rail and its return also share that connector and its ground pin.

So the leading candidate is now the base USB input path - rotary contacts, harness, `F1` - not the cell protection. That is close to Ocean-lhy's early-batch contact warning, but on the USB path rather than the servo cable.

On the AXP2101: over-current from servo load is still impossible (servo current never passes through the PMIC), but its VBUS input is now the node in question, which is input droop, a different mechanism.

**Evidence level:** code-level verification (schematic nets plus firmware), with your measurements. Hardware validation NOT RUN - no K151 here. Virtual-device validation NOT RUN and it cannot help: the `stackchan` profile in the local Device Service has no VBUS, brownout or contact-resistance model, and its INA226 is a fixed injection (4000 mV / 250 mA), so a droop is not representable.

**Next steps**

1. Separate host from unit. Run the pitch cycle from a 5 V/2 A charger through a charge-only cable into the body port. If it still resets, the loss is inside the unit (contacts/harness/`F1`); if it stops, the PC port's current limit is the trigger. This is the one test that splits the two remaining stories.
2. Without opening anything: put a USB power meter between the charger and the body port. If VBUS holds near 5 V while the unit still resets, the drop is downstream of the meter, i.e. in the contacts or harness.
3. When you talk to support, point them at the rotary USB contacts and the 7-pin harness, not the servo wiring; the port A/B result is the evidence for that.
4. Drop the INA226 request from my earlier reply for now - it sits across the battery path and cannot see a VBUS-side drop.

**Not covered:** schematic-level inference only; contact resistance and CoreS3-side VBUS are unmeasured. The loose end is why a VBUS-side disturbance can reset a unit sitting at 4.18 V - that depends on the AXP2101 power-path behaviour when VBUS dips, which I cannot settle from the schematic. If VBUS at the CoreS3 side stays solid through a pitch cycle that still resets the unit, this hypothesis is wrong and the battery-side path is back.
