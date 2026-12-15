"""Summarize SB1 console records from a saved ESP-IDF log or stdin, offline."""
import argparse
from collections import Counter, deque
import json
import re
import sys

BOOT = {"boot_locked", "storage_failed"}
HOME = {
    "profile_unavailable", "init_failed", "task_failed", "direct_ap", "station_start",
    "station_retry", "station_restart", "fallback_end", "http_retry", "ap_http",
    "station_http", "station_lost", "fallback_failed", "fallback_start",
    "station_backoff", "revoked", "service_failed",
}
LINE = re.compile(rb"(?:I \(\d+\) )?(home|smartbenchpsu): SB1 (\d{1,16}) ([a-z_]+)")
COLOR = re.compile(rb"\x1b\[[0-9;]*m")


def summarize(stream):
    """Return the most recent observed boot segment, never the raw log."""
    history = deque(maxlen=32)
    counts = Counter()
    boots = 0
    discarded = 0
    while True:
        line = stream.readline(1025)
        if not line:
            break
        if len(line) > 1024:
            while line and not line.endswith(b"\n"):
                line = stream.readline(1025)
            continue
        match = LINE.fullmatch(COLOR.sub(b"", line).rstrip(b"\r\n"))
        if not match:
            continue
        component, stamp, name = match.groups()
        name = name.decode("ascii")
        if name not in (BOOT if component == b"smartbenchpsu" else HOME):
            continue
        ms = int(stamp)
        if name == "boot_locked":
            boots += 1
            history.clear()
            counts.clear()
            discarded = 0
        elif history and ms < history[-1]["ms"]:
            discarded += 1
            continue
        counts[name] += 1
        history.append({"ms": ms, "event": name})
    if not history:
        raise ValueError("No recognized console events")
    return {"boots_seen": boots, "partial": not boots, "out_of_order": discarded,
            "last_event": history[-1]["event"], "counts": dict(counts),
            "recent": list(history), "physical_output": None}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file", nargs="?", default="-", help="saved console log, or - for stdin")
    args = parser.parse_args()
    try:
        if args.file == "-":
            report = summarize(sys.stdin.buffer)
        else:
            with open(args.file, "rb") as stream:
                report = summarize(stream)
    except (OSError, ValueError):
        parser.error("Cannot read log or no recognized SB1 events")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
