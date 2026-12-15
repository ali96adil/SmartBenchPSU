"""Prepare a private MQTT-only NVS CSV; never connects to the board."""
import argparse
import getpass
import os
from pathlib import Path
import sys
import warnings

from mqtt_profile import encode


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new private CSV outside Git")
    parser.add_argument("--broker", required=True)
    parser.add_argument("--ntp", required=True)
    parser.add_argument("--ca", type=Path, required=True)
    parser.add_argument("--device", default="bench")
    parser.add_argument("--port", type=int, default=8883)
    parser.add_argument("--username", help="MQTT username; password is always read privately")
    args = parser.parse_args()
    output = args.output.expanduser().resolve()
    root = Path(__file__).resolve().parents[2]
    if not sys.stdin.isatty() or not sys.stderr.isatty():
        parser.error("interactive local terminal required")
    if output.is_relative_to(root) or any((p / ".git").exists() for p in output.parents):
        parser.error("output must be outside Git")
    try:
        warnings.simplefilter("error", getpass.GetPassWarning)
        user = args.username or input("MQTT username: ")
        password = getpass.getpass("MQTT password: ")
        if password != getpass.getpass("Confirm MQTT password: "):
            raise ValueError("password mismatch")
        blob = encode(args.broker, args.ntp, args.device, user, password, args.port,
                      args.ca.read_bytes())
        fd = os.open(output, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        with os.fdopen(fd, "wb") as stream:
            stream.write(b"key,type,encoding,value\nsb_home,namespace,,\nmqtt_v1,data,hex2bin," + blob.hex().encode() + b"\n")
            stream.flush()
            os.fsync(stream.fileno())
    except (EOFError, OSError, ValueError, getpass.GetPassWarning):
        parser.error("profile creation failed; check inputs and output path")
    print("Private MQTT profile created. No device was written.")


if __name__ == "__main__":
    main()
