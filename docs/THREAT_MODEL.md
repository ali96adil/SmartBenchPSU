# SmartBenchPSU firmware threat model

Updated: 2026-12-14 (Asia/Baghdad)

## Scope

This review covers the ESP32-S3 software scaffold and planned local provisioning path. It is not a penetration test or a claim of production security. Home diagnostics use Wi-Fi membership and read-only HTTP. BLE, device command routes, MQTT transport, OTA and power drivers remain inactive.

## Assets and trust boundaries

| Asset | Required protection | Current state |
| --- | --- | --- |
| Wi-Fi credentials | Encrypted at rest; never logged or exported in diagnostics | Home profile is read from unencrypted NVS. Physical access may disclose the key. |
| Provisioning proof material | Unique per device, protected from firmware extraction, available only during authenticated pairing | No source or manufacturing process exists; provisioning transport is disabled |
| OTA signing trust | Public verification key immutable to normal OTA; private key kept outside the repository | Development signature tests use temporary keys only. No trusted device key is installed. |
| Output-control policy | Every command passes Safety Core and profile evidence gates; reset/link loss leave request OFF | Host policy and profile gates exist; no active driver/API |
| Telemetry and fault history | Bounded, numeric-only, no credentials or network identifiers | Fixed-size volatile history; not exposed or persisted |
| Local network service | Authenticated, bounded, closed outside intended provisioning/session windows | Home HTTP is visible to all connected LAN clients. No per-user login, encryption or commands. |

## Threats and controls

- **Nearby attacker attempts open AP/BLE pairing.** The policy requires a local pairing authorization event, per-device secure material, encrypted-storage readiness, and confirmed output OFF. Setup AP start is rejected while saved Wi-Fi is usable. Actual transport startup is not implemented.
- **Attacker captures or replays provisioning traffic.** No provisioning session can complete unless the transport reports an authenticated secure session and a verified network connection. No security mode or per-device proof is configured yet; therefore the policy is not authorization to expose a real provisioning endpoint.
- **Credentials leak through logs or API.** Provisioning policy and runtime history contain no credential or arbitrary-string fields. Home credentials are never part of the HTTP response. Network membership and UI authenticity are not guaranteed by HTTP.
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


## Review update — 2026-11-30

This is a source review of the current host-testable policies at campaign HEAD `c796618` and the telemetry-only MQTT policy follow-up. It is not a penetration test, cryptographic verification, or physical qualification. The MQTT follow-up permits only exact per-device telemetry, availability, and Home Assistant discovery paths; the corrected allowlist itself is being revalidated on the current branch head.

| Area | Finding | State / required gate |
| --- | --- | --- |
| Authentication and identity | Authorization accepts caller-supplied boolean facts. It does not authenticate a principal, validate a certificate/token, bind scopes to a session, prevent CSRF, or establish device identity. | **Not an authentication implementation.** Keep every server inactive until a concrete secure session adapter proves those facts and negative tests cover replay, expiry, origin and privilege boundaries. |
| Provisioning | Provisioning policy likewise consumes security/readiness facts supplied by its caller; no BLE/AP transport, PAKE/PoP exchange, rate limiter, or encrypted credential writer exists. | **Policy only.** Do not expose an AP or BLE pairing service until per-device secret enrollment, secure protocol choice, lockout and recovery are designed and tested. |
| MQTT / Home Assistant | Offline policies prepare bounded discovery and readback payloads, limit state batches, request offline availability on stale input, and reject subscriptions. Per-device identifier uniqueness, physical readback, TLS and broker ACLs remain unverified. | **Inactive.** Require authenticated broker, verified certificate and credentials, transport failure handling, actual Last Will and HA lifecycle tests. |
| SCPI / REST routing | Parser and route allowlists are bounded and mutations route to DeviceRuntime, but route authorization remains dependent on unimplemented caller-authentication facts. | **Inactive.** Require authenticated transport and per-command scope tests; malformed/unknown inputs must fail closed. |
| OTA | The detached signature verifier binds the SHA-256 digest, board, target, size and version. Low-level policy tests can still inject facts. No immutable trust root, persistent version floor or partition writer is installed. | Use begin_signed for an independently trusted source. Keep OTA installation disabled until trust, rollback protection, output isolation and recovery are qualified. |
| Storage and diagnostics | Current NVS record excludes credentials and output state, and logs report configuration status rather than secrets. NVS encryption is not enabled; there is no credential store to review yet. | **No secrets may be persisted.** Before credentials are added, define unique per-device keys, encryption enablement, provisioning/recovery, redaction tests and loss-of-key behavior. |
| CI and artifacts | Firmware artifact packaging is app-only and labels `flash_approved: false`; no hardware image is declared recoverable. CI action references are SHA-pinned to reviewed GitHub commits, checked by a repository script; ESP-IDF is pinned separately by release. | Keep artifact permissions minimal and retention short. Action references are SHA-pinned and an automated checker prevents mutable refs; review upstream provenance whenever refreshing a pin. Never publish secrets or firmware dumps. |

### Release-blocking security gates

1. Implement a concrete per-device authenticated session and encrypted secret storage, then test expiry, replay resistance, revocation/reset, authorization scopes and secret redaction.
2. Keep MQTT telemetry-only: validate strict bounded numeric payloads, broker TLS identity and credentials, Last Will/offline state, bounded rate and retained discovery semantics. No command subscription is allowed.
3. Implement OTA only with a reviewed signature format, protected public trust anchor, anti-rollback policy, exact partition/recovery qualification, and tested failed-trial rollback.
4. Add concurrency/race tests around every command ingress before any API or MQTT command can reach DeviceRuntime.
5. Re-run the security review after transport/security integration. Until then, the software security status is **reviewed with blocking gaps**, not production-secure.
