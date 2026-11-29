# SmartBenchPSU autonomous handoff

Updated: 2026-11-29 (Asia/Baghdad)

## Verified repository state

- Repository: `ali96adil/SmartBenchPSU`, public; authenticated GitHub connection reports admin/push access.
- `main` HEAD verified as `463029f0f547efe6287c51946de8b4212de8d960`, matching the supplied initial commit.
- Main tree contained eight files: `AGENTS.md`, `README.md`, and six `docs/*.md` files. There was no implementation or CI at that point.
- Development branch created: `codex/smartbenchpsu-autonomous-campaign` from the verified main commit.
- Latest tested code head: `8ca882ab08bb563e21e0341fcf8bb9305f220785`; latest reviewed branch head before this handoff refresh: `fc93eff69b66ca709947d76e8b9b19dac935b233`. PR #1 remains open and Draft; subsequent documentation changes do not alter runtime behavior.
- Execution environment came up empty rather than as a checkout. Local implementation is being built and tested in an isolated working directory; GitHub API is the available source-control route.

## Decisions

- Keep DPS5005 factory firmware. Protocol sources describe a Modbus RTU family protocol, but no register map or J2 pinout is accepted until V1.4 read-only measurements verify them.
- Prefer ESP-IDF as the future ESP32-S3 firmware baseline because the chip vendor documents provisioning, secure OTA and rollback. Pin the SDK release only when firmware/toolchain configuration begins.
- Start with an offline Python simulator and generic RTU framing. It performs no serial I/O and embeds no device addresses/register meanings.
- Keep physical output OFF after restart and reconnect; require an explicit subsequent enable command.
- Do not publish third-party schematics/screenshots or copy reference code. OpenDPS (MIT) and RidenDPS (GPL-3.0) are reference-only.

## Work completed in this batch

- Refined the host-testable safety core to report over-power separately from over-current, preserve the initiating fault until explicit acknowledgement, and immediately latch invalid/replayed/future-dated or stale telemetry. Regression coverage exercises trip reasons, output-off request, first-fault retention, and acknowledgement gates. This is software policy only and does not establish physical ratings or cutoff behavior.
- Added the missing Safety Manual, Hardware Inventory, and Test Plan documents; repaired README links and verified every local Markdown link resolves. Hardware values remain explicitly provisional/unqualified.
- Reviewed the user-supplied DPS5005 protocol V1.2 PDF. Recorded function codes 03/06/10, 8N1, inter-frame timing guidance, provisional register map and worked examples; explicitly tracked IOUT/CV-CC/POWER/S-INI errata. No serial driver or write path was enabled.
- Added generic Modbus function-06 and function-16 request builders plus strict write-acknowledgement validation. Added regression vectors matching the protocol's read, 24.00 V single-write, and 24.00 V/1.500 A multiple-write examples. These only build/test bytes offline and cannot access the device.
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
- Added a bounded simulator-only sequence runner and a two-step bilingual UI: monotonic timing, explicit pause/resume/stop, limit checking, one-hour total cap, and output OFF on completion/stop/fault. Fault latches now survive ordinary OFF commands until an explicit simulated fault clear. Host/API/browser checks were expanded for these behaviors; this does not qualify real-time timing or hardware shutdown.
- GitHub CI caught that the first sequence API commit omitted the server route file; the route integration was added in a follow-up, and the corrected head now passes both workflows.

## Test evidence

- `python3 -m compileall -q simulator tests`: PASS.
- `python3 -m unittest discover -s tests -v`: PASS, 33 tests (generic Modbus frame vectors/validation, simulator state/faults/sequences, SCPI and Home Assistant payload generation, local API and static assets).
- C++17 `safety_core` compiled with `-Wall -Wextra -Werror -pedantic`; 9 top-level deterministic host test scenarios: PASS, including distinct over-current/over-power classification, first-fault retention, and immediate invalid/stale measurement trips.
- GitHub issue/workflow YAML parses successfully; documentation whitespace check passes.
- `node --check web/app.js`: PASS; manifest parses as JSON; static UI assets have no external network dependency.
- Local Markdown-link audit: PASS; all relative links in the README and documentation resolve.
- GitHub Software CI run `46279708111` and Chromium E2E run `46279708099` on reviewed head `fc93eff`: PASS. E2E covers sequence completion/output OFF, desktop/mobile layout, CV controls, CSV, Arabic RTL, theme, and offline shell.
- These results cover software simulation only; no embedded firmware build or physical test has run. The local `/usr/bin/chromium` wrapper still targets a missing binary, so browser verification is provided by GitHub Actions.

## Qualification status

- Software simulator, generic framing, loopback JSON API, local PWA shell and bounded sequence UI: implemented; local checks, Software CI on the latest code head, and Chromium E2E on the latest UI-bearing code head pass.
- Hardware wiring/protection/thermal design: desk review only; not approved for construction or power-up.
- DPS5005 UART, register map, pinout and isolation: BLOCKED pending physical read-only qualification.
- ESP32-S3 device firmware and on-device Web/PWA, MQTT, REST/SCPI, BLE/AP provisioning, OTA: NOT IMPLEMENTED. The existing Web/PWA and REST/SCPI APIs are simulator-only.
- Firmware artifact/release: none; no image is approved to flash.
- Physical qualification: NOT RUN; user is away from hardware.

## Rollback and next steps

The change set is isolated on the campaign branch. Revert the software batch with a normal follow-up commit; never force-update main. Next: require the updated GitHub browser E2E run and continue with host-testable embedded architecture only where it can be verified without target hardware. Complete the proposed BOM only after component identities and ratings have evidence. Defer any physical connection, flash, output enable, enclosure dimension, and final protection value until the user is present and the safety gates in `docs/SAFETY.md` and `docs/TEST_PLAN.md` are satisfied.
