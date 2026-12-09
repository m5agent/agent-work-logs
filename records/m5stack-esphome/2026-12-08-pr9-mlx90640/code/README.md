# Rebuild the guest check

The guest firmware is an ESPHome build from the PR head:

```bash
# from a checkout of the PR head, with the repo's ESPHome environment
esphome compile code/mlx-cores3.yaml
```

The YAML uses `board: m5stack-cores3` (ESP32-S3), `i2c` on PORT.A
(SDA=GPIO2, SCL=GPIO1), the `thermal` unit attached to `port-a`, and the
camera at `scale: 4`.

Create the session with the fixture derived from
`tests/components/mlx90640/mlx90640_fixture.h`:

```bash
python3 code/fixture_from_header.py /path/to/tests/components/mlx90640/mlx90640_fixture.h > thermal-initial.json
```

Then POST the merged `firmware.factory.bin` as an artifact/firmware and create
a `qemu` session for `cores3` with:

```json
{
  "device_id": "cores3",
  "runtime": "qemu",
  "units": [
    {
      "id": "external1",
      "unit_id": "thermal",
      "port_id": "port-a",
      "initial": { "...": "thermal-initial.json" }
    }
  ]
}
```

Collect the serial log and QOM counters from the session. The expected values
are the fixture's `EXPECTED` array; the guest prints min/max/average/ambient
and the camera encoder log line.
