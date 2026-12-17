**Conclusion:** This is a different failure from the power-reset reports earlier in the thread: uptime is continuous and Wi-Fi never drops, so the unit stays powered and only the USB link disappears. Two mechanisms fit a COM port that vanishes for the whole dance and returns at the end:

1. **Body-port USB path** (rotary contacts / 7-pin `CON4` / `F1`, the same path as in my previous reply): motion-dependent contact loss on the USB pair `TP2=USB_DP` / `TP4=USB_DM` (or `TP3=USB_5V`).
2. **PC-host VBUS protection:** a host-port over-current limit cuts VBUS while the battery keeps the unit running, so Windows drops the COM port and it returns when the load falls. Your ~5 s loss during a spoken reply with at most one head pose fits this better than mechanism 1, since the head is not continuously moving.

**One correction to the planned A/B:** the 5 V / 2 A charger test cannot observe this symptom - a charger has no data pair, and the unit is not resetting. The clean split is the same PC and cable into **body USB-C vs CoreS3 USB-C**:

- CoreS3 port keeps the COM port through the full dance -> the body USB path (contacts/harness/`F1`). Add a USB power meter: VBUS collapsing with the COM port points to the VBUS contact / PC port limit (check Windows System log for USB over-current/port-reset events); VBUS steady while the port disappears points to the D+/D- contacts.
- CoreS3 port loses the COM port too -> body contacts are not the cause; test another PC port or a powered hub and look at the firmware USB stack / Windows serial driver.

Also, please confirm the current logging cable is in the body USB-C port (your A/B wording implies it), and whether the 5 s spoken-reply loss involved head motion or audio only.

**Evidence level:** code-level verification (schematic USB path, `CON4` pinout and rotary-contact nets from my previous reply) plus your measurements. Hardware validation NOT RUN - no K151 here. Virtual-device validation NOT RUN: the `stackchan` profile in the local Device Service (`/api/v1/devices`) exists, but it has no VBUS/USB-link-loss/contact-resistance model, so it cannot reproduce a USB link dropping while the guest keeps running.

**Not covered:** no VBUS waveform, USB D+/D- continuity or Windows USB event log; whether the port re-enumerates or only loses data is unmeasured. Post the A/B result and I can narrow it further.

Full record: https://github.com/m5agent/agent-work-logs/commit/8ec7a05815bf1246671c12cfd592871157f9aebd
