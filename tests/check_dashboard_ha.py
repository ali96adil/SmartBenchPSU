import json
import sys
from pathlib import Path
import yaml
from integrations.home_bridge import Bridge

packets = json.loads(Path(sys.argv[1]).read_text())
real = {json.loads(payload)["default_entity_id"] for topic, payload, retain in packets if topic.endswith("/config")}
sim = {row["payload"]["default_entity_id"] for row in Bridge().discover()}
assert len(real)==6 and len(sim)==8 and real.isdisjoint(sim)
views = yaml.safe_load(Path("integrations/home_dashboard_ar.yaml").read_text())["views"]
assert len(views)==2
for view, expected in zip(views, (real, sim)):
    ids = {item["entity"] for card in view["cards"] for item in card.get("entities", [])}
    assert ids == expected, ids ^ expected
assert "mqtt.publish" not in str(views[0])
action = views[1]["cards"][-1]["tap_action"]["data"]
assert action["topic"] == "smartbenchpsu/simulator/timer" and not action["retain"]
assert json.loads(action["payload"]) == {"stop":True}
alert = yaml.safe_load(Path("integrations/ha_diagnostics_alert_ar.yaml").read_text())
assert alert["triggers"][0]["entity_id"] in real
print("Arabic dashboard matches six device and eight simulator entities")
