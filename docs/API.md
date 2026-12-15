# Simulator JSON API

This API belongs only to the software simulator. It binds to `127.0.0.1`, never opens UART or hardware devices, and is not the future ESP32 API contract. Every response includes `simulation_only: true`; `/api/v1/health` also returns `hardware_access: false`. Do not use it to infer physical supply behavior.

The server also serves a responsive English/Arabic simulator PWA at `/`. CSS, JavaScript, manifest and service worker are local files. The service worker caches the app shell only; API responses are never cached. Presets/theme/language use browser local storage. Live readings, chart history, CSV data, Wh/Ah and the session log are in-memory/session data and reset when the page is restarted.

## Start

```sh
python3 -m simulator.smartbenchpsu.server --port 8765
```

The server is IPv4 loopback-only. It has no authentication because it is local-only and simulator-only; do not modify it to bind to a LAN address. It accepts JSON bodies up to 4096 bytes and has no CORS policy.

## Routes

| Method and route | Purpose |
| --- | --- |
| `GET /api/v1/health` | Explicitly reports simulator-only service and no hardware access |
| `GET /api/v1/config` | Returns simulator setpoints and configured bounds |
| `GET /api/v1/telemetry` | Advances/returns one simulation sample |
| `POST /api/v1/setpoints` | Body: `{"voltage_v": 5, "current_a": 1}`; rejects bounds and power violations |
| `POST /api/v1/output` | Use `{"enabled":true,"auto_off_ms":600000}` or `{"enabled":false}`. Omitting the timer permits untimed manual operation. |
| `POST /api/v1/load` | Body: `{"resistance_ohm": 10}` |
| `POST /api/v1/fault` | Simulator-only fault injection; `{"fault":"none"}` clears a simulated fault and leaves output OFF |
| `POST /api/v1/scpi` | Body: `{"command":"MEAS:VOLT?"}`; one-line SCPI-like simulator subset over JSON, not raw SCPI transport |
| `GET /api/v1/home-assistant/discovery` | Returns telemetry-only discovery topic/payload descriptions; does not connect or publish to a broker |
| `GET /api/v1/sequence` | Advance and return bounded simulator sequence status |
| `POST /api/v1/sequence/start` | Body: `{"steps":[{"voltage_v":5,"current_a":1,"duration_ms":1000}]}`; 1–128 steps, one hour maximum total duration, simulator safety bounds apply |
| `POST /api/v1/sequence/pause` | Pause the active sequence and turn simulated output OFF |
| `POST /api/v1/sequence/resume` | Resume explicitly from the paused step; a latched fault prevents resume |
| `POST /api/v1/sequence/stop` | Stop and turn simulated output OFF |

Errors use HTTP 400 for invalid input, 404 for unknown routes, 409 for an invalid state transition, and 503 for simulated communication failure.

Current implementation is intentionally for local simulation and test automation, not production device authentication, authorization, network transport, CSRF protection, or a real DPS5005 driver. The simulated SCPI subset supports `*IDN?`, `*RST`, `VOLT`/`CURR` set/query, `OUTP ON|OFF|?`, and `MEAS:VOLT?|CURR?|POW?`. It rejects compound commands and does not imply device command compatibility. Home Assistant output only describes discovery payloads; there is no MQTT broker connection or publish implementation.

The sequence API and two-step UI are simulator-only. The engine accepts at most 128 steps and one hour total, validates every setpoint against simulator voltage/current/power bounds, uses monotonic milliseconds, and leaves output OFF on pause, stop, completion, or detected fault. Timing, output transitions and values are software model behavior; they do not validate DPS5005 ramp performance, current limiting, real-time timing, or hardware cutoff.

Timeout, disconnect, CRC, malformed-response, stale-data, and simulated protection faults latch the simulated output as `TRIPPED`. An ordinary output OFF command does not clear a latched trip; the explicit simulator fault-clear action resets it to OFF. This state policy does not imply the physical DPS5005 can be remotely interrupted.

## Firmware session admission (offline)

A serialized owner calls SessionGate::open only after a trusted authenticator
binds a fresh server generation to a secure, per-device channel. Supply a finite
absolute expiry and owner time in monotonic milliseconds. Keep one gate across
renewals and revoke on logout, disconnect or loss of trust. Discard queued work
and channel keys on reset. Never accept session facts or time from request JSON.

Use evaluate_session_request for REST and authorize_line for SCPI. Both consume
one strictly increasing, nonzero request sequence per accepted request on the
same gate. Authenticate the generation, sequence and full request together.
Recheck allow_event before each SSE delivery and close the stream on failure.
Only AllowReadOnly permits data delivery. RouteThroughDeviceRuntime expresses
eligibility for a later safety decision. No command is executed here. Standalone
parser and route helpers do not establish a session.

