# Chain series model delivery

The request was to deliver the controller and commonly paired Chain input nodes to the model repository first. The [official Arduino Chain Bus guide](https://docs.m5stack.com/en/arduino/projects/chain/chain_bus) identifies the five accessories in this batch. The [complete research table](https://github.com/yuyun2000/m5stack-models/blob/edaf1d5a0e379dd0ff7cbc8124608c07fb2ef4ae/docs/research/chain-series.md) covers 23 Chain-related products. The [source manifest](https://github.com/yuyun2000/m5stack-models/blob/edaf1d5a0e379dd0ff7cbc8124608c07fb2ef4ae/source-manifest.json) records the pinned M5_Hardware CAD files, hashes and MIT provenance.

## Implementation

Captain and Joystick use the relevant official enclosure parts. Original geometry supplies concealed assemblies and the other four devices. The Captain exposes four buttons, external status/charge/RGB lamps, an external 240 × 240 display and four physical ports. Nodes expose their physical Chain IN/OUT connectors, and movable or externally driven parts documented per product. The Grove cable adapter represents physical mating for the shared connector family. Printed labels were omitted pending reusable artwork.

## Verification

Node v26.13.1, Three.js 0.186.1 and Vite 8.3.5. From the model repository checkout at [the delivered commit](https://github.com/yuyun2000/m5stack-models/commit/edaf1d5a0e379dd0ff7cbc8124608c07fb2ef4ae), run:

    npm ci
    npm run catalog
    node scripts/check-chain-models.mjs
    npm run check:controllers
    npm run check:connections
    npm run build

The catalog contains 232 modeled entries. The Chain test resolves the real entries, measures button travel and cancel-return, checks the loaded RGB565 buffer and external LEDs, and assembles all five Grove cable adapters onto Captain. The controller regression covers 43 controllers across 50 configurations. The connection suite checks 60 poses and 240 mating assertions. Browser virtual-device validation opened the six production build entries under an isolated headless Chromium WebGL session. All presented the expected SKU and active canvas without an uncaught JavaScript exception. Three Captain views and one view per node were captured and inspected. See the [artifact hashes](evidence/checks-summary.json).

## Delivery and limits

GitHub returned the delivered commit as main after a normal fast-forward push. Review the predecessor and reverse the single model commit with a repository revert if rollback is needed. The physical units, Chain electrical behavior, firmware execution, full browser pointer coverage and hosted Pages deployment were outside this validation. The inventory records other Chain products for later asset authoring. The demo source was untouched, so its separate contract suite was not run.
