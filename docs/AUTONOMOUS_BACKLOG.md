# SmartBenchPSU autonomous development backlog

Updated: 2026-11-30 (Asia/Baghdad)

This file and [`AUTONOMOUS_HANDOFF.md`](../AUTONOMOUS_HANDOFF.md) are the restart sources for the autonomous campaign. Keep issue state and evidence current; a code build is not hardware qualification.

## Live state

- Repository: `ali96adil/SmartBenchPSU`
- Branch: `codex/smartbenchpsu-autonomous-campaign`
- Draft PR: #1, open and unmerged
- Current verified GitHub HEAD: `2495dd042f66eda3a219a771ce9db99269062a71`; FW-06 evidence-gate hardening is committed and all three workflows passed; FW-07 policy is in the local worktree
- Base: `main` at `463029f0f547efe6287c51946de8b4212de8d960`
- Firmware: ESP-IDF v5.5.6, ESP32-S3 target
- Latest local firmware build (FW-07 policy worktree, not committed): ESP-IDF v5.5.6 build on this Linux execution host; image `0x34700`, 80% of default 1 MiB app partition free. SHA256 `56f30b1bd082a116ed23499cc230f8e0aca9a93cdaa3848e71866dbcc3053bed`. Development evidence only, not a flash approval.
- Last verified CI on `2495dd0`: Software #46449000410, Browser E2E #46449000243, Firmware #46449000660 all PASS.
- FW-04, FW-05 and FW-06 are implemented and CI-validated. FW-07 host-only provisioning policy is locally validated; exact-head commit/CI pending. No device has been connected or flashed.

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
| FW-01 | P0 | DONE | Add boot diagnostics and register the safe firmware runtime task with ESP-IDF Task Watchdog | ESP32-S3 IDF build and 56 Python tests pass locally; diagnostics report unqualified profile/configuration and unavailable self-test/telemetry; 5-second panic-on-timeout WDT configured and app task feeds every second. No GPIO/UART/network/peripheral path. GitHub ESP32-S3 build, Software CI and Browser E2E PASS on `4756aa4`; no on-target watchdog injection or physical qualification. |
| FW-02 | P0 | DONE | Versioned fail-closed configuration codec and NVS adapter | Strict host codec tests and local ESP32-S3 build PASS; NVS init/load is wired into boot, unknown/corrupt versions fail closed, NVS is never auto-erased, and output/credential fields are absent. GitHub Firmware CI #46439067816, Software CI #46439067747, Browser E2E #46439067438 PASS on `03c1996`. No device/NVS flash behavior tested; no legacy config schema exists to migrate. |
| FW-03 | P0 | DONE | Device Runtime coordinator and typed boot result | Host transition matrix covers unconfigured/unsupported settings, boot gating, setpoint bounds, fresh/stale telemetry, explicit enable, communication fault latch and acknowledgement, reset, and ambiguous/repeated boot rejection. Local ESP32-S3 build PASS; GitHub Firmware CI #46441880646, Software CI #46441880566, Browser E2E #46441880372 PASS on `d3197a1`. No physical drivers, concurrent route integration, or device execution. |
| FW-04 | P1 | DONE | Hardware-profile schema and evidence-gated capability policy | No pin, polarity, limits, or timing mappings exist. Default/unqualified profiles expose no physical capabilities; output request requires a physically qualified profile with isolation, independent cutoff and OVP evidence. Strict host tests, full Python suite, existing C++ tests, and local ESP32-S3 build PASS. CI on `98186f1`: Software #46444664069, Browser E2E #46444664094, Firmware #46444664099 all PASS. Synthetic fixture qualification is test-only; app still supplies the unconfigured profile. |
| FW-05 | P1 | DONE | Bounded telemetry model, fault records and diagnostic snapshot | Runtime retains 16 accepted samples and 16 typed fault events; oldest-first snapshot, rotation, acknowledgement, reset and timestamp validity tested. Python 56, strict C++ set, local ESP32-S3 build PASS. CI on `232e17e`: Software #46446559020, Browser E2E #46446558805, Firmware #46446558863 all PASS. History remains volatile and single-threaded; no network export or persistence. |
| FW-06 | P1 | DONE | HAL interfaces for local controls, fan/thermal sensors, ATX standby and PS_ON, without board mappings or active GPIO drivers | FW-04; board manuals and physical qualification block activation | Mock tests pass; default services return `Unsupported` without I/O; exact-head CI on `2495dd0`: Software #46449000410, Browser E2E #46449000243, Firmware #46449000660 PASS. No pin, threshold, polarity or concrete driver; every capability needs separate evidence. |

## Active task

| ID | Priority | State | Task | Dependencies | Acceptance checks |
| --- | --- | --- | --- | --- | --- |
| FW-07 | P1 | IN PROGRESS | Fail-closed provisioning policy for authenticated BLE and fallback Setup AP | FW-02, FW-03, ENG-01; per-device proof material and encrypted storage block live transport | Host tests for local authorization, secure material/store readiness, output-off, AP fallback condition, bounded timeout and secure completion; no credential values in policy |

## Remaining software work

| ID | Priority | State | Task | Dependencies | Acceptance checks |
| --- | --- | --- | --- | --- | --- |
| FW-08 | P1 | NEXT | Device REST API and WebSocket/SSE telemetry, plus embedded PWA assets | FW-03, FW-05, FW-07 | Host/API tests; authentication and input limits; all commands pass Safety Core; network-loss never enables output |
| FW-09 | P2 | TODO | Device SCPI subset behind the same authenticated command service and state machine | FW-08 | Parser fuzz/bounds tests, command allowlist, safety authorization tests; no raw or unverified DPS commands |
| FW-10 | P2 | TODO | MQTT/Home Assistant discovery, availability and telemetry only by default | FW-05, FW-07 | Host payload tests, TLS/auth config, last-will/offline behavior, no control topics by default |
| FW-11 | P2 | TODO | Signed OTA update, rollback health gate and recovery metadata | FW-02, FW-03, exact flash/partition/recovery layout review | Host/update-state tests; invalid signatures rejected; reset/output-off invariants; CI build only until hardware identity/recovery is qualified |
| FW-12 | P2 | TODO | Development artifact packaging, provenance and SHA256 manifest | Stable firmware build and release policy | CI artifact contains binary + metadata + SHA256; explicitly marked development-only; no production/recovery claim |
| FW-13 | P2 | TODO | Automated device-runtime tests and CI matrix for host policy, pinned ESP-IDF build, static analysis, artifact checks and security scans | FW-01 through FW-12 as available | Reproducible CI on exact PR HEAD; no generated artifact silently treated as qualified |
| ENG-01 | P1 | TODO | Complete software security review and threat model for credentials, setup AP, API auth, OTA keys, telemetry/log privacy and remote control | FW-07 through FW-11 design | Review checklist with tests and mitigations; no production-ready claim |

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

## Campaign rules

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
