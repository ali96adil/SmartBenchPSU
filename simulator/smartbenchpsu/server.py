"""Loopback-only JSON API for the software simulator; never connects to hardware."""

from __future__ import annotations

from dataclasses import asdict
from enum import Enum
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import argparse
import json
from pathlib import Path
import time
from typing import Any

from .model import Fault, Simulator, SimulatorError
from .scpi import ScpiError, execute as execute_scpi
from .mqtt_discovery import build_discovery
from .sequence import SequenceRunner


MAX_BODY_BYTES = 4096
WEB_ROOT = Path(__file__).resolve().parents[2] / "web"
STATIC_FILES = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/index.html": ("index.html", "text/html; charset=utf-8"),
    "/styles.css": ("styles.css", "text/css; charset=utf-8"),
    "/app.js": ("app.js", "text/javascript; charset=utf-8"),
    "/manifest.webmanifest": ("manifest.webmanifest", "application/manifest+json; charset=utf-8"),
    "/service-worker.js": ("service-worker.js", "text/javascript; charset=utf-8"),
}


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

        def _send_static(self, name: str, content_type: str) -> None:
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
                body = json.loads(self.rfile.read(length))
            except (json.JSONDecodeError, UnicodeDecodeError) as exc:
                raise ValueError("request body must be valid JSON") from exc
            if not isinstance(body, dict):
                raise ValueError("JSON body must be an object")
            return body

        def do_GET(self) -> None:  # noqa: N802 - BaseHTTPRequestHandler API
            if self.path in STATIC_FILES:
                name, content_type = STATIC_FILES[self.path]
                self._send_static(name, content_type)
            elif self.path == "/api/v1/health":
                self._send(200, {"hardware_access": False, "service": "simulator"})
            elif self.path == "/api/v1/telemetry":
                try:
                    self._send(200, {"telemetry": _json_safe(asdict(model.sample()))})
                except SimulatorError as exc:
                    self._send(503, {"error": str(exc)})
            elif self.path == "/api/v1/config":
                self._send(200, {
                    "setpoints": {"voltage_v": model._set_v, "current_a": model._set_i},
                    "limits": _json_safe(asdict(model.limits)),
                })
            elif self.path == "/api/v1/home-assistant/discovery":
                self._send(200, {"entities": build_discovery()})
            elif self.path == "/api/v1/sequence":
                try:
                    self._send(200, {"sequence": sequence.advance(time.monotonic_ns() // 1_000_000)})
                except ValueError as exc:
                    self._send(400, {"error": str(exc)})
            else:
                self._send(404, {"error": "not found"})

        def do_POST(self) -> None:  # noqa: N802 - BaseHTTPRequestHandler API
            try:
                body = self._read_json()
                if self.path == "/api/v1/setpoints":
                    model.setpoints(body["voltage_v"], body["current_a"])
                    self._send(200, {"accepted": True})
                elif self.path == "/api/v1/output":
                    enabled = body.get("enabled")
                    if not isinstance(enabled, bool):
                        raise ValueError("enabled must be a boolean")
                    model.output_on() if enabled else model.output_off()
                    self._send(200, {"accepted": True})
                elif self.path == "/api/v1/load":
                    model.set_load(body["resistance_ohm"])
                    self._send(200, {"accepted": True})
                elif self.path == "/api/v1/fault":
                    try:
                        fault = Fault(body["fault"])
                    except (KeyError, ValueError) as exc:
                        raise ValueError("fault must name a supported simulator fault") from exc
                    model.inject(fault)
                    self._send(200, {"accepted": True, "fault": fault.value})
                elif self.path == "/api/v1/scpi":
                    response = execute_scpi(body["command"], model)
                    self._send(200, {"response": response})
                elif self.path == "/api/v1/sequence/start":
                    result = sequence.start(body["steps"], time.monotonic_ns() // 1_000_000)
                    self._send(200, {"sequence": result})
                elif self.path == "/api/v1/sequence/pause":
                    self._send(200, {"sequence": sequence.pause(time.monotonic_ns() // 1_000_000)})
                elif self.path == "/api/v1/sequence/resume":
                    self._send(200, {"sequence": sequence.resume(time.monotonic_ns() // 1_000_000)})
                elif self.path == "/api/v1/sequence/stop":
                    self._send(200, {"sequence": sequence.stop()})
                else:
                    self._send(404, {"error": "not found"})
            except (ValueError, KeyError, TypeError, ScpiError) as exc:
                self._send(400, {"error": str(exc)})
            except SimulatorError as exc:
                self._send(409, {"error": str(exc)})

        def log_message(self, _format: str, *_args: Any) -> None:
            return  # Tests and local use stay quiet; no measurement data is logged.

    return ThreadingHTTPServer(("127.0.0.1", port), Handler)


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
