# Programmable supply feature benchmark

This is a decision matrix, not a substitute for model-specific manuals or laboratory comparison. Product ranges, revisions, options and prices vary; verify the exact model before purchase. **Software effort** is a relative engineering estimate. **Incremental cost** distinguishes free software work from likely added hardware; it is not a price quote. **Risk** is Low/Medium/High; hardware-dependent means the feature needs measurement/qualification before use.

| Family / candidate | Relevant capability (manufacturer/source evidence) | Value here | Implementation | Effort | Risk / decision |
| --- | --- | --- | --- | --- | --- |
| FNIRSI DPS-150 | Compact 0–30 V, 0–5 A, 150 W class; vendor provides product and software/manual pages | Medium | Benchmark interaction and workflows only | Low | Low; not owned/assumed available; do not copy firmware or private protocol |
| Riden RD6006 / RD6012 family | Programmable buck modules; family models differ in voltage/current, interface and firmware revisions | Medium | Compare user workflows and remote-control behavior | Medium | Medium; protocol/version differences; no replacement target in this build |
| DPS5005 original firmware | Front-panel CV/CC and communication interface; exact V1.4 behavior must be verified | High | Preserve; add host-side controller only after read-only protocol qualification | Medium | High until pinout, map and isolation are verified |
| OpenDPS | Open replacement firmware, MIT-licensed repository | Low for current milestone | Read architecture and tests; do not port source into firmware | High | High; replacement risks calibration, recovery and hardware compatibility |
| Korad KA-P | Programmable models expose USB/RS-232 per manufacturer product information | Medium | Benchmark SCPI/remote instrument conventions | Low | Low for comparison; interfaces vary by suffix |
| Siglent SPD3303X/E | Three outputs, series/parallel modes, remote programming, specified measurements, SCPI/PC software | Medium | Benchmark safety controls, output grouping and acquisition | Low | Low for comparison; materially different product class |
| Rigol DP800 | Multi-channel linear supply; vendor quick guide lists USB/LAN/serial/GPIB options and remote control on supported models | Medium | Benchmark command/state model | Low | Low for comparison; options differ by model |
| Keysight E36300 | Multi-output supply; USB/LAN options, SCPI, list/sequence and logging features vary by model | Medium | Benchmark sequencing, logging and instrument conventions | Low | Low for comparison; higher-cost benchmark, not design target |
| ESP-IDF + ESP32-S3 | Vendor SDK supports Wi-Fi/BLE provisioning, HTTPS OTA and rollback; APIs evolve by major version | High | ESP-IDF v5.5.6 is pinned; safe-start firmware and GitHub ESP32-S3 CI build pass. No board identity is qualified and no local Mac build was possible this session. | High | Medium; no peripherals or security transports are activated until board/security gates pass |
| ESPHome / Home Assistant MQTT | Discovery and telemetry integration can reduce setup; control commands need explicit opt-in | Medium | Host policy allows only exact telemetry, availability and HA discovery publish topics; every subscription is denied. No broker client/publish transport exists. | Medium | Medium; credentials, TLS, Last Will and offline behavior still gate transport |
| mDNS service discovery | Local hostname can improve browser/app discovery on a trusted LAN | Medium | No device mDNS service is registered; service advertisement is gated on authenticated network startup and a stable per-device identity. | Low | Medium; avoid leaking device identifiers or advertising control service before authentication |
| REST / SCPI subset | REST fits browser controller; SCPI supports test automation vocabulary | High | Host-only exact REST/events route/auth policy and bounded SCPI parser are tested; no device server, SSE or dispatch | Medium | Medium; auth inputs are policy facts, not a concrete session implementation |
| Modbus RTU | Generic framing is simple and CRC is testable; actual DPS5005 V1.4 map is unverified | High | Generic framing, provisional decoder, synthetic peer and injected read-only client pass host tests; 4096 bounded frames also pass sanitizer checks. No UART driver or live device path. | Medium | High until exact device evidence; no physical writes |

## Feature build, cost and risk matrix

