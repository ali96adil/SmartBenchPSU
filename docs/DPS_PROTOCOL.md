# DPS5005 communications evidence and limits

## Evidence available

The project's user-reported inventory says the module is DPS5005 V1.4, `COMM ON`, address 1, 9600 baud. An observed J2 measurement was V=3.26 V, R=0 V, T=3.30 V; G had continuity to output negative and not input negative. These observations do **not** prove UART direction, logic levels under load, pin order, isolation, parity, stop bits, or the exact protocol/firmware revision. They are not a pinout.

Ruideng's DPS/DPH documentation describes a CNC communication protocol based on Modbus RTU. A searchable copy of protocol V1.2 states 8 data bits, no parity, one stop bit and functions including 03/06. A DPS5005 V1.2 PDF is also mirrored by third parties. This is useful protocol background, but it does not establish compatibility with this specific V1.4 hardware/firmware combination. The register table in circulated copies is not adopted in code.

References (accessed 2026-11-29):

- [Ruideng DPS5005USB manual/protocol PDF mirror](https://www.mrpositive.co.nz/assets/brochures/DPS5005USB.pdf)
- [Ruideng DPH5005 manual copy](https://www.manualslib.com/manual/3037685/Ruideng-Dph5005.html)
- [RDTech DPS series protocol notes (community)](https://sigrok.org/wiki/RDTech_DPS_series)
- [OpenDPS source repository](https://github.com/kanflo/opendps) (MIT, independent replacement firmware; reference only)
- [RidenDPS library](https://github.com/mariusgreuel/ridendps) (GPL-3.0; reference only)

## Implemented

`simulator/smartbenchpsu/modbus.py` implements the standard Modbus CRC-16 calculation, generic function-03 request construction, and response checks for address, function, byte count, length, exceptions and CRC. Register words are returned as unsigned integers without semantic labels. Tests include the standard `123456789 → 0x4B37` CRC vector and wire-byte order. There is no serial I/O, device-specific map, register interpretation, write request, EEPROM access, calibration operation, or firmware update.

## Required qualification before a hardware driver

1. Photograph/identify the PCB and display firmware/version using read-only UI methods.
2. Obtain or verify the exact protocol revision and each register's units, scaling, access mode, persistence, and side effects.
3. Independently verify J2 ground, TX/RX, voltage domain, and whether the interface is isolated. Do not connect ESP32 pins based on the observed labels alone.
4. Use a suitably isolated UART adapter and current-limited setup; capture read-only frames only. Compare every value with the display and repeat across power cycles.
5. Verify CRC, response timing, address, framing, exception handling and behavior under unplug/replug.
6. Add writes only after the read-only evidence is reviewed. Keep output disabled; test set/readback bounds with a safe, low-energy setup.
7. Never access calibration or nonvolatile settings until a verified backup and recovery path exists.

The simulator's register addresses have intentionally not been guessed. Its generic frame builder must not be treated as a confirmed DPS5005 command set.
