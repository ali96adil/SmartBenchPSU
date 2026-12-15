"""Local HA bridge. Only the loopback software simulator accepts timed runs."""
import argparse
import http.client
import ipaddress
import json
import math
import os
import secrets
import ssl
import time

from simulator.smartbenchpsu.mqtt_discovery import build_discovery


def request(host, port, path, body=None):
    conn = http.client.HTTPConnection(host, port, timeout=2)
    try:
        conn.request("GET" if body is None else "POST", "/api/v1/" + path,
                     None if body is None else json.dumps(body), {"Content-Type": "application/json"})
        reply = conn.getresponse()
        raw = reply.read(8193)
        if reply.status != 200 or len(raw) > 8192:
            raise ValueError("source unavailable")
        obj = json.loads(raw)
        if not isinstance(obj, dict):
            raise ValueError("invalid source")
        return obj
    finally:
        conn.close()


class Bridge:
    def __init__(self, device=None, port=8765, allow_timer=False):
        if device is not None:
            ip = ipaddress.IPv4Address(device)
            if allow_timer or not ip.is_private or ip.is_multicast or ip.is_unspecified:
                raise ValueError("use a local diagnostics address without timer access")
        self.device, self.port, self.timer = device, port, allow_timer
        self.base = "smartbenchpsu/" + ("home_diag" if device else "simulator")
        self.token = None
        self.expires = 0.0

    def discover(self):
        if not self.device:
            items = build_discovery()
            for key, name, unit in (("session_wh", "Logged energy", "Wh"),
                                    ("session_ah", "Logged charge", "Ah"),
                                    ("session_status", "Recording status", None)):
                uid = "smartbenchpsu_simulator_" + key
                payload = {"unique_id": uid, "name": name, "device": items[0]["payload"]["device"],
                           "availability_topic": self.base + "/availability",
                           "state_topic": self.base + "/telemetry",
                           "value_template": "{{ value_json." + key + " }}"}
                if unit:
                    payload["unit_of_measurement"] = unit
                items.append({"topic": "homeassistant/sensor/" + uid + "/config", "payload": payload})
            for item in items:
                domain = item["topic"].split("/")[1]
                item["payload"]["default_entity_id"] = domain + "." + item["payload"]["unique_id"]
            return items
        items = []
        for field, name, unit in (("uptime_s", "Uptime", "s"), ("free_heap_bytes", "Free memory", "B"),
                                  ("station_restarts", "Wi-Fi restarts", None),
                                  ("boot_image", "Boot image", None), ("settings", "Settings", None)):
            uid = "smartbenchpsu_home_diag_" + field
            config = {"name": name, "unique_id": uid, "state_topic": self.base + "/telemetry",
                      "availability_topic": self.base + "/availability",
                      "value_template": "{{ value_json." + field + " }}",
                      "device": {"name": "SmartBenchPSU Diagnostics", "identifiers": ["sb_home_diag"]}}
            if unit:
                config["unit_of_measurement"] = unit
            items.append({"topic": "homeassistant/sensor/" + uid + "/config", "payload": config})
        return items

    def sample(self):
        if self.device:
            data = request(self.device, 80, "diagnostics")
            if not (data.get("source") == "development" and data.get("simulation_only") is False
                    and data.get("control_locked") is True and data.get("schema") == 1
                    and data["physical_output"] is None and data["telemetry"] is None
                    and data.get("network") == "station"
                    and data["boot_image"] in ("factory", "pending", "valid", "unknown")
                    and data["settings"] in ("loaded", "default", "storage_error", "rejected", "unknown")
                    and all(type(data[k]) is int and 0 <= data[k] < 2**63
                            for k in ("uptime_s","free_heap_bytes","station_restarts"))):
                raise ValueError("unrecognized diagnostics")
            return {k: data[k] for k in ("uptime_s","free_heap_bytes","station_restarts","boot_image","settings")}
        data = request("127.0.0.1", self.port, "telemetry")
        t = data["telemetry"]
        keys = ("voltage_v", "current_a", "power_w", "temperature_c")
        if not (data.get("simulation_only") is True and t["fault"] == "none"
                and t["output"] in ("ON", "OFF")
                and all(type(t[k]) in (int, float) and math.isfinite(t[k]) for k in keys)):
            raise ValueError("no valid simulation sample")
        state = {k: t[k] for k in (*keys, "fault", "output")}
        log = data.get("battery", {})
        record = log.get("active") or next(iter(log.get("history", [])), None)
        state["session_status"] = record["reason"] if record else "idle"
        for key in ("wh", "ah"):
            state["session_" + key] = round(record[key], 6) if record else None
        if self.timer and t["output"] == "OFF":
            now = time.monotonic()
            if not self.token or now >= self.expires:
                self.token = secrets.token_hex(16)
                self.expires = now + 30
            state["run_token"] = self.token
        else:
            self.token = None
        return state

    def command(self, msg):
        if not self.timer or self.device or msg.topic != self.base + "/timer" or msg.retain or len(msg.payload) > 160:
            return False
        body = json.loads(msg.payload)
        if body == {"stop": True} and body["stop"] is True:
            self.token = None
            path, payload = "output", {"enabled": False}
        else:
            if (not isinstance(body, dict) or set(body) != {"token", "seconds"} or not self.token
                    or body["token"] != self.token or time.monotonic() >= self.expires
                    or type(body["seconds"]) is not int or not 1 <= body["seconds"] <= 14400):
                return False
            self.token = None
            path, payload = "timed-run", {"duration_ms": body["seconds"] * 1000}
        reply = request("127.0.0.1", self.port, path, payload)
        return reply.get("simulation_only") is True and reply.get("accepted") is True


