# M5IOE1 issue 21 hardware evidence

This package contains the patch and raw evidence referenced in the follow-up
comment for `m5stack/m5stack-linux-dtoverlays#21`.

## Contents

- `0002-m5ioe1-iio-share-parent-state.patch`: reviewed parent-state wrapper fix.
- `m5ioe1-w1-build.txt`: real Linux 6.18.39-v8 module build with `W=1`.
- `m5ioe1-iio-fixed.txt`: physical first-read validation.
- `m5ioe1-iio-concurrency.txt`: initial 8 x 250 hardware stress run.
- `m5ioe1-lockdep-run1.tar`: first 14,000-sequence lockdep run. It retained
  unrelated display/SPI GPIO warnings and is included for transparency.
- `m5ioe1-lockdep-run2.tar`: clean isolated 14,000-sequence acceptance run.

## Acceptance result

The second lockdep run used a physical Cardputer Zero and a debug kernel with
`CONFIG_PROVE_LOCKING`, `CONFIG_DEBUG_LOCK_ALLOC`, `CONFIG_DEBUG_MUTEXES`,
`CONFIG_DEBUG_LOCKDEP`, `CONFIG_DEBUG_ATOMIC_SLEEP` and `CONFIG_LOCK_STAT`.

It completed 2,000 + 4,000 + 8,000 concurrent M5IOE1 IIO sequences. Lockdep
remained enabled, `locking-errors.txt` and `dmesg.delta.txt` were empty, and no
M5IOE1 locking defect was reported.

## SHA-256

```text
1cc9c83c2d624f26ba36246798e7af658b4de53335ad24dfc87ea250fe5d88c8  0002-m5ioe1-iio-share-parent-state.patch
e18973a4077cd5a11e6eceda72b4598f5626252345491fb6fbb0e82a8bfd5ded  m5ioe1-w1-build.txt
21c3a2a856ee65ec9fbfa24ecca533099ae7d0f592896528690e92773cd10df5  m5ioe1-iio-fixed.txt
d5925926fd3dcf8a3800023ebfe2c2730f6d33f98f8308167aa12a7a8de8a3ed  m5ioe1-iio-concurrency.txt
11bb3b5892c5d1f3c449fbabccbdc7ac328b10df1f434adc2fa299775bc45186  m5ioe1-lockdep-run1.tar
b76b935e8241e8207caec14b3277c5c1d7a97abd0f34a8a1d137d98143f027bb  m5ioe1-lockdep-run2.tar
```

The package intentionally excludes credentials, SSH material, network
configuration and persistent user data.
