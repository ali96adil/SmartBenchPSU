# SmartBenchPSU autonomous handoff

Updated: 2026-12-15 (Asia/Baghdad)

## Local MQTT certificate candidate

- Built the 8 MB read-only MQTT variant with a separate `mqttnvs` partition.
  The Wi-Fi NVS remains at its existing offset. Two reads of the new region
  matched and contained only erased bytes; backups remain outside Git.
- Prepared a local CA and signed a CSR generated on Home Assistant. The server
  key stays on Home Assistant and the CA key stays private on the Mac. The
  public server certificate is staged in `/ssl`; the broker still uses its old
  configuration until the user saves the reviewed settings.
- A dedicated MQTT login and private board profile require local credential
  entry. The browser was handed to the user for that step. No firmware or NVS
  has been written in this batch. Existing TLS clients will need the new CA if
  the broker certificate is switched.
- The candidate uses an IP address for the broker and can use a numeric NTP
  server. After credential entry, verify broker TLS and discovery, then flash
  only the listed bootloader, partition table, app and separate MQTT NVS.
  Rollback uses the private original backups and the previous broker filenames.
- Found that ESP-IDF defaults to ignoring certificate dates. Enabled date checks
  and added a compile guard. Clean ESP-IDF v5.5.6 build PASS: app 0xe7d20,
  70% free in its slot. No board write was performed.
- Fixed the host CI stubs for both NVS layouts. MQTT now retains online
  availability and sends offline before a graceful stop when connected;
  subsequent samples do not republish online. Host loopback passed locally.

## MQTT diagnostics candidate

- Home Assistant already lists MQTT integration. A read-only TLS handshake check found the LAN listener certificate expired. No HA settings changed.
- Built an 8 MB ESP32-S3 MQTT diagnostics candidate with ESP-IDF v5.5.6: app 0xe78f0, 70% free in its slot. Artifacts are local under the private MQTT build directory; no device write. Added reproducible defaults.
- Before connection: renew the broker certificate, provision private credentials and trusted CA, and review the specific device write. No power control is enabled. Rollback: revert this configuration and documentation commit.

## Read-only LAN verification after user reset

- Dashboard assets, status, preflight and two read-only SCPI queries returned HTTP 200. Station status reported zero restarts and increasing uptime (202 to 212 seconds). Control locked, physical output unknown, MQTT disabled. No configuration or power commands sent.
- Next: device MQTT remains a separate qualified transport step. Rollback remains the private original flash backup and documented recovery process.

## 2026-12-15 — macOS MQTT loopback verification

- Isolated Mosquitto loopback suite PASS on macOS: QoS 1, discovery, availability, retained will, packet replay and timer behavior. Updated the test script to use Python from PATH. Local Clang used system include handling for Homebrew headers.
- Board remains on the Wi-Fi diagnostics image; device MQTT is disabled. Mac and board were on different subnets, so HTTP/REST verification still requires access to the router LAN. No live Home Assistant changes.
- Rollback: revert the script and documentation commit. Next: verify read-only HTTP from the same LAN; qualify any device MQTT transport separately.

## Station connection observed

- User provisioned the private station profile locally. The board logged
  `station_http` and received DHCP. The Mac was on another subnet, so HTTP
  checks could not reach it. Recheck dashboard and REST from the same LAN.

## Authorized Wi-Fi firmware boot

- Programmed and verified the Wi-Fi diagnostics variant. Normal boot and PSRAM
  passed; the watchdog subscribed. The station profile is unavailable, so no
  Wi-Fi connection was attempted. MQTT and physical control are disabled.
- Private NVS provisioning needs user entry and confirmation of the credential
  locally. See [bring-up evidence](docs/BRINGUP_STATUS.md). No credentials were
  committed or written to the device in this step.

## First authorized probe boot

- The approved first-boot probe was written and all three file hashes verified.
  A normal SPI boot reported 8 MB flash, 2 MB PSRAM and a passing PSRAM memory
  test. The 15-second capture showed stable heap and increasing uptime.
