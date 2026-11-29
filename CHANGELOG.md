# Changelog

All notable project changes will be documented here. The project has not published a hardware-qualified release.

## Unreleased — software campaign

- Recorded the DPS5005 V1.2 protocol map and worked frames as provisional evidence, documented source contradictions, and kept hardware-specific serial access/write paths disabled.
- Added generic Modbus function-06/function-16 builders and acknowledgement validation; exact V1.2 example frames are covered by offline fixtures only.
- Added a safety manual, hardware evidence inventory, and a software/physical qualification test plan; repaired the README's missing local documentation links.
- Classified measured power-limit trips separately from over-current trips in the host-testable safety core.
- Preserved the first latched safety fault until explicit acknowledgement so later secondary faults do not overwrite the initiating cause.
- Made invalid, replayed/future-dated and stale measurements latch a safety fault immediately, with distinct invalid-measurement and stale-telemetry reasons.
- Added dependency-free CV/CC and resistive-load simulator with explicit output state and safety limits.
- Added generic Modbus RTU CRC and function-03/06/16 framing; no DPS5005-specific register map or hardware driver.
- Added deterministic fault injection and local JSON API bound to 127.0.0.1.
- Added bilingual, responsive simulator PWA shell with live chart, local presets, session energy/charge and CSV export.
- Added bounded simulator sequences and a two-step bilingual UI with pause/resume/stop and safe simulated output-off transitions.
- Latched simulated trips for stale, timeout, disconnect, CRC and malformed-response faults; normal output-off no longer clears a trip.
- Added Python/Node CI, source-linked product benchmark and preliminary engineering safety review.
- Hardware, embedded firmware, browser E2E and release qualification remain open.
