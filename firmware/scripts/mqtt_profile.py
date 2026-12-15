"""Prepare private NVS input for direct ESP diagnostics. No network or flash access."""
import argparse
import getpass
import os
from pathlib import Path
import re
import ssl
import struct
import sys
import tempfile
import warnings
if __package__:
    from . import home_profile as home
else:
    import home_profile as home


def encode(host, clock, device, user, password, port, ca):
    for name in (host, clock):
        if not 1 <= len(name) <= 127 or not all(
                re.fullmatch(r"[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?", label)
                for label in name.split(".")):
            raise ValueError("invalid broker or NTP host")
    if not re.fullmatch("[a-z0-9_]{1,32}", device) or not 1 <= port <= 65535:
        raise ValueError("invalid identifier or port")
    if not re.fullmatch("[ -~]{1,64}", user) or not re.fullmatch("[ -~]{1,128}", password):
        raise ValueError("use printable ASCII credentials")
    if (len(ca) > 3072 or not ca.startswith(b"-----BEGIN CERTIFICATE-----") or
            ca.count(b"-----BEGIN") != 1 or not ca.strip().endswith(b"-----END CERTIFICATE-----")):
        raise ValueError("expected a single PEM certificate")
    ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT).load_verify_locations(cadata=ca.decode("ascii"))
    return struct.pack(">BH128s128s33s65s129s3073s", 1, port, host.encode(), clock.encode(),
                       device.encode(), user.encode(), password.encode(), ca)


def save(source, directory, blob):
    primary, fallback = home.read_profile(source)
    if primary[1] != 1 or len(blob) != 3559:
        raise ValueError("requires station profile")
    dest = directory.expanduser().resolve()
    if dest.is_relative_to(Path(__file__).resolve().parents[2]) or any(
            (p / ".git").exists() for p in (dest, *dest.parents)):
        raise ValueError("choose a new private directory outside Git")
    dest.mkdir(mode=0o700)
    with tempfile.NamedTemporaryFile(dir=dest) as f:
        f.write(home.HEADER + home.PRIMARY + primary.hex().encode() + b"\n")
        if fallback:
            f.write(home.FALLBACK + fallback.hex().encode() + b"\n")
        f.write(b"mqtt_v1,data,hex2bin," + blob.hex().encode() + b"\n")
        f.flush()
        os.fsync(f.fileno())
        os.link(f.name, dest / "mqtt-private.csv")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path)
    p.add_argument("directory", type=Path)
    p.add_argument("--broker", required=True)
    p.add_argument("--ntp", required=True)
    p.add_argument("--ca", required=True, type=Path)
    p.add_argument("--device", default="bench")
    p.add_argument("--port", type=int, default=8883)
    a = p.parse_args()
    if not sys.stdin.isatty() or not sys.stderr.isatty():
        p.error("interactive local terminal required")
    try:
        warnings.simplefilter("error", getpass.GetPassWarning)
        blob = encode(a.broker, a.ntp, a.device, input("MQTT username: "),
                      getpass.getpass("MQTT password: "), a.port, a.ca.read_bytes())
        save(a.source, a.directory, blob)
    except (EOFError, OSError, ValueError, getpass.GetPassWarning):
        p.error("check source permissions, broker settings, certificate and destination")
    print("Created mqtt-private.csv. Contains recoverable secrets. Keep outside Git.")