- No full-chip erase, eFuse change, power control, network connection or Home
  Assistant change occurred. See [bring-up evidence](docs/BRINGUP_STATUS.md).
- Prepared and compiled a Wi-Fi diagnostics variant with MQTT disabled and a
  separate NVS partition at 0x400000. No credentials or writes were made.
  Next: review private provisioning and obtain approval for the firmware and
  NVS writes before testing Wi-Fi on the device.

## Local read-only inspection and first-boot preparation

- The local branch matched `2c1c5fe` and Draft #1. ROM inspection identified
  ESP32-S3 revision 0.2, 8 MB flash and 2 MB embedded PSRAM. Secure Boot and
  flash encryption are disabled. Two complete flash reads matched by SHA256.
- Private backup and recovery notes are outside Git. See
  [bring-up evidence](docs/BRINGUP_STATUS.md) for layout, limits and test results.
- Built the full application, an 8 MB bench variant and a separate locked
  first-boot probe with ESP-IDF v5.5.6 on macOS. Host tests passed. No chip write
  or physical network test was performed. The carrier identity is unconfirmed.
- Next: review the local first-boot package and obtain explicit approval for
  the first write with only USB power connected. No power control is enabled.
  Revert this batch to remove the probe and bench build profiles.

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

## 2026-12-15 — local profile validation and recovery

- Draft #1 parent 22f3e9d93256b0dd9df524078c7f937e9349fcb4 passed Software 49392250870, Browser 49392251535 and Firmware 49392250891.
- Added offline check and recover to home_profile.py. Explicit --station-only can discard a damaged fallback value. See docs/HOME_NETWORK.md. No NVS writes, flash, or live network tests.
- Linux host checks include 90 Python tests and both diagnostics and home adapter C++ scripts. Verify current CI on Draft #1. Revert this commit to remove the new commands.
- Verified synthetic Python profiles against the real C++ loader with host NVS substitutes, including short and oversized records. NEXT test Wi-Fi mode switch failures and station restoration errors. Keep physical control locked pending qualification.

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

## 2026-12-09 — live status, SWD/DPS source comparison, and CI

- Live repository state: `ali96adil/SmartBenchPSU`, branch `codex/smartbenchpsu-autonomous-campaign`, HEAD `5cbf12a0c35c8e4552b5c8ecd6bd156c83556d4b`; PR #1 open, Draft, unmerged, base `main`. Worktree clean at check.
- Exact-head CI: Software #48158164481 PASS, Browser E2E #48158164539 PASS, ESP32-S3 Firmware #48158164489 PASS. Firmware config check passed before packaging.
- Development artifact #16214592902 expires 2026-12-15; GitHub artifact archive SHA256 `119cb56e3b940cfe5db0eee51340d4ff7783649f96b53bb7950738c45635e416`, inner package SHA256 `991936157306bbb01a2614032b5b7a78cf4a4fa174aba0b7420064b5eee2cb5a`, app SHA256 `a673ee3b6990fe1fc3a9a56f2bd085633c724375cbe838a7763483e27b61063a`. App-only, `flash_approved: false`, not a recovery image.
- Source review: PR #40 remains open/unmerged. Worlde V2 build recipe pins Espressif bridge `09a1604`, ESP-IDF v5.4, and applies GPIO7 nRESET only; the pinned SWDIO bundle/output control matches the pattern implicated upstream. This is evidence about the V2 source build recipe, not installed binary provenance or proof of ACK root cause. V3 is an experimental build-time patch. DPS reference exposes read/write functionality, warns against ESP-to-DPS VCC, and its shared-GND example is not adopted for this isolation design. SmartBenchPSU has no SWD bridge implementation; DPS profile remains provisional/read-only. Details and gates: `docs/DPS_SWD_SOURCE_REVIEW.md`.
- Local clean ESP-IDF v5.5.6 ESP32-S3 build and host tests were run on Linux x86_64, not the user's Mac: app size `0x347b0`, local app SHA256 `097a60cf4b29db2d78c69002ecb07811c7918a9fd39374f2242702fa8fe1a459`; 69 Python tests PASS; strict C++ protocol/policy/runtime suites and serialized concurrency PASS; GCC analyzer, action pin/config checks, JS syntax, links and `git diff --check` PASS.
- No hardware connected, measured or flashed; no DPS writes or target erase/unlock/program; no factory firmware or bridge binary changed. Remaining software/security and hardware gates are listed in `docs/AUTONOMOUS_BACKLOG.md`. Next: continue only independently safe software work; live transports remain blocked by SEC-01 and physical driver/qualification remains blocked by HW-01..HW-08.

