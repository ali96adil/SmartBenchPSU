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
    if start + count > 0x10000:
        raise ValueError("register range overflows")
    payload = bytes((address, 0x03, start >> 8, start & 0xFF, count >> 8, count & 0xFF))
    return append_crc(payload)


def make_write_single_register(address: int, register: int, value: int) -> bytes:
    """Build a generic function-06 frame; no device map or serial I/O is implied."""
    for name, value_to_check, maximum in (
        ("address", address, 247),
        ("register", register, 0xFFFF),
        ("value", value, 0xFFFF),
    ):
        if (not isinstance(value_to_check, int) or isinstance(value_to_check, bool)
                or not 0 <= value_to_check <= maximum):
            raise ValueError(f"{name} out of range")
    if address == 0:
        raise ValueError("unicast address must be non-zero")
    payload = bytes((address, 0x06, register >> 8, register & 0xFF,
                     value >> 8, value & 0xFF))
    return append_crc(payload)


def make_write_multiple_registers(address: int, start: int, values: tuple[int, ...] | list[int]) -> bytes:
    """Build a generic function-16 frame with validated 16-bit register words."""
    if (not isinstance(address, int) or isinstance(address, bool)
            or not 1 <= address <= 247):
        raise ValueError("address out of range")
    if (not isinstance(start, int) or isinstance(start, bool)
            or not 0 <= start <= 0xFFFF):
        raise ValueError("start out of range")
    if not isinstance(values, (tuple, list)) or not 1 <= len(values) <= 123:
        raise ValueError("values must contain 1..123 registers")
    if start + len(values) > 0x10000:
        raise ValueError("register range overflows")
    if any(not isinstance(value, int) or isinstance(value, bool)
           or not 0 <= value <= 0xFFFF for value in values):
        raise ValueError("each register value must be a 16-bit unsigned integer")
    payload = bytearray((address, 0x10, start >> 8, start & 0xFF,
                         len(values) >> 8, len(values) & 0xFF, len(values) * 2))
    for value in values:
        payload.extend((value >> 8, value & 0xFF))
    return append_crc(bytes(payload))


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


def verify_write_single_register_response(frame: bytes, address: int,
                                          register: int, value: int) -> None:
    """Verify a generic function-06 echo; raises ProtocolError on any mismatch."""
    expected = verify_frame(make_write_single_register(address, register, value))
    payload = verify_frame(frame)
    if payload != expected:
        raise ProtocolError("write-single response does not echo request")


def verify_write_multiple_registers_response(frame: bytes, address: int,
                                              start: int, count: int) -> None:
    """Verify a generic function-16 address/count acknowledgement."""
    if (not isinstance(count, int) or isinstance(count, bool)
            or not 1 <= count <= 123):
        raise ValueError("count out of range")
    expected = verify_frame(make_write_multiple_registers(address, start, (0,) * count))[:6]
    payload = verify_frame(frame)
    if payload != expected:
        raise ProtocolError("write-multiple response does not match request")
