# Recovery plan status

SmartBenchPSU builds a development application only. Preserve the original DPS5005 firmware. No release image, board recovery package or OTA installation is approved.

## What runs on the development ESP32-S3

Startup reads the running partition via ESP-IDF and logs factory, valid,
pending or unknown. The development app does not start a transfer, confirm
an image, mutate boot metadata or request a reboot. Its boot port is
unqualified. Default partition and bootloader settings are unchanged.

## Update sequence under test

1. Staging requires a previously authenticated candidate, nonempty expected
   digest, exact size and a deadline. Its port must restrict writes to the
   inactive slot. Out-of-order data, loss of output-off evidence, timeout or
   failed verification abandons the candidate. An interrupted transfer must
   leave the old boot target selected even if no cleanup callback runs.
2. Verify the stored bytes, signed image and version before a separate
   selection operation. On ambiguous selection failure preserve both images
   and require inspection. Never erase a potentially selected partition.
3. Recreate BootTrial on each boot. Supply renewed evidence for the actual
   running image. Normal boots do not require a trial. Pending images require
   a verified fallback and a bounded trial of at most 60 seconds. The owner
   must poll independently of network activity.
4. Require self-test, valid configuration, ready runtime and independent
   output-off evidence before confirmation. Read back the partition state.
   Failed health or timeout requests rollback only for a pending image with
   a usable fallback and output confirmed off. Unknown state, lost isolation,
   failed rollback or ambiguous confirmation requires manual recovery.
5. A hard reset cannot run application cleanup. Recovery across that reset
   depends on a qualified rollback-enabled bootloader and previous image.
   A rollback request is not proof that the previous image subsequently ran.

The ESP-IDF boot adapter requires explicit qualification and bootloader
rollback support, excludes anti-rollback configurations and defaults to
inspection only. The host suite uses substitute partition calls and a fake
inactive store. It does not validate signing, partition writes, bootloader
selection after power loss, or physical recovery. A real transfer source,
trusted public key, inactive partition writer, trial owner and exact board
evidence remain outstanding. Never treat the synthetic digest as a real hash.

Run `bash firmware/scripts/test_ota_trial.sh` on a host. Reference the
[ESP-IDF OTA API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/ota.html)
and [pinned 5.5.6 source](https://github.com/espressif/esp-idf/blob/v5.5.6/components/app_update/esp_ota_ops.c).

## Board prerequisites

Before any future flash or firmware replacement:

- Verify the ESP32 board identity, boot mode, partition table and USB interface from primary documentation.
- Make and verify a complete read-only backup where technically and legally appropriate; record hashes and storage location. Never publish private/vendor firmware dumps.
- Obtain a known-good vendor recovery image from a legitimate source, or demonstrate a tested bootloader recovery path.
- Test update failure and rollback on the exact board, with the physical output disconnected and independently verified off.
- Write a recovery procedure with exact commands, expected prompts and success checks before allowing installation.

If a future update fails, isolate the power output, preserve logs, identify the boot state, and use only the verified board-specific procedure. Do not experiment with DPS5005 internal firmware or calibration settings.

## Detached verification

The 88-byte signed header contains seven ASCII bytes SBPSU01, a purpose
byte (0 development, 1 release), the NUL-padded target esp32s3 (8 bytes),
a NUL-padded board ID (32 bytes), big-endian unsigned version and length
(4 bytes each), then the 32-byte SHA-256 of the exact application.
ECDSA P-256 signs the header using SHA-256. Signature and public key use DER.
The key is an independent trusted input in uncompressed SPKI form. Never
accept a key, board identity, capacity or installed version from the package.

Run `bash firmware/scripts/test_signed_update.sh` for local verification.
The test uses disposable keys in a private temporary directory. Only random
bytes are signed with the release-purpose flag. The actual linked development
app is exercised in CI with purpose zero. No key or signature is uploaded.
The release-purpose path has no production signer or trust anchor in this repo.

The shared verifier streams the image in 512-byte blocks. Use begin_signed
on a worker with a stable input and independent safety supervision. Recheck
the stored digest before slot selection. Never use injected policy facts
from a client. A detached signature does not implement ESP Secure Boot.
