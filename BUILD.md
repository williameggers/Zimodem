# Building Zimodem for the ESP32-S3 Pocket Dongle

This document describes the reproducible PlatformIO build for the Zimodem firmware on the **Pocket Dongle S3** (`ESP32-S3 N16R8`, 16 MB flash, 8 MB PSRAM), configured as a USB composite device: the modem on a **CDC (ACM)** serial port instead of a UART header, and the microSD card as a USB drive. After flashing, the dongle enumerates on a Linux host as `/dev/ttyACM0`, prints the Zimodem banner, and accepts normal Zimodem `AT` commands. The ESP32-S3's Wi-Fi radio is still used for all Internet connections, exactly as with other Zimodem ESP32 targets.

## Target and repository layout

| Path | Purpose |
| --- | --- |
| `.devcontainer/devcontainer.json` | Running development container; privileged so host USB serial devices are visible inside the container. |
| `.devcontainer/Dockerfile` | Installs build tools, creates the PlatformIO virtual environment at `/opt/platformio-venv`, puts `pio` on `PATH`, and adds the container's `vscode` user to `dialout`. |
| `boards/esp32-s3-devkitc1-n16r8.json` | Custom PlatformIO board definition: `ARDUINO_ESP32S3_DEV`, 16 MB flash, `qio_opi` memory type with `BOARD_HAS_PSRAM`, `ARDUINO_USB_MODE=1` (overridden in `platformio.ini`). |
| `platformio.ini` | PlatformIO environment `esp32-s3-pocket-dongle`; pins `espressif32@6.13.0` (Arduino-ESP32 2.0.17), selects the custom board, uses `zimodem/` as the source directory, and enables the USB composite device. |
| `zimodem/` | Firmware sources, including the vendored `src/libssh2` tree. |

The build does not require any additional apt packages beyond those already in the devcontainer image; PlatformIO downloads the ESP32 toolchain and Arduino framework on the first build.

## USB configuration

The dongle is a USB composite device with two functions: a CDC (ACM) serial port for the modem, and a mass storage device for the microSD card. It enumerates as `303A:4003`. In download mode the chip's ROM bootloader still appears as `303A:1001`.

`platformio.ini` selects this with:

```ini
build_unflags = -DARDUINO_USB_MODE=1
build_flags =
    -DZIMODEM_USB_MSC=1
    -DARDUINO_USB_MODE=0
    -DARDUINO_USB_CDC_ON_BOOT=0
```

`ARDUINO_USB_MODE=0` uses the USB-OTG peripheral with the TinyUSB stack in the Arduino core, instead of the USB Serial/JTAG peripheral chosen by the board definition. `ARDUINO_USB_CDC_ON_BOOT=0` lets the firmware start USB itself, once both functions are ready.

### Serial port

- `pet2asc.h` maps `HWSerial` to the TinyUSB CDC port and `DBSerial` to UART0.
- The terminal must assert **DTR**. Output is discarded while no terminal has the port open with DTR on, so the start-up banner is usually missed; send `ATI` to see it again.
- The modem's baud rate setting is still stored and reported, but USB ignores it. Opening the port at 1200 baud is safe and does not enter the bootloader.
- There are no CTS/RTS pins, so RTS/CTS flow control is always ready. GPIO19/20 (USB D-/D+) are not available to `AT&S`.

### SD card drive

- `zusbmsc.ino` is the only code that uses the card. It passes raw sectors to the USB host and never mounts the card, so any filesystem works.
- The slot uses 4-bit SDMMC: CLK 17, CMD 18, D0 16, D1 15, D2 48, D3 47. These pins are not available to `AT&S`.
- Cards can be inserted and removed while running; a change is noticed within about 3 seconds. Eject the drive on the host first. An ejected card stays hidden until it is removed and reinserted, or the dongle is plugged in again.
- USB full speed limits transfers to about 1 MB/s at best.
- Anyone who plugs in the dongle can read the card.

### Features turned off

`ZIMODEM_USB_MSC` turns off `INCLUDE_SD_SHELL`, `INCLUDE_HOSTCM` and `INCLUDE_COMET64`, because two users of one card would corrupt it. That removes `AT+SHELL`, `AT+HOSTCM`, `AT+COMET64` and the X/Y/Zmodem, Kermit and Punter transfers. The source is unchanged. To go back to the serial-only device with those features compiled in, follow the comment in `platformio.ini`.

## Status display

The Pocket Dongle S3 build enables the on-board 0.96-inch ST7735 status display with `-DZIMODEM_DISPLAY=1` in `platformio.ini`. The wiring and panel setup are the ones proven on this exact board by TinyBBS/TinyIRC:

| Function | GPIO |
| --- | ---: |
| TFT SCLK | 10 |
| TFT MOSI | 11 |
| TFT CS | 12 |
| TFT DC | 13 |
| TFT RST | 14 |

