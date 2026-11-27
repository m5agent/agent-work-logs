# S3-D follow-up verification

The follow-up candidate uses runtime source `21d23004bd75938cca9138e6df8d36040cde529b`. The following tooling commit at `f812ba972df56ccf48df0a3ba39474efc7f19a39` adjusts the PaperMono display-mode runner to use the touch UI. The candidate incorporates the shared ST25R3916 source from the S3-C batch at `f86f05093398748d7bf84bb7c396d7182e3cd2e4`.

| Board | Case | Status | Observation |
| --- | --- | --- | --- |
| papermono | display-2 | PASS | Three touches selected text, fast and fastest modes. The last screen showed refresh count 3, versus 0 in the control |
| papermono | m5pm1_m5ioe1-1 | PASS | Timed cold boot at 17.189 s. After BtnB both cores stopped retiring instructions before the 37 s and 39 s horizons. The no-input control stayed running |
| papermono | nfc-1 | FAIL | Follow-up selected both synthetic UIDs in the controller. The guest frame still showed Waiting for NFC-A tag for both inputs and the no-tag control |
| papercolor | wakeup-2 | PASS | BtnA at 35.000 s caused cold boot at 45.021 s. No-input control stayed up for all 65 s |

The two NFC input runs each registered one completed controller selection and the no-tag run registered none. The completed application frames still showed the waiting message. NFC application acceptance remains open.

Native and WASM Clippy and the ST25R3916 unit test passed. The full workspace and the CoreS3 and Cardputer-ADV matrices refer to the published PaperDIY runtime. The workspace reported 1900 passes and one preexisting P4 error-text assertion. The exact baseline test reproduced that failure.

The source follow-up remains local pending the remaining device matrices. The published milestone at `4e3ad5278436c00750b4846af3888096099936c7` provides the rollback point. No resident service was changed.
