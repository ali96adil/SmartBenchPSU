# DPS5005 / ESP32 isolation options

## Decision status

**No connection or isolation design is approved yet.** The preferred end state is compact and tidy, but J2 pin roles, signal levels, auxiliary supply capability, DPS ground/shunt topology, host-computer ground paths and exact board revision are unconfirmed. Do not join ESP32 ground, ATX negative, DPS IN− or DPS OUT− based on continuity/voltage observations alone.

### Candidate direction

The preferred engineering candidate is one galvanically isolated, two-way UART interface module that explicitly includes isolated power on its DPS-facing side and documents 3.3 V compatible logic, enough isolated-side current, and suitable isolation/creepage ratings. Power the ESP32 on the ATX/5VSB side through a separately fused/regulation path appropriate to its exact development board. Keep signal grounds separate. This may be one compact module, but none is selected until supply budget, pin compatibility, construction and isolation are verified.

If a complete module cannot be verified, a small PCB combining a digital isolator and isolated DC/DC is the next tidy option. A bare ADuM1201 or ISO7721 plus separate converter is not a complete isolated UART solution: a two-channel data isolator does not provide isolated power. Integrated data-plus-power parts such as TI ISOW7721 may reduce component count, but isolated output power and layout/EMI requirements must meet measured demand. Do not draw isolated-side power from an unverified DPS J2 VCC pin.

The TI ISOW7721 catalog lists an integrated isolated converter with up to 0.55 W output; its listed maximum current depends on conversion voltage (for example 140 mA for 5 V to 3.3 V, or 60 mA for 3.3 V to 3.3 V). This makes it a concrete candidate to evaluate, not a selected solution: DPS-side UART current and logic rail demand are unknown, and the controller/isolator supply pins and PCB layout still need design. The ADuM1201 data sheet specifies separate-side supply pins in the 2.7–5.5 V range; that device alone transfers data and does not cross the barrier with power.

## Alternatives

| Option | Isolation/complexity | Upside | Main concerns | Status |
| --- | --- | --- | --- | --- |
| Direct ESP32 UART to DPS J2 | No barrier; one cable | Fewest parts | Can create a ground path, damage logic or bypass a low-side current shunt; pins/levels unknown | Rejected for now |
| Stock USB communications board | May isolate on exact revision; USB adds host-ground/controller concerns | Keeps factory firmware and may preserve intended interface | Inspect exact data/power barrier. USB isolator elsewhere does not guarantee all-path isolation | Investigate only if exact board is available |
| Stock Bluetooth module | No UART cable if compatible | Potentially simple | ESP32-S3 supports BLE only, not Bluetooth Classic BR/EDR. A Classic SPP module is not directly compatible; exact stock protocol unverified | Not selected |
| Ready isolated UART with isolated DC/DC | Potentially one inline board and short harness | Best fit for tidy wiring if specification is complete | Many boards isolate data only or require two supplies. Verify directions, logic voltage, isolated current, rating, creepage and default state | Preferred candidate; unselected |
| ADuM1201 / ISO7721 data-only | Two data channels; supply needed on both sides | Robust digital barrier when correctly designed | ADuM1201 unavailable locally per user; bare IC is not isolated power. ISO7721 also lacks integrated isolated power | Technical alternative |
| PC817 / H11L1 / HCPL-family optocouplers | Usually two channels for full duplex; local supply per side | Discrete fallback with device-specific output choices | PC817 CTR/edge speed and pull-ups need calculation/test; H11L1 needs correct supply/polarity; HCPL is a broad family, so an exact part's data rate/output topology/isolation must be checked. Layout/rating still matter | Fallback only |
| Custom PCB with isolated data+power | One compact board with controlled connectors | Clean assembly if verified | Requires isolation layout, creepage/clearance, thermal, EMC and production review | Future option |

## Ground, shunt and independent paths

- The DPS UART ground relationship to IN− and OUT− is unknown on this exact unit. A continuity beep or millivolt offset does not show whether it is upstream/downstream of a current shunt under load.
- **Inference to test:** if output return current is measured through a low-side shunt and a second conductor joins source/input negative to output negative around that shunt, some or all load current could bypass it. Identify the actual DPS5005 board topology and measurement points before adding any common ground.
- USB from a laptop, grounded oscilloscope, programmer, sensor cable, fan controller or PS_ON interface can create another cross-domain path even if UART TX/RX are isolated. Draw all power/ground paths.
- Keep ATX PS_ON on the ATX/ESP32 side only. If later used, it needs a defined inactive/reset state and appropriate transistor/open-drain driver; never drive the PSU control wire directly from GPIO or route it across the DPS isolation domain.
- The proposed 5VSB route is only a candidate: verify the ATX label/cable and ESP board input/transient load, then fuse/regulate as required. Never feed the ESP32 from DPS comm VCC without a documented rating and verified ground domain.
- A digital barrier is not emergency shutdown, OVP, output disconnect or proof of safe output behavior.

