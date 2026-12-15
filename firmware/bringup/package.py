#!/usr/bin/env python3
"""Copy first-boot build files into a new local review directory. Never flashes."""

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new directory outside the repository")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    build = root / "firmware/bringup/build"
    output = args.output.expanduser().resolve()
    if output == root or root in output.parents:
        parser.error("output must be outside the repository")
    config = json.loads((build / "flasher_args.json").read_text())
    files = {"0x0": "bootloader/bootloader.bin",
             "0x8000": "partition_table/partition-table.bin",
             "0x10000": "smartbenchpsu_bringup.bin"}
    if (config["flash_files"] != files or config["flash_settings"] !=
            {"flash_mode": "dio", "flash_size": "8MB", "flash_freq": "80m"}):
        parser.error("unexpected flash layout or settings")
    limits = {"0x0": 0x8000, "0x8000": 0x1000, "0x10000": 0x300000}
    entries = []
    for offset, name in files.items():
        data = (build / name).read_bytes()
        if not 0 < len(data) <= limits[offset]:
            parser.error(f"invalid size for {name}")
        entries.append({"offset": offset, "file": Path(name).name,
                        "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()})
    status = subprocess.check_output(["git", "status", "--porcelain"], cwd=root, text=True)
    if status.strip():
        parser.error("commit source changes before packaging")
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=root, text=True).strip()
    project = json.loads((build / "project_description.json").read_text())
    if project["target"] != "esp32s3" or project["project_version"] != revision[:7]:
        parser.error("reconfigure and rebuild from the current clean commit")
    output.mkdir(parents=True, exist_ok=False)
    for name in files.values():
        shutil.copyfile(build / name, output / Path(name).name)
    manifest = {"target": "esp32s3", "source_revision": revision,
                "idf_version": "v5.5.6", "flash_approved": False,
                "flash_settings": config["flash_settings"], "files": entries}
    (output / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")


if __name__ == "__main__":
    main()
