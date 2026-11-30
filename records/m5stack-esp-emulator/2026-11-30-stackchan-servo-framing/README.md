# StackChan SCSCL UART framing

The esp32sim model accepts split FT-SCS frames through UART1 and rejects invalid checksums.

- [Validation report](report.md)
- [Execution manifest](run.json)
- [Motion and firmware replays](evidence/validation.summary.json)
- [Fork patch](patches/0001-stackchan-servo-framing.patch)

The tests exercise virtual StackChan hardware. Physical timing and mechanical behavior were outside the test scope.
