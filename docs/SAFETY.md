# Safety manual

## Current status

This repository contains a computer-hosted simulator, a local simulator UI, generic Modbus RTU framing helpers, and an ESP32-S3 boot-only firmware scaffold with host-tested C++ safety policy. The development-only app artifact is not approved for flashing or hardware use. The repository does not contain operational power-control firmware or a qualified power-supply design. No software artifact here is approved to control a real DPS5005, ATX PSU, boost converter, or load.

The current build is **NO-GO for physical connection, energizing, flashing, battery charging, or unattended use**. Passing CI verifies software behavior only.

## Safe use today

- Run only the software simulator on a computer. Its API binds to IPv4 loopback and has no serial-port or hardware-control path.
- Keep the simulator clearly identified as simulated data. Do not use its measurements as calibration or hardware evidence.
- Do not flash this repository to an ESP32-S3 or update the DPS5005 factory firmware. The development-only app package is incomplete for recovery and is not approved to flash; no approved recovery procedure exists.
- Do not connect an ESP32, USB cable, grounded computer, sensor, or external instrument to DPS5005 communication or power terminals based on assumptions about ground or isolation.
- Keep the ATX PSU enclosure closed. This project does not authorize opening or probing mains circuitry.
- Do not use the assembly as a battery charger. Battery charging is outside the qualified scope.

## Required protections before future powered testing

These are qualification gates, not claims that the protections are present:

1. Verify exact part revisions, labels, connector ratings, conductor sizes, fuse types, and power limits from reliable evidence.
2. Review the complete source-to-output power path and derate every stage to its verified continuous and transient capability.
3. Provide an independently acting, appropriately DC-rated output disconnect and independent overvoltage/thermal protection. Firmware, UI buttons, `PS_ON`, or a converter enable input do not replace these protections.
4. Define the electrical isolation boundary for the DPS5005, ESP32, USB, sensors, and computer. Verify the exact assembled path before connecting grounded equipment.
5. Ensure reset, brownout, watchdog timeout, communication loss, and unpowered MCU states leave the physical output disabled by hardware.
6. Qualify wiring, fuse coordination, connectors, cooling, enclosure guarding, and thermal response before increasing load.
7. Record each test with hardware revision, wiring revision, instruments, operating conditions, raw measurements, result, and reviewer.

No fuse value, wire gauge, output rating, GPIO, communication pin, isolation rating, or enclosure dimension is approved by this document. Use `HARDWARE_QUALIFICATION.md` and `TEST_PLAN.md` to track evidence; do not infer a pass from a software test.

## Stop conditions

Stop and disconnect the source using a safe, known method if there is unexpected heating, smell, noise, unstable output, damaged insulation, arcing, a protection device that does not respond, unexpected voltage on communication/USB grounds, or unexplained protocol behavior. Do not bypass a fuse or protection device to continue a test. Do not intentionally short the output.

## Independent safety boundary

The C++ `safety_core` models software decisions and an output request. It cannot physically interrupt current. Any future integration must retain an independent hardware cutoff and must not allow remote control to exceed locally established limits or clear a physical fault.
