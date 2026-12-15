#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
pid=
cleanup() {
  if [[ -n "$pid" ]]; then
    kill "$pid" 2>/dev/null || true
    wait "$pid" || true
  fi
  rm -rf "$tmp"
}
trap cleanup EXIT
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/device_runtime/include \
    firmware/components/device_runtime/mqtt_policy.cpp tests/cpp/test_mqtt_broker.cpp \
    -lmosquitto -o "$tmp/test"
printf '%s\n' 'listener 28883 127.0.0.1' 'allow_anonymous true' 'persistence false' > "$tmp/local.conf"
mosquitto -c "$tmp/local.conf" > "$tmp/broker.log" 2>&1 &
pid=$!
for attempt in {1..100}; do
  if ! kill -0 "$pid" 2>/dev/null; then cat "$tmp/broker.log"; exit 1; fi
  if grep -q 'mosquitto version .* running' "$tmp/broker.log"; then
    timeout 30 "$tmp/test"
    bash firmware/scripts/test_direct_mqtt.sh "$tmp/packets"
    PYTHONPATH=".:${PYTHONPATH:-}" /usr/bin/python3 tests/check_dashboard_ha.py "$tmp/packets"
    SB_PACKETS="$tmp/packets" PYTHONPATH=".:${PYTHONPATH:-}" timeout 35 python3 tests/check_ha_mqtt.py
    exit 0
  fi
  sleep .05
done
cat "$tmp/broker.log"
exit 1
