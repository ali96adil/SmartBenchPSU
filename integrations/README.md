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