## 2026-12-08 — verify ESP32-S3 target in generated config

- Starting live HEAD: `81a8a5e38b70b5a27531d0c356f17155a70063ce`; implementation commit: `fb87c4f79da161ef43c82094df390d200666cc95`, branch `codex/smartbenchpsu-autonomous-campaign`.
- Extended the firmware config gate to require `CONFIG_IDF_TARGET=esp32s3`. Added test coverage that mutates each required generated option (target, WDT init/panic/timeout, idle-task checks, FreeRTOS tick) and expects rejection, including a wrong chip target.
- Local validation: 69 Python tests PASS; Python compile PASS; immutable Action-pin checker PASS; generated sdkconfig checker PASS; ESP-IDF v5.5.6 local ESP32-S3 `idf.py build` PASS; image size `0x347b0`, SHA256 `6beec576ca5c8441c563fb9825cbd898efe842ca01d28ebfbc0b4ea1ad925d05`; `git diff --check` PASS.
- Exact-head CI on `fb87c4f`: Software #48154545907 PASS, Browser E2E #48154545741 PASS, Firmware #48154545827 PASS. The new firmware config check passed before packaging. Artifact #16210579625 expires 2026-12-15; archive SHA256 `6ee781cc3b2f92a63e5012afef14bd4f673b955f90746ed213471090ef3cd6c8`; app SHA256 `17008c898f5439864091101f5300e0760e1cda18bfc2861cd765899bddfb107c`. App-only, `flash_approved: false`, not a recovery image.
- No hardware was connected or flashed; no DPS write or target-chip erase/program was sent. ESP-IDF was built in the Linux executor, not on the user's Mac. No target-side watchdog or physical cutoff behavior is qualified.
- Next: publish this handoff/backlog refresh, verify workflows on the resulting docs head, and check live PR #1. The remaining transports depend on SEC-01; physical control depends on HW-01..HW-08. Keep PR Draft and use normal revert-only rollback.

## 2026-12-08 — publish watchdog configuration CI evidence

- Live branch before this handoff refresh: `2a9fe4197e7020aa8427c91b81441a093167c5a0`, following code-bearing commit `bedd2eeeefd142f1278173228ddbf24c9d40b55c`. Repository `ali96adil/SmartBenchPSU`, branch `codex/smartbenchpsu-autonomous-campaign`; PR #1 remains open, Draft, mergeable and unmerged.
- Exact-head CI on `2a9fe41`: Software #48087006410 PASS, Browser E2E #48087006543 PASS, ESP32-S3 Firmware #48087006232 PASS. The Firmware run executed the generated watchdog/FreeRTOS configuration checker successfully before packaging.
- Artifact #16180211605 expires 2026-12-15; archive SHA256 `2cf4fd913a623737f0b73c007b254f34d3a1b96d3a46e4cab00143a17e39724e`; app SHA256 `6400a3f32badbe4104d61b1ce37fd3d0c321cf4a0e3b3f5199c08ac4862ca937`. Development-only app artifact; `flash_approved: false`; not a recovery image.
- The latest code commit remains `bedd2ee`; the follow-up only refreshed backlog, handoff, build instructions and test-plan evidence. On that code commit, local ESP-IDF v5.5.6 clean-config build, 67 Python tests, config checker, Action pin checker and diff check passed. No hardware was connected or flashed; no physical watchdog behavior was tested.
- Next session: fetch the live branch and PR before acting. Transport/authentication remains gated by SEC-01; physical integrations remain gated by HW-01..HW-08. Continue with an independently unblocked host-testable task; do not add live transports or hardware mappings by assumption. Preserve PR #1 as Draft and use normal commits only.

