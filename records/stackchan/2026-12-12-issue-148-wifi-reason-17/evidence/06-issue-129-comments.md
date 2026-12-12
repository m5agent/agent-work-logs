---
Forairaaaaa (MEMBER) 2026-11-09T02:19:49Z
We’ve retested connections with firmware v1.6.2 and haven’t reproduced this so far.

Could you share your phone model, OS version, and StackChan World app version, along with a screenshot showing the full error? Please hide any device identifiers.

Does the error occur immediately after selecting the device, during Wi-Fi setup, or when reconnecting to an already bound device? Also, was the firmware updated through OTA or M5Burner?
---
Davidcorteggi (NONE) 2026-11-16T15:15:30Z
Thanks for retesting. The screenshot clarifies that the failure occurs during Wi-Fi setup, on the **Wi-Fi Info** screen.

The full error text is:

> Configuration failed
> Wi-Fi connection failed (driver reason 17).
> Wi-Fi reason: 17

The phone and app details recovered from the November 7 backup are:

- Phone: iPhone 12 Pro Max
- OS: iOS 27.2, build 24B119
- StackChan World: 1.2.11, build 35

The connection worked before the firmware update to v1.6.2, as reported in the original issue. The update method (OTA or M5Burner) has not yet been confirmed.

---
Davidcorteggi (NONE) 2026-11-16T15:21:36Z
<img width="591" height="1280" alt="stackchan-error-original" src="https://github.com/user-attachments/assets/3547bbb4-56b8-44c9-b0c5-590bfd8a010d" />
---
yuanzhihong1 (MEMBER) 2026-11-19T02:12:31Z
Thanks for the update and for the additional details. Please upgrade to the latest firmware and StackChan World app, then retry the Wi-Fi setup. If Driver Error 17 still appears, please share the app/firmware versions, phone model, router security mode, and a sanitized serial log around the failure. We’ll close this for now so we can track it against the latest release; if it reproduces, we’ll reopen and investigate further.
