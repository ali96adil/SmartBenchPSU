import io
import json
from pathlib import Path
import re
import unittest

from firmware.scripts.home_log import BOOT, HOME, summarize


class HomeLogTests(unittest.TestCase):
    def test_events_match_firmware(self):
        main = Path(__file__).resolve().parents[1] / "firmware/main"
        names = set()
        for call in re.findall(r'report\(([^;]+)\);', (main / "home.cpp").read_text()):
            names.update(re.findall(r'"([a-z_]+)"', call))
        self.assertEqual(names, HOME)
        self.assertEqual(set(re.findall(r'SB1 %llu ([a-z_]+)', (main / "app_main.cpp").read_text())), BOOT)

    def test_new_boot_resets_previous_results(self):
        report = summarize(io.BytesIO(
            b"I (55) smartbenchpsu: SB1 55 boot_locked\n"
            b"I (1234) home: SB1 1234 station_http\n"
            b"\x1b[0;32mI (42) smartbenchpsu: SB1 42 boot_locked\x1b[0m\r\n"
            b"I (45) home: SB1 45 profile_unavailable\n"
            b"I (46) home: SB1 43 station_http\n"))
        self.assertEqual(report["boots_seen"], 2)
        self.assertFalse(report["partial"])
        self.assertEqual(report["last_event"], "profile_unavailable")
        self.assertEqual(report["out_of_order"], 1)
        self.assertNotIn("station_http", report["counts"])
        self.assertIsNone(report["physical_output"])

    def test_private_and_unrecognized_text_is_never_forwarded(self):
        data = (b"wifi: SecretName\nI (2) home: SB1 3 password\n"
                b"home: SB1 1 station_http SecretName\n"
                b"home: SB1 2 boot_locked\n" + b"x"*1025 + b"home: SB1 2 revoked\n")
        with self.assertRaises(ValueError):
            summarize(io.BytesIO(data))
        report = summarize(io.BytesIO(data + b"home: SB1 30 station_retry\n"*50))
        self.assertTrue(report["partial"])
        self.assertEqual(len(report["recent"]), 32)
        self.assertEqual(report["counts"], {"station_retry": 50})
        self.assertNotIn("SecretName", json.dumps(report))
