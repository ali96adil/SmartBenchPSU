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

## Delivery tracking

Delivery wraps PublishSchedule for one serialized, verified connection.
The adapter must install the retained offline will before connecting.
Use next with the current sample and monotonic time even while waiting.
Publish one packet at QoS 1 and map its ticket to the connection and MQTT
packet ID. Only a matching positive PUBACK may call acknowledge. Wait leaves
the pending ticket unchanged. A negative ack, send failure or AbortConnection
requires dropping the connection with will semantics, invalidating all packet
mappings and calling disconnect. Never reuse an old packet on reconnect.

The first publication is retained offline. Four retained discovery configs
follow. The first coherent batch of four non-retained states needs four
acknowledgements before retained online can be sent. Further batches use
one snapshot each. An invalid or expired sample, reversed capture time or
changed output during a batch aborts delivery. A five-second ack deadline
and clock regression also terminate the session. Duplicate and unrelated
tickets cannot advance it. Host tests interrupt every initial publication.
No broker, transport credentials, live readings or device subscriptions
were used. Broker acknowledgement does not prove that HA processed a value.

## Broker integration test

The mqtt-loopback job downloads distribution packages without installing a
system service. On Linux with the Mosquitto daemon and libmosquitto headers
available, run `bash firmware/scripts/test_mqtt_broker.sh`. It starts an
ephemeral broker bound to 127.0.0.1 port 28883 with no persistence, then
removes it. Use an isolated test host. The publish-only test peer uses a
synthetic sample and the firmware Delivery class. A separate observer checks
messages and a late subscriber checks retained offline after the publisher
socket disappears. This test does not configure the ESP, user's broker or HA.
