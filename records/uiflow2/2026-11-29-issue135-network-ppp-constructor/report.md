# UIFlow2 #135: `network.PPP(uart)` lost its constructor in the 2.4.3 MicroPython 1.27 update

## Issue

[m5stack/uiflow-micropython#135](https://github.com/m5stack/uiflow-micropython/issues/135),
opened 2026-11-29 by `abarth500`.

On an AtomS3R, the official UIFlow2 v2.4.2 firmware creates a PPP instance with
`network.PPP(uart)`. On v2.4.3 the same call raises
`TypeError: can't create 'PPP' instances`; the reporter also reproduced it on
v2.5.5. The failure happens before dialing or sending modem commands. The
reporter suggested that the PPP type exposed to Python has no `make_new` slot
and asked whether the change was intentional or whether the constructor binding
needs to be restored.

## Reproduction

- Device: virtual AtomS3R (ESP32-S3) from the local Device Service; no physical
  AtomS3R was used.
- Firmware: official `UIFlow2.0 AtomS3R` V2.5.5 merged image
  (8,384,512 bytes, SHA-256 `7f21a506…6aa7`), padded by the service to the
  device's 8 MiB flash.
- Runtime bootstrap: the service's UIFlow2 live-mode `boot.py` that hands UART0
  to `os.dupterm` and prints `M5EMU_UART_REPL_READY`; `_uiflow_run_main = False`.
- Program: `code/main.py`, submitted to the guest REPL, exactly the reporter's
  sequence plus three probe prints:

```python
import machine, network, sys

print("PROBE sys:", sys.platform, sys.version)
print("PROBE network.PPP:", network.PPP)
uart = machine.UART(1, baudrate=57600, tx=38, rx=39)
print("PROBE uart: initialized")
ppp = network.PPP(uart)
print("PROBE ppp:", type(ppp))
```

Observed serial (`evidence/serial-v255-probe.txt`):

```text
M5EMU_UART_REPL_READY
MicroPython v1.27.0-dirty on 2026-11-18; M5STACK AtomS3R with ESP32-S3-PICO-1
...
PROBE sys: esp32 3.4.0; MicroPython v1.27.0-dirty on 2026-11-18
PROBE network.PPP: <class 'PPP'>
PROBE uart: initialized
Traceback (most recent call last):
  File "<stdin>", line 4, in <module>
  File "<m5-7fa9d8685f334fe8a6f9fa5df24cfe20>", line 7, in <module>
TypeError: can't create 'PPP' instances
```

Line 7 of the submitted source is `ppp = network.PPP(uart)`. `machine.UART`
completed, so the failure is in the constructor lookup, before any modem or PPP
traffic.

The default cached UIFlow2 V2.5.4 AtomS3R reference reproduces the same output
(`evidence/serial-v254-supplementary.txt`), so the defect spans 2.4.3 through at
least 2.5.5.

## Root cause

The regression is the MicroPython 1.27 update in release 2.4.3, not an
intentional removal of the PPP constructor.

1. **2.4.2** — the `network` module globals bind the name to a callable factory.
   In the 2.4.2 submodule (`f498a16c`),
   `micropython/ports/esp32/modnetwork_globals.h:11` is:

   ```c
   { MP_ROM_QSTR(MP_QSTR_PPP), MP_ROM_PTR(&esp_network_ppp_make_new_obj) },
   ```

   `esp_network_ppp_make_new_obj` is the function object defined at
   `m5stack/network_ppp.c:213`, wrapping `ppp_make_new(mp_obj_t stream)`
   (`:193`). That is why 2.4.2 prints `<function>` and why the call works. The
   local type `ppp_if_type` (`:403`) has no `make_new`, but it is not the object
   bound to `network.PPP`, so the omission has no effect.

2. **2.4.3** — the tag bumps the MicroPython submodule to `78ff170`
   ("Bump version to 1.27.0"). In that submodule,
   `micropython/ports/esp32/modnetwork_globals.h:11` becomes:

   ```c
   { MP_ROM_QSTR(MP_QSTR_PPP), MP_ROM_PTR(&esp_network_ppp_lwip_type) },
   ```

   Upstream's own ESP32 PPP type has the constructor slot
   (`micropython/ports/esp32/network_ppp.c:503`,
   `make_new, network_ppp_make_new`; the 4-argument function starts at `:112`).
   M5Stack builds its own `m5stack/network_ppp.c` instead, and at
   `m5stack/network_ppp.c:403-408` that file now defines:

   ```c
   MP_DEFINE_CONST_OBJ_TYPE(
       esp_network_ppp_lwip_type,
       MP_QSTR_PPP,
       MP_TYPE_FLAG_NONE,
       locals_dict, &ppp_if_locals_dict
       );
   ```

   The rename from `ppp_if_type` to `esp_network_ppp_lwip_type` makes the
   globals reference resolve, but no `make_new` slot was added. The type is
   therefore not constructible and MicroPython raises
   `TypeError: can't create 'PPP' instances`.

3. **Still present** — `m5stack/network_ppp.c:403-408` at branch HEAD
   `122954de` (2026-11-29) is unchanged from 2.4.3. The old factory helper
   `esp_network_ppp_make_new_obj` remains as dead code (`:213`).

This is an accidental migration gap rather than an intentional API change:
the type is still the object used to allocate `ppp_if_obj_t`
(`m5stack/network_ppp.c:196`), and the factory code was kept, only the
constructor slot was lost.

## Proposed fix

`ppp_make_new` has the function-object signature `mp_obj_t (mp_obj_t stream)`,
while a type `make_new` slot requires
`mp_obj_t (const mp_obj_type_t *, size_t, size_t, const mp_obj_t *)`
(`micropython/py/obj.h:599`, slot type at `:766`). Passing the existing
function directly would not compile. The minimal upstream-aligned fix is a
small wrapper plus the slot:

```c
static mp_obj_t ppp_if_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, 1, false);
    return ppp_make_new(args[0]);
}
...
MP_DEFINE_CONST_OBJ_TYPE(
    esp_network_ppp_lwip_type,
    MP_QSTR_PPP,
    MP_TYPE_FLAG_NONE,
    make_new, ppp_if_make_new,
    locals_dict, &ppp_if_locals_dict
    );
```

`patches/0001-restore-ppp-constructor.patch` applies cleanly to tag 2.4.3
(`git apply --check`, exit 0, `evidence/patch-check.txt`). It has **not** been
compiled, flashed or exercised, so it is a code-level suggestion, not a
verified fix.

An alternative is to revert the module-global binding to the factory function,
but that file lives in the MicroPython submodule and would diverge from
upstream; restoring the type slot is the smaller local change.

## Evidence

| File | Content |
| --- | --- |
| `evidence/serial-v255-probe.txt` | Full boot + REPL + TypeError on the official V2.5.5 image |
| `evidence/serial-v254-supplementary.txt` | Same failure on the cached V2.5.4 reference |
| `evidence/firmware-identity.txt` | Versions, sizes and SHA-256 of the tested images |
| `evidence/source-references.txt` | Tag/submodule commits and file:line of the binding change |
| `evidence/patch-check.txt` | `git apply --check` result for the proposed patch |
| `code/main.py` | Exact probe source submitted to the guest |
| `patches/0001-restore-ppp-constructor.patch` | Proposed minimal fix (not built) |

## Limits

- **Hardware: NOT RUN.** No physical AtomS3R was used; the result is
  virtual-device validation.
- **Patched firmware: NOT RUN.** The patch was only checked with
  `git apply --check`; no build, flash or runtime verification of the fix.
- **2.4.3 and 2.4.2 binaries: NOT RUN.** The exact onset was established from
  the 2.4.2/2.4.3 tags and submodule commits plus the reporter's observations;
  the runtime reproduction used V2.5.5 (and V2.5.4).
- **PPP dial/connect behavior: NOT RUN.** The call fails before any modem or
  PPP traffic, so link setup, authentication and data transfer are outside this
  record.
- **Other `network.PPP` methods: NOT RUN.**
- The virtual device models the ESP32-S3 and the UART, not PPP modem hardware,
  so no electrical, RF or modem-interoperability claim is made.
