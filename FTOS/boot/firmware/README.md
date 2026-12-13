# Raspberry Pi Boot Firmware Blobs

This directory contains prebuilt Broadcom/Raspberry Pi GPU boot firmware redistributed from the official `raspberrypi/firmware` repository. `FTOS/scripts/generate-image.py` copies these files alongside `config.txt` and `kernel8.img` into the FAT32 boot partition (`boot.img`) of `sd.img` so the same SD card image can boot on real Raspberry Pi 3 and Pi 4 boards.

> **Note for QEMU users:** `make qemu` passes `-kernel kernel8.img` directly to `qemu-system-aarch64`, which bypasses these firmware blobs and jumps straight into `kernel8.img`. They are only executed when booting `sd.img` on real Raspberry Pi hardware.

## File Guide

| File(s) | Board | Role |
|---|---|---|
| `bootcode.bin` | Pi 3 (BCM2837) | Second-stage GPU bootloader; initializes SDRAM and loads `start*.elf`. (Pi 4 stores this stage in onboard EEPROM.) |
| `start.elf` + `fixup.dat` | Pi 3 | Full GPU firmware (`start.elf`) and SDRAM split/relocation table (`fixup.dat`). Reads `config.txt`, loads `kernel8.img` to `0x80000`, and releases the ARM64 cores. |
| `start_cd.elf` + `fixup_cd.dat` | Pi 3 | Cut-down GPU firmware variant used automatically when `gpu_mem=16` is set in `config.txt`. |
| `start4.elf` + `fixup4.dat` | Pi 4 (BCM2711) | Full GPU firmware and SDRAM relocation table for Raspberry Pi 4. |
| `start4cd.elf` + `fixup4cd.dat` | Pi 4 | Cut-down GPU firmware variant for Raspberry Pi 4 (`gpu_mem=16`). |
| `armstub8-rpi4.bin` | Pi 4 | Prebuilt ARM64 boot stub compiled from `../armstub8.S` and selected via `armstub=armstub8-rpi4.bin` in `../config.txt`. Drops from EL3 to EL2, parks secondary cores in `wfe`, and branches CPU 0 to `kernel8.img`. |
| `LICENCE.broadcom`, `COPYING.linux` | All | Redistribution licenses required by Raspberry Pi firmware. |