These tests inject verified facts. Cryptographic binding, boot-unique credentials,
key storage, scope assignment, TLS, service startup and on-device tests remain
open under SEC-01. Session expiry alone cannot stop physical current.

## Firmware MQTT publication preparation (offline)

Only pass trusted, validated readback in mV, mA and mW. State topics carry
decimal V, A and W with three places or ON/OFF and are non-retained. The shared
availability topic is retained. Missing, future, expired or unknown-output
samples yield offline and suppress all four state messages. Prepare a retained
offline Last Will before connecting. On a future transport, evaluate freshness
even without data, publish offline on orderly shutdown and require new readback
on reconnect. A false result clears the candidate and must never be published.
No broker, device subscription, publish scheduler or credentials are installed.

## Loopback timing and command ownership

The server advances simulation with monotonic time on each API operation and
during serve_forever (default 20 ms poll interval). It keeps running after the
browser closes. Elapsed steps may be skipped during scheduling delays. No
real-time guarantee applies. Manual auto_off_ms accepts integers 1..14400000.
The PWA sends 1..240 minutes. Telemetry reports auto_off_remaining_ms or null.
Stop timed operation before replacing it or starting a sequence.

During running and paused sequences, manual ON and setpoint changes return 409.
SCPI queries remain available. OFF, reset and fault injection cancel the
active sequence. Clearing a fault cannot resume it. Socket reads and response
writes are outside the serialized simulator operations.

## Embedded diagnostics preview

Run `python3 -m simulator.smartbenchpsu.server` from the checkout and open
`http://127.0.0.1:8765/diagnostics`. This Arabic/English page makes GET
requests only. The loopback server serves the exact assets under
`firmware/main/dashboard`. The existing simulator control UI remains separate.

The loopback GET /api/v1/diagnostics explicitly labels simulated measurements.
The firmware development response is limited to a fault-latched
configuration with no output capability or request. It has no measurements.
Both variants use JSON null for physical output. Unknown, malformed, stale or
unavailable data must never become a zero measurement or an OFF indication.
The browser test uses the host C++ encoder for its firmware fixture.

ESP-IDF embeds HTML, CSS and JS in the image. CI checks their contents in the
final application binary. The home service registers only GET /, /diagnostics,
/diagnostics.css, /diagnostics.js and /api/v1/diagnostics. It rejects query
aliases and bodies. The page polls without caching. No API for configuration,
pairing, commands or updates is registered. See HOME_NETWORK.md.

## Offline Home Assistant discovery

The firmware prepares retained MQTT discovery JSON for voltage, current,
power and binary output readback. It reuses the per-entity state topics and
shared availability topic. Device IDs must pass the firmware allowlist and
cannot be the reserved loopback identifier `simulator`. These are descriptions
only. No subscription or command topic is generated.

The loopback simulator uses a different combined telemetry JSON feed and
also models temperature. Its templates now report unknown for missing or
faulted samples, including TRIPPED output, rather than claiming OFF.
See the [binary sensor state contract](https://www.home-assistant.io/integrations/binary_sensor.mqtt/)
and [sensor state contract](https://www.home-assistant.io/integrations/sensor.mqtt/).
Run `PYTHONPATH=. python3 tests/check_discovery_templates.py` with Jinja2
installed for standalone rendering tests. CI parses the C++ discovery JSON.
A live broker and Home Assistant entity lifecycle remain untested.

## Firmware SCPI read-only replies

The portable query function consumes a server-issued session stamp. It
returns an empty line buffer for denied, malformed, replayed or expired
requests. Valid write syntax returns READ_ONLY without applying a command.
The transport must recheck the session before sending a delayed response.

| Query | Successful reply |
| --- | --- |
| *IDN? | SmartBenchPSU,Development,UNKNOWN,1 |
| SYST:STAT? | READBACK_VALID when a complete fresh sample exists |
| MEAS:VOLT? / MEAS:CURR? | Volts or amperes with three decimal places |
| OUTP? | 1 or 0 from independent output readback |

Each nonempty reply ends with LF. Missing, stale, future or invalid readings
give UNAVAILABLE for every query except identity. No serial or TCP listener
is installed. These checks use injected measurements and a host session.

### Development device diagnostics

Home diagnostics add two optional fields to the locked snapshot. The boot_image
values factory, valid, pending and unknown describe the running partition at
startup. The settings values default, loaded, rejected, storage_error and
unknown refer to the device configuration read at boot. Neither field confirms
physical safety or enables installation. The dashboard hides absent and
unrecognized values. Simulator data cannot supply these indicators.
