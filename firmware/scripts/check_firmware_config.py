#!/usr/bin/env python3
"""Verify safety-critical ESP-IDF options in the generated sdkconfig."""

from __future__ import annotations

import sys
from pathlib import Path

REQUIRED_OPTIONS = {
    "CONFIG_IDF_TARGET": "esp32s3",
    "CONFIG_ESP_TASK_WDT_INIT": "y",
    "CONFIG_ESP_TASK_WDT_PANIC": "y",
    "CONFIG_ESP_TASK_WDT_TIMEOUT_S": "5",
    "CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU0": "y",
    "CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU1": "y",
    "CONFIG_FREERTOS_HZ": "100",
}


def check_sdkconfig(path: Path) -> list[str]:
    values: dict[str, str] = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.startswith("# ") and line.endswith(" is not set"):
            values[line[2 : -len(" is not set")]] = "n"
        elif line.startswith("CONFIG_") and "=" in line:
            key, value = line.split("=", maxsplit=1)
            values[key] = value.strip('"')

    return [
        f"{key}: expected {expected!r}, got {values.get(key, '<missing>')!r}"
        for key, expected in REQUIRED_OPTIONS.items()
        if values.get(key) != expected
    ]


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: check_firmware_config.py PATH_TO_SDKCONFIG", file=sys.stderr)
        return 2
    path = Path(sys.argv[1])
    failures = check_sdkconfig(path)
    if failures:
        print("Generated ESP-IDF configuration is unsafe:", file=sys.stderr)
        print("\n".join(failures), file=sys.stderr)
        return 1
    print(f"Required watchdog and FreeRTOS options verified in {path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
