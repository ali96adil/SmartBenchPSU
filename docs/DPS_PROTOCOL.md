# DPS5005 communications evidence and limits

## Evidence available

The project's user-reported inventory says the module is DPS5005 V1.4, `COMM ON`, address 1, 9600 baud. A previous observed J2 measurement was V=3.26 V, R=0 V, T=3.30 V; G had continuity to output negative and not input negative. These observations do **not** prove UART direction, logic levels under load, pin order, isolation, or this unit's firmware behavior. They are not a pinout.

The five-page `DPS5005 CNC Power Communication Protocol V1.2` document hosted by Laskakit identifies Modbus RTU and documents function codes 0x03 (read holding registers), 0x06 (write single register), and 0x10 (write multiple registers), 8 data bits/no parity/1 stop bit, and an inter-frame silent interval of at least 3.5 character times. Its register map and worked frames are useful enough to build a **provisional host-only reference profile**, but the Laskakit-hosted copy and the manufacturer's manual available through a reseller mirror do not prove that this exact V1.4 unit uses that revision/map. The generic simulator/API has no device register map or serial transport; the separate reference profile only builds bytes and interprets supplied frames in host tests.

The protocol document describes device requests of 1–32 registers. The existing Python helper is intentionally generic Modbus RTU and follows the broader standard function-03 limit; that generic limit must not be mistaken for the device-specific limit.

## Provisional V1.2 register map

Addresses below are the document's **hexadecimal register offsets**, not byte addresses. `R/W` means the document claims read/write access; it is not permission to write on this project branch.

| Register | Document label | Scale/unit stated in PDF | Access | Evidence status |
| --- | --- | --- | --- | --- |
| `0x0000` | U-SET | 0.01 V | R/W | Worked example writes `0x0960` for 24.00 V |
| `0x0001` | I-SET | 0.001 A | R/W | Worked example uses `0x05DC` for 1.500 A |
| `0x0002` | UOUT | 0.01 V | R | Worked readback: `0x01F4` = 5.00 V |
| `0x0003` | IOUT | Table says 0.01 A | R | Conflicts with worked readback below; scale unqualified |
| `0x0004` | POWER | 0.1 or 0.01 W | R | Ambiguous in the PDF; scale unqualified |
| `0x0005` | UIN | 0.01 V | R | Table only; not measured on this unit |
| `0x0006` | LOCK | integer 0/1 | R/W | Documented as unlocked/locked |
| `0x0007` | PROTECT | integer 0–3 | R | Document says 0 good, 1 OVP, 2 OCP, 3 OPP |
| `0x0008` | CV/CC | integer 0/1 | R | Erratum: note says both values mean CV; meaning of 1 unconfirmed |
| `0x0009` | ONOFF | integer 0/1 | R/W | Document says output closed/open; not tested here |
| `0x000A` | B_LED | integer 0–5 | R/W | Document says brightness levels |
| `0x000B` | MODEL | integer | R | Encoding not described |
| `0x000C` | VERSION (PDF typo: “VERSON”) | integer | R | Encoding not described |
| `0x0023` | Shortcut recall | integer 0–9 | R/W | Document says a group is recalled; side effects need qualification |
| `0x0050`–`0x0057` | M0 preset fields | Mixed; see below | R/W | Layout/persistence claimed; no writes approved |

For preset groups, the document claims eight fields at `0x0050 + group × 0x0010`: U-SET, I-SET, OVP, OCP, OPP, backlight, preset number, and “S-INI”. It calls M0 the power-on default group and says groups M0–M9 are available. `0x0057` is particularly unclear: it is called a power-output switch while also listed as a preset field, with a contradictory decimal-place entry. Do not write it or recall groups until startup/output semantics are verified. This claimed M0 behavior is another reason not to change stored settings remotely.

## Document errata and conflicts

- The `IOUT` table says two decimal places, but the worked frame says the displayed value is 5.000 A and returns `0x1388` (= 5000), which implies three decimal places. Treat current readback scale as unresolved until a read-only comparison against the exact unit's display.
- The CV/CC note says both 0 and 1 mean CV. It is likely a copy-editing error, but the intended value for CC cannot be promoted to fact based on this PDF alone.
- `POWER` permits either one or two decimal places without saying which model/firmware uses which scale.
- The `S-INI` row says “Power output switch” but its scale/relationship to `ONOFF` is inconsistent/unclear.
- The protocol supports 0x10 and gives an example writing voltage and current together, but that is source documentation, not a safe-operation qualification or evidence of behavior on this V1.4 module.
- The PDF's “3.5 bytes” timing example says 5 ms at 9600 baud. For 8N1/11-bit characters, 3.5 character times is about 4.01 ms; use a conservative implementation interval and verify actual response behavior rather than copying the rounded example as a device timeout.

