# Eleven live CoreS3 widget examples

Virtual-device validation on [production Pages run 46476741325](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46476741325). The manifest SHA-256 was `e42b4f52cb348ee3f9fb4691020ee3f497b817c9347e39bd76c121cbabcdf89b` before and after the replays. UIFlow2 v2.5.3 ran each pinned original through the workbench Run path.

| Original | Guest response |
| --- | --- |
| buttonmatrix | The outside touch left the frame unchanged. Key 2 reached the textarea and the last-key label. |
| dropdown | The original lower dropdown opened and selected option2. |
| label | The original text moved through the clipping window, revealing the trailing text. |
| page | The same pixel changed white to black while the attached guest page was pressed. |
| textarea | Clear replaced the original line text with the placeholder. |
| list | The original New and Open handlers printed both selections. |
| tabview | The original second tab showed hello M5 after touch. |
| led | The guest LED changed from green to blue and then switched off. The slider reached the guest brightness API, which clamped it to 100. |
| table | The rendered table contained Alice, Bob and Carol with scores 95, 80 and 86. |
| window | The original left header button changed the label to Left Btn was clicked. |
| roller | The selected month changed after a guest touch swipe. |

Each verified session closed its Worker. The footprint includes the first wrong-coordinate LED and List checks and the first LED assertion on brightness saturation. The keyboard and spinbox remain partial. The hosted results establish the original keyboard focus and the Spinbox formatting, with committed keyboard input and a spinbox value change still unobserved.

[Original source identities, inputs, guest frame hashes and serial markers](evidence.summary.json)
