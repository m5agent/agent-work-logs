# Release Core P4X browser contacts on page hide

On PR 417, the input release path already ran on window blur. A visibility
change can arrive independently. Commit
`e728f98df135a1a1b7eebed5eaf38db89e606aaa` routes hidden visibility through the same
release path, keeps the guest running, and documents the bounded stop wait and
best-effort navigation behavior.

Virtual-device validation ran Chrome 158 and the pinned esp32sim source build.
Two CDP touch contacts reached the Arduino multi-touch fixture. A synthetic
`visibilitychange` dispatched with visibility set to hidden released slots 0 and
1. The fixture reported contact counts 1, 2 and 0. The framebuffer returned to
its idle hash and the same run remained active. Stop left zero workers and
zero iframes. Exact image and frontend hashes are in [run.json](run.json).

To reproduce, check out the source commit, apply [the replay patch](code/replay.patch)
to the Core P4X guest test, and run the isolated export described in the public
Pages deployment guide. Set `M5_COREP4X_CASE=multi-touch` and
`M5_COREP4X_TOUCH_LIFECYCLE=1`, then run
`node platform/tests/test_public_esp32sim_corep4x_guest.mjs` using the documented
site, firmware and evidence variables. Use the firmware SHA in the run record.

Physical lock, native execution and deployment were outside this replay.
The source change can be reverted with a normal revert commit if needed.