The panel is constructed with an 80x160 native size and ST7735 offsets `26, 1, 26, 1`, then rotated to 160x80 landscape. It uses the **Arduino GFX Library for Arduino** (`moononournation/GFX Library for Arduino`), not TFT_eSPI. The library is pinned to `1.5.9` because newer releases require an Arduino-ESP32 3.x header that is absent from the pinned 2.0.17 core.

The dashboard is refreshed at most once per second, with an immediate redraw when connection state changes, and redraws only changed text regions. It shows Wi-Fi state and RSSI, SSID, IP address, the configured serial rate (`SER`, for example `SER 38400`), open link count, current mode, and time or uptime. The `SER` value is the stored Zimodem baud-rate setting; it does not change the USB CDC line rate.

GPIOs 10-14 are removed from `pinSupport`, so `AT&S` cannot reassign the display pins. To disable the display at build time, remove `-DZIMODEM_DISPLAY=1`. To turn a compiled-in display off or back on at runtime, use `AT+DISPLAY=0` / `AT+DISPLAY=1` (query with `AT+DISPLAY?`, persist with `AT&W`).

SSH support is enabled by `INCLUDE_SSH` in `zimodem.ino`; no extra PlatformIO flag is required. After flashing, an SSH connection can be checked with `ATDS"user:pass@hostname:22"` (the `S` modifier selects SSH).

## Build

From the repository root in the running devcontainer, run:

```bash
pio run
```

That builds the default environment `esp32-s3-pocket-dongle`. You can also name it explicitly or run a clean build:

```bash
pio run -e esp32-s3-pocket-dongle
pio run -e esp32-s3-pocket-dongle -t clean
pio run -e esp32-s3-pocket-dongle -t clean && pio run -e esp32-s3-pocket-dongle
```

The first build downloads `framework-arduinoespressif32 3.20017.241212` (Arduino-ESP32 2.0.17), the Xtensa ESP32-S3 toolchain, and `tool-esptoolpy` into `~/.platformio`; later builds are incremental. Build outputs are written under:

```text
.pio/build/esp32-s3-pocket-dongle/firmware.bin
.pio/build/esp32-s3-pocket-dongle/firmware.elf
.pio/build/esp32-s3-pocket-dongle/bootloader.bin
.pio/build/esp32-s3-pocket-dongle/partitions.bin
```

The four images needed to flash the dongle are `bootloader.bin`, `partitions.bin`, `firmware.bin`, and `boot_app0.bin`. The last one is supplied by the Arduino core at `~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin`. PlatformIO uploads all four automatically; the host-side flashing route below packages them for you.

`platformio.ini` pins `platform = espressif32@6.13.0` so the build stays on the Arduino-ESP32 2.0.17 API documented in `README`. Newer PlatformIO `espressif32` releases may use newer Arduino-ESP32 cores; do not upgrade the platform without verifying the Zimodem API calls and the `HWCDC`/USB CDC behavior.

The build currently compiles with the existing upstream warnings (`-Wwrite-strings` string literal conversions and a few missing-return warnings); these are not new errors. A verified build in this container reports roughly 21% RAM and 18% flash usage (`firmware.bin` about 1.18 MB against the 16 MB flash partition table).

## Flash the dongle

There are two flashing routes. Route A uses PlatformIO inside the devcontainer, which works when Docker runs on a Linux host and the dongle is plugged into that host. Route B packages the four images so they can be flashed with esptool from a macOS or Windows host. Both routes write the same four images.

### Flashing route A: directly from the container (Linux host)

1. Connect the Pocket Dongle to the host with a data-capable USB-C cable. On the host Linux system it should appear as `/dev/ttyACM0` (the native USB Serial/JTAG port used by the bootloader and the application). Because the devcontainer is privileged, confirm the node is visible inside it:

   ```bash
   ls -l /dev/ttyACM* /dev/ttyUSB*
   ```

   If the device does not appear in the container, pass it explicitly in `.devcontainer/devcontainer.json` with `"runArgs": ["--device=/dev/ttyACM0"]` (and reopen/recreate the container), or check the host with `dmesg` for the enumeration. If the host assigns a different name, use that path below.

2. Check serial permissions. The image puts `vscode` in the container's `dialout` group (currently `20`), but the device node inherits the host's group ID. Check:

   ```bash
   ls -l /dev/ttyACM0
   id
   ```

   If the device group is not one of your groups, add the host GID when starting the container (for example `"runArgs": ["--group-add", "<gid>"]` in `.devcontainer/devcontainer.json`), or grant temporary access for a one-off flash (`sudo chmod 666 /dev/ttyACM0`). Replugging the dongle can recreate the node and reset permissions.

