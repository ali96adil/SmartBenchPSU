#!/usr/bin/env python3
"""Create a development-only ESP32-S3 app package with provenance hashes."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import zipfile
from pathlib import Path


DEVELOPMENT_NOTICE = (
    "SMARTBENCHPSU DEVELOPMENT BUILD — NOT FOR FLASHING OR HARDWARE USE.\n"
    "This package proves only that a software build completed. It has not been "
    "physically qualified, is not a release, and is not approved to control any "
    "power supply.\n"
)


def _zip_write(archive: zipfile.ZipFile, name: str, data: bytes) -> None:
    info = zipfile.ZipInfo(name, date_time=(1980, 1, 1, 0, 0, 0))
    info.compress_type = zipfile.ZIP_DEFLATED
    info.external_attr = 0o100644 << 16
    archive.writestr(info, data)


def package_dev_artifact(
    binary_path: Path, output_dir: Path, idf_version: str, commit: str, build_commit: str | None = None
) -> tuple[Path, Path, dict[str, object]]:
    if not re.fullmatch(r"[0-9a-fA-F]{7,64}", commit):
        raise ValueError("commit must be a hexadecimal Git object ID")
    build_revision = build_commit or commit
    if not re.fullmatch(r"[0-9a-fA-F]{7,64}", build_revision):
        raise ValueError("build commit must be a hexadecimal Git object ID")
    version = idf_version.strip()
    if not version or any(ord(ch) < 32 for ch in version):
        raise ValueError("ESP-IDF version is missing or invalid")

    binary = Path(binary_path).read_bytes()
    if not binary:
        raise ValueError("firmware binary is empty")

    output_dir = Path(output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    artifact_name = f"smartbenchpsu-development-only-{commit[:12].lower()}.zip"
    archive_path = output_dir / artifact_name
    binary_hash = hashlib.sha256(binary).hexdigest()
    manifest: dict[str, object] = {
        "artifact_kind": "development-only",
        "flash_approved": False,
        "hardware_qualification": "not-performed",
        "target": "esp32s3",
        "esp_idf_version": version,
        "source_commit": commit.lower(),
        "build_commit": build_revision.lower(),
        "application_binary": {
            "name": "smartbenchpsu_firmware.bin",
            "size_bytes": len(binary),
            "sha256": binary_hash,
        },
    }
    manifest_bytes = (
        json.dumps(manifest, indent=2, sort_keys=True) + "\n"
    ).encode()

    with zipfile.ZipFile(archive_path, "w") as archive:
        _zip_write(archive, "smartbenchpsu_firmware.bin", binary)
        _zip_write(archive, "manifest.json", manifest_bytes)
        _zip_write(
            archive, "DEVELOPMENT-ONLY.txt", DEVELOPMENT_NOTICE.encode()
        )

    archive_hash = hashlib.sha256(archive_path.read_bytes()).hexdigest()
    checksum_path = output_dir / f"{artifact_name}.sha256"
    checksum_path.write_text(
        f"{archive_hash}  {artifact_name}\n", encoding="ascii"
    )
    return archive_path, checksum_path, manifest


def verify_package(archive: Path, checksum: Path, binary: Path, version: str,
                   source: str, build: str) -> None:
    """Read back the local build against its inputs, without extracting files."""
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    if checksum.read_bytes() != f"{digest}  {archive.name}\n".encode("ascii"):
        raise ValueError("development archive checksum mismatch")
    app = binary.read_bytes()
    if not app:
        raise ValueError("empty development application")
    expected = {
        "artifact_kind": "development-only",
        "flash_approved": False,
        "hardware_qualification": "not-performed",
        "target": "esp32s3",
        "esp_idf_version": version.strip(),
        "source_commit": source.lower(),
        "build_commit": build.lower(),
        "application_binary": {
            "name": "smartbenchpsu_firmware.bin",
            "size_bytes": len(app),
            "sha256": hashlib.sha256(app).hexdigest(),
        },
    }
    files = {
        "smartbenchpsu_firmware.bin": app,
        "manifest.json": (json.dumps(expected, indent=2, sort_keys=True) + "\n").encode(),
        "DEVELOPMENT-ONLY.txt": DEVELOPMENT_NOTICE.encode(),
    }
    with zipfile.ZipFile(archive) as package:
        if sorted(package.namelist()) != sorted(files):
            raise ValueError("unexpected development package members")
        for name, data in files.items():
            if package.getinfo(name).file_size != len(data) or package.read(name) != data:
                raise ValueError(f"development package mismatch in {name}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--idf-version", required=True)
    parser.add_argument("--commit", required=True)
    parser.add_argument("--build-commit")
    args = parser.parse_args()
    archive, checksum, manifest = package_dev_artifact(
        args.binary, args.output_dir, args.idf_version, args.commit, args.build_commit
    )
    verify_package(archive, checksum, args.binary, args.idf_version,
                   args.commit, args.build_commit or args.commit)
    print("Verified archive, source and build revisions, development flags and app bytes")
    print(f"Development-only package: {archive}")
    print(f"Package SHA256 file: {checksum}")
    print(f"App SHA256: {manifest['application_binary']['sha256']}")


if __name__ == "__main__":
    main()
