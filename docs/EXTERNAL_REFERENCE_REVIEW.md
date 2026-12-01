# External reference review

Reviewed 2026-11-29. This is a source and license review, not a claim that any referenced project or schematic was electrically validated against the user's DPS5005 V1.4. Links point to upstream material; pinouts and board-specific facts are not adopted as wiring instructions.

## Projects and evidence

| Source | License / status | Useful evidence | Limits and decision |
| --- | --- | --- | --- |
| [ESPHome-DPS](https://github.com/syssi/esphome-dps) | Apache-2.0; reviewed at commit 1407d12fbc6647b7315244180a17d3da0e715ced | Implements DPS-family status polling through ESPHome Modbus; covers FC03/06/16; model-specific output-current scale and protection/CV-CC enums; 5 s default polling | Software reference only. Its fixtures include other models; it reports a POWER-register anomaly in another firmware/model context. Open issues include configurable protection registers ([#16](https://github.com/syssi/esphome-dps/issues/16)), preset support ([#4](https://github.com/syssi/esphome-dps/issues/4)), start/stop voltage ([#8](https://github.com/syssi/esphome-dps/issues/8)) and other model compatibility ([#35](https://github.com/syssi/esphome-dps/issues/35)). These are questions, not verified behavior of our unit. No code copied. |
| [OpenDPS](https://github.com/kanflo/opendps) | MIT; reviewed at commit 565f776371f2a68141aa4bb2c73c7ff5e7640d2e | Reverse-engineering notes, protocol tooling, tests and a DPS3003 hardware schematic are useful examples of discovery and failure handling | Replacement firmware, not our selected DPS5005 V1.4 route. Its DPS3003 schematic is not a DPS5005 schematic. No source or drawing copied. Open issues [#198](https://github.com/kanflo/opendps/issues/198) (upgrade-frame retransmission/counter concerns) and [#223](https://github.com/kanflo/opendps/issues/223) (DPS5005 jitter reports) become test prompts, not proof of our unit behavior. |
| [Johan Kanflo DPS5005 articles](https://johan.kanflo.com/category/dps5005/) | Copyrighted articles; factual summaries only | Historical board/firmware reverse engineering and communication-board observations; connector orientation/color caution | Historical, revision-specific evidence. Do not infer our connector pinout from it. |
| [BasicPI Wi-Fi retrofit article](https://www.basicpi.org/2018/04/15/adding-wifi-to-dsp5005/) | Copyrighted article; no source-code license claimed | Concept using the stock communication interface and optocouplers | Conceptual/incomplete for production: exact revision, barrier, supply loading, values and validation are not established. Not a build guide. |
| [DPS5005 CNC Protocol V1.2 PDF](https://www.laskakit.cz/user/related_files/dps5005_cnc_communication__protocol_v1_2.pdf) | Vendor/distributor-hosted; license/provenance unclear | Modbus RTU, 9600 8N1 as user-reported setting, function/register examples | Errata/ambiguous scales are recorded in DPS_PROTOCOL.md. Exact V1.4 match is unverified. No PDF pages or vendor schematics reproduced. |
| [DPS Wi-Fi module](https://github.com/profi-max/DPS_WiFi_module) | No SPDX/license file found in metadata reviewed | Another retrofit concept | No code reuse; license and hardware compatibility unresolved. |
| [SimpleDPS](https://github.com/multigcs/SimpleDPS) | GPL-3.0 | PC-side programmable-supply control feature reference | No GPL code copied or included as a dependency. |
| [RidenDPS](https://github.com/mariusgreuel/ridendps) | GPL-3.0 | Independent RD family command/API reference | Different instrument family/license. No code copied. |

## Architecture comparison

| Concern | ESPHome-DPS | OpenDPS | SmartBenchPSU decision |
| --- | --- | --- | --- |
| Device software | Retains manufacturer device firmware and polls its interface | Replaces device firmware/bootloader path for supported units | Retain DPS5005 V1.4 factory firmware; only revisit after verified backup/recovery if a requirement cannot otherwise be met |
| Host integration | ESPHome entities and Modbus component | OpenDPS protocol/firmware tooling | Build a separate host-testable reference decoder first; no ESP32 transport until pinout/isolation are verified |
| Telemetry | Periodic Modbus register reads | Firmware-specific telemetry | Preserve raw words, model/version and freshness; do not trust ambiguous POWER scaling |
| Commands | Modbus writes supported | Firmware-specific behavior | No live device command path; output stays OFF after restart and remote control is not implemented |
| Safety | Depends on original device protections and system integration | Depends on replacement firmware and hardware | Independent physical limits/cutoff remain mandatory; software/CI cannot substitute |

## License and reuse record

- SmartBenchPSU remains MIT; this does not relicense manuals, articles, firmware, diagrams or photos.
- Only factual findings and public interface behavior were used. No third-party source, PDF pages, schematic artwork or firmware binary was copied.
- Apache-2.0 and MIT sources would require preservation of notices/license terms if code were copied later. GPL-3.0 sources are not dependencies; incorporation requires separate compatibility review.
- Recheck license files at the exact upstream commit before adapting code. If that changes, record source commit/files/notices in THIRD_PARTY_NOTICES.md.

## Tests adopted from the review

Host profile tests cover a 13-register request, CRC-validated synthetic response, unsupported model rejection, unknown enum handling, candidate scaling separation, range/precision rejection and frame construction without transport. Existing Modbus tests cover CRC, address/function/length/exception validation and write acknowledgements. These exercise our code, not the physical device.
