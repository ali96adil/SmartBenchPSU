# SmartBenchPSU autonomous development backlog

Updated: 2026-12-15 (Asia/Baghdad)

## Station connection observed

- Station DHCP and HTTP listener started on the board. Mac and board were on
  different subnets; browser and REST access remain to be verified on the LAN.

## Wi-Fi firmware boot

- Wi-Fi variant programmed and verified. Boot passed; no station profile is
  present. User entry of a private credential is needed for the Wi-Fi test.

## First authorized probe boot

- Three files programmed and hashes verified. Normal boot, 8 MB flash, 2 MB
  PSRAM memory test and short uptime observation passed. See
  [bring-up evidence](BRINGUP_STATUS.md).
- Device network tests remain pending; the first probe contains no Wi-Fi.
- Wi-Fi diagnostics now builds with MQTT disabled and isolated NVS at
  0x400000. Provisioning and device testing await separate write approval.

## Local first-boot preparation

- Read-only inspection and matching full-flash backups completed. See
  [bring-up evidence](BRINGUP_STATUS.md). The carrier identity remains unknown.
- Built the isolated first-boot probe and the 8 MB bench diagnostics variant.
  First programming and all live network checks await explicit approval.

This file and [`AUTONOMOUS_HANDOFF.md`](../AUTONOMOUS_HANDOFF.md) are the restart sources for the autonomous campaign. Keep issue state and evidence current; a code build is not hardware qualification.

## 2026-12-15 — direct MQTT diagnostics

- Parent 939ee92 compiled the direct variant. The default development build now includes the station-only TLS publisher gated by a private broker profile. Six direct diagnostics and eight simulator entities are separated. See integrations/README.md for configuration, the Arabic dashboard and outage alert.
- Test the driver with bash firmware/scripts/test_direct_mqtt.sh and check broker replay, embedded preflight, read-only HTTP SCPI and alternate OTA compilation in CI. No board provisioning, real TLS handshake, Home Assistant import, output control or OTA installation has occurred.
- Hardware integration still requires a board-qualified profile, recovery test, independent cutoff and reverse-current protection. Revert this batch then 939ee92 to remove the direct publisher.

## 2026-12-15 — simulated supply startup and trip

- PowerSequence requires explicit local reset, new start and separate ATX and boost feedback. It withdraws permission and clears timed output requests on emergency, bad feedback or timeout. Tests cover eight synthetic fault paths and the integrated timer trip. No GPIO or physical protection claim.
- CI renders the inactive example schedule with synthetic states. No deployment to a home instance. Check software CI and ESP builds. Revert this batch to remove the supervisor helper and template test.

## 2026-12-15 — HA automation and device timer

- Home Assistant takes priority over BLE. See integrations/README.md. Revision 4b1b23b passed real loopback Mosquitto discovery, replay rejection, forced bridge outage and timed simulator OFF. No connection to a home broker. The only hardware mode is locked diagnostics.
- Added an atomic simulator timed-start route and SCPI commands. The separate firmware DeviceRuntime supports one-shot, bounded timed requests. No remote output routing. The quadrature decoder changes requested setpoints in Ready only. No pins or UART writes assigned.
- PartitionStage re-verifies signed content from inactive flash before selection. The alternate CI build enables rollback compilation. Default writer remains blocked. No live update owner or production credentials. Requires a valid running OTA slot, qualified recovery, boot-time evidence and confirmed output off.
- Test both firmware builds and broker CI. Physical controls, independent trip, boost and ATX require board evidence. Revert the timer batch and 4b1b23b in reverse order to remove this integration.

## 2026-12-15 — bilingual boot diagnostics

- The home dashboard shows the running partition state and device settings load result. Unknown input clears the corresponding row. No credentials, telemetry or installation commands are exposed.
- Firmware, software and browser checks passed on 70019e9. Both iOS builds passed on 2d9aa6e. The iOS job on 70019e9 was cancelled before steps ran and a retry was requested.
- Check CI on this revision. Physical trials and the managed storage and event bindings remain outstanding. Revert this change to remove the two optional fields.

## 2026-12-15 — station trials and recovery audit

- Corrected the iOS callback captures after Xcode rejected 6356fc2. Signed metadata is copied before reader callbacks. A communication fault now requires every input to be newer than the failure before recovery.
- The optional ESP-IDF station adapter uses the idle, exclusively owned STA in RAM. It checks the trial ID, interface, assigned IPv4, actual SSID and authentication mode. On failure it restores the previous idle configuration. A failed restore blocks reuse. Test with bash firmware/scripts/test_station_trial.sh (13 injected cases).
- The owner must drain old Wi-Fi events, preserve the originating generation, dispatch got_ip on its serialized task and provide an atomic encrypted VerifiedStore. No default store, new advertising, shared home connection takeover, physical output or OTA installation. app_main still runs the locked supervisor and optional home diagnostics.
- Check both firmware variants and iOS CI before using the branch. Revert this batch to remove the trial adapter. Remaining device gates are SEC-01 and HW-01 through HW-07.

## 2026-12-15 — Arabic iPhone setup client

- Parent ad8d8bc passed branch and PR builds including the NimBLE variant. Added protocol version, encrypted status polling, an unsigned iOS 17 SwiftUI client and a Swift-to-C++ packet test.
- Check iPhone setup client and both firmware CI jobs. No phone installation, device secrets, enabled advertising or physical tests. See ios/README.md. Revert this batch for rollback.
- NEXT audit software paths against live app_main and outstanding board-specific bindings.

## 2026-12-15 — opt-in BLE setup adapter

- Parent 21bfaaa. Added a separate NimBLE build and a Security 2 credential endpoint. No advertising in the development app. See WIFI_SETUP.md.
- Fake transport to station trial tests passed. Verify the dedicated ESP32-S3 compile job on this commit. No real smartphone, radio or credential-store qualification. Revert this batch for rollback.
- NEXT verify remaining integration and default-off behavior.

