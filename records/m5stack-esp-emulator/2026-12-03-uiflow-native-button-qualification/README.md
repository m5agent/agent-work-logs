# Native UIFlow2 button and live delivery qualification

- Date 2026-12-03
- Result PASS for the three tested virtual-device cases
- Work type code_change
- Source m5stack-esp-emulator at ef613cd9 and esp32sim at 85c52b53
- Environment isolated esp32sim Device Service, UIFlow2 v2.5.5

The staged executable rejected an AtomS3 tap. A clean rebuild from the same source revision and service overlay accepted the tap and delivered both GPIO edges to the guest. The next runtime pin passed live source execution and input on AtomS3, StickS3 and CoreS3.

See the [report](report.md), [run metadata](run.json) and [serial markers](evidence/guest-summary.txt). Physical validation and devices outside this test scope were not run.
