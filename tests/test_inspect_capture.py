import unittest

from simulator.smartbenchpsu.inspect_capture import inspect_pair
from simulator.smartbenchpsu.modbus import append_crc, make_read_holding_registers


def response(model=5005, protection=1, address=1):
    words = (1200, 1000, 1200, 265, 316, 2400, 0, protection, 9, 2, 3, model, 14)
    data = b"".join(word.to_bytes(2, "big") for word in words)
    return append_crc(bytes((address, 3, len(data))) + data).hex()


class CaptureTests(unittest.TestCase):
    request = "01 03 00 00 00 0D 84 0F"

    def test_separates_reported_and_calculated_hypotheses(self):
        report = inspect_pair(self.request, response())
        self.assertFalse(report["hardware_qualified"])
        self.assertEqual(report["firmware_raw"], 14)
        self.assertEqual(report["reported_power_candidates_w"], {"0.1": "31.6", "0.01": "3.16"})
        self.assertEqual([v["current_a"] for v in report["current_hypotheses"]], ["0.265", "2.65"])
        self.assertEqual(report["current_hypotheses"][0]["derived_power_w"], "3.18000")
        self.assertIsNone(report["candidate_output_enabled"])
        self.assertEqual(report["candidate_mode"], "unknown")

    def test_full_protection_word(self):
        for raw, expected in ((1, "over_voltage"), (256, "unknown"), (257, "unknown")):
            report = inspect_pair(self.request, response(protection=raw))
            self.assertEqual(report["protection_raw"], raw)
            self.assertEqual(report["candidate_protection"], expected)

    def test_requires_matching_status_pair(self):
        for request in ("01", "xx", "00" * 70, self.request[:-2] + "FF",
                        make_read_holding_registers(1, 1, 13).hex(),
                        make_read_holding_registers(1, 0, 12).hex(),
                        append_crc(bytes.fromhex("01060000000d")).hex()):
            with self.subTest(request=request), self.assertRaises(ValueError):
                inspect_pair(request, response())
        for reply in (response(5020), response(address=2), response()[:-2],
                      append_crc(bytes.fromhex("018302")).hex(), response() + "00"):
            with self.subTest(reply=reply), self.assertRaises(ValueError):
                inspect_pair(self.request, reply)

    def test_read_range_boundary(self):
        self.assertEqual(len(make_read_holding_registers(1, 65535, 1)), 8)
        with self.assertRaises(ValueError):
            make_read_holding_registers(1, 65535, 2)
