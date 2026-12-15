"""Create a development-only OTA verification fixture with an external P-256 key."""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import subprocess


def manifest(image: Path, board: str, version: int) -> bytes:
    if not re.fullmatch(r"[A-Za-z0-9._-]{1,32}", board) or not 0 < version <= 0xffffffff:
        raise ValueError("Invalid board identifier or version")
    size = 0
    digest = hashlib.sha256()
    with image.open("rb") as stream:
        while block := stream.read(65536):
            size += len(block)
            digest.update(block)
    if not 0 < size <= 0xffffffff:
        raise ValueError("Invalid image size")
    return struct.pack(">8s8s32sII32s", b"SBPSU01\x00", b"esp32s3", board.encode("ascii"),
                       version, size, digest.digest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--board", required=True)
    parser.add_argument("--version", type=int, required=True)
    parser.add_argument("--key", type=Path, required=True)
    args = parser.parse_args()
    data = manifest(args.image, args.board, args.version)
    sig = subprocess.run(["openssl", "dgst", "-sha256", "-sign", str(args.key.resolve())],
                         input=data, check=True, stdout=subprocess.PIPE).stdout
    args.directory.mkdir(mode=0o700)
    (args.directory / "header.bin").write_bytes(data)
    (args.directory / "signature.der").write_bytes(sig)


if __name__ == "__main__":
    main()
