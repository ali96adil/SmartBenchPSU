import tempfile
import unittest
from pathlib import Path

from firmware.scripts.check_firmware_config import REQUIRED_OPTIONS, check_sdkconfig


VALID_SDKCONFIG = """\
CONFIG_ESP_TASK_WDT_INIT=y
CONFIG_ESP_TASK_WDT_PANIC=y
CONFIG_ESP_TASK_WDT_TIMEOUT_S=5
CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU0=y
CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU1=y
CONFIG_FREERTOS_HZ=100
CONFIG_IDF_TARGET="esp32s3"
"""


class FirmwareConfigTests(unittest.TestCase):
    def check_text(self, text: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "sdkconfig"
            path.write_text(text, encoding="utf-8")
            return check_sdkconfig(path)

    def test_accepts_required_watchdog_and_tick_settings(self) -> None:
        self.assertEqual(self.check_text(VALID_SDKCONFIG), [])

    def test_rejects_disabled_panic(self) -> None:
        config = VALID_SDKCONFIG.replace(
            "CONFIG_ESP_TASK_WDT_PANIC=y", "# CONFIG_ESP_TASK_WDT_PANIC is not set"
        )
        self.assertIn("CONFIG_ESP_TASK_WDT_PANIC", "\n".join(self.check_text(config)))

    def test_rejects_each_changed_required_option(self) -> None:
        lines = VALID_SDKCONFIG.splitlines()
        for key, expected in REQUIRED_OPTIONS.items():
            with self.subTest(option=key):
                if key == "CONFIG_IDF_TARGET":
                    replacement = f'{key}="esp32"'
                elif expected == "y":
                    replacement = f"{key}=n"
                else:
                    replacement = f"{key}={int(expected) + 1}"
                original = next(line for line in lines if line.startswith(f"{key}="))
                config = "\n".join(
                    replacement if line == original else line for line in lines
                )
                failures = "\n".join(self.check_text(config))
                self.assertIn(key, failures)

    def test_rejects_non_esp32s3_target(self) -> None:
        config = VALID_SDKCONFIG.replace(
            'CONFIG_IDF_TARGET="esp32s3"', 'CONFIG_IDF_TARGET="esp32"'
        )
        self.assertIn("CONFIG_IDF_TARGET", "\n".join(self.check_text(config)))

    def test_rejects_missing_or_changed_timeout_and_tick(self) -> None:
        config = VALID_SDKCONFIG.replace("CONFIG_ESP_TASK_WDT_TIMEOUT_S=5", "")
        config = config.replace("CONFIG_FREERTOS_HZ=100", "CONFIG_FREERTOS_HZ=1000")
        failures = "\n".join(self.check_text(config))
        self.assertIn("CONFIG_ESP_TASK_WDT_TIMEOUT_S", failures)
        self.assertIn("CONFIG_FREERTOS_HZ", failures)


if __name__ == "__main__":
    unittest.main()
