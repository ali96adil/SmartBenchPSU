#!/usr/bin/env python3
"""Create one local ESP-IDF NVS input record. Never talks to a device."""
import argparse
import getpass
import os
from pathlib import Path
import sys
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


def save(directory: Path, record: bytes, fallback: bytes | None = None) -> Path:
    if fallback is not None:
        if (len(record) != 100 or len(fallback) != 100 or record[:2] != bytes((1, 1))
                or fallback[:2] != bytes((1, 2)) or record[36:] == fallback[36:]
                or record[4:36] == fallback[4:36]):
            raise ValueError("Fallback needs its own network name and independent AP passphrase")
    target = directory.expanduser().resolve()
    if target.is_relative_to(Path(__file__).resolve().parents[2]) or any(
        (parent / ".git").exists() for parent in (target, *target.parents)
    ):
        raise ValueError("Choose a new directory outside Git")
    target.mkdir(mode=0o700)
    path = target / "home-private.csv"
    with os.fdopen(os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "w",
                   encoding="ascii", newline="") as stream:
        stream.write("key,type,encoding,value\nsb_home,namespace,,\n")
        stream.write(f"wifi_v1,data,hex2bin,{record.hex()}\n")
        if fallback is not None:
            stream.write(f"fallback_v1,data,hex2bin,{fallback.hex()}\n")
    return path


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("station", "private-ap"))
    parser.add_argument("directory", type=Path, help="new private directory outside Git")
    parser.add_argument("--fallback", action="store_true", help="also prepare a timed private AP")
    args = parser.parse_args()
    if args.fallback and args.mode != "station":
        parser.error("Fallback is only available in station mode")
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