## 2026-12-15 — read-only monitor integration

- Parent 9699cd8 passed five GitHub runs including both signature backends against the linked development app.
- Added a guarded FC03 worker, bounded single-producer handoff, thermal hysteresis, fault recording and shared readback. See BENCH_MONITOR.md for the integration contract.
- Synthetic host suite and ASan/UBSan passed. No physical output, GPIO, UART, actual temperatures or fan tests. Check current CI for build evidence. Revert this batch for rollback.
- NEXT review active versus unbound adapters and mobile provisioning.

## 2026-12-15 — signed OTA input verification

- Draft #1 parent aa80203. Added detached ECDSA P-256 verification and bounded SHA-256 reads. Development signatures are rejected by the staging entry point. See RECOVERY.md for format and exclusions.
- OpenSSL synthetic checks and GCC analysis passed locally. CI runs OpenSSL and Mbed TLS on the linked app with a temporary test key. Check the run before claiming success. No flash or device key.
- NEXT review live integration gaps and simulation-only behavior. Revert this batch to remove the verifier.

## 2026-12-15 — OTA staging and boot trial

- Draft #1 parent 2f72bad. Added inactive transfer and boot trial coordinators, an ESP-IDF boot adapter and read-only boot inspection. See RECOVERY.md for prerequisites. Development firmware has no active installer or boot mutation.
- Host tests cover interrupted writes, failed verification, trial expiry, health failures, ambiguous metadata and a modeled reboot. No flash, electrical output, real bootloader or physical recovery test. Check CI for final results. Revert this batch to roll back software changes.
- NEXT signed image verification and board-specific recovery evidence. Preserve the default flash layout until qualified.

## 2026-12-15 — phone Wi-Fi setup transaction

- Draft #1 parent 3d296af. Added a serialized Setup component over NetworkOwner with a shared Wi-Fi record validator and a temporary station trial. See WIFI_SETUP.md.
- Tested with fake storage and radio ports including 198 split cases and failed restoration. Existing diagnostics and home adapter tests passed. Check CI for current builds. Revert this batch for rollback.
- NEXT integrate a qualified phone transport and encrypted store. No actual BLE, AP credential endpoint, GPIO, power writes or flash enabled.

## 2026-12-15 — guarded local panel

- Draft #1 parent 01396fec passed branch and PR builds including Mosquitto retained offline delivery.
- Implemented LocalPanel for the guarded board interface and serialized runtime. See LOCAL_PANEL.md for provisional timing, fault behavior and the host test. Revert this batch to remove it.
- No GPIO assignment or board task enabled. No flash, physical output, cutoff or hardware test. Check CI for the latest build.
- NEXT identify actual carrier, controls, input polarity and sampling characteristics before adding a physical driver. Preserve the independent cutoff.

## 2026-12-15 — MQTT broker integration test

- Parent 388f749 on Draft #1. Added an isolated loopback Mosquitto CI job using only synthetic messages. See HOME_ASSISTANT.md. The test client is host-only.
- Local C++ syntax checked against the upstream 2.0.18 header. Check the mqtt-loopback job for execution evidence. No physical device, home network or live HA tests.
- NEXT verify final CI and retained-will delivery. The remaining device transport needs board and broker configuration. Revert this batch to remove the test.

## 2026-12-15 — read-only services and package readback

- Draft #1 parent 03f1510 passed six branch and PR runs including both ESP32-S3 builds and browser tests.
- MQTT Delivery serializes discovery, sample batches and QoS 1 ticket acknowledgement. SCPI query generates read-only replies under SessionGate. Both use one readback freshness rule. Development packaging checks the archived bytes against local build inputs before upload.
- Host results include 96 Python tests, C++ delivery and query tests and four parsed discovery payloads. No broker, serial transport, electrical measurements, device flash or OTA. Revert this batch for rollback.
- NEXT verify both CI builds and exercise transport adapters with a test broker outside the device. Real board, radio, independent cutoff, DPS interface and recovery qualification remain open.

## 2026-12-15 — recover station and diagnostic listener

- Draft #1 parent b10b069 passed five GitHub checks including both development builds. Local profile validation and recovery are described in HOME_NETWORK.md.
- Added station restoration with a 15-second retry after transition errors, single-window fallback, partial HTTP registration cleanup and bilingual station restart count. Failed teardown revokes access. Revert this batch for software rollback.
- Host adapter, diagnostics and 93 Python tests passed on Linux with synthetic inputs. Check CI for the linked assets and browser tests. No flash, hardware, actual network or output claims.
- Implemented fixed console events and offline home_log.py summaries. NEXT verify captures from a qualified board and review remaining transport work. Keep physical I/O disabled pending hardware evidence.

## 2026-12-14 — home network expiry and recovery

- Parent c5bc269f9412d105400a2df366e06c5e045cb492 on Draft #1. PR Software 49391671443, Browser 49391671344 and Firmware job 152017258214 passed.
- DONE home.cpp, home.hpp, diagnostics assets, tests and HOME_NETWORK.md. Reject new requests at the ten-minute deadline, show the sampled remaining time only on temporary AP, revoke access on listener stop failure.
- Linux 86 Python tests, C++ host suites, synthetic adapter tests including expiry before task polling and HTTP stop failure, sanitizers with local leak checks disabled, analyzer, JS syntax and ESP32-S3 IDF 5.5.6 build/config/embedded assets passed. No hardware or radio tests. Revert this commit for rollback.
- NEXT fetch branch and compare Draft #1 head and CI with git rev-parse HEAD. Verify branch and PR packages. Further software work includes local profile validation and recovery. Hardware UART, output, AP timing and radio tests remain blocked on qualification.

## 2026-12-14 — timed private diagnostics fallback

