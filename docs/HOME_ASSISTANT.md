# Home Assistant integration status

The simulator can generate MQTT Discovery topic/payload descriptions at `GET /api/v1/home-assistant/discovery`. This endpoint is local simulator output only. It does not connect to a broker, retain messages, publish availability, or control a supply.

## Generated entities

- Output voltage, current, power and simulated temperature sensors.
- Output-enabled binary sensor.
- Availability topic names and device metadata.
- No command topics are generated.

Each entity reads a JSON telemetry payload. A future firmware MQTT client must publish with bounded update intervals, offline availability/LWT, no retained output commands, and no control topics until authentication and local safety authorization are complete. User remote commands must not exceed local configured bounds or clear hardware faults.

## Future device qualification

Before publishing any real-device discovery payload:

1. Verify broker authentication, TLS and credential storage for the selected environment.
2. Test Home Assistant discovery against a pinned supported Home Assistant version.
3. Confirm stale sensor values become unavailable and output command control is absent by default.
4. Test broker loss/recovery without auto-enabling output.

See [official Home Assistant MQTT documentation](https://www.home-assistant.io/integrations/mqtt/) for current discovery behavior. The generated simulator payloads are not evidence of a tested broker integration.

## Firmware planning and host evidence

Firmware prepares four discovery messages (V, A, W and binary output readback)
using per-entity scalar state topics. The simulator keeps its own combined JSON
topic, extra synthetic temperature and reserved identifier. See API.md.

Register the retained offline Last Will before connecting. A future verified
adapter calls connected with owner time, then polls even without fresh data.
The first plan is retained offline. Only a confirmed reading captured after
connection can produce StateThenOnline. Send all four non-retained states
before retained online. Permit at most one state batch per second per connection.
Lost or stale readback bypasses that interval for an immediate offline plan.
After any failed delivery disconnect and discard pending work. Clock regression
requires a new connection. This schedule is not a broker delivery guarantee.
It does not implement the broker, TLS, transport retries or retained cleanup.
