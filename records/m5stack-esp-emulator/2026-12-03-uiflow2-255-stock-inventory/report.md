# UIFlow2 stock startup verification

The campaign used current official M5Burner entries and checked the upstream
release/2.5.5 board tree. The release tag had no GitLab release record.
Select the official artifact matching the board and Flash layout. Where
an entry is shared, retain separate board-specific execution records.

The test service ran on a dedicated loopback listener
with an isolated state directory and at most three concurrent sessions.
The native toolchain was provisioned against the service source's pinned
runtime manifest. Each run imported the official BIN, captured the serial and
framebuffer where available, exported the evidence ZIP with CRC validation
and stopped while preserving history. Confirmation requires a recognizable
UIFlow2 startup frame or a MicroPython REPL prompt.

Initial blank frames are retained. The 25-second retries recovered visible
startup on Core2, PaperColor, PaperDIY, PaperS3, Fire and Tab5. Core2 showed a
UIFlow2 navigation bar and a black lower pane. Basic v2.7 rejected the Core-16M
image at intake and showed startup using the Core-4M image and flash-4mb
runtime variant. Tough's native framebuffer displays the boot UI inverted.

The approved source catalog changes apply only to rows with confirmed boot.
These checks cover the startup behavior of the recorded native virtual
device and firmware bytes. Full feature and document/skill validation is
pending. The public evidence summary contains hashes and bounded findings.
Raw serial, frames, ZIPs and local configuration are retained separately.