- Started with five staged files at 6a909cefae15ae74211873a1c91514c0d682aa3c on Draft #1. Verified Software 49310806779, Browser 49310806845 and Firmware 49310806829 passed on that baseline.
- DONE home.cpp, home_profile.py, HOME_NETWORK.md and Python/C++ tests. Optional separate AP record, no SSID/key reuse, one ten-minute read-only window per outage then station recovery. No setup writes or electrical control.
- Linux 86 Python tests, strict C++ suites, host adapter with fake clock, sanitizer jobs, analyzer, JS syntax, ESP-IDF v5.5.6 ESP32-S3 build/config and embedded assets passed. No board, RF or flash tests. Use GIT_SSL_CAINFO="$SSL_CERT_FILE" for fetch if the executor needs its CA bundle. Revert this batch for rollback.
- NEXT verify live head and CI and harden network lifecycle on failure. Keep all hardware gates intact.

## 2026-12-14 — MCU health view

- Profile and adapter tests at a35a8f1585f729d3dbdeeb3c6d7954fb03095fb4 PASS in Software 49310079291, Browser 49310079312 and Firmware 49310079606.
- P1 ESP timer and heap metrics, DHCP hostname, bounded JSON and bilingual display added to firmware/main and tests. Power measurements are still unknown. Linux 85 Python, strict C++ suites, sanitizers, host IDF substitutes and ESP32-S3 IDF build/config/asset checks passed. No physical tests. Check Draft #1 for CI and revert this commit for rollback.
- NEXT independent private fallback for home diagnostics only. Require an explicit separate AP key, expiry and return to station. No unauthenticated setup or control endpoint.

## 2026-12-14 — private setup input and host adapter integration

- Home transport baseline 49026999ebb04eb263a449035fa1886d3934a33b PASS on Software 49309444529, Browser 49309444562, Firmware 49309444527. Archive 16764015284 sha256:988a742077f94215a1dca2cf309125b8fc7221364d929692889482fa04c0075b.
- P1 local input generator and integration tests DONE. Private NVS CSV creation outside Git only. Simulated IDF task exercises the real home.cpp loop, AP settings, IP loss, backoff, listener failures and revocation. Updated docs/HOME_NETWORK.md, tests and CI. No real credentials or devices.
- Linux 85 Python tests, profile/route checks and fake adapter (including ASan/UBSan, leak detection disabled) passed. Both synthetic records round-tripped through the IDF NVS generator. Check PR #1 for final build and CI. Revert this batch for software rollback.
- NEXT verify the firmware artifact and PR head, then continue with safe service development. Hardware installation, NVS preservation, physical tests, managed BLE/Setup AP, live MQTT/SCPI, OTA and power control remain unqualified.

## 2026-12-14 — home diagnostics transport

- Clean baseline be68b90 on Draft #1 passed Software 49307716788, Browser 49307717054 and Firmware 49307716723.
- P1 home Wi-Fi and read-only HTTP implemented in firmware/main and dashboard. Home membership replaces managed identity only for the locked view. See HOME_NETWORK.md for risks and gates.
- Linux 81 Python tests, 16 C++ suites plus profile/route checks, sanitizer jobs, JS syntax, GCC analysis and IDF 5.5.6 ESP32-S3 build/config/dashboard passed. No Mac, radio, flash or hardware tests. Check PR #1 for commit CI. Revert this batch to remove the adapter.
- NEXT profile preparation outside the repository and host lifecycle testing. Managed pairing, control, OTA and hardware evidence remain open.

## 2026-12-14 — telemetry-only MQTT and Home Assistant

- Diagnostics baseline d887c3bd3653ad563515d2e89014cc992e5fb25c passed PR #1 Software 49307103085, Browser 49307103115 and Firmware 49307102942, including firmware byte checks, the Arabic/English loopback view and locked C++ fixture.
- P2 discovery and publication preparation DONE in mqtt_policy, simulator templates, host tests and CI. Reserve the simulator ID. Firmware prepares four telemetry-only discovery records. Offline-first scheduling requires new readback after connection, enforces a one-second state interval and prioritizes offline transitions.
- Linux 81 Python tests, 16 C++ suites plus the diagnostics fixture, three sanitizer runs (local leaks off), GCC analysis, strict Jinja rendering, discovery JSON checks and ESP-IDF 5.5.6 ESP32-S3 build/config passed. Check PR #1 for final SHA and CI. Revert batch to roll back. No Mac, hardware, broker or installed HA tests.
- NEXT P1 secure identity lifecycle, credential storage, authenticated adapter binding and bounded RTOS ingress. Keep radio, OTA writes and physical drivers disabled until SEC-01 and corresponding hardware evidence. Fetch branch and compare HEAD, worktree, CI and PR before changes.

## 2026-12-14 — read-only diagnostics

- Station owner 0df01e44ba2e4b1b855a04dfc20773bcc5773016 PASS on PR #1 Software 49306451871, Browser 49306451830, Firmware 49306451898. No live network.
- FW-08 embedded diagnostics assets and loopback preview implemented in firmware/main, simulator server, CI and tests. Exact GET paths, null physical output and no device control. See docs/API.md. Future HTTP adapter must authenticate before lookup.
- Linux 81 Python tests, 16 C++ suites plus locked-status fixture, three sanitizer jobs (local leak detection off), GCC analysis, JS syntax, IDF 5.5.6 ESP32-S3 build and embedded byte check passed. Check PR #1 for the new browser test and CI results. Revert this batch for rollback. No Mac or hardware tests.
- NEXT P2 reconcile simulator and firmware discovery with unknown-output semantics and test JSON offline. SEC-01 still blocks radio and network services.

## 2026-12-14 — station and setup lifecycle

