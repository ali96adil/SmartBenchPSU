# Preliminary hardware and power review

This is a conservative desk review of inventory notes, not a schematic, final BOM, or construction approval. Component markings/revisions, cable gauge, connector ratings and actual thermal limits have not been inspected. No physical tests were performed.

## Known inventory and uncertainty

| Part | Reported information | Qualification gap |
| --- | --- | --- |
| Gigabyte GP-P1000GM ATX PSU | 1000 W model; notes report 12 V/83.3 A and 5VSB/3 A | Verify exact label, rail/combined limits, connectors, cable gauge and condition; never open PSU |
| DPS5005 V1.4 | 50 V/5 A family model; COMM ON, 9600/address 1 reported | Verify label, firmware, input/output limits, protocol and J2 pin roles |
| SZ-BT07CCCV boost | Listing advertises 1200 W/20 A; user describes 12 V supply | Advertised headline is not a continuous rating; identify board revision, input limits, heatsink, thermal cutoff, fuses and airflow |
| HU-M28 ATX distribution | Seller claim 20 A per group; user reports a 25 A fuse on 12 V | Neither claim proves safe continuous capacity; identify copper, terminal and fuse specs |
| ESP32-S3 board | Notes report 8 MB flash/2 MB PSRAM | Verify exact board, pinout, regulator and USB/power path |
| 12 V fan | Two-wire; width about heatsink width | Verify current, airflow direction, free area and temperature behavior |

## Power budget (illustrative, not a rating)

At the reported 12 V source, `12 V × 20 A = 240 W` is an upper-bound input calculation if the HU-M28 group really permits a continuous 20 A. Output power is lower by conversion losses. At an illustrative 90% conversion efficiency, 240 W input yields 216 W output. Supplying 250 W output would require `250 W / 0.90 ≈ 278 W`, or about `23.1 A at 12 V`, before startup/transient margin. Thus the advertised 50 V × 5 A DPS envelope cannot be assumed available from this 12 V path. Actual efficiency and continuous current must be measured; no output-power figure is approved by this calculation.

The 1000 W ATX nameplate does not mean this assembly can safely deliver 1000 W. The boost converter, DPS module, distribution board, fuse, conductors, connectors and cooling are all lower-level constraints; the weakest verified limit controls.

## Provisional functional block diagram

```mermaid
flowchart LR
    AC["AC mains — enclosed ATX PSU"] --> ATX["12 V rail"]
    ATX --> F1["Input fuse / DC wiring — ratings TBD"]
    F1 --> BOOST["Boost converter — revision and rating unverified"]
    BOOST --> DPS["DPS5005 — original firmware retained"]
    DPS --> OUT["Output terminals — independent disconnect / OVP gate"]
    STBY["5VSB — separately fused buck TBD"] --> MCU["ESP32-S3 controller"]
    MCU -. "isolated interface TBD; read-only first" .-> DPS
    MCU --> FAN["Fan monitoring/control TBD"]
    ESTOP["Independent DC-rated emergency disconnect"] --> OUT
```

Dashed UART path is not approved: exact isolation and pins are unknown. The emergency disconnect and independent overvoltage protection shown are requirements, not parts already installed.

## Safety findings and design constraints

- Keep the ATX PSU enclosure intact. Do not work on mains circuitry or probe inside it.
- The inventory notes report DPS J2 ground continuity to OUT−, but not IN−. Do not connect ESP ground, USB, sensors, or a grounded computer until a complete isolation path is known. Use an appropriately rated isolated UART design; “USB isolator” alone may not isolate other paths.
- Do not power the ESP32 from DPS J2. A future standby supply may use 5VSB through a fused, regulated DC/DC stage after measured startup/continuous current and thermal suitability are known.
- `PS_ON` is an ATX control and must default inactive through hardware if implemented. Use a transistor/open-drain interface with pull-up and defined reset behavior; never drive the PSU control wire directly from a GPIO. Verify the exact harness/pin and behavior before connecting.
- Independent DC-rated disconnect must interrupt the actual output path and be rated for voltage, current and DC interruption. A UI OFF, GPIO, boost PWM inhibit or software trip does not qualify as this disconnect.
- Fuse selection must coordinate the source fault current, wire ampacity, terminal/contact ratings, fuse interrupt rating and enclosure temperature. Do not infer suitability from a fuse's printed current alone.
- OVP should be independent of the ESP32 and preferably independent of the boost control loop. Define safe trip behavior and reset procedure before enabling remote output.
- Heat, fan stall and airflow obstruction need a hardware response that cannot rely on a running ESP32. The existing boost board's thermal circuitry remains unverified.
- Do not assume output and input are isolated because the module is DC/DC. Measure/test the exact unit with suitable equipment before adding common-ground sensor or USB connections.
- Boost adjustment, battery charging and intentional short-circuit testing stay disabled/out of scope.

## Next engineering artifacts

After PCB photos, dimensions and ratings are available: produce revision-specific wire schedule, fuse coordination, power/thermal budget, a parts BOM with datasheets, and enclosure layout. Until then, all connector and component values remain TBD.
