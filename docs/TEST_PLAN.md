# Software and hardware test plan

## Scope and evidence rule

The plan separates host software verification from physical qualification. A passing simulator or CI run establishes only the tested software behavior; it does not establish electrical, thermal, electromagnetic, mechanical, or safety performance.

## Software tests available now

| Area | Verification | Current evidence | Limit |
| --- | --- | --- | --- |
| Simulator, protocol helpers, artifact packaging, firmware-config guard | Python compile and `unittest` suite | 69 tests pass locally on the target/watchdog-configuration batch; GitHub CI status is tracked in AUTONOMOUS_HANDOFF.md | Idealized model plus an explicitly provisional DPS5005 synthetic profile/peer; package checks do not approve flashing |
| Safety policy core | Strict C++17 host compile and deterministic scenarios | 9 top-level scenarios pass locally | No GPIO, relay, UART, ADC, watchdog, or physical disconnect integration |
| DPS5005 firmware-side protocol component | Strict C++17 host compile, CRC/frame/status fixtures | Host checks added for request bytes, model guard, scaling, enums, function/address/length and CRC, plus a deterministic 4096-frame corpus under ASan/UBSan and GCC analyzer | Portable IDF component candidate only; no UART transport or exact-unit qualification |
| DPS5005 firmware-side read-only client | Strict C++17 host compile with injected exchange callback | Timeout/CRC retry bounds, disconnect stop, model rejection and request bytes are covered | Callback is a test seam; no serial implementation, clock, task or physical link |
| Firmware config codec | Strict C++17 host compile; binary schema round-trip and invalid/corrupt/future-version fixtures | v1 round-trip, zero defaults, CRC, length, magic, non-finite values and unsupported schema covered | NVS adapter is ESP-IDF build-tested only; no flash fault injection or on-device NVS test |
| Firmware device runtime | Strict C++17 transition tests plus serialized concurrent-caller stress | Invalid config, one-shot boot, startup gates, stale telemetry, output-off on link loss/reset, explicit fault acknowledgement, and concurrent callers serialized under a host mutex pass in CI | `DeviceRuntime` itself remains single-threaded; this checks its caller contract, not internal thread safety or any RTOS owner queue |
| Hardware profile | Strict C++17 host tests for schema validation and capability gates | Default and unqualified profiles expose no physical capability; output requires a physically qualified profile plus explicit isolation, independent cutoff and OVP evidence | Synthetic fixtures are test-only; no board profile is installed or physically qualified, and no pin or polarity is represented |
| Runtime history | Strict C++17 host tests for fixed-capacity rings and DeviceRuntime recording | Retains the newest 16 accepted telemetry records and 16 numeric-only fault events; verifies chronological order, oldest-record rotation, typed snapshot, acknowledgement events and invalid-timestamp marking | In-memory typed snapshot only; no flash persistence or network export API yet; ring is single-threaded and does not claim durability |
| Guarded hardware services | Strict C++17 mock-port tests | Unconfigured and invalid profiles block calls before the port; qualified synthetic fixture exercises local input, thermal, fan and ATX standby/run abstractions; unavailable port returns `Unsupported` | Mock-only. No GPIO, polarity, thresholds, peripheral driver, independent cutoff or physical behavior is implemented or qualified |
| Provisioning policy | Strict C++17 host state-machine checks | Missing pairing authorization, per-device secret readiness, encrypted-store readiness, output-off, fallback conditions and bounded timeout reject start; completion requires authenticated secure session and verified network connection | Policy only: no actual BLE/AP transport, credential storage, NVS encryption, credential values or real authentication implementation |
| Local UI | JavaScript syntax check and Chromium E2E workflow | Browser E2E passes on the latest UI-bearing code head | Browser tests use the simulator and synthetic data |
| API | Loopback-only API integration tests | Included in Python suite | No on-device REST server, authentication, or remote exposure |
| Development artifact packaging | Host packaging tests and archive inspection | Package contains only the app binary, provenance manifest, development-only notice and ZIP SHA256 sidecar; marked `flash_approved: false` | Does not include bootloader/partition table or establish a recoverable or flashable image |
| CI configuration | GitHub Actions | SHA-pinned Actions with an automated pin checker; software CI, browser E2E and pinned ESP-IDF firmware build; artifact retention 7 days | CI is not hardware qualification and artifact is not approved for flashing |
| ESP32-S3 firmware scaffold | ESP-IDF v5.5.6 build for `esp32s3` | Local clean build passes; latest image size `0x347b0` bytes with 79% free in the default 1 MiB app partition; CI verifies generated target, watchdog and tick settings before packaging | Boot-only scaffold with Task WDT, NVS configuration and unconfigured hardware profile; no runtime watchdog injection test, peripheral access, DPS transport, or physical-control qualification |

The DPS5005 protocol peer accepts a narrow synthetic FC03/06/16 subset, checks request CRC/address, rejects unsupported ranges/functions, and can return timeout/disconnect/CRC/malformed fault behavior. The read-only host client tests injected transport, bounded retry, protocol failure, model rejection and output remaining OFF. Tests also cover stale data, latched protection and restart output-off. Conventions are deterministic test data, not verified DPS5005 V1.4 behavior.

## Before accepting future software changes

1. Run Python compilation and all unit/integration tests.
2. Compile the portable safety core with strict warnings and run its deterministic tests.
3. Run the browser E2E workflow after UI, API, or static-asset changes.
4. Review safety state transitions, output-off-on-reset behavior, bounded input handling, and simulator-only labeling.
5. Review changed dependencies and licenses; do not add a dependency without recording its source/license and purpose.
6. Verify the tested commit SHA matches the pull request head. Record failures and fixes in the handoff log.

## Firmware tests and limits

An ESP-IDF application scaffold and pinned target build are available. Local `idf.py build` for ESP32-S3 passes with boot diagnostics, Task Watchdog, NVS config load integration and the hardware-profile output gate. Host tests cover unconfigured profiles and synthetic capability fixtures. The application still initializes no GPIO, UART, network or power path and always supplies an unconfigured profile. No runtime watchdog-fault injection, NVS flash fault injection, hardware simulator, or on-device test harness exists. No image is approved for flashing; a build does not qualify board pinout, electrical behavior, or physical cutoff.

## Physical qualification gates

All physical entries remain blocked until the exact unit and safe test setup are available. Follow `HARDWARE_QUALIFICATION.md`; do not skip gates or infer results from photos or software. In particular, verify the exact power path, source/current limits, wiring and fuse coordination, ground/isolation boundaries, independent DC disconnect, independent OVP and thermal response, MCU-reset default-off behavior, cooling, and guarded enclosure before controlled output tests.

Do not conduct mains-side work, open the ATX supply, intentionally short the output, bypass protections, charge batteries, or flash unqualified firmware as part of this plan.

## 14 December regressions

Run `python3 -m unittest discover -s tests` for the loopback timer, request
serialization, sequence interruption, JSON input validation and offline FC03
pair tests. For timer expiry, verify the in-memory model before any follow-up
API read. A GET advances the model and could mask a missing background tick.
Run `bash firmware/scripts/analyze_host.sh` with GCC for object-level analysis
of the portable sources. Do not count syntax checking as analyzer evidence.
The browser test verifies manual countdown across reload, final sequence
position and unknown output on loss of telemetry. No electrical evidence is
produced by these checks.
