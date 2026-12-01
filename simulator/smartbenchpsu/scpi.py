"""Small SCPI-like command subset for the local simulator only."""

from __future__ import annotations

import math
import re

from .model import OutputState, Simulator, SimulatorError


class ScpiError(ValueError):
    pass


_SETPOINT = re.compile(r"^(VOLT|CURR)\s+([^\s;]+)$", re.IGNORECASE)


def execute(command: str, simulator: Simulator) -> str:
    """Execute one bounded command and return one response line.

    This is an HTTP-simulator helper, not a raw SCPI transport or device driver.
    Compound commands and DPS5005-specific register semantics are intentionally
    unsupported.
    """
    if not isinstance(command, str):
        raise ScpiError("command must be text")
    command = command.strip()
    if not command or len(command) > 128 or any(ch in command for ch in "\r\n;"):
        raise ScpiError("command must be one line with at most 128 characters")
    upper = command.upper()
    if upper == "*IDN?":
        return "SmartBenchPSU,Simulator,0.1,SOFTWARE_ONLY"
    if upper == "*RST":
        simulator.restart()
        return "OK"
    if upper in ("VOLT?", "VOLTAGE?"):
        return f"{simulator._set_v:.6f}"
    if upper in ("CURR?", "CURRENT?"):
        return f"{simulator._set_i:.6f}"
    if upper == "OUTP?":
        return "1" if simulator._output == OutputState.ON else "0"
    if upper in ("OUTP ON", "OUTP 1"):
        try:
            simulator.output_on()
        except SimulatorError as exc:
            raise ScpiError(f"-221,\"Settings conflict: {exc}\"") from exc
        return "OK"
    if upper in ("OUTP OFF", "OUTP 0"):
        simulator.output_off()
        return "OK"
    if upper in ("MEAS:VOLT?", "MEAS:CURR?", "MEAS:POW?"):
        try:
            sample = simulator.sample()
        except SimulatorError as exc:
            raise ScpiError(f"-410,\"Measurement unavailable: {exc}\"") from exc
        value = {
            "MEAS:VOLT?": sample.voltage_v,
            "MEAS:CURR?": sample.current_a,
            "MEAS:POW?": sample.power_w,
        }[upper]
        return f"{value:.6f}"
    match = _SETPOINT.fullmatch(command)
    if match:
        try:
            value = float(match.group(2))
            if not math.isfinite(value):
                raise ValueError("value must be finite")
            voltage = value if match.group(1).upper() == "VOLT" else simulator._set_v
            current = value if match.group(1).upper() == "CURR" else simulator._set_i
            simulator.setpoints(voltage, current)
        except (ValueError, SimulatorError) as exc:
            raise ScpiError(f"-222,\"Data out of range or invalid state: {exc}\"") from exc
        return "OK"
    raise ScpiError("-113,\"Undefined header\"")
