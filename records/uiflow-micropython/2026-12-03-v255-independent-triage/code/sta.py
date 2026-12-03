import network
wlan = network.WLAN(network.STA_IF)
wlan.active(False)
try:
    wlan.config(reconnects=3)
except Exception as e:
    print("REVIEW_STA_INACTIVE", repr(e))
wlan.active(True)
wlan.config(reconnects=3)
print("REVIEW_STA_ACTIVE", wlan.active())
wlan.active(False)
print("PROBE_DONE")
