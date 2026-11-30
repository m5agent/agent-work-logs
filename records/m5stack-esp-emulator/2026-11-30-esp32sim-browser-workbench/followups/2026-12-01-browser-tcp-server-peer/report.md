# CoreS3 original TCP Server browser peer

## Virtual-device validation

Chromium 158 ran the unchanged official CoreS3 TCP Server source
`66852604195ea59f24ccc9c5dc33df549a444d9e52dc47e29ad2ba7c98636992`
on UIFlow2 v2.5.3 programming firmware
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
The source loader verifies the official bytes at
`a61a29409f09f1f4bebae05e15c4bd6dcc4956b6`.
The local candidate host was `007a3d87c45203b92e34e02a6ec4d10b428ef035`,
the fork was `cf01dd5462c59e701eed874b735aca2e3985d4c0`, and the source-built
WASM was `060bffa265563621dc12f0a1e0d59d64bd5133dc5d1823b8f6368d6ff070a137`.

The workbench joined the session's local Wi-Fi before launching the
original. A browser-local peer connected to the guest's port 8001
through the modeled NAT and guest socket. It sent `M5-IN-A` and
`M5-IN-B` on the same stream, received two identical echoes, and
observed each payload separately on the guest framebuffer. Changing
the payload changed the real guest frame. On an otherwise equivalent
session without the peer, the send was rejected and the original
listener's initial frame remained stable.

Both guests interrupted and the two Workers stopped. The targeted
release transport test exercised explicit incoming queue forwarding,
unaccepted-flow cleanup and the bidirectional data path of the first
code-equivalent Rust candidate. The full fork gate and hosted Pages
replay are pending. The evidence summary omits the virtual IP strings
from the transcribed display text.

## Reproduction

Build the source-pinned browser runtime and export the static site.
Start the CoreS3 TCP Server preset, load the official example and Run.
Through the virtual client control, send first `M5-IN-A` and then
`M5-IN-B`. Observe the native guest canvas and use the Worker message
`review-server-state` to confirm the two echoes. Repeat with
the same source on plain CoreS3 for the negative control.
