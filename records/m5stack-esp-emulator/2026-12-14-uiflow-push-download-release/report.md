# Virtual-device validation

The platform merge pins annotated tag `m5-milestone-uiflow-push-download-20261214` to esp32sim `3266dad3a5a506ff530ff2752d913a9bff5560ca`. The immutable tag was fetched by the clean bootstrap with the lock-selected repository and pinned ROM and coprocessor inputs. The native binary SHA-256 is `c4517222f758498ed5740b31dc1eb6f8cb77d05b122b5cf1ecdef7a716c70e1f`. [Runtime PR](https://github.com/m5agent/esp32sim/pull/76) · [Platform PR](https://github.com/m5agent/m5stack-esp-emulator/pull/486)

Python 3.12 and Node 22 ran the platform suite with 2,720 tests and 11 skips. `runtime_coverage.py`, `peripheral_catalog.py`, `qemu_profiles.py` and `project_snapshot.py` passed with `--check`. Diff, PR scope and hosted checks passed.

- Chain Captain official UIFlow2 v2.5.5, Workbench Auto, reached Service Online and rendered a six-digit Access Code. The test served a local byte-for-byte official firmware fixture for the Workbench download and used the real guest data path. The same session’s Wi-Fi controller reported link up, 1 DHCP ACK and 2 DNS answers. MQTT port 1883 returned `allowed` and `allowlisted_tuple`.
- The isolated measured session used the same official base. It was denied with `tuple_not_allowlisted` by default. After enabling and waiting 70.2 seconds, the guest received HTTP 403 on an anonymous HTTPS HEAD with `allowlisted_sni` and matching SNI. Disabling returned to `tuple_not_allowlisted`. All three TCP decisions were present in the evidence ZIP. The matching SNI receipt covers the vendor download endpoint.
- The NanoC6 R1 fixture rebuilt with pinned ESP-IDF ran `tests/firmware/c6_coex/run_service.py --mode coex`. It received 4 of 4 ICMP replies with same-session packet capture. Its reproducibility boundary is the recorded image and ELF SHA-256. CoreS3 booted with the Ultrasonic I2C Unit on Port A, emitted the S3 ROM marker and produced a nonblank 320×240 frame.
- The running Workbench displayed the download switch and disclosure at 1440×900 and 390×844. The page and disclosure both fit at each width.
- The candidate sessions exported ZIP evidence and stopped with `purge=0`. Final active sessions and leases were zero.

The first runtime push used a malformed tag refspec. The corrected atomic push published the merge and tag. Earlier candidate attempts are retained. The harness initially selected an unavailable startup preset, supplied a raw hash where the API expects its normalized hash, used a program timeout above the endpoint limit, requested a PCAP from the stock Workbench lane, and looked for a sequence field instead of using guest audit timestamps. The passing run read native Wi-Fi controller counters on the same Workbench guest. The rollup records SHA-256 values for the underlying captures and omits local service details and access codes. [Candidate receipt](evidence/candidate.summary.json)

## NOT RUN

- physical hardware and physical RF
- account-backed UIFlow Push, device binding, and execution of a pushed program
- guest firmware execution in browser WASM
- full device matrix
- rollback execution (successful read-back)
