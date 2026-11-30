# CoreS3 restricted browser network examples and Arduino RTC

## Virtual-device validation

Chromium 158 ran the official WLAN AP, TCP Client, and MQTT examples without
editing the application bytes. The workbench fetched the source-pinned original
Python on UIFlow2 v2.5.3 firmware
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
The candidate host was `93cd4636941c444920b128d78b6be1280cd3b72a`,
the fork was `4ae49e28029c0e68145c5b6ad4beebaad37d2cac`, and source-built WASM
was `7072138598cbd585b0039ad493bf172596cee2aec531228b1160b3ae056ce6df`.

- WLAN AP. The virtual station associated with the guest AP and the stock
  LCD displayed `AP is connected?:True`. The detached original displayed
  `False`. Captures and virtual station state are in the summary.
- TCP Client. The workbench joined a local virtual Wi-Fi network before
  Run. The guest then exchanged sequence 0, 1 and 2 over its actual TCP
  socket. The LCD displayed `fixture:2`. The detached original stopped
  with `EHOSTUNREACH`. A separate connection probe to an address outside
  the declared fixture was rejected on the connected session.
- MQTT 3.1.1. The virtual DNS and in-memory broker let the original establish
  one connection and one subscription on `testtopic/test` without reaching
  an external broker. The original displayed `fixture-ready` from the
  subscription. Clicking the guest publish button delivered `textarea0`
  to the peer. A second run with the Ethernet observer enabled showed the
  guest TCP stack acknowledge the peer's `fixture:textarea0` reply. The
  scrolled, rotated capture did not establish that second echo text on the
  guest LCD. Detached, the original failed in MQTT connect with
  `OSError: -202`. The follow-up REPL widget read was unavailable after
  Interrupt deinitialized M5UI.

The Arduino RTC test used the exact original issue firmware
`cf450835c9b8d88f815272158040afee79f0d88cf32b1f46add9bd783b8ab00d`
with the documented Wi-Fi placeholders. The browser automatically created
the session-scoped AP and deterministic SNTP clock for that firmware SHA.
Model Ethernet capture recorded a mode 3 request and mode 4 local server
reply for `2025-11-24 16:00:04 UTC`. The guest LCD advanced both its
external RTC and ESP32 UTC from `16:00:09` to `16:00:11` and displayed
`00:00:09` to `00:00:11` the next day in UTC+8. The detached exact image
stayed at `WiFi Connecting...` with zero SNTP packets. The Arduino console
used by the LCD oracle did not expose its clock strings in the browser
serial pane.

All eight Workers closed. The full candidate regression and hosted Pages
replay are pending integration. The two network peers use the modeled guest
controller and sockets, and all frames are from the unmodified guest.
Physical RF behavior was outside the run.

## Reproduction

Export a site with the source-pinned runtime and LittleFS. On CoreS3 choose
WLAN AP, TCP Client or MQTT Client. Load the official source and Run. For
MQTT, use the publish button on the actual guest display. The Worker
`wifi-station-state` and `review-tcp-state` messages expose the modeled
association or application exchange counters. For RTC, upload the exact
merged BIN and use the raw display and modeled Ethernet trace to read
both the UDP time exchange and the rendered clock. Repeat the controls
without the associated virtual peer.