## 2026-12-08 — enforce generated watchdog configuration in CI

- Starting live HEAD: `eed0aa4a91654768d2275da21c5252659f15f5e9`; branch `codex/smartbenchpsu-autonomous-campaign`; Draft PR #1 was open, mergeable and unmerged. Implementation commit: `bedd2eeeefd142f1278173228ddbf24c9d40b55c`.
- During clean-build review, an old ignored local `firmware/sdkconfig` was found to have `CONFIG_ESP_TASK_WDT_PANIC` disabled even though `sdkconfig.defaults` enables it. A fresh generated config applied the expected settings. This was local ignored build state, not a tracked source or CI checkout defect.
- Added `firmware/scripts/check_firmware_config.py`, unit tests, and a Firmware CI step that validates the generated config before artifact packaging: WDT init enabled, panic enabled, 5-second timeout, CPU0/CPU1 idle checks enabled, and `CONFIG_FREERTOS_HZ=100`.
- Validation: 67 Python tests PASS; Python compile PASS; immutable Action pin checker PASS; generated-config check PASS; clean-config local ESP-IDF v5.5.6 `idf.py build` PASS for ESP32-S3; `git diff --check` PASS. Binary size `0x347b0`, local SHA256 `351dce591e22dfeced77409b938dcbe216b1bf0dc2fae6792fca4424bce8fc33`.
- Exact PR-head CI on `bedd2ee`: Software #48085988376 PASS, Browser E2E #48085988142 PASS, Firmware #48085988299 PASS; Firmware CI's new config-verification step passed before packaging. Artifact #16179388000 expires 2026-12-15; archive SHA256 `0de5fb832f2612ee3cd5f6d53652ce9104456618820f81f43d4d5f9e1ef8393b`, app SHA256 `ea1d25d08c8a06af5f809e1f5fef50d470d1c8e19451b953a516b2ef1e9a1a65`. App-only, development-only, `flash_approved: false`, not a recovery image.
- No hardware connection, watchdog injection, DPS write, target-chip erase/program, factory firmware change, or board-setting change. The Task WDT remains software-build evidence only and does not establish physical cutoff.
- PR description still needs refresh to this head. Next: publish the documentation refresh, verify all CI triggered on the resulting live HEAD, then continue only with independently unblocked host/firmware work; transport, credential, and physical control gates remain closed. Rollback is a normal revert of `bedd2ee`; no force push or merge.

## 2026-12-08 — preserve invalid-configuration fault latch

- Starting source head: `641a49687f6122539c7bd93d3aa8acbdb8454b56`; the preceding exact-head CI on `bf9a325` passed all three workflows.
- Hardened `SafetyCore` itself: invalid limits now reject measurement acceptance, setpoint requests, output-enable requests, and fault acknowledgement. Regression checks confirm the `InvalidConfiguration` fault remains latched and the output request stays OFF even if callers bypass `DeviceRuntime`.
- Validation on the modified worktree: strict C++ SafetyCore tests PASS; strict DeviceRuntime transition tests PASS; 64 Python tests PASS; immutable Action pin checker PASS; ESP-IDF v5.5.6 ESP32-S3 build PASS (image `0x347a0`, 80% partition free; local binary SHA256 `2ba9d451fd677e2bbfb12f623be0c8e5ebf77b3eb35e4ee271e611a75fd161b9`); `git diff --check` PASS. This is software-build/test evidence only.
- Changed code/test files: `firmware/components/safety_core/safety_core.cpp`, `tests/cpp/test_safety_core.cpp`. No hardware connection, DPS write, target-chip erase/program, factory firmware or board setting change.
- Safety fix commit: `fa02d21c236afce813008f4d94b215eec120478d`. Current PR HEAD `e33de1e22b6e8e5989a24fc9f77b2663cc3ad02c` includes the evidence refresh; exact-head Software CI #48083497229, Browser E2E #48083497298 and ESP32-S3 Firmware CI #48083497211 all PASS. PR #1 remains open and Draft.
- Development artifact #16178811064 expires 2026-12-15; archive SHA256 `1fb2ce8a888cc165bfe4bbf60884ad2281b31296d9766a26a3099c7a626d2779`; app SHA256 `afafcc57e92e7c51ce1dd99a32e16b0295e6398718794f20601dd2abdca0f852`. It is app-only, development-only, and `flash_approved: false`.
- Next: publish this evidence refresh on the existing branch, check any new CI triggered by the docs commit, then continue with the bounded owner-queue architecture only if it can be kept inactive until secure transport gates pass.

