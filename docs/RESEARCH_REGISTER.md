# Research register

Research source links were checked on 2026-11-29. Product capabilities can vary by revision, option and market; consult the exact model's current manual before design or purchase.

| Area | Primary/source material | Finding used in this design | Confidence / limit |
| --- | --- | --- | --- |
| FNIRSI DPS-150 | [FNIRSI product page](https://www.fnirsi.com/products/dps-150); [manual downloads](https://www.fnirsi.com/pages/manuals-firmwares?category=power-performance) | Relevant compact 30 V / 5 A / 150 W category benchmark | Vendor source; exact options/software details need current manual review |
| ESPHome-DPS | [upstream project](https://github.com/syssi/esphome-dps), Apache-2.0; reviewed commit 1407d12fbc6647b7315244180a17d3da0e715ced | Model-aware polling/register examples and test ideas | Reference only; no code copied. Its model/firmware reports do not establish exact unit behavior |
| OpenDPS | [upstream repository](https://github.com/kanflo/opendps), MIT; reviewed commit 565f776371f2a68141aa4bb2c73c7ff5e7640d2e | Replacement firmware, tests and reverse-engineering workflow | Reference only; no code/schematics copied; stock firmware retained. DPS3003 schematic is not treated as DPS5005 |
| DPS retrofit concepts | [BasicPI Wi-Fi article](https://www.basicpi.org/2018/04/15/adding-wifi-to-dsp5005/); [profi-max module](https://github.com/profi-max/DPS_WiFi_module) | Useful integration concepts | Neither establishes revision-specific safe production design; latter license not found in repository metadata |
| Bluetooth | [Espressif ESP32-S3 BLE overview](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/ble/overview.html) | ESP32-S3 supports BLE only; no Bluetooth Classic BR/EDR | Stock DPS BT module protocol must be identified; do not assume SPP works with ESP32-S3 |
| Digital isolation | [Analog Devices ADuM1201 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/adum1200_1201.pdf); [TI ISO7721](https://www.ti.com/product/ISO7721); [TI ISOW7721](https://www.ti.com/product/ISOW7721) | Data-only isolators need side supplies; integrated isolated-power family may reduce component count | Exact current budget, channel direction, isolation rating, layout and local availability must be verified before selection |
| Riden RD6006 / RD6012 | [Riden family manual downloads](https://www.dcpowerlab.com/downloads/); [manual copy indexed for RD models](https://www.manualslib.com/manual/1664394/riden-rd6006.html) | Family and firmware revision differences must be tracked; not a direct firmware target | Download portal is a reseller mirror; not used as authoritative protocol evidence |
| DPS5005 | [DPS5005 CNC Communication Protocol V1.2](https://www.laskakit.cz/user/related_files/dps5005_cnc_communication__protocol_v1_2.pdf); [manufacturer manual/protocol rehost](https://www.mrpositive.co.nz/assets/brochures/DPS5005USB.pdf); [practical serial-control report](https://www.yoctopuce.com/EN/article/driving-the-dps5005-power-supply-with-the-yoctopuce-api) | Modbus RTU, FC03/06/10, 8N1, provisional register map and worked frames; document conflicts: IOUT scale, CV/CC value, POWER scale, S-INI semantics | Exact V1.4 match, register behavior/scales, J2 pins/isolation, timeout/retry, persistence and writes remain unqualified; no hardware map enabled |
| OpenDPS | [upstream repository](https://github.com/kanflo/opendps) | Replacement firmware exists and is MIT-licensed | Reference only; replacement is explicitly not selected |
| Korad | [KA series manufacturer page](https://www.koradtechnology.com/product/83.html) | Programmable `P` models list USB/RS-232 interfaces; suffix matters | Manufacturer product page; command set not benchmarked in this batch |
| Siglent | [SPD3303X/E manufacturer page](https://www.siglent.com/int/products-overview/spd3303x-x-e/) | Three outputs, remote programming and model-specific output configurations | Manufacturer page; details vary between X and X-E |
| Rigol | [DP800 official quick guide PDF](https://supportint.rigol.com/Public/Uploads/uploadfile/files/20210330/20210330094309_6062822d58d13.pdf) | DP800 models cover several channel configurations and remote interfaces | Vendor quick guide; SCPI command details deferred |
| Keysight | [E36300 user guide](https://www.keysight.com/pl/en/assets/9018-04576/user-manuals/9018-04576.pdf) | Product family documents SCPI, interface and logging/sequence differences by model | Manufacturer guide; only used as a feature benchmark |
| ESP32-S3 OTA | [ESP-IDF stable OTA guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/ota.html) | OTA rollback is a supported pattern but requires application health confirmation and correct partition setup | Official documentation; no firmware implementation yet |
| ESP32-S3 provisioning | [ESP-IDF v5.5.6 provisioning guide](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32s3/api-reference/provisioning/wifi_provisioning.html) | BLE/SoftAP provisioning patterns exist; provisioning security must be configured | Official documentation; major SDK API changes need version pinning |
| Home Assistant | [MQTT integration/discovery docs](https://www.home-assistant.io/integrations/mqtt/) | Discovery is viable; start with availability/telemetry and keep remote controls opt-in | Official docs; integration not implemented |
| Modbus RTU | DPS5005 protocol/manual reference above | Frame CRC and generic read request implemented in simulator | Protocol map, timings, device revision and wiring are still unverified |

## License review

- OpenDPS identifies MIT licensing. No source is copied.
- ESPHome-DPS identifies Apache-2.0 licensing. No source is copied.
- BasicPI article and vendor protocol PDF are treated as copyrighted/reference material; no diagrams or substantial text are reproduced.
- profi-max/DPS_WiFi_module had no license declared in metadata reviewed, so no code is reused.
- RidenDPS identifies GPL-3.0. No source is copied, vendored, or linked. If that code is ever incorporated, the distribution and source obligations need a separate review.
- Current simulator uses Python standard library only. No external runtime or test dependency is required.
- ESP-IDF is a future toolchain dependency; review its release and each chosen component's license when firmware work begins.
- Original project files are licensed under the repository's MIT license; this does not transfer rights to vendor manuals or schematics.

See [external reference review](EXTERNAL_REFERENCE_REVIEW.md), [isolation options](ISOLATION_OPTIONS.md), and [decision log](ENGINEERING_DECISIONS.md) for architecture, options and evidence boundaries.
