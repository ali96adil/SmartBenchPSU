# Firmware architecture decision and status

## Foundation choice

Use Espressif ESP-IDF as the primary ESP32-S3 SDK, with the vendor toolchain and component model. It provides a direct path to the SoC's Wi-Fi/BLE services, secure provisioning, watchdog, NVS, HTTPS OTA and rollback facilities. The firmware scaffold and CI are now pinned to ESP-IDF v5.5.6; see [firmware setup](FIRMWARE_DEVELOPMENT.md). PlatformIO may be used as an editor/build wrapper only if it keeps the same pinned ESP-IDF toolchain; Arduino compatibility is not the safety/runtime architecture.

Official references:

- [ESP-IDF ESP32-S3 OTA and rollback](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/ota.html)
- [ESP-IDF Wi-Fi provisioning](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32s3/api-reference/provisioning/wifi_provisioning.html)
- [ESP-IDF security guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/security/security.html)

## Planned component boundaries

| Component | Responsibility | Safety contract |
| --- | --- | --- |
| HAL / board profile | GPIO/UART/I2C/ADC/timer abstraction | Board profile must be backed by exact board docs and inspection; no current pin assignments |
| DPS protocol driver | Framing, CRC, timeouts, read/write serialization | Start read-only; device-specific map remains disabled until qualified |
| Safety state machine | Boot, ready, enabled, fault, explicit reset/enable | Reset and network loss never auto-enable output; hardware disconnect remains independent |
| Sensor/telemetry | Temperature and voltage/current samples with age/quality | Mark stale/missing data; do not substitute simulator defaults |
| Config manager | Limits, preferences, versioned migration | Validate before activation; preserve safe defaults and avoid credential logging |
| Wi-Fi/BLE provisioning | Secure station setup and fallback setup AP | Authenticated provisioning, time-bounded AP and network reset policy |
| Local API/Web | UI, diagnostics and REST | Authenticated on device, bounded inputs, local safety checks |
| MQTT/SCPI | Optional telemetry/automation | Disabled by default for output commands; always apply local limits |
| OTA/fault log/power | Signed update, rollback, durable bounded fault record, watchdog | Never alter output enable state during reset/update; test rollback before use |

The portable C++ `safety_core` component is implemented and host-tested. It validates caller-supplied limits, gates enable on fresh measurements/interlock/communications, latches link/sensor/protection faults, and requires explicit acknowledgement plus fresh safe telemetry to clear. The test fixture values are not hardware ratings.

An ESP-IDF application scaffold now links the safety core and DPS5005 protocol components. At boot it instantiates the safety policy with intentionally invalid limits, checks that it remains fault-latched/output-request-off, and logs that no hardware services are enabled. It does not initialize board peripherals, UART, Wi-Fi, BLE, or physical control. A pinned ESP-IDF CI workflow builds this scaffold for ESP32-S3; the resulting build is software evidence only and is not an approved image for flashing.

The portable C++ `dps5005_protocol` component candidate builds and host-tests a provisional FC03 request/response parser plus a bounded read-only transaction over an injected exchange callback. It has no UART transport, GPIO, write functions, firmware application, or exact-unit protocol qualification. Python profile/simulator code and the C++ decoder intentionally share the same provisional evidence limits. The callback owns transport timeout enforcement; the client only validates a nonzero timeout argument and bounds retries.

The remaining table is an architecture plan, not integrated ESP32 firmware. The component does not drive GPIO, UART, the DPS, relays, or an independent physical disconnect. Its caller must poll freshness, map requests to separately qualified hardware, and keep the external protection independent. `simulator/smartbenchpsu/` is Python host software; it is not flashed to the ESP32.
