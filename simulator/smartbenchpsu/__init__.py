"""Offline SmartBenchPSU simulator and protocol primitives.

This package never opens a serial port and cannot control physical hardware.
"""

from .model import Fault, Mode, OutputState, SafetyLimits, Simulator, Telemetry
from .modbus import crc16_modbus, decode_read_holding_registers, make_read_holding_registers
from .dps5005_protocol_simulator import Dps5005ProtocolSimulator
from .dps5005_read_client import Dps5005ReadOnlyClient

__all__ = [
    "Fault",
    "Mode",
    "OutputState",
    "SafetyLimits",
    "Simulator",
    "Telemetry",
    "Dps5005ProtocolSimulator",
    "Dps5005ReadOnlyClient",
    "crc16_modbus",
    "decode_read_holding_registers",
    "make_read_holding_registers",
]
