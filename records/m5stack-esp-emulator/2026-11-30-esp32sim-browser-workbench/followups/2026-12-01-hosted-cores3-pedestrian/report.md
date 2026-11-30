# Original CoreS3 Pedestrian Detect example on Pages

Virtual-device validation on [production Pages run 46476741325](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46476741325). The workbench executed the exact pinned UIFlow2 original on the CoreS3 v2.5.3 image. The manifest before and after was `e42b4f52cb348ee3f9fb4691020ee3f497b817c9347e39bd76c121cbabcdf89b`.

The browser sent checkerboard → pedestrian image → checkerboard through the camera input. The original guest detector drew three distinct bounding boxes on the street scene. The selected blue color was absent on both checkerboard passes. The original used the modeled camera data and its bundled detector, then returned to the editor after Interrupt. The Worker closed on Stop.

The street photo was fetched for the validation from the [pinned ESP-DL example](https://github.com/espressif/esp-dl/blob/931e7def3d4477671ea503574f7dce2e54897b03/examples/pedestrian_detect/main/pedestrian.jpg) and converted to a grayscale 320×240 camera input. A separate run used a uniform gray negative control and observed a reproducible frame-spanning false detection. The pass covers the documented detection on the tested street scene and the checkerboard control.

[Input SHA-256, exact camera frame hashes and box bounds, retained uniform-gray observation](evidence.summary.json)
