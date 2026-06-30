# UEFI Serial Debug Logger

A UEFI DXE driver that dumps a full hardware report (BIOS, system, CPU, memory, PCI, storage)
over the COM2 serial port at the ReadyToBoot event. Identifies COM2 by walking ACPI device
paths (HID PNP0501, UID 1) instead of hardcoding an I/O address.

## Contents

```
SerialLogDxe/
  SerialLogDxe.c       — entry point, COM2 discovery, ReadyToBoot callback, LogPrint (serial)
  SerialLogDxe.inf      — module manifest
Library/HwInfoLib/
  HwInfo.c               — SMBIOS/PCI/Block IO enumeration (Print*Info functions)
  HwInfoLib.inf           — library manifest
Include/Library/
  HwInfoLib.h             — shared header (LogPrint contract + Print*Info declarations)
```

`HwInfoLib` calls `LogPrint()` but does not define it. `SerialLogDxe.c` provides the
implementation, sending ASCII bytes over `EFI_SERIAL_IO_PROTOCOL`. This is the same
indirection pattern as `DebugLib` — the library owns the interface, the consumer owns
the implementation.

## Building

This is an EDK2 package fragment, not a standalone build. To build it:

1. Copy `SerialLogDxe/`, `Library/HwInfoLib/`, and `Include/Library/HwInfoLib.h` into a
   package in your edk2 workspace (e.g. `MyPkg/`), matching this same directory layout.
2. Add a `MyPkg.dec` that declares the `HwInfoLib` class pointing at
   `Include/Library/HwInfoLib.h`.
3. In `OvmfPkgX64.dsc`, add:
   ```ini
   MyPkg/SerialLogDxe/SerialLogDxe.inf {
     <LibraryClasses>
       HwInfoLib|MyPkg/Library/HwInfoLib/HwInfoLib.inf
   }
   ```
4. In `OvmfPkgX64.fdf`, add:
   ```
   INF  MyPkg/SerialLogDxe/SerialLogDxe.inf
   ```
5. Build:
   ```bash
   source edksetup.sh
   build -p OvmfPkg/OvmfPkgX64.dsc -a X64 -t GCC5
   ```

## Testing in QEMU

```bash
rm -f /tmp/debug.log
qemu-system-x86_64 \
  -drive if=pflash,format=raw,file=Build/OvmfX64/DEBUG_GCC5/FV/OVMF.fd \
  -m 2G -nographic -net none \
  -serial mon:stdio \
  -serial file:/tmp/debug.log
```

First `-serial` is COM1 (console), second is COM2 (debug log). `Ctrl+A X` to quit, then
`cat -A /tmp/debug.log` — lines should end `^M$`, confirming CRLF conversion worked.
