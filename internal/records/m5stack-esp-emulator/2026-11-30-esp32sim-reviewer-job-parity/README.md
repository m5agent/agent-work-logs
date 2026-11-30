# Shadow reviewer patch

The [patch](patches/0001-shadow-reviewer-parity.patch) targets the runtime-map
shadow used in the final-device qualification. The exact base SHA-256 of
`service/app.py` is
`693a4c1b7aadf2b6643ee33a32a630e49fe461011dd73151bcf532c17d096a04`.
Apply it from that shadow's repository root.

The patch checks the selected Device Service's advertised fixed SoftAP profile,
checks the stopped archive against the selected runtime, attributes a matched
esp32sim crash receipt as an observed guest panic, and binds the pronunciation
fixture version to both admission and the stopped FAT readback.

The new fixture accepts only the v2 SD digest for a v2 request. v1 requests
keep the existing pin. Linux isolation is still required for both versions.
