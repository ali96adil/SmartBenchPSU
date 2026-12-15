"""Check the final ESP application, including linker retention of UI data."""
from pathlib import Path
import sys


def verify(image: bytes) -> None:
    root = Path(__file__).resolve().parents[1] / "main" / "dashboard"
    for extension in ("html", "css", "js"):
        asset = root / ("diagnostics." + extension)
        content = asset.read_bytes()
        if not content or b"\0" in content or content + b"\0" not in image:
            raise ValueError(f"missing or altered embedded asset: {asset.name}")
    if b"/api/v1/output" in image or b"/api/v1/sequence/start" in image:
        raise ValueError("unexpected simulator control route in firmware")


if __name__ == "__main__":
    verify(Path(sys.argv[1]).read_bytes())
    print("Verified all three read-only dashboard assets in the ESP application")
