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
| Safety state machine | Portable runtime coordinator for boot, ready, enabled, fault, explicit reset/enable | All software requests pass through Safety Core; reset and link loss never auto-enable; hardware disconnect remains independent |
| Sensor/telemetry | Temperature and voltage/current samples with age/quality | Mark stale/missing data; do not substitute simulator defaults |
| Config manager | Versioned safety-limit schema and NVS persistence | Validate before activation; zero defaults are unconfigured; unknown/corrupt data fails closed; never erase NVS automatically |
| Wi-Fi/BLE provisioning | Secure station setup and fallback setup AP | Authenticated provisioning, time-bounded AP and network reset policy |
| Local API/Web | UI, diagnostics and REST | Authenticated on device, bounded inputs, local safety checks |
| MQTT/SCPI | Optional telemetry/automation | Disabled by default for output commands; always apply local limits |
| OTA/fault log/power | Signed update, rollback, durable bounded fault record, watchdog | Never alter output enable state during reset/update; test rollback before use |

The portable C++ `safety_core` component is implemented and host-tested. It validates caller-supplied limits, gates enable on fresh measurements/interlock/communications, latches link/sensor/protection faults, and requires explicit acknowledgement plus fresh safe telemetry to clear. The test fixture values are not hardware ratings.

The version-1 `HardwareProfile` schema is now host-tested and linked to `DeviceRuntime`. Its default profile is unconfigured, and it contains no pin numbers, polarity, voltage/current ratings, or timing constants. Each physical capability is false by default. A software output request additionally requires explicit output-path, isolation, independent-cutoff and independent-OVP evidence. DPS UART read requires electrical and read-only protocol evidence plus isolation; `PS_ON` requires verified polarity and reset-inactive state plus isolation; fan, local-control and thermal capabilities each require their own path/sensor evidence. The application supplies only the default unconfigured profile; synthetic qualified test fixtures are not board evidence. This schema is not persisted to NVS yet.

The FW-05 `RuntimeHistory` adds fixed-capacity in-memory rings for the latest 16 accepted measurements and 16 typed fault events. It overwrites the oldest entry, exposes records oldest-first, and provides a fixed-size typed snapshot for later diagnostics. It stores no free-form text, credentials, network identifiers, or command strings. Events distinguish fault latch, explicit acknowledgement, and watchdog reset. A timestamp of zero is marked invalid; the caller must supply a monotonic timestamp to make event time usable. This history is volatile, single-threaded, not durable across reset, and has no JSON/API export route yet.

The FW-06 hardware-service boundary defines typed read-only local-control and thermal observations plus abstract fan and ATX power/standby requests. `GuardedBoardServices` checks the corresponding capability in the physically qualified hardware profile before any call reaches a board port. The built-in `UnavailableBoardServices` returns `Unsupported` and performs no I/O. No concrete GPIO, sensor, fan, ATX or PS_ON driver is registered; request enums express logical intent and encode no electrical polarity. Any future output-related service must be invoked through `DeviceRuntime`/Safety Core policy, and `PS_ON` is not a physical output disconnect.

FW-07 currently has a host-tested provisioning policy only. It allows BLE or a fallback Setup AP only after local pairing authorization, per-device secure material, encrypted credential storage readiness, and confirmed output-off state. Setup AP is denied while saved Wi-Fi is usable. Sessions expire within a caller-selected bounded timeout (maximum ten minutes), and completion requires an authenticated secure session plus verified network connection. It accepts no credentials or secret strings itself. The ESP-IDF Wi-Fi/BLE transport and credential persistence are deliberately not started: `sdkconfig` currently has NVS encryption disabled, and no per-device proof-of-possession provisioning mechanism is available. See [threat model](THREAT_MODEL.md).

