# ESP32-S3 bring-up evidence — 2026-12-15

## Read-only device inspection

- ROM identified an ESP32-S3 revision 0.2 over USB Serial/JTAG. The carrier
  manufacturer and exact board model remain unconfirmed.
- Flash ID 684017, 8 MB, quad interface, 3.3 V. eFuse reports 2 MB embedded
  AP_3v3 PSRAM. Quad PSRAM initialization is a candidate until a boot confirms it.
- Secure Boot and flash encryption are disabled. Download mode is enabled.
  eFuses were read only.
- The original image is an ESP-IDF `bridge` build. Its partition table at
  0x8000 has NVS, PHY and a 1 MB factory app at 0x10000. Replacing it may
  remove bridge functionality until the original image is restored.
- Two complete 8 MB reads matched byte for byte and by SHA256. The dumps,
  hashes, eFuse report and recovery plan are stored privately outside Git.
  The physical restore procedure has not been exercised.

## Local builds

ESP-IDF v5.5.6 was used on macOS for the default application, the 8 MB bench
diagnostics variant and the separate first-boot probe in `firmware/bringup`.
The probe uses USB Serial/JTAG, a 5-second task watchdog, DIO flash at 80 MHz,
and a 3 MB factory partition. It contains no power control or network service.
The bench application uses a 3 MB factory slot with NVS and optional private
network profiles. Neither layout supports OTA. The default application remains
development-only; its 1 MB app slot has about 9% free.

The first-boot package is created locally with `firmware/bringup/package.py`.
It contains bootloader at 0x0, partition table at 0x8000 and app at 0x10000,
plus hashes and a manifest marked `flash_approved: false`. Build files are not
committed. Preparation involved no programming, erase, eFuse change, charging
or Home Assistant deployment.

## Verification and remaining gates

105 Python tests and host tests for station trials, MQTT, diagnostics, home
adapter, bench monitor, OTA and signatures passed. Firmware configuration,
embedded dashboard assets and action pins were checked. The macOS host tests
used Clang with the unused private field warning suppressed for the disabled
OTA adapter. The shell tests were adjusted for macOS Bash and Homebrew OpenSSL.

The first probe checks boot diagnostics only. Wi-Fi, broker/TLS, discovery,
dashboard, REST/SCPI, persistence and OTA require separate authorized device
runs. Independent cutoff and reverse-current protection remain unverified;
keep all power stages disconnected.

## First authorized boot

The approved probe was programmed with the three files listed above. The tool
verified each written hash. No full-chip erase or eFuse operation was performed.
After a watchdog reset to exit download mode, a normal SPI boot was captured:
ESP-IDF v5.5.6 loaded the factory app, detected 2 MB PSRAM at 40 MHz, passed
the SPI SRAM memory test and reported 8 MB flash. A subsequent 15-second
capture showed increasing uptime and stable free heap (2,481,799 bytes), with
no observed panic or watchdog error. This is a short observation, not a
long-duration or forced watchdog qualification.

The probe has no network service. Wi-Fi, MQTT, discovery, dashboard,
REST/SCPI, persistence and OTA have not been exercised on this device.
The original full-flash backups and boot logs remain private outside Git.

## Next Wi-Fi diagnostics build

The 8 MB Wi-Fi diagnostics variant compiled locally with ESP-IDF v5.5.6.
The application is 0xc8590 bytes, leaving 74% of its 3 MB slot free. MQTT is
disabled. The NVS partition is at 0x400000 so the original bridge NVS at
0x9000 remains outside the new partition table. Dashboard assets and watchdog
configuration were checked. No Wi-Fi credentials were provisioned and this
variant was not programmed. Joining a network requires a private station
profile and separate approval for both the firmware and NVS writes. Review
credential storage before use: flash encryption is disabled on this chip.

## Authorized Wi-Fi firmware boot

The three Wi-Fi variant files were programmed and their hashes verified. The
board booted with 2 MB PSRAM and the task watchdog enabled. The runtime reported
`profile_unavailable`, as expected without a private station profile. No NVS
credentials were written and no network connection was established. MQTT and
physical output control remain disabled. The original backup is retained.

Private station provisioning requires the user to enter and confirm the
credential locally. The new NVS partition is unencrypted; use a test network
and review its exposure before provisioning. Never commit credentials.

## Station connection observed

After local provisioning, the board logged `station_start` and `station_http`
and received a DHCP address. The Mac was on a different subnet, so HTTP access
from the Mac could not be verified. Connect the Mac to the same LAN to check
the read-only dashboard and REST endpoints. MQTT remains disabled.

