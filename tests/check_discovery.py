"""Check JSON emitted by the host MQTT test without contacting a broker."""
import json
import subprocess
import sys

device_id = "abcde12345abcde12345abcde12345ab"
lines = subprocess.check_output([sys.argv[1]], text=True).splitlines()
assert len(lines) == 5 and lines[-1] == "MQTT topic policy checks PASS"
for key, line in zip(("voltage", "current", "power", "output"), lines):
    data = json.loads(line)
    assert data["unique_id"] == f"smartbenchpsu_{device_id}_{key}"
    assert data["device"]["identifiers"] == [f"smartbenchpsu_{device_id}"]
    assert data["state_topic"] == f"smartbenchpsu/{device_id}/telemetry/{key}"
    assert data["availability_topic"] == f"smartbenchpsu/{device_id}/availability"
    assert "command_topic" not in data
    if key == "output":
        assert (data["payload_on"], data["payload_off"]) == ("ON", "OFF")
    else:
        assert data["device_class"] == key
        assert data["unit_of_measurement"] == {"voltage": "V", "current": "A", "power": "W"}[key]
print("Four read-only discovery JSON payloads verified")
