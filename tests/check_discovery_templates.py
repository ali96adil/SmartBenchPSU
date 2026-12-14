"""Optional standalone Jinja checks. Run from the checkout with PYTHONPATH=."""
from jinja2 import Environment, StrictUndefined

from simulator.smartbenchpsu.mqtt_discovery import build_discovery

env = Environment(undefined=StrictUndefined)
entities = build_discovery()
for row, key in zip(entities, ("voltage_v", "current_a", "power_w", "temperature_c", "output")):
    template = env.from_string(row["payload"]["value_template"])
    for value in (("ON", "OFF") if key == "output" else (0, 1.25)):
        assert template.render(value_json={key: value, "fault": "none"}) == str(value)
        for fault in ("timeout", "stale_data", "restart", "over_voltage"):
            assert template.render(value_json={key: value, "fault": fault}) == "None"
    for value in (None, True, False, "TRIPPED", "unknown"):
        assert template.render(value_json={key: value, "fault": "none"}) == "None"
    assert template.render(value_json={}) == "None"
print("Five simulator templates verified with strict undefined values")
