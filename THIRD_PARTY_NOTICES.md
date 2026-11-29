# Third-party notices

The current simulator implementation uses only the Python standard library and contains no copied third-party source code.

The following projects were reviewed as references; their code is not included in SmartBenchPSU:

- [OpenDPS](https://github.com/kanflo/opendps): MIT. Reviewed for project scope and architecture context only.
- [ESPHome-DPS](https://github.com/syssi/esphome-dps): Apache-2.0. Reviewed for protocol behavior and test ideas only; no source copied.
- [RidenDPS](https://github.com/mariusgreuel/ridendps): GPL-3.0. Reviewed as a protocol/tool reference only; no code is used or linked into this project.
- [BasicPI DPS5005 Wi-Fi article](https://www.basicpi.org/2018/04/15/adding-wifi-to-dsp5005/) and the DPS5005 protocol PDF are reference material, not project assets; no diagrams or substantial text are reproduced.
- [profi-max DPS_WiFi_module](https://github.com/profi-max/DPS_WiFi_module): reviewed as a reference only. No license was identified in the repository metadata reviewed, so no code is reused.
- ESP-IDF: Espressif SDK, Apache-2.0 with component-specific license notices. No ESP-IDF components are vendored in this repository yet.

The project license is MIT and applies to original project material. It does not grant rights to third-party schematics, photos, firmware dumps, vendor manuals, product marks, or other separately copyrighted material. Before introducing any dependency or reference-derived implementation, record its exact version and license here and in the dependency manifest.