- Clean baseline 5d339975a91d399b4d8704164517a89dba48fa50 matched open Draft #1. Software 49304273174, Browser 49304273249 and Firmware 49304273189 PASS.
- P1 offline station owner DONE in device_runtime, app_main and host CI. Tests cover retry budget, timeout, stale callback rejection, setup authorization, AP and BLE completion gates, reconnect and evidence loss. No radio initialized. See FIRMWARE_ARCHITECTURE.
- Linux 79 Python, 16 strict C++ suites, three sanitizers (leak checks off), GCC analysis and ESP-IDF 5.5.6 ESP32-S3 build/config passed. Check PR #1 for this commit and CI. Revert batch to roll back. No Mac or hardware tests.
- NEXT P1 embed a read-only diagnostics view, verify the image contents and exercise its unavailable and simulated states. Live networking still requires SEC-01.

## 2026-12-14 — bounded runtime status queue

- Starting HEAD d45c868b1259f90c4629c2a5df143414efc3bf0f on codex/smartbenchpsu-autonomous-campaign matched Draft #1 with a clean tree. Software 49303668088, browser 49303667471, ESP32-S3 49303667531 PASS. Development archive 16760054190 sha256:83da475c2cf16dfb07d90a487e5d8e68c1cca1e17cdc3e909e2f4c61f4721915.
- FW-13 portable status FIFO DONE. Device runtime status_queue header/source, CMake registration, runtime tests, README, CI and architecture updated. Host tests cover eight slots, wrap, rejected overflow replay, fresh authorization at delivery, synchronous local OFF, reset, expiry, generation mismatch and link loss. No concurrent producers or control commands accepted.
- Linux 79 Python tests, 15 strict C++ runs, three sanitizer runs (local leak detection off), 15 GCC analyzer compilations and IDF v5.5.6 ESP32-S3 build/config PASS. No local Chromium, Mac, real transport, hardware or flashing. Revert this batch for rollback.
- Resume using git fetch, git status and Draft #1 HEAD and run IDs. NEXT P1: transport ingress serialization and key lifecycle review. Require bounded work per owner tick and authenticated channel binding before live transport. SEC-01, HW-01..08 and physical qualification remain open.

## 2026-12-14 — bounded OTA trials and provisioning

- Started clean at 090a49abd44e1abb880c40f296dd2c083c237978. Software 49303051952, browser 49303051753 and ESP32-S3 49303051750 PASS. Development archive 16757839636 sha256:13baa2b81f1b506b1557bc3c116b0bd017bd7ad38bc1c4ca67a9914afd2566d8. Linux IDF 5.5.6 local package checksum also verified. No boards accessed.
- P1 maintenance policy tests DONE. Changed device_runtime OTA and provisioning headers/sources, matching C++ suites and FIRMWARE_ARCHITECTURE. Require fresh output-off evidence, reject clock regression and invalid time budgets, discard interrupted review and require rollback on failed trials. Caller-facing signatures changed. No live adapter exists.
- 79 Python tests, 15 strict C++ runs, three sanitizer suites (leak detection off locally), 14 GCC analyzer compilations, IDF build/config and diff checks PASS locally. No Mac, physical OTA, provisioning, SWD or UART tests. Check Draft PR #1 for post-commit CI and SHA256. Revert the batch for rollback.
- NEXT P1: bounded owner queue tests for expiry, link loss, reset, overflow and ordering. Keep SEC-01, image verification/recovery, encrypted storage, HW-01..08 and live transports open. Fetch campaign branch, check git status and compare HEAD to Draft #1 before editing.

## 2026-12-14 — DPS evidence tooling and CI

- Clean baseline fed1db7d02b4106fc12d91fdd6e399cce96a4e61. PR Software 49302104713, browser 49302104557, firmware 49302104604 PASS, archive 16757324676 SHA256 5849678c6f67ba29a3f9b7c4340a989422dbdc8b5bad30c4580ca89158f8363e. Timer reload and offline readback browser checks passed in CI.
- DONE offline P0 inspection in simulator/smartbenchpsu/inspect_capture.py and Modbus read-range guard. Python and C++ tests distinguish full protection words, preserve unknown state and separate raw and calculated quantities. See DPS_PROTOCOL and TEST_PLAN. No capture, serial access or hardware verification. HW-02 remains blocked.
- Replaced syntax-only analyzer invocation with firmware/scripts/analyze_host.sh. GCC compiled 14 portable sources with analysis. 79 Python tests, 15 strict C++ tests, three sanitizer runs (local leak detection off), compileall, JS and diff checks passed locally. Linux ESP-IDF 5.5.6 build/config and development packaging passed.
- Resume by fetching the campaign branch and checking PR #1 for exact HEAD, worktree and CI. Revert this commit to undo this batch. NEXT P1: authenticated ingress queue lifecycle, secure identity/recovery design and further offline qualification. No live services, flashing, hardware access or Mac build.

## 2026-12-14 — independent simulator timing

- Session and MQTT commit 9f46c2bd5767f9c7bb5223dd88525175f0ef2bbf PASS on Software 49301473289, browser 49301473278 and firmware 49301473244.
- P1 simulator timing DONE locally. Serialized model access, independent sequence ticks and manual timer, OFF priority, pause/fault cancellation, strict inputs and PWA readback. Changed simulator model/server/sequence, web shell, API docs and Python/browser tests. 75 Python tests, JS syntax and diff checks PASS. Local Chromium binary unavailable. Verify browser reload, countdown, completion and offline state on Draft #1 CI. Revert the simulator commit for rollback.
- NEXT check live HEAD and CI, improve analyzer coverage and offline verification. No transport, hardware, flashing or Mac access. SEC-01 and hardware gates unchanged.

## 2026-12-14 — session and telemetry policies

