# Firmware flashing status

**A development-only ESP32-S3 app artifact exists, but it is incomplete for recovery and is not approved to flash. Do not flash the ESP32-S3 or DPS5005.** The repository also contains a computer-hosted simulator and local web UI.

Before a future ESP32 image can be considered flashable, the project must:

1. Identify the exact ESP32-S3 board and obtain a board-specific pinout and power design.
2. Implement firmware against a pinned ESP-IDF release with output-disabled boot and a physical emergency-off path independent of MCU firmware.
3. Build in CI and test using a host simulator and hardware-in-the-loop only after the safety circuit is independently qualified.
4. Define signed artifact provenance, versioning, partition layout, rollback behavior, and a repeatable serial recovery path.
5. Publish a release package with checksums and clear hardware compatibility, while explicitly stating any remaining qualification limits.

No flash commands are provided because board identity, partition map, firmware, and recovery are not established.
