# First boot diagnostics (approval required)

This is a separate ESP-IDF v5.5.6 project. It has no power control, GPIO,
network, provisioning, OTA installer or NVS access. It reports flash and
PSRAM initialization, reset reason, heap and uptime over USB Serial/JTAG.
The watchdog is enabled. Build it from this directory with `idf.py build`.
Building does not program the device.

The profile targets the observed ESP32-S3 revision 0.2, 8 MB flash and
embedded 2 MB PSRAM. Quad PSRAM is a candidate configuration; the carrier
identity and successful PSRAM initialization still require confirmation.
The flash interface is conservatively configured for DIO. The separate
partition table contains a single 3 MB factory app and does not provide OTA.

The generated bootloader, partition table and app are in `build/`. Review
`build/flasher_args.json` for offsets and settings before any future use.
No image is approved for programming. First confirm the isolated USB-only
setup, verify two matching full-flash backups, and obtain explicit approval
before the first write. Existing NVS and application data would be replaced
by a full restore; retain the original backup privately outside Git.

Recovery plan after authorization: enter ROM download mode, verify chip and
security state again, verify the backup SHA256, and restore the complete
8 MB image to offset zero using the matching flash settings. Do not burn
eFuses or erase the chip. Recovery has not been physically tested.

## Application diagnostics build

The full application can also be built for the observed flash size using
`idf.py -B build-bench -D SDKCONFIG="$PWD/build-bench/sdkconfig" -D 'SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.bench-diagnostics' build`
from `firmware/`. This profile retains the application's locked policy and
optional private network profiles. It uses one 3 MB factory slot; OTA is not
available in this layout. It is a separate build from the first-boot probe.
Do not program either build before explicit approval and hardware review.

For the next Wi-Fi-only diagnostic build, add `sdkconfig.wifi-diagnostics`
after the bench defaults and use a fresh build directory and SDKCONFIG:

```sh
mkdir -p build-wifi
idf.py -B build-wifi -D SDKCONFIG="$PWD/build-wifi/sdkconfig" -D 'SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.bench-diagnostics;sdkconfig.wifi-diagnostics' build
```

This build requires a separately provisioned private station profile to join
Wi-Fi. Review the NVS partition and credential handling before any write.
No MQTT connection is compiled in this variant. Its NVS partition is at
0x400000, separate from the original bridge NVS at 0x9000. Provisioning that
partition requires separate approval and a private local profile.
