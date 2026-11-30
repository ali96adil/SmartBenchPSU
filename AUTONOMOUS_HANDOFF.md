# SmartBenchPSU autonomous handoff

Updated: 2026-11-30 (Asia/Baghdad)

## Current campaign status

- Repository: `ali96adil/SmartBenchPSU`; branch: `codex/smartbenchpsu-autonomous-campaign`; Draft PR #1 remains open and unmerged; base `main` is `463029f0f547efe6287c51946de8b4212de8d960`.
- Exact live PR head: `e0cbb6c1b416925606ca34a68ae04e8babb3ea88`. Its code-bearing parent `5a2108b3143e31a12ababea742eb56ea64c40f64` contains the latest firmware/software changes; `e0cbb6c` is documentation-only and closes the requirements coverage audit.
- Exact PR-head CI: Software #46467310883 PASS; Browser E2E #46467310843 PASS; ESP-IDF v5.5.6 ESP32-S3 build/package/upload #46467310963 PASS.
- Latest development artifact #15402765631, `smartbenchpsu-development-only-e0cbb6c1b416925606ca34a68ae04e8babb3ea88`; GitHub ZIP archive SHA256 `ac690e449fa13b6f52fcbe214837a7630f85f25f80543b6391087c1f93c9a15b`; expires 2026-12-07 16:57 UTC. App-only, `flash_approved: false`, not approved for flashing or recovery. This archive digest is not the inner app-image digest.
- Software CI covers Python/C++ host tests, ASan/UBSan parser/policy corpora, GCC analyzer, immutable GitHub Action pin enforcement, externally serialized runtime stress and package provenance/determinism tests.
- No hardware was connected, measured or flashed. The app still starts fail-closed with no physical peripheral drivers or network transports.
- Mac-local ESP-IDF setup is still blocked. A fresh shell attempt returned “No usable execution environment is available”; no install or local build command ran in this session. GitHub Firmware CI is the current firmware build evidence, not proof of a local Mac build.

## Current continuation point

- Host-testable and CI-available work in the backlog is complete for the current safe, hardware-independent boundaries. All network integration remains blocked by SEC-01; physical interfaces and OTA integration remain blocked by HW-01..HW-07.
- Next campaign action: attach a local Mac execution environment, then install/pin ESP-IDF v5.5.6 and the ESP32-S3 tools using `docs/FIRMWARE_DEVELOPMENT.md`; run `idf.py --version` and `idf.py build` only. Do not connect a board and do not run flash, monitor, or erase commands.
- After local build verification, recheck live branch/PR/CI and select the next independently unblocked software task. Do not implement REST/SSE, BLE/AP, mDNS, MQTT transport, SCPI dispatch, or OTA writer until the security and hardware gates in `docs/AUTONOMOUS_BACKLOG.md` are resolved.
- Keep PR #1 Draft and unmerged; use normal commits only. No force push.
- Restart from the live branch tip, then read `AGENTS.md`, this file, and `docs/AUTONOMOUS_BACKLOG.md`; never trust a stale HEAD in a previous report.

## Session refresh — exact PR head `e0cbb6c`

- Revalidated PR #1 as open, Draft, unmerged, and mergeable. The branch remains `codex/smartbenchpsu-autonomous-campaign`.
- Exact-head workflow runs: Software #46467310883, Browser E2E #46467310843, Firmware #46467310963; all completed successfully.
- Confirmed artifact #15402765631 is available and matches workflow head `e0cbb6c1b416925606ca34a68ae04e8babb3ea88`. Its GitHub archive digest is `sha256:ac690e449fa13b6f52fcbe214837a7630f85f25f80543b6391087c1f93c9a15b`; it expires 2026-12-07 16:57 UTC. Package policy marks it app-only and not flash-approved.
- Attempted to start a shell to inspect/install locally. The execution service rejected the request because no usable environment is attached. Thus the Mac itself was not accessed; ESP-IDF was neither installed nor locally built in this session.
- Refreshed `docs/AUTONOMOUS_BACKLOG.md` with this live head, CI, artifact and local-environment blocker.
- No source code changed in this refresh; no hardware was connected, measured, or flashed.

## Completed batch — FW-03 Device Runtime coordinator