- P0 continuity committed as 0f92854b894b8f008e6244bb2f44362c988f9d76. Software 49300793208, browser 49300793192 and firmware 49300793196 PASS. Development archive 16759082036 SHA256 37252f2f6f461dcab815ace9fceafbd82997ce8cf635af6e02a4e6e9cc3d1e2f.
- P1 offline portion of FW-08/09 DONE. Single-owner generation, expiry, monotonic sequence and revocation checks cover REST, SSE delivery and SCPI. FW-10 payload preparation DONE with fixed buffers, explicit offline Last Will and no retained telemetry. See docs/API.md. No service started or credentials added.
- Changed device_runtime policies, headers and corresponding C++ tests. Linux 69 Python tests, strict C++ suites, sanitizer runs with leak detection disabled, JS syntax, GCC analyzer object compilation, IDF v5.5.6 build and config passed. No physical tests. Check Draft #1 for this commit and CI after push. Revert this batch for rollback.
- NEXT P1: continue simulator and ingress tests. SEC-01 still requires an authenticator, key lifecycle and secure channel binding. Broker scheduling, RTOS ingress and all physical gates remain open.

## 2026-12-14 — P0 telemetry continuity

- Started clean at 05c5f7e on the campaign branch, Draft #1. Software 48313436200, browser 48313436122 and firmware 48313436272 passed there.
- DONE locally in SafetyCore, DeviceRuntime and test_safety_core.cpp. Reproduced a late sample hiding an expired stream before poll. Check the old deadline first, reject regressing captures, invalidate samples on link/interlock recovery and require a reset for repeated startup. Recovery timestamps use the monotonic sample clock. Callers omitting time cannot exclude delayed pre-recovery frames by time.
- Linux host 69 Python tests, strict C++ suites, sanitizer jobs (leak detection disabled locally), action pins and ESP-IDF 5.5.6 ESP32-S3 build/config passed. No hardware or Mac test. Verify new HEAD and CI on PR #1. Roll back by reverting the batch, never flash.
- Next P1: bounded session lifetime and replay checks before dispatch. SEC-01 and HW-01..08 still gate live transports and hardware.

## Earlier baseline

- Repository: `ali96adil/SmartBenchPSU`
- Branch: `codex/smartbenchpsu-autonomous-campaign`
- Draft PR: #1, open and unmerged
- Historical HEAD: `5cbf12a0c35c8e4552b5c8ecd6bd156c83556d4b`, docs-only after code head `fb87c4f79da161ef43c82094df390d200666cc95`; Software CI #48158164481, Browser E2E #48158164539, and Firmware CI #48158164489 all passed. PR #1 remains open, Draft, mergeable and unmerged, based on `main`. Firmware CI built for ESP32-S3 and passed generated target/watchdog/FreeRTOS checks before packaging. Draft PR #1 remains open, mergeable, Draft and unmerged. On resume, verify the live branch ref before acting.
- Base: `main` at `463029f0f547efe6287c51946de8b4212de8d960`
- Firmware: ESP-IDF v5.5.6, ESP32-S3 target
- Current code calls `DeviceRuntime::poll` once per FreeRTOS tick (100 Hz in the generated configuration) with monotonic time. Local ESP-IDF v5.5.6 ESP32-S3 build, strict C++ runtime transitions, 69 Python tests, workflow pin checker, target/watchdog config checker, `git diff --check`, and exact-head CI pass. A fresh clean local rebuild on 2026-12-08 produced a 0x347b0-byte app (SHA256 `097a60cf4b29db2d78c69002ecb07811c7918a9fd39374f2242702fa8fe1a459`); host was Linux x86_64, not macOS. This is safe-start scheduler integration only, not a hard real-time or physical cutoff guarantee.
- Development artifact #16214592902 for head `5cbf12a` expires 2026-12-15; GitHub archive SHA256 `119cb56e3b940cfe5db0eee51340d4ff7783649f96b53bb7950738c45635e416`; inner package SHA256 `991936157306bbb01a2614032b5b7a78cf4a4fa174aba0b7420064b5eee2cb5a`; app SHA256 `a673ee3b6990fe1fc3a9a56f2bd085633c724375cbe838a7763483e27b61063a`. It is app-only, `flash_approved: false`, and not a recovery image.
- ESP-IDF v5.5.6 is verified in the available Linux x86_64 executor (not the user Mac); a clean generated configuration has ESP32-S3 target, watchdog panic enabled, 5-second timeout, idle-task monitoring and 100 Hz FreeRTOS tick. Fresh local image size `0x347b0`, SHA256 `097a60cf4b29db2d78c69002ecb07811c7918a9fd39374f2242702fa8fe1a459`; the CI-built app at `5cbf12a` has SHA256 `a673ee3b6990fe1fc3a9a56f2bd085633c724375cbe838a7763483e27b61063a`. Mac-local setup remains pending. No hardware was connected, measured or flashed.

## Completed

| ID | Work | Evidence / boundary |
| --- | --- | --- |
| DONE-01 | Offline simulator, loopback-only API, synthetic protocol peer, bilingual PWA, bounded sequences, CSV and telemetry-only Home Assistant discovery descriptions | 56 Python tests; browser E2E. Simulator only. |
| DONE-02 | Portable C++ Safety Core and deterministic host tests | Strict C++17 host compile/tests. No physical output path. |
| DONE-03 | Provisional DPS5005 FC03 parser and bounded injected-exchange read client | Strict C++17 host tests. V1.4 register/pin/isolation facts remain unqualified. |
| DONE-04 | ESP-IDF v5.5.6 ESP32-S3 safe-boot application and target CI | Local `idf.py build` and CI PASS. Starts with invalid limits, remains fault-latched/output-request-off, initializes no peripheral. |
| DONE-05 | Project safety, research, protocol, installation, recovery, hardware inventory and qualification documents | Desk review only; physical measurements remain open. |
| DONE-06 | Restore corrupted handoff content to readable UTF-8 | Published valid UTF-8 restoration from known-good parent `e73c27f`; verified via GitHub file fetch at current branch HEAD. |

## Completed in active batch