3. Flash from the repository root:

   ```bash
   pio run -e esp32-s3-pocket-dongle -t upload
   ```

   To select the port explicitly:

   ```bash
   pio run -e esp32-s3-pocket-dongle -t upload --upload-port /dev/ttyACM0
   ```

   The running firmware cannot be reset into download mode over USB, so do it by hand **before** uploading: unplug the dongle, hold **BOOT** (GPIO0) while plugging it back in, then release it. The port name may change. After flashing, unplug and replug the dongle to start Zimodem.

### Flashing route B: copy the images to a macOS or Windows host

Here the container only builds; the host does the flashing with a small tool called **esptool**. You do not need PlatformIO on the host.

#### 1. Collect the four files

Inside the container, from the repository root, run:

```bash
tools/pack-firmware.sh
```

It copies `bootloader.bin`, `partitions.bin`, and `firmware.bin` from `.pio/build/esp32-s3-pocket-dongle/`, adds `boot_app0.bin` from the Arduino core in `~/.platformio`, builds the merged single-file image `zimodem-pocket-dongle-merged.bin`, and writes `SHA256SUMS`. It then packages the folder as `firmware-for-host.zip` and `firmware-for-host.tar.gz` next to it. Run `pio run` first, or it will tell you the build is missing. The script uses `esptool` (from Python or PlatformIO's bundled `tool-esptoolpy`); install it with `pip install esptool` if neither is available. All generated paths are gitignored.

For a local VS Code dev container, the workspace folder is shared with the host, so `firmware-for-host/` is already in the same folder on your computer — open it in a host terminal. If the container is remote (for example GitHub Codespaces), right-click `firmware-for-host.zip` (or `firmware-for-host.tar.gz`) in VS Code's Explorer, choose **Download...**, and unpack it on the host before continuing.

#### 2. Install esptool on the host

**macOS** — open Terminal:

```sh
python3 -m venv ~/esptool-venv
~/esptool-venv/bin/pip install esptool
```

**Windows** — open PowerShell (the `py` launcher comes with Python installed from python.org):

```powershell
py -m venv "$env:USERPROFILE\esptool-venv"
& "$env:USERPROFILE\esptool-venv\Scripts\pip.exe" install esptool
```

If `py` is not found, install Python 3 from <https://www.python.org/downloads/> and tick **Add Python to PATH** during setup.

#### 3. Find the serial port

Hold **BOOT** while plugging the dongle into the host, then release it. This starts download mode, which is needed for flashing.

- **macOS:** run `ls /dev/cu.*` and look for something like `/dev/cu.usbmodem1101` or `/dev/cu.usbserial-1234`.
- **Windows:** open Device Manager → **Ports (COM & LPT)** and note the port, for example `COM10`. In PowerShell you can also run `[System.IO.Ports.SerialPort]::GetPortNames()`.

#### 4. Flash the four files

Change into the `firmware-for-host` folder on the host and run the command for your system, replacing the port with the one you found.

**macOS:**

```sh
~/esptool-venv/bin/esptool.py --chip esp32s3 --port /dev/cu.usbmodem1101 --baud 921600 \
  write_flash --flash_mode dio --flash_freq 80m --flash_size 16MB \
  0x0 bootloader.bin \
  0x8000 partitions.bin \
  0xe000 boot_app0.bin \
  0x10000 firmware.bin
```

**Windows (PowerShell):**

```powershell
& "$env:USERPROFILE\esptool-venv\Scripts\esptool.exe" --chip esp32s3 --port COM10 --baud 921600 `
  write_flash --flash_mode dio --flash_freq 80m --flash_size 16MB `
  0x0 bootloader.bin `
  0x8000 partitions.bin `
  0xe000 boot_app0.bin `
  0x10000 firmware.bin
```

The `--flash_mode dio` flag is required for the verified N16R8 board: the runtime image uses QIO/OPI memory, but the serial write must be DIO. Do not change it to `qio`. This rewrites only the firmware regions; it does not erase the NVS/SPIFFS configuration area. Success looks like `Hash of data verified` for each of the four files, followed by a reset. The folder also includes `zimodem-pocket-dongle-merged.bin`, a combined image built with DIO/16MB settings that can be flashed at address `0x0` instead of the four separate files. Unplug and replug the dongle afterwards to start Zimodem.

### Open the serial console

After flashing by either route, reset or power-cycle the dongle. From inside the devcontainer:

```bash
pio device monitor --port /dev/ttyACM0
```

`pio device monitor` is configured with `monitor_speed = 115200`, `monitor_dtr = 1`, and `monitor_rts = 0` in `platformio.ini`; the modem only sends output while DTR is asserted. USB CDC ignores the baud rate, so 115200 (or any other rate) is fine. Press `Ctrl-C` to exit the monitor. Close the monitor before running another upload.

On any Linux machine the dongle is plugged into, it appears as `/dev/ttyACM0`. Use a terminal program as that machine's user (ensure you are in `dialout` or otherwise have read/write access), for example:

```bash
screen /dev/ttyACM0 115200
# or: picocom -b 115200 /dev/ttyACM0
# or: pio device monitor --port /dev/ttyACM0
```

On macOS or Windows, use any serial terminal with the host port (for example `/dev/cu.usbmodem1101` or `COM10`) at 115200 baud; the baud setting is ignored by USB CDC.

On boot the firmware initializes SPIFFS and prints its startup banner, ending with `READY.` when no Wi-Fi network has been saved yet. Type `AT` (followed by Enter) and expect `OK`. `ATI` reprints the startup information. If the port is opened after the dongle has already booted, the boot banner may have been sent before the host attached; send `AT` or `ATI` to test the modem.

## Configure Wi-Fi and verify Internet use

Wi-Fi is handled entirely by the ESP32-S3's built-in radio through Zimodem's normal `ATW`/`AT+CONFIG` commands; no host-side network setup or USB network interface is involved. The dongle connects directly to the configured access point and makes its own TCP/HTTP/SSH/etc. connections.

Quick command-line setup over `/dev/ttyACM0`:

```text
ATW"YourSSID,YourPassword"
AT&W
ATI3
AT+PING"example.com"
```

- `ATW"SSID,PASSWORD"` joins the wireless network; `AT+CONFIG` provides the interactive configuration menu if you prefer prompts.
- `AT&W` saves the configuration (SSID/password, baud setting, listeners, etc.) to SPIFFS so it survives resets.
- `ATI3` shows the current wireless connection; a successful connection reports the SSID and DHCP address.
- `AT+PING"example.com"` checks DNS/Wi-Fi/Internet reachability.
- Typical connection tests work as documented in `README`, for example `ATC"hostname:port"` to open a connection or `ATDT"hostname:port"` to enter stream mode; `+++` returns to command mode. `ATZ` soft-resets the modem state while preserving the saved Wi-Fi configuration, and `AT&F86` reformats SPIFFS if you need to wipe saved settings.

No `pio run -t uploadfs` step is required: Zimodem formats and initializes its SPIFFS configuration partition at runtime on first boot.

## Troubleshooting

- **Build fails before compiling, with package download errors:** the first `pio run` needs network access to download the ESP32 platform packages. Re-run once network access is available; subsequent builds use `~/.platformio`.
- **No `/dev/ttyACM0`:** verify the cable supports data, check `dmesg` on the host, and confirm the dongle is not held in reset. If the host sees `/dev/ttyUSB0` instead, the board is using a USB-UART bridge rather than the native S3 USB port; use the path that appears. Confirm `/dev` visibility inside the privileged container as described above.
- **Permission denied on `/dev/ttyACM0`:** see the serial-permissions step above; the container's `dialout` GID may not match the host's device GID.
- **`pio device monitor` shows nothing:** make sure the terminal asserts DTR (already configured in `platformio.ini`), send `ATI`, and close any other program holding the port (including another monitor, ModemManager, or brltty). ModemManager can also send commands to the modem; add a udev rule or stop it while testing.
- **No SD card drive:** reinsert the card and wait a few seconds. An ejected card stays hidden until it is removed or the dongle is plugged in again. The debug console on UART0 (GPIO43, 115200 baud) reports when a card is ready, removed, or fails.
- **Drive slow, disappearing or not opening:** uncomment the three `ZIMODEM_USB_TRACE` lines in `platformio.ini` and rebuild. `AT+USBTRACE` then lists the drive's recent commands, card start-up attempts and errors. Run it before unplugging, as the trace is lost on restart.
- **Upload cannot connect:** enter download mode by holding BOOT while plugging in, as described above, check `/dev/ttyACM0` remains present, and try a lower upload speed (`-e esp32-s3-pocket-dongle` with `upload_speed = 115200` temporarily) or a different USB cable/port.
- **`tools/pack-firmware.sh` reports missing build output:** run `pio run` first. If it reports `boot_app0.bin` missing, run `pio run` so PlatformIO installs the Arduino core package, or set `PLATFORMIO_CORE_DIR` if your PlatformIO packages live somewhere other than `~/.platformio`.
- **No Zimodem response after flashing:** unplug and replug the dongle to leave download mode, and confirm that `platformio.ini` still passes the USB flags listed above.
- **Baud-rate or flow-control commands:** `ATB`/`AT&Kn`/`ATF0` settings are recorded by Zimodem, but USB CDC ignores the physical baud rate and has no CTS/RTS pins; RTS/CTS flow control is effectively always ready in this build.
- **Wi-Fi credentials not sticking:** settings are stored only after `AT&W`; check that the dongle is not resetting due to power or USB issues, and use `ATI3` to verify the saved connection.
