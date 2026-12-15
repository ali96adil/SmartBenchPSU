"""Host-only DPS5005 V1.2 reference profile.

This module decodes synthetic Modbus frames and builds request bytes. It does
not open a serial port, contact a physical supply, or qualify DPS5005 V1.4.
Register meanings/scales are provisional until confirmed read-only on the
exact user's device and firmware.
"""

from __future__ import annotations

from dataclasses import dataclass
from decimal import Decimal, InvalidOperation
from enum import Enum

from .modbus import (
    ProtocolError,
    decode_read_holding_registers,
    make_read_holding_registers,
    make_write_multiple_registers,
)


MODEL_CODE_DPS5005 = 5005
STATUS_REGISTER_COUNT = 13
MAX_VOLTAGE_V = Decimal("50")
MAX_CURRENT_A = Decimal("5")


class ReferenceProfileError(ProtocolError):
    """A frame is valid Modbus but conflicts with this provisional profile."""


class ProtectionStatus(str, Enum):
    NORMAL = "normal"
    OVER_VOLTAGE = "over_voltage"
    OVER_CURRENT = "over_current"
    OVER_POWER = "over_power"
    UNKNOWN = "unknown"


class RegulationMode(str, Enum):
    CV = "cv"
    CC = "cc"
    UNKNOWN = "unknown"


@dataclass(frozen=True)
class Dps5005ReferenceTelemetry:
    """Decoded register data with raw/derived fields kept distinct."""

    address: int
    model_code: int
    firmware_raw: int
    firmware_version: float
    set_voltage_v: float
    set_current_a: float
    output_voltage_v: float
    output_current_a: float
    input_voltage_v: float
    reported_power_raw: int
    derived_power_w: float
    key_locked: bool | None
    protection: ProtectionStatus
    protection_raw: int
    mode: RegulationMode
    mode_raw: int
    output_enabled: bool | None
    backlight_level_raw: int


def build_status_request(address: int = 1) -> bytes:
    """Build a read-only request for the documented 0x0000..0x000C block."""
    return make_read_holding_registers(address, 0x0000, STATUS_REGISTER_COUNT)


def build_setpoints_frame(voltage_v: int | float | str | Decimal,
                          current_a: int | float | str | Decimal,
                          address: int = 1) -> bytes:
    """Build (but never transmit) a provisional DPS5005 FC16 setpoint frame.

    The bounds and scales are the model family's documented nominal values.
    They are not system-level or hardware-qualified safety limits.
    """
    voltage = _decimal_value("voltage_v", voltage_v)
    current = _decimal_value("current_a", current_a)
    voltage_raw = _scaled_integer("voltage_v", voltage, Decimal("100"), MAX_VOLTAGE_V)
    current_raw = _scaled_integer("current_a", current, Decimal("1000"), MAX_CURRENT_A)
    return make_write_multiple_registers(address, 0x0000, (voltage_raw, current_raw))


def decode_status_response(frame: bytes, address: int = 1) -> Dps5005ReferenceTelemetry:
    """Decode one synthetic/observed FC03 response for registers 0..12.

    Unknown or malformed discrete state values remain explicit unknowns where
    practical; a different model code is rejected to avoid applying DPS5005
    current scaling to another product.
    """
    registers = decode_read_holding_registers(frame, address, STATUS_REGISTER_COUNT)
    return decode_status_registers(registers, address)


def decode_status_registers(registers: tuple[int, ...] | list[int],
                            address: int = 1) -> Dps5005ReferenceTelemetry:
    if not isinstance(registers, (tuple, list)) or len(registers) != STATUS_REGISTER_COUNT:
        raise ReferenceProfileError("DPS5005 status must contain exactly 13 registers")
    if any(not isinstance(value, int) or isinstance(value, bool) or not 0 <= value <= 0xFFFF
           for value in registers):
        raise ReferenceProfileError("register values must be unsigned 16-bit integers")
    if not isinstance(address, int) or isinstance(address, bool) or not 1 <= address <= 247:
        raise ValueError("address out of range")

    model = registers[11]
    if model != MODEL_CODE_DPS5005:
        raise ReferenceProfileError(f"unsupported model code {model}; refusing DPS5005 scaling")

    protection_raw = registers[7]
    protection = {
        0: ProtectionStatus.NORMAL,
        1: ProtectionStatus.OVER_VOLTAGE,
        2: ProtectionStatus.OVER_CURRENT,
        3: ProtectionStatus.OVER_POWER,
    }.get(protection_raw, ProtectionStatus.UNKNOWN)
    mode_raw = registers[8]
    mode = {0: RegulationMode.CV, 1: RegulationMode.CC}.get(mode_raw, RegulationMode.UNKNOWN)

    voltage = registers[2] / 100.0
    current = registers[3] / 1000.0
    key_raw = registers[6]
    output_raw = registers[9]
    return Dps5005ReferenceTelemetry(
        address=address,
        model_code=model,
        firmware_raw=registers[12],
        firmware_version=registers[12] / 10.0,
        set_voltage_v=registers[0] / 100.0,
        set_current_a=registers[1] / 1000.0,
        output_voltage_v=voltage,
        output_current_a=current,
        input_voltage_v=registers[5] / 100.0,
        reported_power_raw=registers[4],
        derived_power_w=voltage * current,
        key_locked=key_raw == 1 if key_raw in (0, 1) else None,
        protection=protection,
        protection_raw=protection_raw,
        mode=mode,
        mode_raw=mode_raw,
        output_enabled=output_raw == 1 if output_raw in (0, 1) else None,
        backlight_level_raw=registers[10],
    )


def _decimal_value(name: str, value: int | float | str | Decimal) -> Decimal:
    if isinstance(value, bool):
        raise ValueError(f"{name} must be a finite decimal number")
    try:
        result = Decimal(str(value))
    except (InvalidOperation, ValueError) as exc:
        raise ValueError(f"{name} must be a finite decimal number") from exc
    if not result.is_finite():
        raise ValueError(f"{name} must be a finite decimal number")
    return result


def _scaled_integer(name: str, value: Decimal, scale: Decimal, maximum: Decimal) -> int:
    if value < 0 or value > maximum:
        raise ValueError(f"{name} outside DPS5005 nominal range")
    scaled = value * scale
    integral = scaled.to_integral_value()
    if scaled != integral:
        raise ValueError(f"{name} exceeds the documented register resolution")
    return int(integral)
