# SmartBenchPSU autonomous handoff

Updated: 2026-11-29 (Asia/Baghdad)

## Verified repository state

- Repository: `ali96adil/SmartBenchPSU`, public; authenticated GitHub connection reports admin/push access.
- `main` HEAD verified as `463029f0f547efe6287c51946de8b4212de8d960`, matching the supplied initial commit.
- Main tree contained eight files: `AGENTS.md`, `README.md`, and six `docs/*.md` files. There was no implementation or CI at that point.
- Development branch created: `codex/smartbenchpsu-autonomous-campaign` from the verified main commit.
- Execution environment came up empty rather than as a checkout. Local implementation is being built and tested in an isolated working directory; GitHub API is the available source-control route.

## Decisions

- Keep DPS5005 factory firmware. Protocol sources describe a Modbus RTU family protocol, but no register map or J2 pinout is accepted until V1.4 read-only measurements verify them.
- Prefer ESP-IDF as the future ESP32-S3 firmware baseline because the chip vendor documents provisioning, secure OTA and rollback. Pin the SDK release only when firmware/toolchain configuration begins.
- Start with an offline Python simulator and generic RTU framing. It performs no serial I/O and embeds no device addresses/register meanings.
- Keep physical output OFF after restart and reconnect; require an explicit subsequent enable command.
- Do not publish third-party schematics/screenshots or copy reference code. OpenDPS (MIT) and RidenDPS (GPL-3.0) are reference-only.

## Work completed in this batch

- Added software-only simulation model for setpoint bounds, CV/CC behavior, load changes, output state and protection trips.
- Added generic Modbus RTU CRC/request framing; no hardware-specific map or serial driver.
- Added fault injection for timeout, disconnect, corrupt CRC, malformed response, stale data, protection faults and restart.
- Added deterministic simulator/protocol/API tests and a bounded Python 3.12 plus Node 22 GitHub Actions workflow.
- Added preliminary comparison matrix, protocol evidence limits, hardware power/safety review, source-linked research register, MIT license and third-party notices, and project status README.
- Second batch adds a loopback-only JSON API for simulation configuration, telemetry, simulated output, load changes and fault injection; every response is marked `simulation_only`.
- Third batch adds a bilingual responsive local PWA shell with live simulator readings, graph, session Wh/Ah, local presets, auto-off timer, CSV export, theme/language preference and cached app shell.
- Documentation batch adds contributing/security/release/calibration/installation/flashing/recovery/firmware architecture/BOM/enclosure/qualification guidance and GitHub templates; all hardware-specific values remain TBD where evidence is missing.
- Portable C++ safety core was added as an ESP-IDF component candidate and host-tested. It has no GPIO/UART/output driver integration; its explicit test limits are not hardware ratings.
- Added a bounded, one-line SCPI-like simulator subset over JSON for output/settings/readback/reset; it does not establish raw SCPI transport or device command compatibility.
- Added Home Assistant MQTT Discovery payload generation and an API listing for telemetry-only entities; it does not connect to or publish to an MQTT broker and defines no control topics.

## Test evidence

- `python3 -m compileall -q simulator tests`: PASS.
- `python3 -m unittest discover -s tests -v`: PASS, 25 tests (including protocol response, simulator SCPI and Home Assistant payload generation, local API and static assets).
- C++17 `safety_core` compiled with `-Wall -Wextra -Werror -pedantic`; 8 deterministic host test scenarios: PASS.
- `node --check web/app.js`: PASS; web manifest parses as JSON; static UI assets have no external network dependency.
- GitHub issue/workflow YAML parses successfully; documentation whitespace check passes.
- These results cover software simulation only. No embedded firmware build, browser test or physical test has run.
- The local `/usr/bin/chromium` wrapper targets a missing binary, so local browser launch is unavailable. Targeted GitHub Chromium E2E run `46246797540` on commit `a692cab` passed: desktop/mobile layout, simulated CV output on/off, CSV download, Arabic RTL, theme toggle, and offline app shell.

## Qualification status

- Software simulator, generic framing, loopback JSON API and local PWA shell: implemented; unit/integration/static checks pass. Browser E2E is verified on commit `a692cab`; later changes in this work batch affect simulator SCPI only.
- Hardware wiring/protection/thermal design: desk review only; not approved for construction or power-up.
- DPS5005 UART, register map, pinout and isolation: BLOCKED pending physical read-only qualification.
- ESP32-S3 firmware, Web/PWA, MQTT, REST/SCPI, BLE/AP provisioning, OTA: NOT IMPLEMENTED.
- Firmware artifact/release: none; no image is approved to flash.
- Physical qualification: NOT RUN; user is away from hardware.

## Rollback and next steps

The change set is isolated on the campaign branch. Revert the software batch with a normal follow-up commit; never force-update main. Next: add a browser-based E2E run in a browser-equipped environment, then continue firmware design with host-testable safety logic before any hardware driver. In parallel, complete a hardware BOM once exact revisions and ratings are documented. Defer any physical connection, flash, output enable, enclosure dimension, and final protection value until user is present and the safety gates in `docs/SAFETY.md` and `docs/TEST_PLAN.md` are satisfied.
