"""Offline SmartBenchPSU simulator and protocol primitives.

This package never opens a serial port and cannot control physical hardware.
"""

from .model import Fault, Mode, OutputState, SafetyLimits, Simulator, Telemetry
from .modbus import crc16_modbus, decode_read_holding_registers, make_read_holding_registers

__all__ = [
    "Fault",
    "Mode",
    "OutputState",
    "SafetyLimits",
    "Simulator",
    "Telemetry",
    "crc16_modbus",
    "decode_read_holding_registers",
    "make_read_holding_registers",
]
