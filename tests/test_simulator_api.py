import http.client
import json
import threading
import unittest
import time
from concurrent.futures import ThreadPoolExecutor

from simulator.smartbenchpsu import Fault, Simulator
from simulator.smartbenchpsu.server import create_server


class SimulatorApiTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.model = Simulator()
        cls.server = create_server(0, cls.model)
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()
        cls.host, cls.port = cls.server.server_address

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.server.server_close()
        cls.thread.join(timeout=2)

    def request(self, method, path, body=None, content_type="application/json"):
        connection = http.client.HTTPConnection(self.host, self.port, timeout=2)
        payload = None if body is None else json.dumps(body)
        headers = {} if body is None else {"Content-Type": content_type}
        connection.request(method, path, payload, headers)
        response = connection.getresponse()
        data = json.loads(response.read())
        connection.close()
        return response.status, data

    def setUp(self):
        self.model.clear_fault()
        self.model.output_off()
        self.model.setpoints(0, 0)
        self.model.set_load(10)

    def test_server_is_loopback_only_and_announces_simulation(self):
        self.assertEqual(self.host, "127.0.0.1")
        status, body = self.request("GET", "/api/v1/health")
        self.assertEqual(status, 200)
        self.assertTrue(body["simulation_only"])
        self.assertFalse(body["hardware_access"])

    def test_local_ui_assets_are_served_without_external_dependencies(self):
        for path, marker in (("/", "SIMULATION ONLY"), ("/styles.css", "@media"),
                             ("/app.js", "serviceWorker.register"),
                             ("/manifest.webmanifest", "standalone"),
                             ("/service-worker.js", "smartbenchpsu-sim-shell")):
            with self.subTest(path=path):
                connection = http.client.HTTPConnection(self.host, self.port, timeout=2)
                connection.request("GET", path)
                response = connection.getresponse()
                asset = response.read().decode()
                self.assertEqual(response.status, 200)
                self.assertIn(marker, asset)
                self.assertNotIn("https://", asset)
                connection.close()

    def test_diagnostics_never_claim_physical_output(self):
        self.model.setpoints(5, 1)
        self.model.output_on()
        status, data = self.request("GET", "/api/v1/diagnostics")
        self.assertEqual(status, 200)
        self.assertTrue(data["simulation_only"])
        self.assertEqual(data["source"], "simulator")
        self.assertEqual(data["telemetry"]["output"], "ON")
        self.assertIsNone(data["physical_output"])
        self.assertEqual(self.request("POST", "/api/v1/diagnostics", {})[0], 404)
        self.assertEqual(self.request("GET", "/diagnostics/../app.js")[0], 404)
        self.model.inject(Fault.DISCONNECT)
        self.assertEqual(self.request("GET", "/api/v1/diagnostics")[0], 503)

    def test_output_requires_setpoints_and_explicit_enable(self):
        status, body = self.request("POST", "/api/v1/output", {"enabled": True})
        self.assertEqual(status, 409)
        self.status, _ = self.request("POST", "/api/v1/setpoints", {"voltage_v": 5, "current_a": 1})
        self.assertEqual(self.status, 200)
        status, body = self.request("GET", "/api/v1/telemetry")
        self.assertEqual(status, 200)
        self.assertEqual(body["telemetry"]["output"], "OFF")
        status, _ = self.request("POST", "/api/v1/output", {"enabled": True})
        self.assertEqual(status, 200)
        status, body = self.request("GET", "/api/v1/telemetry")
        self.assertEqual(body["telemetry"]["output"], "ON")

    def test_bounds_rejected_without_changing_state(self):
        status, _ = self.request("POST", "/api/v1/setpoints", {"voltage_v": 51, "current_a": 1})
        self.assertEqual(status, 400)
        status, body = self.request("GET", "/api/v1/config")
        self.assertEqual(body["setpoints"]["voltage_v"], 0)

    def test_fault_injection_endpoint_is_explicitly_simulated(self):
        status, body = self.request("POST", "/api/v1/fault", {"fault": Fault.OVER_TEMPERATURE.value})
        self.assertEqual(status, 200)
        self.assertTrue(body["simulation_only"])
        status, body = self.request("GET", "/api/v1/telemetry")
        self.assertEqual(body["telemetry"]["output"], "TRIPPED")
        self.request("POST", "/api/v1/fault", {"fault": Fault.NONE.value})
        status, body = self.request("GET", "/api/v1/telemetry")
        self.assertEqual(body["telemetry"]["output"], "OFF")

    def test_json_scpi_subset_is_simulator_only_and_resets_output_safe(self):
        status, body = self.request("POST", "/api/v1/scpi", {"command": "*IDN?"})
        self.assertEqual(status, 200)
        self.assertTrue(body["simulation_only"])
        self.assertIn("SOFTWARE_ONLY", body["response"])
        for command in ("VOLT 5", "CURR 1", "OUTP ON"):
            status, _ = self.request("POST", "/api/v1/scpi", {"command": command})
            self.assertEqual(status, 200)
        status, body = self.request("POST", "/api/v1/scpi", {"command": "*RST"})
        self.assertEqual(status, 200)
        status, body = self.request("POST", "/api/v1/scpi", {"command": "OUTP?"})
        self.assertEqual(body["response"], "0")

    def test_home_assistant_discovery_api_is_explicitly_simulation_only(self):
        status, body = self.request("GET", "/api/v1/home-assistant/discovery")
        self.assertEqual(status, 200)
        self.assertTrue(body["simulation_only"])
        self.assertEqual(len(body["entities"]), 5)
        self.assertTrue(all("command_topic" not in item["payload"] for item in body["entities"]))

    def test_sequence_api_is_bounded_simulated_and_stops_output_safely(self):
        steps = [{"voltage_v": 5, "current_a": 1, "duration_ms": 60_000}]
        status, body = self.request("POST", "/api/v1/sequence/start", {"steps": steps})
        self.assertEqual(status, 200)
        self.assertTrue(body["simulation_only"])
        self.assertEqual(body["sequence"]["output"], "ON")
        status, body = self.request("POST", "/api/v1/sequence/pause", {})
        self.assertEqual(status, 200)
        self.assertEqual(body["sequence"]["output"], "OFF")
        status, body = self.request("POST", "/api/v1/sequence/resume", {})
        self.assertEqual(status, 200)
        self.assertEqual(body["sequence"]["output"], "ON")
        status, body = self.request("POST", "/api/v1/sequence/stop", {})
        self.assertEqual(status, 200)
        self.assertEqual(body["sequence"]["status"], "STOPPED")
        self.assertEqual(body["sequence"]["output"], "OFF")

    def test_server_timer_survives_client_disconnect(self):
        self.model.setpoints(5, 1)
        for value in (None, True, 0, -1, 0.5, 14_400_001):
            self.assertEqual(self.request("POST", "/api/v1/output",
                                          {"enabled": True, "auto_off_ms": value})[0], 400)
            self.assertEqual(self.model.output_state.value, "OFF")
        status, _ = self.request("POST", "/api/v1/output", {"enabled": True, "auto_off_ms": 60})
        self.assertEqual(status, 200)
        deadline = time.monotonic() + 2
        while self.model.output_state.value == "ON" and time.monotonic() < deadline:
            time.sleep(0.01)
        self.assertEqual(self.model.output_state.value, "OFF")

    def test_timer_cannot_be_silently_replaced(self):
        self.model.setpoints(5, 1)
        self.addCleanup(self.request, "POST", "/api/v1/output", {"enabled": False})
        self.assertEqual(self.request("POST", "/api/v1/output", {"enabled": True, "auto_off_ms": 60000})[0], 200)
        self.assertEqual(self.request("POST", "/api/v1/output", {"enabled": True})[0], 409)
        remaining = self.request("GET", "/api/v1/telemetry")[1]["auto_off_remaining_ms"]
        self.assertTrue(0 < remaining <= 60000)
        self.assertEqual(self.request("POST", "/api/v1/scpi", {"command": "OUTP OFF"})[0], 200)
        self.assertIsNone(self.request("GET", "/api/v1/telemetry")[1]["auto_off_remaining_ms"])

    def start_steps(self, duration=60_000):
        self.addCleanup(self.request, "POST", "/api/v1/sequence/stop", {})
        steps = [{"voltage_v": 5, "current_a": 1, "duration_ms": duration}]
        status, result = self.request("POST", "/api/v1/sequence/start", {"steps": steps})
        self.assertEqual(status, 200)
        self.assertEqual(result["sequence"]["output"], "ON")

    def test_completion_without_any_browser_or_api_poll(self):
        self.start_steps(50)
        deadline = time.monotonic() + 2
        while self.model.output_state.value == "ON" and time.monotonic() < deadline:
            time.sleep(0.01)
        self.assertEqual(self.model.output_state.value, "OFF")
        self.assertEqual(self.request("GET", "/api/v1/sequence")[1]["sequence"]["status"], "COMPLETE")

    def test_concurrent_sequence_ownership_and_manual_off(self):
        self.start_steps()
        def change(i):
            if i % 2:
                return self.request("POST", "/api/v1/scpi", {"command": "VOLT 8"})[0]
            return self.request("POST", "/api/v1/setpoints", {"voltage_v": 9, "current_a": 1})[0]
        with ThreadPoolExecutor(max_workers=4) as workers:
            self.assertEqual(list(workers.map(change, range(16))), [409] * 16)
        self.assertEqual(self.request("GET", "/api/v1/config")[1]["setpoints"]["voltage_v"], 5)
        self.assertEqual(self.request("POST", "/api/v1/scpi", {"command": "OUTP?"})[1]["response"], "1")
        self.assertEqual(self.request("POST", "/api/v1/scpi", {"command": "OUTP OFF"})[0], 200)
        self.assertEqual(self.request("GET", "/api/v1/sequence")[1]["sequence"]["status"], "STOPPED")
        self.assertEqual(self.model.output_state.value, "OFF")

    def test_paused_sequence_cannot_restart_after_trip_clear_or_reset(self):
        for fault in (Fault.TIMEOUT, Fault.RESTART):
            self.start_steps()
            self.request("POST", "/api/v1/sequence/pause", {})
            self.assertEqual(self.request("POST", "/api/v1/output", {"enabled": True})[0], 409)
            self.request("POST", "/api/v1/fault", {"fault": fault.value})
            self.request("POST", "/api/v1/fault", {"fault": Fault.NONE.value})
            self.assertEqual(self.request("POST", "/api/v1/sequence/resume", {})[0], 400)
            self.assertEqual(self.model.output_state.value, "OFF")

    def test_rejects_ambiguous_or_extreme_values(self):
        for value in (True, "1", 10**500, float("inf")):
            data = {"voltage_v": value, "current_a": 1, "duration_ms": 500}
            self.assertEqual(self.request("POST", "/api/v1/setpoints", data)[0], 400)
            self.assertEqual(self.request("POST", "/api/v1/sequence/start", {"steps": [data]})[0], 400)
        connection = http.client.HTTPConnection(self.host, self.port, timeout=2)
        connection.request("POST", "/api/v1/output", '{"enabled":true,"enabled":false}',
                           {"Content-Type": "application/json"})
        self.assertEqual(connection.getresponse().status, 400)
        connection.close()
        self.assertEqual(self.model.output_state.value, "OFF")

    def test_sequence_api_rejects_out_of_bounds_steps(self):
        status, body = self.request("POST", "/api/v1/sequence/start", {
            "steps": [{"voltage_v": 100, "current_a": 1, "duration_ms": 1000}],
        })
        self.assertEqual(status, 400)
        self.assertIn("limits", body["error"])

    def test_rejects_non_json_and_oversized_request(self):
        status, _ = self.request("POST", "/api/v1/setpoints", {"voltage_v": 1}, "text/plain")
        self.assertEqual(status, 400)
        connection = http.client.HTTPConnection(self.host, self.port, timeout=2)
        connection.request("POST", "/api/v1/setpoints", " " * 5000,
                           {"Content-Type": "application/json", "Content-Length": "5000"})
        response = connection.getresponse()
        self.assertEqual(response.status, 400)
        connection.close()


if __name__ == "__main__":
    unittest.main()
