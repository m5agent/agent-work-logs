# Code-level review notes

## Storage handoff and lock ordering

- `main/hal/storage/hal_storage.cpp` replaces the recursive ownership handling with
  `hal_storage_app_lock()` / `hal_storage_app_unlock()`, keeping `s_lock_depth` and
  `s_app_lock_depth` under the recursive mutex.
- `storage_apply_app_sync_locked()` verifies the APP mount read-only (`stat`, FAT info,
  `opendir`) and performs a deferred/USB-task mount switch with disconnect barrier and
  rollback on failure.
- `storage_verify_app_mount()` no longer performs a write probe, so ENOSPC does not block
  read/delete operations.
- `main/apps/app_server/app_server.cpp` releases the APP storage lock before
  `displayPhotoByPath()` in `h_photos_display()` and before the post-upload display call.
  This removes the previous storage-lock -> `_album_mutex` ordering; album paths consistently
  take `_album_mutex` then storage lock.

## Dependency updates

- Upstream tags: M5GFX `0.3.3` -> `0ef95eeccf50cfc4bd477419a4617abc14f049f0`;
  M5Unified `0.3.3` -> `161dff312b44daf9ffc53d2522c5a26a935c63fd`.
- `dependencies.lock` updates `m5stack/m5gfx` to 0.3.3 with component hash
  `1b96a0450f1aff01688c7a0559154a12e142ebbab509fc7d8a2b41ff821ddb93`.

## Defects / concerns

1. CI `Formatting Check (./)` fails only on `main/hal/storage/hal_storage.cpp`.
   clang-format reports violations at lines 61-75, 225, 274, 282, 306, 368, 650,
   822-836, 856, 1117-1122 (and possibly further lines in the same file).
2. `s_usb_write10_active` is set in `tud_msc_is_writable_cb()` for both MODE SENSE(6)
   (`0x1A`) and WRITE(10) (`0x2A`). It is cleared in `tud_msc_write10_complete_cb()` or
   `tud_msc_scsi_complete_cb(0x1A)`. TinyUSB only invokes those callbacks after the CSW
   status transfer completes; on host detach/bus reset TinyUSB resets the MSC state without
   invoking them, and `usb_event_cb()` (`TINYUSB_EVENT_DETACHED/ATTACHED`) does not clear
   the flag. A detach/reset in the middle of WRITE(10) or MODE SENSE can leave the flag
   set, causing the next `storage_drain_usb_write10()` to wait 2 s and fail the APP
   handoff until reboot, re-enumeration MODE SENSE, or a successful media switch.
3. Minor: `s_mount_event_result` is written from `storage_mount_changed_cb()` without the
   state spinlock; callers serialize mount operations under the storage lock.
