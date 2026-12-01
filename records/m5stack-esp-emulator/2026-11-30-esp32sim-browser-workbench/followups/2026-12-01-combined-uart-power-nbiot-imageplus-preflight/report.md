# CoreS3 ImagePlus fallback on the combined browser candidate

The unchanged ImagePlus example ran on CoreS3 Workbench firmware `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49` in a local browser-WASM export. Host `aeb09e021d0fc06be19a3c419e66f85c62d32dab`, esp32sim `82af8445b699d13cd92e22c8c36629cef198a2af`, WASM `1b675d9cb1cdfa1f9f6fb1875d134e4ba23e4fd81e7a58343b6cee52e7f490a2` and local manifest `4ce560b87848a7f3482e21988395e0c3cbb1b6ca97b2494170afda9cddf0327f`.

The guest reported that the fallback path was absent before Run. The browser fetched the official 1,012-byte PNG and verified SHA-256 `a4ba28e1a06c072f0cc7cbc219e01b1aaa77a5df3a481206612b6c5d46de554b`. The Workbench imported it into the same guest LittleFS session. All 1,024 rendered fallback pixels matched the alpha-composited source within six RGB565 channel units, and the Worker closed.

The combined host adds only the fallback manifest row to the UART, Power/RS232 and NB-IoT candidate. That fixture candidate at `e2ed96a18b93c891278d8eeb07b24ebbecfff6cc` ran 2,606 platform tests with 11 skips, passed the four repository validators, Node contracts and PR scope, and passed all attached and detached fixture replays with the same WASM.

The remote HTTPS image in the original still needs a controlled guest peer. Its behavior and hosted Pages replay were NOT RUN in this local preflight. [Exact firmware, original, resource and frame hashes](evidence.summary.json)
