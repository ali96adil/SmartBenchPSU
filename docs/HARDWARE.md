# Hardware inventory and evidence status

This inventory records user-reported components and prior desk-review notes. It is not a verified schematic, procurement specification, or approval to energize. Marketing claims and nominal model names do not establish continuous operating limits.

| Item | Reported identity/data | Evidence still required |
| --- | --- | --- |
| AC source | Gigabyte GP-P1000GM, 1000 W ATX PSU | Exact label and rail limits, original cable/connector details, safe external DC measurements, and condition. Keep its enclosure closed. |
| Adjustable supply | Ruideng DPS5005 V1.4; family envelope reported as 50 V / 5 A | Exact board/firmware revision, manual, maximum input/output envelope, calibration state, communication map and isolation. |
| Boost stage | SZ-BT07CCCV, advertised listings include high wattage/current | Exact PCB/revision, input/output limits, continuous thermal capability, protection behavior, efficiency, and cooling. Advertised peak figures are not accepted as continuous ratings. |
| ATX distribution | HU-M28 board; a 25 A 12 V fuse was reported | Exact fuse identity, copper and terminal ratings, connector/contact ratings, and thermal derating. A fuse marking alone does not rate the board. |
| Controller | ESP32-S3 board; prior notes report 8 MB flash and 2 MB PSRAM | Exact board identity, schematic, regulator/input limits, pinout, boot/reset behavior, USB connections and power draw. |
| Cooling | Two-wire 12 V fan | Rated current, airflow direction, airflow/free-area needs, stall behavior, temperature response and mounting. |

## Known limitations of earlier observations

- Prior low-current measurements and millivolt-scale ground differences do not prove galvanic isolation or safe common grounding.
- An image of a controller/display PCB can help identify its visible layout, but it does not establish hidden trace routing, UART pins, register meanings, board revision, or isolation.
- A converter advertised as 1200 W / 20 A cannot be treated as a 1200 W continuous source without exact manufacturer data and thermal/current qualification.
- The ATX PSU's 1000 W nameplate is not the power capability of the assembled output path. The weakest verified component sets the allowable system limit.

## Provisional power reasoning

At a reported 12 V, a hypothetical 20 A path would carry 240 W input. At an illustrative 90% conversion efficiency, that would correspond to 216 W output. These are arithmetic examples only: the 20 A continuous limit and 90% efficiency are unverified assumptions, so **no operating power is approved**. The DPS5005 family maximum also cannot be presumed available from this 12 V path.

## Qualification references

- `ENGINEERING_REVIEW.md`: preliminary topology and safety constraints.
- `BOM.md`: candidate/required components, with unresolved values clearly marked.
- `ENCLOSURE_CONCEPT.md`: concept only; dimensions and ventilation remain unmeasured.
- `HARDWARE_QUALIFICATION.md`: evidence gates and test record requirements.
- `DPS_PROTOCOL.md`: protocol facts versus unknown pin/register information.
