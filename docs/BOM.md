# Preliminary bill of materials

This is a procurement-planning list, not a final shopping list. Part numbers, current/voltage ratings and quantities remain open until exact boards, wiring and measured load envelope are established.

## Existing user-reported parts

| Item | Status | Required verification |
| --- | --- | --- |
| Gigabyte GP-P1000GM ATX supply | On hand, per user | Verify exact nameplate, output rails, included original leads and condition; do not open |
| DPS5005 V1.4 | On hand, per user | Verify revision/firmware and interface before electrical connection |
| SZ-BT07CCCV boost board | On hand, per user | Verify exact revision and its limits; seller headline rating is not accepted |
| HU-M28 ATX distribution board | On hand, per user | Verify terminal, copper, connector and fuse ratings |
| ESP32-S3 development board | On hand, per user | Verify exact board/pinout, supply path and flash/PSRAM configuration |
| 12 V two-wire fan | On hand, per user | Verify current, airflow direction and safe mounting |

## Required functions before higher-energy operation

| Function / candidate | Class | Selection status |
| --- | --- | --- |
| Dedicated input fuse and holder | Required | Voltage, DC interrupt rating, trip curve and value TBD from source/wire/connector coordination |
| Conductors and crimp terminals | Required | Gauge, insulation, temperature and ampacity TBD; choose from derated continuous current and routing |
| Independent DC-rated output disconnect | Required | Select after output voltage/current and fault interruption requirements are set |
| Independent overvoltage protection | Required | Topology, threshold, response energy and reset behavior TBD; must not depend on ESP32 |
| Independent thermal cutoff / protection | Required | Sensor location, setpoint and cutoff mechanism TBD after thermal characterization |
| Isolated DPS communications interface | Required if remote control proceeds | Interface voltage, isolation rating, supply and pinout TBD after read-only interface discovery |
| ESP32 standby DC/DC supply | Required for always-on controller concept | 5VSB current budget, regulation, fuse and thermal behavior TBD; never feed from DPS J2 |
| Complete two-way UART isolator with isolated-side power | Preferred interface candidate | Must document both data directions, logic levels, isolated-side current and isolation/creepage; no module selected or local stock confirmed. See ISOLATION_OPTIONS.md |
| Integrated isolator plus isolated DC/DC on one PCB | Alternative if no qualified module is available | A bare data isolator is insufficient. Board layout, supply budget and isolation barrier require review; no values approved |
| PC817/H11L1/HCPL-family optocoupler interface | Optional fallback | Requires two directions, local supplies, exact-part timing/polarity design and bench qualification; HCPL is a family, not a selected part |
| DS18B20 temperature sensor | Optional candidate | Confirm range, placement, wiring fault handling and calibration; one sensor is not a safety cutoff |
| INA228 plus rated shunt | Optional candidate | Choose bus voltage, shunt resistance, power dissipation, Kelvin routing and isolation after topology review |
| Isolated USB service adapter | Optional candidate | Must not create a bypass ground path around the isolated UART |
| Enclosure, fan guard and terminal covers | Required before final assembly | Dimensions and ventilation TBD from physical measurements and thermal tests |

No values in this table authorize purchasing or powering a specific wiring design. Do not rely on the seller's 20 A group claim or the reported 25 A fuse as proof of a safe continuous path.
