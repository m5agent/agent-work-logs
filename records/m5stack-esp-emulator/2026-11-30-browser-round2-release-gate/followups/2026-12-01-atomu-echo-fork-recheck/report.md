# AtomU and classic Atom Echo browser exclusion recheck

Virtual-device validation on two isolated Chrome diagnostic exports built from
main `9d90b90e3cdc3ba00b9e020e5607a2dd4c7a89c3`. The exact WASM used fork
`b4f231005cf48d8d3d539929f711ff04c3bb4c8b`, SHA-256
`300bff3079358e01015cbec5233c710b178eeb9c4367b0843bc25ffd689d9227`.
The diagnostic exports temporarily offered the two profiles. Both exports
are ineligible for publication. [Pinned images, markers and ownership evidence](summary.json).

| Device | JIT | Interpreter | Last guest behavior |
| --- | --- | --- | --- |
| AtomU | FAIL at 0.50 guest seconds | FAIL at 0.50 guest seconds | One RGB frame and the initial button-state line. No subsequent heartbeat. |
| Classic Atom Echo | FAIL at 0.52 guest seconds | FAIL at 0.52 guest seconds | RGB frame and speaker initialization. The recording/playback loop and ongoing heartbeat never arrived. |

The same 45-second observation deadline expired in all four cases. Each guest
was stopped and left zero runtime Workers. The common failure outside JIT
keeps both profiles outside browser admission. These diagnostics do not
establish the underlying CPU or peripheral fault. Hardware validation is NOT RUN.
