"""Compare provisional DPS5005 interpretations using supplied hex only."""

import argparse
from decimal import Decimal
import json

from .modbus import ProtocolError, decode_read_holding_registers, verify_frame
from .reference_profile import STATUS_REGISTER_COUNT, decode_status_registers


def _frame(text: str) -> bytes:
    if not isinstance(text, str) or not 1 <= len(text) <= 128:
        raise ValueError("expected 1..128 hex text characters")
    return bytes.fromhex(text)


def inspect_pair(request_hex: str, response_hex: str) -> dict:
    """Check both frames. An FC03 response alone carries no starting offset."""
    request = verify_frame(_frame(request_hex))
    if len(request) != 6 or request[1:] != bytes((3, 0, 0, 0, STATUS_REGISTER_COUNT)):
        raise ProtocolError("expected FC03 for the complete status block at offset zero")
    address = request[0]
    words = decode_read_holding_registers(_frame(response_hex), address, STATUS_REGISTER_COUNT)
    data = decode_status_registers(words, address)
    volts = Decimal(words[2]).scaleb(-2)
    currents = [Decimal(words[3]).scaleb(exp) for exp in (-3, -2)]
    return {
        "evidence": "offline_unverified_pair",
        "hardware_qualified": False,
        "address": address,
        "model_code": data.model_code,
        "firmware_raw": data.firmware_raw,
        "registers_raw": list(words),
        "candidate_voltage_v": str(volts),
        "current_hypotheses": [
            {"amps_per_count": scale, "current_a": str(amps),
             "derived_power_w": str(volts * amps)}
            for scale, amps in zip(("0.001", "0.01"), currents)
        ],
        "reported_power_raw": words[4],
        "reported_power_candidates_w": {
            scale: str(Decimal(words[4]) * Decimal(scale)) for scale in ("0.1", "0.01")
        },
        "candidate_output_enabled": data.output_enabled,
        "protection_raw": words[7],
        "candidate_protection": data.protection.value,
        "candidate_mode": data.mode.value,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("request_hex")
    parser.add_argument("response_hex")
    args = parser.parse_args()
    try:
        report = inspect_pair(args.request_hex, args.response_hex)
    except ValueError as exc:
        parser.error(str(exc))
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