| ID | Priority | State | Task | Evidence / boundary |
| --- | --- | --- | --- | --- |
| FW-01 | P0 | DONE | Add boot diagnostics and register the safe firmware runtime task with ESP-IDF Task Watchdog | ESP32-S3 IDF build and host tests pass; diagnostics report unqualified profile/configuration and unavailable self-test/telemetry; 5-second panic-on-timeout WDT configured and app task feeds every FreeRTOS tick. No GPIO/UART/network/peripheral path. No on-target watchdog injection or physical qualification. |
| FW-02 | P0 | DONE | Versioned fail-closed configuration codec and NVS adapter | Strict host codec tests and local ESP32-S3 build PASS; NVS init/load is wired into boot, unknown/corrupt versions fail closed, NVS is never auto-erased, and output/credential fields are absent. GitHub Firmware CI #46439067816, Software CI #46439067747, Browser E2E #46439067438 PASS on `03c1996`. No device/NVS flash behavior tested; no legacy config schema exists to migrate. |
| FW-03 | P0 | DONE | Device Runtime coordinator and typed boot result | Host transition matrix covers unconfigured/unsupported settings, boot gating, setpoint bounds, fresh/stale telemetry, explicit enable, communication fault latch and acknowledgement, reset, and ambiguous/repeated boot rejection. Local ESP32-S3 build PASS; GitHub Firmware CI #46441880646, Software CI #46441880566, Browser E2E #46441880372 PASS on `d3197a1`. No physical drivers, concurrent route integration, or device execution. |
| FW-04 | P1 | DONE | Hardware-profile schema and evidence-gated capability policy | No pin, polarity, limits, or timing mappings exist. Default/unqualified profiles expose no physical capabilities; output request requires a physically qualified profile with isolation, independent cutoff and OVP evidence. Strict host tests, full Python suite, existing C++ tests, and local ESP32-S3 build PASS. CI on `98186f1`: Software #46444664069, Browser E2E #46444664094, Firmware #46444664099 all PASS. Synthetic fixture qualification is test-only; app still supplies the unconfigured profile. |
| FW-05 | P1 | DONE | Bounded telemetry model, fault records and diagnostic snapshot | Runtime retains 16 accepted samples and 16 typed fault events; oldest-first snapshot, rotation, acknowledgement, reset and timestamp validity tested. Python 56, strict C++ set, local ESP32-S3 build PASS. CI on `232e17e`: Software #46446559020, Browser E2E #46446558805, Firmware #46446558863 all PASS. History remains volatile and single-threaded; no network export or persistence. |
| FW-06 | P1 | DONE | HAL interfaces for local controls, fan/thermal sensors, ATX standby and PS_ON, without board mappings or active GPIO drivers | FW-04; board manuals and physical qualification block activation | Mock tests pass; default services return `Unsupported` without I/O; exact-head CI on `2495dd0`: Software #46449000410, Browser E2E #46449000243, Firmware #46449000660 PASS. No pin, threshold, polarity or concrete driver; every capability needs separate evidence. |
| FW-07-POLICY | P1 | DONE | Fail-closed policy for secure BLE or fallback Setup AP provisioning | FW-02, FW-03 | CI on `db4d82c`: Software #46450637029, Browser E2E #46450636802, Firmware #46450636977 PASS. Requires local authorization, per-device secure material, encrypted credential-store readiness and output-off; Setup AP only when saved Wi-Fi is unusable; bounded session and authenticated completion. No credentials are stored by the policy. |
| FW-08-AUTH | P1 | DONE | Fail-closed API authorization and exact REST/SSE route policy | FW-03, FW-05 | CI on `9eb388a`: strict C++17 tests deny inactive/unauthenticated/insecure/unverified/oversized requests and unknown paths/methods; telemetry/events are read-only and every mutation only returns RouteThroughDeviceRuntime. No HTTP server, credentials or network I/O. |
| FW-09-PARSER | P2 | DONE | Bounded SCPI parser plus authorization mapping to API policy | FW-08-AUTH | CI on `9e146b9`: exact allowlist, line/decimal bounds, unsupported/raw/compound denial; read-only commands map to telemetry authorization, mutations route to Device Runtime, anonymous output-enable denied. No UART or execution. |
| FW-11-POLICY | P2 | DONE | Host-only OTA candidate and trial/rollback state policy | FW-02, FW-03 | CI on `d02998e` runs OTA state tests and builds the component. Rejects absent signature/digest/target/version/layout/recovery/output-off evidence; failed trial health or watchdog produces RollbackRequired. No cryptographic verifier, partition writer, reboot or output operation; HW-07 remains BLOCKED. |
| FW-12 | P2 | DONE | Development-only ESP32-S3 app artifact packaging with separate source/build provenance and SHA256 | Stable pinned firmware build and explicit no-flash labeling | Firmware CI #46466105147 PASS on `5a2108b`; artifact #15400718794 (7-day retention) has archive SHA256 `76d78df85ead1fedc2bc7f8cadf3af43c869f19cc644b11c6df187708a0ad00d`, is app-only, and carries `flash_approved: false`. No hardware/recovery qualification. |
| FW-10-MQTT-POLICY | P2 | DONE | Exact telemetry, availability and Home Assistant discovery topic policy; deny all subscriptions | FW-05, FW-08-AUTH; SEC-01 blocks broker transport | Strict host tests, MQTT ASan/UBSan, GCC analyzer, Browser E2E and ESP-IDF build pass on `3817d53`: Software #46463066878, Browser #46463066684, Firmware #46463066804. No broker, credentials or payload transport. |
| FW-13-CI-HARDENING | P2 | DONE | SHA-pin GitHub Actions and enforce immutable pins in CI | CI workflows | Current workflows use verified commit refs; pin checker and full Software/Browser/Firmware CI pass on `3817d53`. Review upstream provenance before intentionally changing pins. |
| FW-13-DEVICE-HOST | P2 | DONE | Add host concurrency stress under external serialization and deterministic arbitrary-byte parser corpus | DeviceRuntime, SCPI and DPS protocol | Software #46465261044 passes serialized runtime stress, 4096 SCPI byte inputs and 4096 Modbus frame inputs under ASan/UBSan; direct DeviceRuntime calls remain single-threaded. |
| ENG-01 | P1 | REVIEWED WITH GAPS | Source threat review for auth, provisioning, MQTT, SCPI/API, OTA, NVS/logging and CI artifacts | FW-07 through FW-11 policy sources | Findings recorded in `docs/THREAT_MODEL.md`; live network, credential storage and cryptographic OTA remain blocked. Repeat review after integration. |


