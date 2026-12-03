# Chain Captain in the browser simulator

- Date · 2026-12-03
- Result · PASS for the scoped browser virtual-device check
- Work · Code change and validation
- Firmware · M5Chain-Captain-UserDemo V0.2
- Workbench source · 
- Environment · Source-built esp32sim WASM and headless Chromium on an isolated static export

The unmodified firmware produced a 240 × 240 frame and displayed five connected Chain accessories. An encoder input from the web workbench changed the firmware's displayed count from 0 to 192. CDP observed one dedicated runtime Worker before Stop and zero afterward.

[Report](report.md) · [Run record](run.json) · [Enumeration](evidence/enumeration.png) · [Before](evidence/before.png) · [After](evidence/after.png)

Physical hardware, peripheral coverage beyond this firmware path, and separate input values for the other four accessories remain outside this run.
