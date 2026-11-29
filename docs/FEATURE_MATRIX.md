# Programmable supply feature benchmark

This is a decision matrix, not a substitute for model-specific manuals or laboratory comparison. Product ranges, revisions, options and prices vary; verify the exact model before purchase. Scores: **Value** and **risk** are Low/Medium/High; **effort** is rough software effort; hardware-dependent means the feature requires measurement or qualification before use.

| Family / candidate | Relevant capability (manufacturer/source evidence) | Value here | Implementation | Effort | Risk / decision |
| --- | --- | --- | --- | --- | --- |
| FNIRSI DPS-150 | Compact 0–30 V, 0–5 A, 150 W class; vendor provides product and software/manual pages | Medium | Benchmark interaction and workflows only | Low | Low; not owned/assumed available; do not copy firmware or private protocol |
| Riden RD6006 / RD6012 family | Programmable buck modules; family models differ in voltage/current, interface and firmware revisions | Medium | Compare user workflows and remote-control behavior | Medium | Medium; protocol/version differences; no replacement target in this build |
| DPS5005 original firmware | Front-panel CV/CC and communication interface; exact V1.4 behavior must be verified | High | Preserve; add host-side controller only after read-only protocol qualification | Medium | High until pinout, map and isolation are verified |
| OpenDPS | Open replacement firmware, MIT-licensed repository | Low for current milestone | Read architecture and tests; do not port source into firmware | High | High; replacement risks calibration, recovery and hardware compatibility |
| Korad KA-P | Programmable models expose USB/RS-232 per manufacturer product information | Medium | Benchmark SCPI/remote instrument conventions | Low | Low for comparison; interfaces vary by suffix |
| Siglent SPD3303X/E | Three outputs, series/parallel modes, remote programming, specified measurements, SCPI/PC software | Medium | Benchmark safety controls, output grouping and acquisition | Low | Low for comparison; materially different product class |
| Rigol DP800 | Multi-channel linear supply; vendor quick guide lists USB/LAN/serial/GPIB options and remote control on supported models | Medium | Benchmark command/state model | Low | Low for comparison; options differ by model |
| Keysight E36300 | Multi-output supply; USB/LAN options, SCPI, list/sequence and logging features vary by model | Medium | Benchmark sequencing, logging and instrument conventions | Low | Low for comparison; higher-cost benchmark, not design target |
| ESP-IDF + ESP32-S3 | Vendor SDK supports Wi-Fi/BLE provisioning, HTTPS OTA and rollback; component APIs evolve by major version | High | Preferred firmware foundation after toolchain and board identity are fixed | High | Medium; pin one supported release and test config/rollback |
| ESPHome / Home Assistant MQTT | Discovery and telemetry integration can reduce setup; control commands need explicit opt-in | Medium | Publish availability/telemetry first; control disabled by default | Medium | Medium; network loss must never auto-enable output |
| REST / SCPI subset | REST fits browser controller; SCPI supports test automation vocabulary | High | REST for local UI; limited SCPI over authenticated service only after authorization design | Medium | Medium; never expose unauthenticated controls |
| Modbus RTU | Generic framing is simple and CRC is testable; actual DPS5005 V1.4 map is unverified | High | Generic CRC only exists in simulator today | Medium | High until exact device evidence; no physical writes |

## Decision summary

- Prioritize safe local control, explicit OFF on boot/reconnect, readback, fault history and responsive UI over duplicating features already present in the DPS5005.
- Treat output limiting as layered: software bounds, the DPS's own qualified behavior and independent hardware protection. Software is not a substitute for hardware cut-off.
- Use Home Assistant telemetry/discovery before enabling commands. If commands are later added, require authentication, bounded setpoints, local fault checks, and explicit opt-in.
- Exclude battery charging and electronic-load functions from this project release.
- Preserve the original DPS firmware. Do not implement protocol writes until protocol and isolation gates pass.

## References

- [FNIRSI DPS-150 manufacturer page](https://www.fnirsi.com/products/dps-150)
- [FNIRSI manuals and firmware downloads](https://www.fnirsi.com/pages/manuals-firmwares?category=power-performance)
- [Korad KA series manufacturer information](https://www.koradtechnology.com/product/83.html)
- [Siglent SPD3303X/X-E manufacturer page](https://www.siglent.com/int/products-overview/spd3303x-x-e/)
- [Rigol DP800 quick guide](https://supportint.rigol.com/Public/Uploads/uploadfile/files/20210330/20210330094309_6062822d58d13.pdf)
- [Keysight E36300 user guide](https://www.keysight.com/pl/en/assets/9018-04576/user-manuals/9018-04576.pdf)
- [ESP-IDF ESP32-S3 OTA guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/ota.html)
- [ESP-IDF Wi-Fi provisioning guide](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32s3/api-reference/provisioning/wifi_provisioning.html)
- [Home Assistant MQTT integration](https://www.home-assistant.io/integrations/mqtt/)
- [OpenDPS LICENSE](https://github.com/kanflo/opendps/blob/master/LICENSE) (MIT)
- [RidenDPS LICENSE](https://github.com/mariusgreuel/ridendps/blob/master/LICENSE) (GPL-3.0)

Third-party code is not incorporated. The licensed projects are cited only as references; protocol descriptions still need validation against the user's exact unit.