## Latest completed work

| ID | Priority | State | Task | Evidence / boundary |
| --- | --- | --- | --- | --- |
| FW-STALE-POLL | P0 | DONE (software scheduling only) | Expose and schedule DeviceRuntime stale telemetry evaluation, including while no samples arrive | Host deadline/fault-history regression; app calls `poll()` each RTOS tick using `esp_timer` monotonic milliseconds; strict C++ runtime test, 64 Python tests and ESP-IDF v5.5.6 ESP32-S3 build PASS locally. Revalidated on exact PR head `f33f058` by Software #48079649569, Browser #48079649484 and Firmware #48079649304. Task scheduling latency and physical cutoff are not qualified. |
| SAFETY-INVALID-CONFIG | P0 | DONE | Keep SafetyCore operations and fault acknowledgement disabled when safety limits are invalid | Strict C++ tests cover observe/setpoints/enable/clear-fault rejection and retained InvalidConfiguration latch; 64 Python tests and local ESP32-S3 build PASS. Exact-head Software #48081873503, Browser #48081873549, Firmware #48081873737 all PASS. No hardware behavior is claimed. |
| FW-15-WDT-CONFIG | P0 | DONE | Assert generated ESP-IDF watchdog and FreeRTOS settings during firmware CI | A clean local configuration confirmed watchdog initialization, panic-on-timeout, 5-second timeout, both idle-task checks, and 100 Hz tick. Added a generated-sdkconfig checker and tests for valid, disabled, missing, and changed settings. 67 Python tests, action-pin checker, config checker, clean local ESP32-S3 build, and `git diff --check` PASS. Exact-head Software #48085988376, Browser #48085988142, Firmware #48085988299 all PASS; Firmware CI executed the new check before packaging. No device test or physical watchdog response claimed. |
| FW-15-WDT-CONFIG | P0 | DONE | Assert generated ESP-IDF target, watchdog and FreeRTOS settings during firmware CI | Checker now requires `CONFIG_IDF_TARGET=esp32s3`, WDT init/panic, 5-second timeout, both idle-task checks and 100 Hz tick; tests reject each changed option. 69 Python tests, action-pin checker, config checker, local ESP32-S3 build and `git diff --check` PASS. Exact-head Software #48154545907, Browser #48154545741, Firmware #48154545827 all PASS; Firmware CI ran the config check before packaging. No device test or physical watchdog response claimed. Artifact #16210579625 is app-only and `flash_approved: false`. |
| REF-REVIEW-02 | P1 | DONE (source review only) | Recheck original syssi DPS reference and Espressif ESP USB Bridge PR #40/Worlde V2/V3 source | Read-only source comparison found V2 pins Espressif bridge `09a1604`/ESP-IDF 5.4 and applies only GPIO7 nRESET; SWDIO code retains PR #40 implicated pattern. This applies to the V2 build recipe, not proof of installed binary or ACK root cause. PR #40 remains open/unmerged. No SmartBenchPSU SWD source, patch, or hardware test. DPS UART/isolation stays unqualified. Evidence in `docs/DPS_SWD_SOURCE_REVIEW.md`; CI #48158164481/#48158164539/#48158164489 all pass on `5cbf12a`. |
| CI-PIN-FIX | P1 | DONE | Fix Action pin checker to detect list-style uses and YAML extensions | 64 local Python tests pass; exact-head CI on `b7b123e` passed. Existing local and docker reference exceptions remain. |
| CI-NODE24 | P1 | DONE | Upgrade GitHub Actions to signed immutable Node 24 releases | Official signed commits pinned for checkout v7.0.1, setup-python v7.1.0, setup-node v7.1.0 and upload-artifact v7.0.2; pin checker and Python tests pass locally. Exact-head CI was verified in the recorded campaign entries. |

## Active task

| ID | Priority | State | Task | Dependencies | Acceptance checks |
| --- | --- | --- | --- | --- | --- |
| FW-14-MDNS | P2 | BLOCKED | Add device mDNS service advertisement after authenticated network service is qualified | SEC-01 and ESP-IDF network transport | Advertise only a stable per-device service name/type, no secrets or control data; test no advertisement before authorized transport start and no output change on network loss. |

## Remaining software work

