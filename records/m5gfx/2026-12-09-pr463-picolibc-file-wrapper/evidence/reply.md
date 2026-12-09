I reproduced both halves of this on ESP-IDF 6.1 with picolibc: the selection bug and the reported symptom. The patch fixes both.

**Evidence level:** virtual-device validation (esp32sim) + code-level verification (preprocessor/type matrix and ELF symbols with the xtensa toolchains).

**Runtime, same app, two library revisions**
- Built a minimal ESP-IDF 6.1 app (`CONFIG_LIBC_PICOLIBC=y`, xtensa-esp-elf 15.2, `-specs=.../picolibc.specs`) with M5GFX as a component at develop `6d51af9` and at this head `3a1071d`, then ran each merged image on the local Device Service `atom-echo` profile (esp32sim) and read UART0:
  - develop: `file_wrapper=0`, `open("/no_such_dir/missing_font.bin")=1`
  - this head: `file_wrapper=1`, `open(...)=0`
- The flag is `std::is_base_of<DataWrapperT<FILE>, DataWrapperT<void>>`; `open()` is the same call `loadFont()` and `draw*File` reach through `DataWrapperTFactoryT<void>` (`LGFXBase.hpp:1064`, `DataWrapper.hpp:328-330`).
- ELF symbols agree: develop defines only the no-op `DataWrapperT<void>::close/read/seek/skip/tell` and links no stdio; this head defines `DataWrapperT<__file>::*` and links `fopen/fread/fclose/fseek/ftell`.

**Marker facts and self-containment** (identical on 14.2 and 15.2)
- picolibc `<stdio.h>` defines `_FILE_DECLARED` (plus `___FILE_DECLARED`); newlib defines `_FSTDIO` and `__FILE_defined`. So the added marker is the correct one.
- A TU that includes only `DataWrapper.hpp` cannot even name `FILE` at develop under either libc, and compiles at this head. With `<stdio.h>` pre-included, develop still fails under picolibc while passing under newlib. Both edits are needed, not just the marker.
- CI is green either way (37/37, including the IDF 6.0.2 job) because the fallback is silent; the IDF 6 job alone cannot catch this class of regression.

**No regression on the existing path:** a host g++/glibc build of `DataWrapperT<void>` at both revisions behaves identically (open/read/tell/seek, missing path returns false).

**One non-blocking nit:** the new comment at `DataWrapper.hpp:27-29` says newlib's `<string.h>` "happened to bring one in". With `-E -dM`, `<string.h>` alone defines none of the four markers under newlib; the marker only shows up once some other header includes `<stdio.h>` (in an IDF/Arduino build, one does). The reason for including `<stdio.h>` here is still correct, only the example is a bit too specific.

**Not covered:** `loadFont()` / `drawBmpFile()` against a real file on a mounted filesystem (the probe calls `DataWrapperT<void>::open()` directly); physical hardware; ESP-IDF 6.x on S3/P4/C6; Arduino and other platforms beyond the compile matrix above.

Record with the full logs, symbols and probe sources: https://github.com/m5agent/agent-work-logs/blob/cc66f50e616aa2117965b2dc633019ecde70d3c1/records/m5gfx/2026-12-09-pr463-picolibc-file-wrapper/README.md
