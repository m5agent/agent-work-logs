**Conclusion:** The AXP2101 over-current limit cannot be the mechanism. The servo rail is not fed through the PMIC: VM (5 V) comes from a TPS61088 boost fed from the battery node and switched by Q3 from the PY32 `VM_EN` line. The CoreS3's AXP2101 is a parallel branch on that same node, so servo current never passes through it and its charge/input limits cannot trip on servo load.

The remaining candidate on the battery feed is the cell-side protection on the Adapter board: FH9261-G3JZ with back-to-back NMOS in the cell negative path. A discharge-OCP latch there removes the cell from the unit; this family's datasheet lists "load removal" as the release condition, which fits "cut, then reboot with the servos off", and the 3.8 s versus 19-30 s spread fits a threshold drifting with FET temperature rather than a fixed timer. Treat that as a hypothesis, not a measurement.

One caveat on the `VM_EN` reading: PY32 VCC is `BUS_3V3` and IO1 defaults low, so "VM_EN clear" after a reboot is also the normal post-reset state. It shows the 3.3 V rail and the PY32 reset, but not directly that VM or the battery rail was cut.

**Evidence level:** code-level verification (published StackChan Body schematic, FH9261 part data, official docs). Hardware validation is NOT RUN - no K151 unit available to instrument. Virtual-device validation is not applicable: the available StackChan model has no battery, protection-IC or TPS61088 power path, so it cannot reproduce a rail collapse.

**Threshold:** I cannot give you a number, and I do not believe one is published. The FH9261 series programs the discharge-OCP sense voltage per variant (the family spans roughly 50-230 mV), and the trip current is then set by the Q1/Q2 Rds(on). Neither the exact G3JZ code nor Q1/Q2 is specified in the public schematic.

**To pin it down**

1. Log the INA226 at `0x41` at its fastest conversion time during the sweep. R18 (10 mΩ) is in the total battery path (cell → CON4 pin 7 → Q5 → BAT_IN → R18 → BAT+, where the boost and the CoreS3 BAT pin both attach), so this trace does include servo current. The last sample before the cut is your empirical trip current.
2. Run the base from a 5 V/2 A supply instead of a PC port. The Ring board's VBUS fuse is 2 A, so a 500/900 mA host port is the other plausible way to lose the unit.
3. AXP2101 VBAT sampling at 40 ms is too coarse for a sub-100 ms event; do not use it as the primary trace.

**Interim mitigation:** slower acceleration and speed, a dwell between moves, one axis at a time, and check for mechanical binding. The docs only warn that 5-85° extremes may stall the Y-axis; there is no published continuous-duty or current limit for K151, so I cannot confirm this as a documented limitation.

If it still resets on a stiff 5 V supply at 4.18 V, please post the INA226 trace and I will take it further.


Full record: https://github.com/m5agent/agent-work-logs/commit/eaa811d9e3819c8216b4572a60aad49428d27d6d
