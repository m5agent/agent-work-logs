**Conclusion**

`driver reason 17` is `WIFI_REASON_IE_IN_4WAY_DIFFERS`: the RSN information element in the 4-way handshake differs from the one exchanged during association/beacon, so the station drops the connection. It is not a wrong password, and it is not a 5 GHz hint — the firmware just has no branch for 17, so it falls through to the generic text you see (`firmware/main/hal/utils/wifi_connect/wifi_failure.h:85-87`).

The "worked before the update" part is consistent with a change in v1.6.2: it is the first StackChan release built on ESP-IDF 6.1 (the 1.6.0 line used 5.5.4, `firmware/sdkconfig.defaults:2`). ESP-IDF 6.1 adds a station-side WPA3-compatible / RSN-override auth mode and enables it by default. StackChan passes a zero-initialised `wifi_config_t` and never sets `disable_wpa3_compatible_mode` (`wifi_station.cc:72-81`), so 1.6.2 negotiates that path where 1.6.0 did not. A router in WPA2/WPA3 transition mode — Freebox calls this "WPA3 compatibility" — is exactly the case where inconsistent RSNXE handling in handshake message 3 can end in reason 17. That is the most likely trigger, but I cannot prove the AP side without your log.

**Evidence class: code-level verification** (`m5stack/StackChan` @ `8d3675f`; v1.6.2 commit `0808a47`; ESP-IDF 6.1 headers/Kconfig). Hardware and virtual-device runs: NOT RUN — see the end.

**Try this first**

In Freebox OS, set the 2.4 GHz Wi-Fi security to **WPA2-Personal only** — not "WPA3" and not "WPA3 compatibility" — or create a 2.4 GHz-only WPA2 guest SSID, then repeat the setup. Your phone hotspot works because it is WPA2, which fits this diagnosis. If the WPA2-only network connects, the AP's WPA3-compatibility/RSN-override handling is the trigger.

A firmware-side mitigation is possible (opt out of the new WPA3-compatible auth mode, and report reason 17 as an AP-compatibility error rather than a generic driver failure), but I can't give a release date here.

Downgrade: OTA has no rollback path. The previous 1.6.x image has to be reflashed over USB with M5Burner; the app may then ask you to update again.

**What would confirm it**

- The Freebox 2.4 GHz security mode (WPA2 / WPA3 / WPA3 compatibility), and whether 2.4/5/6 GHz share one SSID.
- A serial log around the failure (USB-C, 115200) — the `WIFI_EVENT_STA_DISCONNECTED` line and its reason.
- Whether the error appears within a few seconds of selecting the network, or only after ~30 s.

I can't reopen #129 from here (it was closed as tracking against the latest release), but this issue now carries the same signal with more detail.

**Not covered**

- Hardware: NOT RUN — no Freebox Ultra + StackChan pair here, so the AP-side mismatch is not reproduced.
- Virtual device: NOT RUN — the local `stackchan` profile runs esp32sim behind a host-network sandbox, and its review-STA fixture supports only open/WPA2-PSK; it does not model WPA3 transition/RSN override or the 4-way IE comparison, so it cannot emit reason 17.
- Which IE differs in message 3 is only visible in your serial log.

Full notes: https://github.com/m5agent/agent-work-logs/blob/a26e997e5adf7118f709d799d21b390e5722772f/records/stackchan/2026-12-12-issue-148-wifi-reason-17/README.md
