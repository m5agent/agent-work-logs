# ESP32-C6 console diagnosis

The same C6 UIFlow2 image booted in the QEMU board lane but showed only ROM
messages through `esp-emu --console uart0`.

Matching the NanoC6 ELF to the running image showed:

```text
app_main -> mp_task -> mp_init -> pyexec_file_if_exists("boot.py")
stack: mp_hal_stdout_tx_strn -> ulTaskGenericNotifyTake
```

The application was waiting for USB-Serial/JTAG TX completion, not rebooting.
Running the same image with `--console usb-jtag` produced the application
banner and all probe markers.

Follow-up change: C6 matrix entries declare `network_console: usb-jtag`, and
Device Service uses that value for `generic-observe` unless explicitly
overridden.
