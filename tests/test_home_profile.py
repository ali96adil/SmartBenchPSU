import csv
from pathlib import Path
import tempfile
import unittest

from firmware.scripts.home_profile import encode, save


class HomeProfileTests(unittest.TestCase):
    def test_station_layout(self):
        blob = encode("station", "بيتي", "x" * 8)
        self.assertEqual(len(blob), 100)
        self.assertEqual(blob[:4], bytes((1, 1, 8, 8)))
        self.assertEqual(blob[4:36].rstrip(b"\0").decode(), "بيتي")
        self.assertEqual(blob[36:], b"x"*8 + bytes(56))

    def test_private_ap_layout_and_bounds(self):
        blob = encode("private-ap", "a"*32, "x"*63)
        self.assertEqual(blob[:4], bytes((1, 2, 32, 63)))
        self.assertEqual(blob[-1], 0)
        for mode, name, key in [
            ("other", "a", "x"*16), ("private-ap", "a", "x"*15),
            ("station", "", "x"*8), ("station", "a\0", "x"*8),
            ("station", "ب"*17, "x"*8), ("station", "a", "x"*7),
            ("station", "a", "x"*64), ("station", "a", "x"*8+"\n"),
        ]:
            with self.assertRaises(ValueError):
                encode(mode, name, key)

    def test_local_nvs_csv_private_and_no_overwrite(self):
        record = encode("private-ap", "a,b", "x"*16)
        with tempfile.TemporaryDirectory() as root:
            folder = Path(root) / "private"
            path = save(folder, record)
            self.assertEqual(path.stat().st_mode & 0o077, 0)
            self.assertEqual(folder.stat().st_mode & 0o077, 0)
            with path.open() as stream:
                rows = list(csv.reader(stream))
            self.assertEqual(rows[1], ["sb_home", "namespace", "", ""])
            self.assertEqual(rows[2][:3], ["wifi_v1", "data", "hex2bin"])
            self.assertEqual(bytes.fromhex(rows[2][3]), record)
            with self.assertRaises(FileExistsError):
                save(folder, record)
            (Path(root) / ".git").mkdir()
            with self.assertRaises(ValueError):
                save(Path(root) / "other", record)

    def test_checkout_rejected(self):
        with self.assertRaises(ValueError):
            save(Path(__file__).resolve().parent / "private", bytes(100))

    def test_opt_in_fallback_requires_new_ssid_and_new_key(self):
        primary = encode("station", "router", "a"*16)
        with tempfile.TemporaryDirectory() as root:
            folder = Path(root) / "private"
            for name, key in (("router", "b"*16), ("other", "a"*16)):
                with self.assertRaises(ValueError):
                    save(folder, primary, encode("private-ap", name, key))
                self.assertFalse(folder.exists())
            alt = encode("private-ap", "other", "b"*16)
            path = save(folder, primary, alt)
            with path.open() as stream:
                rows = list(csv.reader(stream))
            self.assertEqual(rows[-1], ["fallback_v1", "data", "hex2bin", alt.hex()])
