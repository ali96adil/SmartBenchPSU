# Research status

This register tracks sources and decisions; it does not claim every product has been lab-tested. See [feature benchmark](FEATURE_MATRIX.md) for the current comparison and [source register](RESEARCH_REGISTER.md) for dated links, evidence limits, and license notes.

## Current decision

- Retain DPS5005 factory firmware and begin with read-only interface discovery only after exact V1.4 wiring/pin roles and isolation can be measured safely.
- Use generic Modbus RTU CRC/framing in the host simulator. No device-specific register map is asserted or used.
- Prefer a pinned ESP-IDF release for future ESP32-S3 firmware; provisioning and rollback APIs must be checked against that exact release.
- Start Home Assistant support with MQTT availability and telemetry; remote output commands remain opt-in and are not implemented.
- Keep battery charging, electronic load, adaptive boost control, and calibration writes out of the current software release.

## Open source/schematic rights

The reverse-engineering reference discussed in the original project notes is [this video](https://www.youtube.com/watch?v=tZbKJUHhbis) by Konstantin Grigoriadis. The user previously requested a corrected two-page schematic including R20/R21 and permission to reference it. Do not reproduce screenshots or any third-party schematic unless the author/rights holder has granted appropriate permission and the exact revision is verified.

OpenDPS (MIT) and RidenDPS (GPL-3.0) were reviewed as reference projects only; no source code is copied into SmartBenchPSU.
