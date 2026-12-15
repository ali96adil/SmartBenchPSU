import csv
import subprocess
import sys
from pathlib import Path
import tempfile
import unittest

from firmware.scripts.home_profile import encode, read_profile, save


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
            save(Path(__file__).resolve().parent / "private", encode("station", "a", "x"*8))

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

    def test_invalid_records_cannot_be_saved(self):
        blob = encode("station", "بيت", "a"*16)
        with tempfile.TemporaryDirectory() as root:
            folder = Path(root) / "private"
            for offset, value in ((0, 2), (1, 3), (2, 33), (3, 64), (4, 255),
                                  (35, 1), (36, 0), (99, 1)):
                bad = bytearray(blob)
                bad[offset] = value
                with self.assertRaises(ValueError):
                    save(folder, bytes(bad))
                self.assertFalse(folder.exists())

    def test_check_and_recover_all_modes(self):
        station = encode("station", "بيت", "SecretRouterKey!")
        ap = encode("private-ap", "PrivateSSID", "SecretBackupKey!")
        with tempfile.TemporaryDirectory() as root:
            for index, pair in enumerate(((station, None), (ap, None), (station, ap))):
                source = save(Path(root) / str(index), *pair)
                self.assertEqual(read_profile(source), pair)
                self.run_cli(True, "check", source)
                dest = source.with_name("copy")
                self.run_cli(True, "recover", source, dest)
                self.run_cli(False, "recover", source, dest)
                self.assertEqual((dest / source.name).read_bytes(), source.read_bytes())

    def run_cli(self, success, *args):
        script = Path(__file__).resolve().parents[1] / "firmware/scripts/home_profile.py"
        result = subprocess.run([sys.executable, script, *args], capture_output=True, timeout=5)
        self.assertEqual(result.returncode, 0 if success else 2)
        for secret in ("بيت", "PrivateSSID", "SecretRouterKey!", "SecretBackupKey!"):
            for token in (secret.encode(), secret.encode().hex().encode()):
                self.assertNotIn(token, result.stdout + result.stderr)

    def test_recover_only_explicit_station_with_damaged_fallback(self):
        station = encode("station", "بيت", "SecretRouterKey!")
        ap = encode("private-ap", "PrivateSSID", "SecretBackupKey!")
        with tempfile.TemporaryDirectory() as root:
            source = save(Path(root) / "input", station, ap)
            original = source.read_bytes()
            damaged = original[:-12] + b"invalid\n"
            source.write_bytes(damaged)
            dest = Path(root) / "copy"
            self.run_cli(False, "check", source)
            self.run_cli(False, "recover", source, dest)
            self.assertFalse(dest.exists())
            self.run_cli(True, "recover", source, dest, "--station-only")
            self.assertEqual(read_profile(dest / source.name), (station, None))
            self.assertEqual(source.read_bytes(), damaged)
            for bad in (original.replace(b"wifi_v1", b"other"), original + b"extra\n",
                        original.replace(b"fallback_v1", b"wifi_v1"),
                        original.replace(station.hex().encode(), ap.hex().encode()),
                        original[:-1], b"x"*1025):
                source.write_bytes(bad)
                for flag in (False, True):
                    with self.assertRaises(ValueError):
                        read_profile(source, station_only=flag)

    def test_check_rejects_symlinks_and_exposed_file(self):
        with tempfile.TemporaryDirectory() as root:
            source = save(Path(root) / "private", encode("station", "a", "x"*8))
            link = Path(root) / "link"
            link.symlink_to(source)
            self.run_cli(False, "check", link)
            source.chmod(0o644)
            self.run_cli(False, "check", source)
