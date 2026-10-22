# Public firmware boundaries

## Downloaded

- CSI Radar ADV v2.0:
  - firmware ID `1897200000000003445`
  - HTTP 200
  - 4194304 bytes
  - SHA256 `86a37d207c7a9f093db62e1218afccbf87cadc80a37085938919081fc63cf431`
  - static bootloader, partition table and app image: PASS

## CDN unavailable at retrieval time

- Bruce StickS3 1.15 (`1897200000000002734`): HTTP 404
- WiFi & BLE Radar ADV 3.1 (`1897200000000002208`): HTTP 404

A 404 means the current metadata URL did not yield a BIN in this run; it is not
a statement that the firmware project is generally unavailable.
