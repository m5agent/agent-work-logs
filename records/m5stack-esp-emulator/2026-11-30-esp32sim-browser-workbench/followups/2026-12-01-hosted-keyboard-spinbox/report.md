# CoreS3 Keyboard and Spinbox original touch input

Virtual-device validation on [production Pages run 46476741325](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46476741325). The manifest SHA-256 was `e42b4f52cb348ee3f9fb4691020ee3f497b817c9347e39bd76c121cbabcdf89b` before and after the run. Both unmodified examples used stock UIFlow2 v2.5.3, composed firmware `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

Keyboard ran the original focus callback. Touches on the simulated screen reached the guest keyboard. After a horizontal scroll returned the whole textarea to view, its original `textarea0` had become `textareja0`. The earlier input check ended while the portrait page was scrolled and only showed part of the field.

Spinbox rendered `050.00` and the untouched callback label. Touching minus and then plus changed the digit field to `049.99` and back to `050.00`. The guest callback label showed `49.99` and `50.0`. Both browser Workers closed on Stop.

[Exact source hashes, touch coordinates and frame hashes](evidence.summary.json)
