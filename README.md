# SmartBenchPSU

An offline-first, safety-focused controller and simulator for a bench supply built around a Ruideng DPS5005 V1.4 module.

> **Status: simulator plus an unqualified ESP32-S3 firmware scaffold; hardware qualification is blocked.** A development-only app artifact can be produced, but no firmware in this repository is approved for flashing, connection to the power supply, or control of real hardware. Do not flash, wire, energize, or use it to charge batteries. The simulator package has no serial-port access.

## What is currently implemented

- Python 3.12, dependency-free simulation primitives for idealized CV/CC loads and output states.
- Generic Modbus RTU CRC-16/framing plus an isolated, provisional DPS5005 V1.2 reference decoder, synthetic protocol peer and injected-transport read-only client. These are host-only fixtures, not a live device driver or verified V1.4 map.
- Deterministic fault injection for timeouts, disconnects, bad CRC, malformed and stale responses, protection trips, and restart.
- Loopback-only JSON API and bilingual, responsive local PWA shell for simulator control, charting, presets and CSV export.
- A bounded SCPI-like command subset over the simulator JSON API; this is not raw SCPI transport or a confirmed DPS5005 command set.
- Home Assistant MQTT Discovery payload descriptions for simulator telemetry only; no broker connection or publish operation is implemented.
- Bounded two-step UI and sequence engine in the simulator with explicit pause/resume/stop and output-off completion/fault behavior.
- Portable, hardware-agnostic C++ safety state core with explicit validated limits, latched trips and host-compiled tests. It is not connected to ESP-IDF drivers or real output controls.
- Portable C++ DPS5005 status-request/response parser as an ESP-IDF component candidate. It is read-only and host-tested; no UART transport, exact V1.4 validation, or device control exists.
- ESP-IDF v5.5.6 ESP32-S3 build scaffold with boot diagnostics, Task Watchdog, and a versioned NVS configuration codec/store. Empty, invalid, corrupt or unsupported settings fail closed; NVS is never auto-erased. An optional [home Wi-Fi profile](docs/HOME_NETWORK.md) enables a read-only ESP-IDF HTTP server. No power drivers or UART start.
- Portable Device Runtime coordinator routes boot, setpoints, telemetry, explicit enable/disable, communication/interlock faults and acknowledgement through the Safety Core. It has no peripheral drivers or network command routes.
- Unit tests and a bounded GitHub Actions workflow.

## Run the simulator tests

```sh
python3 -m compileall -q simulator tests
python3 -m unittest discover -s tests -v
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/safety_core/include firmware/components/safety_core/safety_core.cpp tests/cpp/test_safety_core.cpp -o /tmp/smartbenchpsu-safety-test && /tmp/smartbenchpsu-safety-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/dps5005_protocol/include firmware/components/dps5005_protocol/dps5005_protocol.cpp tests/cpp/test_dps5005_protocol.cpp -o /tmp/smartbenchpsu-dps5005-protocol-test && /tmp/smartbenchpsu-dps5005-protocol-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/dps5005_protocol/include firmware/components/dps5005_protocol/dps5005_protocol.cpp firmware/components/dps5005_protocol/dps5005_read_client.cpp tests/cpp/test_dps5005_read_client.cpp -o /tmp/smartbenchpsu-dps5005-read-client-test && /tmp/smartbenchpsu-dps5005-read-client-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/safety_core/include -Ifirmware/components/device_config/include firmware/components/device_config/config_codec.cpp tests/cpp/test_device_config.cpp -o /tmp/smartbenchpsu-config-test && /tmp/smartbenchpsu-config-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/device_config/include firmware/components/device_config/hardware_profile.cpp tests/cpp/test_hardware_profile.cpp -o /tmp/smartbenchpsu-profile-test && /tmp/smartbenchpsu-profile-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/safety_core/include -Ifirmware/components/device_runtime/include firmware/components/device_runtime/runtime_history.cpp tests/cpp/test_runtime_history.cpp -o /tmp/smartbenchpsu-history-test && /tmp/smartbenchpsu-history-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/device_config/include -Ifirmware/components/device_runtime/include firmware/components/device_config/hardware_profile.cpp firmware/components/device_runtime/hardware_services.cpp tests/cpp/test_hardware_services.cpp -o /tmp/smartbenchpsu-hardware-services-test && /tmp/smartbenchpsu-hardware-services-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/device_runtime/include firmware/components/device_runtime/provisioning_policy.cpp tests/cpp/test_provisioning_policy.cpp -o /tmp/smartbenchpsu-provisioning-test && /tmp/smartbenchpsu-provisioning-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/safety_core/include -Ifirmware/components/device_config/include -Ifirmware/components/device_runtime/include firmware/components/safety_core/safety_core.cpp firmware/components/device_config/config_codec.cpp firmware/components/device_config/hardware_profile.cpp firmware/components/device_runtime/runtime_history.cpp firmware/components/device_runtime/device_runtime.cpp firmware/components/device_runtime/authorization_policy.cpp firmware/components/device_runtime/status_queue.cpp tests/cpp/test_device_runtime.cpp -o /tmp/smartbenchpsu-runtime-test && /tmp/smartbenchpsu-runtime-test
python3 -m simulator.smartbenchpsu.server --port 8765
```

The firmware CI packages a short-retention development-only archive with an app SHA256 manifest. It is explicitly not approved for flashing or hardware use. To create the same local package after `idf.py build`:

```sh
python3 firmware/scripts/package_dev_artifact.py --binary firmware/build/smartbenchpsu_firmware.bin --output-dir firmware/build/artifacts --idf-version "$(cat firmware/IDF_VERSION)" --commit "$(git rev-parse HEAD)"
```

Open `http://127.0.0.1:8765`. The UI and all assets are served locally; the API refuses non-loopback binding and is simulation-only. See [API reference](docs/API.md).

Read the [safety manual](docs/SAFETY.md), [hardware inventory](docs/HARDWARE.md), [protocol evidence](docs/DPS_PROTOCOL.md), [engineering review](docs/ENGINEERING_REVIEW.md), [test plan](docs/TEST_PLAN.md), and [hardware qualification checklist](docs/HARDWARE_QUALIFICATION.md) before any physical work. [Firmware architecture](docs/FIRMWARE_ARCHITECTURE.md), [BOM](docs/BOM.md), [enclosure concept](docs/ENCLOSURE_CONCEPT.md), and [release status](docs/RELEASE_NOTES.md) clearly distinguish proposed work from implemented features. `AUTONOMOUS_HANDOFF.md` is the live work log and records the current gates.

Read the [external reference review](docs/EXTERNAL_REFERENCE_REVIEW.md), [isolation options](docs/ISOLATION_OPTIONS.md), and [engineering decisions](docs/ENGINEERING_DECISIONS.md) alongside the [protocol evidence](docs/DPS_PROTOCOL.md) before any future wiring work.

For the pinned SDK and macOS build setup, see [firmware development setup](docs/FIRMWARE_DEVELOPMENT.md).

## Evidence labels

- **Implemented/tested in software:** code paths exercised by local tests or CI.
- **Documented/design candidate:** engineering proposal awaiting evidence.
- **Hardware blocked:** needs physical inspection or measurement.
- **Not implemented:** planned work with no code yet.

Passing simulation or CI establishes software behavior only. It does not qualify an enclosure, wiring, PSU, converter, protection circuit, firmware image, or powered output.
