# Production follow-up

The same Monster Chat firmware initialized the ST7123, found BMI270 at 0x68 and completed setup with no ESP_ERR_INVALID_STATE.

The Device Service was restarted after its active sessions drained. The previous launcher was retained for rollback. The guest replay collected evidence before stopping with purge disabled. [Execution hashes](evidence/tab5-cutover-summary.json).
