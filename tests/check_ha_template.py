"""Validate the sample automation payload without a running Home Assistant."""
import json
from pathlib import Path
import jinja2
import yaml

spec = yaml.safe_load(Path("integrations/ha_timer_example.yaml").read_text())
assert spec["initial_state"] is False
env = jinja2.Environment(undefined=jinja2.StrictUndefined)
env.filters["to_json"] = json.dumps
wait = {"trigger":{"payload_json":dict(output="OFF", fault="none", run_token="a"*32)}}
condition = env.from_string(spec["actions"][1]["value_template"])
assert condition.render(wait=wait) == "True"
data = spec["actions"][2]["data"]
assert data["retain"] is False and data["topic"] == "smartbenchpsu/simulator/timer"
payload = env.from_string(data["payload"])
assert json.loads(payload.render(wait=wait)) == dict(seconds=900, token="a"*32)
wait["trigger"]["payload_json"]["output"] = "ON"
assert condition.render(wait=wait) == "False"
wait["trigger"]["payload_json"] = dict(output="OFF", fault="none")
assert condition.render(wait=wait) == "False"
print("Simulator automation template passed")
