#!/usr/bin/env bash
# Package the ESP32-S3 flash images for flashing on a host computer.
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="$repo_root/.pio/build/esp32-s3-pocket-dongle"
out_dir="$repo_root/firmware-for-host"
archive="$repo_root/firmware-for-host.tar.gz"
zip_archive="$repo_root/firmware-for-host.zip"
merged_name="zimodem-pocket-dongle-merged.bin"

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

esptool_cmd=()
if [[ -n "${ESPTOOL:-}" ]]; then
  read -r -a esptool_cmd <<< "$ESPTOOL"
elif python3 -c "import esptool" >/dev/null 2>&1; then
  esptool_cmd=(python3 -m esptool)
else
  for candidate in "$core_dir"/packages/tool-esptoolpy*/esptool.py; do
    if [[ -f "$candidate" ]]; then
      esptool_cmd=(python3 "$candidate")
      break
    fi
  done
fi

if [[ ${#esptool_cmd[@]} -eq 0 ]]; then
  echo "error: esptool not found. Install it with 'pip install esptool' or set ESPTOOL." >&2
  exit 1
fi

rm -rf "$out_dir"
mkdir -p "$out_dir"
cp "$build_dir/bootloader.bin" "$out_dir/bootloader.bin"
cp "$build_dir/partitions.bin" "$out_dir/partitions.bin"
cp "$boot_app0" "$out_dir/boot_app0.bin"
cp "$build_dir/firmware.bin" "$out_dir/firmware.bin"

"${esptool_cmd[@]}" --chip esp32s3 merge_bin \
  -o "$out_dir/$merged_name" \
  --flash_mode dio --flash_freq 80m --flash_size 16MB \
  0x0 "$out_dir/bootloader.bin" \
  0x8000 "$out_dir/partitions.bin" \
  0xe000 "$out_dir/boot_app0.bin" \
  0x10000 "$out_dir/firmware.bin"

(cd "$out_dir" && sha256sum bootloader.bin partitions.bin boot_app0.bin firmware.bin "$merged_name" > SHA256SUMS)

rm -f "$archive" "$zip_archive"
tar -czf "$archive" -C "$repo_root" "$(basename "$out_dir")"
(cd "$repo_root" && zip -qr "$(basename "$zip_archive")" "$(basename "$out_dir")")

echo "Packed firmware images into:"
echo "  $out_dir"
echo "  $archive"
echo "  $zip_archive"
echo
echo "Flash the merged image from the host with:"
echo "  python -m esptool --chip esp32s3 --port PORT write_flash 0x0 $merged_name"
echo
echo "Or flash the four individual images with:"
echo "  esptool.py --chip esp32s3 --port PORT --baud 921600 \\"
echo "    write_flash --flash_mode dio --flash_freq 80m --flash_size 16MB \\"
echo "    0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin"
