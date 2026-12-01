# Managed reviewer startup on Python 3.9

The first resident profile activation rolled back after the macOS worker
launcher used Python 3.9.6. The new StopWatch binding imported a dataclass
with the runtime annotation `str | None`. Python 3.9 raised a TypeError
before the reviewer could serve readiness. The existing profile and config
were restored, and the Device Service worker remained healthy.

Candidate `ea32f664d8e01ef60fb49cba890831276623f73f` defers annotations in the managed worker module.
The fix leaves the interpreter and worker routing configuration in place.

Virtual-device validation ran the same flat `app.py --config` entry point
on Python 3.9.6 with isolated state, isolated service port and submission
disabled. The control plane returned healthy and ready. Under the same
interpreter, the official CoreMatrix stock startup and the exact saved
StopWatch managed job both returned SIM_VERIFIED. StopWatch reported
esp32sim ARM64 interpreter at 8ab86940 and same-guest review-sta PASS.
The record includes both exact original image hashes and runtime receipts.

The saved StopWatch application navigation and operation remain open
under #238. [Qualification receipts](evidence/qualification.json)