## 2026-12-08 — GitHub Actions Node 24 migration

- Source review: the Actions job log on `b7b123e` showed Node 20 deprecation warnings for the pinned checkout v4 and upload-artifact v4 actions. Official release commits were checked for signature verification and required runner support before updating refs. Sources: [checkout v7.0.1](https://github.com/actions/checkout/releases/tag/v7.0.1), [setup-python v7.1.0](https://github.com/actions/setup-python/releases/tag/v7.1.0), [setup-node v7.1.0](https://github.com/actions/setup-node/releases/tag/v7.1.0), and [upload-artifact v7.0.2](https://github.com/actions/upload-artifact/releases/tag/v7.0.2).
- Updated all three workflows to immutable signed releases: checkout `3d3c42e5aac5ba805825da76410c181273ba90b1` (v7.0.1), setup-python `6d4fd22b20465ccc0f7354476588e8df7c9ca0e0` (v7.1.0), setup-node `949feb2413d6458794dcd2491c4babbbce0c15c1` (v7.1.0), upload-artifact `cf430e030ddbb5b0abf93d22962f4752f3646cd9` (v7.0.2). These releases require Actions Runner 2.327.1+; observed GitHub runner was 2.338.2. Checkout v7's fork restriction applies to privileged `pull_request_target`/`workflow_run`; project workflows use ordinary `pull_request` and push triggers.
- Local action-pin checker PASS, 64 Python tests PASS, `git diff --check` PASS. On exact PR head `bf9a325f795e2490cf8209a4441209c6917b0876`, Software CI #48080547503, Browser E2E #48080547506 and ESP32-S3 Firmware CI #48080547662 all PASS. The Software Actions log contains no Node 20 deprecation warning.
- Development artifact #16176044934 expires 2026-12-15; archive SHA256 `c13d590aa04a1ae0c82813e409105f59b8c6bb98c0e5913c40a7d7a367a0758c`; app SHA256 `1321b61f3b01be1e2401814d511380275ae7d2f628bd0bed657d83eaa9453ce4`. Development-only, app-only, `flash_approved: false`; not suitable as recovery firmware.
- Files: `.github/workflows/software-ci.yml`, `.github/workflows/browser-e2e.yml`, `.github/workflows/firmware-build.yml`, backlog and this handoff. No firmware change, hardware connection, flash, DPS write, or target chip command.
- Next: select and begin the bounded runtime owner-queue architecture as the next software candidate; keep live ingress/transport inactive until SEC-01 and interface qualification gates pass. Verify CI on every exact new head. Roll back action refs with a normal revert if an upstream compatibility problem appears.

## 2026-12-08 — schedule runtime telemetry expiry in safe-start task

- Starting live branch head: `868591507354a4699b80f7ca66654cc3cc2fe04e`; code commit `b7b123ee8aaf15f9fb74034d5baf7960822700bf` is now on `codex/smartbenchpsu-autonomous-campaign`; Draft PR #1 remains open, mergeable, and unmerged. Exact-head Software CI #48077260807, Browser E2E #48077260749, and ESP-IDF CI #48077260893 all passed.
- Closed the gap from the prior batch: `app_main.cpp` now calls `DeviceRuntime::poll()` with `esp_timer_get_time()` monotonic milliseconds on each FreeRTOS tick. Added the explicit `esp_timer` component dependency. First build correctly exposed the missing component dependency; after adding it, ESP-IDF v5.5.6 ESP32-S3 build passed. Image size `0x347a0` bytes (80% free in the configured 1 MiB app partition); local binary SHA256 `797477e0da026d76950de97b4ff8feb7cd2b1085f86c129048313b3b12e6bfb0`.
- Strict C++ DeviceRuntime transitions PASS, all 64 Python tests PASS, `git diff --check` PASS. Earlier Software and Browser checks on starting head PASS. This change does not make a hard real-time guarantee, prove scheduler latency under load, activate peripherals, add physical cutoff, or qualify hardware. Boot continues to pass failed self-test/interlock/communications checks, leaving the runtime fault-latched and output-request-off.
- No device was connected, measured, monitored or flashed. No DPS writes or target-chip erase/program commands were sent. No factory firmware or hardware settings changed.
- CI development artifact #16176160032 expires 2026-12-15. Artifact archive SHA256 `3c43baf610cdd5e6e6d892b97bb6100efad84483720c77e5cea65fe79d36d0f2`; packaged app SHA256 `c83b43f1d86863226ceb1d85f958e408d91c39c3211b3a2639a76090ec2a6097`. App-only, development-only and `flash_approved: false`; no recovery image.
- Local ESP32-S3 build from the changed worktree generated app SHA256 `797477e0da026d76950de97b4ff8feb7cd2b1085f86c129048313b3b12e6bfb0`; the CI artifact's independently built app has a different hash (`c83b…6097`). Both are software build artifacts only; no image was flashed.
- The code changes are committed at `b7b123e`. This handoff/backlog update is documentation-only and should be published on the same branch; verify CI if the new documentation commit triggers workflows, then continue with an independent software task. Do not merge, force-push, or re-enable output.
- Rollback: normal revert of the scheduling/dependency commit. Resume by checking live PR #1 and branch HEAD, fetching exact-head CI, reading this handoff and `docs/AUTONOMOUS_BACKLOG.md`, then continue with host-testable software work. Mac-specific setup remains blocked because this executor is Linux; hardware qualification remains blocked as listed below.

## 2026-12-07 — runtime telemetry silence polling

- Starting live PR head `f4471158393cf8446f7e50a63ff25fdd860f8b23`; Software #47663204645, Browser #47663204604 and ESP-IDF #47663204552 all passed. Draft PR #1 remains open and unmerged.
- Added serialized `DeviceRuntime::poll(now_ms)` to check telemetry age even when no new samples arrive, recording the first stale telemetry fault. Host regression covers the exact deadline, expiry, fault history deduplication and no automatic re-enable.
- Strict C++ runtime regression, 64 Python tests, ESP-IDF v5.5.6 ESP32-S3 Linux build and `git diff --check` PASS. No device was connected, monitored or flashed.
- This is a callable policy mechanism, not an active scheduler or physical cutoff. The future owner task must invoke it at a bounded period derived from configured telemetry age using the same monotonic clock. Current safe-start app has no physical output driver, valid board profile or active telemetry.
- Next: verify GitHub CI for this commit, then implement and verify a bounded owner-task scheduling contract when integrating ingress; do not activate hardware or network transports before documented gates. Normal revert only; no force push.

## 2026-12-06 — workflow action pin checker fix

- Starting branch and PR head `7b476645a70a74f6ce046c859cd050302dfe1b17`; Draft PR #1 remains open and unmerged. Its Software #46643677601, Browser #46643677402 and Firmware #46643677475 runs passed.
- Found the CI action-pin checker skipped ordinary `- uses:` entries. It now checks list and mapping forms, `.yml` and `.yaml`, and quoted references. Existing local and docker action exceptions are unchanged. Tests cover mutable tags, missing refs, valid SHA pins and missing workflow directories.
- Local validation: 64 Python tests PASS, checker PASS, `git diff --check` PASS. This is a host and CI configuration change; no firmware source, hardware connection or flash. Existing Mac setup and SEC-01/HW-01..HW-08 gates remain open.
- Next: verify GitHub CI at the current live head and continue independent software tasks. Roll back via a normal revert commit if necessary; keep PR #1 Draft.

## Session continuation — local build and tests at live PR head `25acf1e`

- Repository `ali96adil/SmartBenchPSU`; branch `codex/smartbenchpsu-autonomous-campaign`; Draft PR #1 open, unmerged, base `main` at `463029f0f547efe6287c51946de8b4212de8d960`.
- Rechecked live GitHub PR before local work. Exact head at validation start: `25acf1e060f3b74dec0b6754abbd7c2a575d2c79`; code-bearing implementation parent: `5a2108b3143e31a12ababea742eb56ea64c40f64`. This session's repository commit contains documentation refresh only; always fetch the live branch before resuming.
- Exact-head CI on `25acf1e`: Software #46468552436 PASS; Browser E2E #46468552256 PASS; ESP-IDF v5.5.6 ESP32-S3 build/package/upload #46468552438 PASS. PR remains Draft and unmerged.
- Latest GitHub artifact #15403115089 (`smartbenchpsu-development-only-25acf1e060f3b74dec0b6754abbd7c2a575d2c79`), archive SHA256 `f26d540be70fd446039f05f080a31d1d7d906f2409ac817693b79f50d84d8109`; expires 2026-12-07 17:03 UTC. App-only, `flash_approved: false`, not suitable for flashing or recovery.
- The available executor is Linux x86_64, not the user's macOS. ESP-IDF v5.5.6 and ESP32-S3 compiler tools were already present. Host build tools were missing; installed CMake 3.30.9 and Ninja 1.13.2 into the temporary workspace build-tools directory. `idf.py --version` reports ESP-IDF v5.5.6.
- Clean local `idf.py fullclean` followed by `idf.py build` for `esp32s3`: PASS on this exact source tree. App binary size `0x34700` (80% free in the configured 1 MiB app partition); local app SHA256 `eccc91defe3aeaba598d8971d282a74c4c541b8df595a564318ab6334407a75f`.
- Local development package from that binary: ZIP SHA256 `9929be426cd39875c0a9d809e2e56847b5757310d97a3a09ba0c398102e980fb`. It contains only the app, manifest, and development warning. It is not approved to flash; no bootloader/partition recovery package is included.
- All Software CI run steps were executed locally: immutable Action pin check, Python compile and 58-test suite, JS syntax, strict C++ host tests, ASan/UBSan corpora, GCC analyzer: PASS when rerun with `ASAN_OPTIONS=detect_leaks=0`. The first sanitizer execution hit the environment's LeakSanitizer/ptrace limitation; disabling leak detection was only a local workaround. GitHub Software CI passed unmodified on the same head.
- Current checkout was fast-forwarded from stale local `db4d82c` to live `25acf1e`. The older uncommitted FW-12 work was preserved in a local Git stash; do not apply it over the current branch because it predates and conflicts with later committed policy work. Current tracked worktree is clean.
- No device was connected, measured, monitored or flashed. No Mac-local install/build occurred. The Mac-specific task remains blocked until the actual Mac executor is attached.

## Current continuation point

- Current secure software boundaries are implemented and exact-head CI validated. Remaining network transports and cryptographic credential storage are blocked by SEC-01; physical control paths and OTA writer/recovery remain blocked by HW-01..HW-07.
- Do not activate REST/SSE, BLE/Setup AP, mDNS, MQTT transport, SCPI dispatch, DPS UART, PS_ON, fans, local output controls or OTA writing until their documented gates are met.
- Next useful action: when the Mac executor is available, run the pinned v5.5.6 setup/build from `docs/FIRMWARE_DEVELOPMENT.md`; otherwise take only an independently unblocked software task. No flash, monitor, erase, hardware connection or paid service.
- Keep PR #1 Draft and unmerged; normal commits only, no force push. Recheck branch/PR/CI from the live refs at every continuation.
- Temporary build artifacts: app and local package are under the firmware build tree and `/tmp/smartbenchpsu-artifacts-25acf1e`. GitHub's #15403115089 is the shareable development artifact.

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

## Local MQTT settings form

Added a collapsed Arabic/English MQTT settings form to the diagnostics
firmware. Passwords are write only; the device validates the profile and CA
before committing to separate MQTT NVS and reloading the client. The LAN HTTP
form has the limitations documented in docs/BRINGUP_STATUS.md. The initial CA
may be seeded in private NVS or uploaded through the form. No output control
is enabled. Rollback: restore the saved bootloader, partition table and app
from the pre-flash backup; preserve Wi-Fi NVS.

### Physical settings build, 2026-12-15

Source 61ed607 was built with ESP-IDF 5.5.6 for ESP32-S3 and flashed locally.
The detected chip was revision 0.2 with 8 MB flash; secure boot and flash
encryption were disabled. Two full pre-flash reads matched SHA-256 and are
stored privately outside Git. Bootloader, partition table, app and the previously
empty MQTT NVS partition were written and verified. MQTT NVS contains only the
public local CA; Wi-Fi NVS was preserved. The app was 0xefb30 bytes in a
0x300000-byte slot (69% free). The dashboard responded over station Wi-Fi,
reported control locked and showed MQTT profile missing. Broker TLS still failed
verification against the new CA; no MQTT login or discovery was verified.
The user can enter the dedicated account in the collapsed MQTT settings form.
The broker must serve the matching certificate before connection can succeed.

Recovery: use the private full backups to restore the original bootloader,
partition table and application at their original offsets. Preserve Wi-Fi NVS.

## MQTT simulation controls

Added a separate software simulation with Home Assistant discovery for voltage,
current and output. MQTT commands are bounded, processed by the home task and
never routed to a physical driver. Setpoints persist; simulated output resets
to OFF on disconnect or restart. The ESP32-S3 build with the 8 MB diagnostics
configuration completed with 69% of the app slot free. Physical deployment and
Home Assistant discovery require a device update and live verification.
Rollback: restore the previous firmware while preserving Wi-Fi and MQTT NVS.

### Simulation deployment, 2026-12-15

Built source dc2e7b0 with ESP-IDF 5.5.6 and flashed only the application
at 0x10000. The existing partition table and app matched the previous build.
Two fresh full flash backups matched SHA-256 and remain in the private local
backup directory. Wi-Fi and MQTT NVS were preserved. The device returned to
publishing, and Home Assistant displayed the Simulation voltage, current and
output entities. Output was OFF. No physical output was enabled.
Rollback: restore the prior application from the private backup at 0x10000.

## Simulation telemetry and alerts

Added ideal 5 ohm simulation measurements, mode, a latched simulated fault,
trip/reset buttons, and a persistent 12-event NVS log. The fault sensor carries
the log as attributes. Updated the Arabic dashboard source and added a Home
Assistant persistent notification automation source. All commands remain
isolated from physical drivers. The ESP32-S3 build completed with 68% of the
application slot free. Deployment requires preserving the existing NVS and
backing up the current image; restore the prior app at 0x10000 for rollback.

### Telemetry deployment, 2026-12-15

Source 453a8e0 was built with ESP-IDF 5.5.6 and the application alone was
flashed at 0x10000. Two full flash reads matched SHA-256; backups are private
outside Git. Wi-Fi and MQTT settings were preserved. Home Assistant showed
the simulation measurements, fault status, empty event log and MQTT connection.
The Arabic dashboard and persistent notification automation were saved in HA.
The application slot has 68% free. Firmware build, software CI and browser E2E
passed on the source commit. Physical output remains locked.

Reverse current was previously observed. Independent disconnection and reverse
current protection remain unverified; no powered qualification is approved.
Rollback: restore the prior application at 0x10000 from the private backup.
