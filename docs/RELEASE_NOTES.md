# Software release-candidate status

There is no flashable SmartBenchPSU release candidate yet. The current branch is a software-development draft containing a host-side simulator and local simulator dashboard.

## Software checks available

- Python unit/integration checks for simulator and loopback API.
- Host-compiled C++ safety-state tests.
- Telemetry-only Home Assistant Discovery payload generation for the simulator; no broker client or command channel.
- JavaScript syntax validation.
- GitHub Actions build/test workflow.

## Release blockers

- ESP32 firmware is not implemented or built.
- A targeted Playwright/Chromium E2E workflow has passed on commit `a692cab` for desktop/mobile, output controls, CSV, Arabic RTL, theme, and offline app-shell behavior. Re-run after later UI changes. The local environment's Chromium installation is incomplete.
- DPS5005 V1.4 pinout/register map and isolated communications are not qualified.
- Independent disconnect, OVP, thermal protection, wiring, cooling and enclosure are not built/tested.
- OTA authenticity/rollback and recovery path are not implemented.

Do not label or publish this branch as hardware-ready or flash it to a device. A future software RC tag must identify its exact supported hardware and list any qualification gates that remain.
