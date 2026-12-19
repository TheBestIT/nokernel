#!/bin/bash
set -euo pipefail

ESP=build/esp

mkdir -p "$ESP/EFI/BOOT" "$ESP/assets/locales"
cp build/BOOTX64.EFI "$ESP/EFI/BOOT/BOOTX64.EFI"
cp build/kernel.elf "$ESP/kernel.elf"
cp build/locales/us.nkloc "$ESP/assets/locales/us.nkloc"
cp assets/fonts/terminus32x16.bmp "$ESP/assets/terminus32x16.bmp"
cp assets/signature "$ESP/assets/signature"