The ESP-IDF application scaffold links the Safety Core, DPS5005 protocol, device-config and device-runtime components. The portable `DeviceRuntime` coordinator routes boot, setpoints, samples, explicit enable/disable, interlock/communication changes, fault acknowledgement and watchdog reset through Safety Core. It rejects requests before boot and after reset; faults disable the software output request and cannot be cleared by communication recovery alone. `DeviceRuntime` is deliberately single-threaded: every future network, MQTT, SCPI, BLE/AP or local-control ingress must enqueue requests to one owner task, or protect the complete API with an external serializer; direct concurrent calls and unsynchronized `history()` references are unsupported. A host stress test exercises the external-serialization contract and verifies that faults/reset leave output requests off. It owns no driver and has no network route. The config codec stores an explicit little-endian schema-v1 record with CRC-32; NVS keeps it as one blob. The only stored fields are caller-supplied safety limits. Defaults are all zero/unconfigured, writes reject non-finite or non-positive values, and corrupt or unsupported versions never activate. There is no older firmware config to migrate; unknown versions are rejected rather than guessed. The store never erases NVS automatically. It does not persist an output-enabled flag, credentials or board pin assignments. At boot, NVS status is reported and only a valid schema can supply limits to the policy; the hardware profile remains unconfigured. Self-test/interlock/communications fail startup closed. GPIO, UART, Wi-Fi, BLE and physical-control paths remain disabled. A successful build is software evidence only and is not an approved image for flashing.

The portable C++ `dps5005_protocol` component candidate builds and host-tests a provisional FC03 request/response parser plus a bounded read-only transaction over an injected exchange callback. It has no UART transport, GPIO, write functions, firmware application, or exact-unit protocol qualification. Python profile/simulator code and the C++ decoder intentionally share the same provisional evidence limits. The callback owns transport timeout enforcement; the client only validates a nonzero timeout argument and bounds retries.

The remaining table is an architecture plan, not integrated ESP32 firmware. The component does not drive GPIO, UART, the DPS, relays, or an independent physical disconnect. Its caller must poll freshness, map requests to separately qualified hardware, and keep the external protection independent. `simulator/smartbenchpsu/` is Python host software; it is not flashed to the ESP32.

## Time and output evidence in maintenance policies

- The pairing owner must supply current independent output-off evidence on
  start, poll, remaining-time queries and completion. Unknown counts as false.
  Reading remaining time advances the state, so an expired session cannot
  reopen after clock regression. Loss of output evidence cancels the session.
- The update owner must recheck output-off evidence at staging acknowledgement,
  trial start, each supervisor poll and final confirmation. Trial time is
  monotonic and local to that boot. A zero or overflowing trial budget, missed
  deadline, clock regression, failed health or lost output evidence requires
  rollback. Reset discards an unstaged review approval.
- These portable objects do not persist through reset. A future integration
  must enforce the lock independently, bind the exact image digest to all
  steps, reconstruct pending boot state from verified platform metadata
  and exercise actual rollback before qualification. No timeout has been
  selected for a physical board. No partition writes or reboot hooks exist.

## Serialized status requests

StatusQueue is a portable eight-entry FIFO for a single owner of DeviceRuntime.
It accepts only authenticated status requests. Session checks run at admission
and delivery. Overflow rejects the ticket and consumes its sequence. The caller
must use a fresh sequence for retry. Delivery checks the current channel
generation, scope and expiry, polls the safety core, then copies policy state.
The reply never asserts actual electrical output. Local OFF is synchronous.

The owner must call invalidate on session loss, device_link_lost on DPS link
failure and reset for the modeled watchdog transition. Route all such lifecycle
events through the owner. Do not call from multiple tasks. A future RTOS ingress
adapter still needs producer serialization, trusted session binding and load
tests. Neither the queue nor a network transport is started by app_main.

## Station and provisioning owner

NetworkOwner runs on the serialized supervisor. Its default security facts
are false, so boot and polling stay offline. No radio, keys or service starts.
With injected security evidence a saved station gets three 15 s attempts,
with 1 s then 2 s backoff. These are development policy choices. A missed
deadline rejects even a successful late callback. Each transition changes
the generation. A future adapter must bind callbacks to their originating
generation and supply owner time, never peer timestamps.

No credentials or exhausted retries leave the owner waiting for local
authorization. SetupRequired does not open a network. BLE and Setup AP use
the existing bounded provisioning policy, with authenticated completion,
network verification and independent output-off evidence. On security loss
the owner stops. A future adapter must tear down old sessions and services
and cancel old work at transitions. The owner has no output-control methods.
