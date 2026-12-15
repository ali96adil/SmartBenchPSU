from pathlib import Path
import unittest

from firmware.scripts.check_dashboard import verify


class DashboardImageTests(unittest.TestCase):
    def test_missing_and_control_assets_rejected(self):
        root = Path(__file__).resolve().parents[1] / "firmware" / "main" / "dashboard"
        assets = [(root / ("diagnostics." + ext)).read_bytes() + b"\0"
                  for ext in ("html", "css", "js")]
        image = b"".join(assets)
        verify(image)
        for part in assets:
            with self.assertRaises(ValueError):
                verify(image.replace(part, b""))
        with self.assertRaises(ValueError):
            verify(image + b"/api/v1/output")
