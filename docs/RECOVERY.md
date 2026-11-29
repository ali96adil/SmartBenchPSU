# Recovery plan status

There is currently no SmartBenchPSU firmware to recover or restore. The original DPS5005 firmware is to be preserved.

Before any future flash or firmware replacement:

- Verify the ESP32 board identity, boot mode, partition table and USB interface from primary documentation.
- Make and verify a complete read-only backup where technically and legally appropriate; record hashes and storage location. Never publish private/vendor firmware dumps.
- Obtain a known-good vendor recovery image from a legitimate source, or demonstrate a tested bootloader recovery path.
- Test update failure and rollback on the exact board, with the physical output disconnected and independently verified off.
- Write a recovery procedure with exact commands, expected prompts and success checks before allowing installation.

If a future update fails, isolate the power output, preserve logs, identify the boot state, and use only the verified board-specific procedure. Do not experiment with DPS5005 internal firmware or calibration settings.
