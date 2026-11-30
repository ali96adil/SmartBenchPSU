# Software and hardware test plan

## Scope and evidence rule

The plan separates host software verification from physical qualification. A passing simulator or CI run establishes only the tested software behavior; it does not establish electrical, thermal, electromagnetic, mechanical, or safety performance.

## Software tests available now

| Area | Verification | Current evidence | Limit |
| --- | --- | --- | --- |
| Simulator and protocol helpers | Python compile and `unittest` suite | 56 tests pass locally on the current protocol-simulator batch; GitHub CI status is tracked in AUTONOMOUS_HANDOFF.md | Idealized model plus an explicitly provisional DPS5005 synthetic profile/peer; no serial port or exact-unit qualification |
| Safety policy core | Strict C++17 host compile and deterministic scenarios | 9 top-level scenarios pass locally | No GPIO, relay, UART, ADC, watchdog, or physical disconnect integration |
| DPS5005 firmware-side protocol component | Strict C++17 host compile, CRC/frame/status fixtures | Host checks added for request bytes, model guard, scaling, enums, function/address/length and CRC | Portable IDF component candidate only; no UART transport or exact-unit qualification |
| DPS5005 firmware-side read-only client | Strict C++17 host compile with injected exchange callback | Timeout/CRC retry bounds, disconnect stop, model rejection and request bytes are covered | Callback is a test seam; no serial implementation, clock, task or physical link |
| Local UI | JavaScript syntax check and Chromium E2E workflow | Browser E2E passes on the latest UI-bearing code head | Browser tests use the simulator and synthetic data |
| API | Loopback-only API integration tests | Included in Python suite | No on-device REST server, authentication, or remote exposure |
| CI configuration | GitHub Actions | Software CI and browser E2E run on bounded workflows | CI is not hardware qualification and does not produce a flashable image |
| ESP32-S3 firmware scaffold | ESP-IDF v5.5.6 build for `esp32s3` | CI workflow added; result pending its first run | Boot-only scaffold; no board profile, peripheral access, DPS transport, or physical-control qualification |

The DPS5005 protocol peer accepts a narrow synthetic FC03/06/16 subset, checks request CRC/address, rejects unsupported ranges/functions, and can return timeout/disconnect/CRC/malformed fault behavior. The read-only host client tests injected transport, bounded retry, protocol failure, model rejection and output remaining OFF. Tests also cover stale data, latched protection and restart output-off. Conventions are deterministic test data, not verified DPS5005 V1.4 behavior.

## Before accepting future software changes

1. Run Python compilation and all unit/integration tests.
2. Compile the portable safety core with strict warnings and run its deterministic tests.
3. Run the browser E2E workflow after UI, API, or static-asset changes.
4. Review safety state transitions, output-off-on-reset behavior, bounded input handling, and simulator-only labeling.
5. Review changed dependencies and licenses; do not add a dependency without recording its source/license and purpose.
6. Verify the tested commit SHA matches the pull request head. Record failures and fixes in the handoff log.

## Firmware tests not yet available

An ESP-IDF application scaffold and pinned target build have been added. The first successful ESP-IDF CI run must be recorded before claiming target-build coverage. No firmware artifact is retained or approved for flashing; no hardware simulator or on-device firmware test harness exists. Further firmware CI should host-test portable logic, validate artifact hashes if artifacts are ever retained, and test OTA rollback in a controlled software environment. A build alone does not prove that a target board's pinout or power path is safe.

## Physical qualification gates

All physical entries remain blocked until the exact unit and safe test setup are available. Follow `HARDWARE_QUALIFICATION.md`; do not skip gates or infer results from photos or software. In particular, verify the exact power path, source/current limits, wiring and fuse coordination, ground/isolation boundaries, independent DC disconnect, independent OVP and thermal response, MCU-reset default-off behavior, cooling, and guarded enclosure before controlled output tests.

Do not conduct mains-side work, open the ATX supply, intentionally short the output, bypass protections, charge batteries, or flash unqualified firmware as part of this plan.
