import hashlib
import tempfile
import unittest
import zipfile
from pathlib import Path

from firmware.scripts.package_dev_artifact import package_dev_artifact, verify_package


class ReadbackTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        self.app = root / "app.bin"
        self.app.write_bytes(b"test application")
        self.ids = ("v5.5.6", "a"*40, "b"*40)
        self.archive, self.checksum, _ = package_dev_artifact(self.app, root, *self.ids)

    def check(self):
        verify_package(self.archive, self.checksum, self.app, *self.ids)

    def test_checks_both_revisions_and_external_input(self):
        self.check()
        with self.assertRaises(ValueError):
            verify_package(self.archive, self.checksum, self.app, "v5.5.6", "b"*40, "a"*40)
        self.app.write_bytes(b"next application")
        with self.assertRaises(ValueError):
            self.check()

    def test_rejects_corrupt_checksum(self):
        self.checksum.write_bytes(b"invalid")
        with self.assertRaises(ValueError):
            self.check()

    def test_rejects_repacked_content_even_with_new_checksum(self):
        with zipfile.ZipFile(self.archive) as z:
            original = {name: z.read(name) for name in z.namelist()}
        for name, replacement in [
            ("manifest.json", original["manifest.json"].replace(b"false", b"true ")),
            ("smartbenchpsu_firmware.bin", b"next application"),
            ("DEVELOPMENT-ONLY.txt", b""),
            ("extra.bin", b"extra"),
        ]:
            with self.subTest(name=name):
                with zipfile.ZipFile(self.archive, "w") as z:
                    for key, value in {**original, name: replacement}.items():
                        z.writestr(key, value)
                digest = hashlib.sha256(self.archive.read_bytes()).hexdigest()
                self.checksum.write_text(f"{digest}  {self.archive.name}\n")
                with self.assertRaises(ValueError):
                    self.check()