## Compact block diagram (concept only)

```mermaid
flowchart LR
    ATX["ATX 5VSB"] --> FUSED["Fuse/regulator TBD"]
    FUSED --> ESP["ESP32-S3 / host-side ground"]
    ESP --> BARRIER["Two-way UART + isolated power candidate"]
    BARRIER --> DPS["DPS5005 J2 / device-side ground"]
    DPS --> MODULE["Factory DPS5005 power stage"]
    MODULE --> DISCONNECT["Independent DC disconnect TBD"]
    DISCONNECT --> LOAD["Output terminals"]
```

This conceptual view does not approve ATX DC return, boost return, DPS IN−/OUT−, shield, USB, PE or protective-earth relationships. A revision-specific wiring drawing must follow inspection.

## Candidate BOM (no purchase authorization)

### Required functions

| Item/function | Class | Selection gate |
| --- | --- | --- |
| Complete isolated two-way UART interface with isolated-side power | Required if remote communication proceeds | Verify both data directions, logic levels, isolated output current, isolation rating and clearances; test exact unit at 9600 8N1 |
| ESP32 board standby supply from verified ATX-side source | Required for always-on controller concept | Measure board consumption/start peaks; confirm input range, fused branch and reset behavior |
| Independent output disconnect and OVP/thermal protection | Required before production operation | Separate safety design and controlled qualification; no software dependency |
| Rated wire, fuse, terminals, guards and enclosure | Required before assembly | Coordinate ratings to verified source, load envelope, fault current and thermal tests |

### Optional alternatives

| Candidate | Use only if |
| --- | --- |
| Factory DPS USB communications board | Exact barrier and power routing are inspected; controller USB role is compatible and cannot bridge grounds |
| PC817, H11L1 or exact HCPL part | Manufacturer datasheet, direction/polarity, current limiting, pull-up, supply and 9600-baud timing are calculated and bench-tested |
| Integrated isolator/power IC PCB | Output capability, channel direction, layout and manufacturer guidance are satisfied |
| Isolated USB service adapter | It introduces no new ground path and does not conflict with UART isolation |

No supplier inventory or Iraq price was verified; do not buy from this candidate list.

## Hardware checks when user returns

1. Photograph exact DPS5005 label, V1.4 PCB, J2 silkscreen/orientation, and factory USB/Bluetooth board if present. Record front-panel COMM/baud/address/model/firmware.
2. With power disconnected, have a qualified reviewer map J2 to IN−/OUT−, shunt, USB shield, ATX return and connector grounds. Document meter and method; do not use an unverified pinout.
3. Identify the exact interface datasheet and verify isolated power source/load. Measure each UART idle level only relative to its own local ground after wiring review.
4. Verify the barrier with external USB, oscilloscope, programmer and sensors removed. Reintroduce each cable one at a time and check whether it bridges grounds.
5. Compare displayed current to an independent measurement in a current-limited low-energy setup. Check whether an added return path bypasses the shunt; stop if topology is uncertain.
6. Read only a minimal register set using an isolated interface. Compare display/frames/instrument readings; test CRC, stale data, timeout, disconnect, restart and reconnect. Keep output/setpoint/preset/calibration writes disabled.
7. Verify PS_ON remains inactive during ESP reset, removal, bootloader and watchdog reset, using an unloaded setup before connecting it.
8. Separately qualify physical output OFF/disconnect, OVP, current limiting, thermal response, fan fault and staged-load temperature. Do not intentionally short the output.

Record setup, instrument IDs/calibration, board revision, software commit, raw data and reviewer. Software tests cannot close these gates.

## Manufacturer references

- [Analog Devices ADuM1200/ADuM1201 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/adum1200_1201.pdf)
- [Texas Instruments ISO7721 product/data-sheet page](https://www.ti.com/product/ISO7721) — catalog marks integrated isolated power as unavailable for this data isolator.
- [Texas Instruments ISOW7721 product/data-sheet page](https://www.ti.com/product/ISOW7721) — includes isolated DC/DC; confirm output-current and layout requirements in its latest data sheet.
- [Broadcom HCPL-0600](https://www.broadcom.com/products/optocouplers/industrial-plastic/digital-optocouplers/10mbd/hcpl-0600) — example of a specific logic-output optocoupler; HCPL is a family and this part is not selected for the project.
