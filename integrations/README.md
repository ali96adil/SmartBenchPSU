# SmartBenchPSU with Home Assistant

Run from the repository root on a computer with Python 3.11+ and paho-mqtt
1.6 or 2.x installed in a virtual environment. Configure Home Assistant MQTT
on the same broker. Run one bridge per mode. For a remote broker use its
certificate hostname, a trusted CA and restricted MQTT credentials supplied
via SB_MQTT_USER and SB_MQTT_PASSWORD. Never commit those values.

## Simulator exercise

Start the server, select positive simulated setpoints in its local UI and
leave the simulated output off. In another terminal run the bridge.

```sh
python -m simulator.smartbenchpsu.server
python -m integrations.home_bridge --broker broker.example.org --ca ca.pem --sim-timer
```

Use --broker 127.0.0.1 --loopback only for an isolated local broker.
Omit --sim-timer for monitoring only. The bridge publishes eight discovery
entries and non-retained state every second. An invalid source goes offline.
The example automation is disabled at startup. Change 20:00 and 900 seconds
as needed, then enable it in a test instance. Allow the bridge to publish its
discovery entries and smartbenchpsu/simulator/{telemetry,availability,result}.
Only grant timer subscription to the simulation bridge. Only trusted clients
should publish timer messages. The token limits replay, it is not a password.
Use non-retained messages. Reject retained deliveries, duplicate starts and
durations outside 1 through 14400 seconds. To stop early publish {"stop":true}
to smartbenchpsu/simulator/timer. The local server owns the deadline and must
keep running. No automation writes voltage, current or hardware.

## Development device diagnostics

```sh
python -m integrations.home_bridge --broker broker.example.org --ca ca.pem --device 192.168.1.30
```

Replace the example address with the development board's station address.
This mode only reads the locked HTTP diagnostics over a trusted private LAN.
It reports uptime, free memory, Wi-Fi restarts, boot image and settings status.
It never subscribes or sends device commands. No physical output or charging
state can be inferred. Neither mode installs a Home Assistant automation.

## Local timed API

POST /api/v1/timed-run with {"duration_ms":60000} starts a simulation
only when idle, fault-free and configured. POST /api/v1/scpi with
{"command":"OUTP:TIMED 60000"} uses the same operation. OUTP:REMAIN?
returns milliseconds. OUTP OFF stops the simulator. This is an HTTP SCPI
subset. No public TCP listener or power control is enabled.

## Battery session log (simulator only)

Save up to 12 profile labels in the browser. Li-ion and LiFePO4, series count,
capacity and reported BMS presence describe a session. They never select a
charge voltage or current, enable an output or establish that protection works.
The simulator models a resistive load. Its temperature is the simulated supply
temperature. Session Wh and Ah are output estimates, not stored battery energy
or state of charge. No physical battery or BMS is connected.

While the simulated output runs, POST /api/v1/battery/start with e.g.
{"chemistry":"Li-ion","series":3,"capacity_ah":2,"bms":"unknown"}.
GET /api/v1/battery returns the active recording and the last 20 completed
recordings in server memory. POST /api/v1/battery/stop with the active id
as {"id":1} ends observation only. Output OFF, faults, time reversal or a
sampling gap over two seconds end the recording. Server restart clears logs.

The simulator bridge exposes session_wh, session_ah and session_status on
its usual telemetry topic. Totals represent the active or last recording.
No profile identifiers are published. Invalid source data takes the bridge
offline. The locked board diagnostics mode is unchanged.

## Direct ESP32-S3 monitoring

The normal development configuration includes ESP-MQTT. No broker connection
is attempted without a station profile and a valid mqtt_v1 blob. No host
bridge is needed for the six direct diagnostic sensors. Use the simulated
bridge separately for the simulator tab. The alternate CI layout with two
OTA slots is compile-only. Never assume it matches a physical board.

Prepare secrets offline on a private computer, from the repository root.
Use a new directory outside the checkout at each step. The example domain
names must be replaced. Use a broker hostname matching its TLS certificate
and an accessible time server. Prefer a local time server for offline use.

```sh
python3 firmware/scripts/home_profile.py station ~/private-wifi
python3 firmware/scripts/mqtt_profile.py ~/private-wifi/home-private.csv ~/private-bench --broker mqtt.home.example --ntp time.home.example --ca ~/broker-ca.pem
```

The combined mqtt-private.csv contains recoverable Wi-Fi and broker secrets.
Do not upload or commit it. Keep the original Wi-Fi input for recovery.
The generator does not install the profile or encrypt flash. Installation
requires a verified layout and credential storage plan. Use a dedicated
publish-only user restricted to smartbenchpsu/diag/bench/state,
smartbenchpsu/diag/bench/availability and the six matching discovery topics
under homeassistant/sensor/sbdiag_bench_FIELD/config. No command subscriptions.
Use a unique --device value for each additional board. Restrict the broker
to trusted clients. The direct profile supports one PEM CA up to 3072 bytes.

In a new HA dashboard use home_dashboard_ar.yaml as the raw configuration.
Match the registered entity IDs if HA has renamed them or --device differs
from bench. Add ha_diagnostics_alert_ar.yaml separately as one automation
after confirming the uptime sensor. It manages a persistent notification,
never a switch. The simulator stop button requires the --sim-timer bridge.
The time automation remains a separate disabled simulator example.

GET /api/v1/preflight reports a locked output, unverified hardware checks
and the current publisher phase. publishing means QoS 1 was acknowledged
by the broker. It cannot confirm Home Assistant consumption. For exact
read-only SCPI queries use GET /api/v1/scpi?cmd=*IDN%3F or
/api/v1/scpi?cmd=SYST%3ASTAT%3F. Development readback is UNAVAILABLE.
REST diagnostics use HTTP on a trusted home LAN. Do not expose them publicly.

From the same trusted LAN, use `python3 -m integrations.bench_check 192.168.1.30`
with the exact station address. Four GET requests check development diagnostics,
lock status and SCPI identity. Exit 0 indicates consistent diagnostic responses
with MQTT acknowledgements, a factory or valid slot and loaded or default settings.
Exit 1 means inspect the reported state. Exit 2 means no recognized report.
No exit code approves energizing the output, charging or flashing.
