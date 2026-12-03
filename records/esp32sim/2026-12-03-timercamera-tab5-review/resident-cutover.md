# Production follow-up

The exact factory firmware returned the injected 320 × 240 JPEG byte-for-byte through the guest capture endpoint. The OV3660 recorded 14 frame claims. Reviewer routing became live at 311f20ba80064f056702853e46313ebbf31c36df.

The Device Service was restarted after its active sessions drained. The previous launcher was retained for rollback. The guest replay collected evidence before stopping with purge disabled. [Execution hashes](evidence/resident-cutover-summary.json).
