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
| `POST /api/v1/output` | Body: `{"enabled": true}` or false; output is never enabled on startup |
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
