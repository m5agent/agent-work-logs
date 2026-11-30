| Case | Verdict | Evidence |
| --- | --- | --- |
| battery | PASS | idle and both sensor inputs produced distinct states |
| button | PASS | guest reports press/release or both buttons |
| display | PASS | display contains multicolor drawing and changes over time |
| imu | PASS | idle and both sensor inputs produced distinct states |
| m5pm1_m5ioe1-1 | PASS | PM1 timer powers the SoC back on and resets the guest |
| m5pm1_m5ioe1-2 | PASS | motion input wakes the guest after standby |
| m5pm1_m5ioe1-3 | PASS | guest observes PM1 IRQ |
| m5pm1_m5ioe1-4 | PASS | RTC IRQ wakes the guest after standby |
| m5pm1_m5ioe1-5 | PASS | guest observes PM1 IRQ |
| m5pm1_m5ioe1-6 | DOCS-DEFECT | m5pm1_m5ioe1_6.ino:75–78 and :107–113 call tone() and begin() after turning off the amplifier or audio rail. The traced enable callback restores both before the 10 kHz PCM reaches the speaker. Connector selection and motor duty passed. |
| mic | PASS | 733 Hz and 997 Hz both reach the speaker and the silent control stays quiet |
| quickstart-bargraph | PASS | display contains multicolor drawing and changes over time |
| rtc-1 | PASS | RTC calendar advances in the guest |
| rtc-2 | PASS | RTC calendar advances in the guest |
| speaker | PASS | I2S output contains 10000 Hz and 4000 Hz tones |
| touch-1 | PASS | idle and both sensor inputs produced distinct states |
| touch-2 | PASS | both touch targets inside the button display Pressed, with idle and outside controls Released |
| vibration | PASS | all nine vibrator PWM1 duties observed |
| UIFlow2 | PASS | home frame, input-driven state change, and USB REPL arithmetic result |