- Starting verified GitHub HEAD: `fa4aea8e4a81b32ed29c26a04995558ea8e52cf5`; code is committed on the same campaign branch as `cdda0e5` plus boot-result follow-up `d3197a1`. Draft PR #1 remains open and Draft.
- Added portable `DeviceRuntime`, which gates all software state requests through the Safety Core: one-shot boot, validated setpoints, sequence/age-checked measurements, explicit enable/disable, interlock/communication fault handling, explicit fault acknowledgement and watchdog reset.
- Follow-up review replaced an ambiguous boolean boot result with `BootResult::{StartedReady, StartedFaultLatched, AlreadyBooted}`, so callers cannot confuse “boot call accepted” with “runtime ready.”
- Invalid config, calls before boot, duplicate boot, and enable before fresh telemetry are rejected. Link loss latches the fault and drops the output request; link recovery alone does not clear it. A watchdog reset clears the booted gate, so explicit boot checks are required again.
- Replaced the app's direct Safety Core wiring with the coordinator; app boot still passes failing self-test/interlock/communication checks. No network/API, GPIO, UART or physical output driver exists.
- Local strict C++17 transition test PASS; it covers unconfigured and unsupported-schema rejection, boot gates, setpoint bounds, fresh telemetry, explicit enable, communication loss/acknowledgement, stale sample trip and watchdog reset. Python compile and all 56 tests pass; JS syntax, PWA manifest JSON and `git diff --check` pass.
- ESP-IDF v5.5.6 local `idf.py build`: PASS; image size `0x34270` bytes, 80% of default 1 MiB app partition free. Local build output SHA256 `cd3a006f02d89a1db118873f2e67cb3a03879490bde2e13a400253c42b1e5d13`; compiled from the local dirty worktree, not packaged or approved for flashing.
- The follow-up head `d3197a1` passed GitHub Software CI [#46441880566](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46441880566), Browser E2E [#46441880372](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46441880372), and ESP32-S3 firmware build [#46441880646](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46441880646). No hardware was connected or flashed. The coordinator is single-threaded policy code and has no locking/concurrent command-source test yet.
- Next task: implement an unqualified hardware-profile schema and bounded telemetry/fault-record interfaces while keeping every hardware capability disabled.

## Completed batch — FW-02 versioned config/NVS

- Base GitHub HEAD: `452c69507cc54d14a6b941e27d0b1f4feb2fca82`; same campaign branch and Draft PR #1. Software CI #46437199394, Browser E2E #46437199419, and ESP32-S3 build #46437199524 passed on that base.
- Implemented portable schema-v1 encoding/decoding and ESP-IDF NVS storage. Record format has a fixed little-endian layout and CRC-32. Defaults remain all-zero/unconfigured; the store rejects non-finite or non-positive limits, malformed/corrupt data and unsupported versions.
- Boot now calls NVS init/load and passes limits to Safety Core only when the config record is valid. Missing storage, corrupt data, unsupported versions, or NVS errors use empty invalid limits. NVS is not automatically erased; no credentials, hardware pin assignments or output state are persisted.
- First IDF build caught an undeclared `safety_core` component dependency; adding it fixed the ESP-IDF build. Current local ESP32-S3 build passes: image size `0x34180` bytes, 80% of the default 1 MiB app partition free.
- Strict C++17 codec test passes for zero defaults, valid round-trip, CRC, bad length/magic, unknown schema version, NaN/Inf and zero sample age. Python compile and 56 tests pass; JavaScript syntax, PWA manifest JSON and diff check pass.
- The build output SHA256 is `28aed291cf3b0647e48c02733142f51d764962db355e3b89804238cc39b27032`. It was built from a dirty worktree as a local development image only; it is not packaged, uploaded or approved for flashing.
- GitHub Firmware CI [#46439067816](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46439067816), Software CI [#46439067747](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46439067747), and Browser E2E [#46439067438](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46439067438) all PASS on `03c1996`. No hardware was connected, run or flashed. Version 1 has no known predecessor; no guessed migration is included, and future/unknown versions fail closed.
- Next task: implement a portable state-machine/runtime coordinator to bind validated config, boot diagnostics and Safety Core transitions.

## Previous completed batch — boot diagnostics and Task Watchdog

- Starting live HEAD was `2ab8dec8698eb7fe29c56b403d03d3ef6e4c6095`; the change is committed on the same campaign branch as `4756aa4d3bbbc8cc9a47ea3294cc82a816943aa1`. Draft PR #1 remains open and unmerged.
- `firmware/main/app_main.cpp` now emits a boot check naming the ESP32-S3 target, unqualified board profile, invalid/unqualified configuration, unimplemented self-test, unavailable telemetry and disabled peripheral I/O. It confirms the Safety Core remains fault-latched with output request OFF.
- Enabled ESP-IDF Task Watchdog at 5 seconds with panic-on-timeout and idle-task monitoring; the safe app task subscribes and feeds every second. This verifies compile-time wiring only; no on-target watchdog injection or reset behavior was tested. A watchdog restart is not a physical cutoff.
- `idf.py build` using ESP-IDF v5.5.6 for `esp32s3`: PASS locally after removing the deprecated `CONFIG_ESP_TASK_WDT` alias. Binary size `0x2f0b0`; 82% of the default 1 MiB app partition remains. The final incremental build completed without the prior Kconfig warning.
- Python compile and all 56 host tests: PASS. Strict C++17 safety-core, protocol and read-client checks PASS; JS syntax, PWA manifest JSON and `git diff --check` PASS. No hardware was connected or flashed. GitHub Software CI [#46436537682](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46436537682), Browser E2E [#46436537694](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46436537694), and ESP32-S3 firmware build [#46436537717](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46436537717) all PASS on `4756aa4`.
- Restored this handoff from readable `e73c27f` content after finding corrupted non-UTF-8 bytes at starting HEAD; published the valid UTF-8 repair together with the persistent backlog on the same branch.
- FW-02 subsequently added versioned NVS configuration; its current local implementation and tests are recorded at the top of this handoff. Hardware-specific values remain unset and output-enabled state is never persisted.

## Latest verified update — ESP-IDF safe-boot build scaffold

- Revalidated the live repository and Draft PR #1 on `codex/smartbenchpsu-autonomous-campaign`; starting HEAD was `fa4486ce8e950c9c888aa2d4ac067426a0deb02f`, PR open and unmerged.
- Pinned ESP-IDF v5.5.6 in `firmware/IDF_VERSION`, added an ESP32-S3 application scaffold, and included the bounded read-only DPS5005 client in its portable component. The application deliberately loads invalid/unqualified limits, checks that policy remains fault-latched/output-request-off, and initializes no GPIO, UART, Wi-Fi, BLE, or output-control path.
- Added a GitHub Actions firmware build using Espressif's official `espressif/esp-idf-ci-action` and documented matching macOS setup commands in `docs/FIRMWARE_DEVELOPMENT.md`.
- Host verification on this batch: Python compile and 56 unit/integration tests PASS; strict C++17 safety-core, DPS parser, and read-only client checks PASS; JavaScript syntax, PWA manifest JSON, and `git diff --check` PASS.
- ESP-IDF v5.5.6 and the ESP32-S3 compiler/debug tools were installed in an isolated Linux execution workspace. `idf.py build` for target `esp32s3` PASS; image size `0x2ef50` bytes and 82% of the default app partition remained free. This is a software build only; no image is approved for flashing and no hardware was connected or accessed.
- The execution host is Linux x86_64 rather than the user's Mac. The documented macOS install has not been run on the user's machine. GitHub firmware CI [#46430376911](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46430376911) PASS on `e73c27f5833f9b3b4fbdfa8b1f716d7e4d865081`. The documentation-only follow-up is at `2ab8dec8698eb7fe29c56b403d03d3ef6e4c6095`; Software CI [#46431040907](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46431040907) PASS on that head.

## Latest verified update — bounded C++ read-only client

- Continued on the existing `codex/smartbenchpsu-autonomous-campaign` branch and Draft PR #1; no new branch/PR and no merge.
- Added a C++ read-only DPS5005 FC03 client over an injected byte-exchange callback. It requires a nonzero caller-supplied timeout and allows 1–5 attempts. It retries only timeout, CRC, malformed, or wrong-byte-count responses; it stops on transport disconnect/error and model/address/function failures. It has no UART implementation or write/output API.
- Added host fixtures for successful retry after timeout, CRC exhaustion, disconnect stop, wrong-model stop, invalid retry/timeout inputs and request bytes. Updated the Software CI workflow to compile/run these checks; added the command and evidence limits to README/protocol/architecture/test-plan docs.
- Local validation: 56 Python tests PASS; strict C++17 host compile/tests PASS for the safety core, DPS5005 parser, and read-only client; JavaScript syntax, PWA manifest and documentation whitespace/local-link checks PASS.
- CI on batch commit `e60b9bf71e8b19b707a2b259018bdd1d6e07b3ee`: Software CI [#46285727302](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46285727302) PASS; Chromium browser E2E [#46285727251](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46285727251) PASS.
- Evidence scope remains host software only. No target firmware application/image, physical link, hardware test, measurement, or flash was performed. The callback must independently enforce timeout; exact V1.4 register scales/pinout/isolation remain unverified.

## Latest verified update — portable DPS5005 C++ parser candidate

- Same campaign branch and PR #1 remain in use; PR stays Draft and unmerged.
- Added `firmware/components/dps5005_protocol`, a portable ESP-IDF component candidate that builds a Modbus FC03 status request and validates/decodes a provisional 13-register response. It has no UART, GPIO, retry, setpoint write, output control, or firmware application integration.
- Added strict host C++ tests for the Modbus CRC vector, request bytes, model guard, provisional scaling, enum handling, exception response, framing/address/function/byte count and corrupted CRC. Test fixtures are synthetic and do not validate the DPS5005 V1.4 unit.
- Software CI workflow now compiles and runs this parser alongside the existing safety core; README and test plan include the reproducible command and limits.
- Local validation: 56 Python unit/integration tests PASS; strict C++17 safety-core and DPS parser builds/tests PASS; JS syntax, manifest JSON and whitespace checks PASS.
- GitHub Software CI [#46285117573](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46285117573) and Browser E2E [#46285117606](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46285117606) both PASS on code/doc commit `08316c6c1132ebe6f0c36fbe1a30667130b2e6cf`.
- The two CI workflows establish host software behavior only. No ESP-IDF firmware application/image, hardware test, wiring, measurement, or flash has been completed.

## Latest verified update — external protocol and isolation research

- Live PR check: PR #1 remains open, Draft, based on main at `463029f0f547efe6287c51946de8b4212de8d960`, and not merged. Campaign branch: `codex/smartbenchpsu-autonomous-campaign`.
- Latest code-bearing commit: `f1fbe82164b599685a726d45bbf2dfcbc009e2d5`. The campaign PR remains on the same branch; this handoff refresh is documentation-only.
- Added `simulator/smartbenchpsu/reference_profile.py`: an isolated, host-only, provisional DPS5005 V1.2 profile to build a 13-register status request, decode synthetic/observed-shaped response frames, retain model/version and raw power, calculate U×I separately, reject non-5005 models, and build bounded setpoint frame bytes. It has no serial transport and is not exposed by the simulator/API.
- Added 8 reference-profile tests and 9 protocol-peer tests (the complete Python suite now has 50 tests). Coverage includes CRC/status decode, model guard, enum unknowns, lock mapping, nominal range/resolution, simulated FC06/FC16 writes, explicit output enable, invalid operations, stale data, faults and restart-off behavior.
- The protocol peer is a separate synthetic software class exported by the simulator package. It has no connection to REST or serial hardware, applies only a narrow FC03/06/16 subset, and labels POWER scaling/firmware/input values as synthetic fixture conventions.
- Added an injected-transport, read-only FC03 client. The caller must supply a timeout; it performs one attempt by default and supports up to five bounded, repeated reads. It timestamps received samples and does not infer stale data from identical values. There is no serial implementation or write method.
- Reviewed ESPHome-DPS (Apache-2.0), OpenDPS (MIT), Johan Kanflo, BasicPI, DPS Wi-Fi module, SimpleDPS and RidenDPS; no third-party code, schematics, PDF pages or firmware copied. Factory DPS5005 V1.4 firmware remains the chosen route.
- Added `docs/EXTERNAL_REFERENCE_REVIEW.md`, `docs/ISOLATION_OPTIONS.md` and `docs/ENGINEERING_DECISIONS.md`. Preferred wiring candidate is a complete two-way UART isolator with isolated-side power, but no module is selected. ADuM1201 alone is insufficient because it does not supply isolated power, and it is reported unavailable locally. ESP32-S3 BLE-only support means a presumed Classic Bluetooth SPP link is not selected.
- Ground/shunt bypass, ATX return, J2, USB/sensor bridges and PS_ON separation remain unverified. Do not connect ATX ground directly to DPS input/output return or DPS J2 based on present evidence. No part purchase recommendation is made.
- Validation on code commit `f1fbe82`: Python compile and 56 unit/integration tests PASS; strict C++17 safety-core build/tests PASS; JS syntax, PWA manifest and local documentation-link audit PASS. GitHub Software CI [#46284191263](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46284191263) PASS; browser E2E [#46284191240](https://github.com/ali96adil/SmartBenchPSU/actions/runs/46284191240) PASS.
- Local browser E2E could not launch because the workspace Playwright Chromium binary was not installed and the system Chromium wrapper points to a missing executable. The matching GitHub browser E2E passed on the same code commit.
- No physical test, firmware build, hardware connection, measurement, flash, or firmware artifact was produced. Firmware and physical qualification remain NOT IMPLEMENTED/BLOCKED, respectively.

## Verified repository state

- Repository: `ali96adil/SmartBenchPSU`, public; authenticated GitHub connection reports admin/push access.
- `main` HEAD verified as `463029f0f547efe6287c51946de8b4212de8d960`, matching the supplied initial commit.
- Main tree contained eight files: `AGENTS.md`, `README.md`, and six `docs/*.md` files. There was no implementation or CI at that point.
- Development branch created: `codex/smartbenchpsu-autonomous-campaign` from the verified main commit.
- Previous tested baseline before the external-reference batch: `74465b1a3121dd944b425cf5e949aa20519f5ee1`. Latest code-bearing head is recorded in the update above.
- Execution environment came up empty rather than as a checkout. Local implementation is being built and tested in an isolated working directory; GitHub API is the available source-control route.

## Decisions

- Keep DPS5005 factory firmware. The V1.2 register profile is a host-only candidate; the map and J2 pinout are not accepted for physical control until V1.4 read-only measurements verify them.
- Prefer ESP-IDF as the future ESP32-S3 firmware baseline because the chip vendor documents provisioning, secure OTA and rollback. Pin the SDK release only when firmware/toolchain configuration begins.
- Use an offline Python simulator, generic RTU framing, and a separate provisional DPS5005 synthetic profile/peer. None performs serial I/O or exposes hardware commands.
- Keep physical output OFF after restart and reconnect; require an explicit subsequent enable command.
- Do not publish third-party schematics/screenshots or copy reference code. OpenDPS (MIT) and RidenDPS (GPL-3.0) are reference-only.

## Work completed in this batch

- Refined the host-testable safety core to report over-power separately from over-current, preserve the initiating fault until explicit acknowledgement, and immediately latch invalid/replayed/future-dated or stale telemetry. Regression coverage exercises trip reasons, output-off request, first-fault retention, and acknowledgement gates. This is software policy only and does not establish physical ratings or cutoff behavior.
- Added the missing Safety Manual, Hardware Inventory, and Test Plan documents; repaired README links and verified every local Markdown link resolves. Hardware values remain explicitly provisional/unqualified.
- Reviewed the user-supplied DPS5005 protocol V1.2 PDF. Recorded function codes 03/06/10, 8N1, inter-frame timing guidance, provisional register map and worked examples; explicitly tracked IOUT/CV-CC/POWER/S-INI errata. No serial driver or write path was enabled.
- Added generic Modbus function-06 and function-16 request builders plus strict write-acknowledgement validation. Added regression vectors matching the protocol's read, 24.00 V single-write, and 24.00 V/1.500 A multiple-write examples. These only build/test bytes offline and cannot access the device.
- Added software-only simulation model for setpoint bounds, CV/CC behavior, load changes, output state and protection trips.
- Added generic Modbus RTU CRC/request framing; no hardware-specific map or serial driver.
- Added fault injection for timeout, disconnect, corrupt CRC, malformed response, stale data, protection faults and restart.
- Added deterministic simulator/protocol/API tests and a bounded Python 3.12 plus Node 22 GitHub Actions workflow.
- Added preliminary comparison matrix, protocol evidence limits, hardware power/safety review, source-linked research register, MIT license and third-party notices, and project status README.
- Second batch adds a loopback-only JSON API for simulation configuration, telemetry, simulated output, load changes and fault injection; every response is marked `simulation_only`.
- Third batch adds a bilingual responsive local PWA shell with live simulator readings, graph, session Wh/Ah, local presets, auto-off timer, CSV export, theme/language preference and cached app shell.
- Documentation batch adds contributing/security/release/calibration/installation/flashing/recovery/firmware architecture/BOM/enclosure/qualification guidance and GitHub templates; all hardware-specific values remain TBD where evidence is missing.
- Portable C++ safety core was added as an ESP-IDF component candidate and host-tested. It has no GPIO/UART/output driver integration; its explicit test limits are not hardware ratings.
- Added a bounded, one-line SCPI-like simulator subset over JSON for output/settings/readback/reset; it does not establish raw SCPI transport or device command compatibility.
- Added Home Assistant MQTT Discovery payload generation and an API listing for telemetry-only entities; it does not connect to or publish to an MQTT broker and defines no control topics.
- Added a bounded simulator-only sequence runner and a two-step bilingual UI: monotonic timing, explicit pause/resume/stop, limit checking, one-hour total cap, and output OFF on completion/stop/fault. Fault latches now survive ordinary OFF commands until an explicit simulated fault clear. Host/API/browser checks were expanded for these behaviors; this does not qualify real-time timing or hardware shutdown.
- GitHub CI caught that the first sequence API commit omitted the server route file; the route integration was added in a follow-up, and the corrected head now passes both workflows.

## Test evidence

- `python3 -m compileall -q simulator tests`: PASS.
- `python3 -m unittest discover -s tests -v`: PASS, 56 tests on code head `f1fbe82` (includes reference profile, synthetic protocol peer and read-only injected-transport client).
- Latest C++ protocol batch: strict `g++ -std=c++17 -Wall -Wextra -Werror -pedantic` compile and host test for `dps5005_protocol`: PASS; software CI also builds it on commit `08316c6`.
- C++17 `safety_core` compiled with `-Wall -Wextra -Werror -pedantic`; 9 top-level deterministic host test scenarios: PASS, including distinct over-current/over-power classification, first-fault retention, and immediate invalid/stale measurement trips.
- GitHub issue/workflow YAML parses successfully; documentation whitespace check passes.
- `node --check web/app.js`: PASS; manifest parses as JSON; static UI assets have no external network dependency.
- Local Markdown-link audit: PASS; all relative links in the README and documentation resolve.
- GitHub Software CI run `46284191263` and Browser E2E run `46284191240` on code head `f1fbe82`: PASS, including sequence completion/output OFF, desktop/mobile layout, CV controls, CSV, Arabic RTL, theme, and offline shell.
- These results cover software simulation only; no embedded firmware build or physical test has run. The local `/usr/bin/chromium` wrapper still targets a missing binary, so browser verification is provided by GitHub Actions.

## Qualification status

- Software simulator, generic framing, provisional DPS profile/peer/read-only client, loopback JSON API, local PWA shell and bounded sequence UI: implemented; local checks, Software CI and Chromium E2E pass on the latest code-bearing head.
- Hardware wiring/protection/thermal design: desk review only; not approved for construction or power-up.
- DPS5005 UART, register map, pinout and isolation: BLOCKED pending physical read-only qualification.
- ESP32-S3 device firmware and on-device Web/PWA, MQTT, REST/SCPI, BLE/AP provisioning, OTA: NOT IMPLEMENTED. The existing Web/PWA and REST/SCPI APIs are simulator-only.
- Firmware artifact/release: none; no image is approved to flash.
- Physical qualification: NOT RUN; user is away from hardware.

## Rollback and next steps

The change set is isolated on the campaign branch. Revert software work only with a normal follow-up commit; never force-update main. Continue with host-testable firmware architecture and review before physical work. Complete the BOM only after component identities and ratings have evidence. Defer physical connection, flash, output enable, enclosure dimensions, and final protection values until the exact parts can be inspected and the gates in `docs/SAFETY.md` and `docs/TEST_PLAN.md` are satisfied.
