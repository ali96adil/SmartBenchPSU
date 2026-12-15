"""Loopback-only JSON API for the software simulator; never connects to hardware."""

from __future__ import annotations

from dataclasses import asdict
from enum import Enum
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import argparse
import json
import re
from pathlib import Path
import time
from threading import Lock
from typing import Any

from .model import Fault, OutputState, Simulator, SimulatorError
from .scpi import ScpiError, execute as execute_scpi
from .mqtt_discovery import build_discovery
from .sequence import SequenceRunner
from .battery_log import BatteryLog


MAX_BODY_BYTES = 4096
WEB_ROOT = Path(__file__).resolve().parents[2] / "web"
DASHBOARD_ROOT = WEB_ROOT.parent / "firmware" / "main" / "dashboard"
STATIC_FILES = {
    "/diagnostics": (DASHBOARD_ROOT / "diagnostics.html", "text/html; charset=utf-8"),
    "/diagnostics.css": (DASHBOARD_ROOT / "diagnostics.css", "text/css; charset=utf-8"),
    "/diagnostics.js": (DASHBOARD_ROOT / "diagnostics.js", "text/javascript; charset=utf-8"),
    "/": ("index.html", "text/html; charset=utf-8"),
    "/index.html": ("index.html", "text/html; charset=utf-8"),
    "/styles.css": ("styles.css", "text/css; charset=utf-8"),
    "/app.js": ("app.js", "text/javascript; charset=utf-8"),
    "/manifest.webmanifest": ("manifest.webmanifest", "application/manifest+json; charset=utf-8"),
    "/service-worker.js": ("service-worker.js", "text/javascript; charset=utf-8"),
}


def _unique_fields(pairs):
    record = {}
    for key, value in pairs:
        if key in record:
            raise ValueError("duplicate JSON field")
        record[key] = value
    return record


def _invalid_constant(_value):
    raise ValueError("non-finite JSON value")


def _json_safe(value: Any) -> Any:
    if isinstance(value, Enum):
        return value.value
    if isinstance(value, dict):
        return {key: _json_safe(item) for key, item in value.items()}
    if isinstance(value, (list, tuple)):
        return [_json_safe(item) for item in value]
    return value