def run(bridge, host, port, ca=None, local=False):
    import paho.mqtt.client as mqtt
    if local and host != "127.0.0.1":
        raise ValueError("plaintext restricted to loopback")
    client = mqtt.Client(client_id="sb_" + bridge.base.split("/")[-1], clean_session=True)
    if not local:
        client.tls_set_context(ssl.create_default_context(cafile=ca))
    if os.getenv("SB_MQTT_USER"):
        client.username_pw_set(os.environ["SB_MQTT_USER"], os.environ["SB_MQTT_PASSWORD"])
    availability = bridge.base + "/availability"
    client.will_set(availability, "offline", qos=1, retain=True)
    ready = False

    def connected(c, userdata, flags, rc):
        nonlocal ready
        ready = rc == 0

    def receive(c, userdata, msg):
        try:
            ok = bridge.command(msg)
        except (ValueError, KeyError, TypeError, OSError, http.client.HTTPException, RecursionError):
            ok = False
        if not msg.retain:
            c.publish(bridge.base + "/result", "accepted" if ok else "rejected", qos=1)

    def step():
        if client.loop(timeout=0.1) != mqtt.MQTT_ERR_SUCCESS:
            raise ConnectionError("broker disconnected")

    def send(topic, payload, retain=False):
        info = client.publish(topic, payload, qos=1, retain=retain)
        end = time.monotonic() + 5
        while not info.is_published():
            if time.monotonic() >= end:
                raise ConnectionError("broker did not acknowledge")
            step()

    bridge.token = None
    client.on_connect = connected
    client.on_message = receive
    client.connect(host, port, keepalive=15)
    end = time.monotonic() + 8
    while not ready:
        if time.monotonic() >= end:
            raise ConnectionError("no broker connection")
        step()
    send(availability, "offline", True)
    for item in bridge.discover():
        send(item["topic"], json.dumps(dict(item["payload"], expire_after=10)), True)
    if bridge.timer:
        client.subscribe(bridge.base + "/timer", qos=1)
    online = False
    try:
        while True:
            try:
                state = bridge.sample()
            except (ValueError, KeyError, TypeError, OSError, OverflowError, RecursionError, http.client.HTTPException):
                bridge.token = None
                if online:
                    send(availability, "offline", True)
                online = False
            else:
                send(bridge.base + "/telemetry", json.dumps(state, allow_nan=False))
                if not online:
                    send(availability, "online", True)
                online = True
            end = time.monotonic() + 1
            while time.monotonic() < end:
                step()
    except KeyboardInterrupt:
        bridge.token = None
        client.on_message = None
        send(availability, "offline", True)
        client.disconnect()
        raise


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--broker", required=True)
    parser.add_argument("--port", type=int)
    parser.add_argument("--ca")
    parser.add_argument("--loopback", action="store_true")
    parser.add_argument("--device")
    parser.add_argument("--sim-timer", action="store_true")
    args = parser.parse_args()
    bridge = Bridge(args.device, allow_timer=args.sim_timer)
    while True:
        try:
            run(bridge, args.broker, args.port or (1883 if args.loopback else 8883), args.ca, args.loopback)
        except (OSError, RuntimeError):
            print("Broker unavailable, retrying in five seconds", flush=True)
            time.sleep(5)
