# Device picker verification

The [product index](https://docs.m5stack.com/en/products) lists the CoreMatrix under its Core controllers. The simulator picker puts this board into a dedicated LED Matrix group at the request of the owner. Nesso N1 is an [Arduino co-branded board](https://docs.m5stack.com/en/core/Arduino_Nesso_N1) and uses a group bearing that name. The Unit C6L entry now matches SKU U202 and belongs to Wireless Unit. StackChan uses Hobby / Robotics, and StopWatch has a Wearables group under the simulator picker.

Chromium at 1280 and 390 px verified device ordering and Nesso / CoreMatrix search against the exported catalog. The older review backend also served the same browser export from an isolated instance.

The Chain Captain candidate run uploaded UserDemo V0.2, SHA-256 `fe8404adc64c12638eeec92be6fd545ec456a257bd784509b6c269ee6edc67b0`, and started native esp32sim, SHA-256 `62441c297c53eec6789083ac74723bc45d4a7c87e164608bc763bafb78ebe61e`. It sent encoder count and delta of 192 and button 0 from the workbench. The guest framebuffer hashes were `4b6d5c948b255c4af346f8da423df7207f035b1e988358024ac4a6804f664c41` and `5748e36920a6ac45db8b0a74fe550784970abc122ce382e8fcc00334a571ca0a`. UART recorded 19 enumerations, 95 type reads and 20 encoder reads. Evidence was requested before stopping the guest.