def create_server(port: int = 8765, simulator: Simulator | None = None) -> ThreadingHTTPServer:
    """Create an API server bound only to IPv4 loopback."""
    model = simulator or Simulator()
    sequence = SequenceRunner(model)
    battery = BatteryLog()

    owner = Lock()
    deadline_ms = None

    def tick() -> dict[str, object]:
        nonlocal deadline_ms
        now = time.monotonic_ns() // 1_000_000
        if deadline_ms is not None:
            if now >= deadline_ms:
                model.output_off()
            if model.output_state != OutputState.ON:
                deadline_ms = None
        state = sequence.advance(now)
        battery.tick(model, now)
        state["auto_off_remaining_ms"] = None if deadline_ms is None else deadline_ms - now
        return state

    class Server(ThreadingHTTPServer):
        def serve_forever(self, poll_interval: float = 0.02) -> None:
            super().serve_forever(poll_interval)

        def service_actions(self) -> None:
            super().service_actions()
            # Progress even when no browser is connected.
            with owner:
                tick()

    class Handler(BaseHTTPRequestHandler):
        server_version = "SmartBenchPSUSimulator/0.1"
        sys_version = ""

        def _send(self, status: int, payload: dict[str, Any]) -> None:
            body = json.dumps({"simulation_only": True, **payload}, separators=(",", ":")).encode()
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.send_header("Content-Security-Policy", "default-src 'self'; style-src 'self'; script-src 'self'; connect-src 'self'; img-src 'self' data:; object-src 'none'; base-uri 'none'; frame-ancestors 'none'")
            self.end_headers()
            self.wfile.write(body)

        def _send_static(self, name: str | Path, content_type: str) -> None:
            try:
                body = (WEB_ROOT / name).read_bytes()
            except OSError:
                self._send(503, {"error": "local simulator UI is unavailable"})
                return
            self.send_response(200)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-cache")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.send_header("Content-Security-Policy", "default-src 'self'; style-src 'self'; script-src 'self'; connect-src 'self'; img-src 'self' data:; object-src 'none'; base-uri 'none'; frame-ancestors 'none'")
            self.end_headers()
            self.wfile.write(body)

        def _read_json(self) -> dict[str, Any]:
            if "Transfer-Encoding" in self.headers or len(self.headers.get_all("Content-Length", [])) != 1:
                raise ValueError("one explicit body length required")
            raw_length = self.headers.get("Content-Length", "")
            try:
                length = int(raw_length)
            except ValueError as exc:
                raise ValueError("Content-Length must be an integer") from exc
            if length < 0 or length > MAX_BODY_BYTES:
                raise ValueError("request body is outside the permitted size")
            if self.headers.get_content_type() != "application/json":
                raise ValueError("Content-Type must be application/json")
            try:
                raw = self.rfile.read(length)
                if len(raw) != length:
                    raise ValueError("incomplete request body")
                body = json.loads(raw.decode("utf-8"), object_pairs_hook=_unique_fields,
                                  parse_constant=_invalid_constant)
            except (json.JSONDecodeError, UnicodeDecodeError) as exc:
                raise ValueError("request body must be valid JSON") from exc
            if not isinstance(body, dict):
                raise ValueError("JSON body must be an object")
            return body

        def do_GET(self) -> None:  # noqa: N802 - BaseHTTPRequestHandler API
            if self.path in STATIC_FILES:
                name, content_type = STATIC_FILES[self.path]
                self._send_static(name, content_type)
                return
            with owner:
                response = self._get(tick())
            self._send(*response)

        def _get(self, state):
            if self.path == "/api/v1/health":
                return 200, {"hardware_access": False, "service": "simulator"}
            elif self.path == "/api/v1/diagnostics":
                try:
                    return 200, {"schema": 1, "source": "simulator", "physical_output": None,
                                 "telemetry": _json_safe(asdict(model.sample()))}
                except SimulatorError:
                    return 503, {"error": "simulated telemetry unavailable"}
            elif self.path == "/api/v1/battery":
                return 200, battery.snapshot()
            elif self.path == "/api/v1/telemetry":
                try:
                    return 200, {"telemetry": _json_safe(asdict(model.sample())),
                                 "battery": battery.snapshot(),
                                 "auto_off_remaining_ms": state["auto_off_remaining_ms"]}
                except SimulatorError as exc:
                    return 503, {"error": str(exc)}
            elif self.path == "/api/v1/config":
                return 200, {
                    "setpoints": {"voltage_v": model._set_v, "current_a": model._set_i},
                    "limits": _json_safe(asdict(model.limits)),
                }
            elif self.path == "/api/v1/home-assistant/discovery":
                return 200, {"entities": build_discovery()}
            elif self.path == "/api/v1/sequence":
                return 200, {"sequence": state}
            return 404, {"error": "not found"}

        def do_POST(self) -> None:  # noqa: N802 - BaseHTTPRequestHandler API
            try:
                body = self._read_json()
                with owner:
                    response = self._post(body, tick()["status"] in ("RUNNING", "PAUSED"))
            except (ValueError, KeyError, TypeError, ScpiError, OverflowError, RecursionError) as exc:
                response = 400, {"error": str(exc)}
            except SimulatorError as exc:
                response = 409, {"error": str(exc)}
            self._send(*response)

        def _timed_start(self, duration, active):
            nonlocal deadline_ms
            if type(duration) is not int or not 1 <= duration <= 14_400_000:
                raise ValueError("invalid duration in milliseconds")
            if (active or deadline_ms is not None or model.output_state != OutputState.OFF
                    or model.active_fault != Fault.NONE):
                raise SimulatorError("timed run requires idle, fault-free output")
            model.output_on()
            deadline_ms = time.monotonic_ns() // 1_000_000 + duration

        def _post(self, body, active):
            nonlocal deadline_ms
            if self.path == "/api/v1/battery/start":
                battery.start(body, model, time.monotonic_ns() // 1_000_000)
                return 200, battery.snapshot()
            if self.path == "/api/v1/battery/stop":
                if (set(body) != {"id"} or type(body["id"]) is not int or
                        not battery.active or body["id"] != battery.active["id"]):
                    raise SimulatorError("recording changed")
                battery.stop("manual")
                return 200, battery.snapshot()
            if self.path == "/api/v1/timed-run":
                if set(body) != {"duration_ms"}:
                    raise ValueError("only duration_ms is accepted")
                self._timed_start(body["duration_ms"], active)
                return 200, {"accepted": True}
            if self.path == "/api/v1/setpoints":
                if active:
                    raise SimulatorError("stop the sequence before changing setpoints")
                model.setpoints(body["voltage_v"], body["current_a"])
                return 200, {"accepted": True}
            elif self.path == "/api/v1/output":
                enabled = body.get("enabled")
                if not isinstance(enabled, bool):
                    raise ValueError("enabled must be a boolean")
                if enabled and active:
                    raise SimulatorError("sequence owns output")
                if enabled:
                    if deadline_ms is not None:
                        raise SimulatorError("turn off before changing a running timer")
                    duration = body.get("auto_off_ms")
                    if "auto_off_ms" in body and (type(duration) is not int or not 1 <= duration <= 14_400_000):
                        raise ValueError("auto_off_ms must be an integer from 1 to 14400000")
                    model.output_on()
                    if duration is not None:
                        deadline_ms = time.monotonic_ns() // 1_000_000 + duration
                else:
                    sequence.stop()
                return 200, {"accepted": True}
            elif self.path == "/api/v1/load":
                model.set_load(body["resistance_ohm"])
                return 200, {"accepted": True}
            elif self.path == "/api/v1/fault":
                try:
                    fault = Fault(body["fault"])
                except (KeyError, ValueError) as exc:
                    raise ValueError("fault must name a supported simulator fault") from exc
                if active and fault != Fault.NONE:
                    sequence.stop()
                model.inject(fault)
                return 200, {"accepted": True, "fault": fault.value}
            elif self.path == "/api/v1/scpi":
                command = body["command"]
                if isinstance(command, str) and len(command) <= 128:
                    match = re.fullmatch(r"OUTP:TIMED ([0-9]{1,8})", command, re.ASCII | re.I)
                    if match:
                        self._timed_start(int(match[1]), active)
                        return 200, {"response": "OK"}
                    if command.upper() == "OUTP:REMAIN?":
                        return 200, {"response": str(tick()["auto_off_remaining_ms"] or 0)}
                if active and isinstance(command, str):
                    normalized = command.strip().upper()
                    if normalized in ("OUTP OFF", "OUTP 0", "*RST"):
                        sequence.stop()
                    elif normalized not in ("*IDN?", "VOLT?", "VOLTAGE?", "CURR?", "CURRENT?",
                                              "OUTP?", "MEAS:VOLT?", "MEAS:CURR?", "MEAS:POW?"):
                        raise SimulatorError("sequence owns output and setpoints")
                response = execute_scpi(command, model)
                return 200, {"response": response}
            elif self.path == "/api/v1/sequence/start":
                if deadline_ms is not None:
                    raise SimulatorError("stop timed output before starting a sequence")
                result = sequence.start(body["steps"], time.monotonic_ns() // 1_000_000)
                return 200, {"sequence": result}
            elif self.path == "/api/v1/sequence/pause":
                return 200, {"sequence": sequence.pause(time.monotonic_ns() // 1_000_000)}
            elif self.path == "/api/v1/sequence/resume":
                return 200, {"sequence": sequence.resume(time.monotonic_ns() // 1_000_000)}
            elif self.path == "/api/v1/sequence/stop":
                return 200, {"sequence": sequence.stop()}
            else:
                return 404, {"error": "not found"}

        def log_message(self, _format: str, *_args: Any) -> None:
            return  # Tests and local use stay quiet; no measurement data is logged.

    return Server(("127.0.0.1", port), Handler)


def main() -> None:
    parser = argparse.ArgumentParser(description="Start the loopback-only SmartBenchPSU software simulator API")
    parser.add_argument("--port", type=int, default=8765)
    args = parser.parse_args()
    server = create_server(args.port)
    print(f"Simulator only: http://127.0.0.1:{server.server_address[1]}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