| ID | Priority | State | Task | Dependencies | Acceptance checks |
| --- | --- | --- | --- | --- | --- |
| FW-08-TRANSPORT | P1 | BLOCKED | ESP-IDF REST/SSE server and embedded PWA integration | Host authorization/route policies are implemented; SEC-01 blocks live credentials, secure transport and identity | Implement only after per-device auth and encrypted storage are qualified; test request bounds, auth, Safety Core routing and disconnect output-off. Home GET diagnostics are separately implemented under the household trust model. |
| FW-09-DISPATCH | P2 | BLOCKED | Wire SCPI command service into ESP-IDF transport | FW-08-TRANSPORT and SEC-01 | Parser and auth mapping are host-tested. Enable only after authenticated network service and hardware-safe command routing exist; no serial DPS raw path. |
| FW-10-TRANSPORT | P2 | BLOCKED | MQTT broker connection, TLS identity, credentials, payload schema, rate/retain policy and offline Last Will integration | FW-10-MQTT-POLICY; SEC-01 | Implement only after per-device credentials/encrypted NVS are qualified; verify broker loss/recovery never enables output; no command subscriptions |
| FW-11-INTEGRATION | P2 | BLOCKED | Cryptographic OTA verifier, partition staging and device rollback integration | FW-11-POLICY; HW-07 | Requires selected public-key/recovery process, qualified partition geometry and exact board/flash evidence. Do not write, reboot or flash in this campaign. |
| FW-13-RTOS | P2 | BLOCKED | Integrate concurrent ingress with the single-owner status FIFO; the safe-start app now invokes telemetry expiry polling from its owner task | Live transport/API ingress and ESP-IDF owner-queue architecture | Portable status FIFO tested. Concurrent producers still require serialization. After ingress exists, test queue overflow/order/reset/lost-link and history snapshots. Current polling schedule is not a hard real-time guarantee. |
| ENG-01-FOLLOWUP | P1 | BLOCKED | Re-review after real auth/session, provisioning, MQTT transport and signed OTA integrations | SEC-01 and transport implementation | Resolve source-review gaps and rerun security tests; current review is not a penetration test or production approval |

## Requirements coverage audit

| Requirement group | Current implementation state | Remaining gate |
| --- | --- | --- |
| Simulator, local PWA, presets/sequences, CSV, telemetry views | Implemented as simulator-only behavior with host/browser tests | Must not be described as device control or real telemetry |
| Safety Core, DeviceRuntime, WDT, versioned NVS config, hardware profile, telemetry/fault history | Firmware safe-start scaffold and host-testable policies implemented; no peripheral is registered | Exact-board and physical qualification before any output path |
| DPS5005 UART/Modbus | Generic/provisional parser and injected read-only client tested on host | Exact V1.4 pinout/map/isolation and read-only physical qualification (HW-02/HW-03) |
| Local controls, emergency cutoff, ATX/PS_ON, standby, fan/thermal | Injected panel and thermal logic, guarded HAL, no live peripheral drivers | Board/power schematic and independent protection evidence (HW-01/HW-04..HW-06) |
| BLE, Setup AP, REST/SSE, mDNS, MQTT broker, SCPI transport | Home profile enables read-only HTTP diagnostics. Optional BLE and station trial adapters, Swift client and host protocol tests. No active managed services | SEC-01 per-device identity, key recovery, encrypted NVS and authenticated transport |
| OTA, rollback and backup/recovery | Signed header and payload verification, staging and trial policies, conditional boot adapter. No production installation | Exact flash/partition/security state and tested recovery path (HW-07) |
| Adaptive boost, factory firmware replacement, battery charging, electronic load | Deferred or excluded | Outside software release; requires separate hardware design/qualification |

## Hardware-blocked items

| ID | Priority | State | Blocker | Required evidence before unblocking |
| --- | --- | --- | --- | --- |
| HW-01 | P0 | BLOCKED | Exact ESP32-S3 carrier identity, schematic, pinout, boot/reset and power behavior | Exact board/manual inspection and revision record |
| HW-02 | P0 | BLOCKED | DPS5005 V1.4 UART pins, electrical levels, register scales and isolation | Revision-specific documentation plus safe, read-only measurements; no invented addresses/pins |
| HW-03 | P0 | BLOCKED | Complete isolation and return-current topology across DPS, ESP32, USB, ATX, sensors and controls | Verified schematic/revision and measured isolation boundary |
| HW-04 | P0 | BLOCKED | Independent DC disconnect, independent OVP/thermal protection, fuse and wiring ratings | Part ratings, coordination analysis and controlled qualification plan |
| HW-05 | P1 | BLOCKED | ATX 5VSB/PS_ON identity, polarity, inactive/reset state and current budget | Exact PSU/harness identification and isolated low-risk validation before GPIO control |
| HW-06 | P1 | BLOCKED | Fan tach/control, temperature sensing locations/thresholds, airflow and enclosure | Exact parts, board revisions, dimensions, thermal review and staged physical tests |
| HW-07 | P2 | BLOCKED | OTA partition geometry, secure-boot/eFuse state and recoverability | Exact board/flash identity and documented backup/recovery path; no flash in this campaign |
| HW-08 | P3 | DEFERRED | Adaptive boost and any DPS factory-firmware replacement | Independent protections, exact backup/recovery, calibration and stability qualification; outside current release |

## Platform blockers

| ID | Priority | State | Blocker | Required evidence before unblocking |
| --- | --- | --- | --- | --- |
| ENV-MAC | P1 | BLOCKED | Available executor is Linux x86_64, not the user's macOS; local Mac is not mounted | Attach the user's Mac execution environment and follow `docs/FIRMWARE_DEVELOPMENT.md`; verify `idf.py --version` and run `idf.py build` only. No board/flash commands. |

## Security and platform blockers

| ID | Priority | State | Blocker | Required evidence before unblocking |
| --- | --- | --- | --- | --- |
| SEC-01 | P1 | BLOCKED | No per-device provisioning proof material/recovery process; `CONFIG_NVS_ENCRYPTION` is unset and credential storage encryption/key handling is not qualified | Define secure key provisioning and recovery, enable/test encrypted NVS in a recoverable configuration, select ESP-IDF secure provisioning mode, and verify secrets never enter logs or repository. No shared/default proof secret. |

- Work top-down by dependency, but continue with independent software tasks when a hardware item is blocked.
- Every task records its tests, commit, CI result, limitations and rollback point in the handoff.
- Hardware interfaces may be represented by mocks or inactive abstractions; never add guessed GPIO, polarity, rating, UART address or pinout.
- NVS initialization errors, corrupt records and unsupported versions must leave the runtime unconfigured; never erase the NVS partition automatically.
- Keep output control disabled by default and absent from unauthenticated API/MQTT/SCPI paths.
- Do not claim completion until software tests, pinned firmware build, security review and development artifact hashes pass; keep physical qualification explicitly separate.
