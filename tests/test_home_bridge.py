import json
import threading
import time
import unittest
from types import SimpleNamespace
from unittest.mock import patch

from integrations.home_bridge import Bridge, request
from simulator.smartbenchpsu.server import create_server
from simulator.smartbenchpsu import Simulator


def message(token, seconds=1, retain=False):
    return SimpleNamespace(topic="smartbenchpsu/simulator/timer", retain=retain,
                           payload=json.dumps({"token":token,"seconds":seconds}).encode())


class AutomationTests(unittest.TestCase):
    def test_diagnostics(self):
        with self.assertRaises(ValueError):
            Bridge("192.168.1.30", allow_timer=True)
        b = Bridge("192.168.1.30")
        self.assertFalse(b.command(message("x")))
        fixture = dict(schema=1, source="development", simulation_only=False, physical_output=None,
                       telemetry=None, network="station", control_locked=True, settings="loaded",
                       boot_image="pending", free_heap_bytes=9000, station_restarts=0, uptime_s=5, secret="private")
        with patch("integrations.home_bridge.request", return_value=fixture):
            self.assertNotIn("secret", b.sample())
            self.assertEqual(len(b.discover()), 5)
            fixture["control_locked"] = False
            with self.assertRaises(ValueError):
                b.sample()

    def test_timer(self):
        model = Simulator()
        model.setpoints(5, 1)
        server = create_server(0, model)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            b = Bridge(port=server.server_port, allow_timer=True)
            token = b.sample()["run_token"]
            for seconds in (False, 0, -1, 14401, 1.2):
                self.assertFalse(b.command(message(token,seconds)))
            self.assertFalse(b.command(message(token,retain=True)))
            self.assertFalse(b.command(message("old")))
            self.assertTrue(b.command(message(token)))
            self.assertFalse(b.command(message(token)))
            self.assertEqual(model.output_state.value, "ON")
            base = ("127.0.0.1", server.server_port)
            meta = dict(chemistry="Li-ion", series=3, capacity_ah=1, bms="unknown")
            record = request(*base, "battery/start", meta)
            with self.assertRaises(ValueError):
                request(*base, "battery/stop", {"id": record["active"]["id"] + 1})
            self.assertEqual(b.sample()["session_status"], "recording")
            # No more polling, network commands or broker heartbeats.
            time.sleep(1.2)
            self.assertEqual(model.output_state.value, "OFF")
            self.assertEqual(b.sample()["session_status"], "output_off")
            self.assertEqual(b.sample()["session_ah"], 0)
            token2 = b.sample()["run_token"]
            self.assertNotEqual(token2, token)
            b.expires = 0
            self.assertFalse(b.command(message(token2)))
            self.assertTrue(b.command(message(b.sample()["run_token"], 60)))
            stop = message("")
            stop.payload = b'{"stop":true}'
            self.assertTrue(b.command(stop))
            self.assertEqual(model.output_state.value, "OFF")
        finally:
            server.shutdown()
            thread.join()
            server.server_close()

    def test_rest_and_scpi_share_deadline(self):
        model = Simulator()
        model.setpoints(5, 1)
        server = create_server(0, model)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        def call(path, body):
            return request("127.0.0.1", server.server_port, path, body)
        try:
            for line in ("OUTP:TIMED 0", "OUTP:TIMED 1000;*RST", "OUTP:TIMED 14400001"):
                with self.assertRaises(ValueError):
                    call("scpi", {"command":line})
            self.assertEqual(call("scpi",{"command":"OUTP:TIMED 60000"})["response"], "OK")
            self.assertGreater(int(call("scpi",{"command":"OUTP:REMAIN?"})["response"]), 0)
            with self.assertRaises(ValueError):
                call("timed-run", {"duration_ms": 30000})
            call("output", {"enabled":False})
            self.assertTrue(call("timed-run",{"duration_ms":5000})["accepted"])
            call("scpi",{"command":"OUTP OFF"})
            self.assertEqual(call("scpi",{"command":"OUTP:REMAIN?"})["response"], "0")
        finally:
            server.shutdown()
            thread.join()
            server.server_close()
