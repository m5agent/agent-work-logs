# Issue #151 thread snapshot

- URL: https://github.com/m5stack/StackChan/issues/151
- Title: `[Bug] StackChan fails to boot on battery power even when fully charged`
- Author: `JP1RAP`
- State: `open`
- Created: `2026-12-30T01:03:40Z`
- Comments: 0 (checked via `gh api repos/m5stack/StackChan/issues/151/comments`)

## Body (verbatim)

My M5Stack StackChan (CoreS3) has recently developed an issue where it cannot boot using battery power alone.

When I press the power button without a USB cable connected, the screen briefly lights up and then immediately turns off.

However, when a USB power cable is connected, StackChan boots normally. Once it has successfully booted, I can disconnect the USB cable, and it continues to operate on battery power.

Steps to reproduce

1. Fully charge the battery to 100%.
2. Turn off StackChan.
3. Disconnect the USB power cable.
4. Press the power button.
5. The screen briefly lights up and then immediately turns off.

Pressing the reset button below the screen also results in the same behavior.

Test results

- Battery level at approximately 70%: Failed to boot.
- Battery level at 100%: Failed to boot.
- Reset button without USB power: Failed to boot.
- Booting with USB power connected: Successful.
- Disconnecting the USB cable after booting: StackChan continues to operate normally on battery power.

Expected behavior

StackChan should be able to boot using battery power alone when the battery is sufficiently charged, without requiring an external USB power source.

Related information

I found a technical article describing a very similar issue:

https://zenn.dev/maruhana/articles/stackchan-battery-boot-debug

I also found a potentially related fix in the M5Unified repository concerning power management and inrush current during startup:

https://github.com/m5stack/M5Unified/pull/381

Could this issue be related to the power management circuit, the boost converter, or excessive inrush current during startup?

Questions

- Is this a known issue that the M5Stack development team is already investigating?
- Could this issue be resolved through a firmware update?
- Is there any recommended workaround or diagnostic procedure?
- Could battery degradation or increased internal resistance cause this behavior even when the battery is fully charged?
- If a battery replacement is necessary, could you provide information about compatible replacement batteries and the replacement procedure?

Additional comments

I really enjoy using StackChan and would love to take it with me when I go out and show it to my friends.

Unfortunately, because it cannot boot without an external USB power source, I cannot conveniently use it as a portable companion. This is quite disappointing, as portability is one of the features I particularly appreciate about StackChan.

I would greatly appreciate it if the development team could investigate this issue and provide a solution, preferably through a firmware update if possible.

Thank you very much for your support and continued development of StackChan!
