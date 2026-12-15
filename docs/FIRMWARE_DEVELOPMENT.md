# ESP32-S3 firmware development setup

## Pinned SDK

The firmware scaffold and its CI build use ESP-IDF **v5.5.6** for the ESP32-S3.
The pin is recorded in `firmware/IDF_VERSION` and `.github/workflows/firmware-build.yml`.
Use the same release locally so build results match CI.

## macOS setup

Install Apple's command-line tools if they are not already present:

```sh
xcode-select --install
```

With Homebrew, install the host build tools and Python 3:

```sh
brew install cmake ninja dfu-util ccache python
```

Clone ESP-IDF and install only the ESP32-S3 toolchain:

```sh
mkdir -p ~/esp
git clone -b v5.5.6 --recursive https://github.com/espressif/esp-idf.git ~/esp/esp-idf-v5.5.6
cd ~/esp/esp-idf-v5.5.6
./install.sh esp32s3
```

For each new terminal session, load the SDK environment and build the firmware
scaffold:

```sh
. ~/esp/esp-idf-v5.5.6/export.sh
cd /path/to/SmartBenchPSU/firmware
idf.py build
python3 scripts/check_firmware_config.py sdkconfig
```

The build does not require a connected board. Do not run `idf.py flash`,
`idf.py monitor`, or `idf.py erase-flash` as part of software-only qualification.
The config check verifies the generated watchdog and FreeRTOS values used by
the build. If a local ignored `sdkconfig` is stale, move it aside and run
`idf.py reconfigure` before checking; `sdkconfig.defaults` is applied when
ESP-IDF generates a new configuration.

## Current firmware boundary

The project builds only a safe-start firmware scaffold. It initializes the
portable safety policy with invalid/unqualified limits, verifies that the
policy remains fault-latched with its output request off, and logs this state.
It has no board profile, GPIO/UART mapping, DPS5005 transport, network service,
physical output control, or approved flash artifact. CI app packages are development-only and incomplete for recovery. The FC03 parser and bounded
read client are linked as ESP-IDF components but are not invoked against a
device. Host fixtures remain provisional and do not qualify the V1.4 unit.

## Package readback

The CI packaging command reopens the development ZIP before upload. It
checks the SHA256 sidecar, exact member list, notice, app bytes against
the linked binary, target, ESP-IDF version, source and build revisions,
and development flags. A mismatch fails the command. This tests local
packaging integrity only. It supplies no trusted signature, OTA approval,
partition verification or recovery guarantee.