| Feature | Daily-use value | Implementability without hardware | Incremental cost | Main risk | Decision |
| --- | --- | --- | --- | --- | --- |
| Simulator, CV/CC, load changes, protocol and fault injection | High for development | Fully software; model and synthetic Modbus peer are tested | No added parts; engineering time | Idealized model/register conventions can be mistaken for real dynamics | Keep visibly simulator-only |
| Local bilingual UI, charts, presets, CSV | High | Simulator PWA, charts, presets, CSV and offline app shell exist; browser E2E passes. Device-facing PWA/data service is not integrated. | No added parts | Stale/unavailable data; browser compatibility | Simulator UI is tested; device UI awaits authenticated transport |
| Setpoint limits, safe startup, output-off after restart | Essential | Policy core can be host-tested; C++ core exists | No parts for code; physical OFF/interlock still needs independent circuit | Software cannot interrupt energy if MCU/DPS fails | Implement firmware only after independent protection design |
| DPS5005 telemetry and commands | High | FC03, injected RTU exchanges, cross-checks and stale telemetry rejection are tested; exact device map/pins cannot be completed safely without unit | Isolator, harness, testing equipment likely | Wrong register scaling, ground loop, unintended write | Read-only physical discovery first; writes deferred |
| Wh/Ah and CSV logging | Medium | Computation/UI is straightforward | No added parts if telemetry becomes reliable | Accumulated error from inaccurate/stale samples | UI estimate exists; labelled sampled and session-only |
| User timer and output sequences | Medium | Bounded simulator sequence engine is implemented; physical timing and OFF behavior remain unqualified | No added parts for software | Clock drift, reset, lost communication, output cannot be made safe by software alone | Simulator sequence only; hardware implementation gated on physical cutoff and timing qualification |
| Independent OVP, fuse, DC disconnect, thermal cutoff | Essential | Schematic research can proceed, but values cannot be finalized without ratings and measurements | Additional rated components and wiring; exact cost TBD | Fire, high-energy fault, output damage | Required before powered integration; not yet designed/tested |
| Temperature measurement and fan control | Medium | Injected thermal trip, fan hysteresis and failure handling are tested; real sensor and control need hardware | Sensor, connector, driver; cost TBD | Sensor placement/failure or fan stall | Do not enable until tested; hardware cutoff independent |
| Wi-Fi setup AP and BLE provisioning | Medium | Optional NimBLE Security 2, Swift client and ESP-IDF RAM station trial exist. The home fallback AP serves diagnostics only. Encrypted store binding and identity are pending. | No added parts beyond identified ESP32 board; engineering/storage cost | Credential exposure, open setup window | Transport remains blocked until SEC-01 provisioning, key recovery and encrypted storage gates are qualified |
| REST and SCPI control | Medium | Simulator JSON API and a bounded SCPI-like subset exist; no device service | No added parts | Unauthorized/ambiguous command may enable output | Device API not implemented; authenticate and keep local limits authoritative |
| Home Assistant MQTT telemetry/discovery | Medium | Simulator payload descriptions and host-side device topic policy exist; no broker client or actual MQTT publishing | Usually no device parts; broker/network already required | Retained commands, stale control, broker compromise | Topics are telemetry/discovery-only and subscriptions denied; TLS, credentials, Last Will and payload schema gate transport |
| Authenticated OTA with rollback | Medium | P-256 manifest verification, staging policy and conditional boot rollback adapter exist. No active installation or production trust anchor. | No external service required; flash partitions and test time required | Bricked board or malicious image | Defer until trust-root, anti-rollback, exact partition and recovery path are verified |
| Calibration assistant | Low for normal daily use | Read-only workflow can be planned; coefficient writes require standards/unit | Calibrated DMM/load and reference equipment may be costly | Calibration damage or false accuracy claims | Advisory/read-only only; writes out of scope |
| Adaptive boost control | Low-to-medium | Algorithms can be simulated; plant cannot be identified without measurement | Potential sensor/control modifications and extensive test equipment | Instability, overvoltage, converter damage | Disabled by default; no implementation until hard ceilings and plant tests |
| Battery charging | Not required for general supply | Software alone cannot validate cell chemistry or pack safeguards | Cell-specific hardware/sensors/protection and test equipment | Fire/injury from charging faults | Explicitly not a charger; excluded |
| Electronic load | Useful but different function | Not a supply firmware feature | Separate power stage and thermal design | High heat and current handling | Separate future project |

The purchase cost of finished bench instruments is not compared here: current regional pricing, availability and exact model suffix were not verified. Product rows above compare documented capabilities only and do not imply SmartBenchPSU matches their measurement accuracy or safety certification.

## Decision summary

- Prioritize safe local control, explicit OFF on boot/reconnect, readback, fault history and responsive UI over duplicating features already present in the DPS5005.
- Treat output limiting as layered: software bounds, the DPS's own qualified behavior and independent hardware protection. Software is not a substitute for hardware cut-off.
- Use Home Assistant telemetry/discovery before enabling commands. If commands are later added, require authentication, bounded setpoints, local fault checks, and explicit opt-in.
- Exclude battery charging and electronic-load functions from this project release.
- Preserve the original DPS firmware. Do not implement protocol writes until protocol and isolation gates pass.

## References

- [FNIRSI DPS-150 manufacturer page](https://www.fnirsi.com/products/dps-150)
- [FNIRSI manuals and firmware downloads](https://www.fnirsi.com/pages/manuals-firmwares?category=power-performance)
- [Korad KA series manufacturer information](https://www.koradtechnology.com/product/83.html)
- [Siglent SPD3303X/X-E manufacturer page](https://www.siglent.com/int/products-overview/spd3303x-x-e/)
- [Rigol DP800 quick guide](https://supportint.rigol.com/Public/Uploads/uploadfile/files/20210330/20210330094309_6062822d58d13.pdf)
- [Keysight E36300 user guide](https://www.keysight.com/pl/en/assets/9018-04576/user-manuals/9018-04576.pdf)
- [ESP-IDF ESP32-S3 OTA guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/ota.html)
- [ESP-IDF Wi-Fi provisioning guide](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32s3/api-reference/provisioning/wifi_provisioning.html)
- [Home Assistant MQTT integration](https://www.home-assistant.io/integrations/mqtt/)
- [OpenDPS LICENSE](https://github.com/kanflo/opendps/blob/master/LICENSE) (MIT)
- [RidenDPS LICENSE](https://github.com/mariusgreuel/ridendps/blob/master/LICENSE) (GPL-3.0)

Third-party code is not incorporated. The licensed projects are cited only as references; protocol descriptions still need validation against the user's exact unit.
