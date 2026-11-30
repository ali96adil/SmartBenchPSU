# SmartBenchPSU firmware threat model

Updated: 2026-11-30 (Asia/Baghdad)

## Scope

This review covers the ESP32-S3 software scaffold and planned local provisioning path. It is not a penetration test or a claim of production security. The device firmware currently has no active Wi-Fi/BLE service, REST/SCPI endpoint, MQTT client, OTA flow, or board-control driver.

## Assets and trust boundaries

| Asset | Required protection | Current state |
| --- | --- | --- |
| Wi-Fi credentials | Encrypted at rest; never logged or exported in diagnostics | Not stored by this firmware; NVS encryption is disabled in current SDK config |
| Provisioning proof material | Unique per device, protected from firmware extraction, available only during authenticated pairing | No source or manufacturing process exists; provisioning transport is disabled |
| OTA signing trust | Public verification key immutable to normal OTA; private key kept outside the repository | No OTA implementation or key exists |
| Output-control policy | Every command passes Safety Core and profile evidence gates; reset/link loss leave request OFF | Host policy and profile gates exist; no active driver/API |
| Telemetry and fault history | Bounded, numeric-only, no credentials or network identifiers | Fixed-size volatile history; not exposed or persisted |
| Local network service | Authenticated, bounded, closed outside intended provisioning/session windows | No live service is registered |

## Threats and controls

- **Nearby attacker attempts open AP/BLE pairing.** The policy requires a local pairing authorization event, per-device secure material, encrypted-storage readiness, and confirmed output OFF. Setup AP start is rejected while saved Wi-Fi is usable. Actual transport startup is not implemented.
- **Attacker captures or replays provisioning traffic.** No provisioning session can complete unless the transport reports an authenticated secure session and a verified network connection. No security mode or per-device proof is configured yet; therefore the policy is not authorization to expose a real provisioning endpoint.
- **Credentials leak through logs or API.** Provisioning policy and runtime history contain no credential or arbitrary-string fields. No Wi-Fi credential store or network diagnostics exist.
- **Remote command bypasses local safety.** No device command routes exist. Any future remote action must enter through DeviceRuntime/Safety Core; MQTT control topics remain disabled by default.
- **Forged or stale telemetry enables an output request.** Safety Core checks finite/nonnegative readings, increasing sequence, timestamp age and limits. Output request also needs a qualified HardwareProfile with isolation, independent cutoff and OVP evidence. No physical path exists.
- **Reset, watchdog, or lost communication re-enables power.** Runtime clears its request on reset and latches communication/sensor faults. No hardware cutoff behavior has been tested; software cannot replace independent protection.
- **Malformed or high-volume diagnostic data exhausts memory.** Runtime history uses fixed 16-entry rings and numeric enums/measurements; no dynamic strings or unbounded queue are present.

## Required before enabling network provisioning

1. Select an ESP-IDF secure provisioning mode and transport using the pinned v5.5.6 documentation; never use plaintext security mode.
2. Establish a per-device proof-of-possession or verifier provisioning and recovery process. Do not embed a shared development secret or commit secrets.
3. Enable and qualify NVS/flash encryption and its key recovery process before persisting Wi-Fi credentials. Current `sdkconfig` has `CONFIG_NVS_ENCRYPTION` unset.
4. Bound retries, session duration, AP lifetime and network reset scope; require local authorization and stop the service after success, cancel or timeout.
5. Test credential redaction, storage errors, downgrade/replay handling, reconnect behavior, offline operation and reset/output-off invariants.
6. Bind every future control endpoint to authenticated authorization and DeviceRuntime/Safety Core. Do not create MQTT/SCPI control paths that bypass it.

## Required before enabling OTA or physical control

- OTA needs a signed-image trust root, key custody, anti-rollback policy, partition/recovery evidence, failed-update rollback tests and output-off reset behavior. No keys or recovery procedure may be invented.
- Physical control needs exact board identities, reviewed pin/polarity maps, verified inactive/reset states, independent cutoff/OVP/thermal evidence and physical qualification. Current capabilities remain disabled.
- Threats from physical access, compromised build hosts, malicious upstream dependencies, RF jamming and hardware faults are not mitigated by this software-only review.
