#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
touch "$tmp"/{mqtt_client,esp_netif_sntp,nvs,nvs_flash}.h
printf '#define CONFIG_MBEDTLS_HAVE_TIME_DATE 1\n' > "$tmp/sdkconfig.h"
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I"$tmp" -Ifirmware/main -Ifirmware/components/{device_runtime,device_config,safety_core}/include tests/cpp/test_direct_mqtt.cpp -o "$tmp/driver"
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -DCONFIG_SB_MQTT_SEPARATE_NVS=1 -I"$tmp" -Ifirmware/main -Ifirmware/components/{device_runtime,device_config,safety_core}/include tests/cpp/test_direct_mqtt.cpp -o "$tmp/driver-separate"
openssl req -newkey rsa:2048 -nodes -x509 -days 1 -subj /CN=mqtt.home -keyout "$tmp/key" -out "$tmp/ca" 2>/dev/null
python3 - "$tmp" <<'PY'
import sys,subprocess,json
from pathlib import Path
from firmware.scripts.mqtt_profile import encode,save,home
d=Path(sys.argv[1])
data=encode("mqtt.home","time.home","bench","test","test-only",8883,(d/"ca").read_bytes())
source=home.save(d/"base",home.encode("station","local","12345678"))
save(source,d/"private",data)
profile=d/"private/mqtt-private.csv"
assert not profile.stat().st_mode & 0o077
wire=bytes.fromhex(profile.read_text().splitlines()[-1].split(",")[-1])
lines=subprocess.check_output([d/"driver"],input=wire).decode().splitlines()
separate=subprocess.check_output([d/"driver-separate"],input=wire).decode().splitlines()
assert separate==lines
assert 'test-only' not in str(lines)
rows=[line.split("\t") for line in lines]
assert rows[0]==rows[-1]==["smartbenchpsu/diag/bench/availability","offline","1"]
assert rows[8]==[rows[0][0],"online","1"]
state=json.loads(rows[7][1])
assert state["control_locked"] and state["telemetry"] is None and state["physical_output"] is None
for topic,payload,retain in rows[1:7]:
    item=json.loads(payload)
    assert retain=="1" and topic=="homeassistant/sensor/"+item["unique_id"]+"/config"
    assert item["state_topic"]==rows[7][0] and item["availability_topic"]==rows[0][0]
    assert "command_topic" not in item and item["value_template"].split(".")[1].split()[0] in state
(d/"packets").write_text(json.dumps(rows[:9]))
print("ESP MQTT profile, discovery, state, ACK timeout and reconnect passed")
PY
if [[ -n "${1:-}" ]]; then cp "$tmp/packets" "$1"; fi
