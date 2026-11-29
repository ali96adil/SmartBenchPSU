"""Small, dependency-free Modbus RTU framing helpers.

Register semantics are intentionally absent: the DPS5005 register map and
COMM pin roles have not been verified on the user's hardware.
"""

from __future__ import annotations


class ProtocolError(ValueError):
    """Raised when a Modbus RTU frame is malformed or has a bad CRC."""


def crc16_modbus(data: bytes) -> int:
    """Return the Modbus CRC-16 value (wire order is low byte first)."""
    crc = 0xFFFF
    for octet in data:
        crc ^= octet
        for _ in range(8):
            crc = (crc >> 1) ^ (0xA001 if crc & 1 else 0)
    return crc


def append_crc(payload: bytes) -> bytes:
    crc = crc16_modbus(payload)
    return payload + bytes((crc & 0xFF, crc >> 8))


def verify_frame(frame: bytes) -> bytes:
    """Return payload after checking the trailing low-byte-first CRC."""
    if len(frame) < 4:
        raise ProtocolError("RTU frame must contain address, function and CRC")
    payload, received = frame[:-2], frame[-2:]
    expected = crc16_modbus(payload)
    actual = received[0] | (received[1] << 8)
    if actual != expected:
        raise ProtocolError(f"CRC mismatch: received 0x{actual:04X}, expected 0x{expected:04X}")
    return payload


def make_read_holding_registers(address: int, start: int, count: int) -> bytes:
    """Build function 0x03 request; does not imply device register support."""
    for name, value, maximum in (
        ("address", address, 247),
        ("start", start, 0xFFFF),
        ("count", count, 125),
    ):
        if not isinstance(value, int) or isinstance(value, bool) or value < 0 or value > maximum:
            raise ValueError(f"{name} out of range")
    if address == 0 or count == 0:
        raise ValueError("unicast address and register count must be non-zero")
    payload = bytes((address, 0x03, start >> 8, start & 0xFF, count >> 8, count & 0xFF))
    return append_crc(payload)


def decode_read_holding_registers(frame: bytes, address: int, count: int) -> tuple[int, ...]:
    """Validate and decode a generic function-03 response; no register meanings."""
    if not isinstance(address, int) or isinstance(address, bool) or not 1 <= address <= 247:
        raise ValueError("address out of range")
    if not isinstance(count, int) or isinstance(count, bool) or not 1 <= count <= 125:
        raise ValueError("count out of range")
    payload = verify_frame(frame)
    if payload[0] != address:
        raise ProtocolError("response address does not match request")
    if payload[1] == 0x83:
        if len(payload) != 3:
            raise ProtocolError("malformed Modbus exception response")
        raise ProtocolError(f"device returned Modbus exception 0x{payload[2]:02X}")
    if payload[1] != 0x03:
        raise ProtocolError(f"unexpected response function 0x{payload[1]:02X}")
    if len(payload) < 3:
        raise ProtocolError("read response is missing byte count")
    byte_count = payload[2]
    if byte_count != count * 2 or len(payload) != 3 + byte_count:
        raise ProtocolError("read response register count/length mismatch")
    return tuple(
        (payload[offset] << 8) | payload[offset + 1]
        for offset in range(3, len(payload), 2)
    )