## What this enables now

- The separate `simulator/smartbenchpsu/dps5005_protocol_simulator.py` implements a synthetic Modbus peer over the idealized software model. It handles a narrow FC03/06/16 subset and simulated timeout/disconnect/CRC/malformed faults. It is not connected to the REST/UI process or a physical transport. Its register-4 power convention and firmware/input values are deterministic fixtures, not claims about the physical device.
- The separate `simulator/smartbenchpsu/dps5005_read_client.py` provides a read-only FC03 client over a caller-injected frame exchange, with a mandatory caller-supplied timeout and bounded retries (one attempt by default). It records receive monotonic time and attempt count. Repeated values alone are not called stale because a stable load can legitimately return identical data. No serial implementation, control write, or chosen physical timeout is included.
- `firmware/components/dps5005_protocol` contains a portable C++ request builder and status-frame decoder suitable for a future ESP-IDF component build. It has no UART, GPIO, retry timer, or output/write operation. Host fixtures test its CRC and provisional register decoding; this does not validate a V1.4 board.
- `dps5005_read_client` adds a bounded, read-only FC03 polling transaction over an injected exchange callback. It requires caller-supplied timeout and attempt count, caps attempts at five, retries timeout/bad-CRC/malformed responses, and stops immediately for disconnect or model/address/function errors. It contains no UART implementation; timeout enforcement is the callback's responsibility.

- Documented function-03 read request/response and function-06/function-10 examples are now **synthetic protocol fixtures**, tested offline for CRC, byte order, function, address, byte count, and write acknowledgement behavior.
- `simulator/smartbenchpsu/reference_profile.py` carries a **separate and explicitly provisional** DPS5005 profile: 13-word status reads, model-code guard for 5005, family nominal setpoint ranges, candidate high-current-resolution scaling, and documented status enums. It only builds/decodes bytes/words supplied by caller; it has no serial port, socket, hardware command route, calibration, persistence or firmware update.
- The profile keeps the POWER word raw and calculates UOUT × IOUT separately. This is deliberate: ESPHome-DPS documents an anomalous POWER reading on a different firmware/model context, so raw POWER is not silently trusted as watts.
- Setpoint frame construction and simulated FC06/FC16 write handling exist only inside host fixtures. No production output command path or serial route exists; these bytes must not be sent to the user's supply until exact-unit, read-only validation and a separate safety review.
- Protection/status values can guide test-case names, but remain “documented values” until exact-device readback confirms them.

## References (reviewed 2026-11-29)

