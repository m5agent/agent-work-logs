# Tab5 PMP and UART follow-up

- Date `2026-12-07`
- Native esp32sim `334b8fcb98963e692a5d05c775e2b76b053ed0df` and host PR head `7bd35a77c491206ac31002549d95dfaaa1e303b5`
- Device Service execution at host source `1c61899347b9cd6983a9869456f5ecf649d5cfc6`
- Runtime base `6cb7d18f813376d5094221f06dd457b9be16562a`
- Pull requests [esp32sim #46](https://github.com/m5agent/esp32sim/pull/46) and [host #437](https://github.com/m5agent/m5stack-esp-emulator/pull/437)

The interpreter borrows the CPU's PMP state for each memory access. CSR writes rebuild
region bounds and invalidate cached machine-mode page permissions. A mixed page falls
back to the first-overlap check for the exact access width. JIT helpers still check data
accesses at run time, and the code-page check covers all compiled successors.

Each UART applies all 12 documented synchronous registers on REG_UPDATE. UART2–4 and
LP UART complete TX without accumulating bytes in an unconsumed host console queue.

**Virtual-device validation.** Errant Moving Map, Jinxed Writer and Spurious Dictionary
Reader passed their first U-mode system call and showed the expected app screens.
MeshCore-P4 reached the radio connection menu and continued to produce distinct frames.
All four cold boots used the exact issue firmware and blank microSD. The service
collected evidence before stopping each session and releasing writable flash.

**HamRadio cold boot PASS.** Time from the Device Service create request to
the first matching language frame was **3.277 s** at the base and
**3.253 s** at the new head (-0.73%). Each median uses three
alternating runs. The matching RGB digest, all samples, and the slower intermediate
attempt are retained. These are wall times on a shared macOS host.

The service bootstraps with the locked esp32sim commit, verified ROM and Tab5 C6
firmware, and the host service-control patch. Use a dedicated Device Service with a
fresh session and the original merged BIN for each attempt. Request a fresh frame
every 300 ms until the language frame matches the documented pixel digest.

- [Follow-up run and prior evidence](evidence/runtime-refresh-replays-summary.json)
- [Verification commands and results](evidence/runtime-refresh-checks-summary.json)
- [Initial run](run.json)

Physical Tab5, keyboard editing, dictionary lookup, GPS fixes and RF transport
were `NOT RUN`. Roll back by restoring the previous host runtime pin together
with its corresponding runtime artifact.