## Local MQTT loopback verification

On macOS the isolated Mosquitto loopback suite passed: QoS 1, discovery,
availability, retained will, packet replay and timer behavior. This is host
simulation evidence; the connected board still runs the Wi-Fi diagnostics
image with MQTT disabled. No live Home Assistant instance was modified.
The host test now uses the active Python interpreter from PATH on macOS.

## Read-only LAN verification after user reset

The Mac and board were on the same LAN. The diagnostics page, CSS, JS,
status, preflight and two read-only SCPI queries returned HTTP 200.
Status reported station mode, zero station restarts, increasing uptime
(202 to 212 seconds), and 2,353,287 bytes free heap. Control remained
locked; physical output and independent protection status were unknown.
MQTT was disabled in this image. No power or configuration commands were sent.

## MQTT diagnostics candidate

An 8 MB Wi-Fi plus direct MQTT build completed with ESP-IDF v5.5.6.
The app is 0xe78f0 bytes, with 70% of its 0x300000 slot free. Add
`SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.bench-diagnostics;sdkconfig.wifi-diagnostics;sdkconfig.mqtt-diagnostics`
to a clean build with a separate SDKCONFIG. The candidate has not been flashed.

Home Assistant already has an MQTT integration. The LAN TLS listener served
an expired certificate during the read-only check; the client requires a valid
certificate, trusted CA, broker identity and private credentials. No settings
were changed. Renew the listener certificate before provisioning and verify
the hostname resolves to the intended broker. No plaintext fallback is enabled.

## Local CA and separate MQTT storage

An offline LAN deployment can use a private CA and a server certificate with
the broker IP as a subject alternative name. Keep the CA private key off the
board and broker. Configure Mosquitto with the server certificate and its key;
the board receives only the CA certificate. Existing TLS clients must trust
the new CA if the broker certificate changes. Use a dedicated MQTT login.

The separate `mqttnvs` partition at 0x406000 preserves Wi-Fi NVS at
0x400000. Generate its private CSV with `scripts/mqtt_partition_profile.py`
and the ESP-IDF NVS generator. The partition is unencrypted; protect physical
access to the board. The client needs reachable NTP to verify TLS time.
The MQTT build enables `CONFIG_MBEDTLS_HAVE_TIME_DATE`; compilation fails if
date validation is disabled. The local build with this setting is 0xe7d20 bytes.

## MQTT settings on the local diagnostics page

The MQTT diagnostics variant exposes a collapsed settings form on the device's
numeric LAN address. It accepts the broker, port, time server, device ID and
dedicated MQTT credentials. The password is never returned by the API. Saving
restarts the MQTT client without restarting Wi-Fi. A first setup needs a PEM
CA file unless the separate NVS partition already contains the public
`mqtt_ca` blob; subsequent saves reuse the stored CA when no file is selected.
The existing Wi-Fi partition is not changed.

The page uses HTTP on the LAN: credentials are unencrypted in transit and in
NVS, and any LAN client that can reach the device can change these settings.
Use a dedicated, limited MQTT account and a trusted network. The POST handler
requires a same-origin JSON request to a numeric private address. Broker TLS
certificate and date verification remain enabled. No output control is added.

## MQTT simulation controls

The MQTT simulation option publishes Home Assistant number entities for
simulated voltage and current and a simulated output switch. They use
`smartbenchpsu/simulation/<id>/command/{voltage,current,output}` and a separate
state topic. Setpoints are bounded and saved in NVS; output is never saved and
returns to OFF on disconnect or restart. Retained commands received on
subscription are ignored. The simulation has no connection to any GPIO, UART,
power driver or physical output. The existing diagnostic entities remain
separate. Home Assistant discovers the entities when the device reconnects.

## Simulation telemetry and fault history

The ESP32 MQTT simulation models an ideal 5 ohm load in software. Setpoints
are independent of the reported simulated measurements: voltage is the lesser
of the voltage setpoint and current setpoint times 5 ohms; current is voltage
divided by 5 ohms. The mode is OFF, CV, CC or FAULT. These values are not
physical measurements or hardware ratings.

The simulation trip button latches a fault and turns simulated output off.
Reset acknowledges the simulation fault and never turns output on. The last
12 trip/reset events and total trip count are stored in MQTT NVS; timestamps
are zero if the clock was not synchronized. Storage errors keep simulation
output off. The fault sensor exposes the history as a JSON attribute.
The Arabic dashboard is in integrations/home_dashboard_live_ar.yaml and the
optional Home Assistant notification automation is in
integrations/ha_simulation_fault_alert_ar.yaml. No command reaches a power driver.
