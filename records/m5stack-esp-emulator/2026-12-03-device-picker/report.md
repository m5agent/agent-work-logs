# ESP Emulator device picker validation

The public workbench exported from PR #381 was loaded in a fresh headless Chromium context at each viewport width. Use the product-series view to exercise the disclosure buttons, bulk controls, and a Chain quick jump. Select chip, runtime, and alphabetical grouping in turn. Search for CoreS3 while its series is collapsed and check that clearing the search restores the saved state. Select CoreS3, reload, and check recent devices and the saved mode.

| Check | Result |
| --- | --- |
| Keyboard toggle, expand all and collapse all | PASS at 1440 and 390 px |
| Four grouping modes and series quick jump | PASS at 1440 and 390 px |
| Search expansion, selection history and reload persistence | PASS at 1440 and 390 px |
| Viewport and picker scroll widths | PASS at 1440 and 390 px |
| Storage denied | PASS |
| Node web contracts and 19 public-site Python tests | PASS |
| Catalog, runtime coverage, peripheral catalog, QEMU profiles and project snapshot | PASS |
| Firmware guest execution and physical measurements | NOT RUN |

The workbench uses the catalog and the runtime admission already present in the export. The interaction suite selected a device preview and did not start firmware.
