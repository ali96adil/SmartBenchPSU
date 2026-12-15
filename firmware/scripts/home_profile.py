#!/usr/bin/env python3
"""Create, check or recover local ESP-IDF NVS input. Never talks to a device."""
import argparse
import getpass
import os
from pathlib import Path
import stat
import sys
import tempfile
import warnings


def encode(mode: str, ssid: str, password: str) -> bytes:
    if mode not in ("station", "private-ap"):
        raise ValueError("Choose station or private-ap")
    name = ssid.encode("utf-8")
    if not 1 <= len(name) <= 32 or any(b < 32 or b == 127 for b in name):
        raise ValueError("Use an SSID of 1 to 32 UTF-8 bytes without control characters")
    minimum = 16 if mode == "private-ap" else 8
    if not minimum <= len(password) <= 63 or any(not 32 <= ord(c) <= 126 for c in password):
        raise ValueError(f"Use {minimum} to 63 printable ASCII passphrase characters")
    key = password.encode("ascii")
    header = bytes((1, 1 if mode == "station" else 2, len(name), len(key)))
    return header + name.ljust(32, b"\0") + key.ljust(64, b"\0")


HEADER = b"key,type,encoding,value\nsb_home,namespace,,\n"
PRIMARY = b"wifi_v1,data,hex2bin,"
FALLBACK = b"fallback_v1,data,hex2bin,"


def validate(record: bytes, fallback: bytes | None = None) -> None:
    for blob in (record,) if fallback is None else (record, fallback):
        if len(blob) != 100 or blob[1] not in (1, 2):
            raise ValueError("Invalid home profile")
        mode = "station" if blob[1] == 1 else "private-ap"
        try:
            name = blob[4:4 + blob[2]].decode("utf-8")
            key = blob[36:36 + blob[3]].decode("ascii")
            canonical = encode(mode, name, key)
        except ValueError:
            raise ValueError("Invalid home profile") from None
        if blob != canonical:
            raise ValueError("Invalid home profile")
    if fallback is not None and (
        record[1] != 1 or fallback[1] != 2 or record[36:] == fallback[36:]
        or record[4:36] == fallback[4:36]
    ):
        raise ValueError("Fallback needs its own network name and independent AP passphrase")


def parse_row(row: bytes, prefix: bytes) -> bytes:
    if not row.startswith(prefix):
        raise ValueError("Unexpected profile row")
    value = row[len(prefix):]
    if len(value) != 200 or any(c not in b"0123456789abcdefABCDEF" for c in value):
        raise ValueError("Invalid profile encoding")
    return bytes.fromhex(value.decode("ascii"))


def read_profile(path: Path, *, station_only: bool = False) -> tuple[bytes, bytes | None]:
    # Bound reads and refuse symbolic links, pipes and other special files.
    with os.fdopen(os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK), "rb") as stream:
        info = os.fstat(stream.fileno())
        if not stat.S_ISREG(info.st_mode) or info.st_mode & 0o077:
            raise ValueError("Use a private regular file accessible only to its owner")
        data = stream.read(1025)
    if len(data) > 1024 or not data.startswith(HEADER) or not data.endswith(b"\n"):
        raise ValueError("Invalid profile file")
    rows = data[len(HEADER):-1].split(b"\n")
    if len(rows) not in (1, 2):
        raise ValueError("Unexpected number of records")
    record = parse_row(rows[0], PRIMARY)
    fallback = None
    if station_only:
        if record[1] != 1 or len(rows) != 2 or not rows[1].startswith(FALLBACK):
            raise ValueError("Station recovery requires a station and a fallback row")
    elif len(rows) == 2:
        fallback = parse_row(rows[1], FALLBACK)
    validate(record, fallback)
    return record, fallback


def save(directory: Path, record: bytes, fallback: bytes | None = None) -> Path:
    validate(record, fallback)
    target = directory.expanduser().resolve()
    if target.is_relative_to(Path(__file__).resolve().parents[2]) or any(
        (parent / ".git").exists() for parent in (target, *target.parents)
    ):
        raise ValueError("Choose a new directory outside Git")
    target.mkdir(mode=0o700)
    path = target / "home-private.csv"
    # Publish only a complete file, without ever replacing an existing one.
    with tempfile.NamedTemporaryFile(dir=target) as stream:
        stream.write(HEADER)
        stream.write(PRIMARY + record.hex().encode("ascii") + b"\n")
        if fallback is not None:
            stream.write(FALLBACK + fallback.hex().encode("ascii") + b"\n")
        stream.flush()
        os.fsync(stream.fileno())
        os.link(stream.name, path)
    return path


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="mode", required=True)
    for mode in ("station", "private-ap", "check", "recover"):
        command = commands.add_parser(mode)
        if mode in ("check", "recover"):
            command.add_argument("source", type=Path, help="private home-private.csv")
        if mode != "check":
            command.add_argument("directory", type=Path, help="new private directory outside Git")
        if mode == "station":
            command.add_argument("--fallback", action="store_true", help="also prepare a timed private AP")
        if mode == "recover":
            command.add_argument("--station-only", action="store_true",
                                 help="discard a damaged or unwanted fallback row")
    args = parser.parse_args()
    if args.mode in ("check", "recover"):
        try:
            record, fallback = read_profile(args.source, station_only=getattr(args, "station_only", False))
            if args.mode == "recover":
                save(args.directory, record, fallback)
        except (ValueError, OSError):
            parser.error("Check private file permissions, profile format and destination")
        mode = "station" if record[1] == 1 else "private-ap"
        print("Recovered private copy." if args.mode == "recover" else "Valid profile format.",
              mode, "with fallback" if fallback else "without fallback")
        return
    if not sys.stdin.isatty() or not sys.stderr.isatty():
        parser.error("Use an interactive local terminal")
    try:
        warnings.simplefilter("error", getpass.GetPassWarning)
        ssid = input("Wi-Fi name: ")
        prompt = "New independent AP passphrase" if args.mode == "private-ap" else "Router passphrase"
        password = getpass.getpass(prompt + ": ")
        if password != getpass.getpass("Confirm passphrase: "):
            parser.error("Passphrases do not match")
        record = encode(args.mode, ssid, password)
        fallback = None
        if args.fallback:
            alt = input("Independent fallback network name: ")
            key = getpass.getpass("New fallback passphrase: ")
            if key != getpass.getpass("Confirm fallback passphrase: "):
                parser.error("Passphrases do not match")
            fallback = encode("private-ap", alt, key)
        save(args.directory, record, fallback)
    except (OSError, EOFError, getpass.GetPassWarning):
        parser.error("Cannot safely read input or create a new private directory")
    except ValueError as exc:
        parser.error(str(exc))
    print("Created home-private.csv. Sensitive plaintext-equivalent input. Keep private.")


if __name__ == "__main__":
    main()
