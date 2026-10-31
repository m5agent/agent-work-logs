# Native Device Service evidence

- Exact firmware upload and manifest import completed through `/api/v1`.
- Session reached `running`.
- Serial contained:

```text
SERVO ready zeroX=460 zeroY=620 torque=1
DANCE restart in 1500 ms
StackChan auto-dance started
DANCE cue=0 expr=HAPPY yaw=0 pitch=450
DANCE cue=1 expr=EXCITED yaw=-480 pitch=450
```

- Retained frame: `320x240`, nonblack.
- Retained frame SHA-256:
  `39282bd8c7e93e1af69275d77333daf6cf13882e018092acfe58d3ebf8c4e22f`.
- Retained evidence ZIP SHA-256:
  `d1f84236d3a89d2273a2f97369b2fa050e7c5afe7fed241d3834afea910205df`.
- Session stopped with `purge=0`; retained history was re-read after stop.
- The native QEMU build used for this audit did not expose `/machine/scs_servo`;
  servo motion evidence therefore comes from the matching browser-WASM harness,
  not from a cross-runtime substitution.