- [DPS5005 CNC Power Communication Protocol V1.2 (Laskakit mirror)](https://www.laskakit.cz/user/related_files/dps5005_cnc_communication__protocol_v1_2.pdf) — primary-looking protocol document; publisher/revision relationship to this exact board is not verified.
- [Ruideng DPH5005 manual/protocol copy](https://www.mrpositive.co.nz/assets/brochures/DPS5005USB.pdf) — identifies Hangzhou Ruideng Technology Co., Ltd. and includes the same protocol text; hosted by a reseller.
- [DPS5005 serial control field article (Yoctopuce)](https://www.yoctopuce.com/EN/article/driving-the-dps5005-power-supply-with-the-yoctopuce-api) — secondary practical report; notes default 9600 baud, 3.3 V serial, an alleged rear pin order, and that DPS register addresses differ from RD6006. Its pinout is not adopted for this unit.
- [RDTech DPS series protocol notes (community)](https://sigrok.org/wiki/RDTech_DPS_series)
- [OpenDPS source repository](https://github.com/kanflo/opendps) (MIT, independent replacement firmware; reference only)
- [ESPHome-DPS source repository](https://github.com/syssi/esphome-dps) (Apache-2.0; map/scaling and polling reference only; no code copied)
- [Johan Kanflo DPS5005 reverse-engineering notes](https://johan.kanflo.com/category/dps5005/) (historical hardware/firmware observations; no pinout adopted)
- [BasicPI: adding Wi-Fi to DPS5005](https://www.basicpi.org/2018/04/15/adding-wifi-to-dsp5005/) (conceptual optocoupler discussion; not a verified production schematic)
- [RidenDPS library](https://github.com/mariusgreuel/ridendps) (GPL-3.0; reference only)

## Qualification before hardware use

1. Identify the exact V1.4 board, firmware revision, COMM setting, address, baud, and connector orientation from labels/menus and verified documentation.
2. Verify the J2 connector pin roles, voltage domain and full isolation path independently. The article's 3.3 V pinout is secondary evidence and is not sufficient for wiring.
3. Capture a read-only request/response using a correctly isolated interface. Initially read only harmless documented registers; compare voltage/current/input/power/protection/CV-CC values against the display and independent instruments.
4. Establish exact scaling, response latency, supported function codes, request limits and behavior across restart/reconnect. Do not infer a timeout/retry value from the PDF's inter-frame interval.
5. Keep all output/setpoint/protection/preset writes disabled until read-only evidence is reviewed. Then design separate low-energy, bounded write qualification with the physical output OFF and independent protections present.
6. Before any nonvolatile setting, calibration, preset, or firmware change, create and verify a backup and a recovery method. No such backup/recovery path is currently qualified.

The Python Modbus helper remains generic. It creates write-frame bytes but does not send them. The separate provisional profile interprets a documented word layout in synthetic fixtures only; neither module accesses a serial port, EEPROM, calibration, or device firmware.

References (accessed 2026-11-29):

- [Ruideng DPS5005USB manual/protocol PDF mirror](https://www.mrpositive.co.nz/assets/brochures/DPS5005USB.pdf)
- [Ruideng DPH5005 manual copy](https://www.manualslib.com/manual/3037685/Ruideng-Dph5005.html)
- [RDTech DPS series protocol notes (community)](https://sigrok.org/wiki/RDTech_DPS_series)
- [OpenDPS source repository](https://github.com/kanflo/opendps) (MIT, independent replacement firmware; reference only)
- [RidenDPS library](https://github.com/mariusgreuel/ridendps) (GPL-3.0; reference only)

## Implemented

`simulator/smartbenchpsu/modbus.py` implements standard Modbus CRC-16, generic function-03/06/16 frame construction, and read/write acknowledgement checks. Register words are returned as unsigned integers without semantic labels. Tests include the standard `123456789 → 0x4B37` CRC vector, wire-byte order, and the protocol document's worked frame vectors. The builders are pure bytes helpers: there is no serial I/O, device-specific register interpretation, EEPROM access, calibration operation, or firmware update.

## Required qualification before a hardware driver

1. Photograph/identify the PCB and display firmware/version using read-only UI methods.
2. Obtain or verify the exact protocol revision and each register's units, scaling, access mode, persistence, and side effects.
3. Independently verify J2 ground, TX/RX, voltage domain, and whether the interface is isolated. Do not connect ESP32 pins based on the observed labels alone.
4. Use a suitably isolated UART adapter and current-limited setup; capture read-only frames only. Compare every value with the display and repeat across power cycles.
5. Verify CRC, response timing, address, framing, exception handling and behavior under unplug/replug.
6. Add writes only after the read-only evidence is reviewed. Keep output disabled; test set/readback bounds with a safe, low-energy setup.
7. Never access calibration or nonvolatile settings until a verified backup and recovery path exists.

The generic simulator's register addresses have intentionally not been guessed. Its generic frame builder must not be treated as a confirmed DPS5005 command set. The separate `reference_profile.py` is explicitly tied to the V1.2 document and is not imported by the simulator service or exposed over REST.

## Offline capture review

From the checkout, pass an already available request and response as two quoted
hex strings to `python3 -m simulator.smartbenchpsu.inspect_capture REQUEST_HEX RESPONSE_HEX`.
The tool performs no serial I/O and never sends a request. It accepts only the
13-word FC03 block starting at zero, checks both CRCs, address, length and model
and keeps all words. It compares IOUT at 0.001 and 0.01 A per count and POWER
at 0.1 and 0.01 W per count. Multiplying candidate volts and amps is a separate
calculation. Unknown output remains JSON null. Protection uses the entire word.

The synthetic fixture in tests/test_inspect_capture.py deliberately gives
3.18000 W by multiplication and a 3.16 W register hypothesis. Neither validates
a scale. FC03 replies omit the offset. Matching bytes cannot prove pairing,
capture timing, physical origin, exact firmware or calibration. Require original
ordered evidence and independently synchronized readings at several distinct
points before promoting any interpretation. Keep captures out of Git.
