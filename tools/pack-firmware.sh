#!/usr/bin/env bash
# Package the four ESP32-S3 flash images for flashing on a host computer.
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="$repo_root/.pio/build/esp32-s3-pocket-dongle"
out_dir="$repo_root/firmware-for-host"
archive="$repo_root/firmware-for-host.tar.gz"

required_files=(bootloader.bin partitions.bin firmware.bin)
missing=false
for name in "${required_files[@]}"; do
  if [[ ! -f "$build_dir/$name" ]]; then
    echo "error: build output is missing: $build_dir/$name" >&2
    missing=true
  fi
done

if [[ "$missing" == true ]]; then
  echo "Run 'pio run' from the repository root first." >&2
  exit 1
fi

core_dir="${PLATFORMIO_CORE_DIR:-$HOME/.platformio}"
boot_app0="$core_dir/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
if [[ ! -f "$boot_app0" && -f "$repo_root/esp32_prod_bin/boot_app0.bin" ]]; then
  boot_app0="$repo_root/esp32_prod_bin/boot_app0.bin"
fi

if [[ ! -f "$boot_app0" ]]; then
  echo "error: boot_app0.bin not found in the Arduino core or esp32_prod_bin/" >&2
  echo "Run 'pio run' from the repository root first, or set PLATFORMIO_CORE_DIR." >&2
  exit 1
fi

rm -rf "$out_dir"
mkdir -p "$out_dir"
cp "$build_dir/bootloader.bin" "$out_dir/bootloader.bin"
cp "$build_dir/partitions.bin" "$out_dir/partitions.bin"
cp "$boot_app0" "$out_dir/boot_app0.bin"
cp "$build_dir/firmware.bin" "$out_dir/firmware.bin"

rm -f "$archive"
tar -czf "$archive" -C "$repo_root" "$(basename "$out_dir")"

echo "Packed firmware images into:"
echo "  $out_dir"
echo "  $archive"
echo
echo "Flash from the host with:"
echo "  esptool.py --chip esp32s3 --port PORT --baud 921600 \\"
echo "    write_flash --flash_mode dio --flash_freq 80m --flash_size 16MB \\"
echo "    0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin"
