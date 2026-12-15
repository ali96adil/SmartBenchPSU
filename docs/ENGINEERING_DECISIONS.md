# Engineering decision log

Updated 2026-11-29. Decisions are revisable as new measurements and exact revision documentation become available.

| ID | Decision | Basis | Revisit condition |
| --- | --- | --- | --- |
| D-01 | Retain DPS5005 V1.4 factory firmware. OpenDPS is reference-only. | Factory protocol supports candidate remote monitoring; replacement firmware adds recovery and compatibility risk. OpenDPS includes different model/revision work. | A required feature cannot be achieved on stock firmware, and exact unit backup/recovery, compatibility and independent review are established. |
| D-02 | Keep Modbus RTU profile host-only and provisional. | V1.2 PDF plus ESPHome-DPS provides candidate register mappings; source/device revision match is unverified. | Exact unit read-only captures agree with display/manual across restart and reconnect. |
| D-03 | Do not create live UART, write, calibration or preset path yet. | Unknown J2 pinout/levels, firmware behavior, ground topology and isolation. | Electrical review and read-only qualification complete; separate safety approval for each write class. |
| D-04 | Keep POWER register raw and show independently calculated U×I separately. | Protocol PDF scale is ambiguous; ESPHome-DPS documents a firmware/model-context anomaly. | Exact V1.4 readback establishes scale and agreement with independent measurements. |
| D-05 | Prefer a complete isolated two-way UART module with isolated-side power as the wiring candidate. | Minimal board/cable count while avoiding a signal-ground tie, if exact module specifications and current demand meet requirements. | Exact module and DPS interface are inspected and qualified; otherwise use a custom one-board interface. |
| D-06 | Do not use a bare ADuM1201/ISO7721 as a complete isolator assembly. | They isolate data channels; they do not provide isolated-side power. ADuM1201 is also reported unavailable locally. | Re-evaluate only as part of a complete, powered barrier design. |
| D-07 | Do not directly connect ESP32 GND to ATX/DPS grounds or DPS IN−/OUT−. | Topology and shunt measurement path unknown; USB, sensors and test equipment may create hidden parallel returns. | Revision-specific ground map and safe common-ground review establishes the exact paths. |
| D-08 | Do not use DPS5005 stock Bluetooth board with ESP32-S3 as a presumed link. | Official Espressif documentation states ESP32-S3 supports BLE only, not Classic BR/EDR. Stock module protocol is unknown. | Exact module is confirmed BLE-compatible, or an additional compatible Classic BT host is designed. |
| D-09 | Keep all isolation, standby power, PS_ON and output protection values TBD until measured and documented. | Missing board, wire, connector, current, thermal and interface ratings. | Data sheets and measurement records establish a coordinated design. |
| D-10 | No purchase is recommended from this research batch. | No exact complete module was verified for supply budget, direction, isolation rating and local availability. | A candidate matches all gates and user chooses procurement. |

## Evidence boundary

The protocol decoder and docs are software/research artifacts. CI only demonstrates synthetic/software behavior. No physical unit was connected, opened, powered, measured or flashed during this work.
