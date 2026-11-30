# Software release-candidate status

There is no flashable SmartBenchPSU release candidate. The current branch contains a host-side simulator, local dashboard and boot-only ESP32-S3 firmware scaffold. CI produces an explicitly development-only app package.

## Software checks available

- Python unit/integration checks for simulator and loopback API.
- Host-compiled C++ safety-state tests.
- Telemetry-only Home Assistant Discovery payload generation and bounded simulator sequence UI/API; no broker client or command channel.
- JavaScript syntax validation.
- GitHub Software CI and Playwright/Chromium E2E pass on the current code head (desktop/mobile, sequence completion/output OFF, CSV, Arabic RTL, theme, offline shell).

## Release blockers

- Firmware remains a boot-only scaffold; CI does not qualify it or produce an approved flashable image. It uploads a short-retention development-only package. Local Chromium is unavailable; browser verification runs in GitHub Actions.
- DPS5005 V1.4 pinout/register map and isolated communications are not qualified.
- Independent disconnect, OVP, thermal protection, wiring, cooling and enclosure are not built/tested.
- OTA authenticity/rollback and recovery path are not implemented.

Do not label or publish this branch as hardware-ready or flash it to a device. A future software RC tag must identify its exact supported hardware and list any qualification gates that remain.
