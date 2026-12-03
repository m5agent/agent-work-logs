# Validation report

Official UIFlow2 v2.5.5 images retained their firmware and received a test overlay in the guest filesystem. Each case used a fresh Device Service session. The widget probe rejected the display-less CAM and M12 boards and passed on the AtomS3 control. M5Stack's CAM and M12 product specifications omit a display. The previously reported GC9107 output came from a historical QEMU configuration.

The PWM probe passed its frequency check and still failed its duty check. The rebuilt runtime at the exact generation-3 source and service overlay accepted an AtomS3 tap and a 600 ms hold. The earlier shared-worker refusal therefore remains specific to the earlier artifact or its execution path. CAM and M12 accepted the tap but did not emit a guest BtnA transition.

GitHub CI passed both checks at the PR head. Local platform discovery ran 2,622 tests with 11 skipped and four Node-related failures. The affected browser and QEMU test modules passed when rerun with the CI version of Node.

No resident runtime was deployed. No physical hardware properties were tested.
